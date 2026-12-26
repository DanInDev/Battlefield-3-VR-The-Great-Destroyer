# A thumbs up with any empty hand

Words: `thumbsup 0/1` in weapon.txt (1 without a line; 0: the fist with the thumb out as it was before 2026-12-23).

## What it is

The four fingers closed into the palm and the thumb straight up along the hand's side, on every hand the mod draws: Hawkins' flight glove, the marines'
glove, Dima's cut-off gloves, the bare hands. Right and left, standing, lying and in every seat, whenever that hand is empty.

- The pose is the game's own: `CockpitTakeoff1p`, the pilot's right hand at its 28th key, every finger bone's move relative to the palm's
  (`tools/ant/pilothands.py` writes `src/thumbsupposes.h`; the left hand's is the mirror image).
- The game's hand closes its finger tips 5 to 11 mm into the palm, so each hand has its own few degrees at each finger joint (the table `UP` in the tool).
- It goes on at the end of `handpose::Pose` (`thumbsup::Onto`), a share of the way from the hand as it was: turns by the shorter way, so no bone stretches.

## When

- A thumb that can be felt: `fingerfollow::ThumbUp(side)`, the same word the pointing finger and the fist go by.
- A controller that can't feel one: grip and trigger held (80 %) and the hand turned thumb up within 35 degrees for 0.15 s; let go of at 50 degrees or when
  either opens.
- 0.12 s in, 0.12 s out. A thumb that brushes a button for less than 0.1 s doesn't put it out.
- Never with a gun, magazine, lever, grenade, handle, knife or launcher in that hand, nor in a quick-time event (`ThumbsUpStep` in `src/hands.cpp`).

## The jet's takeoff

There it's an order too: `jet-grips.md`. While the game waits for it, it counts beside the grab handles as well (`thumbsup.h` Signs), and the takeoff's card shows the thumb for 5 s and the button for 3 s, by
turns (`cardplay.h` ShownFor).

## Measured on each hand's own mesh (right hand; the left is its mirror image)

Deepest point of each finger in the palm or the thumb, else the gap to it, in millimetres:

| hand | index | middle | ring | little |
|---|---|---|---|---|
| pilot | gap 0.3 | 0.8 | 0.6 | 1.0 |
| marine | gap 0.4 | 1.0 | gap 0.5 | gap 0.5 |
| Dima | gap 0.3 | 0.8 | 1.0 | 1.0 |
| bare | 0.3 | 0.3 | gap 0.3 | 1.0 |

Finger against the next finger: 1.0 to 1.8, but on the marines' glove, whose own seams between the fingers lie inside each other (index and middle 6.6 at seven
points, ring and little 3.4) with the fingers side by side. That is over the 1.5 mm asked for. It is in the fold between two closed fingers and doesn't show in the
pictures; spreading the fingers didn't take it away.

Not proven outside the game: how it looks on the hand in the headset, and which controllers feel the thumb.
