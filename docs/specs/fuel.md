# Fuel load: design

Status (2026-12-26): steps 1 to 5 of the order below are implemented. Step 6, the play test, is not done.

Goal: fuel is a decision the driver makes and feels, with no mode or toggle, close to Gran Turismo 4.

## What already exists

- Fuel weighs 0.74 kg a litre and is added to the mass and sprung mass (`sim/rules_fuel.cpp`).
- Manual refuelling: the pit menu's fuel choice fills the tank while the crew works; Cross or Circle stops it, and a bar shows litres / tank (`app/screen_race.cpp`, `app/race_hud.cpp`, `sim/ai/pit_flow.cpp`). Read in code, not play-tested. No work needed beyond a play test.
- 740 of the 744 stock cars are built with the same 80 L default; 4 have no tank (surveyed on Spec II 1.10).

## 1. Weight and tank size

Keep 0.74 kg/L: petrol is about 0.72 to 0.77. A racing car swings more because it carries more litres in a lighter car.

`race/fuel_tanks.cpp` lists tank sizes from published figures, each with its source. Every other car gets an **estimate by class**, which is not a figure of the real car: racing category 100 L; road, tuned and concept cars by catalog weight (under 800 kg 35 L, 900: 40, 1100: 45, 1250: 50, 1400: 60, 1600: 65, 1800: 75, else 85). Against the 17 sourced cars the weight bands are 6.1 L off on average, 23 L at worst (SLR). The estimate is coarse for rally cars, which count as racing. The four cars without a tank keep none. A sourced figure replaces the estimate by adding a row.

Consequence: weight and range differ from today for any car whose capacity changes.

## 2. Starting fuel

- A "Fuel" row under Weight Balance in the car's settings, opening its own dialog (`app/fuel_setup.h`): both are copies of the game's widgets. The column's icons and bands are one picture, a row short of the other columns'; ours (`menu/fuel_column.h`) is that picture with the sixth row of the column before it and a pump for its icon, made from the disc's or a texture pack's pictures.
- The dialog: a litres bar (1 L to the tank) and the car's weight with that fuel. OK saves, Cancel does not. Remembered per car in `config.ini [start_fuel]`, for all its races.
- The row and the dialog say how many laps of the race ahead the litres last ("5 L, about 3 laps"). It is an estimate (`sim/fuel_plan.h` `StartLoad`) from the car's power and weight, the course's lap and the fuel rate.
- Default, where no load was chosen: what the race takes by that estimate and a third more, half a lap and a litre in hand, at most the tank; a race by time counts at 70 m/s. Longer races start full, and so do free runs. Choosing the default saves nothing, so each race keeps its own; a full tank is saved as its litres. In the garage's page, which knows no race, the default reads full.
- Carried as `sim::Entry::start_litres` (0: full) in the world record (tag 3), the online lobby (tag `U`) and so in suspended races.
- A race that counts no fuel runs every car with an empty tank and no fuel weight (`rules::fuel_start`), whatever load is set. The row is then out of use ("Not used in this race"), by the chosen rate or else the race's own rules (`RaceWorld::rules_count_fuel`), and so is "Starting fuel" wherever the rate beside it is Off. The saved load stays. The garage's page knows no race and keeps the row.
- Only garage cars have the row; Arcade and quick races start on the default. Online the host's record says, and no chosen load is a full tank.
- No front/rear split is shown in the dialog, though the sim now moves it (section 3).

## 3. Balance shift

Front share of the fuel's weight by drivetrain (our starting values; the game's data has no tank position): FR, FF and 4WD 0.2, mid-engined 0.45, rear-engined 0.85.

`sim/fuel_balance.cpp` derives the fuelled values each step from the dry ones and the litres in the tank, with the ballast's arithmetic: axle distances, rear weight share, the body's extent and drawn offset about the centre of gravity, track blend, yaw inertia and its inverse, pitch lever and pitch gain. No fuel gives the dry values bit for bit.

Left dry: centre-of-gravity height, load-transfer constants, spring preloads and static axle loads, and the collision body built at the start.

Full tank, front share dry to full: S2000 50.0 to 49.2 %, Civic 60.0 to 58.8 %, Lancer 62.0 to 60.9 %, NSX 45.0 to 45.0 % (its share equals the mid-engined value), Alpine A110 40.0 to 41.4 %. The shift is about one point. Lap times under the computer driver, 1 L against full, were too scattered to separate its effect from the weight's; the play test has to judge it.

## 4. Computer drivers

- Same capacity, weight and refuel rate as the player. Only computer-driven cars; the player's car under B-spec follows the player's choices.
- Start load (`sim/fuel_plan.cpp`): the race plus a lap, a tenth over and a litre, capped at the tank. Only on a course with a pit stop line.
- Before a lap is driven, litres a metre come from peak power and the spec's fuel rate, times 0.025 full-power seconds a metre. Over six cars on four paved courses the load always covered what was burnt; the estimate ran from 0.86 to 2.2 times the real use, so some cars start heavier than they need.
- A time limit assumes 70 m/s at the start, then the car's own average.
- At a stop: what the rest of the race takes at the car's measured rate, a tenth over, never draining what is in it. The pit need no longer asks for fuel the race will not use.
- The above is rules revision 1; nothing of it is kept in the suspend data, being derived from the session's own state.

### The strategy (revision 2)

