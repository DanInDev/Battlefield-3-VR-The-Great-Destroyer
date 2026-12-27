#pragma once
// Operation Guillotine's canal and the bodies that stay (bodies.cpp; weapon.txt "canalbodies 1", playerfix.h).
//
// The shipped bf3vr.ini keeps dead soldiers' bodies 600 s ([world] corpse_seconds). After the canal the level waits for the death of the gunner in the
// nest at kNest, after its gate opens; one killed before that is brought back by his spawner, which has at most ONE soldier at a time and counts his body
// as him till it's gone (docs/research/missions/guillotine.md, 10). With the game's own 15 s he is back almost at once; with 600 the level stood still for
// up to ten minutes (2026-12-02, both runs; the owner went through with the setting off).
//
// So while the player is near that nest (kNear along the ground, kHigh up or down: from the wall at the canal's top on, 113 m away) every soldier has the
// game's own time, the ones already spawned and the ones already lying too; anywhere else bodies stay as the setting says. A place and not the level's
// name: no other mission's play comes to that spot at that height as far as known, and there too it would cost only bodies that go as the game has them go.
// Pure: tools/playerfixtest.cpp checks it.

#include <cmath>
#include <cstdint>

namespace canalbodies {

constexpr float kNest[3] = {-1034.3f, 146.7f, -328.7f};  // EnemyNestGunner 1BB82B15's place (the level's own data)
constexpr float kNear = 160.0f, kHigh = 40.0f;           // metres
constexpr float kLeave = 15.0f;                          // out again only this much further off
constexpr float kOwnTime = 15.0f;                        // s: the game's for most soldiers, where its own number isn't known (the mod loaded again)

struct State {
    bool here = false;
};

// Whether the bodies near the player keep the game's own time now. eye: the player's in the world, null when it isn't known this frame (as it was).
inline bool Step(State& s, bool on, const float* eye) {
    if (!on) {
        s.here = false;
        return false;
    }
    if (!eye || !std::isfinite(eye[0]) || !std::isfinite(eye[1]) || !std::isfinite(eye[2]))
        return s.here;
    const float x = eye[0] - kNest[0], z = eye[2] - kNest[2], more = s.here ? kLeave : 0.0f;
    s.here = std::sqrt(x * x + z * z) <= kNear + more && std::fabs(eye[1] - kNest[1]) <= kHigh + more;
    return s.here;
}

// The game's own time of each soldier kind's data, as bodies.cpp found it before it wrote the setting's over it.
struct Owns {
    static constexpr int kMost = 64;
    uintptr_t data[kMost] = {};
    float seconds[kMost] = {};
    int count = 0, next = 0;
    void Note(uintptr_t at, float own) {
        for (int i = 0; i < count; ++i)
            if (data[i] == at) {
                seconds[i] = own;
                return;
            }
        const int i = count < kMost ? count++ : next++ % kMost;  // (more than are ever on a level: the oldest goes)
        data[i] = at, seconds[i] = own;
    }
    float Of(uintptr_t at) const {
        for (int i = 0; i < count; ++i)
            if (data[i] == at)
                return seconds[i];
        return kOwnTime;
    }
};

// A time as read, the setting's or what is left of it, to be the game's own again: longer than the game's own, and no more than the setting ever wrote.
inline bool Lower(float now, float own, float setting) {
    return std::isfinite(now) && now > own + 0.01f && now <= setting + 0.01f;
}

}  // namespace canalbodies
