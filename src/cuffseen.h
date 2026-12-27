#pragma once
// Whose arm the open handcuff hangs from in a picture (cuffrun.cpp): the mod's, solved at the player's hand, or the game's own as it sends it: a scripted scene's, and
// the right one where the game holds it while that controller isn't seen. Pure and header only: tools/cufftest.cpp runs it.

#include <cmath>
#include <cstdint>

#include "cuffpart.h"

namespace cuffseen {

constexpr uint32_t kNever = 0x80000000u;
constexpr bool Lately(uint32_t at, uint32_t frame) { return at != kNever && (frame > at ? frame - at : at - frame) <= 1u; }

// A picture's arms are the one's or the other's, never both's: the game's own are left alone while the mod drew them in this picture or the last (a pass it couldn't
// place), and wherever the game draws a chain and cuffs of its own (3492 from 0, its handcuffs in The Great Destroyer's scenes): never two of them.
struct Whose {
    uint32_t mods = kNever, chain = kNever;
    bool Takes(bool games, uint32_t frame) {
        if (games)
            return !Lately(mods, frame) && !Lately(chain, frame);
        mods = frame;
        return true;
    }
};

// The game's own bones are in the world's directions (y up) from a place that goes along with the soldier by whole metres: those taken out, so a step over one is no
// movement. By the wrist's own place, never the bone's (its zero is at the soldier's feet: a wrist turned fast throws that metres about). An arm never goes half a
// metre in a picture; a cut that does is carried along by cuffswing.h's own rule, whatever is left of it.
class Steady {
public:
    void Forget() { have_ = false; }
    void Take(float* m) {
        float at[3];
        cuffpart::Apply(m, cuffpart::kEye, at);
        for (int i = 0; i < 3; ++i) {
            off_[i] = have_ ? off_[i] + std::round(at[i] - last_[i]) : std::round(at[i]);
            last_[i] = at[i];
            m[i * 4 + 3] -= off_[i];
        }
        have_ = true;
    }

private:
    float last_[3] = {}, off_[3] = {};
    bool have_ = false;
};

}  // namespace cuffseen
