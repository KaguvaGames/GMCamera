// Engine: handles, the control thread (opening, closing, hot-plug), the vision thread (codes, photo files).
#include "cam_core.h"
#include <algorithm>

namespace gmcam {

Engine& Engine::get() {
    static Engine* e = new Engine(); // never destroyed: threads are stopped by shutdown(), not while unloading
    return *e;
}

static TestBackend* g_test = nullptr;

Engine::Engine() {
    backends_.push_back(make_test_backend(&g_test));
    backends_.push_back(make_published_backend());
    if (auto p = make_platform_backend()) backends_.push_back(std::move(p));
}

void Engine::set_error(const std::string& s) {
    std::lock_guard<std::mutex> l(m_);
    last_error_ = s;
}
int Engine::fail(int code, const std::string& s) { set_error(s); return code; }
std::string Engine::last_error() {
    std::lock_guard<std::mutex> l(m_);
    return last_error_;
}

Backend* Engine::backend_for(const std::string& id) {
    for (auto& b : backends_)
        if (b->owns(id)) return b.get();
    return nullptr;
}

std::vector<DeviceDesc> Engine::devices() {
    start_threads();
    std::vector<DeviceDesc> all;
    // real cameras first, then published sources, then the test pattern
    for (size_t i = backends_.size(); i-- > 0;)
        for (auto& d : backends_[i]->devices()) all.push_back(std::move(d));
    return all;
}

CameraPtr Engine::find(int handle) {
    std::lock_guard<std::mutex> l(m_);
    auto it = cameras_.find(handle);
    return it == cameras_.end() ? nullptr : it->second;
}
std::vector<int> Engine::handles() {
    std::lock_guard<std::mutex> l(m_);
    std::vector<int> v;
    for (auto& c : cameras_) v.push_back(c.first);
    return v;
}
int Engine::open_count() {
    std::lock_guard<std::mutex> l(m_);
    return (int)cameras_.size();
}

// ---------------------------------------------------------------------------------------------------------------------
// Threads
// ---------------------------------------------------------------------------------------------------------------------

void Engine::start_threads() {
    std::lock_guard<std::mutex> l(m_);
    if (running_) return;
    running_ = true;
    stop_ = vstop_ = vkick_ = false;
    control_ = std::thread([this] { control_loop(); });
    vision_ = std::thread([this] { vision_loop(); });
}

void Engine::post(std::function<void()> f) {
    start_threads();
    {
        std::lock_guard<std::mutex> l(cm_);
        tasks_.push_back(std::move(f));
    }
    ccv_.notify_one();
}

void Engine::control_loop() {
    control_id_ = std::this_thread::get_id();
    int64_t next_check = 0;
    for (;;) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> l(cm_);
            ccv_.wait_for(l, std::chrono::milliseconds(250), [&] { return stop_ || !tasks_.empty() || check_now_; });
            if (!tasks_.empty()) { task = std::move(tasks_.front()); tasks_.pop_front(); }
            else if (stop_) return;
        }
        if (task) task();
        const int64_t t = now_ns();
        // a camera that never gives a picture must not leave the game waiting for ever
        for (int h : handles()) {
            CameraPtr c = find(h);
            if (c && c->state == kOpening && !c->paused && c->session && t - c->opened_at > 12000000000LL)
                c->fail({kOpenFailed, "the camera opened but gave no picture in 12 seconds"});
            // broken: give the device back now, the game may take its time to close the handle
            if (c && c->state == kStateFailed && c->session) c->session.reset();
        }
        bool watching;
        {
            std::lock_guard<std::mutex> l(m_);
            watching = (bool)watch_cb_;
        }
        const bool now = check_now_.exchange(false);
        if (now || (watching && t >= next_check)) {
            if (now) for (auto& b : backends_) b->devices_changed();
            for (auto& b : backends_) b->refresh(watching);
            check_devices();
            next_check = now_ns() + 1500000000LL;
        }
    }
}

