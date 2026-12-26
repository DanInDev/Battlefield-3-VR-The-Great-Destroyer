# Aiming through the sights while lying down

`src/proneaim.h` (pure), `src/proneaimrun.cpp` (the game), `tools/proneaimtest.cpp`. weapon.txt `proneaim 0/1/2`, 1 without a line.

## What was wrong

Seen on 2026-12-23 at 19:44 on a level road: his eye 0.29 m over the ground, the M416 with the ACOG and the M320 at that eye, head and hands turned down together.

| turned down | 5 | 10 | 15 | 20 | 25 degrees |
|---|---|---|---|---|---|
| the gun lifted | 0 | 1.1 | 6.4 | 11.8 | 17.2 cm |

solid.h lifts a gun straight up onto the ground he's on, less 10 cm it lets it sink while an eye is at its sights (`kFloorEye`). So the first 10 degrees were paid with the launcher in the
road, and after that the whole gun went up past the eye: no picture in the scope from about 12 degrees on.

## What it does now

With an eye at the sights (within 9 cm of their line, 13 with both hands on the gun; let go of at 15 and 21; for the view, 3, always 9 and 15: looked over, the gun low before him, it stays
down) and him lying:

1. **The turn.** Every place of the gun (its hull's points, its underside every 4.5 cm read from its shape) and of the gloves on it is held against the ground; the gun turns about that eye by
   the least angle that has all of it 5 mm over (`kClear`; 3 mm for the gloves). About the eye: so the sights' line stays where the hands have it to the eye. Only up and down: to the sides
   and in its tilt it goes with the hands to the bit.
2. **A small lift** for what touches close under the eye (a long magazine less than 22 to 34 cm before it), where a turn helps little: up to 22 mm with a magnified sight (whose glass
   scopeease.h keeps to the eye over so much), 3 mm with any other.
3. **The view goes up with it** (`Prop`): eye, gun and hands together by what the gun needs, 10 cm at the most, no quicker than 0.45 m/s, never starting or stopping harder than 3 m/s2, and
   only as far as a ray up from the eye says there is room. The M320's grip is 30 cm under the sights and the eye 29 cm over the road: turned alone, that gun can't be aimed below 2 degrees
   down. It's a move of the camera like a lean of the head (added where headmove.h's is, `views.cpp`), so what's seen and where the bullets start are right with it. `proneaim 2` leaves it out.
   While he crawls every other of those rays goes up from where his eye is in 0.55 s (80 cm at the most), and what was low there counts for 0.9 s: the view is down before he's under it. A
   scene's own camera takes it off at once.

How far down each can be aimed in the test, the eye 0.29 m over level ground, the hands turned 30 degrees down:

| | turned alone (`proneaim 2`, M416) | with the view up |
|---|---|---|
| M416, ACOG, M320 | 2 | 11 |
| M416 without the M320 | 2 | 12 |
| M40A5 | 13 | 19 |
| AS Val | 10 | 22 |
| PKP, bipod and box | 0 (2 up) | 10 |
| AKS-74u | 7 | 30 |
| M9 at arm's length | 12 | 21 |

Lower than that the drawn gun, and with it the aim, stays at what the ground lets it.

Chosen against: a roll about the barrel (it turns the reticle and moves the launcher's grip only from 30 to 26 cm under at 30 degrees), and letting the gun sink into the ground.

All of it is the drawn gun's, as a kick is: the gloves ride it, the look is written from its line (`hands.cpp` folds the turn into the right hand's aim as it does the kick's), and what judges
the hands reads the gun as they hold it.

## The ground

Rays straight down (4 a frame, one more up), only while an eye is within 40 cm of the sights: where the gun touches, where that place is going, and the places that could be in it soonest for all
that's known. What they meet is kept in the world with its slope (128 places, the oldest makes room). The same place met again within 3 mm changes nothing, so a hand held still has a
picture that stands to the bit; a new one that says otherwise comes in at 12 mm/s, what's more than 4 mm off in 45 ms. solid.h's own rays at the ground go in too.

Resting on it, the gun follows only what goes past 2 mm (`kRest`): with hands trembling by 0.055 degrees a picture the drawn aim trembles by 0.038.

A place that moves is held against what it comes to in 0.07 s as well, so a kerb's face is gone up over before it's reached; and nothing turns more than 1.85 degrees or lifts more than 8 mm a
picture of its own.

## Coming and going

It takes over from the ground's lift, and gives back to it, over 0.14 s and more (a deep one longer, by what a picture may move). On the way solid.h lifts all that's still in the ground: it
leaves to this only by the 16th power of the share (`Out::leaves`, its `FrameIn::propped`), and from 0.6 of the share on this one's own lift is whole (`kLiftsFrom`), so nothing is in the ground at any moment (3 mm at the most in the test; it had been 3 to 8 cm for up
to 0.9 s). And while he lies on ground that's known, the 10 cm solid.h lets a gun sink for an eye at its sights (`kFloorEye`) are none, whatever a hand's at (`eyeSinks`).

A hand at work on the gun (a reload), the eye off the sights and him getting up all let go of the turn (the view stays up through the reload): the ground lifts the gun, all of the way out, as it
does away from the sights. With the M416 20 degrees down that's 9.5 cm past the view's rise, so the scope has no picture for that moment.

The gun's knock on the ground (gunknock.h) goes by the pose the hands have (`FrameIn::unturned`), so it's as loud as without this; what's behind his eye makes none.

## Seen in the game

2026-12-23, 21:30, a nearly level road, the M416 with the ACOG and the M320, both hands: straight ahead to 25 degrees down and back, 25 to each side: the scope stood at the right eye in every
picture with its picture in it, no hop; turned 2 degrees, the view 5 cm up at the most; 83 us a frame (404 the dearest). That was before the way over, the reload, the knock and the ray ahead were
as told here.

## Not proven yet

Any other gun, a reload, a kerb, a roof's edge, one hand, and where real rounds land (in the test the shot starts on the drawn sights' line within 0.1 mm and goes along the drawn barrel). The
sandbag in the test: swung sideways against its side, solid.h holds the gun off it (3 to 5 cm for 0.1 to 0.2 s) as at any wall before it's over it; 4 mm of it in the bag for 3 pictures at the most.
