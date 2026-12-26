#pragma once
// The M67 in a hand, measured on the game's own meshes (docs/research/grenade-hand.md), for tools/grenadefit.cpp (which fits grenaderows.h's numbers) and
// tools/grenadetest.cpp's q6, q7, q8 and q10 (which measure them again wherever the dumps are). What it reads, none of it in the repository:
//   - build\m67\mesh_7065_0_*: the M67's first-person mesh, its first LOD as gamesounds --mesh writes it (its bone 0 the body with its spoon, its fuze
//     and the cotter pin, its bone 1 the pull ring alone);
//   - build\m67\record.txt: the game's own hold (weapon.txt "grenadeprobe 3"), each frame's M67 and right hand on that hand's palm;
//   - the four hands it's held in: the Marines' gloves (the gloves' dump, build\mesh_13755_15051_*) and Dima's (build\gamemesh\arms1p_rus_mesh: his
//     gloves' and his fingers' draws), each one's left and right.
// Every hand is kept in the left glove's layout (its bones 0-22, the right's mirrored across x = 0 with each bone its twin's: handpose::LeftToRight), so one
// table poses them all; the M67 on a hand's palm goes into that layout with it (InLayout).
// How deep is told exactly: the hand's openings closed and the winding number for in or out, then the distance to the nearest triangle with its front in
// the air; the skin (points over its triangles) in the M67, and the M67's surface (points over its triangles) in the hand.

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../src/dimaarms.h"
#include "../src/grenadedraw.h"
#include "../src/grenaderows.h"
#include "../src/handpose.h"
#include "meshdump.h"

namespace grenadefit {

using meshdump::GloveVertex;

constexpr int kSets = 22;  // 0 the palm, 1 + finger * 4 + part (0 its skin over the knuckle, 1-3 its parts from the palm out), 21 the cuff (the forearm's)
inline const char* const kFingerName[5] = {"thumb", "index", "middle", "ring", "little"};
inline const char* const kSetName[kSets] = {"palm",     "thumb-k",  "thumb-1", "thumb-2", "thumb-3", "index-k",  "index-1",  "index-2",  "index-3",  "middle-k", "middle-1",
                                            "middle-2", "middle-3", "ring-k",  "ring-1",  "ring-2",  "ring-3",   "little-k", "little-1", "little-2", "little-3", "cuff"};
constexpr int kCuff = 21;
constexpr int SetOf(int finger, int part) { return 1 + finger * 4 + part; }

// ---------------------------------------------------------------- vectors, as grenadedraw.h's rows

inline void Sub(const float* a, const float* b, float* o) { o[0] = a[0] - b[0], o[1] = a[1] - b[1], o[2] = a[2] - b[2]; }
inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void Cross(const float* a, const float* b, float* o) {
    const float r[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    std::memcpy(o, r, 12);
}
inline float Length(const float* a) { return std::sqrt(Dot(a, a)); }
inline void Unit(float* v) {
    const float n = Length(v);
    if (n > 1e-12f)
        v[0] /= n, v[1] /= n, v[2] /= n;
}

inline int g_threads = 4;  // (the fitter's word "threads N")
template <typename F>
void ParallelFor(size_t n, F f) {
    const int threads = g_threads;
    if (n < 64 || threads <= 1) {
        for (size_t i = 0; i < n; ++i)
            f(i);
        return;
    }
    std::atomic<size_t> next{0};
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t)
        pool.emplace_back([&]() {
            for (;;) {
                const size_t from = next.fetch_add(32);
                if (from >= n)
                    return;
                for (size_t i = from; i < std::min(n, from + 32); ++i)
                    f(i);
            }
        });
    for (std::thread& t : pool)
        t.join();
}

// ---------------------------------------------------------------- triangles under a tree of boxes: the nearest, and how many times they go round a point

// The closest point on a triangle (Ericson); the squared distance.
inline float PointTriangle(const float* p, const float* a, const float* b, const float* c) {
    float ab[3], ac[3], ap[3], bp[3], cp[3];
    Sub(b, a, ab), Sub(c, a, ac), Sub(p, a, ap);
    auto to = [&](float v, float w) {
        float d[3];
        for (int k = 0; k < 3; ++k)
            d[k] = a[k] + ab[k] * v + ac[k] * w - p[k];
        return Dot(d, d);
    };
    const float d1 = Dot(ab, ap), d2 = Dot(ac, ap);
    if (d1 <= 0 && d2 <= 0)
        return to(0, 0);
    Sub(p, b, bp);
    const float d3 = Dot(ab, bp), d4 = Dot(ac, bp);
    if (d3 >= 0 && d4 <= d3)
        return to(1, 0);
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0)
        return to(d1 - d3 > 0 ? d1 / (d1 - d3) : 0.0f, 0);
    Sub(p, c, cp);
    const float d5 = Dot(ab, cp), d6 = Dot(ac, cp);
    if (d6 >= 0 && d5 <= d6)
        return to(0, 1);
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0)
        return to(0, d2 - d6 > 0 ? d2 / (d2 - d6) : 0.0f);
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) {
        const float den = (d4 - d3) + (d5 - d6), w = den > 0 ? (d4 - d3) / den : 0.0f;
        return to(1.0f - w, w);
    }
    const float den = va + vb + vc;
    return den > 0 ? to(vb / den, vc / den) : std::min({to(0, 0), to(1, 0), to(0, 1)});
}

struct Surface {
    std::vector<float> p;         // nine floats a triangle
    std::vector<int> label, tag;  // each triangle's: whose it is; 1 a cap over an opening (no skin there)
    struct Node {
        float lo[3], hi[3];
        int left = -1, right = -1, first = 0, count = 0;
        float centre[3] = {}, normal[3] = {}, radius = 0.0f;  // the triangles' middle, their area vectors' sum, how far they reach from it
    };
    std::vector<Node> nodes;
    float sign = 1.0f;  // 1: its triangles face out

    size_t Count() const { return label.size(); }
    const float* Tri(size_t t) const { return &p[t * 9]; }
    void Add(const float* a, const float* b, const float* c, int l, int g = 0) {
        p.insert(p.end(), a, a + 3), p.insert(p.end(), b, b + 3), p.insert(p.end(), c, c + 3);
        label.push_back(l), tag.push_back(g);
    }
    void Build() {
        nodes.clear();
        if (label.empty())
            return;
        std::vector<int> order(label.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = static_cast<int>(i);
        nodes.reserve(order.size() * 2);
        Split(order, 0, static_cast<int>(order.size()));
        std::vector<float> p2(p.size());
        std::vector<int> l2(label.size()), g2(label.size());
        for (size_t i = 0; i < order.size(); ++i) {
            std::memcpy(&p2[i * 9], Tri(static_cast<size_t>(order[i])), 36);
            l2[i] = label[static_cast<size_t>(order[i])], g2[i] = tag[static_cast<size_t>(order[i])];
        }
        p.swap(p2), label.swap(l2), tag.swap(g2);
        for (Node& n : nodes)
            Moments(n);
        double volume = 0.0;
        for (size_t t = 0; t < label.size(); ++t) {
            float a[3], b[3], d[3], c[3];
            Sub(Tri(t), nodes[0].centre, a), Sub(Tri(t) + 3, nodes[0].centre, b), Sub(Tri(t) + 6, nodes[0].centre, d);
            Cross(b, d, c);
            volume += Dot(a, c) / 6.0;
        }
        sign = volume < 0 ? -1.0f : 1.0f;
    }
    // The distance to the nearest triangle within farthest (farthest: none); tri: which.
    float Nearest(const float* q, float farthest, int* tri = nullptr) const {
        if (tri)
            *tri = -1;
        if (nodes.empty())
            return farthest;
        float best = farthest * farthest;
        int stack[128], top = 0;
        stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            if (BoxDistance2(n, q) >= best)
                continue;
            if (n.left < 0) {
                for (int i = n.first; i < n.first + n.count; ++i) {
                    const float* t = Tri(static_cast<size_t>(i));
                    const float d = PointTriangle(q, t, t + 3, t + 6);
                    if (d < best) {
                        best = d;
                        if (tri)
                            *tri = i;
                    }
                }
                continue;
            }
            const bool leftFirst = BoxDistance2(nodes[static_cast<size_t>(n.left)], q) < BoxDistance2(nodes[static_cast<size_t>(n.right)], q);
            stack[top++] = leftFirst ? n.right : n.left, stack[top++] = leftFirst ? n.left : n.right;
        }
        return std::sqrt(best);
    }
    // How many times the surface goes round q (1 inside a closed one; more than a half: in), far groups by their area vectors.
    double Winding(const float* q) const {
        double w = 0.0;
        int stack[128], top = 0;
        if (!nodes.empty())
            stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            float d[3];
            Sub(n.centre, q, d);
            const float d2 = Dot(d, d), reach = 3.0f * n.radius;
            if (d2 > reach * reach && d2 > 1e-12f) {
                w += Dot(d, n.normal) / (static_cast<double>(d2) * std::sqrt(static_cast<double>(d2)));
            } else if (n.left < 0) {
                for (int i = n.first; i < n.first + n.count; ++i)
                    w += SolidAngle(q, Tri(static_cast<size_t>(i)));
            } else {
                stack[top++] = n.left, stack[top++] = n.right;
            }
        }
        return sign * w / (4.0 * 3.14159265358979);
    }
    bool In(const float* q) const { return !nodes.empty() && BoxDistance2(nodes[0], q) <= 0.0f && Winding(q) > 0.5; }

