#pragma once
// What the fit's search reads: the least, at each place by the hand, of how far it is from the part and the gun over the poses and both hands.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "check.h"
#include "fit.h"
#include "gun.h"
#include "hand.h"

// The box of both hands where the table has them, in the hand's own place on the part.
inline void HandBox(const std::vector<const HandMesh*>& hands, const float (*whole)[12], const float* place, float room, float* lo, float* hi) {
    for (int k = 0; k < 3; ++k)
        lo[k] = 1e9f, hi[k] = -1e9f;
    for (const HandMesh* h : hands) {
        std::vector<float> at;
        PoseAll(*h, whole, place, at);
        for (int v : h->tris)  // (only what's drawn: the dump has the other hand's corners too)
            for (size_t k = 0; k < 3; ++k)
                lo[k] = std::min(lo[k], at[static_cast<size_t>(v) * 3 + k]), hi[k] = std::max(hi[k], at[static_cast<size_t>(v) * 3 + k]);
    }
    for (int k = 0; k < 3; ++k)
        lo[k] -= room, hi[k] += room;
}

inline void MakeGrids(Fitter& f, const Gun& g, const std::vector<Pose>& poses, bool right, float mirror, const float* lo, const float* hi, float cell = 0.001f) {
    const int sides = right ? 2 : 1;
    std::vector<float> slides;
    for (const Pose& p : poses)
        if (std::find(slides.begin(), slides.end(), p.slide) == slides.end())
            slides.push_back(p.slide);
    auto corners = [&](auto each) {
        for (int c = 0; c < 8; ++c) {
            const float p[3] = {c & 1 ? hi[0] : lo[0], c & 2 ? hi[1] : lo[1], c & 4 ? hi[2] : lo[2]};
            each(p);
        }
    };
    float box[3][2][3];
    for (auto& b : box)
        for (int k = 0; k < 3; ++k)
            b[0][k] = 1e9f, b[1][k] = -1e9f;
    auto grow = [](float (*b)[3], const float* q) {
        for (int k = 0; k < 3; ++k)
            b[0][k] = std::min(b[0][k], q[k]), b[1][k] = std::max(b[1][k], q[k]);
    };
    std::vector<std::array<float, 12>> undo(poses.size());
    for (size_t i = 0; i < poses.size(); ++i)
        InvertRigid(poses[i].carry, undo[i].data());
    for (int s = 0; s < sides; ++s) {
        for (float slide : slides)
            corners([&](const float* p) {
                float q[3];
                OnPart(p, s, mirror, slide, q), grow(box[0], q);
            });
        for (size_t i = 0; i < poses.size(); ++i)
            corners([&](const float* p) {
                if (!poses[i].Of(s))
                    return;
                float q[3], x[3];
                OnPart(p, s, mirror, poses[i].slide, q), ApplyM(poses[i].part, q, x), grow(box[2], x);
                ApplyM(undo[i].data(), x, x), grow(box[1], x);
            });
    }
    Grid on[3];
    for (int w = 0; w < 3; ++w) {
        if (!g.bare[w].Count())
            continue;
        SignedGrid(g.surf[w], g.bare[w], box[w][0], box[w][1], cell, 0.004f, on[w]);
    }
    f.all.Make(lo, hi, cell), f.part.Make(lo, hi, cell), f.rest0.Make(lo, hi, cell);
    ParallelFor(static_cast<size_t>(f.all.n[1]) * static_cast<size_t>(f.all.n[2]), [&](size_t row) {
        const int y = static_cast<int>(row % static_cast<size_t>(f.all.n[1])), z = static_cast<int>(row / static_cast<size_t>(f.all.n[1]));
        for (int i = 0; i < f.all.n[0]; ++i) {
            const float p[3] = {lo[0] + static_cast<float>(i) * cell, lo[1] + static_cast<float>(y) * cell, lo[2] + static_cast<float>(z) * cell};
            float q[3], x[3], l[3];
            OnPart(p, 0, mirror, poses[0].slide, q);
            const float atPart = on[0].At(q);
            ApplyM(poses[0].part, q, x);
            const float atRest = on[2].v.empty() ? 1.0f : on[2].At(x);
            float least = 1.0f;
            for (int s = 0; s < sides; ++s) {
                for (float slide : slides)
                    OnPart(p, s, mirror, slide, q), least = std::min(least, on[0].At(q));
                for (size_t k = 0; k < poses.size(); ++k) {
                    if (!poses[k].Of(s))
                        continue;
                    OnPart(p, s, mirror, poses[k].slide, q), ApplyM(poses[k].part, q, x);
                    if (!on[2].v.empty())
                        least = std::min(least, on[2].At(x));
                    if (!on[1].v.empty())
                        ApplyM(undo[k].data(), x, l), least = std::min(least, on[1].At(l));
                }
            }
            const size_t at = f.all.Index(i, y, z);
            f.all.v[at] = least, f.part.v[at] = atPart, f.rest0.v[at] = atRest;
        }
    });
}

