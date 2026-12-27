# The Abrams' roof .50 with both hands (Fear No Evil, Thunder Run)

Code: `src/roofgun.h` (everything pure), `src/roofrun.h/.cpp` (its game side), `src/roofhands.inc` (the free hands), rows in `src/mountgun.h` `kRoofGuns`.
Tests: `tools/roofguntest.cpp`, `tools/mountguntest.cpp` k1 to k5, both with the made-up tank of `tools/roofsim.h`. Written 2026-12-21 from the game's files; nothing here has
been seen in the running game yet but the two facts marked [game].

## The seats

| Level | Vehicle's mesh, as the reader names it | Entry | What |
|---|---|---|---|
| Fear No Evil (SP_Tank_b) | vehicles/m1a2/m1abrams_sp007_Mesh [game: the name] | 1 | the roof M2HB: the ride in, the last stand |
| | the same | 2 | inside the turret, no gun of the player's: "the quiet seat" |
| | the same | 0 | the driver's (lane tank's) |
| Thunder Run (SP_Tank) | vehicles/m1a2/m1abrams_sp_rail_Mesh | 2 | the roof M2HB: the ride along the highway |

"Is he at the roof gun?" is `roofgun::AtRoofGun(SeatRead)` (pure), or `roofrun::AtGun()` in the running mod; `roofrun::InSeat()` counts the quiet seat too.

## The places (metres; x left, y up, z ahead)

All from the vehicles' own data (the component trees of `M1Abrams_SP007` and `M1Abrams_SP_Rail`) and the gun's mesh:

| | SP007 | SP_Rail |
|---|---|---|
| the ring's axis in the tank (main turret ahead) | -0.5529 2.7257 -0.5831 | -0.5529 2.7256 -0.5831 |
| the main turret's axis in the tank | -0.0279 1.5595 0.1415 | the same |
| the gun's pitch pivot from the ring's axis | 0.0265 0.1039 0.7812 | 0.0274 0.1040 0.7812 |
| the camera from the pivot | -0.0116 0.3609 -0.8938 | -0.0016 0.3609 -0.8938 |
| so the eye from the ring's axis | 0.0149 0.4648 -0.1126 | 0.0258 0.4649 -0.1126 |
| each grip's middle from the pivot | +-0.0635 0.086 -0.452 | the same mesh |
| pitch, down and up (degrees) | -20 25 | -20 20 |
| FOV, zoomed | 55, 22 | 65 |

- The grips are the two upright cylinders of the M2's spade grips (part 26 of SP007's mesh, part 15 of the rail tank's: x 0.0635, y 0.038 to 0.134, z -0.474 to -0.43). From the
  eye: 0.44 m ahead, 0.28 m down, 0.13 m apart. On the Humvee's M2 the same reading of the mesh gives what was measured in the game to 1 to 2 cm.
- The files' pitch constraint is about the axis to the left, so its minus is up: -25 to 20 there is -20 to 25 here. The Humvee's files said 20 each way and the gun went to 30.8 and
  -28.6, so these may be further too. The steering keeps a degree inside the row's numbers.
- The game's own palms will be measured by the seat itself (its log line "the game's own palms on the gun"); expected about (+-0.091 0.108 -0.521).

## Why the Humvee's way wasn't enough

