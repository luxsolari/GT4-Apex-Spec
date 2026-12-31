// Live race telemetry (race/telemetry.*): the tank, fuel per lap, the laps left on it and each tire's wear.
#include "test_framework.h"

#include "gt4r/race/telemetry.h"

#include <cmath>

using namespace gt4r;

TEST(telemetry_fuel_rate_and_range) {
    race::TelemetrySample s;
    s.fuel_counted = true, s.fuel_used = 1.0f, s.distance = 2000.0f, s.lap_length = 1000.0f, s.fuel_left = 20.0f, s.tank = 50.0f;
    const race::Telemetry t = race::compute_telemetry(s);
    CHECK(t.tank_known && t.fuel_rate_known && t.range_known && !t.tires_known);
    CHECK(std::fabs(t.liters_per_lap - 0.5f) < 1e-5f);
    CHECK(std::fabs(t.laps_left - 40.0f) < 1e-4f);
    CHECK(race::telemetry_tank_text(t) == "20.0/50 L");
    CHECK(race::telemetry_fuel_text(t) == "0.50 L/lap");
    CHECK(race::telemetry_range_text(t) == "40.0 laps");
    // Too early for a rate: the tank alone.
    s.distance = 10.0f;
    const race::Telemetry e = race::compute_telemetry(s);
    CHECK(e.tank_known && !e.fuel_rate_known && !e.range_known);
    CHECK(race::telemetry_fuel_text(e) == "-- L/lap" && race::telemetry_range_text(e) == "-- laps");
    s.fuel_counted = false, s.distance = 2000.0f;
    const race::Telemetry off = race::compute_telemetry(s);
    CHECK(!off.tank_known && !off.fuel_rate_known && !off.range_known);
}

TEST(telemetry_wear_of_each_tire) {
    race::TelemetrySample s;
    CHECK(!race::compute_telemetry(s).tires_known && race::telemetry_tire_text(race::compute_telemetry(s), 0).empty());
    // Each wheel by itself, from the first step on: a tire not yet run in is 0 % worn, the greatest wear 100 %.
    s.tread_on = true, s.tread = {-0.2f, 0.07f, 0.5f, 1.2f};
    s.second_on = true, s.second = {0.9f, 0.9f, 0.9f, 0.9f}; // (falls again: no part of a tread's wear)
    const race::Telemetry t = race::compute_telemetry(s);
    CHECK(t.tires_known);
    CHECK(race::telemetry_tire_text(t, 0) == "0%" && race::telemetry_tire_text(t, 1) == "7%");
    CHECK(race::telemetry_tire_text(t, 2) == "50%" && race::telemetry_tire_text(t, 3) == "100%");
    s.tread_on = false;
    CHECK(race::telemetry_tire_text(race::compute_telemetry(s), 0) == "90%");
}
