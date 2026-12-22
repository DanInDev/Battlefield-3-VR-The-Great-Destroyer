// Fitted by tools\magfit.cpp: y -0.136, slide 0.317, tilt -1, yaw 0. Each part's gap to the magazine in mm: palm -1.5; thumb -1.5 -0.5 1.0; index 9.0 7.7 -0.5; middle -0.5 3.2 -0.5; ring 3.0 3.0 -0.5; little 4.0 5.0 5.0.
// The magazine standing on the palm by its floor plate (magfit base, 2026-12-09 evening): the hand's middle on the frame at (0.0005 -0.1359 0.3169); the plate leans -1.0 degrees (the tilt above); turned psi 25.0, tau 13.8, rho 3.75, the plate's middle moved 2.0 mm along the hand and 2.0 across from the hand's middle; the plate's middle 24.6 mm out from the hand's middle along the palm's normal, 2.8 mm from it in the palm's plane; the magazine's axis 14 degrees off the palm's normal; the forearm (0.88 -0.23 -0.41) on the frame (back: the player's side); above the plate (mm): the thumb's tip 56, index 4, middle 57, ring 59, little 38; each finger whole into the magazine at most (mm): thumb -1.5, index -0.5, middle -0.5, ring -0.5, little 4.0; clear of the gun's shape (mm): palm 2.2, thumb -1.0, index -0.2, middle -1.0, ring -0.9, little -0.4 (give 1.0); the fingers into each other beyond the glove as made at most (mm, magbase::FingersInto): the left hand 0.3, the right 0.0 (the thumb and the index 0.3, 0.0).
inline constexpr float kMp7BaseHold[12] = {-0.78037f, -0.55043f, -0.29674f, 0.55663f, 0.50418f, -0.83455f, 0.22210f, 0.91395f, -0.36989f, 0.02371f, 0.92877f, -0.08388f};
inline constexpr float kMp7BaseFingers[handpose::kBones][12] = {
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.92902f, -0.36055f, 0.08318f, 0.41647f, 0.27588f, 0.52513f, -0.80506f, 0.56814f, 0.24659f, 0.77086f, 0.58733f, -0.88387f},
    {0.09831f, 0.30532f, -0.94716f, 0.37250f, -0.93684f, -0.29263f, -0.19157f, 1.93864f, -0.33566f, 0.90617f, 0.25727f, -0.62563f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.54146f, 0.53015f, -0.65250f, -0.16606f, -0.84029f, 0.36613f, -0.39982f, 1.25294f, 0.02693f, 0.76478f, 0.64373f, -0.76229f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.72373f, 0.51301f, -0.46157f, -0.29770f, -0.68084f, 0.63992f, -0.35631f, 0.85175f, 0.11258f, 0.57212f, 0.81240f, -0.64114f},
    {0.39593f, 0.46056f, -0.79444f, 0.01777f, -0.91552f, 0.13090f, -0.38038f, 1.52930f, -0.07120f, 0.87792f, 0.47348f, -0.78759f},
    {0.48087f, 0.48554f, -0.73008f, -0.07323f, -0.87665f, 0.25128f, -0.41029f, 1.38683f, -0.01577f, 0.83732f, 0.54648f, -0.79430f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.39294f, 0.48871f, -0.77895f, -0.02901f, -0.91421f, 0.11636f, -0.38817f, 1.53971f, -0.09906f, 0.86465f, 0.49251f, -0.77208f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {-0.08872f, -0.85744f, -0.50687f, 1.61700f, 0.19422f, -0.51400f, 0.83551f, 1.25399f, -0.97694f, -0.02431f, 0.21213f, 0.76326f},
    {0.15819f, 0.35699f, -0.92061f, 0.27706f, -0.94668f, -0.21019f, -0.24418f, 1.87080f, -0.28067f, 0.91015f, 0.30471f, -0.67334f},
    {0.93871f, -0.34146f, 0.04717f, 0.40037f, 0.27576f, 0.66180f, -0.69712f, 0.38963f, 0.20682f, 0.66740f, 0.71540f, -0.78502f},
    {0.96408f, -0.26436f, -0.02580f, 0.31822f, 0.24231f, 0.91513f, -0.32220f, 0.03846f, 0.10879f, 0.30437f, 0.94632f, -0.38330f},
    {-0.28276f, -0.23782f, -0.92924f, 1.19525f, -0.54375f, -0.75833f, 0.35954f, 2.07273f, -0.79018f, 0.60694f, 0.08511f, 0.02565f},
    {0.37460f, 0.45219f, -0.80944f, 0.04301f, -0.92317f, 0.10073f, -0.37096f, 1.56275f, -0.08621f, 0.88622f, 0.45518f, -0.78256f},
    {0.43370f, 0.51726f, -0.73780f, -0.06797f, -0.90034f, 0.21602f, -0.37779f, 1.44055f, -0.03603f, 0.82812f, 0.55939f, -0.77091f},
    {0.41181f, 0.51199f, -0.75384f, -0.04515f, -0.90989f, 0.18551f, -0.37106f, 1.47617f, -0.05014f, 0.83872f, 0.54225f, -0.76894f},
};
// The floor plate's middle on the frame (the magazine seated): handmag's Gun::basePlate. And the magazine's axis there (up it).
inline constexpr float kMp7BasePlate[3] = {0.0020f, -0.1109f, 0.3146f};
inline constexpr float kMp7BasePlateAxis[3] = {0.00000f, 0.99985f, 0.01745f};
