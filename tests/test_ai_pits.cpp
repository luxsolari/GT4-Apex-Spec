// The pit stops (sim/ai/pit_flow.h, pit_stops.h): the program's pit pass and stop timing against ours at every call in
// the program's own race (gt4r_diff, a car sent in by its pit request), and a stop on our session.

#include "test_framework.h"

#include "diff.h"
#include "gt4r/formats/course/course_file.h"
#include "gt4r/formats/db/race_events.h"
#include "gt4r/race/race_flow.h"
#include "gt4r/sim/ai/pit_stops.h"
#include "gt4r/sim/ai/run.h"
#include "gt4r/sim/ground.h"
#include "gt4r/sim/program.h"
#include "gt4r/sim/session.h"
#include "gt4r/sim/suspend_snapshot.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

using namespace gt4r;

TEST(ai_pits_pure) {
    // The service of a computer's car: tires (and fuel when counted); a stop's last steps.
    sim::ai::PitCar c;
    sim::ai::ServiceInputs s;
    s.pits_on = true, s.control = 2;
    CHECK(sim::ai::service_of(c, s) == 0xC0);
    s.fuel_on = true;
    CHECK(sim::ai::service_of(c, s) == 0x1C0);
    c.hold = 61, c.service = 0xC0;
    std::vector<gt3r::s8> axle{1, 1, -1, -1};
    sim::ai::HoldEvents e = sim::ai::pit_hold_step(c, axle);
    CHECK(c.hold == 60 && e.new_tires.size() == 4 && c.service == 0);
    e = sim::ai::pit_hold_step(c, axle);
    CHECK(c.hold == 59 && c.service == 0x200);
    // Refuelling holds the count at 90 until the tank is full.
    c.hold = 90, c.service = 0x100;
    sim::ai::pit_hold_step(c, axle);
    CHECK(c.hold == 90);
    gt3r::ee::F fuel(59.99f); // (2 a second: a step puts 0.033 in)
    sim::ai::pit_refuel(c, fuel, gt3r::ee::F(60.0f), gt3r::ee::F(1.0f / 60.0f), 20);
    CHECK(fuel.host() == 60.0f && c.service == 0 && c.hold == 90);
    // 0x343C20: laps done past half the lap: over (1); before half: the line just crossed (2); a backward crossing still to
    // take back (F +0x4B0): racing (0), the time limit passed or not.
    sim::ai::LapStateInputs ls;
    ls.laps = 3, ls.lap = 3, ls.lap_length = gt3r::ee::F(1000.0f), ls.d = gt3r::ee::F(800.0f);
    CHECK(sim::ai::lap_state(ls) == 1);
    ls.d = gt3r::ee::F(200.0f);
    CHECK(sim::ai::lap_state(ls) == 2);
    ls.back = 1;
    CHECK(sim::ai::lap_state(ls) == 0);
    ls.limit_minutes = 1, ls.clock_ms = 70000;
    CHECK(sim::ai::lap_state(ls) == 0);
    ls.back = 0;
    CHECK(sim::ai::lap_state(ls) == 1);
    // A timed pit message (9: the pit lane passed without service) holds for its time, a step at a time (0x35ACB0), then the
    // pass's message 0 takes it off the display; 0xFF holds.
    sim::ai::PitFlow flow;
    flow.message_time[9] = 120;
    sim::ai::PitCar m;
    flow.message(m, 9);
    sim::ai::PitInputs in; // (off the line, no driver lines: the pass's message 0 alone)
    sim::ai::PitLine line;
    std::vector<sim::ai::PitAction> out;
    const auto none = [] { return u16(0); };
    int shown = 0;
    for (int k = 0; k < 200; ++k) {
        sim::ai::PitFlow::count_down(m);
        flow.step(m, in, line, out, none);
        shown += m.status == 9;
    }
    CHECK(shown == 119 && m.status == 0 && m.status_time == 0);
    m.status_time = 0xFF, m.status = 13;
    sim::ai::PitFlow::count_down(m);
    flow.step(m, in, line, out, none);
    CHECK(m.status == 13 && m.status_time == 0xFF);
}

// The race display gets v1.01's message codes on every disc, whatever the disc's program stores.
TEST(ai_disc_pit_messages_for_the_display) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const sim::ai::PitFlow flow(sim::Program::load(*disc));
    for (int code = 0; code <= 12; ++code) {
        sim::ai::PitCar car;
        flow.message(car, code);
        CHECK(flow.shown(car) == code);
        CHECK(int(car.status) == code + (test::online_test(*disc) && code ? 1 : 0));
        CHECK((car.status_time == 120) == ((code >= 6 && code <= 9) || code == 12));
    }
}

