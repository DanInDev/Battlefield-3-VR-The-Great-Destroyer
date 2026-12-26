# The jet's helmet display (Going Hunting, the back seat)

What draws it, and how it is drawn for two eyes: `src/jethud.h` (the law, tested by `tools/jethudtest.cpp`) and `src/jethuddraw.cpp` (the game's side).

## What it is
- The mesh `vehicles/common/cockpits/jethud_spjet_mesh`: one draw, 1536 indices from 0, 1024 vertices of 48 bytes, no bones, drawn in the world pass (never a
  first-person batch). Hung 0.15 m ahead of the game's camera, turning with it (the look gimbal).
- Its vertices (x -0.056 to 0.056, y -0.056 to 0.056, z -0.041 to -0.016) all lie 0.1327 to 0.1345 m from the point 0.15 m behind its origin: a piece of a sphere
  round the camera, 27.3 degrees to each side and 25.0 up and down. x is to the left, y up, z ahead; the picture's u runs against x, its middle at the mesh's.
- The UI draws the symbols into a picture of its own (SPJetScreen, render to texture); the glass's shader shows it.

## How the game's shaders place a mesh (4251 shaders dumped 2026-11-05)
- Every mesh's vertex shader: `(worldMatrix * vertex - cameraPos) * crViewProjMatrix`, `worldMatrix` in `$Globals` (b0, three rows at 0), or the same rows
  from a vertex buffer when instanced (`dxVectorBufferOffsets`); `viewConstants` in b2, 352 bytes: `viewMatrix` 48, `projMatrix` 112, `viewProjMatrix` 176,
  `crViewProjMatrix` 240, `cameraPos` 320, `transparentStartAndEndAndClamp` 336. So a copy of that block with its matrices moved moves what is drawn
  (`effects::DrawMovedBy`).
- Three pixel shaders there read a `texture_vehicleHud` (738da1a9d65416ff with `external_HUD_Warning` and `external_FLIRData`): `shaders.cpp` tells
  `jethud::NoteShader` of every shader whose code names it.

## What was wrong in the headset
The headset's eyes stand elsewhere than the game's camera (the seat's fixed point, the head's own place, 32 mm to each side), the glass 13 cm off:
seen double, swinging by the camera's sway in the jet (up to 26 cm; 8 cm to the side is about 28 degrees), cut by the 6 cm near plane at times.

## What the mod does
Each eye keeps its own turn and angle, and sees the glass from the game camera's own place: both see the same thing in the same direction, as far off as its
target, with every symbol where the game computed it. The draw's own build and eye are told by its `cameraPos` among the last eight builds (within 1 mm);
the camera it hangs from by the draw's own `worldMatrix` when it stands in the block the mod keeps, else by the build. Whatever isn't told, or would
move more than a metre, is drawn as the game does, and the reason counted (`jethudlog 1`).

The glass is turned about the aim's own line so that its up is the head's (`jethudroll 1`): the game's camera rolls with the jet, about 0.33 s behind it, and
the display stood 30 to 50 degrees tilted in a rolling jet (seen in the game 2026-12-21). Its middle stays where the game aims.

## The target boxes
Another layer (JetTrackingAndLocking), orange, in the HUD's flat picture over everything; they don't come through the soldier's world icons' code (its hook was
never called in the seat, 2026-12-21). The game places each by its own camera; one outside that camera's picture waits at the layer's edge (0.936 of its half
height). So in the back seat `overlay.cpp` takes the HUD's orange off as everywhere, and lays what it took again, for each eye, in the directions the game's
camera has for the layer's points (`jethud::LayerFor`), by the camera of the very glass drawn in this picture.

What that camera sees across the layer, from one film (hud6, 2026-12-21 21:15:52): the locked target's box at (-0.387, -0.664) of the layer, an aircraft
at (-0.49, -0.36) in the camera's tangents. With 65.0 degrees top to bottom and a layer twice as wide as high the box is (-0.493, -0.423): right across to 0.01
and 3 degrees low; with a square one (-0.25, -0.42), 12 degrees off. The layer's icons, square in the game, come 17 by 36 pixels in an eye's square: laid out
2 to 1 as well. The 3 degrees may be the layer's age in a turn, or the angle: `jethudboxscale` and `jethudboxlag` try both in the game.

## weapon.txt
`jethud 0|1|2`, `jethuddepth M` (0 at infinity), `jethudscale K`, `jethudroll 0|1`, `jethudlog 1`, `jethudboxes 0|1|2` (0 taken off, 1 on their targets, 2 as the
game draws them), `jethudboxscale K [W]` (their angles off the aim times K, the layer W times as wide as high: 1 and 2), `jethudboxlag N` (by the camera of N
pictures ago).
