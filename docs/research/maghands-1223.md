# The hands on the magazines redone (2026-12-23)

Seen in the headset, four holds were wrong: on the M4A1 the thumb stood off the magazine's side and the fingers hardly came round its front;
on the AEK-971 the thumb was folded over its own palm; on the MP7 the thumb and the index stood off its magazine; on the G3A3 and the KH2002
the fingers lay straight along it. All of it is behind weapon.txt `fits1223` (src/fits1223.h), **on without a line** since the owner's yes to the
pictures (2026-12-23, 13:45; the G3A3's to be polished further some day); `fits1223 0` gives the hands there were before, live, whichever way `fits1221` is. Gun by gun: `fits1223 1 -g3a3 -kh2002` is all but those two, `fits1223 1 m4a1 mp7` those two alone (m4a1 m16a4 m416
aek971 ump45 g3a3 kh2002 rpk saiga12k mp7). One constant has it on for everyone, `kOnByDefault`, another keeps a gun out of that, `kLeftOut`.

## What there is

- `src/magposes/f1223/<gun>.h`: the new tables, as every other one of magposes: the magazine's frame to the left glove's bind space, then the
  glove's bones. The right hand is the left one's mirror.
- `src/fits1223.h`: a gun's row handed on with its magazine's hand swapped (`Of`), or as it is. `src/fits1223_tables.h` is the list.
- `src/magclose.h`: a second hand for a magazine carried, given by how far it is from its seat, never by a clock. Pure.
- `src/holdtake.h`: a seated magazine is taken where its hand is drawn too, not only by its grab point: see below. Pure.
- `src/pouchfit.h`: a fitted hand for the M416's magazine, which is pouch.cpp's own and not a row.

## How each was made

By tools/holdsweep.cpp, on the six hands the game draws (the marines' glove, Dima's and the thin bare one, left and right). Each whole hand
starts from the AK-74M's, which has been liked from the start: the thumb straight up the near side, the fingers round the front edge. It was moved over by
the difference of the two guns' grab points, fitted as a whole, then fitted once more with the pads that didn't touch asked to. New words of the
tool: `pose=` (a hand posed by eye), `write=`, `clear=` (the magazine carried clear of the gun), `pads=yes` (each finger's pad: how far off, on
which face, how far from the edges), `mix=` (a carrying hand on its way), `plain=yes` (pictures to show: one colour, light ground).

| hand | deepest, any of the six | what changed |
|---|---|---|
| M4A1 | 1.36 mm | the whole hand, from the G3A3's new one, then the thumb |
| M16A4 | 1.35 mm | the whole hand, from the G3A3's new one, then the thumb |
| M416 | 1.41 mm | the whole hand, then the thumb alone |
| AEK-971 | 1.36 mm | the whole hand, then the thumb |
| UMP-45 | 1.40 mm | the whole hand |
| G3A3 | 1.30 mm | the whole hand, 1 cm further forward than the first ones |
| KH2002 | 1.37 mm | the whole hand |
| KH2002, carried (46 mm off its seat and more) | 1.37 mm | the thumb |
| MP7, carried (70 mm off and more) | 1.30 mm | the thumb and the index |
| MP7, the long magazine, carried | 1.40 mm | the thumb and the index |
| RPK | 1.26 mm | the thumb alone, from `fits1221`'s hand |
| Saiga-12K | 1.31 mm | the whole hand, from the G3A3's new one |

The rule is 1.5 mm. **The gaps**: one table serves six hands that aren't equally thick. The marines' gloves touch with every pad that should
(1.3 mm off or so at the most) but for the KH2002's thumb, seated. Dima's fingers are up to 2 mm off, the thin bare hand's up to 5: past the 1 mm asked for. One hand a glove would be needed. A table that
closed the thin hand's would have the gloves' fingers 4 mm in the magazine.

