# Lights along a course: making a day course ready for the night

Ours; the game's day courses have no lamps but those painted on some tunnels' walls. The same layout says which windows glow and
where reflectors stand. Code: `src/gt4r/race/track_lights.{h,cpp}`, used by `RaceWorld` in races with a
time of day. First courses: Trial Mountain (`trialmt`) and Deep Forest (`deepforest`); the Nürburgring
(`nurburgring`) has no lamps, only lit windows and reflectors.

## Recipe for a course

1. **Sky.** Start a race at 22:00 (command below). If the sky stays the course's own, `GT4R_SKY_PARTS=1` lists what its sky is
   made of. A dome alone (Trial Mountain) and a dome with a separate skyline (Nürburgring) both work.
2. **The lap.** `GT4R_TRACK_LIGHTS=1` logs it every 10 m ("Lap: ..."): how the road bends (above 0 to the right), its width and what
   is over it. Bends over about 0.4 are the corners worth a lamp. A steady "roof" is a tunnel or a bridge; one that jumps about
   is trees.
3. **Layout.** Light it as a circuit that races at night is lit: the pits and the line bright and white from both sides, the
   corners that matter in pools of two to four lamps, everything else dark for the cars' own lamps. Trial Mountain has 48 posts
   beside its 3.9 km of road, 19 of them at the pits (and 9 more along the pit lane), and none in the 480 m after its long tunnel. Try it as `<data folder>/lights/<course>.ini`; it takes the place of the built-in one. When it is right, put it
   in `kLayouts` (`track_lights.cpp`).
4. **Placement.** The same setting logs each lamp and why one found no place.
5. **Stills** at 22:00, 19:00, 06:00 and 12:00 at several places of the lap, and one with twenty cars.

`GT4R_RACE="course=trialmt,car=r31_skyline_gtsr_87,cars=6,drive=auto,laps=5,skip=3000,start=none,tod=22,tod_speed=0"`
(`skip`: steps of the race run before the picture, so the place on the lap).

## Layout

`[run]`, then `[run <name>]` for each other stretch (every section its own name: the reader joins two of the same name). A later one takes the place of the earlier ones along its metres; the pits' stand beside the road's. A layout holds no coordinates.

| Key | Meaning | Default |
|---|---|---|
| `from`, `to` | metres along the lap; `from` past `to` crosses the line; neither: the whole lap | whole lap |
| `every` | metres between lamps, 8 at least; 0: none here | 50 |
| `side` | `outside` (of the bend; on a straight the last bend's), `left`, `right`, `both`, `alternate` | `outside` |
| `height` | metres over the road | 9 |
| `mount` | `post`, or `roof`: under a tunnel's or bridge's roof, over the middle of the road; none where there is no roof; `garage` and `lane`: the pits, below | `post` |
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

## The pits

`mount = garage` and `mount = lane` follow the drivers' pit stop line (line 4 of the course's driver file), so a course without one
gets none. Their `from` and `to` are still metres along the lap, beside the lane.

- `garage`: every two metres the wall on the side away from the road is looked at. Open at 1.2 m and closed over it is a garage.
  Every `every` metres (8: about a bay on both tracks) one lamp stands on a bracket over the front's board and one hangs in the bay. Both glow, and the two
  take turns at lighting the ground, so a pair costs one light.
- `lane`: single posts beside the lane outside the garages' stretch, on the side away from the road where there is ground and a clear
  view, else between lane and road.
- To find the garages' metres, give a `garage` run a long stretch and read the "Pits:" lines of `GT4R_TRACK_LIGHTS=1`: a ceiling
  over 0 is a garage. Then keep the run to them: a bridge or a stand can pass for one.
- `eye=x:y:z:tx:ty:tz` in `GT4R_RACE` looks at them from any point.

Trial Mountain has garages from 3780 to 3896 m, Deep Forest from 3464 to 3562 m.

## A tunnel's own lamps

Some tunnels have lamps painted on their walls. `painted_lamps()` finds them in the scenery: textures that are dark but for one small
warm spot, the spot's place in the world through the texture coordinates, in rows. Those on a wall under a roof light up where they
are, whatever the layout says (a course without a layout stays as it is). Each glows; one about every 8 m, the sides in turn,
shines all around, on road, walls and roof. Trial Mountain's two tunnels have 78. Deep Forest's show none: its layout hangs some under their roofs.

## Light

- Full lighting takes 64 lights in all (`render::kMaxCinemaLights`), three a car. With a layout, 28 are kept for the course and the cars farthest from the
  followed one give theirs up.
- The lamps nearest a point 70 m ahead of the eye are used; the farthest fade out, so none switches at once.
- They come up with the hour's lamp level, a little after the cars'. By day the posts stand unlit.

## Paint on the road

Full lighting lights a record of the surfaces' colors, which left out the course's blended layers: lane lines and kerb paint
were gone wherever lamps were the only light. The engine now adds level, light-colored blended layers to that record
(`cinema_aux_decal.frag`); painted shadows and tyre marks stay out.

