// GMCamera's engine: everything that is the same on every platform. The platform files in src/backends find cameras
// and deliver raw frames; this turns them into shared Frames, keeps only the newest one and answers the game.
//
// Threads:
//   game thread     every device_camera_* call. Never waits for the camera.
//   control thread  opens, closes and controls cameras, hot-plug (Engine::post). Backends may block it.
//   capture threads the backends' own: they call Camera::deliver().
//   vision thread   QR / barcode reading and photo encoding.
// Events leave through std::function callbacks (extgen's GMFunction.call, which queues for the game thread).
#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace gmcam {

constexpr const char* kVersion = "1.0.0";

// DeviceCameraError
enum Err : int32_t {
    kOk = 0, kInvalidHandle = -1, kInvalidArgument = -2, kNotFound = -3, kPermissionDenied = -4, kInUse = -5,
    kOpenFailed = -6, kDisconnected = -7, kUnsupported = -8, kBusy = -9, kNotReady = -10, kIoFailed = -11,
    kCancelled = -12, kFailed = -13
};
enum Permission : int32_t { kNotDetermined = 0, kDenied = 1, kRestricted = 2, kGranted = 3 };
enum Facing : int32_t { kFacingUnknown = 0, kFront = 1, kBack = 2, kExternal = 3 };
enum State : int32_t { kClosed = 0, kOpening = 1, kRunning = 2, kPaused = 3, kInterrupted = 4, kStateFailed = 5 };
enum EventType : int32_t {
    kEvOpened = 0, kEvFailed = 1, kEvDisconnected = 2, kEvInterrupted = 3, kEvResumed = 4, kEvDeviceAdded = 5,
    kEvDeviceRemoved = 6
};
enum Format : int32_t { kNV12 = 1, kRGBA8 = 2 }; // same values as gmcamera_frame.h
enum Matrix : int32_t { kBT601 = 0, kBT709 = 1 };

struct Error {
    int32_t code = kOk;
    std::string message;
    explicit operator bool() const { return code != kOk; }
};

struct PictureFormat {
    int width = 0, height = 0;
    double fps_min = 0, fps_max = 0;
    std::string pixel;
};

struct DeviceDesc {
    std::string id, name;
    int facing = kFacingUnknown;
    std::vector<PictureFormat> formats;
    bool has_torch = false;
};

struct OpenParams {
    int width = 1280, height = 720;
    double fps = 30;
};

struct Event {
    int type = kEvOpened;
    int camera = 0;
    int error = kOk;
    std::string message;
    int width = 0, height = 0;
    double fps = 0;
    std::optional<DeviceDesc> device;
};

struct Controls {
    bool has_torch = false, torch = false;
    double zoom_min = 1, zoom_max = 1, zoom = 1;
    double exposure_min = 0, exposure_max = 0, exposure = 0;
    bool has_focus_point = false, has_focus_lock = false;
    int focus_mode = 0;
    bool has_flash = false;
};

struct PhotoRequest {
    std::string path; // full path, .jpg / .jpeg / .png
    int quality = 90;
    int flash = 0;
    bool from_video = false;
    bool mirrored = false;
};
struct PhotoResult {
    Error error;
    int width = 0, height = 0;
    int64_t size = 0;
};

struct Code {
    int format = 0;
    std::string text;
    double corners[8] = {};
};
struct ScanOptions {
    int formats = 0;
    int interval_ms = 150;
    double x = 0, y = 0, w = 1, h = 1; // of the picture as the game shows it
    bool thorough = true;
    bool follow = false;
};
struct ScanResult {
    Error error;
    int camera = 0;
    std::vector<Code> codes;
};

// ---------------------------------------------------------------------------------------------------------------------
// Frames
// ---------------------------------------------------------------------------------------------------------------------

struct Frame {
    uint64_t id = 0;
    int64_t timestamp_ns = 0;
    int width = 0, height = 0;
    int format = kNV12;
    int rotation = 0; // clockwise, to stand upright
    int matrix = kBT601;
    bool full_range = false;
    const uint8_t* planes[2] = {nullptr, nullptr};
    int strides[2] = {0, 0};
    void* native_buffer = nullptr;
    std::vector<uint8_t> storage;      // when the pixels are ours
    std::function<void()> on_release;  // when they are the system's (iOS CVPixelBuffer)

    int upright_width() const { return rotation % 180 ? height : width; }
    int upright_height() const { return rotation % 180 ? width : height; }
};
using FramePtr = std::shared_ptr<const Frame>;

