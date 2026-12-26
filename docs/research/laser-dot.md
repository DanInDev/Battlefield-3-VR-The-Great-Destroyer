# The laser's dot on the held gun's beam (weapon.txt `laserdot`)

The owner, 2026-12-09, Operation Guillotine with the 870 MCS: the beam follows the gun in the hand, but the dot "is on the wall wherever I'm
looking at, rather than sticking to wherever my gun is aiming at", and it sways with the walk. The game's dot is a light (`ANPEQ2`, a
SpotLightEntityData) on the game's own first-person gun, in front of the game's camera (which follows the head and the walk's sway), along the
irons' line: 30 to 50 cm from the held gun's beam (scar-h.md section 6).

This work gives the held gun its own dot: lit where the beam's own line meets the world, in each eye, by that eye's own depth. It was built on
2026-12-09 (branch lane-laserdot-1209) and brought onto the code of 2026-12-16 (branch lane-laserdot-1216, on 966aade: after the port to the game's
update of 2026-12-10 and the new guns' rows; section 15 says what changed). It is behind the weapon.txt word `laserdot`, **off by default**, until the
in-game runbook (section 12; in Comrades section 16) and the owner's check (section 13) pass.

**Status on 2026-12-16:** built and tested offline. Every target builds with no warning. `laserdottest` passes 124 of 124 checks (123 and 1 skipped
without the surveys' own lines in `build\survey`) and `laserdotpics.ps1 -SelfTest` 14 of 14 (section 10). **The dot itself hasn't run in the game: none has
been drawn, with `laserdot 1` or 2.** Its surveys have, the same morning in Comrades, nobody in the headset (section 12, "R1 so far"): survey 1 on four
guns, the UMP-45, the G36C, the SG 553 and the P90, whose emitters are in; surveys 2 and 3 on the UMP-45 alone. **Still wanted from the game:** the H2
hide's constants (survey 3 found no draw of the light's own), the first-person stencil bit (what the beam's draw had is below; not settled) and the
emitters of the guns not read yet: the 870 MCS (Guillotine's, the owner's report), the Saiga 12K, the AEK-971 and the MP7. Until the hide is ready,
`laserdot 1` refuses to draw and logs why, so the game's dot stays and there are never two dots. `laserdot 2` (the test) shows both dots.

**2026-12-21 (lane-scopes-1221):** a third way to hide the game's dot, H3, is built: `laserdot 1` no longer waits for survey 3 or `laserdothide 1`
(section 17, with the held gun's flashlight moved too, `lightmove`). Offline only.

## 1. The choice: the mod's own dot, the game's skipped

The mod's dot is not a sprite placed at a ray's hit. In each eye, right after the held gun's beam is drawn, one small "projector" draw lights the
world's pixels that sit on the beam's line inside the laser light's own 0.22-degree frustum, by that eye's own depth. The game's ray cast along the
line only says where the light must stop (the first thing it meets), so nothing behind that is lit. The game's own dot is skipped where its light is
drawn (H2), or switched off in its data (H1, the fallback).

Why this way:

- **Exact, with no lag.** The line is the beam's own drawn bone, in the very draw and view the beam is drawn with; the surface is this frame's
  depth. Head turns and moves, the walk's bob and the aim's limits never reach it.
- **It sits on what is seen.** Physics meshes are coarser than drawn ones, and a ray answers 1 to 2 frames late: a sprite at the ray's hit would
  float or sink, and trail the beam in a swing. Here the ray only sets the cut, recomputed each frame as this frame's line crossing the hit's plane.
- **Both eyes right by construction:** one world point is lit, so both eyes see it on the wall.
- **Walls, the gun and the hands hide it with no extra work.** A covering wall's pixels are not on the line. First-person pixels have the
  first-person depth (squeezed under 0.25 m) and, once measured, the first-person stencil bit.
- **Least risk.** Nothing is written into the game's memory (except the fallback H1). The graphics card reads the depth through views; the
  processor never reads memory mapped for the card. The game's state is saved and restored the proven way (skyrays). Cost: about 45 state calls, one
  UpdateSubresource and one Draw(4) an eye, and one ray a frame on the game's own thread.

Why not move the game's light onto the held gun's line: it needs a write each frame into a live entity found by a heap scan, at an unknown moment
of the frame (a crash risk); it is a frame late (1.4 degrees at 100 degrees a second); it stays on the irons' line, not the beam's (3.9 cm and 0.3
degrees apart on the 870); and the light casts no shadow and sits 30-50 cm from the eye, so thin things in front would leave a second dot behind
them. Only its data write survives, as the hide's fallback H1.

## 2. The files

New, each its own module (the other lanes' code untouched):

| File | What it holds |
|---|---|
| `src/laserrows.h` | The per-gun table (section 3), the beam's draw key and length, the game's dot data (tanHalf 0.00192, colour (1,0,0), intensity 100, radius 500), the defaults (brightness 30, size 1), the H2 constants and the first-person stencil bit (to fill from the surveys), the measured emitters (four guns' in since 2026-12-16, the rest to fill), H1's float signature |
| `src/laserdotmath.h` | Header only, no D3D: the line from the bone, the beam's identification, the cut from the ray's hit, the chain past the own body and glass, world and draw space, the projected strip, the 352-byte constants, the shader's sum on the processor (`ShadeAt`, for the tests), the hide's decision, the gates, anchor B's parking |
| `src/laserdotdraw.h`, `.cpp` | The D3D11 part alone (it links only d3d11 and d3dcompiler, so the WARP test runs the real code): HLSL compiled once on a thread of its own (vs_4_0/ps_4_0), its own states, two 352-byte constant buffers (one an eye), the depth views' cache (at most 4), `DrawDot` (checks, saves, draws, restores), the LaserProjection texture's copy |
| `src/laserdot.h`, `.cpp` | The glue: the words, the hooks, the ray, the hide (H2 and H1), the surveys, the log |
| `tools/laserdottest.cpp` | The offline tests (section 10); target `laserdottest` |
| `tools/laserdotpics.ps1` | The pictures' measure for the runbook: per eye the dot's middle and width, the beam's line fitted from its own thin red pixels and the dot's distance from it, the log's predicted pixel against the dot found, the dot's disparity against the wall beside it; `-SelfTest` |

The hooks into existing files, each a few lines:

- `src/skin.cpp`
  - the weapon.txt reader: the words of section 8 (before the chain's `strstr` words, `hide` being one), their reset when weapon.txt is gone, and
    the calls after the read;
  - `HandleUpload`: `laserdot::NoteUpload` for the constants uploads, only while H2 or survey 3 needs them;
  - `Map`: `laserdot::NoteMap`, only while H1 may look through the game's memory (section 7);
  - `DrawHeldPart`, hook 1, inside the locked block after the AttachOn block: `NoteHeldDraw` (a laser gun's body colour draw in a hand arms the
    hide; the draw 12/0 is told for its beam or not, `SightOwnRow` keeping the ACOG's chevron, also 12/0, out);
  - `DrawHeldPart`, hook 2, right after `noting.End` (outside the host's noting, so the dot's draw is never noted as the gun's): `ViewOfDraw`, then
    `AfterBeam` with the palette the beam was drawn with (`bones`), the draw's `WorldPlacing`, its view and eye;
  - beside the held guns' table, a check at compile time (`LaserRowsHeld`): every body number in `laserrows.h` is a held gun's, in one laser row
    only, and the 870, the MP7, the G36C, the SG 553 and the P90 each have their row.
- `src/effects.cpp`, `.h`: `HiddenPs`'s first line asks `laserdot::HideGameDot` (`HiddenPs` is asked by every draw type, so one line covers them);
  `NoteDraw` keeps the draw's type and count for survey 3's lines; `Draw0` and `Draw1` call `laserdot::BeforeSky` (anchor B); `DrawOwn`, the
  game's own Draw unhooked, which the dot's draw goes through, so none of the mod's hooks see it.
- `src/xr_runtime.cpp`: `laserdot::OnFrame()` beside `ground::OnFrame()`.
- `src/ground.h`, `.cpp`: `SweepHit::micros`, the cast's own time, for the log.
- `CMakeLists.txt`: `src/laserdot.cpp` and `src/laserdotdraw.cpp` in bf3vr; the `laserdottest` target.

Nothing touches `injector\`, `hands.cpp`, the left glove's drawing, the grenades, the magazine files or `usepoint.h`.

## 3. Each laser gun, and the dot's look

Places on `Wep_Root` (x toward the gun's left), read from the game's files:

| Gun (body) | Beam emitter | Light place, pitch | A held kind today |
|---|---|---|---|
| 870 MCS (12246) | (0.0269 0.1013 0.8657); module `pistol_laser_1p` at (0.0146 0.1013 0.8351) | (0 0.1298 1.000), -0.30 | yes (`pumpbyhand`) |
| Saiga 12K (14970) | (-0.0329 0.0553 0.6908) | (0 0.100 0.750), 0; a torch too (Kaffarov's kit) | yes |
| AEK-971 (21585) | (-0.0308 0.0901 0.6710) | (0 0.100 1.000), -0.15; a torch too | yes |
| UMP-45 (19314) | (-0.0374 0.0157 0.6150) | (0 0.0800 0.6500), -0.35 | yes |
| MP7 (24186) | (-0.0300 -0.0001 0.4959) | (0 0.100 0.500), +0.20 | yes, with `mp7 1` (off by default) |
| G36C (21105) | (-0.0451 0.0467 0.6797) | (0 0.0752 0.7163), +0.05 | yes, with `g36c 1` (off by default) |
| SG 553 (17937) | (-0.0352 0.0247 0.6801) | (0 0.0550 0.7344), -0.10 | yes, with `sg553 1` (off by default) |
| P90 (16398) | (0.0305 0.0721 0.5055) | (0 0.1004 0.5103), -0.50 | yes, with `p90 1` (off by default) |
| PDW-R | (-0.0002 -0.0025 0.5884) | (0 0.100 0.5625), -0.20 | not yet (body 0) |
| USAS-12 | (-0.0492 0.0563 0.6970) | (0 0.100 1.000), +0.20 | not yet |
| DAO-12 | (-0.0001 0.0182 0.7403) | at the emitter, +0.05 | not yet |

- These 11 are every gun a campaign kit gives a laser (the kits gone through again on 2026-12-16), and each emitter is the beam object's own place in
  its gun's file to 0.07 mm, with no turn. The eight held ones' emitters, light places and pitches were read again from the updated game's own files
  (`gamesounds --dump`, section 15): all the same.
- The eight held ones are each held by their `Wep_Root` (skeleton bone 1 at the frame bone's entry of the body's palette, read from each gun's mesh
  with `gamesounds --mesh`), so the emitter here is where the drawn beam should start on the mod's frame.
- A gun whose own word is off is the game's own gun, with the game's own beam and dot: `DrawHeldPart` leaves its draws alone, so nothing here runs.
- A gun that becomes a held kind later gets the dot with no code of the dot's: only its body number goes into its row. No per-level code anywhere.
- The M416's beam socket (-0.0394 0.0652 0.7149) is kept (`kM416Emitter`): the M416 is drawn through the rifle path, not `DrawHeldPart`, so it
  gets a hook of its own only if a mission gives it the laser.

**The line, the same for every gun.** The beam is `laserbeam_1p_mesh`, draw 12/0 (depth 12/12): two crossed quads 0.5 mm either side, z from 0 to
1.396 m along its bone 0 (decoded from the mesh's positions). So the line is the drawn bone 0's origin E, along its +z, D. The table's emitter is a
check on the identification, not the line's source.

**Which draw is the beam:** key 12/0; the kind in the table; not a sight's own draw; and rel0 (the inverse of the gun's frame times the game's bone
0) pointing along the frame's +z within 5 degrees, starting 0.45 to 1.2 m ahead and within 0.15 m of the axis. Once a gun's emitter is measured
(survey 1), also within 3 cm of it (the frame bone may not be `Wep_Root`, so the measured place is kept per gun): so on the UMP-45, the G36C, the SG 553
and the P90 since 2026-12-16, each read on the table's own place to 0.1 mm (their frame bone is `Wep_Root`).

**The ACOG's chevron, and why the least distance is 0.45 m** (0.3 till 2026-12-16: the review's finding). The chevron is a draw 12/0 too, and lies along the
gun. Unzoomed it's told by "not a sight's own draw": the ACOG's body, 9273/12 in `kHeldSights` (`acog::kBody`), is drawn just before it. Zoomed, the
game draws the ACOG as another model, its body 6705/12, which no table has, so the chevron was taken for the beam: the dot where the ACOG points, from
the ACOG. Its bone is the ACOG's socket, by the blueprints 0.331 m (the AEK-971's) to 0.418 m (the P90's) ahead on the eight held guns of the table
(all eight carry an ACOG); at 0.3 every one of them passed, at 0.45 none does. The nearest beam starts 0.496 m ahead (the MP7's). The beam's start is
the gun's own, fixed on it, so the least distance never hides the beam at a wall up close: how near the wall is has no part in it. Not taken instead:
the zoomed ACOG's body counted as a sight's own: the beam's draw and the chevron's have the same key, so on a gun with both, one drawn right after the
zoomed ACOG's body would have been refused whichever it was. (No campaign laser gun carries a magnified scope: section 14.)
Both sides as the game had them on 2026-12-16 (Comrades, the build of before the change): the chevron zoomed at 0.3776 m on the G36C and 0.3906 on the
SG 553 (`build\survey\g36c_ACOG_glass.txt`, `sg553_ACOG_glass.txt`), the blueprints' places to 0.5 mm; the beams from 0.6797 m on the G36C, 0.6801 on the
SG 553, 0.6150 on the UMP-45 and 0.5055 on the P90 (survey 1: `g36c_laser.txt`, `sg553_laser.txt`, `ump45_laser.txt`, `p90_laser.txt`), each within 0.1 mm
of its emitter in the table.

**The look**, the same for every gun (the first-person ANPEQ2's data, dd9e6045 in prefab ce7bc643):

- Size: a frustum 0.22 degrees across (tanHalf 0.00192: 3.8 cm at 10 m). In the headset's picture (2400 px over 106 degrees) the frustum is 2.57 px
  across at 1 m, 2.95 at 2 m, 3.35 at 10 m and 3.47 at 200 m at the picture's middle, more toward its edges, and never under 1.5 px (a floor of 0.75
  px for its half). The Gaussian's brightest half is about 0.8 of that across.
- Colour: (1,0,0) x brightness (30 by default: about intensity 100 on an albedo of 0.3), added into the eye's HDR picture before the game's bloom
  and tone map, so they treat it as their own. Times max(|N.D|, 0.25), N from the depth's own derivatives; constant with distance to 500 m, as the
  light's radius and attenuation offset (500, 500) make it.
- Shape: the game's LaserProjection texture, copied once (CopyResource, never the processor, never kept by reference) from the game's light draw
  that survey 3 finds. Until its description is known: a round Gaussian exp(-4.5 r^2) over the frustum.

## 4. Each frame

The render thread, `laserdot::OnFrame()` beside `ground::OnFrame()`:

1. The dot's frame count; a survey's end said.
2. The hide's arming: H2 looks at draws only while `laserdot 1` is on, its constants are known and a laser gun's body was drawn in a hand this frame
   or the last (the G-buffer comes before the lighting).
3. H1's step (section 7).
4. Nothing more while off.
5. The shaders: compiled once on a thread of their own (no frame waits for the compiler), then made on the game's device here.
6. The ray: the pending one taken with `ground::SweepBack`; the player's own body or glass met is passed (the next ray 2 cm past the hit, 3 links
   at most); else the hit kept (point, normal, kind, material, micros, time). The next asked along the world line eye 0 posted (from 2 cm ahead, 100
   m long, flags 0x85: the knife's 0x95 with ragdolls kept), only while a beam was drawn in the last 2 frames: one ray at a time, at most one cast a
   frame of ground's six.
7. The once-a-second line (section 9).

The game's level thread: ground's own hook casts the ray (SEH-guarded, try_lock, never waits). No new code there.

The game's render threads, eye 0 then eye 1:

- G-buffer pass: the held gun's body colour draw; hook 1 arms the hide.
- Lighting pass: the game's laser light's draw; `HiddenPs`, then `HideGameDot` skips it (H2). Its constants come through `NoteUpload`.
- The beam's draw 12/0, wherever it is. Hook 1 tells it; hook 2 then:
  - the line from bone 0 of the palette it was drawn with;
  - from eye 0 only, the world line posted for the next ray;
  - the cut from the latest hit, brought into this draw's space with its placing (fromWorld times the hit less the origin);
  - the constants and the strip;
  - **anchor A**: when the draw's first target is this eye's own picture (one R16G16B16A16_FLOAT target of the eye's size, one sample), the dot
    drawn now;
  - **anchor B** otherwise (a G-buffer pass): the constants parked for this eye and frame;
  - one dot an eye a frame, whichever anchor comes first (a parked one is dropped when anchor A draws, and the sky draws none for an eye already
    drawn).
- The sky's draw (`Draw0`/`Draw1`: 6 vertices, `shaders::IsSky`, the eye from `overlay::EyePicturesSoFar`): a parked dot of the same eye and frame
  drawn just before it; one of another frame is never drawn, only counted.
- After that: the post-process, the stream view and the HUD, untouched.

## 5. The draw in each eye

The 352 bytes of constants: invVP (the inverse of `ViewOfDraw`'s vp, the draw's own view-projection as the card used it, re-widened; inverted in
doubles), the eye's place O and forward F (from viewToArms), the depth model (near 0.06, k 1.00001, the nearest world 0.25 m: `depth3d::DepthModel`),
the first-person stencil bit (0: not used yet), the line (E, D, X, Y), tanHalf x size, tNear 0.05 m and tFar (the cut and its margin, at most 500 m),
the colour x brightness, the least half-footprint 0.75 px, 2/W, 2/H, the pixel's angle, the texture's use, and the strip's 4 corners in NDC (the
line from tNear to tFar projected, as wide as the dot's largest radius in pixels plus 3; seen end-on, a square round E).

The vertex shader takes the corners by `SV_VertexID` (a strip of 4, no vertex buffer, no layout). The pixel shader, its derivatives taken before any
test, a rejected pixel adding 0 (no discard):

1. d = the depth at the pixel; the sky (d >= 1): none.
2. The first-person stencil bit set: none (the gun, the hands, the beam).
3. z = near / (k - d); under 0.25 m (the first person's squeezed depth): none.
4. The pixel's ray from invVP; P = O + ray x z / (ray . F).
5. t = (P - E) . D; outside [tNear, tFar]: none.
6. q = P - E - t D; h = max(t tanHalf, 0.75 x the pixel's angle x |P - O|); uv = (q . X, q . Y) / h; outside [-1, 1]: none.
7. shape = LaserProjection at uv, or the Gaussian.
8. lit = max(|normalize(cross(ddx P, ddy P)) . D|, 0.25).
9. rgb = colour x shape x lit x (t tanHalf / h)^2, alpha 0 (the blend writes red, green and blue only).

Refused, each reason said once, nothing changed: in a scope's own picture; the shaders not made; a geometry, hull or domain shader bound; unordered
access views on the output merger; the first target not the eye's picture (at anchor A that parks it instead); more than one sample; no depth to read
(the DSV's texture, or one bound to the pixel shader, typeless 24/8 or 32/8 with shader-resource binding, the eye's size).

Saved, set, drawn, restored: the input assembler's layout and topology; the vertex and pixel shaders, their slot-0 constant buffers with their
D3D11.1 ranges, the pixel shader's views t0-t2 and sampler s0; the rasterizer state (the viewport and scissors are never set: the eye's own stay);
the output merger's 8 targets and DSV, blend state, factor and mask, depth-stencil state and reference. The eye's constant buffer is filled with
UpdateSubresource (a DEFAULT buffer, whole, no box: safe on deferred contexts). The output merger is set to the picture alone (the depth unbound as a
target) before the depth is bound as a view; the views are put back before the output merger, so the depth is never bound both ways. The draw is
`effects::DrawOwn` (the unhooked Draw). Every reference taken is released.

## 6. The ray and the cut

- The cut is where this frame's line crosses the hit's plane, ((H - E) . N) / (D . N), when |D . N| >= 0.02 and the crossing lies within 0.5 m + 0.1 x
  cut of the hit: a sweep across a wall stays exact though the ray is 1-2 frames old. Otherwise the hit's own distance along the line.
- No hit within 100 m, no answer yet, older than 400 ms, or the ray cast off: no cut (to 500 m). The game's own light casts no shadow either.
- Margin: 0.1 + 0.05 x cut + cut x tanHalf / max(|D . N|, 0.02).
- Accepted at edges, counted in the log: a 1-3 frame blink when the beam leaves a near thing, and a 1-3 frame second dot when it lands on one.

## 7. What hides it, and when

The mod's dot is drawn only when all of these hold: `laserdot` 1 (with a hide ready) or 2; this eye drew a held laser gun's beam this frame (which
covers the light key and the zoom, both hiding the beam's socket, the gun put away, cutscenes, and any gun that isn't the mod's); the gun in a hand
(a lying gun shows none); not in a scope's own picture; the checks of section 5; and per pixel: not sky, not first person, past tNear, before the cut
and its margin, inside the frustum. A wall in front shows its own pixels, which are off the line.

The game's dot is hidden only with `laserdot 1`, and only by one of two ways:

- **H2** (the first choice): a draw is skipped when the mod drew a held laser gun's body this frame or the last, its pixel shader is the learned
  light's (`shaders::ChecksumOf`), it binds the LaserProjection texture (sparing the flashlight), and the constant buffer noted this frame holds the
  first-person light's place within 15 cm of the game's gun body times the row's light place (sparing enemies' third-person lasers). Its constants
  come from survey 3 into `laserrows.h` (`kLightPs`, `kLightCbSlot`, `kLightCbSize`, `kLightCbOffset`, `kLightSpace`, `kTextureSlot`,
  `kLaserTexture`): all unknown at this commit.
- **H1** (the fallback, `laserdothide 1` with `laserdot 1`, if survey 3 finds no light draw of its own): a scan of the game's memory, once a level
  (again a minute after nothing is found), on a thread of its own at the lowest priority, for the first-person data's floats (500, 100, 500, then 0,
  0.1, 0.22, 1, 0.15, 0.15 within 160 bytes: the OrthoWidth 0.15 tells it from the third-person data's 5). The intensity is written 0 after its page
  and the 9 floats are read again; read again each second (changed by a load: forgotten, looked for again); 100 written back when `laserdot` is not 1
  or the word is gone. Its memory rules:
  - only committed pages of plain PAGE_READWRITE (never PAGE_GUARD, PAGE_NOCACHE or PAGE_WRITECOMBINE), read with ReadProcessMemory (a page
    freed meanwhile fails, never faults);
  - **never what a Map hands out**: while H1 may look, the Map hook notes the allocation each Map's memory is in, and the scan leaves those
    allocations out (it starts 3 s after H1 is asked, so the frame's maps are noted first; past 128 allocations it doesn't scan at all); a candidate
    or a write target inside one is refused. The memory the game maps for the graphics card reads uncached on AMD's cards and isn't always marked so
    on NVIDIA's, so the page test alone isn't enough;
  - copies on threads' stacks left out; the scan's own buffer left out and zeroed after, and the check's floats zeroed, so no copy of the signature
    is left for a later scan to find.
  - **What H1 costs:** the data is one object every first-person laser shares, so it takes the game's dot off every laser gun, not only the held one.
    With `laserdot 1` and `laserdothide 1`, a laser gun the mod doesn't hold (its own word off; the PDW-R, the USAS-12, the DAO-12) has its beam and no
    dot at all. H2 has no such cost: it skips the draw of a held gun's light only.
- Until one of them is ready, `laserdot 1` refuses (logged, the game's dot as it is): never two dots outside the `laserdot 2` test.

## 8. The weapon.txt words (all off by default; no bf3vr.ini key until the owner says yes)

- `laserdot 1 [brightness 30] [size 1.0]`: the mod's dot, the game's hidden (refused till a hide is ready).
- `laserdot 2 [brightness] [size]`: both shown (a test, for comparing the look).
- `laserdot 0` or no line: off, the game's dot as now.
- `laserdotsurvey 1|2|3`: 8 s of a survey's lines (1 the beam's draw, 2 the ray, 3 the light's draw). Each read of weapon.txt with the line starts
  it again: take the line out after its 8 s.
- `laserdothide 1`: H1 (with `laserdot 1`).

## 9. The log lines (prefix "Laser dot:")

- On a change of the word: "on: the mod's dot on each held laser gun's beam (brightness 30, size 1.00); the game's dot hidden by skipping its
  light's draw (H2)"; or "... once the game's dot is switched off in its data (H1, laserdothide 1); till then not drawn"; or "on, not drawn: the
  game's dot can't be hidden yet (run laserdotsurvey 3; or laserdothide 1 for H1)"; or "test: both dots shown (laserdot 2: ...)"; or "off: the
  game's dot as the game draws it".
- Once a gun a launch: "870 MCS (12246): its beam is draw 12/0, from (x y z) on its frame along (x y z), N mm off the table's emitter"; or "draw
  12/0 on the ... isn't its beam (why: its start, axis and angle)".
- Once an anchor: "drawn right after the beam in each eye's picture (WxH RGBA16F, depth F read in place, stencil bit 0x..)"; or "the beam is drawn
  before the lighting (n targets, the first format f, WxH): its dot drawn at the eye's sky"; "drawn at the eye's sky (...)".
- Each refusal once: "not drawn: <reason>", "not drawn at the beam: <reason>", "not drawn at the sky: <reason>".
- Each second while a beam is drawn: "<gun>: drawn L d/b R d/b (A|B|A+B|-); line from (x y z) along (x y z); ray: static at 7.42 m, material 113, 2
  frames, 41 us | nothing within 100 m | lost | waiting; cut 7.42 m, the dot at (x y z) in the world; the dot at L (x y) R (x y) of WxH; <the hide>
  [; N parked for another frame, N cut jumps]". The world point is for R4 (unchanged within 5 mm while the head moves); the two pixels are each eye's
  dot's middle as drawn, which `laserdotpics.ps1` checks the pictures against.
- The shaders: "its shaders made (N ms after it was first on ...)", or why not.
- H1: "the game's memory looked through ...", "found at 0x... (the 9 floats): intensity 100 -> 0", "restored 100 at ...", "not found in N MB of the
  game's read-write memory (N MB its Maps handed out left out)", "page not writable", "its data at ... changed (a load?): forgotten, looked for
  again", "the game's Maps handed out more than 128 allocations: its memory isn't looked through".
- Survey 1, once a second an eye: the eye, context, targets (count, format, size, samples), DSV (format, read-only), viewport and depth range, depth
  and stencil states (on, write, function; reference, read and write masks), blend, the beam's draw mark against the eye's sky's, exact, rel0 (its
  place and z), and the largest difference between `ViewOfDraw`'s vp and the uploaded +176's.
- Survey 2, each ray: from, along, the hit's distance, kind, material, normal, frames, micros, flags 85 and 95 by turns.
- Survey 3: each draw whose bound constants this frame hold the held gun's own light's place (in the world, eye-relative, the arms' space or the
  eye's view): the draw and its count, its PS and VS checksums, the slot, offset, size and space, its textures (slot, size, format, mips), the eye;
  at its end the count, or "none in 8 s among the constant buffers mapped whole ...".

## 10. Tests

**`tools/laserdottest.cpp`** (target `laserdottest`, no game; 124 checks, 0 failed with the surveys' lines, `build\survey\{ump45,g36c,sg553,p90}_laser.txt`;
123 and 1 skipped without):

- l1, the line from the gun's pose: 1000 random gun frames times the 870's beam bone give E and D exactly (0.0000 mm, 0.00000 degrees); rel0 back
  to 3e-6; the identification's thirteen cases (the 870 at its place, 2.5 cm off, 3.5 cm off with and without a measured emitter, a sight's own draw,
  10 degrees off, too near, 0.44 m ahead refused and 0.46 told, off the axis, a gun not in the table, a row not held yet, its depth draw 12/12), every
  held row told (8; the 3 not held yet are no row), the zoomed ACOG's chevron at its socket on each of those eight refused (8 of 8; with the least
  distance at 0.3 all eight were the beam) and the least distance 3 cm past the furthest of them and 4 cm short of the nearest beam, and the 870, the
  MP7, the G36C, the SG 553 and the P90 by their own headers: the row by the header's body number, its beam told, its start 5 to 12 cm behind the
  header's muzzle and 2.7 to 6.5 cm beside the bore. The four emitters read in the game: those four rows marked and no other, each its table's, its beam
  told by it; and every one of survey 1's own 65 lines on the emitter its row has (0.000 mm off).
- l2, the hit and the cut: a wall square at 10 m, one at 60 degrees with its hit 0.3 m off, the crossing 2 m from the hit, grazing, no hit or
  stale (401 ms none, 400 ms kept), the chain past the own body and glass (3 links at most), the world into a draw and back (6.7e-7 m).
- l3, size in each eye (the numbers of section 3), the floor, the strip round every dot, a line going back past the eye, end-on.
- l4, the real draw on a software graphics card (WARP), for depth 24/8 and 32/8 and both eyes: the dot's middle 0.006 px from the line's crossing
  with the wall, its width, nothing on the gun, the sky, a pole 1.5-4 cm beside the line or the wall past a cut, alpha, green and blue untouched,
  every pixel as the shader's copy on the processor says (within 0.011), the game's state read back as bound (ranged constant buffers included), the
  depth found bound to the pixel shader with no DSV (the sky's way), the first-person stencil bit obeyed, refusals (two targets, a UAV, another size)
  changing nothing, and the two eyes' dots on one world point (0.00 mm apart).
- l5, the hide's rules: `laserdot` 0 or 2 never; no laser gun body never; the player's light hidden; an enemy's 5 m off kept; the flashlight kept;
  another shader kept; not learned kept; its constants not noted kept; 15 cm either side; as built (H2 not learned) `laserdot 1` refuses.
- l6, the gates: drawn, `laserdot 2` with no hide, off, no hide, no beam, a lying gun, a scope's picture, no view, no eye, twice in one eye, a parked
  dot drawn only at its own eye's sky in its own frame, a reason said once.
- l7, the wiring read from src (SKIP where the sources aren't): each hook of section 2 in its function and in its order, the words off with no
  weapon.txt and with no line and the hide set before the mode, and no number in the dot's own files inside the game's image (no fixed address). Each
  check was seen to fail with its hook taken out of a copy of the sources (13 ways), so a merge that drops one fails here.

**`tools/laserdotpics.ps1 -SelfTest`** (14 checks, 0 failed): made-up pictures written as the mod writes its bursts and read back pixel for pixel;
the dot's middle within 0.25 px in each eye (found within 0.01 px), its width, the beam's line through it (0.004 px), the dot's and the wall's
disparity (-8.303 and -8.298 px for -8.3), the log's line nearest the picture's time taken (not an older burst's, not a later decoy); a dot 6 px
nearer than the wall told OFF THE WALL; a dot 5 px off the beam's line told 5.00 px off; the game's dot 40 px aside listed apart, the mod's taken by
the log's pixel and, with no log, by the beam's line; a flat wall NOT TOLD; the log's pixels of a bigger picture scaled; the beam alone never made a
dot; a dot touching the beam's end found within 1.04 px and said so.

**Every test of the worktree** but xrtest and playtest, from the worktree's root, 2026-12-16 (111 programs): all pass, with the game's data in the
worktree's own `build\` (the memory images, the recordings, the mesh dumps and `bodytest_points.bin` copied there, the dumps that were missing made by
`gamesounds --mesh`). Without that data three fail or skip for want of it, none because of the dot: `bodytest` (an older points file), `f2000test` (an
older dump with no skeleton line) and `m249acogtest` (the ACOG's earlier dumps). `weaponwordstest` checks the new words' handlers (each line taken by
its own word, none by another).

The new files compile clean at warning level 4 too (the project builds at the compiler's default level).

## 11. What was learned building it

- **The depth is bound one way at a time.** D3D11 unbinds a resource bound as a target when it's bound as a view, and the other way round (with a
  debug-layer warning). So the output merger is set to the picture alone before the depth is bound as a view, and on the way back the views are
  restored before the output merger (with its DSV): the game's own bindings are never cut by the runtime.
- **The picture's check comes before the others** in `DrawDot`, so a beam drawn into a G-buffer pass parks for the sky (anchor B) instead of being
  refused for something only that pass has bound.
- **Lock order.** Hook 1 runs inside the hands' lock, so it never calls a skin function that takes it (`GameGunBody`, `GameEyeWorld`): those are
  read once a frame in `OnFrame`, outside every draw and lock, and the light's expected place is kept under its own mutex (hands, then that, never
  the other way).
- **One dot an eye a frame.** A beam drawn twice in a frame (a G-buffer pass, then the eye's picture) would have drawn two: the later anchor A now
  drops a parked one, and the sky draws none for an eye already drawn.
- **H1's scan finds its own copies** unless they are left out: the chunk buffer is skipped and zeroed after; the re-check's floats are zeroed;
  threads' stacks (an allocation with a guard page) are left out.
- **Memory a Map hands out isn't always marked.** On AMD's cards it is write-combined (the page test skips it); on NVIDIA's it can be plain
  read-write, so H1 also leaves out every allocation the game's Maps hand out (section 7).
- **The words: before the chain's `strstr` words.** "laserdothide" contains "hide", which a `strstr` handler further down would take; the laser
  words are matched standing alone (`weaponwords::WordAt`) and placed before vanknock.
- **`far` and `near` are macros** in the Windows headers: never a variable's name.
- **A float's acos can't tell angles under about 0.03 degrees**: the tests measure angles with atan2(|a x b|, a . b) in doubles.
- **The dot is small**: 2.6 px at 1 m to 3.5 px far at the picture's middle for the frustum, its brightest half about 0.8 of that. The design's "3
  to 6 px" (R7) is more than the light's own size gives: R2 compares it with the game's dot instead, and the size word sets it.

## 12. The in-game runbook (the main session; only after the owner has finished playing, nobody in the headset)

Install the lane's build the usual way. Load the Guillotine checkpoint with the 870 MCS (LOAD LAST CHECKPOINT, never RESTART MISSION), with
`pumpbyhand` as the owner's weapon.txt has it (the 870 must be a held kind: hook 2 is `DrawHeldPart`'s). Read `build\bf3vr.log` after each step.

The pictures: `burstnow N every after` writes `build\eye_burst_N.bmp` (both eyes side by side), each burst over the last, so measure each burst
before the next:

    powershell -ExecutionPolicy Bypass -File tools\laserdotpics.ps1 -Pictures build\eye_burst_*.bmp -LogWithin 2 -Within 0.5

(from the project's folder, where the game writes them). It reads the pictures and `bf3vr.log` beside them and writes nothing. It prints each picture's time and the log's line it took, each eye's dot
(its middle, its width at half its peak), the beam's line and the dot's distance from it, the log's pixel and the distance from it, the dot's and the
wall's disparity, the other compact red blobs (the game's dot with `laserdot 2`) and a verdict. Exit 0 all passed, 1 something not told, 2 a check
off. `-Box x0,y0,x1,y1` keeps it away from a red HUD mark; `-RedMin 20` on a white wall (the dot pink there).

- **R1, the surveys, with `laserdot 0`.** `standin 1 0 0 0 0 0`, `turnby <deg>` to face a wall, `movetest 0.5 <s> 0` until the wall is 2-3 m off.
  Then `laserdotsurvey 1`, `laserdotsurvey 2`, `laserdotsurvey 3`, one at a time, each line taken out after its 8 s. Then fill `src/laserrows.h`
  on the lane's branch (a commit of its own), rebuild and install:
  - from survey 1: the anchor (the beam's targets: the eye's picture, or a G-buffer pass); the 870's rel0 against the table (its line "N mm off the
    table's emitter"): `kMeasuredEmitter` and `kEmitterMeasured` for its row; the first-person stencil bit (the beam's stencil reference and write
    mask): `kFirstPersonStencilBit`; the difference between `ViewOfDraw` and the uploaded +176 (large: section 14's fallback);
  - from survey 2: the ray's micros (above 150 us: one ray every second frame, to build) and what 0x85 and 0x95 meet;
  - from survey 3: the H2 constants (`kLightPs`, `kLightCbSlot`, `kLightCbSize`, `kLightCbOffset`, `kLightSpace`) and the LaserProjection's view
    (`kTextureSlot`, `kLaserTexture`: its slot, size, format and mips); or "none": H1.
  **R1 so far** (2026-12-16, 09:05 to 09:11, Comrades, the build of before this branch, nobody in the headset; `build\survey\g36c_laser.txt`,
  `sg553_laser.txt`, `ump45_laser.txt`, `p90_laser.txt`): survey 1 on those four guns, surveys 2 and 3 on the UMP-45.
  - The emitters: 16, 16, 17 and 16 lines, one an eye a second, each gun's all alike and 0.0 or 0.1 mm off the table's: in `laserrows.h`.
  - Where the beam is drawn: in the G-buffer pass on all four (four targets, the first format 28, 4 samples, depth written, no blending), and in the eye's
    own picture in 6 of the G36C's lines and 3 of the UMP-45's (one target, format 10, one sample, blended, depth tested and not written): anchor A's draw.
    A line is one draw an eye a second, whichever comes first, so they don't say whether the SG 553's and the P90's is drawn there too.
  - Its stencil in both: on, reference 32, both masks FF. `kFirstPersonStencilBit` is still 0: whether the world's pixels are without that bit isn't known.
  - `ViewOfDraw`'s view-projection is the uploaded +176's, to 1e-4, on every line: its fallback (section 14) isn't needed.
  - Survey 2: the wall at 2.54 m, answered in 1 frame, 19 to 37 us a cast, flags 85 and 95 alike.
  - Survey 3: 293964 draws in 24 kinds, every one an ordinary model's (Dima's gloves and sleeves, the gun, its laser's box, the street's): within its half
    metre an ordinary model's constants have some three numbers that pass for the place. No draw of the light's own among them, so H2's constants are still
    unknown: a much nearer test, or H1.
  - The dot's shaders were made 47 ms after it was first on.
  - Left of R1: survey 1 on the 870, the Saiga 12K, the AEK-971 and the MP7; survey 3 again once it can tell the light's draw from a model's.
- **R2, the look.** `laserdot 2`, then `burstnow 1` at 2 m and at 10 m. The mod's dot on the beam's line (2 px or less in each eye) and 2 px or less
  from the log's pixel; the game's dot among the other blobs. Compare their sizes and brightness (in the pictures and in the log's per-eye widths);
  set `laserdot 2 <brightness> <size>` until they match within 10%.
- **R3, the hide.** `laserdot 1`: exactly one dot in every picture (no other compact red blob near the beam's line), on the beam. With H1,
  `laserdothide 1`; if the game's dot stays, LOAD LAST CHECKPOINT and film again.
- **R4, the head moving, the gun still.** `build\headtest.txt` "shake yaw 20 0.25", "seconds 8", "log 8", with `burstnow 16 4 10`; then weapon.txt
  `headtest 0.15 0 0`, `headtest 0 0 -0.15`, `headtest off`, each with `burstnow 1`. The once-a-second line's world point unchanged within 5 mm,
  and the dot on the beam's line (2 px or less) in every picture.
- **R5, the gun moved.** `standin 1 -2 3 0 0 0`, then `standin 1 2 -3 0 0 0`: the dot follows the beam.
- **R6, walking.** `movetest 0.6 4 0`, then `movetest 0.6 4 -90`, each with `burstnow 24 3 10`: in every picture the dot 2 px or less from the
  beam's line, no bob left or forward against the beam.
- **R7, near and far.** Walls at 1.0 m (the beam visibly ends in the dot: the tool says the dot touches the beam, and measures it less exactly), 2,
  5, 10 and 30 m. Its width as R2 settled it in each eye, the eyes within 1 px of each other; the dot's disparity the wall's beside it within 0.5 px.
- **R8, gone.** `zoom 1`: both dots and the beam gone; `zoom 0`: back. No refusal lines after the first second; "drawn L 72/72 R 72/72" each
  second (or the headset's rate). (In the game's files the zoom hides the beam's socket on all eight held guns and the light's on all but the UMP-45:
  there, with `laserdot 0` or 2, the game's own dot may stay when zoomed.)
- **R9, frame time.** The per-second frame times with `laserdot 1` against `laserdot 0`, 30 s each: within 0.1 ms, never under 72 (60 the floor).
  The headset awake on the desk; otherwise in the owner's check.
- Leave `laserdot 0` (or no line) afterwards unless the owner wants it on for his check.

## 13. The owner's check

In the headset, Guillotine with the 870:

1. Point at a wall at 1 m (the beam meets the dot) and at 10-30 m.
2. Hold the gun still while looking around and leaning: the dot stays on the beam's end, not where he looks.
3. Walk forward and left: no sway.
4. The light key: the beam and the dot go and come back together.
5. Aim down the sights and put the gun away: gone.
6. An enemy: the dot on him, nothing on the wall behind him.
7. The stream view shows it.
8. His word on size and brightness (`laserdot 2` side by side if he wants to compare). His yes decides any default later.

In Comrades only the GIGN near the end carry guns with a laser (section 16), so Guillotine's 870, his from the start, is the quicker place for it.

## 14. Not built, not known yet, and the risks

Not built or not known at this commit:

- **The dot has never been drawn in the game.** Of the surveys' numbers (section 12, "R1 so far") four guns' emitters are in. Still unknown: the H2
  constants, the first-person stencil bit (0: not used; the first person's squeezed depth still keeps the gun, the hands and the beam unlit) and the
  emitters of the 870 MCS, the Saiga 12K, the AEK-971 and the MP7 (the axis rule alone tells their beams meanwhile). So `laserdot 1` refuses until survey
  3's constants are filled or H1 finds its data.
- No emitter could be taken from what was recorded before the surveys: 104 recordings gone through (4,078,126 records) and the logs' draw scans,
  2026-12-16. The only 12/0 draws seen frame after frame are the ACOG's chevron (on the M249, the M320's M416 and the SCAR-H), and the 870's three records
  with its module's key (1158/0) are empty matrices. No gun was recorded with its laser on: each one left needs survey 1.
- The LaserProjection texture's copy is built but waits for its description (survey 3): the Gaussian until then.
- The M416 has no hook (the rifle path); the three guns not yet held kinds (PDW-R, USAS-12, DAO-12) wait for their body numbers.
- No dot inside a magnified scope's own picture. No campaign laser gun carries one.
- Survey 3 sees the constant buffers mapped whole (WRITE_DISCARD) under 16 KB, up to 2 KB of each: a light whose constants come through the game's
  ring of appended constants or UpdateSubresource isn't seen (it says so); then H1, or a survey of those uploads as a follow-up.
- Fallbacks not built (each only if a survey asks for it): a ray every second frame; a third anchor at the eye's first post-process draw; a copy of
  the depth an eye when it isn't readable in place (about 0.05 ms); the uploaded +176 view-projection instead of `ViewOfDraw`'s.

Risks:

| Risk | What guards it, or the fallback |
|---|---|
| The beam's draw isn't into the eye's picture | Anchor B, by itself |
| Neither anchor sees this frame's line | A third anchor at the eye's first post-process draw, built only if survey 1 shows it is needed |
| The depth isn't readable in place | Refused (logged); a copy an eye, only if needed |
| No separate light draw | H1 |
| H1 writes into the game's data | Its page and 9 floats read again right before each write, with WriteProcessMemory (a freed page fails, never faults); read again each second; 100 written back when off; never memory a Map hands out |
| The ray costly or silent | Every second frame, or no cut (the game's own light has none) |
| `ViewOfDraw` differs from the card's view | Survey 1 measures it; then the uploaded +176 |
| The cost of the hooks while off | One relaxed load in each: every draw (`HideGameDot`), each held part's draw, each upload, each Map; two thread-locals stored a draw (`NoteDraw`) |
| The compile thread at exit | Detached, compiles once in well under a second after `laserdot` is first on; nothing of the game's held by it |
| Survey 3's cost | Up to 2 KB copied an upload, during its 8 s only |

## 15. On the updated game (2026-12-16)

The game's update of 2026-12-10 moved its code, so the mod's addresses now come from a table for each build of the game (`src/gamebuild.h`). Checked for
the dot:

- **Its own files hold no address of the game's** (`laserdot.*`, `laserdotdraw.*`, `laserdotmath.h`, `laserrows.h`; `laserdottest` l7 keeps it so). They
  work from the game's draws through Direct3D and from the mod's own copies.
- **What it asks of the rest of the mod goes by the table:** the ray (`ground::Sweep`, its addresses through `gamebuild::Va` and the code at each
  checked against the running build's before use; a bf3.exe the mod has no table for casts no ray, and the dot then has no cut), the player's own body
  (`input::PlayerPhysics`, by its vtable) and the eyes' pictures (`views.cpp`).
- **What it takes from the game's files is the same after the update.** The update wrote most of the game's data containers anew too, so it was read
  again from them (2026-12-16, `gamesounds --mesh` and `--dump`): the beam's mesh 12/0 with its depth 12/12; the two modules (`pistol_laser_1p` 1158/0,
  `target_pointer_1p` 2940/0); the eight held guns' bodies; their emitters, light places and pitches against `laserrows.h` (0.07 mm and 0.001 degrees at
  most); the light's nine numbers H1 looks for (500, 100, 500, then 0, 0.1, 0.22, 1, 0.15, 0.15).
- Nothing else of it had to change but the four rows' body numbers (section 3): the code it hooks into takes the same calls as before.

## 16. Comrades (`SP_Paris`): which guns have a laser, and the check there

The kits, the floor guns and the drops, from the game's files (the list of all of them: missions/comrades.md section 2):

| Gun in Comrades | Its laser | Its row here |
|---|---|---|
| Carried: AS Val (Kobra), AKS-74u (PK-A) | none | none needed |
| Floor: M1014 (gas sluice), AKS-74u (Kobra) and AK-74M (Kobra, foregrip) (upper office) | none | none needed |
| The PLR's: AK-74M, AEK-971, F2000, AKS-74u, M1014, PKP; the unmasked men's UMP-45 | none | none needed there |
| The PLR's MP7 | its kit lists an AKS-74u's laser, which can't go on it: bare [inferred] | yes (its laser is in other missions) |
| The police's: G36C, 870 MCS, P90, UMP-45 | none | none needed there |
| GIGN, SWAT van and the chase's start: UMP-45 with RX01 and laser, 1 of its 4 kits | `U_UMP45_Targetpointer` | 19314, held with no word |
| GIGN, the same: P90 with EoTech and laser, 2 of 7 | `U_P90_Targetpointer` | 16398, with `p90 1` |
| GIGN, the same: G36C with the laser alone, 1 of 7 | `U_G36C_Target_Pointer` | 21105, with `g36c 1` |
| GIGN, the same: SG 553 with laser and foregrip, 1 of 8 | `U_SG553LB_TargetPointer` | 17937, with `sg553 1` |

So no shotgun in Comrades has one, and the dot matters there for four guns, all near the mission's end. Each of the four has its row (body, emitter,
light place, from the game's files) and **its emitter measured in play on 2026-12-16** (survey 1: section 12, "R1 so far"; no still of the beam was kept).
**Missing once, for all:** the light's draw (survey 3 found none of its own: H2's constants, or H1) and whether the first-person stencil bit can be used.

**The check** (the main session, nobody in the headset; street-guns.md section 7's rules: `Put`, LOAD LAST CHECKPOINT only, the ride of about 100 s
and then "Bare hands: allowed", god mode, weapon.txt under 1023 bytes and the owner's put back at the end with its SHA256 compared, `build\bf3vr.log`
copied aside first). `sightmap.ps1` is the Dima session's (it makes the gun's data name the kit's own unlock where it names the laser, for this launch
only).

1. **The gun with its laser on.** The UMP-45 first (no word of its own):

       sightmap.ps1 -Gun UMP45/UMP45 -Sight Weapons/UMP45/U_UMP45_Targetpointer -ListOnly
       sightmap.ps1 -Gun UMP45/UMP45 -Sight Weapons/UMP45/U_UMP45_Targetpointer
       build\guntools\gunswitch8.ps1 -Gun UMP45/UMP45 -From 'ASVal/ASVal'

   The list must give 2 places near the gun's blueprint (the module's socket and the beam's: each of these guns' files names its laser twice), and the
   map "OK mapped 2 of 2 places"; with one only, the module or the beam is missing. After the ride: `standin 1 0 0 0 0 0`, `streamview 0`, `laserdot
   0`. Expect "Held gun: 19314 indices in hand" and, in a still, the module on the gun and the red beam. No beam: the light key (T) once, and say so.
2. **Survey 1, 2 and 3**, 2 to 3 m from a wall, one at a time, each line out of weapon.txt after its 8 s. Expect "Laser dot: UMP-45 (19314): its beam is
   draw 12/0, from (-0.0374 0.0157 0.6150) on its frame along (0.0000 0.0000 1.0000), N mm off the table's emitter" (N under 5), "Laser dot: survey 1:
   eye 0, ..." and eye 1's, "Laser dot: survey 2: flags 85 ... hit, N m" and "Laser dot: survey 3: a draw ... holds the held gun's light's place",
   or "survey 3: none in 8 s" (then H1 is the hide). "draw 12/0 on the UMP-45 isn't its beam (...)" is a fail: its numbers say by what. (Survey 1 done on
   all four and 2 and 3 on the UMP-45, 2026-12-16; survey 3's lines were all ordinary models': again only once it's nearer.)
3. **Fill `src/laserrows.h`** as R1 says, build, install, the same gun again.
4. **The film:** R2 to R8 of section 12 at the garage's wall before the gate, each burst measured with `laserdotpics.ps1` before the next. The two that
   show the owner's complaint: R4 (the head moves, the gun still: "shake yaw 20 0.25" with `burstnow 16 4 10`, the once-a-second line's world point
   unchanged within 5 mm) and R6 (the walk: `movetest 0.6 4 0` and `movetest 0.6 4 -90` with `burstnow 24 3 10`, the dot 2 px or less from the beam's
   line in every picture). Film `laserdot 0` the same two ways first: the game's dot leaving the beam is the before.
5. **The other three**, steps 1, 2 (survey 1 alone) and R3 each, `sightmap.ps1 -Undo` before the next: G36C/G36C with
   `Weapons/G36C/U_G36C_Target_Pointer` and `g36c 1`; SG553LB/SG553LB with `Weapons/SG553LB/U_SG553LB_TargetPointer` and `sg553 1`; P90/P90 with
   `Weapons/P90/U_P90_Targetpointer` and `p90 1`. Expect "Held gun: 21105", "17937" and "16398 indices in hand", and each gun's "its beam is draw 12/0"
   line at its emitter in section 3. One laser gun with its word off (`g36c 0`, `laserdot 1`): its beam and the game's own dot; with H1, no dot (section
   7), which is what to tell the owner if H1 is the hide.
6. **A real one:** the SWAT van's GIGN, if a drop with a laser turns up (1 in 4 to 1 in 8 of each gun's kits): the same lines, with no `sightmap`.
7. **Put back:** `laserdot 0` and the gun's word out, `standin 0`, `sightmap.ps1 -Undo -All`, the AS Val back
   (`gunswitch8.ps1 -Gun ASVal/ASVal -From 'ASVal/ASVal'`), the owner's weapon.txt.

## 17. The game's laser light given no colour (H3), and the lights moved (`lightmove`), 2026-12-21

Sections 7 and 14 wait for a way to hide the game's own dot. This is one, found by reading the game's code. **First run in the game on
2026-12-21** (Operation Guillotine, the 870, nobody in the headset): the hook works and the game's dot goes out; what it showed is at this section's end.

**Where the game makes its first-person lights.** Each frame, before the frame is drawn, the lights pass (017B3F30) goes through every light that
belongs to the first person (a byte at +93h of the light) and calls 017A86F0 for each: `bool (light, what the frame's lights take, transform)`. For
these it gives a transform made that moment from the light's own place, the weapon camera and the eyes' camera; for every other light in the world the
transform is null. What comes out goes into the one list of lights that both eyes, the shadows and a scope's own picture use. In the update of
2026-12-10 it is at 018532F0, with the same first 21 bytes (`src/gamebuild1210.h`; read in both images). It's memory of the game's own, never a buffer
mapped for the graphics card.

**What the mod does there** (`src/lightmove.h` the sums, `src/lightmoverun.cpp` the hook, made only once a word wants it, checked by its bytes first):

- A light counts as the held gun's when its place is within a gun's reach on the game's own gun and its axis is within 25 degrees of the barrel,
  read by the weapon's camera, or failing that by the eyes'. It stays the gun's for ten frames past the last it was found there (a fast turn puts the
  gun a frame behind its light). Anything else is left alone, with one line saying where it was.
- **`laserdot 1` (H3):** while a laser gun's beam is drawn in a hand, the game's laser light (told by its 0.22-degree frustum) keeps its place in the
  list but gives no colour and no shadow. The mod's dot is drawn only once that has happened in the last 150 ms, so never two dots; if the light isn't
  seen there, no mod's dot is drawn and the game's stays. Nor is the game's light darkened before the size of the eyes' pictures is known, nor after 144
  beams whose dot came out in neither picture (after 3 s the mod's is tried again, then after 6, 12, 24, 48): one of the two dots is always there. H1 (`laserdothide 1`) and H2 are as they were and come first.
- **`lightmove 1`:** the gun's lights are placed on the drawn gun, shining along its barrel. The flashlight sits at its own place on the gun, read
  from the frames in which it hardly moves (the AKS-74u's from the game's files until then); the laser on its beam's own line (`laserrows.h`'s
  emitter). With `laserdot 1` as well, the laser gives no light and the mod's dot is the one seen; the flashlight is moved.
- The lights are asked for before the frame's gun is drawn, so the gun's last move is carried on one frame (`lightmove 1 0.5`: half of one). Nothing's
  added for a tremor, nor for a jump; a step that is the same as the last (a player carried fast, on a train or a boat) is carried on, and the light is
  then looked for one and two such steps back too. The torch's place on the gun is only learned while the player is nearly still.
- A gun lying on the ground or flying to a hand keeps its light (`lightmove 1`): both words' numbers come from the gun as drawn, held or not
  (`skin::DrawnGunWorld`); before 2026-12-22 a lying gun's light was put by the last move of the hand that had held it.

**Which to use for the dot:** `laserdot 1` is exact in each eye with no lag. `lightmove 1` alone moves the game's own dot onto the beam's line, a
frame's guess behind it. Off, both, by default.

**Lines:** `Lights: hooked what the first person's lights give the frame (...)`, `Lights: on: ...` / `off`, `Lights: the held gun's laser|flashlight
(body N): on the game's gun at (...) by the eyes' camera|the weapon's camera, its axis ... : from the drawn gun now | no light from it, the mod's dot
instead (laserdot 1) | left there ...`, `Lights: the held gun's ...'s place read: (...)`, `Lights: a first-person light (...) left alone, not on the
held gun ...`, `Lights: this bf3.exe isn't one the mod knows ...` and `Lights: the game's code at ... isn't as read ...` (refusals). In "Laser dot:"'s
line a second: `the game's laser light given no colour (H3)`.

**Offline:** `tools/lightmovetest.cpp` (which lights, the place learned only when still, the transform, the carried move, never two dots, the words, the
code's bytes in both images).

**In the game, nobody in the headset:**

1. `lightmove 2` (lines alone) with a laser gun in hand (the UMP-45 or the G36C in Comrades, the 870 in Guillotine), then with a flashlight (the
   AKS-74u in Uprising): a "Lights: laser" or "flashlight" line each second. The place on the gun must stay the same to a few millimetres while the
   head turns (`standin`'s look moved): by which camera it does is the one to trust. No line at all: the light doesn't come this way.
2. `laserdot 1` on a wall 2 m and 15 m off: one dot, at the end of the beam, in both eyes; the head turned with the gun held still: the dot stays.
   The line a second says H3. Then `laserdot 0`: the game's dot back at once.
3. `lightmove 1` with the flashlight, a wall 2 m off, the gun 40 cm under the eye: the patch's middle 40 cm lower than with 0. The gun turned 20
   degrees off the head: the patch with it. 16 frames in a row: no flicker. At Ultra the shadows start from the lamp.
4. `lightmove 1` with the laser gun, `laserdot 0`: one dot, on the beam's line.
5. A level's end and a checkpoint with each on; the gun put away and taken again.

**The first run, 2026-12-21 22:14 (the build before these changes):**

- The light's place by the weapon's camera stayed within 3.8 mm of (0 0.130 1.000) through every turn; by the eyes' camera it was 3.5 cm aside, 7.6 cm
  short, and went 3.5 cm up and down with the look. The build read the eyes' camera first, so a flashlight's place would have been learned wrong. Now
  the weapon's first.
- In a fast turn the light's axis was 0.92, once 0.57, of the barrel's for one frame, and it was let go of: the ten frames above.
- The mod's dot wasn't drawn once, with the game's hidden: `views::EyeSize` gave 0 x 0 (views.cpp read the viewport's 16-bit numbers as 32-bit). That is
  put right on another branch (e0d1fac), **not on this one: a build of this branch alone keeps the game's own dot and says why**.
- Not seen yet: the dot at 2 m and 15 m, and the flashlight's patch.
