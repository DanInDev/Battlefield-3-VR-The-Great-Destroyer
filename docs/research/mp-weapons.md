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
