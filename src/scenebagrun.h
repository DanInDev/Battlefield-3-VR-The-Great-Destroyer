#pragma once
// weapon.txt "scenebag" in the game (src/scenebag.h): skin.cpp tells it of the bag's draws, gripicon_run.cpp hands it each eye's picture with its cameras and depth, overlay.cpp has its dark laid over
// both, before the HUD. Off, or with the bag not over his head: one atomic read a picture and two numbers compared a draw.

#include <atomic>

struct ID3D11DeviceContext;

namespace scenebagrun {

extern std::atomic<bool> g_on;
// From the whole of weapon.txt (null: no file): its line blanked, so no other word sees it.
void ReadWord(char* text);
// Where its own constants don't say where it stands: the card is to be asked (a wait for it, so only till it's known to be over his head). eyes: the middle of the scene's eyes, the level's space.
bool Asks(const float* eyes);
// One of its draws: rows, three of four, as the game placed it. Any thread.
void NoteDraw(const float* rows, const float* eyes);
// Eyes' pictures are on the window bound now with all of their own over them (halves: 1 the left eye's, 2 the right eye's, 3 both). Render thread.
void Lay(ID3D11DeviceContext* ctx, int halves);
// A picture went out with the right eye's never laid (overlay.cpp).
void Missed();

}  // namespace scenebagrun
