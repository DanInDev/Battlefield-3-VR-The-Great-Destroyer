#pragma once
// lightmove.h in the game: the hook on what a first-person light gives the frame's lights, its word and its lines.
namespace lightmove {

// weapon.txt "lightmove 1 [frames ahead 1.0]" (scopewords.h): 1 the held gun's lights from the held gun, 2 its lines alone (nothing moved), 0 off.
void SetWord(int mode, float ahead);
// laserdot 1 wants the game's own laser light dark while the mod draws the held gun's dot (laserdot.cpp, every frame the word is on).
void WantDark(bool on);
// The laser light was given no colour within the last 150 ms: the mod's dot can be drawn (never two dots).
bool LaserDark();
// Once a frame on the render thread (xr_runtime.cpp): the hook made once something wants it, the frames counted.
void OnFrame();

}  // namespace lightmove
