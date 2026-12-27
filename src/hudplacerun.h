#pragma once
// hudplace.h's rules at work on the game's draws (weapon.txt "hudplace"): overlay.cpp asks Place where each HUD draw goes. The Direct3D side only: no hook
// and no read of the game here (hudgame.cpp has those), so tools/overlaytest.cpp runs it.

#include <d3d11.h>

#include <atomic>
#include <cstdint>

#include "hudplace.h"

namespace hudplace {

// What the words want: the HUD's draws placed, the count in the gun, the world's tags read.
enum : int { kWantsDraws = 1, kWantsCount = 2, kWantsTags = 4 };
namespace detail {
extern std::atomic<int> g_wants;
}
inline int Wants() { return detail::g_wants.load(std::memory_order_relaxed); }
// The draws' side on: one atomic read, all that is done of it while it's off.
inline bool On() { return (Wants() & kWantsDraws) != 0; }
// None of the game's HUD drawn for `ms` though it was before: a death's MISSION FAILED, a menu, a scene, a load. False with nothing placed yet, or off.
bool HudGone(unsigned ms);

// weapon.txt's words, at each read of it (drawing thread).
void SetWords(const Words& w);
Words CurrentWords();
// Once a Present, from the game's side: the jet, a scripted scene, on foot, the tag hooks in.
void SetPlay(const Play& p);
// A tag the game placed (its own thread): kept for the draws of the next moments.
void AddTag(const Tag& t, float wide, float high);

// skin.cpp's Unmap: a constant buffer the game filled (data: a copy that can be read). Only while On().
void NoteUpload(const void* resource, const void* data, uint32_t size, bool fresh);
// overlay::NewFrame's.
void NewFrame();

// The size of a draw's first texture: width << 16 | height (overlay.cpp's).
using TextureFn = uint32_t (*)(ID3D11DeviceContext* ctx, DXGI_FORMAT* format);
struct Pair {
    eyefx::Viewport eye[2] = {};  // on the window: the left eye's, the right eye's
    What what = What::kAsBefore;  // kOut: it isn't to be drawn at all (eye isn't set)
    int panel = -1;
};
// Where a HUD draw goes in each eye: false, as before. blurred: how many of the frame's eye pictures were a menu's blur; soldier: the player has one.
bool Place(ID3D11DeviceContext* ctx, uint64_t ps, uint32_t count, float eyePixels, int blurred, bool soldier, TextureFn texture, Pair& out);
// Where this frame's corner panels are on the window (the ammo's and the compass's, each eye): how many of out's four. Their colours are the HUD's own: not
// to be cut by the orange markers' taking off beside them.
int CornerBoxes(eyefx::Rect out[4]);

}  // namespace hudplace
