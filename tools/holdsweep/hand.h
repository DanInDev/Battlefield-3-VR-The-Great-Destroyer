#pragma once
// The hand that's drawn: the Marines' left glove (the gloves' dump) or Dima's left hand (his gloves' and fingers' draws), its sets, its skin welded and
// its openings closed (so inside is inside: the glove as made is open at the wrist and split along its seams), and posed by a table.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "handinmesh.h"
#include "meshdump.h"
#include "refit.h"
#include "surface.h"

using meshdump::GloveVertex;

constexpr int kSets = 22;  // 0 the palm, 1 + finger * 4 + part (0 its knuckle's skin on the palm, 1-3 its parts from the palm out), 21 the cuff
inline const char* const kSetName[kSets] = {"palm",     "thumb-k",  "thumb-1", "thumb-2", "thumb-3", "index-k",  "index-1",  "index-2",  "index-3",  "middle-k", "middle-1",
                                            "middle-2", "middle-3", "ring-k",  "ring-1",  "ring-2",  "ring-3",   "little-k", "little-1", "little-2", "little-3", "cuff"};
inline const char* const kFingerName[5] = {"thumb", "index", "middle", "ring", "little"};
inline int FingerOfSet(int set) { return set >= 1 && set <= 20 ? (set - 1) / 4 : -1; }

constexpr int kHands = 6;  // the Marines' gloves, Dima's hands, Blackburn's bare hands: the left and the right of each

struct HandMesh {
    std::string name;
    int side = 0;             // 0 a left hand, 1 a right one: its own skin, made the left hand it is the mirror image of (handinmesh.h)
    bool Of(int s) const { return side == s; }
    std::vector<GloveVertex> v;
    std::vector<int> tris;    // corners, three a triangle
    std::vector<int> setOf;   // each vertex's set
    std::vector<int> triSet;  // each triangle's
    std::vector<int> weld;    // each vertex's first at the same place
    std::vector<std::vector<int>> openings;  // the welded skin's open loops, corner after corner, wound so a fan on them faces as the skin does
    std::vector<int> from;    // each vertex's of the game's (handinmesh.h's Glove)
    std::vector<uint8_t> fits;  // each vertex: by magfit's own sets (its first line's): 1 the palm, 2 + finger * 3 + (part - 1); 0 none
};

// The open loops of these triangles of its welded skin, corner after corner, wound so a fan on them faces as the skin does.
inline std::vector<std::vector<int>> OpenLoops(const HandMesh& h, const std::vector<int>& tris) {
    std::map<std::pair<int, int>, int> edge;
    for (size_t t = 0; t + 2 < tris.size(); t += 3) {
        int c[3];
        for (int k = 0; k < 3; ++k)
            c[k] = h.weld[static_cast<size_t>(tris[t + static_cast<size_t>(k)])];
        if (c[0] == c[1] || c[1] == c[2] || c[0] == c[2])
            continue;
        for (int k = 0; k < 3; ++k)
            ++edge[{c[k], c[(k + 1) % 3]}];
    }
    std::multimap<int, int> open;  // an edge run one way only, kept the other way round (the fan's)
    for (const auto& e : edge) {
        const auto back = edge.find({e.first.second, e.first.first});
        const int left = e.second - (back == edge.end() ? 0 : back->second);
        for (int k = 0; k < left; ++k)
            open.insert({e.first.second, e.first.first});
    }
    std::vector<std::vector<int>> loops;
    while (!open.empty()) {
        std::vector<int> loop;
        auto it = open.begin();
        const int from = it->first;
        int at = it->second;
        loop.push_back(from);
        open.erase(it);
        bool closed = at == from;
        while (!closed) {
            const auto next = open.find(at);
            if (next == open.end())
                break;
            loop.push_back(at);
            at = next->second;
            open.erase(next);
            closed = at == from;
        }
        if (loop.size() >= 3)
            loops.push_back(loop);  // (one that never closes is shut across its ends: the fan does it)
    }
    return loops;
}

// Its sets, its weld and its openings.
inline void Finish(HandMesh& h) {
    h.setOf.assign(h.v.size(), 21);
    const refit::Sets sets = refit::Split(h.v);
    for (int i : sets.palm)
        h.setOf[static_cast<size_t>(i)] = 0;
    for (int f = 0; f < 5; ++f)
        for (int s = 0; s < 4; ++s)
            for (int i : sets.part[f][s])
                h.setOf[static_cast<size_t>(i)] = 1 + f * 4 + s;
    h.triSet.resize(h.tris.size() / 3);
    for (size_t t = 0; t < h.triSet.size(); ++t) {
        const int a = h.setOf[static_cast<size_t>(h.tris[t * 3])], b = h.setOf[static_cast<size_t>(h.tris[t * 3 + 1])], d = h.setOf[static_cast<size_t>(h.tris[t * 3 + 2])];
        h.triSet[t] = b == d ? b : a;
    }
    // magfit's own sets (its header's first line): each finger part without its skin by the joint before it.
    h.fits.assign(h.v.size(), 0);
    float joints[5][4][3];
    handpose::Joints(joints);
    for (size_t i = 0; i < h.v.size(); ++i) {
        if (h.setOf[i] == 0)
            h.fits[i] = 1;
        const int f = h.v[i].finger;
        if (f < 0)
            continue;
        int best = 0;
        for (int s = 1; s < 4; ++s)
            if (h.v[i].weight[s] > h.v[i].weight[best])
                best = s;
        const int b = h.v[i].bone[best];
        if (b < 0 || b >= handpose::kBones || refit::kDepth[b] < 1)
            continue;
        const int d = refit::kDepth[b];
        float e[3], a[3];
        Sub(h.v[i].pos, joints[f][d - 1], a), Sub(joints[f][d], joints[f][d - 1], e);
        const float margin = d >= 2 ? std::sqrt(Dot3(e, e)) * 0.35f : f == 0 ? 0.025f : 0.018f;
        if (std::sqrt(Dot3(a, a)) > margin)
            h.fits[i] = static_cast<uint8_t>(2 + f * 3 + (d - 1));
    }
    // Welded: the vertices at one place (to a fiftieth of a millimetre) and moved alike.
    h.weld.resize(h.v.size());
    std::map<std::array<int, 3>, int> cell;
    for (size_t i = 0; i < h.v.size(); ++i) {
        const std::array<int, 3> key{static_cast<int>(std::lround(h.v[i].pos[0] * 5e4f)), static_cast<int>(std::lround(h.v[i].pos[1] * 5e4f)), static_cast<int>(std::lround(h.v[i].pos[2] * 5e4f))};
        h.weld[i] = cell.insert({key, static_cast<int>(i)}).first->second;
    }
    h.openings = OpenLoops(h, h.tris);
}

