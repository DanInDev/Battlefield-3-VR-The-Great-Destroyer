# Loose things of the level in the player's hands (weapon.txt "loosegrab", the toy on without a line)

Wanted: a flat palm laid on a video camera, a chair or the toy dinosaur in Night Shift's mannequin room looks wrong, because in VR those are things to push, pick
up and throw. `loosegrab 1`: all of what's here; `2`: the toy alone, which is also what's on without a line since 2026-12-24 (`src/toygrab.h`, `kDefault`); `0`: everything as before. Sections 2 and 3 go by the hand that's laid on things: they do nothing without `palmflat 1` (off without a line, `src/palmflat.h`, `kOnByDefault`)
and with `handslide 0`. So as a default they take both constants; the log says "only the toy" when that one is missing.

Code: `src/toygrab.h` (the rules, pure), `src/toygrabrun.h/.cpp` (in the game), `src/toygrabdraw.inl` (skin.cpp's side), `src/toygrabhands.inl` (hands.cpp's),
`src/toyrows.h` (the hands on it), `src/loosethings.h` and `src/loosethingsrun.h/.cpp` (the hand by a chair). Tests: `tools/toygrabtest.cpp`, `tools/hosttest.cpp` w26, `tools/toyfit.cpp --check`, `tools/loosethingstest.cpp`.

## 1. The toy dinosaur

### What it is in the game's files

- `objects/toydino/toydino_sp_sniper`, once in the campaign, at (41.474, 72.068, -129.442) in `sp_sniper`'s mannequin room. Its PhysicsData is null: the game has no body
  for it, so nothing of the game's can push it, and none can be given. The mod draws it instead.
- Its mesh (tools/meshtris): near 7530 indices from 0 for the colour, from 7530 for the depth (the shadows'), index buffer 30120 bytes, vertex buffer 76480; far 3222 from 0 and
  from 3222, 12888 and 30832 bytes. The four numbers together are this mesh's alone among 4125. A T. rex on a round base 9.3 cm across, 10.7 cm high, its head to +z.
- Campo plays with it: `millers_dino`, 1911 pictures at 30 a second, moves it by a property connection. Read from the animation: it stands at one place to 48.6 s, is lifted
  0.6 m, and stands again from 53.8 s, 7.5 cm from where it stood and turned otherwise. His scene is played once (Looping false).
- Its draws come by DrawIndexed with its place as the first three rows of the 4096-byte per-draw block, the world's axes. That is read from the other toy of the campaign (Thunder Run's
  start: 138195 of 138223 draws so, build 96's log); this one's own isn't seen yet, and the log says so if it comes otherwise (it's then left alone).

### Whether it's still his

Free once it has been seen lifted by 15 cm and has then stood still for 2 s at the lowest height it was seen; or, his back turned, once it stands so far (7.45 cm, within 1) and so turned (143.8 degrees about
up, within 8) from where it stood before as his track puts it. Another place alone says nothing: whether the level's own place for it is where the track begins isn't known, and the scene's first picture may
move it (`toygrabtest` w7: 48 such starts, none taken for his putting it back). The log says from where to where it moved. Seen only standing where it was first seen it stays Campo's: it stands at the same place before his scene and in a level loaded after it (41.701 72.055 -129.069 in both, 2026-12-24), so looking can't tell them apart.
Where the life began does (`Behind`, read 1 s after its start): the game writes a checkpoint as his scene ends, with the player in this room; the one before it is in the sewers, 74 m off. A life that begins within 30 m of the toy is behind the scene, and it's free once it's
seen standing 2 s. The log: "this life began at (...), N m from the toy: behind Campo's scene with it". In one run of the game the place he was seen to put it at is kept over a new life.

### In the hand

