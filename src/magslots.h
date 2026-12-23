#pragma once
// A server's guns, each with its own magazine in or out (#72): the mod has one "magazine out" (skin.cpp), the gun's in hand. In the campaign ammo.cpp
// keeps it by the gun's own memory as the gun changes; on a server there is none to read, so by the slot and the gun the client Lua says is in it.
// (Found on the bench, 2026-12-23: the M16A4's magazine dropped with B, and the pistol, the AK-74M and the F2000 after it had theirs out as well.)
// Engine-free, tested by tools/magslotstest.cpp.

namespace magslots {

constexpr int kSlots = 16;
constexpr unsigned long long kGoneMs = 1000;  // nothing carried this long: the soldier's gone, the next one's guns are new

struct State {
    int slot = -1;              // the gun last in the hands
    const void* gun = nullptr;  // ... which (the guns' table's row)
    struct Kept {
        const void* gun = nullptr;
        bool out = false;
    } kept[kSlots] = {};
    unsigned long long goneSince = 0;
};

enum class Set { kNothing, kIn, kOut };

// One frame: the slot in the hands (-1 none read) and its gun (nullptr: one with no row, a gadget or a grenade: the last gun's stays), whether the
// soldier carries anything, and whether the magazine is out now. What the magazine must be set to for the gun now in hand.
inline Set Step(State& s, int slot, const void* gun, bool carried, bool out, unsigned long long nowMs) {
    if (!carried) {
        if (!s.goneSince)
            s.goneSince = nowMs ? nowMs : 1;
        if (nowMs - s.goneSince < kGoneMs || s.slot < 0)
            return Set::kNothing;
        s = State{};
        s.goneSince = nowMs - kGoneMs;
        return out ? Set::kIn : Set::kNothing;
    }
    s.goneSince = 0;
    if (slot < 0 || slot >= kSlots || !gun || (slot == s.slot && gun == s.gun))
        return Set::kNothing;
    if (s.slot >= 0)
        s.kept[s.slot] = {s.gun, out};
    const bool was = s.kept[slot].gun == gun && s.kept[slot].out;  // (another gun in that slot now: the old one went with its own)
    s.slot = slot;
    s.gun = gun;
    return was == out ? Set::kNothing : was ? Set::kOut : Set::kIn;
}

}  // namespace magslots
