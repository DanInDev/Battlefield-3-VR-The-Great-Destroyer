# The aim and the view right again the instant a scene ends (weapon.txt "aimback 1")

Pipeline items 31 (the aim's part) and 84. On by default since 2026-12-22 (five of five scene ends in the running game: the aim back 16 to 47 ms after the scene; its start, TakeOver with a scene, replayed offline only): `kOnByDefault` in `src/aimback.h` is the one place. `aimback 0` is the search as before,
`aimback 2` a test (the search as before, the walk below only compared with each find).

## What was wrong

- The look angles were found by a search (a walk through memory, a nudge proved on the game's camera). Every scene, load and new soldier lost them.
  Over the logs of 2026-12: found again 311 times after a scripted camera, 1.3 s at the middle, 4.3 s at the ninth of ten, 59.5 s at the worst; 148 more
  scenes began before they were.
- `lookresume` (the address kept through the scene) hardly ever answered: a load gives another soldier; a scene leaves the slot's pitch exactly 0 ("a zero in
  the slot"); the gun in hand is another one; the hand already points along the view, so there is nothing to prove by.
- After a scripted turn the head aimed only once the game had left the look alone for 1.5 s, and with a gun in hand the address was then thrown away.
- Meanwhile: mouse aim, and the walk by the game's own facing (walk-gap.md).
- Pictures turned from the game camera's own yaw. A scene's end is known one picture late, so that picture took the scene's straight ahead out of the
  player's camera; and a frame in which mouse aim had no fresh weapon camera left its picture to the game's camera. Item 84's second (10:56:04.7 to 05.4
  on 2026-12-17): "1 of the last second's 46 pictures ... (2 hand-overs)", the game's camera turning by 15.3 degrees in 9 pictures around it.

The older lanes (instantlook, snappylook, firstdraw of 12-03) are in the base already; nothing of theirs was left out.

## Where the look lies

From bf3.exe's own code, the same steps in both builds (tools/aimbacktest.cpp b4 looks each up in the two images):

| from | at | |
|---|---|---|
| client soldier | +0x35C | its weapons component; +0xB8 of it is the soldier again |
| component | +0xBC, +0xC0 | the weapons: begin and end of a list of pointers, some empty |
| component | +0xD4 (or +0xD8 with bit 4 of the byte at +0xD) | an object whose word at +4 is the number of the weapon in hand |
| component | +0x390 | who has the look: 0 the player, 1 turned toward a transform (+0x350), 2 set to it at each tick |
| weapon | +0x144 | its aiming simulation (the class the game calls ClientSoldierAimingSimulation) |
| simulation | +0, +4, +8 | its data; a word pointing at the soldier's pointer; **the look slot** |
| slot | +0 | the data's word at +0x10 |
| slot | +4 | what the look is relative to, when that object's word at +0x20 isn't 0 (a vehicle) |
| slot | +0xC, +0x18 | yaw, pitch |

At each tick the held weapon's simulation reads its slot, then every other weapon's is made a copy of it. That is the "row of slots" the search finds. The mod's
code before this proved the slot by nudging it; here every link is checked at each frame instead, which works with the pitch at 0, with any gun, for a new
soldier, and with the camera anywhere.

## What it does

`aim.cpp` walks there each frame of play (about 30 guarded reads with four guns; one atomic read with the word off) and writes the held weapon's slot and
the others, as before. No search is started. Rules, all in `src/aimback.h`:

- **A scene's end**: the first frame of play writes the look, from the picture's body, so nothing moves.
- **A new soldier while the look went on** (a load): written once the game's camera agrees with his slot (0.3 s at most), from his own facing; for his first
  1.5 s a turn of the game's is his facing, not put back.
- **No weapon in hand yet**: waited for up to 3 s with mouse aim, no search; then the search.
- **On a vehicle** (the look relative to it), a weapon without aiming, a link that doesn't point back: refused with one line, the search as before.
- **A scripted turn**: over 150 ms after its last move where the walk saw the game take the look in it (+0x390 not 0, up to 0.5 s before the turn is noticed) and
  give it back (0). 1.5 s as before in a turn made without that word (a pause between two of its moves can't be told from its end there), while the game still has
  the look, and while a fist fight runs. The address is kept.
- **Not believed**: the look written 2 s (4 with the AT4) with the game's camera more than 20 degrees off it. One line, and the search until the next scene.
- **The view** (`LookHold`): a frame of play that writes no look keeps the picture's body and the stick's turn, for a second at most.
- **The view at a scene's end** (`SceneEnd`, camera.cpp): the player's camera's first pictures are shown where the scene was. A real cut (more than 1.5 m or
  60 degrees) is shown as the game makes it. One long frame there (to 1 s, no more than 3 builds back) is no cut. In any vehicle's seat nothing is held (`LookHold`
  neither): no look may be written there to take the view on from, and what was held then stayed in the picture.
