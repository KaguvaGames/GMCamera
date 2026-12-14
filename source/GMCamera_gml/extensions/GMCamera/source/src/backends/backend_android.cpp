// Android: CameraX, run by AndroidSource/Java/GMCameraX.java. This side owns the sessions and copies the frames out of
// CameraX's direct buffers on the analysis thread.
#include "../core/cam_core.h"
#include <jni.h>
#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace gmcam {
namespace {

JavaVM* g_vm = nullptr;
jclass g_x = nullptr; // GMCameraX, a global reference

// The JNIEnv of this thread. Engine threads stay attached until they end.
JNIEnv* env() {
    if (!g_vm) return nullptr;
    JNIEnv* e = nullptr;
    if (g_vm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) == JNI_OK) return e;
    struct Detach { bool on = false; ~Detach() { if (on && g_vm) g_vm->DetachCurrentThread(); } };
    thread_local Detach d;
    if (g_vm->AttachCurrentThread(&e, nullptr) != JNI_OK) return nullptr;
    d.on = true;
    return e;
}
bool clear(JNIEnv* e) {
    if (!e->ExceptionCheck()) return false;
    e->ExceptionDescribe();
    e->ExceptionClear();
    return true;
}
template <class... A> void call(const char* name, const char* sig, A... a) {
    JNIEnv* e = env();
    if (!e || !g_x) return;
    if (jmethodID m = e->GetStaticMethodID(g_x, name, sig)) e->CallStaticVoidMethod(g_x, m, a...);
    clear(e);
}
std::string text(JNIEnv* e, jstring s) {
    if (!s) return "";
    const char* c = e->GetStringUTFChars(s, nullptr);
    std::string r = c ? c : "";
    if (c) e->ReleaseStringUTFChars(s, c);
    return r;
}
struct LocalString {
    JNIEnv* e;
    jstring s;
    LocalString(JNIEnv* env_, const std::string& v) : e(env_), s(env_ ? env_->NewStringUTF(v.c_str()) : nullptr) {}
    ~LocalString() { if (e && s) e->DeleteLocalRef(s); }
};

// What a Java session id leads to. Never destroyed
struct Link {
    std::mutex m; // held while a frame is delivered: ~AndroidSession waits for it
    std::shared_ptr<Camera> cam;
};
struct Links {
    std::mutex m;
    std::map<int64_t, std::shared_ptr<Link>> cams;
    std::map<int64_t, std::function<void(PhotoResult, bool)>> photos;
    std::vector<std::function<void(int, std::string)>> permission;
    int64_t next = 1;
};
Links& links() { static Links* l = new Links(); return *l; }
std::shared_ptr<Link> link_of(int64_t id) {
    Links& l = links();
    std::lock_guard<std::mutex> g(l.m);
    auto it = l.cams.find(id);
    return it == l.cams.end() ? nullptr : it->second;
}
std::shared_ptr<Camera> cam_of(int64_t id) {
    auto l = link_of(id);
    if (!l) return nullptr;
    std::lock_guard<std::mutex> g(l->m);
    return l->cam;
}

struct AndroidSession : Session {
    int64_t id;
    std::shared_ptr<Link> link;
    std::weak_ptr<Camera> cam;
    AndroidSession(int64_t i, std::shared_ptr<Link> l) : id(i), link(std::move(l)), cam(link->cam) {}
    ~AndroidSession() override {
        call("close", "(J)V", (jlong)id);
        { Links& l = links(); std::lock_guard<std::mutex> g(l.m); l.cams.erase(id); }
        std::lock_guard<std::mutex> g(link->m);
        link->cam.reset();
    }
    Controls controls() override {
        if (auto c = cam.lock()) { std::lock_guard<std::mutex> g(c->m); return c->ctl; }
        return {};
    }
    void set_paused(bool p) override { call("setPaused", "(JZ)V", (jlong)id, (jboolean)p); }
    Error set(int what, double a, double b = 0) { call("control", "(JIDD)V", (jlong)id, (jint)what, (jdouble)a, (jdouble)b); return {}; }
    Error set_torch(bool on) override { return set(0, on); }
    Error set_zoom(double z) override { return set(1, z); }
    Error set_exposure(double v) override { return set(2, v); }
    Error set_focus_point(double x, double y) override { return set(3, x, y); }
    Error set_focus_mode(int m) override { return set(4, m); }
    bool take_photo(const PhotoRequest& r, std::function<void(PhotoResult)> done) override {
        JNIEnv* e = env();
        auto c = cam.lock();
        if (!e || !c) return false;
        int64_t photo;
        {
            Links& l = links();
            std::lock_guard<std::mutex> g(l.m);
            photo = l.next++;
            std::weak_ptr<Camera> weak = c;
            l.photos[photo] = [done, weak, r](PhotoResult p, bool use_video) {
                if (!use_video) { done(p); return; }
                auto k = weak.lock();
                auto f = k ? k->latest() : nullptr;
                if (!f) { p.error = {kNotReady, "no picture has arrived yet"}; done(p); return; }
                const int rot = k->effective_rotation(f->rotation);
                p.width = rot % 180 ? f->height : f->width;
                p.height = rot % 180 ? f->width : f->height;
                std::vector<uint8_t> px((size_t)p.width * p.height * 4);
                frame_to_rgba_upright(*f, rot, r.mirrored, px.data());
                std::string err;
                if (!write_image(r.path, px.data(), p.width, p.height, r.quality, p.size, err)) p.error = {kIoFailed, err};
                done(p);
            };
        }
        LocalString path(e, r.path);
        call("takePhoto", "(JJLjava/lang/String;IIZ)V", (jlong)id, (jlong)photo, path.s, (jint)r.quality, (jint)r.flash, (jboolean)r.mirrored);
        return true;
    }
};

