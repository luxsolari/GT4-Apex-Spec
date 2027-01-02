// The lamps along a course at night (race/track_lights.h) and the hour's sky on a dome without a skyline (race/time_sky.h):
// a made-up oval, then Trial Mountain's and Deep Forest's roads from the disc.

#include "test_framework.h"

#include "gt4r/disc/disc.h"
#include "gt4r/formats/course/course_file.h"
#include "gt4r/race/time_sky.h"
#include "gt4r/race/track_lights.h"

#include <SDL3/SDL_surface.h>

#include <cmath>
#include <filesystem>
#include <numbers>

using namespace gt4r;
using gt3r::render::Vec3;

namespace {

constexpr float kRadius = 200, kPi = std::numbers::pi_v<float>;

void chain(course::Runway& r, float radius, int n) {
    const gt3r::u32 first = gt3r::u32(r.wall_vertices.size());
    for (int i = 0; i < n; ++i) {
        const float a = 2 * kPi * float(i) / float(n);
        r.wall_vertices.push_back({{radius * std::cos(a), 0, radius * std::sin(a)}, 0});
    }
    r.wall_vertices[first].tag = gt3r::u32(n - 1), r.wall_vertices.back().tag = gt3r::u32(-(n - 1)) & 0xFFFF;
}

// A level circle, 8 m of road to each side between two walls; its lines reach 26 m and start mid-lap, as the discs' do.
course::Runway circle() {
    course::Runway r;
    r.length = 2 * kPi * kRadius;
    constexpr int n = 90;
    for (int k = 0; k < n; ++k) {
        const int i = (k + n / 2) % n;
        const float a = 2 * kPi * float(i) / float(n);
        const auto at = [&](float radius) { return course::Vec3{radius * std::cos(a), 0, radius * std::sin(a)}; };
        r.checkpoints.push_back({at(kRadius - 26), at(kRadius), at(kRadius + 26), kRadius * a});
    }
    chain(r, kRadius - 8, 180), chain(r, kRadius + 8, 180);
    return r;
}

float from_middle(const Vec3& p) { return std::hypot(p.x, p.z) - kRadius; }

} // namespace

TEST(track_lights_layout_text) {
    const auto runs = race::parse_lamp_runs(gt3r::IniDocument::parse("[run]\nevery = 40\n\n[run pits]\nfrom = 100 ; the pits\nto = 300\nside = both\npower = 2\ncolor = white\nevery = 3\n"));
    CHECK(runs.size() == 2);
    CHECK(runs[0].from == 0 && runs[0].to == 0 && runs[0].every == 40 && runs[0].side == race::LampRun::Side::Outside);
    CHECK(runs[1].from == 100 && runs[1].to == 300 && runs[1].side == race::LampRun::Side::Both && runs[1].power == 2);
    CHECK(runs[1].every == 8); // (never closer)
    CHECK(runs[0].mount == race::LampRun::Mount::Post);
    CHECK(race::parse_lamp_runs(gt3r::IniDocument::parse("[run a]\nmount = garage\n"))[0].mount == race::LampRun::Mount::Garage);
    CHECK(race::parse_lamp_runs(gt3r::IniDocument::parse("[run a]\nmount = lane\n"))[0].mount == race::LampRun::Mount::Lane);
    CHECK(race::parse_lamp_runs(gt3r::IniDocument::parse("[run hall]\nmount = roof\n"))[0].mount == race::LampRun::Mount::Roof);
    CHECK(!race::lamp_runs("trialmt", "no such folder", 3922).empty());
    CHECK(!race::lamp_runs("r_deepforest", "no such folder", 3600).empty());
    CHECK(race::lamp_runs("tsukuba", "no such folder", 2000).empty());
}

