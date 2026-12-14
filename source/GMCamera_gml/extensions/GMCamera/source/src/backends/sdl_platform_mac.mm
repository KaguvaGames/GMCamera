// macOS: the camera question (TCC), device ids, hot-plug.
#include "../core/cam_core.h"
#include "sdl_platform.h"
#import <AVFoundation/AVFoundation.h>
#import <Foundation/Foundation.h>

namespace gmcam {

void sdl_platform_thread_begin() {}
void sdl_platform_thread_end() {}

std::string sdl_platform_device_id(void* handle) {
    @autoreleasepool {
        AVCaptureDevice* d = (__bridge AVCaptureDevice*)handle;
        return d.uniqueID ? std::string(d.uniqueID.UTF8String) : "";
    }
}
bool sdl_platform_present(const std::string& id) {
    @autoreleasepool {
        AVCaptureDevice* d = [AVCaptureDevice deviceWithUniqueID:[NSString stringWithUTF8String:id.c_str()]];
        return d != nil && d.connected;
    }
}
int sdl_platform_facing(const std::string& id) {
    @autoreleasepool {
        AVCaptureDevice* d = [AVCaptureDevice deviceWithUniqueID:[NSString stringWithUTF8String:id.c_str()]];
        // a Mac's own camera always looks at its user
        if (d && [d.deviceType isEqualToString:AVCaptureDeviceTypeBuiltInWideAngleCamera]) return kFront;
        return kExternal;
    }
}

static NSArray* g_observers = nil;
bool sdl_platform_watch(std::function<void()> changed) {
    @autoreleasepool {
        sdl_platform_unwatch();
        NSNotificationCenter* c = NSNotificationCenter.defaultCenter;
        void (^block)(NSNotification*) = ^(NSNotification*) { changed(); };
        g_observers = @[
            [c addObserverForName:AVCaptureDeviceWasConnectedNotification object:nil queue:nil usingBlock:block],
            [c addObserverForName:AVCaptureDeviceWasDisconnectedNotification object:nil queue:nil usingBlock:block],
        ];
        return true;
    }
}
void sdl_platform_unwatch() {
    @autoreleasepool {
        for (id o in g_observers) [NSNotificationCenter.defaultCenter removeObserver:o];
        g_observers = nil;
    }
}

// macOS ends a program that asks for the camera without this text in its Info.plist
static bool has_usage_text() {
    @autoreleasepool { return [NSBundle.mainBundle objectForInfoDictionaryKey:@"NSCameraUsageDescription"] != nil; }
}
int platform_permission() {
    switch ([AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeVideo]) {
    case AVAuthorizationStatusAuthorized: return has_usage_text() ? kGranted : kRestricted;
    case AVAuthorizationStatusDenied: return kDenied;
    case AVAuthorizationStatusRestricted: return kRestricted;
    default: return kNotDetermined;
    }
}
void platform_request_permission(std::function<void(int, std::string)> cb) {
    if (!has_usage_text()) {
        cb(kRestricted, "this app has no NSCameraUsageDescription in its Info.plist, so macOS does not let it use the camera (GMCamera README, macOS)");
        return;
    }
    const int p = platform_permission();
    if (p != kNotDetermined) {
        cb(p, p == kGranted ? "" : "the camera is not allowed for this app (System Settings > Privacy & Security > Camera)");
        return;
    }
    [AVCaptureDevice requestAccessForMediaType:AVMediaTypeVideo completionHandler:^(BOOL granted) {
        cb(granted ? kGranted : kDenied, granted ? "" : "the player did not allow the camera");
    }];
}

} // namespace gmcam
