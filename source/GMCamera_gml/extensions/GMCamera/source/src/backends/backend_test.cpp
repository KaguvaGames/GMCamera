// Made-up cameras "test:0" ... "test:3": colour bars, a moving box, the frame's number as 16 squares, a QR code and an
// EAN-13. They go through the same road as a real camera (own thread, native layout, sensor rotation, controls).
#include "../core/cam_core.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace gmcam {

namespace {

struct Spec {
    const char* name;
    int facing, w, h, rotation;
    Layout layout;
    const char* pixel;
    bool controls, refuses;
};
const Spec kSpecs[4] = {
    {"Test camera (front)", kFront, 1280, 720, 0, Layout::NV12, "NV12", true, false},
    {"Test camera (back)", kBack, 640, 480, 90, Layout::YUY2, "YUY2", false, false},
    {"Test camera (external)", kExternal, 320, 240, 0, Layout::RGBA, "RGBA", false, false},
    {"Test camera (in use)", kBack, 1920, 1080, 0, Layout::NV12, "NV12", false, true},
};

// https://example.com/gmcamera, version 3
const char* const kQr[29] = {
    "11111110011001110011101111111", "10000010001011111110101000001", "10111010101001010000101011101",
    "10111010111110110101001011101", "10111010101010011011101011101", "10000010110110000010101000001",
    "11111110101010101010101111111", "00000000111100101001100000000", "10111110000000001100001111100",
    "00111000111001110111101110001", "10110110010101111000110110000", "00101001111011010001110101010",
    "10100011011000110101000001100", "00110101100100011011011110001", "01111011100010000000101111100",
    "00000101010000101000110010010", "10010111001010001101000001100", "11001001010011110001111110101",
    "10111011101101111110100010100", "10111101000101010011100000010", "10100011000110110101111110111",
    "00000000110010011010100011111", "11111110001010000011101011100", "10000010110110101001100010010",
    "10111010111110001010111110101", "10111010111100110111110101100", "10111010110101011100011111110",
    "10000010010000110110101111010", "11111110111111110001011110100"};

// EAN-13 as 95 modules
std::string ean13(const char* digits) {
    static const char* const L[10] = {"0001101", "0011001", "0010011", "0111101", "0100011",
                                      "0110001", "0101111", "0111011", "0110111", "0001011"};
    static const char* const parity[10] = {"LLLLLL", "LLGLGG", "LLGGLG", "LLGGGL", "LGLLGG",
                                           "LGGLLG", "LGGGLL", "LGLGLG", "LGLGGL", "LGGLGL"};
    std::string s = "101";
    const char* p = parity[digits[0] - '0'];
    for (int i = 1; i <= 6; i++) {
        const char* l = L[digits[i] - '0'];
        if (p[i - 1] == 'L') s += l;
        else for (int k = 6; k >= 0; k--) s += l[k] == '1' ? '0' : '1'; // G: the mirrored complement
    }
    s += "01010";
    for (int i = 7; i <= 12; i++)
        for (const char* l = L[digits[i] - '0']; *l; l++) s += *l == '1' ? '0' : '1';
    return s + "101";
}

using Canvas = std::vector<uint8_t>; // RGBA, upright

void fill(Canvas& c, int cw, int ch, int x, int y, int w, int h, int r, int g, int b) {
    const int x1 = std::min(cw, x + w), y1 = std::min(ch, y + h);
    for (int yy = std::max(0, y); yy < y1; yy++)
        for (int xx = std::max(0, x); xx < x1; xx++) {
            uint8_t* p = &c[((size_t)yy * cw + xx) * 4];
            p[0] = (uint8_t)r; p[1] = (uint8_t)g; p[2] = (uint8_t)b; p[3] = 255;
        }
}

// The parts that don't move
void draw_background(Canvas& c, int w, int h) {
    static const int bars[8][3] = {{255, 255, 255}, {255, 255, 0}, {0, 255, 255}, {0, 255, 0},
                                   {255, 0, 255},   {255, 0, 0},   {0, 0, 255},   {0, 0, 0}};
    for (int i = 0; i < 8; i++) fill(c, w, h, i * w / 8, 0, (i + 1) * w / 8 - i * w / 8, h, bars[i][0], bars[i][1], bars[i][2]);
    const int small = std::min(w, h);
    // QR bottom left
    const int m = std::max(2, small / 2 / 37), q = m * 37;
    fill(c, w, h, 0, h - q, q, q, 255, 255, 255);
    for (int y = 0; y < 29; y++)
        for (int x = 0; x < 29; x++)
            if (kQr[y][x] == '1') fill(c, w, h, (x + 4) * m, h - q + (y + 4) * m, m, m, 0, 0, 0);
    // EAN-13 bottom right
    const std::string e = ean13("4006381333931");
    const int em = std::max(1, (w - q - 8) / 115), ew = em * 115, eh = q * 2 / 3;
    fill(c, w, h, w - ew, h - eh, ew, eh, 255, 255, 255);
    for (int i = 0; i < 95; i++)
        if (e[(size_t)i] == '1') fill(c, w, h, w - ew + (i + 10) * em, h - eh + eh / 8, em, eh * 3 / 4, 0, 0, 0);
}

// The strip that moves: from 25 % to 37.5 % of the height
void draw_moving(Canvas& c, int w, int h, uint64_t id) {
    const int y = h / 4, sh = h / 8;
    fill(c, w, h, 0, y, w, sh, 64, 64, 64);
    const int cell = w / 20; // the frame's number, highest bit first
    for (int i = 0; i < 16; i++) {
        const int v = (id >> (15 - i)) & 1 ? 255 : 0;
        fill(c, w, h, (i + 2) * cell, y, cell, sh / 2, v, v, v);
    }
    const int bw = w / 10, span = std::max(1, w - bw);
    int p = (int)(id * (uint64_t)std::max(1, w / 120) % (uint64_t)(span * 2));
    if (p > span) p = span * 2 - p;
    fill(c, w, h, p, y + sh / 2, bw, sh - sh / 2, 255, 128, 0);
}

struct TestSession;

} // namespace

