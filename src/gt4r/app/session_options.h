#pragma once

#include "gt4r/app/consumption_options.h"
#include "gt4r/menu/race_natives.h"

namespace gt4r {

// Ours: the rates and conditions of a course's Practice, Track Meet, Photo Drive and Event Synthesizer (the base game's Family
// Cup), chosen on Gran Turismo mode's own setting window before the pre-race page. Spec II opens that window (gtmode's
// SettingPopup) for the Event Synthesizer's difficulty and laps; the other three buttons open it here too, with these rows alone.
// A disc without the window keeps its buttons as they are. Each kind keeps its choices in its event's section
// (race::event_section), the one Options -> Race edits from its pre-race page.
class SessionOptions {
    using V = script::Value;
    using W = std::shared_ptr<menu::LiveWidget>;

public:
    void tidy(menu::Runtime& rt, gt3r::IniDocument& config, const std::function<void()>& save) {
        if (rt.is_prologue() || !rt.project() || rt.project()->name() != "gtmode") return;
        const W project = rt.project_value().as<menu::LiveWidget>();
        const W popup = project ? project->child("SettingPopup") : nullptr, pane = popup ? popup->child("Pane") : nullptr;
        const W button = pane ? pane->child("Button") : nullptr, ok = button ? button->child("OK") : nullptr;
        const W course = project ? project->child("CourseEntryRoot") : nullptr;
        if (!ok || !course || !pane->child("AllCategories")) return;
        if (popup_.lock() != popup) {
            if (!ConditionRows::add(pane, pane->child("AllCategories"), button.get())) return;
            popup_ = popup, shown_ = false;
            race_->clear();
            hook_ok(pane, ok, config, save);
            hook(rt, popup, course, "FreeRun", "freerun", "freerun_info", {"sureRiding"});
            hook(rt, popup, course, "Practice", "practice", "practice_info", {"sureRiding", "sureNoOpenModel", "sureNoTestCar"});
            hook(rt, popup, course, "PhotoDrive", "photo_drive", "photo_drive_info", {"sureRiding"});
        }
        if (rt.current_page() != popup.get()) {
            if (shown_) shown_ = false, race_->clear();
            return;
        }
        const bool length = pane->child("LengthMult") && pane->child("LengthMult")->visible(); // (an event's race length alone, R1)
        if (length) race_->clear();
        const bool ours = !race_->empty();
        for (const char* row : ConditionRows::names) pane->child(row)->set_property("visible", V::integer(!length));
        if (ours)
            for (const char* row : {"Difficulty", "Laps", "AllCategories"})
                if (const W r = pane->child(row)) r->set_property("visible", V::integer(0));
        if (!shown_) {
            shown_ = true;
            pane->set_property("spacing", V::integer(0));
            if (const W title = pane->child("Title") ? pane->child("Title")->child("label") : nullptr) { // (no text of ours: its key's again)
                title->set_property("text", V::string(!ours ? "" : *race_ == "freerun" ? "Practice Options"
                                                      : *race_ == "practice" ? "Track Meet Options" : "Photo Drive Options"));
            }
            // The button starts the Event Synthesizer's race; ours goes on to the pre-race page.
            if (const W label = ok->child("label")) label->set_property("text", V::string(ours ? "OK" : ""));
            if (!length) ConditionRows::show(pane, config, section());
        }
        ConditionRows::limit(pane, section());
        // The window's script gives the focus to its first slider, hidden here.
        const auto focus = rt.focused();
        if (ours && focus && !focus->shown()) rt.set_focus(*popup, ConditionRows::control(pane, "TireWearRate"));
        // With more rows than the script's it slides in to the middle of the screen, the Event Synthesizer's nine closed up.
        if (const auto bounds = pane->data.rect("geometry")) {
            if (bounds->h > 400.0f || (!ours && !length)) pane->set_property("spacing", V::integer(-4));
            if (const auto y = rt.vm().member(pane->get("actor"), "gt4r_sourceY"))
                y->set(rt.vm(), V::number(length ? 130.0f : std::max(12.0f, (430.0f - bounds->h) / 2)));
        }
        help(rt, {course, project->child("TopRoot")});
    }

private:
    std::string section() const { return race::event_section(race_->empty() ? "eventgen_0000" : *race_); }

    // OK keeps the rows' choices, then does what the script's does (it runs the function the window was opened with).
    void hook_ok(const W& pane, const W& ok, gt3r::IniDocument& config, const std::function<void()>& save) {
        const V accept = ok->handler("onActivate");
        const std::weak_ptr<menu::LiveWidget> weak = pane;
        ok->define("onActivate", script::Vm::native("SessionOptions.OK",
            [weak, race = race_, &config, save, accept](script::Vm& vm, const V&, script::Args args) {
                if (const W p = weak.lock(); p && p->child(ConditionRows::names[0])->visible()) {
                    ConditionRows::keep(p, config, race::event_section(race->empty() ? "eventgen_0000" : *race),
                                        race::event_conditions(config, {}, {}));
                    save();
                }
                vm.then_call(accept, std::vector<V>(args.begin(), args.end()));
                return V{};
            }));
    }

