// Windows (Media Foundation), macOS (AVFoundation) and Linux (V4L2) through SDL 3's camera subsystem.
//
// SDL gives the devices, their formats and the frames. Added here: the choice of the format (SDL picks the pixel format
// before the frame rate, which gives 10 fps on many webcams), hot-plug, stable ids and the newest frame instead of the
// oldest one.
#include "../core/cam_core.h"
#include "sdl_platform.h"
#define SDL_MAIN_HANDLED // the runner owns main()
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cmath>
#include <cstring>

// third_party/SDL/src/camera/SDL_camera.c, "GMCamera additions"
extern "C" {
void GMCamera_SDL_SetFrameNotify(void (*notify)(SDL_Camera* device));
void GMCamera_SDL_DetectDevices(void);
bool GMCamera_SDL_WithHandle(SDL_CameraID id, void (*fn)(void* handle, void* userdata), void* userdata);
void GMCamera_SDL_Disconnected(SDL_CameraID id);
bool GMCamera_SDL_IsZombie(SDL_Camera* device);
}

namespace gmcam {

namespace {

const char* pixel_name(SDL_PixelFormat f) {
    switch (f) {
    case SDL_PIXELFORMAT_NV12: return "NV12";
    case SDL_PIXELFORMAT_NV21: return "NV21";
    case SDL_PIXELFORMAT_YUY2: return "YUY2";
    case SDL_PIXELFORMAT_UYVY: return "UYVY";
    case SDL_PIXELFORMAT_YVYU: return "YVYU";
    case SDL_PIXELFORMAT_YV12: return "YV12";
    case SDL_PIXELFORMAT_IYUV: return "I420";
    case SDL_PIXELFORMAT_P010: return "P010";
    case SDL_PIXELFORMAT_MJPG: return "MJPG";
    case SDL_PIXELFORMAT_RGB24: return "RGB24";
    case SDL_PIXELFORMAT_BGR24: return "BGR24";
    case SDL_PIXELFORMAT_RGBA32: case SDL_PIXELFORMAT_RGBX32: return "RGBA";
    case SDL_PIXELFORMAT_BGRA32: case SDL_PIXELFORMAT_BGRX32: return "BGRA";
    default: return "other";
    }
}
double spec_fps(const SDL_CameraSpec& s) {
    return s.framerate_denominator ? (double)s.framerate_numerator / s.framerate_denominator : 0;
}

struct Entry {
    DeviceDesc desc;
    SDL_CameraID sdl = 0;
    std::vector<SDL_CameraSpec> specs;
};

// Lower is better
double cost(const SDL_CameraSpec& s, const OpenParams& p) {
    const double aspect = std::fabs(std::log((double)s.width / s.height) - std::log((double)p.width / p.height));
    const double area = std::log((double)s.width * s.height) - std::log((double)p.width * p.height);
    const double fps = spec_fps(s);
    double c = aspect * 4 + (area < 0 ? -area * 2 : area * 1.2);
    if (fps > 0) c += fps < p.fps * 0.98 ? (p.fps - fps) / p.fps * 3 : (fps - p.fps) / p.fps * 0.3;
    switch (s.format) { // what is cheapest for us
    case SDL_PIXELFORMAT_NV12: break;
    case SDL_PIXELFORMAT_YUY2: case SDL_PIXELFORMAT_UYVY: case SDL_PIXELFORMAT_IYUV: case SDL_PIXELFORMAT_YV12: case SDL_PIXELFORMAT_NV21: c += 0.02; break;
    case SDL_PIXELFORMAT_MJPG: c += 0.15; break; // a JPEG per frame to decode
    case SDL_PIXELFORMAT_BGRA32: case SDL_PIXELFORMAT_BGRX32: case SDL_PIXELFORMAT_RGBA32: case SDL_PIXELFORMAT_RGBX32: c += 0.05; break;
    default: c += 0.3; break;
    }
    return c;
}

class SdlBackend;

// Who waits for which SDL camera (the notify callback has no user data)
std::mutex g_wait_m;
std::condition_variable g_wait_cv;
std::map<SDL_Camera*, uint64_t> g_frames;
void on_sdl_frame(SDL_Camera* c) {
    { std::lock_guard<std::mutex> l(g_wait_m); g_frames[c]++; }
    g_wait_cv.notify_all();
}

struct SdlSession : Session {
    SDL_Camera* sdl;
    std::string id;
    std::shared_ptr<Camera> cam;
    std::atomic<bool> stop{false}, hold{false};
    std::vector<uint8_t> scratch;
    std::thread thread;

