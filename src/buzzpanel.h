#pragma once
// A few plain words in the headset itself, for a while: a small panel ahead of the eyes and a little below them, over whatever the headset shows (the
// menu's screen, the level), painted as the monitor's box is (novrbox::Paint). A layer of its own handed over after the game's: the game's picture isn't
// touched. Nothing made till something is to be said. The render thread's.

#include <d3d11.h>
#include <openxr/openxr.h>

#include "novr.h"

namespace buzzpanel {

void Show(const novr::Words& words, float seconds);  // from the next picture on, that long
// Each frame with a picture for the headset (RenderFrame): the layer to hand over after the others, null with nothing to say. head: the headset's own space.
const XrCompositionLayerBaseHeader* Layer(XrSession session, XrSpace head, ID3D11Device* device);
void Drop();  // the session gone

}  // namespace buzzpanel
