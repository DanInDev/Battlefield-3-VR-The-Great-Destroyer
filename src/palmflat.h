#pragma once
// An open hand laid on a wall lies flat on it, finger by finger, and eases back to the tracked hand as it leaves (the owner, 2026-12-22: "if I put my hand on
// a wall it lays perfectly flat on that wall, my palm sat flat right on it with my fingers pressed and when letting the hand go away from the wall the hand
// goes back to its formal model"). weapon.txt "palmflat 1"; docs/research/palm-flat.md. Pure, header only: floats in and out, no call of the game's.
// src/palmflatrun.cpp runs it in the game on the solid world's own frame and rays (solid.h, solidrun.cpp), tools/palmflattest.cpp in a made-up world,
// tools/palmflatview.cpp pictures it.
//
// And any other touch the same way (the owner the same night: "bones react to collisions real time"): no stored pose anywhere. Every frame each finger's own
// skin is held against the faces known round it, and a finger that would be in one gives way at its joints, the way it's pushed: a fingertip brushed along a
// door frame bends back, fingers pushed at a wall curl, a finger either side of a post goes to its side. What its joints can't take, the hand is held out by.
//
//   - Only what's drawn is moved: the glove's place and turn and its fingers' joints. Never the tracked hand, an input or the soldier. Every squeeze goes by
//     the real hand.
//   - Where the glove lies is worked out afresh each frame from the real hand and the newest faces. What's kept from frame to frame: the faces' last answers
//     (a quarter second at most), how far the hold is eased in, what's left of an ease after a change of face (a tenth of a second), and the skin's own
//     stick to the wall (a millimetre and a half at most).
//   - The hands' two layouts are one here: a right hand comes in as the left hand it's the mirror image of (its glove's place with the mirror in it), as the
//     solid world has it.
//   - Lengths in metres, angles in degrees where a name doesn't say otherwise. A 3x4 is three rows, rotation | place.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>

#include <emmintrin.h>

#include "armik.h"
#include "ground.h"
#include "handpose.h"
#include "loosethings.h"
#include "palmbar.h"
#include "palmslide.h"
#include "solid.h"
#include "solidwords.h"

