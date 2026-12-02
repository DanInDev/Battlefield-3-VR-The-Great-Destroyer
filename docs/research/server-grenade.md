# Can our server throw a grenade from the hand? (#62, the server half of #54)

Measured 2026-12-03 on our own unlisted, passworded VU server alone (MP_Subway, TeamDeathMatch0, no client, no players, started
headless by `server\vu-server.ps1 start -Headless`), with the research commands in `server/mods/bfvr-sync/ext/Server/grenadelab.lua`
(RCON `bfvr.grenade find | throw | init | push | track`).

## Answer so far

**Making the grenade from server Lua: not possible the documented ways.** VU's `EntityManager` returns nil for the M67's projectile in all
seven ways tried (below). So the server can't throw a grenade of its own from the hand's position and velocity. What's left is #54's
other road: steer the player's own throw (BF4-VR's way, `docs/tasks/grenades.md` there). That needs a soldier who throws (a client, or
bots that fight), so it was not tried in this no-game run.

## The M67's data (read on the server, `bfvr.grenade find`)

```
Weapons/M67/U_M67: SoldierWeaponUnlockAsset
shot: initialPosition (0.000 0.000 0.000), initialDirection (0.000 0.000 1.000), initialSpeed (0.000 3.000 18.000), spawnDelay 0.17000000178814, inheritWeaponSpeedAmount 0.0
projectile blueprint: Weapons/M67/M67_Projectile (ProjectileBlueprint)
projectile data: GrenadeEntityData
  initialSpeed 350.00, timeToLive 3.60, detonateOnTimeout true, gravity -9.80, collisionSpeedMultiplier 0.30
```

- The path: `SoldierWeaponUnlockAsset.weapon` -> `SoldierWeaponBlueprint.object` (SoldierWeaponData) -> `.weaponFiring` (WeaponFiringData)
  -> `.primaryFire` (FiringFunctionData) -> `.shot` (ShotConfigData) -> `.projectile` / `.projectileData`. All loaded on a multiplayer
  level without any player; `Weapons/Gadgets/M67/U_M67` and `Weapons/M67/U_M67_Grenade` are not names.
- A throw leaves at 3 m/s up and 18 m/s forward in the shot's frame (the camera's), after 0.17 s; the fuse is 3.6 s, gravity 9.8 m/s².
  The ProjectileBlueprint's object is the same GrenadeEntityData instance as the shot's (`bpobj` below).
- `GrenadeEntityData.initialSpeed` 350 is not the throw's speed: the shot's `initialSpeed` vector is.

## What was tried (each `nil`, raw RCON answers)

All from (0, 300, 0) towards (6, 4, 0) m/s, a transform along the velocity:

```
CreateEntitiesFromBlueprint: nil                                  (blueprint, EntityCreationParams, networked false)
CreateEntitiesFromBlueprint (bpnet): nil                          (networked true)
CreateEntitiesFromBlueprint (bpt): nil                            (a bare LinearTransform)
CreateEntity(GrenadeEntityData): nil                              (the shot's data, params)
CreateEntity(GrenadeEntityData, datanet): nil
CreateEntity(GrenadeEntityData, datat): nil
the blueprint's object: GrenadeEntityData (the shot's data) CreateEntity(GrenadeEntityData, bpobj): nil
```

Init (Realm_Server) and the velocity (`PhysicsEntity.velocity`) were never reached: nothing was made. VU's docs (docs.veniceunleashed.net,
read 2026-12-02) document `CreateEntity`/`CreateEntitiesFromBlueprint` and `PhysicsEntity.velocity`, but no example makes a projectile,
and no server call makes a soldier fire or throw (`SoldierWeapon` and `WeaponFiring` have properties only).

## A crash, and its likely cause

The server crashed once (00:04, a dump in `%LOCALAPPDATA%\VeniceUnleashed\dumps`, not kept): the first command after
`rcon modList.ReloadExtensions` (a hot reload of every mod, fun-bots included). The same command (`bpnet`) on a freshly started server
answered nil and the server ran on. **Reload a server mod by restarting the server**, not by `ReloadExtensions`. The VU server writes no
log of Lua's `print` in the instance (no `logs` folder appeared), so research commands answer through RCON.

## Next (for #54)

1. With a soldier throwing (the bench, or two fun-bots teams fighting): write `shot.initialSpeed` / `initialDirection` /
   `initialPosition` (MakeWritable) on the server and/or the client before a throw, and see where the grenade goes: whether the server's
   grenade follows the server's data or the client's, and whether the write must be restored after (it's every player's M67).
2. `Hooks:Install('EntityFactory:Create', ...)` on the server during a real throw: what the engine creates (its data and creation
   parameters); a creation the engine makes may be one Lua can copy.
3. If neither steers it, the throw stays the game's G (#40) with the hand only choosing when.
