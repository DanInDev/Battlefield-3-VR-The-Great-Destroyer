#pragma once
// The held gun's own lights where the held gun is (docs/research/laser-dot.md section 17, aks74u-attachments.md section 4): the flashlight and the
// laser of a gun the mod draws in the hand are light entities of the game's own first-person gun, in front of the game's camera, so the flashlight's
// patch started from the head and the laser's dot was where the head looked. Each frame the game asks each of its first-person lights for what the
// frame's lights take (its place, its axes, its colour: 017A86F0) with a transform it made for it; lightmove.cpp gives it the held gun's instead. One
// list of lights serves both eyes, the shadows and a scope's own picture, so they all follow.
//
// This header is the sums alone (tools/lightmovetest.cpp runs them without the game). A placing is 3 rows of 4, column vectors (rotation |
// translation), on the gun's Wep_Root: x toward the gun's left, y up, z along the barrel. The game's transform is 4 rows of 4 (its axes, then its
// place): row vectors.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace lightmove {

inline constexpr bool kOnByDefault = false;      // weapon.txt "lightmove 1"; no line: this
inline constexpr float kAheadByDefault = 1.0f;   // the frame's lights are asked for before the frame's gun is drawn: its last move carried on this far

// ---- What a light is, by its data ----
// The laser's: a frustum 0.22 degrees whole (laserrows.h). Every flashlight's is 20 (aks74u-attachments.md section 4).
inline bool LaserFov(float degrees) { return degrees > 0.15f && degrees < 0.3f; }

// ---- Small sums ----
inline bool Finite(const float* v, int n) {
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(v[i]))
            return false;
    return true;
}
inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// A point of the world on a placing (its rotation's a pure turn: the transpose is its inverse).
inline void OnPlacing(const float* m, const float* world, float* local) {
    const float d[3] = {world[0] - m[3], world[1] - m[7], world[2] - m[11]};
    for (int c = 0; c < 3; ++c)
        local[c] = m[c] * d[0] + m[4 + c] * d[1] + m[8 + c] * d[2];
}
inline void FromPlacing(const float* m, const float* local, float* world) {
    for (int r = 0; r < 3; ++r)
        world[r] = m[r * 4] * local[0] + m[r * 4 + 1] * local[1] + m[r * 4 + 2] * local[2] + m[r * 4 + 3];
}
// The world's move (4x4 rows, column vectors: skin::GunDeltaWorld) times a placing.
inline void Moved(const float* d, const float* m, float* out) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            out[r * 4 + c] = d[r * 4] * m[c] + d[r * 4 + 1] * m[4 + c] + d[r * 4 + 2] * m[8 + c] + (c == 3 ? d[r * 4 + 3] : 0.0f);
}

// ---- Whether a light is the gun's ----
// Its place on the gun's Wep_Root within a gun's reach (every known one: 0.45 to 1.0 m ahead, up to 13 cm up, 5 cm aside), its axis along the barrel.
inline constexpr float kSideMost = 0.20f, kDownMost = 0.15f, kUpMost = 0.30f, kAheadLeast = 0.10f, kAheadMost = 1.40f;
inline constexpr float kAxisLeast = 0.9063f;  // cos 25 degrees
inline bool InReach(const float* local) {
    return Finite(local, 3) && std::fabs(local[0]) <= kSideMost && local[1] >= -kDownMost && local[1] <= kUpMost && local[2] >= kAheadLeast && local[2] <= kAheadMost;
}
struct OnGun {
    bool on = false;       // the gun's light
    float local[3] = {};   // its place on the gun
    float along = 0.0f;    // its third axis against the barrel: +1 along it, -1 back along it
};
// gun: the game's own gun in the world (skin::GameGunBody). rows: a transform of the light's (16 floats).
inline OnGun PlaceOnGun(const float* gun, const float* rows) {
    OnGun o;
    if (!Finite(gun, 12) || !Finite(rows, 16))
        return o;
    OnPlacing(gun, rows + 12, o.local);
    const float z[3] = {gun[2], gun[6], gun[10]};
    const float size = std::sqrt(Dot(rows + 8, rows + 8));
    if (!(size > 1e-4f))
        return o;
    o.along = Dot(rows + 8, z) / size;
    o.on = InReach(o.local) && std::fabs(o.along) >= kAxisLeast;
    return o;
}

