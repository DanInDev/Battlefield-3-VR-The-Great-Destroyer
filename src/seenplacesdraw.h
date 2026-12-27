#pragma once
// The looks at an eye's own depth for seenplaces.h: 64 places over each cell of each patch asked, counted by a compute shader into a few hundred numbers of the mod's own,
// copied, and read when the card has them (DO_NOT_WAIT): never a wait. No game calls: tools/seenplacestest.cpp draws with it on the software device.
#include <d3d11.h>

#include "seenplacesdesk.h"

namespace gripicon {
struct Camera;
}

namespace seenplacesdraw {

// The shader compiled (once, on a thread of its own); why: said once it can't be.
void Start();
bool Ready(ID3D11Device* device, const char** why = nullptr);
// One eye's picture, its depth still its own. False: not looked at (why then says).
bool Look(ID3D11DeviceContext* ctx, int eye, const gripicon::Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane, const seenplaces::Asked& asked, const char** why = nullptr);
// The oldest look the card has done: true, and it's in out (pictures: how many looks ago it was made).
bool Back(ID3D11DeviceContext* ctx, seenplaces::Looked& out, int* looksAgo = nullptr);
void Release();

}  // namespace seenplacesdraw
