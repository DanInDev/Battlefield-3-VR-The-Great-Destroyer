# The tank's inside

In Thunder Run and Fear No Evil the player drives by the gunner's sight, all around him (`docs/research/tank.md`). He can also pull himself out of that view and sit back
in the tank's own inside. The full view itself is untouched, and every drive begins in it. **None of this has run in the game yet** (2026-12-26).

## What the player does

| | |
|---|---|
| Out of the sight | Both controllers beside the face, one at each side of the headset, both grips squeezed there: his hands have the upper screen by the handles at its sides. The arms stretched out: the screen stays where it is in the tank, and he slides back into the seat |
| In again | Both grips at the handles, and pulled: he slides to the screen till his hands are beside his face |
| The upper screen | The game's own live picture of outside, with its display on it |
| The lower screen | A map: his own tank in the middle, the squad blue, enemies orange |
| His hands | On two control sticks, the left one's and the right one's, which lean with the thumbsticks; the index finger pulls with the trigger. A hand is free only while it reaches for something |
| The toy dinosaur | On its steel plate, left of the upper screen. A grip takes it, the other hand can take it over, and let go it falls and lies where it fell. Out of his reach it is back on its plate after 2.5 s, or after 6 if he looks at it |

All the tank's other controls are the sight's (`docs/research/tank.md`). A trigger does nothing while its hand holds the screen or the toy. In a menu or a pause he stays where he
was; after a scene, a load or a death he begins in the full view. The rules and every number of them: `src/cabinrules.h`, `src/cabinrules.cpp`.

## TANK CONTROLS

A row of VR SETTINGS (`src/vrpanel.h` kTank, between TARGET CAM and RESOLUTION), kept as `tank_motion` in `bf3vr.panel.ini` and its copy (`src/vrkeep.h`), at once in play:
`vrmenu.cpp` sets `tankcontrols::g_motion` (`src/tankcontrols.h`), `cabinrun.cpp` asks `tankcontrols::Motion()` once a frame. RETURN TO DEFAULT sets it back. While VR SETTINGS
is laid aside (`vrpanel 0`, `menulaser 0`) it is THUMBSTICKS. `tankmotion` in weapon.txt comes before the row.

- **THUMBSTICKS**, how the mod comes: they drive and turn the turret, and the sticks in his hands lean with them.
- **MOTION (EXPERIMENTAL)**: a grip squeezed in the seat, away from the screen's handles and the toy, takes the stick. From there on the hand's own tilt leans it: the left one
  drives, the right one turns the turret. Nothing up to 3 degrees, all of it from 20. Let go, it stands straight. The thumbstick goes on working; the larger of the two counts.

## The two cards

The way out is the last of the tank's picture cards, the way in comes once he sits back: `docs/research/cardplay.md`, the pictures in `docs/research/cards.md`.

## weapon.txt

- `tankcabin 0/1`: 0, everything as without the inside: no way out of the sight, no card for it. On without a line.
- `tankmotion 0/1`: the sticks by the hands' motion or not, whatever VR SETTINGS says. Without a line, as VR SETTINGS says.
- `tankcabintest 1/2`, a test's: 1 to the seat by itself, 2 back to the full view, with nobody in the headset.
- `tankcabinlog 1`: a line a second while he sits back; 2: and the tank's movement, picture by picture, into `build\cabin\motion.csv`.
- `tankcabinlight 0.08`: how brightly the lamps light the inside; `tankcabinshake 1`: how hard bumps, shots and hits shake it.
- `cardtest 26`, `cardtest 27`: its two cards, as long as the line stands.

## Where it is

| File | What |
|---|---|
| `src/cabintypes.h` | the spaces, and the plain data the parts hand each other |
| `src/cabinfile.h`, `src/cabinmake.cpp` | the inside's meshes, textures and bones, cut out of the player's own game files on his PC |
| `src/cabinplaces.h`, `src/cabinspace.h` | where things are, and the steel as something solid |
| `src/cabinrules.h` | what happens: in and out, the seat, the sticks, the toy (`cabinrulestest`) |
| `src/cabinhands.h` | the gloves' and arms' bones for each hold (`cabinhandstest`) |
| `src/cabinmap.h` | the marks on the lower screen (`cabinmaptest`) |
| `src/cabindraw.h` | the picture of both eyes (`cabindrawtest`) |
| `src/cabinrun.h` | all of it in the running game |
| `src/tankcontrols.h`, `src/vrpanel.h` | the row in VR SETTINGS (`vrmenutest`, `vrmenuruntest`) |
| `src/cardplay.h`, `src/cardart.h`, `src/cardplace.h` | the two cards (`cardplaytest`, `cardshowtest`) |