TEST(ai_pits_equal_to_the_program) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // Car 0 asks for the pits at 20 s (as B-spec's command does): the program's whole stop and ours, call by call.
    setenv("GT4R_AI_PITCHECK", "1", 1);
    setenv("GT4R_AI_PIT", "0,20", 1);
    diff::AiRunOptions opt;
    opt.seconds = 190;
    const diff::AiRunResult r = diff::run_ai(*disc, false, "tsukuba", {"s500_63", "ka_01"}, 3, opt);
    unsetenv("GT4R_AI_PITCHECK");
    unsetenv("GT4R_AI_PIT");
    CHECK(r.ran);
    CHECK(r.pit_calls > 20000);
    CHECK(r.pit_equal == r.pit_calls);
    CHECK(r.pit_stops == 1);
    CHECK(r.hold_calls >= 721 && r.hold_equal == r.hold_calls);
}

TEST(ai_pits_asked_by_the_wear) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // The race's tire wear on with a limit above a new tire's tread: the wear phase asks the cars in, call by call as ours.
    setenv("GT4R_AI_PITCHECK", "1", 1);
    setenv("GT4R_AI_WEAR", "1.5", 1);
    diff::AiRunOptions opt;
    opt.seconds = 200;
    const diff::AiRunResult r = diff::run_ai(*disc, false, "tsukuba", {"s500_63", "ka_01"}, 3, opt);
    unsetenv("GT4R_AI_PITCHECK");
    unsetenv("GT4R_AI_WEAR");
    CHECK(r.ran);
    CHECK(r.request_calls > 20000 && r.request_equal == r.request_calls);
    CHECK(r.requests >= 2);
    CHECK(r.pit_equal == r.pit_calls && r.pit_stops >= 2);
    CHECK(r.hold_equal == r.hold_calls);
}

TEST(ai_pits_on_our_session) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // Two cars at Tsukuba, car 0 sent in at 20 s: down the pit lane, the stop line, 12 s standing, back to racing.
    const std::vector<std::string> labels{"s500_63", "ka_01"};
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer{0, 1};
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    const sim::Program program = sim::Program::load(*disc);
    sim::ai::PitStops pits(*field, program, 2, sim::ai::session_pit_hooks(*session));
    std::vector<race::CarInput> in(2);
    for (int k = 0; k < sim::Session::kHoldSteps; ++k) field->hold(in), session->hold_once(in);
    bool lane = false, stop_line = false, out = false;
    int held = 0, stood = 0;
    for (int step = 0; step < 60 * 200; ++step) {
        if (step == 20 * 60) pits.request(0);
        field->drive(in);
        pits.before(*field, in);
        session->step_once(in);
        pits.after(*session, *field);
        const int kind = field->kind(0);
        lane = lane || kind == 2, stop_line = stop_line || kind == 3;
        if (pits.car(0).hold > 0) ++held;
        if (pits.car(0).hold > 0 && std::fabs(session->cars()[0].speed) < 0.1f) ++stood;
        if (stop_line && kind == 0 && held > 0) out = true;
    }
    std::printf("  pit lane %d, stop line %d, held %d steps (%d standing), back out %d, stops %d\n", int(lane), int(stop_line), held, stood, int(out), pits.stops(0));
    CHECK(lane && stop_line && out);
    CHECK(pits.stops(0) == 1);
    CHECK(held >= 700 && held <= 730);
    CHECK(stood > 600);
}

