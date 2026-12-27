# Guns off the floor: what the player can take, and what the mod does with each

2026-12-21. The question: four guns were said to be missing off the floor: the SKS, the shotgun at the train door, the train pistol, the RPG-7. A gun taken off the floor
must be held, aimed, reloaded and put away like the player's own.

Sources: `[data]` the levels' own data (their entities, kits and unlocks, read from the game's files); `[mod]` the mod's code or a log of the game running with it;
`[web]` a page about the game. The level tables are `weapons-catalog.md` part 2 and `missions/*.md`.

## 1. The four, in short

| Said to be missing | What it is | Today |
| --- | --- | --- |
| The shotgun at the train door | **M1014** (`Weapons/M1014/M1014`) | Already a held gun, on for everybody, its shells loaded by hand: 12 of 12 in the game on the train, 2026-11-18 [mod]. Section 3 |
| The train pistol | **M9** (`Weapons/M9/M9`, with the unlock `U_M9_New_York`) | In the right hand alone, by a rig of its own from the first days. Now a held gun as every other, behind `trainpistol 1`, **off, never run in the game**. Section 4 |
| The RPG-7 | **None to take anywhere in the campaign** | The rocket at Swordbreaker's hotel is an M136 AT4, already a held gun. Section 2 |
| The SKS | In no campaign level [data] | Left to the lane that has the missing guns |

## 2. The RPG-7: why there is none

- The only RPG-7 any campaign level loads is the enemies' own, `weapons/rpg7/rpg7_ai` [data].
- A soldier's gun reaches the floor by one shared pickup definition, unless his kit says `DisableDeathPickup`. Every kit with a rocket launcher says it: Swordbreaker's and
  Uprising's rocket soldiers, the `Template_TERR_RPG_*` of Comrades, the AEK-971 and RPG-7 soldiers of Rock and a Hard Place, Fear No Evil's, Kaffarov's [data].
- None of the levels' placed pickups (25 `WeaponUnlockPickupEntityData`, 5 of them display models with `AllowPickup` false) holds one [data].
- No player kit and no script gives one [data]. Kaffarov's `InvisibleRPG7` is a launcher the scripts fire, seen by nobody.
- The prompt "Hold X to pickup RPG" (`ID_H_INT_SP_EARTHQUAKE_EQUIP_RPG`, Operation Swordbreaker, the hotel's roof) applies the kit `PlayerAT4`: the **M136 AT4**. It is held and
  fired by hand already (`at4.md`).

So nothing is built for an RPG-7. Were one wanted all the same, it would have to be given by the mod, and the enemies' version has no first-person reload of the player's.

## 3. The M1014 at the train door

- Where [data]: Semper Fidelis (`SP_New_York`) and its replay inside The Great Destroyer (`SP_Finale`), the jammed door between two cars; a `WeaponUnlockPickupEntityData`, radius
  3.0 m, 32 shells, preferred slot 0, alternative 1. In The Great Destroyer it lies at (-1907.2 68.2 -1300.7). With the M9 in slot 0 it came into slot 1 [mod].
- With it [data]: the extended tube and flechette (5 loaded by the game's count). Whoever isn't holding it as the kick's guard spawns is given one by the kit `_Shotgun`, with a Kobra and a
  knife (`OnPlayerHoldingWrongWeapon`).
- Taken: the game's own HOLD (R, about 0.6 s: X held on the controllers), or by the hand, as any gun on the floor (`pickups.cpp` reads the game's placed pickups and the dead's alike).
- Held, on for everybody [mod]: body 13377/0, its sight's dots 324/13377, its shell 450/13701, depth 14151; either hand; its own muzzle, line of sight, ejection port, scatter and kick (7.15
  degrees, recorded); its shells by hand at the loading port and through the ejection port with the bolt back; its bolt handle; its shape for the hands; its body when it's let go of; its
  holster over the shoulder.
- Not seen in the game, so not claimed: the forced kit's Kobra on it (the sight's row is every gun's, placed by the game's own socket: it should sit right), and the take by touch
  (`floorgrab 1`) at this very door. Both are in the films asked for. Bare left fingers stand off its fore-end by up to 5 mm: the hold was fitted with gloves.

## 4. The M9 of the train

