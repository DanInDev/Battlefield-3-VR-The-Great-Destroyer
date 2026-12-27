#pragma once
// What the camera all round the player (fullcamrun.h) tells those that needn't know it: a few numbers, nothing else, so that their tests need nothing of it.

#include <atomic>

namespace fullcamshare {

// How many times life size the eyes' pictures are now (1 anywhere else). A picture enlarged M times is handed over at the usual angle, so a thing of the
// world stands M times as far off its middle (hudplacerun.cpp's tags on men and places).
inline std::atomic<float> g_times{1.0f};
inline float Times() { return g_times.load(std::memory_order_relaxed); }

// How fast the camera itself swings the world past the player, 0 (still or slow) to 1: what the VIGNETTE goes by there, where he chose one (vrmenu.cpp).
// Below 0: he isn't at such a camera.
inline std::atomic<float> g_swing{-1.0f};

// VR SETTINGS, TARGET CAM: 1 all round him, 0 the flat screen, -1 not chosen (weapon.txt "podfull" says).
inline std::atomic<int> g_picked{-1};
inline std::atomic<bool> g_file{true};  // ... and what that says

}  // namespace fullcamshare
