#pragma once

// Ours: when a computer driver stops and what the stop does, from sim::kFuelRulesStrategy on (docs/specs/fuel.md section 4).
// Pure arithmetic on what the race knows at the pit lane's entry; PitStops gathers it and carries the answer out.
// The program's own rule (pit_need: a wheel under the wear limit, or fuel short of the next entry) knows no laps left.

#include "gt4r/base/types.h"

#include <array>
#include <vector>

namespace gt4r::sim::rules {
struct WearRules;
}

namespace gt4r::sim::ai {

// The race's tread wear curve in host floats (rules::WearRules): the grip lost at each knee.
struct WearCurve {
    float least = 0, least_loss = 0; // a new tire's tread (0 or below) and the grip it lacks there
    float knee1 = 0, loss1 = 0, knee2 = 0, loss2 = 0, most = 0, most_loss = 0;
    float grip(float tread) const;
};
WearCurve wear_curve(const rules::WearRules& r);

// A kind of tire a stop may fit, against the kind the race is reckoned on (PitPlanInput::lap_wear, lap_seconds): the share of
// a lap's time it is slower (negative: faster), and how many times as fast it wears.
struct TireChoice {
    int kind = -1;
    float pace = 0, wear = 1;
};
// The grip of a kind (its tires' record) and its wear rate, as the car's own parts have them.
struct TireFigures {
    int kind = -1;
    float grip = 1, wear_rate = 1;
};
// Measured (docs/specs/fuel.md section 4): a lap goes with the grip to the power 0.22, the wear with the record's rate and a
// little slower for more grip.
TireChoice tire_choice(const TireFigures& kind, const TireFigures& reckoned_on);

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
    std::vector<TireChoice> choices; // from kFuelRulesTires on: the kinds a stop may fit, the one fitted first; none: that one again
    bool saving = false; // the driver may lift off to save fuel and tires, where that makes a stop needless
};

struct PitPlan {
    bool stop = false;         // go in at this pass
    bool forced = false;       // the fuel does not reach the next one
    bool fuel = false, tires = false; // what a stop here does
    int kind = -1;             // the kind of tire it fits (-1: the one fitted)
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

// A race from its start, from kFuelRulesTires on: the tires and the fuel to begin with. `race` is reckoned from the grid
// (`passes` the whole laps before the last, `tail` the last; its tread that of new tires); its wear is an estimate, so each kind is judged by races
// of less and of more.
struct StartPlanInput {
    PitPlanInput race;
    bool stops = true;         // the course has a pit lane
    float litre_seconds = 0;   // what a litre carried costs over a lap
    size_t turn = 0;           // kinds as good as each other within the estimate's reach: the cars take them by turns
};
struct StartPlan {
    int kind = -1;      // -1: the kind the race is reckoned on
    int stint = 0;      // the laps to the first stop; 0: none planned
    int fuel_laps = 0;  // the laps to have fuel for, the longest first stint should the tires wear less than reckoned; 0: the whole race
    float spare = 0;    // litres taken beyond the first stint's, for the stop to be no longer than its tires
    float seconds = 0;  // the race's time lost, over laps on the kind reckoned on without loss
};
StartPlan plan_start(const StartPlanInput& in);

} // namespace gt4r::sim::ai
