#pragma once
// A soldier's drawn body as shapes on his bones: how far a point is from what's seen of him, and which way out (weapon.txt "solidmen": solidmen.h).
//
// The physics has one thick upright body for a man (the gun stopped 13 to 23 cm before his vest at it, 2026-12-23), and his bones' own capsules are the ones shots are tried against, 0.25 m
// round his belly. Neither is what's seen. So here each stretch of him between two joints has a table made from the game's own meshes (tools/menshapes.py): how far out from the stretch's line
// his clothes, his vest, his packs are, every 2 cm along it and every 11 degrees round it. A man wears an upper body, a lower one, a head and things on it: whichever of them is further out counts.
//
// Pure, header only. Test: tools/closementest.cpp, against the same meshes skinned to poses.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

#include "menshapedata.h"

namespace menshape {

constexpr int kBones = 213;       // the soldiers' skeleton (veniceantske01)
constexpr int kKinds = 4;         // Mesh::kind
constexpr int kOnMost = 4;        // things on a head at once

// What he has on, and the tables of it all together.
struct Dress {
    int upper = -1, lower = -1, head = -1, on[kOnMost] = {-1, -1, -1, -1};  // kMesh's; -1: not known (or nothing on it)
    int ons = 0;
    bool operator==(const Dress& o) const {
        return upper == o.upper && lower == o.lower && head == o.head && ons == o.ons && std::memcmp(on, o.on, sizeof(on)) == 0;
    }
    // A mesh seen on him. True: that's new.
    bool Add(int mesh) {
        if (mesh < 0 || mesh >= kMeshes)
            return false;
        int* const at = kMesh[mesh].kind == 0 ? &upper : kMesh[mesh].kind == 1 ? &lower : kMesh[mesh].kind == 2 ? &head : nullptr;
        if (at) {
            const bool is = *at == -1;
            if (is)
                *at = mesh;
            return is;
        }
        for (int i = 0; i < ons; ++i)
            if (on[i] == mesh)
                return false;
        if (ons == kOnMost)
            return false;
        on[ons++] = mesh;
        return true;
    }
};
struct Tables {
    uint8_t out[kParts][kRowsMost][kRound] = {};
    float reach[kParts] = {};  // the furthest of each (metres)
};
inline int Rows(int part) {
    return kStretch[part].cells + 1 + 2 * kCap;
}
// bare: his draws have told all he has on (nothing on his head if none did).
inline void Fill(const Dress& d, bool bare, Tables& t) {
    int list[3 + kOnMost + 1], n = 0;
    list[n++] = d.upper >= 0 ? d.upper : kAnyUpper;
    // (One mesh for the whole of him, a scene's man: legs and all.)
    const bool whole = d.upper >= 0 && kMesh[d.upper].from[12] >= 0;
    if (d.lower >= 0 || !whole)
        list[n++] = d.lower >= 0 ? d.lower : kAnyLower;
    list[n++] = d.head >= 0 ? d.head : kBareHead;
    for (int i = 0; i < d.ons; ++i)
        list[n++] = d.on[i];
    if (!d.ons && !bare)
        list[n++] = kAnyHelmet;
    std::memset(t.out, 0, sizeof(t.out));
    for (int p = 0; p < kParts; ++p) {
        int most = 0;
        for (int i = 0; i < n; ++i) {
            const int from = kMesh[list[i]].from[p];
            if (from < 0)
                continue;
            const uint8_t* s = kOut + from;
            for (int r = 0; r < Rows(p); ++r)
                for (int k = 0; k < kRound; ++k, ++s)
                    t.out[p][r][k] = std::max(t.out[p][r][k], *s), most = std::max<int>(most, *s);
        }
        t.reach[p] = static_cast<float>(most) * kUnit;
        // (Where nothing he wears is, under a coat's hem, between his legs: as far out as beside it.)
        const int first = kCap, last = kCap + kStretch[p].cells;
        for (int twice = 0; twice < 2; ++twice)
        for (int r = first; r <= last && most; ++r)
            for (int k = 0; k < kRound; ++k) {
                if (t.out[p][r][k])
                    continue;
                int left = 0, right = 0;
                while (left < kRound && !t.out[p][r][(k + kRound - left) % kRound])
                    ++left;
                while (right < kRound && !t.out[p][r][(k + right) % kRound])
                    ++right;
                if (left < kRound)
                    for (int j = 0; j < right; ++j) {
                        const int a = t.out[p][r][(k + kRound - left) % kRound], b = t.out[p][r][(k + right) % kRound];
                        t.out[p][r][(k + j) % kRound] = static_cast<uint8_t>(a + (b - a) * (left + j) / (left + right));
                    }
                else
                    for (int by = 1; by <= last - first; ++by)  // (a whole row: the nearest one's)
                        if (const int o = r - by >= first && t.out[p][r - by][0] ? r - by : r + by <= last && t.out[p][r + by][k] ? r + by : -1; o >= 0) {
                            std::memcpy(t.out[p][r], t.out[p][o], kRound);
                            break;
                        }
            }
        for (int i = 1; i <= kCap && most; ++i)
            for (int k = 0; k < kRound; ++k)
                for (const int end : {first, last})
                    if (uint8_t& o = t.out[p][end == first ? first - i : last + i][k]; !o)
                        o = static_cast<uint8_t>(t.out[p][end][k] * (3 * kCap - i) / (3 * kCap));
    }
}

// A bone in the world: its right, up and forward (rows) and its place.
struct Bone {
    float at[12] = {};
};
struct Part {
    float a[3] = {}, u[3] = {}, v[3] = {}, w[3] = {};      // its stretch now
    float wasA[3] = {}, wasU[3] = {}, wasV[3] = {}, wasW[3] = {};  // ... the picture before
};
struct Body {
    uint32_t id = 0;       // (0: none)
    bool moved = false;    // the picture before is known
    Part part[kParts];
    const Tables* tables = nullptr;
    float centre[3] = {}, reach = 0.0f;  // all of him in this
};
// The pose of this picture: bone(i) gives a Bone. What was is kept as the picture before's.
template <class BoneAt>
void Pose(Body& b, const BoneAt& bone, bool was) {
    float low[3] = {1e9f, 1e9f, 1e9f}, high[3] = {-1e9f, -1e9f, -1e9f};
    for (int p = 0; p < kParts; ++p) {
        const Stretch& s = kStretch[p];
        Part& q = b.part[p];
        std::memcpy(q.wasA, q.a, sizeof(float) * 12);
        const Bone o = bone(s.bone);
        const auto turn = [&](const float* x, float* y) {
            for (int i = 0; i < 3; ++i)
                y[i] = x[0] * o.at[i] + x[1] * o.at[3 + i] + x[2] * o.at[6 + i];
        };
        turn(s.a, q.a), turn(s.u, q.u), turn(s.v, q.v), turn(s.w, q.w);
        for (int i = 0; i < 3; ++i) {
            q.a[i] += o.at[9 + i];
            const float far_ = b.tables ? b.tables->reach[p] : 0.3f, e = q.a[i] + q.u[i] * s.length;
            low[i] = std::fmin(low[i], std::fmin(q.a[i], e) - far_), high[i] = std::fmax(high[i], std::fmax(q.a[i], e) + far_);
        }
        if (!was)
            std::memcpy(q.wasA, q.a, sizeof(float) * 12);
    }
    b.moved = was;
    float r = 0.0f;
    for (int i = 0; i < 3; ++i)
        b.centre[i] = 0.5f * (low[i] + high[i]), r += (high[i] - low[i]) * (high[i] - low[i]);
    b.reach = 0.5f * std::sqrt(r);
}
// Everything of him moved by d (another whole metre taken for the world's zero).
inline void Shift(Body& b, const float* d) {
    for (Part& p : b.part)
        for (int i = 0; i < 3; ++i)
            p.a[i] += d[i], p.wasA[i] += d[i];
    for (int i = 0; i < 3; ++i)
        b.centre[i] += d[i];
}

// (Plain comparisons: the library's are calls in this build, and these are asked thousands of times a picture.)
inline float Least(float a, float b) { return a < b ? a : b; }
inline float Most(float a, float b) { return a > b ? a : b; }
inline float Round(float y, float x) {  // atan2, to a hundredth of a degree
    const float ax = std::fabs(x), ay = std::fabs(y), most = Most(ax, ay);
    if (!(most > 0.0f))
        return 0.0f;
    const float z = Least(ax, ay) / most, q = z * z;
    float a = z * (0.99997726f + q * (-0.33262347f + q * (0.19354346f + q * (-0.11643287f + q * (0.05265332f - q * 0.01191080f)))));
    if (ay > ax)
        a = 1.57079633f - a;
    if (x < 0.0f)
        a = 3.14159265f - a;
    return y < 0.0f ? -a : a;
}

// How far a point is from one part's surface (negative: in it), no further than most is worth; the way out in normal when it's asked for.
inline float FromPart(const Body& b, int p, const float* at, float most, float* normal) {
    const Part& q = b.part[p];
    const Stretch& s = kStretch[p];
    const float d[3] = {at[0] - q.a[0], at[1] - q.a[1], at[2] - q.a[2]};
    const float along = d[0] * q.u[0] + d[1] * q.u[1] + d[2] * q.u[2];
    const float past = along < 0.0f ? along : along > s.length ? along - s.length : 0.0f;
    const float x = d[0] * q.v[0] + d[1] * q.v[1] + d[2] * q.v[2], y = d[0] * q.w[0] + d[1] * q.w[1] + d[2] * q.w[2];
    const float level = std::sqrt(x * x + y * y), out = past != 0.0f ? std::sqrt(level * level + past * past) : level;
    const float reach = b.tables->reach[p];
    if (!(reach > 0.0f) || out > reach + most)
        return 1e9f;
    float row, perRow;  // (how many rows one metre along the surface is, times out in a cap)
    constexpr float kHalfPi = 1.57079633f;
    if (past != 0.0f) {
        const float up = Round(std::fabs(past), level) / kHalfPi * kCap;
        row = past < 0.0f ? kCap - up : kCap + s.cells + up;
        perRow = kCap / kHalfPi / Most(out, 0.02f);
    } else {
        perRow = s.cells / s.length;
        row = kCap + along * perRow;
    }
    float turn = Round(y, x) * (kRound / (2.0f * 3.14159265f));
    if (turn < 0.0f)
        turn += kRound;
    const int rows = Rows(p);
    int r0 = static_cast<int>(row), t0 = static_cast<int>(turn);
    r0 = r0 < 0 ? 0 : r0 > rows - 2 ? rows - 2 : r0;
    const float fr = Least(Most(row - r0, 0.0f), 1.0f), ft = Least(turn - t0, 1.0f);
    t0 = t0 >= kRound ? t0 - kRound : t0;
    const int t1 = t0 + 1 == kRound ? 0 : t0 + 1;
    const uint8_t (*const o)[kRound] = b.tables->out[p];
    const float a = o[r0][t0], c = o[r0][t1], e = o[r0 + 1][t0], g = o[r0 + 1][t1];
    const float near_ = a + (c - a) * ft, next = e + (g - e) * ft;
    const float far_ = (near_ + (next - near_) * fr) * kUnit;
    const float byRow = (next - near_) * kUnit * perRow;
    const float byTurn = ((c - a) * (1.0f - fr) + (g - e) * fr) * kUnit * (kRound / (2.0f * 3.14159265f)) / Most(level, 0.03f);
    const float steep = std::sqrt(1.0f + byRow * byRow + byTurn * byTurn);
    const float dist = (out - far_) / steep;
    if (normal) {
        // Out from the stretch, less the way the surface rises along and round it.
        const float in_ = Most(level, 1e-4f), ex = x / in_, ey = y / in_, outer = Most(out, 1e-4f);
        const float cos_ = level / outer, sin_ = past / outer;  // (0 along the stretch itself)
        const float side = past < 0.0f ? -1.0f : 1.0f;
        // e_out = cos (ex, ey) + sin u; toward the pole: -sin side (ex, ey) + cos side u; rows grow away from the first end
        float cu, cr;
        if (past != 0.0f) {
            const float grow = past < 0.0f ? -byRow : byRow;  // (toward its pole)
            cu = sin_ - grow * cos_ * side;
            cr = cos_ + grow * std::fabs(sin_);
        } else {
            cu = -byRow, cr = 1.0f;
        }
        const float nx = cr * ex + byTurn * ey, ny = cr * ey - byTurn * ex;
        float size = 0.0f;
        for (int i = 0; i < 3; ++i)
            normal[i] = nx * q.v[i] + ny * q.w[i] + cu * q.u[i], size += normal[i] * normal[i];
        size = size > 1e-12f ? 1.0f / std::sqrt(size) : 0.0f;
        for (int i = 0; i < 3; ++i)
            normal[i] *= size;
    }
    return dist;
}
// ... from all of him: the nearest part. most: further than that is no matter.
inline float From(const Body& b, const float* at, float most, float* normal, int* part) {
    float best = 1e9f;
    int which = -1;
    for (int p = 0; p < kParts; ++p)
        if (const float d = FromPart(b, p, at, most, nullptr); d < best)
            best = d, which = p;
    if (which >= 0 && normal)
        FromPart(b, which, at, most, normal);
    if (part)
        *part = which;
    return best;
}
// How far the place at (on that part, where it was the picture before) has gone with him since.
inline void Goes(const Body& b, int p, const float* at, float* by) {
    const Part& q = b.part[p];
    const float d[3] = {at[0] - q.wasA[0], at[1] - q.wasA[1], at[2] - q.wasA[2]};
    const float s = d[0] * q.wasU[0] + d[1] * q.wasU[1] + d[2] * q.wasU[2], x = d[0] * q.wasV[0] + d[1] * q.wasV[1] + d[2] * q.wasV[2],
                y = d[0] * q.wasW[0] + d[1] * q.wasW[1] + d[2] * q.wasW[2];
    for (int i = 0; i < 3; ++i)
        by[i] = q.a[i] + s * q.u[i] + x * q.v[i] + y * q.w[i] - at[i];
}

// The mesh a draw is of: by how many indices and the first of them. -1 none of a soldier's. (The table is in order of them. More than one may have the same numbers: every one, each its turn.)
inline int DrawOf(uint32_t count, uint32_t start) {
    int low = 0, high = kDrawCount;
    while (low < high) {
        const int m = (low + high) / 2;
        const Draw& d = kDraws[m];
        if (d.count < count || (d.count == count && d.start < start))
            low = m + 1;
        else
            high = m;
    }
    return low < kDrawCount && kDraws[low].count == count && kDraws[low].start == start ? low : -1;
}

}  // namespace menshape
