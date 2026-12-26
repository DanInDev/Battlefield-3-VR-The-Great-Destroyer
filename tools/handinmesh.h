// A posed glove against a gun's own mesh, exactly, for the tests of the fitted hands: how deep the glove's skin goes into the gun, and the other way how
// deep the gun's surface goes into the glove (a bar through a finger shows only there: the glove's skin is all round it). In or out is told by the winding
// number (how many times the other's surface goes round a place: right for the meshes as drawn, open at a wrist, split along a seam, pieces overlapping),
// how deep by the way to its nearest triangle with its front in the air. The gloves: the Marines' (the hands' dump, mesh_13755_15051_*) and Dima's (his
// gloves' and his fingers' draws, gamesounds --mesh's arms1p_rus_mesh), or Blackburn's bare hands (the arms' dump, mesh_18108_16053_*), their openings
// shut; the left, or the right itself, which is drawn from the left's tables mirrored but is not the left's mesh mirrored (a vertex up to 5 mm from it:
// docs/research/left-hand-like-right.md). Header only; each test includes it once.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "../src/barehold.h"
#include "../src/handpose.h"
#include "meshdump.h"

namespace handinmesh {

inline void Less(const float* a, const float* b, float* o) { o[0] = a[0] - b[0], o[1] = a[1] - b[1], o[2] = a[2] - b[2]; }

// The squared distance from p to the triangle a b c: to its plane where p stands over it, else to its nearest edge.
inline float ToTriangle2(const float* p, const float* a, const float* b, const float* c) {
    float ab[3], ac[3], n[3], ap[3];
    Less(b, a, ab), Less(c, a, ac), Less(p, a, ap);
    meshdump::Cross(ab, ac, n);
    const float n2 = meshdump::Dot(n, n);
    const float* corner[3] = {a, b, c};
    bool over = n2 > 1e-20f;
    float best = 1e9f;
    for (int k = 0; k < 3; ++k) {
        const float *u = corner[k], *v = corner[(k + 1) % 3];
        float e[3], w[3], x[3];
        Less(v, u, e), Less(p, u, w);
        meshdump::Cross(n, e, x);
        if (meshdump::Dot(x, w) < 0.0f)
            over = false;
        const float e2 = meshdump::Dot(e, e), t = e2 > 0.0f ? std::clamp(meshdump::Dot(w, e) / e2, 0.0f, 1.0f) : 0.0f;
        float d2 = 0.0f;
        for (int i = 0; i < 3; ++i)
            d2 += (w[i] - t * e[i]) * (w[i] - t * e[i]);
        best = std::min(best, d2);
    }
    if (over) {
        const float h = meshdump::Dot(n, ap);
        return std::min(best, h * h / n2);
    }
    return best;
}

// Triangles under a tree of boxes.
struct Surface {
    std::vector<float> p;     // nine a triangle
    std::vector<int> label;   // each triangle's: whose it is
    struct Node {
        float lo[3], hi[3];
        int left = -1, right = -1, first = 0, count = 0;
        float centre[3] = {}, normal[3] = {}, radius = 0.0f;  // their area-weighted middle, their area vectors' sum, how far they reach from it
    };
    std::vector<Node> nodes;
    float sign = 1.0f;  // which way round its triangles are