Taken with the grip within 10 cm of its box, or by an arm stretched down over it (22 cm beside, 75 cm over: a seated player's hand never reaches the floor), at once. A fist closed on
its way past takes nothing. Over to the other hand, let go of with the hand's own speed (`loose::ReleaseBy`), dropped if a scene takes the hands or the hand isn't seen for 2 s. Held it is
drawn where it was last while its hand isn't (not seen for a moment), and kept out of floors and walls in the picture alone, as the claymore is (`whackdown.h`'s rules, the loose things' own rays).

The hands on it are fitted on the game's own meshes (`tools/toyfit.cpp`), by its stand: the index under it, the thumb on its rim, the others curled below, the dinosaur upright over the
hand with its head turned to him, in either hand. Deepest anywhere 0.78 to 1.10 mm, thumb and index on it in each. Until 2026-12-24 they held it over its back, all five fingers on it: in the
game the fist hid all of it but the stand's black underside (`--over` still makes that hold).

### Its draw

The near colour draw is kept as the game sent it (`gunhost::KeepAsDrawn`), only from the kind of pass the arms' colour is drawn in, never a mirror's or a shadow's. It's drawn again right after the
arms in each eye, with the rows of the block that say its place replaced (`Moved`); the first person's number in the stencil in a hand, the world's lying. Its own depth draw is the shadow maps',
so in the hand's depth passes its colour draw is drawn for its depth alone (`gunhost::Fns::depthOfColour`, off for everything else): without it the motion blur would take it for the world's and
blur it as the head turns.

The game's own is left out by its mesh and its place, in every pass, only while the mod drew it in the last 3 pictures: never both gone.

### Let go of

A body of its own in `loose.cpp`: 180 g, its base's rim, head, tail and claws where it touches (26 points), resting only as the physics have it. 300 let go of on a floor, every way
up, some at over 6 m/s: all at rest within 3.5 s, none more than 0.5 mm in or over, some standing. It lies till a new life.

### What it can't

No shadow once the mod has it (as nothing lying has). Carried out of the room it stays in the hand, but may be lit as in the room (the rest of its block is the room's). Through a scope's picture the game's own is
seen where it stood.

## 2. The hand by a chair, a camera, a work light

A palm laid on one of these was turned to whatever face the rays had last met, by up to 23 degrees and its fingers by up to 68 (`loosethingstest`, a chair); as the thing gives way the next face is another.
With `loosegrab 1` the hand by one of them stays as it's held and is only kept out of it, as by a ladder's bars (`palmbar.h`'s `thin`).

Which is one: a thing the game moves (`ground::kMoving`, its DynamicPhysicsEntity) whose own box, read at +0x60 and +0x70 of it (what the game's constructor gets from the shape's getAabb with no
turn, 005CA200), is no longer than 1.80 m and in its next side no longer than 1.20 m. By their meshes: the camera 0.92 x 1.46 x 0.79 m, the chair 0.56 x 0.99 x 0.60, the work light 0.93 x 1.00 x 1.06, an
oil drum 0.74 x 1.14 x 0.74. A door (2.1 m) and a car aren't. The material alone doesn't tell it (12104 and 12113 are floors' too). Whose a face is, is asked by its place: within 15 cm of such a
box where the box is now.

In the first third of a second at an edge the rays don't know yet the hand may hover up to 2.3 cm over it; then it touches (1.4 mm at the most). It's never in it (0.99 mm). Not seen in the game.

## 3. A chair, a camera pushed by a hand, carried by its grip, thrown

`loosegrab 1` alone (3 is all of it but this). Addresses are the original build's; `gamebuild1210_loosepush.h` has the update's, both checked against the dumps by `loosepushtest`.

### What they are

`BangerEntityData` things of the level. There are two of each:

- **ServerBangerEntity** (vtable 020DA480, its physics at +0xA0): the one the physics really move. Its slot 30 (00A4AAC0) copies the body's place out each tick.
- **ClientBangerEntity** (vtable 02143810, physics at +0xB0): the one that's drawn and that the hands' rays meet. It only follows the server's; a push on it would be written over by the next state.

The physics of both is a DynamicPhysicsEntity (vtable 020841B8): +0x30 the entity it belongs to, +0x60 and +0x70 its box, +0xA0 its hkpRigidBody, +0xC4 and +0xC8 its constraints and how many. The body: +0x08 its world,
+0xE0 its motion (a vtable), +0xE8 the motion's kind (1 to 3 and 6 move, 4 is put where the game wants, 5 fixed, 7 a character), +0xF0 its place, +0x170 its weight's middle, +0x1A0 one over its inertia and
its weight, +0x1B0 and +0x1C0 its speed and its turning.

### How the game moves one itself

| what | where | takes |
| --- | --- | --- |
| a knock at a place | 005C5850 | the DynamicPhysicsEntity, the knock (N s), the place |
| a speed | 005C5A20 | it, metres a second |
| a turning | 005C5AA0 | it, radians a second |

Each wakes the body first (015828C0: its island among the awake ones, 0159EBA0 and 015837D0) and then goes by the motion's own function (+0x50, +0x40, +0x44). A bullet's push on a ServerBangerEntity (its slot 51,
00A43620) is the first of the three, so a loose thing takes that at any time in the server's tick.

**A soldier who walks into one** does the same. The physics manager's slot 4 (005E4400) first moves every soldier (005D87D0, each one's CharacterPhysicsEntity 00592160, its Havok character's own step 015F96F0), and only then
steps the world. In that, for each contact with a body whose motion's kind isn't 4 or 5 (015F6AE0, at 015F6C1E), it works out a knock along the contact's way in from how fast the two come together and what the body weighs there, no
harder than the character's own strength allows, wakes the body (015828C0, at 015F6F8C) and calls its motion's +0x50 with the knock and the place: the very two calls 005C5850 is made of. So a hand's knock is what the soldier's
own body gives such a thing, a moment earlier in the same tick on the same thread. (`loosepushtest` G1 checks those calls in the dump of the original build.)

### When it's safe

The server's tick (009FAF90) updates its entities first (009EFBB0; the mod's interaction hook in `pickups.cpp` runs in there, on that thread) and steps the physics last (009EFC10, 0118D820, the physics manager's slot 4
005E4400, 005DD360, 005D8520): that one hands the step's jobs out and waits for their end before it goes back. So at the hook no step is under way, and a call there is where the game makes its own (a soldier's own knocks come right before the step, on that thread).
Read from the code alone; not proven in the running game.

Before any call the seven pieces of code are compared whole with what was read (`NotAsRead`); each is called under a guard, a fault turns it off for the session and says so; one thread alone, the first that came.

### Which, and the server's own of it

One of the size of section 2, of 1 to 90 kg, its server's body of a kind that moves, with no constraint on it, and none a mission's logic goes by. Not a door, a vehicle, a man, a gun: other classes. The server's one is found by reading alone: the server world's
list of that class ([0236B60C], +0x820; each class's number is in its type), the same box within 2 mm, the nearest within 60 cm of the drawn one.

Whether a mission goes by one was looked up in the levels' own files: every reference to a blueprint with a BangerEntityData, and every event, property and link connection of the twelve missions' levels. Of 203 such things placed,
five have a connection at either end, all oil drums: one in The Great Destroyer (-77.52 49.58 1174.31), one in Kaffarov's cellar (-232.08 274.11 -417.80) and one in each of its three burning groups. `kMissions` leaves those five
alone by where the level puts them. The room's camera (38.56 72.01 -129.96), work light (38.15 72.01 -130.78) and chair (40.55 72.01 -130.09) have none. What a file can't say: whether a man's path or a scene is in the way of one put elsewhere.

### Pushed

The hand's own rule (section 2) says where it touches. How fast the hand goes is its controller's speed and how he walks and turns there (`Walk`: the real palm's way through the world over 0.08 s, less what its controller went
meanwhile; under 0.15 m/s none), so a hand held out pushes a chair on as he walks. Of two things side by side it's the one its rays met there. Each tick the server's one gets a knock at that place, along the face's way in, that brings it there to the hand's speed: the share of the body that gives
there (`Gives`: low down it slides, high up it tips), never more than an arm's 260 N, never a pull, and up to 4 a second of how far the real hand is ahead of it. 30 kg pushed low goes as far as the hand within some
centimetres at 30, 60 and 90 ticks; a camera pushed at its head goes over; 88 kg hardly move.

What a hand knows of a thing (where its rays met it) was kept as places in the world for up to a second. Of a chair pushed away the glove stood still at them, up to 25 cm off or in. `loosefollow.h` takes them
along with the thing each picture, and the answers still under way as well: in the made-up world the glove is on the chair to a tenth of a millimetre all the way, at 0.3 and 0.8 m/s, the server two pictures behind.

### Carried and thrown

A grip that closes with the hand on it (not one closed before) holds it. The server's one is led after the hand by its speed and turning, with at most 420 N a hand; it is never put anywhere, so a wall still stops it. Too heavy for
that it's dragged (60 kg: one hand drags, two lift). The second hand may come to it later: it's told what the thing is by what the first one's tick found. By both, the line between the two held places goes where the
line between the hands is, so one end raised tips it, and about that line it turns as the wrists do (`Together`); as one lets go the other has it as it is then. Let go of it keeps the hand's speed, 5 m/s at the most. Let go of too, and the log says why: a scene, a hand not seen for 0.4 s, the thing gone, more than 55 cm from the hand for 0.7 s.

The hand is drawn ON the thing, where it took it (the solid world's own push, which looks at the glove as tracked, is left out for it: `solidrun.cpp`; and a glove that was lifted onto the floor stays where it holds as that lift goes): so it lags the real hand by what the drawn one lags the server's, and its fingers stay as they were before the grip closed. That is no fitted grip.

`palmguard.h` (the flat palm's last word on where it's drawn, a branch of its own) keeps where the glove and its skin were drawn last, as places of the world: `loosefollow.h` (`Drawn`) takes those along with the thing too, once a hand has them.
Put together with it, the glove a carrying hand gets (`loosepushrun::Hand`, in `palmflatrun.cpp`) has to stay behind that last word, not before it.
