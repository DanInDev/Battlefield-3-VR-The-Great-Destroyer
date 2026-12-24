#pragma once
// The game's own access violations, noted before anyone handles them (2026-12-24, #137): VU's client died at vu.exe+11B778E with the mod's crash filter on
// top and no line of it in the log; a handler on that thread had taken the crash before Windows asked the filter. Windows calls a vectored handler first of all, so
// each place in the game's code is told there, once, a few in all: one the game (or a guard of the mod's) gets over is harmless, one as the log's
// last line is the crash (a place told before, or a ninth one, isn't told again: then the log ends without). dllmain.cpp's OnFirstChance; the full account is still OnCrash's, when it's called.
#include <atomic>
#include <cstdint>

namespace firstchance {

constexpr uint32_t kAccessViolation = 0xC0000005;
constexpr int kPlaces = 8;  // as many as are told in one run

struct Told {
    std::atomic<uintptr_t> places[kPlaces] = {};
};

// Whether this one is told: an access violation at an address in the game's image not told before, while there's room. No lock: any thread may crash.
inline bool Tell(Told& told, uint32_t code, uintptr_t at, uintptr_t base, uintptr_t size) {
    if (code != kAccessViolation || at < base || at - base >= size)
        return false;
    for (auto& place : told.places) {
        uintptr_t known = place.load(std::memory_order_relaxed);
        if (known == at)
            return false;
        if (known == 0) {
            if (place.compare_exchange_strong(known, at))
                return true;
            if (known == at)
                return false;
        }
    }
    return false;
}

}  // namespace firstchance