private:
    static float BoxDistance2(const Node& n, const float* q) {
        float s = 0.0f;
        for (int k = 0; k < 3; ++k) {
            const float e = std::max(std::max(n.lo[k] - q[k], 0.0f), q[k] - n.hi[k]);
            s += e * e;
        }
        return s;
    }
    static double SolidAngle(const float* q, const float* t) {
        double a[3], b[3], c[3];
        for (int k = 0; k < 3; ++k)
            a[k] = t[k] - q[k], b[k] = t[3 + k] - q[k], c[k] = t[6 + k] - q[k];
        auto dot = [](const double* x, const double* y) { return x[0] * y[0] + x[1] * y[1] + x[2] * y[2]; };
        const double la = std::sqrt(dot(a, a)), lb = std::sqrt(dot(b, b)), lc = std::sqrt(dot(c, c));
        const double det = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
        return 2.0 * std::atan2(det, la * lb * lc + dot(a, b) * lc + dot(b, c) * la + dot(c, a) * lb);
    }
    int Split(std::vector<int>& order, int from, int to) {
        const int me = static_cast<int>(nodes.size());
        nodes.push_back({});
        Node n;
        float clo[3] = {1e9f, 1e9f, 1e9f}, chi[3] = {-1e9f, -1e9f, -1e9f};
        for (int k = 0; k < 3; ++k)
            n.lo[k] = 1e9f, n.hi[k] = -1e9f;
        for (int i = from; i < to; ++i) {
            const float* t = Tri(static_cast<size_t>(order[static_cast<size_t>(i)]));
            for (int k = 0; k < 3; ++k) {
                const float mid = (t[k] + t[3 + k] + t[6 + k]) / 3.0f;
                n.lo[k] = std::min({n.lo[k], t[k], t[3 + k], t[6 + k]}), n.hi[k] = std::max({n.hi[k], t[k], t[3 + k], t[6 + k]});
                clo[k] = std::min(clo[k], mid), chi[k] = std::max(chi[k], mid);
            }
        }
        n.first = from, n.count = to - from;
        int axis = 0;
        for (int k = 1; k < 3; ++k)
            if (chi[k] - clo[k] > chi[axis] - clo[axis])
                axis = k;
        if (to - from > 4 && chi[axis] - clo[axis] > 1e-7f) {
            const int mid = (from + to) / 2;
            std::nth_element(order.begin() + from, order.begin() + mid, order.begin() + to, [&](int a, int b) {
                const float* x = Tri(static_cast<size_t>(a));
                const float* y = Tri(static_cast<size_t>(b));
                return x[axis] + x[3 + axis] + x[6 + axis] < y[axis] + y[3 + axis] + y[6 + axis];
            });
            n.left = Split(order, from, mid);
            n.right = Split(order, mid, to);
        }
        nodes[static_cast<size_t>(me)] = n;
        return me;
    }
    void Moments(Node& n) {
        double area = 0.0, c[3] = {}, s[3] = {};
        for (int i = n.first; i < n.first + n.count; ++i) {
            const float* t = Tri(static_cast<size_t>(i));
            float e1[3], e2[3], x[3];
            Sub(t + 3, t, e1), Sub(t + 6, t, e2), Cross(e1, e2, x);
            const double a = 0.5 * std::sqrt(static_cast<double>(Dot(x, x)));
            area += a;
            for (int k = 0; k < 3; ++k)
                c[k] += a * (t[k] + t[3 + k] + t[6 + k]) / 3.0, s[k] += 0.5 * x[k];
        }
        float far2 = 0.0f;
        for (int k = 0; k < 3; ++k)
            n.centre[k] = area > 0 ? static_cast<float>(c[k] / area) : 0.5f * (n.lo[k] + n.hi[k]), n.normal[k] = static_cast<float>(s[k]);
        for (int i = n.first; i < n.first + n.count; ++i)
            for (int v = 0; v < 3; ++v) {
                float d[3];
                Sub(Tri(static_cast<size_t>(i)) + v * 3, n.centre, d);
                far2 = std::max(far2, Dot(d, d));
            }
        n.radius = std::sqrt(far2);
    }
};

// Its triangles with their front in the air (0.3 mm out of them nothing of the surface): how deep is told from these, not from a wall buried in it.
inline void Exposed(const Surface& all, Surface& bare) {
    std::vector<uint8_t> open(all.Count(), 0);
    ParallelFor(all.Count(), [&](size_t t) {
        const float* a = all.Tri(t);
        float e1[3], e2[3], n[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross(e1, e2, n);
        if (Length(n) < 1e-12f || all.tag[t])
            return;
        Unit(n);
        constexpr float kAt[4][2] = {{1.0f / 3, 1.0f / 3}, {0.6f, 0.2f}, {0.2f, 0.6f}, {0.2f, 0.2f}};
        for (const auto& uv : kAt) {
            float q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = a[k] + e1[k] * uv[0] + e2[k] * uv[1] + all.sign * n[k] * 0.0003f;
            if (all.Winding(q) < 0.5) {
                open[t] = 1;
                break;
            }
        }
    });
    bare = Surface{};
    for (size_t t = 0; t < all.Count(); ++t)
        if (open[t])
            bare.Add(all.Tri(t), all.Tri(t) + 3, all.Tri(t) + 6, all.label[t]);
    bare.Build();
}

// ---------------------------------------------------------------- the M67

enum Piece { kBody, kSpoon, kFuze, kPin, kRing, kPieces };
inline const char* const kPieceName[kPieces] = {"body", "spoon", "fuze", "cotter pin", "pull ring"};

struct M67 {
    std::vector<float> pos, normal;   // xyz a vertex, in its own bone's bind space
    std::vector<int> tris;            // corners, three a triangle, in the index buffer's order
    std::vector<uint8_t> piece;       // each triangle's
    float ringMiddle[3] = {}, ringNormal[3] = {}, ringOuter = 0.0f, ringHole = 0.0f, ringThick = 0.0f;  // the ring in its bone's bind space (m)
    float ringRest[12] = {};          // its bone on bone 0 with the pin in (the record's)
    Surface body, bodyBare;           // bone 0's pieces; those of its triangles with their front in the air
    Surface ring;                     // the ring, where ringRest has it on the body
    float centre[3] = {}, radius = 0.0f, offSphere = 0.0f;  // the body's sphere, and its skin's farthest from it
};

// A symmetric 3x3's eigenvectors (Jacobi), each a row of v, the least first.
inline void Eigen(double a[3][3], double values[3], double v[3][3]) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            v[i][j] = i == j;
    for (int sweep = 0; sweep < 40; ++sweep)
        for (int p = 0; p < 2; ++p)
            for (int q = p + 1; q < 3; ++q) {
                if (std::fabs(a[p][q]) < 1e-18)
                    continue;
                const double th = 0.5 * std::atan2(2 * a[p][q], a[q][q] - a[p][p]), c = std::cos(th), s = std::sin(th);
                for (int k = 0; k < 3; ++k) {
                    const double x = a[k][p], y = a[k][q];
                    a[k][p] = c * x - s * y, a[k][q] = s * x + c * y;
                }
                for (int k = 0; k < 3; ++k) {
                    const double x = a[p][k], y = a[q][k];
                    a[p][k] = c * x - s * y, a[q][k] = s * x + c * y;
                }
                for (int k = 0; k < 3; ++k) {
                    const double x = v[p][k], y = v[q][k];
                    v[p][k] = c * x - s * y, v[q][k] = s * x + c * y;
                }
            }
    int order[3] = {0, 1, 2};
    std::sort(order, order + 3, [&](int x, int y) { return a[x][x] < a[y][y]; });
    double out[3][3];
    for (int i = 0; i < 3; ++i) {
        values[i] = a[order[i]][order[i]];
        std::memcpy(out[i], v[order[i]], sizeof(out[i]));
    }
    std::memcpy(v, out, sizeof(out));
}

