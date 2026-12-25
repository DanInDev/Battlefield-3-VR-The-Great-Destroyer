# Can our server throw a grenade from the hand? (#62, the server half of #54) — yes, 2026-12-15

Measured 2026-12-03 on our own unlisted, passworded VU server alone (MP_Subway, TeamDeathMatch0, **no player joined**, started headless
by `server\vu-server.ps1 start -Headless`), with the research commands in `server/mods/bfvr-sync/ext/Server/grenadelab.lua` (RCON
`bfvr.grenade ...`; `bfvr.grenade later <command>` runs it on the next `Engine:Update` instead of in the RCON callback).

## The thrown gadgets are shots too (2026-12-20, #97)

`bfvr.grenade find <unlock>` (the lab's find on any unlock) on our server, the sim bench joined: each placeable or thrown gadget is a hold-and-release
shot with a projectile, as the M67 is, so the same write (speed, start, `forceSpawnToCamera` off) can throw or set each from the hand.

| Unlock | holdAndRelease (max hold, power min-max, per s) | Shot: initialSpeed, spawnDelay, inheritWeaponSpeed | Projectile, its data |
| --- | --- | --- | --- |
| `Weapons/Gadgets/Medicbag/U_Medkit` | 10, 1.0-2.0, 0.1 | (0 0 5), 0.26, 1.0 | `Medicbag/MedicCrate_Projectile`, SupplySphereEntityData |
| `Weapons/Gadgets/Ammobag/U_Ammobag` | 10, 1.0-2.0, 0.1 | (0 0 5), 0.26, 1.0 | `Ammobag/Ammobag_Projectile`, SupplySphereEntityData |
| `Weapons/Gadgets/C4/U_C4` | 10, 0.0-1.0, 0.5 | (0 0 4), 0.30, 0.4 | `C4/C4_Projectile`, ExplosionPackEntityData |
| `Weapons/Gadgets/Claymore/U_Claymore` | 10, 1.0-2.0, 0.1 | (0 -2 1), 0.35, 0.0 | `Claymore/Claymore_projectile`, ExplosionPackEntityData |
| `Weapons/Gadgets/M15/U_M15` | 10, 1.0-2.0, 0.1 | (0 -2 0.1), 0.45, 0.0 | `M15/M15Projectile`, ExplosionPackEntityData |
| `Weapons/Gadgets/RadioBeacon/U_RadioBeacon` | 3, 1.0-1.75, 0.25, delay 0.75 | (0 0 0), 0.30, 0.0; position (0 0 0.2), direction (0 1 0.1) | none, VehicleProjectileEntityData |
| `Weapons/Gadgets/T-UGS/U_UGS` | 3, 1.0-1.75, 0.25, delay 0.75 | (0 0 0), 0.27, 0.0; position (0 0 1.5) | none, VehicleProjectileEntityData |
| `Weapons/Gadgets/M224/U_M224` (the mortar) | 10, 1.0-2.0, 0.1 | (0 0 0), 1.60, 0.0; position (0 0 1.5) | none, VehicleProjectileEntityData |

(initialPosition (0 0 0) and initialDirection (0 0 1) unless said.) The bags and C4 are thrown (5 and 4 m/s ahead); the claymore and the M15 are
dropped at the feet (2 m/s down); the beacon, the T-UGS and the mortar are made where they stand (no speed, a vehicle's projectile data: set, not
thrown). (`U_T-UGS` and `Mortar/U_Mortar` aren't the names.)

**The medic bag steered (the sim bench, 2026-12-20):** given to slot 4, held by the right grip, thrown by the trigger (the game's own fire; it then
goes back to the primary, as BF3 does after a throw; the bag's count stays 1/0). The lab's watch (its hook now takes `SupplySphere` and
`ExplosionPack` data too) saw `factory: SupplySphereEntityData made ServerSupplySphereEntity`, followed every 0.1 s:
- stock (0 0 5): `t=0.30 pos (-258.761 65.385 -506.517)`, `t=0.40 pos (-258.332 65.026 -506.774)`: 0.50 m per 0.1 s, 5 m/s; landed 2.6 m out at 0.6 s.
- written (0 3 15) (`bfvr.grenade find <the medkit's unlock>`, then `speed 3 15`): `t=0.30 pos (-256.185 66.285 -508.063)`, `t=0.40 pos (-254.900
  66.226 -508.836)`: 1.50 m per 0.1 s, 15 m/s; it rose first and landed about 11 m out at 1.0 s.
So the M67's way (write the shot just before the player's own throw, put it back after) throws a bag at the hand's speed too: gadgetrules'
`LetGoBag` has its server half. Not tried: the start (initialPosition with forceSpawnToCamera off, as the M67's) on a bag; the C4 and mines.

**Bench pitfall found on the way:** `together-bench.ps1 sim` waits for its script's end (up to 120 s), and what a script left held stays held after it,
so hold with a short script (`'0 right squeeze 1'`) rather than a long last step. A gadget's throw by the trigger puts the primary back in hand at
once, so a second pull fires the rifle: read the server's count before taking a missing entity for a missing throw.

**Thrown by hand (2026-12-20, the sim bench, #97):** `src/bagthrow.h` and `hands_bagthrow.inl` hold the bag while the grip is, and a let-go sends
`throw <seq> ... 1` (the seventh word: a bag's). `grenadethrow.lua` writes the speed and spawnDelay 0 into the carried bag's shot, puts the stock back
(0 0 5, 0.26, delay 0) 1 s later. The scripted right hand swung forward 0.3 m up and 0.55 m on in 0.15 s and opened: throw at 5.4 m/s, written in 31 ms,
and the watch saw the bag leave at 0.47 m per 0.1 s level then fall (the written (0 2.58 4.73)); held still and opened: it left at 0 m/s and fell straight
down; opened at the right shoulder: no throw, key 1 drew the rifle. Two findings: the server's `currentWeapon` still named the rifle 2 s after the bag
was drawn (a first try wrote the M67's shot), so the client says which kind it throws and the server looks among the soldier's weapons; and a bag swung
forward was the quick knife's thrust of an empty hand till the hand's held item counted (qte's Carry::item, `g_itemHand`).

**The start at the hand, C4 and the mines (2026-12-20, later):** the kind is the throw line's seventh word now (bagthrow's `GadgetOf`: 1 the medic bag,
2 the ammo box, 3 C4, 4 the claymore, 5 the M15), and the gadgets' start is written as the M67's (initialPosition, forceSpawnToCamera off), their own
values saved before the first write and put back. Two bags let go at rest from hand offsets 1.17 m apart (1.0 sideways, 0.6 forward) were made 1.16 m
apart: the start is the hand's. A claymore let go (a mine is never thrown: `SetDown`, sent at 0 m/s) was made at the hand, an ExplosionPack, and fell
1.6 m straight to the ground; the M15 the same. **C4 not thrown on the bench:** given into slot 5 of the Assault soldier and drawn by the hand, the write
went through but the game kept the C4 in hand for the mod's fire, the sim trigger held 0.7 s and a real click alike (the claymore and the M15, given the
same way, left). Not looked into further: try it in a real Support kit. Also tried and ruled out: C4 in slot 4 instead of 5, the server's ammo and pouch
off, the hand not gripping it, `gadgethand 0` (the game's own C4, not drawn at the glove): a click left it in the hand each time. **And a real Support
kit's own C4** (the plain bench, deployed as Support from the deploy screen: the kit buttons under "DEPLOY AS" at x 620, 664, 708, 752 of 1920, y 690
of 1080; Support's loadout M249, M1911, ammo box, C4): key 4 drew it (`C4/C4 1/2`), and neither an 80 ms click nor the left button held 1.5 s threw it, the
mod's log saying nothing of it. So it isn't the given gadget nor the mod's hand; what the game wants for C4's throw is still open.

**C4's throw found (2026-12-23): the aim button.** Its fire (fire logic 5) is the detonator's, so every try above pressed the wrong button. The plain
bench, C4 given into slot 5 and drawn by key 4: fire held 400 ms left `C4/C4 1/5`; aim held 400 ms made it 1/4, aim held 1.2 s 1/3, each a new grenade
entity on the server. The mod's throw now holds the aim button for C4 (`bagthrow::ThrownByAim`, input.cpp's ThrowStep) and fire for the rest. On the sim
bench (`tools\scenarios\c4.txt`): thrown by the hand at 5.6 m/s and written into its shot by the server; a second let go still, half a metre ahead,
then the VR trigger: set off, the thrower killed. The C4 stays drawn in the hand after a throw while any is left.
Its flight as the server had it (`bfvr.grenade watch`/`track`, the pack from the soldier's place, in metres; the same day): swung, the line (0.00 2.59 4.74)
m/s from the hand 0.30 right, 1.05 ahead: first seen 1.28 ahead, 0.30 right, 1.78 up, then 2.07, 2.55, 3.02, 3.50 ahead each 0.1 s (4.75 m/s), its top
2.03 up, stuck to something 5.12 ahead. Let go still: seen 0.58 ahead, 0.30 right (0.40 left with the hand there), 1.39 up, straight down to the ground in
0.6 s. Near a wall 1.5 m ahead one let go still was on the wall at once, not at the hand (the game's planting: below). An aim already held as C4 is let go would
swallow the throw's press; none can be in play (the left trigger never sends aim with the mod's hands on, input.cpp), only weapon.txt's test word "zoom 1".

**The game plants a C4 on a surface near the hand (2026-12-23), and how a let-go gets round it.** A pack let go with something up to about 2 m away along the
shot's direction is on it at once, whatever its speed: 1 m from a wall, on the wall 0.03 s later; the direction pointed down, on the ground; up and back, on
the ceiling. A second one at the same place falls from the hand (the first is in the way), which hid it. The direction's length changes nothing, and the
direction turns the speed with it. So `grenadethrow.lua` looks round the hand with `RaycastManager:CollisionRaycast` (it works on the server), turns the
direction to a side with 3 m free, ahead if it is, and turns the speed back by as much. Measured, a wall 1.0 to 1.4 m ahead, the direction turned 90 degrees:
let go still five times, from the hand (0.53 ahead, 1.39 up) straight to the ground each time; thrown softly, 0.65 ahead at 0.03 s, 1.11 at 0.3 s, then on the
wall where it met it. With nothing free on any side (a closet) it takes the freest, and the pack may still jump to it. For such tests use the server's
position (`bfvr.grenade watch`), not `bfvr.sync report`'s feet, which are up to seconds old.

**The mortar (2026-12-24):** its fire (120 ms is enough) sets up `m224_deployed` 1.5 m ahead of the player's facing and puts the player at it; E leaves it. It
needs flat, free ground there, and the game draws a yellow outline where it would stand; without it nothing happens and the mortar stays in the hand (one
spot refused it facing (-0.97, 0.24) and took it at (-0.85, -0.53); one already standing there refuses the next). It has no shot, so nothing is written:
letting go presses fire (`bagthrow::WrittenByServer`). 11 of 11 tries in as many lives, 5 let go of and 6 by the trigger, sat at for up to 12 s.
One client crash the first time, before the mortar had its row (C0000005 reading 0 at `vu.exe+318721`: `mov eax,[ecx]`, ecx from `[ebx+1C4h]`, in the function
at 0x718700; the stack's next `+139BD5D`, `+C16DF1`, `+CC7020`), about 5 s after it was set up. It never came again. **Whose code it is (2026-12-24, read in the client's image):** the function is
a virtual one of `ClientVehicleDeployWeapon` (its table's type entry at 0x20A4690), the mortar's own weapon; it takes the object at its +1C4h without asking
whether there is one, in a step it takes while +7B0h is set. So the deploy weapon was still stepped after what it points at was gone. The game's own code, and VU has
a hook of its own at the function's start (`jmp` at 0x718700): not patched by us.

**The radio beacon (the same evening):** the mod's 120 ms fire (three times, the beacon drawn at the glove and written) and the sim trigger held 1.4 s
placed nothing; a real 80 ms click a little later placed it (the stock shot: a VehicleProjectile made at the eyes' height that didn't fall, the rifle back
in hand). Not settled what differed (the beacon had left the glove by then; the stock hold delay 0.75 was back). (Settled 2026-12-23, below.) The lab's watch now also takes
blueprints under `Gadgets` (their vehicles).

**Why the game refuses the beacon (2026-12-25, found; read in `vu_mem.exe`, measured with weapon.txt `placelog 1`).** The beacon, the T-UGS and the mortar are
`VehicleDeployWeaponData` (the weapon data's `customWeaponType`; RCON `bfvr.grenade rules [unlock]` reads it), and `ClientVehicleDeployWeapon` and
`ServerVehicleDeployWeapon` share one check, `0x704C10`, asked every frame while the gadget is out and again at the fire:

| | radius | ray down | flatness | clear sky | preview | neutral area only |
| --- | --- | --- | --- | --- | --- | --- |
| beacon | 0.10 | 3.1 | 0.5 | no | **no** | no |
| T-UGS | 0.10 | 3.1 | 0.5 | no | yes | no |
| mortar | 0.22 | 3.1 | 0.5 | yes | yes | yes |

- All: inside the combat area, ground below the start, not steeper than the flatness, and that ground not a soldier or a vehicle.
- `UsePreview` on: a thin box (the radius) at the place must touch nothing, the first time with nobody left out (so never on the player's own feet).
- `UsePreview` **off (the beacon)**: the ray starts 10 cm over the player's feet, and **a box of the beacon's own size, 0.70 x 0.70 x 1.80 m from 20 cm over
  the ground, round the player's own feet and stretched out to the place, must touch nothing** (the player left out). So a wall, a crate or a shrub within
  35 cm of the player refuses it wherever it is aimed, and a place further out only makes the box longer. Shrubs count: the bench's spawn is in a planter.
- The server asks its own check at the start written for the shot and goes by that alone: a "no" of the client's didn't stop it.
- The fix: for a throw by hand our server writes `usePreview` on with the shot (0.2.35, put back with it), and the mod asks for a man's room (someone spawns
  there) at the place itself, or the nearest within 50 cm, before it throws (`src/placespot.h`, `src/placecheck.cpp`).
- Bench: at one spot (-268.4 60.1 -567.5) every click was refused, and the hand's beacon stood at the hand (0.30 m right, 0.68 ahead). A second beacon within
  about 5 s of the first leaves neither standing (only the bench's `ammo fill` makes that possible).

**The beacon and the T-UGS by hand (2026-12-23; the reason above, found since).** An 80 ms click (or the mod's fire) places both, but the game often refuses. Refused,
the gadget stays in the hand, its count unchanged. The game's own click with nothing written is refused as well (ten in a row at one spawn; the bench's client, never an unmodded one). The T-UGS
stood 9 times of 10 walking down a street in 2 to 3 m steps, and never while the soldier was wedged against an obstacle; the beacon was refused at
half the spawns or more (4 of the last 6), at places where a T-UGS stood. Ruled out: the button, the press's length, the look, the wait after the draw, the mod's hand
(`gadgethand 0`), the squad, open sky (it stood with something 3.7 m overhead, was refused with 26 m free), and the place alone (one fixed spot
refused it in one life and took it in the next). Don't read the firing data field by field over RCON to look further: it hung the server. Both are
vehicles (`ServerVehicleEntity`, `radiobeacon_projectile`, `t-ugs_vehicle`; `bfvr.grenade near` lists them), stood upright on the ground straight below the
shot's start: the T-UGS's stock start, 1.5 m ahead at the eyes, stood it 1.58 m ahead at the feet's height. A written start is kept to the centimetre
across: (0.30 left, -0.30 up, 0.60 ahead) stood it 0.30 left, 0.68 ahead, 0.00 up; (-0.40, -0.80, 0.80) at -0.40, 0.88, 0.00. So they're let go of as the
mines are (`bagthrow::SetDown`), the server's list two longer. A new `give` doesn't refill a placed one: `bfvr.sync ammo <player> fill` does (a bench
command). The mortar is held by neither hand and stays out.

## Answer (2026-12-15, the bench: a real player's throw steered) — the way #54 throws

**Our server steers a real player's own grenade exactly: its speed, its direction and where it starts.** On the bench (our server windowed, the
bench client joined as Morsien, US Assault), the M67 put in the hands (`bfvr.sync give Morsien Weapons/M67/U_M67 6`) and thrown by the game's
own fire (a click), with the shot's data written just before (`server/mods/bfvr-sync/ext/Server/grenadethrow.lua`, RCON `bfvr.throw`):

- The data: `WeaponFiringData` is the container to `MakeWritable` (the shot is a struct inside it: `lab.shot:MakeWritable()` was nil).
  `holdAndRelease`: maxHoldTime 9999, min and max power 1.0, delay 0.5; the shot: speed (0, 3, 18), spawnDelay 0.17, forceSpawnToCamera true.
- Found: the grenade is a `ServerGrenadeEntity`, seen by the `EntityFactory:Create` hook (made at the origin, placed after) and by
  `EntityManager:GetIterator('ServerGrenadeEntity')`; followed every 0.1 s (`bfvr.grenade watch`, `track`).
- **Speed:** the default throw left at 18 m/s forward (1.8 m per 0.1 s), and 36 written gave 3.6 m per 0.1 s; it landed about twice as far
  (~16 m, ~33 m). Raw: `g3 t=0.10 pos (-279.340 61.967 -566.068)`, `g3 t=0.20 pos (-277.897 62.104 -564.993)` (18); `g5 t=0.10 pos
  (-277.897 61.967 -564.993)`, `g5 t=0.20 pos (-275.010 62.104 -562.842)` (36). The vertical follows 9.8 m/s².
- **Direction:** a velocity written in the soldier's own axes (left, up, forward) flew so in the world: forward (0.802, 0, 0.597), (0, 3, 10)
  written, measured 0.574 / 0.819 m per 0.1 s (5.74, 8.19 expected); (6, 3, 8): measured 0.950 / 0.312 (9.51, 3.11 expected). The shot's
  +x is the soldier's left (Frostbite's `LinearTransform.left`, (f.z, 0, -f.x)).
- **Start:** `initialPosition` is ignored while `forceSpawnToCamera` is true; with it false, 1 m left moved the start by (0.597, -0.802),
  1 m right by (-0.597, 0.802), 1 m ahead by (0.802, 0.597): exactly the offset.
- **Restore:** `Morsien threw (M67 1 -> 0)`, then `put back (thrown)` 0.5 s later; `bfvr.throw state` reads 18 forward, spawnDelay 0.17 again.
- **The whole pipe** (weapon.txt `throwtest`): the mod puts the M67 in the hands (G), serves the throw on the pose bridge, the client Lua sends
  it (`bfvr:sync:throw`), our server writes it and answers (`bfvr:sync:throwready`), the mod fires: `Grenade: throw 2 written into the M67's
  shot by our server after 109 ms: the game's throw fired`, and the grenade left at the velocity sent (above).
- **Not seen:** a pitched aim (the bench aims level: `authoritativePitch` positive up is assumed in `toShot`); another player throwing in the
  write's window (it would fly the same way: the shot is every M67's); the client's own drawing of the throw (its prediction).

Tool notes: `bfvr.grenade track`'s RCON answer comes back as one line, so a per-line filter hid the path; match the joined text. A `find` before
anyone had spawned left the shot unread (now read again on each `find`).

## Answer (2026-12-03, second run: windowed)

**Our server can make the M67's grenade at a place of its choosing, in all seven ways; setting the made grenade's velocity crashed it.**
Started **without** `-Headless` (`server\vu-server.ps1 start`, a server window), still **no player joined**, after the level loaded
(serverInfo `AcceptingPlayers`):

```
OK the M67 data's explosion: VeniceExplosionEntityData CreateEntity(VeniceExplosionEntityData, transform): VeniceServerExplosionEntity Init(Realm_ClientAndServer) done
OK 2770 spatial entities looked at ServerCharacterSpawnEntity x2, the first at (-280.759 59.907 -509.634)
[blueprint] OK CreateEntitiesFromBlueprint (blueprint): 1 entities ServerGrenadeEntity (spatial)
[bpnet] OK CreateEntitiesFromBlueprint (bpnet): 1 entities ServerGrenadeEntity (spatial)
[bpt] OK CreateEntitiesFromBlueprint (bpt): 1 entities ServerGrenadeEntity (spatial)
[bpobj] OK the blueprint's object: GrenadeEntityData (the shot's data) CreateEntity(GrenadeEntityData, bpobj): ServerGrenadeEntity ServerGrenadeEntity (spatial)
[data] OK CreateEntity(GrenadeEntityData, data): ServerGrenadeEntity ServerGrenadeEntity (spatial)
[datanet] OK CreateEntity(GrenadeEntityData, datanet): ServerGrenadeEntity ServerGrenadeEntity (spatial)
[datat] OK CreateEntity(GrenadeEntityData, datat): ServerGrenadeEntity ServerGrenadeEntity (spatial)
OK ServerGrenadeEntity: Init(Realm_Server) done
```

So the first run's empty world was **`-headless`** (or commands sent before the level loaded: the same commands sent while serverInfo still
said `ConnectedToBackend` answered "no M67 data loaded" and 0 entities): no player is needed for server Lua to make entities.

The next command, `bfvr.grenade push` (`PhysicsEntity(entity).velocity = ...` on the Init-ed `ServerGrenadeEntity`), **crashed the server**
(VU's crash dialog and a new dump in `%LOCALAPPDATA%\VeniceUnleashed\dumps`, outside the repository). The first run's crash came on a command
that made, Init-ed **and pushed** in one go: both crashes had this write in common, so the hot reload is no longer the suspect; the cast to
`PhysicsEntity` of an entity that may not be one is. Two crashes on one issue park it (docs/UNATTENDED.md). Not yet seen: whether the made
grenade falls and explodes (its 0.1 s track was lost with the server), and whether a client sees it.

Next, each without writing to a live entity: (1) init only, then `track` for 4 s: does it fall, and explode at 3.6 s? (2) the speed from the
data: a copy of the `GrenadeEntityData` with `initialSpeed` set to the throw's speed and the transform along the velocity (as the engine
makes a shot); (3) the lab's soldier throwing (`bot`, `fire`), with `speed` steering the shot.

## The first run (2026-12-03 night, headless)

**Not answerable on our server as it was run (headless, no player joined): there, Lua made no entity and saw none.** `EntityManager`
answered nil for the M67's projectile in seven ways, **and for the control too** (the M67's own explosion entity), whether called in the
RCON callback or on the next frame; a walk of every entity on the loaded level found none. The level's data is loaded (the M67's is read
below), its world apparently not.

Two things set this run apart from the bench, and they weren't separated: **no player joined**, and **`-headless`** (`vu-server.ps1 start
-Headless`; the bench starts the server without it, and VU's docs describe the flag only as "without creating any windows"). The first fits
what this server did before (docs/TOGETHER.md, "Bots": fun-bots spawns only once a player has joined, and bots spawned by hand on the
empty server crashed it); `VR_Stand` (CreateSoldier) is made on the bench, which has both a player and no `-headless`.

So whether the server can throw a grenade, or steer a player's own throw, is for the bench (a client joined, which takes the focus). Not
tried here: a soldier of the lab's own (`bfvr.grenade bot`, made as `VR_Stand` is), the documented crash's road with no player joined.

What this does **not** show: that a grenade can't be made with a player on the server (or without `-headless`). The seven ways may work
there.

## The M67's data (read on the server, `bfvr.grenade find`)

```
OK Weapons/M67/U_M67: SoldierWeaponUnlockAsset shot: initialPosition (0.000 0.000 0.000), initialDirection (0.000 0.000 1.000), initialSpeed (0.000 3.000 18.000), spawnDelay 0.17000000178814, inheritWeaponSpeedAmount 0.0 projectile blueprint: Weapons/M67/M67_Projectile (ProjectileBlueprint) projectile data: GrenadeEntityData   initialSpeed 350.00, timeToLive 3.60, detonateOnTimeout true, gravity -9.80, collisionSpeedMultiplier 0.30 Weapons/Gadgets/M67/U_M67: not loaded Weapons/M67/U_M67_Grenade: not loaded
```

- The path: `SoldierWeaponUnlockAsset.weapon` -> `SoldierWeaponBlueprint.object` (SoldierWeaponData) -> `.weaponFiring` (WeaponFiringData)
  -> `.primaryFire` (FiringFunctionData) -> `.shot` (ShotConfigData) -> `.projectile` / `.projectileData`. Loaded on a multiplayer level
  with no player.
- A throw leaves at 3 m/s up and 18 m/s forward in the shot's frame (the camera's), after 0.17 s; the fuse is 3.6 s, gravity 9.8 m/s².
  `GrenadeEntityData.initialSpeed` 350 is not the throw's speed: the shot's vector is. The ProjectileBlueprint's object is the shot's
  GrenadeEntityData instance (`bpobj` below). Its explosion is a `VeniceExplosionEntityData`.

## What was tried (raw RCON answers, the RCON multi-word answer printed on one line)

All from (0, 300, 0) towards (6, 4, 0) m/s, a transform along the velocity. The first two lines came from the lab's first version
(one mode word, `data` or none; the made entity's Init and velocity in the same command), the rest from the committed code:

```
OK CreateEntitiesFromBlueprint: nil
OK CreateEntity(GrenadeEntityData): nil
[datat] OK CreateEntity(GrenadeEntityData, datat): nil
[datanet] OK CreateEntity(GrenadeEntityData, datanet): nil
[bpt] OK CreateEntitiesFromBlueprint (bpt): nil
[make bpnet] OK CreateEntitiesFromBlueprint (bpnet): nil
[bpobj] OK the blueprint's object: GrenadeEntityData (the shot's data) CreateEntity(GrenadeEntityData, bpobj): nil
```

The control and the next-frame runs (attempt 2, after the verifier of 29bfdb8 asked for a control):

```
[boom] OK the M67 data's explosion: VeniceExplosionEntityData CreateEntity(VeniceExplosionEntityData, transform): nil
[spots] OK 0 spatial entities looked at
OK later spots: 0 spatial entities looked at boom: the M67 data's explosion: VeniceExplosionEntityData | CreateEntity(VeniceExplosionEntityData, transform): nil later boom 0 300 0: the M67 data's explosion: VeniceExplosionEntityData | CreateEntity(VeniceExplosionEntityData, transform): nil made from (0.000 300.000 0.000) at (6.000 4.000 0.000) (7.21 m/s): CreateEntitiesFromBlueprint (blueprint): nil later throw 0 300 0 6 4 0 blueprint: CreateEntitiesFromBlueprint (blueprint): nil
```

(`spots` walks `EntityManager:TraverseAllEntities` and counts every entity it's given: 0. The `0 spatial` wording is the code's.)
fun-bots' own `EntityFactory:Create` hook passes `GrenadeEntityData` and explosions through untouched (the verifier read it), so it isn't
what returned nil. VU's docs (docs.veniceunleashed.net, read 2026-12-02) give no example that makes a projectile, and no server call
that makes a soldier fire; fun-bots makes its bots throw through their `EntryInput` (`EIASelectWeapon6`, then `EIAFire`), which the lab's
`bot` and `fire` commands copy for a player of its own.

## A crash

The server crashed once (2026-12-03 00:04; VU's dump `52739a0c-...dmp` is in `%LOCALAPPDATA%\VeniceUnleashed\dumps`, outside the
repository). It was the first command after `rcon modList.ReloadExtensions` (a hot reload of every mod, fun-bots included), and that
command made, Init-ed and pushed in one go; the same make alone on a freshly started server answered nil and the server ran on. **A guess,
from one crash:** the hot reload. Reloading by restarting the server avoided it every time after.

## Next (needs the bench: a player joined, the server without `-headless`)

1. Separate the two first, cheapest first: our server started without `-Headless` and still no player, `bfvr.grenade later boom` and
   `later spots` (no client needed, but the server then opens a window, which may take the focus: the owner's go first; if entities appear,
   `-headless` was the cause and the rest can run without the bench). Then with the
   client joined, the same control: if the explosion is made, run the seven ways again.
2. The lab's soldier (`bfvr.grenade later bot <x y z> <yaw>` near the player, then `later fire <pitch>`): its throw seen through the
   `EntityFactory:Create` hook (what the engine makes, where, and its path every 0.1 s on `track`); then `later speed <up> <forward>`
   (the shot's launch speed, MakeWritable, every M67's: put back with `later speed`) and the path again.
3. If neither steers it, the throw stays the game's G (#40) with the hand only choosing when (#54).
