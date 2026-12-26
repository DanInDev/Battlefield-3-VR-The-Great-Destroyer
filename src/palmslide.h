#pragma once
// Where a free hand's palm is on what it touches: a point that goes WITH the real palm ALONG the surface and never through it, round every edge and corner,
// whoever moved (the hand, his body, the thing itself). weapon.txt "handslide 1", on without a line; docs/research/palm-slide.md. Pure, header only.
// src/palmflat.h lays the hand's skin and fingers down round this point; tools/handslidetest.cpp runs both in a made-up world.
//
// Before this the face was chosen anew each picture from the real palm, which is INSIDE the thing by then: a millimetre decided between two sides, and at a
// garage pillar's cut corner the palm snapped from the one to the other, 43 degrees at once.
//
//   - The point: each picture from where it was towards where the real palm says, over the surface as the rays know it, stopped by every face between.
//   - What says where on it: the faces that meet there, each by how far the real palm is in past it and by how the real hand is turned. Alone, a face has it
//     right before the real palm. By an edge the next face has its say, so the point comes to the edge and goes round it as the hand goes, not all at once.
//   - The palm's turn: by how near the edge the point is and by how the real hand is turned; at the edge it lies on the edge itself.
//   - Another wall stops it (an inner corner, a crevice), and it goes on along both.
//   - It lets go only where the way is free: the real palm out before the face, or a ray from the drawn palm to the real one that meets nothing. Never by depth.
//   - A face he isn't in front of any more (he walked past a door frame) doesn't hold it: it goes to the face his arm meets first, or to the hand.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "solid.h"

