#pragma once
// The game's own physics shapes as triangles, and which of them are round a hand (nearfaces.h). Pure, header only: it only ever reads, through the reader it's given
// (camera::SafeRead in the game: src/shapenearrun.cpp; a made-up memory, or the running game's from outside: tools/shapeneartest.cpp). docs/research/shape-faces.md has
// how each was found; every layout below is of both builds of the game (the addresses of the vtables are the caller's).
//
// WHAT'S THERE comes from the lists the game's own ray cast walks: the client's world +0x844, three grids of balls (kGrids), each ball one physics entity's. They're gone through a few
// chunks a call, over and over; what's near a hand is kept (Thing) and looked at again on every call: its vtable, its parts' alive bits, its places.
// WHAT IT'S MADE OF: a tree of shapes (Walk) down to those with faces of their own (Mesh): each decoded once, in its own space, some clusters a call, at most kBytesMost of them.
// ROUND A HAND: Gather, the triangles nearer than asked, the nearest 512 where there are more. Kept while the hand is within what was gathered and nothing in there changed.
// WHAT ISN'T KNOWN there (Set_::unknown: how near something is that can't be read, or isn't yet): a hand with such a thing in its reach isn't given to these faces at all (Round: false), for the
// one rule on them would let it through; its rays have it.

#include <emmintrin.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

#include "nearfaces.h"

namespace shapenear {

// ---- the word: weapon.txt "shapenear 0/1/2 [seen] [log]", 1 without a line -------------------------------------------------------------------------------------------------------------------------
inline constexpr int kByDefault = 1;
struct Word {
    int way = kByDefault;
    bool log = false;
    bool seen = false;  // near a place a ray was let through because nothing is drawn there, a hand has its rays
};
inline bool Taken(const char* line, Word* to = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "shapenear", 9) != 0 || (line[9] != 0 && line[9] != ' ' && line[9] != '\t' && line[9] != '\r' && line[9] != '\n'))
        return false;
    if (to) {
        *to = Word{1, false, false};
        for (const char* c = line + 9; *c && *c != '\n'; ++c) {
            if (*c >= '0' && *c <= '2')
                to->way = *c - '0';
            if (std::strncmp(c, "log", 3) == 0)
                to->log = true;
            if (std::strncmp(c, "seen", 4) == 0)
                to->seen = true;
        }
    }
    return true;
}
inline Word ReadWord(const char* text) {
    Word w;
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        Taken(line, &w);
        line = end ? end + 1 : nullptr;
    }
    return w;
}

// ---- numbers ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
inline constexpr float kSpare = 0.10f;        // gathered so much further than asked, so a hand on its way needs no new gathering each picture
inline constexpr float kAhead = 2.2f;         // shapes decoded so far off (m), before a hand gets there
inline constexpr size_t kBytesMost = 8u << 20;  // of decoded triangles
inline constexpr double kWork = 45.0;         // us a call for what can wait: the lists, new things, decoding (a step of each on every call all the same)
inline constexpr int kChunksACall = 6, kMembersAtOnce = 2;
inline constexpr float kCutMoved = 0.03f;     // ... where there are more faces than there's room for: the nearest again once the hand is so far on (m)
inline constexpr int kHeld = 12;              // calls a thing is kept whose memory can't be read just now
inline constexpr float kMovedMost = 0.03f;    // faces of what moves are carried along so far before they're gathered anew (m)
inline constexpr float kNews = 0.05f;         // ... and what moved so far since is looked for in a hand's reach, whether it had faces there or not (under kSpare)
inline constexpr float kMoversAhead = 1.0f;   // what moves is looked at again on every call so far off (m)
inline constexpr float kHandItself = 0.15f;   // a hand that has these faces keeps them till something not known is so much nearer than asked (m) ...
inline constexpr int kUnknownFor = 12;        // ... for so many of its calls in a row (a new thing's read by then, as a rule)
inline constexpr unsigned kAgainAfter = 20;   // calls till what couldn't be read is tried again, twice as many each time
inline constexpr float kHole = 0.5f;          // half the size of a member of a group nothing of which could be read (m)
inline constexpr int kGridCells = 9, kChunksMost = 512, kBallsMost = 64, kPartsMost = 4096, kListMost = 4096;

enum Kind : uint8_t { kNoKind = 0, kTerrain = 1, kStatic = 2, kGroup = 3, kMoving = 4, kBreakable = 5 };  // (ground::What's numbers)

struct Where {  // addresses in the running game
    uint32_t world = 0;  // of the pointer to the client's world
    uint32_t terrain = 0, still = 0, group = 0, moving = 0, breakable = 0;  // vtables
    uint32_t others[8] = {};  // ... of what's in the lists and isn't solid to a hand, or not told as unknown (water, triggers, characters, bodies)
};

inline bool Fine(uint32_t p) {
    return p >= 0x10000 && p < 0xFFFF0000u && !(p & 3u);
}

// ---- places: three axes and a place, a row each (a point p is p[0] * row 0 + p[1] * row 1 + p[2] * row 2 + row 3) ------------------------------------------------------------------------
struct Place {
    float m[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
};
inline void Put(const Place& a, const float* p, float* out) {
    const float x = p[0], y = p[1], z = p[2];
    for (int i = 0; i < 3; ++i)
        out[i] = x * a.m[i] + y * a.m[3 + i] + z * a.m[6 + i] + a.m[9 + i];
}
inline Place Within(const Place& in, const Place& of) {  // `in`, a place of its own space, in the space `of` is a place in
    Place r;
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < 3; ++i)
            r.m[3 * k + i] = in.m[3 * k] * of.m[i] + in.m[3 * k + 1] * of.m[3 + i] + in.m[3 * k + 2] * of.m[6 + i] + (k == 3 ? of.m[9 + i] : 0.0f);
    return r;
}
inline bool Sane(const Place& a) {
    for (int i = 0; i < 12; ++i)
        if (!(std::fabs(a.m[i]) < 1e6f))
            return false;
    const float d = a.m[0] * (a.m[4] * a.m[8] - a.m[5] * a.m[7]) - a.m[1] * (a.m[3] * a.m[8] - a.m[5] * a.m[6]) + a.m[2] * (a.m[3] * a.m[7] - a.m[4] * a.m[6]);
    return std::fabs(d) > 1e-9f;
}
// The way back: q with Put(a, q) = p. And the least any length grows by (how far r of the world is at the most in its own space: r / Least).
inline void Back(const Place& a, const float* p, float* q) {
    const float* m = a.m;
    const float d[3] = {p[0] - m[9], p[1] - m[10], p[2] - m[11]};
    const float c0[3] = {m[4] * m[8] - m[5] * m[7], m[5] * m[6] - m[3] * m[8], m[3] * m[7] - m[4] * m[6]};
    const float c1[3] = {m[7] * m[2] - m[8] * m[1], m[8] * m[0] - m[6] * m[2], m[6] * m[1] - m[7] * m[0]};
    const float c2[3] = {m[1] * m[5] - m[2] * m[4], m[2] * m[3] - m[0] * m[5], m[0] * m[4] - m[1] * m[3]};
    const float det = m[0] * c0[0] + m[1] * c0[1] + m[2] * c0[2];
    q[0] = (d[0] * c0[0] + d[1] * c0[1] + d[2] * c0[2]) / det;
    q[1] = (d[0] * c1[0] + d[1] * c1[1] + d[2] * c1[2]) / det;
    q[2] = (d[0] * c2[0] + d[1] * c2[1] + d[2] * c2[2]) / det;
}
inline float Least(const Place& a) {
    float least = 1e9f;
    for (int k = 0; k < 3; ++k)
        least = std::min(least, a.m[3 * k] * a.m[3 * k] + a.m[3 * k + 1] * a.m[3 * k + 1] + a.m[3 * k + 2] * a.m[3 * k + 2]);
    return std::sqrt(least);
}
inline Place Turned(const float* q, const float* at, const float* scale = nullptr) {  // of a quaternion (x y z w)
    Place r;
    const float n = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3], s = n > 1e-12f ? 2.0f / n : 0.0f;
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float m[9] = {1 - s * (y * y + z * z), s * (x * y + w * z), s * (x * z - w * y), s * (x * y - w * z), 1 - s * (x * x + z * z),
                        s * (y * z + w * x),     s * (x * z + w * y), s * (y * z - w * x), 1 - s * (x * x + y * y)};
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < 3; ++i)
            r.m[3 * k + i] = m[3 * k + i] * (scale ? scale[k] : 1.0f);
    for (int i = 0; i < 3; ++i)
        r.m[9 + i] = at[i];
    return r;
}
struct Box {
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    void Take(const float* p) {
        for (int i = 0; i < 3; ++i)
            lo[i] = std::min(lo[i], p[i]), hi[i] = std::max(hi[i], p[i]);
    }
    void Take(const Box& b) { Take(b.lo), Take(b.hi); }
    bool Any() const { return lo[0] <= hi[0]; }
    float Off2(const float* p) const {  // how far p is from it, squared
        float d2 = 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float d = p[i] < lo[i] ? lo[i] - p[i] : p[i] > hi[i] ? p[i] - hi[i] : 0.0f;
            d2 += d * d;
        }
        return d2;
    }
};
inline Box Put(const Place& a, const Box& b) {
    Box r;
    for (int c = 0; c < 8; ++c) {
        const float p[3] = {c & 1 ? b.hi[0] : b.lo[0], c & 2 ? b.hi[1] : b.lo[1], c & 4 ? b.hi[2] : b.lo[2]};
        float q[3];
        Put(a, p, q);
        r.Take(q);
    }
    return r;
}

// ---- a shape's own triangles ----------------------------------------------------------------------------------------------------------------------------------------------------------
enum Behind : uint8_t { kNotAsked, kSolid, kSheet };  // whether there's a body behind a triangle, or nothing (it stops from both sides, as each does for the game's rays)
struct Tri {
    float p[3][3];
    int16_t material = -1;  // the place in its data's list of materials; -1: none of its own
    uint8_t behind = kNotAsked;
    uint8_t off = 0;
};
struct Cluster {
    Box box;
    bool known = false;  // its box is
    bool have = false;   // its triangles are
    unsigned used = 0;
    std::vector<Tri> tri;
};
// The kinds of shapes (their word at +0xC).
enum Type : uint32_t { kSphere = 1, kCylinder = 2, kTriangle = 3, kBox = 4, kCapsule = 5, kHull = 6, kList = 9, kMopp = 10, kMoved = 11, kTurned = 12, kHeights = 13, kExtended = 14, kPacked = 16, kOwn = 1000 };  // (kOwn: the mod's, Finder::Props)
struct Mesh {
    uint32_t at = 0;       // the shape
    uint32_t sign[48] = {};  // its words as they were (without the one that counts who has it)
    uint32_t type = 0;
    Box box;               // of all of it, in its own space
    bool broken = false;   // can't be read
    bool solid = false;    // closed by what it is (a box, a hull)
    std::vector<Cluster> cluster;
    int next = 0;          // the first cluster never read yet
    int things = 0;        // pieces that have it
    int tries = 0;
    unsigned wait = 0;     // the call it may be tried again on
    bool orphan = false;   // its address is another's now: it goes with the last piece that has it
    size_t bytes = 0;
};
inline constexpr int kBigACluster = 96;

template <class Read>
struct Decoder {
    Read read;
    explicit Decoder(Read r) : read(r) {}
    int (*make)(int kind, int cluster, std::vector<Tri>& out, Box& all) = nullptr;  // the mod's own shapes: Finder::Props
    std::vector<uint16_t> v, ix, st;
    std::vector<float> at;

    bool U32(uint32_t a, uint32_t& out) { return Fine(a) && read(a, &out, 4u); }
    bool Words(uint32_t shape, uint32_t (&w)[48]) {
        // (A box is the last of its page now and then: what isn't there stays 0.)
        std::memset(w, 0, sizeof(w));
        if (!Fine(shape))
            return false;
        bool ok = read(shape, w, sizeof(w));
        if (!ok) {
            int i = 0;
            while (i < 48 && read(shape + 4u * i, w + i, 16u))
                i += 4;
            ok = i >= 12 && w[3] != kPacked && w[3] != kExtended;
        }
        w[1] = 0;  // (who has it: it changes)
        return ok;
    }
    static float F(uint32_t w) {
        float f;
        std::memcpy(&f, &w, 4);
        return f;
    }
    static void Add(Cluster& c, const float* a, const float* b, const float* d, int material, uint8_t behind) {
        Tri t;
        std::memcpy(t.p[0], a, 12), std::memcpy(t.p[1], b, 12), std::memcpy(t.p[2], d, 12);
        t.material = static_cast<int16_t>(material), t.behind = behind;
        c.tri.push_back(t);
        c.box.Take(a), c.box.Take(b), c.box.Take(d);
    }