class AndroidBackend : public Backend {
    std::mutex m;
    std::vector<DeviceDesc> list;
    int64_t listed = 0;
    bool watching_ = false;

public:
    bool owns(const std::string& id) const override { return id.compare(0, 5, "test:") != 0 && id.compare(0, 4, "ext:") != 0; }
    bool needs_permission() const override { return true; }
    std::vector<DeviceDesc> devices() override {
        std::lock_guard<std::mutex> g(m);
        if (!listed || now_ns() - listed > 5000000000LL) load();
        return list;
    }
    void refresh(bool watching) override {
        if (watching != watching_) { watching_ = watching; call("watch", "(Z)V", (jboolean)watching); }
        std::lock_guard<std::mutex> g(m);
        if (watching) load();
    }
    void shutdown() override {
        if (watching_) call("watch", "(Z)V", (jboolean) false);
        watching_ = false;
    }
    std::unique_ptr<Session> open(const std::string& id, const OpenParams& p, std::shared_ptr<Camera> cam, Error& err) override {
        JNIEnv* e = env();
        if (!e || !g_x) { err = {kOpenFailed, "the game has not started yet"}; return nullptr; }
        auto link = std::make_shared<Link>();
        link->cam = std::move(cam);
        int64_t n;
        {
            Links& l = links();
            std::lock_guard<std::mutex> g(l.m);
            n = l.next++;
            l.cams[n] = link;
        }
        auto s = std::make_unique<AndroidSession>(n, link);
        LocalString device(e, id);
        call("open", "(JLjava/lang/String;IID)V", (jlong)n, device.s, (jint)p.width, (jint)p.height, (jdouble)p.fps);
        return s;
    }

private:
    void load() { // m held
        JNIEnv* e = env();
        if (!e || !g_x) return;
        jmethodID mid = e->GetStaticMethodID(g_x, "devices", "()Ljava/lang/String;");
        auto js = mid ? static_cast<jstring>(e->CallStaticObjectMethod(g_x, mid)) : nullptr;
        if (clear(e)) return;
        std::istringstream in(text(e, js));
        if (js) e->DeleteLocalRef(js);
        list.clear();
        listed = now_ns();
        int count[4] = {};
        for (std::string line; std::getline(in, line);) {
            std::istringstream f(line);
            std::string id, facing, torch, size;
            std::getline(f, id, '\t');
            std::getline(f, facing, '\t');
            std::getline(f, torch, '\t');
            if (id.empty()) continue;
            DeviceDesc d;
            d.id = id;
            d.facing = std::clamp(std::atoi(facing.c_str()), 0, 3);
            d.has_torch = torch == "1";
            static const char* const names[4] = {"Camera", "Front camera", "Back camera", "External camera"};
            d.name = names[d.facing];
            if (++count[d.facing] > 1) d.name += " " + std::to_string(count[d.facing]);
            while (std::getline(f, size, '\t')) {
                PictureFormat pf;
                char* p = nullptr;
                pf.width = (int)std::strtol(size.c_str(), &p, 10);
                pf.height = *p ? (int)std::strtol(p + 1, &p, 10) : 0;
                pf.fps_min = 1;
                pf.fps_max = *p ? std::strtod(p + 1, &p) : 30;
                pf.pixel = "YUV";
                if (pf.width && pf.height) d.formats.push_back(pf);
            }
            std::stable_sort(d.formats.begin(), d.formats.end(), [](const PictureFormat& a, const PictureFormat& b) {
                return (int64_t)a.width * a.height > (int64_t)b.width * b.height;
            });
            list.push_back(std::move(d));
        }
    }
};

} // namespace

std::unique_ptr<Backend> make_platform_backend() { return std::make_unique<AndroidBackend>(); }
const char* platform_backend_name() { return "CameraX, Android"; }

