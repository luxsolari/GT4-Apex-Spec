#include "gt4r/race/track_lights.h"

#include "base/log.h"

#include <SDL3/SDL_stdinc.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <sstream>
#include <utility>

namespace gt4r::race {

using gt3r::u32;
using gt3r::render::Vec3;

namespace {

struct BuiltIn {
    const char* course;
    const char* layout;
};
// As a circuit that races at night is lit: the pits and the line bright, the corners that matter in pools, the rest left to the
// cars' own lamps.
constexpr const char* kBaked = "[lights]\nbaked = 1\n";
constexpr BuiltIn kLayouts[] = {
    // (the courses the game draws at night; its own mark is on some it draws by day too: Seattle, Motegi, the Sarthe)
    {"hongkong", "[lights]\nbaked = 1\nexcept = set10_16 set10_17 set10_18 set10_19 set10_20 set10_43 set10_66 set10_81 set10_82 set10_93 set13_0 set13_1 set9_0 set9_1 set9_17\n"},
    {"lasvegas", "[lights]\nbaked = 1\nexcept = set5_81\n"},
    {"paris_rally", "[lights]\nbaked = 1\nexcept = set11_31\n"},
    {"route5", "[lights]\nbaked = 1\nexcept = set3_62 set6_10 set6_12 set6_14 set6_16 set6_17 set6_26 set6_32\n"},
    {"route5_club", "[lights]\nbaked = 1\nexcept = set3_57 set6_10 set6_11 set6_20 set6_28 set6_4 set6_6 set6_8\n"},
    {"ss_brooklyn", kBaked},
    {"ss_fremont", kBaked},
    {"ss_gion", kBaked},
    {"ss_sanmarco", kBaked},
    {"ss_shibuya", "[lights]\nbaked = 1\nexcept = set0_0 set2_30 set4_100\n"},
    {"ss_times", "[lights]\nbaked = 1\nexcept = set3_38\n"},
    {"ss_tsukiji", kBaked},
    // (no lamps along the Nordschleife: the headlamps have it to themselves)
    {"nurburgring", R"(
[reflectors]
every = 10

[glow garage windows]
textures = set6_3
area = 0.01 0.02 0.66 0.98
windows = 4 2
lit = 0.6
texels = bright
power = 0.6

[glow offices]
textures = set7_7
area = 0.30 0.51 0.47 1
windows = 3 4
lit = 0.5
texels = dark
power = 0.7

[glow house]
textures = set7_5
area = 0.40 0.15 0.49 0.95
texels = dark
power = 0.6

[glow cottage]
textures = set7_9
area = 0.04 0.25 0.17 0.75
windows = 2 1
texels = dark
power = 0.6
)"},
    // (its two tunnels, 770-850 m and 1580-1860 m, have their own lamps; dark: 610-950, 1330-1490, the wood from 1870 to 2310
    // and the straight back to the last corners)
    {"trialmt", R"(
[run pits]
from = 3780
to = 150
every = 26
side = both
height = 12
power = 1.2
color = white

[run garages]
from = 3780
to = 3896
every = 8
mount = garage
color = white

[run pit lane]
from = 3560
to = 95
every = 34
mount = lane
height = 7
power = 0.8

[run first corner]
from = 170
to = 290
every = 38

[run bridge corner]
from = 480
to = 590
every = 38

[run right hairpin]
from = 950
to = 1060
every = 36

[run crest]
from = 1220
to = 1320
every = 45

[run before the tunnel]
from = 1490
to = 1575
every = 42

[run far hairpin]
from = 2310
to = 2470
every = 40

[run out of the wood]
from = 2640
to = 2700
every = 40

[run downhill right]
from = 2840
to = 2950
every = 40

[run long left]
from = 3130
to = 3250
every = 40

[run last corners]
from = 3580
to = 3780
every = 32
power = 1.1

[glow pit building]
textures = set3_12
area = 0 0.09 1 0.52
texels = dark
windows = 5 1
lit = 0.6
own = 0.7
power = 0.55
)"},
    // (its tunnels show no lamps: the two long ones get some under their roofs)
    {"deepforest", R"(
[run pits]
from = 3400
to = 150
every = 30
side = both
height = 12
power = 1.2
color = white

[run garages]
from = 3464
to = 3562
every = 8
mount = garage
color = white

[run pit lane]
from = 3330
to = 190
every = 34
mount = lane
height = 7
power = 0.8

[run first corner]
from = 320
to = 500
every = 36

[run downhill]
from = 760
to = 850
every = 45

[run hairpin]
from = 1010
to = 1100
every = 36

[run short tunnel]
from = 1110
to = 1145
every = 18
mount = roof
color = sodium

[run gallery]
from = 2215
to = 2350
every = 27
mount = roof
color = sodium

[run long tunnel]
from = 2415
to = 2525
every = 22
mount = roof
color = sodium

[run lower left]
from = 1580
to = 1720
every = 46

[run lower hairpin]
from = 1790
to = 1890
every = 40

[run long left]
from = 2540
to = 2710
every = 45

[run last corner]
from = 3080
to = 3190
every = 36

[glow strip lights]
textures = set0_17
texels = bright
color = white

[glow shop]
textures = set0_20
area = 0.45 0.44 0.70 0.86
texels = dark
color = white
power = 0.5

[glow hut]
textures = set7_4
area = 0.06 0.09 0.91 0.91
texels = bright
power = 0.5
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

constexpr float kLight = 1450.0f; // a lamp's strength 9 m over the road (by eye, against the headlamps)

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
            else if (key == "mount")
                r.mount = value == "roof" ? LampRun::Mount::Roof : value == "lane" ? LampRun::Mount::Lane : value == "garage" ? LampRun::Mount::Garage : LampRun::Mount::Post;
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

static std::optional<gt3r::IniDocument> layout_of(const std::string& course, const std::string& folder) {
    if (std::optional<gt3r::IniDocument> own = gt3r::IniDocument::load(folder + "/" + course + ".ini")) return own;
    for (const BuiltIn& b : kLayouts)
        if (course == b.course) return gt3r::IniDocument::parse(b.layout);
    return std::nullopt;
}

std::vector<GlowRun> parse_glow_runs(const gt3r::IniDocument& layout) {
    std::vector<GlowRun> runs;
    const auto words = [](const std::string& text) {
        std::vector<std::string> out;
        std::istringstream in(text);
        for (std::string w; in >> w;) out.push_back(w);
        return out;
    };
    for (const gt3r::IniDocument::Section& s : layout.sections()) {
        if (s.name.rfind("glow ", 0) != 0) continue;
        GlowRun g;
        for (const auto& [key, raw] : s.entries) {
            const std::string value = gt3r::ini_value(raw);
            const std::vector<std::string> w = words(value);
            using Texels = gt3r::scene::GlowRule::Texels;
            if (key == "textures") g.textures = w;
            else if (key == "area" && w.size() == 4)
                for (size_t k = 0; k < 4; ++k) g.rule.area[k] = gt3r::parse_range(w[k], 0, 0, 1);
            else if (key == "windows" && w.size() == 2)
                g.rule.columns = int(gt3r::parse_range(w[0], 1, 1, 64)), g.rule.rows = int(gt3r::parse_range(w[1], 1, 1, 64));
            else if (key == "lit") g.rule.lit = gt3r::parse_range(value, 1, 0, 1);
            else if (key == "power") g.rule.power = gt3r::parse_range(value, 1, 0, 1);
            else if (key == "own") g.rule.own = gt3r::parse_range(value, 0, 0, 1);
            else if (key == "texels") g.rule.texels = value == "dark" ? Texels::Dark : value == "bright" ? Texels::Bright : Texels::All;
            else if (key == "color" && value == "white") g.rule.color = {0.90f, 0.96f, 1.0f};
        }
        if (!g.textures.empty()) runs.push_back(std::move(g));
    }
    return runs;
}

std::vector<GlowRun> glow_runs(const std::string& course, const std::string& folder) {
    std::optional<gt3r::IniDocument> layout = layout_of(course, folder);
    if (!layout && course.rfind("r_", 0) == 0) layout = layout_of(course.substr(2), folder);
    return layout ? parse_glow_runs(*layout) : std::vector<GlowRun>{};
}

std::optional<std::vector<std::string>> baked_lights(const std::string& course, const std::string& folder) {
    std::optional<gt3r::IniDocument> layout = layout_of(course, folder);
    if (!layout && course.rfind("r_", 0) == 0) layout = layout_of(course.substr(2), folder);
    if (!layout) return std::nullopt;
    bool on = false;
    std::vector<std::string> except;
    for (const gt3r::IniDocument::Section& s : layout->sections())
        if (s.name == "lights")
            for (const auto& [key, raw] : s.entries) {
                const std::string value = gt3r::ini_value(raw);
                if (key == "baked") on = value == "1";
                if (key != "except") continue;
                std::istringstream in(value);
                for (std::string w; in >> w;) except.push_back(w);
            }
    return on ? std::optional(except) : std::nullopt;
}

static std::string& own_layouts() {
    static std::string folder;
    return folder;
}
void set_layout_folder(std::string folder) { own_layouts() = std::move(folder); }
const std::string& layout_folder() { return own_layouts(); }

void add_surface_maps(gt3r::scene::Model& m, const std::vector<GlowRun>& glow, float baked, const std::vector<std::string>& except) {
    const auto start = std::chrono::steady_clock::now();
    gt3r::scene::make_relief_maps(m);
    size_t relief = 0, lit = 0;
    for (gt3r::scene::Texture& t : m.textures) {
        relief += t.relief != nullptr;
        for (const GlowRun& g : glow)
            if (std::find(g.textures.begin(), g.textures.end(), t.name) != g.textures.end()) lit += gt3r::scene::add_glow(t, g.rule);
    }
    const int painted = baked > 0 ? gt3r::scene::mark_baked_lights(m, baked, except) : 0;
    LOG_INFO("%s: surface maps for %zu of %zu textures, %zu glow, %d shapes with painted light, in %.0f ms", m.name.c_str(), relief, m.textures.size(), lit, painted,
             std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
}

std::vector<LampRun> lamp_runs(const std::string& course, const std::string& folder, float length) {
    const auto of = [&](const std::string& name) { return layout_of(name, folder); };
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

std::vector<ReflectorRun> parse_reflector_runs(const gt3r::IniDocument& layout) {
    std::vector<ReflectorRun> runs;
    for (const gt3r::IniDocument::Section& s : layout.sections()) {
        if (s.name != "reflectors" && s.name.rfind("reflectors ", 0) != 0) continue;
        ReflectorRun r;
        for (const auto& [key, raw] : s.entries) {
            const std::string value = gt3r::ini_value(raw);
            if (key == "from") r.from = gt3r::parse_range(value, 0, 0, 100000);
            else if (key == "to") r.to = gt3r::parse_range(value, 0, 0, 100000);
            else if (key == "every") r.every = gt3r::parse_range(value, 10, 4, 200);
            else if (key == "lead") r.lead = gt3r::parse_range(value, 60, 0, 300);
            else if (key == "bend") r.bend = gt3r::parse_range(value, 0.4f, 0.05f, 3);
            else if (key == "tight") r.tight = gt3r::parse_range(value, 1, 0.05f, 10);
        }
        runs.push_back(r);
    }
    return runs;
}

std::vector<ReflectorRun> reflector_runs(const std::string& course, const std::string& folder, float length) {
    if (const auto own = layout_of(course, folder)) return parse_reflector_runs(*own);
    if (course.rfind("r_", 0) != 0) return {};
    const auto forward = layout_of(course.substr(2), folder);
    if (!forward) return {};
    std::vector<ReflectorRun> runs = parse_reflector_runs(*forward);
    for (ReflectorRun& r : runs)
        if (r.from != 0 || r.to != 0) {
            const float from = std::max(length - r.to, 0.0f);
            r.to = std::max(length - r.from, 0.0f), r.from = from;
        }
    return runs;
}

std::vector<TrackReflector> place_reflectors(const std::vector<ReflectorRun>& runs, const course::Runway& road, const gt3r::race::Occluder& scenery) {
    std::vector<TrackReflector> out;
    if (runs.empty() || road.checkpoints.size() < 3 || !(road.length > 0)) return out;
    const bool report = SDL_getenv("GT4R_TRACK_LIGHTS") != nullptr; // (developer: where each stands)
    const Line line(road);
    const std::vector<std::pair<u32, u32>> walls = road.wall_segments();
    // How far the tarmac reaches from `from` (kerbs and grass are other materials: docs/formats/course.md "Road").
    const auto tarmac = [&](const Vec3& from, const Vec3& dir) {
        float edge = 0;
        for (float d = 0; d < 16; d += 0.25f) {
            const Vec3 p = from + dir * d;
            float y = 0;
            int t = -1;
            if (!road.height_at(p.x, p.z, from.y + 3, y, &t) || t < 0) {
                if (d > edge + 1) break;
                continue;
            }
            if ((road.triangles[size_t(t)].bits & 0x1F) == 0) edge = d;
            else if (d > edge + 1) break;
        }
        return edge;
    };
    constexpr float kStep = 5;
    const size_t n = std::max<size_t>(size_t(road.length / kStep), 1);
    const float step = road.length / float(n);
    std::vector<float> bend(n);
    for (size_t i = 0; i < n; ++i) bend[i] = line.bend(float(i) * step);
    for (const ReflectorRun& run : runs) {
        // Each place's bend: its own, else the one within `lead` ahead.
        const auto at = [&](size_t i) -> std::pair<float, bool> { // the bend, and whether it is reached
            if (std::fabs(bend[i]) >= run.bend) return {bend[i], true};
            for (size_t k = 1; float(k) * step <= run.lead; ++k)
                if (const float b = bend[(i + k) % n]; std::fabs(b) >= run.bend) return {b, false};
            return {0.0f, false};
        };
        float since = run.every;
        for (size_t i = 0; i < n; ++i, since += step) {
            const float v = float(i) * step;
            if ((run.from != 0 || run.to != 0) && !(run.from <= run.to ? v >= run.from && v < run.to : v >= run.from || v < run.to)) continue;
            const auto [turn, reached] = at(i);
            if (turn == 0 || since < run.every - 0.5f * step) continue;
            const bool right = turn < 0; // (the outside)
            const Across a = between_walls(road, walls, line.at(v));
            const Vec3 side = right ? a.dir : a.dir * -1.0f;
            const float edge = tarmac(a.middle, side);
            if (edge < 1.5f) continue;
            const float wall = wall_distance(road, walls, a.middle, side, edge + 8.0f);
            // What stands there at a rail's height; only where the road's own wall runs is it one.
            const float rail = scenery.nearest(a.middle + Vec3{0, 0.55f, 0}, side, edge + 8.0f);
            TrackReflector r;
            r.v = v;
            const Vec3 way = line.at(v + 4).middle - line.at(v - 4).middle;
            r.facing = gt3r::render::normalize(Vec3{-way.x, 0, -way.z});
            const bool on_rail = wall < edge + 4.5f && std::fabs(rail - wall) < 1.0f;
            const float beside = on_rail ? rail - 0.07f : std::min(edge + 1.6f, wall - 0.25f);
            if (beside < 1.5f) continue;
            const Vec3 p = a.middle + side * beside;
            const float down = scenery.nearest({p.x, a.middle.y + 1.5f, p.z}, {0, -1, 0}, 6.0f);
            float ground = a.middle.y + 1.5f - down;
            if (down > 5.9f && !road.height_at(p.x, p.z, a.middle.y + 1.5f, ground)) continue; // (a drop)
            r.post = !on_rail;
            r.foot = {p.x, ground, p.z};
            r.at = {p.x, on_rail ? a.middle.y + 0.68f : ground + 0.82f, p.z};
            if (!on_rail && (down < 0.6f || scenery.segment_blocked(a.middle + Vec3{0, 1, 0}, r.at - side * 0.15f))) continue; // (inside something)
            r.open = r.at + r.facing * 0.25f - side * 0.2f;
            r.color = !reached ? std::array<float, 3>{0.95f, 0.97f, 1.0f} : std::fabs(turn) >= run.tight ? std::array<float, 3>{1.0f, 0.10f, 0.05f} : std::array<float, 3>{1.0f, 0.55f, 0.08f};
            if (report)
                LOG_INFO("Reflectors: %5.0f m %s bend %+.2f edge %.1f wall %.1f rail %.1f at %.1f %.1f %.1f road %.1f %s", v, right ? "right" : "left", turn, edge, wall, rail, r.at.x, r.at.y, r.at.z, a.middle.y, r.post ? "post" : "rail");
            out.push_back(r);
            since = 0;
        }
    }
    return out;
}

float reflector_shine(const TrackReflector& r, const Vec3& car, const Vec3& forward, const Vec3& eye) {
    constexpr float kFar = 260.0f;
    const auto ramp = [](float a, float b, float v) {
        const float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    };
    const Vec3 to = r.at - car;
    const float d = std::sqrt(gt3r::render::dot(to, to));
    if (d < 1 || d > kFar) return 0;
    const Vec3 dir = to * (1 / d);
    const float beam = ramp(0.86f, 0.985f, gt3r::render::dot(dir, forward));    // the headlamps' cone, 10 to 30 degrees
    const float face = ramp(0.15f, 0.6f, -gt3r::render::dot(dir, r.facing));
    const Vec3 back = gt3r::render::normalize(eye - r.at);
    const float seen = ramp(0.94f, 0.995f, -gt3r::render::dot(dir, back));       // back where the light came from
    return beam * face * seen * (1.0f - ramp(0.35f * kFar, kFar, d));
}

std::vector<Vec3> painted_lamps(const gt3r::scene::Model& scenery) {
    // The textures: mostly dark, with one bright warm spot of a few texels.
    struct Spot {
        std::vector<std::pair<float, float>> texels; // u, v
    };
    std::vector<Spot> spots(scenery.textures.size());
    bool any = false;
    for (size_t t = 0; t < scenery.textures.size(); ++t) {
        const gt3r::scene::Texture tex = gt3r::scene::reduced(scenery.textures[t], 256); // (a texture pack's is many times the original)
        const size_t n = size_t(tex.width) * tex.height;
        if (n < 64) continue;
        const u32* px = std::as_const(tex.rgba).data();
        const auto level = [](u32 c) { return int(std::max({c & 0xFF, c >> 8 & 0xFF, c >> 16 & 0xFF})); };
        int top = 0;
        double sum = 0;
        for (size_t i = 0; i < n; ++i) top = std::max(top, level(px[i])), sum += level(px[i]);
        if (top < 120 || sum / double(n) > 0.3 * top) continue;
        Spot s;
        double red = 0, green = 0, blue = 0;
        for (size_t i = 0; i < n; ++i)
            if (level(px[i]) > 0.7 * top) {
                s.texels.emplace_back((float(i % tex.width) + 0.5f) / float(tex.width), (float(i / tex.width) + 0.5f) / float(tex.height));
                red += px[i] & 0xFF, green += px[i] >> 8 & 0xFF, blue += px[i] >> 16 & 0xFF;
            }
        if (s.texels.size() * 16 > n || green > red || blue > 0.75 * red) continue; // (green: a leaf in the sun)
        spots[t] = std::move(s), any = true;
    }
    if (!any) return {};
    // Where they are in the world; the two triangles of a quad and a part's nearer and farther models show the same lamp.
    struct Found {
        Vec3 sum;
        float n;
    };
    std::vector<Found> found;
    for (const gt3r::scene::Mesh& m : scenery.meshes)
        for (const gt3r::scene::Primitive& p : m.primitives) {
            if (p.texture < 0 || spots[size_t(p.texture)].texels.empty()) continue;
            for (u32 i = p.first_index; i + 2 < p.first_index + p.index_count; i += 3) {
                const gt3r::scene::Vertex *a = &m.vertices[m.indices[i]], *b = &m.vertices[m.indices[i + 1]], *c = &m.vertices[m.indices[i + 2]];
                const float bu = b->uv[0] - a->uv[0], bv = b->uv[1] - a->uv[1], cu = c->uv[0] - a->uv[0], cv = c->uv[1] - a->uv[1];
                const float det = bu * cv - bv * cu;
                if (std::fabs(det) < 1e-7f) continue;
                const auto [u0, u1] = std::minmax({a->uv[0], b->uv[0], c->uv[0]});
                const auto [v0, v1] = std::minmax({a->uv[1], b->uv[1], c->uv[1]});
                if (u1 - u0 > 16 || v1 - v0 > 16) continue;
                const Vec3 pa{a->pos[0], a->pos[1], a->pos[2]}, pb{b->pos[0], b->pos[1], b->pos[2]}, pc{c->pos[0], c->pos[1], c->pos[2]};
                for (float tu = std::floor(u0); tu < u1; ++tu)
                    for (float tv = std::floor(v0); tv < v1; ++tv) {
                        Found f{{}, 0};
                        for (const auto& [su, sv] : spots[size_t(p.texture)].texels) {
                            const float x = su + tu - a->uv[0], y = sv + tv - a->uv[1];
                            const float s = (x * cv - y * cu) / det, t = (y * bu - x * bv) / det;
                            if (s >= 0 && t >= 0 && s + t <= 1) f.sum = f.sum + pa + (pb - pa) * s + (pc - pa) * t, ++f.n;
                        }
                        if (f.n == 0) continue;
                        const Vec3 at = f.sum * (1.0f / f.n);
                        const auto same = std::find_if(found.begin(), found.end(), [&](const Found& o) {
                            const Vec3 d = o.sum * (1.0f / o.n) - at;
                            return gt3r::render::dot(d, d) < 2.5f * 2.5f;
                        });
                        if (same == found.end()) found.push_back(f);
                        else same->sum = same->sum + f.sum, same->n += f.n;
                    }
                if (found.size() > 2000) return {}; // (not lamps)
            }
        }
    std::vector<Vec3> at;
    for (const Found& f : found) at.push_back(f.sum * (1.0f / f.n));
    // (a row of them: four others within 40 m)
    std::vector<Vec3> rows;
    for (const Vec3& p : at)
        if (std::count_if(at.begin(), at.end(), [&](const Vec3& q) { return gt3r::render::dot(q - p, q - p) < 40.0f * 40.0f; }) >= 5) rows.push_back(p);
    return rows;
}

std::vector<TrackLamp> place_lamps(const std::vector<LampRun>& runs, const course::Runway& road, const gt3r::race::Occluder& scenery,
                                   const std::vector<Vec3>& painted, const std::vector<Vec3>& pit_lane) {
    std::vector<TrackLamp> lamps;
    if (runs.empty()) return lamps;
    if (road.checkpoints.size() < 3 || !(road.length > 0)) return lamps;
    const Line line(road);
    const std::vector<std::pair<u32, u32>> walls = road.wall_segments();
    const auto covers = [&](const LampRun& r, float v) {
        if (r.from == 0 && r.to == 0) return true;
        return r.from <= r.to ? v >= r.from && v < r.to : v >= r.from || v < r.to;
    };
    // What is over the road at `a`, 0 for nothing: over its middle and both sides. (Trees that meet over it count too, so only a
    // layout says where a roof holds lamps.)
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
    // Two runs over the same metres: the later one's, but the pits' lamps stand beside the road's.
    const auto pits = [](const LampRun& r) { return r.mount == LampRun::Mount::Lane || r.mount == LampRun::Mount::Garage; };
    if (report) // (the lap to lay lamps along: above 0 the road bends to the right)
        for (float v = 0; v < road.length; v += 10) {
            const Across a = between_walls(road, walls, line.at(v));
            LOG_INFO("Lap: %5.0f m at %.0f %.0f %.0f bend %+.2f width %.0f roof %.1f", v, a.middle.x, a.middle.y, a.middle.z, line.bend(v), flat(a.right - a.left), roof(a));
        }
    for (size_t r = 0; r < runs.size(); ++r) {
        const LampRun& run = runs[r];
        if (run.every <= 0 || pits(run)) continue;
        const bool whole = run.from == 0 && run.to == 0;
        const float span = whole ? road.length : line.wrap(run.to - run.from);
        const int n = std::max(int(span / run.every), 1);
        const float step = whole ? span / float(n) : run.every; // (around the whole lap: no short gap at the line)
        bool last_right = false;
        for (float s = 0.5f * step; s < span; s += step) {
            const float v = line.wrap(run.from + s);
            bool later = false;
            for (size_t k = r + 1; k < runs.size(); ++k) later |= !pits(runs[k]) && covers(runs[k], v);
            if (later) continue;
            const Across a = between_walls(road, walls, line.at(v));
            if (run.mount == LampRun::Mount::Roof) {
                const float h = roof(a);
                if (h <= 0) continue;
                TrackLamp l;
                l.v = v, l.kind = TrackLamp::Kind::Roof;
                l.head = a.middle + Vec3{0, h - 0.25f, 0}, l.foot = l.head;
                LampRun low = run;
                low.power *= 0.8f;
                set_light(l, low, a.middle);
                l.aim = {0, -1, 0};
                lamps.push_back(l);
                continue;
            }
            const float bend = line.bend(v);
            if (std::fabs(bend) > 0.12f) last_right = bend < 0;
            else if (run.side == LampRun::Side::Alternate) last_right = !last_right;
            const bool right = run.side == LampRun::Side::Left ? false : run.side == LampRun::Side::Right ? true : last_right;
            if (run.side == LampRun::Side::Both) post(run, v, a, false), post(run, v, a, true);
            else if (!post(run, v, a, right)) post(run, v, a, !right);
        }
    }
    // The pits: along the lane, every two metres looked at for a garage's front on the side away from the road.
    const auto garages = [&](float v) {
        return std::any_of(runs.begin(), runs.end(), [&](const LampRun& r) { return r.mount == LampRun::Mount::Garage && r.every > 0 && covers(r, v); });
    };
    std::vector<float> since(runs.size(), 1e9f);
    std::vector<int> count(runs.size(), 0);
    float hint = -1;
    for (size_t i = 0; i + 1 < pit_lane.size(); ++i) {
        const Vec3 way = pit_lane[i + 1] - pit_lane[i];
        const float long_ = flat(way);
        if (long_ < 0.5f || long_ > 400) continue;
        for (float s = 0; s < long_; s += 2) {
            Vec3 p = pit_lane[i] + way * (s / long_);
            // Its distance along the lap and the road beside it.
            float best = 60, at = -1;
            const float reach = hint < 0 ? 0.5f * road.length : 60.0f;
            for (float d = -reach; d < reach; d += 2) {
                const float v = line.wrap(std::max(hint, 0.0f) + d);
                if (const float away = flat(line.at(v).middle - p); away < best) best = away, at = v;
            }
            hint = at;
            if (at < 0 || std::none_of(runs.begin(), runs.end(), [&](const LampRun& r) { return pits(r) && covers(r, at); })) continue;
            const Vec3 beside = between_walls(road, walls, line.at(at)).middle;
            if (!road.height_at(p.x, p.z, beside.y + 4, p.y)) continue;
            Vec3 out{-way.z / long_, 0, way.x / long_};
            if (const Vec3 d = p - beside; d.x * out.x + d.z * out.z < 0) out = out * -1.0f;
            // A garage: open at the height of a man, closed over it.
            const float low = scenery.nearest(p + Vec3{0, 1.2f, 0}, out, 30.0f);
            float front = 30, front_y = 0;
            for (float y = 2.6f; y < 6.1f; y += 0.5f)
                if (const float d = scenery.nearest(p + Vec3{0, y, 0}, out, 30.0f); d < front - 0.3f) front = d, front_y = y;
            const bool garage = front < 16 && low > front + 2.5f;
            float top = front_y; // of the front's board, over which its lamps stand
            while (garage && top < 6 && scenery.nearest(p + Vec3{0, top + 0.2f, 0}, out, 30.0f) < front + 0.5f) top += 0.2f;
            float bay = 0; // (its ceiling over the lane)
            const Vec3 in = p + out * (front + std::min(4.5f, 0.5f * (low - front)));
            if (garage) bay = scenery.nearest(in + Vec3{0, 1.2f, 0}, {0, 1, 0}, 10.0f) + 1.2f;
            if (report) LOG_INFO("Pits: %5.0f m at %.0f %.1f %.0f low %.1f front %.1f from %.1f to %.1f ceiling %.1f", at, p.x, p.y, p.z, low, front, front_y, top, bay);
            for (size_t r = 0; r < runs.size(); ++r) {
                const LampRun& run = runs[r];
                since[r] += 2;
                if (!pits(run) || run.every <= 0 || !covers(run, at) || since[r] < run.every) continue;
                if (run.mount == LampRun::Mount::Lane) {
                    if (garages(at)) continue;
                    // (on the side away from the road, else between the two)
                    bool placed = false;
                    for (const Vec3& side : {out, out * -1.0f}) {
                        const float wall = wall_distance(road, walls, p, side, 16.0f);
                        TrackLamp l;
                        l.v = at, l.foot = p + side * (std::min(wall, 7.0f) + 0.8f);
                        l.head = l.foot - side * 1.6f, l.head.y = p.y + run.height;
                        const float down = scenery.nearest({l.foot.x, l.head.y, l.foot.z}, {0, -1, 0}, run.height + 12.0f);
                        if (down < 2.5f || scenery.segment_blocked(l.head - Vec3{0, 0.3f, 0}, p + Vec3{0, 0.4f, 0})) continue;
                        l.foot.y = down < run.height + 11.9f ? l.head.y - down : p.y;
                        set_light(l, run, p);
                        lamps.push_back(l);
                        placed = true;
                        break;
                    }
                    if (!placed) continue;
                } else {
                    if (!garage || bay < 2.2f || bay > 7.5f) continue;
                    // Each bay's and each front's lamp glows; by turns one of the two lights the ground.
                    const bool even = count[r]++ % 2 == 0;
                    TrackLamp l;
                    l.v = at, l.kind = TrackLamp::Kind::Bay, l.lights = !even;
                    l.head = l.foot = in + Vec3{0, bay - 0.25f, 0};
                    LampRun soft = run;
                    soft.power *= 1.3f; // (it hangs low)
                    set_light(l, soft, in);
                    l.aim = {0, -1, 0}, l.range = 14;
                    lamps.push_back(l);
                    l.kind = TrackLamp::Kind::Front, l.lights = even;
                    l.head = p + out * (front - 0.9f) + Vec3{0, top + 0.3f, 0};
                    l.foot = p + out * (front + 0.1f) + Vec3{0, top - 0.2f, 0}; // (its bracket's end)
                    LampRun strong = run;
                    strong.power *= 1.5f;
                    set_light(l, strong, p - out * 1.5f);
                    lamps.push_back(l);
                }
                since[r] = 0;
            }
        }
    }
    // The course's own: those on a tunnel's walls, by the distance along the lap.
    std::vector<TrackLamp> own;
    std::vector<bool> own_right;
    for (const Vec3& p : painted) {
        float best = 30.0f, at = -1;
        for (float v = 0; v < road.length; v += 2) {
            const Vec3 d = p - line.at(v).middle;
            if (const float away = flat(d); away < best && d.y > -6 && d.y < 14) best = away, at = v;
        }
        if (at < 0) continue;
        const Across a = between_walls(road, walls, line.at(at));
        const float high = p.y - a.middle.y;
        const Vec3 d = p - a.middle;
        const bool right = d.x * a.dir.x + d.z * a.dir.z > 0;
        // (a roof over the lamp itself: at a tunnel's mouth the road's middle may have none yet)
        const bool under = scenery.nearest(p + a.dir * (right ? -0.6f : 0.6f), {0, 1, 0}, 14.0f) < 13.9f;
        if (high < 1.5f || high > 8.5f || flat(d) > 0.5f * flat(a.right - a.left) + 4 || !under) {
            if (report) LOG_INFO("Lamps: %5.0f m painted: not on a tunnel's wall (%.1f up, %.1f out of %.1f%s)", at, high, flat(d), 0.5f * flat(a.right - a.left), under ? "" : ", open above");
            continue;
        }
        TrackLamp l;
        l.v = at, l.kind = TrackLamp::Kind::Fixture;
        l.head = p + a.dir * (right ? -0.35f : 0.35f), l.foot = p;
        LampRun low;
        low.power = 0.8f, low.color = {1.0f, 0.62f, 0.28f};
        set_light(l, low, a.middle);
        own.push_back(l);
    }
    std::sort(own.begin(), own.end(), [](const TrackLamp& a, const TrackLamp& b) { return a.v < b.v; });
    // A light every 16 m or so to a side, the sides in turn: as even as all of them, for a quarter of the frame's lights.
    float lit = -1000;
    bool lit_right = false;
    for (TrackLamp& l : own) {
        const Vec3 inward = l.head - l.foot, dir = line.at(l.v).dir;
        const bool right = inward.x * dir.x + inward.z * dir.z < 0;
        l.lights = l.v - lit >= (right == lit_right ? 15.0f : 7.0f);
        if (l.lights) lit = l.v, lit_right = right;
    }
    lamps.insert(lamps.end(), own.begin(), own.end());
    if (report)
        for (const TrackLamp& l : lamps)
            LOG_INFO("Lamps: %5.0f m %s head %.0f %.0f %.0f gain %.0f range %.0f", l.v, l.kind == TrackLamp::Kind::Roof ? "roof" : l.kind == TrackLamp::Kind::Post ? "post" : l.kind == TrackLamp::Kind::Bay ? "bay"
                     : l.kind == TrackLamp::Kind::Front ? "front" : l.lights ? "wall" : "glow",
                     l.head.x, l.head.y, l.head.z, l.gain, l.range);
    std::sort(lamps.begin(), lamps.end(), [](const TrackLamp& a, const TrackLamp& b) { return a.v < b.v; });
    return lamps;
}

// A box between two points, `half` thick.
static void box(gt3r::scene::Mesh& mesh, const Vec3& a, const Vec3& b, float half_x, float half_y, u32 color) {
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
}

gt3r::scene::Model lamp_posts(const std::vector<TrackLamp>& lamps) {
    gt3r::scene::Model model;
    model.name = "track_lights";
    constexpr u32 kPost = 0xFF2A2826u, kHead = 0xFF1C1B1Au, kLens = 0xFFB8C4C8u;
    constexpr size_t kPerMesh = 4;
    for (size_t i = 0; i < lamps.size(); i += kPerMesh) {
        gt3r::scene::Mesh mesh;
        mesh.name = "lamps";
        for (size_t k = i; k < std::min(i + kPerMesh, lamps.size()); ++k) {
            const TrackLamp& l = lamps[k];
            if (l.kind == TrackLamp::Kind::Fixture) continue; // (there already)
            Vec3 inward = l.head - l.foot;
            inward.y = 0;
            inward = flat(inward) > 0.1f ? gt3r::render::normalize(inward) : Vec3{1, 0, 0};
            if (l.kind == TrackLamp::Kind::Post) {
                const Vec3 top{l.foot.x, l.head.y + 0.1f, l.foot.z};
                box(mesh, l.foot - Vec3{0, 0.5f, 0}, top, 0.09f, 0.09f, kPost);
                box(mesh, top, l.head + Vec3{0, 0.1f, 0}, 0.05f, 0.05f, kPost);
            }
            if (l.kind == TrackLamp::Kind::Front) box(mesh, l.foot, l.head + Vec3{0, 0.1f, 0}, 0.05f, 0.05f, kPost);
            box(mesh, l.head - inward * 0.35f + Vec3{0, 0.08f, 0}, l.head + inward * 0.35f + Vec3{0, 0.08f, 0}, 0.17f, 0.07f, kHead);
            box(mesh, l.head - inward * 0.3f, l.head + inward * 0.3f, 0.14f, 0.02f, kLens);
        }
        if (mesh.indices.empty()) continue;
        mesh.primitives.push_back({0, u32(mesh.indices.size()), -1, gt3r::scene::kUnlit | gt3r::scene::kDoubleSided});
        model.meshes.push_back(std::move(mesh));
    }
    model.compute_bounds();
    return model;
}

gt3r::scene::Model lamp_faces(const std::vector<TrackLamp>& lamps) {
    gt3r::scene::Model model;
    model.name = "track_lamp_faces";
    constexpr size_t kPerMesh = 4;
    for (size_t i = 0; i < lamps.size(); i += kPerMesh) {
        gt3r::scene::Mesh mesh;
        mesh.name = "lamps";
        for (size_t k = i; k < std::min(i + kPerMesh, lamps.size()); ++k) {
            const TrackLamp& l = lamps[k];
            const auto c = [&](int j) { return u32(std::lround(255 * std::clamp(l.color[size_t(j)], 0.0f, 1.0f))); };
            const float half = l.kind == TrackLamp::Kind::Post ? 0.55f : 0.3f;
            box(mesh, l.head - Vec3{half, 0, 0}, l.head + Vec3{half, 0, 0}, half, 0.12f, c(0) | c(1) << 8 | c(2) << 16 | 0xFF000000u);
        }
        mesh.primitives.push_back({0, u32(mesh.indices.size()), -1, gt3r::scene::kUnlit | gt3r::scene::kDoubleSided});
        model.meshes.push_back(std::move(mesh));
    }
    model.compute_bounds();
    return model;
}

gt3r::scene::Model reflector_posts(const std::vector<TrackReflector>& reflectors) {
    gt3r::scene::Model model;
    model.name = "track_reflectors";
    constexpr u32 kPost = 0xFFB4B8B8u, kBand = 0xFF1E1E1Eu;
    constexpr size_t kPerMesh = 16;
    for (size_t i = 0; i < reflectors.size(); i += kPerMesh) {
        gt3r::scene::Mesh mesh;
        mesh.name = "reflectors";
        for (size_t k = i; k < std::min(i + kPerMesh, reflectors.size()); ++k) {
            const TrackReflector& r = reflectors[k];
            if (r.post) {
                box(mesh, r.foot - Vec3{0, 0.3f, 0}, r.foot + Vec3{0, 0.70f, 0}, 0.05f, 0.05f, kPost);
                box(mesh, r.foot + Vec3{0, 0.70f, 0}, r.foot + Vec3{0, 0.95f, 0}, 0.052f, 0.052f, kBand);
            }
            const auto shade = [&](int c) { return u32(std::lround(60 + 120 * r.color[size_t(c)])); };
            const Vec3 front = r.at + r.facing * (r.post ? 0.062f : 0.02f);
            box(mesh, front - Vec3{0, r.post ? 0.09f : 0.045f, 0}, front + Vec3{0, r.post ? 0.09f : 0.045f, 0}, r.post ? 0.012f : 0.035f, r.post ? 0.025f : 0.035f,
                shade(0) | shade(1) << 8 | shade(2) << 16 | 0xFF000000u);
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
        if (!lamps[i].lights) continue;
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
        // All around: a garage's walls and the crew in it, a tunnel's masonry and roof.
        if (l.kind == TrackLamp::Kind::Bay || l.kind == TrackLamp::Kind::Fixture) c.cos_outer = -2.0f;
        if (l.kind == TrackLamp::Kind::Fixture) c.pos = l.head + (l.head - l.foot) * 2.0f; // (a metre off its wall, or it burns a spot there)
        for (int i = 0; i < 3; ++i) c.rgb[i] = l.gain * level * fade * l.color[size_t(i)];
        out.push_back(c);
    }
}

} // namespace gt4r::race
