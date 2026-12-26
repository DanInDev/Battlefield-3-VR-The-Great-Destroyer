#pragma once
// gunrumble.h run in the game: which seat he's in, that seat's weapons in the game's memory, their shots each frame, the beats into the controllers
// (input::BuzzBeat). weapon.txt "gunrumble", "gunrumblelog", "gunrumblefrom". docs/research/gun-rumble.md. Render thread.

#include <cstdint>

#include "gunrumble.h"
#include "mountgun.h"

namespace gunrumblerun {

// Each frame, at the end of mountseat::Frame: this frame's read of the seat, the vehicle's address, whether the seat is a gunner's by its row.
void Frame(const mountgun::SeatRead& read, uint32_t vehicle, bool gunner);
void Changed();                // the tank's other gun asked for (only for the shots reckoned from the trigger)
void Read(const char* text);   // weapon.txt whole ("" with no file)
bool Own(const char* line);

}  // namespace gunrumblerun

namespace gunrumble {

// A hand takes a mounted gun's handle (0 left, 1 right): a short clear tap; comes off it: a lighter one. Told twice within a quarter of a second, one is felt.
void Took(int side);
void Left(int side);
// The hands on the handles now, told each frame by the seat that knows (roofrun.cpp, mountseat.cpp): only these feel the gun. Told that none
// does, none feels it. Nothing told for half a second: the squeezed hands, or both where neither is (the seats the game's own arms hold the gun in).
void Holds(bool left, bool right);

}  // namespace gunrumble