namespace palmflat {

// ---- The default: on since 2026-12-23, filmed and played by the owner on 2026-12-22 (weapon.txt "palmflat 0": the hand as it's held) ----
inline constexpr bool kOnByDefault = true;

inline constexpr float kNear = 0.07f;        // the palm this far off a face: the hand begins to turn flat ...
inline constexpr float kNearReach = 0.60f;   // ... and so much further for each metre its foremost part stands ahead of the palm
inline constexpr float kTurnAll = 55.0f, kTurnNone = 75.0f;  // turned flat from so far off its own direction; past the second not at all
inline constexpr float kSettle = 0.006f, kSettleFrom = 0.030f;  // the last centimetres: from so near, the palm is on the face; begins from the second
inline constexpr float kLower_ = 0.008f;     // on something uneven the palm is let down till its skin touches, this far at the most
inline constexpr float kPress = 0.08f;       // the real hand this far past the face: pressed all the way
inline constexpr float kSquash = 0.0008f;    // the pads' give, pressed all the way (never as deep as the glove's 1.5 mm)
inline constexpr float kBall = 0.0012f;      // the ball of the thumb gives this much (within the glove's 1.5 mm): a hand rests on it and on its heel
inline constexpr float kHold = 0.10f;        // seconds in and out of the whole (a gate opened or shut)
inline constexpr float kEase = 0.12f;        // seconds from one face to another
inline constexpr float kTurnStep = 11.0f, kPlaceStep = 0.012f, kJointStep = 11.0f;  // the most a frame of 1/72 s may add of its own: degrees, metres, degrees
inline constexpr float kStickPlace = 0.0015f, kStickTurn = 0.8f;  // a hand on a wall: shaken less than this along it, it lies still
inline constexpr float kDeepMost = 0.10f;    // the palm further past a face than this: let go of (as the solid world lets a hand go)
inline constexpr float kDeepTop = 0.60f;     // ... a floor, a desk, a bonnet once it lies there: a seated player's real hand goes far under those
inline constexpr float kInMost = 0.0012f;        // the deepest skin of a hand that slides (palmslide.h)
inline constexpr float kBrought = 0.024f;        // turned flat no further than brings the shoulder this much more along than the real hand does
inline constexpr float kOut = 0.01f;         // ... till it's less than this in
inline constexpr float kEdgeOn = 0.08f;      // a hand that slides turns from laid flat to as the real one is, or back, over so much of that one's way
inline constexpr float kPastUp = 0.03f, kPastDown = 0.05f;  // down past an edge: from so far over the face to so far under it
inline constexpr float kPlane = 0.05f;       // let go of in a wall: a ray meeting something level with it, within this of its face, met that wall
inline constexpr float kGoneRound = 0.15f;   // ... and it's out of it by the side once the wall hasn't stood before his hand for so long (seconds)
inline constexpr float kGoneAlong = 0.6f;    // ... or, with no ray to say so, once it's so far from where it went in
inline constexpr float kOutFor = 0.3f;       // ... out before it again: for so long that wall's far side still isn't met (a panel is thinner than what's asked behind the palm)
inline constexpr float kSame = 12.0f, kSameOff = 0.008f;  // faces within so many degrees and metres of each other are one surface to the palm (a map's triangles)
inline constexpr float kFaceEase = 0.03f;    // ... and a change among those comes in over this
inline constexpr float kLower = 0.012f;      // a finger's ray meeting something so far under the palm's face or more: past its edge
inline constexpr float kRayUp = 0.05f, kRayDown = 0.035f;  // the rays at a face known: from so far off it to so far under it
inline constexpr float kTipDown = 0.070f;                  // ... under a fingertip (a sandbag falls away by as much)
inline constexpr float kProbeBack = 0.04f, kProbeOn = 0.14f;  // the ray out of a palm with no face yet: from behind it to so far ahead
inline constexpr float kWaySide = 0.0055f;   // the rays along a finger: this far to either side of its middle
inline constexpr float kRoundUp = 0.004f;    // the rays along the face from the palm's middle, four ways: so far over it (a step's side, another wall)
inline constexpr float kRoundReach[4] = {0.17f, 0.13f, 0.10f, 0.10f};  // ... ahead past the fingers, to the thumb's side, past the heel, to the little finger's side
inline constexpr float kStepMost = 0.050f;   // what stands on the face no higher than this the hand goes up on (a step, a panel, a plank); higher, it's another wall
inline constexpr float kHere = 0.0025f;      // two rays that met a thing within this of each other met the same place of it (metres)
inline constexpr float kBeside = 0.007f;     // where a ray under the hand met nothing the next goes so far aside: two of them say a face ends, one only a gap in it
inline constexpr float kSideUnder = 0.012f, kSideOut = 0.03f;  // the ray back under an edge at its side: so far under the face, begun so far past the fingertip
inline constexpr float kAnswerMost = 0.25f;  // a slot's answer older than this is none (seconds)
inline constexpr unsigned long long kEndLooks = 160;  // ... a finger's end with no side met: believed after this
inline constexpr unsigned long long kPastLong = 20000, kPastLooks = 700;  // ... with palmslide.h: so long, and looked at again once it's older than this
inline constexpr unsigned long long kPastMost = 2000, kPastMoves = 300;  // ... but where something was met stays known so long (ms), if no ray has gone through there since; a car, a door that stands still
inline constexpr unsigned long long kFrameMost = 50;   // a frame counts for so much of either at the most (ms; the solid world's): one longer is the game's, loading
inline constexpr float kMovingMost = 0.7f;   // a face going faster than this isn't one to lie on (solid.h's)
inline constexpr float kPi = 3.14159265f, kDeg = kPi / 180.0f;

// A hand laid on a flat face: each finger turned towards the thumb at its knuckle, touched lightly and pressed all the way; the thumb out to the side.
// The fan and the arch of a hand that lies on something, by the game's own hands put on the ground (1p_ExplosionReaction_ToGround_Front, 2.33 s: a finger lying is never
// straight: its knuckle goes back, its middle and last joints bend a little, the index's least, the little finger's most). Pressed: wider and flatter, the last joints back.
inline constexpr float kApart[4] = {12.0f, 5.0f, -3.0f, -10.0f}, kApartPressed[4] = {16.0f, 6.0f, -7.0f, -17.0f};
inline constexpr float kArchMiddle[4] = {8.0f, 11.0f, 15.0f, 18.0f}, kArchMiddlePressed[4] = {15.0f, 17.0f, 19.0f, 18.0f};
inline constexpr float kArchLast[4] = {7.0f, 9.0f, 12.0f, 14.0f}, kArchLastPressed[4] = {-6.0f, -6.0f, -5.0f, -4.0f};
// With nothing to lie on it hangs loose, each finger a little more than the one before it (and reaches kReach further for what it all but touches); a hanging finger's
// knuckle is no further down than its neighbour's by more than kEven.
inline constexpr float kLoose[4][3] = {{22.0f, 28.0f, 14.0f}, {24.0f, 31.0f, 16.0f}, {27.0f, 35.0f, 18.0f}, {31.0f, 40.0f, 21.0f}}, kReach[3] = {9.0f, 13.0f, 11.0f}, kEven = 10.0f;
struct Thumb {
    float spread, out, roll, base, knuckle, last;
};
inline constexpr Thumb kThumb = {0.0f, 0.0f, 15.0f, 0.0f, -3.0f, 19.0f}, kThumbPressed = {6.0f, 0.0f, 16.0f, 0.0f, -3.0f, 13.0f};
inline constexpr float kThumbOutLeast = -28.0f, kThumbOutMost = 24.0f;
inline constexpr float kThumbDownMost = 20.0f;  // ... and its end the same way at its knuckle (three fifths of it more at the last joint)
// Each joint's range for a finger lying on something (degrees towards the palm): bent back as far as a real one goes, bent over an edge as far as one hangs.
inline constexpr float kKnuckleLeast = -46.0f, kMiddleLeast = -4.0f, kLastLeast = -4.0f, kLastLeastPressed = -9.0f;
inline constexpr float kSettled = 0.9f;  // degrees: a joint lying where it lies isn't laid down further for less than this (a trembling hand, a map's next triangle)
// A finger pushed at gives way by itself for the first centimetres (all the hand's fingers open: kGiveAll; one alone pointing: kGiveOne), the hand is held out
// for the rest; bent back as far as above, curled to this far, sideways by so much; the thumb out of the palm's plane, either way, and bent.
inline constexpr float kGiveOne = 0.006f, kGiveAll = 0.024f;
inline constexpr float kCurls[3] = {70.0f, 95.0f, 60.0f}, kSideways = 13.0f;
inline constexpr float kThumbBack = -30.0f, kThumbOn = 26.0f, kThumbBends[3] = {14.0f, 45.0f, 55.0f};
inline constexpr float kGiveStarts = 0.0010f, kGiveEnds = 0.0003f, kShareHair = 0.015f;  // in by more than the first it gives way, to no more than the second
inline constexpr float kHair = 0.08f;        // degrees: a joint still touching to within this stays where it is
inline constexpr float kGiveBack = 0.035f;   // seconds: a finger easing back once there's room (some 0.1 s in all)
// A finger curled this far of a fist's bend isn't laid (a fist, a pointing hand): from the first on less, past the second not at all.
inline constexpr float kCurlFrom = 0.12f, kCurlTo = 0.40f;

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Small sums (solid.h's, and turns).

using solid::Dot;
using solid::Fine;
using solid::Length;
using solid::Place;
using solid::Smooth;
using solid::Turn;
using solid::TurnBack;
using solid::Within;

inline void Cross(const float* a, const float* b, float* o) {
    const float r[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    std::memcpy(o, r, sizeof(r));
}
inline float Unit(float* v) {
    const float n = Length(v);
    if (n > 1e-9f)
        v[0] /= n, v[1] /= n, v[2] /= n;
    return n;
}
inline void Add(const float* a, const float* b, float k, float* o) {
    for (int i = 0; i < 3; ++i)
        o[i] = a[i] + b[i] * k;
}
inline void Less(const float* a, const float* b, float* o) {
    for (int i = 0; i < 3; ++i)
        o[i] = a[i] - b[i];
}

struct Q {
    float w = 1.0f, x = 0.0f, y = 0.0f, z = 0.0f;
};
inline Q About(const float* unit, float degrees) {
    const float h = degrees * kDeg * 0.5f, s = std::sin(h);
    return {std::cos(h), unit[0] * s, unit[1] * s, unit[2] * s};
}
inline Q operator*(const Q& a, const Q& b) {
    return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}
inline Q Back(const Q& q) {
    return {q.w, -q.x, -q.y, -q.z};
}
inline Q Unit(Q q) {
    const float n = std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    return n > 1e-9f ? Q{q.w / n, q.x / n, q.y / n, q.z / n} : Q{};
}
inline void Turn(const Q& q, const float* v, float* o) {
    const float u[3] = {q.x, q.y, q.z};
    float a[3], b[3];
    Cross(u, v, a);
    for (int i = 0; i < 3; ++i)
        a[i] = 2.0f * a[i];
    Cross(u, a, b);
    for (int i = 0; i < 3; ++i)
        o[i] = v[i] + q.w * a[i] + b[i];
}
inline void Rows(const Q& q, float* m) {  // (its nine numbers into a 3x4)
    const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z, xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z, wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    m[0] = 1 - 2 * (yy + zz), m[1] = 2 * (xy - wz), m[2] = 2 * (xz + wy);
    m[4] = 2 * (xy + wz), m[5] = 1 - 2 * (xx + zz), m[6] = 2 * (yz - wx);
    m[8] = 2 * (xz - wy), m[9] = 2 * (yz + wx), m[10] = 1 - 2 * (xx + yy);
}
inline Q FromRows(const float* m) {
    const float t = m[0] + m[5] + m[10];
    Q q;
    if (t > 0.0f) {
        const float s = std::sqrt(t + 1.0f) * 2.0f;
        q = {0.25f * s, (m[9] - m[6]) / s, (m[2] - m[8]) / s, (m[4] - m[1]) / s};
    } else if (m[0] > m[5] && m[0] > m[10]) {
        const float s = std::sqrt(1.0f + m[0] - m[5] - m[10]) * 2.0f;
        q = {(m[9] - m[6]) / s, 0.25f * s, (m[1] + m[4]) / s, (m[2] + m[8]) / s};
    } else if (m[5] > m[10]) {
        const float s = std::sqrt(1.0f + m[5] - m[0] - m[10]) * 2.0f;
        q = {(m[2] - m[8]) / s, (m[1] + m[4]) / s, 0.25f * s, (m[6] + m[9]) / s};
    } else {
        const float s = std::sqrt(1.0f + m[10] - m[0] - m[5]) * 2.0f;
        q = {(m[4] - m[1]) / s, (m[2] + m[8]) / s, (m[6] + m[9]) / s, 0.25f * s};
    }
    return Unit(q);
}
inline float Degrees(const Q& q) {  // (how far it turns, 0 to 180)
    return 2.0f * std::atan2(std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z), std::fabs(q.w)) / kDeg;
}
// So much of a turn (0 none, 1 all of it), the short way round.
inline Q Share(const Q& q, float k) {
    const float s = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z);
    if (!(s > 1e-7f))
        return {};
    const float half = std::atan2(s, std::fabs(q.w)) * k, sign = q.w < 0.0f ? -1.0f : 1.0f, f = std::sin(half) / s * sign;
    return {std::cos(half), q.x * f, q.y * f, q.z * f};
}
inline Q Between(const Q& a, const Q& b, float k) {  // (from a to b)
    return Unit(Share(b * Back(a), k) * a);
}
// The shortest turn from one direction to another (units); opposite ones: about any line across.
inline Q Onto(const float* from, const float* to) {
    float a[3];
    Cross(from, to, a);
    const float c = Dot(from, to);
    if (c < -0.9999f) {
        const float any[3] = {std::fabs(from[0]) < 0.8f ? 1.0f : 0.0f, std::fabs(from[0]) < 0.8f ? 0.0f : 1.0f, 0.0f};
        Cross(from, any, a);
        Unit(a);
        return {0.0f, a[0], a[1], a[2]};
    }
    return Unit(Q{1.0f + c, a[0], a[1], a[2]});
}
inline float Angle(const float* a, const float* b) {  // (between two units, degrees)
    float x[3];
    Cross(a, b, x);
    return std::atan2(Length(x), Dot(a, b)) / kDeg;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The hand: its joints (handpose.h's) and its skin.

struct Rig {
    float joint[5][4][3];              // each finger's three joints and its tip
    float palm[3];                     // out of the palm
    float bend[5][3];                  // the line each finger bends about (positive: towards the palm)
    float along[5][3], down[5][3];     // from its knuckle on, across that line; and where a bend takes that (towards the palm)
    float thumbOut[3], thumbLong[3];   // the lines the thumb swings out and rolls about at its base
    int bone[5][4];                    // each finger's bone past so many joints (1-3)
};
inline Rig MakeRig() {
    Rig r{};
    handpose::Joints(r.joint);
    handpose::PalmNormal(r.palm);
    Unit(r.palm);
    for (int b = 0; b < handpose::kBones; ++b)
        if (const int f = handpose::FingerOf(b), d = handpose::DepthOf(b); f >= 0 && d >= 1 && d <= 3)
            r.bone[f][d] = b;
    const auto lineOf = [&](const handpose::JointPose& p, int f, float* line) {  // (a turn's own line, out of the very poser)
        float bones[handpose::kBones][12];
        handpose::PoseJoints(p, 1.0f, bones, 1.0f);
        const float* m = bones[r.bone[f][1]];
        line[0] = m[9] - m[6], line[1] = m[2] - m[8], line[2] = m[4] - m[1];
        Unit(line);
    };
    for (int f = 0; f < 5; ++f) {
        handpose::JointPose p;
        if (f == 0)
            p.thumbBase = 60.0f;
        else
            p.finger[f - 1][0] = 60.0f;
        lineOf(p, f, r.bend[f]);
        float on[3];
        Less(r.joint[f][3], r.joint[f][0], on);
        const float k = Dot(on, r.bend[f]);
        Add(on, r.bend[f], -k, r.along[f]);
        Unit(r.along[f]);
        Cross(r.bend[f], r.along[f], r.down[f]);
    }
    handpose::JointPose out, roll;
    out.thumbOut = 60.0f, roll.thumbRoll = 60.0f;
    lineOf(out, 0, r.thumbOut);
    lineOf(roll, 0, r.thumbLong);
    return r;
}
inline const Rig& TheRig() {
    static const Rig r = MakeRig();
    return r;
}

// The skin's own points that ever touch something (palmskin.h, measured from the six hands' meshes by tools/palmskin.cpp): each in the gloves' bind space
// with the bones it moves with.
struct SkinPoint {
    float at[3];
    uint8_t bone[4];
    uint8_t share[4];  // (out of 255, the greatest first)
    int8_t finger;     // 0 the thumb ... 4 the little finger, -1 the palm
    uint8_t part;      // past how many joints (0 the palm's own)
};
struct Skin {
    const SkinPoint* points = nullptr;
    int count = 0;
    float down[3] = {};    // out of the palm: the face a flat hand lies on faces against this
    float centre[3] = {};  // on that face, under the palm's middle
};
inline constexpr int kPointsMost = 760;
inline void Skinned(const SkinPoint& p, const float (*bones)[12], float* o) {
    float s[3] = {};
    for (int k = 0; k < 4 && p.share[k]; ++k) {
        float q[3];
        Place(bones[p.bone[k]], p.at, q);
        const float w = p.share[k] / 255.0f;
        s[0] += q[0] * w, s[1] += q[1] * w, s[2] += q[2] * w;
    }
    std::memcpy(o, s, sizeof(s));
}

// A hand's joints as turns, each of its bone against the one before it.
struct Joints {
    Q of[5][3];
};
inline void ReadJoints(const float (*bones)[12], Joints& j) {
    const Rig& r = TheRig();
    for (int f = 0; f < 5; ++f) {
        Q before;
        for (int d = 1; d <= 3; ++d) {
            const Q now = FromRows(bones[r.bone[f][d]]);
            j.of[f][d - 1] = Unit(Back(before) * now);
            before = now;
        }
    }
}
// ... and its finger bones made of them, each turning about its own joint.
inline void MakeBones(const Joints& j, float (*bones)[12]) {
    const Rig& r = TheRig();
    for (int f = 0; f < 5; ++f) {
        float m[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        for (int d = 1; d <= 3; ++d) {
            float t[12];
            Rows(j.of[f][d - 1], t);
            float at[3];
            Turn(t, r.joint[f][d - 1], at);
            for (int i = 0; i < 3; ++i)
                t[i * 4 + 3] = r.joint[f][d - 1][i] - at[i];
            solid::Then(m, t, m);
            std::memcpy(bones[r.bone[f][d]], m, sizeof(m));
        }
    }
}
// A finger's bend in all (degrees towards the palm): a fist's some 255, relaxed 32 to 56, straight 8 to 26.
inline float BendOf(const Joints& j, int f) {
    const Rig& r = TheRig();
    float sum = 0.0f;
    for (int d = 0; d < 3; ++d) {
        const Q& q = j.of[f][d];
        float a = 2.0f * std::atan2(q.x * r.bend[f][0] + q.y * r.bend[f][1] + q.z * r.bend[f][2], q.w) / kDeg;
        if (a > 180.0f)
            a -= 360.0f;
        if (a < -180.0f)
            a += 360.0f;
        sum += a;
    }
    return sum;
}

// A laid hand's angles: each finger's knuckle, middle and last joint; the thumb's swing out at its base.
struct Laid {
    float finger[4][3] = {};
    float thumbOut = 0.0f, thumbDown = 0.0f;
};
inline void LaidJoints(const Laid& l, float press, Joints& j) {
    const Rig& r = TheRig();
    for (int f = 1; f < 5; ++f) {
        const float apart = kApart[f - 1] + (kApartPressed[f - 1] - kApart[f - 1]) * press;
        j.of[f][0] = Unit(About(r.palm, apart) * About(r.bend[f], l.finger[f - 1][0]));
        j.of[f][1] = About(r.bend[f], l.finger[f - 1][1]);
        j.of[f][2] = About(r.bend[f], l.finger[f - 1][2]);
    }
    const auto mix = [&](float Thumb::* m) { return kThumb.*m + (kThumbPressed.*m - kThumb.*m) * press; };
    j.of[0][0] = Unit(About(r.palm, mix(&Thumb::spread)) * About(r.thumbOut, l.thumbOut) * About(r.thumbLong, mix(&Thumb::roll)) * About(r.bend[0], mix(&Thumb::base)));
    j.of[0][1] = Unit(About(r.thumbOut, l.thumbDown) * About(r.bend[0], mix(&Thumb::knuckle)));
    j.of[0][2] = Unit(About(r.thumbOut, 0.6f * l.thumbDown) * About(r.bend[0], mix(&Thumb::last)));
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The surface round a hand, of the faces its rays met: the palm's own, cut off where another falls away from it (a desk's side, the next tangent of something
// round: solid is behind them all), and what stands over it or beside it (a step, a ledge, another wall: solid is behind either).

struct Plane {
    float n[3] = {}, d = 0.0f;  // over it: Dot(n, x) + d
    float at[3] = {};           // where it was met
    float fade = 0.0f;          // a face as good as the palm's own, a little tilted (a map's next triangle): further than kPatchOwn from there it goes on as that one does
    float m[3] = {}, e = 0.0f;  // where bounded, only behind this one too: a step's top ends at its side (over it: Dot(m, x) + e)
    bool bounded = false;
    bool own = false;           // met under the palm itself: its own face, a little higher
    bool adds = false;          // stands over the palm's own face (or is a lower one past its edge, or another wall)
};
inline constexpr float kPatchOwn = 0.010f;
struct Set {
    static constexpr int kMost = 14;
    Plane of[kMost];
    int count = 0;
    void Put(const float* n, const float* p, bool adds, float fade = 0.0f, bool own = false) {
        if (count >= kMost)
            return;
        Plane& x = of[count++];
        std::memcpy(x.n, n, sizeof(x.n));
        std::memcpy(x.at, p, sizeof(x.at));
        x.d = -Dot(n, p);
        x.adds = adds;
        x.fade = fade;
        x.own = own;
        x.bounded = false;
    }
    // ... and only behind another (its way out, a point of it).
    void Bound(const float* m, const float* p) {
        Plane& x = of[count - 1];
        std::memcpy(x.m, m, sizeof(x.m));
        x.e = -Dot(m, p);
        x.bounded = true;
    }
};
// The same surface in a placement's own space.
inline void SeenFrom(const Set& s, const float* place, Set& o) {
    o.count = s.count;
    const float at[3] = {place[3], place[7], place[11]};
    for (int i = 0; i < s.count; ++i) {
        const Plane& p = s.of[i];
        Plane& q = o.of[i];
        float v[3];
        TurnBack(place, p.n, q.n);
        q.d = p.d + Dot(p.n, at);
        Less(p.at, at, v);
        TurnBack(place, v, q.at);
        q.adds = p.adds, q.fade = p.fade, q.own = p.own, q.bounded = p.bounded;
        if (p.bounded)
            TurnBack(place, p.m, q.m), q.e = p.e + Dot(p.m, at);
    }
}
// A face met, against the palm's own (its normal, a point of it under the palm): it adds to it where it stands over it, or where the palm's own point is well
// in front of it (a lower step); else it cuts it off. same: it is the palm's own, or as good as.
inline bool Adds(const float* n0, const float* p0, const float* n, const float* p, bool& same) {
    float d[3];
    Less(p, p0, d);
    const float over = Dot(d, n0), front = -Dot(d, n);
    same = std::fabs(over) < 0.0003f && std::fabs(front) < 0.0003f && Dot(n0, n) > 0.9999f;
    return over > 0.0005f || front > 0.0005f;
}
// (A face that adds and was met under the palm itself is the palm's own, a little higher: what cuts that off cuts it off too. One met elsewhere isn't cut.)
// How near many points come to the surface (in it: negative; no surface: far), each first turned by (c, s) in the first two of its numbers and moved by (ox, oy).
inline float NearestOf(const float* x, const float* y, const float* z, int n, const Set& s, float c = 1.0f, float si = 0.0f, float ox = 0.0f, float oy = 0.0f) {
    if (n <= 0 || s.count <= 0)
        return FLT_MAX;
    float few[3][4];
    if (n < 4) {
        for (int i = 0; i < 4; ++i)
            few[0][i] = x[i < n ? i : n - 1], few[1][i] = y[i < n ? i : n - 1], few[2][i] = z[i < n ? i : n - 1];
        x = few[0], y = few[1], z = few[2], n = 4;
    }
    int first = 0;  // the palm's own
    while (first < s.count && s.of[first].adds)
        ++first;
    const __m128 far_ = _mm_set1_ps(FLT_MAX), low = _mm_set1_ps(-FLT_MAX), C = _mm_set1_ps(c), S = _mm_set1_ps(si), OX = _mm_set1_ps(ox), OY = _mm_set1_ps(oy);
    __m128 nearest = far_;
    for (int i = 0; i < n; i += 4) {
        const int k = i + 4 <= n ? i : n - 4;
        const __m128 a = _mm_loadu_ps(x + k), b = _mm_loadu_ps(y + k), Z = _mm_loadu_ps(z + k);
        const __m128 X = _mm_add_ps(_mm_sub_ps(_mm_mul_ps(a, C), _mm_mul_ps(b, S)), OX), Y = _mm_add_ps(_mm_add_ps(_mm_mul_ps(a, S), _mm_mul_ps(b, C)), OY);
        __m128 own = far_, cut = low, least = far_;
        for (int j = 0; j < s.count; ++j) {
            const Plane& p = s.of[j];
            __m128 d = _mm_add_ps(_mm_add_ps(_mm_mul_ps(X, _mm_set1_ps(p.n[0])), _mm_mul_ps(Y, _mm_set1_ps(p.n[1]))), _mm_add_ps(_mm_mul_ps(Z, _mm_set1_ps(p.n[2])), _mm_set1_ps(p.d)));
            if (p.fade > 0.0f) {
                const __m128 u = _mm_sub_ps(X, _mm_set1_ps(p.at[0])), v = _mm_sub_ps(Y, _mm_set1_ps(p.at[1])), w = _mm_sub_ps(Z, _mm_set1_ps(p.at[2]));
                const __m128 r = _mm_sqrt_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(u, u), _mm_mul_ps(v, v)), _mm_mul_ps(w, w)));
                d = _mm_add_ps(d, _mm_mul_ps(_mm_max_ps(_mm_sub_ps(r, _mm_set1_ps(kPatchOwn)), _mm_setzero_ps()), _mm_set1_ps(p.fade)));
            }
            if (p.bounded)
                d = _mm_max_ps(d, _mm_add_ps(_mm_add_ps(_mm_mul_ps(X, _mm_set1_ps(p.m[0])), _mm_mul_ps(Y, _mm_set1_ps(p.m[1]))), _mm_add_ps(_mm_mul_ps(Z, _mm_set1_ps(p.m[2])), _mm_set1_ps(p.e))));
            if (j == first || p.own)
                own = _mm_min_ps(own, d);
            else if (p.adds)
                least = _mm_min_ps(least, d);
            else
                cut = _mm_max_ps(cut, d);
        }
        nearest = _mm_min_ps(nearest, _mm_min_ps(_mm_max_ps(own, cut), least));
    }
    float o[4];
    _mm_storeu_ps(o, nearest);
    return std::fmin(std::fmin(o[0], o[1]), std::fmin(o[2], o[3]));
}

// ---- A posed hand's skin, all of it at once ----
struct Moves {  // (each bone's four columns)
    alignas(16) float c[handpose::kBones][4][4];
    void Put(int b, const float* m) {
        for (int j = 0; j < 4; ++j)
            c[b][j][0] = m[j], c[b][j][1] = m[4 + j], c[b][j][2] = m[8 + j], c[b][j][3] = 0.0f;
    }
};
struct Cloud {
    float x[kPointsMost], y[kPointsMost], z[kPointsMost];
};
inline void PoseSkin(const Skin& s, const Moves& m, int from, int to, Cloud& o) {
    const __m128 whole = _mm_set1_ps(1.0f / 255.0f);
    for (int i = from; i < to; ++i) {
        const SkinPoint& p = s.points[i];
        const __m128 px = _mm_set1_ps(p.at[0]), py = _mm_set1_ps(p.at[1]), pz = _mm_set1_ps(p.at[2]);
        __m128 sum = _mm_setzero_ps();
        for (int k = 0; k < 4 && p.share[k]; ++k) {
            const auto& c = m.c[p.bone[k]];
            const __m128 q = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_load_ps(c[0]), px), _mm_mul_ps(_mm_load_ps(c[1]), py)), _mm_add_ps(_mm_mul_ps(_mm_load_ps(c[2]), pz), _mm_load_ps(c[3])));
            sum = _mm_add_ps(sum, _mm_mul_ps(q, _mm_mul_ps(_mm_set1_ps(static_cast<float>(p.share[k])), whole)));
        }
        alignas(16) float a[4];
        _mm_store_ps(a, sum);
        o.x[i] = a[0], o.y[i] = a[1], o.z[i] = a[2];
    }
}
// A finger's three bones of its joints.
inline void FingerBones(int f, const Q* pose, float (*o)[12]) {
    const Rig& r = TheRig();
    float m[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    for (int d = 0; d < 3; ++d) {
        float t[12], at[3];
        Rows(pose[d], t);
        Turn(t, r.joint[f][d], at);
        for (int i = 0; i < 3; ++i)
            t[i * 4 + 3] = r.joint[f][d][i] - at[i];
        solid::Then(m, t, m);
        std::memcpy(o[d], m, sizeof(m));
    }
}

// ---- A finger closed onto that surface, joint by joint from the palm out, each as far as it goes till its skin touches ----
struct FingerSkin {
    static constexpr int kMost = 80;
    int count[3] = {};
    float x[3][kMost], y[3][kMost], z[3][kMost];  // each part's points: along, down and across the line it bends about, from its own joint
};
struct Fold {               // a skin's fingers ready to be bent
    const SkinPoint* of = nullptr;
    int palms = 0;          // the palm's own points: the table's first
    FingerSkin finger[5];
    int base[5], first[5], last[5];  // each finger's own points: its root's, and those past its knuckle, one after another in the table
    float bone[5][2][2];    // from its first joint to its second, from there to the last: along, down
    float across[5][3];     // ... and each joint's own place across that line
};
inline void MakeFold(const Skin& s, Fold& o) {
    const Rig& r = TheRig();
    o = Fold{};
    o.of = s.points;
    for (int f = 0; f < 5; ++f) {
        for (int k = 0; k < 3; ++k) {
            float v[3];
            Less(r.joint[f][k], r.joint[f][0], v);
            o.across[f][k] = Dot(v, r.bend[f]);
            if (k < 2) {
                Less(r.joint[f][k + 1], r.joint[f][k], v);
                o.bone[f][k][0] = Dot(v, r.along[f]), o.bone[f][k][1] = Dot(v, r.down[f]);
            }
        }
    }
    int count = s.count < kPointsMost ? s.count : kPointsMost;
    while (o.palms < count && s.points[o.palms].finger < 0)
        ++o.palms;
    int at = o.palms;
    for (int f = 0; f < 5; ++f) {
        o.base[f] = at;
        while (at < count && s.points[at].finger == f && s.points[at].part == 0)
            ++at;
        o.first[f] = at;
        while (at < count && s.points[at].finger == f)
            ++at;
        o.last[f] = at;
    }
    for (int i = 0; i < count; ++i) {
        const SkinPoint& p = s.points[i];
        // (Only the skin that goes with one bone: what folds at a joint is measured whole, after.)
        if (p.finger < 0 || p.part < 1 || p.part > 3 || p.share[0] < 200)
            continue;
        FingerSkin& f = o.finger[p.finger];
        const int k = p.part - 1;
        if (f.count[k] >= FingerSkin::kMost)
            continue;
        float v[3];
        Less(p.at, r.joint[p.finger][k], v);
        const int n = f.count[k]++;
        f.x[k][n] = Dot(v, r.along[p.finger]), f.y[k][n] = Dot(v, r.down[p.finger]), f.z[k][n] = Dot(v, r.bend[p.finger]) + o.across[p.finger][k];
    }
}
// How near its parts from `from` on come to the surface (as seen from its knuckle, along, down and across it), with these bends.
inline float Room(const Fold& o, int f, const Set& s, const float* degrees, int from) {
    float x = 0.0f, y = 0.0f, turn = 0.0f, room = FLT_MAX;
    const FingerSkin& skin = o.finger[f];
    for (int k = 0; k < 3; ++k) {
        turn += degrees[k] * kDeg;
        const float c = std::cos(turn), n = std::sin(turn);
        if (k >= from)
            room = std::fmin(room, NearestOf(skin.x[k], skin.y[k], skin.z[k], skin.count[k], s, c, n, x, y));
        if (k < 2) {
            const float* b = o.bone[f][k];
            const float bx = b[0] * c - b[1] * n, by = b[0] * n + b[1] * c;
            x += bx, y += by;
        }
    }
    return room;
}
inline void Columns(const float* a, const float* b, const float* c, const float* at, float* m) {
    for (int i = 0; i < 3; ++i)
        m[i * 4] = a[i], m[i * 4 + 1] = b[i], m[i * 4 + 2] = c[i], m[i * 4 + 3] = at[i];
}
// was: last frame's (none: null): where that still just touches it stays, to the bit; else it's looked for near there first.
// Returns how far it hangs loose, nothing near under it (0 to 1).
inline float CloseFinger(const Fold& o, int f, const Set& surface, float press, float* degrees, const float* was = nullptr) {
    const Rig& r = TheRig();
    const Q apart = About(r.palm, kApart[f - 1] + (kApartPressed[f - 1] - kApart[f - 1]) * press);
    float along[3], down[3], across[3], own[12];
    Turn(apart, r.along[f], along), Turn(apart, r.down[f], down), Turn(apart, r.bend[f], across);
    Columns(along, down, across, r.joint[f][0], own);
    Set s;
    SeenFrom(surface, own, s);
    const float least[3] = {kKnuckleLeast, kMiddleLeast, kLastLeast + (kLastLeastPressed - kLastLeast) * press}, give = -kSquash * press;
    const float arch[3] = {least[0], kArchMiddle[f - 1] + (kArchMiddlePressed[f - 1] - kArchMiddle[f - 1]) * press, kArchLast[f - 1] + (kArchLastPressed[f - 1] - kArchLast[f - 1]) * press};
    degrees[0] = least[0], degrees[1] = arch[1], degrees[2] = arch[2];
    float loose = 0.0f;
    for (int k = 0; k < 3; ++k) {
        // (From as far back as it bends on till this part or one past it touches, those in their arch: the knuckle is laid down till the finger's pad is on it, the others follow
        // what falls away under them. In it even there: it stays back.)
        float low = least[k], high = kLoose[f - 1][k] + kReach[k];
        int halves = 10;
        const auto room = [&](float d) {
            degrees[k] = d;
            return Room(o, f, s, degrees, k) >= give;
        };
        if (was && was[k] > low && was[k] < high) {
            if (room(was[k])) {
                if (!room(was[k] + kHair)) {
                    degrees[k] = was[k];
                    continue;
                }
                low = was[k];
                if (const float d = low + 1.6f; d < high && !room(d))
                    high = d, halves = 5;
            } else {
                high = was[k];
                if (const float d = high - 1.6f; d > low && room(d))
                    low = d, halves = 5;
            }
        }
        if (halves == 10) {
            if (high == kLoose[f - 1][k] + kReach[k] && room(high)) {
                // (Over an edge, nothing under it as far as it goes: it hangs loose; near something, it reaches for it. From the one into the other by how near.)
                const float share = Smooth(0.004f, 0.012f, Room(o, f, s, degrees, k) - give);
                degrees[k] = high - kReach[k] * share;
                if (k < 2)
                    loose = std::fmax(loose, share);
                continue;
            }
            if (low == least[k] && !room(low))
                continue;
        }
        for (int i = 0; i < halves; ++i) {
            const float mid = 0.5f * (low + high);
            degrees[k] = mid;
            (Room(o, f, s, degrees, k) >= give ? low : high) = mid;
        }
        degrees[k] = low;
    }
    return loose;
}
struct ThumbCloud {
    Moves moves;  // (the thumb's own three set each time, the rest of the hand where it is in the gloves' bind space)
    Cloud cloud;
    int ball = 0;  // its first part's points, up to here in the table
    ThumbCloud(const Skin& skin, const Fold& fold) : ball(fold.first[0]) {
        const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        for (int b = 0; b < handpose::kBones; ++b)
            moves.Put(b, still);
        while (ball < fold.last[0] && skin.points[ball].part < 2)
            ++ball;
    }
};
// The thumb's room with these angles, by all of its skin (what folds at its root and over its ball too: that's what a rolled thumb rests on): its ball gives a little.
inline void ThumbRoom(const Skin& skin, const Fold& fold, const Set& surface, const Laid& laid, float press, ThumbCloud& t, float& ball, float& rest) {
    const Rig& r = TheRig();
    Joints j;
    LaidJoints(laid, press, j);
    float bones[3][12];
    FingerBones(0, j.of[0], bones);
    for (int d = 0; d < 3; ++d)
        t.moves.Put(r.bone[0][d + 1], bones[d]);
    const int from = fold.first[0], to = fold.last[0];
    PoseSkin(skin, t.moves, from, to, t.cloud);
    ball = NearestOf(t.cloud.x + from, t.cloud.y + from, t.cloud.z + from, t.ball - from, surface);
    rest = NearestOf(t.cloud.x + t.ball, t.cloud.y + t.ball, t.cloud.z + t.ball, to - t.ball, surface);
}
// The thumb, swung out from the palm or back at its base till it touches.
inline float SwingThumb(const Skin& skin, const Fold& fold, const Set& surface, float press, const float* was = nullptr) {
    const float give = -kSquash * press;
    ThumbCloud scratch(skin, fold);
    Laid laid;
    const auto room = [&](float degrees) {
        laid.thumbOut = degrees;
        float ball, rest;
        ThumbRoom(skin, fold, surface, laid, press, scratch, ball, rest);
        return std::fmin(ball + std::fmax(kBall, -give), rest - give);
    };
    if (was && *was > kThumbOutLeast && *was < kThumbOutMost && room(*was) >= 0.0f && room(*was + kHair) < 0.0f)
        return *was;
    float low = kThumbOutLeast, high = kThumbOutMost;
    if (room(high) >= 0.0f)
        return high;
    if (room(low) < 0.0f)
        return low;
    for (int i = 0; i < 9; ++i) {
        const float mid = 0.5f * (low + high);
        (room(mid) >= 0.0f ? low : high) = mid;
    }
    return low;
}

// The thumb lies on the ball of it: its last two parts brought down to the surface at their own joints, as far as they go.
inline float PressThumb(const Skin& skin, const Fold& fold, const Set& surface, Laid laid, float press, const float* was = nullptr) {
    const float give = -kSquash * press;
    ThumbCloud scratch(skin, fold);
    const auto room = [&](float degrees) {
        laid.thumbDown = degrees;
        float ball, rest;
        ThumbRoom(skin, fold, surface, laid, press, scratch, ball, rest);
        return rest;
    };
    if (was && *was > 0.0f && *was < kThumbDownMost && room(*was) >= give && room(*was + kHair) < give)
        return *was;
    float low = 0.0f, high = kThumbDownMost;
    if (room(high) >= give)
        return high;
    if (room(low) < give)
        return low;
    for (int i = 0; i < 8; ++i) {
        const float mid = 0.5f * (low + high);
        (room(mid) >= give ? low : high) = mid;
    }
    return low;
}

// ---- A finger giving way to what it's pushed at ----
struct Give {
    float bend[3] = {};  // degrees past its pose, at each joint towards the palm
    float side = 0.0f;   // ... and towards the thumb at the knuckle; the thumb's own: out in front of the palm
    bool None() const {
        return side == 0.0f && bend[0] == 0.0f && bend[1] == 0.0f && bend[2] == 0.0f;
    }
};
enum Way : uint8_t { kStays, kBack, kCurl, kThumbward, kAway, kWays };
inline void Given(const Q* pose, int f, const Give& g, Q* o) {  // (a finger's three joints)
    const Rig& r = TheRig();
    for (int d = 0; d < 3; ++d)
        o[d] = g.bend[d] != 0.0f ? Unit(pose[d] * About(r.bend[f], g.bend[d])) : pose[d];
    if (g.side != 0.0f)
        o[0] = Unit(About(f > 0 ? r.palm : r.thumbOut, g.side) * o[0]);
}
inline float BendAt(const Q& q, const float* line) {
    float a = 2.0f * std::atan2(q.x * line[0] + q.y * line[1] + q.z * line[2], q.w) / kDeg;
    return a > 180.0f ? a - 360.0f : a < -180.0f ? a + 360.0f : a;
}
// All the way in a direction, from a pose; open: how much of a fist it isn't (a fist's fingers aren't opened, nor bent back).
inline Give AllTheWay(const Q* pose, int f, int way, float open) {
    const Rig& r = TheRig();
    Give g;
    if (f == 0) {
        if (way == kBack)
            g.side = kThumbBack * open;
        else if (way == kCurl)
            g.side = kThumbOn;
        else if (way == kAway)
            for (int d = 0; d < 3; ++d)
                g.bend[d] = std::fmax(kThumbBends[d] - BendAt(pose[d], r.bend[0]), 0.0f);
        return g;
    }
    const float least[3] = {kKnuckleLeast, kMiddleLeast, kLastLeastPressed};
    for (int d = 0; d < 3; ++d) {
        const float at = BendAt(pose[d], r.bend[f]);
        if (way == kBack)
            g.bend[d] = std::fmin(least[d] - at, 0.0f) * open;
        else if (way == kCurl)
            g.bend[d] = std::fmax(kCurls[d] - at, 0.0f);
    }
    if (way == kThumbward || way == kAway)
        g.side = (way == kThumbward ? kSideways : -kSideways) * open;
    return g;
}
// (A finger's skin against the surface, both in the gloves' bind space. moves, cloud: a scratch with the palm's own in it.)
inline float RoomOf(const Skin& skin, const Fold& fold, int f, const Q* pose, const Set& s, Moves& moves, Cloud& cloud) {
    const Rig& r = TheRig();
    float bones[3][12];
    FingerBones(f, pose, bones);
    for (int d = 0; d < 3; ++d)
        moves.Put(r.bone[f][d + 1], bones[d]);
    PoseSkin(skin, moves, fold.first[f], fold.last[f], cloud);
    return NearestOf(cloud.x + fold.first[f], cloud.y + fold.first[f], cloud.z + fold.first[f], fold.last[f] - fold.first[f], s);
}
// The least a finger must give to be out of it (no more in than kGiveEnds past give): the way it gave before unless another is far less.
inline Give GiveWay(const Skin& skin, const Fold& fold, int f, const Q* pose, float open, const Set& s, float give, uint8_t& way, float& share, bool lookRound, Moves& moves, Cloud& cloud) {
    if (RoomOf(skin, fold, f, pose, s, moves, cloud) >= -(give + (way == kStays ? kGiveStarts : kGiveEnds))) {
        way = kStays, share = 0.0f;
        return {};
    }
    const Rig& r = TheRig();
    static constexpr float kShares[5] = {0.08f, 0.22f, 0.45f, 0.72f, 1.0f};
    Give best;
    float bestCost = FLT_MAX;
    uint8_t bestWay = kStays;
    float bestShare = 1.0f;
    const uint8_t before = way;
    float tip0[3];
    const auto tipOf = [&](const Q* q, float* o) {
        float a[3];
        Less(r.joint[f][3], r.joint[f][2], a);
        Turn(q[2], a, a);
        for (int d = 1; d >= 0; --d) {
            float b[3];
            Less(r.joint[f][d + 1], r.joint[f][d], b);
            Add(a, b, 1.0f, a);
            Turn(q[d], a, a);
        }
        std::memcpy(o, a, 3 * sizeof(float));
    };
    tipOf(pose, tip0);
    for (int n = 0; n < kWays; ++n) {
        const int w = n == 0 ? before : n;  // (what it does already first)
        if (w == kStays || (n > 0 && w == before))
            continue;
        if (n > 0 && bestWay == before && before != kStays && !lookRound)
            break;
        const Give all = AllTheWay(pose, f, w, open);
        if (all.None())
            continue;
        const auto at = [&](float k) {
            Give g = all;
            for (float& b : g.bend)
                b *= k;
            g.side *= k;
            return g;
        };
        Q q[3];
        const auto room = [&](float k) {
            Given(pose, f, at(k), q);
            return RoomOf(skin, fold, f, q, s, moves, cloud);
        };
        float low = 0.0f, high = -1.0f;
        // (As much as the last time while that's enough and hardly less isn't.)
        const bool same = w == before && share > kShareHair && share < 1.0f && room(share) >= -(give + kGiveEnds) && room(share - kShareHair) < -(give + kGiveEnds);
        if (same)
            high = share;
        for (const float k : kShares) {
            if (same)
                break;
            if (room(k) >= -(give + kGiveEnds)) {
                high = k;
                break;
            }
            low = k;
        }
        if (high < 0.0f)
            continue;  // (not out of it that way: the hand's held out instead)
        for (int i = 0; i < 5 && !same; ++i) {
            const float mid = 0.5f * (low + high);
            (room(mid) >= -(give + kGiveEnds) ? high : low) = mid;
        }
        Given(pose, f, at(high), q);
        float tip[3];
        tipOf(q, tip);
        const float cost = solid::Apart(tip, tip0) * (w == before ? 0.55f : 1.0f) * (w == kThumbward || w == kAway ? 1.3f : 1.0f);
        if (cost < bestCost)
            bestCost = cost, best = at(high), bestWay = static_cast<uint8_t>(w), bestShare = high;
    }
    way = bestWay, share = bestShare;
    return best;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The rays: a few places under the laid hand looked at in turn, each one's last answer kept.

enum Place_ : uint8_t {
    kPalmAt,                    // under the palm's middle
    kHeelAt,                    // ... its heel
    kTipAt,                     // under each fingertip, the thumb's first
    kMidAt = kTipAt + 5,        // under the four fingers' middles
    kSideAt = kMidAt + 4,       // back under an edge at the side below it: two
    kRoundAt = kSideAt + 2,     // along the face from the palm's middle, just over it: ahead, to the thumb's side, back, to the little finger's: a step's side, a wall
    kTopAt = kRoundAt + 4,      // down behind each of those: how high it is
    kProbeAt = kTopAt + 4,      // out of the palm, no face known yet
    kWayAt,                     // along each finger as it is, from its knuckle past its tip: down either side of it, two each (a post thinner than it is met too)
    kGoingAt = kWayAt + 10,     // the way the hand goes, from each fingertip (a finger brought sideways to an edge)
    kPullAt = kGoingAt + 5,     // from the drawn palm to the real one: is the way free (palmslide.h; this one and the next two with it alone)
    kEdgeAt,                    // back under the face from ahead of the palm: its edge there
    kBackAt,                    // in where the back of the real hand is turned to: the face a hand deep in something means
    kSoonAt,                    // the way he goes, from the real palm and from the drawn one: what they come to
    kAcrossAt = kSoonAt + 2,    // past an edge just found, along the face: does it go on across a gap no hand goes into
    kRoomAt,                    // from the drawn palm to either side of the real one, to its fingers and to its heel: is there room for a hand
    kStillAt = kRoomAt + 4,     // a face met a while ago (the other wall of a corner, a crevice's side): is it there still
    kThinAt,                    // by a place met on what may be a ladder's bar, to either side of it, and across behind it: is it thin (palmbar.h)
    kPlaces = kThinAt + palmbar::kAsks,
    kFloorAt,                   // (no ray of its own: the floor he's on, as the solid world has it)
    kSeenAt,                    // (... the solid world's rays)
    kRideAt                     // (... the face the palm slides on: palmslide.h)
};
inline constexpr uint32_t kRayFlags = 0xB5;  // the solid world's: the detail meshes; not water, bodies, characters nor triggers
inline constexpr uint8_t kFirstTag = 64;  // the solid world's own tags are below it (solid.h's Tag)
struct Spot {
    enum : uint8_t { kUnknown, kMet, kNothing } state = kUnknown;
    float foot[3] = {};                    // where on the palm's face it was asked for (the world)
    float out[3] = {};                     // the way of the finger it was asked for (the world; the side's and the tips')
    float point[3] = {}, normal[3] = {};   // what it met
    float speed = 0.0f, lately = 0.0f;     // ... going so fast along its own normal (a car, a door); the last two answers' alone
    bool ended = false;                    // the last ray met nothing there, or something lower: only the next, a little aside, says that the face ends (Answer)
    uint8_t aside = 0;
    ground::What what = ground::kUnknown;
    uint32_t entity = 0;
    int material = -1;
    bool sure = true;                      // (Past's)
    unsigned long long at = 0;             // cast (ms)
    int since = 1000;                      // frames since it was last asked
    float askedFoot[3] = {}, askedOut[3] = {};
    float base[3] = {}, askedBase[3] = {}; // the palm's face then (its normal)
};

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// One hand.

struct HandIn {
    bool open = false;                    // free, its own, and the solid world lets hands be held (no scene, no seat)
    bool moving = false;                  // the soldier walks or is turned: nothing holds then but the floor he's on
    float glove[12] = {};                 // the gloves' bind space (the left's; a right hand's with its mirror) -> the world less origin
    const float (*bones)[12] = nullptr;   // its fingers as posed (the left's layout)
    float velocity[3] = {};               // the world's (m/s)
    bool haveShoulder = false;
    float shoulder[3] = {};               // the world less origin
    float lift = 0.0f;                    // how far up the solid world has it on the floor he's on (metres)
    float plain[3] = {};                  // ... and what that would move it by past that (the world)
    bool haveFloor = false;               // that floor under it: its way up, its place
    float floorUp[3] = {}, floorAt[3] = {};
    const Skin* skin = nullptr;
    solid::Ray seen[2];                   // its rays there: from the shoulder through the palm, and where it's going (less origin)
    solid::Ray keep;                      // ... and straight at the face that holds it (with slides alone)
    bool slides = false;                  // it slides along what it touches (palmslide.h, weapon.txt "handslide"): Slide's, before Step
    palmslide::Out ride;                  // ... where, this frame
    float palm[3] = {}, slid[3] = {};     // ... the real palm's middle, and how far Slide took the hand from there (less origin)
    float deepMost = kDeepMost;
    const loosethings::Known* loose = nullptr;  // small things the game moves by the hands (loosethings.h, weapon.txt "loosegrab 1"): no palm is laid on them
    bool thumbLies = false;               // the thumb laid with the hand whatever it touches: open as its middle, ring and little fingers are (thumbstill.h)
    float dt = 0.0f;
    unsigned long long now = 0;           // ms
    int origin[3] = {};
};
struct HandOut {
    bool set = false;                     // draw it so (the lift in it); false: as the solid world alone has it
    float glove[12] = {};
    float bones[handpose::kBones][12] = {};
    bool landed = false;                  // it came to lie on something this frame
    float landSpeed = 0.0f;
};
// Where its rays met something, for a while (the world): more places of the palm's face than each ray's own last one.
struct Past {
    static constexpr int kMost = 96;
    float p[kMost][3], n[kMost][3];
    unsigned long long at[kMost] = {};     // (0: none)
    bool moves[kMost] = {};                // (of a car, a door)
    int material[kMost] = {};
    bool sure[kMost] = {};                 // (palmslide.h: no end of the palm's face met from inside what may well stand on past it)
    bool down[kMost] = {}, across[kMost] = {};  // (not sure yet: the face does end there, by a ray down past it; it was looked across)
    bool only[kMost] = {};                 // (... met by its own rays alone: the fingers find their places by theirs)
    int next = 0;
    bool keeps = false;                    // (... and of a face known by a place or two alone those aren't given up for others)
    // (... to palmslide.h, that looks at it again every so often.)
    bool Lately(int i, unsigned long long now) const { return at[i] && now <= at[i] + (moves[i] ? 1000 : kPastLong); }
    bool Known(int i, unsigned long long now) const { return at[i] && now <= at[i] + (moves[i] ? kPastMoves : kPastMost); }
};
struct Hand {
    bool slides = false;        // palmslide.h's
    palmbar::Known bars;        // a ladder's bars, a tripod's and a chair's legs near it, where its rays met them; and what it makes of them
    palmbar::State bar;
    Spot spot[kPlaces];
    Past past;
    unsigned long long seenAt[3] = {};    // the solid world's own rays: the last answer of each that's in that
    unsigned long long nowWas = 0, stalled = 0, stalledAt = 0;  // (the frame before's time; the last long frame: how long, and from when)
    unsigned turn = 0;  // Rays' own count
    int looks = 0;      // the one of past looked at again
    unsigned long long looseAt = 0;       // nothing under a palm that isn't laid, since when
    unsigned long long endAt[2][5] = {};  // under a finger's middle, its tip: nothing there and no side of it met, since when
    // The face it's at.
    bool have = false;
    float n[3] = {}, p[3] = {};           // its own normal and a point of it by the palm (the world)
    ground::What what = ground::kUnknown;
    int material = -1;
    float hold = 0.0f;
    bool latched = false;                 // let go of too deep: not again till it's been out
    bool inWall = false;                  // ... of a wall, a door, a panel (no top), by this face of it (the world): how long that hasn't stood before the hand
    float inN[3] = {}, inP[3] = {}, inOff = 0.0f, outFor = 0.0f;  // (outFor: just out again before it, so long still)
    // What's drawn of its own, against the real hand (lifted onto the floor): how far and which way the glove went, each joint's turn.
    bool drawn = false;
    float moved[3] = {};
    float at[3] = {};                     // ... where the palm's middle was drawn (the world)
    Q turned;
    Joints joints;                        // ... each joint's, put before the real one's
    // What's left of an ease from another face.
    float easeLeft = 0.0f, easeMoved[3] = {};
    Q easeTurned;
    Laid laid;
    bool haveLaid = false;
    int rests = 0;                        // ... the joints that lie where they lie (a bit each)
    Laid closed;                          // ... as last found, before the ease
    float low = 0.0f;                     // how far the palm is let down onto something uneven
    bool haveSkin = false;                // its skin as last posed, and by which bones
    float skinBones[handpose::kBones][12] = {};
    Cloud skin;
    Joints shown;                         // each joint as drawn
    Give give[5];                         // each finger's giving way
    uint8_t way[5] = {};
    float share[5] = {};                  // ... how much of all it can (0: it wasn't asked to)
    unsigned frame = 0;
    // The skin's stick.
    bool stuck = false;
    float stuckAt[3] = {}, stuckWay[3] = {};
    float slope = 0.0f;                   // before a step that stands on the face, for a hand that slides: so steep (1: as wide as it's high)
    float aside[3] = {};                  // how far along the face it's held off another wall, as last drawn
    bool looked = false;
    float lookedFrom[12] = {};             // the hand its rays last began from, and from where that's counted
    double lookedOrigin[3] = {};
    float realWas[3] = {};
    bool haveWas = false;
    float glove[12] = {};                 // the real glove as this frame took it: its rays go by it
    float downWas = 0.0f;                 // how fast it was coming (m/s)
    bool on = false;                      // it lies on something
    float offFor = 1.0f;                  // seconds since it last did
    bool clear = true;                    // it has been well off since
    float wrist = 1.0f;                   // the share of the turn the arm allows
    // Where it is on what it touches (palmslide.h), and the palm's own plane there, over an edge neither of its faces.
    palmslide::State slide;
    float pal[3] = {}, seat[3] = {};      // (the world)
    bool rode = false;
    float facing = -1.0f;                 // how much the hand was turned to it, with the real one in it (else less than none)
    // For the log and the tests.
    float height = 0.0f, tilt = 0.0f, flat = 0.0f, press = 0.0f, pushedBy = 0.0f;
    bool gives = false;                   // a finger gives way
    float lay = 0.0f;                     // how much of it is to be laid flat (its fingers open, its palm not too far off facing the face)
    const char* why = "";
    Fold fold;
};

inline void Forget(Hand& h) {
    if (!h.have && !h.drawn && !h.haveWas)
        return;
    const Fold fold = h.fold;
    h = Hand{};
    h.fold = fold;
}

// An answer from before a frame that took far longer than one is as old as it was when that began, and a frame more.
inline unsigned long long Renewed(const Hand& h, unsigned long long at) {
    return at && h.stalled && at <= h.stalledAt ? at + h.stalled - kFrameMost : at;
}
inline void Remember(Past& past, const float* from, const float* way, const ground::SweepHit& hit, bool met, unsigned long long at, bool sure = true, bool only = false) {
    // (What the ray went through isn't there any more.)
    const float whole = Length(way);
    float to = whole;
    if (met) {
        float d[3];
        Less(hit.point, from, d);
        to = Length(d);
    }
    int same = -1;
    for (int i = 0; i < Past::kMost && whole > 1e-4f; ++i) {
        if (!past.at[i])
            continue;
        float d[3];
        Less(past.p[i], from, d);
        const float along = Dot(d, way) / whole;
        if (along > 0.005f && along < to - 0.008f && Dot(d, d) - along * along < 0.002f * 0.002f && Dot(past.n[i], way) < -0.2f * whole)
            past.at[i] = 0;
        else if (met && Dot(past.n[i], hit.normal) > 0.999f) {
            float o[3];
            Less(hit.point, past.p[i], o);
            if (Dot(o, o) < 0.007f * 0.007f && std::fabs(Dot(o, hit.normal)) < 0.0005f)
                same = i;
            if (sure && Dot(o, o) < 0.30f * 0.30f && std::fabs(Dot(o, hit.normal)) < 0.0015f)
                past.sure[i] = true;  // (the same face, met from outside now)
        }
    }
    if (!met)
        return;
    if (same >= 0) {  // (so near one that's known on the same face: that one again)
        past.at[same] = at, past.sure[same] = past.sure[same] || sure, past.only[same] = past.only[same] && only;
        return;
    }
    // (Not over the only one there is of a face that's known still: the other wall of a corner has a point or two, the one the hand's on dozens.)
    for (int turn = 0; turn < 6 && past.keeps && past.at[past.next]; ++turn) {
        const int i = past.next;
        int more = 0;
        for (int k = 0; k < Past::kMost && more < 3; ++k) {
            float o[3];
            Less(past.p[k], past.p[i], o);
            more += k != i && past.at[k] && Dot(past.n[k], past.n[i]) > 0.999f && std::fabs(Dot(o, past.n[i])) < 0.0015f && Dot(o, o) < 0.30f * 0.30f;
        }
        if (more >= 3 || at > past.at[i] + kPastLong || past.moves[i])
            break;
        past.next = (past.next + 1) % Past::kMost;
    }
    // (A car, a door: known a short while, and only as long as it stands still.)
    past.moves[past.next] = hit.what == ground::kMoving, past.material[past.next] = hit.material, past.sure[past.next] = sure, past.only[past.next] = only;
    const int i = past.next;
    past.next = (past.next + 1) % Past::kMost;
    std::memcpy(past.p[i], hit.point, sizeof(past.p[i])), std::memcpy(past.n[i], hit.normal, sizeof(past.n[i]));
    Unit(past.n[i]);
    past.at[i] = at;
    past.down[i] = past.across[i] = false;
    for (int k = 0; k < Past::kMost && !past.across[i]; ++k) {  // (looked across from that face already)
        float o[3];
        Less(past.p[k], past.p[i], o);
        past.across[i] = k != i && past.at[k] && past.across[k] && Dot(past.n[k], past.n[i]) > 0.999f && std::fabs(Dot(o, past.n[i])) < 0.0015f && Dot(o, o) < 0.15f * 0.15f;
    }
}

// Whether a face was met from out in the open: by a ray from before the palm's own face, or it's that face.
inline bool Outside(const Hand& h, const float* from, const float* normal) {
    const palmslide::State& s = h.slide;
    if (!s.have || Dot(normal, s.n) > palmslide::kEven)
        return true;
    float d[3];
    for (int i = 0; i < 3; ++i)
        d[i] = static_cast<float>(static_cast<double>(from[i]) - s.at[i]);
    return Dot(d, s.n) > -0.002f;
}
// A ray went down just past where the palm's face is said to end: nothing there, or something lower, and it does; the face itself, and it doesn't.
inline void Edged(Hand& h, const float* foot, const float* base, bool met, const ground::SweepHit& hit) {
    bool ends = !met;
    if (met) {
        float d[3];
        Less(hit.point, foot, d);
        ends = Dot(d, base) < -kLower;
    }
    for (int i = 0; i < Past::kMost; ++i) {
        if (!h.past.at[i] || h.past.sure[i])
            continue;
        float d[3];
        Less(foot, h.past.p[i], d);
        if (Dot(d, d) > 0.50f * 0.50f || std::fabs(Dot(d, h.past.n[i]) - 0.02f) > 0.02f + kSideUnder)
            continue;
        if (ends)
            h.past.down[i] = true, h.past.sure[i] = h.past.across[i];
        else
            h.past.at[i] = 0;
    }
}
// Something it's at has just turned out to be a bar: no face to lie on nor to be held at by.
inline void ThinNow(Hand& h) {
    if (!h.bars.news)
        return;
    h.bars.news = false;
    for (int i = 0; i < Past::kMost; ++i)
        if (h.past.at[i] && palmbar::Thin(h.bars, h.past.p[i], h.past.n[i], h.past.material[i]))
            h.past.at[i] = 0;
    for (Spot& s : h.spot)
        if (s.state == Spot::kMet && palmbar::Thin(h.bars, s.point, s.normal, s.material))
            s.state = Spot::kUnknown;
}
// A ray's answer back (the world as cast). True where it was one of these places'.
inline bool Answer(Hand& h, int side, const ground::Segment& asked, const ground::SweepHit& hit, bool lost, unsigned long long at) {
    const int k = static_cast<int>(asked.tag) - kFirstTag - side * kPlaces;
    if (k < 0 || k >= kPlaces)
        return false;
    if (lost)
        return true;
    Spot& s = h.spot[k];
    const float way[3] = {asked.to[0] - asked.from[0], asked.to[1] - asked.from[1], asked.to[2] - asked.from[2]};
    const bool met = hit.hit && Fine(hit.point, 3) && solid::Stops(hit.what, hit.normal, way);
    const bool wasMet = s.state == Spot::kMet;
    at = Renewed(h, at);
    if (h.slides) {
        palmbar::Remember(h.bars, asked.from, way, met && palmbar::Is(hit.material), hit.point, hit.normal, hit.what == ground::kMoving, at, met);
        ThinNow(h);
        if (k >= kThinAt)
            return true;
        if (met && palmbar::Thin(h.bars, hit.point, hit.normal, hit.material)) {  // (nothing to lay a palm on, nor to hold it back by its middle alone: palmbar.h's own)
            if (k == kPullAt)
                palmslide::Pulled(h.slide, asked.from, asked.to, false, hit.point, at);
            return true;
        }
    }
    const bool sure = !met || Outside(h, asked.from, hit.normal);
    Remember(h.past, asked.from, way, hit, met, at, sure, k >= kPullAt);
    if (const float down = -Dot(way, h.slide.n), whole = Length(way); k == kEdgeAt && down > 0.8f * whole) {
        // (Is there nothing past that edge? Then it's one.)
        float foot[3], n[3] = {-way[0] / whole, -way[1] / whole, -way[2] / whole};
        Add(asked.from, way, kPastUp / (kPastUp + kPastDown), foot);
        Edged(h, foot, n, met, hit);
        return true;
    }
    if (k == kAcrossAt) {
        for (int i = 0; i < Past::kMost; ++i) {
            float d[3];
            Less(asked.from, h.past.p[i], d);
            if (h.past.at[i] && Dot(d, d) < 0.50f * 0.50f && std::fabs(Dot(d, h.past.n[i]) - 0.004f) < 0.004f)
                h.past.across[i] = true, h.past.sure[i] = h.past.sure[i] || h.past.down[i];
        }
        return true;
    }
    if (k >= kRoomAt && k < kRoomAt + 4)
        palmslide::PulledSide(h.slide, k - kRoomAt, asked.from, asked.to, met, hit.point, at);
    if (k == kPullAt)
        palmslide::Pulled(h.slide, asked.from, asked.to, met, hit.point, at);
    if (k < kSideAt) {
        // (Under the hand: nothing there, or something lower: that a face ends, two in a row say, the second a little aside: a gap between two things is no end.)
        bool ends = !met;
        if (met) {
            float d[3];
            Less(hit.point, s.askedFoot, d);
            ends = Dot(d, s.askedBase) < -kLower && Dot(hit.normal, s.askedBase) > 0.94f;  // (tilted: something round going on)
        }
        const bool first = ends && !s.ended;
        s.aside += ends && s.ended;
        s.ended = ends;
        if (first)
            return true;
        if (ends)
            Edged(h, s.askedFoot, s.askedBase, met, hit);
    }
    if (met && hit.what == ground::kMoving && wasMet && s.entity == hit.entity && at > s.at && Dot(hit.normal, s.normal) > 0.9f) {
        // (How fast its face goes along itself: how far apart the two points are across the mean of the two faces, which something round keeps level with itself. Where the hand
        // slid, two in a row must say the same: a step it went over says it once. The same thing's other faces that way go with it.)
        float d[3], n[3];
        Less(hit.point, s.point, d);
        Add(s.normal, hit.normal, 1.0f, n);
        Unit(n);
        const float up = Dot(d, n), v = up / (static_cast<float>(at - s.at) / 1000.0f);
        if (Dot(d, d) - up * up < kHere * kHere || std::fabs(v - s.lately) < 0.03f + 0.35f * std::fabs(s.lately)) {
            s.speed = s.speed + (v - s.speed) * 0.6f;
            for (Spot& o : h.spot)
                if (&o != &s && o.state == Spot::kMet && o.what == ground::kMoving && o.entity == hit.entity && Dot(o.normal, s.normal) > 0.97f)
                    o.speed = s.speed;
        }
        s.lately = v;
        if (std::fabs(s.speed) > 0.02f)
            for (int i = 0; i < Past::kMost; ++i)
                if (h.past.moves[i])
                    h.past.at[i] = 0;
    } else if (!met || hit.what != ground::kMoving || !wasMet) {
        s.speed = s.lately = 0.0f;
        for (const Spot& o : h.spot)
            if (met && hit.what == ground::kMoving && &o != &s && o.state == Spot::kMet && o.what == ground::kMoving && o.entity == hit.entity && Dot(o.normal, hit.normal) > 0.97f)
                s.speed = o.speed;
    }
    s.state = met ? Spot::kMet : Spot::kNothing;
    std::memcpy(s.foot, s.askedFoot, sizeof(s.foot));
    std::memcpy(s.out, s.askedOut, sizeof(s.out));
    std::memcpy(s.base, s.askedBase, sizeof(s.base));
    if (met) {
        std::memcpy(s.point, hit.point, sizeof(s.point));
        std::memcpy(s.normal, hit.normal, sizeof(s.normal));
        Unit(s.normal);
        s.what = hit.what, s.entity = hit.entity, s.material = hit.material, s.sure = sure;
    }
    s.at = at;
    return true;
}
inline bool Fresh(const Spot& s, unsigned long long now) {
    return s.state != Spot::kUnknown && now <= s.at + static_cast<unsigned long long>(kAnswerMost * 1000.0f);
}

namespace detail {

// A face as this frame takes it: less the origin, carried on where it moves.
struct Face {
    float n[3], p[3];
    ground::What what;
    int material;
    float speed;
};
inline bool FaceOf(const Spot& s, const HandIn& in, Face& f) {
    if (s.state != Spot::kMet || !Fresh(s, in.now) || std::fabs(s.speed) > kMovingMost)
        return false;
    std::memcpy(f.n, s.normal, sizeof(f.n));
    const float age = Within(static_cast<float>(in.now - s.at) / 1000.0f, 0.0f, 0.12f);
    for (int i = 0; i < 3; ++i)
        f.p[i] = s.point[i] - static_cast<float>(in.origin[i]) + s.normal[i] * s.speed * age;
    f.what = s.what, f.material = s.material, f.speed = s.speed;
    return true;
}
// Whether the palm's face (its way out n0, a point p0) goes on past where another (n, p) is said to end it: it was met there, on the side that would be nothing. Two
// things standing side by side, the end of the one met from inside the other; a gap between them.
inline bool GoesOn(const Hand& h, const HandIn& in, const Face* faces, int count, const float* n0, const float* p0, const float* n, const float* p) {
    const auto there = [&](const float* q, const float* m) {
        float a[3], b[3];
        Less(q, p0, a), Less(q, p, b);
        return Dot(b, n) > 0.004f && Dot(m, n0) > 0.94f && std::fabs(Dot(a, n0)) < 0.004f && Dot(a, a) < 0.30f * 0.30f;
    };
    for (int i = 0; i < count; ++i)
        if (there(faces[i].p, faces[i].n))
            return true;
    for (int i = 0; i < Past::kMost; ++i) {
        if (!h.past.Known(i, in.now))
            continue;
        float q[3];
        for (int k = 0; k < 3; ++k)
            q[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]);
        if (there(q, h.past.n[i]))
            return true;
    }
    return false;
}
inline float Settled(float h) {  // the palm's drawn distance for a real one: on the face from kSettle on, the real one's own past kSettleFrom
    if (h <= kSettle)
        return 0.0f;
    if (h >= kSettleFrom)
        return h;
    const float t = (h - kSettle) / (kSettleFrom - kSettle);
    return kSettleFrom * t * t * (2.2f - 1.2f * t);
}
inline float Rate(float dt) {  // (a frame's share of 1/72 s: the steps' limits)
    return Within(dt * 72.0f, 0.0f, 4.0f);
}
inline Q Limited(const Q& from, const Q& to, float degrees) {
    const Q d = to * Back(from);
    const float a = Degrees(d);
    return a <= degrees ? to : Unit(Share(d, degrees / a) * from);
}
// How far the shoulder would be brought along by a glove there (metres): the wrist within its range (armik.h's: palm and back of the hand 65 to 70 degrees,
// the thumb's way 25, the little finger's 40), the forearm and the upper arm their own lengths.
inline float Brought(const float* glove, const float* shoulder) {
    static constexpr armik::Params kArm{};
    float w[3], d[3], own[3];
    Place(glove, armik::kWrist, w);
    Less(w, shoulder, d);
    const float dist = Unit(d);
    TurnBack(glove, d, own);
    float f0[3], ax[3] = {armik::kAcross[0], armik::kAcross[1], armik::kAcross[2]}, pa[3] = {armik::kPalm[0], armik::kPalm[1], armik::kPalm[2]};
    Less(armik::kWrist, armik::kElbow, f0);
    Unit(f0);
    Add(ax, f0, -Dot(ax, f0), ax);
    Unit(ax);
    Add(pa, f0, -Dot(pa, f0), pa);
    Add(pa, ax, -Dot(pa, ax), pa);
    Unit(pa);
    const float fl = -Dot(own, pa), ul = -Dot(own, ax), side = std::sqrt(fl * fl + ul * ul), bend = std::atan2(side, Dot(own, f0)) / kDeg;
    float most = kArm.flex;
    if (side > 1e-5f) {
        const float x = fl / side / (fl >= 0.0f ? kArm.flex : kArm.ext), y = ul / side / (ul >= 0.0f ? kArm.ulnar : kArm.radial);
        most = 1.0f / std::sqrt(x * x + y * y);
    }
    // (The forearm bent as far as that towards the shoulder: the elbow's way from it past the upper arm's length.)
    const float left = std::fmax(bend - most, 0.0f) * kDeg;
    const float elbow = std::sqrt(std::fmax(armik::kFore * armik::kFore + dist * dist - 2.0f * armik::kFore * dist * std::cos(left), 0.0f));
    return std::fmax(elbow - armik::kUpper, 0.0f);
}

}  // namespace detail

// How far a point is off a finger's own line, knuckle to tip.
inline float OffFinger(const float (*bones)[12], const float* glove, int f, const float* p) {
    const Rig& r = TheRig();
    float at[4][3], least = FLT_MAX;
    for (int d = 0; d < 4; ++d) {
        float q[3];
        std::memcpy(q, r.joint[f][d], sizeof(q));
        if (d > 0)
            Place(bones[r.bone[f][d]], q, q);
        Place(glove, q, at[d]);
    }
    for (int d = 0; d < 3; ++d) {
        float way[3], to[3], q[3];
        Less(at[d + 1], at[d], way), Less(p, at[d], to);
        Add(at[d], way, Within(Dot(to, way) / std::fmax(Dot(way, way), 1e-9f), 0.0f, 1.0f), q);
        least = std::fmin(least, solid::Apart(q, p));
    }
    return least;
}

// The way the fingers point, by the glove.
inline void FingersOf(const HandIn& in, float* o) {
    const Rig& rig = TheRig();
    Less(rig.joint[2][3], rig.joint[2][0], o);
    Turn(in.glove, o, o);
    Unit(o);
}

// One of the solid world's rays met what's known to be a bar.
inline bool AtBar(const Hand& h, const HandIn& in, const solid::Ray& r) {
    const float at[3] = {r.point[0] + static_cast<float>(in.origin[0]), r.point[1] + static_cast<float>(in.origin[1]), r.point[2] + static_cast<float>(in.origin[2])};
    return palmbar::Thin(h.bars, at, r.normal, r.material);
}
// Where the palm is on what it touches (palmslide.h), before Step: the hand is given to that as slid there, no deeper in than it presses, its body's own way in its speed.
inline void Slide(Hand& h, HandIn& in) {
    in.ride = palmslide::Out{};
    if (!in.slides)
        return;
    if (!in.skin || !in.open || !Fine(in.glove, 12) || !(std::fabs(in.lift) < 10.0f)) {
        palmslide::Forget(h.slide);
        in.slides = false;
        return;
    }
    palmslide::Point points[palmslide::kPointsMost];
    int n = 0;
    const auto add = [&](const float* normal, const float* p, ground::What what, int material, float age, bool sure = true) {
        if (n >= palmslide::kPointsMost)
            return;
        palmslide::Point& o = points[n++];
        std::memcpy(o.n, normal, sizeof(o.n)), std::memcpy(o.p, p, sizeof(o.p));
        o.what = static_cast<uint8_t>(what), o.material = material, o.age = age, o.sure = sure;
    };
    palmslide::In q;
    float down[3];
    if (Fine(in.plain, 3))
        for (int i = 0; i < 3; ++i)
            in.glove[i * 4 + 3] += in.plain[i];  // (beside the gun it goes with that: from there on its own way)
    Place(in.glove, in.skin->centre, q.palm);
    q.palm[1] += in.lift;
    Turn(in.glove, in.skin->down, down);
    for (int i = 0; i < 3; ++i)
        q.facing[i] = -down[i], q.origin[i] = in.origin[i];
    {
        const solid::Ray* const own[3] = {&in.seen[0], &in.seen[1], &in.keep};
        for (int k = 0; k < 3; ++k) {
            const solid::Ray& r = *own[k];
            if (!r.have || !r.hit || !Fine(r.point, 3) || !Fine(r.normal, 3) || !Fine(r.from, 3))
                continue;
            if (palmbar::Is(r.material)) {
                float from[3], way[3], at[3];
                for (int i = 0; i < 3; ++i)
                    from[i] = r.from[i] + static_cast<float>(in.origin[i]), at[i] = r.point[i] + static_cast<float>(in.origin[i]), way[i] = at[i] - from[i];
                if (r.at != h.seenAt[k])
                    palmbar::Remember(h.bars, from, way, true, at, r.normal, r.what == ground::kMoving, r.at), ThinNow(h);
                if (palmbar::Thin(h.bars, at, r.normal, r.material)) {
                    h.seenAt[k] = r.at;
                    continue;
                }
            }
            add(r.normal, r.point, r.what, r.material, 0.0f);
            if (r.at == h.seenAt[k])
                continue;
            h.seenAt[k] = r.at;  // (kept a while, as his own rays' are: he walks on, and the next goes past it)
            ground::SweepHit hit;
            float from[3], way[3];
            for (int i = 0; i < 3; ++i)
                from[i] = r.from[i] + static_cast<float>(in.origin[i]), hit.point[i] = r.point[i] + static_cast<float>(in.origin[i]), hit.normal[i] = r.normal[i];
            Less(hit.point, from, way);
            hit.hit = true, hit.what = r.what, hit.material = r.material;
            Remember(h.past, from, way, hit, true, r.at, k != 2, true);
        }
    }
    if (in.haveFloor && Fine(in.floorUp, 3) && Fine(in.floorAt, 3))
        add(in.floorUp, in.floorAt, ground::kStatic, -1, 0.0f);
    for (const Spot& s : h.spot) {
        detail::Face f;
        if (detail::FaceOf(s, in, f))
            add(f.n, f.p, f.what, f.material, static_cast<float>(in.now - s.at) / 1000.0f, s.sure);
    }
    for (int i = 0; i < Past::kMost; ++i) {
        // (A car's, a door's edge he's coming to: as long as it stands still.)
        if (!h.past.Lately(i, in.now))
            continue;
        float p[3];
        for (int k = 0; k < 3; ++k)
            p[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]);
        add(h.past.n[i], p, h.past.moves[i] ? ground::kMoving : ground::kStatic, h.past.material[i], static_cast<float>(in.now - std::fmin(h.past.at[i], in.now)) / 1000.0f, h.past.sure[i]);
    }
    FingersOf(in, q.along);
    q.points = points, q.count = n;
    q.haveShoulder = in.haveShoulder && Fine(in.shoulder, 3);
    std::memcpy(q.shoulder, in.shoulder, sizeof(q.shoulder));
    if (const solid::Ray& r = in.seen[0]; r.have && q.haveShoulder) {
        q.seen = true, q.clear = true, q.seenAt = r.at;
        if (r.hit && !AtBar(h, in, r)) {
            float d[3];
            Less(q.palm, r.point, d);
            q.clear = Dot(d, r.normal) > 0.0f;
            std::memcpy(q.met, r.point, sizeof(q.met)), std::memcpy(q.metWay, r.normal, sizeof(q.metWay));
        }
    }
    q.dt = in.dt, q.now = in.now;
    palmslide::Planes planes;
    palmslide::Step(h.slide, q, in.ride, planes);
    if (in.ride.have && palmbar::Is(in.ride.material)) {
        float at[3];
        for (int i = 0; i < 3; ++i)
            at[i] = in.ride.p[i] + static_cast<float>(in.origin[i]);
        in.ride.thin = in.ride.thin || palmbar::Unsure(h.bars, at, in.ride.n, in.ride.material, in.now);  // (a bar, for all that's known: not turned to it yet)
    }
    if (in.ride.have && in.ride.what == ground::kMoving && loosethings::Under(in.loose, in.ride.p, in.origin))
        in.ride.thin = true;  // (a chair, a camera on its tripod: likewise)
    std::memcpy(in.palm, q.palm, sizeof(in.palm));
    for (int i = 0; i < 3; ++i)
        in.slid[i] = in.ride.centre[i] - q.palm[i], in.glove[i * 4 + 3] += in.slid[i], in.velocity[i] = h.slide.speed[i], in.plain[i] = 0.0f;
    in.moving = false;
    in.deepMost = in.ride.blocked ? 100.0f : 0.03f;  // (what the hand has gone behind another way isn't what it lies on)
    h.latched = h.inWall = false, h.outFor = 0.0f;
}

