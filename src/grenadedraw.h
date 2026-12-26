#pragma once
// The M67 drawn in the hand, its pin and ring, and the copy that leaves the hand at the let-go (docs/research/grenade-hand.md): the pure part, as
// tools/grenadetest.cpp runs it (its q, i, a, o and k rows). No game calls and no logs. grenades.cpp steps it (the copy's clock, the write ahead, the
// hiding), skin.cpp draws with it (DrawGrenade, GrenadeFirstPerson), hands.cpp gives it the hands.
//   - The body in a hand (BodyInHand): the game's own first-person M67 draw moved by the mod's palette, its bone 0 (the body with its spoon, its fuze and
//     its cotter pin) at the palm by that very hand's hold (grenaderows.h kHold: the M67 on the right's palm, bone 32, or the left's, bone 1: each hand's
//     fitted on its own, a turn and a place, so no face is ever drawn inside out). The palm, and the index the ring goes on, as the glove draws them
//     without its widening and slimming (HandBone: handpose::RigidBone).
//   - The pin and ring (RingPose), which come out together: the cotter pin, bone 0's, and the pull ring, bone 1's, in a space of its own (kRingRest puts
//     it in the pin's eye: never the body's own bone, 40 cm off it). With the body while the pin is in; slid out along the pin's axis as the other hand
//     pulls; on that hand's index finger once out (a blend of kRingFrames frames); falling and lying as a loose body.
//   - The palettes (Palettes) and which of the mesh's indices each draw takes (PartSpans): the pin in, one whole draw [B, B rest, 0 ...]; else the body
//     without its pin [B, 0 ...], and the pin and ring alone [A, A rest, 0 ...], A where they are; each with its own near cut (only what is in a hand is
//     drawn with none).
//   - The copy (Copy, StartCopy, CopyAt, Bounce, Converge): from where the body was drawn in the hand at the let-go, at the launch's speed, under the
//     game's gravity, turning at the hand's spin (at most kSpinMost); bounced off what its path's sweeps hit; slid onto the game's own path when the
//     game doesn't honour the start written (no jump in place or speed at the out).
//   - The path's sweeps (PathStretches): the stretches of its flight asked each frame tile it from the hand (and from each bounce), whatever the frame's
//     time.
//   - The write ahead (WriteAhead): the copy's place and speed a lead ahead of now written as the game's start and speed (grenade.h's shot frame), the
//     start never further out than the eye's own sweep proved clear.
//   - The hiding (HideNow; the game's grenade drawn near the copy taken as its own only where none was drawn before: PrintPlaces) and the first draw
//     of each frame, eye and pass (FirstWins).
// The DanInDev credit for the throw itself stays in grenade.h; nothing here is his.

#include <cmath>
#include <cstdint>
#include <cstring>

#include "grenade.h"
#include "handpose.h"
#include "hostrules.h"

