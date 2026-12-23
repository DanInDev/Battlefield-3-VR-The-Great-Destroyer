#pragma once
// The multiplayer guns held by rows the learner made (gunlearn.h), shipped with the mod: the expansions' with no hand-made row. Each is
// heldguns.txt's own line, learned on the plain bench on 2026-12-23 from the game's own draws and hands (tools/weaponrun.ps1, learnguns 1). Loaded
// unless weapon.txt says "learnguns 0"; a gun is held only once its mesh's key (its vertices and a hash of its indices) is checked against the game's,
// so another build's mesh stays the game's own. Written by a script from heldguns.txt, never by hand. Tested by tools/learntest.cpp.

#include <array>
#include <cstring>
#include <span>

namespace gunshipped {

struct Gun {
    const char* name;  // recoilguns.h Row::name
    const char* row;   // gunlearn::ParseRow's
};

// None is left: the last three, the SPAS-12, the LSAT and the MK3A1, got their own rows on 2026-12-23. A gun held so again goes in here.
inline constexpr std::array<Gun, 0> kGuns{};
// What gunlearn.cpp takes in: kGuns, or a test's own (tools/learntest.cpp).
inline std::span<const Gun> g_list{kGuns};

// Whether recoilguns.h's row of this name is one of these: multiplayer's alone, never in the campaign.
inline bool Shipped(const char* name) {
    for (const Gun& g : kGuns)
        if (name && std::strcmp(g.name, name) == 0)
            return true;
    return false;
}

}  // namespace gunshipped