TEST(track_lights_stand_behind_the_walls) {
    const course::Runway road = circle();
    const gt3r::race::Occluder open;
    race::LampRun run;
    run.every = 50;
    const auto lamps = race::place_lamps({run}, road, open);
    CHECK(lamps.size() >= 24 && lamps.size() <= 26); // (1257 m)
    float last = -1000, gap = 0;
    for (const race::TrackLamp& l : lamps) {
        CHECK(l.kind == race::TrackLamp::Kind::Post && l.lights);
        CHECK(from_middle(l.foot) > 8.3f && from_middle(l.foot) < 9.5f); // (outside the bend, behind its wall)
        CHECK(from_middle(l.head) < from_middle(l.foot));
        CHECK(l.aim.y < 0 && l.gain > 0 && l.range > 10);
        if (last > -1000) gap = std::max(gap, l.v - last);
        last = l.v;
    }
    CHECK(gap < 55);
    run.side = race::LampRun::Side::Both;
    CHECK(race::place_lamps({run}, road, open).size() == 2 * lamps.size());
    // A later run takes the place of the first along its metres: none there.
    race::LampRun none;
    none.from = 200, none.to = 600, none.every = 0;
    run.side = race::LampRun::Side::Outside;
    const auto fewer = race::place_lamps({run, none}, road, open);
    CHECK(fewer.size() < lamps.size() && fewer.size() > 10);
    for (const race::TrackLamp& l : fewer) CHECK(l.v < 200 || l.v >= 600);
}

// A pit lane 20 m outside the road with garages along a part: bays 6 m deep under a 3 m ceiling, a board over them up to 4 m.
TEST(track_lights_at_the_pits) {
    course::Runway road = circle();
    const auto at = [](float radius, float v, float y) { return Vec3{radius * std::cos(v / kRadius), y, radius * std::sin(v / kRadius)}; };
    for (int k = 0; k < 90; ++k) { // (ground to 40 m outside)
        const float v0 = road.length * float(k) / 90, v1 = road.length * float(k + 1) / 90;
        const gt3r::u16 base = gt3r::u16(road.vertices.size());
        for (const Vec3& p : {at(kRadius - 8, v0, 0), at(kRadius - 8, v1, 0), at(kRadius + 40, v0, 0), at(kRadius + 40, v1, 0)}) {
            course::Runway::Vertex v;
            v.pos = {p.x, p.y, p.z};
            road.vertices.push_back(v);
        }
        course::Runway::Triangle a, b;
        a.v = {base, gt3r::u16(base + 1), gt3r::u16(base + 2)}, b.v = {gt3r::u16(base + 1), gt3r::u16(base + 3), gt3r::u16(base + 2)};
        road.triangles.push_back(a), road.triangles.push_back(b);
    }
    gt3r::scene::Model house;
    gt3r::scene::Mesh mesh;
    const auto quad = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
        const gt3r::u32 base = gt3r::u32(mesh.vertices.size());
        for (const Vec3& p : {a, b, c, d}) {
            gt3r::scene::Vertex v;
            v.pos[0] = p.x, v.pos[1] = p.y, v.pos[2] = p.z;
            mesh.vertices.push_back(v);
        }
        mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base + 1, base + 3, base + 2});
    };
    for (float v = 300; v < 400; v += 5) {
        const float front = kRadius + 24, back = kRadius + 30;
        quad(at(front, v, 2.4f), at(front, v + 5, 2.4f), at(front, v, 4), at(front, v + 5, 4));
        quad(at(back, v, 0), at(back, v + 5, 0), at(back, v, 4), at(back, v + 5, 4));
        quad(at(front, v, 3), at(front, v + 5, 3), at(back, v, 3), at(back, v + 5, 3));
    }
    mesh.primitives.push_back({0, gt3r::u32(mesh.indices.size()), -1, 0});
    house.meshes.push_back(mesh);
    gt3r::race::Occluder scenery;
    scenery.add(house), scenery.build();
    std::vector<Vec3> lane;
    for (float v = 200; v <= 500; v += 20) lane.push_back(at(kRadius + 20, v, 99)); // (its heights are not read)
    race::LampRun garages, posts;
    garages.mount = race::LampRun::Mount::Garage, garages.from = 290, garages.to = 410, garages.every = 8;
    posts.mount = race::LampRun::Mount::Lane, posts.from = 200, posts.to = 500, posts.every = 30, posts.height = 7;
    size_t fronts = 0, bays = 0, beside = 0, lights = 0;
    for (const race::TrackLamp& l : race::place_lamps({garages, posts}, road, scenery, {}, lane)) {
        const float r = from_middle(l.head);
        if (l.kind == race::TrackLamp::Kind::Front) {
            CHECK(l.v > 295 && l.v < 405 && r > 22 && r < 24 && l.head.y > 4 && l.head.y < 5);
            ++fronts, lights += l.lights;
        } else if (l.kind == race::TrackLamp::Kind::Bay) {
            CHECK(r > 24.5f && r < 29.5f && l.head.y > 2.4f && l.head.y < 3);
            ++bays, lights += l.lights;
        } else {
            CHECK(l.kind == race::TrackLamp::Kind::Post && (l.v < 292 || l.v > 408) && l.head.y > 6.5f);
            ++beside;
        }
    }
    CHECK(fronts >= 10 && fronts <= 14 && bays == fronts && lights == bays); // (of each pair one lights the ground)
    CHECK(beside >= 4);
    CHECK(race::place_lamps({garages, posts}, road, scenery).empty()); // (no pit lane known)
}