// The mesh from its dump (dir: the m67 folder). Its pieces are told by its connected parts: bone 1's is the ring; of bone 0's the largest by its triangles
// the body, then the spoon, the fuze and the cotter pin. False: not there, or not the mesh this was written for.
inline bool LoadM67(const std::string& dir, M67& m) {
    const auto vb = meshdump::ReadAll(dir + "\\mesh_7065_0_vb0.bin"), ib = meshdump::ReadAll(dir + "\\mesh_7065_0_ib.bin");
    constexpr int kCount = 7065;
    if (vb.empty() || ib.size() < kCount * 2)
        return false;
    std::vector<int> index(65536, -1), bone;
    for (int j = 0; j < kCount; ++j) {
        uint16_t i;
        std::memcpy(&i, &ib[static_cast<size_t>(j) * 2], 2);
        if ((static_cast<size_t>(i) + 1) * 48 > vb.size())
            return false;
        if (index[i] < 0) {
            const uint8_t* o = &vb[static_cast<size_t>(i) * 48];
            uint16_t h[3];
            std::memcpy(h, o, 6);
            index[i] = static_cast<int>(bone.size());
            for (uint16_t x : h)
                m.pos.push_back(meshdump::Half(x));
            bone.push_back(o[8]);
        }
        m.tris.push_back(index[i]);
    }
    // The connected pieces, welded by place.
    const size_t n = bone.size();
    std::vector<int> weld(n), root(n);
    std::map<std::array<int, 4>, int> cell;
    for (size_t i = 0; i < n; ++i) {
        const std::array<int, 4> key{static_cast<int>(std::lround(m.pos[i * 3] * 2e4f)), static_cast<int>(std::lround(m.pos[i * 3 + 1] * 2e4f)), static_cast<int>(std::lround(m.pos[i * 3 + 2] * 2e4f)), bone[i]};
        weld[i] = cell.insert({key, static_cast<int>(i)}).first->second;
        root[i] = static_cast<int>(i);
    }
    auto find = [&](int a) {
        while (root[static_cast<size_t>(a)] != a)
            a = root[static_cast<size_t>(a)] = root[static_cast<size_t>(root[static_cast<size_t>(a)])];
        return a;
    };
    for (size_t t = 0; t < m.tris.size(); t += 3)
        for (int c = 1; c < 3; ++c)
            root[static_cast<size_t>(find(weld[static_cast<size_t>(m.tris[t])]))] = find(weld[static_cast<size_t>(m.tris[t + static_cast<size_t>(c)])]);
    std::map<int, int> count;
    for (size_t t = 0; t < m.tris.size(); t += 3)
        ++count[find(weld[static_cast<size_t>(m.tris[t])])];
    std::vector<std::pair<int, int>> fixed;  // bone 0's, the most triangles first
    int ring = -1;
    for (const auto& c : count) {
        if (bone[static_cast<size_t>(c.first)] == 1)
            ring = c.first;
        else
            fixed.push_back({-c.second, c.first});
    }
    std::sort(fixed.begin(), fixed.end());
    if (ring < 0 || fixed.size() != 4)
        return false;
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        const int r = find(weld[static_cast<size_t>(m.tris[t])]);
        int which = kRing;
        for (int k = 0; k < 4; ++k)
            if (fixed[static_cast<size_t>(k)].second == r)
                which = k;
        m.piece.push_back(static_cast<uint8_t>(which));
    }
    // Smooth normals (by place), for the pictures.
    std::vector<float> sum(n * 3, 0.0f);
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        float e1[3], e2[3], x[3];
        const float* a = &m.pos[static_cast<size_t>(m.tris[t]) * 3];
        Sub(&m.pos[static_cast<size_t>(m.tris[t + 1]) * 3], a, e1), Sub(&m.pos[static_cast<size_t>(m.tris[t + 2]) * 3], a, e2), Cross(e1, e2, x);
        for (int c = 0; c < 3; ++c)
            for (int k = 0; k < 3; ++k)
                sum[static_cast<size_t>(weld[static_cast<size_t>(m.tris[t + static_cast<size_t>(c)])]) * 3 + static_cast<size_t>(k)] += x[k];
    }
    m.normal.resize(n * 3);
    for (size_t i = 0; i < n; ++i) {
        std::memcpy(&m.normal[i * 3], &sum[static_cast<size_t>(weld[i]) * 3], 12);
        Unit(&m.normal[i * 3]);
    }
    for (size_t t = 0; t < m.tris.size(); t += 3)
        if (m.piece[t / 3] != kRing)
            m.body.Add(&m.pos[static_cast<size_t>(m.tris[t]) * 3], &m.pos[static_cast<size_t>(m.tris[t + 1]) * 3], &m.pos[static_cast<size_t>(m.tris[t + 2]) * 3], m.piece[t / 3]);
    m.body.Build();
    Exposed(m.body, m.bodyBare);
    // The body's sphere: the one its own vertices lie nearest (algebraic, then twenty steps of Gauss-Newton on the distances), those of its lugs left out
    // by taking only what lies within 1.5 mm of it.
    std::vector<int> on;
    {
        std::vector<uint8_t> seen(n, 0);
        for (size_t t = 0; t < m.tris.size(); ++t)
            if (m.piece[t / 3] == kBody && !seen[static_cast<size_t>(m.tris[t])])
                seen[static_cast<size_t>(m.tris[t])] = 1, on.push_back(m.tris[t]);
        double c[3] = {}, r = 0.0;
        for (int v : on)
            for (int k = 0; k < 3; ++k)
                c[k] += m.pos[static_cast<size_t>(v) * 3 + static_cast<size_t>(k)] / static_cast<double>(on.size());
        double keep = 1.0;
        for (int step = 0; step < 60; ++step) {
            double A[4][5] = {}, used = 0.0, mean = 0.0;
            for (int v : on) {
                double d[3], l = 0.0;
                for (int k = 0; k < 3; ++k)
                    d[k] = m.pos[static_cast<size_t>(v) * 3 + static_cast<size_t>(k)] - c[k], l += d[k] * d[k];
                l = std::sqrt(l);
                if (step > 5 && std::fabs(l - r) > keep)
                    continue;
                mean += l, used += 1.0;
                const double row[4] = {-d[0] / l, -d[1] / l, -d[2] / l, -1.0}, e = r - l;
                for (int i = 0; i < 4; ++i) {
                    for (int j = 0; j < 4; ++j)
                        A[i][j] += row[i] * row[j];
                    A[i][4] += row[i] * e;
                }
            }
            if (step == 0)
                r = mean / used;
            if (step > 5)
                keep = 0.0015;
            if (step == 0)
                continue;
            for (int i = 0; i < 4; ++i) {
                A[i][i] += 1e-9;
                for (int j = i + 1; j < 4; ++j) {
                    const double q = A[j][i] / A[i][i];
                    for (int k = i; k < 5; ++k)
                        A[j][k] -= q * A[i][k];
                }
            }
            double x[4];
            for (int i = 3; i >= 0; --i) {
                x[i] = A[i][4];
                for (int j = i + 1; j < 4; ++j)
                    x[i] -= A[i][j] * x[j];
                x[i] /= A[i][i];
            }
            for (int k = 0; k < 3; ++k)
                c[k] += x[k];
            r += x[3];
        }
        for (int k = 0; k < 3; ++k)
            m.centre[k] = static_cast<float>(c[k]);
        m.radius = static_cast<float>(r);
        for (int v : on) {
            float d[3];
            Sub(&m.pos[static_cast<size_t>(v) * 3], m.centre, d);
            m.offSphere = std::max(m.offSphere, std::fabs(Length(d) - m.radius));
        }
    }
    // The ring's middle and plane: its vertices' own (the least of their spread is across it).
    {
        std::vector<int> rv;
        std::vector<uint8_t> seen(n, 0);
        double c[3] = {}, s[3][3] = {}, value[3], axes[3][3];
        for (size_t t = 0; t < m.tris.size(); ++t) {
            const int v = weld[static_cast<size_t>(m.tris[t])];
            if (m.piece[t / 3] == kRing && !seen[static_cast<size_t>(v)])
                seen[static_cast<size_t>(v)] = 1, rv.push_back(v);
        }
        // Its middle the middle of its box in its own plane: taken twice, the box's axes the plane's.
        for (int v : rv)
            for (int k = 0; k < 3; ++k)
                c[k] += m.pos[static_cast<size_t>(v) * 3 + static_cast<size_t>(k)] / static_cast<double>(rv.size());
        for (int v : rv)
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    s[i][j] += (m.pos[static_cast<size_t>(v) * 3 + static_cast<size_t>(i)] - c[i]) * (m.pos[static_cast<size_t>(v) * 3 + static_cast<size_t>(j)] - c[j]);
        Eigen(s, value, axes);
        double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9};
        for (int v : rv)
            for (int a = 0; a < 3; ++a) {
                double x = 0.0;
                for (int k = 0; k < 3; ++k)
                    x += (m.pos[static_cast<size_t>(v) * 3 + static_cast<size_t>(k)] - c[k]) * axes[a][k];
                lo[a] = std::min(lo[a], x), hi[a] = std::max(hi[a], x);
            }
        for (int k = 0; k < 3; ++k) {
            double x = c[k];
            for (int a = 0; a < 3; ++a)
                x += 0.5 * (lo[a] + hi[a]) * axes[a][k];
            m.ringMiddle[k] = static_cast<float>(x), m.ringNormal[k] = static_cast<float>(axes[0][k]);
        }
        m.ringThick = static_cast<float>(hi[0] - lo[0]);
        m.ringHole = 1.0f;
        for (int v : rv) {
            float d[3];
            Sub(&m.pos[static_cast<size_t>(v) * 3], m.ringMiddle, d);
            const float off = Dot(d, m.ringNormal);
            const float flat = std::sqrt(std::max(0.0f, Dot(d, d) - off * off));
            m.ringOuter = std::max(m.ringOuter, flat), m.ringHole = std::min(m.ringHole, flat);
        }
    }
    grenadedraw::Identity(m.ringRest);
    return true;
}
// The ring as a surface with its bone at on (3x4: its bind space into another).
inline void RingSurface(const M67& m, const float* on, Surface& out) {
    out = Surface{};
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        if (m.piece[t / 3] != kRing)
            continue;
        float a[9];
        for (size_t c = 0; c < 3; ++c)
            grenadedraw::Transform(on, &m.pos[static_cast<size_t>(m.tris[t + c]) * 3], a + c * 3);
        out.Add(a, a + 3, a + 6, kRing);
    }
    out.Build();
}

