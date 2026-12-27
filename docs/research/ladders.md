# Ladders: hand over hand, or with the stick

Built 2026-12-21, more on 2026-12-23 (`src/ladder.h`, `src/ladder.cpp`, `tools/laddertest.cpp`; weapon.txt `ladderhands 0/1`, on with no line). What is below was read from
the game's code and data; seen in the running game on 2026-12-23: from the ground, hand over hand to the top of Night Shift's 9.5 m ladder.

## Where the campaign has ladders the player can climb

A prop is climbable when its blueprint carries a `LadderComponentData` (a `LadderEntityData`'s component; the ladder's line is the prop's own origin and
its facing the prop's z axis in every one looked at).

| Mission | Prop | Where (world) | Climbable |
|---|---|---|---|
| The Great Destroyer (SP_Finale) | `Architecture/Sewersystem/Sewer_Ladder` | -71.6 49.6 1174.1 (`Penn_ART`) | yes (destroyer.md: never tried) |
| Night Shift (SP_Sniper) | `Ladder_5m_01` | 87.3 58.2 -71.0 (`AB06_Buildings`) | yes |
| Night Shift | `Ladder02_10m_Sniper`, three | 149.5 65.5 -129.9; -112.5 65.1 84.9; -150.1 64.9 98.8 | yes by its data; each stands where a scripted climb or slide plays (`SP_Sniper_Ladder_Climb_Up`, `..._Slide_Down`), so whether the player reaches one isn't known |
| Kaffarov (SP_Villa) | `Ladder02_5m` | -256.9 266.2 -157.6 (`Garden_Art`) | yes |
| Thunder Run's second part (SP_Tank_b) | `Ladder_03_5m` in the fire stairs' prefab | in the prefab's place | yes by its data; the player's in the tank or on the street there |
| The Great Destroyer | `Ladder_04_NY`; the subway train's `SubwayTrain_Ladder_01` | | no: a mesh alone |
| Kaffarov, Comrades | `Ladder02_5m_SPVilla`, `LadderStep_01` | | no: a mesh alone |
| Going Hunting | `F18Ladder` | | a scene's prop |

Operation Guillotine's ladder into the bank and The Great Destroyer's climb out of the sewer are scripted climbs on the game's Throttle (an animation
driven by the stick): the mod's own since before (`qtelist::Climb`), not touched by `ladderhands`.

## The game's ladder (bf3.exe 1.6.0.0, addresses of the build before 2026-12-10; the update moved these routines whole, 0x550 on, no offset changed)

- The state: `CharacterPhysicsEntity` +0x64 its character context, whose +0x10 is the `CharacterStateType` (getter 0x587420 -> 0x15FC4D0); 3 is Climbing.
  The context's +0xE4 points back at the physics, which the reader asks before it believes anything.
- The climb (update 0x60AF50): context +0xA0 the foot, +0xB0 the facing, +0xC0 the height, +0xC8 how far up (0-1), +0xCC the phase (1 climbing, 2 climbing
  off at the top, 4 getting on from the top), +0xD0 got on from the top. The physics' own input: +0x15C the look's pitch, +0x160 the throttle.
- The soldier goes at throttle x 1.32 m/s: forward up; **down** with the look under -35 degrees, and down after getting on from the top till the throttle
  rests **or the look has once gone under -35 degrees** (0x60B317 clears +0xD0 there too). So with the look under -35 at the foot nothing climbs: forward
  is down and back steps off. The phase is 0 for the first tick; only the next says "from the top". Back on the ground steps off, pushed 5 m/s away; within 1.76 m of the top, going up, the game climbs off by itself; jump drops off. No throttle: he
  stays.
- Getting on (OnGround 0x60B663): touching the ladder with the throttle forward and facing it within 90 degrees.
- Getting on **from above** (0x5910C0, for each body he touches that is a ladder; its answer is the input's +0x30, which OnGround asks): all in one tick
  - he stands behind the ladder's line, or at most half his radius (0.175 m) past it (0x589930: the soldier's place in the ladder's space, z);
  - he touches it within 1.25 m of its top (0x587130). Its shape is a hand's breadth deep and as high as the floor above, so it carries him too: on Night
    Shift's roof he stood on it to 0.36 m past its line, sinking 11 cm at 0.31 and 16 at 0.36, and dropped from there;
  - the throttle is forward, and he looks along the way out within `LadderAcceptAngle` (90 degrees);
  - **he looks down by `LadderAcceptAnglePitch`: -10 degrees** (his input's +0xF4; `characters/soldiers/spsoldierphysics`, the same for every soldier but the AI's
    in vehicles). A gun held level takes nobody from above, and the stick walks him over the top and off.
  It then puts him on the climber's side itself, half a metre under the top (0x58E340): the log's 9.18 of 9.47 m (the shape is 9.68 m high, from 21 cm under the
  foot). No fall comes before it. The owner's ride down on 2026-12-22 (22:06:03): the rifle 17 degrees down. The tries of 2026-12-23: level.
- On a ladder the game's own filter stops the fire, the zoom and the reload (`ClientClimbLadderComponent`, 0x83FEA0).

So in VR before this: the stick is turned by the head's angle from the game's facing, and the look is the gun hand's (or the head's). In the simulated
ladder (laddertest 5a) more than half of the head and look angles climbed the wrong way or not at all.