    size_t Count() const { return label.size(); }
    const float* Tri(size_t t) const { return &p[t * 9]; }
    void Add(const float* a, const float* b, const float* c, int l) {
        p.insert(p.end(), a, a + 3), p.insert(p.end(), b, b + 3), p.insert(p.end(), c, c + 3);
        label.push_back(l);
    }
    void Build() {
        nodes.clear();
        if (label.empty())
            return;
        std::vector<int> order(label.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = static_cast<int>(i);
        Split(order, 0, static_cast<int>(order.size()));
        std::vector<float> q(p.size());
        std::vector<int> l(label.size());
        for (size_t i = 0; i < order.size(); ++i)
            std::memcpy(&q[i * 9], Tri(static_cast<size_t>(order[i])), 36), l[i] = label[static_cast<size_t>(order[i])];
        p.swap(q), label.swap(l);
        double volume = 0.0;
        for (Node& n : nodes)
            Moments(n);
        for (size_t t = 0; t < Count(); ++t) {
            float a[3], b[3], d[3], c[3];
            Less(Tri(t), nodes[0].centre, a), Less(Tri(t) + 3, nodes[0].centre, b), Less(Tri(t) + 6, nodes[0].centre, d);
            meshdump::Cross(b, d, c);
            volume += meshdump::Dot(a, c);
        }
        sign = volume < 0.0 ? -1.0f : 1.0f;
    }
    // The distance to the nearest triangle (metres), farthest if none is within it; which: that triangle.
    float Nearest(const float* q, float farthest, int* which = nullptr) const {
        if (which)
            *which = -1;
        float best = farthest * farthest;
        int stack[96], top = 0;
        if (!nodes.empty())
            stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            if (Off2(n, q) >= best)
                continue;
            if (n.left >= 0) {
                const bool leftFirst = Off2(nodes[static_cast<size_t>(n.left)], q) < Off2(nodes[static_cast<size_t>(n.right)], q);
                stack[top++] = leftFirst ? n.right : n.left, stack[top++] = leftFirst ? n.left : n.right;
                continue;
            }
            for (int i = n.first; i < n.first + n.count; ++i) {
                const float* t = Tri(static_cast<size_t>(i));
                const float d = ToTriangle2(q, t, t + 3, t + 6);
                if (d < best) {
                    best = d;
                    if (which)
                        *which = i;
                }
            }
        }
        return std::sqrt(best);
    }
    // How many times the surface goes round q (1 inside a closed one), far groups by their area vectors.
    double Winding(const float* q) const {
        double w = 0.0;
        int stack[96], top = 0;
        if (!nodes.empty())
            stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            float d[3];
            Less(n.centre, q, d);
            const float d2 = meshdump::Dot(d, d);
            if (d2 > 9.0f * n.radius * n.radius && d2 > 1e-12f)
                w += meshdump::Dot(d, n.normal) / (static_cast<double>(d2) * std::sqrt(static_cast<double>(d2)));
            else if (n.left >= 0)
                stack[top++] = n.left, stack[top++] = n.right;
            else
                for (int i = n.first; i < n.first + n.count; ++i)
                    w += SolidAngle(q, Tri(static_cast<size_t>(i)));
        }
        return sign * w / (4.0 * 3.14159265358979);
    }
    bool In(const float* q) const { return !nodes.empty() && Off2(nodes[0], q) <= 0.0f && Winding(q) > 0.5; }

private:
    int Split(std::vector<int>& order, int from, int to) {
        const int me = static_cast<int>(nodes.size());
        nodes.push_back({});
        Node n;
        n.first = from, n.count = to - from;
        float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};  // (the triangles' middles')
        for (int k = 0; k < 3; ++k)
            n.lo[k] = 1e9f, n.hi[k] = -1e9f;
        for (int i = from; i < to; ++i) {
            const float* t = Tri(static_cast<size_t>(order[static_cast<size_t>(i)]));
            for (int k = 0; k < 3; ++k) {
                n.lo[k] = std::min({n.lo[k], t[k], t[3 + k], t[6 + k]}), n.hi[k] = std::max({n.hi[k], t[k], t[3 + k], t[6 + k]});
                const float middle = t[k] + t[3 + k] + t[6 + k];
                lo[k] = std::min(lo[k], middle), hi[k] = std::max(hi[k], middle);
            }
        }
        int axis = 0;
        for (int k = 1; k < 3; ++k)
            if (hi[k] - lo[k] > hi[axis] - lo[axis])
                axis = k;
        if (to - from > 4 && hi[axis] - lo[axis] > 1e-7f) {
            const int mid = (from + to) / 2;
            std::nth_element(order.begin() + from, order.begin() + mid, order.begin() + to, [&](int a, int b) {
                const float *x = Tri(static_cast<size_t>(a)), *y = Tri(static_cast<size_t>(b));
                return x[axis] + x[3 + axis] + x[6 + axis] < y[axis] + y[3 + axis] + y[6 + axis];
            });
            n.left = Split(order, from, mid), n.right = Split(order, mid, to);
        }
        nodes[static_cast<size_t>(me)] = n;
        return me;
    }
    void Moments(Node& n) const {
        double area = 0.0, middle[3] = {}, sum[3] = {};
        for (int i = n.first; i < n.first + n.count; ++i) {
            const float* t = Tri(static_cast<size_t>(i));
            float e1[3], e2[3], x[3];
            Less(t + 3, t, e1), Less(t + 6, t, e2), meshdump::Cross(e1, e2, x);
            const double a = 0.5 * std::sqrt(static_cast<double>(meshdump::Dot(x, x)));
            area += a;
            for (int k = 0; k < 3; ++k)
                middle[k] += a * (t[k] + t[3 + k] + t[6 + k]) / 3.0, sum[k] += 0.5 * x[k];
        }
        float far2 = 0.0f;
        for (int k = 0; k < 3; ++k)
            n.centre[k] = area > 0.0 ? static_cast<float>(middle[k] / area) : 0.5f * (n.lo[k] + n.hi[k]), n.normal[k] = static_cast<float>(sum[k]);
        for (int i = n.first; i < n.first + n.count; ++i)
            for (int v = 0; v < 3; ++v) {
                float d[3];
                Less(Tri(static_cast<size_t>(i)) + v * 3, n.centre, d);
                far2 = std::max(far2, meshdump::Dot(d, d));
            }
        n.radius = std::sqrt(far2);
    }
    static float Off2(const Node& n, const float* q) {
        float s = 0.0f;
        for (int k = 0; k < 3; ++k) {
            const float e = std::max({n.lo[k] - q[k], 0.0f, q[k] - n.hi[k]});
            s += e * e;
        }
        return s;
    }
    static double SolidAngle(const float* q, const float* t) {
        double a[3], b[3], c[3];
        for (int k = 0; k < 3; ++k)
            a[k] = t[k] - q[k], b[k] = t[3 + k] - q[k], c[k] = t[6 + k] - q[k];
        const double la = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), lb = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]),
                     lc = std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
        const double det = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
        const double ab = a[0] * b[0] + a[1] * b[1] + a[2] * b[2], bc = b[0] * c[0] + b[1] * c[1] + b[2] * c[2], ca = c[0] * a[0] + c[1] * a[1] + c[2] * a[2];
        return 2.0 * std::atan2(det, la * lb * lc + ab * lc + bc * la + ca * lb);
    }
};

