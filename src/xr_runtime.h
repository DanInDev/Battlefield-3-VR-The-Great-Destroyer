#pragma once
#include <dxgi.h>

namespace vr {
// Called from the game's render thread, just before the real Present.
// First call brings up OpenXR on the game's own D3D11 device.
void OnPresent(IDXGISwapChain* swap);
// The game is about to resize its back buffers; rebuild our swapchain next frame.
void OnResize();
// weapon.txt "halfeye 1": a test: the left eye every other frame only.
void SetHalfEye(bool on);
// weapon.txt "forceheadless 1": a test with nobody in the headset: with the stand-in on, every frame is worked headless (a standing level
// head, the eyes 1.6 m up looking ahead, turned by "standin"'s head pitch; never the eyes as last seen) even while the headset asks for frames,
// and nothing is handed to it. A headset left awake on a desk asks for them all along, so without this the films looked wherever it lay.
void SetForceHeadless(bool on);
// Whether weapon.txt "forceheadless 1" is on (input.cpp: a film's pulls work the fire button with the session focused only then).
bool ForceHeadless();
// weapon.txt "filmscreen 1 [metres away] [metres across]" (off without the line): the game's films (filmwatch.h) on a screen in the room, placed
// where the head faced as each began (from the head located for that frame: begun with the headset not asking, or its frames worked headless, at
// the first frame of it the headset asks for; placed again after a recenter), both eyes the same picture, and the window (the stream view) showing
// the film too. 0 for either number: filmwatch.h's (2.5 m away, 2.4 m across). Told by the game's own word (filmsign.h), from the film's first picture.
// hint: a line under a launch's first film that may be skipped, for 10 s, says how (filmhint.h); a fourth number 0 leaves it out.
void SetFilmScreen(bool on, float distance, float width, bool hint = true);
// weapon.txt "loadeye 1" (off without the line): the game's loading screens (loadeye.h) whole: both eyes the middle half of the window's picture, where
// the game puts them, in place of each its own half, and the window's one picture from there too.
void SetLoadEye(bool on);
}
