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
| The view | The vehicle's own direction as it is drawn, roll included, with the head put on it (#147): the game's camera sways against the vehicle, so only its place is used. In a turret (tank, IFV, anti-air) the game's camera, which turns with the sight box. Straight ahead is where you face as you sit down; a recenter takes it again. A lean goes along the cabin's own axes, 0.5 m at most |
| Car | Wheel by either hand or both, hand over hand; 135 degrees to the lock; it straightens when let go. Right trigger throttle, left trigger brake and reverse |
| Bike | Bars with both hands, 35 degrees to the stop. The same triggers |
| Helicopter | Right hand the stick (pitch and roll), left hand the collective, which stays where it is left. The left thumb sideways is the pedals. Right trigger fires |
| Jet | Right hand the stick, left hand the throttle, which stays where it is left. The left thumb sideways is the rudder. Right trigger fires |
| Tank, IFV, AA driver | You sit in the turret with the game's sight box standing still before you. The right hand closes on a gunner's grip: tipped to a side it turns the turret, tipped back it lifts the gun, the further the faster. The left thumb drives, the right trigger fires (#142) |
| The roof gun worked from a screen inside: the second seat of a tank, an IFV, the armoured Humvee, the Vodnik | The screen stands still before you and shows what the gun sees. The right hand's grip turns and lifts it as a turret's, the right trigger fires (#159) |
| A passenger with his own gun (jeep, Humvee, Vodnik, boat, a transport helicopter's back seats) | The vehicle stands solid around you, in a Venom facing out of the door. Your hands, gun and pockets are as on foot, and the rounds go where the gun points (#160). Not an IFV's passengers: they have the vehicle's firing ports |
| A jeep's roof gun (Growler, VDV Buggy) | The jeep stands solid around you and turns with the road; swinging the gun turns only the gun. Close the right hand and point: the gun swings to where the hand points, 73 degrees a second at the most, and stays there with the jeep as it turns. Let go, it keeps its direction in the world, as the game has it. Right trigger fires (#145) |
| Boat (RHIB) | Driven like a jeep: the wheel, right trigger throttle, left trigger back. Its bow gun is the jeep's roof gun. (#157) |
| AAV | The driver sits at his periscope and drives it like a jeep; the second seat has the turret, turned and lifted by the right hand's grip as the TOW (#157) |
| A transport helicopter's door guns (Venom, Ka-60) | You face out of your door, the helicopter solid around you. Close the right hand and point: the gun swings there and stays there with the helicopter as it turns, up to about 70 degrees a second. Let go, it keeps its direction in the world, as the game has it (#158) |
| An attack helicopter's gunner (AH-1Z, Mi-28) | The gun under the nose goes where you look, like a real helmet sight: 88 degrees a second at the most, also while the helicopter turns. Close the right hand and it goes where that hand points instead, your eyes free. The picture stays with the helicopter; the sight stands where the gun points. Right trigger fires (#155) |
| TOW, Kornet | The launcher's sight tube stands still before your eye and turns with it, as the tank's sight box. The right hand's grip, tipped to a side, turns it, tipped back lifts it, the further the faster. Right trigger fires; the game guides the missile to where the sight points, so the grip should steer it (not tried) (#148) |
| Level horizon, off by default | `[vehicles] level_horizon=N` percent (`horizon N` in `weapon.txt`): 100 keeps the horizon level and the cabin tips round you, 50 half of it. It fades out near a loop's top or a roll's side. Not in a turret or at a launcher. The game's own bank and pitch lines on the HUD don't follow it, so they stand askew of the horizon (#149) |
| A dark edge while turning, off by default | `[vehicles] dark_edge=N` percent (`darkedge N` in `weapon.txt`): while the vehicle, or the turret you sit in, turns, the view darkens from 25 degrees off straight ahead of the headset to its darkest at 45, and clears within a second or two of stopping. Nothing below 8 degrees a second, all of it from 40. The monitor's picture stays as it is (#150) |
| The vehicle's HUD | Stands where the vehicle points, not on the face: the sight, the pitch lines and an anti-air gun's black screen keep to the seat when the head turns or tips, the minimap, the squad's marks and the scoreboard as well (upright to the face, and gone past 60 degrees aside: look ahead to read the scores). The compass's number still follows the head. `hudseat 0` in `weapon.txt`: as before (#152) |
| C-RAM, Pantsir | The gun's screen stands before you like a real one, with the gun and the world past its edges. The right hand's grip turns and lifts it, right trigger fires (#151) |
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
| Helicopter's picture in the air (AH-1Z) | the cabin at the same place level, in a 45 and a 90 degree bank; the world tips |
| The picture against the vehicle, before #147 | the driver's camera swayed up to 6.6 degrees in the jeep, the pilot's took out an eighth of the pitch and bank (8 degrees in a steep bank) |
| ... and since | the same drive with each view, ten pictures: the jeep's windscreen moved 33 by 44 of 1450 pixels with the game's camera (`cockpit 2`), 11 by 10 with the vehicle's own direction (`cockpit 1`). The helicopter's cabin at one place up to a 90 degree bank; a jet's still while it rolls on the ground |
| Tank (M1 Abrams, `tools/scenarios/tankgrip.txt`) | 12 of 12: the grip turns the turret and lifts and lowers the gun, the thumb drives, the trigger fires with the grip held, the left menu button is the scoreboard. The sight box stands at the same place with the gun up and down |
| Anti-air (LAV-AD) | the grip turns the turret and lifts the gun, the sight box stands still |
| Roof gun (`tools/scenarios/roofgun.txt`) | 8 of 8: the hand turned 30 degrees and lifted 10, the gun came to rest within a degree of both; the picture stood still meanwhile |
| Roof gun, the jeep driven round a curve by VR_Stand | the picture turned with the jeep, about 90 degrees over 18 m; with the cockpit off it keeps its direction in the world and the jeep turns under you |
| Helicopter's gunner, a Mi-28 (`tools/scenarios/heligun.txt`) and an AH-1Z | 9 of 9. The gun within a degree of the look at 30, 60 and 90 degrees aside, 35 down and 15 up, a second or two after the head's swing; the rounds burst on the crosshair looking 35 degrees down (25 degrees beside it before). The hand turned 25 degrees: the gun too, the picture still. With the helicopter turning at 48 to 66 degrees a second, 1 to 2 degrees off, once 5; at 85, 5 (9 to 12 behind before) |
| Boat (`tools/scenarios/boat.txt`, Noshahr Canals) | both hands take the wheel, throttle and back and a third of the lock reach the game; the boat ran and turned. Its bow gun rested within a degree of the hand 30 right and 10 up, and 60 left, the boat still in the picture. Before, the mod took the boat's camera for a cutscene's and the hands took nothing |
| AAV, both seats | driven by the wheel; the grip turns the turret, lifts the gun, the trigger fires |
| A Growler's roof gun held 20 aside, VR_Stand driving in circles, up to 64 degrees a second | 17 to 21 degrees aside all the way, up to 5 off in height; before 2026-12-26's fix it fell 12 behind |
| Door guns, a Venom (`tools/scenarios/doorgun.txt`) | both doors: the gun within a degree or two of the hand at 20 and 30 aside and 10 down; with VR_Stand flying and turning at 50 degrees a second a held gun stayed within 2 degrees of where it was. At 80 a second, faster than it can turn, it swings to its stop. The Ka-60's two (Operation Firestorm): the same sides, the same on the ground |
| Roof guns from a screen (`tools/scenarios/roofscreen.txt`, Tehran Highway) | M1 Abrams, T-90, LAV-25, Humvee, Vodnik: the grip turned each both ways, lifted and lowered it, 100 degrees in a second, and the rounds landed where it had been turned to, by the server's word (`bfvr.sync shots`; lifted, the LAV-25's, the Humvee's, the M1's and the T-90's went into the sky and left nothing to read). Not tried: the BMP-2's (its own base's bots blow up an enemy who sits in it) and the BTR-90's. The LAV-AD's and the Humvee ASRAAD's second seats are left as the game has them. An LAV-25's driver has the tank's grip |
| Passengers (`tools/scenarios/passenger.txt`): a Growler's and a RHIB's third seat, a Venom's and a Ka-60's fourth and fifth | By the server's word on each round (`bfvr.sync shots on`, then `shots`) a burst's first round lands within about 2 degrees of where the hand points: dead ahead, 20 right and 10 down, 20 left (the Venom's fourth seat: only 20 right and dead ahead, the others went into the sky). The rounds after it climb 5 to 10 with the kick. The Growler driven round by VR_Stand: the seat's camera within 2 degrees of the hand. With the look known on foot hidden from it (throwaway builds): found, proved and written 1.3 s after sitting down, about 4 s where only copies of it were let be found first. The Humvee's and the Vodnik's passengers were not tried |
| The driver's own body (#161) | Before: hands, sleeves and belt at the same pixels in both eyes, the wheel's hub about 33 of 900 apart. Now the hands are 36 to 42 apart, driving as well. Pictures at speed: a Growler 16, an AH-1Z 8, an F-16 8, the hands and legs in their places in all of them. (The log's 32.0 mm moves only say that the frame's camera was used; the pictures say it sits right.) Standing still, the head 85 degrees aside or 25 cm out: no stretched sleeve. A Venom's pilot in flight, 8 pictures, the same; a RHIB's standing only. Four views of the body a frame are moved in every seat that shows one (jeep, boat, helicopters, jet, roof and bow guns), none in the closed sights (M1, T-90, LAV-AD, AAV, TOW, Mi-28's gunner) |
| The wheel where it's drawn (#162) | Measured from both eyes' pictures, a ring fitted to the rim. The hub from the driver's eye, right, below and ahead in cm: Growler 8, 47, 29; VDV buggy 1, 32, 28; RHIB 0, 60, 20; Humvee 0, 41, 19; Vodnik 1, 53, 37 (the one guess before: 0, 35, 42). The simulated right hand alone on the drawn rim's lower right, moved a quarter turn along it: taken in all five; four steered 0.66 to 0.67, where 0.67 is right, the Vodnik's log was read only to 0.54, still turning. (The hand's path came from the same table: the pictures are what shows the table right.) An AAV's, the DPV's and the loaders' keep the guess |
| Your own arms (#163) | Both arms at the simulated hands in four poses, whole to the shoulders, the lap and legs the game's own: a Growler, an AH-1Z's and an F-16's pilot, both eyes, the same number of draws for each. The pilots of every helicopter and jet share one other body (a flight suit), drawn the same way. In motion: a Growler at speed and an AH-1Z in the air, 8 pictures each, in place in all. A hand that holds a wheel is drawn on its rim, closed. `cockpitarms 0` gives the game's own arms |
| The stick and the lever where they're drawn (#164) | From the pilot's eye, right, below and ahead in cm, by both eyes' pictures. Stick: F-16 0, 53, 8; Mi-28 0, 59, 17; Venom 0, 45, 45; Ka-60 -3, 39, 34; Z-11W 5, 49, 47; AH-6 0, 52, 27. Lever: F-16 -29, 62, -7; Su-35 -45, 41, 10; Mi-28 -25, 58, 8; Ka-60 -31, 78, 23; Z-11W -20, 82, 37 (dark, to some 5); AH-6 -24, 78, 23. The Su-35 has no stick drawn and the Venom's lever is the other seat's. The AH-1Z's have the game's own hands on them. A hand that closes within 35 cm is drawn there till it lets go; farther off it flies all the same, drawn where it is. The drawn stick is up to 0.87 m from the shoulder and an arm is 0.56 m: while the hand holds it the arm lengthens, the shoulder stays. A-10, Su-25 and F-35: not on the maps looked at |
| TOW (`tools/scenarios/towgrip.txt`) | the grip turns it both ways, lifts and lowers it; the tube at one place in every picture; a picture shows the missile's sparks after the trigger. The Kornet was not sat in |
| Getting out of a jeep | the picture faces where the cabin did, the gun is back in the hands within a third of a second, fires, and turning and walking by the sticks work; the aim's own angles are found after 1.6 s |
| Level horizon, a Mi-28 | 0: the cabin 0 degrees off upright in four pictures, banked 6 to 14. 50: tipped 11, 16, 27 and 29 at banks of 26, 39, 60 and 62 (matched by the picture's edges, roughly). 100: the horizon level by eye in four pictures at banks of 24 to 52; in a dive the dashboard sinks to the bottom of the view |
| Level horizon, a jeep on a slope, its wheel and its roof gun | the cabin tips, the hands, the wheel and the gun stay where they belong in it |
| Dark edge | 100: a TOW swung and a Growler turning at 81 degrees a second: black from 45 degrees out while it turns, the middle clear and round, clear again three seconds after stopping. 50, the TOW: a little over half as bright at the edge. A Mi-28 swinging at 63 to 96 degrees a second: beyond 45 degrees a brightness of 0 to 2 of 255, against 37 to 72 in slow flight with it off |
| The HUD in the seat, a Mi-28 | the head 30 degrees left, then 25 right and 15 down: the sight and pitch lines over the same mast and hood each time, hidden behind the window post; `hudseat 0`: over the post, on the face |
| C-RAM (`tools/scenarios/cramgrip.txt`) | the grip turns it both ways, lifts and lowers it, the trigger pulled; its screen stays with the gun as the head turns 30, -25 and 75 degrees (pictures taken by hand, not by the scenario). The Pantsir (`pantsirgrip.txt`) turns both ways and lifts too, read from the view's log lines; the only one on Caspian Border stands outside the fight's bounds, so its trigger and scoreboard are not checked |
| Looking aside in either | the game's sight box has no side walls: past its edge the outside shows |

The wheel's first few degrees do little: that is the game's own steering curve, on top of the exact stick it is given.

Still to measure:

1. An IFV's firing ports, and the bike's bars.
2. Whether other players see the seated head as before (#24).
3. A head that moves in a fast vehicle: with a still head the picture steps evenly each frame; a head put on twice in the builds with the mod's own rows
   (`rowsStale`) would show as a shake.
4. A scene played on a server while he sits (a round's end): by the code it shows as an ordinary view in the seat.
5. In the headset: rows 206 to 224.

## Later, in this order

1. **The hands on the drawn controls.** Done for the wheels (#162, #163) and the sticks (#164). Still to do: the A-10's, Su-25's and F-35's.
2. **Dials and sights:** the HUD stands in the cabin (#152); still to do: its distance (each eye has its own copy, so it looks far away), and the compass's number.
3. **Getting in and out by hand:** the door or the grab handle instead of a held key.
4. **Comfort choices:** a level horizon (#149) and a darkened edge (#150) are built, off unless chosen; what else helps, the headset says.
5. **The rest:** passengers' and commanders' seats, where something is missed.
