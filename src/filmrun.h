#pragma once
// The game's own word for a film (filmsign.h has the rule and the places), read in the running game.

#include "filmsign.h"

namespace filmrun {

// Each frame at Present, render thread: whether the game says a full-window film plays. kUnknown: no word to be had (said once, with why).
filmsign::Game Read();
// Whether the game lets the one it plays be skipped, as last read.
bool MaySkip();
// xr_runtime.cpp's film step: a film is on the headset's screen now (weapon.txt "filmscreen 1").
void SetOnScreen(bool on);
// One is, and the game lets it be skipped: the right stick's click is its skip (Space, the interface's Activate) in a vehicle's seat too (input.cpp).
bool Skippable();

}  // namespace filmrun