## What the mod does with `ladderhands 1`

- The stick: its own forward is up and back is down, whatever way the head and the gun face. Got on from the top with it held forward: forward stays down
  till it's let go, whatever the look does meanwhile.
- The look written to the game goes no lower than -30 degrees on a ladder (the aim alone: the picture follows the head and the gun the hand as ever; the
  game stops the fire there anyway). So a lowered gun or a look at the feet climbs too. Said once a ladder in the log.
- The hands: an empty hand held out (30 cm level from the neck, or over the neck) and squeezed takes a rung, with a click; the hand's way down is the
  soldier's way up. Up to 35 cm is owed when the hand is faster than the game climbs. The last hand to squeeze leads. A hand never
  steps him off at the foot: the stick back does. No rung for a squeeze in a holster's place or at the head, on the gun the other hand holds (8 cm round
  its box: so its handguard, magazine and handle work as ever, and a hand that wants a rung must be clear of the gun), or reached away from the ladder (15 cm
  further from its line than the neck). Each is said in the log with its why. There's no check against the single rungs: their places aren't in the state.
- Stick and hand at once (`src/laddermix.h`): the same way they add up, against each other the stick has it. While the stick climbs, and 0.2 s after it, the
  hand's place goes along with him, so nothing is owed back as it's let go of (before: up to half a metre, he sank again). His own hands are drawn while one
  holds the ladder, the stick or not; carried past its spot by the stick a hand takes the next space between two rungs (28 cm).
- How far up he is goes by where his feet are (his physics' own place), when that agrees with the game's number: that one stops at the ladder's foot, 75 cm over
  the ground on Night Shift's, so the first small pull from the ground lifted him all of that, and the last push down let him sink as far.
- The stick alone from the floor above is the game's own: with the gun level it walks him over the ladder's top and off. `ladderstick 1` (off with no line) holds
  the look 20 degrees down for it too, pushed straight out over a known ladder (within 60 cm before its line and its own width, facing out), so he gets on: 0.6 s
  a push of the stick at most, never while he fires. Said in the log.
- The gun: let go of on a ladder it goes to its holster; a gun in an open hand goes there when that hand takes a rung. It goes to the
  holster it has (`src/laddersling.h`; none yet: the kit's, or the free shoulder). Off the ladder it comes back after 0.15 s to the hand that had its
  pistol grip last, once that hand has opened (still squeezed from the last rung, it would drop the gun as it opened) and holds nothing; given up 2 s
  after it opened. With `holsters 0` too: put away for the climb, back after it. A fired AT4 falls, as everywhere.
- With no gun drawn (should the game put it away on ladders) the gloves are the player's own at the controllers (`emptyhands.h`'s `ladder`).
- If the soldier goes the other way for the throttle given (0.1 m in 0.35 s), it is turned round, with a log line, twice a ladder at most.

### Taking a ladder, and the hands on its bars (2026-12-23, `src/laddergrab.h`, `laddergrips.h`, `ladderglove.h`; same word)

- The ladders: the six the player can climb outside Thunder Run, each by its foot and its way of facing (the levels' own transforms), with what it is made of,
  measured from its mesh: `Ladder02_10m_Sniper` (rails 1.0 x 3.4 cm at 25.5 cm either side, rungs 2.8 x 3.0 cm every 30 cm from 12 cm), `Ladder_5m_01`
  (rails 5 cm square on their corner at 25 cm, rungs 4 cm square on their corner every 33 cm), `Ladder02_5m`, `Sewer_Ladder`. Any other ladder is climbed
  by hand all the same, the hands drawn where the controllers are (said in the log).
- The take: a free hand's fresh squeeze within 25 cm of a bar (from the floor above, up to 60 cm more over the rails' ends) takes the ladder, no matter where the
  hand is by the body. He's walked onto it by the stick the game reads, turned by the head as his own is, till the Climbing state is on; no use key goes
  out. Given up after 1.2 s, by his stick pulled the other way, or at the edge from above. The game's rule stays: he must look (the gun's or the head's
  aim) within 90 degrees of it. A squeeze in a holster's place, at the belly with a gun in the other hand (its magazine's), or nearer the other hand's gun
  than the bar, isn't the ladder's.
