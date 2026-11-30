#pragma once
// weapon.txt's reader (skin.cpp's ReadWeaponSelection) gives each line to the first word of its chain found in it, std::strstr's way: a word inside
// another word is found there too. The test word "xhold" (a test's X held) is inside "fxhold" (the per-eye effects' A/B): early in the chain, it took
// every "fxhold 1" as a test's X held, and fxhold stayed off (the review of 2026-11-25). WordAt finds a word only where it stands alone: at the line's
// start or after a character that is neither a letter nor a digit, and followed by one that is neither (or the line's end). Header only:
// tools/weaponwordstest.cpp runs it, and checks that every word of the reader's chain is taken by its own handler.

#include <cstring>

namespace weaponwords {

inline bool WordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// Where word stands alone in line, or null (null line or an empty word: null).
inline const char* WordAt(const char* line, const char* word) {
    if (!line || !word || !*word)
        return nullptr;
    const size_t n = std::strlen(word);
    for (const char* at = std::strstr(line, word); at; at = std::strstr(at + 1, word))
        if ((at == line || !WordChar(at[-1])) && !WordChar(at[n]))
            return at;
    return nullptr;
}

}  // namespace weaponwords
