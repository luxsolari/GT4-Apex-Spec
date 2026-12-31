// The setting window before a course's Practice, Track Meet, Photo Drive and Event Synthesizer (app/session_options.h).
#include "menu_run_flow.h"
#include "gt4r/app/session_options.h"

namespace {

using K = menu::Key;

// The World Circuits' first course (Tsukuba), on its buttons.
bool on_course(Flow& f, SessionOptions& options, gt3r::IniDocument& config, int& saved) {
    if (!f.gt_mode_with_a_car(5000000)) return false;
    for (u32& unit : f.rt->game().race_units) unit = 2;
    f.map_focus("RealCircuit");
    f.press({K::Accept});
    if (f.page() != "CourseEntryRoot") return false;
    options.tidy(*f.rt, config, [&] { ++saved; });
    f.press({K::Accept});
    return true;
}

} // namespace

TEST(session_options_window_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) SKIP("needs Gran Turismo 4 Spec II (GT4R_DISC)");
    for (const auto& [button, sequence, race] : {std::tuple{"FreeRun", "freerun", "freerun"}, {"Practice", "practice", "practice"},
                                                 {"PhotoDrive", "photo_drive", "photo_drive"}, {"RaceEvent", "solo_event", "eventgen_0000"}}) {
        Flow f(*disc);
        SessionOptions options;
        gt3r::IniDocument config;
        config.set("races", "tire_wear_rate", "3");
        int saved = 0;
        const auto tidy = [&] { options.tidy(*f.rt, config, [&] { ++saved; }); };
        CHECK(on_course(f, options, config, saved));
        const bool synthesizer = std::string(button) == "RaceEvent";
        const s64 credits = f.rt->game().money;
        const std::string own = "event." + std::string(race);
        const auto open = [&] {
            CHECK(f.focus_on(button));
            f.press({K::Accept});
            for (int i = 0; i < 30; ++i) tidy(), f.rt->update();
            CHECK(f.page() == "SettingPopup" && !f.rt->race_request() && f.rt->game().money == credits);
            return f.page() == "SettingPopup";
        };
        if (!open()) continue;
        const auto pane = f.rt->current_page()->child("Pane");
        const auto row = [&](const char* name) { return pane->child(name)->child("OptionMenu"); };
        CHECK(row("TireWearRate")->index() == 5); // (3x, Gran Turismo mode's own)
        CHECK(pane->child("Difficulty")->visible() == synthesizer && pane->child("Laps")->visible() == synthesizer);
        CHECK(f.rt->focused() && f.rt->focused()->shown());
        const auto bounds = pane->screen_rect();
        CHECK(bounds.y >= 0 && bounds.y + bounds.h <= 440);
        // Starting fuel is out of use where none is burned: left to a course's session, or off.
        CHECK(row("FuelLoad")->insensitive() == !synthesizer);
        for (const auto& [rate, unused] : {std::pair{4, false}, {1, true}, {0, !synthesizer}}) {
            row("FuelRate")->set("index", script::Value::integer(rate)), tidy();
            CHECK(row("FuelLoad")->insensitive() == unused);
        }
        // Cancel keeps nothing and costs nothing.
        f.rt->set_focus(*f.rt->current_page(), row("TimeSpeed"));
        f.press({K::Accept, K::Down, K::Down, K::Accept});
        f.press({K::Cancel});
        tidy();
        CHECK(f.page() == "CourseEntryRoot" && saved == 0 && !config.get(own, "time_speed") && f.rt->game().money == credits);
        // Chosen and accepted: kept as this kind's own, then the race the button is for.
        if (!open()) continue;
        CHECK(row("TimeSpeed")->index() == 0);
        f.rt->set_focus(*f.rt->current_page(), row("TimeSpeed"));
        f.press({K::Accept, K::Down, K::Down, K::Accept});
        f.rt->set_focus(*f.rt->current_page(), row("FuelRate"));
        f.press({K::Accept, K::Down, K::Down, K::Down, K::Down, K::Accept});
        CHECK(f.focus_on("OK"));
        for (int i = 0; i < 4 && !f.rt->race_request(); ++i) f.press({K::Accept});
        const auto q = f.rt->race_request();
        CHECK(q.has_value());
        if (!q) continue;
        std::printf("  %s: %s %s, %d saved, %lld paid\n", button, q->sequence.c_str(), q->race.c_str(), saved, (long long)(credits - f.rt->game().money));
        CHECK(q->sequence == sequence && q->race == race && q->course == "tsukuba" && saved == 1);
        CHECK(race::event_section(q->race) == own);
        const auto merged = race::event_conditions(config, own, {});
        CHECK((race::Consumption::load(merged, "event") == race::Consumption{6, 4}));
        CHECK(race::Conditions::load(merged, "event").speed == 2);
        CHECK(config.get("races", "tire_wear_rate").value_or("") == "3" && !config.get("races", "time_speed"));
        CHECK(f.clean());
    }
}

