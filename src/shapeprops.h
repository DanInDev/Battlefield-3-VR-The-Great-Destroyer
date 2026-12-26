#pragma once
// The shapes of what the game draws and its physics doesn't know (solidprops.h: the airdrop's crates, a heap's stones, a broken thing's parts) as faces, for shapenear.h: in the part's own
// space, as solidprops.h's rays meet them. Pure, header only: tools/shapeneartest.cpp holds the two against each other.

#include "shapenear.h"
#include "solidprops.h"

namespace shapeprops {

using shapenear::Box;
using shapenear::Tri;

inline constexpr int kBlock = 8;  // a heap's cells in one cluster, each way

inline void Add(std::vector<Tri>& out, const float* a, const float* b, const float* c, const float* way, bool sheet) {
    nearfaces::Face f;
    for (int i = 0; i < 3; ++i)
        f.p[0][i] = a[i], f.p[1][i] = b[i], f.p[2][i] = c[i];
    if (!nearfaces::WayOut(f))
        return;
    const bool turned = nearfaces::Dot(f.n, way) < 0.0f;
    Tri t;
    for (int i = 0; i < 3; ++i)
        t.p[0][i] = a[i], t.p[1][i] = turned ? c[i] : b[i], t.p[2][i] = turned ? b[i] : c[i];
    t.behind = sheet ? shapenear::kSheet : shapenear::kSolid;
    out.push_back(t);
}
inline void Four(std::vector<Tri>& out, const float (&q)[4][3], const float* way, bool sheet) {
    Add(out, q[0], q[1], q[2], way, sheet), Add(out, q[0], q[2], q[3], way, sheet);
}
// A rectangle on side `side` (its axis twice, one more: the high one) of a box, from lo to hi across it.
inline void Plate(std::vector<Tri>& out, int side, float at, const float* lo, const float* hi, bool sheet) {
    const int i = side >> 1, a = i == 0 ? 1 : 0, c = i == 2 ? 1 : 2;
    float q[4][3], way[3] = {};
    way[i] = side & 1 ? 1.0f : -1.0f;
    for (int k = 0; k < 4; ++k)
        q[k][i] = at, q[k][a] = k == 1 || k == 2 ? hi[a] : lo[a], q[k][c] = k >= 2 ? hi[c] : lo[c];
    Four(out, q, way, sheet);
}

inline int Clusters(const solidprops::data::Part& p) {
    if (p.kind != solidprops::kHeights)
        return p.kind == solidprops::kNone ? 0 : 1;
    const solidprops::data::Grid& g = solidprops::data::kGrids[p.from];
    return ((g.nx + kBlock - 1) / kBlock) * ((g.nz + kBlock - 1) / kBlock);
}

inline void Make(const solidprops::data::Part& p, int cluster, std::vector<Tri>& out) {
    using namespace solidprops;
    const Box3 b = BoxOf(p);
    if (p.kind == kBox) {
        for (int s = 0; s < 6; ++s)
            Plate(out, s, s & 1 ? b.hi[s >> 1] : b.lo[s >> 1], b.lo, b.hi, false);
    } else if (p.kind == kPanels) {
        for (int n = 0; n < p.how; ++n) {
            const uint32_t v = data::kPanels[p.from + n];
            const int side = v & 7, i = side >> 1, a = i == 0 ? 1 : 0, c = i == 2 ? 1 : 2;
            const float inset = static_cast<float>((v >> 3) & 0x1FFF) * 0.001f, sa = (b.hi[a] - b.lo[a]) / 14.0f, sc = (b.hi[c] - b.lo[c]) / 14.0f;
            float lo[3] = {}, hi[3] = {};
            lo[a] = b.lo[a] + sa * static_cast<float>((v >> 16) & 15), hi[a] = b.lo[a] + sa * static_cast<float>((v >> 20) & 15);
            lo[c] = b.lo[c] + sc * static_cast<float>((v >> 24) & 15), hi[c] = b.lo[c] + sc * static_cast<float>(v >> 28);
            Plate(out, side, side & 1 ? b.hi[i] - inset : b.lo[i] + inset, lo, hi, true);
        }
    } else if (p.kind == kBarrel) {
        constexpr int kSides = 24;
        const int k = p.how & 3, u = k == 0 ? 1 : 0, v = k == 2 ? 1 : 2;
        const float mu = (b.lo[u] + b.hi[u]) * 0.5f, mv = (b.lo[v] + b.hi[v]) * 0.5f, ru = (b.hi[u] - b.lo[u]) * 0.5f * 1.0043f, rv = (b.hi[v] - b.lo[v]) * 0.5f * 1.0043f;
        const bool closed = (p.how & 12) == 12;
        const auto at = [&](int s, bool high, float* q) {
            const float t = 6.2831853f * static_cast<float>(s % kSides) / kSides;
            q[k] = high ? b.hi[k] : b.lo[k], q[u] = mu + ru * std::cos(t), q[v] = mv + rv * std::sin(t);
        };
        for (int s = 0; s < kSides; ++s) {
            float q[4][3], way[3] = {};
            at(s, false, q[0]), at(s + 1, false, q[1]), at(s + 1, true, q[2]), at(s, true, q[3]);
            way[u] = q[0][u] + q[1][u] - 2.0f * mu, way[v] = q[0][v] + q[1][v] - 2.0f * mv;
            Four(out, q, way, !closed);
            for (int e = 0; e < 2; ++e)
                if (p.how & (4 << e)) {
                    float mid[3], end[3] = {};
                    mid[k] = e ? b.hi[k] : b.lo[k], mid[u] = mu, mid[v] = mv, end[k] = e ? 1.0f : -1.0f;
                    Add(out, mid, q[e ? 3 : 0], q[e ? 2 : 1], end, !closed);
                }
        }
    } else if (p.kind == kHeights) {
        // Each cell four faces round its middle; where there's nothing beside it, its side down to the floor.
        const data::Grid& g = data::kGrids[p.from];
        const int across = (g.nx + kBlock - 1) / kBlock, x0 = cluster % across * kBlock, z0 = cluster / across * kBlock;
        const float dx = (b.hi[0] - b.lo[0]) / g.nx, dz = (b.hi[2] - b.lo[2]) / g.nz, dy = (b.hi[1] - b.lo[1]) / 254.0f;
        const auto cell = [&](int x, int z) { return x < 0 || z < 0 || x >= g.nx || z >= g.nz ? 255 : static_cast<int>(data::kCells[g.cell + z * g.nx + x]); };
        const auto corner = [&](int x, int z, float* q) {  // between the cells x - 1 and x, z - 1 and z
            int n = 0, sum = 0;
            for (int k = 0; k < 4; ++k)
                if (const int c = cell(x - (k & 1), z - (k >> 1)); c != 255)
                    ++n, sum += c;
            q[0] = b.lo[0] + dx * x, q[2] = b.lo[2] + dz * z, q[1] = b.lo[1] + dy * (n ? static_cast<float>(sum) / n : 0.0f);
        };
        static constexpr int kRound[5][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {0, 0}}, kBeyond[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        const float up[3] = {0.0f, 1.0f, 0.0f};
        for (int z = z0; z < std::min<int>(z0 + kBlock, g.nz); ++z)
            for (int x = x0; x < std::min<int>(x0 + kBlock, g.nx); ++x) {
                const int own = cell(x, z);
                if (own == 255)
                    continue;
                const float mid[3] = {b.lo[0] + dx * (x + 0.5f), b.lo[1] + dy * own, b.lo[2] + dz * (z + 0.5f)};
                for (int k = 0; k < 4; ++k) {
                    float q[4][3];
                    corner(x + kRound[k][0], z + kRound[k][1], q[0]), corner(x + kRound[k + 1][0], z + kRound[k + 1][1], q[1]);
                    Add(out, mid, q[0], q[1], up, false);
                    if (cell(x + kBeyond[k][0], z + kBeyond[k][1]) != 255)
                        continue;
                    for (int i = 0; i < 3; ++i)
                        q[2][i] = q[1][i], q[3][i] = q[0][i];
                    q[2][1] = q[3][1] = b.lo[1];
                    const float way[3] = {static_cast<float>(kBeyond[k][0]), 0.0f, static_cast<float>(kBeyond[k][1])};
                    Four(out, q, way, false);
                }
            }
    }
}

// For shapenear::Finder::Props: the kind is the part's number. cluster under 0: how many, and round all of it.
inline int Of(int kind, int cluster, std::vector<Tri>& out, Box& all) {
    const solidprops::data::Part& p = solidprops::data::kParts[kind];
    if (cluster < 0) {
        const solidprops::Box3 b = solidprops::BoxOf(p);
        all = Box{};
        all.Take(b.lo), all.Take(b.hi);
        return Clusters(p);
    }
    Make(p, cluster, out);
    return 0;
}

// ---- A piece he's in himself ----
// The game's physics doesn't know these pieces, so they don't stop him: lying down he crawls straight through a crate. They stopped his hand all the same (filmed 2026-12-24): it stayed behind at the
// near side, up to 1.2 m off, and then lay in the crate for 10 s, for no way round is looked for while his own shoulder is in something. What lets him in lets his hands in: from when a shoulder of
// his is in a piece it isn't there for them, till he and they are out of it; or he alone, for so long: then it's there again, and a hand still in it begins anew on his side of it.
inline constexpr unsigned long long kOutForMs = 700;
inline constexpr float kHeIn = 0.01f, kHeOut = 0.03f, kHandOut = 0.12f;  // so far in from its sides he's in; out by so much again; a hand's palm by so much
struct Him {
    bool have[2] = {};                       // (left, right) these known now
    float shoulder[2][3] = {}, palm[2][3] = {};  // the world; the palms as tracked
};
class In {
public:
    // One of the pieces near him this time. True: it isn't there for his hands.
    bool Is(uint64_t id, const solidprops::Thing& t, const Him& him, unsigned long long now) {
        One* one = nullptr;
        for (One& o : of_)
            if (o.id == id && o.at && now - o.at < 2000)
                one = &o;
        bool he = false;
        for (int s = 0; s < 2; ++s)
            he = he || (him.have[s] && solidprops::Holds(t, him.shoulder[s], one ? -kHeOut : kHeIn));
        if (!he && !one)
            return false;
        if (!one) {
            one = &of_[0];
            for (One& o : of_)
                if (o.at < one->at)
                    one = &o;
            *one = One{};
            one->id = id;
        }
        one->at = now;
        if (he) {
            one->he = now;
            return true;
        }
        bool hand[2];
        for (int s = 0; s < 2; ++s)
            hand[s] = him.have[s] && solidprops::Holds(t, him.palm[s], -kHandOut);
        if ((hand[0] || hand[1]) && now - one->he < kOutForMs)
            return true;
        for (int s = 0; s < 2; ++s)
            anew_[s] = anew_[s] || hand[s];
        *one = One{};
        return false;
    }
    // Once: a piece is there again and that hand still in it.
    bool Anew(int side) {
        const bool was = anew_[side];
        anew_[side] = false;
        return was;
    }
    int Count(unsigned long long now) const {
        int n = 0;
        for (const One& o : of_)
            n += o.at && now - o.at < 2000;
        return n;
    }

private:
    struct One {
        uint64_t id = 0;
        unsigned long long at = 0, he = 0;  // last asked for; he was last in it
    };
    One of_[12];
    bool anew_[2] = {};
};

}  // namespace shapeprops
