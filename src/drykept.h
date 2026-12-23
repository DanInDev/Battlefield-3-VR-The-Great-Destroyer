#pragma once
// Each gun's empty chamber kept while another is in the hands (#72): the mod has one "run dry" (hands.cpp's g_heldDry), the gun's in hand. Without this a
// gun put away dry, its magazine out or a fresh one in with its handle not drawn yet, came back chambered. (The checker's find, 2026-12-23.)
// Engine-free, tested by tools/magslotstest.cpp.

namespace drykept {

constexpr int kKept = 8;  // more guns than a soldier carries

struct State {
    const void* gun[kKept] = {};  // the guns put away dry
};

// The gun put away: dry or not.
inline void Away(State& s, const void* gun, bool dry) {
    int free = -1;
    for (int i = 0; i < kKept; ++i) {
        if (s.gun[i] == gun)
            s.gun[i] = nullptr;
        if (!s.gun[i] && free < 0)
            free = i;
    }
    if (dry && gun)
        s.gun[free < 0 ? 0 : free] = gun;
}

// The gun come into the hands: was it dry when put away?
inline bool WasDry(const State& s, const void* gun) {
    for (const void* g : s.gun)
        if (gun && g == gun)
            return true;
    return false;
}

}  // namespace drykept
