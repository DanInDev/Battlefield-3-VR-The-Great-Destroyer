# What the mod leaves out of the game's draws

The rule (2026-12-22): every effect the game has is there, in both eyes (sparks, smoke, fire, debris, glares, rain and drops on the glass before the eyes, explosions), and nothing of
the mod takes one away. A rule that hides one thing must know that thing by itself: its own mesh, its own shader, the bones bound for that very draw; in any doubt it is drawn. The
corridor's smoke in Comrades had gone missing in one eye for single pictures because a man not posed yet was known by "drawn right after his bones were sent" (docs/research/eye-effects.md,
"The smoke that blinks").

`leftout 1` in weapon.txt (a test's word; off without its line) watches every draw the game asks for (DrawIndexed, DrawIndexedInstanced, Draw, DrawInstanced): was anything sent to the
graphics card for it before the mod was done with it? What wasn't is kept by its indexes, its first index and its pixel shader's checksum, with the place in the mod it was at.
In the log:

- `Left out: the first time: i 17676@4242 PS ... at his arms after or in a scene: ...` once a kind;
- `Left out: ONE EYE ALONE, picture N: ...`: asked for as often in both eyes, left out in one more than in the other: the fault this is for (the first four a kind, all counted);
- `Left out: N kinds of draw so far; M of them in one eye alone at some time` every half minute; the whole list as the word goes off.

Left out on purpose, and nothing else may stand in that list:

| at | what | whose wish |
|---|---|---|
| hidden, or the sun's ghost ring | the lens flare's octagon ring (PS b2c7fb2369dbfa58) | asked for, 2026-10-31 |
| the HUD's rules | hit markers, names, callouts, goal text (each its own mesh on the window) | asked for, 2026-12-22 |
| his arms after or in a scene, his hands, arms or gun, his body in a scene | the player's own arms' and body's draws where the mod has its own or the scene leaves them hanging | |
| a man not posed | a soldier's own meshes, on bones, before his first pose | |
| a gas mask | his own mask in the face instead of before it | |

The sun's yellow glare is drawn at 35 % (asked for, 2026-11-16), so it isn't in the list. An effect held for the left eye and sent again for the right one (overlay.cpp) can stand there
as left out in one eye: compare its pixel shader with eye-effects.md's table. A draw whose place is taken by one of the mod's own (his arms) counts as drawn.
