// The device_camera_* functions: extgen's types on one side, the engine (src/core) on the other. The same file on every
// native platform.
#include "GMCamera_native.h"
#include "../core/cam_core.h"
#include <algorithm>
#include <cmath>
#include <cstring>

using namespace gm::wire;
using namespace gm_structs;
namespace en = gm_enums;
using gmcam::CameraPtr;
using gmcam::Engine;

// ---------------------------------------------------------------------------------------------------------------------
// Engine types -> GML structs
// ---------------------------------------------------------------------------------------------------------------------

static DeviceCameraInfo to_gml(const gmcam::DeviceDesc& d) {
    DeviceCameraInfo i{};
    i.id = d.id;
    i.name = d.name;
    i.facing = (en::DeviceCameraFacing)d.facing;
    i.has_torch = d.has_torch;
    for (auto& f : d.formats) {
        DeviceCameraFormat g{};
        g.width = f.width;
        g.height = f.height;
        g.fps_min = f.fps_min;
        g.fps_max = f.fps_max;
        g.pixel = f.pixel;
        i.formats.push_back(std::move(g));
    }
    return i;
}

static std::function<void(const gmcam::Event&)> event_callback(const GMFunction& cb) {
    return [cb](const gmcam::Event& e) {
        DeviceCameraEvent g{};
        g.type = (en::DeviceCameraEventType)e.type;
        g.camera = e.camera;
        g.error = e.error;
        g.message = e.message;
        g.width = e.width;
        g.height = e.height;
        g.fps = e.fps;
        if (e.device) g.device = to_gml(*e.device);
        cb.call(g);
    };
}

static CameraPtr need(int camera, const char* fn) {
    CameraPtr c = Engine::get().find(camera);
    if (!c) Engine::get().set_error(std::string(fn) + ": not an open camera");
    return c;
}
static int refuse(int code, const std::string& msg) { return Engine::get().fail(code, msg); }

// ---------------------------------------------------------------------------------------------------------------------
// General, permission, devices
// ---------------------------------------------------------------------------------------------------------------------

std::string device_camera_get_version() {
    return std::string("GMCamera ") + gmcam::kVersion + " (" + gmcam::platform_backend_name() + "; " + gmcam::scan_library() + ")";
}
std::string device_camera_last_error() { return Engine::get().last_error(); }
bool device_camera_is_supported() { return gmcam::platform_supported(); }
void device_camera_shutdown() { Engine::get().shutdown(); }
std::int32_t device_camera_get_open_count() { return Engine::get().open_count(); }
std::int32_t device_camera_set_test_devices(std::int32_t count) { return Engine::get().set_test_devices(count); }
std::int32_t device_camera_test_set_plugged(std::int32_t index, bool plugged) { return Engine::get().test_set_plugged(index, plugged); }

std::int32_t device_camera_get_permission() { return gmcam::platform_permission(); }

std::int32_t device_camera_request_permission(const GMFunction& callback) {
    return Engine::get().request_permission([cb = callback](int permission, const gmcam::Error& e) {
        DeviceCameraPermissionResult r{};
        r.success = permission == gmcam::kGranted && !e;
        r.permission = (en::DeviceCameraPermission)permission;
        r.error = e.code;
        r.message = e.message;
        cb.call(r);
    });
}

std::vector<DeviceCameraInfo> device_camera_get_devices() {
    std::vector<DeviceCameraInfo> v;
    for (auto& d : Engine::get().devices()) v.push_back(to_gml(d));
    return v;
}
std::int32_t device_camera_watch(const GMFunction& callback) {
    Engine::get().watch(event_callback(callback));
    return gmcam::kOk;
}
std::int32_t device_camera_unwatch() {
    Engine::get().unwatch();
    return gmcam::kOk;
}

// ---------------------------------------------------------------------------------------------------------------------
// Opening and closing
// ---------------------------------------------------------------------------------------------------------------------

std::int32_t device_camera_open(std::string_view device_id, const std::optional<DeviceCameraOptions>& options, const GMFunction& callback) {
    gmcam::OpenParams p;
    int facing = 0, mirror = 0;
    bool rgba = false;
    if (options) {
        p.width = options->width.value_or(p.width);
        p.height = options->height.value_or(p.height);
        p.fps = options->fps.value_or(p.fps);
        if (options->facing) facing = (int)*options->facing;
        if (options->mirror) mirror = (int)*options->mirror;
        rgba = options->rgba.value_or(false);
    }
    return Engine::get().open(std::string(device_id), p, facing, mirror, rgba, event_callback(callback));
}
std::int32_t device_camera_close(std::int32_t camera) { return Engine::get().close(camera); }

