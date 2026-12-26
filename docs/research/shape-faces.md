# The game's physics shapes as faces

How `src/shapenear.h` finds every solid face round a hand in the running game's memory. Everything here was read on 2026-12-23: the code out of the game's images, the numbers out of the
running game (Rock and a Hard Place, the build of 2026-12-10). Addresses are the ORIGINAL build's unless a line says otherwise. Only reads; nothing of the game's is ever called.

## 1. What's there: the lists

The client world (pointer at `023813A0`) + `0x844`: the lists the game's own ray cast walks. Three grids count for a ray: lists + `0x45CD0`, + `0x4B820`, + `0x51370` (a fourth, + `0x40180`,
has what's drawn). A grid: how many cells at + `0x5B44` (9 at most), cell c at + `0x120` + `0xA04` * c: pointers to its chunks (512 at most), how many at + `0x800`, how many things each chunk has at
+ `0x804` (a byte each, 64 at most). A chunk: 64 balls of 16 bytes (middle, size), then at + `0x400` 64 entries of 12 bytes, the first word the physics entity itself.
About 3,000 balls in that level. Taking one out moves the last one into its place: a thing not at its place in a chunk is looked for in all of them once.

## 2. The entities

By their vtables, as `src/ground.cpp` has them.

**A static mesh, something that moves** (ray test `005D1BA0`):

| at | what |
|---|---|
| +1C | flags: bit 31 many parts; bit 30 all parts count as part 0; bit 24 with +20 zero: the coarse body's shape as one |
| +30 | its owner (unseenwall.h) |
| +40 | places set by an animation, or 0: 32 bytes each (place, size in w; a turn as x y z w), the first its own, then one a part |
| +80, +84 | which parts are there, a bit each, and how many parts; over 32 parts +80 points to the bits |
| +88 | its places, 64 bytes each: three axes, then the place |
| +90 | each part's shape (one part: the shape itself, else an array) |
| +94 | which place each part has, a byte each (one part: in the word itself); FF: the first |
| +9C | its physics data: +C its head: +1C/+20 the parts' materials (bytes), +28/+2C the materials (low 24 bits: the index a hit has) |
| +A0 | its body: +10 the coarse shape, +F0 its place, +140 its middle, +1B0 its speed, +1C0 its turning |
| +A4 | the detail shape itself, 0: none (then the coarse one stops a ray that asks for detail) |

A detail list with bit 31 set: part i is the shape [+90][i], at its own place, if its bit is set. Otherwise one shape at the first place, a list's children left out by the bit of their own word (+8).

**Something breakable** (`005BDF80`): bits +C0/+C4, data +C8, body +EC, detail +F4. Its place where there's no animation is asked of its owner by the game; the body's is taken here.

**A group of meshes** (`005D1500`, `005CE160`): body +60, its shape a tree (kind 10) round an extended mesh (kind 14); bits +68/+6C, data +70; a table at +CC of {physics data, detail shape or 0}, how many
at +D0 (16 bits). The extended mesh's members at +C4 (how many +C8), 0x40 bytes each: +10 the number of its first part, +14/+18 its coarse shapes, +20 its turn, +30 its place. A coarse shape's word (+8):
bits 0 to 7 its part (from the member's first), 8 to 15 its material in the group's data, 16 to 27 its row in the table. A row's detail shape is met in the place of all the member's coarse ones, once.

**The terrain** (`005CB9F0`): body +80, its shape kind 13: +10/+14 how many samples (4096), +20 the step (1 m), +60 the heights. Those: +64 a tile's step as a shift (7), +68 tiles a row, +70 the tiles, 16 bytes
each {x, z (16 bits each, its first sample), +6 its own shift, +8 its samples}, +104 samples a row in a tile, +154 metres a step. The height of a sample (x, z) (`005D7850` in the build of
2026-12-10): `samples[((z - z0) >> own) * row + ((x - x0) >> own)] * metres`. Each square's two triangles share the side from (x, z) to (x + 1, z + 1).

## 3. The shapes

The kind at +0C, its own word at +08. The word at +04 counts who has it: it changes.

| kind | what |
|---|---|
| 1 ball | +10 its size |
| 2 cylinder | +10 r, +14 R: R + r wide, its ends (+20, +30) r further out (`015E2BF0` in the build of 2026-12-10) |
| 4 box | +10 r, +20 half: half + r each way |
| 5 capsule | +10, +20, +30 (none met) |
| 6 hull | +20 half and +30 middle of its box, +40 corners four at a time (x x x x y y y y z z z z), +4C how many, +50 planes, +54 how many; the corners lie on the planes |
| 9 list | +18 its children, 16 bytes each (the shape first), +1C how many |
| 10 tree | +44 what it's round |
| 11 moved | +18 the shape, +20 by how much |
| 12 turned | +18 the shape, +20 three axes and a place |
| 14 extended mesh | above |
| 16 packed mesh | below |

**The packed mesh.** +2C its second byte: how it has its materials (1: one a chunk). +54/+58 transforms (48 bytes: place, turn, size). +60 big corners (16 bytes), +6C/+70 big triangles (20 bytes: three
corners of 16 bits, +0C material, +12 transform or FFFF). +78/+7C chunks, 80 bytes: +00 from where, +10/+14 corners as 16-bit steps (how many numbers), +1C/+20 indices, +28/+2C the lengths of its strips,
+44 its material, +48 another chunk whose corners and triangles it has (FFFF: its own), +4A its transform. +90 the step (0.001 m), +A0/+B0 its box. The strips come first, every second triangle of one the other
way round; then plain triangles. The corners go round the way out. These arrays begin at any even address. A chunk's own words are the material's place in the physics data's list (`0152E120`).

The game's rays stop at a triangle from either side. So a face with nothing behind it (from its middle inwards the mesh isn't left more often than come into) is a `sheet` here.

