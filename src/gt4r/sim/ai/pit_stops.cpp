#include "gt4r/sim/ai/pit_stops.h"
#include "gt4r/sim/fuel_plan.h"

#include "gt4r/sim/session.h"

#include <algorithm>
#include <cmath>

namespace gt4r::sim::ai {

PitHooks session_pit_hooks(Session& session) {
    PitHooks h;
    Session* s = &session;
    // 0x354E38: the fuel counted when the tank (car +0x5D0 = F +0x4CC) is above 0.
    h.fuel_on = [s](size_t i) { return s->tank(i) > 0.0f; };
    h.fuel = [s](size_t i) { return F(s->fuel(i)); };
    h.tank = [s](size_t i) { return F(s->tank(i)); };
    h.fuel_distance = [s](size_t i) { return F(s->fuel_distance(i)); };
    h.fuel_used = [s](size_t i) { return F(s->fuel_used(i)); };
    h.set_fuel = [s](size_t i, F f) { s->set_fuel(i, f); };
    // The wear rules: the switch (+0x68) and the limit (+0x20); each wheel's wear grip (+0x50) and tread (+0xAC).
    h.wear_on = [s] { return s->wear_rules().raw[0x68] != 0; };
    h.wear_limit = [s] {
        const auto& r = s->wear_rules().raw;
        return F::raw(u32(r[0x20]) | (u32(r[0x21]) << 8) | (u32(r[0x22]) << 16) | (u32(r[0x23]) << 24));
    };
    h.wear_grip = [s](size_t i) {
        std::vector<F> v;
        for (int w = 0; w < 4; ++w) v.push_back(F(s->wear_grip(i, w)));
        return v;
    };
    h.tread = [s](size_t i) {
        std::vector<F> v;
        for (int w = 0; w < 4; ++w) v.push_back(F(s->tread(i, w)));
        return v;
    };
    h.wear_curve = [s] {
        return sim::ai::wear_curve(s->wear_rules());
    };
    h.new_tire = [s](size_t i, int w) { s->new_tire(i, w); };
    // 0x35B060 → 0x363560: the car's standing state where it is; at the next step its box's heading.
    h.place_in_box = [s](size_t i, F heading) { s->stop_in_box(i, heading); };
    h.face_box = [s](size_t i, F heading) { s->face(i, heading); };
    h.hold = [s](size_t i, u16 steps) { s->set_pit_hold(i, steps); };
    h.start_hold = [s](size_t i) { return s->start_hold_of(i); };
    h.flags = [s](size_t i, u8 flags) { s->set_pit_flags(i, flags); };
    h.mark = [s](size_t i) { return s->pit_mark(i); };
    h.set_mark = [s](size_t i, u8 v) { s->set_pit_mark(i, v); };
    return h;
}

PitStops::PitStops(const Field& field, const Program& program, size_t cars, PitHooks hooks, PitRace race)
    : flow_(program), hooks_(std::move(hooks)), race_(race), cars_(cars), work_(cars), last_d_(cars), last_lap_(cars, 0), stops_(cars, 0), lap_state_(cars, 0), records_(cars), default_choice_(cars, false), pending_(cars), took_default_(cars, false), recorded_(cars, false) {
    if (program.known()) race_.refuel_rate = program.b(0x620E25);
    japan_ = program.known() && program.release() == Release::Japan;
    online_test_ = program.known() && program.release() == Release::OnlineTest;
    for (const LinePoint& p : field.lines().line(CourseLines::kPitStop)) line_.dist.push_back(F(p.dist)), line_.heading.push_back(F(p.heading));
    // A car's box (0x363B10 by 0x46BDA0): the stop line's point 8 less its place on the grid (none without the line).
    for (size_t i = 0; i < cars; ++i) cars_[i].box = line_.dist.empty() ? 0 : gt3r::s8(field.lines().box_for_place(i < race_.box_places.size() ? race_.box_places[i] : int(i)));
    // (an online race's cars keep theirs: every machine has to name the same box)
    boxes_ = field.lines().pit_boxes();
    traffic_ = (cars > 6 || field.lines().close_boxes()) && race_.box_places.empty() && boxes_ > 1;
    // (a pit start's hold, F +0x4BA = 120 from the set-up 0x363B10: counted down by the stop's routine 0x35C0B8 as any hold)
    if (hooks_.start_hold)
        for (size_t i = 0; i < cars; ++i) cars_[i].hold = hooks_.start_hold(i);
}

HoldEvents PitStops::hold_step(size_t i) {
    PitCar& c = cars_[i];
    StopWork& w = work_[i];
    const std::vector<gt3r::s8> axle(axle_);
    const u16 chosen = rate_.steps(0x285, 0x21A), end = rate_.steps(0x5A, 0x4B);
    if (!w.on && c.hold >= chosen && !(c.service & 0x10) && (c.service & 0x1C0)) { // (not while the player chooses)
        if (w.seed && race_.crews) w = draw_stop(w.seed, c.service & 0x40, c.service & 0x80, c.service & 0x100, rate_.fifty() ? 50 : 60, race_.force_mishap);
        else w = {};
        w.seed = 0, w.on = true;
    }
    if (w.on && w.stood < 0xFFFE) ++w.stood;
    if (w.on && w.at && w.wait && c.hold == w.at && !(c.hold == end && (c.service & 0x100))) {
        --w.wait;
        return {};
    }
    // The crew's own speed between the tires' fitting and the last second and a half: a step gained or lost now and then.
    if (w.on && w.pace && c.hold < chosen - 2 && c.hold > end + 4) {
        w.carry = u16(w.carry + std::abs(int(w.pace)));
        if (w.carry >= 1000) {
            w.carry = u16(w.carry - 1000);
            if (w.pace < 0) return {};
            if (c.hold - 1 != w.at) --c.hold;
        }
    }
    HoldEvents e = pit_hold_step(c, axle);
    return e;
}

void PitStops::before(const Field& field, std::span<race::CarInput> inputs) {
    const StepRate::Scope at_rate(rate_);
    for (size_t i = 0; i < cars_.size() && i < inputs.size(); ++i) {
        PitCar& c = cars_[i];
        HoldEvents e;
        const u16 svc = c.service;
        const u8 chose_f = c.tire_front, chose_r = c.tire_rear;
        const bool held = c.hold != 0;
        // The stop's own timing (0x35C0B8, phase 4, while the hold counter runs): the counter, the tires.
        const bool waits = traffic_ && c.hold == 2 && field.control(i) == 2 && !lane_clear(i, field);
        if (held && !waits) e = hold_step(i);
        else if (held && work_[i].on && work_[i].stood < 0xFFFE) ++work_[i].stood;
        if (c.hold == 0 && work_[i].on) work_[i].on = false, work_[i].wait = 0, work_[i].since = 0;
        else if (!work_[i].on && work_[i].since < StopWork::kLong) ++work_[i].since;
        if (hooks_.hold) hooks_.hold(i, c.hold); // (the session holds the car while the counter runs)
        // The input phase after it (0x349FD0 → 0x35BFE8): the choice made for a B-spec car whose wait ran out (0x35BF08), or
        // the player's from the pit menu (choose()).
        // (A car by a recording: the record has the choice, the one made by the wait too: the mail is not looked at.)
        took_default_[i] = e.default_choice && !recorded_[i];
        if (took_default_[i]) default_choice_[i] = true;
        if (default_choice_[i]) {
            default_choice_[i] = false;
            const Choice ch = pending_[i].value_or(Choice{1, 0xFE, 0xFE, 0xFE});
            pit_choice(c, ch.command, ch.front, ch.rear, ch.fuel);
            pending_[i].reset();
        }
        if (!held) continue;
        // At 645 with tires served: the stop's record takes the tires fitted (0xFE: the car's own kind again; a choice the
        // kind chosen).
        if (c.hold == rate_.steps(0x285, 0x21A) && (svc & 0xC0)) {
            const std::pair<int, int> own = hooks_.tires ? hooks_.tires(i) : std::pair<int, int>{-1, -1};
            StopRecord& r = records_[i][0];
            // (ours: a computer driver's too, which chooses none, 0xFF; its strategy reads there when it last had new tires)
            const bool own_again = race_.strategy && field.control(i) == 2;
            if (chose_f == 0xFE || (own_again && chose_f == 0xFF && (svc & 0x40))) r.front = own.first;
            if (chose_r == 0xFE || (own_again && chose_r == 0xFF && (svc & 0x80))) r.rear = own.second;
            if (e.chosen_tires && hooks_.change_tires) { // (the chosen kinds the pit has a part for: fitted and recorded)
                hooks_.change_tires(i, chose_f, chose_r, u8((svc & 0x40 ? 1 : 0) | (svc & 0x80 ? 2 : 0)));
                const std::pair<int, int> now = hooks_.tires ? hooks_.tires(i) : std::pair<int, int>{chose_f, chose_r};
                if (chose_f < 0xFE && now.first == chose_f) r.front = chose_f;
                if (chose_r < 0xFE && now.second == chose_r) r.rear = chose_r;
            } else {
                if (chose_f < 0xFE && e.chosen_tires) r.front = chose_f;
                if (chose_r < 0xFE && e.chosen_tires) r.rear = chose_r;
            }
        }
        if (e.chosen_params && hooks_.retune_tires) hooks_.retune_tires(i, u8((svc & 0x40 ? 1 : 0) | (svc & 0x80 ? 2 : 0)));
        for (int w : e.new_tires)
            if (hooks_.new_tire) hooks_.new_tire(i, w);
        // Standing in the box: the hold counter keeps the car (the preparation's hold, 0x35C0B8 / 0x357700).
        if (hooks_.hold) continue;
        race::CarInput& in = inputs[i];
        in.throttle = 0, in.brake = 1, in.steer_angle = 0;
    }
}

float PitStops::waits_at() const { return std::max(line_.box_dist(kLast).host() - 45.0f, line_.marker(1).host() + 10.0f); }

bool PitStops::box_taken(size_t car, int box, const Field& field) const {
    for (size_t j = 0; j < cars_.size(); ++j) {
        if (j == car || cars_[j].box != box) continue;
        const int kind = field.kind(j);
        if (field.control(j) != 2) return true; // (the player's is his alone)
        if (kind == 3 || (kind == 2 && cars_[j].service)) return true;
        if (kind == 4 && field.pit_distance(j) < line_.box_dist(box).host() + 8.0f) return true;
    }
    return false;
}

F PitStops::joins(size_t car, const Field& field) const {
    const F usual = PitInputs{}.join;
    const int box = cars_[car].box;
    if (!traffic_ || box <= kLast || !box_taken(car, box - 1, field)) return usual;
    // (a lane's width beside that car it is well clear of it turning in from just behind it)
    if (race_.parking) return F(std::clamp((line_.box_dist(box) - line_.box_dist(box - 1)).host() + 2.0f, 9.0f, usual.host()));
    const float past = (line_.box_dist(box) - line_.box_dist(box - 1)).host() - 4.0f; // (its nose at the other car's)
    return past < usual.host() ? F(std::max(past, 9.0f)) : usual;
}

void PitStops::take_box(size_t car, const Field& field) {
    PitCar& c = cars_[car];
    const float d = field.pit_distance(car);
    if (c.box >= 0 || d < line_.marker(1).host()) return; // (its service is decided there)
    if (!c.service) {
        c.box = gt3r::s8(field.lines().box_for_place(int(car))); // (none: driving through)
        return;
    }
    if (d < waits_at() - 120.0f) return;
    for (size_t j = 0; j < cars_.size(); ++j)
        if (j != car && cars_[j].box < 0 && field.kind(j) == 2 && field.pit_distance(j) > d) return; // (the first in the queue first)
    // The farthest free one whose neighbour before it is free too, else the farthest free.
    int pick = -1;
    for (int box = kLast; box < kLast + boxes_; ++box) {
        if (box_taken(car, box, field)) continue;
        const bool open = box == kLast || !box_taken(car, box - 1, field);
        const bool best_open = pick >= 0 && (pick == kLast || !box_taken(car, pick - 1, field));
        if (pick < 0 || open || !best_open) pick = box;
    }
    if (pick >= 0) c.box = gt3r::s8(pick);
}

bool PitStops::lane_clear(size_t car, const Field& field) const {
    const float own = field.pit_distance(car);
    for (size_t j = 0; j < cars_.size(); ++j) {
        if (j == car || field.kind(j) < 2 || field.kind(j) > 4) continue;
        const float behind = own - field.pit_distance(j);
        // One at the boxes just ahead, turning in or about to leave, goes first; then one that has just left.
        if (field.kind(j) != 2 && behind < 0 && behind > -18.0f && cars_[j].hold <= 2) return false;
        // (one on its way past this box to its own, which it starts for early, or just let go from one before)
        if (race_.parking && field.kind(j) == 3 && cars_[j].hold == 0 && cars_[j].box >= 0 && behind > -8.0f && behind < 60.0f &&
            (cars_[j].box > cars_[car].box || field.pit_distance(j) > line_.box_dist(cars_[j].box).host() - 0.2f))
            return false;
        if (field.kind(j) == 3) continue;
        // (one that left its box and stands behind this one waits for it in turn)
        if (field.kind(j) == 4 && behind > 0 && cars_[j].box >= 0 && field.pit_distance(j) > line_.box_dist(cars_[j].box).host() + 2.0f && field.stands(j)) continue;
        if (behind > -8.0f && behind < 60.0f && !(cars_[j].box < 0 && field.kind(j) == 2 && behind > 20.0f)) return false;
    }
    return true;
}

bool PitStops::lane_full(size_t car, const Field& field) const {
    int in = 0, boxes = boxes_;
    for (size_t j = 0; j < cars_.size(); ++j) {
        if (field.control(j) != 2) {
            --boxes;
            continue;
        }
        in += j != car && ((cars_[j].flags & 8) || field.kind(j) == 2 || field.kind(j) == 3);
    }
    return in >= boxes;
}

std::optional<PitPlanInput> PitStops::outlook(size_t i, const Session& session, const Field& field, const PitNeed& need, bool in_lane) const {
    const float L = field.lines().lap(), d = need.d.host(), driven = session.distance_total(i), seconds = float(session.time());
    const int crossings = session.crossings(i);
    if (line_.dist.size() < 4 || !(L > 0) || driven < 500.0f || seconds <= 0) return std::nullopt;
    const float speed = driven / seconds;
    const float left = fuel_distance_left(race_.laps, race_.limit_minutes, crossings, d, L, seconds, speed);
    if (left < 0) return std::nullopt;
    PitPlanInput in;
    in.tail = 1.0f - std::fmod(line_.marker(0).host(), L) / L;
    // (from the lane too, up to its boxes: over half a lap past the entry it would be the next pass's)
    // An endurance race is planned some way ahead only: the work grows with the square of it.
    in.passes = std::clamp(int(std::floor(left / L - in.tail + 0.6f)), 0, 120);
    in.lap_seconds = L / speed;
    // The lane: slowing, turning in and out, and its stretch at the pit speed over the same at the race's.
    const float slow = std::max(line_.marker(-3).host() - line_.marker(1).host(), 0.0f), limit = std::max(field.params(i).pit_speed.host(), 5.0f);
    in.lane_seconds = in_lane ? 0.0f : 11.0f + 0.8f * std::max(slow / limit - slow / speed, 0.0f);
    in.fill_rate = float(race_.refuel_rate) * 0.1f;
    if (need.fuel_on && hooks_.tank && need.fuel_distance.host() > 500.0f && need.fuel_used.host() > 0) {
        in.fuel = true, in.litres = need.fuel.host(), in.tank = hooks_.tank(i).host();
        in.lap_litres = need.fuel_used.host() / need.fuel_distance.host() * L;
    }
    // The tires: each axle's worst wheel, and its wear a lap since they were fitted.
    if (need.wear_on && hooks_.wear_curve && need.burst.size() >= axle_.size()) {
        in.curve = hooks_.wear_curve();
        in.tread = {in.curve.least, in.curve.least};
        for (size_t w = 0; w < axle_.size(); ++w) {
            float& t = in.tread[axle_[w] < 0 ? 1 : 0];
            t = std::max(t, need.burst[w].host());
        }
        float since = driven;
        for (int k = 0; k < std::min(stops_[i], int(records_[i].size())); ++k) {
            const StopRecord& r = records_[i][size_t(k)];
            if (r.front < 0 && r.rear < 0) continue;
            since = float(crossings - r.lap) * L + d - std::fmod(line_.marker(1).host(), L);
            break;
        }
        if (since > 0.4f * L) {
            in.tires = true;
            if (race_.own_tires && hooks_.own_kinds && hooks_.tires) {
                const std::vector<TireFigures>& kinds = hooks_.own_kinds(i);
                const std::pair<int, int> on = hooks_.tires(i);
                const auto fitted = std::find_if(kinds.begin(), kinds.end(), [&](const TireFigures& k) { return k.kind == on.first && k.kind == on.second; });
                if (fitted != kinds.end()) {
                    in.choices.push_back(tire_choice(*fitted, *fitted));
                    for (const TireFigures& k : kinds)
                        if (k.kind != fitted->kind) in.choices.push_back(tire_choice(k, *fitted));
                }
            }
            for (size_t a = 0; a < 2; ++a) in.lap_wear[a] = std::max(in.tread[a] - in.curve.least, 0.0f) / since * L;
        }
    }
    return in;
}

u16 PitStops::planned_service(PitCar& c, const PitPlanInput& in) const {
    const PitPlan p = plan_pit_stop(in);
    u16 service = u16((p.tires ? 0xC0 : 0) | (p.fuel ? 0x100 : 0));
    if (c.x64C == kStrayed && !p.stop) return 0;
    if (!service) service = 0xC0; // (asked in with nothing to gain, by an event's own plan: the program's tires)
    // (the kind chosen for the stop, as the pit menu's: taken at its 645th step)
    c.tire_front = c.tire_rear = 0xFF;
    if (p.tires && p.kind >= 0 && p.kind != in.choices.front().kind) c.tire_front = c.tire_rear = u8(p.kind);
    c.x64C = p.fuel ? s16(std::clamp(pit_fill_litres(in, p) * 100.0f, 0.0f, 32000.0f)) : s16(0);
    return service;
}

void PitStops::restore_tires() {
    if (!hooks_.set_tires) return;
    for (size_t i = 0; i < cars_.size(); ++i) {
        std::pair<int, int> on{-1, -1};
        for (const StopRecord& r : records_[i]) { // (newest first)
            if (on.first < 0) on.first = r.front;
            if (on.second < 0) on.second = r.rear;
        }
        hooks_.set_tires(i, on.first, on.second);
    }
}

bool PitStops::in_stretch(size_t car, float lap) const {
    if (car >= last_d_.size() || line_.dist.empty()) return false;
    const F L(lap);
    F d = last_d_[car];
    if (d < L * F(0.5f)) d = d + L;
    return !(d < line_.marker(1)) && !(line_.marker(-1) < d);
}

void PitStops::tell_drivers(Field& field) const {
    if (race_.soft_stop)
        for (size_t i = 0; i < cars_.size(); ++i) {
            const PitCar& c = cars_[i];
            field.set_pit_box(i, (field.kind(i) == 3 || (race_.parking && field.kind(i) == 2)) && c.hold == 0 && c.service ? int(c.box) : -1, race_.parking);
        }
    if (traffic_)
        for (size_t i = 0; i < cars_.size(); ++i) {
            const PitCar& c = cars_[i];
            if (c.box < 0) {
                field.set_pit_traffic(i, true, waits_at());
                continue;
            }
            const F join = joins(i, field); // (slow enough to turn in where there is less room for it)
            const bool late = join < PitInputs{}.join && c.service;
            field.set_pit_traffic(i, true, late ? (line_.box_dist(c.box) - join).host() : 0.0f, race_.parking ? 5.0f : 6.0f);
        }
    if (!race_.strategy) return;
    for (size_t i = 0; i < cars_.size(); ++i) {
        const bool save = cars_[i].x64C == kSaving && field.control(i) == 2;
        field.set_saving(i, save ? kSaveSpeed : 100, save ? kSaveThrottle : 100);
    }
}

void PitStops::after(const Session& session, Field& field) {
    const StepRate::Scope at_rate(rate_);
    const F L(field.lines().lap());
    for (size_t i = 0; i < cars_.size() && i < session.cars().size(); ++i) {
        if (session.posed(i)) continue; // (an online race's other cars: their owners' machines run their stops)
        PitCar& c = cars_[i];
        PitFlow::count_down(c); // (the car's phase 4, before the pass)
        const race::CarState& st = session.cars()[i];
        const F d(st.course_v);
        const int crossings = session.crossings(i); // (F +0x4AC)
        const int control = std::max(field.control(i), 0);
        // 0x343C20 (the race clock in ms: the session's steps; the car's laps as the race flow counts them).
        LapStateInputs ls;
        ls.back = session.back_crossings(i); // (F +0x4B0)
        ls.clock_ms = u32(session.time() * 1000.0);
        ls.limit_minutes = race_.limit_minutes, ls.laps = race_.laps, ls.lap = crossings, ls.d = d, ls.lap_length = L, ls.japan = japan_;
        const int lap_state = lap_state_[i] = sim::ai::lap_state(ls);
        // The wear and fuel phase's request (0x353218).
        PitNeed need;
        need.allowed = race_.pits;
        need.fuel_on = hooks_.fuel_on && hooks_.fuel_on(i);
        if (need.fuel_on) {
            need.fuel = hooks_.fuel(i), need.fuel_distance = hooks_.fuel_distance(i), need.fuel_used = hooks_.fuel_used(i);
        }
        need.d = d, need.lap = L, need.pit_marker = line_.marker(1);
        need.wear_on = hooks_.wear_on && hooks_.wear_on();
        if (need.wear_on) {
            need.wear_limit = hooks_.wear_limit ? hooks_.wear_limit() : F();
            need.wear = hooks_.wear_grip ? hooks_.wear_grip(i) : std::vector<F>{};
            need.burst = hooks_.tread ? hooks_.tread(i) : std::vector<F>{};
        }
        need.lap_state = lap_state, need.control = gt3r::s8(control);
        // (ours: a computer driver's race left, and the litres it takes from a metre driven so far; negative: unknown)
        float left = -1.0f, per_metre = 0.0f;
        if (race_.plan_fuel && control == 2 && need.fuel_on) {
            const float driven = need.fuel_distance.host(), burnt = need.fuel_used.host();
            const float seconds = float(session.time());
            if (driven > 500.0f && burnt > 0.0f && seconds > 0.0f) {
                per_metre = burnt / driven;
                left = fuel_distance_left(race_.laps, race_.limit_minutes, crossings, d.host(), L.host(), seconds, driven / seconds);
                if (left >= 0) need.left = F(std::max(left, 1.0f));
            }
        }
        // (SCPS-17001 v1.05's request 0x34D930: none once the race's time limit has passed, or with the race's laps crossed
        // (its crossings less its backward ones, which ours does not keep here: 0); a B-spec car's request takes the stop too)
        if (japan_) need.lap_state = (ls.limit_minutes != 0 && ls.clock_ms >= ls.limit_minutes * 60000u) || (ls.laps != 0 && crossings >= ls.laps) ? 1 : 0;
        const bool strategy = race_.strategy && control == 2 && line_.dist.size() >= 4;
        const auto over = [&](F at, F from) { // (as the pass takes the lane's places: past the half lap on, over the line)
            const F half = L * F(0.5f);
            const F to = d < half ? d + L : d, was = from < half ? from + L : from;
            return was < at && at <= to;
        };
        if (strategy) {
            PitCar worn = c; // (the program's mark for the driver, a tire past the limit; not its request)
            pit_need(worn, need);
            c.tire_out = worn.tire_out;
            // Ours: weighed once a lap, just ahead of the entry.
            if (race_.pits && !(c.flags & 8) && c.x4B2 == 0 && need.lap_state == 0 && crossings > 0 && over(line_.marker(0) - F(40.0f), last_d_[i]))
                if (std::optional<PitPlanInput> o = outlook(i, session, field, need, false)) {
                    c.x64C = 0;
                    o->saving = race_.saving;
                    const PitPlan plan = plan_pit_stop(*o);
                    // (ours too: a lap later where the lane has no box left and the car can wait)
                    if (plan.stop && !(traffic_ && !plan.forced && !c.tire_out && lane_full(i, field))) c.flags |= 0xC;
                    else if (plan.save) c.x64C = kSaving;
                }
        } else {
            pit_need(c, need);
        }
        // The pass (0x359008 → 0x35B060).
        PitInputs in;
        in.d = d, in.d_prev = last_d_[i], in.lap = L;
        in.japan = japan_, in.mode = race_.mode;
        in.speed = session.record(i).speed;
        in.side_speed = session.record(i).lat_speed;
        in.control = gt3r::s8(control), in.kind = u8(field.kind(i)), in.index = int(i);
        in.lap_state = lap_state;
        in.join = joins(i, field);
        // (the car before its box left as this one was past the usual place: it turns in from where it is, not never)
        if (traffic_ && field.kind(i) == 2 && c.box >= kLast && c.service) {
            const F half = L * F(0.5f), from = last_d_[i] < half ? last_d_[i] + L : last_d_[i];
            const float ahead = (line_.box_dist(c.box) - from).host() - 0.01f;
            if (ahead < in.join.host() && ahead > 5.0f) in.join = F(ahead);
        }
        // The collision body's hits this step (0x45CC08: +0x43C a wall or +0x440 a car; 0x45CC30: +0x43C).
        const collide::Body& body = session.body(i);
        in.contact = body.wall_hit != 0 || body.car_hit != 0;
        in.contact_43C = body.wall_hit != 0;
        in.lines = !line_.dist.empty() && (!online_test_ || race_.pits);
        in.crossed = crossings > last_lap_[i];
        // On the pit lane (phase 18, 0x369888): a wheel on the ground on a triangle flagged bit 0, in a race with pit stops.
        // A car held in its box stands lifted, its wheels flagged off the ground: it keeps the flag it had (on the lane after a
        // stop; a pit start's car, its flags cleared by the set-up, off it until it is let down).
        if (c.hold == 0) {
            bool lane = false;
            for (const auto& g : session.record(i).g) lane = lane || (!g.miss && (g.flags & 1));
            c.flags = u8((c.flags & ~0x10) | (lane && race_.pits ? 0x10 : 0));
        }
        field.set_marks(i, (c.flags & 0x10) != 0, c.tire_out != 0);
        std::vector<PitAction> acts;
        ServiceInputs sv;
        sv.pits_on = race_.pits, sv.lap_state = lap_state, sv.fuel_on = need.fuel_on, sv.control = gt3r::s8(control);
        sv.player_choice = race_.pit_menu;
        if (hooks_.mark) c.pad_state = hooks_.mark(i); // (F +0x62E: a "Passing pit lane" penalty given this step asks the visit)
        const s16 fill = c.x64C;
        flow_.step(c, in, line_, acts, [&] {
            const u16 program = service_of(c, sv);
            if (!strategy || !program) return program;
            const std::optional<PitPlanInput> o = outlook(i, session, field, need, true);
            return o ? planned_service(c, *o) : program;
        });
        if (strategy && c.hold != 0) c.x64C = fill; // (the pass clears a car's wait as it stands)
        if (hooks_.set_mark) hooks_.set_mark(i, c.pad_state);
        const auto count_stop = [&] { // 0x35AD10
            if (hooks_.display_event) hooks_.display_event(i, 1);
            ++stops_[i];
            // (how it goes, by when and how fast the car comes: never the same in two races, always in a race run again)
            u32 seed = 0x9E3779B9u * u32(i + 1) ^ u32(session.time() * 1000.0) * 0x85EBCA6Bu ^ d.bits * 0xC2B2AE35u ^ u32(stops_[i]) << 24;
            seed ^= session.record(i).speed.bits * 0x27D4EB2Fu;
            seed ^= seed >> 15;
            work_[i].seed = seed ? seed : 1;
            auto& rec = records_[i];
            for (size_t k = 3; k > 0; --k) rec[k] = rec[k - 1];
            // 0x343B50: the car's lap (less one when F +0x4B2), at least 1
            const int lap = crossings > 0 ? (c.x4B2 ? crossings - 1 : crossings) : 1;
            rec[0] = {lap, -1, -1};
        };
        for (const PitAction& a : acts) {
            switch (a.kind) {
            case PitAction::Enter: // (0x3453A0 also marks the car as asked for the pits)
                if (field.pit_enter(i)) {
                    c.flags |= 8;
                    if (traffic_ && control == 2) c.box = -1;
                }
                // Ours: a car that ran onto the lane past where stops are counted (the pass's way out for one against its wall)
                // still takes the one it needs, its box ahead.
                if (strategy && !over(line_.marker(0), last_d_[i])) c.x64C = kStrayed;
                if (strategy && !c.service && lap_state == 0 && c.x64C == kStrayed) {
                    const F at = d < L * F(0.5f) ? d + L : d;
                    if (line_.marker(1) < at && at < line_.box_dist(c.box < 0 ? kLast : int(c.box)) - F(60.0f))
                        if (const std::optional<PitPlanInput> o = outlook(i, session, field, need, true)) {
                            c.service = planned_service(c, *o);
                            if (c.service) count_stop();
                        }
                }
                break;
            case PitAction::Stop: field.pit_stop(i); break;
            case PitAction::Leave: field.pit_leave(i); break;
            case PitAction::Return: field.pit_return(i); break;
            case PitAction::EndRun: field.finish(i, 3); break;
            case PitAction::PlaceInBox:
                if (hooks_.place_in_box) hooks_.place_in_box(i, line_.box_heading(c.box));
                break;
            case PitAction::Heading:
                // (ours: the hold turns it there by itself as it goes up, rules::attitude_hold)
                if (hooks_.face_box && !race_.soft_stop) hooks_.face_box(i, a.value);
                break;
            case PitAction::CountStop: count_stop(); break;
            case PitAction::Recount: // 0x35ADF0 checks the control source at the exit, after any driver change in the pits.
                if (control != 1 && control != 2 && hooks_.display_event) hooks_.display_event(i, 6);
                break;
            case PitAction::Refuel:
                if (work_[i].mishap == Mishap::FuelHose && work_[i].troubled()) {
                    --work_[i].wait;
                } else if (hooks_.fuel && hooks_.set_fuel && hooks_.tank) {
                    F fuel = hooks_.fuel(i);
                    F target = hooks_.tank(i);
                    if (strategy && c.x64C > 0) {
                        const F plan(float(c.x64C) * 0.01f);
                        if (plan < target) target = fuel < plan ? plan : fuel;
                    } else if (left >= 0) { // (never drawing out what is in it)
                        const F plan(fuel_for(left, per_metre, 1.1f));
                        if (plan < target) target = fuel < plan ? plan : fuel;
                    }
                    pit_refuel(c, fuel, target, rate_.fifty() ? rate_.seconds() : F(1.0f / 60.0f), race_.refuel_rate);
                    hooks_.set_fuel(i, fuel);
                } else {
                    c.service &= u16(~0x100); // (no fuel counted: nothing to put in)
                }
                break;
            default: break;
            }
        }
        if (traffic_ && control == 2 && field.kind(i) == 2) take_box(i, field);
        if (hooks_.flags) hooks_.flags(i, c.flags);
        last_d_[i] = d, last_lap_[i] = crossings;
    }
    tell_drivers(field);
}

} // namespace gt4r::sim::ai
