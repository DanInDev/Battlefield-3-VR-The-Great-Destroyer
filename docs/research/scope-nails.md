# The ACOG's "nails" with the eye at it (weapon.txt `nearslab`)

With the eye pressed close to the ACOG, its bolts and nuts are seen through its housing and its lens. Built 2026-12-21 (lane-scopes-1221), behind the
weapon.txt word `nearslab`, then off by default, **on since** (`src\nearslab.h`, `kOnByDefault`). When this was written: built and tested offline; **not run in the game yet** (section 5).

## 1. The cause

- The depth of the game's picture starts 6 cm in front of the eye. The world's stays there (a nearer plane makes far things flicker), so the held
  gun's draws, which come nearer than that, are drawn with nothing cut off at the near plane (`skin.cpp` `NoNearCut`).
- The graphics card then gives everything nearer than 6 cm the depth 0. The whole back of the sight is one flat sheet, the test is "nearer or as
  near", and whatever's drawn last wins. Within the ACOG's one draw (9273 indices) the housing comes first and the mount's nuts, the top cap and the
  four hex screws after it, so they come through it.
- The ACOG mesh's runs, by triangle: housing 0-622 and 991-2099, mount nuts 655-990 and 2879-3058, top turret 623-654 and 2100-2171, the four hex
  screws 2172-2547, the eyepiece's rear ring 2687-2878. The lens is its own draw (72 indices).

## 2. The fix

While the eye is near the held gun, each of its draws is made in two halves that meet at the plane (`src/nearslab.h`, `src/nearslabrun.cpp`):

- **the near half**, 3 mm to 6 cm: the same place in the picture, but its depth has a near plane of its own (3 mm), squeezed by the viewport into the
  nearest 1/2048 of the depth's range. It goes 0.02 mm past the plane, so there's no crack.
- **the far half**, past 6 cm: the game's own numbers, cut at the plane as the game would. Its depths are the same bits as before.

The world's draws, its near plane and its depth are untouched, and the near half is in front of all of it, as it was. Nothing nearer than 3 mm to the
eye is drawn (before, everything in front of the eye was).

- **Which draws:** those inside `NoNearCut` that go through `DrawWithPalette`, `DrawRangesWithPalette` and `DrawRoundHole`: the rifle, its parts, the
  other held guns, the hands on them. Not the glove patch, Dima's sleeve ends, or a lying gun drawn for hosting: they're as before.
- **Which numbers are changed:** the mod's own copy of the draw's view constants (352 bytes, both its view-projections: the one from
  the camera's place at +240, which the guns' vertex shaders read, and the one at +176, which none does; or the 80-byte one), bound for the near half
  only. The game's buffers are never written or read.
- **When:** the eye within 25 cm of the gun's line, ending past 30 cm, decided by the frame before for the whole frame, so a gun's depth pass and its
  colour pass always agree. If one of its draws comes with no view known, all of it is left as before from the next frame, for 5 s, then it's tried again (10, 20, 40, 80 s after).
- **Cost:** twice the held gun's draws while the eye is near it; one relaxed load a draw otherwise.

## 3. The word and the lines

- `nearslab 1` on, `nearslab 0` or no line off, `nearslab 2` on with a line a second, and going on past a draw whose view isn't known (a test).
- `Near slab: on ...` / `off ...`; `Near slab: the eye N cm from the held gun's line: drawn in two halves from here` / `drawn as before` (12 at most);
  `Near slab: a held gun's draw came with no view known: all of it left as before ... for N frames, then tried again` (the refusal, said five times);
  with 2: `Near slab: in the last second N draws in two halves, N with another view (as before), N with no view known`.

## 4. Offline (tools/nearslabtest.cpp)

The draws are made for real on a software graphics card (the same clip, viewport and depth rules), two against one.

- Where the two halves meet: a floor drawn through the plane, 272,578 pixels, 224,256 of them nearer than 6 cm: none missing, none drawn twice, none of
  the far half's depths changed, none of the world's pixels.
- The ACOG's own mesh with the eye at it, 44 eye places: **127.3 square degrees of the picture show the wrong part on average now, 1.31 in two halves**
  (4.85 at the worst place). What's wrong now is the nuts and hex screws through the housing and the lens; with the two halves they're gone
  (`nearslabtest`'s pictures, `build\fits\nails`).
- What's left: the first 0.05 mm past the plane has a depth nearer than the near half's end, so where a face lies right on the plane a line about a pixel
  wide can still show the part behind. Squeezing the near half more makes it smaller (6 cm cut into fewer steps: at 1/4096, 4 of 58 places can't tell
  0.1 mm apart); 3 mm and 1/2048 is the most that tells 0.1 mm apart everywhere. (2 mm and 1/1024: 2.63 square degrees.)

The other sights were worked through on 2026-12-09 with the same split in a slower model (EoTech, Kobra, PK-AS, the rifle's own irons): at most about
1 square degree wrong at any eye place.

## 5. In the game

**First run, 2026-12-21 (Operation Guillotine, the SCAR-H), with the build that changed +176 alone:** the near half was still cut at the game's plane, so
the stock stood open at the eye. Now both are changed (`NearBlock`, nearslabtest n7); that hasn't run in the game, and the eye was never at the glass in
that run.

Nobody in the headset; the M4A1 or M416 with the ACOG in hand (Operation Swordbreaker), `nearslab 0` first, then 1.

1. The eye pressed to the eyepiece (`standin` with the sight at the eye, 1 to 3 cm behind it), both eyes filmed. With 0 the nuts and hex screws show
   through the housing's rim and the lens; with 1 the eyepiece's ring covers them, and the lens's picture is whole.
2. The log: "drawn in two halves from here" as the sight comes up, no "no view known". With `nearslab 2`: the second's count above 0, "no view known" 0.
   If it isn't 0, the refusal is the thing to look at: which draw it was, and what its slot had.
3. The gun carried from the hip to the eye and back, 16 frames in a row: no flicker as it starts and ends, no line across the gun 6 cm from the eye.
4. The same with the EoTech, the Kobra, the PSO-1 and a gun with irons alone; the hands; the scope's own picture (the glass still filled).
5. Frame time with the sight at the eye, 0 against 1.
