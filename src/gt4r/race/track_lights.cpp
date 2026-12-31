#include "gt4r/race/track_lights.h"

#include "base/log.h"

#include <SDL3/SDL_stdinc.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <utility>

namespace gt4r::race {

using gt3r::u32;
using gt3r::render::Vec3;

namespace {

struct BuiltIn {
    const char* course;
    const char* layout;
};
constexpr BuiltIn kLayouts[] = {
    {"trialmt", R"(
[run]
every = 55
)"},
    {"deepforest", R"(
[run]
every = 55
)"},
};

Vec3 vec(const course::Vec3& v) { return {v.x, v.y, v.z}; }
float flat(const Vec3& a) { return std::hypot(a.x, a.z); }

// A place along the lap: its middle, edges and the way across it (unit, level, from left to right). The course's own lines
// reach far past the road (26 m to a side on Trial Mountain); between_walls() narrows one to what lies between the walls.
struct Across {
    Vec3 left, middle, right, dir;
};

class Line {
public:
    // (the file's list starts mid-lap)
    explicit Line(const course::Runway& road) : road_(road), points_(road.checkpoints) {
        std::sort(points_.begin(), points_.end(), [](const auto& a, const auto& b) { return a.v < b.v; });
    }
    float length() const { return road_.length; }
    Across at(float v) const {
        const auto& c = points_;
        v = wrap(v);
        // (the last one's stretch ends at the first)
        size_t i = size_t(std::upper_bound(c.begin(), c.end(), v, [](float x, const course::Runway::Checkpoint& k) { return x < k.v; }) - c.begin());
        const auto& b = c[i % c.size()];
        const auto& a = c[(i + c.size() - 1) % c.size()];
        const float span = wrap(b.v - a.v), t = span > 0.01f ? std::clamp(wrap(v - a.v) / span, 0.0f, 1.0f) : 0.0f;
        const auto mix = [t](const course::Vec3& p, const course::Vec3& q) { return vec(p) + (vec(q) - vec(p)) * t; };
        Across r{mix(a.left, b.left), mix(a.middle, b.middle), mix(a.right, b.right), {}};
        r.dir = r.right - r.left, r.dir.y = 0;
        r.dir = gt3r::render::normalize(r.dir);
        return r;
    }
    // How the road bends around `v`, radians over 60 m: above 0 to the right.
    float bend(float v) const {
        const auto way = [&](float x) { return at(x + 6).middle - at(x - 6).middle; };
        const Vec3 a = way(v - 30), b = way(v + 30);
        const Vec3 across = at(v).dir;
        const Vec3 turn = gt3r::render::normalize(b) - gt3r::render::normalize(a);
        return turn.x * across.x + turn.z * across.z;
    }
    float wrap(float v) const {
        v = std::fmod(v, road_.length);
        return v < 0 ? v + road_.length : v;
    }

private:
    const course::Runway& road_;
    std::vector<course::Runway::Checkpoint> points_;
};

// How far from `from` along `dir` (level, unit) the first wall stands, up to `most`; `most` when none does.
float wall_distance(const course::Runway& road, const std::vector<std::pair<u32, u32>>& walls, const Vec3& from, const Vec3& dir, float most) {
    float best = most;
    for (const auto& [i, j] : walls) {
        const Vec3 a = vec(road.wall_vertices[i].pos), b = vec(road.wall_vertices[j].pos);
        if (std::min(a.y, b.y) > from.y + 6 || std::max(a.y, b.y) < from.y - 6) continue; // (another part of the course, over or under)
        const float ex = b.x - a.x, ez = b.z - a.z, det = dir.x * ez - dir.z * ex;
        if (std::fabs(det) < 1e-6f) continue;
        const float px = a.x - from.x, pz = a.z - from.z;
        const float t = (px * ez - pz * ex) / det, s = (px * dir.z - pz * dir.x) / det;
        if (t > 0 && t < best && s >= 0 && s <= 1) best = t;
    }
    return best;
}

Across between_walls(const course::Runway& road, const std::vector<std::pair<u32, u32>>& walls, Across a) {
    const float l = wall_distance(road, walls, a.middle, a.dir * -1.0f, std::min(flat(a.left - a.middle), 16.0f));
    const float r = wall_distance(road, walls, a.middle, a.dir, std::min(flat(a.right - a.middle), 16.0f));
    const auto ground = [&](Vec3 p) {
        float y = p.y;
        if (road.height_at(p.x, p.z, a.middle.y + 3.0f, y)) p.y = y;
        return p;
    };
    const Vec3 from = a.middle;
    a.left = ground(from - a.dir * l), a.right = ground(from + a.dir * r), a.middle = ground(from + a.dir * (0.5f * (r - l)));
    return a;
}

constexpr float kLight = 1100.0f; // a lamp's strength 9 m over the road (by eye, against the headlamps)

void set_light(TrackLamp& l, const LampRun& run, const Vec3& target) {
    const Vec3 to = target - l.head;
    const float d = std::sqrt(gt3r::render::dot(to, to));
    l.aim = gt3r::render::normalize(to);
    l.color = run.color;
    // (the light falls with the square of the way: a lamp farther off gets as much more, up to a point)
    l.gain = kLight * run.power * std::clamp(d * d / 100.0f, 0.3f, 4.0f);
    l.range = std::clamp(4.0f * d, 30.0f, 75.0f);
}

} // namespace

std::vector<LampRun> parse_lamp_runs(const gt3r::IniDocument& layout) {
    std::vector<LampRun> runs;
    for (const gt3r::IniDocument::Section& s : layout.sections()) {
        if (s.name != "run" && s.name.rfind("run ", 0) != 0) continue;
        LampRun r;
        for (const auto& [key, raw] : s.entries) {
            const std::string value = gt3r::ini_value(raw);
            if (key == "from") r.from = gt3r::parse_range(value, 0, 0, 100000);
            else if (key == "to") r.to = gt3r::parse_range(value, 0, 0, 100000);
            else if (key == "every") r.every = gt3r::parse_range(value, 50, 0, 1000); // (0: no lamps there)
            else if (key == "height") r.height = gt3r::parse_range(value, 9, 3, 40);
            else if (key == "power") r.power = gt3r::parse_range(value, 1, 0, 10);
            else if (key == "side")
                r.side = value == "left" ? LampRun::Side::Left : value == "right" ? LampRun::Side::Right : value == "both" ? LampRun::Side::Both
                       : value == "alternate" ? LampRun::Side::Alternate : LampRun::Side::Outside;
            else if (key == "color" && value == "white") r.color = {0.90f, 0.95f, 1.0f};
            else if (key == "color" && value == "sodium") r.color = {1.0f, 0.62f, 0.28f};
        }
        if (r.every > 0) r.every = std::max(r.every, 8.0f);
        runs.push_back(r);
    }
    return runs;
}

std::vector<LampRun> lamp_runs(const std::string& course, const std::string& folder, float length) {
    const auto of = [&](const std::string& name) -> std::optional<gt3r::IniDocument> {
        if (std::optional<gt3r::IniDocument> own = gt3r::IniDocument::load(folder + "/" + name + ".ini")) return own;
        for (const BuiltIn& b : kLayouts)
            if (name == b.course) return gt3r::IniDocument::parse(b.layout);
        return std::nullopt;
    };
    if (const auto own = of(course)) return parse_lamp_runs(*own);
    if (course.rfind("r_", 0) != 0) return {};
    const auto forward = of(course.substr(2));
    if (!forward) return {};
    std::vector<LampRun> runs = parse_lamp_runs(*forward);
    for (LampRun& r : runs) {
        if (r.from != 0 || r.to != 0) r = [&] { LampRun m = r; m.from = std::max(length - r.to, 0.0f), m.to = std::max(length - r.from, 0.0f); return m; }();
        if (r.side == LampRun::Side::Left) r.side = LampRun::Side::Right;
        else if (r.side == LampRun::Side::Right) r.side = LampRun::Side::Left;
    }
    return runs;
}

std::vector<TrackLamp> place_lamps(const std::vector<LampRun>& runs, const course::Runway& road, const gt3r::race::Occluder& scenery) {
    std::vector<TrackLamp> lamps;
    if (road.checkpoints.size() < 3 || !(road.length > 0)) return lamps;
    const Line line(road);
    const std::vector<std::pair<u32, u32>> walls = road.wall_segments();
    const auto covers = [&](const LampRun& r, float v) {
        if (r.from == 0 && r.to == 0) return true;
        return r.from <= r.to ? v >= r.from && v < r.to : v >= r.from || v < r.to;
    };
    // The roof over the road at `a`, 0 for none: over its middle and both sides, so a tree's branch or a footbridge's edge is not one.
    const auto roof = [&](const Across& a) {
        float lowest = 1e9f, highest = 0;
        for (const Vec3& p : {a.middle, a.middle + (a.left - a.middle) * 0.6f, a.middle + (a.right - a.middle) * 0.6f}) {
            const float h = scenery.nearest(p + Vec3{0, 1.5f, 0}, {0, 1, 0}, 14.0f) + 1.5f;
            lowest = std::min(lowest, h), highest = std::max(highest, h);
        }
        return highest < 15.4f && lowest > 3.5f ? lowest : 0.0f;
    };
    // GT4R_TRACK_LIGHTS=1 (developer): why a lamp found no place, and where each stands.
    const bool report = SDL_getenv("GT4R_TRACK_LIGHTS") != nullptr;
    const auto post = [&](const LampRun& run, float v, const Across& a, bool right) {
        const Vec3 out = right ? a.dir : a.dir * -1.0f;
        const Vec3 edge = right ? a.right : a.left;
        const float half = flat(edge - a.middle);
        const float wall = wall_distance(road, walls, a.middle, out, half + 16.0f);
        TrackLamp l;
        l.v = v;
        const float beside = wall < half + 15.9f ? wall + 0.8f : half + 7.0f;
        Vec3 at = a.middle + out * beside;
        l.head = at - out * 1.6f, l.head.y = a.middle.y + run.height;
        // The ground under the post; a cliff that rises over the lamp, or a drop, leaves no room.
        const float down = scenery.nearest({at.x, l.head.y, at.z}, {0, -1, 0}, run.height + 12.0f);
        if (down < 2.5f) {
            if (report) LOG_INFO("Lamps: %5.0f m %s: no room (%.1f m under it, wall at %.1f, edge %.1f)", v, right ? "right" : "left", down, wall, half);
            return false;
        }
        at.y = down < run.height + 11.9f ? l.head.y - down : a.middle.y;
        l.foot = at;
        // The lamp must see the middle of the road, and both its sides must not be behind something.
        for (const Vec3& p : {a.middle, a.middle + (edge - a.middle) * 0.7f})
            if (scenery.segment_blocked(l.head - Vec3{0, 0.3f, 0}, p + Vec3{0, 0.4f, 0})) {
                if (report) LOG_INFO("Lamps: %5.0f m %s: hidden from the road (wall at %.1f, edge %.1f)", v, right ? "right" : "left", wall, half);
                return false;
            }
        set_light(l, run, a.middle);
        lamps.push_back(l);
        return true;
    };
    for (size_t r = 0; r < runs.size(); ++r) {
        const LampRun& run = runs[r];
        if (run.every <= 0) continue;
        const bool whole = run.from == 0 && run.to == 0;
        const float span = whole ? road.length : line.wrap(run.to - run.from);
        const int n = std::max(int(span / run.every), 1);
        const float step = whole ? span / float(n) : run.every; // (around the whole lap: no short gap at the line)
        bool last_right = false;
        float last_roof = -1000;
        for (float s = 0.5f * step; s < span; s += 2.0f) { // (looked at every 2 m: a tunnel's lamps are closer together)
            const float v = line.wrap(run.from + s);
            bool later = false;
            for (size_t k = r + 1; k < runs.size(); ++k) later |= covers(runs[k], v);
            if (later) continue;
            const Across a = between_walls(road, walls, line.at(v));
            if (const float h = roof(a); h > 0) {
                if (s - last_roof < 18.0f) continue;
                last_roof = s;
                TrackLamp l;
                l.v = v, l.ceiling = true;
                l.head = a.middle + Vec3{0, h - 0.25f, 0}, l.foot = l.head;
                LampRun low = run;
                low.power *= 0.8f;
                set_light(l, low, a.middle);
                l.aim = {0, -1, 0};
                lamps.push_back(l);
                continue;
            }
            const float k = std::fmod(s - 0.5f * step, step);
            if (k >= 2.0f) continue;
            const float bend = line.bend(v);
            if (std::fabs(bend) > 0.12f) last_right = bend < 0;
            else if (run.side == LampRun::Side::Alternate) last_right = !last_right;
            const bool right = run.side == LampRun::Side::Left ? false : run.side == LampRun::Side::Right ? true : last_right;
            if (run.side == LampRun::Side::Both) post(run, v, a, false), post(run, v, a, true);
            else if (!post(run, v, a, right)) post(run, v, a, !right);
        }
    }
    if (report)
        for (const TrackLamp& l : lamps) LOG_INFO("Lamps: %5.0f m %s head %.0f %.0f %.0f gain %.0f range %.0f", l.v, l.ceiling ? "roof" : "post", l.head.x, l.head.y, l.head.z, l.gain, l.range);
    std::sort(lamps.begin(), lamps.end(), [](const TrackLamp& a, const TrackLamp& b) { return a.v < b.v; });
    return lamps;
}

gt3r::scene::Model lamp_posts(const std::vector<TrackLamp>& lamps) {
    gt3r::scene::Model model;
    model.name = "track_lights";
    // A box between two points, `half` thick.
    const auto box = [](gt3r::scene::Mesh& mesh, const Vec3& a, const Vec3& b, float half_x, float half_y, u32 color) {
        const Vec3 along = gt3r::render::normalize(b - a);
        const Vec3 up = std::fabs(along.y) > 0.9f ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
        const Vec3 x = gt3r::render::normalize(gt3r::render::cross(up, along)), y = gt3r::render::cross(along, x);
        Vec3 c[8];
        for (int k = 0; k < 8; ++k) c[k] = (k & 4 ? b : a) + x * (k & 1 ? half_x : -half_x) + y * (k & 2 ? half_y : -half_y);
        constexpr int faces[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 4, 5}, {2, 3, 6, 7}, {0, 2, 4, 6}, {1, 3, 5, 7}};
        const Vec3 normals[6] = {along * -1.0f, along, y * -1.0f, y, x * -1.0f, x};
        for (int f = 0; f < 6; ++f) {
            const u32 base = u32(mesh.vertices.size());
            for (int k = 0; k < 4; ++k) {
                const Vec3& p = c[faces[f][k]];
                gt3r::scene::Vertex v;
                v.pos[0] = p.x, v.pos[1] = p.y, v.pos[2] = p.z;
                v.normal[0] = normals[f].x, v.normal[1] = normals[f].y, v.normal[2] = normals[f].z;
                v.color = color;
                mesh.vertices.push_back(v);
            }
            mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base + 1, base + 3, base + 2});
        }
    };
    constexpr u32 kPost = 0xFF2A2826u, kHead = 0xFF1C1B1Au, kLens = 0xFFB8C4C8u;
    constexpr size_t kPerMesh = 4;
    for (size_t i = 0; i < lamps.size(); i += kPerMesh) {
        gt3r::scene::Mesh mesh;
        mesh.name = "lamps";
        for (size_t k = i; k < std::min(i + kPerMesh, lamps.size()); ++k) {
            const TrackLamp& l = lamps[k];
            Vec3 inward = l.head - l.foot;
            inward.y = 0;
            inward = flat(inward) > 0.1f ? gt3r::render::normalize(inward) : Vec3{1, 0, 0};
            if (!l.ceiling) {
                const Vec3 top{l.foot.x, l.head.y + 0.1f, l.foot.z};
                box(mesh, l.foot - Vec3{0, 0.5f, 0}, top, 0.09f, 0.09f, kPost);
                box(mesh, top, l.head + Vec3{0, 0.1f, 0}, 0.05f, 0.05f, kPost);
            }
            box(mesh, l.head - inward * 0.35f + Vec3{0, 0.08f, 0}, l.head + inward * 0.35f + Vec3{0, 0.08f, 0}, 0.17f, 0.07f, kHead);
            box(mesh, l.head - inward * 0.3f, l.head + inward * 0.3f, 0.14f, 0.02f, kLens);
        }
        mesh.primitives.push_back({0, u32(mesh.indices.size()), -1, gt3r::scene::kUnlit | gt3r::scene::kDoubleSided});
        model.meshes.push_back(std::move(mesh));
    }
    model.compute_bounds();
    return model;
}

