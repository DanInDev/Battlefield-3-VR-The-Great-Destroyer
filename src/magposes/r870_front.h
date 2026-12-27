// The player's left hand on the 870's fore-end (its slide, mesh_12246_0's bone 2), fitted clear of it on 2026-12-16 from the game's own hand there at rest
// (build\survey\R870_rest.bin; the right is its mirror about the gun's middle), drawn in that rest's place with weapon.txt "pump870" on (r870rows.h's
// kFrontHoldFitted). As the game has it the finger ends lie in the fore-end at every place of the pump: Dima's little finger 7.1 mm in it and his thumb
// 5.5, the Marines' little finger 5.5, ring finger 5.3, middle finger 4.6 and index 3.6, and through its wall up to 2.3 in the tube behind it.
// The same grip, the palm 8.6 mm from the game's (to the gun's middle) and turned 9.5 degrees, the fingers wrapped anew round the fore-end's outside:
// no joint turned more than 25 degrees from the game's. The ring finger then opened by 3 degrees (its middle joint 4, its knuckle closed by 1): its bare
// middle part had gone 5.9 mm into the hem of Dima's cut-off glove, a jagged stub; 5.0 so (tools/foldtest.cpp F1).
// Measured by the skins themselves against the meshes' own triangles, both ways, at 11 places from home to drawn back (75.4 mm), on the Marines' gloves
// and on Dima's hands, the left and the right, each in its own skin: 1.27 mm at most (the glove's give is 1.5). Into the fore-end: Dima's left thumb 1.27
// and little finger 1.15, his right little finger 1.06, the Marines' left index 0.64, their right index 1.25. On the left glove no finger is further than
// 0.7 mm off it, on Dima's left hand 3.2 (the index); opened for a light grip 0.4 mm in it at most.
// hold: the slide's bone in the left glove's bind space, at home. Fingers: each left glove bone (0-22), bind space -> glove space.
inline constexpr float kR870FrontHold[12] = {-0.77236f, -0.57026f, 0.27977f, 0.35650f, 0.60437f, -0.79530f, 0.04741f, 1.08588f, 0.19547f, 0.20570f, 0.95890f, -0.42626f};
inline constexpr float kR870FrontFingers[handpose::kBones][12] = {
    {0.84951f, -0.14336f, -0.50773f, 0.31889f, -0.11235f, 0.89114f, -0.43960f, 0.24989f, 0.51548f, 0.43049f, 0.74092f, -0.70296f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.99462f, -0.09979f, -0.02767f, 0.12571f, 0.09474f, 0.98476f, -0.14586f, -0.00560f, 0.04180f, 0.14245f, 0.98892f, -0.17884f},
    {-0.14406f, 0.78953f, -0.59656f, -0.08678f, -0.91923f, -0.32999f, -0.21475f, 1.96460f, -0.36642f, 0.51743f, 0.77330f, -0.29730f},
    {0.52974f, -0.58593f, -0.61324f, 0.99448f, 0.02996f, 0.73549f, -0.67687f, 0.39002f, 0.84763f, 0.34019f, 0.40717f, -0.71715f},
    {0.07100f, -0.87235f, -0.48369f, 1.52805f, 0.02450f, 0.48630f, -0.87345f, 0.70362f, 0.99717f, 0.05017f, 0.05590f, -0.41181f},
    {0.99919f, -0.00799f, -0.03952f, 0.01606f, 0.00975f, 0.99895f, 0.04471f, -0.01140f, 0.03912f, -0.04506f, 0.99822f, 0.03072f},
    {0.92670f, 0.35994f, 0.10808f, -0.37848f, -0.29530f, 0.87527f, -0.38302f, 0.39077f, -0.23245f, 0.32302f, 0.91740f, -0.20046f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.98109f, 0.07817f, 0.17706f, -0.11947f, -0.05438f, 0.98930f, -0.13541f, 0.07612f, -0.18575f, 0.12322f, 0.97484f, -0.02912f},
    {-0.17502f, 0.66107f, -0.72962f, 0.13271f, -0.96308f, -0.26891f, -0.01262f, 1.87713f, -0.20455f, 0.70048f, 0.68373f, -0.55678f},
    {0.80274f, 0.59632f, 0.00173f, -0.54421f, -0.52971f, 0.71440f, -0.45720f, 0.69517f, -0.27387f, 0.36610f, 0.88936f, -0.21311f},
    {0.98396f, 0.11963f, -0.13234f, -0.10353f, -0.12382f, 0.99202f, -0.02386f, 0.07671f, 0.12843f, 0.03986f, 0.99092f, -0.10927f},
    {0.38156f, 0.87604f, -0.29488f, -0.54708f, -0.81917f, 0.17269f, -0.54694f, 1.44615f, -0.42822f, 0.45025f, 0.78352f, -0.19254f},
    {0.96692f, 0.18478f, -0.17586f, -0.16073f, -0.18738f, 0.98229f, 0.00189f, 0.11711f, 0.17309f, 0.03113f, 0.98441f, -0.12243f},
    {0.43556f, 0.67130f, -0.59969f, -0.23888f, -0.89804f, 0.36983f, -0.23824f, 1.24039f, 0.06186f, 0.64232f, 0.76394f, -0.66707f},
    {-0.32479f, 0.68724f, -0.64978f, 0.13814f, -0.87739f, -0.47545f, -0.06431f, 2.05685f, -0.35314f, 0.54923f, 0.75739f, -0.33460f},
    {0.98973f, -0.12860f, 0.06241f, 0.13580f, 0.13578f, 0.98230f, -0.12907f, -0.02699f, -0.04471f, 0.13622f, 0.98967f, -0.13042f},
    {0.99398f, -0.10663f, -0.02520f, 0.12861f, 0.09765f, 0.96645f, -0.23755f, 0.03348f, 0.04968f, 0.23366f, 0.97105f, -0.28125f},
    {0.25805f, 0.66050f, -0.70509f, -0.09549f, -0.96588f, 0.19310f, -0.17261f, 1.44605f, 0.02215f, 0.72558f, 0.68778f, -0.70989f},
    {-0.35224f, 0.53637f, -0.76696f, 0.37676f, -0.90273f, -0.41096f, 0.12719f, 1.95170f, -0.24697f, 0.73716f, 0.62897f, -0.55522f},
    {-0.16572f, 0.60776f, -0.77664f, 0.21833f, -0.95796f, -0.28623f, -0.01958f, 1.90362f, -0.23420f, 0.74075f, 0.62964f, -0.56566f},
    {0.12780f, 0.73385f, -0.66719f, -0.11609f, -0.97881f, -0.01516f, -0.20418f, 1.68594f, -0.15996f, 0.67915f, 0.71636f, -0.56964f},
};
