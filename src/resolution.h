#pragma once
// RESOLUTION in VR SETTINGS (players asked for it, 2026-12-05 and 2026-12-26): how many pixels each eye's picture has, in three steps, the view as wide at every
// one: bf3vr.ini's [window] size and [stereo] pixels_per_tangent go up by one factor. The game makes its pictures once, as it starts, so a pick counts from the
// next start on: config.cpp reads it there, before anything of the game's picture is made. Pure: tools/vrmenutest.cpp, tools/oldinitest.cpp.

namespace resolution {

constexpr int kSteps = 3;
constexpr int kSize[kSteps] = {2400, 2800, 3200};  // 75 %, 87 % and 100 % of 3200 pixels; the first is how the mod comes
constexpr float kSharp = 906.2271f / 2400.0f;      // pixels for each unit of the tangent, for each pixel of the size: 105.9 degrees across

inline float PixelsPerTangent(int step) { return static_cast<float>(kSize[step]) * kSharp; }
// Which step a size of bf3vr.ini's is; -1 none of them (a number of the player's own: nothing is underlined on the panel, and each step can be picked).
inline int StepOf(int size) {
    for (int i = 0; i < kSteps; ++i)
        if (kSize[i] == size)
            return i;
    return -1;
}

}  // namespace resolution
