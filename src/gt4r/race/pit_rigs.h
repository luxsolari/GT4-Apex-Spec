#pragma once

// The disc's rigs at the pit boxes, the bottles and the frame the air hoses hang from: part of each course's scenery, at its
// own six boxes alone. Ours stand at every box a race has (race/pit_gantries.h), so these are taken out.

#include "gt4r/formats/course/runway.h"
#include "scene/model.h"

#include <span>

namespace gt4r::race {

// Takes the disc's rigs out of a course's scenery: at each pit stop the bar across the box is looked for, then all that hangs
// together round it with its picture, or stands the same way at half the stops.
struct PitRigs {
    int found = 0;     // how many of the pit stops had one
    int triangles = 0; // taken out
    int side = 0;      // where their posts stood, seen from above the box with the car's nose to -z: 1 at +x, -1 at -x
};
PitRigs take_pit_rigs(gt3r::scene::Model& scenery, std::span<const course::Runway::Place> stops);

} // namespace gt4r::race
