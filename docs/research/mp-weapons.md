# Multiplayer weapons: what the mod really does with each (verified)

The verified half of #71's checklist. Each row is from a bench run, never from the mapping on paper. The run is
`tools\weaponrun.ps1` (#96): every multiplayer gun given to the bench soldier in turn by `bfvr.sync give`, then the log
and the server read back. Re-run it after any change to the gun tables.

## Run of 2026-12-18: 45 of 45 drawn and known

`weaponrun.ps1` with `learnguns 1` (25 s a gun for the last seven): every gun is held, 17 by hand-made rows and 28 by learned ones
(`heldguns.txt`). The M9 needed `barestate::SceneOnly` (its depth pass, 11970 from 11970, was tagged as the train scene's pistol); the ACR
(ACW-R) and L85A2 rows in `recoilguns.h` (no mechanics before). At 9 s a gun the run missed four that hold fine (SCAR-H, G36C, F2000,
A-91): give a learned gun 25 s. The launchers too (SMAW, Stinger by rows; RPG-7, Igla, Javelin, M320, M26 learned). The stage of
every item, gadgets and attachments included: [hands-map.md](hands-map.md).

## Run of 2026-12-14 (vu/main fa560b4, guns without attachments)

Bench: our server, `standin 1`, `benchhands 1`, 7 s a gun. "Body" is the log's `Held gun: N indices in hand` (the
gun's colour draw matched to a row of `gunbodies.h`); "Hands" is `Free hands: the X in hand` (the mod's hands hold it);
"Mechanics" is `Gunmech: the X in hand` (`gunfacts`: magazine, button, bolt). "Server" is `bfvr.sync ammo`.

**17 of 45 are drawn in the mod's hands and known**, the 19 bodies `gunbodies.h` has (less the Stinger and the AT4, not
in this run). The others are known to the mechanics table, and the server gives and loads them right, but **the mod
never sees their body**: the free hands fall asleep ("no gun drawn lately") and keep the gun before in the hand.

| Gun | Drawn and known | Body | Hands row | Mechanics row | Server: rounds/spare, holds |
|---|---|---|---|---|---|
| M9 | no body | | | M9 | 16/80, 16 |
| M1911 | yes | 9828 | M1911 | M1911 | 9/72, 9 |
| MP-443 | no body | | | MP-443 | 18/90, 18 |
| Glock 18 | no body | | | Glock 18 | 20/100, 20 |
| .44 Magnum | no body | | | .44 Magnum | 6/48, 6 |
| UMP-45 | yes | 19314 | UMP-45 | UMP-45 | 26/182, 26 |
| MP7 | no body | | | MP7 | 21/168, 21 |
| P90 | no body | | | P90 | 51/204, 51 |
| PP-2000 | no body | | | PP-2000 | 21/168, 21 |
| PDW-R | no body | | | PDW-R | 21/168, 21 |
| AS Val | no body | | | AS Val | 21/168, 21 |
| AKS-74u | yes | 17991 | AKS-74u | AKS-74u | 31/217, 31 |
| M4A1 | yes | 22194 | M4A1 | M4A1 | 31/217, 31 |
| SCAR-H | no body | | | SCAR-H | 21/168, 21 |
| G36C | no body | | | G36C | 31/217, 31 |
| SG 553 | no body | | | SG 553 | 31/217, 31 |
| ACR (B2K) | no body, no mechanics row | | | | 27/216, 27 |
| M416 | partly: hands as the generic rifle, no body line | | rifle | M416 | 31/217, 31 |
| AK-74M | yes | 21723 | AK-74M | AK-74M | 31/217, 31 |
| AN-94 | yes | 16188 | AN-94 | AN-94 | 31/217, 31 |
| AEK-971 | yes | 21585 | AEK-971 | AEK-971 | 31/217, 31 |
| KH2002 | yes | 15237 | KH2002 | KH2002 | 31/217, 31 |
| G3A3 | yes | 23064 | G3A3 | G3A3 | 21/168, 21 |
| F2000 | no body | | | F2000 | 31/217, 31 |
| M16A4 | yes | 17013 | M16A4 | M16A4 | 31/217, 31 |
| A-91 | no body | | | A-91 | 31/217, 31 |
| L85A2 (B2K) | no body, no mechanics row | | | | 31/217, 31 |
| RPK-74M | yes | 24492 | RPK-74M | RPK-74M | 46/230, 46 |
| M240B | yes | 27588 | M240 | M240B | 100/400, 100 |
| M249 | yes | 24291 | M249 | M249 | 100/400, 100 |
| PKP | yes | 23298 | PKP | PKP | 100/400, 100 |
| Type 88 | no body | | | Type 88 | 100/400, 100 |
| M60E4 | no body | | | M60E4 | 100/400, 100 |
| M27 IAR | no body | | | M27 IAR | 46/230, 46 |
| 870 MCS | no body | | | 870 MCS | 5/50, 5 |
| M1014 | yes | 13377 | M1014 | M1014 | 5/50, 5 |
| Saiga 12K | yes | 14970 | Saiga 12K | Saiga 12K | 7/56, 7 |
| USAS-12 | no body | | | USAS-12 | 7/35, 7 |
| DAO-12 | no body | | | DAO-12 | 8/40, 8 |
| Mk11 Mod 0 | yes | 12456 | Mk11 | Mk11 Mod 0 | 11/88, 11 |
| M39 EMR | no body | | | M39 EMR | 11/88, 11 |
| SVD | no body | | | SVD | 11/88, 11 |
| M40A5 | no body | | | M40A5 | 11/55, 11 |
| M98B | no body | | | M98B | 6/60, 6 |
| SV-98 | no body | | | SV-98 | 11/55, 11 |