std::int32_t device_camera_get_state(std::int32_t camera) {
    CameraPtr c = Engine::get().find(camera);
    return c ? c->state.load() : gmcam::kClosed;
}
std::optional<DeviceCameraInfo> device_camera_get_device(std::int32_t camera) {
    CameraPtr c = need(camera, "device_camera_get_device");
    if (!c) return std::nullopt;
    return to_gml(c->device());
}

std::int32_t device_camera_set_paused(std::int32_t camera, bool paused) {
    CameraPtr c = need(camera, "device_camera_set_paused");
    if (!c) return gmcam::kInvalidHandle;
    if (c->state == gmcam::kStateFailed) return refuse(gmcam::kDisconnected, "device_camera_set_paused: the camera is gone");
    c->set_paused(paused);
    Engine::get().with_session(c, [paused](gmcam::Camera&, gmcam::Session& s) { s.set_paused(paused); });
    return gmcam::kOk;
}

std::optional<DeviceCameraStats> device_camera_get_stats(std::int32_t camera) {
    CameraPtr c = need(camera, "device_camera_get_stats");
    if (!c) return std::nullopt;
    std::lock_guard<std::mutex> l(c->m);
    DeviceCameraStats s{};
    s.captured = (double)c->captured;
    s.delivered = (double)c->delivered;
    s.skipped = (double)c->skipped;
    s.fps = c->fps();
    return s;
}

// ---------------------------------------------------------------------------------------------------------------------
// Picture
// ---------------------------------------------------------------------------------------------------------------------

double device_camera_get_frame_id(std::int32_t camera) {
    CameraPtr c = Engine::get().find(camera);
    auto f = c ? c->latest() : nullptr;
    return f ? (double)f->id : 0;
}
static std::int32_t upright_side(std::int32_t camera, bool want_width) {
    CameraPtr c = Engine::get().find(camera);
    auto f = c ? c->latest() : nullptr;
    if (!f) return 0;
    const bool turned = c->effective_rotation(f->rotation) % 180 != 0;
    return turned == want_width ? f->height : f->width;
}
std::int32_t device_camera_get_width(std::int32_t camera) { return upright_side(camera, true); }
std::int32_t device_camera_get_height(std::int32_t camera) { return upright_side(camera, false); }

std::int32_t device_camera_set_mirror(std::int32_t camera, std::int32_t mode) {
    CameraPtr c = need(camera, "device_camera_set_mirror");
    if (!c) return gmcam::kInvalidHandle;
    if (mode < 0 || mode > 2) return refuse(gmcam::kInvalidArgument, "device_camera_set_mirror: bad mode");
    c->mirror_mode = mode;
    c->refetch = true;
    return gmcam::kOk;
}
bool device_camera_is_mirrored(std::int32_t camera) {
    CameraPtr c = Engine::get().find(camera);
    return c && c->mirrored();
}
std::int32_t device_camera_set_rotation(std::int32_t camera, std::int32_t degrees) {
    CameraPtr c = need(camera, "device_camera_set_rotation");
    if (!c) return gmcam::kInvalidHandle;
    if (degrees != -1 && degrees != 0 && degrees != 90 && degrees != 180 && degrees != 270)
        return refuse(gmcam::kInvalidArgument, "device_camera_set_rotation: -1, 0, 90, 180 or 270");
    c->rotation_override = degrees;
    c->refetch = true;
    return gmcam::kOk;
}

double device_camera_read_rgba(std::int32_t camera, GMBuffer buffer, std::int32_t offset, bool mirrored) {
    CameraPtr c = need(camera, "device_camera_read_rgba");
    if (!c) return gmcam::kInvalidHandle;
    auto f = c->latest();
    if (!f) return 0;
    const std::int64_t bytes = (std::int64_t)f->width * f->height * 4;
    if (!buffer.data() || offset < 0 || offset + bytes > (std::int64_t)buffer.length())
        return refuse(gmcam::kInvalidArgument, "device_camera_read_rgba: the buffer needs " + std::to_string(bytes) + " bytes from offset");
    gmcam::frame_to_rgba_upright(*f, c->effective_rotation(f->rotation), mirrored && c->mirrored(), static_cast<std::uint8_t*>(buffer.data()) + offset);
    c->count_delivered(f->id);
    return (double)f->id;
}

