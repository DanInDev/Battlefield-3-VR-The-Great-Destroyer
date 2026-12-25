# Multiplayer loadouts: what a player can hold, and which of it the mod knows

Issue #28. Taken on the together bench 2026-12-02 (overnight run), build of `vu/main` `59ca0fc` (the DLL is `ab12716`'s),
our server on MP_Subway TDM with peaceful bots, no headset. The lists come from the deploy screen's CUSTOMIZE tab **before
spawning**: each kit's LOADOUT page (primary, sidearm, gadget 1, gadget 2, specialization) and its ACCESSORIES page (optic,
underbarrel, barrel), every list stepped through with its › arrow until it wrapped (`tools\together-bench.ps1 click` and
`shot`, the strips stacked into one picture per list; pictures outside the repository). Every list was put back on the
kit's default afterwards. The draws come from deploying guns with `weapon.txt fpbatchlog 1` (US arms unless said).

How the menus work (16:9, 1920x1080 window; fractions for `click`): CUSTOMIZE tab 0.467 0.285; a kit's LOADOUT 0.419 and
0.349 / 0.431 / 0.514 / 0.596 (Assault / Engineer / Support / Recon); on LOADOUT the › arrows at 0.508 and 0.378 (primary),
0.454 (sidearm), 0.513 (gadget 1), 0.572 (gadget 2), 0.631 (specialization), the ‹ arrows at 0.280; ACCESSORIES 0.452 0.406,
whose › arrows are 0.508 0.454 / 0.513 / 0.572 (optic / underbarrel / barrel); BACK 0.4875 0.3176. The DEPLOY tab 0.310
0.285; the kit icons 0.286 / 0.314 / 0.342 / 0.369 at 0.669. A plain click on a slot opens nothing: the arrows are the only
way through a list. VU unlocks everything at rank 0.

## What this means

