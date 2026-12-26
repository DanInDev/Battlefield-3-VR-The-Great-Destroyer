#pragma once
// nearslab.h in the game: the two halves drawn, its word and its lines. Everything's one relaxed load while the word is off.
#include <d3d11.h>

#include <cstdint>
#include <functional>

namespace nearslab {

// weapon.txt "nearslab 1" (scopewords.h); 2: with a line a second, and gone on with where a draw's view isn't known (a test); 0 off.
void SetWord(int mode);
// Every small upload of a view-projection of 80 bytes (skin.cpp HandleUpload), as it reached the graphics card.
void NoteWorldView(ID3D11Resource* resource, const void* bytes);
// The eye and the held gun as a draw has them (skin.cpp ToArms): when the eye is near enough.
void NoteGun(const float* eye, const float* rifle, const float* other, uint32_t frame);
// skin.cpp NoNearCut: this thread's draws aren't cut at the near plane from here (+1) to there (-1).
void Uncut(int by);
// The word on and the eye near the held gun, this frame: asked before Draw.
bool Near();
// One of the held gun's draws, in its two halves: true when done. Otherwise the caller draws it as ever.
bool Draw(int which, ID3D11DeviceContext* ctx, const std::function<void()>& draw);

}  // namespace nearslab
