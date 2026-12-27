// The M40A5's magazine in the left glove by its floor plate (m40a5mprows.h kMag's base grip; by its middle: m40a5.h): magfit base with the gun's shape (build\guns\m40a5.bin, its
// trigger, bolt and magazine left out). The game's own reload gives no hand to fit: its left hand stays on the fore-end while the magazine drops, then
// goes up out of the view (m40a5_empty.bin 3.9 to 6.2 s). The magazine is short and nearly flush (4.4 cm, 1.2 cm below the stock), so the hand cups it
// from below by its floor plate, the fingers round its sides.
// Fitted by tools\magfit.cpp: y -0.078, slide 0.477, tilt 2, yaw 0. Each part's gap to the magazine in mm: palm -1.5; thumb 7.2 2.2 1.0; index 11.7 6.7 -1.5; middle 13.0 12.4 -1.5; ring 15.7 11.0 -1.5; little 11.4 10.0 -1.5.
// The magazine standing on the palm by its floor plate (magfit base, 2026-12-09 evening): the hand's middle on the frame at (-0.0062 -0.0784 0.4772); the plate leans 2.5 degrees (the tilt above); turned psi 40.0, tau 2.5, rho -15.00, the plate's middle moved 2.0 mm along the hand and 0.0 across from the hand's middle; the plate's middle 38.2 mm out from the hand's middle along the palm's normal, 2.0 mm from it in the palm's plane; the magazine's axis 15 degrees off the palm's normal; the forearm (0.77 -0.07 -0.64) on the frame (back: the player's side); above the plate (mm): the thumb's tip 25, index 14, middle 18, ring 15, little 14; each finger whole into the magazine at most (mm): thumb 1.0, index -1.5, middle -1.5, ring -1.5, little -1.5; clear of the gun's shape (mm): palm 0.0, thumb -0.4, index 0.1, middle 0.5, ring 2.6, little -0.3 (give 1.0); the fingers into each other beyond the glove as made at most (mm, magbase::FingersInto): the left hand 0.5, the right 0.0 (the thumb and the index 0.5, 0.0).
inline constexpr float kM40a5BaseHold[12] = {-0.84904f, -0.44645f, -0.28253f, 0.63155f, 0.50006f, -0.85163f, -0.15703f, 1.10926f, -0.17051f, -0.27461f, 0.94632f, -0.26718f};
inline constexpr float kM40a5BaseFingers[handpose::kBones][12] = {
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.91693f, 0.36030f, -0.17149f, -0.31207f, -0.35151f, 0.52594f, -0.77448f, 0.86861f, -0.18885f, 0.77043f, 0.60890f, -0.67389f},
    {-0.09842f, -0.85532f, -0.50866f, 1.59562f, 0.08880f, -0.51665f, 0.85158f, 1.33142f, -0.99118f, 0.03864f, 0.12680f, 0.69176f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.70179f, 0.50396f, -0.50350f, -0.26234f, -0.70560f, 0.58908f, -0.39385f, 0.93391f, 0.09812f, 0.63167f, 0.76900f, -0.68695f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.72373f, 0.51301f, -0.46157f, -0.29770f, -0.68084f, 0.63992f, -0.35631f, 0.85175f, 0.11258f, 0.57212f, 0.81240f, -0.64114f},
    {-0.16286f, -0.73894f, -0.65379f, 1.56128f, -0.13436f, -0.63986f, 0.75666f, 1.57765f, -0.97746f, 0.21108f, 0.00493f, 0.56334f},
    {0.60442f, 0.49680f, -0.62279f, -0.17792f, -0.79498f, 0.42689f, -0.43101f, 1.15643f, 0.05173f, 0.75562f, 0.65296f, -0.76729f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.39294f, 0.48871f, -0.77895f, -0.02901f, -0.91421f, 0.11636f, -0.38817f, 1.53971f, -0.09906f, 0.86465f, 0.49251f, -0.77208f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {-0.13595f, 0.14542f, -0.97999f, 0.72898f, -0.83747f, -0.54534f, 0.03526f, 2.08131f, -0.52930f, 0.82550f, 0.19592f, -0.36664f},
    {-0.09061f, 0.07143f, -0.99332f, 0.73815f, -0.83477f, -0.54938f, 0.03664f, 2.10136f, -0.54310f, 0.83251f, 0.10940f, -0.39637f},
    {0.90324f, 0.42649f, -0.04746f, -0.41094f, -0.35346f, 0.67670f, -0.64586f, 0.67003f, -0.24334f, 0.60014f, 0.76197f, -0.50120f},
    {0.85143f, 0.46014f, 0.25164f, -0.49053f, -0.39483f, 0.87820f, -0.26995f, 0.38046f, -0.34521f, 0.13049f, 0.92940f, 0.03585f},
    {0.58443f, 0.55664f, -0.59042f, -0.23113f, -0.80942f, 0.45127f, -0.37575f, 1.13050f, 0.05728f, 0.69750f, 0.71429f, -0.71728f},
    {0.08961f, 0.25397f, -0.96305f, 0.45992f, -0.93900f, -0.30082f, -0.16670f, 1.94173f, -0.33204f, 0.91924f, 0.21152f, -0.60881f},
    {0.56249f, 0.53003f, -0.63456f, -0.17530f, -0.82593f, 0.39541f, -0.40186f, 1.21022f, 0.03791f, 0.75015f, 0.66018f, -0.74906f},
    {-0.21376f, -0.14397f, -0.96622f, 1.07698f, -0.67754f, -0.69067f, 0.25280f, 2.07569f, -0.70374f, 0.70869f, 0.05010f, -0.10051f},
};
// The floor plate's middle on the frame (the magazine seated): handmag's Gun::basePlate. And the magazine's axis there (up it).
inline constexpr float kM40a5BasePlate[3] = {-0.0001f, -0.0411f, 0.4858f};
inline constexpr float kM40a5BasePlateAxis[3] = {0.00000f, 0.99905f, -0.04362f};
