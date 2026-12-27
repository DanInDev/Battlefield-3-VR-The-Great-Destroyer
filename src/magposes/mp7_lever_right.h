// Fitted by tools\magfit.cpp: y 0.091, slide 0.128, tilt 0, yaw 0. Each part's gap to the lever in mm: palm 50.0; thumb 50.0 50.0 30.0; index 23.3 13.6 1.4; middle 26.1 19.6 0.2; ring 25.6 24.4 37.5; little 50.0 50.0 50.0.
// The right hand on the MP7's T handle (src/mp7rows.h's kMag.rightLever), fitted on 2026-12-16 from mp7_lever.h's left one with the right glove itself: its
// mesh isn't the left's mirrored (a vertex lies up to 5 mm from it, docs/research/left-hand-like-right.md), and the left's table mirrored onto it left the
// index and the middle 1.5 and 1.4 mm short of the handle's wings. The same pull: the two over the T from behind, one either side of the hood, down
// the wings' front faces, the thumb at rest beside it, the other two curled; a little straighter, the hand 3 cm further back.
// As every right hand's table here: the left hand that is its mirror image, on the gun mirrored across its middle (handmag.cpp's LeverHoldFor mirrors it
// back). The Marines' right glove and Dima's, skin against skin, the hand in the gun and the gun in the hand, the stock out, at rest and at every 1 mm
// of the 60: 0.29 mm in at the most; the index and the middle on the wings at rest, 0.1 mm off to 0.3 in on both.
inline constexpr float kMp7LeverRightHold[12] = {0.64698f, 0.49496f, 0.58002f, 0.40417f, -0.37971f, 0.86879f, -0.31783f, 1.06721f, -0.66124f, -0.01461f, 0.75004f, 0.12603f};
inline constexpr float kMp7LeverRightFingers[handpose::kBones][12] = {
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.94928f, -0.31369f, 0.02118f, 0.36622f, 0.27140f, 0.78356f, -0.55891f, 0.23541f, 0.15874f, 0.53629f, 0.82896f, -0.63088f},
    {-0.32224f, -0.75649f, -0.56911f, 1.65072f, 0.18499f, -0.63990f, 0.74585f, 1.42730f, -0.92842f, 0.13507f, 0.34616f, 0.51281f},
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.98516f, -0.03597f, 0.16785f, 0.00737f, 0.02653f, 0.99795f, 0.05819f, -0.02642f, -0.16961f, -0.05289f, 0.98410f, 0.15574f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.94922f, 0.13894f, -0.28226f, -0.05415f, -0.09080f, 0.97998f, 0.17713f, 0.02651f, 0.30121f, -0.14250f, 0.94285f, 0.00804f},
    {-0.31285f, -0.20425f, -0.92758f, 1.18096f, -0.43529f, -0.83716f, 0.33115f, 2.06937f, -0.84419f, 0.50738f, 0.17301f, 0.13932f},
    {0.85518f, 0.46843f, -0.22189f, -0.37461f, -0.50626f, 0.66303f, -0.55144f, 0.76574f, -0.11119f, 0.58391f, 0.80417f, -0.52334f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.70318f, 0.60784f, -0.36887f, -0.41181f, -0.68013f, 0.42381f, -0.59815f, 1.11845f, -0.20726f, 0.67148f, 0.71144f, -0.54630f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.29919f, 0.35108f, -0.88726f, 0.25567f, -0.93237f, 0.30532f, -0.19356f, 1.31876f, 0.20295f, 0.88516f, 0.41869f, -0.87970f},
    {-0.29581f, 0.01592f, -0.95511f, 0.92009f, -0.56391f, -0.80994f, 0.16115f, 2.18345f, -0.77103f, 0.58629f, 0.24860f, -0.02771f},
    {0.96180f, -0.27314f, -0.01799f, 0.32603f, 0.24807f, 0.89756f, -0.36451f, 0.07009f, 0.11571f, 0.34611f, 0.93102f, -0.42837f},
    {0.97432f, -0.21568f, -0.06458f, 0.26619f, 0.20312f, 0.96581f, -0.16112f, -0.02994f, 0.09713f, 0.14385f, 0.98482f, -0.20539f},
    {0.62646f, 0.41776f, -0.65806f, -0.06858f, -0.66133f, 0.73170f, -0.16506f, 0.70448f, 0.41255f, 0.53859f, 0.73466f, -0.72478f},
    {0.06452f, 0.40390f, -0.91253f, 0.32133f, -0.85233f, -0.45327f, -0.26087f, 2.07115f, -0.51898f, 0.79463f, 0.31501f, -0.38884f},
    {0.61834f, 0.63101f, -0.46847f, -0.32005f, -0.78579f, 0.48577f, -0.38284f, 1.09900f, -0.01400f, 0.60483f, 0.79623f, -0.58041f},
    {0.23735f, 0.58954f, -0.77206f, 0.03145f, -0.95630f, 0.00212f, -0.29237f, 1.67928f, -0.17075f, 0.80773f, 0.56431f, -0.63583f},
};
