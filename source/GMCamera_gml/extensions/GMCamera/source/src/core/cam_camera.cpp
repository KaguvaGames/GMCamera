// Camera: one open camera. The newest frame, its state, statistics and events.
#include "cam_core.h"
#include <algorithm>

namespace gmcam {

// Frames go around: the capture thread writes one while the game, the hand-off's readers and the vision thread read
// others. A frame comes back here when its last user drops it, so normally three exist (a triple buffer), and a slow
// reader can never tear or stall the picture.
struct Camera::Pool : std::enable_shared_from_this<Camera::Pool> {
    std::mutex m;
    std::vector<std::unique_ptr<Frame>> free;

    std::shared_ptr<Frame> take() {
        std::unique_ptr<Frame> f;
        {
            std::lock_guard<std::mutex> l(m);
            if (!free.empty()) { f = std::move(free.back()); free.pop_back(); }
        }
        if (!f) f = std::make_unique<Frame>();
        std::shared_ptr<Pool> self = shared_from_this();
        return std::shared_ptr<Frame>(f.release(), [self](Frame* p) {
            if (p->on_release) { p->on_release(); p->on_release = nullptr; p->native_buffer = nullptr; }
            std::unique_ptr<Frame> own(p);
            std::lock_guard<std::mutex> l(self->m);
            if (self->free.size() < 4) self->free.push_back(std::move(own));
        });
    }
};

Camera::Camera(int h, DeviceDesc device, OpenParams p, bool rgba, int mirror, std::function<void(const Event&)> cb)
    : handle(h), params(p), pool_(std::make_shared<Pool>()), device_(std::move(device)), cb_(std::move(cb)) {
    want_rgba = rgba;
    mirror_mode = mirror;
    opened_at = now_ns();
}

Camera::~Camera() = default;

bool Camera::mirrored() const {
    const int mode = mirror_mode.load();
    if (mode != 0) return mode == 2;
    std::lock_guard<std::mutex> l(m);
    return device_.facing == kFront;
}

int Camera::effective_rotation(int frame_rotation) const {
    const int o = rotation_override.load();
    return o >= 0 ? o : frame_rotation;
}

DeviceDesc Camera::device() const {
    std::lock_guard<std::mutex> l(m);
    return device_;
}

void Camera::set_device_info(const DeviceDesc& d) {
    std::lock_guard<std::mutex> l(m);
    const std::string id = device_.id;
    device_ = d;
    device_.id = id;
}

void Camera::deliver(const RawFrame& raw) {
    if (closed || paused || raw.width < 2 || raw.height < 2 || state == kStateFailed) {
        if (raw.on_release) raw.on_release();
        return;
    }
    std::shared_ptr<Frame> f = pool_->take();
    raw_to_frame_pixels(raw, *f);
    if (raw.on_release && !f->on_release) raw.on_release(); // the pixels were copied
    if (want_rgba && f->format == kNV12) {
        std::shared_ptr<Frame> c = pool_->take();
        nv12_to_rgba(*f, *c);
        f = std::move(c);
    }

    Event opened;
    bool send_opened = false, resumed = false;
    {
        std::lock_guard<std::mutex> l(m);
        if (closed || paused) return;
        f->id = ++next_id_;
        captured++;
        if (latest_ && latest_->id > last_taken) skipped++;
        times.push_back(f->timestamp_ns);
        while (times.size() > 2 && f->timestamp_ns - times.front() > 1500000000LL) times.pop_front();
        if (times.size() > 240) times.pop_front();
        latest_ = f;
        if (state == kOpening) {
            state = kRunning;
            send_opened = true;
            const int rot = effective_rotation(f->rotation);
            opened.type = kEvOpened;
            opened.width = rot % 180 ? f->height : f->width;
            opened.height = rot % 180 ? f->width : f->height;
            opened.fps = params.fps;
            opened.device = device_;
        } else if (state == kInterrupted) {
            state = kRunning;
            resumed = true;
        }
    }
    cv.notify_all();
    if (send_opened) emit(opened);
    if (resumed) { Event e; e.type = kEvResumed; emit(e); }
    if (scanning) Engine::get().vision_wake();
}

FramePtr Camera::latest() const {
    std::lock_guard<std::mutex> l(m);
    return latest_;
}

FramePtr Camera::wait_newer(uint64_t after, int timeout_ms, bool& is_closed) const {
    std::unique_lock<std::mutex> l(m);
    cv.wait_for(l, std::chrono::milliseconds(std::max(0, timeout_ms)),
                [&] { return closed.load() || (latest_ && latest_->id > after); });
    is_closed = closed;
    return !closed && latest_ && latest_->id > after ? latest_ : nullptr;
}

double Camera::fps() const {
    if (times.size() < 2 || now_ns() - times.back() > 2000000000LL) return 0;
    const double span = (double)(times.back() - times.front()) / 1e9;
    return span > 0 ? (double)(times.size() - 1) / span : 0;
}

void Camera::count_delivered(uint64_t id) {
    std::lock_guard<std::mutex> l(m);
    if (id > last_taken) { last_taken = id; delivered++; }
}

void Camera::emit(Event e) {
    e.camera = handle;
    std::function<void(const Event&)> cb;
    {
        std::lock_guard<std::mutex> l(m);
        if (closed) return;
        cb = cb_;
    }
    if (cb) cb(e);
}

void Camera::fail(const Error& e) {
    {
        std::lock_guard<std::mutex> l(m);
        if (closed || state == kStateFailed) return;
        state = kStateFailed;
    }
    cv.notify_all();
    Event ev;
    ev.type = kEvFailed;
    ev.error = e.code;
    ev.message = e.message;
    ev.device = device();
    emit(ev);
    cancel_requests(e.message);
}

void Camera::disconnected(const std::string& why, int error) {
    bool never_worked;
    {
        std::lock_guard<std::mutex> l(m);
        if (closed || state == kStateFailed) return;
        never_worked = state == kOpening;
        if (!never_worked) state = kStateFailed;
    }
    if (never_worked) { fail({error, why}); return; } // that's a failed opening
    cv.notify_all();
    Event e;
    e.type = kEvDisconnected;
    e.error = error;
    e.message = why;
    e.device = device();
    emit(e);
    cancel_requests(why);
}

void Camera::interrupted(bool on, const std::string& why) {
    Event e;
    {
        std::lock_guard<std::mutex> l(m);
        if (closed || state == kStateFailed || state == kOpening) return;
        if (on == (state == kInterrupted)) return;
        state = on ? kInterrupted : (paused ? kPaused : kRunning);
    }
    e.type = on ? kEvInterrupted : kEvResumed;
    e.message = why;
    emit(e);
}

void Camera::set_paused(bool on) {
    std::lock_guard<std::mutex> l(m);
    paused = on;
    if (!on) opened_at = now_ns();
    if (on && state == kRunning) state = kPaused;
    else if (!on && state == kPaused) state = kRunning;
}

void Camera::cancel_requests(const std::string& why) {
    std::function<void(const PhotoResult&)> photo;
    {
        std::lock_guard<std::mutex> l(m);
        if (photo_busy) { photo = std::move(photo_cb); photo_cb = nullptr; photo_busy = false; photo_serial++; }
        scanning = false;
        scan_cb = nullptr;
        scan_serial++;
    }
    if (photo) {
        PhotoResult r;
        r.error = {kCancelled, why};
        photo(r);
    }
}

void Camera::close_now() {
    cancel_requests("the camera was closed");
    std::function<void(const Event&)> drop;
    {
        std::lock_guard<std::mutex> l(m);
        closed = true;
        state = kClosed;
        drop.swap(cb_);
        latest_ = nullptr;
    }
    cv.notify_all();
}

} // namespace gmcam
