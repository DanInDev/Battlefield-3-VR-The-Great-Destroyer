#pragma once
// The thrown knife against a man (weapon.txt "knifefree"; knifefree.h throws it, knifethrown.inl has this in the game, stabkill.h says who may die of it). His
// body is the stab's: his own joints as he's drawn with a man's flesh on them (knifestab.h Flesh).
//   - The blade's any part first against him, at kKillSpeed or more: it goes in and he dies of it as of a stab. It stays in the part of him it went into, its
//     point no deeper than half through him, and goes where that part goes.
//   - Its handle or its guard first, or slower: it knocks against him and falls away from him.
//   - A wall known to be between: neither.
// Once he's dead it stays only where his joints are still to be read and move as a falling body's (Hold): else it falls beside him, never left in the air.
// Pure and header only (tools/knifethrowntest.cpp).

#include <cmath>
#include <cstdint>
#include <cstring>

#include "knifefree.h"
#include "knifestab.h"

namespace knifethrown {

using knifefree::Dot;
using knifefree::Length;
using knifestab::Flesh;
using knifestab::Outside;
using knifestab::Part;
using knifestab::Unit;

constexpr float kKillSpeed = 2.5f;      // m/s of what of the blade meets him
constexpr float kStep = 0.015f;         // m between two places of the knife tried in one picture
constexpr int kStepsMost = 48;
constexpr float kJumpMost = 1.5f;       // m in one picture: put elsewhere, not flown
constexpr float kDeep = 0.10f;          // m the point goes in at most ...
constexpr float kDeepShare = 1.3f;      // ... and this share of the part's half thickness
constexpr float kSlantMost = 0.6428f;   // it stands in him within 50 degrees of straight in (a flat or an edge that met him first turned to that)
constexpr float kBounce = 0.25f, kBounceUp = 0.4f;  // what a knock leaves of its speed away from him, and m/s up

// Along the knife, its own y: the handle (pommel, middle, guard) and the blade to its tip.
constexpr int kPoints = 8, kFirstBlade = 3;
inline constexpr float kAlongIt[kPoints] = {0.080f, 0.020f, -0.045f, -0.085f, -0.125f, -0.165f, -0.205f, -0.243f};

inline void Between(const float* a, const float* b, float t, float* out) {
    for (int i = 0; i < 12; ++i)
        out[i] = a[i] + (b[i] - a[i]) * t;
    float x[3] = {out[0], out[4], out[8]}, y[3] = {out[1], out[5], out[9]}, z[3];
    if (!Unit(y))
        return;
    const float d = Dot(x, y);
    for (int i = 0; i < 3; ++i)
        x[i] -= y[i] * d;
    if (!Unit(x))
        return;
    knifestab::Cross(x, y, z);
    for (int i = 0; i < 3; ++i)
        out[i * 4] = x[i], out[i * 4 + 1] = y[i], out[i * 4 + 2] = z[i];
}
inline void PointOf(const float* pose, float y, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = pose[i * 4 + 3] + pose[i * 4 + 1] * y;
}
// The way out of a part's skin at a place.
inline void OutOf(const Part& p, const float* at, float* n) {
    const float e = 0.004f, here = Outside(p, at);
    for (int i = 0; i < 3; ++i) {
        float q[3] = {at[0], at[1], at[2]};
        q[i] += e;
        n[i] = Outside(p, q) - here;
    }
    if (!Unit(n))
        n[0] = n[2] = 0.0f, n[1] = 1.0f;
}

struct Met {
    bool met = false, blade = false;
    int part = 0;
    float share = 1.0f;     // of the picture's way
    float at[3] = {};       // where on his skin
    float out[3] = {};      // the way out of him there
    float speed = 0.0f;     // of the point of the knife that met him
    float pose[12] = {};    // the knife there
};
// The knife's way in one picture (was -> now, its own space into the world's) against one body: what of it meets him first.
inline Met Meets(const Flesh& h, const float* was, const float* now, float dt) {
    Met m;
    float most = 0.0f, step[kPoints] = {};
    for (int k = 0; k < kPoints; ++k) {
        float a[3], b[3];
        PointOf(was, kAlongIt[k], a), PointOf(now, kAlongIt[k], b);
        for (int i = 0; i < 3; ++i)
            a[i] = b[i] - a[i];
        step[k] = Length(a);
        most = std::fmax(most, step[k]);
    }
    if (!(most < kJumpMost) || !(dt > 1e-4f))
        return m;
    const int steps = 1 + static_cast<int>(std::fmin(most / kStep, static_cast<float>(kStepsMost - 1)));
    for (int s = 0; s <= steps && !m.met; ++s) {
        const float t = static_cast<float>(s) / static_cast<float>(steps);
        float pose[12];
        Between(was, now, t, pose);
        float deepest = 0.0f;
        int which = -1, part = 0;
        for (int k = 0; k < kPoints; ++k) {
            float q[3];
            int p = 0;
            PointOf(pose, kAlongIt[k], q);
            if (const float d = Outside(h, q, &p); d < deepest)
                deepest = d, which = k, part = p;
        }
        if (which < 0)
            continue;
        m.met = true;
        m.blade = which >= kFirstBlade;
        m.part = part;
        m.share = t;
        m.speed = step[which] / dt;
        std::memcpy(m.pose, pose, sizeof(m.pose));
        PointOf(pose, kAlongIt[which], m.at);
        OutOf(h.part[part], m.at, m.out);
        for (int i = 0; i < 3; ++i)
            m.at[i] -= m.out[i] * deepest;  // (back out to his skin: deepest under 0)
    }
    return m;
}
inline bool Kills(const Met& m) { return m.met && m.blade && m.speed >= kKillSpeed; }

// A surface on its way that is before him: he's behind a wall. from: where it was let go of, or last known in the open.
inline bool Behind(const knifefree::Face& f, const float* from, const float* at) {
    if (!f.have)
        return false;
    float a[3], b[3], across[3];
    for (int i = 0; i < 3; ++i)
        a[i] = from[i] - f.point[i], b[i] = at[i] - f.point[i];
    const float da = Dot(a, f.normal), db = Dot(b, f.normal);
    if (!(da > 0.0f) || !(db < -0.03f))
        return false;
    const float t = da / (da - db);
    for (int i = 0; i < 3; ++i)
        across[i] = a[i] + (b[i] - a[i]) * t;
    return Length(across) < 0.6f;
}

// Where it stands in him: the knife as it met him, its blade no more than 50 degrees off straight in, its point in by kDeep at most.
inline void In(const Flesh& h, const Met& m, float* out) {
    std::memcpy(out, m.pose, 12 * sizeof(float));
    float way[3] = {-out[1], -out[5], -out[9]};
    const float in[3] = {-m.out[0], -m.out[1], -m.out[2]};
    const float c = Dot(way, in);
    if (c < kSlantMost) {
        float axis[3];
        knifestab::Cross(way, in, axis);
        if (!Unit(axis)) {
            const float x[3] = {out[0], out[4], out[8]};
            std::memcpy(axis, x, sizeof(axis));
        }
        const float turn = std::acos(std::fmax(-1.0f, std::fmin(1.0f, c))) - std::acos(kSlantMost), cs = std::cos(turn), sn = std::sin(turn);
        for (int k = 0; k < 3; ++k) {
            const float v[3] = {out[k], out[4 + k], out[8 + k]};
            float x[3];
            knifestab::Cross(axis, v, x);
            const float d = Dot(axis, v);
            for (int i = 0; i < 3; ++i)
                out[i * 4 + k] = v[i] * cs + x[i] * sn + axis[i] * d * (1.0f - cs);
        }
        way[0] = -out[1], way[1] = -out[5], way[2] = -out[9];
    }
    const Part& p = h.part[m.part];
    const float deep = std::fmin(kDeep, kDeepShare * std::fmin(p.ra, p.rb) * p.flat);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = m.at[i] + way[i] * (deep + knifehand::kTip[1]);  // (its tip that far in: the tip is at kTip along -way ...)
    float tip[3];
    knifehand::Transform(out, knifehand::kTip, tip);  // (... and a little aside of the knife's middle line)
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += m.at[i] + way[i] * deep - tip[i];
}

// In him: the knife in the space of the part it went into.
struct Hold {
    bool on = false;
    int part = 0;
    float local[12] = {};
    float at[3] = {};        // the part's place the frame before
    bool dead = false;
    uint64_t deadAt = 0;
    float deadFrom[3] = {};  // ... as he died
    bool fell = false;       // his joints moved as a body that falls since
};
inline void PartMiddle(const Part& p, float* m) {
    for (int i = 0; i < 3; ++i)
        m[i] = 0.5f * (p.a[i] + p.b[i]);
}
inline void Put(Hold& k, const Flesh& h, int part, const float* pose) {
    k = Hold{};
    k.on = true, k.part = part;
    const Part& p = h.part[part];
    const float* axes[3] = {p.w, p.u, p.f};
    for (int c = 0; c < 4; ++c) {
        float v[3];
        for (int i = 0; i < 3; ++i)
            v[i] = pose[i * 4 + c] - (c == 3 ? p.a[i] : 0.0f);
        for (int r = 0; r < 3; ++r)
            k.local[r * 4 + c] = Dot(v, axes[r]);
    }
    PartMiddle(p, k.at);
}
inline void Where(const Hold& k, const Flesh& h, float* pose) {
    const Part& p = h.part[k.part];
    for (int i = 0; i < 3; ++i)
        for (int c = 0; c < 4; ++c)
            pose[i * 4 + c] = p.w[i] * k.local[c] + p.u[i] * k.local[4 + c] + p.f[i] * k.local[8 + c] + (c == 3 ? p.a[i] : 0.0f);
}
enum class Falls : uint8_t { kNo, kUnread, kJumped, kFrozen, kLives };
inline const char* FallsWord(Falls f) {
    switch (f) {
    case Falls::kUnread: return "his joints aren't to be read any more";
    case Falls::kJumped: return "his joints jumped";
    case Falls::kFrozen: return "he is dead and his joints stand still: they aren't his body's any more";
    case Falls::kLives: return "he didn't die of it";
    default: return "";
    }
}
constexpr float kPartJump = 0.6f;       // m in one picture
constexpr uint64_t kFellWithinMs = 350; // dead: his joints have moved kFellBy by then, or they're a picture of him that stands
constexpr float kFellBy = 0.12f;
// This frame: bones: his own joints were read (his body as posed counts only while he lives and none ever were: never here). True: it stays in him, pose where.
inline Falls Follow(Hold& k, const Flesh& h, bool bones, bool dead, uint64_t now, float* pose) {
    if (!bones || !h.part[k.part].on)
        return Falls::kUnread;
    float m[3], d[3];
    PartMiddle(h.part[k.part], m);
    for (int i = 0; i < 3; ++i)
        d[i] = m[i] - k.at[i];
    if (!(Length(d) < kPartJump))
        return Falls::kJumped;
    std::memcpy(k.at, m, sizeof(m));
    if (dead && !k.dead)
        k.dead = true, k.deadAt = now, std::memcpy(k.deadFrom, m, sizeof(m));
    if (k.dead && !k.fell) {
        for (int i = 0; i < 3; ++i)
            d[i] = m[i] - k.deadFrom[i];
        k.fell = Length(d) >= kFellBy;
        if (!k.fell && now - k.deadAt > kFellWithinMs)
            return Falls::kFrozen;
    }
    Where(k, h, pose);
    return knifehand::Finite(pose, 12) ? Falls::kNo : Falls::kUnread;
}

// After a knock: where it goes. velocity: the knife's before.
inline void Off(const Met& m, const float* velocity, float* v) {
    const float in = Dot(velocity, m.out);
    for (int i = 0; i < 3; ++i)
        v[i] = (velocity[i] - m.out[i] * in) * 0.4f + m.out[i] * std::fmax(0.5f, -in * kBounce);
    v[1] += kBounceUp;
}

}  // namespace knifethrown
