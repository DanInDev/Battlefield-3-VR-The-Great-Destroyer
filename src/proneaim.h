#pragma once
// Aiming through the sights while lying down (weapon.txt "proneaim", on without a line; 0: the way before it, solid.h's alone): the ground stops the gun, but
// never takes it from the eye. The owner, 2026-12-23: "if you're like prone on the ground, make sure that the gun doesn't get in the way of like aiming down
// and looking through optics ... I could still sort of angle my gun into certain directions while laying flat on the floor." Seen in the game the same
// evening: his eye 0.29 m over a level road, the M416 with the M320 under it at that eye, head and hands turned down together: at 15 degrees the ground
// carried gun and gloves 6 cm straight up past the eye, at 25 degrees 17 cm, and the scope's picture was gone from 12 degrees on.
//
// With an eye at the sights the ground TURNS the drawn gun instead: about that eye, straight up, by the least angle that has every part of it out of the
// ground (its muzzle, a launcher and its grip, its magazine, the gloves on it). So the sights' line stays where it was to the eye, the gun goes to the
// sides, up and tilted exactly as the hands have it, and only lower than the ground lets it it doesn't go. What touches close under the eye, where a turn
// helps little, lifts it a little (kLiftScope with a magnified sight, whose glass scopeease.h keeps to the eye over so much; kLiftIrons with any other).
// What's left after that is a lift as before: nothing is ever left in the ground.
//
// And the view goes up with it (Prop): turned about an eye 29 cm over the ground, a gun with a launcher's grip 30 cm under its sights couldn't be aimed down at
// all. The eye, the gun and the hands come up together by what the gun needs, 10 cm at the most, as he'd prop himself up on his elbows.
//
// All of it is the DRAWN gun's, like a kick (hands.cpp): the gloves ride it, the look is written from its line, the bullets start on it and go along it.
// What judges the hands (a reload, a let-go) reads the gun as they hold it.
//
// STILL AS THE HANDS ARE. At 3.4 to 8.5 times a turn of 0.05 degrees is seen. Nothing here is smoothed that comes from the hands, so nothing lags; what is
// known of the ground is kept in the world (Ground: the places the rays met, each with its slope) and doesn't change while the same places are met again. A
// new place that says something else than those around it said comes in over a moment, a little slowly, much quickly (Settle).
//
// Pure, header only: floats in and out. src/proneaimrun.cpp runs it in the game before solid.h's own step, tools/proneaimtest.cpp in a made-up world, with
// the real guns' shapes.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <emmintrin.h>

#include "ground.h"
#include "handahead.h"
#include "solid.h"

