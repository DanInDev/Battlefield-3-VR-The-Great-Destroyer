# Thunder Run's tank

The M1A2 the player drives in Thunder Run (and in Fear No Evil, whose tank is the same mesh). Code: `src/tankseat.h` (the rules, no game calls),
`src/tankrun.cpp` (running them), hooks in `mountseat.cpp`, `input.cpp`, `pad.cpp`, `camera.cpp`, `effects.cpp`, `xr_runtime.cpp`, `skin.cpp`. Offline:
`tankseattest`. On by default in its own seat; `tankseat 0` in weapon.txt gives the tank as it was.

## The seat

- Mesh `vehicles/m1a2/m1abrams_sp007_Mesh`, entry 0, the player's +0x3D8 the vehicle (the run of 2026-12-18). SP_Tank's and SP_Tank_b's
  MeshVariationDb both list this mesh, the others' `m1abrams_ai_sp007_Mesh` and the sight's `m1a2_screen_sp_tank_Mesh`, so Fear No Evil's is told too (not run).
- Its other entries: 1 the roof's .50 (docs of its own), 2 inside the turret, both the player's in Fear No Evil; 3 nobody's. Below, "The other seats".

## The controls (the owner's layout of 2026-12-18)

| Controller | Does | Into the game |
|---|---|---|
| Left stick forward, back | gas; brake or reverse | the pad's right, left trigger (ConceptMoveFB IDB_Rtrigger, ConceptBrake IDB_Ltrigger; W, S when the pad isn't read) |
| Left stick sideways | steer | the pad's left stick X (ConceptYaw IDA_Axis0X; A, D) |
| Left stick clicked | boost on, till the stick is let go or clicked again (`src/tankboost.h`), where the level allows it (below, "The boost") | Left Shift (ConceptSprint) |
| Right stick | turret, gun | the pad's right stick (ConceptRoll, ConceptPitch: IDA_Axis1X, 1Y) |
| Right stick quick click | thermal camera | C (ConceptToggleCamera) as it's let go; held 1 s it recenters |
| Right trigger | fire | left mouse button (ConceptFire, ConceptInteract) |
| Left trigger held | the tank's own zoom | the right mouse button (ConceptZoom, EIAZoom), a press in and a press out (`src/tankzoom.h`; below, "The zoom") |
| A | cannon or machine gun | the pad's Y for 0.3 s (ConceptSwitchInventoryItem; worked 2026-12-18), F when the pad isn't read |
| X held 0.6 s | reload | R (ConceptReload) |
| Y | use, leave | E |
| B held | the pause menu | Escape |

Out of the sight into the tank's own inside, both grips; there, with TANK CONTROLS on MOTION, its two sticks by the hands too: `docs/research/tank-cabin.md`.

The game's map says IDB_Rtrigger for the soldier's fire, so it is the right trigger. Thunder Run's laser prompt is not one for the driving: it comes in the
drone's seat, and wants E there (below).

X's reload has a rule of its own here: on foot X held presses R only with a gun in the hands.

## The other seats (`src/crewseats.h`, `src/crewrun.cpp`, `crewseatstest`; from the game's files of 2026-12-21, not run in the game yet)

| Seat | Told by | What the player gets | Word |
|---|---|---|---|
| Thunder Run's drone | `levels/sp_tank/prefabs/dummy_uav_Mesh`, entry 1; any mesh with "uav" in its name, any entry | the pod's flat screen (`podrun.cpp`); the right stick turns the camera; the right trigger or either grip presses the use key; nothing else | `droneseat 0` |
| Fear No Evil's, inside the turret | `m1abrams_sp007`, entry 2 | nothing of the hands, the holsters or the weapons' keys; the level picture turned by the head, the screen's frame and lamps hidden | `quietseat 0` |

- **The drone's camera** is 35 degrees, 15 zoomed; the level zooms it at 0.1 s and 3 s. It turns 55 degrees each way.
- **Its prompt** (LASER DESIGNATE THE TARGET) takes any Interact press within 300 m, waits for ever, and the level has Fire off. A press of the trigger or a
  grip holds E for 0.2 s; held, again every 0.35 s, ten times more at most, so that a grip held out of habit doesn't press for ever.