// ---------------------------------------------------------------- the record (the game's own hold)

// Where the cotter pin and the ring lie among the indices of the M67's two draws (the colour's from 0, the depth pass's from 7065, 7065 each; the depth
// pass has vertices of its own in the same buffer, each dump's own text says where): start and count of their one run in each. False: not read, or not
// one run.
inline bool PulledRuns(const std::string& dir, const M67& m, unsigned colour[2], unsigned depth[2]) {
    const auto vb = meshdump::ReadAll(dir + "\\mesh_7065_0_vb0.bin"), ib = meshdump::ReadAll(dir + "\\mesh_7065_0_ib.bin");
    constexpr unsigned kCount = 7065;
    if (vb.empty() || ib.size() < kCount * 4)
        return false;
    size_t stride[2] = {}, offset[2] = {};
    for (int d = 0; d < 2; ++d) {
        std::ifstream text(dir + (d ? "\\mesh_7065_7065_dump.txt" : "\\mesh_7065_0_dump.txt"));
        for (std::string line; std::getline(text, line);) {
            std::istringstream in(line);
            std::string w, a, b;
            int slot = 0;
            if (in >> w && w == "vb")
                in >> slot >> a >> stride[d] >> b >> offset[d];
        }
        if (stride[d] < 12)
            return false;
    }
    const auto key = [](const float* p, bool ring) {
        return std::array<int, 4>{static_cast<int>(std::lround(p[0] * 2e4f)), static_cast<int>(std::lround(p[1] * 2e4f)), static_cast<int>(std::lround(p[2] * 2e4f)), ring ? 1 : 0};
    };
    std::map<std::array<int, 4>, unsigned> pieces;  // (a place's own pieces, a bit each)
    for (size_t t = 0; t < m.tris.size(); ++t)
        pieces[key(&m.pos[static_cast<size_t>(m.tris[t]) * 3], m.piece[t / 3] == kRing)] |= 1u << m.piece[t / 3];
    for (unsigned draw = 0; draw < 2; ++draw) {
        unsigned first = 0, last = 0, n = 0;
        for (unsigned t = draw * kCount; t < (draw + 1) * kCount; t += 3) {
            unsigned of = ~0u;
            for (unsigned c = 0; c < 3; ++c) {
                uint16_t i, h[3];
                std::memcpy(&i, &ib[static_cast<size_t>(t + c) * 2], 2);
                const size_t at = offset[draw] + static_cast<size_t>(i) * stride[draw];
                if (at + stride[draw] > vb.size())
                    return false;
                const uint8_t* o = &vb[at];
                std::memcpy(h, o, 6);
                const float p[3] = {meshdump::Half(h[0]), meshdump::Half(h[1]), meshdump::Half(h[2])};
                const auto found = pieces.find(key(p, o[8] == 1));
                of &= found == pieces.end() ? 0u : found->second;
            }
            if (of & ((1u << kPin) | (1u << kRing))) {
                first = n ? first : t, last = t + 3;
                n += 3;
            }
        }
        unsigned* out = draw ? depth : colour;
        out[0] = first, out[1] = n;
        if (!n || last - first != n)
            return false;
    }
    return true;
}

struct HoldFrame {
    double t = 0.0;
    int frame = 0;
    float hold[12] = {};      // H: the M67's bone 0 on the game's right palm (bone 32)
    float pin[12] = {};       // its bone 1 on its bone 0
    float hand[handpose::kRightBones][12] = {};  // the gloves' bones 23-44 on that palm
};
inline bool LoadRecord(const std::string& path, std::vector<HoldFrame>& out) {
    std::ifstream f(path);
    for (std::string line; std::getline(f, line);) {
        std::istringstream in(line);
        std::string w;
        if (!(in >> w) || w != "hold")
            continue;
        HoldFrame h;
        int rigid = 0;
        std::string name;
        in >> h.t >> h.frame >> name >> rigid;
        int had = 0;
        while (in >> name) {
            float* to = nullptr;
            if (name == "H")
                to = h.hold;
            else if (name == "pin")
                to = h.pin;
            else if (name[0] == 'b') {
                const int b = std::atoi(name.c_str() + 1) - handpose::kRightFirst;
                if (b >= 0 && b < handpose::kRightBones)
                    to = h.hand[b];
            }
            float m[12];
            for (float& x : m)
                in >> x;
            if (to && in)
                std::memcpy(to, m, sizeof(m)), ++had;
        }
        if (rigid && had == 2 + handpose::kRightBones)
            out.push_back(h);
    }
    return !out.empty();
}
inline float TurnBetween(const float* a, const float* b) {  // degrees
    const double c = (static_cast<double>(a[0]) * b[0] + a[1] * b[1] + a[2] * b[2] + a[4] * b[4] + a[5] * b[5] + a[6] * b[6] + a[8] * b[8] + a[9] * b[9] + a[10] * b[10] - 1.0) / 2.0;
    return static_cast<float>(std::acos(std::clamp(c, -1.0, 1.0)) * 180.0 / 3.14159265358979);
}
// The mean of rigid moves: the numbers' mean made a turn again.
inline void MeanRigid(const std::vector<const float*>& ms, float* out) {
    double sum[12] = {};
    for (const float* m : ms)
        for (int k = 0; k < 12; ++k)
            sum[k] += m[k] / static_cast<double>(ms.size());
    float m[12];
    for (int k = 0; k < 12; ++k)
        m[k] = static_cast<float>(sum[k]);
    grenadedraw::Rigid(m, out);
}

// The frames the game's hand and the M67 hold still together in: each throw's with the M67 in the hand (its palm's middle no further off than in the
// first of them) and moving no more than still (mm at the body, degrees) from the frame before and to the one after.
struct GameHold {
    float hold[12] = {}, ringRest[12] = {}, hand[handpose::kRightBones][12] = {};
    int frames = 0;
    float placeSpread = 0.0f, turnSpread = 0.0f, ringSpread = 0.0f, fingerSpread = 0.0f;  // mm, degrees: the farthest of them from their mean
    double from = 0.0, to = 0.0;
};
inline bool SteadyHold(const std::vector<HoldFrame>& frames, const float* centre, float fromTime, float toTime, GameHold& out) {
    std::vector<const float*> h, pin, hand[handpose::kRightBones];
    out.from = 1e9, out.to = -1e9;
    for (const HoldFrame& f : frames) {
        if (f.t < fromTime || f.t > toTime)
            continue;
        h.push_back(f.hold), pin.push_back(f.pin);
        for (int b = 0; b < handpose::kRightBones; ++b)
            hand[b].push_back(f.hand[b]);
        out.from = std::min(out.from, f.t), out.to = std::max(out.to, f.t);
    }
    if (h.empty())
        return false;
    out.frames = static_cast<int>(h.size());
    MeanRigid(h, out.hold), MeanRigid(pin, out.ringRest);
    for (int b = 0; b < handpose::kRightBones; ++b)
        MeanRigid(hand[b], out.hand[b]);
    auto off = [&](const float* a, const float* b, const float* at) {
        float x[3], y[3], d[3];
        grenadedraw::Transform(a, at, x), grenadedraw::Transform(b, at, y), Sub(x, y, d);
        return Length(d) * 1000.0f;
    };
    const float tip[3] = {-0.5843f, 1.0392f, 0.3112f};
    for (size_t i = 0; i < h.size(); ++i) {
        out.placeSpread = std::max(out.placeSpread, off(h[i], out.hold, centre));
        out.turnSpread = std::max(out.turnSpread, TurnBetween(h[i], out.hold));
        const float ringAt[3] = {0.0005f, 0.066f, 0.4039f};
        out.ringSpread = std::max(out.ringSpread, off(pin[i], out.ringRest, ringAt));
        for (int b = 0; b < handpose::kRightBones; ++b)
            out.fingerSpread = std::max(out.fingerSpread, off(hand[b][i], out.hand[b], tip));
    }
    return true;
}

