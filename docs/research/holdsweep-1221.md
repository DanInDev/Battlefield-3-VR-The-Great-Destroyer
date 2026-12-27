# Every fitted hand measured on every hand the game draws (2026-12-21/22)

The holds of `src/magposes`, `sidelever.h`'s hooks, the lids, the front hands and the shells, each measured by `tools/holdsweep.cpp` on the Marines' gloves,
Dima's hands and Blackburn's bare ones, the left's skin and the right's own, both ways: the hand's skin in what it holds and the rest of the gun, and the
part's and the gun's surface in the hand; at every place it is drawn at (a magazine's whole way out and in, a handle's whole pull, a lid's every opening).
The line is 1.5 mm, the glove's give. The rows: `tools/holdsweep/rows.txt`. The tables fitted again: `src/magposes/f1221`, given by `src/fits1221.h` with
weapon.txt **`fits1221`**, on without a line since 2026-12-23 (the owner on their pictures, 2026-12-22: "they're good for now"; `fits1221 0`: every gun's hands are the ones they were, to the pointer).
Switch it with the hands free: whatever is in a hand on the gun at that moment is let go of, as when the gun changes. The gun's chamber stays as it is
(`fits1221::RowOf`: a gun's row and its copy are one gun to it).

## How to measure and fit
```
holdsweep tools/holdsweep/rows.txt sweep out.tsv                      every row, one table: hold, hand, deepest, where, verdict
holdsweep tools/holdsweep/rows.txt m16a4 pics=out/m16a4               one of them, its six views beside it
holdsweep tools/holdsweep/rows.txt m16a4 out=out/m16a4.h grid=2 aim=1.3 hands=marine,dima from=0 seeds=2 hops=12 polish=8
```
The last fits it again: the hand moved and turned and its fingers bent by the least that takes everything out, each part that touched still touching.
`"vanilla=<recording>|<from ms>|<to ms>"` begins from the game's own hand in its recorded reload; `table=`, `VCHECK_HOLD=`, `VCHECK_FINGERS=` and `shift=`
from another gun's hold. `HOLDSWEEP_B`, `_W`, `_SH`, `_G` in the environment say where the mesh dumps are. A sweep of one hold takes 1 to 15 minutes on
one processor, a fit 20 minutes to an hour.

The tests of the hands on the guns run on these tables as well (`heldmagfitstest`, `otherhandfitstest`, `leverfingersfitstest`: the same tests, built from a copy
of the sources with each table in its own's place, `tools/fits1221tree.cmake`): clean isn't enough, a hand must be drawn where it takes the magazine from.
`holdsweep` itself isn't in the everyday build: `ninja holdsweep`.

## What each was made from
- **SCAR-H's magazine**: it had no hold of its own, only the M416's hand moved onto it, 11 mm in the palm. Now the M16A4's new hand laid on it, the thumb along its side, 1.26 mm at the deepest.
- **M16A4, M4A1**: the tables they had (the palm 11 mm in), as little moved as would do, the thumb asked along the magazine's side.
- **AN-94, RPK-74M**: the AK-74M's hold, the one the owner likes, moved onto theirs.
- **The Mk11's magazine**: the M16A4's new hand moved onto it (its own, out of the 15 mm it was in, lay beside the magazine and not round it).
- **The 870's front hand**: the table it had, its place kept: the hand's middle 5 mm from where the hand holds the pump (`r870rows::kLeftPalm`), its fingers laid on the
  fore-end. With `pump870 1` alone: `fronthold 1` gives the 870 nothing, as before. (The first one stood 24 mm off it.)
- **The SCAR-H's front hand**, its first: the game's own at rest (the first 0.25 s of SCARH_partial.bin), taken out of the gun it was up to 10.7 mm in.
  With `fronthold 1`.
- **G3A3, KH2002**: the tables they had, as little moved as would do, the thumb along the magazine's side. (The first ones came from the game's own hand in their
  reloads: clean too, but the G3A3's was drawn 10 cm below where the magazine is taken and 6 ahead of it, so nothing could be taken from there, and the
  KH2002's right hand stood nearer its pistol grip than its magazine, and took that.)
- **Saiga 12K** (3.340 to 3.470 s of SAIGA12K_partial.bin), **the M240's box** (2.985 to 4.600 s of M240_empty.bin): the game's own hand in that gun's reload. The
  box's hand differs plainly from the one it had: the same grasp, higher, its thumb over the box's top.
- **The M240's lid**: the table it had, clean over the first 9 cm of the lid (`lidSlideMost`); the hand goes no further along it, as on the PKP's.
- **The front hands of the PKP and the UMP-45**: the game's own hand there at rest (they were clean in millimetres and judged poor by eye).
  The PKP's palm hangs 20 mm under its handguard (7 before): the owner's eye decides.
- **A light grip** opens a front hand's fingers. The PKP's ring finger then went 4.5 mm in and the SCAR-H's little finger 2.2, so theirs stay closed;
  every other front hand is clean opened as far as its row lets it (`opens=` in rows.txt; frontholdtest's H2).
- **The handles**, the G3A3's with them: the tables they had, as little moved as would do.

Still past the line, and why:
- **M249's box**: the box is as wide as the hand and its top lies against the receiver, and the right hand's mirror comes into the gun as the box slides in.
  The best so far 1.65 mm at one place of the way (27 before), the palm and the thumb standing off the box: not given.
- **M249's lid** (26 mm): three clean fits, from its own table, the PKP's hand and the M240's new one, each with the hand 4 cm over the lid or the thumb out in the
  air: not given.
- **KH2002's handle** (12 mm): clean only with the hand turned palm up and its fingers spread, nothing like the one it has: not given.
Until one of these is found, the gun keeps the hand it has: nothing gives it the game's own hand in its place.

## What stays
- **Liked by the owner and clean on every glove:** the AK-74M, AKS-74u, AS Val, SG 553, G36C, P90, MP7, PKP box, UMP-45, the AEK-971 and its handle.
- **The shotguns' shells** are past 1.5 mm (the M1014's shell hand on the 870: 6.4, the 870's: 2.4 on the right glove): liked by the owner as they look, not touched.
- **The PKP's lid** (once 4.1 mm in at the little finger): clean at every opening as far as its hand goes along it (9 cm, `lidSlideMost`), 1.2 mm.
- **The fronts judged poor by eye** (the MP7's, the AS Val's) and **the P90's right lever**: clean in millimetres. The MP7's made anew from its own rest puts
  the thumb's tip up past the gun's top: not better, so not given. The other two weren't made anew. All stay off behind their own words.
- **The F2000's base hold** (number 3, the owner's pick): measured, never fitted.
- **The base holds** (`*_base`, off for everyone) are past it on twelve guns; not fitted again.
- **The M240's box has no right hand of its own** (`handmag.cpp`: a box hung off the gun's middle is held as it was taken).

## The table
The deepest in mm, left hand's skins / right hand's, over the three pairs of gloves and both ways.

| hold | before | where, before | after | verdict |
|---|---|---|---|---|
| an94 | 4.94 / 3.55 | dima-L, thumb-2 by the part | 1.21 / 1.31 | fitted again: clean |
| rpk | 7.52 / 7.46 | dima-L, index-k by the part | 1.26 / 1.20 | fitted again: clean |
| aek971 | 1.24 / 1.27 |  |  | clean |
| ak74 | 0.98 / 1.17 |  |  | clean |
| aks74u | 1.23 / 1.28 |  |  | clean |
| asval | 1.31 / 1.06 |  |  | clean |
| g3a3 | 25.68 / 27.06 | marine-R, palm by the gun | 1.29 / 0.90 | fitted again: clean |
| kh2002 | 20.14 / 20.23 | marine-R, thumb-1 by the gun | 1.27 / 1.26 | fitted again: clean |
| m16a4 | 20.29 / 19.71 | dima-L, palm by the part | 1.20 / 1.08 | fitted again: clean |
| m4a1 | 21.30 / 21.00 | dima-L, palm by the part | 1.29 / 1.16 | fitted again: clean |
| mk11 | 18.00 / 17.29 | dima-L, thumb-2 by the gun | 1.19 / 1.18 | fitted again: clean |
| ump45 | 1.30 / 1.26 |  |  | clean |
| scarh | no table of its own |  | 1.22 / 1.26 | fitted again: clean |
| saiga12k | 14.19 / 14.18 | marine-L, index-3 in the gun | 1.21 / 1.14 | fitted again: clean |
| sg553 | 1.32 / 1.27 |  |  | clean |
| g36c | 1.30 / 1.22 |  |  | clean |
| f2000 | 1.28 / 1.09 |  |  | clean |
| p90 | 1.23 / 0.20 |  |  | clean |
| mp7 | 1.12 / 0.79 |  |  | clean |
| m240 | 22.40 / 30.59 | marine-R, palm by the part | 1.31 / - | fitted again: clean |
| m249 | 22.25 / 27.34 | marine-R, thumb-1 by the part |  | stays past it: no clean hand that looks right found yet |
| mp7x | 0.00 / 0.00 |  |  | clean |
| pkp | 1.04 / 1.41 |  |  | clean |
| an94_base | 2.65 / 2.70 | marine-R, thumb-1 by the part |  | off for everyone, not fitted again |
| rpk_base | 6.05 / 5.61 | dima-L, thumb-1 by the part |  | off for everyone, not fitted again |
| aek971_base | 3.87 / 3.10 | dima-L, thumb-2 in the part |  | off for everyone, not fitted again |
| ak74_base | 2.85 / 2.19 | dima-L, palm by the part |  | off for everyone, not fitted again |
| aks74u_base | 4.39 / 5.82 | marine-R, thumb-1 by the part |  | off for everyone, not fitted again |
| asval_base | 3.39 / 3.87 | marine-R, ring-3 by the part |  | off for everyone, not fitted again |
| g3a3_base | 4.52 / 4.87 | marine-R, thumb-3 by the part |  | off for everyone, not fitted again |
| kh2002_base | 6.31 / 6.95 | marine-R, ring-3 by the gun |  | off for everyone, not fitted again |
| m16a4_base | 8.88 / 9.70 | marine-R, little-2 by the part |  | off for everyone, not fitted again |
| m4a1_base | 9.78 / 8.86 | marine-L, ring-3 by the part |  | off for everyone, not fitted again |
| mk11_base | 5.06 / 3.75 | marine-L, index-2 by the part |  | off for everyone, not fitted again |
| ump45_base | 5.99 / 5.35 | dima-L, palm in the part |  | off for everyone, not fitted again |
| saiga12k_base | 5.00 / 2.68 | dima-L, thumb-2 in the part |  | off for everyone, not fitted again |
| f2000_base1 | 1.26 / 1.20 |  |  | clean |
| f2000_base2 | 1.40 / 1.32 |  |  | clean |
| f2000_base3 | 1.17 / 1.08 |  |  | clean |
| an94_lever | 9.40 / - | marine-L, index-3 by the part | 1.18 / - | fitted again: clean |
| an94_lever_under | 14.00 / - | marine-L, thumb-3 in the gun | 1.21 / - | fitted again: clean |
| rpk_lever_over | 3.78 / - | marine-L, middle-3 in the gun | 1.28 / - | fitted again: clean |
| rpk_lever_under | 16.77 / - | dima-L, thumb-2 by the gun | 1.18 / - | fitted again: clean |
| aek971_lever | 1.30 / - |  |  | clean |
| aek971_lever_under | 1.17 / - |  |  | clean |
| ak74_lever | 1.30 / - |  |  | clean |
| ak74_lever_under | 0.87 / - |  |  | clean |
| aks74u_lever | 1.19 / - |  |  | clean |
| aks74u_lever_under | 1.18 / - |  |  | clean |
| asval_lever | 1.15 / - |  |  | clean |
| asval_lever_under | 1.26 / - |  |  | clean |
| g3a3_lever | 13.32 / - | marine-L, middle-1 by the part | 1.23 / - | fitted again: clean |
| kh2002_lever | 12.42 / 12.33 | marine-L, middle-1 by the part |  | stays past it: not fitted again yet |
| m16a4_lever | 4.56 / 4.59 | marine-R, index-3 by the part | 1.28 / 0.55 | fitted again: clean |
| m4a1_lever | 4.56 / 4.59 | marine-R, index-3 by the part | 1.18 / 0.63 | fitted again: clean |
| ump45_lever | 1.28 / - |  |  | clean |
| saiga12k_lever | 7.53 / - | marine-L, ring-1 by the part | 1.24 / - | fitted again: clean |
| saiga12k_lever_under | 11.01 / - | marine-L, thumb-3 by the part | 1.19 / - | fitted again: clean |
| sg553_lever | 1.30 / - |  |  | clean |
| sg553_lever_under | 1.29 / - |  |  | clean |
| g36c_lever | 1.17 / - |  |  | clean |
| f2000_lever | 1.23 / - |  |  | clean |
| f2000_lever_under | 1.00 / - |  |  | clean |
| p90_lever | 1.12 / - |  |  | clean |
| mp7_lever | 0.43 / - |  |  | clean |
| m240_lever_over | 2.92 / - | marine-L, middle-3 by the part | 1.25 / - | fitted again: clean |
| m240_lever_under | 2.06 / - | dima-L, thumb-2 in the gun | 0.85 / - | fitted again: clean |
| mk11_lever | 3.97 / 1.95 | dima-L, index-3 by the part | 1.22 / 0.58 | fitted again: clean |
| m249_lever_over | 8.96 / - | dima-L, little-1 by the gun | 1.18 / - | fitted again: clean |
| m249_lever_under | 4.74 / - | marine-L, thumb-2 by the part | 1.19 / - | fitted again: clean |
| pkp_lever_over | 1.18 / - |  |  | clean |
| pkp_lever_under | 1.30 / - |  |  | clean |
| m1014_bolt_over | 0.53 / - |  |  | clean |
| m1014_bolt_under | 0.38 / - |  |  | clean |
| an94_right | - / 0.00 |  |  | clean |
| an94_right_under | - / 0.41 |  |  | clean |
| rpk_right | - / 0.48 |  |  | clean |
| rpk_right_under | - / 0.97 |  |  | clean |
| aek971_right | - / 0.49 |  |  | clean |
| aek971_right_under | - / 0.78 |  |  | clean |
| ak74_right | - / 0.53 |  |  | clean |
| ak74_right_under | - / 0.99 |  |  | clean |
| aks74u_right | - / 0.42 |  |  | clean |
| aks74u_right_under | - / 0.52 |  |  | clean |
| asval_right | - / 0.15 |  |  | clean |
| asval_right_under | - / 0.48 |  |  | clean |
| g3a3_right | - / 0.00 |  |  | clean |
| g3a3_right_under | - / 0.00 |  |  | clean |
| ump45_right | - / 0.54 |  |  | clean |
| ump45_right_under | - / 0.56 |  |  | clean |
| saiga12k_right | - / 0.59 |  |  | clean |
| saiga12k_right_under | - / 0.29 |  |  | clean |
| sg553_right | - / 0.94 |  |  | clean |
| sg553_right_under | - / 0.00 |  |  | clean |
| g36c_right | - / 0.00 |  |  | clean |
| f2000_right | - / 1.05 |  |  | clean |
| f2000_right_under | - / 0.54 |  |  | clean |
| p90_right | - / 1.29 |  |  | clean |
| mp7_right | - / 0.55 |  |  | clean |
| m240_right | - / 0.30 |  |  | clean |
| m240_right_under | - / 0.50 |  |  | clean |
| m249_right | - / 0.90 |  |  | clean |
| m249_right_under | - / 0.66 |  |  | clean |
| pkp_right | - / 0.49 |  |  | clean |
| pkp_right_under | - / 1.13 |  |  | clean |
| m1014_bolt_right | - / 0.16 |  |  | clean |
| m1014_bolt_right_under | - / 0.38 |  |  | clean |
| m240_lid | 24.35 / 30.30 | dima-R, palm by the gun | 1.26 / 1.19 | fitted again: clean, the hand no further along it than 9 cm |
| m249_lid | 28.84 / 23.36 | dima-L, thumb-1 by the part |  | stays past it: nothing clean that lies on the lid found |
| pkp_lid | 1.19 / 1.03 |  |  | clean |
| ak74_front | 1.18 / 1.30 |  |  | clean |
| aks74u_front | 1.22 / 1.14 |  |  | clean |
| aek971_front | 1.24 / 1.18 |  |  | clean |
| ump45_front | 1.28 / 1.27 |  | 1.21 / 1.29 | fitted again: clean |
| m1014_front | 1.39 / 1.29 |  |  | clean |
| asval_front | 1.30 / 1.09 |  |  | clean |
| f2000_front | 1.39 / 1.12 |  |  | clean |
| sg553_front | 1.28 / 1.46 |  |  | clean |
| g36c_front | 1.30 / 1.21 |  |  | clean |
| p90_front | 1.32 / 1.16 |  |  | clean |
| mp7_front | 1.45 / 1.25 |  |  | clean |
| pkp_front | 1.18 / 1.17 |  | 1.15 / 1.04 | fitted again: clean |
| r870_front | 1.27 / 1.25 |  | 1.09 / 1.30 | fitted again: clean |
| scarh_front | no table of its own |  | 1.20 / 1.20 | fitted again: clean |
| m1014_shell | 1.40 / 0.38 |  |  | clean |
| m1014_shell_on870 | 6.37 / 5.30 | marine-L, thumb-3 by the part |  | stays: liked as it is |
| r870_shell | 1.34 / 2.37 | marine-R, index-3 by the part |  | stays: liked as it is |
