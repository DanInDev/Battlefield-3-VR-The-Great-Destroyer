# Whatever is let go of lands on what is there

The owner, 2026-12-22 00:08: "even sometimes like dropping a magazine on top of a box or certain area it would still sink through.. does the collision now work
for every single level especially when I'm prone?"

Code: src/landing.h (the rules, no game calls), src/landingstep.h (round loose::Step), src/landingrun.cpp (in the game), src/coarseshape.h (what only the coarse
shapes have), src/dropgrid.h (the proof), src/ground.cpp (`Way`, `CastBoth`). Test: tools/landingtest.cpp. weapon.txt: `landing`, `groundcoarse` (both on without
a line), `landinglog`, `dropgrid N`.

## Why it sank

1. **It started under the surface.** (This one is certain: the test does it with the old rules.) A loose thing asked for the ground straight down from its own middle. The player sits in his room: his real hand goes into
   a crate, a desk or, prone (his eye 0.3 m over the game's ground), 10 to 40 cm under the floor. The ray down from there finds the next surface, or nothing.
2. **Some surfaces are only in the coarse shapes.** A prop in the game's data has up to two shapes: a coarse one that characters run into (`RBTypeCollision`) and a
   detail one that bullets hit (`RBTypeRaycast`). The mod's rays asked for the detail ones (flags 0xB5). Counted in the game's files, of 1,393 props:

   | shapes | props |
   |---|---|
   | both | 915 |
   | the coarse one alone | 315 |
   | none | 163 |

   (With the levels' own houses, streets and the multiplayer maps' props: 4,066, of them 2,370 with both, 1,242 with the coarse one alone, 454 with none.
   prop-shapes.txt names those with the coarse one alone and with none.)

   **Read later in the game's code (docs/research/solid-world.md, section 8), not yet proved by a ray in the running game:** where a prop has no detail shape
   the game's own detail ray takes its coarse one instead (005D1BA0; for a group of meshes 005D1500, 005CE160, 005CE440). If so, the 315 were never gone
   through for want of a shape: the sandbags and boxes a magazine sank into were cause 1, and the coarse rays matter for floors like Swordbreaker's
   overpass, where the detail ray found nothing at all in the logs of 2026-12-02 to 12-04. Either way both rays are cast and the answer is the same; which it
   is shows in the drop grid with `groundcoarse 0` among sandbags. The owner's six ("Sandbags, shelves, counters, containers, boxes, cars.. man ALL OF IT"):

   | | the coarse shape alone | both shapes |
   |---|---|---|
   | sandbags | sandbags_single, _wall_straight (base, chunks), _end, _mount, sandbag_01_pile01, 02 | sandbag_01_single, _straight, _curve, _pillbox, _mount |
   | shelves | metalshelf_01, storeshelf_02, shelfwall_01, subwaytrain_shelf_01, ir_windowshelf | bookshelves, storeshelf_01, woodenwallshelf_01 |
   | counters | me_cafewallcounter_01, shopcounter_01 | me_cafecounter_01 to 05, servicecounter_01, shopcounter_02 |
   | containers | container_red, container_blue, shippingcontainersmall_01, container_04's doors | container_01 to 05, recycling and missile containers |
   | boxes | cardboardbox_01, plasticcrate_01, smallcrate, largecrate, palletbox_01, ammopallet_01 | cardboardbox_open_01, cardboardboxes_02a to d, crate_01, wooden crates |
   | cars | the far ones, fuel trucks, the carrier's tractor 01b | civiliancar_01 to 04 and their wrecks, vans, trucks, the police van |

   How many stand in each level's own groups (instances, not kinds):

   | level | both | coarse alone | none | not read |
   |---|---|---|---|---|
   | sp_bank | 4001 | 3641 | 648 | 485 |
   | sp_earthquake | 4752 | 862 | 928 | 513 |
   | sp_earthquake2 | 3601 | 2477 | 412 | 536 |
   | sp_finale | 2280 | 893 | 626 | 31 |
   | sp_jet | 325 | 1084 | 1463 | 0 |
   | sp_new_york | 180 | 49 | 19 | 0 |
   | sp_paris | 5037 | 3537 | 1520 | 280 |
   | sp_sniper | 3619 | 2236 | 760 | 737 |
   | sp_tank | 2227 | 995 | 2096 | 15 |
   | sp_tank_b | 1517 | 893 | 275 | 308 |
   | sp_valley | 1161 | 342 | 495 | 0 |
   | sp_villa | 2300 | 1950 | 322 | 0 |

   So about every third of those standing in the levels (18,959 of 59,523, many out of reach) has the coarse shape alone. On Swordbreaker's overpass the ray
   down from his eye with the detail flags found nothing, with the coarse ones his floor to the centimetre.

   Those with **no** shape at all are what one expects to pass through: bushes, wires, litter, small debris, car shadows, signs, far backdrops. Four that aren't:
   metal stairs (`stairsmetal_01`, x30 in sp_tank_b; their steps may have a shape of the level's own beside them), the rugs, `office_glasswall_mount_02`
   and Paris's railings. A thing falls through those onto what is under them.

   The server's own world (0089DE8C, where the game's dropped guns fall) hasn't been read, only reasoned about: both worlds are made of the same level and
   prop files, so a prop without a shape in those has none in either.

## What is done

* **Both shapes** (`groundcoarse 1`, ground.cpp `CastBoth`, the rule in coarseshape.h). The rays of the loose things are cast with the detail flags and with the coarse ones. The coarse
  answer counts only where there is no detail shape: coarse shapes are also ramps over stairs and hulls round cars, and there the detail is right. Five detail rays
  go 1.5 m into the face, and what each meets is told by whose it is: the same prop's (its own entity): it has a detail shape; a place where the coarse shapes
  have a surface as well: another thing's (the street under a sandbag, the wall behind a shelf), which says nothing; else this prop's own drawn body (a bonnet
  under its hull, a step under a ramp), and the detail is right. The entity alone can't say it: most props stand in the level's groups, hundreds of them one entity.
  A steep face counts with its top less than 1.2 m further up, or higher when it's a mesh the level draws with nothing of its own 90 cm round it (a container,
  not a window filled in the coarse shape). The level's unseen walls (no kind known) stop nothing, and nothing lies on their tops. That is all that tells one:
  an unseen wall placed as an ordinary prop (the files have some named invisiblewall and block_) looks like any other mesh to a ray.
  For any other caller: `coarseshape::Worth` and `coarseshape::Alone` take a cast function and know nothing of the game.
  Remembered 4 s for each half metre. The ray down under a dropped grenade is one of them; no
  other caller's rays are changed (the bullets, the knife, the solid world, the feet).