// ---------------------------------------------------------------- the hands

struct Hand {
    std::string name;
    int side = 0;                  // 0 a left hand, 1 a right one (mirrored into the left's layout)
    std::vector<GloveVertex> v;
    std::vector<uint8_t> bareSkin; // each vertex: 1 the bare finger's draw (Dima's), 0 the glove's
    std::vector<int> tris, setOf, triSet, weld;
    std::vector<std::vector<int>> openings;  // the welded skin's open loops, wound so a fan on them faces as the skin does
};

namespace detail {
// One draw's vertices and triangles of one side: skeletonEntry gives each palette entry's bone in the left's layout (-1: not this side's hand).
inline bool AddHandDraw(const std::vector<uint8_t>& vb, size_t offset, const std::vector<uint8_t>& ib, int first, int count, const std::vector<int>& entry, bool mirrored, bool bare, Hand& h) {
    std::map<int, int> index;
    if (vb.empty() || ib.size() < static_cast<size_t>(first + count) * 2)
        return false;
    for (int j = first; j + 2 < first + count; j += 3) {
        int corner[3];
        bool mine = true;
        for (int c = 0; c < 3; ++c) {
            uint16_t i;
            std::memcpy(&i, &ib[2 * static_cast<size_t>(j + c)], 2);
            auto it = index.find(i);
            if (it == index.end()) {
                if (offset + (static_cast<size_t>(i) + 1) * 48 > vb.size())
                    return false;
                const uint8_t* o = &vb[offset + static_cast<size_t>(i) * 48];
                GloveVertex x{};
                uint16_t half[3];
                std::memcpy(half, o, 6);
                for (int k = 0; k < 3; ++k)
                    x.pos[k] = meshdump::Half(half[k]);
                if (mirrored)
                    x.pos[0] = -x.pos[0];
                int best = 0;
                for (int s = 0; s < 4; ++s) {
                    x.weight[s] = static_cast<float>(o[12 + s]) / 255.0f;
                    x.bone[s] = x.weight[s] > 0 && o[8 + s] < entry.size() && entry[o[8 + s]] >= 0 ? entry[o[8 + s]] : handpose::kBones;
                    if (x.weight[s] > x.weight[best])
                        best = s;
                }
                x.finger = x.bone[best] < handpose::kBones ? handpose::FingerOf(x.bone[best]) : -2;
                it = index.insert({i, static_cast<int>(h.v.size())}).first;
                h.v.push_back(x), h.bareSkin.push_back(bare ? 1 : 0);
            }
            const GloveVertex& x = h.v[static_cast<size_t>(it->second)];
            for (int s = 0; s < 4; ++s)
                mine = mine && !(x.weight[s] > 0 && x.bone[s] >= handpose::kBones);
            corner[c] = it->second;
        }
        if (mine)
            h.tris.insert(h.tris.end(), {corner[0], corner[mirrored ? 2 : 1], corner[mirrored ? 1 : 2]});  // (mirrored: its faces kept facing out)
    }
    return true;
}
inline void Finish(Hand& h) {
    h.setOf.assign(h.v.size(), kCuff);
    for (size_t i = 0; i < h.v.size(); ++i) {
        int best = 0;
        for (int k = 1; k < 4; ++k)
            if (h.v[i].weight[k] > h.v[i].weight[best])
                best = k;
        const int b = h.v[i].bone[best];
        if (b >= 0 && b < handpose::kBones && b != 0 && b != 4 && b != 5)
            h.setOf[i] = handpose::FingerOf(b) < 0 ? 0 : SetOf(handpose::FingerOf(b), handpose::DepthOf(b));
    }
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        const int a = h.setOf[static_cast<size_t>(h.tris[t])], b = h.setOf[static_cast<size_t>(h.tris[t + 1])], c = h.setOf[static_cast<size_t>(h.tris[t + 2])];
        h.triSet.push_back(b == c ? b : a);
    }
    std::map<std::array<int, 3>, int> cell;
    for (size_t i = 0; i < h.v.size(); ++i) {
        const std::array<int, 3> key{static_cast<int>(std::lround(h.v[i].pos[0] * 5e4f)), static_cast<int>(std::lround(h.v[i].pos[1] * 5e4f)), static_cast<int>(std::lround(h.v[i].pos[2] * 5e4f))};
        h.weld.push_back(cell.insert({key, static_cast<int>(i)}).first->second);
    }
    // The open loops: the edges run one way only, kept the other way round (the fan's).
    std::map<std::pair<int, int>, int> edge;
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        int c[3];
        for (size_t k = 0; k < 3; ++k)
            c[k] = h.weld[static_cast<size_t>(h.tris[t + k])];
        if (c[0] != c[1] && c[1] != c[2] && c[0] != c[2])
            for (int k = 0; k < 3; ++k)
                ++edge[{c[k], c[(k + 1) % 3]}];
    }
    std::multimap<int, int> open;
    for (const auto& e : edge) {
        const auto back = edge.find({e.first.second, e.first.first});
        for (int k = e.second - (back == edge.end() ? 0 : back->second); k > 0; --k)
            open.insert({e.first.second, e.first.first});
    }
    while (!open.empty()) {
        std::vector<int> loop;
        auto it = open.begin();
        const int from = it->first;
        int at = it->second;
        loop.push_back(from);
        open.erase(it);
        while (at != from) {
            const auto next = open.find(at);
            if (next == open.end())
                break;
            loop.push_back(at);
            at = next->second;
            open.erase(next);
        }
        if (loop.size() >= 3)
            h.openings.push_back(loop);
    }
}
}  // namespace detail

// The Marines' gloves (the gloves' colour draw; dir: the folder with mesh_13755_15051_*).
inline bool LoadMarine(const std::string& dir, int side, Hand& h) {
    const auto vb = meshdump::ReadAll(dir + "\\mesh_13755_15051_vb0.bin"), ib = meshdump::ReadAll(dir + "\\mesh_13755_15051_ib.bin");
    h = Hand{};
    h.name = side ? "the Marines' right" : "the Marines' left", h.side = side;
    std::vector<int> entry(60, -1);
    for (int b = 0; b < handpose::kBones && !side; ++b)
        entry[static_cast<size_t>(b)] = b;
    for (int b = 0; b < handpose::kRightBones && side; ++b)
        entry[static_cast<size_t>(handpose::kRightFirst + b)] = handpose::kLeftOfRight[b];
    if (!detail::AddHandDraw(vb, meshdump::kGloveOffset, ib, meshdump::kGloveFirst, meshdump::kGloveCount, entry, side == 1, false, h) || h.tris.empty())
        return false;
    detail::Finish(h);
    return true;
}
// Dima's (dir: the folder with his arms' dumps, arms1p_rus_mesh): his gloves' and his fingers' draws, each bone by the Marines' row's entry that draws it
// (dimaarms.h).
inline bool LoadDima(const std::string& dir, int side, Hand& h) {
    h = Hand{};
    h.name = side ? "Dima's right" : "Dima's left", h.side = side;
    const int draws[2][2] = {{9684, 6759}, {4890, 16443}};
    for (int d = 0; d < 2; ++d) {
        const std::string base = dir + "\\mesh_" + std::to_string(draws[d][0]) + "_" + std::to_string(draws[d][1]) + "_";
        const auto vb = meshdump::ReadAll(base + "vb0.bin"), ib = meshdump::ReadAll(base + "ib.bin");
        std::vector<int> entry;
        size_t offset = 0;
        std::ifstream text(base + "dump.txt");
        for (std::string line; std::getline(text, line);) {
            std::istringstream in(line);
            std::string w, a, b;
            int n = 0, slot = 0, stride = 0;
            in >> w;
            if (w == "vb")
                in >> slot >> a >> stride >> b >> offset;
            else if (w == "skeleton" && in >> n)
                for (int bone; in >> bone;) {
                    const int e = dimaarms::IndexIn(dimaarms::kMarineGloves, 45, bone);
                    entry.push_back(e < 0 ? -1 : !side ? (e < handpose::kBones ? e : -1) : (e >= handpose::kRightFirst ? handpose::kLeftOfRight[e - handpose::kRightFirst] : -1));
                }
        }
        if (entry.empty() || !detail::AddHandDraw(vb, offset, ib, draws[d][1], draws[d][0], entry, side == 1, d == 1, h))
            return false;
    }
    if (h.tris.empty())
        return false;
    detail::Finish(h);
    return true;
}

