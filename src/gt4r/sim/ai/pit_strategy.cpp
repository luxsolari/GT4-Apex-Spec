#include "gt4r/sim/ai/pit_strategy.h"
#include "gt4r/sim/rules_wear.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace gt4r::sim::ai {

namespace {

// Measured headless with gt4tool strategy (docs/specs/fuel.md section 4).
constexpr float kFloor = 0.6f;       // the least grip a racing tire's wear leaves
constexpr float kTireHold = 12.0f;   // a stop with tires (720 steps)
constexpr float kFuelHold = 4.27f;   // a stop for fuel alone, beside its filling (the steps before it and the 90 after)
constexpr float kSlideWear = 6.0f;   // the rear tires' wear over its rate so far, for the grip they are short of 0.95
constexpr float kReach = 1.05f;      // the program's margin on the way to the next entry ..
constexpr float kSpare = 0.25f;      // .. and the laps over it, for the way to the box and a lap in traffic
constexpr float kFill = 1.08f;       // and a stint's on what is put in
constexpr float kWait = 1.5f;        // what a stop now has to gain: a lap later more of the race is known
// A driver that saves (PitStops::kSaveSpeed, kSaveThrottle): its fuel and tire wear over the usual, and the time it loses.
constexpr float kSaveFuel = 0.88f, kSaveWear = 0.85f, kSaveTime = 0.015f;
constexpr float kNever = std::numeric_limits<float>::infinity();

float stint_litres(const PitPlanInput& in, float laps) { return in.lap_litres * (laps * kFill + kSpare) + 1.0f; }

// The seconds lost over a stint's first k laps, k = 0 .. n, then over the race's end after n laps and the tail.
struct Stint {
    std::vector<float> to; // [k]
    std::vector<float> end; // [k]: k laps and the tail
};
Stint stint(const PitPlanInput& in, std::array<float, 2> tread, float wear_rate = 1.0f, float pace = 0.0f) {
    const size_t n = size_t(in.passes) + 1;
    Stint s;
    s.to.assign(n + 1, 0), s.end.assign(n + 1, 0);
    // The loss over `laps` more, a lap at most, by the grip halfway; the tread is moved on.
    const auto run = [&](std::array<float, 2>& t, float laps) {
        if (!in.tires) return 0.0f;
        const auto wear = [&](float part) {
            t[0] += in.lap_wear[0] * wear_rate * part;
            // (sliding rear tires wear faster still)
            t[1] += in.lap_wear[1] * wear_rate * part * (1.0f + kSlideWear * std::max(0.95f - in.curve.grip(t[1]), 0.0f));
        };
        wear(laps * 0.5f);
        const float seconds = laps * in.lap_seconds * (wear_time_loss(in.curve.grip(t[0]), in.curve.grip(t[1])) + pace);
        wear(laps * 0.5f);
        return seconds;
    };
    for (size_t k = 0; k <= n; ++k) {
        if (k > 0) s.to[k] = s.to[k - 1] + run(tread, 1.0f);
        std::array<float, 2> last = tread;
        s.end[k] = s.to[k] + run(last, in.tail);
    }
    return s;
}

// The stops' part of a plan: what the race's rest costs from a stop on.
struct Stops {
    const PitPlanInput& in;
    int m;
    float missing; // the fuel the stops have to bring
    std::vector<TireChoice> kinds;
    std::vector<Stint> fresh; // on new tires of each kind
    struct Choice {
        float seconds = kNever;
        int next = 0, kind = -1;
    };
    std::vector<Choice> best; // [j]: from a stop at pass j on, its standing and its way through the lane in it

    Stops(const PitPlanInput& i, float needed) : in(i), m(std::max(i.passes, 0)), missing(needed), kinds(i.choices) {
        if (kinds.empty() || !in.tires) kinds.assign(1, {});
        for (const TireChoice& k : kinds) fresh.push_back(stint(in, {in.curve.least, in.curve.least}, k.wear, k.pace));
    }
    // A stint of k laps from full tanks, to another stop or to the end.
    // The margins are for the way to the next entry and for what is filled in: planned with them, a race would take a stop more
    // than it needs, and what a stint uses over its plan shows in time for one.
    bool fits(float laps) const { return !in.fuel || laps <= 1.0f || in.lap_litres * laps + 1.0f <= std::max(in.tank, 1.0f); }
    Choice after(int j, float have, float lane) const {
        Choice c;
        for (size_t k = 0; k < kinds.size(); ++k) {
            const auto take = [&](float laps, float driven, float rest, int next) {
                if (!fits(laps)) return;
                const float add = in.fuel ? std::clamp(stint_litres(in, laps) - have, 0.0f, missing) : 0.0f;
                const float t = lane + pit_hold_seconds(add, in.fill_rate, in.tires) + driven + rest;
                if (t < c.seconds) c = {t, next, kinds[k].kind};
            };
            take(float(m - j) + in.tail, fresh[k].end[size_t(m - j)], 0, 0);
            for (int n = j + 1; n <= m; ++n) take(float(n - j), fresh[k].to[size_t(n - j)], best[size_t(n)].seconds, n - j);
        }
        return c;
    }
    void solve(float lane) {
        best.assign(size_t(m) + 1, {});
        for (int j = m; j > 0; --j) best[size_t(j)] = after(j, 0, lane);
    }
};

} // namespace