// Which way the part's faces look where each touching set lay on it (as the table, its unnatural fingers laid, has the first hand), and a grid for each way.
inline void MakeFaces(Fitter& f, const Gun& g, const float (*whole)[12], const float* place, const std::vector<Pose>& poses, const float* lo, const float* hi) {
    const HandMesh& m = *f.hands[0];
    PosedHand posed;
    BuildPosed(m, whole, place, posed);
    std::vector<SkinPoint> skin;
    SkinPoints(posed.all, 0.002f, skin);
    struct Near {
        float d = 1.0f, n[3] = {};
    } best[kSets];
    for (const SkinPoint& s : skin) {
        if (f.wants.touch[s.set] <= 0.0f)
            continue;
        float q[3];
        OnPart(s.p, 0, 0.0f, poses[0].slide, q);
        const bool in = g.surf[0].In(q);
        int tri = -1;
        float d = g.bare[0].Nearest(q, 0.05f, &tri);
        if (in)
            d = -d;
        if (tri < 0 || d >= best[s.set].d)
            continue;
        const float* a = g.bare[0].Tri(tri);
        float e1[3], e2[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross3(e1, e2, best[s.set].n);
        meshdump::Normalize(best[s.set].n);
        for (float& x : best[s.set].n)
            x *= g.surf[0].sign;
        best[s.set].d = d;
    }
    f.faces.clear();
    std::vector<std::array<float, 3>> ways;
    std::vector<std::vector<float>> boxes;  // (each way's own box, if asked for with one)
    for (int s = 0; s < kSets; ++s) {
        f.faceOf[s] = -1;
        if (f.wants.touch[s] <= 0.0f || (best[s].d >= 1.0f && f.wants.on[s].empty()))
            continue;
        if (!f.wants.on[s].empty()) {
            const std::vector<float>& on = f.wants.on[s];
            std::array<float, 3> n{on[0], on[1], on[2]};
            meshdump::Normalize(n.data());
            ways.resize(boxes.size()), ways.push_back(n), boxes.push_back(std::vector<float>(on.begin() + 3, on.end()));
            f.faceOf[s] = static_cast<int>(ways.size()) - 1;
            std::printf(" %s asked on (%.2f %.2f %.2f)", kSetName[s], n[0], n[1], n[2]);
            continue;
        }
        for (size_t k = 0; k < ways.size(); ++k)
            if (boxes[k].empty() && Dot3(ways[k].data(), best[s].n) > 0.94f)
                f.faceOf[s] = static_cast<int>(k);
        if (f.faceOf[s] < 0)
            f.faceOf[s] = static_cast<int>(ways.size()), ways.push_back({best[s].n[0], best[s].n[1], best[s].n[2]}), boxes.emplace_back();
        std::printf(" %s on (%.2f %.2f %.2f)", kSetName[s], ways[static_cast<size_t>(f.faceOf[s])][0], ways[static_cast<size_t>(f.faceOf[s])][1], ways[static_cast<size_t>(f.faceOf[s])][2]);
    }
    std::printf("\n");
    for (size_t k = 0; k < ways.size(); ++k) {
        const std::array<float, 3>& way = ways[k];
        Surface some;
        for (size_t t = 0; t < g.bare[0].Count(); ++t) {
            const float* a = g.bare[0].Tri(static_cast<int>(t));
            float e1[3], e2[3], n[3];
            Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross3(e1, e2, n);
            meshdump::Normalize(n);
            if (Dot3(n, way.data()) * g.surf[0].sign <= 0.64f)  // (50 degrees)
                continue;
            if (boxes[k].size() == 6) {  // (cut fine, so a long triangle isn't let in or kept out whole)
                std::vector<std::array<float, 9>> bits{{a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]}};
                for (int cut = 0; cut < 4; ++cut) {
                    std::vector<std::array<float, 9>> finer;
                    for (const auto& b : bits) {
                        float m[3][3];
                        for (int e = 0; e < 3; ++e)
                            for (int i = 0; i < 3; ++i)
                                m[e][i] = 0.5f * (b[static_cast<size_t>(e * 3 + i)] + b[static_cast<size_t>(((e + 1) % 3) * 3 + i)]);
                        finer.push_back({b[0], b[1], b[2], m[0][0], m[0][1], m[0][2], m[2][0], m[2][1], m[2][2]});
                        finer.push_back({m[0][0], m[0][1], m[0][2], b[3], b[4], b[5], m[1][0], m[1][1], m[1][2]});
                        finer.push_back({m[2][0], m[2][1], m[2][2], m[1][0], m[1][1], m[1][2], b[6], b[7], b[8]});
                        finer.push_back({m[0][0], m[0][1], m[0][2], m[1][0], m[1][1], m[1][2], m[2][0], m[2][1], m[2][2]});
                    }
                    bits.swap(finer);
                }
                for (const auto& b : bits) {
                    bool in = true;
                    for (size_t i = 0; i < 3; ++i) {
                        const float mid = (b[i] + b[i + 3] + b[i + 6]) / 3.0f;
                        in = in && mid >= boxes[k][i] && mid <= boxes[k][i + 3];
                    }
                    if (in)
                        some.Add(&b[0], &b[3], &b[6], 0);
                }
                continue;
            }
            some.Add(a, a + 3, a + 6, 0);
        }
        some.Build();
        if (!some.Count())
            std::printf("no such face of the part: %.2f %.2f %.2f\n", way[0], way[1], way[2]);
        // (in the part's own space: the hand's place at rest but for a slide)
        const float by = poses[0].slide, from[3] = {lo[0], lo[1], lo[2] + by}, to[3] = {hi[0], hi[1], hi[2] + by};
        f.faces.emplace_back();
        SignedGrid(g.surf[0], some, from, to, 0.0015f, 0.003f, f.faces.back());
        f.faces.back().lo[2] -= by;
    }
}

