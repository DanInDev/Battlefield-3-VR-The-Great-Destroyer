// Fitted by tools\magfit.cpp: y 0.096, slide 0.154, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 47.4; thumb 43.3 26.5 10.9; index 26.2 15.1 0.6; middle 27.5 16.1 0.4; ring 26.2 22.6 32.2; little 42.5 41.6 50.0.
// The left hand on the MP7's T handle (its bone 0, at rest), fitted on 2026-12-16: the game's own reload never draws the handle (recorded 2026-12-12,
// docs/research/street-guns.md 4.9), so there is no hand of the game's on it, and till this the hand by the reload was an unfitted fist that the gun's
// own collision pushed off the handle (seen in Comrades the same morning: the handle going back by itself, a fist 11 cm under it). The two fingers of
// the M16A4, the M4A1 and the Mk11 on their T handles (started from mk11_lever.h), fitted on this one: the index and the middle over the T from
// behind, one either side of the rear sight's hood that stands on it (|x| to 8.5 mm: a wing is free of it only from there to its end at 15.3), their
// last parts curled back down its two wings' front faces (z 0.192 to 0.194, y 0.024 to 0.038), the thumb at rest beside it, the ring and the little
// finger curled; the forearm straight back over the stock.
// Both gloves that draw it (the Marines', Dima's 9684/6759 with his fingers' 4890/16443), skin against skin, the hand in the gun and the gun in the
// hand, with the stock out and the right hand on the grip, at rest and at every 1 mm of the 60 mm: 0.45 mm in at the most. The pads on the wings at
// rest: the Marines' index 0.6 mm off its wing, their middle 0.4 mm in it, Dima's 0.4 in and 0.2 off; everything else clear. The right hand has its own,
// mp7_lever_right.h: its glove isn't this one's mesh mirrored.
// The ring and the little finger opened on 2026-12-16, which hold nothing here: bent as they were, they lay up to 5 and 8.3 mm inside the palm, and on Dima's
// hand, whose gloves end at the fingers' middles, a jagged edge of skin was all there was to see of them (filmed in Comrades that day). Opened by the least
// that clears the palm in both gloves (knuckle, middle, last joint: the ring 0, 13.5, 2 degrees; the little finger 2, 16.5, 3.5 degrees): what is left in his
// own glove is 1.8 mm of skin by its hem. The rest of the hand as it was; in the gun, every mm of the pull, 0.45 mm at the most. tools/foldtest.cpp F1 holds
// it so.
inline constexpr float kMp7LeverHold[12] = {0.57092f, 0.60231f, 0.55792f, 0.37933f, -0.38220f, 0.79641f, -0.46867f, 1.10342f, -0.72662f, 0.05433f, 0.68489f, 0.11479f};
inline constexpr float kMp7LeverFingers[handpose::kBones][12] = {
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.94883f, -0.30863f, -0.06672f, 0.37912f, 0.20383f, 0.76004f, -0.61709f, 0.30758f, 0.24117f, 0.57190f, 0.78406f, -0.70037f},
    {-0.37235f, -0.66765f, -0.64466f, 1.59772f, 0.06148f, -0.71082f, 0.70067f, 1.58638f, -0.92606f, 0.22127f, 0.30574f, 0.42763f},
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00001f, -0.00000f, -0.00000f, 1.00000f, 0.00000f, -0.00000f, -0.00001f, 0.00000f, 1.00000f, -0.00000f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.92265f, 0.38102f, -0.05962f, -0.35738f, -0.37377f, 0.84538f, -0.38162f, 0.46737f, -0.09501f, 0.37437f, 0.92240f, -0.33604f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.75662f, 0.39991f, -0.51729f, -0.17744f, -0.38600f, 0.91176f, 0.14033f, 0.26988f, 0.52775f, 0.09349f, 0.84423f, -0.34829f},
    {-0.35615f, -0.38882f, -0.84970f, 1.35984f, -0.28361f, -0.82144f, 0.49476f, 1.93091f, -0.89036f, 0.41720f, 0.18229f, 0.24600f},
    {0.57415f, 0.61369f, -0.54196f, -0.30393f, -0.79246f, 0.25016f, -0.55626f, 1.37193f, -0.20579f, 0.74885f, 0.62997f, -0.61008f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {0.54350f, 0.65719f, -0.52221f, -0.34457f, -0.79822f, 0.21214f, -0.56377f, 1.40545f, -0.25973f, 0.72324f, 0.63989f, -0.55818f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, -0.00000f, 0.00000f, -0.00000f, -0.00000f, 1.00000f, -0.00001f},
    {-0.06118f, 0.02132f, -0.99790f, 0.81866f, -0.99802f, -0.01628f, 0.06085f, 1.61950f, -0.01494f, 0.99963f, 0.02229f, -0.77185f},
    {-0.28170f, 0.07429f, -0.95662f, 0.84362f, -0.61893f, -0.77590f, 0.12200f, 2.19124f, -0.73319f, 0.62647f, 0.26459f, -0.09904f},
    {0.96402f, -0.24762f, -0.09660f, 0.31272f, 0.18636f, 0.88885f, -0.41860f, 0.12210f, 0.18951f, 0.38553f, 0.90301f, -0.50237f},
    {0.97894f, -0.17499f, -0.10504f, 0.22615f, 0.15667f, 0.97415f, -0.16274f, -0.01632f, 0.13081f, 0.14284f, 0.98106f, -0.21997f},
    {0.29510f, 0.38452f, -0.87469f, 0.19497f, -0.85052f, 0.52283f, -0.05709f, 0.99918f, 0.43536f, 0.76078f, 0.48133f, -0.91007f},
    {-0.10992f, 0.23777f, -0.96509f, 0.59262f, -0.77755f, -0.62539f, -0.06550f, 2.16526f, -0.61912f, 0.74322f, 0.25362f, -0.27212f},
    {0.41624f, 0.65979f, -0.62563f, -0.21214f, -0.88027f, 0.12006f, -0.45904f, 1.54675f, -0.22776f, 0.74178f, 0.63078f, -0.57177f},
    {-0.07826f, 0.39318f, -0.91612f, 0.43760f, -0.85709f, -0.49587f, -0.13961f, 2.08780f, -0.50918f, 0.77428f, 0.37583f, -0.36954f},
};
