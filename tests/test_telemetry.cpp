// Live race telemetry (race/telemetry.*): the tank, fuel per lap, the laps left on it and each tire's wear.
#include "test_framework.h"

#include "gt4r/race/start_rule.h"
#include "gt4r/race/telemetry.h"
#include "gt4r/sim/ai/run.h"
#include "gt4r/sim/car_spec.h"
#include "gt4r/sim/program.h"
#include "gt4r/sim/rules_wear.h"
#include "net_machines.h"

#include <cmath>
#include <cstdio>
#include <utility>
#include <vector>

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
    // Each wheel by itself, from the first step on: a new tire is 0 % worn, the greatest wear 100 %.
    s.tread_on = true, s.tread = {0.0f, 0.07f, 0.5f, 1.2f};
    s.second_on = true, s.second = {0.9f, 0.9f, 0.9f, 0.9f}; // (falls again: no part of a tread's wear)
    const race::Telemetry t = race::compute_telemetry(s);
    CHECK(t.tires_known);
    CHECK(race::telemetry_tire_text(t, 0) == "0%" && race::telemetry_tire_text(t, 1) == "7%");
    CHECK(race::telemetry_tire_text(t, 2) == "50%" && race::telemetry_tire_text(t, 3) == "100%");
    s.tread_on = false;
    CHECK(race::telemetry_tire_text(race::compute_telemetry(s), 0) == "90%");
}

// Over laps of Trial Mountain the figure starts at 0 with new tires, moves while the display's wheels are still blue, and
// never falls.
TEST(telemetry_wear_from_new_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    const sim::Program program = sim::Program::load(*disc);
    db::SpecDb db = sim::ai::open_specdb(*disc);
    sim::ai::FieldCar car;
    car.name = "r31_skyline_gtsr_87";
    CHECK(sim::stock_car(db, program, car.name, car.entry.equipment));
    u8 block[0x80] = {};
    std::vector<u8> row(0x92); // (a custom race's own curve, as its event's row takes it)
    race::put_tire_damage(row, 1);
    sim::rules::event_wear_bytes(row.data(), block);
    bool set = false, falls = false;
    float last = 0, blue = 0;
    int lap = 0;
    sim::ai::run_field(
        *disc, "trialmt", std::vector<sim::ai::FieldCar>{car}, 6, {}, 0,
        [&](const sim::Session& s, const sim::ai::Field&) {
            const race::Telemetry t = race::telemetry_from_session(s, 0, 4000.0f, false);
            falls |= !t.tires_known || t.tire_worn[0] < last;
            last = t.tire_worn[0];
            if (s.wear_level(0, 0) < 0) blue = last;
            if (s.crossings(0) == lap) return;
            lap = s.crossings(0);
            std::printf("  line %d: worn %s %s %s %s, levels %d %d %d %d\n", lap, race::telemetry_tire_text(t, 0).c_str(), race::telemetry_tire_text(t, 1).c_str(),
                        race::telemetry_tire_text(t, 2).c_str(), race::telemetry_tire_text(t, 3).c_str(), s.wear_level(0, 0), s.wear_level(0, 1), s.wear_level(0, 2), s.wear_level(0, 3));
        },
        [&](sim::Session& s, sim::ai::Field&) {
            if (std::exchange(set, true)) return;
            s.set_wear_rules(block, false, program);
            CHECK(race::telemetry_from_session(s, 0, 4000.0f, false).tire_worn[0] == 0.0f && s.wear_level(0, 0) < 0);
        });
    CHECK(set && !falls);
    CHECK(blue > 10.0f && blue < 11.2f); // (blue up to 10,000 of the curve's 90,000)
    CHECK(last > blue);
}
