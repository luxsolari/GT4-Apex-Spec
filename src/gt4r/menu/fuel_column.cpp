#include "gt4r/menu/fuel_column.h"

#include "gt4r/menu/picture_place.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace gt4r::menu {

namespace {

using gt3r::u32;
using Image = gt3r::Tex1::Image;
using Dot = std::array<float, 4>;

constexpr float kRowTop = 245, kRowEnd = 293;    // the sixth row in the column's dots
constexpr float kTileLeft = 7, kTileRight = 50;  // its icon's tile, inside its edges
constexpr float kTileEnd = 53;                   // where the tile meets the band

// A picture at (x, y) of the column's dots, `h` of them high.
Dot dot_at(const Image& from, float x, float y, float h) {
    const float fx = std::clamp(x / float(kFuelColumnWidth) * float(from.width) - 0.5f, 0.0f, float(from.width - 1));
    const float fy = std::clamp(y / h * float(from.height) - 0.5f, 0.0f, float(from.height - 1));
    const u32 ix = u32(fx), iy = u32(fy), jx = std::min(ix + 1, from.width - 1), jy = std::min(iy + 1, from.height - 1);
    const float ax = fx - float(ix), ay = fy - float(iy);
    Dot c{};
    for (size_t k = 0; k < 4; ++k) {
        const auto at = [&](u32 px, u32 py) { return float((from.rgba[size_t(py) * from.width + px] >> (8 * k)) & 255); };
        c[k] = (at(ix, iy) * (1 - ax) + at(jx, iy) * ax) * (1 - ay) + (at(ix, jy) * (1 - ax) + at(jx, jy) * ax) * ay;
    }
    return c;
}

// The distance to a rectangle with round corners, and to a line.
float box(float x, float y, float x0, float y0, float x1, float y1, float r) {
    const float dx = std::fabs(x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, dy = std::fabs(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r;
    return std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - r;
}
float line(float x, float y, float x0, float y0, float x1, float y1) {
    const float dx = x1 - x0, dy = y1 - y0, t = std::clamp(((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
    return std::hypot(x - x0 - dx * t, y - y0 - dy * t);
}

// The pump, in the column's dots.
bool pump(float x, float y) {
    y -= kRowTop;
    if (box(x, y, 21.2f, 11.6f, 30.8f, 19.4f, 1.0f) < 0) return false; // its window
    if (box(x, y, 17.8f, 7.6f, 34.2f, 38, 2.2f) < 0 || box(x, y, 15.2f, 37.4f, 36.8f, 41, 0.8f) < 0) return true;
    constexpr float kHose = 1.15f;
    if (x > 34 && line(x, y, 34, 24.5f, 36.2f, 24.5f) < kHose) return true;
    if (line(x, y, 37.6f, 26, 37.6f, 33) < kHose || line(x, y, 43, 33, 43, 18) < kHose) return true;
    if (y > 33 && std::fabs(std::hypot(x - 40.3f, y - 33) - 2.7f) < kHose) return true;
    if (y < 26 && x > 36.2f && x < 38.8f && std::fabs(std::hypot(x - 36.2f, y - 26) - 1.4f) < kHose) return true;
    return line(x, y, 43, 18, 38, 11.6f) < 1.25f || box(x, y, 40.6f, 16, 44.2f, 22, 0.8f) < 0; // the nozzle
}

} // namespace

Image fuel_column(const Image& five, const Image& six) {
    constexpr int kSuper = 4;
    // (as fine as a texture pack's picture, and as narrow where the pack draws for a 16:9 TV)
    const u32 scale = std::clamp(five.height / 250, 3u, 6u);
    const float narrow = shape::squeeze_of(five);
    // From the disc's dots across the tile to the picture's and back: a pack's narrow tile ends at the same place.
    const auto on_picture = [narrow](float x) { return kTileEnd - (kTileEnd - x) / narrow; };
    const auto on_tile = [narrow](float x) { return kTileEnd - (kTileEnd - x) * narrow; };
    Image out;
    out.width = u32(std::lround(float(kFuelColumnWidth * scale) * narrow)), out.height = kFuelColumnHeight * scale;
    out.original_width = kFuelColumnWidth, out.original_height = kFuelColumnHeight;
    out.rgba.resize(size_t(out.width) * out.height);
    const float step_x = float(kFuelColumnWidth) / float(out.width), step_y = 1.0f / float(scale);
    for (u32 y = 0; y < out.height; ++y)
        for (u32 x = 0; x < out.width; ++x) {
            const float cx = (float(x) + 0.5f) * step_x, cy = (float(y) + 0.5f) * step_y;
            Dot c = cy < kRowTop ? dot_at(five, cx, cy, 250) : dot_at(six, cx, cy, 298);
            const float tx = on_tile(cx);
            if (tx > kTileLeft && tx < kTileRight && cy > kRowTop + 1 && cy < kRowEnd - 1) {
                // The disc's icon painted over from the tile beside it, then ours with the shadow the others have.
                const Dot a = dot_at(six, on_picture(kTileLeft), cy, 298), b = dot_at(six, on_picture(kTileRight), cy, 298);
                const float t = (tx - kTileLeft) / (kTileRight - kTileLeft);
                float ink = 0, shade = 0;
                for (int k = 0; k < kSuper * kSuper; ++k) {
                    const float sx = on_tile((float(x) + (float(k % kSuper) + 0.5f) / kSuper) * step_x), sy = (float(y) + (float(k / kSuper) + 0.5f) / kSuper) * step_y;
                    ink += pump(sx, sy) ? 1.0f : 0.0f, shade += pump(sx - 1.2f, sy - 1.2f) ? 1.0f : 0.0f;
                }
                ink /= kSuper * kSuper, shade *= 0.6f / (kSuper * kSuper);
                constexpr float kInk[3] = {170, 182, 203}; // Weight Balance's
                for (size_t k = 0; k < 3; ++k) c[k] = (a[k] + (b[k] - a[k]) * t) * (1 - shade) * (1 - ink) + kInk[k] * ink;
                c[3] = a[3] + (b[3] - a[3]) * t;
            }
            u32 dot = 0;
            for (size_t k = 0; k < 4; ++k) dot |= u32(std::clamp(c[k] + 0.5f, 0.0f, 255.0f)) << (8 * k);
            out.rgba[size_t(y) * out.width + x] = dot;
        }
    return out;
}

} // namespace gt4r::menu
