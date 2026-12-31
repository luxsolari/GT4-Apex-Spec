#pragma once

// Ours: the picture behind the last column of a car's settings (icons and bands), a row longer for the start fuel
// (app/fuel_setup.h). The disc's own ends at Weight Balance; its other columns have six rows.

#include "formats/tex1.h"

namespace gt4r::menu {

inline constexpr const char* kFuelColumn = "image/setting/gt4r_fuel_column.png";
constexpr gt3r::u32 kFuelColumnWidth = 300, kFuelColumnHeight = 298; // on the page

// `five`: the disc's column (setting_L4); `six`: the one before it (setting_L3), whose sixth row the new one is, with a pump
// for its icon.
gt3r::Tex1::Image fuel_column(const gt3r::Tex1::Image& five, const gt3r::Tex1::Image& six);

} // namespace gt4r::menu
