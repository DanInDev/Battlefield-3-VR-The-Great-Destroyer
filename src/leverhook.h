#pragma once
// A side knob's charging handle hooked by the index finger: the owner's two photos of 2026-12-09 (the SCAR-H's handle "over or underhand depending on
// how it's being pulled": "the fist level feels a bit awkward and sometimes hovers over the lever"). Over the top, the back of the hand up and the index
// hooked down in front of the knob; from below, a fist with the index raised and its end curled over the knob's front, the palm toward it. Pure and
// header only: no game calls. handmag.cpp's lever block runs it for a gun whose row points at its hooks (handmag::Gun::leverHooks, the SCAR-H's alone:
// src/scarhhook.h, written by tools/hookfit.cpp); hands.cpp's heldtest 3 and 4 and tools/leverfingerstest.cpp script the hand onto a hook with Scripted
// (one function for both). docs/research/scar-h.md section 13.
//
// Frames: the gun's (x its left, y up, z to the muzzle, metres) and a hand's own bind space (the left glove's, or the right glove's: the left's mirrored
// across x = 0, handpose.h). A hold maps the gun's frame into the hand's bind space with the knob at rest, as handmag's leverHold does: its inverse is the
// glove on the gun. The crook is the point of the knob's axis the bent index holds, in the hand's bind space; the hold puts it on the knob.
//
// The turn about the knob: the real glove's turn on the gun against the hold's own (Rrel = Rreal R0^T, in the gun's frame) taken as its rotation vector
// (its axis times its angle, continuous below 180 degrees: no order of axes, no gimbal lock), whose components are the roll (about the gun's x, the
// knob's own axis), the tilt (about z) and the yaw (about y); each is clamped into the hold's box (tools/hookfit.cpp: clear of the gun at every corner of
// it, every 5 degrees, at every centimetre of the travel). The drawn hand is the hold turned by the clamped vector about its crook and drawn back with the
// knob, so the crook stays on the knob whatever the wrist does. The knob follows the real crook (a hooked finger pulls the knob: turning the wrist with
// the arm still moves the crook 13 to 15 cm from the wrist, so 10 degrees draw the knob about 2.5 cm, where today's fist, measured at the hand's middle
// 6 cm from the wrist, drew it about 1 cm; the critic's amendment 2, kept on purpose: the drawn crook then stays where the real one is along the gun).

#include <algorithm>
#include <cmath>

#include "handpose.h"