- From above (`src/laddertop.h`) only with the game's own aim (`camera::GameWeaponAngles`) within 80 degrees of the way out: past 90 the game takes nobody, so the
  squeeze is refused, or the walk stopped, with its why. While he's walked there the look written to the game is held 20 degrees down (the aim alone; the picture
  and the gun are the head's and the hand's as ever), so it takes him as he touches the ladder's top. The push goes by where his feet are (his physics' own place),
  slowly. The push is let go of 13 cm past the line; he runs on to about 24 cm in the test's model, and the top carries him to some 40: about 17 cm to spare.
  Not taken by then, sunk by 12 cm, or ended by anything else out there (turned away), he's walked back to 20 cm before the line and the log says where he stood
  and what look the game had. Standing on its top already as a hand takes it: first back 13 cm before the line.
- Only the ladder's own top carries him past the floor's edge. From beside it (over 10 cm off its middle) he's first brought back to 35 cm before the line, then
  along the floor to its middle, and only then out; carried over 25 cm aside on the way, the same again.
- Those 13 cm only at `Ladder02_10m_Sniper`, whose top was stood on in the game (`laddergrab.h` `Kind::carries`). At the other three kinds the push ends 10 cm before
  the line, as it did before; the game's touch begins some 35 cm before it. Tried in the game, a kind gets its `carries` true.
- The first tick on a ladder (phase 0) still tells how far up the one before he was (22:17:05 on 2026-12-22: 9.47 m at a foot), so the pull is only kept in
  it and counted from the next.
- The pull counts from the squeeze; what the game can't climb at once (1.32 m/s) is owed up to 0.5 m (0.35 in The Great Destroyer's scripted climb).
- The top: within 1.76 m of it, going up, the game carries him over by itself (phases 2, 3 and 4 run on their own time in its update, no throttle needed).
- The foot: his feet on the ground and a hand pushing on up 10 cm, or both open for 0.3 s after a climb: the game's own step back.
- The glove: on the nearer side rail between two rungs, or on a rung when the hand is within 12 cm of the ladder's middle; the same spot till it lets go,
  or till the hand is over 0.5 m from it. The rows are `laddergripfit`'s (`--fit`, `--polish`, `--check`, `--look`), all four hands on all four bars, and
  Blackburn's bare ones on the two bars of The Great Destroyer's ladder (`bare --check`; by the gloves' rows their fingers stood up to 5.5 mm off):
  none deeper than 1.5 mm, no finger and no palm over 1 mm off. Behind the bar they reach 6 cm at the most, and the wall is no nearer than the
  ladders' own feet and brackets reach: 29 cm from the rail's middle (50 on the square one, 17 in the sewer). Each draw puts it there by that picture's own way from the world, the arm with it.
- While a hand could take the ladder it's no wall's and no palm's (`ladder::AtBars`).
- A gun in the left hand goes to its holster 0.35 s after he gets on: the game puts its gun away at about 0.9 s and gives it back in the right.
- "[GRIP] CLIMB" on the first ladder within 1.6 m, once in a player's life (`taught.txt`: `ladder`); looked for only beside one of the ladders.

Known: got on from the top with the stick held forward, forward stays down till it's let go. With his back to the edge above a ladder a squeeze isn't taken
(the game wants forward and his aim that way; its aim turned round for him would leave what he looks at undrawn meanwhile). `Sewer_Ladder`'s own component is turned in its prop, so the game may face him otherwise than the mesh: the hands go by the mesh.

## The check in the game

`laddergrabtest` runs `src/ladder.cpp` itself over a made-up soldier at all six. **Seen in the game on 2026-12-23** on the ladder of Night Shift's second roof, by scripted hands: up
from the ground by its sides (build 107), onto it from the roof's edge and down by hand (build 114), the stick mixed in. Not yet: the five others, the square bars, the right hand alone,
a gun in the left hand, turned away from it, from 80 cm beside its top.

No `ladderhands 0` in weapon.txt. The log says `Ladder: on: ...`, every rung with where the hand was on the ladder, each phase, and at the end
`Ladder: off after ...` with the metres by the stick and by the hands and the biggest throttle the game took. The steps are in the hand-over's
`questions_ladders.md`.
