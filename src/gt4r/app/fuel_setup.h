#pragma once

// The start fuel in the car's settings (docs/specs/fuel.md): ours, a "Fuel" row under Weight Balance with a dialog of its
// own, both copies of the game's widgets (the Weight Balance row and its dialog), so that they look and behave as the
// rest. The litres are kept per car in the configuration ([start_fuel], by the car's label; 0 or nothing: what
// the race takes, sim/fuel_plan.h start_load, and a full tank where no race is at hand).

#include "gt4r/app/app.h"
#include "gt4r/menu/fuel_column.h"
#include "gt4r/menu/game.h"
#include "gt4r/menu/runtime.h"
#include "gt4r/race/fuel_tanks.h"
#include "gt4r/sim/fuel_plan.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace gt4r {

class FuelSetup {
    using V = script::Value;
    using W = std::shared_ptr<menu::LiveWidget>;

public:
    static constexpr const char* kSection = "start_fuel";

    // The litres chosen for a car (0: none chosen).
    static int saved(const gt3r::IniDocument& config, const std::string& car) {
        return std::clamp(std::atoi(config.get(kSection, car).value_or("0").c_str()), 0, 255);
    }

    // Each picture the menus show: `slot` is the garage car they set up; `burns`: whether the race at hand counts fuel. Where it
    // does not, every car runs with none in its tank and the row is out of use. `plan`: the
    // garage car's load for that race and how far a litre goes (none: no race at hand, the garage's page).
    void tidy(App& app, menu::Runtime& rt, int slot, bool burns = true, const std::function<sim::StartLoad()>& plan = {}) {
        menu::LiveWidget* page = rt.current_page();
        if (rt.is_prologue() || !rt.project() || rt.project()->name() != "setting" || !page) return;
        if (const W dialog = dialog_.lock()) {
            if (page == dialog.get()) {
                if (std::exchange(fresh_, false)) fill(*dialog);
                show(*dialog);
                if (const int answer = std::exchange(answer_, 0)) {
                    // (left at the race's own load: nothing chosen, so that the next race has its own too)
                    if (answer > 0) save(app, litres_ == usual_ ? 0 : litres_);
                    rt.close_page(dialog);
                    dialog_.reset();
                }
                return;
            }
            dialog_.reset();
        }
        if (page->name != "SettingRoot") return;
        const W column = find(page->self(), {"ScrollWindow", "clip", "space", "VBox3"});
        const W ballast = column ? column->child("Ballast") : nullptr;
        if (!ballast) return;
        if (!column->child("Fuel")) add_row(*column, *ballast);
        const menu::GameState& g = rt.game();
        const bool garage = slot >= 0 && size_t(slot) < g.garage.size() && g.garage[size_t(slot)].used;
        if (const W row = column->child("Fuel")) {
            row->set_property("visible", V::integer(garage)); // (a garage car's alone)
            const W wrench = row->child("Wrench"), note = row->child("Note");
            wrench->set_state(menu::kInsensitive, !burns);
            wrench->set_property("opacity", V::number(burns ? 1.0f : 0.35f));
            if (burns && garage && plan) {
                plan_ = plan();
                const std::string& car = g.garage[size_t(slot)].car;
                measure(app, car);
                const int chosen = saved(app.config(), car), litres = chosen > 0 ? std::min(chosen, tank_) : plan_.litres;
                text(note, std::to_string(litres) + " L" + (plan_.lap_litres > 0 ? ", " + laps_text(plan_.laps_on(litres)) : ""));
            } else {
                plan_ = {};
                text(note, "Not used in this race");
            }
            note->set_property("visible", V::integer(!burns || (garage && plan)));
        }
        // (the picture behind the column: ours, a row longer, while the row shows)
        if (const W bg = column->child("bg")) {
            if (const auto r = bg->data.rect("geometry"); r && own_h_ <= 0) own_h_ = r->h, own_picture_ = bg->data.text("image_path");
            bg->set_property("image_path", V::string(garage ? menu::kFuelColumn : own_picture_));
            bg->set_property("h", V::number(garage ? float(menu::kFuelColumnHeight) : own_h_));
        }
        if (std::exchange(open_, false) && garage && burns) open(app, rt, slot);
    }

private:
    static W find(W w, std::initializer_list<const char*> path) {
        for (const char* name : path)
            if (w) w = w->child(name);
        return w;
    }
    static void text(const W& w, const std::string& s) {
        if (w) w->set_property("text", V::string(s));
    }
    // The line under the page while the widget has the cursor.
    static void help(const W& w, const std::string& s) {
        if (w) w->set_property("tooltip_key", V::string({})), w->set_property("tooltip_text", V::string(s));
    }
    // A function of ours in a script's place; `stop`: no parent hears of the event.
    static void on(const W& w, const char* name, std::function<void()> call) {
        if (!w) return;
        w->define(name, script::Vm::native("HostFuel", [call = std::move(call)](script::Vm&, const V&, script::Args) {
            if (call) call();
            return V::integer(1);
        }));
    }

    void add_row(menu::LiveWidget& column, const menu::LiveWidget& ballast) {
        const W row = ballast.copy();
        row->parent.reset();
        row->rename("Fuel");
        column.append(row);
        // (the settings page places its rows itself: ours goes one row under Weight Balance)
        if (const auto r = ballast.data.rect("geometry")) row->set_property("y", V::number(r->y + r->h));
        text(row->child("label"), "Fuel");
        const W wrench = row->child("Wrench");
        on(wrench, "onActivate", [this] { open_ = true; });
        help(wrench, "The fuel the car starts a race with.");
        // (beside the wrench, in place of a help line: a row out of use cannot have the cursor)
        const W note = row->child("label")->copy();
        note->parent.reset();
        note->rename("Note");
        row->append(note);
        note->set_property("x", V::number(106)), note->set_property("y", V::number(21)), note->set_property("w", V::number(172));
        text(note, "Not used in this race");
    }