    // What a shape is, without its triangles: its box and how many clusters. False: no shape with faces, or not one this knows.
    bool Begin(Mesh& m, uint32_t shape, const uint32_t (&w)[48]) {
        m = Mesh{};
        m.at = shape, m.type = w[3];
        std::memcpy(m.sign, w, sizeof(w));
        if (m.type == kPacked) {
            const uint32_t big = w[0x70 / 4], chunks = w[0x7C / 4];
            m.cluster.resize(0);
            if (big > 200000 || chunks > 20000 || !(F(w[0x90 / 4]) > 0.0f) || w[0x88 / 4] || (big && !Fine(w[0x6C / 4])) || (chunks && !Fine(w[0x78 / 4])) || !(big + chunks)) {
                m.broken = true;
                return false;
            }
            for (int i = 0; i < 3; ++i)
                m.box.lo[i] = F(w[0xA0 / 4 + i]), m.box.hi[i] = F(w[0xB0 / 4 + i]);
            m.cluster.resize(chunks + (big + kBigACluster - 1) / kBigACluster);
            return true;
        }
        m.cluster.resize(1);
        Cluster& c = m.cluster[0];
        m.solid = true;
        if (m.type == kHull) {  // (its corners later, as a packed mesh's: a rock's has 140 and 150 planes)
            for (int i = 0; i < 3; ++i)
                m.box.lo[i] = F(w[12 + i]) - F(w[8 + i]) - 0.01f, m.box.hi[i] = F(w[12 + i]) + F(w[8 + i]) + 0.01f;
            m.broken = !(std::fabs(m.box.lo[0]) < 1e5f && std::fabs(m.box.lo[1]) < 1e5f && std::fabs(m.box.lo[2]) < 1e5f && m.box.lo[0] < m.box.hi[0]);
            return !m.broken;
        }
        bool ok = false;
        switch (m.type) {
        case kBox: ok = MakeBox(c, F(w[4]), w); break;
        case kSphere: ok = Round_(c, nullptr, nullptr, F(w[4]), 0.0f, 0); break;
        case kCylinder: ok = Round_(c, w + 8, w + 12, F(w[5]) + F(w[4]), F(w[4]), 1); break;
        case kCapsule: ok = Round_(c, w + 8, w + 12, F(w[4]), 0.0f, 2); break;
        default: break;
        }
        c.have = c.known = ok;
        m.next = 1;
        m.box = c.box;
        m.broken = !ok;
        m.bytes = c.tri.capacity() * sizeof(Tri);
        return ok;
    }
    static bool MakeBox(Cluster& c, float r, const uint32_t (&w)[48]) {
        const float h[3] = {F(w[8]) + r, F(w[9]) + r, F(w[10]) + r};  // (its ray cast's box: half and radius)
        if (!(h[0] > 0.0f && h[1] > 0.0f && h[2] > 0.0f && h[0] < 1e4f && h[1] < 1e4f && h[2] < 1e4f))
            return false;
        for (int a = 0; a < 3; ++a)
            for (int s = -1; s <= 1; s += 2) {
                const int b = (a + 1) % 3, d = (a + 2) % 3;
                float p[4][3];
                for (int k = 0; k < 4; ++k) {
                    p[k][a] = s * h[a];
                    p[k][b] = (k == 1 || k == 2 ? h[b] : -h[b]) * s;
                    p[k][d] = k >= 2 ? h[d] : -h[d];
                }
                Add(c, p[0], p[1], p[2], -1, kSolid), Add(c, p[0], p[2], p[3], -1, kSolid);
            }
        return true;
    }
    bool MakeHull(Cluster& c, const uint32_t (&w)[48]) {
        const uint32_t n = w[0x4C / 4], planes = w[0x54 / 4];
        if (n < 4 || n > 1024 || planes < 4 || planes > 1024 || !Fine(w[0x40 / 4]) || !Fine(w[0x50 / 4]))
            return false;
        std::vector<float> f((n + 3) / 4 * 12), pl(planes * 4), x_(n), y_(n), z_(n), over(n);
        if (!read(w[0x40 / 4], f.data(), f.size() * 4) || !read(w[0x50 / 4], pl.data(), pl.size() * 4))
            return false;
        for (uint32_t i = 0; i < n; ++i)
            x_[i] = f[i / 4 * 12 + i % 4], y_[i] = f[i / 4 * 12 + 4 + i % 4], z_[i] = f[i / 4 * 12 + 8 + i % 4];
        for (uint32_t k = 0; k < planes; ++k) {
            const float* q = &pl[k * 4];
            const float l = std::sqrt(nearfaces::Dot(q, q));
            if (!(std::fabs(l - 1.0f) < 0.02f))
                return false;
            float most = -1e9f;
            for (uint32_t i = 0; i < n; ++i) {
                over[i] = q[0] * x_[i] + q[1] * y_[i] + q[2] * z_[i] + q[3];
                most = over[i] > most ? over[i] : most;
            }
            // Its corners round it; each put onto the plane itself (a hull with a radius has its planes that much further out).
            float on[64][3], mid[3] = {}, angle[64];
            int many = 0;
            for (uint32_t i = 0; i < n && many < 64; ++i) {
                const float d = over[i];
                if (d < most - 0.002f)
                    continue;
                const float p[3] = {x_[i], y_[i], z_[i]};
                bool twice = false;
                for (int j = 0; j < many && !twice; ++j)
                    twice = std::fabs(on[j][0] - p[0]) + std::fabs(on[j][1] - p[1]) + std::fabs(on[j][2] - p[2]) < 1e-5f;
                if (twice)
                    continue;
                for (int a = 0; a < 3; ++a)
                    on[many][a] = p[a] - q[a] * d, mid[a] += on[many][a];
                ++many;
            }
            if (many < 3)
                continue;
            for (float& a : mid)
                a /= static_cast<float>(many);
            float x[3] = {on[0][0] - mid[0], on[0][1] - mid[1], on[0][2] - mid[2]};
            const float y[3] = {q[1] * x[2] - q[2] * x[1], q[2] * x[0] - q[0] * x[2], q[0] * x[1] - q[1] * x[0]};
            int order[64];
            for (int i = 0; i < many; ++i) {
                const float d[3] = {on[i][0] - mid[0], on[i][1] - mid[1], on[i][2] - mid[2]};
                const float u = nearfaces::Dot(d, x), v2 = nearfaces::Dot(d, y), all = std::fabs(u) + std::fabs(v2);
                angle[i] = all > 0.0f ? (v2 >= 0.0f ? 1.0f - u / all : 3.0f + u / all) : 0.0f, order[i] = i;  // (rising with the angle, as good as it to put them in order)
            }
            std::sort(order, order + many, [&](int a, int b) { return angle[a] < angle[b]; });
            for (int i = 1; i + 1 < many; ++i)
                Add(c, on[order[0]], on[order[i]], on[order[i + 1]], -1, kSolid);
        }
        return !c.tri.empty();
    }
    // A ball, a cylinder (its ends `out` further) or a capsule, as faces: 24 sides (one of 10 cm: 0.9 mm within the round one, so half of it is put outside), a ball 16.
    static bool Round_(Cluster& c, const uint32_t* a, const uint32_t* b, float r, float out, int way) {
        constexpr int kRings = 4;
        const int kSides = way == 1 ? 24 : 16;
        if (!(r > 0.0f && r < 1e4f))
            return false;
        float p0[3] = {}, p1[3] = {}, ax[3] = {0, 1, 0};
        if (a && b) {
            for (int i = 0; i < 3; ++i)
                p0[i] = F(a[i]), p1[i] = F(b[i]), ax[i] = p1[i] - p0[i];
            const float l = std::sqrt(nearfaces::Dot(ax, ax));
            if (!(l > 1e-6f && l < 1e5f))
                return false;
            for (int i = 0; i < 3; ++i)
                ax[i] /= l, p0[i] -= ax[i] * out, p1[i] += ax[i] * out;
        }
        const int k = std::fabs(ax[0]) < 0.6f ? 0 : 1;
        float x[3] = {}, y[3];
        x[k] = 1.0f;
        const float d = ax[k];
        for (int i = 0; i < 3; ++i)
            x[i] -= ax[i] * d;
        const float l = std::sqrt(nearfaces::Dot(x, x));
        for (float& f : x)
            f /= l;
        y[0] = ax[1] * x[2] - ax[2] * x[1], y[1] = ax[2] * x[0] - ax[0] * x[2], y[2] = ax[0] * x[1] - ax[1] * x[0];
        const float wide = r * (way == 1 ? 1.0043f : 1.0097f);
        std::vector<std::pair<float, float>> line;  // along the axis past p0 (or p1), how wide
        std::vector<bool> end;
        if (way == 1) {
            line = {{0.0f, 0.0f}, {0.0f, wide}, {0.0f, wide}, {0.0f, 0.0f}};
            end = {false, false, true, true};
        } else {
            for (int e = 0; e < 2; ++e)
                for (int i = 0; i <= kRings; ++i) {
                    const float t = 1.5707963f * (static_cast<float>(i) / kRings - (e ? 0.0f : 1.0f));
                    if (!e || way == 2 || i)
                        line.push_back({std::sin(t) * r, i == (e ? kRings : 0) ? 0.0f : std::cos(t) * wide}), end.push_back(e != 0);
                }
        }
        const auto put = [&](size_t j, int s, float* p) {
            const float t = 6.2831853f * static_cast<float>(s % kSides) / kSides, u = std::cos(t) * line[j].second, w = std::sin(t) * line[j].second;
            for (int i = 0; i < 3; ++i)
                p[i] = (end[j] ? p1[i] : p0[i]) + ax[i] * line[j].first + x[i] * u + y[i] * w;
        };
        for (size_t j = 0; j + 1 < line.size(); ++j)
            for (int s = 0; s < kSides; ++s) {
                float q[4][3];
                put(j, s, q[0]), put(j, s + 1, q[1]), put(j + 1, s + 1, q[2]), put(j + 1, s, q[3]);
                if (line[j].second > 0.0f)
                    Add(c, q[0], q[1], line[j + 1].second > 0.0f ? q[2] : q[3], -1, kSolid);
                if (line[j + 1].second > 0.0f)
                    Add(c, q[0], q[2], q[3], -1, kSolid);
            }
        return true;
    }

    // One cluster of a packed mesh. False: it can't be read (now).
    bool Cluster_(Mesh& m, int i) {
        Cluster& c = m.cluster[i];
        if (c.have)
            return true;
        m.bytes -= c.tri.capacity() * sizeof(Tri);
        c.tri.clear();
        c.box = Box{};
        const uint32_t* w = m.sign;
        const uint32_t chunks = w[0x7C / 4];
        if (m.type == kOwn) {
            make(static_cast<int>(m.at), i, c.tri, m.box);
            for (const Tri& t : c.tri)
                for (const float(&p)[3] : t.p)
                    c.box.Take(p);
        }
        const bool ok = m.type == kOwn ? true : m.type == kHull ? MakeHull(c, m.sign) : static_cast<uint32_t>(i) < chunks ? Chunk(m, c, static_cast<uint32_t>(i)) : Big(m, c, (static_cast<uint32_t>(i) - chunks) * kBigACluster);
        if (ok)
            c.have = c.known = true;
        else
            c.tri.clear();
        m.bytes += c.tri.capacity() * sizeof(Tri);
        return ok;
    }
    bool Moved(const Mesh& m, uint32_t which, Place& out) {
        float t[12];
        if (which >= m.sign[0x58 / 4] || !Fine(m.sign[0x54 / 4]) || !read(m.sign[0x54 / 4] + 48u * which, t, sizeof(t)))
            return false;
        out = Turned(t + 4, t, t + 8);
        return Sane(out);
    }
    bool Big(const Mesh& m, Cluster& c, uint32_t first) {
        const uint32_t* w = m.sign;
        const uint32_t n = std::min<uint32_t>(kBigACluster, w[0x70 / 4] - first), corners = w[0x64 / 4];
        uint32_t b[kBigACluster * 5];
        if (!read(w[0x6C / 4] + 20u * first, b, 20u * n) || !Fine(w[0x60 / 4]))
            return false;
        c.tri.reserve(n);
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t* t = b + 5 * i;
            const uint32_t k[3] = {t[0] & 0xFFFF, t[0] >> 16, t[1] & 0xFFFF};
            float p[3][4];
            for (int j = 0; j < 3; ++j)
                if ((corners && k[j] >= corners) || !read(w[0x60 / 4] + 16u * k[j], p[j], 16u))
                    return false;
            Place a;
            if ((t[4] >> 16) != 0xFFFF) {
                if (!Moved(m, t[4] >> 16, a))
                    return false;
                for (float(&q)[4] : p)
                    Put(a, q, q);
            }
            Add(c, p[0], p[1], p[2], static_cast<int>(t[3] < 0x7FFF ? t[3] : 0xFFFF), kNotAsked);
        }
        return true;
    }
    bool Chunk(const Mesh& m, Cluster& c, uint32_t i) {
        const uint32_t* w = m.sign;
        const uint32_t base = w[0x78 / 4], chunks = w[0x7C / 4];
        uint32_t own[20], of[20];
        if (!read(base + 80u * i, own, sizeof(own)))
            return false;
        std::memcpy(of, own, sizeof(of));
        if ((own[18] & 0xFFFF) != 0xFFFF && ((own[18] & 0xFFFF) >= chunks || !read(base + 80u * (own[18] & 0xFFFF), of, sizeof(of))))
            return false;
        const uint32_t nv = of[5], ni = of[8], ns = of[11];
        if (nv < 9 || nv > 8192 || ni < 3 || ni > 65535 || ns > ni || !Fine(of[4] & ~3u) || !Fine(of[7] & ~3u) || (ns && !Fine(of[10] & ~3u)))
            return false;
        v.resize(nv), ix.resize(ni), st.resize(ns);
        if (!read(of[4], v.data(), nv * 2u) || !read(of[7], ix.data(), ni * 2u) || (ns && !read(of[10], st.data(), ns * 2u)))
            return false;
        const float step = F(w[0x90 / 4]), from[3] = {F(of[0]), F(of[1]), F(of[2])};
        const uint32_t corners = nv / 3;
        at.resize(corners * 3);
        for (uint32_t k = 0; k < corners * 3; ++k)
            at[k] = from[k % 3] + static_cast<float>(v[k]) * step;
        if ((own[18] >> 16) != 0xFFFF) {
            Place a;
            if (!Moved(m, own[18] >> 16, a))
                return false;
            for (uint32_t k = 0; k < corners; ++k)
                Put(a, &at[3 * k], &at[3 * k]);
        }
        // Its materials: one for all of it, or a table's (by the triangle's first index), as the game looks them up (0152E120).
        const uint32_t way = (w[0x2C / 4] >> 8) & 0xFF;
        const auto material = [&](uint32_t index) -> int {
            if (way == 1)
                return of[17] < 0x7FFF ? static_cast<int>(of[17]) : -1;
            const uint32_t k = of[17] + index;
            uint32_t got = 0xFFFFFFFFu;
            if (way == 2 && !(Fine(w[0x30 / 4]) && read(w[0x30 / 4] + 4u * k, &got, 4u)))
                return -1;
            uint16_t two = 0;
            uint8_t one = 0;
            if (way == 3 && w[0x3C / 4] > 0x10000 && read(w[0x3C / 4] + 2u * k, &two, 2u))
                got = two;
            if (way == 4 && w[0x48 / 4] > 0x10000 && read(w[0x48 / 4] + k, &one, 1u))
                got = one;
            return got < 0x7FFF ? static_cast<int>(got) : -1;
        };
        const auto add = [&](uint32_t k, bool odd) {
            const uint32_t a = ix[k + (odd ? 2 : 0)], b = ix[k + 1], d = ix[k + (odd ? 0 : 2)];
            if (a >= corners || b >= corners || d >= corners)
                return false;
            if (a != b && b != d && a != d)
                Add(c, &at[3 * a], &at[3 * b], &at[3 * d], material(k), kNotAsked);
            return true;
        };
        c.tri.reserve(ni / 2);
        uint32_t k = 0;
        for (uint32_t s = 0; s < ns; ++s) {
            if (st[s] < 3 || k + st[s] > ni)
                return false;
            for (uint32_t j = 0; j + 2 < st[s]; ++j)
                if (!add(k + j, (j & 1) != 0))
                    return false;
            k += st[s];
        }
        for (; k + 2 < ni; k += 3)
            if (!add(k, false))
                return false;
        return true;
    }
};

