#pragma once
// The exact check: the hand's skin (points over its triangles) in the part or any other drawn piece of the gun, and the gun's surface (points over its
// exposed triangles) in the hand, at every pose, the left hand and (a magazine) the right with the table mirrored, each hand mesh. In is told by the
// winding number (the hand's openings closed first), how deep by the distance to the nearest triangle with its front in the air.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "gun.h"
#include "hand.h"
#include "surface.h"

struct Spot {
    float d = 0.0f;              // m
    float at[3] = {}, in[3] = {};  // where, on the gun; and in the hand's own place on the part (what's held at rest)
    int pose = 0, side = 0, hand = 0, set = 0, what = 0, label = -1;
    bool reverse = false;
    int n = 0, n15 = 0;  // points in; past 1.5 mm
    int from = 0, to = 0;  // the first and last pose past 1.5 mm
};
struct Checked {
    std::vector<Spot> spots;      // the deepest of each hand, side, set, what it's in (and that draw), and way
    float most = 0.0f, mostHand = 0.0f;  // m: of all; without the cuff
    std::vector<std::array<float, kSets>> gapPart, gapGun;  // each hand, left, at the first pose: the skin's nearest (m, - in)
    const Spot* Worst() const {
        const Spot* w = nullptr;
        for (const Spot& s : spots)
            if (!w || s.d > w->d)
                w = &s;
        return w;
    }
};

// A hand point (in its place on the part at rest) as the part's, then the gun's: the right hand's the left's mirrored about x = mirror.
inline void OnPart(const float* p, int side, float mirror, float slide, float* q) {
    q[0] = side ? 2.0f * mirror - p[0] : p[0], q[1] = p[1], q[2] = p[2] + slide;
}
inline void OffPart(const float* q, int side, float mirror, float slide, float* p) {
    p[0] = side ? 2.0f * mirror - q[0] : q[0], p[1] = q[1], p[2] = q[2] - slide;
}