The Humvee's seat was measured on a parked truck: its ring's axis is a point in the world taken from the camera, its gun steered in the world. Here the tank drives at 11 m/s, turns
at 38 degrees a second and tips; the ring sits 0.9 m off the main turret's axis, so it moves when that turret turns; the camera leans up to 11 cm to the side with the gun's own
turning (the Humvee's camera config is the same one), which taken for the ring's move would swing the picture.

1. **The ring from the tank.** Each view build reads the tank's transform ([vehicle + 0x1C], [game]) and puts the ring where the files have it. The one unknown, how far the main turret
   is turned, is fitted from the game's camera (`FitAxis`): the camera's place gives two numbers, the turret's turn and the lean are two unknowns; where the camera's right lies along
   the ring's circle the two can't be told apart, and the turret stays as last known. The turret elsewhere from one build to the next is a scene's camera, not a turret.
2. **The picture.** The eye is the gunner's place on the ring, up the tank's own up (his feet are on it), its heading the body's: it turns with the right stick alone, never with the
   tank or the gun. The horizon stays level.
3. **The gun.** The target is where the two held grips (or one) point it, in the ring's own level frame. What the hull's turning does to the gun is learned as a share (1: the ring rides the hull;
   0: the game keeps its heading) and taken off both the gun's angle and its target before the steering's law, so a turning tank is neither an answer to the mouse nor a fault. The
   files say the gun keeps its heading (WorldSpaceLockEfficiency 1.0); the main turret has the same number and rides the hull at 36.8 of 37 degrees a second [game], so the share
   starts at 1.
4. **A gun nobody holds** stays where he left it: only what the tank's own turn explains is made good. Anything of the game's that moves it is left alone.
5. **What the mouse does** (degrees a count, its way) is learned from the first push, two degrees of it, as on the Humvee, and kept for the next seat. While the tank turns, the
   mouse's answer and the share can't be told apart by one push: each is learned only where the other is known, or both together where his hand and the tank moved differently; till then
   the Humvee's numbers are taken and whatever they miss is made good from what the gun shows, within 0.2 s.

On the made-up tank (45 ms from count to turn, 85% within 50 ms more, as measured on the Humvee): the gun runs 5 degrees (88 ms) behind hands sweeping at 60 degrees a second, the very first
push of all 16; there within 0.1 degree when they stop. Left alone or held still on a tank turning at 38 degrees a second it strays 2.7 degrees at each change of the turning and comes back;
the tank's very first turn, before the share is known, 9.

## The hands

A hand squeezed within 12 cm of a grip takes it; the gun doesn't stir as it does. A hand 25 cm away from where it had it lets go. While it holds, the game's own hand on the grip is
drawn (the game's arms, given to both eyes by seatbody.h's work), if the game's palm is within 20 cm of that grip; else his own glove at the controller. A free hand is his own glove and arm at his
controller (seathands.h). The body and an unseen hand are folded onto the drawn view's own eye.

The fire is the trigger of a holding hand, pulled since it took the gun. Nothing else fires or moves it.

## Scenes and seat changes

A scripted camera, or a camera more than 25 cm from the gunner's place, is a scene: the game's camera, arms and gun, the hands off, the stick and triggers waiting to be let go. The first
picture after it is his again, and a hand still squeezed at a grip has the gun in that same frame; its trigger must be let go first. A scene that turned the gun more than 30 degrees: he faces it.
A new seat, tank or life begins everything afresh, with whatever is held then counting for nothing till it is let go. In both seats everything the mod sends but the fire, the use button and the
recenter is quiet (the level leaves jump, stance, knife and reload allowed on the ride in and in seat 2).

## weapon.txt

- `roofgun 0`: the seat as the game has it (on without the line)
- `rooflog 1`: two lines a second in the seat
- `roofplace a b c [d e f]`: the grips moved, metres: outward, up, ahead; the eye: left, up, ahead

## A player's own settings in the seats (`seatuse`, `seatmouse`)

The use button in a vehicle's seat or at the gunship's camera: E goes down and up with the player's own key (`src/seatuse.h`). The game has a key map of its own for
each kind of vehicle, whose use is E, and with use on foot moved the jet's canopy, helmet display and takeoff and the gunship's strike never had their E. Line: "Input: in
this seat the vehicles' own E goes down and up with your use key".

A very low `GstInput.MouseSensitivityVehicle` (`src/seatmouse.h`; the degrees a count were measured at 1.4826): the steering learns a player's own from there, but only
down to a fifth, and takes under a tenth for a game with no mouse, so with a tenth of that setting the gun and the jet's camera stood nearly still. Under a quarter of it
they begin with less of a count now, never further than five times from the setting's own share nor from a count that turns as ever: how the game scales a count that far
down isn't measured. Line: "Vehicles: the game's mouse sensitivity for vehicles is ...", as the settings file is read. `tools/seatinputstest.cpp` steers both by it.

## Not known until it is played

Whether the ring rides the hull (the share), the pitch's real stops, the degrees a count on this seat, the palms' places, whether the numbers of the ring hold to the centimetre, how each
scene's camera shows, and whether every arm draw there is one of the six known keys (the crew's arms here are the Marines' mesh with another texture). The list with how to read each:
the project's `build/handover/army_1221/questions_roofgun.md`.
