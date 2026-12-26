# Vehicles as native VR

The plan for driving, flying and gunning in VR, what is built, and what has to be measured before the rest. The rules are in
`src/cockpit.h` (no engine in it), their test is `tools/cockpittest.cpp`.

> [!IMPORTANT]
> **Off by default.** `bf3vr.ini` `[vehicles] cockpit=1` turns it on, or `cockpit 1` on a line of `build\weapon.txt` while
> the game runs. Run in the game with the simulated headset (2026-12-26): a jeep, a helicopter and a jet all driven by hand.
> Nobody has tried it in a headset yet (row 206).

## What it should be

1. **You sit in the vehicle.** The cabin stays solid around you. It turns, banks and climbs with the vehicle; your head only
   looks about and leans inside it. No mouse, no aim search, nothing of the on-foot view.
2. **Your hands are on its controls.** You close a hand on the wheel, the bars or the stick and move it. Letting go lets go.
3. **What you can't reach still works.** The thumbsticks and triggers drive and fly too, so nobody is stuck.
4. **Nothing changes on foot,** or in a seat the mod doesn't know.

## Built (branch `vehicles/native`)

| Part | What it does |
| --- | --- |
| Which vehicle | The seat reader's mesh name, entry 0 and the player's controls. A name it doesn't know gives no cockpit: as before |
| The view | The game's camera kept whole, roll included, with the head put on it. Straight ahead is where you face as you sit down; a recenter takes it again. A lean goes along the cabin's own axes, 0.5 m at most |
| Car | Wheel by either hand or both, hand over hand; 135 degrees to the lock; it straightens when let go. Right trigger throttle, left trigger brake and reverse |
| Bike | Bars with both hands, 35 degrees to the stop. The same triggers |
| Helicopter | Right hand the stick (pitch and roll), left hand the collective, which stays where it is left. The left thumb sideways is the pedals. Right trigger fires |
| Jet | Right hand the stick, left hand the throttle, which stays where it is left. The left thumb sideways is the rudder. Right trigger fires |
| Tank, IFV, AA driver | You sit in the turret with the game's sight box standing still before you. The right hand closes on a gunner's grip: tipped to a side it turns the turret, tipped back it lifts the gun, the further the faster. The left thumb drives, the right trigger fires (#142) |
| A jeep's roof gun (Growler, VDV Buggy) | The jeep stands solid around you and turns with the road; swinging the gun turns only the gun. Close the right hand and point: the gun swings to where the hand points, 73 degrees a second at the most. Right trigger fires (#145) |
| Every other seat | As before |
| Changing seats, on a server | A tap of the right A: the next free seat, round and round. Taken seats are skipped. Holding A is still the reload. With the cockpit off too (#146) |

**With the cockpit off** the seats look and aim as before, but on a server the driver's thumbstick now reaches the game as a controller: throttle
and brake by degrees, not all or nothing (#141, [late-pad.md](research/late-pad.md)). A lean in the seat does not drive.

What the controls give goes to the game as its own controller: throttle and brake on the triggers, the wheel or pedals on the left
stick, roll and pitch on the right (`pad::SetMove`, `pad::SetLook`; [the game's layouts](research/late-pad.md)). On a server this is
an ordinary controller's input: the mod writes nothing into the vehicle.

`[vehicles] invert_pitch=1` turns the flight stick's fore and aft round.

## Measured in the game (2026-12-26, our server, Caspian Border, simulated headset)

| What | Result |
| --- | --- |
| `tools/scenarios/jeepdrive.txt` | 11 of 11, before and after the controller's fix |
| Jeep, wheel at 20 degrees, throttle 0.6 for about 3 s | turns about 3 degrees, the same left and right |
| Jeep, wheel at 45 degrees | turns about 25 degrees |
| Helicopter (AH-1Z) | collective climbs at 18 m/s; stick ahead flies ahead, back slows; stick right and left bank and turn that way; pedals turn 8 degrees a second |
| Jet (its mesh `vehicles/f18-f`; the server calls it F16) | off the runway on the hand throttle, climbs with the stick back, rolls with it sideways, rudder turns |
| Picture | the cabin stays put with the head turned and leaned; both gloves near the jeep's rim |
| Helicopter's picture in the air | the cabin stands at the same place level, 33 degrees nose down and banked, the head turned 30 degrees too; the world tips. Before the last fix the cabin slid out of view as the nose dropped: the game's weapon camera was given the walker's turn, which takes the pitch out (`viewturn::LocalOf`) |
| Tank (M1 Abrams, `tools/scenarios/tankgrip.txt`) | 12 of 12: the grip turns the turret and lifts and lowers the gun, the thumb drives, the trigger fires with the grip held, the left menu button is the scoreboard. The sight box stands at the same place with the gun up and down |
| Anti-air (LAV-AD) | the grip turns the turret and lifts the gun, the sight box stands still |
| Roof gun (`tools/scenarios/roofgun.txt`) | 8 of 8: the hand turned 30 degrees and lifted 10, the gun came to rest within 0.4 degrees of both; the picture stood still meanwhile |
| Roof gun, the jeep driven round a curve by VR_Stand | the picture turned with the jeep, about 90 degrees over 18 m; with the cockpit off it keeps its direction in the world and the jeep turns under you |
| Looking aside in either | the game's sight box has no side walls: past its edge the outside shows |

The wheel's first few degrees do little: that is the game's own steering curve, on top of the exact stick it is given.

Still to measure:

1. The jeep's own wheel: where it is from the eye. `WheelConfig::centre` is a guess. Taken with both hands the middle comes
   from the hands, so only the first one-handed grab depends on it.
2. Whether the builds that arrive with the mod's own rows (`rowsStale`) stay still in a fast vehicle: a head put on twice would
   show as a shake.
3. IFVs and boats, and the bike's bars.
4. The driver's arms: both gloves sit near the jeep's rim with the head turned and leaned (pictures); in motion, and in the other
   vehicles, not looked at.
5. Getting out: the seat ends and walking works; the view and the aim were not measured.
6. Whether other players see the seated head as before (#24).
7. In the headset: row 206.

## Later, in this order

1. **The hands on the drawn controls.** The gloves close on the vehicle's real wheel and stick, once their places are measured.
2. **Dials and sights:** the vehicle's HUD at a readable distance in the cabin, not on the face.
3. **Getting in and out by hand:** the door or the grab handle instead of a held key.
4. **Comfort choices:** a level horizon and a darkened edge, both off unless chosen.
5. **The rest:** the helicopter's gunner, the TOW and Kornet, the anti-air guns, the boats.
