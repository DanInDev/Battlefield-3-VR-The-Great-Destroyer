#pragma once
// The grip icon drawn (gripicon.h has the rules, gripiconart.h the picture): one quad an icon and an eye, straight into the window's own picture, everything on
// it worked out in one pass of the pixel shader. The player's hands are kept over it by a small mask made from each eye's own depth as its picture goes out.
// Its textures and shaders are made once, on a thread of its own, from code alone (no picture file). No other call of the mod's: tools/gripicontest.cpp runs it
// on Windows' software device.

#include <d3d11.h>

#include "gripicon.h"

namespace gripicondraw {

constexpr int kMost = gripicon::kMostPrompts + 1;
struct Item {
    gripicon::Look look;
    gripicon::Button button = gripicon::Button::kGrip;
    gripicon::Kind kind = gripicon::Kind::kOnce;
    int sentence = -1;             // Sentence's number (-1 none)
    float sentenceShare = 0.0f;
    bool in[2] = {};               // seen by the eye (its corners all before it)
    float corners[2][4][4] = {};   // in each eye's own picture, clip space, for the box below
};
// The piece of the drawing an icon's quad shows: left, top, right, bottom, its units.
inline constexpr float kBox[4] = {-330.0f, -225.0f, 330.0f, 350.0f};

// The making of it begun, once (a thread of its own, about a third of a second).
void Start();
// Its textures and shaders made on this device, as soon as Start's work is done: false till then, and for good if anything failed (*why then). Render thread.
bool Ready(ID3D11Device* device, const char** why = nullptr);
// Words of the game's to stand under an icon: a number to draw them by, made on that thread as they're first asked for (a picture or two later). Any thread.
int Sentence(const wchar_t* words);
// Words nobody has asked for, kept or drawn for a minute let their texture and their number go (Tidy; Draw calls it every 5 s): the prompt that has a number
// keeps it, drawn or not. now: GetTickCount64. Tidy on the render thread.
void Keep(int number, unsigned long long now);
void Tidy(unsigned long long now);

// An eye's picture is finished and its depth still as it was drawn: the mask of what is the player's own (nearer than `hands` metres) where the items are.
// near, k: the depth's own (distance = near / (k - depth)). False: no mask made (its depth not one that can be read); drawn without then.
bool Mask(ID3D11DeviceContext* ctx, int eye, const Item* items, int count, ID3D11Texture2D* depth, float nearPlane, float k, float hands);
// Both eyes' icons into the window's picture (two squares side by side), over all that's there. Uses the masks made since the last Draw.
void Draw(ID3D11DeviceContext* ctx, ID3D11Texture2D* window, const Item* items, int count);
// The masks made so far this picture (for the log).
int Masks();
void Release();
// How strong the dark close round the words and the arrow is (1; the test's 0: none, the drawing as it was chosen on its dark ground).
extern float g_shade;

}  // namespace gripicondraw
