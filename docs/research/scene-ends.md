# Your own hands, gun and aim right in the first picture after every scripted moment, and no arms hanging in one

weapon.txt "sceneends" (1, on with no line) and "scenearms" (1, on with no line). "sceneends 0" puts all of it back, the words it puts on too. Code: `src/sceneends.h`
(the rules, pure), `src/sceneendsrun.h` (what the game's side calls), `src/hangarms.h`, `src/hangarmsrun.h`, `src/hangrests.inc`; hooks in `skin.cpp`, `hands.cpp`,
`aim.cpp`, `input.cpp`, `camera.cpp`, `xr_runtime.cpp`. Tests: `sceneendstest`, `hangarmstest`, `aimbacktest`.

## What was wrong, by kind

`python tools/backinplay.py <log>` makes this from a log; here the owner's play of 2026-12-17 (Comrades and a little of Thunder Run), before any of this:

| play comes back from | times | the aim, ms: middle, worst, never before the next | the gun, ms: middle, worst |
|---|---|---|---|
| a scene (a scripted camera) | 24 | 1699, 10275, 4 | 15, 334 |
| a fight (a run of prompts) | 7 | 2009, 8057, 2 | 14, 15 |
| a prompt's scene | 6 | 986, 1293, 3 | 14, 334 |
| a load | 7 | 2731, 4970, 3 | 2641, 3528 (the level's own fade) |

And every log kept from 2026-12-02 to 12-22 (199 of them, 1574 returns; read with the same script, so a log kept twice counts twice, and a test's own loads count as loads; "never": not
before the next scene or the log's end). They're from builds before this one, the last few with the aim's new search already on:

| play comes back from | times | the aim, ms: middle, 9 of 10 within, never | the gun, ms: middle, never |
|---|---|---|---|
| a scene | 356 | 1262, 4522, 33 | 0, 119 |
| a prompt's scene | 93 | 1293, 4946, 24 | 0, 27 |
| a fight | 76 | 1301, 2515, 14 | 0, 23 |
| a scripted turn, no camera | 133 | 502, 4457, 6 | 0, 56 |
| a seat | 20 | 15503, 17626, 8 | 0, 1 |
| a load | 896 | 1179, 7881, 201 | 329, 310 |

The same by level, the aim's middle in ms (and how many times; "never" where it never came):

| | a scene | a prompt's scene | a fight | a scripted turn | a seat | a load |
|---|---|---|---|---|---|---|
| Comrades | 1337 (234) | 966 (32) | 971 (34) | 917 (13) | | 1071 (666) |
| Going Hunting | never (4) | | | | | 4858 (13) |
| Guillotine | 1663 (31) | 2695 (24) | 1372 (1) | 1429 (15) | | 3347 (42) |
| Semper Fidelis | 7795 (12) | never (2) | | | | 2240 (5) |
| Swordbreaker | 890 (29) | 1900 (5) | 1893 (17) | 920 (51) | never (5) | 3037 (42) |
| Thunder Run | never (4) | | | | | 1063 (11) |
| Uprising | 1321 (42) | 1011 (30) | 941 (24) | 0 (54) | 15503 (15) | 1207 (117) |

A gun that never came is mostly no gun to come: a knife, empty hands, a seat. No log here has a scene's end of Night Shift, Kaffarov, The Great Destroyer, Rock and a Hard Place or Fear
No Evil: nothing is known of those from the logs. **None of these numbers is from a build with the rules below**, but for one load.

The first scene ends with them (`bf3vr_1221_k10installb_sf.log`, 2026-12-22 04:10, a build with this lane up to 3d0e7dce; by the log's own lines, no picture of them looked at yet):

| Semper Fidelis, from its start | the aim | right hand, left hand | the gun | pictures late |
|---|---|---|---|---|
| three ends of one scene of 12 s | 0, 0, 0 ms | 0, 0, 15 ms | 0, 0, 0 ms | 1, 1, 1 |
| the load before each | 0, 46, 0 ms | 109, 140, 94 ms | 328, 421 ms (the game's own first draw of it), none | 4, 6, 6 |

In that scene his arms were off the flat game's screen in 138 to 167 of some 770 pictures and left out of 111 to 145. What a load still waits for with the hands (94 to 140 ms) hasn't been
taken apart.

And in the pictures themselves: the picture after a scene's last was torn (the gun drawn where the scene's hand had been, the arms by the mod's), or, with the scene's arms
kept, one more of the scene's.

## One picture, in order

A picture is drawn, then handed over: the next one's hands are decided there, by what was in this one.

1. `skin::Update`: the gun's draw of the picture just ended is stamped (`StampSceneGun`), so the hands are made for that gun.
2. `hands::Update`: empty hands or the gun's; the camera's own count of scripted cameras asked at once (`camera::TurnedSoFar`), a picture sooner than the scene's evidence.
3. The scene's evidence, `aim::Update`, the bare hands' gate, the free hands' word.
4. `skin::NoteHandOver`: whether the next picture goes whole as the game sends it (`sceneends::WholeNext`), and the "Back in play" watch.

With the scene's last picture being -1:

| picture | before | now |
|---|---|---|
| 0, play's first | the gun torn from the arms, or the game's own arms and gun flat | nothing of him: what the game sends then is flat (below) |
| 1 | right, or torn once more with "scenestart" | the gun in your hands |
| 1 for empty hands, bare arms | the game's, flat; empty hands from 3 | your empty hands, your bare arms |

**Flat.** The game draws his arms and gun from one camera for both eyes. In a scene `LockBody` turns that view with the head and moves it to each eye; in play the hands are the
mod's. In the pictures between, the game's own stood at the same spot in both eyes, no depth, 4 to 6 degrees off where they'd been in each (three films of the gas mask's scene and
two of the archway's, 2026-12-22), and as long as that picture stood: 0.8 to 1.2 s at the first scene's end of a game start. Left out there: `sceneends::Flat`, in the two pictures
after the last one whose body views were turned, only in a picture from the player's own camera turned with the head (`PlayersPicture`), so never in a scene that goes on, with or without
the head's turn, nor with a key awaited or in a fight. **Left:** a cut of one picture inside a scene, from the player's own camera, is told from play's first picture by nothing in it:
his arms are gone for that one picture (14 ms). Whether the game has such a cut anywhere isn't known. Better still would be to turn them as the scene's last picture was; that
needs `camera::BodyTurns` to give the scene's last build on for one picture, and wasn't done blind.

## The rules

- **Whole or not at all.** None of the mod's hands due in the next picture (no gun of theirs in 30 pictures, no empty ones): the picture is the game's, arms and gun, and left out if it's play's (flat, above). Not on
  a level of bare arms with its hands allowed: those are due only once they've been moved, and would never be.
- **Empty hands and bare arms from picture 1.** They're made before a picture is drawn, by what the one before it was, and so came a picture later than a gun's. Now play's first picture is
  told as it's handed over: the one before it a scene's by its camera alone, this one from the player's camera, no turn, no fight, no key (`sceneends::FirstOfPlay`). If it was a cut and the
  scene goes on, its pictures are whole the scene's own, found as they're drawn, for the four after play's first (`InCutBack`, `SceneHasArms`): whichever way hands came for them, so after a cut
  of two pictures as well, which used to leave empty hands or bare arms in the scene for one to three. After a scripted turn, a fight or a key they come as before, one picture later.
- **The aim** (`aimback.h`, on now): walked to from the soldier's own weapon, the first picture of play. New here: on something that moves (a train's roof, a ride with his
  own gun) the slot is walked to as well and handed to the search's own checks, once for each soldier, scene and thing he's on, if the camera's pitch is the slot's (7
  degrees); let go within a second if the camera doesn't follow it. Both angles exactly 0 is a soldier just made only in his first 1.5 s, or with the camera elsewhere.
  A jump of the look within 0.4 s of another weapon in his hands, back to what that weapon's slot had, is put back to the hand; any other jump then is a scene's turn as ever (`SwitchJump`).
- **A gun on its way.** The game draws the gun 0.33 s after some scenes (Comrades' rides). Yours, empty, till then: 1.5 s and 30 pictures at most, never for a gun the hands don't
  hold themselves.
- **A gun waits a picture** for its hands (`handswait`) only within 2 s of play's return, or while it's away. A switch of guns in play is drawn at once, as before; `handswait 1`, its own
  line, makes every one wait.
- **A fight's end.** Its prompts keep the hands frozen for 6 s after the last one (`qte::kFightGap`). Over sooner: two pictures with its camera gone, no key awaited, no turn, the gun drawn
  (`input::QteFightHolds`). The grips come back with the hands, but one still squeezed by the mash is the fight's till it's let go, and no let-go in what's left of the 6 s drops the gun
  (`input::QteFightOver`). A fight that never had a scripted camera, or no gun after it, waits out its 6 s as before.
- **A death** is told by his health (`god::PlayerDead`): what follows is "a death", not "a load", till the next soldier stands there.
- **The line.** "Back in play: a scene (3rd this run): the aim after 0 ms, the right hand after 14 ms, the left after 14 ms, both eyes right from picture 1; ..." once after each,
  and a tally every ten. `tools/backinplay.py` reads them; a log without them it rebuilds.

## Waits left, by name

| wait | where | why |
|---|---|---|
| 1 picture (14 ms) | the first picture after a scene: no hands, no gun | known only once drawn |
| 1 more | empty hands, bare arms after a scripted turn, a fight or a key | nothing would tell a cut from the end there |
| 6 s at most | a fight with no scripted camera, or no gun drawn after it | the next prompt may still come |
| 150 ms | `aimback::kQuiet`, a scripted turn with no camera | the game writes the look at its own ticks: quiet for four or five of them is the turn's end |
| 300 ms at most | `aimback::kYoungCamera`, after a load | the new soldier's camera still the old one's |
| 3 s at most | `aimback::kWaitMost` | nothing in his hands yet |
| about 0.4 s | a gun never held before in this run, its grip learned | the gun's own hold is read from its first pictures |
| 3 pictures | `scenestart` kCalm, only with the eye out of its place | the arms' space still the scene's |

## The arms in a scene

The owner, 2026-12-22: "there's arms floating in like most of the levels". `hoverout` told them by where the camera is, and took the scene's own hands away (his hand at the
dying man's collar at the archway): off now. Told by the hands instead, from the recordings of the guns' reloads (`build\survey`):

| pose | how it's told | in the recordings |
|---|---|---|
| at rest: nothing animates them, both out to the sides | a bone of the left arm and one of the right moved by one and the same matrix (1 mm, 0.01) | the AT4's take from 453 to 719 ms, no gun up (200 draws, 40 of its 1876 of the gloves); none in the nine others the test plays |
| a gun's hold with no gun drawn | ten fingertips in their own palms (12 mm), one palm on the other (25 mm, 8 degrees), against the 28 guns' holds as they're carried (`tools/hangrests.py`) | three quarters of each gun's pictures (carried, before and after its reload) within the limit; the last scene of Semper Fidelis, his own hands at work: never nearer than 13 times it |

| off the flat game's screen | every fingertip, both palms and forearms past the edge of the game's own picture (55 degrees high, 16 to 9) by a fifth, and not in it within 7 pictures as they move | the owner's hanging hand: 44 degrees below the middle, 42 to the right |

The third is the owner's own hand ("I could see my hand hover ... it's like it has another gun"): in the gas mask's scene, 5.3 to 7.8 s after its camera came, his open left hand
hangs at the lower right for 2.5 s till the gun is drawn into it. No recording and no flat player ever sees it: the flat game's picture ends 27.5 degrees below its middle. For every
other level the same: look for it in the headset's whole picture, in the lower third, inside the scenes.

Left out: his arms, all passes and both eyes (at rest his body too; else his chest and legs stay as the scene has them, on the bare arms' levels as well: `hangarmsrun::BareListOf`), from
3 pictures in the pose on (24 in a camera's first 36: he may be putting his gun away), back at once past twice the
limit, and in the very picture in which hands at rest are moved. A pose that comes back is waited for 12 pictures, then 36, then never in that camera's run; off the screen
6, 12, 24, then 36 each time. In the picture his gun comes in he's drawn with it if its draw is before his arms'. Never with his gun drawn, another thing in his hand, a key awaited, or a fight. One line in the log for each scene:
"Scene arms: a scene of 21.6 s, 1540 pictures: his arms sent in 1540, a gun drawn in 0, ... nearest a gun's hold 0.3 times its limit (ASVal), ... left out of 210 pictures".
"scenearms 3" says the same and leaves nothing out. A key counts as awaited by `input::QteKeyAwaited` (`QteKeyInPlay` is never true in a scene).

A scene drawn without the head's turn (no camera of the mod's in it) is judged too, on foot only and by the first two poses alone: there's no camera of its to be off the screen of.

**Why not your tracked hands in their place.** Where the scene's arms hang, nothing is put instead. The scene's body, chest and legs go on under the scripted camera, and hands of yours would
start from shoulders that aren't there; and the pose lasts from 40 ms to 2.5 s, so they'd come and go inside a scene. Your hands in the game's own scenes are the game's by the standing rule. If the owner
wants them there, that's a new piece of work, not a word.

**Arms in both eyes during prompts** rest on `LockBody` as in any scene: of the 153 fight prompts in the logs all came inside a scripted moment (a reviewer's count, not repeated here).
There's no test of this lane's for it.

Not told: a hand that floats within the flat game's own picture for another reason, such as an open one moving slowly with nothing in it, or one arm of the two. The line's numbers say which: neither at rest nor near
a hold. An arm drawn cut off at the shoulder is the sleeves' (`dimasleeve`), the body before the eyes `dimabody`'s.

## Not used

- `firsthold` (grips learned ahead from a file): never run in the game, so off; it would take the 0.4 s of a gun's first hold away.
- `hoverout`: off, see above; its code is there, and "sceneends 0" puts it back on, as it was.

## Not done, not proven

- **In the game: three ends of one scene, by the log's lines alone** (above). No picture of an end with these rules has been looked at, and what came after 3d0e7dce (empty hands and bare arms
  from picture 1, the bare arms' own way of being left out, the grips after a fight, a death's name, unturned scenes, the weapon change) has never run in it. What's held is by the tests: a simulator of the pictures (`sceneendstest`), the recordings
  of the guns' reloads (`hangarmstest`), the aim's search (`aimbacktest`).
- The simulator takes the aim as back at once; how soon it really is, is the walk's: `aimbacktest` b5 has the owner's own ends of 2026-12-17.
- Hands that ease in after a scene, instead of standing there at once: not started.
- The body's pictures turned as the scene's last one was, instead of left out: see Flat.
- A gun's first hold of a run (about 0.4 s): see the table.

## The second picture's black arm, in the left eye alone (2026-12-22, Semper Fidelis with the bare arms)

Seen in the day's second sitting (07:26 to 07:51, build 46): after six of six scenes he came out of with a gun in his hands the second picture had a black, unlit arm, or torn black pieces of his
whole body, in the left eye, for one picture; the right eye clean, the third picture right; after three scenes with bare hands nothing. It is a hole, not an arm: his body has depth-only copies
(26346 or 23664 indices, the one hand's 7815, the chain's 3492), drawn before any colour of a picture. They were left out "while the arms were moved in the last 250 ms", which nothing had yet
been in the first picture after the scene, so the left eye's depth pass had them, where the game holds him or thrown out in front with the gun (DrawHeldPart), and by the colour passes the arms were
moved and his body's colour left out: the world behind the depth isn't drawn, black. The right eye came after. Now they go wherever the arms are the mod's to move in this picture
(skin.cpp HideBareDepth), and in play's first two pictures nothing of him is taken along with a gun's moves (FlatAfterScene asked before them). Seen in the game the same day (build 47, 08:10 to 08:17): the
second picture clean in the left eye after five ends of five, worn, the gun in hand (the grapple, the hanging, the roof's blow three times).

## The first picture's black shoulders, in both eyes (2026-12-22 08:10:02, Comrades' metro fight)

Seen once (day-2's rest, build 47, the headset asleep): the first picture after the fight had his shoulders and upper arms as a black hole over the lowest fifth of both eyes, for one picture; the
second right. Not after the lift's two ends (the wedge there is the gas mask's nose, in every picture). That first picture is play's (its camera the player's), drawn before Present knew the scene
was over, so it is one of the flat ones: his arms and body left out of it. But "scenearms" was asked first, and its last picture's word (his arms hang there doing nothing: left out) still
stood: from each of his draws it takes the arms' bones and sends the rest, so the body's depth pass went out with his shoulders in it, while his chest's colour (one bone, no arm's) was left to the
next question and went for being flat. The log's own count shows it: 852 draws left out is 71 pictures of 12, and the scene had 70. Now the flat pictures are asked first, so such a picture has nothing
of him. (The first repair of this morning, b941bedb, took the cause for the reach of 5 m by which a draw is known for the player's own: it wasn't, he was within it; what it changed stays: his draws
known by their keys however far a scene took him, a gun's depth pass by its key.) Not yet seen in the game.

## The first picture after the van's push, flat (2026-12-22 08:30:53, Uprising)

Both sleeves and the rifle in the game's own hold, at the same place in both eyes while the houses behind stood apart, for one picture (build 47, worn). The flat pictures are left out unless a
quick-time event's key is awaited, whose arms are the scene's; and the word asked, `input::QteKeyAwaited`, says yes for play's own Fire too: the parking lot watches for his shot all through the push and
after it. `input::QteOwnKeyAwaited` is an event's own keys alone (a fight's prompt, or `qtewatch.h`'s `proper`), and `FlatAfterScene` asks that one. "scenearms" still hears the old word, so in that push his
arms are never left out: not looked at. The same stood to be expected wherever a level watches for his shot while a scene plays (`qte-grips.md`, section 2, has the list). Not yet seen in the game.

## Neither hands nor knife after a load, till the first step (2026-12-22, Comrades' deck)

He dies with the knife up; from one checkpoint of four the game then gives the new soldier with the knife his weapon but draws neither it nor the hand on it till he moves: 17, 24 and 49 s with no hands at all
(08:52:14, 08:56:07, 08:58:15). Both gates waited for the knife's first draw, against hands that come while an old weapon is still going down; a new soldier has nothing going down. `sceneends::KnifeDue`: with the
knife the game's weapon and neither it nor any gun drawn since this soldier's first picture the hands are the player's own, with no limit of time, till its first draw; then all is as ever. The knife itself still
comes only with the game's first draw of it. Tests: sceneendstest g3, emptyhandstest E9. Not yet seen in the game.