- **The game taking the look over** (`TakeOver`, camera.cpp): a scripted turn, or a scene that begins straight from play OR a moment after such a turn, is gone over to
  from what the last picture showed (0.4 s, a scene 0.6 s), the camera's own turn toward the picture taken off what is left. The turn's pictures have the hand's yaw taken out, the scene's the head's: the gun's angle off the look
  came in one picture between them.
- **The walk**: with the look written from the first frame, the walk's line is the head's from that frame (walkturn.h).

## Lying down (`pronelimit 0/1`, on without a line; `src/pronelimit.h`, tools/pronelimittest.cpp)

A lying soldier's view turns freely some 30 to 40 degrees either way of his body, his body after it at about 120 degrees a second (118 to 127 in the logs of 2026-12-22);
the stick turns 248. Turned further, each of the game's ticks puts the look yaw back behind the one written, 10 to 35 degrees within 0.1 s. That passed for a scripted moment
(17:51:37, 22:32:54, 22:35:26 that day, the only three of 22 without a scene, all lying, `the look is the player's` by +0x390 in all three), and with nothing written his own stick,
turning the game by its mouse, began the 1.5 s of quiet anew each time: 8.8 s without hands, aim and sprint.

- Lying (and 0.6 s after) with +0x390 at 0, a yaw put back is the body's limit: never a jump for `JudgeJump`, the look written on. Where +0x390 isn't read, only one put back the way he
  came from. With +0x390 not 0, or up to 0.5 s after, a scene's as before.
- The stick's turn slows as the body falls behind (whole to 10 degrees, none past 40), so the look never runs half a turn ahead of him. A snap's (VR SETTINGS) goes whole or not at all.
- Where the body doesn't turn at all for two ticks (something beside him: not seen in the logs, whose three bodies all turned), the stick turns no further that way and what it turned past
  him is given back (90% in 0.18 s; 2 degrees kept while it's held that way), so gun, picture and rounds agree again. Pushed at the same place again it's known at the first tick. The
  hand's own turn past him is left: the gun points where he can't turn, and the rounds go where the game faces.
- The walk goes by where the game faces: its last tick's yaw and the body's step on to the next.
- In a scripted moment his own stick's moves of the look (by the game's mouse) don't begin the quiet anew once the game has let go of the look (+0x390 at 0 for 0.1 s): the head aims
  0.25 s after that, his stick held or not. In a fist fight as before.
- The look walked to is still doubted while the body is behind it (`aimback.h`): the camera against where the game faces, and the pitch written.
- In a scripted moment on foot the walk goes by the game's own facing where that is over 2 degrees off the yaw the picture holds. (In the logs the two were the same: the picture
  and the walk went together in those 8.8 s, as far as they tell; what was gone were the hands, the aim, the sprint, and the view had swung 35 degrees back.)

Not known offline: whether the game walks him by the look as put back or as written in the tick. The first is taken. The log's `Walk: from the moment the game held his turn ...`
line says how far off he really went.

## Log lines

- `Aim: lying down, the game holds the look 12.3 degrees behind the one written: his body's own limit, no scripted moment (...)`, then `... the body has caught up with the look after
  0.45 s, 24.0 degrees behind at the most`, or (held) `the look back where his body stopped after ...`, `his body not turning for 1.5 s, held by something beside him ...`, or `the lying body's limit over after ..., not caught up: <why>`
- `Walk: from the moment the game held his turn to 4 s after it he walked 5.2 m, 1.4 degrees off where the head and the stick pointed on average (...)`
- `Aim: the game turned the look yaw itself by ... degrees (a scripted moment): ...` ends with `(by the weapon's own word too)` or `(not by the weapon's own word)`

- `Aim: the look walked to from the soldier's own weapon 0 ms after the scene: at E7348C8C, 4 other slots written with it (weapon 1 of his list; yaw ..., pitch ...), nothing searched (aimback 1)`
- `Aim: the look not walked to from the soldier's own weapon (<why>): searched for as before (aimback 1)`
- `Aim: the look walked to at ... written 2.0 s with the weapon camera off it (...): not believed, searched for as before till the next scene or soldier (aimback 1)`
- `View: the player's camera back after a scene, 24.8 degrees and 0.03 m from it: the picture held where the scene was shown (aimback 1)` (or `a cut, ...`, `too long after its last picture, ...`, `in a vehicle's seat, ...`)
- `Aim: test: the walk gives the look at ... (weapon 1 of his list, at ...; 3 others; the game's hold 0), the search found ...: the same (aimback 2)`; or `weapon 0's, a
  copy of it (weapon 1 now in hand)`, or `NOT one of the walk's`
