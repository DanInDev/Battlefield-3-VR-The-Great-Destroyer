# A solid world: guns and hands stop at walls, shots round corners (weapon.txt `solidgun`, `solidhands`, `cornershots`)

The owner, 2026-11-05, on the survey of what the mod still lacks. The gun stopping at walls and resting on cover: "CERTIFIED YES". Hands stopping on walls and
cars: "CERTIFIED YES but make sure it doesn't get stuck on any walls objects or cars while the player is moving either", because that is "VERY VERY ANNOYING".
And shooting round corners. On 2026-12-21 he widened it: "so that it doesn't look like the gun or hands sinking into a wall, floor, character models, or even desks,
cars, all of it pretty much"; and in the night after: "does the collision now work for every single level especially when I'm prone?", "make sure that hand collision
thing works on the floor too, not just walls".

**Status on 2026-12-22:** built and tested offline (`solidtest`, 181 checks, six of them on the game's own cars). **In the game one gun has been held off one wall** (two still pictures, nobody in the headset: section 6). The floors, the desks, the soldiers,
the hands and the shot's way past the aim's limit have **not run in the game at all**. What `solidgun` and `solidhands` are without a line is one constant each in `src/solid.h` (`kGunByDefault`, `kHandsByDefault`): **off on lane-solid-1221, on in the joined builds since 2026-12-22** (lane allsolid's
9cac610; the owner asked for them by name). So a build of this lane alone is tried with `solidgun 1` and `solidhands 1` written out. A word's 0 takes each off, live. The rest is off in both. With both 0 nothing is asked, nothing is moved and nothing is written.
**Before a build with them on leaves the test PC, the four checks at the head of section 6 have to pass; if one fails, the two constants go back to false.**

## 1. The hard rule, and why the code can't break it

Only what is DRAWN is moved: never the soldier, never an input, never a tracked hand. Drawn = real + push, and the push is worked out afresh each frame from
where the gun or the hand really is and the newest answer of the game's own rays. **No drawn place is ever carried from one frame to the next**, so there is
nothing that could lag, drag or get stuck:

- The frame the real gun or hand is out of the wall, it is drawn where it is, to the bit.
- While the soldier moves (walks, turns with the stick, crouches, is carried), nothing holds a free hand at all. **The gun is held then too since 2026-12-23 (section 11, `solidwalk`)**; what this section
  says of the gun is how it is with `solidwalk 0`.
- **What it went into holds it however hard it's pushed: no limit by depth (the owner's rule of 2026-12-22, section 10).** The old limits (the gun 22 cm in all and 10 cm
  sideways, a hand 10 cm, on a top twice that) are left for what it didn't go into through its face: an edge the barrel only crosses, a face met by the arm's line alone.
  Past those it lets go the same frame, and holds again only once the real one has been out.
- **The one exception is the floor he's on** (section 2, `solidfloor`): it carries the gun and the hands however deep, and while he moves. It only ever lifts straight up,
  so there is nothing to catch on: his way over the ground is never touched. It too is worked out afresh each frame.
- A wall counts only where the newest ray found it, and only while the barrel or the arm of this very frame goes through it. No wall is remembered, so there is
  none on a doorway's air, past a wall's end, over a low wall or in a window.

The only things kept: whether a contact has let go (a latch), how far one is eased in after that (a tenth of a second, so it doesn't pop back), and the rays'
answers for a tenth of a second at the most.

"Moving" is told by the room's own way into the world at the player's head: more than 2 cm or 2 degrees in 70 ms, at once; solid again after a quarter second
without. It is **not** told by the game's eye from frame to frame: that eye moves only at the game's 30 ticks a second and stands 7.7 cm ahead of the soldier
along the look, so swinging the gun with the soldier standing would have counted as walking (`solidtest` M1: 0.6 m/s at 100 degrees a second).

## 2. What is done

| Word | What it does | Default |
|---|---|---|
| `solidgun 1 [most] [rest]` | The gun stops at walls and lies on floors, desks and cover; its shots never start on the far side of a wall. `most`: metres (0.22). `rest`: the lift onto a desk or cover (0.10, 0.06 with an eye at the sights; 0 none) | off here, **on** joined |
| `solidhands 1 [most]` | The free hands stop on walls, floors, desks and parked cars. A wall holds a hand that went in through its face to 0.50, as deep as an arm goes (section 9); a top 0.25, twice that once it lies there; a hand that came some other way 0.10. (A flat hand that slides has its own hold in place of this one: palm-slide.md) | off here, **on** joined |
| `solidfloor 0/1` | With either of those: the floor he's on carries them however deep, lying and crawling too. 0: a floor as any other top | 1 |
| `solidsoldiers 0/1/2` | With either of those: soldiers who stand stop them (1), bodies on the ground too (2), nobody (0) | 1 |
| `cornershots 1` | The gun reached round a corner: its shots start at it, with a hip shot's scatter when it's blind | off |
| `solidlog 1` | The rays, their cost and what they hit, tallied once a second. Alone it moves nothing | off |
| `cornertest right up [all] [speed or both]` | A test: the shot's way in the gun's own data turned so many degrees off the aim; `speed`: its speed's two sideways numbers instead; `both` | off |

**The gun** (`solid.h` StepGun). A ray from the trigger hand along the barrel to a little past the muzzle, and as far as the muzzle moves in three frames (an answer is one
to three frames late). Met squarely, the gun comes back along its own barrel, so the sights stay on their line and the shot goes where it did; met at a slant, it
goes out along the wall; between the two, a smooth blend. It is never turned: the aim is always as the hands have it. It never comes nearer an eye that looks
along the sights than 3 cm. Judged by where the hands really hold it: every reload, the slap, the grips, the holsters.

**It stands aside** (drawn exactly where the hands hold it): while moving; a hand at work within 25 cm of the gun, a magazine, round or grenade in it, the
charging handle, the game's own reload (all of the reloads go by where the hands hold the gun); scenes, quick-time events, vehicles, mounted guns; the gun lying,
flying into a hand or changing; no fresh answer.

**A hand with nothing to do beside it goes with it** (`solidhold.h`, 2026-12-22; before, any free hand within 25 cm put the gun back into the wall, and so did taking the support hand off it). A seated player's other hand rests by the rifle most of the time. Within
25 cm it is drawn moved by the gun's own push, from 25 to 35 cm by less and less of it, and on or easing onto the gun by just what the gun has. So the two stand to each other as the real ones do, and what it takes hold of next is where it's seen. That hand may be
drawn no further off the real one than a hand may (10 cm, its own wall's push counted in): where the gun would take it further, the gun is let go of, and held again once it's 2 cm less or the hand is away.

**Whose hand is on it** is the grasp's own word: the one on the pistol grip, else the one that holds it by its handguard alone, else nobody (the knife's and the empty hands' frames, though the game still has a gun placed there). Until 2026-12-22 the right hand was taken
for the one on the grip whenever the left wasn't: a knife, a grenade or a magazine in it went through every wall, and with the gun hanging from the left hand on its handguard the free right one counted as on it.

**Desks, crates, sills, cover**. Four rays straight down, only while calm: under the handguard, and through the middle of three parts of the gun's hull (its muzzle's end, the stretch with
its magazine, its stock). A level top that any point of those is in lifts the gun straight up by just that much. It is looks only: nothing is steadier for it.

**The floor he's on** (StepFloor). Which one that is, the game's own ray says straight down from his eye; anything within 35 cm of that floor's plane counts as it (a kerb, a step, a slope's rise). Lying, his eye is 30 cm over the
ground, and in his chair his real hands are 10 to 60 cm under it for minutes on end. So there everything drawn in the hands goes straight up onto it, never let go of:

- The gun by its deepest point, a hand by its glove's; turned by nothing, so the aim is as he points it, and the shot starts at the drawn muzzle.
- A hand within 15 cm of the gun, or on it, goes up exactly as the gun does, and the gun as far as that hand needs: a reload fits as the real hands have it. From 20 to 35 cm that comes on smoothly. (25, 35 and 50 till 2026-12-22: in the game, lying, the left hand gone down 40 cm under the road for a magazine took the rifle in the still right hand up before the eyes with it.)
- What a hand holds goes up with it: a magazine, a round, a grenade, the knife, a launcher's case, the mortar, the pistol. (By the glove's own depth: a long magazine may still reach a little into the ground.)
- Only the picture is lifted, last of all, in what goes to the draws. The reloads, the grasp, the holsters, the knife's strike and what's let go of read where the hands really are.
- With an eye at the sights the gun stays with the eye, its magazine up to 10 cm in the ground.
- A gun the solid world has no shape for isn't lifted, nor the hands on it.
- A kerb is a quick rise (2.5 m/s), a bump's slope is believed over a tenth of a second, and without an answer what's known of the floor holds for a second: so it doesn't flicker.
- A floor the rays don't see (Swordbreaker's overpass, `stood.h`): lying, it's taken to be 30 cm under his eye.

**Soldiers**. One more ray for the gun and one for each free hand, only a few centimetres longer than they are and only while calm, find soldiers; a soldier who stands stops them as a parked car does (the same
"seen twice in the same place"). The player's own soldier is passed by, and while the mod doesn't know which one that is nobody counts. Never for the knife's hand, a takedown, a scene.

**The hands** (StepHand). A ray from the shoulder through the palm to just past the furthest finger, and one to where the hand is going. The deepest of the glove's 29
spheres (`collide.cpp`'s) goes out along the wall, the desk or the bonnet, so the hand slides along it. No push takes a wrist past 55 cm from
its shoulder. Only the player's own tracked hand, on nothing and working nothing.

**With something in it** (a magazine, a round, a shell, a rocket, a grenade, the knife) a hand stops at walls, desks and cars alike, by the glove's own depth, and what it holds goes with it: in what goes to the draws
alone, so the reload, the throw and the knife's strike read where the hand really is. But not where that thing meets another (HoldShare): within 25 cm of the gun, or of the other hand, it's drawn where it really is, and
from 35 to 25 cm the push goes smoothly. No soldier ever stops the knife. The blade, or a long magazine, may still reach into the wall past the glove.

A hand held by a face has a ray of its own straight at that face, wherever it goes along it; and a slow one, one along its fingers. (Before 2026-12-22, 02:30, only the ray from the shoulder was left once a hand stood
still. With the hand low, where a seated player's are, it comes down steeply and met the wall too far under the fingers: the hand sank in. And each ray reaches as far as the glove goes along that ray itself; measured along the arm's, the low hand's ended at its fingertips and saw a wall a
frame or two late.) A top over the shoulder, a car's roof, is judged from where the hand's own ray began.

**Cars.** The rays ask for the shape bullets hit, and that is the car as it's drawn, to the door's edge, not the hull over it that people run into. Read out of the game's files on 2026-12-22 (`tools/carshapes.py`; a Havok pack a car, resource type
0x91043F65: the coarse shape boxes and hulls, the detail one a mesh of triangles):

