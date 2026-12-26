#pragma once
// The grip icon in the game (weapon.txt "gripicon"; the rules: gripicon.h, the drawing: gripicondraw.h): what gripprompts.cpp's hooks, the grips' step
// (input.cpp), the uploads (skin.cpp), the depth's clears (depth3d.cpp), the eyes' pictures (overlay.cpp) and the Present (xr_runtime.cpp) tell it. With
// "gripicon 0" every one of them is one look at a flag, and nothing of the game's is touched.

#include <atomic>
#include <cstdint>

#include "palmgaprun.h"

struct ID3D11DeviceContext;
struct ID3D11DepthStencilView;
struct ID3D11Texture2D;
struct IDXGISwapChain;

namespace gripprompts {
struct Tag;
}
namespace qte {
struct In;
struct Out;
}
namespace qtewatch {
struct Frame;
}

namespace gripicon {

// weapon.txt's whole text, each time it is read, before its reader's lines (null: no file): its own lines are blanked out. Drawing thread.
void ReadText(char* text);
bool On();  // asked for: gripprompts.cpp's hooks go in for it. Any thread.
bool Words();  // ... and the eyes are drawn (not one flat picture): a prompt left to the game reads GRIP, unless weapon.txt has a "gripprompts 0" of its own

// The game's thread, from gripprompts.cpp's hooks. A prompt of the world (its use point, its id, the ids of its words and of the gun's name, its hold's
// progress, where it stands from the use point, whether it is held; self: the game's own layer of them): true, and the mod draws it: the game is not to.
bool TakeTag(const gripprompts::Tag& t, uint32_t answers, const void* self, uint32_t entity, uint32_t id, uint32_t words, uint32_t name, uint32_t progress,
             uint32_t offset, bool hold);
// A text of the quick-time event's clip: true, and the mod shows it: the game's clip is to get "Reset".
bool TakeEvent(const char* text, uint32_t answers);
void NoteHint(int action);  // a tip's row asks for an action's key ("REPEAT" at Uprising's van)

// The grips' step for a quick-time event as it was made (input.cpp's QteStep), each frame. jump: a jump prompt the grips answer is up (finale.h).
void NoteStep(const qtewatch::Frame& awaited, const qte::In& in, const qte::Out& out, bool jump);

// A quick-time event is up that wants its key again and again ([TAP GRIP]), as the last step had it. Any thread.
bool TapWanted();

// An icon is up: what only its drawing needs is worth looking at.
extern std::atomic<bool> g_watching;
inline bool Watching() { return g_watching.load(std::memory_order_relaxed) || palmgaprun::Wanted(); }  // (... or a hand is at a wall: palmgap.h)
void NoteView(const float* rows, const double* eye);         // a main view's upload: its camera's rows and eye. Any thread.
void NoteClear(ID3D11DepthStencilView* view, unsigned flags);  // a depth cleared. Any thread.
void EyePicture(ID3D11DeviceContext* ctx, int picture);       // an eye's finished picture is going onto the window (0 the left, 1 the right)
// Another's look at each eye's finished picture by the same cameras (own: the very ones this picture was drawn with) and depth; wants: whether it's to be kept up now.
struct Camera;
using EyeStep = void (*)(ID3D11DeviceContext* ctx, int picture, const Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane, bool own);
void AlsoEyes(EyeStep step, bool (*wants)(), int which = 0);  // (which: whose, 0 seenplacesrun.cpp's, 1 scenebagrun.cpp's)
void Present(IDXGISwapChain* swap);                           // the frame is drawn, the HUD on it: the icons go over it. Once a Present.

}  // namespace gripicon