namespace grenadedraw {

constexpr int kBones = 60;               // a palette's bones (the gloves' per-draw block: skin.cpp's kPaletteBones)
constexpr float kSpinMost = 20.0f;       // rad/s: the copy's spin at most (the hand's sensed spin at the let-go, capped)
constexpr float kBounce = 0.3f;          // the game's CollisionSpeedMultiplier (GrenadeEntityData +0xC0), when it isn't read
constexpr float kRestBelow = 0.5f;       // m/s: its MinBounceSpeed (+0xCC): a bounce slower than this rests
constexpr int kRingFrames = 3;           // frames the ring takes from the pin's place onto the finger
constexpr float kRingFallsAfter = 1.0f;  // s after the out the ring falls from the finger whatever the trigger does
constexpr float kClearMore = 0.1f;       // m: a start is written only this far inside the eye's clear line
constexpr float kClearCone = 3.0f;       // degrees: the clear line counts within this of the start's own line
constexpr float kGuardProven = 10.0f;    // m: the guard of a start proven clear (an unproven one keeps grenades.txt's guard, 5 m)
constexpr float kSweepLost = 0.4f;       // s: a sweep unanswered this long is lost
constexpr float kSweepFrame = 1.0f / 72.0f;          // s: a frame of the headset's
constexpr float kSweepAhead = 3.0f * kSweepFrame;    // s: the path's sweeps reach this far past the copy's clock (answered a frame or two late)
constexpr float kSweepPiece = 3.0f * kSweepFrame;    // s: one path sweep's stretch at most (its chord about 2 mm off the arc under gravity)
constexpr int kSweepPieces = 3;                      // path sweeps asked in one frame at most
constexpr float kHandoverNear = 1.5f;    // m: the game's grenade first drawn within this of the copy is the copy's own, handed over
constexpr float kLeadDefault = 1.0f / 72.0f;  // s: the write's lead until the record calibrates it

// ---------------------------------------------------------------- 3x4 rows (rotation | translation), as skin.cpp's

inline bool Finite(const float* m, int n) {
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(m[i]))
            return false;
    return true;
}
inline void Identity(float* m) {
    std::memset(m, 0, 12 * sizeof(float));
    m[0] = m[5] = m[10] = 1.0f;
}
// out = a b (out may be either).
inline void Compose(const float* a, const float* b, float* out) {
    float o[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            o[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        o[i * 4 + 3] += a[i * 4 + 3];
    }
    std::memcpy(out, o, sizeof(o));
}
inline float Det3(const float* m) {
    return m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
}
// Any affine one (by its cofactors): false for one that can't be (flat, numbers not finite).
inline bool Invert(const float* m, float* out) {
    const float a = m[0], b = m[1], c = m[2], d = m[4], e = m[5], f = m[6], g = m[8], h = m[9], k = m[10];
    const float A = e * k - f * h, B = f * g - d * k, C = d * h - e * g;
    const float det = a * A + b * B + c * C;
    if (!std::isfinite(det) || std::fabs(det) < 1e-12f)
        return false;
    const float s = 1.0f / det;
    const float r[9] = {A * s, (c * h - b * k) * s, (b * f - c * e) * s, B * s, (a * k - c * g) * s, (c * d - a * f) * s, C * s, (b * g - a * h) * s, (a * e - b * d) * s};
    float o[12];
    for (int i = 0; i < 3; ++i) {
        o[i * 4] = r[i * 3], o[i * 4 + 1] = r[i * 3 + 1], o[i * 4 + 2] = r[i * 3 + 2];
        o[i * 4 + 3] = -(r[i * 3] * m[3] + r[i * 3 + 1] * m[7] + r[i * 3 + 2] * m[11]);
    }
    if (!Finite(o, 12))
        return false;
    std::memcpy(out, o, sizeof(o));
    return true;
}
inline void Transform(const float* m, const float* p, float* out) {
    const float o[3] = {m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3], m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7],
                        m[8] * p[0] + m[9] * p[1] + m[10] * p[2] + m[11]};
    out[0] = o[0], out[1] = o[1], out[2] = o[2];
}
// Its turn alone on a vector.
inline void Turn(const float* m, const float* v, float* out) {
    const float o[3] = {m[0] * v[0] + m[1] * v[1] + m[2] * v[2], m[4] * v[0] + m[5] * v[1] + m[6] * v[2], m[8] * v[0] + m[9] * v[1] + m[10] * v[2]};
    out[0] = o[0], out[1] = o[1], out[2] = o[2];
}
inline float Dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length3(const float* v) { return std::sqrt(Dot3(v, v)); }
// A turn and a place: its rows unit and square to each other, its determinant +1 (within tol).
inline bool IsRigid(const float* m, float tol = 2e-3f) {
    if (!Finite(m, 12))
        return false;
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j) {
            const float d = m[i * 4] * m[j * 4] + m[i * 4 + 1] * m[j * 4 + 1] + m[i * 4 + 2] * m[j * 4 + 2];
            if (std::fabs(d - (i == j ? 1.0f : 0.0f)) > tol)
                return false;
        }
    return std::fabs(Det3(m) - 1.0f) <= 3.0f * tol;
}
// A turn made exact: its columns made unit and square (Gram-Schmidt from the first, the third on the side the bone's own is), its place kept. That takes
// off only a scale along the bone's own axes about its own origin (each column the turn's own column scaled) and a float's drift; the glove's widening
// and slimming are neither (handpose's: across the hand about its middle, a finger about its knuckle, 1.24 m from the bind space's origin), so a hand's
// bone comes through HandBone first, which takes them off (Rigid of the old left's 1.15 palm alone kept a turn of 4.4 degrees and a place that only fit
// the widening: the hold 83 mm off at the hand's middle; the index slimmed to 0.88, the ring 67 mm off its tip). False for a flat or broken one (out
// the identity at its place).
inline bool Rigid(const float* m, float* out) {
    float c0[3] = {m[0], m[4], m[8]}, c1[3] = {m[1], m[5], m[9]};
    const float place[3] = {m[3], m[7], m[11]};
    const float l0 = std::sqrt(c0[0] * c0[0] + c0[1] * c0[1] + c0[2] * c0[2]);
    bool ok = std::isfinite(l0) && l0 > 1e-6f;
    if (ok)
        for (float& v : c0)
            v /= l0;
    const float d = c1[0] * c0[0] + c1[1] * c0[1] + c1[2] * c0[2];
    for (int i = 0; i < 3; ++i)
        c1[i] -= d * c0[i];
    const float l1 = std::sqrt(c1[0] * c1[0] + c1[1] * c1[1] + c1[2] * c1[2]);
    ok = ok && std::isfinite(l1) && l1 > 1e-6f;
    if (ok)
        for (float& v : c1)
            v /= l1;
    float c2[3] = {c0[1] * c1[2] - c0[2] * c1[1], c0[2] * c1[0] - c0[0] * c1[2], c0[0] * c1[1] - c0[1] * c1[0]};
    if (c2[0] * m[2] + c2[1] * m[6] + c2[2] * m[10] < 0.0f)
        for (float& v : c2)
            v = -v;  // (its handedness kept: a mirrored one stays mirrored)
    float o[12];
    if (ok) {
        for (int i = 0; i < 3; ++i)
            o[i * 4] = c0[i], o[i * 4 + 1] = c1[i], o[i * 4 + 2] = c2[i], o[i * 4 + 3] = place[i];
    } else {
        Identity(o);
        o[3] = place[0], o[7] = place[1], o[11] = place[2];
    }
    std::memcpy(out, o, sizeof(o));
    return ok;
}
// Z: the mirror across the plane through c with normal n (made unit here): [I - 2 n n^T | 2 (c . n) n]. False: n has no length.
inline bool MirrorAcross(const float n[3], const float c[3], float out[12]) {
    const float l = Length3(n);
    if (!std::isfinite(l) || l < 1e-6f)
        return false;
    const float u[3] = {n[0] / l, n[1] / l, n[2] / l};
    const float k = 2.0f * Dot3(c, u);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            out[i * 4 + j] = (i == j ? 1.0f : 0.0f) - 2.0f * u[i] * u[j];
        out[i * 4 + 3] = k * u[i];
    }
    return true;
}
// S m: the right glove's bind space into the left's (x the other way: handpose.h's Mirror), on the left of m: its row 0 negated.
inline void SideMirror(const float* in, float* out) {
    float o[12];
    std::memcpy(o, in, sizeof(o));
    for (int j = 0; j < 4; ++j)
        o[j] = -o[j];
    std::memcpy(out, o, sizeof(o));
}

// ---------------------------------------------------------------- turns: quaternions, the spin

// A rigid turn's quaternion (w, x, y, z) from its 3x3 (rows; m a 3x4).
inline void ToQuat(const float* m, float q[4]) {
    const float r00 = m[0], r01 = m[1], r02 = m[2], r10 = m[4], r11 = m[5], r12 = m[6], r20 = m[8], r21 = m[9], r22 = m[10];
    const float tr = r00 + r11 + r22;
    if (tr > 0.0f) {
        const float s = std::sqrt(tr + 1.0f) * 2.0f;
        q[0] = 0.25f * s, q[1] = (r21 - r12) / s, q[2] = (r02 - r20) / s, q[3] = (r10 - r01) / s;
    } else if (r00 > r11 && r00 > r22) {
        const float s = std::sqrt(1.0f + r00 - r11 - r22) * 2.0f;
        q[0] = (r21 - r12) / s, q[1] = 0.25f * s, q[2] = (r01 + r10) / s, q[3] = (r02 + r20) / s;
    } else if (r11 > r22) {
        const float s = std::sqrt(1.0f + r11 - r00 - r22) * 2.0f;
        q[0] = (r02 - r20) / s, q[1] = (r01 + r10) / s, q[2] = 0.25f * s, q[3] = (r12 + r21) / s;
    } else {
        const float s = std::sqrt(1.0f + r22 - r00 - r11) * 2.0f;
        q[0] = (r10 - r01) / s, q[1] = (r02 + r20) / s, q[2] = (r12 + r21) / s, q[3] = 0.25f * s;
    }
    const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (n > 0.0f)
        for (int i = 0; i < 4; ++i)
            q[i] /= n;
}
// Its 3x3 into m (a 3x4: the place left as it is).
inline void FromQuat(const float q[4], float* m) {
    const float w = q[0], x = q[1], y = q[2], z = q[3];
    m[0] = 1 - 2 * (y * y + z * z), m[1] = 2 * (x * y - w * z), m[2] = 2 * (x * z + w * y);
    m[4] = 2 * (x * y + w * z), m[5] = 1 - 2 * (x * x + z * z), m[6] = 2 * (y * z - w * x);
    m[8] = 2 * (x * z - w * y), m[9] = 2 * (y * z + w * x), m[10] = 1 - 2 * (x * x + y * y);
}
// Two rigid poses blended: the turn by the shorter way (slerp), the place along the line. u 0: a, 1: b.
inline void Blend(const float* a, const float* b, float u, float* out) {
    u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
    float qa[4], qb[4];
    ToQuat(a, qa);
    ToQuat(b, qb);
    float d = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
    if (d < 0.0f) {
        for (float& c : qb)
            c = -c;
        d = -d;
    }
    float wa = 1.0f - u, wb = u;
    if (d < 0.9995f) {
        const float th = std::acos(d < 1.0f ? d : 1.0f), s = std::sin(th);
        wa = std::sin((1.0f - u) * th) / s;
        wb = std::sin(u * th) / s;
    }
    float q[4];
    for (int i = 0; i < 4; ++i)
        q[i] = wa * qa[i] + wb * qb[i];
    const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (float& c : q)
        c /= n > 0.0f ? n : 1.0f;
    float o[12];
    FromQuat(q, o);
    o[3] = a[3] + (b[3] - a[3]) * u, o[7] = a[7] + (b[7] - a[7]) * u, o[11] = a[11] + (b[11] - a[11]) * u;
    std::memcpy(out, o, sizeof(o));
}
// exp([w]x t): the turn by |w| t about w (rows, a 3x3 into the 3x4 out, its place 0). Rodrigues.
inline void SpinTurn(const float w[3], float t, float* out) {
    Identity(out);
    const float speed = Length3(w);
    const float angle = speed * t;
    if (!std::isfinite(angle) || std::fabs(angle) < 1e-9f)
        return;
    const float k[3] = {w[0] / speed, w[1] / speed, w[2] / speed};
    const float c = std::cos(angle), s = std::sin(angle), v = 1.0f - c;
    out[0] = c + k[0] * k[0] * v, out[1] = k[0] * k[1] * v - k[2] * s, out[2] = k[0] * k[2] * v + k[1] * s;
    out[4] = k[1] * k[0] * v + k[2] * s, out[5] = c + k[1] * k[1] * v, out[6] = k[1] * k[2] * v - k[0] * s;
    out[8] = k[2] * k[0] * v - k[1] * s, out[9] = k[2] * k[1] * v + k[0] * s, out[10] = c + k[2] * k[2] * v;
}