// The triangles of s with their front in the air anywhere (a piece's face inside another piece is no way out), but the labels from skip on.
inline Surface InTheAir(const Surface& s, int skip = 1 << 30) {
    Surface out;
    for (size_t t = 0; t < s.Count(); ++t) {
        const float* a = s.Tri(t);
        float e1[3], e2[3], n[3];
        Less(a + 3, a, e1), Less(a + 6, a, e2), meshdump::Cross(e1, e2, n);
        const float length = std::sqrt(meshdump::Dot(n, n));
        if (length < 1e-12f || s.label[t] >= skip)
            continue;
        const float span = std::sqrt(std::max(meshdump::Dot(e1, e1), meshdump::Dot(e2, e2)));
        const int steps = std::clamp(static_cast<int>(span / 0.004f) + 1, 1, 12);
        bool bare = false;
        for (int i = 0; i < steps && !bare; ++i)
            for (int j = 0; i + j < steps && !bare; ++j) {
                float q[3];
                for (int k = 0; k < 3; ++k)
                    q[k] = a[k] + (e1[k] * (static_cast<float>(i) + 1.0f / 3) + e2[k] * (static_cast<float>(j) + 1.0f / 3)) / static_cast<float>(steps) + s.sign * n[k] / length * 0.0003f;
                bare = s.Winding(q) < 0.5;
            }
        if (bare)
            out.Add(a, a + 3, a + 6, s.label[t]);
    }
    out.Build();
    return out;
}

