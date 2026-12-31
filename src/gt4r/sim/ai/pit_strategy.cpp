#include "gt4r/sim/ai/pit_strategy.h"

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
Stint stint(const PitPlanInput& in, std::array<float, 2> tread, float wear_rate = 1.0f) {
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
        const float seconds = laps * in.lap_seconds * wear_time_loss(in.curve.grip(t[0]), in.curve.grip(t[1]));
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

} // namespace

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
    const float room = std::max(in.tank, 1.0f);
    // A stint of k laps from full tanks, to another stop or to the end.
    // The margins are for the way to the next entry and for what is filled in: planned with them, a race would take a stop more
    // than it needs, and what a stint uses over its plan shows in time for one.
    const auto fits = [&](float laps) { return !in.fuel || laps <= 1.0f || in.lap_litres * laps + 1.0f <= room; };
    const auto lasts = [&](float laps, float use = 1.0f) {
        const float need = in.lap_litres * use * laps;
        return !in.fuel || in.litres >= (laps > 1.0f ? std::max(need + 0.5f, in.lap_litres * (kReach + kSpare)) : in.lap_litres * (laps * kReach + kSpare));
    };

    const Stint fresh = stint(in, {in.curve.least, in.curve.least});

    // best[j]: the race's rest from a stop at pass j on, its standing and its way through the lane in it.
    struct Choice {
        float seconds = kNever;
        int next = 0;
    };
    std::vector<Choice> best(size_t(m) + 1);
    const auto after = [&](int j, float have, float lane) {
        Choice c;
        const auto take = [&](float laps, float driven, float rest, int next) {
            if (!fits(laps)) return;
            const float add = in.fuel ? std::clamp(stint_litres(in, laps) - have, 0.0f, missing) : 0.0f;
            const float t = lane + pit_hold_seconds(add, in.fill_rate, in.tires) + driven + rest;
            if (t < c.seconds) c = {t, next};
        };
        take(float(m - j) + in.tail, fresh.end[size_t(m - j)], 0, 0);
        for (int n = j + 1; n <= m; ++n) take(float(n - j), fresh.to[size_t(n - j)], best[size_t(n)].seconds, n - j);
        return c;
    };
    const float lane = std::max(in.lane_seconds, 0.0f);
    // (later stops cost the lane though this one's may be sunk: a car already in it)
    const float later = in.lane_seconds > 0 ? lane : 15.0f;
    for (int j = m; j > 0; --j) best[size_t(j)] = after(j, 0, later);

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
    const Choice in_now = after(0, in.litres, lane);
    float now = in_now.seconds;
    p.tires = in.tires, p.fuel = missing > 0;
    p.stint = in_now.next;
    // .. or for the fuel on the tires it has.
    if (in.tires && missing > 0) {
        const auto keep = [&](float laps, float driven, float rest, int next) {
            if (!fits(laps)) return;
            const float add = std::clamp(stint_litres(in, laps) - in.litres, 0.0f, missing);
            const float t = lane + pit_hold_seconds(std::max(add, 0.1f), in.fill_rate, false) + driven + rest;
            if (t < now) now = t, p.tires = false, p.stint = next;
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

} // namespace gt4r::sim::ai