// The forearm past that hand's cuff, for a body falling by it, every bone of it with the palm (the wrist straight): the Marines' bare one (dir: the folder
// with mesh_2016_13035_*, its entries 0 to 9 the left's, 10 to 17 the right's: skin.cpp kArmDraws), Dima's sleeve (his arms' dumps: his 3882 from 27372, the
// bones 9 the spine's, before it the left's and after it the right's: dima-arms.md). False: its dump isn't there.
inline bool LoadForearm(const std::string& dir, int side, bool dima, Hand& h) {
    h = Hand{};
    h.name = std::string(dima ? "Dima's " : "the Marines' ") + (side ? "right" : "left") + (dima ? " sleeve" : " forearm"), h.side = side;
    const std::string base = dir + (dima ? "\\mesh_3882_27372_" : "\\mesh_2016_13035_");
    const auto vb = meshdump::ReadAll(base + "vb0.bin"), ib = meshdump::ReadAll(base + "ib.bin");
    const int entries = dima ? 20 : 18, leftTo = dima ? 11 : 10, rightFrom = dima ? 12 : 10;
    std::vector<int> entry(static_cast<size_t>(entries), -1);
    for (int e = 0; e < entries; ++e)
        if (side ? e >= rightFrom : e < leftTo)
            entry[static_cast<size_t>(e)] = 0;
    if (!detail::AddHandDraw(vb, dima ? 321600 : 167568, ib, dima ? 27372 : 13035, dima ? 3882 : 2016, entry, side == 1, false, h) || h.tris.empty())
        return false;
    detail::Finish(h);
    return true;
}

inline void PoseVertex(const GloveVertex& v, const float (*bones)[12], float* out) {
    float sum[3] = {};
    for (int s = 0; s < 4; ++s) {
        if (v.weight[s] <= 0.0f || v.bone[s] >= handpose::kBones)
            continue;
        float p[3];
        grenadedraw::Transform(bones[v.bone[s]], v.pos, p);
        for (int k = 0; k < 3; ++k)
            sum[k] += v.weight[s] * p[k];
    }
    std::memcpy(out, sum, sizeof(sum));
}

// What's on a bone of a hand (a point of its own space into that bone's bind space: the M67 on a palm, its pin and ring on an index) taken into the left's
// layout with that hand: the left's as it is, the right's mirrored with it (and back: the same again).
inline void InLayout(int side, const float* on, float* out) {
    if (side == 1)
        grenadedraw::SideMirror(on, out);
    else
        std::memcpy(out, on, 12 * sizeof(float));
}

// A hand posed by a table, its openings closed, put by place (into the M67's mesh space: the inverse of OnHand).
struct Posed {
    std::vector<float> at;  // each vertex
    Surface all, bare;
};
inline void PoseHand(const Hand& h, const float (*bones)[12], const float* place, Posed& out, bool exposed = true) {
    out.at.resize(h.v.size() * 3);
    for (size_t i = 0; i < h.v.size(); ++i) {
        PoseVertex(h.v[i], bones, &out.at[i * 3]);
        grenadedraw::Transform(place, &out.at[i * 3], &out.at[i * 3]);
    }
    out.all = Surface{}, out.bare = Surface{};
    for (size_t t = 0; t < h.tris.size(); t += 3)
        out.all.Add(&out.at[static_cast<size_t>(h.tris[t]) * 3], &out.at[static_cast<size_t>(h.tris[t + 1]) * 3], &out.at[static_cast<size_t>(h.tris[t + 2]) * 3], h.triSet[t / 3]);
    for (const auto& loop : h.openings) {
        float mid[3] = {};
        for (int i : loop)
            for (int k = 0; k < 3; ++k)
                mid[k] += out.at[static_cast<size_t>(i) * 3 + static_cast<size_t>(k)] / static_cast<float>(loop.size());
        for (size_t k = 0; k < loop.size(); ++k)
            out.all.Add(&out.at[static_cast<size_t>(loop[k]) * 3], &out.at[static_cast<size_t>(loop[(k + 1) % loop.size()]) * 3], mid, h.setOf[static_cast<size_t>(loop[k])], 1);
    }
    out.all.Build();
    if (exposed)
        Exposed(out.all, out.bare);
}

// ---------------------------------------------------------------- how deep, how near

struct Deep {
    float mm = 0.0f;            // how deep at most (0: nowhere in)
    float at[3] = {};           // where, in the M67's mesh space (m)
    int piece = -1;             // the M67's piece met
};
struct Measured {
    Deep skin[kSets];   // each set's skin in the M67
    Deep body[kSets];   // the M67's surface in the hand, by the nearest skin's set
    float gap[kSets] = {};   // each set's nearest to the M67 (mm: + off it, - in it)
    // The deepest of a set either way, and of the whole hand (the cuff, which the forearm draws, left out).
    float Most(int set) const { return std::max(skin[set].mm, body[set].mm); }
    float Most() const {
        float most = 0.0f;
        for (int s = 0; s < kSets; ++s)
            if (s != kCuff)
                most = std::max(most, Most(s));
        return most;
    }
};
// Points over a triangle no further apart than step.
template <typename F>
void OverTriangle(const float* a, float step, F f) {
    float e1[3], e2[3], e3[3];
    Sub(a + 3, a, e1), Sub(a + 6, a, e2), Sub(a + 6, a + 3, e3);
    const int steps = std::clamp(static_cast<int>(std::ceil(std::max({Length(e1), Length(e2), Length(e3)}) / step)), 1, 300);
    for (int i = 0; i <= steps; ++i)
        for (int j = 0; i + j <= steps; ++j) {
            float q[3];
            for (int k = 0; k < 3; ++k)
                q[k] = a[k] + e1[k] * static_cast<float>(i) / static_cast<float>(steps) + e2[k] * static_cast<float>(j) / static_cast<float>(steps);
            f(q);
        }
}
// hand posed in the M67's mesh space; what: the M67's closed surface and its exposed one (the body's, or the ring's twice).
inline void Measure(const Posed& hand, const Surface& what, const Surface& whatBare, float step, Measured& out, float farthest = 0.06f) {
    out = Measured{};
    for (float& g : out.gap)
        g = farthest * 1000.0f;
    struct Point {
        float p[3];
        int set;
    };
    std::vector<Point> points;
    for (size_t t = 0; t < hand.all.Count(); ++t)
        if (!hand.all.tag[t])
            OverTriangle(hand.all.Tri(t), step, [&](const float* q) { points.push_back({{q[0], q[1], q[2]}, hand.all.label[t]}); });
    std::vector<float> d(points.size());
    std::vector<int> tri(points.size());
    ParallelFor(points.size(), [&](size_t i) {
        d[i] = whatBare.Nearest(points[i].p, farthest, &tri[i]);
        if (tri[i] >= 0 && what.In(points[i].p))
            d[i] = -d[i];
    });
    for (size_t i = 0; i < points.size(); ++i) {
        if (tri[i] < 0)
            continue;
        const float mm = d[i] * 1000.0f;
        out.gap[points[i].set] = std::min(out.gap[points[i].set], mm);
        Deep& s = out.skin[points[i].set];
        if (-mm > s.mm) {
            s.mm = -mm, s.piece = whatBare.label[static_cast<size_t>(tri[i])];
            std::memcpy(s.at, points[i].p, sizeof(s.at));
        }
    }
    points.clear();
    if (hand.all.nodes.empty())
        return;
    const float* lo = hand.all.nodes[0].lo;
    const float* hi = hand.all.nodes[0].hi;
    for (size_t t = 0; t < whatBare.Count(); ++t)
        OverTriangle(whatBare.Tri(t), step, [&](const float* q) {
            if (q[0] >= lo[0] && q[0] <= hi[0] && q[1] >= lo[1] && q[1] <= hi[1] && q[2] >= lo[2] && q[2] <= hi[2])
                points.push_back({{q[0], q[1], q[2]}, whatBare.label[t]});
        });
    d.assign(points.size(), -1.0f), tri.assign(points.size(), -1);
    ParallelFor(points.size(), [&](size_t i) {
        if (hand.all.Winding(points[i].p) > 0.5)
            d[i] = hand.bare.Nearest(points[i].p, farthest, &tri[i]);
    });
    for (size_t i = 0; i < points.size(); ++i) {
        if (tri[i] < 0)
            continue;
        Deep& s = out.body[hand.bare.label[static_cast<size_t>(tri[i])]];
        if (d[i] * 1000.0f > s.mm) {
            s.mm = d[i] * 1000.0f, s.piece = points[i].set;
            std::memcpy(s.at, points[i].p, sizeof(s.at));
        }
    }
}