TEST(ai_pits_bspec_stop_as_the_reference) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // The reference's Family Car Cup stop (26-endurance, fc_pitwindow): the B-spec car asked in, the pit menu's choice waited
    // for 300 steps at the hold's 721, then made for it (both tires, fuel), 721 steps more; out on the pit lane.
    const std::vector<std::string> labels{"ka_01", "s500_63"};
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer{0, 1};
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    field->set_bspec(0);
    const sim::Program program = sim::Program::load(*disc);
    sim::ai::PitStops pits(*field, program, 2, sim::ai::session_pit_hooks(*session));
    std::vector<race::CarInput> in(2);
    for (int k = 0; k < sim::Session::kHoldSteps; ++k) field->hold(in), session->hold_once(in);
    int held = 0, at_721 = 0;
    u16 served = 0;
    bool asked_menu = false, out = false;
    for (int step = 0; step < 60 * 200; ++step) {
        if (step == 20 * 60) pits.request(0);
        field->drive(in);
        pits.before(*field, in);
        session->step_once(in);
        pits.after(*session, *field);
        const sim::ai::PitCar& c = pits.car(0);
        asked_menu = asked_menu || (c.service & 0x10);
        if (c.hold > 0) ++held;
        if (c.hold == 721) ++at_721;
        served |= c.service;
        if (held > 0 && field->kind(0) == 4) out = true;
    }
    std::printf("  asked %d, held %d steps (%d at 721), service bits %04X, out %d\n", int(asked_menu), held, at_721, served, int(out));
    CHECK(asked_menu);
    CHECK(at_721 >= 300 && at_721 <= 302);
    CHECK(held >= 1020 && held <= 1023);
    CHECK((served & 0xC0) == 0xC0);
    CHECK(out);
}

// The pit notice (event 1) is for every car. START (event 6) follows the driver leaving the pits, including
// a switch from B-spec to A-spec in the pit menu.
TEST(ai_pits_exit_start) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const sim::Program program = sim::Program::load(*disc);
    const std::vector<std::string> labels{"ka_01"};
    const std::vector<size_t> computer{0};
    for (int control : {0, 1, 2}) {
        auto session = sim::Session::open(*disc, "tsukuba", labels);
        auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
        if (control != 2) field->set_bspec(0);
        std::vector<int> events;
        sim::ai::PitHooks hooks = sim::ai::session_pit_hooks(*session);
        hooks.display_event = [&](size_t, int event) { events.push_back(event); };
        sim::ai::PitStops pits(*field, program, 1, hooks);
        std::vector<race::CarInput> in(1);
        bool left = false;
        for (int step = 0; step < 60 * 200 && !left; ++step) {
            if (step == 20 * 60) pits.request(0);
            if (pits.car(0).service & 0x10) {
                field->set_control(0, control);
                pits.choose(0, 0xFE, 0xFE, 0xFE);
            }
            const bool leaving = field->kind(0) == 4;
            pits.before(*field, in);
            field->step(*session, in);
            pits.after(*session, *field);
            left = leaving && field->kind(0) == 0;
        }
        CHECK(left && pits.stops(0) == 1);
        CHECK(field->control(0) == control);
        if (control == 0) CHECK((events == std::vector<int>{1, 6}));
        else CHECK(events == std::vector<int>{1});
    }
}

TEST(ai_pits_online_boxes) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    // Two machines of an online race at Tsukuba: each its own car 0, the other car 1. By their number both own cars would
    // take one box; by their places on the race's grid each machine gives each car the same box, and the two differ.
    const std::vector<std::string> labels{"s500_63", "ka_01"};
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer{0, 1};
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    const sim::Program program = sim::Program::load(*disc);
    sim::ai::PitStops by_number(*field, program, 2);
    sim::ai::PitRace first, second;
    first.box_places = {0, 1}, second.box_places = {1, 0}; // (the pole's machine, the second's)
    sim::ai::PitStops pole(*field, program, 2, {}, first), behind(*field, program, 2, {}, second);
    std::printf("  boxes by number %d / %d; the pole's machine %d / %d, the second's %d / %d\n", int(by_number.car(0).box), int(by_number.car(1).box),
                int(pole.car(0).box), int(pole.car(1).box), int(behind.car(0).box), int(behind.car(1).box));
    CHECK(by_number.car(0).box == 8 && by_number.car(1).box == 7);
    CHECK(pole.car(0).box == behind.car(1).box && pole.car(1).box == behind.car(0).box);
    CHECK(pole.car(0).box != behind.car(0).box);
}

// Every car of a field of 32 has one of the line's six boxes; the program's six cars keep theirs.
TEST(ai_pits_big_field_boxes) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const std::vector<std::string> labels{"s500_63", "ka_01"};
    auto session = sim::Session::open(*disc, "tsukuba", labels);
    std::vector<size_t> computer{0, 1};
    auto field = sim::ai::Field::open(*disc, "tsukuba", *session, computer);
    const sim::Program program = sim::Program::load(*disc);
    sim::ai::PitStops pits(*field, program, 32);
    std::vector<int> used(9, 0);
    for (int i = 0; i < 32; ++i) {
        const int box = pits.car(size_t(i)).box;
        CHECK(box >= 3 && box <= 8); // (this field has two cars: the course's own boxes)
        if (i < 6) CHECK(box == 8 - i);
        else CHECK(box != 8); // (the player's own)
        if (box >= 3 && box <= 8) ++used[size_t(box)];
    }
    for (int box = 3; box < 8; ++box) CHECK(used[size_t(box)] == 6 || used[size_t(box)] == 7);
}