struct SkinPoint {
    float p[3];
    int set;
};
inline void SkinPoints(const Surface& hand, float step, std::vector<SkinPoint>& out) {
    out.clear();
    for (size_t t = 0; t < hand.Count(); ++t) {
        if (hand.tag[t])
            continue;  // a cap
        const float* a = hand.Tri(static_cast<int>(t));
        float e1[3], e2[3], e3[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Sub(a + 6, a + 3, e3);
        const float span = std::sqrt(std::max({Dot3(e1, e1), Dot3(e2, e2), Dot3(e3, e3)}));
        const int steps = std::clamp(static_cast<int>(std::ceil(span / step)), 1, 200);
        for (int i = 0; i <= steps; ++i)
            for (int j = 0; i + j <= steps; ++j) {
                SkinPoint s;
                for (int k = 0; k < 3; ++k)
                    s.p[k] = a[k] + e1[k] * static_cast<float>(i) / static_cast<float>(steps) + e2[k] * static_cast<float>(j) / static_cast<float>(steps);
                s.set = hand.label[t];
                out.push_back(s);
            }
    }
}

inline Checked Check(const Gun& g, const std::vector<const HandMesh*>& hands, const float (*whole)[12], const float* place, bool right, float mirror, const std::vector<Pose>& poses,
                     float step, bool reverse = true) {
    Checked out;
    out.gapPart.resize(hands.size()), out.gapGun.resize(hands.size());
    using Key = std::tuple<int, int, int, int, int, bool>;
    std::map<Key, Spot> best;
    auto note = [&](int hand, int side, int set, int what, int label, bool rev, int pose, float d, const float* at, const float* in) {
        Spot& s = best[{hand, side, set, what, label, rev}];
        if (s.n == 0)
            s.hand = hand, s.side = side, s.set = set, s.what = what, s.label = label, s.reverse = rev, s.from = s.to = -1;
        ++s.n;
        if (d > 0.0015f) {
            ++s.n15;
            if (s.from < 0)
                s.from = pose;
            s.to = pose;
        }
        if (d > s.d)
            s.d = d, s.pose = pose, std::memcpy(s.at, at, 12), std::memcpy(s.in, in, 12);
    };
    std::vector<float> slides;
    for (const Pose& p : poses)
        if (std::find(slides.begin(), slides.end(), p.slide) == slides.end())
            slides.push_back(p.slide);
    for (size_t h = 0; h < hands.size(); ++h) {
        PosedHand posed;
        BuildPosed(*hands[h], whole, place, posed);
        std::vector<SkinPoint> skin;
        SkinPoints(posed.all, step, skin);
        out.gapPart[h].fill(0.02f), out.gapGun[h].fill(0.02f);
        struct Look {
            float d = 1.0f;
            int label = -1;
            bool in = false;
        };
        std::vector<Look> looks(skin.size());
        auto look = [&](int which, const float* q, float farthest) {
            Look l;
            if (!g.surf[which].NearBox(q, farthest))
                return l;
            l.in = g.surf[which].In(q, 0.0002f);
            int tri = -1;
            l.d = g.bare[which].Nearest(q, l.in ? 0.2f : farthest, &tri);
            l.label = tri >= 0 ? g.bare[which].label[static_cast<size_t>(tri)] : -1;
            return l;
        };
        const int home = hands[h]->side;  // (its nearest at rest: each hand's own)
        for (int side = 0; side < (right ? 2 : 1); ++side) {
            if (!hands[h]->Of(side))
                continue;
            // The skin in the part (the same at every pose but for a slide along it).
            for (float slide : slides) {
                size_t poseAt = 0;
                while (poseAt < poses.size() && (poses[poseAt].slide != slide || !poses[poseAt].Of(side)))
                    ++poseAt;
                if (poseAt == poses.size())
                    continue;
                const bool first = side == home && slide == poses[0].slide;
                ParallelFor(skin.size(), [&](size_t k) {
                    float q[3];
                    OnPart(skin[k].p, side, mirror, slide, q);
                    looks[k] = look(0, q, first ? 0.02f : 0.001f);
                });
                for (size_t k = 0; k < skin.size(); ++k) {
                    const Look& l = looks[k];
                    if (first) {
                        float& gap = out.gapPart[h][static_cast<size_t>(skin[k].set)];
                        gap = std::min(gap, l.in ? -l.d : l.d);
                    }
                    if (!l.in)
                        continue;
                    float q[3], at[3];
                    OnPart(skin[k].p, side, mirror, slide, q);
                    ApplyM(poses[poseAt].part, q, at);
                    note(static_cast<int>(h), side, skin[k].set, 0, l.label, false, static_cast<int>(poseAt), l.d, at, skin[k].p);
                }
            }
            for (size_t p = 0; p < poses.size(); ++p) {
                if (!poses[p].Of(side))
                    continue;
                float inverse[12];
                InvertRigid(poses[p].carry, inverse);
                for (int which = 1; which < 3; ++which) {
                    if (!g.surf[which].Count())
                        continue;
                    const bool first = side == home && (p == 0 || (poses[p].side == home && poses[p - 1].side != home));
                    ParallelFor(skin.size(), [&](size_t k) {
                        float q[3], x[3];
                        OnPart(skin[k].p, side, mirror, poses[p].slide, q);
                        ApplyM(poses[p].part, q, x);
                        if (which == 1)
                            ApplyM(inverse, x, x);
                        looks[k] = look(which, x, first ? 0.02f : 0.001f);
                    });
                    for (size_t k = 0; k < skin.size(); ++k) {
                        const Look& l = looks[k];
                        if (first) {
                            float& gap = out.gapGun[h][static_cast<size_t>(skin[k].set)];
                            gap = std::min(gap, l.in ? -l.d : l.d);
                        }
                        if (!l.in)
                            continue;
                        float q[3], x[3];
                        OnPart(skin[k].p, side, mirror, poses[p].slide, q);
                        ApplyM(poses[p].part, q, x);
                        note(static_cast<int>(h), side, skin[k].set, which, l.label, false, static_cast<int>(p), l.d, x, skin[k].p);
                    }
                }
            }
            if (!reverse)
                continue;
            // The gun's exposed surface in the hand.
            const float* lo = posed.all.nodes[0].lo;
            const float* hi = posed.all.nodes[0].hi;
            struct Point {
                float p[3], at[3];  // in the hand's place; on the gun
                int label;
            };
            std::vector<Point> points;
            std::vector<float> depth;
            std::vector<int> set;
            for (size_t p = 0; p < poses.size(); ++p)
                for (int which = 0; which < 3; ++which) {
                    if (!g.bare[which].Count() || !poses[p].Of(side))
                        continue;
                    if (which == 0) {  // (once for each slide)
                        bool seen = false;
                        for (size_t e = 0; e < p; ++e)
                            seen = seen || (poses[e].slide == poses[p].slide && poses[e].Of(side));
                        if (seen)
                            continue;
                    }
                    float toHand[12], inverse[12];
                    InvertRigid(poses[p].part, inverse);
                    if (which == 0)
                        std::memcpy(toHand, kIdentity, 48);
                    else if (which == 1)
                        Mul(inverse, poses[p].carry, toHand);
                    else
                        std::memcpy(toHand, inverse, 48);
                    points.clear();
                    for (size_t t = 0; t < g.bare[which].Count(); ++t) {
                        const float* r = g.bare[which].Tri(static_cast<int>(t));
                        float a[9];
                        for (int v = 0; v < 3; ++v) {
                            float q[3];
                            ApplyM(toHand, r + v * 3, q);
                            OffPart(q, side, mirror, poses[p].slide, a + v * 3);
                        }
                        bool isNear = true;
                        for (int k = 0; k < 3; ++k)
                            isNear = isNear && std::max({a[k], a[3 + k], a[6 + k]}) >= lo[k] && std::min({a[k], a[3 + k], a[6 + k]}) <= hi[k];
                        if (!isNear)
                            continue;
                        float e1[3], e2[3], e3[3];
                        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Sub(a + 6, a + 3, e3);
                        const float span = std::sqrt(std::max({Dot3(e1, e1), Dot3(e2, e2), Dot3(e3, e3)}));
                        const int steps = std::clamp(static_cast<int>(std::ceil(span / step)), 1, 400);
                        for (int i = 0; i <= steps; ++i)
                            for (int j = 0; i + j <= steps; ++j) {
                                Point s;
                                const float u = static_cast<float>(i) / static_cast<float>(steps), v = static_cast<float>(j) / static_cast<float>(steps);
                                bool in = true;
                                for (int k = 0; k < 3; ++k) {
                                    s.p[k] = a[k] + e1[k] * u + e2[k] * v;
                                    s.at[k] = r[k] + (r[3 + k] - r[k]) * u + (r[6 + k] - r[k]) * v;
                                    in = in && s.p[k] >= lo[k] && s.p[k] <= hi[k];
                                }
                                s.label = g.bare[which].label[t];
                                if (in)
                                    points.push_back(s);
                            }
                    }
                    depth.assign(points.size(), -1.0f), set.assign(points.size(), 0);
                    ParallelFor(points.size(), [&](size_t k) {
                        if (!posed.all.In(points[k].p))
                            return;
                        int tri = -1;
                        depth[k] = posed.bare.Nearest(points[k].p, 0.05f, &tri);
                        set[k] = tri >= 0 ? posed.bare.label[static_cast<size_t>(tri)] : 21;
                    });
                    for (size_t k = 0; k < points.size(); ++k)
                        if (depth[k] >= 0.0f) {
                            float at[3];
                            ApplyM(which == 0 ? poses[p].part : which == 1 ? poses[p].carry : kIdentity, points[k].at, at);
                            note(static_cast<int>(h), side, set[k], which, points[k].label, true, static_cast<int>(p), depth[k], at, points[k].p);
                        }
                }
        }
    }
    for (const auto& b : best) {
        out.spots.push_back(b.second);
        out.most = std::max(out.most, b.second.d);
        if (b.second.set != 21)
            out.mostHand = std::max(out.mostHand, b.second.d);
    }
    std::sort(out.spots.begin(), out.spots.end(), [](const Spot& a, const Spot& b) { return a.d > b.d; });
    return out;
}

// Each intrusion past least (mm), the deepest first.
inline void SayCheck(const Gun& g, const std::vector<const HandMesh*>& hands, const std::vector<Pose>& poses, const Checked& c, float least, int lines = 40) {
    int said = 0;
    for (const Spot& s : c.spots) {
        if (s.d * 1000.0f <= least || said++ >= lines)
            break;
        std::printf("  %-6s %-5s %-8s %s %s (%s): %5.2f mm at %.4f %.4f %.4f, %s", hands[static_cast<size_t>(s.hand)]->name.c_str(), s.side ? "right" : "left", kSetName[s.set],
                    s.reverse ? "has in it the" : "into the", kWhat[s.what], s.label >= 0 ? g.labels[static_cast<size_t>(s.label)].c_str() : "?", s.d * 1000.0f, s.at[0], s.at[1], s.at[2],
                    poses[static_cast<size_t>(s.pose)].name.c_str());
        if (s.n15)
            std::printf("; %d points past 1.5, %s to %s", s.n15, poses[static_cast<size_t>(s.from)].name.c_str(), poses[static_cast<size_t>(s.to)].name.c_str());
        std::printf("\n");
    }
}
// Each set's deepest, the skin into the part and into the gun, and each one's surface in it (mm): acheck2's VCHECK_SKIN, every pose together.
inline void SaySets(const std::vector<const HandMesh*>& hands, const Checked& c, bool right) {
    for (size_t h = 0; h < hands.size(); ++h)
        for (int side = 0; side < (right ? 2 : 1); ++side) {
            if (!hands[h]->Of(side))
                continue;
            std::printf("%s, the %s hand (mm: the skin into the part / into the gun; the part / the gun into it%s):\n", hands[h]->name.c_str(), side ? "right" : "left",
                        "; its nearest at rest to the part / the gun");
            for (int set = 0; set < kSets; ++set) {
                float d[4] = {};
                for (const Spot& s : c.spots)
                    if (s.hand == static_cast<int>(h) && s.side == side && s.set == set)
                        d[(s.reverse ? 2 : 0) + (s.what == 0 ? 0 : 1)] = std::max(d[(s.reverse ? 2 : 0) + (s.what == 0 ? 0 : 1)], s.d * 1000.0f);
                std::printf("  %-8s %5.2f %5.2f ; %5.2f %5.2f", kSetName[set], d[0], d[1], d[2], d[3]);
                std::printf(" ; %5.1f %5.1f", c.gapPart[h][static_cast<size_t>(set)] * 1000.0f, c.gapGun[h][static_cast<size_t>(set)] * 1000.0f);
                std::printf("%s\n", std::max({d[0], d[1], d[2], d[3]}) > 1.5f ? "  <-- past 1.5" : "");
            }
        }
}
