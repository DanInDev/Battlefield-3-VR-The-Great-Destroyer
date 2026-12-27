#pragma once
// The tips and the plain words drawn (tutorial.h has the rules, tutorialart.h the pictures), as gripicondraw does its icons: one quad a picture and an eye,
// straight into the window's own picture, whatever the player holds nearer than it kept over it by a small mask made from each eye's own depth.
// Every picture is made once, on a thread of its own, from code and Windows' own letters. No other call of the mod's: tools/tutorialtest.cpp runs it on
// Windows' software device.

#include <d3d11.h>

#include "tutorialart.h"

namespace tutorialdraw {

constexpr int kMost = 2;           // up at once: a tip and a plain word
struct Item {
    int picture = -1;              // Tip's or Word's number
    float alpha = 0.0f, lit = 0.0f, bright = 0.0f;
    float hands = 0.25f;           // what is nearer to the eyes than this (m) is the player's own and stays over it
    bool in[2] = {};               // seen by the eye (its corners all before it)
    float corners[2][4][4] = {};   // in each eye's own picture, clip space, for the picture's box
};

// The making of them begun, once (a thread of its own). Any thread.
void Start();
// A tip's picture, a plain word's: its number once it is made, -1 till then (asked for by the call). Any thread.
int Tip(const tutorialart::Icon& icon, const char* control, const char* deed);
int Word(const char* text);
// A made picture's box, in the drawing's units, its middle at 0: left, top, right, bottom.
bool Box(int picture, float (&box)[4]);
// Its shaders and states made on this device: false till Start's work is done, and for good if anything failed (*why then). Render thread.
bool Ready(ID3D11Device* device, const char** why = nullptr);
// An eye's picture is finished and its depth still as it was drawn (distance = near / (k - depth)): the mask of the player's own where the items are.
bool Mask(ID3D11DeviceContext* ctx, int eye, const Item* items, int count, ID3D11Texture2D* depth, float nearPlane, float k);
// Both eyes' into the window's picture (two squares side by side), over all that's there. Uses the masks made since the last Draw.
void Draw(ID3D11DeviceContext* ctx, ID3D11Texture2D* window, const Item* items, int count);
int Masks();  // made so far this picture (for the log)
// Windows' own letters for a text: high pixels tall, spaced by extra, with their capitals' middle at the cover's (the tests' and the sheet's too).
bool CoverOf(const char* text, int high, int weight, int extra, tutorialart::Cover& cover);
void Release();

}  // namespace tutorialdraw