// A field larger than the lane's boxes sent in on one lap: every car gets its service, no two cars share a box, and none runs
// into another on the way in, standing or on the way out.
// `ours`: the boxes closer together and stops that vary, in a field of `kCars` (sim::kFuelRulesCrews).
static void full_field_pits(Disc* disc, const std::string& course, bool ours = false, size_t kCars = 20, const char* only = nullptr) {
    {
        sim::ai::Pace pace;
        pace.close_boxes = ours;
        const std::vector<std::string> kinds{"lancer_evo8_gsr_03", "nsx_r_02", "ka_01", "s500_63"};
        std::vector<std::string> labels;
        std::vector<size_t> computer;
        for (size_t i = 0; i < kCars; ++i) labels.push_back(only ? only : kinds[i % 2]), computer.push_back(i);
        auto session = sim::Session::open(*disc, course, labels);
        auto field = sim::ai::Field::open(*disc, course, *session, computer, pace);
        const sim::Program program = sim::Program::load(*disc);
        sim::ai::PitRace race;
        race.pit_menu = false, race.crews = ours, race.soft_stop = race.parking = ours;
        sim::ai::PitStops pits(*field, program, kCars, sim::ai::session_pit_hooks(*session), race);
        std::vector<race::CarInput> in(kCars);
        for (int k = 0; k < sim::Session::kHoldSteps; ++k) field->hold(in), session->hold_once(in);
        std::vector<int> entered(kCars, -1), left(kCars, -1), reversed(kCars, 0), touching(kCars, 0);
        int touches = 0, at_entry = 0, merging = 0, shared = 0, back = 0;
        std::vector<float> speed_before(kCars, 0), yaw_before(kCars, 0);
        std::vector<int> held(kCars, 0);
        float fastest_in = 0, sharpest = 0, askew = 0, widest = 0, crooked = 0; // at the box's point (m/s); while held, a step and at the end (rad)
        const bool trace = std::getenv("GT4R_PIT_TRACE") != nullptr;
        int step = 0;
        // Saved and resumed with the lane busy, the cars go on as they would have.
        race::FlowSetup fs;
        fs.start = race::StartType::None, fs.lap_length = session->ground().road().length;
        race::RaceFlow flow(fs, session->cars());
        const auto ten_seconds = [&] {
            for (int k = 0; k < 60 * 10; ++k) pits.before(*field, in), field->step(*session, in), pits.after(*session, *field);
            return sim::suspend::snapshot_hash(sim::suspend::capture_snapshot(*session, field.get(), &pits, flow));
        };
        bool resumed = false;
        for (; step < 60 * 420; ++step) {
            size_t in_lane = 0;
            for (size_t i = 0; i < kCars; ++i) in_lane += field->kind(i) >= 2 && field->kind(i) <= 4;
            if (!resumed && in_lane > kCars / 2) {
                resumed = true;
                const auto saved = sim::suspend::capture_snapshot(*session, field.get(), &pits, flow);
                const u64 went = ten_seconds();
                sim::suspend::install_snapshot(*session, field.get(), &pits, flow, saved);
                const u64 again = ten_seconds();
                sim::suspend::install_snapshot(*session, field.get(), &pits, flow, saved);
                CHECK(went == again);
            }
            if (step == 30 * 60)
                for (size_t i = 0; i < kCars; ++i) pits.request(i);
            pits.before(*field, in);
            field->step(*session, in);
            pits.after(*session, *field);
            size_t done = 0;
            for (size_t i = 0; i < kCars; ++i) {
                const int kind = field->kind(i);
                const bool in_pits = kind >= 2 && kind <= 4;
                if (in_pits && entered[i] < 0) entered[i] = step;
                if (!in_pits && entered[i] >= 0 && left[i] < 0) left[i] = step;
                done += left[i] >= 0;
                const auto& body = session->body(i);
                const bool touch = in_pits && body.car_hit != 0;
                if (touch && !touching[i]) {
                    // (one leaving beside a car of the race, nobody of the lane near: joining the track)
                    bool race_near = false, lane_near = false;
                    for (size_t j = 0; j < kCars; ++j) {
                        const auto &a = session->record(i).pos, &b = session->record(j).pos;
                        if (j != i && std::hypot(a.x.host() - b.x.host(), a.y.host() - b.y.host()) < 7.0f) (field->kind(j) >= 2 && field->kind(j) <= 4 ? lane_near : race_near) = true;
                    }
                    if (kind == 4 && race_near && !lane_near) ++merging;
                    else ++(pits.in_stretch(i, field->lines().lap()) ? touches : at_entry); // (still at the race's speed there, off its line)
                    if (trace)
                        std::printf("    %6.2f s car %zu kind %d box %d at %.1f (%.1f km/h) touches car %d kind %d box %d at %.1f hold %d\n", step / 60.0, i, kind, int(pits.car(i).box),
                                    session->cars()[i].course_v, session->cars()[i].speed * 3.6, int(body.other), body.other >= 0 ? field->kind(size_t(body.other)) : -1,
                                    body.other >= 0 ? int(pits.car(size_t(body.other)).box) : 0, body.other >= 0 ? session->cars()[size_t(body.other)].course_v : 0.0f,
                                    body.other >= 0 ? int(pits.car(size_t(body.other)).hold) : 0);
                }
                touching[i] = touch ? 30 : std::max(touching[i] - 1, 0);
                if (in_pits && session->cars()[i].speed < -0.3f) ++reversed[i];
                const float yaw = session->record(i).heading.host();
                if (pits.car(i).hold > 0) {
                    const auto& box = field->lines().line(sim::ai::CourseLines::kPitStop)[size_t(pits.car(i).box)];
                    if (!held[i]) fastest_in = std::max(fastest_in, speed_before[i]), crooked = std::max(crooked, std::fabs(std::remainder(yaw - box.heading, 6.2831853f))), widest = std::max(widest, std::hypot(box.x - session->record(i).pos.x.host(), box.y - session->record(i).pos.y.host()));
                    else sharpest = std::max(sharpest, std::fabs(std::remainder(yaw - yaw_before[i], 6.2831853f)));
                    if (pits.car(i).hold == 0x285) askew = std::max(askew, std::fabs(std::remainder(yaw - box.heading, 6.2831853f)));
                }
                held[i] = pits.car(i).hold > 0, yaw_before[i] = yaw, speed_before[i] = session->cars()[i].speed;
                if (pits.car(i).hold > 0)
                    for (size_t j = 0; j < i; ++j) shared += pits.car(j).hold > 0 && pits.car(j).box == pits.car(i).box;
            }
            if (done == kCars) break;
        }
        int served = 0, out = 0, longest = 0;
        for (size_t i = 0; i < kCars; ++i) {
            served += pits.stops(i) == 1 && pits.car(i).service == 0, out += left[i] >= 0, back += reversed[i];
            if (left[i] >= 0) longest = std::max(longest, left[i] - entered[i]);
            if (trace) std::printf("    car %zu: in %.1f s, out %.1f s, reversed %d steps, stops %d\n", i, entered[i] / 60.0, left[i] / 60.0, reversed[i], pits.stops(i));
        }
        const auto& stop = field->lines().line(sim::ai::CourseLines::kPitStop);
        std::printf("  %d boxes, %.1f m apart\n", field->lines().pit_boxes(), stop[4].dist - stop[3].dist);
        std::printf("  %s: %d of %zu served, %d back out by %.0f s, longest visit %.0f s; %d contacts (%d more turning off the track, %d joining it), %d steps reversing, %d steps sharing a box\n", course.c_str(), served, kCars, out,
                    step / 60.0, longest / 60.0, touches, at_entry, merging, back, shared);
        std::printf("  at the box at %.2f m/s, %.3f rad askew and %.2f m off at most, turned %.4f rad a step at most, %.4f off as the work begins\n", fastest_in, crooked, widest, sharpest, askew);
        // (the program's own: 6.7 m/s to nothing, turned at once)
        if (ours) CHECK(fastest_in < 1.5f && sharpest < 0.012f && askew < 0.01f && widest < 0.5f);
        CHECK(resumed && served == int(kCars) && out == int(kCars));
        CHECK(field->lines().pit_boxes() == std::max(int(kCars / 2), ours ? 6 : 0));
        if (ours) CHECK(stop[4].dist - stop[3].dist < 13.0f);
        CHECK(touches == 0 && back == 0 && shared == 0);
    }
}

