# A hand laid flat on what it touches (weapon.txt "palmflat 1", off)

The owner, 2026-12-22: "if I put my hand on a wall it lays perfectly flat on that wall, my palm sat flat right on it with my fingers pressed and when letting
the hand go away from the wall the hand goes back to its formal model", "Wouldn't it be better to have bones react to collisions real time", "make sure that
hand collision thing works on the floor too, not just walls".

Nothing of this has run in the game yet: everything below is by the offline tests (tools/palmflattest.cpp) and the pictures (tools/palmflatview.cpp).

How it goes along what it touches, round edges, in corners, while he walks, and onto what's drawn: palm-slide.md. That is on with it ("handslide 0": all as below).

## 1. The rules (src/palmflat.h)

- Only what's drawn is moved: the glove's place, its turn at the wrist, its fingers' joints. Never the tracked hand, an input, the soldier. A squeeze goes by the
  real hand; a hand that takes hold of something is at that at once.
- No stored pose. Every frame the hand's own skin (some 500 points of each of the six hands) is held against the faces known near it. src/palmskin.h, written by
  tools/palmskin.cpp, holds only which vertices of the hand's mesh those points are and what they come to (a checksum); where they are and which bones move them the
  running mod reads out of the game's own vertices, a few pictures after that hand is first drawn (src/palmskinread.h, src/palmskinrun.cpp: a copy made at the picture's
  end, read a picture or two later, once). Till then, and with a mesh that isn't the one measured, that hand isn't laid flat; the log says which was read or why not.
  Where nobody knows whose arms are drawn (none for 250 ms, "dimaarms 0") the Marines' gloves are asked for; where none was drawn it's the hand last there.
  Tests and tools take the points from build\survey\palmskin.bin, which tools/palmskin.cpp writes from the hands' meshes and which stays on the PC it was made on.
- THE PALM turns flat as it comes within 7 cm of a face, by distance: wholly up to 55 degrees off facing it, not at all past 75, and never further than the wrist's
  range lets it without bringing the shoulder 3 cm more along. It rests as a real one does: on its heel, the ball of the thumb, the pads under the knuckles.
- EACH FINGER keeps the arch of the game's own hands put on the ground (section 4): its middle and last joints bent a little, the index's least, the little
  finger's most, and the knuckle laid down (from 46 degrees back) till any part of it touches; then the middle and the last joint bend on after what falls away
  under them. With nothing to lie on it hangs loose, each finger a little more than the one before it; within 1 to 3 cm of something it reaches for it.
- THE THUMB lies beside the index, rolled 15 degrees onto its side: swung at its base till its ball gives 1.2 mm, its end brought down at its own knuckle, all of its
  skin counted (what folds over its ball too: that's what it rests on).
- Fingers that are curled stay curled (a fist, a pointing finger): they aren't laid, they give way to what they're pushed at (back, curled or sideways, whichever is
  least), and the hand is held out for the rest.
- PRESSED: 0 to 8 cm past the face the fingers go apart about the middle one, their last joints bent back a little. Past 10 cm in a wall it's let go of till it has been out.
- THE FLOOR HE'S ON (solid.h's StepFloor) is never let go of, however deep the real hand is, and holds while he moves too. Other tops (a desk, a bonnet) hold a
  hand that lies on them down to 60 cm.
- Steps of its own: at most 12 mm, 11 degrees of turn and 11 degrees a joint in a frame of 1/72 s. A fist made on a wall closes no faster than the hand makes room.
- A trembling hand lies still: the skin sticks up to 1.5 mm and 0.8 degrees, a joint that lies isn't laid further for less than 0.9 degrees, and the rays keep
  looking at the same points till the hand has gone further than that.
- A frame that takes far too long (a stall of the game's) ages nothing by more than 50 ms: the answers known go on as after an ordinary frame (Step's `stalled`), so a
  resting hand's fingers don't straighten and lie down again.
- A tap in the controller as it lands (0.15 to 0.4 by its speed), once, and again only after it has been well off.

## 2. The surface

The game gives single points and their faces (ground::AskFan), one to three frames late. The rays (`Rays`: at most four a frame for one hand, three each for two, out of
the fan's 20 with the solid world's; with no face yet one a frame for a hand that's moved, one in three frames for a still one, three once anything was met near it:
each costs some ten microseconds on the game's own thread): under the palm and its heel, each fingertip and finger's middle; back under an edge at its side; along the
face from the palm's middle, 4 mm over it, four ways, and down behind what those meet; down either side of each finger; the way the hand goes, from each fingertip. None
is shorter than 2 cm: the fan refuses all of its rays for one under a centimetre. Of their answers (a quarter second at most):

- where they met something is remembered 2 seconds longer (96 places; a car's or a door's 0.3 s, and only while it stands still), till a ray goes through there;
- THE FACE ENDS only where two rays in a row say so, the second 7 mm aside the way the hand goes, and never where it was met further on that way: two walls or crates
  side by side are one (the end of the one, met from inside the other, is no edge), and so is a gap of 5 mm between them;
- WHAT STANDS ON IT, its side met just over it: up to 5 cm high (a ray down behind its side says how high) it's a step: the hand goes up on it, by a slope before it when
  the hand slides, and down from it only once it's past its side; higher, or nobody knows how high, it's another wall: the hand is held beside it, along the first;
- what the solid world alone holds the hand off by, along the face, stays;
- a moving thing's speed is measured across its face, and only from two answers that agree: a hand slid over a parked car's curves or over a step finds none;

- the palm's face: all that are as good as one (12 degrees, 8 mm), the nearer the more, so that a map's triangles go over into each other;
- faces that fall away from it cut it off (an edge, something round), also with the palm's middle up to 3 cm past an edge; faces that stand over it add to it (a
  step), ramped down to it by the palm; one met higher under the palm itself (within 3 cm of its middle) is its own face, cut off with it;
