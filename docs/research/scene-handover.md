# Your hands back the moment a scripted moment ends (2026-12-03)

## What the owner saw

After playing Semper Fidelis and Operation Swordbreaker in the headset (2026-12-03, 02:57 to 03:24, main d55fa58; his log
`build/logs/bf3vr_1203owner_playthrough_0324.log`): "Like defusing the bomb, right? You see like the gun, like your gun slowly lift up ... if there's
a way that's not shown and it immediately just shows your free arms with the gun, that would be a lot better than seeing like the scripted hands
after the animation's finished". A minute later: "make sure that doesn't happen for any of the animations ... I want it to be snappy, like as quick
as a snap. Like once the whatever animation you're going through is over, like I want my arms back immediately."

His log says what he saw. After every one of 15 scene ends (the train's carriages, the defuse, the breach, the fights, the level starts),
`Bare hands: allowed` came 503 to 529 ms after `Views: the game draws from its scripted camera no more`. For that half second the mod drew
the game's own arms (Semper Fidelis and Swordbreaker are bare-armed levels), and the game was raising the gun it had lowered for its scene
(`Hands: the game raises the M4A1 after its scene ...` in the scene's first picture without its camera, at 03:00:11, 03:00:27, 03:00:41,
03:06:18, 03:20:33 and 03:21:41). That is the "scripted hands, then the gun lifting". After each of two scripted turns (03:15:27, 03:16:11) the
gate waited 1.5 s for the game to leave the look alone, then 3.0 s more: 4.5 s of the game's arms each time.

## Every place the game's arms hand back to your hands

| Hand-over | What did it before | Now (weapon.txt `scenesnap 1`, the default) |
|---|---|---|
| A scene's end (the scripted camera gone: the train's scenes, a defuse, a breach, doors, climbs, a kit or the AT4 given by a prompt, the stab, a fight's scene, a knock-down and its get-up, the earthquake's fall, the climb out of a seat), bare-armed levels | `src/aimrules.h` CalmStep: the bare arms, the bare pistol and the sleeves (`src/skin.cpp` DrawBareArms, DrawBarePistol, DrawBareSleeves) waited 500 ms: 36 to 38 pictures of the game's arms raising its gun | The gate opens in the frame the scene's end is known: the next picture is your own arms on the gun |
| The same, gloved levels with no gun (the knife up, carried gear) | Empty hands (`src/emptyhands.h`) go by the same gate: 500 ms | Your own hands two pictures after the end (the hands' frame reads the scene's flag a frame late) |
| The same, gloved levels with a gun | The gloves (`DrawArms`, `DrawLauncherRig`) have no scene gate: back the frame the game draws the gun again | Unchanged |
| A scripted turn (the game turning the look itself with no scene camera: a fight's turns, false ones like a weapon switch's) | 1.5 s of the game leaving the look alone (`src/aim.cpp`), then 3 s more: 4.5 s | Back the frame the aim's 1.5 s of quiet ends. A fist fight (`input::QteFightLive`) still keeps its 3 s between turns, so its arms don't flicker in its gaps |
| The game's raise of a held gun after a scene | `src/gameleft.h` FollowMove: not followed (the left glove yours, the gun at your hand, its parts not moved by the raise) since 2026-12-02 | Unchanged; now your arms are drawn on it from the first picture. The game's own raise still runs underneath for its own state (about 0.5 s): the game may not fire the gun till it ends, which is the game's rule, kept |
| The knife in your hand (`src/knifehand.h`) | Its gate reads the scene's flag only: back two pictures after the end | Unchanged |
| A gun's seat (`src/mountseat.cpp`) | The game's gunner arms while seated (per eye, approved); your hands back the frame the seat ends; its climb-out is a scene (first row) | Unchanged |
| The van's knock-back (main's `src/vanknockrun.cpp`, behind `vanknock 1`, off by default) | Its own fixed 4.5 s window: the game's throw and get-up are 4.0 s, so up to 0.5 s of the game's arms after it | Not on this branch: a follow-up on main (end its window with the game's own animation) |

What is left, said plainly:

- **One picture**: the scene's first picture without its camera is drawn before its Present tells the mod the scene is over (the scene's flag is
  worked out as each picture is handed to the headset). The gate opens for the next one: at 72 pictures a second, 14 ms.
