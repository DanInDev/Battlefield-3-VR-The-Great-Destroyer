#pragma once
// Each eye's picture as its own lens needs it, while the game runs (lensfit.h has the rules, docs/research/lens-fit.md the headsets' numbers): how big the game's
// window is made (window.cpp), how wide its camera sees (xr_runtime.cpp), how far each eye's window is moved (views.cpp), and the game's dark rim laid about
// straight ahead (rimshift.cpp).
//
// weapon.txt: "lensfit 0"        the picture as it was before 2026-12-26: 105.9 degrees, straight ahead in its middle (a Pimax's moved by its field)
//             "lensfit 1 0"      fitted, the dark rim left about the picture's middle and as dark as it was (a test)
// Off too while "offcentre" gives numbers of its own ("offcentre 0 0": centred, as wide as it was).

#include <cstdint>

#include "lensfit.h"

namespace lensfitrun {

// The words from weapon.txt's whole text (before the reader cuts it into lines), "" with no file: a line that's gone is the built-in again.
void ReadWords(const char* text);
// Whether a line is one of its own (the reader passes it over).
bool Taken(const char* line);

// Whether the pictures are fitted to the lenses now.
bool On();
// The headset as its runtime names it, and the biggest picture that runtime takes (0: not said).
void SetHeadset(const char* name, uint32_t mostWide, uint32_t mostHigh);
// Both eyes as the runtime gave them (each frame it located them; the render thread). True: they are turned apart, and head is where the two together face: what both
// pictures are to be drawn with. (xr_runtime.cpp)
bool SetEyes(const lensfit::Eye (&eyes)[2], float head[4]);

// One eye's pixels, across and high: what the game's window is made of (any thread).
int Size();
// The angle the game's camera is given across and high, radians; 0: the game's own.
float Fov();
// Where the game's dark rim goes in that eye's picture and how far it reaches. False: as the post pin has it (not fitted, or the eyes not drawn now).
bool RimFor(int eye, lensfit::Rim& out);
// Whether what lies over an eye's whole picture is laid about straight ahead while the pictures are off-centre, by whatever word (weapon.txt "lensfit"'s third number).
bool WholeAhead();

}  // namespace lensfitrun
