#pragma once
// The thumbs up (thumbsup.h) in the game: weapon.txt "thumbsup 0/1" (on without a line), its share for each hand once a picture, and its pose given to that
// hand's fingers wherever hands.cpp poses a free one.

#include <openxr/openxr.h>

namespace handpose {
struct Fingers;
}

namespace thumbsuprun {

void ReadWords(char* text);  // its line taken out of weapon.txt's text ("" with no file)

// Once a picture before any hand is posed. empty: that hand has nothing in it and is on nothing; grip: its controller's own grip pose in the room, null: not seen.
void Step(const bool empty[2], const XrPosef* const grip[2], const float pull[2], const float squeeze[2], float seconds);
// A free hand's fingers (0 the left, 1 the right) onto the thumbs up, by how much of them is its own.
void Fingers(int side, handpose::Fingers& fingers, float by);
float Up(int side);     // how far up its thumb's side points (1 straight up; -1 with its controller not seen)
float Share(int side);  // how much of it is shown now
bool Signs(int side);   // its fist and its thumb make it, whatever that hand is on
bool On();

}  // namespace thumbsuprun
