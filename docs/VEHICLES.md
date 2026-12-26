# Vehicles as native VR

The plan for driving, flying and gunning in VR, what is built, and what has to be measured before the rest. The rules are in
`src/cockpit.h` (no engine in it), their test is `tools/cockpittest.cpp`.

> [!IMPORTANT]
> **Off by default and never run in the game yet** (2026-12-26). `bf3vr.ini` `[vehicles] cockpit=1` turns it on, or
> `cockpit 1` on a line of `build\weapon.txt` while the game runs. The pad's axes below are expected, not measured.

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
| Tank, IFV, AA driver | Not a cockpit view: the driver's camera is the turret's. The thumb drives, the gun is aimed and fired as before |
| Every other seat | As before |

What the controls give goes to the game as its own controller's two sticks (`pad::Set`, `pad::SetLook`). On a server this is
an ordinary controller's input: the mod writes nothing into the vehicle.

`[vehicles] invert_pitch=1` turns the flight stick's fore and aft round.

## Measure first: the first run in the game

On our own server only, Caspian Border (`MP_007`, Conquest Large has a jeep, a buggy, helicopters, jets and tanks). The
scenario is `tools/scenarios/jeepdrive.txt`; the log lines begin with `Cockpit:`. Each of these can prove a choice above wrong:

1. Which way each pad axis works in a car, a helicopter and a jet, and pitch's sign.
2. The game's dead zone on each stick and its shape (round, or each axis alone). A small turn of the wheel must do something.
3. The jeep's own wheel: where it is from the eye. `WheelConfig::centre` is a guess. Taken with both hands the middle comes
   from the hands, so only the first one-handed grab depends on it.
4. What the driver's first-person arms look like with the head turned and leaned.
5. Whether the builds that arrive with the mod's own rows (`rowsStale`) stay still in a fast vehicle: a head put on twice would
   show as a shake.
6. Getting out: the view, the aim and the walk are back as they were.
7. Whether other players see the seated head as before (#24).

## Later, in this order

1. **Gunners and tanks.** The hand aims the turret and the picture is fixed to the hull, so turning the turret does not turn
   the world. This needs the vehicle's own transform on the client. Idea to try: the client Lua's `SpatialEntity.transform`
   gives the true one to search for in the vehicle's object. The laws for the campaign's .50s (`mountgun.h`) turn the hand's
   aim into the game's.
2. **The hands on the drawn controls.** The gloves close on the vehicle's real wheel and stick, once their places are measured.
3. **Dials and sights:** the vehicle's HUD at a readable distance in the cabin, not on the face.
4. **Getting in and out by hand:** the door or the grab handle instead of a held key.
5. **Comfort choices:** a level horizon and a darkened edge, both off unless chosen.
6. **The rest:** the helicopter's gunner, the TOW and Kornet, the anti-air guns, the boats.
