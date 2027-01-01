#pragma once

// The tires' pictures by compound (ours). The disc gives a car one tire picture whatever is fitted, of a small family of its
// own ("GRAN TURISMO DEF-01" .. "RSD-01"). Drawn here after that family, finer, one for each of the game's tire kinds: a tread
// of its own and the compound's name on the sidewall. docs/formats/model.md, "Tires by compound".

#include "formats/tex1.h"
#include "gt4r/race/car_visual.h"
#include "scene/model.h"

#include <memory>

namespace gt4r::race {

constexpr int kTirePictures = 13; // the kinds 0 .. 12 (sim::tire_kind)

// Laid out as a mod car's tire picture (lay_out_tire_rows): down it the tread's inner edge to its outer edge (the upper half),
// the shoulder (an eighth), the sidewall down to the rim; across it the whole turn of the tire, its name and
// its compound on opposite sides of the wheel.
constexpr u32 kTirePictureWidth = 2048, kTirePictureHeight = 512;

// How much more light a tire in one of these returns than one in its own picture; the pictures' rubber is as much darker.
constexpr float kTirePaintLift = 1.42f;

// The picture of a kind (past the last: Road's), made once and kept. `turning`: smeared round the tire, for a wheel past
// the speed where the race shows its turning pictures. `white_wall`: with the white band of a car sold on such tires, on
// the road kinds. `maker` (tire_maker): its name where the tire's own stands; such a picture is made again once nobody
// holds it. Any thread.
std::shared_ptr<const gt3r::scene::Texture> tire_picture(int kind, bool turning = false, bool white_wall = false, int maker = 0);

// The maker lettered on a tire picture of the disc's ("MICHELIN", "BRIDGESTONE POTENZA"), told by its texels: 1 .., or 0 for
// a picture without one or not known.
int tire_maker(const gt3r::scene::Texture& own);
const char* tire_maker_name(int maker); // "" for 0

// The compound in words ("SPORTS SOFT"), as the sidewall has it ("S S3": its letters and the tune shop's code) and the tire's
// own name ("GT SPT-03"); "" past the last kind.
const char* tire_compound(int kind);
const char* tire_code(int kind);
const char* tire_model(int kind);

// The same tires drawn for the tune shop as the disc's own drawings of tires are: the kind's tread as a line drawing
// (assets/tires), its name and compound on the sidewall and the stripe in the compound's color. As large on the page as the disc's drawings, in kTireDrawingScale times their dots.
constexpr u32 kTireDrawingWidth = 320, kTireDrawingHeight = 150, kTireDrawingScale = 3;
gt3r::Tex1::Image tire_drawing(int kind);
// The shop's icon of a kind: its tread from the front in the disc's flat red, between two bands of the compound's color, on
// the tile of one of the disc's tire icons (`tile`).
gt3r::Tex1::Image tire_icon(int kind, const gt3r::Tex1::Image& tile);
// The icon of tires among the shop's groups, a tread without bands on the disc's own (`tile`), and GT Auto's pictures of the tires a wheel is for
// (0 standard and sports, 1 racing, 2 dirt, 3 snow): two of our tires on the ground of the disc's `picture`, in place of its car.
constexpr int kTireGrounds = 4;
gt3r::Tex1::Image tires_icon(const gt3r::Tex1::Image& tile);
gt3r::Tex1::Image tires_on_ground(int ground, const gt3r::Tex1::Image& picture);

} // namespace gt4r::race
