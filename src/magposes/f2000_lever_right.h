// Fitted by tools\magfit.cpp: y 0.091, slide 0.573, tilt 0, yaw 0. Each part's gap to the lever in mm: palm 13.1; thumb 26.2 36.7 41.6; index 50.0 50.0 50.0; middle 36.0 35.1 34.4; ring 14.4 10.4 8.8; little 2.1 1.9 1.2.
// The right hand on the F2000's handle over the top (src/f2000rows.h's kMag.rightLever): across over the gun to its left side, the little finger, the one by the
// gun, hooked down round the handle's front, the others outside it. The plain hook (bar_lever.h's kBarLittle) there went 4.2 mm into the IRNV, its index and
// middle 3 to 4 mm into their own palm: those two opened, the hand fitted again on 2026-12-16 with the right glove itself, the sights on it.
// As every right hand's table here: the left hand that is its mirror image, on the gun mirrored across its middle (handmag.cpp's LeverHoldFor mirrors it
// back). The Marines' right glove and Dima's, the hand in the gun and the gun in the hand, every 4 mm of the 142, bare and with what the campaign puts on this
// gun (its own sight, the EoTech, the RX01, the ACOG, the IRNV, the light) and the laser: 1.08 mm in at the most. (Of the sights it has a place for and never
// has: a PK-AS, a PKS-07, a rifle or a ballistic scope would be in the palm's way, 6 to 9 mm.)
inline constexpr float kF2000LeverRightHold[12] = {0.27855f, 0.41321f, 0.86700f, 0.02774f, -0.52536f, 0.82125f, -0.22261f, 1.10348f, -0.80399f, -0.39347f, 0.44583f, -0.08598f};
inline constexpr float kF2000LeverRightFingers[handpose::kBones][12] = {
    {0.79329f, -0.50289f, -0.34321f, 0.72387f, 0.38943f, 0.85242f, -0.34890f, 0.02334f, 0.46802f, 0.14312f, 0.87205f, -0.37792f},
    {1.00000f, -0.00000f, 0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.57511f, -0.74200f, 0.34453f, 0.89798f, 0.43672f, -0.07766f, -0.89624f, 1.17300f, 0.69175f, 0.66589f, 0.27938f, -0.91248f},
    {-0.48810f, 0.17731f, -0.85459f, 0.82448f, -0.82364f, -0.41748f, 0.38381f, 1.85827f, -0.28873f, 0.89121f, 0.34982f, -0.63582f},
    {0.59630f, -0.71704f, -0.36094f, 1.06692f, 0.47748f, 0.67824f, -0.55857f, 0.20740f, 0.64532f, 0.16073f, 0.74681f, -0.46775f},
    {-0.16564f, -0.98597f, 0.02058f, 1.69465f, 0.24115f, -0.06073f, -0.96858f, 1.22160f, 0.95625f, -0.15548f, 0.24783f, -0.19144f},
    {0.99726f, 0.05177f, -0.05280f, -0.04767f, -0.05398f, 0.99768f, -0.04146f, 0.03723f, 0.05053f, 0.04419f, 0.99774f, -0.07503f},
    {0.50457f, 0.69837f, -0.50763f, -0.37468f, -0.86263f, 0.38358f, -0.32976f, 1.21661f, -0.03558f, 0.60430f, 0.79596f, -0.58942f},
    {0.99806f, 0.02535f, -0.05679f, -0.01757f, -0.02620f, 0.99955f, -0.01428f, 0.01626f, 0.05640f, 0.01574f, 0.99828f, -0.04600f},
    {0.51403f, 0.70932f, -0.48232f, -0.40319f, -0.85683f, 0.45081f, -0.25019f, 1.12099f, 0.03998f, 0.54187f, 0.83950f, -0.57491f},
    {-0.69114f, -0.24687f, -0.67925f, 1.34572f, -0.47337f, -0.55557f, 0.68357f, 1.71914f, -0.54612f, 0.79398f, 0.26711f, -0.35983f},
    {0.45168f, 0.68655f, -0.56975f, -0.31903f, -0.89215f, 0.34334f, -0.29356f, 1.26338f, -0.00592f, 0.64091f, 0.76759f, -0.63617f},
    {0.99271f, 0.09473f, -0.07453f, -0.08979f, -0.09799f, 0.99432f, -0.04147f, 0.06375f, 0.07018f, 0.04847f, 0.99636f, -0.08970f},
    {0.65107f, 0.65521f, -0.38315f, -0.44091f, -0.75900f, 0.56568f, -0.32239f, 0.94851f, 0.00551f, 0.50070f, 0.86560f, -0.51221f},
    {0.98587f, 0.14406f, -0.08545f, -0.13960f, -0.14762f, 0.98835f, -0.03693f, 0.09576f, 0.07914f, 0.04902f, 0.99566f, -0.09512f},
    {-0.67978f, -0.57513f, -0.45512f, 1.61187f, -0.08300f, -0.55625f, 0.82687f, 1.44817f, -0.72871f, 0.59986f, 0.33040f, -0.06294f},
    {-0.12092f, 0.52509f, -0.84240f, 0.24359f, -0.98773f, -0.14810f, 0.04947f, 1.75112f, -0.09878f, 0.83806f, 0.53656f, -0.73506f},
    {0.67280f, -0.48081f, -0.56230f, 0.80603f, 0.04212f, 0.78370f, -0.61971f, 0.34537f, 0.73862f, 0.39326f, 0.54752f, -0.70760f},
    {0.91972f, 0.04784f, -0.38965f, 0.05545f, -0.19677f, 0.91505f, -0.35210f, 0.25362f, 0.33970f, 0.40050f, 0.85100f, -0.59008f},
    {-0.44126f, 0.32809f, -0.83525f, 0.63451f, -0.86378f, -0.40756f, 0.29626f, 1.89192f, -0.24321f, 0.85220f, 0.46325f, -0.64503f},
    {-0.57104f, 0.01644f, -0.82075f, 1.04052f, -0.68724f, -0.55644f, 0.46699f, 1.90440f, -0.44902f, 0.83074f, 0.32904f, -0.47131f},
    {-0.54407f, 0.14726f, -0.82602f, 0.89322f, -0.72722f, -0.57381f, 0.37668f, 1.96577f, -0.41851f, 0.80564f, 0.41929f, -0.48377f},
    {-0.66717f, -0.60040f, -0.44089f, 1.63506f, -0.02346f, -0.57465f, 0.81806f, 1.42894f, -0.74453f, 0.55614f, 0.36930f, -0.01853f},
};
