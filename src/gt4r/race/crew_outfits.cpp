#include "gt4r/race/crew_outfits.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace gt4r::race {
namespace {

using Color = std::array<float, 3>; // 0..255, as the middle of its cloth shows it

struct Outfit {
    Color jacket, trousers, panel, cuffs, gloves, helmet;
    bool light_letters; // on a dark jacket
};

constexpr Outfit kOutfits[kCrewOutfits] = {
    {},
    {{205, 205, 205}, {128, 20, 24}, {34, 34, 38}, {200, 200, 200}, {120, 24, 28}, {176, 26, 30}, false},   // red and white
    {{196, 202, 212}, {28, 58, 132}, {214, 172, 34}, {214, 172, 34}, {34, 60, 128}, {34, 70, 158}, false},  // blue and yellow
    {{58, 58, 62}, {34, 34, 36}, {168, 132, 62}, {168, 132, 62}, {44, 44, 46}, {46, 46, 50}, true},         // black and gold
    {{214, 176, 40}, {48, 48, 52}, {36, 36, 40}, {214, 176, 40}, {48, 48, 52}, {220, 184, 44}, false},      // yellow and black
    {{138, 178, 202}, {112, 154, 182}, {206, 98, 32}, {206, 98, 32}, {196, 96, 36}, {142, 184, 208}, false}, // light blue and orange
};

// How bright the disc's cloth is in the middle of each part.
constexpr float kJacket = 185, kTrousers = 62, kPanel = 46, kCuffs = 118, kGloves = 70, kHelmet = 160;

float step(float lo, float hi, float v) {
    const float t = std::clamp((v - lo) / (hi - lo), 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

// Where the sleeves end on the picture (its columns run from the shoulder to the wrist: 206 the elbow) and the shorts (its
// rows run down the leg: 221 the knee, 256 the boot).
constexpr float kSleeve = 176, kShorts = 211, kSocks = 248;

bool limb(u32 x, u32 y) { return (x >= 128 && y < 64 && float(x) > kSleeve - 6) || (x < 128 && float(y) > kShorts - 3); }

// The arms and legs of the light kit: skin with a little of the folds' light as its muscles', the sleeves' and shorts' bands,
// the shade under them and the socks.
void bare(gt3r::scene::Texture& out, const gt3r::scene::Texture& own, const Outfit& o, int outfit) {
    constexpr Color kSkin{150, 104, 78}, kWhite{196, 196, 196};
    const Color band = outfit ? o.trousers : Color{196, 92, 28}, sock = outfit == 3 ? o.panel : kWhite;
    const std::vector<u32>& from = own.rgba.vec();
    std::vector<u32>& v = out.rgba.edit();
    for (u32 y = 0; y < 256; ++y)
        for (u32 x = 0; x < 256; ++x) {
            if (!limb(x, y)) continue;
            const bool arm = x >= 128;
            // (the folds, blurred: within the limb's own part, going round)
            float sum = 0, n = 0;
            for (int dy = -4; dy <= 4; dy += 2)
                for (int dx = -4; dx <= 4; dx += 2) {
                    const u32 px = arm ? u32(std::clamp(int(x) + dx, 170, 255)) : u32(int(x) + dx) & 127;
                    const u32 py = arm ? u32(int(y) + dy) & 63 : u32(std::clamp(int(y) + dy, 190, 212));
                    const u32 c = from[py * 256 + px];
                    sum += float((c & 255) + (c >> 8 & 255) + (c >> 16 & 255)) / 3, n += 1;
                }
            const float middle = arm ? 165.0f : 38.0f, fold = std::clamp(sum / n / middle, 0.6f, 1.4f);
            const float along = arm ? float(x) - kSleeve : float(y) - kShorts; // (past the hem)
            Color c;
            for (size_t k = 0; k < 3; ++k) c[k] = kSkin[k] * (1 + (fold - 1) * 0.35f) * (0.62f + 0.38f * step(0, arm ? 7.0f : 5.0f, along));
            if (along < 0)
                for (size_t k = 0; k < 3; ++k) c[k] = band[k] * (0.8f + 0.2f * fold);
            else if (!arm && float(y) >= kSocks)
                for (size_t k = 0; k < 3; ++k) c[k] = sock[k] * (y % 3 ? 1.0f : 0.88f) * (float(y) < kSocks + 1 ? 0.8f : 1.0f);
            u32& texel = v[y * 256 + x];
            texel = (texel & 0xFF000000u) | u32(std::clamp(c[0], 0.0f, 255.0f)) | u32(std::clamp(c[1], 0.0f, 255.0f)) << 8 | u32(std::clamp(c[2], 0.0f, 255.0f)) << 16;
        }
}

// A limb's middle and how much of the cloth's width it has, along it.
struct Ring {
    float at, a, b, share;
};
template <size_t N> Ring ring(const Ring (&r)[N], float at) {
    if (at <= r[0].at) return r[0];
    for (size_t i = 1; i < N; ++i)
        if (at < r[i].at) {
            const float t = (at - r[i - 1].at) / (r[i].at - r[i - 1].at);
            return {at, r[i - 1].a + (r[i].a - r[i - 1].a) * t, r[i - 1].b + (r[i].b - r[i - 1].b) * t, r[i - 1].share + (r[i].share - r[i - 1].share) * t};
        }
    return r[N - 1];
}

} // namespace

void bare_limb(float pos[3]) {
    // (the arm by how far out, its middle's height and depth; the leg by its height, its middle's place across and depth)
    static constexpr Ring kArm[] = {{0.37f, 1.405f, 0.01f, 1}, {0.43f, 1.38f, 0.02f, 0.80f}, {0.49f, 1.365f, 0.03f, 0.76f}, {0.56f, 1.345f, 0.045f, 0.76f}, {0.62f, 1.325f, 0.07f, 0.96f}, {0.64f, 1.32f, 0.07f, 1}};
    static constexpr Ring kLeg[] = {{0.195f, 0.172f, -0.05f, 1}, {0.24f, 0.165f, -0.05f, 0.80f}, {0.38f, 0.145f, -0.02f, 0.74f}, {0.48f, 0.142f, 0.01f, 0.72f}, {0.56f, 0.131f, 0.02f, 0.80f}, {0.62f, 0.115f, 0.01f, 1}};
    const float out = std::fabs(pos[0]), way = pos[0] < 0 ? -1.0f : 1.0f;
    if (pos[1] > 1.15f && out > 0.37f && out < 0.64f) {
        const Ring r = ring(kArm, out);
        pos[1] = r.a + (pos[1] - r.a) * r.share, pos[2] = r.b + (pos[2] - r.b) * r.share;
    } else if (pos[1] > 0.195f && pos[1] < 0.62f) {
        const Ring r = ring(kLeg, pos[1]);
        pos[0] = way * (r.a + (out - r.a) * r.share), pos[2] = r.b + (pos[2] - r.b) * r.share;
    }
}

int crew_outfit(std::string_view car, int paint) {
    u32 h = 2166136261u;
    for (const char c : car) h = (h ^ u8(c)) * 16777619u;
    h = (h ^ u32(paint)) * 16777619u;
    return int((h ^ h >> 15) % u32(kCrewOutfits));
}

bool is_crew_suit(const gt3r::scene::Texture& t) {
    if (t.width != 256 || t.height != 256 || t.rgba.size() != 256 * 256) return false;
    // (green trousers in the lower left, blue gloves right of the middle)
    const std::vector<u32>& v = t.rgba.vec();
    int green = 0, blue = 0;
    for (u32 y = 140; y < 210; ++y)
        for (u32 x = 4; x < 120; ++x) {
            const u32 c = v[y * 256 + x];
            green += int(c >> 8 & 255) > int(c & 255) && int(c >> 8 & 255) > int(c >> 16 & 255);
        }
    for (u32 y = 70; y < 128; ++y)
        for (u32 x = 130; x < 188; ++x) blue += int(v[y * 256 + x] >> 16 & 255) > int(v[y * 256 + x] & 255) + 20;
    return green > 70 * 116 / 2 && blue > 58 * 58 / 4;
}

gt3r::scene::Texture crew_suit(const gt3r::scene::Texture& own, int outfit, bool light_kit) {
    gt3r::scene::Texture out = own;
    if (outfit < 0 || outfit >= kCrewOutfits || (!outfit && !light_kit) || !is_crew_suit(own)) return out;
    if (light_kit) bare(out, own, kOutfits[outfit], outfit);
    if (!outfit) return out;
    const Outfit& o = kOutfits[outfit];
    std::vector<u32>& v = out.rgba.edit();
    for (u32 y = 0; y < 256; ++y)
        for (u32 x = 0; x < 256; ++x) {
            const bool suit = x < 128 || y < 64, gloves = x >= 128 && x < 192 && y >= 64 && y < 132, helmet = x >= 128 && y >= 190 && y < 222;
            if ((!suit && !gloves && !helmet) || (light_kit && limb(x, y))) continue;
            u32& texel = v[y * 256 + x];
            const float r = float(texel & 255), g = float(texel >> 8 & 255), b = float(texel >> 16 & 255);
            const float hi = std::max({r, g, b}), lo = std::min({r, g, b}), light = (r + g + b) / 3, color = hi > 0 ? (hi - lo) / hi : 0;
            Color c{r, g, b};
            const auto dye = [&](const Color& to, float middle, float share) {
                float bright = light / middle;
                if (middle < kHelmet && bright > 1) bright = 1 + (bright - 1) * 0.35f; // (the faded cloth of the back, not to white)
                for (int k = 0; k < 3; ++k) c[size_t(k)] += (std::min(to[size_t(k)] * bright, 255.0f) - c[size_t(k)]) * share;
            };
            const float plain = 1 - step(0.16f, 0.32f, color);
            if (helmet) {
                // (the shell: what is light and without color; the goggles, the headset and the face stay)
                dye(o.helmet, kHelmet, plain * step(70, 120, light) * (1 - step(210, 222, float(y))));
            } else if (gloves) {
                if (b >= hi) dye(o.gloves, kGloves, step(0.25f, 0.45f, color));
            } else {
                // The jacket with its letters is the upper part and the sleeves; the rest is the cloth in colors.
                const bool lettered = x >= 128 || (x < 64 && y >= 36 && y < 98) || (x >= 64 && y < 78);
                if (lettered) {
                    // (the dark letters, black and navy, turn light on a dark jacket; the sleeves have none)
                    const float letter = o.light_letters && x < 128 && b + 12 >= r ? 1 - step(75, 140, hi) : 0.0f;
                    dye(o.jacket, kJacket, plain);
                    for (float& k : c) k += (205.0f - k) * letter;
                } else if (color > 0.1f) {
                    const float share = step(0.1f, 0.24f, color);
                    if (r >= g && g >= b) dye(o.cuffs, kCuffs, r > 1.35f * g ? share : 0.0f);
                    else if (b >= g) dye(o.panel, kPanel, share);
                    else dye(o.trousers, kTrousers, share);
                }
            }
            texel = (texel & 0xFF000000u) | u32(std::clamp(c[0], 0.0f, 255.0f)) | u32(std::clamp(c[1], 0.0f, 255.0f)) << 8 | u32(std::clamp(c[2], 0.0f, 255.0f)) << 16;
        }
    return out;
}

} // namespace gt4r::race
