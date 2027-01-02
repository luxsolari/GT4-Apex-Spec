#pragma once

// Lamps along a course for a time of day's night (ours; docs/specs/track_lights.md). A layout names runs of lamps by the
// distance along the lap; where each stands comes from the course's own road, walls and scenery, so a layout holds no
// coordinates and a course needs a few lines only. The layouts are ours (built in, or <data folder>/lights/<course>.ini in
// their place); the game's courses have no such lamps but those painted on some tunnels' walls, which light up where they are.

#include "gt4r/formats/course/runway.h"
#include "base/config.h"
#include "race/occluder.h"
#include "render/cinema_pass.h"
#include "scene/model.h"
#include "scene/surface_maps.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace gt4r::race {

struct LampRun {
    enum class Side { Outside, Left, Right, Both, Alternate };
    enum class Mount { Post, Roof, Lane, Garage };
    float from = 0, to = 0;      // metres along the lap; from > to passes the line, both 0 the whole lap
    float every = 50;            // metres between lamps
    Side side = Side::Outside;   // outside: of the bend, on a straight the last bend's
    // roof: under a tunnel's or a bridge's, over the middle of the road; lane: posts beside the pit lane, where no garages
    // stand; garage: in the garages' bays and on their front, over the lane
    Mount mount = Mount::Post;
    float height = 9;            // of the lamp over the road
    float power = 1;             // on the light at the road
    std::array<float, 3> color{1.0f, 0.86f, 0.66f};
};

struct TrackLamp {
    enum class Kind { Post, Roof, Fixture, Front, Bay }; // fixture: painted on a tunnel's wall by the course itself; front, bay: a garage's
    gt3r::render::Vec3 foot, head, aim; // aim: unit, from the head
    std::array<float, 3> color{};
    float gain = 0, range = 0; // the light's (render::CinemaLight)
    float v = 0;               // metres along the lap
    Kind kind = Kind::Post;
    bool lights = true;        // false: it only glows (a tunnel's fixtures stand closer than their lights need to)
};

// [run] and [run <name>] sections, in order (the reader joins sections of one name, so each needs its own). A run later in
// the file takes the place of the earlier ones along its metres.
std::vector<LampRun> parse_lamp_runs(const gt3r::IniDocument& layout);
// The layout of a course: `folder`/<course>.ini, else the one built in; none for the others. `r_` courses (the same road the
// other way) take their forward course's.
std::vector<LampRun> lamp_runs(const std::string& course, const std::string& folder, float length);

// What of the course's own textures glows at night: [glow <name>] sections of the same layout. The start
// signals need none: a lamp the game recolors glows by itself (render/cinema_pass.cpp).
struct GlowRun {
    std::vector<std::string> textures; // as the course's set names them, "set6_3" (gt4tool course-glb shows them)
    gt3r::scene::GlowRule rule;
};
std::vector<GlowRun> parse_glow_runs(const gt3r::IniDocument& layout);
// The course's, from the layout lamp_runs() reads; a reversed course's textures are its forward course's.
std::vector<GlowRun> glow_runs(const std::string& course, const std::string& folder);
// Whether the course is drawn at night with its lights painted in (`[lights]` with `baked = 1`): the surfaces as bright as a
// light there give it (scene::mark_baked_lights), but for the textures after `except` (people, vehicles). None: nullopt.
std::optional<std::vector<std::string>> baked_lights(const std::string& course, const std::string& folder);
// The folder of the layouts of the player's own, for a course built before its race is known (set once, as the game starts).
void set_layout_folder(std::string folder);
const std::string& layout_folder();
// The maps full lighting reads (scene/surface_maps.h) for a model of the course: relief, `glow` and the lights
// painted in (`baked`: the picture's scale the course is drawn at, 0: none).
void add_surface_maps(gt3r::scene::Model& m, const std::vector<GlowRun>& glow, float baked = 0, const std::vector<std::string>& except = {});

// Where the scenery's textures show lamps: small bright warm spots on a dark picture, each at its place in the world. Rows of
// them only; place_lamps() keeps those on a tunnel's walls.
std::vector<gt3r::render::Vec3> painted_lamps(const gt3r::scene::Model& scenery);

// The lamps of `runs`. One stands behind the wall beside the road, seen from the road's middle; where there is no room on its
// side it takes the other, and where there is on neither it is left out. With any run at all the course's `painted` lamps
// under a roof light up too. `pit_lane`: the way a car takes through the pits (the drivers' stop line; heights not read), for
// the runs along it; none, no such lamps.
std::vector<TrackLamp> place_lamps(const std::vector<LampRun>& runs, const course::Runway& road, const gt3r::race::Occluder& scenery,
                                   const std::vector<gt3r::render::Vec3>& painted = {}, const std::vector<gt3r::render::Vec3>& pit_lane = {});

// Their posts and heads, a few lamps to a mesh.
gt3r::scene::Model lamp_posts(const std::vector<TrackLamp>& lamps);
// Their lit faces alone, white and larger than they are: for the cars' reflection picture, 128 pixels across.
gt3r::scene::Model lamp_faces(const std::vector<TrackLamp>& lamps);

// Reflectors along a course's bends: small plates that send a car's headlamps back to it, on the guardrail or the wall beside
// the road, on short posts where there is none. They give no light: dark but for the player's own lamps.
struct ReflectorRun { // a [reflectors] or [reflectors <name>] section
    float from = 0, to = 0;  // metres along the lap, as LampRun's
    float every = 10;        // metres between them
    float lead = 60;         // of the way into a bend
    float bend = 0.4f;       // what counts as one: radians the road turns within 60 m
    float tight = 1.0f;      // from here on red ones
};
std::vector<ReflectorRun> parse_reflector_runs(const gt3r::IniDocument& layout);
// From the layout lamp_runs() reads. A reversed course's stand by its own way round: only a run with metres is mirrored.
std::vector<ReflectorRun> reflector_runs(const std::string& course, const std::string& folder, float length);
struct TrackReflector {
    gt3r::render::Vec3 at, facing; // facing: unit, toward the cars that come
    gt3r::render::Vec3 foot;       // on the ground under it
    gt3r::render::Vec3 open;       // just off it, clear of its rail: what an eye must see to see it
    std::array<float, 3> color{};  // white on the way in, amber through the bend, red through a tight one
    float v = 0;
    bool post = false;
};
// On the outside of every bend the runs cover.
std::vector<TrackReflector> place_reflectors(const std::vector<ReflectorRun>& runs, const course::Runway& road, const gt3r::race::Occluder& scenery);
gt3r::scene::Model reflector_posts(const std::vector<TrackReflector>& reflectors);
// How bright one is (0 .. 1) to an eye at `eye`, by the headlamps of a car at `car` that looks along `forward` (unit): what is
// in their beam and faces them shines back at the car only, so an eye far from it sees little.
float reflector_shine(const TrackReflector& r, const gt3r::render::Vec3& car, const gt3r::render::Vec3& forward, const gt3r::render::Vec3& eye);

// The lights of the lamps nearest `point`, at most `count` and at `level` (0 .. 1) of their strength. The farthest fade, so
// none starts or stops at once as the camera moves.
void add_track_lights(std::vector<gt3r::render::CinemaLight>& out, const std::vector<TrackLamp>& lamps, const gt3r::render::Vec3& point, float level, size_t count);

} // namespace gt4r::race