## Grey roads and tunnels under the lamps

Trackside lamps shine toward the eye at a flat angle, and the road's highlight for them was far too strong: over half the light on
Deep Forest's pit straight was colorless highlight over the asphalt, so it looked like polished plastic. Found by leaving out one
part of the lighting at a time; bloom, bounced light and the brightness ceiling had no part in it. In `cinema_lighting.frag`:

- Dry asphalt shines weakly and roughly, paint on it more. Wet roads are as before.
- Highlights on road and scenery take a normal and a gloss read from the texture's brightness, within 45 m: raised grain shines,
  dark joints hardly. Steep steps are damped, or painted lines get a dark outline. (Now from maps, below, where there are any.)
- Scenery shines by its color: soot-dark masonry hardly at all.
- Windows no longer scatter light (without ray tracing they turned grey).
- The lamps' own strength went from 1100 to 1450, to make up for part of the highlight that is gone.

Tunnels had a second cause. A course bakes a tunnel's darkness into its vertex colors, and these went into the surface colors the
lamps read (`cinema_aux.frag`): texture times shade fell under the least value, so every wall was one flat grey. Shade under 0.6
is now lifted to it for walls and roofs, by adding (scaling brought out red and blue in nearly black colors) and not for foliage,
whose baked shade is its shape.

## Relief and gloss

Every course gets relief and gloss maps, made from its own textures (or the texture pack's) as it loads: no layout, no files. With
Full lighting, ray tracing on or off (off is the lighter way to have them). How they are made: the engine's `docs/dev/RENDERING.md`, "Surface maps".
The log says how many and how long ("surface maps for N of M textures").

## Windows and lamps that glow

    [glow offices]
    textures = set7_7
    area = 0.30 0.51 0.47 1
    windows = 3 4
    lit = 0.5
    texels = dark
    power = 0.7

| Key | Meaning | Default |
|---|---|---|
| `textures` | the course's textures, by the names `gt4tool course-glb` gives them; a section without any is ignored | |
| `area` | left, top, right, bottom, in shares of the picture | all of it |
| `windows` | columns and rows of windows in the area | 1 1 |
| `lit` | the share of them lit, the same ones at every load | 1 |
| `texels` | `dark` (panes in a bright wall), `bright` (tubes, panes in a dark one), else all | all |
| `color` | `white`, else warm | warm |
| `own` | 1: times the texture's own color | 0 |
| `power` | 0 to 1 | 1 |

A texture glows wherever the course uses it. These glows light nothing around them.

Courses the disc draws at night have their lights painted in. One key makes them shine, without a section a texture:

    [lights]
    baked = 1
    except = set0_0 set2_30

What is as bright as a light there, picture times painted light, glows by how bright it is (`scene::mark_baked_lights`,
`kBakedGlow`). Roads, the sky and what is only blended are left out; `except` leaves out more textures: crowds and vehicles in pale
colors. Built in for Hong Kong, Las Vegas, Paris (`paris_rally`), Route 5 and its club course, reversed ones too; not in races with a time of
day, and only under full lighting. Seven night photo locations (`ss_...`) have it as well, for a race run there: Photo Travel itself
draws without full lighting and looks as before. Seattle, Motegi and Sarthe carry the disc's night mark but are drawn by day.

Start signals need no section: a lamp the game recolors glows by itself. In a time of day or not, their red lamps are lit until the start,
dark during the race and lit again when the player finishes; the green ones stay lit. (The game's own animation lights the red ones one by one and
puts them out before a long hold ends.) Licence tests end without them.

## Reflectors

    [reflectors]
    every = 10

| Key | Meaning | Default |
|---|---|---|
| `from`, `to` | metres along the lap; neither: the whole lap | whole lap |
| `every` | metres between them | 10 |
| `lead` | metres of the way into a bend that has them too | 60 |
| `bend` | radians the road turns within 60 m to count as a bend | 0.4 |
| `tight` | from here on they are red | 1.0 |

On the outside of each bend: on the guardrail or wall where the course's wall and its scenery agree within a metre of each other and stand
within 4.5 m of the tarmac, else on a short post 1.6 m beyond the tarmac. The tarmac's edge comes from the road's own surfaces (material 0). White on the way in, amber through the bend, red through
a tight one. The Nürburgring has 675, 266 of them on posts.

They give no light and take none of the 64: each is dark but for the headlamps of the car looked at, by its distance (to 260 m), its place in the beam,
the way it faces and how near the eye is to the car. `GT4R_TRACK_LIGHTS=1` logs each one's place. Raised road studs are for courses on public roads (the
Sarthe), not done.

## Limits

- Reflectors do not answer other cars' lamps, and cars pass through their posts.

- Lamps cast no baked shadows; with ray tracing the nearest lights are traced as the cars' are.
- Without full lighting there are glows and posts, but no light on the road.
- The posts are plain boxes, and cars do not hit them (they stand behind the walls).
