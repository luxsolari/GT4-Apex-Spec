#include "gt4r/sim/ai/stop_work.h"

#include <algorithm>
#include <cmath>

namespace gt4r::sim::ai {

namespace {
// How often each goes wrong, in thousandths of the stops with that work; how long it takes at least and at most (seconds).
struct Odds {
    Mishap what;
    int per_mille;
    float least, most;
};
constexpr Odds kOdds[] = {{Mishap::NutStuck, 40, 1.0f, 4.5f}, {Mishap::NutCrossed, 40, 1.0f, 5.5f}, {Mishap::FuelHose, 35, 1.0f, 4.0f}, {Mishap::HeldBack, 35, 0.6f, 2.5f}};
// Seconds into the work (from the counter's 644) that each man's gun is on the wheel he fits (pit_001's wheel_gun events).
constexpr float kGunOn[4] = {7.0f, 7.45f, 6.85f, 7.1f};
constexpr float kGunOff = 0.35f;
constexpr int kPaceMost = 90;
} // namespace

StopWork draw_stop(u32 seed, bool front, bool rear, bool fuel, int hz, Mishap force) {
    StopWork w;
    w.seed = seed;
    u32 state = seed ? seed : 1;
    const auto draw = [&] { // (xorshift32, 0 .. 1)
        state ^= state << 13, state ^= state >> 17, state ^= state << 5;
        return float(state >> 8) / float(1u << 24);
    };
    for (int i = 0; i < 4; ++i) draw();
    // (two draws: most crews near their usual time)
    const float pace = draw() + draw() - 1.0f;
    w.pace = s16(std::lround(pace * float(kPaceMost)));
    int roll = int(draw() * 1000.0f);
    const float size = draw(), which = draw();
    for (const Odds& o : kOdds) {
        const bool tires = front || rear;
        if ((o.what == Mishap::NutStuck || o.what == Mishap::NutCrossed) && !tires) continue;
        if (o.what == Mishap::FuelHose && !fuel) continue;
        const bool it = force == Mishap::None ? roll >= 0 && roll < o.per_mille : force == o.what;
        roll -= o.per_mille;
        if (!it) continue;
        w.mishap = o.what;
        w.wait = u16(std::lround((o.least + (o.most - o.least) * size * size) * float(hz))); // (the short ones more often)
        w.wheel = u8((front && rear ? int(which * 4.0f) & 3 : int(which * 2.0f) & 1) + (front ? 0 : 2));
        const auto step = [&](float into) { return u16(std::lround((644.0f / 60.0f - into) * float(hz))); };
        if (o.what == Mishap::NutStuck) w.at = step(kGunOff);
        else if (o.what == Mishap::NutCrossed) w.at = step(kGunOn[w.wheel]);
        else if (o.what == Mishap::HeldBack) w.at = u16(hz == 50 ? 53 : 63); // (the work done, the signal still red)
    }
    return w;
}

} // namespace gt4r::sim::ai
