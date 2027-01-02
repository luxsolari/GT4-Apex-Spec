#pragma once

// Ours, from sim::kFuelRulesTires on (docs/specs/fuel.md section 4): the tires and the fuel a computer driver starts a race
// on, of its own choosing (plan_start, pit_strategy.h). Worked out from the car's parts and the race's rules alone, before the
// session is built; what it answers goes into the entry, and so into the race's record.

#include "gt4r/formats/course/ai_line.h"
#include "gt4r/sim/ai/pit_strategy.h"
#include "gt4r/sim/pit_tires.h"

#include <vector>

namespace gt4r::sim::ai {

// The kinds a computer driver may run: those of the class it has on (road, sports, racing; as the program's pit offers them)
// that `allowed` lets on and the car has parts of for both axles, with their grip and wear. The kind fitted comes first. Empty
// for a car on two kinds. `reach`: kinds of the other paved classes it may have as well (the classes the player's car can run;
// 0: its own class alone).
std::vector<TireFigures> own_tire_kinds(db::SpecDb& db, const Program& program, const FileReader& read, const Equipment& eq, int course_kind, u16 allowed, u16 reach = 0);

// The whole classes (road, sports, racing) of the paved kinds in `kinds`.
u16 tire_classes(u16 kinds);

struct StartRace {
    int laps = 0;
    u32 minutes = 0;              // a time limit
    float lap = 0;                // metres
    const course::AiData* lines = nullptr; // the course's: its pit stop line, if it has one
    WearCurve curve;
    bool wears = false;           // the race wears tires ..
    float wear_rate = 1;          // .. by this much (the consumption rate)
    bool fuel = false;            // it counts fuel ..
    float fuel_rate = 1;          // .. by this much
    float fill_rate = 2;          // litres a second at a stop
    int course_kind = 0;
    u16 allowed = 0x1FFF;         // allowed_tires
    u16 reach = 0;                // own_tire_kinds'; with it a race that wears no tires is run on the kind with the most grip
};

struct StartChoice {
    int kind = -1;    // the tires put on the equipment (-1: as they were)
    int litres = 0;   // the fuel to start with (0: none counted, or nothing planned)
    int stint = 0;    // the laps to the first stop planned; 0: none
};
// `turn`: the car's number (StartPlanInput::turn).
StartChoice choose_start(db::SpecDb& db, const Program& program, const FileReader& read, Equipment& eq, int tank_litres, size_t turn, const StartRace& race);

} // namespace gt4r::sim::ai
