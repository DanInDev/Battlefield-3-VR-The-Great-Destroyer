# The Great Destroyer (SP_Finale) past the train

Built 2026-12-21: `src/finale.h` (the rules, pure), `src/finalerun.cpp` (the game's side), `src/flasheyes.cpp` (the two eyes in a flash), tests
`tools/finaletest.cpp` and `tools/flasheyestest.cpp`. Everything below is read from the level's data, the game's code and the mod's own logs. **None of
it has run in the game yet.** Places are the level's x y z in metres.

## The words (weapon.txt)

| Word | With no line | What it does |
|---|---|---|
| `jumpgrips` | **1** | either grip jumps at the window and at the train, beside the right stick's click. 2: at every scripted jump prompt of every level. 0: the stick alone |
| `mashcarry` | **1** | in a fist fight's mash a squeeze goes on tapping for 0.9 s after its let-go; since 2026-12-22 in a single event the game wants tapped too (grip-icon.md) |
| `climbkey` | **1** | in a climb on the game's Throttle: the stick pushed for 0.7 s and the game not showing it, W goes down as well |
| `climbhands` | 0 | that climb hand over hand |
| `ridepistol` | 0 | the car ride's M9: its rounds and its reload the game's own. 1: from the climb on. 2: only once the mod counts it and none is left in it |
| `flasheyes` | 0 | 1: a white-out in one eye's picture alone goes into the other too. 2: measured and said in the log, nothing changed |

The first three are on because without them somebody can be stuck: a missed jump and a lost mash end the mission, a climb the stick doesn't reach never ends.
`ridepistol` is off because nothing in the ride can fail; if the first run shows the fault, 2 is the value to put on for everyone (`kRidePistol` in finale.h): it
acts only where the pistol can't be given a round any more.
What they leave alone: `qtemash 0` (one tap a squeeze) is never carried by `mashcarry`, and at a jump's prompt the right A stays the magazine's button (Quest,
Index), as at any prompt the grips don't answer. B's pause waits while a jump is awaited, as at every prompt.

## Who answers each prompt

| Prompt | The game awaits | Answered by |
|---|---|---|
| Interrogation | Space, E | either grip (since before) |
| The window, 1405.4 81.6 1049.8 | a use point on Jump (action 12), 2.0 m, one press, `ID_H_INT_SP_FINALE_JUMP_OUT_OF_WINDOW` | either grip (`jumpgrips`), the right stick's click |
| The train | Street's sequence listens for Jump from 13.5 s to 24.0 s | either grip **in the gap alone** (`jumpgrips`), the right stick's click |
| Kick | left mouse, counted on its release | either grip |
| CLIMB OUT, OPEN | E | a free hand's grip click |
| Hanging, dangling | Space, Space mashed | either grip |
| Solomon | right mouse (Block), Space | either grip; Block never seen awaited in a log yet |
| The climb out of the sewer | Throttle | the left stick; W (`climbkey`); the hands (`climbhands`) |
| The last fight | Space, E, left mouse, E, Space mashed ten times | either grip; slow squeezes too (`mashcarry`) |
| Credits | Jump | the right stick's click alone, never a grip at rest |

A never jumps. A grip answers a jump by a fresh squeeze only (one held as the prompt comes must be let go first), once a squeeze, and never with a hand
that carries something.

## The train's jump and its gap

The jump only counts from the game's own box between the cars (3A0B: middle 1386.75 68.32 1010.88, half 3.46 1.39 1.74). Pressed anywhere else the key does
no jump, but it takes the objective's marker off and one soldier out. So while the game listens and he stands elsewhere the grips press nothing, and the log
says once how far off he is. His place is his feet's in the game's server; the box is taken 0.35 m wider along the ground and 1.0 m deeper, because it isn't
known whether the game asks it with his feet or his middle. His place not read: the level's name on the trigger's bus is enough (`Levels/SP_Finale/Street`).
The same holds in a scripted moment (the game turning his look on the street, no gun in his hands, is one): there the mod's quick-time reader awaits play's
Jump by itself, so outside the gap its Space is taken out of what the grips press, and in the gap a squeeze presses it once.

The name comes from the trigger's entity bus: +0x30 its compiled info, +0x68 the blueprint, +0x08 the name. The blueprint's name offset was proved on the
fist fights' buses (`qtefight.h`); that a sub-level's bus answers the same is an assumption the first run settles (its line says the name or "a level not
read").

## The climb out of the sewer

It is an animation, not a ladder: `Levels/SP_Finale/Prefabs/anim/ClimbUp_Sewer` runs its time forward by the Throttle's sum, one second of it a second at
full push, the first 0.8 s by itself; let go it stands still, and pulling back does nothing. So `src/ladder.cpp`, which reads the soldier's Climbing state,
can't see it. `climbhands` uses the same rung rules (`ladder::StepHands`) on a made-up ladder that is as high as the Throttle has carried him. The game's own
arms play the climb: the player's hands aren't drawn on the rungs, only their pull is taken.

## The car ride's pistol

Two seconds into the climb every gun is taken but an M9, set to no rounds. The ride lasts 45 s. At z 934 the restrictions lift and a check gives 15 rounds
**if the game sees the pistol empty**; it is asked again at z 565; at z 480 a rocket hits and firing goes off. The mod's count keeps one hidden round more than
the player's (`pistolammo.h`), so the game never sees it empty and the rounds never come (finaletest 8b shows it on the mod's own count rules).

Not known: whether the ride counts as a scripted camera from end to end.

- It does: the game's own arms hold the gun, the mod counts nothing, the 15 rounds come, and the shots go where the game's camera looks. No word is needed.
  Aiming by the hand is not built for this case: the mod gives a scene to the game's camera whole, and what the ride's scenes do with a gun turned away from
  it can only be seen in the game.
- The hands come back in it: without the word the M9 stays empty to the ride's end. With `ridepistol 2` the mod counts the M9 as on the train, and as soon as it
  has had no round for three looks (0.3 s) it is left to the game to the next life: the
  hidden round out of the game's count, neither magazine nor slide by hand, X the game's own reload. The 15 come, the hand aims, no reload is asked of him.
  The log says so ("the ride's M9 has no round left ...").

`ridepistol 1` leaves it to the game from the climb's trigger on, whatever it has in it. A magazine out by hand, or a gun run dry just before, holds nothing off
then. On the train itself the M9 keeps its reload by hand, as before.

With `trainpistol 1` (the M9 as a held gun, off without a line) the word does the same: the ride's M9 is no gun of the mod's rounds or reload there either, and
the ride's lines in the log count it as held by the mod.

## Solomon's .44

`weapon.txt` "revolver 1" (`src/revolver.h`, on without a line) leaves out the speedloader that hangs loose behind his gun. In this mission he has the gun
before the eyes in three places: at the train's last door and the fight behind it; in the car after the climb out of the sewer (he takes it over at
gunpoint; the clip whose data has the gun's pieces furthest from their places, so the one to film first); in the last fight, until it is wrested from him.
None of the three has been looked at with the mod yet.

## The night sight of the guns picked up in the sewers

Many of the sewers' guns carry the IRNV. `src/` has it with its dot and the heat of men in its screen (`thermal`, on with no line, which brings the sight's
row along: thermal.md 5); nothing of this mission's own is needed for it. Not seen in the game.