void Engine::with_session(const CameraPtr& cam, std::function<void(Camera&, Session&)> f) {
    post([cam, f = std::move(f)] {
        if (!cam->closed && cam->session) f(*cam, *cam->session);
    });
}

// ---------------------------------------------------------------------------------------------------------------------
// Opening and closing
// ---------------------------------------------------------------------------------------------------------------------

int Engine::open(const std::string& id, const OpenParams& p, int facing, int mirror, bool rgba,
                 std::function<void(const Event&)> cb) {
    auto refuse = [&](int code, const std::string& msg) {
        set_error("device_camera_open: " + msg);
        Event e;
        e.type = kEvFailed;
        e.error = code;
        e.message = msg;
        if (cb) cb(e);
        return code;
    };
    if (p.width < 16 || p.height < 16 || p.width > 8192 || p.height > 8192) return refuse(kInvalidArgument, "width and height must be 16 to 8192");
    if (!(p.fps >= 1 && p.fps <= 240)) return refuse(kInvalidArgument, "fps must be 1 to 240");
    if (facing < 0 || facing > 3) return refuse(kInvalidArgument, "bad facing");
    if (mirror < 0 || mirror > 2) return refuse(kInvalidArgument, "bad mirror");

    std::vector<DeviceDesc> all = devices();
    const DeviceDesc* pick = nullptr;
    if (!id.empty()) {
        for (auto& d : all) if (d.id == id) pick = &d;
        if (!pick) return refuse(kNotFound, "no camera with the id \"" + id + "\"");
    } else {
        if (facing != kFacingUnknown) {
            for (auto& d : all) if (!pick && d.facing == facing) pick = &d;
            if (!pick) return refuse(kNotFound, all.empty() ? "this device has no camera" : "no camera with that facing");
        } else {
            for (auto& d : all) if (!pick && d.facing == kBack && backend_for(d.id) == backends_.back().get()) pick = &d;
            if (!pick && !all.empty()) pick = &all[0];
            if (!pick) return refuse(kNotFound, "this device has no camera");
        }
    }

    CameraPtr cam;
    {
        std::lock_guard<std::mutex> l(m_);
        for (auto& c : cameras_)
            if (c.second->state != kStateFailed && c.second->device().id == pick->id) pick = nullptr;
        if (pick) {
            const int h = next_handle_++;
            cam = std::make_shared<Camera>(h, *pick, p, rgba, mirror, std::move(cb));
            cameras_[h] = cam;
        }
    }
    if (!cam) return refuse(kInUse, "this game already has that camera open");
    post([this, cam] { open_on_control(cam); });
    return cam->handle;
}

void Engine::open_on_control(CameraPtr cam) {
    if (cam->closed) return;
    const std::string id = cam->device().id;
    Backend* b = backend_for(id);
    if (!b) { cam->fail({kNotFound, "the camera is gone"}); return; }
    if (b->needs_permission()) {
        const int p = platform_permission();
        if (p == kNotDetermined) {
            request_permission([this, cam](int permission, const Error& e) {
                if (permission == kGranted) {
                    cam->opened_at = now_ns();
                    post([this, cam] { open_on_control(cam); });
                } else {
                    const Error err = e ? e : Error{kPermissionDenied, "the player did not allow the camera"};
                    post([this, cam, err] { set_error("device_camera_open: " + err.message); cam->fail(err); });
                }
            });
            return;
        }
        if (p != kGranted) {
            cam->fail({kPermissionDenied, "the camera is not allowed for this game (change it in the system's settings)"});
            return;
        }
    }
    cam->opened_at = now_ns();
    Error err;
    std::unique_ptr<Session> s = b->open(id, cam->params, cam, err);
    if (!s) {
        if (!err) err = {kOpenFailed, "the camera could not be opened"};
        set_error("device_camera_open: " + err.message);
        cam->fail(err);
        return;
    }
    const Controls c = s->controls();
    {
        std::lock_guard<std::mutex> l(cam->m);
        cam->ctl = c;
    }
    cam->session = std::move(s);
    if (cam->paused) cam->session->set_paused(true);
    if (cam->closed) cam->session.reset();
}

