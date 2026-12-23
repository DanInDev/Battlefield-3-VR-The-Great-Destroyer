# Which weapons work in VR (together mode)

What the VR hands do with each multiplayer gun today, from the bench runs (`docs/research/hands-map.md`: 2026-12-18, all 45 drawn and held, and 21 more on 2026-12-23;
2026-12-20, each reload by hand on our server with the server's count checked). The owner's headset checks (`docs/HEADSET-CHECKS.md`) are
still to come for most of them.

- **In the hands:** every gun is drawn in the VR hands. "Its own fit" guns have a hand-made row (grip, palms, weight, magazine). "Learned"
  ones have a row the mod made from the game's own draws: held right, with their own weight and magazine, their grip not yet judged in the headset.
- **Reload:** "by hand" is the real one's actions with the controllers (the old magazine out, a fresh one from the belly pouch, home, the
  charging handle). "Game reload only" is the right A held (with `[together] a_firemode=1`, the default): the game's own reload from the
  pouch, the hands not taking part.
- **Sights:** the lens is drawn for the ACOG, Holographic, Kobra and PKA-S (#45); other optics show the game's flat sight picture. No
  underbarrel or barrel attachment works by hand yet (#78).
- **Gadgets and launchers:** the seven launchers and every kit's gadgets but the M224 mortar (set down, held by neither hand) are held
  (`docs/research/hands-map.md`); the defibrillator's paddles one in each hand. On the bench the medic bag and ammo box are thrown, let go of or
  put back by hand, and the claymore and M15 mine set down from the hand (headset row 108 still to judge them).
- **In game:** a gun whose reload is still the game's, or by hand but not yet tried on a server, says so beside the barrel for 3 s as it's
  drawn ("GAME RELOAD ONLY", "HAND RELOAD UNTRIED"), at most once a minute a gun. `[together] gun_notes=0` turns it off.

<!-- gunstatus table: written by gunstatustest --write from src/gunstatus.h -->
| Gun | Class | In the hands | Reload | Note |
|---|---|---|---|---|
| M1911 | Sidearm | yes, its own fit | by hand | slide and magazine by hand (the first gun tried on a server) |
| M9 | Sidearm | yes, its own fit | by hand | slide and magazine by hand, on the M1911's rig (#115) |
| MP-443 | Sidearm | yes, its own fit | by hand | slide and magazine by hand, on the M1911's rig (#115) |
| Glock 18 | Sidearm | yes, its own fit | by hand | slide and magazine by hand, on the M1911's rig (#115) |
| .44 Magnum | Sidearm | yes, its own fit | by hand | its cylinder by hand: latch, crane, ejector, speedloader (taurus44rows.h, cylinder.h; the server's counts 2026-12-20) |
| UMP-45 | PDW | yes, its own fit | by hand |  |
| MP7 | PDW | yes, its own fit | by hand | its magazine by its base out of the grip, the T handle (#117, 2026-12-22; weapon.txt mp7 1) |
| P90 | PDW | yes, its own fit | by hand |  |
| AS Val | PDW | yes, its own fit | by hand |  |
| PP-2000 | PDW | yes, its own fit | by hand | its plain magazine only (pp2000rows.h); by hand on our server 2026-12-23 |
| PDW-R | PDW | yes, its own fit | by hand | its plain magazine only (pdwrrows.h); by hand on our server 2026-12-23 |
| AKS-74u | Carbine | yes, its own fit | by hand |  |
| M4A1 | Carbine | yes, its own fit | by hand |  |
| SCAR-H | Carbine | yes, its own fit | by hand |  |
| G36C | Carbine | yes, its own fit | by hand |  |
| SG 553 | Carbine | yes, its own fit | by hand |  |
| ACW-R (ACR) | Carbine | yes, its own fit | by hand | its own row (acrrows.h, 2026-12-20); by hand on our server 2026-12-22 |
| AK-74M | Assault rifle | yes, its own fit | by hand |  |
| AN-94 | Assault rifle | yes, its own fit | by hand |  |
| AEK-971 | Assault rifle | yes, its own fit | by hand |  |
| KH2002 | Assault rifle | yes, its own fit | by hand |  |
| G3A3 | Assault rifle | yes, its own fit | by hand |  |
| M16A4 | Assault rifle | yes, its own fit | by hand |  |
| F2000 | Assault rifle | yes, its own fit | by hand |  |
| A-91 | Assault rifle | yes, its own fit | by hand | a bullpup, rocked in 4.5 degrees (a91rows.h); by hand on our server 2026-12-22 |
| L85A2 | Assault rifle | yes, its own fit | by hand | a bullpup (l85a2rows.h); by hand on our server 2026-12-22 |
| M416 | Assault rifle | yes, its own fit | by hand | the campaign's own rifle: its magazine by the campaign's pouch path (#116) |
| RPK-74M | LMG | yes, its own fit | by hand |  |
| M240B | LMG | yes, its own fit | by hand (the belt) |  |
| M249 | LMG | yes, its own fit | by hand (the belt) |  |
| PKP | LMG | yes, its own fit | by hand (the belt) |  |
| Type 88 | LMG | yes, its own fit | by hand (the belt) | its box slid off a rail to its left (type88rows.h); by hand on our server 2026-12-23 |
| M60E4 | LMG | yes, its own fit | by hand (the belt) | a four-piece belt, its box on its left (m60rows.h); by hand on our server 2026-12-22 |
| M27 IAR | LMG | yes, its own fit | by hand | its own row (m27rows.h); by hand on our server 2026-12-22 |
| M1014 | Shotgun | yes, its own fit | by hand | shells one at a time from the belly, each told to the server (#38, 2026-12-22) |
| Saiga 12K | Shotgun | yes, its own fit | by hand |  |
| 870 MCS | Shotgun | yes, its own fit | by hand | the pump by hand, shells one at a time from the belly (#77, 2026-12-23) |
| USAS-12 | Shotgun | yes, its own fit | by hand | its plain magazine only: the extended one is the game's reload (usas12rows.h); by hand on our server 2026-12-23 |
| DAO-12 | Shotgun | yes, its own fit | by hand | shells one by one through its gate, the drum not wound (dao12rows.h); by hand on our server 2026-12-23 |
| Mk11 Mod 0 | Sniper rifle | yes, its own fit | by hand |  |
| M98B | Sniper rifle | yes, its own fit | by hand | straight in, held by its floor plate, its bolt turnbolt's (m98brows.h); by hand on our server 2026-12-23 |
| M39 EMR | Sniper rifle | yes, its own fit | by hand | its magazine on a raked well (m39rows.h); by hand on our server 2026-12-22 |
| SVD | Sniper rifle | yes, its own fit | by hand | rocked in, its bolt held open on the empty one (svdrows.h); by hand on our server 2026-12-22 |
| M40A5 | Sniper rifle | yes, its own fit | by hand | rocked in, held by its floor plate, its bolt turnbolt's (m40a5rows.h); by hand on our server 2026-12-22 |
| SV-98 | Sniper rifle | yes, its own fit | by hand | straight in, held by its floor plate, its bolt turnbolt's (sv98rows.h); by hand on our server 2026-12-22 |
| FAMAS | Assault rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| SCAR-L | Assault rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| AUG A3 | Assault rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| G53 | Carbine | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| QBZ-95B | Carbine | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| MTAR-21 | Carbine | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| PP-19 | PDW | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| M5K | PDW | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| QBB-95 | LMG | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| MG36 | LMG | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| L86A2 | LMG | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| LSAT | LMG | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| MK3A1 | Shotgun | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| SPAS-12 | Shotgun | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| QBU-88 | Sniper rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| SKS | Sniper rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| M417 | Sniper rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| L96 | Sniper rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| JNG-90 | Sniper rifle | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| 93R | Sidearm | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
| MP412 Rex | Sidearm | yes, learned | game reload only (right A held) | held by a shipped row (gunshipped.h, 2026-12-23) |
<!-- /gunstatus table -->

Change a gun in `src/gunstatus.h`, then `build\gunstatustest.exe --write` from the project's folder: the gate fails while this table and the
header differ.