WearCurve wear_curve(const rules::WearRules& r) {
    return {r.tread_neg.host(), r.tread_neg_loss.host(), r.tread_knee1.host(), r.tread_loss1.host(),
            r.tread_knee2.host(), r.tread_loss2.host(), r.tread_max.host(), r.tread_max_loss.host()};
}

TireChoice tire_choice(const TireFigures& k, const TireFigures& on) {
    TireChoice c;
    c.kind = k.kind;
    if (k.kind == on.kind || !(k.grip > 0) || !(on.grip > 0) || !(on.wear_rate > 0)) return c;
    c.pace = std::pow(on.grip / k.grip, 0.22f) - 1.0f;
    c.wear = k.wear_rate / on.wear_rate * std::pow(on.grip / k.grip, 1.1f);
    return c;
}

float WearCurve::grip(float t) const {
    float loss;
    if (t < 0) loss = least < 0 ? least_loss * std::min(t / least, 1.0f) : 0.0f;
    else if (t < knee1) loss = loss1 * t / knee1;
    else if (t < knee2) loss = loss1 + (loss2 - loss1) * (t - knee1) / (knee2 - knee1);
    else if (t < most) loss = loss2 + (most_loss - loss2) * (t - knee2) / (most - knee2);
    else loss = most_loss;
    return std::max(1.0f - loss, kFloor);
}

float wear_time_loss(float front, float rear) {
    const float f = 1 - front, r = 1 - rear;
    return std::min(f * f + 0.6f * r * r + 3.0f * std::max(front - rear - 0.1f, 0.0f), 1.1f);
}

float pit_hold_seconds(float litres, float fill_rate, bool tires) {
    const float fuel = litres > 0 && fill_rate > 0 ? kFuelHold + litres / fill_rate : 0.0f;
    return tires ? std::max(kTireHold, fuel) : fuel;
}

PitPlan plan_pit_stop(const PitPlanInput& in) {
    const int m = std::max(in.passes, 0);
    const float race = in.fuel ? stint_litres(in, float(m) + in.tail) : 0.0f;
    const float missing = std::max(race - in.litres, 0.0f); // the fuel the stops have to bring
    const auto lasts = [&](float laps, float use = 1.0f) {
        const float need = in.lap_litres * use * laps;
        return !in.fuel || in.litres >= (laps > 1.0f ? std::max(need + 0.5f, in.lap_litres * (kReach + kSpare)) : in.lap_litres * (laps * kReach + kSpare));
    };

    Stops stops(in, missing);
    const float lane = std::max(in.lane_seconds, 0.0f);
    // (later stops cost the lane though this one's may be sunk: a car already in it)
    const float later = in.lane_seconds > 0 ? lane : 15.0f;
    stops.solve(later);
    const auto& best = stops.best;

    const Stint worn = stint(in, in.tread);
    // On past this entry: to the end, or to a stop at a later pass.
    float on = lasts(float(m) + in.tail) ? worn.end[size_t(m)] : kNever;
    PitPlan p;
    for (int n = 1; n <= m && lasts(float(n)); ++n)
        if (const float t = worn.to[size_t(n)] + best[size_t(n)].seconds; t < on) on = t, p.wait = n;
    // .. or to the end by saving, where the plan has a stop.
    if (in.saving && (p.wait > 0 || on == kNever) && lasts(float(m) + in.tail, kSaveFuel)) {
        const float t = stint(in, in.tread, kSaveWear).end[size_t(m)] + (float(m) + in.tail) * in.lap_seconds * kSaveTime;
        if (t < on) on = t, p.wait = 0, p.save = true;
    }

    // In here: with tires (or, in a race without wear, for the fuel alone) ..
    const Stops::Choice in_now = stops.after(0, in.litres, lane);
    float now = in_now.seconds;
    p.tires = in.tires, p.fuel = missing > 0;
    p.stint = in_now.next, p.kind = in_now.kind;
    // .. or for the fuel on the tires it has.
    if (in.tires && missing > 0) {
        const auto keep = [&](float laps, float driven, float rest, int next) {
            if (!stops.fits(laps)) return;
            const float add = std::clamp(stint_litres(in, laps) - in.litres, 0.0f, missing);
            const float t = lane + pit_hold_seconds(std::max(add, 0.1f), in.fill_rate, false) + driven + rest;
            if (t < now) now = t, p.tires = false, p.kind = -1, p.stint = next;
        };
        keep(float(m) + in.tail, worn.end[size_t(m)], 0, 0);
        for (int n = 1; n <= m; ++n) keep(float(n), worn.to[size_t(n)], best[size_t(n)].seconds, n);
    }
    p.forced = on == kNever;
    p.loss = p.forced ? -kNever : now - on;
    p.stop = p.forced || (now != kNever && p.loss < -kWait && (p.tires || p.fuel));
    p.seconds = p.stop ? now : on;
    if (p.stop) p.save = false;
    return p;
}

