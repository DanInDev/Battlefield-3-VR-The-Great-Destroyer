#pragma once

// The left hand holding the .44 Magnum's speedloader by its knob in a fingertip pinch (cylinder.h: carried from the belly to the open cylinder and pushed
// onto it): the shell's pinch (shellposes.h, variant A of tools\basegrip.cpp: the index and middle pads and the thumb's across from them, the ring and little
// fingers folded and clear) fitted again on the speedloader's own mesh (its draw 7032 from 0, bone 4: build\taurus44live; the gloves' dump mesh_13755_15051
// beside it), its outline as it is: the knob 17 mm across and 12 mm long at its back, the body 44 mm across in front of it. The speedloader straight out
// along the index finger's line, its body past the fingertips.
// Fitted on the meshes offline, not from the game's own hand (its reload's left hand holds it so too, recorded 2026-12-20, but its arms are another
// skeleton). Into it: the deepest the glove goes anywhere 1.00 mm (bone 2). The pads touch it (gap, negative in): thumb -1.0 mm, index -1.0, middle -1.0;
// along it from the knob's end: thumb 1.3 mm, index 10.0, middle 16.6 (the middle finger's pad on the body's back face, by the knob); the thumb 176 degrees
// round from the index and middle's. Clear of it (mm): the palm 70.3, the ring finger 35.4, the little finger 57.6. The body stands 1.3 cm out past the hand.
// Made again by, from the project's folder in an x86 developer prompt (build\gripwork holding mesh_7032_0_* and mesh_13755_15051_*):
//   cl /nologo /EHsc /O2 /std:c++17 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I src /I tools /Febuild\basegrip.exe /Fobuild\ tools\basegrip.cpp src\handpose.cpp
//   build\basegrip build\gripwork <out folder> fit A loader44 starts=12        (then its two tables copied here under these names)

namespace loaderposes {

// The speedloader's bone (draw 7032's bone 4: its line x -0.0001, y -0.1330 on it, its knob's end at z 0.1058, its rounds' side at 0.1391) into the left
// glove's bind space (3x4 rows: rotation | translation, rigid).
constexpr float kLoaderInGlove[12] = {0.674423f, -0.626279f, -0.391059f, 0.456503f, -0.177402f, 0.376679f, -0.909198f, 1.171861f, 0.716716f, 0.682559f, 0.142938f, 0.329171f};

// Each left glove bone (0-22) as handpose::PoseJoints gives it at width 1.00 (bind space -> glove space): the fitted pinch.
constexpr float kFingers[23][12] = {
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {0.354260f, -0.927142f, -0.122069f, 1.362751f, 0.523936f, 0.304907f, -0.795308f, 0.678795f, 0.774586f, 0.217790f, 0.593781f, -0.538270f},
    {-0.184719f, -0.197881f, -0.962664f, 1.078120f, -0.686168f, -0.675290f, 0.270474f, 2.078326f, -0.703600f, 0.710511f, -0.011041f, -0.131086f},
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {0.747031f, 0.459528f, -0.480394f, -0.244680f, -0.641970f, 0.686359f, -0.341739f, 0.780195f, 0.172684f, 0.563688f, 0.807735f, -0.663703f},
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {0.695543f, 0.483826f, -0.531159f, -0.233029f, -0.687824f, 0.662046f, -0.297642f, 0.816531f, 0.207645f, 0.572368f, 0.793270f, -0.687913f},
    {-0.164837f, -0.184004f, -0.969005f, 1.074759f, -0.714486f, -0.655007f, 0.245919f, 2.067862f, -0.679955f, 0.732877f, -0.023499f, -0.140163f},
    {0.739163f, 0.461276f, -0.490777f, -0.243907f, -0.662471f, 0.629402f, -0.406185f, 0.858705f, 0.121533f, 0.625362f, 0.770813f, -0.691789f},
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {0.692828f, 0.484648f, -0.533952f, -0.241926f, -0.713863f, 0.565634f, -0.412866f, 0.949639f, 0.101927f, 0.667214f, 0.737859f, -0.721858f},
    {1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.000000f, 0.000000f, 0.000000f, 1.000000f, 0.000000f},
    {0.564621f, 0.512539f, -0.646919f, -0.156493f, -0.811086f, 0.489658f, -0.319958f, 1.075659f, 0.152778f, 0.705363f, 0.692185f, -0.769308f},
    {0.060874f, 0.233808f, -0.970375f, 0.484868f, -0.934593f, -0.328001f, -0.137660f, 1.958360f, -0.350470f, 0.915286f, 0.198549f, -0.602068f},
    {0.379034f, -0.896708f, -0.228562f, 1.345580f, 0.529701f, 0.412767f, -0.740967f, 0.543245f, 0.758777f, 0.159783f, 0.631441f, -0.476942f},
    {0.410915f, -0.840787f, -0.352448f, 1.295369f, 0.531869f, 0.535075f, -0.656356f, 0.386446f, 0.740444f, 0.082251f, 0.667060f, -0.389338f},
    {0.644890f, 0.499907f, -0.578107f, -0.209026f, -0.740433f, 0.596114f, -0.310490f, 0.919900f, 0.189402f, 0.628282f, 0.754577f, -0.726846f},
    {0.099479f, 0.250330f, -0.963036f, 0.465137f, -0.944941f, -0.279465f, -0.170253f, 1.922110f, -0.311755f, 0.926949f, 0.208746f, -0.620350f},
    {0.665770f, 0.488847f, -0.563718f, -0.207033f, -0.731583f, 0.576252f, -0.364308f, 0.954215f, 0.146753f, 0.654952f, 0.741283f, -0.727885f},
    {0.551071f, 0.501176f, -0.667190f, -0.123775f, -0.829198f, 0.418522f, -0.370500f, 1.178056f, 0.093548f, 0.757405f, 0.646209f, -0.777235f},
};

}  // namespace loaderposes
