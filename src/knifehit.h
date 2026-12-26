#pragma once
// What a knife's real swing does to the soldier it reaches, beside the game's own attack (knifestrike.h presses that): the owner's knife of 2026-11-30
// ("physics collision in a sense where he gets attacked, he gets damaged, and his body sort of like moves within the knife as well") and of 2026-12-02
// (docs/research/knife.md section 10). weapon.txt "knifeswing 1" (off with no line: kOnByDefault). Four parts, each with its own word:
//
//   - the blade against the soldiers' own bodies ("knifebody"): the blade's sweep since the frame before (guard and tip to guard and tip) against each
//     near soldier's body, standing, crouched or prone, where the game's own server has him: his own bones' capsules (knifebones.h, "knifebones"), or one
//     round all of him when those can't be read. The game's cast (knifestrike.h's) is asked too; whether the
//     client's cast meets a soldier's capsule at all was never seen in the game, and this one doesn't need it;
//   - never through a wall ("knifewall"): a soldier met, by either, is struck only once a cast of the game's from the game's own eye to that point, the
//     world alone, comes back with nothing before it;
//   - his body moved the way of the swing ("knifepush"): the game's own character physics has a velocity added to its next step and then cleared (below),
//     given each step till he has moved as far as the swing's speed is worth, his own collisions on (a wall behind him stops him). Begun once the game's
//     hit has taken health of him ("knifepush 1 early": an enemy's from the press, once his side is proved in the game). A man it kills falls as
//     the game's own body: not moved here (the knife's shot has an impulse of its own, ImpactImpulse 20; "knifeimpulse N" that many times it, to try);
//   - the hit as the blade lands ("knifefast"): the knife's shot is let go 0.3 s after its press (its data's SpawnDelay); for a strike kFastDelay instead,
//     its own again after. Never where the game may play its takedown (MayTakedown): that has the game's own time.
//
// Where a soldier is, in the game's memory (bf3.exe 1.6.0.0's addresses; the 2026-12-10 update's code is the same, byte for byte, elsewhere):
//   ServerSoldierEntity (vtable 0x020E1268): +0x20 its health (god.cpp), +0xA4 its team (its setter, slot 72 0x00AB7DA0; its player's +0x31C put there
//   as he gets one, 0x00AC4CBA; the game's own friendly fire, 0x0081878E, compares the two; its data's +0x74 at its making, 0x011BB2F0. +0xA0, slot
//   55's getter, is another thing of its data's, +0x78, and was read as the side till 2026-12-22), +0x194 its CharacterPhysicsEntity (its getter,
//   slot 84 0x00AB7F80; the client's soldier's +0x164, slot 86).
//   CharacterPhysicsEntity (vtable 0x0207FBD8, poseread.h's too): +0x60 its Havok character proxy, +0xE0 a rigid body in its place (0 none); +0x78 bit 0
//   in the world; +0x7C its pose; +0x120 the way out of its BACK (hkpCharacterInput's m_forward: 0x0059230C; seen in the game on 2026-12-22: five men
//   whose faces and guns were toward the player read as 141 to 174 degrees off him, one whose back was before him as 7). Its place, getPosition (slots 27-29's 0x005872B0): the
//   body's +0x120, else [[proxy + 0x60] + 0x18] + 0x30 (0x015F67F0); its velocity, getLinearVelocity (slot 27 0x005872F0): the body's +0x1B0, else the
//   proxy's +0x40 (0x015F6830).
//   +0x100: the velocity added to its next step: "add" 0x00587260 adds to it; the character's update adds it to the velocity its state gave
//   (0x00592592: movaps xmm1, [esi+100h] ... addps), hands the sum to the proxy (setLinearVelocity 0x015F6840) and clears it (0x005925CA). So a velocity
//   written there moves him through one step with the game's own collision, and nothing of it stays.
// Each is borne out before anything is read or written (Prove: the getters' own bytes, found through the vtables gamebuild.h knows, and the add's and the
// update's at their distance from one of them): one that isn't, the parts that need it stay off, said.
//
// Pure, header only: memory through the caller's reader (knifereact.cpp's guarded one; a made-up image and the two bf3_mem images in
// tools/knifehittest.cpp), never directly.

#include <cmath>
#include <cstdint>
#include <cstring>

#include "poseread.h"