| car | its detail shape | whole car's size |
|---|---|---|
| `civiliancar_01`, parked | 595 triangles: the body, and **a pane of its own for each window**, the windscreen and the roof's | 1.87 x 3.98 m, 1.46 high |
| `civiliancar_01_open` | 2,147: the same with the doors, one standing open, the seats inside | 2.67 across the open door |
| `civiliancar_01_staticwreck_01`, burnt out | 2,768 in one, its windows holes | 1.81 x 3.93, 1.34 high |
| `civiliancar_02_static` | 1,438 in one | 2.33 x 5.25, 1.59 high |
| `civiliancar_03_nodestruction` | 5,053 in one | 1.88 x 4.72, 1.41 high |
| `iedvan_01` | 1,714 in one | 2.10 x 5.16, 2.32 high |

- **A window**: while its pane is whole a hand stops at the glass; shot out, the pane is gone and the hand goes in. A door that's open is solid itself, and past it the seat is free to reach.
- **Which kind of thing**: these, `luxurycar_01`, the police car and the SUV are model entities with fixed bodies in the game's data: they never move, so they hold from the first answer, as a wall does. What drives is another kind ("moving").
- What moves holds from the second answer in a row whose face hasn't gone anywhere (about 30 ms after the first). Creeping (up to 0.7 m/s) with a hand on its side: the hand stays there as the side slides along; let go of when it draws away; when it comes at
  him the hand is pushed before it up to its limit (10 cm) and then let go of, never dragged on. Driving at him or away: never holds. Driving past close by: `solidtest` V6, at 2, 6 and 15 m/s.
- **No shape at all**: `luxurycar_01_driving`, its body and its wheels: a hand and the gun go through it. Of 69 kinds of car, van and truck in the levels' files 54 have a detail shape, 8 the coarse one alone (backdrops, the jet mission's fuel and radar
  trucks) and 7 none (besides that one: lights, sirens, a backdrop).
- The car he sits in: nothing is asked and nothing held while he's in a seat.

`solidtest` V8 to V13 lay a hand and the gun's muzzle 5 cm into each of the six at every 35 cm of its side, at six heights (he crouches for the low ones: an arm is 0.55 m), and a hand 4 cm into it from above. **A hand was held at 271 of 272 places on
the sides, and nothing of it deeper than 8 mm at 267; from above at 29 of 33; the muzzle was kept out at 246 of 246.** (Of the car with the open door only 4 places on the side: the door stands in the way of the rest.) The others: the edge of a wheel's arch, the burnt-out car's torn door, the foot of a windscreen from above. There a surface ends or turns within a palm's width, and the hand is felt with
one ray through the palm and one from the shoulder, not with a ray a finger. `solidtest cars` says each place. They need the shapes in `build\survey\cars` (`python -I tools\carshapes.py`, four seconds; the game's own data, never in the repository) and are
skipped without.

**The shot's start** (ShotStart, in `skin.cpp`'s ShotStart, so for every gun and launcher that starts its shot at the drawn muzzle): at the muzzle to the bit, unless a wall
is between.

| What the rays say | Where it starts |
|---|---|
| The game's eye sees the muzzle | The muzzle, today's value to the bit |
| The player leaned out: his own head is clear of the soldier's, and sees the muzzle | The muzzle |
| The hand is clear, and the barrel is clear of the hand | The muzzle, and it's blind (a hip shot's scatter with `cornershots`) |
| The hand is clear, the barrel goes through a wall | Back along the barrel, 3 cm before the wall |
| The arm itself is through a wall | 3 cm before the wall between the eye and the muzzle, or the eye itself when that wall is within 13 cm of it |
| Nothing known | The muzzle, as today |

**Past the aim's limit**. More than 30 degrees from the head the game's aim stands at the limit while the drawn gun points on, so a bullet goes 30 degrees off the head, not
where the gun points. The gun's data has a way for each shot (`InitialDirection`, floats 4 to 6 of its ShotConfigData), and the mod can write one that turns the
shot back onto the gun's line (WayOf). **Whether a rifle's bullets follow it isn't known**: it's proven for the AT4's rocket and the underbarrel grenade alone. So
`kCornerWay` in `solid.h` is false, and only `cornertest` writes it. Nothing about the aim's limit itself was touched.

## 3. The numbers

All at the top of `src/solid.h`, each with a line on what it's for. The first two limits can be tried live with the words. What they were chosen from:

- 22 cm: how far a gun comes back from an edge the barrel only crosses; the 10 cm sideways the same for a slant. A wall, whatever goes on 10 cm round where the barrel meets it, has it without any limit.
- 2 cm and 2 degrees in 70 ms: two of the game's ticks. The slowest walk with the stick (0.4 m/s) is seen after two ticks. They hold only if the room lies still to about half of that
  while the soldier stands; `solidlog` prints it.
- 0.1 s for an answer's age: seven frames at 72. A frame that took long (a part of the level loading, a picture being written), up to 5 s, counts for 50 ms of it at the most: what was known just before it holds over it, till the next answers are in. (Only one over 0.15 s did, so a frame of 0.10 to 0.15 s dropped a gun lying on the ground into it.) Moved on by more than 2 cm meanwhile, a wall lets go as ever; put somewhere else, the floor is looked for anew.

## 4. What it costs

One batch of rays a frame, 20 at the most (`ground.cpp` CastFan), on the game's own thread, after the queue of the mod's other rays, and stopped after 0.25 ms. What a batch had no time for is asked first in the next (`fanrules.h`), so no ray goes without an answer for long: before, it was always the last ones, the right hand's. With the gun alone, standing still,
8: the barrel, the same at soldiers, four down, one at his feet, the game's eye to the muzzle; walking 3 (lying 7); up to 4 for a free hand. The four that place a shot round a wall are asked only while
something was between the eye and the muzzle in the last half second. **That's 60 to 100 us a frame by the times below, not measured with these rays yet.** Before the floors and the soldiers, in the game (Comrades' parking deck, the AS Val, the 56 seconds of 2026-12-21's
log with rays in them, 14,590 rays): 6 to 14 us a ray; 36 us a frame on average, a second's own average 20 to 72; six rays a frame in 25 of them, 38 to 52 us then. **The worst single frame took 567 us, and six of the 56
seconds had one over the 0.25 ms**: the limit is looked at between rays, so one slow ray goes over it. 13 rays lost in all. The answers 0.4 to 2 frames old. The free hands' own rays weren't in this build. A second run (22:32, build 394A90AF): 23.6 us a frame on average, 566 the worst, 67.1 frames a second with it and 68.9 without, the processor full of builds.

## 5. How it's built

- `src/solid.h`: all the rules, no call of the game's. `src/solidwords.h`: the words. `tools/solidtest.cpp`: both in a made-up world of boxes, at 60, 72 and 90 frames a second, the answers 1 to 3 frames late.
- `src/solidrun.cpp`: the game side: the words, the gun's muzzle from its hull, the gates, the lines.
- `src/ground.cpp` AskFan and FanBack: the batch of rays. A new batch takes the place of one not cast yet, so none piles up. **A fault in one of its rays counts apart** from the mod's other rays (each still rests all of them 5 s): after three of its own there are no more
  batches this session, the gun and the hands stop at nothing, the log says so once, and the knife's, the feet's and the loose things' rays go on.
- `src/solidhold.h`: whose hand is on the gun, which goes with it, and what each glove is given. `src/fanrules.h`: the batch's order and its faults. Both pure, both in `solidtest` (U1 to U7, X10).
- Hooks: `hands.cpp` SolidGun after the recoil's kick (the unpushed pose is what AsHeld gives), SolidHands before the arms are solved, SolidLift round that and last of all before SetHands (the lift onto the floor); `skin.cpp` one line each in ShotStart, HoldSpread,
  Update, and the reader of weapon.txt; the two bullet writers and `ammo.cpp` StepBullets read a shot's way through Straighten, so a way the mod wrote never looks like another gun's data.

## 6. The runbook (in the game, nobody in the headset first)

**Four checks before any build with the two words on without a line leaves the test PC** (none has been run; steps 5 to 7 below have the how). Fail one, and `kGunByDefault` and `kHandsByDefault` in `src/solid.h` go back to false for that build:

1. **Lying down**, on a flat floor and on a slope: a minute, crawling, turning, the gun up and down. Nothing jumps, nothing shows in the ground, the shots go where the sights are.
2. **A whole reload close by a wall**, standing and lying, of a rifle, a pistol and the shotgun: every step takes as it does with the words 0.
3. **The knife** out of its place, swung at a man beside a wall and put back; and the empty hands at the same wall.
4. **Walking along a wall**, the gun and then a free hand toward it, slow, fast and turning on the stick: the words may show nothing at all while he moves, never a gun that drags, trembles or stays behind.

**Run so far (2026-12-21, 21:38 to 21:45, build 029C9259, before the hands' and the shot's-way hooks):**

- The rays' cost: section 4.
- The room against the world, the pretend headset: in the seconds he stood, 0.0 mm in 70 ms, 3.0 at the most just after a walk (the limit 20), and 0.00 degrees; the seconds he walked were told as moving. Whether its head turned
  meanwhile isn't noted, so step 1's question about a turning head is still open.
- The muzzle at a wall: up to 34 cm in. That's over the 22 cm at which the gun lets go. One place, one gun; how the soldier stood there isn't noted.
- What was hit: the kind "group", materials 12108 and 1160.
- `cornertest`: **not tested**. The word was typed, its line logged, and the holes stayed where straight shots go, but that build didn't write the way yet (its log has no "the shot's way at ... written"). It says
  nothing on whether a rifle's bullets follow it. Since then the log says so when a test writes nothing, and has a line for each round fired in a test with what its gun's data held.

