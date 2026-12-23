# Type 88 (Weapons/Type88/Type88): held and reloaded by its own row

Measured on our server, 2026-12-23 (#75). The numbers are in `src/type88rows.h`; `tools/type88test.cpp` holds them to the dump and the recording.

## What was dumped and recorded

- `build\type88live` (git-ignored): its meshes with it in hand (`dumpown`) and `t88_empty.bin` (14 s, the game's own reload after the last round).
- Draws: the body 20703/0 (0 the frame, 1 the charging handle on the right, 2 the trigger, 3 the box, 4 the feed cover); the belt **twice**, 5202/20703
  and 2040/25905 (the rounds' tips, a second material) on the same five bones, 0 across the tray to 4 into the box; the depth pass 27945/27945: the
  body's 0-4, then the belt's as 5-9 (every other belt gun's has the belt first).
- Live data (`bfvr.sync gundata`): 650 rpm, 600 m/s, 100 rounds, a 7.4 s reload; standing 5/6/7/7 with 0.1 a shot, its recoil 10, 0.36 a shot, -0.3 to
  0.3 sideways, 10, 12; zoomed 0.5 and 1.5; crouched 4 and 5; prone 3 and 4. Its vaults read `?`: taken as its base.

## The game's reload

| s | what |
|---|---|
| 4.28-4.70 | the handle drawn 12.9 cm straight back and home |
| 5.78-6.10 | the left hand lifts the cover at its rear, to 81.7 degrees |
| 6.55-6.64 | the box slides 3.2 cm to the gun's left, level, along its rail |
| 6.65-7.20 | it drops away, turned 62 degrees and more |
| 7.6-8.45 | a new one comes in from the left, turned over by up to 100 degrees as it comes |
| 8.47-8.61 | pushed home the last 3.7 cm, level |
| 9.19-9.98 | the belt laid from the box into the tray (the count 1 to 101 at 9.9 s) |
| 10.15-10.31 | the cover slapped shut |

## How the row was made

- **The box's hold** is the game's own left hand pushing the fresh one home, as it is: palm 1 mm off, every finger within 3 mm. The first belt box that
  needed no moving of the hand.
- **The box's way** is only the rail's part of the game's: free 2.8 cm out to the left, on from 3.9 cm. The turning over before and after is the game's
  hand's; a player holds the box as they hold it. A pull straight down leaves it on. The recorded slide
  ends at 3.2 cm, and a pull counts only past `handmag.cpp`'s `kPullDead`, so on the first bench run the box never came free: a last row carries the
  slide straight on to 10 cm.
- **The cover's hold:** `magfit vanilla` on the game's left hand 5.6-5.86 s, then `soft` 2.5/8: palm 13 mm, fingers within 2 mm at their tips.
- **The handle:** `over` and `under` on its knob (-0.0629 0.0088 0.3652). The under hold's ring and little fingers are about 5 cm off it.
- **The belt drawn twice:** `HeldMagBones::beltAlsoCount` / `beltAlsoStart`, asked through `IsBeltDraw`; its place in the depth pass,
  `beltDepthFirst`. Every other gun: none, and first, as before.
- **Its body on the ground:** the fitter's 22 points left the cover's top out, 11 mm in the ground when it lies upside down; `gunbodyfit`'s new `pin`
  keeps that vertex. The M40A5 has one too (10.2 mm in one drop of 195, seen once its points were on this PC).

## Not measured

The shell effect and the port (the PKP's throw, a 5.56 case), the box's empty weight (0.6 kg, the PKP's), the kick (the physics placeholder).
