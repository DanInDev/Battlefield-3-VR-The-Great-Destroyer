// The M1014's own left hand on its shell (its draw 450 from 13701, on that draw's bone 0: 6.4 cm long, 2.1 cm across), fitted on 2026-12-16 from the
// game's own reload and from no other gun's: build\survey\M1014_partial.bin at 3.922 s, the game's hand bringing a shell up to the loading port, its nose
// at the mouth (every shell of both its reloads lies in the hand so, till the push). The shell lies between the index finger, on its left, and the middle
// finger, on its right; the palm is under the gun, the ring and little fingers curled below the shell.
// The hand's place on the shell is the game's own, not moved at all. Three fingers are bent from the game's (degrees at the knuckle, the middle and the
// last joint, then the finger's swing):
//   the middle finger -13.6 -1.0 -2.4, 3.3: its end was 3.6 mm in the shell in the Marines' gloves, 1.6 on Dima's right hand;
//   the thumb, which the game holds 2 cm off the shell till it pushes: closed on the shell over its base, as the same reload has it 78 ms on (4.000 s),
//     then 6.0 further in at its root, 1.9 across, rolled 15.1, its two outer joints 8.2 and 7.9 (out there it would meet the gun at the ejection port);
//   the ring finger's middle joint 26.5 straighter, its last 5 more bent: it was 6.8 mm in its own palm on Dima's hands, whose gloves have no fingertips.
// Measured by the skins themselves against the meshes' own triangles, both ways (the hand's points in the shell and in the gun, theirs in the hand), on
// the Marines' gloves and on Dima's hands, the left and the right (its mirror about the shell's own line, with the right hand's own skin), carried and on
// the way up the loading port from 5 cm short of its mouth to 2 cm up it, rolled as m1014rows.h's kShellHold draws it, the bolt home and held open: 1.40
// mm at most anywhere (the glove's give is 1.5). In the shell or off it, in mm: the Marines' left the thumb 0.6 in, the middle finger 1.1 in, the index
// 1.1 off; Dima's left 1.4 in, touching, 1.4 off; the Marines' right 0.4 off, 0.3 off, 2.1 off; Dima's right 0.7 off, 0.5 in, 2.8 off. No finger's last
// part is in its own palm on Dima's hands, the middle parts 2.8 at most.
// The shell goes on up the way out of these fingers as they are, its rim by them too: within 20 degrees of its roll 1.33 mm in them as it starts, 1.16
// at most from there on; 3.5 cm on it is out of them.
// hold: the shell's bone in the left glove's bind space. Fingers: each left glove bone (0-22), bind space -> glove space.
inline constexpr float kM1014ShellHold[12] = {0.00374f, -0.99763f, 0.06871f, 0.39800f, 0.79054f, -0.03913f, -0.61115f, 1.07343f, 0.61239f, 0.05660f, 0.78852f, 0.22302f};
inline constexpr float kM1014ShellFingers[handpose::kBones][12] = {
    {0.82795f, -0.07867f, -0.55526f, 0.26502f, 0.02244f, 0.99397f, -0.10737f, 0.01264f, 0.56036f, 0.07643f, 0.82472f, -0.34258f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.09564f, -0.94534f, -0.31173f, 1.56117f, 0.61183f, 0.30285f, -0.73072f, 0.63130f, 0.78519f, -0.12084f, 0.60735f, -0.16689f},
    {-0.72405f, 0.04964f, -0.68795f, 1.05921f, -0.53569f, -0.66878f, 0.51554f, 1.92777f, -0.43449f, 0.74181f, 0.51082f, -0.43184f},
    {0.64094f, -0.39137f, -0.66032f, 0.72747f, 0.22391f, 0.91817f, -0.32686f, 0.03034f, 0.73421f, 0.06165f, 0.67612f, -0.39059f},
    {0.36874f, -0.65539f, -0.65917f, 1.16165f, 0.34790f, 0.75490f, -0.55596f, 0.18699f, 0.86197f, -0.02432f, 0.50637f, -0.33201f},
    {0.99919f, -0.00789f, -0.03946f, 0.01590f, 0.00965f, 0.99896f, 0.04463f, -0.01139f, 0.03907f, -0.04498f, 0.99822f, 0.03064f},
    {0.95339f, 0.29794f, -0.04768f, -0.29043f, -0.30130f, 0.94848f, -0.09803f, 0.24542f, 0.01601f, 0.10782f, 0.99404f, -0.12176f},
    {0.99979f, -0.00845f, -0.01847f, 0.01278f, 0.00900f, 0.99952f, 0.02975f, -0.00926f, 0.01821f, -0.02991f, 0.99939f, 0.02442f},
    {0.74052f, 0.51206f, -0.43522f, -0.31626f, -0.49984f, 0.85257f, 0.15261f, 0.39481f, 0.44921f, 0.10453f, 0.88729f, -0.32679f},
    {-0.49452f, 0.28098f, -0.82250f, 0.74191f, -0.84084f, -0.39427f, 0.37086f, 1.83582f, -0.22007f, 0.87498f, 0.43124f, -0.65907f},
    {0.79367f, 0.59239f, -0.13845f, -0.49944f, -0.60185f, 0.73141f, -0.32064f, 0.69091f, -0.08867f, 0.33781f, 0.93703f, -0.29856f},
    {0.99509f, 0.06794f, -0.07203f, -0.06153f, -0.06915f, 0.99750f, -0.01441f, 0.04088f, 0.07088f, 0.01932f, 0.99730f, -0.05768f},
    {0.58694f, 0.76785f, -0.25675f, -0.54760f, -0.77427f, 0.43963f, -0.45522f, 1.12026f, -0.23667f, 0.46598f, 0.85256f, -0.33326f},
    {0.98970f, 0.10663f, -0.09553f, -0.09834f, -0.10725f, 0.99423f, -0.00143f, 0.06258f, 0.09482f, 0.01166f, 0.99542f, -0.06168f},
    {-0.16857f, 0.36757f, -0.91459f, 0.48198f, -0.93907f, 0.22208f, 0.26234f, 1.27772f, 0.29954f, 0.90309f, 0.30774f, -0.92467f},
    {-0.43208f, 0.46264f, -0.77413f, 0.47717f, -0.84671f, -0.50362f, 0.17161f, 2.01806f, -0.31047f, 0.72961f, 0.60932f, -0.51482f},
    {0.11381f, -0.97327f, -0.19948f, 1.55330f, 0.71967f, 0.21918f, -0.65881f, 0.65218f, 0.68493f, -0.06858f, 0.72538f, -0.20722f},
    {0.97660f, -0.15986f, -0.14390f, 0.21244f, 0.07222f, 0.87392f, -0.48068f, 0.18998f, 0.20259f, 0.45904f, 0.86501f, -0.59613f},
    {0.27127f, 0.57904f, -0.76885f, -0.03418f, -0.81838f, 0.55921f, 0.13241f, 0.89168f, 0.50662f, 0.59329f, 0.62557f, -0.80922f},
    {-0.25470f, 0.51216f, -0.82026f, 0.35949f, -0.96377f, -0.20388f, 0.17196f, 1.76347f, -0.07917f, 0.83434f, 0.54554f, -0.73048f},
    {0.40557f, 0.66142f, -0.63091f, -0.20734f, -0.89861f, 0.41487f, -0.14272f, 1.16408f, 0.16735f, 0.62483f, 0.76262f, -0.69450f},
    {0.03728f, 0.57610f, -0.81653f, 0.15008f, -0.99659f, 0.08164f, 0.01210f, 1.52441f, 0.07363f, 0.81329f, 0.57718f, -0.78308f},
};