1. **Every multiplayer gun that has a campaign row draws with the campaign's keys.** 16 checked by deploying them: M416
   (the rifle's own passes, `W`), M16A3/M16A4 (one blueprint), AEK-971, AN-94, G3A3, KH2002, AK-74M, M1014, Saiga 12K,
   UMP-45, AKS-74u, M4A1, M249, PKP, M240B, MK11. Their bodies and depth passes are tagged `G`; the Saiga's magazine and the M249's belt
   match their rows too. So for these guns the gap is not recognition: it is #29 (no draw passes the player's own palette)
   and #30 (slots unread).
2. **Most guns have no row: 43 of the 61 primaries and all 18 sidearms.** Rows exist for 18 primaries (the list above, the
   M16A3 and M16A4 counted apart, plus the RPK-74M not deployed here): 8 of 13 assault rifles, 2 of 11 carbines, 4 of 11
   LMGs, 1 of 11 sniper rifles, 2 of 7 shotguns, 1 of 8 PDWs, and **no pistol at all** (18 sidearms; the campaign's train M9 is drawn through
   the bare-arms tables of two campaign levels, not a row).
3. **Optics: 8 of 12 have a row.** The campaign's sight rows cover the ACOG, EoTech (Holographic), Kobra, PKS-07, PK-A,
   PK-AS (the menu's PKA-S), PSO-1 and the rifle scope. Seen on the bench and matching: ACOG, EoTech, Kobra, PKS-07, PK-AS
   (on the M240B). **No row** (then; all have one since 2026-12-24): Reflex (RX01), M145, IRNV, Ballistic 12x. Not deployed then: PSO-1, PK-A, the rifle scope (6x on
   rifles, 8x on sniper rifles: maybe two models).
4. **Every rail, barrel and underbarrel part is unknown** except the M416's own: foregrip, bipods, suppressors, flash
   suppressor, heavy barrel, laser, light, sight and side rails, the KH2002's front grip, the M1014's tube extension.
   ~~Without a row a part is drawn where the game holds its gun (it floats when the gun moves to the hand).~~ **Out of date (#47, bench
   2026-12-22, `gunpartlog`):** on a gun with a held row (`kHeldKinds`) in the hand, every draw of the player's own palette rides its body
   whether it has a row or not (skin.cpp DrawHeldPart moves the whole palette by the body's move): on the L85A2 `2178`, `282`, `714`, the
   ACOG, and on the M16A4 its foregrip `1350/17325` and bipod `2952/…` all logged "moved with the held gun's body". Only the M416 (the
   rifle's own path, DrawGun) left its unrowed parts floating (its suppressor `282/…`, `2178/…`); they now take its body's move
   (`skin_partlog.inl` RideRiflePart) and are hidden with it when it's put away. Still floating: a part of a gun with no held row, and an
   M416 part while the M416 lies or flies.
   **Pictured 2026-12-25 (sim headset):** on the M16A4 all 12 optics, the suppressor, flash suppressor, foregrip and folded bipod; the KH2002's front grip;
   the M1014's longer tube (7 rounds). The foregrip's own hold comes from the game's hands: the left palm rests at (0.041 -0.048 0.664), without it
   (0.014 -0.041 0.636), taken a second after the gun is drawn, 4 s after a part is changed on a gun already in hand.
5. **A key collision:** the laser's target pointer draws `12/0`, the M416 ACOG's reticle key, and the probe tags it `P`
   (seen on the UMP-45, PKP, MK11, M40A5). A `48/0` (the PK-A's glass key) came with the AEK-971's M145, and an `18/0`
   (a Kobra part's key) with the AEK-971 (M145) and the G36C (EoTech), not with the M416's EoTech: whose part it is isn't
   known. A row matched by key alone can be taken by another gun's part. **Fixed (#46):** a part placed like the ACOG's body
   (`12/0` and the rest) is the row's only while `9273/12` was drawn in the last 2 frames (2, as a held sight's parts already
   were, not the same frame: a part comes in a later pass, and a frame's draws run on several threads); `48/0` and `18/0` are
   held-sight parts, already gated so. Bench: the G17C's `12/0` untagged, the M16A4's ACOG still `9273/12 P`. **Left:** a gun
   with an ACOG *and* a laser draws two `12/0` (the reticle and the dot), and both are still taken as the reticle while the
   ACOG is drawn: telling them apart needs their own buffers or bones, not the key (no multiplayer gun was seen with both on
   the bench).
6. **The Support defaults carry the Extended Mag:** the M249 and M240B hold a 200-round belt in multiplayer
   (`200/400 holds 100` from the server's own count), the campaign's 100. #37 (open bolt) must not assume 100.
7. **Team names differ only for gadgets.** The guns are the same on both sides; the SMAW is the RPG-7V2 on RU and the
   Stinger the SA-18 Igla. The M320 keeps its name. RU arms (`arms1p_rus`) have no row (#33).
8. **Gadgets: 20 kinds (a team's two names counted once, the M320's and M26's ammo kinds as one gun each), none with a control or a hand mechanic in together mode** (#41, #39). Specializations (7 squad
   perks) are not held.
9. The menu's names are not the server's: the menu's **M16A3** is the blueprint `Weapons/M16A4/M16A4` (the M16A4 row),
   and the M16A4 is a second entry with the same mesh. Match on the blueprint or the mesh, never the menu text.

## The kits' defaults

| Kit | Primary (optic, underbarrel, barrel) | Sidearm | Gadget 1 | Gadget 2 | Specialization |
| --- | --- | --- | --- | --- | --- |
| Assault | M16A3 (ACOG, Foregrip, Heavy Barrel) | M1911 Tact. | Medic kit | Defibrillator | Squad ammo |
| Engineer | G36C (Holographic, Foregrip, Heavy Barrel) | M1911 Tact. | SMAW (RU: RPG-7V2) | Repair tool | Squad explosives |
| Support | M249 (ACOG, Bipod, Extended Mag) | M1911 Tact. | Ammo box | C4 | Squad ammo |
| Recon | SVD (PKS-07, Bipod, Laser Sight) | G17C | T-UGS | Radio beacon | Squad cover |

## Primaries, and which the mod knows

"Row" is a campaign row in `src/skin.cpp` (`kHeldKinds`, the M416's `kWeaponPasses`); "Bench" is the deploy of 2026-12-02
with its keys as `fpbatchlog 1` tagged them (G a held gun's row, W the M416's passes); "-" not deployed.

### Assault (13 assault rifles)

| Gun | Row | Bench | Default parts on the bench, and their keys |
| --- | --- | --- | --- |
| M16A3 (the M16A4 blueprint) | m16a4 | `18675/18675 G`, `17013/312 G` | ACOG `9273/9594 P`, `9273/12 P`; foregrip `1350/17325` no row; iron sight `798/…`, `2178/…` no row |
| M416 | the rifle (`kWeaponPasses`) | `12768/0 W`, `13080/13080 W`, `312/12768 W` | EoTech `9384/0`, `9384/9534`, `150/9384` (the EoTech row) |
| AEK-971 | aek971 | `21585/0 G`, `21933/21933 G` | M145 `6162/48`, `6162/6210` no row; `48/0`, `18/0`, `30/21585`, `318/21615` untagged; sight rail `4689/…` no row |
| M16A4 | m16a4 | `18675/18675 G`, `17013/312 G` | RX01 reflex `6642/210`, `6642/7020` no row |
| F2000 | no | - | |
| AN-94 | an94 | `16188/0 G`, `16590/16590 G` | Kobra `6492/210`, `6492/6702` (the Kobra row); sight rail no row |
| G3A3 | g3a3 | `23064/0 G`, `23064/23064 G` | ACOG `P`; suppressor `1326/…`, HK rail `1362/…` no row |
| KH2002 | kh2002 | `15237/0 G`, `15549/15549 G` | front grip `702/…`, side rail `714/…` no row |
| AK-74M | ak74 | `21723/0 G`, `22995/22995 G` | ACOG `P`; laser `2940/…`, `12/12`, `66/22929`; rails no row |
| FAMAS, L85A2, SCAR-L, AUG A3 | no | - | |

### Engineer (11 carbines)

| Gun | Row | Bench | Default parts |
| --- | --- | --- | --- |
| G36C | no | `21105/0`, `21525/21525`, `108/21105`, `312/21213` untagged | EoTech (the row); `18/0`, `264/0` |
| AKS-74u | aks74u | `17991/0 G`, `19269/19269 G` | Kobra (the row); sight rail no row |
| M4A1 | m4a1 | `22194/312 G`, `22506/22506 G` | iron sights `7761/…`, suppressor `282/…` no row |
| SG553, G53, QBZ-95B, ACW-R, MTAR-21, SCAR-H, M4, A-91 | no | - | |

### Support (11 light machine guns)

| Gun | Row | Bench | Default parts |
| --- | --- | --- | --- |
| M249 | m249 | `24291/2808 G`, `28086/28086 G`; belt `2808/0`, `987/27099` (its rows) | ACOG `P`; bipod `1824/…` no row; 200-round belt |
| PKP Pecheneg | pkp | `23298/2310 G`, `25608/25608 G`; belt `2310/0` | Kobra (the row); laser `12/0` tagged `P` (the collision), rail no row |
| M240B | m240 | `27588/2364 G`, `29952/29952 G` | PK-AS `7884/60`, `7884/7944` (the row); bipod `1560/…` no row; 200-round belt |
| RPK-74M | rpk | - | |
| M60E4, Type 88 LMG, QBB-95, MG36, L86A2, LSAT, M27 IAR | no | - | |

### Recon (11 sniper rifles)

| Gun | Row | Bench | Default parts |
| --- | --- | --- | --- |
| SVD | no | `17529/0`, `17907/17907`, `66/17529`, `312/17595` untagged | PKS-07 `9084/57`, `9084/9141` (the row); bipod `2952/…`, laser `2940/…`, rails no row |
| MK11 Mod 0 | mk11 | `12456/2214 G`, `14670/14670 G` | iron sights (general back/front sight `3198/…`, `576/…`, `1902/0`) no row; laser `12/0` tagged `P` |
| M40A5 | no | `14127/0`, `16011/16011`, `552/14127` untagged | ACOG `P`; short side rail `540/…`, laser no row |
| QBU-88, L96, M417, JNG-90, SV98, SKS, M98B, M39 EMR | no | - | |

### Every kit (15)

| Gun | Row | Bench |
| --- | --- | --- |
| M1014 | m1014 | `13377/0 G`, `14151/14151 G`; RX01 no row; its tube extension `696/…` no row |
| Saiga 12K | saiga12k | `14970/0 G`, `14970/14970 G`; its magazine `1176/0`, `450/1176`, `1626/1626` (its rows); Kobra (the row) |
| UMP-45 | ump45 | `19314/234 G`, `19638/19638 G`; suppressor `282/…`, laser `2940/…` no row, `12/0` tagged `P` |
| 870MCS, DAO-12, USAS-12, MK3A1, SPAS-12 | no | - |
| PP-2000, PDW-R, P90, MP7, AS VAL, PP-19, M5K | no | - |

The list order is the menu's: each kit's own guns, then the 15, then (Engineer, Support, Recon) a few more of the kit's own
(M4A1, SCAR-H, M4, A-91; M27 IAR; MK11 Mod 0, SV98, SKS, M40A5, M98B, M39 EMR).

## Attachments by class

Each class's list as the ACCESSORIES page cycles it. "Row" is a sight row (`kHeldSights`) or a part row; every part's
"no" holds for every gun but the M416's own (its ACOG and launcher are `kGunPartDraws`).

| Slot | Assault rifles | Carbines | LMGs | Sniper rifles | Shotguns | PDWs |
| --- | --- | --- | --- | --- | --- | --- |
| Optic | the 12 below + iron sights | the same | the same | the same (rifle scope 8x) | the same | iron, Reflex, Holo, M145, ACOG, Kobra, IRNV, PKA-S, PK-A |
| Underbarrel | Foregrip, Bipod, Underslung rail (the M320/M26 as gadget) | Foregrip, Bipod, none | Bipod, Foregrip, none | Bipod, Foregrip, none | Extended Mag, Light, Laser, Flash supp., Suppressor, none | Laser, Light, none |
| Barrel | Heavy Barrel, Light, Suppressor, Laser, Flash supp., none | the same | Extended Mag, Light, Laser, Suppressor, Flash supp., none | Laser, Light, Suppressor, Flash supp., none | 12G Slug, Buckshot, Flechette, Frag | Suppressor, Flash supp., none |

| Optic | Power | Sight row | Bench |
| --- | --- | --- | --- |
| ACOG | 4x | yes (`acog.h`, the M416's) | matches (`9273/9594`, `9273/12`, `72/9285`, `108/9486`) |
| Holographic (EoTech) | 1x | yes | matches (`9384/0`, `9384/9534`, `150/9384`) |
| Kobra | 1x | yes | matches (`6492/210`, `6492/6702`) |
| PKS-07 | 7x | yes | matches (`9084/57`, `9084/9141`) |
| PKA-S (the campaign's "PK-AS") | 1x | yes | matches on the M240B (`7884/60`, `7884/7944`) |
| PK-A | 3.4x | yes | - |
| PSO-1 | 4x | yes | - |
| Rifle Scope | 6x / 8x | yes (the Mk11's, 6.84x) | - |
| Reflex (RX01) | 1x | yes (2026-12-24, together mode) | `6642/210`, `6642/7020`, its glass `210/0` |
| M145 | 3.4x | yes (2026-12-21, #45: 2.95x, FOV 20 on the M16A4) | `6162/48`, `6162/6210`, its glass `48/0` (the PK-A's key too); zoomed `3921/360`, `3921/4761`, its reticle `480/4281`, `150/0`, `210/150` |
| IRNV | 1x | yes (2026-12-24, together mode) | `6441/24`, `6441/6465`, its glass `24/0`; zoomed its dot `60/0` |
| Ballistic | 12x (FOV 5.8) | yes (2026-12-24, together mode; the M98B's row) | the row's |

**The M145's row, 2026-12-21 (#45).** Every number from the game's files or our server, none guessed. Its meshes are
`weapons/accessories/m145/m145_1p_mesh` and `m145_zoom_1p_mesh`, as `gamesounds --mesh` writes them (`build\m145files`). The bench's `dumpown`
writes nothing for its draws, which are stride 32 with no bones.
- **Glass:** `48/0`, a disc of 16 round a middle, flat at z -0.0489, 14.4 mm round (0, 0.0366).
- **Zoom:** on the M16A4, from 48.5 to FOV 20. `glassdump 1` with `zoom 1` gave the view in its bone 0 at (-0.0001 0.0366 -0.2411) and the weapon's projection 7.596.
- **Power:** tan(27.5) / tan(10) = 2.95.
- **Marks:** its tube's edge `480/4281` and its reticle `150/0` (cross and range marks) are multiplied in (blend dest*src), texture coordinates at byte 28, baked by `tools\scopemarks.ps1` (kM145: 630 dark, reach 0.078). Till 2026-12-25 only the edge was baked and the glass showed no reticle.
- **Kick at the eye:** it takes the PK-A's column, its counterpart at the same 3.4x (derived).
- **Shared glass key:** the PK-A's is `48/0` too, and `sightpick.h` tells them apart by the body drawn last. Both were checked on the bench: "the M145 on the M16A4: its lens drawn", "the PK-A on the AK-74M: its lens drawn".
- **Row number:** the M145 is `kHeldSights` row 10. The M416's own ACOG moved from sight number 10 to `skin::kM416AcogSight` (20).

**The Reflex, the IRNV and the ballistic scope, 2026-12-24 (#78).** The weapon run of 2026-12-20 found the Reflex without its dot on any gun, no IRNV
and the ballistic scope refused. All three draw their lens on every gun now, in together mode alone (`src/togethersights.h`; togethersightstest).
- **Reflex:** the dot measured on the G3A3 (`rx01.h`), on every gun.
- **IRNV:** its glass shows the world green and brighter with the Reflex's dot on it, unmagnified. The game zooms the world to FOV 40 on it, as on the irons (the
  weapon alone is drawn at 20). **Not the same:** the game's
  picture also makes warm bodies glow; ours only brightens what's there.
- **Ballistic scope:** its reticle baked by `tools\togethermarks.py` from the game's own zoomed mesh (480 dark, 282 coloured; the eye at (0, 0.0348, -0.2580), FOV 5.8).
- **Every sight's mark lies on the bullets' line** in together mode. Before, a sight without the gun's own fall was off it: a Kobra on the AKS-74u by up to 37 cm at 50 m.
- **The M416** is drawn by the original's rifle path, which knew the ACOG alone: every other sight on it had an empty glass. It takes the same rows now
  (`skin_partlog.inl` `RifleSightOf`).
  Its bullets leave along the line through that sight's glass (`skin_rifleline.inl`). On the irons' line they went under the mark: the Kobra's by 8.7 mm,
  the IRNV's by 6.5, the ballistic scope's by 2.2; its ACOG was on it to 0.2 mm (the bench, 2026-12-24).
- **Seen on the bench** through the glass: the Reflex on the M16A4 and the M416, the IRNV on the same two, the ballistic scope on the SVD. The lens said drawn:
  the Reflex on 9 other guns, the IRNV on 5, the ballistic scope on 5. The AKS-74u and the G36C have no Reflex in the game.

## Sidearms (18, every kit)

The menu's order. **Bench, 2026-12-25 (sim headset, each variant given and held in the right hand; the "Row" column below is of 2026-12-02, every
pistol has one now):** drawn in their places on the held gun: the M1911's suppressor and light (S-Tac both, Tact. the light), the M9's and the MP443's
light and suppressor, the Glock 18's suppressor, the G17C's laser with its beam, the .44's scope (the PK-A: magnified, its red chevron in the glass).
Unlocks: `U_M1911_Lit` (light), `_Tactical` (light and suppressor), `_Silenced`; `U_M9_TacticalLight`, `_Silenced`; `U_MP443_TacticalLight`,
`_Silenced`; `U_Glock18_Silenced`; `Glock17/U_Glock17` with the part `U_Glock17_Laser`; `U_Taurus44_Scoped`. Not pictured: the G17C's suppressor.

| Sidearm | Variants in the menu | Row |
| --- | --- | --- |
| M1911 | plain, Tact., Supp., S-Tac | no |
| M9 | plain, Tact., Supp. | no (the campaign's train M9 is drawn only with that level's bare arms, `barestate.h`, not a row for other arms) |
| G17C | plain, Supp. | no |
| MP443 | plain, Tact., Supp. | no |
| G18 | plain, Supp. | no |
| .44 Magnum | plain, Scoped | no |
| 93R | - | no |
| MP412 Rex | - | no |

## Gadgets (20 kinds)

Per kit (the menu's order; RU's own name after a slash):

| Kit | Gadget 1 | Gadget 2 |
| --- | --- | --- |
| Assault | Medic kit; M320 HE, Buck, Smoke, LVG; M26 Mass, Dart, Frag, Slug; Crossbow, Crossbow Scoped | Defibrillator, none |
| Engineer | SMAW / RPG-7V2, FIM-92 Stinger / SA-18 Igla, FGM-148 Javelin, Crossbow, Crossbow Scoped | Repair tool, M15 AT mine, EOD bot |
| Support | Ammo box | C4, M18 Claymore, M224 Mortar, Crossbow, Crossbow Scoped, none |
| Recon | T-UGS, SOFLAM, MAV, Crossbow, Crossbow Scoped, none | Radio beacon |

Each kind, and what the mod has of it ("row": a held row in `src/skin.cpp`; "control": anything in together mode beyond the
game's slot keys, #41). None is found in together mode today: the slots are unread (#30).

| Gadget | Kits | Row | Control |
| --- | --- | --- | --- |
| SMAW | Engineer (US) | yes (`kLauncherA`, the campaign's) | no |
| RPG-7V2 | Engineer (RU) | no | no |
| FIM-92 Stinger | Engineer (US) | yes (the fim92 row) | no |
| SA-18 Igla | Engineer (RU) | no | no |
| FGM-148 Javelin | Engineer | no | no |
| M320 (HE, Buck, Smoke, LVG) | Assault | no (only the M416's underbarrel M320 of the campaign) | no |
| M26 (Mass, Dart, Frag, Slug) | Assault | no | no |
| Crossbow | all | no | no |
| Crossbow Scoped | all | no | no |
| Medic kit | Assault | no | no |
| Defibrillator | Assault | no | no |
| Repair tool | Engineer | no | no |
| M15 AT mine | Engineer | no | no |
| EOD bot | Engineer | no | no |
| Ammo box | Support | no | no |
| C4 | Support | no | no |
| M18 Claymore | Support | no | no |
| M224 Mortar | Support | no | no |
| T-UGS | Recon | no | no |
| SOFLAM | Recon | no | no |
| MAV | Recon | no | no |
| Radio beacon | Recon | no | no |

(22 lines: the SMAW and RPG-7V2, the Stinger and Igla each one kind.) Grenades (M67) are every kit's, outside these lists.

## The defaults' sidearms and gadgets, drawn (#44)

Each US kit's default deployed, then `together-bench.ps1 key 2`, `3`, `4` with `fpbatchlog 1` (bench of 2026-12-02, after 04:49; the
slot from the client Lua's own report, #30). Tags as the probe gives them (`L` the SMAW's rows, `P` a `kGunPartDraws` key); `-` none.

| Kit, key | Slot and blueprint (client Lua) | Meshes | Keys | Row |
| --- | --- | --- | --- | --- |
| every US kit but Recon, 2 | 1 `Weapons/M1911/M1911` | `m1911_1p_Mesh`, `tactical_light_1p_Mesh`, `flashlightbeam_1p_Mesh` | `9828/0`, `10380/10380`, `84/9828`, `468/9912`; with the light `1161/0`, `1161/1305`, `144/1161`, `120/0` (also seen in some runs: `6/0`, `18/0`, whose part not known: the Glock drew them too) | no |
| Recon, 2 (the menu's "G17C") | 1 `Weapons/Glock18/Glock18` | `glock18_1p_Mesh`, `pistol_laser_1p_Mesh`, `laserbeam_1p_Mesh` | `9144/0`, `9180/9180`, `36/9144`; laser `1158/0`, `1158/1302`, `144/1158`, `12/12`, `12/0` tagged `P` (#46's collision); also `6/0`, `18/0` | no |
| Assault, 3 | 4 `Weapons/Gadgets/Medicbag/MedicBag` (#50: put in the hands by `bfvr.sync give <me> Weapons/Gadgets/Medicbag/U_Medkit 4`; the key from the rifle brought it up for 0.7 s on #44's bench, nothing on #50's) | `medicbag_1p_Mesh` | `10155/0`, `10155/10155` | no |
| Assault, 4 | 5 `Weapons/Gadgets/Defibrillator/Defibrillator` | `defibrillator_1p_Mesh` | `5664/0`, `5664/5664` | no |
| Engineer, 3 | 2 `Weapons/SMAW/SMAW` | `smaw_1p_Mesh` | `3414/0 L`, `18222/3414 L`, `120/21636 L`, `21756/21756 L` | **yes**: the campaign's SMAW rows, all four |
| Engineer, 4 | 5 `Weapons/Gadgets/Repairtool/Repairtool` | `repairtool_1p_Mesh` | `3636/0`, `3636/3636` | no |
| Support, 3 | 4 `Weapons/Gadgets/Ammobag/Ammobag` (#50: `give <me> Weapons/Gadgets/Ammobag/U_Ammobag 4`) | `ammobag_1p_Mesh` | `18420/18420`, and its `N/0` draw in three parts: `10185/0` (twice a frame), `4458/10185`, `3777/14643` (10185 + 4458 + 3777 = 18420) | no |
| Support, 4 | 5 `Weapons/Gadgets/C4/C4` | `c4_1p_Mesh` | `7239/0`, `8070/7239`, `15309/15309` | no |
| Recon, 3 | 2 `Weapons/Gadgets/T-UGS/T-UGS` (#50: `give <me> Weapons/Gadgets/T-UGS/U_UGS 2`) | `t-ugs_1p_Mesh`; also a batch of the world's view (FOV -1, kind 0) with `t-ugs_vehicle_Mesh`, the sensor as placed in the world | `9126/0`, `9126/9126` | no |
| Recon, 4 | 5 `Weapons/Gadgets/RadioBeacon/Radio_Beacon` | `radio_beacon_1p_Mesh` | `10914/0`, `10914/10914` | no |

So the slots are 0 primary, 1 sidearm, 2 the Engineer's launcher and the Recon's gadget 1, 4 the Assault's and Support's gadget 1, 5 every
gadget 2, 6 the grenade (M67), 7 the knife (the client Lua's slot lines, quoted raw on #44 and #30). The three #44 couldn't record (the medic bag,
the ammo box, the T-UGS) were recorded by #50 (bench of 2026-12-14, MP_Subway): each put in the hands by the server (`bfvr.sync give`, unlock
paths above) with `fpbatchlog 30` (30 kinds of batch a second, not 12). The keys are by the probe's "draws after an upload whose camera
another kind of batch had too", the same pattern as the defibrillator's and the repair tool's: the gadget's own `N/N` and `N/0`; the `A`
keys in the same lines are the arms'. Key 3 from the rifle brought nothing up on #50's bench: `give` is the dependable way.

## The optics' draws (#45, bench of 2026-12-14)

Each fitted by the server (`bfvr.sync give Morsien <gun unlock> 0 <optic unlock>`; `bfvr.sync unlocks <path> ...` says which unlock paths
exist), `fpbatchlog 30`, the keys new against the same gun with no optic. Unlock paths: `Weapons/<gun>/U_<gun>_<name>`, the names (any case)
`RX01`, `M145`, `IRNV`, `PKA`, `Rifle_Scope`, `Acog`, `EOTech`, `Kobra` (M16A4) and `PSO-1`, `PKS-07`, `Ballistic_Scope` (SVD, M40A5).
Glass `g/0`, body `N/g`, depth `N/(g+N)` as the known rows have them.

| Optic | Mesh | Keys | Row |
| --- | --- | --- | --- |
| Reflex (RX01) | `rx_01_1p_Mesh` | `210/0`, `6642/210`, `6642/7020`; a part `168/6852` (between body and depth) | yes: the campaign's RX01 (`src/rx01.h`, the same four keys; `168/6852` its ring), its lens only on a gun whose dot is measured (the G3A3) |
| M145 | `m145_1p_Mesh` | `48/0`, `6162/48`, `6162/6210` | no (`48/0` is also the PK-A's glass key) |
| IRNV | `irnv_1p_Mesh` | `24/0`, `6441/24`, `6441/6465` | no |
| Ballistic 12x (SVD) | `ballistic_scope_1p_Mesh` | `10077/0` (body first), `84/10077`, `10077/10161` | yes: the M98B's ballistic scope (`m98brows.h`, the same keys), held only on the M98B (`onlyOn`) and its lens refused till its zoomed eye is measured |
| PK-A | `pka_1p_Mesh` | `48/0`, `3723/48`, `3723/3771` | yes, the keys match |
| PSO-1 (SVD) | `pso-1_1p_Mesh` | `72/0`, `10599/72`, `10599/10671` | yes, the keys match |
| Rifle scope (M16A4 and SVD: one model) | `rifle_scope_1p_Mesh` | `156/0`, `12642/156`, `12642/12798` | yes, the keys match |

With an optic fitted the gun also draws its mount: the M16A4 `m16_sight_1p_Mesh` (`798/0`, `798/798`), the SVD `sightrail_1p_Mesh`
(`4689/0`, `4689/4689`). Checked against the rows 2026-12-20: the Reflex and the Ballistic 12x are the campaign's own meshes with rows already (RX01,
the M98B's scope), each kept to the guns it was measured on; the M145 and the IRNV have none, and need their eyepiece, radius, zoomed FOV and marks
measured (the owner, 2026-12-14: not a priority now).

### Each gun with each optic (the weapon run, #96, 2026-12-20)

`tools\weaponrun.ps1 -FitSuffix _<optic>` on the plain bench (`standin 1`, `benchhands 1`): every gun given with its own unlock of that optic, the Sight
column read from the mod's `Scope:` line (said once a launch for each sight and gun). "lens": the mod draws its lens; "refused": its row is there but
a number on that gun isn't measured (the reason in the line); "silent": no `Scope:` line; "no unlock": the gun has no such unlock (it's given bare).

| Optic | lens | refused | silent | no unlock |
| --- | --- | --- | --- | --- |
| RX01 | 0 | 26 (every gun: its zoomed eye not measured; the G3A3's measured but not yet filmed) | 7 | 12 |
| ACOG | 30 | 0 | 9 | 6 |
| EoTech | 29 | 0 | 10 (the M16A4 among them, see below) | 6 |
| Kobra | 30 | 0 | 9 | 6 |
| PK-A | 31 (the .44 Magnum too) | 0 | 9 | 5 |
| Rifle scope | 24 | 0 | 8 | 13 |
| M145, IRNV | 0 | 0 | 39 (no row) | 6 |

The silent guns besides the M145's and IRNV's: those the hands have no row for (PP-2000, PDW-R, Type 88, M60E4, USAS-12, DAO-12, M40A5,
SV-98: the held-gun sight table runs only for a held row) and the M416, the campaign's own rifle, which skin.cpp draws by the original's rifle
path with its own ACOG, never through that table. **Open: the M16A4's EoTech** has no lens (rechecked alone, the M4A1's EoTech beside it drew
one): its three draws are there with it held (`9384/0`, `9384/9534`, `150/9384`, `fpbatchlog 30`), its ACOG, Kobra, PK-A and rifle scope draw
their lens, and nothing in the code singles it out. Not looked into further.

### Each gun with each part (the attachment run, #78, 2026-12-23 and 24)

`tools\partrun.ps1` on the sim bench: each gun given bare, then with one part, `gunpartlog` naming every draw of the held gun and whether it rides the gun
in the hand. **Nothing floats: 328 pairs on 64 guns draw their part on the gun.** (The MP412 Rex has no unlock
by these names; the 93R's laser named no draw, nor did the .44's suppressor.) The number is the part's largest draw. "None of its own": the gun draws
the same with it (every heavy barrel, every straight-pull bolt and most extended magazines). "None seen": no new part was named, and the gun
bare named none either. An empty place: the gun has no such unlock.

| Gun | Foregrip | Bipod | Heavy barrel | Suppressor | Flash suppressor | Light | Laser | Extended magazine | Straight pull |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M9 |  |  |  | `1134/0` |  | `1161/0` | `1158/0` |  |  |
| M1911 |  |  |  | `1134/0` |  |  |  |  |  |
| MP-443 |  |  |  | `1134/0` |  | `1161/0` |  |  |  |
| Glock 18 |  |  |  | `1134/0` |  |  |  |  |  |
| .44 Magnum |  |  |  | none of its own |  |  |  |  |  |
| UMP-45 |  |  |  | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| MP7 |  |  |  | `468/0` | `2304/0` | `2058/0` | `1158/0` | `816/0` |  |
| P90 |  |  |  | `282/0` | `2304/0` | `1161/0` | `1158/0` |  |  |
| PP-2000 |  |  |  | `870/0` | `2304/0` | `1161/0` | `1158/0` | `870/0` |  |
| PDW-R |  |  |  | `312/0` | `2304/0` | `1161/0` | `1158/0` | `312/0` |  |
| AS Val | none of its own |  |  |  |  | `2058/0` | `1158/0` | none of its own |  |
| AKS-74u | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| M4A1 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| SCAR-H | `2178/0` | `2952/0` | none of its own | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| G36C | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| SG 553 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| ACR | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| M416 | `2178/0` | `2952/0` | none seen | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| AK-74M | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| AN-94 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| AEK-971 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| KH2002 | `702/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| G3A3 | `2178/0` | `2952/0` | none seen | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| F2000 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| M16A4 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| A-91 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| L85A2 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| M240B | `2178/0` | `1560/0` |  | `1326/0` | `2304/2304` | `2058/0` | `2940/0` | none of its own |  |
| M249 | `2178/0` | `1824/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| Type 88 | `2178/0` | `1620/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| M60E4 | `2178/0` | `1212/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| M27 IAR | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| 870 MCS |  |  |  | `1326/0` | `2304/0` | `2058/0` | `1158/0` | `2298/0` |  |
| M1014 |  |  |  | `1326/0` | `2304/0` | `2058/0` | `1158/0` | `696/0` |  |
| Saiga 12K |  |  |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | `1218/0` |  |
| USAS-12 |  |  |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | `840/0` |  |
| DAO-12 |  |  |  | `1326/0` | `2304/0` | `2058/0` | `1158/0` | none seen |  |
| Mk11 Mod 0 | `2178/0` | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| M39 EMR | `2178/0` | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| SVD | `2178/0` | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| M40A5 |  | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  | none of its own |
| M98B |  | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  | none of its own |
| SV-98 |  | `612/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  | none of its own |
| FAMAS | `2178/0` | `1248/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| G53 | `2178/0` |  | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| L96 | `2178/0` | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  | none of its own |
| MG36 | `2178/0` | `2952/0` | none of its own |  | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| PP-19 |  |  |  | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| QBB-95 | `2178/0` | `1968/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| QBZ-95B |  |  | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| MK3A1 |  |  |  | `1326/0` | none of its own | `2058/0` | `2940/0` | none of its own |  |
| M417 | `2178/0` | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| JNG-90 |  | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  | none seen |
| L86A2 | `2178/0` | `1806/0` | none seen | `282/0` | `2304/0` | `2058/0` | `2940/0` | none seen |  |
| LSAT | `2178/0` | `2952/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | none seen |  |
| M5K |  |  |  | `282/0` | `2304/0` | `2058/0` | `1158/0` | `237/0` |  |
| MTAR-21 | `2178/0` |  | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| SPAS-12 |  |  |  | `1326/0` | `2304/0` | `2058/0` | `1158/0` | `936/0` |  |
| AUG A3 | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| SCAR-L | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| SKS | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| RPK-74M | `2178/0` | `2952/0` | none of its own | `282/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |
| QBU-88 | `2178/0` | `3288/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` |  |  |
| 93R |  |  |  |  |  |  | none seen |  |  |
| G17C |  |  |  | `1134/0` |  |  | none of its own |  |  |
| PKP | none of its own | `546/0` |  | `1326/0` | `2304/0` | `2058/0` | `2940/0` | none of its own |  |

- **A gun on its sling reads as floating.** A sling's draws stand where the game holds the gun; the run now takes the gun into the hand first (`Take-Gun`).
- The light's beam and the laser's dot are not draws but the game's spot lights: `aks74u-attachments.md` section 4.

## Pitfalls met on the bench

- **The round ends under you.** On TDM the bots reach the kill limit in about 20 min; the level reloads (a black window for
  ~40 s) and `deploy` fails with "Not deployed after 4 clicks". Wait for the deploy screen and deploy again.
- **`fpbatchlog` tags only `kGunPartDraws`, `kHeldKinds`, `kArmDraws`, the M416 and the launcher.** A sight row
  (`kHeldSights`) or a gun's own part row (the Saiga's magazine, the M249's belt) shows untagged: compare by hand.
- The probe keeps the first 16 kinds of draw a second ("6681 more not kept"): a gun's smaller parts can fall outside them.
- `admin.killPlayer <me>` puts the bench player back on the deploy screen for the next kit (14 s).
- **US Support's slots as the client Lua tells them** (the bench 2026-12-03, #35): 0 M249, 1 M1911, 4 the ammo bag, 5 C4, 6 M67, 7 the knife
  (`XP2_Knife_RazorBlade`). Keys 1-4 reach 0, 1, 4, 5 (`drawtest`). **The ammo bag doesn't stay in the hand when picked by key 3**: the
  client says slot 4 at once, then the weapon before it 0.8 s later, with no key from the mod between (twice, from the M249 and from the M1911);
  the server's status never named it. C4 by key 4 stays. Not known yet whether a bag was dropped (#41, #50).
- The bench soldier died once with nothing pressed (04:44:39, peaceful bots): a `drawtest` after that finds no slots ("this kit carries nothing
  there"); `pick` deploys again.

## The knife's and the M67's draws (#55, bench 2026-12-15)

US Assault on MP_Subway and Seine Crossing; the told slots `7/...|Weapons/M67/M67|Weapons/XP2_Knife_RazorBlade/Knife_RazorBlade|...`: key 6 the
knife (slot 7), key 5 the M67 (slot 6). With `learnguns 1` the learner picked their draws in hand and refused them as too short for a gun; its line
now names the frame bone:

| Item | Draw | Frame bone | Its mesh on that bone |
| --- | --- | --- | --- |
| Knife (XP2 RazorBlade) | 4182 from 1920 | 0 (1198 of 1198 vertices) | 0.027 thick (z), 0.047 wide, y from -0.260 to 0.085 |
| M67 | 7065 from 0 (and 7065 from 7065, stride 16, a second draw of the same indices: drawscan 2026-12-16, left out with it while it is in a VR hand) | 0 (1630 of 2013) | z -0.034 to 0.034, y -0.039 to 0.065 |

Both are kept from the game's own draw (the mod draws it instead, with the game's palette: `skin.cpp` KeepItemDraw) and hang on the chest
(`src/itemrows.h`). Only their colour draw is kept (`kept: 4182/1920 colour`). The default knife
(`Weapons/Knife/Knife`) isn't measured yet.

**Corrected 2026-12-21 (#118):** this said no separate depth-pass draw of theirs was seen. There is one: with the knife out the game also draws
**5802 from 6102** (stride 16, depth only: the knife and its tags) and the dog tags **1620 from 0** and **300 from 1620** (stride 48), all with the
player's own palette and stencil 32 (`drawscan`). Only the colour draw was left out, so the depth pass went on cutting a see-through knife out of the
picture where the game holds it. The M67's is 7065 from 7065, the defibrillator's 3636 from 3636. While the mod draws an item itself every such draw is left
out now, by rule and not by a list (`itemrows::LeftOut`, `skin_itemdraws.inl` LeaveItemPart; each said once in the log, `Item: the game's draw ...`), never
an arms' or a known gun's (`FpBatchKind`). A second cause was the switch: free hands slept only 30 frames after the gun's last draw, and till then the
game's whole arm and knife stood at the view. They sleep at once now (`ItemTakesHands`), and the game's own item is left out through the switch
(`itemrows::Hosts`).

**The knife's hold (#119):** `itemgrip 4182 1920` and an idle recording (359 frames) put its rest on the palm within 0.07 mm of the campaign knife's
(`kniferows::kHold`), its fingers `kHoldHand`'s. So it is held as that one is, the fingers closed on its own handle (`src/razorhold.h`, `tools\knifegrip
--razor`, `razorholdtest`): the middle and last segments of every finger within 1.5 mm of the surface. The palm and the fingers' first segments are inside
the handle by about 1 cm in the game's own hold too, out of sight in the fist.

The Assault's gadgets, the same way (hung over the shoulders, `kGadget1`/`kGadget2`, by the kit's gadget slot):

| Gadget | Draw | Frame bone | Note |
| --- | --- | --- | --- |
| Defibrillator (slot 5, key 4) | 5664 from 0 | 0 (732 of 1399 vertices) | z -0.003 to 0.224, y -0.083 to 0.229; kept and hung on the bench |
| Medic bag (slot 4, key 3) | 10155 from 0 (`medicbag_1p_Mesh`, above) | 0 (3883 of 3883) | 0.586 m across. Given by `bfvr.sync give <me> Weapons/Gadgets/Medicbag/U_Medkit 4` it stays in hand, is kept and hangs over the right shoulder. From the kit's key 3 the told slot went to 4 and the game put the weapon before back within ~2 s (perhaps no bag left to carry: not checked) |

**The defibrillator in both hands (#97, bench 2026-12-16).** Its one draw is two rigid pieces with no cable: bone 0 (732 vertices) the right hand's
paddle, bone 1 (667) the left's (the learner's new per-bone lines, `learnguns 1`: `draw 5664 from 0 bone 1: 667 of 1399 vertices ...`). How the
game's hands hold each was measured with weapon.txt `itemgrip 5664` (the gloves' palm bones 1 and 32 and the item's bones in one view,
`palm^-1 bone`), the same to 0.2 mm over four seconds:

```
Item grip: draw 5664 in the game's left hand: bone 1, 0.155 m from its palm; on the palm bone {0.6351f, -0.5345f, 0.5577f, 0.3947f, ...}
Item grip: draw 5664 in the game's right hand: bone 0, 0.096 m from its palm; on the palm bone {0.8535f, 0.3892f, -0.3465f, -0.5075f, ...}
```

Those are `itemrows::kPaddles`: the VR glove carries its paddle by the same place (`PartInHand`), the second paddle's bone put in the kept draw's
palette on its own (`hostrules::PlacePart`). The same two lines measure any other gadget: `learnguns 1` for its bones, `itemgrip <its draw>` for
the hold (the palm bones are the gloves' own draw's, 13755 from 15051).

**The other gadgets measured the same way (bench 2026-12-16, each by `bfvr.sync give`; no rows yet, #97).** "From the palm" is the gadget's nearest
bone's origin, not its surface; one reading each, 7 s after the give.

| Gadget (unlock, slot) | Draw | Bones | From the palm, left / right | Reading |
| --- | --- | --- | --- | --- |
| Medic bag (`Medicbag/U_Medkit`, 4) | 10155/0 | one, rigid | 0.243 / 0.262 m | a hand at each side of the 0.59 m bag |
| Ammo box (`Ammobag/U_Ammobag`, 4) | 10185/0, 4458/10185, 3777/14643 | one, rigid | 0.243 / 0.238 m | a hand at each side; three colour draws to keep, not one |
| Repair tool (`Repairtool/U_Repairtool`, 5) | 3636/0 | one, rigid | 0.378 / 0.072 m | in the right hand alone, 0.40 m long along its y |
| Radio beacon (`RadioBeacon/U_RadioBeacon`, 5) | 10914/0 | frame bone 4 (3999 of 4184), the aerial 1, 2, 3, 5 | 0.133 / 0.166 m | both hands on one body |
| T-UGS (`T-UGS/U_UGS`, 2) | 9126/0 | frame bone 0 (1651 of 3512), legs 1 to 6 | 0.064 / 0.160 m (bone 4) | the left hand on the body |
| C4 (`C4/U_C4`, 5) | 8070/7239 (frame bone 7) and 7239/0 | 8 in the first | not known: 7239/0 read 0.606 / 0.724 m, held by neither | measure again: `itemgrip` reads only draws from 0, so 8070/7239's hold isn't read |

The repair tool has its row since 2026-12-18 (`itemrows::kRepairTool`: the right hand's part only, `kNoPart` for the left), and so have the
medic bag and the ammo box (`kMedicBag`, `kAmmoBox`: each carried by the game's right-hand hold, `itemgrip 10155` / `10185` the same day:
0.262 and 0.238 m from the right palm; the left hand's reading, 0.243 m, was the same for both to 0.1 mm). The ammo box's three colour draws
are kept as one kind (`Row::more`); the game's draw of each is left out only once that one is kept (`gunhost::ReadyDraw`): on the first's word
alone the other two were left out before they were ever kept, and the box in hand lacked its lid and its rounds. On the right palm bone, the repair tool: `{0.4107f, 0.4246f, 0.8069f, -0.5191f, 0.7245f, 0.3854f, -0.5715f, 1.0608f, -0.5536f, 0.8193f, -0.1493f, 0.1702f}`.

## The loadout as VU shows it (bfvr.sync mirror probe, bench 2026-12-16)

- `player.weapons[slot+1]`: each slot's weapon unlock (`Weapons/M16A4/U_M16A4`, `Weapons/M1911/U_M1911_Lit`, `Weapons/Gadgets/Medicbag/U_Medkit`, `Weapons/Gadgets/Defibrillator/U_Defib`, `Weapons/M67/U_M67`, `Weapons/XP2_Knife_RazorBlade/U_Knife_Razor`): the knife's and gadgets' unlocks are not `U_` + the weapon's name.
- `player.weaponUnlocks[slot+1]`: that slot's attachments (the M16A4: `U_M16A4_EOTech`, `U_M16A4_Foregrip`, `U_M16A4_HeavyBarrel`, `Weapons/Common/NoCamo`). A gun given by `bfvr.sync give` with attachments is not in it.
- `SoldierWeapon.unlockAssets` is nil; `weaponModifier` and `data` exist (not read further).

## What an attachment does to the recoil (2026-12-25, #78)

The game keeps it with each gun's sway data (`GunSwayData.modifiers`, one for each attachment; `bfvr.sync gundata <player>` prints them as `mod ...` lines: recoil
size, sideways part, then what it does to the spread). The mod draws the kick itself, so none of it reached a VR player's hands until bfvr-sync 0.2.37, whose
`gunmods.lua` works out the gun in hand's and tells the mod (`/gunmods/<size>/<sideways>`; scenario `gunmods`).

| Attachment | Size of the recoil | Sideways part | Read on |
|---|---|---|---|
| Heavy barrel | 1.15 (KH2002 1.1) | 1 | M4A1, M16A4, KH2002, AEK-971 |
| Suppressor | 0.9 | 1 | the same, M249, UMP-45 |
| Flash suppressor | 0.8 (KH2002, AEK-971 0.75; M249 0.875) | 1 | the same |
| Foregrip | 1 | 0.75 | M4A1, M16A4, KH2002, AEK-971, M249 |
| Bipod, rested | 0.25 (M249 0.1) | 0.5 to 0.67 (M249 0.4) | not used: the mod's own bipod leaves 0.2 of the whole kick on every gun (`src/bipod.h`) |

A foregrip's part counts as far as the support hand holds the gun; in one hand it does nothing. The spread's part needs nothing: the game works that out for each
shot by itself. A gun picked up from the ground counts as bare (its attachments can't be read), but one of
the same kind as the loadout's own counts as that one.

## The bipod by hand (2026-12-24, #78; together mode)

- **What the game does** (recorded, `allrec`): standing it draws every bipod's legs folded, lying down too. It swings them out only lying down **and aiming**
  (a recording lying down without the aim shows them folded). So a bipod never did anything for a gun held in the hands.
- **In the hands**: a free hand's trigger within 9 cm of the legs takes them and swings them; let go of, they snap to the nearer end. With them out and the
  feet on a flat surface (the game's own ray cast), the gun is planted: the hinge stays a leg's length over the feet, the trigger hand alone points it, and a
  fifth of the kick is left (the game's own supported state has 0.2). Raised 5 cm with two hands on it, 10 cm with one, it is lifted off.
- **The rows** (`src/bipodrows.h`): each leg's folded place on the bipod's own bone 0 and its one turn to out. Most guns share one mesh (2952/0: two legs,
  75 to 90 degrees by the gun, feet 19.5 cm under the hinge). Written by `tools/bipodrows.py` from `<gun>_s.bin` (standing), `<gun>_p.bin` (lying down and
  aiming) and the mesh dumps in `build\bipod2`.
- **The odd ones.** The M249, M240B, PKP, Type 88, M60E4 and FAMAS: the draw's bone 0 is a leg itself, so where it stands on the gun is remembered while the
  game has it folded. The AKS-74u's and the M4A1's are always out in the game: folded as the shared mesh's. The SV-98's, QBB-95's and L86A2's
  are always out and share no mesh: their folded places are made (each leg laid along the barrel), not the game's.
- weapon.txt `bipodbyhand 0`: the game's own legs again; `bipodtest 1` and `2`: out and folded with no hand on them (pictures). `tools\scenarios\bipod.txt`.
