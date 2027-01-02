#pragma once

// The pit crews' other outfits (ours). The disc dresses every crew alike: a white jacket over green, navy and orange, a white
// helmet. These are that picture in other colors, made when a crew is first drawn from the disc's own (none is kept in the
// repository), so the folds, the logos, the goggles and the faces stay. docs/formats/pit_scene.md, "Ours".

#include "gt4r/base/types.h"
#include "scene/model.h"

#include <string_view>

namespace gt4r::race {

constexpr int kCrewOutfits = 6; // 0: the disc's

// The outfit of a car's crew: always the same one for a car and its paint.
int crew_outfit(std::string_view car, int paint);

// Whether a picture is laid out as the crew's suit and helmet (pit/pit_001's second): told by its size and its colors.
bool is_crew_suit(const gt3r::scene::Texture& t);
// The suit's picture in an outfit's colors (0, or not a suit: as it is). The alpha, the shine's weight, is kept. `light`: as
// the crews dress outside a race (practice, qualifying, time trials, track meets), a shirt with short sleeves and shorts in
// the outfit's colors over bare arms and legs; the gloves, the boots and the helmet stay.
gt3r::scene::Texture crew_suit(const gt3r::scene::Texture& own, int outfit, bool light = false);
// A corner of the suit's stored pose (arms out, meters) where the bare arm or leg has it: the cloth is wider. Those of the
// shirt, the shorts, the gloves and the boots stay.
void bare_limb(float pos[3]);

} // namespace gt4r::race
