#pragma once
// The jet's helmet display drawn where the game aims, for both eyes (src/jethud.h's law, run in the game): Going Hunting's back seat alone
// (mountseat::Jet), weapon.txt "jethud 1", on by default. views.cpp notes each build's eyes, skin.cpp and effects.cpp hand over each draw with the glass's
// index count, and the glass is drawn with a copy of its view constants whose eye stands at the game camera's own place (effects::DrawMovedBy). Whatever
// isn't told as the glass, or can't be placed, is drawn as the game does, and the reason counted (weapon.txt "jethudlog 1": a line a second).

#include <d3d11.h>

#include <atomic>
#include <cstdint>
#include <functional>

#include "jethud.h"
#include "jetseat.h"

namespace jethud {

extern std::atomic<bool> g_active;  // (Active's)

// Each build of the two eye views (views.cpp MakeEyes, the view builder's thread), once the eyes' cameras are where they are drawn from. jet: the
// jet's frame this build's picture was turned by, null when it isn't the jet's picture (any other place, any other seat: nothing is drawn by the
// mod then). gameEye: the game camera's place; gameRows: its rows as the game built them, null when they are the mod's own; scripted: a scripted camera's;
// left, right: the two main cameras (16 floats); gameFov: the game camera's angle top to bottom, 0 when it is the mod's own.
void NoteBuild(const jetseat::Frame* jet, const float* gameEye, const float* gameRows, bool scripted, const float* left, const float* right, float gameFov);

// The jet's picture is being made and the word is on: the hooks' only cost anywhere else.
inline bool Active() { return g_active.load(std::memory_order_relaxed); }
// An indexed draw to be handed to Draw.
inline bool Wants(UINT count, UINT start) { return count == kVisorCount && start == kVisorStart && Active(); }

// Draws it from the game camera's place for its eye. False: not the glass, or it can't be: drawn as the game does (it hasn't drawn). which: the immediate
// (0) or deferred (1) context's functions; draw: the game's own call.
bool Draw(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, UINT instances, const std::function<void()>& draw);

// A 352-byte per-view upload while Active (skin.cpp's, its own copy): the eyes' are kept by their buffer, for a draw whose view another thread uploaded.
void NoteView(ID3D11Resource* buffer, const uint8_t* bytes);

// A pixel shader as the game makes it (shaders.cpp): the vehicles' HUD glass is known by the texture its code names.
void NoteShader(ID3D11PixelShader* ps, const void* code, size_t size);

// weapon.txt (skin.cpp's reader): the words as the whole file has them; said as they change. Any thread.
void SetWords(const Words& words);

// The target boxes, orange marks in the HUD's flat layer, which the game lays over its own camera's picture (weapon.txt "jethudboxes 1", the default, with
// jethud on). In the back seat overlay.cpp takes the HUD's orange off as everywhere and lays it again for each eye where that camera saw it: on its target.
// LayerReady: this frame's glass was drawn for both eyes, so its camera is known (the render thread, from the HUD's first draw on). TakeLayer: the same, with
// each eye's way into the layer, once a frame at its end; ready no more till the next glass.
bool LayerReady();
bool TakeLayer(Layer& out);
// The HUD's orange stays as the game drew it: in the pod's seat, with jethudboxes 2, and in a picture whose glass's camera isn't known.
bool KeepOrange();
// The rest of the HUD at the glass's own depth in the back seat.
float HudDepth(float otherwise);

}  // namespace jethud
