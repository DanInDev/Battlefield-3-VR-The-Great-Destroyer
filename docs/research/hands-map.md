# The hands map: every multiplayer gun, launcher, gadget and attachment, and how far each is in the VR hands

The one table of #71 by stage, measured on the bench (2026-12-18, `vu/main` after the gadget rows; `tools\weaponrun.ps1`, `bfvr.sync give`,
`learnguns 1`, `itemgrip`). The class issues (#72-#80, #97) keep each item's own status; this page is where a session finds what's next.
The stages, in the order every item goes through them:

1. **Drawn known**: the mod tells its draws from the rest (a hand-made row, a learned one, or an item row).
2. **In the hands**: drawn at the VR glove as the game's hand holds it (a gun's grip and palms; an item's part at each holding hand).
3. **Its own numbers**: weight, magazine, recoil, bullet speed, mechanics row: the gun's own, not a kind's placeholder.
4. **Worked by hand**: the real one's actions done with the controllers (magazine, bolt, slide, pump, pin, aerial, button ...; #72).
5. **Attachments**: each it can carry drawn on it and used as the real one (#78).
6. **Headset**: approved by the owner (`docs/HEADSET-CHECKS.md`), the only stage that ticks a box.

## Guns (45, #73-#77, #79): stage 2 reached by all

`weaponrun.ps1` 2026-12-18: **45 of 45 drawn and held** (it was 17 on 2026-12-14). 29 by their hand-made rows (`kHeldKinds`, the body named),
16 by rows the learner made (`heldguns.txt`, #36/#51: the body, its depth pass and the game's palms read from the draws). Two fixes made the
last ones: the M9's depth pass was taken for the train scene's pistol (`barestate::SceneOnly`), and the ACR and L85A2 had no row in the
guns' table (`recoilguns.h`), so the mechanics never knew them. Nine hand-made campaign rows were off in together mode by design ("none
tried on a server yet"): tried on the bench the same day, each held by its own row, they're the mod's there by default now
(`togetherpolicy::ServerTriedRow`; weapon.txt `serverguns 0` gives them back to the learner).

**The other 21 multiplayer guns (2026-12-23):** the expansions' eighteen, the SKS, the 93R and the MP412 Rex weren't in that list and weren't in the VR
hands: the game's own hands held them, fixed to the view, unless `learnguns 1` was set. Their rows, learned on the plain bench in one run, now ship with
the mod (`src/gunshipped.h`), each held once its mesh's key is checked; their firing and sway were read once on our server
(`bfvr.sync gundata`) into `tools/recoil/`, their kick and rumble borrowed from a gun of their kind (`kick.tsv` says which). In play on a server
the drawn gun's kick is the mod's with those borrowed sizes, by the server's count; the camera's recoil and the spread are the game's own, as every
gun's there ("its data not found": #49). No reload by hand for any yet. The G17C draws the Glock 18's body: its row.

| Class | Hand-made row | Learned row | Stage 3 gaps |
| --- | --- | --- | --- |
| Sidearms (#79) | M1911, M9, MP-443, Glock 18, 93R (their own rows on the M1911's rig: `m9rows.h`, `mp443rows.h`, `glock18rows.h`, `m93rrows.h`); .44 Magnum (its cylinder by hand, `taurus44rows.h`, 2026-12-20), MP412 Rex (broken open, `mp412rows.h`) | none | |
| PDWs (#77) | UMP-45, MP7, P90, AS Val, PDW-R, PP-2000 (2026-12-23) | none | the same |
| Carbines (#74) | AKS-74u, M4A1, SCAR-H, G36C, SG 553, ACR (`acrrows.h`, 2026-12-20) | none | |
| Assault rifles (#73) | AK-74M, AN-94, AEK-971, KH2002, G3A3, M16A4, F2000, A-91, L85A2 (2026-12-20) | M416 as the generic rifle | |
| LMGs (#75) | RPK-74M, M240B, M249, PKP, M27 IAR (2026-12-20), LSAT (2026-12-23) | none (M60E4 since 2026-12-22, Type 88 since 2026-12-23) | the kick and the empty box's weight (M60E4, Type 88) |
| Shotguns (#77) | M1014, Saiga 12K, 870 MCS, USAS-12, DAO-12, SPAS-12 (2026-12-23) | none | the DAO-12's kick; winding its drum |
| Sniper rifles (#76) | Mk11, M98B, M39 EMR, SVD (2026-12-20) | none (M40A5, SV-98 since 2026-12-22) | the same |

Stage 4: the hand-made rows carry their campaign mechanics (magazines, handles, bolts, the 870's shells) where those were fitted; in
together mode the M1911 slice was the only one tried till 2026-12-20, the others' by hand wait for the headset (row 96).

**On our server, 2026-12-20 (the sim bench, the scripted left hand: CLAUDE.md's pitfall of that day).** Each gun given, emptied (`ammo <me> empty`),
then `heldtest 1` (a magazine) or `heldtest 7` (a belt): the old one out, a fresh one from the belly, home, the handle drawn, and the server's count after.
- **Out, home, chambered, the server's count right:** UMP-45 (handle 83 mm), AKS-74u (94), M4A1 (80), AK-74M (99), AN-94 (100), AEK-971 (92),
  KH2002 (85), G3A3 (100), M16A4 (80), SCAR-H (100), RPK-74M (100), Saiga 12K (100), Mk11 (80); the street guns F2000, G36C, SG 553, P90 and AS Val
  (`docs/research/street-guns.md`, with their words on). Each "in, 0/<spare> -> <holds-1>/..." on the server.
- **The belts' whole reload** (lid up, box out, a new one, the belt in the feed, lid shut, the handle 110 mm, chambered): M240B (99 on the server: a
  closed bolt, the owner's call), M249 and PKP (100: open bolts).
- **Not by a scripted hand:** the M416 (the generic rifle, no magazine by hand), the MP7 (refused till its reload is recorded: X reloads it from the
  pouch), the M1014 and 870 MCS (shells one at a time: no scripted test loads a tube), the learned guns (none has a magazine by hand). Every gun's mechanics row exists (`gunfacts.h`,
the shadow logs them), none acts yet but the M1911's.

**The six new rows, 2026-12-22 (the overnight run).** The same scripted run on the ACR, M27 IAR, L85A2, A-91, SVD and M39 EMR (their rows of
2026-12-20, on by default in together mode), each emptied then `heldtest 1`: out, home, the server's count right on every one: ACR 0/216 -> 26/190,
M27 IAR 0/230 -> 45/185, L85A2 0/217 -> 30/187, A-91 0/217 -> 30/187, SVD 0/88 -> 10/78, M39 EMR 0/88 -> 10/78 (the M4A1 first as the control,
0/217 -> 30/187). `gunstatus.h` had them still as learned guns with the game's reload only. **Pitfall:** `heldtest` keeps its value when its line is
taken away, and the scripted hand starts only when it changes: between guns set `heldtest 0`, else the second gun's run never starts.

**The six left untried, 2026-12-21 (#115).** The same scripted run (`standin 1`, `benchhands 1`, both sim controllers lost, the gun given into its
slot: `bfvr.sync give <me> <unlock> <slot>`, a sidearm in 1, else the give replaces slot 0; `ammo <me> empty`, `heldtest 1`), the M4A1 first as the control
(0/124 -> 30/94 on the server):
- **M98B:** its magazine by hand since 2026-12-23 (straight up the well, by its floor plate or its middle: `boltmags.md`), with its bolt.
- **MP412 Rex: by hand, 2026-12-23** (`src/mp412rows.h`, `src/cylinder.h`'s `Gun::breaks`, `tools\scenarios\revolvers.txt`): it breaks open at the top. The
  barrel and cylinder tip 85.0 degrees about a pin at (y 0.0259, z 0.1367), the extractor throws all six as it opens, the speedloader goes down the axis
  as the .44's does. Its cartridges are a draw of their own (2808/0) that the game hides but in its reload; ours shows them in the loader and in the open
  chambers, but doesn't draw the cases that fall out. DERIVED: the weight's place that makes it fall open. Found on the way: the .44's speedloader in the hand was
  never taken into the eye's own space (`ToArms`), so each eye saw it beside the glove; fixed.
- **93R: by hand, 2026-12-23** (`src/m93rrows.h`, the same scenario): the M9's rig to half a millimetre, its magazine 3.5 cm longer, so the M1911's four
  hands are each moved down with its floorplate; dry its slide stands 3.61 cm back (the M1911's 4.09); its sights rise 0.76 degrees along the gun.
- **M9, MP-443, Glock 18: by hand, 2026-12-23** (`tools\scenarios\pistolmag.txt`): magazine out, a fresh one up the grip, the slide; the server 0/80 ->
  15/65, 0/90 -> 17/73, 0/100 -> 19/81. The scripted hand closed up on the grip, which is the front grip's (a pistol's seated magazine is taken only from
  under its floorplate, `handmag.cpp` OnMagazine), and followed the gun's frame, not the well's, raked 16 degrees; `heldtest 1` does both now. And the
  M9 had a fault of its own: its body is the train scene's pistol (`skin.cpp` DrawBarePistol), so 5 s after it was drawn free hands slept ("the train
  pistol in hand"). That code is the campaign's alone now (`barestate::TrainPistol`). `heldtest` starts again only from `heldtest 0`.
- **SPAS-12: by hand, 2026-12-23** (`src/spasrows.h`, `tools\scenarios\spasshells.txt`): the 870's twin in the game (the same shell, tube and stroke), so the 870's
  pump and shell code. Its own: the bolt is a bone of its own that goes back 1.17 times as far as the fore-end; the hand on its shell; its rear sight is an
  accessory's draw (1257/6). The rear ring and front post give a line 0.63 degrees below the bore; the game's zoomed eye goes level instead. DERIVED: the
  hull's flight out (the 870's). Not done: the real gun's semi-automatic mode (the game's is pump only) and folding its stock.
- **MK3A1: by hand, 2026-12-23** (`src/mk3a1rows.h`, `tools/mk3a1test.cpp`, `tools\scenarios\mk3a1drum.txt`): a new way to reload (`handmag::Gun::foreslide`),
  the game's own: its front grip slid 4.7 cm forward lets the drum fall and stays out; a fresh drum in, it goes home by itself; on an empty chamber it is slid
  once more. The left TRIGGER slides it, a squeeze is the two-handed hold, so an aimed gun can't drop its drum. DERIVED: its port, the empty drum's weight.
- **The MP412's speedloader** always shows six rounds, and six go into the chambers, even with fewer to spare: the count is the server's and right.
- **LSAT: by hand, 2026-12-23** (`src/lsatrows.h`, `tools/lsattest.cpp`, `tools\scenarios\lsatbelt.txt`): the PKP's rig, but its belt is five bones of its own
  body, no draw apart (`HeldMagBones::beltBody`). The belt's joints and the cover's hinge come out of the recording to 0.1 mm. The game's hand opens the
  cover by a pinch ahead of its hinge, where a real hand couldn't turn it: ours is the hand it shuts it with, moved back to its rear edge. Its rear ring
  and front post give a line 0.25 degrees below the bore. DERIVED: its port, its cartridge's look (a brass 5.56's; the real one's is a plastic cylinder).
- **The sign of `kUp`** (2026-12-23): degrees the sight line falls BELOW z. The 93R's went in as +0.76 though its sights rise; it is -0.76.
- **M1014:** its shells by hand, #38. **870 MCS:** the pump by hand, its shells the game's reload: the hand on a shell isn't fitted (r870.md section 3); the
  table said "by hand, not yet tried" till 2026-12-23.
**The M416 on a server, 2026-12-23 (#116): by hand.** What stopped it: the pouch knows the M416 only while `ammo::RifleFiringInHand` is true, which asked
for the server soldier's firing state, 0 on every VU client. In together mode the told slot stands for it now (`gunslots::Steady`: the M416 in the hands
1.5 s). `tools\scenarios\m416mag.txt`, both simulated controllers: the seated magazine taken and drawn out, a fresh one from the belly, caught, home;
the server 0/217 -> 30/187. Then the charging handle pulled and a shot fired. The controller pitched up 40 degrees holds the fresh one upright; level, or turned 45 degrees either way, it isn't caught.

**The M416, 2026-12-21 (#116).** Not a generic rifle: it's the campaign's own rifle (`Free hands: the rifle in hand ... its body m416gun (3.9 kg
empty ...)`, `Recoil: the M416 set up from slot 0 (pose 1, body 12768)`), held by the campaign's fit, and its magazine is the campaign's pouch path
(`pouch.cpp`, "Pouch:" lines), not `handmag`'s. So `heldtest` (handmag's scripted hand) never touches it, and `pouch.txt` `test 3` (the seated one drawn
down) then `test 2` (a fresh one pushed up) with the gun empty on our server logged only "Pouch: on ... (a test's hand)": no magazine out, the server's
0/0 unchanged. Why the pouch's test hand doesn't act on a server isn't traced yet (`hands.cpp` ~10262, `pouch::Update`). Headset row 124.
**The MP7 on our server, 2026-12-21 (#117).** Given by `bfvr.sync give Morsien Weapons/MP7/U_MP7 0` with `mp7 1`: held by its own row ("Held gun: the MP7
held by the mod ... its reload the game's own"), but a 20-frame `drawscan` shows its body 24186/0, its dots 108/24186 and its depth 24294/24294 and **no
magazine**: neither the regular one's 576/468 (nor its rounds 468/0) nor the extended one's 816/0. `dumpown 576 468` and `dumpown 468 0` wrote nothing.
Two blockers, in `HeldMagGun`'s order (`skin.cpp` ~18650 then ~18671): `reloadUnfitted` (`kReloadMeasured` false, `mp7rows.h`) refuses its hand first,
and even past that `partRequired` would refuse it with no magazine drawn. And Z2 (its own reload recorded with `allrec`) can't be taken on our server
till a magazine is drawn: the bare unlock path likely gives the gun with no magazine accessory (`Weapons/Common/NoSecondaryAccessory` draws
the regular one, street-guns.md). Next: give it with its accessory (the server mod's `give` takes one unlock path), or record it in the campaign
(the PLR SMG men's). Headset row 125.
Later the same day: **given with `Weapons/Common/NoSecondaryAccessory`** (`bfvr.sync give Morsien Weapons/MP7/U_MP7 0 Weapons/Common/NoSecondaryAccessory`),
its regular magazine is drawn (576/468, its rounds 468/0, depth 1044/1044), so the bare unlock was the cause. Its own reload is recorded in
`build\mp7live\MP7_partial.bin` (`allrec 9` with `ammo pouch off`, `ammo <me> out`, the bench's `key R`: 1/125 -> 21/105; the magazine out by 5.0 s,
the fresh one up 5.5-6.0 s, full by 6.0 s), with the body and magazine dumped in one pose (`build\mp7live`, the gloves' 13755/15051 copied from
`build\acrlive`). Copy the recording out before weapon.txt is written again: a write with `allrec` gone still starts another 9 s that overwrites it.
`magfit ... 576@468 3@24186@0 0 <lip> Mp7 ... grip MP7_partial.bin 5300 5950` puts the magazine where `mp7rows.h` has it (y -0.112..-0.034, z
0.292..0.339) but fits nowhere: the game's hand is UNDER the magazine (its middle at y -0.147, the base at -0.112), pushing it up into the grip, so
its hold is magfit's `base` grip, which needs `guns\mp7.bin`. The sim bench never makes a gun's shape: its install has no `build\gunshape.exe`
("no gun's shape can be made on this PC"), a gap in `together-bench.ps1 install`. Next: the shape (copy `build\gunshape.exe` into the bench's
`build`, hold the MP7), `magfit ... base shape guns\mp7.bin`, `boxway` for its way out and in, then `kReloadMeasured` and its hold, way and test.
**Done 2026-12-22 (#117).** `together-bench.ps1 install` copies `gunshape.exe` now, so the bench makes `guns\mp7.bin` (46 x 92 x 219 cells, 0.7 s).
`magfit ..\bf3-vr-gd\build\mp7live build\magbase\mp7_base.bmp 576@468 3@24186@0 0 -0.078 Mp7Base src\magposes\mp7_base.h base shape <guns\mp7.bin> threads 2`
(8 min): the hand's middle 3.6 cm under the floor plate, the fingers round the grip's foot, at most 0.3 mm into each other, clear of the gun. `boxway
MP7_partial.bin 24186@0 3 576@468 0 0 -0.104 0.319 0 -0.073 0.3155 4000 4610 5300 6200 Mp7 src\magposes\mp7_way.h free 0.08 onstart 5450`: out straight down
8 cm then tipped away, in from 7 cm below turned 9.6 degrees in 0.27 s. The MP7's only hold is that base table (its magazine is inside the grip but
its plate: no middle grip, no second base grip). `kReloadMeasured` true. Sim bench, `mp7 1`, `heldtest 1` on an emptied MP7: the seated one out of
the grip, a fresh one from the belly home, the T handle drawn 60 mm; the server 0/0 -> 20/148. Its take only from below the plate (`Gun::inGrip`, the pistols' rule): the take is the grip's foot, where the other hand wraps the grip.

## Launchers and underbarrels (#80): stage 2 reached by all seven

| Item | Held by |
| --- | --- |
| SMAW | its row (`smawgun`) |
| FIM-92 Stinger | its row (`fim92gun`) |
| RPG-7V2, SA-18 Igla, FGM-148 Javelin | learned (17694/0, 22617/294, 22698/72) |
| M320 (alone, HE) | learned (12450/0) |
| M26 MASS | learned (16203/0) |

The Javelin's and the lone M320's draws are the campaign rows' (`recoilguns.h` bodies 22698, 12450), yet multiplayer reached the learner:
their campaign rows don't host there. The crossbows have no unlock on our server (`XP4_Crossbow*` missing).

## Gadgets (#80, #97): stage 2 reached by thirteen

| Gadget | Kit, slot | Draw (frame bone) | In the hands |
| --- | --- | --- | --- |
| Defibrillator | Assault, 5 | its paddles | both hands, a paddle each |
| Medic bag | Assault, 2-4 | 10155/0 (0) | right, 0.262 m from the palm |
| Repair tool | Engineer, 5 | 3636/0 (0) | right |
| M15 AT mine | Engineer, 5 | 6234/0 (0) | right, 0.244 m (held at its rim) |
| EOD bot | Engineer, 5 | its tablet: the SOFLAM's 6972/30 (0) | right, 0.167 m (2026-12-20) |
| Ammo box | Support, 4 | 10185/0 + 4458/10185 + 3777/14643 (0) | right, 0.238 m |
| C4 | Support, 5 | 8070/7239 (7) | right, 0.078 m |
| M18 Claymore | Support, 5 | 8124/0 (0) | right, 0.172 m |
| M224 mortar | Support, 5 | 13155/0 (0) | right, by the tube, 0.57 m along it from its bone at the muzzle (2026-12-24; the campaign's carry) |
| T-UGS | Recon, 2 | 9126/0 (0) | **left**, 0.064 m (the first left-only item) |
| SOFLAM | Recon, 2 | 6972/30 (0) | right, 0.167 m |
| MAV | Recon, 2 | its tablet: the SOFLAM's 6972/30 (0) | right, 0.167 m (2026-12-20) |
| Radio beacon | Recon, 5 | 10914/0 (4; 1, 2, 3, 5 its aerial) | right, 0.166 m |

The knife and the M67 are on the chest and in the hand (#35, #54, #55). The medic bag and the ammo box are thrown, let go of or put back by hand,
the claymore and the M15 set down from the hand (2026-12-20, `bagthrow.h`, `hands_bagthrow.inl`, the server writing the gadget's shot, its start the hand:
server-grenade.md; headset row 108). C4 goes the same way by the game's aim
button (2026-12-23, `bagthrow::ThrownByAim`); the trigger, the game's fire, sets it off.

## Attachments (#78): stage 1 for four optics

Rows for the ACOG, Holographic, Kobra and PKA-S (#45); none for the Reflex, IRNV, PK-A, M145, PSO-1, PKS-07, the rifle and ballistic scopes,
or any underbarrel or barrel part. Nothing yet says, gun by gun, which attachments its learned body carries. `weaponrun.ps1 -Fit <unlock>`
is the run for it.

## The plan, end to end (one end first: stage by stage, a class at a time)

The learned guns' own weights (`gunweights.h`) were checked on the bench on 2026-12-20: one `weighs its own` line for each learned gun, on its
own body (the .44's 7032, the PP-2000's 12819, the M60E4's 25248, the USAS-12's 14136, the SVD's 17529), and none for the M9.

1. **Done 2026-12-18: everything in the hands** (stage 2): 45 guns, 7 launchers, 10 gadgets.
2. **Their own numbers** (stage 3): done 2026-12-20 for weight and magazine (`gunweights.h`, the game's magazine), and the ACR's and L85A2's
   recoil and speed: read live on our server (`bfvr.sync gundata <player>`: the held gun's firing and sway data in the census's words; the A-91's
   and M416's read the same as `tools/recoil` has them), into `tools/recoil/*.tsv` and `recoilguns.h` by `recoilgen.ps1` (the ACR 850 rpm, 500 m/s;
   the L85A2 650 rpm, 600 m/s). A learned gun now takes its slot's row by name (`recoilrun.cpp`: "its slot's name"), not the class default.
3. **Mechanics by family** (stage 4, #72), the M1911 slice made general: pistols' magazine and slide first (M9, MP-443, Glock 18), the .44's
   cylinder; then the box-magazine rifles (release, insert, charging handle) a class at a time; belt LMGs; tube shotguns (shell by shell,
   pump); bolt actions. Each needs its magazine's seat on the learned body (the game's hands at reload, as `magposes` were read).
   Done 2026-12-20: the M9, MP-443 and Glock 18 on their own rows (`m9rows.h` ...; headset rows 97, 98), the .44 Magnum's own row and its
   cylinder by hand (`taurus44rows.h`, `cylinder.h`, `hands_cylinder.inl`; the bench's `cylindertest 1` with the server's counts; row 100).
   The ACR, the first learned rifle made a row of its own (2026-12-20, `acrrows.h`, `tools/acrtest.cpp`; row 101): dumped and its own reloads
   recorded on our server (`build\acrlive`: `allrec` after `bfvr.sync ammo <me> out`, the bench's `key R`; an empty one after firing the round left),
   its magazine's hand fitted by `magfit ... grip` on the game's hand bringing the fresh one (the seated one's hand is still on the handguard), its
   handle a fist (the game never moves it), its spread its own live numbers. The way for each learned rifle: dump, record, fit, a row and its test.
   The M27 IAR the same way the same day (`m27rows.h`, `tools/m27test.cpp`; row 102; `build\m27live`): its T-handle at the receiver's back, its
   45-round box 9 cm out of the well; in its empty reload the fresh one waits a second 9 mm short before the game's hand slaps it home.
   The L85A2 next (`l85a2rows.h`, `tools/l85a2test.cpp`; row 103; `build\l85live`), the first bullpup: its hand fitted on the game's hand taking the
   seated one from in front (the fresh one's fit left the palm 14 mm off), which needed a reach forward of its own (`handmag::Gun::grabForward`: the
   handguard's 4.5 cm limit is the pistol grip's place on a bullpup). Its handle rides the carrier: 9.3 cm back on the last shot, read frame by frame
   (a 31 ms step showed 7.5); every frame is recorded twice, once per eye.
   The A-91 next (`a91rows.h`, `tools/a91test.cpp`; row 104; `build\a91live`): a bullpup with an AK's curved magazine, a paddle, rocked in 4.5 degrees
   by the game; its hand fitted by `magfit gripfrom` the L85A2's take (its own reload's grips fit nowhere: the fresh one is held by its floor plate);
   the game charges its handle 10.7 cm after an empty reload. Its bullets fly at 420 m/s, the P90's speed: shotplace.h takes 420 with either row in hand.
   **Sway rows: the vaults are not always the base.** gundata reads them "?"; the ACR's and M27's matched at their base, the L85A2's and A-91's are 2.5
   (the log says "no scatter's numbers left to change" when a row doesn't match). Read the whole row in the client's memory (32-bit PowerShell,
   ReadProcessMemory over its writable pages for the base and moving floats followed by jumping) and pick the one with the census recoil numbers.
   Read so 2026-12-23: the USAS-12's 4, the PDW-R's and the PP-2000's 2.5, the M40A5's and the SV-98's 5 (each first guessed as its base: their hip scatter
   had stayed the game's till then), the Type 88's and the M60E4's their base. Never guess them: look for "scatter's numbers found" in the log.
   **Corrected 2026-12-23: three guns' magazine is a skinned mesh of its own, there only with its plain accessory** (`own-magazines.md`): the USAS-12's
   with `Weapons/Common/NoPrimaryAccessory`, the PDW-R's and the PP-2000's with `Weapons/Common/NoSecondaryAccessory`. A bare `bfvr.sync give` shows
   the gun without it. What stood here before (the PDW-R's 432 and the USAS-12's 714 as magazines without a palette, the PP-2000 without one) was
   wrong: 432 is something in the world, 714 a part near the USAS-12's muzzle that comes with its sights.
   The SVD next (`svdrows.h`, `tools/svdtest.cpp`; row 105; `build\svdlive`): an AK-pattern magazine rocked 28 degrees, its hand fitted by `magfit grip`
   on the game's own take of the seated one (palm and fingers within 1.5 mm). Its bolt holds open on the empty magazine (the handle 11.3 cm back in
   every frame of the empty reload) and the game sends it home by drawing the handle 2.2 cm further and letting go: no release. In handmag that's
   `boltCatch` with no `release` place (`handmag::HasRelease` false: neither slap nor the slide stop sends it home) and `leverLock` the held-open
   distance, as a pistol's slide. Its 530 m/s is no other gun's: `IsBulletSpeed` has it by `svdrows::kSpeed`.
   The M39 EMR next (`m39rows.h`, `tools/m39test.cpp`; row 106; `build\m39live`): its magazine sits turned 5 degrees in its well, so it's the first
   rifle on a raked well (`handmag::Gun::wellTurn`, the M1911's): every place measured on the well's frame (scratchpad `wellmeasure.py`'s way, which
   gave the SVD's row back exactly). Its depth pass has its bones in another order (`depthFrame`, `leverDepth`). The drawn gun doesn't hold open (the
   last shot's 14.7 cm and home), so its row has no catch though the real M14 has one; the game's hand locks the handle 7 cm back through every
   magazine change. Its hand fitted on the game's take of a fresh one (the seated one's take fit nowhere), its grab point moved to that hand.
   The class issues, as their titles say: #73 assault rifles, #74 carbines, #75 LMGs, #76 sniper rifles, #77 shotguns and PDWs (this table had them
   shifted till 2026-12-20).
4. **Gadgets' own actions**: the beacon's aerial, the C4's detonator, the claymore's and M15's placing, the bags thrown down, the repair
   tool's welding, the defibrillator's paddles; the MAV's and EOD bot's tablets found (their draws: the SOFLAM's, 2026-12-20).
5. **Attachments** (stage 5, #78): the `-Fit` run per optic and part over the guns that take it; rows for the optics without one.
6. **Headset** (stage 6): the rows in `docs/HEADSET-CHECKS.md`, foundations first.
