// The bots' difficulties on the launcher's Host page (#113): the names server\bot-difficulty.txt has, in order, and the button's step through
// them. The settings themselves are only in that file: vu-server.ps1 difficulty <level> sets them (botlevelstest checks the two agree).
#pragma once

#include <cstring>

namespace botlevels {

constexpr const char* kLevels[] = {"peaceful", "easy", "medium", "hard", "extreme"};
constexpr int kCount = static_cast<int>(sizeof(kLevels) / sizeof(kLevels[0]));

// The level by its name (any case), -1 not one.
inline int Find(const char* name) {
    if (!name)
        return -1;
    for (int i = 0; i < kCount; ++i)
        if (_stricmp(name, kLevels[i]) == 0)
            return i;
    return -1;
}

// The button's next level: from none (-1) the first, after the last the first again.
inline int Next(int level) { return level < 0 || level + 1 >= kCount ? 0 : level + 1; }

// What the button says: "Bots: easy", "Bots: as set" with none chosen on this instance.
inline const char* Label(int level) {
    static const char* const kLabels[] = {"Bots: peaceful", "Bots: easy", "Bots: medium", "Bots: hard", "Bots: extreme"};
    return level >= 0 && level < kCount ? kLabels[level] : "Bots: as set";
}

}  // namespace botlevels