class TestBackend : public Backend {
public:
    std::mutex m;
    int count = 0;
    bool plugged[4] = {true, true, true, true};
    TestSession* open_[4] = {};

    bool owns(const std::string& id) const override { return id.compare(0, 5, "test:") == 0; }
    static DeviceDesc describe(int i) {
        const Spec& s = kSpecs[i];
        DeviceDesc d;
        d.id = "test:" + std::to_string(i);
        d.name = s.name;
        d.facing = s.facing;
        d.has_torch = s.controls;
        PictureFormat f;
        f.width = s.w; f.height = s.h; f.fps_min = 1; f.fps_max = 60; f.pixel = s.pixel;
        d.formats.push_back(f);
        return d;
    }
    std::vector<DeviceDesc> devices() override {
        std::lock_guard<std::mutex> l(m);
        std::vector<DeviceDesc> v;
        for (int i = 0; i < count; i++) if (plugged[i]) v.push_back(describe(i));
        return v;
    }
    std::unique_ptr<Session> open(const std::string& id, const OpenParams& p, std::shared_ptr<Camera> cam, Error& err) override;
};

namespace {

struct TestSession : Session {
    TestBackend* owner;
    int index;
    std::shared_ptr<Camera> cam;
    std::mutex m;
    std::condition_variable cv;
    bool stop = false, hold = false, unplugged = false;
    double fps;
    Controls ctl;
    std::thread thread;

    TestSession(TestBackend* o, int i, double f, std::shared_ptr<Camera> c) : owner(o), index(i), cam(std::move(c)), fps(std::clamp(f, 1.0, 60.0)) {
        if (kSpecs[i].controls) {
            ctl.has_torch = ctl.has_focus_point = ctl.has_focus_lock = ctl.has_flash = true;
            ctl.zoom_min = 1; ctl.zoom_max = 4;
            ctl.exposure_min = -2; ctl.exposure_max = 2;
        }
        thread = std::thread([this] { run(); });
    }
    ~TestSession() override {
        {
            std::lock_guard<std::mutex> l(owner->m);
            if (owner->open_[index] == this) owner->open_[index] = nullptr;
        }
        { std::lock_guard<std::mutex> l(m); stop = true; }
        cv.notify_all();
        if (thread.joinable()) thread.join();
    }

