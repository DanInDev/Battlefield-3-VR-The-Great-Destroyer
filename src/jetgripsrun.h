#pragma once
// The jet's stick and grab handles by hand in the game (src/jetgrips.h; docs/research/jet-grips.md). weapon.txt "jetgrips 0/1" (1 without a line).

#include "jetseat.h"

namespace handpose {
struct Fingers;
}

namespace jetgripsrun {

void ReadWords(char* text);  // the whole file's text, its own lines taken out (null: no file)
bool On();

// One build of the back seat's picture (views.cpp's MakeEyes, the player's own camera): the picture's eye stands at gameEye + move in the world, the head at `head`
// in the room (x right, y up, z back). Says where the room stands in the jet.
void NoteEye(const jetseat::Frame& jet, const float* gameEye, const float* move, const float* head, bool scripted);

// Where the room stands in the jet, as last said (jetgrips::IntoMesh's shift); false: never yet.
bool RoomShift(float* shift);

// One hand of the back seat, once a picture (hands.cpp's SeatHandsStep, the drawing thread): its glove's place in the room by the controller, put on what it holds.
void Hand(int side, float squeeze, float seconds, float* glove);
void Fingers(int side, handpose::Fingers& fingers);  // ... and its fingers round it
bool Holding(int side);                               // on the stick or a handle now, or still coming off it
// The stick as it's tilted (right, ahead: -1 to 1); false with no hand on it. It steers nothing.
bool Stick(float& right, float& ahead);

}  // namespace jetgripsrun
