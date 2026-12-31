// The computer drivers' pit strategy (sim/ai/pit_strategy.h; docs/specs/fuel.md section 4).

#include "net_machines.h"

#include "gt4r/app/world_record.h"
#include "gt4r/net/lan_rules.h"
#include "gt4r/net/lobby.h"
#include "gt4r/race/race_flow.h"
#include "gt4r/race/fuel_tanks.h"
#include "gt4r/sim/ai/drivers.h"
#include "gt4r/sim/ai/pit_stops.h"
#include "gt4r/sim/ai/pit_strategy.h"
#include "gt4r/sim/ai/pit_tire_change.h"
#include "gt4r/sim/suspend_snapshot.h"

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace gt4r;
using sim::ai::PitPlan;
using sim::ai::PitPlanInput;

namespace {

// A curve like the game's: no loss up to 50,000 of tread but five hundredths, four tenths at 80,000.
sim::ai::WearCurve curve() { return {-10000, 0, 40000, 0, 50000, 0.05f, 80000, 0.4f}; }

// 80 s laps, a pit lane that costs 15 s, tires that lose their grip after some eight laps.
PitPlanInput stretch(int passes) {
    PitPlanInput in;
    in.passes = passes, in.tail = 0.1f;
    in.lap_seconds = 80, in.lane_seconds = 15;
    in.curve = curve();
    in.tires = true, in.tread = {-10000, -10000}, in.lap_wear = {7000, 7000};
    return in;
}

} // namespace

TEST(pit_strategy_tires) {
    PitPlanInput in = stretch(10);
    CHECK(!sim::ai::plan_pit_stop(in).stop); // (new tires)
    in.tread = {72000, 74000};
    const PitPlan worn = sim::ai::plan_pit_stop(in);
    CHECK(worn.stop && worn.tires && !worn.fuel && !worn.forced);
    // The same tires as the race ends: a stop costs more than they do.
    in.passes = 0;
    CHECK(!sim::ai::plan_pit_stop(in).stop);
    // Worn rear tires behind good front ones, which a car spins on, are changed sooner than evenly worn ones.
    in.passes = 1;
    in.tread = {60000, 60000};
    CHECK(!sim::ai::plan_pit_stop(in).stop);
    in.tread = {40000, 78000};
    CHECK(sim::ai::plan_pit_stop(in).stop);
    // No wear, no fuel: nothing to stop for.
    in = stretch(10);
    in.tires = false;
    CHECK(!sim::ai::plan_pit_stop(in).stop);
}

TEST(pit_strategy_fuel) {
    PitPlanInput in = stretch(6);
    in.tires = false;
    in.fuel = true, in.tank = 60, in.lap_litres = 5;
    in.litres = 40; // (to the end)
    CHECK(!sim::ai::plan_pit_stop(in).stop);
    in.litres = 20; // (for four laps: later)
    const PitPlan later = sim::ai::plan_pit_stop(in);
    CHECK(!later.stop && later.wait > 0);
    in.litres = 5; // (not to the next entry with its margin)
    const PitPlan now = sim::ai::plan_pit_stop(in);
    CHECK(now.stop && now.forced && now.fuel && !now.tires && now.stint == 0);
    const float fill = sim::ai::pit_fill_litres(in, now);
    CHECK(fill > 6.1f * 5 && fill < 40); // (the race's rest, not a full tank)
    // A race longer than the tank: the least stops that do it.
    in.passes = 20, in.litres = 5;
    const PitPlan two = sim::ai::plan_pit_stop(in);
    CHECK(two.stop && two.stint > 0 && float(two.stint) * in.lap_litres <= in.tank);
    CHECK(sim::ai::pit_fill_litres(in, two) <= in.tank);
}

TEST(pit_strategy_combined) {
    // The standing: tires take 12 s, in which some 15 L go in as well; fuel alone is done sooner below that.
    CHECK(sim::ai::pit_hold_seconds(10, 2, true) == 12.0f && sim::ai::pit_hold_seconds(10, 2, false) < 10.0f);
    CHECK(sim::ai::pit_hold_seconds(40, 2, true) == sim::ai::pit_hold_seconds(40, 2, false));
    PitPlanInput in = stretch(3);
    in.fuel = true, in.tank = 60, in.lap_litres = 2, in.litres = 2;
    in.tread = {20000, 20000}; // (good to the end)
    const PitPlan splash = sim::ai::plan_pit_stop(in);
    CHECK(splash.stop && splash.fuel && !splash.tires);
    in.passes = 8, in.tread = {45000, 45000}; // (they would need a stop of their own)
    const PitPlan both = sim::ai::plan_pit_stop(in);
    CHECK(both.stop && both.fuel && both.tires);
}

TEST(pit_strategy_saving) {
    PitPlanInput in = stretch(8);
    in.tires = false, in.fuel = true, in.tank = 60, in.lap_litres = 5;
    in.litres = 38; // (8.1 laps take 40.5: a little short)
    CHECK(!sim::ai::plan_pit_stop(in).save);
    in.saving = true;
    const PitPlan save = sim::ai::plan_pit_stop(in);
    CHECK(save.save && !save.stop && save.wait == 0);
    in.litres = 30; // (too short to save)
    CHECK(!sim::ai::plan_pit_stop(in).save);
    in.litres = 45; // (no need)
    CHECK(!sim::ai::plan_pit_stop(in).save);
}

