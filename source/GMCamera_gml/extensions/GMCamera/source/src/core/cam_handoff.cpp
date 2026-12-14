// The native frame hand-off (include/gmcamera_frame.h) and the cameras other extensions publish through it.
#include "cam_core.h"
#define GMCAMERA_BUILD
#include "../../include/gmcamera_frame.h"
#include <algorithm>
#include <cstring>

namespace gmcam {

// ---------------------------------------------------------------------------------------------------------------------
// Published sources: "ext:<id>"
// ---------------------------------------------------------------------------------------------------------------------

namespace {

struct Source {
    int handle = 0;
    DeviceDesc desc;
    std::weak_ptr<Camera> user;
    uint64_t session = 0;
};

// Plain functions and a static that is never destroyed: other extensions may call while the game is closing
struct Sources {
    std::mutex m;
    std::map<int, Source> list;
    int next = 1;
    uint64_t next_session = 1;
    int pushing = 0;
    std::condition_variable idle;
};
Sources& sources() {
    static Sources* s = new Sources();
    return *s;
}

struct PublishedSession : Session {
    uint64_t serial;
    explicit PublishedSession(uint64_t s) : serial(s) {}
    ~PublishedSession() override {
        Sources& s = sources();
        std::unique_lock<std::mutex> l(s.m);
        for (auto& e : s.list)
            if (e.second.session == serial) { e.second.session = 0; e.second.user.reset(); }
        s.idle.wait(l, [&] { return s.pushing == 0; }); // no deliver() after this destructor
    }
};

struct PublishedBackend : Backend {
    bool owns(const std::string& id) const override { return id.compare(0, 4, "ext:") == 0; }
    std::vector<DeviceDesc> devices() override {
        Sources& s = sources();
        std::lock_guard<std::mutex> l(s.m);
        std::vector<DeviceDesc> v;
        for (auto& e : s.list) v.push_back(e.second.desc);
        return v;
    }
    std::unique_ptr<Session> open(const std::string& id, const OpenParams&, std::shared_ptr<Camera> cam, Error& err) override {
        Sources& s = sources();
        std::lock_guard<std::mutex> l(s.m);
        for (auto& e : s.list) {
            if (e.second.desc.id != id) continue;
            e.second.user = cam;
            e.second.session = s.next_session++;
            return std::make_unique<PublishedSession>(e.second.session);
        }
        err = {kNotFound, "that source is gone"};
        return nullptr;
    }
};

} // namespace

std::unique_ptr<Backend> make_published_backend() { return std::make_unique<PublishedBackend>(); }

// ---------------------------------------------------------------------------------------------------------------------
// The table
// ---------------------------------------------------------------------------------------------------------------------

namespace {

// What GMCameraFrame.internal_ref points to
struct Lease {
    FramePtr frame;
    CameraPtr camera;
};

int32_t lend(const CameraPtr& cam, FramePtr f, GMCameraFrame* out) {
    if (cam->held.fetch_add(1) >= GMCAMERA_MAX_HELD) {
        cam->held.fetch_sub(1);
        return GMCAMERA_TOO_MANY_HELD;
    }
    const uint32_t size = out->struct_size;
    std::memset(out, 0, sizeof(*out));
    out->struct_size = size;
    out->camera = cam->handle;
    out->id = f->id;
    out->timestamp_ns = f->timestamp_ns;
    out->width = f->width;
    out->height = f->height;
    out->format = f->format;
    out->rotation = cam->effective_rotation(f->rotation);
    out->mirrored = cam->mirrored() ? 1 : 0;
    out->facing = cam->device().facing;
    out->matrix = f->matrix;
    out->full_range = f->full_range ? 1 : 0;
    out->plane_count = f->format == kNV12 ? 2 : 1;
    for (int i = 0; i < out->plane_count; i++) { out->planes[i] = f->planes[i]; out->strides[i] = f->strides[i]; }
    out->native_buffer = f->native_buffer;
    out->internal_ref = new Lease{std::move(f), cam};
    return GMCAMERA_OK;
}

int32_t api_acquire_latest(int32_t camera, uint64_t after_id, GMCameraFrame* out) {
    if (!out || out->struct_size < sizeof(GMCameraFrame)) return GMCAMERA_INVALID_ARGUMENT;
    CameraPtr cam = Engine::get().find(camera);
    if (!cam) return GMCAMERA_INVALID_CAMERA;
    FramePtr f = cam->latest();
    if (!f || f->id <= after_id) return GMCAMERA_NO_NEW_FRAME;
    return lend(cam, std::move(f), out);
}

int32_t api_wait_frame(int32_t camera, uint64_t after_id, int32_t timeout_ms, GMCameraFrame* out) {
    if (!out || out->struct_size < sizeof(GMCameraFrame)) return GMCAMERA_INVALID_ARGUMENT;
    CameraPtr cam = Engine::get().find(camera);
    if (!cam) return GMCAMERA_INVALID_CAMERA;
    bool closed = false;
    FramePtr f = cam->wait_newer(after_id, timeout_ms, closed);
    if (closed) return GMCAMERA_INVALID_CAMERA;
    if (!f) return GMCAMERA_TIMEOUT;
    return lend(cam, std::move(f), out);
}

void api_release(GMCameraFrame* frame) {
    if (!frame || !frame->internal_ref) return;
    auto* lease = static_cast<Lease*>(frame->internal_ref);
    frame->internal_ref = nullptr;
    frame->native_buffer = nullptr;
    for (auto& p : frame->planes) p = nullptr;
    lease->camera->held.fetch_sub(1);
    delete lease;
}

int64_t api_convert(const GMCameraFrame* frame, int32_t mirror, uint8_t* out, int64_t capacity) {
    if (!frame || !frame->planes[0]) return GMCAMERA_INVALID_ARGUMENT;
    if (frame->rotation != 0 && frame->rotation != 90 && frame->rotation != 180 && frame->rotation != 270) return GMCAMERA_INVALID_ARGUMENT;
    if (frame->format != kNV12 && frame->format != kRGBA8) return GMCAMERA_INVALID_ARGUMENT;
    const int64_t need = (int64_t)frame->width * frame->height * 4;
    if (!out || capacity < need) return need;
    Frame f;
    f.width = frame->width;
    f.height = frame->height;
    f.format = frame->format;
    f.matrix = frame->matrix;
    f.full_range = frame->full_range != 0;
    for (int i = 0; i < 2; i++) { f.planes[i] = frame->planes[i]; f.strides[i] = frame->strides[i]; }
    frame_to_rgba_upright(f, frame->rotation, mirror != 0, out);
    return need;
}

int32_t api_open_cameras(int32_t* out, int32_t capacity) {
    const std::vector<int> v = Engine::get().handles();
    for (size_t i = 0; out && i < v.size() && (int32_t)i < capacity; i++) out[i] = v[i];
    return (int32_t)v.size();
}

int32_t api_source_create(const char* id, const char* name, int32_t facing, int32_t width, int32_t height, int32_t fps) {
    if (!id || !*id || facing < 0 || facing > 3 || width < 16 || height < 16 || width > 8192 || height > 8192) return GMCAMERA_INVALID_ARGUMENT;
    Sources& s = sources();
    int handle;
    {
        std::lock_guard<std::mutex> l(s.m);
        const std::string full = std::string("ext:") + id;
        for (auto& e : s.list)
            if (e.second.desc.id == full) return GMCAMERA_INVALID_ARGUMENT;
        Source src;
        handle = src.handle = s.next++;
        src.desc.id = full;
        src.desc.name = name && *name ? name : id;
        src.desc.facing = facing;
        PictureFormat pf;
        pf.width = width;
        pf.height = height;
        pf.fps_min = pf.fps_max = std::max(1, fps);
        src.desc.formats.push_back(pf);
        s.list[handle] = src;
    }
    Engine::get().devices_changed();
    return handle;
}

int32_t api_source_push(int32_t source, const GMCameraSourceFrame* fr) {
    Sources& s = sources();
    CameraPtr cam;
    {
        std::lock_guard<std::mutex> l(s.m);
        auto it = s.list.find(source);
        if (it == s.list.end()) return GMCAMERA_INVALID_CAMERA;
        if (!fr || fr->struct_size < sizeof(GMCameraSourceFrame) || !fr->planes[0] || fr->width < 16 || fr->height < 16 ||
            fr->width > 8192 || fr->height > 8192 || (fr->width & 1) || (fr->height & 1) || fr->rotation % 90 != 0)
            return GMCAMERA_INVALID_ARGUMENT;
        if (fr->format == GMCAMERA_FORMAT_NV12) {
            if (!fr->planes[1] || fr->strides[0] < fr->width || fr->strides[1] < fr->width) return GMCAMERA_INVALID_ARGUMENT;
        } else if (fr->format == GMCAMERA_FORMAT_RGBA8) {
            if (fr->strides[0] < fr->width * 4) return GMCAMERA_INVALID_ARGUMENT;
        } else {
            return GMCAMERA_INVALID_ARGUMENT;
        }
        cam = it->second.user.lock();
        if (!cam || cam->paused) return GMCAMERA_NO_NEW_FRAME;
        s.pushing++;
    }
    RawFrame raw;
    raw.width = fr->width;
    raw.height = fr->height;
    raw.layout = fr->format == GMCAMERA_FORMAT_NV12 ? Layout::NV12 : Layout::RGBA;
    for (int i = 0; i < 2; i++) { raw.planes[i] = fr->planes[i]; raw.strides[i] = fr->strides[i]; }
    raw.rotation = fr->rotation;
    raw.matrix = fr->matrix;
    raw.full_range = fr->full_range != 0;
    raw.timestamp_ns = fr->timestamp_ns;
    cam->deliver(raw);
    {
        std::lock_guard<std::mutex> l(s.m);
        s.pushing--;
    }
    s.idle.notify_all();
    return GMCAMERA_OK;
}

void api_source_destroy(int32_t source) {
    Sources& s = sources();
    CameraPtr cam;
    {
        std::lock_guard<std::mutex> l(s.m);
        auto it = s.list.find(source);
        if (it == s.list.end()) return;
        cam = it->second.user.lock();
        s.list.erase(it);
    }
    if (cam) cam->disconnected("the source was removed");
    Engine::get().devices_changed();
}

const GMCameraFrameAPI kApi = {
    sizeof(GMCameraFrameAPI), GMCAMERA_FRAME_API_VERSION,
    api_acquire_latest, api_wait_frame, api_release, api_convert, api_open_cameras,
    api_source_create, api_source_push, api_source_destroy,
};

} // namespace
} // namespace gmcam

extern "C" const GMCameraFrameAPI* gmcamera_get_frame_api(uint32_t version) {
    return version >= 1 && version <= GMCAMERA_FRAME_API_VERSION ? &gmcam::kApi : nullptr;
}
