#pragma once
// The game's own bolt cycle after a shot, off for the player's own rifle (bolt40.h). In the game's firing state (WeaponFiring) a shot is followed by its fire
// mode's own waiting: a weapon in "single fire with bolt action" goes through two more states, which let the zoom go, play the bolt's animation and its
// sounds on the client's copy and hold the next shot for BoltActionTime; one in "single fire" goes straight back to ready, a shot at most each 60 / RateOfFire
// (0.17 s here). The mode is in a list of each firing state's own, filled from its weapon's data as it's made and as its attachments change, so it's written
// there and nowhere else: the data every other such rifle shares (the enemies') is never touched.
//
// The player's rifle has three of these: the server's, which decides, and two of the client's soldier's weapon (docs/research/pistol-manual-reload.md), which
// show and sound it. Each is told by its class, its weapon's data (the server's) and the mode itself, read again each time, and put back as it was when it's
// asked no more.
//
// Pure: memory through the caller's reader and writer (tools/bolt40test.cpp runs it on made memory); src/ammo.cpp gives it the game's, twice a second.

#include <cstdint>

namespace boltmode {

// In a WeaponFiring (the build the mod was made for's and the update's of December alike: the same code at both).
constexpr uint32_t kData = 0x94, kModeIndex = 0x110, kModes = 0x11C, kModesEnd = 0x120;
constexpr uint32_t kPrimary = 0x08;       // its WeaponFiringData's: the FiringFunctionData
constexpr uint32_t kFireLogicType = 0x144;  // ... its own mode there
constexpr int kSingle = 0, kSingleBolt = 1;  // the game's FireLogicType
// The client's: its soldier's weapons component (aimback.h; its word at +0xB8 the soldier again), that one's list of weapons, some empty, and each weapon's two
// firing states. (Read in the running game on 2026-12-23: the soldier's own +0xD4, looked at first, is something else, and the client's cycle had stayed on.)
constexpr uint32_t kComponent = 0x35C, kOwner = 0xB8, kFirst = 0xBC, kEnd = 0xC0, kClientFiring[2] = {0x160, 0x164};
constexpr uint32_t kMostWeapons = 32;

struct Types {
    uint32_t firing = 0, function = 0;  // the two classes' tables (WeaponFiring's, FiringFunctionData's)
};

// The place of this firing state's fire mode, or 0: its classes, a weapon whose own data say a bolt action, and (data not 0) that very weapon's.
template <typename Read>
uint32_t ModeAt(Read&& read, const Types& types, uint32_t firing, uint32_t data, int& mode) {
    const auto word = [&](uint32_t at) {
        uint32_t v = 0;
        return at >= 0x10000 && !(at & 3) && read(at, &v) ? v : 0u;
    };
    if (!types.firing || !types.function || word(firing) != types.firing)
        return 0;
    const uint32_t own = word(firing + kData), function = own ? word(own + kPrimary) : 0;
    if (!function || (data && own != data) || word(function) != types.function || word(function + kFireLogicType) != static_cast<uint32_t>(kSingleBolt))
        return 0;
    const uint32_t first = word(firing + kModes), end = word(firing + kModesEnd), index = word(firing + kModeIndex);
    if (first < 0x10000 || (first & 3) || end <= first || end - first > 32 || ((end - first) & 3) || index >= (end - first) / 4)
        return 0;
    uint32_t v = 0;
    const uint32_t at = first + 4 * index;
    if (!read(at, &v) || (v != static_cast<uint32_t>(kSingle) && v != static_cast<uint32_t>(kSingleBolt)))
        return 0;
    mode = static_cast<int>(v);
    return at;
}

struct Seen {
    int server = 0, client = 0;  // how many of each hold the mode asked for now
    int written = 0;             // ... written this time
};

// One look: the server's firing state, the client's soldier (0 none), quiet: the cycle off, else as the game has it.
template <typename Read, typename Write>
Seen Look(Read&& read, Write&& write, const Types& types, uint32_t server, uint32_t clientSoldier, bool quiet) {
    Seen s;
    const int want = quiet ? kSingle : kSingleBolt;
    const auto word = [&](uint32_t at) {
        uint32_t v = 0;
        return at >= 0x10000 && !(at & 3) && read(at, &v) ? v : 0u;
    };
    const auto set = [&](uint32_t firing, uint32_t data) {
        int mode = 0;
        const uint32_t at = ModeAt(read, types, firing, data, mode);
        if (!at)
            return false;
        if (mode != want) {
            if (!write(at, want))
                return false;
            ++s.written;
        }
        return true;
    };
    const uint32_t data = server ? word(server + kData) : 0;
    if (!data || !set(server, 0))
        return s;
    s.server = 1;
    const uint32_t weapons = clientSoldier ? word(clientSoldier + kComponent) : 0;
    if (!weapons || word(weapons + kOwner) != clientSoldier)
        return s;
    const uint32_t first = word(weapons + kFirst), end = word(weapons + kEnd);
    if (first < 0x10000 || (first & 3) || end <= first || end - first > 4 * kMostWeapons || ((end - first) & 3))
        return s;
    // (In the hands or not: the one with the server's own data.)
    for (uint32_t at = first; at < end && !s.client; at += 4)
        if (const uint32_t weapon = word(at))
            for (const uint32_t firing : kClientFiring)
                s.client += set(word(weapon + firing), data) ? 1 : 0;
    return s;
}

}  // namespace boltmode
