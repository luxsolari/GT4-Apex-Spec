// The start fuel in the car's settings (app/fuel_setup.h, menu/fuel_column.h) and races that count no fuel.
#include "menu_run_flow.h"
#include "net_machines.h"

#include "formats/png_writer.h"
#include "gt4r/app/consumption_options.h"
#include "gt4r/menu/fuel_column.h"

#include <cstdlib>
#include <fstream>

// With no fuel counted every car runs on an empty tank and weighs its dry weight, whatever load was chosen for it.
TEST(fuel_off_weighs_nothing_disc) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("set GT4R_DISC");
    test::net::World w(*disc, "tsukuba");
    const std::vector<std::string> labels{"ford_gt_05", "prowler_02", "ford_gt_05"};
    auto entries = w.entries(labels);
    sim::Session::Options o;
    o.hold_steps = 0, o.fuel_rules = sim::kFuelRulesCurrent, o.plan_laps = 5;
    for (auto& e : entries) e.tank_litres = 60, e.start_litres = 50, e.fuel = true;
    entries[2].start_litres = 0, entries[2].plan_fuel = true, entries[2].control = 2;
    sim::Session full(w.db, w.program, w.road, entries, w.row, &o);
    for (auto& e : entries) e.fuel = false;
    sim::Session off(w.db, w.program, w.road, entries, w.row, &o);
    for (size_t i = 0; i < entries.size(); ++i) {
        const float dry = off.record(i).p.mass.host(), now = off.gt4_record(i).chassis.mass.host(), loaded = full.gt4_record(i).chassis.mass.host();
        std::printf("  car %zu: dry %.1f kg, no fuel counted %.1f kg, counted %.1f kg\n", i, double(dry), double(now), double(loaded));
        CHECK(off.fuel(i) == 0 && now == dry && loaded > now);
    }
}

// A texture pack's columns drawn for a 16:9 TV: a tile three quarters as wide, ending at the same place. The pump keeps to it.
TEST(fuel_column_of_a_wide_pack) {
    const auto column = [](u32 dots) {
        gt3r::Tex1::Image p;
        p.width = 1596, p.height = dots * 4, p.original_width = 300, p.original_height = dots;
        p.rgba.resize(size_t(p.width) * p.height);
        for (u32 y = 0; y < p.height; ++y)
            for (u32 x = 0; x < p.width; ++x) p.rgba[size_t(y) * p.width + x] = x < 87 ? 0u : x < 282 ? 0xFF202020u : 0xC0909090u;
        return p;
    };
    const gt3r::Tex1::Image p = menu::fuel_column(column(250), column(298));
    CHECK(p.layout_width() == 300 && p.layout_height() == 298 && p.height == 298 * 4 && p.width == 1600);
    const auto at = [&](float x, float y) { return p.rgba[size_t(y * 4) * p.width + size_t(x * 1600 / 300)]; };
    CHECK(at(10, 272) == 0 && at(14, 272) == 0);           // beside the tile: nothing, as in the rows above
    CHECK(at(18, 272) == 0xFF202020u && at(51.5f, 250) == 0xFF202020u); // the tile
    CHECK(at(53 - 33 * 0.75f, 272) == 0xFFCBB6AAu);        // the pump's body
    CHECK(at(100, 272) == 0xC0909090u);
}

// The column's picture with the row of our own: the disc's rows as they are, the sixth of the column before it, and the pump
// on its tile. GT4R_SHOP_PNG=<folder>: written there.
TEST(fuel_column_picture_disc) {
    Disc* disc = gt4_disc();
    if (!disc) SKIP("set GT4R_DISC to a Gran Turismo 4 disc");
    Flow f(*disc);
    CHECK(f.gt_mode_with_a_car());
    f.rt->start_project("setting");
    f.rt->settle();
    const auto picture = [&](const std::string& name) { return f.rt->project()->image("SettingRoot", name); };
    const gt3r::Tex1::Image *five = picture("image/setting/setting_L4.png"), *six = picture("image/setting/setting_L3.png"), *ours = picture(menu::kFuelColumn);
    CHECK(five && six && ours);
    if (!five || !six || !ours) return;
    CHECK(ours->layout_width() == 300 && ours->layout_height() == 298 && ours->rgba.size() == size_t(ours->width) * ours->height);
    CHECK(picture(menu::kFuelColumn) == ours); // (made once)
    const u32 k = ours->width / 300;
    const auto at = [k](const gt3r::Tex1::Image& p, u32 x, u32 y, u32 scale) { return p.rgba[size_t(y * scale + scale / 2) * p.width + x * scale + scale / 2]; };
    const auto near = [](u32 a, u32 b) {
        for (int s = 0; s < 32; s += 8)
            if (std::abs(int(a >> s & 255) - int(b >> s & 255)) > 2) return false;
        return true;
    };
    if (k == 3 && five->width == 300 && six->width == 300)
        for (u32 x = 2; x < 298; x += 7) CHECK(near(at(*ours, x, 100, 3), at(*five, x, 100, 1)) && (x < 53 || near(at(*ours, x, 270, 3), at(*six, x, 270, 1))));
    CHECK(near(at(*ours, 20, 272, k) | 0xFF000000u, 0xFFCBB6AAu)); // (the pump's body)
    if (const char* out = std::getenv("GT4R_SHOP_PNG")) {
        const auto png = gt3r::encode_png(ours->width, ours->height, ours->rgba);
        std::ofstream(std::string(out) + "/fuelcol.png", std::ios::binary).write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
    }
}
