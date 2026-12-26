# Comrades (`SP_Paris`) for VR: survey, first checkpoint to the end

**Walked through in the game from the gate to the fade-out on 2026-12-16: section 10** has the route, the times
measured, what a player must do with his own hands, and the faults found. Sections 1 to 8 are the survey it
started from, corrected where the walk or the code says otherwise.

Read-only survey, 2026-11-19, against main `7e99b44`. Nothing was run in the game. Sources: the
public Venice-EBX dump (level files under `Levels/SP_Paris/`, the kit and the enemies' kits under
`Characters/Soldiers/Customizations/`), the mod's source (`src/skin.cpp` `kHeldKinds`,
`kHeldSights`, `kArmDraws`; `README.md`), `docs/research/weapons-catalog.md` (2.6) and the
campaign QTE survey of 2026-11-19. Tags: [data] read in the dump, [mod] read in the mod's code or
notes, [web] walkthroughs as the QTE survey quoted them, [inferred] my own reading, not checked.

You play **Dima** (GRU), with Vladimir and Kiril. The level is all on foot after one car ride:
no vehicle to drive, no mounted gun, no launcher, no ladder. After it the campaign loads
`SP_Tank` (Thunder Run, a tank mission that waits) [data: `Flow.txt:1840`].

## 1. What decides whether it is playable

1. **Dima's arms had no table in the mod** (built 2026-12-03, seen working 2026-12-09: below).
   The level draws `arms1p_rus_mesh`, not the Marines'
   gloves (`kArmDraws` knows the gloves 13755/15051, their depth pass, the bare forearms, the
   sleeves and the body: nothing Russian) [mod]. The README says so to players: "Where you play
   someone else (Dima in Comrades and Kaffarov ...), the arms and guns are still the game's own."
   No gun of this mission is in the player's own hands until that table exists. It was never
   looked at on foot: the only headset time in this level was the opening drive (2026-11-01).
   **2026-12-03:** his seven draws are drawn by the Marines' rows, `dimaarms` on by default
   ([dima-arms.md](../dima-arms.md)). **2026-12-09, seen working in the game** (Comrades' parking
   deck, the main session, nobody in the headset): with the AKS-74u in hand (key 2) the log said
   "Dima's arms: the last 10 s, 10066 of his draws drawn by the Marines' rows (your own hands), 0
   as the game sent them", both eyes' pictures alike (his green sleeves, the player's hands on the
   gun): dima-arms.md section 6's first doubt answered, his keys right. With the AS Val in hand
   the same line said 0 and 10066: a gun with no held row leaves his arms to the game.
