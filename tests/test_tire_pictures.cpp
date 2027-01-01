// The tires' pictures by compound (race/tire_pictures.h).

#include "formats/png_writer.h"
#include "formats/texture_pack.h"
#include "gt4r/formats/model/car_model.h"
#include "gt4r/formats/model/mdls.h"
#include "gt4r/app/menu_image_key.h"
#include "gt4r/race/tire_pictures.h"
#include "test_framework.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>

using namespace gt4r;

namespace {
int channel(u32 px, int c) { return int((px >> (8 * c)) & 255); }
} // namespace

// GT4R_TIRE_PNG=<folder>: also written there.
TEST(tire_pictures_by_compound) {
    std::set<std::string> names, compounds;
    std::vector<std::shared_ptr<const gt3r::scene::Texture>> all;
    for (int kind = 0; kind < race::kTirePictures; ++kind) {
        const auto from = std::chrono::steady_clock::now();
        const auto t = race::tire_picture(kind), turning = race::tire_picture(kind, true);
        std::printf("  %-20s %-18s %.0f ms\n", race::tire_model(kind), race::tire_compound(kind),
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
        CHECK(t->width == race::kTirePictureWidth && t->height == race::kTirePictureHeight && t->rgba.size() == size_t(t->width) * t->height);
        CHECK(race::tire_picture(kind) == t); // (made once)
        CHECK(turning->height == t->height && turning->width < t->width);
        names.insert(race::tire_model(kind)), compounds.insert(race::tire_compound(kind));
        // No two alike.
        for (const auto& o : all) CHECK(!(o->rgba == t->rgba));
        all.push_back(t);
        // It closes on itself round the tire: no larger step from its last column to its first than between columns inside it.
        // (on the tread, whose cuts run through the edge)
        const auto step = [&](u32 a, u32 b) {
            long sum = 0;
            for (u32 y = 0; y < t->height * 5 / 8; ++y) sum += std::abs(channel(t->rgba[size_t(y) * t->width + a], 1) - channel(t->rgba[size_t(y) * t->width + b], 1));
            return sum;
        };
        long most = 0;
        for (u32 x = 1; x < t->width; ++x) most = std::max(most, step(x - 1, x));
        CHECK(step(t->width - 1, 0) <= most);
        if (const char* out = std::getenv("GT4R_TIRE_PNG")) {
            const auto png = gt3r::encode_png(t->width, t->height, t->rgba);
            std::ofstream(std::string(out) + "/k" + std::to_string(kind) + ".png", std::ios::binary).write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
        }
    }
    CHECK(names.size() == size_t(race::kTirePictures) && compounds.size() == size_t(race::kTirePictures));
    // Letters on every sidewall, a racing tire's in its own color; slicks have no grooves.
    const auto brightest = [&](int kind) {
        const auto& t = *all[size_t(kind)];
        u32 best = 0;
        int most = -1;
        for (u32 y = 340; y < 420; ++y)
            for (u32 x = 0; x < t.width; ++x) {
                const u32 px = t.rgba[size_t(y) * t.width + x];
                if (const int s = channel(px, 0) + channel(px, 1) + channel(px, 2); s > most) most = s, best = px;
            }
        return best;
    };
    for (int kind = 0; kind < race::kTirePictures; ++kind) CHECK(channel(brightest(kind), 0) > 100);
    CHECK(channel(brightest(9), 0) > 2 * channel(brightest(9), 1));  // soft: red
    CHECK(channel(brightest(8), 1) > 3 * channel(brightest(8), 2));  // medium: yellow
    CHECK(channel(brightest(10), 2) > channel(brightest(10), 1) * 2); // super soft: purple
    const auto grooved = [&](int kind) {
        size_t n = 0;
        for (size_t k = 0; k < size_t(race::kTirePictureWidth) * (race::kTirePictureHeight / 2); ++k) n += channel(all[size_t(kind)]->rgba[k], 1) < 25;
        return float(n) / float(race::kTirePictureWidth * (race::kTirePictureHeight / 2));
    };
    for (int kind = 0; kind <= 5; ++kind) CHECK(grooved(kind) > 0.05f && grooved(kind) < 0.45f);
    for (int kind = 6; kind <= 10; ++kind) CHECK(grooved(kind) < 0.005f);
    // A white wall is the road kinds' alone; a kind the game does not have is Road's.
    CHECK(!(race::tire_picture(2, false, true)->rgba == all[2]->rgba));
    CHECK(race::tire_picture(7, false, true) == all[7]);
    CHECK(race::tire_picture(255) == all[2] && race::tire_picture(-1) == all[2]);
    CHECK(std::string(race::tire_compound(13)).empty() && std::string(race::tire_code(13)).empty());
    CHECK(std::string(race::tire_code(2)) == "RD N3" && std::string(race::tire_code(5)) == "S S3" && std::string(race::tire_code(10)) == "SS R5");
}

// Every car's own tires: the makers their pictures name are known. GT4R_TIRE_KEYS=1 prints each picture's key.
TEST(tire_makers_of_the_cars_disc) {
    if (test::discs().empty()) SKIP("set GT4R_DISC");
    for (const auto& disc : test::discs()) {
        if (disc->info().game != Game::GT4) continue;
        std::map<u64, std::string> seen; // each picture, by the first model with it
        std::map<std::string, int> models;
        for (const gt3r::Volume::Entry& e : disc->volume().entries()) {
            if (e.path.compare(0, 9, "car/menu/") != 0 || e.path.find('.') != std::string::npos) continue;
            const Bytes f = disc->volume().read(e);
            if (!car::CarFile::is_car(f)) continue;
            const car::CarFile c = car::CarFile::parse(f);
            if (!c.tire[0]) continue;
            mdls::Options o;
            o.scene.resolve_callbacks = true;
            for (const gt3r::scene::Texture& t : mdls::build_model(ByteSpan(f).subspan(c.tire[0]), o).textures) {
                if (!t.width) continue;
                const int maker = race::tire_maker(t);
                if (maker) ++models[race::tire_maker_name(maker)];
                const u64 key = gt3r::texture_pack::key_of(t.width, t.height, t.rgba.data());
                if (seen.emplace(key, e.path).second && std::getenv("GT4R_TIRE_KEYS")) std::printf("KEY %016llx %s %s\n", static_cast<unsigned long long>(key), e.path.c_str(), race::tire_maker_name(maker));
            }
        }
        for (const auto& [name, n] : models) std::printf("  %-24s %d models\n", name.c_str(), n);
        CHECK(models.size() == 17);
    }
}

// The groups' icon of tires and GT Auto's pictures: as large on the page as the disc's, its frame and its alpha kept, the
// ground left of the car too, and no two alike by the menus' key. GT4R_SHOP_PNG=<folder>: written there.
TEST(tire_group_icon_and_ground_pictures) {
    gt3r::Tex1::Image tile, ground;
    tile.width = tile.height = 61, tile.rgba.assign(61 * 61, 0xCC202020u);
    ground.width = 264, ground.height = 92, ground.rgba.resize(264 * 92);
    for (u32 y = 0; y < 92; ++y)
        for (u32 x = 0; x < 264; ++x) ground.rgba[y * 264 + x] = (x < 6 || y < 5 || y > 85 ? 0x40000000u : 0xFF000000u) | (x > 200 ? 0x0000FFu : 0x707070u);
    std::set<u64> keys;
    const gt3r::Tex1::Image icon = race::tires_icon(tile);
    CHECK(icon.layout_width() == 61 && icon.layout_height() == 61 && icon.rgba.front() == 0xCC202020u);
    // Across its middle rubber stands on the tile, with cuts open to it.
    u32 rubber = 0, open = 0;
    for (u32 x = icon.width / 4; x < icon.width * 3 / 4; ++x) {
        const u32 alpha = icon.rgba[size_t(icon.height / 2) * icon.width + x] >> 24;
        rubber += alpha == 255, open += alpha < 250;
    }
    CHECK(rubber > icon.width / 5 && open > 0);
    for (int i = 0; i < race::kTireGrounds; ++i) {
        const gt3r::Tex1::Image p = race::tires_on_ground(i, ground);
        CHECK(p.layout_width() == 264 && p.layout_height() == 92 && p.rgba.size() == size_t(p.width) * p.height);
        const auto at = [&](u32 x, u32 y) { return p.rgba[size_t(y * p.height / 92) * p.width + x * p.width / 264]; };
        CHECK(p.rgba.front() == 0x40707070u && at(40, 40) == 0xFF707070u && (at(172, 45) >> 24) == 255);
        CHECK(at(253, 80) != 0xFF0000FFu); // (the car painted over)
        CHECK(keys.insert(image_key(p)).second);
        if (const char* out = std::getenv("GT4R_SHOP_PNG")) {
            const auto png = gt3r::encode_png(p.width, p.height, p.rgba);
            std::ofstream(std::string(out) + "/ground" + std::to_string(i) + ".png", std::ios::binary).write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
        }
    }
}

// The tune shop's drawings: one for each kind, as large on the page as the disc's, no two alike by the key the menus keep
// textures under, which looks at some of the dots only. GT4R_SHOP_PNG=<folder>: written there.
TEST(tune_shop_tire_drawings) {
    gt3r::Tex1::Image tile;
    tile.width = tile.height = 61, tile.rgba.assign(61 * 61, 0xCC202020u);
    std::set<u64> keys;
    const char* out = std::getenv("GT4R_SHOP_PNG");
    for (int kind = 0; kind < race::kTirePictures; ++kind) {
        const auto from = std::chrono::steady_clock::now();
        const gt3r::Tex1::Image large = race::tire_drawing(kind), icon = race::tire_icon(kind, tile);
        std::printf("  %s: %.0f ms\n", race::tire_compound(kind), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
        CHECK(large.layout_width() == 320 && large.layout_height() == 150 && icon.layout_width() == 61 && icon.layout_height() == 61);
        CHECK(large.rgba.size() == size_t(large.width) * large.height && icon.rgba.size() == size_t(icon.width) * icon.height);
        CHECK(keys.insert(image_key(large)).second && keys.insert(image_key(icon)).second);
        CHECK((large.rgba.front() >> 24) == 0 && (large.rgba[size_t(large.height / 2) * large.width + large.width / 2] >> 24) == 255);
        CHECK((icon.rgba.front() >> 24) == 0xCC);
        if (out)
            for (const auto& [name, i] : {std::pair{"large", &large}, std::pair{"icon", &icon}}) {
                const auto png = gt3r::encode_png(i->width, i->height, i->rgba);
                std::ofstream(std::string(out) + "/sd_" + name + std::to_string(kind) + ".png", std::ios::binary).write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
            }
    }
}
