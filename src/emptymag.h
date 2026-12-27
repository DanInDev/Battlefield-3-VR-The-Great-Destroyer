#pragma once
// An empty magazine or belt box pulled off the gun by hand stays off (weapon.txt "emptystays", on by default). The magnet that takes a fresh one home from
// near the well took the old one too: the PKP's empty box, 12 cm off and the hand on its way down with it, went home by itself twice in a row (2026-12-22).
// So one pulled off with no rounds in it isn't taken home again before it has been this far from its seat, in one go in the hand: brought back from there
// it goes in as ever (on purpose), let go of it falls, near the gun or not, as every magazine let go of does. One with rounds in it, and every fresh one,
// is as before: no snap distance is changed. Pure: handmag.cpp and pouch.cpp ask it, tools/emptymagtest.cpp runs it.

#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace emptymag {

constexpr bool kOnByDefault = true;
constexpr float kAway = 0.25f;  // m

class Hold {
public:
    void PulledOut() { off_ = true, away_ = said_ = false; }  // the seated one, by this hand
    void Fresh() { off_ = false; }                            // another one: from the belly, out of the air
    // Whether it stays in the hand, a magnet or a well in reach or not. empty: no rounds in the one pulled out (and the word on). apart: from its seat, m.
    bool Stays(bool empty, float apart) {
        if (off_ && apart >= kAway)
            away_ = true;
        return off_ && !away_ && empty;
    }
    // ... once for each: it would have gone home here (for the log).
    bool Said() {
        const bool first = !said_;
        said_ = true;
        return first;
    }

private:
    bool off_ = false, away_ = false, said_ = false;
};

// weapon.txt "emptystays 0/1". A line that isn't it: false.
inline bool Line(const char* line, bool& on) {
    const char* const at = weaponwords::WordAt(line, "emptystays");
    if (!at)
        return false;
    int v = 1;
    on = std::sscanf(at + std::strlen("emptystays"), "%d", &v) != 1 || v != 0;
    return true;
}

}  // namespace emptymag
