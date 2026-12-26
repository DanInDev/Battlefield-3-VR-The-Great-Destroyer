// Dima's machete in the hand, measured exactly (docs/research/knife.md 9.2), for tools/knifegrip.cpp --machete and tools/knifehandtest.cpp's MA6 to MA8: how
// deep any part of the hand is in the machete, or the machete in the hand, and how far off it each part lies. The owner, 2026-12-12: nothing of a hand deeper
// than the glove's give, 1.5 mm, in what it holds (kniferows.h kFistGive), and the fingers that hold it on it.
//   the hands   the four that can hold it: Dima's right and left from the game's files (his gloves' and his bare fingers' draws, build\gamemesh\arms1p_rus_mesh)
//               and the Marines' gloves' right and left (the gloves' dump, build\mesh_13755_15051_*), every triangle of each side's hand and cuff
//   as drawn    through the mod's own functions: the right's table and its mirror on the left glove (handpose::RightToLeft), the machete put on either palm by
//               knifehand::Place, as skin.cpp and hands.cpp put them
//   in or out   by the faces' winding number about the point (more than a half: inside), exact on the machete's five pieces and on Dima's glove with his bare
//               fingers in it, where the nearest face's own side isn't; how deep: the distance to the nearest face
//   both ways   the skin's points (kStep apart over every triangle, not the corners alone) in the machete, and the machete's points in the hand: a corner of the
//               handle goes into a finger between the finger's own points
// And how the fingers go round it (LastBones, OffTheFlat): nothing in it and everything on it is also an open hook's answer.
// And the wrist (Against): the cuff, Dima's sleeve and the Marines' bare forearm against the machete with the wrist bent over the arm solver's whole range
// (armik.h), drawn as skin.cpp draws the solved arm's bones. Header only; needs armik.h's and the hands' dumps alone; nothing here runs in the game.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/armik.h"
#include "../src/dimaarms.h"
#include "../src/handpose.h"
#include "../src/knifehand.h"
#include "../src/kniferows.h"
#include "knifegripfit.h"
#include "magbase.h"
#include "meshdump.h"

namespace fistcheck {

constexpr float kStep = 0.001f;  // m: the points on a skin this far apart
// Where the dumps are: the gloves' and the Marines' bare forearms' (weapon.txt "meshdump"), Dima's arms' and the machete's (gamesounds --mesh).
struct Folders {
    std::string gloves = "build", dima = "build\\gamemesh\\arms1p_rus_mesh", machete = "build\\machete";
};

// ---- A skin of triangles ----
// The nearest of them to a point, and how many times they go round it (their solid angle over 4 pi, far ones by their area's middle: within 1e-3 of every
// face summed), by a tree of boxes. Each triangle with the part it belongs to.
struct Skin {
    struct Node {
        float lo[3], hi[3];
        int first, count, left, right;
        float middle[3], area[3], reach;  // the faces' middle by area, their area vectors' sum, the farthest corner from that middle
    };
    std::vector<float> tri;  // nine a triangle
    std::vector<int> part;
    std::vector<Node> nodes;
    float outward = 1.0f;    // -1: its faces are wound inward