    SdlSession(SDL_Camera* s, std::string device, std::shared_ptr<Camera> c) : sdl(s), id(std::move(device)), cam(std::move(c)) {
        thread = std::thread([this] { pump(); });
    }
    ~SdlSession() override {
        stop = true;
        { std::lock_guard<std::mutex> l(g_wait_m); }
        g_wait_cv.notify_all();
        if (thread.joinable()) thread.join();
        SDL_CloseCamera(sdl);
        std::lock_guard<std::mutex> l(g_wait_m);
        g_frames.erase(sdl);
    }
    void set_paused(bool p) override { hold = p; }

    void pump() {
        uint64_t seen = 0;
        int64_t last = now_ns();
        for (;;) {
            bool fresh;
            {
                std::unique_lock<std::mutex> l(g_wait_m);
                fresh = g_wait_cv.wait_for(l, std::chrono::milliseconds(500), [&] { return stop || g_frames[sdl] != seen; });
                seen = g_frames[sdl];
            }
            if (stop) return;
            if (GMCamera_SDL_IsZombie(sdl)) { cam->disconnected("the camera was unplugged, or the system took it away"); return; }
            if (SDL_GetCameraPermissionState(sdl) == SDL_CAMERA_PERMISSION_STATE_DENIED) {
                cam->disconnected("the player or the system does not allow the camera", kPermissionDenied);
                return;
            }
            // SDL gives the oldest frame first: take all, keep the newest
            SDL_Surface* newest = nullptr;
            Uint64 stamp = 0;
            while (fresh) {
                Uint64 t = 0;
                SDL_Surface* s = SDL_AcquireCameraFrame(sdl, &t);
                if (!s) break;
                if (newest) SDL_ReleaseCameraFrame(sdl, newest);
                newest = s;
                stamp = t;
            }
            if (newest) {
                last = now_ns();
                if (!hold) deliver(newest, stamp);
                SDL_ReleaseCameraFrame(sdl, newest);
            } else if (now_ns() - last > 1500000000LL) {
                last = now_ns();
                if (!sdl_platform_present(id)) { cam->disconnected("the camera was unplugged"); return; }
            }
        }
    }

    void deliver(SDL_Surface* s, Uint64 stamp) {
        RawFrame r;
        r.width = s->w;
        r.height = s->h;
        r.timestamp_ns = (int64_t)stamp;
        const int turn = (int)std::lround(SDL_GetFloatProperty(SDL_GetSurfaceProperties(s), SDL_PROP_SURFACE_ROTATION_FLOAT, 0) / 90.0f) * 90;
        r.rotation = ((turn % 360) + 360) % 360;
        const SDL_Colorspace cs = SDL_GetSurfaceColorspace(s);
        r.matrix = SDL_COLORSPACEMATRIX(cs) == SDL_MATRIX_COEFFICIENTS_BT709 ? kBT709 : kBT601;
        r.full_range = SDL_COLORSPACERANGE(cs) == SDL_COLOR_RANGE_FULL;
        auto* px = static_cast<const uint8_t*>(s->pixels);
        r.planes[0] = px;
        r.strides[0] = s->pitch;
        const int half = (s->pitch + 1) / 2, ch = (s->h + 1) / 2;
        switch (s->format) {
        case SDL_PIXELFORMAT_NV12: case SDL_PIXELFORMAT_NV21:
            r.layout = s->format == SDL_PIXELFORMAT_NV12 ? Layout::NV12 : Layout::NV21;
            r.planes[1] = px + (ptrdiff_t)s->pitch * s->h;
            r.strides[1] = s->pitch;
            break;
        case SDL_PIXELFORMAT_IYUV: case SDL_PIXELFORMAT_YV12: {
            r.layout = Layout::I420;
            const uint8_t* a = px + (ptrdiff_t)s->pitch * s->h;
            const uint8_t* b = a + (ptrdiff_t)half * ch;
            r.planes[1] = s->format == SDL_PIXELFORMAT_IYUV ? a : b;
            r.planes[2] = s->format == SDL_PIXELFORMAT_IYUV ? b : a;
            r.strides[1] = r.strides[2] = half;
            break;
        }
        case SDL_PIXELFORMAT_YUY2: r.layout = Layout::YUY2; break;
        case SDL_PIXELFORMAT_UYVY: r.layout = Layout::UYVY; break;
        case SDL_PIXELFORMAT_RGBA32: case SDL_PIXELFORMAT_RGBX32: r.layout = Layout::RGBA; break;
        case SDL_PIXELFORMAT_BGRA32: case SDL_PIXELFORMAT_BGRX32: r.layout = Layout::BGRA; break;
        case SDL_PIXELFORMAT_ARGB32: case SDL_PIXELFORMAT_XRGB32: r.layout = Layout::ARGB; break;
        case SDL_PIXELFORMAT_ABGR32: case SDL_PIXELFORMAT_XBGR32: r.layout = Layout::ABGR; break;
        case SDL_PIXELFORMAT_RGB24: r.layout = Layout::RGB24; break;
        case SDL_PIXELFORMAT_BGR24: r.layout = Layout::BGR24; break;
        case SDL_PIXELFORMAT_MJPG: {
            scratch.resize((size_t)s->w * s->h + (size_t)((s->w + 1) / 2 * 2) * ch);
            if (!SDL_ConvertPixels(s->w, s->h, s->format, s->pixels, s->pitch, SDL_PIXELFORMAT_NV12, scratch.data(), s->w)) return; // a torn JPEG: skip it
            r.layout = Layout::NV12;
            r.planes[0] = scratch.data();
            r.planes[1] = scratch.data() + (size_t)s->w * s->h;
            r.strides[0] = r.strides[1] = s->w;
            r.matrix = kBT601; // JPEG always is
            r.full_range = true;
            break;
        }
        default: {
            scratch.resize((size_t)s->w * s->h * 4);
            if (!SDL_ConvertPixelsAndColorspace(s->w, s->h, s->format, cs, 0, s->pixels, s->pitch, SDL_PIXELFORMAT_RGBA32, SDL_COLORSPACE_SRGB, 0, scratch.data(), s->w * 4)) return;
            r.layout = Layout::RGBA;
            r.planes[0] = scratch.data();
            r.strides[0] = s->w * 4;
            break;
        }
        }
        cam->deliver(r);
    }
};

class SdlBackend : public Backend {
    std::mutex m;
    std::condition_variable cv;
    std::vector<Entry> list;
    bool listed = false; // the list is there (also when SDL failed and it is empty)
    bool ready = false;  // SDL runs (control thread)
    bool watching_ = false, has_events_ = false;
    int64_t next_look_ = 0;

public:
    bool owns(const std::string& id) const override { return id.compare(0, 5, "test:") != 0 && id.compare(0, 4, "ext:") != 0; }
    bool needs_permission() const override { return true; }

