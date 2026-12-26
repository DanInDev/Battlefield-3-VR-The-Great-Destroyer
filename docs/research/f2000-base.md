# The F2000's magazine held by its base

The owner, 2026-12-17, after holding it in the headset: "Entirely held from the bottom base of the magazine ... not from the sides"; the magazine goes
deep into the stock and "only a little bit is left". The hold as it is (`src/magposes/f2000.h`) is the game's hand while it pushes the seated magazine
home: on its sides. These are three hands on its base, one of them on by weapon.txt's `f2000base`. The owner picked the third from their pictures
(2026-12-22: "the best of both"): it is on without a line.

| word | the hand | how it was made |
| --- | --- | --- |
| `f2000base 0` | the hold as it was, bit for bit | |
| `f2000base 1` | the game's own soldier's | his recorded reload |
| `f2000base 2` | the MP7's base hold | mp7.h's, laid plate on plate, fitted to the bigger magazine |
| no line, or `f2000base 3` | the best of both | halfway between the two, fitted |

It works only with the F2000 the mod's (`f2000 1`), live, no restart. `f2000base::kDefault` (src/f2000base.h) is the one place the default is set.

## What there is to hold

On the gun's frame (x left, y up, z to the muzzle), the magazine seated: 28 mm wide, its floor plate 67 mm long from the back edge (y -0.165, z 0.200) to
the front edge (y -0.148, z 0.265), the front 14.8 degrees higher. The stock's lip is at y -0.087, so 6 to 8 cm stand out below it. The MP7's plate is
23 mm wide and 45 mm long, level.

## The three hands

**1, the game's own.** In `build/survey/F2000_partial_gloves.bin` the left hand keeps one grip from taking the fresh magazine to seating it, 5.27 to 6.20
s (taken at 5.969 s): thumb up along the back edge, index round the front, the rest a closed fist under it. As recorded, the magazine's lower end is 12
to 15 mm inside that fist (the game's camera never shows it). The least change that takes it out: the hand 18 mm to the left and lower, 11 degrees turned.
So it isn't under the plate any more: the thumb, the index and the middle hold the lower end from the left, the palm 24 mm off, most of the plate bare.
The middle, ring and little fingers were then opened a little: they were folded into each other (3.5 mm) and into the glove's palm.

**2, the MP7's.** The MP7's hold is the game's own hand under the MP7's magazine, and the owner liked it. Laid with the MP7's plate on this one's (middle on
middle, turned the 14.8 degrees) it went 10 mm into the gun and 5 mm into the magazine: the plate is half as long again. Fitted from there: the plate on
the palm under the index's and the middle's roots (1.5 mm), the thumb upright by the back edge, the index and the middle round the front.

**3, the best of both.** The game's hand, turned halfway (44 of 87 degrees) to the MP7's, then fitted. The base sits on the index's root
in the fork of the thumb; the thumb lies along the magazine's side, as it steadies a phone; the index goes round the front, the middle stands by the other
side. The palm isn't on the plate: 15.6 mm under it (hand 2's 1.5). The ring and the little finger, closed as the game's, were jagged stubs on Dima's
cut-off gloves: opened as far as hand 2's. Close up his fingers' roots still fold there (Measured, below). The owner picked this hand from the pictures as it is (2026-12-22), so it's left so; opening the middle's
middle joint by 20 degrees and its knuckle by 5 takes out its 2.8 mm and leaves the ring's 2.1, if the folds are seen in the headset.

## Measured

Both ways (the hand in the magazine and the gun, and they in the hand), along the whole way off and on, on four gloves: the Marines' and Dima's,
left and right, with the F2000's sights on. Hands 1 and 2 at 399 places, no more than 1 mm apart; hand 3 at 97, up to 9 mm apart.

| hand | deepest | the hand's middle (x, y, z) |
| --- | --- | --- |
| 1 | 1.26 mm (Dima's index's first part, at the front edge) | 0.052 -0.182 0.225 |
| 2 | 1.40 mm (the same place) | -0.013 -0.189 0.213 |
| 3 | 1.19 mm (97 places) | -0.008 -0.204 0.213 |

The hold as it was has its middle at y -0.157. Fingers folded into the glove's own palm, on Dima's cut-off gloves (skin inside his own glove, not in the
magazine): hand 1 1.9 mm, hand 2 none past 1.5, hand 3 2.8 mm (the middle) and its middle and ring 2.1 mm
into each other; the hold as it was has 2.8, the MP7's 2.4 by the same measure.

The pictures: `build/fits/f2000base_1221` (each hand from six sides, both gloves, the magazine seated and in the hand), and the three beside each other in
`f2000base_sheet.png`.

## The code

`src/magpick.h`: a gun's other holds on its magazine (`handmag::Gun::picks`) and which one is on; any gun's row can have some. `handmag::HoldFor` and
hands.cpp's fingers take the picked one in the gun's own's place, mirrored for the right hand as every hold is. With a pick on, the seated magazine is also
taken within 6 cm of where that hold has the hand (more than 2.5 cm under the grab point and no more than 4.5 cm ahead of it, as every take): it's 7 to 9
cm under the point the magazine is taken about, the edge of the 9 cm it's taken from otherwise. `src/f2000base.h`: the three, the word, its log line.

`tools/f2000basetest.cpp`: the word (P1), the tables (P2), 0 as it was bit for bit and no other gun touched (P3), each hand's middle lower than the plate (P4), each taken
by grip and by trigger, drawn out, a fresh one caught and seated, either hand (P5), the reach (P6), a hand going for the gun left alone (P7).

## Not proven

None of it has been seen in the game: whether the forearm looks natural at the seat, seated in a chair with the stock at the shoulder, and which of the
three is right, only the headset says.
