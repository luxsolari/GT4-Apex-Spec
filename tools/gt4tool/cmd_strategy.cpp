// gt4tool strategy <disc> <course> <cars> <laps> [tires=2] [fuel=2] [rules=<revision>] [start=<L>] [kind=<0 .. 12>]
//                  [speed=<percent>] [throttle=<percent>] [solo] [nopits] [hard] [nochoice] [detail]
//
// A race of computer drivers with fuel and tire wear run headless, to compare their pit strategy between rule revisions
// (sim/session.h kFuelRules*): each car's time, stops, start load and what it burnt. [cars]: labels joined by commas.
// [tires] / [fuel]: the consumption rates in half units, as the game's options (2 is 1x; -1 none). [start]: every car's start
// load. [kind]: the tires fitted. [speed] / [throttle]: the drivers' corner speeds, and by the older rules their throttle.
// [nochoice]: from rules 3 on, the start on the tires given and the fuel for the whole race, as by rules 2.
// [solo]: each car alone. [nopits]: no stops. [hard]: no saving.
// [detail]: every lap's time, least front and rear grip, fuel, front tire kind and the most worn front and rear tread at its end.

#include "gt4r/net/lan_rules.h"
#include "gt4r/race/fuel_tanks.h"
#include "gt4r/sim/ai/drivers.h"
#include "gt4r/sim/ai/pit_stops.h"
#include "gt4r/sim/ai/pit_tire_change.h"
#include "gt4r/sim/ai/run.h"
#include "gt4r/sim/ai/start_strategy.h"
#include "gt4r/sim/car_spec.h"
#include "gt4r/sim/fuel_plan.h"
#include "gt4r/sim/session.h"

#include "gt4r/disc/disc.h"
#include "gt4r/formats/course/course_file.h"
#include "gt4r/formats/course/runway_gtrw.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace gt4r::tool {

