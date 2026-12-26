# The targeting pod and the drone all round the player

weapon.txt `podfull` (on without a line; `podfull 0`: the flat screen of `podscreen.h`, as it was). The arithmetic is `src/fullcam.h`, the wiring
`src/fullcamrun.cpp`, the test `fullcamtest`. The back seat's calm circle is `src/jetcalm.h` (`jetcalm`), its test section c of `jetseattest`.

Written 2026-12-23. The drone has been seen in the game that day (07:01): all round at life size in both eyes, the zoom over the view and back, its symbols drawn in
every picture of both eyes, no build refused. (Their size and the rule for the camera's steps are newer than that.) The pod and the back seat's circle not yet. What was read in the game's files and logs is marked "read".

## The two cameras (read)

| | the pod (Going Hunting, entry 2 of `f16_sp_ride`) | the drone (Thunder Run, `dummy_uav_Mesh`) |
|---|---|---|
| angle top to bottom | 24, the other view 5, no time between | 35, the other view 15 (the level's own zoom) |
| its symbols | one quad of 6 indices, 32 bytes a vertex, 10.09 x 5.71 m, hung 8.0 m (24) and 38.92 m (5) before the camera | 3,480 indices, 3.18 x 1.80 m, at 1.58 and 3.80 m |
| the boxes on targets | the HUD's flat layer (orange) | none found |
| thermal | a post effect over the whole picture (`VE_FLIR_WhiteHot_Jet`), so both eyes' whole pictures | `VE_FLIR_WhiteHot` |
| dark rim | vignette 2.5 x 1, exponent 10, opacity 0.056 | the same kind |

The vignette is made for the whole of a flat window. On an eye's own picture it is a black wall at each side, so its amount is set to 0 in the tone map's
pinned copy (`fullcam::LeaveRim`; `podrim 1`: as the game draws it). Grain, bloom and the tone map stay.

## The picture

- The frame is the game's own camera, read each build, never written: right, up, back of the camera take the place the jet's have in the back seat
  (`camera::SetFrameJet`), the head turns in it. So the cross is straight ahead in the room, the stick turns the world, the head looks about it.
- The head's move sideways is left out: nothing is nearer than some hundred metres.
- The eyes' distance is the headset's own at life size: at 1,000 m that is 0.004 degrees between the eyes, so it neither helps nor hurts, and no setting
  for a hugely wide "giant's" distance is made: it would put the ground at arm's length against what the eyes know. Enlarged M times it is divided by M, so
  the two pictures stay as they are at life size (`podeyes` multiplies it).
- Does the game's camera turn by steps of its simulation, 30 a second, or with every picture? Measured: the drone's with every build (2026-12-23: 58 new
  readings in 58 builds, 57 in 57); the jet's frame in 26,815 of 27,193 builds of the flight of 2026-12-21; and the back seat's gimbal answers one mouse
  count over some four builds, no jump. For the pod itself no reading of single builds exists yet. So the frame shown is the camera's as it is read, and
  only where fewer than about three builds in four bring a new reading does it glide from step to step (over 1.35 times the time between them: each
  picture's step 0.75 to 1.4 of the even one, before 0 and 2.4; 39 ms behind at most; exactly the game's when it stands still; at once at a cut of over 12
  degrees). It goes by the count of builds, never by milliseconds: a glide in a camera that turns with every build made its even turn uneven at 40 to 60
  pictures a second (`podeven 0`: never).
- The pod hangs in a jet that turns with every build, so what is looked at and evened is its turn in the jet; the jet's own goes on as it is. The second's
  line says both: "turned X degrees a second in the jet ... in N steps ... evened between them / shown as it is ... N builds, the jet itself new in N".

## The zoom

Left trigger, one step a pull: life size, the game's 24 degrees over the whole view (6.2 times on the headset measured), its 5 (30.3 times), life size.
The drone: life size and its own view (4.2 times; 10 when the level zooms it).

An enlarged picture can't be drawn with the head turning it 1:1 (30 times enlarged, a degree of the head would sweep 30 degrees of picture past the eyes)
nor pinned to the head (every tremble shakes it). What is done:

- Each eye is drawn at the angle `2 atan(tan(eye / 2) / M)` and handed over as if drawn at the usual angle, from the picture's *middle*. That is a flat
  picture M times as large, standing still in the room.
- The middle stays while the head is within 3 degrees of it, then follows 3 degrees behind. When it moves, the camera turns 1/M as far, and what the head
  looks at stays where it is (under 0.015 degrees a picture at a head's step of 0.5); what is 30 degrees beside it slides 0.14.
- So nothing about the angle told to the headset, the edge fill or the window changes with the zoom, and there is no slide between the steps.
- The edge fill reaches 6 degrees past the headset's own field; the middle is at most 3 off the head, and in a fast turn of the head (40 degrees a second
  on, whole at 120) it comes along with the head, so all 6 are there for the picture's own lateness. What he looks at slides under 0.03 degrees a picture.
- A thing of the world that the mod places itself (the game's tags on men and places, `hudplacerun.cpp`) goes M times as far off the middle too.
- The VIGNETTE of VR SETTINGS, where the player chose one, goes by how fast the camera swings the world past him in the view (25 to 70 degrees a second).
  VR SETTINGS has TARGET CAM: FULL or SCREEN, before the word `podfull`.

The stick turns the pod so that the view goes by at 60 degrees a second at most: 10 a second in the sky at 24 degrees, 2 at 5. How that is held: "The pod's stick" below.

## What the level waits for (read in `Levels/SP_Jet/HighwayOfDeath_Gameplay`)

- 18 `LookAtTrigger`s. The three without an occlusion test, 2 degrees wide, stand at (766, 305, 118), (-231, 305, 236) and (449, 304, 756): three places, as
  many as the radar sites. Eight are 1 degree wide, seven 7 to 10. None asks for a zoom (`ZoomLevel` 0) or a weapon.
- The script's own words for a miss ("no radar signature for missile") show that it is the look and the fire button together that count, not where a
  missile flies.
- The missiles' own locks: HARM 0.2 s within 2 degrees, 3,000 m; JDAM within 2 degrees, 3,000 m; the laser 3 s, 1,000 m.
- All of it goes by the direction the game holds for the camera. The mod reads that camera's rows from the render view and changes only the eyes' copies made
  from it, as in every seat and on foot; the pad's right stick, the fire and the zoom key go the way they went with the flat screen. No look angle, no
  soldier and no camera of the game's is written (`fullcamtest` w2 checks that the source calls none of the writers).
- The cross drawn is the evened camera's middle: the game's own, or where that comes by steps behind it by 39 ms at most, 0.3 degrees at the pod's fastest and nothing when it stands. The
  triggers' and locks' 1 and 2 degrees hold that.

Thunder Run's drone (`Levels/SP_Tank/DesertFort_AI`, `_EnemyAI`, `_Ambient`): 16 look triggers, 10 to 45 degrees wide, all but three with a distance of 50 to
350 m. The three without one, so the likely ones from the air, stand at (-1109, 92, 625), 10 degrees wide, (-1032, 89, 773) and (-1125, 87, 785), 20 wide. The
use key does the rest (`crewseats.h`): the level's wiring of the drone's part (`DesertFort`, the event connections) asks for no look at all, only for the use key.

- 2 s after the drone's flight begins and once the talk is over, one event (gate `1B25F2E5`) does three things: the "laser designate" interaction on, the
  trigger for the use key on (`254B3020`), the looking about let through (InputRestriction `527414A3`: yaw, pitch and roll free, the fire not).
- The first press of the use key counts, wherever the cross is; everything after it runs by delays (18, 25 and 26 s). 25 s after it all input is off
  (`7F9712C1`) till the scene in the tank.

## The pod's stick (`podpace`, src/podpace.h; 2026-12-23)

What the game makes of the pad there (`Vehicles/F18_SP03/F16_SP_Ride`; bf3_mem.exe 0x011E9270 the force, 0x005B7E70 and 0x005B7FC0 each step's damping and clamp): 0.30 of its throw is taken off
the middle, then the seat's own curve ((0.15, 0), (0.25, 0.015), (0.75, 0.03), (0.875, 0.066), (0.95, 0.1)); the 5 degree view multiplies what's left by 0.08; and it pushes a heavy body: half a second
to its speed, some 0.13 s to its stand. In the 24 degree view every speed from 0 to 7 degrees a second lies between 0.405 and 0.43 of the pad. A table read off a few tries asked 2.4 degrees a second
there and got 7.2 (seen in the game, 2026-12-23: three times too fast in the zoom).

So the speed isn't asked of a table alone but held: `podpace::Step` asks for the speed wanted, sees how fast the pod really turns (its own frame against the jet's, over the last 0.07 s), puts half of what
is missing on top, gives a short kick as a push begins, and learns where the pod's own middle ends (within 0.012 of the throw; one that stands at its stop teaches nothing). Offline, against 108 made-up
pods (`fullcamtest`, Paces): within 0.6 to 1.45 of what's asked after the first push; the table alone 2.4. The log's line `Full camera: ...` has the speed asked beside the one turned, and what was learnt.
`podpace 0`: the table alone; `podpace 1 LEAD LEARN KICK OVER` its four numbers. **Not seen in the game yet.**

## The drone leans the world

The gunship's camera (`Levels/SP_Tank/Prefabs/Dummy_UAV`, its EIARoll body) leans up to 28 degrees as the stick turns it, and the world with it, all around. That is the drone's own way and stays.

## The drone's stick

The pad's right stick turns it. The camera hangs under two turning bodies, `EIARoll` across and `EIAPitch` up and down, each let from 0 to 55 degrees: one way
only. In the run of 2026-12-23 the drone's own flight turned the view 4.5 to 5.5 degrees a second; two seconds of the whole stick to the right left that so (at
its stop), the one to the left made two seconds of the log 8.0, then 5.5 again: some 5 degrees in the second it was held. The up and down were tried at two
thirds of the stick, where the seat's own pad curve leaves a quarter of the speed: too little to tell from the flight. So `fullcam::DroneStick` undoes that
curve: the speed goes evenly with the push. The log's line has the turn's two parts now ("+0.00 right, +0.00 up"), so the next run tells it for sure.

Whether the look triggers are asked on the server's side or by the drawn view isn't in the data. That they are answered while the picture is turned by
the head is known from the tank's level (30 triggers there, played through); in the pod it has to be seen (the first radar site, below).

## The symbols and the boxes

The pod's letters, circle and cross are one quad hung 8 or 39 m before the camera, so each eye would see it off the cross by its own distance and it would grow
with the enlargement. The draw is moved for each eye: seen from the game camera's place (as at infinity), turned to the picture's frame, its size divided by
M and by where it hangs, so it stands in the middle at every step, 30 degrees to each side (the drone's too; `podhudsize`). It is told by its count of indices, its
stride and its place exactly before the build's camera.

The orange boxes are drawn by the game on a flat layer by its camera. The layer is laid over each eye's picture by that camera and its angle
(`jethud::LayerFor`, as in the back seat), at life size and enlarged: the same target, the same place, within a thousandth of the layer.

## What it costs

- Two eyes again in place of one view. From the log of 2026-12-22 (19:34:16): in the back seat over the same ground two eyes at 72 pictures a second, 13.8 to
  13.9 ms with the waiting (left 7.5 to 8.2, right 2.9 to 3.1); the pod's one view of 4800 x 2400 had 12.7 to 14.3. So about the same is expected.
- The cull camera is turned and given the angle of the picture with the main one, so what is culled is culled by each eye's own field, not by the pod's narrow
  one: more is drawn at life size than in the flat game, less when enlarged.
- The pod's camera has its own near plane (5 m) and view distance (8,000 m): left as they are.

## The back seat's circle (`jetcalm`)

Measured in the flight of 2026-12-22, 19:29 to 19:36, 279 seconds in the seat: with the head at 1 to 4 degrees a second (its own noise 0.02 degrees a picture)
the aim was 0.3 to 0.6 degrees off the head in the middle and 0.6 to 1.7 at worst, counts going out all the time. One count is 0.43 degrees. In turns of over
100 degrees a second it was 1.3 to 6 behind in the middle.

`src/jetcalm.h`: the head through a low-pass whose cutoff rises with its speed; the counts sent for where the head will look when they show (55 ms on); the
circle drawn at the calm head's direction as long as the game's aim is within a band of it, else that much nearer to it than the game's. The band is 0.8 degrees
with the missiles chosen (flicked to: weapon 2), whose locks take 2; with the cannon, or before a weapon was chosen, it is 0.22, half a count, for a round goes
where the game aims and nowhere else (3 m beside the circle at 800 m at most). In the simulated back seat with the missiles (`jetseattest` c2 to c6; c2g to c6g
the cannon: as still with a still head, 0.6 to 0.8 degrees behind in turns, a slow turn's hops half hidden):

| | before | now |
|---|---|---|
| a still head with 0.2 degrees of tremble: the circle moves (either way) | 0.30 | 0.04 |
| counts sent in those 8 s | 122 | 0 |
| a turn of 30 degrees a second: behind the head, middle case | 1.8 | 0.2 |
| a turn of 100 degrees a second: behind, middle case (worst) | 6.0 (6.2) | 0.2 (0.4) |
| the half second after its stop: off the head at worst | 5.9 | 0.7 |

The count itself is still 0.43 degrees, so with a still head the game's aim may stand up to 0.28 degrees an axis off it. The pad's stick would be finer; whether
that seat takes it, and how fast it turns at which push, isn't known. weapon.txt "jethead 0" gives the seat the stick, and the second's line "Jet: ... gimbal
yaw .. pitch .." then measures it: the stick held at 0.2, 0.3 ... 1.0 for 2 s each.

## The checklist's two looks (`jetlook`)

Before the takeoff the level asks for a look to the left, then one to the right. Each is a LookAtTrigger on the game's own camera: within 10 degrees of yaw -128.2,
pitch -2.2 (a2025530), within 15 of yaw 128.6, pitch -2.3 (7c0cf7a8), off the jet's nose. In the logs of 2026-12 the step came as the game's camera arrived, 0.3 to
0.8 s after the head stood there; with the head at 103 to 105 degrees it never came. So the head had to turn some 118 degrees to the left and 114 to the right, and
nothing says so.

`src/jetlook.h`: while the prompt of a look stands (its text id, noted in `gripprompts.cpp` TagHook whatever signs are on), where the camera is sent goes ahead of
the head: from 35 degrees of its turn to that side, all the way (yaw 126, pitch -2) by 60; or by the right stick pushed to that side, idle in that seat otherwise.
The picture doesn't move: each eye's cameras are the head's own. `jetlook 0`: the head alone, as before. `tools/jetlooktest.cpp`. Lines: "Jet: the game asks for a
look to the left ...", "Jet: the look to the left is asked for no more, 1.9 s after it was: the head at -66 degrees then, the game's camera at -126 ...". **Not seen in
the game yet.**
