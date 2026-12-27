#pragma once
// weapon.txt "loosegrab 1" at the small things the game moves (src/loosethings.h): what the hands' rays met of them. It only reads.

#include "ground.h"
#include "loosethings.h"

namespace loosethingsrun {

// The solid world's rays are back (palmflatrun.cpp, the thread that steps the hands).
void Answered(const ground::FanAnswer& a);
// Those by the hands, where they are this frame; null with the word off, or none.
const loosethings::Known* Near(unsigned long long now);
// An answer cast at that time as it would be now, the thing it met having gone on since (moved: where to put it). Any other's as it is.
const ground::SweepHit& Now(const ground::SweepHit& hit, unsigned long long at, ground::SweepHit& moved);

}  // namespace loosethingsrun