## Flashbangs

`HasStunEffect`, `FX_AmbWar_FlashBang`, and a visual environment effect. By reading: whatever the game draws over the window goes to both eyes (its HUD fades),
or is drawn from the second view's pass into both. Only what is inside a view's own picture (its light and its tone) could be in one eye alone, as the blood
was (it came in the second pass only). Nobody has compared the two in a flash. `flasheyes 2` does: each eye's mean brightness from sixteen lines of the window,
said once a flash with how far the two were apart. If they are apart, `flasheyes 1` lays white over the darker one until its mean is the other's, on the card,
in the same picture, before the HUD. It acts only when the brighter eye's mean is past 0.6 and the two are more than 0.12 apart.

**The view after one.** Of all the passes a flash can change (docs/research/eye-effects.md has the list) one is each eye's own: the exposure. Each view
adapts to its own picture, so an eye that had more of the white comes back later. `eyeexposure 1` (off without a line) gives both eyes one exposure; nothing more
is needed here. `flasheyes` measures it: each eye's mean brightness over the third second after a flash, "both eyes alike" or "the two APART" (more than 15 % of
the brighter's).

**The fades of the car scenes** (2.0 and 7.5 s after the rocket, and the ride's own at 41 s). Not known which way the game draws them. On the window with the HUD:
they go into both eyes like everything there, and `flasheyes` says nothing of them, because it measures before the HUD. In each view's own picture: it says each
fade to black once, "both eyes black together", or the eye that was black alone and in how many pictures. It never changes one.

It can't give back a scene that only one eye still sees, and it can't tell a flash from a wall lit white that only one eye looks at from 6 cm further: hence
the high limits, and off until measured.

## Log lines

All begin "Finale:" but the flashes' ("Flash:"). A jump's prompt coming and going, him outside the gap, a mash's first carried squeeze, a climb's trigger by
its name, W going down, the hands on the rungs, the ride from beginning to end with the M9's count whenever it comes to none or rises.
