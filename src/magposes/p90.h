// Fitted by tools\magfit.cpp: y 0.103, slide 0.303, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 18.5; thumb 33.1 23.5 -0.8; index 34.3 22.1 1.4; middle 32.3 20.8 0.3; ring 27.6 22.0 -0.0; little 19.6 18.3 0.7.
// Fitted again on 2026-12-16 against the whole gun over the magazine's whole recorded way off and on, not only the magazine in its seat. There the
// thumb went 14 mm into the stock behind it, and as it swings up and back over the stock the ring finger, the middle finger and the thumb went 16 to
// 19 mm into that, the palm 12. Now the hand is 22 mm higher and 20 further forward, turned 25 degrees: it takes the magazine by its two upper edges
// from above, the thumb on the left one near its rear end, the four fingers along the right one, the palm over it. (Laid on it, as the game's own
// palm is, the fingers reach below the stock's top at the end of the way off and sweep through it: nothing with the palm down came clean.) From the
// gun's left, over the top: the game's own way. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and
// the other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's hand, the left and the mirrored right, the
// whole recorded way off and on, the gun's own two sights, the EoTech and the RX01 on it: nothing more than 1.2 mm into anything (the glove's
// softness is 1.5), the fingers not into each other.
inline constexpr float kP90Hold[12] = {-0.48783f, 0.56292f, 0.66720f, 0.29491f, 0.67091f, 0.73075f, -0.12599f, 1.03671f, -0.55848f, 0.38617f, -0.73415f, 0.40972f};
inline constexpr float kP90Fingers[handpose::kBones][12] = {
    {0.97053f, -0.21888f, -0.10081f, 0.27646f, 0.23214f, 0.96146f, 0.14730f, -0.09862f, 0.06469f, -0.16636f, 0.98394f, 0.15608f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f},
    {0.73324f, -0.21975f, -0.64349f, 0.53321f, -0.43304f, 0.57870f, -0.69107f, 0.84539f, 0.52425f, 0.78537f, 0.32917f, -0.94782f},
    {0.39176f, 0.46418f, -0.79440f, 0.03366f, -0.91813f, 0.14121f, -0.37026f, 1.50754f, -0.05969f, 0.87441f, 0.48150f, -0.77091f},
    {0.98939f, -0.13662f, -0.04932f, 0.16641f, 0.14417f, 0.96506f, 0.21879f, -0.06941f, 0.01771f, -0.22358f, 0.97452f, 0.24560f},
    {0.92507f, -0.34230f, -0.16455f, 0.44814f, 0.35180f, 0.93554f, 0.03165f, -0.11194f, 0.14311f, -0.08717f, 0.98586f, 0.02710f},
    {0.99222f, 0.02931f, 0.12095f, -0.04937f, -0.01363f, 0.99161f, -0.12850f, 0.03810f, -0.12371f, 0.12585f, 0.98430f, -0.07493f},
    {0.90811f, 0.34324f, -0.23981f, -0.26519f, -0.39646f, 0.88911f, -0.22870f, 0.39592f, 0.13472f, 0.30277f, 0.94350f, -0.39099f},
    {0.99816f, 0.01723f, 0.05804f, -0.02865f, -0.01320f, 0.99753f, -0.06900f, 0.02155f, -0.05908f, 0.06811f, 0.99593f, -0.04586f},
    {0.85077f, 0.43035f, -0.30164f, -0.31575f, -0.50749f, 0.82190f, -0.25872f, 0.53412f, 0.13658f, 0.37319f, 0.91765f, -0.46233f},
    {0.13993f, 0.29510f, -0.94516f, 0.41516f, -0.96349f, -0.17943f, -0.19868f, 1.83416f, -0.22822f, 0.93847f, 0.25922f, -0.66785f},
    {0.96782f, 0.20993f, -0.13880f, -0.17786f, -0.22979f, 0.96206f, -0.14714f, 0.20176f, 0.10265f, 0.17430f, 0.97933f, -0.24081f},
    {0.99580f, 0.08089f, 0.04289f, -0.09520f, -0.07550f, 0.99049f, -0.11499f, 0.06848f, -0.05179f, 0.11127f, 0.99244f, -0.09622f},
    {0.95442f, 0.24470f, -0.17088f, -0.20329f, -0.27855f, 0.93592f, -0.21552f, 0.26814f, 0.10720f, 0.25330f, 0.96143f, -0.32464f},
    {0.97277f, 0.23080f, -0.02104f, -0.23946f, -0.23137f, 0.96195f, -0.14534f, 0.18589f, -0.01330f, 0.14625f, 0.98916f, -0.15413f},
    {0.35589f, 0.55981f, -0.74830f, -0.05329f, -0.93345f, 0.17451f, -0.31340f, 1.47788f, -0.04485f, 0.81004f, 0.58466f, -0.73447f},
    {0.61821f, 0.49790f, -0.60821f, -0.17872f, -0.78267f, 0.46122f, -0.41797f, 1.10509f, 0.07241f, 0.73442f, 0.67482f, -0.74816f},
    {0.97531f, -0.00019f, -0.22082f, 0.06396f, -0.06488f, 0.95562f, -0.28735f, 0.14775f, 0.21107f, 0.29458f, 0.93202f, -0.41776f},
    {0.99839f, -0.02122f, 0.05276f, 0.01443f, 0.01904f, 0.99896f, 0.04143f, -0.01605f, -0.05357f, -0.04036f, 0.99775f, 0.07171f},
    {0.43217f, 0.57497f, -0.69471f, -0.12852f, -0.90179f, 0.27603f, -0.33254f, 1.35796f, 0.00056f, 0.77021f, 0.63780f, -0.73374f},
    {0.48635f, 0.48182f, -0.72892f, -0.04032f, -0.87285f, 0.30612f, -0.38003f, 1.32283f, 0.04003f, 0.82106f, 0.56943f, -0.78529f},
    {0.43239f, 0.52545f, -0.73276f, -0.05462f, -0.90169f, 0.25480f, -0.34935f, 1.38962f, 0.00314f, 0.81177f, 0.58396f, -0.75938f},
    {0.23377f, 0.44709f, -0.86340f, 0.18023f, -0.96291f, -0.01659f, -0.26931f, 1.68685f, -0.13472f, 0.89433f, 0.42663f, -0.72093f},
};