// ---------------------------------------------------------------- the body in a hand

// A hand's bone as the glove draws it, without the glove's widening and slimming (what's held on it is never drawn wider with it): place, the glove's
// placement in the draw's space (leftPose, rightGlovePose), times the bone's move in the gloves' bind space (leftFingers, rightFingers) with handpose's
// own widening and slimming taken off (handpose::RigidBone: a palm narrowed back about the hand's middle, a finger unslimmed about its own knuckle where
// the widened palm put it). bone: the gloves' own number (the left's 0-22, the right's 23-44). With the left posed as the right one is (weapon.txt
// leftlikeright, on by default) and the right at its own width, every bone is rigid already and comes through as it is; with "leftlikeright 0" the old
// left's 1.15 palm and fingers at 0.88 are taken off exactly (grenadetest q2, i2).
inline void HandBone(const float* place, int bone, const float* move, float* out) {
    float rigid[12];
    handpose::RigidBone(bone, move, rigid);
    Compose(place, rigid, out);
}

// The M67's bone 0 (its mesh into the space the palm is in) in a hand, B = P H: palm, that hand's palm bone as drawn (HandBone: the right's bone 32 of
// rightGlovePose and rightFingers[9], the left's bone 1 of leftPose and leftFingers[1]); hold, the M67 on that very palm (grenaderows.h kHold, the row of
// the hand that holds it). The palm comes without the glove's widening (HandBone), its turn made exact here (Rigid): the grenade is never drawn wider
// with the glove's palm.
inline void BodyInHand(const float* palm, const float* hold, float* out) {
    float p[12];
    Rigid(palm, p);
    Compose(p, hold, out);
}

// ---------------------------------------------------------------- the pin and ring (the cotter pin, bone 0's, and the pull ring, bone 1's)

enum class Ring : uint8_t { kIn, kHooked, kOnFinger, kLoose, kGone };
inline const char* RingName(Ring r) {
    return r == Ring::kIn ? "in" : r == Ring::kHooked ? "hooked" : r == Ring::kOnFinger ? "on the finger" : r == Ring::kLoose ? "loose" : "gone";
}
struct RingIn {
    Ring mode = Ring::kIn;
    const float* body = nullptr;        // B: the M67's mesh into the draw's space (kIn, kHooked; kOnFinger's blend starts from the pin pulled out of it)
    float slide = 0.0f;                 // kHooked: how much of the pull that brings the pin out is done (0-1: grenade::Result::pulled over pinPull)
    float pinAxis[3] = {0.0f, 1.0f, 0.0f};  // the pin's axis in the M67's mesh space (unit, out of the fuze)
    float slideMost = 0.0f;             // m: how far out along it it is at slide 1: that pull's own length (grenades.txt pin's second number), so the ring
                                        // goes as far as the finger in it. (Its straight length, 2.25 cm, till 2026-12-16: it lagged behind the finger by
                                        // over half the 5 cm pull, then jumped the rest of the way onto it.)
    const float* finger = nullptr;      // kOnFinger: the pin hand's index, its last segment as drawn, unslimmed (HandBone: the right's 31, the left's 15)
    const float* onIndex = nullptr;     // K: the M67's mesh on that segment, its ring round the finger (grenaderows.h kRingOnIndex, that hand's own)
    float blend = 1.0f;                 // kOnFinger: 0 at the out (the pin's last place on the body), 1 on the finger
    const float* loose = nullptr;       // kLoose: its mesh into the draw's space (loose's pose times the ring's frame back, through FrameInDraw)
};
// A, where the pin and ring are: the M67's mesh space, with them as they sit in the fuze, into the draw's. False: none to draw (kGone, or what its mode
// needs not given).
inline bool RingPose(const RingIn& in, float* out) {
    switch (in.mode) {
    case Ring::kIn:
        if (!in.body)
            return false;
        std::memcpy(out, in.body, 12 * sizeof(float));
        return true;
    case Ring::kHooked:
    case Ring::kOnFinger: {
        // B T(s slideMost upin): the pin slid out along its own axis (all of the way once out).
        const float s = in.mode == Ring::kOnFinger ? 1.0f : (in.slide < 0.0f ? 0.0f : in.slide > 1.0f ? 1.0f : in.slide);
        float pulled[12];
        if (in.body) {
            float t[12];
            Identity(t);
            for (int i = 0; i < 3; ++i)
                t[i * 4 + 3] = s * in.slideMost * in.pinAxis[i];
            Compose(in.body, t, pulled);
        }
        if (in.mode == Ring::kHooked) {
            if (!in.body)
                return false;
            std::memcpy(out, pulled, sizeof(pulled));
            return true;
        }
        if (!in.finger || !in.onIndex || (!in.body && in.blend < 1.0f))
            return false;  // (its blend from the pin's last place needs the body; on the finger alone it doesn't: after the throw)
        float finger[12], on[12];
        Rigid(in.finger, finger);  // (its turn made exact: the finger's slimming taken off before, HandBone)
        Compose(finger, in.onIndex, on);
        if (in.blend >= 1.0f)
            std::memcpy(out, on, sizeof(on));
        else
            Blend(pulled, on, in.blend, out);
        return true;
    }
    case Ring::kLoose:
        if (!in.loose)
            return false;
        std::memcpy(out, in.loose, 12 * sizeof(float));
        return true;
    default:
        return false;
    }
}
// The ring's mode as drawn this frame. The pin hand's trigger hooks the ring and pulls the pin (grenade.h: the other hand's trigger, the owner's finger
// in the ring, by either hand, the gun kept in it), but the ring goes onto that hand's index only where the player's own glove is drawn there: the left
// tracked, or the right by its own pose (skin::kRightOwn), and with its own fingers. The right on the gun's pistol grip is the game's own hand there
// (skin::kRightOnGrip: hands.cpp's RightGlove leaves its fingers the game's, no index hooked into the ring), and the left on that grip (a left-hander's) or
// either hand on the gun's front has that hold's fingers over its own (HandTargets::fingersOnGun: its index on the trigger or round the handguard), so with
// such a hand's pull the ring stays at the pin's place on the body, hooked or out (kIn: drawn with the body, where the pin sits), rather than sliding out
// with no finger in it and then gone with no hand to carry it (the hands check of int-1209, D4), or through the gun on a finger that holds it. Nothing of
// the pull changes: the pin comes out as before, the teeth too. fingerDrawn: the ring hand's own glove drawn, its fingers its own.
inline Ring RingShown(Ring mode, bool fingerDrawn) {
    return (mode == Ring::kHooked || mode == Ring::kOnFinger) && !fingerDrawn ? Ring::kIn : mode;
}
// The ring's place on the finger kRingFrames frames from the out: 0 then, 1 from there on.
inline float RingBlend(int framesSinceOut) {
    return framesSinceOut <= 0 ? 0.0f : framesSinceOut >= kRingFrames ? 1.0f : static_cast<float>(framesSinceOut) / static_cast<float>(kRingFrames);
}
// The ring on the finger falls: the trigger let go (under grenade::kTrigOff), that hand gripping something, or kRingFallsAfter s after the out.
inline bool RingFalls(float trigger, bool gripping, float sinceOut) {
    return !(trigger >= grenade::kTrigOff) || gripping || !(sinceOut < kRingFallsAfter);
}