2. **The gun in hand at the first checkpoint, the AS Val, was not a held gun**, so Comrades played
   flat (the owner, 2026-12-09: "I can't play Comrades because it's not in VR. It's like a flat.
   It's a 3DOF in terms of my gun and stuff"). **2026-12-09:** its row is built
   ([as-val.md](../as-val.md), `lane-asval-1209`), measured from its own recordings in Comrades
   that morning (its palms, its zoomed eye through its Kobra, its reloads' hands), **off by default**
   (`asval 1` gives it; the default's one place is `asvalrows::kOnByDefault`, false until the owner
   has seen it: as-val.md section 0). Its runbook's steps passed in the game on 2026-12-12 and
   2026-12-16 (as-val.md section 7; its own kick filmed 2026-12-16).
   The second gun of the kit, the AKS-74u with its PK-A, is built.
3. **All 13 guns a player can hold here are held guns in the mod** (AKS-74u, AK-74M, AEK-971,
   M1014, UMP-45, the PKP and the 870 MCS since 2026-11-25, the AS Val since 2026-12-09, the F2000,
   the SG 553, the MP7, the G36C and the P90 since 2026-12-09 on `lane-streetguns-1209`:
   [street-guns.md](../street-guns.md), run in the game on 2026-12-12, each off by default till the
   owner has seen it (its header's `kOnByDefault`; `f2000 1`, `sg553 1`, `mp7 1`, `g36c 1`, `p90 1`
   turn them on). Their sights' rows are all in since 2026-12-16: the RX01's dot on the GIGN's four
   beside the G3A3's, behind `rx01lens 1`, the EoTech's marks at each gun's own size behind
   `eotechline 1`; the ACOG's picture is any held gun's (`kHeldSights`). All but the ACOG filmed on
   these guns on 2026-12-16, four rounds through each (section 7, item 7).
4. **Every prompt and QTE can be answered from the controllers today** (E is Y / left B, Space is
   A, left mouse is the trigger), so none of them stops a player. None is yet done the owner's
   way (reach and hold the grip for prompts; either grip for fights, where a real grip failed on
   2026-11-19 and the fix is not in main).
5. **Three timed moments can kill or fail:** the gas mask (the prompt opens 3.0 s in, death at 5.5),
   the chase (two 15 s legs; the first starts only when the player moves on after the load) and the
   metro fight (three prompts, a miss fails the mission). All three answered by one squeeze of the
   left grip each in the game on 2026-12-16 (section 10).

## 2. The kit and every gun, with the mod's state

Kit `Characters/Soldiers/Customizations/SP_Dima_Sp_06` (spawn template
`Gameplay/Soldiers/SoldierSpawnTemplates/Sp_006HumanSoldierSpawnTemplateData`) [data]:

| Slot | Weapon | Unlock asset | Sight | In the mod |
| --- | --- | --- | --- | --- |
| 0 (in hand) | AS Val | `Weapons/ASVal/U_ASVal` | `U_ASVal_Kobra_SP_Paris` (a Kobra unlock of this level only) | **Held gun since 2026-12-09** (`asval`, 15012; [as-val.md](../as-val.md)), off by default, `asval 1` gives it: the AK block (magazine rocked off its hook by hand, the Afghan flick, the knob on the right, no hold-open), its hands fitted from its own reloads in Dima's arms; its built-in suppressor is its body's mesh (muzzle z 0.905). Its Kobra is `kHeldSights`' Kobra (the same mesh: its glass at this gun's socket on the measured eye's line to 0.4 mm); its own line (`sightlines.h`, measured 2026-12-12: 0.104 up, 0.5849 m) in since 2026-12-16 with `kobraline 1`: its marks the game's size on it (without it 1.38 times too big), not filmed. Run in the game 2026-12-12 and 2026-12-16 |
| 1 | AKS-74u | `Weapons/AKS74u/U_AKS74u` | `U_AKS74u_PKA` (PK-A, 2.95x) | **Held gun** (`aks74u`, 17991), AK reload by hand; PK-A is a `kHeldSights` row with the second renderer's picture. Measured on the train's bare arms; **seen held in Dima's arms on 2026-12-09** (his arms drawn by the Marines' rows, section 1) |
| 6 | M67 | `Weapons/M67/U_M67` | | No grenade by hand yet (G on the keyboard) |
| 7 | Machete | `Weapons/Machete/U_Machete` | | Not by hand; the game draws it itself in the wire cut |

Pickups placed in the level (`WeaponUnlockPickupEntityData`, radius 2.5 m, the game's HOLD [R] =
X held, or the mod's magnet pickup) [data]:

| Where | Weapon | Parts | Ammo | In the mod |
| --- | --- | --- | --- | --- |
| Gas sluice (`GasEventSluice_Logic.txt:1361`) | M1014, slot 0 (alt 1) | lists F2000 EoTech, foregrip and light: cannot fit, so bare [inferred] | as placed | **Held gun** (`m1014`), shells by hand, taken forgivingly at its loading port (`shellcatch`, on by default; not yet run in the game: [r870.md](../r870.md) sections 10.6, 10.7) |
| Upper office (`Upper_Office_Logic.txt:4499`) | AKS-74u, slot 0 (alt 1) | Kobra | 200-400 | **Held gun**; Kobra row built |
| Upper office (`Upper_Office_Logic.txt:4579`) | AK-74M, slot 0 (alt 1) | Kobra + foregrip | 200-300 | **Held gun** (`ak74`); Kobra built, its marks' size on this gun measured (`kobraline 1`, off till filmed; without it 1.36 times too big); the foregrip's hold recorded 2026-12-16, its palm's row not built ([street-guns.md](../street-guns.md) section 11) |

Drops (every kit below has `DisableDeathPickup False`) [data]:

| Who | Where they are | Weapon | Sights and parts | In the mod |
| --- | --- | --- | --- | --- |
| PLR assault (`TERR_assault`, `_NoGasMask`) | garage, offices, trading floor, street | AK-74M | none | **Held gun** |
| same | same | AEK-971 | none | **Held gun** |
| same | same | F2000 | none; EoTech on the unmasked ones | **Held gun since 2026-12-09** (`f2000`, 18720; [street-guns.md](../street-guns.md)), off by default till its runbook passes (`f2000 1` the mod's; `f2000 0` or no line the game's own: street-guns.md section 1.2): its measured palms, its own 1x sight drawn with it (no magnified row), the magazine behind the grip dropped by X or drawn by hand along the game's own way, the handle on the left by either hand (over or under), its recorded kick; run in the game by scripts 2026-12-12, nobody in the headset (street-guns.md section 7; its zoomed eye, in since 2026-12-16, not yet); the EoTech on the unmasked ones drawn by its row, its marks' own size on this gun measured (`eotechline 1`, off till filmed; without it 1.40 times too big) |
| PLR SMG (`TERR_SMG`) | garage, lobby, offices | MP7 | lists an AKS-74u laser: bare [inferred] | **Held gun since 2026-12-09** (`mp7`, 24186; [street-guns.md](../street-guns.md) section 4), off by default till its runbook passes (`mp7 1` the mod's; `mp7 0` or no line the game's own: street-guns.md section 1.2): its measured palms, its irons' dots' line proven offline from the game's own zoomed view, its scatter and bullets, its recorded kick (2026-12-16), its magazine by hand from its own recorded reload (2026-12-12: street-guns.md 4.10); run in the game by scripts 2026-12-12, its reload by hand too (street-guns.md sections 7 and 4.10) |
| same | same | AKS-74u | none | **Held gun** |
| PLR SMG unmasked (`TERR_SMG_NoGasMask`) | street, chase | UMP-45 | none | **Held gun** (`ump45`); worked by hand in Guillotine on 2026-12-03 (its log: the magazine out, a fresh one home, the handle drawn, fired) |
| PLR shotgun (`TERR_SHG`) | offices, street | M1014 | none | **Held gun**, its shells as the sluice's |
| PLR heavy (`TERR_Heavy_Support`) | lower office, street | PKP Pecheneg | none | **Held gun** since 2026-11-25 (`pkp`, `src/pkprows.h`; its belt from the right) |
| Bomb carrier (`TERR_bomber`) | lobby, street | AK-74M | none | never dropped in reach [inferred] |
| PLR rocket men (`Template_TERR_RPG_*`) | barricade, SWAT van | RPG-7 | | never dropped (`DisableDeathPickup`, catalog 1.4) |
| Police (`SP_FR_Policeman_*`) | barricade, bus, police cars | G36C | none | **Held gun since 2026-12-09** (`g36c`, 21105; [street-guns.md](../street-guns.md) section 5), off by default till its runbook passes (`g36c 1` the mod's; `g36c 0` or no line the game's own: street-guns.md section 1.2): its measured palms, its carry handle's irons (their dots drawn with it) and the game's zoomed eye on them (proven offline from its own zoomed view), its recorded kick, its magazine rocked off its hook by hand (no button: the Afghan flick), its folding handle on top swung out to the left and drawn back with the bolt carrier by either hand (no bolt catch); run in the game by scripts 2026-12-12 (street-guns.md section 7) |
| same | same | 870 MCS | none | **Held gun** since 2026-11-25 (`r870`, `src/r870rows.h`; its pump by hand, `pumpbyhand` on by default since 2026-12-03; its shells the game's own reload by default; by hand, in its own hand fitted 2026-12-16, with `shell870 1` ([r870.md](../r870.md) section 11: not yet seen in the game), or in the M1014's pinch with `unfitted 1` (the owner's file), taken as forgivingly as the M1014's either way; its hand on the fore-end fitted clear of it with `pump870 1` (section 12, off by default too)) |
| same | same | P90 or UMP-45 | none | P90 **held gun since 2026-12-09** (`p90`, 16398; [street-guns.md](../street-guns.md) section 6), off by default till its runbook passes (`p90 1` the mod's; `p90 0` or no line the game's own: street-guns.md section 1.2): its measured palms, its irons drawn with it when its kit has them (`NoOptics`: whether the police's does is the runbook's pickup step) and the game's zoomed eye on their dots (proven offline), its recorded kick, its top magazine taken anywhere across its top by either hand and drawn off along the game's own way (the rear lifted, slid back), a fresh one laid on behind its seat going home by itself, its cocking knobs by either hand, each on its own side; run in the game by scripts 2026-12-12 (street-guns.md section 7). UMP-45 held |
| GIGN (`SP_PoliceSWAT_01`) | SWAT van, chase intro | UMP-45 | RX01, EoTech, RX01 + laser | gun held; its RX01's red dot measured 2026-12-16 (`rx01lens 1`, off till filmed: without it its glass is empty); its EoTech's marks' own size too (`eotechline 1`; without it 1.34 times too big); its laser's beam rides the gun, its dot `laserdot`'s (off by default, under the counts below) |
| same | same | P90 | EoTech, RX01, EoTech + laser | gun held (`p90`, street-guns.md section 6); its RX01's dot and its EoTech's marks' own size (without it 1.30 times too big) as the UMP-45's; its laser's dot `laserdot`'s (the same) |
| GIGN rifles (`SP_PoliceSWAT_01_ASR`) | same | G36C | EoTech, RX01, ACOG, + foregrip, ACOG + heavy barrel, laser | gun held (`g36c`, street-guns.md section 5); its RX01's dot and its EoTech's marks' own size (1.16 times too big without it) as the UMP-45's; the ACOG's picture is any held gun's, not yet looked at on it; a foregrip's left hand recorded 2026-12-16, its palm's row not built (street-guns.md section 11); its laser's dot `laserdot`'s (the same) |
| same | same | SG 553 | ACOG, RX01, EoTech, foregrip, heavy barrel, laser + foregrip | **Held gun since 2026-12-09** (`sg553`, 17937; [street-guns.md](../street-guns.md) section 3), off by default till its runbook passes (`sg553 1` the mod's; `sg553 0` or no line the game's own: street-guns.md section 1.2): its measured palms, its recorded kick, its magazine rocked off its hook by hand (no button: the Afghan flick), its bolt release slapped on the left above the back of the well, its knob on the right (its travel the mesh's); its irons drawn only with `NoOptics`, their zoomed eye measured and in since 2026-12-16 (the rounds over the front post's tip); its RX01's dot and its EoTech's marks' own size (1.45 times too big without it) as the UMP-45's, each sight's mark along its rounds' line with no word more; the ACOG's picture is any held gun's, not yet looked at on it; a foregrip's left hand recorded 2026-12-16, its palm's row not built (street-guns.md section 11); run in the game by scripts 2026-12-12 on its old sights' line (street-guns.md section 7); its new line and its zoomed eye, in since 2026-12-16, not yet |

Counts (2026-12-09): built as held guns 13 (AKS-74u, AK-74M, AEK-971, M1014, UMP-45, PKP, 870 MCS, AS Val, F2000, SG 553, MP7, G36C, P90); not built
none. Sights (2026-12-16): the Kobra's, the PK-A's, the EoTech's and the ACOG's rows are on every held gun; the RX01's dot has a row on each of the
four GIGN guns, each measured on the game's zoom ([g3a3-sights.md](../g3a3-sights.md), "The zoomed eye worked out from the game's data").
What waits for a film, each word off with no line: `rx01lens` (the RX01's dots: ten of the GIGN's 26 kits), `eotechline` (the EoTech's marks at each
gun's own size), `kobraline` (the Kobra's, the AS Val's and the AK-74M's). Weapon lights: none. Friends' guns (Vladimir's A-91, Kiril's AS Val) are
never the player's.

Lasers (2026-12-16): only the GIGN's UMP-45, P90, G36C and SG 553 carry one; the carried guns, the
floor guns, both shotguns and every other drop have none. Each of the four has its row for the dot
drawn from the held gun (weapon.txt `laserdot`, off by default; the four beams' starts read in the
game on 2026-12-16, the dot itself not yet run there):
[laser-dot.md](../laser-dot.md) section 16, with the check for Comrades. With `laserdot` off the dot
is the game's, on its own gun in front of the head: it follows the head and the walk, not the beam.

A gun with no row "stays as the game draws it" [mod: `skin.cpp:9139`]: the game's own hold and
reload, no recoil of the mod's, and Dima's arms the game's while it is in hand (section 1). A held
gun is in the player's own hands, Dima's arms drawn by the Marines' rows (seen with the AKS-74u,
2026-12-09).

**No launcher, no mounted gun, no vehicle the player uses** [data: the only vehicle spawns are two
enemy `Wz11_SP_Paris` police helicopters, scripted, one made immortal and destroyed by a sequence;
every car and van is a prop].

## 3. Play order

The level's own start points [data: `Flow.txt:2962-3215`] give the order: Ride, Gate, Parking
Deck, Headlights, Sprinkler Fight, Gas Event, Lower Office, Office Stairs, Upper Office, Atrium,
Trading Floor, Elevator Fight, Lobby, Barricade, Bus, Police Cars, SWAT Van, Traffic Jam /
Vladimir Dies, Chase Intro, Chase, Train Station. Nineteen save points sit along it.

| # | Section (save) | What happens | Input the game takes | Mod's verdict |
| --- | --- | --- | --- | --- |
| 0 | Intro movie | `SP_Paris_Interrogation` video, skippable, then save `Save_IntroStart` | skip | Flat movie as between other missions; not looked at here |
| 1 | **Ride** (`Rail_Schema.txt`) | A three-actor scripted scene in the car through the tunnel to the garage gate, 74 s to the next step; log lines for place and time; the jammer armed in the car | Look only (restriction `A3C961AE`: throttle to roll); everything back at the end (`42D593F9`) | **DONE, the owner's approval 2026-11-01**: head-turned scripted camera, body locked, body per eye. Three weeks of changes since: watch it once again |
| 2 | **Gate** (`ParkingDeckGate_Logic.txt:155`), save `Save_ParkingDeck` | Prompt `ID_H_INT_SP_PARIS_TO_CUT_WIRE`: Interact, **press**, radius 1.0 m, within 120 degrees, **occlusion tested**, one use. Then all input off (`BEC05C3F`), the game forces **stand** and **slot 7** (machete), a 4.63 s cut, the gate pushed open, then forces **slot 0** | E | Works by the Use button (Y / left B). Not yet by reach and held grip (no interaction reader in main). Checks: the 120-degree cone is the game's look direction, which the mod steers; the forced stand against the stick's stance; the forced slots against the holsters' "press the key again" |
| 3 | **Parking deck**: first encounter, the "bunker", headlights, sprinklers (saves `SAVE_FirstParkingDeckEncounterDone`, `SAVE_ParkingDeckPostBunker`, `SAVE_HeadlightsFightDone`) | Firefights among cars. At the bunker two men are unaware until the player fires, throws a grenade (a ThrowGrenade detector, `Parkingdeck_Logic.txt:1739`), walks in, or 30 s pass | play | Plain shooting. The grenade is optional (none by hand in the mod). Full-frame screen dirt in the garage's look (`VE_Paris_ParkingGarage_01`) |
| 4 | **Gas event** (`GasEventSluice_*`) | Prompt `ID_H_INT_SP_PARIS_BREACH_DOOR`: Interact, press, radius 2.0 m, any angle, enabled when the squad is ready; a save; the breach scene (player is an actor); gas. **3.0 s after the breach ends the game awaits QuicktimeInteractDrag (E); at 5.5 s the player is killed** [data: Delay `A182`, Sequence `CA03` KillPlayer at 5499 ms]. On E: the first-person scene of the mask going on (`SP_Paris_Player_Put_On_GasMask`), look only (`76F7B516`). Squad puts masks on | E, then E | Breach: Use button. Mask: QTE verdict **AS IS** (a standalone trigger the grips answer, 2.5 s window); the Use button sends E too. From here to the lobby's exit a **full-frame gas-mask overlay** (`VE_SP_Paris_LensRain_01_GasMaskOn`, shader `Fullscreen_GasMask_WithRain`) |
| 5 | Stairs after the breach (`GasEventSluice_Squad_Logic.txt:783`) | `Sp_Paris_Stairs_Fight`: a man at the railing; the fight prefab starts with the scene, all input off (`A77E63DC`) | E, one press; a miss is **not fatal** (Vladimir does it) [web] | **FIGHT** (the prefab reader in main). M1014 pickup in this area |
| 6 | **Lower office**, office stairs (saves `Save_LowerOffice`, `Lower office`, `Save_NukeRoom`) | Firefights, a PKP gunner | play | Plain shooting, in the mask |
| 7 | **Upper office, atrium** (save `Save_UpperOffice`) | Firefights; the AKS-74u and AK-74M pickups; a squad scene | play | Plain shooting |
| 8 | **Trading floor** (`Trading_Floor_Squad.txt:239`), saves before and `PostTradingFloor` | Prompt `ID_H_INT_SP_PARIS_OPEN_DOOR`: Interact, press, radius 2.0 m, any angle, enabled when the squad is ready; a save; the door-kick scene, look only (`F537D7A2`), then a large firefight (the save comes when all are dead) | E | Use button; scene by the scripted-camera handling |
| 9 | **Corridor, lift** (`CorridorSluice_Squad_Logic.txt`), save `Elevator Fight Save` | Walking in turns all input off (`9675A7E1`); the jammer checked in the player's hands (a scene); then the corridor fight (`SP_Paris_Gas_Mask_Fight`), the fight prefab | E, one press; a miss is **not fatal** [web] | **FIGHT**; its Stop is never wired, so the six triggers stay live afterwards: the reader must stay quiet in play (the survey's "never stopped"); after 10 s of play with only them live they no longer hold back B's pause, A as X or a free grip's click (section 9) |
| 10 | **Lobby** (`Lobby_AssaultEvent.txt`) | A look-at trigger, the chandelier scene, all input off (`D7C8F46E`); "stay on mission" message at the edges | none | Scripted camera |
| 11 | **Lobby exit, barricade** (`Heat_BarricadeFight.txt`), save `Barricades Save` | `SP_Paris_LobbyExit`: all input off (`B1496627`), masks off (the overlay ends), out into the street; police and PLR fight; rocket men | none, then play | Scripted camera, then shooting. Rain on the lens outdoors (`VE_SP_Paris_LensRain_01`, full frame) |
| 12 | **Bus, police cars, SWAT van** (saves `Bus Save`, `Bus`) | Street fight; a police helicopter overhead (scripted); GIGN out of a van | play | Plain shooting; the first G36C, SG 553, P90, 870 drops |
| 13 | **Vladimir dies** (`HeatStreet_Logic.txt`) | Walking into a trigger turns all input off (`4F62BDC0`); a rocket, **slow motion** (a sequence drives the time scale), the bus blows up, a four-actor scene | none | Scripted camera. Slow motion against the mod's own timers (reload taps, buzzes, the 130 ms mash) is unchecked |
| 14 | **Chase intro, chase** (saves `Chase`, then `Train Station`) | Run after the bomb carrier. Fail "HE ESCAPED" on five wrong-way triggers, on leaving the area, and on **two 15 s timers**, each closed by reaching the next trigger [data: `Chase_Logic_Schematics.txt`, Delays `1E6F`, `801D`] | play, sprint | Sprint is the left stick's click, the way the head faces. Seated players must turn by stick while sprinting: try it |
| 15 | **Train station** (`Chase_Logic_Schematics.txt:1052`) | On the platform all input off (`FBDC5D0E`), the fight prefab: **three successes** counted (CountDowns 1, 2, 3), each failure sends the fail branch; the carrier goes under a train | E, left mouse, Space [web]; **a miss fails the mission** | **FIGHT**. Answerable today by Y, the trigger and A; the grips' real-squeeze failure (2026-11-19) is not fixed in main |
| 16 | **End** | `SP_Paris_EndScene_FakeNuke` (the empty case), the blast's rumble and camera shake, fades, level complete, loads `SP_Tank` | none | Scripted camera; then the tank mission, which waits |

## 4. Prompts, in one place

| Prompt | Key | Kind | Radius, cone | Today | The owner's rule |
| --- | --- | --- | --- | --- | --- |
| Cut wire | Interact (E) | press, hold time 0 | 1.0 m, 120 degrees, occlusion tested | Use button | reach to it, hold a grip: not built (needs a reader of the interaction entities) |
| Breach door | Interact (E) | press | 2.0 m, 360 degrees | Use button | same |
| Open door (trading floor) | Interact (E) | press | 2.0 m, 360 degrees | Use button | same |
| Three weapon pickups | HOLD [R] | hold | 2.5 m | X held, or the magnet pickup | built |

No prompt here uses a key other than E and R. No hold-to-interact, no Jump, Fire, Prone or
Clutch prompt, no Throttle climb.

## 5. QTEs, in one place

| Where | Awaited | Kind | Window, fail | Verdict |
| --- | --- | --- | --- | --- |
| Gas mask | E (0x3C), standalone trigger `8B214FD3` | one tap | opens 3.0 s in, **death at 5.5 s** | AS IS |
| Stairs, railing | E | fight prefab, one press | not fatal | FIGHT |
| Corridor by the lift | E | fight prefab, one press | not fatal; never stopped | FIGHT, then quiet |
| Metro platform | E, left mouse, Space | fight prefab, three presses | **mission failed** | FIGHT |

A wrong one of the six quick-time keys during an open prompt fails a prefab fight, so the guard
that keeps the mod's own aim, stance and fire keys off during a prompt matters at the platform.

## 6. Other things a VR player meets

- **Jumps: three places need one** (walked 2026-12-16): the turnstiles before the trading floor's end,
  a low wall by the barricade, the railing down into the chase's yard (section 10). In VR a jump is the
  right stick's click; with the game's own vault it goes over. No crawl, ladder or swim.
- **Forced stance:** only the wire cut (stand). No forced crouch or prone.
- **Forced weapon:** the wire cut (slot 7, then slot 0). Whatever the player held, the game puts
  the AS Val back in hand afterwards.
- **Screen overlays, full frame, the same in both eyes:** garage dirt, the gas mask from the gas
  event to the lobby's exit (about half the mission), rain on the lens in the street. Drawn once
  per eye, alike in both (pictures of 2026-12-16); how they feel in the headset is not known.
- **Slow motion** at the bus.
- **Edges:** "STAY ON MISSION" messages at the lobby and the street; out-of-bounds kills are the
  game's own.
- **Checkpoint loads** fade in from black each time (a Fade on every save's load).
- **Hand grenades:** in the kit, never needed.
- **Sniper moments, counted kills, stealth:** none.

## 7. What is missing, in the order to do it

1. Dima's arms (`arms1p_rus_mesh`): **done** (built 2026-12-03, `dimaarms`; seen working with the
   AKS-74u in Comrades on 2026-12-09, section 1). The machete in a hand is built
   ([knife.md](../knife.md) section 9) and its drawing, slash and rib holster passed in the game on
   2026-12-16. Its fist was refitted that day onto the handle (1.44 mm deep at most on all four hands) and
   filmed right; it stays off for players (`machetehand 1` shows it) till the owner has seen it. The
   wire cut at the parking deck's entrance with it filmed 2026-12-17 (the blade at the wire, both eyes alike).
2. The AS Val as a held gun: **built 2026-12-09** ([as-val.md](../as-val.md)), off by default
   (`asval 1`); its runbook's steps passed on 2026-12-12 and 2026-12-16. Its magazine and handle holds
   were refitted clear of the gun on 2026-12-16 (in either hand, the thumb laid along the index from
   below) and filmed right that night, both eyes. Left: the owner's try.
3. One run on foot with the AS Val held: **done 2026-12-16**, the whole mission (section 10), and the
   ride with it (nothing of it shows in the car).
4. Prompts by a grip's click (shared with every mission): wire, breach and door each answered by one
   scripted left grip click in the game on 2026-12-16.
5. The grips in the fights: the mask, the railing, the lift and the platform's three each answered by
   one squeeze of the left grip on 2026-12-16 (scripted: a real squeeze is the owner's to try).
6. The street's guns (`lane-streetguns-1209`, [street-guns.md](../street-guns.md)): the F2000, the
   SG 553, the MP7, the G36C and the P90 **built 2026-12-09** (the PKP and the 870 are held guns
   since 2026-11-25), run in the game on 2026-12-12 (street-guns.md sections 7 and 10 say what passed
   and what is left). Left here: their clipping holds refitted, the sights' films (item 7), three
   rounds on the SG 553's new line, then the owner's try. Each is off by default until he has seen it;
   then its `kOnByDefault` turns true, gun by gun. Since then (2026-12-16 and 17): every magazine and
   handle hold of these guns refitted clear of the gun on the real gloves of both hands, filmed right in
   both eyes; the right hand at the side handles from below (the SG 553, AS Val, AKS-74u, AEK-971,
   AK-74M and PKP filmed right; the F2000's, the G36C's and the P90's mostly hidden by the sleeve in
   the films); the G36C's right thumb refitted along the index on 2026-12-17 (clear of the left hand on
   the gun's front); the M1014's own hands on its bolt handle and on a shell (the shell's for every
   player since 2026-12-17), filmed right. Left: the owner's try.
7. The sights' rows are in since 2026-12-16 ([g3a3-sights.md](../g3a3-sights.md), "The zoomed eye worked
   out from the game's data"), every row's distance read on the game's zoom, and filmed the same day, four
   single rounds through each sight as it is today and with the four words on (`rx01lens 1`, `eotechline 1`,
   `kobraline 1`, `sightsline 1`): the RX01 on the UMP-45, the G36C, the SG 553 and the P90, the EoTech on
   those and the F2000, the Kobra on the AS Val and the AK-74M, the SG 553's and the F2000's own sights, the
   AKS-74u's PK-A. With the words the rounds are on every mark; without them the P90's EoTech stands under
   its rounds, the RX01 has no dot on its four guns and the PK-A is 0.44 degrees off. To film again: the
   AK-74M's Kobra and the SG 553's EoTech (the stand-in's eye not behind them). Left: the ACOG's look on the
   G36C and the SG 553; then the words on, the owner's yes first. A foregrip's left hand: recorded, the
   game's own round the post; its palm's row next (street-guns.md section 11).
8. Checks left: the chase by a seated player, B's pause and A's reload 10 s after the corridor's fight
   (its set-aside line came in the walk, section 9; the buttons weren't tried). Slow motion, the forced
   stand and slots and the overlays were looked at on 2026-12-16 (section 10).

## 8. Not verified

- The survey itself ran nothing; what has since been played is in section 10.
- How today's build behaves with Dima's arms and a held-kind gun (the AKS-74u) is not known: the
  gun may be moved to the hand while the game's arms stay where the game draws them. (Answered
  2026-12-09: his arms are drawn by the Marines' rows with the AKS-74u in hand, section 1.)
- The dump is the 2022 public one; it was not compared with the local install.
- Prompt windows inside the fights are in the animations, not in the level data.

## 9. The corridor's fight left live (2026-12-09)

[data] The corridor's fight (`CorridorSluice_Squad_Logic` BB472C3E, the shared QuickTimePrefab) is
started by the scenario 9FEFE6ED's TriggerProps (`CorridorSluice_Squad`); that scenario's
ScenarioFinished is wired to Stop on 2A0F11D3, the fail animation's entity
(`SP_Paris_Gas_Mask_Fight_Fail_gasmask`), never to the prefab. So its six quick-time triggers stay
live after the fight. The stairs' (BB85EFD2) and the metro's (3A679633) are stopped.

[code] The mod took any live trigger for a live quick-time event, so after the corridor's fight B's
hold was refused ("no pause menu: a quick-time event is live"), the right A was not X and a free
grip's click with no prompt did not tap the use key, until the six went. In Uprising's rat, the
same case, they went 2.8-3.5 s into the next scripted scene in three of the owner's runs
[game: logs of 2026-12-02]; here the next scene is likely the lobby's [inferred].

Now (qte.h `LeftoverStep`, input.cpp `QteOwnStep`; built and checked offline only, qtetest 38):
after 10 s of play with only fist fights' six live (no prompt, no key awaited, no fight's run, no
scene, every live bus read as a fight) they no longer hold those three back; anything else live,
a scene or a frame not read counts them again at once. The corridor's fight itself, the gas mask's
E, the stairs and the metro's three are answered exactly as before (qtetest 38b, 38d, 38e). The log
lines (`QTE: a fist fight's quick-time triggers left live: 10 s of play ...` and `... count again
after ...`) and the rule in full: `docs/research/qte-grips.md` section 6.

To check in the game (`Elevator Fight Save`): win the corridor's fight; about 10 s after its run
ends, in play, the set-aside line; B held 1.5 s opens the menu, again closes it; A as X and a free
grip's click work. Pass: no `no pause menu: a quick-time event is live` from the set-aside line to
the next count-again line (bar its last second); that line about 1 s into the next scene, unless
the six are gone within that second.

## 10. The whole mission walked (2026-12-16)

Driven from the PC by scripts, nobody in the headset, on the game's 2026-12-10 build and the mod as of `966aade` (built just before
that commit: its log says `3e3efd7` with changes not committed) with the test words `asval 1`,
`qtetest 900` (one scripted squeeze of the left grip answers each quick-time event 0.3 s after the game asks), god mode on. Not shown by it:
whether a player in the headset sees every prompt (he doesn't today: the faults below), his own squeeze, his own survival in the fights.

**The order, as played:** the gate's wire, the parking decks, the breach, the gas mask, the railing's fight, the lower office, the atrium, the office
stairs, the upper office, the trading floor, the jammer, the lift's ambush, the lobby, the street doors, the bus, the police cars, the hill, the
archway (Vladimir's death), the chase, the station, the platform's fight, the blast, the fade-out; then `SP_Tank` loads.

**Times:**

| Moment | Measured |
| --- | --- |
| The mask's E | asked 3.0 s after the breach's end; death at 5.5 s, over and over if it isn't seen (the load is past the breach) |
| The railing, the lift | one press each, from 6.9 s and 5.7 s after the fight's triggers come; a miss isn't fatal |
| The chase's clock | doesn't run after its load until the player moves on; the carrier runs when he nears x = -202 |
| The station | 15 s from its load to the platform's trigger; the stairs take 5.8 s at a sprint |
| The platform's fight | from that load: E at 17 s, the left mouse at 25, Space at 30, the blast about 57, the fade-out about 68 |
| The corridor fight's triggers | left live 94.9 s (06:39:43.7 to 06:41:18.6); the set-aside line 10 s into play, as section 9 wants |

**Where a jump is needed** (the right stick's click in VR): the turnstiles at (-207.6, 4.5, 9.6 to 11.9), a low wall at (-255.2, 1.3, -13.9) by the
barricade, the railing at about (-219.5, 2.5, -180.3) down into the chase's yard.

**Played through again by a script** the same day (10:18 to 11:22, from the gate's save to the next mission's load, `a418afc` with `hudeye 1` and
`dimasleeve 1`): every door, mask, ambush, chase and the last fight by the left grip, both eyes' pictures looked at. Two things learned for the next
script: an enemy's knife kills in spite of god mode, and the trading floor's door gives its prompt only with the squad beside it.

**Faults found in VR** (each fix off by default until the owner has seen it, but for 6 and 7, which act only where the fault is):

1. **The HUD is spread over both eyes' pictures unless an eye effect runs.** The mask's "[E]" stands on the line between the eyes, so a player in the
   headset doesn't see it and dies 5.5 s in: the mission's one stopper. The ammo count and the marker show in one eye, the pause menu, the street's
   and the ride's subtitles and the loading screens are cut. While hurt, in water or with the mask on it stands in each eye at half its width.
   `hudeye 1` lays it whole in each eye (filmed: the mask's prompt, every door's, the subtitles, the ammo, the pause menu, hurt and dead), `loadeye 1`
   the loading screens (filmed on 17 loads). The shapes stay half as wide as the game's.
2. The arms tear into shards for about 0.3 s as two scripted scenes begin (the mask, the railing); the others begin whole. `scenestart 1` (filmed
   at the mask, the railing and the platform, whole from the first picture).
3. At the ending Dima's own body is seen from inside (a collar, a cord, a buckle floating) till the fade-out. `dimabody 1` (filmed to the fade-out).
4. His sleeves are open at the shoulder: a ragged V with the floor showing through, once the head looks down at a reload. `dimasleeve 1` (filmed at
   four pitches; 2, the end's own shape in the scenes, at the mask, the jammer, the lift and the ending).
5. The lift's ambush begins with one frame of the attacker unmasked in mid-view. Filmed again from its first picture with `2901102f`: the same in both
   eyes, gone within 0.1 s, the rest of the scene whole; taken for the game putting him in his place before its own camera begins (not proven).
6. **The jammer hangs in the air before his hand**, and the wire's cut has the hand out of its place for a frame or two, when the headset lies still and
   as level as the scene's camera: the arms' own views were then taken for the main view's, so the hand was drawn at one place in both eyes while the
   jammer stood at each eye's own (the owner saw it in the film of 06:38, the whole 2.5 to 3.2 s of the scene). Told apart by the field of view and the
   eye's place now (`viewturn.h` `BodysThoughTurned`, `ff8b67f`): filmed, in his hand in both eyes in every picture. A head that moves has it for a frame
   at most.
7. **A crash as the next mission loaded** (13:39:27): the mod's reads by address had touched the guard pages of one of the game's stacks, and the next
   time that stack grew the game died. Such a page is armed again at once now (`guardread.h`, `82571b9`), and once one of a block has been touched the
   next read there asks Windows first (`61f866d`: the first fix still lost one racing stack in some 1,400; 80,460 of them since, none lost). In the game
   339 such pages were touched in one session, all armed again, and the next mission loads.
8. **The look can stand still for 4 to 45 s after a change of guns** (8 of 124 changes in the logs kept): the game copies one slot of the look over the
   others and the mod had found none of those. `aimslots` (on by default, `35c7de1`) finds the others by the one it knows: in the game the same change froze
   the look 2.7 s with `0 1` and not at all with `1 1` (the changes were a script's, but a player's are the same).
9. The whole game stood still once as the first gun was let go of (24.5 s on a busy PC, 0.1 s as a rule): the ray cast's hook is put in behind the
   first loading screen now (`648e0a5`; filmed: a gun let go of and taken up by either hand, no standstill).

**Three words for the scenes (2026-12-21; built and tested offline; filmed in the game that night but for the menu; each off by default):**

- `maskscene 1`: the gas mask, going on and coming off, before the face. The scene's view is level (the game's own camera looks 25 to 29 degrees down and leans 6 to 9
  as the mask goes on), so what the game puts straight before its own camera shows low and to one side, and is cut within 6 cm. With the word the arms and the mask are brought
  round to where the view looks as the mask nears the face (from 45 cm till it's past 62, over 0.2 s each way: he waits for the prompt with it at 49 to 56 cm), uncut, its depth pass too. The mask is a thing of the level's:
  `animations/characters/sp/sp_paris/gas_mask/gas_mask_model_mesh` (1422 indices from 0, 12018 from 1422, 12018 from 13440), and a rigid one
  (`parisrail/gasmask_mesh`). `maskscene 1 <right> <up>` moves it by so many mm. `src/maskscene.h`.
  Filmed: on (the rigid mesh) and off (the skinned one) the mask stands whole and straight before both eyes, its straps uncut. Three faults with it, changed since and not filmed
  again: Vladimir's own mask was carried off his head (one 1.5 m or more off by its bone and nearer than 10 is left alone now; whether the player's own gives its true place isn't known: the log says at each scene's end how far the masks' bones were), the state outlived the scene, and the first picture coming off had
  the mask over one eye (that picture is left without it). Going on, a dark part of it (a strap or the canister) went by close before the right eye
  alone for two filmed pictures: the one that goes on stands 60 mm further out with its arms now (`maskscene 1 <right> <up> <out>`, 0 as the game has it), not filmed yet.
  Begun by mistake (2026-12-22, builds 47 and 50): in the metro's fight, where nobody has a mask, for two thirds of it (his left hand floated before the wall instead of lying on the floor, and once
  his legs and hands stood up before his face), and in both of the parking deck's dying scenes. The numbers of the mask's glass (1422 from 0) and of the ride's depth pass (14688 from 16596) are other
  things' too, drawn there alone; any palm within 45 cm of the eye did the rest. Now only the mask's body says there's a mask (`maskscene::SaysMask`): the real one's is drawn in every picture its glass
  is. Tests: scenefixtest m13. To see in the game: no "Mask: the gas mask in his hands" in the metro's fight or a death; the ride's and the lift's scenes as before.
  **In the lift's fight the mask is the attacker's** (the level's own data: `corridorsluice`'s `SP_Paris_Gas_Mask_Fight_gasmask`; the player's own with a skeleton is only the lobby's exit's,
  `heat_barricadefight`'s `SP_Paris_LobbyExit_Dima_gasmask`, Vladimir's beside it). Filmed on 2026-12-22 at 08:08 and 10:31 (builds 46 and 52): 0.32 to 1.5 m from the player's eye it was taken
  for his, carried off the man's face and hung over his head for 1.3 s, the whole mask in one eye and its glass alone in the other, changing from picture to picture. Now a mask with a bone is
  the player's only once it has been within 30 cm of his eye in that scene (`maskscene::kAtFace`: his comes off his face, no head comes so near), and one with a sensible place anywhere else
  begins nothing: the three deaths on the deck with masks 75 to 92 m off, the corridor before the lift with one 30 m off and his palms near his eye with the gun in them. scenefixtest m13, m14.
  To see in the game: the attacker's mask on his face all through the fight; no "Mask: the gas mask" line but at the gate (it goes on) and at the lobby's exit (it comes off): there
  "the gas mask is N cm from the eye" shows that the player's own does give its true place, which no log has said yet.
- `unposed 1` (on without a line since 2026-12-22): a soldier put in his place but not posed yet (every bone's matrix the same one), as fault 5's attacker is some 0.25 s before the scene's own camera comes, isn't
  drawn. Known by the meshes the files give this level's men without a mask (`terr_smg_nogasmask`); anyone near while a scene is coming; `unposed 2` anyone near at any time (a
  search, each named in the log). `src/unposed.h`. In the game it left two soldiers out of their first pictures after a load (the log's word only).
  Filmed at the lift it did NOT take fault 5's man away: his bones there are in some pose, not one and the same. Since then (not filmed yet) whoever is drawn within 6 m of the player
  where nobody was, from the arms' space going out of play's place till the scene's camera, is left out, and a whole body not posed (two parts of him: one draw alone is given up after
  30 pictures) stays left out till it is. The attacker waits not posed in the closed lift at (-176.6 5.8 30.7), 3 m from where the scene finds the player, so his own place counted as
  "there before": it doesn't now; and at that place one of the known men who is new is left out from his first draw, without waiting for the arms' space (it goes 0.20 to 0.25 s before the
  camera, and in the owner's clip he stands there from about 0.27 s before). `unposed 1 1` says every 10 s what the asking costs.
  Filmed again on 2026-12-22 at 08:08:08 (build 46): STILL THERE for some 0.13 s, though the log had 394 draws left out. He doesn't come into being in the lift but beside the player: 0.9 m to his left,
  slides past 1.4 to 3 m before him, arms spread, 0.3 to 0.45 m a picture, and into the lift; his rifle was left out, his balaclava only half way, his body never, for he comes 1 to 3 pictures before
  the arms' space goes, somewhere that isn't the lift, and was then somebody who had been there. Now the PLAYER's place counts: with him within 6 m of that lift and its scene not come yet, one of the known
  men who is new is left out from his first draw wherever that is, with what is within 1.5 m of him; and from the arms' space's going till the camera every one of the known men within 6 m is, there before
  or not. Once the scene's camera has been, all is as ever, till the player is 30 m off or somebody waits there not posed (another load). The line at the camera says how many draws of such a man were NOT
  left out, if any. Tests: scenefixtest u11 (this very film), u12.
  **Seen right on 2026-12-22 at 10:31 (build 52)**, every filmed picture of the second before the scene's camera looked at in both eyes: no man, hand, sleeve, mask or rifle; his arm comes in with the scene's first
  picture, all of him five on. Comrades and enemies whole at three places of the walk there, his body still lying whole three minutes on. The game sends most of his draws by DrawIndexedInstanced (1782 of them).
  0.012 to 0.113 ms a picture.
  It took a head off elsewhere: in the metro's fight the attacker, there for seconds, stood without his balaclava and scarf for 2 to 5 pictures as his scene began (filmed 08:25, 08:27 and 11:10, builds 47 and 52): his
  head's draws lost their place to his hand's and his rifle's and counted as somebody new. Now a known man's draw within 2.5 m of one who is there and shown is as old as he is (`unposed::kParts`), but not at the lift.
  scenefixtest u13 (that very film). Not yet seen in the game.
- `scenemenu 1`: B held opens the game's pause menu in a scripted scene too, but for a key awaited (one the grips never press too, and a frame that couldn't be read) or a fist fight. `src/scenemenu.h`. What the game does with Escape in a scene
  isn't known yet.

**Looked at and right:** the wire's cut but for 6, the breach, the mask's scene but for 1 and 2, the street doors' scene, Vladimir's death with its
slow motion, the platform's fight, the mask's overlay and the rain (alike in both eyes), the pointed dark shape low in the view with the mask on
(its own nose piece), the black patch inside the breach's door (the blast's scorch on the floor).

**Frame rates** (nobody in the headset, 72 a second the most there is): 72 in most places. The walk of 06:38 and the script's play had 36 to 53 in the lobby
and the street, but most of that was this PC's own other work (fits and builds at the same time): with it frozen the police cars have 70.7 facing the street
doors, 54.7 looking down the whole street (the mission's slowest view found so far), 60.5 and 71.5 further on. The mod's own share there (a quarter of the
render thread: Windows asked about the page at every write of the bullets' start, 69ea706; every soldier's whole bone block copied, 5ac5fd2) taken down to
15 %: at the same place on 2026-12-16 17:48 (5ac5fd2) the long view has 69.3 to 70.2, the street doors 69.7 to 70.0 and the view back 67.7, the
processor's part of a frame 10.0 ms where it was 13.4, and the graphics card (98 % busy) the limit.