    // The first call waits for SDL (up to half a second); then it is a copy of the list
    std::vector<DeviceDesc> devices() override {
        if (Engine::get().on_control_thread()) {
            start();
        } else {
            bool wait;
            { std::lock_guard<std::mutex> l(m); wait = !listed; }
            if (wait) Engine::get().post([this] { start(); });
        }
        std::unique_lock<std::mutex> l(m);
        cv.wait_for(l, std::chrono::seconds(5), [&] { return listed; });
        std::vector<DeviceDesc> v;
        for (auto& e : list) v.push_back(e.desc);
        return v;
    }

    std::unique_ptr<Session> open(const std::string& id, const OpenParams& p, std::shared_ptr<Camera> cam, Error& err) override {
        start();
        Entry e;
        {
            std::lock_guard<std::mutex> l(m);
            for (auto& x : list) if (x.desc.id == id) e = x;
        }
        if (!e.sdl) { err = {kNotFound, "the camera is gone"}; return nullptr; }
        const SDL_CameraSpec* best = nullptr;
        for (auto& s : e.specs) if (!best || cost(s, p) < cost(*best, p)) best = &s;
        SDL_Camera* c = SDL_OpenCamera(e.sdl, best);
        if (!c) {
            const std::string why = SDL_GetError();
            if (platform_permission() != kGranted) err = {kPermissionDenied, "the camera is not allowed for this game (change it in the system's settings)"};
            else if (!sdl_platform_present(id)) err = {kNotFound, "the camera is gone"};
            else err = {kOpenFailed, "the camera did not start; another program may be using it (" + why + ")"};
            return nullptr;
        }
        if (best) cam->set_fps(spec_fps(*best));
        return std::make_unique<SdlSession>(c, id, std::move(cam));
    }

    void refresh(bool watching) override {
        if (!ready) { if (watching) start(); else return; }
        if (watching != watching_) {
            watching_ = watching;
            if (watching) has_events_ = sdl_platform_watch([] { Engine::get().devices_changed(); });
            else sdl_platform_unwatch();
        } else if (watching && has_events_ && now_ns() < next_look_) {
            return; // the system tells; a slow look anyway in case it doesn't
        }
        next_look_ = now_ns() + (has_events_ ? 10000000000LL : 0);
        look();
    }

    void devices_changed() override { next_look_ = 0; }

