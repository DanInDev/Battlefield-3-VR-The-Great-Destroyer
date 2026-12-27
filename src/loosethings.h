#pragma once
// The small things the game itself moves (a camera on its tripod, a chair, a work light: its "bangers"), where a hand meets them (weapon.txt "loosegrab 1",
// docs/research/loosegrab.md 2). There's nothing there to lay a palm on: thin legs, and a thing that gives way and turns under the hand, so that the face the
// palm was turned to is another one a moment later. By one of these the hand stays as it's held, only kept out of it, as by a ladder's bars (palmbar.h).
//
// Which of the things that move are small is told by the game's own box round the thing's shape, not by the material (a floor and a car's roof have it too) nor
// by how much of it the rays have met. Pure, header only: src/loosethingsrun.cpp reads the box and the place, tools/loosethingstest.cpp tests it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace loosethings {

inline constexpr float kLongest = 1.80f, kMiddle = 1.20f;  // m: no longer than this, and its next side no longer than that: a door (2.1 m) and a car aren't
inline constexpr float kLeast = 0.02f;                     // ... nor a box this small, or none: not read right
inline constexpr float kAbout = 0.15f;                     // m: a hand on a face of it is within so much of its box (the face is known past its edge too)
inline constexpr unsigned long long kLasts = 1500;         // ms after a ray last met it (they're asked for as long as a hand is near)
inline constexpr int kMost = 8;

struct Thing {
    uint32_t entity = 0;                                                   // the game's physics entity of it (0: none)
    float low[3] = {}, high[3] = {};                                       // the box round its shape, its own axes
    float pose[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};     // its axes and its place in the world, four at a time (as the game's body has them)
    unsigned long long at = 0;                                             // a ray last met it (ms)
    static constexpr int kPast = 8;
    float was[kPast][16] = {};                                             // its place the last pictures, and when (0: none)
    unsigned long long wasAt[kPast] = {};
    int past = 0;
    bool moved = false;                                                    // it has, since the last picture
    // Its place of this picture is in pose: kept.
    void Keep(unsigned long long now) {
        const float* const last = wasAt[past] ? was[past] : pose;
        moved = false;
        for (int i = 0; i < 16; ++i)
            moved = moved || std::fabs(pose[i] - last[i]) > (i >= 12 ? 1e-4f : 5e-5f);
        past = (past + 1) % kPast;
        std::memcpy(was[past], pose, sizeof(pose));
        wasAt[past] = now ? now : 1;
    }
    const float* Before() const { return wasAt[(past + kPast - 1) % kPast] ? was[(past + kPast - 1) % kPast] : was[past]; }  // the last picture's
    const float* At(unsigned long long then) const {  // ... the latest not after then (none so old: the oldest kept)
        const float* best = nullptr;
        for (int i = 0; i < kPast; ++i) {
            const int k = (past + kPast - i) % kPast;
            if (!wasAt[k])
                break;
            best = was[k];
            if (wasAt[k] <= then)
                break;
        }
        return best;
    }
};
// A place on it (or a way) as it went from one place of its own to another.
inline void Along(const float* from, const float* to, const float* point, float* o) {
    const float d[3] = {point[0] - from[12], point[1] - from[13], point[2] - from[14]};
    float own[3];
    for (int i = 0; i < 3; ++i)
        own[i] = d[0] * from[i * 4] + d[1] * from[i * 4 + 1] + d[2] * from[i * 4 + 2];
    for (int k = 0; k < 3; ++k)
        o[k] = to[12 + k] + own[0] * to[k] + own[1] * to[4 + k] + own[2] * to[8 + k];
}
inline void Turned(const float* from, const float* to, const float* way, float* o) {
    float own[3];
    for (int i = 0; i < 3; ++i)
        own[i] = way[0] * from[i * 4] + way[1] * from[i * 4 + 1] + way[2] * from[i * 4 + 2];
    for (int k = 0; k < 3; ++k)
        o[k] = own[0] * to[k] + own[1] * to[4 + k] + own[2] * to[8 + k];
}

