#include "gt4r/race/pit_rigs.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace gt4r::race {

namespace scene = gt3r::scene;

namespace {

constexpr float kPi = 3.14159265f;

// A piece of a primitive whose triangles hang together, in the frame of the pit stop it was found at.
struct Piece {
    u32 mesh = 0, primitive = 0;
    std::vector<u32> triangles; // the first index of each, from the primitive's
    std::array<float, 3> lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
};

struct Frame {
    float x, y, z, s, c;
    std::array<float, 3> to(const float* p) const {
        const float dx = p[0] - x, dz = p[2] - z;
        return {dx * c - dz * s, p[1] - y, dx * s + dz * c};
    }
};

std::vector<Piece> pieces_at(const scene::Model& scenery, const Frame& frame) {
    constexpr float kAcross = 5.2f, kAlong = 1.5f, kLow = -0.4f, kHigh = 4.5f;
    std::vector<Piece> out;
    std::vector<u8> in;
    std::vector<u32> parent, corner;
    std::vector<u8> whole;
    for (size_t mi = 0; mi < scenery.meshes.size(); ++mi) {
        const scene::Mesh& mesh = scenery.meshes[mi];
        in.assign(mesh.vertices.size(), 0);
        bool any = false;
        for (size_t v = 0; v < in.size(); ++v) {
            const auto p = frame.to(mesh.vertices[v].pos);
            in[v] = std::fabs(p[0]) < kAcross && std::fabs(p[2]) < kAlong && p[1] > kLow && p[1] < kHigh;
            any |= in[v] != 0;
        }
        if (!any) continue;
        for (size_t pi = 0; pi < mesh.primitives.size(); ++pi) {
            const scene::Primitive& prim = mesh.primitives[pi];
            const u32* index = mesh.indices.data() + prim.first_index;
            if (std::none_of(index, index + prim.index_count, [&](u32 v) { return in[v] != 0; })) continue;
            // (corners at one place are one, whatever their vertices)
            std::map<std::array<s32, 3>, u32> spots;
            parent.clear(), whole.clear(), corner.resize(prim.index_count);
            const auto root = [&](u32 a) {
                while (parent[a] != a) a = parent[a] = parent[parent[a]];
                return a;
            };
            for (u32 i = 0; i < prim.index_count; ++i) {
                const float* p = mesh.vertices[index[i]].pos;
                const auto [it, fresh] = spots.try_emplace({s32(std::lround(p[0] * 500)), s32(std::lround(p[1] * 500)), s32(std::lround(p[2] * 500))}, u32(parent.size()));
                if (fresh) parent.push_back(it->second), whole.push_back(1);
                corner[i] = it->second;
                if (!in[index[i]]) whole[it->second] = 0;
            }
            for (u32 i = 0; i + 2 < prim.index_count; i += 3)
                for (const u32 j : {i + 1, i + 2}) parent[root(corner[j])] = root(corner[i]);
            for (u32 s = 0; s < parent.size(); ++s)
                if (!whole[s]) whole[root(s)] = 0;
            std::map<u32, Piece> pieces;
            for (u32 i = 0; i + 2 < prim.index_count; i += 3) {
                const u32 r = root(corner[i]);
                if (!whole[r]) continue;
                Piece& piece = pieces[r];
                piece.mesh = u32(mi), piece.primitive = u32(pi);
                piece.triangles.push_back(i);
                for (u32 j = i; j < i + 3; ++j) {
                    const auto p = frame.to(mesh.vertices[index[j]].pos);
                    for (size_t a = 0; a < 3; ++a) piece.lo[a] = std::min(piece.lo[a], p[a]), piece.hi[a] = std::max(piece.hi[a], p[a]);
                }
            }
            for (auto& [r, piece] : pieces) out.push_back(std::move(piece));
        }
    }
    return out;
}

} // namespace

PitRigs take_pit_rigs(scene::Model& scenery, std::span<const course::Runway::Place> stops) {
    PitRigs out;
    if (stops.size() < 2) return out;
    std::vector<std::vector<Piece>> at;
    for (const auto& p : stops) at.push_back(pieces_at(scenery, {p.pos.x, p.pos.y, p.pos.z, std::sin(p.heading + kPi), std::cos(p.heading + kPi)}));
    const auto texture = [&](const Piece& p) { return scenery.meshes[p.mesh].primitives[p.primitive].texture; };
    // The bar the hoses hung from, across the box at 2.1 to 2.6 m: its pictures are the rigs' own.
    std::set<int> own;
    std::vector<const Piece*> bars(at.size());
    for (size_t k = 0; k < at.size(); ++k)
        for (const Piece& p : at[k])
            if (p.hi[0] - p.lo[0] > 2.8f && p.lo[0] < -1.2f && p.hi[0] > 1.2f && p.hi[2] - p.lo[2] < 0.25f && p.lo[1] > 2.0f && p.hi[1] < 2.6f) bars[k] = &p, own.insert(texture(p));
    out.found = int(std::count_if(bars.begin(), bars.end(), [](const Piece* p) { return p != nullptr; }));
    if (size_t(out.found) < std::max<size_t>(2, at.size() / 2)) return {};
    float lean = 0;
    for (const Piece* p : bars)
        if (p) lean += p->lo[0] + p->hi[0];
    out.side = lean > 0 ? 1 : -1;
    // (some courses' bottles have another picture: they stand alike beside each bar)
    const auto alike = [&](const Piece& a, const Piece& b) {
        if (a.triangles.size() != b.triangles.size() || texture(a) != texture(b)) return false;
        for (size_t i = 0; i < 3; ++i)
            if (std::fabs(a.lo[i] - b.lo[i]) > 0.12f || std::fabs(a.hi[i] - b.hi[i]) > 0.12f) return false;
        return true;
    };
    std::map<std::pair<u32, u32>, std::set<u32>> gone;
    for (size_t k = 0; k < at.size(); ++k)
        for (const Piece& p : at[k]) {
            if (!bars[k]) continue;
            bool rig = own.contains(texture(p));
            if (!rig && p.hi[1] > 0.1f && p.hi[1] < 2.8f && p.lo[2] > -1.0f && p.hi[2] < 1.0f && p.lo[0] > -4.0f && p.hi[0] < 4.0f) {
                size_t n = 1;
                for (size_t j = 0; j < at.size(); ++j) n += j != k && std::any_of(at[j].begin(), at[j].end(), [&](const Piece& b) { return alike(p, b); });
                rig = n * 2 >= at.size();
            }
            if (rig) gone[{p.mesh, p.primitive}].insert(p.triangles.begin(), p.triangles.end());
        }
    for (const auto& [where, triangles] : gone) {
        scene::Mesh& mesh = scenery.meshes[where.first];
        scene::Primitive& prim = mesh.primitives[where.second];
        u32 kept = 0;
        for (u32 i = 0; i + 2 < prim.index_count; i += 3) {
            if (triangles.contains(i)) continue;
            for (u32 j = 0; j < 3; ++j) mesh.indices[prim.first_index + kept++] = mesh.indices[prim.first_index + i + j];
        }
        out.triangles += int(triangles.size());
        prim.index_count = kept;
    }
    return out;
}

} // namespace gt4r::race