int Engine::close(int handle) {
    CameraPtr cam;
    {
        std::lock_guard<std::mutex> l(m_);
        auto it = cameras_.find(handle);
        if (it != cameras_.end()) { cam = it->second; cameras_.erase(it); }
    }
    if (!cam) return fail(kInvalidHandle, "device_camera_close: not an open camera");
    cam->close_now();
    post([cam] { cam->session.reset(); });
    return kOk;
}

void Engine::shutdown() {
    for (int h : handles()) close(h);
    unwatch();
    std::vector<std::function<void(int, const Error&)>> waiting;
    {
        std::lock_guard<std::mutex> l(m_);
        waiting.swap(permission_cbs_);
        permission_busy_ = false;
        permission_serial_++;
    }
    for (auto& cb : waiting) cb(platform_permission(), {kCancelled, "device_camera_shutdown"});
    bool join = false;
    {
        std::lock_guard<std::mutex> l(m_);
        join = running_;
    }
    if (!join) return;
    {
        std::lock_guard<std::mutex> l(cm_);
        tasks_.push_back([this] { for (auto& b : backends_) b->shutdown(); });
        stop_ = true; // the loop empties its tasks first
    }
    ccv_.notify_all();
    {
        std::lock_guard<std::mutex> l(vm_);
        vstop_ = true;
    }
    vcv_.notify_all();
    if (control_.joinable()) control_.join();
    if (vision_.joinable()) vision_.join();
    std::lock_guard<std::mutex> l(m_);
    running_ = false;
    known_.clear();
}

// ---------------------------------------------------------------------------------------------------------------------
// Hot-plug
// ---------------------------------------------------------------------------------------------------------------------

void Engine::watch(std::function<void(const Event&)> cb) {
    auto now = devices();
    std::lock_guard<std::mutex> l(m_);
    known_ = std::move(now);
    watch_cb_ = std::move(cb);
}
void Engine::unwatch() {
    std::function<void(const Event&)> drop;
    std::lock_guard<std::mutex> l(m_);
    drop.swap(watch_cb_);
}
void Engine::devices_changed() {
    check_now_ = true;
    ccv_.notify_one();
}

void Engine::check_devices() {
    std::vector<DeviceDesc> now;
    for (size_t i = backends_.size(); i-- > 0;)
        for (auto& d : backends_[i]->devices()) now.push_back(std::move(d));
    std::vector<Event> events;
    std::function<void(const Event&)> cb;
    {
        std::lock_guard<std::mutex> l(m_);
        cb = watch_cb_;
        if (!cb) { known_ = std::move(now); return; }
        auto has = [](const std::vector<DeviceDesc>& v, const std::string& id) {
            return std::any_of(v.begin(), v.end(), [&](const DeviceDesc& d) { return d.id == id; });
        };
        for (auto& d : known_)
            if (!has(now, d.id)) { Event e; e.type = kEvDeviceRemoved; e.device = d; events.push_back(e); }
        for (auto& d : now)
            if (!has(known_, d.id)) { Event e; e.type = kEvDeviceAdded; e.device = d; events.push_back(e); }
        known_ = std::move(now);
    }
    for (auto& e : events) cb(e);
}

int Engine::set_test_devices(int count) {
    if (count < 0 || count > 4) return fail(kInvalidArgument, "device_camera_set_test_devices: 0 to 4");
    test_backend_set_count(g_test, count);
    devices_changed();
    return kOk;
}
int Engine::test_set_plugged(int index, bool plugged) {
    if (!test_backend_plug(g_test, index, plugged)) return fail(kNotFound, "device_camera_test_set_plugged: no test camera with that number");
    devices_changed();
    return kOk;
}

// ---------------------------------------------------------------------------------------------------------------------
// Permission
// ---------------------------------------------------------------------------------------------------------------------

