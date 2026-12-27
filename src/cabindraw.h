#pragma once

// The tank's cabin as one picture for each eye (docs/research/tank-cabin.md): the steel, the monitors with the game's own picture on the upper one and the map
// on the lower, the sticks, the toy, the gloves and arms; the mod's own shaders and lights, Direct3D 11 (feature level 10.0 and up), nothing of the game's
// renderer. Offline test: cabindrawtest makes pictures of it.

#include "cabinfile.h"
#include "cabinhands.h"
#include "cabintypes.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;

namespace cabindraw {

// Where the two eyes' pictures go: the game's own picture of both eyes side by side, or any other. Display values are written (as the game's own picture
// holds them); toLinear: the view turns what is written into sRGB by itself (an _SRGB view), so linear light is written instead.
struct Target {
    ID3D11RenderTargetView* view = nullptr;
    struct Part {
        int x = 0, y = 0, width = 0, height = 0;
    } eye[2];
    bool toLinear = false;
};

// The buffers, textures and shaders, from a file already looked at (cabinfile::Good). Any thread the device allows; the file isn't needed after it.
bool Make(ID3D11Device* device, const cabinfile::View& file, void (*log)(const char*));
void GiveUp();   // a Make that runs on another thread stops within a few hundredths of a second and says false (the level left); nothing happens if none runs
bool Ready();
// Both eyes. The context is left exactly as it was found. False: not ready, or the target can't be drawn on (nothing was changed).
bool Draw(ID3D11DeviceContext* context, const cabin::Frame& frame, const cabinhands::Bones& bones, const Target& target);
void Drop();     // everything let go (the device lost, the level left)

}  // namespace cabindraw
