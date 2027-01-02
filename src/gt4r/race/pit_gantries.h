#pragma once

// The gantries at the pit boxes (ours): two booms over each box, one ahead of the front wheels and one behind the rear ones, in
// the colors of the crew's outfit, with the air hoses, the bottles, a lit strip and the light that releases the car. They take
// the place of the disc's rigs (race/pit_rigs.h), which stand at each course's own six boxes alone. And the crew's sign with
// arrows. docs/formats/pit_scene.md, "Ours".

#include "gt4r/base/types.h"
#include "render/math3d.h"
#include "scene/model.h"

#include <array>
#include <functional>
#include <vector>

namespace gt4r::race {

// A box's gantry in the box's frame (the car's nose to -z), its posts at `side`, in an outfit's colors (crew_outfits.h). Its
// meshes' nodes: what is always drawn, the lights dark, red and green, and the hoses hung up while no crew is at work; then, for
// the boom ahead and the one behind (+ 1), its post, its bottles, and the piece that carries it into a wall in place of the post.
enum PitGantryNode : u16 { kGantryFrame = 0, kGantryDark = 1, kGantryRed = 2, kGantryGreen = 3, kGantryHoses = 4, kGantryPost = 5, kGantryBottles = 7, kGantryWall = 9 };
gt3r::scene::Model pit_gantry(int outfit, int side);

// The nodes that fit where a gantry stands (its box's frame), the lights and hung hoses not among them: a boom whose post would
// stand in a wall is carried by the wall, and bottles that would are left out. `blocked`: whether scenery stands between two points.
std::vector<u16> gantry_fit(const gt3r::render::Mat4& frame, int side, const std::function<bool(const gt3r::render::Vec3&, const gt3r::render::Vec3&)>& blocked);

// Where the working hoses hang from it: ahead of the box's middle and behind it.
constexpr float kGantryBoom = 2.1f;

// The lamps of a gantry that are lit when its light is red or green, in the box's frame: the one hung over the car's nose, then
// those at the booms' tips. Each is a panel `width` across and `height` up with a face to both ways along z.
struct GantryLamp {
    gt3r::render::Vec3 at;
    float depth, width, height; // (depth: from `at` to either face)
};
std::array<GantryLamp, 3> gantry_lamps(int side, bool red);

// The crew's sign (pit/pit_001's fourth picture, STOP on one side and 1ST GEAR on the other) with arrows.
bool is_crew_sign(const gt3r::scene::Texture& t);
gt3r::scene::Texture crew_sign();

} // namespace gt4r::race