TEST(ai_pits_full_field_trialmt_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const char* course = std::getenv("GT4R_PIT_COURSE"); // (any other by hand)
    full_field_pits(disc, course ? course : "trialmt");
}

TEST(ai_pits_full_field_deepforest_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    full_field_pits(disc, "deepforest");
}

TEST(ai_pits_close_boxes_trialmt_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const char* course = std::getenv("GT4R_PIT_COURSE"); // (any other by hand)
    full_field_pits(disc, course ? course : "trialmt", true);
}

TEST(ai_pits_close_boxes_six_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const char* course = std::getenv("GT4R_PIT_COURSE");
    full_field_pits(disc, course ? course : "deepforest", true, 6);
}

// Other sizes of car, and one alone, which comes down the lane at its full speed.
TEST(ai_pits_close_boxes_cars_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const char* course = std::getenv("GT4R_PIT_COURSE");
    for (const char* car : {"civic_1500_25i_3d_83", "ram_1500_hemi_4cab_04", "s500_63"}) {
        std::printf("  %s\n", car);
        full_field_pits(disc, course ? course : "deepforest", true, 1, car);
        full_field_pits(disc, course ? course : "deepforest", true, 6, car);
    }
}

// Half as many boxes as cars on every circuit whose lane has room for them, apart from each other and clear of the lane.
TEST(ai_pits_boxes_all_circuits_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    auto db = sim::ai::open_specdb(*disc);
    const auto tables = sim::ai::Tables::load(sim::Program::load(*disc));
    const db::RaceEvents events(db, [&](const std::string& path) -> std::optional<Bytes> {
        const auto* file = disc->volume().find(path);
        return file ? std::optional<Bytes>(disc->volume().read(*file)) : std::nullopt;
    });
    int circuits = 0, full20 = 0, full32 = 0;
    for (const auto& course : db.courses()) {
        if (events.course_cars(course.label) < 6) continue;
        const auto* file = disc->volume().find("crs/" + course.label);
        const auto data = sim::ai::Field::read(*disc, course.label);
        if (!file || !data) continue;
        const Bytes bytes = disc->volume().read(*file);
        const auto parsed = course::CourseFile::parse(bytes);
        const auto road = course::Runway::parse(parsed.section(bytes, course::kSlotRunway));
        const sim::RoadGround ground(road);
        const sim::ai::CourseLines native(*data, ground, tables);
        if (native.pit_boxes() == 0) continue;
        ++circuits;
        CHECK(!native.adaptive_pits());
        for (size_t cars : {size_t(20), size_t(32)}) {
            const sim::ai::CourseLines lines(*data, ground, tables, cars);
            const int boxes = lines.pit_boxes();
            CHECK(boxes >= native.pit_boxes() && boxes <= int(cars / 2));
            (cars == 20 ? full20 : full32) += boxes == int(cars / 2);
            const auto& stop = lines.line(sim::ai::CourseLines::kPitStop);
            CHECK(stop.size() >= size_t(boxes) + 6);
            float least = 1000;
            for (int i = 1; i < boxes; ++i) least = std::min(least, std::hypot(stop[size_t(3 + i)].x - stop[size_t(2 + i)].x, stop[size_t(3 + i)].y - stop[size_t(2 + i)].y));
            CHECK(least >= 7.0f);
            if (boxes < int(cars / 2) || least < 12) std::printf("  %s: %zu cars, %d boxes, %.1f m apart\n", course.label.c_str(), cars, boxes, least);
        }
    }
    std::printf("  %d circuits: %d with 10 boxes for 20 cars, %d with 16 for 32\n", circuits, full20, full32);
    CHECK(circuits >= 8);
}

