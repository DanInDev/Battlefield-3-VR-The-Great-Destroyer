// Fitted by tools\magfit.cpp: y 0.085, slide 0.480, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 36.2; thumb 27.5 5.8 0.7; index -0.2 -0.4 -0.8; middle 3.2 0.7 1.4; ring 25.0 22.0 24.3; little 37.8 42.7 44.1.
// Fitted again on 2026-12-16 against the whole gun, not only the handle's knob. The hand had lain in the handle: 17 mm of it in the first parts of
// the index and the middle finger, and at the end of the pull 9 mm of the stock in the thumb. Now the hand is 26 mm higher and 6 further forward,
// turned 7 degrees: it lies over the handle from above, the index along its top and down over its front, the middle finger round its front end and
// its outer side, the thumb under it, the ring and the little finger folded beside them. The hold is the one it was, on the handle now instead of
// through it. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's
// surface inside the closed hand), with the Marines' glove and with Dima's hand, every mm of the 142 mm pull, the gun's own sight, the EoTech, the
// RX01 and the ACOG on it: nothing more than 1.2 mm into anything (the glove's softness is 1.5), the fingers not into each other.
inline constexpr float kF2000LeverHold[12] = {0.50049f, 0.66124f, 0.55881f, 0.17420f, -0.30726f, 0.73912f, -0.59941f, 1.34645f, -0.80938f, 0.12829f, 0.57310f, -0.01622f};
inline constexpr float kF2000LeverFingers[handpose::kBones][12] = {
    {0.97117f, 0.12801f, -0.20108f, -0.09641f, 0.04002f, 0.74404f, 0.66693f, 0.15917f, 0.23498f, -0.65575f, 0.71747f, 0.66063f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.74258f, -0.50079f, 0.44472f, 0.56833f, 0.61204f, 0.23777f, -0.75423f, 0.69873f, 0.27197f, 0.83227f, 0.48307f, -0.93929f},
    {-0.49491f, -0.47272f, -0.72910f, 1.49685f, -0.38469f, -0.63317f, 0.67165f, 1.75425f, -0.77915f, 0.61289f, 0.13151f, -0.00767f},
    {0.84797f, 0.49453f, 0.19076f, -0.50743f, -0.43209f, 0.43650f, 0.78915f, 0.72432f, 0.30699f, -0.75160f, 0.58382f, 0.75288f},
    {0.90002f, 0.42557f, 0.09406f, -0.44114f, -0.33107f, 0.52718f, 0.78261f, 0.57231f, 0.28347f, -0.73550f, 0.61537f, 0.74175f},
    {0.99626f, 0.07854f, -0.03595f, -0.07999f, -0.08158f, 0.99234f, -0.09280f, 0.06606f, 0.02839f, 0.09538f, 0.99503f, -0.12056f},
    {0.96168f, 0.26500f, 0.07028f, -0.28803f, -0.24172f, 0.94053f, -0.23870f, 0.24762f, -0.12935f, 0.21256f, 0.96855f, -0.15511f},
    {0.99948f, 0.03213f, -0.00362f, -0.03523f, -0.03229f, 0.99773f, -0.05911f, 0.02927f, 0.00171f, 0.05920f, 0.99824f, -0.06707f},
    {0.99665f, -0.00202f, -0.08171f, 0.02302f, -0.00585f, 0.99537f, -0.09588f, 0.02737f, 0.08152f, 0.09603f, 0.99203f, -0.14892f},
    {-0.47019f, -0.09888f, -0.87701f, 1.15403f, -0.71820f, -0.53467f, 0.44533f, 1.87630f, -0.51295f, 0.83925f, 0.18038f, -0.38190f},
    {0.96586f, 0.23759f, -0.10329f, -0.22171f, -0.25707f, 0.92838f, -0.26839f, 0.26969f, 0.03212f, 0.28579f, 0.95776f, -0.31873f},
    {0.99234f, 0.11412f, -0.04717f, -0.11574f, -0.11771f, 0.98967f, -0.08187f, 0.08575f, 0.03734f, 0.08679f, 0.99553f, -0.11540f},
    {0.95557f, 0.23079f, -0.18335f, -0.19671f, -0.28379f, 0.88850f, -0.36060f, 0.34041f, 0.07969f, 0.39661f, 0.91452f, -0.45362f},
    {0.98477f, 0.15820f, -0.07212f, -0.15686f, -0.16245f, 0.98504f, -0.05745f, 0.11041f, 0.06196f, 0.06829f, 0.99574f, -0.10763f},
    {0.68609f, 0.43324f, -0.58444f, -0.11098f, -0.67424f, 0.68041f, -0.28712f, 0.79604f, 0.27327f, 0.59105f, 0.75893f, -0.71065f},
    {0.07935f, 0.37528f, -0.92350f, 0.32062f, -0.98373f, -0.12031f, -0.13342f, 1.75816f, -0.16117f, 0.91907f, 0.35963f, -0.74274f},
    {0.84084f, -0.53478f, 0.08357f, 0.65443f, 0.48658f, 0.67918f, -0.54950f, 0.22094f, 0.23711f, 0.50271f, 0.83130f, -0.65397f},
    {0.99826f, 0.04096f, -0.04245f, -0.03930f, -0.05804f, 0.81030f, -0.58313f, 0.34384f, 0.01051f, 0.58458f, 0.81126f, -0.63191f},
    {0.99647f, -0.02528f, -0.08001f, 0.04751f, 0.01982f, 0.99746f, -0.06830f, 0.00322f, 0.08153f, 0.06646f, 0.99445f, -0.11798f},
    {0.19196f, 0.51349f, -0.83635f, 0.11663f, -0.98127f, 0.08660f, -0.17206f, 1.55135f, -0.01592f, 0.85371f, 0.52049f, -0.78100f},
    {0.49212f, 0.68666f, -0.53508f, -0.30577f, -0.86896f, 0.42431f, -0.25470f, 1.15716f, 0.05215f, 0.59030f, 0.80549f, -0.61583f},
    {-0.01394f, 0.56731f, -0.82338f, 0.19699f, -0.99903f, -0.04240f, -0.01230f, 1.64934f, -0.04189f, 0.82242f, 0.56734f, -0.73439f},
};
