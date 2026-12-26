# Far rocks made of flat faces: what decides their shape, and `fardetail`

The owner's list, item 51 ("Far rocks looking polygonal"). Read in bf3.exe on 2026-12-21 (addresses: the original 1.6.0.0 image; the 2026-12-10 update
has the same offsets, its addresses given where they were looked up). **Nothing here has been seen in the running game yet**: no picture before and
after, no frame time. `build\handover\army_1221\questions_oldfaults.md` asks for both.

## 1. Two kinds of rock, two rules

**A rock that is a model** (boulders, walls, trees' trunks, houses). Its level of detail goes by its size in the picture: the camera block's +0x1F8 scale
is made from the second number of its pair of angles (+0x4C; 0x006BC0B0 to 0x006BC127). The wider that angle, the smaller a model counts, the coarser
its shape at the same distance. The flat game picks at 55 degrees. The eyes' views are drawn wider, so the mod holds the angle at
`[stereo] detail_fov` (100 for players; weapon.txt `lodfov` for a test): tan(50) / tan(27.5) = **2.29 times coarser than the flat game at the same
distance**. That is the headset's own share of the complaint. The game's Mesh Quality (MeshSettings.GlobalLodScale, +0x14) goes on top for both.

**A cliff or slope that is ground** (VisualTerrain). A square of it is split in four while its side is longer than its plain distance from the camera
times a ratio (0x009A43D0, 0x009A7B4B; the distance 0x005083D0). **No angle in it:** `detail_fov` and the headset's field of view change nothing here. The ratio, once a view (0x009CE268; the update 0x01274543):

    ratio = (the terrain's own number / (VisualTerrainSettings.LodScale x its size)) / view[+0x10C0]

`view[+0x10C0]` is a number each view has of its own, 1 from the view's constructor (0x01011D60, stored at 0x01011DC4) and written nowhere else by the
code that builds the views on the PC. Bigger: smaller squares at the same distance. Below 1 the ground's detail overlay isn't drawn at all
(0x009C5923 and four like it). This is the engine's place for a coarser picture per player in split screen; the PC's builder never uses it, so **the
two eyes lose nothing to the split screen's own steps**. It only halves the picture's shape.

Also there, all the game's own defaults (constructor 0x01F744E0): no tessellation of the ground (DxDisplacementMappingEnable 0), no split by the
height's error (PatchErrorFovEnable 0, PatchErrorFov 0.01), PatchFacesPerSide 16, **PatchSlotCount 368**: the most ground squares it keeps at once.

## 2. The choices, and why this one

| Lever | Does | Why not, or why |
|---|---|---|
| `detail_fov` lower (55) | models as the flat game picks them | only models; it's every player's setting, and always on |
| MeshSettings, VisualTerrainSettings written | models, ground | one setting for every view, the shadows' too, and the game writes it again from the menu |
| DxDisplacementMappingEnable, PatchErrorFovEnable | the ground's own finer shape | other shaders and buffers of the game's switched on at run time: the riskiest, and a card's cost nobody knows |
| **The angle divided and view[+0x10C0], for the two eyes alone** | both kinds of rock, by one number | the game's own two levers, per view, back to 1 the moment it's off |

## 3. `fardetail` (weapon.txt; src/fardetail.h; off by default, `kOnByDefault`)

- `fardetail 1`: 1.5 times finer. `fardetail 1.25` to `fardetail 2.3`: that many times (2.3: a model as the flat game has it; more is cut to 2.3).
  `fardetail 0`, or no line: the game's own again, at the next picture.
- Models: the angle they're picked by gives a tangent N times smaller (views.cpp `WriteFov`). A `lodfov` test line wins over it.
- Ground: N at +0x10C0 of the two eyes' views (views.cpp `MakeEyes`), only where a number between 1 and 2.3 stands there; anything else is left alone.
  A square then splits N times further away, so squares grow by up to N times N: 1.5 gives up to 2.25 times the ground's squares.
- **Safe on any card:** three seconds running under 62 frames a second in the headset (56 on a 60 Hz one) and a quarter of it goes, five seconds to settle, again if still
  slow, down to none. Never up again by itself during play (it would swing between two shapes), but back with the next life (a load, a level) a minute on.
  Only play is judged: the session focused, the player's soldier there, and not a life's first five seconds (the game's loading screens run at 30: in the
  owner's log of 2026-12-18 three checkpoints' loads, 49, 30 and 55 frames and the like, would each have cost a step). The headset's rate is the most the
  runtime said in the last minute: one that says 36 Hz once the game falls to 36 doesn't bring the floor down with it.
- Never touched: the headset's resolution, the near plane (6 cm), the game's settings, the shadows' views. A magnified scope's
  own picture is made from a copy of the left eye's view, so its ground is finer too; its models go by its own angle as ever.

Its lines: `Far detail: on (weapon.txt fardetail): the eyes' models and ground picked 1.50 times finer at a distance`,
`Far detail: 3 seconds of too few pictures: down to 1.38 times`, `Far detail: 1.50 times again after the load`, `Far detail: off ...`.

## 4. The cost

Not measured. What's known (`build\designs\n1_budget.md`): the picture picked at 100 degrees in place of 120, 1.45 times finer for models, cost about 11%
more uploads and 0.9 ms of the game's own time a picture, about 1.4 ms for each thousand more uploads a picture. `fardetail 1` should then cost about
that again for models, plus the ground, which draws few but bigger pieces. It's the processor's and the vertex work's cost, not the pixels', so a weak
card isn't hit harder than a strong one; a heavy scene on a slow processor is, and the guard is for that.

Two things only the game can show: whether the ground runs out of its 368 slots at 2.3 (holes, or squares that stay coarse), and whether a
change of level is seen more or less as you walk.

Offline test: `build\fardetailtest.exe` (its f5 checks the divide in both builds' images, when they stand in `build`).