// Under a roof 5 m over a part of the circle: a layout's own lamps only where it says so, and those the walls show.
TEST(track_lights_in_a_tunnel) {
    const course::Runway road = circle();
    gt3r::scene::Model roof;
    gt3r::scene::Texture dark; // 16 x 64, a warm spot of 2 x 3 texels at its middle
    dark.width = 16, dark.height = 64, dark.rgba.assign(16 * 64, 0xFF101010u);
    for (int y = 30; y < 33; ++y)
        for (int x = 7; x < 9; ++x) dark.rgba[size_t(y * 16 + x)] = 0xFF3078A0u;
    roof.textures.push_back(dark);
    gt3r::scene::Mesh mesh;
    const auto quad = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, int texture) {
        const gt3r::u32 base = gt3r::u32(mesh.vertices.size()), first = gt3r::u32(mesh.indices.size());
        int k = 0;
        for (const Vec3& p : {a, b, c, d}) {
            gt3r::scene::Vertex v;
            v.pos[0] = p.x, v.pos[1] = p.y, v.pos[2] = p.z, v.uv[0] = float(k & 1), v.uv[1] = float(k >> 1), ++k;
            mesh.vertices.push_back(v);
        }
        mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base + 1, base + 3, base + 2});
        mesh.primitives.push_back({first, 6, texture, 0});
    };
    const auto at = [](float radius, float v, float y) { return Vec3{radius * std::cos(v / kRadius), y, radius * std::sin(v / kRadius)}; };
    for (float v = 200; v < 300; v += 10) {
        quad(at(kRadius - 9, v, 5), at(kRadius - 9, v + 10, 5), at(kRadius + 9, v, 5), at(kRadius + 9, v + 10, 5), -1);
        for (const float side : {kRadius - 8.1f, kRadius + 8.1f}) quad(at(side, v, 5), at(side, v + 10, 5), at(side, v, 1), at(side, v + 10, 1), 0);
    }
    roof.meshes.push_back(mesh);
    gt3r::race::Occluder scenery;
    scenery.add(roof), scenery.build();
    const auto painted = race::painted_lamps(roof);
    CHECK(painted.size() == 20);
    for (const Vec3& p : painted) CHECK(std::fabs(p.y - 3.03f) < 0.1f && std::fabs(std::fabs(from_middle(p)) - 8.05f) < 0.15f);
    // A texture pack's picture of it, 8 times the size: the same lamps.
    gt3r::scene::Model packed = roof;
    gt3r::scene::Texture& big = packed.textures[0];
    big.width = 128, big.height = 512;
    std::vector<gt3r::u32> texels(size_t(128) * 512);
    for (size_t i = 0; i < texels.size(); ++i) texels[i] = dark.rgba.vec()[i / 128 / 8 * 16 + i % 128 / 8];
    big.rgba = gt3r::scene::Texels(std::move(texels));
    CHECK(race::painted_lamps(packed).size() == 20);
    race::LampRun run;
    run.from = 100, run.to = 400, run.every = 20;
    size_t fixtures = 0, lights = 0, posts = 0;
    for (const race::TrackLamp& l : race::place_lamps({run}, road, scenery, painted)) {
        CHECK(l.kind != race::TrackLamp::Kind::Roof);
        if (l.kind == race::TrackLamp::Kind::Post) ++posts;
        else ++fixtures, lights += l.lights;
    }
    CHECK(fixtures == 20 && lights >= 8 && lights <= 12); // (each glows, every other one lights the road)
    CHECK(posts >= 8);
    CHECK(race::place_lamps({}, road, scenery, painted).empty()); // (a course without a layout stays as it is)
    run.mount = race::LampRun::Mount::Roof;
    size_t under = 0;
    for (const race::TrackLamp& l : race::place_lamps({run}, road, scenery)) {
        CHECK(l.kind == race::TrackLamp::Kind::Roof && l.v > 199 && l.v < 301);
        ++under;
    }
    CHECK(under == 5);
}

