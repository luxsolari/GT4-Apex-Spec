#pragma once

#include "gt4r/app/native_option_row.h"
#include "gt4r/race/conditions.h"
#include "gt4r/race/consumption.h"

#include <functional>

namespace gt4r {

// The five rows of a race's rates and conditions, copies of a page's own option row: on the Options' Race and Arcade pages and
// on Gran Turismo mode's setting window (app/session_options.h).
struct ConditionRows {
    using V = script::Value;
    using W = std::shared_ptr<menu::LiveWidget>;
    static constexpr const char* names[] = {"TireWearRate", "FuelRate", "TimeOfDay", "TimeSpeed", "FuelLoad"};

    static W control(const W& pane, const char* row) {
        const W r = pane->child(row);
        return r ? r->child("OptionMenu") : nullptr;
    }
    // Adds the rows after `source`'s look, before `before`. False when the page has no such row to copy.
    static bool add(const W& pane, const W& source, const menu::LiveWidget* before) {
        if (!source || !source->child("OptionMenu")) return false;
        W item;
        for (const auto& c : source->child("OptionMenu")->child("popup")->child("vbox")->children)
            if (c->is_composite()) { item = c; break; }
        if (!item) return false;
        const std::vector<std::string> labels(std::begin(race::Consumption::labels), std::end(race::Consumption::labels));
        std::vector<std::string> times, speeds;
        for (int i = 0; i < race::kTimeCount; ++i) times.emplace_back(race::time_name(i));
        for (int i = 0; i < race::kSpeedCount; ++i) speeds.emplace_back(race::speed_name(i));
        native_option_row(pane, source, item, "TireWearRate", "Tire wear", labels, before);
        native_option_row(pane, source, item, "FuelRate", "Fuel consumption", labels, before);
        native_option_row(pane, source, item, "TimeOfDay", "Time of day", times, before);
        native_option_row(pane, source, item, "TimeSpeed", "Time speed", speeds, before);
        native_option_row(pane, source, item, "FuelLoad", "Starting fuel",
                          {std::begin(race::Conditions::load_labels), std::end(race::Conditions::load_labels)}, before);
        return true;
    }
    static bool of_event(const std::string& section) { return section.rfind("event.", 0) == 0; }
    // Puts a section's choices on the rows; what an event does not choose itself, as its author or the GT mode's page does.
    static void show(const W& pane, const gt3r::IniDocument& config, const std::string& section,
                     const std::map<std::string, std::string>& authored = {}) {
        const gt3r::IniDocument shown = of_event(section) ? race::event_conditions(config, section, authored) : gt3r::IniDocument{};
        const auto values = of_event(section) ? race::Consumption::load(shown, "event") : race::Consumption::load(config, section.c_str());
        const auto conditions = of_event(section) ? race::Conditions::load(shown, "event") : race::Conditions::load(config, section);
        const int index[] = {race::Consumption::index(values.tires), race::Consumption::index(values.fuel), conditions.time, conditions.speed,
                             race::Conditions::load_index(conditions.fuel_load)};
        for (size_t i = 0; i < std::size(names); ++i) control(pane, names[i])->set("index", V::integer(index[i]));
    }
    // Starting fuel says nothing where none is burned: with consumption off, or left to a session that counts none.
    static void limit(const W& pane, const std::string& section) {
        const int rate = control(pane, "FuelRate")->index();
        const bool none = section == "event.freerun" || section == "event.practice" || section == "event.photo_drive";
        set_unused(pane->child("FuelLoad"), race::Consumption::rates[std::clamp(rate, 0, race::Consumption::count - 1)] == 0 || (rate == 0 && none));
    }
    static void set_unused(const W& row, bool unused) {
        if (!row) return;
        row->child("OptionMenu")->set_state(menu::kInsensitive, unused);
        row->set_property("opacity", V::number(unused ? 0.4f : 1.0f));
    }
    // Stores the rows' choices. An event left as `usual` (its author's and the GT mode's, section "event") keeps none of its
    // own, so that it follows them.
    static void keep(const W& pane, gt3r::IniDocument& config, const std::string& section, const gt3r::IniDocument& usual) {
        const auto pick = [&pane](const char* row, int count) { return std::clamp(control(pane, row)->index(), 0, count - 1); };
        const std::pair<const char*, std::string> chosen[] = {
            {"tire_wear_rate", race::Consumption::values[pick("TireWearRate", race::Consumption::count)]},
            {"fuel_consumption_rate", race::Consumption::values[pick("FuelRate", race::Consumption::count)]},
            {"time_of_day", race::time_key(pick("TimeOfDay", race::kTimeCount))},
            {"time_speed", std::to_string(int(race::speed_value(pick("TimeSpeed", race::kSpeedCount))))},
            {"fuel_load", std::to_string(race::Conditions::loads[pick("FuelLoad", race::Conditions::load_count)])}};
        const auto rates = race::Consumption::load(usual, "event");
        const auto conditions = race::Conditions::load(usual, "event");
        const std::string usual_values[] = {race::Consumption::values[race::Consumption::index(rates.tires)],
            race::Consumption::values[race::Consumption::index(rates.fuel)], race::time_key(conditions.time),
            std::to_string(int(conditions.clock())), std::to_string(conditions.fuel_load)};
        bool same = of_event(section);
        for (size_t i = 0; i < std::size(chosen); ++i) same = same && chosen[i].second == usual_values[i];
        for (const auto& [key, value] : chosen)
            if (same) config.remove(section, key);
            else config.set(section, key, value);
    }
};

// Native Options -> Race (GT) and Arcade. These pages have Cancel/OK, so commit only on OK.
class ConsumptionOptions {
public:
    // `event`: opened from a Gran Turismo event's page, whose own section the Race page then edits.
    void tidy(menu::Runtime& rt, gt3r::IniDocument& config, const std::function<void()>& save, bool online = false,
              const std::string& event = {}, const std::map<std::string, std::string>& authored = {}) {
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
        // (kept on the widget: the menus, and this page with them, pass between screens and events)
        if (pane->get("gt4r_section").as_string() != section) pane->set_property("gt4r_section", V::string(section)), active_.reset();
        // What the page shows for a section without its own choice, and what an event left alone follows.
        const bool of_event = section.rfind("event.", 0) == 0;
        const gt3r::IniDocument usual = of_event ? race::event_conditions(config, {}, authored) : gt3r::IniDocument{};
        for (const char* key : race::kRaceKeys)
            pane->set_property(std::string("gt4r_usual_") + key, V::string(usual.get("event", key).value_or("")));
        if (active_.lock().get() != page) {
            if (!pane->child("TireWearRate")) {
                const auto source = pane->child("Transmission") ? pane->child("Transmission") : pane->child("TireDamage");
                const auto buttons = pane->child("Buttons");
                if (!buttons || !buttons->child("OK") || !ConditionRows::add(pane, source, buttons.get())) return;
                // The old Arcade tire-damage row is superseded by the rate row; hide it where the page has one.
                if (const auto legacy = pane->child("TireDamage")) legacy->set_property("visible", V::integer(0));
                const auto ok = buttons->child("OK");
                const V accept = ok->handler("onActivate");
                const std::weak_ptr<menu::LiveWidget> weak = pane;
                ok->define("onActivate", script::Vm::native("ConsumptionOptions.OK",
                    [weak, &config, save, accept](script::Vm& vm, const V&, script::Args args) {
                        if (const auto p = weak.lock()) {
                            gt3r::IniDocument base;
                            for (const char* key : race::kRaceKeys)
                                base.set("event", key, p->get(std::string("gt4r_usual_") + key).as_string());
                            ConditionRows::keep(p, config, p->get("gt4r_section").as_string(), base);
                            save();
                        }
                        vm.then_call(accept, std::vector<V>(args.begin(), args.end()), [](script::Vm&, const V& result) { return result; });
                        return V{};
                    }));
            }
            ConditionRows::show(pane, config, section, authored);
            active_ = page->self();
        }
        ConditionRows::limit(pane, section);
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