- Where [data]: Semper Fidelis from its first moment and The Great Destroyer (`UsHumanSpSoldier_SP_Finale`: M9 and handcuffs), slot 0; the car chase's kit
  `CustomizeSoldierGunOnly` is the M9 alone. `U_M9_New_York` changes the bullet alone (the bolt guns' 7.62 round: it kills at one hit). It is never on the floor: he has it from the start, and the
  train's guard who carries one never drops it. No other level gives the player an M9 (friends carry it in most).
- Until now: a rig of its own (`skin.cpp` `DrawBarePistol`, `pistolmag.cpp`, `pistolslide.cpp`, `pistol.txt`): the game's own hold in the right hand, the left round it, magazine from the belly and slide by
  hand. What it lacks: it can't be held by the left hand, let go of, dropped, picked up or put in a holster; it has no shape, so hands go through it; its slide stood back 41 mm on an empty magazine where
  the game's stands 36.
- `trainpistol 1` (weapon.txt; off, `src/trainpistol.h`'s `kOnByDefault`): the same gun as a row among the held guns. It gets what they have; what is its own is below.

### 4.1 Its numbers

From the game's files, 2026-12-21: its mesh, its blueprint and its animation clips, played back at their own 30 keys a second. On its frame bone (3): x its left, y up, z the muzzle, metres.

| | |
| --- | --- |
| Draws | body 11970/0, depth 11970/11970; bones 0 magazine, 1 hammer, 2 trigger, 3 frame, 4 slide with both sights |
| Sights | front post (0 0.0705 0.2229), rear ears y 0.0703, z 0.034; the game's zoomed eye (0 0.0679 -0.4209), level |
| Muzzle, port | (0 0.0575 0.2424); (-0.0055 0.0545 0.0974), thrown at 45 degrees |
| Magazine | up the grip along (0 0.9614 0.2752), 15.98 degrees; clear of the grip's lip 11.1 cm down; 15 and one in the chamber |
| Slide | drawn 45.7 mm; stands 36.1 mm back on an empty magazine |
| Shot | 380 m/s, 400 a minute; hip scatter the MP-443's to the bit |
| Reload clip | the button at 0.40 to 0.43 s, the old one falls straight down its line; the fresh one comes straight up it, never turned |

### 4.2 By hand

- The magazine: X lets it fall (its button). It can't be pulled out by the hand: its plate is 2 cm from where the other hand holds the grip, so a squeeze there takes the grip (`handmag.h`
  `buttonOnly`). A fresh one from the belly, carried with the index up its front (the hold chosen for the train pistol on 2026-10-31); on its way in the hand goes over to the flat push that ends the game's own reload, because
  that index would go into the grip (`homeHold`, `homeFingers`).
- The slide: over the top, either hand, by the trigger beside it. Run dry it stands on its stop; the hand takes it from there, its stop (a slap on the left side) lets it go, and so does a pull of the trigger with rounds in
  the grip, as the train pistol has it today: that pull chambers, the next one fires.
- The rounds are counted as every held gun's: the last one stays in it (the trigger's stop), so 16 give 15 shots and the slide stands back with one on the count. The rig of its own fires all 16.
- With no spare rounds either, a pistol run dry is shown to the game as empty (its count 0: `SeeBare`). The car chase of The Great Destroyer gives 15 rounds only to an M9 it sees empty, and the
  mod's hidden round would have kept that from ever coming. Rounds given so stay in the pistol, all 15 fire, and the slide is home at once. With spare rounds it's reloaded by hand there as anywhere.
  `ridepistol 1` (the final run's word) leaves the chase's M9 to the game altogether, with `trainpistol 1` too.
- The trigger hand letting go with the other round the grip: the pistol glides to that hand (0.12 s, `freehands.txt` "glide"), nothing fires on the way. The two holds are 6 cm apart, so it can't just change hands in place.
- The word taken live: the rig's own count of the pistol is given back first (its hidden round out, a magazine it had out still out), then it's counted as a held gun.
- The grip: either hand, the other round it. The game's own fingers go into it (its hand is made for a bigger pistol): they are opened till they lie on it, on the bare hands' own mesh (section 4.3).
- Sounds: the three clips the train pistol has always played, cut from the game's own reloads.
- The kick is a **placeholder** (1.0 cm back, 4.0 degrees up): the pistols' kick was never recorded. The clip has 6.4 cm and 8.5 degrees at 68 ms for the pistols together, but the held guns' kicks are
  all taken from recordings, so this one waits for its own.

### 4.3 The hands on the grip

On the train the player's arms are the bare ones (draw 18108/16053), so the hands were measured on that mesh, against the gun's own shape with its magazine in
(`gunshape build m9_solid.bin 0.0015 11970 3 1`: with the magazine left out the grip is hollow and everything seems clear). `trainpistoltest --fit` moves and turns each hand off the grip (the right's
thumb over the left side, its index on the trigger), then opens each finger at its three joints till its skin lies on it; `trainpistol.h` has the numbers (`kMove`, `kOpen`, `kLeftMove`, `kLeftOpen`,
`kPushOff`, `kPushThumb`), check h1 and h2 hold them. Deepest point in the gun, mm (minus: inside it):

| Hand | Thumb | Index | Middle | Ring | Little | Palm |
|---|---|---|---|---|---|---|
| The game's right | -11.0 | -7.3 | -15.4 | -17.0 | -12.4 | -12.4 |
| Moved 10 mm, turned 12 degrees, opened (the worse of it and its mirror on the left) | -1.2 | -0.3 | -0.8 | -0.4 | -0.3 | 0.3 |
| The game's left, round it | -17.0 | -3.9 | -2.0 | -5.6 | 3.2 | -18.8 |
| Moved 30 mm out and down, turned 12 degrees, opened (its fingers over the right's) | 3.4 | -1.0 | 3.2 | 1.0 | -1.1 | -0.8 |
| The flat push, home, as the rig has it today | -11.3 | clear | clear | clear | clear | 0.7 |
| Moved 8 mm, its thumb opened 24 degrees | -0.8 | clear | clear | clear | clear | 3.1 |
| The carry at the grip's mouth; the hand over the slide | clear | clear | clear | clear | clear | clear |

The left hand's deepest in the right's skin is 1.2 mm (its index; 1.8 till the hand was moved 0.9 mm off on 2026-12-22, check h1d). Drawn from five sides (left, right, front, back, above) and looked at: the web of the right hand behind the grip, its thumb down the left
panel, its index in the guard on the trigger, three fingers round the front; the left's fingers over the right's, its palm on the left panel, its thumb forward. Alone, the left is the right's mirror. The gun
therefore sits 1 cm further out of the right palm than the game's hand has it. In the headset it has not been seen.

## 5. Every other gun off a floor

Twenty placed pickups the player can really take, and the dead's. "Held" is a row in the mod, on for everybody unless it says otherwise; the F2000, SG 553, G36C and P90 need their own word wherever they lie. The dead's go into slot 0, else 1.

| Level | Place | Asset (under `weapons/`) | Slot | The mod today |
| --- | --- | --- | --- | --- |
| Semper Fidelis | the jammed door | `m1014/m1014` | 0, else 1 | held |
| | the dead at the train's end | `aks74u/aks74u`, `ump45/ump45` (2 of 11) | 0 | held |
| Operation Swordbreaker | the bridge | `m249/m249` with bipod, ACOG, 200-round box | 0 | held |
| | the hotel roof (a prompt) | `m136/m136` | 0 by its kit | held |
| | the dead | `ak74m/ak74`, `g3a3/g3a3`, `rpk/rpk`, `saiga20k/saiga_20k`, `aks74u/aks74u`, `aek971/aek971`, `pecheneg/pecheneg`, `kh2002/kh2002`, `m16a4/m16a4`, `m249/m249` | 0 | held |
| Uprising | the dead | as Swordbreaker's, `remington870/remington870mcs` | 0 | held |
| Going Hunting | none | | | |
| Operation Guillotine | a crater past the first wall | `gadgets/m320/m320` alone, 8 rounds | 0, else 1 | held |
| | the canal | `aek971/aek971`, heavy barrel, foregrip, PK-AS | 0 | held |
| | inside the bank | `model98b/model_98b`, 15 rounds | 0, else 1 | row built, `m98b 1`, off, never run |
| | the bank's basement | `m1014/m1014`, 16 shells | 0 | held |
| | the plaza | `fgm148/fgm148_sp` | 5 | held |
| | the dead | `ak74m/ak74`, `kh2002/kh2002`, `g3a3/g3a3`, `aks74u/aks74u`, `aek971/aek971`, `rpk/rpk`, `pecheneg/pecheneg`, `m16a4/m16a4`, `ump45/ump45`, `m249/m249` | 0 | held |
| Comrades | the upper office, two | `aks74u/aks74u` with a Kobra; `ak74m/ak74` with a Kobra and foregrip | 0 | held |
| | the gas sluice | `m1014/m1014` | 0 | held |
| | the dead | `ak74m/ak74`, `aek971/aek971`, `pecheneg/pecheneg`, `m1014/m1014`, `aks74u/aks74u`, `ump45/ump45`, `remington870/remington870mcs` | 0 | held |
| | the dead | `f2000/f2000`, `sg553lb/sg553lb`, `mp7/mp7`, `g36c/g36c`, `p90/p90` | 0 | held: the MP7 on, the other four by a word each (`f2000 1`, `sg553 1`, `g36c 1`, `p90 1`) |
| Thunder Run | the dead at the minefield | `ak74m/ak74`, `kh2002/kh2002`, `g3a3/g3a3` | 0 | held |
| Fear No Evil | none in reach | | | |
| Night Shift | the strike's lookout, two | `m40a5/m40a5` with the night scope | 0 | nothing yet: the guns' plan |
| | the dead | `ak74m/ak74`, `kh2002/kh2002`, `g3a3/g3a3`, `aek971/aek971`, `rpk/rpk`, `saiga20k/saiga_20k`, `pecheneg/pecheneg`, `aks74u/aks74u`, `remington870/remington870mcs`, `m16a4/m16a4` | 0 | held |
| | the dead, out of reach [web] | `svd/svd` | 0 | nothing yet: the guns' plan |
| Rock and a Hard Place | the wrecked Growler | `fim92a/fim92a_sp_valley` | 1 | held |
| | the dead | `an94/an94`, `rpk/rpk`, `m16a4/m16a4` | 0 | held |
| Kaffarov | the pool house | `aek971/aek971`, given back after the M82A3 | 0 | held |
| | the basement armory, five | `scar-h/scar-h`, `f2000/f2000` | 0 | held |
| | the same armory | `usas-12/usas-12`, `m39ebr/m39ebr`, `m27iar/m27iar` | 0 | nothing yet: the guns' plan |
| | the dead | `aek971/aek971`, `ak74m/ak74`, `f2000/f2000`, `scar-h/scar-h`, `rpk/rpk`, `mp7/mp7` | 0 | held |
| | the dead | `m60/m60`, `type88/type88`, `dao-12/dao-12`, `usas-12/usas-12`, `magpulpdr/magpulpdr`, `sv98/sv98` (rarely in reach) | 0 | nothing yet: the guns' plan |
| The Great Destroyer | the jammed door | `m1014/m1014` | 0, else 1 | held |
| | the dead | `ump45/ump45`, `m1014/m1014`, `ak74m/ak74`, `aek971/aek971`, `aks74u/aks74u`, `f2000/f2000`, `mp7/mp7`, `saiga20k/saiga_20k`, `m16a4/m16a4` | 0 | held |
| | the dead, the sewers | `type88/type88` | 0 | nothing yet: the guns' plan |

In his kits and on no floor: M9 (section 4), MP-443 (Kaffarov, slot 9, the car's scene alone), PP-2000 (Kaffarov), M82A3 (Kaffarov, by script): the last three are the guns' plan's.

**Any gun without a row that is not in the guns' plan either: none.** The campaign's 40 guns are the 26 with a row, this M9, and the plan's 13.

Loaded by a level and never the player's [data]: A-91, Glock 18, the .44 Magnum, `rpg7_ai`, `M67_AI`, `Weapon_Dummy`, M26 MASS. An M240B is only ever taken off a friend as the mission fails [web]; it has a row all the same.

## 6. What only the game can say

The films and what passes are in the lane's questions file: the M9 in both trains with `trainpistol 1`, its kick recorded, the forced M1014's Kobra, the M1014 taken by touch.

## 7. A gun off the floor with every slot full (`floorswap`, 2026-12-22)

The owner's wish: a gun off the floor in the hand as fast as his own dropped one. Into an empty slot it was so already (`floorgrab 2`: in the hand by its own body off the floor 28 ms after the squeeze, till the game's own
gun is there). With a gun at both shoulders and one in the third slot, the one he let go of gives its slot. Seen then [mod: Comrades, 2026-12-22 07:04, build 43, an F2000 taken for an AK-74M]:

- his hand was empty for 0.55 s, a gun of a kind never held;
- the gun given up lay there twice for up to 0.9 s, whatever the kind: where he let go of it (the mod's copy) and where the taken one had lain, 0.44 m away (the game's pickup). Then only there: it jumped.

### 7.1 What the game's code does

Addresses as in `bf3_mem.exe`; the running build's are in `src/gamebuild1210.h`.

- The take (008AB870) empties the pickup, puts the soldier's weapon of each slot its entries name into it (008AAED0), gives him what was in it, sets its time left anew (+10Ch) and marks its content changed for the client.
  All in one tick: the taken gun's body is gone at once, long before the gun is drawn in the hand. With "content is static" in its data for that one call it touches nothing of the pickup.
- An entry is 0xC0 bytes: its blueprint, its fittings (+4: a tree of up to seven nodes that lie in the entry itself), its slot, its other slot, the slot it follows (+A8h, +ACh, +B0h), its rounds (+B4h, +B8h). It holds
  nothing outside itself, and is copied by the game's own 00857120 alone, never by its bytes.
- The mark for the client (0170F140, on the pickup's +84h; its writer 0089D890): 1 the place, 2 the flight in, 4 the content, 8 the entries' +BCh, 10h their +ACh and +B0h.
- A pickup lies where its physics body lies (+120h): its update (0089FB90) takes the body's pose over, so the pickup alone can't be moved. The body is a DynamicPhysicsEntity (table 020841B8): slot 21 (00605130) places it, as
  the pickup's own start does (0089D45B) and a soldier's update on the same thread (00894CC0); slot 30 (005C1B60) puts it to sleep or wakes it.
- Once its body sleeps a pickup is updated every 60th tick, or never without a time of its own (00894E00). 011953E0 puts it back to every tick.
- The client's pickup goes through a short ring of states: a content and a place changed in one tick reach it together. Its content is changed at once; its place isn't: it's drawn on its way from the last one it knew
  (00841700, the ring filled by 0084FED0, mixed by 0050D510) [mod: Comrades, 2026-12-22, build 51: 0.07 to 0.18 s].
- **Whether the gun's own turn counts.** A gun the level laid out is drawn turned by its PickupSettings (an M16A4 85 degrees about its length, 3 cm up): 0084A7C0, the client's pose. One that somebody let fall isn't: as a
  soldier's gun becomes a pickup, 008B4180 sets the byte +125h of the server's, the client is told with its first state (written at 0089DC70, read at 00844580 into its own +165h), and 0084A893 asks that byte:
  set, and the gun is drawn by the pickup's place alone. [Read in the running game 2026-12-22 10:55: a fallen soldier's M16A4 has it set on both sides; Rock and a Hard Place's own Stinger hasn't, and no body.]

### 7.2 What the mod does

`floorswap 1` in weapon.txt, on without a line; `floorswap 0` is the game's own swap, as before. `src/floorswap.h` has the rules, `pickups.cpp` (`Put::swap`, `kSwapCode`) the game's side, `floorhands.inl` (`GivenUp`) the hands'.

1. At the take the guns given up are made entries first, by the game's own function, in a made-up pickup of the mod's (`MakeAside`), then the game takes with "content is static" set: he has the gun, and the pickup still has
   the taken one's body. That body is carried in the hand (a kind never held), or put out of sight while the kept draws show the gun in the hand.
2. The gun given up lies on where he let go of it, drawn by the mod.
3. Once the game draws the taken gun in the hand, the entries go into the pickup by the game's own copy, its time starts anew, its content is marked, and its body and then the pickup itself are put where the gun lies
   (`MovePickup`). In one tick, so the client never draws it where the taken one lay. It's a real pickup in that place: X held, a hand's reach and the physics find it there.
4. The mod's copy goes 60 ms after the game's own body is first drawn there (`floorcarry::Watch` counts its draws), so there is always one of it and never one in a second place. From its first draw on that body is drawn
   exactly where the copy lies (`floorcarry::Lies`, each frame: it may fall still), whatever the client's own glide has it at, and after the copy has gone till the client has it there by itself, 0.3 s at the most, then
   handed over in 0.2 s (`floorswap::HeldShare`).
5. The body off the floor is put out of sight only once the kept draws have really been drawn in the hand (`skin::GrabbedDrawn`, `floorcarry::PutUnder`): told at the squeeze, the gun was nowhere for two or three pictures.
6. Everything that asks where a pickup's gun is drawn, or puts one where it should be drawn, asks the mark first (`pickups.cpp`, `Dropped`): the turn and the offset are the level's own guns' alone.

It never waits for good: 2.5 s after the take the pickup gets its gun whatever is shown (3 s by the game's ticks alone), and at once if another gun is taken meanwhile, or the player dies. Every function is checked by its bytes at the start and
called under a guard. Any of them not as read, or a fault: off by itself, said once, and a swap is the game's own again.

### 7.3 As before, or not quite

- The level's own placed pickups (no mark, no body, the slot forced), launchers (their own slot) and the game's own take (X held): the game's way, so the hand waits for the game's gun with every slot full.
- A gun just given up can't be taken again for 0.6 to 1.8 s: till the pickup has it and the client has been told.
- A gun on no shoulder that lies nowhere the mod knows (it was still in the other hand, say): it goes where the taken one lay, once that one is in the hand.
- The M416 and the SMAW given up: the mod keeps no draws of these two, so nothing of them is drawn from the moment the taken gun is in the hand till the pickup has them, about 0.1 s.
- Two guns given up within a tenth of a second or so: the first is out of the picture for about as long.
- `floorgrab` under 2, or its hook not in: the game's own swap, and the pickup is put where the gun lies in the same tick. The hand waits for the game's gun as before.
- New for every take, an empty slot's too: one that comes to nothing shows its gun on the floor again at once (it was out of sight for up to 2 s).

### 7.4 Tested without the game

`pickruntest` R25: the swap on made-up memory laid out as the game's: the order of the calls, the entries, the place; and when it stops short: the pickup gone or with another gun by then, another life, pickups off, a body that
isn't as read, a take that swaps nothing, a fault. `pickruntest` R26: 290 pictures of a swap, the client five frames behind and gliding for ten more, its pose by the mark as the game's: the taken gun in the hand in every
one and nowhere else, the one given up in one place in every one, turned as it lay, never a jump over 2 mm. As build 51 had it the same story shows its double, its way there and its wrong turn; the game's own swap the empty
hand and the double. (R26 passed with build 51's faults: the test's client turned every gun and never glided.) `twoholsterstest` W5, F1 to F7: the word, the rules, the times. `picktest` T26: a pickup's place from the place its
gun is drawn at.
`gamebuildtest` and `pickruntest` R1: the 13 functions as read in both builds' images.

### 7.5 What the game said, and what is still to be seen

Comrades, 2026-12-22, 09:51 to 10:24, build 51, 29 takes with every slot full: the taken gun right in 25 of 25 looked at, in the hand 0.04 s after the squeeze whatever its kind. The gun given up wrong: seen twice for 0.08 to 0.17 s
(the client's glide), and its own body a quarter turn off about its length (the turn taken off a gun the game never turns): on its edge with the magazine in the floor, over on its side within 2 s, sunk for 0.3 to 0.8 s, once
through the table. Repaired as in 7.2 (4, 6), and the gun nowhere for a picture (5).

Build 54, 2026-12-22 12:08, the street outside Comrades' lobby (-268 -0.1 -10), two swaps: the taken gun right in every picture, the one given up in one place, turned as it lay, and sunk: its magazine, grip and stock under
the road from when it came to rest, all of it for 0.2 s once its pickup was there, up again within 1.2 s. The mod's rays (the detail shapes) have that street 2 cm lower than the coarse shape he stands on and the game's own
dropped guns lie on (at rest the same gun -0.12 by the game, -0.14 by the mod; in the garage and the metro both alike), so its body was put into it. Since then a gun at rest gets its pickup 3 cm up and awake
(`floorswap::kUp`): it comes down by itself. And a floor he walks on counts by its coarse shape where that is up to 4 cm higher (`coarseshape::Walked`): what the mod puts down lies where the game's own things do.
The road as drawn is higher still, by some 2 to 3 cm (the magazine of the game's own gun is half in it too): only what's drawn can say that, from the depth picture. Not done.

To see: the same two swaps there: nothing sinking, nothing turning, a magazine let go of on that road; the same on a table and with one still falling; no picture without the taken one.

**The one picture without the gun given up (2026-12-22 13:00:14.824 and 13:00:28.084, build 56, Comrades' street; gone since).** From the take on, the gun given up is still the game's own drawn gun, laid by the mod where it was let go of; 0.3 to 0.45 s later the game stops drawing it (its switch), and from then on the mod draws it from its kept draws (`HostLying`). Those were asked for after the held gun's own draws, or right after the arms' once the game had drawn no gun for two pictures: in the first picture without the game's gun neither came, and the gun lay nowhere for 14 ms in both eyes (so did every other gun of the player's on the floor, at every switch). Now they're asked for right after the arms' draws in every picture, as the loose magazines are, and the gun given up is drawn there beside the game's own of it, at the same place (`hostrules::DrawnBeside`, hosttest h9): which picture is the game's last isn't known before it's over.