* **The start** (`Check`). A ray from the eye to where the thing was let go of. Something met: it begins on the near side, on a top or a floor lying on it by its
  own shape, or before a wall and falling from there. What must not catch it is told by a second look, all its rays at once:
  - reached over or round: along the face from the eye, then straight through it, both clear: open;
  - narrow: nothing 7 cm to both sides: a rail, a post, a branch: passed;
  - thin: a ray back from 6 cm behind finds the far side, and it's steep: a fence, a sheet: passed. A thin top (a desk, a car's roof) still catches, and so does
    the side of something hollow (another face within 25 cm, or a lid over the place and a far side behind it);
  - soldiers are never met (the flags).
  Each hand's own way is looked at every 28 ms while it holds something or nothing, and 30 cm past it, so mostly the answer is there in the frame the hand opens.
  Else it comes one to three frames on, and the thing is drawn on its way there over 50 ms. The real hand's place is used, not the drawn one's.
  A hand that got where it is through the open (under a desk's top from its front, over a shelf's lower board) isn't inside anything, whatever is between
  it and the eye: each hand keeps the last place seen open and the way from there on, and what it lets go of there falls from there.
  The way begins at the drawn head, or at the soldier's own eye where the head itself is in something.
* **The way.** Each thing keeps one point known to be in the open. Each ray goes from there to 0.1 s ahead of it, so however late or lost an answer is, nothing on
  its way is passed: one that went through all the same is put back where it went in, and bounces there. The ground under it is asked from that point's height.