namespace proneaim {

inline constexpr bool kOnByDefault = true;

inline constexpr float kClear = 0.005f;        // the gun this far over the ground (solid.h's kFloorSkin)
inline constexpr float kGloveClear = 0.003f;   // ... a glove
inline constexpr float kLead = 0.045f, kLeadMost = 0.12f;  // its rays go down so many seconds on by its own way besides, metres at the most
inline constexpr float kEarly = 0.07f, kGoes = 0.08f;  // what a place comes to in so many seconds it's over already, going faster than so many metres a second
inline constexpr float kRest = 0.002f;         // resting on the ground, it follows it and the hands only past so much either way: their trembling isn't in the picture
inline constexpr float kUnseen = 0.02f, kUnseenAll = 0.10f;       // what's so far behind that eye (a stock at the shoulder, aimed up) nobody can see: the ground lets it be, from the second on all of it
inline constexpr float kTurnMost = 50.0f * solid::kPi / 180.0f;
inline constexpr float kLiftScope = 0.022f, kLiftIrons = 0.003f;  // lifted so far at the most by what touches close under the eye
inline constexpr float kCloseAll = 0.22f, kCloseNone = 0.34f;     // ... close: this far before the eye (metres), and no more from here on
inline constexpr float kTurnFrom = 0.10f, kTurnAll = 0.22f;       // what's nearer than this before the eye turns nothing, from the second on all it needs
inline constexpr float kOver = 0.14f;          // seconds: from the ground's lift to this turn, as the eye comes to the sights, at the quickest
inline constexpr float kStepUp = 0.008f, kStepTurn = 1.85f * solid::kPi / 180.0f;  // ... and no faster than so far and so much a picture
inline constexpr float kLiftsFrom = 0.6f;      // from this share on what's still in the ground is lifted out by this alone (it knows more of it than solid.h's one ray a part); solid.h lifts what's left
inline constexpr float kNearFull = 0.09f, kNearNone = 0.15f;      // an eye this near the sights' line is at them; this far off, not
inline constexpr float kFaceFull = 0.13f, kFaceNone = 0.21f;      // ... with both hands on the gun, held up at the face
inline constexpr float kBehindFull = 0.75f, kBehindNone = 0.95f;  // ... and this far behind their rear
inline constexpr float kCloseTo = 0.40f;       // from here on in the ground's looked at and nothing more
inline constexpr float kWorkAt = 0.28f, kWorkOff = 0.45f;         // a hand at work this near the gun (a reload): the gun is where the hands hold it, the ground lifts it

inline float Smooth(float from, float to, float v) { return solid::Smooth(from, to, v); }

// ---- What's known of the ground, in the world ----
struct Spot {
    bool have = false;
    double at[3] = {};
    float slope[2] = {};        // its rise a metre along x and z
    float off = 0.0f;           // what it still says less than it is (Settle)
    unsigned long long seen = 0;
};
inline constexpr float kSame = 0.012f, kAgrees = 0.003f;   // met again: within so far across, and so far up
inline constexpr int kAskedMost = 12;                      // (three pictures' rays, on their way)
inline constexpr float kUnsure = 0.30f;                    // it may rise so much a metre from where it's known
inline constexpr float kReach = 0.25f;                     // what's further from every spot than this goes by the plane under him
inline constexpr float kBand = 0.35f;                      // (solid.h's kFloorBand: what's so far over or under that plane is his ground)
struct Ground {
    static constexpr int kMost = 128;
    Spot of[kMost];
    // The plane under him, for where no ray has been.
    bool have = false, guessed = false;
    double at[3] = {};
    float slope[2] = {};
};
inline float Plane(const Ground& g, double x, double z) {
    const float dx = solid::Within(static_cast<float>(x - g.at[0]), -2.5f, 2.5f), dz = solid::Within(static_cast<float>(z - g.at[2]), -2.5f, 2.5f);
    return static_cast<float>(g.at[1]) + g.slope[0] * dx + g.slope[1] * dz;
}
// The ground's height at a place across: the spots around it, the nearer ones far more; and a higher one right by it as it is, so an edge is never cut. None
// within kReach: the plane's. Look: the spots once a picture, from a place near by (so the floats are fine).
struct Look {
    int n = 0;
    float x[Ground::kMost + 4], z[Ground::kMost + 4], y[Ground::kMost + 4], sx[Ground::kMost + 4], sz[Ground::kMost + 4];  // (and four more, far off)
    bool have = false;
    float plane = 0.0f, slope[2] = {}, most = 0.0f;  // (most: the furthest any spot is over the plane: what's higher than that over it needs no look)
    double at[3] = {};
};
inline float PlaneOf(const Look& l, float x, float z) {
    return l.have ? l.plane + l.slope[0] * solid::Within(x, -2.5f, 2.5f) + l.slope[1] * solid::Within(z, -2.5f, 2.5f) : -FLT_MAX;
}
inline void Gather(const Ground& g, const double at[3], Look& l) {
    l.n = 0, l.have = g.have, l.most = 0.0f;
    std::memcpy(l.at, at, sizeof(l.at));
    if (g.have)
        l.plane = static_cast<float>(g.at[1] - at[1]) + g.slope[0] * static_cast<float>(at[0] - g.at[0]) + g.slope[1] * static_cast<float>(at[2] - g.at[2]), l.slope[0] = g.slope[0], l.slope[1] = g.slope[1];
    for (const Spot& s : g.of) {
        if (!s.have)
            continue;
        const int n = l.n;
        l.x[n] = static_cast<float>(s.at[0] - at[0]), l.z[n] = static_cast<float>(s.at[2] - at[2]), l.y[n] = static_cast<float>(s.at[1] - at[1]) - s.off;
        if (l.x[n] * l.x[n] + l.z[n] * l.z[n] > 4.0f)
            continue;
        l.sx[n] = s.slope[0], l.sz[n] = s.slope[1];
        l.most = std::fmax(l.most, l.y[n] - PlaneOf(l, l.x[n], l.z[n]) + 0.10f * (std::fabs(l.sx[n] - l.slope[0]) + std::fabs(l.sz[n] - l.slope[1])));
        ++l.n;
    }
    for (int i = l.n; i < l.n + 4; ++i)
        l.x[i] = l.z[i] = 1e6f, l.y[i] = l.sx[i] = l.sz[i] = 0.0f;
}
inline float Height(const Look& l, float x, float z, bool* known = nullptr) {
    // (Four at a time: it's asked some hundred times a picture.)
    const __m128 px = _mm_set1_ps(x), pz = _mm_set1_ps(z), reach = _mm_set1_ps(kReach * kReach), per = _mm_set1_ps(1.0f / (kReach * kReach)), least = _mm_set1_ps(-0.10f), most = _mm_set1_ps(0.10f), one = _mm_set1_ps(1.0f),
                 grain = _mm_set1_ps(0.0001f), by = _mm_set1_ps(0.05f * 0.05f);
    __m128 sums = _mm_setzero_ps(), weights = _mm_setzero_ps();
    float high = -FLT_MAX;
    for (int i = 0; i < l.n; i += 4) {
        const __m128 dx = _mm_sub_ps(px, _mm_loadu_ps(l.x + i)), dz = _mm_sub_ps(pz, _mm_loadu_ps(l.z + i)), square = _mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dz, dz)), in = _mm_cmple_ps(square, reach);
        if (!_mm_movemask_ps(in))
            continue;
        const __m128 y = _mm_add_ps(_mm_loadu_ps(l.y + i), _mm_add_ps(_mm_mul_ps(_mm_loadu_ps(l.sx + i), _mm_min_ps(_mm_max_ps(dx, least), most)), _mm_mul_ps(_mm_loadu_ps(l.sz + i), _mm_min_ps(_mm_max_ps(dz, least), most))));
        const __m128 n = _mm_div_ps(one, _mm_add_ps(square, grain)), rim = _mm_sub_ps(one, _mm_mul_ps(square, per)), w = _mm_and_ps(in, _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(n, n), n), _mm_mul_ps(rim, rim)));
        sums = _mm_add_ps(sums, _mm_mul_ps(w, y)), weights = _mm_add_ps(weights, w);
        if (const int right = _mm_movemask_ps(_mm_cmplt_ps(square, by))) {
            float ys[4], squares[4];
            _mm_storeu_ps(ys, y), _mm_storeu_ps(squares, square);
            for (int k = 0; k < 4; ++k)
                if (right & (1 << k))
                    high = std::fmax(high, ys[k] - 0.004f - 0.3f * Smooth(0.03f, 0.05f, std::sqrt(squares[k])));
        }
    }
    float four[4];
    _mm_storeu_ps(four, sums);
    const float sum = four[0] + four[1] + four[2] + four[3];
    _mm_storeu_ps(four, weights);
    const float weight = four[0] + four[1] + four[2] + four[3];
    if (known)
        *known = weight > 0.0f;
    // (Far from any: over to the plane's, none of it once a spot is near.)
    const float plane = PlaneOf(l, x, z);
    if (!(weight > 0.0f))
        return plane;
    const float far_ = l.have ? 1e3f : 0.0f;  // (as a spot some 32 cm off would)
    return std::fmax((sum + (l.have ? far_ * plane : 0.0f)) / (weight + far_), high);
}
// A ray down met it here (or nothing: a hole). The one met longest ago makes room.
inline void Met(Ground& g, const double at[3], const float slope[2], unsigned long long now) {
    int same = -1, room = -1;
    float nearest = kSame * kSame;
    unsigned long long oldest = ~0ull;
    for (int i = 0; i < Ground::kMost; ++i) {
        const Spot& s = g.of[i];
        if (!s.have) {
            room = i, oldest = 0;
            continue;
        }
        const float dx = static_cast<float>(at[0] - s.at[0]), dz = static_cast<float>(at[2] - s.at[2]), square = dx * dx + dz * dz;
        if (square < nearest)
            nearest = square, same = i;
        if (s.seen < oldest)
            oldest = s.seen, room = i;
    }
    if (same >= 0) {
        Spot& s = g.of[same];
        const float says = static_cast<float>(s.at[1] - at[1]) + s.slope[0] * static_cast<float>(at[0] - s.at[0]) + s.slope[1] * static_cast<float>(at[2] - s.at[2]);
        if (std::fabs(says) < kAgrees) {
            s.seen = now;
            return;  // (as it was, to the bit)
        }
        room = same;
    }
    if (room < 0)
        return;
    bool known = false;
    Look near_;
    Gather(g, at, near_);
    const float was = Height(near_, 0.0f, 0.0f, &known);
    Spot n;
    n.have = true;
    std::memcpy(n.at, at, sizeof(n.at));
    n.slope[0] = slope[0], n.slope[1] = slope[1];
    n.off = known && std::fabs(was) < 1.0f ? -was : 0.0f;  // (it begins as what was thought there)
    n.seen = now;
    g.of[room] = n;
}
// Each spot on its way to what it is: a few millimetres so slowly that no picture shows it (the gun's own 5 mm are meanwhile between), more at once.
inline constexpr float kCreep = 0.012f, kLittle = 0.004f, kQuick = 0.045f;
inline void Settle(Ground& g, float dt) {
    const float creep = kCreep * dt, quick = 1.0f - std::exp(-dt / kQuick);
    for (Spot& s : g.of) {
        if (!s.have || s.off == 0.0f)
            continue;
        const float much = std::fmax(std::fabs(s.off) - kLittle, 0.0f) * quick + creep, left = std::fabs(s.off) - much;
        s.off = left > 0.0f ? std::copysign(left, s.off) : 0.0f;
    }
}

