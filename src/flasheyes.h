#pragma once
// A white-out in both eyes alike (weapon.txt "flasheyes": finale.h). The two eyes are two views of the game's, and some of what it lays over a player's
// screen it gives one of them alone (the blood came in the second's pass, never the first's); the window's own passes are put right in overlay.cpp, but
// what is in a view's picture already (its light, its tone) nobody compared. So, right after the second eye's picture is on the window and before the HUD:
// each half's mean brightness, taken on the card from 16 lines of it, and if one is a white-out and the other isn't, white over the darker till its mean
// is the other's (finale::FlashLift). Nothing is read back but the two means, for the log, some frames late: the flash itself, the view three seconds after
// it (each eye's exposure comes back by itself: weapon.txt "eyeexposure"), and a fade to black, said and never changed. 0: one atomic read a frame.

struct ID3D11DeviceContext;

namespace flasheyes {

void SetMode(int mode);  // 0 off; 1 put right and said; 2 measured and said only
// The second eye's picture has just gone onto the window, the target bound now (twice as wide as high). Its state as it was after. The caller keeps the
// draws made here out of its own rules. Render thread.
void Step(ID3D11DeviceContext* ctx);

}  // namespace flasheyes
