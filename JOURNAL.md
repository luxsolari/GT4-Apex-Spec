# Journal

## 2027-01-02 — Pit stops: the crew out of the picture's way, cars in the middle of their box

- Asked for: the two things left open below, the crew covering the car after the cut to the box (Hong Kong) and cars standing off their box's middle (Deep Forest).
- Found, the camera: not Hong Kong alone. Our view at the box was tested against the scenery, never the crew; measured, the men hid nearly half of the car for the first two seconds at all five circuits. Now `PitScene::behind_crew` weighs each view over the way in, and the first clear one is taken (eight views, the first one tried changes with the approach's way). The long lens cuts away once a man stands before the car. Two views from above were tried and dropped: the gantry's beam crossed the car.
- Found, the parking: the miss was all sideways, and not from the occupied box as first thought: turning in began 9 m before the box at 21 km/h, too tight for the 6 m across. Now from 14 m, at 18 km/h, by two planned arcs (`parking_bend`). Under a new rules number (`kFuelRulesParking`), so replays made with the one below run as they did; not online.
- Found on the way: a car alone in the lane came to its turn at 72 km/h and swung over the box's line, seen in the game only, since the tests had no lone car. Two cars could be let go into each other: one passing to a box further on, and one just let go behind, were not looked at (`lane_clear`).
- Verified: 20 and 6 cars, and a Civic, a Dodge RAM and a Honda S500 alone and as six, at Deep Forest, Monaco, Hong Kong, Trial Mountain and Tsukuba: all served, no contact in the lane, no reversing, 0.20 m from the middle at most (2.5 before). The crew hides none of a lone Civic in the game at all five. Stills of whole arrivals at Deep Forest and Hong Kong. New tests `ai_pits_close_boxes_cars`, `pit_scene_camera_crew`; `full_field_pits` checks the distance from the middle. All suites: 741 run without a disc (13 failed checks), 1242 with the Spec II disc (22): the four tests known before.
- The field test now counts a contact with a car of the race while joining the track apart, and prints it: one at Tsukuba with 20 cars, in the first corner, 230 m past the boxes.
- Open: no stop seen moving. B-spec, split screen and replays not watched.
- Files: `src/gt4r/race/pit_scene.*`, `src/gt4r/sim/ai/{drivers,pit_stops}.*`, `src/gt4r/sim/session.h`, `src/gt4r/app/race_world.cpp`, `tests/test_{ai_pits,pit_scene}.cpp`.

## 2027-01-02 — Monaco remaster: research and measurements, nothing built yet

- Asked for: Monaco (`montecarlo`) closer to the 2006 circuit and more urban, remade in Blender, before it gets its lights for the day/night cycle.
- Measured against OpenStreetMap's circuit (relation 148194, of today; fitted without the worst quarter): median 7 m apart, 20 m at p95, 34 m at most. The game's map is about 2 % larger. Heights span 43 m against a published 44.
- Where it differs, as Lux named them: the pit lane (beside the main straight on the disc; since 2004 behind a pit building, on the harbour side), Sainte-Dévote (about 30 m), Rascasse, the hotel hairpin. Measured too: the second swimming pool chicane (30 m) and Mirabeau (20 m).
- Not 2006, so to be left out of today's map: Tabac and the pool as changed in 2015. The hairpin's inner curb was lowered for 2007.
- Pipeline: the course goes through Blender 5.3.1 and comes back byte for byte, with its drivers' file (`blender_course_round_trip.py`, `course-import`).
- A scenery of our own takes the place of all of the disc's: no moving crowds or start signals, no lamp glows, no visibility lists. Replay cameras and the map stay the base's.
- License: OpenStreetMap's data is ODbL (credit, share-alike); this repository is MIT. What is made from building outlines needs a decision before it is published. Disc geometry stays out of Git.
- Verified: numbers from scripts on the exported .glb and the drawn overlay. No road, scenery or mod made; nothing driven.
- Open: disc scenery bent to the real shape and added to, or a city from scratch; 2006 widths and run-off (no source found gives them).

## 2027-01-02 — Pit stops: no jump at the box, the crew out from the start, approaches filmed six ways

- Asked for after a playtest at Monaco: a better or varying approach camera (a chase view, an onboard one), no crew and gantry popping in just before the box, no jump just after the stop.
- Found, the pop-in: the crew was drawn only with the disc's camera at the box; our views see the box from afar. Now drawn from the car's coming onto the lane (`PitScene::active`).
- Found, the jump, four things at once: the program stops the car dead from 24 km/h, turns it to the box's heading in one step (up to 33 degrees past an occupied box), and there the men changed places and the coiled hoses vanished. Now the car brakes to 0.7 m/s, steers itself straight, the rest is turned while it is jacked up, and the men step over in 0.9 s. Under a new rules number (`kFuelRulesSoftStop`), so older replays run as they did; not online.
- Filming: six ways down the lane, one a stop, never the last one's twice (`docs/formats/pit_scene.md`, "Ours").
- Failures on the way: straightening alone left the cars standing in the lane, and 20-car fields jammed at Monaco and Trial Mountain; turning in by the box's axis from 18 m off ran a car into the wall at Hong Kong, where the lane bends (now from 10.5 m); the waiting crew hid the car when the cut to the box came at 30 m (now 13).
- Verified: 20 and 6 cars sent in together at Deep Forest, Monaco, Hong Kong, Trial Mountain and Tsukuba: all served, no contact in the lane, no reversing, 0.84 m/s at most at the box. `full_field_pits` checks that speed, the turn a step and the heading as the work begins. Stills of whole approaches at Monaco (each way once), Deep Forest and Hong Kong. All suites: 741 run without a disc (13 failed checks), 1240 with the Spec II disc (22): the four tests known before.
- Open: nothing driven by hand and no stop seen moving. At Hong Kong the man at a wheel covers part of the car for about half a second after the cut. At Deep Forest a car turning in past another stands up to 2.5 m from its box's middle (1.9 before). B-spec, split screen and replays not watched.
- Files: `src/gt4r/race/pit_scene.*`, `src/gt4r/sim/ai/{drivers,pit_stops}.*`, `src/gt4r/sim/session.h`, `src/gt4r/app/{race_world,screen_race}.cpp`, `tests/test_ai_pits.cpp`.

## 2027-01-02 — Pit stops: closer boxes, new filming, a live clock, stops that go wrong

- Asked for: the gantries checked on the other circuits, better camera angles through the whole pit sequence, a live pit stop timer, small variations and mishaps, and the boxes closer together.
- Gantries: measured on all 67 circuits with a pit, for 6 to 32 cars (`gt4tool race <disc> pit-rigs all`). Where a post would stand in a wall the wall carries the beam. Left: a few boxes at Monaco, Hong Kong and Trial Mountain with 32 cars, where a wall hides part of one; at Monaco one signal too.
- Boxes: 12 m apart at most (16 before), small fields too. Under a new rules number (`kFuelRulesCrews`), so older replays keep their boxes. Online races are unchanged.
- Filming: our own views from the lane to the exit, each tested against the scenery (`docs/formats/pit_scene.md`, "Ours"). The disc's remain where none of ours sees the car.
- Clock: on the race display, from the work's begin to the release, with what has gone wrong under it.
- Variations: up to 9 % either way, and trouble at about one stop in seven (`docs/specs/ai.md`). For every car, computer drivers too; their strategy does not foresee it.
- Failures on the way: the clock lay on the race time; the man with the sign filled a front wheel view on right-hand pits; the filler was filmed from the wrong side, its axis pointing into the car; being held back came after the light was green.
- Verified: 20 and 6 cars sent in together at Deep Forest, Monaco, Hong Kong and Tsukuba, and 20 at Trial Mountain: all served, no contact in the lane. Stills of whole stops at Deep Forest, Monaco and Hong Kong (21:00), each mishap forced once. New tests `pit_stop_work_drawn`, `pit_gantry_fits_a_wall`, `ai_pits_close_boxes_*`; `suspend_snapshot_roundtrip` extended. All suites: 741 run without a disc (13 failed checks), 1240 with the Spec II disc (22): the four tests known before. After them only the filler's view and the snapshot test changed; the pit and snapshot tests were run again.
- Open: nothing driven by hand. Stills only, so the cuts and the work at a stuck nut were not seen moving. B-spec, split screen and a replay with a mishap not watched. How often things go wrong is a guess, to be tuned by play.
- Files: `src/gt4r/sim/ai/{stop_work,pit_stops,course_lines,drivers}.*`, `src/gt4r/race/{pit_scene,pit_gantries}.*`, `src/gt4r/app/{race_world,race_hud,screen_race}.*`, `src/gt4r/sim/{session.h,suspend_snapshot.*}`, `tools/gt4tool/cmd_race.cpp`, tests.

## 2027-01-02 — A signal over the car's nose at the pit box, seen changing from red to green

- Asked for, with a picture from Monaco: a light hung from the gantry in the view over the hood, changing live, as in Formula 1; then flares, so that the lit one is plain by day and night.
- Found: that view is one of the disc's pit cameras, picked at random and only at some stops, and it came on after the light had changed. Every stop now ends in it, from a second and a half before the car is let go (`docs/formats/pit_scene.md`, "Ours").
- Ruled out: giving the player's own view back early. From a chase camera the signal is small, and far behind the car.
- Ruled out: the disc's view from the driver's head. The signal stood at the picture's edge and was gone once the car moved.
- Failures on the way: lit lamps bleached to white by day (picture and glow added up); the panel stood behind the race clock; no flare where a tall car's driver sits a metre from the panel.
- Verified: stills through the release at Monaco and Deep Forest (12:00) and Trial Mountain (21:00) with a Civic, and at Deep Forest with a Dodge RAM. `pit_gantry_shapes` extended: each flare stands on a lit lamp of its color. All suites: 739 run without a disc (13 failed checks), 1236 with the Spec II disc (22): the four tests known before.
- Open: nothing driven by hand. No low race car looked at, nor replays, B-spec or split screen. The panel is not solid.
- Files: `src/gt4r/race/{pit_gantries,pit_scene}.*`, `src/gt4r/app/race_world.cpp`, `tests/test_pit_scene.cpp`.

## 2027-01-02 — A gantry at every pit box, arrows on the crew's sign, short sleeves outside races

- Asked for, with Formula 1 pictures: as many of the tank and hose rigs as there are pit boxes, more like real ones, with lights; arrows on the sign; no full suits in practice and qualifying.
- Found: the disc's rigs are not objects but part of each course's scenery, at its own six boxes, which ours do not line up with. They are taken out as the course loads, and two booms of our own stand over every box, with a red and green signal (`docs/formats/pit_scene.md`, "Ours").
- Ruled out: copying the disc's rig to the other boxes. It is cut differently at each stop, and would have doubled up with the six old ones.
- Sign: redrawn, both faces upright for the driver as on the disc, so they look upside down from in front of the car.
- Light kit: shirt, shorts and socks in each of the six outfits for practice, track meets, qualifying, time trials and free runs. In the race record as tag 5: older builds refuse such a replay.
- Failures on the way: colors given per corner turned pale at night (lamps took the surface for white), so they are in a small picture now. On a night course and in a shaded pit the gantries were too bright; they take the light a car has there.
- Verified: the rigs of all 67 courses with a pit found and gone. Stills of stops at Deep Forest (12:00, 20:30), Trial Mountain (12:00, 21:00), Hong Kong and Monaco, with 1 and 16 cars. New tests `crew_light_kit`, `pit_gantry_shapes`, `pit_rigs_taken_disc`; `pit_strategy_world_record` extended. All suites: 739 run without a disc (13 failed checks), 1236 with the Spec II disc (22): the four tests known before.
- Open: nothing driven by hand. Gantries looked at on four circuits only; on others a post could stand in a wall. They are not solid and throw no shadow. All of a crew have the same skin tone. The light kit was seen in a whole qualifying session; practice, track meets and time trials choose it by the same line of code but were not watched.
- Files: `src/gt4r/race/{pit_rigs,pit_gantries,crew_outfits,pit_scene,course_scene}.*`, `src/gt4r/formats/model/mdls_skin.h`, `src/gt4r/app/{race_world,screen_race,world_record}.*`, `tools/gt4tool/cmd_race.cpp`, tests.

## 2027-01-02 — Pit cameras and crews, figures before an event, rivals on the player's tires

- Reported from a playtest, with pictures: black or white pit cameras, no HP / kg / Tires before an event, rivals on N3 tires where Sports were allowed, crew helmets without visors. Asked for: other outfits for the crews.
- Black picture: a camera picked at random stood inside a wall. Each is now tested against the scenery, and one that sees the car is taken (`docs/formats/pit_scene.md`, "Ours").
- White picture at night: the canopy over the box was taken for paint on the ground (engine journal).
- Helmets: the disc has goggles, headsets, faces and GT letters. Their shine was drawn as solid gray over them. Ruled out: a visor of our own.
- Outfits: five more, colored from the disc's own suit at run time, one for each car and paint. Ruled out: painted pictures, which would have put the disc's artwork in the repository.
- The page before an event or a championship race lists HP, kg and tires, with the arcade page's own widgets and words.
- Rivals in Gran Turismo mode may fit the classes of tires the player's car has or owns, within the event's rules; where nothing wears they take the kind with the most grip. In the race record as tag 4: older builds refuse such a replay.
- Verified: stills of the pit at Deep Forest (12:00, 20:30 with 16 cars, 23:00) and Trial Mountain, of each outfit, and of both pages. Through the menus with a test save: with road tires only the rivals stayed on Road, after buying Sports all five took Sports Soft. New tests `pit_scene_camera_scenery_disc`, `crew_outfit_colors`, `disc_event_pages_show_the_cars_figures`; `pit_strategy_start_disc` and `pit_strategy_world_record` extended. Suites: with the entry above.
- Open: nothing driven by hand. Rivals on better tires make these events harder; the difference was not measured. Pit cameras seen on two circuits only. A texture pack's suit shows in the disc's outfit only.
- Files: `src/gt4r/race/{pit_scene,crew_outfits}.*`, `src/gt4r/menu/{grid_rows,race_natives,runtime}.*`, `src/gt4r/sim/ai/{start_strategy,pit_tire_change}.*`, `src/gt4r/app/{race_world,screen_race,world_record}.*`, tests, `docs/formats/pit_scene.md`, `docs/specs/fuel.md`.

## 2027-01-02 — Upstream merged (105 game and 88 engine commits)

- Rule from Lux for every upstream merge: keep the best of both worlds, our design direction and features first.
- In from upstream: standing or rolling start in quick and custom races, GT Auto car conversions and more data and sounds for Lua mods, GameBanana downloads in lobbies, custom campaigns in the save editor, separate analog and digital steering keys, replay, license and save fixes, glows hidden by the cars' wheels, the road's highlight kept out of baked shade, tire smoke Full by default, several speedups.
- Ours kept where both changed the same thing: pit boxes for half the field with drivers who brake for each other; numbers in the Race Monitor of a large field; our consumption rates, time of day and starting fuel in races; project texts and links.
- Blended: the Race Monitor takes upstream's sliding window of six rows (the followed car near the middle) with our numbers. Upstream's pit ghosting (cars in the pits touch nobody) runs online only, where cars can share a box: `pit_ghosting` is off by default here. Lobby records carry our sections, then upstream's download sources.
- Engine: both sides had taken texture slot 10 of `cinema_lighting.frag`; the relief map keeps it, upstream's road shade is 11.
- Dropped: upstream's test `ai_pits_extended_grid` (32 cars sharing the six boxes); `ai_pits_full_field_*` cover our boxes.
- Verified: engine tests 0 failed (408 skipped). Game: 736 run without a disc (13 failed checks), 1230 with the Spec II disc (22). Failing: `input_simulated_devices`, `input_two_simulated_devices` (two of their checks are upstream's new ones), `ai_disc_spec_ii_grid_drawn_as_the_original`, `mod_car_native_equipment`, all known before; the two campaign tests that failed before pass. Stills against the build before: Trial Mountain by day and at 23:00, Deep Forest at 17:30, Hong Kong; Race Monitor with 20 and 6 cars; both start types.
- Open: nothing driven by hand; no online race run, so pit ghosting there and the lobby downloads are tested by unit tests only; GT Auto conversions, VR, Android and Metal not looked at.
- Files: `src/gt4r/app/{race_world,race_hud,screen_race,screen_quick_race}.*`, `src/gt4r/net/lobby.*`, `src/gt4r/sim/session.*`, `tests/test_{ai_pits,race_flow}.cpp`, `docs/specs/ai.md`.

## 2027-01-01 — Painted lights shine on night tracks, bare tail lenses lit, fuel for the race by default

- Asked for: every "light" texture emissive; then laps beside the fuel load in the car's settings, and a careful default instead of a full tank.
- Night tracks (Hong Kong, Las Vegas, Paris, Route 5 and its club course): the disc paints their lights into pictures and vertex colors. What is that bright glows by how bright it is (`mark_baked_lights`, `[lights] baked = 1`): signs, windows, tubes, strings of lights. Strength 1.5. Under full lighting only, with or without ray tracing; not in races with a time of day.
- Seven night photo locations (`ss_...`) have it too, but only a race run there shows it: Photo Travel draws without full lighting, and looks as before.
- Left out by rule: roads, sky, beams that are only blended, cut-out paint on the road. By name (`except`): crowds and vehicles in pale colors.
- Bare tail and brake lenses: about three quarters have a lit picture at the lamp after all, laid over it unlit, which full lighting passed over. Its red shines now up to 14 cm around the lamp, brighter while braking; where there is only a painted lens, that. Shapes over 0.5 m2 are the body's paint and stay out. The glow over them is unchanged.
- Fuel: with no load chosen the player's car starts on what the race takes by the estimate plus a third, half a lap and a litre, or a full tank where that is not enough (`docs/specs/fuel.md` section 2). Arcade and quick races too; online unchanged. The row and its window say how many laps the litres last.
- Failure on the way: `compile_shaders.py` is not part of the build. Editing a `.frag` alone leaves the old shader in the program and reports success. The first strength (6) was chosen from pictures of the old one. After editing a shader, regenerate its header and look for it in `git status`.
- Also found: back faces were culled in the emissive shader with ray tracing on only, so with it off the signs' backs shone through buildings.
- Verified: stills of Hong Kong, Shibuya, Times Square, Las Vegas and Paris at three strengths, of Route 5, its club course, Hong Kong reversed and the other photo locations at the final one; seven locations in Photo Travel against the installed build; ray tracing off at Shibuya and Hong Kong; Tsukuba by day as before (0.01 % of the picture differs); eleven cars with bare lamps, three of them before and after, brakes forced on for the pictures. Fuel: two races of 2 and 3 laps started on 16 and 15 L and were followed into the last lap with about half left; the window's laps follow the slider, OK on the default saves none. New tests `surface_maps_baked_lights` (engine), `track_lights_baked_text`, `bare_lamp_lenses`, `fuel_start_load_of_a_player`. All suites on the final code: 703 run without a disc (11 failed checks), 1174 with the Spec II disc (22): the two and the six tests known before.
- Open: judged from stills, not driven. Mirror and split screen not looked at. These glows light nothing around them. Races with a time of day have glowing windows on three tracks only, and lamps lit by day in tunnels do not glow. A load chosen for a car stays for its next races, whatever their length.
- Files: `src/gt4r/race/{track_lights,course_scene,car_lamps,car_visual}.*`, `src/gt4r/sim/fuel_plan.*`, `src/gt4r/app/{race_world,screen_race,fuel_setup}.*`, tests, `docs/specs/{fuel,track_lights}.md`, `docs/PLAYING.md`; engine: `src/scene/surface_maps.*`, `src/render/{cinema_pass,gpu_model}.*`, `cinema_emissive.frag`.

## 2027-01-01 — Head and tail lamps that went dark under full lighting

- Reported, with pictures of a B-Spec race at Hong Kong: the player's head and tail lamps vanish at some points. It was the car (the 1983 Civic 25i), not the player's place in the race: any car built like it did so.
- Headlamps: full lighting adds a lamp's light from its lens, tested against a depth picture. A clear cover 1 to 7 cm in front of the lens wrote into that picture and hid the light; the test's small margin grows with distance, so it came back from afar. The game marks such covers (`mark_lamp_covers`, `scene::kLampCover`) and the engine leaves them out of that depth. They are drawn as before.
- Tail lamps: 116 of the disc's 816 car files have tail lamps with no lit lens at all, only the glow the original draws over them, and full lighting drew no glows. Lamps without a lens now draw theirs (`lamps_without_lens`), after the night grade, a running tail lamp at 3 times a lensed one's glow.
- Counted by the new disc test: 482 car files have a cover over a lamp (not each was dark: many lie closer than the margin); without a lens: head 31 cars, tail 116, brake 107.
- Verified: stills of the Civic front and rear at 5 and 10 m before and after, and in a B-Spec race from six places; the Eclipse beside it looks as before. Supra, R31 Skyline, NSX and Cobra (bare tail lamps too) front and rear at 5 m. Tests `lamp_covers_and_lenses`, `car_lamp_lenses_disc`.
- Open: a bare tail lamp is a glow over its picture, not a lit surface as the others' are. Not compared: braking against running at the new strength. Asked for next: every "light" texture emissive, which would cover these lenses too.
- Files: `src/gt4r/race/car_lamps.*`, `src/gt4r/race/car_visual.*`, `src/gt4r/app/race_world.cpp`, `tests/test_car_lamps.cpp`; engine: `src/scene/model.h`, `src/render/cinema_pass.cpp`, `src/race/lamp_glows.h`.

## 2027-01-01 — Fuel with consumption off, A-Spec and B-Spec

- Reported: with consumption off, in A-Spec the player starts at the least and the opponents on a race's load; in B-Spec the other way round.
- Found: no race in the game's log had it off. All ran on "Original", the event's own rules, and that event counts fuel: the player started on the load saved in the car's settings (1 L for the Civic, a full tank for a car with none saved), the opponents on their planned 4 to 7 L. The same in both modes.
- Changed: a race that counts no fuel by its event's own rules now drops the settings' load too, as Off does. The log says at the start whether fuel counts and why.
- Verified headless with six cars, A-Spec and B-Spec: Off gives every car 0 L (for all races, for one event, in a quick race); Original on an event without fuel rules 0 L for all; on one with them the player's own load and the opponents' plans.
- Open: in free qualifying the opponents start on a full tank while the player uses the settings' load.
- Files: `src/gt4r/app/race_world.cpp`.

## 2027-01-01 — Pit boxes clear of the walls; opponents choose their own tires and fuel

- Reported: on some circuits (Deep Forest) the car goes straight through the pit lane into the wall at its end, trying for a box in the wrong place. Asked for: opponents that choose their own tires and fuel by the race's length and lap times, not the player's compound.
- The box: our added boxes were checked to lie on the lane, not that a car can get to them. With 24 or more cars the last one, always the player's, lay behind the wall where the bays end (24 cars: 690 wall contacts, no stop). `fit_pit_boxes` now wants 1.3 m to the walls along the way in and out, or what the course's own boxes have. Same fault on Deep Forest reversed, Midfield and a few more.
- Two more faults in a full lane: a car past its turn-in when its neighbor's box filled drove on; and a car leaving stood behind the one served ahead of it, each waiting for the other, for good, with the whole lane behind them.
- Strategy, rules revision 3 (`docs/specs/fuel.md` section 4): with tire wear on, each opponent picks the compound within its class and the fuel for the start by a plan of the whole race, and at stops the compound again from the wear it has shown. Gain against revision 2: 90 s a race where the player's choice was Racing Super Soft, 5 to 7 s where it was sensible.
- Limits chosen: only within the class (road, sports, racing), so GT races keep their difficulty; nothing chosen without wear, where the softest always wins; online the start stays the host's.
- A load for the planned first stint alone forced stops when the tires wore less than reckoned; it now covers the longest stint the estimate allows for.
- The pre-race list showed the player's compound for every car; it shows each car's own. Quick race's *Opponents' tires* now reads "Of your tires' class" and "Each its own class".
- Found on the way, older than this: a resumed race forgot for one step which drivers save fuel and what the pit traffic is, and so ran on a little differently. Fixed; `GT4R_SUSPEND_CHECK` passes before and after stops.
- Replays: a race by an older revision keeps its rules, but the boxes have no revision: an old replay with more than six cars and stops on a circuit whose boxes moved may run differently.
- Verified: a pad car's visit on 64 circuits with 20 and 32 cars (before the two lane fixes), then 81 visits into full lanes on Deep Forest, Midfield and Trial Mountain, and Kashiwa again. All stop at the box; none touches a wall on those three. The game: pre-race list seen, choices in the log, three suspend checks. Both suites, with this day's lamp and fuel work in: 700 run without a disc, 1171 with the Spec II disc; the failures are the two and the six known before.
- Open: on about ten circuits with tight bays (Akasaka, Tsukuba, Kashiwa, Motegi East and others) the car still brushes a wall, most of them with the disc's own six boxes too. Not driven by hand. Not tried: a championship or an endurance race from start to end.
- Files: `src/gt4r/sim/ai/{course_lines,pit_stops,pit_strategy,start_strategy,pit_tire_change,drivers}.*`, `src/gt4r/app/{race_world,screen_race,screen_quick_race}.cpp`, `tools/gt4tool/cmd_strategy.cpp`, `tests/test_{ai_pits,pit_strategy}.cpp`, `docs/specs/{fuel,physics}.md`, `docs/PLAYING.md`.

## 2027-01-01 — Tire treads: straight in the shops' drawings, off the sidewalls in the game

- Reported: in the shops' drawings some grooves cut diagonally across the tire, most on Road and Sports Soft. Asked for too: better treads on the cars' tires, and ones that do not eat into the sidewalls.
- The drawings: the rendered ones had their grooves by eye. All ran together towards the left end of the tire's top edge, and even the outline was up to 9 dots off any turned body seen from there. Rendering again would only have drifted otherwise, so all nine are now computed by `assets/tires/draw.py` (Python, numpy; needed only to change them): a turned body seen without perspective, each groove laid on it by its place. The line style is as before. The sidewall's ellipses moved by (4, 11) dots to fit, in the script and in `tire_pictures.cpp`: change them together.
- On the cars: the cuts ran over the whole shoulder, a bevel that is two fifths of the rubber seen from the side. They now end a little way down it, at a seam, and the rest is smooth. The treads are new, in the drawings' patterns, the tread a little grayer than the sidewall.
- Depth, asked for first on Dirt (equal black gaps between equal gray squares read as a checkerboard stuck on), then on all: a groove is drawn as deep as it is wide, with a round edge and walls lit from one corner over a floor of rubber, not black; a slick's wear holes too. Dirt's knobs are larger than their gaps, with a slit or a notch; the shop's drawing of it keeps its plain blocks.
- Cuts broke at the tread's edge on the Caterham Seven Fire Blade: its tire set has its U in patches. `lay_out_tire_columns` now lays every such tire out by the wheel's turn, as the common set has it, which also gives that car both labels opposite each other.
- Arrows pointed up seen from the front on the common tires; they now meet the road points first, in the icons and GT Auto's pictures as well. A right wheel is the left one turned half a turn, which turned its arrows too: the left wheels' tread is laid on the other way round, their letters are not (`dress_tire`'s `left`).
- One table still makes the cars' tires, the shop's icons and GT Auto's pictures, so those changed along.
- Cost: a picture takes about 20 to 30 ms, Snow 46 (before: about 35): every tread repeats in 256 columns and is worked out once.
- Verified: tests `tire_pictures_by_compound`, `tune_shop_tire_drawings`, `tire_group_icon_and_ground_pictures` (its icon check looked at one dot, where a cut now is; it looks along the middle row now). Seen: all 13 drawings, the icons, GT Auto's pictures from the test, the tire page at 1920x1080 for four kinds; in a race by day nine compounds on the Caterham, both front wheels on three, three on a Supra, one on a Prowler, by a temporary switch since removed. After the left wheels' change: both front wheels on the three sports treads, the left one from outside on Road, and both suites at their known failures again. Dusk and speed seen just before that change.
- Not seen: wet courses, GT Auto's page itself, phones. Judged from stills, not driven.
- Files: `assets/tires/`, `src/gt4r/race/{tire_pictures,car_visual}.cpp`, `tests/test_tire_pictures.cpp`, `docs/formats/model.md`.

## 2026-12-31 — The shops' tires redrawn in the manner of the disc's own

- Reported: our tire pictures come close to the other shop parts' but are not in their style of drawing. The disc's own tire drawings are the reference.
- What was unlike: shaded grays where the disc has one flat gray (204) under black lines; grooves as thick dark strokes where the disc outlines them; a wider, more upright tire. The icons were gray with ink lines where the disc's are flat in one color, their cuts open to the tile.
- The nine treads are now line drawings in `assets/tires` (about 470 KB, built into the program), rendered with Image Studio (Codex) from the disc's drawings for the style and ours for the tread, then cleaned: the gray set to the disc's, lines thickened a little, 3 dots to a unit. The disc's pictures themselves are not in the repository.
- The program sets the code, the name and the stripe on the sidewall, whose two ellipses were measured in the slick's drawing and serve all nine. A changed drawing must keep that outline. The hard compound's stripe is pure white here, or it would not show on the gray.
- The icons, and the groups' Tires icon, are flat in the disc's red with cuts open; the compound's bands stay, in duller colors.
- The drawn treads follow the kinds' patterns, not groove by groove the tires on the cars.
- Not changed: GT Auto's four pictures. The disc's there are shaded pictures of a car on the ground, not line drawings.
- Verified: tests `tune_shop_tire_drawings`, `tire_group_icon_and_ground_pictures`, `disc_menu_tune_shop_tires_by_compound`. All 13 drawings and icons looked at; the shop's group page and tire page seen at 2560x1440 with the HD interface pack beside the gearbox and differential pages, and at 1280x720 without it. Both game suites show only the six tests that failed before (11 failed checks without the disc, 22 with it).
- Files: `assets/tires/`, `src/gt4r/race/tire_pictures.*`, `CMakeLists.txt`, `docs/formats/{menu,model}.md`.

## 2026-12-31 — The ghost car see-through at night

- Reported: in a practice run at night the ghost does not look like one (Deep Forest, 21:42).
- By day it is drawn into half of each pixel's samples. At night nearly all light comes from the lamps' pass, which took the ghost for solid scenery: trim, lamps and plate came out solid, painted panels were missing. Same with ray tracing on or off, MSAA or none.
- Now the pass lights the ghost as a car, by half, and what is behind it by the other half (engine journal). The race hands over the ghost's items marked as a car's, with their last place for motion blur.
- Its own lamps do not glow. Away from any headlamp or track lamp it is dark, as every car is.
- `GT4R_RACE` has `ghost=<metres>`: a ghost that far ahead of the player, for pictures; a real one needs a finished lap.
- Verified: test `ghost_see_through_under_the_lamps` (needs `GT3R_TEST_GPU=1`; it found dots without MSAA that the stills had hidden). Stills: Deep Forest at 13:00, 19:00 and 22:00, ray tracing standard and off, MSAA 2 and 1, two cars, 5 and 22 m ahead; Trial Mountain at 22:00. Both game suites show only the six tests that failed before (11 failed checks without the disc, 22 with it). Not driven; not seen: a real lap's ghost at night, split screen, wet courses. The mirror does not use the lamps' pass and was not looked at.
- Files: `src/gt4r/app/{race_world,screen_race}.cpp`, `tests/test_ghost_light.cpp`, `engine/gt3r`.

## 2026-12-31 — No fuel, no fuel settings; the Fuel row in the page's own style

- Asked for: with fuel consumption off, every car at the least fuel and the fuel setting out of use, the same in every mode; the Fuel row on Parts Change/Settings to look like its neighbours.
- The weight was right already: a race that counts no fuel builds every car with an empty tank (`rules::fuel_start`), whatever load was chosen. Now a test holds it (`fuel_off_weighs_nothing_disc`: 1521 kg dry and with none counted, 1558 with 50 L), and a chosen load is no longer passed on or logged with the rate Off.
- The Fuel row goes gray with "Not used in this race" when the next run counts none: the chosen rate, else the race's own rules (`RaceWorld::rules_count_fuel`, the expression the race itself uses). The garage's page knows no race and keeps the row. "Starting fuel" goes out of use beside a rate of Off in Options, Arcade, the settings window, quick race, both creators and the online lobby; in Practice, Track Meet and Photo Drive also on Original, whose own rules count none. The saved load stays.
- The look: the column's icons and bands are one picture, a row short of the other columns', so the row had been drawn from flat rectangles. `menu/fuel_column.*` now makes a six-row picture from the game's two, with a pump in Weight Balance's color.
- Pitfall: the HD interface pack draws these tiles three quarters as wide, ending at the same place; the first pump was off its tile there. The pump goes by the tile now.
- Verified: tests `fuel_off_weighs_nothing_disc`, `fuel_column_picture_disc`, `fuel_column_of_a_wide_pack`, and row checks in the settings window's, Options' and Arcade's tests. Seen at 1920x1080 with a test save, Spec II disc: the row in use, its dialog, and grayed out before a Practice and an Event Synthesizer race with fuel Off; in use with the HD interface pack too. Both game suites show only the six tests that failed before (11 failed checks without the disc, 22 with it). Built but neither tested nor seen: the grayed row in quick race, the two creators and the online lobby. Not driven.
- Files: `src/gt4r/menu/{fuel_column,project}.*`, `src/gt4r/app/{fuel_setup,consumption_options,session_options,arcade_options}.h`, `src/gt4r/app/race_world.*`, `src/gt4r/app/screen_{race,quick_race,event_creator,online_lobby}.cpp`, `src/gt4r/app/campaign_creator_events.cpp`, `tests/test_{fuel_setup,session_options}.cpp`, `docs/PLAYING.md`, `docs/specs/fuel.md`.

## 2026-12-31 — A settings window before Practice, Track Meets, Photo Drives and the Event Synthesizer

- Asked for: time progression, fuel consumption and tire wear, with their rates, for Practice, Track Meets, Family Cups and Photo Drives, on a menu in the game's style before the pre-race page.
- The window is Spec II's own (gtmode's `SettingPopup`, the Event Synthesizer's). The three other buttons open it with our five rows alone; the Event Synthesizer, which has the Family Cup's place in Spec II, keeps its rows and gets ours below. The button's own checks (car, credits, dirt or snow tires) run before the window, and the fee is taken after its OK.
- The choices are the event sections that Options → Race edits: `[event.freerun]`, `[event.practice]`, `[event.photo_drive]`, `[event.eventgen_0000]` (its two-car and long rows too). Practice and Photo Drive had none before and took no settings at all. They go by the kind of session, not by course.
- The five rows are now one piece of code for the Options pages and this window (`ConditionRows`).
- Not changed: Power & Speed (the machine test has its own rules); R1's window on an event (its race length); Arcade. Gran Turismo 4 without Spec II has no such window: its buttons work as before, and Options → Race on the pre-race page sets the same.
- Verified: tests `session_options_*` (all four buttons, Cancel free of charge, a dirt course refused first, the window shared). Seen with a test save, Spec II disc, Tsukuba: every window; at 10x wear and x20 time all three sessions wore their tires and moved the clock; fuel at 10x burned in Practice and Track Meet and at the start of a Photo Drive; Practice under B-spec went on to a pit call; an Event Synthesizer race at 2x wear. Both game suites show only the six tests that failed before (11 failed checks without the disc, 22 with it). Not driven by hand; the fuel rate in a Photo Drive seen only over its first half minute; not seen: other discs, the online public test.
- Files: `src/gt4r/app/{session_options,consumption_options}.h`, `src/gt4r/app/screen_{menu_viewer,race}.cpp`, `src/gt4r/race/conditions.h`, `src/gt4r/menu/actors.cpp`, `tests/test_session_options.cpp`, `docs/PLAYING.md`.

## 2026-12-31 — Fitted tires on Gran Turismo mode's cars, stops across tire classes, shop codes on sidewalls

- Asked for: the shop's front Tires icon and GT Auto's four tire pictures in the new style; the fitted compound on the car everywhere in Gran Turismo mode, and at dealers the tires the car comes on; the shop's codes on sidewalls; the fault where a stop from sports to road tires left the sports ones; stops across classes where the event's rules allow it.
- The fault was the simulation's, not the picture's. The menu offers road and sports tires as one class, as the original's does, but the stop held the parts of the fitted half only, so the other half chosen left the car on its old tires. A stop now holds the parts of all paved kinds.
- The menu offers what the event's row allows (its tire limit, +0x4A), online the host's limit, and in Gran Turismo mode only kinds the car owns. Computer cars take their own kind again, as before.
- The base grip goes by the tire's width, which a stop does not read again (the original's rule): an NSX changed from sports to racing tires has 9.500 against 9.526 built that way. Left so.
- Codes: EC N1, CF N2, RD N3, H S1, M S2, S S3, SH R1, H R2, M R3, S R4, SS R5, DIRT DT, SNOW SN. The request's example had super soft as R4; in the shop it is R5.
- License tests put their car on tires of the test's own (48 of 53 unlike the car's, dirt and snow among them), so that page shows the test's. The missions' page has no car.
- Not changed: the cars of Arcade's menus, the red tire icons of the Settings page, cars whose tires have a shape of their own.
- Verified: tests `sim_pittires_event_rules`, `sim_pittires_across_classes_and_back`, `tire_group_icon_and_ground_pictures`, `disc_menu_tune_shop_tires_by_compound`. Seen at 1920x1080 with a test save, Spec II disc: both shops' pages, dealers (a road car, a used car, a race car), the garage, GT Auto after buying Sports Soft, a dirt license test. A stop at Tsukuba from road to sports tires and back, the band seen to come and go. Both game suites show only the six tests that failed before (11 failed checks without the disc, 22 with it). Not driven; not seen on screen: a menu narrowed by an event's limit, online.
- Files: `src/gt4r/race/{tire_pictures,car_visual}.*`, `src/gt4r/app/{menu_cars,race_world,screen_race}.*`, `src/gt4r/menu/{project,game_car}.*`, `src/gt4r/sim/pit_tires.*`, `src/gt4r/sim/ai/pit_*`, `tests/test_{sim_pittires,tire_pictures,menu_run}.cpp`, `docs/`.

## 2026-12-31 — The tune shop's tires drawn by tread and compound

- Asked for: the shop's illustrations of tires to show the tread and the compound, the icons as well as the large pictures.
- The disc has one line drawing and one icon a class. Now each of the thirteen kinds has its own, drawn from the table the race's tires are drawn from (treads, names, colors): the drawing with the compound and the tire's name on the sidewall and the stripe, in the shop's own manner (light gray, dark lines); the icon with the tread from the front between two bands of the compound's color, on the disc's tile. Road tires have no color, as on the car.
- The icons are gray, no longer the red of the shop's Tires group: a red tread hid the soft compound's red. The labels under them (N1, S1, R1) keep the red.
- `Project::image` gives them before the disc's or a texture pack's pictures; the script's table `pict_name` is changed so that each kind asks for its own icon.
- Pitfall: the menus keep textures under a key of about 512 sampled dots, so two pictures alike but for a thin stripe could share one. `tune_shop_tire_drawings` checks that no two do.
- Cost: 50 to 75 ms a drawing, on four threads from the shop's first page on; about 17 MB while Gran Turismo mode's project is open once the shop was visited. All thirteen at once at the first canvas size would have needed some 360 MB for a moment, hence four workers and a canvas no wider than the tire.
- Not changed: the shop's front page icon for Tires; GT Auto's four pictures of wheels by tire class.
- Verified: tests `tune_shop_tire_drawings` and `disc_menu_tune_shop_tires_by_compound` (the scripts' own page, all 13 icons and drawings); the page seen at 1920x1080 with a test save, Spec II disc, English. Both game suites show only the six tests that failed before. Not seen: the other discs and languages, a phone.
- Files: `src/gt4r/race/tire_pictures.*`, `src/gt4r/menu/{project,game_natives}.*`, `tests/{test_tire_pictures,test_menu_run}.cpp`, `docs/formats/{menu,model}.md`, `docs/PLAYING.md`.

## 2026-12-31 — Tire sidewalls: a colored stripe, two labels, makers' names

- Asked for, in steps: "GT" for "GRAN TURISMO"; a colored stripe round the sidewall as on Pirelli's F1 tires; two labels instead of four, opposite each other; no frame round the text, a wider band, smaller text; the makers' tires in the same style with the maker's name.
- The picture now goes round the tire once (2048x512) instead of twice. The compound stands opposite the tire's name, or the maker's where the disc's picture has one: 17 names in 34 of the disc's 55 pictures, known by the picture's texture key, so no list per car. Unknown pictures get the GT name.
- Paint was murky in the shade: the material returns 1.42 times more light and the drawn rubber is as much darker, so only the paint is brighter. Makers' names on road tires are white.
- The Prowler, the Caterham Seven Fire Blade and the Motor Triathlon Race Car, whose tires have another shape, are on the new pictures too (they name a maker). The first cars and the Tank Car keep theirs.
- Read by eye, not certain: YOKOHAMA in red on the RAZO Silvia, MICHELIN on the Motor Triathlon car. "P Zero" on the rally cars is written PIRELLI P ZERO.
- Ruled out: the stripe parting round the text in a frame (tried, looked like a name plate).
- Cost: 16 pictures for a full field load in about 120 ms (before: 48); 20 cars 3.8 ms a frame before and after. A compound of the class loaded goes on in 3 to 5 ms. One of another class would take 240 ms, but a stop chooses within the class fitted (`sim::PitTires`), so it does not come up.
- Verified: tests `tire_pictures_by_compound`, `tire_makers_of_the_cars_disc`; stills of all thirteen kinds and of twenty cars with makers' tires, one at night; compounds changed during a race by a temporary switch. Both game suites show only the six tests that failed before. Judged from stills, not driven; memory on phones not measured.
- Files: `src/gt4r/race/{tire_pictures,car_visual}.*`, `src/gt4r/app/race_world.cpp`, `tests/test_tire_pictures.cpp`, `docs/formats/model.md`.

## 2026-12-31 — Showroom wheels in races are no longer an option

- Asked for: on by default and out of the menus, as the baseline. It was on already except on phones and tablets; now it is always on, on every platform. The Display row, `[video] showroom_wheels` and `WorldSetup::showroom_wheels` are gone. An old `showroom_wheels = off` in config.ini is ignored, so nobody is left with it off and no row to change it.
- The world record keeps its byte for it, unused, so saved replays and suspended races still read.
- Only this game: the engine's own Gran Turismo 3 keeps its option.
- Verified: a race with `showroom_wheels = off` left in config.ini shows the detailed wheels and compound markings; the Display page without the row; both game suites show only the six tests that failed before. A record saved by an older build was not loaded.
- Open: phones and tablets not measured; they draw more in races than before and cannot turn it off.
- Files: `src/gt4r/settings/video.*`, `src/gt4r/app/{screen_settings,race_world,race_parts,world_record}.*`.

## 2026-12-31 — Tires show the compound fitted

- Asked for: markings that match the fitted compound, and reworked tire textures for each type. The disc has one picture a car, so thirteen are drawn in code (`race/tire_pictures`): Economy, Comfort, Road, Sports Hard/Medium/Soft, Racing Super Hard to Super Soft, Dirt, Snow. Each has its own tread and its name on the sidewall; the slicks are told apart by color.
- They follow the equipment, the pit stops (front and rear apart) and, online, the other players' stops. Two cars of one model can be on different compounds. With the crew out, the wheels taken off keep the old name and the new ones carry the new one.
- All compounds are made and uploaded as the race loads, in 60 to 76 ms, so a stop does not hitch for them.
- Consequence: cars whose disc tires carry a maker's name (Michelin, Bridgestone and others) show the game's own family instead. The first cars, the Tank Car and the Caterham Seven Fire Blade keep theirs, as do mod cars with a tire picture.
- Pitfalls: the rim covers the lowest part of the sidewall, about row 430 of 512 on; a white band drawn there did not show. The stop fits the tires one frame before the wheels come off (its 645th step from the end), not as the car leaves.
- Verified: test `tire_pictures_by_compound`; stills of all kinds but Comfort and Snow at Trial Mountain by day, some at night, Snow at Chamonix; five cars of one model on five compounds; a pit stop from Road to Economy in front and Comfort behind; the log of quick races on dirt, snow and tarmac (each car's compound is logged as the race loads). 20 cars, two runs each: 6.2 ms a frame before and after. Both game suites show only the six tests that failed before (11 failed checks without the disc, 22 with it).
- Found, not fixed: the scripted quick race (`GT4R_QUICKRACE`) crashes on a car label the disc does not have. The build before this work does too.
- Open: only with showroom wheels in races on. A film replay (states alone) shows the tires the race ended on. Online, split screen and the mirror were not looked at; the online part has no test. Judged from stills, not driven.
- Files: `src/gt4r/race/{tire_pictures,car_visual,pit_scene}.{h,cpp}`, `src/gt4r/app/{race_world,screen_race}.*`, `src/gt4r/net/{remote_car.h,net_field.*}`, `tests/test_tire_pictures.cpp`, `docs/formats/model.md`; engine `render/gpu_model`.

## 2026-12-31 — After the Trial Mountain playtest: pits, tail lamps, night paint, wheels, tires

- Pits, "cars crash into stopped cars": six fixed boxes were shared by the whole field. This fork had boxes for half the field and a queue; they were dropped for upstream's in the merge of 2026-12-30, which brought the collisions. Back, 16 m apart instead of 7.75 where there is room, with free boxes given out on arrival, drivers that brake for each other in the pits, and late turning in past a taken box. 20 cars sent in on one lap, Trial Mountain: 186 contacts and 4184 steps reversing before, none after (`docs/specs/ai.md`, "A larger field's pits").
- Tail lamps gone from the bonnet camera: the player's own body, drawn in that view, hid every lamp and trackside halo behind it. A car the camera sits in hides nothing now. Rear lamps also keep a least size on screen when far.
- Paint dull at night: stickers were drawn as glass (black, or negative under headlamps with ray tracing), the clear coat's reflection was dimmed with the night, and only the first 16 lights reached traced reflections. Rims cut out by a blended picture were glass too, and black (engine journal).
- Wheels swapping up close: the detailed wheels hung on the body's nearest level alone. They stay to half that size, with a margin between off and on.
- Tires flat: the showroom tire's own picture was drawn at about an eighth of its brightness. Its lettering and tread are brought out (`bring_out_tire`). The markings are the car's, not the fitted compound's: the disc has one tire set a car.
- Surface maps no longer need ray tracing. 20 cars at Trial Mountain, 22:00, mean of two runs: 9.0 ms a frame with ray tracing, 6.4 without. The build before this work: 8.3 with it.
- Pitfalls: a box fitted where the lane still curves stands on the driving line and jams everybody (first try, Trial Mountain and Mini). On the lane a car ahead has to be found by course distance: by the nose alone a queue round a bend is seen too late. A car that runs into the wall at the pit entry is sent in by the program's own rule; not a fault of the boxes.
- Verified: `ai_pits_full_field_{trialmt,deepforest}_disc` (every car served, no contact in the lane, saved and resumed with the lane busy), `ai_pits_boxes_all_circuits_disc`; the first by hand on seven more circuits (Laguna Seca 1 touch, Mini 2, Midfield 168 steps reversing, the others none); stills of both tracks. Both game suites show only the six tests that failed before (11 failed checks without a disc, 22 with). The tests against the original's own pit stops need the retail disc and were skipped.
- Open: cars still touch side by side at racing speed where they turn off for the pits. Seven circuits hold 13 to 15 boxes for 32 cars; at 7.75 m apart (32 cars on short lanes) nothing was raced. Online races share boxes. Judged from stills, not driven; the wheels in the pit cameras stood behind the crew, so their change was compared at set distances instead. Mirror and split screen not looked at.
- Files: `src/gt4r/sim/ai/{course_lines,drivers,pit_flow,pit_stops}.{h,cpp}`, `src/gt4r/race/{race_start,car_visual,track_lights,course_scene}.*`, `src/gt4r/app/race_world.cpp`, `tests/test_ai_pits.cpp`.

## Historical summary (2026-12-23 to 2026-12-31)

Compacted 2026-12-30 (102 entries; full text `git show 7a160e8e:JOURNAL.md`) and 2027-01-01 (25 entries; `git show 4993ea3f:JOURNAL.md`), one line each, in their old order.

- 2026-12-31, relief and gloss maps for every course, made as it loads; `[glow]` windows, start signals red until the start and again after the finish; 675 reflectors on the Nürburgring. Ruled out: studs there; telling a lit lamp from a still texture. Pitfalls: a pack's solid pictures have alpha 230 to 255; `course-glb` positions have x and z negated. Open: reflectors answer only the followed car's lamps.
- 2026-12-31, pit lanes and garages lit (`garage`, `lane` mounts). The grey washout was the lamps' highlight on the dry road and, in tunnels, darkness baked into vertex colors; not bloom. Pitfall: a garage is told from a bridge only by its metres in the layout.
- 2026-12-31, Trial Mountain and Deep Forest lit as race circuits, 64 lights. Failure: trees over the road passed for a tunnel's roof, so lamps floated; a roof gets lamps only where a layout asks. Pitfall: `course-glb` numbers several scenes' textures in one list.
- 2026-12-31, first night layouts for both tracks, skies on a dome without a skyline, lane paint back at night (`cinema_aux_decal.frag`). Pitfalls: checkpoints start mid-lap and are not the road's edges; `IniDocument` joins sections of one name; a new test file needs two builds.
- 2026-12-31, tire wear percent counted from new: 11 % where blue turns green, 100 % at the greatest. Pitfall: on Spec II a `GT4R_RACE` race without an event row takes the network battle's curve.
- 2026-12-31, time speeds from real time to x480, stored by value. Online an unknown number drops the whole record, so new rates travel in field 'V' and wait for every build to know them.
- 2026-12-31, tire and fuel figures moved beside their gauges. Wear had been wrong too: it mixed in the second wear and divided by the whole race after a change. Ruled out: restyling the strip in place. Open: 4:3, nitrous cars, split screen.
- 2026-12-31, AI pit strategy, fuel rules revision 2: -6.2 s (error 2.2) over 50 races. Rule: extras stay only if they gain over twice the error. Built and removed: compound choice (-0.35 s), undercut (slower). Pitfall: margins stacked into the plan brought early extra stops. Found: a rear axle far more worn than the front spins the AI.
- 2026-12-30, AI strategy reviewed: wear stops ignored the laps left, fuel stops changed tires even without wear, the starting-fuel estimate was 0.78 to 3.1 times the real use. The Caterham's drive-through at Tsukuba is the original's recovery rule, not strategy.
- 2026-12-30, Race Monitor: map numbers back after a merge took upstream's letters; tire and fuel panel for every car (the original fills it for car 0 only). Six cars or fewer keep the letters. No test covers the drawing.
- 2026-12-30, synced with upstream again (7 and 7 commits); `car_picker.cpp` keeps both sides. First playable copy on E:, no `portable.ini`, usual data folder.
- 2026-12-30, handoff. Pitfalls: `GT4R_NET_LOOPBACK=1` does not keep `--host` off the relay; a scratch data folder with a linked `mods` writes into the real one. Open: very angled headlamp shadows, jagged on walls and banks (start at `cinema_rt_shadow.comp`). An older stash was left alone (`sky-cycle work`).
- 2026-12-30, race options closed in Arcade's window and the campaign creator; a chosen starting fuel applies to computer drivers too.
- 2026-12-30, headlamp flares have a floor seen from the side (`kSideGlow`, ours). Ruled out: the car's own body hiding the lamp.
- 2026-12-30, rates, time of day, clock speed and starting fuel offered everywhere; event files carry the host game's keys (`ModEventRace::host`). The merge had removed none of them. Online untried between two machines.
- 2026-12-30, from Lux's 14 screenshots: running tail lamps after dark (full lighting only), brighter near cars, dim night dust, softer red glint on the bonnet.
- 2026-12-30, second playtest round: headlamp glint hid tail lights up close; stippled shadow ends fixed. Open: the spray pass costs 0.5 ms on a dry track, cause not checked.
- 2026-12-30, night and dusk fixes: white tires lit from behind, tail lights lost under following headlamps, reflections jumping at dusk; mirror flares at 3x. Cars up close at night are darker on purpose.
- 2026-12-30, synced with upstream 0.5.0 / engine 0.12.0; every branch but `master` removed after checking each was merged.
- 2026-12-30, performance and shadow work pushed to both forks, nothing upstream. On flicker or a crash try `GT3R_AUX_THREAD=0` first.
- 2026-12-30, G-buffer recorded on a second thread: day 6.55 to 5.43 ms, night 6.89 to 5.93. Open: Metal, split screen, VR, resizing mid-race.
- 2026-12-30, day-race CPU cost measured: about 1.8 of 2.7 ms is inside SDL_GPU. Ruled out: debug mode, sorting, visibility. Not done: batching the cars' draws.
- 2026-12-30, baked car shadows off under realtime shadows, on every course; the mirror keeps them. Lux accepts no visible car shadow at Hong Kong at night for now. Open: New York forced to 22:00 is nearly black.
- 2026-12-30, night races cheaper on the GPU (12.7 to 8.65 ms wait): headlamp rays shared per car beyond 40 m. `GT4R_HITCH=<ms>` logs long frames.
- 2026-12-30, launch update check off by default: upstream's relay answers with upstream's releases. The default has no test; the fork has no update notices of its own.
- 2026-12-30, forks pushed, merged branches closed: after Lux's playtest. Performance left as its own task.
- 2026-12-30, mods, skies and beams "lost" after the merge: not code; the rename moved the data folder from `GT4Revisited` to `GT4ApexSpec`. Data copied by hand; the code has no migration, so anyone upgrading meets the same empty folder.
- 2026-12-30, first big upstream merge (503 game commits): rule set: upstream's version where features match, a blend otherwise, fork features kept. Dropped for upstream's: field-sized pit boxes and queue, two-column custom race page, per-course opponent cap, manual field pager. Upstream's championship sidecar writes, ours is still read. Failure: a first pass lost the expanded solo-event fields (restored). Open: `campaign_disc_opening_matches_original`, `campaign_disc_presets_choose_separate_rules`, `mod_car_native_equipment` fail with the disc, never compared against plain upstream.
- 2026-12-30, night work merged to `master`: the shadow change costs nothing extra; a slower second playtest drive stayed unexplained.
- 2026-12-29, dusk and dawn hitches fixed: cars' shadows are built once, then scaled as drawn (`set_shadow_strength`), instead of rebuilt at each light step (12.5 ms a time).
- 2026-12-29, playtest recording (30 min, x60 clock, 23 cars): 25-35 ms frames clustered at dusk and dawn; led to the fix above. The mirror is almost black at night.
- 2026-12-29, playtest recorder: `build/playtest/monitor.ps1`, untracked. Capture of the full-screen game not tested.
- 2026-12-29, darker night, trimmed headlamps: night takes away 82 % of the unlit picture (`kNightDim`). Sky banding came from putting the night gain into 8-bit texels; it is now the draw's `color_tint`. Trap: a long worktree path cannot unpack spirv-cross; point `FETCHCONTENT_SOURCE_DIR_*` at another checkout's `_deps`.
- 2026-12-29, `sky-cycle` playtest diagnosed: the night grade runs after lighting, so it cannot darken unlit surfaces without dimming lamps. Ray-traced shadows cover only the first 16 lights; 48 lights at most.
- 2026-12-29, Windows rebuild of `sky-cycle` for playtesting: no code changes.
- 2026-12-29, beam cut-off fixed; night honours ray tracing Off: one headlamp pattern traced or not (`kTodThrow` 3.5 alone), night no longer forces ray-traced shadows. Open: 60 ms slow frames unexplained, crawling edges; `disc_menu_stock_showroom_warmed_while_idle` failed on the Mac, undiagnosed.
- 2026-12-29, beam cut-off cause: the road floor in `cinema_lighting.frag` faded on world up, so road rising ahead got no light. Trap: the device test sets `ray_tracing` itself; use `GT4R_DEVICE_TEST_RT=0`. A first no-RT timing was invalid for this.
- 2026-12-29, 16-car menu race: p99 60 ms, cause not measured. Earlier 23-car menu timings predate the tracing fix and are not a valid baseline.
- 2026-12-28, headlamp strength halved: Lux picked 0.5.
- 2026-12-28, beams too strong after the fixes: gains 1, 0.7, 0.5 and 0.35 rendered for the pick.
- 2026-12-28, headlights confirmed lit in Lux's own menu-launched race.
- 2026-12-28, black road at night fixed: `course_ahead.cpp` and `race_world.cpp` turn tracing on before the menus build the track. Cost with tracing Off not measured.
- 2026-12-28, black road, cause: the menus build the track before the race turns tracing on, so it kept no triangles and headlamps gave no light. Trap: scripted runs never build ahead, so stills cannot show this kind of bug.
- 2026-12-28, black road, moving car and visible window also lit in scripted runs; a temporary LAMPDIAG log was added (since removed).
- 2026-12-28, Lux saw no headlight pool; not reproduced by headless runs with the same car, hour and config.
- 2026-12-28, drive with all four headlamp changes: frame mean 16.67 ms, p99 19.70 (2 cars, full ray tracing).
- 2026-12-28, lift applied: headlamps no longer sink into painted tree shadows.
- 2026-12-28, painted tree shadows swallowed the headlamps: baked vertex shading is in the albedo. Chosen: lift road shading to at least 0.75. Ruled out: no shading on road (turns it grey-violet). The road classifier also takes some verges.
- 2026-12-28, road floor A applied: road at 22:00 clearly brighter near, mid and far.
- 2026-12-28, dim road, cause: it takes headlamps edge-on. Ruled out: headlight shadows, the 48-light cap, a floor of 1.0 (washes the near road).
- 2026-12-28, drive on the one-ray build: 23 cars, p99 17.88 ms, worst 54.12.
- 2026-12-28, one headlamp ray per car: full ray tracing at night about 24.9 -> 14.8 ms GPU (M4 Max).
- 2026-12-28, cost of full ray tracing at night: headlight shadow rays are nearly all of it. Ruled out: no rays for the followed car's lamps (lights trees that should be shadowed). Trap: the device test falls into recommend mode; set `GT4R_DEVICE_TEST_TARGET=60`.
- 2026-12-28, longer headlamp throw: a modest gain by eye; tests showed the undiagnosed showroom failure with and without it.
- 2026-12-28, headlight reach analysed: range 220 m and a smaller quadratic term proposed. Ruled out: raising `kTodThrowRayTraced` alone (blows out the near road).
- 2026-12-28, laptop kit on the Mac: no headlight pool without the time skies, because the hour's grade is then drawn over the lit picture (likely, not proven). Skies are not shipped, so a fresh install may have this. `unzip` cannot create the kit's `nürburgring` folder; use Python.
- 2026-12-28, first Mac build and disc run: 0 failures; the 11 simulated-input failures are Windows only.
- 2026-12-27, picked up on the Mac: status review, no code.
- 2026-12-26, body panels reflect: large panels take the paint path. Open: a few warm specks at the rear edge.
- 2026-12-26, car paint and windows follow one reflection law: at first barely visible, as big panels were classed matte by frame alpha; fixed by the entry above.
- 2026-12-26, both lamp paths checked: the ray-traced path needed its own strength (3.5 against 22; later unified). Open: rain, split screen, other courses.
- 2026-12-26, one pair of headlamps; fuel-load branch merged: the two added beams removed, the cars' own lamps carry the distance. Failure: earlier tuning of ray-traced constants did nothing in the stills used to judge it, as tracing was off.
- 2026-12-26, grey surfaces and double headlight pool: caused by an albedo floor and by clipped box beams. Trap: a negative `cos_inner` lights outside the cone in the GI and reflection shaders.
- 2026-12-26, the hour's sky in car reflections, relief under lamps: shader tools built and their output matched to the committed headers. Ruled out: the brightness ceiling as the cause of flat walls.
- 2026-12-26, second far beam: glslangValidator and spirv-cross built from `build/_deps`. The beam was later removed.
- 2026-12-26, headlights: boost 12x -> 6x and one long beam (later removed). Aim tilt alone barely moved the near patch.
- 2026-12-26, full lighting in every race but split screen, sun and lamps on the clock. Open: baked course shadows do not move.
- 2026-12-26, real headlights replaced the textured beams; clock at the top middle, lap times bottom left.
- 2026-12-26, thirteen skies wired in (`race/time_sky.*`): painted on the course's own dome and blended by the clock. Read from `<data folder>/skies/`, not shipped; missing any, the course keeps its own sky.
- 2026-12-26, race clock and start time on the HUD and pre-race page: hidden without a time of day and in license tests. Not checked: split screen, replays, Prologue.
- 2026-12-26, lighting benchmark: Lux accepted the thirteen stills (kept outside the repo in `../gt4-benchmarks/time-of-day/`); superseded once the real headlights came in.
- 2026-12-26, white car at night and straight-edged haze fixed: the reflection picture was not tinted; the haze came from the white wash, not the lamp glows.
- 2026-12-26, headlights light the surface: `Illuminate` blend added, since additive beams read as milky blotches. Rejected: warm, blue and five-layer tries.
- 2026-12-26, wider headlight cones: far half-width about 5.5 -> 11 m.
- 2026-12-26, lamp glows drawn after the night grade: missing tail glows were the day course's halo size and gain of 0, not the grade.
- 2026-12-25, brighter night lights: headlights clearly brighter, tail lamp dots not (cause found in the entry above).
- 2026-12-25, full lighting follows the hour (`grade_after_cinema`); `sky-cycle` synced with `master`.
- 2026-12-25, darker dawn and night, 30 m headlight fan. Failure: a first pass edited saturation instead of the white level (reverted).
- 2026-12-25, full Qwantani set fitted on the Nürburgring: night skies too bright for the track. Idea, untried: overcast and rain variants by AI edit.
- 2026-12-25, Qwantani night sky tried; the Poly Haven set covers all nine times.
- 2026-12-25, hour tint kept off the sky with `DrawItem::color_tint`. Ruled out: skipping the sky in the grade pass (no mask for sky pixels).
- 2026-12-25, sky seam and double tint: the seam was GDI+ resizing without `TileFlipXY`; clamping textures alone did nothing.
- 2026-12-25, photographic skies (Poly Haven, CC0) work behind the course's skyline once halved in brightness.
- 2026-12-25, a course sky is an opaque dome plus a blended skyline ring, so only the dome is swapped. Layout varies by course.
- 2026-12-25, upstream PRs 818 and 429 reviewed. Decided: no upstream PR, we continue as our own version. Take 818's adaptive grid and 8-entry replay guard; keep our consumption, paging and career code.
- 2026-12-25, sky direction decided: own skies per time of day behind each course's skyline. Ruled out: domes borrowed from the disc (the landscape changes with them).
- 2026-12-25, upstream contribution check: no monolithic PR; the replay camera gap fix would be the first candidate. Upstream closed PR 429 as unwanted extras.
- 2026-12-25, sky test with borrowed domes (`GT4R_SKY`, test only): a translucent dome showed a blocky horizon strip; ruled out depth fighting.
- 2026-12-25, design widened to a full day/night cycle. Decided: night stays realistic, track light sources come later, changes are gradual. Ruled out: brightening the night keyframes.
- 2026-12-25, time-of-day stills: 22:00 too dark to read. The night flag only lights lamps, so the design uses a base hour per course.
- 2026-12-25, time of day in events designed (`docs/specs/time_of_day_events.md`): mod events first, then disc endurance races behind a setting. Suspend/resume may drop a custom race's time of day (not tried).
- 2026-12-26, computer drivers plan fuel loads; fuel weight moves the balance: under fuel rules revision 1 (`docs/specs/fuel.md`). Failures fixed: no computer car was planned in standing starts; `Session::solo` crashed on the new list. Ruled out: judging the balance from computer lap times. Open: tank positions are invented values; online and timed races untested.
- 2026-12-26, starting fuel has its own row and dialog. Rejected: an overlay on Weight Balance. Open: in-race menu row, a real GT-mode save, touch, online, suspend.
- 2026-12-26, estimated tanks by class for unlisted cars (racing 100 L, else by weight). Once shipped, any change to the table needs revision 2. Open: rally cars likely high.
- 2026-12-26, real tank sizes behind a fuel-rules revision: 17 cars sourced. Ruled out: bumping `WorldRecord::kVersion` (refuses old replays); the Prius and MR2 GT-S (sources disagree). Open: online race and pre-change replays untested.
- 2026-12-25, does fuel load affect wear and handling? Yes, through mass (0.74 kg/L): +0.04 to +0.29 s a lap full against empty. Decided: no opt-in mode, stay true to GT4. Ruled out: a separate fuel term in wear. Yaw inertia, collisions and slope still use dry mass.
- 2026-12-26, renamed to GT4 Apex-Spec. Decided: no migration of GT4 Revisited saves. Kept on purpose for cheap merges: `gt4r` identifiers, CMake project name, Java package, LICENSE line, `GT4R_UPSTREAM`. Open: Discord status uses upstream's application.
- 2026-12-25, full 32 on long courses: the grid steps back over gaps up to 250 m; 88 of 111 courses take 32. Replays above 8 cars work; only the card-format copy is skipped. Open: tails far behind the line (Hong Kong 1.1 km).
- 2026-12-25, PR 818's adaptive grid and replay guard ported with authorship. Kept ours: rolling-start maths and driving-line heading. Open: points and prizes with trimmed fields.
- 2026-12-25, upstream GT4 and GT3 Revisited merged (35 commits): `backup/*-before-merge-20261225` branches made (since removed). Upstream's moved `nightly` tag not taken.
- 2026-12-25, feasibility map for content expansion: `docs/CONTENT_EXPANSION.md`; each initiative to be tackled separately. Used-car listings and new halls need engine work.
- 2026-12-25, two Spec II menu tests fixed: a retired player's grid number had become the road position (real bug); the Sunday Cup prize expectation was stale.
- 2026-12-25, online "Original" tyre wear means no wear; old `tire_wear=1` loads as 1x. Tradeoff: the host then needs every member on a build that knows the rates.
- 2026-12-25, verification pass on consumption and telemetry: found the online label and migration faults and the two disc test failures fixed above.
- 2026-12-25, replay camera coverage, consumption controls, live telemetry: uncovered positions take the script's periodic record, covered shots unchanged. Ruled out: the old Off/On/Heavy setting; telemetry as recorded replay data. Open: long endurance and refill behaviour.
- 2026-12-24, expanded-event refinements published to `32car-ui`.
- 2026-12-24, GT career fields by category (Lux's numbers): Beginner 8-10, Professional 16, Extreme 24, Endurance 32, National 10-20, One-make 10. Ruled out: race-code prefixes as the category (Spec II mixes them). RACE bytes stay as the reward baseline. Trap: a new test file needs a second build, or a stale binary runs 0 tests.
- 2026-12-24, global GT field setting removed. Decided: fields are defined by the event. Award page showed 6th for a P13 finish; the credits were right, the display was cut to six.
- 2026-12-24, pit boxes sized to half the field: worked on 64 circuits, later dropped for upstream's. Failure on the way: queued cars held an off-lane flag and missed service.
- 2026-12-24, grid heading and optional qualifying: extra places follow the course's driving line. Ruled out: heading from checkpoints or paved-width centres (up to 73 degrees off). Decided: Entry opens the pre-race page; qualifying only when chosen.
- 2026-12-24, expanded grids no longer placed off the road or under it. Launch AI's 200 m look-ahead sent four cars into the pit exit; it now uses corner look-ahead off the native grid. Ruled out: raising grid or box indices.
- 2026-12-24, created events get their own banner, description and opponent list. Ruled out: pool length as the field size; a race-code mix-up with Sunday Cup.
- 2026-12-24, both upstreams refreshed and PS2 scope reassessed: nothing upstream helps a native PS2 build; a six-car Spec II backport is the practical first scope.
- 2026-12-24, separate PS2 Spec II image investigated: blocked at the native engine. No modified ISO exists; the one in `E:\Console games\GT4-lux-PS2` is an unmodified baseline. Ruled out: a count-only patch.
- 2026-12-24, development moved to the fork (`GT4-lux`, now `GT4-Apex-Spec`) with its own engine fork `GT3-lux`.
- 2026-12-24, championship points and rewards by field size (Lux's choices): top half scores, credits scale by the square root of the field, A-spec stays capped at 200. Ruled out: proportional rewards, a higher A-spec cap. Custom tables win.
- 2026-12-24, independent tyre-wear and fuel rates (Original, Off, 0.5x to 10x) in Arcade, GT and online. Open: a two-pad Spec II snapshot diverges in steering (`InputExtra::follow_value` is not saved); online under real load untested.
- 2026-12-24, field size, qualifying and start position in the native Arcade Driving Options, chosen over Arcade Options because they belong to the race. Open: other discs and languages.
- 2026-12-24, 32 cars across modes, saves and online (16 people, 32 cars). Lux rejected shortcut-only qualifying: it is a button on the native row. Championship entrants in a file beside the save; a mismatch is refused. Open: old career statistics keep their original place ranges.
- 2026-12-23, upstream `master` merged into `32car-ui`: no conflicts, only the known input failures.
- 2026-12-23, branch compared with upstream: 15 commits of ours against 29.
- 2026-12-23, native finish results with paging and no timeout: explicit dismissal, as Lux asked. Ruled out: restarting the movie to change page (replays its entrance).
- 2026-12-23, grid paging and B-spec monitor inside the game's own screens. Goal set by Lux: every racing mode handles 32 cars in the game's screens, no separate viewer. Ruled out: repeating script `onInitialize` to refresh rows (restarts streams, resets focus).
- 2026-12-23, clean rebuild with the standard executable name.
- 2026-12-23, first full-field UI pass: a separate viewer, replaced the same day. Ruled out: only raising the disc movie's row count.
- 2026-12-23, custom race grid cap fixed: the event row's grid of 6 cut 31 opponents to 5.
- 2026-12-23, PR 429 (32-car custom races) merged on v0.3.0. Dropped its sun overlay call: v0.3.0 already draws the sun. The 11 simulated-input failures were already in stock v0.3.0.