// Whether a posed hand is wholly clear of it: no point of its skin nor of the lids on its openings, no further apart than step, nearer than twice that. Then
// neither's surface crosses the other's anywhere, so nothing of either is in the other (neither can hold the other whole), and Measure's sums are spared.
// nearest: how near the skin comes (mm, up to farthest).
inline bool WhollyClear(const Posed& hand, const Surface& whatBare, float step, float farthest, float& nearest) {
    struct Point {
        float p[3];
        bool skin;
    };
    std::vector<Point> points;
    for (size_t t = 0; t < hand.all.Count(); ++t)
        OverTriangle(hand.all.Tri(t), step, [&](const float* q) { points.push_back({{q[0], q[1], q[2]}, !hand.all.tag[t]}); });
    std::vector<float> d(points.size());
    ParallelFor(points.size(), [&](size_t i) {
        int tri = -1;
        d[i] = whatBare.Nearest(points[i].p, farthest, &tri);
        if (tri < 0)
            d[i] = farthest;
    });
    float all = farthest, skin = farthest;
    for (size_t i = 0; i < points.size(); ++i) {
        all = std::min(all, d[i]);
        if (points[i].skin)
            skin = std::min(skin, d[i]);
    }
    nearest = skin * 1000.0f;
    return all > 2.0f * step;
}

// A hand's one finger (its three parts) as a closed thing of its own, for a finger in another.
inline Hand FingerOfHand(const Hand& h, int finger) {
    Hand f;
    f.name = h.name, f.side = h.side, f.v = h.v;
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        const int set = h.triSet[t / 3];
        if (set != kCuff && set > 0 && (set - 1) / 4 == finger && (set - 1) % 4 > 0)
            f.tris.insert(f.tris.end(), h.tris.begin() + static_cast<std::ptrdiff_t>(t), h.tris.begin() + static_cast<std::ptrdiff_t>(t) + 3);
    }
    detail::Finish(f);
    return f;
}
// How deep (mm) a posed hand's fingers are in each other at most, their last two parts (their first sit side by side at the knuckles, as the mesh has
// them); which: the two met.
inline float FingersInEachOther(const Hand& h, const float (*bones)[12], float step, int which[2]) {
    float same[12], most = 0.0f;
    grenadedraw::Identity(same);
    Posed posed[5];
    for (int f = 0; f < 5; ++f)
        PoseHand(FingerOfHand(h, f), bones, same, posed[f]);
    for (int f = 0; f < 5; ++f)
        for (int g = 0; g < 5; ++g) {
            if (f == g || (f > 0 && g > 0 && std::abs(f - g) != 1))
                continue;
            Measured me;
            Measure(posed[f], posed[g].all, posed[g].bare, step, me, 0.02f);
            for (int part = 2; part < 4; ++part)
                if (me.skin[SetOf(f, part)].mm > most)
                    most = me.skin[SetOf(f, part)].mm, which[0] = f, which[1] = g;
        }
    return most;
}

// ---------------------------------------------------------------- the rows checked (the fitter's own check, and grenadetest's q6, q7, q8 and q10)

// The pin and the ring together (the M67's mesh space), as they're pulled.
inline void PulledSurface(const M67& m, const float* ringRest, Surface& out) {
    out = Surface{};
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        if (m.piece[t / 3] != kRing && m.piece[t / 3] != kPin)
            continue;
        float a[9];
        for (size_t c = 0; c < 3; ++c) {
            const float* p = &m.pos[static_cast<size_t>(m.tris[t + c]) * 3];
            if (m.piece[t / 3] == kRing)
                grenadedraw::Transform(ringRest, p, a + c * 3);
            else
                std::memcpy(a + c * 3, p, 12);
        }
        out.Add(a, a + 3, a + 6, m.piece[t / 3]);
    }
    out.Build();
}
// The M67 held: hold on that hand's palm (its true bind space), the fingers by pose on the glove at its own width, whole. The body with its spoon, fuze
// and pin, and the ring at its rest, exactly both ways; the pin and ring on their way out (slid 0 to 1 of pinLength along pinAxis, steps of a fifth); the
// fingers in each other.
struct HoldCheck {
    Measured body, ring;
    float slid = 0.0f, slidAt = 0.0f;   // the deepest the pin and ring are in the hand on their way out (mm), how far out then
    float fingers = 0.0f;               // the deepest a finger is in another (mm)
    int which[2] = {};                  // ... which two
    float Most() const { return std::max(std::max(body.Most(), ring.Most()), std::max(slid, fingers)); }
    // Every finger's middle and last part on it: none further off than most (mm).
    float Farthest() const {
        float most = -1e9f;
        for (int f = 0; f < 5; ++f)
            for (int part = 2; part < 4; ++part)
                most = std::max(most, body.gap[SetOf(f, part)]);
        return most;
    }
};
inline void CheckHold(const M67& m, const Hand& h, const float* hold, const handpose::JointPose& pose, const float* ringRest, const float* pinAxis, float pinLength, float step, HoldCheck& out) {
    out = HoldCheck{};
    float bones[handpose::kBones][12], on[12], place[12];
    handpose::PoseJoints(pose, 1.0f, bones, 1.0f);
    InLayout(h.side, hold, on);
    grenadedraw::Invert(on, place);
    Posed posed;
    PoseHand(h, bones, place, posed);
    Measure(posed, m.body, m.bodyBare, step, out.body);
    Surface ring, ringBare;
    RingSurface(m, ringRest, ring);
    Exposed(ring, ringBare);
    Measure(posed, ring, ringBare, std::min(step, 0.0005f), out.ring);
    Surface pulled, pulledBare;
    PulledSurface(m, ringRest, pulled);
    Exposed(pulled, pulledBare);
    for (int k = 0; k <= 5; ++k) {
        float by[12];
        grenadedraw::Identity(by);
        for (int i = 0; i < 3; ++i)
            by[i * 4 + 3] = -pinAxis[i] * pinLength * static_cast<float>(k) * 0.2f;  // (the hand moved back by it: the pin out by it)
        Posed moved = posed;
        for (Surface* s : {&moved.all, &moved.bare}) {
            for (size_t i = 0; i < s->p.size(); i += 3)
                grenadedraw::Transform(by, &s->p[i], &s->p[i]);
            s->Build();
        }
        Measured me;
        Measure(moved, pulled, pulledBare, std::min(step, 0.0005f), me, 0.02f);
        if (me.Most() > out.slid)
            out.slid = me.Most(), out.slidAt = static_cast<float>(k) * 0.2f;
    }
    out.fingers = FingersInEachOther(h, bones, step, out.which);
}
// The pulled pin and ring on the pin hand's index: onIndex on the index's last segment (the right's bone 31, the left's 15, its true bind space), the
// hand posed by bones (its index hooked): how deep they are in it, and the ring's nearest to the index's last two parts.
struct RingCheck {
    Measured pulled;
    float Most() const { return pulled.Most(); }
    float Nearest() const { return std::min(pulled.gap[SetOf(1, 2)], pulled.gap[SetOf(1, 3)]); }
};
inline void CheckRing(const M67& m, const Hand& h, const float* onIndex, const float (*bones)[12], const float* ringRest, float step, RingCheck& out) {
    float on[12], place[12];
    InLayout(h.side, onIndex, on);
    grenadedraw::Compose(bones[15], on, on);
    grenadedraw::Invert(on, place);
    Posed posed;
    PoseHand(h, bones, place, posed);
    Surface pulled, bare;
    PulledSurface(m, ringRest, pulled);
    Exposed(pulled, bare);
    Measure(posed, pulled, bare, step, out.pulled);
}

// ---------------------------------------------------------------- the let-go