// The player's own visit: a pad car drives onto the lane, its driver takes it to its box and out again.
struct PlayerVisit {
    int boxes = 0, box = 0, walls = 0;
    bool stopped = false, out = false;
    float off = 0; // metres beside its box at the stop
    double seconds = 0;
};
// `busy`: every other car is asked in as well; `wait`: steps the player's stands at the start, to come later.
static PlayerVisit player_visit(Disc* disc, const std::string& course, size_t cars, bool busy, int wait) {
    std::vector<std::string> labels;
    std::vector<size_t> computer;
    for (size_t i = 0; i < cars; ++i) labels.push_back(i % 2 ? "nsx_r_02" : "lancer_evo8_gsr_03"), computer.push_back(i);
    auto session = sim::Session::open(*disc, course, labels);
    auto field = sim::ai::Field::open(*disc, course, *session, computer);
    sim::ai::PitRace race;
    race.pit_menu = false;
    sim::ai::PitStops pits(*field, sim::Program::load(*disc), cars, sim::ai::session_pit_hooks(*session), race);
    PlayerVisit v;
    const auto& stop = field->lines().line(sim::ai::CourseLines::kPitStop);
    v.boxes = field->lines().pit_boxes(), v.box = pits.car(0).box;
    std::vector<race::CarInput> in(cars);
    for (int k = 0; k < sim::Session::kHoldSteps; ++k) field->hold(in), session->hold_once(in);
    for (size_t i = 0; i < (busy ? cars : 1); ++i) pits.request(i);
    int entered = -1;
    bool by_hand = false, touching = false;
    const float mouth = stop[1].dist;
    for (int step = 0; step < 60 * 420; ++step) {
        pits.before(*field, in);
        if (step < wait) session->set_pit_hold(0, 2);
        field->step(*session, in);
        pits.after(*session, *field);
        const int kind = field->kind(0);
        // His driver has him up to the lane's mouth, he crosses it himself.
        if (kind == 2 && !by_hand && entered < 0 && field->pit_distance(0) > mouth - 3.0f) {
            by_hand = true, field->set_control(0, 0), field->pit_return(0), pits.car(0) = {}, pits.car(0).box = gt3r::s8(v.box);
            continue;
        }
        if (by_hand && kind == 0 && entered < 0) {
            in[0].brake = 0;
            if (field->pit_distance(0) > mouth + 200.0f) break;
        }
        if (by_hand && kind == 2 && entered < 0) entered = step;
        if (entered < 0) continue;
        if (kind < 2 || kind > 4) {
            v.out = true, v.seconds = (step - entered) / 60.0;
            break;
        }
        const bool wall = session->body(0).wall_hit != 0;
        v.walls += wall && !touching, touching = wall;
        if (!v.stopped && pits.car(0).hold > 0) {
            v.stopped = true, v.box = pits.car(0).box;
            const auto& b = stop[size_t(v.box)];
            const auto& r = session->record(0);
            v.off = std::hypot(r.pos.x.host() - b.x, r.pos.y.host() - b.y);
        }
    }
    return v;
}

