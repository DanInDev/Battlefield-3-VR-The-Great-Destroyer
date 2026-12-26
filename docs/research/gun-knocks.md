# The held gun knocks on what it hits

`weapon.txt`: `gunknock 0/1 [log] [volume]` (on without a line), `landground 0/1` (on without a line). `src/gunknock.h` has the rules (pure),
`src/gunknockrun.cpp` the game's side, `tools/gunknocktest.cpp` tries both in solidtest's made-up world.

## What counts as a hit

- The solid world's own rays (`solid.h`) say where the gun is to things: along the barrel, at men, and down through its handguard, muzzle, magazine
  and stock. What touches is worked out from where the real hands have the gun, so it doesn't matter whether it's being held out of the wall. With
  `gunslide.h` there (the gun solid while he walks) its stock, its magazine and its sides too, at each face that keeps the gun out (`PlacesSeen`).
  A hand with a magazine or the knife in it goes by the hand's own stop; while he walks or turns with the stick nothing stops a hand, so then by its own
  rays, the closed hand 8 cm on from the palm.
- One knock when a face is met that wasn't touched the moment before. The same face again only once it has been seen free for 0.1 s, or at 0.6 m/s
  and more. A ray that sees the gun more than 1 cm off a face frees it of that one whatever else holds the gun up (the magazine on a table, the muzzle
  tapped at the wall behind it: a knock each time). While the gun lies on one thing, another it's slid onto knocks only at 0.25 m/s and more, 0.25 s after the last. Slower than 0.08 m/s: laid on, no knock.
- The speed is that of the point that touches, over its last 0.05 s in the world, straight at the face: the hands' own and his walk. Of his going down
  (crouching, lying down) only 35 % counts, or the gun would crash on the floor each time.
- The barrel's side swung against an edge (a door's frame, a post): the face is met far behind the muzzle, so the speed is that part's across the barrel.
  A magazine swung at a low wall's top edge alike: the speed along that face.
- The stick's own turn by steps (TURN: SNAP) is no speed: the room turned by more than 15 degrees in one picture begins the measuring anew, so what the gun
  is at after it made no knock.
- The tap goes to each hand on the gun, by the solid world's own account of that (`solidhold::Near`): free hands asleep, the right has the grip.
- After a scene, a load, a seat, another gun, or a quarter of a second without answers, what it is at then made no knock.
- While the trigger is down, and 0.3 s after: no sound and no tap.

## The ground

As the casings have it (`brass.h` GroundOf: the physics material, `floornames.h` for marble and tiles, `casingground` lines over both). One ray 10 cm long
across the face is asked as the gun comes near; a knock whose answer isn't back waits 45 ms at the most, then goes by the last known of the same
material, then by the kind of thing. The tap in the hand never waits.

## The sound: the game's own recordings alone

Two of them at once at the most: the game's gun dropped on that ground (`land_dirt`, `land_grass`, `land_tarmac`, `land_wood`, `land_metal`) and the gun's own
body (`hit_metal`, `hit_plastic`, `hit_heavy`). Hard ground: the body leads. Wood and metal: the ground leads. Dirt and grass: the ground alone. The game has no
gun landing on tiles or marble: both are the tarmac's and the body's, higher (tiles the most).

A dropped gun's recording goes on: it falls over and strikes again. So only a piece of each is played, from its first strike to before its second, faded out over
40 ms (`sounds::PlayPart`). Measured on the clips (48 kHz, one channel; the loudest 50 ms, dB of full scale):

| clip | from, s | long, s | loudest |
|---|---|---|---|
| land_dirt v0 to v3 | 0, 0, 0.05, 0.09 | 0.12, 0.115, 0.115, 0.145 | -25.9, -26.3, -25.6, -24.1 |
| land_grass v0 to v3 | 0, 0, 0.005, 0.015 | 0.19, 0.14, 0.22, 0.155 | -26.4, -22.0, -27.2, -23.8 |
| land_tarmac v0, v2, v3 | 0.06, 0.05, 0.01 | 0.20, 0.18, 0.155 | -28.1, -27.0, -26.1 (v1's first strike is at -42: left out) |
| land_wood v0 to v3 | 0 | 0.16, 0.12, 0.125, 0.235 | -26.3, -27.0, -24.6, -23.8 |
| land_metal v0 to v2 | 0 | 0.215, 0.19, 0.165 | -22.0, -21.2, -21.8 |
| hit_metal v0 to v4 | 0.005, 0, 0.02, 0, 0 | 0.35, 0.15, 0.21, 0.295, 0.35 | -21.7, -24.2, -17.5, -25.2, -22.3 |
| hit_plastic v0 to v5 | 0, 0.01, 0.01, 0.03, 0.01, 0.005 | 0.14 to 0.28 | -17.7, -22.9, -17.4, -17.8, -17.2, -19.2 |
| hit_heavy v0 to v5 | 0, v3 0.01 | 0.35 (each rings 1.7 s) | -18.8 to -17.4 |

Each is turned to the loudness the speed asks for: -25 dB + 14 log10(speed), from -40 to -17.5 (0.2 m/s: -35, 1: -25, 3: -18). By the levels recorded in
the game for the casings (casings.md) his footsteps would stand at about -23 to -12 on the same scale: a reckoning, to be checked by ear.

## Landings

What's let go of asks for the ground under it every tenth of a second on its way down, so its first landing has its own word and pitch. Until then every ground was
dirt (the rays' material was never mapped in `hands.cpp`). `landground 0` is that again. A thing that lands before its ray is back takes the last ground known within 3 m.

## Not seen by any of this

Without `gunslide.h`, or with `solidwalk 0`: the gun's sides against a wall beside it, the stock at anything but what's under it (no ray of the solid world is
there). The gun's top against something over it. A magazine's or the blade's own end: a hand with something in it knocks where the hand is stopped.

Silent by choice: sliding along a face; a man hit with the gun (a tap alone). A wall hit by a thrown magazine sounds as the floor under it.
With `solidgun 0` there are no rays along the gun, so no knock.