**Run on 2026-12-21, 22:32 to 22:36 (build 394A90AF: the gun at walls, not yet the hands nor the shot's way):**

- `solidgun 1` with the muzzle 3 cm in the garage's wall, that wall 29 degrees off the barrel: in both eyes the whole gun with its hand stands clear of the wall. Measured from the two eyes: 2.1 cm behind the wall's face with 0, 2.5 before it with 1.
- "The gun lets go: moving" the frame he walked back.
- The head turned 35 and 60 degrees each way: the room moved 0.0 mm. Step 1's question is answered for the pretend headset.
- With `solidgun 1` the shots' start stood 11 and 6 cm short of the muzzle at that wall; no shot was fired there.
- The line "stops at a wall" came only as a hold began, so none came for one held already as the word went on. Now it comes once a hold is whole, and again when the word is switched on.

**Still to run:**

1. `solidlog 1` alone, 60 s on foot near walls with a rifle, then 60 s without: frames a second both ways, and the "Solid: in the last second" lines. Stop if a frame's rays take over 0.1 ms on average.
   In the same lines: "most the room moved in 70 ms" standing with the head turning. Over 10 mm or 1 degree, the limits in section 1 have to go up.
2. Walk right up to a wall: "the muzzle N cm in". If that's over 22 cm as a rule, the gun will mostly let go there and show through the wall as it does today.
3. `cornertest 20 0`: a rifle, a plain wall 10 m off, one shot before, one with it, one after. If bullets follow the way, the middle one is about 3.6 m to the right. If nothing moves, the same with `all`. Only a
   yes here lets `kCornerWay` go on. **A shot counts only if its line "Corner: a round fired in the test" has the turned way** (at 20 degrees right: -0.342 0.000 0.940).
   If it's really no, in the same sitting: `cornertest 20 0 speed`, then `cornertest 20 0 both` (that's 40 degrees if the game takes both). `speed` leaves the way alone and sets the two sideways numbers of the
   shot's own speed (InitialSpeed), which the game is known to fly a thrown grenade by; the third, by which the recoil and the faster bullets know a gun, stays as it is. The round's line then ends with the speed it
   had (at 20 degrees right and 580 m/s: -211.1 0.0 580.0). **The third way, the angle the game adds its own spread by (`aim`), isn't built.** What reading the game's stored code gave on 2026-12-22 (addresses of the 1.6 image):
   the sway object's table is at 020A3A68; its update 007096D0 calls the spread's step 00708400, and 006F9730 rolls it anew for a shot (a random angle at +0x15C, a random size up to the spread's own at +0x120, at +0x160), then writes the two
   turns at +0x12C and +0x130 (radians). Table entry +0x60 (00701A00) hands them out as a 4x4 turn, times +0x13C or +0x140; +0x64 does the same for the recoil's two (+0xAC, +0xB0), +0x68 gives the matrix at +0xD0. **All of them are reached through the table alone**, so who
   asks at a shot can't be read from the stored code, nor how to come to the soldier's own object. A breakpoint at 00701A00 in the running game while a shot is fired answers both at once; only then can a word be built that turns there. Nor is there a line with the bullet's own start and
   speed as the game made it: the round's line has what the gun's data held.
4. `solidgun 1`, the muzzle through a thin wall: the marks on the near side only.
5. Films of both eyes with `solidgun 1`: at a wall head on and slanted; walking along it; past a car; a reload at it; the scope at the eye at it; pushing in until it lets go; leaning round a door frame and shooting; the handguard laid on a low wall.
6. With `solidhands 1`: a free hand on a wall, along it, into it, and away; the same on a parked car; walking along a wall with the hand out.
7. **Lying down** (`solidgun 1`, `solidhands 1`, `solidlog 1`), in the garage and on a slope of earth outside, the hands 10 to 60 cm under his eyes: the line "the gun lies on the floor he's on ..., N cm up", both eyes; crawl; turn over a kerb;
   reload there; one hand off, laid on the ground, and back; stand up and lie down. Nothing may jump, and the gun mustn't show in the ground. Then crouched with an arm let down, and on stairs. The same with `solidfloor 0` to compare.
   Also: the gun held off a wall by the right hand, the left resting by it, then on the handguard, then off again: the gun stays where it is, the glove goes with it, nothing jumps. The gun hanging from one hand by its handguard at the same wall, the other hand free. A magazine, a
   grenade and the knife in the RIGHT hand at a wall and a desk.
8. The gun and a hand let down onto a desk, a crate, a bonnet, a sill; along its edge; from under it.
   And one line each for what he named: **sandbags, a shelf, a counter, a container, a cardboard box, a car** (its side, bonnet, roof, a wheel, an open door, in at an open window): a hand laid on it, the gun pushed into it, a magazine let go of
   over it. A car creeping past with a hand on its side; one driving past close by.
9. A hand and the muzzle at a squadmate who stands, who walks; with `solidsoldiers 2` at a body on the ground. How far off the drawn man do they stop? The knife's swing, a takedown and a fight with it on, as without.
10. Then the owner, one word at a time, `solidgun` first.

## 7. Not proven, and the known limits

- **In the game only the gun at one wall has been seen, in two still pictures.** The hands, floors, desks, soldiers and cars haven't run there; what kind a car or a door is, is a question for the runbook.
- Lying, what's drawn is up to half a metre over the real hands. That's asked for, but it's no longer "a little".
- Lying, the forearms end at gloves that lie on the ground, and their elbows may still be drawn under it.
- A thing let go of falls from where the real hand is, so lying it begins under the ground, and landing's own rule for a start under the floor puts it onto it. `solidrun::Lift(which)` gives how far over it the hand is drawn; nobody asks it yet.
- A mortar carried in both hands, and what's at a gun the solid world has no shape for, are stopped at no wall. A thing thrown leaves from where the hand really is, up to 10 cm further on than it's drawn.
- A soldier's shape in the game may be fatter than the man that's drawn: a hand would stop short of him, and let go 10 cm further. Not measured.
- The gun laid from above on a body isn't lifted by it, only stopped along its barrel.
- The train's bare right hand is lifted onto a floor, but stops at no wall.
- Hard up against a wall the muzzle was 34 cm in the one time it was read: there the gun lets go and shows through the wall as today. Its shot is meant to start on the near side all the same (not seen in the game yet).
- When an edge lets the gun go it goes back to the hand in one frame, by up to 22 cm; from deeper in a wall (his first step, a reload) over 0.10 s.
- A hand that takes something up (a magazine) within 25 cm of a gun held off a wall puts the gun back in the hands' place at once. One with nothing in it goes with the gun, up to 10 cm; deeper in the wall than that the gun is let go of while it's by.
- The shelves, sandbags and the rest in `solidtest`'s rows K, and the cars of V1 to V7, are boxes of about the size of such things. V8 to V13 are the game's own cars, but its own ray isn't: whether the game's cast meets a triangle from behind, a pane, a
  mirror as the test's does, only the game can say. None of these rows has been seen there.
- Walls are the game's own collision shapes, coarser than what's drawn: the gun or the hand may stop a few centimetres off, or in, what's seen. Water and what the game doesn't name are never solid.
- A car driving at the gun doesn't stop it; one passing alongside counts while its side is there.
- On a train, a lift or a boat the room moves all the time: only its floor holds anything.
- The handguard's underside is read from the gun's shape file; without one it's put 3.6 cm under the bore. The grenade launcher under the M416 isn't in that shape and may sink into cover.
- Squadmates with the same gun may fire from the same data the start (and a way) is written in, as they do today with the start.
- `cornertest`'s way is put back within three frames of the last write; a level unloaded in between takes its data with it.

## 8. What is solid, by kind of prop

A thing in the game's data has a coarse shape (soldiers and things run into it), a detail one (bullets meet it), both or none. The solid world's rays ask for the detail one. What the game's own code does with that question, read in the
running game's image on 2026-12-22 and **not yet proved by a ray in the running game**:

- A static, breakable or moving thing (its ray test, 005D1BA0): the detail body at +0xA4 where it has one, else the coarse one at +0xA0.
- A group of meshes (005D1500, 005CE160), as nearly all of a level's props are: the coarse shapes first; for each part met, its detail shape from the group's table (+0xCC, +0xD0 long). Where that is null, **the coarse hit itself is the answer**
  (005CE440). The table is filled from the level's own file (GroupHavokAsset, ExternalAssets; 005DF5B0). In those files 2,069 entries are null and 4,088 not; the props listed beside them are 1,921 with the coarse shape alone, 4,006 with both, 242 not read.

So a prop with the coarse shape alone (315 of 1,393: sandbags, the metal shelf, the wall counter, boxes, pallets) stops the gun and the hands from any side and at any height by the ray that was there all along. And what the coarse ray alone meets is a thing
whose finer shape isn't there. The second question (`allsolid`, src/allsolid.h, cast by ground.cpp's CastFan beside a fan's own rays) is therefore answered like this:

| what only the coarse ray meets | `allsolid 0` | `allsolid 1` (without a line) | `allsolid 2` (a test) |
|---|---|---|---|
| the floor he stands on, the only surface there (Swordbreaker's overpass), and what lies level with it (35 cm; `solidfloor` on, as it is without a line) | no | holds the gun, the hands, the floor he's on | the same |
| any other top: a table's height over such a floor, or anywhere on a floor the detail ray meets (the box round a bollard, a planter, a machine) | no | no | where no detail of its own is near: it can be free air |
| a ramp over stairs, a lid over an open bed, a hull over a bonnet | no | no: its own detail is there (coarseshape.h) | no |
| a side: a car's window opening, the air round a statue, an unseen wall | no | no | where no detail of its own is near and its top is within 3.5 m |
| a single thing (not a group) with no detail shape that the detail ray passed all the same | no | from any side, and the log says so once | the same |

**One part of a group can't be told so.** A group's table has a place for every part, null or not, so its length says nothing of the part that was met, and the hit doesn't name that part in a way that has been read yet. If the reading above is wrong for groups, a hand goes
through the sandbags and **the log says nothing**: only a hand on sandbags in the running game proves it.

**The time.** A fan has 250 us and its own 14 to 20 rays take most of that at the 6 to 14 us measured. A ray held by such a floor is therefore asked with the coarse shapes first, and where the place is known already (kept 4 s by the half metre) that's its answer, one cast; its
detail is looked at every third fan. A place there was no time for is the first thing one of the next fans asks; a fan that ran out is followed by one that begins with what it left out. In `allsolidtest` (T3 to T6) the gun and both hands are held in every frame on such a floor at 8.3, 10
and 14 us a cast, lying and stood, still and sliding. In the open the second question adds 1.0 casts a fan (8 us); with both hands and the gun on the overpass 151 us in all, 208 the worst.

By kind of prop. "Yes" is what the shapes and the offline tests say (`allsolidtest`, the game's own sizes); nothing here has been felt in the game yet but one gun at one wall. The flat palm's column is with `palmflat 1` (off without a line). The dropped things' column is `docs/research/landing.md`'s.

| prop (its name in the game's files, the size of its coarse shape in metres) | shapes | a hand | the gun | the flat palm | a dropped thing |
|---|---|---|---|---|---|
| **sandbags** (sandbags_wall_straight 2.84 x 1.06 x 0.47, its base, chunks and single bags) | coarse alone | yes | yes | yes | yes |
| **shelves**: metalshelf_01 0.65 x 2.16 x 2.57, storeshelf_02 2.39 x 2.08 x 0.96 | coarse alone | yes; between the boards only if its shape has them apart (not known) | the same | on its end; a board is too narrow | yes |
| shelves: storeshelf_01 | both | yes, by the detail | yes | yes | yes |
| **counters**: me_cafewallcounter_01 1.31 x 0.91 x 0.34 | coarse alone | yes | yes | yes | yes |
| counters: me_cafecounter_01 to 05, servicecounter_01, shopcounter_02; desks (officedesk_01) | both | yes | yes | yes | yes |
| **containers**: container_red, container_blue 13.0 x 3.4 x 3.0 (the ship's) | coarse alone | yes, at any height | yes | yes | yes |
| containers: container_04, container_05 2.56 x 2.56 x 7.68, the recycling ones | both | yes | yes | yes | yes |
| **boxes**: cardboardbox_01 0.98 x 0.59 x 0.57, ammopallet_01 2.16 x 1.40 x 1.41, largecrate, smallcrate | coarse alone | yes | yes | yes | yes |
| boxes: crate_01_static | both | yes | yes | yes | yes |
| **cars**: civiliancar_01, 02, 03 and their wrecks 1.9 x 1.4 x 4.7 | both | hood, roof, sides, wheels, doors by the detail; through an open window | the same | yes | yes |
| cars far off: civiliancar_03_backdrop, deliveryvan_01_distant | coarse alone | yes, as its coarse shape | yes | yes | yes |
| walls, floors, stairs, pillars, the terrain | both, or the terrain | yes; a step, never the ramp over it | yes | yes | yes |
| the overpass's pavement (material 1173) | the coarse one there | yes, from above | yes, from above | yes, from above | yes |
| people | their own | a soldier who stands (`solidsoldiers`) | the same | no | no |
| water, triggers | - | no | no | no | their own rules |

What still isn't, and why:

- **163 of the 1,393 props have no shape at all.** Right so: bushes, trees far off, wires, litter, cables, carpets, papers, debris a few centimetres high, light cones, everything called backdrop.
- One would expect these solid, and no ray of any kind meets them (instances over the whole campaign, and where): `fencepost` (164, the highway parts of Thunder Run), `debrispile_02_b` to `_h` (over 900, Guillotine's rubble),
  `garbagepile_01` (233, Guillotine), `stairsmetal_01` (30, Fear No Evil), `garage_carheightbarrier01` (29, Comrades' parking deck), `generic_wallbox_01` (60) and `lobbysluice_railing_01` and `_02` (Comrades), `deadperson_01` to `_04`
  (65, Guillotine's bank), `carcluster_01` and `bus_01` (Going Hunting, seen from the air). Something else may stand in for one of them (an unseen wall round a rail): not looked at. They would need a shape of the mod's own: built 2026-12-23 for the fence posts, the rubble, the small boxes on the walls, the height barrier, the dead soldiers
  and what broken things leave lying (crates, barrels, furniture): `src/solidprops.h`, "solidprops 0/1", on; the kinds and the reasons in docs/research/solid-props.md. The stairs and the rails not: one box would fill the way through.
- **The unseen walls** (built 2026-12-22, `src/unseenwall.h`, on; "unseenwalls 0" as before, "unseenwalls 1 log" says the counts; not yet seen in the game). The levels keep soldiers in with walls nobody sees, and they have the shapes bullets
  meet: `props/sp01/invisiblewall` (538 of them: Guillotine 146, Uprising 116, Swordbreaker 112, Night Shift 112, Kaffarov 23, The Great Destroyer 18, Comrades 7), Thunder Run's `block_10m`, `block_20m` and `block_40m` (216, the desert's edges),
  `invisiblewalleq1` (2). A hand or a gun stopped at nothing there, and a dropped magazine lay on the air. Now the solid world's rays and the loose things' go on through them to what's behind (four at the most, from a centimetre behind each); the
  feet's rays, the knife's and the laser's don't (he can stand on one, and a bullet meets it).
  - ***Corrected 2026-12-23: the first rule never let an `invisiblewall` through.*** Its detail shape is a packed mesh; a hit on one has the mesh's own number for the face (262144 and more) with the part's added to it, so it was in no
    member's range, and the detail's own material (12416, 0x3080), not the group's (0x23C2). Night Shift, 2026-12-22: 75 stops by material 12416, 0 let pass. The number is the part's own only for a coarse shape met (Thunder Run's blocks).
    Now the detail's material alone tells them: over all 2,950 props' shapes 12416 is met on `invisiblewall`, `invisiblebank` and a hull round the big street lamp's head (12 m up) only, 8556 on `charactercollision_01`, 8590 on
    `invisiblewalleq1`: meshes whose every surface has a shader that draws nothing. The balcony is part 852 of the group `reconnest`: middle (-192.36 106.8 186.68), 10 m long.
  - *What a group says they're made of doesn't tell them apart* (the coarse shapes' materials). Read out of the game's own archives (all 3,148 physics files): the wall's material (0x23C2) is that of the merged streets' groups, a bicycle's wreck, a trolley, two gates; the blocks' (0) that of
    some 470 chairs, tyres and the like. Size doesn't either: most storefronts and houses are as high.
  - *Their names do, and a hit has one after all.* The cast's answer holds the number of the part met at +0x28 (written at 005CE4EC for the detail shapes and 005C9B0E for the coarse ones). In a group of meshes that is the part of the group's physics
    data, and each of the group's members says from which part to which it is (`PhysicsPartRange`): physics entity +0x30 -> its owner (whose +0x30 points back) +0x14 -> StaticModelGroupEntityData +0x70 -> the members (their count in the word before),
    0x38 bytes each: +0x10 the prop, +0x20 and +0x24 its first and last part; the prop's +0x74 -> its mesh, +8 -> its name as text. (A coarse shape's hit only: above.) Seen in the running game in Comrades' garage (three groups, 2 to 78 kinds of things).
  - *No guess lets anything through.* The members' parts must follow each other without a gap up to the physics data's own count (so it is in all 172 groups of the campaign's levels), and the part met must be of the very material the hit says (the
    physics data's +0xC: +0x1C, +0x20 which material each part has, +0x28, +0x2C the materials). Otherwise it stops as before, and the log says so once.
  - *Left as they were:* `invisiblecollision_01` and its scalable one (100), `collisioncube_01` (27), the spheres (13), `invisiblebank` (1), Uprising's gate and Swordbreaker's broken road (`..._collision`), the rocks' `simplecollision` (66): some or
    all of them are the shape of something that IS drawn. To be looked at in the game, one by one.
- A top as high as the shoulder (a car's roof from the street) and a hand held low at a side (a wheel, the arm let straight down) are missed by the hand's own rays in this `solid.h`, whatever the shape: `allsolidtest` C2 and C4 say so. Lane solid's
  newer `solid.h` (b8059d7) has rays for both; the rows judge the same parts from a kerb and crouched.
- How far a coarse shape stands off the drawn mesh isn't measured: the meshes' own boxes aren't in what was dumped of the game's files. So nothing draws the stop in by it. The coarse shapes' sizes are known (the table's); the runbook asks for the gap in pictures.

## 9. How deep a wall holds a hand (2026-12-22)

The owner, told that a hand pushed more than 25 cm into a wall goes through: "Why does that happen?" A real hand is stopped by nothing, so the drawn one stays on the wall while the real one goes on; the limit
was there so that no hand is drawn half a metre from the real one by a mistake. Three things made it more than a mistake's guard: a slow push past 25 cm, a punch faster than the rays' answers (10 cm in before
the first one: never held), and a wall walked up to with the hand out (in it as he stops: never held).

Now what counts is how the hand got in. Its way through the world is kept for a second, a point every 1.5 cm (`KeepWay`), and where it last crossed the very face the ray met, near where it met it
(`CameThrough`), that wall holds it to 0.50 m, and so does the wall that has it already (`handWall`). A hand put under a desk's top or round a pillar never crossed that face: 10 cm, as before; a second face
met while another holds it (a car's roof edge under the arm): 25 cm, as before. The gun's own limit stays 22 cm: further back it would stand in his face. (The same afternoon the
owner took all of these limits out: section 10.)

His worry in the same breath: "my hand kind of like being stuck behind a wall while I'm moving forward ... let's not make that happen for this game either." It can't: nothing holds while he walks or turns with
the stick (section 1), each picture is worked out afresh from the real hand, and a face only ever pushes to the side the shoulder is on.

Tests: solidtest P9 (2 to 49 cm: on the wall in every picture, let go at 50; not up through a desk from 15 and 22 cm under it), P10 (0.35 m at 3, 5 and 7 m/s with answers 1 to 4 pictures late: on the face
within 3 pictures; not caught behind a pillar), P11 (through a door with either hand in its frame: never held in a picture of walking, never on the wall's far side wherever he stops). To see in the game: a
slow push and a punch at a wall, a wall walked up to, a door walked through with hand and gun in its frame.

## 10. No sink-ins (2026-12-22)

The owner, watching a test with the rifle 58 cm in an office wall: "Is it me or is that gun sinking through the wall", and then the rule: "it's got to collide with the wall all the way. No matter what ...
We can create a barrier where no matter how hard the player tries to push whatever collision he's trying to push through, it just won't happen ... I don't want any sink-ins at all."

**The gun** (`StepGun`). A wall is whatever goes on all round where the barrel meets it: four short rays (`kRound0` to `kRoundLast`, two a frame, only with something ahead of the barrel and him standing), each
from 30 cm out before the face to 10 cm past it, 10 cm to one side along it; a corner's other wall counts too. A wall has the gun with no limit (`kGunHeld`), any way out of it: back along the barrel met
squarely, out along the face at a slant. A desk's front, a crate, a partition 15 cm over the barrel are walls, the muzzle in sight past them or not. What the barrel only crosses near its edge (a cover's
top, a post, a door frame's corner) keeps the old limits.

- *The hand on the gun in the wall itself* (the arm stretched out at it, a wall walked up to): the barrel's own ray begins past the face then. A ray from the shoulder to the hand (`kArmIn`) finds the face; it
  counts if the hand's way crossed it (`CameThrough`) or it held the gun before (`gripIn`), so a hand that reached round a corner is left alone.
- *Aimed*: with no room before the eye along the sights the gun used to stay in the wall. There's only wall to aim at: it goes down past the eye by up to 16 cm (`kGunDrop`) and back as far as it must.
- *Lying on a desk with a wall behind it*: the barrel's ray starts where the gun lies, so the desk's own front isn't before it and the wall is.
- *A free hand beside it* goes with it (`GoesBy`): right by it, within 8 cm, all the way; further off no more than 22 cm of it, and never nearer its own shoulder than 30 cm. (The first build of this took the
  hand 30 cm beside it along the whole 72 cm the gun was back: in the film it stood behind his eyes.) A wall lets go of such a hand by its own way out alone, not by that and the gun's together.
- His first step from the wall, or a reload there, puts the gun back in his hands over 0.10 s (`kGunOut`).

**The hands** (`StepHand`). What a hand went into through its face holds it with no limit (`kHandHeld`), a desk's top too, and once it's in something it's held by whatever is between it and its shoulder till it
has been seen free (`handIn`): in a wall he walked along for seconds it's held again as he stands. Turned flat (`palmflat`) it still lets go at 25 cm and lies on the wall as the hand is held.

`solidgun 1 0.22` and `solidhands 1 0.25` in weapon.txt put a limit back.

**Still open, told to the owner the same minute** (the gun's part done the next day: section 11): nothing holds while he walks or turns with the stick (that's what keeps hands from being left behind in doorways); things the game has no solid shape for
(crates, barrels on Rock and a Hard Place). Also: an edge ought to push the barrel aside by the least way; the gun's sides and its stock at a wall; a reload at a wall has the gun in the wall for as long as it lasts.

Tests: solidtest G8 (0, 30, 55 and 75 degrees, pushed on to 95 cm and walked up to: never past the face, never let go), G8b (5 s with the hand in it, a reload there), G9 (a low wall's edge: left alone), G10
(back in his hands in 117 to 133 ms), G11 (aimed, 0 and 5 cm of room), G12 (a desk's front, a partition), G13 (a room's corner), H3 (a doorway: 0 of 4656 pictures of walking), P9 (a hand to 76 cm), P14 (down
through a desk's top, 3 s there), P15 (walking along in a wall, then standing), U4b (the other hand 4 cm from the gun), U4c (30 and 20 cm from it, in the air and then in the wall itself).

## 11. What isn't drawn doesn't stop (2026-12-23, `src/seenplaces.h`, weapon.txt `seenplaces 0/1 [log]`, on without a line)

The rule for every level: the gun and the hands pass through every barrier he can't see; his own body is still the game's to keep. Two parts:

**By name or material** (`src/unseenwall.h`, section 8), at once and wherever he looks. All 172 groups of the campaign's levels, from the game's own files:

| Level | Parts of its groups | Let through by material | Let through by name | Left to the picture |
|---|---|---|---|---|
| Guillotine (`sp_bank`) | 20,918 | 147 | 0 | 29 `invisiblecollision_01_scalable` |
| Swordbreaker (`sp_earthquake`) | 11,526 | 114 | 0 | 42 `invisiblecollision_01_scalable`, 20 `collisioncube_01` |
| Uprising (`sp_earthquake2`) | 11,606 | 116 | 0 | 1 `invisiblecollision_01_scalable` |
| The Great Destroyer (`sp_finale`) | 4,883 | 18 | 0 | 3 `invisiblecollision_01_scalable` |
| Going Hunting (`sp_jet`) | 1,823 | 0 | 0 | 0 |
| Semper Fidelis (`sp_new_york`) | 438 | 1 | 0 | 3 `invisiblecollision_01_scalable` |
| Comrades (`sp_paris`) | 14,983 | 7 | 0 | 7 `collisioncube_01` |
| Night Shift (`sp_sniper`) | 11,548 | 112 | 0 | 0 |
| Thunder Run (`sp_tank`) | 7,269 | 0 | 144 | 68 `block_10m`, 15 `invisiblecollision_01`, 6 spheres |
| `sp_tank_b` | 6,546 | 0 | 2 | 2 `block_10m`, 7 `invisiblecollision_01`, 7 spheres |
| `sp_valley` | 3,348 | 3 | 0 | 0 |
| Kaffarov (`sp_villa`) | 7,245 | 23 | 0 | 0 |
| In all | 102,133 | 541 | 146 | 210 |

Never drawn, by the shader of every surface (`props/sp01/invisiblewall_s`, `objects/invisiblecharactercollision_01/invisible_01`; 17 meshes): materials 12416 (`invisiblewall`, `invisiblebank`; also a hull round `lamppostbig_01`'s head, 12 m up), 8556 (`charactercollision_01`),
8590 (`invisiblewalleq1`). Material 0 is that of `block_10m`, `invisiblecollision_01` and the spheres but also of 443 drawn props' detail shapes; 9154 that of four drawn props: neither says anything. `collisioncube_01`'s mesh has no shader in what was dumped.

**By the picture**, for all the rest, and only for the level's own meshes (a static thing, a group of meshes): where a ray of the solid world's fan meets one, each eye's depth is asked whether anything is drawn there.

- *The look.* As an eye's picture goes out (`gripicon::EyePicture`, the picture's own camera), a compute shader (`src/seenplacesdraw.cpp`) looks at up to eight planes met, 8 by 8 cells of 8 cm on each, 64 places over 12 cm round every cell's middle, others every time; it counts what's
  drawn within 5 cm before the plane or 3 cm behind it (a floor's 1 cm; no further than 13 cm to the side along the line of sight), what's seen through it, and what's hidden by something nearer (his own hands and gun by the stencil's mark). 512 numbers of the mod's own, copied and read when the card has them, never waited for.
- *Straight behind.* What the eye sees through a place isn't what's behind it: close to a wall it's the level ground beyond, at any height. So from 16 of the places seen through, a line goes straight in behind the plane, 80 cm in steps of 5, each point compared with
  the picture's depth there: free, a surface met (found to half a centimetre), out of sight behind something, or not known. Half the lines free: nothing's behind; three such looks in a row and that's never doubted again, wherever he walks. (The first way, the least depth seen through the place, let a wall through from afar and shut it again
  as he came near, and held everything lower than 0.9 m.)
- *The verdict* (`Board`): one place drawn, and the cell stops, at once. Six looks in a row (three pictures of both eyes) with nothing at 45 of the 64 places or more: it lets the gun and the hands on, and that's remembered (64 planes, 2.5 m of each) while he looks away. Everything else stops as before:
  outside the view, hidden, seen along its face or from behind, not looked at yet. A place that stops again twice stops for good.
- *What keeps a real thing solid.* What breaks or moves and the terrain are never asked about. Glass isn't in the depth: glass, wire and leaves by their materials (the 26 marked see-through in the game's files, everywhere they're met; not the eight plain ones some shop's window shares with 311 concrete props and 459 metal ones: those only where the thing's name isn't known), by the game's sort of ground (10) and by their names always count as seen.
  Where something is drawn straight behind the plane within 80 cm, the ray goes on only if it meets that thing's own shape there, past the ray's own end if need be (a barrier 5 cm before a parapet: the parapet's face stops it); a shape that stands off its own mesh
  (sandbags, a ramp over steps, a shelf shut by its own box) stops. The barrier's own far side, met from inside, is no answer: the ray goes on from 2 mm behind it. A "nothing" counts only in a picture that shows a world: something within 6 m at 50 of 1,024 places all over it, or, within a minute of a place that WAS drawn,
  anything at all at 16 of them (a balcony's view); a place that was drawn itself needs the first. So an empty or cleared depth lets nothing through.
- *Ahead.* One ray more a frame, in turn, 40 cm on from the barrel's end, the palms' and their ways', and one from the eye onto the floor before him, so a place is mostly known before the gun is there. Met with no warning it holds for about seven pictures (a tenth of a second).
- *The floor rule* (section 2) goes by the same rays: it lifts only onto a floor that's drawn. A floor's shape 1 to 80 cm over what's drawn, with no other shape under it, is taken as low as what's drawn there (`Lower`): nothing lies on the air and nothing falls through. Under 1 cm it's the floor.
- *A thing's name* in a group: a detail shape's hit doesn't say which part it is, so one coarse ray more is cast at that place, once a face, when the picture first says nothing's there.
- Asked: every ray of the solid world's fan, so also those that say where a shot may start (as with section 8's walls): a gun reached through a wall nobody sees fires from its muzzle's side of it. Not asked: the loose things' rays (a dropped magazine),
  the ground's own under his eye, the knife's, the laser's; and a bullet still meets the wall by the game's own ray.

Off with `seenplaces 0`, and with `unseenwalls 0` too (that word at 0 alone is the whole old way).

A hand that goes by the things' own faces and not by rays (weapon.txt `handglide`) is stopped by what isn't drawn all the same; with `shapenear 1 seen` it's given back to its rays within its reach of a
place one was let through at (`Board::Opens`, `OpenNear`).

The log: "Seen places: nothing is drawn where the gun or a hand was stopped: it goes on there: NAME, a group of meshes, material N, at x y z, facing ..., what's behind", only once a ray has gone on there; with `log` also the faces held for what's drawn close behind, the floors taken lower, and the counts every 5 s. `seenplacestest` (Windows' software device), `groundtest` r8. **Not yet seen in the game.** Its time, by the shader alone on the development PC's card with eight planes and a depth of 2160 by 2160 (2026-12-23): about 50 us an eye; the drawing thread's calls under 10 us an eye; the game's thread's part 35 to 100 us a frame on a busy machine.

**Night Shift's three places, from the level's files.** The balcony (-191.2 105.0 191.5): `reconnest` part 852. The second place, 22:05 on 2026-12-22, is the roof between the two ladders ((-150 65 99) up, (-112 65 85) down; its floor at y 74.4): an `invisiblewall` every 10 m along both edges, 4.8 m high, `overwatch` parts 1222 to 1229; the
south ones stand in the plane z 78.13, 20 cm before the parapet that's drawn there (`roofwall`, z 77.92), which has a shape of its own and still stops the gun. The strike's roof (159.4 74.9 -129.2; 16 lifts of 2 to 4 cm, once 15, by the floor rule, material 12108): the floor is most likely the one big mesh `sniperhideout_01` (`mall_behindstreet` part 964,
of all parts whose origin is within 16 m the only one with that material but small rubble 5 m off), with `sniperhideout_detail01` and two drawn gangways on it; an `invisiblewall` 5.6 m away (`albashirstrike` part 12). Whether that mesh's shape lies over what's drawn of it isn't in these files: the log says so in the game ("a floor's shape stands over what's drawn of it", `seenplaces 1 log`).

## 12. The gun outside of everything while he moves (2026-12-23)

`src/gunslide.h`, on for everyone; `solidwalk 0` in weapon.txt puts back all that's said of the gun above. Nobody has looked at it in the game yet: everything here is from the made-up world of `tools/slideguntest.cpp` (1035 checks)
and `tools/solidtest.cpp` (264). (One log of 2026-12-23 has soldiers holding the gun seven times in 45 s, 6 to 23 cm back, him on his way.)

**How it's worked out**, each picture afresh. A ray that meets something gives a face: a place in the world, kept 0.1 s after the last ray that met it, dropped at once when a ray goes through where it should be. Whatever
stands between his shoulder and the hand has the hand on its near side, whatever is between the hand and the muzzle the gun. The way out of a face is the shorter of: back along the barrel (out along the face, met at a
slant), or aside past an edge no further off than 13 cm (35 cm with the hand itself in it), whatever the depth. The edges are found by four short rays from outside, 1.2 cm behind the face, back toward where it was met. So a
door's frame, a post, a pillar, a car's pillar push the barrel aside, and the gun comes through a door 0.9 m wide drawn back or aside by what that takes.

- **At a run.** A face is a place in the world, so an answer two pictures old is still right; only a new face or an edge is learnt late. So the rays go from where the gun will be when they're back (2 pictures on), one from 5 on,
  and the gun is judged where the soldier will be in the picture it's drawn in.
- **No jump.** From one way out to another, and back into his hands, it goes over 0.10 s, round what's between; no slower than 3 m/s and no faster than 6.5 and his own speed, so half a metre back takes about 0.1 s and is 7 to
  10 cm a picture at 72. That's a movement one sees, not a leap; "no step over 3 cm" can't hold for half a metre in a tenth of a second.
- **The whole gun.** Of each part of its hull (muzzle's end, middle with the magazine, stock) the lowest place, the furthest left, right, ahead and back are kept out too, 2 mm before a face: a low wall under the barrel, a wall
  along the gun, a table's top. With an eye at the sights a top keeps the old rule (6 cm at the most), so the picture in them stays still. Let down through a table with the hand on it, it stays on it, down to where the arm meets the
  table's front instead (45 cm in the test): then it's drawn back out of the front.
- **A rifle is longer than a door is wide** (1.03 m, 0.9 m). Held across one, or turned round in it, there's no place for all of it. Then the barrel and the hand have theirs, and its stock is in the jamb behind them, up to
  16 cm (`Bare`); before that the whole gun was drawn straight through, the barrel 12 to 18 cm in. With no way over from one place to another it stays where it's out of everything till one opens, 0.20 s at the most.
- **Run at, aside only where a ray has been.** Faster than 2.5 m/s into a face it goes back along the barrel till a ray has seen the place aside free: in a heap of things turned into one another that place may be in the next.
- **He stops.** For some pictures after he has, his way over the last 0.07 s says he goes on. His way over the last 0.033 s says it isn't so, and no ray starts past a face his shoulder is before.
- **Soldiers** hold it while he moves, from any depth. One who runs past (over 0.7 m/s) doesn't.
- **Lying**, the ground carries it as before (`StepFloor`); a door, a wall ahead or beside hold it too as he crawls.
- **A reload at a wall.** What judges the reload has the gun where his hands hold it. What's drawn (the gun, a hand within 25 cm of it, the magazine in that hand) goes out of the wall by one push (`World::carried`), by the way
  things are lifted off the floor (`SolidLift`). A hand at the pouch stays where it is; between 55 and 25 cm it joins, never put behind
  its shoulder, and never drawn over there or back faster than 3.5 m/s on top of its own way (`StepCarried`): as the reload begins and ends too. Its own walls are asked from where it's drawn, so a free hand beside the gun is moved
  out of a wall once, not once with the gun and once by itself.

**In the tests**: an office's door (36 cm thick, 0.9 m wide) at 1.4, 3 and 5.5 m/s, backwards, turning 180 degrees a second in it and standing in it, strafing past it, with the rifle ahead, across to either side, right out, low,
held out in one hand, and a pistol; walls, a passage 1.1 m wide, a room's corner; pillars and posts of 4 to 50 cm; two parked cars, standing and crouched; heaps of three and four things turned into one another; low walls, a table, a soldier; crawling through a door; a left-handed gun round the pillars; one ray in 400 and in 20 lost,
every tenth and every other batch out of time. Always the whole gun, a pistol by its own parts. In `solidtest`: the rifle in one hand and in both, walked and run up to a wall (U8), down the sights beside one (U9), crawling with both hands
on it and with one (L3b), a hand from the pouch to a gun 30, 60 and 90 cm back in a wall (U4d), a free hand beside it there (U4e). At 30, 72 and 144
pictures a second, the answers 1 and 2 pictures late, the camera smooth and by the game's 30 ticks. In anything by no more than his own step in the pictures the answer took, and half a centimetre; never beyond a wall; back in his hands
within 0.10 s and five pictures of the way being free.

**Where it's looser, said in the test's own numbers:** at 30 pictures a second 5.5 cm more (7.5 for the magazine; in a heap run into, 18), and past a room's corner it may be drawn beyond the wall for a few pictures; the hand held half a metre out and swept
through a door's jamb by turning 180 degrees a second, 13 cm for a picture or two (its edges are known only two answers on); a room's corner and a heap 3 cm; the magazine and the sides 1 cm more. By ticks alone (no camera of the game's is) only "held, and let
go" is asked.

**What it costs.** Rays a picture: standing with nothing near 7.5 (8.2 before), walking with nothing near 8.5 (4.0), along a wall with the gun at it 16 (7), 26 at the most. By the 3.8 to 5.0 us a ray in the game's logs that's about 30 to 40 us with nothing near
and 60 to 80 at a wall, more than the 29 a picture the rest had; not measured yet with it on (`solidlog 1` says it). Fewer was tried: 6 rays beside the first two in place of 9 let the magazine 4 cm into a low wall, and soldiers asked for every
other picture went through the gun. A batch that ran out of its 0.25 ms has the gun ask for fewer for 0.15 s, the ray that last met what holds it always among them; a ray lost for any other reason changes nothing. With a free hand at
something, him standing or walking, the gun leaves its rays room. The sums: about 5 us a picture at a wall.

**Not in it:** the free hands while he moves (nothing holds them still); what the game has no shape for; a thing that drives; the shot goes from where the gun is drawn, as before.

### A soldier who stands (2026-12-23)

A ray that slides from a man's arm to his back as one walks up to him says he moves: at 3 m/s the rifle went 23 cm into a comrade who knelt, and out again in one picture (seen in the game, build 83). So a soldier
isn't told by his surface any more but by himself (`solidrun.cpp` SoldierSpeed): his own place some 50 ms apart, or the speed the game keeps with it once a man who walked has shown that it's kept; one who
kneels or lies and isn't said to go anywhere counts from the first ray. Over 0.7 m/s he stops nothing, as before. `solidtest` T4b, `slideguntest` M9 and M18. **Not seen in the game yet.**

## 13. The gun stays on a top (2026-12-23, `src/gunstay.h`, inside `solidwalk`, no word of its own)

What was wrong (sitting walls-1, builds 94 and 95, an office's desk): a gun let down on the desk slipped off under its top with the hand 10 to 27 cm in, back up later; once it leapt 44 cm toward him. Two causes.
Section 12's gun goes by what's between the shoulder and the hand. A desk's top is a board on legs: under it that way is free, or meets the board's front edge, and the gun was let go of, or put out before that front. And with an eye near the
sights (crouched before the desk) a top had section 1's older rule still: 6 cm up, then let go.

What decides now is where the gun was drawn the picture before. Each part of it (the handguard, the muzzle's end, the magazine, the stock) that was over a top then, and is under it as the hands have it, lifts the whole gun straight up by what it
lacks, before anything else is asked, as the floor does. All of section 12 then goes by the gun up there. So:
- It's on the top however deep and for however long, standing, crouched or lying, one hand or two, at a reload too (`World::carried`), an eye at its sights or not. It goes along with the hand.
- Past the top's edge it comes down as each part leaves it, at the speed section 12 has for a way over (0.10 s), its barrel last. The magazine over the edge: it lies on the next part.
- He walks off, turns, crouches: it goes with him along the top and off it.
- A gun put under a desk from in front was never over it: nothing is known of that top, it's under it as before. Raised from there it's never thrown up onto it.
- The hand on it further from the shoulder than 1.15 m, and than the real hand is: let go of (he fell, or went down a floor).

The rays: the parts' own rays down, from each part's lowest place now, not its middle, and as far down as that top; and one more (`kStay`), along under the gun just below the top, from before the muzzle and from behind the stock in turn: where the
top ends between two parts, a rail under the barrel. With nothing near, the handguard's ray looks down at eight places along the barrel in turn, so that a rail is known before it's there. The top itself is taken from section 12's faces, so that has fewer to ask
about: 10.6 to 11.3 rays a picture at the desk where it was 13.2 to 15.8 (the test's desk; without the hands' own).

How fast the gun goes over from one side of a thing to its other: "Along a row of cars", below.

`tools/deskguntest.cpp` has the desk and the three movements that failed (T4, T6, T7), the two guns by their own hulls, 72, 90 and 144 pictures a second, answers 1 to 3 pictures late: all 27 failed before this (up to 59 cm in the top), and rows for a push of 2 m/s,
off its end, walking back and along, turning, crouching, a reload, the barrel up, down and across, the left hand, under it on purpose, a shelf, a rail, a crate, a counter, lying, a car's bonnet that rises or falls toward him, a trembling hand with every seventh ray lost, a thin partition pushed through from the side
(section 12's own way holds that one: a wall that runs on past him; one that ends within his arm's reach he can go round, as before). What the older tests lacked: a top open below (theirs were blocks down to
the floor), rays that start inside a thing and meet no back face (the game's; theirs stopped at it), the hand led on under the top, an eye near the sights.

The log: `Solid: the gun stays on the top it came down on (..., material 12633; its part 2), the hand 12 cm under where that has it` and `Solid: the gun is off that top: the hand has it over it again | past its edge, the way to the hand is free |
further than his arm; the hand was 38 cm under it at the most, 4.2 s`.

Not seen in the game yet.

### Along a row of cars (2026-12-23)

Seen in the game (Night Shift's mall, build 97): walking along a parked car with both hands on the rifle, the gun and both gloves went 10 to 11 cm in one picture about once a second, the hands still. Section 12's way over from one way out to another
had a top speed alone (6.5 m/s: 9 cm a picture at 72), and with something new to be round every half metre it was used all the time. Offline the same: up to 9.6 cm past his own way, a dozen pictures of it in 4 s, and with answers two and three pictures
late the muzzle up to 9 and 18 cm in the next car: from its way back it went aside into the gap before that one, where no ray had been.
- He stands or walks (up to 3.8 m/s, `kRuns`: the stick all the way forward is 3.3 to 3.6 in the game's own records, and it was 3.2 here first): no more than 4.1 cm in a picture beyond his own way (`kAPicture`), for up to 0.4 s. At a run, or turning faster than 137 degrees a second, as before (9 cm at 72).
- The way back into the hands, nothing between, is the exception: all of it in 0.14 s (`kHome`), so a way of over some 40 cm goes in longer steps (74 cm off a desk's end: 0.11 s at 72, 7 cm a picture; 0.19 before).
- Under 55 pictures a second the same 4.1 cm, or as far as he goes himself in one if that's more; only out of a thing the gun is deep in is it quicker. (It was 14 cm at 45 and 22 at 30.) So a way over takes longer there: up to 0.35 s over a desk's edge.
- Going at more than 0.8 m/s, a way aside is taken only where a ray has seen it free (`kGoes`): till now only run at at 2.5 m/s and more. It's back along the barrel for the picture or two that takes.
`tools/deskguntest.cpp` K1 to K12 (1.4 and 3 m/s; K13 to K18 at 3.5: one step of up to 5.8 cm in a walk, only with answers three pictures late; 0.4 to 0.8 m off, the M40A5 ahead, turned toward them, across) and KT (turning toward one at 116 degrees a second): no step over 5 cm in any; in at the most 0.8 cm with answers one picture late (the game's
are 0.6 to 0.9 pictures old), 0.9 with two, and with three up to 5.9 at 3 m/s, which this doesn't cure. The cost: past a thing the gun is a few centimetres further back for a moment than it need be (`slideguntest` D6d, a pistol held out backwards
through a door at 144: 16.6 cm, its limit 17 where it was 16).

Not the same as a stop: `Corner: the shot starts 22 cm short of the muzzle` with no line of the gun's. The shot goes by whatever a ray meets (`Ray::shot`), the gun only by what stops it (`Ray::hit`): not a thing that moves, or hasn't yet been seen to stand
still. And the shot takes a face as going on 15 cm round the place met, the gun 6 cm, and not past an edge it knows. So such a line alone is no sink-in.

Not seen in the game yet.

### A snap turn at a wall, a heap, a six-sided post (2026-12-23)

A snap of the stick (VR SETTINGS, TURN: SNAP) beside a wall left the barrel 11 to 14 cm in it for some 0.1 s (walls-1, W7, three of twelve snaps). Two reasons: the way out of the pose before the turn was carried over to the one after it, and for 70 ms the
turn was taken for a speed (30 degrees in one picture), so that the gun's way out was worked out for 6 degrees further round than it stood. Now a turn of more than 10 degrees in one picture is no speed (`kSnaps`, `GoingOf`), and for 0.1 s after it the gun is
at its new way out at once. What's left: the mod learns of the turn a picture after the camera's, and of a wall no ray had met one to three pictures after that. So 2 pictures in it at 72 with answers one late (28 ms), 3 and 4 with two and three
(`deskguntest` Z1, Z2). To have none the hands' step would have to know of the snap before the camera turns.

The rifle over a heap turned toward a taller one at 60 and 116 degrees a second, shoved meanwhile (H1 to H3): no step over 4 cm. The mall's 36 cm in one picture (13:12:41) was NOT seen in these rows before the repairs either (6 cm at the most), so they don't
prove it cured; a change from "up" to "back" goes by the one way over now (gunstay.h, `leap`).

Past a six-sided post with the gun in the left hand 45 degrees to it (Y1 to Y4): the 8 to 9 cm in one picture is gone at 1.4 and 3 m/s (4.2; at 4 m/s 7.7, as at any run). The 3 to 6 cm of the muzzle IN its corner just before that (G15 to G22) does not come up here,
neither before nor after; the next section has the likeliest cause.

Not seen in the game yet.

### The gun on a top, after the review (2026-12-23)

- **The room's origin.** What's known of the picture before was kept less that picture's origin, whole metres, and compared with the next one's as it was. In the picture he crossed a half metre (getting up, a stair, a slope) a gun under a desk
  counted as a metre higher than it had been: it "came down on" the top, went up through it by 53 cm and stayed there. Now it's brought along (`Stay::origin`). `deskguntest` U2, and U3 the same 20 cm higher in the level, where nothing is crossed; W5 with the gun on the top.
- **A picture whose way into the world isn't known** (`Why::kNoMap`: a wrong pair of a picture and a head) threw away what the gun lay on, and it was under the desk from then on; at a wall the gun was in it for that picture. Now, for up to 0.2 s, as the floor's lift has it
  already, the gun and all that's known stay as they were drawn, and the last picture's rays are asked again so that nothing gets too old. Not at a jump of over half a metre, nor with numbers that aren't any. `deskguntest` M1 to M6 (one picture and three).
- **Off a top's end sideways** the gun's flank is over it a little longer than its lowest place: 7 cm of that went down through the end at 144 pictures a second. It waits for as far as its own hull reaches (`kStayFlank` at the most). E2.
- **A post's blunt corner.** By his own ways past the garage's pillar (the four walks with 3 to 6 cm of the muzzle in it, put into `deskguntest` as they were recorded, Q1 to Q8) the muzzle came to be 6 cm in the post's next face for 2 to 5 pictures: let go of at the
  edge of the first face, before a ray of the gun's own had met the next. The ray that looks for the edge meets that face all along: now it's noted there (`kBlunt`, `Edges`), no ray more. It was in Q5 to Q8, with no comrade in the way; in the game one stood before
  the pillar in all four, and in Q1 to Q4, with him there, it did not come up at 72 pictures a second. So the same size and place, but not proven to be the game's own. What's left at 72: 3.3 cm for three pictures with answers three late (Q7).
- `deskguntest` runs at 30 and 45 pictures a second as well, with its own limits for those said in it, and measures the way back into the hands from the first picture it's free, whatever the steps: 0.15 s and the answers' lateness.

Not seen in the game yet.

## 14. Other men, as they're drawn (2026-12-23, `src/solidmen.h`, weapon.txt `solidmen 0/1`, on without a line)

What a ray meets of a soldier is the physics' one upright body, thicker than he is: the gun stopped 13 to 23 cm before a comrade's vest, and as he walked into it jumped 8 to 13 cm in a picture.

- **His bones** (`menbones.h`). The client keeps a pose for the capsules it draws a soldier's hits with, each step: the component `knifebones.h` finds, +0x28 a place, a scale and a quaternion for every bone (32 bytes; the places the world's own with bone 0 at nought, or less bone 0's: the sum is right either way), +0x38 whether it's there.
  Trusted for a man only if eight of his capsules (+0x40, the bone of each at +0x44) carry the bone their name says and lie where it is; asked again every 3 s. If not, a line in the log says why and he stays the physics' body.
- **His body on them** (`menshape.h`, `menshapedata.h`). 18 stretches between two joints; for each how far out he is, every 2 cm along and 11 degrees round, measured by `tools/menshapes.py` on the game's own 122 soldiers' meshes (clothes, vests, packs, helmets, heads), and
  the furthest of all he wears. What he wears is told by his draws: how many indices from which, and whose bone the draw's first matrix lies at. Till that's known: the middle of all there are.
- **The rule** (`solidmen.h`). The gun is up to 180 places found on its own shape (`gunshape`, three slices a picture the first time it's held), with the balls of the hands on it; a free hand its own balls. From where it was drawn, along with the part of him it lay on, toward the
  hand in steps of 2 cm, after each out of him the shortest way. No more than 2.4 cm a picture that neither he, the hand nor its turn made, come to by 1.2 cm a picture. He between it and a hand that's free of him: round him. He walks into it: aside of him once it's 20 cm off the hand. Over 0.7 s of that, or
  70 cm: let go of, home in 0.15 s. The walls' faces known to `gunslide.h` have the last word. Nobody is stopped or pushed by it.
- **Along him** (2026-12-24). Lying on him with the hand behind his surface it goes over him as the hand does, up to 7 mm a picture of itself toward the hand, and always down on him (up to 1 cm), by the way out of him that all of it lying there has, taken on over some 3 cm or 0.06 s.
  Before, pressed on him "with nowhere better" it stayed till that was worth 2 cm: in the game (Campo, 15:44) it lay still for five pictures and hopped 2.5 cm. `closementest` S1 to S3: 180 strokes over five men at 0.15 to 0.80 m/s, pressed 3 to 14 cm in. Over 1 cm in a picture beyond the hand's own way
  1853 of 31020 pictures before, 3 now (the gun 1909 and 1); a hand held still 33 mm in a picture before, 6.6 now in one place of 180, the others under 2.4 (the gun 3.0). Open: that one, a kneeling man's left shoulder from above.
- **The ends of the stretches.** `tools/menshapes.py` filled what no place of the mesh had been met in with the edge's own width: a spike of 4 cm on the crown of 31 of 38 heads and 12 of 24 helmets. From the places beside it since; all 122 measured again.
- **What stays the physics' body**: the fourth man within reach, one whose bones aren't as read, actors who aren't in the client's table of players, and the dead once their soldier is gone from it. In scenes, seats and quick-time events nothing holds, as before.

`closementest`, judged by the meshes themselves, posed and skinned (five men; `build\survey\men`, written by `tools/menshapes.py`, not in the repository):

| | in him, 98 of 100 | the most | over 5 mm | air, 9 of 10 under | over 1 cm | its own biggest step |
|---|---|---|---|---|---|---|
| the gun, he stands (320 pushes) | 2.5 mm | 15.7 | 3 | 7.3 mm | 10 | 3.9 cm |
| he kneels (302) | 3.1 | 7.8 | 4 | 7.4 | 8 | 3.8 |
| he lies (267) | 7.1 | 15.9 | 11 | 7.3 | 12 | 3.6 |
| in his stride, stopped (320) | 3.7 | 14.0 | 5 | 7.2 | 13 | 4.5 |
| a flat hand laid on him (240) | | 5.5 | 1 | 12.2 | 35 | 3.6 |

So not "nothing over 5 mm, no air over 1 cm" everywhere: an edge of a radio or a pouch between two of the table's places can be up to 1.6 cm in, and on a helmet's top and at shoulder straps a hand has up to 1.7 cm of air (once 2.6). A hand kept on his shoulder as he walks off: 4 mm in him at the
most, no step over 2.7 cm. He walks into a gun held still: 7.6 mm, 4.3 cm. Three men about a swept gun: 0.8 mm, 4.0 cm. A gun and two hands at three men: 0.18 ms a picture on average, 0.28 for 95 of 100, 0.32 the most.

- **A hand comes onto the pressed gun, or leaves it**: the gun stays where it was drawn; the hand's own places come to count over some pictures. 120 times: no step over 3.6 cm. A picture whose way into the world isn't known (up to 200 ms): all stays as drawn.
- **A free hand the palm's rules draw** (`palmflatrun`) is held at him from where they draw it, and drawn so by them.
- **Walls he pushes it to** (`solidmenwalls.h`; `gunslide.h` MenAsks): none of the gun's own rays need ever have met them. While he has it off the hands, or stands within 1 m of it, up to three rays more look out past where he has it, two for a hand; a face counts for 12 cm past where
  it's known. Between him and a wall with no room for it, it goes no faster than ever, and is in him meanwhile rather than in the wall. `closewalltest`: a wall or a pillar 5 to 40 cm off, he comes at 1 and 1.8 m/s, 45 and 72 pictures a second, answers one and two pictures late: never in it;
  up to 14.9 cm in it with nothing looked for. A flat hand: 0.0 mm, and 29.6.
- The gun lifted by a floor is held off him as lifted; the shot's start and its rays go along with it.
- **36 and 120 pictures a second**: in him 6.9 and 5.6 mm at the most for a pushed gun. At 36 its own step is twice as long (7.3 cm; it's a speed), and a man walking into it at 1.8 m/s had it once 19 mm in him and once let go of.

A flat palm's own rule (`palmslide.h`) knows nothing of him: a hand at a man isn't turned flat onto him, only kept out of him and on him.

With "solidwalk 0" the ray at soldiers went to the end of the ray from the shoulder: `solid.h` StepGun, its own end now.

In the game on 2026-12-24, at Campo on Night Shift's balcony: the gun held at his head, arms and chest and a free hand at his arm by this rule; the way along him not yet, nor a man who walks.

## 14. The whole gun on tops of every kind (2026-12-23, `src/guntops.h`, weapon.txt `solidtops 0/1`, on without a line)

The gun lay on a top by four places of it (section 13), one ray at the lowest of each. So what hung lower between them went in (the grenade launcher, 10 to 15 cm into a broken crate), pressed quickly it wasn't held, off a desk it fell into the slit
before the next one, and a folder's or a kerb's edge was a step. `solidtops 0` is that way again, all of it.

- **What the gun is from below** (`src/gunlowdata.h`, made by `tools/gunlow.cpp` from the game's own meshes, 36 of them; `src/gunlow.h`): its lowest places a centimetre at a time along it, at both sides and between; the M320 and a foregrip with it when they're on.
  A gun without one lies by its body's own points, as before. The log says at each gun which it is.
- **What's known of the tops** (`Tops::s`): up to 9 rays a picture straight down through the gun and up to 0.1 s ahead of it, at most one with nothing near, four for 0.15 s after a fan whose time was spent (none while a free hand that goes by rays is at something: at 14 us a cast its own rays were lost, allsolidtest T5; none at all at first: at 2 m/s it was over a slit before the other side was known). They're asked last of all the gun's, with room left in the fan for a free hand at something. Each place is kept in the world while the gun is near, 8 s at the most,
  and gone when a later ray at that place says otherwise. Between a place with a top and one without the next ray goes to the middle, till the edge is known to 9 mm.
- **A slit**: two places of one height (12 mm) no further apart than 12 cm from edge to edge are one top.
- **What comes next under it isn't known yet**: it stays as high as it lay these last four pictures, 0.15 s at the most. Asked about first, as he goes along the desks, is the very place that lay on it, 5 cm and 10 cm on his way too, since 2026-12-24: with his hand 16 to 22 cm before two desks only the front corner of the AS Val's
  magazine is over them, its lowest place hangs before their edge, and at the slit the gun dipped 12 cm for three pictures (in the game, 15:56). `guntopstest quick W`, 992 such walks: over 1 cm in 95 before, 37 now; the most 7.5 cm, and 4.2. (Asked so on every way, and a ray that met nothing trusted for 2 cm only: 26, but walking back from a desk the gun hung up to 11 cm over it for a
  moment, and off a railing longer: deskguntest W1, S3, slideguntest C2.)
- **An edge up to 6 cm high** is ridden over: the gun rises before it, at 1.5 m/s, only when it's coming at it.
- **Nothing is thrown up onto a table it's under**: a top counts only where that part of the gun was drawn over it the picture before, or no more than 6 cm under it, and its own barrel's line (`Tops::bore`) over it. What lay on it less than 0.15 s ago and came deeper in it meanwhile is lifted out again.
- **Lying with an eye at the sights** none of it moves the gun: proneaim.h's, as with `solidtops 0`.
- **No jump**: what a ray has only now told of is gone to at 2 m/s or 2.7 cm in a picture, whichever is more (`Once`), up first and then across; faster only when his hand is faster than 1 m/s, and into free hands from far off within 0.14 s as before.
- The rule of the four places stays beside it, to hold the gun over a hole in what's known.

`tools/guntopstest.cpp`: 79 places, with what judges them by the things' faces and the meshes' outline. `guntopstest quick` is 72 pictures a second with answers one late.

**With numbers** (72 a second, answers one late): with `solidtops 0` 56 of the 79 places are outside of the limits, with it on none. The broken crate, M416 with the launcher, its muzzle 20 degrees up 14.6 cm in before, 0.3 now; moved along the crate over its middle 15.0 before, 0 now; the M40A5
10.0 before, 0 now (held level and straight down the old way was 0.5 cm in: the launcher is seldom deep there). Slits of 2 to 11 cm: 4 to 11 cm in before wherever it fell in, 0 now.

**Not solved.** At 40 and 90 pictures a second, or with answers two late, some of the rows are outside of the limits ("OPEN" in the test's output). The worst that isn't a random walk: the crate's front face is met before its top is known, and the gun goes back out of the front, up to
8.6 cm through the crate for 0.1 s (C21, C22); at 40 a second it can stay 3 to 12 cm in for half a second (C2, C10, C38). A hand anywhere over a broken crate, its muzzle in and out of the hole (R3, R6, R9, R12, R18): 6 to 17 cm in for 0.1 to 0.7 s at 72 too, about as with
`solidtops 0`, by the ways of section 12. Folders pushed at from beside and above: 0.6 cm in for one picture, 3 cm in a step.

**What it costs**: 0.10 ms a picture for its own sums alone with all of its 192 places known (a desk full of things), 0.15 to 0.19 when the machine is busy with other things (it was measured as 0.24 to 0.39 then), a whole picture of the test's gun with its rays 0.14 to 0.45 ms.
Fewer places (112) take 0.1 ms, and let the PKP 12 cm into the crate. Most of it is the pairs of places for the slits (`Need`).

**By its outline on the desks** (`tools/deskguntest.cpp`, rows "L", 2026-12-24): a shelf and a railing 6 cm across under eight guns. The barrel's line had been taken as 4.5 cm over the hand for all of them (the M416's; a shotgun's is 10 cm up): the long ones went 20 to 40 cm into both and stayed there. Now
at 72 a second with answers one late all of them hold. Left: a magazine's corner up to 1.9 cm in the railing's side for a third of a second as the hand comes up from it (G3A3, SG 553, M4A1; the P90 0.9), the gun one picture later back in the hand off a desk's end, and at other rates or with answers later 18 of 979 rows are open,
among them falls through the railing at 30 and 45 pictures a second.

**The slit in Comrades' office, walked over at 1.5 to 2 m/s.** In the game on 2026-12-23 135 mm in for 13 pictures; on 2026-12-24 (build 133, rows S30 to S53 all right) still 83 mm for two, and just before it the front end 35 mm in the side of the four folders for 0.11 s. Had again offline
with his own steps out of the judge's file (`kSteps`, rows S60 to S155; `guntopstest quick V` is 296 walks, with a fan's time spent at every moment of it): 5.8 cm in the folders, 3.8 in the far desk. What it was, and what's done:

- A free hand resting on the desk kept 7 rays of the fan to itself, though one that goes by the faces round it (shape-faces.md) asks none: `World::byFaces`, and the gun has them.
- After a fan whose time was spent, for 0.15 s, one ray in two pictures went to a dozen questions in turn: how far the folders go to that side came up once in twenty. Now the two that say how far it may go are asked every picture (`kFewExtras`).
- The folders held the gun back over the near desk while the hand was past that desk's end already. What lies under it was asked for where it's drawn and reckoned where the hands have it: now both, and what's known is kept round both (`NeedBoth`, `Settle`, `Asks`).
- What isn't known was taken for nothing there. Now, where nothing known holds it any more, it stays as high as it was till what comes next under it is known as far as a slit is wide, at the most 0.15 s (`Doubt`); that's asked for before all else, and already as it lies there with the end still ahead.

Three things that hold had to learn, all found by the gun pressed about at random (rows R1 to R40, F1 to F6, C1 to C25):

- It holds a height it really lay at: the least of the last four pictures' (`Stay::firm`). A place that was wrong for one picture alone was held up for 0.15 s before.
- What was asked for a moment ago isn't thrown out for want of room (192 places are kept, `Note`): Doubt's own places, 11 cm to the gun's side, went out as the farthest each time, and it asked for them anew till its time was over. They stand no nearer than 3.6 cm to each other (`kPostAside`): nearer, two take one place.
- The older rule of the four places (`StayNeed`) only holds the gun where it is while the newer one is in doubt, it doesn't lift it (3 cm for one picture past the folders' side), but for a gun that comes down onto something.

Now 4 of the 296 walks are more than 1.5 cm in over the slit (2.0 at the most, for two pictures), at the folders 2.2 at the most, for one or two pictures. Off a desk's end the gun is back in the hand as soon as before at 72 and 90 pictures a second, up to 0.13 s later at 30 and 45 or with answers three late.
The log's second says what it gets: "N rays a frame down for what the gun lies on, N fans' time spent".

Not known: a magazine taken out is still in the outline; a bipod is as the recording had it, the M98B's isn't there; the M203 and GP-25 aren't measured. Not seen in the game yet.