// Deep Forest's last box, the player's, lay behind the wall where the bays end; and in a full lane a car leaving and the one
// served ahead of it waited for each other. GT4R_PIT_COURSE (a list) and GT4R_PIT_CARS: others.
TEST(ai_pits_player_visit_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    const char* courses = std::getenv("GT4R_PIT_COURSE"), *size = std::getenv("GT4R_PIT_CARS");
    std::stringstream list(courses ? courses : "deepforest");
    const size_t cars = size ? size_t(std::atoi(size)) : 24;
    for (std::string course; std::getline(list, course, ',');)
        for (const auto& [busy, wait] : {std::pair<bool, int>{false, 0}, {true, 900}}) {
            const PlayerVisit v = player_visit(disc, course, cars, busy, wait);
            std::printf("  %s, %zu cars%s: box %d of %d, %s, %.1f m off, %d walls, %.0f s\n", course.c_str(), cars, busy ? ", a full lane" : "", v.box - 2, v.boxes,
                        !v.stopped ? "no stop" : v.out ? "out again" : "never out", v.off, v.walls, v.seconds);
            CHECK(v.stopped && v.out && v.walls == 0 && v.off < 3.0f);
        }
}

TEST(pit_collision_release) {
    using namespace sim::collide;
    course::Runway road;
    sim::RoadGround ground(road);
    Walls walls(road, ground);
    std::vector<Body> bodies(2);
    std::vector<CarIn> inputs(2);
    for (size_t i = 0; i < 2; ++i) {
        build(bodies[i], int(i), F(2.f), F(2.f), F(2.f), F(1200.f), F(1600.f));
        inputs[i].dt = F(1.f / 60);
    }
    pair_tables(bodies);
    // Car 0 has a point held against car 1 as car 1 enters the lane.
    auto& point = bodies[0].p[0];
    point.flags = 2, point.other = 1;
    inputs[1].pit_lane = true;
    step_all(bodies, inputs, walls);
    CHECK(!(point.flags & 2));
    CHECK(bodies[0].enabled && !bodies[1].enabled);
    // Still inside the other car at exit. A crossing at right angles also overlaps.
    inputs[1].pit_lane = false;
    step_all(bodies, inputs, walls);
    CHECK(!bodies[1].enabled && bodies[1].pit_ghost);
    bodies[1].have_points = 0, bodies[1].heading = F(1.5707963f), bodies[1].cx = F(2.5f);
    step_all(bodies, inputs, walls);
    CHECK(!bodies[1].enabled);
    // Just clear of the other car, even though the bounding circles still overlap.
    bodies[1].have_points = 0, bodies[1].cx = F(3.1f);
    step_all(bodies, inputs, walls);
    CHECK(bodies[1].enabled && !bodies[1].pit_ghost);
    inputs[1].ghost = true;
    step_all(bodies, inputs, walls);
    CHECK(!bodies[1].enabled && !bodies[1].pit_ghost);
}

