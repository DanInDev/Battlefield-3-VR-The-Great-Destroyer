#pragma once

// The drawing of the tank's cabin (cabindraw.h) goes through the same Direct3D calls as the game's, and the mod stands in every one of them, looking for the
// game's own meshes, its HUD, its lamps and its depth clears. None of that may meet the cabin's: each of those hooks asks here first and lets it through as it
// is. One load a call off the tank.

#include <windows.h>

#include <atomic>

namespace cabinrun {

inline std::atomic<DWORD> g_drawer{0};  // the thread that is drawing the cabin now; 0 nobody
inline bool OwnDraw() {
    const DWORD at = g_drawer.load(std::memory_order_relaxed);
    return at != 0 && at == GetCurrentThreadId();
}
struct Drawing {  // while it lives, this thread's calls are the cabin's own
    Drawing() { g_drawer.store(GetCurrentThreadId(), std::memory_order_relaxed); }
    ~Drawing() { g_drawer.store(0, std::memory_order_relaxed); }
    Drawing(const Drawing&) = delete;
    Drawing& operator=(const Drawing&) = delete;
};

}  // namespace cabinrun