// A glove: a left hand's skin in the gloves' bind space, each triangle's part (0 the thumb .. 4 the little finger, 5 the palm, 6 the cuff), its openings.
// The right glove: the left hand it is the mirror image of, its own vertices mirrored, each bone its twin on the left (Pose mirrors it back).
constexpr int kPalmPart = 5, kCuffPart = 6, kShut = 100;  // (kShut + the part: a lid over an opening, no skin)
inline const char* const kPartName[7] = {"thumb", "index", "middle", "ring", "little", "palm", "cuff"};
struct Glove {
    std::vector<meshdump::GloveVertex> v;
    std::vector<int> tris, part;         // part: each vertex's
    std::vector<std::vector<int>> open;  // each opening's corners, wound so a fan on them faces as the skin does
    std::vector<int> from;               // which vertex of the game's each is: its draw (0, his fingers' 1) * 65536 + its number there
    int draws = 0;
};
// Each vertex's part, and the skin's openings (its vertices at one place taken as one).
inline void Finish(Glove& g) {
    for (const meshdump::GloveVertex& v : g.v) {
        int best = 0;
        for (int s = 1; s < 4; ++s)
            if (v.weight[s] > v.weight[best])
                best = s;
        const int b = v.bone[best];
        g.part.push_back(v.finger >= 0 ? v.finger : v.finger == -1 && b != 0 && b != 4 && b != 5 ? kPalmPart : kCuffPart);
    }
    std::map<std::array<int, 3>, int> at;
    std::vector<int> weld;
    for (size_t i = 0; i < g.v.size(); ++i) {
        const float* p = g.v[i].pos;
        weld.push_back(at.insert({{static_cast<int>(std::lround(p[0] * 5e4f)), static_cast<int>(std::lround(p[1] * 5e4f)), static_cast<int>(std::lround(p[2] * 5e4f))},
                                  static_cast<int>(i)}).first->second);
    }
    std::map<std::pair<int, int>, int> edges;
    for (size_t t = 0; t + 2 < g.tris.size(); t += 3) {
        const int c[3] = {weld[static_cast<size_t>(g.tris[t])], weld[static_cast<size_t>(g.tris[t + 1])], weld[static_cast<size_t>(g.tris[t + 2])]};
        if (c[0] != c[1] && c[1] != c[2] && c[0] != c[2])
            for (int k = 0; k < 3; ++k)
                ++edges[{c[k], c[(k + 1) % 3]}];
    }
    std::multimap<int, int> lone;  // an edge run one way only, kept the other way round
    for (const auto& e : edges) {
        const auto back = edges.find({e.first.second, e.first.first});
        for (int k = back == edges.end() ? 0 : back->second; k < e.second; ++k)
            lone.insert({e.first.second, e.first.first});
    }
    while (!lone.empty()) {
        std::vector<int> loop;
        const int from = lone.begin()->first;
        for (auto next = lone.begin(); next != lone.end();) {
            loop.push_back(next->first);
            const int to = next->second;
            lone.erase(next);
            next = to == from ? lone.end() : lone.find(to);
        }
        if (loop.size() >= 3)
            g.open.push_back(loop);
    }
}
// One draw's hand, left or right: twin: the left glove's bone (0-22) of each bone its vertices say (by its skeleton's number where its dump has one),
// -1 none of this hand's.
inline bool LoadHand(const std::string& stem, int count, int first, const std::array<int, 256>& twin, bool right, Glove& g) {
    const auto vb = meshdump::ReadAll(stem + "vb0.bin"), ib = meshdump::ReadAll(stem + "ib.bin");
    std::ifstream text(stem + "dump.txt");
    std::vector<int> skeleton;
    size_t offset = 0;
    for (std::string line; std::getline(text, line);) {
        std::istringstream in(line);
        std::string w, a, b;
        int n = 0, stride = 0;
        in >> w >> n;
        if (w == "skeleton")
            for (int s; in >> s;)
                skeleton.push_back(s);
        else if (w == "vb")
            in >> a >> stride >> b >> offset;
    }
    if (vb.empty() || ib.size() < static_cast<size_t>(count + first) * 2)
        return false;
    std::map<int, int> index;
    for (int j = first; j + 2 < first + count; j += 3) {
        int corner[3];
        bool whole = true;
        for (int c = 0; c < 3; ++c) {
            uint16_t v;
            std::memcpy(&v, &ib[2 * static_cast<size_t>(j + c)], 2);
            auto it = index.find(v);
            if (it == index.end()) {
                const size_t at = offset + static_cast<size_t>(v) * meshdump::kStride;
                if (at + meshdump::kStride > vb.size())
                    return false;
                meshdump::GloveVertex x{};
                uint16_t h[3];
                std::memcpy(h, &vb[at], 6);
                int best = 0;
                for (int s = 0; s < 4; ++s) {
                    if (s < 3)
                        x.pos[s] = meshdump::Half(h[s]) * (right && s == 0 ? -1.0f : 1.0f);
                    x.weight[s] = vb[at + 12 + static_cast<size_t>(s)] / 255.0f;
                    const size_t entry = vb[at + 8 + static_cast<size_t>(s)];
                    const int bone = skeleton.empty() ? static_cast<int>(entry) : entry < skeleton.size() ? skeleton[entry] : -1;
                    x.bone[s] = bone >= 0 && bone < 256 && twin[static_cast<size_t>(bone)] >= 0 ? twin[static_cast<size_t>(bone)] : handpose::kBones;  // (kBones: none of this hand's)
                    if (x.weight[s] > x.weight[best])
                        best = s;
                }
                x.finger = x.bone[best] < handpose::kBones ? meshdump::kFinger[x.bone[best]] : -2;
                it = index.insert({v, static_cast<int>(g.v.size())}).first;
                g.v.push_back(x), g.from.push_back(g.draws * 65536 + v);
            }
            const meshdump::GloveVertex& x = g.v[static_cast<size_t>(it->second)];
            for (int s = 0; s < 4; ++s)
                whole = whole && !(x.weight[s] > 0.0f && x.bone[s] >= handpose::kBones);
            corner[c] = it->second;
        }
        if (whole && right)
            std::swap(corner[1], corner[2]);
        if (whole)
            g.tris.insert(g.tris.end(), corner, corner + 3);
    }
    ++g.draws;
    return !g.tris.empty();
}
// Each entry of the gloves' draw (0-22 the left's bones, 23-44 the right's) to its bone on the left glove, of one hand.
inline std::array<int, 256> TwinsOf(const int* entry, bool right) {
    std::array<int, 256> twin;
    twin.fill(-1);
    for (int e = right ? handpose::kRightFirst : 0; e < (right ? handpose::kRightFirst + handpose::kRightBones : handpose::kBones); ++e)
        twin[static_cast<size_t>(entry ? entry[e] : e)] = right ? handpose::kLeftOfRight[e - handpose::kRightFirst] : e;
    return twin;
}
inline bool LoadMarines(const std::string& build, Glove& g, bool right = false) {
    if (!LoadHand(build + "\\mesh_13755_15051_", meshdump::kGloveCount, meshdump::kGloveFirst, TwinsOf(nullptr, right), right, g))
        return false;
    Finish(g);
    return true;
}
// Dima's: his gloves' and his fingers' draws, each bone by its skeleton's number as the Marines' gloves' entry (src/dimaarms.h's kMarineGloves).
inline bool LoadDimas(const std::string& folder, Glove& g, bool right = false) {
    constexpr int kSkeleton[handpose::kBones + handpose::kRightBones] = {49, 50, 74, 65, 48, 47, 52, 53, 67, 68, 60, 58, 57, 63, 62, 70, 64, 73, 72, 69, 59, 54, 55,
                                                                         125, 140, 126, 141, 131, 130, 136, 135, 143, 123, 138, 137, 145, 146, 122, 142, 147, 133, 132, 127, 128, 121};
    for (const auto& d : {std::pair<int, int>{9684, 6759}, {4890, 16443}})
        if (!LoadHand(folder + "\\mesh_" + std::to_string(d.first) + "_" + std::to_string(d.second) + "_", d.first, d.second, TwinsOf(kSkeleton, right), right, g))
            return false;
    Finish(g);
    return true;
}

