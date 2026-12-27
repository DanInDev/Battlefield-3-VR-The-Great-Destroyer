#pragma once
// weapon.txt's words for the held gun's lights and its nearest parts (lightmove.h, nearslab.h), read by skin.cpp's ReadWeaponSelection: Take for each
// line (true: it was one of these), Apply after them. Each word stands alone in its line (weaponwords.h).
//   "lightmove 1 [frames ahead 1.0]"   the held gun's flashlight and laser light from the held gun; 2 its lines alone; 0 off
//   "nearslab 1"                       what's nearer than 6 cm of the held gun in its own order (the ACOG's "nails"); 2 with a line a second; 0 off
#include <cstdio>

#include "lightmove.h"
#include "nearslab.h"
#include "weaponwords.h"

namespace scopewords {

struct Words {
    lightmove::Word light;
    int slab = nearslab::kOnByDefault ? 1 : 0;
};
inline bool Take(const char* line, Words& w) {
    if (const char* at = weaponwords::WordAt(line, "lightmove")) {
        lightmove::Word read{1, lightmove::kAheadByDefault};
        sscanf_s(at + 9, "%d %f", &read.mode, &read.ahead);
        w.light = read;
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "nearslab")) {
        int on = 1;
        sscanf_s(at + 8, "%d", &on);
        w.slab = on;
        return true;
    }
    return false;
}
// The game's side of both (lightmoverun.h, nearslabrun.h). Set: each says itself only when it changes.
template <class SetLight, class SetSlab>
inline void Apply(const Words& w, SetLight&& light, SetSlab&& slab) {
    light(w.light.mode, w.light.ahead);
    slab(w.slab);
}

}  // namespace scopewords