- **One picture more to confirm the end** (settled 2026-12-03): the scene's flag drops on a single picture without the scene's own evidence, so a
  camera cut inside a scene would have shown your arms for the 3 pictures the flag takes to come back. The snap now waits for 2 pictures in a row
  without that evidence: every real end costs 14 ms more, a one-picture cut never opens the gate (`build/scenesnaptest.exe` r10).
- **A fist fight still live at a scene's end**: the snap waits for the fight (`input::QteFightLive`) to be over, then opens that frame, or by the old
  0.5 s, whichever is first (r9: the owner's fight scene at 03:06:18.893, its triggers read till 19.271). Before this the snap would have drawn your
  arms 378 ms into a live fight.
- **Empty hands and the knife in the hand**: one picture more (their gate is in the hands' own frame, which reads the flag a frame late).
- **A fist fight's flag** (`input::QteFightLive`) lasts up to 6 s past its last prompt while the fight's triggers are read, and empty hands and the
  knife in the hand wait for it. In the owner's runs the fights' triggers were gone at their scenes' ends (03:06:19.271, 03:21:41.758) and the
  rat fight's last prompt was 8.5 s before its scene ended, so nothing waited.
- **A gun given by a scene whose palms aren't measured** (the opt-in rows: the Javelin, the standalone M320, the M98B) is drawn on a stand-in grip
  with the game's own hands on it till the game's hands have rested on it a second (`src/heldpalms.h`), as anywhere else.

`scenesnap 0` on a line of `build/weapon.txt` brings back the old hand-over (0.5 s after a scene, 3 s after a scripted turn).

## The checks

- Offline, frame by frame: `build/scenesnaptest.exe` (tools/scenesnaptest.cpp). It replays the owner's 26.5 minutes: the old rule gives his 17
  `Bare hands: allowed` times within 23 ms; with the snap there are no pictures of the game's arms past the boundary at any of the 15 scene ends
  (555 pictures, 7.7 s before) or after the two turns (434 pictures, 6.0 s before); the gate is never open in a scene or a turn; a fist fight's
  gaps still hold; the breach's end is printed picture by picture (the arms, the left glove, the gun); empty hands come back one picture after
  the boundary (38 before); and the wiring in `src/xr_runtime.cpp`, `src/skin.cpp` and `src/hands.cpp` is read.
- In the game: `tools/scenesnapcheck.ps1`, run from the project folder while someone plays (the owner in the headset, or a run's own driver; it
  presses nothing and never starts or stops the game). It writes `sceneburst 10` first in `build/weapon.txt` (put back byte for byte after), and
  at each scene's end keeps both eyes' pictures of the first 10 frames (`build/eye_burst_N.bmp`, moved at once into
  `build/survey/scenesnap/run_<time>/scene_NN_<time>/` with `sheet.png`). It passes a scene when the gate opened within 40 ms of its end, the
  game's raise was not followed and all 10 pictures were kept, and prints how much each eye's arms-and-gun part changed between pictures.
  Play: Semper Fidelis's train (its carriages' scenes, the AKS-74u raised after each; the M1014 by the door) and Operation Swordbreaker's breach
  (the door kicked in, the M4A1 raised after it). Look at each sheet: picture 0 is the boundary; pictures 1 to 9 must show your own arms holding
  the gun where the controllers are, both eyes alike, nothing rising from below. `-Old` writes `scenesnap 0` for a run to compare. Don't use it
  with `vanknock 1 burst` (both take pictures through the same burst).

## A scene's tail: no arm hovering (2026-12-17, weapon.txt `hoverout`, OFF by default since 2026-12-22)

**Off since the running game showed it (2026-12-22, `k2leftflick`): it takes a scene's OWN hands away.** The log this was built on isn't the gas mask's scene but Vladimir's
death at the archway (54.47 s long, his three plays of it the same to 0.03 s). That scene's camera goes in and out of play's place (a box of 4 x 5 x 4 m round his feet) four
times: his hand at the dying man's collar, there in his own recording, was gone, and his arm in the clasp from one picture to the next. In the gas mask's scene, the one his
words describe, it never acted once: his hovering right hand is still to be found there, with the headset worn. Should it come back, then by the hand itself (left out only while
its fingers lie as in the last picture of play with the gun), not by where the eye stands. What follows is as it was thought on 2026-12-17.

What the owner saw (Comrades as Dima, 2026-12-17, on the way out of the stock exchange: the gas mask comes off and he watches the police and
the enemies fight): "I could see my hand hover, mostly my right hand ... it's like it has another gun". His log
(`build/logs/bf3vr_1217owner_snap_0903.log`): one scripted camera from 08:58:47 to 08:59:42 (3920 pictures with Dima). For its first 1676 pictures
the scene's own arms (the mask taken off) were drawn with the first-person views' eye out of play's place (`Scene start: the arms and the gun are
the scene's from its camera's picture 2 on`). At 08:59:11 the eye came back to play's place under the same camera (`the arms the mod's way again
after 1676 pictures of the scene's: the hands' 30 frames gone by`), and for the camera's last 31 s nothing of the mod's was due: no gun drawn, free
hands asleep, bare and empty hands off in a scripted moment, no quick-time event (no QTE line from 08:55:59 to 09:00:25). Every draw of his went as
the game sent it (6,600 to 6,900 every 10 s, `Hands: draws placed ... 0`): play's arms, the right hand shaped round the gun the game hides while the
camera lasts, seen through the scene's views, which the body lock turns with the head, so before his eyes wherever he looked.

Of that log's scene cameras whose eye went out of play's place, every one kept it out till the camera's end (`its camera gone`), but this one and
the railing's fist fight (09:00:25, its six triggers live from before its camera, its prompts after the eye came back). The ride and Thunder Run's
start had the eye in play's place all along.

Now (`src/scenestart.h` Tail and TailStep, `src/skin.cpp` StepHoverOut and HoverOutDraw): in a scripted camera's run whose eye has been out of
play's place, each picture with the eye back in play's place, no hand of the mod's due (`SceneHandsDue`: no gun of the hands' drawn in the 30
pictures before, no empty hands, knife, bare arms or throw) and no quick-time event in the run so far (`input::QteAnyLive`), nothing of the
player's first person is drawn: his arms' and body's draws (Dima's seven, the Marines' six) are left out where they'd go as the game sent them, in
every pass of the picture alike (the word is latched once a picture, as the scene's arms are). The eye out again, a gun or a hand of the mod's due,
or the camera gone: drawn as before from the next picture. A ride, a fight or a prompt, and a scene whose arms stay out of play's place to its
camera's end are as before in every picture. The eye is noted for it on its own (`NoteHoverEye`), so `scenestart` (on or off) and whose a draw is
by it are untouched. Its log lines: `Scene: the eye back in play's place under the scene's camera ...: nothing of yours drawn from the next
picture` and `Scene: your arms drawn as before again after N pictures with nothing of yours (M draws left out): <why>`; a run kept the game's by a
quick-time event says so once.

`hoverout 1` on a line of `build/weapon.txt` turns it on; without it the tail is as the game sends it (off by default since 2026-12-22, see above). Offline: `build/scenestarttest.exe` s20 (the rules, picture by picture), s21 (the log's scenes: the gas mask's last 2244 pictures with nothing
of his, play's first picture his own; the railing and a ride as before), w7 (the wiring). In the game: Comrades from the stock exchange's last
checkpoint, `sceneburst 10` to keep the scene's end; look at the fight watched with the mask off (nothing of yours before you, wherever you look)
and at its end (your hands on the AK-74M from its first picture).

## The eye's arm whole at once as a scene ends (2026-12-17, weapon.txt `armsnap`)

The same evening: "when that scene finishes ... my hand slowly kind of [goes] from the cutscene to VR ... I want everything to be instant." Besides
the game's arms of a scene's tail (above), one thing of the mod's own eased at every scene's end: the eye's arm (`src/headmove.cpp`, `headmove.h`
ArmTell). In play the game's camera sits 7.73 cm ahead of the soldier's middle and the mod takes it back to the middle; a scripted camera has no such
arm, so through a scene it's none, and after the camera's end it was eased back in over 0.12 s (95% in 0.36 s). His log has it at 0% through each
scene (`Eye rough ...: the arm 0.077 m at 0%`), 30% 30 ms after a camera's end (08:55:42.141), 94% and 99% a second on from others, whole a second
later: the world slid 7.7 cm past his hands for a third of a second after the game's own cut, which jumps the eye in that frame anyway (76 mm at the
worst, 08:59:43).

Now (`headmove.h` ArmSnap and ArmSnapStep, `headmove.cpp` Build): after a run of 3 builds or more from a scripted camera, the first build within 8 of
its last that wants the arm whole (no scripted camera, nor the hint of one, which comes a picture late; no gun's seat) has it whole at once: the cut's
own frame or the next, `Head: the eye's arm whole at once as the scene's camera hands play back (it was at N%; ...)`. Should a scene's camera come
back within those 8 builds (play's camera in a scene's own cut for a build or two, or a stray build of the scene's camera after its end), the arm is
none at once again, as a scene's camera has it (`Head: the eye's arm none at once, a scene's camera back right after it was made whole`), and whole at
once again in the next build that wants it: each build's arm its own camera's, never a picture sliding 7.7 cm off and back. As before:
the way into a scene, a gun's seat, the game turning the look itself with no camera of a scene's, a run of a build or two, and a hint that stays on
past the 8 builds (eased whenever it drops). `armsnap 0` brings back the ease; on by default, with no line and with no file. Offline:
`build/headmovetest.exe` (ArmSnapBack: the scene's end whole in the first build that wants it, 11% and 95% in the 26th with the word at 0, every other
case build for build as before, play's camera for two builds in a scene none at once as the scene's comes back, a stray build of the scene's camera
after its end none in it and whole again in the next, a scene 10 builds after eased out as ever). Not touched: the look angles kept through a scene and not taken up at its end (`Aim: the look angles kept
through the scene not taken up ... (a zero in the slot)`, then up to 3 s of searching while the walk and aim lag the head): not the hands, and it
writes the game's look, so it waits for its own fix.

## Getting out of the car (2026-12-17): no change, and why

What the owner saw (Comrades' opening ride): "when he gets out the car, there was like a weird delay" before the gun was his in VR; "even at the
beginning when Dima leaves the car, his hands weren't processing that much". The ask: the hands and the gun back as soon as he's out of the seat, if
something reliably says he is.

Nothing does, in this build. The seat reader (`src/seatread.h`, `src/mountseat.cpp`) takes a seat only when ClientPlayer +0x3D0 holds a
ClientVehicleEntity, and it logged no `Mounted gun: a vehicle's seat` line for this ride (08:38:51 to 08:40:42): the scripted car isn't a seat
to it. What the log does show, in order: the car stopped at about 08:40:36.5 to 37.1 (the eye's roughness
falls from 25 to 2 mm a frame), which says stopped, not out; the game's field of view ramping from the ride's 49.5 degrees toward play's 55 from
08:40:39.9, a second before the end, but only this ride's way; the game's first draw of his gun (`Held gun: 15012 indices in hand`, 08:40:41.324);
and the camera's end (`Views: the game draws from its scripted camera no more`, 08:40:41.336). Only the last two mean play is back, and the hands
already follow them in the same frame (`Free hands: awake` 08:40:41.336, `Bare hands: allowed` 08:40:41.350). The "weird delay" is the game's own
exit animation under its camera, 4.3 to 4.8 s from the car's stop to the camera's end, with the game's arms drawn as it sends them (8,698 of Dima's
draws in the 10 s to 08:40:34.8, none of them the mod's); a hand of the mod's drawn there, or the gun given early, would float in the game's scene,
which the owner doesn't want either. What changes at that end with the two fixes above: the eye's arm is whole at once (`armsnap`), so the world no
longer slides 7.7 cm after the cut; `hoverout` doesn't touch the ride (its eye was in play's place all along).

