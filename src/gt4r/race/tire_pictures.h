#pragma once

// The tires' pictures by compound (ours). The disc gives a car one tire picture whatever is fitted, of a small family of its
// own ("GRAN TURISMO DEF-01" .. "RSD-01"). Drawn here after that family, finer, one for each of the game's tire kinds: a tread
// of its own and the compound's name on the sidewall. docs/formats/model.md, "Tires by compound".

#include "gt4r/race/car_visual.h"
#include "scene/model.h"

#include <memory>

namespace gt4r::race {

constexpr int kTirePictures = 13; // the kinds 0 .. 12 (sim::tire_kind)

// Laid out as a mod car's tire picture (lay_out_tire_rows): down it the tread's inner edge to its outer edge (the upper half),
// the shoulder (an eighth), the sidewall down to the rim; across it half a turn of the tire.
constexpr u32 kTirePictureWidth = 1024, kTirePictureHeight = 512;

// The picture of a kind (past the last: Road's), made once and kept. `turning`: smeared round the tire, for a wheel past
// the speed where the race shows its turning pictures. `white_wall`: with the white band of a car sold on such tires, on
// the road kinds. Any thread.
std::shared_ptr<const gt3r::scene::Texture> tire_picture(int kind, bool turning = false, bool white_wall = false);

// The compound on the sidewall ("SPORTS SOFT") and the tire's own name ("GRAN TURISMO SPT-03"); "" past the last kind.
const char* tire_compound(int kind);
const char* tire_model(int kind);

} // namespace gt4r::race
