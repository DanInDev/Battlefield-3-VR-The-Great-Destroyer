# The FAMAS, SCAR-L, MTAR-21 and M417: magazines that are a bone of the body

Measured on our server, 2026-12-23 (#73, #74, #76). The numbers are in `src/famasrows.h`, `scarlrows.h`, `mtar21rows.h` and `m417rows.h`;
`tools/boxmagtest.cpp` holds them to the dumps and the recordings (`build\famaslive`, `scarllive`, `mtar21live`, `m417live`, never committed);
`tools/scenarios/boxmags.txt` reloads each by a scripted hand. These four had learned rows shipped with the mod (`gunshipped.h`) and lost them for these.

## How each number was found

- **The draws and bones:** a dump with the gun in hand (`weapon.txt` "dumpown") and "allrec" over the game's own two reloads. The depth pass orders its
  bones another way on the MTAR-21 and the M417: its handle, magazine and frame have numbers of their own there.
- **The seat, the magazine's path, the handle's travel:** the bones against the frame bone, frame by frame.
- **The magazine's box, the well's lip, the knob, the muzzle:** the dump's own vertices.
- **The hand on the magazine:** the game's own hand, fitted to the magazine at one moment of its reload (`magfit ... grip`).
- **The sights:** the zoomed camera's height over the gun, measured against the PDW-R's known sight in the same life. The same way gave the USAS-12's
  within 1 mm. Two sessions compared with each other were 15 cm off: always calibrate in one life.
- **The spread and recoil:** `bfvr.sync gundata`. The mod finds a gun's spread only when all its numbers match to the bit; with one wrong it stays
  the game's own ("no scatter's numbers left to change"). The M417 took two goes: its crouched and prone steps while moving are 0.65 and 8, not its
  others' 0.55 and 15, and its vaults, which gundata doesn't say, are 3.5, the second with 8 (read in the bench client's memory). The other three's
  vaults were guessed at 2.5, and match. `boxmagtest` compares each row with `gundata.txt`, but for the vaults.

## What the game does in its reloads

| | FAMAS | SCAR-L | MTAR-21 | M417 |
|---|---|---|---|---|
| body, frame bone | 16065/0, 3 | 17826/0, 4 | 20511/186, 3 | 12630/312, 4 |
| the magazine's bone (depth pass) | 2 (2) | 2 (2) | 2 (3) | 3 (4) |
| rounds | 312/16065 | the body's bone 1 | 186/0 | 312/0 |
| top out of the well after | 4.8 cm | 8.4 cm | 2.8 cm | 9.0 cm |
| the magazine's way | tips up to 12 degrees going out, 8 coming in | 9 degrees at most | straight | straight |
| the handle drawn, empty reload | 7.34 cm | 14.13 cm, held back | 11.16 cm, held back | not touched |

## Known limits

- All four take the magazine straight, the FAMAS too, whose own hand tips it.
- The SCAR-L's 459/17826 is on its frame, not its rounds.
- The M417's T is worked where it is but isn't drawn moving: its bone holds the grip's and the rail's pieces too. Its travel is the M27's, not measured.
- The ejection ports, the magazine releases and the bolt catches are derived, none seen working.

## The G53: the same, with the HK handle

`src/g53rows.h`, the last of these rows; `build\g53live`. Its magazine is a bone of its body as well (bone 3 of 14589/0, frame 2; 3 and 2 in the depth
pass 15198). The draw 3339/0 is its iron sights, which never leave the frame: taken for its magazine at first, as only its size had been looked at.
Two pieces are drawn apart on the magazine's bone: the top rounds (237/14961) and a part of its lower body (372/14589).

Its handle in the empty reload: folded forward on the left, swung out 62.8 degrees about (x 0.0006, z 0.6162), drawn 10.5 cm back, turned up 32.4 degrees
about the tube's middle (x 0, y 0.0481) into its notch, left there while the magazine is changed, then knocked down. Solved from those poses, with every
vertex of the handle within 0.4 mm. Until then a gun's handle either swung (the G3A3, the G36C) or had a notch (the UMP-45): `handmag` and `skin.cpp`'s
`PullLever` now do both on one, the swing first, and a handle in its notch stays swung out.

## The AUG A3, QBZ-95B, L86A2, QBU-88 and SKS

`src/augrows.h`, `qbzrows.h`, `l86rows.h`, `qburows.h`, `sksrows.h`; `build\auglive` and so on, the same evening. Held to their dumps and recordings by
`boxmagtest`, reloaded by `tools/scenarios/boxmags2.txt`.

| | AUG A3 | QBZ-95B | L86A2 | QBU-88 | SKS |
|---|---|---|---|---|---|
| body, frame bone | 15414/0, 1 | 15351/0, 4 | 16785/0, 2 | 13365/0, 2 | 21366/0, 2 |
| the magazine's bone (a spare's) | 3 | 2 (3) | 1 | 3 (4) | 3 |
| rounds | 309/15414 | 312/15351 | none | 291/13365 | none |
| the magazine's way in | 10 degrees, then straight | rocked, 24 degrees | straight | rocked, 24 degrees | rocked, 20 degrees |
| the handle, empty reload | not touched | 10.75 cm | not touched | 12.89 cm | 8.41 cm |
| the two vaults' step | 2.5 | 2.5 | 3.5 | 3.5 | 2.5 |

- **Two magazines in the mesh:** the QBZ-95B and the QBU-88 carry a spare behind the gun (a metre, and 0.6 m), which their reloads bring in while the first one goes
  back there. It's hidden with a hand's reload (`HeldMagBones::spareColour`).
- **The vaults** were read in the bench client's memory this time, all of them: three light machine guns and the QBU-88 have 3.5, not 2.5.
- **The QBU-88 and the SKS hold no bolt open here.** A magazine fired dry (`_shots.bin`) sends the handle home after the last shot, though the real ones
  hold it back. As the drawn gun does: the handle is drawn after every empty magazine.
- **DERIVED:** the AUG's travel (10 cm; nothing in the game ever moves its handle) and the L86A2's (the L85A2's 9.3 cm); the ports, releases and catches.
- **The sights' reference drifts.** The place of the zoomed eye moved 6 cm, then 21, sideways during one run of fourteen guns in one life. Each gun's was taken
  again between two readings of the PDW-R, and kept only where those two agree (0.0 mm apart). For the L86A2 and the SKS only one side was good, and the later life's
  files have taken the QBU-88's and the SKS's second reading's place; all five heights are the first run's too, within 0.1 mm.
- **A PDW's magazine** needs `NoSecondaryAccessory`: given with `NoPrimaryAccessory` the M5K has none at all (its magazine 390/237, rounds 237/0).

## The PP-19, QBB-95 and MG36

`src/pp19rows.h`, `qbbrows.h`, `mg36rows.h`; `build\pp19live` and so on. Held to their dumps and recordings by `boxmagtest`, reloaded by
`tools/scenarios/boxmags3.txt`.

| | PP-19 | QBB-95 | MG36 |
|---|---|---|---|
| body, frame bone | 14952/0, 2 | 20373/0, 3 | 22500/0, 4 |
| the magazine's bone | 3 | 0 | 0 |
| rounds | none | 312/20373 | 312/22500 |
| rocked in | 32 degrees | 15 degrees, from 4.5 cm down | 20 degrees, from 8.5 cm down |
| the handle, empty reload | 2.62 cm | 11.63 cm | swung out 90 degrees, 10.5 cm |
| the two vaults' step | 2.5 | 3.5 | 3.5 |

- **The PP-19's magazine is its front grip.** The game's own palm rests on its front half (z 0.502) and its reload takes it by its back end (z 0.411), so a
  hand within 4.5 cm ahead of the back end takes the magazine, and one further on holds the gun. `boxmagtest` holds both.
- **The drums** are taken anywhere across them (`handmag::Gun::wide`, the M249's pouch). The QBB-95's hangs 3 cm off to the left: a right hand holds it as
  it took it.
- **The MG36's handle is the G36C's:** its bone 3 swings about z 0.4777 while bone 2, the carrier, goes back. Both of its reloads begin with the carrier 9.4 cm
  back, a full magazine or none: a look of the game's, not a hold-open.

## The L96 and the JNG-90

`src/l96rows.h`, `jngrows.h`; their bolts in `src/turnboltrows.h`; `build\l96live` and `build\jnglive`. Held to their dumps and recordings by `boxmagtest`
(its part 7 the bolts), worked by `tools/scenarios/boltmags.txt`.

| | L96 | JNG-90 |
|---|---|---|
| body, frame bone | 13311/0, 3 | 17481/0, 3 |
| bolt's bone, magazine's | 1, 2 | 2, 1 |
| the bolt | up 56.4 degrees, back 10.29 cm | the same |
| the line it turns about, over the frame | 6.42 cm, the muzzle's | 5.04 cm, 1.4 mm under the muzzle's |
| the game's cycle after a shot | 1.38 s | 1.30 s |
| hangs below the stock | 1.2 cm | 1.3 cm |
| the two vaults' step | 5.0 | 5.0 |

- **The SV-98's animation** works both bolts. `<gun>_shot.bin` is the cycle after one shot; `bfvr.sync gundata` prints its length now (`bolt_time`).
- **No round is drawn** at either's face or in the magazine, in the hand or in the game: the bolt comes back on an empty port.
- **Straight in.** The JNG-90's is brought up tipped 15 degrees and stands within 8 by the time its top reaches the well.
- **DERIVED:** the ports and the magazines' catches.

## The M5K

`src/m5krows.h`, `build\m5klive`. Held to its dumps and recordings by `ownmagtest`, its handle's notch by `boxmagtest`; worked by `tools/scenarios/m5k.txt`.

- Its body 17373/0 (0 the handle, 1 the frame, 2 the trigger) and its depth pass 18333/18333 have no magazine. That is a mesh of its own, there with
  `NoSecondaryAccessory` only: rounds 237/0 first, the magazine 390/237, both on one bone in its depth pass 627/627. Seated at (0.0008 0.1101 0.3501), unturned.
- The game's reload: the handle back 5.33 cm (2.77 to 2.95 s), turned up 37.5 degrees about a line 8.68 cm over the frame, 0.1 mm off the row's; the magazine out
  tipped 11 degrees; the fresh one straight for its last 4 cm; the handle knocked home (5.11 to 5.22 s). It doesn't swing out first, as the G53's does.
- **A trap:** a mesh that isn't first in its buffer has its own vertex offset (`vb 0 ... offset` in its `dump.txt`). Read without it, the magazine's top came out
  5 mm high: its rounds'. `ownmagtest` reads it right. The SPAS-12's and the MP412 Rex's bodies have one too.
