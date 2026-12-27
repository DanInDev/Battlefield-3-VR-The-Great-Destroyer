// Fitted by tools\magfit.cpp: y 0.064, slide 0.459, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 26.9; thumb 47.5 50.0 50.0; index 45.1 47.2 50.0; middle 26.3 28.6 38.3; ring 1.9 7.6 26.3; little 2.5 1.2 7.2.
// Fitted again on 2026-12-16 against the whole gun, not only the bolt handle. Over the pull the little finger went 11 mm into the receiver's right
// side and the ring 10, the palm and the little finger's knuckle 13 to 14 into the Kobra, the little finger 3 into the sight rail and the magazine's
// top; and the thumb went 15 mm through the index. The knob stands only 13 mm past the receiver, so the fist stands beside the gun now (12 mm
// further to its right, 17 higher, turned 9 degrees) and draws the knob back with its little finger, opened 20 to 45 degrees at its joints to lie in
// front of it and under it, the ring finger at its end and the thumb outside the fingers. Measured on the drawn skin itself (points 1 mm apart over
// its triangles, not only their corners) and the other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's
// hand, every mm of the 99.6 mm pull, the rail and the Kobra on the gun: nothing more than 1.2 mm into anything (the glove's softness is 1.5), the
// fingers at most 1.7 into their neighbours' sides.
inline constexpr float kAsValLeverHold[12] = {0.33994f, -0.07909f, 0.93712f, 0.13606f, -0.65591f, 0.69416f, 0.29652f, 0.87219f, -0.67396f, -0.71546f, 0.18410f, 0.12102f};
inline constexpr float kAsValLeverFingers[handpose::kBones][12] = {
    {0.77745f, -0.44545f, -0.44401f, 0.68378f, 0.18437f, 0.83636f, -0.51625f, 0.17260f, 0.60132f, 0.31950f, 0.73235f, -0.62090f},
    {1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {0.61797f, -0.69521f, 0.36716f, 0.82171f, 0.62701f, 0.15405f, -0.76363f, 0.80653f, 0.47432f, 0.70211f, 0.53110f, -0.89724f},
    {-0.42260f, 0.47580f, -0.77137f, 0.45930f, -0.90590f, -0.19598f, 0.37542f, 1.67813f, 0.02745f, 0.85744f, 0.51385f, -0.81133f},
    {0.50040f, -0.73413f, -0.45896f, 1.15064f, 0.25093f, 0.63033f, -0.73465f, 0.40470f, 0.82863f, 0.25246f, 0.49964f, -0.62405f},
    {-0.35905f, -0.93159f, 0.05668f, 1.72634f, -0.09024f, -0.02579f, -0.99559f, 1.35544f, 0.92894f, -0.36258f, -0.07480f, 0.10642f},
    {0.99727f, 0.05176f, -0.05263f, -0.04769f, -0.05396f, 0.99769f, -0.04131f, 0.03719f, 0.05037f, 0.04404f, 0.99776f, -0.07477f},
    {0.42599f, 0.71391f, -0.55575f, -0.33639f, -0.90415f, 0.31405f, -0.28964f, 1.30581f, -0.03225f, 0.62587f, 0.77926f, -0.61077f},
    {0.99807f, 0.02516f, -0.05671f, -0.01738f, -0.02601f, 0.99956f, -0.01425f, 0.01615f, 0.05633f, 0.01569f, 0.99829f, -0.04591f},
    {0.60415f, 0.68231f, -0.41164f, -0.43993f, -0.79557f, 0.54595f, -0.26268f, 0.98673f, 0.04550f, 0.48619f, 0.87267f, -0.52515f},
    {-0.42672f, -0.85518f, -0.29423f, 1.71474f, 0.23925f, -0.42049f, 0.87518f, 1.11763f, -0.87217f, 0.30306f, 0.38403f, 0.29833f},
    {0.21325f, 0.56853f, -0.79455f, -0.00962f, -0.96896f, 0.01898f, -0.24648f, 1.64535f, -0.12505f, 0.82244f, 0.55493f, -0.71871f},
    {0.99271f, 0.09481f, -0.07443f, -0.08990f, -0.09807f, 0.99432f, -0.04144f, 0.06379f, 0.07008f, 0.04844f, 0.99636f, -0.08962f},
    {0.64371f, 0.74126f, -0.19017f, -0.56640f, -0.76507f, 0.61768f, -0.18206f, 0.86899f, -0.01749f, 0.26269f, 0.96472f, -0.26334f},
    {0.98580f, 0.14434f, -0.08575f, -0.13983f, -0.14792f, 0.98831f, -0.03692f, 0.09596f, 0.07942f, 0.04908f, 0.99563f, -0.09533f},
    {-0.70154f, -0.48191f, -0.52498f, 1.55020f, -0.18633f, -0.58702f, 0.78784f, 1.54964f, -0.68783f, 0.65052f, 0.32202f, -0.13550f},
    {0.00222f, 0.75179f, -0.65940f, -0.10368f, -0.99218f, 0.08398f, 0.09239f, 1.50241f, 0.12483f, 0.65404f, 0.74609f, -0.71012f},
    {0.72377f, -0.45632f, -0.51761f, 0.74439f, 0.26982f, 0.87756f, -0.39634f, 0.08782f, 0.63510f, 0.14720f, 0.75828f, -0.42695f},
    {0.92842f, 0.06047f, -0.36659f, 0.03268f, -0.10107f, 0.99056f, -0.09258f, 0.07280f, 0.35753f, 0.12300f, 0.92577f, -0.30261f},
    {-0.44387f, 0.31101f, -0.84038f, 0.65977f, -0.85439f, -0.42965f, 0.29226f, 1.90961f, -0.27018f, 0.84775f, 0.45643f, -0.62090f},
    {-0.56433f, -0.11667f, -0.81726f, 1.16732f, -0.59400f, -0.63012f, 0.50012f, 1.92756f, -0.57333f, 0.76768f, 0.28629f, -0.33546f},
    {-0.59215f, 0.08340f, -0.80149f, 0.97892f, -0.67897f, -0.58732f, 0.44052f, 1.93801f, -0.43399f, 0.80506f, 0.40440f, -0.47137f},
    {-0.67557f, -0.60771f, -0.41750f, 1.63853f, -0.02597f, -0.54629f, 0.83720f, 1.39996f, -0.73684f, 0.57642f, 0.35327f, -0.04127f},
};