    int Count() const { return static_cast<int>(part.size()); }
    const float* At(int t) const { return &tri[static_cast<size_t>(t) * 9]; }
    void Add(const float* a, const float* b, const float* c, int which) {
        tri.insert(tri.end(), a, a + 3), tri.insert(tri.end(), b, b + 3), tri.insert(tri.end(), c, c + 3);
        part.push_back(which);
    }
    static void AreaOf(const float* t, float* out) {
        const float a[3] = {t[3] - t[0], t[4] - t[1], t[5] - t[2]}, b[3] = {t[6] - t[0], t[7] - t[1], t[8] - t[2]};
        meshdump::Cross(a, b, out);
        for (int k = 0; k < 3; ++k)
            out[k] *= 0.5f;
    }
    void Build() {
        nodes.clear();
        if (part.empty())
            return;
        std::vector<int> order(part.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = static_cast<int>(i);
        Split(order, 0, Count());
        std::vector<float> sorted(tri.size());
        std::vector<int> parts(part.size());
        for (size_t i = 0; i < order.size(); ++i)
            std::memcpy(&sorted[i * 9], At(order[i]), 36), parts[i] = part[static_cast<size_t>(order[i])];
        tri.swap(sorted), part.swap(parts);
        for (Node& n : nodes) {
            double whole = 0.0, middle[3] = {}, sum[3] = {};
            for (int t = n.first; t < n.first + n.count; ++t) {
                float a[3];
                AreaOf(At(t), a);
                const double size = std::sqrt(static_cast<double>(meshdump::Dot(a, a)));
                whole += size;
                for (int k = 0; k < 3; ++k)
                    middle[k] += size * (At(t)[k] + At(t)[3 + k] + At(t)[6 + k]) / 3.0, sum[k] += a[k];
            }
            float far2 = 0.0f;
            for (int k = 0; k < 3; ++k)
                n.middle[k] = whole > 0.0 ? static_cast<float>(middle[k] / whole) : n.lo[k], n.area[k] = static_cast<float>(sum[k]);
            for (int t = n.first; t < n.first + n.count; ++t)
                for (int c = 0; c < 3; ++c) {
                    const float d[3] = {At(t)[c * 3] - n.middle[0], At(t)[c * 3 + 1] - n.middle[1], At(t)[c * 3 + 2] - n.middle[2]};
                    far2 = std::max(far2, meshdump::Dot(d, d));
                }
            n.reach = std::sqrt(far2);
        }
        double volume = 0.0;
        for (int t = 0; t < Count(); ++t) {
            float a[3];
            AreaOf(At(t), a);
            for (int k = 0; k < 3; ++k)
                volume += a[k] * (At(t)[k] - nodes[0].middle[k]) / 3.0;
        }
        outward = volume < 0.0 ? -1.0f : 1.0f;
    }
    int Split(std::vector<int>& order, int from, int to) {
        Node n{};
        float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};  // the triangles' middles
        for (int k = 0; k < 3; ++k)
            n.lo[k] = 1e9f, n.hi[k] = -1e9f;
        for (int i = from; i < to; ++i) {
            const float* t = At(order[static_cast<size_t>(i)]);
            for (int k = 0; k < 3; ++k) {
                for (int c = 0; c < 3; ++c)
                    n.lo[k] = std::min(n.lo[k], t[c * 3 + k]), n.hi[k] = std::max(n.hi[k], t[c * 3 + k]);
                const float mid = t[k] + t[3 + k] + t[6 + k];
                lo[k] = std::min(lo[k], mid), hi[k] = std::max(hi[k], mid);
            }
        }
        n.first = from, n.count = to - from, n.left = n.right = -1;
        const int me = static_cast<int>(nodes.size());
        nodes.push_back(n);
        int axis = 0;
        for (int k = 1; k < 3; ++k)
            if (hi[k] - lo[k] > hi[axis] - lo[axis])
                axis = k;
        if (to - from > 4 && hi[axis] - lo[axis] > 1e-6f) {
            const int mid = (from + to) / 2;
            std::nth_element(order.begin() + from, order.begin() + mid, order.begin() + to, [&](int a, int b) {
                return At(a)[axis] + At(a)[3 + axis] + At(a)[6 + axis] < At(b)[axis] + At(b)[3 + axis] + At(b)[6 + axis];
            });
            const int left = Split(order, from, mid), right = Split(order, mid, to);
            nodes[static_cast<size_t>(me)].left = left, nodes[static_cast<size_t>(me)].right = right;
        }
        return me;
    }
    static float ToBox(const Node& n, const float* p) {
        float s = 0.0f;
        for (int k = 0; k < 3; ++k) {
            const float e = std::max(std::max(n.lo[k] - p[k], 0.0f), p[k] - n.hi[k]);
            s += e * e;
        }
        return s;
    }
    bool InBox(const float* p, float margin = 0.0f) const { return !nodes.empty() && ToBox(nodes[0], p) <= margin * margin; }
    // How far p is from the nearest face (m), no farther looked than within (which comes back when none is nearer); which: that face.
    float Nearest(const float* p, float within, int* which = nullptr) const {
        float best = within * within;
        int at = -1, stack[96], top = 0;
        if (!nodes.empty())
            stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            if (ToBox(n, p) >= best)
                continue;
            if (n.left < 0) {
                for (int t = n.first; t < n.first + n.count; ++t) {
                    float q[3];
                    knifegrip::Nearest(p, At(t), At(t) + 3, At(t) + 6, q);
                    const float d[3] = {p[0] - q[0], p[1] - q[1], p[2] - q[2]}, dd = meshdump::Dot(d, d);
                    if (dd < best)
                        best = dd, at = t;
                }
                continue;
            }
            const bool leftFirst = ToBox(nodes[static_cast<size_t>(n.left)], p) < ToBox(nodes[static_cast<size_t>(n.right)], p);
            stack[top++] = leftFirst ? n.right : n.left, stack[top++] = leftFirst ? n.left : n.right;
        }
        if (which)
            *which = at;
        return std::sqrt(best);
    }
    bool Inside(const float* p) const {
        if (!InBox(p))
            return false;
        double round = 0.0;
        int stack[96], top = 0;
        stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            const float d[3] = {n.middle[0] - p[0], n.middle[1] - p[1], n.middle[2] - p[2]}, dd = meshdump::Dot(d, d);
            if (dd > 16.0f * n.reach * n.reach) {
                round += meshdump::Dot(d, n.area) / (static_cast<double>(dd) * std::sqrt(static_cast<double>(dd)));
                continue;
            }
            if (n.left < 0) {
                for (int t = n.first; t < n.first + n.count; ++t) {
                    double a[3], b[3], c[3];
                    for (int k = 0; k < 3; ++k)
                        a[k] = At(t)[k] - p[k], b[k] = At(t)[3 + k] - p[k], c[k] = At(t)[6 + k] - p[k];
                    const auto dot = [](const double* x, const double* y) { return x[0] * y[0] + x[1] * y[1] + x[2] * y[2]; };
                    const double la = std::sqrt(dot(a, a)), lb = std::sqrt(dot(b, b)), lc = std::sqrt(dot(c, c));
                    const double box = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
                    round += 2.0 * std::atan2(box, la * lb * lc + dot(a, b) * lc + dot(b, c) * la + dot(c, a) * lb);
                }
                continue;
            }
            stack[top++] = n.left, stack[top++] = n.right;
        }
        return round * outward > 2.0 * 3.14159265358979;
    }
};

