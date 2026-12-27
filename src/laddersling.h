#pragma once
// The holster a gun goes to when it's let go of on a ladder (ladder.h's sling), wherever the hand was: a put-away at no place, so holster.h's Settle would
// give it the kit's shoulder and forget the one the player chose for it. Header only (tools/laddertest.cpp).

#include "holster.h"

namespace laddersling {

// slot: the gun in the hands. The holster it has; none yet (picked up, never put away): the kit's for its slot, or the other shoulder while a gun has that
// one. kNone: no holster of any kind for it (a pistol, gear): it's put away on none.
inline holster::Role RoleFor(const holster::SlotIn slots[holster::kSlots], const holster::State& st, const holster::Settings& s, int slot) {
    using holster::Role;
    const Role kit = holster::KitRole(slots, s, slot);
    if (kit == Role::kNone)
        return kit;
    if (st.home[slot].role != Role::kNone)
        return st.home[slot].role;
    const Role other = kit == Role::kPrimary ? Role::kSecondary : Role::kPrimary;
    return holster::ShoulderTaken(slots, st, kit, slot) && !holster::ShoulderTaken(slots, st, other, slot) ? other : kit;
}

}  // namespace laddersling
