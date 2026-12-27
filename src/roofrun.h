#pragma once
// The Abrams' roof .50 in the game (roofgun.h has the seat, the law and why; docs/research/roof-gun.md the numbers): the seat told each frame, the tank's
// frame and the ring read at each view build, the gun steered by the hands through the mouse, the player's own hands beside the game's own on the grips.
//
// Hooked in by single lines: mountseat.cpp (the seat's state, so every gate of mountgun::Quiet holds here as on the Humvee's gun; the view; the fire),
// views.cpp (the eye by each build), hands.cpp (the free hands), skin.cpp (the arms' draws; weapon.txt), xr_runtime.cpp and camera.cpp not at all.
// weapon.txt: "roofgun 0" off (as before it), "rooflog 1" a line a second in the seat, "roofplace a b c [d e f]" the grips and the eye moved (roofgun.h).

#include <cstdint>

#include "mountgun.h"
#include "mountseat.h"
#include "seathands.h"

namespace heldarms {
struct Body;  // (heldarms.h)
}

namespace roofrun {

// Each frame on the render thread (mountseat::Frame): the seat as read, and the vehicle's address.
void Frame(const mountgun::SeatRead& read, uint32_t vehicle);
// At the roof gun, or in Fear No Evil's quiet seat (entry 2). Any thread.
bool AtGun();
bool InSeat();
bool Holding(int side);  // that hand has a grip of the gun
// Which of roofgun::kMounts he's at (-1: none), and that gun's own frame (x left, y up, z along the barrel, from its pivot) in the room as the last picture's build had it: 3x4 rows.
// False with no gun's seat or no such build. The hands' thread, before the frame's hands are made.
bool GunInRoom(float* gun, int& mount);
const char* Vehicle();   // the mesh's name of the vehicle whose gun he is at; null: at none
// The mount's state with these seats in it: the gun's (kGun), the quiet seat a climb-in's (everything quiet, the picture the game's camera's); else as given.
mountgun::State With(mountgun::State other);

// Each frame on the headset's thread in these seats (mountseat::SeatView): the stick's turn since the last (radians, left positive), the head's place in the
// room; the hands take the gun, the mouse turns it. The view's eye is BuildEye's: what's in the view is for it alone.
mountseat::View SeatView(float stick, const float* head, bool headKnown, bool cutscene);
// The fire (mountseat::FireDown): the trigger of a hand that holds the gun, pulled since it took it.
bool FireDown(const float trigger[2]);

// Each view build on the game's builder thread (views.cpp, after camera::BeginViews): game, the main camera as the game built it; seat and seatEye as
// camera::FrameSeatEye gave them. In another seat both as they are. At the roof gun the tank and the ring read, and the picture's eye for this very build
// (seatEye), true; false with nothing to stand on (a scripted camera's build, the first of a seat): the game's camera's place.
bool BuildEye(const float* game, bool seat, float* seatEye);
// The eye headmove.h's walk goes by: one fixed place while this build's picture is the roof gun's (the tank carries the eye: never a walk of the
// player's), else the one given.
const float* WalkEye(const float* eye);

// The player's own hands this frame (hands.cpp), while at the roof gun; null: none.
void SetHands(const seathands::Hands* hands, const heldarms::Body* body = nullptr);
// The head as each frame of a seat has it (x, y, z, w; pretended: a test's own, which no recenter moves), just before SeatView; and the room placed afresh under
// the head, facing where it looks (turrethold::Room). The headset's thread.
void NoteHead(const float q[4], bool pretended);
void NoteRecentered();
// A draw of the soldier's arms left as the game draws it before Place was asked (turrethands::Left), and the number in the stencil it was drawn with.
void NoteLeft(int why, unsigned stencil);
// The build of the camera one of the gunner's own views was told with, as it is sent (skin.cpp's SeatBody): the game camera's place in it (views::BuiltCameras::gameEye, the same
// floats), the middle between his eyes, their rows. The arms drawn with that view are hung on that build's gun. Null: it was left as the game made it.
void NoteView(uint32_t frame, const float* gameEye, const double* middle, const float* rows);
// One of the soldier's arms' draws at the roof gun (skin.cpp; row: dimaarms::kMarineRows, frame: the frame shown): view, the 352 bytes of per-view
// constants bound to it (null: not known); palette, this draw's own copy of the game's bones (null: not known whole). kOwn: the palette is to be drawn: a
// hand on the gun as the game has it, a free one the player's own, the body folded away.
enum class Way { kGame, kOwn };
Way Place(int row, uint32_t frame, const float* view, float* palette);

// weapon.txt's whole text (null: no file), before its reader goes line by line.
void ReadWords(char* text);

}  // namespace roofrun