namespace {

using Args = std::vector<std::string>;

double option(const Args& a, const std::string& name, double def) {
    for (const std::string& x : a)
        if (x.rfind(name + "=", 0) == 0) return std::atof(x.c_str() + name.size() + 1);
    return def;
}
bool flag(const Args& a, const char* name) { return std::find(a.begin(), a.end(), name) != a.end(); }

struct Setup {
    std::string course;
    int laps = 10, tires = 2, fuel = 2, start = 0, kind = -1, speed = 100, throttle = 100;
    u8 rules = sim::kFuelRulesCurrent;
    bool detail = false, pits = true, hard = false, choose = true;
};

void run(Disc& disc, db::SpecDb& db, const sim::Program& program, const std::shared_ptr<const course::Runway>& road, const std::vector<std::string>& cars,
         const Setup& o) {
    gt3r::Volume* vol = &disc.volume();
    const sim::FileReader reader = [vol](const std::string& path) -> std::optional<Bytes> {
        const gt3r::Volume::Entry* e = vol->find(path);
        return e ? std::optional<Bytes>(vol->read(*e)) : std::nullopt;
    };
    std::vector<sim::Entry> entries(cars.size());
    for (size_t i = 0; i < cars.size(); ++i) {
        sim::Entry& e = entries[i];
        if (!sim::stock_car(db, program, cars[i], e.equipment)) throw std::runtime_error("no car " + cars[i]);
        if (o.kind >= 0) {
            const auto parts = sim::fitting_parts(reader, db, e.equipment.part(sim::Equipment::Car));
            sim::PitTires fit = sim::pit_tires(db, program, e.equipment, parts);
            sim::join_paved(fit, parts);
            if (sim::fit_chosen_tires(e.equipment, fit, u8(o.kind), u8(o.kind)) != 3) {
                std::printf("%s: no tires of kind %d\n", cars[i].c_str(), o.kind);
                return;
            }
        }
        e.grid_place = int(i), e.control = 2, e.driver = 3;
        e.fuel = o.fuel >= 0, e.plan_fuel = true, e.tank_litres = race::fuel_tank_for(db, cars[i]), e.start_litres = u8(o.start);
    }
    sim::Session::Options so;
    so.fuel_rules = o.rules, so.plan_laps = o.laps, so.plan_consumption = o.fuel >= 0 ? float(o.fuel) * 0.5f : 1.0f;
    u8 block[0x80]{};
    const auto wear = net::lan_wear(program, 1);
    std::copy(wear.begin(), wear.end(), block + 0x2C);
    std::vector<sim::ai::StartChoice> chosen(cars.size());
    if (o.rules >= sim::kFuelRulesTires && o.choose) {
        sim::ai::StartRace r;
        const auto lines = sim::ai::Field::read(disc, o.course);
        r.laps = o.laps, r.lap = road->length, r.lines = o.pits && lines ? &*lines : nullptr;
        r.curve = sim::ai::wear_curve(sim::rules::wear_rules(sim::rules::wear_rules_block(block, false, program).data()));
        r.wears = o.tires > 0, r.wear_rate = float(o.tires) * 0.5f;
        r.fuel = o.fuel > 0, r.fuel_rate = so.plan_consumption, r.fill_rate = float(program.b(0x620E25)) * 0.1f;
        for (size_t i = 0; i < cars.size(); ++i) {
            chosen[i] = sim::ai::choose_start(db, program, reader, entries[i].equipment, entries[i].tank_litres, i, r);
            if (!o.start) entries[i].start_litres = u8(chosen[i].litres);
        }
    }
    sim::Session session(db, program, road, entries, sim::course_row(db, o.course), &so);
    if (o.tires >= 0) session.set_wear_rules(block, false, program);
    session.set_consumption_rates(o.tires, o.fuel);
    std::vector<size_t> all(cars.size());
    for (size_t i = 0; i < all.size(); ++i) all[i] = i;
    auto field = sim::ai::Field::open(disc, o.course, session, all);
    sim::ai::PitHooks hooks = sim::ai::session_pit_hooks(session);
    sim::ai::add_tire_change(hooks, session, db, program, reader, o.rules >= sim::kFuelRulesTires ? sim::allowed_tires(0) : u16(0));
    sim::ai::PitRace race;
    race.laps = o.laps, race.pits = o.pits;
    race.plan_fuel = o.rules >= sim::kFuelRulesTanks;
    race.strategy = o.rules >= sim::kFuelRulesStrategy, race.saving = race.strategy && !o.hard;
    race.own_tires = o.rules >= sim::kFuelRulesTires;
    std::vector<int> started(cars.size());
    for (size_t i = 0; i < cars.size(); ++i) started[i] = hooks.tires(i).first;
    sim::ai::PitStops pits(*field, program, cars.size(), hooks, race);
    const size_t n = cars.size();
    std::vector<race::CarInput> in(n);
    std::vector<double> finish(n, 0), line(n, 0), in_box(n, 0);
    std::vector<float> load(n), added(n, 0), last(n), least_fuel(n, 1e9f);
    std::vector<int> seen(n, 0), stops(n, 0);
    std::vector<std::string> log(n);
    for (size_t i = 0; i < n; ++i) load[i] = last[i] = session.fuel(i);
    for (int k = 0; k < sim::Session::kHoldSteps; ++k) field->hold(in), session.hold_once(in);
    // The pit lane's stretch of the course (the stop line's first point to its last): the time through it, stopping or not.
    std::vector<double> into(n, 0);
    std::vector<float> before(n, 0);
    const auto& stop = field->lines().line(sim::ai::CourseLines::kPitStop);
    const float lap = field->lines().lap();
    float from = stop.empty() ? 0 : stop.front().dist, to = stop.empty() ? 0 : stop.back().dist;
    from = std::fmod(from, lap), to = std::fmod(to, lap);
    const float length = to >= from ? to - from : to + lap - from;
    std::printf("%s: lap %.0f m, pit stretch %.0f .. %.0f (%.0f m), pit speed %.1f km/h\n", o.course.c_str(), double(lap), double(from), double(to), double(length),
                double(field->params(0).pit_speed.host()) * 3.6);
    if (o.detail)
        for (size_t i = 0; i < n; ++i) {
            const auto& t = session.gt4_record(i).tires;
            const auto &f = t.tire[t.tire_index[0][0]], &r = t.tire[t.tire_index[1][0]];
            std::printf("%s tires %d grip %.4f %.4f mu %.4f %.4f wear %.4f %.4f\n", cars[i].c_str(), hooks.tires(i).first, double(f.grip.host()), double(r.grip.host()),
                        double(f.mu[0].host()), double(r.mu[0].host()), double(f.wear_rate.host()), double(r.wear_rate.host()));
        }
    if (o.detail && stop.size() > 4) {
        std::printf("points");
        for (const auto& x : stop) std::printf(" %.0f", double(x.dist));
        std::printf("\n");
    }
    const double limit = o.laps * 400.0 + 200;
    size_t done = 0;
    while (done < n && session.time() < limit) {
        if (o.speed != 100 || o.throttle != 100)
            for (size_t i = 0; i < n; ++i) {
                gt3r::rules::Driving d;
                d.speed = o.speed;
                field->set_event_profile(i, d, {});
                if (o.throttle != 100) field->set_saving(i, 100, o.throttle);
            }
        field->drive(in);
        pits.before(*field, in);
        session.step_once(in);
        pits.after(session, *field);
        for (size_t i = 0; i < n; ++i) {
            if (finish[i] > 0) continue;
            const float f = session.fuel(i);
            if (f > last[i]) added[i] += f - last[i];
            last[i] = f, least_fuel[i] = std::min(least_fuel[i], f);
            char b[160];
            if (pits.stops(i) != stops[i]) {
                stops[i] = pits.stops(i);
                std::snprintf(b, sizeof b, " [stop lap %d service %03X fuel %.1f", session.crossings(i), pits.car(i).service, double(f));
                log[i] += b;
                std::snprintf(b, sizeof b, " fits %d grip %.2f %.2f %.2f %.2f]", int(pits.car(i).tire_front < 0xFE ? pits.car(i).tire_front : hooks.tires(i).first), double(session.wear_grip(i, 0)), double(session.wear_grip(i, 1)),
                              double(session.wear_grip(i, 2)), double(session.wear_grip(i, 3)));
                log[i] += b;
            }
            const float at = session.cars()[i].course_v, was = std::exchange(before[i], at);
            const auto passed = [&](float x) { return at >= was ? was < x && x <= at : was < x || x <= at; };
            if (o.detail && !stop.empty() && was > 0) {
                if (passed(from)) into[i] = session.time();
                if (passed(to) && into[i] > 0 && session.time() - into[i] > 1) {
                    std::snprintf(b, sizeof b, " <%.2f>", session.time() - into[i]);
                    log[i] += b, into[i] = 0;
                }
            }
            const int c = session.crossings(i);
            if (c != seen[i]) {
                seen[i] = c;
                const float front = std::min(session.wear_grip(i, 0), session.wear_grip(i, 1)), rear = std::min(session.wear_grip(i, 2), session.wear_grip(i, 3));
                const std::pair<int, int> t = hooks.tires(i);
                if (o.detail && c > 1) {
                    std::snprintf(b, sizeof b, " %d:%.2f/%.3f/%.3f/%.1f/%d/%.4f/%.4f", c - 1, session.time() - line[i], double(front), double(rear), double(f), t.first,
                                  double(std::max(session.tread(i, 0), session.tread(i, 1))), double(std::max(session.tread(i, 2), session.tread(i, 3))));
                    log[i] += b;
                }
                line[i] = session.time();
                if (c > o.laps) finish[i] = session.time(), ++done, field->finish(i, 0);
            }
        }
    }
    for (size_t i = 0; i < n; ++i) {
        const float burnt = session.fuel_burnt(i), driven = session.distance_total(i);
        const float est = sim::fuel_per_metre_estimate(sim::spec_figures(session.spec(i)).ps, session.spec(i).b(0x112), so.plan_consumption);
        std::printf("%-22s %-24s ps %4.0f kg %5.0f time %8.2f stops %d load %5.1f tank %3.0f added %5.1f burnt %6.2f est/burnt %.2f least %5.1f tires %d plan %d%s\n",
                    o.course.c_str(), cars[i].c_str(), double(sim::spec_figures(session.spec(i)).ps), double(session.gt4_record(i).chassis.mass.host()), finish[i],
                    stops[i], double(load[i]), double(session.tank(i)), double(added[i]), double(burnt), double(burnt > 0 ? est * driven / burnt : 0), double(least_fuel[i]), started[i], chosen[i].stint, log[i].c_str());
    }
}

} // namespace

