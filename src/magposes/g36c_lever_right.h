// Fitted by tools\magfit.cpp: y 0.078, slide 0.580, tilt 0, yaw 0. Each part's gap to the lever in mm: palm 36.5; thumb 26.9 15.8 31.9; index -0.7 1.3 1.1; middle 7.3 10.6 8.1; ring 30.4 31.9 34.1; little 46.8 47.7 50.0.
// The right hand on the G36C's handle (src/g36crows.h's kMag.rightLever), swung out to the gun's right for it (handmag::SwingSide): the left's own pull
// (g36c_lever.h, the game's own hand) mirrored, the index hooked round the handle from its front, the fist behind it, the thumb along the index under it, the
// forearm back and down on the gun's right. Fitted on 2026-12-16 from that table with the right glove itself, whose mesh isn't the left's mirrored: as it
// was the index went 1.9 mm into the handle, and the thumb about 6 into the laser that the GIGN's carry on that side; moved 1.6 mm, the thumb and the index
// turned by up to 2.7 degrees.
// As every right hand's table here: the left hand that is its mirror image, on the gun mirrored across its middle (handmag.cpp's LeverHoldFor mirrors it
// back). The Marines' right glove and Dima's, the hand in the gun and the gun in the hand, every 4 mm of the 105, bare and with the EoTech, the RX01, the
// ACOG, the laser, the light and the fore grip: 0.92 mm in at the most, the index on the handle.
// Its thumb refitted alone later that day (the fit's thumbto: index-2 within 0.3 mm): reaching forward under the handle it went 4.9 (Dima's) to 8.6 mm
// (the Marines') into the game's own left hand holding the gun's front, through the first centimetre of the pull; laid along the index it is clear of
// that hand all the way (0.6 mm between them at the nearest). The fitted front hand (src/fronthold.h, off by default) still meets it, up to 14 mm
// with either glove, its ring and little fingers lying where this thumb goes; moving that hand 2 to 5 cm forward doesn't clear it.
inline constexpr float kG36cLeverRightHold[12] = {-0.05211f, 0.93437f, 0.35247f, 0.26119f, 0.99164f, 0.09013f, -0.09231f, 1.12001f, -0.11802f, 0.34471f, -0.93126f, 0.72306f};
inline constexpr float kG36cLeverRightFingers[handpose::kBones][12] = {
    {0.97469f, -0.18600f, 0.12400f, 0.20134f, 0.05677f, 0.74245f, 0.66749f, 0.15234f, -0.21622f, -0.64356f, 0.73422f, 0.87387f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.49664f, -0.60683f, 0.62056f, 0.73265f, 0.86766f, 0.32832f, -0.37333f, 0.37046f, 0.02280f, 0.72384f, 0.68957f, -0.75788f},
    {-0.47667f, -0.29123f, -0.82942f, 1.30746f, -0.75359f, -0.35044f, 0.55614f, 1.71585f, -0.45263f, 0.89014f, -0.05242f, -0.45346f},
    {0.84761f, 0.16314f, 0.50492f, -0.18648f, -0.52960f, 0.31899f, 0.78598f, 0.90612f, -0.03284f, -0.93361f, 0.35678f, 1.16627f},
    {0.83575f, 0.17233f, 0.52136f, -0.19341f, -0.54876f, 0.29566f, 0.78195f, 0.94262f, -0.01940f, -0.93962f, 0.34167f, 1.16863f},
    {1.00000f, 0.00006f, 0.00007f, -0.00011f, -0.00006f, 1.00000f, -0.00002f, -0.00001f, -0.00007f, 0.00002f, 1.00000f, -0.00001f},
    {0.61654f, 0.50984f, -0.59995f, -0.20439f, -0.75936f, 0.58637f, -0.28206f, 0.93285f, 0.20799f, 0.62948f, 0.74866f, -0.74025f},
    {1.00000f, 0.00011f, 0.00001f, -0.00018f, -0.00011f, 1.00000f, 0.00003f, 0.00003f, -0.00001f, -0.00003f, 1.00000f, -0.00000f},
    {0.65078f, 0.52015f, -0.55311f, -0.24734f, -0.72643f, 0.63844f, -0.25433f, 0.84833f, 0.22085f, 0.56730f, 0.79334f, -0.68963f},
    {-0.49149f, -0.22548f, -0.84119f, 1.26285f, -0.75624f, -0.36852f, 0.54064f, 1.71443f, -0.43190f, 0.90185f, 0.01060f, -0.46305f},
    {0.64357f, 0.49511f, -0.58369f, -0.20981f, -0.72227f, 0.64517f, -0.24913f, 0.83969f, 0.25322f, 0.58192f, 0.77282f, -0.72044f},
    {1.00000f, 0.00004f, -0.00007f, -0.00008f, -0.00004f, 1.00000f, 0.00007f, 0.00005f, 0.00007f, -0.00007f, 1.00000f, 0.00005f},
    {0.61095f, 0.48557f, -0.62527f, -0.18035f, -0.74688f, 0.61542f, -0.25184f, 0.88222f, 0.26253f, 0.62088f, 0.73865f, -0.76317f},
    {1.00000f, 0.00003f, -0.00006f, -0.00010f, -0.00003f, 1.00000f, 0.00008f, 0.00002f, 0.00006f, -0.00008f, 1.00000f, 0.00007f},
    {-0.44676f, -0.73941f, -0.50367f, 1.67896f, -0.02749f, -0.55138f, 0.83381f, 1.40370f, -0.89423f, 0.38635f, 0.22600f, 0.28452f},
    {-0.10645f, 0.25849f, -0.96013f, 0.54720f, -0.99433f, -0.03041f, 0.10206f, 1.62817f, -0.00281f, 0.96554f, 0.26027f, -0.86811f},
    {0.68192f, -0.63377f, -0.36512f, 0.93515f, 0.37036f, 0.72966f, -0.57484f, 0.22339f, 0.63072f, 0.25678f, 0.73230f, -0.55005f},
    {0.95733f, -0.18533f, -0.22173f, 0.26788f, -0.01685f, 0.73020f, -0.68303f, 0.43301f, 0.28849f, 0.65762f, 0.69592f, -0.82630f},
    {-0.24319f, 0.24196f, -0.93932f, 0.65517f, -0.94536f, -0.27594f, 0.17367f, 1.83006f, -0.21718f, 0.93023f, 0.29584f, -0.69619f},
    {-0.10124f, 0.30650f, -0.94647f, 0.50918f, -0.99483f, -0.03985f, 0.09351f, 1.63396f, -0.00906f, 0.95104f, 0.30893f, -0.84291f},
    {-0.31955f, 0.08089f, -0.94411f, 0.87674f, -0.87065f, -0.41827f, 0.25886f, 1.91700f, -0.37394f, 0.90471f, 0.20409f, -0.55434f},
    {-0.42399f, -0.74865f, -0.50966f, 1.67928f, -0.04513f, -0.54460f, 0.83748f, 1.40071f, -0.90455f, 0.37809f, 0.19712f, 0.30766f},
};