* **Its ends and sides.** Near the ground its two far ends are felt for from its middle while it moves; lying, both ends and both sides once more.
* **Lying**, its ground is asked again every 0.25 s by a new ray (the old one, kept up to 20 s, answers till that's back) and what its ends lie on is looked
  at in the same time: broken or driven away, it falls on, 5 cm lower within 0.63 s in the test. A casing looks every 2 s.
* **Rays**: 12 a frame at most besides the ground's own six and after them, 0.3 ms at most on the game's thread. Telling whose surface a coarse one is
  takes up to 46 casts more, for the ground's six as well: 0.15 ms a frame for all of them together, but the frame's first is always finished, however long
  (else a dear one would never be told). What's left over is asked again. With nothing in the world only the two hands' looks are cast.
* **No rays to be had** (`ground 0`, resting 5 s after a fault, a bf3.exe not known): the soldier's feet hold it from its first frame.
* **`landing 0`** is the game as it was before this: the coarse answers go with it unless `groundcoarse` has a line of its own. It can be written while
  things lie and fall.

Every loose thing goes through it: magazines, the M240's box, shells, casings (one ray each 50 ms), the round a lever throws out, a gun let go of. A dropped
grenade flies by its own rules (grenades.cpp): its start alone is put right, by the hand's look. A gun a scene took away and gave back where it lay isn't moved.

A floor he walks on himself: the coarse shape's height where it stands 0.5 to 4 cm over the detail's, both level, at his own feet's height (`coarseshape::Walked`, since the street outside Comrades' lobby, 2026-12-22:
floor-guns.md 7.5). A table's box, a ramp over steps: the detail, as before.

Since 2026-12-23 a loose thing's rays ask the mod's own shapes of what has none in the game too (crates, barrels, rubble a broken thing left: `src/solidprops.h`,
docs/research/solid-props.md; "solidprops 0" as before): a magazine let go of over such a crate lies on it (solidpropstest's L rows).

## The proof in any level

weapon.txt `dropgrid 1` (then 2, 3, ...: each new number once): 24 magazines of the gun in the hand round the soldier within about 9 s, a third from a hand's
height, a third 5 to 40 cm under the surface, a third thrown at the nearest walls and tops. Each is judged by rays of its own once it lies, and by the way it
took: where that way last went through the surface over it, a ray there says whether it's solid. Under a floor however thin it FELL THROUGH; under a bench by
its open side it lies there, and the line says how many do. One line:

`Drop grid 1: 24 let go of (prone, eye 0.30 m over his feet, at ...; 8 walls within 7 m, 2 tops): 24 lying on what is there, 0 fell through, 0 inside something,
0 hanging; the deepest 0.1 cm; on: terrain 9, static 11, group 4; 8 s`

and one for each bad one with its place. `landing 0` and another number: the same as it was before. `groundcoarse 0`: the detail shapes alone. It judges by the
game's shapes: something drawn that has none isn't told of (that needs the picture's depth: not done). A gun with a
magazine must be in the hand, and the mod must be drawing hands (the pretend headset is enough; without any headset nothing is let go of).

A second line says what a ray begun inside something does in the game (nothing, or its far side): not known yet; the code works either way.

## Proven offline (tools/landingtest.cpp)

Worlds of boxes; 40, 60, 72, 90 and 120 frames a second; answers 1, 2 and 6 frames late, none or 30% lost; a ray begun inside something in the three ways it may
answer: 24,570 falls. Each of the six above has a row of its own (c1 to c6, c9), and so have a car's hull, a
ramp over stairs, an unseen wall and its top, and a window (c6, c7, c8, c11, c10). None ends in anything deeper than 1 cm, none under a surface, none hangs. Lying prone with answers one or two
frames late it is on the ground in the very frame it's let go of. The hand under a desk or in a shelf: s13 to s15. `landing` 1, 0, 1 while things lie: k1. No rays: n1, n2.
The drop grid: 2,592 of 2,592 lying; with `landing 0` it tells more than every third as fallen through or inside something; magazines all under a thin floor: every one told.

tools/groundtest.cpp compiles the whole of src/ground.cpp and answers its cast from a made-up world: whose rays go first, how long one answers, the coarse
shapes, the limits on the game's thread, faults, the log's line.

## Not proven

Nothing of this has run in the game yet: the questions are in the hand-over notes (questions_landing.md). Open numbers: the time of the coarse casts (the log's
`Ground:` line counts them by themselves), whether the detail ray takes the coarse shape by itself where there's no other (cause 2), whether a
coarse shape stands clear of what is drawn (a magazine lying a few cm over a sandbag), what a ray begun inside a mesh answers. What can't be told from the files:
a prop of a group whose detail body lies more than 1.5 m under its coarse hull would be taken for one without a detail shape.

## Which prop has which shapes: the reader

tools/propshapes.py reads a dump of the game's own files made by the mod's reader (its first lines have the commands); `list` wrote prop-shapes.txt (`list all`
gives those with both as well), `find sandbag shelf` gives those with such names, without a word it counts, and per level says which stand there and how many.
