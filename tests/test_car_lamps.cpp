// A car's lamps (race/car_lamps.h) and a mod car's [lamps] section (the engine's race/car_lamp_list.h): the section
// read from a car file, and every disc car's lamps written as one and read back to the same lamps.

#include "test_framework.h"

#include "gt4r/formats/db/mod_cars.h"
#include "gt4r/formats/model/car_model.h"
#include "gt4r/formats/model/mdls.h"
#include "gt4r/race/car_lamps.h"

#include <cmath>
#include <string>

using namespace gt4r;

namespace {

// format_lamps's text read back as a car file's [lamps] section is.
gt3r::race::ModLamps read_back(const std::string& text) {
    gt3r::race::ModLamps m;
    size_t at = text.find('\n') + 1; // (past "[lamps]")
    while (at < text.size()) {
        const size_t end = text.find('\n', at), eq = text.find('=', at);
        std::string e;
        if (gt3r::race::parse_lamps_key(m, text.substr(at, eq - 1 - at), text.substr(eq + 1, end - eq - 1), &e) != 1) {
            std::printf("  %s\n", e.c_str());
            CHECK(false);
        }
        at = end + 1;
    }
    return m;
}

// A square of two triangles facing forward (-Z), `size` wide, its middle at (x, y, z).
void add_square(gt3r::scene::Model& m, float x, float y, float z, float size, gt3r::u32 flags, float emission, int texture = -1, int lod = 0) {
    gt3r::scene::Mesh mesh;
    mesh.lod = lod;
    for (int i = 0; i < 4; ++i) {
        gt3r::scene::Vertex v{};
        v.pos[0] = x + size * (i & 1 ? 0.5f : -0.5f), v.pos[1] = y + size * (i & 2 ? 0.5f : -0.5f), v.pos[2] = z;
        v.uv[0] = float(i & 1), v.uv[1] = float(i >> 1);
        mesh.vertices.push_back(v);
    }
    mesh.indices = {0, 1, 2, 2, 1, 3};
    gt3r::scene::Primitive p;
    p.index_count = 6, p.flags = flags, p.texture = texture;
    p.material.valid = true;
    for (float& e : p.material.emission) e = emission;
    mesh.primitives.push_back(p);
    m.meshes.push_back(std::move(mesh));
}

} // namespace

TEST(lamp_covers_and_lenses) {
    namespace scene = gt3r::scene;
    scene::Model m;
    scene::Texture dark;
    dark.width = dark.height = 1, dark.rgba = std::vector<gt3r::u32>{0xFF101010u};
    m.textures.push_back(dark);
    add_square(m, 0.5f, 0.5f, -1.80f, 0.2f, 0, 1.0f);                      // 0 the lens
    add_square(m, 0.5f, 0.5f, -1.82f, 0.2f, scene::kAlphaBlend, 0);       // 1 its cover
    add_square(m, 0.5f, 0.5f, -1.82f, 0.2f, 0, 0);                        // 2 a solid panel there
    add_square(m, 0.0f, 1.0f, -0.60f, 1.0f, scene::kAlphaBlend, 0);       // 3 the windscreen
    add_square(m, 0.0f, 0.5f, -1.82f, 2.0f, scene::kAlphaBlend, 0);       // 4 a front of which the lens is a small part
    add_square(m, 0.5f, 0.5f, -1.82f, 0.2f, scene::kAlphaBlend, 0, -1, 1); // 5 a cover at a level without a lens
    add_square(m, -0.5f, 0.5f, -1.80f, 0.2f, 0, 1.0f, 0);                 // 6 an emitting shape, its picture dark
    CHECK(race::mark_lamp_covers(m) == 1);
    for (size_t i = 0; i < m.meshes.size(); ++i) CHECK(((m.meshes[i].primitives[0].flags & scene::kLampCover) != 0) == (i == 1));
    const auto lenses = race::lit_lenses(m, 0);
    CHECK(lenses.size() == 2 && race::lit_lenses(m, 1).empty());
    gt3r::race::CarLampRecord l;
    l.pos = {0.5f, 0.5f, -1.7f};
    CHECK(race::lamp_has_lens(l, lenses));
    l.pos = {-0.5f, 0.5f, -1.8f};
    CHECK(!race::lamp_has_lens(l, lenses) && !race::lamp_has_lens(l, {}));
}

