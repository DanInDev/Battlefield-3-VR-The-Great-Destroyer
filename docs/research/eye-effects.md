# Screen effects in each eye: every pass, what is right, what was wrong

2026-12-21, base 42f5c24. The owner's item: flares from near lights, depth of field and blur right in both eyes, the sky's light rays. Offline work: nothing
was run in the game. What it rests on:

- the 4251 pixel shaders dumped from the game, all disassembled, the ones of the post family read;
- 259 sessions' logs (2026-11-12 to 2026-12-21): the overlay's routing and census lines, the post pin's lines, and the frames written out by the word
  "tail" (every small full-screen draw of eight such logs, listed with its pictures, its target and its viewport);
- the game's code in the saved image, for the flares, the film grain and the ambient occlusion's memory;
- pictures of both eyes taken in Comrades and in Operation Guillotine, one lamp's glow measured in them.

## Why most of it is right without doing anything

Each eye is a whole view of the engine, drawn into pictures of the eye's own size (2400 x 2400), the left whole and then the right. A pass that works on
"the screen" works on one eye's screen: its middle is that eye's middle, a blur never reaches over the line between the eyes, for there is no such line until
overlay.cpp lays the second picture beside the first. What can go wrong is left in three places only: what the engine keeps from frame to frame or for all
views (adaptation, last frame's pictures, a flare's visibility), what it draws by lot (the grain), and what is drawn on the window after the eyes' pictures.

## The passes

