// Fitted by tools\magfit.cpp: y 0.035, slide 0.418, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 50.0; thumb 50.0 50.0 50.0; index 6.9 0.7 1.1; middle 0.4 -0.9 0.6; ring 19.3 34.3 50.0; little 38.9 50.0 50.0.
// Fitted again on 2026-12-16 against the whole gun over the handle's whole pull, not only the handle: the little finger's knuckle and the palm's
// edge had run 10 to 11 mm into the receiver's side over the pull. The same hold: the palm down from the gun's right, the index and the middle
// finger hooked over the handle from its front, the ring and the little finger folded, the thumb free. The hand is 17 mm further out from the gun
// and 4 lower, turned 17 degrees; the middle finger opened 24, 18 and 30 degrees at its three joints, so it lies round the handle and not folded
// through it, the ring and the little finger opened 22 to 28 and 7 degrees at their knuckles so they stand beside the receiver. Measured on the
// drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's surface inside the closed
// hand), with the Marines' glove and with Dima's hand, every mm of the 145 mm pull, the gun's other bones and its box on it: nothing more than 1.2
// mm into anything (the glove's softness is 1.5), the fingers not into each other. Only the left hand has this hold: the right has its own
// (pkp_lever_right.h).
// The ring and the little finger opened on 2026-12-16, which hold nothing here: bent as they were, they lay up to 5.2 and 2.3 mm inside the palm, and on
// Dima's hand, whose gloves end at the fingers' middles, a jagged edge of skin was all there was to see of them (filmed in Comrades that day). Opened by the
// least that clears the palm in both gloves (knuckle, middle, last joint: the ring 1.5, 8.5, 3.5 degrees; the little finger 3, 11.5, 13.5 degrees): what is
// left in his own glove is 2.5 mm of skin by its hem. The rest of the hand as it was; in the gun, every mm of the pull, 1.18 mm at the most.
// tools/foldtest.cpp F1 holds it so.
inline constexpr float kPkpLeverOverHold[12] = {0.78961f, 0.59225f, 0.16048f, 0.50926f, -0.54022f, 0.79501f, -0.27589f, 1.14404f, -0.29098f, 0.13115f, 0.94770f, -0.21551f};
inline constexpr float kPkpLeverOverFingers[handpose::kBones][12] = {
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.98798f, -0.15090f, 0.03330f, 0.16810f, 0.13581f, 0.74508f, -0.65301f, 0.37503f, 0.07373f, 0.64968f, 0.75662f, -0.69166f},
    {-0.00600f, -0.04276f, -0.99908f, 0.81416f, -0.78058f, -0.62426f, 0.03142f, 2.13982f, -0.62502f, 0.78006f, -0.02962f, -0.26141f},
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.97751f, -0.19286f, 0.08520f, 0.20208f, 0.17928f, 0.97298f, 0.14549f, -0.10509f, -0.11096f, -0.12696f, 0.98568f, 0.20334f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.99616f, -0.07982f, 0.03581f, 0.08062f, 0.07752f, 0.99509f, 0.06170f, -0.05192f, -0.04056f, -0.05871f, 0.99745f, 0.08690f},
    {-0.20475f, -0.60258f, -0.77134f, 1.47457f, -0.33202f, -0.69856f, 0.63385f, 1.79502f, -0.92079f, 0.38588f, -0.05705f, 0.36062f},
    {0.58559f, 0.49348f, -0.64309f, -0.15940f, -0.80786f, 0.42067f, -0.41280f, 1.16645f, 0.06684f, 0.76125f, 0.64500f, -0.78015f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.51483f, 0.39397f, -0.76141f, 0.00010f, -0.85662f, 0.20124f, -0.47508f, 1.43300f, -0.03393f, 0.89681f, 0.44110f, -0.83345f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {-0.26410f, -0.07195f, -0.96181f, 1.05777f, -0.65148f, -0.72204f, 0.23290f, 2.11940f, -0.71120f, 0.68811f, 0.14382f, -0.08589f},
    {0.14846f, 0.17206f, -0.97383f, 0.49309f, -0.90077f, -0.38287f, -0.20497f, 2.01441f, -0.40810f, 0.90765f, 0.09816f, -0.55236f},
    {0.99525f, -0.08673f, 0.04415f, 0.09130f, 0.09569f, 0.95486f, -0.28122f, 0.06573f, -0.01777f, 0.28409f, 0.95863f, -0.29972f},
    {0.99710f, -0.05023f, 0.05719f, 0.04667f, 0.05247f, 0.99789f, -0.03826f, -0.01590f, -0.05514f, 0.04113f, 0.99763f, -0.01868f},
    {0.47952f, 0.57999f, -0.65853f, -0.14518f, -0.87692f, 0.28873f, -0.38424f, 1.35847f, -0.03272f, 0.76172f, 0.64708f, -0.69795f},
    {-0.07164f, 0.03542f, -0.99680f, 0.79109f, -0.86092f, -0.50682f, 0.04389f, 2.06229f, -0.50365f, 0.86132f, 0.06680f, -0.41288f},
    {0.79887f, 0.46192f, -0.38528f, -0.26430f, -0.59378f, 0.70791f, -0.38245f, 0.75909f, 0.09608f, 0.53431f, 0.83982f, -0.57722f},
    {0.28518f, 0.47906f, -0.83017f, 0.14320f, -0.94381f, -0.01053f, -0.33029f, 1.70074f, -0.16697f, 0.87773f, 0.44915f, -0.67287f},
};