// One frame of a hand. in.open false: it lets go (eased); out.set false once there's nothing left of it.
inline void Step(Hand& h, const HandIn& in, HandOut& out) {
    using namespace detail;
    out.set = false;
    out.landed = false;
    const Rig& rig = TheRig();
    const float dt = solid::Seconds(in.dt);
    for (Spot& s : h.spot)
        ++s.since;
    if (const unsigned long long gap = h.nowWas && in.now > h.nowWas ? in.now - h.nowWas : 0; gap > kFrameMost && gap <= 5000) {
        h.stalled = gap, h.stalledAt = h.nowWas;  // (longer: a load; known anew)
        for (Spot& s : h.spot)
            s.at = Renewed(h, s.at);
        for (unsigned long long& at : h.past.at)
            at = Renewed(h, at);
    }
    h.nowWas = in.now;
    // A hand it can't do anything with: not a number, or its palm not the glove's own (the old wide left, a hold's).
    bool fine = in.skin && in.bones && Fine(in.glove, 12) && Fine(in.plain, 3) && std::fabs(in.lift) < 10.0f && Fine(&in.bones[0][0], handpose::kBones * 12);
    if (fine) {
        const float* own = in.bones[1];
        for (int i = 0; i < 12 && fine; ++i)
            fine = std::fabs(own[i] - (i % 5 == 0 && i < 11 ? 1.0f : 0.0f)) < 1e-3f;
        for (int f = 0; f < 5 && fine; ++f)
            fine = handpose::OffRigid(in.bones[rig.bone[f][3]]) < 1e-3f;
    }
    if (!fine) {
        Forget(h);
        h.why = "not a hand of its own";
        return;
    }
    const Skin& skin = *in.skin;
    if (h.fold.of != skin.points)
        MakeFold(skin, h.fold), h.haveSkin = false;
    // The real hand, up on the floor he's on.
    float raised[12];
    std::memcpy(raised, in.glove, sizeof(raised));
    raised[7] += in.lift;
    float down[3], centre[3], fingersWay[3];
    Turn(raised, skin.down, down);
    Unit(down);
    Place(raised, skin.centre, centre);
    {
        float way[3];
        Less(rig.joint[2][3], rig.joint[2][0], way);
        Turn(raised, way, fingersWay);
        Unit(fingersWay);
    }
    float world[3];
    for (int i = 0; i < 3; ++i)
        world[i] = centre[i] + static_cast<float>(in.origin[i]);
    const float realStep = h.haveWas ? solid::Apart(world, h.realWas) : 1.0f;
    if (realStep > 0.5f) {  // (put somewhere else)
        const palmslide::State slide = h.slide;
        Forget(h);
        h.slide = slide;
    }
    std::memcpy(h.glove, raised, sizeof(raised));
    std::memcpy(h.realWas, world, sizeof(world));
    h.haveWas = true;

    // Let go of too deep in a wall, a door, a panel: it's in there till it's out before the face it went in by, till he has gone round to the other side, or till
    // that wall no longer stands between his shoulder and it. (Before, whatever it met next would do: pushed on through a wall it came to lie on the far side.)
    if (h.latched && h.inWall) {
        float at[3], d[3], o[3];
        for (int i = 0; i < 3; ++i)
            at[i] = h.inP[i] - static_cast<float>(in.origin[i]);
        Less(centre, at, d);
        const float over_ = Dot(d, h.inN), along = std::sqrt(std::fmax(Dot(d, d) - over_ * over_, 0.0f));
        const solid::Ray& ray = in.seen[0];  // (from the shoulder through the palm)
        if (ray.have) {
            Less(ray.point, at, o);
            if (ray.hit && Fine(ray.point, 3) && Fine(ray.normal, 3) && Dot(ray.normal, h.inN) > 0.9f && std::fabs(Dot(o, h.inN)) < kPlane) {
                h.inOff = 0.0f;
                for (int i = 0; i < 3; ++i)
                    h.inP[i] = ray.point[i] + static_cast<float>(in.origin[i]);  // (it goes along the wall with him)
            } else {
                h.inOff += dt;
            }
        }
        Less(in.shoulder, at, o);
        const bool round = (in.haveShoulder && !(Dot(o, h.inN) > 0.0f)) || h.inOff > kGoneRound || (!ray.have && along > kGoneAlong);
        if (round || over_ > -kOut)
            h.latched = h.inWall = false, h.outFor = round ? 0.0f : kOutFor;
    } else {
        h.outFor = std::fmax(h.outFor - dt, 0.0f);
    }

    // ---- The face ----
    // Everything lately met near the palm, the best of it: the nearest, most squarely faced, the one it's at already by a little.
    Face faces[kPlaces + 4];
    int from[kPlaces + 4], n = 0;
    for (int k = 0; k < kPullAt; ++k)
        if (FaceOf(h.spot[k], in, faces[n]))
            from[n++] = k;
    for (const solid::Ray& r : in.seen)
        if (r.have && r.hit && Fine(r.point, 3) && Fine(r.normal, 3) && !(in.slides && AtBar(h, in, r))) {
            Face& f = faces[n];
            std::memcpy(f.n, r.normal, sizeof(f.n)), std::memcpy(f.p, r.point, sizeof(f.p));
            f.what = r.what, f.material = r.material, f.speed = 0.0f;
            from[n++] = kSeenAt;
        }
    if (in.haveFloor && Fine(in.floorUp, 3) && Fine(in.floorAt, 3)) {
        Face& f = faces[n];
        std::memcpy(f.n, in.floorUp, sizeof(f.n)), std::memcpy(f.p, in.floorAt, sizeof(f.p));
        Unit(f.n);
        f.what = ground::kStatic, f.material = -1, f.speed = 0.0f;
        from[n++] = kFloorAt;
    }
    if (n == 0 && !h.have && !h.drawn && !in.ride.have) {  // (nothing anywhere near: the tracked hand, for the price of asking)
        h.height = h.flat = h.press = h.tilt = h.pushedBy = h.lay = h.hold = 0.0f, h.gives = false;
        h.on = false, h.offFor += dt, h.stuck = false, h.haveLaid = false, h.latched = h.latched && h.inWall, h.clear = true;
        h.why = h.latched ? "too deep" : "nothing near";
        return;
    }
    Joints real;
    ReadJoints(in.bones, real);
    // Its skin as it is, and how far its foremost part stands ahead of the palm against a face.
    Moves moves;
    for (int b = 0; b < handpose::kBones; ++b)
        moves.Put(b, in.bones[b]);
    const int points = h.fold.last[4];
    if (!h.haveSkin || std::memcmp(h.skinBones, in.bones, sizeof(h.skinBones)) != 0) {
        PoseSkin(skin, moves, 0, points, h.skin);
        std::memcpy(h.skinBones, in.bones, sizeof(h.skinBones));
        h.haveSkin = true;
    }
    Cloud cloud = h.skin;
    const auto reachTo = [&](const float* normal) {
        Set one;
        TurnBack(raised, normal, one.of[0].n);
        one.of[0].d = -Dot(one.of[0].n, skin.centre), one.count = 1;
        return std::fmax(-NearestOf(cloud.x, cloud.y, cloud.z, points, one), 0.0f);
    };
    float base[3] = {}, baseAt[3] = {};
    if (h.have) {
        std::memcpy(base, h.n, sizeof(base));
        for (int i = 0; i < 3; ++i)
            baseAt[i] = h.p[i] - static_cast<float>(in.origin[i]);
    }
    const auto onHisFloor = [&](const float* normal, const float* p) {
        float d[3];
        Less(p, in.floorAt, d);
        return in.haveFloor && normal[1] > solid::kFaceUp && std::fabs(Dot(d, in.floorUp)) < 0.10f;
    };
    // In the thing it's at, let go of in it, or held out of it by the solid world: a face he isn't in front of that looks the other way is that thing's far side.
    float front[3];
    bool within = (h.latched && h.inWall) || h.outFor > 0.0f;
    std::memcpy(front, within ? h.inN : base, sizeof(front));
    for (int i = 0; i < n && h.have && !within; ++i) {
        float d[3], b[3];
        Less(centre, faces[i].p, d), Less(faces[i].p, baseAt, b);
        const float height = Dot(d, faces[i].n);
        within = Dot(faces[i].n, base) > std::cos(kSame * kDeg) && std::fabs(Dot(b, base)) < 0.012f + 0.2f * Length(b) && height < -kOut && Dot(d, d) - height * height < 0.10f * 0.10f;
    }
    if (!within && Length(in.plain) > kOut) {  // (the back of a hand: its palm never saw the face it went in by)
        within = true;
        std::memcpy(front, in.plain, sizeof(front));
        Unit(front);
    }
    int best = -1;
    float bestScore = FLT_MAX;
    const int under_ = n > 0 && from[0] == kPalmAt ? 0 : -1;  // (what the palm's own ray met)
    for (int i = 0; i < n; ++i) {
        const Face& f = faces[i];
        float d[3];
        if (under_ >= 0 && i != under_ && Dot(faces[under_].n, f.n) > 0.94f) {
            // (Something level with it lies over it under the palm: it isn't what the palm is at.)
            float o[3];
            Less(faces[under_].p, f.p, o), Less(faces[under_].p, centre, d);
            const float in_ = Dot(d, f.n);
            if (Dot(o, f.n) > kSameOff + 0.2f * std::sqrt(std::fmax(Dot(o, o) - Dot(o, f.n) * Dot(o, f.n), 0.0f)) && Dot(d, d) - in_ * in_ < 0.02f * 0.02f)
                continue;
        }
        if (within && in.haveShoulder && Dot(f.n, front) < -0.5f) {
            float s[3];
            Less(in.shoulder, f.p, s);
            if (!(Dot(s, f.n) > 0.0f))
                continue;
        }
        Less(centre, f.p, d);
        const float height = Dot(d, f.n);
        const float side = std::sqrt(std::fmax(Dot(d, d) - height * height, 0.0f));
        const bool same = h.have && Dot(f.n, base) > std::cos(kSame * kDeg) &&
                          std::fabs((f.p[0] - baseAt[0]) * base[0] + (f.p[1] - baseAt[1]) * base[1] + (f.p[2] - baseAt[2]) * base[2]) < 0.012f + 0.2f * side;
        // (A top it lies on keeps it however far under it a seated player's real hand goes; a wall doesn't.)
        const float deepest = f.n[1] > solid::kFaceUp && same && h.on ? kDeepTop : in.deepMost;
        if (side > (from[i] >= kWayAt && from[i] < kPlaces ? 0.20f : 0.16f) || height < -deepest - 0.03f || height > kNear + 0.14f)
            continue;
        if (height > kNear && height > kNear + kNearReach * reachTo(f.n) + 0.01f)
            continue;
        // (Well in it: only one the shoulder is in front of, that the hand went into. A little in it, he behind it and the hand not coming at it: a panel's far side,
        // met by the ray that begins behind the palm.)
        if ((height < -kProbeBack || (height < -kOut && Dot(in.velocity, f.n) > -0.1f)) && !same && in.haveShoulder) {
            float s[3];
            Less(in.shoulder, f.p, s);
            if (!(Dot(s, f.n) > 0.0f))
                continue;
        }
        if (height < -0.005f && !(i == under_ && side < 0.02f)) {
            // (... and not one another face cuts off before the palm: it has gone round the corner.)
            bool round = false;
            for (int k = 0; k < n && !round; ++k) {
                if (k == i || Dot(faces[k].n, f.n) > 0.94f)
                    continue;
                bool twin = false;
                float o[3];
                Less(centre, faces[k].p, o);
                round = !Adds(f.n, f.p, faces[k].n, faces[k].p, twin) && !twin && Dot(o, faces[k].n) > 0.0f && !GoesOn(h, in, faces, n, f.n, f.p, faces[k].n, faces[k].p);
            }
            if (round)
                continue;
        }
        const float square = 1.0f + Dot(down, f.n);  // (0: faced squarely)
        const float score = (height < 0.0f ? -0.6f * height : height) + 0.35f * side + 0.05f * square - (same ? 0.02f : 0.0f) - (from[i] == kPalmAt ? 0.004f : 0.0f);
        if (score < bestScore)
            bestScore = score, best = i;
    }
    if (in.ride.have) {
        // (The face it slides on, whatever else is near: as met by one of those rays, or as that has it.)
        const palmslide::Out& r = in.ride;
        float least = 0.12f, off[3] = {};
        if (best >= 0)
            Less(r.p, faces[best].p, off);
        // (No edge near it, much the same face: this one's own pick among a map's triangles, a sandbag's.)
        const bool own = best >= 0 && !r.edges && Dot(faces[best].n, r.n) > (r.round ? 0.90f : 0.94f) && std::fabs(Dot(off, faces[best].n)) < (r.round ? 0.008f : 0.004f);
        best = own ? best : -1;
        for (int i = 0; i < n && !own; ++i) {
            float d[3];
            Less(faces[i].p, r.p, d);
            if (const float a = Length(d); a < least && Dot(faces[i].n, r.n) > palmslide::kOneFace && std::fabs(Dot(d, r.n)) < 2.0f * palmslide::kOneOff)
                least = a, best = i;
        }
        if (best < 0) {
            Face& f = faces[best = n];
            std::memcpy(f.n, r.n, sizeof(f.n)), std::memcpy(f.p, r.p, sizeof(f.p));
            f.what = static_cast<ground::What>(r.what), f.material = r.material, f.speed = 0.0f;
            from[n++] = kRideAt;
        }
    } else if (in.slides && Length(h.slide.left) > 1e-4f) {
        best = -1;  // (on its way back to the hand: no face it might be past by now)
    }
    bool changed = false;
    if (best >= 0) {
        // The surface there: every face met that's as good as the same one, the nearer to the palm the more (a map of triangles goes over from one to the next).
        const Face& b = faces[best];
        float sum[3] = {}, high = 0.0f, all = 0.0f, foot[3];
        {
            float d[3];
            Less(centre, b.p, d);
            Add(centre, b.n, -Dot(d, b.n), foot);
        }
        for (int i = 0; i < n; ++i) {
            const Face& f = faces[i];
            const float c = Dot(f.n, b.n);
            float d[3];
            Less(f.p, foot, d);
            if (!(c > std::cos(kSame * kDeg)) || std::fabs(Dot(d, b.n)) > kSameOff + std::sin(kSame * kDeg) * Length(d) ||
                (f.what != b.what && from[i] != kFloorAt && from[best] != kFloorAt))
                continue;
            const float up = Dot(d, f.n) / c;  // (its own height right over the palm's foot)
            if (std::fabs(up) > kSameOff)
                continue;
            const float w = (std::exp(-Dot(d, d) / (2.0f * 0.035f * 0.035f)) + (i == best ? 0.02f : 0.0f)) * (from[i] == kFloorAt ? 0.05f : 1.0f);  // (his floor's own height trails)
            for (int k = 0; k < 3; ++k)
                sum[k] += f.n[k] * w;
            high += up * w, all += w;
        }
        Unit(sum);
        float at[3];
        Add(foot, b.n, high / all, at);
        const bool same = h.have && Dot(sum, base) > std::cos(kSame * kDeg) && [&] {
            float d[3];
            Less(at, baseAt, d);
            return std::fabs(Dot(d, base) / std::fmax(Dot(sum, base), 0.5f)) < 0.015f;
        }();
        if (same) {
            if (b.speed != 0.0f)  // (a door swinging: where it is by now, or it'd trail behind)
                Add(baseAt, b.n, b.speed * dt, baseAt);
            // (On one flat wall there is nothing to ease: it stays the same number.)
            const float k = 1.0f - std::exp(-dt / kFaceEase);
            float d[3];
            Less(baseAt, at, d);
            const float off = Dot(d, sum) / std::fmax(Dot(base, sum), 0.5f);  // (the old plane over the new foot)
            for (int i = 0; i < 3; ++i)
                base[i] += (sum[i] - base[i]) * k;
            Unit(base);
            Add(at, sum, off * (1.0f - k), baseAt);
        } else {
            changed = !(in.ride.have && h.rode && h.have && Dot(sum, base) < std::cos(kSame * kDeg));  // (round an edge the palm rolls with its way: nothing to ease)
            std::memcpy(base, sum, sizeof(base));
            std::memcpy(baseAt, at, sizeof(baseAt));
        }
        h.have = true;
        h.what = b.what, h.material = b.material;
    } else if (h.have) {
        h.have = false;
        changed = true;
    }
    if (h.have) {
        std::memcpy(h.n, base, sizeof(base));
        for (int i = 0; i < 3; ++i)
            h.p[i] = baseAt[i] + static_cast<float>(in.origin[i]);
    }
    // The palm's own plane: that face, or over an edge of it between it and the next.
    float pal[3], seat[3];
    std::memcpy(pal, base, sizeof(pal)), std::memcpy(seat, baseAt, sizeof(seat));
    if (in.ride.have && in.ride.rolled)
        std::memcpy(pal, in.ride.way, sizeof(pal)), std::memcpy(seat, in.ride.seat, sizeof(seat));
    h.rode = in.ride.have;
    std::memcpy(h.pal, pal, sizeof(pal));
    for (int i = 0; i < 3; ++i)
        h.seat[i] = seat[i] + static_cast<float>(in.origin[i]);

    // ---- How much of it ----
    float height = FLT_MAX, over = FLT_MAX, tilt = 0.0f, reach = 0.0f, lay = 0.0f, nearly = 0.0f, press = 0.0f, foot[3] = {}, rest[3] = {}, into[3] = {}, facing = 0.0f;  // (rest: the palm's foot on its own plane)
    float open[5], openRoot[5];  // each finger's real one: 1 open, 0 a fist's; the same at its knuckle (it goes last: a hand closing on a wall draws its tips in)
    {
        float sum = 0.0f;
        for (int f = 1; f < 5; ++f) {
            const float c = (BendOf(real, f) - 45.0f) / 210.0f;
            open[f] = 1.0f - Smooth(kCurlFrom, kCurlTo, c);
            openRoot[f] = 1.0f - Smooth(kCurlTo, 0.95f, c);
            sum += open[f];
        }
        const Q whole = Unit(real.of[0][0] * real.of[0][1] * real.of[0][2]);
        open[0] = openRoot[0] = 1.0f - Smooth(35.0f, 70.0f, std::fabs(Degrees(whole) - 10.0f));
        if (in.thumbLies)
            open[0] = std::fmax(open[0], std::fmin(open[2], std::fmin(open[3], open[4]))), openRoot[0] = std::fmax(openRoot[0], open[0]);
        lay = Smooth(0.30f, 0.75f, sum * 0.25f);
    }
    const bool hisFloor = h.have && onHisFloor(base, baseAt);
    if (h.have) {
        float d[3];
        Less(centre, baseAt, d);
        Add(centre, base, -Dot(d, base), foot);
        Less(centre, seat, d);
        over = Dot(d, pal);
        height = over - (hisFloor ? in.lift * base[1] : 0.0f);  // (the real hand's: on the floor he's on it's drawn up by the lift already)
        for (int i = 0; i < 3; ++i)
            into[i] = -pal[i];
        tilt = Angle(down, into);
        reach = reachTo(pal);
        float faces_ = tilt;
        if (in.ride.blocked && h.lay > 0.0f)  // (laid already it goes round an edge laid: the real one turned to either side of that will do)
            for (int i = 0; i < in.ride.edges; ++i)
                faces_ = std::fmin(faces_, 180.0f - Angle(down, in.ride.edge[i].n) + 80.0f * Smooth(0.05f, 0.15f, in.ride.edge[i].e));
        facing = 1.0f - Smooth(kTurnAll, kTurnNone, faces_);
        if (in.ride.blocked && h.facing >= 0.0f)
            facing = Within(facing, h.facing - in.ride.went / kEdgeOn, h.facing + in.ride.went / kEdgeOn);  // (a hand set on its edge needs a hand's width: as the real one goes on, never by itself)
        h.facing = in.ride.blocked ? facing : -1.0f;
        lay *= in.ride.thin ? 0.0f : facing;  // (a ladder's bars, a tripod's legs: nothing to lay a palm on)
        // (Nor on the side of something it's still out before: into a crevice on its edge, it's beside that side's face only once it's in there.)
        float before = 0.0f;
        bool its = false;
        for (int i = 0; i < in.ride.sides && !in.ride.blocked; ++i) {
            const palmslide::Out::Side& side = in.ride.side[i];
            float d[3];
            Less(foot, side.p, d);
            const float c = Dot(side.n, base);
            its = its || (c > 0.9986f && std::fabs(Dot(d, side.n)) < 0.003f);
            if (std::fabs(c) < 0.5f)
                before = std::fmax(before, Dot(d, side.n));
        }
        if (its)
            lay *= 1.0f - Smooth(0.03f, 0.08f, before);
        nearly = 1.0f - Smooth(0.0f, kNear + kNearReach * reach, height);
        press = Within(-height / kPress, 0.0f, 1.0f);
        press = press * (2.0f - press);  // (most of it in the first centimetres)
        Add(centre, pal, -over, rest);
    }
    h.lay = h.have ? lay : 0.0f;
    if (h.have && !hisFloor && height < -(base[1] > solid::kFaceUp && h.on ? kDeepTop : in.deepMost)) {
        if (!h.latched) {
            h.inWall = !(base[1] > solid::kFaceUp), h.inOff = 0.0f;
            std::memcpy(h.inN, base, sizeof(base));
            for (int i = 0; i < 3; ++i)
                h.inP[i] = baseAt[i] + static_cast<float>(in.origin[i]);
        }
        h.latched = true;
    }
    if (h.latched && !h.inWall && (!h.have || hisFloor || height > -kOut))
        h.latched = false;
    const bool holds = in.open && (!in.moving || hisFloor) && !h.latched;
    h.why = !in.open ? "let go" : in.moving && !hisFloor ? "on the move" : h.latched ? "too deep" : !h.have ? "nothing near" : "holds";
    // (A hand that comes fast is held as soon: it's there before a tenth of a second is over.)
    const float quick = h.have && Fine(in.velocity, 3) ? 1.0f + std::fmax(-Dot(in.velocity, base), 0.0f) / 0.4f : 1.0f;
    h.hold = Within(h.hold + (holds && h.have ? dt * quick : -dt) / kHold, 0.0f, 1.0f);
    const float hold = Smooth(0.0f, 1.0f, h.hold);
    if ((!h.have || h.hold <= 0.0f) && !h.drawn) {
        h.height = h.have ? height : 0.0f, h.tilt = tilt, h.flat = h.press = h.pushedBy = 0.0f, h.gives = false;
        h.on = false, h.offFor += dt, h.stuck = false, h.haveLaid = false;
        return;
    }

    // ---- The turn ----
    const float flat = h.have ? lay * nearly : 0.0f;
    Q turn;
    if (flat > 0.0f) {
        const Q whole = Onto(down, into);
        // As far as the arm goes with it: of a turn that would bring the shoulder further along than a little more than the real hand does, only the share that doesn't.
        float allowed = 1.0f;
        if (in.haveShoulder) {
            const auto brought = [&](float share) {
                float hand[12], turned[12], c[3];
                Rows(Share(whole, share), turned);
                Turn(turned, centre, c);
                const float up = Settled(height) - over;
                for (int i = 0; i < 3; ++i)
                    turned[i * 4 + 3] = centre[i] - c[i] + pal[i] * up * share;
                solid::Then(turned, raised, hand);
                return Brought(hand, in.shoulder);
            };
            const float most = brought(0.0f) + kBrought;
            if (brought(1.0f) > most) {
                float low = 0.0f, high = 1.0f;
                for (int i = 0; i < 6; ++i) {
                    const float mid = 0.5f * (low + high);
                    (brought(mid) <= most ? low : high) = mid;
                }
                allowed = low;
            }
        }
        h.wrist += (allowed - h.wrist) * (h.on ? 1.0f - std::exp(-dt / 0.05f) : 1.0f);
        turn = Share(whole, flat * h.wrist);
    } else {
        h.wrist = 1.0f;
    }
    // A shaken hand lies still: along the face and about its normal, the skin sticks a little.
    float slid[3] = {};
    if (h.have) {
        const float stick = Smooth(0.85f, 1.0f, flat) * (1.0f - Smooth(0.004f, 0.012f, height)) * hold;
        float way[3], q[3];
        Turn(turn, fingersWay, q);
        Add(q, pal, -Dot(q, pal), way);
        const float across = Unit(way);
        if (h.stuck && stick > 0.0f && !changed) {
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = h.stuckAt[i] - static_cast<float>(in.origin[i]) - rest[i];
            Add(d, pal, -Dot(d, pal), d);
            const float l = Length(d), most = kStickPlace * stick;
            for (int i = 0; i < 3; ++i)
                slid[i] = l > most ? d[i] * most / l : d[i];
            if (across > 0.3f) {
                float x[3];
                Cross(way, h.stuckWay, x);
                const float a = std::atan2(Dot(x, pal), Dot(way, h.stuckWay)) / kDeg;
                const float back = Within(a, -kStickTurn * stick, kStickTurn * stick);
                turn = Unit(About(pal, back) * turn);
                Turn(About(pal, back), way, way);
            }
        }
        h.stuck = stick > 0.0f;
        for (int i = 0; i < 3; ++i)
            h.stuckAt[i] = rest[i] + slid[i] + static_cast<float>(in.origin[i]);
        std::memcpy(h.stuckWay, way, sizeof(way));
    } else {
        h.stuck = false;
    }
    float moved[3];  // (with nothing of its own: the solid world's own)
    std::memcpy(moved, in.plain, sizeof(moved));
    if (h.have) {
        // (... what holds it off this face is this one's now; what holds it off another, beside it, stays.)
        float beside[3];
        Add(in.plain, base, -Dot(in.plain, base), beside);
        const float all = Length(in.plain), keeps = all > 1e-5f ? Smooth(0.5f, 0.85f, Length(beside) / all) : 0.0f;
        for (int i = 0; i < 3; ++i)
            moved[i] += (slid[i] + pal[i] * (Settled(height) - over) * lay - in.plain[i] + beside[i] * keeps) * hold;
    }
    Q turned = Share(turn, hold);
    // ---- From one face to another: what was drawn eases into what is ----
    if (changed && h.drawn) {
        h.easeLeft = 1.0f, h.low = 0.0f;
        for (int i = 0; i < 3; ++i)
            h.easeMoved[i] = (in.slides ? h.at[i] - world[i] : h.moved[i]) - moved[i];
        h.easeTurned = Unit(h.turned * Back(turned));
    }
    if (h.easeLeft > 0.0f) {
        h.easeLeft = std::fmax(h.easeLeft - dt / kEase, 0.0f);
        const float k = Smooth(0.0f, 1.0f, h.easeLeft);
        for (int i = 0; i < 3; ++i)
            moved[i] += h.easeMoved[i] * k;
        turned = Unit(Share(h.easeTurned, k) * turned);
    }
    turned = Limited(h.drawn ? h.turned : Q{}, turned, kTurnStep * Rate(dt) + (in.ride.blocked && in.ride.edges ? 1500.0f * realStep : 0.0f));  // (round an edge as fast as the hand goes)

    // ---- The surface under each part, and the fingers onto it ----
    {
        const float speed = Fine(in.velocity, 3) ? Length(in.velocity) : 0.0f;
        h.slope += (Smooth(0.03f, 0.15f, speed) - h.slope) * (1.0f - std::exp(-dt / 0.05f));
    }
    const bool walks = in.slides && Length(h.slide.speed) > palmslide::kWalks;  // (or the hand's quick: what palmslide.h's own rays met ahead counts for the fingers too)
    // Under the palm; under each finger; and other walls, each finger's own (past the fingers, beside them).
    Set whole, under[5], walls[5];
    bool loose = false;
    if (h.have) {
        whole.Put(base, baseAt, false);
        // Where the palm's face or one over it was met: of those that pass, the nearest to a place.
        const auto nearest = [&](const float* to, float most, const auto& passes, float* n1, float* p1) {
            bool have = false;
            const auto look = [&](const float* m, const float* q) {
                const float a = solid::Apart(q, to);
                if (a >= most || !(Dot(m, base) > 0.94f))
                    return;
                float d[3];
                Less(q, foot, d);
                if (passes(Dot(d, base), q, m))
                    most = a, have = true, std::memcpy(n1, m, 3 * sizeof(float)), std::memcpy(p1, q, 3 * sizeof(float));
            };
            for (int i = 0; i < n; ++i)
                look(faces[i].n, faces[i].p);
            for (int i = 0; i < Past::kMost; ++i) {
                if (h.past.only[i] || !h.past.Known(i, in.now))
                    continue;
                float q[3];
                for (int k = 0; k < 3; ++k)
                    q[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]);
                look(h.past.n[i], q);
            }
            return have;
        };
        // Something higher, level with what's lower beside it: a step, its side not met yet: it's taken to reach all but to where the lower face was last met.
        const auto level = [&](Set& s, const Face& f) {
            const float high = Dot(f.n, f.p) - Dot(f.n, foot);
            float n1[3], p1[3], g[3];
            if (!(high > 0.002f) || !(Dot(f.n, base) > 0.99f) ||
                !nearest(f.p, 0.20f, [&](float up, const float*, const float* m) { return up < high - 0.0015f && up > -kLower && Dot(m, f.n) > 0.99995f; }, n1, p1))
                return false;
            Less(p1, f.p, g);
            Add(g, base, -Dot(g, base), g);
            if (!(Unit(g) > 0.003f))
                return false;
            s.Put(f.n, f.p, true);
            Add(p1, g, -0.002f, p1);
            s.Bound(g, p1);
            return true;
        };
        const auto put = [&](Set& s, const Face& f) {
            bool twin = false;
            const bool adds = Adds(base, foot, f.n, f.p, twin);
            const float c = Dot(f.n, base);
            if (twin)
                return;
            for (int i = 0; i < s.count; ++i)
                if (const Plane& q = s.of[i]; q.bounded && Dot(q.n, f.n) > 0.998f && std::fabs(Dot(q.n, f.p) + q.d) < 0.0015f && Dot(q.m, f.p) + q.e < 0.002f)
                    return;  // (on a step that's in it already)
            if (adds && level(s, f))
                return;
            // (As good as the palm's own, a little tilted or a little higher: it goes over into that by the palm's foot, not on over the whole hand.)
            float fade = 0.0f;
            bool own = false;
            if (adds && c > 0.94f) {
                float d[3];
                Less(f.p, foot, d);
                const float up = Dot(d, base), aside = std::sqrt(std::fmax(Dot(d, d) - up * up, 0.0f));
                fade = std::fmax(1.05f * std::sqrt(std::fmax(1.0f - c * c, 0.0f)), up / std::fmax(aside - kPatchOwn, 0.02f));
                own = aside < 0.03f;
            }
            s.Put(f.n, f.p, adds, fade, own);
        };
        const auto wall = [&](Set& s, const Face& f) {
            for (int i = 0; i < s.count; ++i)
                if (Dot(s.of[i].n, f.n) > 0.999f && std::fabs(Dot(s.of[i].n, f.p) + s.of[i].d) < 0.0005f)
                    return;  // (the same one again)
            s.Put(f.n, f.p, true);
        };
        // What stands on the palm's face, its side met just over that: no higher than a hand goes up on, a step (its top as far as its side, a slope before it for a hand
        // that slides: it's up there by when it's there); else, or nobody knows how high, another wall.
        struct Side {
            float n[3], p[3];
        } sides_[5];
        int stood = 0;
        const auto stands = [&](const float* sn, const float* sp) {
            if (stood >= 5 || std::fabs(Dot(sn, base)) > 0.5f)
                return;
            if (in.slides) {
                float to[3];
                Less(in.ride.blocked ? in.ride.p : in.palm, sp, to);
                if (Dot(to, sn) < -0.02f)
                    return;  // (it came from there round the corner: nothing it's before)
            }
            for (int i = 0; i < stood; ++i)
                if (Dot(sides_[i].n, sn) > 0.998f && std::fabs(Dot(sides_[i].n, sp) - Dot(sides_[i].n, sides_[i].p)) < 0.001f)
                    return;  // (the same one again)
            Side& f = sides_[stood++];
            std::memcpy(f.n, sn, sizeof(f.n)), std::memcpy(f.p, sp, sizeof(f.p));
            float n1[3], p1[3];
            if (nearest(f.p, 0.12f,
                        [&](float up, const float* q, const float*) {
                            float d[3];
                            Less(q, f.p, d);
                            return up > 0.0015f && up < kStepMost && Dot(d, f.n) < -0.001f;
                        },
                        n1, p1)) {
                float side[3], edge_[3], m[3], d[3];
                Add(f.n, base, -Dot(f.n, base), side);
                Unit(side);
                Less(p1, f.p, d);
                Add(f.p, base, Dot(d, n1) / std::fmax(Dot(base, n1), 0.5f), edge_);  // (its top over where its side was met)
                Less(edge_, foot, d);
                if (Dot(d, base) < kStepMost) {
                    for (int i = 0; i < 3; ++i)
                        m[i] = side[i] + base[i] * h.slope;
                    Unit(m);
                    whole.Put(n1, p1, true);
                    whole.Bound(m, edge_);
                    return;
                }
            }
            for (Set& w : walls)
                w.Put(f.n, f.p, true);
        };
        // (A side falling away from the palm's face, met under it. The palm's middle can be a little past it: it's an edge still, no lower step.)
        const auto edge = [&](const Face& f) {
            float d[3];
            Less(f.p, foot, d);
            return Dot(d, f.n) > -0.03f;
        };
        const bool lies = lay > 0.3f;
        for (int i = 0; i < n; ++i) {
            const int k = from[i];
            float d[3];
            Less(faces[i].p, foot, d);
            const float over = Dot(d, base);
            if (k == kPalmAt || k == kHeelAt) {
                if (over < kStepMost && over > -kLower && Dot(faces[i].n, base) > 0.5f)
                    put(whole, faces[i]);
            } else if (k == kSideAt || k == kSideAt + 1) {
                // (An edge's own side: it falls away from the face, under it.)
                if (over < 0.001f && std::fabs(Dot(faces[i].n, base)) < 0.94f && edge(faces[i]) && !GoesOn(h, in, faces, n, base, foot, faces[i].n, faces[i].p))
                    whole.Put(faces[i].n, faces[i].p, false);
            } else if (((k >= kRoundAt && k < kRoundAt + 4 && over > 0.0f) || (k == kSeenAt && over > 0.002f) || (k >= kGoingAt && k < kGoingAt + 5 && (!lies || over > 0.0f))) &&
                       std::fabs(Dot(faces[i].n, base)) < 0.5f) {
                stands(faces[i].n, faces[i].p);
            }
        }
        for (int i = 0; i < Past::kMost; ++i) {
            // (... and what was met of such a side lately: a ray passes beside it now and then.)
            if ((h.past.only[i] && !in.ride.edges && !walks) || !h.past.Known(i, in.now) || std::fabs(Dot(h.past.n[i], base)) > 0.5f)
                continue;
            float q[3], d[3];
            for (int k = 0; k < 3; ++k)
                q[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]);
            Less(q, foot, d);
            const float over = Dot(d, base);
            float most = 0.0f;
            if (in.ride.blocked)  // (from where it is on the surface: the real one may be in that wall already)
                Less(q, in.ride.p, d), most = 0.02f;
            if (over > 0.001f && over < kStepMost && Dot(d, d) < 0.20f * 0.20f && Dot(d, h.past.n[i]) < most)
                stands(h.past.n[i], q);
        }
        if (stood == 0) {
            // (Something higher and level with it met near the palm, no side of it known: the hand has just come down from there.)
            Face f{};
            if (nearest(foot, 0.12f, [&](float up, const float*, const float*) { return up > 0.002f && up < kStepMost; }, f.n, f.p))
                level(whole, f);
        }
        {
            // (Something lower and level with it, met past its edge by any one finger: it's there for them all.)
            float high = -kTipDown, n1[3], p1[3];
            nearest(foot, 0.20f,
                    [&](float up, const float* q, const float* m) {
                        if (up > high && up < -0.003f && best >= 0 && Dot(m, faces[best].n) > 0.99995f)
                            high = up, std::memcpy(p1, q, sizeof(p1));
                        return false;
                    },
                    n1, p1);
            if (high > -kTipDown)
                whole.Put(faces[best].n, p1, true);
        }
        // (Whatever was met past an edge of the palm's face, by any ray: it ends there. The face it came round the corner from is one.)
        for (int k = 0; k < in.ride.edges && whole.count < 8; ++k)  // (those it slides round)
            whole.Put(in.ride.edge[k].n, in.ride.edge[k].p, false);
        // (... once it's looked whether it goes on across a gap no hand goes into: till then it does, palmslide.h's own rays say.)
        const auto unsure = [&](const float* q, float by) {
            if (in.ride.gap)
                return true;
            for (int i = 0; i < Past::kMost && in.slides && in.ride.blocked; ++i) {
                float d[3];
                for (int k = 0; k < 3; ++k)
                    d[k] = q[k] + static_cast<float>(in.origin[k]) - h.past.p[i][k];
                if (h.past.at[i] && !h.past.sure[i] && h.past.Known(i, in.now) && std::fabs(Dot(h.past.n[i], base)) < 0.5f && Dot(d, h.past.n[i]) > by && Dot(d, d) < 0.15f * 0.15f)
                    return true;
            }
            return false;
        };
        const auto ends = [&](const float* m, const float* q) {
            float d[3];
            Less(q, foot, d);
            const float over = Dot(d, base), c = Dot(m, base);
            if (whole.count >= 9 || over > 0.001f || over < -0.12f || std::fabs(c) > 0.94f || c < -0.5f || !(Dot(d, m) > -0.03f))
                return;
            for (int k = 0; k < whole.count; ++k)
                if (Dot(whole.of[k].n, m) > 0.99f && std::fabs(Dot(whole.of[k].n, q) + whole.of[k].d) < 0.003f)
                    return;
            if (!GoesOn(h, in, faces, n, base, foot, m, q) && !unsure(q, -0.003f))
                whole.Put(m, q, false);
        };
        for (int i = 0; i < n; ++i)
            ends(faces[i].n, faces[i].p);
        for (int i = 0; i < Past::kMost; ++i) {
            if ((h.past.only[i] && !in.ride.edges && !walks) || !h.past.Known(i, in.now) || std::fabs(Dot(h.past.n[i], base)) > 0.5f)
                continue;
            float q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]);
            if (solid::Apart(q, foot) < 0.18f)
                ends(h.past.n[i], q);
        }
        // (A hand that isn't laid, with nothing under its palm: a door frame's edge or a post its fingers are at. Each finger by what its own rays met alone.)
        const Spot &at = h.spot[kPalmAt], &heel = h.spot[kHeelAt];
        loose = !lies && !in.ride.gap && at.state == Spot::kNothing && Fresh(at, in.now) && !(heel.state == Spot::kMet && Fresh(heel, in.now));
        for (int f = 0; f < 5 && loose; ++f) {
            const int own[5] = {kWayAt + 2 * f, kWayAt + 2 * f + 1, kGoingAt + f, kTipAt + f, f > 0 ? kMidAt + f - 1 : kTipAt};
            for (int k = 0; k < 5; ++k) {
                Face face;
                if (!FaceOf(h.spot[own[k]], in, face) || OffFinger(in.bones, raised, f, face.p) > 0.03f)
                    continue;
                bool twin = false;
                const bool adds = under[f].count > 0 && Adds(under[f].of[0].n, under[f].of[0].at, face.n, face.p, twin);
                for (int i = 0; i < under[f].count; ++i)
                    twin = twin || (Dot(under[f].of[i].n, face.n) > 0.999f && std::fabs(Dot(under[f].of[i].n, face.p) + under[f].of[i].d) < 0.0005f);
                if (!twin)
                    under[f].Put(face.n, face.p, adds);
            }
        }
        if (in.slides && loose) {  // (one that slides: only once there was time to look for the sides of what it's at)
            if (!h.looseAt)
                h.looseAt = in.now;
            loose = in.now >= h.looseAt + kEndLooks;
        } else {
            h.looseAt = 0;
        }
        if (loose)
            whole = Set{};
        const int sides = whole.count;
        // (Where each finger's middle and tip are by now: what a ray said of a place the hand has slid away from says nothing of the finger's end.)
        float now_[2][5][3];
        {
            float rows[12], c[3], place[12];
            Rows(lies ? Share(Onto(down, into), h.wrist) : Q{}, rows);
            Turn(rows, centre, c);
            for (int i = 0; i < 3; ++i)
                rows[i * 4 + 3] = rest[i] + h.aside[i] - c[i];
            solid::Then(rows, raised, place);
            for (int f = 0; f < 5; ++f) {
                float mid[3], tip[3];
                if (lies) {
                    Less(rig.joint[f][3], rig.joint[f][0], tip);
                    Turn(f == 0 ? Q{} : About(rig.palm, kApart[f - 1]), tip, tip);
                    Add(rig.joint[f][0], tip, 0.5f, mid), Add(rig.joint[f][0], tip, 0.96f, tip);
                } else {
                    Place(in.bones[rig.bone[f][2]], rig.joint[f][1], mid), Place(in.bones[rig.bone[f][3]], rig.joint[f][3], tip);
                }
                Place(place, mid, now_[0][f]), Place(place, tip, now_[1][f]);
            }
        }
        bool ended[2][5] = {};
        for (int f = 0; f < 5 && !loose; ++f) {
            // A finger of a hand that isn't laid, with nothing under it nor along it: the face isn't there for it (a post between two of them).
            const Spot &tip = h.spot[kTipAt + f], &one = h.spot[kWayAt + 2 * f], &two = h.spot[kWayAt + 2 * f + 1];
            if (!lies && Fresh(tip, in.now) && Fresh(one, in.now) && Fresh(two, in.now) && tip.state == Spot::kNothing && one.state == Spot::kNothing && two.state == Spot::kNothing)
                continue;
            under[f] = whole;
            // (What its own rays along it met: the face again, or another wall it's pointed at.)
            for (int w = 0; w < 2; ++w) {
                Face way;
                if (!FaceOf(h.spot[kWayAt + 2 * f + w], in, way))
                    continue;
                float d[3];
                Less(way.p, foot, d);
                if (Dot(way.n, base) >= 0.5f)
                    put(under[f], way);
                else if (Dot(d, base) > 0.002f && Dot(way.n, base) > -0.5f)
                    wall(walls[f], way);
            }
            for (int part = 0; part < 2; ++part) {
                const int k = part == 0 ? (f > 0 ? kMidAt + f - 1 : -1) : kTipAt + f;
                if (k < 0 || !Fresh(h.spot[k], in.now))
                    continue;
                Face face;
                const Spot& s = h.spot[k];
                if (Dot(s.base, base) < 0.9f)
                    continue;  // (asked against the face it was at before: round the corner it says nothing of this one's end)
                float d[3];
                if (FaceOf(s, in, face)) {
                    Less(face.p, foot, d);
                    const float over = Dot(d, base);
                    if (over < kStepMost && Dot(face.n, base) > 0.2f)
                        put(under[f], face);
                    if (over >= -kLower)
                        continue;
                }
                // (Nothing there, or lower: the face ends before it. Where, its side says once a ray has met that; till then it ends at that very place.)
                bool known = false;
                float at[3], out3[3];
                for (int i = 0; i < 3; ++i)
                    at[i] = s.foot[i] - static_cast<float>(in.origin[i]);
                for (int i = 1; i < sides; ++i)
                    known = known || (!whole.of[i].adds && (Dot(whole.of[i].n, s.out) > 0.3f || Dot(whole.of[i].n, at) + whole.of[i].d > -kBeside));
                if (known || unsure(at, -0.02f))
                    continue;
                std::memcpy(out3, s.out, sizeof(out3));
                if (!(Length(out3) > 0.5f)) {  // (a finger standing on the face: away from the palm's foot)
                    Less(at, foot, out3);
                    Add(out3, base, -Dot(out3, base), out3);
                    if (!(Unit(out3) > 0.01f))
                        continue;
                }
                {
                    float v[3], x[3];
                    Less(at, now_[part][f], v), Cross(base, out3, x);
                    if (std::fabs(Dot(v, x)) > 0.015f)
                        continue;
                }
                // (... unless it was met further on along this very finger: a gap, a hole.)
                float n1[3], p1[3];
                if (nearest(at, 0.10f,
                            [&](float up, const float* q, const float*) {
                                float v[3];
                                Less(q, at, v);
                                const float on = Dot(v, out3);
                                return std::fabs(up) < 0.004f && on > 0.004f && Dot(v, v) - on * on < 0.012f * 0.012f;
                            },
                            n1, p1))
                    continue;
                // (One that slides along: only once there was time to look for that side, and for another across from it.)
                if (in.slides && s.state == Spot::kNothing && !in.ride.blocked) {
                    if (!h.endAt[part][f])
                        h.endAt[part][f] = in.now;
                    ended[part][f] = true;
                    if (in.now < h.endAt[part][f] + kEndLooks)
                        continue;
                }
                under[f].Put(out3, at, false);
            }
        }
        for (int part = 0; part < 2; ++part)
            for (int f = 0; f < 5; ++f)
                h.endAt[part][f] = ended[part][f] ? h.endAt[part][f] : 0;
        // (Across a gap no hand goes into no finger does either: that face goes on over it for them all.)
        for (int f = 0; f < 5 && in.ride.gap; ++f) {
            int kept = 0;
            for (int i = 0; i < under[f].count; ++i)
                if (std::fabs(Dot(under[f].of[i].n, base)) > 0.35f)
                    under[f].of[kept++] = under[f].of[i];
            under[f].count = kept;
        }
        // The laid hand's own place (its palm on the face, as flat as the arm lets it): its fingers are closed onto the surface there, however far off it still is.
        if (flat > 0.0f || h.haveLaid) {
            float rows[12], c[3], place[12];
            Rows(Share(Onto(down, into), h.wrist), rows);
            Turn(rows, centre, c);
            for (int i = 0; i < 3; ++i)
                rows[i * 4 + 3] = rest[i] + slid[i] + h.aside[i] - c[i];
            solid::Then(rows, raised, place);
            Set own;
            SeenFrom(whole, place, own);
            float off = NearestOf(cloud.x, cloud.y, cloud.z, h.fold.palms, own);
            for (int f = 0; f < 5; ++f)
                if (h.fold.first[f] > h.fold.base[f])
                    off = std::fmin(off, NearestOf(cloud.x + h.fold.base[f], cloud.y + h.fold.base[f], cloud.z + h.fold.base[f], h.fold.first[f] - h.fold.base[f], own));
            for (int f = 1; f < 5 && off > 0.0f; ++f) {
                // (No lower than its fingers' first parts can bend back for.)
                float along_[3], down2[3], across_[3], from_[12];
                const Q apart = About(rig.palm, kApart[f - 1] + (kApartPressed[f - 1] - kApart[f - 1]) * press);
                Turn(apart, rig.along[f], along_), Turn(apart, rig.down[f], down2), Turn(apart, rig.bend[f], across_);
                Columns(along_, down2, across_, rig.joint[f][0], from_);
                Set its, seen_;
                SeenFrom(whole, place, its);
                SeenFrom(its, from_, seen_);
                const FingerSkin& s = h.fold.finger[f];
                const float a = 0.8f * kKnuckleLeast * kDeg;
                off = std::fmin(off, NearestOf(s.x[0], s.y[0], s.z[0], s.count[0], seen_, std::cos(a), std::sin(a)));
            }
            off = std::fmin(off, kLower_);
            for (int i = 0; i < 3; ++i)
                place[i * 4 + 3] -= pal[i] * off;
            const float down_ = off > 0.0004f ? off - 0.0004f : 0.0f;
            h.low = h.haveLaid ? h.low + (down_ - h.low) * (1.0f - std::exp(-dt / 0.03f)) : down_ * (1.0f - std::exp(-dt / 0.03f));
            Laid now;
            float hangs[5] = {};
            for (int f = 0; f < 5; ++f) {
                SeenFrom(under[f].count ? under[f] : whole, place, own);
                if (f == 0)
                    now.thumbOut = SwingThumb(skin, h.fold, own, press, h.haveLaid ? &h.closed.thumbOut : nullptr),
                    now.thumbDown = PressThumb(skin, h.fold, own, now, press, h.haveLaid ? &h.closed.thumbDown : nullptr);
                else
                    hangs[f] = CloseFinger(h.fold, f, own, press, now.finger[f - 1], h.haveLaid ? h.closed.finger[f - 1] : nullptr);
            }
            h.closed = now;
            for (int way = 1; way >= -1; way -= 2)
                for (int f = way > 0 ? 2 : 3; f >= 1 && f < 5; f += way)
                    now.finger[f - 1][0] -= std::fmax(now.finger[f - 1][0] - now.finger[f - 1 - way][0] - kEven, 0.0f) * hangs[f];
            if (!h.haveLaid) {
                h.laid = now;
                h.haveLaid = true;
                h.rests = 0;
            } else {
                // Off the surface at once, onto it (or over an edge) eased.
                const float most = kJointStep * Rate(dt), k = 1.0f - std::exp(-dt / 0.035f);
                int bit = 1;
                const auto go = [&](float& was, float to) {
                    const float d = to - was;
                    if (d > kSettled)
                        h.rests &= ~bit;
                    if (d < 0.0f || !(h.rests & bit))
                        was += d < 0.0f ? std::fmax(d, -most) : std::fmin(d * k, most);
                    if (std::fabs(to - was) < 0.05f)
                        h.rests |= bit;
                    bit <<= 1;
                };
                for (int f = 0; f < 4; ++f)
                    for (int i = 0; i < 3; ++i)
                        go(h.laid.finger[f][i], now.finger[f][i]);
                go(h.laid.thumbOut, now.thumbOut);
                go(h.laid.thumbDown, now.thumbDown);
            }
        }
    } else {
        h.haveLaid = false;
    }
    if (h.haveLaid && h.low > 0.0f)
        Add(moved, pal, -h.low * lay * hold * (1.0f - Smooth(kSettle, kSettleFrom, height)), moved);
    Joints target, pose;
    if (h.haveLaid)
        LaidJoints(h.laid, press, target);
    for (int f = 0; f < 5; ++f)
        for (int i = 0; i < 3; ++i) {
            const float share = !h.haveLaid ? 0.0f : i == 0 ? facing * nearly * hold * openRoot[f] : flat * hold * open[f];
            pose.of[f][i] = share > 0.0f ? Between(real.of[f][i], target.of[f][i], share) : real.of[f][i];
        }

    // ---- Out of whatever the drawn hand would be in, by its skin: each finger gives way first, the hand is held out for the rest ----
    float glove[12];
    const auto placed = [&](const float* by) {
        float rows[12], c[3];
        Rows(turned, rows);
        Turn(rows, centre, c);
        for (int i = 0; i < 3; ++i)
            rows[i * 4 + 3] = centre[i] + by[i] - c[i];
        solid::Then(rows, raised, glove);
    };
    const float give = kSquash * press * flat;
    const auto bend = [&](int f, const Q* q) {
        float bones[3][12];
        FingerBones(f, q, bones);
        for (int d = 0; d < 3; ++d)
            moves.Put(rig.bone[f][d + 1], bones[d]);
        PoseSkin(skin, moves, h.fold.base[f], h.fold.last[f], cloud);
    };
    const auto depth = [&](int a, int b, const Set& s) { return -NearestOf(cloud.x + a, cloud.y + a, cloud.z + a, b - a, s); };
    // (How deep it is where it's placed: the palm with the knuckles' skin on it, the fingers, in the face; any of it in another wall.)
    const auto deepest = [&](float& palm, float& fingers, float* on, float& onDeep) {
        Set s;
        SeenFrom(whole, glove, s);
        palm = fingers = onDeep = 0.0f;
        if (whole.count)
            palm = std::fmax(depth(0, h.fold.palms, s), 0.0f);
        for (int f = 0; f < 5; ++f)
            if (whole.count && h.fold.first[f] > h.fold.base[f])
                palm = std::fmax(palm, depth(h.fold.base[f], h.fold.first[f], s));
        for (int f = 0; f < 5; ++f) {
            if (under[f].count) {
                SeenFrom(under[f], glove, s);
                const float in_ = depth(h.fold.first[f], h.fold.last[f], s) - (f == 0 ? std::fmax(give, kBall * flat) : give);
                if (!loose) {
                    fingers = std::fmax(fingers, in_);
                } else if (in_ > onDeep) {
                    // (Out of it the shortest way.)
                    float least = FLT_MAX;
                    for (int i = 0; i < s.count; ++i) {
                        Set one;
                        one.of[0] = s.of[i], one.of[0].fade = 0.0f, one.count = 1;
                        if (const float d = depth(h.fold.first[f], h.fold.last[f], one); d > 0.0f && d < least)
                            least = d, std::memcpy(on, under[f].of[i].n, 3 * sizeof(float));
                    }
                    onDeep = std::fmin(in_, least);
                }
            }
            for (int i = 0; i < walls[f].count; ++i) {
                Set one;
                one.of[0] = walls[f].of[i], one.count = 1;
                SeenFrom(one, glove, s);
                float o = depth(h.fold.base[f], h.fold.last[f], s);
                if (f == 2)
                    o = std::fmax(o, depth(0, h.fold.palms, s));
                if (o > onDeep)
                    onDeep = o, std::memcpy(on, one.of[0].n, 3 * sizeof(float));
            }
        }
    };
    float push[3] = {};
    bool gives = false, bent = false;
    const bool there = h.have && hold > 0.0f;
    float palm = 0.0f, fingers = 0.0f, on[3] = {}, onDeep = 0.0f, out1 = 0.0f, out2 = 0.0f;
    if (there) {
        for (int f = 0; f < 5; ++f)
            bend(f, pose.of[f]);
        PoseSkin(skin, moves, 0, h.fold.palms, cloud);  // (the palm's own skin goes a little with the fingers)
        placed(moved);
        deepest(palm, fingers, on, onDeep);
    }
    const bool pushed = fingers > kGiveEnds || onDeep > kGiveEnds;
    bool giving = false;
    for (const Give& g : h.give)
        giving = giving || !g.None();
    Joints last = pose;
    if (pushed || giving) {
        float openAll = 0.0f;
        for (int f = 1; f < 5; ++f)
            openAll += 0.25f * open[f];
        const float room = kGiveOne + (kGiveAll - kGiveOne) * Smooth(0.25f, 1.0f, openAll);
        const auto held = [&](float d) { return in.ride.thin ? d : d - room * (1.0f - std::exp(-d / room)); };  // (at something thin the fingers stay as they are)
        out1 = std::fmax(palm, held(fingers)), out2 = held(onDeep);
        if (there) {
            float by[3];
            for (int i = 0; i < 3; ++i)
                by[i] = moved[i] + (pal[i] * out1 + on[i] * out2) * hold;
            placed(by);
        }
        ++h.frame;
        for (int f = 0; f < 5; ++f) {
            Give want;
            if (there && holds && !in.ride.thin && (under[f].count || walls[f].count)) {
                Set all = under[f], own;
                for (int i = 0; i < walls[f].count; ++i)
                    if (all.count < Set::kMost)
                        all.of[all.count++] = walls[f].of[i];
                SeenFrom(all, glove, own);
                want = GiveWay(skin, h.fold, f, pose.of[f], open[f], own, f == 0 ? std::fmax(give, kBall * flat) : give, h.way[f], h.share[f], h.frame % 40 == static_cast<unsigned>(f) * 8u, moves, cloud);
            } else {
                h.way[f] = kStays, h.share[f] = 0.0f;
            }
            // Out of the way at once, back over some tenth of a second.
            const float k = 1.0f - std::exp(-dt / kGiveBack), least = 1.2f * Rate(dt);
            Give& g = h.give[f];
            const auto go = [&](float& was, float to) {
                const float d = to - was;
                if ((std::fabs(to) > std::fabs(was) && was * to >= 0.0f) || std::fabs(d) <= least)
                    was = to;
                else
                    was += d > 0.0f ? std::fmax(d * k, least) : std::fmin(d * k, -least);
            };
            for (int i = 0; i < 3; ++i)
                go(g.bend[i], want.bend[i]);
            go(g.side, want.side);
            if (g.None())
                continue;
            gives = true;
            Given(pose.of[f], f, g, last.of[f]);
        }
    }
    // Each joint's own part of it, no more than a step a frame.
    float table[handpose::kBones][12];
    std::memcpy(table, in.bones, sizeof(table));
    bool turned_[5] = {}, as = !(pushed || giving);  // (as: nothing's other than it was measured)
    for (int f = 0; f < 5; ++f) {
        bool some = false;
        for (int i = 0; i < 3; ++i) {
            const Q part = Limited(h.drawn ? h.joints.of[f][i] : Q{}, Unit(last.of[f][i] * Back(real.of[f][i])), kJointStep * Rate(dt));
            h.joints.of[f][i] = part;
            const bool turns = Degrees(part) > 0.002f;
            last.of[f][i] = turns ? Unit(part * real.of[f][i]) : real.of[f][i];
            some = some || turns;
        }
        turned_[f] = some;
        bool other = false;  // (than the one its skin was just measured with)
        for (int i = 0; i < 3 && !other; ++i)
            other = Degrees(last.of[f][i] * Back(pose.of[f][i])) > 0.02f;
        if (there && (other || ((pushed || giving) && (h.share[f] != 0.0f || !h.give[f].None()))))
            bend(f, last.of[f]), as = false;
    }
    if (there) {
        float more1 = palm, more2 = fingers, on2[3] = {on[0], on[1], on[2]}, more3 = onDeep;
        if (!as)
            PoseSkin(skin, moves, 0, h.fold.palms, cloud), deepest(more1, more2, on2, more3);  // (where it's placed with out1 and out2 in it, none where nothing pushes)
        more1 = std::fmax(more1, more2);
        for (int i = 0; i < 3; ++i)
            push[i] = (pal[i] * (out1 + more1) + on[i] * out2 + on2[i] * more3) * hold;
        solid::Clamped(push, 0.40f);
    }
    bool cut = false;
    {
        // (No more of its own in a frame than a step past what the real hand itself moved.)
        // (... but out of what it slides on at once: never in it for a smoother way.)
        const float most = (h.drawn ? realStep : 0.0f) + kPlaceStep * Rate(dt) + (in.ride.blocked && in.ride.edges && !h.slide.begun ? std::fmax(Length(push) - h.pushedBy, 0.0f) : 0.0f) +
                           (in.slides && !in.ride.blocked && Length(h.slide.speed) > palmslide::kWalks ? std::fmax(palmslide::kFreeSpeed * dt, palmslide::kFreeShare * Rate(dt) * solid::Apart(h.at, world)) : 0.0f);  // (walking on with it: at the hand again soon)
        float d[3];
        for (int i = 0; i < 3; ++i) {
            moved[i] += push[i];
            d[i] = world[i] + moved[i] - (h.drawn ? h.at[i] : world[i] + in.plain[i]);
        }
        if (const float l = Length(d); l > most) {
            cut = true;
            for (int i = 0; i < 3; ++i)
                moved[i] += d[i] * (most / l - 1.0f);
            // (The hand can't be out of it yet, a fist made on a wall: its fingers close no faster than it makes room.)
            if (there && h.drawn) {
                placed(moved);
                for (int f = 0; f < 5; ++f) {
                    if (!under[f].count)
                        continue;
                    Set own;
                    SeenFrom(under[f], glove, own);
                    const Joints whole_ = last;
                    const auto in_ = [&](float share) {
                        for (int i = 0; i < 3; ++i)
                            last.of[f][i] = share >= 1.0f ? whole_.of[f][i] : Between(h.shown.of[f][i], whole_.of[f][i], share);
                        return RoomOf(skin, h.fold, f, last.of[f], own, moves, cloud) < -(give + kGiveStarts);
                    };
                    if (!in_(1.0f))
                        continue;
                    float low = 0.0f, high = 1.0f;
                    for (int i = 0; i < 4; ++i) {
                        const float mid = 0.5f * (low + high);
                        (in_(mid) ? high : low) = mid;
                    }
                    in_(low);
                    for (int i = 0; i < 3; ++i)
                        h.joints.of[f][i] = Unit(last.of[f][i] * Back(real.of[f][i]));
                    turned_[f] = true;
                }
            }
        }
    }
    if (!cut && h.hold >= 1.0f)
        h.slide.begun = false;  // (it was in there as this began: out of it by now)
    if (there && in.ride.sides && !h.slide.begun && (walks || in.ride.thin || (!in.ride.round && (in.ride.edges || (in.ride.blocked && cut))))) {
        // (Whatever the rest made of it: no skin deeper than a squashed palm's in what it slides on, out to as far as that goes round its edges.)
        Set solid_;
        for (int k = 0; k < in.ride.sides; ++k)
            solid_.Put(in.ride.side[k].n, in.ride.side[k].p, false);
        for (int f = 0; f < 5; ++f)
            bend(f, last.of[f]);
        PoseSkin(skin, moves, 0, h.fold.palms, cloud);
        for (int turn = 0; turn < 6; ++turn) {
            placed(moved);
            Set s;
            SeenFrom(solid_, glove, s);
            float worst = kInMost, way[3];
            int by = -1, at = 0;
            TurnBack(glove, pal, way);
            for (int i = 0; i < h.fold.last[4]; ++i) {
                float in_ = FLT_MAX;
                int of = -1;
                for (int k = 0; k < s.count && in_ > worst; ++k)
                    if (const float d = -(s.of[k].n[0] * cloud.x[i] + s.of[k].n[1] * cloud.y[i] + s.of[k].n[2] * cloud.z[i] + s.of[k].d); d < in_)
                        in_ = d, of = k;
                if (in_ > worst && of >= 0)
                    worst = in_, by = of, at = i;
            }
            if (by < 0)
                break;
            // (Out before the palm's own face, or the shortest way where that's far shorter: a fingertip round its edge.)
            float out_ = FLT_MAX;
            for (int k = 0; k < s.count; ++k)
                if (const float along = Dot(s.of[k].n, way); along > 0.05f)
                    out_ = std::fmin(out_, -(s.of[k].n[0] * cloud.x[at] + s.of[k].n[1] * cloud.y[at] + s.of[k].n[2] * cloud.z[at] + s.of[k].d) / along);
            const bool own = out_ < 2.0f * worst;
            Add(moved, own ? pal : solid_.of[by].n, (own ? out_ : worst) - kInMost + 0.0001f, moved);
        }
    }
    for (int f = 0; f < 5; ++f) {
        if (!turned_[f])
            continue;
        bent = true;
        // (What the real table has that its joints alone don't make, a hair: kept.)
        float made[3][12], own[3][12];
        FingerBones(f, last.of[f], made), FingerBones(f, real.of[f], own);
        for (int d = 0; d < 3; ++d) {
            const int b = rig.bone[f][d + 1];
            for (int i = 0; i < 3; ++i)
                made[d][i * 4 + 3] += in.bones[b][i * 4 + 3] - own[d][i * 4 + 3];
            std::memcpy(table[b], made[d], sizeof(table[b]));
        }
    }
    const float pushedBy = Length(push);
    Add(push, pal, -Dot(push, pal), h.aside);
    h.height = height, h.tilt = tilt, h.flat = flat * hold, h.press = press, h.pushedBy = pushedBy, h.gives = gives;
    // ---- What came of it ----
    const float coming = h.have ? -Dot(in.velocity, base) : 0.0f;
    const bool touches = h.have && holds && ((lay > 0.5f && height <= kSettle) || pushedBy > 0.0005f || gives || (hisFloor && in.lift > 0.0f && height < 0.02f));
    if (!h.have || height > 0.015f + reach || h.latched)
        h.clear = true;
    if (touches && !h.on && h.clear && h.offFor > 0.15f && Fine(in.velocity, 3)) {
        out.landed = true, h.clear = false;
        out.landSpeed = std::fmax(std::fmax(coming, h.downWas), 0.0f);
    }
    if (touches)
        h.on = true, h.offFor = 0.0f;
    else if (!h.have || !holds || height > 0.03f + reach || (lay > 0.5f && height > 0.03f))
        h.on = false, h.offFor += dt;
    h.downWas = coming;
    const bool any = solid::Apart(moved, in.plain) > 2e-6f || Degrees(turned) > 0.002f || bent;
    if (!any) {
        h.drawn = false;
        h.aside[0] = h.aside[1] = h.aside[2] = 0.0f;
        h.turned = Q{};
        h.moved[0] = h.moved[1] = h.moved[2] = 0.0f;
        h.joints = Joints{};
        return;
    }
    h.drawn = true;
    h.shown = last;
    h.turned = turned;
    std::memcpy(h.moved, moved, sizeof(moved));
    for (int i = 0; i < 3; ++i)
        h.at[i] = world[i] + moved[i];
    placed(moved);
    if (!Fine(glove, 12) || !Fine(&table[0][0], handpose::kBones * 12)) {
        Forget(h);
        return;
    }
    std::memcpy(out.glove, glove, sizeof(glove));
    std::memcpy(out.bones, table, sizeof(table));
    out.set = true;
}