- **AEK-971**: only the thumb's joints were to change. They can't do it: where the hand was, the thumb reaches the back edge and no further. So the hand is
  new as a whole. The thumb's pad is 10 to 16 mm in from the magazine's back edge, not the 2 to 3 cm asked for; its tip 3 to 4 mm off the side.
- **KH2002**: seated, the thumb lies along the gun over its short magazine (the housing is 4 mm wider than the magazine, so the pad is 3 to 6 mm off the
  latter). Out of the gun the thumb comes down on the magazine: 0 to 1.1 mm. The hand is round the front only, 4.7 cm from the pistol grip: a hand that comes for
  it from the grip's side got the grip, not the magazine. So a seated magazine whose hand is drawn round it is now taken there too (Gun::takeByHold), within 5 cm of
  where the hand is drawn; whichever of it and the grip is nearer gets the squeeze. It's so for every gun of `fits1223`; the M416's, 3 cm (its launcher's grip is just ahead).
- **MP7**: only the thumb's and the index's joints change, by the magazine's way: the carried hand from 73 mm off the seat on, its own from 52 mm in (the grip comes
  down over the hand there), mixed between, 1.30 mm deep at the most every 3 mm of the way; the long magazine's from 25 mm to 2 mm, since that hand never gets to the grip (1.33); the KH2002's from
  70 to 48 mm (1.37). The gun or the hand out of sight for a moment: the fingers stay as they were and catch up in 0.15 s, never in a leap. The thumb meets the magazine at the corner of
  its back edge: the hand's place wasn't to change, and from there it reaches no further.
- **G3A3**: the first new hand was kept back so as to stay in the reach of the grab point (9 cm, 4.5 cm forward), and its fingers stuck out straight past this wide
  magazine, their tips 12 to 16 mm off it. By the hold's own reach the hand can be a centimetre further forward: the fingers close on the far side now, tips 2 to 7 mm off.
- **M4A1, M16A4, Saiga-12K**: made again from the G3A3's: the index's tip was 14 mm off the far side, now 2 to 3 (the M16A4's 8). The M4A1's little finger's
  tip still points past the magazine's bottom corner by 9 mm; the pads are on it.
- There's no M16A3 among the campaign's guns found so far; none was made.

## The other magazines' thumbs, looked at for the AEK-971's fault

Looked for: the pad not on the side face, or the tip more than 5 mm off, or the last joint bent past 60 degrees. Only the AEK-971's was bent that far.

| gun | what it is | done |
|---|---|---|
| AEK-971, UMP-45 | folded over the palm; tip 25 mm off | new |
| M4A1, M16A4, M416, G3A3, KH2002 | thumb off the side by 3 to 5 mm, tip 8 to 11 | new |
| MP7, both | off the side | new while carried |
| RPK | `fits1221`'s: 4 mm from the back edge, tip 7 to 9 mm off | thumb new: 11 to 19 mm in, tip 5 to 6 |
| Saiga-12K | both: at the back edge, tip 9 to 11 mm off | new: in the middle of the side, tip 2 to 3 |
| Mk11 | base: tip 21 to 28 mm off; `fits1221`'s: pad on the side, 12 to 15 mm in, tip 8 to 10 off | `fits1221`'s stays |
| AN-94 | base: at the back edge, tip 10 to 13 off; `fits1221`'s is right | `fits1221`'s stays |
| AKS-74u, AS Val, SG 553, G36C | at the back edge, tip 5 to 16 mm off; liked in the headset | left |
| F2000 | along the side, tip 13 to 14 off (its third hand, chosen) | left |
| AK-74M, SCAR-H | right | |
| P90, PKP, M240, M249 | other kinds of hold (over the top, a box by its handle) | |

## Held by

tools/fits1223test.cpp (the word, gun by gun, off is as before to the pointer, each seated magazine taken where its hand is drawn by either hand, the carried hands'
way, a dropout, a magazine held by its base), and heldmagtest and otherhandtest built once more with
these hands (heldmagfits3test, otherhandfits3test). Not proven: how any of it looks in the game.
