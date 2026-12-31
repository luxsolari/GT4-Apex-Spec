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
        CHECK(!l.ceiling);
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
            CHECK(lamps.size() > size_t(road.length / 70)); // (without the scenery: no roofs, nothing in the way)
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