    void shutdown() override {
        if (!ready) return;
        if (watching_) sdl_platform_unwatch();
        watching_ = false;
        SDL_QuitSubSystem(SDL_INIT_CAMERA);
        SDL_Quit();
        sdl_platform_thread_end();
        ready = false;
        std::lock_guard<std::mutex> l(m);
        list.clear();
        listed = false;
    }

private:
    void start() { // control thread
        if (ready) return;
        sdl_platform_thread_begin();
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
        SDL_SetLogPriorities(SDL_LOG_PRIORITY_CRITICAL);
        ready = SDL_InitSubSystem(SDL_INIT_CAMERA);
        if (!ready) {
            Engine::get().set_error(std::string("the system's cameras can't be used: ") + SDL_GetError());
            sdl_platform_thread_end();
        } else {
            GMCamera_SDL_SetFrameNotify(on_sdl_frame);
            look(false);
        }
        { std::lock_guard<std::mutex> l(m); listed = true; }
        cv.notify_all();
    }

    void look(bool again = true) {
        if (again) GMCamera_SDL_DetectDevices();
        int n = 0;
        SDL_CameraID* ids = SDL_GetCameras(&n);
        std::vector<Entry> now;
        std::vector<SDL_CameraID> gone;
        for (int i = 0; ids && i < n; i++) {
            Entry e;
            e.sdl = ids[i];
            std::string id;
            GMCamera_SDL_WithHandle(ids[i], [](void* handle, void* out) { *static_cast<std::string*>(out) = sdl_platform_device_id(handle); }, &id);
            if (id.empty()) id = "camera" + std::to_string(i);
            if (again && !sdl_platform_present(id)) { gone.push_back(ids[i]); continue; }
            {
                std::lock_guard<std::mutex> l(m);
                for (auto& old : list) if (old.sdl == ids[i]) e = old;
            }
            if (e.desc.id.empty()) describe(e, id);
            now.push_back(std::move(e));
        }
        SDL_free(ids);
        {
            std::lock_guard<std::mutex> l(m);
            list = std::move(now);
        }
        for (SDL_CameraID id : gone) GMCamera_SDL_Disconnected(id); // an open one notices by itself (IsZombie)
    }

    static void describe(Entry& e, const std::string& id) {
        e.desc.id = id;
        const char* name = SDL_GetCameraName(e.sdl);
        e.desc.name = name ? name : "Camera";
        switch (SDL_GetCameraPosition(e.sdl)) {
        case SDL_CAMERA_POSITION_FRONT_FACING: e.desc.facing = kFront; break;
        case SDL_CAMERA_POSITION_BACK_FACING: e.desc.facing = kBack; break;
        default: e.desc.facing = sdl_platform_facing(id); break;
        }
        int n = 0;
        SDL_CameraSpec** specs = SDL_GetCameraSupportedFormats(e.sdl, &n);
        for (int i = 0; specs && i < n; i++) {
            const SDL_CameraSpec& s = *specs[i];
            if (s.width < 16 || s.height < 16) continue;
            e.specs.push_back(s);
            const double fps = spec_fps(s);
            const std::string px = pixel_name(s.format);
            auto it = std::find_if(e.desc.formats.begin(), e.desc.formats.end(), [&](const PictureFormat& f) {
                return f.width == s.width && f.height == s.height && f.pixel == px;
            });
            if (it != e.desc.formats.end()) {
                it->fps_min = std::min(it->fps_min, fps);
                it->fps_max = std::max(it->fps_max, fps);
            } else {
                PictureFormat f;
                f.width = s.width; f.height = s.height; f.fps_min = f.fps_max = fps; f.pixel = px;
                e.desc.formats.push_back(f);
            }
        }
        SDL_free(specs);
        std::stable_sort(e.desc.formats.begin(), e.desc.formats.end(), [](const PictureFormat& a, const PictureFormat& b) {
            return (int64_t)a.width * a.height > (int64_t)b.width * b.height;
        });
    }
};

} // namespace

std::unique_ptr<Backend> make_platform_backend() { return std::make_unique<SdlBackend>(); }

const char* platform_backend_name() {
    static const std::string s = [] {
        const int v = SDL_GetVersion();
        return "SDL " + std::to_string(SDL_VERSIONNUM_MAJOR(v)) + "." + std::to_string(SDL_VERSIONNUM_MINOR(v)) + "." +
               std::to_string(SDL_VERSIONNUM_MICRO(v)) + ", " + SDL_GetPlatform();
    }();
    return s.c_str();
}
bool platform_supported() { return true; }

} // namespace gmcam