namespace leverhook {

inline constexpr bool kOnByDefault = false;  // weapon.txt "scarhhook 1"; no line, or no file: this (handmag.cpp's start, skin.cpp's reader)

enum Kind : int { kNone = 0, kOver = 1, kUnder = 2 };

// The turns a hook follows about its crook, degrees: [0] the roll (about the gun's x), [1] the tilt (about z), [2] the yaw (about y), each lo to hi.
struct Box {
    float lo[3] = {};
    float hi[3] = {};
};

// One hook of one hand (tools/hookfit.cpp fits it; src/scarhhook.h holds the SCAR-H's).
struct Hold {
    bool present = false;                     // false: no fit (withdrawn: nothing of this hook is taken)
    float hold[12] = {};                      // the gun's frame into this hand's own bind space, the knob at rest (3x4, rows: rotation | translation)
    float fingers[handpose::kBones][12] = {}; // the hand's bones in the left glove's layout (hands.cpp flips them onto the right glove)
    float crook[3] = {};                      // the knob's axis point the bent index holds, in this hand's bind space
    float index[4][3] = {};                   // the index finger as posed: its knuckle, middle and last joints and its tip, in this hand's bind space
    Box box;                                  // the turns it follows about the crook
    float clearance = 0.0f;                   // mm: the worst gap to the gun, its optic, its magazine and the knob's post over the box, the travel, the let-go
    float joints[4][3] = {};                  // index, middle, ring, little: knuckle, middle and last joint, degrees towards the palm (handpose::PoseJoints)
    float thumb[6] = {};                      // its thumb: spread, out, roll, base, knuckle, last (degrees)
};

struct Hooks {
    float post[2][3] = {};    // the knob's post: its axis from the receiver's side to its cap, at rest, on the gun's frame
    float postRadius = 0.0f;  // its radius (m)
    float indexRadius = 0.0f; // the index finger's thickness about its joints' line (m): the farthest of its mesh, for the tests' sweeps
    Hold hand[2][2];          // [side: 0 the left, 1 the right][0 over the top, 1 from below]
};

// The take (handmag.cpp's lever block): within this of the hook's place on the knob, measured at the real crook, by the trigger; by the grip, within
// kTakeGrip and nearer than the front grip's place is to the hand (the front's own measure, the palm or the hand's middle): the nearer wins, each by its
// own point (not the fist's measure, the hand's middle to the knob: the right hand's from below has its middle as near its front's place as the knob,
// 9.57 cm each, so by that measure the grip's squeeze at its very hold, and about half of those near it, went to the front: scarhtest H2 and H6 failed
// so). Tighter than the fist's 12 and 10 cm at the hand's
// middle: the crook is 8 to 10 cm in front of the hand's middle and the glove snaps onto the knob by it, and the knob is 10.2 cm from the front grip's
// place.
inline constexpr float kTakeTrigger = 0.06f, kTakeGrip = 0.05f;
// The two hooks' costs: the crook's distance in cm and the turn left over past the box, 10 degrees counting as 1 cm; within kTie of each other, the
// hand's middle above the knob less kTieBelow is over the top, below it from below.
inline constexpr float kDegreesACm = 10.0f, kTie = 0.5f, kTieBelow = 0.02f;
// A hook doesn't claim a squeeze turned more than this past its box (the critic's amendment 6). A squeeze the lever's own reach takes all the same (the
// fist's, 12 and 10 cm at the hand's middle) is given the nearer hook whatever its turn (Choose's anywhere): the fist hovered over the knob, which is what
// the hooks are there to end. Its glove eases onto the hook and its pull is the hand's middle's, as the fist's was (handmag.cpp g_hookLoose).
inline constexpr float kTakeCap = 30.0f;
// The drawn turn follows the real one's clamped vector by at most this a frame (degrees).
inline constexpr float kStepMost = 10.0f;
// The let-go: the glove slid this far out along the gun's x (off the post's end, the knob on the gun's left) and held there while the knob springs
// home (handmag.cpp's 0.06 s), then eased back to the hand (the critic's amendment 3: eased at once, the knob went through the finger).
inline constexpr float kLetOut = 0.025f;
// heldtest 3 and 4's scripted hand rolled this much about the knob's axis (into its box).
inline constexpr float kScriptRoll = 10.0f;

namespace detail {

inline constexpr float kPi = 3.14159265358979f, kRad = kPi / 180.0f;

// 3x3 (rows) and 3x4 (rows: rotation | translation) arithmetic.
inline void Mul3(const float* a, const float* b, float* o) {
    float r[9];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j];
    for (int i = 0; i < 9; ++i)
        o[i] = r[i];
}
inline void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] += a[i * 4 + 3];
    }
    for (int i = 0; i < 12; ++i)
        out[i] = r[i];
}
inline void Invert(const float* m, float* out) {  // a turn with a translation
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = -(r[i * 4] * m[3] + r[i * 4 + 1] * m[7] + r[i * 4 + 2] * m[11]);
    for (int i = 0; i < 12; ++i)
        out[i] = r[i];
}
inline void Transform(const float* m, const float* p, float* out) {
    const float r[3] = {m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3], m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7],
                        m[8] * p[0] + m[9] * p[1] + m[10] * p[2] + m[11]};
    out[0] = r[0], out[1] = r[1], out[2] = r[2];
}
inline void TurnOf(const float* m, float* r) {  // a 3x4's 3x3
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 3 + j] = m[i * 4 + j];
}
// The turn of a rotation vector (radians; Rodrigues).
inline void Exp(const float* v, float* r) {
    const float a = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (a < 1e-7f) {
        const float m[9] = {1.0f, -v[2], v[1], v[2], 1.0f, -v[0], -v[1], v[0], 1.0f};
        for (int i = 0; i < 9; ++i)
            r[i] = m[i];
        return;
    }
    const float x = v[0] / a, y = v[1] / a, z = v[2] / a, c = std::cos(a), s = std::sin(a), t = 1.0f - c;
    const float m[9] = {t * x * x + c,     t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c,
                        t * y * z - s * x, t * x * z - s * y, t * y * z + s * x, t * z * z + c};
    for (int i = 0; i < 9; ++i)
        r[i] = m[i];
}
// A turn's angle (radians, 0 to pi).
inline float AngleOf(const float* r) {
    return std::acos(std::clamp((r[0] + r[4] + r[8] - 1.0f) * 0.5f, -1.0f, 1.0f));
}
// A turn's rotation vector (radians): continuous below pi; at pi (either way round) the axis from the turn's symmetric part, its sign from the rest.
inline void LogOf(const float* r, float* v) {
    const float a = AngleOf(r);
    const float w[3] = {r[7] - r[5], r[2] - r[6], r[3] - r[1]};  // 2 sin(a) times the axis
    if (a < 1e-4f) {
        v[0] = 0.5f * w[0], v[1] = 0.5f * w[1], v[2] = 0.5f * w[2];
        return;
    }
    if (a < kPi - 1e-3f) {
        const float k = a / (2.0f * std::sin(a));
        v[0] = k * w[0], v[1] = k * w[1], v[2] = k * w[2];
        return;
    }
    // Near pi: (R + I) / 2 is about the axis times itself; its largest diagonal's column.
    const float d[3] = {r[0], r[4], r[8]};
    const int i = d[0] >= d[1] && d[0] >= d[2] ? 0 : d[1] >= d[2] ? 1 : 2;
    float axis[3];
    axis[i] = std::sqrt(std::max((d[i] + 1.0f) * 0.5f, 0.0f));
    for (int j = 0; j < 3; ++j)
        if (j != i)
            axis[j] = axis[i] > 1e-6f ? (r[i * 3 + j] + r[j * 3 + i]) / (4.0f * axis[i]) : 0.0f;
    const float n = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    const float sign = axis[0] * w[0] + axis[1] * w[1] + axis[2] * w[2] < 0.0f ? -1.0f : 1.0f;
    for (int j = 0; j < 3; ++j)
        v[j] = n > 1e-6f ? sign * a * axis[j] / n : 0.0f;
}
// Roll, tilt, yaw (degrees) and the rotation vector's x, y, z (radians).
inline void VectorOf(const float* angles, float* v) {
    v[0] = angles[0] * kRad, v[1] = angles[2] * kRad, v[2] = angles[1] * kRad;
}
inline void AnglesOf(const float* v, float* angles) {
    angles[0] = v[0] / kRad, angles[1] = v[2] / kRad, angles[2] = v[1] / kRad;
}

}  // namespace detail