TEST(track_lights_nearest_fade_without_steps) {
    const course::Runway road = circle();
    race::LampRun run;
    run.every = 30;
    const auto lamps = race::place_lamps({run}, road, gt3r::race::Occluder{});
    std::vector<gt3r::render::CinemaLight> lights;
    race::add_track_lights(lights, lamps, {kRadius, 2, 0}, 0, 16);
    CHECK(lights.empty()); // (by day)
    // Along the road in steps of half a metre no lamp's light jumps, though they take each other's place.
    std::vector<float> before(lamps.size(), -1);
    float jump = 0;
    for (float s = 0; s < 200; s += 0.5f) {
        const float a = s / kRadius;
        lights.clear();
        race::add_track_lights(lights, lamps, {kRadius * std::cos(a), 2, kRadius * std::sin(a)}, 1, 8);
        CHECK(lights.size() <= 8 && lights.size() >= 5);
        for (size_t i = 0; i < lamps.size(); ++i) {
            float now = 0;
            for (const auto& l : lights)
                if (std::fabs(l.pos.x - lamps[i].head.x) < 0.01f && std::fabs(l.pos.z - lamps[i].head.z) < 0.01f) now = l.rgb[0] / lamps[i].gain;
            if (before[i] >= 0) jump = std::max(jump, std::fabs(now - before[i]));
            before[i] = now;
        }
    }
    CHECK(jump < 0.06f);
    const auto posts = race::lamp_posts(lamps);
    CHECK(!posts.meshes.empty() && posts.bounds_max[1] > 8);
}

TEST(track_lights_glow_text) {
    const auto runs = race::parse_glow_runs(gt3r::IniDocument::parse(
        "[run]\nevery = 40\n\n[glow offices]\ntextures = set7_7 set7_8\narea = 0.1 0.2 0.8 0.9\nwindows = 6 3\nlit = 0.5\ntexels = dark\npower = 0.4\n\n[glow empty]\npower = 1\n"));
    CHECK(runs.size() == 1); // (one that names no texture is none)
    CHECK(runs[0].textures.size() == 2 && runs[0].textures[1] == "set7_8");
    const gt3r::scene::GlowRule& r = runs[0].rule;
    CHECK(r.area[0] == 0.1f && r.area[3] == 0.9f && r.columns == 6 && r.rows == 3 && r.lit == 0.5f && r.power == 0.4f);
    CHECK(r.texels == gt3r::scene::GlowRule::Texels::Dark);
}

