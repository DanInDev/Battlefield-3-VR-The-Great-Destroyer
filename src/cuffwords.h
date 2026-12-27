#pragma once
// The open handcuff's words in weapon.txt, and when its steel clinks (cuffrun.cpp). Pure and header only: tools/cufftest.cpp runs it.

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "cuffpart.h"
#include "weaponwords.h"

namespace cuffwords {

constexpr int kLoud = 35;  // of 100: quiet, small steel near the hand (a guess till the owner has heard it)

struct Words {
    int cuff = cuffpart::kDefault;
    int loud = kLoud;
    bool log = false;
    bool scenes = true;
};
// "cuff N", "cuffsound N", "cuffscene N", "cufflog N": each word standing alone (never "cuffclose"), its line made blank so no other reader finds it.
inline Words TakeLines(char* text) {
    Words w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        size_t from = 0;
        while (from < n && (line[from] == ' ' || line[from] == '\t'))
            ++from;
        for (const char* word : {"cuff", "cuffsound", "cuffscene", "cufflog"}) {
            const size_t m = std::strlen(word);
            if (n - from < m || std::strncmp(line + from, word, m) != 0 || (from + m < n && weaponwords::WordChar(line[from + m])))
                continue;
            char own[32] = {};
            std::memcpy(own, line + from + m, n - from - m < sizeof(own) - 1 ? n - from - m : sizeof(own) - 1);
            char* after = own;
            const float read = std::strtof(own, &after);
            const float v = after == own || !std::isfinite(read) ? 1.0f : read;
            if (m == 4)
                w.cuff = v <= 0.0f ? 0 : v >= 2.0f ? 2 : 1;
            else if (word[4] == 's' && word[5] == 'c')
                w.scenes = v != 0.0f;
            else if (m == 9)
                w.loud = v <= 0.0f ? 0 : v >= 100.0f ? 100 : after == own ? kLoud : static_cast<int>(v);
            else
                w.log = v != 0.0f;
            std::memset(line, ' ', n);
            break;
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

// Whether a clink may sound: in play alone. notInPlay: gearsounds::NotInPlay's own answer, "" in play, else why not (never null: its first letter says it).
inline bool MayClink(const char* notInPlay, int loud) { return loud > 0 && notInPlay && !*notInPlay; }

// The clinks: the game's own small steel clips the mod has already, by how fast its steel met steel; never more than three in two seconds, a fifth of a second
// apart, never the same clip twice running, none for half a second after it was carried along whole (a load, a jump).
class Clinks {
public:
    static constexpr float kLeast = 0.35f, kMost = 2.5f;  // m/s
    bool Hears(float speed, bool carried, unsigned long long now) {
        if (carried)
            quietTill_ = now + 500;
        if (!(speed > kLeast) || now < quietTill_ || (last_ && now - last_ < 200))
            return false;
        int lately = 0;
        for (unsigned long long at : at_)
            lately += at && now - at < 2000 ? 1 : 0;
        return lately < 3;
    }
    const char* Take(float speed, unsigned long long now, float& gain, float& pitch) {
        static constexpr const char* kClips[] = {"hit_metal_v0_loose", "hit_metal_v3_loose", "hit_metal_v4_loose", "pin_m67"};
        seed_ = seed_ * 1664525u + 1013904223u;
        int pick = static_cast<int>((seed_ >> 16) % 3u);
        if (pick >= was_)
            ++pick;
        was_ = pick;
        at_[next_] = last_ = now;
        next_ = (next_ + 1) % 3;
        const float hard = (speed - kLeast) / (kMost - kLeast);
        gain = 0.3f + 0.7f * (hard > 1.0f ? 1.0f : hard);
        pitch = 1.25f + 0.05f * static_cast<float>((seed_ >> 24) % 7u);
        return kClips[pick];
    }

private:
    unsigned long long at_[3] = {}, last_ = 0, quietTill_ = 0;
    int next_ = 0, was_ = 3;
    uint32_t seed_ = 1;
};

}  // namespace cuffwords