- the rays are the solid world's (0xB5, the shapes bullets hit: every car's as it's drawn). Of the game's 1,393 props 315 have only the coarse shape (the cardboard
  box, the metal shelf): a hand lies on those only where the fan itself asks for both shapes;
- a face that moves carries the answers with it by its speed, so that a door swinging at the hand isn't a frame or two behind;
- a hand that isn't laid with nothing under its palm (a door frame's edge, a post): each finger by what its own rays met within 3 cm of it.

## 3. How it's wired

solidrun.cpp runs it on the solid world's frame: `palmflatrun::Answered` with each fan back, `Hands` after `solid::StepHand`, `Ask` before the fan is sent; hands.cpp
puts the result (`palmflatrun::Put`) at the end of SolidHands, before the arms are solved, without the floor's lift, which SolidLift adds. skin.cpp reads the word.
"palmflat 1" brings the solid world's free hands with it ("solidhands"); with it off each hook is one relaxed load. Where weapon.txt says "solidhands 0" the hands are
left as tracked by this too, whatever its own line says; the log says so.
"palmflat 1 log" says once a second what it costs: its own time, and its rays' on the game's thread.

## 4. The fingers' look, and the wrist

The owner, 2026-12-22 03:00: "just work on the finger placements as much as you can so it doesn't look awkward". The arch, the fan and the thumb are by the game's
own hands (1p_ExplosionReaction_ToGround_Front, 2.33 s: a hand put down on the ground; RepellScene_Player1Intro: a palm on the floor for two seconds): laid by the glove's skin alone, each finger followed the bumps of its own
leather, and one stood at 19 degrees in its middle joint beside neighbours at 0 (stiff, uneven). `kApart`, `kArchMiddle`, `kArchLast`, `kLoose`, `kThumb` hold the
numbers. The game's hand with his whole weight on it is a claw (30 to 40 degrees in both joints): not taken, on a wall it looks like clutching at it.

The owner, 02:55: "make sure his wrist doesn't disconnect from the arm". The hand is turned about the WRIST's own point and the arm is solved from the hand as drawn,
by the same call as any tracked hand's (armik), so both share that point: palmflattest A2 holds the hand's wrist and the forearm's end against each other over every
pose and angle, on the way there and on it. Where the arm would have to come more than about 3 cm along, the hand lies less flat instead.
tools/palmflatview.cpp draws the arm from the same solver: Dima's own sleeve; under the Marine's glove Blackburn's bare forearm (his sleeve's mesh was never dumped).

## 5. Only approximate

Single points, not shapes: a thin post or a railing (a finger can be a centimetre in one), bumps between the points looked at. A step of 1 to 4 cm slid over at 0.3 m/s:
no finger more than 3 mm in on the way; up one of 4 cm at 0.8 m/s: up to 7 mm for a frame or two (it was 7 to 72 mm before the steps were known as steps). Fingers over
something round stand up to 3.6 mm off it. The pilot's own hands (Going Hunting) have no skin of their own here: they'd be laid by the Marine's. An object whose
collision is a plain box lies under the hand as that box, whatever is drawn. If the ground is drawn over its collision (grass, earth), the hand is in it by as much.

## Pushed on through a wall (2026-12-22)

In the game (Comrades' office, a wall 36 cm thick, build 62) a hand pushed to 41 cm stood behind that wall for three seconds. The palm lets go past 25 cm and the
solid world alone keeps the hand on the wall to half a metre; but the next face the palm's rays met was the wall's far side, and that one was taken: it was met from
outside, so nothing asked whether he stands in front of it, and being on a new face counted as having been out. Panels thinner than what the rays ask behind the
palm (4 cm) could do it at the first touch, the back of the hand first, and on the way out.

Now (`palmflat.h`, Step): a hand let go of too deep in a wall keeps the face it went in by (`inN`, `inP`) and stays let go of till it's out before that face, till
he has gone round to the other side, or till that wall hasn't stood between his shoulder and his palm for 0.15 s (the solid world's own ray says so; without one,
0.6 m along). Till then, for 0.3 s after it, and whenever the solid world holds the hand out of something, a face looking the other way that he isn't in front of is
never taken. A hand reaching round an edge isn't let go of too deep and isn't held out of anything: it keeps the far side, as before. `palmflattest` Q1 to Q3: seven
thicknesses from 3 to 45 cm, the palm, the hand's side and its back first, both hands, with and without the solid world's rays: 153 of 168 runs went wrong before,
none now.
