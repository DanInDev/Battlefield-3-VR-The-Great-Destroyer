# The USAS-12, the PDW-R and the PP-2000: magazines that are meshes of their own

Measured on our server, 2026-12-23 (#77). The numbers are in `src/usas12rows.h`, `src/pdwrrows.h` and `src/pp2000rows.h`; `tools/ownmagtest.cpp` holds
them to the dumps and the recordings.

## The trap: the magazine comes with an accessory

The game makes these guns' magazine only while the gun carries one of the accessories of its magazine's slot, the plain one included. Given bare
(`bfvr.sync give <player> Weapons/USAS-12/U_USAS-12 0`) the gun has no magazine and its reload's hand closes on nothing. A player's own kit always
carries one. For tests give it too:

| gun | give it with | body | magazine | rounds | their depth pass |
|---|---|---|---|---|---|
| USAS-12 | `Weapons/Common/NoPrimaryAccessory` | 14136/0, frame 3 | 696/0 | 450/696 | 1146/1146 (0 the magazine, 1 the shells) |
| PDW-R | `Weapons/Common/NoSecondaryAccessory` | 12336/0, frame 2 | 612/312 | 312/0 | 924/924 (one bone for both) |
| PP-2000 | `Weapons/Common/NoSecondaryAccessory` | 12819/0, frame 3 | 870/0 | 468/870 | 1338/1338 (0 the magazine, 1 the rounds) |

`HeldMagBones::partRequired` (the MP7's) keeps the hand off a gun whose own magazine isn't drawn.

**The Extended Mag's long magazine (2026-12-25)** is another mesh on these three and the MP7, on the regular one's bones, and is reloaded by hand too
(`src/magvariant.h` says which of the two is on the gun; the hand can take it down to its lower foot, `handmag::Gun::longer`; the MP7's hold is
moved down to the long one's plate, `mp7rows::kExtHold`):

| Gun | Its long magazine | Its rounds | Depth pass | Rounds in it |
|---|---|---|---|---|
| USAS-12 | 840/0 | 450/840 | 1290/1290 | 10 |
| PDW-R | 1080/312 | 312/0 | 1392/1392 | 30 |
| M5K | 558/333 | 237/0 | 891/891 | 30 |
| MP7 | 816/0 | 468/816 | 1284/1284 | 40 |

Every other gun's Extended Mag is drawn by its regular magazine's draws, and its reload by hand needed no change. Bench: `longmags.txt`.

## The game's reloads after the last round

| | USAS-12 | PDW-R | PP-2000 |
|---|---|---|---|
| the old one out | 2.92 s, straight down | 3.03 s, dropped | 2.97 s, down out of the grip |
| the fresh one home | 4.2 s | 4.33 s | 4.05 s |
| the handle back, home | 4.92-5.05, 5.56 s | 5.05-5.11, 5.34 s | 4.98-5.03, 5.27 s |
| its travel | 14.35 cm | 9.07 cm | 4.34 cm |
| the well | straight | raked 6 degrees | raked 6 degrees |

None holds open after its last shot. Its scatter and recoil are in each row, read live (`bfvr.sync gundata`).

## How the rows were made

- **Hands:** `magfit` on the game's own left hand, then `soft` 2.5/8 against the gun's shape. The USAS-12's is a grip round the middle; the other two
  pinch the base, as the game does, because only 2 to 3 cm shows below the well. The USAS-12's handle has an under hold as well.
- **Sight lines:** the game's zoomed eye on the bench (`press aim`, `drawscan`: FOV 40): 10.3, 9.7 and 4.8 cm over the frame, the irons' tops within 1 mm
  or two of it. The USAS-12's and the PDW-R's irons are meshes of their own (`Weapons/Common/NoOptics`).
- **Bodies on the ground:** the PP-2000 has its wire stock out, its foot 2.5 cm to the right; it stood upright on that and its magazine until `gunbodyfit`
  raised the foot's outer corner by 5 mm (`pin`).

## Not measured

The ports and the releases' places (derived), the empty magazines' weights, the PDW-R's and PP-2000's shell effects (the MP7's throw), the kick (the physics
placeholder).