std::int32_t __device_camera_fetch(std::int32_t camera, GMBuffer buffer, double after_id, bool as_rgba) {
    CameraPtr c = need(camera, "device_camera_update");
    if (!c) return 0;
    if (as_rgba) c->want_rgba = true; // the next frames are converted on the capture thread
    auto f = c->latest();
    if (!f) return 0;
    const bool again = c->refetch.load();
    if ((double)f->id <= after_id && !again) return 0;

    gmcam::Frame converted;
    const gmcam::Frame* src = f.get();
    if (as_rgba && f->format == gmcam::kNV12) {
        gmcam::nv12_to_rgba(*f, converted);
        src = &converted;
    }
    constexpr int kHeader = 64;
    const int w = src->width & ~3, h = src->height; // GameMaker's surfaces want rows of 4 bytes, also one byte per pixel
    const bool nv12 = src->format == gmcam::kNV12;
    const std::int64_t y_bytes = (std::int64_t)w * h * (nv12 ? 1 : 4), need_bytes = kHeader + y_bytes + (nv12 ? y_bytes / 2 : 0);
    if (!buffer.data() || (std::int64_t)buffer.length() < need_bytes) return (std::int32_t)-need_bytes;
    c->refetch = false;

    std::uint8_t* out = static_cast<std::uint8_t*>(buffer.data());
    std::memset(out, 0, kHeader);
    const double id = (double)f->id, seconds = (double)f->timestamp_ns / 1e9;
    const std::int32_t ints[9] = {w, h, src->format, c->effective_rotation(f->rotation), c->mirrored() ? 1 : 0, src->matrix,
                                  src->full_range ? 1 : 0, kHeader, nv12 ? (std::int32_t)(kHeader + y_bytes) : 0};
    std::memcpy(out, &id, 8);
    std::memcpy(out + 8, ints, sizeof(ints));
    std::memcpy(out + 48, &seconds, 8);
    const auto copy = [](const std::uint8_t* s, int stride, std::uint8_t* d, int row, int rows) {
        if (stride == row) { std::memcpy(d, s, (size_t)row * rows); return; }
        for (int y = 0; y < rows; y++) std::memcpy(d + (size_t)y * row, s + (std::ptrdiff_t)y * stride, (size_t)row);
    };
    copy(src->planes[0], src->strides[0], out + kHeader, nv12 ? w : w * 4, h);
    if (nv12) copy(src->planes[1], src->strides[1], out + kHeader + y_bytes, w, h / 2);
    c->count_delivered(f->id);
    return (std::int32_t)need_bytes;
}

double __device_camera_web(std::int32_t, std::int32_t) { return gmcam::kUnsupported; } // HTML5 only

// ---------------------------------------------------------------------------------------------------------------------
// Controls
// ---------------------------------------------------------------------------------------------------------------------

std::optional<DeviceCameraControls> device_camera_get_controls(std::int32_t camera) {
    CameraPtr c = need(camera, "device_camera_get_controls");
    if (!c) return std::nullopt;
    std::lock_guard<std::mutex> l(c->m);
    const gmcam::Controls& k = c->ctl;
    DeviceCameraControls g{};
    g.has_torch = k.has_torch; g.torch = k.torch;
    g.zoom_min = k.zoom_min; g.zoom_max = k.zoom_max; g.zoom = k.zoom;
    g.exposure_min = k.exposure_min; g.exposure_max = k.exposure_max; g.exposure = k.exposure;
    g.has_focus_point = k.has_focus_point; g.has_focus_lock = k.has_focus_lock;
    g.focus_mode = (en::DeviceCameraFocusMode)k.focus_mode;
    g.has_flash = k.has_flash;
    return g;
}

// Checks against the cached abilities, remembers the new value and sends it to the control thread
template <class Check, class Apply>
static std::int32_t control(std::int32_t camera, const char* fn, Check check, Apply apply) {
    CameraPtr c = need(camera, fn);
    if (!c) return gmcam::kInvalidHandle;
    const int st = c->state;
    if (st == gmcam::kOpening) return refuse(gmcam::kNotReady, std::string(fn) + ": the camera is still opening");
    if (st == gmcam::kStateFailed) return refuse(gmcam::kDisconnected, std::string(fn) + ": the camera is gone");
    gmcam::Error e;
    {
        std::lock_guard<std::mutex> l(c->m);
        e = check(c->ctl);
    }
    if (e) return refuse(e.code, std::string(fn) + ": " + e.message);
    const std::string name = fn;
    Engine::get().with_session(c, [apply, name](gmcam::Camera& cam, gmcam::Session& s) {
        if (gmcam::Error r = apply(s)) {
            Engine::get().set_error(name + ": " + r.message);
            const gmcam::Controls real = s.controls();
            std::lock_guard<std::mutex> l(cam.m);
            cam.ctl = real;
        }
    });
    return gmcam::kOk;
}

