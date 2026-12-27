#pragma once
// The box itself (novr.h has when and what): a small window of the mod's own over the game's, on its own thread, never taking the keyboard or the focus
// from the game.

#include <windows.h>

#include "novr.h"

namespace novrbox {

void Show(const novr::Words& words, HWND over);  // over the middle of that window
void Hide();
bool Closed();  // clicked away since it was shown
// Its picture into dc, width pixels wide at scale (1: 96 dots an inch); the height it takes. dc null: measured only. The window's own painting, and
// tools/playerfixtest.cpp's picture of it.
int Paint(HDC dc, int width, float scale, const novr::Words& words);

}  // namespace novrbox
