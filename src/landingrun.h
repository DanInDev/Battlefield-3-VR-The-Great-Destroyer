#pragma once
// What is let go of lands on what is there, in the game: landing.h's rules round loose::Step, with the game's own rays (ground::Way), and the proof of it,
// "dropgrid" (docs/research/landing.md). weapon.txt: "landing 0/1" (on without a line; 0: as before it, the ground straight under each thing's middle),
// "landinglog 0/1" (each thing put anywhere, said), "groundcoarse 0/1" (without a line on and off with "landing"; ground.h), "dropgrid N" (24 magazines round
// the soldier, again for each new N). Each can be written while things lie and fall.

#include "loose.h"

namespace landingrun {

// The reader's: the whole file's text ("" none), and whether a line is one of these words', for the chain to pass over.
void ReadWords(const char* text);
bool Taken(const char* line);

// hands.cpp's, round loose::Step, the frame's starts made: feet, the guess of the ground where no ray's answer is known (hands.cpp SoldierFloor).
void Before(loose::Frame& f, loose::FloorFn feet);
void After(const loose::Result& r, loose::Frame& f);
// Another level, a new life: all forgotten, what this one's let-gos came to said.
void LetGo();

// A body a hand lets go of that flies by its own rules (the grenade's drawn copy): moved (its place in body, the world's) to the near side of what the hand
// is through, by its radius. True when it was.
bool OutOfHand(int side, float* body, const float* centre, float radius);

}  // namespace landingrun
