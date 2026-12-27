#pragma once
// The in-VR settings panel's game side (#26; its rows and rules engine-free in vrsettings.h): drawn into together mode's flat screen picture before the
// headset's copy (xr_runtime.cpp, beside the menu pointer's crosshair), and the right trigger's press on it taken from the game (input.cpp FireButton).

#include <d3d11.h>
#include <windows.h>

namespace vrsettings {

// The flat screen's picture this frame (together mode, theater): the tab, and the panel when it's open. Render thread.
void Draw(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, ID3D11Device* device, HWND window);
// The right trigger on the flat screen (FireButton's): false while the press is the panel's (on the tab, or on the open panel), else down as it is.
// A row clicked is set to its next value in weapon.txt here. Input thread.
bool GameGetsPress(bool down);
// A row of the panel's own (Row::own) as it is now: weapon.txt's line, else bf3vr.ini's or the row's. Read again twice a second. Any thread.
bool On(const char* key);
// ... its number ("pointssecs"); fallback for a key that's no row.
int Value(const char* key, int fallback);

}  // namespace vrsettings
