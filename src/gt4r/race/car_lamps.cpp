#include "gt4r/race/car_lamps.h"

#include "formats/course/road_build.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace gt4r::race {

namespace {

namespace scene = gt3r::scene;
constexpr float kLensEmission = 0.25f; // (car_emission's least with ray tracing on)
constexpr int kLensTexel = 56;         // the least brightness of a lens's picture that gives light (cinema_emissive.frag's gates)
constexpr double kCoverGap = 0.09;     // a cover's distance from its lens, at most (m)
constexpr double kLensArea = 0.5;      // a bare lamp's lens picture, all the car's in one shape, at most (m2)
constexpr double kLampGap = 0.15;      // a lamp's distance from its lens, at most (m)

bool emits(const scene::Primitive& p) {
    constexpr gt3r::u32 kNot = scene::kEnvironmentMap | scene::kDestAlphaAdd | scene::kDepthOnly | scene::kAlphaOnly | scene::kMultiplyDest | scene::kUnlit;
    if (!p.material.valid || (p.flags & kNot) || p.env_kind != 0) return false;
    for (int k = 0; k < 3; ++k)
        if (p.material.emission[k] + p.material.lamp_emission[k] > kLensEmission) return true;
    return false;
}

LensTriangle corners(const scene::Mesh& mesh, const gt3r::u32* i) {
    LensTriangle t;
    for (size_t c = 0; c < 3; ++c) t[c] = {mesh.vertices[i[c]].pos[0], mesh.vertices[i[c]].pos[1], mesh.vertices[i[c]].pos[2]};
    return t;
}

// Whether the picture is bright anywhere on the triangle, of 15 points over it.
bool bright(const scene::Model& m, const scene::Primitive& p, const scene::Mesh& mesh, const gt3r::u32* i) {
    if (p.texture < 0 || size_t(p.texture) >= m.textures.size()) return true;
    const scene::Texture& t = m.textures[size_t(p.texture)];
    if (!t.width || !t.height || t.rgba.size() < size_t(t.width) * t.height) return true;
    const auto texel = [](float u, bool clamp, gt3r::u32 n) {
        u = clamp ? std::clamp(u, 0.0f, 1.0f) : u - std::floor(u);
        return size_t(std::min(u * float(n), float(n - 1)));
    };
    for (int a = 0; a <= 4; ++a)
        for (int b = 0; a + b <= 4; ++b) {
            const float w[3] = {float(a) / 4, float(b) / 4, float(4 - a - b) / 4};
            float u = 0, v = 0;
            for (int c = 0; c < 3; ++c) u += w[c] * mesh.vertices[i[c]].uv[0], v += w[c] * mesh.vertices[i[c]].uv[1];
            const gt3r::u32 x = t.rgba[texel(v, t.clamp_v, t.height) * t.width + texel(u, t.clamp_u, t.width)];
            if (int(std::max({x & 255, (x >> 8) & 255, (x >> 16) & 255})) >= kLensTexel) return true;
        }
    return false;
}

double triangle_area(const LensTriangle& t) {
    std::array<double, 3> a{}, b{};
    for (size_t c = 0; c < 3; ++c) a[c] = double(t[1][c]) - t[0][c], b[c] = double(t[2][c]) - t[0][c];
    return 0.5 * std::hypot(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
}

bool near_lens(const std::array<float, 3>& p, const std::vector<LensTriangle>& lenses, double gap) {
    return std::any_of(lenses.begin(), lenses.end(), [&](const LensTriangle& t) {
        return gt3r::course::point_triangle_distance2(p, t[0], t[1], t[2]) <= gap * gap;
    });
}

} // namespace

std::vector<LensTriangle> lit_lenses(const scene::Model& m, int lod) {
    std::vector<LensTriangle> out;
    for (const scene::Mesh& mesh : m.meshes) {
        if (mesh.lod != lod) continue;
        for (const scene::Primitive& p : mesh.primitives) {
            if (!emits(p)) continue;
            for (gt3r::u32 k = 0; k + 2 < p.index_count; k += 3)
                if (const gt3r::u32* i = &mesh.indices[p.first_index + k]; bright(m, p, mesh, i)) out.push_back(corners(mesh, i));
        }
    }
    return out;
}

int mark_lamp_covers(scene::Model& m) {
    constexpr gt3r::u32 kNot = scene::kAdditive | scene::kEnvironmentMap | scene::kDestAlphaAdd | scene::kNoDepthWrite | scene::kAlphaOnly |
                               scene::kMultiplyDest | scene::kDepthOnly;
    int marked = 0, lod = -1;
    std::vector<LensTriangle> lenses;
    for (scene::Mesh& mesh : m.meshes) {
        if (mesh.lod != lod) lenses = lit_lenses(m, lod = mesh.lod);
        if (lenses.empty()) continue;
        for (scene::Primitive& p : mesh.primitives) {
            if (!(p.flags & scene::kAlphaBlend) || (p.flags & kNot) || p.env_kind != 0 || emits(p)) continue;
            // (by area: one that only touches a lens, a bonnet's or a windscreen's, stays)
            double all = 0, over = 0;
            for (gt3r::u32 k = 0; k + 2 < p.index_count; k += 3) {
                const LensTriangle t = corners(mesh, &mesh.indices[p.first_index + k]);
                std::array<float, 3> mid{};
                for (size_t c = 0; c < 3; ++c) mid[c] = (t[0][c] + t[1][c] + t[2][c]) / 3;
                const double area = triangle_area(t);
                all += area;
                if (near_lens(mid, lenses, kCoverGap)) over += area;
            }
            if (all > 0 && over >= 0.5 * all) p.flags |= scene::kLampCover, ++marked;
        }
    }
    return marked;
}

int mark_bare_lenses(scene::Model& m, const gt3r::race::LampDefs& lamps) {
    // (most bare lamps have their lit picture laid over the lens, unlit and often added; the others a painted one)
    constexpr gt3r::u32 kNot = scene::kEnvironmentMap | scene::kDestAlphaAdd | scene::kDepthOnly | scene::kAlphaOnly | scene::kMultiplyDest | scene::kGlass;
    int marked = 0;
    for (scene::Mesh& mesh : m.meshes)
        for (scene::Primitive& p : mesh.primitives) {
            if ((p.flags & kNot) || p.env_kind != 0 || emits(p)) continue;
            if (!p.material.valid && !(p.flags & scene::kUnlit)) continue;
            bool near = false;
            double area = 0; // (the body's own paint may be as red: a lens is a small shape)
            for (gt3r::u32 k = 0; k + 2 < p.index_count; k += 3) {
                const LensTriangle t = corners(mesh, &mesh.indices[p.first_index + k]);
                area += triangle_area(t);
                for (size_t l = 1; l < 3 && !near; ++l)
                    for (const gt3r::race::LampDef& d : lamps[l])
                        if (gt3r::course::point_triangle_distance2({d.rec.pos.x, d.rec.pos.y, d.rec.pos.z}, t[0], t[1], t[2]) <= kLampGap * kLampGap) near = true;
            }
            if (near && area < kLensArea) p.flags |= scene::kBareLens, ++marked;
        }
    return marked;
}

bool lamp_has_lens(const gt3r::race::CarLampRecord& l, const std::vector<LensTriangle>& lenses) {
    return near_lens({l.pos.x, l.pos.y, l.pos.z}, lenses, kLampGap);
}

gt3r::race::LampDefs read_car_lamps(gt3r::ByteSpan file, size_t info) {
    gt3r::race::LampDefs out;
    if (!info || info + 0x30 > file.size()) return out;
    auto f = [&](size_t o) {
        float v;
        std::memcpy(&v, file.data() + o, 4);
        return v;
    };
    // 0x70 bytes each: a matrix whose rows are the lamp's axes and place (the third axis points into the
    // car, against the light), its sizes against the course's lamp, the point tested for being in sight,
    // its color, power and flags.
    for (size_t l = 0; l < 3; ++l) {
        const gt3r::u32 n = gt3r::rd32(file, info + 0x18 + 8 * l), at = gt3r::rd32(file, info + 0x1C + 8 * l);
        for (gt3r::u32 i = 0; i < n && i < 32 && at + 0x70 * size_t(i) + 0x70 <= file.size(); ++i) {
            const size_t o = at + 0x70 * size_t(i);
            gt3r::race::LampDef d;
            gt3r::race::CarLampRecord& r = d.rec;
            r.xaxis = {f(o), f(o + 4), f(o + 8)};
            r.view_axis = {f(o + 0x20), f(o + 0x24), f(o + 0x28)};
            r.pos = {f(o + 0x30), f(o + 0x34), f(o + 0x38)};
            r.a = f(o + 0x40), r.b = f(o + 0x44);
            r.test = {f(o + 0x48), f(o + 0x4C), f(o + 0x50)};
            // The lamp's own color (+0x54: white ahead, red behind), which the course's lamp color and the list's strength
            // multiply (0x3B8A7C); the power of its directional factor (+0x60, by the course's factor: set_lamp_type_factor).
            r.rgb = {f(o + 0x54), f(o + 0x58), f(o + 0x5C)};
            r.exponent = int(std::min(gt3r::rd32(file, o + 0x60), 1u << 20));
            r.fade = (gt3r::rd16(file, o + 0x64) & 1) != 0;
            d.spoiler = (gt3r::rd16(file, o + 0x64) & 2) != 0; // a lamp of the stock spoiler, which a wing replaces
            // A lamp that flashes (+0x66: its pattern 1 or 2, +0x68: its phase in seconds; the lit list's, RaceCarModel::vf36).
            d.flash = int(gt3r::rd16(file, o + 0x66)), d.flash_phase = f(o + 0x68);
            out[l].push_back(d);
        }
    }
    return out;
}

} // namespace gt4r::race
