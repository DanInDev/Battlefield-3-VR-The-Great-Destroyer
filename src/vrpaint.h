#pragma once
// The pictures of the VR menu: the VR SETTINGS panel in the look the owner picked (the grip icon's blue on dark glass), the laser's line and dot, the vignette's
// steps. Painted by Windows' own GDI+, no picture of anybody's in it. Dots as a texture has them, blue first, the colour times the alpha in linear light (what
// a headset's compositor blends an sRGB picture by). src/vrmenu.cpp and tools/vrmenutest.cpp.

#include <cstdint>
#include <vector>

#include "vrpanel.h"

namespace vrpaint {

struct Picture {
    int width = 0, height = 0;
    std::vector<uint32_t> dots;
};

constexpr float kPanelScale = 1.25f;  // dots a unit of the panel's: 1000 across 35 degrees, more than a headset shows
bool Panel(Picture& out, const vrpanel::Values& now, bool anyChosen, const vrpanel::State& state, int pressed);
void Beam(Picture& out);  // the line lengthwise from the hand (its bottom) to the menu (its top)
void Dot(Picture& out);
void Wand(Picture& out);  // the pointer in the hand, its front at the top
constexpr int kVignetteAcross = 4, kVignetteDown = 3, kVignetteCell = 256;  // vignette::kSteps of them
constexpr float kVignetteHalf = 75.0f;  // degrees from the middle of each to its sides
void Vignette(Picture& out, int kind);

}  // namespace vrpaint