TEST(pit_collision_keeps_walls) {
    using namespace sim::collide;
    course::Runway road;
    road.wall_vertices = {{{1.1f, 2, 10}, 2}, {{1.1f, 2, -10}, 0xffff}};
    road.wall_indices = {0};
    road.triangles.resize(1);
    road.triangles[0].flags = 1u << 24;
    sim::RoadGround ground(road);
    Walls walls(road, ground);
    std::vector<Body> bodies(1);
    Body& b = bodies[0];
    build(b, 0, F(2.f), F(2.f), F(2.f), F(1200.f), F(1600.f));
    b.hint = 0, b.cz = F(2.5f), b.cvx = F(10.f), b.cvy = F(30.f);
    std::vector<CarIn> inputs(1);
    inputs[0].dt = F(1.f / 60), inputs[0].pit_lane = true;
    std::vector<Hit> hits;
    step_all(bodies, inputs, walls, &hits);
    CHECK(!b.enabled && !hits.empty() && hits.front().kind == 0);
}

// The pit mark is on the car, including a remote pose. A request or the AI's approach alone is still solid.
TEST(ai_pits_contact_scope) {
    Disc* disc = test::known_gt4_disc();
    if (!disc) SKIP("needs the Gran Turismo 4 disc (GT4R_DISC)");
    for (size_t count : {6u, 7u}) {
        const std::vector<std::string> labels(count, "ka_01");
        for (bool current : {false, true}) {
            sim::Session::Options options;
            options.pit_ghosting = current;
            auto session = sim::Session::open(*disc, "tsukuba", labels, &options);
            const bool ghost = current && count > 6;
            auto remote = session->solo(1);
            session->set_posed(1, true);
            const auto mark = [](sim::Session& s, size_t i, size_t wheels, u8 kind) {
                auto c = s.record(i);
                c.x535 = u8((wheels ? 0x10 : 0) | (kind == 2 ? 8 : 0)), c.driver_kind = kind;
                for (size_t w = 0; w < c.g.size(); ++w) {
                    c.g[w].flags = w < wheels ? 3 : 0; // wet pit pavement
                    c.g[w].miss = 0;
                }
                s.load_state(i, c, s.gt4_record(i));
            };
            for (size_t wheels = 0; wheels < 4; ++wheels) {
                mark(*session, 0, wheels, 0);
                CHECK(!session->in_ghost_zone(0));
            }
            mark(*session, 0, 4, 0); // the player on the pit surface
            mark(*remote, 0, 4, 4); // a remote car leaving
            mark(*session, 2, 2, 2); // requested and straddling the edge, still solid
            mark(*session, 3, 0, 3); // lifted off the surface for service
            mark(*session, 4, 4, 0);
            auto missed = session->record(4);
            missed.g[2].miss = 1; // a missed query can retain the previous flags
            session->load_state(4, missed, session->gt4_record(4));
            session->pose(1, *remote);
            session->step_once({});
            for (size_t i : {0u, 1u, 3u}) {
                CHECK(session->body(i).pit_ghost == ghost);
                CHECK(bool(session->body(i).enabled) != ghost);
                CHECK(!session->record(i).ghost);
            }
            CHECK(session->body(2).enabled && session->body(4).enabled);
            mark(*remote, 0, 1, 4);
            session->pose(1, *remote);
            session->step_once({});
            CHECK(session->body(1).pit_ghost == ghost); // keep the last wheel on exit
            mark(*remote, 0, 0, 0);
            session->pose(1, *remote);
            session->step_once({});
            CHECK(!session->body(1).pit_ghost && session->body(1).enabled);
        }
    }
}
