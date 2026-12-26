# Claymores and C4 held and placed by hand

2026-12-21, lane charges; run in the game on 2026-12-22. The claymore on by default since 2026-12-23 (weapon.txt `heldclaymore 0`: the game's own arms and
placing), the C4 off (`heldc4 1`). **A claymore whacked down stands there at once since 2026-12-23: section 8** (`whackdown 0`: as before it; what sections 2 and
3 say of the let-go, the next one and the shot is that first way).

## 1. What the campaign has

- **Claymore:** one place only, Night Shift's mall defence. The kit `UsHumanSpSoldier_SP_Sniper_Claymores` puts `Weapons/Gadgets/Claymore/Claymore` in slot 4,
  selects it, and gives 2. Wave 1 starts once the claymore isn't held any more (missions/nightshift.md).
- **C4:** no kit of the campaign has it (weapons-catalog.md). `Weapons/Gadgets/C4/C4` and its mesh are in the game's files for co-op and multiplayer.
- **The detonators the campaign shows** (Thunder Run's line charge, the train's, Comrades' jammer) are scripted scenes with the game's own arms: not items in a slot,
  not touched here.

## 2. The way (src/chargerules.h, pure; tools/chargetest.cpp; src/charges.cpp run over a made-up game: tools/chargeruntest.cpp)

- A fresh squeeze of an empty hand at the **right chest** (holster.h's left chest egg mirrored) takes a charge; it stays in that hand while the grip is held.
- **Its trigger** puts it on the surface under it, up to 1.7 m further down (the player is seated); **letting go** within 6 cm of a surface puts it there. Let go of
  in the air it is back in the chest. The claymore wants a surface no steeper than 45 degrees; a wall between the eye and it refuses.
- **While the game has the claymore up** (the mall) it comes into the right hand by itself (the left if the right isn't seen), held without a squeeze until the
  first one, and the next comes 0.7 s after one is placed.
- **C4**: any surface within 25 cm; then the clacker is in that hand, its trigger the lever; the C4's other fire is asked of the game.
- The right trigger never fires the claymore from the eye while it's in the hand: `charges::FireNow` lets only the placing's own tap through. A trigger still
  held as the claymore goes away fires nothing until it's let go.

## 3. The placing is the game's own (src/charges.cpp)

The weapon's FiringFunctionData (grenade.h `data::`) is written for one placing: start 5 cm off the surface and 1.5 m/s into it, in the game's shot frame, both delays
0; kept at the place each frame while the head moves; put back 0.15 s after the count drops. Written only if the vtable and the launch look like a charge's
(0.2 to 15 m/s), put back only if it still holds what was written. If it can't be steered the game's own placing is asked instead (it lands about a metre ahead) and
the log says why.

Asked by the Fire when the claymore is up, by key 3 when a gun is. What key 3 does in play isn't measured, so both are handled: if the count drops the key placed
it; if slot 4 has only come up for 0.6 s the Fire is pressed and the gun's key after it. Given up after 3 s.

With a gun up the hands and the gun in them stay as they are from the key till the game draws the gun again (4.5 s at most): the grenades' own way through a
throw (`charges::ViewHands`, read by grenades.cpp's `ThrowViewHands`, `BridgeSwitch` and `BridgeMs`), the claymore's slot hidden from the hands and the holsters
meanwhile, its own first-person draw left out. The log then has the grenades' "Grenade: through the game's own throw the hands are drawn as they hold ..." lines
for a claymore too, and "Charge: the gun drawn again 0.xx s after the charge's key". Not placed while the game's grenade throw is under way.

The mod's copy stands at the place until the game's is out.

## 4. What's drawn

- The player's own hands: empty hands' carried gear (emptyhands.h `kGear`, found by their blueprints, only with the word on: `charges::GearOff`).
- The claymore: the game's own draw (8124 from 0, depth 8124 from 8124) kept as the game drew it and drawn after the arms (skin.cpp `DrawCharge`), as the M67 is.
  The first frames, before the game has drawn it once, show the game's own arms.
- **The holds are the game's own**, read offline from its animation packages (src/chargeposes.h; the packages by `gamesounds --ant`, tools/chargeposes.py,
  then tools/chargefit.cpp `--ease`). As the packages have them they go up to 19 mm into the claymore and 12 mm into the clacker, with fingers up to 12 mm in
  each other, so each is eased, for the Marines' gloves and for Dima's hands apart: the thing moved in the hand and the fingers opened and swung no more than it
  takes. Measured whole afterwards (`--checkown`; tools/chargetest.cpp O) nothing is deeper than 1.5 mm in any of the 16, nor with the clacker's lever a quarter, half and three quarters in. They are the game's holds in kind, not to
  the millimetre: the thing sits up to about 2.5 cm from where the game has it, a joint up to 28 degrees more open:
  - the claymore: IdlePose has both hands on it, one at each end; each hand's own is that hand's hold here;
  - the C4's block: its second IdlePose, in the right hand. The package has the block 5 to 6 cm off the palm (its own bone at rest), so it's brought to the
    palm along the way it faces: how it lies in the hand is worked out, not read. Its receiver and wires are on the palm's side and its flat back away, so the back
    goes on the surface (`Standing`, chargerules.h);
  - the clacker: its first IdlePose, in the right hand, its ten bones where that pose has them; its Fire is the squeeze, the lever 18 degrees in with the
    fingers. The trigger turns the lever and the fingers between the two;
  - the left hand's on the C4 and the clacker, which the game never has there, are the right's mirrored, measured the same.
- `chargehold fit` is the claymore's hold fitted before that (src/chargerows.h: by its end, fingers across the front, thumb across the back); `chargehold live`
  the game's own right hand as drawn, read live, to compare with the first.
- The C4's block and clacker are one mesh (`c4_1p_mesh`): the colour pass 7239 from 0 and 8070 from 7239, the depth pass 15309 from 15309 for both, its bone 0 the
  block and 1 to 10 the clacker's. The one not held gets no bone (nothing of it shows).

## 5. Words

| word | what |
|---|---|
| `heldclaymore 0/1` | the claymore by hand (1) |
| `whackdown 0/1` | whacked down it stands there at once, the shot from the hand: section 8 (1) |
| `whackstart <cm> <degrees> <m/s>` | that shot's start back from the spot, its way's steepness, its speed (10 75 1) |
| `chargesolid 0/1` | the claymore in the hand never in what it's pushed at, in the picture: section 8 (1) |
| `heldc4 0/1` | C4 by hand (0; does nothing in the campaign: no slot has one) |
| `chargehold game/fit/live` | the game's own hold (default), the fitted claymore's, or the game's own right hand as drawn now |
| `chargetest take <left/right> [c4]`, `place`, `back` | a film with nobody in the headset, `standin 1` on: once per read of the file |

## 6. In the game: what to run

1. A save at Night Shift's mall defence. The log: "Charge: the claymore in the right hand (the game has it up; 2 carried)", then
   "Charge hold: ...".
2. Trigger over the floor: "put at (...)", "placed by the game 0.xx s after it was asked (1 left)", "the game's data put back". The mine must stand where the copy
   stood, not turn or jump.
3. The second by letting go against the floor. Then wave 1 starts as ever.
4. Nobody in the headset: `chargetest take right`, then `chargetest place`.
5. `heldclaymore 0`: the game's own arms and its own placing, unchanged.

Open questions for the game: build\handover\army_1221\questions_charges.md.

## 7. Not done

- The C4's and the clacker's draws have never run: no campaign level gives a C4, so its mesh is never drawn there for the mod to keep. Their holds, parts and
  rules are tested offline only (tools/chargetest.cpp O, tools/chargeruntest.cpp E).
- A grenade thrown while a charge is being placed (under a second) isn't refused; the other way round is.

## 8. Whacked down, it stands there (2026-12-23: src/whackdown.h, minefind.h, whackrun.cpp, whacksee.h; tools/whackdowntest.cpp, chargeruntest.cpp F)

### Why the first way lost them

On 2026-12-22 two claymores whacked down while crouched were never seen again (the game's small blue marks alone), a third, put down by the trigger, stood
there. Read in the game's own code (bf3_mem.exe's addresses):

- **The start written was never used.** The shot's place is made by 011EE6F0: the data's InitialDirection as a look-along, its InitialPosition as the place, times
  the weapon's shot frame. But with ForceSpawnToCamera on (+0xBD, as the claymore's data has it) 011EE6F0 leaves the InitialPosition out and 00A60590 takes
  00A5CB30's place instead: the camera's. The mine began at the player's eye.
- **A mine that attaches casts a ray first.** ExplosionPackEntity's start (00A14200; the client's the same at 010D4B70) has 00A13C60 cast from the mine's start 3 m
  along its own forward, which is the shot's InitialDirection; what that meets at no more than 45 degrees it's fixed to at once (00A11980). The direction
  written was the game's aim. Else it falls, and is fixed where it touches something (00A12C00), never on its owner.
- Crouched, at the log's aims (-0.33 and -0.38 rad), the ray from the eye meets the floor 2 to 3 m ahead or just misses it and the mine falls from the eye;
  either way never at the hand. Not proven in the running game: where those two mines really were (the log's new line tells it for each one from now on).
- How it stands (00A0B520): at the point met, up the surface's normal, its front the mine's own forward laid level and made square to it.

### The cure

For the placing alone, put back after it: ForceSpawnToCamera and SpawnVisualAtWeaponBone 0 (as the thrown M67's, whose start is then the written one: filmed
2026-12-16), InitialPosition 10 cm back from the spot along a way 75 degrees down that has the held claymore's own level heading, that way as InitialDirection,
1 m/s along it. The game's own ray then meets the spot itself within the step that makes the mine, turned as it was held, from any stance; if the ray should
miss, the mine falls the last 10 cm onto the same surface.

### What the player gets

- **Whacked** (0.3 m/s or more into a surface no steeper than 45 degrees: floor, table, crate, stair; or touching at 0.05 m/s): put down in the picture before it
  would go in. Only the hand's own way counts, never the floor coming up as he crouches (after that it takes a push of 3 cm); and it has to have been 5 cm clear
  first. Set down slower than 0.05 m/s: put down once the hand has gone 5 mm on from the first touch. A steeper surface or a wall: it stays in the hand, one light
  buzz a touch.
- **In the hand it goes into nothing:** pushed at a wall, a floor or a table it stays on it in the picture, the hand and its arm with it, however far he pushes
  (whackdown.h KeepOut; the game's casts from where it's drawn, one more a frame, square on to the wall it's at). Past the wall's end it's with the hand again
  within a few pictures. The hand's real place still decides the whack.
- **The same picture:** the mod's copy stands there as the game's will, the hand is empty, a buzz and the knock (the game's own gun let fall on that ground).
- **The next one** in the hand 0.05 s later or as soon as that hand is clear of the one just put down and 5 cm off its surface (never inside it: lifted straight up
  at 1 m/s 0.3 s), held till the grip has been opened and closed again. Placings the game hasn't done yet wait their turn (its Fire
  takes 0.1 s, its own pace between two up to 0.6 s); the copies stand meanwhile, up to four.
- **Refused before anything is shown** if the game is busy or its shot can't be started at the hand (its eye, aim or data not known): it stays in the hand, one
  light buzz, the log says why. How far the spot is from the game's eye doesn't matter (a landing, stairs, one that waited its turn while he walked on).
- **Let go of higher up** (to 1.7 m): it falls, turning upright, knocks and stands. At the right chest: put away. Nothing within reach: back in the chest.
- **The trigger** puts it on what's under it, as before, at once.
- **After the last one** the hands stay the player's own and empty till his gun is drawn (0.4 s of the game's own arms before).

### The copy and the game's own

The standing claymore is another mesh than the one in the hand (claymore_projectile_mesh), the same shape 1.4745 times as large, its origin on the surface and its
feet's tips 1.2 cm under it: both meshes read vertex for vertex. The copy (the hand's mesh) is drawn at that size and place, so it grows as it leaves the hand.
It goes once the game's own is found (minefind.h: the entity made of the shot's ProjectileData in the server's world and the client's, a few hundred entities
looked at a frame, its class's list alone once learned) and its draw (1086, 432 or 48 indices, by its buffers' sizes) has been seen in both eyes two pictures
running (more of them than stand already within 75 degrees of his look; 0.4 s after it's found any). It's looked for 3 s, 400 entities a world a frame, read in place
(0.04 ms offline; the log's line has the game's). Till then it stays; if the game's own is found and then gone (gone off), it goes with it. The log's line for each, once:

    Charge: the game's own claymore 2 seen in both eyes, the mod's copy gone, 0.21 s after it was put (1 stood before it): the server's at (...), 3 mm from the
    spot, turned 0 degrees from the copy, fixed; the client's at (...), 3 mm from the spot, turned 0 degrees from the copy

A load ends them all: as a world's pointer goes null or is another's, every copy and all that was found goes with it.

The game keeps two of a player's claymores out at a time by its data (MaxCount 2); a third put down is expected to take the first away.
