# The guns' own animations, read from the game's files

Every first-person gun has an animation package (`animations/antanimations/<gun>`), an `AntPackageAsset` whose StreamingGuid names one chunk: its hold,
its zoomed hold, its reloads, its bolt, its fire. `tools/ant` reads them (Python, no other package needed) and `gamesounds --ant` / `tools/antclip.h`
does in C++, so a gun's reload is known without putting the gun in the game and recording it. Two parts of this are the game's own numbers checked
against the game (sections 3 and 4), one is not (section 5).

## 1. The packages

A run of sections, each "GD.STRM", "GD.REFL" (the classes: names, fields, offsets) and "GD.DATA" (the objects), 32-bit offsets inside each.
`antlib.py` reads the classes from the file itself, so a field's place is never assumed. A clip's object has CodecType, AnimId, TrimOffset, EndFrame,
Additive and ChannelToDofAsset from its base, and by its class:

| Class | What it holds | Where it's used |
|---|---|---|
| DctAnimationAsset | 8 keys a block, each number's cosine transform quantized, packed at a width a coefficient has (`dct()` in antlib.py) | reloads, bolts, deploys, most fire clips |
| FrameAnimationAsset | one pose, plain floats | holds, zoomed holds |
| RawAnimationAsset | a pose a key, plain floats | the Type 88's holds |
| CurveAnimationAsset | a row of plain floats a key for what moves, once for what doesn't; a turn is three angles, about x, then y, then z (channel = 4 x place + axis) | the bolt rifles' fire, the M40A5's zoomed bolt |
| VbrAnimationAsset | not read | zooming in and out, most zoomed fire |

Keys are at 30 a second (KeyTimes: where the last keys of a clip stand still, they are apart), and the game plays them at exactly that speed. Quaternions
first, then places, four numbers each.

**Additive** (255): the keys are what the clip adds to the hold of the same channels: hold x key for a turn, hold + key for a place. The M40A5's only
BoltAction, one of the SV-98's and one of the M98B's are such; so are DeltaFire*. Composed so, the wrists of the joints and the clip's own wrist places
agree and the clip begins and ends in the hold.

## 2. The channels

A clip's ChannelToDofAsset (in `s_basicassets`) is a list of places in a set of named slots, "1P_Upperbody_DOF" (146: "Wep_Mag.q" a turn, "Wep_Mag.t" a
place). So the channels are named by the game, not guessed. Two lists matter: 00080b37 (holds, reloads, bolts, fire: 96 turns, 39 places) and 000840dd
(zoomed holds: 96, 48). `makerig.py` writes them with the skeleton (Venice1pSke01, 179 bones) into `rig.py` once.

Everything is a bone's place from its parent. On the gun's own frame (Wep_Root; the weapon skeleton's bone b is the first-person skeleton's 152 + b):

- the gun's parts: their channels;
- the arms: each joint's turn down from the spine, with the skeleton's own lengths, then the whole hand moved to where the clip's IK_Joint_LeftHand /
  IK_Joint_RightHand puts the wrist. The two agree to 0.01 mm at rest and mostly within a millimetre, but where the arm would be drawn out straight the
  IK place is up to 11 cm further, and there the recordings follow it. **Between two keys** the joints' turns are blended (an arc) and that last move is
  blended (a line): blending the IK place alone is up to 27 mm off half way between two keys;
- the palette a mesh is skinned by: the bone's place x the inverse of its place in the model at rest (the weapon skeleton's for guns).

The forearms' rolls differ (about 2 degrees): the game bends its own elbow.

## 3. The proof

`proof.py` compares a recorded reload (weapon.txt `allrec`) with the clip, frame by frame. Sixteen recordings of seven guns (MP7 with both magazines,
F2000, P90, AS Val, M240, SCAR-H, AK-74M, part-used and empty):

- the gun's parts and the magazine: 0.00 mm (middle), under 0.2 mm in 95 of 100 frames, at the recorded moment itself; the turns 0.00 degrees;
- the wrists: 0.02 to 0.2 mm (middle); every finger joint: 0.1 to 0.3 mm (middle);
- the hold: every finger within 0.04 mm.

Not the same: the left hand for 5 to 12 frames where the arm is drawn out (2 to 10 mm: the game's arm stops short of the clip's wrist); parts the game
moves by itself (the F2000's Wep_Physic2, 14 mm; the last link of the M240's belt, 1.7 mm); the trigger finger and the right hand in the blend into the
clip (its first 0.15 to 0.3 s).

The tools read the decoded files as they read recordings: `holdpic` on the F2000 gives the same depths to 0.1 mm, `boxway` the same way off and on.

## 4. The zoomed eye

ZoomPose's CameraJoint on the gun's frame is the zoomed eye: within 0.2 to 1.1 mm of ten guns' drawscans, their places rounded to 1 mm. A sight adds its unlock's
own zoom offset (the AS Val's Kobra, the M240's and the KH2002's).

## 5. The kick: not the clip alone

The fire clips have the right size but not the recorded numbers: the game adds its drift, its camera spring and its blends. The Mk11's back and the
Saiga's rise match, their others don't. Recorded kicks stay; the clips only say which guns share one (the M39 EMR, the SVD, the SKS and the DAO-12 the
Mk11's; the M60E4 and the Type 88 the PKP's; the M9 and the MP-443 one). `kicks.py` writes them all.

## 6. The tools

| Tool | What it does |
|---|---|
| `tools/ant/antlib.py` | the package and the codecs |
| `tools/ant/antpose.py` | a key, or any moment between two, as bones on the gun's frame |
| `tools/ant/antrec.py` | writes a gun's clips as recordings, with its meshes and the gloves (`guns.py`: which package, clips and meshes) |
| `tools/ant/sheets.py` | a sheet a gun: its hold, which part moves how far and when, which hand carries it |
| `tools/ant/proof.py` | a recording against its clip |
| `tools/ant/kicks.py` | the fire clips' kicks and the zoomed eyes |
| `tools/antclip.h`, `.cpp` | the reader in C++ (`gamesounds --ant <gun> [--with <mesh>]...`): the package, and with the gun's meshes named its reloads, bolts and holds as recordings; its numbers are the Python's to a millionth (F2000, M9: every record). Each recording opens and ends in the gun's own hold, the underbarrel launchers' too |
| `tools/antrig.h` | the rig for it, made by `makerig.py header` |
| `tools/antcliptest.cpp` | its test: a package made there, and the game's own where `build/ant` has them |