Not run: the M82A3 (no multiplayer unlock found: `U_M82A3`, `U_M82`, `U_M82A3_MP` all missing on our server).

### The learner on the bodiless guns

`weapon.txt learnguns 1` (#36, built into the DLL) on the M9, MP7, G36C, SCAR-H, F2000 and SVD: none learned in 9 s
each. The learner logged `draw 11970 from 0 isn't a gun to learn: too short for a gun` and `draw 17529 from 0 not
learned: its body would stand on its narrow bottom (upright it touches off its keel)`. So the 26 bodiless guns wait on
#36 (or on a hand-made body each, from a mesh dump, as `gunbodies.h`'s were).

### Gadgets

The soldier's slots line names the medic's `Weapons/Gadgets/Medicbag/MedicBag` and
`Weapons/Gadgets/Defibrillator/Defibrillator` "not in the guns' table": no gadget has a body or a hand row yet (#97).

## A launcher under a rifle (#78, 2026-12-25)

- The menu's third choice beside the foregrip and the bipod is `Weapons/Common/NoSecondaryRail` plus a launcher unlock of the rifle's own: `U_M16A4_M320_HE|LVG|SHG|SMK`,
  `U_M16A4_M26_Buck|Flechette|Frag|Slug`, likewise for the M416; the AEK-971, AK-74M and AN-94 have `_M320_*` (drawn as the GP-30 on the AEK-971), the G3A3 `_M26_*`.
  `rcon bfvr.grenade parts <unlock>` lists a gun's choices, `bfvr.grenade meshes <unlock>` its bodies.
- It is a second weapon in slot 2 **under the rifle's own name** (the M320 1 of 3, the M26 6 of 30). The rifle's body stays drawn, so to the mod the player holds the same gun.
- The M320 floated loose in front of the player: its three draws (7848/0, 1440/7848, 9288/9288) are also the campaign M416's launcher's, and weren't given to another gun.
  They now go with the gun in the hands (`src/underbarrel.h`). The M26 and the GP-30 always did.
- With slot 2 selected the server counts the launcher's rounds, so the rifle's magazine by hand is off till the rifle is selected again, and no second rifle hangs on the sling.
- **The M320 by hand, on the M416 and the M16A4** (`src/launcherhand.h`): the left hand on its grip puts it in the hands, that hand's trigger fires it, a pull when it isn't ready
  pushes its release, let go of the rifle is back. The breech, the case and the round are the campaign's (`src/m320.h`). Scenarios `m320byhand` and `m16m320byhand`.
- **Only the player's own keys switch weapons on a client.** `player.input:SetLevel` and the `Input:PreUpdate` hook's `cache:SetLevel` select nothing (about 50 presses of seven
  concepts). Key 3 selects the launcher from the rifle, key 1 the rifle. Key 3 is slot 4's too (the medic bag, thrown at once), so the mod never presses it with something there.
- **What the menu fits** (M416, underslung rail, M320; `bfvr.sync mirror probe`): slots 0 and 2 both carry `Weapons/Common/NoSecondaryRail` and `Weapons/M416/U_M416_40mm_HE`, slot 4 is
  empty. Without the 40 mm part the launcher is drawn only while it's selected. `bfvr.sync kit` takes parts after a `+`.
- The M320's place on another rifle is measured from its own draw (`src/skin_launcherpart.inl`): on the M16A4 the M416's space lies about 11 cm forward (10.7 and 11.1 in two runs) and 1.1 cm down, not turned.
- 3 rounds spare, 6 at times: most likely a squad mate's explosives perk (the menu showed it in the squad then).
- A launcher selected with a button stays selected when its grip is let go of.
- **The GP-30 (`src/gp30.h`, 2026-12-25):** one mesh, 6666/0 and its depth 6666/6666, bone 0 the round, bone 1 the body. Nothing opens: the round (116 mm, 40 mm across)
  goes in at the muzzle base first and seats with 8 mm of its nose out; the shot takes all of it. It runs on the M320's module turned end for end (`m320::Frame::muzzle`). The
  hand on its grip and the hand holding a round by its nose are the game's own, taken from its recorded reload (`tools/gp30hand.py`, `src/gp30hand.h`).
  On the simulated headset the round lines up with the barrel with the left hand turned about 60 degrees inwards.
- **The M26 by hand** (`src/m26.h`, `src/hands_m26.inl`; its hand from the game's own reload, `tools/m26hand.py`): a straight-pull repeater, so the handle on its left is
  pulled and let home after every shot. The left hand rests on that handle as the game has it: with a shell ready its trigger fires, otherwise the same hand pulls it. The magazine
  below it comes out down its line and a new one from the belly goes up it; one out of an empty chamber needs the handle again, one with a shell in it is ready at once (5 + 1).
- The server counts it (bfvr-sync 0.2.38, `glmagout0|glmagout1|glmagin`). Its data says a capacity of 1 with 6 loaded, so the mod knows the M26 by its drawn model, never by its capacity.
- Its shell part, without which it's drawn only while selected, is `Weapons/M16A4/U_M16A4_12g_Buck`. Its draws: 9651/0 (body, bolt, handle, magazine), 450/9651 (the top shell), 10101
  (depth). Scenarios `m16m26byhand` and `m416m26byhand` (the M416's parts are drawn by `RideRiflePart`, so its
  M26 is noted and placed there). An older bfvr-sync leaves the M26 to the game's own reload. Its sounds are the Saiga's for now.

## Iron sights at the eye (#78, 2026-12-25)

Sixty guns pictured down their irons on the bench, the grip placed by each row's own line (`NoOptics`). All but seven had the irons on the line. Those seven rows hold an optic's line
(the Mk11's rifle scope, the AS Val's Kobra) or the rail's top, and bullets start on that line, so with bare irons they ran beside the sights. `src/ironlines.h` has their irons,
used while no optic is on the gun:

| | row's height | irons at the eye | tilt |
|---|---|---|---|
| L85A2 | 50 mm | 107 mm | falls 1.47 degrees |
| ACR | 57 mm | 93 mm | level |
| M27 | 81.5 mm | 112 mm | falls 0.83 degrees |
| M39 | 99.6 mm | 92 mm | level |
| Mk11 | 92.2 mm | 79 mm | level |
| M60E4 | 102.4 mm | 136 mm | level |
| AS Val | 104 mm | 59 mm | level |

- Measured with `zoom 1` and `drawscan` (the game's zoomed eye in the frame bone). The heights agree with four known guns to a millimetre. **The view's tilt does not:** some
  readings carry 1.5 degrees upward that aren't the gun's (the M60 read 1.53 degrees up, then level a few minutes later). Repeat a tilt and look down the sights before using it.
- An unlock name the server doesn't know leaves the last gun in the hands, so the picture is of that one: it's `Weapons/RPK/U_RPK-74M` and `Weapons/SAIGA20K/U_SAIGA_20K`.
- The log says which line is used when it changes ("the L85A2's own irons are its line", "a sight is on it"); the "in hand: by" line comes a frame before an optic is seen.
- **The G17C's suppressor (#79)** is drawn on its muzzle, like the Glock 18's (`Weapons/Glock17/U_Glock17_Silencer`).
