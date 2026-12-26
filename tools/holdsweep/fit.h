#pragma once
// The fit: the table's hand moved and turned on the part, and its fingers bent and spread, by the least that takes every point of both hands' skin, and
// every ball that fits inside them, out of the part and the gun at every pose, each part of a finger that touched still touching.
//
// What's measured while it looks for that is a grid of distances round the part (1 mm cells): at each place the least, over all the poses and both hands,
// of how far it is from the part and from the gun (negative inside). The skin's points read it as they are; a ball of radius r inside the hand is r less
// what it reads (so a wall too thin to hold a point of the skin still can't pass through a finger). check.h measures the result exactly.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "check.h"
#include "gun.h"
#include "hand.h"
#include "surface.h"

struct Grid {
    float lo[3] = {}, cell = 0.001f;
    int n[3] = {};
    std::vector<float> v;
    void Make(const float* from, const float* to, float c) {
        cell = c;
        size_t all = 1;
        for (int k = 0; k < 3; ++k)
            lo[k] = from[k], n[k] = std::max(2, static_cast<int>(std::ceil((to[k] - from[k]) / c)) + 1), all *= static_cast<size_t>(n[k]);
        v.assign(all, 0.0f);
    }
    size_t Index(int x, int y, int z) const { return (static_cast<size_t>(z) * static_cast<size_t>(n[1]) + static_cast<size_t>(y)) * static_cast<size_t>(n[0]) + static_cast<size_t>(x); }
    // Off it: the nearest place on it and how far that is.
    float At(const float* p) const {
        float f[3], off = 0.0f;
        int i[3];
        for (int k = 0; k < 3; ++k) {
            f[k] = (p[k] - lo[k]) / cell;
            const float most = static_cast<float>(n[k] - 1);
            if (f[k] < 0.0f)
                off += f[k] * f[k], f[k] = 0.0f;
            else if (f[k] > most)
                off += (f[k] - most) * (f[k] - most), f[k] = most;
            i[k] = std::min(static_cast<int>(f[k]), n[k] - 2);
            f[k] -= static_cast<float>(i[k]);
        }
        const float* a = &v[Index(i[0], i[1], i[2])];
        const size_t sy = static_cast<size_t>(n[0]), sz = sy * static_cast<size_t>(n[1]);
        const float c00 = a[0] + (a[1] - a[0]) * f[0], c10 = a[sy] + (a[sy + 1] - a[sy]) * f[0], c01 = a[sz] + (a[sz + 1] - a[sz]) * f[0], c11 = a[sz + sy] + (a[sz + sy + 1] - a[sz + sy]) * f[0];
        const float c0 = c00 + (c10 - c00) * f[1], c1 = c01 + (c11 - c01) * f[1], c = c0 + (c1 - c0) * f[2];
        return off > 0.0f ? c + std::sqrt(off) * cell : c;
    }
    bool Near(const float* p, float margin) const {
        for (int k = 0; k < 3; ++k)
            if (p[k] < lo[k] - margin || p[k] > lo[k] + static_cast<float>(n[k] - 1) * cell + margin)
                return false;
        return true;
    }
};

// The signed distance to a surface (negative inside) over a box: exact within near of it, by a lattice of 4 cells further off.
inline void SignedGrid(const Surface& s, const Surface& bare, const float* lo, const float* hi, float cell, float within, Grid& g) {
    g.Make(lo, hi, cell);
    if (!bare.Count()) {
        std::fill(g.v.begin(), g.v.end(), 1.0f);
        return;
    }
    Grid wide;
    wide.Make(lo, hi, cell * 4.0f);
    ParallelFor(static_cast<size_t>(wide.n[1]) * static_cast<size_t>(wide.n[2]), [&](size_t row) {
        const int y = static_cast<int>(row % static_cast<size_t>(wide.n[1])), z = static_cast<int>(row / static_cast<size_t>(wide.n[1]));
        for (int x = 0; x < wide.n[0]; ++x) {
            const float p[3] = {lo[0] + static_cast<float>(x) * wide.cell, lo[1] + static_cast<float>(y) * wide.cell, lo[2] + static_cast<float>(z) * wide.cell};
            const float d = bare.Nearest(p, 0.25f);
            wide.v[wide.Index(x, y, z)] = s.In(p) ? -d : d;
        }
    });
    ParallelFor(static_cast<size_t>(g.n[1]) * static_cast<size_t>(g.n[2]), [&](size_t row) {
        const int y = static_cast<int>(row % static_cast<size_t>(g.n[1])), z = static_cast<int>(row / static_cast<size_t>(g.n[1]));
        for (int x = 0; x < g.n[0]; ++x) {
            const float p[3] = {lo[0] + static_cast<float>(x) * cell, lo[1] + static_cast<float>(y) * cell, lo[2] + static_cast<float>(z) * cell};
            const float about = wide.At(p);
            if (std::fabs(about) > within + wide.cell * 1.8f) {
                g.v[g.Index(x, y, z)] = about;
                continue;
            }
            const float d = bare.Nearest(p, std::min(0.25f, std::fabs(about) + wide.cell * 1.8f));
            g.v[g.Index(x, y, z)] = s.In(p) ? -d : d;
        }
    });
}

constexpr int kParams = 27;  // the whole hand 0-5 (mm, degrees); the thumb 6-10 (its base bent, swung, rolled; its knuckle, its last joint); the fingers 4 each
struct Params {
    std::array<double, kParams> v{};
};
inline constexpr double kScale[kParams] = {5, 5, 5, 5, 5, 5, 6, 5, 5, 6, 6, 7, 7, 7, 3, 7, 7, 7, 3, 7, 7, 7, 3, 7, 7, 7, 3};