// Where it's at a ladder's bars or a tripod's legs: aside, no skin of it in them (palmbar.h).
inline void AtBars(Hand& h, const HandIn& in, HandOut& out) {
    if (!in.slides || !in.bones || !in.skin) {
        h.bar = palmbar::State{};
        return;
    }
    palmbar::Bars bars;
    palmbar::Make(h.bars, in.origin, in.palm, in.now, bars);
    if (!bars.count && !(Length(h.bar.off) > 0.0f))
        return;
    float glove[12];
    std::memcpy(glove, out.set ? out.glove : in.glove, sizeof(glove));
    if (!out.set)
        glove[7] += in.lift;
    const float(*bones)[12] = out.set ? out.bones : in.bones;
    float x[kPointsMost], y[kPointsMost], z[kPointsMost];
    int n = 0;
    for (int i = 0; i < in.skin->count && n < kPointsMost && bars.count; ++i) {
        float q[3], w[3];
        Skinned(in.skin->points[i], bones, q);
        Place(glove, q, w);
        x[n] = w[0], y[n] = w[1], z[n++] = w[2];
    }
    palmbar::Step(h.bar, bars, x, y, z, n, in.ride.went, solid::Seconds(in.dt));
    if (!(Length(h.bar.off) > 1e-6f))
        return;
    for (int i = 0; i < 3; ++i)
        glove[i * 4 + 3] += h.bar.off[i];
    std::memcpy(out.glove, glove, sizeof(glove));
    if (!out.set)
        std::memcpy(out.bones, in.bones, sizeof(out.bones));
    out.set = true;
}
// All of it, one after the other: what solidrun's frame and the tests call.
inline void Frame(Hand& h, HandIn& in, HandOut& out) {
    h.slides = h.past.keeps = in.slides;
    Slide(h, in);
    Step(h, in, out);
    struct Last {  // (beside a ladder's bars and the like last of all: palmbar.h)
        Hand& h;
        const HandIn& in;
        HandOut& out;
        ~Last() { AtBars(h, in, out); }
    } last{h, in, out};
    if (!in.slides || out.set || !in.bones || !(Length(in.slid) > 1e-6f))
        return;
    // (Nothing of its own to it, but not where the real hand is: on its way back there.)
    std::memcpy(out.glove, in.glove, sizeof(out.glove));
    out.glove[7] += in.lift;
    std::memcpy(out.bones, in.bones, sizeof(out.bones));
    out.set = true;
}