int Engine::request_permission(std::function<void(int, const Error&)> cb) {
    start_threads();
    uint64_t serial;
    {
        std::lock_guard<std::mutex> l(m_);
        permission_cbs_.push_back(std::move(cb)); // several askers share one dialog
        if (permission_busy_) return kOk;
        permission_busy_ = true;
        serial = ++permission_serial_;
    }
    platform_request_permission([this, serial](int permission, std::string message) {
        std::vector<std::function<void(int, const Error&)>> cbs;
        {
            std::lock_guard<std::mutex> l(m_);
            if (serial != permission_serial_) return; // shut down meanwhile
            permission_busy_ = false;
            cbs.swap(permission_cbs_);
        }
        Error e;
        if (permission != kGranted) {
            if (message.empty()) message = "the camera is not allowed";
            e = {kPermissionDenied, message};
            set_error(message);
        }
        for (auto& f : cbs) f(permission, e);
        if (permission == kGranted) devices_changed(); // some systems only now tell which cameras there are
    });
    return kOk;
}

// ---------------------------------------------------------------------------------------------------------------------
// Vision thread: photos and codes
// ---------------------------------------------------------------------------------------------------------------------

void Engine::vision_wake() {
    {
        std::lock_guard<std::mutex> l(vm_);
        vkick_ = true;
    }
    vcv_.notify_one();
}

bool Engine::scan_due(int64_t now, int64_t& next_wake, std::vector<CameraPtr>& due) {
    std::lock_guard<std::mutex> l(m_);
    for (auto& c : cameras_) {
        Camera& cam = *c.second;
        FramePtr f = cam.latest();
        std::lock_guard<std::mutex> lc(cam.m);
        if (!cam.scanning || !f || f->id == cam.scan_frame_id) continue;
        if (now >= cam.scan_next) due.push_back(c.second);
        else next_wake = std::min(next_wake, cam.scan_next);
    }
    return !due.empty();
}

static bool same_codes(const std::vector<Code>& a, const std::vector<Code>& b) {
    if (a.size() != b.size()) return false;
    for (auto& x : a)
        if (!std::any_of(b.begin(), b.end(), [&](const Code& y) { return x.format == y.format && x.text == y.text; })) return false;
    return true;
}

void Engine::vision_loop() {
    for (;;) {
        std::function<void()> task;
        std::vector<CameraPtr> due;
        {
            int64_t wake = now_ns() + 500000000LL;
            scan_due(now_ns(), wake, due);
            std::unique_lock<std::mutex> l(vm_);
            if (due.empty() && vision_tasks_.empty() && !vstop_ && !vkick_)
                vcv_.wait_for(l, std::chrono::nanoseconds(std::max<int64_t>(1000000, wake - now_ns())),
                              [&] { return vstop_ || vkick_ || !vision_tasks_.empty(); });
            vkick_ = false;
            if (!vision_tasks_.empty()) { task = std::move(vision_tasks_.front()); vision_tasks_.pop_front(); }
            else if (vstop_) return;
        }
        if (task) task();
        for (auto& cam : due) {
            FramePtr f = cam->latest();
            ScanOptions o;
            uint64_t serial;
            {
                std::lock_guard<std::mutex> l(cam->m);
                if (!cam->scanning || !f) continue;
                o = cam->scan;
                serial = cam->scan_serial;
                cam->scan_frame_id = f->id;
                cam->scan_next = now_ns() + (int64_t)o.interval_ms * 1000000;
            }
            Frame view; // the same pixels, with the rotation the game uses
            view.width = f->width; view.height = f->height; view.format = f->format;
            view.rotation = cam->effective_rotation(f->rotation);
            view.planes[0] = f->planes[0]; view.planes[1] = f->planes[1];
            view.strides[0] = f->strides[0]; view.strides[1] = f->strides[1];
            std::vector<Code> codes = scan_frame(view, o, cam->mirrored());
            std::function<void(const ScanResult&)> cb;
            {
                std::lock_guard<std::mutex> l(cam->m);
                if (!cam->scanning || serial != cam->scan_serial) continue;
                const bool same = same_codes(codes, cam->scan_last);
                // one blurred look is not "gone": wait for three in a row
                if (codes.empty() && !cam->scan_last.empty() && ++cam->scan_missing < 3) continue;
                if (!codes.empty()) cam->scan_missing = 0;
                if (same && !(o.follow && !codes.empty())) continue;
                cam->scan_last = codes;
                cb = cam->scan_cb;
            }
            ScanResult r;
            r.camera = cam->handle;
            r.codes = std::move(codes);
            if (cb) cb(r);
        }
    }
}

