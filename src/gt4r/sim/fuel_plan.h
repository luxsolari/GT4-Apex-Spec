#pragma once

// Ours: the computer drivers' fuel planning under our fuel rules (docs/specs/fuel.md). Pure arithmetic: the start load
// before any lap is driven (session.cpp), and the pit stop's target from what the car has burnt (sim/ai/pit_stops.cpp).

#include "gt4r/base/types.h"

namespace gt4r::sim {

// Litres a metre before anything is measured: the engine's peak power (PS) and the spec's fuel rate (+0x112, grams per
// PS-hour) over petrol's 740 g/L and the seconds in an hour, times the full-power seconds a metre takes.
float fuel_per_metre_estimate(float ps, u8 rate_byte, float multiplier);

// The same from kFuelRulesStrategy on, by the car's weight too: a strong car is at full power for less of the way.
float fuel_per_metre_measured(float ps, float kg, u8 rate_byte, float multiplier);

// The metres of race left: `crossings` of the line so far (0 on the grid), `d` along the lap. A race of a time limit
// (`minutes`): what `speed` (m/s) covers in the time left, and the lap running then. Negative: unknown (no end).
float fuel_distance_left(int laps, u32 minutes, int crossings, float d, float lap, float seconds, float speed);

// The litres for `metres` at `per_metre`, with `margin` (1.1: a tenth over) and a litre in hand.
float fuel_for(float metres, float per_metre, float margin);

// A player's start load where none was chosen, and what the car's settings show of it: the whole race by the computer
// drivers' own start estimate (fuel_per_metre_measured, a third over), half a lap and a litre in hand.
struct StartLoad {
    float lap_litres = 0; // a lap's, as the estimate has it (the margin is the load's alone); 0: unknown
    int laps = 0;         // the race's (a time limit's: what 70 m/s covers)
    int litres = 0;       // the load for the race; the tank where it takes more, or has no end
    float laps_on(int l) const { return lap_litres > 0 && l > 0 ? float(l) / lap_litres : 0.0f; } // the laps `l` litres last
};
StartLoad start_load(float ps, float kg, u8 rate_byte, float multiplier, float lap, int laps, u32 minutes, int tank);

} // namespace gt4r::sim
