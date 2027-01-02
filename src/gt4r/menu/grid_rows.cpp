#include "gt4r/menu/grid_rows.h"

#include "gt4r/menu/game.h"
#include "gt4r/menu/project.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace gt4r::menu {

namespace {

constexpr float kBelow = 480;                // under the screen
constexpr double kSlide = 0.25, kLate = 0.03; // a row's way in, each after the one above it (seconds)

std::shared_ptr<LiveWidget> row_of(const LiveWidget& page, int k) { return page.child("Grid" + std::to_string(k)); }

void place(LiveWidget& row, const char* what, float now, float v) {
    if (now != v) row.set_property(what, script::Value::number(v));
}

// Arcade normally starts the player last. In just the two Quick Tune functions, read playerGridNumber
// in place of numberOfEntries - 1. Retail reads an attribute in two steps, the online test in one.
// Keep the instruction positions so jumps still land in the same places.
void use_player_grid_number(const std::shared_ptr<script::Function>& fn) {
    using script::Op;
    if (!fn || !fn->code) return;
    const auto& ops = fn->code->instructions;
    for (size_t i = 0; i < ops.size(); ++i) {
        if (ops[i].text != "numberOfEntries") continue;
        size_t next = i + 1;
        if (ops[i].op == Op::AttributePush && next < ops.size() && ops[next].op == Op::Eval) ++next;
        else if (ops[i].op != Op::AttributeEval) continue;
        if (next + 1 >= ops.size() || ops[next].op != Op::IntConst || ops[next].value != 1 ||
            ops[next + 1].op != Op::BinaryOperator || ops[next + 1].text != "-") continue;
        auto code = std::make_shared<script::Code>(*fn->code);
        code->instructions[i].text = "playerGridNumber";
        code->instructions[next].op = code->instructions[next + 1].op = Op::Nop;
        fn->code = std::move(code);
        return;
    }
}

} // namespace

void set_quick_tune_row(script::Vm& vm, const QuickWork& work) {
    const int player = work.get("playerGridNumber");
    const int count = std::min(work.get("numberOfEntries"), work.page_rows);
    if (count <= 1 || player < 0 || player >= count - 1) return;
    use_player_grid_number(vm.lookup("QuickArcadeProject::ArcadeRoot::updateMyCarInfo").as<script::Function>());
    use_player_grid_number(vm.lookup("QuickArcadeProject::QuickTunePopup::store").as<script::Function>());
}

void add_grid_rows(LiveWidget& project, QuickWork& work) {
    const int cars = int(work.rows.size());
    work.page_rows = kGridRows;
    if (cars <= kGridRows) return;
    for (const std::shared_ptr<LiveWidget>& page : project.children) {
        const std::shared_ptr<LiveWidget> last = row_of(*page, kGridRows);
        if (!last || !last->data.rect("geometry") || !page->child("ColumnBack")) continue;
        // (before the widget after the rows: the layout's order of drawing)
        const auto at = std::find(page->children.begin(), page->children.end(), last);
        const std::shared_ptr<LiveWidget> after = at + 1 != page->children.end() ? *(at + 1) : nullptr;
        for (int k = kGridRows + 1; k <= cars; ++k) {
            const std::shared_ptr<LiveWidget> row = last->copy();
            row->name = "Grid" + std::to_string(k);
            row->set_property("name", script::Value::string(row->name));
            row->set_property("y", script::Value::number(kBelow));
            if (const std::shared_ptr<LiveWidget> number = row->child("GridNumber")) {
                number->set_property("text", script::Value::string(std::to_string(k)));
                if (k > 9) // (two digits in the column's width)
                    for (const char* scale : {"scale_x", "scale_y"}) number->set_property(scale, script::Value::number(number->data.number(scale, 1) * 0.75f));
            }
            page->append(row, after.get());
        }
        work.page_rows = cars;
    }
}