    void measure(App& app, const std::string& car) {
        if (car == car_ || !app.db()) return;
        car_ = car, tank_ = race::fuel_tank_for(*app.db(), car, &estimated_);
    }
    // "about 7 laps", to the half below 10.
    static std::string laps_text(float laps) {
        const int halves = int(laps * 2);
        if (halves >= 20) return "about " + std::to_string(halves / 2) + " laps";
        return halves < 1 ? "under half a lap" : "about " + std::to_string(halves / 2) + (halves % 2 ? ".5" : "") + (halves == 2 ? " lap" : " laps");
    }

    void open(App& app, menu::Runtime& rt, int slot) {
        const menu::GameState& g = rt.game();
        const std::string car = g.garage[size_t(slot)].car;
        measure(app, car);
        if (car != car_) return;
        const menu::LiveWidget* project = rt.current_page()->project();
        const W source = project ? project->child("BallastRoot") : nullptr;
        if (!source || tank_ <= 0) return;
        const W dialog = source->copy();
        // (its name kept: a page's pictures are found by it)
        const W pane = dialog->child("Pane");
        if (!pane || !pane->child("Weight") || !pane->child("Position") || !pane->child("Buttons")) return;
        for (const char* name : {"onInitialize", "onFinalize"}) on(dialog, name, {});
        on(dialog, "onCancel", [this] { answer_ = -1; });
        on(pane->child("Buttons")->child("Cancel"), "onActivate", [this] { answer_ = -1; });
        on(pane->child("Buttons")->child("OK"), "onActivate", [this] { answer_ = 1; });
        text(find(pane, {"Title", "title"}), "Fuel");
        text(find(pane, {"Weight", "Name", "label"}), estimated_ ? "Start fuel (tank estimated)" : "Start fuel");
        text(find(pane, {"Position", "Name", "label"}), "Weight with fuel");

        const int chosen = saved(app.config(), car);
        usual_ = plan_.litres > 0 ? std::min(plan_.litres, tank_) : tank_;
        litres_ = chosen > 0 ? std::min(chosen, tank_) : usual_;
        kg_ = menu::garage_car_weight(rt, slot);
        const W slider = find(pane, {"Weight", "slider"});
        if (!slider) return;
        on(slider, "onValueChanged", {});
        on(slider, "onStepChanged", {});
        help(slider, "The litres the car starts a race with. The laps are an estimate: leave one or two in hand.");
        text(find(slider, {"popup", "min"}), "1 L");
        text(find(slider, {"popup", "max"}), std::to_string(tank_) + " L");
        const W total = find(pane, {"Position", "slider"});
        if (total) {
            total->set_state(menu::kInsensitive, true);
            help(total, "The car's weight with this fuel in the tank.");
            on(total, "onStepChanged", {});
            on(total, "onValueChanged", {});
        }
        dialog_ = dialog, answer_ = 0, fresh_ = true;
        rt.open_page(dialog, false);
    }

    // The slider's range and value, once the page is open.
    void fill(const menu::LiveWidget& dialog) const {
        const W slider = find(dialog.child("Pane"), {"Weight", "slider"});
        if (!slider) return;
        // (a bar as the game's own sets one up, its ends the tank's: menu/widget_classes.cpp bar_init)
        for (const auto& [name, v] : {std::pair{"bar_ready", 1}, std::pair{"horizontal", 1}, std::pair{"step", 1},
                                      std::pair{"min", 1}, std::pair{"max", tank_}, std::pair{"display_min", 1},
                                      std::pair{"display_max", tank_}, std::pair{"value", litres_},
                                      std::pair{"current_value", litres_}, std::pair{"repeat_start", litres_}})
            slider->set_property(name, V::number(float(v)));
        if (const W popup = slider->child("popup")) popup->set_property("visible", V::integer(0));
    }

    void show(const menu::LiveWidget& dialog) {
        const W pane = dialog.child("Pane");
        const W slider = find(pane, {"Weight", "slider"}), total = find(pane, {"Position", "slider"});
        if (!slider) return;
        litres_ = std::clamp(int(std::lround(slider->data.number("value"))), 1, std::max(tank_, 1));
        const std::string litres = std::to_string(litres_) + " L";
        const int fuel = int(std::lround(float(litres_) * 0.74f)); // (the sim's kilograms a litre)
        const std::string all = std::to_string(kg_ + fuel) + " kg";
        text(slider->child("label"), litres);
        if (plan_.lap_litres > 0)
            text(find(pane, {"Weight", "Name", "label"}), "Fuel: " + laps_text(plan_.laps_on(litres_)) + (plan_.laps > 0 ? " (race: " + std::to_string(plan_.laps) + ")" : ""));
        text(find(slider, {"popup", "pinch", "value"}), litres);
        if (total) text(total->child("label"), all);
    }

    void save(App& app, int litres) const {
        app.config().set(kSection, car_, std::to_string(litres));
        app.save_config();
    }

    std::weak_ptr<menu::LiveWidget> dialog_;
    float own_h_ = 0;         // the disc's picture behind the column
    std::string own_picture_;
    std::string car_;
    bool open_ = false, fresh_ = false, estimated_ = false;
    int answer_ = 0; // the dialog's: 1 OK, -1 Cancel
    int tank_ = 0, litres_ = 0, kg_ = 0;
    int usual_ = 0; // the load when nothing is chosen
    sim::StartLoad plan_;
};

} // namespace gt4r