std::int32_t device_camera_set_torch(std::int32_t camera, bool on) {
    return control(camera, "device_camera_set_torch", [&](gmcam::Controls& k) -> gmcam::Error {
        if (!k.has_torch) return {gmcam::kUnsupported, "this camera has no torch"};
        k.torch = on;
        return {};
    }, [on](gmcam::Session& s) { return s.set_torch(on); });
}
std::int32_t device_camera_set_zoom(std::int32_t camera, double zoom) {
    auto z = std::make_shared<double>(zoom);
    return control(camera, "device_camera_set_zoom", [&](gmcam::Controls& k) -> gmcam::Error {
        if (!std::isfinite(zoom)) return {gmcam::kInvalidArgument, "bad zoom"};
        if (k.zoom_max <= k.zoom_min) return {gmcam::kUnsupported, "this camera can't zoom"};
        k.zoom = *z = std::clamp(zoom, k.zoom_min, k.zoom_max);
        return {};
    }, [z](gmcam::Session& s) { return s.set_zoom(*z); });
}
std::int32_t device_camera_set_exposure(std::int32_t camera, double ev) {
    auto v = std::make_shared<double>(ev);
    return control(camera, "device_camera_set_exposure", [&](gmcam::Controls& k) -> gmcam::Error {
        if (!std::isfinite(ev)) return {gmcam::kInvalidArgument, "bad value"};
        if (k.exposure_max <= k.exposure_min) return {gmcam::kUnsupported, "this camera has no exposure compensation"};
        k.exposure = *v = std::clamp(ev, k.exposure_min, k.exposure_max);
        return {};
    }, [v](gmcam::Session& s) { return s.set_exposure(*v); });
}
std::int32_t device_camera_set_focus_point(std::int32_t camera, double x, double y) {
    if (!(x >= 0 && x <= 1 && y >= 0 && y <= 1)) return refuse(gmcam::kInvalidArgument, "device_camera_set_focus_point: x and y must be 0 to 1");
    CameraPtr c = need(camera, "device_camera_set_focus_point");
    if (!c) return gmcam::kInvalidHandle;
    if (auto f = c->latest()) gmcam::shown_to_stored(c->effective_rotation(f->rotation), c->mirrored(), x, y);
    return control(camera, "device_camera_set_focus_point", [&](gmcam::Controls& k) -> gmcam::Error {
        if (!k.has_focus_point) return {gmcam::kUnsupported, "this camera can't focus on a point"};
        return {};
    }, [x, y](gmcam::Session& s) { return s.set_focus_point(x, y); });
}
std::int32_t device_camera_set_focus_mode(std::int32_t camera, std::int32_t mode) {
    if (mode < 0 || mode > 1) return refuse(gmcam::kInvalidArgument, "device_camera_set_focus_mode: bad mode");
    return control(camera, "device_camera_set_focus_mode", [&](gmcam::Controls& k) -> gmcam::Error {
        if (!k.has_focus_lock) return {gmcam::kUnsupported, "this camera can't lock its focus"};
        k.focus_mode = mode;
        return {};
    }, [mode](gmcam::Session& s) { return s.set_focus_mode(mode); });
}

// ---------------------------------------------------------------------------------------------------------------------
// Photos
// ---------------------------------------------------------------------------------------------------------------------

std::int32_t __device_camera_take_photo(std::int32_t camera, std::string_view name, std::string_view full_path,
                                        const std::optional<DeviceCameraPhotoOptions>& options, const GMFunction& callback) {
    const std::string shown(name);
    auto answer = [cb = callback, camera, shown](const gmcam::PhotoResult& p) {
        DeviceCameraPhoto g{};
        g.success = !p.error;
        g.error = p.error.code;
        g.message = p.error.message;
        g.camera = camera;
        g.path = shown;
        g.width = p.width;
        g.height = p.height;
        g.size = (std::int32_t)p.size;
        cb.call(g);
    };
    auto no = [&](int code, const std::string& msg) {
        gmcam::PhotoResult p;
        p.error = {code, msg};
        answer(p);
        return refuse(code, "device_camera_take_photo: " + msg);
    };
    CameraPtr c = Engine::get().find(camera);
    if (!c) return no(gmcam::kInvalidHandle, "not an open camera");
    if (c->state == gmcam::kOpening) return no(gmcam::kNotReady, "the camera is still opening");
    if (c->state == gmcam::kStateFailed) return no(gmcam::kDisconnected, "the camera is gone");
    gmcam::PhotoRequest r;
    r.path = std::string(full_path);
    std::string low = r.path;
    for (char& ch : low) if (ch >= 'A' && ch <= 'Z') ch = (char)(ch + 32);
    auto ends = [&](const char* e) { const size_t n = std::strlen(e); return low.size() > n && low.compare(low.size() - n, n, e) == 0; };
    if (!ends(".jpg") && !ends(".jpeg") && !ends(".png")) return no(gmcam::kInvalidArgument, "the path must end in .jpg, .jpeg or .png");
    if (options) {
        r.quality = std::clamp(options->quality.value_or(90), 1, 100);
        if (options->flash) r.flash = (int)*options->flash;
        r.from_video = options->from_video.value_or(false);
        r.mirrored = options->mirrored.value_or(false) && c->mirrored();
    }
    if (Engine::get().take_photo(c, r, answer) == gmcam::kBusy) return no(gmcam::kBusy, "this camera is already taking a photo");
    return gmcam::kOk;
}