- **Its stick.** The game takes its own dead zone off the pad's stick first: round, 0.30. That alone explains both measured seats: the pod begins to turn at
  0.41, the turret at 0.40, and (0.41 - 0.30) / 0.70 = 0.16 is the 0.15 at which their curves (the pod's own, `PadInputCurve_Tank_Roll`) leave zero. The
  drone's curves are `Vehicles/common/PadInputCurve_RemoteGunner_Roll` and `_Pitch`: 0.2 gives 0.006, 0.5 0.018, 0.85 0.045, 1 0.085, no dead part of their
  own. So it doesn't get the pod's map (which steps over a dead part that isn't there): the pad's value goes from 0.30 to 1 as the stick goes from its rest to
  its edge.
- **A change of seat.** The levels move the player: Thunder Run 0 to the drone to 0, then out through the hatch and onto the second tank's roof
  (`m1abrams_sp_rail_Mesh`, entry 2); Fear No Evil 1 to 0 to 2 to 1. What is held through a change (triggers, grips, sticks) does nothing till it is let go;
  the seat's controls wait 0.2 s, while the drone's screen is still up, and in the tank as long as a scripted scene plays. Out of the tank, what was held rests
  on foot till it is let go too, and the hands and holsters rest till the scene that carries him out has begun (0.3 s at most).
- **Any other seat** he controls plays as the game has it and is said once: `Seats: a seat the mod has no rules for: entry N of "mesh" ...`.
- `tanklog 1`: a line a second in these seats too.

## The picture

A level frame facing where the sight does, the head turned in it, the eye at the game camera's place with the head's own move squeezed to 0.30 m
(`jetseat::HeadOffset`). The gun's rise and the hull's tilt never
tilt it. The hull's turning turns it: the game's turret goes round with its hull (below), and the picture stays with the gun. It goes through the jet's
own path (`camera::SetFrameJet`), because the picture camera's rows are the mod's own at many builds (72 of 72 in one second of the study's log), so
"follow the game's camera" has nothing sure to follow. The sight's way is read from the weapon camera, which the game writes at every build and which
followed the turret in the study; it is no longer turned by the mod there.

Measured 2026-12-21 (the build before this one, keys): steering from rest the hull turns 7 degrees a second in the first half second, then 31, 37, 38, and the
game's camera with it, never half a degree apart in 8 s; let go 26, then 1. So the 12-18 reading of the blueprint (the turret's heading held in the
world) is wrong, and steering turns the player's view at up to 38 degrees a second, as a car's does. Forward from rest 1.0, 3.2, 4.7, 6.2, 7.7, 9.2, 10.8,
11.2 m/s at each half second; let go at 11 it stops within 2 s; S from rest reverses, to 10.9 m/s in 4.5 s.

The turret's most (`tankturn`) is of the turret in its hull; the two add up.

## The zoom

The driver's camera (b140d889 of `Vehicles/M1A2/M1Abrams_SP007`) has an alternate view: 20 degrees for the sight's 50, no transition but a blink of black (0.03 s in,
0.03 black, 0.1 out), changed once a press (ToggleViewChange), the stick's yaw and pitch left at 0.33, the sight's glass 0.5612 m further off for 0.212 (so its signs keep
their size). Both missions have the hint (ID_H_MES_SP_TANK_TOGGLE_ZOOM, EIAZoom). `tankzoom 1` (the default): the left trigger held is the zoom; the mod presses
the key whenever the game's view (its camera's angle as built) isn't what the trigger says, so letting go, a wait of the seat's controls or a scene
ends it; let go in a menu, it ends as the menu closes (no press reaches the game there). Behind another window no key does either: the picture is the plain one till the game's
window is in front again.

The eyes' picture is magnified by tan(25) / tan(10) = 2.645: each eye drawn that much narrower (105.9 degrees: 53) and the headset told the same angle as ever. The
magnifying is about the gun: the head's turn away from the gun's line is drawn 1 / 2.645 as large, along the shortest way, so what's under the cross stays where it is,
the world grows round it, and the head looks about in a picture that stands still. The eyes' distance and the head's move are divided by it too: near
things keep their depth. The world's markers follow (`BuiltCameras::zoom`, hudplacerun.cpp), the sky's rays go by the angle drawn (`views::DrawnFov`), everything laid
over the picture by the angle shown (`views::RenderedFov`, as before). `tankzoom 0`: as before 2026-12-23, the left trigger the smoke's key and
so named by the prompts; written while he's zoomed, the mod brings the view out first. In Thunder Run on 2026-12-23 (the mouse button pressed by hand): both eyes alike,
2.64 times, the crosshair and the signs in their places, the picture still in the room with the head turned 20 degrees. Measured without it on Fear No Evil's
last pad that day: the right mouse button toggles, the camera's source goes from 50 to 20 and back, the display's own lines come out 2.68 times smaller in both eyes while the
world stays as it is, so magnified 2.645 times they're their old size again; 69 to 72 pictures a second zoomed, 71 not.

The turret's rate zoomed is the game's, a third as the blueprint says (Thunder Run, 2026-12-23, by the stick at 0.5, 0.7, 0.9 and 1: 4.6, 8.3, 13.1, 16.0 degrees a second; not zoomed
13.1, 26.2, 39.7, 48.2); were it to leave more than the picture's share, up to all of it, the governor takes the
rest within a second of the first push of half and more, says so in the log, and keeps it for the seat; smaller pushes before that one are too fast, and `tankfine 0.05 to 2` asks for less (or more) of it on every push.

## The cannon's round

`Vehicles/M1A2/M1A2_Cannon_Firing_SP007` (file 3a4619b7, "SP007 Abrams Cannon" of the blueprint), read on 2026-12-23: it starts at the game's camera (ForceSpawnToCamera, no offset) straight along
the gun, no spread and no recoil, 250 m/s, and falls at only 0.25 m/s a second for its 4 s of life (1000 m). So it lands where the cross is, zoomed or not: 0.3 m under it
at 380 m (0.04 degrees, 1.5 s on its way), 0.7 m at 600 m (0.07 degrees, 2.4 s). No holding over; what moves needs a lead (10 m/s at 600 m: 24 m), and any rise of the ground between
stops it. Its damage is 1001 to 2000 m. (The multiplayer tanks' round falls at 9.81.) The flight isn't measured in the game.

## The smoke: none for the player

Read in the game's files on 2026-12-23. The tank has three weapons: the cannon, the coax and the roof's .50; no smoke weapon. Its smoke is an effect (component 58) that only the blueprint's event PopSmoke starts (id -642633515, an input of
its interface), and none of the 867 files of the two levels has a connection to that event: nobody ever fires it, neither the player nor the script. No tip and no
prompt of either mission asks EIAFireCountermeasure. The display's SMOKE READY is a fixed text of its picture. So the smoke has no button.

## The boost

The engine (CombustionEngineConfigData of the blueprint) has one: ForwardStrength and ReverseStrength 1.12, AccelerationScale 1.5, DissipationTime 9999 (it never runs
out), on EIASprint. Measured on Fear No Evil's plaza on 2026-12-23, 8 s each on the straight: without it 9.9 m/s at the top, 90 % of it after 6.3 s; the key held 13.2 m/s after
5.0 s; the stick clicked once a second 10.6 m/s. So a third faster, and only while the key is down: a player who taps it feels nothing.

`tankboost 1` (the default): one click keeps the key down till the stick is let go for a quarter of a second or clicked again. In both hands a kick as it goes on, a light
tap as it's clicked off, and the engine's pull while the tank gains speed (its speed over 0.8 s past the highest since the click: a steady drive is quiet; it can't tell the
boost's gain from the plain one where a level bars it) (`tankboost 1 0.5`: half as strong; 1 0: none); never over a shot. The sound is the game's own:
the player's tank's sound graph (SP_Tank_SFX_Player_M1A2) starts M1A2_SuperTurbine_Wave as its parameter Boost turns 1 and fades it in over 0.3 s, so the turbine
whistles exactly while the engine really boosts, and not where the level bars it; the mod adds none. `tankboost 0`: only while held, nothing in the hands. But the levels' input restrictions leave Sprint out for whole stretches:

| Mission | Restrictions without the boost | With it |
|---|---|---|
| Thunder Run | DesertIntro 13a25ce2, c54c26e3; HighwayOfDeath cce5c032, 0354bb44; DesertFort 7c0ef002, 7f9712c1, d02c6daa (set at its checkpoint); MICLIC 7179858f (at its checkpoint) | DesertIntro 1c290668; HighwayOfDeath fcac7400 (at its checkpoint); DesertFort de7515a4, 7edc5ef4, 527414a3; the others of MICLIC, HighwayOfDeath2 and HighwayToTeheran. The tip BOOST SPEED comes in HighwayOfDeath and DesertFort |
| Fear No Evil | DriveToBankPlaza_01 d6dccc97, 9bd795f9, 60fb9ef1; DriveToBankPlaza_03 3dc46cdc: the whole drive | BankPlaza_01 36111ae6, 02fcf305, 958f1a5c: the plaza |

The zoom is in every restriction that lets him drive. Fear No Evil's leave the reload out too (X held does nothing there), and the plaza's
02fcf305 the thermal camera.

## The sight's box

Mesh `vehicles/m1a2/m1a2_screen_sp_tank_Mesh`, hung on the game's camera: a frame (the dark box), the glass (crosshair, shells, range), the lamps. The
draws of the first and the last are left out in the tank, told by their index count, first index and vertex size (`tankseat.h`, kSections).

| Section | Indices | From | Vertex | Size |
|---|---|---|---|---|
| the frame | 1170 | 0 | 32 bytes | 1.9 x 1.2 m, a hole in its middle |
| the glass | 42 | 1170 | 32 | 0.35 x 0.20 m, flat |
| the lamps | 1080 | 1212 | 32 | |
| the frame and the lamps for the depth | 2250 | 2292 | 16 | left in, it would cut the box's shape out of the world |

From the game's files (`gamesounds --mesh`, 2026-12-21); `m1a2_screen_Mesh` has the same four.

The glass hangs about 0.23 m ahead of the game's camera, so drawn from the two eyes its crosshair stood some 15 degrees apart (seen in the game 2026-12-21).
`tankhud 1` (the default) draws it from the game camera's own place for each eye, with `effects::DrawMovedBy` as the jet's helmet display is: the same direction
in both eyes, on what the gun aims at. A draw's build is told by its eye's place among the last eight. It is drawn `tankbright` times over itself (2) for the
bright sand.

## The sight's screen effect

The black bars at the top and the bottom and the scan lines are the tone map's own: `FX/VisualEnviroments/Fullscreen/VE_TankScreen` (from
`Vehicles/common/LogicalPrefabs/Tank1pFX`) sets a vignette by the height alone (vignetteParams 0.1 3.9 2.8, vignetteColor 0.267 and 0.031: under zero 5
percent from each edge) and a film grain stretched flat across (its texture scale 0.0005 0.4688). `postpin.cpp` already draws the tone map with a copy of its
constants; in the tank that copy has the vignette's amount and the grain's colour at 0 (`tankbars 1`: as the game draws them), only when they have that shape.
The soft spots of dirt near the sun are the sun's own lens flare, kept on purpose since 2026-10-31.

## Measured in the game (2026-12-21, 21:26 to 21:31, this seat's first build)

- Gas, m/s after 3 s from a stop: byte 16 0.74, 32 1.1, 64 2.0, 128 3.0, 255 8.4. The left trigger brakes, then reverses.
- Steering, the hull's degrees a second in the third second: 0.30 nothing, 0.35 7.5, 0.40 15, 0.45 24, 0.6 34, 0.8 43, 1.0 42. + is right.
- Turret, the sight's degrees a second once steady: 0.35 nothing, 0.40 0.1, 0.45 4.8, 0.5 7.8, 0.6 10.0, 0.7 11.9, 0.75 12.8, 0.8 13.9, 0.85 19.3, 0.9 29.1,
  0.95 43.5, 1.0 48.3; about half a second to speed up; + is right and up. Its dead zone is round (0.3 with 0.3 moves, 0.3 alone doesn't). Up stops at +23.6
  degrees, down at -2 to -10 by the hull's lean.
- So the right stick asks for a rate, 48 times the push to the power of 1.5, and the table turned round gives the pad's stick for it (`tankseat::PadFor`).
- The weapon camera's yaw and the picture camera's: 0.00 degrees apart.

| Number | Now | Word |
|---|---|---|
| Smallest trigger byte | 10 | `tankgas` |
| Steering's dead zone | 0.32, then the push to the power of 1.5 | `tanksteer` |
| Turret's most | 48 degrees a second | `tankturn` |
| Of it asked for while zoomed | 1 | `tankfine` |
| Turret's rate at the pad's full stick | 48.3; another player's faster turret (up to twice) found as it turns, never under a half asked, given back at once (`src/tankgovern.h`; `tankgovern 0` the old way, which could leave the turret dead) | `tankfull` |
| Which way is up | forward | `tankinvert` |
| Whose yaw the picture takes | the weapon camera's, not evened | `tankview`, `tanksmooth` |

`tanklog 1`: a line a second with what went into the pad, the speed, the hull's and the sight's turning, the largest step between two builds, how far apart
the two cameras are. `tanktest RT LT steer turretX turretY seconds` puts those very numbers into the pad (bytes, then -1 to 1), in the tank alone.

## B while the zoom is held (2026-12-23)

The guard that keeps the pause menu from opening on a passing touch of B took the zoom's held left trigger for a hand at work, so B did nothing while he looked through the sight. In the driver's seat it counts no more
(`input.cpp` PauseGuardStep; `tankzoomtest` s8). Not seen in the game yet.
