// iOS: AVFoundation. Frames stay in the system's CVPixelBuffers (no copy) and are given back when the last reader drops
// them. One camera runs in a plain AVCaptureSession; two or more share an AVCaptureMultiCamSession, where the iPhone
// or iPad can do that.
//
// Every method here runs on the engine's control thread, except the two delegates (their own queues).
#include "../core/cam_core.h"
#include <algorithm>
#include <cmath>
#import <AVFoundation/AVFoundation.h>
#import <CoreMedia/CoreMedia.h>
#import <CoreVideo/CoreVideo.h>
#import <UIKit/UIKit.h>

using namespace gmcam;

static std::string str(NSString* s) { return s ? std::string(s.UTF8String) : std::string(); }
static std::string why(NSError* e, const char* other) { return e ? str(e.localizedDescription) : std::string(other); }

static int to_facing(AVCaptureDevicePosition p) {
    return p == AVCaptureDevicePositionFront ? kFront : p == AVCaptureDevicePositionBack ? kBack : kExternal;
}

// How far the game's screen is turned. Read on the main thread, a few times a second while a camera runs.
static std::atomic<int> g_orientation{UIInterfaceOrientationPortrait};
static void read_orientation() {
    dispatch_async(dispatch_get_main_queue(), ^{
        for (UIScene* s in UIApplication.sharedApplication.connectedScenes) {
            if (![s isKindOfClass:UIWindowScene.class]) continue;
            const UIInterfaceOrientation o = ((UIWindowScene*)s).interfaceOrientation;
            if (o != UIInterfaceOrientationUnknown) { g_orientation = (int)o; return; }
        }
    });
}
// The sensor's picture is upright when the device lies in landscape, home side right (back camera)
static int rotation_for(int facing) {
    if (facing == kExternal) return 0;
    switch (g_orientation.load()) {
    case UIInterfaceOrientationPortraitUpsideDown: return 270;
    case UIInterfaceOrientationLandscapeRight: return facing == kFront ? 180 : 0;
    case UIInterfaceOrientationLandscapeLeft: return facing == kFront ? 0 : 180;
    default: return 90;
    }
}

@interface GMCameraGrabber : NSObject <AVCaptureVideoDataOutputSampleBufferDelegate> {
@public
    std::shared_ptr<Camera> cam;
    int facing;
    int64_t looked;
}
@end