struct Term {
    float skin[kHands][kSets], ball[kHands][kSets];  // the deepest by the grid, m
    float gap[kHands][kSets];                   // the skin's nearest to the part at rest, m
    float pair = 0.0f, cover = 0.0f, close = 0.0f, bends = 0.0f, limits = 0.0f, touch = 0.0f, in = 0.0f, palm = 0.0f;
    float total = 0.0f;
};

struct Wants {
    float touch[kSets] = {};      // how dear a set's touching the part is (1: as a finger's part that touched)
    float cover[5] = {};          // a handle: which fingers' pads lie on its front (what they pull on)
    float face[3] = {0, 0, 1};    // the front's way out
    float palmGap = 0.0f;         // m: the palm no further than this from the part or the gun at rest (0: free)
    float tipTo[4] = {};          // the index's tip within [3] m of this place (0: free)
    float closeness = 1.0f, angles = 1.0f, faces = 1.0f;
    float fingerFree[5] = {1, 1, 1, 1, 1};  // how dear each finger's bends are
    std::vector<float> on[kSets];           // the face a set's pad is to lie on: its way out, and (if given) the box it's in
};

constexpr int kGroups = 16;  // finger * 3 + (part - 1); 15 the palm
inline bool GroupsMeet(int a, int b) {  // which are measured: two fingers' parts; a finger's outer two parts and the palm
    if (b == 15)
        return a != 15 && a % 3 != 0;
    return a / 3 != b / 3;
}
struct Mats {
    float m[handpose::kBones][12];
};

class Fitter {
public:
    const Gun* gun = nullptr;
    std::vector<const HandMesh*> hands;
    float whole[handpose::kBones][12], place0[12], pivot[3];
    Grid all, part, rest0;  // the least over the poses; the part alone at rest (left); the gun alone at rest
    std::vector<Grid> faces;  // the part's faces looking one way, each: what a finger's part lay on
    int faceOf[kSets];        // each set's
    Wants wants;
    float allowSkin[kHands][kSets], allowBall[kHands][kSets];
    float bent[5][3];       // how far each joint is bent in the table (degrees, signed)
    float low[5][3], high[5][3];

    struct Ent {
        int bone;
        float w, x, y, z;
    };
    struct Point {
        int first, count, set;
        float r;       // a ball's; 0 a point of the skin
        bool pad;      // faces as the palm does
        float area;
    };
    struct Hand {
        std::vector<Ent> ents;
        std::vector<Point> skin, balls;
        std::vector<int> core[kGroups];      // balls of each finger's three parts, and the palm's (with the skin over the knuckles)
        float apart[kGroups][kGroups];       // how far into each other they may be
    } hand[kHands];
    // What an exact check found past the aim, kept for the next descents: a place of the skin in the gun (its depth by the grid, and how much deeper it
    // really was), or a place on the gun in the hand and the triangle of skin it came through.
    struct Pin {
        int hand;
        bool reverse;
        float x[3], sign, more, allow;  // the gun's place (in the hand's place on the part); the skin's winding; the exact depth less this one's; m
        Point v[3];
    };
    std::vector<Pin> pins;
    Hand pinned[kHands];  // (their corners' weights)
    std::vector<std::array<float, 3>> facePoints;  // a handle's front
    std::vector<std::array<float, 3>> marks0;      // places all over the hand as the table has it: how far a fit is from it
    std::vector<int> markEnt0, markEntN;