## 4. How it was held against the game

- Another reader (Python, written apart from this one) at five places: the car at (1253.8 67.6 -838.2), an airdrop's crates, a stone wall, a rock, a field's fence: up to 330 faces, none missing, none
  too many (`tools/shapeneartest.cpp` S1, from pieces of memory kept in `build\shapenear`, never committed).
- Ten places the game's own rays had met, out of the mod's log (a gun's knock on the car, the wall, a rock): each within the log's own centimetre of a face, each of the ray's own material.
- In the game: weapon.txt `shapenear 2`.

## 5. What isn't read

Triangles of an extended mesh's own (none met), a packed mesh's convex pieces (none met), a triangle alone (kind 3), the terrain's material. A thing with one of those near a hand is said once in the
log ("can't be read").

## 6. When a hand is given to these faces, and when it keeps its rays

`shapenearrun::Round` says true only where all that's solid within reach is known by its faces; false, and the hand is its rays' (`palmflat.h`), as with `handglide 0`:

- the game's lists weren't gone through from first to last yet while a hand was within 1.8 m of here (a hand that held the gun and lets go somewhere else: 13 calls among 3,000 things; also at a run or
  in a vehicle, where the lists can't be gone through fast enough);
- something in reach can't be read, or isn't yet. A hand that has its faces keeps them while the new thing is over 25 cm off, or for 12 calls;
- a floor only the COARSE shapes have is near (`allsolid.h`: Swordbreaker's overpass): the rays' own answers say so, and are believed for a second. These faces are the detail shapes';
- only with weapon.txt `shapenear 1 seen`: a ray was let through there because nothing is drawn (`seenplaces.h`). Without the word such a shape holds a hand that goes by these faces, though its rays
  would let it through. Off, for what the game showed on 2026-12-23: rays were let through on the car's bonnet and in the rubble of Rock and a Hard Place, so a hand would have changed rules there.

In the game that day (Rock and a Hard Place, Comrades' office; builds 110a and 111) not all was known near a hand only in the first one to three seconds after the faces were first asked for, and no
shape came by that couldn't be read.

The log says which ("Shapes near: the left hand goes by its rays: ...").

A shape that's gone, or another's at its address: only the things that have it are built anew, beside the pieces they have, which stay till the new ones are whole.
What it costs (the recorded places, a hand going round, an idle-priority test on a busy PC): 8 us half of the time, 31 on average at a car and a wall of 300 faces, 99 of 100 calls under 107, 998 of
1,000 under 137; a gathering anew all in one call there 160, of which joining 57 (`nearfaces::Join`, was 110). Not measured in the game.

## 7. A hand held behind something, and he walks on (`glidewhole.h`, 2026-12-24)

By the owner's words a hand pushed into something stays on its side of it, however long and far he pushes; and it must not stay behind while he walks. What tells the two apart is whether HE has gone:

- Standing, or leaning by less than 22 cm (`kWalked`): held for good. A hand held up through a table's top from below, or through a partition's side, for 4 s doesn't move (glidewholetest O20, O24).
- He has walked on without it (his shoulder's way since the hand was last with him, less what the hand has come along): after 0.08 s without coming nearer it's fetched. First a way is looked for, for all of
  the hand as it's drawn (some 40 balls found from its own skin: `MakeCover`, `Whole`), a few steps in every picture: drawn back toward where his shoulder last saw it from, or aside by 7 or 14 cm, or
  back along its fingers where they're caught, then straight to its end or by a place on his side of that. The end is the real hand where he sees it and it's in nothing; else the place where he'd come upon
  what that is in from his own side (`ToHave`): a hand trailing at a table's edge comes up onto the table and goes along it with him.
- On that way it stays turned and bent as it was held, goes at his own pace and up to 1.5 m/s more (from further than 50 cm off as fast as brings it there in 0.35 s), starts and ends softly; once the rest is
  free its turn and its fingers go to the real ones. Caught on the way it looks for another from there. Only after three failures, or from more than 80 cm off with none, is it there in one picture.

Measured (glidewholetest O21 to O23: a doorway, a post, a table's corner; 1, 2 and 4 m/s; open and a fist; three ways of holding the hand; both of a pair; 36, 72 and 144 pictures a second; 648 ways):
no leap in any, the largest step 5.4 cm in 1/72 s past the real hand's own (at 4 m/s; at 1 m/s 4.0); behind for 0.5 s on average in a doorway, 0.88 s at most. The rule before that leapt in 332 of them, by
up to 1.7 m in one picture, the one before that in 170, and left the hand behind for good in most doorways.

## 8. A hand that hangs at an edge (`glidewhole.h`, 2026-12-24)

Over a box's lid, over its edge and slowly down before its front the palm has a way on, and a finger lying on the lid, the thumb round the corner or the heel holds the rest of the hand there: it hung at the
edge while the real one went on, up to 35 cm from it, and whether it slipped off hung on less than a millimetre (so 36, 72 and 144 pictures a second gave different ways).

- It hangs (`hangs`) when it has come no nearer to its palm's place for 0.08 s, that being more than 3 cm on.
- Then all of it goes by as it's drawn, its turn and its fingers kept (`Hook::all`): with its own skin's points against the faces (`SkinOff`, `OffBy`) off what it lies on by so much as lets it by, on, and
  down onto the other face, eight bits a picture, in touch all the way; 1 to 2 m/s. Its hull's balls (`Whole`) are up to 2 cm too big for that: with them it stood 2 cm off.
- Only where that brings it nearer to the real hand by 4 cm and half of how far off it goes; it begins only while he moves his hand, and not once he has walked on without it (section 7 has that). Begun, it
  goes on to its place even if he stops (`lands`): it isn't left lying half on the edge, and doesn't rest there.

Measured (glidewholetest O25: a box 50 by 40 by 40 cm, lid to front, lid to side, front to side, 0, 2 and 5 cm inside, 0.1, 0.35 and 1 m/s, both of a pair, 36, 72 and 144 a second; 216 ways): further than 8 cm
behind the nearest place for 0.18 s on average (0.76 before), for more than 0.2 s in 76 of them (99), more than half a second in 19 (89), more than a second in 2 (69), never a step of more than 3 cm past the
real hand's own (in 18), off by more than 8 mm in 44 (80); in 5 it comes 0.1 to 0.2 s later than before. The judge, every way (2394): 882 plain to see (932); too far away 88 (160), off his hand 147 (174), turned too quickly 0 (9), too late 5 (10), a step 8 (14); the finger standing
off 93 (90), not still 26 (24), an arm too long 5 (4), fingers not still 53 (52). It costs 66 to 76 us a picture with something near (62 to
73), 99 of 100 under 370 (315).

What it doesn't do: over a partition's end the way round is 24.6 to 26 cm, longer than `kRoundMost`, and the hand stays on its side as before (O20 and O24 ask for that). The picture rates still differ, by 11 cm
on average at their furthest (18 before): a tenth of a second sooner or later over the edge is as much. A real hand level before a front and 0 to 5 cm in it is 10 to 15 cm from the drawn one even where that
comes there straight from before it: its arm lets it turn up no further, so its fingertips stand on the front.

## 9. A thing he is in himself (`shapeprops.h`, 2026-12-24)

The airdrop's crates, barrels and rubble have no physics for the player: he walks and crawls through them, as in the flat game. His hands know them all the same (`solidpropsrun.cpp` finds them, `shapenearrun::Props` hands them in). So a
hand that lay on the ground 13 cm inside a crate's line stayed before it while he crawled on through the crate: up to 10 cm in and for ten seconds on the wrong side of it (Rock and a Hard Place, build 132, 12:17).

- A piece that a shoulder of his is in (`solidprops::Holds`: an open or broken crate as its whole box, a heap up to its top) isn't there for his hands (`shapeprops::In`), from 1 cm in; out of it at 3 cm.
- It's there again once he and both palms are out of it (12 cm), or 0.7 s after he alone is (`kOutForMs`); a hand still in it then begins anew before it (`Anew`: `glidewhole::Forget`), with no way through.
- The log: "Shapes near: he's in N of the pieces the game's physics doesn't know: not there for his hands till he's out", and "out of them again: all there for his hands".

Measured (glidewholetest O26: along the ground through a crate at 0.35 and 1 m/s, the hand 36 cm ahead of him and 20 cm behind): back at the real hand within 0.42 s when it's ahead, begun anew once when it trails,
and no more than 1.1 mm in the crate while he isn't in it. The judge in the game (`solidjudge`) counts a hand in the crate as in it: while he is in it himself that is as it should be.