// ---- the tree down to them --------------------------------------------------------------------------------------------------------------------------------------------------------------
struct Unread {        // the first of each kind that couldn't be read
    uint32_t type = 0, vtable = 0, entity = 0;
    uint32_t times = 0;
    int part = -1;
    bool said = false;
    uint8_t kind = 0;
};

template <class Read>
class Finder {
public:
    // Reader: bool(uint32_t, void*, size_t) as camera::SafeRead; its double Us() const the time in microseconds.
    struct Piece {
        int mesh = -1;
        Place at;             // in its frame
        int frame = 0;
        int bit = -1, bitTo = -1;  // there while any of these parts is (-1: always)
        int part = 0;         // its number (what a hit's part is)
        int list = -1;        // its triangles' materials (lists_)
        int own = -1;         // ... and where they have none
        bool unseen = false;
        bool alive = true, mirrored = false;
        bool hole = false;    // no faces: something is here (its box) that couldn't be read
        Place world;          // in the world, as it is now
        Box box;              // ... and round it
        float speed[3] = {}, turn[3] = {}, about[3] = {};
    };
    struct Thing {
        uint32_t at = 0, vtable = 0;
        uint8_t kind = 0;
        bool given = false;                 // the mod's own (Props), not in the game's lists
        float ball[4] = {};
        uint32_t seen = 0, slot = 0;
        int missed = 0, lost = 0;
        bool built = false;
        uint32_t keep[12] = {};             // the words that say what it's made of, as they were when it was built
        uint32_t bits[kPartsMost / 32] = {};
        int parts = 0;
        uint32_t frames = 0;                // where its places are
        int nframes = 0;
        bool quats = false;                 // ... 32 bytes each, not 64
        std::vector<float> raw;             // ... as they were read last
        std::vector<Piece> piece;
        uint32_t body = 0;
        uint64_t id = 0;                    // (a given one's)
        // being built: a group's members, or a thing's parts, a few at a time
        bool begun = false;
        std::vector<uint32_t> shapes;
        std::vector<uint8_t> index;
        uint32_t subs = 0, shape = 0, table = 0, data = 0;
        int nsubs = 0, nextSub = 0, ntable = 0, shift = 16;
        std::unordered_map<uint64_t, std::pair<int, int>> member;  // its first part and its detail shape: the pieces it has
        bool unread = false;                // something of it couldn't be
        bool blind = false;                 // ... and where that is isn't known: anywhere in its ball
        bool failed = false;                // ... its memory not there: again later
        unsigned holes = 0;                 // how often
        // built anew beside what it has, which stays till the new one is whole: a shape of its own is gone, or another's
        bool redo = false;
        std::unique_ptr<Thing> again;
        unsigned next = 0, tried = 0;       // the call that may begin on; the last it couldn't be begun on
        int redone = 0;
        float went[2] = {};                 // how far it moved since each hand's faces were gathered
        double moved = -1e18;               // when a place of it last changed
        std::vector<Place> before;          // ... its places a while ago, and when
        double beforeAt = 0.0;
        // the terrain
        uint32_t heights = 0;
        float ground[8] = {};               // scale xyz, offset xz, place xyz
        int samples[2] = {};
    };
    // What was gathered round a place, and whose each face is.
    struct Set_ {
        float gathered[3] = {}, wide = 0.0f, ground = 0.0f, reach = 0.0f;  // in the world: its middle; all of it out to here; the terrain's heights
        bool whole = false, cut = false;                        // cut: there were more than there's room for within reach
        float unknown = 1e9f;                                   // how far off the nearest thing is that isn't known (not read, or not yet)
        std::vector<Thing*> who;       // for each face: whose (null: stands in the world)
        std::vector<int> piece;
        std::vector<Tri> own;
        std::vector<std::pair<int, int>> where;  // its cluster and place in it, for what's asked of it later
        bool moving = false;
        uint32_t groundSum = 0;
        int things = 0;
    };
    struct Side : Set_ {
        bool have = false, dirty = true;
        float middle[3] = {}, radius = 0.0f;  // in the world: asked last
        bool fresh = false;                   // something was decoded since
        bool asked = false;
        int since = 0;
        unsigned serial = 0;
        float went = 0.0f;
        int asking = 0;                       // the next face to be asked what's behind it
        bool answered = false;
        bool on = false;                      // the hand has these faces (Round says true)
        int blind = 0;                        // calls in a row with something not known near it
        const char* why = "nothing looked through yet";  // ... it hasn't
        // The next, gathered on one call before the hand is out of what it has, joined and given on the next: half the time each.
        bool ready = false;
        Set_ next;
        std::unique_ptr<nearfaces::Near> face;
    };
    struct Told {
        int things = 0, pieces = 0, meshes = 0, clusters = 0, waiting = 0;
        size_t bytes = 0;
        unsigned rounds = 0, gathers = 0, moves = 0, gone = 0, passes = 0;
        double us = 0.0, most = 0.0;
        double part[6] = {};  // the longest of each: the things looked at again, the lists, building, the queue, a shape's cluster, gathering
    };

    Finder(Read read, const Where& where) : d_(read), where_(where) {}

    void Forget() {
        things_.clear();
        byAt_.clear();
        given_.clear();
        meshes_.clear();
        byShape_.clear();
        lists_.clear();
        listAt_.clear();
        queue_.clear();
        found_.clear();
        free_.clear(), bytes_ = 0;  // (places in the meshes there were, and what those took)
        fresh_ = false;
        pass_ = 0, li_ = 0, cell_ = 0, chunk_ = 0, chunks_ = -1, world_ = lists__ = 0;
        for (Side& s : side_) {
            s.have = s.ready = s.on = false, s.dirty = true, s.who.clear(), s.piece.clear(), s.own.clear(), s.where.clear();
            s.why = "nothing looked through yet";
        }
        for (int i = 0; i < 2; ++i)
            passing_[i] = looked_[i] = Box{};
    }
    const Told& Tell() {
        told_.things = static_cast<int>(things_.size()), told_.meshes = static_cast<int>(byShape_.size()), told_.waiting = static_cast<int>(queue_.size());
        told_.pieces = 0;
        for (const auto& t : things_)
            told_.pieces += static_cast<int>(t->piece.size());
        told_.bytes = bytes_;
        return told_;
    }
    void Rest() {
        told_.most = 0.0;
        for (double& p : told_.part)
            p = 0.0;
    }
    std::vector<Unread>& Unreads() { return unread_; }
    std::vector<Unread>& Strangers() { return strangers_; }  // what's in the lists by a vtable not known here
    const Side& At(int side) const { return side_[side & 1]; }
    const std::vector<std::unique_ptr<Thing>>& Things() const { return things_; }
    const Mesh& MeshAt(int i) const { return meshes_[i]; }
    bool Ready() const { return pass_ > 0; }
    // Whose name says it's never drawn: asked once for each piece as it's built. bool(entity, kind, part). ready, bool(entity, kind): a group's names read a few a time before that, false till
    // they're all known.
    void NameBy(bool (*f)(uint32_t, uint8_t, int), bool (*ready)(uint32_t, uint8_t) = nullptr) {
        unseen_ = f, named_ = ready;
    }

    // What the game's physics doesn't know and the mod has a shape for (solidprops.h, shapeprops.h): all there are near now, each time. id: one number for each; kind: its shape, as `make`
    // (Decoder's) has them.
    struct Given {
        uint64_t id = 0;
        int kind = 0;
        Place at;
    };
    void Props(const Given* g, int n, int (*make)(int, int, std::vector<Tri>&, Box&)) {
        d_.make = make;
        ++givenTurn_;
        for (int i = 0; i < n; ++i) {
            const auto f = given_.find(g[i].id);
            Thing* t = f == given_.end() ? nullptr : f->second;
            if (t && (t->parts != g[i].kind || std::memcmp(&t->piece[0].at, &g[i].at, sizeof(Place)))) {
                Dirty(t);
                t->slot = 0;  // (another in its place, or it's elsewhere: built anew)
            }
            if (t && t->slot) {
                t->slot = givenTurn_;
                continue;
            }
            if (t)
                for (size_t k = things_.size(); k-- > 0;)
                    if (things_[k].get() == t) {
                        Gone(k);
                        break;
                    }
            Piece p;
            p.mesh = MeshGiven(g[i].kind);
            p.at = p.world = g[i].at;
            p.mirrored = Mirror(p.world);
            p.box = Sane(p.world) ? Put(p.world, meshes_[p.mesh].box) : Box{};
            if (!p.box.Any())
                continue;
            float ball[4];
            for (int a = 0; a < 3; ++a)
                ball[a] = (p.box.lo[a] + p.box.hi[a]) * 0.5f;
            ball[3] = std::sqrt(p.box.Off2(ball) + (p.box.hi[0] - ball[0]) * (p.box.hi[0] - ball[0]) + (p.box.hi[1] - ball[1]) * (p.box.hi[1] - ball[1]) + (p.box.hi[2] - ball[2]) * (p.box.hi[2] - ball[2]));
            if (Reach(ball) > kAhead)
                continue;
            auto own = std::make_unique<Thing>();
            own->at = static_cast<uint32_t>(g[i].id ^ g[i].id >> 32) | 1u, own->kind = kStatic, own->given = own->built = true, own->slot = givenTurn_, own->parts = g[i].kind;
            std::memcpy(own->ball, ball, sizeof(ball));
            own->piece.push_back(p);
            ++meshes_[p.mesh].things;
            given_[g[i].id] = own.get();
            own->id = g[i].id;
            Dirty(own.get());
            things_.push_back(std::move(own));
            fresh_ = true;
        }
        for (size_t k = things_.size(); k-- > 0;)
            if (things_[k]->given && things_[k]->slot != givenTurn_)
                Gone(k);
    }

    // For the proof (weapon.txt "shapenear 2") and the tests: the face nearest to a place of the world, and the first a line goes through, of all that's decoded, from either side.
    struct Hit {
        float off = 1e9f;            // how far the face is from the place (m); of a line: where on it, 0 to 1
        uint32_t entity = 0, type = 0;
        uint8_t kind = 0;
        int part = -1, material = -1;
        bool given = false, moving = false;
        bool whole = true;           // nothing there that's not decoded yet
    };
    Hit Nearest(const float* x, float most) {
        Hit h;
        h.off = most;
        Box b;
        b.Take(x);
        Meet(b, most, h, [&](const float (&p)[3][3], float& at) { return at = Off(p, x), true; });
        return h;
    }
    Hit Line(const float* from, const float* to) {
        Hit h;
        h.off = 1.0f;
        Box b;
        b.Take(from), b.Take(to);
        Meet(b, 0.002f, h, [&](const float (&p)[3][3], float& at) {
            nearfaces::Face f;
            std::memcpy(f.p, p, sizeof(p));
            f.sheet = true;
            return nearfaces::WayOut(f) && nearfaces::Through(f, from, to, &at);
        });
        return h;
    }

    // The faces round a hand (shapenearrun.h's Round). ms: the time, for the asker. False: not everything there is known (Side::why); what is, is in `s` all the same.
    bool Round(int side, const int origin[3], const float middle[3], float radius, nearfaces::Near& s, unsigned long long ms) {
        const double began = d_.read.Us();
        ++call_, ++told_.rounds;
        Side& me = side_[side & 1];
        for (int i = 0; i < 3; ++i)
            me.middle[i] = middle[i] + static_cast<float>(origin[i]);
        me.radius = radius, me.asked = true, ++me.since;
        bool ok = World();
        passing_[side & 1].Take(me.middle);
        if (ok) {
            LookAgain();
            Part(0, began);
            Work(began);
            ok = pass_ > 0;
        }
        if (ok) {
            float d2 = 0.0f;
            for (int i = 0; i < 3; ++i)
                d2 += (s.middle[i] - middle[i]) * (s.middle[i] - middle[i]);
            const bool same = me.have && s.have && s.serial == me.serial && s.origin[0] == origin[0] && s.origin[1] == origin[1] && s.origin[2] == origin[2];
            GroundAgain(me);
            mark_ = d_.read.Us();
            const bool within = me.cut ? std::sqrt(d2) < kCutMoved && radius <= me.reach + 0.01f : std::sqrt(d2) + radius <= me.wide;
            if (!me.face)
                me.face = std::make_unique<nearfaces::Near>();
            const bool good = me.ready && !me.dirty && me.face->origin[0] == origin[0] && me.face->origin[1] == origin[1] && me.face->origin[2] == origin[2] && Within_(me, me.next);
            me.ready = false;
            if (!same || !within || me.dirty || me.went > kMovedMost) {
                if (!good)
                    Gather(me, me.next, origin, *me.face);
                Give(me, s), Part(5, mark_);
            } else if (good) {
                Give(me, s), Part(5, mark_);
            } else {
                if (me.moving)
                    Carry(me, s);
                else if (std::sqrt(d2) + radius > me.wide - 0.4f * kSpare && !me.cut)
                    Gather(me, me.next, origin, *me.face), me.ready = true, Part(5, mark_);
            }
            Ask(me, s, began);
            s.at = ms;
            s.have = true;
            ok = Sure(me);
        } else {
            s.have = me.on = false;
        }
        const double us = d_.read.Us() - began;
        told_.us += us, told_.most = std::max(told_.most, us);
        return ok;
    }
    // Whether the hand can be given to its faces: the lists were gone through from the first to the last while a hand was near enough to here, and nothing not known is within what was asked;
    // once it has them, not till something not known has been at the hand itself for a while.
    bool Sure(Side& me) {
        const float off = me.unknown - std::sqrt(Apart(me.middle, me.gathered));
        if (!Covered(me.middle, me.radius))
            me.on = false, me.why = "not all of the game's lists looked through from here yet";
        else if (off >= me.radius)
            me.on = true, me.blind = 0;
        else if (off >= me.radius - kHandItself)
            me.blind = 0;
        else if (++me.blind >= kUnknownFor)
            me.on = false;
        if (!me.on && off < me.radius)
            me.why = "something near it can't be read, or isn't yet";
        return me.on;
    }
    bool Covered(const float* x, float radius) const {
        for (const Box& b : looked_) {
            if (!b.Any())
                continue;
            float d2 = 0.0f;
            for (int i = 0; i < 3; ++i) {
                const float d = std::max(std::fabs(x[i] - b.lo[i]), std::fabs(x[i] - b.hi[i]));
                d2 += d * d;
            }
            if (std::sqrt(d2) + radius <= kAhead)
                return true;
        }
        return false;
    }

private:
    // ---- the lists ----------------------------------------------------------------------------------------------------------------------------------------------------------------
    static constexpr uint32_t kLists = 0x844, kGrids[3] = {0x45CD0, 0x4B820, 0x51370}, kCells = 0x5B44, kCell = 0x120, kCellSize = 0xA04, kCellCount = 0x800, kCellMany = 0x804, kEntries = 0x400;