void Engine::scan_start(const CameraPtr& cam, const ScanOptions& o, std::function<void(const ScanResult&)> cb) {
    {
        std::lock_guard<std::mutex> l(cam->m);
        cam->scan = o;
        cam->scan_cb = std::move(cb);
        cam->scanning = true;
        cam->scan_last.clear();
        cam->scan_missing = 0;
        cam->scan_next = 0;
        cam->scan_frame_id = 0;
        cam->scan_serial++;
    }
    vision_wake();
}
void Engine::scan_stop(const CameraPtr& cam) {
    std::function<void(const ScanResult&)> drop;
    std::lock_guard<std::mutex> l(cam->m);
    cam->scanning = false;
    cam->scan_serial++;
    drop.swap(cam->scan_cb);
}

void Engine::scan_buffer(std::vector<uint8_t> rgba, int w, int h, int formats, std::function<void(const ScanResult&)> cb) {
    start_threads();
    auto data = std::make_shared<std::vector<uint8_t>>(std::move(rgba));
    {
        std::lock_guard<std::mutex> l(vm_);
        vision_tasks_.push_back([=] {
            ScanResult r;
            r.codes = scan_rgba(data->data(), w, h, formats, true);
            cb(r);
        });
    }
    vcv_.notify_one();
}

int Engine::take_photo(const CameraPtr& cam, const PhotoRequest& r, std::function<void(const PhotoResult&)> cb) {
    uint64_t serial;
    {
        std::lock_guard<std::mutex> l(cam->m);
        if (cam->photo_busy) return kBusy; // the caller answers the callback
        cam->photo_busy = true;
        cam->photo_cb = std::move(cb);
        serial = ++cam->photo_serial;
    }
    if (r.from_video) {
        save_frame(cam, serial, r);
        return kOk;
    }
    post([this, cam, serial, r] {
        if (cam->closed) return;
        const bool taken = cam->session && cam->session->take_photo(r, [this, cam, serial](PhotoResult p) { finish_photo(cam, serial, p); });
        if (!taken) save_frame(cam, serial, r);
    });
    return kOk;
}

void Engine::save_frame(const CameraPtr& cam, uint64_t serial, PhotoRequest r) {
    FramePtr f = cam->latest();
    const int rot = f ? cam->effective_rotation(f->rotation) : 0;
    {
        std::lock_guard<std::mutex> l(vm_);
        vision_tasks_.push_back([this, cam, serial, r, f, rot] {
            PhotoResult p;
            if (!f) p.error = {kNotReady, "no picture has arrived yet"};
            else {
                p.width = rot % 180 ? f->height : f->width;
                p.height = rot % 180 ? f->width : f->height;
                std::vector<uint8_t> px((size_t)p.width * p.height * 4);
                frame_to_rgba_upright(*f, rot, r.mirrored, px.data());
                std::string err;
                if (!write_image(r.path, px.data(), p.width, p.height, r.quality, p.size, err)) p.error = {kIoFailed, err};
            }
            finish_photo(cam, serial, p);
        });
    }
    vcv_.notify_one();
}

void Engine::finish_photo(const CameraPtr& cam, uint64_t serial, const PhotoResult& r) {
    std::function<void(const PhotoResult&)> cb;
    {
        std::lock_guard<std::mutex> l(cam->m);
        if (!cam->photo_busy || cam->photo_serial != serial) return; // cancelled
        cam->photo_busy = false;
        cb.swap(cam->photo_cb);
    }
    if (r.error) set_error("device_camera_take_photo: " + r.error.message);
    if (cb) cb(r);
}

} // namespace gmcam
