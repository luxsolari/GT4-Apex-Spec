#pragma once

// Ours: when a computer driver stops and what the stop does, from sim::kFuelRulesStrategy on (docs/specs/fuel.md section 4).
// Pure arithmetic on what the race knows at the pit lane's entry; PitStops gathers it and carries the answer out.
// The program's own rule (pit_need: a wheel under the wear limit, or fuel short of the next entry) knows no laps left.

#include "gt4r/base/types.h"

#include <array>

namespace gt4r::sim::ai {

// The race's tread wear curve in host floats (rules::WearRules): the grip lost at each knee.
struct WearCurve {
    float least = 0, least_loss = 0; // a new tire's tread (0 or below) and the grip it lacks there
    float knee1 = 0, loss1 = 0, knee2 = 0, loss2 = 0, most = 0, most_loss = 0;
    float grip(float tread) const;
};

// The share of a lap's time lost to the axles' wear grip, spins and slides in it. Worn rear tires behind fresher front ones
// cost by far the most.
float wear_time_loss(float front, float rear);

struct PitPlanInput {
    // From this pass of the pit entry: how often the car passes it again before the end, and the laps after the last pass.
    int passes = 0;
    float tail = 1;
    float lap_seconds = 60;
    float lane_seconds = 15; // what the way through the pit lane costs without the standing (0: the car is in it already)
    // The fuel: what is in, the tank, a lap's use, the litres a second a stop puts in. Off: none counted.
    bool fuel = false;
    float litres = 0, tank = 0, lap_litres = 0, fill_rate = 2;
    // The tires: each axle's tread at its worst wheel and its wear a lap. Off: the race wears none, or no lap is measured yet.
    bool tires = false;
    WearCurve curve;
    std::array<float, 2> tread{}, lap_wear{};
    bool saving = false; // the driver may lift off to save fuel and tires, where that makes a stop needless
};

struct PitPlan {
    bool stop = false;         // go in at this pass
    bool forced = false;       // the fuel does not reach the next one
    bool fuel = false, tires = false; // what a stop here does
    int stint = 0;             // the passes until the stop after it; 0: none
    int wait = 0;              // without a stop here: the passes until the next; 0: none
    bool save = false;         // without a stop here: the driver saves to the end
    float seconds = 0;         // the race's time from here by the best plan (over laps without loss)
    float loss = 0;            // what a stop here costs over not stopping here (negative: a gain)
};

// The seconds a car stands: 12 for tires; the refuelling alone starts sooner and ends as it is full.
float pit_hold_seconds(float litres, float fill_rate, bool tires);

PitPlan plan_pit_stop(const PitPlanInput& in);

// The litres a stop fills up to for `plan`: its stint and a lap in hand, and what the tires' change leaves time for; no more
// than the race takes.
float pit_fill_litres(const PitPlanInput& in, const PitPlan& plan);

} // namespace gt4r::sim::ai
