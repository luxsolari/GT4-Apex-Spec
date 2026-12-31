// The computer drivers' fuel planning (fuel_plan.h).

#include "gt4r/sim/fuel_plan.h"

#include <algorithm>
#include <cmath>

namespace gt4r::sim {

namespace {
// Full-power seconds a metre: measured headless (tests/test_fuel_rules.cpp fuel_estimate_disc), rounded up.
constexpr float kFullPowerSeconds = 0.025f;
} // namespace

float fuel_per_metre_estimate(float ps, u8 rate_byte, float multiplier) {
    return ps * float(rate_byte) / 2664000.0f * kFullPowerSeconds * multiplier;
}

float fuel_per_metre_measured(float ps, float kg, u8 rate_byte, float multiplier) {
    // Fitted to 48 cars on eight circuits, 25 to 990 PS (gt4tool strategy); 24 others on six more used at most a third over it.
    const float seconds = 0.018f * std::pow(std::max(ps, 1.0f) / 300.0f, -0.33f) * std::pow(std::max(kg, 100.0f) / 1200.0f, 0.21f);
    return ps * float(rate_byte) / 2664000.0f * seconds * multiplier;
}

float fuel_distance_left(int laps, u32 minutes, int crossings, float d, float lap, float seconds, float speed) {
    if (minutes != 0) return std::max(float(minutes) * 60.0f - seconds, 0.0f) * speed + lap;
    if (laps <= 0) return -1.0f;
    return std::max(float(laps - crossings + 1) * lap - d, 0.0f);
}

float fuel_for(float metres, float per_metre, float margin) { return metres * per_metre * margin + 1.0f; }

} // namespace gt4r::sim