A deliberate departure from the original, for opponents only (`sim/ai/pit_strategy.*`, `PitStops::outlook`). The program's rule asks for a stop when a tire is past the wear limit or the fuel is short of the next entry, whatever is left of the race, and changes all four tires each time.

- **When:** once a lap, 40 m before the pit entry, the race's rest is compared with a stop here, with one at each later pass, and with none (time lost to worn tires, the way through the lane, the standing). A stop has to gain 1.5 s, or the fuel not reach the next entry with a margin. Fuel and tire stops combine by the same sum. The plan looks at most 120 laps ahead.
- **What:** tires are kept where fuel alone is sooner done and they last; without wear they are never changed. Fuel is filled for the next stint and a lap, or the race's end; a stop for tires takes on what its 12 s leave time for.
- **Start load:** full-power seconds a metre are `0.018 (PS / 300)^-0.33 (kg / 1200)^0.21`, half a lap and a third over.
- **Saving:** a driver takes corners at 95 % and the throttle at 85 % where that spares it a stop to the end.
- **Strays:** a car that hits the pit lane's wall past the entry still leaves by the lane (the program's way out), but takes the stop there if it gains by one.
- `PitCar::x64C`, unused for a computer driver, holds the fill, or that it saves or strayed. It was in the suspend data already, so the format is the same.
- The stop record gets the tires fitted (the Race Monitor's F and R).

Measured with `gt4tool strategy` (headless races of computer drivers). Worn tires cost a lap's share of about `f² + 0.6 r² + 3 max(0, r - f - 0.1)` for the grip `f` and `r` the axles are short of: worn rear tires behind fresher front ones make the drivers spin. The lane costs some 11 s and the slow stretch, before the standing. Against revision 1, a car's race was 6.2 s shorter (standard error 2.2; 50 races on ten courses, 120 cars, none used to tune it) and 15.1 s shorter (3.9; 24 races on four more). Single races vary widely and some are slower.

Tried and left out, gaining nothing beyond the noise: other tire kinds at a stop alone (-0.35 s, error 0.4; they came with revision 3's start) and stopping early behind a slower car (0.2 to 0.5 s slower).

### Their own tires (revision 3)

For opponents only, where the race wears tires (`sim/ai/start_strategy.*`, `plan_start`, `TireChoice`).

- **Kinds:** those of the class the car was given (road 0..2, sports 3..5, racing 6..10), which the event allows and the car has parts of for both axles. Without wear the softest would always win, so nothing is chosen.
- **The player's classes:** in a Gran Turismo mode event they may also fit the classes the player's garage car has, fitted or owned
  (`WorldSetup::rival_tires`, `reach`; whole classes, within what the event allows). Where tires do not wear, a car of a lower class
  then starts on the kind with the most grip. Quick and custom races keep to *Opponents' tires*. Kept in the race record (tag 4).
- **A kind against another:** lap time goes with its grip (`mu`) to the power -0.22; wear with the record's rate and `mu` to the power -1.1.
- **The start:** before the session is built, from estimates. Speed: `33.7 (PS / 300)^0.116 (kg / 1200)^-0.02 (mu / 1.3)^0.226` m/s. Tread worn a metre, times the record's rate: front `20 (PS / 300)^-0.157 (kg / 1200)^1.74 (mu / 1.3)^-1.08`, rear `17 (PS / 300)^0.75 (kg / 1200)^0.14 (mu / 1.3)^-0.93`. These are off by about half for one car in three, so every kind is judged by the mean of three races, with the wear 0.7, 1 and 1.45 times as fast. Kinds within a second and 0.1 % of the race are taken by turns, by the car's number.
- **The load:** the longest first stint of those three races and a lap, with the margin of revision 2; the whole race's when one of them has no stop. More goes in where the stop would else stand longer than its tires take.
- **At a stop:** the same plan as revision 2 over every kind, from the wear the car has shown. The kind chosen is fitted as the pit menu's.
- The choice is written into the race's entries before the record takes them: replays and resumed races read it there. Online, the start is the host's as before; the stops choose.

Measured as above, the figures above from 50 cars on six courses and three kinds. Against revision 2, each car alone on the course, both given the same tires to begin with: on Racing Super Soft a race was 90 s shorter (standard error 20; 7 races), on Sports Hard 6.6 s (1.9; 7), on Sports Medium or Racing Hard, near the best already, 4.9 s (2.3; 30 races, 149 cars, 81 of them faster). A single race swings by 10 to 20 s with a driver's spins.

## 5. Old recordings and the original-program checks

New tank sizes and balance change the simulation, and replays re-run it. The race record keeps a fuel-rules revision and each entry's tank (tag 3): older replays, the disc's demonstrations and `gt4r_diff` use the original rules. Online, the race runs by the latest revision every member's game knows (a later one than 1 is told behind the rest of the member's record, where an older game stops reading), and by the original rules when any has none; so a change to the table takes a new one. This is internal, not a player option.

Known limit: a replay saved only in the card format (`RPLD`) replays by the original rules, and older builds reading a new record ignore the tag and diverge.

Bumping `WorldRecord::kVersion` alone would refuse old replays instead.

## Order

1. Fuel-rules revision (so nothing later breaks replays).
2. Tank table.
3. Start load and weight readout.
4. Computer drivers.
5. Balance shift.
6. Play test, including the existing manual refuel.

## Not included

A separate fuel term in tyre wear (wheel load already carries it). Fuel weight in the Prologue step.