// A game that knows only the first fuel rules reads them where they always were.
TEST(pit_strategy_lobby_member) {
    net::Member m;
    m.consumption_rates = m.conditions = true, m.fuel_rules = sim::kFuelRulesStrategy, m.start_litres = 35;
    for (const bool conditions : {true, false}) {
        m.conditions = conditions;
        const Bytes sent = net::encode_member(m, false);
        const auto now = net::decode_member(sent);
        CHECK(now && now->fuel_rules == sim::kFuelRulesStrategy && now->start_litres == 35 && now->conditions == conditions);
        // .. 'U', the first revision, the start fuel [..] 'S', this one
        CHECK(sent.size() > 5 && sent[sent.size() - 2] == 'S' && sent.back() == sim::kFuelRulesStrategy);
        const size_t u = sent.size() - (conditions ? 9 : 5);
        CHECK(sent[u] == 'U' && sent[u + 1] == sim::kFuelRulesTanks && sent[u + 2] == 35);
    }
    m.fuel_rules = sim::kFuelRulesTanks;
    const auto old = net::decode_member(net::encode_member(m, false));
    CHECK(old && old->fuel_rules == sim::kFuelRulesTanks);
}

// A recorded or suspended race keeps the rules it was run by.
TEST(pit_strategy_world_record) {
    WorldRecord r;
    r.setup.course = "test";
    for (const u8 rules : {sim::kFuelRulesOriginal, sim::kFuelRulesTanks, sim::kFuelRulesStrategy}) {
        r.setup.fuel_rules = rules;
        CHECK(WorldRecord::decode(r.encode()).setup.fuel_rules == rules);
    }
}

// A race by the strategy, put back mid-way, runs on as it did: what the pit stops keep and the drivers' saving are all there.
TEST(pit_strategy_resumed_disc) {
    Disc* disc = test::net::gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    const sim::Program program = sim::Program::load(*disc);
    const int laps = 7;
    const std::vector<std::string> labels{"lancer_evo8_gsr_03", "nsx_r_02"};
    auto entries = w.entries(labels);
    for (size_t i = 0; i < entries.size(); ++i)
        entries[i].fuel = true, entries[i].control = 2, entries[i].driver = 3, entries[i].tank_litres = race::fuel_tank_for(w.db, labels[i]);
    entries[0].start_litres = 16, entries[1].start_litres = 35; // (one has to stop, one is a little short)
    sim::Session::Options o;
    o.hold_steps = 0, o.fuel_rules = sim::kFuelRulesStrategy, o.plan_laps = laps;
    sim::Session session(w.db, w.program, w.road, entries, w.row, &o);
    u8 block[0x80]{};
    const auto wear = net::lan_wear(program, 1);
    std::copy(wear.begin(), wear.end(), block + 0x2C);
    session.set_wear_rules(block, false, program);
    session.set_consumption_rates(4, 10);
    auto field = sim::ai::Field::open(*disc, "tsukuba", session, std::vector<size_t>{0, 1});
    sim::ai::PitHooks hooks = sim::ai::session_pit_hooks(session);
    sim::ai::add_tire_change(hooks, session, w.db, program, test::reader(*disc));
    sim::ai::PitRace pr;
    pr.laps = laps, pr.plan_fuel = pr.strategy = pr.saving = true;
    sim::ai::PitStops pits(*field, program, 2, hooks, pr);
    race::FlowSetup fs;
    fs.start = race::StartType::None, fs.laps = laps, fs.lap_length = w.road->length;
    race::RaceFlow flow(fs, session.cars());
    std::vector<race::CarInput> in(2);
    bool saved = false;
    const auto step = [&] {
        field->drive(in);
        pits.before(*field, in);
        session.step_once(in);
        pits.after(session, *field);
        flow.step(session.cars());
        saved = saved || pits.car(0).x64C == sim::ai::PitStops::kSaving || pits.car(1).x64C == sim::ai::PitStops::kSaving;
    };
    const auto hash = [&] { return sim::suspend::snapshot_hash(sim::suspend::capture_snapshot(session, field.get(), &pits, flow)); };
    int compared = 0;
    for (int part = 0; part < 18; ++part) {
        for (int k = 0; k < 60 * 30; ++k) step();
        const auto snap = sim::suspend::capture_snapshot(session, field.get(), &pits, flow);
        for (int k = 0; k < 60 * 5; ++k) step();
        const u64 went = hash();
        field->set_saving(0, 100, 100), field->set_saving(1, 100, 100); // (as a race rebuilt has them)
        sim::suspend::install_snapshot(session, field.get(), &pits, flow, snap);
        for (int k = 0; k < 60 * 5; ++k) step();
        CHECK(hash() == went);
        ++compared;
    }
    std::printf("strategy: %d resumes compared, stops %d and %d, a driver saved: %d\n", compared, pits.stops(0), pits.stops(1), int(saved));
    CHECK(pits.stops(0) >= 1 && saved);
    CHECK(session.crossings(0) > laps && session.crossings(1) > laps);
}
