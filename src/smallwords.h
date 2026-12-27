#pragma once
// weapon.txt's words of the small fixes of 2026-12-21, one row each: "word 1" on, "word 0" off, the word alone on. With no line of its own, or weapon.txt gone,
// each is as its row's `byDefault` says; off, everything is exactly as before it. Read by skin.cpp's ReadWeaponSelection (BeginWords, ReadWord for each line,
// EndWords, which says each one that changed). To put one on for everybody: its row's `byDefault`.
//
// Pure and header only: tools/smallfixestest.cpp runs it.

#include <atomic>
#include <cstdio>

#include "weaponwords.h"

namespace smallwords {

enum Word : int {
    kHandsWait,  // switchframe.h: a switch's new gun waits a frame for its hands
    kDrawBack,   // drawback.h: a draw the game refuses gives the gun he had back
    kLostFall,  // lostfall.h: a magazine whose hand is not seen falls, and what lies is drawn on with neither seen
    kScopeSmoke,  // scopesmoke.h: smoke inside a magnified scope at the picture's full size
    kCuffClose,  // dimacuff.h: Dima's glove cuffs kept on his forearms with the wrist bent hard
    kTossCatch,  // tosscatch.h: a magazine or a grenade tossed from one hand, caught with the other
    kWords
};
struct Row {
    const char* word;
    bool byDefault;
    const char* on;
    const char* off;
};
constexpr Row kRows[kWords] = {
    {"handswait", false, "a weapon switch's new gun waits one frame, drawn nowhere, for the hands made for it: they stay as they were that frame (handswait 1)",
     "a weapon switch's first frame as before, the new gun in the hands made for the old one (handswait 0)"},
    {"drawback", false, "a draw from a holster the game refuses gives the gun the hand had back at once (drawback 1)",
     "a draw the game refuses leaves the hand empty, as before (drawback 0)"},
    {"lostfall", false, "a magazine in a hand not seen for a second falls from where it was, and what lies is drawn on with no controller seen (lostfall 1)",
     "a magazine in a hand not seen for a second is gone, and what lies isn't drawn with no controller seen, as before (lostfall 0)"},
    {"scopesmoke", false, "smoke inside a magnified scope drawn at the scope picture's full size (scopesmoke 1)",
     "smoke inside a magnified scope at half its picture's size, as the game has it (scopesmoke 0)"},
    {"cuffclose", false, "Dima's glove cuffs stay on his forearms with the wrist bent hard (cuffclose 1)",
     "Dima's glove cuffs swing with the hand as his mesh has them, as before (cuffclose 0)"},
    {"tosscatch", true, "a magazine or a grenade (its pin in) tossed from a hand is caught by a grip closing within 12 cm of it; a magazine by either hand with the gun put away (tosscatch 1)",
     "a tossed magazine falls and a grenade let go with its pin in goes back to the chest, as before (tosscatch 0)"},
};

inline std::atomic<bool> g_on[kWords] = {kRows[kHandsWait].byDefault, kRows[kDrawBack].byDefault, kRows[kLostFall].byDefault, kRows[kScopeSmoke].byDefault, kRows[kCuffClose].byDefault, kRows[kTossCatch].byDefault};
inline bool g_read[kWords] = {};  // (the reader's thread alone)

inline bool On(Word w) { return g_on[w].load(std::memory_order_relaxed); }

inline void BeginWords() {
    for (int i = 0; i < kWords; ++i)
        g_read[i] = kRows[i].byDefault;
}
// True: the line is one of these.
inline bool ReadWord(const char* line) {
    for (int i = 0; i < kWords; ++i)
        if (const char* at = weaponwords::WordAt(line, kRows[i].word)) {
            int n = 1;
            const char* p = at;
            while (*p && weaponwords::WordChar(*p))
                ++p;
            if (sscanf_s(p, "%d", &n) != 1)
                n = 1;
            g_read[i] = n != 0;
            return true;
        }
    return false;
}
inline void EndWords(void (*say)(const char*)) {
    for (int i = 0; i < kWords; ++i)
        if (g_on[i].exchange(g_read[i], std::memory_order_relaxed) != g_read[i] && say)
            say(g_read[i] ? kRows[i].on : kRows[i].off);
}

}  // namespace smallwords