// Points over a triangle no farther apart than step: along its longest side, row after row up to the corner across from it. What: each point's place and the
// triangle's corner nearest it (0-2).
template <typename What>
inline void Points(const float* const corner[3], float step, What&& what) {
    int from = 0;
    float longest = 0.0f;
    for (int k = 0; k < 3; ++k) {
        const float *a = corner[k], *b = corner[(k + 1) % 3], d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        if (meshdump::Dot(d, d) > longest)
            longest = meshdump::Dot(d, d), from = k;
    }
    longest = std::sqrt(longest);
    const float *a = corner[from], *b = corner[(from + 1) % 3], *c = corner[(from + 2) % 3];
    float flat[9], area[3];
    std::memcpy(flat, a, 12), std::memcpy(flat + 3, b, 12), std::memcpy(flat + 6, c, 12);
    Skin::AreaOf(flat, area);
    const float height = longest > 0.0f ? 2.0f * std::sqrt(meshdump::Dot(area, area)) / longest : 0.0f;
    const int rows = static_cast<int>(std::ceil(height / step));
    for (int r = 0; r <= rows; ++r) {
        const float v = rows ? static_cast<float>(r) / static_cast<float>(rows) : 0.0f;
        const int across = static_cast<int>(std::ceil(longest * (1.0f - v) / step));
        for (int s = 0; s <= across; ++s) {
            const float u = across ? static_cast<float>(s) / static_cast<float>(across) : 0.0f;
            const float w[3] = {(1.0f - v) * (1.0f - u), (1.0f - v) * u, v};
            float p[3];
            for (int k = 0; k < 3; ++k)
                p[k] = w[0] * a[k] + w[1] * b[k] + w[2] * c[k];
            what(p, (from + (w[0] >= w[1] && w[0] >= w[2] ? 0 : w[1] >= w[2] ? 1 : 2)) % 3);
        }
    }
}

// ---- The machete ----
enum Piece { kHandle, kGuard, kBlade, kPieces };
inline const char* const kPieceName[kPieces] = {"handle", "guard", "blade"};
inline Piece PieceAt(float y) { return y > kniferows::kMachete.guard[1] ? kHandle : y > kniferows::kMachete.guard[0] ? kGuard : kBlade; }
struct Machete {
    Skin whole;          // its colour draw, each triangle's piece by its middle
    Skin piece[kPieces]; // ... each piece alone, for how far off it the hand is
};
inline bool LoadMachete(const std::string& dir, Machete& m) {
    knifegrip::Knife k;
    if (!knifegrip::LoadKnife(dir, k, kniferows::kMachete))
        return false;
    m = Machete{};
    for (size_t t = 0; t + 2 < k.tris.size(); t += 3) {
        const float *a = &k.pos[static_cast<size_t>(k.tris[t]) * 3], *b = &k.pos[static_cast<size_t>(k.tris[t + 1]) * 3], *c = &k.pos[static_cast<size_t>(k.tris[t + 2]) * 3];
        const Piece p = PieceAt((a[1] + b[1] + c[1]) / 3.0f);
        m.whole.Add(a, b, c, p), m.piece[p].Add(a, b, c, p);
    }
    m.whole.Build();
    for (Skin& s : m.piece)
        s.Build();
    return true;
}

// ---- The hands ----
// A hand's parts: 0 its palm (with the fingers' roots), 1 + finger * 3 + (joint - 1) each finger's three from the palm out (the thumb's first is the ball of the
// thumb), kCuff the wrist and the cuff behind it (the gloves' 0, 4, 5 and the right's 37, 44).
constexpr int kCuff = 16, kParts = 17;
inline const char* const kPartName[kParts] = {"palm",     "thumb 1",  "thumb 2", "thumb 3", "index 1", "index 2",  "index 3",  "middle 1", "middle 2",
                                              "middle 3", "ring 1",   "ring 2",  "ring 3",  "little 1", "little 2", "little 3", "cuff"};
constexpr int PartOf(int finger, int joint) { return finger < 0 || joint < 1 ? 0 : 1 + finger * 3 + joint - 1; }
struct Hand {
    const char* name = "";
    bool left = false;
    std::vector<knifegrip::Vertex> v;  // bones by the gloves' numbers, 0-22 the left's, 23-44 the right's
    std::vector<int> tris, partOf;     // corners; each vertex's part
};
// In the rows' order (kniferows.h Fist): Dima's right, his left, the Marines' right, their left.
constexpr int kHands = 4;
inline const char* const kHandName[kHands] = {"Dima's right", "Dima's left", "the Marines' right", "the Marines' left"};
inline bool LoadHand(const Folders& from, int which, Hand& h) {
    h = Hand{};
    h.name = kHandName[which], h.left = which % 2 == 1;
    if (!(which < 2 ? knifegrip::LoadDimaHand(from.dima, h.v, h.tris, h.left) : knifegrip::LoadGlove(from.gloves, h.v, h.tris, h.left)))
        return false;
    h.partOf.reserve(h.v.size());
    for (const knifegrip::Vertex& v : h.v)
        h.partOf.push_back(v.main == 0 || v.main == 4 || v.main == 5 || v.main == 37 || v.main == 44 ? kCuff : PartOf(v.finger, v.depth));
    return true;
}
// The hand's table as drawn on its glove's own bones (45 of the gloves' palette, the other side's the identity).
inline void Palette(bool left, const float (*table)[12], std::vector<float>& palette) {
    static constexpr float kIdentity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    palette.resize(45 * 12);
    for (int b = 0; b < 45; ++b)
        std::memcpy(&palette[static_cast<size_t>(b) * 12], kIdentity, 48);
    if (left) {
        float mirrored[handpose::kBones][12];
        handpose::RightToLeft(table, mirrored);
        std::memcpy(palette.data(), mirrored, sizeof(mirrored));
    } else {
        std::memcpy(&palette[handpose::kRightFirst * 12], table, sizeof(float) * handpose::kRightBones * 12);
    }
}
// From the palm's space to the machete's, the machete on that hand as skin.cpp puts it (knifehand::Place).
inline bool OntoMachete(bool left, const float* rel, float* onto) {
    static constexpr float kIdentity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    float placed[12];
    knifehand::Place(left ? 0 : 1, kIdentity, rel, placed);
    return knifehand::Invert(placed, onto);
}
inline void Posed(const std::vector<knifegrip::Vertex>& v, const std::vector<float>& palette, const float* onto, std::vector<float>& out) {
    out.resize(v.size() * 3);
    for (size_t i = 0; i < v.size(); ++i) {
        float sum[3] = {}, w = 0.0f;
        for (int s = 0; s < 4; ++s) {
            if (v[i].weight[s] <= 0.0f || v[i].bone[s] < 0 || v[i].bone[s] >= 45)
                continue;
            float p[3];
            knifehand::Transform(&palette[static_cast<size_t>(v[i].bone[s]) * 12], v[i].pos, p);
            for (int k = 0; k < 3; ++k)
                sum[k] += v[i].weight[s] * p[k];
            w += v[i].weight[s];
        }
        for (int k = 0; k < 3; ++k)
            sum[k] = w > 0.0f ? sum[k] / w : v[i].pos[k];
        knifehand::Transform(onto, sum, &out[i * 3]);
    }
}