// The page's own checks come before the window: without dirt tires a dirt course's Practice says so and nothing opens. R1 on an
// event keeps its window to the race's length.
TEST(session_options_checks_first_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) SKIP("needs Gran Turismo 4 Spec II (GT4R_DISC)");
    Flow f(*disc);
    SessionOptions options;
    gt3r::IniDocument config;
    int saved = 0;
    CHECK(f.gt_mode_with_a_car(5000000));
    f.map_focus("DirtAndSnow");
    f.press({K::Accept});
    options.tidy(*f.rt, config, [&] { ++saved; });
    f.press({K::Accept});
    CHECK(f.focus_on("FreeRun"));
    f.press({K::Accept});
    CHECK(f.page() == "ConfirmDialog" && f.text_of("message").find("Dirt Tires") != std::string::npos);
    f.press({K::Accept});
    CHECK(f.page() == "CourseEntryRoot" && !f.rt->race_request() && saved == 0 && f.clean());
}

// The one window serves all: after a Practice's it is the Event Synthesizer's again, and on an event (R1) the race length's alone.
TEST(session_options_window_shared_disc) {
    Disc* disc = test::spec_ii_disc();
    if (!disc) SKIP("needs Gran Turismo 4 Spec II (GT4R_DISC)");
    Flow f(*disc);
    SessionOptions options;
    gt3r::IniDocument config;
    int saved = 0;
    const auto tidy = [&] { for (int i = 0; i < 30; ++i) options.tidy(*f.rt, config, [&] { ++saved; }), f.rt->update(); };
    CHECK(on_course(f, options, config, saved));
    const auto pane = f.rt->project_value().as<menu::LiveWidget>()->child("SettingPopup")->child("Pane");
    const auto label = [&] { return pane->child("Button")->child("OK")->child("label")->data.text("text"); };
    CHECK(f.focus_on("FreeRun"));
    f.press({K::Accept}), tidy();
    CHECK(f.page() == "SettingPopup" && !pane->child("Laps")->visible() && label() == "OK");
    f.press({K::Cancel}), tidy();
    CHECK(f.page() == "CourseEntryRoot" && f.focus_on("RaceEvent"));
    f.press({K::Accept}), tidy();
    CHECK(f.page() == "SettingPopup" && pane->child("Laps")->visible() && pane->child("Difficulty")->visible() && label().empty());
    CHECK(pane->child("Title")->child("label")->data.text("text").empty() && pane->child("TimeSpeed")->visible());
    f.press({K::Cancel}), tidy();
    CHECK(f.page() == "CourseEntryRoot");
    script::Vm& vm = f.rt->vm();
    bool ran = false;
    const script::Value go = script::Vm::native("test.go", [&ran](script::Vm&, const script::Value&, script::Args) { ran = true; return script::Value{}; });
    f.rt->queue_function(vm.lookup("GTmodeProject::SettingPopup::open"), {f.rt->context(), go, script::Value::integer(1)}, "the length window");
    tidy();
    CHECK(f.page() == "SettingPopup" && pane->child("LengthMult")->visible());
    for (const char* row : ConditionRows::names) CHECK(!pane->child(row)->visible());
    CHECK(f.focus_on("OK"));
    f.press({K::Accept});
    CHECK(ran && saved == 0 && f.clean());
}

TEST(session_options_sections) {
    CHECK(race::event_section("") == "" && race::event_section("freerun") == "event.freerun");
    CHECK(race::event_section("eventgen_2car_0000") == "event.eventgen_0000" && race::event_section("eventgenlong_0000") == "event.eventgen_0000");
}