namespace palmslide {

// ---- The default: a repair of the flat hand (weapon.txt "palmflat 1"), on with it without a line; "handslide 0": as before ----
inline constexpr bool kOnByDefault = true;

inline constexpr float kLook = 0.30f;         // points of the surface counted, so near the palm (metres)
inline constexpr float kHoldsOver = 0.12f;    // a face holds this far round the places it was met at
inline constexpr float kOneFace = 0.9995f, kOneOff = 0.0012f;  // points of one plane: within 1.8 degrees and this of each other
inline constexpr float kEven = 0.978f;        // faces less than 12 degrees apart: a map's triangles, something round: no edge between them
inline constexpr float kFlatOver = 0.012f;   // a flat face was met at places further apart than this, towards its edge
inline constexpr float kUnder = 0.003f;       // "no point of the one stands out before the other": but for so much
inline constexpr float kBeside = 0.25f;       // how much a face says by its nearness alone, whatever way the hand is turned
inline constexpr float kFurther0 = 1.0f, kFurther1 = 3.0f;  // a face has all its say where the palm is no further in past it than past the nearest and the first of that, none from the second on
inline constexpr float kRollPer = 14.0f;      // the palm rolls over an edge by so many degrees a centimetre
inline constexpr float kRollLeast = 0.030f;   // ... over no less than this
inline constexpr float kRollOwn = 0.012f;     // ... sooner or later by this, as the real hand is turned
inline constexpr float kRope = 0.0025f, kRopeTurn = 1.5f;   // a hand that only trembles has gone nowhere: less than this (metres, degrees)
inline constexpr float kGain = 3.0f;          // the drawn palm never goes more than so many times the real one's way
inline constexpr float kCatchUp = 1.6f;       // ... what it's behind by comes in at so much of the real one's way
inline constexpr float kLever = 0.10f;        // a hand turned on the spot goes as far as its fingers do (metres a radian)
inline constexpr float kFreeSpeed = 3.0f, kFreeShare = 0.30f;  // let go of: back to the hand at so many metres a second and this share of the rest a picture (1/72 s)
inline constexpr float kWalks = 0.8f;         // the real palm goes so fast (m/s): he walks, or it swings
inline constexpr float kBehindFor = 0.12f;    // on a face he's gone past: so long for the hand to come round its edge by itself
inline constexpr float kRoundFor = 0.35f;     // ... by the surface of what it was on, round that, for no longer than this
inline constexpr float kStep = 0.050f;        // what stands on a face no higher than this is a step (palmflat.h goes up on it), no wall
inline constexpr float kGap = 0.07f;          // a face met on both sides within this of the palm goes on between: a hand is wider than such a gap
inline constexpr float kAcross = 0.12f;      // the narrowest a hand goes into, however it's turned: on its edge a loose one is some 9 cm through, thumb and hanging fingers
inline constexpr float kSideRoom = 0.042f, kTipRoom = 0.080f, kHeelRoom = 0.045f;  // ... as the rays look for room round the real palm: to either side, to its fingers and to its heel
inline constexpr float kArm = 0.72f;          // the drawn palm no further than this from the shoulder
inline constexpr float kBefore = -0.08f;      // he's before a face with his shoulder no further than this behind it: a hand reaches a little way round a corner
inline constexpr float kPastArm = 0.10f;      // ... let go of so much further off: he went on without it
inline constexpr float kPullOn = 0.04f;       // the ray from the drawn palm to the real one goes on past it by this
inline constexpr float kThin = 0.055f;        // something narrower than this round the palm that moves, or is a bar or a leg: nothing to lay a palm on (a door's edge is)
inline constexpr float kPi = 3.14159265f, kDeg = kPi / 180.0f;

using solid::Dot;
using solid::Fine;
using solid::Length;
using solid::Smooth;
using solid::Within;

inline void Take(const float* a, const float* b, float* o) {
    for (int i = 0; i < 3; ++i)
        o[i] = a[i] - b[i];
}
inline void Go(const float* a, const float* b, float k, float* o) {
    for (int i = 0; i < 3; ++i)
        o[i] = a[i] + b[i] * k;
}
inline float Unit(float* v) {
    const float n = Length(v);
    if (n > 1e-9f)
        v[0] /= n, v[1] /= n, v[2] /= n;
    return n;
}
inline void Cross(const float* a, const float* b, float* o) {
    const float r[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    std::memcpy(o, r, sizeof(r));
}

// ---- The surface: the points the rays met lately, sorted into planes ----
struct Point {
    float n[3], p[3];  // (the world less the frame's origin)
    uint8_t what = 0;
    int material = -1;
    float age = 0.0f;  // seconds since it was met
    bool sure = true;  // met from out in the open (else it only says what's across a gap)
};
inline constexpr int kPointsMost = 144, kPlanesMost = 28;
struct Planes {
    struct One {
        float n[3], p[3], d;   // its way out, its point nearest the palm; over it: Dot(n, x) + d
        float away = FLT_MAX;  // that point's distance from where the palm is
        int count = 0;
        uint8_t what = 0;
        int material = -1;
        bool front = true;     // the shoulder is before it
        bool sure = false;     // met from out in the open
        int across = -1;       // ... that one
        bool gap = false;      // another stands before it, closer than a hand has room between them: nothing goes in there
        float before = 1.0f;   // ... 0 to 1: how much so
    };
    One of[kPlanesMost];
    int count = 0;
    Point point[kPointsMost];
    int at[kPointsMost];       // each point's plane
    int points = 0;
    float over[kPlanesMost][kPlanesMost];  // [i][j]: how far out before j the foremost of i's points is

    float Over(int i, const float* x) const { return Dot(of[i].n, x) + of[i].d; }
    // i ends at j: no point of it stands out before j.
    bool Ends(int i, int j) const { return over[i][j] <= kUnder; }
    bool Convex(int i, int j) const { return i != j && !of[i].gap && !of[j].gap && Ends(i, j) && Ends(j, i) && Dot(of[i].n, of[j].n) < kOneFace; }
    // It's there at x, one of its places: met close by, or on both sides of it.
    bool Holds(int i, const float* x, float over) const {
        const Point* first = nullptr;
        for (int k = 0; k < points; ++k) {
            if (at[k] != i)
                continue;
            const float d = solid::Apart(point[k].p, x);
            if (d < 0.035f)
                return true;
            if (d > over)
                continue;
            if (!first) {
                first = &point[k];
                continue;
            }
            float side = 0.0f;
            for (int c = 0; c < 3; ++c)
                side += (first->p[c] - x[c]) * (point[k].p[c] - x[c]);
            if (side < 0.0f)
                return true;
        }
        return false;
    }
    // ... or the mouth of a gap no hand goes into, in that face.
    bool Mouth(int i, const float* x) const {
        for (int a = 0; a < count; ++a)
            if (const int b = of[a].across; b > a && std::fabs(Dot(of[a].n, of[i].n)) < 0.35f && Over(a, x) > -0.01f && Over(b, x) > -0.01f && Near(i, x) < kAcross &&
                                            Near(a, x) < 0.20f && Near(b, x) < 0.20f)
                return true;
        return false;
    }
    // ... met lately on both sides of x, closer than a hand is wide.
    bool Spans(int i, const float* x) const {
        for (int k = 0; k < points; ++k)
            for (int m = k + 1; m < points && at[k] == i && point[k].age < 0.5f && solid::Apart(point[k].p, x) < kGap; ++m) {
                if (at[m] != i || point[m].age >= 0.5f || solid::Apart(point[m].p, x) >= kGap)
                    continue;
                float a[3], b[3];
                for (int c = 0; c < 3; ++c)
                    a[c] = point[k].p[c] - x[c], b[c] = point[m].p[c] - x[c];
                if (Dot(a, b) < -0.6f * Length(a) * Length(b))
                    return true;
            }
        return false;
    }
    // How far apart, that way, the places it was met at are.
    float Spread(int i, const float* way) const {
        float low = FLT_MAX, high = -FLT_MAX;
        for (int k = 0; k < points; ++k)
            if (at[k] == i) {
                const float d = Dot(point[k].p, way);
                low = std::fmin(low, d), high = std::fmax(high, d);
            }
        return high - low;
    }
    // How far the nearest place it was met at is.
    float Near(int i, const float* x) const {
        float least = FLT_MAX;
        for (int k = 0; k < points; ++k)
            if (at[k] == i)
                least = std::fmin(least, solid::Apart(point[k].p, x));
        return least;
    }
};
inline void Sort(const Point* all, int count, const float* a, const float* b, const float* shoulder, Planes& o) {
    o.count = o.points = 0;
    // (Those near either place, the nearest first.)
    float away[kPointsMost];
    int which[kPointsMost];
    for (int i = 0; i < count && o.points < kPointsMost; ++i) {
        const Point& p = all[i];
        if (!Fine(p.p, 3) || !Fine(p.n, 3))
            continue;
        const float d = std::fmin(solid::Apart(p.p, a), b ? solid::Apart(p.p, b) + 0.02f : FLT_MAX);
        if (d > kLook)
            continue;
        int k = o.points++;
        for (; k > 0 && away[k - 1] > d; --k)
            away[k] = away[k - 1], which[k] = which[k - 1];
        away[k] = d, which[k] = i;
    }
    int kept = 0;
    for (int i = 0; i < o.points; ++i) {
        const Point& p = all[which[i]];
        int in = -1;
        for (int k = 0; k < o.count && in < 0; ++k)
            if (Dot(o.of[k].n, p.n) > kOneFace && std::fabs(o.Over(k, p.p)) < kOneOff)
                in = k;
        if (in < 0) {
            if (o.count >= kPlanesMost)
                continue;
            in = o.count++;
            Planes::One& n = o.of[in];
            n = Planes::One{};
            std::memcpy(n.n, p.n, sizeof(n.n));
            Unit(n.n);
            std::memcpy(n.p, p.p, sizeof(n.p));
            n.d = -Dot(n.n, n.p);
            n.away = away[i], n.what = p.what, n.material = p.material;
            if (shoulder) {
                const float h = Dot(n.n, shoulder) + n.d;
                n.front = h > kBefore, n.before = Smooth(0.02f, 0.15f, h);
            }
        }
        ++o.of[in].count, o.of[in].sure |= p.sure;
        o.point[kept] = p, o.at[kept] = in, ++kept;
    }
    o.points = kept;
    for (int i = 0; i < o.count; ++i)
        for (int j = 0; j < o.count; ++j)
            o.over[i][j] = -FLT_MAX;
    for (int k = 0; k < o.points; ++k)
        for (int j = 0; j < o.count; ++j)
            o.over[o.at[k]][j] = std::fmax(o.over[o.at[k]][j], o.Over(j, o.point[k].p));
    // (Between two crates close together, a door left ajar: across the mouth of it the hand goes on as if there were none.)
    for (int i = 0; i < o.count; ++i)
        for (int j = i + 1; j < o.count; ++j) {
            if (Dot(o.of[i].n, o.of[j].n) > -0.94f)
                continue;
            const float room = o.Over(i, o.of[j].p), back = o.Over(j, o.of[i].p);
            if (room > 0.001f && back > 0.001f && std::fmin(room, back) < kAcross)
                o.of[i].gap = o.of[j].gap = true, o.of[i].across = j, o.of[j].across = i;
        }
    for (int i = 0; i < o.count; ++i) {
        o.of[i].gap |= !o.of[i].sure;
        o.of[i].front &= !o.of[i].gap;
    }
}

// ---- One hand ----
struct State {
    bool have = false;        // it's on something, or was a moment ago
    bool blocked = false;     // the real palm is past the face: the drawn one stays on it
    double at[3] = {};        // the point (the world): on the surface where it's blocked, the drawn palm's middle where it isn't
    float n[3] = {};          // the face it's on
    float way[3] = {};        // ... the palm's own way out there
    float behind = 0.0f;      // it's so far behind where the real palm says
    double wasAt[6][3] = {};  // the real palm of the last pictures, and when
    unsigned long long wasWhen[6] = {};
    int wasNext = 0;
    float roundFor = 0.0f;    // the real palm's out past the thing's other side: it goes round that so long
    float behindFor = 0.0f;   // he's been on the other side of its face so long (seconds)
    double safe[3] = {};      // where the real palm last was with nothing between him and it
    bool haveSafe = false;
    bool fresh = false;       // ... only his shoulder so far: nothing's said yet that the hand was out there itself
    bool begun = false;       // in it already as this began: palmflat.h eases the drawn one out, the leap would be as deep as it is in
    double rope[3] = {};      // the real palm, but for its tremble
    float ropeWay[3] = {};    // ... the way it faces
    double palm[3] = {};      // the real one, the frame before; the way it faced
    float faced[3] = {};
    bool haveWas = false;
    float left[3] = {};       // let go of: what's still left of the way back to the hand
    float speed[3] = {};      // the real palm's in the world, his body's in it, a tremble's not (m/s)
    // The ray from the drawn palm to the real one.
    int misses = 0;           // so many in a row met nothing
    bool sideMet[4] = {};     // ... those to either side of the real palm, to its fingers and to its heel: something in the way
    unsigned long long sideAt[4] = {};
    unsigned long long freeAt = 0;  // when that was last so
    double freeTo[3] = {};    // ... and up to where
    bool off = false;         // on a face, but no ray met it near there: past its end, most likely
    bool sees = false;        // his arm's ray met nothing before the palm, this frame
    bool thin = false;
    float thinFor = 0.0f;
    const char* why = "";
};
struct In {
    const Point* points = nullptr;
    int count = 0;
    float palm[3] = {};       // the real palm's middle (the world less origin)
    float facing[3] = {};     // out of the back of the hand: a palm laid on a face has this along the face's way out
    float along[3] = {};      // the fingers' way (nothing: not known)
    bool haveShoulder = false;
    float shoulder[3] = {};
    bool seen = false, clear = false;  // his arm's ray, from the shoulder to the palm: answered; it met nothing before the palm
    unsigned long long seenAt = 0;  // ... when that was asked: the palm was a picture or three back then (0: now)
    float met[3] = {}, metWay[3] = {}; // ... what it met
    float dt = 1.0f / 72.0f;
    unsigned long long now = 0;
    int origin[3] = {};
};
struct Out {
    bool have = false;        // something near: n, p and way are good
    bool blocked = false;
    float centre[3] = {};     // where the palm's middle goes, as deep in as the real one presses
    float n[3] = {}, p[3] = {};  // the face it's on, and the place on it
    float way[3] = {};        // the palm's own way out, rolled over an edge; its plane goes through seat
    float seat[3] = {};
    float depth = 0.0f;       // how far the real palm is from there
    float went = 0.0f;        // how far the real hand went this frame, its turn counted, a tremble not (metres)
    bool rolled = false;
    bool round = false;       // what's near ends by its own shape, not at an edge
    bool thin = false;
    uint8_t what = 0;
    int material = -1;
    struct Edge {
        float n[3], p[3], e;  // a face it ends at near by: its way out, a place on it, how far off the edge is
    } edge[6];
    int edges = 0;
    bool gap = false;         // ... at none, but across a gap no hand goes into: the fingers go on over it too
    struct Side {
        float n[3], p[3];     // every side of what's round it, a round thing's too: it's in it only behind them all
    } side[12];
    int sides = 0;
};

namespace detail {

struct Next {                 // a face that meets the one the point is on
    int of;
    float e;                  // how far its edge is from the point
    float toward[3];          // ... which way
    float angle;              // between the two, degrees
};
// Those whose edge with it is really there (nothing else cuts it off before).
inline int Nexts(const Planes& s, int g, const float* x, Next* o, int most) {
    int n = 0;
    for (int j = 0; j < s.count && n < most; ++j) {
        if (!s.Convex(g, j))
            continue;
        const float c = Dot(s.of[g].n, s.of[j].n);
        if (c > kEven || c < -0.5f)
            continue;
        Next& k = o[n];
        Go(s.of[j].n, s.of[g].n, -c, k.toward);
        const float sine = Unit(k.toward);
        if (!(sine > 0.05f))
            continue;
        // (Two of something round's many: each met on one line alone. No edge, they meet in the air before it.)
        float back[3];
        Go(s.of[g].n, s.of[j].n, -c, back);
        Unit(back);
        if (s.Spread(g, k.toward) < kFlatOver && s.Spread(j, back) < kFlatOver)
            continue;
        k.of = j;
        k.e = std::fmax(-s.Over(j, x) / sine, 0.0f);
        k.angle = std::atan2(sine, c) / kDeg;
        float crease[3];
        Go(x, k.toward, k.e, crease);
        bool real = k.e < kLook;
        for (int i = 0; i < s.count && real; ++i)
            if (i != g && i != j && s.Convex(g, i) && s.Convex(j, i))
                real = s.Over(i, crease) <= 0.002f;
        n += real;
    }
    return n;
}
// The way out of the solid from the real palm: each face of what's round g by how far in past it the palm is and by how the hand is turned. By the real palm
// alone, never by where the point is by now (that went the quicker the nearer the edge it was: a hand held still stood on either side of it).
inline void WayOut(const Planes& s, int g, const float* p, const float* r, float* u) {
    std::memcpy(u, s.of[g].n, 3 * sizeof(float));
    int of[kPlanesMost], k = 0;
    float deep[kPlanesMost], say[kPlanesMost], least = FLT_MAX;
    for (int i = 0; i < s.count; ++i) {
        if (i != g && (!s.of[i].front || !s.Convex(g, i) || Dot(s.of[i].n, s.of[g].n) < -0.5f))
            continue;
        of[k] = i, deep[k] = std::fmax(-s.Over(i, p), 1e-4f);
        least = std::fmin(least, deep[k++]);
    }
    float all = 0.0f, mean = 0.0f;
    for (int i = 0; i < k; ++i) {
        say[i] = (1.0f - Smooth(kFurther0, kFurther1, (deep[i] - least) / (least + 0.05f))) * (1.0f - Smooth(0.15f, 0.25f, deep[i] - least)) * std::fmax(s.of[of[i]].before, 1e-3f);
        all += say[i], mean += say[i] * deep[i];
    }
    if (k < 2)
        return;
    mean = std::fmin(mean / all, 0.06f);  // (deeper in it's by how the hand is turned: past a corner straight on it goes back to the hand, the free way)
    // (How the hand is turned, in shares of those faces' ways out: none of them less than none.)
    float share[kPlanesMost] = {};
    float left[3] = {r[0], r[1], r[2]};
    for (int turn = 0; turn < 12; ++turn) {
        float went = 0.0f;
        for (int i = 0; i < k; ++i) {
            const float* m = s.of[of[i]].n;
            const float now = std::fmax(share[i] + Dot(left, m), 0.0f);
            Go(left, m, share[i] - now, left);
            went = std::fmax(went, std::fabs(share[i] - now)), share[i] = now;
        }
        if (went < 1e-3f)
            break;
    }
    float sum[3] = {};
    for (int i = 0; i < k; ++i)
        Go(sum, s.of[of[i]].n, say[i] * (share[i] + kBeside * mean / deep[i]), sum);
    if (Unit(sum) > 1e-4f)
        std::memcpy(u, sum, sizeof(sum));
}
// Out of the solid round face g, from a place in it along u: where, and through which face. False: it isn't in it.
inline bool Leave(const Planes& s, int g, const float* p, const float* u, float* x, int& by) {
    float least = FLT_MAX;
    by = -1;
    for (int i = 0; i < s.count; ++i) {
        if (i != g && (!s.Convex(g, i) || Dot(s.of[i].n, s.of[g].n) < -0.5f))
            continue;
        const float over = s.Over(i, p), along = Dot(u, s.of[i].n);
        if (over > 0.0f && i != g)
            return false;
        if (along > 1e-3f && -over / along < least)
            least = -over / along, by = i;
    }
    if (by < 0)
        return false;
    Go(p, u, least, x);
    return true;
}
// Whether the real palm is in the solid behind face g, as far as its own edges go.
inline bool Within_(const Planes& s, int g, const float* p, float by = 0.0f) {
    for (int i = 0; i < s.count; ++i)
        if ((i == g || (s.Convex(g, i) && Dot(s.of[i].n, s.of[g].n) >= -0.5f)) && s.Over(i, p) > -by)
            return false;
    return true;
}
// Whether the way from x, on face g, to p out before that solid goes through it.
inline bool Through(const Planes& s, int g, const float* x, const float* p) {
    for (int k = 1; k < 12; ++k) {
        float c[3];
        for (int i = 0; i < 3; ++i)
            c[i] = x[i] + (p[i] - x[i]) * static_cast<float>(k) / 12.0f;
        if (Within_(s, g, c, 0.004f))
            return true;
    }
    return false;
}
// The place on that solid nearest to p, out before it, and its face.
inline void Nearest(const Planes& s, int g, const float* p, float* to, int& on) {
    float least = FLT_MAX;
    for (int i = 0; i < s.count; ++i) {
        if ((i != g && (!s.Convex(g, i) || Dot(s.of[i].n, s.of[g].n) < -0.5f)) || !(s.Over(i, p) > 0.0f))
            continue;
        float q[3];
        Go(p, s.of[i].n, -s.Over(i, p), q);
        for (int turn = 0; turn < 2; ++turn)
            for (int j = 0; j < s.count; ++j) {
                if (!s.Convex(i, j))
                    continue;
                const float c = Dot(s.of[i].n, s.of[j].n), o = s.Over(j, q);
                float along[3];
                Go(s.of[j].n, s.of[i].n, -c, along);
                if (const float sine = Unit(along); o > 0.0f && sine > 0.02f)
                    Go(q, along, -o / sine, q);
            }
        if (const float d = solid::Apart(q, p); d < least)
            least = d, on = i, std::memcpy(to, q, sizeof(q));
    }
    if (least == FLT_MAX)
        on = g, Go(p, s.of[g].n, -s.Over(g, p), to);
}
// Where the point would be for a real palm at p turned so, on from x on face g; its face.
inline void Aim(const Planes& s, int g, const float* p, const float* r, float* to, int& on) {
    on = g;
    int seen = 1 << g;
    for (int turn = 0; turn < 8; ++turn) {
        float u[3];
        int by = -1;
        WayOut(s, on, p, r, u);
        if (!Leave(s, on, p, u, to, by)) {
            Go(p, s.of[on].n, -s.Over(on, p), to);
            return;
        }
        if (by == on)
            return;
        on = by;
        if (seen & (1 << by))
            return;
        seen |= 1 << by;
    }
}
// Held beside every other wall it came up to: along its own face, or onto that one.
inline void Beside(const Planes& s, const float* from, const float* p, float* x, int& g) {
    for (int turn = 0; turn < 3; ++turn) {
        int worst = -1;
        float least = -2e-4f;
        for (int j = 0; j < s.count; ++j) {
            if (j == g || !s.of[j].front || s.Convex(g, j))
                continue;
            const float in = s.Over(j, x);
            const float before = s.Over(j, from);
            if (in >= least || before < -0.004f)
                continue;
            float cross[3];  // (where it would go in there: that's where it must have been met, not where the real hand has got to behind it)
            for (int k = 0; k < 3; ++k)
                cross[k] = from[k] + (x[k] - from[k]) * std::fmax(before, 0.0f) / std::fmax(before - in, 1e-6f);
            if (s.Near(j, cross) > 0.15f)
                continue;
            // (No further than its own edges: a step's side no higher than a step is nothing to stop at, palmflat.h goes up on it.)
            bool past = false;
            for (int k = 0; k < s.count && !past; ++k)
                past = k != j && k != g && s.Ends(j, k) && s.Over(k, x) > (Dot(s.of[k].n, s.of[g].n) > 0.7f ? -kStep : 0.0f);
            if (!past)
                least = in, worst = j;
        }
        if (worst < 0)
            return;
        const Planes::One& w = s.of[worst];
        const float c = Dot(w.n, s.of[g].n);
        if (c > kEven && s.Near(worst, x) > s.Near(g, x) - 0.005f)
            return;  // (much the same face: what lies nearer says)
        float foot[3];
        Go(p, w.n, -s.Over(worst, p), foot);
        if (c > 0.96f || (s.Over(worst, p) < 0.0f && s.Over(g, foot) >= -1e-4f && s.Near(worst, foot) < 0.15f)) {
            if (c > 0.96f)
                Go(x, w.n, -s.Over(worst, x), x);
            else
                std::memcpy(x, foot, sizeof(foot));
            g = worst;
            continue;
        }
        float along[3];
        Go(w.n, s.of[g].n, -c, along);
        const float sine = Unit(along);
        if (!(sine > 0.05f))
            return;
        Go(x, along, -s.Over(worst, x) / sine, x);
    }
}

// Up a step it went over: from under its top onto that.
inline bool Up(const Planes& s, float* x, int& g) {
    int best = -1;
    float most = 0.0015f;
    for (int j = 0; j < s.count; ++j) {
        const float up = -s.Over(j, x);
        if (j == g || !s.of[j].front || up <= most || up > kStep || Dot(s.of[j].n, s.of[g].n) < 0.94f)
            continue;
        float foot[3];
        Go(x, s.of[j].n, up, foot);
        bool there = s.Holds(j, foot, 0.06f);
        for (int k = 0; k < s.count && there; ++k)
            there = !s.Convex(j, k) || s.Over(k, foot) <= 0.0f;
        if (there)
            best = j, most = up;
    }
    if (best < 0)
        return false;
    Go(x, s.of[best].n, most, x);
    g = best;
    return true;
}

}  // namespace detail

inline void Forget(State& s) {
    s = State{};
}

// The ray from the drawn palm to the real one came back (the world as cast): nothing between, or what.
inline void Pulled(State& s, const float* from, const float* to, bool met, const float* point, unsigned long long at) {
    float way[3];
    Take(to, from, way);
    const float whole = Unit(way), on = met ? solid::Apart(point, from) : whole;
    if (met && on < whole - kPullOn) {
        s.misses = 0;
        return;
    }
    ++s.misses;
    s.freeAt = at;
    for (int i = 0; i < 3; ++i)
        s.freeTo[i] = static_cast<double>(from[i]) + static_cast<double>(way[i]) * std::fmax(whole - kPullOn, 0.0f);
}

// Those beside it (k: to either side of the real palm, to its fingers, to its heel): is there room for a hand?
inline void PulledSide(State& s, int k, const float* from, const float* to, bool met, const float* point, unsigned long long at) {
    s.sideMet[k] = met && solid::Apart(point, from) < 0.95f * solid::Apart(to, from);
    s.sideAt[k] = at;
}

// One frame. The way back to the hand, the face it's on and how the palm lies on it.
inline void Step(State& s, const In& in, Out& out, Planes& planes) {
    using namespace detail;
    out = Out{};
    if (!Fine(in.palm, 3) || !Fine(in.facing, 3)) {
        Forget(s);
        s.why = "no hand";
        return;
    }
    const float dt = solid::Seconds(in.dt), rate = Within(dt * 72.0f, 0.1f, 4.0f);
    float r[3] = {in.facing[0], in.facing[1], in.facing[2]};
    Unit(r);
    const auto here = [&](const double* w, float* o) {
        for (int i = 0; i < 3; ++i)
            o[i] = static_cast<float>(w[i] - static_cast<double>(in.origin[i]));
    };
    const auto world = [&](const float* v, double* o) {
        for (int i = 0; i < 3; ++i)
            o[i] = static_cast<double>(v[i]) + static_cast<double>(in.origin[i]);
    };
    const float* p = in.palm;
    float was[3] = {p[0], p[1], p[2]};
    if (s.haveWas) {
        here(s.palm, was);
        if (solid::Apart(was, p) > 0.5f) {
            Forget(s);  // (put somewhere else)
            std::memcpy(was, p, sizeof(was));
        }
    }
    float faced[3];
    std::memcpy(faced, s.haveWas ? s.faced : r, sizeof(faced));
    if (!s.haveWas)
        world(p, s.rope), std::memcpy(s.ropeWay, r, sizeof(r)), std::memset(s.speed, 0, sizeof(s.speed));
    const float gone = solid::Apart(was, p) + kLever * std::acos(Within(Dot(faced, r), -1.0f, 1.0f));
    // (Its way without its tremble.)
    float drawnOn = 0.0f;
    {
        float rope[3], d[3];
        here(s.rope, rope);
        Take(p, rope, d);
        const float l = Length(d);
        if (l > kRope) {
            drawnOn = l - kRope;
            Go(rope, d, drawnOn / l, rope);
            world(rope, s.rope);
        }
        if (s.haveWas && dt > 1e-4f) {
            const float k = 1.0f - std::exp(-dt / 0.03f);
            for (int i = 0; i < 3; ++i)
                s.speed[i] += ((drawnOn > 0.0f ? d[i] * drawnOn / (l * dt) : 0.0f) - s.speed[i]) * k;
        }
        const float a = std::acos(Within(Dot(s.ropeWay, r), -1.0f, 1.0f)) / kDeg;
        if (a > kRopeTurn) {
            const float k = (a - kRopeTurn) / a;
            drawnOn += kLever * (a - kRopeTurn) * kDeg;
            Go(s.ropeWay, r, 0.0f, s.ropeWay);
            for (int i = 0; i < 3; ++i)
                s.ropeWay[i] += (r[i] - s.ropeWay[i]) * k;
            Unit(s.ropeWay);
        }
    }
    out.went = drawnOn;
    world(p, s.palm);
    std::memcpy(s.faced, r, sizeof(r));
    s.haveWas = true;

    float x[3], safe[3];
    if (s.have)
        here(s.at, x);
    else
        std::memcpy(x, in.seen && !in.clear ? in.met : p, sizeof(x));  // (deep in something as it begins: that thing's face may be further off than what's looked at)
    Sort(in.points, in.count, x, p, in.haveShoulder ? in.shoulder : nullptr, planes);
    const Planes& pl = planes;
    // (Nothing of it known yet: it came from his shoulder. A hand that's in a wall already as this begins, one that just let go of something there, is put out of it.)
    if (!s.haveSafe)
        world(in.haveShoulder && Fine(in.shoulder, 3) ? in.shoulder : p, s.safe), s.haveSafe = s.fresh = true;
    // (The ray there met nothing, twice, the second a little aside: the real palm was out there in the open.)
    int g = -1;
    const auto faceLike = [&](const float* n, const float* at, float off) {
        int best = -1;
        float least = FLT_MAX;
        for (int i = 0; i < pl.count; ++i) {
            const float o = std::fabs(pl.Over(i, at));
            if (!pl.of[i].gap && Dot(pl.of[i].n, n) > 0.985f && o < off && pl.of[i].away + 10.0f * o < least)
                least = pl.of[i].away + 10.0f * o, best = i;
        }
        return best;
    };
    // (In under the face on, between two others closer together than a hand is wide?)
    const auto between = [&](int on, const float* q) {
        for (int i = 0; i < pl.count && on >= 0 && pl.Over(on, q) < 0.0f; ++i)
            if (pl.of[i].across > i && pl.Over(i, q) > -0.01f && pl.Over(pl.of[i].across, q) > -0.01f)
                return true;
        return false;
    };
    // (Free for its palm alone? A hand has to fit in there. Where he walks there's no time to look: the faces it knows say.)
    bool fits = !s.blocked || Length(in.along) < 0.5f || Length(s.speed) > kWalks, asked = true;
    if (!fits) {
        for (const unsigned long long at : s.sideAt)
            asked = asked && at && in.now < at + 200;
        fits = asked && !(s.sideMet[0] && s.sideMet[1]) && !(s.sideMet[2] && s.sideMet[3]);
        if (asked && !fits)
            s.misses = 0;
    }
    if (s.misses >= 2 && fits && in.now < s.freeAt + 250) {
        const int on = s.blocked ? faceLike(s.n, x, 0.010f) : -1;
        float to[3];
        here(s.freeTo, to);
        if (on < 0 || (!pl.Spans(on, x) && !between(on, to) && !between(on, p))) {  // (through a gap narrower than a hand it isn't)
            std::memcpy(s.safe, s.freeTo, sizeof(s.safe)), s.fresh = false;
            if (s.blocked) {
                s.blocked = false, s.why = "the way to the hand is free";
                for (int i = 0; i < 3; ++i)
                    s.left[i] = x[i] - p[i];
            }
            s.misses = 0;
        }
    }
    world(p, s.wasAt[s.wasNext]);
    s.wasWhen[s.wasNext] = in.now, s.wasNext = (s.wasNext + 1) % 6;
    // (Where the palm was when his arm's ray was asked for: he may be through a wall's face since.)
    double then[3];
    bool haveThen = !in.seenAt;
    world(p, then);
    if (in.seenAt) {
        int at = -1;
        for (int k = 0; k < 6; ++k)
            if (s.wasWhen[k] && s.wasWhen[k] <= in.seenAt + 1 && (at < 0 || s.wasWhen[k] > s.wasWhen[at]))
                at = k;
        if (haveThen = at >= 0; haveThen)
            std::memcpy(then, s.wasAt[at], sizeof(then));
    }
    if (in.seen && in.clear && haveThen && Length(in.metWay) > 0.5f) {
        // (Clear of what it met as it is now. As it was when that was asked it may still have been in there: brushing out of a corner and in again it was lost in it.)
        float at[3], d[3];
        here(then, at);
        Take(at, in.met, d);
        haveThen = Dot(d, in.metWay) > 0.0f;
    }
    if (in.seen && in.clear && !s.blocked && haveThen)
        std::memcpy(s.safe, then, sizeof(s.safe)), s.fresh = false;
    here(s.safe, safe);
    s.sees = in.seen && in.clear;

    const bool blockedWas = s.blocked;
    const float reach = in.haveShoulder ? std::fmax(kArm, solid::Apart(p, in.shoulder) + 0.03f) : FLT_MAX;
    const float xWas[3] = {x[0], x[1], x[2]};
    bool out_ = false, newly = false, goes = false;
    if (s.blocked) {
        g = faceLike(s.n, x, 0.010f);
        // A face he isn't in front of any more, or one further from him than his arm is long: what his arm's own ray meets first, or the hand.
        const bool behind = g >= 0 && !pl.of[g].front, tooFar = in.haveShoulder && solid::Apart(x, in.shoulder) > reach + kPastArm;
        s.behindFor = behind ? s.behindFor + dt : 0.0f;
        if (g < 0 || s.behindFor > kBehindFor || tooFar) {
            int to = -1;
            if (g >= 0 && behind) {
                Next next[8];
                const int n = Nexts(pl, g, x, next, 8);
                float least = FLT_MAX;
                for (int i = 0; i < n; ++i)
                    if (pl.of[next[i].of].front && next[i].e < least)
                        least = next[i].e, to = next[i].of;
            }
            if (to >= 0) {
                g = to;
            } else if (in.seen && in.clear) {
                s.blocked = false, s.why = "nothing between him and it";
            } else if (in.seen) {
                g = faceLike(in.metWay, in.met, 0.004f);
                if (g < 0)
                    s.blocked = false, s.why = "its face isn't known any more";
                else
                    s.why = "the face before his arm", std::memcpy(x, in.met, sizeof(x)), newly = true;
            } else if (g < 0) {
                s.blocked = false, s.why = "its face isn't known any more";
            } else if (behind && s.behindFor > 0.25f) {
                s.blocked = false, s.why = "he's on the other side of it";
            }
            if (!s.blocked && behind)
                world(in.shoulder, s.safe), here(s.safe, safe), s.haveSafe = true;  // (from where he is now)
        }
        float thenAt[3];
        here(then, thenAt);
        if (s.blocked && in.seen && in.clear && haveThen && Length(s.speed) > kWalks && s.misses > 0 && !pl.Holds(g, x, kHoldsOver) && !between(g, p) && !between(g, thenAt) && !pl.Spans(g, x)) {
            s.blocked = false, s.why = "past the end of it";  // (he walked on, and nothing's between him and the hand)
            s.haveSafe = true, std::memcpy(s.safe, then, sizeof(then)), here(s.safe, safe);
        }
        if (s.blocked && Within_(pl, g, p))
            s.roundFor = 0.0f;
        else if (s.blocked && s.roundFor < kRoundFor && Through(pl, g, x, p))
            goes = true, s.roundFor += dt;  // (out of it past another of its sides: there round it, not through it)
        if (s.blocked && !goes && !Within_(pl, g, p)) {
            // Out before one of the faces that meet there. Is it in what stands behind another? (From where it was drawn.)
            s.blocked = false, s.why = "out of it", out_ = true, s.roundFor = 0.0f;
            std::memcpy(safe, x, sizeof(safe));
        }
    }
    if (!s.blocked) {
        // Gone in through a face since it was last out in the open?
        int in_ = -1;
        float first = FLT_MAX, at[3] = {};
        for (int i = 0; i < pl.count; ++i) {
            if (pl.of[i].gap || !(pl.Over(i, p) < 0.0f))
                continue;  // (one with his shoulder on its other side too: the hand trails behind him, and catches on it)
            const float before = pl.Over(i, safe), after = pl.Over(i, p);
            float cross[3];
            if (!(before > -0.002f))
                continue;
            const float share = Within(before / std::fmax(before - after, 1e-6f), 0.0f, 1.0f);
            for (int k = 0; k < 3; ++k)
                cross[k] = safe[k] + (p[k] - safe[k]) * share;
            // (There: met near by, not past where it ends.)
            if (share >= first || !(pl.Holds(i, cross, kHoldsOver) || pl.Mouth(i, cross)))
                continue;
            bool past = false;
            for (int j = 0; j < pl.count && !past; ++j)  // (not at a gap no hand goes into)
                past = j != i && pl.of[j].across < 0 && pl.Ends(i, j) && !(pl.Ends(j, i) && Dot(pl.of[i].n, pl.of[j].n) > kEven) && pl.Over(j, cross) > 0.0f;
            if (!past && Within_(pl, i, p))
                first = share, in_ = i, std::memcpy(at, cross, sizeof(at));
        }
        if (in_ >= 0) {
            s.blocked = true, s.have = true, s.why = "on it", s.misses = 0;
            g = in_;
            s.begun = s.fresh, s.fresh = false;
            if (!blockedWas) {
                std::memcpy(x, at, sizeof(x));
            }
        } else if (out_) {
            world(p, s.safe);
        }
    }

    if (s.blocked) {
        // ---- On the surface ----
        float to[3], q[3];
        int on = g;
        if (std::fabs(pl.Over(g, x)) > 1e-4f)
            Go(x, pl.of[g].n, -pl.Over(g, x), x);
        if (goes) {
            Nearest(pl, g, p, to, on);
        } else {
            Aim(pl, g, p, r, to, on);
            Beside(pl, x, p, to, on);
            newly |= Up(pl, to, on);
        }
        if (const float far_ = in.haveShoulder ? solid::Apart(to, in.shoulder) : 0.0f; far_ > reach && !newly && far_ > solid::Apart(x, in.shoulder))
            std::memcpy(to, x, sizeof(to)), on = g;  // (no further round it than his arm is long: there it stays)
        const float whole = solid::Apart(to, x);
        // No further than the real one's own way brings it; what it's behind by comes in as that goes on, never while it only trembles.
        float most = drawnOn > 0.0f ? kGain * std::fmax(gone, drawnOn) : 0.0f;
        const bool there = Length(s.left) > 1e-5f || !blockedWas || newly;
        if (goes)
            most = std::fmax(kFreeSpeed * dt, kFreeShare * rate * whole) + gone;
        const float behind = s.behind = there || goes ? 0.0f : std::fmax(s.behind - kCatchUp * drawnOn, 0.0f);
        if (there)
            most = whole;  // (just come to it: there at once; what's drawn eases below)
        if (behind >= whole) {
            std::memcpy(to, x, sizeof(to)), on = g;
        } else if ((whole > most || behind > 1e-4f) && whole > 1e-6f) {
            const float aim[3] = {to[0], to[1], to[2]};
            float low = 0.0f, high = 1.0f, best[3] = {x[0], x[1], x[2]};
            int bestOn = g;
            for (int k = 0; k < 9; ++k) {
                const float t = 0.5f * (low + high);
                float c[3], u[3];
                int by = g;
                for (int i = 0; i < 3; ++i)
                    c[i] = x[i] + (to[i] - x[i]) * t;
                // (Between the two through the solid; out of it again the way between theirs.)
                for (int i = 0; i < 3; ++i)
                    u[i] = pl.of[g].n[i] * (1.0f - t) + pl.of[on].n[i] * t;
                Unit(u);
                Go(c, u, -1e-5f, c);
                if (!Leave(pl, g, c, u, q, by))
                    by = std::fabs(pl.Over(g, c)) < std::fabs(pl.Over(on, c)) ? g : on, Go(c, pl.of[by].n, -pl.Over(by, c), q);
                if (solid::Apart(q, x) > most) {
                    high = t;
                    continue;
                }
                std::memcpy(best, q, sizeof(best)), bestOn = by;
                (solid::Apart(q, to) > behind ? low : high) = t;
            }
            std::memcpy(to, best, sizeof(best)), on = bestOn;
            if (whole > most)
                s.behind = std::fmax(behind, solid::Apart(to, aim));
        }
        std::memcpy(x, to, sizeof(x));
        g = on;
        s.have = true;
    } else {
        // ---- In the open: the face it's nearest to ----
        g = -1;
        float least = 0.20f, foot[3];
        for (int i = 0; i < pl.count; ++i) {
            const float h = pl.Over(i, p);
            if (pl.of[i].gap || h < -0.012f || h > 0.20f || (h < -0.002f && !pl.of[i].front))
                continue;
            float q[3];
            Go(p, pl.of[i].n, -h, q);
            for (int turn = 0; turn < 2; ++turn)
                for (int j = 0; j < pl.count; ++j) {
                    if (!pl.Convex(i, j))
                        continue;
                    const float c = Dot(pl.of[i].n, pl.of[j].n), o = pl.Over(j, q);
                    float along[3];
                    Go(pl.of[j].n, pl.of[i].n, -c, along);
                    if (const float sine = Unit(along); o > 0.0f && sine > 0.02f)
                        Go(q, along, -o / sine, q);
                }
            if (pl.Near(i, q) > 0.16f)
                continue;
            const float d = solid::Apart(p, q) - (s.have && Dot(pl.of[i].n, s.n) > 0.999f ? 0.001f : 0.0f);
            if (d < least)
                least = d, g = i, std::memcpy(foot, q, sizeof(foot));
        }
        if (blockedWas && s.have) {
            // Let go of: what's drawn goes on from where it was, back to the hand.
            for (int i = 0; i < 3; ++i)
                s.left[i] = x[i] - p[i];
        }
        if (g >= 0)
            std::memcpy(x, foot, sizeof(x));
        s.have = g >= 0;
    }
    if (const float l = Length(s.left); l > 0.0f) {
        const float go = s.blocked ? l : std::fmax(kFreeSpeed * dt, kFreeShare * rate * l) + gone;
        for (float& v : s.left)
            v *= l > go ? 1.0f - go / l : 0.0f;
    }
    if (g < 0) {
        for (int i = 0; i < 3; ++i)
            out.centre[i] = p[i] + s.left[i];
        world(out.centre, s.at);
        s.blocked = s.off = false;
        s.thin = false;
        return;
    }
    s.off = s.blocked && pl.Near(g, x) > 0.07f;
    const Planes::One& f = pl.of[g];
    std::memcpy(s.n, f.n, sizeof(s.n));
    world(x, s.at);
    out.have = true, out.blocked = s.blocked, out.what = f.what, out.material = f.material;
    std::memcpy(out.n, f.n, sizeof(out.n)), std::memcpy(out.p, x, sizeof(out.p));
    // ---- How the palm lies there: rolled over an edge it's near ----
    std::memcpy(out.way, f.n, sizeof(out.way));
    float lift = 0.0f;
    {
        Next next[8];
        const int n = Nexts(pl, g, x, next, 8);
        for (int i = 0; i < n && out.edges < 6; ++i) {
            if (next[i].e > 0.20f)
                continue;
            Out::Edge& e = out.edge[out.edges++];
            e.e = next[i].e;
            std::memcpy(e.n, pl.of[next[i].of].n, sizeof(e.n)), std::memcpy(e.p, pl.of[next[i].of].p, sizeof(e.p));
        }
        // (What's round it by its own shape alone, no edge: palmflat.h's own, it knows it finger by finger.)
        int round = 0;
        for (int i = 0; i < pl.count; ++i)
            round += pl.Convex(g, i) && pl.Over(i, x) > -0.15f;
        out.round = round && !out.edges;
        for (int i = 0; i < pl.count && !out.edges && !out.gap; ++i)
            out.gap = pl.of[i].across > i && std::fabs(Dot(pl.of[i].n, f.n)) < 0.35f && pl.Near(i, x) < 0.20f && pl.Near(pl.of[i].across, x) < 0.20f;
        for (bool more = true; more && out.sides < 12;) {
            int best = -1;
            float over = -FLT_MAX;
            for (int i = 0; i < pl.count; ++i) {
                if (i != g && !pl.Convex(g, i))
                    continue;
                const float h = i == g ? 1.0f : pl.Over(i, x);
                bool have = h <= over;
                for (int k = 0; k < out.sides && !have; ++k)
                    have = Dot(out.side[k].n, pl.of[i].n) > 0.9986f;
                if (!have)
                    over = h, best = i;
            }
            if (more = best >= 0; more) {
                Out::Side& e = out.side[out.sides++];
                std::memcpy(e.n, pl.of[best].n, sizeof(e.n)), std::memcpy(e.p, pl.of[best].p, sizeof(e.p));
            }
        }
        float turn[3] = {};
        for (int i = 0; i < n; ++i) {
            const Next& k = next[i];
            const float span = std::fmax(k.angle / kRollPer * 0.01f, kRollLeast), at = -k.e;
            const float most = k.angle * Within((at + 0.5f * span + kRollOwn) / span, 0.0f, 1.0f), least = k.angle * Within((at + 0.5f * span - kRollOwn) / span, 0.0f, 1.0f);
            const float own = std::atan2(Dot(r, k.toward), Dot(r, f.n)) / kDeg, by = Within(own, least, most);
            if (by <= 0.0f)
                continue;
            float axis[3];
            Cross(f.n, k.toward, axis);
            Go(turn, axis, by, turn);
        }
        if (const float a = Length(turn); a > 0.01f) {
            float axis[3] = {turn[0] / a, turn[1] / a, turn[2] / a}, side[3];
            Cross(axis, f.n, side);
            const float c = std::cos(a * kDeg), t = std::sin(a * kDeg);
            for (int i = 0; i < 3; ++i)
                out.way[i] = f.n[i] * c + side[i] * t;
            Unit(out.way);
        }
        // (By no more than so much a centimetre of its way or the real one's, and as far as that turns itself.)
        if (s.blocked && blockedWas && !newly && n > 0) {
            const float a = std::acos(Within(Dot(s.way, out.way), -1.0f, 1.0f)) / kDeg, most = 100.0f * kRollPer * (drawnOn > 0.0f ? std::fmax(solid::Apart(x, xWas), gone) : 0.0f);
            if (a > most) {
                float way[3], side[3];
                Go(out.way, s.way, -Dot(out.way, s.way), side);
                if (most <= 0.0f) {
                    std::memcpy(out.way, s.way, sizeof(out.way));
                } else if (Unit(side) > 1e-4f) {
                    for (int i = 0; i < 3; ++i)
                        way[i] = s.way[i] * std::cos(most * kDeg) + side[i] * std::sin(most * kDeg);
                    std::memcpy(out.way, way, sizeof(way));
                }
            }
        }
        std::memcpy(s.way, out.way, sizeof(s.way));
        if (n > 0 && Dot(out.way, f.n) < 0.999999f) {
            out.rolled = true;
            for (int i = 0; i < n; ++i)
                lift = std::fmax(lift, next[i].e * Dot(next[i].toward, out.way));
        }
        // Something narrow: ended close by on either side.
        s.thin = false;  // (a ladder's bars, a tripod's and a chair's legs never come here: palmbar.h)
        for (int i = 0; i < n && !s.thin; ++i)
            for (int k = i + 1; k < n && !s.thin; ++k)
                s.thin = Dot(next[i].toward, next[k].toward) < -0.8f && next[i].e + next[k].e < kThin && f.what == ground::kMoving;
    }
    s.thinFor = s.thin ? 0.25f : std::fmax(s.thinFor - dt, 0.0f);
    out.thin = s.thinFor > 0.0f;
    Go(x, out.way, lift, out.seat);
    // (What's still left of a way back comes after.)
    if (s.blocked) {
        out.depth = solid::Apart(p, x);
        Go(out.seat, out.way, -std::fmin(out.depth, 0.08f), out.centre);
    } else {
        for (int i = 0; i < 3; ++i)
            out.centre[i] = p[i] + s.left[i];
        out.depth = 0.0f;
    }
}

// ---- The word: "handslide 0/1", only where it starts its line. Without its line, the default ----
inline bool Taken(const char* line, bool* on = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "handslide", 9) != 0 || (line[9] != 0 && line[9] != ' ' && line[9] != '\t' && line[9] != '\r' && line[9] != '\n'))
        return false;
    if (on) {
        *on = true;
        for (const char* c = line + 9; *c && *c != '\n'; ++c)
            if (*c == '0')
                *on = false;
            else if (*c == '1')
                break;
    }
    return true;
}
inline bool Read(const char* text) {
    bool on = kOnByDefault;
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        Taken(line, &on);
        line = end ? end + 1 : nullptr;
    }
    return on;
}

}  // namespace palmslide