// ---- The measure ----
struct Part {
    float in = 0.0f, has = 0.0f;       // m: the deepest of its skin in the machete; the deepest of the machete in it (its nearest face that part's)
    float off = 1e9f;                  // m: with neither, the nearest its skin comes to the machete
    float inAt[3] = {}, hasAt[3] = {}; // where on the machete (its own space)
    float Deepest() const { return std::max(in, has); }
    float On() const { return Deepest() > 0.0f ? -Deepest() : off; }  // off it (above 0) or the deepest in it (below)
};
struct Measured {
    Part part[kParts];
    float piece[kPieces] = {1e9f, 1e9f, 1e9f};  // m: the nearest the hand's skin comes to the handle, the guard, the blade (0: a point of it inside the machete nearest that piece)
    float Deepest() const {
        float d = 0.0f;
        for (const Part& p : part)
            d = std::max(d, p.Deepest());
        return d;
    }
};
// Every part's points step apart; then four times as close on the triangles that may have its deepest (or its nearest) between them, and round the deepest point of
// the machete in each part: the depths are good to a few hundredths of a millimetre at the usual step.
inline Measured Measure(const Hand& h, const float (*table)[12], const float* rel, const Machete& machete, float step = kStep) {
    Measured m;
    std::vector<float> palette, at;
    float onto[12];
    if (!OntoMachete(h.left, rel, onto))
        return m;
    Palette(h.left, table, palette);
    Posed(h.v, palette, onto, at);
    const size_t count = h.tris.size() / 3;
    const auto cornersOf = [&](size_t t, const float* corner[3]) {
        for (size_t c = 0; c < 3; ++c)
            corner[c] = &at[static_cast<size_t>(h.tris[t * 3 + c]) * 3];
    };
    // One triangle of the skin: its parts' depths; what comes back is its own deepest (above 0) or its nearest (below).
    const auto look = [&](size_t t, float apart) {
        const float* corner[3];
        cornersOf(t, corner);
        float deepest = 0.0f, nearest = 1e9f;
        Points(corner, apart, [&](const float* p, int c) {
            Part& part = m.part[h.partOf[static_cast<size_t>(h.tris[t * 3 + static_cast<size_t>(c)])]];
            if (machete.whole.Inside(p)) {
                int face = -1;
                const float d = machete.whole.Nearest(p, 0.1f, &face);
                deepest = std::max(deepest, d);
                if (d > part.in)
                    part.in = d, std::memcpy(part.inAt, p, 12);
                if (face >= 0)
                    m.piece[machete.whole.part[static_cast<size_t>(face)]] = 0.0f;
            } else {
                const float d = machete.whole.Nearest(p, std::max(part.off, std::min(nearest, part.off + 2.0f * step)));
                nearest = std::min(nearest, d), part.off = std::min(part.off, d);
            }
            for (int k = 0; k < kPieces; ++k)
                m.piece[k] = machete.piece[k].Nearest(p, m.piece[k]);
        });
        return deepest > 0.0f ? deepest : -nearest;
    };
    Skin skin;
    float handLo[3] = {1e9f, 1e9f, 1e9f}, handHi[3] = {-1e9f, -1e9f, -1e9f};
    std::vector<float> reached(count);
    for (size_t t = 0; t < count; ++t) {
        const float* corner[3];
        cornersOf(t, corner);
        for (const float* c : corner)
            for (int k = 0; k < 3; ++k)
                handLo[k] = std::min(handLo[k], c[k]), handHi[k] = std::max(handHi[k], c[k]);
        skin.Add(corner[0], corner[1], corner[2], static_cast<int>(t));
        reached[t] = look(t, step);
    }
    for (size_t t = 0; t < count; ++t) {
        bool closer = false;
        for (size_t c = 0; c < 3; ++c) {
            const Part& part = m.part[h.partOf[static_cast<size_t>(h.tris[t * 3 + c])]];
            closer = closer || reached[t] + 0.75f * step > (part.in > 0.0f ? part.in : -part.off);
        }
        if (closer)
            look(t, step * 0.25f);
    }
    skin.Build();
    // A point of the machete: in the hand, how deep and in which part (its nearest face's corner nearest it).
    int on[kParts];
    const auto has = [&](const float* p, int triangle) {
        if (!skin.Inside(p))
            return;
        int face = -1;
        const float d = skin.Nearest(p, 0.1f, &face);
        if (face < 0)
            return;
        const size_t first = static_cast<size_t>(skin.part[static_cast<size_t>(face)]) * 3;
        float best = 1e9f;
        int which = 0;
        for (size_t c = 0; c < 3; ++c) {
            const float* q = skin.At(face) + c * 3;
            const float e[3] = {p[0] - q[0], p[1] - q[1], p[2] - q[2]}, dd = meshdump::Dot(e, e);
            if (dd < best)
                best = dd, which = h.partOf[static_cast<size_t>(h.tris[first + c])];
        }
        Part& part = m.part[which];
        if (d > part.has)
            part.has = d, std::memcpy(part.hasAt, p, 12), on[which] = triangle;
    };
    for (int t = 0; t < machete.whole.Count(); ++t) {
        const float* f = machete.whole.At(t);
        const float* corner[3] = {f, f + 3, f + 6};
        bool meets = true;
        for (int k = 0; k < 3; ++k)
            meets = meets && std::max({f[k], f[3 + k], f[6 + k]}) >= handLo[k] && std::min({f[k], f[3 + k], f[6 + k]}) <= handHi[k];
        if (meets)
            Points(corner, step, [&](const float* p, int) { has(p, t); });
    }
    for (int q = 0; q < kParts; ++q) {
        if (m.part[q].has <= 0.0f)
            continue;
        const float* f = machete.whole.At(on[q]);
        float middle[3], along[3] = {f[3] - f[0], f[4] - f[1], f[5] - f[2]}, over[3], flat[3];
        std::memcpy(middle, m.part[q].hasAt, 12);
        Skin::AreaOf(f, flat);
        meshdump::Normalize(along), meshdump::Normalize(flat);
        meshdump::Cross(flat, along, over);
        for (int i = -4; i <= 4; ++i)
            for (int j = -4; j <= 4; ++j) {
                float p[3], back[3];
                for (int k = 0; k < 3; ++k)
                    p[k] = middle[k] + 0.25f * step * (static_cast<float>(i) * along[k] + static_cast<float>(j) * over[k]);
                knifegrip::Nearest(p, f, f + 3, f + 6, back);
                if (std::fabs(p[0] - back[0]) + std::fabs(p[1] - back[1]) + std::fabs(p[2] - back[2]) < 1e-5f)  // (still on the face)
                    has(p, on[q]);
            }
    }
    return m;
}
// The farthest two of a hand's tables put a point of the palm apart (mm): the same hand but for rounding, or not.
inline float TablesApart(const float (*a)[12], const float (*b)[12]) {
    float most = 0.0f;
    for (int k = 0; k < knifehand::kBones; ++k) {
        float p[3], q[3];
        knifehand::Transform(a[k], knifehand::kRightPalm, p), knifehand::Transform(b[k], knifehand::kRightPalm, q);
        const float d[3] = {p[0] - q[0], p[1] - q[1], p[2] - q[2]};
        most = std::max(most, 1000.0f * std::sqrt(meshdump::Dot(d, d)));
    }
    return most;
}
// What the rows keep of a measure (kniferows.h Fist::on, mm: off it above 0, the deepest in it below): the palm with the ball of the thumb, then the last part of
// the thumb, the index, the middle, the ring and the little finger.
inline void OnIt(const Measured& m, float on[6]) {
    const Part &palm = m.part[0], &ball = m.part[PartOf(0, 1)];
    on[0] = 1000.0f * (palm.Deepest() > 0.0f || ball.Deepest() > 0.0f ? -std::max(palm.Deepest(), ball.Deepest()) : std::min(palm.off, ball.off));
    for (int f = 0; f < 5; ++f)
        on[1 + f] = 1000.0f * m.part[PartOf(f, 3)].On();
}
inline void Say(const char* what, const Hand& h, const Measured& m) {
    std::printf("%s, %s: the deepest %.2f mm; the guard %.1f mm off, the blade %.1f (each part: its skin in the machete / the machete in it, mm; or how far off it)\n   ",
                what, h.name, m.Deepest() * 1000.0f, m.piece[kGuard] * 1000.0f, m.piece[kBlade] * 1000.0f);
    for (int p = 0; p < kParts; ++p) {
        if (m.part[p].Deepest() > 0.0f)
            std::printf(" %s %.2f/%.2f;", kPartName[p], m.part[p].in * 1000.0f, m.part[p].has * 1000.0f);
        else
            std::printf(" %s %.1f off;", kPartName[p], m.part[p].off * 1000.0f);
        if (p % 6 == 5)
            std::printf("\n   ");
    }
    std::printf("\n");
}