// ---------------------------------------------------------------- the hand it leaves

// The fingers of a hand the M67 was in, since: seconds since it was last there (a let-go, a put-back; under 0: it's in it). In the hand they're the fitted
// hold's (grenaderows.h kFingers), whole from the first frame it's shown. Let back to the hand's own at once they closed through the body on its way out: a
// squeeze just let go of still reads half closed, and a thumb rests on the stick (up to 17 mm of the middle finger's tip in it and 23 of the thumb's:
// measured 2026-12-16). So they open joint by joint to an open hand (grenaderows.h kOpenHand, Opening), over half the way in the let-go's own frame, stay
// so till a body let fall at no speed is out of the thumb's way too, and only then the hand's own come back (grenadefit --letgo: what it comes to).
constexpr float kOpens = 0.45f;          // of the hold's closing left in the let-go's own frame, and of that each 1/72 s on
constexpr float kOpenFor = 1.0f / 6.0f;  // s: the hand held open
constexpr float kOpenBack = 0.65f;       // of the open hand left each 1/72 s after that
struct HandShare {
    float in = 0.0f;    // the M67's own pose in the hand's fingers: 1 while it's there and kOpenFor on, 0 the hand's own alone
    float grip = 0.0f;  // that pose: 1 the fitted hold's, 0 the open hand's
};
inline HandShare HandAfter(float since) {
    HandShare s;
    if (since < 0.0f) {
        s.in = s.grip = 1.0f;
    } else if (since < 1.0f) {  // (long gone, or no number: the hand's own)
        s.grip = std::pow(kOpens, 1.0f + since * 72.0f);
        s.in = since <= kOpenFor ? 1.0f : std::pow(kOpenBack, (since - kOpenFor) * 72.0f);
        if (s.in < 0.002f)
            s = HandShare{};
    }
    return s;
}

// The hand under a body it has let go of. The copy flies free of it, as the game's own grenade does: let fall beside it, it went down through the heel of
// the palm and the wrist (the fingers up: 15 to 24 mm in them) or the pad under the ring finger (the thumb up, the left's: 2.7). A real one rolls off the
// hand. So while it's beside the hand that let it go, or the forearm under that, it's drawn so much further out of that palm that it clears them: only as
// it's drawn (its flight, what's written of it and its bounces are as they were), and over as the game's own grenade comes.
// wrist, little, out: its middle's way since the hold, in that hand as it's now (m): towards the wrist, past the little finger (under 0: towards the
// thumb), out of the palm; since: s since the let-go. Metres out of the palm; the numbers: over the least push that clears every hold on either mesh,
// asked at each centimetre beside the hand, and the forearm with the wrist straight (2026-12-16; grenadefit --letgo).
inline float OffPalm(float wrist, float little, float out, float since) {
    const auto share = [](float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; };  // (no number: 0)
    const auto least = [](float a, float b) { return a < b ? a : b; };
    const float s = wrist > 0.0f ? wrist : 0.0f, u = little > 0.0f ? little : 0.0f, t = little < 0.0f ? least(-little, 0.05f) : 0.0f;
    // 4.5 mm a centimetre up the heel of the palm, 21.5 over it and 2 a centimetre more over the cuff and up the forearm; 2 a centimetre, 3 at most, over the
    // pad under the ring finger; 6 a centimetre over the thumb's base.
    const float need = least(0.45f * s + 0.2f * least(u, 0.015f), 0.0215f + 0.2f * (s > 0.09f ? s - 0.09f : 0.0f)) + 0.6f * t * share(s / 0.02f);
    // Where the hand and its forearm are: from the open fingers (8 cm) to 36 cm up the forearm (brought back at the cuff it sank 2 to 5 cm into the sleeve),
    // the thumb (5 cm) to the little finger's side (4.5 cm), out over the next 4 to 10; a quarter of a second. Through the palm: 6 cm, and as much further as
    // it's up the arm (it rolls down one held back by up to 45 degrees); let fall onto an upturned palm it goes through there: the game's own won't lie on it.
    const float by = share((wrist + 0.14f) / 0.06f) * share((0.46f - wrist) / 0.10f) * share((little + 0.09f) / 0.04f) * share((0.085f - little) / 0.04f) *
                     share((out + 0.10f + 1.5f * s) / (0.04f + 0.5f * s)) * share((0.35f - since) / 0.10f);
    const float push = (need - out) * by;
    return push > 0.0f ? push : 0.0f;
}
// The left palm's own ways in its bind space (bone 1's: handpose.cpp's kAlong back, kAcross, kPalm); the right's are theirs mirrored across x.
constexpr float kToWrist[3] = {-0.437f, 0.544f, -0.716f}, kPastLittle[3] = {0.633f, -0.380f, -0.675f}, kOutOfPalm[3] = {-0.639f, -0.748f, -0.179f};
// That push on the copy about to be drawn (copy: its mesh into the space the palm is in): palm, the palm of the hand that let it go as it's drawn
// (HandBone); hold, the M67 on that palm as it was held (grenaderows.h kHold); centre, its body's middle (kMesh); side: 1 the right, 0 the left.
inline void ClearOfHand(int side, const float* palm, const float* hold, const float* centre, float since, float* copy) {
    float p[12], back[12], on[12], held[3], now[3], way[3];
    Rigid(palm, p);
    if (!Invert(p, back))
        return;
    Compose(back, copy, on);
    Transform(hold, centre, held);
    Transform(on, centre, now);
    const float x = side == 1 ? -1.0f : 1.0f;
    const float* const axis[3] = {kToWrist, kPastLittle, kOutOfPalm};
    for (int a = 0; a < 3; ++a)
        way[a] = (now[0] - held[0]) * axis[a][0] * x + (now[1] - held[1]) * axis[a][1] + (now[2] - held[2]) * axis[a][2];
    const float push = OffPalm(way[0], way[1], way[2], since);
    if (!(push > 0.0f))
        return;
    for (int i = 0; i < 3; ++i)
        copy[i * 4 + 3] += (p[i * 4] * kOutOfPalm[0] * x + p[i * 4 + 1] * kOutOfPalm[1] + p[i * 4 + 2] * kOutOfPalm[2]) * push;
}