// Every car of the disc, its body as the night race builds it: how many lamps full lighting lights by their lens, how many
// draw their glow for want of one, and the covers marked. The 1983 Civic has both.
TEST(car_lamp_lenses_disc) {
    Disc* disc = test::gt4_disc();
    if (!disc) SKIP("no Gran Turismo 4 disc");
    gt3r::Volume& vol = disc->volume();
    size_t cars = 0, covered = 0, with[3] = {}, without[3] = {}, bare_cars[3] = {};
    bool civic = false;
    for (const std::string& name : vol.list_dir("car/lod/")) {
        if (name.empty() || name.back() == '/' || name.find('.') != std::string::npos) continue;
        const gt3r::Volume::Entry* e = vol.find("car/lod/" + name);
        if (!e) continue;
        const Bytes file = vol.read(*e);
        if (!car::CarFile::is_car(file)) continue;
        const std::vector<size_t> sets = mdls::find_model_sets(file);
        if (sets.empty()) continue;
        const gt3r::race::LampDefs defs = race::read_car_lamps(file, car::CarFile::parse(file).info);
        std::vector<race::LensTriangle> lenses[2];
        int covers = 0;
        try {
            for (int brake = 0; brake < 2; ++brake) {
                mdls::Scene sc;
                sc.resolve_callbacks = true;
                sc.callback_values[0] = brake, sc.callback_values[7] = 1;
                mdls::Converted body(gt3r::ByteSpan(file).subspan(sets[0]), sc);
                gt3r::gtm1::Options o;
                o.node = 0;
                o.program_alpha_test = o.weighted_reflection = o.gs_mip_levels = o.program_cull = true;
                gt3r::scene::Model m = body.build(o, name);
                covers = std::max(covers, race::mark_lamp_covers(m));
                lenses[brake] = race::lit_lenses(m, 0);
            }
        } catch (const std::exception& x) {
            std::printf("  car/lod/%s: %s\n", name.c_str(), x.what());
            CHECK(false);
            continue;
        }
        ++cars, covered += covers > 0;
        bool bare[3] = {};
        for (size_t l = 0; l < 3; ++l)
            for (const gt3r::race::LampDef& d : defs[l]) {
                const bool lens = race::lamp_has_lens(d.rec, lenses[l == 2 ? 1 : 0]);
                ++(lens ? with : without)[l];
                bare[l] |= !lens;
            }
        for (size_t l = 0; l < 3; ++l) bare_cars[l] += bare[l];
        if (name == "hond0043") civic = covers > 0 && !bare[0] && bare[1] && bare[2];
    }
    std::printf("  %zu cars, %zu with a cover over a lamp; lamps with a lens / without (cars): head %zu / %zu (%zu), tail %zu / %zu (%zu), brake %zu / %zu (%zu)\n", cars, covered,
                with[0], without[0], bare_cars[0], with[1], without[1], bare_cars[1], with[2], without[2], bare_cars[2]);
    CHECK(cars > 500 && civic);
}

TEST(mod_car_lamps_section) {
    const std::string car = "[car]\nlabel = lamps_26\nname = Lamps `26\ndonor = _350z_03\n[model]\nfile = models/own.glb\n[lamps]\n";
    std::string error;
    std::vector<std::string> warnings;
    std::optional<db::ModCarDef> d = db::parse_mod_car(car + "head = 0.62 0.62 2.07, -0.62 0.62 2.07\ntail = 0.62 0.86 -2.08 scale 1.5, -0.62 0.86 -2.08\n"
                                                             "brake_scale = 2.7 0.25\n",
                                                       &error, &warnings);
    CHECK(d && warnings.empty());
    if (d) {
        CHECK(d->lamps.lists[0] && d->lamps.lists[0]->size() == 2 && d->lamps.lists[1]->size() == 2 && !d->lamps.lists[2]);
        CHECK(d->lamps.scale[2] && (*d->lamps.scale[2])[1] == 0.25f);
    }
    // the sizes in metres the first [lamps] had: said, not read
    d = db::parse_mod_car(car + "head = 0 0.6 2\nbrake_size = 0.08 0.05\n", &error, &warnings);
    CHECK(d && warnings.size() == 1 && warnings[0].find("brake_scale") != std::string::npos);
    CHECK(!db::parse_mod_car(car + "head = 0 0.6\n", &error) && error.find("[lamps] head") != std::string::npos);
}