    Controls controls() override { std::lock_guard<std::mutex> l(m); return ctl; }
    void set_paused(bool p) override { { std::lock_guard<std::mutex> l(m); hold = p; } cv.notify_all(); }
    Error set_torch(bool on) override { if (!ctl.has_torch) return Session::set_torch(on); std::lock_guard<std::mutex> l(m); ctl.torch = on; return {}; }
    Error set_zoom(double z) override { if (ctl.zoom_max <= 1) return Session::set_zoom(z); std::lock_guard<std::mutex> l(m); ctl.zoom = z; return {}; }
    Error set_exposure(double v) override { if (ctl.exposure_max <= 0) return Session::set_exposure(v); std::lock_guard<std::mutex> l(m); ctl.exposure = v; return {}; }
    Error set_focus_point(double x, double y) override { if (!ctl.has_focus_point) return Session::set_focus_point(x, y); return {}; }
    Error set_focus_mode(int f) override { if (!ctl.has_focus_lock) return Session::set_focus_mode(f); std::lock_guard<std::mutex> l(m); ctl.focus_mode = f; return {}; }

    void run() {
        const Spec& s = kSpecs[index];
        const bool turned = s.rotation % 180 != 0;
        const int uw = turned ? s.h : s.w, uh = turned ? s.w : s.h; // the upright picture
        Canvas back((size_t)uw * uh * 4);
        draw_background(back, uw, uh);
        Canvas up = back;
        std::vector<uint8_t> stored((size_t)s.w * s.h * 4), out;
        // converting the whole picture each time would be the slow part, so only the moving strip is done again
        auto next = std::chrono::steady_clock::now();
        uint64_t id = 0;
        bool full = true;
        for (;;) {
            {
                std::unique_lock<std::mutex> l(m);
                cv.wait_until(l, next, [&] { return stop || unplugged; });
                if (hold) { cv.wait(l, [&] { return stop || unplugged || !hold; }); next = std::chrono::steady_clock::now(); }
                if (stop) return;
                if (unplugged) break;
            }
            next += std::chrono::nanoseconds((int64_t)(1e9 / fps));
            const auto now = std::chrono::steady_clock::now();
            if (next < now) next = now; // a slow machine gives fewer frames, not a burst
            id++;
            draw_moving(up, uw, uh, id);
            convert(s, up, uw, uh, stored, out, full);
            full = false;
            RawFrame raw;
            raw.width = s.w; raw.height = s.h;
            raw.layout = s.layout;
            raw.rotation = s.rotation;
            raw.matrix = s.h >= 720 ? kBT709 : kBT601;
            raw.planes[0] = out.data();
            raw.strides[0] = s.layout == Layout::NV12 ? s.w : s.layout == Layout::YUY2 ? s.w * 2 : s.w * 4;
            if (s.layout == Layout::NV12) { raw.planes[1] = out.data() + (size_t)s.w * s.h; raw.strides[1] = s.w; }
            cam->deliver(raw);
        }
        cam->disconnected("the test camera was unplugged");
    }

    static int clamp8(double v) { return v < 0 ? 0 : v > 255 ? 255 : (int)(v + 0.5); }