// One of the six real hands (handinmesh.h's own loading: a right glove as the left hand it is the mirror image of, its own vertices).
inline const char* const kHandName[kHands] = {"marine-L", "marine-R", "dima-L", "dima-R", "bare-L", "bare-R"};
inline bool LoadHandOf(const std::string& gloves, const std::string& dimas, int which, HandMesh& h) {
    handinmesh::Glove g;
    const bool right = which % 2 == 1;
    const bool ok = which / 2 == 0 ? handinmesh::LoadMarines(gloves, g, right) : which / 2 == 1 ? handinmesh::LoadDimas(dimas, g, right) : handinmesh::LoadBare(gloves, g, right);
    if (!ok)
        return false;
    h.name = kHandName[which], h.side = which % 2;
    h.v = g.v, h.tris = g.tris, h.from = g.from;
    Finish(h);
    return true;
}

// The vertices posed by a table's bones, then put by place (the gloves' bind space into what's held's).
inline void PoseAll(const HandMesh& h, const float (*bones)[12], const float* place, std::vector<float>& out) {
    out.resize(h.v.size() * 3);
    for (size_t i = 0; i < h.v.size(); ++i)
        refit::Posed(h.v[i], bones, place, &out[i * 3]);
}

// The posed hand as a closed surface (its triangles, then a fan over each opening), and its triangles with their front in the air (how deep is told
// from these: not from a finger's skin under the glove's edge).
struct PosedHand {
    Surface all, bare;
    std::vector<float> at;
};
inline void BuildPosed(const HandMesh& h, const float (*bones)[12], const float* place, PosedHand& out) {
    PoseAll(h, bones, place, out.at);
    out.all = Surface{}, out.bare = Surface{};
    for (size_t t = 0; t + 2 < h.tris.size(); t += 3)
        out.all.Add(&out.at[static_cast<size_t>(h.tris[t]) * 3], &out.at[static_cast<size_t>(h.tris[t + 1]) * 3], &out.at[static_cast<size_t>(h.tris[t + 2]) * 3], h.triSet[t / 3]);
    for (const auto& loop : h.openings) {
        float mid[3] = {};
        std::map<int, int> votes;
        for (int i : loop) {
            for (int k = 0; k < 3; ++k)
                mid[k] += out.at[static_cast<size_t>(i) * 3 + static_cast<size_t>(k)] / static_cast<float>(loop.size());
            ++votes[h.setOf[static_cast<size_t>(i)]];
        }
        int set = 21, most = 0;
        for (const auto& w : votes)
            if (w.second > most)
                most = w.second, set = w.first;
        for (size_t k = 0; k < loop.size(); ++k)
            out.all.Add(&out.at[static_cast<size_t>(loop[k]) * 3], &out.at[static_cast<size_t>(loop[(k + 1) % loop.size()]) * 3], mid, set, 1);  // (tag 1: a cap, not skin)
    }
    out.all.Build();
    std::vector<uint8_t> bare(out.all.Count(), 0);
    ParallelFor(out.all.Count(), [&](size_t t) {
        const float* a = out.all.Tri(static_cast<int>(t));
        float e1[3], e2[3], n[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross3(e1, e2, n);
        const float len = std::sqrt(Dot3(n, n));
        if (len < 1e-12f || out.all.tag[t])
            return;
        for (int s = 0; s < 4 && !bare[t]; ++s) {
            const float u = s == 1 ? 0.6f : s == 2 ? 0.2f : s == 3 ? 0.2f : 1.0f / 3, v = s == 2 ? 0.6f : s == 1 ? 0.2f : s == 3 ? 0.2f : 1.0f / 3;
            float q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = a[k] + e1[k] * u + e2[k] * v + out.all.sign * n[k] / len * 0.0003f;
            bare[t] = out.all.Winding(q) < 0.5;
        }
    });
    for (size_t t = 0; t < out.all.Count(); ++t)
        if (bare[t]) {
            const float* a = out.all.Tri(static_cast<int>(t));
            out.bare.Add(a, a + 3, a + 6, out.all.label[t]);
        }
    out.bare.Build();
}
