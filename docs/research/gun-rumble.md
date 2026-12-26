# The mounted guns, the tank and the jet felt in the hands

`src/gunrumble.h` (the rules, no game calls), `src/gunrumblerun.cpp` (the game's side), `tools/gunrumbletest.cpp`. On without a line.
Run in the game with the pretend headset on 2026-12-23 (Fear No Evil: the roof's .50 and the tank's machine gun, a beat a shot). Everything under "Not proven" is open.

weapon.txt:

- `gunrumble 0` as before (nothing felt); `gunrumble 1 S [H]` its strength times S (0 to 2), at H hertz (none: the runtime's own)
- `gunrumblelog 1` a line for each second of firing, and one for each tap
- `gunrumblefrom 1` a test: the shots reckoned from the trigger instead of read from the game

The player's VIBRATION row scales all of it, and at 0 nothing is sent.

## The pulses

| weapon | rate | strength | length | then nothing for at least |
|---|---|---|---|---|
| the .50 (the Abrams' roof, the Humvee, the truck) | 550 | 1.00 | 60 ms | 25 ms |
| another machine gun or grenade gun on a mount | 150 and up | 0.85 | 50 ms | 25 ms |
| the tank's machine gun | 750 | 0.65 | 50 ms | 12 ms |
| the tank's cannon | 1 | 1.00, 0.70, 0.40 | 120, 90, 90 ms: 0.3 s | 50 ms |
| the jet's cannon (a minigun too) | 3000 | 1.00, then a hum of 0.75 | 100 ms, then for as long as it fires | |
| a missile, a bomb | 1 | 0.90, 0.60 | 120, 80 ms: 0.2 s | 50 ms |
| a hand takes a handle / comes off it / a pull that can't fire | | 0.60 / 0.35 / 0.35 | 55 / 50 / 50 ms | 25 ms |

The game counts in thirtieths of a second: 550 a minute comes as gaps of 100 and 133 ms, 750 as 67 and 100 ms. A shot that comes before the last one's
rest is over waits for it (up to three wait, none longer than 0.25 s), so no two beats join into a hum and none is lost. At 550 a minute, 10 s: 92 shots,
92 beats at 30, 72 and 144 pictures a second (r2 in the test).

The steps of a long pulse and the pieces of the hum overlap by 30 ms: a new pulse takes the place of the one still playing, so there's no hole between them, at 30
pictures a second either.

A player's `buzzleast 5 to 200` ([vibration.md](vibration.md)) makes these longer too, as far as two shots leave room for it: the .50 to 70 ms, another gun on a
mount to 60, the tank's machine gun to 52; a tap and the last step of the cannon's and a missile's by all of it.

## What each controller can do

[vibration.md](vibration.md) has the least length and strength per controller, with its sources. What matters here:

- Quest's first Touch (Quest 1 and 2, Rift): one motor at its own fixed frequency, a frequency asked for is ignored. Touch Plus and Touch Pro: a voice coil, wide
  band. Over a PC link a 29 ms pulse was not felt and a 50 ms one was: hence no beat under 50 ms.
- Index: a linear motor that goes by the frequency too; short pulses are felt. Steam Frame: Valve publishes the output's path, no numbers.
- Pico, HTC Focus 3 and Cosmos: no numbers published; taken as Touch.
- Vive wand: single short pulses down to a few ms, felt from about 30 ms.
- Windows Mixed Reality, Reverb G2: a weak motor that spins up: 50 ms and strength 0.40 at the least. The tank's machine gun is the lightest beat here, 0.65.
- OpenXR: strength 0 to 1, length in nanoseconds, a frequency of 0 lets the runtime choose the best one; a new pulse replaces the last, `xrStopHapticFeedback` ends it.
  So no frequency is asked for: at its own one a motor gives its most.

A rifle's shot in the mod is asked for at about 0.78 for 29 ms (made 50 ms where a motor needs it, vibration.md); the .50's is full strength for 60 ms, and
the mod's own recoil strength (recoil.txt) doesn't touch it.

## The shots, from the game

A vehicle's weapon has the same firing state as the soldier's guns (`WeaponFiring`, [mounted_gun.md](mounted_gun.md) 14.4). At a seat's start (and at 0.5, 1.5,
4 and 10 s while one that belongs to the seat isn't found) the vehicle's own first 0x1000 bytes are looked through for pointers to objects of the game's; in each one's first 0x300 bytes, for
a class pointer followed by a firing state. That's the way the Humvee's M2 was found by hand (vehicle +0x320, that +0xB0, that +4). It's taken only with its
own class, its data and its data's class all right. A second firing state of the same gun runs a tick behind; no weapon holds it, so it's never taken.

| firing state | |
|---|---|
| +0x94 | its data; that +0x08 its FiringFunctionData |
| +0xB8 | seconds left of what it's doing: from round to round, then the reload; 0 at rest (the tank's cannon: 0.47 just after its shot, 2.97 as the reload begins, 0 at its end) |
| +0xF4 | rounds loaded, -1 with no magazine |
| +0x101, +0x102 | the trigger held; too hot |
| +0x104 | heat, 0 to 1 |

| FiringFunctionData | |
|---|---|
| +0x120 | rounds a minute |
| +0x13C | reload, s |
| +0x158 | rounds in a magazine, -1 for none (Ammo's MagazineCapacity, by bf3.exe's own field tables) |
| +0x15C | how many magazines (NumberOfMagazines), not used: the tank's cannon has 1 round and 1000 magazines, the jet's cannon -1 and 1, the missiles 1 and -1 |
| +0x180, +0x184, +0x188 | heat a round, cooling a second, penalty s |

A round is told by the loaded count going down, or with no magazine by the heat going up by its step (0.075 for the .50); only within 0.35 s of the fire button
(3.5 s for the JDAM, which leaves 2.8 s after the press), since a crew mate's gun sits on the same vehicle.

The weapons by their numbers in the game's files:

| weapon | a minute | heat a round | magazine | reload | felt as |
|---|---|---|---|---|---|
| mounted_hmg_firing_m2hb_sp007, the Humvee's and the truck's | 550 | 0.075 | -1 | 3.6 | the .50 |
| coaxmg_firing_sp007 | 750 | 0.06 | -1 | 3.6 | the tank's machine gun |
| m1a2_coaxmg_ai_firing_sp007, the same gun on Thunder Run's tank | 750 | 0.06 | 10 | 1.5 | the tank's machine gun |
| the tank's cannon | 120 | 0 | 1 | 3 | the cannon |
| f18_cannon_sp | 3000 | 0.018 | -1 | 3 | the jet's cannon |
| the heat seeker / HARM / JDAM | 30 / 60 / 10 | 0 | 1 | 3 / 5 / 2.5 | a missile |
| smoke, flares, the called gun run, the levels' dummies | | 0 | 1 | | nothing |

The first build read +0x15C for the magazine, and so took the cannon, the jet's cannon and every missile for nothing it knew: four rounds of the cannon in the
game, no pulse. The memory had the shot all along: loaded 1 to 0 at the trigger, back to 1 after 3.5 s.

With one of the tank's two guns found and the other not after 1.6 s, the log names it and its shots are reckoned from the trigger while it's the one in use (the change of
gun pressed, put right by whether the found gun has the trigger in a pull). One of the jet's missing: named, not felt.

With none of a seat's weapons found after 1.6 s, the shots are reckoned from the trigger by the gun's rate, heat and reload (a gun of one round: the time
between two rounds and then the reload, 3.5 s for the cannon, as measured), and the log says so. In the tank the
gun is then a guess (the cannon till the other one is asked for); the jet's seats go by a missile's.

## The hands

At a mounted gun the hands on its handles (told each frame by `roofrun.cpp` and `mountseat.cpp` through `gunrumble::Holds`); told that
none holds it, none feels it; nothing told: the squeezed hands, or both where neither is. In the tank and the jet both. A controller that isn't tracked gets nothing.

`gunrumble::Took(side)` and `Left(side)` give the taps; the same tap told twice within 0.25 s is felt once. The Abrams' roof gun tells
them of its handles; at the Humvee's and the truck's gun, which the game's own arms hold (`mountgun` is off without a line), a grip squeezed counts as taken and
one opened as left.

A seat left, another seat, a new life, the game's menu, the word off: `input::BuzzStop` in both hands that frame.

## Not proven

- The way from the vehicle to the weapon: the Humvee's and Fear No Evil's Abrams' (all three weapons found). The jet's may sit deeper; Thunder Run's tank hasn't been
  tried. The log's line at the seat's start lists what was found.
- The cannon's thump, since its magazine is read at the right place: not fired again yet. The jet's cannon, its missiles, a gun with neither magazine nor heat: none fired.
- How strong any of it feels: nobody has held a controller to it.

**A pull while the cannon loads** (2026-12-23, build 76, five pulls of five without a light tap): the game gives a pull begun then to none of the seat's guns (+0x101 stays 0 as long as
it lasts), and the tap waited for one that has it. `gunrumble::Loads` tells the gun that loads as the one he pulls, unless one of them had the trigger and could fire in this pull. The
same state read again as the reload ends (loaded 1, 0, 1 within 2 ms) or just after the round is no round: none with under 0.1 s on the timer, none within 0.4 s of the last. Offline
(`gunrumbletest` r9): four pulls while it loads four light taps and one beat, the machine gun fired meanwhile none. Not in the game yet.