// How many rays a hand gets this frame, each of them some ten microseconds on the game's own thread: at a face four, three with the other hand at one too. With no face
// yet three once something was met near it (the solid world's own two rays from this hand, or one of these), one while it's moved, one in three frames when it's still.
inline int Rays(Hand& h, const HandIn& in, bool both) {
    ++h.turn;
    if (h.have)
        return both ? 3 : 4;
    if (!in.open || !in.skin)
        return 0;
    if (!(Length(in.velocity) > 0.08f))
        return h.turn % 3 == 0 ? 1 : 0;
    bool met = (in.seen[0].have && in.seen[0].hit) || (in.seen[1].have && in.seen[1].hit);
    for (int i = 0; i < kPlaces && !met; ++i)
        met = h.spot[i].state == Spot::kMet && Fresh(h.spot[i], in.now);
    return met ? 3 : in.slides && Length(in.velocity) > 1.1f ? 2 : 1;  // (he walks: what he comes to must be known before he's there)
}

// ... and what palmslide.h asks for besides: whether the way from the drawn palm to the real one is free, the edge ahead, the face the back of the hand is turned to.
inline void SlideRays(Hand& h, const HandIn& in, const float* lead, float (*at)[3], float (*seg)[2][3], float* want) {
    const palmslide::State& s = h.slide;
    if (!s.haveWas)
        return;
    float x[3], n[3];
    for (int i = 0; i < 3; ++i)
        x[i] = static_cast<float>(s.at[i] - in.origin[i]), n[i] = in.ride.have ? in.ride.n[i] : 0.0f;
    const float* real = in.palm;
    // (A bar it's at: is it there still?)
    for (int turn = 0, old = -1; turn < palmbar::kPoints; ++turn) {
        if (h.bars.Lately(turn, in.now) && in.now > h.bars.at[turn] + (h.bars.moves[turn] ? 150u : 1000u) && (old < 0 || h.bars.at[turn] < h.bars.at[old])) {
            float q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = h.bars.p[turn][k] - static_cast<float>(in.origin[k]);
            if (solid::Apart(q, real) > 0.20f)
                continue;
            old = turn;
            Add(q, h.bars.n[turn], 0.05f, seg[kStillAt][0]);
            Add(q, h.bars.n[turn], -0.02f, seg[kStillAt][1]);
            std::memcpy(at[kStillAt], q, sizeof(at[0]));
            want[kStillAt] = 3.0f;
        }
    }
    {
        // (What may be a bar: is it thin? A picture or two, all of them at once.)
        bool which[palmbar::kAsks];
        float rays[palmbar::kAsks][2][3], place[3];
        if (palmbar::Asks(h.bars, in.origin, real, in.now, which, rays, place))
            for (int k = 0; k < palmbar::kAsks; ++k)
                if (which[k]) {
                    std::memcpy(seg[kThinAt + k], rays[k], sizeof(rays[k]));
                    std::memcpy(at[kThinAt + k], place, sizeof(at[0]));
                    want[kThinAt + k] = 5.0f;
                }
    }
    if (h.bars.asks) {
        // (Which way does it go? A little beside where it was met, one way and the other in turn.)
        const float* m = h.bars.askWay;
        float e[3], up[3] = {0.0f, 1.0f, 0.0f};
        if (std::fabs(m[1]) > 0.8f)
            up[0] = 1.0f, up[1] = 0.0f;
        Add(up, m, -Dot(up, m), up);
        Unit(up);
        Cross(m, up, e);
        const int turn = static_cast<int>(h.turn % 4u);
        float q[3];
        Add(h.bars.ask, turn & 1 ? up : e, turn & 2 ? 0.035f : -0.035f, q);
        Add(q, m, 0.05f, seg[kStillAt][0]);
        Add(q, m, -0.03f, seg[kStillAt][1]);
        std::memcpy(at[kStillAt], q, sizeof(at[0]));
        want[kStillAt] = 6.0f;
    }
    float a[3], way[3];
    if (s.blocked) {
        // (From the palm as it's drawn: another wall can keep that further off than where it's bound.)
        for (int i = 0; i < 3; ++i)
            a[i] = h.at[i] - static_cast<float>(in.origin[i]);
        if (!h.drawn || solid::Apart(a, x) > 0.25f)
            std::memcpy(a, x, sizeof(a));
        Add(a, n, std::fmax(0.03f - Dot(n, a) + Dot(n, x), 0.0f), a);
    } else {
        for (int i = 0; i < 3; ++i)
            a[i] = static_cast<float>(s.safe[i] - in.origin[i]);
    }
    Less(real, a, way);
    if (const float l = Unit(way); l > 0.02f && !(s.fresh && l > 0.34f) && (s.blocked ? in.ride.depth > 0.015f : !s.sees)) {
        float side[3] = {way[1], way[2], way[0]};
        Add(side, way, -Dot(side, way), side);
        Unit(side);
        const float aside = s.misses % 3 == 0 ? 0.0f : s.misses % 3 == 1 ? kBeside : -kBeside;
        Add(a, side, aside, seg[kPullAt][0]);
        Add(real, way, palmslide::kPullOn, seg[kPullAt][1]);
        Add(seg[kPullAt][1], side, aside, seg[kPullAt][1]);
        std::memcpy(at[kPullAt], real, sizeof(at[0]));
        want[kPullAt] = s.misses || s.off ? 6.0f : s.blocked ? 1.6f : 3.0f;
        if (s.blocked && s.misses && !(Length(s.speed) > palmslide::kWalks)) {
            float tips[3], across[3];
            FingersOf(in, tips), Cross(s.faced, tips, across);
            const float *dir[4] = {across, across, tips, tips}, by[4] = {palmslide::kSideRoom, -palmslide::kSideRoom, palmslide::kTipRoom, -palmslide::kHeelRoom};
            for (int k = 0; k < 4; ++k) {
                std::memcpy(seg[kRoomAt + k][0], a, sizeof(at[0]));
                Add(real, dir[k], by[k], seg[kRoomAt + k][1]);
                std::memcpy(at[kRoomAt + k], real, sizeof(at[0]));
                want[kRoomAt + k] = s.sideAt[k] && in.now < s.sideAt[k] + 100 ? 0.0f : 8.0f;
            }
        }
    }
    if (s.blocked) {
        // (What's round it and wasn't met for a while: another wall it stopped at, a crevice's sides. One of them in turn.)
        for (int turn = 0; turn < 6; ++turn) {
            const int i = h.looks;
            float d[3], q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]);
            Less(a, q, d);
            const unsigned long long old = h.past.moves[i] ? kPastMoves - 100 : kPastLooks;
            bool looks = h.past.Lately(i, in.now) && Dot(h.past.n[i], s.n) < 0.94f && in.now > h.past.at[i] + old && Dot(d, d) < 0.35f * 0.35f && Dot(d, h.past.n[i]) > 0.15f * Length(d);
            for (int k = 0; k < Past::kMost && looks; ++k) {
                float o[3];
                Less(h.past.p[k], h.past.p[i], o);
                looks = !(h.past.at[k] > h.past.at[i] + 200 && Dot(h.past.n[k], h.past.n[i]) > 0.999f && std::fabs(Dot(o, h.past.n[i])) < 0.0015f && Dot(o, o) < 0.10f * 0.10f);
            }
            if (looks) {
                const float l = Unit(d);
                std::memcpy(seg[kStillAt][0], a, sizeof(at[0]));
                Add(a, d, -l - 0.03f, seg[kStillAt][1]);
                std::memcpy(at[kStillAt], q, sizeof(at[0]));
                want[kStillAt] = 1.2f;
                break;
            }
            h.looks = (h.looks + 1) % Past::kMost;
        }
    }
    // (He walks, or the hand's quick: what it comes to, from the real palm and from the drawn one, now from their middles, now from where the fingers are.)
    if (const float speed = Length(s.speed); speed > palmslide::kWalks) {
        float go[3], tip[3];
        Add(s.speed, s.speed, 1.0f / speed - 1.0f, go);
        Less(TheRig().joint[2][3], in.skin->centre, tip);
        Turn(in.glove, tip, tip);
        const float share[4] = {0.0f, 0.55f, 0.0f, 0.95f}, on = std::fmin(speed * solid::Seconds(in.dt) * 6.0f, 0.55f) + 0.12f;
        for (int k = 0; k < (s.blocked ? 2 : 1); ++k) {
            float b[3];
            Add(k ? x : real, tip, share[(h.turn / 2u) % 4u], b);
            if (k)
                Add(b, n, 0.03f - std::fmin(Dot(tip, n) * share[(h.turn / 2u) % 4u], 0.0f), b);
            Add(b, go, -0.05f, seg[kSoonAt + k][0]);
            Add(b, go, on, seg[kSoonAt + k][1]);
            std::memcpy(at[kSoonAt + k], b, sizeof(at[0]));
            want[kSoonAt + k] = s.blocked ? k ? 1.6f : 1.0f : 4.0f;
        }
    }
    if (!in.ride.have)
        return;
    const bool void_ = !s.blocked && h.height >= 0.03f && h.height < 0.14f && h.spot[kPalmAt].state == Spot::kNothing;  // (nothing under a palm that's there soon: a gap?)
    if (h.height < 0.03f || void_) {
        // The way it goes along the face; a still one looks round it in turn.
        float along[3];
        Add(lead, n, -Dot(lead, n), along);
        const float goes = Unit(along);
        if (goes < 0.0015f) {
            const float* m = in.glove;
            const int turn = static_cast<int>(h.turn / (void_ ? 2u : 5u)) % 4;
            for (int i = 0; i < 3; ++i)
                along[i] = (turn & 1 ? m[i * 4] : m[i * 4 + 1]) * (turn & 2 ? -1.0f : 1.0f);
            Add(along, n, -Dot(along, n), along);
            if (!(Unit(along) > 0.3f))
                for (int i = 0; i < 3; ++i)
                    along[i] = m[i * 4 + 2];
            Add(along, n, -Dot(along, n), along);
            Unit(along);
        }
        float q[3];
        Add(x, n, -kSideUnder, q);
        Add(q, along, 0.10f + std::fmin(goes, 0.10f), seg[kEdgeAt][0]);
        Add(q, along, void_ ? -palmslide::kAcross : -0.02f, seg[kEdgeAt][1]);
        std::memcpy(at[kEdgeAt], x, sizeof(at[0]));
        want[kEdgeAt] = void_ ? 3.0f : in.ride.round ? (goes < 0.0015f ? 0.05f : 0.6f) : goes < 0.0015f ? 0.15f : 1.8f;
        // (One was met from inside: down just past it, is there nothing?)
        float nearest = 0.50f;
        for (int i = 0; i < Past::kMost; ++i) {
            if (h.past.sure[i] || !h.past.Known(i, in.now))
                continue;
            float to[3], d[3];
            const float c = Dot(h.past.n[i], n);
            if (c > palmslide::kEven || c < -0.5f)
                continue;
            for (int k = 0; k < 3; ++k)
                d[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]) - x[k];
            Add(h.past.n[i], n, -c, to);
            const float sine = Unit(to), e = Dot(d, h.past.n[i]) / std::fmax(sine, 0.05f);
            if (e < -0.03f || std::fabs(e) >= nearest)
                continue;
            nearest = std::fabs(e);
            float over[3];
            Add(d, n, -Dot(d, n), over);
            Add(over, to, -Dot(over, to), over);
            solid::Clamped(over, 0.05f);  // (across from the palm, no further along the edge than it was met)
            Add(x, to, e + 0.02f, at[kEdgeAt]);
            Add(at[kEdgeAt], over, 1.0f, at[kEdgeAt]);
            Add(at[kEdgeAt], n, kPastUp, seg[kEdgeAt][0]);
            Add(at[kEdgeAt], n, -kPastDown, seg[kEdgeAt][1]);
            want[kEdgeAt] = h.past.down[i] ? 0.0f : 3.0f;
            Add(at[kEdgeAt], to, 0.004f - 0.02f, at[kAcrossAt]);
            Add(at[kAcrossAt], n, -0.008f, seg[kAcrossAt][0]);
            Add(seg[kAcrossAt][0], to, palmslide::kAcross, seg[kAcrossAt][1]);
            want[kAcrossAt] = h.past.across[i] ? 0.0f : 3.0f;
        }
    }
    // (Out before a side of what's near, as at the mouth of a gap: is there another across from it, closer than a hand has room between them?)
    if (!s.blocked && h.height < 0.14f && !(want[kAcrossAt] > 0.0f)) {
        float nearest = palmslide::kAcross;
        for (int i = 0; i < Past::kMost; ++i) {
            if (h.past.across[i] || !h.past.Known(i, in.now) || std::fabs(Dot(h.past.n[i], n)) > 0.35f)
                continue;
            float d[3], q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = h.past.p[i][k] - static_cast<float>(in.origin[k]), d[k] = real[k] - q[k];
            const float off = Dot(d, h.past.n[i]);
            if (off < -0.005f || off >= nearest || Dot(d, d) > 0.25f * 0.25f)
                continue;
            nearest = off;
            std::memcpy(at[kAcrossAt], q, sizeof(at[0]));
            Add(q, h.past.n[i], 0.004f, seg[kAcrossAt][0]);
            Add(q, h.past.n[i], palmslide::kAcross, seg[kAcrossAt][1]);
            want[kAcrossAt] = 5.0f;
        }
    }
    if (s.blocked && in.ride.depth > 0.02f && Dot(s.faced, n) < 0.966f) {
        Add(real, s.faced, std::fmin(in.ride.depth * 1.6f + 0.12f, 0.80f), seg[kBackAt][0]);
        std::memcpy(seg[kBackAt][1], real, sizeof(at[0]));
        std::memcpy(at[kBackAt], real, sizeof(at[0]));
        want[kBackAt] = 1.0f;
    }
}

