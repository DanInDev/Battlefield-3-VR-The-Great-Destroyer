#pragma once
// The held gun knocks on what it hits (gunknock.h: weapon.txt "gunknock 0/1 [log] [volume]", "landground 0/1"), in the game: solidrun.cpp's rays in, the
// game's own recordings (sounds.h) and a tap in the hands (input::Buzz) out.

#include <initializer_list>

#include "loose.h"
#include "solid.h"
#include "solidhold.h"
#include "solidrun.h"

namespace gunknock {

// The reader's: the whole file's text ("" none). (gunknock.h's Taken: whether a line is one of these words'.)
void ReadWords(const char* text);
bool TakenLine(const char* line);

// solidrun.cpp's, once a frame, the gun and the hands stepped: what touches now. at: where each hand is to the gun.
void Step(const solid::World& w, const solid::FrameIn& f, const solidrun::HandIn hands[2], const solidhold::Beside& at);

// What's let go of (hands.cpp StepLoose): what is under each thing on its way down, asked ahead; and, for one that has just hit the ground at `at` (the arms'
// space), that ground by its recordings' word ("dirt", "tarmac", "grass", "metal", "wood") and their pitch on it. `as`: what it was called before.
void Fall(const loose::Result& r, const int* origin);
const char* LandsOn(int id, const float* at, const int* origin, const char* as, float& pitch);

}  // namespace gunknock
