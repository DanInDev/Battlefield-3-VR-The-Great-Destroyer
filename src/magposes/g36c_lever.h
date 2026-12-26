// Fitted by tools\magfit.cpp: y 0.076, slide 0.579, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 33.5; thumb 23.3 13.3 33.6; index -0.8 2.2 0.1; middle 4.7 5.1 2.7; ring 28.7 31.0 30.6; little 44.4 45.0 50.0.
// Fitted again on 2026-12-16 against the whole gun over the handle's whole pull, swung out to its side, not only the handle: the thumb had gone 17
// mm into the gun's side, the index finger 12 mm into it and 8 into the handle, the middle finger 7 into the handle, and the knuckle of the index
// ran 9 mm into the ACOG as it came back past it. The same hold: the index hooked round the handle from its front, the fist behind it, the thumb
// forward under it. The hand is 13 mm further forward and 4 lower, turned 11 degrees; the thumb is swung out 14 degrees, so it lies along the gun's
// side and not in it, the index opened 24 and 22 degrees at its first two joints, so the handle lies in its crook and not through it. Measured on
// the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside the closed
// hand), with the Marines' glove and with Dima's hand, the left and the mirrored right, the whole pull, the ACOG and the fore grip on the gun:
// nothing more than 1.4 mm into anything (the glove's softness is 1.5), the fingers not into each other.
// The middle finger, the ring and the little finger opened on 2026-12-16, which hold nothing here: bent as they were, they lay up to 7.8, 2.2 and 1.8 mm
// inside the palm, and on Dima's hand, whose gloves end at the fingers' middles, a jagged edge of skin was all there was to see of them (filmed in Comrades
// that day). Opened by the least that clears the palm in both gloves (knuckle, middle, last joint: the middle finger 8.5, 17, 19.5 degrees; the ring 3, 16,
// 15.5 degrees; the little finger 0, 18, 14.5 degrees): what is left in his own glove is 2.2 mm of skin by its hem. The rest of the hand as it was; in the
// gun, every mm of the pull, 1.43 mm at the most. tools/foldtest.cpp F1 holds it so.
inline constexpr float kG36cLeverHold[12] = {-0.02394f, 0.92997f, 0.36685f, 0.25511f, 0.99393f, 0.06154f, -0.09115f, 1.12238f, -0.10734f, 0.36244f, -0.92580f, 0.71777f};
inline constexpr float kG36cLeverFingers[handpose::kBones][12] = {
    {0.97469f, -0.18600f, 0.12400f, 0.20134f, 0.05677f, 0.74245f, 0.66749f, 0.15234f, -0.21622f, -0.64356f, 0.73422f, 0.87387f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.74960f, -0.59540f, 0.28912f, 0.68135f, 0.45720f, 0.14991f, -0.87664f, 0.89803f, 0.47861f, 0.78931f, 0.38459f, -0.97112f},
    {-0.47798f, -0.29783f, -0.82633f, 1.31432f, -0.74784f, -0.35547f, 0.56069f, 1.71677f, -0.46072f, 0.88596f, -0.05282f, -0.44451f},
    {0.84761f, 0.16314f, 0.50492f, -0.18648f, -0.52960f, 0.31899f, 0.78598f, 0.90612f, -0.03284f, -0.93361f, 0.35678f, 1.16627f},
    {0.83575f, 0.17233f, 0.52136f, -0.19341f, -0.54876f, 0.29566f, 0.78195f, 0.94262f, -0.01940f, -0.93962f, 0.34167f, 1.16863f},
    {1.00000f, 0.00006f, 0.00007f, -0.00011f, -0.00006f, 1.00000f, -0.00002f, -0.00001f, -0.00007f, 0.00002f, 1.00000f, -0.00001f},
    {0.60248f, 0.52091f, -0.60470f, -0.20748f, -0.76807f, 0.58440f, -0.26183f, 0.93501f, 0.21700f, 0.62220f, 0.75218f, -0.73818f},
    {1.00000f, 0.00011f, 0.00001f, -0.00018f, -0.00011f, 1.00000f, 0.00003f, 0.00003f, -0.00001f, -0.00003f, 1.00000f, -0.00000f},
    {0.63790f, 0.52867f, -0.55999f, -0.24801f, -0.73632f, 0.63175f, -0.24234f, 0.85801f, 0.22566f, 0.56692f, 0.79226f, -0.69154f},
    {-0.49212f, -0.22626f, -0.84061f, 1.26397f, -0.75572f, -0.36826f, 0.54154f, 1.71361f, -0.43209f, 0.90177f, 0.01024f, -0.46257f},
    {0.64536f, 0.49520f, -0.58163f, -0.21136f, -0.72039f, 0.64778f, -0.24783f, 0.83555f, 0.25403f, 0.57894f, 0.77479f, -0.71811f},
    {1.00000f, 0.00004f, -0.00007f, -0.00008f, -0.00004f, 1.00000f, 0.00007f, 0.00005f, 0.00007f, -0.00007f, 1.00000f, 0.00005f},
    {0.60882f, 0.48511f, -0.62770f, -0.17819f, -0.74907f, 0.61206f, -0.25351f, 0.88739f, 0.26122f, 0.62454f, 0.73602f, -0.76585f},
    {1.00000f, 0.00003f, -0.00006f, -0.00010f, -0.00003f, 1.00000f, 0.00008f, 0.00002f, 0.00006f, -0.00008f, 1.00000f, 0.00007f},
    {-0.43301f, -0.76386f, -0.47856f, 1.68896f, -0.00027f, -0.53081f, 0.84749f, 1.36469f, -0.90139f, 0.36710f, 0.22964f, 0.30682f},
    {-0.11083f, 0.25362f, -0.96094f, 0.55497f, -0.99380f, -0.03799f, 0.10460f, 1.63529f, -0.00998f, 0.96656f, 0.25626f, -0.86431f},
    {0.82219f, -0.41184f, -0.39292f, 0.62672f, 0.12698f, 0.80561f, -0.57869f, 0.25912f, 0.55486f, 0.42590f, 0.71466f, -0.69738f},
    {0.97651f, 0.08092f, -0.19970f, -0.04356f, -0.19508f, 0.72562f, -0.65987f, 0.52061f, 0.09151f, 0.68333f, 0.72435f, -0.76446f},
    {-0.29273f, 0.19013f, -0.93710f, 0.73695f, -0.91879f, -0.32738f, 0.22058f, 1.85761f, -0.26485f, 0.92557f, 0.27052f, -0.65759f},
    {-0.10100f, 0.30723f, -0.94626f, 0.50831f, -0.99486f, -0.03843f, 0.09371f, 1.63246f, -0.00758f, 0.95086f, 0.30952f, -0.84358f},
    {-0.33774f, 0.06986f, -0.93864f, 0.89670f, -0.86672f, -0.41196f, 0.28120f, 1.90261f, -0.36703f, 0.90852f, 0.19969f, -0.56070f},
    {-0.42275f, -0.76147f, -0.49136f, 1.68610f, -0.04329f, -0.52462f, 0.85024f, 1.37601f, -0.90521f, 0.38071f, 0.18882f, 0.30808f},
};
