# The game's controller on a VU server: made late, its dead zone, each vehicle's layout

Written 2026-12-26. Measured on our own server (Caspian Border) with the simulated headset. Tags: [code] read in VU's client (the
original BF3 build, image base 0x400000), [data] the game's public input maps (Venice-EBX, read only), [game] measured in the running game.

## What was wrong

The game looks for controllers once, as it starts. In the campaign the mod is there by then. On a server it is injected afterwards, so
the game found no controller and never asked XInput for one (0 calls, [game]). Walking fell back on W/A/S/D: nothing under half of the stick, full speed over it.
A vehicle's throttle was all or nothing, and nothing the mod put on the right stick (flight) arrived.

## The controller made late (`src/latepad.h`, `src/pad.cpp`)

| What | Where [code] |
| --- | --- |
| Input device manager (static) | 0x02385AD4; +0x04/+0x08/+0x0C its devices, +0x24 the number of controllers |
| "Look for controllers" byte | 0x022C2E40 |
| The game's pad object | 0x022C2CE8 (+0x120 its device); picks its device at 0x00FDB620, by way of 0x00FDAD80 |
| The pad's update, each frame on the input thread | 0x00FCE490 |

When the mod's stick has been wanted for 0.7 s and never read, the manager is looked at. Only if its code and state are as read here, and it has no
controller, one is added on the input thread before the pad's next update, and the pad picks it. The BF3 1210 update has no addresses here, so there
nothing is touched. A campaign that found its controller as it started is left as it was.

## The dead zone

0x00FCB7C0 [code], each stick alone: with r the stick's length and d the player's `GstInput.Deadzone`, `(r - d) / (1 - d)` along the same way, each
axis cut off at whole. `padmath::Stick` gives the stick that comes out as meant (`globalpadtest` 6a puts 8405 sticks through the game's formula).
d is read from the profile once a run.

## A vehicle's layout on a controller

`VeniceTankInputConcepts` (land), `VeniceHeliInputConcepts`, `VeniceJetInputConcepts` [data], the PC maps, all three alike:

| Input | Does |
| --- | --- |
| Right trigger | throttle; a helicopter's up |
| Left trigger | brake and reverse; a helicopter's down |
| Left stick sideways | wheel, pedals, rudder |
| Left stick up and down | **nothing** |
| Right stick | roll and pitch; the camera or the turret |
| LB, RB | fire, countermeasure |

So on a server the driver's seat sends forward and back as the two triggers (`padmath::Drive`, `mountseat::Drives`).

## Measured after the fix [game]

- Walking: stick 0.15 nothing, 0.3 0.35 m/s, 0.6 1.9 m/s, 1.0 (backwards) 3.0 m/s; 0.5 sideways 1.0 m/s.
- The game's rumble calls arrive too, about 100 a second; none had a motor turning in these runs.

## A dead end

The client's Lua can't drive a vehicle: `player.input:SetLevel` at Client:UpdateInput, Engine:Update, Client:PreFrameUpdate, every UpdateManager pass,
inside the Input:PreUpdate hook, and the concept cache's `SetLevel`. The levels read back as set and the vehicle stays where it is.

## Not checked

- What the game does differently with a controller present: its prompts may show controller buttons, and its aim help may work.
- The campaign was not run with this build.
