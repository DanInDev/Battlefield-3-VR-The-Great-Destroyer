// Fitted by tools\magfit.cpp: y -0.147, slide 0.304, tilt 0, yaw 0. Each part's gap to the magazine in mm: palm 21.7; thumb 5.0 5.5 6.0; index 1.8 9.0 11.2; middle 9.9 11.6 -0.7; ring 29.5 36.6 30.7; little 39.5 44.3 43.7.
// Fitted again on 2026-12-16 against the whole gun over the magazine's whole way off and on, not only the magazine: seated it stands in the grip,
// and the thumb had gone 4 mm into the grip's back wall, the index 2 into its front one and what of the magazine lies behind that. The game's own
// hold still: the thumb up behind the grip, the index up before it, the palm up under the magazine. The hand is 9 mm higher and 9 further to the
// gun's left, turned 15 degrees; the thumb is swung out 16 degrees, so it stands at the grip's back left edge, the ring and the little finger are
// closed 26 and 17 degrees more at their knuckles. The magazine stands on the root of the index (1.7 mm off it), the middle finger's tip against its
// right side. Measured on the drawn skin itself (points 1 mm apart over its triangles, not only their corners) and the other way round (the gun's
// surface inside the closed hand), with the Marines' glove and with Dima's hand, the left and the mirrored right, the whole recorded way off and on:
// nothing more than 1.1 mm into anything (the glove's softness is 1.5), the fingers not into each other.
inline constexpr float kMp7Hold[12] = {-0.38570f, -0.72129f, 0.57531f, 0.24779f, 0.60145f, -0.66942f, -0.43605f, 1.14468f, 0.69964f, 0.17783f, 0.69201f, 0.03703f};
inline constexpr float kMp7Fingers[handpose::kBones][12] = {
    {0.97882f, 0.17940f, -0.09859f, -0.17437f, -0.19750f, 0.70088f, -0.68539f, 0.54592f, -0.05386f, 0.69035f, 0.72147f, -0.70127f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.20981f, -0.30155f, -0.93008f, 0.93130f, 0.14675f, 0.95019f, -0.27496f, 0.04538f, 0.96666f, -0.07880f, 0.24361f, -0.20859f},
    {-0.54112f, -0.27127f, -0.79599f, 1.32443f, -0.48837f, -0.66921f, 0.56005f, 1.88835f, -0.68461f, 0.69179f, 0.22964f, -0.17125f},
    {0.97524f, 0.20911f, -0.07197f, -0.21013f, -0.20204f, 0.71012f, -0.67446f, 0.53611f, -0.08993f, 0.67230f, 0.73479f, -0.66487f},
    {0.95763f, -0.06640f, -0.28024f, 0.14102f, -0.18140f, 0.61673f, -0.76599f, 0.64497f, 0.22369f, 0.78437f, 0.57855f, -0.92495f},
    {1.00000f, 0.00006f, 0.00007f, -0.00011f, -0.00006f, 1.00000f, -0.00002f, -0.00001f, -0.00007f, 0.00002f, 1.00000f, -0.00001f},
    {0.92718f, 0.29742f, -0.22777f, -0.22923f, -0.35991f, 0.87591f, -0.32132f, 0.41065f, 0.10394f, 0.37989f, 0.91917f, -0.45157f},
    {0.99999f, 0.00205f, -0.00223f, -0.00196f, -0.00205f, 0.99999f, -0.00218f, 0.00141f, 0.00222f, 0.00219f, 0.99999f, -0.00363f},
    {0.89331f, 0.32197f, -0.31358f, -0.21897f, -0.36925f, 0.92354f, -0.10364f, 0.30708f, 0.25623f, 0.20836f, 0.94389f, -0.35215f},
    {-0.53768f, -0.16817f, -0.82621f, 1.25184f, -0.58530f, -0.63089f, 0.50931f, 1.88748f, -0.60691f, 0.75742f, 0.24079f, -0.26272f},
    {0.91118f, 0.36755f, -0.18617f, -0.30581f, -0.41195f, 0.82028f, -0.39679f, 0.50958f, 0.00688f, 0.43824f, 0.89883f, -0.45370f},
    {0.99999f, 0.00373f, -0.00213f, -0.00386f, -0.00374f, 0.99999f, -0.00215f, 0.00234f, 0.00212f, 0.00216f, 0.99999f, -0.00350f},
    {0.85074f, 0.43375f, -0.29682f, -0.32851f, -0.52540f, 0.71698f, -0.45814f, 0.68621f, 0.01409f, 0.54571f, 0.83786f, -0.55751f},
    {0.99512f, 0.06478f, -0.07437f, -0.05792f, -0.06399f, 0.99787f, 0.01296f, 0.03371f, 0.07505f, -0.00814f, 0.99715f, -0.02960f},
    {0.27340f, 0.50836f, -0.81659f, 0.06550f, -0.93149f, 0.35172f, -0.09291f, 1.22965f, 0.23998f, 0.78605f, 0.56969f, -0.85860f},
    {-0.18290f, 0.28841f, -0.93988f, 0.56395f, -0.91566f, -0.39801f, 0.05605f, 1.97353f, -0.35792f, 0.87086f, 0.33689f, -0.57468f},
    {0.28714f, -0.53450f, -0.79490f, 1.11342f, 0.24630f, 0.84313f, -0.47798f, 0.16882f, 0.92568f, -0.05853f, 0.37374f, -0.24565f},
    {0.97325f, 0.12156f, -0.19493f, -0.08566f, -0.08280f, 0.97711f, 0.19594f, 0.02848f, 0.21429f, -0.17456f, 0.96104f, 0.09827f},
    {0.23211f, 0.49840f, -0.83530f, 0.10503f, -0.94836f, 0.30679f, -0.08047f, 1.28309f, 0.21616f, 0.81085f, 0.54388f, -0.86366f},
    {0.12025f, 0.52245f, -0.84415f, 0.15125f, -0.98400f, -0.04984f, -0.17101f, 1.70105f, -0.13141f, 0.85121f, 0.50811f, -0.71207f},
    {-0.18917f, 0.28549f, -0.93952f, 0.61092f, -0.92199f, -0.38086f, 0.06990f, 1.95943f, -0.33788f, 0.87945f, 0.33526f, -0.57291f},
    {-0.51903f, -0.28596f, -0.80550f, 1.36249f, -0.42979f, -0.72726f, 0.53512f, 1.90096f, -0.73884f, 0.62394f, 0.25456f, -0.04843f},
};