Found on the way: for about 1.5 s after the camera's end both eyes' hand draws were told the right eye's (`Hands: draws placed for the left eye 0, the
right eye 1808` at 08:40:41.843, `48, 3408` at 08:40:42.844, `1728, 1728` from 08:40:43.846), which puts the hands 6.3 to 6.8 cm off in the left eye:
likely the "hands weren't processing". The same after the load into Thunder Run (112 and 1892 at 09:01:38.941) and at its start (280 and 724 at
09:01:48.941). Why, and its cure: the next section.

## One eye's place for both, for up to 2 s after a scene or a load (2026-12-21, weapon.txt `handeyes 1`, the default)

The game puts every view's constants (352 bytes) into ONE buffer: the left eye's views, its picture, then the right eye's. A draw of the hands was told
its eye and its view by the last view NOTED for that buffer (`src/skin.cpp` ViewByBuffer), and a view was noted (NoteFirstPersonView) only from inside the
FOV fix (RescaleProjections), when that found it at the game's own field of view. With none found, the slot keeps the last one noted: the last good
picture's last view, always the right eye's, and where the soldier stood and looked then. So the hands and the gun were off by the eyes' distance in the left
eye, and in both by however far he had gone since: after the ride, by the whole ride. The eyes themselves were told right (`src/eyeorder.h`). It finds none:

| When | Why | In the logs |
| --- | --- | --- |
| after a scene, a load, a menu, a seat of 10 s and more | a size of upload without a match for 10 s is let go of (Probe), and all sizes are looked at only every 2 s again: 0 to 2 s of play | `matrices rescaled ... 0 in small buffers`, `uploads by size:` with no 256-511B beside `0, 1808`; the level's start 08:38:53.845 (0, 2432); the load into Thunder Run (112, 1892: 8 good pictures) |
| while the game's camera isn't at the arms' 55 degrees | the ride's end ramps it 52.8, 54.3 (41.843), 55.0 (42.313); the game's own zoom (2026-12-09 12:05:46: 0, 3744, for all of it) | views scanned by the thousand, `0 matched` |
| a scripted scene's first pictures | its views come at the picture's field of view already, the mod's hands still in them for 13 to 16 pictures | the ride's start 08:39:01.854 (456, 1088), Thunder Run's start (280, 724) |

At the ride's end the log shows the FIRST one alone: nothing of the views' size was looked at in the second with the ramp (`uploads by size:` empty at
08:40:41.843), and about two pictures' worth in the next (253 scanned, 48 matched at :42.844, the source 55.0 by then). That a look during the ramp would have
found none is worked out from the source's angle, never seen: of the 33 seconds in the kept logs with the eyes told unevenly in such a ramp (52 to 55 degrees) 32 had
nothing looked at, and one 104 uploads, none matched (2026-12-12 00:26:20.421, 53.5 degrees), which may have been the scene's last picture. What angle the arms'
views come at in the ramp isn't known either. In the scene before it they come at the picture's 105.9 already (568 of 568 at 08:40:40.843, the source 51.5); in play at
55. If at 55, the arms and the gun weren't widened (NoteFirstPersonView and the widening go together) and were 2.3 times too big for that 1.5 s; if at 105.9 they had
their size and only the wrong eye and place. The cure covers both.

The cure (`src/handview.h`, `src/handviewrun.h`; `handeyes 0` is as before):

- the views' own size is always looked at: the first row is gone;
- a draw whose bound constants weren't noted goes by those constants themselves (the mod's own copy of them, never the game's memory), and its eye is told by
  the eyes' pictures gone onto the window so far: none the left's, one the right's; past both the middle, the same for both eyes. Right in every picture there
  is: on foot, zoomed, in a scene, in a seat; before the run's first noted view too (ToArms used to leave such draws as the game has them);
- should a mission's pictures go onto the window uncounted (no kept log has it: told by a picture with the hands in it that ends with none counted), the eye is told
  by the view's place among the picture's arms' views, the first half the left eye's, as `src/eyeorder.h` always had it for eyes not side by side: one picture
  at the most with one eye's place for both. The noted views' eyes the same way;
- from a scene's, a seat's or a load's end (or 30 pictures without a view of the arms) till the first view at the game's own field of view, 5 s at the most, a
  view of the arms at another one, not the picture's, is noted and widened all the same. It's told by its eye: in play's place in the arms' space, whole
  metres from the main camera.

The test line, once for each hand-over, over its first 3 s, with the word at 0 as well: `Hand-over: the hands back after a scripted camera (0 pictures of it the
scene's still), handeyes 1: right in both eyes. The first 3.0 s, 217 pictures: the left eye had 5208 draws (told left 5208, right 0, neither 0), the right eye
5208 (...); the first picture 24 and 24, ...; the two eyes' hands 64.0 mm apart where the eyes are 64.0 ...; put by a view up to 0.0 cm from the one drawn
with ...`. Both distances are measured against what each eye was really drawn with.

Its verdict (`handview.h` Judge), since 2026-12-22: `right in both eyes` only with the hands measured in both eyes in every picture, as many draws in one as in the
other, none too big; `right in both eyes but for ONE picture with something in one eye alone`; `NOT MEASURED in both eyes all through`; `NOT right in both eyes`. Before
that it passed a hand missing from one eye. The first lines out of the game (2026-12-22 00:45 to 01:01, Comrades at the street doors, seven hand-overs) had 7 and 9 draws in
the first picture and six of them said `right in both eyes`: the two draws are Dima's arms' depth, and in the film of such a picture his arm stands in the left eye alone
(mended apart, in DrawIndexed). The seventh had one picture 1600 mm off, as the pretend headset was put on (the controllers
and the head jumped 1.6 m at 00:57:53.8).

Offline (`tools/handviewtest.cpp`) the logs' seconds above are played again to the draw. The logs have the draws counted by the second, not one by one; the order within a
picture is the one kept in `Eye trace` (2026-12-16 23:19:15: four views, a picture out, four views), and the replay runs a model of skin.cpp's rules. In the game,
2026-12-22: at the street doors the scene's end and the hands back after 10 to 33 s without them came out the same with the word at 0 and at 1: every view was found at the game's
55 degrees from the first picture on, so the old fault didn't show and the cure had nothing to do (`0 draws placed by the view in their own constants`). No harm seen from it,
and not its proof: Comrades' ride is.

The first signs of it at work in the game: two hand-overs in Solomon, 2026-12-22 (the headset asleep, the word at 1 by default), both `right in both eyes`, 64.0 mm apart in the
first picture, where by the code the old way would have found no view yet. Every size is looked at in one picture each 2 s, which shows in `uploads by size:` as the sizes of 1024 bytes and more:

- a run's start: the hands drawn from about 01:19:08.4, no view matched before 01:19:07.8 in that run, the look at every size at about 01:19:09.27 (none in the seconds to 08.265 and 09.262;
  one in each of those to 10.258, 12.273 and 13.287). 516 draws an eye told right by 01:19:09.262: 0.9 s of play;
- the level's film over (113 s, none of the views matched since 01:24:35): the hands back at about 01:26:42.4, and by 42.459 18 views matched and 8 draws an eye, the looks in the seconds to
  43.460, 45.470 and 47.460.

In the run's start of 01:10:52.7 and the scene's end of 01:27:54 the views were found in time either way; the start of 01:22:45.0 can't be told. Since then the line counts it by itself: `the
arms' views: N at the game's field of view (M of them not found with handeyes 0: their size let go of)`. M above 0 with `right in both eyes` is the cure seen at work, without a second run at 0; in
the replays M is the views of just the pictures the old way has wrong, at each place of the 2 s. M 0, and no views widened or read: the old fault couldn't show there.

A pause menu is no hand-over: the hands are drawn on behind it (the owner's, 2026-12-03 05:20:19 to :25, 938 and 938 a second); its checkpoint's load is one (0, 108
then 990, 1170 at 05:21:26.614).

### Is there a sure sign that he stands outside before the camera ends? None found

The mod's reader looks at ClientPlayer +0x3D0, +0x3D4 and +0x3D8 every picture and says a line when a vehicle comes there: none for this ride, so +0x3D0
never held a ClientVehicleEntity, and there is no seat to leave. The soldier's pose word (CharacterPhysicsEntity +0x80, +0x7C) was read as standing
from the level's start on, with no change through the ride. The first draw of his gun came one picture (11 to 12 ms) before the camera's end both times
it was logged (08:40:41.324 before .336; 10:43:42.910 before .921): the hands are back in that same picture already. The field of view's ramp begins about
1.4 s before the end, but it's this ride's own and says nothing of his hands. An animation's end isn't read anywhere. So nothing is given early: the 4.3 to
4.8 s are the game's own exit, and stay.
