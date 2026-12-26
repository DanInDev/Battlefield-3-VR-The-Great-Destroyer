#pragma once
// The free hand on the things' own faces, weapon.txt "handglide 1": the hand laid down as palmflat.h lays it, the place on the surface by one rule on exact faces.
// Pure, header only. src/palmflatrun.cpp calls it once a picture for each free hand; tools/glideridetest.cpp tries it in made-up places and on a car's own faces.
//
//   - ONE STATE: where the palm was drawn last and how it was turned from the real one. Everything else is made anew each picture from that, the real hand and the faces.
//   - ALONG, NEVER THROUGH: from there the palm, a few balls inside the hand's own thickness, goes toward the real one in steps shorter than they are thick, stopped by every face
//     and on along it (Roll). A ball's middle never gets behind a face, so nothing asks which side of a thin board it is on.
//   - OVER AN EDGE FROM INSIDE: where a place round an edge, a little way along the surface, is clearly nearer to a real hand that's inside, it goes there, with that one's movement (Seek).
//   - BEHIND SOMETHING: once nothing stands between his shoulder and the real hand it comes round on his side (Round).
//   - ITS TURN is by the nearest places under the palm, the heel and the knuckles (WayOut); its skin and fingers by the exact faces under each (Fingers): no skin deeper than the glove's
//     1.5 mm, what the fingers' joints can't take the hand is held out by.

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include <emmintrin.h>

#include "nearfaces.h"
#include "palmflat.h"

