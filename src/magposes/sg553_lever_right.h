// Fitted by tools\magfit.cpp: y 0.051, slide 0.420, tilt 0, yaw 0. Each part's gap to the lever in mm: palm 48.6; thumb 33.4 9.8 13.5; index 15.1 7.5 1.0; middle 26.0 20.5 11.1; ring 35.1 32.0 37.5; little 50.0 50.0 50.0.
// The right hand on the SG 553's knob over the top (src/sg553rows.h's kMag.rightLever): on the gun's right, the palm down, the index hooked round the knob's
// front, the fist behind it. The plain hook (bar_lever.h's kBarIndex) on it went 2.0 mm into the EoTech's mount as the knob came back: fitted again from it
// on 2026-12-16 with the right glove itself, what the campaign puts on this gun all on it.
// As every right hand's table here: the left hand that is its mirror image, on the gun mirrored across its middle (handmag.cpp's LeverHoldFor mirrors it
// back). The Marines' right glove and Dima's, the hand in the gun and the gun in the hand, every 4 mm of the 80, bare and with what the campaign puts on this
// gun (its irons, the EoTech, the RX01, the ACOG, the laser, the fore grip), the IRNV and the light: 1.02 mm in at the most. (Of the sights it has a place for
// and never has: a PSO-1, a rifle scope and an M145 would be in the index's way, 6 to 11 mm.)
inline constexpr float kSg553LeverRightHold[12] = {0.60955f, 0.64348f, 0.46300f, 0.26723f, -0.21826f, 0.69770f, -0.68233f, 1.36395f, -0.76210f, 0.31487f, 0.56574f, 0.00646f};
inline constexpr float kSg553LeverRightFingers[handpose::kBones][12] = {
    {0.97117f, 0.12801f, -0.20108f, -0.09641f, 0.04002f, 0.74404f, 0.66693f, 0.15917f, 0.23498f, -0.65575f, 0.71747f, 0.66063f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.78700f, -0.36283f, 0.49897f, 0.38128f, 0.60671f, 0.30850f, -0.73262f, 0.61671f, 0.11189f, 0.87931f, 0.46292f, -0.90995f},
    {-0.48231f, -0.45877f, -0.74626f, 1.48087f, -0.45137f, -0.59995f, 0.66055f, 1.76235f, -0.75075f, 0.65543f, 0.08230f, -0.05385f},
    {0.84797f, 0.49453f, 0.19076f, -0.50743f, -0.43209f, 0.43650f, 0.78915f, 0.72432f, 0.30699f, -0.75160f, 0.58382f, 0.75288f},
    {0.90002f, 0.42557f, 0.09406f, -0.44114f, -0.33107f, 0.52718f, 0.78261f, 0.57231f, 0.28347f, -0.73550f, 0.61537f, 0.74175f},
    {0.99626f, 0.07854f, -0.03595f, -0.07999f, -0.08158f, 0.99234f, -0.09280f, 0.06606f, 0.02839f, 0.09538f, 0.99503f, -0.12056f},
    {0.94528f, -0.19431f, 0.26208f, 0.17520f, 0.17233f, 0.97946f, 0.10464f, -0.10714f, -0.27702f, -0.05375f, 0.95936f, 0.21911f},
    {0.99948f, 0.03213f, -0.00362f, -0.03523f, -0.03229f, 0.99773f, -0.05911f, 0.02927f, 0.00171f, 0.05920f, 0.99824f, -0.06707f},
    {0.99680f, -0.07484f, -0.02800f, 0.08933f, 0.07317f, 0.99572f, -0.05651f, -0.02552f, 0.03211f, 0.05428f, 0.99800f, -0.07795f},
    {-0.47379f, -0.10875f, -0.87389f, 1.16906f, -0.71242f, -0.53600f, 0.45295f, 1.87455f, -0.51767f, 0.83718f, 0.17648f, -0.37389f},
    {0.98314f, 0.17439f, -0.05491f, -0.17386f, -0.18215f, 0.96017f, -0.21192f, 0.18120f, 0.01576f, 0.21835f, 0.97574f, -0.24086f},
    {0.99234f, 0.11412f, -0.04717f, -0.11574f, -0.11771f, 0.98967f, -0.08187f, 0.08575f, 0.03734f, 0.08679f, 0.99553f, -0.11540f},
    {0.96991f, 0.18467f, -0.15860f, -0.16022f, -0.22356f, 0.93358f, -0.28008f, 0.24240f, 0.09635f, 0.30711f, 0.94678f, -0.37341f},
    {0.98477f, 0.15820f, -0.07212f, -0.15686f, -0.16245f, 0.98504f, -0.05745f, 0.11041f, 0.06196f, 0.06829f, 0.99574f, -0.10763f},
    {0.28771f, 0.53093f, -0.79707f, 0.07548f, -0.95763f, 0.14849f, -0.24677f, 1.50666f, -0.01266f, 0.83431f, 0.55116f, -0.74600f},
    {0.11043f, 0.37747f, -0.91941f, 0.30113f, -0.99018f, -0.03798f, -0.13452f, 1.67741f, -0.08569f, 0.92524f, 0.36957f, -0.79238f},
    {0.89564f, -0.42895f, 0.11757f, 0.50295f, 0.41553f, 0.71273f, -0.56512f, 0.22115f, 0.15862f, 0.55500f, 0.81659f, -0.67112f},
    {0.98680f, 0.16111f, -0.01601f, -0.17320f, -0.13929f, 0.79440f, -0.59121f, 0.40279f, -0.08253f, 0.58564f, 0.80636f, -0.58679f},
    {0.98535f, 0.11480f, -0.12606f, -0.08000f, -0.13875f, 0.96961f, -0.20152f, 0.16056f, 0.09910f, 0.21606f, 0.97133f, -0.28092f},
    {0.19721f, 0.51349f, -0.83512f, 0.11662f, -0.98033f, 0.09695f, -0.17189f, 1.54225f, -0.00729f, 0.85260f, 0.52251f, -0.78345f},
    {0.76408f, 0.54045f, -0.35225f, -0.33651f, -0.63231f, 0.73567f, -0.24285f, 0.70333f, 0.12788f, 0.40828f, 0.90386f, -0.48712f},
    {0.09734f, 0.58629f, -0.80423f, 0.13480f, -0.99493f, 0.07790f, -0.06362f, 1.55019f, 0.02535f, 0.80635f, 0.59089f, -0.75286f},
};
