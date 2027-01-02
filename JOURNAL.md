# Journal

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

## 2026-12-31 — Relief maps for every course, glowing signals and windows, reflectors on the Nürburgring

- Relief and gloss maps: every course's textures (or the texture pack's) get them as it loads, nothing stored and no list per course (engine: `scene/surface_maps.h`). Only with ray tracing on.
- Glow: `[glow ...]` sections of a layout name the textures and areas that shine (windows on all three tracks, Deep Forest's strip lights). Start signals glow by themselves, in the live colors of the game's palette animation.
- Start signals, asked for: red lit until the start, dark during the race, lit again when the player finishes; green lit throughout. In every race, not only with a time of day. The game's own animation lights the red ones one by one and puts them out before a long hold ends; that is gone. These are the start gantry's lamps: the tracks' models have none at the pit exit.
- Reflectors: `[reflectors]` in a layout, on for the Nürburgring: 675 on the outside of its bends, 409 on the guardrail and 266 on short posts; white on the way in, amber through the bend, red in tight ones. They answer the followed car's headlamps only, and take no light of the 64.
- Fixed: with the HD texture pack on, Trial Mountain's tunnel lamps never lit. The search for them skipped large pictures; it now looks at a reduced copy. Earlier stills had all been taken without the pack.
- Pitfalls: the pack's solid pictures have alpha 230 to 255, so alpha does not tell a solid texture. A reflector on a rail counts as hidden when the line of sight ends at the rail itself: it ends just off it (`TrackReflector::open`). The road's material 0 is its tarmac, which gives the real edge where the checkpoint lines do not. Positions in `gt4tool course-glb` files are the world's with x and z negated.
- Ruled out: studs on the Nürburgring (they belong to public roads: a later Sarthe); telling a signal's lit lamps from a still texture (it lit the dark red lenses).
- Verified: stills at 22:00 of the three tracks with and without the pack, the signals before the start, in the race and after the finish on both short tracks, the Nürburgring at noon, at 19:00 and with ray tracing off, Seoul, wet Tsukuba; frame time with 20 cars, two runs each at four places, alike within the spread between runs (medians before / after: Nürburgring 8.6 / 8.9 and 7.7-8.8 / 7.6-8.6 ms, Trial Mountain's tunnel 6.4-6.9 / 6.4-7.2, Deep Forest's pits 10.0-11.3 / 10.4-11.1). Making the maps takes under 0.1 s a course, 0.2 to 0.6 s with the pack, while it loads. New tests for glow sections, reflectors and a pack's large lamp picture. Both suites show only the six tests that failed before (11 failed checks without a disc, 22 with).
- Open: judged from stills, not driven; video memory with the pack, mirror and split screen not looked at. Reflectors do not answer other cars' lamps. The unlit corners of Trial Mountain and Deep Forest have none yet.
- Files: `src/gt4r/race/track_lights.{h,cpp}`, `src/gt4r/race/course_scene.{h,cpp}`, `src/gt4r/app/race_world.{h,cpp}`, `src/gt4r/app/screen_race.cpp`, `src/gt4r/app/screen_split.cpp`, `tests/test_track_lights.cpp`, `docs/specs/track_lights.md`.

## 2026-12-31 — Pit lanes and garages lit; no more grey roads and tunnels under lamps

- Pits: two new mounts for a layout, `garage` (a lamp over each bay's front and one in the bay) and `lane` (posts along the lane elsewhere). They follow the drivers' pit stop line, so a layout still holds no coordinates. Trial Mountain 26 garage lamps and 9 posts, Deep Forest 24 and 10; reversed courses too. 28 of the 64 lights are kept for the course, was 24.
- Grey washout (reported from play): most of it was the lamps' highlight on the dry road, not bloom nor the brightness ceiling, which was suspected first. Fixed in the engine's lighting shader, together with highlights that follow the texture's relief and gloss; windows grey without ray tracing fixed there too. Lamps a third stronger to make up.
- Tunnels were a second cause: the course bakes their darkness into the vertex colors, and the record the lamps read fell to its least value, one flat grey without any masonry. Lifted in the engine (`cinema_aux.frag`); dark walls shine less. The lamps painted on tunnel walls shine all around now, not only at the road.
- Measured on Deep Forest's pit straight, mean brightness of the road on screen: 103 before, 46 with no highlight at all, 55 after the fix (before the stronger lamps).
- Pitfalls: the driver file's lines are the world turned half round (x negated, y is z). A garage is told from a bridge or a stand only by its metres in the layout.
- Verified: stills at 22:00 of both pits, both reversed pits, tunnels of both tracks, the Nurburgring, Hong Kong, Seoul, wet Tsukuba, ray tracing off, and Deep Forest at noon; frame time with 20 cars at Deep Forest's pits alike before and after (medians 10.8-11.0 and 10.8-10.9 ms) and in Trial Mountain's tunnel (6.3-6.9 and 6.3-7.0 ms, five runs each); test `track_lights_at_the_pits`; both suites show only the six tests that failed before (11 failed checks without a disc, 22 with).
- Open: judged from stills, not driven; mirror and split screen not looked at. Normal and specular maps made from the texture packs were asked about: possible, not started.
- Files: `src/gt4r/race/track_lights.{h,cpp}`, `src/gt4r/app/race_world.cpp`, `tests/test_track_lights.cpp`, `docs/specs/track_lights.md`, engine `cinema_lighting.frag`, `cinema_aux.frag`.

## 2026-12-31 — Trial Mountain and Deep Forest lit as race circuits; 64 lights

- After a playtest (20 laps, time x60): too many lamps, too even, and some floating on Trial Mountain's back straight. The floating ones hung from trees: branches that meet over the road passed for a tunnel's roof, and every roof got lamps. Now a roof gets lamps only where a layout asks (`mount = roof`).
- Layouts by section: pits and line white from both sides, the corners that matter in pools, long stretches dark for the headlamps. Trial Mountain 48 posts (was 116 lamps), Deep Forest 37 posts and 12 under tunnel roofs (was 97).
- Trial Mountain's two tunnels light up from the lamps painted on their walls (`painted_lamps()` finds them in the textures).
- Full lighting takes 64 lights (engine), 24 kept for the course: 13 cars keep all theirs, was 10.
- Pitfall: `gt4tool course-glb` numbers the textures of several scenes in one list; the brighter copy of the tunnel lamps' texture there belongs to the scene for reflections, not to the scenery.
- Verified: stills at 22:00 around both laps, both reversed, at 19:30 with 20 cars, and at noon; frame time with 20 cars alike before and after (medians 8.4-12.0 and 8.5-9.1 ms at the pits, 6.7-7.0 and 6.5-6.8 in the tunnel); `tests/test_track_lights.cpp`; both suites show only the six tests that failed before (11 failed checks without a disc, 22 with).
- Open: not driven yet; mirror, split screen and wet races not looked at; the lighting shaders are without `spirv-opt` (engine journal).
- Files: `src/gt4r/race/track_lights.{h,cpp}`, `src/gt4r/race/course_scene.{h,cpp}`, `src/gt4r/app/race_world.cpp`, `tests/test_track_lights.cpp`, `docs/specs/track_lights.md`.

## 2026-12-31 — Trial Mountain and Deep Forest at night: skies, trackside lamps, road paint

- Skies: both tracks' skies are a dome without a separate skyline, which the hour's skies refused; they now paint it, each dome texture sized by the part of the sky it shows. Without installed skies the hour's color goes on each item, not over the finished picture, which had blacked out the headlamps' light.
- Lamps along the course (`docs/specs/track_lights.md`, the recipe for further tracks): a layout names stretches by the distance along the lap; positions follow from the road, walls and scenery. 116 lamps on Trial Mountain, 97 on Deep Forest, tunnels included. Both use one line so far: every 55 m, outside of the bends.
- Full lighting takes 48 lights, three a car: 16 are kept for the course, and the cars farthest from the followed one give theirs up.
- Lane lines and kerbs were gone at night (reported from stills): full lighting's record of surface colors left out blended layers. Fixed in the engine (`cinema_aux_decal.frag`).
- Pitfalls: the course's checkpoints start mid-lap and reach 26 m a side, so they are not the road's edges. `IniDocument` joins sections of one name: stretches need names of their own (`[run pits]`). A new test file needs two builds with Visual Studio; the first only regenerates the project and reports success.
- Verified: stills of both tracks at 22:00, 19:00, 06:00 and 12:00, reversed, with 20 cars, without skies; two loads with other cars and hours put every lamp in the same place; frame time with and without lamps alike (about 4.4 ms median); `tests/test_track_lights.cpp`.
- Open: judged from stills, not driven; mirror, split screen and wet races not looked at; pit straights have no lighting of their own; other courses have no layout.
- Files: `src/gt4r/race/track_lights.{h,cpp}`, `src/gt4r/race/time_sky.cpp`, `src/gt4r/race/course_scene.{h,cpp}`, `src/gt4r/app/race_world.{h,cpp}`, engine `cinema_pass.{h,cpp}`.

## 2026-12-31 — Tire wear percent counted from new

- What: the percent beside each wheel read 0 % for as long as the wheel was blue. It is now the way from a new tire to the wear's greatest: 0 % new, 11 % where blue turns green on the usual curve, 100 % at the greatest wear.
- Why it was so: a new tire's wear starts under 0 (grip 95 %, full at 0), and the figure took everything under 0 as not yet worn. Grip and pit decisions are untouched.
- Pitfall: on Spec II (the online public test's program) the network battle's curve has no blue part, and a race started by `GT4R_RACE` without an event row takes it. Check wear figures with a custom race's own curve (`race::put_tire_damage`).
- Verified: a computer driver on Trial Mountain with a custom race's curve, test `telemetry_wear_from_new_disc`: after laps 1, 2, 3 the front tires read 2-3 %, 5 %, 8-9 %, all still blue; then on past blue.
- Open: not seen on screen in a Quick race; not installed.
- Files: `src/gt4r/race/telemetry.{h,cpp}`, `tests/test_telemetry.cpp`.

## 2026-12-31 — Time speed: real time and slower rates

- What: Time speed offers Off, Real time (x1), x2, x5, x10, x20, x30, x60, x120, x240, x480 wherever it is set: Quick race, Arcade, Options → Race (all GT races, or one event from its pre-race page), the event and campaign creators, online. One table, `race/time_of_day.cpp`; stored by value, so saved settings keep their meaning.
- Online: the lobby's record sent the choice's number, and an older build drops the whole record on one it does not know. The record keeps the first builds' numbers (0 for a new rate); the speed itself follows in a new field 'V'. A race at a new rate waits for every player's build to know it.
- Verified: stills of the lists in Quick race, Options → Race and Options → Arcade; a race from 17:54 in real time shows 17:55 after 1:41; tests for every rate through config and lobby record, and an event's own page keeping real time.
- Open: not installed yet (the game was running); Arcade's own Driving Options window, the creators' and the lobby's rows not looked at with the longer list; two machines online untried.
- Files: `src/gt4r/race/time_of_day.{h,cpp}`, `src/gt4r/net/lobby.{h,cpp}`, `src/gt4r/app/campaign_creator_events.cpp`, `tests/test_net_lobby.cpp`, `tests/test_consumption_options.cpp`, `docs/PLAYING.md`.

## 2026-12-31 — Tire and fuel figures moved beside their gauges

- What: the telemetry strip is gone. Each tire's own wear stands beside its box of the diagram; liters/tank, liters a lap and laps left stand by the fuel gauge; in the chase and driver's views, B-spec's display and the Race Monitor's panel. Small text in the display's own outlined font, on the monitor the plain one of its rows.
- Wear was wrong, not only averaged: it mixed in the second wear, which falls again off load, and divided by the whole race's distance after a tire change (a car on fresh tires read 0.5 %/lap). Now the tread's wear over its greatest, a wheel at a time; the second only where a race counts it alone.
- The diagram, the gauge and (chase view) the warning signs stand 6 to 21 units further right while the figures show, to clear the pedals and the panel's edge.
- Verified: stills of the chase, in-car, B-spec, monitor and hybrid views at 16:9; the test suites below; `tests/test_telemetry.cpp` rewritten.
- Open: 4:3, nitrous cars and split screen not looked at (split screen shows no figures, as before). In B-spec's live view another car's figures show only on the monitor, as its gauges do.
- Ruled out: restyling the strip in place (done first, then replaced: the figures belong by the gauges).
- Files: `src/gt4r/race/telemetry.{h,cpp}`, `src/gt4r/app/race_hud.{h,cpp}`, `src/gt4r/app/screen_race.cpp`, `docs/PLAYING.md`.

## 2026-12-31 — AI pit strategy: plans by the race left

- What: fuel rules revision 2 (`kFuelRulesStrategy`), opponents only. Stops weighed once a lap against the laps left; fuel and tire stops combined; good tires kept at a fuel-only stop; start load from a new estimate; saving (95 % corner speed, 85 % throttle) where it spares a stop; a car stuck on the pit lane takes a stop if it gains by one; tires recorded at AI stops, so the monitor's F and R columns fill.
- Rule agreed beforehand for the extras: kept only if they lower race time by more than twice the error.
  - Saving: kept, about -1.1 s a car's race (error 0.4). On fuel-only races alone the two sets disagree (-3.7 and +1.3 s).
  - Compound choice: built, measured, removed. -0.35 s (0.4); it did cut stops by about a fifth.
  - Undercut: built, measured, removed. 0.2 to 0.5 s slower.
- Measured with the new `gt4tool strategy` against revision 1: -6.2 s (error 2.2) over 50 races on ten courses and 120 cars not used for tuning, better in 36, worse in 13; -15.1 s (3.9) over 24 races on four other courses, better in 23. Cars run dry: 5 against 6 of some 440.
- Old behaviour: 36 car results under revision 1 the same as those recorded before the change.
- Suspend: a race put back at 18 points ran on bit for bit (`pit_strategy_resumed_disc`).
- Tests: no disc 681 run / 11 failed checks, Spec II disc 1136 / 22, the same six failing tests as before. New: `tests/test_pit_strategy.cpp`.
- Found: a rear axle much more worn than the front makes the AI spin and can cost half a lap's time or more; the AI also laps no slower with corner speeds cut 3-7 % (fewer spins). Not used beyond saving.
- Pitfall: margins stacked into the plan made it commit to an extra stop early; they now apply only to the next entry and to the fill.
- Open: not raced by hand; online with an older build covered by the record's test only, not two machines; no replay file from before the change was played.
- Files: `src/gt4r/sim/ai/pit_strategy.{h,cpp}`, `pit_stops.{h,cpp}`, `drivers.{h,cpp}`, `sim/fuel_plan.*`, `sim/session.*`, `sim/suspend_snapshot.cpp`, `net/lobby.cpp`, `app/race_world.cpp`, `tools/gt4tool/cmd_strategy.cpp`, `docs/specs/fuel.md`.

## 2026-12-30 — AI tyre and fuel strategy reviewed (no code changes)

- Rules in code (`pit_flow.cpp` `pit_need`, `pit_stops.cpp`, `fuel_plan.cpp`): a stop is asked for when the fuel left will not cover the way to the next pit entry plus a lap (or the race's end), or when a wheel's wear grip is under the limit. Every AI stop changes all four tyres on the same compound; fuel is topped up to what the race needs + 10 %.
- Observed, headless Tsukuba, 8 cars, 15 laps. Fuel 5x: only the two cars whose tank could not last stopped (laps 13, 14). Tyres 3x: stops every 4-6 laps. All at 1x: tyre stops on laps 11 and 13. All at 10x: one car stopped on lap 14.
- Weak points: the wear request ignores the laps left; a fuel-only stop changes tyres even with wear off; no pace saving, compound choice or undercut.
- Measured with temporary logging (removed): 8 cars, Tsukuba at 1x, 3x and fuel 5x, High Speed Ring at 3x. A stop costs about 20-30 s at Tsukuba, 30-40 s at High Speed Ring. The AI asks to stop when a wheel's grip is under 0.88; laps get clearly slower (about 10 % and up) only near 0.8 and below. Noisy: traffic is in the lap times.
- The starting-fuel estimate is 0.78 to 3.1 times the real use: too low for the weakest car (55 PS), about 2.4 times for the strongest (928 PS). Our fixed 0.025 full-power seconds a metre is the cause.
- The pit-lane drive-through is not strategy: the Caterham runs onto Tsukuba's pit lane past the entry, touches the wall, and the original's recovery rule (`PitFlow::pass`, contact on the lane) sends it out through the lane. It is past the point that counts a stop, so no service is given.
- Open: the monitor's F and R tyre columns stay "-" for AI stops (`PitStops::before` records a kind only when one is chosen).

## 2026-12-30 — Race Monitor: map numbers back, tire and fuel panel for every car, strip moved

- Map: fields over six again show dots, with the followed car's `#n` number. The first upstream merge that day (74a85181) had taken upstream's letters A-F plus dots; the loss was not recorded then. Six cars or fewer keep the letters.
- Panel: a rival's wheels were black and its gauge empty because `RaceScreen::fill` shows wear and fuel for car 0 only (the original's rule, kept on the live view; not caused by the merge). `fill_monitor_panel` now fills it for the followed car. Black wheels / a dim gauge still mean wear or fuel is off.
- Strip (fuel, range, tyre): moved from the right edge, where it covered that panel, to over the car's picture. Ruled out: the side margin (narrower than the strip, none at 4:3, used by the touch buttons); flush with the rows' left edge (covers the grid letter in six-car fields).
- Verified: Release build; headless B-spec stills at 16:9 with 6 and 12 cars, wear and fuel at 10x (AI tires green to red, gauge falling). Tests: no disc 11 failed checks, Spec II disc 22, the same six tests as before.
- Open: 4:3, a tall car under the strip and a real race not looked at. No test covers the monitor's drawing.
- Files: `src/gt4r/app/race_hud.{h,cpp}`, `src/gt4r/app/screen_race.cpp`, `docs/PLAYING.md`.

## 2026-12-30 — Synced with upstream again; playable copy placed on E:

- Merged `upstream/master` (618cd1ac, 7 commits) and the engine's (8ccf6dec, 7 commits). Brings stock figures and Filter / Sort to the Event and Campaign creators' car picker, and online course pictures that hash the same on every zlib.
- Conflict: `car_picker.cpp`, both sides kept. Quick race keeps the fork's classes-and-makers picker, which has no filters; the creators use upstream's.
- Verified: Windows Release build; no-disc 675 run / 11 failed checks, Spec II disc 1129 run / 22 failed (counts as before the merge); engine tests without a disc 0 failures. Headless stills from the installed copy: a Nurburgring race, both car pickers, the filter window.
- Installed (`cmake --install build --config Release --prefix <folder>`) beside the ISO in `E:\Console games\GT4-Apex`. No `portable.ini`: it uses the usual data folder. No ANGLE DLLs (Vulkan GPU).
- Open: not driven by hand; online course sharing not tried between two machines.
- Files: `src/gt4r/app/car_picker.{h,cpp}`, `engine/gt3r`.

## 2026-12-30 — Handoff: session closed, state for the next one

- Changed: `master` pushed through 008b1d72 (engine 984846be) on both forks; main checkout pulled, `gt4r.exe` rebuilt at 21:32; old worktrees removed.
- Verified: remote hashes matched after the push; the build log had no errors. The rebuilt exe has not been launched or driven.
- Open: drive the new race options; very angled headlamp shadows (jagged on walls and banks) still not reproduced (start at `engine/gt3r/src/render/shaders/cinema_rt_shadow.comp`, headlamp rays); online untried between two machines.
- Test pitfalls: `GT4R_NET_LOOPBACK=1` did not keep `--host` off the relay; a scratch data dir with a linked `mods` folder writes into the real one.
- Left alone: an older stash (`sky-cycle work, before fuel-load merge`); this journal is past its compaction size.
- Files: `JOURNAL.md`.

## 2026-12-30 — Closing the gaps in the race options; menus seen on screen

- Added the three rows of conditions to Arcade's Driving Options window; full rates, time of day, clock speed and starting fuel in the campaign creator's All races (`[races]` keys); a chosen starting fuel now applies to computer drivers too.
- Seen on screen: Arcade window, Options Arcade and Race pages, Quick race event setup, custom page and Tires, event creator race page, campaign All races, online Race rules.
- Verified: disc and no-disc suites after updating `arcade_driving_options_disc` for the new rows; new `campaign_race_rates_and_conditions_for_every_event` passes on Spec II. Engine unchanged, suite not rerun.
- Open: not driven; online untried between two machines. Angled headlamp shadows still not reproduced (AI-driven night stills at Nürburgring did not show them), nothing changed.
- Test note: `--host` with `GT4R_NET_LOOPBACK=1` still opened a session through the configured relay.

## 2026-12-30 — Headlamp flares seen from the side; menu check

- Own headlamps looked dim because the original's directional falloff leaves a lamp seen off its axis with only its halo. With lit lamps on full lighting the glow now has a floor (`kSideGlow`, ours). Applies to every car.
- Verified: stills head-on, side before and after; Options Race page seen on screen with all five rows fitting; no-disc 675 run / 11 failed checks (same as before), engine 0 failures. Disc suite not rerun.
- Ruled out: the car's own body hiding the lamp (more ray clearance changed nothing).
- Unlit tail-lamp shots were from 17:04, before that day's running-lamp fix; a Lancer EX lights its lamps now.
- Open: very angled headlamp shadows (jagged on walls, banks) not reproduced, nothing changed. Arcade page, quick race, creator and lobby rows not seen on screen.
- Files: `engine/gt3r/src/race/lamp_glows.{h,cpp}`.

## 2026-12-30 — Fuel, tyre, time-of-day and starting-fuel options across Arcade, GT events, quick race, creator, online

- Asked as "restore the multipliers": the upstream merge had removed none of them. Arcade and Online had the full rate list; the event creator and Quick race's event setups had upstream's Default/1x/2x/4x.
- Added: full list in Quick race and created events; time of day, clock speed and starting fuel on the Options Arcade/Race pages, Quick race, created events and the online lobby; per-event GT settings from the pre-race Options button.
- Engine: event files carry the host game's keys through (`ModEventRace::host`).
- Verified: disc 1127 run / 22 failed checks, no-disc 675 / 11 (same failures as before), engine 0 failures. New tests: page fit and per-event save, layering, lobby record.
- Open: `gt4r.exe` not relinked (the game was running), so nothing has been seen on screen or driven. Lobby now has three more rows, layout unchecked; online untried between two machines. Campaign creator's all-races options still 1x/2x/4x.
- Files: `race/conditions.h`, `app/{consumption_options.h,screen_race,screen_quick_race,screen_event_creator,screen_online_lobby,race_world}`, `net/lobby.*`, `formats/db/mod_events.*`.

## 2026-12-30 — Fixes from Lux's 14 screenshots

- Running tail lamps after dark (full lighting only), brighter nearby cars, dim night dust, softer red glint on the bonnet.
- Verified: stills; no-disc 673 run / 11 failed checks, disc 1125 run / 22 failed (same as before), engine 0 failures.
- Open: not driven, not pushed.

## 2026-12-30 — Second playtest round: close-range tail-lights, shadow grain

- Mirror flares and dusk/dawn confirmed good by Lux's drive.
- Fixed: headlamp glint hiding tail-lights up close; stippled ends on headlamp shadows.
- Verified: stills; no-disc 673 run / 11 failed checks, disc 1125 run / 22 failed (same as before), engine tests 0 failures.
- Open: not driven. Spray pass costs 0.5 ms on a dry track (cause not checked).

## 2026-12-30 — Playtest fixes for night and dusk

- Fixed: white tyres lit from behind; tail-lights lost under a following car's headlamps; car reflections jumping at dusk and dawn. Added: lamp flares in the rear-view mirror (3x size); shorter shadows from headlamps behind.
- Cars up close at night are now darker under headlamps, on purpose.
- Verified: stills; no-disc 673 run / 11 failed checks, disc 1125 run / 22 failed (counts and disc failure names as before); engine tests 1 timing failure that passes alone.
- Open: not driven. Lighting full with RT off and mirror flares on a static night course not seen. The dusk fix removes the one hard switch found; confirm the flicker is gone by driving through dusk.

## 2026-12-30 — Synced with upstream (0.5.0, engine 0.12.0); extra branches removed

- Merged `upstream/master` in both repositories (3 commits each). Conflicts: README (kept the fork's text, added upstream's mod links) and the engine pointer. Engine now has an `upstream` remote (`matt-pulsipher/GT3-revisited`).
- Removed every branch but `master`, local and on the forks, after checking each one's commits were in the fork's or upstream's `master` (`pr-818` was upstream PR 818, merged there). Other worktrees are left on detached HEADs, files untouched.
- Verified: build; no-disc 673 run / 11 failed, disc 1125 run / 22 failed (same tests as before); engine tests 0 failures.
- Open: the merged build has not been driven.

## 2026-12-30 — Performance and shadow work merged and pushed

- Engine `master` (388c9938) to `luxsolari/GT3-lux`, game `master` to `luxsolari/GT4-Apex-Spec`, both fast-forward. The working branches are pushed too. Nothing sent upstream.
- Open: Lux asked for the push before driving the build. If flicker or a crash shows up, try `GT3R_AUX_THREAD=0` first.

## 2026-12-30 — Day races faster: G-buffer recorded on a second thread (engine submodule)

- Visible window, no frame cap, 16 cars at the Nurburgring: day 6.55 -> 5.43 ms a frame, night 6.89 -> 5.93 ms. `GT3R_AUX_THREAD=0` turns it off.
- Verified: stills, no-disc 672 run / 11 failed and disc 1124 run / 22 failed (same as before), engine tests 0 failures.
- Open: not driven by hand; Metal, split screen, VR and resizing mid-race not checked.

## 2026-12-30 — Day-race CPU cost measured; no cheap fix, nothing changed

- Early scene pass, 16 cars at the Nurburgring: about 2.7 ms for 2,359 draw calls from 268 meshes. Visibility, gathering and sorting are under 0.07 ms together.
- With per-call timers (which add overhead: 3.0 ms total), about 1.8 ms was inside SDL_GPU (draw 1.07, sampler binds 0.34, pipeline binds 0.19), about 1 ms in the game's per-draw work.
- Ruled out: SDL debug mode (off unless `[video] gpu_debug = 1`); sort cost; visibility cost.
- Not done, both larger changes: record the G-buffer pass (about 0.9 ms) on a worker thread; batch the cars' draws, which change pipeline on most draws and are held to the game's own order.

## 2026-12-30 — Baked car shadows off under realtime shadows; open performance items

- With full lighting, neither of the game's car shadows (thrown shape, patch underneath) is drawn, on any course, day or night. Lux reported double shadows under cars. The mirror keeps them (no realtime shadows there).
- Verified: Nurburgring stills at 12:00, 17:30, 22:00 (the soft patch is gone, the sun shadow still grounds the car by day); Hong Kong at night shows no visible shadow under cars. Lux accepts that for now: this is the base for dynamic day/night tracks, each to be reworked for it.
- Hitches: 16-car Nurburgring, windowed, 20000 frames each, day and night: no slowdown reproduced (99% 17.4 ms; worst after startup 53 ms night, 26 ms day). Scripted runs pace at 60 fps, so an unlimited frame rate is not covered.
- Earlier playtest logs (`game-rebuild-playtest` worktree): race 99th percentile up to 25 ms at sunset with CPU work under 7 ms, so GPU-side.
- Suites: no-disc 672 run, 11 failed; disc 1124 run, 22 failed (same counts as before); engine `gt3r_tests` (standalone build, no disc) 0 failures, 394 skipped.
- Open: day CPU cost (scene draw recording); New York forced to 22:00 renders nearly black with no headlamp throw, same on the unchanged engine; rain, moving cameras, Full ray tracing not looked at.

## 2026-12-30 — Night races cheaper on the GPU; day races unchanged (engine submodule)

- Engine: headlamp shadow rays shared per car beyond 40 m, rays kept inside the beam, per-pass GPU timer (`GT3R_GPU_PASS_TIMING`). Details in the engine journal.
- Nurburgring, 16 cars, 1920x1080, headless: night GPU wait 12.7 -> 8.65 ms. Day CPU + GPU about 9.2 -> 9.4 ms, within run-to-run noise.
- Verified: day and night stills against the old build; no-disc suite 672 run, 11 failed (the simulated-input tests, as before); disc suite 1124 run, 22 failed with the same six failing tests on the unchanged engine. The engine's own `gt3r_tests` were not built or run.
- Open: no windowed playtest, so frame pacing and the earlier unexplained slowdown are not addressed. `GT4R_HITCH=<ms>` logs long frames. Day races are CPU bound, mostly scene draw recording.
- Stills: kept outside the repo, in the session group's shared notes folder (`perf-stills/`).

## 2026-12-30 — Launch update check off by default, brought into `master`

- `Updates::enabled` defaults to off: upstream's relay answers with upstream's releases. A saved `[online] update_check` still wins, and *Check now* is unchanged.
- The change and its docs were written on 2026-12-26 and left uncommitted in the rename worktree; applied here unchanged.
- Verified: Release build of `gt4r` and `gt4r_tests`; no-disc 672 run, 11 failed checks (the simulated-input tests, as before). The default itself has no test and was not checked in the running game.
- Open: the fork has no update notices of its own.

## Historical summary (2026-12-23 to 2026-12-30)

Compacted 2026-12-30: 102 older entries, one line each, in their old order. Full text: `git show 7a160e8e:JOURNAL.md`.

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
