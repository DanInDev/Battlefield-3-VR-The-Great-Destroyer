# The judge of the solid world

What's drawn in the hands, looked at by rays of its own and by none of the rules' numbers: is the gun or a glove in something, does it hover over what it's pressed on, did it leap, does it hang back with the way free, does it tremble. It changes nothing. Files: `src/solidjudge.h` (pure), `src/solidjudgerun.cpp` (the game's), `src/groundjudge.inl` (its rays, part of ground.cpp), `src/solidfuzz.h`, `src/solidfuzzrun.h`, `src/solidfuzzhands.inl` (the wandering hands), `tools/solidjudgetest.cpp`, `tools/judgeread.cpp`.

## The words (build\weapon.txt, each its own line, read while the game runs)

| line | what |
|---|---|
| none, `solidjudge 0` | off |
| `solidjudge 1` | every picture (tests): up to 3 ms of rays a step |
| `solidjudge 2` | playing: up to half a millisecond a step, one of the three things at a time (the gun every other time), a new one every third picture at the most; leaps and trembling still in every one |
| `solidfuzz <seed> <seconds> [m/s]` | tests only: the scripted hands wander by themselves. Needs `standin 1`, no controller tracked and no round of freehands.txt running; it waits otherwise. It presses on and slides along what holds the hands only with the judge on (that's where it hears of it), else it wanders blind. The same seed and the same place give the same way as long as the pictures come at the same pace. A round again: another seed, or the line out and in |

The open hand's speed and turn are told to the rules as a runtime tells a real one's (they look ahead by it: without it a hand goes into things a real one wouldn't), and it goes onto the gun and off it in 0.35 s, not at once.

Both hands go within the arm's reach (0.62 m from the shoulder), each way at a tenth of the speed up to all of it (2 m/s with no number). Held, a hand goes further in, along it, is shaken, held still or drawn off; every ten seconds or so the open hand is on the gun for four.

## What it counts

| kind | from |
|---|---|
| in | 1.5 mm behind the nearest face, by the gun's own shape and the gloves' skin; 6 mm where only the hull tells (a launcher's tube, a magazine: the shape's file has none) |
| gap | the hands have it 1 cm deep in a face, what's drawn stands more than 5 mm (the gun) or 3 mm (a glove) off it, and so much further toward the hands it still touches nothing else |
| leap | 2.5 cm in a picture beyond what the hand, the head and the room did (the summary says how many were over 4 cm). Kept, gone along with the hand or slid along any face between the two is no leap |
| lag | 1 cm behind for over 0.1 s with the way between free, in every look between |
| tremble | three turns back and forth over 5 mm within 0.2 s, the hand itself not doing so |
| on/off | a hand's leap while it's on the gun, its magazine or its handle, or half a second after: told apart, no fault, not in the line |

A hand on the gun goes where the gun goes: the gun's leaps, gaps and trembling are counted once, the gun's. No leap counts in the half second after weapon.txt was read again.

A picture that wasn't looked at is neither clean nor not. The summary and `judgeread` give each thing its own share: in how many of its pictures it was looked at to the end, how many of those were clean, in how many of them hovering and hanging back were asked about too. What one step has no time for goes on in the next one; after 14 of them it's given up, and what was found till then is said with "or so".

What counts as solid: the detail shapes, and `solidprops.h`'s crates, barrels and heaps by their pictures' triangles. Rays go on through soldiers, the player's own things, the walls nobody sees (`unseenwall.h`) and what `seenplaces.h` has found nothing is drawn of. Where nothing is drawn at a face but something close behind it, that counts as the rules have it (a floor as low as what's drawn); a line that begins between the two doesn't meet it. A sinking into a soldier or into a thing with only a coarse shape isn't seen. What the rules hold off a soldier, a body, or his own floor where only the coarse shapes have it, is looked at by rays of their kind and counted neither as hanging back nor as a gap ("a soldier or a coarse floor holds it in n").

A fault in one of its rays rests the judge alone for five seconds; after two it looks at nothing more that session. The rules' own rays aren't touched.

Each picture is judged by the place in the world its draw was really made with, known a picture later. "The hands have it" is the pose right before the solid world moves it, so recoil and a grip's own easing are none of its leaps.

## What it says

- one line a second at the most, only with something found: `Judge: the gun 34 mm in 'supplyairdrop_02_cluster' (launcher or what hangs under the barrel) for 12 pictures, at x y z, 20:01:01.250; the gun leaps 23.0 cm at ...`
- off, at a level's end (as the game lets go of it), after 3 s without pictures: `Judge: switched off: 54 s, 3865 pictures: the gun looked at in 3801 of 3865 pictures, 86.57% of those clean (...); the left hand ...`, the counts and what its rays cost, and the ten worst places
- every picture in `build\solidjudge\<date>_<time>.bin` (about 0.6 KB each, 200 MB at the most), written by a thread of its own

`judgeread <file.bin> [-top n] [-from hh:mm:ss] [-to hh:mm:ss] [-kind in|gap|leap|lag|tremble|on/off] [-of gun|left|right] [-things] [-pictures] [-all] [-csv]`: the table, by kind, thing and place, the worst first.

## How sure it is (tools/solidjudgetest.cpp)

- Twelve scenes from 3 mm off to 50 mm in: within a millimetre, nothing said at a clean one. 400 poses over a floor: none missed, none made up.
- Beside the truth of a gun of blocks wandering four minutes among a crate, a post, a box and a shelf: nothing made up. A corner that pokes in between its lines is found once those that change with each picture come by there; in those runs within five pictures. Of 36 pictures it called hanging back, 35 really had the way free.
- In a thing thinner than its lines lie apart (a rail of 5 cm) it can be a centimetre off either way: that it's in is sure, how deep only roughly.
- Of 307 gaps looked at beside the truth, 301 really had air that way.
- Its rays: 200 a picture with nothing met, up to 800 with all three pressed on something, 5.6 to 8.9 us each in the game (2026-12-23). The test counts 8. With "2", the launcher lying 1 cm in a lid was looked at to the end in 242 of 730 pictures, pressed 5 cm further in 123.
- Its first run in the game (2026-12-23, 21:16 to 21:22, 0.8 ms a picture then): nearly no picture was looked at to its end, so the shares of clean ones in those files' old summaries mean nothing (the reader tells it now), hovering and hanging back were never asked, and the open hand wandered without its speed: its numbers there aren't a player's hand's. The leaps of "the gun and the left hand by the same 4 cm in one picture" weren't the camera's: it stood still to a tenth of a millimetre, the hand was on the gun, and the rules let both back into the hands in three pictures (6 cm).