    void convert(const Spec& s, const Canvas& up, int uw, int uh, std::vector<uint8_t>& stored, std::vector<uint8_t>& out, bool full) {
        // the rows of the upright picture that changed, and where they are in the stored one
        const int y0 = full ? 0 : uh / 4 & ~1, y1 = full ? uh : std::min(uh, (uh / 4 + uh / 8 + 2) & ~1);
        int rx0 = 0, rx1 = s.w, ry0 = y0, ry1 = y1;
        if (s.rotation == 90) { rx0 = y0; rx1 = y1; ry0 = 0; ry1 = s.h; } // stored x = upright y
        for (int y = ry0; y < ry1; y++)
            for (int x = rx0; x < rx1; x++) {
                // turned 90 clockwise it stands upright: stored (x, y) is shown at (h - 1 - y, x)
                const int ux = s.rotation == 90 ? s.h - 1 - y : x, uy = s.rotation == 90 ? x : y;
                std::memcpy(&stored[((size_t)y * s.w + x) * 4], &up[((size_t)uy * uw + ux) * 4], 4);
            }
        const double kr = s.h >= 720 ? 0.2126 : 0.299, kb = s.h >= 720 ? 0.0722 : 0.114, kg = 1 - kr - kb;
        auto luma = [&](const uint8_t* p) { return kr * p[0] + kg * p[1] + kb * p[2]; };
        auto Y = [&](const uint8_t* p) { return (uint8_t)clamp8(16 + luma(p) * 219 / 255); };
        auto U = [&](const uint8_t* p) { return (uint8_t)clamp8(128 + (p[2] - luma(p)) / (2 * (1 - kb)) * 224 / 255); };
        auto V = [&](const uint8_t* p) { return (uint8_t)clamp8(128 + (p[0] - luma(p)) / (2 * (1 - kr)) * 224 / 255); };
        if (s.layout == Layout::RGBA) {
            out = stored;
        } else if (s.layout == Layout::YUY2) {
            out.resize((size_t)s.w * s.h * 2);
            for (int y = ry0; y < ry1; y++)
                for (int x = rx0 & ~1; x < rx1; x += 2) {
                    const uint8_t* p = &stored[((size_t)y * s.w + x) * 4];
                    uint8_t* d = &out[((size_t)y * s.w + x) * 2];
                    d[0] = Y(p); d[1] = U(p); d[2] = Y(p + 4); d[3] = V(p);
                }
        } else {
            out.resize((size_t)s.w * s.h * 3 / 2);
            for (int y = ry0; y < ry1; y++)
                for (int x = rx0; x < rx1; x++) out[(size_t)y * s.w + x] = Y(&stored[((size_t)y * s.w + x) * 4]);
            uint8_t* uv = out.data() + (size_t)s.w * s.h;
            for (int y = ry0 & ~1; y < ry1; y += 2)
                for (int x = rx0 & ~1; x < rx1; x += 2) {
                    const uint8_t* p = &stored[((size_t)y * s.w + x) * 4];
                    uv[(size_t)(y / 2) * s.w + x] = U(p);
                    uv[(size_t)(y / 2) * s.w + x + 1] = V(p);
                }
        }
    }
};

} // namespace

std::unique_ptr<Session> TestBackend::open(const std::string& id, const OpenParams& p, std::shared_ptr<Camera> cam, Error& err) {
    const int i = id.size() == 6 ? id[5] - '0' : -1;
    std::lock_guard<std::mutex> l(m);
    if (i < 0 || i >= count || !plugged[i]) { err = {kNotFound, "that test camera is not there"}; return nullptr; }
    if (kSpecs[i].refuses) { err = {kInUse, "another program is using the camera"}; return nullptr; }
    auto s = std::make_unique<TestSession>(this, i, p.fps, std::move(cam));
    open_[i] = s.get();
    return s;
}

std::unique_ptr<Backend> make_test_backend(TestBackend** out) {
    auto b = std::make_unique<TestBackend>();
    *out = b.get();
    return b;
}
static void unplug(TestBackend* b, int i) { // b->m held
    if (!b->open_[i]) return;
    { std::lock_guard<std::mutex> l(b->open_[i]->m); b->open_[i]->unplugged = true; }
    b->open_[i]->cv.notify_all();
    b->open_[i] = nullptr;
}
void test_backend_set_count(TestBackend* b, int count) {
    std::lock_guard<std::mutex> l(b->m);
    for (int i = 0; i < 4; i++) {
        b->plugged[i] = true;
        if (i >= count) unplug(b, i);
    }
    b->count = count;
}
bool test_backend_plug(TestBackend* b, int index, bool plugged) {
    std::lock_guard<std::mutex> l(b->m);
    if (index < 0 || index >= b->count) return false;
    b->plugged[index] = plugged;
    if (!plugged) unplug(b, index);
    return true;
}

} // namespace gmcam
