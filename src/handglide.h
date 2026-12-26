#pragma once
// The word for the free hand's ONE rule on exact faces: weapon.txt "handglide 0/1/2 [log]", 2 without a line. 0: palmflat.h with palmslide.h, by its rays, as before. 1: glideride.h.
// 2: glidewhole.h. Both take the faces of the things round the hand (nearfaces.h; the game's own shapes, shapenearrun.h); where those aren't known, 0's rules have the hand.
// Only with "palmflat 1". src/palmflatrun.cpp calls them.

#include <cstring>

namespace handglide {

inline constexpr int kByDefault = 2;  // (seen in the game 2026-12-23 21:47: a car, a crate, the ground)

struct Word {
    int way = kByDefault;
    bool log = false;
};
inline bool Taken(const char* line, Word* to = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "handglide", 9) != 0 || (line[9] != 0 && line[9] != ' ' && line[9] != '\t' && line[9] != '\r' && line[9] != '\n'))
        return false;
    if (to) {
        *to = Word{1, false};
        for (const char* c = line + 9; *c && *c != '\n'; ++c) {
            if (*c >= '0' && *c <= '2')
                to->way = *c - '0';
            if (std::strncmp(c, "log", 3) == 0)
                to->log = true;
        }
    }
    return true;
}
inline Word Read(const char* text) {
    Word w;
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        Taken(line, &w);
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace handglide
