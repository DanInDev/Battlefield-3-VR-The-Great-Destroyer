#pragma once
// weapon.txt's words for the old faults put right on 2026-12-21, each live at the next read; with no line "levelfixes 1" and "unseenhands 1", the others off:
//   "levelfixes 1"   Operation Swordbreaker's laundry street door opened the game's own way once the fist fight is over (levelfix.h); 2: also the
//                    bridge fight's six run-once triggers (the stairs, the exit, the corridor, the street's squad, its crossing, the walkway's hold) fired the
//                    game's own way when one stays on 1.5 s after the player's feet were in it
//   "pouchshade 1"   the M249's cloth pouch off the gun without the gun's shadow painted into its top (pouchshade.h)
//   "unseenhands 1"  a hand whose controller is lost not drawn, nor the gun it holds (unseen.h; 2 to 4: the stand-in's films)
//   "fardetail 1"    far models and ground picked finer in the eyes (fardetail.h; 1.25 to 2.3: how many times)
// A word counts only where it stands alone (weaponwords.h); its line is blanked in the text, so no other word of the reader's chain is found in it.
// Header only but for ReadWords (oldfaults.cpp), which hands the words out: tools/oldfaultstest.cpp runs it.

#include <cstdlib>
#include <cstring>

#include "weaponwords.h"

namespace oldfaults {

struct Words {
    int levelFixes = 0;       // levelfix.h's kOnByDefault, handed in by ReadWords; 1 the door, 2 its triggers too
    float pouchShade = 0.0f;  // pouchshade.h's
    int unseenHands = 0;      // unseen.h's
    float farDetail = 0.0f;   // fardetail.h's
};

// The number after a word standing alone in the line (none: missing), false when the word isn't there.
inline bool Take(const char* line, const char* word, float missing, float& value) {
    const char* at = weaponwords::WordAt(line, word);
    if (!at)
        return false;
    const char* number = at + std::strlen(word);
    char* end = nullptr;
    const float v = std::strtof(number, &end);
    value = end == number ? missing : v;
    return true;
}

// One line: true when it was one of these words'.
inline bool Line(const char* line, Words& w) {
    float v = 0.0f;
    if (Take(line, "levelfixes", 1.0f, v))
        return w.levelFixes = v >= 2.0f ? 2 : v != 0.0f, true;
    if (Take(line, "pouchshade", 1.0f, v))
        return w.pouchShade = v, true;
    if (Take(line, "unseenhands", 1.0f, v))
        return w.unseenHands = static_cast<int>(v), true;
    if (Take(line, "fardetail", 1.0f, v))
        return w.farDetail = v, true;
    return false;
}

// The whole text, line by line, each taken line blanked (its newline kept). defaults: what a word is without its line.
inline Words TakeLines(char* text, const Words& defaults) {
    Words w = defaults;
    for (char* line = text; line && *line;) {
        char* end = line + std::strcspn(line, "\r\n");
        const char kept = *end;
        *end = 0;
        const bool taken = Line(line, w);
        *end = kept;
        if (taken)
            std::memset(line, ' ', static_cast<size_t>(end - line));
        line = end + std::strspn(end, "\r\n");
    }
    return w;
}

// weapon.txt's text as read (null: no file), its lines of these words taken out (skin.cpp's reader, the render thread).
void ReadWords(char* text);

}  // namespace oldfaults