// ---- One picture ----
inline constexpr int kPointsMost = 192;
struct In {
    float dt = 0.0f;
    unsigned long long now = 0;             // milliseconds
    bool live = false;                      // he lies, a gun in hand, his way into the world known, nothing of the game's own going on
    bool gap = false;                       // pictures went by without this: everything afresh
    float pose[12] = {};                    // the gun as the hands hold it (its space -> the head's): never as this moved it, nor as a kick did
    float toWorld[12] = {};                 // the head's space -> the world less origin
    double origin[3] = {};
    float eyes[2][3] = {};                  // both eyes in the gun's space
    float line[3] = {}, slope = 0.0f, rearZ = 0.0f;  // its sights' line: a point of it, its fall a metre toward the muzzle, its rear along z
    bool both = false;                      // both hands hold it
    bool magnified = false;                 // through a magnified glass
    float works = FLT_MAX;                  // how far off the gun a hand at work is (metres)
    float aligned = 0.0f;                   // solid.h's Aligned: an eye along the sights
    float falls = 0.0f;                     // how far the view (Prop) comes down till this picture's drawn: toWorld is from before that (metres)
    bool lies = true;                       // he lies on the ground (no more: it's let go of over a moment)
    int n = 0;
    float at[kPointsMost][3] = {}, round[kPointsMost] = {};  // its places that may touch, and the gloves' on it (its space), each with how far round it: kClear for the gun's own (under 0: none there now)
};
struct Out {
    float share = 0.0f;                     // how far the ground turns instead of lifting (0: nothing of this, to the bit; 1 all of it)
    float leaves = 0.0f;                    // how much of its own lift solid.h leaves to this (its FrameIn::propped): all of it only at the whole share, on the way there it still lifts what's in
    float angle = 0.0f, axis[3] = {};       // the turn (radians), about the eye, and its way in the head's space
    float about[3] = {};                    // that eye (the head's space)
    float turn[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};  // ... as rows, the head's space -> itself: before the drawn gun's pose
    float lift = 0.0f;                      // and straight up (metres)
    float up[3] = {};                       // ... in the head's space
    // For the log and the rays.
    int touch = -1;                         // the place that turned or lifted it the most
    float at = 0.0f;                        // the view's (Prop): an eye right at the sights (not over them, whatever holds the gun), him lying, whatever a hand's at (a reload: the view stays)
    float need = -FLT_MAX;                  // ... and how far all of it would have to come up, held as the hands have it (metres; under 0: so far over)
    float eyeSinks = 1.0f;                  // how much of solid.h's kFloorEye there still is: none while he lies on ground that's known, a hand at a reload or not, coming and going so that nothing drops
    float asked = 0.0f;                     // how far under the ground the gun is as the hands have it (metres)
};
struct State {
    Ground ground;
    float map[12] = {};                     // the room -> the world less mapOrigin, as last known, and when
    int mapOrigin[3] = {};
    unsigned long long mapAt = 0;
    float share = 0.0f;
    float eyeSinks = 1.0f;
    int touch = -1;
    float angle = 0.0f;                     // the last picture's whole turn: where this one's is looked for first
    bool held = false;                      // ... it was turned or lifted at all; the drawn gun's way up then, as the hands had it, and what it was lifted
    float way = 0.0f, hands = 0.0f, lift = 0.0f;
    double handsY = 0.0;
    float drawn[kPointsMost][3] = {}, was[kPointsMost][3] = {};  // its places as drawn (the world less origin), this picture's and the last's
    double origin[3] = {}, originWas[3] = {};
    bool none[kPointsMost] = {}, gone[kPointsMost] = {};  // (a glove's that isn't on it; ... or wasn't the picture before)
    int drawnN = 0, wasN = 0, wayN = 0;
    float going[kPointsMost][2] = {};       // how fast each goes across (metres a second), over the last few pictures
    double askedAt[kAskedMost][2] = {};
    unsigned askedN = 0;
    bool close = false;                     // an eye so near the sights that the ground's worth knowing (its rays)
    float dt = 0.0f;
    int turn = 0;
};

// Where the head's space lies in the world this picture, before solid.h's own step has worked it out (from the very same: its Room, a copy of it stepped); him
// crawling, where he'll be in it (handahead.h). Not known for a moment (a wrong pair of a picture and a head): the last known, kMapFor at the most.
inline constexpr unsigned long long kMapFor = 200;
inline bool Map(State& s, const solid::World& w, const solid::FrameIn& f, float toWorld[12], double origin[3]) {
    solid::Room r = f.gap ? solid::Room{} : w.room;
    solid::StepRoom(r, f.seenFrom, f.seenOrigin, f.fromHead, f.headPose, f.dt);
    if (r.jumped || f.gap)
        s.mapAt = 0, s.ground = Ground{};
    if (r.have) {
        std::memcpy(s.map, r.toWorld, sizeof(s.map));
        std::memcpy(s.mapOrigin, r.origin, sizeof(s.mapOrigin));
        s.mapAt = f.now;
    } else if (!s.mapAt || f.now > s.mapAt + kMapFor) {
        return false;
    }
    float now[12];
    solid::Then(s.map, f.headPose, now);
    std::memcpy(toWorld, now, sizeof(now));
    if (r.have)
        handahead::Ahead(r, f.headPose, now, f.dt, toWorld);
    for (int i = 0; i < 3; ++i)
        origin[i] = s.mapOrigin[i];
    return solid::Fine(toWorld, 12);
}

