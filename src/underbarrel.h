#pragma once

#include "gp30.h"
#include "gunslots.h"
#include "m26.h"

// The grenade launcher under a rifle in multiplayer (#78), read on our server on 2026-12-25 (docs/research/mp-weapons.md, "A launcher under a rifle").
//
// The menu's "Underslung rail" is the unlock Weapons/Common/NoSecondaryRail on the rifle, and the launcher is a second weapon in slot 2 under the RIFLE's own name
// (Weapons/M16A4/U_M16A4_M320_HE gives another "Weapons/M16A4/M16A4", 1 round in it), drawn as the rifle's body and the launcher's. The M320's body there is the one
// the campaign's M416 carries (m320_underslung_1p_mesh), so its three draws were taken for that rifle's parts, and it hung in the air where the game holds its gun.
// On another rifle they go with the gun in hand, as the M26's and the GP-30's (no draws of the M416's) always did. Engine-free: tools/underbarreltest.cpp.
namespace underbarrel {

struct Draw {
    unsigned count, start;
};
inline constexpr Draw kM320Draws[] = {{7848, 0}, {1440, 7848}, {9288, 9288}};  // its tube and frame, its round, both in the depth pass (skin.cpp's M320PartOf)

constexpr bool M320Draw(unsigned count, unsigned start) {
    for (const Draw& d : kM320Draws)
        if (d.count == count && d.start == start)
            return true;
    return false;
}

// The GP-30's (gp30.h): its body and its round in one draw.
constexpr bool Gp30Draw(unsigned count, unsigned start) {
    return count == gp30::kIndices && (start == gp30::kColourStart || start == gp30::kDepthStart);
}

// The M26's (m26.h): its body, handle and magazine, the magazine's top shell, and both in the depth pass.
constexpr bool M26Draw(unsigned count, unsigned start) {
    return (count == m26::kIndices && start == 0) || (count == m26::kShellIndices && start == m26::kIndices) || (count == m26::kDepthIndices && start == m26::kDepthIndices);
}

// The launcher under slot 0's rifle is the slot in the hands: a second weapon by the rifle's own name.
inline constexpr int kLauncherSlot = 2;
inline bool Carried(const gunslots::Slots& s) {
    return s.name[kLauncherSlot][0] && !std::strcmp(s.name[kLauncherSlot], s.name[0]);
}
inline bool Selected(const gunslots::Slots& s) {
    return s.current == kLauncherSlot && Carried(s);
}
// The slot whose gun the hands hold: slot 0's rifle while its launcher is selected (else a second rifle would hang on the sling, and the rifle let go of
// wouldn't go there).
inline int HeldSlot(const gunslots::Slots& s) {
    return Selected(s) ? 0 : s.current;
}

}  // namespace underbarrel