TEST(car_lamps_round_trip_disc) {
    Disc* disc = test::gt4_disc();
    if (!disc) SKIP("no Gran Turismo 4 disc");
    gt3r::Volume& vol = disc->volume();
    size_t cars = 0, lamps = 0, flashing = 0, spoiler = 0;
    for (const std::string& name : vol.list_dir("car/lod/")) {
        if (name.empty() || name.back() == '/' || name.find('.') != std::string::npos) continue;
        const gt3r::Volume::Entry* e = vol.find("car/lod/" + name);
        if (!e) continue;
        const Bytes file = vol.read(*e);
        if (!car::CarFile::is_car(file)) continue;
        const gt3r::race::LampDefs defs = race::read_car_lamps(file, car::CarFile::parse(file).info);
        ++cars;
        // read back against no body car: whole lamps need none
        std::vector<std::string> warnings;
        const gt3r::race::LampDefs back = gt3r::race::resolve_lamps(read_back(gt3r::race::format_lamps(defs, 0.13f)), {}, 0.13f, &warnings);
        CHECK(warnings.empty());
        for (size_t l = 0; l < 3; ++l) {
            CHECK(back[l].size() == defs[l].size());
            for (size_t i = 0; i < back[l].size() && i < defs[l].size(); ++i) {
                const gt3r::race::LampDef &a = back[l][i], &b = defs[l][i];
                const auto same = [](const gt3r::render::Vec3& x, const gt3r::render::Vec3& y, float tol) {
                    return std::fabs(x.x - y.x) <= tol && std::fabs(x.y - y.y) <= tol && std::fabs(x.z - y.z) <= tol;
                };
                const bool ok = same(a.rec.pos, b.rec.pos, 1e-6f) && same(a.rec.test, b.rec.test, 1e-6f) && same(a.rec.view_axis, b.rec.view_axis, 0) &&
                                same(a.rec.xaxis, b.rec.xaxis, 0) && a.rec.a == b.rec.a && a.rec.b == b.rec.b && a.rec.rgb == b.rec.rgb &&
                                a.rec.exponent == b.rec.exponent && a.rec.fade == b.rec.fade && a.flash == b.flash &&
                                (!b.flash || a.flash_phase == b.flash_phase) && a.spoiler == b.spoiler;
                if (!ok) std::printf("  car/lod/%s: list %zu lamp %zu read back differently\n", name.c_str(), l, i);
                CHECK(ok);
                ++lamps, flashing += b.flash != 0, spoiler += b.spoiler;
            }
        }
    }
    std::printf("  %zu cars, %zu lamps (%zu flashing, %zu on a spoiler)\n", cars, lamps, flashing, spoiler);
    CHECK(cars > 500 && lamps > 0);
}

TEST(bare_lamp_lenses) {
    namespace scene = gt3r::scene;
    scene::Model m;
    add_square(m, 0.5f, 0.5f, 2.0f, 0.2f, scene::kUnlit | scene::kAdditive, 0);        // 0 the lit picture laid over the lamp
    add_square(m, 0.5f, 0.5f, 2.0f, 0.2f, 0, 0);                                       // 1 a painted lens
    add_square(m, 0.5f, 0.5f, 2.0f, 0.2f, 0, 1.0f);                                    // 2 one that is lit itself
    add_square(m, 0.5f, 0.5f, 2.0f, 2.0f, 0, 0);                                       // 3 the body's tail
    add_square(m, -0.5f, 0.5f, 2.0f, 0.2f, 0, 0);                                      // 4 elsewhere
    add_square(m, 0.5f, 0.5f, 2.0f, 0.2f, scene::kEnvironmentMap, 0);                  // 5 a reflection
    gt3r::race::LampDefs lamps;
    gt3r::race::LampDef d;
    d.rec.pos = {0.5f, 0.5f, 2.05f};
    lamps[0].push_back(d);
    CHECK(race::mark_bare_lenses(m, lamps) == 0); // (headlamps are not looked at)
    lamps[1].push_back(d);
    CHECK(race::mark_bare_lenses(m, lamps) == 2);
    for (size_t i = 0; i < m.meshes.size(); ++i) CHECK(((m.meshes[i].primitives[0].flags & scene::kBareLens) != 0) == (i < 2));
}