// How much an eye is at the sights, or (face) the gun up at the face (0 to 1).
inline float At(const In& in, const float* eye, bool face) {
    if (!solid::Fine(eye, 3))
        return 0.0f;
    const float y = in.line[1] - in.slope * (eye[2] - in.line[2]), off = std::hypot(eye[0] - in.line[0], eye[1] - y), behind = in.rearZ - eye[2];
    return (1.0f - Smooth(face ? kFaceFull : kNearFull, face ? kFaceNone : kNearNone, off)) * Smooth(-0.04f, 0.0f, behind) * (1.0f - Smooth(kBehindFull, kBehindNone, behind));
}

inline void Turned(const float* axis, float angle, const float* about, float* m) {
    const float c = std::cos(angle), s = std::sin(angle), k = 1.0f - c, x = axis[0], y = axis[1], z = axis[2];
    const float r[9] = {c + x * x * k, x * y * k - z * s, x * z * k + y * s, y * x * k + z * s, c + y * y * k, y * z * k - x * s, z * x * k - y * s, z * y * k + x * s, c + z * z * k};
    for (int i = 0; i < 3; ++i) {
        m[i * 4] = r[i * 3], m[i * 4 + 1] = r[i * 3 + 1], m[i * 4 + 2] = r[i * 3 + 2];
        m[i * 4 + 3] = about[i] - (r[i * 3] * about[0] + r[i * 3 + 1] * about[1] + r[i * 3 + 2] * about[2]);
    }
}

// The same turn in the gun's own space, for the aim (a quaternion as recoil.h's: x y z w): the gun as it was drawn, then this.
inline void OwnTurn(const float* drawn, const float* axis, float angle, float turn[4]) {
    float own[3];
    solid::TurnBack(drawn, axis, own);
    const float s = std::sin(0.5f * angle);
    turn[0] = turn[1] = turn[2] = 0.0f, turn[3] = 1.0f;
    if (!solid::Fine(own, 3) || !std::isfinite(s))
        return;
    for (int i = 0; i < 3; ++i)
        turn[i] = own[i] * s;
    turn[3] = std::cos(0.5f * angle);
}