float pit_fill_litres(const PitPlanInput& in, const PitPlan& plan) {
    const float race = stint_litres(in, float(std::max(in.passes, 0)) + in.tail);
    if (plan.stint == 0) return std::min(race, in.tank);
    const float free = plan.tires ? in.litres + std::max(kTireHold - kFuelHold, 0.0f) * in.fill_rate : 0.0f;
    return std::min({std::max(stint_litres(in, float(plan.stint) + 1.0f), free), race, in.tank});
}

StartPlan plan_start(const StartPlanInput& in) {
    const int m = std::max(in.race.passes, 0);
    const float free = std::max(kTireHold - kFuelHold, 0.0f) * in.race.fill_rate; // (what goes in while the tires are changed)
    // The best race from the start on tires of `k`, its wear `factor` times the estimate.
    const auto race_on = [&](const TireChoice& k, const Stops& stops) {
        StartPlan p;
        p.kind = k.kind, p.seconds = kNever;
        const Stint first = stint(stops.in, {stops.in.curve.least, stops.in.curve.least}, k.wear, k.pace);
        const auto carried = [&](float laps) { return stops.in.fuel ? in.litre_seconds * stops.in.lap_litres * laps * laps * 0.5f : 0.0f; };
        const float all = float(m) + stops.in.tail;
        if (!in.stops || stops.fits(all)) p.seconds = first.end[size_t(m)] + carried(all);
        for (int n = 1; in.stops && n <= m && stops.fits(float(n)); ++n) {
            // (its next stint's fuel taken along, as far as the stop's tires leave no time for it)
            const float room = stops.in.fuel ? std::max(stops.in.tank - stint_litres(stops.in, float(n)), 0.0f) : 0.0f;
            const float rest = stops.in.fuel ? std::max(stint_litres(stops.in, all - float(n)) - free, 0.0f) : 0.0f;
            for (const float part : {0.0f, 0.5f, 1.0f}) {
                const float spare = std::min(room, rest) * part;
                if (part > 0 && spare <= 0) break;
                const float t = first.to[size_t(n)] + carried(float(n)) + in.litre_seconds * spare * float(n) + stops.after(n, spare, stops.in.lane_seconds).seconds;
                if (t < p.seconds) p.seconds = t, p.stint = n, p.spare = spare;
            }
        }
        return p;
    };
    std::vector<TireChoice> kinds = in.race.choices;
    if (kinds.empty() || !in.race.tires) kinds.assign(1, {});
    std::vector<StartPlan> plans(kinds.size());
    constexpr std::array<float, 3> kFactors{1.0f, 0.7f, 1.45f};
    for (const float factor : kFactors) {
        if (factor != 1.0f && !in.race.tires) break;
        PitPlanInput race = in.race;
        for (float& w : race.lap_wear) w *= factor;
        Stops stops(race, race.fuel ? stint_litres(race, float(m) + race.tail) : 0.0f);
        stops.solve(race.lane_seconds);
        for (size_t k = 0; k < kinds.size(); ++k) {
            const StartPlan p = race_on(kinds[k], stops);
            if (factor == 1.0f) {
                plans[k] = p, plans[k].fuel_laps = p.stint; // (its stint and fuel by the estimate itself)
                continue;
            }
            // (a load for less than the tires last would force a stop they do not need)
            plans[k].seconds += p.seconds;
            plans[k].fuel_laps = plans[k].fuel_laps && p.stint ? std::max(plans[k].fuel_laps, p.stint) : 0;
        }
    }
    float best = kNever;
    for (StartPlan& p : plans) {
        if (in.race.tires) p.seconds /= float(kFactors.size());
        best = std::min(best, p.seconds);
    }
    if (best == kNever) return {}; // (no way to the end is known: as it is)
    const float reach = 1.0f + 0.001f * (float(m) + in.race.tail) * in.race.lap_seconds;
    std::vector<StartPlan> good;
    for (const StartPlan& p : plans)
        if (p.seconds <= best + reach) good.push_back(p);
    return good[in.turn % good.size()];
}

} // namespace gt4r::sim::ai