// Carried fast (a train, a boat): the gun was drawn a frame or two before the light is asked for, so the light stands that much of the way ahead of it.
// While the light goes on by a steady step a frame, faster than anyone runs, it's looked for one and two of those steps back too.
inline constexpr float kFastLeast = 0.10f;                      // metres a frame (7.2 m/s at 72)
inline constexpr float kStepChange = 0.03f, kStepShare = 0.1f;  // a step is the last one again within this (metres, and this share of it)
inline bool SameStep(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return std::sqrt(Dot(d, d)) <= kStepChange + kStepShare * std::sqrt(Dot(a, a));
}
struct Pace {
    float last[3] = {}, step[3] = {};
    bool haveLast = false, haveStep = false, fast = false;
};
inline void Note(Pace& p, const float* rows) {
    const float* at = rows + 12;
    if (!Finite(at, 3)) {
        p = Pace{};
        return;
    }
    if (p.haveLast) {
        const float d[3] = {at[0] - p.last[0], at[1] - p.last[1], at[2] - p.last[2]};
        if (!(Dot(d, d) > 1e-10f))
            return;  // (asked again in the same frame, or still: a carried one never is)
        p.fast = p.haveStep && Dot(d, d) >= kFastLeast * kFastLeast && SameStep(d, p.step);
        std::memcpy(p.step, d, sizeof(d));
        p.haveStep = true;
    }
    std::memcpy(p.last, at, sizeof(p.last));
    p.haveLast = true;
}
inline OnGun PlaceCarried(const float* gun, const float* rows, const Pace& p) {
    const OnGun now = PlaceOnGun(gun, rows);
    if (now.on || !p.fast)
        return now;
    float back[16];
    std::memcpy(back, rows, sizeof(back));
    for (int n = 0; n < 2; ++n) {
        for (int i = 0; i < 3; ++i)
            back[12 + i] -= p.step[i];
        if (const OnGun then = PlaceOnGun(gun, back); then.on)
            return then;
    }
    return now;
}

// Kept the gun's for a few frames past the last it was found on it: a fast turn puts the gun a frame behind the light, its axis then too far off (0.57 and
// 0.92 seen in the game, 2026-12-21), and the game's own dot flashed.
inline constexpr uint32_t kKeptFrames = 10;
struct Kept {
    bool have = false;
    uint32_t frame = 0;
    float along = 1.0f;
};
// True: the gun's light this frame. along: its axis's way, as last found.
inline bool Keep(Kept& k, const OnGun& on, uint32_t frame) {
    if (on.on) {
        k.have = true, k.frame = frame, k.along = on.along;
        return true;
    }
    return k.have && frame - k.frame <= kKeptFrames;
}

// ---- Its place on the gun, learned ----
// The gun was drawn a frame (or two) before the light is asked for, so while the view turns or walks the place read is off by that move: taken only
// from frames in which the light hardly moved, the stillest first.
inline constexpr float kStillMost = 0.004f;  // metres a frame (the turn's counted half a metre out)
struct Learned {
    bool have = false;
    float at[3] = {};
    float last[16] = {};
    bool haveLast = false;
    float still = 1e9f;  // the least move it was taken at
};
inline float MoveOf(const float* a, const float* b) {
    float d[3] = {a[12] - b[12], a[13] - b[13], a[14] - b[14]}, z[3] = {a[8] - b[8], a[9] - b[9], a[10] - b[10]};
    return std::sqrt(Dot(d, d)) + 0.5f * std::sqrt(Dot(z, z));
}
// True when this frame's was taken.
inline bool Learn(Learned& l, const float* rows, const float* local) {
    const float move = l.haveLast ? MoveOf(rows, l.last) : 1e9f;
    std::memcpy(l.last, rows, sizeof(l.last));
    l.haveLast = true;
    if (!(move <= kStillMost))
        return false;
    if (!l.have) {
        std::memcpy(l.at, local, sizeof(l.at));
        l.have = true;
        l.still = move;
        return true;
    }
    if (move > l.still * 1.5f + 0.0005f)
        return false;
    const float w = move < l.still * 0.5f ? 1.0f : 0.1f;
    for (int i = 0; i < 3; ++i)
        l.at[i] += (local[i] - l.at[i]) * w;
    l.still = std::min(l.still, move);
    return true;
}

