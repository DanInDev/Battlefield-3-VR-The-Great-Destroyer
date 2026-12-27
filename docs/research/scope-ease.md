# Looking through a magnified scope (weapon.txt `scopeease`)

**Status on 2026-12-23**: built, tested offline (`tools\scopeeasetest.cpp`), **seen right in the game on 2026-12-23 at the M416's ACOG and the AS Val's PSO-1** (the glass sharp with its mark in the middle, the other eye's glass dark, 72 a second), the M40A5's with an eye at it not yet. On with no line; `scopeease 0` is every
number as before, `scopeease 2` all of it but the round's drop (5).

## What was wrong (measured, 2026-12-22, the M40A5's night scope on the roof)

- Its glass is 1.24 cm in radius. It was held 11 to 20 cm before an eye that was 1 to 5 cm off its line. The lens showed at each of its points what the
  eye's own way there said, so the cross stood where that way is square to the glass: only in the glass at all with the eye within those 1.24 cm. Past a slope of 0.38 off
  the line everything was black.
- At 20 cm the glass was 163 pixels wide on the Steam Frame, just at the size the scope's own picture is turned on by (80 in radius): on and off.
- The gun's line trembled 0.05 degrees and more from picture to picture: 17 cm at 200 m.
- The floor's lifts of up to 15 cm in the log came each time after the scope had been lowered from the eye, not while it was looked through. The solid world only ever moves
  the gun's place, never its turn, so its line stays parallel; what a move did was take the eye off the old narrow line.

## What it does (`src\scopeease.h`, `src\scopeeaserun.cpp`)

1. **The middle of the glass is the line** (`Look`; `kScopeZoom` in `gunshaders.h`, its constant `ease`). What a point of the glass shows goes by its
   place on the glass, over the eye's distance behind it and the power. So the magnifying is as before, and the cross and what lies along the line stay in the middle for
   any eye behind it. Dark from 0.85 to 1.2 of a slope beside the line (40 to 50 degrees), the glass's far side first; black before it. The scope's own
   picture (`scopeview.cpp`) is turned on by the same limits, from 40 pixels in radius, and is made as wide as the glass alone needs, with room for the gun's turning;
   only with an eye at the scope (`Looked`, `AtScope`: within 38 cm behind it and 10 cm off its line). A gun carried or fired from the hip keeps the old limits, or the
   second picture of the world would be drawn all the while. Without a picture of its own (`scopeview 0`, held back by `scopegov 1`, left out of a frame) the lens
   is the old one and the sight stays where it is: the eye's own picture has the scope's inside there.
   Only the eye that looks (the one nearer the line; the other once it's 1 cm nearer) has a picture in the glass; the other's is dark, as with a real one: it stands
   35 degrees to its side there, a second bright picture beside the first.
2. **The scope to the eye** (`Slide`, `HandTargets::scopeSlide`). With an eye behind it the sight alone (its body, glass, marks and parts) is drawn back along its own line
   to 9 cm before that eye, 11 cm at the most. The gun, the hands and the line stay. From 20 cm the glass is 362 pixels wide for 163. It goes by where the eye is
   and nothing else: no time of its own (but for a tenth of a second where the other eye takes over), both eyes the same; an eye about as near the line as the one that looks
   keeps its 9 cm too. What a sight has behind its glass (its rim) is 4 to 12 mm in the meshes measured (the 8x 12.0, the PKS-07 8.3, the
   PK-AS 6.9, the night scope and the M145 6.2, the PSO-1 5.9, the ACOG 4.0, the PK-A 3.7: from the game's own files, `gamesounds --mesh`), so it stays 7.8 cm or more from the eye, outside the near plane's 6. The rest of the kick's care for the eye (`recoilrun.cpp`) goes by the glass's own place, as before.
3. **The tremble** (`Steady`, put into the steer's turn after the stock's): a low-pass on the gun's turn in the room, only while an eye is at a magnified sight. 1.3 Hz with
   both hands, 1.8 with one; times 0.8 crouched, 0.65 lying, 0.65 resting on something, and less with a high power, 0.5 at the least (under it the last of a small move, from
   one man to the next, crept in for up to half a second). It opens 3 Hz for each degree a second over 0.4; that speed is the least of three told over 100, 125 and 150 ms, which a tremble of 6 to 12 a second doesn't pass and a swing does.
4. **A floor or a wall pushes the gun** (`solid.h`: up to 6 cm up onto a top with an eye at the sights, 10 aside): the gun never goes into anything, so it's moved all the same; what's
   in the glass isn't. The sight stays with the eye over the first 2 cm (`Aside`; more would put it into its own gun), an eye at the scope as the hands hold it stays one, and past that
   the sight keeps so far off that its glass can't go dark (`Room`). A hand that pushes a resting gun down on its own, the head still, moves nothing: the drawn gun hasn't moved.
   **A gun pushed BACK along its line brings nobody's eye to its scope** (`g_back`, `AtScope(eye, back)`, `Told`; 2026-12-23): in Night Shift's mall comrades walked into the M40A5 held at rest, its glass came from
   48 cm to 3 to 25 cm before his eye, and the scope's own picture was drawn 22 times in 95 s with nobody looking (up to a millisecond on each of two threads). The eye counts from where the hands hold the glass now, and
   the picture's own switch is told the glass as big and as far off its line as it would be there: the old limits (80 pixels in radius, a slope of 0.38) had let more than half of the 22 on by themselves. A real look with a
   wall at the muzzle stays one (scopeeasetest E4: 0 of 11,250 pushed places on, 5,080 before; 720 of 720 real looks kept). Not seen in the game yet.
5. **The shot**: 3 is in the very turn the gun, its sights, the aim and the bullets' start all go by, and 1 has the line in the middle. What's left is the round's own drop, and the
   glass looks that much under the line (`Lean`), so the cross stands where the round lands. The round and the gun aren't touched. Its fall is worked out from the gun's own firing data
   as it is (`NoteRound`): the speed the mod gave it, and its `BulletEntityData`'s Gravity (+0xCC; the projectile at the firing data's +0x98). How far off what the cross is on is comes from
   the game's own ray along the line, 600 m, 15 times a second at the most, through glass and his own body; 150 m till one is back.
6. **The strike's signal** (`snipezoom.h`'s `AtEasyGlass`): an eye that sees the cross counts as at the scope, up to 5.5 cm off the line and 28 behind the glass (3 and 15 before).

The Javelin's CLU is left as it was (its lock), and red dots and holographic sights too. The ballistic 12x of the M98B has no lens of the mod's yet (its zoomed eye
isn't measured, `m98b.md`), so nothing of this either.

## The rounds' own gravity (the game's files, `gamesounds --dump common/bullets`)

-9.81 m/s/s: the bolt rifles' and the marksman rifles' (7.62x51 bolt and semi, Night Shift's own `762x51mmNATO_Bolt_SP_Sniper`, 7.62x54R bolt and semi, .338, .50), buckshot and flechettes. -15: every
assault rifle's, machine gun's, submachine gun's and pistol's. 0: the enemies' (`AI_*`). None is an instant hit. So the M40A5's falls 8 cm over 100 m at 790 m/s, 31 cm over 200 and 1.26 m over 400;
the M416's 10, 39 and 155 cm at 880.

## In numbers (scopeeasetest)

| | before | now |
| --- | --- | --- |
| the cross in the glass, the eye 5 to 30 cm behind and up to 4 cm off | 13 of 100 | 100 of 100 |
| shots on 0.5 m at 200 m, 0.1 degree of tremble about every axis, the drop counted | 23 of 100 | 100 of 100 |
| degrees off (rms), the worst hold | 0.101 | 0.040 |
| on the target after a swing of 20 degrees in 0.4 s | at once | 0.09 s at the latest |
| ... after a move of 0.2 to 2 degrees | at once | 0.02 s at the latest |
| the cross off where the round lands, 25 to 600 m | the whole drop | nothing; with no ray back 8 cm at the most to 200 m |

These are a model's. A hand also sways slowly, more than it trembles; that sway is followed.

## What to look at in the game

1. The M40A5 at the eye, both eyes filmed: the cross in the middle of the glass in the picture of the eye that looks, the other's glass dark, the picture there without a flicker, no part of the scope cut open.
2. The scope drawn back: whether its rings leaving their rail, or its back end over the bolt, look wrong from beside it with the other eye.
3. `scopeease 0`, the same hold: the old picture.
4. A shot at a wall 50 m off or more: the hole at the cross; with `scopeease 2` under it by the drop alone.

The log: `Scope ease: an eye (right) at the scope (8.51x): its glass ... cm before the eye ...`, and `... the eye off the scope after ... s (why)`.