inline Out Step(State& s, const In& in) {
    Out o;
    const float dt = solid::Seconds(in.dt);
    s.dt = dt;
    if (in.gap)
        s = State{}, s.dt = dt;
    const bool fine = in.live && in.n > 0 && in.n <= kPointsMost && solid::Fine(in.pose, 12) && solid::Fine(in.toWorld, 12) && solid::Fine(in.line, 3) && solid::Fine(&in.at[0][0], in.n * 3) &&
                      std::isfinite(in.slope) && std::isfinite(in.rearZ);
    Settle(s.ground, dt);
    s.wasN = s.drawnN;
    std::memcpy(s.was, s.drawn, sizeof(s.was));
    std::memcpy(s.originWas, s.origin, sizeof(s.originWas));
    s.drawnN = 0;
    s.close = false;
    if (!fine) {
        s.share = 0.0f, s.touch = -1, s.angle = 0.0f, s.held = false, s.eyeSinks = 1.0f;
        return o;
    }
    std::memcpy(s.origin, in.origin, sizeof(s.origin));
    const float at[2] = {At(in, in.eyes[0], in.both), At(in, in.eyes[1], in.both)}, most = std::fmax(at[0], at[1]);
    const float wants = in.lies ? most * Smooth(kWorkAt, kWorkOff, in.works) : 0.0f;
    for (const float (&e)[3] : in.eyes)
        s.close = s.close || (solid::Fine(e, 3) && std::hypot(e[0] - in.line[0], e[1] - (in.line[1] - in.slope * (e[2] - in.line[2]))) < kCloseTo);
    s.close = s.close || s.share > 0.0f;
    const float was = s.eyeSinks;
    const float much = kStepUp * solid::Within(dt * 72.0f, 0.5f, 2.0f) / (solid::kFloorEye * std::fmax(std::isfinite(in.aligned) ? in.aligned : 1.0f, 0.01f));
    s.eyeSinks = solid::Within(in.lies && s.ground.have ? 0.0f : 1.0f, was - much, was + much);
    o.eyeSinks = s.eyeSinks;
    o.at = in.lies ? std::fmax(At(in, in.eyes[0], false), At(in, in.eyes[1], false)) : 0.0f;
    if (!s.close || (!in.lies && s.share <= 0.0f)) {
        s.share = 0.0f, s.touch = -1, s.angle = 0.0f, s.held = false;
        return o;
    }
    // The gun in the world, and the eye it's turned about: the one at the sights, between the two as one takes over from the other.
    float pose[12], eye[3] = {}, own[3] = {}, forward[3];
    solid::Then(in.toWorld, in.pose, pose);
    const float falls = std::isfinite(in.falls) ? solid::Within(in.falls, 0.0f, 0.02f) : 0.0f;
    pose[7] -= falls;
    const float w0 = at[0] * at[0] * at[0], w1 = at[1] * at[1] * at[1];
    const float* const nearest = in.eyes[at[1] > at[0] ? 1 : 0];
    for (int i = 0; i < 3; ++i)
        own[i] = w0 + w1 > 1e-6f ? (w0 * (w0 > 0.0f ? in.eyes[0][i] : 0.0f) + w1 * (w1 > 0.0f ? in.eyes[1][i] : 0.0f)) / (w0 + w1) : nearest[i];
    if (!solid::Fine(own, 3)) {
        s.share = 0.0f, s.touch = -1, s.angle = 0.0f, s.held = false;
        return o;
    }
    solid::Place(pose, own, eye);
    const float along[3] = {0.0f, -in.slope, 1.0f};
    solid::Turn(pose, along, forward);
    const float level = std::hypot(forward[0], forward[2]);
    // (Pointed straight up or down there's no way to turn it: the ground lifts it.)
    const float steep = Smooth(0.15f, 0.35f, level);
    const float f[2] = {level > 1e-4f ? forward[0] / level : 1.0f, level > 1e-4f ? forward[2] / level : 0.0f};
    // Each place from that eye: how far before it, how far under it, and to its side (which a turn leaves).
    struct Point {
        float ahead, up, x, z, round, turn, need, whole, along, soon;  // (along: before the eye along the gun itself; soon: how high the ground is where it'll be in kEarly)
    };
    Point p[kPointsMost];
    int which[kPointsMost], many = 0;
    float reach = 0.0f;
    const double about[3] = {in.origin[0] + static_cast<double>(eye[0]), in.origin[1] + static_cast<double>(eye[1]), in.origin[2] + static_cast<double>(eye[2])};
    Look look;
    Gather(s.ground, about, look);
    const float cap = in.magnified ? kLiftScope : kLiftIrons;
    for (int i = 0; i < in.n; ++i) {
        float q[3];
        solid::Place(pose, in.at[i], q);
        Point& t = p[i];
        const float d[3] = {q[0] - eye[0], q[1] - eye[1], q[2] - eye[2]};
        t.ahead = d[0] * f[0] + d[2] * f[1], t.up = d[1], t.x = d[0] - t.ahead * f[0], t.z = d[2] - t.ahead * f[1];
        t.soon = -FLT_MAX, t.whole = -FLT_MAX;
        t.round = in.round[i], t.along = in.at[i][2] - own[2];
        if (t.round >= 0.0f)
            reach = std::fmax(reach, t.ahead);
        // (Out of the ground's reach whatever it is there: passed by.)
        if (t.round >= 0.0f && look.have && t.up < look.plane + look.slope[0] * d[0] + look.slope[1] * d[2] + kBand + 0.10f)
            which[many++] = i;
    }
    if (s.wayN == in.n) {  // (what each is coming to, a kerb's face: over it before it's there)
        const float c = std::cos(s.angle), sn = std::sin(s.angle);
        for (int k = 0; k < many; ++k) {
            const float(&go)[2] = s.going[which[k]];
            const float v = std::hypot(go[0], go[1]);
            Point& t = p[which[k]];
            const float a = t.ahead * c - t.up * sn, y = t.up * c + t.ahead * sn, x = t.x + a * f[0], z = t.z + a * f[1];
            if (v <= kGoes || PlaneOf(look, x, z) + look.most + t.round - y < -0.05f)
                continue;
            const float much = std::fmin(kEarly, kLeadMost / v) * (1.0f - kGoes / v);
            t.soon = std::fmax(Height(look, x + 0.5f * much * go[0], z + 0.5f * much * go[1]), Height(look, x + much * go[0], z + much * go[1]));
        }
    }
    // How far a place is under the ground with the gun turned by angle (over it, below 0).
    const auto under = [&](const Point& t, float c, float sn) {
        const float a = t.ahead * c - t.up * sn, y = t.up * c + t.ahead * sn, x = t.x + a * f[0], z = t.z + a * f[1];
        if (const float most_ = PlaneOf(look, x, z) + look.most + t.round - y; most_ < -0.02f)
            return most_;  // (over all that's known there)
        const float h = std::fmax(Height(look, x, z), t.soon);
        return h > -100.0f ? h + t.round - y : -FLT_MAX;
    };
    const auto seen = [&](const Point& t) { return t.along < -kUnseen ? Smooth(kUnseen, kUnseenAll, -t.along) : 0.0f; };
    // The turn a place needs, by the ground where it is with the gun turned so.
    const auto needs = [&](Point& t, float c, float sn) {
        t.need = under(t, c, sn);
        const float far_ = std::hypot(t.ahead, t.up);
        if (far_ < 0.05f || !(t.need > -100.0f))
            return 0.0f;
        const float all = t.need + (t.up * c + t.ahead * sn) - t.up;
        const float gain = Smooth(kTurnFrom, kTurnAll, t.along) * std::fmax(all - cap * (1.0f - Smooth(kCloseAll, kCloseNone, t.along)), 0.0f);
        return gain > 0.0f ? std::asin(solid::Within((t.up + gain) / far_, -1.0f, 1.0f)) - std::atan2(t.up, t.ahead) : 0.0f;
    };
    // The least turn: each place's own by where the ground is under it as turned, the most of them, till that stands. All of them once, from the last picture's;
    // then those that came near it.
    float angle = s.angle;
    int by = -1, few[kPointsMost], fews = 0;
    for (int pass = 0; pass < 8 && many; ++pass) {
        const float c = std::cos(angle), sn = std::sin(angle);
        const int n = pass ? fews : many;
        const int* const of = pass ? few : which;
        float next = 0.0f;
        const int first = by;  // (the last pass's first: what asked for far less than that then isn't asked again)
        by = -1;
        if (pass && first >= 0 && (p[first].turn = needs(p[first], c, sn)) > next)
            next = p[first].turn, by = first;
        for (int k = 0; k < n; ++k)
            if (Point& t = p[of[k]]; !pass || (of[k] != first && t.turn > next - 0.01f))
                if ((t.turn = needs(t, c, sn)) > next)
                    next = t.turn, by = of[k];
        next = std::fmin(next, kTurnMost);
        const float moved = std::fabs(next - angle);
        angle = pass < 5 ? next : std::fmax(next, angle);  // (an edge that has it now on one side, now on the other: over it)
        if (!pass)
            for (int k = 0; k < many; ++k)
                if (Point& t = p[which[k]]; t.whole = t.need + (t.up * c + t.ahead * sn) - t.up, t.turn > next - 0.03f - moved || t.need > -0.02f - moved * std::fabs(t.ahead))
                    few[fews++] = which[k];
        if (moved < 2e-5f)
            break;
    }
    angle *= steep;
    s.angle = angle;
    // Resting there: as it was drawn, till that's kRest off (nearer 0 less, so it comes and goes from none). And an edge come upon at once is gone up over
    // quickly, not in one picture: no more than kStepTurn past what the hands turned.
    const float hands = std::atan2(forward[1], level), pictures = solid::Within(dt * 72.0f, 0.5f, 2.0f);
    if (s.held && by >= 0) {
        const float rest = std::fmin(kRest / std::fmax(p[by].ahead, 0.20f), angle);
        angle = solid::Within(s.way - hands, angle - rest, angle + rest);
    }
    if (s.held) {
        const float by_ = hands - s.hands, most_ = std::fmax(by_, 0.0f) + kStepTurn * pictures, least = std::fmin(by_, 0.0f) - kStepTurn * pictures;
        angle = std::fmax(solid::Within(hands + angle - s.way, least, most_) + s.way - hands, 0.0f);
    }
    s.way = hands + angle, s.hands = hands;
    // How far over to it: no faster than kOver, nor than the gun may go or turn by itself in a picture.
    const auto lifted = [&](float turn, int& at_) {
        const float c = std::cos(turn), sn = std::sin(turn);
        float most_ = 0.0f;
        at_ = -1;
        const bool all = s.share < 1.0f;  // (turned less than it wants to be, others than those may be the deepest)
        for (int k = 0; k < (all ? many : fews); ++k) {
            const int i = all ? which[k] : few[k];
            const Point& t = p[i];
            const float need = under(t, c, sn), let = seen(t) * s.share;
            const float up = need * (1.0f - let) - kRest * Smooth(kCloseAll, kCloseNone, t.along);
            if (up > most_)
                most_ = up, at_ = i;
        }
        return most_;
    };
    int lifts = -1;
    for (int k = 0; k < many; ++k)  // (by the turn it was looked at with first: whose need can't be the most isn't asked)
        if (const Point& t = p[which[k]]; seen(t) <= 0.0f && t.whole > o.need - 0.02f)
            o.need = std::fmax(o.need, under(t, 1.0f, 0.0f));
    if (o.need > -100.0f)
        o.need -= falls;  // (the view's own goes by where it's seen)
    o.asked = angle > 0.0f && by >= 0 ? std::fmax(under(p[by], 1.0f, 0.0f), 0.0f) : 0.0f;
    if (s.share != wants && many)  // (all of what the ground's lift is without this)
        for (int k = 0; k < many; ++k)
            o.asked = std::fmax(o.asked, under(p[which[k]], 1.0f, 0.0f));
    const float whole = s.share == wants ? 0.0f : lifted(angle, lifts);
    float step = dt / kOver;
    if (const float up = std::fabs(o.asked - whole); up > 1e-4f)
        step = std::fmin(step, 0.6f * kStepUp / up);
    if (angle > 1e-4f)
        step = std::fmin(step, std::fmin(kStepTurn, 1.3f * kStepUp / std::fmax(reach, 0.3f)) / angle);  // (the lift at a long gun's grip makes up for its muzzle's)
    s.share += solid::Within((s.ground.have ? wants : 0.0f) - s.share, -step, step);
    const float share = s.share, turned = angle * share;
    float lift = lifted(turned, lifts);
    const float c = std::cos(turned), sn = std::sin(turned);
    const double handsY = in.origin[1] + static_cast<double>(pose[7]);
    if (s.held && s.share >= 1.0f) {
        const float room = kStepUp * pictures + std::fabs(static_cast<float>(handsY - s.handsY));
        lift = std::fmax(solid::Within(lift, s.lift - room, s.lift + room), 0.0f);
    }
    s.held = true, s.lift = lift, s.handsY = handsY;
    o.asked = std::fmax(o.asked, lift);
    o.share = share;
    o.leaves = share * share, o.leaves *= o.leaves, o.leaves *= o.leaves, o.leaves *= o.leaves;  // (the 16th power: a fiftieth of the lift missing at the most)
    s.touch = turned > 0.0f && by >= 0 ? by : lifts;
    o.touch = s.touch;
    if (share > 0.0f) {
        o.lift = lift * std::fmin(share / kLiftsFrom, 1.0f);
        // Round the level way across the gun, so its muzzle comes up: its way ahead x up.
        const float axis[3] = {-f[1], 0.0f, f[0]}, up[3] = {0.0f, o.lift, 0.0f};
        o.angle = turned;
        solid::TurnBack(in.toWorld, axis, o.axis);
        solid::TurnBack(in.toWorld, up, o.up);
        solid::Place(in.pose, own, o.about);
        if (turned > 0.0f)
            Turned(o.axis, turned, o.about, o.turn);
        if (!solid::Fine(o.turn, 12) || !solid::Fine(o.up, 3))
            o = Out{}, s.share = 0.0f;
    }
    // Where each is drawn, for the rays (with no share: where the ground's lift will have it).
    s.drawnN = in.n;
    for (int i = 0; i < in.n; ++i) {
        const Point& t = p[i];
        s.gone[i] = s.wasN == in.n && s.none[i], s.none[i] = in.round[i] < 0.0f;
        const float a = t.ahead * c - t.up * sn;
        s.drawn[i][0] = eye[0] + t.x + a * f[0], s.drawn[i][1] = eye[1] + t.up * c + t.ahead * sn + lift - t.round, s.drawn[i][2] = eye[2] + t.z + a * f[1];
    }
    const float take = s.wayN == in.n && s.wasN == in.n ? 1.0f - std::exp(-dt / 0.05f) : 1.0f;
    for (int i = 0; i < in.n; ++i)
        for (int k = 0; k < 2; ++k) {
            const float v = s.wasN == in.n && dt > 1e-4f && !s.gone[i] && !s.none[i] ? static_cast<float>(static_cast<double>(s.drawn[i][k * 2] - s.was[i][k * 2]) + (s.origin[k * 2] - s.originWas[k * 2])) / dt : 0.0f;
            s.going[i][k] += (solid::Within(v, -4.0f, 4.0f) - s.going[i][k]) * take;
        }
    s.wayN = in.n;
    return o;
}