// The hold's crook on the gun's frame, the knob at rest: the point it turns about.
inline void Pivot(const Hold& h, float out[3]) {
    float onGun[12];
    detail::Invert(h.hold, onGun);
    detail::Transform(onGun, h.crook, out);
}

// The glove on the gun (this hand's bind space into the gun's frame): the hold turned by angles (roll, tilt, yaw, degrees) about its crook and drawn back
// pull metres with the knob.
inline void Placed(const Hold& h, const float angles[3], float pull, float gloveInGun[12]) {
    float onGun[12], pivot[3], v[3], r[9];
    detail::Invert(h.hold, onGun);
    detail::Transform(onGun, h.crook, pivot);
    detail::VectorOf(angles, v);
    detail::Exp(v, r);
    float turn[12];
    for (int i = 0; i < 3; ++i) {
        turn[i * 4] = r[i * 3], turn[i * 4 + 1] = r[i * 3 + 1], turn[i * 4 + 2] = r[i * 3 + 2];
        turn[i * 4 + 3] = pivot[i] - (r[i * 3] * pivot[0] + r[i * 3 + 1] * pivot[1] + r[i * 3 + 2] * pivot[2]);
    }
    detail::Compose(turn, onGun, gloveInGun);
    gloveInGun[11] -= pull;
}

// The real glove's turn against the hold's own (above): wanted, its roll, tilt and yaw unclamped; angles, clamped into the box; left, the degrees left
// over between the clamped turn and the real one.
struct Follow {
    float wanted[3] = {};
    float angles[3] = {};
    float left = 0.0f;
};
inline Follow FollowTurn(const Hold& h, const float gloveInGun[12]) {
    Follow f;
    float own[12], r0[9], real[9], r0t[9], rel[9], v[3];
    detail::Invert(h.hold, own);
    detail::TurnOf(own, r0);
    detail::TurnOf(gloveInGun, real);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r0t[i * 3 + j] = r0[j * 3 + i];
    detail::Mul3(real, r0t, rel);
    detail::LogOf(rel, v);
    detail::AnglesOf(v, f.wanted);
    for (int k = 0; k < 3; ++k)
        f.angles[k] = std::clamp(f.wanted[k], h.box.lo[k], h.box.hi[k]);
    float vc[3], rc[9], rct[9], rest[9];
    detail::VectorOf(f.angles, vc);
    detail::Exp(vc, rc);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            rct[i * 3 + j] = rc[j * 3 + i];
    detail::Mul3(rct, rel, rest);
    f.left = detail::AngleOf(rest) / detail::kRad;
    return f;
}

// The real crook on the gun's frame (this hand's glove on the gun).
inline void CrookOf(const Hold& h, const float gloveInGun[12], float out[3]) {
    detail::Transform(gloveInGun, h.crook, out);
}

