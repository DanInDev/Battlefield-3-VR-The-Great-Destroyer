// The M98B's magazine in the left glove by its floor plate (m98brows.h kMag's base grip; by its middle: m98b.h): magfit base with the gun's shape
// (build\guns\m98b.bin, its magazine and bolt left out). The hand under the floor plate, the fingers and the thumb up its sides.
// Fitted by tools\magfit.cpp: y -0.084, slide 0.548, tilt 8, yaw 0. Each part's gap to the magazine in mm: palm -0.5; thumb -1.5 -0.5 1.4; index -1.5 2.0 -0.5; middle -1.5 -0.5 -0.5; ring 1.0 5.0 -0.5; little 1.0 -0.5 -1.5.
// The magazine standing on the palm by its floor plate (magfit base, 2026-12-09 evening): the hand's middle on the frame at (0.0006 -0.0839 0.5480); the plate leans 8.5 degrees (the tilt above); turned psi 30.0, tau 6.2, rho 11.25, the plate's middle moved 0.0 mm along the hand and 0.0 across from the hand's middle; the plate's middle 27.8 mm out from the hand's middle along the palm's normal, 0.0 mm from it in the palm's plane; the magazine's axis 13 degrees off the palm's normal; the forearm (0.86 -0.18 -0.48) on the frame (back: the player's side); above the plate (mm): the thumb's tip 37, index 41, middle 48, ring 47, little 31; each finger whole into the magazine at most (mm): thumb -1.5, index -1.5, middle -1.5, ring -0.5, little -1.5; clear of the gun's shape (mm): palm 45.3, thumb 23.7, index 9.5, middle -0.9, ring 0.3, little 7.9 (give 1.0); the fingers into each other beyond the glove as made at most (mm, magbase::FingersInto): the left hand 0.0, the right 0.0 (the thumb and the index 0.0, 0.0).
inline constexpr float kM98bBaseHold[12] = {-0.69517f, -0.71575f, -0.06670f, 0.51395f, 0.66526f, -0.67572f, 0.31754f, 0.86690f, -0.27235f, 0.17637f, 0.94590f, -0.29639f};
inline constexpr float kM98bBaseFingers[handpose::kBones][12] = {
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.79362f, -0.59480f, -0.12798f, 0.78054f, 0.52535f, 0.77604f, -0.34896f, 0.07892f, 0.30688f, 0.20971f, 0.92835f, -0.36492f},
    {0.13794f, 0.34045f, -0.93009f, 0.30849f, -0.94429f, -0.23812f, -0.22720f, 1.89454f, -0.29882f, 0.90961f, 0.28863f, -0.65830f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.54146f, 0.53015f, -0.65250f, -0.16606f, -0.84029f, 0.36613f, -0.39982f, 1.25294f, 0.02693f, 0.76478f, 0.64373f, -0.76229f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.82586f, 0.44200f, -0.35013f, -0.30291f, -0.54755f, 0.77695f, -0.31071f, 0.61809f, 0.13470f, 0.44832f, 0.88367f, -0.53518f},
    {0.22730f, 0.37096f, -0.90040f, 0.23611f, -0.95261f, -0.10725f, -0.28467f, 1.77837f, -0.20217f, 0.92244f, 0.32900f, -0.72302f},
    {0.48087f, 0.48554f, -0.73008f, -0.07323f, -0.87665f, 0.25128f, -0.41029f, 1.38683f, -0.01577f, 0.83732f, 0.54648f, -0.79430f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.39294f, 0.48871f, -0.77895f, -0.02901f, -0.91421f, 0.11636f, -0.38817f, 1.53971f, -0.09906f, 0.86465f, 0.49251f, -0.77208f},
    {1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f},
    {0.12054f, 0.42277f, -0.89819f, 0.26242f, -0.95842f, -0.18618f, -0.21625f, 1.85027f, -0.25865f, 0.88691f, 0.38275f, -0.64606f},
    {0.15819f, 0.35699f, -0.92061f, 0.27706f, -0.94668f, -0.21019f, -0.24418f, 1.87080f, -0.28067f, 0.91015f, 0.30471f, -0.67334f},
    {0.81618f, -0.54054f, -0.20411f, 0.73025f, 0.50619f, 0.83926f, -0.19851f, -0.02105f, 0.27861f, 0.05870f, 0.95861f, -0.19353f},
    {0.84949f, -0.43588f, -0.29727f, 0.61795f, 0.46733f, 0.88315f, 0.04050f, -0.10489f, 0.24489f, -0.17333f, 0.95393f, 0.08333f},
    {0.14176f, 0.43764f, -0.88791f, 0.23156f, -0.96035f, -0.15672f, -0.23058f, 1.82437f, -0.24006f, 0.88539f, 0.39807f, -0.65953f},
    {0.20684f, 0.35629f, -0.91119f, 0.26628f, -0.95331f, -0.13606f, -0.26961f, 1.80483f, -0.22004f, 0.92441f, 0.31151f, -0.70995f},
    {0.30215f, 0.47260f, -0.82786f, 0.07867f, -0.94473f, 0.03254f, -0.32622f, 1.64670f, -0.12723f, 0.88068f, 0.45631f, -0.74694f},
    {0.28036f, 0.46218f, -0.84130f, 0.10610f, -0.94906f, 0.00213f, -0.31510f, 1.67792f, -0.14384f, 0.88679f, 0.43923f, -0.73882f},
};
// The floor plate's middle on the frame (the magazine seated): handmag's Gun::basePlate. And the magazine's axis there (up it).
inline constexpr float kM98bBasePlate[3] = {0.0001f, -0.0568f, 0.5399f};
inline constexpr float kM98bBasePlateAxis[3] = {0.00000f, 0.98902f, -0.14781f};