// The long way of what's held, pointing down (a magazine's way out of the gun).
inline void LongWay(const Gun& g, float* out) {
    double mean[3] = {}, c[3][3] = {};
    size_t n = 0;
    for (size_t t = 0; t < g.surf[0].Count(); ++t)
        for (int v = 0; v < 3; ++v, ++n)
            for (int k = 0; k < 3; ++k)
                mean[k] += g.surf[0].Tri(static_cast<int>(t))[v * 3 + k];
    for (double& x : mean)
        x /= static_cast<double>(n);
    for (size_t t = 0; t < g.surf[0].Count(); ++t)
        for (int v = 0; v < 3; ++v)
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    c[i][j] += (g.surf[0].Tri(static_cast<int>(t))[v * 3 + i] - mean[i]) * (g.surf[0].Tri(static_cast<int>(t))[v * 3 + j] - mean[j]);
    double v[3] = {0.1, -1, 0.1};
    for (int r = 0; r < 200; ++r) {
        double o[3] = {}, len = 0;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                o[i] += c[i][j] * v[j];
        for (double x : o)
            len += x * x;
        len = std::sqrt(len);
        for (int i = 0; i < 3; ++i)
            v[i] = o[i] / len;
    }
    for (int k = 0; k < 3; ++k)
        out[k] = static_cast<float>(v[1] > 0 ? -v[k] : v[k]);
}

// The part's surface where the fingers' pads lie: its faces looking along n within a box, 60 places of them spread.
inline void FacePoints(const Gun& g, const float* n, const float* from, const float* to, std::vector<std::array<float, 3>>& out) {
    std::vector<std::array<float, 3>> all;
    for (size_t k = 0; k < g.bare[0].Count(); ++k) {
        const float* a = g.bare[0].Tri(static_cast<int>(k));
        float e1[3], e2[3], c[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross3(e1, e2, c);
        meshdump::Normalize(c);
        if (Dot3(c, n) * g.surf[0].sign < 0.6f)
            continue;
        const int steps = std::clamp(static_cast<int>(std::sqrt(std::max(Dot3(e1, e1), Dot3(e2, e2))) / 0.001f) + 1, 1, 60);
        for (int i = 0; i <= steps; ++i)
            for (int j = 0; i + j <= steps; ++j) {
                std::array<float, 3> q;
                bool in = true;
                for (int x = 0; x < 3; ++x) {
                    q[static_cast<size_t>(x)] = a[x] + e1[x] * static_cast<float>(i) / static_cast<float>(steps) + e2[x] * static_cast<float>(j) / static_cast<float>(steps);
                    in = in && q[static_cast<size_t>(x)] >= from[x] && q[static_cast<size_t>(x)] <= to[x];
                }
                if (in)
                    all.push_back(q);
            }
    }
    out.clear();
    std::vector<float> off(all.size(), 1e9f);
    size_t next = 0;
    while (out.size() < 60 && !all.empty()) {
        out.push_back(all[next]);
        for (size_t k = 0; k < all.size(); ++k) {
            float d[3];
            Sub(all[k].data(), all[next].data(), d);
            off[k] = std::min(off[k], Dot3(d, d));
        }
        next = static_cast<size_t>(std::max_element(off.begin(), off.end()) - off.begin());
        if (off[next] < 1e-6f)
            break;
    }
}
