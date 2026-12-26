// Fitted by tools\magfit.cpp: y 0.128, slide 0.364, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 7.4; thumb 12.6 3.6 -0.5; index 17.2 7.9 0.3; middle 8.8 7.0 -0.5; ring 5.7 5.5 -0.3; little 7.5 10.2 2.7.
// Fitted again on 2026-12-16 against the whole gun, the lid shut and at eight places of its swing up to 93 degrees, the hand anywhere on it from its
// back end to 90 mm forward: the old hold had its thumb, wrapped round behind the lid, 10 mm in the lid's top, and its fingers through the lid's
// right edge and 5 to 11 mm in the receiver's side under it. The same hold: the left hand laid over the lid from the left, its four fingers down the
// lid's right side, the palm close over its top (6 mm); the thumb now lies down the lid's left side, so the lid is held between it and the fingers.
// The hand's middle is 18 mm from the old one's (14 up, 10 forward), the hand turned 29 degrees. Measured on the drawn skin itself (points 1 mm
// apart over its triangles, not only their corners) and the other way round (the gun's surface inside the closed hand), with the Marines' glove and
// with Dima's hand: nothing more than 1.4 mm into anything (the glove's softness is 1.5), the fingers not into each other. Made for a slide of at
// most 90 mm along the lid: from there on the lid widens to the feed's cover and the little finger runs into it. The belt's row has this hand's
// middle as its lidGrab (below).
// Once more that evening from this, on all four real hands: the right hand on the lid (the gun in the left) is drawn by the right glove, a mesh of its
// own, and that had been 1.6 mm in. The figures above are the fit's before, its first line apart; with this one nothing is more than 1.2 mm into anything
// on any of the four, the lid shut and up its whole swing, the hand anywhere on it to 90 mm forward. The hand's middle, the belt's row's lidGrab: 0.0092,
// 0.1273, 0.3625.
inline constexpr float kPkpLidHold[12] = {-0.60886f, 0.52868f, 0.59144f, 0.26024f, 0.39266f, 0.84866f, -0.35437f, 1.11444f, -0.68928f, 0.01647f, -0.72430f, 0.47597f};
inline constexpr float kPkpLidFingers[handpose::kBones][12] = {
    {0.99776f, 0.05510f, 0.03803f, -0.06674f, -0.03996f, 0.94588f, -0.32205f, 0.13278f, -0.05371f, 0.31981f, 0.94596f, -0.32229f},
    {1.00000f, 0.00000f, -0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.68250f, -0.05651f, -0.72869f, 0.38381f, -0.58481f, 0.55579f, -0.59083f, 0.90832f, 0.43839f, 0.82940f, 0.34629f, -0.98401f},
    {0.35339f, 0.45022f, -0.82001f, 0.07762f, -0.91554f, -0.01356f, -0.40200f, 1.67176f, -0.19211f, 0.89281f, 0.40740f, -0.69901f},
    {0.99995f, 0.00983f, 0.00022f, -0.01102f, -0.00911f, 0.93481f, -0.35504f, 0.13480f, -0.00370f, 0.35502f, 0.93485f, -0.38543f},
    {0.99995f, 0.00983f, 0.00022f, -0.01102f, -0.00911f, 0.93481f, -0.35504f, 0.13480f, -0.00370f, 0.35502f, 0.93485f, -0.38543f},
    {1.00000f, 0.00006f, 0.00007f, -0.00011f, -0.00006f, 1.00000f, -0.00002f, -0.00001f, -0.00007f, 0.00002f, 1.00000f, -0.00001f},
    {0.81912f, 0.43799f, -0.37041f, -0.28760f, -0.56383f, 0.73355f, -0.37947f, 0.69435f, 0.10550f, 0.51968f, 0.84782f, -0.58799f},
    {1.00000f, 0.00011f, 0.00001f, -0.00018f, -0.00011f, 1.00000f, 0.00003f, 0.00003f, -0.00001f, -0.00003f, 1.00000f, -0.00000f},
    {0.84845f, 0.43023f, -0.30827f, -0.31269f, -0.50957f, 0.82144f, -0.25608f, 0.53510f, 0.14306f, 0.37436f, 0.91619f, -0.46674f},
    {0.29923f, 0.40442f, -0.86425f, 0.17492f, -0.94424f, -0.00487f, -0.32921f, 1.66834f, -0.13735f, 0.91457f, 0.38041f, -0.73822f},
    {0.86445f, 0.37824f, -0.33114f, -0.25942f, -0.48437f, 0.80300f, -0.34726f, 0.55909f, 0.13455f, 0.46058f, 0.87737f, -0.54476f},
    {1.00000f, 0.00004f, -0.00007f, -0.00008f, -0.00004f, 1.00000f, 0.00007f, 0.00005f, 0.00007f, -0.00007f, 1.00000f, 0.00005f},
    {0.95089f, 0.25372f, -0.17728f, -0.20971f, -0.30028f, 0.89508f, -0.32962f, 0.34633f, 0.07506f, 0.36667f, 0.92732f, -0.42133f},
    {0.99998f, -0.00446f, 0.00307f, 0.00442f, 0.00446f, 0.99999f, 0.00072f, -0.00241f, -0.00307f, -0.00071f, 0.99999f, 0.00240f},
    {0.14358f, 0.45891f, -0.87681f, 0.21096f, -0.97046f, -0.10830f, -0.21559f, 1.77036f, -0.19389f, 0.88186f, 0.42981f, -0.68126f},
    {0.66341f, 0.49269f, -0.56317f, -0.20975f, -0.74824f, 0.44328f, -0.49360f, 1.11812f, 0.00645f, 0.74884f, 0.66272f, -0.72583f},
    {0.79407f, 0.05748f, -0.60512f, 0.17233f, -0.47052f, 0.68836f, -0.55206f, 0.69756f, 0.38481f, 0.72310f, 0.57363f, -0.90163f},
    {0.98283f, 0.18317f, -0.02244f, -0.19226f, -0.18433f, 0.96856f, -0.16707f, 0.15703f, -0.00886f, 0.16833f, 0.98569f, -0.18127f},
    {0.38716f, 0.56324f, -0.72998f, -0.08135f, -0.92180f, 0.21941f, -0.31962f, 1.42613f, -0.01986f, 0.79664f, 0.60414f, -0.74127f},
    {0.49102f, 0.47801f, -0.72829f, -0.05052f, -0.87116f, 0.26853f, -0.41107f, 1.36210f, -0.00094f, 0.83630f, 0.54827f, -0.78128f},
    {0.53797f, 0.53107f, -0.65464f, -0.14958f, -0.84295f, 0.33365f, -0.42204f, 1.28935f, -0.00573f, 0.77887f, 0.62716f, -0.74023f},
    {0.23950f, 0.44152f, -0.86470f, 0.17769f, -0.94786f, -0.08653f, -0.30672f, 1.75787f, -0.21024f, 0.89307f, 0.39777f, -0.67563f},
};
