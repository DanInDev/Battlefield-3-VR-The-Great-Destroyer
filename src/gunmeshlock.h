#pragma once
// A gun's meshes looked up by one thread at a time (#137: the client's crash at vu.exe+133C137, 2026-12-26 14:06 and 2026-12-27 15:28).
//
// Read in build\vu_mem.exe and both crashes' dumps, 2027-01-01 (docs/research/crashes.md). The mod's two eyes are the game's split-screen views, and each
// view's job draws the same soldier's first-person gun. The first time a gun is drawn, 0x01034B90 (thiscall, no arguments) fills its rows: a slot still empty
// is looked up (0x004CA210) and the renderer told of the mesh (0x0173C100). Nothing keeps two threads apart there, and the lookup empties a slot that has been
// filled meanwhile before it fills it again: the other thread reads its mesh back in that moment, gets null, and the renderer reads [null+0Ch]. In both dumps the
// second thread stands in the same call, with the same gun, the same slot and the same name. One at a time, the second finds the slot filled and passes it over.
// Nothing of the game's is waited for inside, and the renderer's own lock is taken only inside: so the lock can't close a circle (on any path of
// direct calls: crashes.md).
// Pure: gunmeshlock.cpp hooks it, tools/gunmeshlocktest.cpp runs it.
#include <atomic>
#include <cstdint>
#include <mutex>

namespace gunmeshlock {

constexpr uint32_t kFillAt = 0x01034B90;
constexpr uint8_t kFillStart[] = {0x83, 0xEC, 0x08, 0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x14, 0x83, 0xC0, 0x60, 0x8B, 0x00, 0x8B, 0x48};

struct Turn {
    std::recursive_mutex lock;
    std::atomic<uint32_t> waited{0};  // times a second thread came while the first was at it
};

// The game's own filling, one thread at a time.
template <typename Fill>
void OneAtATime(Turn& turn, Fill&& fill) {
    std::unique_lock<std::recursive_mutex> mine(turn.lock, std::try_to_lock);
    if (!mine.owns_lock()) {
        turn.waited.fetch_add(1, std::memory_order_relaxed);
        mine.lock();
    }
    fill();
}

// How many to tell the log of now: the first at once, then at most a line every 10 s. 0: nothing to say.
struct Said {
    uint32_t told = 0;
    uint64_t at = 0;
};
inline uint32_t Due(Said& s, uint32_t waited, uint64_t now) {
    if (waited == s.told || (s.told && now - s.at < 10000))
        return 0;
    const uint32_t since = waited - s.told;
    s.told = waited;
    s.at = now;
    return since;
}

// Hooks the game's filling at the first frame (together mode alone) and says what it kept apart.
void OnFrame();

}  // namespace gunmeshlock
