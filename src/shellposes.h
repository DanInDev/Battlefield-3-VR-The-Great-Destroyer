#pragma once

// The left hand holding a 12-gauge shell (the M1014's: its own draw 450 from 13701, 6.4 cm long, 2.1 cm across) by its base end in a fingertip pinch: the grip the
// user chose for the grenade launcher's round (m320carry.h, variant A of tools\basegrip.cpp: "at most three fingers ... at the end of the shell ... with his
// finger, middle finger, and thumb on that circle base"), fitted again on the shell itself: straight out along the index finger's own line, the index and middle
// pads on its base end, the thumb's pad across from them, the ring and little fingers folded and clear. Used for a shell carried from the belly and pushed up
// the loading port or laid into the ejection port (shellload.h); the right hand's is this flipped (handpose::Mirror, LeftToRight).
// Fitted on the meshes offline, not from the game's own hand (the level's bare arms have another skeleton): look at build\shellgrip\basegrip_A.bmp.
// As first fitted (the tables below are fitted again: the comments by them). Into the shell: the deepest the glove goes anywhere (all 23 bones' vertices) 1.00 mm (bone 15) into its outline, 0.09 into its own flat faces (2.5 the most).
// The pads touch it (gap, negative in): thumb -1.0 mm, index -1.0, middle -1.0; the rest of their last parts 0.3 5.4 7.9. Along the shell from its
// base's face the pads touch at: thumb 2.6 mm, index 10.0, middle 14.4; the thumb's touch 170 degrees round the shell from the index and middle's (180: straight across).
// Clear of it (mm): the palm 53.7, the ring finger 22.4, the little finger 46.0; the thumb's other parts 50.7 34.4, the index's 33.1 10.4, the middle's 28.0 6.4.
// The nose stands 3.2 cm out past all of the hand. The shell's way: 63.2 degrees out of the palm's plane from along the fingers, 0.0 towards the little
// finger (12 degrees off the index's last part's line).
// Thumb: spread 20.5, out 57.3, roll 43.9, base 7.5, knuckle 39.0, last 31.6. Fingers (knuckle, middle, last; turn towards the thumb): index 64.0 4.5 2.6 0.0,
// middle 63.9 5.0 2.8 1.0, ring 55.5 65.6 39.2, little 59.9 62.2 37.0.
// Bone 1, the palm, was handpose::Pose's at width 1.15 (PoseJoints doesn't move it), so a re-anchoring on the palm left the shell where it was fitted;
// since the refit below (2026-12-09) it's Pose's at width 1, the new hand's (5e-07 off): a re-anchoring leaves it where it's fitted.
// Made again by, from the project's folder in an x86 developer prompt (the mesh dumps mesh_450_13701_* and the gloves' in build\):
//   cl /nologo /EHsc /O2 /std:c++17 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I src /I tools /Febuild\basegrip.exe /Fobuild\ tools\basegrip.cpp src\handpose.cpp
//   build\basegrip build <out folder> fit A shell12g starts=12        (then its two tables copied here under these names; on the old glove, as
//                                                                     fitted then: add "oldhand")
//   build\basegrip build <out folder> refit src\shellposes.h shell12g     (2026-12-09: fitted again for the new hand, in place)

