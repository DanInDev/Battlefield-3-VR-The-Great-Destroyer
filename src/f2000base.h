#pragma once
// The F2000's magazine held by its base (the owner, 2026-12-17, after the headset: "entirely held from the bottom base of the magazine ... not from the
// sides"; its magazine sits deep in the stock, "only a little bit is left" to hold): three hands to choose among, all from the game's own soldier, by
// weapon.txt "f2000base <0-3>" (no line: 3, the owner's pick; 0: the hold as it was, src/magposes/f2000.h, exactly). Only with the F2000 the mod's ("f2000 1").
//   1  the game's own hand, as its recorded reload carries and seats the fresh magazine (F2000_partial_gloves.bin, 5.969 s; the same from 5.27 to 6.20 s)
//   2  the MP7's base hold (src/magposes/mp7.h, the game's own from the MP7's reload), opened for the F2000's bigger magazine
//   3  the best of both: the owner's pick from the three's pictures (2026-12-22, 01:03: "the best of both"), on for everyone
// How each was made and measured: docs/research/f2000-base.md; the pictures: build\fits\f2000base_1221.

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "handpose.h"
#include "magpick.h"
#include "weaponwords.h"

namespace magposes {
#include "magposes/f2000_base1.h"
#include "magposes/f2000_base2.h"
#include "magposes/f2000_base3.h"
}  // namespace magposes

namespace f2000base {

// Which one with no "f2000base" line in weapon.txt (and with no weapon.txt): the owner's pick. The one place it's set.
inline constexpr int kDefault = 3;

inline constexpr magpick::Pick kPicks[] = {
    {magposes::kF2000Base1Hold, magposes::kF2000Base1Fingers, "the game's own hand, from its reload (beside the base, no palm under it)"},
    {magposes::kF2000Base2Hold, magposes::kF2000Base2Fingers, "the MP7's base hold, sized for it"},
    {magposes::kF2000Base3Hold, magposes::kF2000Base3Fingers, "the best of both"},
};
inline constexpr int kCount = static_cast<int>(sizeof(kPicks) / sizeof(kPicks[0]));

// "f2000base <n>": true when the line has the word standing alone (the word alone: the first); a number past what there is is 0.
inline bool Parse(const char* line, int& pick) {
    const char* at = weaponwords::WordAt(line, "f2000base");
    if (!at)
        return false;
    pick = 1;
    sscanf_s(at + 9, "%d", &pick);
    if (pick < 0 || pick > kCount)
        pick = 0;
    return true;
}

// Sets it; says the log's line into out (false: nothing changed, nothing to say).
inline bool Set(int pick, char* out, size_t size) {
    pick = pick >= 1 && pick <= kCount ? pick : 0;
    if (magpick::g_on.exchange(pick) == pick)
        return false;
    if (pick)
        std::snprintf(out, size, "Held gun: the F2000's magazine held by its base, hand %d of %d: %s (weapon.txt f2000base %d%s; with f2000 1)", pick, kCount,
                      kPicks[pick - 1].what, pick, pick == kDefault ? ", or no line: the default" : "");
    else
        std::snprintf(out, size, "Held gun: the F2000's magazine held as before (weapon.txt f2000base 0%s)", kDefault == 0 ? ", or no line: the default" : "");
    return true;
}

}  // namespace f2000base
