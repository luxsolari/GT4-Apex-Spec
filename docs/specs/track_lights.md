# Lights along a course: making a day course ready for the night

Ours; the game's day courses have no lamps but those painted on some tunnels' walls. Code: `src/gt4r/race/track_lights.{h,cpp}`, used by `RaceWorld` in races with a
time of day. First courses: Trial Mountain (`trialmt`) and Deep Forest (`deepforest`).

## Recipe for a course

1. **Sky.** Start a race at 22:00 (command below). If the sky stays the course's own, `GT4R_SKY_PARTS=1` lists what its sky is
   made of. A dome alone (Trial Mountain) and a dome with a separate skyline (Nürburgring) both work.
2. **The lap.** `GT4R_TRACK_LIGHTS=1` logs it every 10 m ("Lap: ..."): how the road bends (above 0 to the right), its width and what
   is over it. Bends over about 0.4 are the corners worth a lamp. A steady "roof" is a tunnel or a bridge; one that jumps about
   is trees.
3. **Layout.** Light it as a circuit that races at night is lit: the pits and the line bright and white from both sides, the
   corners that matter in pools of two to four lamps, everything else dark for the cars' own lamps. Trial Mountain has 48 posts
   on 3.9 km, 19 of them at the pits, and none in the 480 m after its long tunnel. Try it as `<data folder>/lights/<course>.ini`; it takes the place of the built-in one. When it is right, put it
   in `kLayouts` (`track_lights.cpp`).
4. **Placement.** The same setting logs each lamp and why one found no place.
5. **Stills** at 22:00, 19:00, 06:00 and 12:00 at several places of the lap, and one with twenty cars.

`GT4R_RACE="course=trialmt,car=r31_skyline_gtsr_87,cars=6,drive=auto,laps=5,skip=3000,start=none,tod=22,tod_speed=0"`
(`skip`: steps of the race run before the picture, so the place on the lap).

## Layout

`[run]`, then `[run <name>]` for each other stretch (every section its own name: the reader joins two of the same name). A later one takes the place of the earlier ones along its metres. A layout holds no coordinates.

| Key | Meaning | Default |
|---|---|---|
| `from`, `to` | metres along the lap; `from` past `to` crosses the line; neither: the whole lap | whole lap |
| `every` | metres between lamps, 8 at least; 0: none here | 50 |
| `side` | `outside` (of the bend; on a straight the last bend's), `left`, `right`, `both`, `alternate` | `outside` |
| `height` | metres over the road | 9 |
| `mount` | `post`, or `roof`: under a tunnel's or bridge's roof, over the middle of the road; none where there is no roof | `post` |
| `power` | on the light at the road | 1 |
| `color` | `white`, `sodium`; else warm white | warm white |

    [run pits]
    from = 3780
    to = 150
    every = 26
    side = both
    height = 12
    color = white

    [run far hairpin]
    from = 2310
    to = 2470
    every = 40

`r_` courses take their forward course's layout, mirrored.

## How a lamp finds its place

- The course's checkpoint lines give the way along and across. They start mid-lap and reach far past the road (26 m a side on
  Trial Mountain), so the walls nearest the middle bound the road.
- A post stands 0.8 m behind the wall. It needs ground under it and a clear view of the road; else it tries the other side, else
  it is left out.
- A roof gets lamps only where a layout says `mount = roof`. (A lamp under every roof was tried first: trees that meet over the
  road pass for one, and Trial Mountain's back straight had lamps hanging from the leaves.)

## A tunnel's own lamps

Some tunnels have lamps painted on their walls. `painted_lamps()` finds them in the scenery: textures that are dark but for one small
warm spot, the spot's place in the world through the texture coordinates, in rows. Those on a wall under a roof light up where they
are, whatever the layout says (a course without a layout stays as it is). Each glows; one about every 8 m, the sides in turn,
lights the road. Trial Mountain's two tunnels have 78. Deep Forest's show none: its layout hangs some under their roofs.

## Light

- Full lighting takes 64 lights in all (`render::kMaxCinemaLights`), three a car. With a layout, 24 are kept for the course and the cars farthest from the
  followed one give theirs up.
- The lamps nearest a point 70 m ahead of the eye are used; the farthest fade out, so none switches at once.
- They come up with the hour's lamp level, a little after the cars'. By day the posts stand unlit.

## Paint on the road

Full lighting lights a record of the surfaces' colors, which left out the course's blended layers: lane lines and kerb paint
were gone wherever lamps were the only light. The engine now adds level, light-colored blended layers to that record
(`cinema_aux_decal.frag`); painted shadows and tyre marks stay out.

## Limits

- Lamps cast no baked shadows; with ray tracing the nearest lights are traced as the cars' are.
- Without full lighting there are glows and posts, but no light on the road.
- The posts are plain boxes, and cars do not hit them (they stand behind the walls).
