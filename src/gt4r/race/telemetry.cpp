#include "gt4r/race/telemetry.h"

#include "gt4r/sim/session.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace gt4r::race {

bool telemetry_ready(const TelemetrySample& s) {
    if (!(s.lap_length > 1.0f) || !(s.distance > 0)) return false;
    return s.distance >= std::min(200.0f, s.lap_length * 0.1f);
}

Telemetry compute_telemetry(const TelemetrySample& s) {
    Telemetry t;
    if (s.fuel_counted && s.tank > 0) t.tank_known = true, t.liters = std::clamp(s.fuel_left, 0.0f, s.tank), t.tank = s.tank;
    if (s.fuel_counted && s.fuel_used > 0 && telemetry_ready(s)) {
        t.liters_per_lap = s.fuel_used * s.lap_length / s.distance;
        t.fuel_rate_known = std::isfinite(t.liters_per_lap) && t.liters_per_lap > 0;
        if (t.fuel_rate_known && s.fuel_left >= 0) {
            t.laps_left = s.fuel_left / t.liters_per_lap;
            t.range_known = std::isfinite(t.laps_left);
        }
    }
    // The tread's wear lasts; the second falls again off load, so it is shown only where the race counts it alone.
    if (s.tread_on || s.second_on) {
        t.tires_known = true;
        for (size_t w = 0; w < 4; ++w) t.tire_worn[w] = 100.0f * std::clamp(s.tread_on ? s.tread[w] : s.second[w], 0.0f, 1.0f);
    }
    return t;
}

Telemetry telemetry_from_session(const sim::Session& session, size_t car, float lap_length, bool fuel_counted) {
    if (car >= session.cars().size()) return {};
    TelemetrySample s;
    s.fuel_counted = fuel_counted;
    s.fuel_used = session.fuel_burnt(car);
    s.distance = session.distance_total(car);
    s.lap_length = lap_length;
    s.fuel_left = session.fuel(car);
    s.tank = session.tank(car);
    const sim::rules::WearRules& w = session.wear_rules();
    const bool wears = session.gt4_record(car).wear.category != 4;
    // (a new tire's wear is the curve's least, under 0: the display's blue is the way from there to 0, 11 % of the usual curve)
    const float tread_new = w.tread_neg.host(), tread_span = w.tread_max.host() - tread_new;
    const float second_new = w.second_neg.host(), second_span = w.second_max.host() - second_new;
    s.tread_on = wears && w.tread_on != 0 && tread_span > 0;
    s.second_on = wears && w.second_on != 0 && second_span > 0;
    for (int k = 0; k < 4; ++k) {
        if (s.tread_on) s.tread[size_t(k)] = (session.tread(car, k) - tread_new) / tread_span;
        if (s.second_on) s.second[size_t(k)] = (session.second_wear(car, k) - second_new) / second_span;
    }
    return compute_telemetry(s);
}

std::string telemetry_tank_text(const Telemetry& t) {
    if (!t.tank_known) return "--";
    char b[32];
    std::snprintf(b, sizeof b, "%.1f/%.0f L", double(t.liters), double(t.tank));
    return b;
}

std::string telemetry_fuel_text(const Telemetry& t) {
    if (!t.fuel_rate_known) return "-- L/lap";
    char b[32];
    std::snprintf(b, sizeof b, "%.2f L/lap", double(t.liters_per_lap));
    return b;
}

std::string telemetry_range_text(const Telemetry& t) {
    if (!t.range_known) return "-- laps";
    char b[32];
    if (t.laps_left > 999.0f) std::snprintf(b, sizeof b, ">999 laps");
    else std::snprintf(b, sizeof b, "%.1f laps", double(t.laps_left));
    return b;
}

std::string telemetry_tire_text(const Telemetry& t, int wheel) {
    if (!t.tires_known || wheel < 0 || wheel > 3) return "";
    char b[16];
    std::snprintf(b, sizeof b, "%d%%", int(std::lround(t.tire_worn[size_t(wheel)])));
    return b;
}

} // namespace gt4r::race
