// Fitted by tools\magfit.cpp: y -0.086, slide 0.556, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 3.0; thumb 0.5 -0.8 -1.0; index 1.5 -0.1 0.2; middle 0.4 0.6 -1.0; ring 1.1 0.3 -0.5; little 9.0 3.2 1.3.
// Fitted again on 2026-12-16: the four fingers and the thumb had gone 29 to 34 mm through the box's closed left end wall (a cross-section shows the
// wall whole there: no opening for a hand), the thumb 10 mm into the middle finger inside it. Now the palm lies on that end, over the latch, the
// four fingers along the box's front, the thumb over its rounded upper edge: the box's end in the hand, as the game's own left hand has it. The hand
// is turned 19 degrees and its middle is at (172.6, -84.4, 557.1) mm now, 4 mm from where it was (pkprows.h's grab is the fitted hand's middle).
// Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside
// the closed hand), with the Marines' glove and with Dima's hand, the whole way off and on, the bones of the gun's underside and the sights on it:
// nothing more than 1.1 mm into anything (the glove's softness is 1.5). Only the left hand has this hold: the right hand takes the box further along
// it, where the hand is.
inline constexpr float kPkpHold[12] = {0.71669f, -0.16530f, 0.67752f, 0.02122f, 0.68069f, 0.37715f, -0.62802f, 1.36175f, -0.15171f, 0.91128f, 0.38282f, 0.09901f};
inline constexpr float kPkpFingers[handpose::kBones][12] = {
    {0.96692f, -0.17275f, -0.18767f, 0.24055f, 0.07831f, 0.90127f, -0.42613f, 0.13932f, 0.24276f, 0.39734f, 0.88498f, -0.55023f},
    {1.00000f, -0.00000f, -0.00000f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.91652f, -0.39931f, -0.02323f, 0.50404f, 0.33239f, 0.79266f, -0.51110f, 0.21043f, 0.22249f, 0.46071f, 0.85921f, -0.57979f},
    {0.37223f, 0.45402f, -0.80952f, 0.04561f, -0.92436f, 0.10266f, -0.36747f, 1.54728f, -0.08374f, 0.88506f, 0.45789f, -0.77347f},
    {0.80453f, -0.49875f, -0.32245f, 0.71018f, 0.19360f, 0.73352f, -0.65151f, 0.30488f, 0.56147f, 0.46174f, 0.68670f, -0.75268f},
    {0.80453f, -0.49875f, -0.32245f, 0.71018f, 0.19360f, 0.73352f, -0.65151f, 0.30488f, 0.56147f, 0.46174f, 0.68670f, -0.75268f},
    {0.99966f, 0.02310f, 0.01160f, -0.02770f, -0.02237f, 0.99798f, -0.05944f, 0.02375f, -0.01295f, 0.05917f, 0.99816f, -0.05934f},
    {0.87557f, 0.38219f, -0.29548f, -0.27617f, -0.47139f, 0.80969f, -0.34956f, 0.55289f, 0.10565f, 0.44535f, 0.88910f, -0.51701f},
    {0.99885f, 0.01254f, 0.04620f, -0.02166f, -0.00799f, 0.99520f, -0.09748f, 0.02652f, -0.04720f, 0.09700f, 0.99416f, -0.08401f},
    {0.95733f, 0.25333f, -0.13902f, -0.21993f, -0.27870f, 0.93656f, -0.21255f, 0.27332f, 0.07636f, 0.24224f, 0.96721f, -0.29864f},
    {0.30756f, 0.41100f, -0.85819f, 0.15528f, -0.94511f, 0.02746f, -0.32558f, 1.63452f, -0.11024f, 0.91122f, 0.39689f, -0.75955f},
    {0.79671f, 0.43329f, -0.42134f, -0.26112f, -0.58783f, 0.71755f, -0.37361f, 0.71490f, 0.14044f, 0.54533f, 0.82638f, -0.62829f},
    {0.99870f, 0.03382f, -0.03801f, -0.03090f, -0.03375f, 0.99943f, 0.00262f, 0.01767f, 0.03808f, -0.00133f, 0.99927f, -0.01803f},
    {0.81335f, 0.42542f, -0.39681f, -0.27330f, -0.56733f, 0.73104f, -0.37911f, 0.68290f, 0.12880f, 0.53348f, 0.83596f, -0.61277f},
    {0.99640f, 0.03712f, -0.07622f, -0.02751f, -0.03208f, 0.99728f, 0.06630f, 0.00933f, 0.07847f, -0.06362f, 0.99488f, 0.03072f},
    {0.22978f, 0.51417f, -0.82633f, 0.10349f, -0.94975f, -0.06698f, -0.30577f, 1.74134f, -0.21257f, 0.85507f, 0.47294f, -0.64901f},
    {0.50458f, 0.49123f, -0.70999f, -0.09459f, -0.86336f, 0.29085f, -0.41233f, 1.32555f, 0.00394f, 0.82103f, 0.57087f, -0.78490f},
    {0.87991f, -0.46542f, 0.09573f, 0.56279f, 0.47146f, 0.88023f, -0.05393f, -0.07350f, -0.05916f, 0.09260f, 0.99394f, -0.07579f},
    {0.83041f, -0.53597f, 0.15213f, 0.65323f, 0.47885f, 0.82616f, 0.29691f, -0.09583f, -0.28482f, -0.17371f, 0.94270f, 0.34419f},
    {0.54563f, 0.57936f, -0.60550f, -0.21023f, -0.83791f, 0.36539f, -0.40546f, 1.24901f, -0.01367f, 0.72859f, 0.68482f, -0.69051f},
    {0.43450f, 0.46522f, -0.77122f, 0.00113f, -0.90049f, 0.20703f, -0.38244f, 1.43620f, -0.01826f, 0.86064f, 0.50888f, -0.79055f},
    {0.45289f, 0.52205f, -0.72274f, -0.06860f, -0.88908f, 0.20404f, -0.40975f, 1.45000f, -0.06646f, 0.82815f, 0.55655f, -0.73562f},
    {0.28743f, 0.46668f, -0.83641f, 0.11803f, -0.94015f, -0.02947f, -0.33951f, 1.70441f, -0.18310f, 0.88393f, 0.43028f, -0.69028f},
};