namespace glideride {

using nearfaces::Dot;
using palmflat::Add;
using palmflat::Cross;
using palmflat::kDeg;
using palmflat::Length;
using palmflat::Less;
using palmflat::Place;
using palmflat::Q;
using palmflat::Smooth;
using palmflat::Turn;
using palmflat::TurnBack;
using palmflat::Unit;
using palmflat::Within;

inline constexpr float kReach = 0.165f;       // the faces taken: so near the palm's middle (its fingertips are 0.15 from there)
inline constexpr float kSub = 0.010f;         // the palm goes in steps of this at the most (shorter than its balls are thick)
inline constexpr float kGain = 2.5f;          // along something: no more than so many times the real hand's own way ...
inline constexpr float kOwn = 0.20f;          // ... and so much of its own (m/s) while it's behind
inline constexpr float kFree = 3.0f;          // nothing between: to the real hand at so many metres a second ...
inline constexpr float kFreeMost = 0.045f;    // ... no more than this a picture (1/72 s) ...
inline constexpr float kFreeShare = 0.36f;    // ... the last of it by this share of what's left
inline constexpr float kTurn = 6.5f;          // degrees a picture (1/72 s) it turns of its own, along something slowly
inline constexpr float kTurnEase = 0.030f;    // seconds
inline constexpr float kKeepAll = 95.0f, kKeepNone = 115.0f;  // degrees: a hand laid already goes round an edge laid, the real one turned to it so far (palmflat.h's kTurnAll, kTurnNone: one that comes to a face)
inline constexpr float kProbe = 0.012f;       // the places its turn is by: so far over its skin
inline constexpr float kFar = 0.09f;          // ... what's further off says nothing
inline constexpr float kNearer = 0.02f, kNearerShare = 0.20f;  // round an edge: a place nearer to the real palm by this and by this share of the way
inline constexpr float kCutFirst = 0.030f, kCutPer = 0.7f, kCutMost = 0.09f;  // ... that one no deeper past the other side than the first and so much for each metre it was slid before, the last at most
inline constexpr float kRoundMost = 0.26f;    // ... no further than this along the surface
inline constexpr float kClearFor = 0.15f;     // behind something: his shoulder sees the real hand so long (seconds)
inline constexpr float kRoundFor = 0.45f;     // ... it comes round in this, or it's let through
inline constexpr float kArm = 0.72f;          // never further from the shoulder
inline constexpr float kSkinMost = 0.0011f;   // the deepest skin, pressed
inline constexpr float kSkinTo = 0.0007f;     // ... brought out to this
inline constexpr float kLowMost = 0.010f;     // let down till its skin touches, no further than this
inline constexpr float kFarSkin = 0.030f;     // how far off a face is still measured to the skin

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The faces near the hand, made ready.

struct Tri {
    float n[3], d;              // over it: Dot(n, x) - d
    float m[3][3], c[3];        // past its side i (in its plane): Dot(m[i], x) - c[i]
    float p[3][3], e[3][3], len[3];  // its corners, its sides' ways and lengths
    float u[3][3];              // in the face past side i, away from that side (none there: 0)
    int8_t side[3], corner[3];  // a place nearest to that side, that corner is outside (1), inside (-1), as its plane says (0)
    bool sheet = false;
    int16_t shell = 0, of = 0;  // one number for a thing's faces (its top and its underside don't meet near a hand); its own in Near
};
inline constexpr int kTris = 200;
struct Faces {
    int count = 0;
    Tri t[kTris];
};
inline void Ready(const nearfaces::Near& w, int k, bool turned, Tri& t) {
    const nearfaces::Face& f = w.face[k];
    const float s = turned ? -1.0f : 1.0f;
    for (int i = 0; i < 3; ++i)
        t.n[i] = f.n[i] * s;
    t.d = Dot(t.n, f.p[0]);
    t.sheet = f.sheet, t.of = static_cast<int16_t>(k);
    int8_t type[3];
    for (int i = 0; i < 3; ++i) {
        std::memcpy(t.p[i], f.p[i], sizeof(t.p[i]));
        Less(f.p[(i + 1) % 3], f.p[i], t.e[i]);
        t.len[i] = Unit(t.e[i]);
        Cross(t.e[i], f.n, t.m[i]);
        t.c[i] = Dot(t.m[i], f.p[i]);
        nearfaces::Edge e = f.edge[i];
        if (turned && (e == nearfaces::kConvex || e == nearfaces::kConcave))
            e = e == nearfaces::kConvex ? nearfaces::kConcave : nearfaces::kConvex;
        type[i] = e == nearfaces::kFlat ? 0 : e == nearfaces::kConcave ? -1 : 1;
        t.u[i][0] = t.u[i][1] = t.u[i][2] = 0.0f;
        if (f.next[i] >= 0)
            Cross(t.e[i], w.face[f.next[i]].n, t.u[i]);  // (that one goes along this side the other way: its own inside)
        t.side[i] = type[i];
    }
    for (int i = 0; i < 3; ++i) {
        const int8_t a = type[i], b = type[(i + 2) % 3];
        t.corner[i] = a == b ? a : a + b > 0 ? 1 : a + b < 0 ? 0 : 0;
    }
}
// Is a face within r of x, by its planes (a little more than those that are).
inline bool Reaches(const nearfaces::Face& f, const float* x, float r) {
    float a[3];
    Less(x, f.p[0], a);
    if (std::fabs(Dot(f.n, a)) > r)
        return false;
    for (int i = 0; i < 3; ++i) {
        const float lo = std::fmin(f.p[0][i], std::fmin(f.p[1][i], f.p[2][i])), hi = std::fmax(f.p[0][i], std::fmax(f.p[1][i], f.p[2][i]));
        if (x[i] < lo - r || x[i] > hi + r)
            return false;
    }
    return true;
}
inline bool Reaches(const Tri& t, const float* x, float r) {
    if (std::fabs(Dot(t.n, x) - t.d) > r)
        return false;
    for (int i = 0; i < 3; ++i)
        if (Dot(t.m[i], x) - t.c[i] > r)
            return false;
    return true;
}
// How far x is from a face: over it, under it (negative) as the places next to it say; q: the nearest place, on: as nearfaces::Closest has it.
inline float Off(const Tri& t, const float* x, float* q, int* on = nullptr) {
    const float h = Dot(t.n, x) - t.d;
    int best = -1;
    float least = FLT_MAX;
    for (int i = 0; i < 3; ++i) {
        if (Dot(t.m[i], x) - t.c[i] <= 0.0f)
            continue;
        float a[3];
        Less(x, t.p[i], a);
        const float s = Within(Dot(a, t.e[i]), 0.0f, t.len[i]);
        float at[3], b[3];
        Add(t.p[i], t.e[i], s, at);
        Less(x, at, b);
        if (const float d = Dot(b, b); d < least) {
            least = d, best = s <= 0.0f ? 4 + i : s >= t.len[i] ? 4 + (i + 1) % 3 : 1 + i;
            std::memcpy(q, at, sizeof(at));
        }
    }
    if (on)
        *on = best < 0 ? 0 : best;
    if (best < 0) {
        Add(x, t.n, -h, q);
        return h;
    }
    const int8_t says = best >= 4 ? t.corner[best - 4] : t.side[best - 1];
    const float d = std::sqrt(least);
    return says > 0 || (says == 0 && h >= 0.0f) ? d : -d;
}
// Whether x's nearest place on it, on a side or corner of it (Off's on), is the nearest on the faces past those too.
inline bool Own(const Tri& t, const float* x, const float* q, int on) {
    if (on == 0)
        return true;
    float a[3];
    Less(x, q, a);
    if (on < 4)
        return Dot(a, t.u[on - 1]) <= 1e-6f;
    return Dot(a, t.u[on - 4]) <= 1e-6f && Dot(a, t.u[(on - 4 + 2) % 3]) <= 1e-6f;
}
// The faces within r of x, each thing's one after another. from: a place in the open: a sheet is seen from there.
inline void Gather(const nearfaces::Near& w, const float* x, float r, const float* from, Faces& o) {
    static thread_local int16_t at[nearfaces::kFacesMost], stack[nearfaces::kFacesMost];
    o.count = 0;
    int left = 0;
    for (int k = 0; k < w.count; ++k)
        at[k] = Reaches(w.face[k], x, r) ? (++left, static_cast<int16_t>(-2)) : static_cast<int16_t>(-1);
    int16_t shell = 0;
    for (int g = 0; g < w.count && left > 0 && o.count < kTris; ++g) {
        if (at[g] != -2)
            continue;
        const int thing = w.face[g].thing;
        for (int k = g; k < w.count && left > 0 && o.count < kTris; ++k) {
            if (at[k] != -2 || w.face[k].thing != thing)
                continue;
            const int first = o.count;
            int n = 0;
            stack[n++] = static_cast<int16_t>(k), at[k] = -3;
            while (n > 0 && o.count < kTris) {
                const int j = stack[--n];
                --left;
                Ready(w, j, false, o.t[o.count]);
                o.t[o.count++].shell = shell;
                for (int i = 0; i < 3; ++i)
                    if (const int next = w.face[j].next[i]; next >= 0 && at[next] == -2 && w.face[next].thing == thing)
                        stack[n++] = static_cast<int16_t>(next), at[next] = -3;
            }
            if (o.t[first].sheet) {
                float least = FLT_MAX, over = 1.0f, q[3];
                for (int i = first; i < o.count; ++i)
                    if (const float d = Off(o.t[i], from, q); std::fabs(d) < least)
                        least = std::fabs(d), over = d;
                for (int i = first; i < o.count && over < 0.0f; ++i)
                    Ready(w, o.t[i].of, true, o.t[i]), o.t[i].shell = shell;
            }
        }
        ++shell;
    }
}
// The nearest of all: under it (negative) where x is inside of any thing.
inline float Nearest(const Faces& w, const float* x, float most, float* q, int* of) {
    float least = most;
    *of = -1;
    for (int i = 0; i < w.count;) {
        const int16_t shell = w.t[i].shell;
        float best = most, d = most, at[3] = {};
        int by = -1;
        for (; i < w.count && w.t[i].shell == shell; ++i) {
            float a[3];
            if (std::fabs(Dot(w.t[i].n, x) - w.t[i].d) >= best)
                continue;
            const float o = Off(w.t[i], x, a);
            if (std::fabs(o) < best || (by >= 0 && o > 0.0f && d < 0.0f && std::fabs(o) < best * 1.0005f))
                best = std::fabs(o), d = o, by = i, std::memcpy(at, a, sizeof(at));
        }
        if (by >= 0 && d < least)
            least = d, *of = by, std::memcpy(q, at, sizeof(at));
    }
    return least;
}
// From a's side in through a face on the way to b: which, and where (0 to 1).
inline int Crossed(const Faces& w, const float* a, const float* b, float* share = nullptr) {
    float first = 2.0f;
    int by = -1;
    for (int k = 0; k < w.count; ++k) {
        const Tri& t = w.t[k];
        const float ha = Dot(t.n, a) - t.d, hb = Dot(t.n, b) - t.d;
        if (!(ha >= 0.0f && hb < 0.0f))
            continue;
        const float s = ha / (ha - hb);
        if (s >= first)
            continue;
        float q[3];
        for (int i = 0; i < 3; ++i)
            q[i] = a[i] + (b[i] - a[i]) * s;
        if (Dot(t.m[0], q) <= t.c[0] && Dot(t.m[1], q) <= t.c[1] && Dot(t.m[2], q) <= t.c[2])
            first = s, by = k;
    }
    if (share && by >= 0)
        *share = first;
    return by;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The palm as a few balls inside its own thickness, and its way along the faces.

inline constexpr int kBalls = 6;
// (Ahead to the fingers, to the little finger's side, out of the back of the hand, how thick: from the palm's middle, by the gloves' own knuckles and skins.)
inline constexpr float kBall[kBalls][4] = {{0.000f, 0.000f, 0.022f, 0.020f},   {0.038f, -0.032f, 0.017f, 0.014f}, {0.040f, -0.002f, 0.017f, 0.014f},
                                           {0.024f, 0.028f, 0.017f, 0.014f}, {-0.042f, -0.024f, 0.017f, 0.014f}, {-0.042f, 0.022f, 0.017f, 0.014f}};
struct Balls {
    float at[kBalls][3], r[kBalls];
    int count = kBalls;
};
struct Frame_ {  // (a skin's own ways, in the gloves' bind space)
    float ahead[3], aside[3], up[3];
};
inline void FrameOf(const palmflat::Skin& s, Frame_& o) {
    const palmflat::Rig& r = palmflat::TheRig();
    for (int i = 0; i < 3; ++i)
        o.up[i] = -s.down[i];
    Unit(o.up);
    Less(r.joint[2][3], r.joint[2][0], o.ahead);
    Add(o.ahead, o.up, -Dot(o.ahead, o.up), o.ahead);
    Unit(o.ahead);
    Cross(o.up, o.ahead, o.aside);
}
inline void BallsOf(const Frame_& f, const float* m, Balls& o) {
    for (int b = 0; b < kBalls; ++b) {
        float v[3];
        for (int i = 0; i < 3; ++i)
            v[i] = f.ahead[i] * kBall[b][0] + f.aside[i] * kBall[b][1] + f.up[i] * kBall[b][2];
        Turn(m, v, o.at[b]);
        o.r[b] = kBall[b][3];
    }
    o.count = kBalls;
}
struct Touch {
    static constexpr int kMost = 6;
    float n[kMost][3];
    int of[kMost];
    int count = 0;
    void Put(const float* v, int by) {
        for (int i = 0; i < count; ++i)
            if (Dot(n[i], v) > 0.9962f)
                return;
        if (count < kMost)
            std::memcpy(n[count], v, sizeof(n[0])), of[count++] = by;
    }
};
// Out of every face its balls are in, the shortest way; what they touch then.
inline void Settle(const Faces& w, const Balls& b, float* p, Touch& touch) {
    constexpr float kHair = 0.0004f;
    for (int turn = 0; turn < 10; ++turn) {
        bool moved = false;
        touch.count = 0;
        for (int k = 0; k < b.count; ++k) {
            float c[3];
            for (int i = 0; i < 3; ++i)
                c[i] = p[i] + b.at[k][i];
            for (int j = 0; j < w.count; ++j) {
                const Tri& t = w.t[j];
                const float h = Dot(t.n, c) - t.d, r = b.r[k];
                if (h > r + kHair || h < -r)
                    continue;
                float q[3], v[3];
                int on;
                const float d = Off(t, c, q, &on);
                if (d > r + kHair || d <= 1e-6f || !Own(t, c, q, on))
                    continue;
                for (int i = 0; i < 3; ++i)
                    v[i] = (c[i] - q[i]) / d;
                touch.Put(v, j);
                if (const float by = r - d; by > 0.00002f) {
                    moved = moved || by > 0.00005f;
                    Add(p, v, by, p), Add(c, v, by, c);
                }
            }
        }
        if (!moved)
            break;
    }
}
// What's left of a way once nothing of it goes into what's touched.
inline void Along(const Touch& touch, float* v) {
    for (int turn = 0; turn < 6; ++turn) {
        bool in = false;
        for (int i = 0; i < touch.count; ++i)
            if (const float d = Dot(v, touch.n[i]); d < -1e-7f)
                Add(v, touch.n[i], -d, v), in = true;
        if (!in)
            break;
    }
}
// Toward a goal, no further than `most` in all. Returns the way it went.
inline float Roll(const Faces& w, const Balls& b, const float* goal, float most, float* p, Touch& touch) {
    float went = 0.0f;
    for (int step = 0; step < 48 && most > 1e-6f; ++step) {
        float v[3];
        Less(goal, p, v);
        Along(touch, v);
        const float left = Length(v);
        if (left < 1e-5f)
            break;
        const float by = std::fmin(std::fmin(left, kSub), most), was[3] = {p[0], p[1], p[2]};
        Add(p, v, by / left, p);
        Settle(w, b, p, touch);
        const float did = solid::Apart(was, p);
        went += did, most -= std::fmax(did, 0.25f * by);
        if (did < 0.02f * by)
            break;
    }
    return went;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The skin against the faces, four points at a time.

struct Seen {  // the faces as a part of the hand sees them
    static constexpr int kMost = 96;
    int count = 0;
    Tri t[kMost];
};
inline void SeenFrom(const Tri& t, const float* place, Tri& o) {
    const float at[3] = {place[3], place[7], place[11]};
    TurnBack(place, t.n, o.n);
    o.d = t.d - Dot(t.n, at);
    for (int i = 0; i < 3; ++i) {
        float v[3];
        TurnBack(place, t.m[i], o.m[i]);
        o.c[i] = t.c[i] - Dot(t.m[i], at);
        Less(t.p[i], at, v);
        TurnBack(place, v, o.p[i]);
        TurnBack(place, t.e[i], o.e[i]);
        o.len[i] = t.len[i], o.side[i] = t.side[i], o.corner[i] = t.corner[i];
    }
    o.sheet = t.sheet, o.shell = t.shell, o.of = t.of;
}
template <class From>
inline void Pick(const From& w, const float* middle, float r, const float* place, Seen& o) {
    o.count = 0;
    for (int i = 0; i < w.count && o.count < Seen::kMost; ++i)
        if (Reaches(w.t[i], middle, r))
            SeenFrom(w.t[i], place, o.t[o.count++]);
}
// How near many points come to the faces (inside: negative; nothing within kFarSkin: that), each first turned by (c, s) in the first two of its numbers and moved by (ox, oy).
// each: every point's own, where that's wanted.
inline float Least(const Seen& w, const float* x, const float* y, const float* z, int n, float c = 1.0f, float si = 0.0f, float ox = 0.0f, float oy = 0.0f, float* each = nullptr) {
    if (n <= 0 || w.count <= 0) {
        for (int i = 0; each && i < n; ++i)
            each[i] = kFarSkin;
        return kFarSkin;
    }
    float few[3][4];
    const bool little = n < 4;
    const int given = n;
    if (little) {
        for (int i = 0; i < 4; ++i)
            few[0][i] = x[i < n ? i : n - 1], few[1][i] = y[i < n ? i : n - 1], few[2][i] = z[i < n ? i : n - 1];
        x = few[0], y = few[1], z = few[2], n = 4;
    }
    const __m128 zero = _mm_setzero_ps(), sign = _mm_set1_ps(-0.0f), C = _mm_set1_ps(c), S = _mm_set1_ps(si), OX = _mm_set1_ps(ox), OY = _mm_set1_ps(oy);
    const auto dot = [](const float* v, __m128 X, __m128 Y, __m128 Z) {
        return _mm_add_ps(_mm_add_ps(_mm_mul_ps(X, _mm_set1_ps(v[0])), _mm_mul_ps(Y, _mm_set1_ps(v[1]))), _mm_mul_ps(Z, _mm_set1_ps(v[2])));
    };
    const auto pick = [](__m128 mask, __m128 a, __m128 b) { return _mm_or_ps(_mm_and_ps(mask, a), _mm_andnot_ps(mask, b)); };
    __m128 all = _mm_set1_ps(kFarSkin);
    for (int i = 0; i < n; i += 4) {
        const int k = i + 4 <= n ? i : n - 4;
        const __m128 a = _mm_loadu_ps(x + k), b = _mm_loadu_ps(y + k), Z = _mm_loadu_ps(z + k);
        const __m128 X = _mm_add_ps(_mm_sub_ps(_mm_mul_ps(a, C), _mm_mul_ps(b, S)), OX), Y = _mm_add_ps(_mm_add_ps(_mm_mul_ps(a, S), _mm_mul_ps(b, C)), OY);
        __m128 least = _mm_set1_ps(kFarSkin);
        for (int j = 0; j < w.count;) {
            const int16_t shell = w.t[j].shell;
            __m128 best = _mm_set1_ps(kFarSkin * kFarSkin), in = zero;
            for (; j < w.count && w.t[j].shell == shell; ++j) {
                const Tri& t = w.t[j];
                const __m128 h = _mm_sub_ps(dot(t.n, X, Y, Z), _mm_set1_ps(t.d)), hh = _mm_mul_ps(h, h);
                if (_mm_movemask_ps(_mm_cmplt_ps(hh, best)) == 0)
                    continue;
                __m128 d2 = _mm_set1_ps(FLT_MAX), says = zero, past = zero;
                for (int e = 0; e < 3; ++e) {
                    const __m128 over = _mm_cmpgt_ps(_mm_sub_ps(dot(t.m[e], X, Y, Z), _mm_set1_ps(t.c[e])), zero);
                    if (_mm_movemask_ps(over) == 0)
                        continue;
                    past = _mm_or_ps(past, over);
                    const __m128 px = _mm_sub_ps(X, _mm_set1_ps(t.p[e][0])), py = _mm_sub_ps(Y, _mm_set1_ps(t.p[e][1])), pz = _mm_sub_ps(Z, _mm_set1_ps(t.p[e][2]));
                    const __m128 on = dot(t.e[e], px, py, pz), len = _mm_set1_ps(t.len[e]), s = _mm_min_ps(_mm_max_ps(on, zero), len);
                    const __m128 qx = _mm_sub_ps(px, _mm_mul_ps(s, _mm_set1_ps(t.e[e][0]))), qy = _mm_sub_ps(py, _mm_mul_ps(s, _mm_set1_ps(t.e[e][1]))), qz = _mm_sub_ps(pz, _mm_mul_ps(s, _mm_set1_ps(t.e[e][2])));
                    const __m128 dd = _mm_add_ps(_mm_add_ps(_mm_mul_ps(qx, qx), _mm_mul_ps(qy, qy)), _mm_mul_ps(qz, qz));
                    const __m128 nearer = _mm_and_ps(over, _mm_cmplt_ps(dd, d2));
                    d2 = pick(nearer, dd, d2);
                    const __m128 first = _mm_cmple_ps(on, zero), last = _mm_cmpge_ps(on, len);
                    const __m128 its = pick(first, _mm_set1_ps(t.corner[e]), pick(last, _mm_set1_ps(t.corner[(e + 1) % 3]), _mm_set1_ps(t.side[e])));
                    says = pick(nearer, its, says);
                }
                d2 = pick(past, d2, hh);
                const __m128 under = _mm_or_ps(_mm_cmplt_ps(says, zero), _mm_and_ps(_mm_cmpeq_ps(says, zero), _mm_cmplt_ps(h, zero)));
                d2 = pick(_mm_and_ps(under, past), _mm_mul_ps(d2, _mm_set1_ps(1.001f)), d2);  // (as near to one that says it's outside: it is)
                const __m128 take = _mm_cmplt_ps(d2, best);
                best = pick(take, d2, best), in = pick(take, under, in);
            }
            const __m128 far_ = _mm_cmpge_ps(best, _mm_set1_ps(kFarSkin * kFarSkin));
            __m128 d = _mm_xor_ps(_mm_sqrt_ps(best), _mm_and_ps(in, sign));
            d = pick(far_, _mm_set1_ps(kFarSkin), d);
            least = _mm_min_ps(least, d);
        }
        if (each) {
            float o[4];
            _mm_storeu_ps(o, least);
            for (int e = 0; e < 4 && k + e < given; ++e)
                each[k + e] = o[e];
        }
        all = _mm_min_ps(all, least);
    }
    float o[4];
    _mm_storeu_ps(o, all);
    return std::fmin(std::fmin(o[0], o[1]), std::fmin(o[2], o[3]));
}
// From one place of the hand's own bones to the next: in through a face, which.
inline int Cut(const Seen& w, const float* a, const float* b) {
    float first = 2.0f;
    int by = -1;
    for (int k = 0; k < w.count; ++k) {
        const Tri& t = w.t[k];
        const float ha = Dot(t.n, a) - t.d, hb = Dot(t.n, b) - t.d;
        if (!(ha >= 0.0f && hb < 0.0f))
            continue;
        const float s = ha / (ha - hb);
        if (s >= first)
            continue;
        float q[3];
        for (int i = 0; i < 3; ++i)
            q[i] = a[i] + (b[i] - a[i]) * s;
        if (Dot(t.m[0], q) <= t.c[0] && Dot(t.m[1], q) <= t.c[1] && Dot(t.m[2], q) <= t.c[2])
            first = s, by = k;
    }
    return by;
}

// How near a finger's parts from `from` on come to the faces (as seen from its knuckle, along, down and across it), with these bends. Its bone through one: all the way in.
inline float Room(const palmflat::Fold& o, int f, const Seen& s, const float* degrees, int from) {
    float x = 0.0f, y = 0.0f, turn = 0.0f, room = FLT_MAX;
    const palmflat::FingerSkin& skin = o.finger[f];
    float a[3] = {0.0f, 0.0f, o.across[f][0]};
    for (int k = 0; k < 3; ++k) {
        turn += degrees[k] * kDeg;
        const float c = std::cos(turn), n = std::sin(turn);
        if (k >= from)
            room = std::fmin(room, Least(s, skin.x[k], skin.y[k], skin.z[k], skin.count[k], c, n, x, y));
        const float* b = k < 2 ? o.bone[f][k] : o.bone[f][1];
        const float share = k < 2 ? 1.0f : 0.8f, bx = (b[0] * c - b[1] * n) * share, by = (b[0] * n + b[1] * c) * share;
        x += bx, y += by;
        const float e[3] = {x, y, k < 2 ? o.across[f][k + 1] : o.across[f][2]};
        if (Cut(s, a, e) >= 0)
            return -1.0f;
        std::memcpy(a, e, sizeof(a));
    }
    return room;
}
// palmflat.h's CloseFinger on the exact faces: each joint from as far back as it goes till its skin touches, the others in their arch; loose over an edge.
inline float CloseFinger(const palmflat::Fold& o, int f, const Seen& hand, float press, float* degrees, const float* was) {
    using namespace palmflat;
    const Rig& r = TheRig();
    const Q apart = About(r.palm, kApart[f - 1] + (kApartPressed[f - 1] - kApart[f - 1]) * press);
    float along[3], down[3], across[3], own[12], middle[3];
    Turn(apart, r.along[f], along), Turn(apart, r.down[f], down), Turn(apart, r.bend[f], across);
    Columns(along, down, across, r.joint[f][0], own);
    Seen s;
    Add(r.joint[f][0], along, 0.045f, middle);
    Pick(hand, middle, 0.095f, own, s);
    const float least[3] = {kKnuckleLeast, kMiddleLeast, kLastLeast + (kLastLeastPressed - kLastLeast) * press}, give = -kSquash * press;
    const float arch[3] = {least[0], kArchMiddle[f - 1] + (kArchMiddlePressed[f - 1] - kArchMiddle[f - 1]) * press, kArchLast[f - 1] + (kArchLastPressed[f - 1] - kArchLast[f - 1]) * press};
    degrees[0] = least[0], degrees[1] = arch[1], degrees[2] = arch[2];
    float loose = 0.0f;
    for (int k = 0; k < 3; ++k) {
        const float most = kLoose[f - 1][k] + palmflat::kReach[k];
        float low = least[k], high = most;
        int halves = 9;
        const auto room = [&](float d) {
            degrees[k] = d;
            return glideride::Room(o, f, s, degrees, k);
        };
        if (s.count == 0) {
            degrees[k] = kLoose[f - 1][k], loose = 1.0f;
            continue;
        }
        if (was && was[k] > low && was[k] < high) {
            if (room(was[k]) >= give) {
                if (room(was[k] + kHair) < give) {
                    degrees[k] = was[k];
                    continue;
                }
                low = was[k];
                if (const float d = low + 2.4f; d < high && room(d) < give)
                    high = d, halves = 5;
            } else {
                high = was[k];
                if (const float d = high - 2.4f; d > low && room(d) >= give)
                    low = d, halves = 5;
            }
        }
        if (halves == 9) {
            if (high == most) {
                const float left = room(high);
                if (left >= give) {
                    const float share = Smooth(0.004f, 0.012f, left - give);
                    degrees[k] = high - palmflat::kReach[k] * share;
                    if (k < 2)
                        loose = std::fmax(loose, share);
                    continue;
                }
            }
            if (low == least[k] && room(low) < give) {
                degrees[k] = k == 0 ? low : std::fmax(low, 0.0f);
                continue;
            }
        }
        for (int i = 0; i < halves; ++i) {
            const float mid = 0.5f * (low + high);
            (room(mid) >= give ? low : high) = mid;
        }
        degrees[k] = low;
    }
    return loose;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// One hand.

struct Core {
    bool have = false;
    int origin[3] = {};
    float p[3] = {};               // the palm's middle as the balls have it (less origin)
    float at[3] = {};              // ... as it was drawn, its skin on what it touches
    float real[3] = {};            // the real one the picture before
    float realTurn[12] = {};
    Q off;                         // how it's turned from the real one
    float n[3] = {};               // the way out where it is
    bool under = false;            // ... there is one
    float was[3] = {};             // the palm as that was looked for last
    float lay = 0.0f;              // laid on that, 0 to 1
    bool on = false;               // it touches something
    bool blocked = false;          // ... and that keeps it from the real one
    int thing = 0, material = -1;
    uint8_t what = 0;
    float speed[3] = {};           // what it touches goes so fast itself
    float landed[3] = {}, slid = 0.0f;   // where the real one was as it came onto that; the furthest it was from there along it
    bool keeps = false;            // it was laid as it came here
    bool over = false;             // on its way round an edge ...
    float overN[3] = {};           // ... to a face with this way out
    float tried[3] = {};           // the real one, when no way round was found last
    float clear = 0.0f, round = 0.0f;    // seconds: his shoulder sees the real one; it's coming round
    float low = 0.0f;              // let down so far onto its skin
    bool haveLaid = false;
    palmflat::Laid laid, closed;
    int rests = 0;
    float give[5] = {};            // each finger: how far it's bent out of the way (degrees at its knuckle; the others by it)
    int8_t giveWay[5] = {};
    float offFor = 1.0f, comes = 0.0f;
    bool drawn = false;            // the last picture had it elsewhere than the real one
    unsigned long long now = 0;
    const char* why = "nothing near";
    float skin = 0.0f;             // held out so far by its skin or a finger, the balls in nothing
};
struct Shown {                     // the last picture's hand, its skin in nothing
    bool have = false;
    float at[3] = {}, late = 0.0f; // its palm's middle; for how long it has been behind where it's to be
    float turn[12] = {};           // (the glove's own turn)
    float glove[12] = {}, bones[handpose::kBones][12] = {};
};
struct State : Core {
    Shown shown;
    palmflat::Fold fold;
    Frame_ frame;
};

inline void Forget(State& s) {
    s.have = s.drawn = s.on = s.blocked = s.over = s.haveLaid = s.shown.have = false;
}
// Where the palm's middle was drawn the picture before (the world less this origin); false: as tracked, or not known.
inline bool Drawn(const State& s, const int origin[3], float* at) {
    if (!s.have || !s.drawn)
        return false;
    for (int i = 0; i < 3; ++i)
        at[i] = s.p[i] + static_cast<float>(s.origin[i] - origin[i]);
    return true;
}

// The way out where the palm is: of the nearest places under its middle, its heel and its knuckles, each the more the nearer. false: nothing near. gap: how far off the middle is.
inline bool WayOut(const Faces& w, const Frame_& f, const float* m, const float* p, const float* before, float* n, float* gap) {
    static constexpr float kAt[6][3] = {{0.0f, 0.0f, 0.50f}, {-0.045f, 0.0f, 0.20f}, {0.036f, -0.034f, 0.075f}, {0.042f, -0.013f, 0.075f}, {0.036f, 0.010f, 0.075f}, {0.026f, 0.030f, 0.075f}};
    constexpr float kBlend = 0.006f;
    float sum[3] = {}, least = FLT_MAX;
    for (int k = 0; k < 6; ++k) {
        float v[3], x[3];
        for (int i = 0; i < 3; ++i)
            v[i] = f.ahead[i] * kAt[k][0] + f.aside[i] * kAt[k][1] + f.up[i] * kProbe;
        Turn(m, v, x);
        Add(x, p, 1.0f, x);
        struct {
            float d, v[3], q[3];
        } met[12];
        int n_ = 0;
        float nearest = kFar;
        for (int j = 0; j < w.count; ++j) {
            const Tri& t = w.t[j];
            const float h = Dot(t.n, x) - t.d;
            if (std::fabs(h) > nearest + kBlend)
                continue;
            float q[3];
            int on;
            const float d = Off(t, x, q, &on);
            if (d <= 1e-5f || d > nearest + kBlend || !Own(t, x, q, on))
                continue;
            bool same = false;
            for (int i = 0; i < n_ && !same; ++i)
                same = solid::Apart(met[i].q, q) < 0.0015f;
            if (same)
                continue;
            nearest = std::fmin(nearest, d);
            if (n_ == 12) {
                int worst = 0;
                for (int i = 1; i < 12; ++i)
                    worst = met[i].d > met[worst].d ? i : worst;
                if (met[worst].d <= d)
                    continue;
                met[worst] = met[--n_];
            }
            met[n_].d = d;
            for (int i = 0; i < 3; ++i)
                met[n_].v[i] = (x[i] - q[i]) / d;
            std::memcpy(met[n_++].q, q, sizeof(q));
        }
        if (n_ == 0)
            continue;
        const float off = std::fmax(nearest - kProbe, 0.0f), w0 = kAt[k][2] / (1.0f + off * off / (0.03f * 0.03f));
        least = std::fmin(least, off + (k == 0 ? 0.0f : 0.012f));
        float one[3] = {}, all = 0.0f;
        for (int i = 0; i < n_; ++i) {
            const float s = 1.0f - (met[i].d - nearest) / kBlend;
            if (s <= 0.0f)
                continue;
            const float by = s * s * (0.12f + std::fmax(before ? Dot(before, met[i].v) : 1.0f, 0.0f));  // (another wall it doesn't lie on says little)
            Add(one, met[i].v, by, one), all += by;
        }
        if (Unit(one) > 1e-6f)
            Add(sum, one, w0 * Within(all / 0.12f, 0.0f, 1.0f), sum);
    }
    *gap = least;
    if (least >= kFar || !(Unit(sum) > 1e-6f))
        return false;
    std::memcpy(n, sum, sizeof(sum));
    return true;
}

// Round an edge from inside: the place of the surface nearest to a real palm in there, if that's clearly nearer than where it's drawn and the surface goes there from here, past no
// more than an edge or two. keep: it's on its way to a face with that way out.
inline bool Seek(const nearfaces::Near& w, const Balls& b, const float* p, const float* n, const float* real, float slid, const float* keep, float* goal, float* way) {
    const float now = solid::Apart(p, real);
    const float most = std::fmin(std::fmin(kCutFirst + kCutPer * slid, kCutMost), now - (keep ? 0.0f : std::fmax(kNearer, kNearerShare * now)));
    if (!(most > 0.0f))
        return false;
    struct Found {
        float d = FLT_MAX, q[3], n[3];
    } found[4];
    for (int k = 0; k < w.count; ++k) {
        const nearfaces::Face& f = w.face[k];
        float a[3], q[3];
        Less(real, f.p[0], a);
        const float h = Dot(f.n, a), turned = Dot(f.n, n);
        if (h > 0.004f || h < -most - 0.02f || turned < -0.35f || turned > 0.94f)
            continue;
        const float d = nearfaces::Closest(f, real, q) - (keep && Dot(keep, f.n) > 0.9f ? 0.015f : 0.0f);
        if (d > most + 0.05f)
            continue;
        int at = -1;
        for (int i = 0; i < 4; ++i)
            if (found[i].d < FLT_MAX && Dot(found[i].n, f.n) > 0.9f)
                at = i;
        if (at < 0) {
            at = 0;
            for (int i = 1; i < 4; ++i)
                at = found[i].d > found[at].d ? i : at;
        }
        if (d < found[at].d)
            found[at].d = d, std::memcpy(found[at].q, q, sizeof(q)), std::memcpy(found[at].n, f.n, sizeof(q));
    }
    for (int turn = 0; turn < 3; ++turn) {
        int best = -1;
        for (int i = 0; i < 4; ++i)
            if (found[i].d <= most && (best < 0 || found[i].d < found[best].d))
                best = i;
        if (best < 0)
            return false;
        Found c = found[best];
        found[best].d = FLT_MAX;
        // (Something narrow, much the same to either side: he presses on it, no edge he follows.)
        bool narrow = false;
        for (int i = 0; i < 4 && !keep; ++i)
            narrow = narrow || (found[i].d < 1.6f * c.d + 0.01f && Dot(found[i].n, c.n) < -0.7f);
        if (narrow)
            continue;
        for (int i = 0; i < 3; ++i)
            goal[i] = c.q[i] + c.n[i] * (b.r[0] - 0.006f) - b.at[0][i];  // (the middle ball pressed a little on it)
        std::memcpy(way, c.n, sizeof(c.n));
        if (keep)
            return true;
        // Does the surface go there: a ball of its own sent along it.
        static thread_local Faces round;
        float mid[3];
        for (int i = 0; i < 3; ++i)
            mid[i] = 0.5f * (p[i] + c.q[i]);
        const float r = 0.5f * solid::Apart(p, c.q) + 0.06f;
        float from[3];
        Add(p, b.at[0], 1.0f, from);
        Gather(w, mid, r, from, round);
        Balls one;
        one.count = 1, one.r[0] = b.r[0];
        std::memcpy(one.at[0], b.at[0], sizeof(one.at[0]));
        float x[3] = {p[0], p[1], p[2]};
        Touch touch;
        Settle(round, one, x, touch);
        Roll(round, one, goal, kRoundMost, x, touch);
        if (solid::Apart(x, goal) < 0.015f)
            return true;
    }
    return false;
}

// How far a finger bends out of the way of what it's in at a share of all the way (0 to 1): back, or in toward the palm.
inline void Bent(const Q* pose, int f, int way, float share, float open, Q* o) {
    palmflat::Give g = palmflat::AllTheWay(pose, f, way, open);
    for (float& x : g.bend)
        x *= share;
    g.side *= share;
    palmflat::Given(pose, f, g, o);
}

struct Hand_ {  // a picture's own scratch
    Faces faces;
    Seen seen, part[6];
    palmflat::Moves moves;
    palmflat::Cloud cloud;
    float each[palmflat::kPointsMost];
};

enum class Did : uint8_t { kDone, kTracked, kDeep, kNot };
// One picture's try. how: 0 all of it; 1 without turning it any further than it was. kDeep: some of its skin is in something all the same.
inline Did Try(State& s, const palmflat::HandIn& in, const nearfaces::Near& w, palmflat::HandOut& out, int how) {
    namespace pf = palmflat;
    using pf::kSquash;
    static thread_local Hand_ h;
    out.set = false;
    const pf::Rig& rig = pf::TheRig();
    const pf::Skin& skin = *in.skin;
    const float dt = Within(in.dt, 0.0005f, 0.25f), rate = dt * 72.0f;

    // ---- The real hand ----
    float raised[12], real[3], down[3];
    std::memcpy(raised, in.glove, sizeof(raised));
    // (The solid world has a hand on the floor he's on lifted onto it, its lowest skin just over it. Where that floor's own faces are here they stop it themselves, and the lift isn't his hand's.)
    bool floor = false;
    float palm[3];
    Place(raised, skin.centre, palm);
    if (in.lift != 0.0f)
        for (int k = 0; k < w.count && !floor; ++k) {
            const nearfaces::Face& f = w.face[k];
            float q[3];
            floor = f.n[1] > 0.5f && nearfaces::Closest(f, palm, q) < 0.30f;
        }
    raised[7] += floor ? 0.0f : in.lift;
    for (int i = 0; i < 3; ++i)
        raised[i * 4 + 3] += in.plain[i];
    Place(raised, skin.centre, real);
    Turn(raised, skin.down, down);
    Unit(down);
    if (s.have && std::memcmp(s.origin, in.origin, sizeof(s.origin)) != 0)
        for (float* v : {s.p, s.at, s.real, s.landed, s.tried, s.was, s.shown.at})
            for (int i = 0; i < 3; ++i)
                v[i] += static_cast<float>(s.origin[i] - in.origin[i]);
    std::memcpy(s.origin, in.origin, sizeof(s.origin));
    if (s.have && solid::Apart(real, s.real) > 0.5f)
        Forget(s);  // (put somewhere else)
    const auto placed = [&](const Q& off, float* m) {  // (the glove turned so from the real one's; its place not yet)
        float rows[12] = {};
        pf::Rows(off, rows);
        solid::Then(rows, raised, m);
        m[3] = m[7] = m[11] = 0.0f;
    };
    bool begins = !s.have;
    if (begins) {
        s.off = Q{}, s.lay = 0.0f, s.on = s.blocked = s.over = false, s.slid = 0.0f, s.clear = s.round = 0.0f, s.low = 0.0f, s.haveLaid = false, s.offFor = 1.0f;
        std::memcpy(s.p, real, sizeof(real)), std::memcpy(s.real, real, sizeof(real));
        std::memcpy(s.realTurn, raised, sizeof(raised));
        for (int f = 0; f < 5; ++f)
            s.give[f] = 0.0f, s.giveWay[f] = pf::kStays;
        s.speed[0] = s.speed[1] = s.speed[2] = s.skin = 0.0f;
        s.keeps = s.under = false;
        s.have = true, s.drawn = s.shown.have = false;
    }
    float step = 0.0f, turned = 0.0f, went[3];
    {
        float carried[3];  // (its way on what it's on, where that goes itself)
        for (int i = 0; i < 3; ++i)
            went[i] = real[i] - s.real[i], carried[i] = went[i] - (s.on ? s.speed[i] * dt : 0.0f);
        step = Length(carried);
        float back[12], d[12];
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                back[i * 4 + j] = s.realTurn[j * 4 + i];
            back[i * 4 + 3] = 0.0f;
        }
        solid::Then(raised, back, d);
        turned = pf::Degrees(pf::FromRows(d));
    }
    if (s.on)
        for (int i = 0; i < 3; ++i)
            s.p[i] += s.speed[i] * dt, s.landed[i] += s.speed[i] * dt, s.shown.at[i] += s.speed[i] * dt;
    std::memcpy(s.real, real, sizeof(real)), std::memcpy(s.realTurn, raised, sizeof(raised));

    // ---- What's near ----
    float m[12], open_[3];
    placed(s.off, m);
    Turn(m, s.frame.up, open_);
    Add(s.p, open_, kBall[0][2], open_);
    const bool away = s.blocked || solid::Apart(s.p, real) > 1e-4f;
    Gather(w, s.p, kReach + (away ? 0.0f : 0.02f), open_, h.faces);
    if (h.faces.count == 0 && !away) {
        std::memcpy(s.p, real, sizeof(real)), std::memcpy(s.at, real, sizeof(real));
        s.off = Q{}, s.on = s.blocked = s.over = s.drawn = s.haveLaid = false, s.lay = 0.0f, s.low = 0.0f, s.offFor += dt, s.why = "nothing near";
        s.keeps = s.under = false, s.skin = 0.0f;
        for (float& g : s.give)
            g = 0.0f;
        s.shown.have = false;
        return Did::kTracked;
    }
    Balls balls;
    BallsOf(s.frame, m, balls);
    Touch touch;
    if (begins && in.haveShoulder) {
        // (Begun with the real hand in something: from his shoulder to where that begins.)
        float from[3], share = 1.0f, d[3];
        Less(in.shoulder, real, d);
        const float far_ = Unit(d);
        Add(real, d, std::fmin(far_, 0.40f), from);
        static thread_local Faces all;
        float mid[3];
        Add(real, d, 0.5f * std::fmin(far_, 0.40f), mid);
        Gather(w, mid, 0.5f * std::fmin(far_, 0.40f) + 0.05f, from, all);
        if (Crossed(all, from, real, &share) >= 0) {
            for (int i = 0; i < 3; ++i)
                s.p[i] = from[i] + (real[i] - from[i]) * share + d[i] * 0.05f;
            Settle(all, balls, s.p, touch);
            Add(s.p, balls.at[0], 1.0f, open_);
            Gather(w, s.p, kReach, open_, h.faces);
        }
    }

    // ---- Its turn ----
    pf::Joints own;
    pf::ReadJoints(in.bones, own);
    float open[5], openRoot[5], loosely = 0.0f;
    for (int f = 1; f < 5; ++f) {
        const float c = (pf::BendOf(own, f) - 45.0f) / 210.0f;
        open[f] = 1.0f - Smooth(pf::kCurlFrom, pf::kCurlTo, c), openRoot[f] = 1.0f - Smooth(pf::kCurlTo, 0.95f, c);
        loosely += 0.25f * open[f];
    }
    open[0] = openRoot[0] = 1.0f - Smooth(35.0f, 70.0f, std::fabs(pf::Degrees(Unit(own.of[0][0] * own.of[0][1] * own.of[0][2])) - 10.0f));
    if (in.thumbLies)
        open[0] = std::fmax(open[0], std::fmin(open[2], std::fmin(open[3], open[4]))), openRoot[0] = std::fmax(openRoot[0], open[0]);
    const float opened = Smooth(0.30f, 0.75f, loosely);
    float n[3] = {}, gap = kFar, facing[3];
    Turn(m, s.frame.up, facing);
    const bool under = WayOut(h.faces, s.frame, m, s.p, facing, n, &gap);
    if (under) {
        // (It goes over to another way out as it moves, not of itself to and fro where one is as near as the other.)
        const float k = s.under ? 1.0f - std::exp(-(solid::Apart(s.p, s.was) + 0.5f * step) / 0.010f - dt / 0.15f) : 1.0f;
        float v[3];
        for (int i = 0; i < 3; ++i)
            v[i] = s.n[i] + (n[i] - s.n[i]) * k;
        if (Unit(v) > 0.1f)
            std::memcpy(n, v, sizeof(n));
        std::memcpy(s.n, n, sizeof(n));
    }
    s.under = under;
    std::memcpy(s.was, s.p, sizeof(s.was));
    float lay = 0.0f, nearly = 0.0f, tilt = 0.0f;
    Q want;
    if (under) {
        const float into[3] = {-n[0], -n[1], -n[2]};
        tilt = pf::Angle(down, into);
        float reach = 0.0f;
        for (int f = 1; f < 5; ++f) {
            float tip[3];
            Place(in.bones[rig.bone[f][3]], rig.joint[f][3], tip);
            Less(tip, skin.centre, tip);
            Turn(raised, tip, tip);
            reach = std::fmax(reach, Dot(tip, into));
        }
        nearly = 1.0f - Smooth(0.0f, pf::kNear + pf::kNearReach * Within(reach, 0.0f, 0.12f), gap);
        // (Laid already it goes round an edge laid.)
        const bool close = s.on || gap < 0.03f, keeps = close && s.keeps;
        lay = opened * (1.0f - Smooth(keeps ? kKeepAll : pf::kTurnAll, keeps ? kKeepNone : pf::kTurnNone, tilt));
        s.keeps = close && (keeps ? lay > 0.05f : lay > 0.6f);
    }
    {
        const float to = lay * nearly, most = 0.09f * rate + step / 0.05f;  // (never at a stroke)
        s.lay += Within(to - s.lay, -most, most);
        if (under) {
            const float into[3] = {-n[0], -n[1], -n[2]};
            want = pf::Share(pf::Onto(down, into), s.lay);
        }
    }
    {
        // (The real one's own turn at once; what it's turned from that, eased, no more than so much a picture.)
        const Q d = Unit(want * pf::Back(s.off));
        const float a = pf::Degrees(d), most = (kTurn + std::fmax(step - 0.006f * rate, 0.0f) * 900.0f / std::fmax(rate, 0.2f)) * rate;
        const float by = std::fmin(a * (1.0f - std::exp(-dt / kTurnEase)) + 0.02f, most);
        s.off = a <= by ? want : Unit(pf::Share(d, by / a) * s.off);
        if (how > 0 && s.shown.have) {  // (as it was drawn, whatever the real one did)
            float back[12] = {}, rows[12];
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    back[i * 4 + j] = raised[j * 4 + i];
            solid::Then(s.shown.turn, back, rows);
            s.off = pf::FromRows(rows);
        }
    }
    placed(s.off, m);
    BallsOf(s.frame, m, balls);
    {
        // (Turned, or carried, into something: its middle still in the open, out of that; else by the nearest way out of it.)
        float c[3], q[3];
        Add(s.p, balls.at[0], 1.0f, c);
        int of;
        if (const float d = Nearest(h.faces, c, 0.12f, q, &of); of >= 0 && d < 0.0f)
            for (int i = 0; i < 3; ++i)
                s.p[i] += (q[i] - c[i]) * (1.0f + balls.r[0] / std::fmax(-d, 1e-4f));
        Settle(h.faces, balls, s.p, touch);
    }

    // ---- Where to ----
    float goal[3] = {real[0], real[1], real[2]};
    if (under && gap < pf::kSettleFrom) {
        // (The last centimetres onto what it's laid on.)
        float a[3];
        Less(real, s.p, a);
        const float high = gap + Dot(a, n);
        if (high > 0.0f && high < pf::kSettleFrom)
            Add(goal, n, -(high - pf::detail::Settled(high)) * s.lay, goal);
    }
    const float apart = solid::Apart(s.p, real);
    // Behind something, seen from his shoulder.
    bool clear = false;
    if (in.haveShoulder && (s.blocked || s.round > 0.0f) && apart > 0.03f) {
        clear = true;
        float share;
        for (int k = 0; k < w.count && clear; ++k)
            clear = !nearfaces::Through(w.face[k], in.shoulder, real, &share);
        if (clear) {  // (with room for a hand there)
            for (int k = 0; k < w.count && clear; ++k) {
                float q[3], x[3];
                Add(real, down, -0.016f, x);
                clear = nearfaces::Closest(w.face[k], x, q) > 0.010f;
            }
        }
    }
    s.clear = clear ? s.clear + dt : 0.0f;
    if (s.clear > kClearFor && s.round <= 0.0f)
        s.round = 1e-4f;
    if (s.round > 0.0f && !clear)
        s.round = 0.0f;
    bool let = false;
    if (s.round > 0.0f) {
        s.round += dt, s.over = false;
        s.why = "comes round to his side";
        let = s.round > kRoundFor;
        float d[3];
        Less(in.shoulder, real, d);
        const float long_ = Unit(d);
        for (float a = 0.0f; a < std::fmin(long_, 0.5f); a += 0.03f) {
            float x[3], from[3];
            Add(real, d, a, x);
            Add(s.p, balls.at[0], 1.0f, from);
            bool free_ = true;
            for (int k = 0; k < w.count && free_; ++k)
                free_ = !nearfaces::Through(w.face[k], from, x);
            if (free_) {
                std::memcpy(goal, x, sizeof(goal));
                break;
            }
        }
    }
    bool turns = false;
    if (s.blocked && s.on && under && s.round <= 0.0f && apart > kNearer) {
        float g[3], way[3];
        const bool anew = !s.over && solid::Apart(real, s.tried) > 0.004f;
        if ((s.over || anew) && Seek(w, balls, s.p, n, real, s.slid, s.over ? s.overN : nullptr, g, way)) {
            std::memcpy(goal, g, sizeof(g)), std::memcpy(s.overN, way, sizeof(way));
            s.over = turns = true;
            s.why = "round an edge";
        } else {
            if (anew)
                std::memcpy(s.tried, real, sizeof(real));
            s.over = false;
        }
    } else {
        s.over = false;
    }

    // ---- Along ----
    const float was[3] = {s.p[0], s.p[1], s.p[2]};
    float most;
    bool free_ = s.round > 0.0f;
    if (!free_ && !s.over && (!s.on || apart > 0.01f)) {  // (nothing between them, for the whole hand)
        free_ = true;
        for (int b = 0; b < kBalls && free_; ++b) {
            float from[3], to[3], q[3];
            Add(s.p, balls.at[b], 1.0f, from), Add(real, balls.at[b], 1.0f, to);
            for (int k = 0; k < w.count && free_; ++k)
                free_ = !nearfaces::Through(w.face[k], from, to);
            for (int k = 0; k < h.faces.count && free_; ++k)
                free_ = !Reaches(h.faces.t[k], to, balls.r[b]) || std::fabs(Off(h.faces.t[k], to, q)) > balls.r[b] - 0.004f;
        }
    }
    if (free_)
        most = std::fmin(step + std::fmin(std::fmin(kFree * dt, kFreeMost * rate), std::fmax(apart * (1.0f - std::pow(1.0f - kFreeShare, rate)), 0.003f * rate)), 0.40f);
    else
        most = kGain * step + 0.05f * turned * kDeg + kOwn * dt;
    if (let) {
        float d[3];
        Less(real, s.p, d);
        const float l = Length(d);
        Add(s.p, d, l > 1e-6f ? std::fmin(most, l) / l : 0.0f, s.p);
        touch.count = 0;
    } else {
        // (Faces enough for as far as it goes.)
        if (most > 0.02f && solid::Apart(goal, s.p) > 0.02f) {
            float mid[3], d[3];
            Less(goal, s.p, d);
            const float l = Length(d), by = std::fmin(l, most);
            Add(s.p, d, 0.5f * by / l, mid);
            Add(s.p, balls.at[0], 1.0f, open_);
            Gather(w, mid, kReach + 0.5f * by, open_, h.faces);
            Settle(h.faces, balls, s.p, touch);
        }
        const float over_ = most - Roll(h.faces, balls, goal, most, s.p, touch);
        // (... and down onto what it came over.)
        float d[3];
        Less(goal, s.p, d);
        if (touch.count == 0 && s.on && Length(d) > 1e-4f && Dot(d, s.n) < 0.0f) {
            Add(s.p, s.n, -std::fmin(std::fmin(0.004f + std::fmax(over_, 0.0f), -Dot(d, s.n)), 0.01f), s.p);
            Settle(h.faces, balls, s.p, touch);
        }
    }
    if (in.haveShoulder) {
        float d[3];
        Less(s.p, in.shoulder, d);
        if (const float l = Length(d); l > kArm && l > solid::Apart(real, in.shoulder)) {  // (he went on without it)
            Add(in.shoulder, d, kArm / l, s.p);
            Settle(h.faces, balls, s.p, touch);
        }
    }
    float rest[3];
    Less(real, s.p, rest);
    float beyond[3] = {rest[0], rest[1], rest[2]};
    s.blocked = touch.count > 0 && Length(rest) > 0.0005f;
    if (s.blocked) {
        Along(touch, beyond);
        s.blocked = Length(beyond) < 0.995f * Length(rest) || s.over;
    }
    // Onto it, off it.
    const bool was_ = s.on;
    const auto onto = [&](int face, const float* its) {
        const nearfaces::Face& f = w.face[face];
        s.thing = f.thing, s.material = f.material, s.what = f.what;
        std::memcpy(s.speed, f.v, sizeof(s.speed));
        if (!was_) {
            std::memcpy(s.landed, real, sizeof(real)), s.slid = 0.0f;
            const float comes = -Dot(in.velocity, its);
            if (s.offFor > 0.15f)
                out.landed = true, out.landSpeed = std::fmax(std::fmax(comes, s.comes), 0.0f);
        }
        s.on = true, s.offFor = 0.0f;
    };
    s.on = touch.count > 0;
    float way0[3] = {n[0], n[1], n[2]};
    if (s.on) {
        int by = touch.of[0];
        for (int i = 1; i < touch.count; ++i)
            if (under && Dot(touch.n[i], n) > Dot(touch.n[0], n))
                by = touch.of[i];
        onto(h.faces.t[by].of, touch.n[0]);
        float d[3];
        Less(real, s.landed, d);
        if (under)
            Add(d, n, -Dot(d, n), d), s.slid = std::fmax(s.slid, Length(d));
        if (!turns)
            s.why = s.blocked ? "along it" : "on it";
    } else {
        s.offFor += dt;
        s.speed[0] = s.speed[1] = s.speed[2] = 0.0f;
        if (s.round <= 0.0f)
            s.why = Length(rest) > 0.0005f ? "to the hand" : "near something";
        s.comes = under ? -Dot(in.velocity, n) : 0.0f;
    }

    // ---- Its skin and its fingers on the faces ----
    float glove[12], c[3];
    const auto put = [&](const float* p) {
        std::memcpy(glove, m, sizeof(glove));
        Turn(m, skin.centre, c);
        for (int i = 0; i < 3; ++i)
            glove[i * 4 + 3] = p[i] - c[i];
    };
    float at[3] = {s.p[0], s.p[1], s.p[2]};
    put(at);
    float press = 0.0f;
    if (s.on && under) {
        press = Within(-Dot(rest, n) / pf::kPress, 0.0f, 1.0f);
        press *= 2.0f - press;
    }
    const float flat = s.lay;
    // The faces as the glove sees them; the hand's own moves after are small, and said to them.
    {
        float mid[3];
        Turn(m, s.frame.ahead, mid);
        Add(at, mid, 0.035f, mid);
        Pick(h.faces, mid, 0.155f, glove, h.seen);
    }
    float shift[3] = {};  // (the hand's moves since, in the glove's own space; the faces as seen are moved the other way)
    const auto move = [&](const float* by) {  // (the world's)
        float v[3];
        TurnBack(m, by, v);
        for (int k = 0; k < h.seen.count; ++k) {
            Tri& t = h.seen.t[k];
            t.d -= Dot(t.n, v);
            for (int i = 0; i < 3; ++i) {
                t.c[i] -= Dot(t.m[i], v);
                Less(t.p[i], v, t.p[i]);
            }
        }
        Add(shift, v, 1.0f, shift);
        Add(at, by, 1.0f, at);
        put(at);
    };
    int by_ = -1;  // (the face its skin was brought out of)
    pf::Joints pose = own;
    float joint[5][4][3], lead[3];  // (each finger's joints as it's bent now, the last its tip; the middle ball's: that's in the open)
    Add(skin.centre, s.frame.up, kBall[0][2], lead);
    const auto bend = [&](int f, const Q* q) {
        float bones[3][12];
        pf::FingerBones(f, q, bones);
        std::memcpy(joint[f][0], rig.joint[f][0], sizeof(joint[f][0]));
        for (int d = 0; d < 3; ++d) {
            h.moves.Put(rig.bone[f][d + 1], bones[d]);
            Place(bones[d], rig.joint[f][d + 1], joint[f][d + 1]);
        }
        pf::PoseSkin(skin, h.moves, s.fold.base[f], s.fold.last[f], h.cloud);
    };
    // How deep points of the hand are, and the way out.
    const auto deep = [&](int a, int b, float* way) {  // (its fingers bent already: `joint`)
        const float d = Least(h.seen, h.cloud.x + a, h.cloud.y + a, h.cloud.z + a, b - a, 1.0f, 0.0f, 0.0f, 0.0f, h.each);
        if (d >= 0.0f || !way)
            return -d;
        int worst = 0;
        for (int i = 1; i < b - a; ++i)
            worst = h.each[i] < h.each[worst] ? i : worst;
        const float x[3] = {h.cloud.x[a + worst], h.cloud.y[a + worst], h.cloud.z[a + worst]};
        float least = 0.0f, v[3] = {};
        {
            // (Through which face it came from its own joint: the way out, however thin what it's in.)
            const pf::SkinPoint& p = skin.points[a + worst];
            const float* from = p.finger < 0 || p.part < 1 ? lead : joint[p.finger][p.part - 1];
            if (const int by = Cut(h.seen, from, x); by >= 0) {
                by_ = by;
                Turn(m, h.seen.t[by].n, way);
                return h.seen.t[by].d - Dot(h.seen.t[by].n, x);
            }
        }
        for (int i = 0; i < h.seen.count;) {
            const int16_t shell = h.seen.t[i].shell;
            float best = kFarSkin, its = kFarSkin, u[3] = {};
            int its_ = i;
            for (; i < h.seen.count && h.seen.t[i].shell == shell; ++i) {
                float q[3];
                if (const float o = Off(h.seen.t[i], x, q); std::fabs(o) < best) {
                    best = std::fabs(o), its = o, its_ = i;
                    for (int k = 0; k < 3; ++k)
                        u[k] = best > 1e-5f ? (q[k] - x[k]) / best : h.seen.t[i].n[k];
                }
            }
            if (its < least)
                least = its, by_ = its_, std::memcpy(v, u, sizeof(v));
        }
        Turn(m, v, way);
        return -d;
    };
    const float give = kSquash * press * flat;
    for (int b = 0; b < handpose::kBones; ++b)
        h.moves.Put(b, in.bones[b]);
    const bool any = h.seen.count > 0;
    if (any) {
        // The palm's own skin, the knuckles' with it: let down till it touches, or out.
        for (int f = 0; f < 5; ++f)
            bend(f, own.of[f]);
        pf::PoseSkin(skin, h.moves, 0, s.fold.palms, h.cloud);
        const auto palm = [&](float* way) {
            float d = deep(0, s.fold.palms, way);
            for (int f = 1; f < 5; ++f) {
                float v[3];
                if (const float e = deep(s.fold.base[f], s.fold.first[f], way ? v : nullptr); e > d) {
                    d = e;
                    if (way)
                        std::memcpy(way, v, sizeof(v));
                }
            }
            return d;
        };
        float way[3] = {};
        float d = palm(way);
        const float lower = s.on && under && d < 0.0f ? std::fmin(-d, kLowMost) * Smooth(0.0f, 0.004f, -Dot(rest, n)) : 0.0f;
        s.low = begins || lower < s.low ? lower : s.low + (lower - s.low) * (1.0f - std::exp(-dt / 0.03f));
        if (s.low > 0.0f) {
            const float by[3] = {-n[0] * s.low, -n[1] * s.low, -n[2] * s.low};
            move(by);
            d = palm(way);
        }
        for (int turn = 0; turn < 8 && d > kSkinMost; ++turn) {
            const float by[3] = {way[0] * (d - kSkinTo), way[1] * (d - kSkinTo), way[2] * (d - kSkinTo)};
            move(by);
            d = palm(way);
        }
    } else {
        s.low = 0.0f;
    }
    // Each finger onto what's under it.
    if (any && flat > 0.0f) {
        pf::Laid now;
        float hangs[5] = {};
        for (int f = 1; f < 5; ++f)
            hangs[f] = CloseFinger(s.fold, f, h.seen, press, now.finger[f - 1], s.haveLaid ? s.closed.finger[f - 1] : nullptr);
        {
            // (The thumb by all of its skin: swung out or back at its base till it touches, then its end down.)
            const int from = s.fold.first[0], to = s.fold.last[0];
            int ball = from;
            while (ball < to && skin.points[ball].part < 2)
                ++ball;
            float mid[3];
            Add(rig.joint[0][0], rig.along[0], 0.05f, mid);
            static constexpr float kStill[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            Seen& near_ = h.part[0];
            Pick(h.seen, mid, 0.10f, kStill, near_);
            pf::Laid laid;
            pf::Moves& moves = h.moves;
            const auto room = [&](float& ball_, float& rest_) {
                pf::Joints j;
                pf::LaidJoints(laid, press, j);
                float bones[3][12];
                pf::FingerBones(0, j.of[0], bones);
                for (int d = 0; d < 3; ++d)
                    moves.Put(rig.bone[0][d + 1], bones[d]);
                pf::PoseSkin(skin, moves, from, to, h.cloud);
                ball_ = Least(near_, h.cloud.x + from, h.cloud.y + from, h.cloud.z + from, ball - from);
                rest_ = Least(near_, h.cloud.x + ball, h.cloud.y + ball, h.cloud.z + ball, to - ball);
            };
            const auto swing = [&](float a) {
                laid.thumbOut = a;
                float x, y;
                room(x, y);
                return std::fmin(x + std::fmax(pf::kBall, kSquash * press), y + kSquash * press) >= 0.0f;
            };
            const auto search = [&](const auto& fits, float low, float high, const float* was_2) {
                if (was_2 && *was_2 > low && *was_2 < high && fits(*was_2)) {
                    if (!fits(*was_2 + 0.25f))
                        return *was_2;
                    low = *was_2;
                } else if (was_2 && *was_2 > low && *was_2 < high) {
                    high = *was_2;
                } else if (fits(high)) {
                    return high;
                }
                if (was_2 && high == pf::kThumbOutMost && fits(high))
                    return high;
                if (!fits(low))
                    return low;
                for (int i = 0; i < 7; ++i) {
                    const float mid_ = 0.5f * (low + high);
                    (fits(mid_) ? low : high) = mid_;
                }
                return low;
            };
            now.thumbOut = search(swing, pf::kThumbOutLeast, pf::kThumbOutMost, s.haveLaid ? &s.closed.thumbOut : nullptr);
            laid.thumbOut = now.thumbOut;
            now.thumbDown = search(
                [&](float a) {
                    laid.thumbDown = a;
                    float x, y;
                    room(x, y);
                    return y >= -kSquash * press;
                },
                0.0f, pf::kThumbDownMost, s.haveLaid ? &s.closed.thumbDown : nullptr);
        }
        s.closed = now;
        for (int way = 1; way >= -1; way -= 2)
            for (int f = way > 0 ? 2 : 3; f >= 1 && f < 5; f += way)
                now.finger[f - 1][0] -= std::fmax(now.finger[f - 1][0] - now.finger[f - 1 - way][0] - pf::kEven, 0.0f) * hangs[f];
        if (!s.haveLaid) {
            s.laid = now, s.haveLaid = true, s.rests = 0;
        } else {
            // Off the surface at once, onto it (or over an edge) eased.
            const float most_ = pf::kJointStep * rate, k = 1.0f - std::exp(-dt / 0.035f);
            int bit = 1;
            const auto go = [&](float& is, float to) {
                const float d = to - is;
                if (d > pf::kSettled)
                    s.rests &= ~bit;
                if (d < 0.0f || !(s.rests & bit))
                    is += d < 0.0f ? d : std::fmin(d * k, most_);
                if (std::fabs(to - is) < 0.05f)
                    s.rests |= bit;
                bit <<= 1;
            };
            for (int f = 0; f < 4; ++f)
                for (int i = 0; i < 3; ++i)
                    go(s.laid.finger[f][i], now.finger[f][i]);
            go(s.laid.thumbOut, now.thumbOut), go(s.laid.thumbDown, now.thumbDown);
        }
        pf::Joints target;
        pf::LaidJoints(s.laid, press, target);
        for (int f = 0; f < 5; ++f)
            for (int i = 0; i < 3; ++i)
                if (const float share = flat * (i == 0 ? openRoot[f] : open[f]); share > 0.0f)
                    pose.of[f][i] = pf::Between(own.of[f][i], target.of[f][i], share);
    } else {
        s.haveLaid = false;
    }
    // Out of what a finger is in all the same: it gives way at its joints for the first of it, the hand is held out for the rest.
    pf::Joints last = pose;
    float left = 0.0f, to[3] = {at[0], at[1], at[2]};  // (the deepest skin, all done; where it's to be)
    bool gives = false;
    if (any) {
        float held[3] = {};
        const float room = (pf::kGiveOne + (pf::kGiveAll - pf::kGiveOne) * Smooth(0.25f, 1.0f, loosely)) * (1.0f - 0.95f * flat);  // (laid on something it stops with its fingers at what stands there)
        const auto through = [&](int f, float* way) {  // (its bones through a face: how far its skin is past that)
            float b[3];
            int by = Cut(h.seen, lead, joint[f][0]);
            for (int d = 0; d < 3 && by < 0; ++d) {
                float e[3];
                Less(joint[f][d + 1], joint[f][d], e);
                Add(joint[f][d], e, d < 2 ? 1.0f : 0.9f, b);
                by = Cut(h.seen, joint[f][d], b);
            }
            if (by < 0)
                return 0.0f;
            const Tri& t = h.seen.t[by];
            float most_ = 0.0f;
            for (int i = s.fold.base[f]; i < s.fold.last[f]; ++i)
                most_ = std::fmax(most_, t.d - (t.n[0] * h.cloud.x[i] + t.n[1] * h.cloud.y[i] + t.n[2] * h.cloud.z[i]));
            Turn(m, t.n, way), by_ = by;
            return most_;
        };
        const auto finger = [&](int f, float* way) {  // (posed already)
            if (const float d = through(f, way); d > 0.0f)
                return d;
            return deep(s.fold.base[f], s.fold.last[f], way);
        };
        for (int f = 0; f < 5; ++f)
            bend(f, pose.of[f]);
        for (int turn = 0; turn < 6; ++turn) {
            // (The rest of it: held out.)
            float worst = 0.0f, way[3] = {};
            for (int f = 0; f < 5; ++f) {
                float v[3];
                if (const float d = finger(f, v) - (f == 0 ? std::fmax(give, pf::kBall * flat) : give); d > worst)
                    worst = d, std::memcpy(way, v, sizeof(v));
            }
            const float already = std::fmax(Dot(held, way), 0.0f), all = worst + already, by = all - room * (1.0f - std::exp(-all / room)) - already;
            if (!(by > 0.0003f))
                break;
            const float v[3] = {way[0] * by, way[1] * by, way[2] * by};
            Add(held, v, 1.0f, held);
            move(v);
        }
        for (int f = 0; f < 5; ++f) {
            const float allow = (f == 0 ? std::fmax(give, pf::kBall * flat) : give) + pf::kGiveEnds;
            float v[3];
            const bool in_ = finger(f, v) > allow + (s.giveWay[f] == pf::kStays ? pf::kGiveStarts - pf::kGiveEnds : 0.0f);
            float to = 0.0f;
            int8_t way = s.giveWay[f];
            if (in_) {
                const auto out_ = [&](int by, float share) {
                    Q q[3];
                    Bent(pose.of[f], f, by, share, open[f], q);
                    bend(f, q);
                    float u[3];
                    return finger(f, u) <= allow;
                };
                const auto least = [&](int by, float from) {  // (how much of that way gets it out; none: 2)
                    float low = 0.0f, high = -1.0f;
                    if (from > 0.02f && out_(by, from)) {
                        if (!out_(by, from - 0.02f))
                            return from;
                        high = from - 0.02f;
                    } else {
                        for (const float k : {0.12f, 0.35f, 0.65f, 1.0f}) {
                            if (k <= from)
                                continue;
                            if (out_(by, k)) {
                                high = k;
                                break;
                            }
                            low = k;
                        }
                    }
                    if (high < 0.0f)
                        return 2.0f;
                    for (int i = 0; i < 4; ++i) {
                        const float mid = 0.5f * (low + high);
                        (out_(by, mid) ? high : low) = mid;
                    }
                    return high;
                };
                to = way != pf::kStays ? least(way, s.give[f]) : 2.0f;
                if (to > 1.0f) {
                    to = 2.0f;
                    for (const int8_t by : {static_cast<int8_t>(pf::kBack), static_cast<int8_t>(pf::kCurl), static_cast<int8_t>(pf::kThumbward), static_cast<int8_t>(pf::kAway)}) {
                        if (by == s.giveWay[f])
                            continue;
                        const float k = least(by, 0.0f), cost = k * (by == pf::kCurl ? 1.6f : 1.0f), best = to * (way == pf::kCurl ? 1.6f : 1.0f);
                        if (k <= 1.0f && cost < best)
                            to = k, way = by;
                        if (to < 0.5f)
                            break;
                    }
                }
                if (to > 1.0f)
                    to = 0.0f;
            }
            if (way != s.giveWay[f] && to > 0.0f)
                s.giveWay[f] = way, s.give[f] = to;
            else if (to >= s.give[f])
                s.give[f] = to;
            else
                s.give[f] += (to - s.give[f]) * (1.0f - std::exp(-dt / pf::kGiveBack)), s.give[f] = s.give[f] - to < 0.004f ? to : s.give[f];
            if (s.give[f] > 0.0f)
                gives = true, Bent(pose.of[f], f, s.giveWay[f], s.give[f], open[f], last.of[f]);
            else
                s.giveWay[f] = pf::kStays;
            bend(f, last.of[f]);
        }
        // Whatever the rest made of it: no skin deeper than that.
        pf::PoseSkin(skin, h.moves, 0, s.fold.palms, h.cloud);
        const auto out_ = [&] {
          for (int turn = 0; turn < 10; ++turn) {
            float way[3] = {}, worst = deep(0, s.fold.palms, way);
            for (int f = 0; f < 5; ++f) {
                float v[3];
                if (const float d = finger(f, v); d > worst)
                    worst = d, std::memcpy(way, v, sizeof(v));
            }
            left = worst;
            if (worst <= 0.0013f)
                break;
            const float v[3] = {way[0] * (worst - kSkinMost), way[1] * (worst - kSkinMost), way[2] * (worst - kSkinMost)};
            move(v);
          }
        };
        out_();
        std::memcpy(to, at, sizeof(at));
        // From where it was drawn it goes there no faster than the hand does, on what's between.
        const float most_ = (free_ && s.skin < 0.001f) || let ? std::fmax(kFreeMost, kGain * step / std::fmax(rate, 0.1f)) * rate + step : kGain * step + 0.0026f * rate, l = s.shown.have ? solid::Apart(at, s.shown.at) : 0.0f;
        if (left <= 0.0015f && l > most_ && s.shown.late < 0.35f) {
            s.shown.late += dt;
            bool well = false;
            for (int k = 0; k < 2 && !well; ++k) {
                const float share = k == 0 ? most_ / l : 0.0f;
                float x[3], mid[3], v[3];
                for (int i = 0; i < 3; ++i)
                    x[i] = s.shown.at[i] + (to[i] - s.shown.at[i]) * share;
                Less(x, at, v);
                if (Length(v) > 0.02f) {
                    Turn(m, s.frame.ahead, mid);
                    Add(x, mid, 0.035f, mid);
                    Add(x, balls.at[0], 1.0f, open_);
                    Gather(w, x, kReach + 0.01f, open_, h.faces);
                    std::memcpy(at, x, sizeof(at));
                    put(at);
                    Pick(h.faces, mid, 0.155f, glove, h.seen);
                } else {
                    move(v);
                }
                out_();
                well = left <= 0.0015f && solid::Apart(at, s.shown.at) < 1.1f * most_ + 0.0003f;
            }
            if (well)
                std::memcpy(to, at, sizeof(to));
            else
                left = 1.0f;
        } else {
            s.shown.late = 0.0f;
        }
    } else {
        for (int f = 0; f < 5; ++f)
            s.give[f] = 0.0f, s.giveWay[f] = pf::kStays;
    }
    std::memcpy(s.at, at, sizeof(at));
    // (One state: from where its skin and its fingers let it be it goes on.)
    if (any) {
        float by[3];
        for (int i = 0; i < 3; ++i)
            by[i] = to[i] + n[i] * s.low - s.p[i];
        s.skin = Length(by);
        Add(s.p, by, 1.0f, s.p);
        if (s.skin > 0.0005f && by_ >= 0 && !s.on)
            onto(h.seen.t[by_].of, way0), s.blocked = s.blocked || Length(rest) > 0.0005f;
    } else {
        s.skin = 0.0f;
    }

    // ---- What came of it ----
    const bool elsewhere = solid::Apart(at, real) > 1e-5f || pf::Degrees(s.off) > 0.01f, other = gives || (s.haveLaid && flat > 0.0f);
    s.drawn = elsewhere || other || (floor && in.lift != 0.0f);
    if (!s.drawn)
        return Did::kTracked;
    std::memcpy(out.glove, glove, sizeof(glove));
    std::memcpy(out.bones, in.bones, sizeof(out.bones));
    for (int f = 0; f < 5 && other; ++f) {
        // (What the real table has that its joints alone don't make, a hair: kept.)
        float made[3][12], its[3][12];
        pf::FingerBones(f, last.of[f], made), pf::FingerBones(f, own.of[f], its);
        for (int d = 0; d < 3; ++d) {
            const int b = rig.bone[f][d + 1];
            for (int i = 0; i < 3; ++i)
                made[d][i * 4 + 3] += in.bones[b][i * 4 + 3] - its[d][i * 4 + 3];
            std::memcpy(out.bones[b], made[d], sizeof(made[d]));
        }
    }
    if (!pf::Fine(out.glove, 12) || !pf::Fine(&out.bones[0][0], handpose::kBones * 12)) {
        Forget(s);
        return Did::kNot;
    }
    out.set = true;
    return left > 0.0015f ? Did::kDeep : Did::kDone;
}

// One picture. True: `out` has this hand: out.set with its glove and its fingers' bones, or not set (as tracked). False: nothing known here, the rules before this one have it.
inline bool Step(State& s, const palmflat::HandIn& in, const nearfaces::Near& w, palmflat::HandOut& out) {
    namespace pf = palmflat;
    out.set = out.landed = false;
    if (!w.have || !in.skin || !in.bones || !pf::Fine(in.glove, 12) || !pf::Fine(in.plain, 3) || !(std::fabs(in.lift) < 10.0f) || !pf::Fine(&in.bones[0][0], handpose::kBones * 12)) {
        Forget(s);
        return false;
    }
    {
        const float* own = in.bones[1];
        for (int i = 0; i < 12; ++i)
            if (!(std::fabs(own[i] - (i % 5 == 0 && i < 11 ? 1.0f : 0.0f)) < 1e-3f)) {
                Forget(s);
                return false;
            }
    }
    const pf::Skin& skin = *in.skin;
    if (s.fold.of != skin.points)
        pf::MakeFold(skin, s.fold), FrameOf(skin, s.frame), s.haveLaid = false;
    const Core before = s;
    const float was[4] = {s.shown.at[0], s.shown.at[1], s.shown.at[2], s.shown.late};
    Did did = Try(s, in, w, out, 0);
    if (did == Did::kDeep && s.shown.have) {
        // (No room to turn there; none at all: as it was drawn.)
        const bool landed = out.landed;
        const float speed = out.landSpeed;
        static_cast<Core&>(s) = before;
        std::memcpy(s.shown.at, was, sizeof(s.shown.at)), s.shown.late = was[3];
        did = Try(s, in, w, out, 1);
        out.landed = out.landed || landed, out.landSpeed = std::fmax(out.landSpeed, speed);
        if (did == Did::kDeep) {
            const Core now = s;
            static_cast<Core&>(s) = before;
            for (int i = 0; i < 3; ++i) {
                const float gone = static_cast<float>(before.origin[i] - in.origin[i]), by = gone + (before.on ? before.speed[i] * in.dt : 0.0f);
                s.p[i] += by, s.at[i] += by, s.landed[i] += by, s.tried[i] += gone;
                s.shown.glove[i * 4 + 3] += by;
            }
            std::memcpy(s.origin, now.origin, sizeof(s.origin)), std::memcpy(s.real, now.real, sizeof(s.real)), std::memcpy(s.realTurn, now.realTurn, sizeof(s.realTurn));
            // (Turned from the real one as it now is.)
            float back[12] = {}, d[12];
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    back[i * 4 + j] = now.realTurn[j * 4 + i];
            solid::Then(s.shown.turn, back, d);
            s.off = pf::FromRows(d);
            s.blocked = s.drawn = true, s.why = "no room there";
            std::memcpy(out.glove, s.shown.glove, sizeof(out.glove)), std::memcpy(out.bones, s.shown.bones, sizeof(out.bones));
            out.set = true;
            return true;
        }
    }
    if (did == Did::kNot)
        return false;
    s.shown.have = did == Did::kDone;
    if (s.shown.have) {
        std::memcpy(s.shown.glove, out.glove, sizeof(out.glove)), std::memcpy(s.shown.bones, out.bones, sizeof(out.bones));
        std::memcpy(s.shown.turn, out.glove, sizeof(out.glove));
        s.shown.turn[3] = s.shown.turn[7] = s.shown.turn[11] = 0.0f;
        std::memcpy(s.shown.at, s.at, sizeof(s.at));
    }
    return true;
}

// For the log, once a second: on what, how deep the real hand is, how far and how much turned it's drawn from that, why.
inline void Say(const State& s, char* text, size_t size) {
    if (!size)
        return;
    if (!s.have) {
        *text = 0;
        return;
    }
    float d[3];
    Less(s.real, s.at, d);
    std::snprintf(text, size, "%s, material %d, way out (%.2f %.2f %.2f), the real palm %.1f cm in, drawn %.1f cm and %.0f degrees from it, laid %.2f, let down %.1f mm", s.why, s.on ? s.material : -1,
                  static_cast<double>(s.n[0]), static_cast<double>(s.n[1]), static_cast<double>(s.n[2]), static_cast<double>(s.on ? -Dot(d, s.n) * 100.0f : 0.0f), static_cast<double>(Length(d) * 100.0f),
                  static_cast<double>(palmflat::Degrees(s.off)), static_cast<double>(s.lay), static_cast<double>(s.low * 1000.0f));
}

}  // namespace glideride
