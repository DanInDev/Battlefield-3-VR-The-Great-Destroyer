// Fitted by tools\magfit.cpp: y 0.079, slide 0.520, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 28.7; thumb 44.5 50.0 50.0; index 39.4 42.8 50.0; middle 21.0 26.0 36.2; ring 0.6 13.0 28.0; little 0.9 0.7 9.4.
// Fitted again on 2026-12-16 against the whole gun, not only the bolt's handle. Over the whole pull the little finger went 9.6 mm into the
// receiver's right side (8.4 on Dima's hand) and the palm 7.0 at its start, the handle stood 6.6 mm inside the little finger and 3.3 inside the
// ring, and the thumb went 14.9 mm into the index. The handle stands only 21 mm past the receiver, so the fist stands beside the gun now (8 mm
// further to its right, 25 higher, turned 19 degrees) and draws the handle back with its little finger, opened 45 degrees at its knuckle, 29 at its
// middle joint and 21 at its last to lie in front of it and under it; the ring's first part at its end, the thumb outside the fingers. The hold as
// the game has it: over the top, the palm back, the back of the hand forward. Measured on the drawn skin itself (points 1 mm apart over its
// triangles, not only their corners) and the other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's
// hand, every mm of the 99 mm pull, the Kobra on the gun: nothing more than 1.3 mm into anything (the glove's softness is 1.5), the fingers not into
// each other.
inline constexpr float kAk74LeverHold[12] = {0.52951f, -0.04192f, 0.84727f, 0.13390f, -0.50905f, 0.78327f, 0.35688f, 0.81711f, -0.67860f, -0.62027f, 0.39341f, 0.00761f};
inline constexpr float kAk74LeverFingers[handpose::kBones][12] = {
    {0.77745f, -0.44545f, -0.44401f, 0.68378f, 0.18437f, 0.83636f, -0.51625f, 0.17260f, 0.60132f, 0.31950f, 0.73235f, -0.62090f},
    {1.00000f, 0.00000f, -0.00000f, 0.00000f, 0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {0.54819f, -0.76889f, 0.32911f, 0.94312f, 0.57869f, 0.06459f, -0.81299f, 0.93641f, 0.60384f, 0.63612f, 0.48035f, -0.88067f},
    {-0.48651f, 0.39175f, -0.78092f, 0.58705f, -0.86780f, -0.32022f, 0.37999f, 1.78393f, -0.10121f, 0.86255f, 0.49575f, -0.74091f},
    {0.50040f, -0.73413f, -0.45896f, 1.15064f, 0.25093f, 0.63033f, -0.73465f, 0.40470f, 0.82863f, 0.25246f, 0.49964f, -0.62405f},
    {-0.35905f, -0.93159f, 0.05668f, 1.72634f, -0.09024f, -0.02579f, -0.99559f, 1.35544f, 0.92894f, -0.36258f, -0.07480f, 0.10642f},
    {0.99727f, 0.05176f, -0.05263f, -0.04769f, -0.05396f, 0.99769f, -0.04131f, 0.03719f, 0.05037f, 0.04404f, 0.99776f, -0.07477f},
    {0.44049f, 0.70336f, -0.55789f, -0.33247f, -0.89671f, 0.31475f, -0.31121f, 1.30606f, -0.04330f, 0.63736f, 0.76935f, -0.61476f},
    {0.99807f, 0.02516f, -0.05671f, -0.01738f, -0.02601f, 0.99956f, -0.01425f, 0.01615f, 0.05633f, 0.01569f, 0.99829f, -0.04591f},
    {0.60160f, 0.68029f, -0.41866f, -0.43458f, -0.79792f, 0.53641f, -0.27493f, 1.00154f, 0.03753f, 0.49946f, 0.86553f, -0.53360f},
    {-0.56344f, -0.76816f, -0.30407f, 1.70449f, 0.10673f, -0.43265f, 0.89522f, 1.20118f, -0.81924f, 0.47195f, 0.32575f, 0.11365f},
    {0.17677f, 0.63815f, -0.74936f, -0.07364f, -0.98080f, 0.05054f, -0.18833f, 1.60561f, -0.08231f, 0.76825f, 0.63483f, -0.70164f},
    {0.99271f, 0.09481f, -0.07443f, -0.08990f, -0.09807f, 0.99432f, -0.04144f, 0.06379f, 0.07008f, 0.04844f, 0.99636f, -0.08962f},
    {0.67157f, 0.71873f, -0.18004f, -0.55999f, -0.73761f, 0.62551f, -0.25433f, 0.85907f, -0.07018f, 0.30361f, 0.95021f, -0.27454f},
    {0.98580f, 0.14434f, -0.08575f, -0.13983f, -0.14792f, 0.98831f, -0.03692f, 0.09596f, 0.07942f, 0.04908f, 0.99563f, -0.09533f},
    {-0.70749f, -0.43026f, -0.56066f, 1.50920f, -0.23909f, -0.60084f, 0.76278f, 1.60051f, -0.66504f, 0.67371f, 0.32221f, -0.17331f},
    {-0.09634f, 0.69274f, -0.71473f, 0.02899f, -0.99531f, -0.06076f, 0.07526f, 1.65873f, 0.00870f, 0.71863f, 0.69534f, -0.70146f},
    {0.64943f, -0.49049f, -0.58108f, 0.83145f, 0.21055f, 0.85028f, -0.48238f, 0.16458f, 0.73069f, 0.19093f, 0.65547f, -0.50044f},
    {0.90710f, 0.03747f, -0.41925f, 0.07889f, -0.11211f, 0.98155f, -0.15485f, 0.10018f, 0.40572f, 0.18746f, 0.89457f, -0.39226f},
    {-0.41422f, 0.34171f, -0.84359f, 0.61114f, -0.87352f, -0.40963f, 0.26299f, 1.90685f, -0.25570f, 0.84584f, 0.46816f, -0.63085f},
    {-0.58674f, 0.05605f, -0.80784f, 0.99525f, -0.70126f, -0.53403f, 0.47228f, 1.89636f, -0.40495f, 0.84360f, 0.35263f, -0.52486f},
    {-0.56094f, 0.12266f, -0.81871f, 0.92450f, -0.70984f, -0.58015f, 0.39944f, 1.95852f, -0.42598f, 0.80523f, 0.41249f, -0.47908f},
    {-0.68550f, -0.56093f, -0.46418f, 1.60867f, -0.07619f, -0.57877f, 0.81193f, 1.46859f, -0.72407f, 0.59194f, 0.35401f, -0.06570f},
};
