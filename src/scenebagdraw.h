#pragma once
// The dark of the bag drawn (scenebag.h has the rule). As an eye's picture goes out, a mask of it from that eye's own depth; with both eyes' pictures on the window, black over them by the
// two masks, before the HUD. No call of the mod's but the log: tools/scenebagtest.cpp runs it on Windows' software device.

#include <d3d11.h>

namespace scenebagdraw {

// The shaders made from their words, once, on a thread of its own (some tens of milliseconds).
void Start();
// Shaders and states on this device, once Start's work is done: false till then, and for good if anything failed (*why then). Render thread.
bool Ready(ID3D11Device* device, const char** why = nullptr);

struct Eye {
    float window[2] = {1.0f, 1.0f};  // the half picture's tangents: across, up
    float off[2] = {};               // the window moved (gripicon.h Camera::off)
    float up[3] = {0.0f, 1.0f, 0.0f};  // the level's up along the eye's right, up and back
    float near_ = 0.0f, k = 0.0f;    // the depth's own: distance along the look = near_ / (k - depth)
    float cut = 0.0f;                // the dark's lower edge, degrees over the level
};
// An eye's mask. depth null, or none that can be read: by the level alone, near things dark too. False: none made.
bool Mask(ID3D11DeviceContext* ctx, int eye, const Eye& e, ID3D11Texture2D* depth);
// Black over the window bound now (two eyes side by side) by the masks made since the last call; whole: an eye with no mask is black all over; halves: 1 the left eye's, 2 the right eye's, 3 both, the
// other's mask kept for its own call. The state after it as before. False: nothing drawn.
bool Lay(ID3D11DeviceContext* ctx, bool whole = false, int halves = 3);
// The depth last read is gone (the test's: another may come to stand where it stood).
void ForgetDepth();
void Release();

}  // namespace scenebagdraw
