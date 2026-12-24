#pragma once
#include <cstdint>

// Each gun's empty chamber kept while another is in the hands (#72): the mod has one "run dry" (hands.cpp's g_heldDry), the gun's in hand. Without this a
// gun put away dry, its magazine out or a fresh one in with its handle not drawn yet, came back chambered. (The checker's find, 2026-12-23.)
// Engine-free, tested by tools/magslotstest.cpp.

namespace drykept {

constexpr int kKept = 8;  // more guns than a soldier carries

struct State {
    const void* gun[kKept] = {};  // the guns put away dry (their kind: the held guns' table's row)
    uint32_t firing[kKept] = {};  // ... and which one of its kind: its own firing state in the game's memory, or on a server VU's number of it (0: not known)
};

// A server's count is the next gun's up to a second before that gun is the one drawn: the pistol's 16 rounds read as the rifle's own reload (dry no more),
// a dry rifle's none as the pistol run dry. So what the count said of the gun this shortly before it was put away wasn't its own.
constexpr unsigned long long kCountLeadsMs = 1000;
struct Told {
    bool before = false;        // dry before the count last said otherwise
    unsigned long long at = 0;  // ... when (0: never)
};
// Can that count have been the next gun's? A rise may; a fall only when it's a jump: the last round fired takes one (2 -> 1, 1 being empty: ammo::Get).
inline bool MayLead(int was, int now) { return now > was || was - now > 1; }
inline bool AtAway(const Told& t, bool dry, unsigned long long nowMs) {
    return t.at && nowMs - t.at < kCountLeadsMs ? t.before : dry;
}

// The gun put away: dry or not.
inline void Away(State& s, const void* gun, bool dry, uint32_t firing = 0) {
    int free = -1;
    for (int i = 0; i < kKept; ++i) {
        if (s.gun[i] == gun)
            s.gun[i] = nullptr;
        if (!s.gun[i] && free < 0)
            free = i;
    }
    if (dry && gun)
        s.gun[free < 0 ? 0 : free] = gun, s.firing[free < 0 ? 0 : free] = firing;
}

// The gun come into the hands: was it dry when put away?
inline bool WasDry(const State& s, const void* gun) {
    for (const void* g : s.gun)
        if (gun && g == gun)
            return true;
    return false;
}

// The gun in the hands, which one it is known: another one of the kind put away dry (a resupply, a new life, a kit), its chamber its own? By the kind
// alone a FAMAS fresh from the server refused its first shot ("pull the lever") because the one before it was put away empty (the bench, 2026-12-24).
inline bool Another(const State& s, const void* gun, uint32_t firing) {
    for (int i = 0; i < kKept; ++i)
        if (gun && s.gun[i] == gun)
            return firing && s.firing[i] && s.firing[i] != firing;
    return false;
}

}  // namespace drykept
