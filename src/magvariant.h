// Which of a gun's two magazines it carries, for a gun whose magazines are meshes of their own (the USAS-12, the PDW-R, the MP5K, the MP7: #78): the
// regular one, or the long one of its Extended Mag. Told by which was drawn with it last. Engine-free: tools/ownmagtest.cpp and tools/mp7test.cpp.
#pragma once

namespace magvariant {

enum class Which { kNone, kRegular, kLong };

inline constexpr unsigned long long kFreshMs = 2000;  // a magazine drawn longer ago isn't the gun's

// ownAt and longAt: when each was last drawn (0: not yet), by now's clock. Neither, or both (the gun changed a moment ago): none is worked by hand.
constexpr Which InGun(unsigned long long now, unsigned long long ownAt, unsigned long long longAt) {
    const bool own = ownAt && now - ownAt <= kFreshMs, lng = longAt && now - longAt <= kFreshMs;
    return own == lng ? Which::kNone : own ? Which::kRegular : Which::kLong;
}

}  // namespace magvariant