void add_track_lights(std::vector<gt3r::render::CinemaLight>& out, const std::vector<TrackLamp>& lamps, const Vec3& point, float level, size_t count) {
    if (level <= 0 || count == 0) return;
    constexpr float kFar = 260.0f;
    std::vector<std::pair<float, size_t>> near;
    for (size_t i = 0; i < lamps.size(); ++i) {
        const Vec3 d = lamps[i].head - point;
        if (const float d2 = gt3r::render::dot(d, d); d2 < kFar * kFar) near.emplace_back(std::sqrt(d2), i);
    }
    const size_t n = std::min(count, near.size());
    std::partial_sort(near.begin(), near.begin() + std::ptrdiff_t(std::min(n + 1, near.size())), near.end());
    // (a lamp is out by the distance at which the next one takes its place)
    const float end = near.size() > n ? near[n].first : kFar, start = 0.75f * end;
    for (size_t k = 0; k < n; ++k) {
        const TrackLamp& l = lamps[near[k].second];
        const float fade = std::clamp((end - near[k].first) / (end - start), 0.0f, 1.0f);
        if (fade <= 0) continue;
        gt3r::render::CinemaLight c;
        c.pos = l.head - Vec3{0, 0.15f, 0};
        c.range = l.range;
        c.dir = l.aim;
        c.cos_outer = 0.12f, c.cos_inner = 0.72f; // (a wide pool; over 0.4 the shader takes it for a headlamp)
        for (int i = 0; i < 3; ++i) c.rgb[i] = l.gain * level * fade * l.color[size_t(i)];
        out.push_back(c);
    }
}

} // namespace gt4r::race
