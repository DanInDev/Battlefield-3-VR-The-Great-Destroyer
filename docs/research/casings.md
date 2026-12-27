# Spent casings: heard where they land, and seen lying there

The user, 2026-12-22: "is there clinging sounds of bullet casings dropping on the floor"; 2026-11-05: "I want it to hit the floor ... Same thing as the bullet
casings". Every sound here is the game's own recording; none is made up.

## What the game itself does

- **Its sound** (read in the guns' own sound graphs, `sound/weapons/handheld/...`, the same build in each): a sampler of its own picks one take of the shared casing
  recordings and plays it once, 0.45 to 0.65 s by chance after the fire stops (the event that ends the fire's loops and starts its tail). So one set of clinks for a
  burst of any length, and it comes from the gun, not from where a casing lies. The recording goes by the kind of place the level says the player is in: open field,
  desert and forest `762_outdoor`; streets and alleys `762_outdoor_tarmac`; garages and rooms `762_indoor`. Its level goes by the same (M416: 1.0 in a field, 3 in
  a street, 2.5 in a garage, 3 in a small room; the pistols and the M1014 1 to 2; the M240 up to 3).
- Every gun but these plays the 7.62's: the shotguns their hulls' (`shotgun_indoor`, `shotgun_outdoor`), the M320 the .50's. None at all: the launchers, the M82A3,
  the two revolvers.
- **It isn't silenced.** Its level is data inside each gun's sound graph, loaded with the level, so taking it out means writing the game's data gun by gun. The mod
  leaves it: both are heard, the game's once after the fire stops, the mod's each round where it lands. How loud the two are beside each other is a recording's to say
  (questions_brass.md, 2); `casingclink 1 0.7` turns the mod's down.
- **What is drawn**: a small mesh out of an effect at the gun the game holds (src/effects.cpp moves it to the drawn gun's port), gone in 0.75 or 1.5 s, in the air or on
  the ground; nothing lies.

## What the mod does

### The clink (`casingclink`, on without a line; src/brass.h, src/brassrun.cpp)

Each round (the count in the gun going down by 1 to 3 with the fire button down lately, never a count the mod wrote) throws one casing that isn't drawn: out of the drawn
gun's port by the game's own throw (src/casings.cpp's emitters), with the gun's own speed there and the player's walk. So a gun on its side drops them short, upside down
to the other side, over a wall behind the wall. It falls 9.81 m/s2 along rays of the game's own world (`ground::Way`), 0.25 s of the way each, asked ahead: the landing is
known a third of a second before it is due. The rays stop on water (0xB1, where the loose things' 0xB5 goes through it): a casing into a flooded street isn't heard. A wall
sends it back with a faint knock. The first touch plays the recording below; on hard ground one hop follows, 17 dB down, a single shot's too, but none while more than five
are in the air or about to land (automatic fire: it wouldn't be heard, and its rays are saved). No answer from the rays in half a second: the height of the ground the
player stands on. Not stepped for half a second (a scene, a death, a load): what was in the air is let go of.

| Ground | Recording | Level | Loudest 50 ms, a standing man | Pitch | Hops back |
|---|---|---|---|---|---|
| marble, stone | 762_indoor, with its ring (0.7 s) | 0 dB | -35 dBFS | 1.07 | 42 % |
| tiles, glass | 762_indoor, with its ring (0.7 s) | 0 dB | -35 | 1.12 | 40 % |
| hard floor, not known better | 762_indoor, with its ring (0.7 s) | -1 | -36 | 1.0 | 34 % |
| concrete | 762_indoor, its first touch alone (0.28 s) | -1.5 | -37 | 1.0 | 32 % |
| metal | the same | 0 | -35 | 1.05 | 38 % |
| pavement, tarmac, kerbs | 762_outdoor_tarmac | -3 | -38 | 0.95 | 28 % |
| wood | 762_indoor, its first touch alone | -6 | -41 | 0.80 | 22 % |
| gravel | 762_outdoor | -7 | -42 | 1.02 | 8 % |
| dirt | 762_outdoor | -9 | -44 | 0.90 | 8 % |
| carpet, cloth, leaves | 762_outdoor | -16 | -51 | 0.82 | none |
| grass | 762_outdoor | -17 | -52 | 0.90 | none |
| sand | 762_outdoor | -18 | -53 | 0.85 | none |
| snow | 762_outdoor | -19 | -54 | 0.85 | none |
| water | none | | | | |

A roof is anything within 25 m over the head but a tree's leaves (a bank's hall is higher than 5 m). Under the open sky no room rings: a hard floor not known better is the tarmac's recording there, tiles and marble the first touch alone.

- **Its cost**: under 1 us a frame on the render thread in full automatic fire (`brasstest`, all of brassrun.cpp in it), and its rays on the game's own thread, 0.6 a frame
  there; at the 16 to 20 us a ray the installed build logged on 2026-12-22 that is about 11 us a frame. The log's line after each stretch of fire says both, as measured.
- **Never too loud** (the user, 2026-12-22: "Just make sure those casings hitting the floor isn't too loud and make sure it equates to whatever ground we're on"). The levels
  are the 7.62's in the middle of 40 as `brasstest` prints them, from a standing man's gun (the loudest 3 dB more); the loudest 50 ms, as the other hand sounds are measured. For scale: a magazine
  let into the gun -25, a lever -24, a shotgun's own shell landing -29, a fight's noise about it -37 in the middle. The test holds one casing under
  -30.5 and a whole burst's together under -26 (it prints -32.3 and -32.4 at the most). It halves with twice the distance; nothing past 14 m. Panned by where it lies. The player's own footstep has not been
  measured, so "under a footstep" is still the recording's to say (questions_brass.md, 2).
- 18 clips (4 with the ring, 4 of the first touch, 4 tarmac, 3 outdoor, 3 hulls), made on the player's PC from the game's files with the others: 0.7 MB, 8.9 MB with all
  the rest; `soundsinsidetest` allows 9, so the next clips anyone adds will meet that limit.
- By casing: 9 mm and the PDWs a tenth higher, 5.45 and 5.56 6 in 100 higher than the 7.62 they are recordings of. Hulls: their own recordings. The .50: its own.
- Automatic fire: at most six at once, 55 ms apart, the third on by chance, each new one the quieter the more sound, levels spread over 6 dB, a hop never in place of a landing, never a take twice running.
- Not thrown: the 870 (its hull goes at the pump by hand, with its own landing), the bolt guns (theirs at the bolt), the revolvers, the DAO-12, every launcher.

**Which ground.** The one under the casing where it comes down. A ray's hit names the game's record of the material (`MaterialContainerPair`: +8 the pair's own number, a
different one on each level; +0xC the property's index, +0xD the **physics material's**, a byte each, as the game's own type information has it). The physics materials are
one numbering for all twelve campaign levels: read in each level's material grid, no number means one thing on one level and another on the next, by the sound id
(`MaterialSoundId`) and the knife's impact on it:

| Physics materials | Sound id, knife's impact | Ground |
|---|---|---|
| 2, 8, 14, 22, 23, 67, 161 | 1, hard, the concrete's effect | concrete |
| 9, 142 | 1, hard, the general effect | hard |
| 10 | 1, hard, the glass's effect | tiles |
| 17, 120, 140 | 1 and 11, hard, the tarmac's effect (120: water's) | pavement |
| 13, 89 | 9, wood | wood |
| 3, 4, 90, 95, 97-99, 117 | 5 and 6, metal | metal |
| 11, 138 | 4 and 0, soft | gravel |
| 12, 126 | 7, soft | sand |
| 16, 20, 21, 103, 136 | 2, 3 and 10, soft | grass |
| 15, 93, 94, 118 | 12, soft | carpet |
| 18 | 8, water | water |
| 19 | 0, soft | dirt |

Which soft one is gravel, sand, grass or dirt is a reading of the effects' order in docs/research/knife.md 7.5, not a name in the files. **The game doesn't tell marble or tiles
from concrete** by its materials: none of its own was found for them. What tells them is the thing's name (src/floornames.h, 2026-12-22): of the 4,213 meshes in the twelve
campaign levels' surface databases, 38 have a marble or a tiled floor by the name of the surface on them (Guillotine's and Fear No Evil's bank with its vault, Comrades'
lobby and stairs, Swordbreaker's cellar room, both schools, Night Shift's ruined house and mall, Kaffarov's villa, pool house and gate house). A casing's landing asks what the
mesh under it is called (`ground::Way(..., named)`; the way from a hit to a name is unseenwall.h's) and concrete, or a hard floor not known better, in one of those is
marble or tiles. Wood, carpet and metal in the same house stay what they are; `casingground` stands over it. Not seen in the game yet: the log's line after a burst there
says "marble" or "tiles". Which of a house's floors are the tiled ones isn't in the files' names: a bare concrete stair in the villa rings as its kitchen does. A number not in the table goes by the kind of thing: terrain dirt, buildings hard, what moves metal, what breaks wood. `casingground <physics material> <ground>`
names one; the log gives the numbers after each stretch of fire. That the byte at +0xD is the physics material in the running game has not been seen yet: the first sitting
shows it (Comrades' street should say 17).

### The casings seen (`casings 2`, off without a line; src/casings.cpp)

With 2, a round of a gun whose casing can be drawn (the 5.56's and the 9 mm's meshes are known by their index counts, 234 and 114) throws one of loose.cpp's bodies out
of the same port: it bounces, rolls and lies on the game's own ground, the coarse shapes too, for as long as anything let go of lies (`loose::kLieSeconds`: 20 s, the owner's
number of 2026-12-21 for all of them, where he had asked a minute on 11-05), at most 192, the oldest out first. Drawn with the game's own casing draw, kept from an eye's
picture, once in each eye's pass, never in a scope's picture. The game's own casings within 3 m of the port of the gun the game holds aren't drawn while that gun fires;
everyone else's are left alone. The clink is then the seen casing's: its first touch of a floor and its hops, the ground under it by a short ray, a touch with no floor under it a
wall's knock. (In water deeper than 10 cm that short ray finds the bed, not the water: such a casing is heard under it.)

The 5.45 and the 7.62: no count known, so theirs stay the game's own, with the unseen casing's clink (`casingsmesh 1 N`, `casingsmesh 2 N` once `flashsurvey` has
told N). Hulls and the .50 likewise: no mesh of theirs is known. Never filmed yet: off without a line until it is.

Where it hangs: `casings::Update` after `skin::Update` (xr_runtime.cpp), `NoteClear` in depth3d.cpp's Clear0/1, `BeforeDraw`, `KeepDraw` and `HideGameCasings` in
effects.cpp's draw hooks, `brassrun::Before` and `After` round `loose::Step` (hands.cpp).

## The words

- `casingclink 0/1 [volume]`: the clink off or on, and its volume (1 with no number; 0 to 3). Recorded in the game on 2026-12-22 at 1: the mod's casings
  land at -58 to -65 dBA, the game's own beside them at -50 to -56, the player's steps at -39 to -50, the shots at -24 to -28.
- `casingclinklog 1`: each landing a line.
- `casingground <physics material> <dirt|gravel|grass|sand|snow|carpet|pavement|concrete|hard|tiles|marble|wood|metal|water>`: up to 48 of them (`tarmac` and
  `earth` too).
- `casingsspeed <times>`, `casingsspin <times>`: every casing's throw and spin, times these (1). **They move the clink too**, seen or not: at 2 it lands further off and later.
- `casingsmesh <kind> <indices>` (0 the 5.56, 1 the 5.45, 2 the 7.62, 3 the 9 mm), and for looking into the drawing alone: `casingspasses <most>` (6), `casingsanycontext 0/1`,
  `casingslog 0/1` (1). With `casings 2` only.
- `casings 0/1/2`: the game's own where it throws them; moved to the drawn gun's port (as without a line); the mod's own, lying.

## Tests

`brasstest` (the clink, in worlds made of boxes; and brassrun.cpp itself round a made-up game: with the word off nothing asked of the game, played or said) and `casingtest` (the throws, the placements, the mesh). What only the game can say: questions_brass.md of 2026-12-22.
