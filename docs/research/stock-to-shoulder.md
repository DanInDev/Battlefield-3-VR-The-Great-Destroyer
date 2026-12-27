# The stock to the shoulder (an experiment, off without its word)

The owner's item 29, which he was "a little iffy" about. `src/stockhold.h` (pure), `src/stockrun.cpp` (the game's side), `tools/stocktest.cpp`.
Nothing here has run in the game yet.

## What it does
A gun held in both hands points along the line between them (`src/steer.h`). The hands are 20 to 34 cm apart (the owner's last long log, 2026-12-17: middle
26), so a millimetre of the rear hand is a fifth of a degree of gun. With the butt at the shoulder the gun's line runs from a slowly moving shoulder point
through the front hand instead, about 50 cm: the rear hand's shake no longer turns it.

- **At the shoulder:** the butt's middle within 8 cm of a line from beside the neck (3 cm out, 5 down, 3 ahead of the neck point) to the hollow of the
  shoulder (16.5 out, 12 down, 3 ahead); off it at 13 cm. The neck point and the heading are `pouch::BodyFrame`'s, as the holsters'. With the sights at the
  eye and the head upright the butt is by the neck, not at the joint, so a point at the joint alone would never be met while aiming. The left mirrors it.
- **The shoulder point** starts at the butt and follows it (0.25 s), goes with the neck, and is never more than 4 mm off the butt across the gun's line:
  half a degree of gun with the hands 26 cm apart. It lets go as the butt itself moves (3.5 to 10 cm/s across the line) or the line turns (30 to 60 degrees/s).
- **The gun stays in the trigger hand:** the only change is a turn about that hand's own place on the gun, put into the steer's own turn. The drawn gun, the
  sights, the game's aim and the bullets all go by that one turn. The front hold moves up to 3.1 mm on the gun, the rear sight up to 1.8 mm.
- **One hand:** told in the log, the gun left as it is (a rifle in one hand is meant to be wild).
- **Recoil:** untouched. The word's third number scales the climb each round adds (`recoil::Tune::drift`), not the kick, while shouldered in both hands.
- **Told by** the log line and the steadier gun alone. Nothing is drawn, played or buzzed.

## Which guns
By the butt behind the trigger hand's place, from each gun's own mesh (`gunbodies.h`'s hulls; the M416's from its dump): 15 to 36 cm counts.
All rifles, shotguns, submachine guns, bullpups and the four machine guns have 18.7 (AKS-74u) to 30.9 cm (M249); `stocktest` prints the table. The folding
stocks are unfolded in the game's meshes. Never: the launchers, the standalone M320, the train pistol. A gun with no row goes by its body's box.
(`gunbody.h` has the M416's butt at z -0.23, "about": its mesh ends at z -0.018, and that is what's used here. gunbody.h was left alone.)

## Offline numbers (made-up hands at 72 frames a second)
| hands | as before, cm at 50 m (rms) | shouldered |
|---|---|---|
| 26 cm apart, 0.3 mm and 0.1 degree of noise | 11.6 | 4.9 |
| 10 cm apart, the same noise | 29.9 | 9.3 |
| 34 cm apart, the same noise | 8.9 | 4.1 |
| 26 cm, a quarter of that noise | 2.7 | 1.1 |
| ... and 0.3 mm of tremor in each hand | 8.3 | 3.4 |
| ... and 2 mm of slow sway of the rear hand | 38.1 | 32.4 |

The owner's log of 2026-12-17 held still in both hands reads 0.057 degrees a frame off a straight line (the middle second): about the fourth row's noise.
So on the Steam Frame the controllers' noise is small to begin with, and what he can feel is the tremor. Slow sway stays: it can't be told from aiming.

Lag: none in the middle of any swing from 30 degrees/s up. The first centimetre or so of the butt's way trails by up to 0.47 degrees (56 ms at 200
degrees/s, 111 at 60). A slow 10 degrees/s aim done with the rear hand alone trails by 0.4 degrees (40 ms) and is home within half a second; steering
with the front hand, the butt still, has none.

## Words (weapon.txt)
`stockhold 0/1 [strength 0-1] [climb 0-1.5] [reach, cm]`: `stockhold 1`, `stockhold 1 0.5`, `stockhold 1 1 0.8 12`. `stocklog 1`: a line a second.
