// The tires' pictures by compound (race/tire_pictures.h).

#include "formats/png_writer.h"
#include "gt4r/race/tire_pictures.h"
#include "test_framework.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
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
    CHECK(std::string(race::tire_compound(13)).empty());
}
