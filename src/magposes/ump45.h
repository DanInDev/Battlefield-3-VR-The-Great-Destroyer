// Fitted by tools\magfit.cpp: y -0.122, slide 0.438, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 6.5; thumb 0.5 0.8 -0.6; index 0.9 -0.4 -0.9; middle 1.9 -0.3 -0.5; ring 1.4 0.6 -0.3; little 1.6 1.5 0.9.
// Fitted again on 2026-12-16. The last fit measured the glove at its corners and had none of them more than 1.5 mm in; between them the middle
// finger went 5.8 mm into the magazine's front right corner, the index 3.6, the ring 2.9 and the thumb 1.6, and the release paddle behind the
// magazine stood 3.6 mm in the thumb; on Dima's hand the little finger 2.7 and the thumb 2.3; the mirrored right hand's index 4.2. Now the hand is 7
// mm further back, turned 6 degrees, the thumb's tip lies on the paddle's edge and not round it, the middle finger is opened 17 degrees over its two
// outer joints, the index closed 16 at its last and the ring laid flatter. The hold as it was: the palm behind the magazine's left side, the thumb
// round its right side, the four fingers round its front. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their
// corners) and the other way round (the gun's surface inside the closed hand), with the Marines' glove and with Dima's hand, the left and the
// mirrored right, the magazine's whole way down, the EoTech on the gun: nothing more than 1.3 mm into anything (the glove's softness is 1.5), the
// fingers not into each other.
// Once more that evening from this, on all four real hands: a right hand on the magazine (the gun in the left) is drawn by the right glove, a mesh of its
// own, and that had been 1.89 mm in. The figures above are the fit's before; with this one nothing is more than 1.30 mm into anything on any of the four.
inline constexpr float kUmp45Hold[12] = {0.66709f, -0.46930f, 0.57857f, 0.19434f, 0.71760f, 0.19618f, -0.66826f, 1.38041f, 0.20011f, 0.86097f, 0.46764f, 0.09786f};
inline constexpr float kUmp45Fingers[handpose::kBones][12] = {
    {0.90923f, 0.24380f, -0.33744f, -0.17269f, -0.12973f, 0.93615f, 0.32680f, 0.08502f, 0.39556f, -0.25336f, 0.88280f, 0.10145f},
    {1.00000f, -0.00000f, -0.00000f, 0.00000f, -0.00000f, 1.00000f, 0.00000f, 0.00000f, -0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.96114f, -0.25556f, 0.10439f, 0.23594f, 0.10024f, -0.02924f, -0.99454f, 1.32414f, 0.25721f, 0.96635f, -0.00249f, -0.94056f},
    {-0.03387f, 0.26361f, -0.96404f, 0.52282f, -0.99381f, -0.11090f, 0.00460f, 1.72285f, -0.10570f, 0.95823f, 0.26575f, -0.78498f},
    {0.60979f, -0.53780f, 0.58218f, 1.35313f, 0.37853f, 0.84298f, 0.38224f, -0.79976f, -0.69633f, -0.01272f, 0.71761f, 0.12125f},
    {0.60979f, -0.53780f, 0.58218f, 1.35313f, 0.37853f, 0.84298f, 0.38224f, -0.79976f, -0.69633f, -0.01272f, 0.71761f, 0.12125f},
    {1.00000f, 0.00006f, 0.00007f, -0.00011f, -0.00006f, 1.00000f, -0.00002f, -0.00001f, -0.00007f, 0.00002f, 1.00000f, -0.00001f},
    {0.79851f, 0.43540f, -0.41571f, -0.26781f, -0.57873f, 0.74531f, -0.33103f, 0.67145f, 0.16571f, 0.50491f, 0.84711f, -0.60440f},
    {1.00000f, 0.00011f, 0.00001f, -0.00018f, -0.00011f, 1.00000f, 0.00003f, 0.00003f, -0.00001f, -0.00003f, 1.00000f, -0.00000f},
    {0.74867f, 0.48174f, -0.45541f, -0.28117f, -0.62899f, 0.73320f, -0.25845f, 0.69360f, 0.20940f, 0.47995f, 0.85194f, -0.60193f},
    {-0.10425f, 0.25460f, -0.96141f, 0.57901f, -0.99414f, 0.00124f, 0.10812f, 1.57818f, 0.02873f, 0.96705f, 0.25297f, -0.85784f},
    {0.81741f, 0.41256f, -0.40204f, -0.25810f, -0.53897f, 0.79411f, -0.28089f, 0.58313f, 0.20338f, 0.44629f, 0.87147f, -0.56786f},
    {1.00000f, -0.00078f, 0.00041f, 0.00076f, 0.00078f, 1.00000f, 0.00037f, -0.00042f, -0.00041f, -0.00037f, 1.00000f, 0.00063f},
    {0.88369f, 0.32489f, -0.33696f, -0.21819f, -0.43210f, 0.84296f, -0.32046f, 0.47366f, 0.17993f, 0.42878f, 0.88532f, -0.53892f},
    {1.00000f, 0.00006f, 0.00007f, -0.00015f, -0.00006f, 1.00000f, 0.00004f, 0.00004f, -0.00007f, -0.00004f, 1.00000f, 0.00010f},
    {-0.12902f, 0.29507f, -0.94672f, 0.54710f, -0.99134f, -0.01473f, 0.13051f, 1.57900f, 0.02456f, 0.95537f, 0.29441f, -0.84268f},
    {0.65241f, 0.46083f, -0.60165f, -0.16935f, -0.73630f, 0.57342f, -0.35923f, 0.94218f, 0.17945f, 0.67737f, 0.71342f, -0.76271f},
    {0.82792f, 0.26596f, -0.49379f, -0.11220f, -0.45948f, 0.82650f, -0.32523f, 0.47775f, 0.32161f, 0.49615f, 0.80647f, -0.67155f},
    {0.97482f, 0.12862f, -0.18216f, -0.09676f, -0.18690f, 0.91683f, -0.35284f, 0.25172f, 0.12163f, 0.37800f, 0.91779f, -0.46648f},
    {0.27731f, 0.51578f, -0.81060f, 0.04345f, -0.92356f, 0.37564f, -0.07693f, 1.19017f, 0.26482f, 0.76998f, 0.58052f, -0.86796f},
    {0.08931f, 0.41669f, -0.90465f, 0.28290f, -0.99500f, 0.07804f, -0.06228f, 1.54695f, 0.04464f, 0.90569f, 0.42158f, -0.84869f},
    {0.05016f, 0.43867f, -0.89724f, 0.28411f, -0.99874f, 0.01862f, -0.04673f, 1.60591f, -0.00379f, 0.89845f, 0.43906f, -0.81634f},
    {-0.10825f, 0.29707f, -0.94870f, 0.53825f, -0.99329f, -0.07145f, 0.09096f, 1.65486f, -0.04076f, 0.95217f, 0.30282f, -0.81127f},
};
