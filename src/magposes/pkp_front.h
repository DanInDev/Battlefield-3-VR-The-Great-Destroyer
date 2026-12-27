// The player's left hand on the PKP's handguard, fitted clear of it on 2026-12-16 (the right is its mirror about the gun's middle), drawn where the game's
// own hand rests there with weapon.txt "fronthold" on (fronthold.h). The game's own has the Marines' left hand's middle's last part 13.0 mm in the gun,
// which the flat game never shows. The 870's fitted hand (r870_front.h) put under it and the fingers wrapped anew round it; its ring finger opened by a
// few degrees, for its middle part went 6 mm into the hem of Dima's cut-off glove: its middle 37 mm from where the game's palm is, the hand turned 23
// degrees from the game's.
// Measured by the skins themselves against the gun's own triangles, both ways, each hand in its own skin, the deepest in mm (the glove's give is 1.5): the
// Marines' left 1.11 (the middle's last part), Dima's left 1.18 (the middle's first part), the Marines' right 1.17 (the thumb's first part), Dima's right
// 1.09 (the thumb's middle part).
// hold: the gun's frame in the left glove's bind space. Fingers: each left glove bone (0-22), bind space -> glove space.
inline constexpr float kPkpFrontHold[12] = {-0.78100f, -0.54730f, 0.30084f, 0.29840f, 0.60715f, -0.77824f, 0.16037f, 0.95390f, 0.14636f, 0.30791f, 0.94010f, -0.45124f};
inline constexpr float kPkpFrontFingers[handpose::kBones][12] = {
    {0.84951f, -0.14336f, -0.50773f, 0.31889f, -0.11235f, 0.89114f, -0.43960f, 0.24989f, 0.51548f, 0.43049f, 0.74092f, -0.70296f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.89477f, -0.40745f, -0.18267f, 0.55549f, 0.26818f, 0.81746f, -0.50974f, 0.18985f, 0.35702f, 0.40711f, 0.84071f, -0.58231f},
    {-0.13711f, 0.81129f, -0.56834f, -0.11394f, -0.93746f, -0.29161f, -0.19010f, 1.92460f, -0.31997f, 0.50672f, 0.80053f, -0.31554f},
    {0.52974f, -0.58593f, -0.61324f, 0.99448f, 0.02996f, 0.73549f, -0.67687f, 0.39002f, 0.84763f, 0.34019f, 0.40717f, -0.71715f},
    {0.07100f, -0.87235f, -0.48369f, 1.52805f, 0.02450f, 0.48630f, -0.87345f, 0.70362f, 0.99717f, 0.05017f, 0.05590f, -0.41181f},
    {0.99919f, -0.00799f, -0.03952f, 0.01606f, 0.00975f, 0.99895f, 0.04471f, -0.01140f, 0.03912f, -0.04506f, 0.99822f, 0.03072f},
    {0.97330f, 0.11845f, 0.19663f, -0.16273f, -0.10809f, 0.99216f, -0.06264f, 0.08291f, -0.20250f, 0.03971f, 0.97848f, 0.07662f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.98827f, -0.05262f, 0.14337f, 0.02855f, 0.04426f, 0.99716f, 0.06097f, -0.03501f, -0.14618f, -0.05391f, 0.98779f, 0.14053f},
    {-0.05810f, 0.71230f, -0.69946f, 0.00868f, -0.99812f, -0.02790f, 0.05451f, 1.63049f, 0.01932f, 0.70131f, 0.71258f, -0.68695f},
    {0.85531f, 0.51002f, 0.09119f, -0.50020f, -0.47741f, 0.84422f, -0.24367f, 0.48033f, -0.20126f, 0.16487f, 0.96556f, -0.05394f},
    {0.98396f, 0.11963f, -0.13234f, -0.10353f, -0.12382f, 0.99202f, -0.02386f, 0.07671f, 0.12843f, 0.03986f, 0.99092f, -0.10927f},
    {0.47986f, 0.86235f, -0.16147f, -0.61393f, -0.77752f, 0.33274f, -0.53362f, 1.24848f, -0.40644f, 0.38161f, 0.83017f, -0.14036f},
    {0.96692f, 0.18478f, -0.17586f, -0.16073f, -0.18738f, 0.98229f, 0.00189f, 0.11711f, 0.17309f, 0.03113f, 0.98441f, -0.12243f},
    {0.28713f, 0.62645f, -0.72463f, -0.06064f, -0.94788f, 0.29494f, -0.12060f, 1.31790f, 0.13818f, 0.72150f, 0.67849f, -0.75770f},
    {-0.20351f, 0.78271f, -0.58818f, -0.04126f, -0.93755f, -0.32888f, -0.11328f, 1.94592f, -0.28211f, 0.52840f, 0.80075f, -0.36055f},
    {0.89341f, -0.44898f, -0.01536f, 0.55739f, 0.44324f, 0.88652f, -0.13281f, -0.06978f, 0.07325f, 0.11185f, 0.99102f, -0.16124f},
    {0.89857f, -0.43445f, -0.06182f, 0.54891f, 0.40481f, 0.87503f, -0.26542f, -0.00867f, 0.16940f, 0.21347f, 0.96215f, -0.31533f},
    {0.57754f, 0.54342f, -0.60922f, -0.17199f, -0.77101f, 0.60837f, -0.18825f, 0.90421f, 0.26834f, 0.57844f, 0.77033f, -0.70672f},
    {-0.21894f, 0.62198f, -0.75179f, 0.21134f, -0.97565f, -0.15011f, 0.15994f, 1.71588f, -0.01338f, 0.76850f, 0.63970f, -0.71791f},
    {0.00699f, 0.63310f, -0.77404f, 0.10223f, -0.99983f, 0.01772f, 0.00545f, 1.60695f, 0.01716f, 0.77387f, 0.63311f, -0.73504f},
    {-0.00801f, 0.65471f, -0.75584f, 0.08276f, -0.99910f, -0.03662f, -0.02114f, 1.67242f, -0.04153f, 0.75500f, 0.65441f, -0.68809f},
};