- `Aim: the walk to the look takes 3.1 us a frame (the most 20.4) over 1000 frames, 4 weapons' slots (aimback 1)`, once a launch and an hour of play apart

## In the game

Run once, 2026-12-21 22:06 to 22:08, Comrades' garage (the pretend headset): the look walked to 0 ms after the soldier was first seen, 3 other slots; the game's camera
0.28 degrees from the look written on average over 290 lines, and 0.0 off after a turn of 40 degrees there and back. With `aimback 2` 6 lines: 3 the same address, 3
another weapon's copy, none of anything else.

22:41 the same evening, a checkpoint's load: the soldier there at 22:41:14.804, the look walked to at .808 with his own facing (5.1290, the game's camera -1.1542: the same
yaw). And the switches of 22:06: the walk on the new gun's slot at once, the search on the old one's copy for 2.0 s more (22:06:36.843 to 38.893).

2026-12-22 00:15 to 00:25, Vladimir's death from the garage's side, once with the word and once without (bf3vr_1222_k2leftflick_a_aimback1.log, _b_aimback0.log):
- The scene's end: with it the picture held at -85.20 from the scene's last frame on (the camera 1.5 degrees and 8 cm off), the look walked to 31 ms after; without it 2.4 s.
- The walk costs 3.5 to 4.6 us a frame.
- A fault with the word ON, fixed since (`TakeOver`): as the game took the look over (00:15:11.757) the picture went from 129.69 to 140.04 at once, the camera's own turn 3.3 of
  it. Now the camera's turns show at once and what it was off goes in over 0.4 s, on into a scene that begins meanwhile. Replayed offline (b11), not yet seen in the game.
- Not touched, the same with and without the word: in the scene, as he's knocked round looking 65 degrees down (00:24:59.44 to .66), the level yaw (`viewturn::MakeLevel`) falls 23
  degrees behind the camera and makes it up within 0.1 s as the pitch comes back under 60: up to 13 degrees in one picture more than the camera's own turn, to the left.
- Item 84 is this scene's START, not the end of the scripted moment two minutes before it as first thought (the main session's reading of the owner's recording: the explosion
  3.87 s after the jump, 3.87 to 3.96 s after the scripted camera's first picture). The scene comes straight from play, its camera begun where the gun points: 27 degrees left of
  where he looked, then turned to its own way in 0.45 s. In the runs, the gun along the look, 4.65 (word on) and 4.13 (off). `TakeOver` now takes a scene's start too, over
  0.6 s (b12: the run's own pictures and the owner's size). Not yet seen in the game.
- The log was flooded through the game's own reloads ("isn't one any more: not written", three lines a frame): the walk took the other weapons' slots looser than the write does.
  Now only those of the write's shape are kept.
- C+0x390 in a scene: 2 from 0.25 s before the scripted camera's first picture to 23 to 29 ms before the player's camera is back; 0 in play; 1 never seen.

2026-12-22 01:51 and 02:02, that scene's start with the gun 25 degrees off the look, each way (bf3vr_1222_k4leftflick2_end.log): `View: the game takes the look over with
a scene, its camera -21.1 degrees off the view: gone over to it in 0.6 s`, the picture at -121.01 before and -120.82 after, the camera's own turn 0.19 of it; the other
way 23.4 off. The jump is gone there. No line of the log's flood in that run.

But with the gun LEFT of the look (02:02:46.088, the owner's side) a swing was left: the scene's camera begins 23.4 degrees left of the view and turns 20 toward it by itself in
0.45 s; shown at once with the 23.4 going in on top, the picture went 8.9 degrees right and then 12.0 back left. Now the camera's own turn TOWARD where the picture still
stands is taken off what is left of the way to it (the main session's reader's line, with b14: those pictures); a turn away from it shows at once as before. Replayed: 0.0
right. Not yet seen in the game.

A scene that begins a moment AFTER a scripted turn (b11 with the gun 25 degrees off: 25 degrees in one picture with the word off, 24.7 with it before, 0.7 at most now) is replayed offline only. In the
logs of 2026-12-17 such a turn comes 0.00 to 0.15 s before 13 of the 67 scenes.

Still to see: that, a scripted turn with no scene after it (its last line says whether the game had the look meanwhile), a gun switch after a scene, a fist fight, a
scene that ends in a vehicle.

With `aimback 1` the words `aimslots` and `lookresume` change nothing on foot: put `aimback 0` beside them to test them.
