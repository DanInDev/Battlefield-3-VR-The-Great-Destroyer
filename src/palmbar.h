#pragma once
// A hand at something thin: a ladder's bars, a tripod's and a chair's legs. There's nothing there to lay a palm on: the hand stays as it's held, not turned, and only
// goes as far aside as it takes for no skin of it to be in the bar. Which side of it: the one it came from, on round it as the real hand goes. weapon.txt
// "handslide 1", on without a line; docs/research/palm-slide.md. Pure, header only.
//
//   - The material alone says nothing: whole walls, floors and table tops have these too. What's met is an ordinary face, held and slid on like any other (palmslide.h),
//     only not turned flat to yet, till rays beside it say what it is: none to either side of the place and none behind it, and it's a bar (kPast, kBehind); any that
//     meets more of the same, and it isn't. Thin one way alone, a door's edge, a plank, it isn't either.
//   - A bar is known by the places the rays met it: two of them that face different ways give its axis, each its own side of it; what wasn't met yet is taken to be as
//     thick as a hand's ladder is (kThick), so that it never lets the hand in from behind.
//   - Once the bar has gone most of the way through the real hand the drawn one goes round it to the other side; and with the real hand clear of it it's there again
//     over a few pictures. Never stuck.
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "solid.h"

namespace palmbar {

using solid::Dot;
using solid::Length;

inline constexpr float kHalf = 0.015f;       // a bar's half: where its middle is taken to be, in behind a place it was met at
inline constexpr float kThick = 0.026f;      // ... no part of it is further from there (a square leg's edges)
inline constexpr float kBeyond = 0.12f;      // it goes on so far past the last place it was met at
inline constexpr float kSameLine = 0.020f;   // places whose middles lie so near one line are one bar's
inline constexpr float kGive = 0.0010f;      // so deep the skin may touch
inline constexpr float kFar = 0.08f, kShorter = 0.6f;  // further aside than this, and another way out is so much shorter: round the bar to that one ...
inline constexpr float kRound = 0.20f;       // ... by so much a picture (radians), never through it
inline constexpr float kBackSpeed = 1.5f;    // m/s: how quickly it's with the real hand again once that's clear of it
inline constexpr float kPast = 0.035f, kPastLeast = 0.018f, kPastMost = 0.050f;  // is it thin? a ray by it, so far to either side of where it was met (asked at the first)
inline constexpr float kBehind = 0.045f, kDeepLeast = 0.030f, kDeepMost = 0.060f;  // ... and across behind it, so far in
inline constexpr float kSameFace = 0.985f, kLevel = 0.004f;  // places so much alike are one face's
inline constexpr float kWider = 0.12f;       // ... and what's known of one is so of another as near as this
inline constexpr int kPoints = 24, kBars = 3, kSides = 12, kAsks = 6, kTries = 24;

// What the game's own files say such things are of. (Large flat things too: never enough by itself.)
inline bool Is(int material) {
    return material == 12103 || material == 12104 || material == 12113;
}

// ---- Where the rays met them (the world) ----
struct Known {
    float p[kPoints][3] = {}, n[kPoints][3] = {};
    unsigned long long at[kPoints] = {};
    bool moves[kPoints] = {};
    int8_t is[kPoints] = {};             // 1 a bar, -1 none, 0 not known yet
    uint8_t clear[kPoints] = {}, more[kPoints] = {};  // the ways nothing was met (a bit each of kAsks), those there's more of it (1 the one way, 2 the other)
    float axis1[kPoints][3] = {};        // a bar's own way there
    uint8_t asked[kPoints] = {};         // so many pictures it was asked about: past kTries it isn't one
    bool news = false;                   // one more is known to be a bar
    int next = 0;
    float axis[kBars][3] = {}, c[kBars][3] = {};  // the bars made of them last, and when
    unsigned long long axisAt[kBars] = {};
    float ask[3] = {}, askWay[3] = {};   // one's middle and the way it was met from: its axis not known yet
    bool asks = false;
    bool Lately(int i, unsigned long long now) const { return at[i] && now <= at[i] + (moves[i] ? 1000u : 20000u); }
};
// The two ways along a face.
inline void Ways(const float* n, float* e, float* u) {
    const float up[3] = {std::fabs(n[1]) > 0.8f ? 1.0f : 0.0f, std::fabs(n[1]) > 0.8f ? 0.0f : 1.0f, 0.0f};
    const float d = Dot(up, n);
    for (int i = 0; i < 3; ++i)
        u[i] = up[i] - n[i] * d;
    const float l = Length(u);
    for (int i = 0; i < 3; ++i)
        u[i] /= l;
    e[0] = n[1] * u[2] - n[2] * u[1], e[1] = n[2] * u[0] - n[0] * u[2], e[2] = n[0] * u[1] - n[1] * u[0];
}
// What's known of place i is so of a place p facing n too.
inline bool Goes(const Known& k, int i, const float* p, const float* n) {
    const float o[3] = {p[0] - k.p[i][0], p[1] - k.p[i][1], p[2] - k.p[i][2]};
    if (k.is[i] < 0)
        return Dot(n, k.n[i]) > kSameFace && std::fabs(Dot(o, k.n[i])) < kLevel && Dot(o, o) < kWider * kWider;
    if (k.is[i] == 0 || Dot(o, o) > 0.15f * 0.15f || std::fabs(Dot(n, k.axis1[i])) > 0.5f)
        return false;
    // (Another side of it, further along it: its own way is known as well as the two rays past it say, 20 degrees.)
    const float mid[3] = {o[0] - (n[0] - k.n[i][0]) * kHalf, o[1] - (n[1] - k.n[i][1]) * kHalf, o[2] - (n[2] - k.n[i][2]) * kHalf};
    const float along = Dot(mid, k.axis1[i]);
    return std::sqrt(std::fmax(Dot(mid, mid) - along * along, 0.0f)) < kSameLine + 0.36f * std::fabs(along);
}
inline void Settle(Known& k, int i, int is, const float* axis) {
    k.is[i] = static_cast<int8_t>(is);
    if (axis)
        std::memcpy(k.axis1[i], axis, sizeof(k.axis1[i]));
    k.news = k.news || is > 0;
    for (int j = 0; j < kPoints; ++j)
        if (j != i && k.at[j] && !k.is[j] && Goes(k, i, k.p[j], k.n[j])) {
            k.is[j] = k.is[i];
            std::memcpy(k.axis1[j], k.axis1[i], sizeof(k.axis1[j]));
        }
}
// What a ray says of the places not known yet: it was free as far as to (metres along it), and met something there, or nothing at all.
inline void Beside(Known& k, const float* from, const float* unit, float to, bool met, const float* point, const float* normal) {
    for (int i = 0; i < kPoints; ++i) {
        if (!k.at[i] || k.is[i])
            continue;
        const float* n = k.n[i];
        float e[3], u[3], s[3] = {k.p[i][0] - from[0], k.p[i][1] - from[1], k.p[i][2] - from[2]};
        Ways(n, e, u);
        const float down = -Dot(unit, n);
        if (met && Dot(normal, n) > kSameFace) {  // (more of the same face?)
            const float o[3] = {point[0] - k.p[i][0], point[1] - k.p[i][1], point[2] - k.p[i][2]};
            const float a = std::fabs(Dot(o, e)), b = std::fabs(Dot(o, u));
            if (std::fabs(Dot(o, n)) < kLevel) {
                if (a > kPastLeast && a < kWider && b < 0.5f * a)
                    k.more[i] |= 1;
                if (b > kPastLeast && b < kWider && a < 0.5f * b)
                    k.more[i] |= 2;
            }
        }
        const auto off = [&](float t, float& a, float& b) {
            const float o[3] = {unit[0] * t - s[0], unit[1] * t - s[1], unit[2] * t - s[2]};
            a = Dot(o, e), b = Dot(o, u);
        };
        if (down > 0.85f) {  // by it, to a side
            const float t = -Dot(s, n) / down;
            float a0, b0, a1, b1;
            off(t, a0, b0), off(t + kDeepLeast / down, a1, b1);
            const auto side = [&](float x0, float y0, float x1, float y1) {
                return x0 * x1 > 0.0f && std::fmin(std::fabs(x0), std::fabs(x1)) > kPastLeast && std::fmax(std::fabs(x0), std::fabs(x1)) < kPastMost && std::fmax(std::fabs(y0), std::fabs(y1)) < 0.012f;
            };
            const int way = t < 0.0f ? -1 : side(a0, b0, a1, b1) ? (a0 > 0.0f ? 0 : 1) : side(b0, a0, b1, a1) ? (b0 > 0.0f ? 2 : 3) : -1;
            if (way >= 0 && to > t - kLevel) {
                if (to >= t + kDeepLeast / down)
                    k.clear[i] |= static_cast<uint8_t>(1 << way);
                else
                    k.more[i] |= way < 2 ? 1 : 2;
            }
        } else if (std::fabs(down) < 0.3f) {  // across behind it
            const float t = Dot(s, unit), a = Dot(unit, e), b = Dot(unit, u);
            const int way = std::fabs(a) > 0.9f ? 0 : std::fabs(b) > 0.9f ? 1 : -1;
            const float o[3] = {unit[0] * t - s[0], unit[1] * t - s[1], unit[2] * t - s[2]}, deep = -Dot(o, n);
            if (way < 0 || t < 0.025f || deep < kDeepLeast || deep > kDeepMost || std::fabs(way ? Dot(o, e) : Dot(o, u)) > 0.012f || to < t - 0.06f)
                continue;
            if (to >= t + 0.025f)
                k.clear[i] |= static_cast<uint8_t>(16 << way);
            else
                k.more[i] |= static_cast<uint8_t>(1 << way);
        }
        if ((k.clear[i] & 19) == 19 && !(k.more[i] & 1))
            Settle(k, i, 1, u);
        else if ((k.clear[i] & 44) == 44 && !(k.more[i] & 2))
            Settle(k, i, 1, e);
        else if (k.more[i] == 3)
            Settle(k, i, -1, nullptr);
    }
}
// The rays that would say it of the place nearest to x (both the world less origin), a hand's length off at the most: which of kAsks, and its place. False: nothing to ask.
inline bool Asks(Known& k, const int* origin, const float* x, unsigned long long now, bool (&which)[kAsks], float (&seg)[kAsks][2][3], float* place) {
    int best = -1;
    float least = 0.25f, p[3], e[3], u[3];
    for (int i = 0; i < kPoints; ++i) {
        if (k.is[i] || !k.Lately(i, now))
            continue;
        const float q[3] = {k.p[i][0] - static_cast<float>(origin[0]), k.p[i][1] - static_cast<float>(origin[1]), k.p[i][2] - static_cast<float>(origin[2])};
        if (const float d = solid::Apart(q, x); d < least)
            least = d, best = i, std::memcpy(p, q, sizeof(p));
    }
    if (best < 0)
        return false;
    if (++k.asked[best] > kTries) {
        Settle(k, best, -1, nullptr);
        return false;
    }
    const float* n = k.n[best];
    Ways(n, e, u);
    std::memcpy(place, p, sizeof(p));
    for (int a = 0; a < kAsks; ++a) {
        const bool other = a == 2 || a == 3 || a == 5;
        which[a] = !(k.clear[best] & 1 << a) && !(k.more[best] & (other ? 2 : 1));
        const float *w = other ? u : e, by = a & 1 ? -kPast : kPast;
        for (int i = 0; i < 3; ++i)
            if (a < 4)
                seg[a][0][i] = p[i] + w[i] * by + n[i] * 0.05f, seg[a][1][i] = p[i] + w[i] * by - n[i] * kBehind;
            else
                seg[a][0][i] = p[i] - n[i] * kBehind + w[i] * 0.07f, seg[a][1][i] = p[i] - n[i] * kBehind - w[i] * 0.07f;
    }
    return true;
}
// A place met (the world): on something known to be a bar; or not known to be one or not.
inline bool Thin(const Known& k, const float* p, const float* n, int material) {
    for (int i = 0; i < kPoints && Is(material); ++i)
        if (k.at[i] && k.is[i] > 0 && Goes(k, i, p, n))
            return true;
    return false;
}
inline bool Unsure(const Known& k, const float* p, const float* n, int material, unsigned long long now) {
    bool unsure = false;
    for (int i = 0; i < kPoints && Is(material); ++i) {
        if (!k.Lately(i, now))
            continue;
        if (k.is[i] && Goes(k, i, p, n))
            return false;
        unsure = unsure || (!k.is[i] && solid::Apart(k.p[i], p) < 0.10f);
    }
    return unsure;
}
// A ray's answer: what it went through isn't there any more; what it met is. met: something of these materials; else other, whatever it did meet.
inline void Remember(Known& k, const float* from, const float* way, bool met, const float* point, const float* normal, bool moves, unsigned long long at, bool other = false) {
    const float whole = Length(way);
    if (!(whole > 1e-4f))
        return;
    {
        const float unit[3] = {way[0] / whole, way[1] / whole, way[2] / whole};
        const bool any = met || other;
        const float d[3] = {any ? point[0] - from[0] : 0.0f, any ? point[1] - from[1] : 0.0f, any ? point[2] - from[2] : 0.0f};
        Beside(k, from, unit, any ? Length(d) : whole, any, point, normal);
    }
    float to = whole;
    if (met) {
        const float d[3] = {point[0] - from[0], point[1] - from[1], point[2] - from[2]};
        to = Length(d);
    }
    int same = -1;
    for (int i = 0; i < kPoints; ++i) {
        if (!k.at[i])
            continue;
        const float d[3] = {k.p[i][0] - from[0], k.p[i][1] - from[1], k.p[i][2] - from[2]};
        const float along = Dot(d, way) / whole;
        if (along > 0.005f && along < to - 0.008f && Dot(d, d) - along * along < 0.003f * 0.003f && Dot(k.n[i], way) < -0.2f * whole)
            k.at[i] = 0;
        else if (met && Dot(k.n[i], normal) > 0.985f && solid::Apart(k.p[i], point) < 0.03f)
            same = i;
    }
    if (!met)
        return;
    const int i = same >= 0 ? same : k.next;
    if (same < 0)
        k.next = (k.next + 1) % kPoints, k.is[i] = 0, k.clear[i] = k.more[i] = k.asked[i] = 0;
    k.at[i] = at, k.moves[i] = moves;
    if (same >= 0 && !k.is[i])
        return;  // (the rays beside it go by where it is)
    std::memcpy(k.p[i], point, sizeof(k.p[i])), std::memcpy(k.n[i], normal, sizeof(k.n[i]));
    for (int j = 0; j < kPoints && !k.is[i]; ++j)
        if (j != i && k.at[j] && k.is[j] && Goes(k, j, point, normal)) {
            k.is[i] = k.is[j];
            std::memcpy(k.axis1[i], k.axis1[j], sizeof(k.axis1[i]));
        }
}

// ---- The bars they make ----
struct Bar {
    float axis[3] = {}, c[3] = {};       // (no axis: met at one place alone, a ball of it)
    bool line = false;
    float low = 0.0f, high = 0.0f;       // along it, from c
    float n[kSides][3] = {}, d[kSides] = {};  // each side met: inside where Dot(n, x) + d < 0
    int sides = 0;