// How far the Marines' fingers go into each other beyond their glove as made (mm: the most of any two, and which; magbase.h FingersInto, what every magazine's
// hold is held to, kIntoMost). False: no dump.
inline bool FingersInto(const Folders& from, bool left, const float (*table)[12], float* most, int pair[2]) {
    std::vector<magbase::GloveVertex> glove;
    std::vector<int> tris;
    magbase::FingerSkins skins;
    if (!(left ? meshdump::LoadGlove(from.gloves, glove, tris) : magbase::LoadRightGlove(from.gloves, glove, tris)) || !magbase::BuildSkins(glove, tris, !left, skins))
        return false;
    float mirrored[handpose::kBones][12];
    std::vector<float> posed;
    handpose::RightToLeft(table, mirrored);
    magbase::PoseByTable(glove, !left, mirrored, posed);
    magbase::Into into;
    magbase::FingersInto(skins, posed, into);
    *most = into.Most();
    for (int a = 0; a < 5; ++a)
        for (int b = 0; b < 5; ++b)
            if (a != b && into.mm[a][b] == *most)
                pair[0] = a, pair[1] = b;
    return true;
}

// ---- Where the fist comes from ----
// The fist's hand and rest are the game's own (kniferows.h kMacheteHoldHand, kMacheteHold.rel) turned and moved, nothing else: the thumb rolled about its
// first bone's line, swung at its base and bent at its three joints, each finger swung at its knuckle and bent at its three (the turns of handpose.cpp on the left
// glove's layout, put back on the right), the hand moved and turned on the machete about kMiddle (its own middle in the game's hold: the mean of Dima's
// right hand's vertices on the machete as the left hand has it).
inline constexpr float kMiddle[3] = {0.0158f, 0.0260f, -0.0052f};
inline void About(const float* axis, float degrees, const float* at, float* m) {
    const float a = degrees * armik::kDeg, c = std::cos(a), s = std::sin(a), t = 1.0f - c, x = axis[0], y = axis[1], z = axis[2];
    const float r[9] = {t * x * x + c, t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c, t * y * z - s * x, t * x * z - s * y, t * y * z + s * x, t * z * z + c};
    for (int i = 0; i < 3; ++i) {
        std::memcpy(m + i * 4, r + i * 3, 12);
        m[i * 4 + 3] = at[i] - (r[i * 3] * at[0] + r[i * 3 + 1] * at[1] + r[i * 3 + 2] * at[2]);
    }
}
inline void HandFrom(const float (*game)[12], const kniferows::Fist& fist, float (*out)[12]) {
    float left[handpose::kBones][12];
    handpose::RightToLeft(game, left);
    float joints[5][4][3], line[3], axis[3], at[3], roll[12];
    handpose::Joints(joints);
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) == 0 && handpose::DepthOf(b) == 1) {
            for (int k = 0; k < 3; ++k)
                line[k] = joints[0][1][k] - joints[0][0][k];
            for (int i = 0; i < 3; ++i)
                axis[i] = left[b][i * 4] * line[0] + left[b][i * 4 + 1] * line[1] + left[b][i * 4 + 2] * line[2];
            meshdump::Normalize(axis);
            knifehand::Transform(left[b], joints[0][0], at);
        }
    About(axis, fist.thumb[2], at, roll);
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) == 0 && handpose::DepthOf(b) >= 1)
            knifehand::Compose(roll, left[b], left[b]);
    handpose::SwingFinger(left, 0, fist.thumb[1]);
    const float thumb[3] = {fist.thumb[0], fist.thumb[3], fist.thumb[4]};
    handpose::BendFingerJoints(left, 0, thumb);
    for (int f = 0; f < 4; ++f) {
        handpose::SwingFinger(left, 1 + f, fist.finger[f][3]);
        handpose::BendFingerJoints(left, 1 + f, fist.finger[f]);
    }
    handpose::LeftToRight(left, out);
}
inline void RelFrom(const float* gameRel, const kniferows::Fist& fist, float* out) {
    static constexpr float kIdentity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    float onto[12], turn[12], moved[12];
    OntoMachete(true, gameRel, onto);
    const float* t = fist.turned;
    const float degrees = std::sqrt(meshdump::Dot(t, t)), axis[3] = {t[0] / degrees, t[1] / degrees, t[2] / degrees};
    About(axis, degrees, kMiddle, turn);
    for (int k = 0; k < 3; ++k)
        turn[k * 4 + 3] += fist.moved[k] * 0.001f;
    knifehand::Compose(turn, onto, moved);
    // (The left hand's place on the machete back as the right palm's rel: Place's own mirror undone, its inverse put through it again.)
    float hold[12];
    knifehand::Invert(moved, hold);
    knifehand::Place(0, kIdentity, hold, out);
}

