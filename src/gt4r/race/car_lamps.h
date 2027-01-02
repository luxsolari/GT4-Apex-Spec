#pragma once

// A car file's lamps (docs/formats/model.md "Car info": info +0x18, +0x20, +0x28), as the engine's
// lamp lists (race/car_lamp_list.h) hold them: what the race lights and a mod car's [lamps] section
// writes.

#include "base/bytes.h"
#include "race/car_lamp_list.h"
#include "scene/model.h"

#include <array>
#include <vector>

namespace gt4r::race {

// The head (lit with the lights), tail and brake lists, at most 32 each; a record's power (its
// exponent, at most 2^20), its flashing pattern and phase, and whether it is on the stock spoiler.
gt3r::race::LampDefs read_car_lamps(gt3r::ByteSpan file, size_t info);

// Full lighting draws a lamp's light from its lens: a shape of the body whose material emits and whose picture is not dark
// there (the engine's render/cinema_pass.h car_emission). `m`'s lenses at detail level `lod`, a triangle each.
using LensTriangle = std::array<std::array<float, 3>, 3>;
std::vector<LensTriangle> lit_lenses(const gt3r::scene::Model& m, int lod);

// Marks the blended shapes that lie over a lit lens (a clear cover 1 to 7 cm in front of it: the 1983 Civic's headlamps)
// with scene::kLampCover, each level against its own lenses; how many it marked.
int mark_lamp_covers(gt3r::scene::Model& m);

// Marks the shapes within reach of a tail or brake lamp that emit nothing themselves with scene::kBareLens; how many.
int mark_bare_lenses(gt3r::scene::Model& m, const gt3r::race::LampDefs& lamps);

// Whether the body has a lit lens at the lamp. Many cars' tail lamps have none: the original draws their glow alone.
bool lamp_has_lens(const gt3r::race::CarLampRecord& lamp, const std::vector<LensTriangle>& lenses);

} // namespace gt4r::race
