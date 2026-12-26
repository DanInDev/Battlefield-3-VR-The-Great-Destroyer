#pragma once
// Flat pictures standing in the room drawn into the eyes' pictures, as the headset's own compositor lays its quad layers over them: for the frames nothing is
// handed to a headset (films, tests, the offline pictures) and for the window on the monitor. src/vrmenu.cpp and tools/vrmenutest.cpp.

#include <d3d11.h>

#include "menulaser.h"

namespace quaddraw {

struct Eye {
    menulaser::Vec at;
    menulaser::Turn turn;
    float left, right, up, down;  // its field's tangents (left and down below zero)
    D3D11_VIEWPORT port;          // its part of the target
};
struct Quad {
    ID3D11ShaderResourceView* picture = nullptr;
    menulaser::Sheet sheet;
    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;  // the part of the picture
    bool opaque = false;  // its alpha not read
};
// In the order given, one over the other; the picture's colours already times its alpha. The context's state is put back. False: couldn't be drawn.
bool Draw(ID3D11Device* device, ID3D11Texture2D* target, const Eye* eyes, int eyeCount, const Quad* quads, int quadCount);
// One part of a picture stretched over the whole target.
bool Flat(ID3D11Device* device, ID3D11Texture2D* target, ID3D11ShaderResourceView* picture, float u0, float v0, float u1, float v1);
// A point of the room in an eye's part of the target, in the target's pixels (false: behind it).
bool Project(const Eye& eye, const menulaser::Vec& p, float& x, float& y);

}  // namespace quaddraw