// The circle bends all the way round (0.3 rad within 60 m): reflectors on its outer wall, facing the cars that come.
TEST(track_lights_reflectors) {
    course::Runway road = circle();
    // Its tarmac, 5 m to each side.
    for (int i = 0; i <= 180; ++i)
        for (const float r : {kRadius - 5, kRadius + 5}) {
            course::Runway::Vertex v;
            v.pos = {r * std::cos(kPi * float(i) / 90), 0, r * std::sin(kPi * float(i) / 90)};
            road.vertices.push_back(v);
        }
    for (int i = 0; i < 180; ++i)
        for (const auto& t : {std::array<int, 3>{0, 1, 2}, std::array<int, 3>{1, 3, 2}}) {
            course::Runway::Triangle tri;
            for (size_t k = 0; k < 3; ++k) tri.v[k] = gt3r::u16(2 * i + t[k]);
            road.triangles.push_back(tri);
        }
    road.index_triangles();
    gt3r::scene::Model rail; // on the outer wall, a metre high
    gt3r::scene::Mesh mesh;
    for (int i = 0; i < 180; ++i) {
        const gt3r::u32 base = gt3r::u32(mesh.vertices.size());
        for (int k = 0; k < 4; ++k) {
            const float a = 2 * kPi * float(i + (k & 1)) / 180;
            gt3r::scene::Vertex v;
            v.pos[0] = (kRadius + 8) * std::cos(a), v.pos[1] = k & 2 ? 1.0f : 0.0f, v.pos[2] = (kRadius + 8) * std::sin(a);
            mesh.vertices.push_back(v);
        }
        mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base + 1, base + 3, base + 2});
    }
    mesh.primitives.push_back({0, gt3r::u32(mesh.indices.size()), -1, 0});
    rail.meshes.push_back(mesh);
    gt3r::scene::Model ground;
    gt3r::scene::Mesh level;
    for (int k = 0; k < 4; ++k) {
        gt3r::scene::Vertex v;
        v.pos[0] = k & 1 ? 400.0f : -400.0f, v.pos[2] = k & 2 ? 400.0f : -400.0f;
        level.vertices.push_back(v);
    }
    level.indices = {0, 1, 2, 1, 3, 2}, level.primitives.push_back({0, 6, -1, 0});
    ground.meshes.push_back(level);
    gt3r::race::Occluder with, without, nothing;
    with.add(rail), with.add(ground), with.build(), without.add(ground), without.build(), nothing.build();
    CHECK(race::place_reflectors({}, road, with).empty());
    race::ReflectorRun run;
    CHECK(race::place_reflectors({run}, road, with).empty()); // (too gentle for the usual bend)
    run.bend = 0.2f;
    const auto on_rail = race::place_reflectors({run}, road, with), on_posts = race::place_reflectors({run}, road, without);
    CHECK(race::place_reflectors({run}, road, nothing).empty()); // (no ground beyond the tarmac: a drop)
    CHECK(on_rail.size() > 110 && on_rail.size() < 130 && on_posts.size() > 110);
    for (const race::TrackReflector& r : on_rail) {
        CHECK(!r.post && std::fabs(from_middle(r.at) - 7.93f) < 0.1f && r.at.y > 0.5f && r.at.y < 0.9f);
        CHECK(!with.segment_blocked({kRadius * std::cos(r.v / kRadius), 1, kRadius * std::sin(r.v / kRadius)}, r.open));
    }
    for (const race::TrackReflector& r : on_posts) CHECK(r.post && from_middle(r.at) > 5.5f && from_middle(r.at) < 7.9f);
    if (on_rail.size() < 11) return;
    // Bright from the car whose lamps are on it, dark from the side, for a car that looks or comes the other way, and far off.
    const race::TrackReflector& r = on_rail[10];
    const Vec3 back = r.facing, car = r.at + back * 60.0f, ahead = back * -1.0f;
    CHECK(race::reflector_shine(r, car, ahead, car + back * 5.0f + Vec3{0, 1, 0}) > 0.5f);
    CHECK(race::reflector_shine(r, car, back, car) == 0);
    CHECK(race::reflector_shine(r, r.at + ahead * 60.0f, back, r.at + ahead * 60.0f) == 0);
    CHECK(race::reflector_shine(r, car, ahead, r.at + Vec3{-back.z, 0, back.x} * 40.0f) == 0);
    CHECK(race::reflector_shine(r, r.at + back * 300.0f, ahead, r.at + back * 300.0f) == 0);
    CHECK(!race::reflector_posts(on_posts).meshes.empty());
}

