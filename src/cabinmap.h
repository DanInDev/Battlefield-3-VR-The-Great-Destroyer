#pragma once

// The marks on the cabin's lower monitor (docs/research/tank-cabin.md): the squad, the other friends and the enemies round the own tank, read from the game's
// own lists as the mod already reads them, never guessed (cabinmen.h: what is read, and what is left out). Offline test: cabinmaptest.

#include "cabintypes.h"

namespace cabinmap {

// This frame's marks into `out` (at most `most`), as seen from `own` (the own tank's place in the world) with `ahead` its straight ahead there (level, a
// unit). How many. 0 whenever the lists can't be read. From one thread only (the drawing one's), every picture if wanted: the game's list is looked at ten
// times a second, and in between the places it had are turned as the tank turns and drives.
int Blips(const float* own, const float* ahead, cabin::Blip* out, int most);

// What is left of the own tank's life, 0 to 1, as the game's own bar has it, from the last look at the list (so only while Blips is asked). False: it can't be
// told, and nothing is to be made of it.
bool OwnLife(float& share);

}  // namespace cabinmap