// ---- The view up with it ----
// Lying, his eye is some 30 cm over the ground, and a launcher's grip stands 30 cm under the sights: turned about that eye the gun couldn't be aimed down at
// all. A man lying so props himself up on his elbows. So does this: the eye, and the gun and the hands with it, up by what the gun needs to be where the hands
// point it, kPropMost at the most, and down again as they come up; the ground turns it for what's left. As a lean of his own head by so much would (headmove.h),
// so the shots and all that's seen are right with it. Only as far as nothing's over his head.
inline constexpr float kPropMost = 0.10f;      // metres
inline constexpr float kPropRest = 0.004f;     // it stays while what's needed is within so much of it
inline constexpr float kPropTake = 0.10f, kPropFastest = 0.45f, kPropGathers = 3.0f;  // seconds; metres a second; ... and a second more a second: it never starts nor stops with a jolt
inline constexpr float kOverHead = 0.16f;      // so much is left over the eye
inline constexpr float kUpLead = 0.55f, kUpLeadMost = 0.80f;  // crawling, there must be room where his eye is in so many seconds too, metres at the most: time to go down in
inline constexpr float kUpMoves = 0.08f;       // ... faster than so many metres a second
inline constexpr unsigned long long kUpKept = 900;  // ... and what was low there counts for so long (ms): he's not past it yet
struct Prop {
    float now = 0.0f, speed = 0.0f, goal = 0.0f;
    float room = 0.0f;                         // how far up there is room for (a ray up from his own eye; none till one has been)
    unsigned long long roomAt = 0;
    float ahead = kPropMost;                   // ... and where he's going, as long as it's kept
    unsigned long long aheadAt = 0;
    double eye[3] = {};                        // his eye the picture before, how fast it goes across
    bool haveEye = false;
    float going[2] = {};
    unsigned turn = 0;
};
// His eye's own way across the ground, for the ray where he's going. eye: the world's; have: it's known this picture.
inline void Going(Prop& p, const double eye[3], bool have, float dt) {
    dt = solid::Seconds(dt);
    const float by[2] = {static_cast<float>(eye[0] - p.eye[0]), static_cast<float>(eye[2] - p.eye[2])};
    const bool on = have && p.haveEye && dt > 1e-4f && std::hypot(by[0], by[1]) < 0.5f;  // (another place: afresh)
    for (int k = 0; k < 2; ++k)
        p.going[k] = on ? p.going[k] + (by[k] / dt - p.going[k]) * (1.0f - std::exp(-dt / 0.10f)) : 0.0f;
    p.haveEye = have;
    std::memcpy(p.eye, eye, sizeof(p.eye));
}
// need: Out's; seen: how far up the picture was the need goes by; share: Out's at.
inline float StepProp(Prop& p, float need, float seen, float share, float dt, unsigned long long now) {
    dt = solid::Seconds(dt);
    const float room = p.roomAt && now - p.roomAt < 1000 ? std::fmin(p.room, p.aheadAt && now - p.aheadAt < kUpKept ? p.ahead : kPropMost) : 0.0f, most = std::fmin(kPropMost, std::fmax(room, 0.0f)) * share;
    const float wants = need > -10.0f && std::isfinite(need) ? solid::Within(seen + need, 0.0f, most) : 0.0f;
    p.goal = wants <= 0.0f ? 0.0f : solid::Within(p.goal, wants - kPropRest, wants + kPropRest);
    p.goal = std::fmin(p.goal, most);
    // (As quick as it can still stop from.)
    const float left = p.goal - p.now, quick = std::fmin(std::fmin(std::fabs(left) / kPropTake, kPropFastest), std::sqrt(2.0f * kPropGathers * std::fabs(left)));
    p.speed += solid::Within(std::copysign(quick, left) - p.speed, -kPropGathers * dt, kPropGathers * dt);
    p.now = solid::Within(p.now + p.speed * dt, 0.0f, kPropMost);
    if (std::fabs(p.goal - p.now) < 1e-5f && std::fabs(p.speed) < 1e-3f)
        p.now = p.goal, p.speed = 0.0f;
    return p.now;
}
inline float Falls(const Prop& p, float dt) { return std::fmax(-p.speed, 0.0f) * solid::Seconds(dt); }
inline constexpr uint8_t kUpTag = 241, kUpAheadTag = 242;
// The ray up from his own eye (eye: the world's, less up, how far this has it up already); while he crawls every other one from where he's going.
inline bool AskUp(Prop& p, const double eye[3], float up, ground::Segment& out) {
    const float fast = std::hypot(p.going[0], p.going[1]);
    const bool ahead = fast > kUpMoves && std::isfinite(fast) && ++p.turn % 2;
    const float lead = ahead ? std::fmin(kUpLead, kUpLeadMost / fast) : 0.0f;
    for (int i = 0; i < 3; ++i)
        out.from[i] = out.to[i] = static_cast<float>(eye[i] + static_cast<double>(i == 1 ? 0.0f : lead * p.going[i / 2]));
    out.from[1] = static_cast<float>(eye[1] - static_cast<double>(up)), out.to[1] = out.from[1] + kPropMost + kOverHead;
    out.flags = solid::kWorldFlags, out.tag = ahead ? kUpAheadTag : kUpTag;
    return solid::Fine(out.from, 3) && solid::Fine(out.to, 3);
}
inline void AnswerUp(Prop& p, const ground::Segment& asked, const ground::SweepHit& hit, bool lost, unsigned long long at) {
    if ((asked.tag != kUpTag && asked.tag != kUpAheadTag) || lost)
        return;
    const float room = hit.hit && solid::Fine(hit.point, 3) ? hit.point[1] - asked.from[1] - kOverHead : kPropMost;
    if (asked.tag == kUpTag)
        p.room = room, p.roomAt = at;
    else if (room <= p.ahead || !p.aheadAt || at - p.aheadAt >= kUpKept)  // (less at once, more only once he's past what was lower)
        p.ahead = room, p.aheadAt = at;
}
// How far up the view is shown this build. fresh: the hands' frame has said (wish) lately; else down again by itself. scene: the camera is a scripted scene's,
// the game's own cut: none of it, at once, till that frame has begun again from none (cut, which it takes back).
inline float Shown(float was, float wish, bool fresh, bool scene, bool cut, float dt) {
    const float now = scene || cut ? 0.0f : fresh ? wish : std::fmax(was - 0.4f * dt, 0.0f);
    return std::isfinite(now) ? now : 0.0f;
}

