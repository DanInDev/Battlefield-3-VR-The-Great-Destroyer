# Hit boxes and the drawn pose (#9)

**The head's hit box follows the drawn pose, for leans of about 20 cm (2026-12-24, the bench).** The bone that decides a head hit goes with the pose the
shooter's client draws on the soldier (`SetLocalTransform`, bfvr-sync's skeleton.lua), not with the game's own animation: the head hits' mean moved 20 cm
left with a bot drawn leaning left and 19 cm right with it drawn leaning right. A bot wearing a made-up lean stood in for a VR player, in the open; a VR
player leaning out of cover hasn't been shot at.

## Measured

The bench's client shot an M39 EMR (one hand, the zoom held, the kick off) along one unmoving line at a bot 4 m away. The server stepped the bot sideways
past the line, 6 cm every 1.2 s, about four shots a step, and noted which step's shots did head damage. Places are metres to the soldier's left, the drawn
head's read on the shooter's client as its bullets met the soldier (the median of a sweep).

| Drawn as (4 sweeps each) | The head drawn at | Head hits between | Mean |
|---|---|---|---|
| upright (no pose sent) | -0.06, -0.11, -0.09, -0.06 | -0.18 and +0.06 | -0.04 (11 hits) |
| leaning left (`fake leanleft`) | +0.09, +0.07, +0.20, +0.19 | 0.00 and +0.30 | +0.16 (10 hits) |
| leaning right (`fake leanright`) | -0.25, -0.31, -0.26, -0.24 | -0.36 and -0.06 | -0.23 (10 hits) |

**Unexplained:** two of the twelve head hits leaning left came at +0.48, 28 cm past the furthest drawn head, both in the sweep's first step; they aren't in
the table (with them the mean is +0.22). Perhaps the bot wasn't in its place yet: not checked. In a sweep before these an
upright bot's shoulders and arms were hit out to 24 cm. Not measured: other players' clients (each draws the pose itself, so each should do the same), the
arms alone, more than 4 m, a moving target.

## Known besides (2026-12-23)

- What a bullet meets first is the soldier's upright movement capsule, about 30 cm in radius and 1.8 m tall. It doesn't follow the pose, and meeting it is no hit.
  **Open:** whether a head leaned past the capsule is still hit. The hits here reached 36 cm, hardly past it.
- VR_Stand takes no damage at all: the target has to be a real bot.

## Repeating it: what spoiled the earlier tries

The tool is on the local branch `research/hit-boxes-2` (`bfvr.sync hitlab`, `set rays <name>`), not for players.

- The other bots shoot at the target, which then crouches or dies: `funbots.config.BotsAttackPlayers`, `ShootBackIfHit` and `BotsAttackBots` `false`
  (unsaved; a mod reload puts them back). With a single bot on the server the game starts no life at all.
- The pose is only sent while the mirror is on: `bfvr.sync stand on`, `mirror <me>` after every reload. The client's report says `shown=-` without it.
- With the zoom held the aim follows the head, not the hand: step the target, not the gun.
- The damage event's position is the soldier's middle, not the bullet's: only its bone and amount say anything. The client's hook doesn't name the shooter.
- `ammo <player> fill` without a number loads one round, and into an emptied gun the chamber stays empty ("pull the lever").
- On sloping ground the server holds the target at the shooter's height and the client draws it lower: aim by the client's reading.
