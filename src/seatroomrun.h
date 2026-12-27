#pragma once
// The game's side of src/seatroom.h (the head never through a seat's glass or metal), on the view builder's thread; docs/research/seat-rooms.md.

#include "jetseat.h"

namespace seatroomrun {

// weapon.txt's reader (skin.cpp), with the file's whole text (null: no file): "seatroom", "seatroomlog", said as they change.
void ReadWords(char* text);

// One build of a picture made in a vehicle's frame (views.cpp's MakeEyes, the jet's back seat): from the game's camera (gameEye, the world) the picture's eye
// stands at seatMove (the world), and `head` is the head's place in the room (x right, y up, z back, metres), which goes on top. rows: the main camera as
// turned to the head (16 floats). move: the whole move from the game's camera, as jetseat::HeadOffset had it; written anew where the seat has a room.
void Hold(const jetseat::Frame& vehicle, const float* gameEye, const float* seatMove, const float* head, const float* rows, float fov, float* move);

// One build at a mounted gun (MakeEyes, the cameras at the gunner's own eye): move, the head's as headmove.h has it (the world), written anew where the gun or
// the hull is in its way (gunroom.h). gameRows: the game's camera's own right, up and back of this build, null when they aren't; rows: the main camera as turned.
void AtGun(const float* gameEye, const float* gameRows, const float* seatEye, const float* rows, float fov, float* move);

}  // namespace seatroomrun
