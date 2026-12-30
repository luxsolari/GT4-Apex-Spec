#pragma once

#include "gt4r/app/native_option_row.h"
#include "gt4r/race/conditions.h"
#include "gt4r/race/consumption.h"

#include <functional>

namespace gt4r {

// Native Options -> Race (GT) and Arcade. These pages have Cancel/OK, so commit only on OK.
class ConsumptionOptions {
public:
    // `event`: opened from a Gran Turismo event's page, whose own section the Race page then edits.
    void tidy(menu::Runtime& rt, gt3r::IniDocument& config, const std::function<void()>& save, bool online = false,
              const std::string& event = {}) {
        using V = script::Value;
        const auto page = rt.current_page();
        if (online || rt.is_prologue() || !rt.project() || rt.project()->name() != "option" ||
            !page || (page->name != "RaceRoot" && page->name != "ArcadeRoot")) {
            active_.reset();
            return;
        }
        const auto pane = page->child("Pane");
        if (!pane) return;
        const std::string section = page->name == "ArcadeRoot" ? "arcade" : event.empty() ? "races" : event;
        const std::string fallback = section == event && !event.empty() ? "races" : std::string();
        // (kept on the widget: the menus, and this page with them, pass between screens and events)
        if (pane->get("gt4r_section").as_string() != section) pane->set_property("gt4r_section", V::string(section)), active_.reset();
        if (active_.lock().get() != page) {
            if (!pane->child("TireWearRate")) {
                const auto source = pane->child("Transmission") ? pane->child("Transmission") : pane->child("TireDamage");
                const auto buttons = pane->child("Buttons");
                if (!source || !source->child("OptionMenu") || !buttons || !buttons->child("OK")) return;
                const auto list = source->child("OptionMenu")->child("popup")->child("vbox");
                std::shared_ptr<menu::LiveWidget> item;
                for (const auto& c : list->children) if (c->is_composite()) { item = c; break; }
                if (!item) return;
                const std::vector<std::string> labels(std::begin(race::Consumption::labels), std::end(race::Consumption::labels));
                native_option_row(pane, source, item, "TireWearRate", "Tire wear", labels, buttons.get());
                native_option_row(pane, source, item, "FuelRate", "Fuel consumption", labels, buttons.get());
                std::vector<std::string> times, speeds;
                for (int i = 0; i < race::kTimeCount; ++i) times.emplace_back(race::time_name(i));
                for (int i = 0; i < race::kSpeedCount; ++i) speeds.emplace_back(race::speed_name(i));
                native_option_row(pane, source, item, "TimeOfDay", "Time of day", times, buttons.get());
                native_option_row(pane, source, item, "TimeSpeed", "Time speed", speeds, buttons.get());
                native_option_row(pane, source, item, "FuelLoad", "Starting fuel",
                                  {std::begin(race::Conditions::load_labels), std::end(race::Conditions::load_labels)}, buttons.get());
                // The old Arcade tire-damage row is superseded by the rate row; hide it where the page has one.
                if (const auto legacy = pane->child("TireDamage")) legacy->set_property("visible", V::integer(0));
                const auto ok = buttons->child("OK");
                const V accept = ok->handler("onActivate");
                const std::weak_ptr<menu::LiveWidget> weak = pane;
                ok->define("onActivate", script::Vm::native("ConsumptionOptions.OK",
                    [weak, &config, save, accept](script::Vm& vm, const V&, script::Args args) {
                        if (const auto p = weak.lock()) {
                            const std::string section = p->get("gt4r_section").as_string();
                            const std::string fallback = section.rfind("event.", 0) == 0 ? "races" : "";
                            const auto pick = [&p](const char* row, int count) {
                                return std::clamp(p->child(row)->child("OptionMenu")->index(), 0, count - 1);
                            };
                            const int load = race::Conditions::loads[pick("FuelLoad", race::Conditions::load_count)];
                            const std::pair<const char*, std::string> chosen[] = {
                                {"tire_wear_rate", race::Consumption::values[pick("TireWearRate", race::Consumption::count)]},
                                {"fuel_consumption_rate", race::Consumption::values[pick("FuelRate", race::Consumption::count)]},
                                {"time_of_day", race::time_key(pick("TimeOfDay", race::kTimeCount))},
                                {"time_speed", std::to_string(int(race::speed_value(pick("TimeSpeed", race::kSpeedCount))))},
                                {"fuel_load", std::to_string(load)}};
                            // An event left as the GT mode's own settings keeps none, so that it follows them.
                            bool same = !fallback.empty();
                            const auto rates = race::Consumption::load(config, "races");
                            const auto usual = race::Conditions::load(config, "races");
                            const std::string usual_values[] = {race::Consumption::values[race::Consumption::index(rates.tires)],
                                race::Consumption::values[race::Consumption::index(rates.fuel)], race::time_key(usual.time),
                                std::to_string(int(usual.clock())), std::to_string(usual.fuel_load)};
                            for (size_t i = 0; i < std::size(chosen); ++i) same = same && chosen[i].second == usual_values[i];
                            for (const auto& [key, value] : chosen)
                                if (same) config.remove(section, key);
                                else config.set(section, key, value);
                            save();
                        }
                        vm.then_call(accept, std::vector<V>(args.begin(), args.end()), [](script::Vm&, const V& result) { return result; });
                        return V{};
                    }));
            }
            const bool own = config.get(section, "tire_wear_rate").has_value();
            const auto values = race::Consumption::load(config, own || fallback.empty() ? section.c_str() : fallback.c_str());
            const auto conditions = race::Conditions::load(config, section, fallback);
            pane->child("TimeOfDay")->child("OptionMenu")->set("index", V::integer(conditions.time));
            pane->child("TimeSpeed")->child("OptionMenu")->set("index", V::integer(conditions.speed));
            pane->child("FuelLoad")->child("OptionMenu")->set("index", V::integer(race::Conditions::load_index(conditions.fuel_load)));
            pane->child("TireWearRate")->child("OptionMenu")->set("index", V::integer(race::Consumption::index(values.tires)));
            pane->child("FuelRate")->child("OptionMenu")->set("index", V::integer(race::Consumption::index(values.fuel)));
            active_ = page->self();
        }
        if (const auto bounds = pane->data.rect("geometry")) {
            if (bounds->h > 420.0f) pane->set_property("spacing", V::integer(-4)); // (the Race page's rows close up to fit)
            pane->set_property("y", V::number(std::max(12.0f, (430.0f - bounds->h) / 2)));
        }
        const auto focus = rt.focused();
        if (focus && focus->parent_widget() &&
            (focus->parent_widget()->name == "TireWearRate" || focus->parent_widget()->name == "FuelRate")) {
            const auto tooltip = page->child("ToolTip");
            if (const auto tip = tooltip ? tooltip->child("tip") : nullptr)
                tip->set_property("value", V::string(
                    "Tire wear and fuel consumption. Original keeps the race's rules; Off disables a rate; a positive rate enables or scales it for the next race."));
        }
    }

private:
    std::weak_ptr<menu::LiveWidget> active_;
};

} // namespace gt4r