// Blackburn's bare hands (Semper Fidelis, The Great Destroyer: one draw of 52 bones, each drawn as the gloves' one that src/barehold.h gives it; the
// forearms' own are none of a hand's). Posed by a table without the glove's widening, as hands.cpp draws it on bare skin: handpose::SkinTable's.
inline bool LoadBare(const std::string& build, Glove& g, bool right = false) {
    std::array<int, 256> twin;
    twin.fill(-1);
    for (int b = 0; b < barehold::kBareBones; ++b) {
        const int e = barehold::kBareGlove[b];
        if (right ? e >= handpose::kRightFirst : e >= 0 && e < handpose::kBones)
            twin[static_cast<size_t>(b)] = right ? handpose::kLeftOfRight[e - handpose::kRightFirst] : e;
    }
    if (!LoadHand(build + "\\mesh_18108_16053_", 18108, 16053, twin, right, g))
        return false;
    Finish(g);
    return true;
}

// A glove posed by a hand's table and put on the gun by its hold (the gun's frame into the gloves' bind space), as the mod draws it: the left's, or the
// right's, its mirror image across the gun's middle. Closed, its openings' lids labelled past kShut.
struct Posed {
    Surface all, bare;
};
inline Posed Pose(const Glove& g, const float (*fingers)[12], const float* hold, bool mirrored) {
    std::vector<float> at(g.v.size() * 3);
    for (size_t i = 0; i < g.v.size(); ++i) {
        float sum[3] = {}, p[3];
        for (int s = 0; s < 4; ++s)
            if (g.v[i].weight[s] > 0.0f && g.v[i].bone[s] < handpose::kBones) {
                meshdump::Apply(fingers[g.v[i].bone[s]], g.v[i].pos, p);
                for (int k = 0; k < 3; ++k)
                    sum[k] += g.v[i].weight[s] * p[k];
            }
        for (int k = 0; k < 3; ++k)  // (the hold's inverse: a turn's transpose)
            at[i * 3 + static_cast<size_t>(k)] = hold[k] * (sum[0] - hold[3]) + hold[4 + k] * (sum[1] - hold[7]) + hold[8 + k] * (sum[2] - hold[11]);
        if (mirrored)
            at[i * 3] = -at[i * 3];
    }
    Posed out;
    for (size_t t = 0; t + 2 < g.tris.size(); t += 3) {
        const size_t a = static_cast<size_t>(g.tris[t]), b = static_cast<size_t>(g.tris[t + 1]), c = static_cast<size_t>(g.tris[t + 2]);
        out.all.Add(&at[a * 3], &at[b * 3], &at[c * 3], g.part[b] == g.part[c] ? g.part[b] : g.part[a]);
    }
    for (const std::vector<int>& loop : g.open) {
        float middle[3] = {};
        for (int i : loop)
            for (int k = 0; k < 3; ++k)
                middle[k] += at[static_cast<size_t>(i * 3 + k)] / static_cast<float>(loop.size());
        for (size_t k = 0; k < loop.size(); ++k)
            out.all.Add(&at[static_cast<size_t>(loop[k]) * 3], &at[static_cast<size_t>(loop[(k + 1) % loop.size()]) * 3], middle, kShut + g.part[static_cast<size_t>(loop[k])]);
    }
    out.all.Build();
    out.bare = InTheAir(out.all, kShut);
    return out;
}

