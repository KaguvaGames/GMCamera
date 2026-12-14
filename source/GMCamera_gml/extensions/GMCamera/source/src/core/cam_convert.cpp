// Pixel work: any camera layout -> NV12 or RGBA8, RGBA upright, points between the stored and the shown picture, files.
#include "cam_core.h"
#include <filesystem>
#include <system_error>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996 4244 4100 4505)
#elif defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#endif
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
#include "stb_image_write.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#elif defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace gmcam {

int64_t now_ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static inline uint8_t clamp8(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

// ---------------------------------------------------------------------------------------------------------------------
// Camera layouts -> Frame
// ---------------------------------------------------------------------------------------------------------------------

static void copy_rows(const uint8_t* src, int src_stride, uint8_t* dst, int dst_stride, int bytes, int rows) {
    if (src_stride == bytes && dst_stride == bytes) {
        std::memcpy(dst, src, (size_t)bytes * (size_t)rows);
        return;
    }
    for (int y = 0; y < rows; y++) std::memcpy(dst + (ptrdiff_t)y * dst_stride, src + (ptrdiff_t)y * src_stride, (size_t)bytes);
}

static void to_nv12(const RawFrame& r, int w, int h, uint8_t* dy, uint8_t* duv) {
    const int cw = w / 2, ch = h / 2;
    switch (r.layout) {
    case Layout::NV12:
        copy_rows(r.planes[0], r.strides[0], dy, w, w, h);
        copy_rows(r.planes[1], r.strides[1], duv, w, w, ch);
        break;
    case Layout::NV21:
        copy_rows(r.planes[0], r.strides[0], dy, w, w, h);
        for (int y = 0; y < ch; y++) {
            const uint8_t* s = r.planes[1] + (ptrdiff_t)y * r.strides[1];
            uint8_t* d = duv + (ptrdiff_t)y * w;
            for (int x = 0; x < cw; x++) { d[x * 2] = s[x * 2 + 1]; d[x * 2 + 1] = s[x * 2]; }
        }
        break;
    case Layout::I420: {
        copy_rows(r.planes[0], r.strides[0], dy, w, w, h);
        const int ps = std::max(1, r.uv_pixel_stride);
        // Android usually stores U and V interleaved already: then U is the start of NV12's second plane. The last V of
        // the last row is not inside U's buffer, so that row goes the slow way.
        const bool inter = ps == 2 && r.planes[2] == r.planes[1] + 1 && r.strides[1] == r.strides[2];
        for (int y = 0; y < ch; y++) {
            const uint8_t* u = r.planes[1] + (ptrdiff_t)y * r.strides[1];
            const uint8_t* v = r.planes[2] + (ptrdiff_t)y * r.strides[2];
            uint8_t* d = duv + (ptrdiff_t)y * w;
            if (inter && y < ch - 1) {
                std::memcpy(d, u, (size_t)w);
            } else if (ps == 1) {
                for (int x = 0; x < cw; x++) { d[x * 2] = u[x]; d[x * 2 + 1] = v[x]; }
            } else {
                for (int x = 0; x < cw; x++) { d[x * 2] = u[x * ps]; d[x * 2 + 1] = v[x * ps]; }
            }
        }
        break;
    }
    case Layout::YUY2:
    case Layout::UYVY: {
        const int yo = r.layout == Layout::YUY2 ? 0 : 1, co = 1 - yo;
        for (int y = 0; y < h; y++) {
            const uint8_t* s = r.planes[0] + (ptrdiff_t)y * r.strides[0];
            uint8_t* d = dy + (ptrdiff_t)y * w;
            for (int x = 0; x < w; x++) d[x] = s[x * 2 + yo];
        }
        for (int y = 0; y < ch; y++) {
            const uint8_t* a = r.planes[0] + (ptrdiff_t)(y * 2) * r.strides[0];
            const uint8_t* b = a + r.strides[0];
            uint8_t* d = duv + (ptrdiff_t)y * w;
            for (int x = 0; x < cw; x++) {
                d[x * 2] = (uint8_t)((a[x * 4 + co] + b[x * 4 + co] + 1) >> 1);
                d[x * 2 + 1] = (uint8_t)((a[x * 4 + co + 2] + b[x * 4 + co + 2] + 1) >> 1);
            }
        }
        break;
    }
    default: break;
    }
}

static void to_rgba(const RawFrame& r, int w, int h, uint8_t* out) {
    int bpp = 4, ro = 0, go = 1, bo = 2;
    switch (r.layout) {
    case Layout::RGBA: case Layout::RGBX: break;
    case Layout::BGRA: case Layout::BGRX: ro = 2; bo = 0; break;
    case Layout::ARGB: ro = 1; go = 2; bo = 3; break;
    case Layout::ABGR: ro = 3; go = 2; bo = 1; break;
    case Layout::RGB24: bpp = 3; break;
    case Layout::BGR24: bpp = 3; ro = 2; bo = 0; break;
    default: break;
    }
    for (int y = 0; y < h; y++) {
        const uint8_t* s = r.planes[0] + (ptrdiff_t)y * r.strides[0];
        uint8_t* d = out + (ptrdiff_t)y * w * 4;
        for (int x = 0; x < w; x++) {
            d[x * 4] = s[x * bpp + ro];
            d[x * 4 + 1] = s[x * bpp + go];
            d[x * 4 + 2] = s[x * bpp + bo];
            d[x * 4 + 3] = 255; // a camera has no alpha
        }
    }
}

void raw_to_frame_pixels(const RawFrame& r, Frame& f) {
    const int w = r.width & ~1, h = r.height & ~1;
    f.width = w;
    f.height = h;
    f.rotation = ((r.rotation % 360) + 360) % 360;
    f.matrix = r.matrix;
    f.full_range = r.full_range;
    f.timestamp_ns = r.timestamp_ns ? r.timestamp_ns : now_ns();
    f.native_buffer = nullptr;
    const bool yuv = r.layout == Layout::NV12 || r.layout == Layout::NV21 || r.layout == Layout::I420 ||
                     r.layout == Layout::YUY2 || r.layout == Layout::UYVY;
    f.format = yuv ? kNV12 : kRGBA8;
    if (r.on_release && (r.layout == Layout::NV12 || r.layout == Layout::RGBA)) {
        f.planes[0] = r.planes[0]; f.planes[1] = r.planes[1];
        f.strides[0] = r.strides[0]; f.strides[1] = r.strides[1];
        f.native_buffer = r.native_buffer;
        f.on_release = r.on_release;
        return;
    }
    if (yuv) {
        f.storage.resize((size_t)w * h * 3 / 2);
        f.planes[0] = f.storage.data();
        f.planes[1] = f.storage.data() + (size_t)w * h;
        f.strides[0] = f.strides[1] = w;
        to_nv12(r, w, h, f.storage.data(), f.storage.data() + (size_t)w * h);
    } else {
        f.storage.resize((size_t)w * h * 4);
        f.planes[0] = f.storage.data();
        f.planes[1] = nullptr;
        f.strides[0] = w * 4;
        f.strides[1] = 0;
        to_rgba(r, w, h, f.storage.data());
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// YUV -> RGB, 16.16 fixed point. The shader in shd_device_camera uses the same numbers.
// ---------------------------------------------------------------------------------------------------------------------

struct YuvCoef { int yo, ym, rv, gu, gv, bu; };
static YuvCoef coef(int matrix, bool full) {
    const double kr = matrix == kBT709 ? 0.2126 : 0.299, kb = matrix == kBT709 ? 0.0722 : 0.114, kg = 1 - kr - kb;
    const double ys = full ? 1.0 : 255.0 / 219.0, cs = full ? 1.0 : 255.0 / 224.0;
    auto fx = [](double v) { return (int)(v * 65536.0 + (v < 0 ? -0.5 : 0.5)); };
    return {full ? 0 : 16, fx(ys), fx(2 * (1 - kr) * cs), fx(2 * (1 - kb) * kb / kg * cs), fx(2 * (1 - kr) * kr / kg * cs),
            fx(2 * (1 - kb) * cs)};
}
static inline void yuv_px(const YuvCoef& c, int y, int u, int v, uint8_t* d) {
    const int yy = (y - c.yo) * c.ym + 32768;
    u -= 128; v -= 128;
    d[0] = clamp8((yy + v * c.rv) >> 16);
    d[1] = clamp8((yy - u * c.gu - v * c.gv) >> 16);
    d[2] = clamp8((yy + u * c.bu) >> 16);
    d[3] = 255;
}

void nv12_to_rgba(const Frame& in, Frame& out) {
    const int w = in.width, h = in.height;
    out.width = w; out.height = h;
    out.format = kRGBA8;
    out.rotation = in.rotation;
    out.matrix = in.matrix;
    out.full_range = in.full_range;
    out.timestamp_ns = in.timestamp_ns;
    out.storage.resize((size_t)w * h * 4);
    out.planes[0] = out.storage.data(); out.planes[1] = nullptr;
    out.strides[0] = w * 4; out.strides[1] = 0;
    const YuvCoef c = coef(in.matrix, in.full_range);
    for (int y = 0; y < h; y++) {
        const uint8_t* sy = in.planes[0] + (ptrdiff_t)y * in.strides[0];
        const uint8_t* su = in.planes[1] + (ptrdiff_t)(y / 2) * in.strides[1];
        uint8_t* d = out.storage.data() + (ptrdiff_t)y * w * 4;
        for (int x = 0; x < w; x += 2) {
            yuv_px(c, sy[x], su[x], su[x + 1], d + x * 4);
            yuv_px(c, sy[x + 1], su[x], su[x + 1], d + x * 4 + 4);
        }
    }
}

void frame_to_rgba_upright(const Frame& f, int rotation, bool mirror, uint8_t* out) {
    const bool turned = rotation % 180 != 0;
    const int ow = turned ? f.height : f.width, oh = turned ? f.width : f.height;
    const YuvCoef c = coef(f.matrix, f.full_range);
    for (int oy = 0; oy < oh; oy++) {
        uint8_t* d = out + (ptrdiff_t)oy * ow * 4;
        // the stored pixel under output column 0, and the step to the next column
        int ux = mirror ? ow - 1 : 0;
        const int du = mirror ? -1 : 1;
        int sx = 0, sy = 0, dx = 0, dy = 0;
        switch (rotation) {
        case 90: sx = oy; sy = f.height - 1 - ux; dy = -du; break;
        case 180: sx = f.width - 1 - ux; sy = f.height - 1 - oy; dx = -du; break;
        case 270: sx = f.width - 1 - oy; sy = ux; dy = du; break;
        default: sx = ux; sy = oy; dx = du; break;
        }
        if (f.format == kRGBA8) {
            for (int x = 0; x < ow; x++, sx += dx, sy += dy)
                std::memcpy(d + x * 4, f.planes[0] + (ptrdiff_t)sy * f.strides[0] + sx * 4, 4);
        } else {
            for (int x = 0; x < ow; x++, sx += dx, sy += dy) {
                const uint8_t* uv = f.planes[1] + (ptrdiff_t)(sy / 2) * f.strides[1] + (sx & ~1);
                yuv_px(c, f.planes[0][(ptrdiff_t)sy * f.strides[0] + sx], uv[0], uv[1], d + x * 4);
            }
        }
    }
}

void stored_to_shown(int rotation, bool mirrored, double& x, double& y) {
    const double a = x, b = y;
    switch (rotation) {
    case 90: x = 1 - b; y = a; break;
    case 180: x = 1 - a; y = 1 - b; break;
    case 270: x = b; y = 1 - a; break;
    default: break;
    }
    if (mirrored) x = 1 - x;
}
void shown_to_stored(int rotation, bool mirrored, double& x, double& y) {
    if (mirrored) x = 1 - x;
    const double a = x, b = y;
    switch (rotation) {
    case 90: x = b; y = 1 - a; break;
    case 180: x = 1 - a; y = 1 - b; break;
    case 270: x = 1 - b; y = a; break;
    default: break;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Picture files
// ---------------------------------------------------------------------------------------------------------------------

static void sink(void* ctx, void* data, int size) {
    auto* v = static_cast<std::vector<uint8_t>*>(ctx);
    const auto* p = static_cast<const uint8_t*>(data);
    v->insert(v->end(), p, p + size);
}

static FILE* open_utf8(const std::string& path) {
#if defined(_WIN32)
    const int n = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    std::wstring w((size_t)(n > 0 ? n : 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, w.data(), n);
    w.resize((size_t)(n > 0 ? n - 1 : 0)); // without the end mark
    FILE* f = nullptr;
    if (_wfopen_s(&f, w.c_str(), L"wb") == 0) return f;
    // no such folder: a game's save folder doesn't exist before its first file
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(w).parent_path(), ec);
    return _wfopen_s(&f, w.c_str(), L"wb") == 0 ? f : nullptr;
#else
    if (FILE* f = std::fopen(path.c_str(), "wb")) return f;
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    return std::fopen(path.c_str(), "wb");
#endif
}

static bool ends_with_ci(const std::string& s, const char* e) {
    const size_t n = std::strlen(e);
    if (s.size() < n) return false;
    for (size_t i = 0; i < n; i++) {
        char c = s[s.size() - n + i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        if (c != e[i]) return false;
    }
    return true;
}

bool write_image(const std::string& path, const uint8_t* rgba, int w, int h, int quality, int64_t& size, std::string& error) {
    std::vector<uint8_t> file;
    int ok;
    if (ends_with_ci(path, ".png")) ok = stbi_write_png_to_func(sink, &file, w, h, 4, rgba, w * 4);
    else ok = stbi_write_jpg_to_func(sink, &file, w, h, 4, rgba, quality);
    if (!ok || file.empty()) { error = "the picture could not be encoded"; return false; }
    FILE* f = open_utf8(path);
    if (!f) { error = "can't write " + path; return false; }
    const bool wrote = std::fwrite(file.data(), 1, file.size(), f) == file.size();
    const bool closed = std::fclose(f) == 0;
    if (!wrote || !closed) { error = "can't write " + path + " (disk full?)"; return false; }
    size = (int64_t)file.size();
    return true;
}

} // namespace gmcam