bool platform_supported() {
    JNIEnv* e = env();
    if (!e || !g_x) return false;
    jmethodID m = e->GetStaticMethodID(g_x, "isSupported", "()Z");
    const bool r = m && e->CallStaticBooleanMethod(g_x, m);
    return !clear(e) && r;
}
int platform_permission() {
    JNIEnv* e = env();
    if (!e || !g_x) return kNotDetermined;
    jmethodID m = e->GetStaticMethodID(g_x, "permission", "()I");
    const int r = m ? e->CallStaticIntMethod(g_x, m) : kNotDetermined;
    return clear(e) ? kNotDetermined : r;
}
void platform_request_permission(std::function<void(int, std::string)> cb) {
    if (!env() || !g_x) { cb(kNotDetermined, "the game has not started yet"); return; }
    {
        Links& l = links();
        std::lock_guard<std::mutex> g(l.m);
        l.permission.push_back(std::move(cb));
    }
    call("requestPermission", "()V");
}

} // namespace gmcam

// ---------------------------------------------------------------------------------------------------------------------
// com.gamemaker.GMCamera.GMCameraX's native methods
// ---------------------------------------------------------------------------------------------------------------------
using namespace gmcam;
#define GMX(ret, name) extern "C" JNIEXPORT ret JNICALL Java_com_gamemaker_GMCamera_GMCameraX_##name

GMX(void, nativeInit)(JNIEnv* e, jclass c) {
    if (g_x) return;
    e->GetJavaVM(&g_vm);
    g_x = static_cast<jclass>(e->NewGlobalRef(c));
}

GMX(void, nativeFrame)(JNIEnv* e, jclass, jlong id, jint w, jint h, jobject y, jobject u, jobject v, jint ys, jint uvs, jint ps, jint rotation, jlong t) {
    auto l = link_of(id);
    if (!l) return;
    RawFrame r;
    r.width = w;
    r.height = h;
    r.layout = Layout::I420;
    jobject buf[3] = {y, u, v};
    for (int i = 0; i < 3; i++) {
        r.planes[i] = static_cast<const uint8_t*>(e->GetDirectBufferAddress(buf[i]));
        r.strides[i] = i ? uvs : ys;
        if (!r.planes[i]) return;
    }
    r.uv_pixel_stride = ps;
    r.rotation = rotation;
    r.matrix = kBT601; // Android's YUV_420_888 is JPEG's
    r.full_range = true;
    r.timestamp_ns = t;
    std::lock_guard<std::mutex> g(l->m);
    if (l->cam) l->cam->deliver(r);
}

GMX(void, nativeReady)(JNIEnv*, jclass, jlong id, jboolean torch, jfloat zmin, jfloat zmax, jfloat zoom, jdouble emin, jdouble emax,
                       jboolean focus, jboolean flash, jdouble) {
    auto cam = cam_of(id);
    if (!cam) return;
    std::lock_guard<std::mutex> g(cam->m);
    Controls& c = cam->ctl;
    c.has_torch = torch;
    c.zoom_min = zmin;
    c.zoom_max = zmax;
    c.zoom = zoom;
    c.exposure_min = emin;
    c.exposure_max = emax;
    c.has_focus_point = c.has_focus_lock = focus;
    c.has_flash = flash;
}
GMX(void, nativeFailed)(JNIEnv* e, jclass, jlong id, jint error, jstring message) {
    const std::string m = text(e, message);
    if (auto cam = cam_of(id)) {
        Engine::get().set_error("device_camera_open: " + m);
        cam->disconnected(m, error); // Failed while it is opening, Disconnected later
    }
}
GMX(void, nativeInterrupted)(JNIEnv* e, jclass, jlong id, jboolean on, jstring message) {
    if (auto cam = cam_of(id)) cam->interrupted(on, text(e, message));
}
GMX(void, nativePhoto)(JNIEnv* e, jclass, jlong photo, jint error, jstring message, jint w, jint h, jlong size) {
    std::function<void(PhotoResult, bool)> done;
    {
        Links& l = links();
        std::lock_guard<std::mutex> g(l.m);
        auto it = l.photos.find(photo);
        if (it == l.photos.end()) return;
        done = std::move(it->second);
        l.photos.erase(it);
    }
    PhotoResult p;
    if (error < 0) p.error = {error, text(e, message)};
    p.width = w;
    p.height = h;
    p.size = size;
    done(p, error == 1);
}
GMX(void, nativePermission)(JNIEnv*, jclass, jboolean granted, jboolean asked) {
    std::vector<std::function<void(int, std::string)>> cbs;
    {
        Links& l = links();
        std::lock_guard<std::mutex> g(l.m);
        cbs.swap(l.permission);
    }
    for (auto& f : cbs) f(granted ? kGranted : asked ? kDenied : kNotDetermined, granted ? "" : "the player did not allow the camera");
}
GMX(void, nativeDevicesChanged)(JNIEnv*, jclass) { Engine::get().devices_changed(); }
