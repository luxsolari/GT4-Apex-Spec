#pragma once

// Live race telemetry: fuel burned per lap, the laps the remaining fuel will last, the liters in the
// tank, and each tire's wear. The calculations take plain samples so the HUD and tests share them.

#include "gt4r/base/types.h"

#include <array>
#include <string>

namespace gt4r::sim {
class Session;
}

namespace gt4r::race {

struct TelemetrySample {
    bool fuel_counted = false;
    bool tread_on = false, second_on = false; // the wears the race counts
    float fuel_used = 0;     // liters since the start
    float distance = 0;      // metres since the start
    float lap_length = 0;    // metres
    float fuel_left = 0;     // liters
    float tank = 0;          // liters
    std::array<float, 4> tread{};  // each wheel's tread wear, 1 at its greatest (below 0: not yet run in)
    std::array<float, 4> second{}; // the wear that falls again off load, likewise
};

struct Telemetry {
    bool tank_known = false, fuel_rate_known = false, range_known = false, tires_known = false;
    float liters = 0, tank = 0, liters_per_lap = 0, laps_left = 0;
    std::array<float, 4> tire_worn{}; // percent, 0 new .. 100 at the wear's greatest: front left, front right, rear left, rear right
};

// Whether enough of the race has run for a stable average of the fuel burned.
bool telemetry_ready(const TelemetrySample& sample);
Telemetry compute_telemetry(const TelemetrySample& sample);
// The same from the live session's car.
Telemetry telemetry_from_session(const sim::Session& session, size_t car, float lap_length, bool fuel_counted);

// HUD strings. Unknown values show "--".
std::string telemetry_tank_text(const Telemetry& t);
std::string telemetry_fuel_text(const Telemetry& t);
std::string telemetry_range_text(const Telemetry& t);
std::string telemetry_tire_text(const Telemetry& t, int wheel);

} // namespace gt4r::race
