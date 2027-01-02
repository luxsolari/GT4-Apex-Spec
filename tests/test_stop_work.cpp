// How a pit stop goes (sim/ai/stop_work.h): most near the usual time, some with something wrong, the same again for the same seed.
#include "test_framework.h"

#include "gt4r/sim/ai/stop_work.h"

#include <array>
#include <cstdlib>

using namespace gt4r;
using sim::ai::draw_stop;
using sim::ai::Mishap;
using sim::ai::StopWork;

TEST(pit_stop_work_drawn) {
    std::array<int, 5> seen{};
    int slower = 0, faster = 0;
    u32 seed = 1;
    constexpr int kStops = 20000;
    for (int i = 0; i < kStops; ++i) {
        seed = seed * 1664525u + 1013904223u;
        const StopWork w = draw_stop(seed | 1, true, true, true, 60);
        CHECK(w == draw_stop(seed | 1, true, true, true, 60));
        ++seen[size_t(w.mishap)];
        slower += w.pace < 0, faster += w.pace > 0;
        CHECK(std::abs(int(w.pace)) <= 90 && w.wheel < 4);
        CHECK((w.mishap == Mishap::None) == (w.wait == 0));
        if (w.wait) CHECK(w.wait >= 36 && w.wait <= 330);
        if (w.mishap == Mishap::NutStuck || w.mishap == Mishap::NutCrossed) CHECK(w.at > 90 && w.at < 0x284);
    }
    for (size_t k = 1; k < 5; ++k) CHECK(seen[k] > kStops / 50 && seen[k] < kStops / 15); // (each between 2 % and 7 %)
    CHECK(seen[0] > kStops * 8 / 10 && std::abs(slower - faster) < kStops / 20);
    // Nothing goes wrong with work that is not done.
    for (u32 s = 1; s < 4000; ++s) {
        const StopWork fuel = draw_stop(s * 2654435761u, false, false, true, 60), rear = draw_stop(s * 2654435761u, false, true, false, 50);
        CHECK(fuel.mishap != Mishap::NutStuck && fuel.mishap != Mishap::NutCrossed && rear.mishap != Mishap::FuelHose);
        if (rear.mishap == Mishap::NutStuck) CHECK(rear.wheel >= 2);
    }
    CHECK(draw_stop(7, true, true, true, 60, Mishap::FuelHose).mishap == Mishap::FuelHose);
}
