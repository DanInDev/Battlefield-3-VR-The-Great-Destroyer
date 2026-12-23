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
- The G53's magazine is a mesh of its own (3339/0): it goes the PDW-R's way (`own-magazines.md`), not this one.