namespace knifehit {

constexpr bool kOnByDefault = false;  // no "knifeswing" line: off, as it was, till it's been filmed and tried

constexpr uint32_t kHealthAt = 0x20, kTeamAt = 0xA4, kServerPhysicsAt = 0x194;
constexpr uint32_t kProxyAt = 0x60, kFlagsAt = 0x78, kPoseAt = 0x7C, kBodyAt = 0xE0, kAddAt = 0x100, kForwardAt = 0x120;
constexpr uint32_t kProxyPhantomAt = 0x60, kPhantomMotionAt = 0x18, kMotionPlaceAt = 0x30, kProxyVelocityAt = 0x40, kBodyPlaceAt = 0x120, kBodyVelocityAt = 0x1B0;
constexpr int kTeamSlot = 72, kPhysicsSlot = 84, kVelocitySlot = 27, kPlaceSlot = 29;
constexpr int32_t kAddFromVelocity = -0x90, kStepFromVelocity = 0xB2A2;  // the add 0x00587260 and the update's 0x00592592 from 0x005872F0 (both builds')

constexpr const char* kTeamBytes = "8B 44 24 04 56 8B F1 3B 86 A4 00 00 00 74 13 50";
constexpr const char* kPhysicsBytes = "8B 81 94 01 00 00 C3";
constexpr const char* kVelocityBytes = "8B 81 E0 00 00 00 85 C0 74 06 05 B0 01 00 00 C3 8B 49 60 E9";
constexpr const char* kPlaceBytes = "8B 81 E0 00 00 00 85 C0 74 06 05 20 01 00 00 C3 8B 49 60 E9";
constexpr const char* kProxyPlaceBytes = "8B 41 60 8B 40 18 83 C0 30 C3";
constexpr const char* kProxyVelocityBytes = "8D 41 40 C3";
constexpr const char* kAddBytes = "55 8B EC 83 E4 F0 8B 45 08 0F 28 81 00 01 00 00 0F 28 08 0F 58 C1 0F 29 81 00 01 00 00";
constexpr const char* kStepBytes =
    "0F 28 8E 00 01 00 00 0F 28 84 24 50 01 00 00 8B 4E 60 0F 58 C1 0F 28 4C 24 30 8D 54 24 40 0F C6 C8 ED 0F C6 C1 64 52 0F 29 44 24 44 E8 ?? ?? ?? ?? 0F "
    "10 44 24 30 33 DB 0F 11 86 00 01 00 00";

inline bool Finite3(const float* v) {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}
inline float Dot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
inline float Length(const float* v) {
    return std::sqrt(Dot(v, v));
}

// What of the game's code is as read: reading a soldier (place), his team, and giving him a velocity (push).
struct Proof {
    bool place = false, team = false, push = false;
};
template <class Reader>
Proof Prove(const Reader& read, uint32_t serverSoldierVtable, uint32_t physicsVtable) {
    using poseread::Matches;
    using poseread::Word;
    Proof p;
    const auto code = [&](uint32_t vtable, int slot) { return Word(read, vtable + 4u * static_cast<uint32_t>(slot)); };
    const uint32_t physics = code(serverSoldierVtable, kPhysicsSlot), place = code(physicsVtable, kPlaceSlot), velocity = code(physicsVtable, kVelocitySlot);
    // (Where the tail jump goes: its E9 is the pattern's 20th byte.)
    const auto jump = [&](uint32_t from) { return from + 24u + Word(read, from + 20u); };
    if (!physics || !place || !velocity)
        return p;
    p.place = Matches(read, physics, kPhysicsBytes) && Matches(read, place, kPlaceBytes) && Matches(read, jump(place), kProxyPlaceBytes) &&
              Matches(read, velocity, kVelocityBytes) && Matches(read, jump(velocity), kProxyVelocityBytes);
    p.team = p.place && Matches(read, code(serverSoldierVtable, kTeamSlot), kTeamBytes);
    p.push = p.place && Matches(read, velocity + static_cast<uint32_t>(kAddFromVelocity), kAddBytes) &&
             Matches(read, velocity + static_cast<uint32_t>(kStepFromVelocity), kStepBytes);
    return p;
}

// A soldier as read.
struct Man {
    uint32_t entity = 0;    // the server's soldier (0: read from his physics alone)
    uint32_t physics = 0;
    bool live = false;      // his physics in the world
    float at[3] = {};       // his physics' own place
    float velocity[3] = {};
    float forward[3] = {};  // the way he faces: level, unit; faced false: not known
    bool faced = false;
    int pose = 0;           // poseread's: 0 standing, 1 crouched, 2 prone
    bool settled = false;   // ... and not changing to another
    float health = 0.0f;
    int team = -1;          // -1 not known
};
template <class Reader>
bool ReadPhysics(const Reader& read, uint32_t physics, uint32_t physicsVtable, Man& out) {
    using poseread::Word;
    if (!physics || Word(read, physics) != physicsVtable)
        return false;
    out.physics = physics;
    const uint32_t body = Word(read, physics + kBodyAt), proxy = Word(read, physics + kProxyAt);
    uint32_t place = 0, velocity = 0;
    if (body) {
        place = body + kBodyPlaceAt, velocity = body + kBodyVelocityAt;
    } else if (proxy) {
        const uint32_t phantom = Word(read, proxy + kProxyPhantomAt), motion = phantom ? Word(read, phantom + kPhantomMotionAt) : 0;
        place = motion ? motion + kMotionPlaceAt : 0, velocity = proxy + kProxyVelocityAt;
    }
    if (!place || !read(place, out.at, sizeof(out.at)) || !Finite3(out.at) || !read(velocity, out.velocity, sizeof(out.velocity)) || !Finite3(out.velocity))
        return false;
    uint8_t flags = 0;
    out.live = read(physics + kFlagsAt, &flags, 1) && (flags & 1);
    const uint32_t pose = Word(read, physics + kPoseAt);
    out.pose = pose <= 2 ? static_cast<int>(pose) : 0;
    out.settled = pose <= 2 && Word(read, physics + poseread::kTarget) == pose;
    float f[3] = {};
    out.faced = false;
    if (read(physics + kForwardAt, f, sizeof(f)) && Finite3(f)) {
        const float n = std::sqrt(f[0] * f[0] + f[2] * f[2]);
        if (n > 0.5f && n < 1.1f && std::fabs(f[1]) < 0.9f) {
            out.forward[0] = -f[0] / n, out.forward[1] = 0.0f, out.forward[2] = -f[2] / n;  // (the game's points out of his back)
            out.faced = true;
        }
    }
    return true;
}
template <class Reader>
bool ReadSoldier(const Reader& read, uint32_t entity, uint32_t soldierVtable, uint32_t physicsVtable, bool teamKnown, Man& out) {
    using poseread::Word;
    out = Man{};
    if (!entity || Word(read, entity) != soldierVtable || !ReadPhysics(read, Word(read, entity + kServerPhysicsAt), physicsVtable, out))
        return false;
    out.entity = entity;
    if (!read(entity + kHealthAt, &out.health, sizeof(out.health)) || !std::isfinite(out.health))
        return false;
    const uint32_t team = Word(read, entity + kTeamAt);
    out.team = teamKnown && team >= 1 && team <= 16 ? static_cast<int>(team) : -1;
    return true;
}

// ---------------------------------------------------------------------- his body ----------------------------------------------------------------------
// The physics' place is his feet, or his capsule's middle: told by the player's own (his eye's height over his own place in the same pose).
constexpr float kEye[3] = {1.6f, 1.0f, 0.3f};      // m: the eye over the feet by the pose (ground.h)
constexpr float kMiddle[3] = {0.9f, 0.6f, 0.25f};  // m: a capsule's middle over the feet
// How far a soldier's feet are under his physics' place (0: it is his feet), by the player's own eye over his own place.
inline float FeetUnder(float eyeOverPlace, int pose) {
    const int p = pose >= 0 && pose <= 2 ? pose : 0;
    if (!std::isfinite(eyeOverPlace))
        return 0.0f;
    const float feet = std::fabs(eyeOverPlace - kEye[p]), middle = std::fabs(eyeOverPlace - (kEye[p] - kMiddle[p]));
    return middle < feet ? 1.0f : 0.0f;  // (a share of kMiddle: each soldier's own pose has its own)
}
// ... decided once: which of the two it is belongs to the engine, not to the frame (the pose changes only as a change of stance ends, the eye all through
// it). Only from the player settled in his stance and his eye still, kFeetLooks looks running the same, kFeetApartMs apart; till then the last such look.
constexpr int kFeetLooks = 4;
constexpr uint64_t kFeetApartMs = 100;
constexpr float kEyeStill = 0.02f;  // m between two looks
struct Feet {
    float share = 0.0f;
    bool decided = false;
    int same = 0;
    float eyeWas = 0.0f;
    uint64_t at = 0;
    bool had = false;
};
inline void FeetLook(Feet& f, uint64_t nowMs, float eyeOverPlace, int pose, bool settled) {
    if (f.decided || (f.had && nowMs - f.at < kFeetApartMs))
        return;
    const bool still = f.had && std::fabs(eyeOverPlace - f.eyeWas) < kEyeStill;
    f.had = std::isfinite(eyeOverPlace) && settled && pose >= 0 && pose <= 1;  // (prone the two are 25 cm apart: too near to tell)
    f.at = nowMs, f.eyeWas = eyeOverPlace;
    if (!f.had || !still) {
        f.same = 0;
        return;
    }
    const float share = FeetUnder(eyeOverPlace, pose);
    f.same = share == f.share ? f.same + 1 : 1;
    f.share = share;
    f.decided = f.same >= kFeetLooks;
}
// A capsule from the hips' height to the head, or along him when he's prone.
struct Body {
    float a[3] = {}, b[3] = {};
    float radius = 0.0f;
};
constexpr float kRadius = 0.27f;       // m: a chest's half width, a little over (the server's place is a step or two from the drawn one)
constexpr float kLow = 0.25f;          // m: the lowest of the axis over his feet
constexpr float kTop[2] = {1.60f, 1.05f};  // m: its top, standing and crouched (the head's middle)
inline Body BodyOf(const Man& m, float feetShare) {
    Body o;
    const int p = m.pose >= 0 && m.pose <= 2 ? m.pose : 0;
    const float feet = m.at[1] - feetShare * kMiddle[p];
    o.radius = kRadius;
    for (int i = 0; i < 3; ++i)
        o.a[i] = o.b[i] = m.at[i];
    if (p == 2) {
        const float f[3] = {m.faced ? m.forward[0] : 0.0f, 0.0f, m.faced ? m.forward[2] : 1.0f};
        for (int i = 0; i < 3; ++i)
            o.a[i] -= f[i] * 0.8f, o.b[i] += f[i] * 0.8f;
        o.a[1] = o.b[1] = feet + 0.2f;
    } else {
        o.a[1] = feet + kLow, o.b[1] = feet + kTop[p];
    }
    return o;
}

// The nearest points of two segments (p..q on the first, c..d the second), and how far apart.
inline float Nearest(const float* p, const float* q, const float* c, const float* d, float* onFirst, float* onSecond) {
    float u[3], v[3], w[3];
    for (int i = 0; i < 3; ++i)
        u[i] = q[i] - p[i], v[i] = d[i] - c[i], w[i] = p[i] - c[i];
    const float a = Dot(u, u), e = Dot(v, v), f = Dot(v, w);
    const auto clamp = [](float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; };
    float s = 0.0f, t = 0.0f;
    if (a > 1e-9f && e > 1e-9f) {
        const float b = Dot(u, v), g = Dot(u, w), den = a * e - b * b;
        s = den > 1e-9f ? clamp((b * f - g * e) / den) : 0.0f;
        t = (b * s + f) / e;
        if (t < 0.0f)
            t = 0.0f, s = clamp(-g / a);
        else if (t > 1.0f)
            t = 1.0f, s = clamp((b - g) / a);
    } else if (a > 1e-9f) {
        s = clamp(-Dot(u, w) / a);
    } else if (e > 1e-9f) {
        t = clamp(f / e);
    }
    float gap[3];
    for (int i = 0; i < 3; ++i) {
        onFirst[i] = p[i] + u[i] * s;
        onSecond[i] = c[i] + v[i] * t;
        gap[i] = onFirst[i] - onSecond[i];
    }
    return Length(gap);
}

// The blade swept from its guard and tip of the frame before to this frame's (was null: this frame's alone) against a body: whether it met him, and the
// first point of him it met, half way in from his skin (so the game's own hit, aimed there, has him to hit), and how far along the sweep.
constexpr float kStepAlong = 0.04f;  // m of the tip's or the guard's way between two of the sweep's blades
constexpr int kStepsMost = 16;
inline bool Meets(const float* guardWas, const float* tipWas, const float* guard, const float* tip, const Body& body, float* point, float* along = nullptr) {
    const bool swept = guardWas && tipWas && Finite3(guardWas) && Finite3(tipWas);
    if (!Finite3(guard) || !Finite3(tip))
        return false;
    int steps = 1;
    if (swept) {
        float g[3], t[3];
        for (int i = 0; i < 3; ++i)
            g[i] = guard[i] - guardWas[i], t[i] = tip[i] - tipWas[i];
        const float goes = std::fmax(Length(g), Length(t));
        steps = goes > kStepAlong * (kStepsMost - 1) ? kStepsMost : 1 + static_cast<int>(goes / kStepAlong);
    }
    for (int k = 1; k <= steps; ++k) {
        const float s = static_cast<float>(k) / static_cast<float>(steps);
        float g[3], t[3], onBlade[3], onBody[3];
        for (int i = 0; i < 3; ++i) {
            g[i] = swept ? guardWas[i] + (guard[i] - guardWas[i]) * s : guard[i];
            t[i] = swept ? tipWas[i] + (tip[i] - tipWas[i]) * s : tip[i];
        }
        const float gap = Nearest(g, t, body.a, body.b, onBlade, onBody);
        if (gap > body.radius)
            continue;
        const float in = gap > 0.5f * body.radius ? 0.5f * body.radius / gap : 1.0f;
        for (int i = 0; i < 3; ++i)
            point[i] = onBody[i] + (onBlade[i] - onBody[i]) * in;
        if (along)
            *along = s;
        return true;
    }
    return false;
}

// The points of a body to aim the game's hit at when the one the blade met is outside the aim's limit (a stab at his chest from close is 30 degrees and
// more under a level look): along him from that height, up first (his head's height, where the player looks), then down. False after the last.
constexpr float kAimStep = 0.06f;
inline bool AimPoint(const Body& body, const float* met, int k, float* out) {
    float u[3], w[3];
    for (int i = 0; i < 3; ++i)
        u[i] = body.b[i] - body.a[i], w[i] = met[i] - body.a[i];
    const float n = Length(u);
    if (k < 0 || n < 1e-3f)
        return false;
    float s = Dot(w, u) / n;
    s = s < 0.0f ? 0.0f : s > n ? n : s;
    const int up = static_cast<int>((n - s) / kAimStep), down = static_cast<int>(s / kAimStep);
    if (k < up)
        s += kAimStep * static_cast<float>(k + 1);
    else if (k - up < down)
        s -= kAimStep * static_cast<float>(k - up + 1);
    else
        return false;
    for (int i = 0; i < 3; ++i)
        out[i] = body.a[i] + u[i] / n * s;
    return true;
}

// The way from him to the player against his own forward, degrees (0: he faces the player; under 0: his facing not known). The game's own takedown won't
// have his front's 150 degrees (MeleeCommonSettings InvalidMeleeAttackZone: 75 each side): past that, less a margin, it may play one.
constexpr float kBehind = 70.0f;
inline float FacingOff(const Man& m, const float* eye) {
    const float d[2] = {eye[0] - m.at[0], eye[2] - m.at[2]};
    const float n = std::sqrt(d[0] * d[0] + d[1] * d[1]);
    if (!m.faced || !std::isfinite(n) || n < 0.02f)
        return -1.0f;
    float c = (m.forward[0] * d[0] + m.forward[2] * d[1]) / n;
    c = c < -1.0f ? -1.0f : c > 1.0f ? 1.0f : c;
    return std::acos(c) * 180.0f / 3.14159265f;
}

// Where the game may play its takedown, or his facing can't say it won't: its own time to do it then, and he isn't moved before its hit.
inline bool MayTakedown(float facingOff) {
    return !(facingOff >= 0.0f && facingOff < kBehind);
}

// Which of the men the blade is in this frame to ask about: one that a wall was before in this swing only when there's no other (tried again all the
// same: the hand may have come round the corner), then the one the sweep came to first.
struct Refused {
    uint32_t entity[4] = {}, swing = 0;
    int next = 0;
};
inline void Refuse(Refused& r, uint32_t entity, uint32_t swing) {
    if (r.swing != swing)
        r = Refused{}, r.swing = swing;
    for (const uint32_t e : r.entity)
        if (e == entity)
            return;
    r.entity[r.next++ % 4] = entity;
}
inline bool WasRefused(const Refused& r, uint32_t entity, uint32_t swing) {
    if (r.swing == swing && entity)
        for (const uint32_t e : r.entity)
            if (e == entity)
                return true;
    return false;
}
inline bool Before(bool refused, float along, bool bestRefused, float bestAlong) {
    return refused != bestRefused ? !refused : along < bestAlong;
}

// A wall between: the cast from the game's eye to the point (the world alone) met something this much before it.
constexpr float kWallShort = 0.10f;  // m
inline bool WallBefore(bool hit, float along, const float* from, const float* to) {
    float d[3];
    for (int i = 0; i < 3; ++i)
        d[i] = to[i] - from[i];
    return hit && std::isfinite(along) && along * Length(d) < Length(d) - kWallShort;
}

// ---------------------------------------------------------------------- his push ----------------------------------------------------------------------
// How far a swing moves him, and how fast: 2 m/s (a swing's least) 0.2 m, 5 m/s 0.45 m; "knifepush N" times it.
constexpr float kPushMost = 0.6f;      // m, whatever the word asks
constexpr uint64_t kPushMs = 450;      // over by then, however far he got
constexpr uint64_t kPushWaitMs = 700;  // the game's hit awaited this long (its own 0.3 s, and the server's steps)
inline float PushFar(float speed, float scale) {
    const float goes = (0.04f + 0.082f * (std::isfinite(speed) ? speed : 0.0f)) * scale;
    return goes < 0.0f ? 0.0f : goes > kPushMost ? kPushMost : goes;
}
inline float PushFast(float speed) {
    const float v = 0.6f * (std::isfinite(speed) ? speed : 0.0f);
    return v < 1.5f ? 1.5f : v > 3.0f ? 3.0f : v;
}
// The way he goes: the swing's, level; what of it is toward the player taken out (a slash on its way back never pulls him in); none left, straight away.
inline void PushWay(const float* swing, const float* eye, const float* at, float* way) {
    float away[2] = {at[0] - eye[0], at[2] - eye[2]};
    const float n = std::sqrt(away[0] * away[0] + away[1] * away[1]);
    if (std::isfinite(n) && n > 0.02f)
        away[0] /= n, away[1] /= n;
    else
        away[0] = away[1] = 0.0f;
    float w[2] = {swing && std::isfinite(swing[0]) ? swing[0] : 0.0f, swing && std::isfinite(swing[2]) ? swing[2] : 0.0f};
    float m = std::sqrt(w[0] * w[0] + w[1] * w[1]);
    if (m > 1e-4f)
        w[0] /= m, w[1] /= m;
    const float back = w[0] * away[0] + w[1] * away[1];
    if (back < 0.0f)
        w[0] -= back * away[0], w[1] -= back * away[1];
    m = std::sqrt(w[0] * w[0] + w[1] * w[1]);
    if (m < 0.2f)
        w[0] = away[0], w[1] = away[1], m = std::sqrt(w[0] * w[0] + w[1] * w[1]);
    way[1] = 0.0f;
    way[0] = m > 1e-4f ? w[0] / m : 0.0f;
    way[2] = m > 1e-4f ? w[1] / m : 0.0f;
}

enum class End : uint8_t { kNone, kMoved, kTime, kNoHit, kGone, kScene };
inline const char* EndWord(End e) {
    switch (e) {
    case End::kMoved: return "moved as far as the swing was worth";
    case End::kTime: return "its time up (something in his way, or his physics gave way less)";
    case End::kNoHit: return "the game's hit didn't take any of his health";
    case End::kGone: return "his body out of the game's physics (dead: the ragdoll's from here)";
    case End::kScene: return "a scene took over";
    default: return "";
    }
}
struct Push {
    bool on = false;          // a soldier struck, watched
    bool pressed = false;     // the strike's tap pressed the game's attack
    bool going = false;
    bool waitHit = false;     // (moved only once the game's hit took health of him: always, but for "knifepush 1 early"'s enemy in front with no wall between)
    bool hurt = false;
    uint32_t entity = 0, physics = 0;
    float way[3] = {};
    float goes = 0.0f, fast = 0.0f, moved = 0.0f;
    float from[3] = {};
    float health = 0.0f;
    uint64_t since = 0, went = 0;
};
struct PushOut {
    bool give = false;        // this velocity to his next step, if the last was taken
    float velocity[3] = {};
    bool hurtNow = false;     // the game's hit took health of him this frame
    float took = 0.0f;
    uint64_t hurtMs = 0;      // ... this long after the strike's press
    bool died = false;
    End end = End::kNone;
};
inline void PushBegin(Push& p, const Man& m, const float* way, float speed, float scale, bool waitHit) {
    p = Push{};
    p.on = true;
    p.waitHit = waitHit;
    p.entity = m.entity, p.physics = m.physics;
    std::memcpy(p.way, way, sizeof(p.way));
    p.goes = PushFar(speed, scale), p.fast = PushFast(speed);
    p.health = m.health;
}
inline void PushPressed(Push& p, uint64_t nowMs) {
    if (p.on && !p.pressed)
        p.pressed = true, p.since = nowMs;
}
// A frame of it: known false when he couldn't be read.
inline PushOut PushStep(Push& p, uint64_t nowMs, bool known, const Man& m, bool scene) {
    PushOut o;
    if (!p.on || !p.pressed)
        return o;
    const auto over = [&](End e) {
        o.end = e;
        p.on = p.going = false;
        return o;
    };
    if (!known || m.physics != p.physics)
        return over(End::kGone);
    if (m.health < p.health - 0.5f && !p.hurt) {
        p.hurt = true;
        o.hurtNow = true;
        o.took = p.health - (m.health > 0.0f ? m.health : 0.0f);
        o.hurtMs = nowMs - p.since;
        o.died = m.health <= 0.0f;
    }
    if (scene)
        return over(End::kScene);
    if (!m.live)
        return over(End::kGone);
    if (!p.going && (p.hurt || !p.waitHit)) {
        p.going = true;
        p.went = nowMs;
        std::memcpy(p.from, m.at, sizeof(p.from));
    }
    if (!p.going)
        return nowMs - p.since > kPushWaitMs ? over(End::kNoHit) : o;
    float d[3];
    for (int i = 0; i < 3; ++i)
        d[i] = m.at[i] - p.from[i];
    p.moved = Dot(d, p.way);
    const bool done = p.moved >= p.goes - 0.02f || p.goes <= 0.0f || nowMs - p.went > kPushMs;
    if (done) {
        // (Moved: watched on for the game's hit, so the log says what it took.)
        if (!p.hurt && nowMs - p.since <= kPushWaitMs)
            return o;
        return over(!p.hurt ? End::kNoHit : p.moved >= p.goes - 0.02f ? End::kMoved : End::kTime);
    }
    // (Slower over its last 10 cm, so a step of the server's doesn't take him past it.)
    const float left = p.goes - p.moved, v = p.fast * (left < 0.10f ? 0.4f + 6.0f * left : 1.0f);
    o.give = true;
    for (int i = 0; i < 3; ++i)
        o.velocity[i] = p.way[i] * v;
    return o;
}

// ------------------------------------------------------------- the knife's own shot, sooner -------------------------------------------------------------
// The knife's WeaponFiringData (its firing state's +0x94), PrimaryFire +0x08, whose shot (+0x60) has its SpawnDelay at +0x4C: by the game's own type info.
constexpr uint32_t kFiringDataAt = 0x94, kPrimaryFireAt = 0x08, kDelayAt = 0x60 + 0x4C;
constexpr float kDelay = 0.3f;        // s: the game's (Weapons/Knife/Knife, the machete's its own: written only when it reads so)
constexpr float kFastDelay = 0.06f;   // s: a frame or four for the game's aim to be on what was struck
constexpr uint64_t kFastMs = 600;     // the game's own again this long after the strike
inline bool DelayGames(float v) {
    return std::isfinite(v) && v > 0.1f && v <= 0.6f;
}
// Its projectile's data (the shot's ProjectileData, +0x38: a BulletEntityData): ImpactImpulse +0xD0 (the knife's 20), known by its StartDamage +0xF0
// (100) and InstantHit +0x105.
constexpr uint32_t kProjectileAt = 0x60 + 0x38, kImpulseAt = 0xD0, kDamageAt = 0xF0, kInstantAt = 0x105;
constexpr float kImpulseMost = 20.0f;  // times ("knifeimpulse")
// ... with "knifeswing 1" and no line of its own. The game's own (1) lets a man struck from the front fall forward, to the player's feet; 5 sends him 1 m, 10 some 1.5 m straight back on
// his feet, then down: a man struck hard, no cannon (each seen on one man, 2026-12-22).
constexpr float kImpulseSwing = 10.0f;
inline bool ImpulseGames(float impulse, float damage, uint8_t instant) {
    return std::isfinite(impulse) && impulse >= 1.0f && impulse <= 100.0f && std::isfinite(damage) && damage >= 10.0f && damage <= 1000.0f && instant == 1;
}

}  // namespace knifehit