TEST(track_lights_disc_courses) {
    bool any = false;
    for (const auto& disc : test::discs()) {
        for (const char* name : {"trialmt", "deepforest"}) {
            const gt3r::Volume::Entry* e = disc->volume().find(std::string("crs/") + name);
            if (!e) continue;
            const Bytes data = disc->volume().read(*e);
            const ByteSpan section = course::CourseFile::parse(data).section(data, course::kSlotRunway);
            if (!course::Runway::is_runway(section)) continue;
            any = true;
            const course::Runway road = course::Runway::parse(section);
            const auto lamps = race::place_lamps(race::lamp_runs(name, "no such folder", road.length), road, gt3r::race::Occluder{});
            // Uneven, as a circuit is lit: the line and the pits in pairs, long stretches with none. (Without the scenery: no
            // roofs, nothing in the way.)
            size_t at_line = 0;
            float gap = 0;
            for (size_t i = 0; i < lamps.size(); ++i) {
                at_line += lamps[i].v < 150 || lamps[i].v > road.length - 150;
                if (i) gap = std::max(gap, lamps[i].v - lamps[i - 1].v);
            }
            CHECK(lamps.size() >= 30 && lamps.size() < size_t(road.length / 50));
            CHECK(at_line >= 16 && gap > 250);
            for (const race::TrackLamp& l : lamps) {
                CHECK(std::isfinite(l.foot.y) && std::isfinite(l.head.y));
                CHECK(l.v >= 0 && l.v <= road.length);
            }
        }
    }
    if (!any) SKIP("needs a Gran Turismo 4 disc");
}

// A dome in parts without a skyline (Trial Mountain's): each part's texture sized by the sky it shows, what lies under the
// horizon left alone.
TEST(time_sky_paints_a_dome_in_parts) {
    const std::filesystem::path dir = std::filesystem::temp_directory_path() / "gt4r_time_sky_test";
    std::filesystem::create_directories(dir);
    SDL_Surface* s = SDL_CreateSurface(64, 32, SDL_PIXELFORMAT_RGB24);
    CHECK(s != nullptr);
    SDL_FillSurfaceRect(s, nullptr, SDL_MapSurfaceRGB(s, 40, 80, 160));
    CHECK(SDL_SaveBMP(s, (dir / (std::string(race::kTimeSkies[0].name) + ".bmp")).string().c_str()));
    SDL_DestroySurface(s);
    gt3r::scene::Model dome;
    dome.textures.resize(2);
    for (auto& t : dome.textures) t.width = t.height = 1, t.rgba.assign(4, 255);
    gt3r::scene::Mesh mesh;
    const auto patch = [&](int texture, float low, float high) { // an eighth of the way round
        const gt3r::u32 base = gt3r::u32(mesh.vertices.size()), first = gt3r::u32(mesh.indices.size());
        for (int k = 0; k < 4; ++k) {
            const float az = (k & 1) ? kPi / 4 : 0.0f, el = (k & 2) ? high : low;
            gt3r::scene::Vertex v;
            v.pos[0] = 100 * std::cos(el) * std::cos(az), v.pos[1] = 100 * std::sin(el), v.pos[2] = 100 * std::cos(el) * std::sin(az);
            v.uv[0] = float(k & 1), v.uv[1] = (k & 2) ? 0.0f : 1.0f;
            mesh.vertices.push_back(v);
        }
        mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base + 1, base + 3, base + 2});
        mesh.primitives.push_back({first, 6, texture, gt3r::scene::kUnlit});
    };
    patch(0, 0.0f, 0.4f), patch(1, -0.6f, -0.2f);
    dome.meshes.push_back(mesh);
    CHECK(race::paint_sky(dome, dir.string(), race::kTimeSkies[0]));
    CHECK(dome.textures[0].width >= 256 && dome.textures[0].width < 2048);
    CHECK(dome.textures[1].width == 1);
    CHECK(!race::paint_sky(dome, (dir / "none").string(), race::kTimeSkies[0]));
    std::filesystem::remove_all(dir);
}

TEST(track_lights_baked_text) {
    const auto shibuya = race::baked_lights("ss_shibuya", "");
    CHECK(shibuya && shibuya->size() == 3 && shibuya->front() == "set0_0");
    CHECK(race::baked_lights("ss_gion", "") && race::baked_lights("ss_gion", "")->empty());
    CHECK(race::baked_lights("r_hongkong", "") == race::baked_lights("hongkong", "")); // (reversed: its forward course's)
    CHECK(!race::baked_lights("trialmt", "") && !race::baked_lights("tsukuba", ""));   // (day courses)
}