    float Aside(const float* x) const {  // how far off its middle
        float v[3] = {x[0] - c[0], x[1] - c[1], x[2] - c[2]};
        if (line) {
            const float a = Dot(v, axis);
            for (int i = 0; i < 3; ++i)
                v[i] -= axis[i] * a;
        }
        return Length(v);
    }
    // How far x has to go along dir to be out of it: 0 where it isn't in it.
    float Exit(const float* x, const float* dir) const {
        float v[3] = {x[0] - c[0], x[1] - c[1], x[2] - c[2]}, u[3] = {dir[0], dir[1], dir[2]};
        if (line) {
            const float a = Dot(v, axis), b = Dot(u, axis);
            if (a < low || a > high)
                return 0.0f;
            for (int i = 0; i < 3; ++i)
                v[i] -= axis[i] * a, u[i] -= axis[i] * b;
        }
        const float off = Dot(v, v);
        if (off >= kThick * kThick)
            return 0.0f;
        float least = FLT_MAX;
        for (int i = 0; i < sides; ++i) {
            const float h = Dot(n[i], x) + d[i] + kGive, along = Dot(n[i], dir);
            if (h >= 0.0f)
                return 0.0f;
            if (along > 0.05f)
                least = std::fmin(least, -h / along);
        }
        const float uu = Dot(u, u), vu = Dot(v, u);
        if (uu > 1e-4f)
            least = std::fmin(least, (-vu + std::sqrt(std::fmax(vu * vu + uu * (kThick * kThick - off), 0.0f))) / uu);
        return least;
    }
};
struct Bars {
    Bar of[kBars];
    int count = 0;
};
// Those near the hand's middle (all of it the world less origin).
inline void Make(Known& k, const int* origin, const float* hand, unsigned long long now, Bars& o) {
    o.count = 0;
    k.asks = false;
    float p[kPoints][3], mid[kPoints][3], away[kPoints];
    bool free[kPoints];
    for (int i = 0; i < kPoints; ++i) {
        free[i] = k.is[i] > 0 && k.Lately(i, now);
        for (int c = 0; c < 3 && free[i]; ++c)
            p[i][c] = k.p[i][c] - static_cast<float>(origin[c]), mid[i][c] = p[i][c] - k.n[i][c] * kHalf;
        away[i] = free[i] ? solid::Apart(p[i], hand) : FLT_MAX;
        free[i] = free[i] && away[i] < 0.35f;
    }
    while (o.count < kBars) {
        int s = -1;
        for (int i = 0; i < kPoints; ++i)
            if (free[i] && (s < 0 || away[i] < away[s]))
                s = i;
        if (s < 0 || away[s] > 0.25f)
            return;
        Bar& b = o.of[o.count++];
        b = Bar{};
        // Its axis: across two ways it faces, or along two places it faces the same way at.
        float best = kSameLine;
        for (int i = 0; i < kPoints; ++i) {
            if (i == s || !free[i] || solid::Apart(p[i], p[s]) > 0.25f)
                continue;
            float a[3] = {k.n[s][1] * k.n[i][2] - k.n[s][2] * k.n[i][1], k.n[s][2] * k.n[i][0] - k.n[s][0] * k.n[i][2], k.n[s][0] * k.n[i][1] - k.n[s][1] * k.n[i][0]};
            const float d[3] = {mid[i][0] - mid[s][0], mid[i][1] - mid[s][1], mid[i][2] - mid[s][2]};
            float extra = 0.0f;
            if (Length(a) < 0.25f) {
                const float l = Length(d);
                if (!(Dot(k.n[i], k.n[s]) > 0.97f) || l < 0.015f || std::fabs(Dot(d, k.n[s])) > 0.003f)
                    continue;
                std::memcpy(a, d, sizeof(a)), extra = 0.018f - 0.04f * l;  // (the surer way first, and the longest of these)
            }
            const float l = Length(a);
            for (float& v : a)
                v /= l;
            const float along = Dot(d, a), off = std::sqrt(std::fmax(Dot(d, d) - along * along, 0.0f)) + extra;
            if (off < best)
                best = off, b.line = true, std::memcpy(b.axis, a, sizeof(a));
        }
        // (Known a moment ago: still so.)
        for (int j = 0; j < kBars; ++j) {
            const float d[3] = {mid[s][0] + static_cast<float>(origin[0]) - k.c[j][0], mid[s][1] + static_cast<float>(origin[1]) - k.c[j][1], mid[s][2] + static_cast<float>(origin[2]) - k.c[j][2]};
            const float along = Dot(d, k.axis[j]);
            if (!b.line && k.axisAt[j] && now <= k.axisAt[j] + 20000u && Dot(d, d) - along * along < kSameLine * kSameLine && std::fabs(along) < 0.30f && std::fabs(Dot(k.n[s], k.axis[j])) < 0.25f)
                b.line = true, std::memcpy(b.axis, k.axis[j], sizeof(b.axis));
        }
        if (!b.line && !k.asks)
            k.asks = true, std::memcpy(k.ask, p[s], sizeof(k.ask)), std::memcpy(k.askWay, k.n[s], sizeof(k.askWay));
        std::memcpy(b.c, mid[s], sizeof(b.c));
        float sum[3] = {}, count = 0.0f;
        for (int i = 0; i < kPoints; ++i) {
            if (!free[i])
                continue;
            const float d[3] = {mid[i][0] - mid[s][0], mid[i][1] - mid[s][1], mid[i][2] - mid[s][2]};
            const float along = b.line ? Dot(d, b.axis) : 0.0f;
            float off[3];
            for (int c = 0; c < 3; ++c)
                off[c] = d[c] - b.axis[c] * along;
            if (i != s && (Length(off) > kSameLine || (b.line && std::fabs(Dot(k.n[i], b.axis)) > 0.25f)))
                continue;
            free[i] = false;
            for (int c = 0; c < 3; ++c)
                sum[c] += off[c];
            count += 1.0f;
            b.low = std::fmin(b.low, along), b.high = std::fmax(b.high, along);
            bool have = b.sides >= kSides;
            for (int j = 0; j < b.sides && !have; ++j)
                have = Dot(b.n[j], k.n[i]) > 0.998f;
            if (!have)
                std::memcpy(b.n[b.sides], k.n[i], sizeof(k.n[i])), b.d[b.sides++] = -Dot(k.n[i], p[i]);
        }
        for (int c = 0; c < 3; ++c)
            b.c[c] += sum[c] / count;
        b.low -= kBeyond, b.high += kBeyond;
        if (b.line) {
            int j = 0;
            for (int i = 0; i < kBars; ++i) {
                const float d[3] = {b.c[0] + static_cast<float>(origin[0]) - k.c[i][0], b.c[1] + static_cast<float>(origin[1]) - k.c[i][1], b.c[2] + static_cast<float>(origin[2]) - k.c[i][2]};
                if (Length(d) < 0.05f && k.axisAt[i]) {
                    j = i;
                    break;
                }
                if (k.axisAt[i] < k.axisAt[j])
                    j = i;
            }
            std::memcpy(k.axis[j], b.axis, sizeof(b.axis)), k.axisAt[j] = now;
            for (int c = 0; c < 3; ++c)
                k.c[j][c] = b.c[c] + static_cast<float>(origin[c]);
        }
    }
}

// ---- One hand at them ----
struct State {
    bool on = false;       // held out of one
    float dir[3] = {};     // ... that way
    float goal[3] = {};    // on its way round it to there
    bool goes = false;
    float off[3] = {};     // so far aside it's drawn
};
// The least way along dir that brings all of the skin (x, y, z) out of all of them.
inline float Out(const Bars& b, const float* x, const float* y, const float* z, int count, const float* dir) {
    float t = 0.0f;
    for (int turn = 0; turn < 8 && t < 0.40f; ++turn) {
        float more = 0.0f;
        for (int k = 0; k < b.count; ++k)
            for (int i = 0; i < count; ++i) {
                const float q[3] = {x[i] + dir[0] * t, y[i] + dir[1] * t, z[i] + dir[2] * t};
                more = std::fmax(more, b.of[k].Exit(q, dir));
            }
        if (more <= 0.0f)
            break;
        t += more + 1e-5f;
    }
    return t;
}
// One frame: the skin of the hand as it would be drawn, and how far the real one went (a tremble not). s.off is what's put on it.
inline void Step(State& s, const Bars& b, const float* x, const float* y, const float* z, int count, float went, float dt) {
    float to[3] = {};
    float axis[3] = {};
    bool line = false;
    int in = 0;
    for (int k = 0; k < b.count && !in; ++k) {
        const float up[3] = {0.0f, 1.0f, 0.0f};
        for (int i = 0; i < count && !in; ++i) {
            const float q[3] = {x[i], y[i], z[i]};
            in = b.of[k].Exit(q, up) > 0.0f;
        }
        if (in)
            std::memcpy(axis, b.of[k].axis, sizeof(axis)), line = b.of[k].line;
    }
    const bool was = s.on;
    s.on = in != 0;
    if (in) {
        if (!line)
            axis[0] = 0.0f, axis[1] = 1.0f, axis[2] = 0.0f;
        const auto turned = [&](const float* v, float a, float* o) {  // round the bar
            const float c = std::cos(a), n = std::sin(a), along = Dot(v, axis) * (1.0f - c);
            const float side[3] = {axis[1] * v[2] - axis[2] * v[1], axis[2] * v[0] - axis[0] * v[2], axis[0] * v[1] - axis[1] * v[0]};
            for (int i = 0; i < 3; ++i)
                o[i] = v[i] * c + side[i] * n + axis[i] * along;
        };
        float best = FLT_MAX, dir[3] = {};
        if (was) {
            best = Out(b, x, y, z, count, s.dir), std::memcpy(dir, s.dir, sizeof(dir));
            // (On round it, as far as the real one's way brings it: where it's less far aside.)
            if (went > 0.0f && !s.goes)
                for (const float side : {-1.0f, 1.0f}) {
                    float d[3];
                    turned(s.dir, side * std::fmin(1.5f * went / std::fmax(best, 0.02f), 0.35f), d);
                    if (const float t = Out(b, x, y, z, count, d); t < best - 0.0002f)
                        best = t, std::memcpy(dir, d, sizeof(d));
                }
        }
        if (!was)
            s.goes = false;
        if (!was || (best > kFar && !s.goes && went > 0.0f)) {
            // (Just come to it: the shortest way out is the way it came.)
            float first[3] = {1.0f, 0.0f, 0.0f};
            if (std::fabs(axis[0]) > 0.7f)
                first[0] = 0.0f, first[2] = 1.0f;
            const float a = Dot(first, axis);
            for (int i = 0; i < 3; ++i)
                first[i] -= axis[i] * a;
            const float l = Length(first);
            for (float& v : first)
                v /= l;
            const float now = was ? best * kShorter : FLT_MAX;
            float least = now, to_[3];
            for (int k = 0; k < 16; ++k) {
                float d[3];
                turned(first, 0.392699f * static_cast<float>(k), d);
                if (const float t = Out(b, x, y, z, count, d); t < least)
                    least = t, std::memcpy(to_, d, sizeof(d));
            }
            if (least < now && !was)
                best = least, std::memcpy(dir, to_, sizeof(dir));
            else if (least < now)
                s.goes = true, std::memcpy(s.goal, to_, sizeof(s.goal));
        }
        if (s.goes) {
            const float side[3] = {axis[1] * dir[2] - axis[2] * dir[1], axis[2] * dir[0] - axis[0] * dir[2], axis[0] * dir[1] - axis[1] * dir[0]};
            const float a = std::atan2(Dot(s.goal, side), Dot(s.goal, dir)), most = kRound * std::fmin(dt * 72.0f, 3.0f);
            float d[3];
            turned(dir, solid::Within(a, -most, most), d);
            std::memcpy(dir, d, sizeof(d)), best = Out(b, x, y, z, count, dir);
            s.goes = std::fabs(a) > most;
        }
        std::memcpy(s.dir, dir, sizeof(dir));
        for (int i = 0; i < 3; ++i)
            to[i] = dir[i] * best;
    }
    // Out at once; back with the real hand over a few pictures.
    const float d[3] = {to[0] - s.off[0], to[1] - s.off[1], to[2] - s.off[2]};
    const float l = Length(d), most = in ? FLT_MAX : 3.0f * went + kBackSpeed * dt;
    for (int i = 0; i < 3; ++i)
        s.off[i] = l > most ? s.off[i] + d[i] * most / l : to[i];
}

}  // namespace palmbar