@implementation GMCameraGrabber
- (void)captureOutput:(AVCaptureOutput*)output didOutputSampleBuffer:(CMSampleBufferRef)sample fromConnection:(AVCaptureConnection*)connection {
    CVPixelBufferRef b = CMSampleBufferGetImageBuffer(sample);
    if (!b || CVPixelBufferGetPlaneCount(b) != 2) return;
    const int64_t now = now_ns();
    if (now - looked > 200000000LL) { looked = now; read_orientation(); }
    if (CVPixelBufferLockBaseAddress(b, kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess) return;
    CVPixelBufferRetain(b);
    RawFrame r;
    r.width = (int)CVPixelBufferGetWidth(b);
    r.height = (int)CVPixelBufferGetHeight(b);
    r.layout = Layout::NV12;
    for (int i = 0; i < 2; i++) {
        r.planes[i] = static_cast<const uint8_t*>(CVPixelBufferGetBaseAddressOfPlane(b, i));
        r.strides[i] = (int)CVPixelBufferGetBytesPerRowOfPlane(b, i);
    }
    r.rotation = rotation_for(facing);
    r.full_range = CVPixelBufferGetPixelFormatType(b) == kCVPixelFormatType_420YpCbCr8BiPlanarFullRange;
    CFTypeRef matrix = CVBufferCopyAttachment(b, kCVImageBufferYCbCrMatrixKey, nullptr);
    r.matrix = matrix && CFEqual(matrix, kCVImageBufferYCbCrMatrix_ITU_R_709_2) ? kBT709 : kBT601;
    if (matrix) CFRelease(matrix);
    r.timestamp_ns = (int64_t)(CMTimeGetSeconds(CMSampleBufferGetPresentationTimeStamp(sample)) * 1e9);
    r.native_buffer = b;
    r.on_release = [b] {
        CVPixelBufferUnlockBaseAddress(b, kCVPixelBufferLock_ReadOnly);
        CVPixelBufferRelease(b);
    };
    cam->deliver(r);
}
@end

@interface GMCameraPhoto : NSObject <AVCapturePhotoCaptureDelegate> {
@public
    std::function<void(PhotoResult)> done;
    PhotoRequest request;
    int rotation;
    GMCameraPhoto* me; // alive until the photo arrived
}
@end

@implementation GMCameraPhoto
- (void)finish:(PhotoResult)r {
    auto f = std::move(done);
    done = nullptr;
    if (f) f(r);
}
- (void)captureOutput:(AVCapturePhotoOutput*)output didFinishProcessingPhoto:(AVCapturePhoto*)photo error:(NSError*)error {
    PhotoResult r;
    CGImageRef image = error ? nullptr : [photo CGImageRepresentation];
    if (!image) {
        r.error = {kFailed, why(error, "the photo could not be read")};
        [self finish:r];
        return;
    }
    // turned upright by hand: many readers (GameMaker too) ignore the orientation a photo carries
    static const UIImageOrientation plain[4] = {UIImageOrientationUp, UIImageOrientationRight, UIImageOrientationDown, UIImageOrientationLeft};
    static const UIImageOrientation flipped[4] = {UIImageOrientationUpMirrored, UIImageOrientationLeftMirrored,
                                                  UIImageOrientationDownMirrored, UIImageOrientationRightMirrored};
    UIImage* u = [UIImage imageWithCGImage:image scale:1 orientation:(request.mirrored ? flipped : plain)[rotation / 90 % 4]];
    UIGraphicsImageRendererFormat* f = [UIGraphicsImageRendererFormat preferredFormat];
    f.scale = 1;
    f.opaque = YES;
    UIImage* up = [[[UIGraphicsImageRenderer alloc] initWithSize:u.size format:f] imageWithActions:^(UIGraphicsImageRendererContext*) {
        [u drawInRect:CGRectMake(0, 0, u.size.width, u.size.height)];
    }];
    NSString* path = [NSString stringWithUTF8String:request.path.c_str()];
    const bool png = [path.pathExtension.lowercaseString isEqualToString:@"png"];
    NSData* data = png ? UIImagePNGRepresentation(up) : UIImageJPEGRepresentation(up, std::clamp(request.quality, 1, 100) / 100.0);
    [NSFileManager.defaultManager createDirectoryAtPath:path.stringByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:nil];
    NSError* e = nil;
    if (!data || ![data writeToFile:path options:NSDataWritingAtomic error:&e]) {
        r.error = {kIoFailed, "can't write " + request.path + ": " + why(e, "no data")};
    } else {
        r.width = (int)up.size.width;
        r.height = (int)up.size.height;
        r.size = (int64_t)data.length;
    }
    [self finish:r];
}
- (void)captureOutput:(AVCapturePhotoOutput*)output didFinishCaptureForResolvedSettings:(AVCaptureResolvedPhotoSettings*)s error:(NSError*)error {
    PhotoResult r;
    r.error = {kFailed, why(error, "the photo could not be taken")};
    [self finish:r]; // nothing when the photo came
    me = nil;
}
@end

namespace gmcam {
namespace {

struct IosSession;

// The capture session all open cameras share. It is built again when a camera joins or leaves
struct Hub {
    std::vector<IosSession*> cams;
    AVCaptureSession* session = nil;
    NSArray* observers = nil;
    Error build();
    void stop();
    void watch_session();
    void tell(bool interrupted, const std::string& text);
};
Hub& hub() { static Hub* h = new Hub(); return *h; }

struct IosSession : Session {
    AVCaptureDevice* device;
    OpenParams params;
    std::shared_ptr<Camera> cam;
    GMCameraGrabber* grabber = [GMCameraGrabber new];
    dispatch_queue_t queue = dispatch_queue_create("GMCamera", DISPATCH_QUEUE_SERIAL);
    AVCaptureVideoDataOutput* output = nil;
    AVCapturePhotoOutput* photo = nil;
    int focus_mode = 0;

    IosSession(AVCaptureDevice* d, const OpenParams& p, std::shared_ptr<Camera> c) : device(d), params(p), cam(std::move(c)) {
        grabber->cam = cam;
        grabber->facing = to_facing(d.position);
        grabber->looked = 0;
        read_orientation();
    }
    ~IosSession() override {
        Hub& h = hub();
        const bool in = std::find(h.cams.begin(), h.cams.end(), this) != h.cams.end();
        h.cams.erase(std::remove(h.cams.begin(), h.cams.end(), this), h.cams.end());
        drop_output();
        if (in) {
            if (h.cams.empty()) h.stop();
            else h.build(); // the others go on
        }
    }
    void drop_output() {
        if (!output) return;
        [output setSampleBufferDelegate:nil queue:nil];
        dispatch_sync(queue, ^{}); // the last frame is through
        output = nil;
        photo = nil;
    }

    bool lock(Error& e) {
        NSError* n = nil;
        if ([device lockForConfiguration:&n]) return true;
        e = {kFailed, why(n, "the camera is busy")};
        return false;
    }
    Controls controls() override {
        Controls c;
        c.has_torch = device.hasTorch;
        c.torch = device.hasTorch && device.torchMode == AVCaptureTorchModeOn;
        c.zoom_min = device.minAvailableVideoZoomFactor;
        c.zoom_max = device.maxAvailableVideoZoomFactor;
        c.zoom = device.videoZoomFactor;
        c.exposure_min = device.minExposureTargetBias;
        c.exposure_max = device.maxExposureTargetBias;
        c.exposure = device.exposureTargetBias;
        c.has_focus_point = device.focusPointOfInterestSupported || device.exposurePointOfInterestSupported;
        c.has_focus_lock = [device isFocusModeSupported:AVCaptureFocusModeLocked];
        c.focus_mode = focus_mode;
        c.has_flash = device.hasFlash && photo != nil;
        return c;
    }
    Error set_torch(bool on) override {
        Error e;
        if (!device.hasTorch) return {kUnsupported, "this camera has no torch"};
        if (!device.torchAvailable) return {kNotReady, "the torch is too hot or in use"};
        if (!lock(e)) return e;
        device.torchMode = on ? AVCaptureTorchModeOn : AVCaptureTorchModeOff;
        [device unlockForConfiguration];
        return {};
    }
    Error set_zoom(double z) override {
        Error e;
        if (!lock(e)) return e;
        device.videoZoomFactor = std::clamp<CGFloat>(z, device.minAvailableVideoZoomFactor, device.maxAvailableVideoZoomFactor);
        [device unlockForConfiguration];
        return {};
    }
    Error set_exposure(double v) override {
        Error e;
        if (!lock(e)) return e;
        [device setExposureTargetBias:std::clamp<float>((float)v, device.minExposureTargetBias, device.maxExposureTargetBias) completionHandler:nil];
        [device unlockForConfiguration];
        return {};
    }
    Error set_focus_point(double x, double y) override {
        Error e;
        if (!device.focusPointOfInterestSupported && !device.exposurePointOfInterestSupported) return {kUnsupported, "this camera has no focus point"};
        if (!lock(e)) return e;
        const CGPoint p = CGPointMake(x, y);
        if (device.focusPointOfInterestSupported) {
            device.focusPointOfInterest = p;
            const AVCaptureFocusMode m = focus_mode ? AVCaptureFocusModeAutoFocus : AVCaptureFocusModeContinuousAutoFocus;
            if ([device isFocusModeSupported:m]) device.focusMode = m; // AutoFocus: once, then it stays locked
        }
        if (device.exposurePointOfInterestSupported) {
            device.exposurePointOfInterest = p;
            if ([device isExposureModeSupported:AVCaptureExposureModeContinuousAutoExposure]) device.exposureMode = AVCaptureExposureModeContinuousAutoExposure;
        }
        [device unlockForConfiguration];
        return {};
    }
    Error set_focus_mode(int mode) override {
        Error e;
        const AVCaptureFocusMode m = mode ? AVCaptureFocusModeLocked : AVCaptureFocusModeContinuousAutoFocus;
        if (![device isFocusModeSupported:m]) return {kUnsupported, "this camera can't lock its focus"};
        if (!lock(e)) return e;
        if (!mode && device.focusPointOfInterestSupported) device.focusPointOfInterest = CGPointMake(0.5, 0.5);
        device.focusMode = m;
        [device unlockForConfiguration];
        focus_mode = mode;
        return {};
    }
    bool take_photo(const PhotoRequest& r, std::function<void(PhotoResult)> done) override {
        if (!photo || !hub().session.running) return false;
        GMCameraPhoto* p = [GMCameraPhoto new];
        p->done = std::move(done);
        p->request = r;
        p->rotation = cam->effective_rotation(rotation_for(grabber->facing));
        AVCapturePhotoSettings* s = [AVCapturePhotoSettings photoSettings];
        const AVCaptureFlashMode f = r.flash == 2 ? AVCaptureFlashModeOn : r.flash == 1 ? AVCaptureFlashModeAuto : AVCaptureFlashModeOff;
        if ([photo.supportedFlashModes containsObject:@(f)]) s.flashMode = f;
        p->me = p;
        [photo capturePhotoWithSettings:s delegate:p];
        return true;
    }

    // Chooses the size and rate. The device keeps them only if the session follows the device (InputPriority)
    Error choose_format(bool multi) {
        AVCaptureDeviceFormat* best = nil;
        double cost = 1e18, rate = 30;
        for (AVCaptureDeviceFormat* f in device.formats) {
            if (multi && !f.multiCamSupported) continue;
            const FourCharCode px = CMFormatDescriptionGetMediaSubType(f.formatDescription);
            const bool full = px == kCVPixelFormatType_420YpCbCr8BiPlanarFullRange;
            if (!full && px != kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange) continue; // 10 bit, depth
            const CMVideoDimensions d = CMVideoFormatDescriptionGetDimensions(f.formatDescription);
            double top = 0;
            for (AVFrameRateRange* r in f.videoSupportedFrameRateRanges) top = std::max(top, (double)r.maxFrameRate);
            const double want = (double)params.width * params.height, have = (double)d.width * d.height;
            double c = have >= want ? (have - want) / want : 4 * (want - have) / want;
            c += std::fabs((double)d.width / d.height - (double)params.width / params.height) * 2;
            if (top + 0.1 < params.fps) c += (params.fps - top) / params.fps * 3;
            c += top > 61 ? 0.05 : 0; // the high-speed formats are darker and rougher
            c += full ? 0 : 0.01;
            c += f.videoBinned ? 0.02 : 0;
            if (c < cost) { cost = c; best = f; rate = std::min(params.fps, top); }
        }
        if (!best) return {multi ? kInUse : kOpenFailed, multi ? "this camera can't run together with another one" : "this camera gives no usable picture"};
        Error e;
        if (!lock(e)) return e;
        device.activeFormat = best;
        double low = rate;
        for (AVFrameRateRange* r in best.videoSupportedFrameRateRanges) low = std::min(low, (double)r.minFrameRate);
        device.activeVideoMinFrameDuration = CMTimeMakeWithSeconds(1 / rate, 60000);
        device.activeVideoMaxFrameDuration = CMTimeMakeWithSeconds(1 / std::max(low, rate / 2), 60000); // slower in the dark
        [device unlockForConfiguration];
        cam->set_fps(rate);
        return {};
    }
};

void Hub::tell(bool interrupted, const std::string& text) {
    for (IosSession* s : cams) s->cam->interrupted(interrupted, text);
}

void Hub::stop() {
    for (id o in observers) [NSNotificationCenter.defaultCenter removeObserver:o];
    observers = nil;
    if (session.running) [session stopRunning];
    session = nil;
}

// One AVCaptureSession for all cams. On an error nothing runs
Error Hub::build() {
    @autoreleasepool {
        stop();
        for (IosSession* s : cams) s->drop_output();
        const bool multi = cams.size() > 1;
        if (multi && !AVCaptureMultiCamSession.multiCamSupported) return {kInUse, "this device runs one camera at a time"};
        session = multi ? [AVCaptureMultiCamSession new] : [AVCaptureSession new];
        session.automaticallyConfiguresApplicationAudioSession = NO; // the game's sound is none of our business
        [session beginConfiguration];
        if (!multi && [session canSetSessionPreset:AVCaptureSessionPresetInputPriority]) session.sessionPreset = AVCaptureSessionPresetInputPriority;
        Error err;
        for (IosSession* s : cams) {
            NSError* e = nil;
            AVCaptureDeviceInput* in = [AVCaptureDeviceInput deviceInputWithDevice:s->device error:&e];
            if (!in || ![session canAddInput:in]) { err = {kOpenFailed, why(e, "the camera can't be used")}; break; }
            s->output = [AVCaptureVideoDataOutput new];
            s->output.alwaysDiscardsLateVideoFrames = YES;
            s->photo = [AVCapturePhotoOutput new];
            if (multi) {
                [session addInputWithNoConnections:in];
                AVCaptureInputPort* port = [in portsWithMediaType:AVMediaTypeVideo sourceDeviceType:s->device.deviceType sourceDevicePosition:s->device.position].firstObject;
                AVCaptureConnection* c = port ? [AVCaptureConnection connectionWithInputPorts:@[ port ] output:s->output] : nil;
                if (c && [session canAddOutput:s->output]) {
                    [session addOutputWithNoConnections:s->output];
                    if ([session canAddConnection:c]) [session addConnection:c];
                    else c = nil;
                } else c = nil;
                if (!c) { err = {kInUse, "these cameras can't run together"}; break; }
                s->photo = nil; // two photo outputs don't fit the hardware budget: photos come from the video
            } else {
                [session addInput:in];
                if (![session canAddOutput:s->output]) { err = {kOpenFailed, "the camera gives no picture"}; break; }
                [session addOutput:s->output];
                if ([session canAddOutput:s->photo]) [session addOutput:s->photo];
                else s->photo = nil;
            }
            err = s->choose_format(multi);
            if (err) break;
            const FourCharCode px = CMFormatDescriptionGetMediaSubType(s->device.activeFormat.formatDescription);
            s->output.videoSettings = @{(id)kCVPixelBufferPixelFormatTypeKey : @(px)};
            [s->output setSampleBufferDelegate:s->grabber queue:s->queue];
        }
        [session commitConfiguration];
        if (!err && multi && ((AVCaptureMultiCamSession*)session).hardwareCost > 1)
            err = {kInUse, "these cameras at these sizes are too much for this device: try smaller ones"};
        if (err) { stop(); return err; }
        watch_session();
        [session startRunning];
        if (!session.running && !session.interrupted) { stop(); return {kOpenFailed, "the camera did not start"}; }
        return {};
    }
}

void Hub::watch_session() {
    NSNotificationCenter* c = NSNotificationCenter.defaultCenter;
    AVCaptureSession* mine = session;
    observers = @[
        [c addObserverForName:AVCaptureSessionWasInterruptedNotification object:mine queue:nil usingBlock:^(NSNotification* n) {
            const NSInteger r = [n.userInfo[AVCaptureSessionInterruptionReasonKey] integerValue];
            const char* t = "the camera was interrupted";
            if (r == AVCaptureSessionInterruptionReasonVideoDeviceNotAvailableInBackground) t = "the game is in the background";
            else if (r == AVCaptureSessionInterruptionReasonVideoDeviceInUseByAnotherClient) t = "another app is using the camera";
            else if (r == AVCaptureSessionInterruptionReasonVideoDeviceNotAvailableWithMultipleForegroundApps) t = "the camera stops while another app shares the screen";
            else if (r == AVCaptureSessionInterruptionReasonVideoDeviceNotAvailableDueToSystemPressure) t = "the device is too hot";
            const std::string text = t;
            Engine::get().post([text] { hub().tell(true, text); });
        }],
        [c addObserverForName:AVCaptureSessionInterruptionEndedNotification object:mine queue:nil usingBlock:^(NSNotification*) {
            Engine::get().post([] { hub().tell(false, ""); });
        }],
        [c addObserverForName:AVCaptureSessionRuntimeErrorNotification object:mine queue:nil usingBlock:^(NSNotification* n) {
            const std::string text = why(n.userInfo[AVCaptureSessionErrorKey], "the camera stopped working");
            Engine::get().post([mine, text] {
                Hub& h = hub();
                if (h.session != mine) return;
                [mine startRunning]; // after a reset of the media services this is enough
                if (mine.running) return;
                for (IosSession* s : std::vector<IosSession*>(h.cams)) s->cam->disconnected(text, kFailed);
            });
        }],
    ];
}

class IosBackend : public Backend {
    std::mutex m;
    std::vector<DeviceDesc> list;
    bool listed = false, dirty = true;
    NSArray* observers = nil;

    static NSArray<AVCaptureDevice*>* find() {
        NSMutableArray* types = [NSMutableArray arrayWithObjects:AVCaptureDeviceTypeBuiltInWideAngleCamera, AVCaptureDeviceTypeBuiltInUltraWideCamera,
                                                                 AVCaptureDeviceTypeBuiltInTelephotoCamera, nil];
        if (@available(iOS 17.0, *)) [types addObject:AVCaptureDeviceTypeExternal];
        return [AVCaptureDeviceDiscoverySession discoverySessionWithDeviceTypes:types mediaType:AVMediaTypeVideo position:AVCaptureDevicePositionUnspecified].devices;
    }
    void load() { // m held
        @autoreleasepool {
            list.clear();
            for (AVCaptureDevice* a in find()) {
                DeviceDesc d;
                d.id = str(a.uniqueID);
                d.name = str(a.localizedName);
                d.facing = to_facing(a.position);
                d.has_torch = a.hasTorch;
                for (AVCaptureDeviceFormat* f in a.formats) {
                    const FourCharCode px = CMFormatDescriptionGetMediaSubType(f.formatDescription);
                    if (px != kCVPixelFormatType_420YpCbCr8BiPlanarFullRange && px != kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange) continue;
                    const CMVideoDimensions s = CMVideoFormatDescriptionGetDimensions(f.formatDescription);
                    PictureFormat p;
                    p.width = s.width;
                    p.height = s.height;
                    p.pixel = "NV12";
                    p.fps_min = 1e9;
                    for (AVFrameRateRange* r in f.videoSupportedFrameRateRanges) {
                        p.fps_min = std::min(p.fps_min, (double)r.minFrameRate);
                        p.fps_max = std::max(p.fps_max, (double)r.maxFrameRate);
                    }
                    bool known = false;
                    for (PictureFormat& o : d.formats)
                        if (o.width == p.width && o.height == p.height) { known = true; o.fps_max = std::max(o.fps_max, p.fps_max); o.fps_min = std::min(o.fps_min, p.fps_min); }
                    if (!known) d.formats.push_back(p);
                }
                std::stable_sort(d.formats.begin(), d.formats.end(), [](const PictureFormat& x, const PictureFormat& y) { return (int64_t)x.width * x.height > (int64_t)y.width * y.height; });
                list.push_back(std::move(d));
            }
            listed = true;
            dirty = false;
        }
    }

public:
    bool owns(const std::string& id) const override { return id.compare(0, 5, "test:") != 0 && id.compare(0, 4, "ext:") != 0; }
    bool needs_permission() const override { return true; }
    std::vector<DeviceDesc> devices() override {
        std::lock_guard<std::mutex> l(m);
        if (!listed || dirty) load();
        return list;
    }
    void devices_changed() override { std::lock_guard<std::mutex> l(m); dirty = true; }
    void refresh(bool watching) override {
        if (watching && !observers) {
            void (^changed)(NSNotification*) = ^(NSNotification*) { Engine::get().devices_changed(); };
            NSNotificationCenter* c = NSNotificationCenter.defaultCenter;
            observers = @[ [c addObserverForName:AVCaptureDeviceWasConnectedNotification object:nil queue:nil usingBlock:changed],
                           [c addObserverForName:AVCaptureDeviceWasDisconnectedNotification object:nil queue:nil usingBlock:changed] ];
            std::lock_guard<std::mutex> l(m);
            dirty = true;
        } else if (!watching && observers) {
            unwatch();
        }
        {
            std::lock_guard<std::mutex> l(m);
            if (watching && dirty) load();
        }
        for (IosSession* s : std::vector<IosSession*>(hub().cams)) // an iPad's USB camera was pulled out
            if (!s->device.connected) s->cam->disconnected("the camera was unplugged");
    }
    void unwatch() {
        for (id o in observers) [NSNotificationCenter.defaultCenter removeObserver:o];
        observers = nil;
    }
    void shutdown() override { unwatch(); }
    std::unique_ptr<Session> open(const std::string& id, const OpenParams& p, std::shared_ptr<Camera> cam, Error& err) override {
        @autoreleasepool {
            AVCaptureDevice* d = [AVCaptureDevice deviceWithUniqueID:[NSString stringWithUTF8String:id.c_str()]];
            if (!d) { err = {kNotFound, "no camera \"" + id + "\""}; return nullptr; }
            Hub& h = hub();
            for (IosSession* s : h.cams)
                if ([s->device.uniqueID isEqualToString:d.uniqueID]) { err = {kInUse, "this camera is already open"}; return nullptr; }
            auto s = std::make_unique<IosSession>(d, p, std::move(cam));
            h.cams.push_back(s.get());
            err = h.build();
            if (err) {
                h.cams.pop_back();
                if (!h.cams.empty()) h.build(); // those that ran before go on
                return nullptr;
            }
            return s;
        }
    }
};

} // namespace

std::unique_ptr<Backend> make_platform_backend() { return std::make_unique<IosBackend>(); }
const char* platform_backend_name() { return "AVFoundation, iOS"; }
bool platform_supported() {
    @autoreleasepool { return [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeVideo] != nil; }
}

// iOS ends a program that asks for the camera without this text in its Info.plist
static bool has_usage_text() {
    @autoreleasepool { return [NSBundle.mainBundle objectForInfoDictionaryKey:@"NSCameraUsageDescription"] != nil; }
}
int platform_permission() {
    switch ([AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeVideo]) {
    case AVAuthorizationStatusAuthorized: return kGranted;
    case AVAuthorizationStatusDenied: return kDenied;
    case AVAuthorizationStatusRestricted: return kRestricted;
    default: return has_usage_text() ? kNotDetermined : kRestricted;
    }
}
void platform_request_permission(std::function<void(int, std::string)> cb) {
    const int p = platform_permission();
    if (p != kNotDetermined) {
        cb(p, p == kGranted ? "" : !has_usage_text() ? "this app has no NSCameraUsageDescription in its Info.plist"
                                                     : "the camera is not allowed for this app (Settings > Privacy & Security > Camera)");
        return;
    }
    [AVCaptureDevice requestAccessForMediaType:AVMediaTypeVideo completionHandler:^(BOOL granted) {
        cb(granted ? kGranted : kDenied, granted ? "" : "the player did not allow the camera");
    }];
}

} // namespace gmcam