    // ---- posing
    void Bones(const Params& p, float (*out)[12]) const {
        std::memcpy(out, whole, sizeof(whole));
        const double* v = p.v.data();
        // The thumb: rolled about its first bone and swung at its base, then bent.
        {
            float joints[5][4][3];
            handpose::Joints(joints);
            float axis[3];
            Sub(joints[0][1], joints[0][0], axis);
            RollFinger(out, 0, axis, joints[0][0], static_cast<float>(v[8]));
            if (v[7] != 0.0)
                handpose::SwingFinger(out, 0, static_cast<float>(v[7]));
            const float bend[3] = {static_cast<float>(v[6]), static_cast<float>(v[9]), static_cast<float>(v[10])};
            handpose::BendFingerJoints(out, 0, bend);
        }
        for (int f = 1; f < 5; ++f) {
            const double* b = v + 11 + (f - 1) * 4;
            if (b[3] != 0.0)
                handpose::SwingFinger(out, f, static_cast<float>(b[3]));
            const float bend[3] = {static_cast<float>(b[0]), static_cast<float>(b[1]), static_cast<float>(b[2])};
            handpose::BendFingerJoints(out, f, bend);
        }
    }
    static void RollFinger(float (*bones)[12], int finger, const float* axisBind, const float* jointBind, float degrees) {
        if (degrees == 0.0f)
            return;
        const float* first = nullptr;
        for (int b = 0; b < handpose::kBones; ++b)
            if (meshdump::kFinger[b] == finger && refit::kDepth[b] == 1)
                first = bones[b];
        if (!first)
            return;
        float axis[3], at[3], turn[12];
        for (int i = 0; i < 3; ++i)
            axis[i] = first[i * 4] * axisBind[0] + first[i * 4 + 1] * axisBind[1] + first[i * 4 + 2] * axisBind[2];
        meshdump::Normalize(axis);
        ApplyM(first, jointBind, at);
        About(axis, degrees, at, turn);
        for (int b = 0; b < handpose::kBones; ++b)
            if (meshdump::kFinger[b] == finger && refit::kDepth[b] >= 1) {
                float m[12];
                Mul(turn, bones[b], m);
                std::memcpy(bones[b], m, 48);
            }
    }
    static void About(const float* axis, float degrees, const float* at, float* m) {
        const float a = degrees * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a), t = 1.0f - c, x = axis[0], y = axis[1], z = axis[2];
        const float r[9] = {t * x * x + c, t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c, t * y * z - s * x, t * x * z - s * y, t * y * z + s * x, t * z * z + c};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                m[i * 4 + j] = r[i * 3 + j];
            m[i * 4 + 3] = at[i] - (r[i * 3] * at[0] + r[i * 3 + 1] * at[1] + r[i * 3 + 2] * at[2]);
        }
    }
    // The hand's place on the part: the table's, turned about the pivot and moved.
    void Place(const Params& p, float* out) const {
        const float w[3] = {static_cast<float>(p.v[3]), static_cast<float>(p.v[4]), static_cast<float>(p.v[5])};
        const float degrees = std::sqrt(Dot3(w, w));
        float turn[12];
        std::memcpy(turn, kIdentity, 48);
        if (degrees > 1e-6f) {
            const float axis[3] = {w[0] / degrees, w[1] / degrees, w[2] / degrees};
            About(axis, degrees, pivot, turn);
        }
        for (int k = 0; k < 3; ++k)
            turn[k * 4 + 3] += static_cast<float>(p.v[static_cast<size_t>(k)]) * 0.001f;
        Mul(turn, place0, out);
    }

    // ---- making
    void SetTable(const float (*w)[12], const float* place) {
        std::memcpy(whole, w, sizeof(whole)), std::memcpy(place0, place, 48);
        for (int f = 0; f < 5; ++f) {
            Flexion(whole, f, bent[f]);
            static const float kLow[3] = {-20.0f, -2.0f, -2.0f}, kHigh[3] = {95.0f, 110.0f, 90.0f};
            for (int j = 0; j < 3; ++j) {
                if (f == 0)
                    low[f][j] = j == 0 ? -40.0f : std::min(0.0f, -8.0f - bent[f][j]), high[f][j] = j == 0 ? 40.0f : std::max(0.0f, 75.0f - bent[f][j]);
                else
                    low[f][j] = std::min(0.0f, kLow[j] - bent[f][j]), high[f][j] = std::max(0.0f, kHigh[j] - bent[f][j]);
            }
        }
    }
    // A finger bent as no hand bends (a joint well past its range) is laid as the ones beside it are: the table it's fitted from then has that one so.
    static bool Natural(float (*w)[12], int f, bool asked, float* was, float* now) {
        float own[5][3];
        for (int k = 0; k < 5; ++k)
            Flexion(w, k, own[k]);
        std::memcpy(was, own[f], 12);
        if (!asked && own[f][0] < 105.0f && own[f][1] < 120.0f && own[f][2] < 100.0f)
            return false;
        int n = 0;
        for (int j = 0; j < 3; ++j)
            now[j] = 0.0f;
        for (int k = std::max(1, f - 1); k <= std::min(4, f + 1); ++k)
            if (k != f) {
                ++n;
                for (int j = 0; j < 3; ++j)
                    now[j] += own[k][j];
            }
        for (int j = 0; j < 3; ++j)
            now[j] /= static_cast<float>(std::max(n, 1));
        for (int b = 0; b < handpose::kBones; ++b)
            if (meshdump::kFinger[b] == f && refit::kDepth[b] >= 1)
                std::memcpy(w[b], w[1], 48);
        handpose::BendFingerJoints(w, f, now);
        return true;
    }
    // How far each of a finger's joints is bent towards the palm from the glove as made: the part of its turn about the axis it bends on.
    static void Flexion(const float (*bones)[12], int f, float* out) {
        const float* at[4] = {};
        for (int b = 0; b < handpose::kBones; ++b)
            if (meshdump::kFinger[b] == f && refit::kDepth[b] >= 1)
                at[refit::kDepth[b]] = bones[b];
        // The axis: what BendFingerJoints turns a straight finger about.
        float test[handpose::kBones][12], axis[3] = {};
        for (int b = 0; b < handpose::kBones; ++b)
            std::memcpy(test[b], kIdentity, 48);
        const float ten[3] = {10.0f, 0.0f, 0.0f};
        handpose::BendFingerJoints(test, f, ten);
        for (int b = 0; b < handpose::kBones; ++b)
            if (meshdump::kFinger[b] == f && refit::kDepth[b] == 1)
                axis[0] = test[b][9] - test[b][6], axis[1] = test[b][2] - test[b][8], axis[2] = test[b][4] - test[b][1];
        meshdump::Normalize(axis);
        for (int d = 1; d <= 3; ++d) {
            out[d - 1] = 0.0f;
            if (!at[d])
                continue;
            float rel[12], inverse[12];
            if (d == 1)
                std::memcpy(rel, at[1], 48);
            else
                InvertRigid(at[d - 1], inverse), Mul(inverse, at[d], rel);
            const float c = std::clamp((rel[0] + rel[5] + rel[10] - 1.0f) * 0.5f, -1.0f, 1.0f), a = std::acos(c);
            const float s[3] = {rel[9] - rel[6], rel[2] - rel[8], rel[4] - rel[1]};
            const float len = std::sqrt(Dot3(s, s));
            out[d - 1] = len > 1e-6f ? a * Dot3(s, axis) / len * 180.0f / 3.14159265f : 0.0f;
        }
    }

    // A place on a triangle of the skin, by its corners' weights in the space it was made in.
    static Point PointOf(const HandMesh& m, std::vector<Ent>& ents, const size_t* v, const float* bary, int set) {
        float share[handpose::kBones] = {}, q[handpose::kBones][3] = {};
        for (int c = 0; c < 3; ++c) {
            if (bary[c] <= 0.0f)
                continue;
            const GloveVertex& x = m.v[v[c]];
            float total = 0.0f;
            for (int s = 0; s < 4; ++s)
                if (x.weight[s] > 0 && x.bone[s] < handpose::kBones)
                    total += x.weight[s];
            for (int s = 0; s < 4; ++s)
                if (x.weight[s] > 0 && x.bone[s] < handpose::kBones) {
                    const float w = bary[c] * x.weight[s] / total;
                    share[x.bone[s]] += w;
                    for (int k = 0; k < 3; ++k)
                        q[x.bone[s]][k] += w * x.pos[k];
                }
        }
        Point p{};
        p.first = static_cast<int>(ents.size()), p.count = 0, p.set = set;
        for (int b = 0; b < handpose::kBones; ++b)
            if (share[b] > 0.0f)
                ents.push_back({b, share[b], q[b][0], q[b][1], q[b][2]}), ++p.count;
        return p;
    }
    // How deep a pin is, less what it may be (m), these its places now.
    float PinOver(const Pin& p, const float (*c)[3]) const {
        if (!p.reverse)
            return -all.At(c[0]) + p.more - p.allow;
        float e1[3], e2[3], n[3], d[3];
        Sub(c[1], c[0], e1), Sub(c[2], c[0], e2), Cross3(e1, e2, n);
        meshdump::Normalize(n);
        Sub(c[0], p.x, d);
        return p.sign * Dot3(n, d) + p.more - p.allow;
    }
    void AddPin(const Spot& s, const PosedHand& posed, float allow) {
        const HandMesh& m = *hands[static_cast<size_t>(s.hand)];
        Pin p{};
        p.hand = s.hand, p.reverse = s.reverse, p.allow = allow, p.sign = posed.all.sign, std::memcpy(p.x, s.in, 12);
        float corner[9];
        if (s.reverse) {
            int tri = -1;
            posed.bare.Nearest(s.in, 0.05f, &tri);
            if (tri < 0)
                return;
            std::memcpy(corner, posed.bare.Tri(tri), 36);
        }
        // The triangle: that one, or the nearest to the skin's place.
        float least = 1.0f, bary[3] = {1, 0, 0};
        size_t v[3] = {};
        int set = s.set;
        for (size_t t = 0; t + 2 < m.tris.size(); t += 3) {
            const float* a[3];
            for (int c = 0; c < 3; ++c)
                a[c] = &posed.at[static_cast<size_t>(m.tris[t + static_cast<size_t>(c)]) * 3];
            if (s.reverse) {
                if (std::memcmp(a[0], corner, 12) || std::memcmp(a[1], corner + 3, 12) || std::memcmp(a[2], corner + 6, 12))
                    continue;
                least = 0.0f;
            } else {
                // (the places over it 24 a side: near enough, the rest is in how much deeper it really was)
                float e1[3], e2[3], d[3];
                Sub(a[1], a[0], e1), Sub(a[2], a[0], e2), Sub(s.in, a[0], d);
                const float d11 = Dot3(e1, e1), d12 = Dot3(e1, e2), d22 = Dot3(e2, e2), g1 = Dot3(d, e1), g2 = Dot3(d, e2), det = d11 * d22 - d12 * d12;
                if (det <= 1e-18f)
                    continue;
                float u = std::clamp((d22 * g1 - d12 * g2) / det, 0.0f, 1.0f), w = std::clamp((d11 * g2 - d12 * g1) / det, 0.0f, 1.0f);
                if (u + w > 1.0f) {
                    const float k = 1.0f / (u + w);
                    u *= k, w *= k;
                }
                float o[3];
                for (int k = 0; k < 3; ++k)
                    o[k] = d[k] - e1[k] * u - e2[k] * w;
                const float off = std::sqrt(Dot3(o, o));
                if (off >= least)
                    continue;
                least = off, bary[0] = 1.0f - u - w, bary[1] = u, bary[2] = w;
            }
            for (int c = 0; c < 3; ++c)
                v[c] = static_cast<size_t>(m.tris[t + static_cast<size_t>(c)]);
            set = m.triSet[t / 3];
            if (s.reverse)
                break;
        }
        if (least > 0.002f)
            return;
        std::vector<Ent>& ents = pinned[s.hand].ents;
        float now[3][3] = {};
        if (s.reverse) {
            for (int c = 0; c < 3; ++c) {
                float one[3] = {};
                one[c] = 1.0f;
                p.v[c] = PointOf(m, ents, v, one, set);
                std::memcpy(now[c], &posed.at[v[c] * 3], 12);
            }
        } else {
            p.v[0] = PointOf(m, ents, v, bary, set);
            std::memcpy(now[0], s.in, 12);
        }
        p.more = 0.0f;
        p.more = std::clamp(s.d - (PinOver(p, now) + allow), -0.002f, 0.002f);
        pins.push_back(p);
    }

    // The points of the skin, spacing apart at most, and the balls inside the hand as these bones and this place have it.
    void MakeHand(size_t which, const Params& now, float spacing) {
        const HandMesh& m = *hands[which];
        Hand& h = hand[which];
        std::set<std::array<int, 4>> taken;  // (the skin's points even: one for each cell of its set)
        h.ents.clear(), h.skin.clear(), h.balls.clear();
        for (auto& c : h.core)
            c.clear();
        float bones[handpose::kBones][12], place[12], onPart[handpose::kBones][12];
        Bones(now, bones), Place(now, place);
        for (int b = 0; b < handpose::kBones; ++b)
            Mul(place, bones[b], onPart[b]);
        // The skin, by its bones' weights in the space it was made in.
        float pads[2][3];
        for (int k = 0; k < 3; ++k)
            pads[0][k] = meshdump::kPalm[k], pads[1][k] = meshdump::kPalm[k] + meshdump::kAcross[k];
        meshdump::Normalize(pads[1]);
        auto add = [&](const size_t* v, const float* bary, int set, float area) {
            std::array<int, 4> key{0, 0, 0, set};
            for (int k = 0; k < 3; ++k)
                key[static_cast<size_t>(k)] = static_cast<int>(std::floor((bary[0] * m.v[v[0]].pos[k] + bary[1] * m.v[v[1]].pos[k] + bary[2] * m.v[v[2]].pos[k]) / spacing));
            if (!taken.insert(key).second)
                return;
            float share[handpose::kBones] = {}, q[handpose::kBones][3] = {};
            for (int c = 0; c < 3; ++c) {
                if (bary[c] <= 0.0f)
                    continue;
                const GloveVertex& x = m.v[v[c]];
                float total = 0.0f;
                for (int s = 0; s < 4; ++s)
                    if (x.weight[s] > 0 && x.bone[s] < handpose::kBones)
                        total += x.weight[s];
                for (int s = 0; s < 4; ++s)
                    if (x.weight[s] > 0 && x.bone[s] < handpose::kBones) {
                        const float w = bary[c] * x.weight[s] / total;
                        share[x.bone[s]] += w;
                        for (int k = 0; k < 3; ++k)
                            q[x.bone[s]][k] += w * x.pos[k];
                    }
            }
            Point p;
            p.first = static_cast<int>(h.ents.size()), p.count = 0, p.set = set, p.r = 0.0f, p.area = area;
            for (int b = 0; b < handpose::kBones; ++b)
                if (share[b] > 0.0f)
                    h.ents.push_back({b, share[b], q[b][0], q[b][1], q[b][2]}), ++p.count;
            float e1[3], e2[3], n[3];
            Sub(m.v[v[1]].pos, m.v[v[0]].pos, e1), Sub(m.v[v[2]].pos, m.v[v[0]].pos, e2), Cross3(e1, e2, n);
            meshdump::Normalize(n);
            p.pad = Dot3(n, pads[FingerOfSet(set) == 0 ? 1 : 0]) > 0.25f;
            h.skin.push_back(p);
        };
        std::vector<uint8_t> done(m.v.size(), 0);
        for (size_t t = 0; t + 2 < m.tris.size(); t += 3) {
            const size_t v[3] = {static_cast<size_t>(m.tris[t]), static_cast<size_t>(m.tris[t + 1]), static_cast<size_t>(m.tris[t + 2])};
            const int set = m.triSet[t / 3];
            for (int c = 0; c < 3; ++c)
                if (!done[static_cast<size_t>(m.weld[v[c]])]) {
                    done[static_cast<size_t>(m.weld[v[c]])] = 1;
                    const size_t w[3] = {v[c], v[(c + 1) % 3], v[(c + 2) % 3]};
                    const float b[3] = {1, 0, 0};
                    add(w, b, m.setOf[v[c]], 1.0f);
                }
            float e1[3], e2[3], e3[3];
            Sub(m.v[v[1]].pos, m.v[v[0]].pos, e1), Sub(m.v[v[2]].pos, m.v[v[0]].pos, e2), Sub(m.v[v[2]].pos, m.v[v[1]].pos, e3);
            const float span = std::sqrt(std::max({Dot3(e1, e1), Dot3(e2, e2), Dot3(e3, e3)}));
            const int steps = std::clamp(static_cast<int>(std::ceil(span / spacing)), 1, 60);
            if (steps < 2)
                continue;
            for (int i = 0; i <= steps; ++i)
                for (int j = 0; i + j <= steps; ++j) {
                    const int corners = (i == 0 ? 1 : 0) + (j == 0 ? 1 : 0) + (i + j == steps ? 1 : 0);
                    if (corners >= 2)
                        continue;
                    if (corners == 1) {  // (an edge's points once: by the triangle whose corners come first)
                        const size_t a = i == 0 ? v[0] : j == 0 ? v[0] : v[1], b = i == 0 ? v[2] : j == 0 ? v[1] : v[2];
                        if (m.weld[a] > m.weld[b])
                            continue;
                    }
                    const float b[3] = {static_cast<float>(steps - i - j) / static_cast<float>(steps), static_cast<float>(i) / static_cast<float>(steps), static_cast<float>(j) / static_cast<float>(steps)};
                    add(v, b, set, 1.0f);
                }
        }
        // The balls: made in the glove as made (its fingers apart), so each goes with its own finger; as big here as that finger's own skin leaves it.
        if (made[which].empty() || madeFor[which] != (spacing > 0.003f))
            MakeBalls(which, spacing > 0.003f ? 0.003f : 0.0022f, spacing > 0.003f ? 0.0014f : 0.0009f), madeFor[which] = spacing > 0.003f;
        PosedHand posed;
        BuildPosed(m, bones, place, posed);
        Surface own[6];  // each finger's skin, and the palm's
        for (size_t t = 0; t + 2 < m.tris.size(); t += 3) {
            if (!outer[which][t / 3])
                continue;
            const int f = FingerOfSet(m.triSet[t / 3]), d = f >= 0 ? (m.triSet[t / 3] - 1) % 4 : 0;
            const float *x = &posed.at[static_cast<size_t>(m.tris[t]) * 3], *y = &posed.at[static_cast<size_t>(m.tris[t + 1]) * 3], *z = &posed.at[static_cast<size_t>(m.tris[t + 2]) * 3];
            if (f >= 0)
                own[f].Add(x, y, z, 0);
            if (d <= 1)
                own[5].Add(x, y, z, 0);
        }
        for (Surface& o : own)
            o.Build();
        std::vector<Ball> kept = made[which];
        ParallelFor(kept.size(), [&](size_t i) {
            Ball& k = kept[i];
            float c[3] = {};
            for (int e = 0; e < handpose::kBones; ++e)
                if (k.share[e] > 0.0f) {
                    float q[3];
                    ApplyM(onPart[e], k.c, q);
                    for (int x = 0; x < 3; ++x)
                        c[x] += k.share[e] * q[x];
                }
            const int f = FingerOfSet(k.set), d = f >= 0 ? (k.set - 1) % 4 : 0;
            float r = k.r + 0.0003f;
            if (f >= 0)
                r = std::min(r, own[f].Nearest(c, 0.06f));
            if (d <= 1)
                r = std::min(r, own[5].Nearest(c, 0.06f));
            k.r = posed.all.In(c) ? r : 0.0f;
        });
        for (const Ball& k : kept) {
            if (k.r < 0.002f)
                continue;
            Point p;
            p.first = static_cast<int>(h.ents.size()), p.count = 0, p.set = k.set, p.r = k.r, p.pad = false, p.area = 1.0f;
            for (int e = 0; e < handpose::kBones; ++e)
                if (k.share[e] > 0.0f)
                    h.ents.push_back({e, k.share[e], k.c[0] * k.share[e], k.c[1] * k.share[e], k.c[2] * k.share[e]}), ++p.count;
            const int index = static_cast<int>(h.balls.size());
            h.balls.push_back(p);
            if (k.group >= 0)
                h.core[k.group].push_back(index);
        }
    }
    struct Ball {
        float c[3], r;  // in the glove as made
        int set, group;
        float share[handpose::kBones];
    };
    std::vector<Ball> made[kHands];
    bool madeFor[kHands] = {};
    std::vector<uint8_t> outer[kHands];  // each triangle: its front in the air in the glove as made
    // The balls that fill the glove as made: places inside on a lattice, each as big as fits, the biggest first, none that another all but stands for.
    void MakeBalls(size_t which, float lattice, float stands) {
        const HandMesh& m = *hands[which];
        float bones[handpose::kBones][12];
        for (auto& b : bones)
            std::memcpy(b, kIdentity, 48);
        PosedHand posed;
        BuildPosed(m, bones, kIdentity, posed);
        outer[which].assign(m.tris.size() / 3, 0);
        ParallelFor(outer[which].size(), [&](size_t t) {
            const float *x = &posed.at[static_cast<size_t>(m.tris[t * 3]) * 3], *y = &posed.at[static_cast<size_t>(m.tris[t * 3 + 1]) * 3], *z = &posed.at[static_cast<size_t>(m.tris[t * 3 + 2]) * 3];
            float e1[3], e2[3], n[3];
            Sub(y, x, e1), Sub(z, x, e2), Cross3(e1, e2, n);
            const float len = std::sqrt(Dot3(n, n));
            if (len < 1e-12f)
                return;
            for (int s = 0; s < 4 && !outer[which][t]; ++s) {
                const float u = s == 1 ? 0.6f : s == 0 ? 1.0f / 3 : 0.2f, v = s == 2 ? 0.6f : s == 0 ? 1.0f / 3 : 0.2f;
                float q[3];
                for (int k = 0; k < 3; ++k)
                    q[k] = x[k] + e1[k] * u + e2[k] * v + posed.all.sign * n[k] / len * 0.0003f;
                if (posed.all.Winding(q) < 0.5)
                    outer[which][t] = 1;
            }
        });
        struct Place {
            float c[3], r;
        };
        auto stood = [](const Place& b, const std::vector<Place>& by, float most) {
            for (const Place& k : by) {
                float d[3];
                Sub(b.c, k.c, d);
                const float reach = k.r - b.r + most;
                if (reach > 0.0f && Dot3(d, d) <= reach * reach)
                    return true;
            }
            return false;
        };
        std::vector<float> shares(m.v.size() * handpose::kBones, 0.0f);
        for (size_t i = 0; i < m.v.size(); ++i)
            for (int s = 0; s < 4; ++s)
                if (m.v[i].weight[s] > 0 && m.v[i].bone[s] < handpose::kBones)
                    shares[i * handpose::kBones + static_cast<size_t>(m.v[i].bone[s])] += m.v[i].weight[s];
        made[which].clear();
        // Each finger by its own skin alone, closed at the palm (fingers side by side touch in the glove as made); 5: the whole hand, for the palm and the cuff.
        for (int tube = 0; tube < 6; ++tube) {
            Surface all5, bare5;
            std::vector<uint8_t> drawn(m.v.size(), 0);
            if (tube < 5) {
                std::vector<int> tris;
                for (size_t t = 0; t + 2 < m.tris.size(); t += 3)
                    if (FingerOfSet(m.triSet[t / 3]) == tube)
                        tris.insert(tris.end(), m.tris.begin() + static_cast<std::ptrdiff_t>(t), m.tris.begin() + static_cast<std::ptrdiff_t>(t) + 3);
                for (size_t t = 0; t + 2 < tris.size(); t += 3)
                    all5.Add(&posed.at[static_cast<size_t>(tris[t]) * 3], &posed.at[static_cast<size_t>(tris[t + 1]) * 3], &posed.at[static_cast<size_t>(tris[t + 2]) * 3], 0);
                for (const auto& loop : OpenLoops(m, tris)) {
                    float mid[3] = {};
                    for (int i : loop)
                        for (int k = 0; k < 3; ++k)
                            mid[k] += posed.at[static_cast<size_t>(i) * 3 + static_cast<size_t>(k)] / static_cast<float>(loop.size());
                    for (size_t k = 0; k < loop.size(); ++k)
                        all5.Add(&posed.at[static_cast<size_t>(loop[k]) * 3], &posed.at[static_cast<size_t>(loop[(k + 1) % loop.size()]) * 3], mid, 0, 1);
                }
                all5.Build();
                for (size_t t = 0; t + 2 < tris.size(); t += 3) {
                    const float *x = &posed.at[static_cast<size_t>(tris[t]) * 3], *y = &posed.at[static_cast<size_t>(tris[t + 1]) * 3], *z = &posed.at[static_cast<size_t>(tris[t + 2]) * 3];
                    float e1[3], e2[3], n[3], q[3];
                    Sub(y, x, e1), Sub(z, x, e2), Cross3(e1, e2, n);
                    const float len = std::sqrt(Dot3(n, n));
                    if (len < 1e-12f)
                        continue;
                    for (int k = 0; k < 3; ++k)
                        q[k] = (x[k] + y[k] + z[k]) / 3.0f + all5.sign * n[k] / len * 0.0003f;
                    if (all5.Winding(q) < 0.5) {
                        bare5.Add(x, y, z, 0);
                        for (size_t k = 0; k < 3; ++k)
                            drawn[static_cast<size_t>(tris[t + k])] = 1;
                    }
                }
                bare5.Build();
            } else {
                all5 = posed.all, bare5 = posed.bare;
                for (size_t t = 0; t < m.tris.size(); ++t)
                    if (outer[which][t / 3])
                        drawn[static_cast<size_t>(m.tris[t])] = 1;
            }
            if (!all5.Count() || !bare5.Count())
                continue;
            float lo[3];
            int n[3];
            for (int k = 0; k < 3; ++k)
                lo[k] = all5.nodes[0].lo[k], n[k] = static_cast<int>((all5.nodes[0].hi[k] - lo[k]) / lattice) + 1;
            std::vector<std::vector<Place>> rows(static_cast<size_t>(n[1]) * static_cast<size_t>(n[2]));
            ParallelFor(rows.size(), [&](size_t row) {
                for (int x = 0; x < n[0]; ++x) {
                    Place b;
                    b.c[0] = lo[0] + (static_cast<float>(x) + 0.5f) * lattice, b.c[1] = lo[1] + (static_cast<float>(row % static_cast<size_t>(n[1])) + 0.5f) * lattice,
                    b.c[2] = lo[2] + (static_cast<float>(row / static_cast<size_t>(n[1])) + 0.5f) * lattice;
                    if (all5.Winding(b.c) <= 0.5)
                        continue;
                    b.r = bare5.Nearest(b.c, 0.05f);
                    if (b.r >= 0.0022f)
                        rows[row].push_back(b);
                }
            });
            std::vector<Place> found, kept;
            for (const auto& r : rows)
                found.insert(found.end(), r.begin(), r.end());
            std::sort(found.begin(), found.end(), [](const Place& a, const Place& b) { return a.r > b.r; });
            for (const Place& b : found)
                if (!stood(b, kept, stands))
                    kept.push_back(b);
            std::vector<Ball> here(kept.size());
            ParallelFor(kept.size(), [&](size_t k) {
                Ball& o = here[k];
                o = Ball{};
                std::memcpy(o.c, kept[k].c, 12), o.r = kept[k].r;
                // It goes with the skin it touches.
                float total = 0.0f, votes[kSets] = {};
                for (size_t i = 0; i < m.v.size(); ++i) {
                    if (!drawn[i] || (tube < 5 && FingerOfSet(m.setOf[i]) != tube))
                        continue;
                    float d[3];
                    Sub(&posed.at[i * 3], o.c, d);
                    const float off = std::sqrt(Dot3(d, d)) - o.r;
                    if (off > 0.004f)
                        continue;
                    const float w = 1.0f / (0.0007f + std::max(off, 0.0f));
                    total += w, votes[m.setOf[i]] += w;
                    for (size_t b = 0; b < handpose::kBones; ++b)
                        o.share[b] += w * shares[i * handpose::kBones + b];
                }
                float kept1 = 0.0f;
                for (float& s : o.share)
                    s = total > 0.0f && s > 0.02f * total ? s : 0.0f, kept1 += s;
                for (float& s : o.share)
                    s = kept1 > 0.0f ? s / kept1 : 0.0f;
                o.set = static_cast<int>(std::max_element(votes, votes + kSets) - votes);
                const int f = FingerOfSet(o.set);
                if (kept1 <= 0.0f || (tube == 5 && f >= 0 && (o.set - 1) % 4 != 0))
                    o.r = 0.0f;
            });
            for (const Ball& b : here)
                if (b.r > 0.0f)
                    made[which].push_back(b);
        }
        // The fingers against each other, and against the palm: fewer, the big ones.
        std::vector<Place> cores[kGroups];
        for (Ball& b : made[which]) {
            const int f = FingerOfSet(b.set), d = f >= 0 ? (b.set - 1) % 4 : 0;
            b.group = f >= 0 && d >= 1 && b.r > 0.003f ? f * 3 + d - 1 : (b.set == 0 || (f >= 0 && d == 0)) && b.r > 0.005f ? 15 : -1;
            if (b.group < 0)
                continue;
            Place p;
            std::memcpy(p.c, b.c, 12), p.r = b.r;
            if (stood(p, cores[b.group], b.group == 15 ? 0.004f : 0.0018f))
                b.group = -1;
            else
                cores[b.group].push_back(p);
        }
    }
    void MatsAt(const Params& p, Mats& out) const {
        float bones[handpose::kBones][12], place[12];
        Bones(p, bones), Place(p, place);
        for (int b = 0; b < handpose::kBones; ++b)
            Mul(place, bones[b], out.m[b]);
    }
    static void PointAt(const Hand& h, const Point& p, const float (*m)[12], float* o) {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        const Ent* e = &h.ents[static_cast<size_t>(p.first)];
        for (int k = 0; k < p.count; ++k, ++e) {
            const float* r = m[e->bone];
            x += r[0] * e->x + r[1] * e->y + r[2] * e->z + r[3] * e->w;
            y += r[4] * e->x + r[5] * e->y + r[6] * e->z + r[7] * e->w;
            z += r[8] * e->x + r[9] * e->y + r[10] * e->z + r[11] * e->w;
        }
        o[0] = x, o[1] = y, o[2] = z;
    }
    struct Pair {
        float into = -1.0f;
        int a = -1, b = -1;  // the two balls
    };
    static constexpr float kShort = 0.008f;
    static void PairsOf(const Hand& h, const float (*m)[12], Pair (*out)[kGroups]) {
        static thread_local std::vector<std::array<float, 4>> at[kGroups];
        float mid[kGroups][4];
        for (int g = 0; g < kGroups; ++g) {
            at[g].resize(h.core[g].size());
            float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
            for (size_t k = 0; k < h.core[g].size(); ++k) {
                const Point& p = h.balls[static_cast<size_t>(h.core[g][k])];
                PointAt(h, p, m, at[g][k].data()), at[g][k][3] = p.r;
                for (int c = 0; c < 3; ++c)
                    lo[c] = std::min(lo[c], at[g][k][static_cast<size_t>(c)]), hi[c] = std::max(hi[c], at[g][k][static_cast<size_t>(c)]);
            }
            for (int c = 0; c < 3; ++c)
                mid[g][c] = 0.5f * (lo[c] + hi[c]);
            mid[g][3] = 0.0f;
            for (const auto& p : at[g])
                mid[g][3] = std::max(mid[g][3], p[3] + std::sqrt((p[0] - mid[g][0]) * (p[0] - mid[g][0]) + (p[1] - mid[g][1]) * (p[1] - mid[g][1]) + (p[2] - mid[g][2]) * (p[2] - mid[g][2])));
        }
        for (int a = 0; a < kGroups; ++a)
            for (int b = 0; b < kGroups; ++b)
                out[a][b] = Pair{};
        for (int a = 0; a < kGroups - 1; ++a)
            for (int b = a + 1; b < kGroups; ++b) {
                if (!GroupsMeet(a, b) || at[a].empty() || at[b].empty())
                    continue;
                // (up to 8 mm short of each other too: the balls leave a finger's corners out, so a pair may be asked to keep air between theirs)
                const float dx = mid[a][0] - mid[b][0], dy = mid[a][1] - mid[b][1], dz = mid[a][2] - mid[b][2], all = mid[a][3] + mid[b][3] + kShort;
                if (dx * dx + dy * dy + dz * dz > all * all)
                    continue;
                Pair best;
                best.into = -kShort;
                for (size_t i = 0; i < at[a].size(); ++i) {
                    const auto& p = at[a][i];
                    for (size_t j = 0; j < at[b].size(); ++j) {
                        const auto& q = at[b][j];
                        const float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2], reach = p[3] + q[3] - best.into, d2 = x * x + y * y + z * z;
                        if (reach > 0.0f && d2 < reach * reach)
                            best.into = p[3] + q[3] - std::sqrt(d2), best.a = h.core[a][i], best.b = h.core[b][j];
                    }
                }
                out[a][b] = best;
            }
    }
    // How far the fingers may be into each other: as the glove as made has them, or the table's own up to 1.5 mm, and 0.4 more.
    void AllowPairs() {
        Mats made, own;
        for (auto& m : made.m)
            std::memcpy(m, kIdentity, 48);
        MatsAt(Params{}, own);
        for (size_t w = 0; w < hands.size(); ++w) {
            Pair p[kGroups][kGroups], q[kGroups][kGroups];
            PairsOf(hand[w], made.m, p), PairsOf(hand[w], own.m, q);
            for (int a = 0; a < kGroups; ++a)
                for (int b = 0; b < kGroups; ++b)  // (two fingers' first parts: their skins are one at the web, 2 mm more)
                    hand[w].apart[a][b] = std::max({p[a][b].into, std::min(q[a][b].into, 0.0015f), 0.0f}) + (b < 15 && a % 3 == 0 && b % 3 == 0 ? 0.0024f : 0.0004f);
        }
    }
    void MakeMarks() {
        marks0.clear(), markEnt0.clear(), markEntN.clear();
        Mats m;
        MatsAt(Params{}, m);
        std::map<int, int> count, seen;
        for (const Point& s : hand[0].skin)
            ++count[s.set];
        for (const Point& s : hand[0].skin) {
            const int every = std::max(1, count[s.set] / 10);
            if (s.set == 21 || seen[s.set]++ % every)
                continue;
            std::array<float, 3> q;
            PointAt(hand[0], s, m.m, q.data());
            marks0.push_back(q), markEnt0.push_back(s.first), markEntN.push_back(s.count);
        }
    }
#include "look.h"
};
