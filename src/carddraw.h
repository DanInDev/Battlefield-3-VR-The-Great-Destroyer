#pragma once
// The cards (cardshow.h) on the graphics card: each painted once on a thread of its own (cardart.h, 5 layers), then one draw for each eye that lays the layers
// over each other as the moment of the animation has them. Pictures are asked for by what they show and kept for the next time, four of them.

#include <d3d11.h>

#include "cardart.h"
#include "cardkeys.h"

namespace carddraw {

struct Item {
    int picture = -1;
    float alpha = 0.0f;
    cardart::Sprites sprites;
    float corners[2][4][4] = {};  // each eye's, the canvas's left top, right top, left bottom, right bottom
    bool in[2] = {};
};
constexpr int kMost = 2;  // a card, and the one it takes the place of

void Start();  // the thread, once
// The picture's number once it's painted; -1: not yet; -2: it can't be made.
int Ask(cardkeys::Family family, cardshow::Act act, const char* words);
// Its layers go onto the card one a frame (a whole one at once would cost that frame some milliseconds): true once all are there, and it can be drawn. The render
// thread's, after Ready.
bool Prepare(ID3D11DeviceContext* ctx, int picture);
// What its animation needs to know. False: not a painted one.
bool About(int picture, cardkeys::Key& key, cardart::Spot& spot, int& side);
float PaintedIn(int picture);  // s

// The shaders and states made on this device. why: said once they can't be.
bool Ready(ID3D11Device* device, const char** why);
// False: nothing was drawn (the window isn't both eyes' pictures side by side, or can't be drawn into; none of the items can be seen).
bool Draw(ID3D11DeviceContext* ctx, ID3D11Texture2D* window, const Item* items, int count);
void Release();

}  // namespace carddraw