namespace shellposes {

// The shell's bone (draw 450's bone 0: the shell's line at x -0.0013, y -0.1026 on it, its base at z 0.049, its nose at 0.113) into the left glove's bind space
// (3x4 rows: rotation | translation, rigid).
// Fitted again on 2026-12-16 against the shell's own drawn surface and the M1014's, the shell in the air and on its way up the loading port, with the Marines'
// glove and with Dima's hand, the left and the right (this flipped about the shell's bone's own middle, 1.3 mm off the shell's line: the right's fingers stand
// 2.6 mm to the side of where the left's do, which the fits before hadn't seen). The right's index had been 4.4 mm in the shell, its middle finger 2.6, the
// left's index 2.5, and from 4 cm up the port on the right's fingers were up to 12 mm in the receiver. The same pinch by the base end, the shell's direction
// in the hand and the wrist's place at the port as they were; the shell's base 15 mm from where it was in the hand (10 out along the fingers, 12 in towards
// the palm's plane). Nothing more than 1.3 mm into anything (points 1 mm apart over the skin's triangles and over the shell's and the gun's): carried, and from
// the port's mouth to 56 mm up the way, the hand rolled up to 18 degrees either way about the shell. From 60 on (the shell's base at the receiver's edge) any
// hand that stays on it is in the gun: it has to let go there or before.
// The left's gaps to it as fitted (mm, - in): palm 50.0; thumb 47.9 34.1 0.5; index 23.7 6.6 1.0; middle 26.6 -0.1 0.5; ring 28.4 21.6 24.4; little 44.7 42.5 45.5.
constexpr float kShellInGlove[12] = {0.63721f, -0.67385f, -0.37403f, 0.45957f, -0.12572f, 0.38793f, -0.91307f, 1.12433f, 0.76037f, 0.62884f, 0.16248f, 0.30302f};

// Fitted again for the new hand (the glove's own width, the fingers whole) 2026-12-09 by tools\basegrip.cpp refit (on its outline), from this table
// as fitted on the old glove (1.15 wide, the fingers at 0.88; tools/refit.h): drawn whole, each finger that went further in or off what it touched
// bent at its joints by the least that puts no part more than 1 mm further in than as fitted (as near as goes to no further in), each that touched
// touching. Deepest (mm, - in) as fitted / drawn whole before / now: palm 50.0/50.0/50.0; thumb -1.0/-0.4/-0.4; index -1.0/-3.5/-1.9; middle
// -1.0/-1.0/-1.0; ring 22.4/18.9/18.9; little 46.0/40.2/40.2. The most any joint changed: 1.25 degrees (the index).
// Each left glove bone (0-22) (bind space -> glove space): the fitted pinch, as handpose::PoseJoints gave it at width 1.15, fitted again for the new
// hand above.
constexpr float kFingers[23][12] = {
    {1.00000f, -0.00000f, -0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {0.07577f, -0.93288f, 0.35211f, 1.37931f, 0.47075f, -0.27783f, -0.83737f, 1.36114f, 0.87900f, 0.22920f, 0.41810f, -0.56617f},
    {-0.13503f, -0.10382f, -0.98539f, 0.96078f, -0.71471f, -0.67860f, 0.16943f, 2.11929f, -0.68627f, 0.72714f, 0.01743f, -0.16313f},
    {1.00000f, -0.00000f, -0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {0.56614f, 0.48652f, -0.66542f, -0.12922f, -0.82430f, 0.33771f, -0.45441f, 1.28800f, 0.00365f, 0.80576f, 0.59222f, -0.78165f},
    {1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {0.92264f, 0.29764f, -0.24527f, -0.22313f, -0.38440f, 0.76129f, -0.52218f, 0.60026f, 0.03130f, 0.57607f, 0.81680f, -0.60270f},
    {-0.11730f, -0.12192f, -0.98559f, 0.98843f, -0.71819f, -0.67503f, 0.16897f, 2.10776f, -0.68589f, 0.72766f, -0.00839f, -0.13651f},
    {0.76020f, 0.43432f, -0.48317f, -0.22840f, -0.64282f, 0.61070f, -0.46242f, 0.87981f, 0.09423f, 0.66212f, 0.74344f, -0.71008f},
    {1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {0.77608f, 0.43929f, -0.45246f, -0.25625f, -0.62378f, 0.64023f, -0.44834f, 0.82558f, 0.09273f, 0.63018f, 0.77089f, -0.68337f},
    {1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f},
    {0.55036f, 0.53412f, -0.64173f, -0.15480f, -0.80405f, 0.13198f, -0.57973f, 1.52134f, -0.22495f, 0.83504f, 0.50210f, -0.64629f},
    {0.15246f, 0.30132f, -0.94126f, 0.35835f, -0.93097f, -0.27589f, -0.23912f, 1.92266f, -0.33173f, 0.91274f, 0.23846f, -0.61762f},
    {0.09345f, -0.99532f, -0.02397f, 1.53880f, 0.41512f, 0.06084f, -0.90771f, 1.03472f, 0.90495f, 0.07488f, 0.41887f, -0.40944f},
    {0.28048f, -0.69788f, -0.65899f, 1.25775f, 0.50266f, 0.69167f, -0.51855f, 0.19910f, 0.81771f, -0.18582f, 0.54480f, -0.10370f},
    {0.69265f, 0.50370f, -0.51625f, -0.24044f, -0.71126f, 0.35817f, -0.60483f, 1.23631f, -0.11975f, 0.78613f, 0.60635f, -0.68500f},
    {0.19779f, 0.30799f, -0.93060f, 0.34061f, -0.93461f, -0.22706f, -0.27378f, 1.88532f, -0.29562f, 0.92390f, 0.24294f, -0.63699f},
    {0.58885f, 0.48595f, -0.64585f, -0.14683f, -0.80805f, 0.37165f, -0.45710f, 1.24344f, 0.01790f, 0.79103f, 0.61151f, -0.77934f},
    {0.51037f, 0.48334f, -0.71127f, -0.07983f, -0.85930f, 0.25449f, -0.44366f, 1.39220f, -0.03342f, 0.83762f, 0.54523f, -0.77944f},
};

}  // namespace shellposes