// ---------------------------------------------------------------- the palettes

// What of the mesh a draw of it takes: all of it (the pin in), the body, its spoon and its fuze without the cotter pin, or the cotter pin and the ring.
enum Part { kWhole, kBodyAlone, kPinAndRing };
// The bones of this frame's draws of the M67's own mesh (60, 12 floats each; the rest of the per-draw block stays the game's): the pin in its place, one
// draw of the whole [B, B rest, 0 ...]; out of it (slid, on a finger, loose, gone), the body alone [B, 0 ...], and the pin and ring alone [A, A rest,
// 0 ...], each with its own near cut. body null: no body; pulled, A (RingPose), null: no pin and ring (gone, or not drawn this frame); ringRest: the
// ring's bone on the body's with the pin in (grenaderows.h kRingRest). Returns how many (0-2); part[k]: what each takes (PartSpans).
inline int Palettes(bool pinIn, const float* body, const float* pulled, const float* ringRest, float out[2][kBones * 12], int part[2]) {
    int n = 0;
    const auto put = [&](const float* at, bool ring, int what) {
        std::memset(out[n], 0, sizeof(float) * kBones * 12);
        std::memcpy(out[n], at, 12 * sizeof(float));
        if (ring)
            Compose(at, ringRest, out[n] + 12);
        part[n++] = what;
    };
    if (pinIn) {
        if (body)
            put(body, true, kWhole);
        return n;
    }
    if (body)
        put(body, false, kBodyAlone);
    if (pulled)
        put(pulled, true, kPinAndRing);
    return n;
}
// The runs of the mesh's indices a part takes, in both of the M67's draws (grenade.h draws: the colour's from kM67Start, the depth pass's from
// kM67DepthStart): pinColour and pinDepth, where the cotter pin and the ring lie in each (grenaderows.h kPulledColour, kPulledDepth). How many of out
// (0: all of it, kWhole).
inline int PartSpans(int part, const hostrules::Span& pinColour, const hostrules::Span& pinDepth, hostrules::Span out[4]) {
    if (part == kWhole)
        return 0;
    if (part == kPinAndRing) {
        out[0] = pinColour, out[1] = pinDepth;
        return 2;
    }
    const uint32_t count = grenade::draws::kM67Count;
    const uint32_t colour = grenade::draws::kM67Start, depth = grenade::draws::kM67DepthStart;
    const uint32_t colourTo = pinColour.start + pinColour.count, depthTo = pinDepth.start + pinDepth.count;
    out[0] = {colour, pinColour.start - colour}, out[1] = {colourTo, colour + count - colourTo};
    out[2] = {depth, pinDepth.start - depth}, out[3] = {depthTo, depth + count - depthTo};
    return 4;
}

// ---------------------------------------------------------------- the copy