// A bone's move between two, rigid both, about its joint p (hands.cpp BlendAbout): p straight from where a puts it to where b does, the turn the short way.
inline void Between(const float* a, const float* b, float share, const float* p, float* out) {
    float q[2][4];
    for (int k = 0; k < 2; ++k) {
        const float* m = k ? b : a;
        float* o = q[k];
        const float trace = m[0] + m[5] + m[10];
        if (trace > 0.0f) {
            o[3] = 1.0f + trace, o[0] = m[9] - m[6], o[1] = m[2] - m[8], o[2] = m[4] - m[1];
        } else {
            int i = m[5] > m[0] ? 1 : 0;
            if (m[10] > m[i * 5])
                i = 2;
            const int j = (i + 1) % 3, l = (i + 2) % 3;
            o[i] = 1.0f + m[i * 5] - m[j * 5] - m[l * 5];
            o[j] = m[j * 4 + i] + m[i * 4 + j], o[l] = m[l * 4 + i] + m[i * 4 + l], o[3] = m[l * 4 + j] - m[j * 4 + l];
        }
        const float n = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2] + o[3] * o[3]);
        for (int c = 0; c < 4; ++c)
            o[c] /= n;
    }
    const float sign = q[0][0] * q[1][0] + q[0][1] * q[1][1] + q[0][2] * q[1][2] + q[0][3] * q[1][3] < 0.0f ? -1.0f : 1.0f;
    float r[4], n = 0.0f;
    for (int c = 0; c < 4; ++c)
        r[c] = q[0][c] + (q[1][c] * sign - q[0][c]) * share, n += r[c] * r[c];
    n = std::sqrt(n);
    const float x = r[0] / n, y = r[1] / n, z = r[2] / n, w = r[3] / n;
    const float turn[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w),     2 * (x * z + y * w),     2 * (x * y + z * w),    1 - 2 * (x * x + z * z),
                           2 * (y * z - x * w),     2 * (x * z - y * w),     2 * (y * z + x * w),     1 - 2 * (x * x + y * y)};
    float pa[3], pb[3], m[12];
    grenadedraw::Transform(a, p, pa);
    grenadedraw::Transform(b, p, pb);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            m[i * 4 + j] = turn[i * 3 + j];
        m[i * 4 + 3] = pa[i] + (pb[i] - pa[i]) * share - (turn[i * 3] * p[0] + turn[i * 3 + 1] * p[1] + turn[i * 3 + 2] * p[2]);
    }
    std::memcpy(out, m, sizeof(m));
}
// The hand t seconds after it let the M67 go, as hands.cpp draws it: the M67's own pose on its way open (grenadedraw.h HandAfter, grenaderows.h Opening) over
// the hand's own fingers by its controller, at the worst they come: the squeeze just let go of (under 0.35 two frames, eased after it: 0.6 curled still,
// 0.65 of it each frame), the thumb down on the stick.
inline void HandLeft(const handpose::JointPose& fitted, float t, float (*bones)[12]) {
    const grenadedraw::HandShare share = grenadedraw::HandAfter(t);
    handpose::Fingers own;
    own.curl[1] = own.curl[2] = own.curl[3] = 0.6f * std::pow(0.65f, t * 72.0f);
    own.thumb = 0.6f + 0.4f * own.curl[1];
    own.spread = 0.7f;  // (hands.cpp g_spread)
    own.slim = 1.0f;
    handpose::Pose(own, 1.0f, bones);
    if (!(share.in > 0.001f))
        return;
    float table[handpose::kBones][12];
    handpose::PoseJoints(grenaderows::Opening(fitted, share.grip), 1.0f, table, 1.0f);
    for (int b = 0; b < handpose::kBones; ++b) {
        float pivot[3];
        handpose::Pivot(b, pivot);
        Between(bones[b], table[b], share.in, pivot, bones[b]);
    }
}
// A body's way from the hand that let it go, as that hand sees it: along its fingers, towards its thumb, out of its palm, gaining so much (m/s2: a drop's
// gravity; a throw's hand braking behind it at 60) from so fast (m/s: a throw faster than the hand).
struct Way {
    const char* name;
    float along, thumb, palm, gains, speed;
};
constexpr int kWays = 21;
inline constexpr Way kWay[kWays] = {{"staying with the hand", 0, 0, 0, 0, 0},
                                    {"a drop, the palm down", 0, 0, 1, 9.81f, 0},
                                    {"a drop, the thumb up", 0, -1, 0, 9.81f, 0},
                                    {"a drop, the fingers down", 1, 0, 0, 9.81f, 0},
                                    {"a drop, the fingers up", -1, 0, 0, 9.81f, 0},
                                    {"thrown out of the palm", 0, 0, 1, 60, 0},
                                    {"thrown along the fingers", 1, 0, 0, 60, 0},
                                    {"thrown between the two", 0.7071f, 0, 0.7071f, 60, 0},
                                    {"4 m/s out of the palm", 0, 0, 1, 0, 4},
                                    {"4 m/s along the fingers", 1, 0, 0, 0, 4},
                                    {"4 m/s between the two", 0.7071f, 0, 0.7071f, 0, 4},
                                    {"4 m/s past the little finger", 0, -1, 0, 0, 4},
                                    {"the fingers up, the palm 20 up", -0.94f, 0, -0.342f, 9.81f, 0},
                                    {"the fingers up, the palm 20 down", -0.94f, 0, 0.342f, 9.81f, 0},
                                    {"the fingers and the thumb up", -0.7071f, -0.7071f, 0, 9.81f, 0},
                                    {"the fingers down, the thumb up", 0.7071f, -0.7071f, 0, 9.81f, 0},
                                    {"the fingers up, the thumb 30 down", -0.866f, 0.5f, 0, 9.81f, 0},
                                    {"the fingers up, the thumb 30 up", -0.866f, -0.5f, 0, 9.81f, 0},
                                    {"a drop, the thumb down", 0, 1, 0, 9.81f, 0},
                                    {"a drop, the palm up", 0, 0, -1, 9.81f, 0},
                                    {"the fingers up, the palm 45 up", -0.7071f, 0, -0.7071f, 9.81f, 0}};
inline float GoneBy(const Way& w, float t) { return 0.5f * w.gains * t * t + w.speed * t; }  // (m)
// Where that hand sees the body's middle moved to since the hold, t seconds after the let-go: along its fingers, towards its thumb, out of its palm (m), drawn
// clear of it as skin.cpp draws the copy (grenadedraw.h OffPalm).
inline void WayAt(const Way& w, float t, float out[3]) {
    const float gone = GoneBy(w, t);
    out[0] = w.along * gone, out[1] = w.thumb * gone, out[2] = w.palm * gone;
    out[2] += grenadedraw::OffPalm(-out[0], -out[1], out[2], t);
}
// How deep that hand and the body are in each other t seconds after the let-go (both ways, points no further apart than step; its cuff too, the wrist
// straight), the deepest part in which. hold: the body on the palm (grenaderows.h kHold). fitted null: h is its forearm (LoadForearm), with the palm;
// gap: how near it comes (mm, up to 40).
inline float LetGoAt(const M67& m, const Hand& h, const float* hold, const handpose::JointPose* fitted, const Way& w, float t, float step, int& which, float* gap = nullptr) {
    float bones[handpose::kBones][12], on[12], place[12], along[3], thumb[3], palm[3];
    if (fitted)
        HandLeft(*fitted, t, bones);
    else
        for (auto& b : bones)
            grenadedraw::Identity(b);
    InLayout(h.side, hold, on);
    for (int k = 0; k < 3; ++k)
        along[k] = meshdump::kAlong[k], thumb[k] = -meshdump::kAcross[k], palm[k] = meshdump::kPalm[k];
    Unit(along), Unit(thumb), Unit(palm);
    float way[3];
    WayAt(w, t, way);
    for (int i = 0; i < 3; ++i)
        on[i * 4 + 3] += along[i] * way[0] + thumb[i] * way[1] + palm[i] * way[2];
    grenadedraw::Invert(on, place);
    Posed posed;
    which = 0;
    float nearest = 0.0f;
    PoseHand(h, bones, place, posed, false);
    const bool clear = WhollyClear(posed, m.bodyBare, step, gap ? 0.04f : 3.0f * step, nearest);
    if (gap)
        *gap = nearest;
    if (clear)
        return 0.0f;
    PoseHand(h, bones, place, posed);
    Measured me;
    Measure(posed, m.body, m.bodyBare, step, me, 0.04f);
    for (int set = 0; set < kSets; ++set) {
        if (me.Most(set) > me.Most(which))
            which = set;
        if (gap)
            *gap = set ? std::min(*gap, me.gap[set]) : me.gap[set];
    }
    return me.Most(which);
}

// A file of the game's from the working folder's build\, else from the folder the program is in (the tests run from either).
inline std::string BuildFolder(const char* argv0) {
    std::string exe = argv0 ? argv0 : "";
    const size_t cut = exe.find_last_of("\\/");
    const std::string own = cut == std::string::npos ? std::string(".") : exe.substr(0, cut);
    for (const std::string& d : {std::string("build"), own, std::string(".")})
        if (std::ifstream(d + "\\m67\\mesh_7065_0_vb0.bin", std::ios::binary).good())
            return d;
    return "build";
}

}  // namespace grenadefit