// ---- Its rays: straight down at the ground, where the gun touches it, where that place is going, and the other low places in turn ----
inline constexpr uint8_t kTag = 240;       // (solid.h's are below 64, palmflat.h's up from there, seenplaces.h's 250)
inline constexpr int kRays = 4;
inline int Ask(State& s, ground::Segment* out, int most) {
    int n = 0;
    if (!s.ground.have || s.drawnN <= 0)
        return 0;
    const auto down = [&](float x, float z) {
        if (n >= most || n >= kRays)
            return;
        const double at[2] = {s.origin[0] + static_cast<double>(x), s.origin[2] + static_cast<double>(z)};
        const float plane = Plane(s.ground, at[0], at[1]);
        ground::Segment& g = out[n];
        g.from[0] = g.to[0] = static_cast<float>(at[0]), g.from[2] = g.to[2] = static_cast<float>(at[1]);
        g.from[1] = plane + kBand, g.to[1] = plane - kBand;
        g.flags = solid::kWorldFlags;
        g.tag = kTag;
        if (solid::Fine(g.from, 3) && solid::Fine(g.to, 3))
            s.askedAt[s.askedN++ % kAskedMost][0] = at[0], s.askedAt[(s.askedN - 1) % kAskedMost][1] = at[1], ++n;
    };
    const auto lead = [&](int i, float* v) {
        v[0] = v[1] = 0.0f;
        if (i >= s.wayN)
            return;
        for (int k = 0; k < 2; ++k)
            v[k] = s.going[i][k] * (kEarly + kLead);
        if (const float l = std::hypot(v[0], v[1]); l > kLeadMost)
            v[0] *= kLeadMost / l, v[1] *= kLeadMost / l;
    };
    // A place counts from 35 cm over the ground's band down.
    const auto low = [&](int i) {
        return s.origin[1] + static_cast<double>(s.drawn[i][1]) < static_cast<double>(Plane(s.ground, s.origin[0] + s.drawn[i][0], s.origin[2] + s.drawn[i][2])) + kBand;
    };
    ++s.turn;
    if (s.touch >= 0 && s.touch < s.drawnN) {
        const float* t = s.drawn[s.touch];
        float v[2];
        lead(s.touch, v);
        down(t[0], t[2]);
        if (std::hypot(v[0], v[1]) > 0.004f) {
            down(t[0] + v[0], t[2] + v[1]);
        } else {
            // (Held still: round it, so what's known there is known before it moves.)
            const float a = static_cast<float>(s.turn % 12) * (solid::kPi / 6.0f), r = s.turn / 12 % 2 ? 0.05f : 0.025f;
            down(t[0] + r * std::cos(a), t[2] + r * std::sin(a));
        }
    }
    // Then the places that could be in it soonest for all that's known: the least over the ground there, less so much for every metre to the nearest place met
    // (or asked just now).
    Look look;
    const double about[3] = {s.origin[0] + static_cast<double>(s.drawn[0][0]), s.origin[1] + static_cast<double>(s.drawn[0][1]), s.origin[2] + static_cast<double>(s.drawn[0][2])};
    Gather(s.ground, about, look);
    float at[kPointsMost][3], risk[kPointsMost];
    for (int i = 0; i < s.drawnN; ++i) {
        float v[2];
        lead(i, v);
        const float falls = i < s.wasN && s.dt > 1e-4f ? static_cast<float>(static_cast<double>(s.drawn[i][1] - s.was[i][1]) + (s.origin[1] - s.originWas[1])) * (2.0f * kLead / s.dt) : 0.0f;
        at[i][0] = s.drawn[i][0] - s.drawn[0][0] + v[0], at[i][2] = s.drawn[i][2] - s.drawn[0][2] + v[1], at[i][1] = s.drawn[i][1] - s.drawn[0][1] + solid::Within(falls, -0.10f, 0.0f);
        risk[i] = FLT_MAX;
        if (s.none[i] || at[i][1] - PlaneOf(look, at[i][0], at[i][2]) > look.most + 0.12f || !low(i))
            continue;
        __m128 near4 = _mm_set1_ps(kReach * kReach);
        for (int k = 0; k < look.n; k += 4) {
            const __m128 dx = _mm_sub_ps(_mm_set1_ps(at[i][0]), _mm_loadu_ps(look.x + k)), dz = _mm_sub_ps(_mm_set1_ps(at[i][2]), _mm_loadu_ps(look.z + k));
            near4 = _mm_min_ps(near4, _mm_add_ps(_mm_mul_ps(dx, dx), _mm_mul_ps(dz, dz)));
        }
        float four[4];
        _mm_storeu_ps(four, near4);
        float nearest = std::fmin(std::fmin(four[0], four[1]), std::fmin(four[2], four[3]));
        for (const double (&a)[2] : s.askedAt) {
            const float dx = at[i][0] + static_cast<float>(about[0] - a[0]), dz = at[i][2] + static_cast<float>(about[2] - a[1]);
            nearest = std::fmin(nearest, dx * dx + dz * dz);
        }
        nearest = std::sqrt(nearest);
        const float h = Height(look, at[i][0], at[i][2]);
        risk[i] = (h > -100.0f ? at[i][1] - h : 0.0f) - kUnsure * nearest - (nearest > 0.02f ? 0.0f : -0.02f);
    }
    while (n < kRays && n < most) {
        int pick = -1;
        for (int i = 0; i < s.drawnN; ++i)
            if (risk[i] < (pick < 0 ? kBand : risk[pick]))
                pick = i;
        if (pick < 0)
            break;
        down(s.drawn[0][0] + at[pick][0], s.drawn[0][2] + at[pick][2]);
        for (int i = 0; i < s.drawnN; ++i)
            if (std::hypot(at[i][0] - at[pick][0], at[i][2] - at[pick][2]) < 0.04f)
                risk[i] = FLT_MAX;
    }
    return n;
}
// One of a fan's answers (its own rays', and solid.h's down at the ground: every word of it counts).
inline void Answer(State& s, const ground::Segment& asked, const ground::SweepHit& hit, bool lost, unsigned long long at) {
    const bool own = asked.tag == kTag, down = own || (asked.tag >= solid::kUnder && asked.tag <= solid::kUnderLast) || asked.tag == solid::kFloor0 || asked.tag == solid::kFloor1;
    if (!down || lost || !s.ground.have || s.ground.guessed)
        return;
    double place[3];
    float slope[2] = {};
    const float way[3] = {asked.to[0] - asked.from[0], asked.to[1] - asked.from[1], asked.to[2] - asked.from[2]};
    if (hit.hit && solid::Stops(hit.what, hit.normal, way) && hit.normal[1] > solid::kFloorFace && solid::Fine(hit.point, 3)) {
        for (int i = 0; i < 3; ++i)
            place[i] = hit.point[i];
        if (std::fabs(static_cast<float>(place[1] - static_cast<double>(Plane(s.ground, place[0], place[2])))) > kBand + 0.01f)
            return;
        solid::SlopeOf(hit.normal, slope);
    } else if (own && !hit.hit) {  // (nothing so far down: a roof's edge)
        for (int i = 0; i < 3; ++i)
            place[i] = asked.to[i];
    } else {
        return;
    }
    Met(s.ground, place, slope, at);
}
// The plane under him, solid.h's newest (its Feet: the world's).
inline void Under(State& s, bool have, bool guessed, const float at[3], const float slope[2]) {
    Ground& g = s.ground;
    if (!have) {
        g = Ground{};
        return;
    }
    if (guessed && !g.guessed)
        g = Ground{};
    g.have = true, g.guessed = guessed;
    for (int i = 0; i < 3; ++i)
        g.at[i] = at[i];
    g.slope[0] = slope[0], g.slope[1] = slope[1];
}

// ---- The word: "proneaim 0/1/2" (2: the view stays where it is; its line taken out of the text; null: no file, the default) ----
inline int WordIn(char* text) {
    int on = kOnByDefault ? 1 : 0;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char* at = line + std::strspn(line, " \t");
        if (std::strncmp(at, "proneaim", 8) == 0 && (at[8] == 0 || at[8] == ' ' || at[8] == '\t' || at[8] == '\r' || at[8] == '\n')) {
            char rest[32] = {};
            const size_t keep = n - static_cast<size_t>(at + 8 - line);
            std::memcpy(rest, at + 8, keep < sizeof(rest) - 1 ? keep : sizeof(rest) - 1);
            int v = 1;
            std::sscanf(rest, "%d", &v);
            on = v < 0 ? 0 : v;
            for (size_t i = 0; i < n; ++i)
                if (line[i] != '\r')
                    line[i] = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return on;
}

}  // namespace proneaim
