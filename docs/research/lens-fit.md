# Each eye's picture made for its own lens

What was black: up to and including 0.2.0 each eye's picture stood around straight ahead, 105.9 degrees across and high (2.648 units of tangent). A headset's lens doesn't see alike to
all sides: farther outward and down than inward and up. Where the lens sees past the picture, nothing is there: black. By the headsets' own numbers: a Steam Frame's eyes (59.3 degrees
outward, 50.1 inward, 49.1 up, 60.4 down) had 25.6% and 23.5% of their field black, a Quest 3's through VDXR (54, 40, 44, 55) 6.6%.

What is done (on by default, weapon.txt `lensfit`): the game draws each eye's picture for that eye's own lens. Nothing is stretched, and nothing painted in at a border.

## The picture's place and size (src/lensfit.h, src/lensfitrun.h/.cpp)

1. The headset says how far each eye sees to each side (xrLocateViews' field), and how the two eyes are turned against each other.
2. Each eye's window is moved outward and down to the middle between what the lens sees left and right, up and down. That is the split screen's own off-centre projection in views.cpp
   (OffCentre): the direction of every pixel is still right, so things keep their size and place.
3. It's made as wide as the widest side takes, with 4% to spare, and gets more pixels for it: as many a unit of tangent as before (the RESOLUTION setting's sharpness), whole steps
   of 32. A headset whose lens fits into the old width keeps the old size.
4. Limits: at most a third more pixels in all (1.15 each way), at most 3584 pixels an eye, at most 3.6 units of tangent. Past that the picture is a little less sharp, or a strip stays at
   the far outer sides (the very widest headsets).

| Headset | Pixels an eye at 75% | Across and high | Moved outward, down (shares of the picture) |
|---|---|---|---|
| Meta Quest 3 (VDXR; measured) | 2400 | 105.9 degrees | 0.121, 0.097 |
| Steam Frame (measured) | 2752 | 113.3 | 0.083, 0.097 |
| Pimax Dream Air SE (across measured) | 2400 | 105.9 | 0.105, 0 |
| Valve Index (each screen turned 5 degrees outward) | 2720 | 112.6 | 0.121, 0.009 |
| Quest 2 / Quest Pro | 2400 | 105.9 | 0.087, 0.070 / 0.087, 0.035 |
| Pico 4 / HTC Vive / HP Reverb G2 | 2432 / 2720 / 2400 | 106.6 / 112.7 / 105.9 | 0, 0 / 0.071, 0 / 0.044, 0 |
| Pimax 8KX (a strip of about 3 degrees may stay) | 2752 | 121.9 | 0.317, 0 |

Rows without "measured" are the makers' or users' numbers, near but not exact; the mod asks the headset itself.

**When.** The lens is looked at from the session's first frame on, whether the headset is worn or lies on the desk (from the VIEW space: how the eyes sit in the headset is known with
nothing tracked). So the picture has its size in the main menu already. The headset last seen is kept in `bf3vr.lens.ini` beside the DLL, and the next start has the right size at once.
Another field during play is taken once it has stood still for a second.

**Headsets with their screens turned outward** (the Index: 5 degrees each): the old code took the left eye's own direction for straight ahead. Both eyes are drawn from the middle of the
two now, each lens's sides measured from there.

## The size changed in the middle of a frame (src/resizesafe.h, overlay::BeforeResize)

The game changes its picture's size in a job of its drawing thread, at any place in a frame. IDXGISwapChain::ResizeBuffers fails while anything holds the old picture, and the game then shows
its "DirectX Error" box and ends. The overlay keeps the window's picture from the HUD's first piece till the frame's end (to take the orange markers off) and with an effect held for the right
eye: both are let go before the change. Seen on 2026-12-26: Going Hunting's targeting camera, a headset put on in the level; since then 30 changes in a row there, some of them in the
middle of a frame, without harm.

## What had to follow

- **The dark rim** (the game's vignette, in its last pass): around straight ahead of each lens and as wide as its field, or the new outer strips would be nearly black
  (src/rimpatch.h, src/rimshift.cpp, postpin.cpp).
- **What the game lays over the whole view** (blood, the red of a hit, drops, a level's dirt): about straight ahead in each eye, in one direction for both, a little larger so every corner is
  covered (eyefx.h CoverScale, overlay.cpp). The drops' pattern is counted finer by the same share.
- **The dirt a light shows on the glass**: 80 of the game's shaders are made a second time with the pattern's place moved (src/dirtpatch.h, lensroundrun.cpp).
- **A light's ghosts and halos** go through straight ahead, not through the picture's middle (flareshape.h, ownglowrun.cpp: two places in the game's own maker of them).
- **The HUD** over straight ahead, no larger than before (overlay.cpp HudPlaceFor, hudplace.h).
- Off-centre already, for the Pimax (docs of 2026-12-17): the gun's and arms' own projection, the body, the scopes' lens, the sky, VR SETTINGS, loading screens, names and signs.

## What it leaves alone (found by reading every change against 0.2.0, 2026-12-26 evening)

- **A size the player made smaller** (`[window] size` under 2400, the README's way to more pictures a second): not a pixel more than that, as sharp and as wide as bf3vr.ini's numbers make
  it, only moved to where the lens looks. (At first it was widened like the full size: 29 to 30% more pixels than in 0.2.0 at 2000 and 1600, for the very players who lowered it.)
- **A view of the player's own** (Page Up, Page Down): as wide as they made it, moved all the same.
- **No wider view at all** (`render_fov=0`) or **no size** (`size=0`): nothing is fitted, and xr_runtime.cpp's own off-centre windows go on for a headset that needs them. (At first those were
  skipped while the fit was on, so a Pimax set up like that would have had its double picture back.)
- The dark rim, and the clear middle of the blur under fire, lie about straight ahead at every width, 100 degrees and less too, where the pin (postpin.cpp) scales nothing.
- The runtime's largest picture is asked again as soon as there is a runtime: from the second start on the size comes from bf3vr.lens.ini before anybody can say how much it takes.

## Words (build\weapon.txt)

| | |
|---|---|
| `lensfit 0` | as it was before 0.2.1 |
| `lensfit 1 0` | only the dark rim as it was |
| `lensfit 1 1 0` | what lies over the whole view about the picture's own middle |
| `offcentre 0 0` | around straight ahead, but as wide as the lens takes |

## Seen, and not

In the running game, with a stand-in for the headset that shows what each eye would see: 0.0% black as a Steam Frame, a Quest 3 (VDXR and SteamVR), a Pimax, a Pico 4, an HTC Vive and Windows Mixed Reality; 0.5% as an Index
(the corners of its turned lenses). Old and new laid over each other: the middle hasn't moved or changed its size. 72 pictures a second in the desert and the parking deck
on an RTX 3080, its load up from 50 to 62% and from 58 to 76% as a Steam Frame.

Not seen: a real headset. In a very fast turn of the head a thin strip can show at the side turned to, for as long as the picture is behind the head.

Tests: tools/lensfittest.cpp, overlaytest (o48, o49), eyefxtest (k), lensroundtest (g, h), flareshapetest (j), ownglowtest (k).
