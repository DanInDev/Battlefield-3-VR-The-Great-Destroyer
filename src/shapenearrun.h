#pragma once
// Every solid face round a place, out of the game's own physics shapes in its memory (nearfaces.h): only read, no call of the game's. weapon.txt "shapenear 0/1/2 [seen] [log]".

#include "nearfaces.h"

namespace ground {
struct FanAnswer;
}

namespace shapenearrun {

void ReadWords(const char* text);
bool Taken(const char* line);
bool On();

// The faces within `radius` of `middle` (the world less `origin`). `s` is the asker's own, kept from one picture to the next: left as it is while nothing there changed (its serial the
// same), else filled anew and joined (nearfaces::Join). False: not everything solid there is known by its faces (not looked through yet, a shape that can't be read, a floor only the coarse shapes
// have, a shape nothing is drawn of): the hand is its rays', whatever `s` holds. hands::Update's thread.
bool Round(int side, const int origin[3], const float middle[3], float radius, nearfaces::Near& s);

// Before Round, each picture: that side's shoulder and the real palm (the world less `origin`): what the game's physics doesn't know (solidprops.h) and he's in himself isn't there for his hands.
// Anew, after it, once: such a piece is there again and that hand still in it, so the hand begins anew.
void His(int side, const float* shoulder, const float* palm, const int origin[3]);
bool Anew(int side);

// What the hands' and the gun's rays met: the floors only the coarse shapes have are known by them; and "shapenear 2", the proof: each against the faces read here, said once a second. The same
// thread.
void Answered(const ground::FanAnswer& a);

}  // namespace shapenearrun
