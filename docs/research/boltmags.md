# M40A5 and SV-98: their magazines by hand

Measured on our server, 2026-12-22 (#76). The numbers are in `src/m40a5rows.h` and `src/sv98rows.h`; `tools/boltmagtest.cpp` holds them to the
dumps and the recordings. Their bolts were already by hand (turnbolt, `src/turnboltrows.h`, `docs/research/` for the M98B); this adds the magazine.

## What was dumped and recorded

- `build\m40a5live` and `build\sv98live` (git-ignored): each gun's meshes with it in hand (`dumpown`), the gloves' mesh (13755/15051, which magfit
  needs beside them), the shot recordings of 2026-12-20 (`*_shot.bin`) and the game's own reload after the last round (`*_empty.bin`).
- **The reload has to be recorded on the plain bench.** On the sim bench R does nothing and holding B is the server's refill from the pouch: the count
  changes, no animation plays, the magazine bone never moves. Recorded on the plain bench: give, `key 1`, `ammo <me> empty`, `allrec 14`, `key r`.
- Bench commands for the sim install take `-Sim` (`set ... -Sim`, `sim ... -Sim`, `key 1 -Sim`): without it `set` writes the plain install's
  `weapon.txt` and the sim client never sees it.

| | M40A5 | SV-98 |
|---|---|---|
| body | 14127/0: 0 trigger, 1 bolt, 2 magazine, 3 frame | 16866/0: 0 trigger, 1 bolt, 2 frame, 3 magazine |
| rounds, depth | 552/14127, 16011/16011 (the body's bones, 4 the rounds, 5 the one at the face) | 678/16866, 17598/17598 (the same) |
| magazine seat on the frame | (0 0.0702 0.3781), unturned | (0 0.0846 0.3982), unturned |
| magazine on the frame | 4.4 cm tall, its bottom 1.2 cm under the stock | 7.2 cm tall, hung 1.2 cm under the stock between two cheeks reaching y -0.050 |
| live data (gundata) | 360 rpm, 490 m/s, 10+1; standing 4/5/7/7, 1.2 a shot; recoil 10, 2, none sideways, 10, 15 | 360 rpm, 520 m/s, 10+1; standing 3.5/4.5/7/5; the M40A5's recoil |
| the game's reload | out rocked 21 degrees as it drops (4.81-5.06 s); the fresh one held straight 13.6 cm below (5.31-5.50), rocked home through 30 degrees (5.56-5.88) | out tipped 13.6 degrees, then straight down (5.30-5.94 s); the fresh one straight up and home (6.31-6.38) |

## The hand on the magazine

The game's own left hand gives nothing to fit on either gun: on the M40A5 it stays on the fore-end while the magazine drops, then goes up out of the
view; on the SV-98 the fresh magazine snaps home from out of view. `magfit grip` on the M40A5's 5.31-5.50 s put the fingers 5 cm off the
magazine (the hand isn't on it). So both are held by their floor plates: `magfit base` with each gun's shape (`gunshape` without its trigger, bolt
and magazine). The SV-98's magazine has no well round its top (10 mm under the stock), which base mode took for a shape on another frame and
stopped: `wellgap <mm>` (new) widens that check, 14 mm for it. Fits: the M40A5's cups its short box from below; the SV-98's lies within 2 mm of its
magazine but for the little finger (11 mm).

By the middle (the hold every gun needs beside its base table, handednesstest C4): `magfit gripfrom` another gun's grip on its own game's
hand, moved onto this magazine: the M39's (`build\fits\m39_partial_4950.h.start`) for the M40A5, the SVD's (`svd_partial_4200`) for the SV-98.
Every finger within 2.2 mm, the palm 10 mm off. Files: `magposes/<gun>.h` the middle, `<gun>_base.h` the floor plate.

Dropped on its right side the SV-98 rolls over onto its left (bodytest b2): its bolt's knob alone sticks 5.1 cm out of that side, high.

## The bolt and the magazine

- The M40A5's magazine rocks in about its front (`rockIn` 30 degrees, a paddle ahead of it); the SV-98's goes straight up the well (`straight`,
  `rockIn` 0).
- Neither has a handle of handmag's (`leverTravel` 0): handmag used to take a "lever" at the frame's origin and, drawn 0 mm, chamber a round. It takes
  none on such a gun now (sim bench, 2026-12-22).
- `hands_turnbolt.inl`: a rise in the count within 2 s of a magazine seated by hand keeps the chamber as it was. Before, every rise was taken as the
  game's own reload and put the bolt home on a live round.

## Bench (sim, heldtest 1, 2026-12-22)

Both guns: the seated one out by hand, a fresh one from the belly, seated; the server's count 0/55 to 10/45; "a magazine seated by hand (10 loaded):
the chamber as it was (work the bolt)". Then `bolttest 1` on the SV-98: the fired case out of the port, the top round up, the bolt home on it, locked.

Not checked: how either hold feels in the headset (row 161); the M40A5's paddle and the SV-98's catch are placed from the real guns, not measured.
