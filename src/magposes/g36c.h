// Fitted by tools\magfit.cpp: y -0.133, slide 0.418, tilt 4, yaw 0. Each part's gap to the magazine in mm: palm 5.6; thumb 0.1 2.6 -0.4; index 5.1 0.5 0.2; middle -0.3 -0.6 0.3; ring -0.4 0.3 -0.5; little 9.2 2.9 1.5.
// Fitted again on 2026-12-16 against the whole gun, not only its magazine, over its whole way out and in. The thumb had 13.5 mm of the magazine
// catch in it and went 6 mm into the receiver and the magazine, and on Dima's hand the index's knuckle had 6 mm of the magazine in it and the little
// finger went 4 in. Now the hand is 20 mm lower down the magazine, 6 further forward and 3 further out, turned 5 degrees; the thumb is bent 28
// degrees more at its knuckle and crosses behind the magazine's rear edge onto its right side, under the catch; the index is bent 34 degrees more at
// its last joint and goes round the front edge with the other three. The hold is the game's own still: the magazine in the fist from the left, the
// fingers round its front. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round
// (the gun's surface inside the closed hand), with the Marines' glove and with Dima's hand, the left and the mirrored right, every degree of the
// rock out and of the way in, the sights and the foregrip on the gun: nothing more than 1.2 mm into anything (the glove's softness is 1.5), the
// fingers not into each other.
// Once more that evening from this, on all four real hands: a right hand on the magazine (the gun in the left) is drawn by the right glove, a mesh of its
// own, and that had been 1.94 mm in. The figures above are the fit's before; with this one nothing is more than 1.30 mm into anything on any of the four.
inline constexpr float kG36cHold[12] = {0.87742f, -0.08546f, 0.47205f, 0.28136f, 0.47624f, 0.03709f, -0.87853f, 1.44433f, 0.05757f, 0.99565f, 0.07324f, 0.30572f};
inline constexpr float kG36cFingers[handpose::kBones][12] = {
    {0.92635f, 0.26436f, -0.26831f, -0.21556f, -0.29069f, 0.95474f, -0.06294f, 0.20878f, 0.23953f, 0.13630f, 0.96127f, -0.26836f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {0.81209f, -0.28850f, -0.50721f, 0.51774f, 0.18541f, 0.95176f, -0.24450f, 0.03805f, 0.55328f, 0.10453f, 0.82640f, -0.34652f},
    {0.07537f, 0.45599f, -0.88679f, 0.22289f, -0.97433f, 0.22288f, 0.03179f, 1.35013f, 0.21214f, 0.86163f, 0.46107f, -0.92288f},
    {0.92675f, 0.25103f, -0.27948f, -0.19904f, -0.28024f, 0.95742f, -0.06931f, 0.20146f, 0.25018f, 0.14256f, 0.95764f, -0.28023f},
    {0.92690f, 0.23759f, -0.29053f, -0.18229f, -0.26982f, 0.95992f, -0.07581f, 0.19436f, 0.26087f, 0.14866f, 0.95386f, -0.29194f},
    {0.98114f, 0.13060f, -0.14252f, -0.11250f, -0.14592f, 0.98393f, -0.10286f, 0.11014f, 0.12679f, 0.12171f, 0.98443f, -0.19867f},
    {0.85878f, 0.51216f, -0.01403f, -0.49361f, -0.48322f, 0.80054f, -0.35447f, 0.55142f, -0.17032f, 0.31119f, 0.93496f, -0.22878f},
    {0.99361f, 0.06732f, -0.09062f, -0.05650f, -0.07440f, 0.99423f, -0.07720f, 0.05770f, 0.08491f, 0.08345f, 0.99289f, -0.13551f},
    {0.85626f, 0.51299f, -0.06055f, -0.47804f, -0.50953f, 0.81953f, -0.26219f, 0.52857f, -0.08489f, 0.25535f, 0.96311f, -0.22544f},
    {-0.36911f, 0.27460f, -0.88790f, 0.68115f, -0.89948f, -0.34592f, 0.26694f, 1.82890f, -0.23383f, 0.89718f, 0.37468f, -0.66533f},
    {0.83630f, 0.50592f, -0.21127f, -0.42662f, -0.54802f, 0.78290f, -0.29452f, 0.58672f, 0.01639f, 0.36209f, 0.93200f, -0.38838f},
    {0.96287f, 0.23477f, -0.13328f, -0.22106f, -0.25320f, 0.95662f, -0.14413f, 0.20277f, 0.09367f, 0.17253f, 0.98054f, -0.23769f},
    {0.83606f, 0.45184f, -0.31121f, -0.34102f, -0.51556f, 0.84101f, -0.16401f, 0.47958f, 0.18763f, 0.29757f, 0.93608f, -0.42218f},
    {0.97637f, 0.21477f, 0.02398f, -0.23058f, -0.20799f, 0.96401f, -0.16559f, 0.17458f, -0.05868f, 0.15669f, 0.98590f, -0.14158f},
    {-0.26247f, 0.55985f, -0.78592f, 0.31015f, -0.94430f, -0.31660f, 0.08982f, 1.87366f, -0.19854f, 0.76572f, 0.61176f, -0.59948f},
    {0.33567f, 0.56128f, -0.75650f, -0.06927f, -0.90588f, 0.41254f, -0.09586f, 1.14173f, 0.25828f, 0.71747f, 0.64693f, -0.84209f},
    {0.88043f, -0.24548f, -0.40569f, 0.41068f, 0.23994f, 0.96859f, -0.06536f, -0.05396f, 0.40899f, -0.03979f, 0.91168f, -0.14113f},
    {0.93808f, -0.19091f, -0.28906f, 0.29393f, 0.29012f, 0.88897f, 0.35437f, -0.08454f, 0.18932f, -0.41629f, 0.88931f, 0.39379f},
    {0.53706f, 0.74121f, -0.40272f, -0.44967f, -0.84348f, 0.47785f, -0.24534f, 1.07548f, 0.01059f, 0.47145f, 0.88183f, -0.48731f},
    {-0.04367f, 0.50774f, -0.86040f, 0.24137f, -0.98520f, -0.16480f, -0.04723f, 1.77698f, -0.16577f, 0.84561f, 0.50742f, -0.68728f},
    {-0.09213f, 0.67349f, -0.73344f, 0.07058f, -0.97119f, -0.22335f, -0.08309f, 1.84302f, -0.21978f, 0.70465f, 0.67466f, -0.54807f},
    {-0.42774f, 0.42973f, -0.79522f, 0.53744f, -0.86535f, -0.44886f, 0.22289f, 1.92693f, -0.26118f, 0.78348f, 0.56385f, -0.57420f},
};
