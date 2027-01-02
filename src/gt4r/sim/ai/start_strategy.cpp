#include "gt4r/sim/ai/start_strategy.h"

#include "gt4r/sim/ai/course_lines.h"
#include "gt4r/sim/fuel_plan.h"
#include "gt4r/sim/record.h"

#include <algorithm>
#include <cmath>

namespace gt4r::sim::ai {

namespace {

// Measured headless, 50 cars on six courses and three kinds of tire (docs/specs/fuel.md section 4).
float lap_speed(float ps, float kg, float grip) {
    return 33.7f * std::pow(ps / 300.0f, 0.116f) * std::pow(kg / 1200.0f, -0.02f) * std::pow(grip / 1.3f, 0.226f);
}
// The tread worn a metre on each axle's worst wheel: two cars in three are within half as much again.
std::array<float, 2> wear_per_metre(float ps, float kg, const TireFigures& t) {
    return {t.wear_rate * 20.0f * std::pow(ps / 300.0f, -0.157f) * std::pow(kg / 1200.0f, 1.74f) * std::pow(t.grip / 1.3f, -1.08f),
            t.wear_rate * 17.0f * std::pow(ps / 300.0f, 0.75f) * std::pow(kg / 1200.0f, 0.14f) * std::pow(t.grip / 1.3f, -0.93f)};
}
constexpr float kPitSpeed = 80.0f / 3.6f;
constexpr float kLitreWeight = 0.74f, kWeightTime = 0.1f; // a lap's time over the car's weight, both as shares

} // namespace

std::vector<TireFigures> own_tire_kinds(db::SpecDb& db, const Program& program, const FileReader& read, const Equipment& eq, int course_kind, u16 allowed, u16 reach) {
    std::vector<TireFigures> out;
    const std::vector<FittingPart> parts = fitting_parts(read, db, eq.part(Equipment::Car));
    PitTires own = pit_tires(db, program, eq, parts);
    const int least = own.least[0], most = own.most[0];
    if (reach) join_paved(own, parts);
    const int fitted = own.fitted[0];
    if (fitted > 12 || own.fitted[1] != fitted) return out;
    for (int kind = own.least[0]; kind <= int(own.most[0]); ++kind) {
        if ((kind < least || kind > most) && !(reach >> kind & 1)) continue;
        if (kind != fitted && (!(allowed >> kind & 1) || own.part(0, kind) == db::kNoPart || own.part(1, kind) == db::kNoPart)) continue;
        Equipment with = eq;
        PitTires t = own;
        if (kind != fitted && fit_chosen_tires(with, t, u8(kind), u8(kind)) != 3) continue;
        ParamBlock block{};
        change_tire_records(db, program, with, course_kind, block, 3);
        Record r;
        load_params(block, program, r);
        const auto& front = r.x.tires.tire[r.x.tires.tire_index[0][0] % 6];
        const TireFigures f{kind, front.mu[0].host(), front.wear_rate.host()};
        if (kind == fitted) out.insert(out.begin(), f);
        else out.push_back(f);
    }
    if (std::any_of(out.begin(), out.end(), [](const TireFigures& f) { return !(f.grip > 0) || !(f.wear_rate > 0); })) out.clear();
    return out;
}

u16 tire_classes(u16 kinds) {
    u16 out = 0;
    for (const u16 c : {u16(0x0007), u16(0x0038), u16(0x07C0)})
        if (kinds & c) out |= c;
    return out;
}

StartChoice choose_start(db::SpecDb& db, const Program& program, const FileReader& read, Equipment& eq, int tank_litres, size_t turn, const StartRace& race) {
    StartChoice out;
    const auto fit = [&](int kind) {
        const std::vector<FittingPart> parts = fitting_parts(read, db, eq.part(Equipment::Car));
        PitTires t = pit_tires(db, program, eq, parts);
        if (race.reach) join_paved(t, parts);
        if (fit_chosen_tires(eq, t, u8(kind), u8(kind)) == 3) out.kind = kind;
    };
    if (!race.wears && race.reach) {
        const std::vector<TireFigures> kinds = own_tire_kinds(db, program, read, eq, race.course_kind, race.allowed, race.reach);
        const auto best = std::max_element(kinds.begin(), kinds.end(), [](const TireFigures& a, const TireFigures& b) { return a.grip < b.grip; });
        // (within its own class it keeps what the event gave it)
        if (best != kinds.end() && tire_classes(u16(1u << best->kind)) != tire_classes(u16(1u << kinds[0].kind))) fit(best->kind);
        return out;
    }
    if (!race.wears || !(race.lap > 0) || (race.laps <= 0 && race.minutes == 0)) return out;
    const std::vector<TireFigures> kinds = own_tire_kinds(db, program, read, eq, race.course_kind, race.allowed, race.reach);
    if (kinds.empty()) return out;
    Spec spec;
    build_spec(db, program, eq, race.course_kind, spec);
    const float ps = std::max(spec_figures(spec).ps, 20.0f), kg = std::max(float(spec.weight_kg()), 300.0f);
    const float speed = lap_speed(ps, kg, kinds[0].grip);
    StartPlanInput in;
    PitPlanInput& r = in.race;
    const int laps = race.minutes ? std::max(int(std::ceil(float(race.minutes) * 60.0f * speed / race.lap)), 1) : race.laps;
    r.passes = std::clamp(laps - 1, 0, 120), r.tail = 1;
    r.lap_seconds = race.lap / speed;
    in.turn = turn;
    const std::vector<course::AiLinePoint>* stop = race.lines ? &race.lines->lines[CourseLines::kPitStop] : nullptr;
    in.stops = stop && stop->size() >= 4;
    if (in.stops) { // (as PitStops::outlook has it)
        float slow = 0; // (its points from the second to the last but two, one after another)
        for (size_t k = 2; k + 3 <= stop->size(); ++k) slow += std::hypot((*stop)[k].x - (*stop)[k - 1].x, (*stop)[k].y - (*stop)[k - 1].y);
        r.lane_seconds = 11.0f + 0.8f * std::max(slow / kPitSpeed - slow / speed, 0.0f);
    }
    r.tires = true, r.curve = race.curve, r.tread = {race.curve.least, race.curve.least};
    r.lap_wear = wear_per_metre(ps, kg, kinds[0]);
    for (float& w : r.lap_wear) w *= race.wear_rate * race.lap;
    for (const TireFigures& k : kinds) r.choices.push_back(tire_choice(k, kinds[0]));
    r.fill_rate = race.fill_rate;
    const float per_metre = fuel_per_metre_measured(ps, kg, spec.b(0x112), race.fuel_rate);
    r.fuel = race.fuel && tank_litres > 0 && per_metre > 0;
    if (r.fuel) {
        r.tank = float(tank_litres), r.lap_litres = per_metre * race.lap;
        in.litre_seconds = r.lap_seconds * kLitreWeight / kg * kWeightTime;
    }
    const StartPlan plan = plan_start(in);
    out.stint = plan.stint;
    if (plan.kind >= 0 && plan.kind != kinds[0].kind) fit(plan.kind);
    // The load: the first stint and a lap in hand, by the estimate's own margin (session.cpp's start load), and no more than
    // the race takes.
    if (r.fuel && in.stops) {
        const auto load = [&](float n) { return fuel_for((n + 0.5f) * race.lap, per_metre, 1.33f); };
        const float whole = load(float(laps));
        out.litres = int(std::ceil(std::min({plan.fuel_laps ? std::min(load(float(plan.fuel_laps) + 1.0f) + plan.spare, whole) : whole, r.tank})));
    }
    return out;
}

} // namespace gt4r::sim::ai