// Whether a box is a small thing's.
inline bool Small(const float* low, const float* high) {
    float s[3];
    for (int i = 0; i < 3; ++i) {
        s[i] = high[i] - low[i];
        if (!std::isfinite(low[i]) || !std::isfinite(high[i]) || !(s[i] > 0.0f))
            return false;
    }
    std::sort(s, s + 3);
    return s[2] >= kLeast && s[2] <= kLongest && s[1] <= kMiddle;
}
// Whether sixteen numbers are a place: three axes a metre long at right angles, and a point.
inline bool Placed(const float* m) {
    for (int i = 0; i < 16; ++i)
        if (i % 4 != 3 && !std::isfinite(m[i]))
            return false;
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j) {
            const float d = m[i * 4] * m[j * 4] + m[i * 4 + 1] * m[j * 4 + 1] + m[i * 4 + 2] * m[j * 4 + 2];
            if (!(std::fabs(d - (i == j ? 1.0f : 0.0f)) < 0.02f))
                return false;
        }
    return true;
}
// Whether a place in the world is in a box at a place, or by it.
inline bool InBox(const float* low, const float* high, const float* pose, const float* point, float by) {
    const float d[3] = {point[0] - pose[12], point[1] - pose[13], point[2] - pose[14]};
    for (int i = 0; i < 3; ++i) {
        const float x = d[0] * pose[i * 4] + d[1] * pose[i * 4 + 1] + d[2] * pose[i * 4 + 2];
        if (!(x > low[i] - by && x < high[i] + by))
            return false;
    }
    return true;
}
// How far a place in the world is out of such a box (0: in it).
inline float OffBox(const float* low, const float* high, const float* pose, const float* point) {
    const float d[3] = {point[0] - pose[12], point[1] - pose[13], point[2] - pose[14]};
    float o = 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float x = d[0] * pose[i * 4] + d[1] * pose[i * 4 + 1] + d[2] * pose[i * 4 + 2], out = std::max({low[i] - x, x - high[i], 0.0f});
        o += out * out;
    }
    return std::sqrt(o);
}
// Whether a place in the world is on it: in its box or by it.
inline bool On(const Thing& t, const float* point) { return InBox(t.low, t.high, t.pose, point, kAbout); }

// Those by the hands just now.
struct Known {
    Thing of[kMost];
    // The place for one: its own, a free one, else the one met longest ago.
    Thing& For(uint32_t entity) {
        Thing* best = &of[0];
        for (Thing& t : of) {
            if (t.entity == entity)
                return t;
            if (best->entity && (!t.entity || t.at < best->at))
                best = &t;
        }
        return *best;
    }
    const Thing* At(const float* point) const {
        for (const Thing& t : of)
            if (t.entity && On(t, point))
                return &t;
        return nullptr;
    }
    // The one a hand touches there: of two that stand together the one a ray met there (met: it, 0 not known), else the nearest; none further off than by.
    const Thing* Touched(const float* point, float by, uint32_t met) const {
        const Thing* best = nullptr;
        float least = by;
        for (const Thing& t : of) {
            const float off = t.entity ? OffBox(t.low, t.high, t.pose, point) : by;
            if (off < by && t.entity == met)
                return &t;
            if (off < least)
                least = off, best = &t;
        }
        return best;
    }
};
// What a ray met of one of these at that time, as it is now that the thing has gone on. False: as it was.
inline bool Later(const Known* k, uint32_t entity, unsigned long long at, float* point, float* normal) {
    if (k && entity)
        for (const Thing& t : k->of)
            if (t.entity == entity) {
                const float* const then = t.At(at);
                if (!then || !std::memcmp(then, t.pose, sizeof(t.pose)))
                    return false;
                float p[3], n[3];
                Along(then, t.pose, point, p), Turned(then, t.pose, normal, n);
                std::memcpy(point, p, sizeof(p)), std::memcpy(normal, n, sizeof(n));
                return true;
            }
    return false;
}
// A hand on a place of the world less origin that belongs to something that moves: is it one of these?
inline bool Under(const Known* k, const float* place, const int* origin) {
    if (!k)
        return false;
    const float at[3] = {place[0] + static_cast<float>(origin[0]), place[1] + static_cast<float>(origin[1]), place[2] + static_cast<float>(origin[2])};
    return k->At(at) != nullptr;
}

}  // namespace loosethings
