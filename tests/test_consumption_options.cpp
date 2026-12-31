#include "menu_run_flow.h"
#include "gt4r/app/consumption_options.h"

TEST(consumption_native_options_disc) {
    if (test::discs().empty()) SKIP("set GT4R_DISC");
    for (const auto& disc : test::discs()) {
        if (disc->info().game != Game::GT4) continue;
        for (const char* name : {"RaceRoot", "ArcadeRoot"}) {
            Flow f(*disc);
            CHECK(f.boot_to_title(true));
            f.rt->start_project("option");
            f.rt->settle();
            const auto root = f.rt->project_value().as<menu::LiveWidget>();
            const auto page = root ? root->child(name) : nullptr;
            CHECK(page);
            if (!page) continue;
            gt3r::IniDocument config;
            ConsumptionOptions options;
            int saved = 0;
            auto tidy = [&] { options.tidy(*f.rt, config, [&] { ++saved; }); };
            f.rt->open_page(page, true);
            f.rt->settle();
            tidy();
            f.frames(20);
            tidy();
            const auto pane = page->child("Pane");
            const auto tire_row = pane->child("TireWearRate");
            CHECK(tire_row);
            if (!tire_row) continue;
            const auto tires = tire_row->child("OptionMenu");
            const auto fuel = pane->child("FuelRate")->child("OptionMenu");
            if (std::string(name) == "ArcadeRoot") CHECK(!pane->child("TireDamage") || !pane->child("TireDamage")->visible());
            f.rt->set_focus(*page, tires);
            f.press({menu::Key::Accept, menu::Key::Down, menu::Key::Down, menu::Key::Down, menu::Key::Down, menu::Key::Accept});
            CHECK(tires->index() == 4); // 2x
            CHECK(saved == 0);
            f.rt->set_focus(*page, pane->child("Buttons")->child("Cancel"));
            f.press({menu::Key::Accept});
            tidy();
            CHECK(saved == 0 && config.sections().empty());
            f.rt->open_page(page, true);
            f.rt->settle();
            tidy();
            CHECK(tires->index() == 0);
            f.rt->set_focus(*page, fuel);
            f.press({menu::Key::Accept, menu::Key::Down, menu::Key::Accept}); // Off, independently
            tidy();
            CHECK(pane->child("FuelLoad")->child("OptionMenu")->insensitive()); // (no fuel burned, none to start with)
            f.rt->set_focus(*page, pane->child("Buttons")->child("OK"));
            f.press({menu::Key::Accept});
            const auto value = race::Consumption::load(config, std::string(name) == "RaceRoot" ? "races" : "arcade");
            CHECK(saved == 1 && value.tires == -1 && value.fuel == 0 && f.clean());
            const auto bounds = pane->screen_rect();
            CHECK(bounds.y >= 0 && bounds.y + bounds.h < 438);
            if (std::string(name) != "RaceRoot") continue;
            // From an event's page: its own section, kept only while it differs from the GT mode's.
            const auto event = [&](bool change) {
                f.rt->open_page(page, true);
                f.rt->settle();
                options.tidy(*f.rt, config, [&] { ++saved; }, false, "event.test");
                if (change) pane->child("TimeOfDay")->child("OptionMenu")->set("index", script::Value::integer(8));
                else pane->child("TimeOfDay")->child("OptionMenu")->set("index", script::Value::integer(0));
                pane->child("TimeSpeed")->child("OptionMenu")->set("index", script::Value::integer(change ? race::speed_index(1) : 0));
                f.rt->set_focus(*page, pane->child("Buttons")->child("OK"));
                f.press({menu::Key::Accept});
                options.tidy(*f.rt, config, [&] { ++saved; }, false, "event.test");
            };
            event(true);
            const auto own = race::Conditions::load(config, "event.test", "races");
            CHECK(own.clock() == 1.0f && config.get("event.test", "time_speed").value_or("") == "1"); // (real time)
            CHECK(own.time == 8 && own.hour() == 22.0f && race::Conditions::load(config, "races").time == 0);
            event(false);
            CHECK(!config.get("event.test", "time_of_day") && !config.get("event.test", "fuel_consumption_rate"));
        }
    }
}
