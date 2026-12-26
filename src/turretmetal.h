#pragma once
// A free hand stays outside a mounted gun's metal (weapon.txt "turretmetal", a repair of 2026-12-23, on without its line; docs/research/mounted_gun.md 20.14): the hands' own rule at the rifle
// (collide.cpp), asked of the mounted gun's shape (turretmetaldata.h, through gunshape::While) in src/roofhands.inc.

#include "turretmetaldata.h"

namespace turretmetal {

struct Metal {
    const char* name;
    const Box* boxes;
    int count;
};
template <int N>
constexpr Metal Of(const char* name, const Box (&boxes)[N]) { return {name, boxes, N}; }
// By roofgun::kMounts: the Abrams' two, the Humvee's, the truck's.
inline constexpr Metal kMetals[] = {Of("the Abrams' M2", kAbrams), Of("the Abrams' M2", kAbrams), Of("the Humvee's M2", kHumvee), Of("the truck's DShK", kTruck)};
inline const Metal* Of(int mount) { return mount >= 0 && mount < static_cast<int>(sizeof(kMetals) / sizeof(kMetals[0])) ? &kMetals[mount] : nullptr; }

}  // namespace turretmetal
