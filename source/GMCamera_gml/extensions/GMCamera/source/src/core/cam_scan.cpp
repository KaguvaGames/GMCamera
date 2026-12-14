// QR codes and barcodes, read by ZXing-C++ (third_party/zxing, Apache-2.0).
#include "cam_core.h"
#include "ReadBarcode.h"
#include "Version.h"
#include <algorithm>
#include <cmath>

namespace gmcam {

namespace {

using ZXing::BarcodeFormat;

// The bits are DeviceCameraCode
struct CodeKind { int bit; BarcodeFormat format; };
const CodeKind kKinds[] = {
    {1, BarcodeFormat::QRCode},      {2, BarcodeFormat::MicroQRCode}, {4, BarcodeFormat::DataMatrix},
    {8, BarcodeFormat::Aztec},       {16, BarcodeFormat::PDF417},     {32, BarcodeFormat::EAN13},
    {64, BarcodeFormat::EAN8},       {128, BarcodeFormat::UPCA},      {256, BarcodeFormat::UPCE},
    {512, BarcodeFormat::Code128},   {1024, BarcodeFormat::Code39},   {2048, BarcodeFormat::Code93},
    {4096, BarcodeFormat::Codabar},  {8192, BarcodeFormat::ITF},
};

int bit_of(const ZXing::Barcode& b) {
    const BarcodeFormat f = b.format();
    if (f == BarcodeFormat::MicroQRCode) return 2;
    for (auto& k : kKinds)
        if (f == k.format) return k.bit;
    for (auto& k : kKinds)
        if (k.bit != 2 && f <= k.format) return k.bit; // Code39Std is a Code39, ISBN an EAN13...
    if (b.symbology() == BarcodeFormat::EANUPC) return 32;
    return 0;
}

std::vector<Code> read(const ZXing::ImageView& view, int formats, bool thorough) {
    std::vector<BarcodeFormat> want;
    for (auto& k : kKinds)
        if (formats == 0 || (formats & k.bit)) want.push_back(k.format);
    std::vector<Code> out;
    if (want.empty()) return out;
    ZXing::ReaderOptions o;
    o.formats(ZXing::BarcodeFormats(std::move(want)));
    o.tryRotate(true).tryHarder(thorough).tryInvert(thorough).tryDownscale(true).maxNumberOfSymbols(16);
    for (const auto& b : ZXing::ReadBarcodes(view, o)) {
        if (!b.isValid()) continue;
        Code c;
        c.format = bit_of(b);
        if (!c.format || (formats && !(formats & c.format))) continue;
        c.text = b.text();
        const auto& p = b.position();
        for (int i = 0; i < 4; i++) { c.corners[i * 2] = p[(size_t)i].x; c.corners[i * 2 + 1] = p[(size_t)i].y; }
        out.push_back(std::move(c));
    }
    return out;
}

} // namespace

std::vector<Code> scan_frame(const Frame& f, const ScanOptions& o, bool mirrored) {
    // the region is in the picture the player sees; the pixels are neither turned nor flipped
    double x0 = o.x, y0 = o.y, x1 = o.x + o.w, y1 = o.y + o.h;
    shown_to_stored(f.rotation, mirrored, x0, y0);
    shown_to_stored(f.rotation, mirrored, x1, y1);
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);
    const int left = std::clamp((int)std::floor(x0 * f.width), 0, f.width), top = std::clamp((int)std::floor(y0 * f.height), 0, f.height);
    const int right = std::clamp((int)std::ceil(x1 * f.width), 0, f.width), bottom = std::clamp((int)std::ceil(y1 * f.height), 0, f.height);
    if (right - left < 16 || bottom - top < 16) return {};

    const bool rgba = f.format == kRGBA8;
    const uint8_t* p = f.planes[0] + (ptrdiff_t)top * f.strides[0] + (ptrdiff_t)left * (rgba ? 4 : 1);
    const ZXing::ImageView view(p, right - left, bottom - top, rgba ? ZXing::ImageFormat::RGBA : ZXing::ImageFormat::Lum, f.strides[0]);
    std::vector<Code> codes = read(view, o.formats, o.thorough);
    for (auto& c : codes)
        for (int i = 0; i < 4; i++) {
            double x = (c.corners[i * 2] + left) / f.width, y = (c.corners[i * 2 + 1] + top) / f.height;
            stored_to_shown(f.rotation, mirrored, x, y);
            c.corners[i * 2] = x;
            c.corners[i * 2 + 1] = y;
        }
    return codes;
}

std::vector<Code> scan_rgba(const uint8_t* rgba, int w, int h, int formats, bool thorough) {
    const ZXing::ImageView view(rgba, w, h, ZXing::ImageFormat::RGBA, w * 4);
    std::vector<Code> codes = read(view, formats, thorough);
    for (auto& c : codes)
        for (int i = 0; i < 4; i++) { c.corners[i * 2] /= w; c.corners[i * 2 + 1] /= h; }
    return codes;
}

const char* scan_library() { return "ZXing-C++ " ZXING_VERSION_STR; }

} // namespace gmcam