struct Copy {
    bool on = false;
    grenade::Flight flight;   // the body's middle and its speed in the world (the game's), from flight.since; its turn and spin
    float centre[3] = {};     // c: the body's middle in the M67's mesh space (grenaderows.h kMesh)
    float radius = 0.032f;    // m (grenaderows.h kMesh)
};
// Started from the body as drawn (bodyWorld: its mesh into the world, rigid), at the launch's speed (velocity: the world, m/s), spinning at spin (the
// world's axes, rad/s, capped at kSpinMost), under gravity (the world's y), its start's reach for the write (the launch's). False, and off, for a number
// not finite or a body that isn't rigid.
inline bool StartCopy(Copy& c, const float* bodyWorld, const float centre[3], float radius, const float velocity[3], const float spin[3], float gravity,
                      float reach) {
    c = Copy{};
    if (!bodyWorld || !IsRigid(bodyWorld, 5e-3f) || !Finite(centre, 3) || !Finite(velocity, 3) || !Finite(spin, 3) || !std::isfinite(gravity) ||
        !std::isfinite(radius) || radius <= 0.0f)
        return false;
    std::memcpy(c.centre, centre, sizeof(c.centre));
    c.radius = radius;
    grenade::Flight& f = c.flight;
    Transform(bodyWorld, centre, f.point);
    std::memcpy(f.velocity, velocity, sizeof(f.velocity));
    f.gravity = gravity;
    f.reach = std::isfinite(reach) && reach >= 0.0f ? reach : 0.0f;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            f.rotation[i * 3 + j] = bodyWorld[i * 4 + j];
    const float s = Length3(spin);
    for (int i = 0; i < 3; ++i)
        f.spin[i] = s > kSpinMost ? spin[i] * (kSpinMost / s) : spin[i];
    f.since = 0.0f;
    c.on = true;
    return true;
}
// The body carried on with the hand that had it, from where it was drawn in it (drawn: its mesh into the world) with that hand's grip pose as that picture
// was drawn (gripThen: the controller's into the world) to where the hand is now (gripNow): the turn and the way between the two poses, about the hand.
// A let-go is seen a frame after the last picture was asked for, and the copy starts in the next: started from where the body was drawn it stood still
// for that one picture while the hand went on into it (3.5 cm at 2.5 m/s and 72 Hz, 5.6 at 4: the palm through the body). False, out untouched: a pose
// not finite or not a turn and a place, or the hand further on than most m (a jump of the tracking's; no pose of that picture): where it was drawn, then.
inline bool CarriedOn(const float* drawn, const float* gripThen, const float* gripNow, float most, float* out) {
    if (!drawn || !gripThen || !gripNow || !Finite(drawn, 12) || !IsRigid(gripThen, 5e-3f) || !IsRigid(gripNow, 5e-3f))
        return false;
    const float way[3] = {gripNow[3] - gripThen[3], gripNow[7] - gripThen[7], gripNow[11] - gripThen[11]};
    if (!(Length3(way) <= most))
        return false;
    // (The turn alone and the places apart from the hand's own: the world's are up to kilometres from its origin, its numbers' steps 0.1 mm there.)
    float turn[12] = {}, o[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            turn[i * 4 + j] = gripNow[i * 4] * gripThen[j * 4] + gripNow[i * 4 + 1] * gripThen[j * 4 + 1] + gripNow[i * 4 + 2] * gripThen[j * 4 + 2];
    Compose(turn, drawn, o);
    const float from[3] = {drawn[3] - gripThen[3], drawn[7] - gripThen[7], drawn[11] - gripThen[11]};
    float to[3];
    Turn(turn, from, to);
    for (int i = 0; i < 3; ++i)
        o[i * 4 + 3] = gripNow[i * 4 + 3] + to[i];
    std::memcpy(out, o, sizeof(o));
    return true;
}
constexpr float kCarriedMost = 0.25f;  // m: the hand's way between the picture drawn and the let-go at most (25 m/s over a frame at 72 Hz; 3 frames at 6)
// Where it is t s after the let-go: pose (its mesh into the world: [Rs(tau) R0 | p(tau) - Rs(tau) R0 c]), its middle p and speed v (any may be null).
inline void CopyAt(const Copy& c, float t, float* pose, float p[3], float v[3]) {
    float at[3], speed[3];
    grenade::FlightAt(c.flight, t, at, speed);
    if (p)
        std::memcpy(p, at, sizeof(at));
    if (v)
        std::memcpy(v, speed, sizeof(speed));
    if (!pose)
        return;
    const grenade::Flight& f = c.flight;
    float tau = t - f.since;
    if (!(tau > 0.0f) || f.resting)
        tau = 0.0f;
    float spin[12], r0[12] = {}, r[12];
    SpinTurn(f.spin, tau, spin);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r0[i * 4 + j] = f.rotation[i * 3 + j];
    Compose(spin, r0, r);
    float rc[3];
    Turn(r, c.centre, rc);
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = at[i] - rc[i];
    std::memcpy(pose, r, sizeof(r));
}
// A path sweep's hit at h (normal n) found at t: it starts again there, its radius off the surface, bounced (v' = k (v - 2 (v.n) n)), its spin cut by k,
// resting where the bounce is slower than minSpeed. False (nothing changed) for numbers not finite or a hit it moves away from (v.n >= 0).
inline bool Bounce(Copy& c, float t, const float h[3], const float n[3], float k, float minSpeed) {
    if (!c.on || !Finite(h, 3) || !Finite(n, 3) || !std::isfinite(t) || !std::isfinite(k))
        return false;
    const float l = Length3(n);
    if (!(l > 1e-6f))
        return false;
    const float u[3] = {n[0] / l, n[1] / l, n[2] / l};
    float pose[12], v[3];
    CopyAt(c, t, pose, nullptr, v);
    const float into = Dot3(v, u);
    if (into >= 0.0f)
        return false;
    grenade::Flight& f = c.flight;
    for (int i = 0; i < 3; ++i) {
        f.point[i] = h[i] + u[i] * c.radius;
        f.velocity[i] = k * (v[i] - 2.0f * into * u[i]);
    }
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            f.rotation[i * 3 + j] = pose[i * 4 + j];
    for (float& s : f.spin)
        s *= k;
    f.since = t;
    ++f.bounces;
    if (Length3(f.velocity) < minSpeed) {
        f.resting = true;
        f.velocity[0] = f.velocity[1] = f.velocity[2] = 0.0f;
        f.spin[0] = f.spin[1] = f.spin[2] = 0.0f;
    }
    return true;
}
// Sliding onto the game's own path (its start not honoured, or not proven clear: "converge 1"): drawn at pc(t) + gap s(u), s(u) = 3u^2 - 2u^3, u from t0
// (the let-go) to tHat (the out expected): at tHat the game's place and speed exactly (gap: its start rule's place less the copy's at tHat; with the
// copy's own speed written, it stays the same from there on).
inline float Smooth(float u) {
    u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
    return u * u * (3.0f - 2.0f * u);
}
inline void Converge(const float pc[3], const float gap[3], float t, float t0, float tHat, float out[3]) {
    const float span = tHat - t0;
    const float u = span > 1e-4f ? (t - t0) / span : 1.0f;
    const float s = Smooth(u);
    for (int i = 0; i < 3; ++i)
        out[i] = pc[i] + gap[i] * s;
}
// ... its extra pull at most: 6 |gap| / (tHat - t0)^2 (s'' at u 0 and 1).
inline float ConvergeAccelMost(const float gap[3], float t0, float tHat) {
    const float span = tHat - t0;
    return span > 1e-4f ? 6.0f * Length3(gap) / (span * span) : 1e30f;
}

// ---------------------------------------------------------------- the path's sweeps

// The stretches of the copy's clock its path sweeps ask this frame: from where the last asked left off (sweptTo: 0 at the let-go, a bounce's time after
// it) to kSweepAhead past its clock now, so that they tile its whole flight whatever the frame's time (a 60 Hz frame, a hitch, its first frame from the
// hand, a bounce answered late): no stretch of it is never swept, so no wall face is crossed unasked. In as few pieces as keep each within kSweepPiece,
// at most `most` (the free asks, and kSweepPieces): longer pieces then, never a gap. Returns how many (0: nothing new to ask, or none free); at[0] is
// sweptTo, at[k + 1] the end of piece k, at[n] the new sweptTo.
inline int PathStretches(float sweptTo, float now, int most, float at[kSweepPieces + 1]) {
    const float end = now + kSweepAhead;
    if (!std::isfinite(sweptTo) || !std::isfinite(end) || most <= 0 || !(end > sweptTo))
        return 0;
    const float span = end - sweptTo;
    int n = static_cast<int>(std::ceil(span / kSweepPiece - 1e-3f));
    n = n < 1 ? 1 : n;
    n = n > kSweepPieces ? kSweepPieces : n;
    n = n > most ? most : n;
    for (int k = 0; k < n; ++k)
        at[k] = sweptTo + span * static_cast<float>(k) / static_cast<float>(n);
    at[n] = end;
    return n;
}

// ---------------------------------------------------------------- the write ahead

// The newest answered sweep from the game's eye (ground::Sweep, flags 0x95: soldiers stop it too): along dir (unit), clear out to metres, or hit at
// metres. have: an answer within kSweepLost; none: the sweeps unavailable or lost.
struct EyeLine {
    bool have = false;
    bool hit = false;
    float metres = 0.0f;
    float dir[3] = {};
};
// Where that line is asked to, for a copy that will be at p: kAskPast on past it, since a start counts as proven only with the line clear kClearMore past
// it (WriteAhead). One that ended at the copy's place a couple of frames on reached that far past it only for a fast throw: a drop's or a toss's never did,
// so its start was always pulled in towards the eye, 10 cm or more, above the copy falling (the drop of 2026-12-16: none of its 26 writes proven).
constexpr float kAskPast = kClearMore + 0.05f;
inline void EyeAskTo(const float eye[3], const float p[3], float to[3]) {
    const float d[3] = {p[0] - eye[0], p[1] - eye[1], p[2] - eye[2]};
    const float m = Length3(d);
    for (int i = 0; i < 3; ++i)
        to[i] = m > 1e-3f ? p[i] + d[i] / m * kAskPast : p[i];
}
// The line is stopped by soldiers too (a start is never put behind one), and so by the player's own body where it dips through it, down to a grenade let
// fall at his feet: that answer says nothing of a wall. Once one has, the copy within kOwnBody of the eye is asked for with the rays that pass every
// soldier by (the path's own).
constexpr float kOwnBody = 2.0f;  // m
inline bool AskPastSoldiers(bool metSelf, float metres) { return metSelf && metres <= kOwnBody; }
struct Ahead {
    bool ok = false;
    const char* why = "";
    float start[3] = {}, speed[3] = {};            // the shot frame: InitialPosition, InitialSpeed
    float startWorld[3] = {}, speedWorld[3] = {};  // the same in the world
    float metres = 0.0f;                           // the copy's place a lead ahead, from the eye
    float reach = 0.0f;                            // the start's farthest from the eye this frame
    float guard = 0.0f;
    bool proven = false, pulledIn = false;
};
// What's written now: the copy's state lead s ahead of t (its bounces as they are); its start along the line from the eye, no further than the eye's
// sweep proved clear less kClearMore (proven: clear past it by kClearMore, within kClearCone of its line: all of it); unproven (walls 0, or no answer):
// within the launch's reach, as before (Rewrite's); a line answered along another way (past kClearCone) proves nothing here: the launch's reach, and
// never past a hit it found. Its guard: kGuardProven proven, grenades.txt's (5 m) else. Not ok: past the guard, numbers not finite.
inline Ahead WriteAhead(const grenade::Settings& s, const Copy& c, float t, float lead, const float eye[3], float yaw, float pitch, const EyeLine& line,
                        bool walls) {
    Ahead out;
    grenade::Basis b;
    if (!c.on || !std::isfinite(t) || !std::isfinite(lead) || !grenade::detail::Finite3(eye) || !grenade::ShotBasis(yaw, pitch, b)) {
        out.why = "a number not finite, no copy, or the aim not known";
        return out;
    }
    float p[3], v[3];
    grenade::FlightAt(c.flight, t + lead, p, v);
    float d[3] = {p[0] - eye[0], p[1] - eye[1], p[2] - eye[2]};
    const float m = Length3(d);
    out.metres = m;
    float reach = c.flight.reach;
    if (walls && line.have && std::isfinite(line.metres)) {
        const float ld = Length3(line.dir);
        const float cosine = ld > 1e-6f && m > 1e-6f ? Dot3(line.dir, d) / (ld * m) : -1.0f;
        const bool along = cosine >= std::cos(kClearCone * 3.14159265f / 180.0f);
        const float clear = line.metres - kClearMore > 0.0f ? line.metres - kClearMore : 0.0f;
        if (along && !line.hit && line.metres >= m + kClearMore) {
            reach = m;
            out.proven = true;
        } else if (along) {
            reach = clear;  // (proven clear this far along it: a hit's distance, or a clear line that ends before the copy's place, less kClearMore)
        } else if (line.hit && clear < reach) {
            reach = clear;  // (a line along another way proves nothing here: the launch's reach, never past a hit seen near it)
        }
    }
    out.reach = reach;
    out.guard = out.proven ? (s.guard > kGuardProven ? s.guard : kGuardProven) : s.guard;
    if (!(m <= out.guard)) {
        out.why = "past the guard";
        return out;
    }
    if (m > reach && m > 0.0f) {
        for (float& k : d)
            k *= reach / m;
        out.pulledIn = true;
    }
    grenade::ToShot(b, d, out.start);
    grenade::ToShot(b, v, out.speed);
    for (int i = 0; i < 3; ++i)
        out.startWorld[i] = eye[i] + d[i], out.speedWorld[i] = v[i];
    out.ok = grenade::detail::Finite3(out.start) && grenade::detail::Finite3(out.speed);
    if (!out.ok)
        out.why = "a number not finite";
    return out;
}

// ---------------------------------------------------------------- the hiding

enum class Hide : uint8_t { kShown, kNoCopy, kHandedOver, kOutByCount, kLate, kStale, kBlocked, kWentOff, kGivenBack };
inline const char* HideName(Hide h) {
    switch (h) {
    case Hide::kShown: return "shown";
    case Hide::kNoCopy: return "no copy";
    case Hide::kHandedOver: return "handed over (the game's grenade drawn near it)";
    case Hide::kOutByCount: return "the game's grenade out by its count";
    case Hide::kLate: return "no grenade out by the late cut-off";
    case Hide::kStale: return "a death, a load or the hands stale";
    case Hide::kBlocked: return "its line from the eye blocked this frame";
    case Hide::kWentOff: return "the game's own gone: it went off";
    case Hide::kGivenBack: return "the game's own shown again";
    }
    return "";
}
struct HideIn {
    bool copy = false;            // the copy flying (or lying) at all
    uint32_t frame = 0;           // this frame
    bool gameDrawn = false;       // the game's own grenade seen drawn in the world near it (NoteGameGrenadeDrawn) ...
    uint32_t gameDrawnFrame = 0;  // ... first in this frame
    bool worldFirst = false;      // the world's draws come before the first person's within a frame: hidden from that same frame
    bool countDropped = false;    // the game's count went down (the out) ...
    uint32_t countFrame = 0;      // ... in this frame
    bool keySent = false;         // the game's key pressed for it
    float sinceKey = 0.0f;        // s
    float late = 0.45f;           // s: the late cut-off
    bool stale = false;           // a death, a level's end or load, the hands stale
    bool blocked = false;         // this frame's line from the eye to it answered blocked
};
// Whether the copy is drawn this frame, and why not. Hidden for good: handed over, out by the count (from the frame its drop is read in: the game's own
// grenade was drawn three pictures before that in both films of 2026-12-16, build\survey\m67_throw and m67_drop, so there's never a picture with
// neither; a frame on, as it was till then, only showed two for one picture more), late (no out by then: nothing misleading lies anywhere), stale; for
// this frame only: blocked (never seen through a wall).
inline Hide HideNow(const HideIn& in) {
    if (!in.copy)
        return Hide::kNoCopy;
    if (in.stale)
        return Hide::kStale;
    if (in.gameDrawn && in.frame - in.gameDrawnFrame >= (in.worldFirst ? 0u : 1u) && in.frame >= in.gameDrawnFrame)
        return Hide::kHandedOver;
    if (in.countDropped && in.frame >= in.countFrame)
        return Hide::kOutByCount;
    if (in.keySent && !in.gameDrawn && !in.countDropped && in.sinceKey >= in.late)
        return Hide::kLate;
    if (in.blocked)
        return Hide::kBlocked;
    return Hide::kShown;
}
// For good (the copy ends): every reason but kBlocked and kShown.
inline bool HideEnds(Hide h) { return h != Hide::kShown && h != Hide::kBlocked; }

// The game's grenade drawn in the world is the copy's own when it's first seen within kHandoverNear of the copy's place then.
inline bool NearCopy(const float game[3], const float copy[3]) {
    const float d[3] = {game[0] - copy[0], game[1] - copy[1], game[2] - copy[2]};
    return Finite(game, 3) && Finite(copy, 3) && Length3(d) <= kHandoverNear;
}
// ... and only a grenade new to the world: the game's grenades already in it aren't this throw's (an earlier throw's lying where this one leaves the
// hand or passes: one dropped at the seated player's feet, one at the foot of a near wall the next is thrown at). Every draw with the fingerprint is
// noted, near the copy or not (PrintPlaces); one counts for the handover only where none was drawn (within kLyingNear) before, each place followed as it
// moves on slowly (a grenade rolling to rest), and none in the copy's first kLearnFrames frames (nothing of this throw's is out by then: the game's
// grenade is out 0.30 s after the key at the soonest, grenade.h kOutZero). This throw's own grenade is first drawn where none was, and moves on fast.
constexpr float kLyingNear = 0.05f;       // m: a draw this near a place one was drawn at is that one (3.6 m/s at 72 Hz; a thrown grenade flies 14 m/s)
constexpr uint32_t kLearnFrames = 3;      // frames of the copy's whose draws are only noted
struct PrintPlaces {
    static constexpr int kKept = 32;      // places followed at most (the least lately drawn given up for a new one)
    uint32_t start = 0;                   // the frame count at the copy's start (its draws' frames from it)
    int count = 0;
    float at[kKept][3] = {};
    uint32_t seen[kKept] = {};            // the frame each was last drawn in
    void Reset(uint32_t startFrame) {
        start = startFrame;
        count = 0;
    }
    // A draw with the fingerprint at p (the game's world) in frame f: noted; true when it counts as this throw's grenade: past the first frames, and
    // none drawn within kLyingNear of it before (the same one again in this frame, the other eye or another pass: not counted again).
    bool Note(uint32_t f, const float p[3]) {
        if (!Finite(p, 3))
            return false;
        int oldest = 0;
        for (int k = 0; k < count; ++k) {
            const float d[3] = {p[0] - at[k][0], p[1] - at[k][1], p[2] - at[k][2]};
            if (Length3(d) <= kLyingNear) {
                std::memcpy(at[k], p, sizeof(at[k]));  // (one drawn there before: lying, rolling on slowly, or this frame's again; followed)
                seen[k] = f;
                return false;
            }
            oldest = seen[k] < seen[oldest] ? k : oldest;
        }
        const int k = count < kKept ? count++ : oldest;
        std::memcpy(at[k], p, sizeof(at[k]));
        seen[k] = f;
        return f >= start && f - start >= kLearnFrames;
    }
};

// ---------------------------------------------------------------- once a frame, an eye and a pass

// Ours drawn exactly once in each frame, eye and pass: by the host after the arms' draws, or by the game's own M67 draw redrawn at our bones when it
// comes first there. Claim: true the first time (and noted), false again in the same frame, eye and pass.
struct FirstWins {
    struct Key {
        uint32_t frame = 0;
        int eye = -2;
        uint32_t pass = 0;
        uintptr_t view = 0;
    };
    static constexpr int kKept = 24;
    Key seen[kKept] = {};
    int next = 0;
    bool Claim(uint32_t frame, int eye, uint32_t pass, uintptr_t view = 0) {
        const uint32_t p = pass ? pass : 1u;  // (0 kept as 1, as Claimed reads it)
        for (const Key& k : seen)
            if (k.pass && k.frame == frame && k.eye == eye && k.pass == p && k.view == view)
                return false;
        seen[next] = Key{frame, eye, p, view};
        next = (next + 1) % kKept;
        return true;
    }
    bool Claimed(uint32_t frame, int eye, uint32_t pass, uintptr_t view = 0) const {
        for (const Key& k : seen)
            if (k.pass && k.frame == frame && k.eye == eye && k.pass == (pass ? pass : 1u) && k.view == view)
                return true;
        return false;
    }
};

// ---------------------------------------------------------------- the state drawn this frame

// grenades.cpp latches it once a frame (at Present, after the hands): both eyes, both passes and the fingers draw the same. Poses in the world are the
// M67's mesh into the arms' space with origin (whole metres), as loose's are.
struct Latched {
    uint32_t frame = 0;
    bool any = false;            // anything of the M67's to draw this frame
    int hand = -1;               // the hand holding it (-1 none)
    bool leftInverted = false;   // the left hand's M67 turned over (grenaderows.h kLeft, "lefthold inverted"), else upright (kLeftUpright)
    bool pinIn = true;           // its pin in or on its way out, else out (armed)
    Ring ring = Ring::kIn;
    int ringHand = -1;           // kHooked, kOnFinger: the pin hand
    float ringSlide = 0.0f;      // kHooked: how much of the pull is done (0-1) ...
    float ringMost = 0.0f;       // ... and how far out along the pin's axis all of it is (m: grenades.txt pin's pull)
    float ringBlend = 1.0f;      // kOnFinger
    bool ringLoose = false;      // kLoose: ringWorld (its mesh into the arms' space with origin ringOrigin)
    float ringWorld[12] = {};
    int ringOrigin[3] = {};
    bool copy = false;           // the copy drawn this frame: copyWorld with copyOrigin
    float copyWorld[12] = {};
    int copyOrigin[3] = {};
    int copyHand = -1;           // the hand that let it go (ClearOfHand), -1 none
    float copySince = 0.0f;      // s since
    bool tossed = false;         // ... that copy is one tossed with its pin in (tosscatch.h): drawn whole
    bool air = false;            // one tossed with its pin in while a thrown copy still flies: beside that one, drawn whole at airWorld with airOrigin
    float airWorld[12] = {};
    int airOrigin[3] = {};
    Hide copyHide = Hide::kNoCopy;
};

}  // namespace grenadedraw