// Which hook a fresh squeeze takes (handmag.cpp's take and Claims, the same test on the same numbers): side's hooks, its real glove on the gun, the
// squeeze by the grip (else the trigger), how far the front grip's place is from the hand (the front's own measure), and the hand's middle's height on
// the gun. anywhere: the squeeze is the lever's already (the fist's own reach), only which hook is asked: the nearer by the costs, no reach and no cap.
struct Choice {
    Kind kind = kNone;           // the hook taken; kNone, none
    bool inReach = false;        // a hook within the take's reach: taken, or turned past kTakeCap (missed)
    bool missed = false;         // ... in reach but turned past kTakeCap: none claims it
    float off = 0.0f;            // the hook taken (or the nearest in reach): its real crook's distance from its place on the knob (m)
    float at[3] = {};            // ... that, on the gun's frame (the real crook less its place)
    float left = 0.0f;           // ... the turn left over past its box (degrees)
    float angles[3] = {};        // ... the real turn clamped into its box (roll, tilt, yaw)
    float crookZ = 0.0f;         // ... its real crook's z on the gun (the pull is measured from there)
    float otherOff = -1.0f;      // the other hook's distance and turn left over (-1: this hand hasn't that hook)
    float otherLeft = -1.0f;
};
inline Choice Choose(const Hooks& hooks, int side, const float gloveInGun[12], bool byGrip, float toFront, float middleY, bool anywhere = false) {
    Choice c;
    const Hold* const own = hooks.hand[side == 1 ? 1 : 0];
    float off[2] = {}, left[2] = {}, cost[2] = {}, at[2][3] = {}, angles[2][3] = {}, crookZ[2] = {};
    bool reach[2] = {}, takes[2] = {};
    const float most = byGrip ? kTakeGrip : kTakeTrigger;
    for (int k = 0; k < 2; ++k) {
        if (!own[k].present)
            continue;
        float pivot[3], crook[3];
        Pivot(own[k], pivot);
        CrookOf(own[k], gloveInGun, crook);
        for (int i = 0; i < 3; ++i)
            at[k][i] = crook[i] - pivot[i];
        off[k] = std::sqrt(at[k][0] * at[k][0] + at[k][1] * at[k][1] + at[k][2] * at[k][2]);
        const Follow f = FollowTurn(own[k], gloveInGun);
        left[k] = f.left;
        for (int i = 0; i < 3; ++i)
            angles[k][i] = f.angles[i];
        crookZ[k] = crook[2];
        cost[k] = off[k] * 100.0f + left[k] / kDegreesACm;
        reach[k] = anywhere || (off[k] < most && (!byGrip || off[k] < toFront));
        takes[k] = reach[k] && (anywhere || left[k] <= kTakeCap);
    }
    c.inReach = reach[0] || reach[1];
    int pick = -1;
    if (takes[0] && takes[1]) {
        const float pivotY = [&] {
            float p[3];
            Pivot(own[0], p);
            return p[1];
        }();
        pick = std::fabs(cost[0] - cost[1]) <= kTie ? (middleY > pivotY - kTieBelow ? 0 : 1) : cost[0] < cost[1] ? 0 : 1;
    } else if (takes[0] || takes[1]) {
        pick = takes[0] ? 0 : 1;
    } else if (c.inReach) {
        c.missed = true;
        pick = reach[0] && reach[1] ? (cost[0] <= cost[1] ? 0 : 1) : reach[0] ? 0 : 1;  // (what's said: the nearer)
    }
    if (pick < 0)
        return c;
    if (!c.missed)
        c.kind = pick == 0 ? kOver : kUnder;
    c.off = off[pick];
    c.left = left[pick];
    c.crookZ = crookZ[pick];
    for (int i = 0; i < 3; ++i)
        c.at[i] = at[pick][i], c.angles[i] = angles[pick][i];
    if (own[1 - pick].present)
        c.otherOff = off[1 - pick], c.otherLeft = left[1 - pick];
    return c;
}

// heldtest 3 (over the top) and 4 (from below)'s scripted hand on a gun with hooks: the glove on the gun with this hand's hook's crook on the knob, rolled
// kScriptRoll about the knob's axis (clamped into its box). hands.cpp and tools/leverfingerstest.cpp both script it from here (the critic's amendment 9:
// one function, not a copy in each). False: this hand has no such hook.
inline bool Scripted(const Hooks& hooks, int side, bool under, float gloveInGun[12]) {
    const Hold& h = hooks.hand[side == 1 ? 1 : 0][under ? 1 : 0];
    if (!h.present)
        return false;
    const float angles[3] = {std::clamp(kScriptRoll, h.box.lo[0], h.box.hi[0]), std::clamp(0.0f, h.box.lo[1], h.box.hi[1]),
                             std::clamp(0.0f, h.box.lo[2], h.box.hi[2])};
    Placed(h, angles, 0.0f, gloveInGun);
    return true;
}

}  // namespace leverhook