void add_grid_figures(Runtime& rt, LiveWidget& project, const QuickWork& work) {
    if (std::none_of(work.rows.begin(), work.rows.end(), [](const QuickRow& r) { return r.race_tire >= 0; })) return;
    struct Page {
        const char* name;
        float at, step, points; // the first column, their width; the points' column (0: none)
    };
    static constexpr Page kPages[] = {{"RaceEventRoot", 380, 60, 0}, {"ChampionshipRoot", 353, 51, 506}};
    static constexpr const char* kColumns[] = {"PS", "KG", "Tire"};
    static constexpr const char* kTires[] = {"Economy", "Comfort", "Street", "SprortsHard", "SprortsMedium", "SprortsSoft", "RacingSuperHard",
                                             "RacingHard", "RacingMedium", "RacingSoft", "RacingSuperSoft", "Dirt", "Snow"}; // (the disc's spelling)
    Project* files = nullptr;
    const std::shared_ptr<LiveWidget> arcade = rt.borrowed_page("quick-arcade", "ArcadeRoot", files);
    const std::shared_ptr<LiveWidget> model = arcade ? row_of(*arcade, 1) : nullptr;
    if (!model || !files) return;
    const auto word = [&](const std::string& key) {
        const std::string* t = files->text().find(files->module_name() + "::ArcadeRoot", key);
        return t ? *t : std::string();
    };
    const auto put = [](const std::shared_ptr<LiveWidget>& face, const char* what, float v) { face->set_property(what, script::Value::number(v)); };
    for (const Page& p : kPages) {
        const std::shared_ptr<LiveWidget> page = project.child(p.name);
        if (!page || !page->child("ColumnBack") || page->child("PS")) continue;
        const std::optional<Rect> back = page->child("ColumnBack")->data.rect("geometry");
        const auto column = [&](const LiveWidget& from, int k, float x0, const std::string& text) {
            const std::shared_ptr<LiveWidget> source = from.child(kColumns[k]);
            if (!source) return std::shared_ptr<LiveWidget>();
            const std::shared_ptr<LiveWidget> face = source->copy();
            std::erase_if(face->data.properties, [](const Property& q) { return q.name == "key" || q.name == "key_page"; });
            put(face, "x", x0 + p.at + p.step * float(k)), put(face, "width", p.step);
            face->set_property("text", script::Value::string(text));
            return face;
        };
        const std::shared_ptr<LiveWidget> rows = row_of(*page, 1);
        for (int k = 0; k < 3; ++k) {
            const std::string title = k == 0 ? rt.game().power_unit().name : word(k == 1 ? "grid_text_weight" : "grid_text_tire");
            if (const auto face = column(*arcade, k, back ? back->x : 0, title)) page->append(face, rows.get());
        }
        if (const auto points = page->child("Point"); points && p.points > 0) put(points, "x", (back ? back->x : 0) + p.points), put(points, "width", 54);
        for (int i = 1; const std::shared_ptr<LiveWidget> row = row_of(*page, i); ++i) {
            if (const auto name = row->child("CarName"))
                if (const auto r = name->data.rect("geometry")) put(name, "width", p.at - r->x - 4);
            if (const auto points = row->child("Point"); points && p.points > 0) put(points, "x", p.points), put(points, "width", 54);
            if (size_t(i) > work.rows.size()) continue;
            const QuickRow& q = work.rows[size_t(i - 1)];
            const std::string texts[3] = {q.race_ps > 0 ? std::to_string(std::lround(double(q.race_ps) * rt.game().power_unit().factor)) : "--",
                                          q.race_kg > 0 ? std::to_string(q.race_kg) : "--",
                                          q.race_tire >= 0 && q.race_tire < 13 ? word(std::string("tire_short_name_") + kTires[q.race_tire]) : "--"};
            for (int k = 0; k < 3; ++k)
                if (const auto face = column(*model, k, 0, texts[k])) row->append(face);
        }
    }
}

double step_grid_time(double seconds, int cars, int way) {
    if (cars <= kGridRows || way == 0) return seconds;
    const int turns = (cars + kGridRows - 1) / kGridRows;
    const double wait = turns > 2 ? kGridTurnShort : kGridTurn;
    const int turn = int(seconds / wait) % turns;
    return wait * (turns + (turn + (way > 0 ? 1 : turns - 1)) % turns);
}

void turn_grid_rows(Runtime& rt, double seconds) {
    for (const std::shared_ptr<LiveWidget>& page : rt.open_pages()) {
        if (!row_of(*page, kGridRows + 1)) continue;
        int cars = kGridRows + 1;
        while (row_of(*page, cars + 1)) ++cars;
        const int turns = (cars + kGridRows - 1) / kGridRows;
        const double wait = turns > 2 ? kGridTurnShort : kGridTurn, since = std::fmod(seconds, wait);
        const int turn = int(seconds / wait) % turns;
        // The rows stand under the columns' titles (ColumnBack), one under the other.
        const std::shared_ptr<LiveWidget> titles = page->child("ColumnBack");
        const std::optional<Rect> top = titles ? titles->data.rect("geometry") : std::nullopt;
        for (int k = 1; k <= cars; ++k) {
            const std::shared_ptr<LiveWidget> row = row_of(*page, k);
            const std::optional<Rect> r = row->data.rect("geometry");
            if (!r || !top) continue;
            if (seconds < wait && k <= kGridRows) continue; // (the page's opening slides its first six in itself)
            const int line = (k - 1) % kGridRows;
            const bool shown = (k - 1) / kGridRows == turn;
            const double left = std::clamp(1 - (since - kLate * line) / kSlide, 0.0, 1.0);
            place(*row, "y", r->y, shown ? top->y + top->h + r->h * float(line) : kBelow);
            place(*row, "x", r->x, top->x + (shown ? 640.0f * float(left * left) : 0.0f));
        }
    }
}

} // namespace gt4r::menu
