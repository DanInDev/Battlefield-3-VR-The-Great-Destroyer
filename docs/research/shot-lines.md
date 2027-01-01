# Where each gun's rounds go (two hands, the three rules)

The owner, 2026-12-27: every gun shoots where you point; suppression is only very minor on the shots, and recoil and suppression are each set for the
whole server, what they do and what is seen. What does each, the same code for every gun, no gun with a rule of its own:

| Rule | What does it | Server setting (RCON, the launcher's Host page, Game rules) | Default |
| --- | --- | --- | --- |
| 1. Shoots where you point | the game's own recoil and hip scatter taken out of the VR player's guns: `Client/gunfeel.lua` (the data), `Shared/gunsway.lua` (the server's live copy) | `gamekick`, `spread` 0..1 | 0, 0 |
| 2. Suppression on the shots | `Shared/gunsway.lua`: scatter on top of the gun's own, setting x how suppressed x 1 degree | `suppression` 0..1 | 0.2 |
| 2. Suppression you see | the game's blur drawn by that share (`overlay_partblur.inl`) | `suppressblur` 0..1 | 0 |
| 3. Recoil you see | the kick drawn on the gun (`recoilrun`) | `recoil` 0..3 | 1 |
| 3. Recoil on the shots | how much of that kick turns the aim (`hands.cpp` PublishAim) | `recoilaim` 0..1 | 1 |

## Measured (`tools/gunline.ps1`, simulated headset, our server, 2026-12-27)

- **Whose rounds count:** the player's own client's. A bot 8 m off, about 9 rounds: 3 and 9 hits with both sides straight, 9 and 10 with the server's copy
  thrown 25 degrees wide, 1 and 1 with the client's. The server's copy scatters 1 to 5 degrees by itself; it doesn't matter to hits.
- **Read the holes.** A round's own transform keeps the barrel's line and never shows its scatter: checks before this one that read it (`flew`) saw recoil
  only, and said "0.0" of a gun that scattered.
- **The check sees scatter:** the M16A4 with 3 degrees forced 2.6 up / 1.6 to the side, the game's hip spread 2.9 / 2.4, neither 0.5 / 0.2.
- **Recoil on the shots:** kick x3, M16A4: 5.7 degrees of climb at `recoilaim 1`, 0.5 at 0.
- **Suppression** was switched on by hand (`bfvr.sync swaytest x 1`) for the table.
- **Under real fire it's rare, and not understood.** Four fights with hard bots on our server, one bot at a time put 15, 40 or 60 m off, about five minutes of
  fire: the game's event `Player:SuppressedEnemy` named the player hundreds of times a fight, yet the live factor the rule reads left 0 in one fight only
  (once at its full, seen as a peak, no time measured). The game's data (`swaytest`, `G.Mark`): suppressed past 0.4 till 0.3, fades 0.5, within 1.5 m,
  after 2 s; the mark lowered to 0.02 for a test changed nothing. So the event isn't "is suppressed now". What makes the factor rise was
  read on 2027-01-01 ([suppression.md](suppression.md)): several close misses of automatic fire in quick succession, or one or two of a bolt rifle's; why 0.02 changed
  nothing is still open. Till then the scatter is proven with the level forced, and the partial blur (`suppressblur` between 0 and 1) has never been seen drawn:
  headset row 225.
- **The marksman rifles** got none of the 0.2 at first (0.01 degrees): the game takes a tick's recovery off the angle before the round draws from it. That much
  is put on top now (`fades` in `gunsway.lua`): 0.1 to 0.5.
- **A window in front of the game** stops the trigger: `gunline.ps1` says STOPPED. `-` as a value never reaches the server through the bench's `rcon`: use `x`.

The mod's drawn kick was 0 for the table. *Off the point*: the middle of the string from the middle one of all guns, degrees right / up. *Group*: the hole furthest from
the string's first, up or to the side, degrees; a shotgun's is its pattern. A bolt gun fires one round a run (five runs, each on the point; one M98B
round went 7.8 degrees high the first time and never again, cause not known).

| Gun | Class | Rounds | Off the point | Group | Group fully suppressed at 0.2 |
| --- | --- | --- | --- | --- | --- |
| UMP-45 | PDW | 10 | +0.2 / -0.1 | 0.71 | 1.11 |
| MP7 | PDW | 11 | +0.1 / +0.2 | 0.60 | 1.57 |
| P90 | PDW | 11 | +0.1 / -0.1 | 0.54 | 1.46 |
| PP-2000 | PDW | 13 | +0.2 / -0.1 | 0.85 | 1.48 |
| PDW-R | PDW | 10 | +0.1 / +0.1 | 0.80 | 1.04 |
| AS Val | PDW | 11 | +0.0 / -0.1 | 0.42 | 0.98 |
| AKS-74u | Carbine | 9 | +0.2 / +0.2 | 0.75 | 1.30 |
| M4A1 | Carbine | 10 | -0.1 / +0.0 | 0.69 | 1.40 |
| SCAR-H | Carbine | 9 | +0.2 / +0.2 | 0.66 | 33.33 (a bot's round among them) |
| G36C | Carbine | 10 | +0.0 / +0.0 | 0.59 | 1.16 |
| SG 553 | Carbine | 9 | +0.1 / +0.0 | 0.80 | 0.92 |
| ACR (ACW-R) | Carbine | 10 | +0.1 / +0.5 | 0.50 | 1.39 |
| M416 | Assault rifle | 10 | +0.0 / +0.0 | 0.56 | 1.08 |
| AK-74M | Assault rifle | 7 | +0.0 / +0.1 | 0.38 | 0.92 |
| AN-94 | Assault rifle | 6 | +0.0 / +0.0 | 0.19 | 0.69 |
| AEK-971 | Assault rifle | 11 | -0.1 / +0.3 | 0.72 | 1.25 |
| KH2002 | Assault rifle | 9 | +0.1 / +0.1 | 0.25 | 0.95 |
| G3A3 | Assault rifle | 6 | -0.1 / +0.0 | 0.26 | 0.94 |
| F2000 | Assault rifle | 11 | +0.1 / +0.2 | 0.82 | 1.09 |
| M16A4 | Assault rifle | 9 | +0.0 / +0.1 | 0.30 | 1.08 |
| A-91 | Assault rifle | 10 | +0.2 / +0.0 | 0.62 | 1.44 |
| L85A2 | Assault rifle | 8 | +0.1 / +0.2 | 0.41 | 0.79 |
| RPK-74M | LMG | 10 | -0.1 / +0.0 | 0.60 | 0.74 |
| M240B | LMG | 9 | -0.1 / +0.1 | 0.62 | 1.37 |
| M249 | LMG | 9 | +0.0 / +0.1 | 0.63 | 1.10 |
| PKP | LMG | 10 | +0.1 / -0.2 | 0.92 | 1.27 |
| Type 88 | LMG | 9 | -0.2 / +0.1 | 0.92 | 1.43 |
| M60E4 | LMG | 6 | +0.2 / -0.2 | 0.77 | 1.04 |
| M27 IAR | LMG | 9 | +0.0 / +0.1 | 0.53 | 1.40 |
| 870 MCS | Shotgun | 14 | -0.4 / -0.4 | 2.69 | 3.18 |
| M1014 | Shotgun | 12 | -0.7 / -0.1 | 3.35 | 3.31 |
| Saiga 12K | Shotgun | 11 | -0.5 / +0.4 | 3.66 | 2.30 |
| USAS-12 | Shotgun | 10 | -0.7 / +0.2 | 1.98 | 4.74 |
| DAO-12 | Shotgun | 13 | -0.9 / +0.3 | 3.52 | 2.69 |
| Mk11 Mod 0 | Sniper rifle | 3 | +0.0 / +0.1 | 0.01 | 0.22 |
| M39 EMR | Sniper rifle | 3 | +0.0 / +0.1 | 0.01 | 0.19 |
| SVD | Sniper rifle | 3 | +0.2 / +0.1 | 0.01 | 0.20 |
| M40A5 | Sniper rifle | 1 | +0.1 / +0.0 | one round | one round |
| M98B | Sniper rifle | 1 | +0.0 / +0.1 | one round | one round |
| SV-98 | Sniper rifle | 1 | +0.1 / +0.0 | one round | one round |
| FAMAS | Assault rifle | 11 | -0.1 / +0.2 | 0.59 | 0.96 |
| G53 | Carbine | 8 | +0.0 / +0.0 | 0.85 | 1.56 |
| L96 | Sniper rifle | 1 | +0.1 / +0.1 | one round | one round |
| MG36 | LMG | 10 | +0.0 / +0.0 | 0.73 | 1.33 |
| PP-19 | PDW | 11 | +0.2 / +0.0 | 0.62 | 1.36 |
| QBB-95 | LMG | 9 | +0.0 / +0.1 | 0.70 | 1.17 |
| QBU-88 | Sniper rifle | 3 | +0.1 / +0.1 | 0.02 | 0.30 |
| QBZ-95B | Carbine | 8 | +0.1 / -0.1 | 0.39 | 0.80 |
| MK3A1 | Shotgun | 13 | +0.0 / +0.0 | 1.82 | 3.26 |
| M417 | Sniper rifle | 3 | +0.0 / +0.1 | 0.04 | 0.27 |
| JNG-90 | Sniper rifle | 1 | +0.0 / +0.1 | one round | one round |
| L86A2 | LMG | 10 | +0.1 / +0.2 | 0.60 | 1.45 |
| LSAT | LMG | 10 | +0.1 / +0.1 | 0.55 | 0.98 |
| M5K | PDW | 12 | +0.1 / +0.0 | 1.10 | 1.67 |
| MTAR-21 | Carbine | 11 | +0.0 / +0.1 | 1.05 | 1.35 |
| SPAS-12 | Shotgun | 15 | -0.3 / +0.0 | 1.53 | 3.17 |
| AUG A3 | Assault rifle | 8 | +0.1 / +0.1 | 0.32 | 0.96 |
| SCAR-L | Assault rifle | 9 | +0.1 / +0.0 | 0.46 | 0.95 |
| SKS | Sniper rifle | 3 | +0.0 / +0.0 | 0.16 | 1.21 (a bot's round among them) |
