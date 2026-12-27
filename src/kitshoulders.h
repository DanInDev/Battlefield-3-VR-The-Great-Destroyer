#pragma once
// A script's kit onto the shoulders (weapon.txt "kitshoulders 0/1"; off by default).
//
// Kaffarov hands the player his guns by script: the sniper's case the AEK-971 and the Saiga 12K, the pool house the M82A3 in the AEK-971's slot, the car's
// scene an MP-443 for three seconds, Blackburn's part his own M416. No other mission does it as often, but several do it once (Uprising's stab, the mortar
// and the bridge in Guillotine, The Great Destroyer's kick and climb, Swordbreaker's roof). As it is ("kitguns none"), such a gun hangs on no shoulder:
// the Saiga 12K out of Kaffarov's case is nowhere to be reached for. ("kitguns holster" gives each its place, but a player who had his gun on his back
// when the script handed him another finds the new one there too, not in his hand.)
//
// With the word on:
//   - each gun of the kit has a shoulder at once: the one the gun it replaced had, else its slot's (slot 0 the right, slot 1 the left), else the other
//     one if that is free; never a shoulder another gun has: one gun a holster (twoholsters.h's rule), and nothing the player hung there is moved;
//   - the gun the game draws as it gives it is in his hand that instant, whether the gun before was in his hand or on his shoulder;
//   - a gun given back by the game (the M4A1 after the roof's AT4) goes to its shoulder as ever, never into a hand by itself.
// The rules are holster.h's (Settings::kitShoulders: KitSwap, NoteSlots, Arrive); tools/kitshoulderstest.cpp runs every swap the missions' files have.

#include <atomic>
#include <cstdio>

#include "holster.h"
#include "weaponwords.h"

namespace kitshoulders {

constexpr bool kOnByDefault = false;
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }

// weapon.txt's reader: a "kitshoulders N" line is this file's (true).
inline bool ReadWord(const char* line, bool& value) {
    const char* at = weaponwords::WordAt(line, "kitshoulders");
    if (!at)
        return false;
    int n = 1;
    sscanf_s(at + 12, "%d", &n);
    value = n != 0;
    return true;
}

// Each frame, before the holsters run.
inline void Apply(holster::Settings& s) { s.kitShoulders = On(); }

}  // namespace kitshoulders
