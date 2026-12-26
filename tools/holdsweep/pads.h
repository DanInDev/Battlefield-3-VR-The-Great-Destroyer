#pragma once
// pads=yes: how each finger lies on the part where it rests, a line a finger, for each hand asked for: its joints' bends; its last part's skin's least distance to
// the part and which way the face there looks; how much of what's within 2 mm of touching lies on that one face (less: over an edge); how far its very tip is off
// the part; and how far along the part from its back edge, and from its front one, it touches there. The least distance is the pad's gap: negative, in the part.
#include <cstdio>

#include "fit.h"
#include "grids.h"

inline void SayPads(const Gun& g, const std::vector<const HandMesh*>& hands, const float (*whole)[12], const float* place, const std::vector<Pose>& poses, float mirror) {
    for (int f = 0; f < 5; ++f) {
        float bent[3];
        Fitter::Flexion(whole, f, bent);
        std::printf("pads %-6s bent %4.0f %4.0f %4.0f;", kFingerName[f], bent[0], bent[1], bent[2]);
        for (const HandMesh* m : hands) {
            PosedHand posed;
            BuildPosed(*m, whole, place, posed);
            std::vector<SkinPoint> skin;
            SkinPoints(posed.all, 0.001f, skin);
            const int last = 1 + f * 4 + 3, before = last - 1;
            // Its tip: the last part's points furthest from the part before it.
            float root[3] = {};
            int n = 0;
            for (const SkinPoint& s : skin)
                if (s.set == before) {
                    ++n;
                    for (int k = 0; k < 3; ++k)
                        root[k] += s.p[k];
                }
            if (!n)
                continue;
            for (float& x : root)
                x /= static_cast<float>(n);
            float far2 = 0.0f;
            for (const SkinPoint& s : skin)
                if (s.set == last) {
                    float d[3];
                    Sub(s.p, root, d);
                    far2 = std::max(far2, Dot3(d, d));
                }
            const float reach = std::sqrt(far2);
            struct On {
                float d, n[3], at[3];
            };
            std::vector<On> all;
            float tip = 1.0f;
            for (const SkinPoint& s : skin) {
                if (s.set != last)
                    continue;
                float q[3];
                OnPart(s.p, m->side, mirror, poses[0].slide, q);
                int tri = -1;
                float d = g.bare[0].Nearest(q, 0.05f, &tri);
                if (tri < 0)
                    continue;
                if (g.surf[0].In(q))
                    d = -d;
                float r[3];
                Sub(s.p, root, r);
                if (std::sqrt(Dot3(r, r)) > reach - 0.004f)
                    tip = std::min(tip, d);
                On o{d, {}, {q[0], q[1], q[2]}};
                const float* a = g.bare[0].Tri(tri);
                float e1[3], e2[3];
                Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross3(e1, e2, o.n);
                meshdump::Normalize(o.n);
                for (float& x : o.n)
                    x *= g.surf[0].sign;
                all.push_back(o);
            }
            if (all.empty()) {
                std::printf(" %s: over 5 cm off;", m->name.c_str());
                continue;
            }
            const On* best = &all[0];
            for (const On& o : all)
                if (o.d < best->d)
                    best = &o;
            int touches = 0, same = 0;
            for (const On& o : all)
                if (o.d < std::max(best->d, 0.0f) + 0.002f)
                    ++touches, same += Dot3(o.n, best->n) > 0.866f;
            // The part's edges at that height.
            float back = 1e9f, front = -1e9f;
            for (size_t t = 0; t < g.bare[0].Count(); ++t) {
                const float* a = g.bare[0].Tri(static_cast<int>(t));
                for (int e = 0; e < 3; ++e) {
                    const float *p = a + e * 3, *q = a + (e + 1) % 3 * 3;
                    if ((p[1] - best->at[1]) * (q[1] - best->at[1]) > 0.0f || std::fabs(p[1] - q[1]) < 1e-7f)
                        continue;
                    const float u = (best->at[1] - p[1]) / (q[1] - p[1]), z = p[2] + (q[2] - p[2]) * u;
                    back = std::min(back, z), front = std::max(front, z);
                }
            }
            std::printf(" %s %.1f on (%.1f %.1f %.1f) %d%%, tip %.1f, %.0f from the back %.0f from the front;", m->name.c_str(), best->d * 1000.0f, best->n[0], best->n[1], best->n[2],
                        touches ? 100 * same / touches : 0, tip * 1000.0f, (best->at[2] - back) * 1000.0f, (front - best->at[2]) * 1000.0f);
        }
        std::printf("\n");
    }
}
