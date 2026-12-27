# Flares: the suns, the lamps, the dirt and the drops on the glass

2026-12-23. The reports of 2026-12-22: Thunder Run's sun, Operation Swordbreaker's and Night Shift's street lamps glare over half the view so nothing beside them can be made out; the pale
spots a light throws, and the drops of Comrades' sprinklers, are ovals about twice as high as wide, in both eyes. The rule for the cure: with the sun in the middle of the view an enemy
beside it can still be seen; nothing is taken away.

Read from the game's code (both builds: the same code but for its addresses), the levels' data, the shaders of the 12 missions' databases and the flares' pictures. **What is said about how
it looks is worked out; seen in the game so far: only the sun's blue ghost in Fear No Evil (below).**

## How the game makes a flare

A sun and a lamp are the same thing to it (LensFlareEntity): a place in the world, the size of what may hide it (its occluder: a sun's 50 to 5000 m, a lamp's 0.05 to 25,
the far billboards' of The Great Destroyer up to 700 with one part each), and a list of parts.
0x0178BFD0 (the 2026-12-10 build: 0x01836F30) makes a square of six corners of each part, once for each view:

- its middle: the light's place in the picture, times 1 less the part's "ray" (0: on the light; 1: the picture's middle; more: the other side);
- half its width: 1.7778 / (the view's shape as told) x its size; half its height: 1.7778 x its size; both of the picture's own half;
- both times four curves of the third degree, each held to 0..1: by the light's distance from the picture's middle, by how much of it is hidden, by its angle to its own direction, by how
  far it is; its light by four more.

In the headset the view says it is two wide to one high (the game's window) while an eye's picture is square and takes in 106 degrees. In tangents a part is so 1.27 times as wide and
**2.54 times as high** as in the flat game (55 degrees up and down, 16 to 9): twice as high as wide, 3.2 times the area.

`flareshape 1` (on without a line; src/flareshape.h): each part's two sizes multiplied for the one call by 0.786 and 0.393 (worked out from the view's own matrix, so right at any headset's
angles and any size), and put back. `flareshape 2`: the two curves by the distance from the picture's middle too, as at the flat screen's place (past its edge as at
it). Not the default: the change from the middle to the edge then ends 28 degrees up or down, well inside what the player sees. `flareshape 0`: as before.

## The suns

The size is from the part's middle to its edge, in degrees. Two numbers: with the sun in the middle of the eye's picture, and half way to its edge (34 degrees off); the size in the headset
before is the second. "Light" is the part's share of its full light, nothing before the sun; "drawn" how big it is now, or what else is done to it, besides the flat game's size every part has.
In brackets the size of what may hide it.

| Mission | The level's sun | Pixel shader | Ray | Size in the flat game | In the headset before (wide x high) | Light | Drawn |
|---|---|---|---|---|---|---|---|
| Comrades | ve_paris_carride_01, ve_paris_exterior_01, ve_paris_office_01, ve_paris_parkinggarage_01, ve_paris_stockexchange_01 (200 m) | 14b9e2a6ee6e989b | 0 | 37 / 28 | 34 x 54 | 0.24 / 0.22 | 19 / 19 degrees |
|  |  | c53f106568555509 | 0 | 0 / 52 | 58 x 73 | 0.09 / 0.05 | whole |
|  |  | c201dc354194ebac | 0 | 27 / 50 | 57 x 72 | 0.99 / 0.54 | whole |
|  |  | b2c7fb2369dbfa58 | 0.4 | 5 / 5 | 6 x 12 | 0.00 / 0.13 | left out (since 2026-11) |
|  |  | d37be9f31627a149 | 1 | 34 / 34 | 40 x 59 | 0.20 / 0.10 | whole |
| Going Hunting | ve_sp_f18_carrierdeck (500 m) | d364d3ba (part) | 0.15 | 74 / 73 | 77 x 83 | 0.05 / 0.04 | whole |
|  |  | c53f106568555509 | 0 | 16 / 55 | 61 x 74 | 0.12 / 0.07 | whole |
|  |  | c201dc354194ebac | 0 | 27 / 50 | 57 x 72 | 0.99 / 0.54 | whole |
|  |  | d37be9f31627a149 | 1 | 34 / 34 | 40 x 59 | 0.29 / 0.15 | whole |
| Going Hunting | ve_sp_f18_goinghome, ve_sp_f18_highalt (2000 m) | 14b9e2a6ee6e989b | 0 | 75 / 75 | 78 x 84 | 0.07 / 0.07 | 25 / 25 degrees |
|  |  | c53f106568555509 | 0 | 0 / 26 | 32 x 51 | 1.00 / 1.00 | whole |
|  |  | 5df2e23f (part) | 0 | 27 / 50 | 57 x 72 | 1.00 / 1.00 | whole |
|  |  | b2c7fb2369dbfa58 | 0.4 | 5 / 5 | 6 x 12 | 0.11 / 0.53 | left out (since 2026-11) |
|  |  | d37be9f31627a149 | 1 | 37 / 37 | 44 x 63 | 1.00 / 0.96 | whole |
| Kaffarov | sp_010_foggy_01, sp_010_halobrief_01, sp_010_poolhouse_cutscene_01, sp_010_poolhouse_cutscene_02, sp_010_poolhouse_underwater_01, sp_010_villainterior_01 (500 m) | e50685070c30565d | 0 | 31 / 37 | 44 x 63 | 0.99 / 0.99 | 25 / 25 degrees (and 35 %, sunglare) |
|  |  | ceef0699 (part) | 3 | 67 / 78 | 80 x 85 | 0.00 / 0.22 | whole |
|  |  | a375d198 (part) | 0.2 | 3 / 7 | 9 x 18 | 0.04 / 1.00 | whole |
|  |  | e50685070c30565d | 0 | 75 / 47 | 54 x 70 | 0.19 / 0.02 | 58 / 47 degrees (and 35 %, sunglare) |
| Kaffarov | sp_010_halojump_01 (100 m) | e50685070c30565d | 0 | 31 / 37 | 44 x 63 | 0.99 / 0.99 | 25 / 25 degrees (and 35 %, sunglare) |
|  |  | ceef0699 (part) | 3 | 67 / 78 | 80 x 85 | 0.00 / 0.22 | whole |
|  |  | a375d198 (part) | 0.2 | 9 / 18 | 22 x 39 | 0.04 / 1.00 | whole |
|  |  | e50685070c30565d | 0 | 75 / 47 | 54 x 70 | 0.19 / 0.02 | 58 / 47 degrees (and 35 %, sunglare) |
|  |  | 5df2e23f (part) | 0 | 27 / 50 | 57 x 72 | 0.16 / 0.16 | whole |
| Kaffarov | sp_010_sunny_morning_01 (200 m) | e50685070c30565d | 0 | 31 / 37 | 44 x 63 | 0.52 / 0.52 | 31 / 32 degrees (and 35 %, sunglare) |
|  |  | ceef0699 (part) | 3 | 67 / 78 | 80 x 85 | 0.02 / 0.00 | whole |
|  |  | a375d198 (part) | 0.2 | 3 / 7 | 9 x 18 | 0.04 / 1.00 | whole |
| Operation Swordbreaker | ve_sp_003_01 (1000 m) | e50685070c30565d | 0 | 42 / 49 | 55 x 71 | 0.99 / 0.99 | 25 / 25 degrees (and 35 %, sunglare) |
|  |  | ceef0699 (part) | 3 | 67 / 78 | 80 x 85 | 0.00 / 0.22 | whole |
|  |  | a375d198 (part) | 0.2 | 31 / 52 | 59 x 73 | 0.04 / 1.00 | whole |
|  |  | e50685070c30565d | 0 | 75 / 47 | 54 x 70 | 0.19 / 0.02 | 58 / 47 degrees (and 35 %, sunglare) |
| Rock and a Hard Place | ve_sp_valley_01 (2000 m) | 14b9e2a6ee6e989b | 0 | 75 / 72 | 75 x 83 | 0.08 / 0.04 | 25 / 31 degrees |
|  |  | c53f106568555509 | 0 | 0 / 26 | 32 x 51 | 0.90 / 0.49 | whole |
|  |  | c201dc354194ebac | 0 | 27 / 50 | 57 x 72 | 1.00 / 1.00 | whole |
|  |  | b2c7fb2369dbfa58 | 0.4 | 5 / 5 | 6 x 12 | 0.11 / 0.53 | left out (since 2026-11) |
|  |  | d37be9f31627a149 | 1 | 37 / 37 | 44 x 63 | 1.00 / 0.96 | whole |
| Rock and a Hard Place | ve_sp_valley_02 (2000 m) | 14b9e2a6ee6e989b | 0 | 43 / 37 | 44 x 62 | 0.08 / 0.04 | 25 / 31 degrees |
|  |  | c201dc354194ebac | 0 | 27 / 50 | 57 x 72 | 1.00 / 1.00 | whole |
|  |  | b2c7fb2369dbfa58 | 0.4 | 5 / 5 | 6 x 12 | 0.11 / 0.53 | left out (since 2026-11) |
| The Great Destroyer | ve_sp_finale_02 (5000 m) | a4663452 (part) | 0 | 52 / 57 | 63 x 76 | 1.00 / 1.00 | whole |
| Thunder Run | ve_sp_007_approachingcity (500 m) | 14b9e2a6ee6e989b | 0 | 47 / 47 | 54 x 70 | 0.18 / 0.13 | 20 / 21 degrees |
|  |  | c53f106568555509 | 0 | 0 / 52 | 58 x 73 | 0.23 / 0.23 | whole |
|  |  | c201dc354194ebac | 0 | 27 / 50 | 57 x 72 | 1.00 / 1.00 | whole |
|  |  | b2c7fb2369dbfa58 | 0.4 | 85 / 85 | 86 x 88 | 0.00 / 0.13 | left out (since 2026-11) |
|  |  | d37be9f31627a149 | 1 | 34 / 34 | 40 x 59 | 0.68 / 0.38 | whole |
| Thunder Run and Fear No Evil | ve_sp_007_citystreets (50 m) | 14b9e2a6ee6e989b | 0 | 43 / 35 | 41 x 60 | 0.98 / 0.82 | 14 / 15 degrees |
|  |  | c201dc354194ebac | 0 | 27 / 50 | 57 x 72 | 0.13 / 0.13 | whole |
|  |  | d37be9f31627a149 | 1 | 27 / 27 | 33 x 53 | 0.68 / 0.38 | whole |
| Thunder Run | ve_sp_tank_desert_01, ve_sp_tank_desert_02 (500 m) | 14b9e2a6ee6e989b | 0 | 47 / 47 | 54 x 70 | 0.61 / 0.44 | 15 / 16 degrees |
|  |  | c53f106568555509 | 0 | 0 / 52 | 58 x 73 | 0.23 / 0.23 | whole |
|  |  | c201dc354194ebac | 0 | 27 / 50 | 57 x 72 | 1.00 / 1.00 | whole |
|  |  | b2c7fb2369dbfa58 | 0.4 | 85 / 85 | 86 x 88 | 0.00 / 0.13 | left out (since 2026-11) |
|  |  | d37be9f31627a149 | 1 | 34 / 34 | 40 x 59 | 0.68 / 0.38 | whole |
| Uprising (second half) | ve_sp_earthquake2_sunset (1000 m) | ceef0699 (part) | 3 | 67 / 78 | 80 x 85 | 0.00 / 0.22 | whole |
|  |  | a375d198 (part) | 0.2 | 31 / 52 | 59 x 73 | 0.04 / 1.00 | whole |

(ve_sp_007_citystreets is the strongest of them: its glow has nearly all its light. Fear No Evil has no sun of its own switched on, but it uses that one and ve_sp_007_plaza, which has a sun
in its sky only. The suns of Operation Guillotine's and Night Shift's own data are switched off. Shaders named "(part)" are known by the first half of their data's number only: 5271d263 stands for
c201dc354194ebac, the dirt the sun lights, and so on.) Each shader has a twin for cards before Direct3D 11: 695c413cd5af425d is 14b9's.

**The sun's own glow** (14b9e2a6ee6e989b, the white one): the sun's picture (FX/LensFlares/Textures/Sun_01) at 19.8 times white in its middle. Its picture's own light falls from there to 0.62,
0.28, 0.11, 0.04, 0.015 of it at 2.5, 4.5, 6.5, 8.5, 10.5 sixteenths of the way out, so at Thunder Run's size everything within about 20 degrees was over white even in the flat game's size.
`whiteglare 0.2` (on without a line): the glow is made as small as it takes to add no more than 0.2 of white 10 degrees beside the sun, whatever the level's own light and size. Its middle stays
as bright as the level has it. `whiteglare 1`: as before. In the desert 47 degrees to 15, in the city's streets 43 to 14, before the city 47 to 20. (The first cure of 2026-12-23 dimmed it to
a tenth instead: about full white was still added at 8 to 12 degrees, and the sun was pale.)

The yellow one (e50685070c30565d, Swordbreaker's and Kaffarov's: 4 times white) is held by the same rule, after "sunglare" (0.35) as it was: 42 degrees to 25, 31 to 25. "sunglare" 0.2 and 0.1
are still to be judged beside it in the game. A scope's own picture and the flat game's own view (the mod's eyes off) are left as the game has them, to the bit.

**The blue ghost** (d37be9f31627a149): a half disc with one straight side, streaked and leaning (Textures/Flares/FE_Iris_Refractive), times 0.13, 0.35, 1.17: that is how the game's own picture
is, not a cut. It stands opposite the sun through the middle of the view. In Fear No Evil's alley it lay over half the view as a pale blue fog; with `flareshape 1` it was filmed there on 2026-12-23,
0.81 high and 0.64 wide in tangents (35 by 32 degrees), the same in both eyes; by the data the flat game's is 0.81 by 0.66. Its light isn't touched: with the sun at the same share of the way to
the picture's edge it is the flat game's.

**Swordbreaker's four** (a4a0a347b98ee53c, 52ff5995eb7ca8ff, d0a55b395f652103, 7adfd55823c31c6c). By their colours: a4a0 is lit dirt at ten times its light and 52ff a warm star (1, 0.60, 0.49) that
turns: the sun's own a375d198 and ceef0699, which Kaffarov's sun has as well. d0a5 is a plain red test shader that is in every level. The only blue one is 7adf (lit dirt at 0.22, 0.33, 1), and
Kaffarov hasn't got it: so the blue flare is most likely a lamp's, not the sun's. Not yet told apart in the game.

## The sun the sky draws itself

Thunder Run's highway kept a second big white glow with 14b9e2a6ee6e989b left out. It is no flare: on the film the smoke cuts into its core, and flares are drawn over everything. The sky's own
pixel shader (78425db3e8d75475 and its 110 other forms, with fog, clouds and smoothed edges or not) adds a sun where the level gives it a size:

    g = 1 - SunSize;  added = SunColor x SunScale x min(1, (1 - g^2)^2 / (4 pi (1 + g^2 - 2 g cos a)^1.5))        a: the angle to the sun

so it falls with the third power of the angle, and a strong one is white far out: on the highway within 10 degrees (the film's core: about 9.5). In headset or flat it is as many degrees wide; the
flat game's picture is only smaller. What it adds 10 degrees beside the sun, 1 being white, before the exposure:

| Sky | SunSize | Times white | Added at 10 degrees | With skysun 0.2 |
|---|---|---|---|---|
| Operation Swordbreaker (ve_sp_003_01) | 0.016 | 279 | 4.27 | 0.20 |
| Thunder Run, Fear No Evil: the streets (ve_sp_007_citystreets) | 0.018 | 100 | 1.93 | 0.20 |
| Thunder Run: the highway (ve_sp_007_approachingcity) | 0.005 | 800 | 1.20 | 0.20 |
| Fear No Evil's last scene (ve_sp_tank_b_executionlighting) | 0.002 | 4900 | 1.18 | 0.20 |
| Thunder Run, Fear No Evil: the square (ve_sp_007_plaza) | 0.018 | 59 | 1.14 | 0.20 |
| Going Hunting, high (ve_sp_f18_highalt) | 0.025 | 7 | 0.26 | 0.20 |
| Going Hunting's other skies, Comrades, Kaffarov, Rock and a Hard Place | 0.004 to 0.025 | 3 to 10 | under 0.2 | as it is |
| Thunder Run's desert; Uprising | 0; 0.025 | -; about 0 | nothing | as it is |

`skysun 0.2` (on without a line; src/skysun.h): the sky's draw in each eye reads a copy of its constants with a smaller SunSize, as small as it takes to add no more than that 10 degrees beside
the sun. Its middle is as bright as before; the sky, the clouds and the ground's light are as they were. `skysun 1`: as before. Through a scope the sun is the game's own. The sky is not
see-through, so `glowlog` doesn't list it.

(The blue veil over the gun on that film is the ghost above. The gun itself going white there is the level's own light on metal, SunSpecularScale 7 to the desert's 2: not touched.)

## The lamps

A lamp's parts are made by the same code, so `flareshape` has them too. The big ones besides: `lampglare 0.6` (on without a line), the light of a part on the lamp itself from 24 degrees
(middle to edge) on, all of it at 12 and under, between them between; ghosts and thin streaks whole. Night Shift's street lamps have three:

| Part | Pixel shader (its twin) | Size in the flat game | To |
|---|---|---|---|
| the big haze: the dirt on the glass lit by the lamp | 27b4d65b2147629f (2bbcef3699a70bdf) | 17 degrees with the lamp in the middle, 34 half way to the edge | 50 m |
| the lamp's own glow | b8bac5641e9208cc (477a30bca64b39f1) | 43 degrees | about 4 m |
| a ghost across the middle | 5e46959b (part) | 57 wide | |

and beside them the small red lamp (029a92c99a4fa02d), the blue one (c222e16a727633bb), the red sign (d65e44b67a584433). So the haze over the view is lit dirt, not rain. "ownglow" changes no
size: it only says for each eye whether the lamp is seen.

The big ones of the other missions, all their parts on the lamp itself, from the levels' data; sizes in the flat game in degrees from the middle to the edge; "to": how far off it still is 12 degrees
or more:

| Mission | Lamp | Size | To |
|---|---|---|---|
| Comrades | ss_earthquake_flare_white, its _2 | 44 to 73; 39 | 700 m; 100 |
|  | sp_008_flare_01_bankbathroom, _parisstairwell | 59 | 25 |
|  | shaders 32eb9e82, 39beda63, 4d4676d0 (part), at 0.16 of their light | 70 to 74 | 100 |
|  | scopeglint_star, at 0.06 | 20 | 700 |
| Operation Swordbreaker | ss_earthquake_flare_white | 58 to 62 | 700 |
|  | 1b3e4627, f5ea6ad6 (part); 62de4119, d96f23ed (part) | 56; 20 | 15; 8 |
| Uprising | 1b3e4627, f5ea6ad6 (part); 62de4119 (part) | 56; 20 | 15; 8 to 15 |
| Operation Guillotine | 90cc468f (part); 64dbd1f8 (part); illumroundflare_01, away from the middle | 43; 33; 65 | 4; 8; - |
| Night Shift, besides those above | spotlight_lenseffect_01, its _blue; the red sign | 34 to 54, 22 to 46; 34 to 46 | 25 |
|  | sp_008_flare_01; 8dcb5354 (part); ss_billboard_flare_white (faint) | 22 to 43; 40; 42 to 61 | 4; 700; - |
| The Great Destroyer | ss_billboard_flare_white, _yellow, _red, _blue | 20 to 42 | 100 to 700 |
|  | ss_subway_flare_01, _02 | 61, 24 | 25 |
| New York (its first level) | ss_billboard_flare_white | 28 to 32 | 100 |

Going Hunting, Thunder Run and Fear No Evil have none in their own files. All of these are held by `lampglare`; none was looked at in the game with it yet.

## The dirt and the drops

- The dirt: 80 pixel shaders (40 and their twins) look a pattern up at the pixel's place over viewConstants.screenSize: the pattern once over the picture. It is twice as wide as high (SD_Dirty,
  1024 x 512), its spots about round over 16 to 9 and 1.8 times as high as wide over an eye's square. Eight of them don't read their coordinate's third number, by which the first search went,
  and were found on 2026-12-23 by the tall red spots over the whole view on Going Hunting's deck: 0d657539bcf0cba4 (its red lamps; twin 7e0a0bb5fb989510), and Night Shift's be1dd4c58c78058b,
  ae9cfe1cb590527f, ed86e41044a4af35 (twins 1aa718ce3c53221a, fe9c81311557120c, 7f5cf92e353bab68; the last pair in Kaffarov's level too).
- The drops: e504e3666ebe19b8 (Comrades' sprinklers; twin 436acde64ea3a16f), a3a09eaf4ff7d0f3 (Night Shift's rain; 966480a182eb21be), 934b637fe377f1c3 (Going Hunting; 2cc9d59e400494b9): squares over
  the whole picture that count the pattern in screenSize's pixels: the window's two to one over an eye's square.
- The dirt a level hangs on the screen itself, whatever the light: ScreenEffectDirt_01_Main (c5e1435d61066610; twin 8a5f76fe1c407a4a), 2048 x 1024 of those pixels, at its full strength in Thunder
  Run, Fear No Evil, Comrades' garage and Uprising's sunset, faint in The Great Destroyer; and Guillotine's hill's own (cba40108e962b536; ed73290a86e52fb3), 1024 x 1024, towards the edges. In Thunder
  Run the part DesertIntro fades it out after the first scene: a load at any later checkpoint never runs that part and has the dirt to the end, in the flat game too. Counted like the drops, so made
  round like them.

`lensround 1` (on without a line; src/lensround.h): those draws read a copy of the constants whose screenSize makes the pattern as wide and as high in degrees as over the flat game's 1920 x 1080;
the dirt's own samplers go back and forth past the pattern's end. `lensround 0`: as before.

## What to read in the log

`Flares: each part drawn 0.786 as wide and 0.393 as high ...` (once), `Flares: the sun's own glow (the white one) is 47 degrees ..., drawn 15 degrees ...` (once),
`Sky: the sun it draws itself (size 0.0050, 800 times white) added 1.20 of white 10 degrees beside it; its size 0.0020 now, so 0.20 ...` (once a sun), `Glass: the dirt's spots round ...`, `Glass: the drops round ...` (once each, or
why not), and with `glowlog 1` every see-through draw of a picture with its size and the light it adds (never the sky).

## In pictures that aren't centred (2026-12-26)

The game sends a light's ghosts and halos through the middle of the picture, and counts the dirt on the glass from the picture's corner. In two pictures each made for its own lens (lens-fit.md)
both are other directions for each eye. So:

- the ghosts and halos go through straight ahead: the light's place is told from there before the game lays them out, and put back after (ownglowrun.cpp, two places in the game's own code;
  flareshape.h);
- the 80 shaders that show the dirt are made a second time with one number more, where the pattern begins (dirtpatch.h): its middle is straight ahead, as in the flat game's picture.

Seen in Thunder Run's desert and Rock and a Hard Place, the sun ahead: both eyes alike.
