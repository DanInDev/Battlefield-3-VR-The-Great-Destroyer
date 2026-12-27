# The flat hand goes along what it touches (weapon.txt "handslide", on with "palmflat 1")

What was seen with "palmflat 1": at a tiled garage pillar with a cut corner the palm lay wholly on one face, then wholly on the next, 43 to 47 degrees at once; and
hands sank into walls while he walked or crawled. The first because each picture chose the palm's face anew by the real palm, which is inside the wall by then: a
millimetre decided. The second because what was drawn went by where he was a picture before, and a face was let go of by depth.

Nothing of this has run in the game yet: everything here is by the offline tests (tools/handslidetest.cpp, tools/palmflattest.cpp, tools/palmgaptest.cpp).

## 1. A point that goes with the hand along the surface (src/palmslide.h)

- The drawn palm is a point. Each picture it goes from where it was towards the real one, stopped by every face between, whoever moved: the hand, he, the thing.
- AN EDGE: up to it, and round it once the real hand pulls past it. The palm's turn goes by how much of it is over each face and by how the real hand is turned; the
  fingers wrap round the edge. No ease by time between two faces.
- AN INNER CORNER: the next wall stops the hand where it meets that one (its skin there, not the point alone), however far along behind it the real hand has got.
- A CREVICE narrower than 12 cm is no way in: its mouth is looked across before the hand goes in; the fingers lie on over it.
- At most three times the real hand's way, never while that stands still; its tremble is no way at all.
- LET GO OF only when the way back to the real hand is free for a hand's width (rays to it, and beside it), when he has walked past the thing, or when there's more
  than an arm's length between; then by that free way. Never by depth, and never does it hold his body back.
- One hold at the world: a hand that slides isn't pushed out by the solid world too, nor told of by it (solidrun.cpp). At a soldier, of whom the slide knows
  nothing, the solid world still stops it, and the flat hand goes on from there.
- IN A WALL ALREADY as it begins (the start, a gate that was shut, a gun let go of in there): it counts as come from his shoulder, so it's put out on his side of the
  wall, at most 12 mm a picture (5 cm deep: a tenth of a second). A picture without the way into the world uses the last one's, for up to 200 ms.
- What was met stays known as long as the hand is at it (up to 20 s, looked at again in turn).

## 2. While he moves (src/handahead.h)

The solid world knows him by the picture before: 2 cm behind at a walk, 7 at a sprint. The flat hand is carried on to where he is in the very picture made. Rays look
ahead along his way, so the next face is known before the hand is there. He turns about his head, wherever in the room that is. (With his place moving in only 30 of a second's pictures, as seen in the tests' own made-up
case, it's still up to 3.3 cm off for a picture. How smoothly the game moves him is to be asked of the game.)

## 3. Bars and legs (src/palmbar.h)

A ladder's bars (material 12103), a tripod's and a chair's legs (12104, 12113) are nothing to lay a palm on. But a wall, a floor or a table's top can be of the same
material: what counts is how thin it is. The first time a hand is at a place of such a material six rays go round it: four along its face 3.5 cm to each side, two
across it 4.5 cm behind. Only what is narrow one way at least is a bar; all the rest, and what isn't known within 24 pictures, is laid on as any wall.
At a bar the hand is never turned: it's put aside only as far as its skin has to be to be out of it, on the side it came from; round it once that's far shorter, at
most a fifth of a radian a picture.

## 4. No gap: on what's drawn (src/palmgap.h, src/palmonto.h, src/palmgaprun.cpp; weapon.txt "palmgap", on with the hand that slides)

On the game's own shapes the tests' hand has no gap (0.0 mm at walls, corners, crevices, a hood; 1.5 mm in at the most). But what the game draws may stand off its
shapes by centimetres, which no ray can tell. While a hand is at one face, 36 places on it beside the hand and past its fingertips are looked up in each eye's depth
picture; pixels of his own hands and gun (the game's stencil mark 32) don't count. Where 70 % of what's found lies within 2.5 mm of one plane, no more than 7 degrees
off the face, and both eyes say the same within 2 mm, for four pictures on end, the hand goes there: up to 3.2 cm further in, never past the real hand; up to 1.2 cm
out, less than a hand's own thickness. At 6 cm/s and a quarter of the hand's own way, back at 30 cm/s. The offset is a way in the world, not a number along whichever
face the hand is on, and it is gone by the time the hand is at an edge (over the last 4.5 cm): no leap from one face to the next. On the next face it is read anew,
which takes 0.2 to 0.3 s; till then the hand lies on the shape. The floor he stands on is held like any face, though the hand is lifted off that by itself. Bumpy things (sandbags, rubble), holes, edges and crevices: the shapes alone, as without it.

It costs a compute shader of 73 reads for each eye, only while a hand is at something, and its answer is fetched some pictures later, never waited for. It lives on
the grip icon's keeping of each eye's cameras and depth (a few lines in gripicon_run.cpp), and reads only a picture whose very own camera is known.

## 5. What the tests let pass

- For 0.2 to 0.3 s after a corner taken at 1 m/s the hand is on the game's shape, as far off what's drawn as that is.
- A sprint (5.5 m/s) round a corner with the rays' answers three pictures late: up to two pictures 2.5 cm in. Walking: one picture up to 1.2 cm as it lets go.
- A hand on its edge pushed at 1 m/s into a crevice of 3 to 6 cm: up to 4.5 cm in for 7 or 8 pictures; into one of 10 cm its back is 2 cm in one wall while it's in there.
- A bar first met by a finger, before any ray met it: up to 1.5 cm in, a few pictures. Round a bar the hand may go 4 cm in a picture.

## 6. The words and the log

"handslide 0": the flat hand as it was, number for number (palmflattest gives the same output). "palmgap 0": the hand on the game's shapes. Both act only with "palmflat 1".

    Palm: it slides along what it touches, round every edge, ...
    Palm: the right hand slides on the level (material 21), its way out (0.00 0.00 1.00)
    Palm: the right hand off it, 3.1 cm from the real one: the way to the hand is free
    Palm: under the left hand what's drawn is 1.2 cm behind the game's own shape of the level (material 21; the eyes say -1.2 and -1.2 cm, 22 and 19 places): it's being laid on that, 0.1 cm so far
    Palm: a hand lies on the game's own shapes, not on what's drawn: <why the depth can't be read>
