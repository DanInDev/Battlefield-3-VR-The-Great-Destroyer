// Fitted by tools\magfit.cpp: y -0.126, slide 0.469, tilt 4, yaw 0. Each part's gap to the magazine in mm: palm 9.1; thumb 0.1 -0.0 0.2; index 7.0 -0.3 -0.9; middle 0.9 0.3 0.8; ring 0.6 1.0 1.5; little 10.8 2.8 1.5.
// Fitted again on 2026-12-16 against the whole gun, not only its magazine, over its whole way out and in. The thumb had gone 16 mm into the receiver
// above the trigger guard, the index 13 and the middle finger 11 into the receiver in front of the well as the magazine rocks, and on Dima's hand
// the thumb 9 and the ring 5 into the magazine itself. Now the hand is 21 mm lower down the magazine and 7 further forward, turned 6 degrees; the
// thumb is straightened (26 degrees at its last joint) and stands up the magazine's rear edge beside the trigger guard, the four fingers lie round
// the front edge, the little finger closed 9 degrees at its knuckle and opened 9 and 13 at its other two. The hold is the game's own still: the
// magazine in the fist from the left, the fingers round its front. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only
// their corners) and the other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's hand, the left and the
// mirrored right, every degree of the rock out and of the way in, the irons, the EoTech, the RX01 and the ACOG on the gun: nothing more than 1.2 mm
// into anything (the glove's softness is 1.5), the fingers not into each other.
// Once more that evening from this, on all four real hands: a right hand on the magazine (the gun in the left) is drawn by the right glove, a mesh of its
// own, and that had been 2.75 mm in. The figures above are the fit's before; with this one nothing is more than 1.32 mm into anything on any of the four.
inline constexpr float kSg553Hold[12] = {0.86250f, -0.04667f, 0.50389f, 0.23919f, 0.50329f, -0.02456f, -0.86377f, 1.46776f, 0.05269f, 0.99861f, 0.00231f, 0.32815f};
inline constexpr float kSg553Fingers[handpose::kBones][12] = {
    {0.92635f, 0.26436f, -0.26831f, -0.21556f, -0.29069f, 0.95474f, -0.06294f, 0.20878f, 0.23953f, 0.13630f, 0.96127f, -0.26836f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {0.99447f, 0.06418f, -0.08306f, -0.05887f, -0.03301f, 0.94237f, 0.33296f, 0.01207f, 0.09964f, -0.32838f, 0.93928f, 0.32587f},
    {0.05354f, 0.42497f, -0.90363f, 0.25449f, -0.99588f, 0.08898f, -0.01715f, 1.51497f, 0.07312f, 0.90083f, 0.42799f, -0.89709f},
    {0.92675f, 0.25103f, -0.27948f, -0.19904f, -0.28024f, 0.95742f, -0.06931f, 0.20146f, 0.25018f, 0.14256f, 0.95764f, -0.28023f},
    {0.92690f, 0.23759f, -0.29053f, -0.18229f, -0.26982f, 0.95992f, -0.07581f, 0.19436f, 0.26087f, 0.14866f, 0.95386f, -0.29194f},
    {0.98114f, 0.13060f, -0.14252f, -0.11250f, -0.14592f, 0.98393f, -0.10286f, 0.11014f, 0.12679f, 0.12171f, 0.98443f, -0.19867f},
    {0.63247f, 0.66717f, -0.39351f, -0.44582f, -0.77259f, 0.50701f, -0.38215f, 1.03853f, -0.05544f, 0.54572f, 0.83613f, -0.52439f},
    {0.99361f, 0.06732f, -0.09062f, -0.05650f, -0.07440f, 0.99423f, -0.07720f, 0.05770f, 0.08491f, 0.08345f, 0.99289f, -0.13551f},
    {0.70844f, 0.66111f, -0.24709f, -0.51390f, -0.70251f, 0.62691f, -0.33685f, 0.86269f, -0.06780f, 0.41222f, 0.90856f, -0.39300f},
    {-0.51559f, 0.06343f, -0.85448f, 0.95843f, -0.79580f, -0.40512f, 0.45009f, 1.78297f, -0.31761f, 0.91206f, 0.25935f, -0.60859f},
    {0.49532f, 0.63413f, -0.59375f, -0.29044f, -0.86435f, 0.42816f, -0.26378f, 1.13974f, 0.08694f, 0.64387f, 0.76018f, -0.69428f},
    {0.96287f, 0.23477f, -0.13328f, -0.22106f, -0.25320f, 0.95662f, -0.14413f, 0.20277f, 0.09367f, 0.17253f, 0.98054f, -0.23769f},
    {0.47837f, 0.53001f, -0.70017f, -0.14689f, -0.87661f, 0.33559f, -0.34487f, 1.26066f, 0.05218f, 0.77875f, 0.62515f, -0.80086f},
    {0.97637f, 0.21477f, 0.02398f, -0.23058f, -0.20799f, 0.96401f, -0.16559f, 0.17458f, -0.05868f, 0.15669f, 0.98590f, -0.14158f},
    {-0.27070f, 0.54904f, -0.79075f, 0.31264f, -0.93931f, -0.33047f, 0.09211f, 1.88553f, -0.21075f, 0.76769f, 0.60517f, -0.60019f},
    {0.26971f, 0.52863f, -0.80486f, -0.00263f, -0.95643f, 0.24404f, -0.16023f, 1.36305f, 0.11173f, 0.81301f, 0.57143f, -0.86060f},
    {0.98954f, 0.04536f, -0.13695f, -0.02165f, -0.01800f, 0.98068f, 0.19482f, -0.00057f, 0.14314f, -0.19031f, 0.97123f, 0.14500f},
    {0.99657f, -0.00130f, -0.08274f, 0.01377f, 0.03083f, 0.93370f, 0.35673f, -0.00860f, 0.07680f, -0.35806f, 0.93053f, 0.37562f},
    {0.41417f, 0.76499f, -0.49319f, -0.39298f, -0.91001f, 0.33694f, -0.24156f, 1.26219f, -0.01862f, 0.54886f, 0.83571f, -0.54643f},
    {0.01116f, 0.54507f, -0.83831f, 0.14377f, -0.99990f, -0.00123f, -0.01412f, 1.60852f, -0.00872f, 0.83838f, 0.54501f, -0.79060f},
    {0.05874f, 0.66775f, -0.74206f, -0.02619f, -0.99414f, -0.02841f, -0.10425f, 1.65857f, -0.09070f, 0.74384f, 0.66217f, -0.66809f},
    {-0.47244f, 0.27663f, -0.83684f, 0.71900f, -0.82659f, -0.46856f, 0.31176f, 1.90001f, -0.30588f, 0.83901f, 0.45001f, -0.58077f},
};
