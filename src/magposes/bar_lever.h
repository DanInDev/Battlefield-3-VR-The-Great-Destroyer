// The plain hook: a hand on a side lever's bar, two ways, for a hand the gun's own reload never has on its lever (the right on every lever off the gun's
// middle: src/sidelever.h puts it on each gun's bar, from below turned half round about the gun's length). Fitted on 2026-12-16 on a plain bar standing
// 44 mm straight out of a plain wall (the gun's side, x = 0), the bar's middle at y = 0 and its front face at z = 0.
// Before: a fist closed as tight as the glove goes (curl 0.88) with the real hand's wrist, put on the knob by a point of the glove that lies inside its
// own middle finger (5.1 mm in the Marines' glove, 3.9 in Dima's; no hollow in that fist is wider than 2.5 mm from its middle), so the knob was always
// in its fingers, and the gun's collision then pushed the whole fist off the gun: its middle 19 to 102 mm from the knob (sixteen guns, sixty natural
// wrists and ways in each, the middle one; the worst tenth to 166), hovering, as filmed in Comrades that morning.
// kBarIndex*: the index next to the gun (a hand on its own side of it over the top, the other side's from below): the index and the middle over the bar
// and down its front, the thumb along under the palm, the ring and the little finger closed, the forearm straight back. Started from the MP7's. Into the
// bar or the wall 0.63 mm at the most, the Marines' gloves and Dima's, skin against skin both ways (the right gloves themselves, on its mirror image:
// 1.33); the pads on the bar's front face.
// Fitted by tools\magfit.cpp: y 0.016, slide -0.085, tilt 0, yaw 0. Each part's gap to the bar in mm: palm 50.0; thumb 50.0 46.4 27.2; index 6.2 2.7 0.8; middle 2.6 -0.1 -0.2; ring 2.6 1.6 15.1; little 19.2 18.7 33.5.
inline constexpr float kBarIndexHold[12] = {0.60283f, 0.64779f, 0.46578f, 0.53727f, -0.22133f, 0.69664f, -0.68242f, 1.03920f, -0.76655f, 0.30830f, 0.56334f, 0.28715f};
inline constexpr float kBarIndexFingers[handpose::kBones][12] = {
    {0.97117f, 0.12801f, -0.20108f, -0.09641f, 0.04002f, 0.74404f, 0.66693f, 0.15917f, 0.23498f, -0.65575f, 0.71747f, 0.66063f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.78666f, -0.36228f, 0.49991f, 0.38066f, 0.60738f, 0.30902f, -0.73184f, 0.61564f, 0.11065f, 0.87935f, 0.46313f, -0.90942f},
    {-0.48253f, -0.45961f, -0.74560f, 1.48169f, -0.44991f, -0.60031f, 0.66122f, 1.76171f, -0.75149f, 0.65451f, 0.08289f, -0.05264f},
    {0.84797f, 0.49453f, 0.19076f, -0.50743f, -0.43209f, 0.43650f, 0.78915f, 0.72432f, 0.30699f, -0.75160f, 0.58382f, 0.75288f},
    {0.90002f, 0.42557f, 0.09406f, -0.44114f, -0.33107f, 0.52718f, 0.78261f, 0.57231f, 0.28347f, -0.73550f, 0.61537f, 0.74175f},
    {0.99626f, 0.07854f, -0.03595f, -0.07999f, -0.08158f, 0.99234f, -0.09280f, 0.06606f, 0.02839f, 0.09538f, 0.99503f, -0.12056f},
    {0.94444f, -0.19644f, 0.26351f, 0.17765f, 0.17413f, 0.97902f, 0.10578f, -0.10793f, -0.27876f, -0.05402f, 0.95884f, 0.22049f},
    {0.99948f, 0.03213f, -0.00362f, -0.03523f, -0.03229f, 0.99773f, -0.05911f, 0.02927f, 0.00171f, 0.05920f, 0.99824f, -0.06707f},
    {0.99661f, -0.07598f, -0.03141f, 0.09153f, 0.07430f, 0.99590f, -0.05157f, -0.02757f, 0.03520f, 0.04906f, 0.99817f, -0.07394f},
    {-0.47422f, -0.10920f, -0.87360f, 1.16969f, -0.71156f, -0.53680f, 0.45336f, 1.87475f, -0.51846f, 0.83661f, 0.17686f, -0.37297f},
    {0.98310f, 0.17465f, -0.05488f, -0.17412f, -0.18240f, 0.95997f, -0.21258f, 0.18170f, 0.01555f, 0.21900f, 0.97560f, -0.24141f},
    {0.99234f, 0.11412f, -0.04717f, -0.11574f, -0.11771f, 0.98967f, -0.08187f, 0.08575f, 0.03734f, 0.08679f, 0.99553f, -0.11540f},
    {0.96968f, 0.18543f, -0.15912f, -0.16080f, -0.22455f, 0.93306f, -0.28103f, 0.24370f, 0.09636f, 0.30824f, 0.94641f, -0.37455f},
    {0.98477f, 0.15820f, -0.07212f, -0.15686f, -0.16245f, 0.98504f, -0.05745f, 0.11041f, 0.06196f, 0.06829f, 0.99574f, -0.10763f},
    {0.29701f, 0.52888f, -0.79502f, 0.07175f, -0.95487f, 0.16402f, -0.24763f, 1.48925f, -0.00056f, 0.83270f, 0.55373f, -0.75156f},
    {0.10936f, 0.37709f, -0.91969f, 0.30218f, -0.99019f, -0.03964f, -0.13399f, 1.67902f, -0.08698f, 0.92532f, 0.36906f, -0.79164f},
    {0.89549f, -0.42897f, 0.11863f, 0.50283f, 0.41627f, 0.71290f, -0.56436f, 0.22044f, 0.15753f, 0.55476f, 0.81696f, -0.67040f},
    {0.98681f, 0.16111f, -0.01532f, -0.17334f, -0.13892f, 0.79476f, -0.59081f, 0.40213f, -0.08301f, 0.58515f, 0.80666f, -0.58607f},
    {0.98586f, 0.10925f, -0.12704f, -0.07413f, -0.13269f, 0.97203f, -0.19378f, 0.15259f, 0.10232f, 0.20789f, 0.97278f, -0.27418f},
    {0.19660f, 0.51348f, -0.83527f, 0.11702f, -0.98045f, 0.09578f, -0.17189f, 1.54353f, -0.00825f, 0.85274f, 0.52227f, -0.78300f},
    {0.76556f, 0.53967f, -0.35023f, -0.33697f, -0.63071f, 0.73698f, -0.24304f, 0.70114f, 0.12695f, 0.40695f, 0.90459f, -0.48540f},
    {0.09916f, 0.58745f, -0.80316f, 0.13238f, -0.99474f, 0.07932f, -0.06479f, 1.54900f, 0.02565f, 0.80537f, 0.59222f, -0.75240f},
};
// kBarLittle*: the little finger next to the gun (the other side's hand over the top, its own side's from below): the ring and the little finger over the
// bar and down its front, the middle and the index by them, the thumb along the index, the forearm back and up (over the gun; back and down from below).
// Started from the game's own left hand on the AK-74M's bolt handle (ak74_lever.h). Into the bar or the wall 0.40 mm at the most, both gloves (the right
// ones, on its mirror image: 0.97). Its index and middle hold nothing here: opened that evening by up to 4.5 degrees (tools/foldtest.cpp's rule), their
// tips having been 4.4 and 3.5 mm in Dima's own palm and the index 4.3 (his) and 4.7 mm (the Marines') in the thumb; the rest of the table as it was, and
// on each of the eight guns that has it nothing deeper than before. Its thumb laid along the index finger the same evening, as a closed hand's: it stood
// out to the side, and straight up in the hand from below, holding nothing. Measured again on the nine guns that have it, every sight they can carry on
// them: 0.41 to 0.99 mm at the most (the gaps below are from before both).
// Fitted by tools\magfit.cpp: y 0.037, slide 0.008, tilt 0, yaw 0. Each part's gap to the bar in mm: palm 9.3; thumb 10.4 27.5 37.8; index 28.1 32.2 32.9; middle 12.4 14.3 11.6; ring 3.4 0.7 0.5; little 5.2 1.9 3.0.
inline constexpr float kBarLittleHold[12] = {0.34876f, 0.45508f, 0.81932f, 0.53284f, -0.61032f, 0.77371f, -0.16995f, 1.03628f, -0.71125f, -0.44077f, 0.54757f, 0.17921f};
inline constexpr float kBarLittleFingers[handpose::kBones][12] = {
    {0.79329f, -0.50289f, -0.34321f, 0.72387f, 0.38943f, 0.85242f, -0.34890f, 0.02334f, 0.46802f, 0.14312f, 0.87205f, -0.37792f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.81217f, 0.12515f, 0.56984f, -0.19137f, 0.40100f, 0.58967f, -0.70106f, 0.44162f, -0.42377f, 0.79789f, 0.42872f, -0.52121f},
    {-0.55589f, 0.05570f, -0.82938f, 0.98135f, -0.73480f, -0.49941f, 0.45897f, 1.87734f, -0.38864f, 0.86457f, 0.31856f, -0.54675f},
    {0.59630f, -0.71704f, -0.36094f, 1.06692f, 0.47748f, 0.67824f, -0.55857f, 0.20740f, 0.64532f, 0.16073f, 0.74681f, -0.46775f},
    {-0.16564f, -0.98597f, 0.02058f, 1.69465f, 0.24115f, -0.06073f, -0.96858f, 1.22160f, 0.95625f, -0.15548f, 0.24783f, -0.19144f},
    {0.99726f, 0.05177f, -0.05280f, -0.04767f, -0.05398f, 0.99768f, -0.04146f, 0.03723f, 0.05053f, 0.04419f, 0.99774f, -0.07503f},
    {0.52887f, 0.70208f, -0.47684f, -0.39960f, -0.84843f, 0.42325f, -0.31786f, 1.16268f, -0.02133f, 0.57268f, 0.81950f, -0.56856f},
    {0.99806f, 0.02535f, -0.05679f, -0.01757f, -0.02620f, 0.99955f, -0.01428f, 0.01626f, 0.05640f, 0.01574f, 0.99828f, -0.04600f},
    {0.52922f, 0.70918f, -0.46581f, -0.41538f, -0.84722f, 0.47166f, -0.24445f, 1.09150f, 0.04634f, 0.52401f, 0.85044f, -0.56151f},
    {-0.69659f, -0.28221f, -0.65964f, 1.38013f, -0.44007f, -0.55808f, 0.70348f, 1.69839f, -0.56666f, 0.78032f, 0.26456f, -0.33375f},
    {0.43027f, 0.68672f, -0.58589f, -0.30369f, -0.90266f, 0.32119f, -0.28644f, 1.29158f, -0.00851f, 0.65211f, 0.75807f, -0.64472f},
    {0.99271f, 0.09473f, -0.07453f, -0.08979f, -0.09799f, 0.99432f, -0.04147f, 0.06375f, 0.07018f, 0.04847f, 0.99636f, -0.08970f},
    {0.56900f, 0.67254f, -0.47321f, -0.39556f, -0.82230f, 0.45969f, -0.33542f, 1.10044f, -0.00805f, 0.57997f, 0.81460f, -0.57959f},
    {0.98587f, 0.14406f, -0.08545f, -0.13960f, -0.14762f, 0.98835f, -0.03693f, 0.09576f, 0.07914f, 0.04902f, 0.99566f, -0.09512f},
    {-0.68246f, -0.57370f, -0.45292f, 1.61195f, -0.08664f, -0.55178f, 0.82948f, 1.44571f, -0.72578f, 0.60532f, 0.32685f, -0.06909f},
    {-0.22816f, 0.43424f, -0.87142f, 0.40409f, -0.95523f, -0.27298f, 0.11407f, 1.85047f, -0.18834f, 0.85844f, 0.47708f, -0.69454f},
    {0.97895f, -0.08343f, 0.18625f, 0.05904f, 0.08057f, 0.99649f, 0.02288f, -0.04261f, -0.18750f, -0.00738f, 0.98223f, 0.10028f},
    {0.91931f, 0.38879f, 0.06085f, -0.41203f, -0.39197f, 0.91839f, 0.05406f, 0.26732f, -0.03486f, -0.07355f, 0.99669f, 0.09505f},
    {-0.47161f, 0.29277f, -0.83178f, 0.68893f, -0.84055f, -0.43439f, 0.32369f, 1.89984f, -0.26656f, 0.85182f, 0.45095f, -0.62734f},
    {-0.58628f, -0.02035f, -0.80985f, 1.08454f, -0.65918f, -0.56913f, 0.49150f, 1.89604f, -0.47091f, 0.82200f, 0.32026f, -0.44786f},
    {-0.55044f, 0.15199f, -0.82093f, 0.89162f, -0.73126f, -0.56221f, 0.38622f, 1.95262f, -0.40284f, 0.81291f, 0.42061f, -0.49898f},
    {-0.68768f, -0.56170f, -0.45998f, 1.61296f, -0.07525f, -0.57501f, 0.81468f, 1.45985f, -0.72210f, 0.59486f, 0.35315f, -0.06561f},
};