// A gun's piece: its triangles, and those with their front in the air.
struct Piece {
    Surface all, bare;
};
inline Piece PieceOf(const meshdump::Mesh& m) {
    Piece out;
    for (size_t t = 0; t + 2 < m.tris.size(); t += 3)
        out.all.Add(&m.pos[static_cast<size_t>(m.tris[t]) * 3], &m.pos[static_cast<size_t>(m.tris[t + 1]) * 3], &m.pos[static_cast<size_t>(m.tris[t + 2]) * 3], 0);
    out.all.Build();
    out.bare = InTheAir(out.all);
    return out;
}

struct Depth {
    float skin[7] = {}, gun[7] = {};  // m, by the glove's part: its skin into the piece, the piece's surface into it
    float off[7] = {1, 1, 1, 1, 1, 1, 1};  // m: its skin's nearest to the piece (0 where it's in)
    float Most(int* part = nullptr) const {
        float most = 0.0f;
        for (int i = 0; i < 7; ++i)
            if (std::max(skin[i], gun[i]) > most) {
                most = std::max(skin[i], gun[i]);
                if (part)
                    *part = i;
            }
        return most;
    }
    void Add(const Depth& d) {
        for (int i = 0; i < 7; ++i)
            skin[i] = std::max(skin[i], d.skin[i]), gun[i] = std::max(gun[i], d.gun[i]), off[i] = std::min(off[i], d.off[i]);
    }
};
// Points over a triangle, step apart at the most: each corner, edge and the middle.
template <typename F>
void Over(const float* t, float step, F f) {
    float e1[3], e2[3], e3[3];
    Less(t + 3, t, e1), Less(t + 6, t, e2), Less(t + 6, t + 3, e3);
    const float span = std::sqrt(std::max({meshdump::Dot(e1, e1), meshdump::Dot(e2, e2), meshdump::Dot(e3, e3)}));
    const int steps = std::clamp(static_cast<int>(std::ceil(span / step)), 1, 400);
    for (int i = 0; i <= steps; ++i)
        for (int j = 0; i + j <= steps; ++j) {
            float q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = t[k] + (e1[k] * static_cast<float>(i) + e2[k] * static_cast<float>(j)) / static_cast<float>(steps);
            f(q);
        }
}
// The posed glove and the piece, the glove moved by move against it (what the lever it's on has gone, the piece staying: a turn and a move, the gun's
// frame into itself). step: how far apart the places looked at are (m); reach: how far the skin's nearest is looked for.
inline Depth Between(const Posed& hand, const Piece& piece, const float* move, float step = 0.002f, float reach = 0.004f) {
    Depth out;
    if (piece.all.nodes.empty() || hand.all.nodes.empty())
        return out;
    for (size_t t = 0; t < hand.all.Count(); ++t) {
        const int part = hand.all.label[t];
        if (part >= kShut)
            continue;
        Over(hand.all.Tri(t), step, [&](const float* q) {
            float p[3];
            meshdump::Apply(move, q, p);
            if (piece.all.In(p))
                out.skin[part] = std::max(out.skin[part], piece.bare.Nearest(p, 0.1f)), out.off[part] = 0.0f;
            else if (reach > 0.0f)
                out.off[part] = std::min(out.off[part], piece.all.Nearest(p, std::min(reach, out.off[part])));
        });
    }
    float back[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            back[i * 4 + j] = move[j * 4 + i];
        back[i * 4 + 3] = -(move[i] * move[3] + move[4 + i] * move[7] + move[8 + i] * move[11]);
    }
    const Surface::Node& box = hand.all.nodes[0];
    for (size_t t = 0; t < piece.bare.Count(); ++t) {
        float tri[9];
        bool apart = false;
        for (int v = 0; v < 3; ++v)
            meshdump::Apply(back, piece.bare.Tri(t) + v * 3, tri + v * 3);
        for (int k = 0; k < 3; ++k)
            apart = apart || std::max({tri[k], tri[3 + k], tri[6 + k]}) < box.lo[k] || std::min({tri[k], tri[3 + k], tri[6 + k]}) > box.hi[k];
        if (!apart)
            Over(tri, step, [&](const float* q) {
                int which = -1;
                if (!hand.all.In(q))
                    return;
                const float d = hand.bare.Nearest(q, 0.1f, &which);
                const int part = which >= 0 ? hand.bare.label[static_cast<size_t>(which)] : kCuffPart;
                out.gun[part] = std::max(out.gun[part], d);
            });
    }
    return out;
}

}  // namespace handinmesh