// ---- How it goes round the handle ----
// The right hand's table with the machete at rel on its palm, by the glove's own joints (handpose::RightJoints). How steep each finger's last bone, from its last
// joint to its tip, stands to the handle's broad flat (the blade's own plane), the index to the little finger, degrees: 0 lying along it, 90 straight off it.
inline void LastBones(const float (*table)[12], const float* rel, float degrees[4]) {
    float joints[5][4][3], onto[12];
    handpose::RightJoints(joints);
    for (int f = 0; f < 4; ++f)
        degrees[f] = 90.0f;
    if (!OntoMachete(false, rel, onto))
        return;
    for (int b = 0; b < handpose::kRightBones; ++b) {
        const int f = handpose::kRightFinger[b];
        if (f < 1 || handpose::kRightDepth[b] != 3)
            continue;
        float end[2][3], line[3];
        for (int e = 0; e < 2; ++e) {
            float p[3];
            knifehand::Transform(table[b], joints[f][2 + e], p), knifehand::Transform(onto, p, end[e]);
        }
        for (int k = 0; k < 3; ++k)
            line[k] = end[1][k] - end[0][k];
        meshdump::Normalize(line);
        degrees[f - 1] = std::asin(std::min(1.0f, std::fabs(line[2]))) / armik::kDeg;
    }
}
// How far the hand's way (from its palm's middle to the middle finger's knuckle), seen along the blade, stands off the blade's flat: degrees, above 0 to the one
// side of it, below to the other. (The palm's own bone is the identity in every table here.)
inline float OffTheFlat(const float* rel) {
    float joints[5][4][3], onto[12], palm[3], knuckle[3];
    handpose::RightJoints(joints);
    if (!OntoMachete(false, rel, onto))
        return 90.0f;
    knifehand::Transform(onto, knifehand::kRightPalm, palm), knifehand::Transform(onto, joints[2][0], knuckle);
    return std::atan2(knuckle[2] - palm[2], palm[0] - knuckle[0]) / armik::kDeg;
}