// The rays for the next frames, the longest waited for first, most of them: added to ask (the world), the count back. After Step, the same frame.
inline int Ask(Hand& h, const HandIn& in, int side, ground::Segment* ask, int count, int room, int most) {
    if (!in.open || !in.skin || !in.bones || !h.haveWas || most <= 0)
        return count;
    const Rig& rig = TheRig();
    const Skin& skin = *in.skin;
    // From the hand as Step just took it; one that lies there and only trembles (less than the skin sticks) keeps looking at the very same points.
    float from[12];
    std::memcpy(from, h.glove, sizeof(from));
    {
        float is[3], was[3], turned = 0.0f;
        for (int i = 0; i < 12; ++i)
            if (i % 4 != 3)
                turned = std::fmax(turned, std::fabs(h.glove[i] - h.lookedFrom[i]));
        Place(h.glove, skin.centre, is), Place(h.lookedFrom, skin.centre, was);
        for (int i = 0; i < 3; ++i)
            was[i] += static_cast<float>(h.lookedOrigin[i] - in.origin[i]);
        if (h.looked && h.have && h.lay > 0.95f && turned < 0.0175f && solid::Apart(is, was) < 0.0015f) {
            std::memcpy(from, h.lookedFrom, sizeof(from));
            for (int i = 0; i < 3; ++i)
                from[i * 4 + 3] += static_cast<float>(h.lookedOrigin[i] - in.origin[i]);
        } else {
            std::memcpy(h.lookedFrom, h.glove, sizeof(h.lookedFrom)), h.looked = true;
            for (int i = 0; i < 3; ++i)
                h.lookedOrigin[i] = in.origin[i];
        }
    }
    float down[3], centre[3];
    Turn(from, skin.down, down);
    Unit(down);
    Place(from, skin.centre, centre);
    float at[kPlaces][3] = {}, out[kPlaces][3] = {}, seg[kPlaces][2][3];
    float want[kPlaces] = {};
    // Where the hand will be when the answer's here.
    float lead[3];
    for (int i = 0; i < 3; ++i)
        lead[i] = in.velocity[i] * solid::Seconds(in.dt) * 3.0f;
    if (!Fine(lead, 3))
        lead[0] = lead[1] = lead[2] = 0.0f;
    solid::Clamped(lead, in.slides ? 0.30f : 0.08f);  // (he runs with a hand on a wall: a picture is 8 cm then)
    {
        // Out of the palm itself, whatever's known.
        for (int i = 0; i < 3; ++i)
            seg[kProbeAt][0][i] = centre[i] - down[i] * kProbeBack, seg[kProbeAt][1][i] = centre[i] + down[i] * kProbeOn + lead[i];
        std::memcpy(at[kProbeAt], centre, sizeof(centre));
        want[kProbeAt] = h.have ? 0.35f : 1.0f;
    }
    if (h.have) {
        float n[3], p[3], into[3], foot[3], along[3], d[3];
        const bool rides = in.slides && h.rode;
        std::memcpy(n, rides ? h.pal : h.n, sizeof(n));
        for (int i = 0; i < 3; ++i)
            p[i] = (rides ? h.seat : h.p)[i] - static_cast<float>(in.origin[i]), into[i] = -n[i];
        const float rolled = rides ? std::sqrt(std::fmax(1.0f - Dot(h.pal, h.n) * Dot(h.pal, h.n), 0.0f)) : 0.0f;  // (over an edge either side falls away from the palm)
        Add(lead, n, -Dot(lead, n), along);
        Add(along, h.aside, 1.0f, along);  // (held off another wall: under it where it's drawn)
        Less(centre, p, d);
        Add(centre, n, -Dot(d, n), foot);
        // The laid hand's place, or the hand as it is where it won't be laid.
        const bool lies = h.lay > 0.3f;
        const Q all = lies ? Onto(down, into) : Q{};
        float rows[12], c[3], place[12];
        Rows(all, rows);
        Turn(rows, centre, c);
        for (int i = 0; i < 3; ++i)
            rows[i * 4 + 3] = foot[i] + along[i] - c[i];
        solid::Then(rows, from, place);
        const auto under = [&](int k, const float* bind, const float* way, float often) {
            float x[3], q[3];
            Place(place, bind, x);
            Less(x, p, q);
            Add(x, n, -Dot(q, n), at[k]);
            if (way) {
                Turn(place, way, q);
                Add(q, n, -Dot(q, n), out[k]);
                Unit(out[k]);
            }
            Add(at[k], n, kRayUp, seg[k][0]);
            Add(at[k], n, (k >= kTipAt && k < kMidAt ? -kTipDown : -kRayDown) - 0.10f * rolled, seg[k][1]);
            want[k] = often;
            if (const Spot& s = h.spot[k]; s.ended) {
                // (Nothing there: the next a little aside, the way the hand goes, a still one's once to one hand and once to the other; soon while it isn't sure.)
                float a[3], b[3];
                const float* o = way ? out[k] : nullptr;
                for (int i = 0; i < 3; ++i)
                    a[i] = o ? o[i] : place[i * 4];
                Add(a, n, -Dot(a, n), a);
                Unit(a);
                Cross(n, a, b);
                for (const float* side : {a, b}) {
                    const float goes = Dot(lead, side);
                    const float by = (std::fabs(goes) > 0.001f ? goes < 0.0f : s.aside & 1) ? -kBeside : kBeside;
                    for (int e = 0; e < 2; ++e)
                        Add(seg[k][e], side, by, seg[k][e]);
                }
                if (s.state == Spot::kMet)
                    want[k] = 2.0f * often;
            }
        };
        under(kPalmAt, skin.centre, nullptr, 3.0f);
        float heel[3], way[3];
        Less(rig.joint[2][0], armik::kWrist, way);
        Unit(way);
        Add(skin.centre, way, -0.045f, heel);
        under(kHeelAt, heel, nullptr, 0.8f);
        Joints laid;
        LaidJoints(h.haveLaid ? h.laid : Laid{}, h.press, laid);
        for (int f = 0; f < 5; ++f) {
            if (!lies) {
                // (Not laid: under the finger where it is.)
                float tip[3], mid[3], way[3];
                Place(in.bones[rig.bone[f][3]], rig.joint[f][3], tip);
                Place(in.bones[rig.bone[f][2]], rig.joint[f][1], mid);
                Less(tip, rig.joint[f][0], way);
                under(kTipAt + f, tip, way, 1.4f);
                if (f > 0)
                    under(kMidAt + f - 1, mid, way, 0.8f);
                continue;
            }
            // (The finger as it would lie straight: from its knuckle on along the face.)
            float tip[3], mid[3], w[3], q[3];
            Q straight = f == 0 ? laid.of[0][0] : About(rig.palm, kApart[f - 1]);
            Less(rig.joint[f][3], rig.joint[f][0], w);
            Turn(straight, w, q);
            Add(rig.joint[f][0], q, f == 0 ? 0.92f : 0.96f, tip);
            Add(rig.joint[f][0], q, 0.50f, mid);
            under(kTipAt + f, tip, q, 1.6f);
            if (f > 0)
                under(kMidAt + f - 1, mid, q, 1.1f);
        }
        // Back under the edge a finger hangs over, at the side below it: the first finger past one from the thumb on, and the last.
        int first = -1, last = -1;
        for (int f = 0; f < 5; ++f) {
            const Spot& s = h.spot[kTipAt + f];
            if (!Fresh(s, in.now))
                continue;
            bool past = s.state == Spot::kNothing;
            if (s.state == Spot::kMet) {
                float q[3];
                for (int i = 0; i < 3; ++i)
                    q[i] = s.point[i] - static_cast<float>(in.origin[i]) - foot[i];
                past = Dot(q, n) < -kLower;
            }
            if (past)
                first = first < 0 ? f : first, last = f;
        }
        for (int k = 0; k < 2; ++k) {
            const int f = k == 0 ? (first == 0 && last > 0 ? 1 : first) : last;
            if (f < 0 || (k == 1 && last == (first == 0 && last > 0 ? 1 : first) && !(first == 0 && last > 0)))
                continue;
            const int g = k == 1 && f == last && first == 0 && last > 0 && last == 1 ? 0 : f;
            const float* o = out[kTipAt + g];
            float x[3];
            Add(at[kTipAt + g], n, -kSideUnder, x);
            Add(x, o, kSideOut, seg[kSideAt + k][0]);
            Add(x, o, -0.13f, seg[kSideAt + k][1]);
            std::memcpy(at[kSideAt + k], at[kTipAt + g], sizeof(at[0]));
            std::memcpy(out[kSideAt + k], o, sizeof(out[0]));
            want[kSideAt + k] = 2.2f;
        }
        // Along the face from the palm's middle, just over it, four ways, the way it goes the most: a step's side there, another wall. And down behind what they met: how high.
        {
            float x[3], w[3], o[4][3];
            Add(at[kPalmAt], n, kRoundUp, x);
            Less(rig.joint[2][3], rig.joint[2][0], w);
            Turn(place, w, o[0]);
            Less(rig.joint[1][0], rig.joint[4][0], w);
            Turn(place, w, o[1]);
            for (int k = 0; k < 2; ++k) {
                Unit(o[k]);
                Add(o[k], n, -Dot(o[k], n), o[k]);
                const bool lies_ = Unit(o[k]) > 0.3f;
                for (int i = 0; i < 3; ++i)
                    o[k + 2][i] = -o[k][i];
                want[kRoundAt + k] = want[kRoundAt + k + 2] = lies_ ? 0.3f : 0.0f;
            }
            want[kRoundAt] *= 1.5f;
            for (int k = 0; k < 4; ++k) {
                const int g = kRoundAt + k, t = kTopAt + k;
                std::memcpy(seg[g][0], x, sizeof(x));
                Add(x, o[k], kRoundReach[k], seg[g][1]);
                std::memcpy(at[g], at[kPalmAt], sizeof(at[0]));
                if (want[g] > 0.0f && Fine(in.velocity, 3))
                    want[g] += 1.5f * Within(Dot(in.velocity, o[k]) / 0.3f, 0.0f, 1.0f);
                const Spot& s = h.spot[g];
                if (s.state != Spot::kMet || !Fresh(s, in.now) || std::fabs(Dot(s.normal, n)) > 0.5f)
                    continue;
                float q[3];
                for (int i = 0; i < 3; ++i)
                    q[i] = s.point[i] - static_cast<float>(in.origin[i]);
                want[g] = std::fmax(want[g], 0.8f);
                Less(q, p, d);
                Add(q, n, -Dot(d, n), q);
                Add(q, s.normal, -0.012f, at[t]);
                Add(at[t], n, kStepMost, seg[t][0]);
                Add(at[t], n, -kRayDown, seg[t][1]);
                want[t] = 1.2f;
            }
        }
    }
    // Along each finger as it is, down either side of it: what it's pointed at.
    for (int f = 0; f < 5; ++f) {
        float tip[3], way[3], across[3];
        Place(in.bones[rig.bone[f][3]], rig.joint[f][3], tip);
        Turn(in.bones[rig.bone[f][3]], rig.bend[f], across);
        Less(tip, rig.joint[f][0], way);
        const float longWay = Unit(way);
        const bool laid = h.have && h.flat > 0.5f;
        for (int w = 0; w < 2; ++w) {
            const int k = kWayAt + 2 * f + w;
            float mid[3], a[3], b[3];
            Add(tip, across, w == 0 ? kWaySide : -kWaySide, mid);
            Add(mid, way, -std::fmin(longWay, 0.06f), a);
            Add(mid, way, 0.05f, b);
            Place(from, a, seg[k][0]);
            Place(from, b, seg[k][1]);
            Add(seg[k][1], lead, 1.0f, seg[k][1]);
            Place(from, tip, at[k]);
            want[k] = laid ? 0.0f : h.have ? 0.7f : f == 2 ? 0.35f : f == 1 ? 0.25f : 0.1f;
        }
    }
    // The way the hand goes, from its fingertips.
    if (const float speed = Length(in.velocity); Fine(in.velocity, 3) && speed > 0.08f && !(h.have && h.lay > 0.5f && h.height < kSettle)) {
        float way[3];
        for (int i = 0; i < 3; ++i)
            way[i] = in.velocity[i] / speed;
        for (int f = 0; f < 5; ++f) {
            float tip[3], back[3];
            Less(rig.joint[f][2], rig.joint[f][3], back);
            Add(rig.joint[f][3], back, 0.4f, tip);  // (in the middle of its last part)
            Place(in.bones[rig.bone[f][3]], tip, tip);
            Place(from, tip, at[kGoingAt + f]);
            Add(at[kGoingAt + f], way, -0.05f, seg[kGoingAt + f][0]);
            Add(at[kGoingAt + f], way, 0.03f + std::fmin(speed * solid::Seconds(in.dt) * 6.0f, 0.12f), seg[kGoingAt + f][1]);
            want[kGoingAt + f] = 1.1f;
        }
    }
    if (in.slides)
        SlideRays(h, in, lead, at, seg, want);
    for (int k = 0; k < most && count < room; ++k) {
        int best = -1;
        float score = 1.0f;  // (nothing asked for again in the very next frame but what's wanted most)
        for (int i = 0; i < kPlaces; ++i) {
            const float s = want[i] * static_cast<float>(h.spot[i].since < 60 ? h.spot[i].since : 60);
            if (want[i] > 0.0f && s > score && solid::Apart(seg[i][0], seg[i][1]) >= 0.02f && Fine(seg[i][0], 3) && Fine(seg[i][1], 3))  // (one too short has the whole fan refused)
                score = s, best = i;
        }
        if (best < 0)
            break;
        Spot& s = h.spot[best];
        s.since = 0;
        ground::Segment& g = ask[count++];
        for (int i = 0; i < 3; ++i) {
            g.from[i] = seg[best][0][i] + static_cast<float>(in.origin[i]);
            g.to[i] = seg[best][1][i] + static_cast<float>(in.origin[i]);
            s.askedFoot[i] = at[best][i] + static_cast<float>(in.origin[i]);
            s.askedOut[i] = out[best][i];
            s.askedBase[i] = !h.have ? 0.0f : in.slides && h.rode ? h.pal[i] : h.n[i];
        }
        g.flags = kRayFlags;
        // (sandbags, cardboard, shelves, counters: many have only the coarse shape; ground.cpp asks for both by itself, coarseshape.h)
        g.tag = static_cast<uint8_t>(kFirstTag + side * kPlaces + best);
    }
    return count;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The tap in the controller as the hand comes to lie on something: by how fast it came (0.1 m/s and under the least, 1.1 and over the most).
inline float Tap(float speed) {
    return 0.15f + 0.25f * Within((speed - 0.1f) / 1.0f, 0.0f, 1.0f);
}

// ---- The word: "palmflat 0/1 [log]", only where it starts its line. Without its line, the default ----
// It goes with the free hands' own stops at walls (solidwords.h) and brings them with it; but where the file says "solidhands 0" the hands are left as tracked, by this too.
struct Word {
    bool on = kOnByDefault, log = false;
    bool kept = false;  // asked for, and off by "solidhands 0"
};
inline bool Taken(const char* line, const char** rest = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "palmflat", 8) != 0 || (line[8] != 0 && line[8] != ' ' && line[8] != '\t' && line[8] != '\r' && line[8] != '\n'))
        return false;
    if (rest)
        *rest = line + 8;
    return true;
}
inline Word Read(const char* text) {
    Word w;
    bool said = false;  // a "solidhands" line
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        const char* rest = nullptr;
        if (Taken(line, &rest)) {
            w.on = true, w.log = false;  // (the word alone: on)
            for (; *rest && *rest != '\n'; ++rest) {
                if (*rest == '0')
                    w.on = false;
                if (std::strncmp(rest, "log", 3) == 0)
                    w.log = true;
            }
        }
        said = said || solidwords::WordOf(line, nullptr) == 1;
        line = end ? end + 1 : nullptr;
    }
    w.kept = w.on && said && !solidwords::Read(text).on.hands;
    w.on = w.on && !w.kept;
    return w;
}

}  // namespace palmflat
