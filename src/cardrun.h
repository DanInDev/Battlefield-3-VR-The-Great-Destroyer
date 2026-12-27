#pragma once
// The cards in the game (cardshow.h: what asks for them; cardkeys.h, cardart.h: what each shows; cardplace.h: where it stands; carddraw.h: the drawing). With
// none asked for, a frame is one flag.

#include <openxr/openxr.h>

#include <atomic>

#include "cardshow.h"

struct ID3D11DeviceContext;
struct IDXGISwapChain;
namespace gripicon {
struct Camera;
}

namespace cardrun {

// weapon.txt's whole text, each time it is read, before its reader's lines (null: no file): its own lines are blanked out.
//   cards 0/1       the pictures of his controller (1, the default, without a line)
//   cardtest N [F]  card N of cardshow.h's list, up as long as the line stands; 100: all of them in turn, five seconds each. F: as on another controller
//                   (0 Steam Frame, 1 Quest, 2 Index, 3 Pico, 4 Vive wands, 5 Windows Mixed Reality, 6 a plain one)
void ReadWords(char* text);
void NoteProfile(const char* path);  // the right hand's controller
// A card of this act can come at all: they are on, and the controller in his hands has a button for it (a Vive wand has no A). Ask before a line or a tip of
// the game's own is left out for one. Any thread.
bool Can(cardshow::Act act);

// Once a frame after hands::Update. head: the head's pose the hands were placed from.
void Step(const XrPosef& head);

extern std::atomic<bool> g_up;
inline bool Up() { return g_up.load(std::memory_order_relaxed); }  // one is up or comes: the eyes' cameras are wanted (gripicon_run.cpp), and no new tip begins (tutorial_run.cpp)
void EyePicture(int picture, const gripicon::Camera& camera);
// Once a finished picture. late: the mod has drawn over the whole of it since (the tank's inside, cabinrun.h), and the card comes on top of that, by the eyes that
// was drawn for: their camera in the room, and the head's turn (x y z w) and place there. Null: by the cameras EyePicture was given.
struct Late {
    const gripicon::Camera* camera;
    float turn[4], head[3];
};
void Present(IDXGISwapChain* swap, const Late* late = nullptr);

}  // namespace cardrun