// What a capture thread hands over. The pointers only need to live during Camera::deliver().
enum class Layout { NV12, NV21, I420, YUY2, UYVY, RGBA, BGRA, ARGB, ABGR, RGB24, BGR24, RGBX, BGRX };
struct RawFrame {
    int width = 0, height = 0;
    Layout layout = Layout::NV12;
    const uint8_t* planes[3] = {nullptr, nullptr, nullptr};
    int strides[3] = {0, 0, 0};
    int uv_pixel_stride = 1; // I420: bytes between two U (or V) samples (Android: 1 or 2)
    int rotation = 0;
    int matrix = kBT601;
    bool full_range = false;
    int64_t timestamp_ns = 0; // 0 = now
    // Zero copy: set both when the planes stay valid until on_release runs (NV12 and RGBA only)
    void* native_buffer = nullptr;
    std::function<void()> on_release;
};

// cam_convert.cpp
int64_t now_ns();
void raw_to_frame_pixels(const RawFrame& raw, Frame& out);            // fills storage / planes / format
void nv12_to_rgba(const Frame& in, Frame& out);                        // same orientation
// Upright RGBA, tight rows. out must hold upright_width * upright_height * 4
void frame_to_rgba_upright(const Frame& f, int rotation, bool mirror, uint8_t* out);
// Normalised points between the stored picture and the one the game shows
void stored_to_shown(int rotation, bool mirrored, double& x, double& y);
void shown_to_stored(int rotation, bool mirrored, double& x, double& y);
bool write_image(const std::string& path, const uint8_t* rgba, int w, int h, int quality, int64_t& size, std::string& error);

// cam_scan.cpp
std::vector<Code> scan_frame(const Frame& f, const ScanOptions& o, bool mirrored);
std::vector<Code> scan_rgba(const uint8_t* rgba, int w, int h, int formats, bool thorough);
const char* scan_library();

// ---------------------------------------------------------------------------------------------------------------------
// Backends
// ---------------------------------------------------------------------------------------------------------------------

class Camera;

// One open camera in a backend. Created, controlled and destroyed on the control thread. After the destructor returns
// no more deliver() calls may come.
struct Session {
    virtual ~Session() = default;
    virtual Controls controls() { return {}; }
    virtual void set_paused(bool) {}
    virtual Error set_torch(bool) { return {kUnsupported, "this camera has no torch"}; }
    virtual Error set_zoom(double) { return {kUnsupported, "this camera can't zoom"}; }
    virtual Error set_exposure(double) { return {kUnsupported, "this camera has no exposure compensation"}; }
    // x, y: 0-1 in the stored (unrotated) picture
    virtual Error set_focus_point(double, double) { return {kUnsupported, "this camera has no focus point"}; }
    virtual Error set_focus_mode(int) { return {kUnsupported, "this camera can't lock its focus"}; }
    // A real photo: false = not available, the engine saves the newest frame instead. done: any thread, exactly once
    virtual bool take_photo(const PhotoRequest&, std::function<void(PhotoResult)>) { return false; }
};

struct Backend {
    virtual ~Backend() = default;
    virtual bool owns(const std::string& device_id) const = 0;
    virtual std::vector<DeviceDesc> devices() = 0;     // game or control thread; must be quick (cached)
    virtual std::unique_ptr<Session> open(const std::string& id, const OpenParams& p, std::shared_ptr<Camera> cam, Error& err) = 0;
    virtual bool needs_permission() const { return false; }
    virtual void refresh(bool /*watching*/) {}         // control thread, about every 1.5 s while watching
    virtual void devices_changed() {}                  // control thread: the next refresh must really look
    virtual void shutdown() {}                          // control thread, no sessions left
};

std::unique_ptr<Backend> make_platform_backend(); // the real cameras; NULL when there are none on this platform
const char* platform_backend_name();
bool platform_supported();
int platform_permission();
// Asks the player; cb runs on any thread, exactly once
void platform_request_permission(std::function<void(int permission, std::string message)> cb);

// ---------------------------------------------------------------------------------------------------------------------
// An open camera
// ---------------------------------------------------------------------------------------------------------------------

class Camera : public std::enable_shared_from_this<Camera> {
public:
    Camera(int handle, DeviceDesc device, OpenParams params, bool rgba, int mirror, std::function<void(const Event&)> cb);
    ~Camera();

    // --- backends, any thread
    void deliver(const RawFrame& raw);
    void disconnected(const std::string& why, int error = kDisconnected); // unplugged: the handle is dead
    void interrupted(bool on, const std::string& why);
    void set_device_info(const DeviceDesc& d); // when opening taught us more (torch)

    // --- engine
    const int handle;
    OpenParams params;
    bool mirrored() const;
    int effective_rotation(int frame_rotation) const;
    FramePtr latest() const;
    FramePtr wait_newer(uint64_t after, int timeout_ms, bool& closed) const;
    void set_fps(double f) { std::lock_guard<std::mutex> l(m); if (f > 0) params.fps = f; } // the real one
    void fail(const Error& e);      // opening failed
    void set_paused(bool on);
    void close_now();               // no more events, frames or waits
    void cancel_requests(const std::string& why);
    void emit(Event e);
    void count_delivered(uint64_t id);
    DeviceDesc device() const;

