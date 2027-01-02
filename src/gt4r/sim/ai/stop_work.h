#pragma once
// Ours, from sim::kFuelRulesCrews on: how a pit stop goes. A crew works a little faster or slower than the program's fixed
// time, and now and then something goes wrong. Drawn from how the car came down the lane, so a race run again by its record
// has the same stops. The pit stops (pit_stops.h) keep one for each car; the crew (race/pit_scene.h) acts it.
#include "gt4r/base/types.h"

#include <utility>

namespace gt4r::sim::ai {

enum class Mishap : u8 { None, NutStuck, NutCrossed, FuelHose, HeldBack }; // a nut that will not come off, or go on; no fuel through the hose; not let go at once

struct StopWork {
    u32 seed = 0;     // of the stop to come (0: none drawn)
    bool on = false;  // the work has begun
    Mishap mishap = Mishap::None;
    u8 wheel = 0;     // the one in trouble (0 left front, 1 right front, 2 left rear, 3 right rear)
    s16 pace = 0;     // the crew's speed above the usual, in thousandths
    u16 at = 0;       // the hold counter's step the trouble comes at (0: the fuel's, as it is to flow)
    u16 wait = 0;     // steps it still takes
    u16 carry = 0;    // thousandths of a step gained or lost so far
    u16 stood = 0;    // steps since the work began; the last stop's whole time once the car is free
    static constexpr u16 kLong = 0xFFFF;
    u16 since = kLong; // steps since the car was let go (kLong: long ago)

    bool troubled() const { return on && mishap != Mishap::None && wait > 0; }
    bool operator==(const StopWork&) const = default;
};

// The stop of `seed`: its service's tires (front, rear) and fuel; `hz` the steps a second. `force` (a check's): that mishap.
StopWork draw_stop(u32 seed, bool front, bool rear, bool fuel, int hz, Mishap force = Mishap::None);

} // namespace gt4r::sim::ai
