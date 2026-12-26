// Fitted by tools\magfit.cpp: y -0.005, slide 0.513, tilt 0, yaw 0. Each part's gap to the lever in mm: palm 22.6; thumb 44.6 50.0 50.0; index 50.0 50.0 50.0; middle 41.9 42.7 43.9; ring 19.1 16.3 20.7; little 5.8 2.6 3.9.
// The right hand on the SG 553's knob from below (src/sg553rows.h's kMag.rightLever): the palm up, the little finger, the one by the gun, hooked up round the
// knob's front, the others outside it. The plain hook (bar_lever.h's kBarLittle) turned under it went 2.7 mm into the EoTech's mount as the knob came back, its
// index and middle 3 to 4 mm into their own palm: those two opened, the hand fitted again on 2026-12-16 with the right glove itself, what the campaign puts on
// this gun all on it. The table as sg553_lever_right.h's. Both right gloves, both ways, every 4 mm of the 80, bare and with every sight this gun's own data has
// a place for, the laser, the light and the fore grip: 1.03 mm in at the most. The thumb laid along the index finger that evening, as a closed hand's: it
// stood straight up beside the gun, holding nothing (the line above is from before that). 0.00 mm of it in the gun or the knob on either right glove.
inline constexpr float kSg553LeverRightUnderHold[12] = {-0.34657f, -0.45347f, 0.82114f, 0.14030f, 0.60502f, -0.77702f, -0.17375f, 1.13650f, 0.71682f, 0.43659f, 0.54364f, -0.12594f};
inline constexpr float kSg553LeverRightUnderFingers[handpose::kBones][12] = {
    {0.79329f, -0.50289f, -0.34321f, 0.72387f, 0.38943f, 0.85242f, -0.34890f, 0.02334f, 0.46802f, 0.14312f, 0.87205f, -0.37792f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.83151f, 0.09723f, 0.54692f, -0.16401f, 0.40110f, 0.57607f, -0.71223f, 0.45982f, -0.38432f, 0.81160f, 0.44001f, -0.55814f},
    {-0.56768f, 0.04262f, -0.82214f, 0.99968f, -0.72512f, -0.49872f, 0.47485f, 1.86790f, -0.38978f, 0.86571f, 0.31403f, -0.54630f},
    {0.59630f, -0.71704f, -0.36094f, 1.06692f, 0.47748f, 0.67824f, -0.55857f, 0.20740f, 0.64532f, 0.16073f, 0.74681f, -0.46775f},
    {-0.16564f, -0.98597f, 0.02058f, 1.69465f, 0.24115f, -0.06073f, -0.96858f, 1.22160f, 0.95625f, -0.15548f, 0.24783f, -0.19144f},
    {0.99726f, 0.05177f, -0.05280f, -0.04767f, -0.05398f, 0.99768f, -0.04146f, 0.03723f, 0.05053f, 0.04419f, 0.99774f, -0.07503f},
    {0.53220f, 0.70092f, -0.47484f, -0.40067f, -0.84633f, 0.42591f, -0.31990f, 1.15911f, -0.02198f, 0.57213f, 0.81987f, -0.56769f},
    {0.99806f, 0.02535f, -0.05679f, -0.01757f, -0.02620f, 0.99955f, -0.01428f, 0.01626f, 0.05640f, 0.01574f, 0.99828f, -0.04600f},
    {0.53282f, 0.70787f, -0.46369f, -0.41642f, -0.84500f, 0.47460f, -0.24644f, 1.08758f, 0.04562f, 0.52312f, 0.85102f, -0.56029f},
    {-0.69550f, -0.28049f, -0.66152f, 1.37825f, -0.44170f, -0.55925f, 0.70152f, 1.70096f, -0.56673f, 0.78010f, 0.26506f, -0.33363f},
    {0.43245f, 0.68595f, -0.58519f, -0.30424f, -0.90161f, 0.32240f, -0.28838f, 1.29010f, -0.00914f, 0.65233f, 0.75788f, -0.64456f},
    {0.99271f, 0.09473f, -0.07453f, -0.08979f, -0.09799f, 0.99432f, -0.04147f, 0.06375f, 0.07018f, 0.04847f, 0.99636f, -0.08970f},
    {0.55466f, 0.67825f, -0.48200f, -0.39186f, -0.83207f, 0.44942f, -0.32510f, 1.11498f, -0.00387f, 0.58137f, 0.81363f, -0.58327f},
    {0.98587f, 0.14406f, -0.08545f, -0.13960f, -0.14762f, 0.98835f, -0.03693f, 0.09576f, 0.07914f, 0.04902f, 0.99566f, -0.09512f},
    {-0.68328f, -0.56993f, -0.45643f, 1.60960f, -0.09026f, -0.55438f, 0.82736f, 1.45092f, -0.72457f, 0.60651f, 0.32734f, -0.07111f},
    {-0.24521f, 0.42510f, -0.87130f, 0.42305f, -0.95110f, -0.27959f, 0.13125f, 1.85160f, -0.18780f, 0.86088f, 0.47287f, -0.69650f},
    {0.97915f, -0.07995f, 0.18670f, 0.05496f, 0.07623f, 0.99673f, 0.02708f, -0.04154f, -0.18826f, -0.01227f, 0.98204f, 0.10615f},
    {0.91793f, 0.39203f, 0.06108f, -0.41502f, -0.39538f, 0.91665f, 0.05859f, 0.27006f, -0.03301f, -0.07793f, 0.99641f, 0.09911f},
    {-0.46782f, 0.29653f, -0.83259f, 0.68317f, -0.84306f, -0.43251f, 0.31966f, 1.90025f, -0.26533f, 0.85148f, 0.45232f, -0.62801f},
    {-0.58457f, -0.01862f, -0.81113f, 1.08211f, -0.66054f, -0.56961f, 0.48911f, 1.89785f, -0.47113f, 0.82171f, 0.32069f, -0.44756f},
    {-0.54758f, 0.15559f, -0.82217f, 0.88663f, -0.73384f, -0.56139f, 0.38250f, 1.95411f, -0.40204f, 0.81280f, 0.42159f, -0.49956f},
    {-0.68821f, -0.55838f, -0.46322f, 1.61082f, -0.07843f, -0.57748f, 0.81263f, 1.46465f, -0.72126f, 0.59560f, 0.35363f, -0.06696f},
};