## The file

`cabin\cabin.bin` in the mod's `build` folder, 33.8 MB (`src/cabinfile.h` says how it lies in there). `src/cabinmake.cpp` makes it on the player's PC out of his own copy of the game
and reads it again at every later start: 0.8 s and 39 MB of memory for the one, 0.1 s for the other, measured with the game's files already in Windows' memory; a first read from
a slow disk takes longer and wasn't measured. No piece of it is in the repository or in a release.

`tools/cabindata.py` makes the very same bytes on a developer's PC, step for step the same sums (doubles, always in the same order, nothing but `+ - * /` and roots). It also writes
`src/cabinaddr.h`, all the mod has to know beforehand: the pieces' keys in the game's catalogue (the SHA-1 of their bytes), where their vertices lie, which triangles are taken, the
materials, and the SHA-1 of the finished file. By that SHA-1 a kept file that is damaged or another version's is known and made again. **A change goes into both makers**, then:

```
python -I -B tools\cabindata.py "<the game's folder>" <a file to write> --table src\cabinaddr.h
```

(it looks through the levels' bundles for the names, a few seconds) and `cabinmaketest`, which makes the file here and holds it against that SHA-1 and against `src/cabinplaces.h`.

| Mesh in the file | The game's | What of it |
|---|---|---|
| `tank` | `vehicles/m1a2/m1abrams_sp007_mesh`, LOD 0 | sections 3 to 8 and 10 to 16, the inside, without the stick that moves; of the outside (sections 0 and 9, parts 9, 10, 27, 53) the triangles over the two hatches that don't look up: the roof |
| `stickR`, `stickL` | its section 7 (`Interior_Main`), 224 triangles | the tank's own stick, and its mirror image about the monitors' middle, x 0.798 |
| `toy` | `animations/characters/sp/sp_tankb/killingmiller/dinotoy_weapon_mesh` | all, its foot's middle at the origin, its nose to -z, 107 mm tall |
| `arms` | `characters/arms/arms1p_bareglove03/arms1p_bareglove03_mesh` | sections 3 (gloves), 2 (forearms), 0 (sleeves, cut off at the shoulders and closed there) |

- **Turned**: the game's meshes look along +z with x to the left; the file has (-x, y, -z), half a turn about y and no mirror. The keys' names on the panels (FLIR, CITV, PWR) and TO DAD
  on the toy's foot read right, the test asks it. The arms are turned the same way: at rest, metres, y up, the left hand at x -0.51.
- **Bones**: 60 of the 179 of `animations/skeletons/venice1pske01`, by their own names; `spare[0]` is the bone's number there + 1. What of the sleeves hung on `Hips` hangs on
  its own side's `LeftShoulder` or `RightShoulder`, so either arm can be left out. A stick has two of its own: 0 leans, 1 stands (the boot's two lower rings), so the boot bends.
- **Tangents** are the game's turned round: along the texture's u, `cross(normal, tangent) * w` up the picture, a normal map's red and green lean along them as they stand.
- **uv2**, two half floats: the inside's place in its painted light, and times 50 and 30 in its fine marks.