| Pass (pixel shader) | In each eye today | Seen how |
|---|---|---|
| Ambient occlusion and its smoothing (3fae3d3cdce3aab0, a7aac91905323ba2, 27ac1df07d90778f, aba16f44, 1f0906bd, fb6b7dfb) | right: each view its own depth, its own last frame and last camera | the memory is picked by the view's number (0x017C01F3) |
| Sky, sun, clouds, far backdrop (78425db3e8d75475) | right: exact while the eyes' pictures are centred, as they are; off-centre it needs "skyrays 1", a word of its own; the sun it draws itself held smaller by "skysun" (flares.md) | eyefxtest s3, skysuntest |
| Sun shafts, radial blur (f3290eb86dc69ea5, a0048b806ddc6feb) | never drawn in any session: nothing to put right | no "tail" list has them |
| Lights' flares and glows (sprites) | **twice as high as wide and three times too big until 2026-12-23** ("flareshape", flares.md); their places right: placed by the view's own matrix from the light's place in the world, once for each view (0x0178BFD0), so each eye has it at the light's own depth | code; measured in two pictures, below |
| ... whether the light is seen (the queries) | **shared**: one ring of four answers for a flare, both views put theirs in it (0x0178B990): a lamp hidden from one eye shines through what hides it, and flickers in the other eye. "ownglow 1" gives each eye its own (src/ownglow.h; below) | filmed 2026-12-22: a lamp through the player's hand, 129 of 129 pictures; the glare over the whole picture missing in one eye for single pictures |
| The sun's flare, its ghosts, the sun's glare (e50685070c30565d) | right; the ghosts removed, the glare at 35 % ("sunglare"); the suns' own glow, that one and the white one (14b9e2a6ee6e989b), held smaller by "whiteglare" (flares.md) | |
| The blue flare across the picture and the sun's other quads (a4a0a347b98ee53c, 52ff5995eb7ca8ff, d0a55b395f652103, 7adfd55823c31c6c: by the colours in their code the blue one is the last, most likely a lamp's; not told apart in the game yet: flares.md) | right by the code: quads of the same draw (0x0178BFD0), into the eye's own light picture before its bloom, about that eye's own middle | the lists hold a frame's last 150 draws: the right eye's quads are in them, the left's never |
| The dirty lens's soft blobs (c201dc354194ebac) | right by the code, the same way; they lie about the line from the sun through the eye's own middle, so at the sun's depth | the right eye's only, in six frames of 2026-11-05 |
| Glares in a magnified lens | the eye's glare floats over the lens: another lane's "scopeglare" | scope-glare.md |
| Bloom (92b873294a1e719b, 536a991ec33eb637, 1200 x 1200) | right: from the eye's own picture; it has no exposure of its own | |
| Exposure (63fc0a4c68c154da, 8a452af4fbd89cbf down to 1 x 1) | **WRONG: each eye adapts by itself** | see below |
| Tone map (24 shaders; 4a68a7d8c656f62f read in the lists) | right but for the two numbers here | |
| ... film grain | **WRONG where its place is drawn by lot** | see below |
| ... vignette | right: about each eye's own middle, held as at 100 degrees by the post pin | |
| ... the colours' split at the edges (chromostereopsis) | the same shift in both eyes; on in the pod's look (1.0, 0.00083) | values only |
| Depth of field by distance (94a5f6c1e17c947d) | right: each eye's own blur over its own picture since 2026-11-25 ("dofroute") | 103 sessions |
| Suppression's blur with a clear middle (2b2ca40a51aa1b4d) | right, the same way | 69 sessions |
| Motion blur (2cd5f7db, 5ad52d4887093c8b) | off for everybody (motion_blur_passes 0): which last camera it would use for the right eye was never looked at | |
| Damage's tint (5553fe3fbb6528bb) | right: the same in both eyes, no picture read | the census |
| Blood spattered on the screen (the same shader, another count) | right: drawn once with the HUD, which overlay.cpp lays alike into both eyes | code; 2026-10-30, when it once reached one eye only |
| The blurred picture behind the pause menu and in a death (8a452af4fbd89cbf, half an eye's size, onto the window) | right: each view's own picture blurred by itself, both laid down as two eyes' pictures | two logs of 2026-12-16 (both pictures of both), overlay.cpp's own count |
| The dirt a level hangs on the screen itself (c5e1435d61066610; till 2026-12-23 taken here for the gas mask's glass) | the same in both eyes, but **ovals twice as high as wide** until its shaders joined the drops' ("lensround", flares.md) | filmed 2026-12-23: Thunder Run, Fear No Evil |
| Water and dirt on the screen: Comrades' sprinklers (e504e3666ebe19b8), Night Shift's rain, Going Hunting's drops; the dirt a light shows on the glass (80 shaders) | the same in both eyes, but **ovals twice as high as wide until 2026-12-23** ("lensround", flares.md) | filmed 2026-12-22 |
| Dust on the screen, any other | **never looked at**: no shader known to be one of them is in any list. The census line that would tell of one drawn for one eye only is in no log since 2026-11-25, which says nothing about an effect no session met | |
| Half-size smoke and glass laid back (ff4e399fb9af0057) | right: the eye's own depth | |
| Edge smoothing (FXAA), diffusion depth of field, distortion | not in any list | |
| Films (5263734114a48778) | one picture for both eyes on purpose | |
| The mod's own orange key (b5f8e197a3f40537, 56df872a53641fae) | on the whole window on purpose | |

## Wrong 1: the exposure

The game measures the brightness of each view's picture and lets that view adapt: two eyes, two adaptations, and one picture brighter than the other. The post
pin has written both eyes' numbers every 30 seconds since 2026-11-25: 7361 half-minutes. In 750 (10 %) the two ended more than 1 % apart, in 219 (3 %) more
than 5 %. Not only for a moment: 17 to 20 % for twenty minutes in one session, 9 % for twelve minutes in the owner's of 2026-12-03, 4.04 against 2.89 at a door
on 2026-12-09. In a scripted film of the Javelin's CLU (2026-12-11, left out of those counts) 1.47 against 5.0 for over an hour. Those are the two eyes' own
numbers, not another picture's: that log counts 2 x 2157 tone maps for 2157 frames, two a frame and no third. Both eyes had 5.0 there as
the Javelin was taken, then 3.5 and 1.8, then 1.47 and 5.0: one eye at a time adapted to something bright. Whether that is the CLU's own glass in front of it
has not been seen.

`eyeexposure 1`: both eyes' pictures are toned with one exposure, the middle of the two (their geometric mean). The left eye is drawn first, so it is moved by
half of how far apart they were the frame before; the right is given the left's number to the bit. Neither eye is moved by more than a quarter (kMostMoved):
eyes up to 1.56 times apart come out alike, and past that each keeps a quarter's move towards the other, with no jump on the way there. Counted again over all
the logs here (10276 half-minutes, sessions copied twice among them): 160 ended further apart than that, 155 of them the CLU film's, the other 5 a minute of a
player's Pimax (1.83) and three single ones. With the CLU's numbers the plain middle would have shown one eye's world 1.8 times too bright and the
other's 1.8 times too dark. A cut (the left jumping by half again in a frame) and a
frame with one eye alone go by the left as it is. The game's own adaptation is left to itself, so nothing feeds back.

## Wrong 2: the film grain

Where the level's grain is set to be random, the game draws its place and its mirroring by lot at every tone map (0x00690800), so each eye has another grain:
it lies in no plane and shimmers. Counted in Thunder Run's sight (there the grain is stretched to the scan lines, at other heights in each eye) and in the
jet's pod; everywhere else both eyes have the same place and the grain is like dirt on the lens. The older word "grainpin 1" copies the place but not the
mirroring, so the grain stayed apart there whenever the two were mirrored differently.

`eyegrain 1`: the right eye's four numbers are the left's of the same frame. The log names the tone map drawn and whether it reads the grain at all (12 of the
24 do): the numbers are filled in for the others too, where they change nothing.

## Wrong 3: the shine on a gun to take

Added 2026-12-22, from a film of that night and the game's code. A gun that lies there to be taken is lit white for a quarter of a second every two (the shaders'
"PickupSpec"). Its strength (0x0078E390) goes by the gun's place and by a clock in what draws the pickups, +0xB4; there is one drawer for each view, and each
steps its own clock (0x0078A290: seconds x 0.5, round at 300). Whatever time only one view was drawn, a load or a film, stays between the two for good. In the
film an M1014 on a table was white in the left eye and 0.63 to 0.72 s later in the right, each every 2.0 s, and so were an AS Val laid there and an UMP-45.
The other drawers kept for each view have no clock of their own.

`pickupshine` (src/pickupshine.h), on without a line, for it is a plain fault: the first drawer stepped in a frame keeps the number the game gave it and the
other view's is given the same. The period, the shape and the pauses stay the game's. `pickupshine 0` is the game's own two clocks. The log says once that it's in, and once
how far apart the two were. The cost: two short steps a frame, nothing on the card. tools/pickupshinetest.cpp plays it; in the game it hasn't been seen yet.

## The words, and what they cost

All off without their lines; one constant (kOnByDefault in src/eyetone.h) puts them on.

| Word | What | Cost |
|---|---|---|
| eyefx 0/1 | the two below | below |
| eyeexposure 0/1 | one exposure for both eyes | about 1500 cycles of the processor a frame for both words, under 0.001 ms (two draws, eyetonetest; 50 cycles off), nothing on the card |
| eyegrain 0/1 | one grain for both eyes | |
| skyrays 0/1 (there before; eyefx doesn't touch it) | the sky's rays, off-centre pictures only | nothing while the pictures are centred |

eyeexposure and eyegrain win over eyefx with a line of their own. They change the copy of the constants the post pin makes and draws with, so no memory of the
game's or the card's is read, on any card.

They work at any width of the picture. A player who made it smaller ([window] size 2000 or 1600: 95.6 or 82.9 degrees) has the pin off, and nothing of it
hooked. With one of the words on, the pin makes its copy for the tone map alone there and scales nothing; the functions it follows the buffer's writes through
are hooked at the start if the words are built in, else the moment the word is read. The cost is then the pin's own as well, the copies of that buffer
(12800 bytes, some 160 times a frame: 0.25 ms of the processor a frame by the log of 2026-12-11), which every wider picture has had since 2026-11-12. If they can't be hooked the log says "Eye tone: NOT WORKING".
Only the wide picture has ever run in the game: all 259 sessions were 105.88 degrees wide.

A drawing that reckons with an eye's exposure to come out at a brightness of its own (the thermal sight's glass, postpin::EyeExposure on its lane) gets the
number the picture is really drawn with: the pin notes it after these words' work. So with eyeexposure 1 the line "Post pin: each eye's tone map" has the
numbers drawn with, and the game's own two are in the "Eye tone" lines.

## A lamp's glow, measured

Two pictures of an underground garage (build\survey\r5_switch_a_3 and r5_switch_b, 2026-12-17, 2400 pixels an eye), each part of the left eye's looked for in the right's: how many pixels it is
moved between the eyes (0 is infinitely far, more is nearer; by the eyes' 6.4 cm, 58 divided by it is the metres).

| | the bulb | its glow below / right / left of it | the far wall | a car behind |
|---|---|---|---|---|
| the ceiling dark, the glow alone | 14.6 | 13.8 / 14.8 / 15.4 | 6.3 | 10.3 |
| the ceiling lit | 13.8 | 12.0 / 16.4 / 21.1 (the ceiling's own light in it) | 6.3 | 10.5 |

In the first the glow stands within a pixel of its lamp, some 4 m off, well apart from the wall at 9. It can't tell the flare's quad from the bloom round the
lamp, which is made from the eye's own picture and so always lies right. A flare floating at another depth would have shown as a second glow: there is none.

## Left alone, and why

- The flares' shared visibility: done, see "A lamp seen by one eye" (no second ring needed).
  Not certain offline. A film first (questions, 3).
- The chromostereopsis, the gas mask, the damage tint: the same in both eyes; by eye they sit at the picture's own depth, far off. Nobody has complained.
- Motion blur: off. Before it's ever switched on, which last camera each view uses has to be read.

## Not proven

Nothing here has run in the game: that both eyes come out equally bright and the grain stands still is worked out from the tone map's code (the exposure is one
multiplication, before everything else) and from eyetonetest, not seen. Nor has the pin hooked while the game runs, at a picture of 100 degrees or less.

## The smoke that blinks (2026-12-22, repaired in the source; the film is still to come)

The cause: `unposed 1` (unposed.h), the rule that leaves out the lift's attacker while he stands in the lift not posed yet. It takes the first three draws after a man's bones are sent for his, as long as
those bones stay bound, and they stay bound after him: the glass of his mask is drawn among the last things before the half-size smoke is laid over the picture, so that one draw was left out as his. Films in
one spot, 240 pictures each: with the owner's words 15 to 36 without the smoke in one eye, with none of them 0 (twice), in build 38 and since. Now a draw that isn't a known part of a man is asked about only
if it is a mesh on bones by its vertex layout, and of 12 indexes or more (bonelayout.h, marked as the game makes each layout; scenefixtest u14). What follows is how it looked before that was known.

In Comrades' corridor before the lift one eye has none of the smoke, the haze, the lamps' light cones and the muzzle's puffs for single pictures: 39 of 340 film pictures (build 52), 77 of 445 (build 46), now the left,
now the right eye; rain, glows and everything solid stay. So it's the half-size picture (ff4e399fb9af0057). Films of older builds don't show it, but nearly all of those ran overloaded there.
Not the cause, read in the source: postpin.cpp, HiddenPs, lightmoverun.cpp, thermalview.cpp, scopeview.cpp, GlareGuard, the draw rules of skin.cpp.
`smokelog 1` (smokewatch.h) says for each picture what each eye was given: "one eye alone laid back": the laying back is left out; "less than half of the other's": the game asked for fewer draws; neither, and the picture
still without: left out after it was asked for, or empty.

## A lamp seen by one eye (2026-12-22, written; the film is still to come)

The game asks the graphics card for every lamp with a glow, once a view, how much of a square at its place passes the depth test (0178B990; 018368F0 in the 2026-12-10 update), and reads the
answers one to three pictures later as it draws the glows (0178BFD0; 01836F30), each of four questions a lamp in turn, oldest first. The answer goes into one number of the lamp's (+74h, 0 to 1)
that all its sprites are drawn by, the glare over the whole picture ("dirt on the lens") too. Both views put their questions into the same four places and read whatever has come, so either eye
draws by either's answer. Filmed: Comrades' garage, a lamp behind the player's hand shining through it (09:51), and the corridor before the lift, where the reception desk's lamp lays a
reddish haze with round spots over the picture: missing in one eye for one picture as the lamp comes into sight or goes (13:22:47).

`ownglow 1` (src/ownglow.h, off without its line): each eye has two of the four places for its own (with a scope's picture made besides, one each and two for that); a question is marked with
the eye that asked in the bytes the game leaves free beside it; the other eye's questions are put out of sight while an eye reads, and the lamp's number is the eye's own. Nothing else of
the game's is touched, nothing is drawn. What stays the game's: a lamp's answer is one to two pictures old, so a hand moved very fast before a lamp shows its glow that much late, in either eye alike.
tools/ownglowtest.cpp plays the game's two functions and the card's delay: the fault with every delay from half a picture to three and a half, none of it with the word on.

## Pictures that aren't centred (2026-12-26, on for every headset)

Since 0.2.1 each eye's picture is made for its own lens (lens-fit.md): straight ahead isn't in its middle, and not at the same place in the two. So every pass above that lies "over the whole
picture" had to be looked at again.

| Pass | Off-centre |
|---|---|
| The world, the hands, the sky, depth, HBAO, fog | right: they go by the eye's own projection (the sky by `skyrays`, on by itself then) |
| Blood, the red of a hit, drops, a level's own dirt | laid about straight ahead, one direction for both eyes, a little larger so every corner is covered (`CoverScale`); seen in Thunder Run, Rock and a Hard Place, Night Shift |
| The dark rim | around each lens' own middle and as wide as its field (rimshift.cpp) |
| The dirt a light shows on the glass, a light's ghosts and halos | flares.md |
| The pause menu's and a wound's tint | right: even over the whole picture, no brighter strip at an edge; seen |

`lensfit 1 1 0` lays them about the picture's own middle again: 26 degrees apart in the two eyes, in Thunder Run's desert.