// ---- The held gun this frame ----
// The gun as last drawn, its last move carried on: nothing for a tremor (the light would shake twice as much as the hand), nothing for a jump (a gun
// taken in the other hand, a turn by the stick), unless the step before was the same one (a player carried fast).
inline constexpr float kPi = 3.14159265f;
inline constexpr float kTurnMost = 20.0f, kMoveMost = 0.15f;  // degrees and metres a frame: more is a jump
struct Carried {
    float last[12] = {}, before[12] = {};
    uint32_t frame = 0;   // last's
    uint32_t apart = 1;   // the frames between the two
    float step[3] = {};   // the move a frame from the pose before `before` to it
    bool have = false, haveBefore = false, haveStep = false;
};
inline void Note(Carried& c, const float* placing, uint32_t frame) {
    if (c.have && frame == c.frame)
        return;
    c.haveStep = c.haveBefore;
    for (int r = 0; r < 3; ++r)
        c.step[r] = (c.last[r * 4 + 3] - c.before[r * 4 + 3]) / static_cast<float>(c.apart);
    c.haveBefore = c.have && frame - c.frame <= 3;
    c.apart = c.haveBefore ? frame - c.frame : 1;
    std::memcpy(c.before, c.last, sizeof(c.before));
    std::memcpy(c.last, placing, sizeof(c.last));
    c.frame = frame;
    c.have = true;
}
inline float Ramp(float v, float from, float to) { return std::clamp((v - from) / (to - from), 0.0f, 1.0f); }
inline void Ahead(const Carried& c, float frames, float* out) {
    std::memcpy(out, c.last, 12 * sizeof(float));
    if (!c.haveBefore || !(frames > 0.0f))
        return;
    const float n = static_cast<float>(c.apart);
    // The turn from one to the other: last times before's transpose.
    float t[9];
    for (int r = 0; r < 3; ++r)
        for (int k = 0; k < 3; ++k)
            t[r * 3 + k] = c.last[r * 4] * c.before[k * 4] + c.last[r * 4 + 1] * c.before[k * 4 + 1] + c.last[r * 4 + 2] * c.before[k * 4 + 2];
    float axis[3] = {t[7] - t[5], t[2] - t[6], t[3] - t[1]};
    const float twice = std::sqrt(Dot(axis, axis));
    const float angle = std::atan2(twice * 0.5f, (t[0] + t[4] + t[8] - 1.0f) * 0.5f);
    const float d[3] = {c.last[3] - c.before[3], c.last[7] - c.before[7], c.last[11] - c.before[11]};
    const float turn = angle * 180.0f / kPi / n, move = std::sqrt(Dot(d, d)) / n;
    const float each[3] = {d[0] / n, d[1] / n, d[2] / n};
    if (!(turn <= kTurnMost) || (!(move <= kMoveMost) && !(c.haveStep && SameStep(each, c.step))))
        return;
    const float on = frames / n * Ramp(move, 0.0003f, 0.003f);
    for (int r = 0; r < 3; ++r)
        out[r * 4 + 3] = c.last[r * 4 + 3] + d[r] * on;
    if (twice < 1e-6f)
        return;
    for (float& a : axis)
        a /= twice;
    const float by = angle * frames / n * Ramp(turn, 0.05f, 0.4f), s = std::sin(by), k = 1.0f - std::cos(by);
    const float R[9] = {1 + k * (axis[0] * axis[0] - 1), k * axis[0] * axis[1] - s * axis[2], k * axis[0] * axis[2] + s * axis[1],
                        k * axis[0] * axis[1] + s * axis[2], 1 + k * (axis[1] * axis[1] - 1), k * axis[1] * axis[2] - s * axis[0],
                        k * axis[0] * axis[2] - s * axis[1], k * axis[1] * axis[2] + s * axis[0], 1 + k * (axis[2] * axis[2] - 1)};
    for (int r = 0; r < 3; ++r)
        for (int col = 0; col < 3; ++col)
            out[r * 4 + col] = R[r * 3] * c.last[col] + R[r * 3 + 1] * c.last[4 + col] + R[r * 3 + 2] * c.last[8 + col];
}

// ---- The transform the game is given ----
// The light at local on the held gun, along its barrel. along's sign: which way the light's third axis points in the game's own (both turns keep the
// right hand: the first axis turned with it).
inline void Transform(const float* gun, const float* local, float along, float* rows) {
    const float s = along < 0.0f ? -1.0f : 1.0f;
    const float sign[3] = {s, 1.0f, s};
    for (int axis = 0; axis < 3; ++axis) {
        for (int i = 0; i < 3; ++i)
            rows[axis * 4 + i] = sign[axis] * gun[i * 4 + axis];
        rows[axis * 4 + 3] = 0.0f;
    }
    FromPlacing(gun, local, rows + 12);
    rows[15] = 1.0f;
}

// A flashlight's place before it's learned: the AKS-74u's, from the game's files (aks74u-attachments.md section 4); any other gun's near enough (a
// patch 2 m off is 3 cm off for a second or two).
inline constexpr float kTorchAt[3] = {0.0332f, 0.0391f, 0.6568f};

// ---- What's done with a light ----
enum What : int { kLeave = 0, kMove, kDark };
// mode: "lightmove" 0 off, 1 on, 2 its lines alone. dark: "laserdot 1" draws the held gun's dot itself, so the game's own laser gives no light.
inline What WhatFor(int mode, bool onGun, bool laser, bool dark, bool haveGun) {
    if (laser && dark && onGun)
        return kDark;
    if (mode == 1 && onGun && haveGun)
        return kMove;
    return kLeave;
}

// ---- weapon.txt ----
struct Word {
    int mode = kOnByDefault ? 1 : 0;
    float ahead = kAheadByDefault;
};

}  // namespace lightmove