    mutable std::mutex m;
    mutable std::condition_variable cv;
    std::atomic<int> state{kOpening};
    std::atomic<bool> closed{false};
    std::atomic<bool> paused{false};
    std::atomic<bool> want_rgba{false};
    std::atomic<int> mirror_mode{0};
    std::atomic<int> rotation_override{-1};
    std::atomic<bool> refetch{false}; // turned or flipped by hand: the game takes the same frame again
    std::atomic<int> held{0}; // frames lent through the hand-off
    std::atomic<int64_t> opened_at{0};

    // stats (m)
    uint64_t captured = 0, delivered = 0, skipped = 0, last_taken = 0;
    std::deque<int64_t> times;
    double fps() const; // m held

    // owned by the control thread
    std::unique_ptr<Session> session;

    // controls cache (m)
    Controls ctl;

    // photo (m)
    bool photo_busy = false;
    std::function<void(const PhotoResult&)> photo_cb;
    uint64_t photo_serial = 0;

    // scan (m)
    std::atomic<bool> scanning{false};
    ScanOptions scan;
    std::function<void(const ScanResult&)> scan_cb;
    int64_t scan_next = 0;
    uint64_t scan_frame_id = 0;
    std::vector<Code> scan_last;
    int scan_missing = 0;
    uint64_t scan_serial = 0;

private:
    struct Pool;
    std::shared_ptr<Pool> pool_;
    DeviceDesc device_;
    std::function<void(const Event&)> cb_;
    FramePtr latest_;
    uint64_t next_id_ = 0;
};
using CameraPtr = std::shared_ptr<Camera>;

// ---------------------------------------------------------------------------------------------------------------------
// The engine
// ---------------------------------------------------------------------------------------------------------------------

class Engine {
public:
    static Engine& get();

    std::vector<DeviceDesc> devices();
    int open(const std::string& id, const OpenParams& p, int facing, int mirror, bool rgba, std::function<void(const Event&)> cb);
    int close(int handle);
    CameraPtr find(int handle);
    std::vector<int> handles();
    int open_count();
    void shutdown();

    void watch(std::function<void(const Event&)> cb);
    void unwatch();
    void devices_changed(); // backends: look again now (any thread)
    bool on_control_thread() const { return control_id_ == std::this_thread::get_id(); }

    int request_permission(std::function<void(int permission, const Error&)> cb);

    int set_test_devices(int count);
    int test_set_plugged(int index, bool plugged);

    // Runs f on the control thread with the camera's session (skipped when it is gone)
    void with_session(const CameraPtr& cam, std::function<void(Camera&, Session&)> f);
    void post(std::function<void()> f);

    int take_photo(const CameraPtr& cam, const PhotoRequest& r, std::function<void(const PhotoResult&)> cb);
    void finish_photo(const CameraPtr& cam, uint64_t serial, const PhotoResult& r);
    void scan_start(const CameraPtr& cam, const ScanOptions& o, std::function<void(const ScanResult&)> cb);
    void scan_stop(const CameraPtr& cam);
    void scan_buffer(std::vector<uint8_t> rgba, int w, int h, int formats, std::function<void(const ScanResult&)> cb);
    void vision_wake();

    void set_error(const std::string& s);
    int fail(int code, const std::string& s);
    std::string last_error();

private:
    Engine();
    Backend* backend_for(const std::string& id);
    void start_threads();
    void control_loop();
    void vision_loop();
    void open_on_control(CameraPtr cam);
    void check_devices();
    void save_frame(const CameraPtr& cam, uint64_t serial, PhotoRequest r);
    bool scan_due(int64_t now, int64_t& next_wake, std::vector<CameraPtr>& due);

    std::mutex m_;
    std::vector<std::unique_ptr<Backend>> backends_; // fixed after the constructor
    std::map<int, CameraPtr> cameras_;
    int next_handle_ = 1;
    std::string last_error_;

    std::function<void(const Event&)> watch_cb_;
    std::vector<DeviceDesc> known_;
    std::atomic<bool> check_now_{false};

    bool permission_busy_ = false;
    uint64_t permission_serial_ = 0;
    std::vector<std::function<void(int, const Error&)>> permission_cbs_;

    std::mutex cm_;
    std::condition_variable ccv_;
    std::deque<std::function<void()>> tasks_;
    bool stop_ = false;
    std::thread control_;
    std::atomic<std::thread::id> control_id_{};

    std::mutex vm_;
    std::condition_variable vcv_;
    std::deque<std::function<void()>> vision_tasks_;
    bool vstop_ = false, vkick_ = false;
    std::thread vision_;
    bool running_ = false;
};

// Backends that exist everywhere
class TestBackend;
std::unique_ptr<Backend> make_test_backend(TestBackend** out);
void test_backend_set_count(TestBackend* b, int count);
bool test_backend_plug(TestBackend* b, int index, bool plugged);
std::unique_ptr<Backend> make_published_backend(); // gmcamera_frame.h source_*

} // namespace gmcam