The mod's own in it: the toy's steel plate, the two handles (`Plate`), the left stick's pod (the right one's, mirrored) on a bracket under the panel in the panel's own paint, and `Shell`, a dark
box round everything. The inside was made for one camera: from the seat's eye 18 % of all directions went out through the hatches, 45 % with the head 25 cm higher. With the roof it
is 0.04 % (1.4 % up there, the head in the hatch), thin slots between its frames, and there the box shows. The door of the ammunition's bunker (part 12) looked away from the inside
and is turned round. Faces seen from behind (0.1 % from the seat's eye) can be left out: what lies behind them closes the view too. Right of x 1.0 the eye is in the turret's wall.

### The materials, as the game's own shaders mix them

Read out of the compiled shaders of `levels/sp_tank`; `X+` in the file holds what more an `X` needs, its tint the numbers. Linear light; `n.v` normal times view. What glows has its
colour in the file brought down to 1 at the most: how bright it is, is the drawing's to say.

| Material | Colour | Shine |
|---|---|---|
| `Interior_Main` | (`m1a2interior_d` + 0.256 `brushedmetal`(uv2 x 50)) x `m1a2_interior_lighting_d`(uv2) x (0.52, 0.612, 0.698), then to 0.298 times `generic_t03_gm`(uv2 x 30) | mirror `m1a2_interior_s`.r (partly times the painted light's r, by 0.368: left out so far) x (0.2 + 0.8 (1 - n.v)^4), smoothness 0.2, no normal map |
| `SreenButtons_Main` | `m1a2_screen_details_d` x 0.01, in the file whole | |
| `BottomScreen1_Main` | it glows: `screen_map` x 3 | |
| `TopScreen1_Main` | `m1a2_crosshair_maingun_m`; its colour wasn't read, the file takes the next row's | |
| `TopScreen2_Main`, `BottomScreen2_Main` | `screen_connecting_m` x (0.627, 2, 0.34), blinking | |
| `Screen1_main`, `Screen2_Main` | `m1a2_screen2_m` x (4.9, 1.04, 0); `m1a2_interior_screen` x (15.7, 50, 8.5) | |
| `Glows`, `Glows2` | (1.6, 62.7, 100) | |
| `Gloves` | `miller_c` as it is | mirror S.r + S.r x SF.g x (1 - n.v)^5, smoothness SF.r |
| `Forearms` | the same | mirror S.r, smoothness 0.5 S.g |
| `Sleeves` | d = 0.92 C; b = `m3`.rgb to `us_marpat_desert2`(uv x 10) by `m3`.a; (d + (2 b d - d) x (1 - 0.2 (S.g + S.b))) x `ao` | mirror 0.125 S.r, smoothness S.r |
| the toy | `toydino_d`, `toydino_base_d` | mirror 0.15 N.r (its foot 0.1 D.r), smoothness 0.5 G |
| `Turret_Main` | `m1a2_turret_d`, here at half its light | |

The four glasses' own uv run mirrored in the game's file (the map's "BB 221" reads backwards): draw on them by where they are. A texture's small mips can be packed blocks that are longer
than plain ones; `gamefiles::Unblock` takes those for plain, so `cabinmake.cpp` unpacks for itself.

## The steel

`src/cabinspace.h` makes the inside solid: a tree over the triangles of the file's "tank" mesh (15,304 of them, made in 10 ms at the start), and questions to it. No game, no
picture, and no question takes any memory. A face counts from both sides, so the mesh's cracks, doubled faces and faces turned the wrong way do no harm.

| | |
|---|---|
| `Ray`, `Near` | the first face on a way; the nearest point of any face |
| `Slide` | a ball drawn from a free place to another: on till it touches, then along what it touches, as near to there as it gets. The head's |
| `Follow` | a ball that goes with something picture after picture and keeps a little in mind (`Ball`): the free hands' (4 cm) and the held toy's (3.2 cm) |

**Never through.** Where the ball touches, every near face is a plane it must stay before, through the face's own nearest point; the step taken is the exact nearest place
before all of them at once. Through free air it is a sweep, not a look at the far end. So nothing depends on how fast the hand was: 10 m/s at 36 pictures a second is no other
case.

**Why Follow and not Slide for a hand.** Slide knows where the hand is, not how it got there. With the hand 10 cm deep behind a panel the nearest free place hangs behind
every bolt and leaps at every edge. Follow does this in a picture:

1. It goes along with the hand's own move, over bumps and round edges.
2. What it still lacks to the hand it makes up at 0.4 to 2.5 m/s, but not for less than about 12 mm to be gained: else a bolt would draw it back into the dent before it.
3. Held 2 cm off or more it looks for a better way, a few looks a picture: back by the way it came (up to 36 places kept, each seen from the one before), or, from 8 cm, over
   a pipe or box the hand has gone on behind. Only a way at most 1.4 times as long as straight to the hand counts (any way for a hand that is free again), so a hand pushed
   square at a plate stays before it.
4. A way once found is kept to its end. Reckoned anew in every picture, the ball fell back into the same dent at the top of a ridge.

Held off by the steel, a hand's moves of less than 0.8 mm are nothing: a real hand trembles, and without this the ball crept along under it, up to 3 cm in 3 s. In free air
the ball is the hand, exactly.

What it does that may be noticed: before something that stands out as far as the ball is big, a pipe or a box, the ball hangs till the hand is up to 19 cm further on, and
then comes after it at 2.5 m/s. Only the hand's middle is held, not the fingers (`src/cabinhands.h` lays those).

`cabinspacetest` judges it by a plain look at every triangle, with twice the figures and nothing of the tree (2026-12-26, with the real tank; without the file that part is
skipped): 13,000 strokes of Follow's at 0.1 to 10 m/s and 36, 72 and 120 pictures a second, balls of 2 to 12 cm, nine made-up rooms and the tank. No face nearer than the
ball's size, none crossed on the way, every ball at rest with a still or a trembling hand, every one back at its hand. Follow takes 7 us on average in the tank with the sizes
really used, one picture in a thousand more than 0.16 ms. `cabinspacetest build\cabin\cabin.bin 10` does ten times the strokes, in two and a half minutes.

## The map's marks

`src/cabinmen.h` reads who is round the tank from the game's own list of its players, `src/cabinmap.cpp` asks it ten times a second and turns the places in between, every
picture, as the tank turns and drives. Every soldier of a level is in that list, the computer's too; a vehicle is found through whoever sits in it.

- **What is shown**: enemies, the squad and other friends, on foot up to 450 m and in vehicles up to 1,200, one mark for a crew. No room for all: the vehicles first, then the
  squad, then the nearest.
- **What is left out**: the own player, his tank and who sits in it, the dead, whoever isn't in the world, wrecks and empty vehicles, and whatever can't be told surely (a
  side, a front, a pointer to something else).
- **No goals of the mission.** By the names in its file the game keeps them as objects of the type `ClientMapMarkerEntity`, made from `MapMarkerEntityData`. To show them it
  would take the list in which a level keeps those, and where in one of them its place lies and whether it is up just now. None of that has been read, so none are shown;
  `cabin::Blip::kGoal` waits for it.
- **The tank's life**, `cabinmap::OwnLife`, is what the red lamp goes by: the vehicle's parts (+0x200, a list from +0x14 to +0x18, 16 bytes each: how much at most, how much
  now), the least of their shares, as the game's own function reckons it.

Whose side a man is on and whether he is of the squad is asked as the game does for the mark over his head. There is no new address in this: every offset is an operand of the
game's own code, in the function that draws those marks and the ones it calls (`src/nametags.h` has it for both builds), and `Prove` looks at that code first. One piece not
as read: no marks at all, and a line in the log that says which.

**Not tried in the running game yet.** `cabinmaptest` has the code of both builds out of saved images of the game, and lists made up like the game's: 30,000 broken ones among
them, no crash and no wrong mark. A look at 90 players takes 21 us, a picture's turning 4. In the log, the first list found and later changes, 20 s apart at the least:

    Cabin's map: 12 enemies, 3 of the squad and 5 friends on foot, 4, 0 and 3 vehicles; 31 other players in the game's list, 2 of them without a man, ...

To hold it against the game: the counts of `src/nametagsrun.cpp`'s line, which are the marks the game itself puts over the heads. In a level with guns on stands a man at one
may count as a vehicle; Thunder Run's files name none.

## In and out, the sticks, the toy

`src/cabinrules.cpp` is a plain step a frame: the head, the two controllers and the steel go in, and out come where the cabin stands in the room, how the picture is mixed, the
hands, the sticks, the toy and what the tank gets. It knows no game and no headset, so `cabinrulestest` plays it with made-up people. The numbers stand at its top, each with its
reason.

**A place in the cabin is the room's plus one shift, never a turn.** The shift is the slide's (and a recentring's); what the steel at his head moves the cabin comes on top of it.
So his head's own move is always one to one.

| | |
|---|---|
| The way out | Both grips closed within 0.55 s of each other, each hand 8 to 24 cm to its own side of the eyes, from 16 cm under them to 10 over, from 16 cm behind to 14 before. A grip closed somewhere else and carried there doesn't count. The headset may lose sight of the controllers there: their last place and grip hold for a while |
| The slide | One to one with the mean of the two hands' way ahead, 45 cm from the glass to the seat. Let go, it glides on to the nearer end, or the one he was moving to, in 0.4 s. Past two thirds and still pulling, the rest goes by itself. Arms let down with the grips closed move nobody |
| The picture | By the eyes' distance from the glass alone: held still, it is still. From 5.7 to 10.2 cm the full view that lies over everything goes; from 6 to 21.6 cm the window becomes a picture on the glass; from 10.2 to 30 cm the game's camera stops following the head, giving back no more than 120 degrees a second |
| In again | Each hand within 12 cm of its handle (20 if both grips close together, 30 while it glides). One hand alone holds it and moves nothing |
| The head | 10 cm of room about the middle of the eyes; right before the glass, as much as fits there. Leant into a wall, the cabin gives way, and it comes back softly in about two seconds |

**Leant away as he takes the handles**: the way the steel has moved the cabin becomes the slide's own and is taken out along it. Without that he came in beside the glass, or not at
all.

**The hands** are on their sticks unless they have clearly gone to do something: beside the toy or a handle (15 cm), or more than 25 cm from where they rest in his lap. The lap is
wherever they lie quietly well below the eyes, on a desk too after two seconds. Every change of hold takes 0.12 to 0.18 s. A free hand is his own, kept 4 cm out of the steel.

**MOTION**: the stick leans by the hand's tilt and by its way since the grip closed, about a point 12 cm under the hand (the tank's own stick is 7 cm long, too lively for a hand in
the air). Where the two say the same they count once. A turn of the hand about the stick counts for nothing.

**The toy** falls as a solid body in steps of 1/240 s, met by 31 points of its outside and 32 balls inside it. It comes to rest standing, lying or stuck in a gap, never in the air.

**Gone and back**: while `In::driving` is false (a menu, a pause) it is the full view, and where he was is kept. After a scene, a load, a death or the seat left, `cabinrun.cpp`
calls `Fresh`, and he begins in the full view.

What `cabinrulestest` found (2026-12-26, with the real tank out of `cabin\cabin.bin`; without the file that part is skipped): nobody out by accident in 10 minutes of restless
driving; the same at 60 to 144 pictures a second; leant 60 cm every way, no eye in a wall; whatever was done before, one plain pull brings him in and one push out. It costs 0.1 to
0.2 ms a picture with both hands at the steel.

**Known**: the two sticks and the toy itself aren't steel, a free hand goes through them. In the hand only the toy's middle is kept out of the steel, its nose and tail can go in.
Where it lies a steel edge may stand up to 5 mm in it. None of it has been felt in a headset: the distances and times are made for people of different sizes, not tried on one.

## The hands

`src/cabinhands.h/.cpp` turn a frame's two `cabin::Hand` and the head's pose into a matrix for every bone of the file's "arms" mesh (gloves, forearms, sleeves); `src/cabinholds.h` has the fitted numbers. No state but the fingers' easing (`Eased`), no memory taken.

**The free hand** sits where the mod's own tracked hands sit: the grip pose goes through the same line-up (`hands::LeftLineUp`, given by `SetLineUp`; `kLineUp` is its default), the right hand is the left one mirrored. Measured against today's hands: 0.011 mm off. Grip closes the middle, ring and little finger, trigger the index finger, a touched button lays the thumb down (`handpose::Pose`). A button is down or up, a finger isn't: with `Eased` and the picture's seconds the fingers go 0.35 of the way in a seventy-second of a second, the same at every rate.

**The holds.** Each is a row (the thing's axes to the left glove's bind space) and a set of joints, one for both hands, fitted on the player's own meshes by `tools/cabinholdfit.cpp` and measured by triangles:

| hold | deepest in the thing, left / right | what else |
|---|---|---|
| the stick, trigger pulled | 1.21 / 1.14 mm | the trigger draws the fingertip 13.5 mm |
| the stick, trigger let go | 1.02 / 1.14 mm | the index finger 11 mm off it |
| the grab handles | 1.02 / 0.98 mm | a closed fist: at most 76 / 64 mm2 of daylight beside the bar from 60 sides; the right glove 1.2 mm off the wall |
| the toy | 0.85 / 0.77 mm | held by its stand, as `src/toyrows.h` has it |

A finger is at most 1.29 mm in another one; the limit is 1.5 mm for both.

**The grab handles** were 14 mm bars, 26 mm before the panel. The gloves' fingers are 27 to 30 mm thick, so a fist round such a bar stays open and has no room behind it. They are now round, 24 mm thick, at x 0.650 and 0.946, z 0.153 (`cabinplaces.h` kHandle, `tools/cabindata.py` rod, `src/cabinmake.cpp` Rod: change them together, then write `src/cabinaddr.h` again with `--table`). The bar lies in the web of the thumb and across the palm, the four fingers go round behind it, the thumb crosses in front and lies on the ends of the index and the middle finger. The fingertips stay 6 to 16 mm from the palm: the gloves are too thick for them to reach it round any bar.

**The arms** are solved anew in every picture from the shoulder to the wrist with fixed lengths: 31 turns of the elbow are weighed (down and outward, the wrist inside its range of 70 degrees in, 65 back, 25 to the thumb, 40 to the little finger, clear of the wall at the right), and what comes is their smooth mean, so nothing leaps. The turn of the hand is spread along the forearm. A hand farther than the arm is long: the arm straight, the shoulder gives way. Over 600 ways of a hand through the cabin a bone turned at most 0.9 degrees and the elbow went 4.0 mm in a step.

**Known.** The right sleeve is up to 7.8 mm in the wall behind it in the seat. The sleeves' upper ends are closed black and seen when he looks steeply down. While a hold closes (0.07 s) the open fingers pass through the thing: the palm is there before they are.

**The tools.** `tools/cabinhandstest.cpp` (`<cabin.bin>`, `pictures <folder>`, `tell`) has all this in numbers; without the file it checks what needs none. `cabinholdfit <cabin.bin> --check` measures the rows, `--look <folder>` draws them, `--fit stick|ready|handle|toy` fits them again; for the handle it fits the fist on a bar alone and prints for every turn about the bar how near the wall and the panel come (the row used: turned 22 degrees, 58 mm down the bar, the little finger's middle joint closed by hand 2.2 degrees more).

## The picture

`src/cabindraw.cpp` draws the inside with Direct3D 11 (feature level 10.0 and up) and shaders of its own (`src/cabinshaders.h`, compiled at the start); nothing of the game's
renderer is used. **It has not run in the game or a headset yet** (2026-12-26): what stands here was tried with `cabindrawtest`, on one GeForce RTX 3080 and on Windows' software
device. No Radeon has drawn it.

### One frame

1. The left eye's outside picture is made small (512, 128 and 32 pixels a side), and three mean colours taken from it: what the upper screen shows, the sky, the ground. They
   colour the light. The screen's follows in 0.07 s, the other two in 1.2 s, so that nothing flickers.
2. One eye after the other into a target of its own: four samples a pixel (two or one if the card or its memory says no), depth 32 bit and reversed (near is 1), near plane 2 cm.
   The steel lies in runs by material and by the way it lies from the seat, each from near to far; what is out of the eye's view is left out.
3. Resolved, and copied into the game's picture. Where the kinds don't match, or while the full view still lies over it (`Frame::over`), a full-screen pass does it instead.
4. Every state of the context is put back as it was found (`Kept`). Nothing is made in a frame; the targets are made at the first one, and again if an eye grows.

### The upper screen

- **A window** (`Frame::flat` 0): every pixel asks its own eye's outside picture in its own exact direction. At the glass that is the full view, pixel for pixel (2 of 255 at the most, in
  the test also for fields that aren't symmetric and a turned head).
- **A screen** (`flat` 1): the left eye's picture for both eyes, its middle where the sight looks, `shownRight` and `shownUp` the half width and height as tangents. 0.625 x 0.46 holds all
  of the sight's display. Between the two the direction goes over, not the picture, so nothing is doubled.
- Shown smaller than it was drawn it is read at up to 6 x 6 places a pixel: the letters stay sharp and don't shimmer.
- A thin dark rim with round corners and a faint mirror of the lamps come only with `flat`; the picture itself is as bright as the full view's.
- **The vision blocks** show the small copy, looked out of in the pixel's own direction, behind a dark shaft. The game's green signs are taken out of that copy: what is greener than what's
  round it, and not darker, is left out.

### The light

`src/cabinlight.h` works it out once, as everything is made: from every corner of the steel 96 ways all round, through the mesh itself, and what they meet throws light back again. The steel's 14,085
triangles are cut to about 118,000 where the light changes, so the shadows are soft and the corners dark at no cost in the frame.

| Lamp | Where, its look |
|---|---|
| The dome light | `kDome` (0.05, 2.286, 0.70), under the roof, warm white; the mod's own, the game's inside has none |
| The red lamp | `kAlarmAt` (0.80, 2.297, 0.155), over the panel; pulses with `Frame::alarm` |
| The upper screen, the vision blocks | in the colour of what they show; a shot's flash (`Frame::flash`) comes through them |
| The lower screen, `BlueLight`, the lit letters | steady |
| Everywhere | `kFill`, and 4 of 255 in the air: no gap is a black hole |

- Kept apart are what is steady, the screen's, the sky's and the red lamp's, each with the way it mostly comes from; the frame gives them their colours.
- What moves (gloves, sleeves, toy, sticks) takes its light from a grid of 16 x 14 x 17 places in the air, and throws a soft shade on the steel and on each other: 24 round rods for five things.
- The game's painted light (`m1a2_interior_lighting_d`) is laid over it, but never down to black. Its paint is lifted a little where it is all but black.
- Gloss is widened by how much the normal map varies under a pixel, so no glint sparkles; a grain of half a step hides the bands in the dark.

### The map

Rings at each third of `mapMetres`, a grid, the sight's own field as a wedge, the tank with its hull turned, vehicles as boxes and men as wedges with their heading, goals as diamonds; at the
edge what is farther. 88 marks at the most. Its few letters are strokes in the shader.

### What it costs

Both eyes at 2752 x 2752, four samples, RTX 3080, the card's own time. It swings with the card's clock, so changes were measured in turns.

| Looking | ms |
|---|---|
| straight ahead, left, down | 1.4 to 1.6 |
| on the way back | 1.3 to 1.5 |
| at the glass | 0.9 |

The processor's part is 0.03 ms. The aim was 1.2 ms: not reached. Of it 0.3 are the clearing, the resolve and the copy, about 1.0 the steel. Two samples instead of four save nothing, one saves
0.2 ms. Coarser triangles, less anisotropy, a 16 bit depth and fewer texture reads were tried and saved nothing. Not tried: leaving out what the lenses never show. A slower card was not measured.

Making it takes 2.4 to 2.8 s on three threads below the normal priority (the shaders 0.5 of them), up to 4 on a busy PC. Its targets take about 270 MB of the card's memory at that size.

### Trying it

`cabindrawtest` draws a small made-up inside and holds it against the rules: 68 checks with `CABIN_FILE` naming a `cabin.bin`, 61 without. The card itself draws the same frame with a few
pixels in ten thousand off by a step or two, at the edges of triangles; the checks allow for that. `cabindrawtest pictures <cabin.bin> <outside_left.bmp> <folder> [which]` makes 28 pictures of the
real inside, `look` one from anywhere, `cost` the times above.

## In the running game

`src/cabinrun.cpp` ties the parts to the game; the sums it does with turns, pictures and the shot are in `src/cabinways.h`, by themselves. **None of it has run in the game yet**
(2026-12-26). Tried so far: `cabinruntest`, which runs `cabinrun.cpp` whole, with the rules, the steel, the hands and the drawing, round a made-up game that paints what its cameras
would have seen.

### One frame

All of it on the thread the game shows its pictures on, in `xr_runtime.cpp`'s RenderFrame, but for the cameras.

| | Where | What |
|---|---|---|
| 1 | `CabinBegin`, after the headset's frame has begun, before the controllers are read | whether the sight's own picture is up (no load, film, scene, menu or pause), and the head; the file and the drawing looked after |
| 2 | `CabinPads` in `input::Sync`, or `cabinrun::Settle` where no controller was read | one step of the rules. From here on in the same Sync the tank's sticks and triggers are the cabin's (`cabinrun::Feeds`), and a grip it uses is nobody else's till it is let go (`cabinrun::Grip`) |
| 3 | `DrawCabin` in `BuildStereo`, when the game's picture is finished and before it is copied for the headset | the eyes located once more; the picture copied; the cabin drawn over it for those eyes, and the headset told those |
| 4 | `cabinrun::Follow`, before the next head's turn is handed to the cameras | as much of the head's turn and place as the rules say: all of it at the glass, none in the seat |
| 5 | `tankrun.cpp` BuildFrame, on the thread that builds the game's cameras | the level frame turned up after the gun by the share the head doesn't have, and noted by the pose's number how that picture is drawn |

While he is in the full view each of these is one look at a flag, and nothing is drawn, asked or changed; `cabinruntest` holds the picture there against the game's own, pixel for pixel.

- **The picture on the screen.** In the full view the game's picture is level and the gun's cross moves in it. On the screen it is the sight's own: the camera turns up and down with the
  gun, so cross, shells and heading stay in its middle. Between the two the share goes over (`cabinways::RiseOf`). A picture is shown a frame or two after its cameras were built: each
  one's share, gun, hull and place are kept by the number of its pose (`cabinways::Pictures`), and the drawing is told those, never today's.
- **The way out begins on the very picture.** While the full view still lies over the cabin (the first 10 cm) the cabin is drawn for the eyes that picture was drawn for
  (`cabinrun::AsDrawn`): in the test the gun's mark stays where it was to a tenth of a pixel, till the window turns into a screen. After that, for the eyes as they are now.
- **What the mod does elsewhere with a finished picture stays off it**: the edge fill, an eye's held half, and the two meters of the picture's pose. The picture cards come after the cabin
  (`LateCards`), by the eyes it was drawn for. The mod's tips and its GRIP signs are in the game's picture, so they are on the screen.
- **None of the mod's hooks takes the cabin's drawing for the game's**: `src/cabinown.h`.
- **Nothing is held on the game's picture from one frame to the next** (its view is made and let go of with each), so a change of its size finds nothing in the way.

### Ready, and gone again

- The level is known by its sub-levels' names (`Levels/SP_Tank/...`, `Levels/SP_Tank_b/...`), or by him sitting at the tank's sight. Then a thread below the game's own priority
  makes or reads the file, the steel, the hands and the drawing, one after the other; the file's 32 MB are let go of after it. Not begun with less than 300 MB of the game's memory free.
- The first picture of the first way out is where the drawing makes its targets (about 270 MB of the card's memory): 0.8 ms of the processor's and 12 to 14 ms more of the card's, once.
  Measured beside a running game on a GeForce RTX 3080 (2026-12-26): one picture may come late there. The next cost what every other one does.
- A game's device that lets one thread alone make things: that thread makes the drawing, in one go. (BF3's isn't one as far as is known; the log would say so.)
- The mission left, `tankcabin 0`, or another device: all of it let go. Something that fails is made again after 5 s, three times at the most; then the tank is as without its inside,
  and the launch report has a line that says why.

### A shot, the lamp

- The cannon's shot is `gunrumblerun.cpp`'s (its count of the game's own shells): the cabin rocks 1.7 cm back and 0.4 degrees up and is still after 0.4 s, the flash through the sight
  with it. With `gunrumble 0` there is no count and so no rock.
- The red light: see the last section.

### In the log

`Cabin: ready: its file in ... s (... MB), its steel and its arms in ... ms, its drawing in ... s; ... MB of the game's memory free (... before)`, then what the rules say (`in the seat`,
`both hands on the monitor`, ...), what the screen shows (its size) as he comes out, every 10 s what the cabin costs (the card's time and the processor's, a picture), and how long he was
out. `tankcabinlog 1` writes a line a second: where he is, the head's share, the picture's own, the gun, the hull, the head's place, the hands, what the tank gets, the marks, the life.

## How it leans, shakes and turns red

`cabinways::Rock` goes with every picture (`tankrun.cpp` fills it as it builds the sight's cameras): the hull's place, its up in the level frame that looks
where the sight does, and that frame. A recording of 79 seconds of Thunder Run (`tankcabinlog 2`) said what the game itself does: the hull moves with
every picture, not thirty times a second; a shot throws the standing tank 20 cm and 4.4 degrees, at up to 71 degrees a second; at 45 km/h over the desert
it goes 15 to 40 cm up and down and tips by 10 degrees in a second; and the game's camera has no shake of its own beside the hull's.

- **The lean** is the hull's own, one to one and not smoothed (12 ms): the cabin turns the short way from upright to the hull's up, about his head, with no
  turn to the side (`TiltOf`). Over 10 degrees it grows less and less, 20 at the most (`LeanOf`): the tank had climbed a wall at 35, and the monitor was gone.
- **The shake** (`Sway`) is what a seat that gives like a spring, a swing and a half a second, leaves of the way his head's place over the hull goes: 7 cm at
  the most, nothing smoothed. Along the way he drives nothing is felt: the pictures' times are uneven by 3 ms, which is 4 cm at 45 km/h, and the
  spring made of it a sliding to and fro, 2.6 cm in the mean, that looked like a zoom going in and out. Standing, a shot's jolt is felt along it too.
- **A shot** adds 3.8 cm and a degree at once (`KickAt`), **a hit** 3.5 cm and 1.3 degrees from the side, the next one from the other (`BlowAt`).
- No eye is rocked through the steel: a ball round his head goes along what it meets (`cabinspace::Slide`). What is outside stays where it is; the monitor's
  middle stays on the gun, and the horizon in it leans. In the full view, whose picture is level, there is none of it.
- **The red light** (`Alarm`): the game writes WARN on its screen from the first hit until the tank is whole again, about 11 seconds after the last one
  it begins to mend. So the light is red while `cabinmap::OwnLife` is under 99.5 %: seen on and off with the sign. It beats 1.6 times a second for 3 seconds
  after a hit, and all along under 25 %; never faster, however many hits come (three flashes a second and more can harm people).
- **The lamps** are turned down to `tankcabinlight` (0.08). Under 0.2 only they go down: what the monitors, the day and a shot throw on the steel stays.
