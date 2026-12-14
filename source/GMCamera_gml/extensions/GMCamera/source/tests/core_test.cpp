// Runs the engine with the made-up cameras: pictures, events, codes, photos, hot-plug, the native hand-off.
#include "../src/core/cam_core.h"
#define GMCAMERA_BUILD
#include "../include/gmcamera_frame.h"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace gmcam;
static int g_ok = 0, g_bad = 0;
static void check(bool ok, const std::string& what) {
    if (ok) g_ok++; else { g_bad++; std::printf("FAIL  %s  (%s)\n", what.c_str(), Engine::get().last_error().c_str()); }
}
static void sleep_ms(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
template <class F> static bool until(F f, int ms = 8000) {
    for (int i = 0; i < ms / 5; i++) { if (f()) return true; sleep_ms(5); }
    return f();
}
struct Log {
    std::mutex m;
    std::vector<Event> v;
    std::function<void(const Event&)> cb() { return [this](const Event& e) { std::lock_guard<std::mutex> l(m); v.push_back(e); }; }
    int count(int type) { std::lock_guard<std::mutex> l(m); int n = 0; for (auto& e : v) n += e.type == type; return n; }
    Event last() { std::lock_guard<std::mutex> l(m); return v.empty() ? Event{} : v.back(); }
};

static const int kBars[8][3] = {{255, 255, 255}, {255, 255, 0}, {0, 255, 255}, {0, 255, 0}, {255, 0, 255}, {255, 0, 0}, {0, 0, 255}, {0, 0, 0}};
static int worst_bar(const std::vector<uint8_t>& px, int w, int h, bool mirrored) {
    int worst = 0;
    for (int i = 0; i < 8; i++) {
        const int x = (2 * i + 1) * w / 16, y = h / 8;
        const uint8_t* p = &px[((size_t)y * w + x) * 4];
        const int* want = kBars[mirrored ? 7 - i : i];
        for (int k = 0; k < 3; k++) worst = std::max(worst, std::abs(p[k] - want[k]));
    }
    return worst;
}
static uint32_t read_number(const std::vector<uint8_t>& px, int w, int h) {
    uint32_t v = 0;
    for (int i = 0; i < 16; i++) v = v << 1 | (px[((size_t)(h / 4 + h / 32) * w + (i + 2) * (w / 20) + w / 40) * 4] > 127 ? 1u : 0u);
    return v;
}

int main() {
    Engine& e = Engine::get();
    OpenParams p;
    check(e.devices().empty(), "no cameras at first");
    { Log l; check(e.open("", p, 0, 0, false, l.cb()) == kNotFound && l.count(kEvFailed) == 1, "opening without cameras"); }
    Log watch;
    e.watch(watch.cb());
    check(e.set_test_devices(4) == kOk && e.devices().size() == 4, "four test cameras");
    check(until([&] { return watch.count(kEvDeviceAdded) == 4; }), "hot-plug reports them");
    check(e.set_test_devices(9) == kInvalidArgument, "too many test cameras");

    const GMCameraFrameAPI* api = gmcamera_get_frame_api(1);
    check(api && api->version == 1 && !gmcamera_get_frame_api(2) && !gmcamera_get_frame_api(0), "hand-off table");

    for (int i = 0; i < 3; i++) for (int rgba = 0; rgba < 2; rgba++) {
        const std::string t = "test:" + std::to_string(i) + (rgba ? " rgba" : "");
        Log l;
        const int h = e.open("test:" + std::to_string(i), p, 0, 0, rgba != 0, l.cb());
        check(h > 0, t + " opens");
        check(until([&] { return l.count(kEvOpened) == 1; }), t + " Opened");
        CameraPtr c = e.find(h);
        if (!c) continue;
        const Event ev = l.last();
        const int want_w[3] = {1280, 480, 320}, want_h[3] = {720, 640, 240};
        check(ev.width == want_w[i] && ev.height == want_h[i], t + " upright size");
        check(c->mirrored() == (i == 0), t + " only the front camera is mirrored");
        check(until([&] { auto f = c->latest(); return f && f->id > 5; }), t + " frames");
        FramePtr f = c->latest();
        check(f->format == ((rgba || i == 2) ? kRGBA8 : kNV12), t + " format");
        for (int m = 0; m < 2; m++) {
            std::vector<uint8_t> px((size_t)f->width * f->height * 4);
            frame_to_rgba_upright(*f, f->rotation, m != 0, px.data());
            const int worst = worst_bar(px, f->upright_width(), f->upright_height(), m != 0);
            check(worst <= 3, t + " colours, off by " + std::to_string(worst) + (m ? " mirrored" : ""));
            if (!m) check(read_number(px, f->upright_width(), f->upright_height()) >= f->id, t + " number in the picture");
        }
        // codes, where they are
        Log dummy;
        std::mutex sm;
        std::vector<ScanResult> scans;
        ScanOptions so;
        e.scan_start(c, so, [&](const ScanResult& r) { std::lock_guard<std::mutex> g(sm); scans.push_back(r); });
        check(until([&] { std::lock_guard<std::mutex> g(sm); return !scans.empty(); }), t + " codes found");
        {
            std::lock_guard<std::mutex> g(sm);
            bool qr = false, ean = false;
            for (auto& r : scans) for (auto& k : r.codes) {
                double cx = 0, cy = 0;
                for (int q = 0; q < 4; q++) { cx += k.corners[q * 2] / 4; cy += k.corners[q * 2 + 1] / 4; }
                const bool left = cx < 0.5;
                if (k.format == 1 && k.text == "https://example.com/gmcamera" && cy > 0.5 && left == !c->mirrored()) qr = true;
                if (k.format == 32 && k.text == "4006381333931" && cy > 0.5 && left == c->mirrored()) ean = true;
                std::printf("      %s: %d \"%s\" at %.2f %.2f\n", t.c_str(), k.format, k.text.c_str(), cx, cy);
            }
            check(qr, t + " QR text and place");
            if (i != 2) check(ean, t + " EAN-13 text and place"); // 320 x 240 is too small for the barcode
        }
        sleep_ms(500);
        { std::lock_guard<std::mutex> g(sm); check(scans.size() <= 2, t + " no callback for every look"); }
        e.scan_stop(c);
        check(e.close(h) == kOk && e.close(h) == kInvalidHandle, t + " closes once");
    }

    {   // region: only the QR's side
        Log l; std::mutex sm; std::vector<ScanResult> scans;
        const int h = e.open("test:0", p, 0, 1, false, l.cb());
        until([&] { return l.count(kEvOpened) == 1; });
        ScanOptions so; so.x = 0; so.w = 0.35; so.y = 0.4; so.h = 0.6; so.follow = true; so.interval_ms = 40;
        e.scan_start(e.find(h), so, [&](const ScanResult& r) { std::lock_guard<std::mutex> g(sm); scans.push_back(r); });
        check(until([&] { std::lock_guard<std::mutex> g(sm); return scans.size() > 4; }), "follow calls back every look");
        std::lock_guard<std::mutex> g(sm);
        check(scans[0].codes.size() == 1 && scans[0].codes[0].format == 1, "region leaves the barcode out");
        e.close(h);
    }
    {   // refusals
        Log l;
        const int h = e.open("test:3", p, 0, 0, false, l.cb());
        check(h > 0 && until([&] { return l.count(kEvFailed) == 1; }) && l.last().error == kInUse, "a busy camera fails with InUse");
        e.close(h);
        Log a, b;
        const int h1 = e.open("test:1", p, 0, 0, false, a.cb());
        check(e.open("test:1", p, 0, 0, false, b.cb()) == kInUse && b.count(kEvFailed) == 1, "the same camera twice");
        check(e.open("", p, kFront, 0, false, b.cb()) > 0, "by facing");
        check(e.open("nope", p, 0, 0, false, b.cb()) == kNotFound, "unknown id");
        OpenParams bad; bad.width = 1;
        check(e.open("test:2", bad, 0, 0, false, b.cb()) == kInvalidArgument, "bad size");
        check(e.open_count() == 2, "two cameras at once");
        until([&] { return a.count(kEvOpened) == 1; });
        // unplug
        check(e.test_set_plugged(1, false) == kOk && until([&] { return a.count(kEvDisconnected) == 1; }), "unplugged: Disconnected");
        check(until([&] { return watch.count(kEvDeviceRemoved) == 1; }), "unplugged: DeviceRemoved");
        check(e.find(h1)->state == kStateFailed && e.devices().size() == 3, "unplugged: gone");
        e.test_set_plugged(1, true);
        check(until([&] { return watch.count(kEvDeviceAdded) == 5; }), "plugged in again");
        Log again;
        const int h2 = e.open("test:1", p, 0, 0, false, again.cb());
        check(h2 > 0 && until([&] { return again.count(kEvOpened) == 1; }), "opens again after the unplug");
        for (int h : e.handles()) e.close(h);
    }
    {   // pause, photo, controls
        Log l;
        const int h = e.open("test:0", p, 0, 0, false, l.cb());
        until([&] { return l.count(kEvOpened) == 1; });
        CameraPtr c = e.find(h);
        c->set_paused(true);
        sleep_ms(100);
        const uint64_t id = c->latest()->id;
        sleep_ms(200);
        check(c->latest()->id == id && c->state == kPaused, "paused: no frames");
        c->set_paused(false);
        check(until([&] { return c->latest()->id > id; }) && c->state == kRunning, "resumed");
        for (const char* ext : {"jpg", "png"}) {
            PhotoRequest r;
            r.path = std::string("gmcamera_core_test.") + ext;
            std::atomic<int> done{0};
            PhotoResult got;
            e.take_photo(c, r, [&](const PhotoResult& x) { got = x; done++; });
            check(until([&] { return done == 1; }) && !got.error && got.width == 1280 && got.height == 720 && got.size > 10000, std::string("photo ") + ext);
            FILE* f = std::fopen(r.path.c_str(), "rb");
            check(f != nullptr, "photo file");
            if (f) { unsigned char b[4]; check(std::fread(b, 1, 4, f) == 4 && (b[0] == 0xFF || b[1] == 'P'), "photo bytes"); std::fclose(f); }
            std::remove(r.path.c_str());
        }
        PhotoRequest r; r.path = "gmcamera_new_folder/inner/a.jpg"; // missing folders are made
        std::atomic<int> made{0}; int bad = -99;
        e.take_photo(c, r, [&](const PhotoResult& x) { bad = x.error.code; made++; });
        check(until([&] { return made == 1; }) && bad == 0 && std::remove(r.path.c_str()) == 0, "photo to a new folder");
        std::remove("gmcamera_new_folder/inner"); std::remove("gmcamera_new_folder");
        FILE* wall = std::fopen("gmcamera_wall", "wb"); if (wall) std::fclose(wall);
        r.path = "gmcamera_wall/a.jpg"; // a file where the folder should be
        std::atomic<int> done{0}; int err = 0;
        e.take_photo(c, r, [&](const PhotoResult& x) { err = x.error.code; done++; });
        check(until([&] { return done == 1; }) && err == kIoFailed, "photo to a bad folder");
        std::remove("gmcamera_wall");
        e.close(h);
    }
    {   // hand-off
        Log l;
        const int h = e.open("test:1", p, 0, 0, false, l.cb());
        GMCameraFrame f{}; f.struct_size = sizeof f;
        check(api->wait_frame(h, 0, 5000, &f) == GMCAMERA_OK && f.id >= 1 && f.width == 640 && f.height == 480 && f.rotation == 90 &&
              f.format == GMCAMERA_FORMAT_NV12 && f.facing == GMCAMERA_FACING_BACK && f.plane_count == 2, "wait_frame");
        const uint64_t first = f.id;
        std::vector<uint8_t> px((size_t)api->convert_rgba_upright(&f, 0, nullptr, 0));
        check(px.size() == 640 * 480 * 4 && api->convert_rgba_upright(&f, 0, px.data(), (int64_t)px.size()) == (int64_t)px.size() && worst_bar(px, 480, 640, false) <= 3, "convert_rgba_upright");
        const uint32_t number = read_number(px, 480, 640);
        sleep_ms(300);
        api->convert_rgba_upright(&f, 0, px.data(), (int64_t)px.size());
        check(read_number(px, 480, 640) == number, "a held frame does not change");
        GMCameraFrame g[9]; int held = 1, r = 0;
        for (auto& x : g) { x.struct_size = sizeof x; r = api->acquire_latest(h, 0, &x); if (r != GMCAMERA_OK) break; held++; }
        check(held == GMCAMERA_MAX_HELD && r == GMCAMERA_TOO_MANY_HELD, "at most 8 held");
        for (int i = 0; i < held - 1; i++) { api->release(&g[i]); api->release(&g[i]); }
        check(api->acquire_latest(h, ~0ull, &g[0]) == GMCAMERA_NO_NEW_FRAME, "nothing newer");
        GMCameraFrame tiny{}; tiny.struct_size = 8;
        check(api->acquire_latest(h, 0, &tiny) == GMCAMERA_INVALID_ARGUMENT, "wrong struct_size");
        std::atomic<int> code{99};
        std::thread w([&] { GMCameraFrame x{}; x.struct_size = sizeof x; code = api->wait_frame(h, ~0ull, 10000, &x); });
        sleep_ms(50);
        e.close(h);
        w.join();
        check(code == GMCAMERA_INVALID_CAMERA, "closing wakes a waiter");
        check(f.planes[0] != nullptr && api->convert_rgba_upright(&f, 0, px.data(), (int64_t)px.size()) > 0 && first == f.id, "a held frame outlives its camera");
        api->release(&f);
        check(!f.internal_ref && !f.planes[0], "released");

        const int src = api->source_create("ar", "AR view", GMCAMERA_FACING_BACK, 64, 32, 30);
        check(src > 0 && api->source_create("ar", "", 0, 64, 32, 30) < 0, "source_create");
        std::vector<uint8_t> red(64 * 32 * 4);
        for (size_t i = 0; i < red.size(); i += 4) { red[i] = 200; red[i + 1] = 10; red[i + 2] = 20; red[i + 3] = 255; }
        GMCameraSourceFrame sf{}; sf.struct_size = sizeof sf; sf.width = 64; sf.height = 32; sf.format = GMCAMERA_FORMAT_RGBA8; sf.planes[0] = red.data(); sf.strides[0] = 256;
        check(api->source_push(src, &sf) == GMCAMERA_NO_NEW_FRAME, "nobody looks yet");
        Log pl;
        const int ph = e.open("ext:ar", p, 0, 0, false, pl.cb());
        check(ph > 0 && until([&] { return api->source_push(src, &sf) == GMCAMERA_OK; }) && until([&] { return pl.count(kEvOpened) == 1; }), "published camera opens");
        FramePtr pf = e.find(ph)->latest();
        check(pf && pf->width == 64 && pf->planes[0][0] == 200 && pf->planes[0][2] == 20, "published pixels");
        sf.width = 63;
        check(api->source_push(src, &sf) == GMCAMERA_INVALID_ARGUMENT, "odd size refused");
        api->source_destroy(src);
        check(until([&] { return pl.count(kEvDisconnected) == 1; }), "source gone: Disconnected");
        e.close(ph);
        check(api->open_cameras(nullptr, 0) == 0, "open_cameras");
    }
    {   // once in memory
        std::vector<uint8_t> white(64 * 64 * 4, 255);
        std::atomic<int> done{0}; size_t n = 99;
        e.scan_buffer(white, 64, 64, 0, [&](const ScanResult& r) { n = r.codes.size(); done++; });
        check(until([&] { return done == 1; }) && n == 0, "scan_buffer without a code");
    }
    // open, close and shut down quickly, many times
    for (int i = 0; i < 30; i++) {
        Log l;
        const int h = e.open(i % 2 ? "test:2" : "test:1", p, 0, 0, i % 3 == 0, l.cb());
        check(h > 0, "stress open");
        if (i % 4 == 0) sleep_ms(30);
        PhotoRequest r; r.path = "no/such/a.png";
        std::atomic<int> done{0};
        e.take_photo(e.find(h), r, [&](const PhotoResult&) { done++; });
        e.close(h);
        if (i % 5 == 0) { e.shutdown(); }
        check(until([&] { return done == 1; }), "a photo is answered exactly once when its camera closes");
    }
    e.shutdown();
    check(e.open_count() == 0, "nothing left open");
    std::printf("%s  %d ok, %d failed\n", g_bad ? "FAILED" : "PASSED", g_ok, g_bad);
    return g_bad ? 1 : 0;
}