    bool World() {
        uint32_t world = 0, lists = 0;
        if (!d_.read(where_.world, &world, 4u))
            return world_ != 0;  // (not to be read just now: as it was)
        if (!world || !d_.U32(world + kLists, lists) || !Fine(lists)) {
            if (world_)
                Forget();
            return false;
        }
        if (world != world_ || lists != lists__) {
            Forget();
            world_ = world, lists__ = lists;
        }
        return true;
    }
    static float Apart(const float* a, const float* b) {  // squared
        return (a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]);
    }
    float Reach(const float* ball) const {  // how far the ball is from the nearest hand's sphere (m), under 0 within
        float least = 1e9f;
        for (const Side& s : side_)
            if (s.asked) {
                const float v[3] = {ball[0] - s.middle[0], ball[1] - s.middle[1], ball[2] - s.middle[2]};
                least = std::min(least, std::sqrt(nearfaces::Dot(v, v)) - std::fabs(ball[3]) - s.radius);
            }
        return least;
    }
    uint8_t KindOf(uint32_t vtable) const {
        return vtable == where_.still ? kStatic : vtable == where_.group ? kGroup : vtable == where_.moving ? kMoving : vtable == where_.breakable ? kBreakable : vtable == where_.terrain ? kTerrain : 0;
    }
    // One chunk of the lists further. False: all of them gone through.
    bool ListOn() {
        for (;;) {
            if (li_ >= 3)
                return false;
            if (chunks_ < 0) {
                uint32_t cells = 0;
                if (!d_.U32(lists__ + kGrids[li_] + kCells, cells) || cell_ >= static_cast<int>(std::min<uint32_t>(cells, kGridCells))) {
                    ++li_, cell_ = 0;
                    continue;
                }
                const uint32_t at = lists__ + kGrids[li_] + kCell + kCellSize * static_cast<uint32_t>(cell_);
                uint32_t n = 0;
                if (!d_.U32(at + kCellCount, n) || n > kChunksMost || !d_.read(at, chunkAt_, 4u * n + (n ? 0u : 4u)) || !d_.read(at + kCellMany, many_, n ? n : 1u))
                    n = 0;
                chunks_ = static_cast<int>(n), chunk_ = 0;
            }
            if (chunk_ >= chunks_) {
                chunks_ = -1, ++cell_;
                continue;
            }
            const uint32_t at = chunkAt_[chunk_];
            const int n = std::min<int>(many_[chunk_], kBallsMost);
            ++chunk_;
            float ball[kBallsMost][4];
            if (n && Fine(at) && d_.read(at, ball, 16u * n))
                for (int i = 0; i < n; ++i) {
                    if (Reach(ball[i]) > kAhead)
                        continue;
                    uint32_t e = 0;
                    if (d_.U32(at + kEntries + 12u * i, e) && Fine(e))
                        Seen(e, ball[i], at + kEntries + 12u * i);
                }
            return true;
        }
    }
    void Seen(uint32_t e, const float* ball, uint32_t slot) {
        const auto f = byAt_.find(e);
        if (f != byAt_.end()) {
            f->second->seen = pass_, f->second->slot = slot;
            std::memcpy(f->second->ball, ball, 16);
            return;
        }
        uint32_t vtable = 0;
        if (!d_.U32(e, vtable))
            return;
        const uint8_t kind = KindOf(vtable);
        if (!kind) {
            for (const uint32_t o : where_.others)
                if (vtable == o)
                    return;
            for (Unread& u : strangers_)
                if (u.vtable == vtable) {
                    ++u.times;
                    return;
                }
            if (strangers_.size() < 16)
                strangers_.push_back({0, vtable, e, 1, -1, false, 0});
            return;
        }
        auto t = std::make_unique<Thing>();
        t->at = e, t->vtable = vtable, t->kind = kind, t->seen = pass_, t->slot = slot;
        std::memcpy(t->ball, ball, 16);
        byAt_[e] = t.get();
        things_.push_back(std::move(t));
        fresh_ = true;
    }
    void PassDone() {
        // What wasn't met on this pass nor the one before it isn't there any more (one swapped to an earlier place while the pass went by is met on the next).
        for (size_t i = things_.size(); i-- > 0;)
            if (!things_[i]->given && (pass_ - things_[i]->seen > 1 || Reach(things_[i]->ball) > kAhead + 1.0f))
                Gone(i);
        ++pass_, ++told_.passes;
        li_ = 0, cell_ = 0, chunks_ = -1;
        // Where the hands were while it went by; the next one begins where they are now.
        for (int i = 0; i < 2; ++i) {
            looked_[i] = passing_[i], passing_[i] = Box{};
            if (side_[i].asked)
                passing_[i].Take(side_[i].middle);
        }
        // Meshes nobody has.
        for (auto it = byShape_.begin(); it != byShape_.end();) {
            if (meshes_[it->second].things <= 0 && bytes_ > kBytesMost / 2) {
                Drop(it->second);
                it = byShape_.erase(it);
            } else {
                ++it;
            }
        }
    }
    void Gone(size_t i) {
        Thing* t = things_[i].get();
        Dirty(t);
        Unbuild(*t);
        Loose(t);
        t->given ? static_cast<void>(given_.erase(t->id)) : static_cast<void>(byAt_.erase(t->at));
        things_.erase(things_.begin() + static_cast<std::ptrdiff_t>(i));
        ++told_.gone;
        fresh_ = true;
    }
    void Loose(const Thing* t) {  // none of its faces is carried along, or asked after, any more
        for (Side& s : side_)
            for (Thing*& w : s.who)
                if (w == t)
                    w = nullptr, s.dirty = true;
        for (Side& s : side_)
            s.ready = false;
    }
    void Unbuild(Thing& t) {
        if (t.again)
            Unbuild(*t.again), t.again.reset();
        for (const Piece& p : t.piece)
            if (p.mesh >= 0 && --meshes_[p.mesh].things <= 0 && meshes_[p.mesh].orphan)
                Drop(p.mesh);
        t.piece.clear();
        t.built = t.begun = false, t.unread = t.blind = t.failed = t.redo = false;
    }
    void Drop(int mesh) {
        bytes_ -= meshes_[mesh].bytes;
        meshes_[mesh] = Mesh{};
        free_.push_back(mesh);
    }
    // A shape is gone, or another's at its address: the things that have it, and no others, are built again (AgainOn).
    void Again(int mesh) {
        for (const auto& t : things_)
            for (const Piece& p : t->piece)
                if (p.mesh == mesh && !t->given) {
                    t->redo = true;
                    break;
                }
    }
    void Dirty(const Thing* t) {  // the hands with faces of it, or it within what was gathered
        for (Side& s : side_) {
            if (s.dirty)
                continue;
            for (const Piece& p : t->piece)
                if (p.alive && !p.unseen && p.box.Any() && p.box.Off2(s.middle) < (s.wide + kSpare) * (s.wide + kSpare)) {
                    s.dirty = true;
                    break;
                }
        }
    }

    // ---- meshes ------------------------------------------------------------------------------------------------------------------------------------------------------------------
    int MeshOf(uint32_t shape, const uint32_t (&w)[48]) {
        const auto f = byShape_.find(shape);
        if (f != byShape_.end()) {
            Mesh& m = meshes_[f->second];
            if (!std::memcmp(m.sign, w, sizeof(w)))
                return f->second;
            if (m.things <= 0) {
                bytes_ -= m.bytes;
                d_.Begin(m, shape, w);
                bytes_ += m.bytes;
                return f->second;
            }
            // (Another shape where one was that others still have: theirs is gone, they're built again; till then it has no address.)
            m.orphan = true;
            Again(f->second);
            byShape_.erase(f);
        }
        const int i = NewMesh();
        d_.Begin(meshes_[i], shape, w);
        bytes_ += meshes_[i].bytes;
        byShape_[shape] = i;
        return i;
    }
    int MeshGiven(int kind) {
        const auto f = byShape_.find(static_cast<uint32_t>(kind));  // (under any address)
        if (f != byShape_.end())
            return f->second;
        const int i = NewMesh();
        Mesh& m = meshes_[i];
        m = Mesh{};
        m.at = static_cast<uint32_t>(kind), m.type = kOwn;
        std::vector<Tri> none;
        m.cluster.resize(static_cast<size_t>(d_.make(kind, -1, none, m.box)));
        byShape_[static_cast<uint32_t>(kind)] = i;
        return i;
    }
    int NewMesh() {
        if (free_.empty()) {
            meshes_.emplace_back();
            return static_cast<int>(meshes_.size()) - 1;
        }
        const int i = free_.back();
        free_.pop_back();
        return i;
    }
    void NotRead(Thing& t, uint32_t type, uint32_t vtable, int part) {
        t.unread = true, ++t.holes;
        t.failed = t.failed || !type;
        for (Unread& u : unread_)
            if (u.type == type && u.vtable == vtable) {
                ++u.times;
                return;
            }
        if (unread_.size() < 32)
            unread_.push_back({type, vtable, t.at, 1, part, false, t.kind});
    }
    // Down a tree of shapes; each with faces of its own to `out`(shape, its words, place, the child's word or its own, whether a list's child or a convex one of its own).
    template <class Out>
    void Walk(Thing& t, uint32_t shape, const Place& at, uint32_t user, bool child, int deep, const Out& out) {
        uint32_t w[48];
        if (deep > 6 || !d_.Words(shape, w)) {
            NotRead(t, 0, 0, -1);
            return;
        }
        if (!child)
            user = w[2];
        switch (w[3]) {
        case kList: {
            const uint32_t n = w[7];
            if (n > kListMost || !Fine(w[6])) {
                NotRead(t, w[3], w[0], -1);
                return;
            }
            for (uint32_t i = 0; i < n; ++i) {
                uint32_t c = 0, u = 0;
                if (!d_.U32(w[6] + 16u * i, c) || !d_.U32(c + 8, u)) {
                    NotRead(t, w[3], w[0], static_cast<int>(i));
                    continue;
                }
                Walk(t, c, at, u, true, deep + 1, out);
            }
            return;
        }
        case kMopp:
            Walk(t, w[0x44 / 4], at, user, child, deep + 1, out);
            return;
        case kMoved: {
            Place p;
            for (int i = 0; i < 3; ++i)
                p.m[9 + i] = Decoder<Read>::F(w[8 + i]);
            Walk(t, w[6], Within(p, at), user, true, deep + 1, out);
            return;
        }
        case kTurned: {
            Place p;
            for (int k = 0; k < 4; ++k)
                for (int i = 0; i < 3; ++i)
                    p.m[3 * k + i] = Decoder<Read>::F(w[8 + 4 * k + i]);
            Walk(t, w[6], Within(p, at), user, true, deep + 1, out);
            return;
        }
        case kSphere: case kCylinder: case kBox: case kCapsule: case kHull: case kPacked:
            out(shape, w, at, user, child);
            return;
        default:
            NotRead(t, w[3], w[0], -1);
            return;
        }
    }
    int Lists(uint32_t data) {  // the materials of a physics data, by its address (-1: none)
        if (!Fine(data))
            return -1;
        const auto f = listAt_.find(data);
        if (f != listAt_.end())
            return f->second;
        uint32_t head = 0, n = 0, at = 0;
        std::vector<int> m;
        if (d_.U32(data + 0xC, head) && d_.U32(head + 0x28, n) && n && n <= 1024 && d_.U32(head + 0x2C, at) && Fine(at)) {
            m.resize(n);
            if (!d_.read(at, m.data(), 4u * n))
                m.clear();
            for (int& k : m)
                k &= 0xFFFFFF;
        }
        lists_.push_back(std::move(m));
        return listAt_[data] = static_cast<int>(lists_.size()) - 1;
    }
    int OwnMaterial(uint32_t data, int part) {  // what the physics data says of a part
        uint32_t head = 0, n = 0, at = 0, kinds = 0, kindsAt = 0, kind = 0;
        uint8_t which = 0;
        if (!Fine(data) || part < 0 || !d_.U32(data + 0xC, head) || !d_.U32(head + 0x1C, n) || !n || !d_.U32(head + 0x20, at) || at < 0x10000 || !d_.U32(head + 0x28, kinds) || !d_.U32(head + 0x2C, kindsAt) ||
            !d_.read(at + std::min<uint32_t>(static_cast<uint32_t>(part), n - 1), &which, 1u) || which >= kinds || !d_.U32(kindsAt + 4u * which, kind))
            return -1;
        return static_cast<int>(kind & 0xFFFFFFu);
    }

    // ---- a thing: what it's made of ------------------------------------------------------------------------------------------------------------------------------------------------
    void Add(Thing& t, uint32_t shape, const uint32_t (&w)[48], const Place& at, int frame, int bit, int part, uint32_t data) {
        Piece p;
        p.mesh = MeshOf(shape, w);
        if (p.mesh < 0 || meshes_[p.mesh].broken) {
            NotRead(t, w[3], w[0], part);
            return;
        }
        ++meshes_[p.mesh].things;
        p.at = at, p.frame = frame, p.bit = p.bitTo = bit, p.part = part;
        p.list = Lists(data);
        p.own = t.kind == kGroup ? -1 : OwnMaterial(data, part);  // (a group's: GroupOn says)
        p.unseen = unseen_ && unseen_(t.at, t.kind, part);
        t.piece.push_back(p);
    }
    bool Head(Thing& t, uint32_t (&w)[0x100 / 4]) {
        std::memset(w, 0, sizeof(w));
        return d_.read(t.at, w, t.kind == kBreakable ? 0xF8u : t.kind == kGroup ? 0xD4u : 0xA8u);
    }
    // The words that say what it's made of.
    static void Keep(const Thing& t, const uint32_t* w, uint32_t (&k)[12]) {
        std::memset(k, 0, sizeof(k));
        if (t.kind == kGroup)
            k[0] = w[0x60 / 4], k[1] = w[0x6C / 4], k[2] = w[0x70 / 4], k[3] = w[0xCC / 4], k[4] = w[0xD0 / 4] & 0xFFFF;
        else if (t.kind == kBreakable)
            k[0] = w[0x40 / 4], k[1] = w[0xC4 / 4], k[2] = w[0xC8 / 4], k[3] = w[0xEC / 4], k[4] = w[0xF4 / 4];
        else if (t.kind == kTerrain)
            k[0] = w[0x80 / 4];
        else
            k[0] = w[0x40 / 4], k[1] = w[0x84 / 4], k[2] = w[0x88 / 4], k[3] = w[0x90 / 4], k[4] = w[0x94 / 4], k[5] = w[0x9C / 4], k[6] = w[0xA0 / 4], k[7] = w[0xA4 / 4], k[8] = w[0x1C / 4] & 0xC1000000u;
    }
    static uint32_t BitsAt(const Thing& t) { return t.kind == kGroup ? 0x68 : t.kind == kBreakable ? 0xC0 : 0x80; }
    bool Bits(Thing& t, const uint32_t* w, bool& changed) {
        const uint32_t at = BitsAt(t), n = w[at / 4 + 1];
        changed = false;
        if (n > kPartsMost)
            return false;
        uint32_t b[kPartsMost / 32] = {};
        if (n > 32) {
            if (!Fine(w[at / 4]) || !d_.read(w[at / 4], b, (n + 31) / 32 * 4u))
                return false;
        } else {
            b[0] = w[at / 4];
        }
        if (n % 32)
            b[n / 32] &= (1u << (n % 32)) - 1;
        if (std::memcmp(b, t.bits, (n + 31) / 32 * 4u))
            std::memcpy(t.bits, b, (n + 31) / 32 * 4u), changed = true;
        t.parts = static_cast<int>(n);
        return true;
    }
    static bool Alive(const Thing& t, const Piece& p) {
        if (p.bit < 0)
            return true;
        for (int b = p.bit; b <= p.bitTo; ++b)
            if (b >= t.parts || (t.bits[b / 32] >> (b % 32) & 1))
                return true;
        return false;
    }

    // Begins a thing (a group goes on in GroupOn). False: it can't be read now.
    bool Build(Thing& t) {
        Unbuild(t);
        uint32_t w[0x100 / 4];
        if (!Head(t, w) || w[0] != t.vtable)
            return false;
        Keep(t, w, t.keep);
        bool changed;
        if (t.kind != kTerrain && !Bits(t, w, changed))
            return false;
        t.raw.clear();
        t.before.clear();
        const unsigned holes = t.holes;
        if (t.kind == kTerrain)
            return Ground(t, w);
        if (t.kind == kGroup) {
            uint32_t shape = 0, s[48];
            t.body = w[0x60 / 4], t.data = w[0x70 / 4], t.table = w[0xCC / 4], t.ntable = static_cast<int>(w[0xD0 / 4] & 0xFFFF);
            if (!d_.U32(t.body + 0x10, shape) || !d_.Words(shape, s))
                return false;
            if (s[3] == kMopp && !d_.Words(shape = s[0x44 / 4], s))
                return false;
            uint32_t subs[2] = {};
            if (s[3] != kExtended || !d_.read(shape + 0xC4, subs, 8u) || subs[1] > 100000 || (subs[1] && !Fine(subs[0]))) {
                NotRead(t, s[3], s[0], -1);
                t.built = t.blind = true;
                return true;
            }
            if (s[0xBC / 4])
                NotRead(t, kExtended * 100 + 1, s[0], -1), t.blind = true;  // (triangles of its own: none met in the levels looked at)
            t.shape = shape, t.subs = subs[0], t.nsubs = static_cast<int>(subs[1]), t.nextSub = 0;
            t.member.clear();
            t.frames = t.body + 0xF0, t.nframes = 1, t.quats = false;
            t.begun = true;
            return true;
        }
        const bool breaks = t.kind == kBreakable;
        const uint32_t detail = breaks ? w[0xF4 / 4] : w[0xA4 / 4], data = breaks ? w[0xC8 / 4] : w[0x9C / 4], flags = w[0x1C / 4], moves = w[0x40 / 4];
        t.body = breaks ? w[0xEC / 4] : w[0xA0 / 4], t.data = data;
        const int n = t.parts;
        const auto bitOf = [&](uint32_t type, uint32_t user, bool child) {
            if (n == 1)
                return 0;
            if (type == kPacked && !child)
                return -1;
            return flags & 0x40000000u ? 0 : user < static_cast<uint32_t>(n) ? static_cast<int>(user) : -1;
        };
        if (moves) {
            t.frames = moves, t.nframes = n + 1, t.quats = true;
        } else if (breaks) {
            t.frames = t.body + 0xF0, t.nframes = 1, t.quats = false;
        } else {
            t.frames = w[0x88 / 4], t.quats = false, t.nframes = 1;
        }
        const Place one;
        uint32_t whole = detail;
        bool byPart = !breaks && (flags & 0x80000000u) != 0;
        if (!detail) {
            byPart = !breaks && !((flags & 0x01000000u) && Decoder<Read>::F(w[0x20 / 4]) == 0.0f);
            if (!byPart && !d_.U32(t.body + 0x10, whole))
                return false;
        } else if (byPart) {  // (many parts, each with its own place, only where the detail is a list)
            uint32_t s[48];
            if (!d_.Words(detail, s) || (s[3] == kMopp && !d_.Words(s[0x44 / 4], s)))
                return false;
            byPart = s[3] == kList;
        }
        if (byPart) {
            std::vector<uint32_t>& shapes = t.shapes;
            std::vector<uint8_t>& index = t.index;
            shapes.assign(static_cast<size_t>(std::max(n, 1)), 0), index.assign(shapes.size(), 0);
            if (n == 1)
                shapes[0] = w[0x90 / 4], index[0] = static_cast<uint8_t>(w[0x94 / 4]);
            else if (n && (!Fine(w[0x90 / 4]) || !d_.read(w[0x90 / 4], shapes.data(), 4u * n) || w[0x94 / 4] < 0x10000 || !d_.read(w[0x94 / 4], index.data(), static_cast<size_t>(n))))
                return false;
            for (int i = 0; i < n; ++i) {
                index[i] = index[i] == 0xFF ? 0 : index[i];
                if (!t.quats)
                    t.nframes = std::max(t.nframes, index[i] + 1);
            }
            t.nsubs = n, t.nextSub = 0, t.begun = true;
            return true;
        } else if (whole) {
            Walk(t, whole, one, 0, false, 0, [&](uint32_t s, const uint32_t(&sw)[48], const Place& at, uint32_t user, bool child) {
                const int bit = bitOf(sw[3], user, child);
                Add(t, s, sw, at, 0, bit, bit < 0 ? 0 : bit, data);
            });
        }
        t.built = true, t.blind = t.holes != holes;
        return true;
    }
    void BuildOn(Thing& t, int many) {
        if (named_ && !t.nextSub && !named_(t.at, t.kind))
            return;
        const unsigned holes = t.holes;
        if (t.kind == kGroup) {
            GroupOn(t, many);
            return;
        }
        const size_t had = t.piece.size();
        for (; many > 0 && t.nextSub < t.nsubs; --many) {
            const int i = t.nextSub++;
            if (t.shapes[i])
                Walk(t, t.shapes[i], Place{}, 0, false, 0,
                     [&](uint32_t s, const uint32_t(&w)[48], const Place& at, uint32_t, bool) { Add(t, s, w, at, t.quats ? i + 1 : t.index[i], i, i, t.data); });
        }
        if (t.nextSub >= t.nsubs)
            t.built = true;
        t.blind = t.blind || t.holes != holes;
        Built(t, had);
    }
    void Built(Thing& t, size_t had) {
        if (!t.raw.empty())
            for (size_t k = had; k < t.piece.size(); ++k)
                Stand(t, t.piece[k]);
        if (t.piece.size() != had)
            fresh_ = true;
    }
    // Some members of a group further (each its one or few coarse shapes: the detail one they stand for, or themselves).
    void GroupOn(Thing& t, int many) {
        const size_t had = t.piece.size();
        for (; many > 0 && t.nextSub < t.nsubs; --many) {
            const int i = t.nextSub++;
            uint32_t q[16];
            if (!d_.read(t.subs + 0x40u * i, q, sizeof(q)) || q[6] > 4096 || (q[6] && !Fine(q[5]))) {
                NotRead(t, kExtended, 0, i);
                continue;
            }
            const int base = static_cast<int>(q[4]);
            float f[8];
            std::memcpy(f, q + 8, sizeof(f));
            const Place at = Turned(f, f + 4);
            for (uint32_t c = 0; c < q[6]; ++c) {
                uint32_t shape = 0, user = 0, row[2] = {};
                if (!d_.U32(q[5] + 4u * c, shape) || !d_.U32(shape + 8, user)) {
                    NotRead(t, kExtended, 0, i);
                    continue;
                }
                const int part = base + static_cast<int>(user & 0xFF), of = static_cast<int>(user >> 16 & 0xFFF);
                if (of < t.ntable && Fine(t.table))
                    d_.read(t.table + 8u * of, row, 8u);
                const size_t before = t.piece.size();
                const unsigned holes = t.holes;
                if (row[1]) {
                    // One detail shape for all the coarse ones of a member: there while any of them is.
                    const uint64_t key = static_cast<uint64_t>(static_cast<uint32_t>(base)) << 32 | static_cast<uint32_t>(of);
                    const auto had2 = t.member.find(key);
                    if (had2 != t.member.end()) {
                        for (int k = had2->second.first; k < had2->second.second; ++k) {
                            Piece& p = t.piece[k];
                            p.bit = std::min(p.bit, part), p.bitTo = std::max(p.bitTo, part);
                            p.alive = Alive(t, p);
                        }
                        continue;
                    }
                    Walk(t, row[1], at, 0, false, 0, [&](uint32_t s, const uint32_t(&sw)[48], const Place& a, uint32_t, bool) { Add(t, s, sw, a, 0, part, part, row[0]); });
                    t.member[key] = {static_cast<int>(before), static_cast<int>(t.piece.size())};
                } else {
                    Walk(t, shape, at, 0, false, 0, [&](uint32_t s, const uint32_t(&sw)[48], const Place& a, uint32_t, bool) { Add(t, s, sw, a, 0, part, part, t.data); });
                }
                if (t.holes != holes) {  // (it, or a part of it, can't be read: where it is is known)
                    Piece p;
                    p.at = at, p.bit = p.bitTo = p.part = part, p.hole = true;
                    uint32_t w[48];
                    if (d_.Words(shape, w) && (w[3] == kBox || w[3] == kHull) && (p.mesh = MeshOf(shape, w)) >= 0 && meshes_[p.mesh].broken)
                        p.mesh = -1;
                    if (p.mesh >= 0)
                        ++meshes_[p.mesh].things;
                    t.piece.push_back(p);
                    if (row[1])
                        t.member[static_cast<uint64_t>(static_cast<uint32_t>(base)) << 32 | static_cast<uint32_t>(of)].second = static_cast<int>(t.piece.size());
                }
                // (What has no material of its own there has the group's, by the coarse shape's word.)
                const int list = Lists(t.data), index = static_cast<int>(user >> 8 & 0xFF);
                for (size_t k = before; k < t.piece.size(); ++k)
                    t.piece[k].own = list >= 0 && index < static_cast<int>(lists_[list].size()) ? lists_[list][index] : -1;
            }
        }
        if (t.nextSub >= t.nsubs)
            t.built = true, t.member.clear();
        Built(t, had);
    }

    // ---- its places ------------------------------------------------------------------------------------------------------------------------------------------------------------------
    Place Frame(const Thing& t, int i) const {
        if (t.quats) {
            const float* q = &t.raw[8 * static_cast<size_t>(i)];
            const float s[3] = {q[3], q[3], q[3]};
            return Turned(q + 4, q, s);
        }
        Place p;
        const float* q = &t.raw[16 * static_cast<size_t>(i)];
        for (int k = 0; k < 4; ++k)
            for (int a = 0; a < 3; ++a)
                p.m[3 * k + a] = q[4 * k + a];
        return p;
    }
    void Stand(Thing& t, Piece& p) {
        p.world = Within(p.at, Frame(t, p.frame));
        p.alive = Alive(t, p), p.mirrored = Mirror(p.world);
        Box own;
        if (p.mesh >= 0)
            own = meshes_[p.mesh].box;
        else if (p.hole)
            for (int i = 0; i < 3; ++i)
                own.lo[i] = -kHole, own.hi[i] = kHole;
        p.box = own.Any() && Sane(p.world) ? Put(p.world, own) : Box{};
    }
    bool Places(Thing& t, bool& moved) {
        moved = false;
        const size_t each = t.quats ? 8 : 16, n = each * static_cast<size_t>(t.nframes);
        scratch_.resize(n);
        if (!n || !Fine(t.frames) || !d_.read(t.frames, scratch_.data(), 4 * n))
            return false;
        if (t.raw.size() == n && !std::memcmp(t.raw.data(), scratch_.data(), 4 * n))
            return true;
        const bool first = t.raw.size() != n;
        t.raw.swap(scratch_);
        moved = true;
        const double now = d_.read.Us();
        if (!first) {
            if (now - t.moved > 200000.0)
                t.before.clear();
            t.moved = now;
        }
        float went = 0.0f;
        for (Piece& p : t.piece) {
            const Box was = p.box;
            Stand(t, p);
            for (int i = 0; i < 3 && !first; ++i)
                went = std::max(went, std::max(std::fabs(p.box.lo[i] - was.lo[i]), std::fabs(p.box.hi[i] - was.hi[i])));
        }
        t.went[0] += went, t.went[1] += went;
        return true;
    }
    // What moved so far that it may have come into a hand's reach since its faces were gathered (those it has already are carried along: Carry).
    void Came(const Thing& t) {
        for (int i = 0; i < 2; ++i) {
            Side& s = side_[i];
            if (s.dirty || !s.have || t.went[i] < kNews)
                continue;
            for (const Piece& p : t.piece)
                if (p.alive && !p.unseen && p.box.Any() && p.box.Off2(s.gathered) < s.wide * s.wide) {
                    s.dirty = true;
                    break;
                }
        }
    }
    // How fast it goes: its body's own speed and turning, or, where the game moves it by hand (a door by its animation), what its places say.
    void Speeds(Thing& t) {
        const double now = d_.read.Us();
        if (now - t.moved > 250000.0) {
            if (!t.before.empty()) {
                t.before.clear();
                Dirty(&t);
                for (Piece& p : t.piece)
                    std::memset(p.speed, 0, sizeof(p.speed)), std::memset(p.turn, 0, sizeof(p.turn));
            }
            return;
        }
        float b[8] = {}, mid[4] = {};
        const bool body = Fine(t.body) && d_.read(t.body + 0x1B0, b, sizeof(b)) && d_.read(t.body + 0x140, mid, sizeof(mid)) && nearfaces::Dot(b, b) + nearfaces::Dot(b + 4, b + 4) > 1e-8f &&
                          std::fabs(b[0]) + std::fabs(b[1]) + std::fabs(b[2]) < 200.0f && std::fabs(b[4]) + std::fabs(b[5]) + std::fabs(b[6]) < 100.0f;
        if (body && !t.quats) {
            for (Piece& p : t.piece)
                std::memcpy(p.speed, b, 12), std::memcpy(p.turn, b + 4, 12), std::memcpy(p.about, mid, 12);
            if (t.before.empty())
                t.before.resize(1), t.beforeAt = now;
            return;
        }
        const size_t n = static_cast<size_t>(t.nframes);
        if (t.before.size() != n) {
            t.before.resize(n), t.beforeAt = now;
            for (size_t i = 0; i < n; ++i)
                t.before[i] = Frame(t, static_cast<int>(i));
            return;
        }
        const float dt = static_cast<float>((now - t.beforeAt) * 1e-6);
        if (dt < 0.05f)
            return;
        for (Piece& p : t.piece) {
            const Place was = Within(p.at, t.before[p.frame]);
            float mid2[3] = {(p.box.lo[0] + p.box.hi[0]) * 0.5f, (p.box.lo[1] + p.box.hi[1]) * 0.5f, (p.box.lo[2] + p.box.hi[2]) * 0.5f}, own[3], then[3];
            if (!p.box.Any() || !Sane(was))
                continue;
            Back(p.world, mid2, own);
            Put(was, own, then);
            float turn[3] = {};
            for (int k = 0; k < 3; ++k) {  // (each axis: old x new, the turn between them)
                const float* o = &was.m[3 * k];
                const float* w = &p.world.m[3 * k];
                const float l = nearfaces::Dot(w, w);
                turn[0] += (o[1] * w[2] - o[2] * w[1]) / l, turn[1] += (o[2] * w[0] - o[0] * w[2]) / l, turn[2] += (o[0] * w[1] - o[1] * w[0]) / l;
            }
            for (int i = 0; i < 3; ++i)
                p.speed[i] = (mid2[i] - then[i]) / dt, p.turn[i] = turn[i] * 0.5f / dt, p.about[i] = mid2[i];
        }
        for (size_t i = 0; i < n; ++i)
            t.before[i] = Frame(t, static_cast<int>(i));
        t.beforeAt = now;
    }

    // Everything near looked at again: still the thing it was, its parts, its places.
    void LookAgain() {
        for (size_t i = things_.size(); i-- > 0;) {
            Thing& t = *things_[i];
            if (t.given || Reach(t.ball) > (t.kind == kMoving ? kMoversAhead : 2.0f * kSpare))
                continue;
            uint32_t w[0x100 / 4];
            if (!Head(t, w)) {
                if (++t.missed > kHeld)
                    Gone(i);
                continue;
            }
            if (w[0] != t.vtable) {
                Gone(i);
                continue;
            }
            // Its place in the lists: another's there now, or none: looked for at once, and gone if it's in none of them.
            uint32_t e = 0;
            if (d_.U32(t.slot, e) && e != t.at && t.lost != static_cast<int>(pass_) + 1) {
                t.lost = static_cast<int>(pass_) + 1;
                if (!Search(t)) {
                    Gone(i);
                    continue;
                }
            }
            uint32_t k[12];
            Keep(t, w, k);
            if (!t.built && !t.begun)
                continue;  // (Work builds it)
            if (std::memcmp(k, t.keep, sizeof(k))) {
                Dirty(&t);
                Loose(&t);
                if (!Build(t)) {
                    if (++t.missed > kHeld)
                        Gone(i);
                    continue;
                }
                fresh_ = true;
            }
            bool bits = false, moved = false;
            if (t.kind != kTerrain) {
                const bool ok = Bits(t, w, bits) && Places(t, moved);
                if (!ok) {
                    if (++t.missed > kHeld)
                        Gone(i);
                    continue;
                }
                if (bits) {
                    Dirty(&t);
                    for (Piece& p : t.piece)
                        p.alive = Alive(t, p);
                    Dirty(&t);
                }
                if (t.moved > 0.0)
                    Speeds(t);
                if (moved)
                    Came(t);
            }
            if (t.failed && t.built && t.redone < 6)
                t.redo = true;  // (memory that wasn't there when it was built)
            t.missed = 0;
        }
    }
    // One thing looked for in all the lists now (it's a read of a kilobyte for 64 of them).
    bool Search(Thing& t) {
        uint32_t entry[kBallsMost * 3];
        for (int g = 0; g < 3; ++g) {
            uint32_t cells = 0;
            if (!d_.U32(lists__ + kGrids[g] + kCells, cells))
                return true;
            for (uint32_t c = 0; c < std::min<uint32_t>(cells, kGridCells); ++c) {
                const uint32_t at = lists__ + kGrids[g] + kCell + kCellSize * c;
                uint32_t n = 0, chunk[kChunksMost];
                uint8_t many[kChunksMost];
                if (!d_.U32(at + kCellCount, n) || n > kChunksMost || (n && (!d_.read(at, chunk, 4u * n) || !d_.read(at + kCellMany, many, n))))
                    return true;
                for (uint32_t j = 0; j < n; ++j) {
                    const int m = std::min<int>(many[j], kBallsMost);
                    if (!m || !Fine(chunk[j]) || !d_.read(chunk[j] + kEntries, entry, 12u * m))
                        continue;
                    for (int i = 0; i < m; ++i)
                        if (entry[3 * i] == t.at) {
                            t.slot = chunk[j] + kEntries + 12u * i;
                            return true;
                        }
                }
            }
        }
        return false;
    }

    // ---- what can wait -------------------------------------------------------------------------------------------------------------------------------------------------------------------
    struct Wait {
        float off;
        int mesh, cluster;
    };
    void Queue() {
        queue_.clear();
        for (const auto& t : things_) {
            if (Reach(t->ball) > kAhead)
                continue;
            for (const Piece& p : t->piece) {
                if (!p.alive || p.unseen || !p.box.Any() || p.mesh < 0 || p.hole || meshes_[p.mesh].wait > call_)
                    continue;
                float off = 1e9f;
                for (const Side& s : side_)
                    if (s.asked)
                        off = std::min(off, std::sqrt(p.box.Off2(s.middle)) - s.radius);
                Mesh& m = meshes_[p.mesh];
                if (off > kAhead || m.broken)
                    continue;
                if (m.next < static_cast<int>(m.cluster.size())) {
                    queue_.push_back({off, p.mesh, -1});
                    continue;
                }
                if (off > kSpare * 3.0f)
                    continue;
                for (size_t c = 0; c < m.cluster.size(); ++c)  // (one let go of for the room: again when it's near)
                    if (!m.cluster[c].have && ClusterOff(p, m.cluster[c]) < kSpare * 3.0f)
                        queue_.push_back({off, p.mesh, static_cast<int>(c)});
            }
        }
        std::sort(queue_.begin(), queue_.end(), [](const Wait& a, const Wait& b) { return a.off > b.off; });  // (the nearest last)
        for (int i = 0; i < 2; ++i)
            std::memcpy(queuedAt_[i], side_[i].middle, 12);
    }
    float ClusterOff(const Piece& p, const Cluster& c) const {  // from the nearest hand's sphere
        const float least = Least(p.world);
        float off = 1e9f;
        for (const Side& s : side_)
            if (s.asked) {
                float q[3];
                Back(p.world, s.middle, q);
                off = std::min(off, std::sqrt(c.box.Off2(q)) * least - s.radius);
            }
        return off;
    }
    void Part(int i, double from) {
        mark_ = d_.read.Us();
        told_.part[i] = std::max(told_.part[i], mark_ - from);
    }
    bool Late(double began) { return d_.read.Us() - began > kWork; }
    void Work(double began) {
        // The lists: all of them at first (as far as the time goes), then a few chunks a call.
        for (int i = 0; i < (pass_ ? kChunksACall : 1000); ++i) {
            if (!ListOn()) {
                PassDone();
                break;
            }
            if (Late(began))
                break;
        }
        Part(1, mark_);
        // The nearest not built yet first; one step on a call whatever the time (looking again at much may have taken all of it).
        for (bool one = true; one || !Late(began); one = false) {
            Thing* t = Unbuilt();
            if (!t)
                break;
            Thing* b = t;  // (what's built: it, or the one to come in its place)
            if (t->built) {
                if (!t->again) {
                    t->again = std::make_unique<Thing>();
                    t->again->at = t->at, t->again->vtable = t->vtable, t->again->kind = t->kind;
                    std::memcpy(t->again->ball, t->ball, sizeof(t->ball));
                }
                b = t->again.get();
            }
            if (!b->begun) {
                if (!Build(*b)) {
                    t->tried = call_;
                    if (++b->missed > kHeld * 4) {
                        if (b != t)
                            Dirty(t), Loose(t), Unbuild(*t), t->redo = false;
                        t->built = t->unread = t->blind = true;
                    }
                    continue;
                }
                bool moved;
                if (b->kind != kTerrain)
                    Places(*b, moved);
                fresh_ = true;
            }
            do {
                if (!b->built)
                    BuildOn(*b, kMembersAtOnce);
            } while (!b->built && !Late(began));
            if (b->built && b != t)
                Instead(*t);
            if (t->built) {
                Dirty(t);
                for (Side& s : side_)  // (it was what wasn't known, maybe with nothing in reach)
                    s.dirty = s.dirty || !s.whole;
            }
            Part(2, mark_);
        }
        mark_ = d_.read.Us();
        bool far_ = false;
        for (int i = 0; i < 2; ++i)
            for (int a = 0; a < 3; ++a)
                far_ = far_ || std::fabs(queuedAt_[i][a] - side_[i].middle[a]) > 0.25f;
        if ((fresh_ || far_ || call_ - queuedCall_ > 60) && (queue_.empty() || call_ - queuedCall_ > 3 || !Late(began))) {
            Queue();
            fresh_ = false, queuedCall_ = call_;
            Part(3, mark_);
        }
        for (bool one = true; !queue_.empty() && (one || !Late(began));) {
            const Wait q = queue_.back();
            Mesh& m = meshes_[q.mesh];
            const int c = q.cluster < 0 ? m.next : q.cluster;
            if (m.broken || c >= static_cast<int>(m.cluster.size())) {
                queue_.pop_back();
                continue;
            }
            one = false;
            const size_t had = m.bytes;
            const double from = d_.read.Us();
            const bool got = d_.Cluster_(m, c);
            Part(4, from);
            if (!got) {
                bytes_ += m.bytes, bytes_ -= had;
                uint32_t w[48];
                const bool there = d_.Words(m.at, w), same = there && !std::memcmp(w, m.sign, sizeof(w));
                if ((same || !there) && ++m.tries < 3) {
                    m.wait = call_ + kAgainAfter;  // (its memory not to be read just now: once more later)
                } else if (same) {
                    m.broken = true;  // (it's there, and not as this knows it)
                    for (const auto& t : things_)
                        for (const Piece& p : t->piece)
                            if (p.mesh == q.mesh) {
                                NotRead(*t, m.type, m.sign[0], p.part);
                                break;
                            }
                } else {  // (gone, or another's at its address)
                    m.tries = 0, m.wait = call_ + 16 * kAgainAfter;
                    Again(q.mesh);
                }
                queue_.pop_back();
                continue;
            }
            m.tries = 0;
            m.cluster[c].used = call_;
            bytes_ += m.bytes - had, ++told_.clusters;
            if (c == m.next)
                ++m.next;
            if (q.cluster >= 0 || m.next >= static_cast<int>(m.cluster.size()))
                queue_.pop_back();
            if (bytes_ > kBytesMost)
                Room();
            for (Side& s : side_)
                s.fresh = true;
        }
        // New triangles: a hand that had not all of its own gathers again, at most every fourth call while more are on their way.
        for (Side& s : side_)
            if (s.asked && s.fresh && (queue_.empty() || queue_.back().off > 2.0f * kSpare || s.since >= 4))
                s.dirty = s.dirty || !s.whole, s.fresh = false;
    }
    Thing* Unbuilt() {  // the nearest to be built, or built again
        Thing* best = nullptr;
        float least = 1e9f;
        for (const auto& t : things_) {
            if (t->tried == call_ || (t->built && (!t->redo || (!t->again && call_ < t->next))))
                continue;
            const float r = Reach(t->ball);
            if (!best || r < least)
                best = t.get(), least = r;
        }
        return best;
    }
    // The one built anew in the place of the one there was: its faces go and the new one's come, on one call.
    void Instead(Thing& t) {
        std::unique_ptr<Thing> n = std::move(t.again);
        Dirty(&t), Loose(&t);
        Unbuild(t);
        n->seen = t.seen, n->slot = t.slot, n->lost = t.lost, n->moved = t.moved;
        n->redone = t.redone + 1, n->next = call_ + (kAgainAfter << std::min(t.redone, 5));
        std::memcpy(n->ball, t.ball, sizeof(t.ball));
        n->went[0] = n->went[1] = kNews;
        t = std::move(*n);
        uint32_t w[0x100 / 4];
        bool bits, moved;
        if (t.kind != kTerrain && Head(t, w) && w[0] == t.vtable && Bits(t, w, bits) && Places(t, moved))
            for (Piece& p : t.piece)
                p.alive = Alive(t, p);
        fresh_ = true;
    }
    void Room() {  // the clusters longest unused let go of
        std::vector<std::pair<unsigned, std::pair<int, int>>> all;
        for (const auto& [shape, i] : byShape_)
            if (meshes_[i].type == kPacked || meshes_[i].type == kHull || meshes_[i].type == kOwn)
                for (size_t c = 0; c < meshes_[i].cluster.size(); ++c)
                    if (meshes_[i].cluster[c].have)
                        all.push_back({meshes_[i].cluster[c].used, {i, static_cast<int>(c)}});
        std::sort(all.begin(), all.end());
        for (const auto& a : all) {
            if (bytes_ < kBytesMost * 3 / 4 || a.first + 8 >= call_)
                break;
            Mesh& m = meshes_[a.second.first];
            Cluster& c = m.cluster[a.second.second];
            const size_t b = c.tri.capacity() * sizeof(Tri);
            std::vector<Tri>().swap(c.tri);
            c.have = false;
            m.bytes -= b, bytes_ -= b;
        }
    }

    // ---- the terrain: its heights, a metre apart, two triangles each square ---------------------------------------------------------------------------------------------------------------
    bool Ground(Thing& t, const uint32_t* w) {
        uint32_t shape = 0, s[48];
        float at[16];
        t.body = w[0x80 / 4];
        if (!d_.U32(t.body + 0x10, shape) || !d_.Words(shape, s) || !d_.read(t.body + 0xF0, at, sizeof(at)))
            return false;
        t.built = true;
        const bool plain = std::fabs(at[0] - 1.0f) + std::fabs(at[5] - 1.0f) + std::fabs(at[10] - 1.0f) < 1e-4f;
        if (s[3] != kHeights || !plain || !Fine(s[0x60 / 4]) || s[4] < 2 || s[4] > 65536 || s[5] < 2 || s[5] > 65536) {
            NotRead(t, s[3], s[0], -1);
            return true;
        }
        t.heights = s[0x60 / 4];
        t.samples[0] = static_cast<int>(s[4]), t.samples[1] = static_cast<int>(s[5]);
        for (int i = 0; i < 3; ++i)
            t.ground[i] = Decoder<Read>::F(s[8 + i]), t.ground[5 + i] = at[12 + i];
        t.ground[3] = Decoder<Read>::F(s[16]), t.ground[4] = Decoder<Read>::F(s[18]);
        uint32_t h[6];
        if (!d_.read(t.heights + 0x60, h, sizeof(h)) || h[1] > 16 || !h[2] || h[2] > 4096 || !Fine(h[4]) || !(t.ground[0] > 0.0f && t.ground[2] > 0.0f)) {
            NotRead(t, kHeights, s[0], -1);
            t.heights = 0;
            return true;
        }
        uint32_t scale = 0, row = 0;
        if (!d_.U32(t.heights + 0x154, scale) || !d_.U32(t.heights + 0x104, row) || !row || row > 65536 || !(std::fabs(Decoder<Read>::F(scale)) < 100.0f)) {
            NotRead(t, kHeights, s[0], -1);
            t.heights = 0;
            return true;
        }
        std::memcpy(tiles_, h, sizeof(h));
        row_ = row, high_ = Decoder<Read>::F(scale);
        return true;
    }
    bool Height(int x, int z, float& y) {  // 005D7850: tiles of heights, each with its own step
        uint32_t e[4];
        const uint32_t at = tiles_[4] + 16u * static_cast<uint32_t>((z >> tiles_[1]) * static_cast<int>(tiles_[2]) + (x >> tiles_[1]));
        if (!d_.read(at, e, sizeof(e)) || !Fine(e[2] & ~3u))
            return false;
        const int x0 = static_cast<int16_t>(e[0] & 0xFFFF), z0 = static_cast<int16_t>(e[0] >> 16), shift = static_cast<int>(e[1] >> 16 & 0xFF);
        if (shift > 16)
            return false;
        uint16_t v = 0;
        if (!d_.read(e[2] + 2u * ((static_cast<uint32_t>(z - z0) >> shift) * row_ + (static_cast<uint32_t>(x - x0) >> shift)), &v, 2u))
            return false;
        y = static_cast<float>(v) * high_;
        return true;
    }
    static constexpr int kSquares = 6;
    // The heights round a hand. n: how many each way from `first`.
    bool Heights(const Thing& t, const float* middle, float r, int (&first)[2], int (&n)[2], float (&y)[(kSquares + 1) * (kSquares + 1)]) {
        const float* g = t.ground;
        const float x = middle[0] - g[5], z = middle[2] - g[7];
        const float lo[2] = {(x - r) / g[0], (z - r) / g[2]}, hi[2] = {(x + r) / g[0], (z + r) / g[2]};
        for (int i = 0; i < 2; ++i) {
            first[i] = std::max(0, static_cast<int>(std::floor(lo[i])));
            const int last = std::min(t.samples[i] - 2, static_cast<int>(std::floor(hi[i])));
            n[i] = std::min(kSquares, last - first[i] + 1);
            if (n[i] <= 0)
                return false;
        }
        for (int j = 0; j <= n[1]; ++j)
            for (int i = 0; i <= n[0]; ++i)
                if (!Height(first[0] + i, first[1] + j, y[j * (kSquares + 1) + i]))
                    return false;
        return true;
    }
    static uint32_t Sum(const int (&n)[2], const float (&y)[(kSquares + 1) * (kSquares + 1)]) {
        uint32_t h = 2166136261u;
        for (int j = 0; j <= n[1]; ++j)
            for (int i = 0; i <= n[0]; ++i) {
                uint32_t w;
                std::memcpy(&w, &y[j * (kSquares + 1) + i], 4);
                h = (h ^ w) * 16777619u;
            }
        return h;
    }
    void GroundAgain(Side& s) {  // (a crater: looked for every eighth call)
        if (!s.have || s.dirty || (call_ >> 1) % 8 || !s.groundSum)
            return;
        for (const auto& t : things_)
            if (t->kind == kTerrain && t->heights) {
                int first[2], n[2];
                float y[(kSquares + 1) * (kSquares + 1)];
                if (Heights(*t, s.gathered, s.ground, first, n, y) && Sum(n, y) != s.groundSum)
                    s.dirty = true;
                return;
            }
    }

    // ---- the faces ------------------------------------------------------------------------------------------------------------------------------------------------------------------------
    struct Found {
        float off;
        Thing* who;
        int piece, cluster, tri;
        Tri own;  // (the terrain's: in the world)
    };
    static float Off(const float (&p)[3][3], const float* x) {
        nearfaces::Face f;
        std::memcpy(f.p, p, sizeof(p));
        float at[3];
        return nearfaces::Closest(f, x, at);
    }
    static bool Within_(const Side& me, const Set_& n) {
        const float v[3] = {me.middle[0] - n.gathered[0], me.middle[1] - n.gathered[1], me.middle[2] - n.gathered[2]};
        return !n.cut && std::sqrt(nearfaces::Dot(v, v)) + me.radius <= n.wide;
    }
    void Give(Side& me, nearfaces::Near& s) {
        nearfaces::Near& n = *me.face;
        nearfaces::Join(n);
        std::memcpy(s.origin, n.origin, sizeof(s.origin)), std::memcpy(s.middle, n.middle, sizeof(s.middle));
        std::memcpy(s.face, n.face, sizeof(n.face[0]) * static_cast<size_t>(n.count));
        s.radius = n.radius, s.whole = n.whole, s.count = n.count;
        std::swap(static_cast<Set_&>(me), me.next);
        s.serial = me.serial = ++serial_;
        me.have = true, me.dirty = me.ready = false, me.asking = 0, me.answered = false, me.since = 0, me.went = 0.0f;
    }
    void Gather(const Side& of, Set_& me, const int* origin, nearfaces::Near& s) {
        ++told_.gathers;
        found_.clear();
        const float wide = of.radius + kSpare;
        me.reach = of.radius, me.cut = false;
        const float(&middle)[3] = of.middle;
        std::memcpy(me.gathered, middle, 12);
        me.unknown = 1e9f, me.things = 0, me.moving = false, me.groundSum = 0;
        const auto unknown = [&](float off) { me.unknown = std::min(me.unknown, std::max(off, 0.0f)); };
        for (const auto& up : things_) {
            Thing& t = *up;
            t.went[&of - side_] = 0.0f;
            const float v[3] = {t.ball[0] - middle[0], t.ball[1] - middle[1], t.ball[2] - middle[2]};
            const float reach = wide + std::fabs(t.ball[3]) + (t.kind == kMoving ? kMoversAhead : 0.0f);  // (a mover's ball is as old as the last look through the lists; its pieces' boxes aren't)
            if (nearfaces::Dot(v, v) > reach * reach)
                continue;
            if (!t.built || t.blind)
                unknown(std::sqrt(nearfaces::Dot(v, v)) - std::fabs(t.ball[3]));
            const size_t had = found_.size();
            if (t.kind == kTerrain) {
                if (t.heights)
                    Terrain(me, t, wide);
                else
                    unknown(0.0f);
                me.things += found_.size() > had;
                continue;
            }
            for (size_t i = 0; i < t.piece.size(); ++i) {
                const Piece& p = t.piece[i];
                if (!p.alive || p.unseen || (p.mesh < 0 && !p.hole) || p.box.Off2(middle) > wide * wide || !Sane(p.world))
                    continue;
                if (p.hole) {
                    unknown(std::sqrt(p.box.Off2(middle)));
                    continue;
                }
                Mesh& m = meshes_[p.mesh];
                if (m.broken || m.next < static_cast<int>(m.cluster.size()))
                    unknown(std::sqrt(p.box.Off2(middle)));
                float q[3];
                Back(p.world, middle, q);
                const float least = Least(p.world), r = wide / least, r2 = r * r;
                for (size_t c = 0; c < m.cluster.size(); ++c) {
                    Cluster& k = m.cluster[c];
                    if (!k.known || k.box.Off2(q) > r2)
                        continue;
                    if (!k.have) {
                        unknown(std::sqrt(k.box.Off2(q)) * least), fresh_ = true;
                        continue;
                    }
                    k.used = call_;
                    const std::vector<int>* mats = p.list >= 0 ? &lists_[p.list] : nullptr;
                    const __m128 mid = _mm_setr_ps(q[0], q[1], q[2], 0.0f), three = _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0)), limit = _mm_set_ss(r2);
                    for (size_t j = 0; j < k.tri.size(); ++j) {
                        const Tri& f = k.tri[j];
                        // Its box first: most of a cluster is left out by it. (Four numbers read from each corner, the last not its own and left out.)
                        static_assert(sizeof(Tri) >= 40);
                        const __m128 c0 = _mm_loadu_ps(f.p[0]), c1 = _mm_loadu_ps(f.p[1]), c2 = _mm_and_ps(_mm_loadu_ps(f.p[2]), three);
                        const __m128 lo = _mm_min_ps(_mm_min_ps(c0, c1), c2), hi = _mm_max_ps(_mm_max_ps(c0, c1), c2);
                        const __m128 d = _mm_and_ps(_mm_max_ps(_mm_max_ps(_mm_sub_ps(lo, mid), _mm_sub_ps(mid, hi)), _mm_setzero_ps()), three), s2 = _mm_mul_ps(d, d);
                        if (_mm_comigt_ss(_mm_add_ss(_mm_add_ss(s2, _mm_shuffle_ps(s2, s2, 1)), _mm_movehl_ps(s2, s2)), limit))
                            continue;
                        const int own = f.material >= 0 && mats && f.material < static_cast<int>(mats->size()) ? (*mats)[f.material] : p.own;
                        if (Hidden(own))
                            continue;
                        const float off = Off(f.p, q) * least;
                        if (off <= wide)
                            found_.push_back({off, &t, static_cast<int>(i), static_cast<int>(c), static_cast<int>(j), f});
                    }
                }
            }
            me.things += found_.size() > had;
        }
        float to = wide;
        me.whole = me.unknown > wide;
        if (found_.size() > static_cast<size_t>(nearfaces::kFacesMost)) {
            std::nth_element(found_.begin(), found_.begin() + nearfaces::kFacesMost, found_.end(), [](const Found& a, const Found& b) { return a.off < b.off; });
            to = found_[nearfaces::kFacesMost].off;
            found_.resize(nearfaces::kFacesMost);
            me.cut = to < of.radius + 0.5f * kSpare, me.whole = me.whole && to >= of.radius;
        }
        me.wide = to;
        me.who.clear(), me.piece.clear(), me.own.clear(), me.where.clear();
        s.count = 0;
        for (const Found& f : found_) {
            nearfaces::Face& o = s.face[s.count];
            o = nearfaces::Face{};
            const Piece* p = f.piece >= 0 ? &f.who->piece[f.piece] : nullptr;
            if (!Set(o, f.own, p, origin))
                continue;
            o.thing = static_cast<int>(f.who->at), o.what = f.who->kind;
            o.sheet = f.own.behind == kSheet;
            const std::vector<int>* mats = p && p->list >= 0 ? &lists_[p->list] : nullptr;
            o.material = f.own.material >= 0 && mats && f.own.material < static_cast<int>(mats->size()) ? (*mats)[f.own.material] : p ? p->own : f.own.material;
            me.who.push_back(p ? f.who : nullptr), me.piece.push_back(f.piece), me.own.push_back(f.own), me.where.push_back({f.cluster, f.tri});
            me.moving = me.moving || (p && f.who->moved > 0.0 && !f.who->before.empty()) || (p && f.who->kind == kMoving);
            ++s.count;
        }
        std::memcpy(s.origin, origin, sizeof(s.origin));
        for (int i = 0; i < 3; ++i)
            s.middle[i] = middle[i] - static_cast<float>(origin[i]);
        s.radius = to, s.whole = me.whole;
    }
    bool Hidden(int material) const { return material == 0x3080 || material == 0x216C || material == 0x218E; }  // (unseenwall.h's kNeverDrawn: the test holds the two together)
    static bool Mirror(const Place& a) {  // (its faces go the other way round then)
        return a.m[0] * (a.m[4] * a.m[8] - a.m[5] * a.m[7]) - a.m[1] * (a.m[3] * a.m[8] - a.m[5] * a.m[6]) + a.m[2] * (a.m[3] * a.m[7] - a.m[4] * a.m[6]) < 0.0f;
    }
    static bool Set(nearfaces::Face& o, const Tri& t, const Piece* p, const int* origin) {
        for (int k = 0; k < 3; ++k) {
            float w[3];
            if (p)
                Put(p->world, t.p[k && p->mirrored ? 3 - k : k], w);
            else
                std::memcpy(w, t.p[k], 12);
            for (int i = 0; i < 3; ++i)
                o.p[k][i] = w[i] - static_cast<float>(origin[i]);
        }
        if (!nearfaces::WayOut(o))
            return false;
        if (p) {
            const float c[3] = {(o.p[0][0] + o.p[1][0] + o.p[2][0]) / 3.0f + origin[0] - p->about[0], (o.p[0][1] + o.p[1][1] + o.p[2][1]) / 3.0f + origin[1] - p->about[1],
                                (o.p[0][2] + o.p[1][2] + o.p[2][2]) / 3.0f + origin[2] - p->about[2]};
            const float* w = p->turn;
            o.v[0] = p->speed[0] + w[1] * c[2] - w[2] * c[1], o.v[1] = p->speed[1] + w[2] * c[0] - w[0] * c[2], o.v[2] = p->speed[2] + w[0] * c[1] - w[1] * c[0];
        }
        return true;
    }
    // What moves: its faces carried along, the others as they are.
    void Carry(Side& me, nearfaces::Near& s) {
        float most = 0.0f;
        bool any = false;
        const Thing* last = nullptr;
        bool goes = false;
        for (int i = 0; i < s.count; ++i) {
            const Thing* t = me.who[i];
            if (!t)
                continue;
            if (t != last)
                last = t, goes = t->moved > 0.0 && !t->before.empty();
            nearfaces::Face& f = s.face[i];
            if (!goes && f.v[0] == 0.0f && f.v[1] == 0.0f && f.v[2] == 0.0f)
                continue;
            const float was[3] = {f.p[0][0], f.p[0][1], f.p[0][2]};
            Set(f, me.own[i], &t->piece[me.piece[i]], s.origin);
            any = true;
            most = std::max(most, std::fabs(f.p[0][0] - was[0]) + std::fabs(f.p[0][1] - was[1]) + std::fabs(f.p[0][2] - was[2]));
        }
        if (!any)
            return;
        ++told_.moves;
        me.went += most;
        s.serial = me.serial = ++serial_;
    }
    void Terrain(Set_& me, Thing& t, float wide) {
        int first[2], n[2];
        float y[(kSquares + 1) * (kSquares + 1)];
        const float* m = me.gathered;
        if (!Heights(t, m, wide, first, n, y)) {
            const float* g = t.ground;
            if (m[0] > g[5] && m[2] > g[7] && m[0] < g[5] + g[0] * t.samples[0] && m[2] < g[7] + g[2] * t.samples[1])
                me.unknown = 0.0f;
            return;
        }
        me.groundSum = Sum(n, y), me.ground = wide;
        Squares(t, first, n, y, [&](const float (&p)[3][3]) {
            Found f{};
            f.who = &t, f.piece = f.cluster = f.tri = -1;
            f.own.material = -1, f.own.behind = kSolid;
            std::memcpy(f.own.p, p, sizeof(p));
            f.off = Off(f.own.p, m);
            if (f.off <= wide)
                found_.push_back(f);
        });
    }
    template <class Each>
    static void Squares(const Thing& t, const int (&first)[2], const int (&n)[2], const float (&y)[(kSquares + 1) * (kSquares + 1)], const Each& each) {
        const float* g = t.ground;
        for (int j = 0; j < n[1]; ++j)
            for (int i = 0; i < n[0]; ++i) {
                float p[4][3];
                for (int k = 0; k < 4; ++k) {
                    const int a = i + (k & 1), b = j + (k >> 1);
                    p[k][0] = static_cast<float>(first[0] + a) * g[0] + g[5], p[k][1] = y[b * (kSquares + 1) + a] * g[1] + g[6], p[k][2] = static_cast<float>(first[1] + b) * g[2] + g[7];
                }
                // (Both share the side from its first corner to the last: the shape's own answer, 00604600. Up is out.)
                const int two[2][3] = {{0, 3, 1}, {0, 2, 3}};
                for (const auto& c : two) {
                    float q[3][3];
                    for (int k = 0; k < 3; ++k)
                        std::memcpy(q[k], p[c[k]], 12);
                    each(q);
                }
            }
    }

    // Each triangle within `most` of a box in the world, in the world: `far`(corners, how far) under what h has already is what h is.
    static float Apart2(const Box& a, const Box& b) {
        float d2 = 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float d = std::max(0.0f, std::max(a.lo[i] - b.hi[i], b.lo[i] - a.hi[i]));
            d2 += d * d;
        }
        return d2;
    }
    template <class Test>
    void Meet(const Box& b, float most, Hit& h, const Test& test) {
        const auto take = [&](const float (&p)[3][3], Thing& t, const Piece* piece, const Tri& f, uint32_t type) {
            float at = 0.0f;
            if (!test(p, at) || at >= h.off)
                return;
            const std::vector<int>* mats = piece && piece->list >= 0 ? &lists_[piece->list] : nullptr;
            const int own = f.material >= 0 && mats && f.material < static_cast<int>(mats->size()) ? (*mats)[f.material] : piece ? piece->own : -1;
            if (Hidden(own))
                return;
            h.off = at, h.entity = t.at, h.kind = t.kind, h.type = type, h.part = piece ? piece->part : 0, h.material = own, h.given = t.given, h.moving = t.moved > 0.0;
        };
        for (const auto& up : things_) {
            Thing& t = *up;
            if (b.Off2(t.ball) > (most + std::fabs(t.ball[3])) * (most + std::fabs(t.ball[3])))
                continue;
            h.whole = h.whole && t.built && !t.blind;
            if (t.kind == kTerrain && t.heights) {
                int first[2], n[2];
                float y[(kSquares + 1) * (kSquares + 1)];
                const float mid[3] = {(b.lo[0] + b.hi[0]) * 0.5f, 0.0f, (b.lo[2] + b.hi[2]) * 0.5f}, r = std::max(b.hi[0] - b.lo[0], b.hi[2] - b.lo[2]) * 0.5f + most;
                if (!Heights(t, mid, r, first, n, y))
                    continue;
                Tri f;
                f.material = -1;
                Squares(t, first, n, y, [&](const float (&p)[3][3]) { take(p, t, nullptr, f, kHeights); });
                continue;
            }
            for (const Piece& p : t.piece) {
                if (!p.alive || p.unseen || (p.mesh < 0 && !p.hole) || !p.box.Any() || Apart2(p.box, b) > most * most || !Sane(p.world))
                    continue;
                if (p.hole) {
                    h.whole = false;
                    continue;
                }
                const Mesh& m = meshes_[p.mesh];
                h.whole = h.whole && m.next >= static_cast<int>(m.cluster.size());
                for (const Cluster& c : m.cluster) {
                    if (!c.known || Apart2(Put(p.world, c.box), b) > most * most)
                        continue;
                    h.whole = h.whole && c.have;
                    for (const Tri& f : c.tri) {
                        float q[3][3];
                        Box round;
                        for (int k = 0; k < 3; ++k)
                            Put(p.world, f.p[k], q[k]), round.Take(q[k]);
                        if (Apart2(round, b) <= most * most)
                            take(q, t, &p, f, m.type);
                    }
                }
            }
        }
    }

    // Whether there's a body behind a triangle of a mesh: from its middle inwards the mesh is left more often than come into. A few a call, those round the hand.
    void Ask(Side& me, nearfaces::Near& s, double began) {
        if (me.asking >= s.count) {
            return;
        }
        int many = 0;
        for (; me.asking < s.count; ++me.asking) {
            const int i = me.asking;
            if (me.own[i].behind != kNotAsked || !me.who[i])
                continue;
            if (many++ && d_.read.Us() - began > kWork)
                break;
            Mesh& m = meshes_[me.who[i]->piece[me.piece[i]].mesh];
            const auto [c, k] = me.where[i];
            if (m.next < static_cast<int>(m.cluster.size()) || c >= static_cast<int>(m.cluster.size()) || k >= static_cast<int>(m.cluster[c].tri.size()))
                continue;
            Tri& t = m.cluster[c].tri[k];
            if (t.behind == kNotAsked)
                t.behind = BehindOf(m, t);
            me.own[i].behind = t.behind;
            if (t.behind == kSheet)
                s.face[i].sheet = me.answered = true;
        }
        if (me.asking >= s.count && me.answered)
            me.answered = false, s.serial = me.serial = ++serial_;
    }
    static uint8_t BehindOf(const Mesh& m, const Tri& t) {
        nearfaces::Face f;
        std::memcpy(f.p, t.p, sizeof(t.p));
        if (!nearfaces::WayOut(f))
            return kSolid;
        float o[3], d[3];
        for (int i = 0; i < 3; ++i)
            o[i] = (t.p[0][i] + t.p[1][i] + t.p[2][i]) / 3.0f, d[i] = -f.n[i];
        int in = 0;
        for (const Cluster& c : m.cluster) {
            if (!c.known)
                continue;
            float from = 0.0f, to = 1e9f;
            for (int i = 0; i < 3; ++i) {
                if (std::fabs(d[i]) < 1e-9f) {
                    if (o[i] < c.box.lo[i] || o[i] > c.box.hi[i])
                        to = -1.0f;
                    continue;
                }
                const float a = (c.box.lo[i] - o[i]) / d[i], b = (c.box.hi[i] - o[i]) / d[i];
                from = std::max(from, std::min(a, b)), to = std::min(to, std::max(a, b));
            }
            if (from > to + 1e-4f)
                continue;
            if (!c.have)
                return kNotAsked;
            for (const Tri& g : c.tri) {
                float e1[3], e2[3], s[3];
                for (int i = 0; i < 3; ++i)
                    e1[i] = g.p[1][i] - g.p[0][i], e2[i] = g.p[2][i] - g.p[0][i], s[i] = o[i] - g.p[0][i];
                const float h[3] = {d[1] * e2[2] - d[2] * e2[1], d[2] * e2[0] - d[0] * e2[2], d[0] * e2[1] - d[1] * e2[0]};
                const float det = nearfaces::Dot(e1, h);
                if (std::fabs(det) < 1e-14f)
                    continue;
                const float u = nearfaces::Dot(s, h) / det;
                if (u < 0.0f || u > 1.0f)
                    continue;
                const float q[3] = {s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]};
                const float v = nearfaces::Dot(d, q) / det, w = nearfaces::Dot(e2, q) / det;
                if (v < 0.0f || u + v > 1.0f || w < 5e-4f)
                    continue;
                in += det < 0.0f ? 1 : -1;  // (det > 0: met from its front, come into)
            }
        }
        return in > 0 ? kSolid : kSheet;
    }

    Decoder<Read> d_;
    Where where_;
    uint32_t world_ = 0, lists__ = 0;
    std::vector<std::unique_ptr<Thing>> things_;
    std::unordered_map<uint32_t, Thing*> byAt_;
    std::unordered_map<uint64_t, Thing*> given_;
    uint32_t givenTurn_ = 0;
    std::vector<Mesh> meshes_;
    std::unordered_map<uint32_t, int> byShape_;
    std::vector<int> free_;
    std::vector<std::vector<int>> lists_;
    std::unordered_map<uint32_t, int> listAt_;
    std::vector<Wait> queue_;
    std::vector<Found> found_;
    std::vector<float> scratch_;
    std::vector<Unread> unread_, strangers_;
    float queuedAt_[2][3] = {};
    unsigned queuedCall_ = 0, call_ = 0, pass_ = 0, serial_ = 0;
    int li_ = 0, cell_ = 0, chunk_ = 0, chunks_ = -1;
    uint32_t chunkAt_[kChunksMost] = {};
    uint8_t many_[kChunksMost] = {};
    bool fresh_ = false;
    Box passing_[2], looked_[2];  // where each hand was on the pass through the lists that's going on, and on the last whole one
    size_t bytes_ = 0;
    uint32_t tiles_[6] = {}, row_ = 0;
    float high_ = 0.0f;
    double mark_ = 0.0;
    Side side_[2];
    Told told_;
    bool (*unseen_)(uint32_t, uint8_t, int) = nullptr;
    bool (*named_)(uint32_t, uint8_t) = nullptr;
};

}  // namespace shapenear