int cmd_strategy(Disc& disc, const Args& a) {
    if (a.size() < 3) return 2;
    db::SpecDb db = sim::ai::open_specdb(disc);
    const sim::Program program = sim::Program::load(disc);
    Setup o;
    o.course = a[0], o.laps = std::max(1, std::atoi(a[2].c_str()));
    o.tires = int(option(a, "tires", 2)), o.fuel = int(option(a, "fuel", 2)), o.start = int(option(a, "start", 0));
    o.kind = int(option(a, "kind", -1)), o.speed = int(option(a, "speed", 100)), o.throttle = int(option(a, "throttle", 100)), o.rules = u8(option(a, "rules", sim::kFuelRulesCurrent)), o.detail = flag(a, "detail"), o.pits = !flag(a, "nopits");
    o.hard = flag(a, "hard"), o.choose = !flag(a, "nochoice");
    std::vector<std::string> cars;
    for (size_t at = 0; at <= a[1].size();) {
        const size_t comma = std::min(a[1].find(',', at), a[1].size());
        cars.push_back(a[1].substr(at, comma - at)), at = comma + 1;
    }
    const gt3r::Volume::Entry* e = disc.volume().find("crs/" + o.course);
    if (!e) return std::printf("no course %s\n", o.course.c_str()), 1;
    const Bytes data = disc.volume().read(*e);
    auto r = course::course_road(course::CourseFile::parse(data), data);
    if (!r) return std::printf("no road on %s\n", o.course.c_str()), 1;
    auto road = std::make_shared<const course::Runway>(std::move(*r));
    if (flag(a, "solo"))
        for (const std::string& c : cars) run(disc, db, program, road, {c}, o);
    else run(disc, db, program, road, cars, o);
    return 0;
}

} // namespace gt4r::tool
