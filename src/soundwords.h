#pragma once

// The sounds' own words of weapon.txt ("soundsinside", "handsounds"): each line of the word taken out of the whole text before the reader's chain sees it
// ("sound", a word of that chain, is inside both). Pure.

#include <cstring>

#include "weaponwords.h"

namespace soundwords {

// Every line the word stands alone in: given to `take` (what follows the word on it, ended there), then taken out when `cut`. How many there were.
template <class Take>
int Lines(char* text, const char* word, bool cut, Take take) {
    int found = 0;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        char* const next = end ? end + 1 : line + std::strlen(line);
        const char kept = *next;
        *next = 0;
        const char* const at = weaponwords::WordAt(line, word);
        if (at)
            take(at + std::strlen(word)), ++found;
        *next = kept;
        if (at && cut)
            std::memmove(line, next, std::strlen(next) + 1);
        else
            line = next;
    }
    return found;
}

}  // namespace soundwords