// ---- The wrist ----
// What's drawn behind the hand, moved by the solved arm's bones as skin.cpp moves them (kGlovesForearm, kBareForearm, kSleevesForearm; Dima's draws by the
// skeleton's bones: dimaarms.h): the hand itself, the forearm's elbow end, its twist bones A and B (a third and two thirds of the hand's twist). Only the triangles no
// bone of the upper arm moves.
enum ArmBone : int8_t { kOfHand, kElbowEnd, kTwistA, kTwistB, kNotHere = -1 };
struct Arm {
    struct V {
        float pos[3], weight[4];
        int8_t on[4];
    };
    const char* name = "";
    bool left = false;
    std::vector<V> v;
    std::vector<int> tris;
};
constexpr int kArms = 8;
inline const char* const kArmName[kArms] = {"Dima's right cuff",        "Dima's left cuff",        "Dima's right sleeve",              "Dima's left sleeve",
                                            "the Marines' right cuff", "the Marines' left cuff", "the Marines' bare right forearm", "the Marines' bare left forearm"};
// The skeleton's bone (dimaarms.h's numbers) as the solved arm's: the wrist 49 and 122 on B, the forearm's 48 and 121 on A, its own 47, 77, 120 and 150 on the
// elbow end, the palm and the fingers the hand's.
inline int8_t ArmOfSkeleton(int bone, bool left) {
    if (left)
        return bone == 49 ? kTwistB : bone == 48 ? kTwistA : bone == 47 || bone == 77 ? kElbowEnd : bone >= 50 && bone <= 74 ? kOfHand : kNotHere;
    return bone == 122 ? kTwistB : bone == 121 ? kTwistA : bone == 120 || bone == 150 ? kElbowEnd : bone >= 123 && bone <= 147 ? kOfHand : kNotHere;
}
inline int8_t ArmOfGlove(int bone, bool left) {
    if (left)
        return bone == 0 ? kTwistB : bone == 4 ? kTwistA : bone == 5 ? kElbowEnd : bone < handpose::kBones ? kOfHand : kNotHere;
    return bone == 37 ? kTwistB : bone == 44 ? kTwistA : bone >= handpose::kRightFirst && bone < handpose::kRightFirst + handpose::kRightBones ? kOfHand : kNotHere;
}
// The Marines' bare forearms' palette entries (the draw 2016 from 13035: skin.cpp's kBareForearm), the left's 0-9, the right's 10-17.
inline int8_t ArmOfBare(int entry, bool left) {
    constexpr int8_t kOf[18] = {kElbowEnd, kNotHere, kTwistA, kElbowEnd, kTwistB, kNotHere, kNotHere, kNotHere, kOfHand, kOfHand,
                                kElbowEnd, kNotHere, kTwistA, kElbowEnd, kTwistB, kNotHere, kNotHere, kOfHand};
    return entry < 18 && (entry < 10) == left ? kOf[entry] : static_cast<int8_t>(kNotHere);
}
inline bool LoadArm(const Folders& from, int which, Arm& a) {
    a = Arm{};
    a.name = kArmName[which], a.left = which % 2 == 1;
    const bool dimas = which < 4, cuff = which % 4 < 2;
    const int draw = cuff ? static_cast<int>(dimaarms::kGloves) : 4;  // (his gloves, his sleeves: dimaarms.h kDraws)
    const int count = dimas ? static_cast<int>(dimaarms::kDraws[draw].count) : cuff ? meshdump::kGloveCount : 2016;
    const int start = dimas ? static_cast<int>(dimaarms::kDraws[draw].start) : cuff ? meshdump::kGloveFirst : 13035;
    const std::string name = (dimas ? from.dima : from.gloves) + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_";
    const auto vb = meshdump::ReadAll(name + "vb0.bin"), ib = meshdump::ReadAll(name + "ib.bin");
    std::ifstream text(name + "dump.txt");
    size_t offset = 0, stride = 0;
    for (std::string line; std::getline(text, line) && !stride;) {
        std::istringstream in(line);
        std::string word, x, y;
        int slot = 0;
        in >> word;
        if (word == "vb")
            in >> slot >> x >> stride >> y >> offset;
    }
    if (vb.empty() || stride < 16 || ib.size() < (static_cast<size_t>(start) + static_cast<size_t>(count)) * 2)
        return false;
    std::vector<int> index(65536, -1);
    for (int j = start; j + 2 < start + count; j += 3) {
        int corner[3];
        bool whole = true, arm = false;
        for (int c = 0; c < 3 && whole; ++c) {
            uint16_t v;
            std::memcpy(&v, &ib[2 * static_cast<size_t>(j + c)], 2);
            if (offset + (v + 1u) * stride > vb.size()) {
                whole = false;
                break;
            }
            const uint8_t* o = &vb[offset + v * stride];
            if (index[v] < 0) {
                Arm::V x{};
                uint16_t h[3];
                std::memcpy(h, o, 6);
                for (int k = 0; k < 3; ++k)
                    x.pos[k] = meshdump::Half(h[k]);
                for (int s = 0; s < 4; ++s) {
                    const int e = o[8 + s];
                    x.weight[s] = o[12 + s] / 255.0f;
                    x.on[s] = !dimas ? (cuff ? ArmOfGlove(e, a.left) : ArmOfBare(e, a.left))
                              : e < dimaarms::kDraws[draw].boneCount ? ArmOfSkeleton(dimaarms::kDraws[draw].bones[e], a.left)
                                                                     : static_cast<int8_t>(kNotHere);
                }
                index[v] = static_cast<int>(a.v.size());
                a.v.push_back(x);
            }
            const Arm::V& x = a.v[static_cast<size_t>(index[v])];
            for (int s = 0; s < 4; ++s)
                if (x.weight[s] > 0.0f)
                    whole = whole && x.on[s] != kNotHere, arm = arm || x.on[s] > kOfHand;
            corner[c] = index[v];
        }
        if (whole && arm)
            a.tris.insert(a.tris.end(), corner, corner + 3);
    }
    return !a.tris.empty();
}
// A wrist: its flexion (towards the palm; extension below 0), its deviation (towards the little finger) and the hand's twist about the forearm, degrees.
struct Wrist {
    float flexion, deviation, twist;
};
// Round the edge of the range the arm solver lets a wrist bend to (its ellipse: armik.h Params), every `round` degrees round it, half way out to it, and
// straight, the hand twisted `twist` degrees at a time up to kTwistMost either way (a forearm turns no further).
constexpr float kTwistMost = 90.0f;
inline std::vector<Wrist> Wrists(float round, float twist) {
    const armik::Params range;
    std::vector<Wrist> out;
    for (float t = -kTwistMost; t <= kTwistMost + 0.1f; t += twist) {
        out.push_back({0.0f, 0.0f, t});
        for (const float share : {0.5f, 1.0f})
            for (float a = 0.0f; a < 359.9f; a += round) {
                const float f = share * std::cos(a * armik::kDeg), d = share * std::sin(a * armik::kDeg);
                out.push_back({f * (f < 0.0f ? range.ext : range.flex), d * (d < 0.0f ? range.radial : range.ulnar), t});
            }
    }
    return out;
}
// An arm against the machete over those wrists, the hand as it holds it: the nearest it comes (m), how many wrists have a point of it inside the machete.
struct Behind {
    float off = 1.0f;
    int in = 0;
    Wrist at{};
    Piece piece = kHandle;
};
inline Behind Against(const Arm& a, const float* rel, const Machete& machete, const std::vector<Wrist>& wrists, float step = 0.002f) {
    Behind out;
    static constexpr float kIdentity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    float onto[12], along[3], flex[3], ulnar[3];
    if (!OntoMachete(a.left, rel, onto))
        return out;
    armik::WristAxes(!a.left, along, flex, ulnar);
    const float at[3] = {a.left ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
    std::vector<float> posed(a.v.size() * 3);
    for (const Wrist& w : wrists) {
        // The hand bent on a forearm left as the glove is made, then all of it back with the hand.
        float hand[12], back[12], bone[4][12];
        std::memcpy(hand, kIdentity, sizeof(hand));
        armik::BendWrist(hand, !a.left, w.flexion, w.deviation, w.twist);
        if (!knifehand::Invert(hand, back))
            continue;
        std::memcpy(bone[kOfHand], kIdentity, 48), std::memcpy(bone[kElbowEnd], back, 48);
        for (int k = 0; k < 2; ++k) {
            float share[12];
            About(along, w.twist * static_cast<float>(k + 1) / 3.0f, at, share);
            knifehand::Compose(back, share, bone[kTwistA + k]);
        }
        for (size_t i = 0; i < a.v.size(); ++i) {
            float sum[3] = {}, whole = 0.0f;
            for (int s = 0; s < 4; ++s) {
                if (a.v[i].weight[s] <= 0.0f || a.v[i].on[s] == kNotHere)
                    continue;
                float p[3];
                knifehand::Transform(bone[a.v[i].on[s]], a.v[i].pos, p);
                for (int k = 0; k < 3; ++k)
                    sum[k] += a.v[i].weight[s] * p[k];
                whole += a.v[i].weight[s];
            }
            for (float& x : sum)
                x /= whole > 0.0f ? whole : 1.0f;
            knifehand::Transform(onto, sum, &posed[i * 3]);
        }
        bool in = false;
        const Skin::Node& box = machete.whole.nodes[0];
        for (size_t t = 0; t + 2 < a.tris.size(); t += 3) {
            const float* corner[3];
            for (int c = 0; c < 3; ++c)
                corner[c] = &posed[static_cast<size_t>(a.tris[t + static_cast<size_t>(c)]) * 3];
            bool meets = true;
            for (int k = 0; k < 3; ++k)
                meets = meets && std::max({corner[0][k], corner[1][k], corner[2][k]}) >= box.lo[k] - out.off &&
                       std::min({corner[0][k], corner[1][k], corner[2][k]}) <= box.hi[k] + out.off;
            if (!meets)
                continue;
            Points(corner, step, [&](const float* p, int) {
                int face = -1;
                in = in || machete.whole.Inside(p);
                const float d = machete.whole.Nearest(p, out.off, &face);
                if (face >= 0)
                    out.off = d, out.at = w, out.piece = static_cast<Piece>(machete.whole.part[static_cast<size_t>(face)]);
            });
        }
        out.in += in;
    }
    return out;
}

}  // namespace fistcheck