    // A course's button: the checks its script makes (the car, the credits, the tires), as before the Event Synthesizer's
    // window, then the window; its OK closes it and does what the button did, its Cancel goes back to the course.
    void hook(menu::Runtime& rt, const W& popup, const W& course, const char* name, const char* race, const char* info,
              std::vector<std::string> checks) {
        const W buttons = course->child("Buttons"), unit = buttons ? buttons->child("Unit") : nullptr, b = unit ? unit->child(name) : nullptr;
        if (!b) return;
        const V activate = b->handler("onActivate");
        if (activate.kind != script::Kind::Function) return;
        struct Step {
            V function;
            std::vector<V> args;
        };
        menu::Runtime* r = &rt;
        const std::weak_ptr<menu::LiveWidget> window = popup, page = course;
        b->define("onActivate", script::Vm::native("SessionOptions.open",
            [r, window, page, chosen = race_, activate, race = std::string(race), info = std::string(info), checks](script::Vm& vm, const V&, script::Args a) {
                const std::vector<V> args(a.begin(), a.end());
                const W popup = window.lock(), course = page.lock();
                const V root = r->project_value(), at = menu::widget_value(course), context = args.empty() ? r->context() : args[0];
                const V about = course ? vm.attribute(at, info) : V{};
                // The machine test's courses run "machinetest", with rules of its own.
                if (!popup || !course || about.kind != script::Kind::Object || vm.attribute(at, "page_title").to_string() == "PowerAndSpeed") {
                    vm.then_call(activate, args);
                    return V{};
                }
                auto steps = std::make_shared<std::vector<Step>>();
                for (const std::string& check : checks) steps->push_back({vm.attribute(root, check), {context}});
                steps->push_back({vm.attribute(root, "sureEnoughMoney"), {context, vm.attribute(about, "entrance_fee")}});
                steps->push_back({vm.attribute(root, "checkEntryTire"),
                                  {context, vm.attribute(about, "race_code"), V::string(menu::chosen_course(*r))}});
                const V open = popup->handler("open"), close = popup->handler("close");
                const V go = script::Vm::native("SessionOptions.go", [close, context, activate, args](script::Vm& vm, const V&, script::Args) {
                    vm.then_call(close, {context}, [activate, args](script::Vm& vm, const V&) {
                        vm.then_call(activate, args);
                        return V{};
                    });
                    return V{};
                });
                // Each check in turn; one that fails has told the player why.
                auto next = std::make_shared<std::function<void(script::Vm&, size_t)>>();
                *next = [steps, chosen, race, open, go, context, self = std::weak_ptr(next)](script::Vm& vm, size_t i) {
                    if (i == steps->size()) {
                        *chosen = race;
                        vm.then_call(open, {context, go, V::integer(0)}, [chosen](script::Vm&, const V&) { return V::integer(2); });
                        return;
                    }
                    vm.then_call((*steps)[i].function, (*steps)[i].args, [run = self.lock(), i](script::Vm& vm, const V& passed) {
                        if (passed.truthy()) (*run)(vm, i + 1);
                        return V::integer(2);
                    });
                };
                (*next)(vm, 0);
                return V{};
            }));
    }

    // The help line under the page below the window, for our row with the focus or its open list.
    static void help(menu::Runtime& rt, std::initializer_list<W> pages) {
        const auto focus = rt.focused();
        const menu::LiveWidget* row = focus;
        const bool ok = row && row->name == "OK";
        while (!ok && row && std::none_of(std::begin(ConditionRows::names), std::end(ConditionRows::names), [row](const char* n) { return row->name == n; }))
            row = row->parent_widget();
        if (!row) return;
        static constexpr const char* texts[] = {
            "Tire wear: Original keeps the session's own rules, Off has none, a rate scales it",
            "Fuel consumption: Original keeps the session's own rules, Off uses none, a rate scales it",
            "The time of day at the start, on daytime courses",
            "How fast the clock moves: Off holds the time, Real time is an hour an hour",
            "The fuel in the tank at the start"};
        for (size_t i = 0; i < std::size(texts); ++i)
            if (ok || row->name == ConditionRows::names[i])
                for (const W& page : pages) {
                    const W common = page ? page->child("Common") : nullptr, tips = common ? common->child("ToolTip") : nullptr;
                    if (const W tip = tips ? tips->child("tip") : nullptr) tip->set_property("value", V::string(ok ? "Go on with these settings, kept for the next time" : texts[i]));
                }
    }

    std::weak_ptr<menu::LiveWidget> popup_;                         // the window with our rows
    std::shared_ptr<std::string> race_ = std::make_shared<std::string>(); // the button's event; "" for the Event Synthesizer
    bool shown_ = false;
};

} // namespace gt4r
