// The SV-98's magazine in the left glove by its floor plate (sv98rows.h kMag's base grip; by its middle: sv98.h): magfit base with the gun's shape (build\guns\sv98.bin, its
// trigger, bolt and magazine left out; "wellgap 14": its magazine hangs 10 mm under the stock between two cheeks, no well round its top). The game's
// own reload gives no hand to fit (the fresh one snaps home from out of view, sv98_empty.bin 6.31 to 6.38 s). The hand under its floor plate, the
// fingers up its sides.
// Fitted by tools\magfit.cpp: y -0.090, slide 0.514, tilt 14, yaw 0. Each part's gap to the magazine in mm: palm -1.5; thumb -0.5 -0.5 -1.5; index -1.5 -1.5 -0.5; middle -1.5 -1.5 -1.5; ring 2.0 -0.5 -1.5; little 11.0 10.0 -1.5.
// The magazine standing on the palm by its floor plate (magfit base, 2026-12-09 evening): the hand's middle on the frame at (-0.0017 -0.0903 0.5138); the plate leans 14.5 degrees (the tilt above); turned psi 60.0, tau 6.2, rho -3.75, the plate's middle moved 2.0 mm along the hand and 2.0 across from the hand's middle; the plate's middle 32.2 mm out from the hand's middle along the palm's normal, 2.8 mm from it in the palm's plane; the magazine's axis 7 degrees off the palm's normal; the forearm (0.50 -0.32 -0.81) on the frame (back: the player's side); above the plate (mm): the thumb's tip 54, index 31, middle 38, ring 48, little 16; each finger whole into the magazine at most (mm): thumb -1.5, index -1.5, middle -1.5, ring -1.5, little -1.5; clear of the gun's shape (mm): palm 23.0, thumb -1.0, index -0.8, middle -0.6, ring -1.0, little 1.4 (give 1.0); the fingers into each other beyond the glove as made at most (mm, magbase::FingersInto): the left hand 0.4, the right 0.0 (the thumb and the index 0.4, 0.0).
inline constexpr float kSv98BaseHold[12] = {-0.83301f, -0.50360f, 0.22910f, 0.37240f, 0.51394f, -0.85767f, -0.01664f, 1.02994f, 0.20487f, 0.10388f, 0.97326f, -0.28338f};
inline constexpr float kSv98BaseFingers[handpose::kBones][12] = {
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.99942f, 0.03328f, -0.00664f, -0.03193f, -0.02371f, 0.54477f, -0.83825f, 0.69236f, -0.02428f, 0.83792f, 0.54524f, -0.82097f},
    {-0.24209f, -0.35961f, -0.90115f, 1.25636f, -0.50883f, -0.74376f, 0.43350f, 2.02277f, -0.82612f, 0.56348f, -0.00292f, 0.07636f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.80582f, 0.44762f, -0.38768f, -0.28656f, -0.57887f, 0.73341f, -0.35640f, 0.69736f, 0.12480f, 0.51161f, 0.85011f, -0.59048f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.85551f, 0.41196f, -0.31369f, -0.29510f, -0.49943f, 0.81641f, -0.28990f, 0.54362f, 0.13667f, 0.40468f, 0.90419f, -0.49354f},
    {0.18661f, 0.34091f, -0.92139f, 0.29690f, -0.95313f, -0.16455f, -0.25392f, 1.83025f, -0.23818f, 0.92558f, 0.29423f, -0.69592f},
    {0.48087f, 0.48554f, -0.73008f, -0.07323f, -0.87665f, 0.25128f, -0.41029f, 1.38683f, -0.01577f, 0.83732f, 0.54648f, -0.79430f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.39294f, 0.48871f, -0.77895f, -0.02901f, -0.91421f, 0.11636f, -0.38817f, 1.53971f, -0.09906f, 0.86465f, 0.49251f, -0.77208f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.38635f, 0.54713f, -0.74255f, -0.05595f, -0.92070f, 0.18065f, -0.34593f, 1.47200f, -0.05513f, 0.81732f, 0.57354f, -0.73261f},
    {-0.16640f, -0.07662f, -0.98308f, 0.93580f, -0.73947f, -0.64983f, 0.17581f, 2.12126f, -0.65230f, 0.75621f, 0.05147f, -0.23992f},
    {0.99759f, 0.06383f, 0.02695f, -0.07347f, -0.02351f, 0.67779f, -0.73488f, 0.51891f, -0.06517f, 0.73248f, 0.67766f, -0.72055f},
    {0.99151f, 0.09779f, 0.08560f, -0.12165f, -0.03604f, 0.83972f, -0.54182f, 0.30060f, -0.12486f, 0.53414f, 0.83612f, -0.50534f},
    {0.54171f, 0.56096f, -0.62600f, -0.19328f, -0.83979f, 0.39312f, -0.37444f, 1.20928f, 0.03604f, 0.72855f, 0.68405f, -0.72295f},
    {0.20684f, 0.35629f, -0.91119f, 0.26628f, -0.95331f, -0.13606f, -0.26961f, 1.80483f, -0.22004f, 0.92441f, 0.31151f, -0.70995f},
    {0.43370f, 0.51726f, -0.73780f, -0.05405f, -0.90034f, 0.21602f, -0.37779f, 1.43549f, -0.03603f, 0.82812f, 0.55939f, -0.75642f},
    {0.23714f, 0.43887f, -0.86669f, 0.17913f, -0.95501f, -0.05822f, -0.29079f, 1.72993f, -0.17808f, 0.89666f, 0.40532f, -0.70176f},
};
// The floor plate's middle on the frame (the magazine seated): handmag's Gun::basePlate. And the magazine's axis there (up it).
inline constexpr float kSv98BasePlate[3] = {0.0000f, -0.0585f, 0.5065f};
inline constexpr float kSv98BasePlateAxis[3] = {0.00000f, 0.96815f, -0.25038f};
