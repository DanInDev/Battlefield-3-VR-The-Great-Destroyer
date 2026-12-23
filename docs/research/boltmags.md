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

## Bench (sim, 2026-12-22)

The M40A5, one run (13:41-13:45): emptied (`ammo empty`: "a shot (0 loaded): the round a fired case in the chamber"); heldtest 1: the seated one
out by hand, a fresh one seated, the server's count 0/55 to 10/45, "a magazine seated by hand (10 loaded): the chamber as it was (work the bolt)";
bolttest 1: "the fired case flies out of the port", "the magazine's top round up in front of the bolt (9 left under it)", "locked on a live round";
the trigger: "the fire button down sent", the server's count 10 to 9. Bolt again, then heldtest 1 with rounds left: "the magazine out by hand (1
loaded): the chamber as it was" (no shot taken), the count 1/53 to 11/43; the trigger then sent the shot with no refusal ("the fire button down
sent" at 13:45:01, the game's window in front since 13:44:57, the bolt's "didn't fire" line absent), but the server's count stayed 11 and
no shot or recoil line followed: unexplained then. **Checked 2026-12-23** (`tools\bench-scenario.ps1 m40a5mag`): the same case,
1/53 to 11/43 by hand, the trigger with the bolt untouched: a shot, the server's count 11 to 10. A re-run (13:49) never joined: the client's window was refused the focus
(another program in front) and stayed on the soldier screen. Next on the bench: a full M40A5 fired, the bolt worked, a reload with rounds
left, the trigger, and the server's count. The SV-98: heldtest 1 the same, 0/55 to 10/45, the chamber kept.

The verifier's first round (2026-12-22) found two faults, both fixed in this branch: a turn bolt gun run dry stayed "dry" by the lever's rule (no
lever clears it on these; with "boltbyhand 0", the game's bolt, too: a row with no handle is never held dry either), so after a reload by hand and the bolt worked the trigger was refused ("the chamber is empty: pull the lever"); and the
server's count falling to the chambered round as the magazine came out was taken for a shot, losing the live round of a reload with rounds left.

Not checked: how either hold feels in the headset (row 161); the M40A5's paddle and the SV-98's catch are placed from the real guns, not measured.

## The M98B (2026-12-23)

From its live dump and the two reloads of 2026-12-20 (`build\m98blive`: `m98b_empty.bin`, `m98b_partial.bin`, on our server). Its numbers are in
`src/m98brows.h` (`kMag`), beside its bolt's.

- **Magazine:** body 17274's bone 0, its seat (0 0.1422 0.4789) on the frame, unturned; 11.6 cm tall, 11.8 from back to front, 4 across at its
  floor plate. Its rounds are 552/17274's bone 0, 4 in the depth pass.
- **The well's lip slants:** y -0.022 at the box's back, 0.017 at its front.
- **The game's reload:** out all but straight down (4 degrees at the lip), the fresh one up turned 6 degrees at most over its last 7 cm, under 1 for
  the last. So straight, as the SV-98's.
- **By its floor plate:** `magfit base` with `build\guns\m98b.bin` (gunshape without bones 0 and 2): every part within 2 mm but one joint of the
  ring finger (5 mm).
- **By its middle:** the game's own hand (`magfit grip`, 5.45 to 5.6 s) goes 12.5 mm into the box, and the M39's grip 8.5 mm, so neither. The SVD's
  (`gripfrom svd_partial_4200`) lies along its left side, the thumb round its back, 5 mm off at the index finger's root and 3.3 mm in at the ring's.
- **Bench** (sim, `tools\bench-scenario.ps1 m98bmag`): emptied, 0/60 to 5/55 by hand, the chamber still empty; the bolt fed a round and the shot
  took the count to 4. The bolt again, then a reload with rounds left: 1/58 to 6/53, and a shot with the bolt untouched: 6 to 5.
- Not checked: how either hold feels in the headset (row 163).
- Its release, a paddle at the front of the trigger guard, is placed from the real gun, not measured.