std::int32_t __device_camera_photo_read(GMBuffer) { return gmcam::kUnsupported; } // HTML5 only: there the file is written by GML

// ---------------------------------------------------------------------------------------------------------------------
// Codes
// ---------------------------------------------------------------------------------------------------------------------

static std::function<void(const gmcam::ScanResult&)> scan_callback(const GMFunction& cb) {
    return [cb](const gmcam::ScanResult& r) {
        DeviceCameraScan g{};
        g.success = !r.error;
        g.error = r.error.code;
        g.message = r.error.message;
        g.camera = r.camera;
        for (auto& c : r.codes) {
            DeviceCameraCodeInfo i{};
            i.format = c.format;
            i.text = c.text;
            i.corners.assign(c.corners, c.corners + 8);
            g.codes.push_back(std::move(i));
        }
        cb.call(g);
    };
}

std::int32_t device_camera_scan_start(std::int32_t camera, const std::optional<DeviceCameraScanOptions>& options, const GMFunction& callback) {
    CameraPtr c = need(camera, "device_camera_scan_start");
    if (!c) return gmcam::kInvalidHandle;
    if (c->state == gmcam::kStateFailed) return refuse(gmcam::kDisconnected, "device_camera_scan_start: the camera is gone");
    gmcam::ScanOptions o;
    if (options) {
        o.formats = options->formats.value_or(0);
        o.interval_ms = std::max(30, options->interval_ms.value_or(150));
        o.x = options->region_x.value_or(0);
        o.y = options->region_y.value_or(0);
        o.w = options->region_w.value_or(1 - o.x);
        o.h = options->region_h.value_or(1 - o.y);
        o.thorough = options->thorough.value_or(true);
        o.follow = options->follow.value_or(false);
    }
    if (o.formats < 0 || o.formats > 16383) return refuse(gmcam::kInvalidArgument, "device_camera_scan_start: bad formats");
    if (!(o.x >= 0 && o.y >= 0 && o.w > 0 && o.h > 0 && o.x + o.w <= 1.0001 && o.y + o.h <= 1.0001))
        return refuse(gmcam::kInvalidArgument, "device_camera_scan_start: the region must be inside 0 to 1");
    Engine::get().scan_start(c, o, scan_callback(callback));
    return gmcam::kOk;
}
std::int32_t device_camera_scan_stop(std::int32_t camera) {
    CameraPtr c = need(camera, "device_camera_scan_stop");
    if (!c) return gmcam::kInvalidHandle;
    Engine::get().scan_stop(c);
    return gmcam::kOk;
}

std::int32_t device_camera_scan_buffer(GMBuffer buffer, std::int32_t offset, std::int32_t width, std::int32_t height, std::int32_t formats, const GMFunction& callback) {
    auto cb = scan_callback(callback);
    auto no = [&](const std::string& msg) {
        gmcam::ScanResult r;
        r.error = {gmcam::kInvalidArgument, msg};
        cb(r);
        return refuse(gmcam::kInvalidArgument, "device_camera_scan_buffer: " + msg);
    };
    if (width < 16 || height < 16 || width > 16384 || height > 16384) return no("width and height must be 16 to 16384");
    if (formats < 0 || formats > 16383) return no("bad formats");
    const std::int64_t bytes = (std::int64_t)width * height * 4;
    if (!buffer.data() || offset < 0 || offset + bytes > (std::int64_t)buffer.length()) return no("the buffer is smaller than width * height * 4");
    const auto* p = static_cast<const std::uint8_t*>(buffer.data()) + offset;
    Engine::get().scan_buffer(std::vector<std::uint8_t>(p, p + bytes), width, height, formats, cb);
    return gmcam::kOk;
}
