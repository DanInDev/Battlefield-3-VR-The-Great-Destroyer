#pragma once
// The multiplayer guns held by rows the learner made (gunlearn.h), shipped with the mod: the expansions' with no hand-made row. Each is
// heldguns.txt's own line, learned on the plain bench on 2026-12-23 from the game's own draws and hands (tools/weaponrun.ps1, learnguns 1). Loaded
// unless weapon.txt says "learnguns 0"; a gun is held only once its mesh's key (its vertices and a hash of its indices) is checked against the game's,
// so another build's mesh stays the game's own. Written by a script from heldguns.txt, never by hand. Tested by tools/learntest.cpp.

#include <cstring>

namespace gunshipped {

struct Gun {
    const char* name;  // recoilguns.h Row::name
    const char* row;   // gunlearn::ParseRow's
};

inline constexpr Gun kGuns[] = {
    {"MK3A1",
     "gun 14562 0 key 6950 1761926567 frame 2 depth 16812 16812 2 palms -0.04385048 -0.09357226 0.23337919 0.0034348369 "
     "-0.060709238 0.45669323 sights 0 up 0 at 0 0.11 0.75233626 muzzle 0 0.053540755 0.75233626 port -0.017 0.05 0.25 box "
     "-0.0639607 -0.099806875 -0.0028511882 0.06396896 0.13469015 0.61250514 hullbox -0.06396483 -0.1154785 -0.03479003 "
     "0.06396484 0.119018525 0.75233626 middle 4.128951e-06 0.017441642 0.30482697 keel 0.006004129 mass 3.5 hull 22 "
     "0.006004129 -0.06781004 -0.0056381198 0.006004129 -0.1154785 0.3015136 0.006004129 -0.012641683 0.65352035 -0.008666989 "
     "0.058288563 -0.03479003 1.3084718e-07 0.061760157 0.75233626 0.06396483 -0.0016698838 0.10595701 -0.06396482 "
     "-0.001768118 0.19531246 0.011215227 0.11889645 0.52734363 -0.010864244 0.118774384 0.24743646 -0.02740465 0.034294337 "
     "0.7262132 0.027404906 0.034294337 0.7262132 -0.02021789 -0.029190058 -0.02513122 -0.051574692 -0.0392456 0.10607908 "
     "-0.01130674 0.118408166 0.5302733 0.015716549 0.051025383 -0.03378295 -0.06298827 0.0064926096 0.10522459 0.0025520339 "
     "0.074584946 -0.0047492986 0.02021789 -0.029190058 -0.025131218 0.010864266 0.118774384 0.24743646 0.0515747 -0.0392456 "
     "0.10607908 0.0237428 0.048088282 0.73927474 -0.022857659 0.058929432 0.002016065"},
};

// Whether recoilguns.h's row of this name is one of these: multiplayer's alone, never in the campaign.
inline bool Shipped(const char* name) {
    for (const Gun& g : kGuns)
        if (name && std::strcmp(g.name, name) == 0)
            return true;
    return false;
}

}  // namespace gunshipped
