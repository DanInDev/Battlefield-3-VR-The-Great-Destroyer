#pragma once
// The gun held off by a man (solidmen.h) and the world's walls: a wall has the last word. Pure, header only. Test: tools/closewalltest.cpp.

#include <cmath>

#include "ground.h"
#include "solid.h"
#include "solidmen.h"

namespace solidmen {

constexpr float kOnward = 0.12f;  // m: a face goes on so far past where it's known to be (no edge of it seen): he pushes the thing along it faster than an answer comes back

// Step's Walls for the gun: puts its push out of gunslide.h's faces; and his eyes: no further back along its sights than there's room, the rest down past them.
struct GunWalls {
    const solid::World& w;
    const solid::Moving& m;
    unsigned long long now;
    const float* base;  // the world's own push: from there he pushes it on
    float room, low[3];
    // Pushed through a face alongside it no line of its own crosses that: each place's way there does.
    bool Through(int k, const float* off, solid::Into& in) const {
        bool any = false;
        const auto one = [&](const float* at) {
            float a[3], b[3];
            for (int i = 0; i < 3; ++i)
                a[i] = at[i] + base[i], b[i] = at[i] + off[i];
            if (solid::Into o; solid::GoesInto(w, w.slide.patch[k], a, b, 0.0f, kOnward, o) && (!any || o.depth > in.depth))
                any = true, in = o;
        };
        const float mid[3] = {0.5f * (m.grip[0] + m.tip[0]), 0.5f * (m.grip[1] + m.tip[1]), 0.5f * (m.grip[2] + m.tip[2])};
        one(m.grip), one(mid), one(m.tip);
        for (int j = 0; j < m.places; ++j)
            one(m.place[j]);
        return any;
    }
    bool operator()(float* off) const {
        bool moved = false;
        for (int k = 0; k < solid::Slide::kPatches; ++k) {
            const solid::Patch& p = w.slide.patch[k];
            if (!solid::Fresh(p, now))
                continue;
            solid::Into in;
            int which = 0;
            const float g[3] = {m.grip[0] + off[0], m.grip[1] + off[1], m.grip[2] + off[2]}, t[3] = {m.tip[0] + off[0], m.tip[1] + off[1], m.tip[2] + off[2]};
            if (!(Through(k, off, in) || solid::GoesInto(w, p, g, t, 0.0f, 0.0f, in) || solid::HandInto(w, k, m, off, 0.0f, in) || solid::PlaceInto(w, k, m, off, 0.0f, in, which)))
                continue;
            const float by = std::fmin(in.depth + 0.001f, 0.7f);
            if (!(by > 0.0f))
                continue;
            for (int i = 0; i < 3; ++i)
                off[i] += p.normal[i] * by;
            moved = true;
        }
        if (const float back = -solid::Dot(off, m.forward); back > room) {
            const float want = std::fmin((back - room) * 2.0f, solid::kGunDrop), is = solid::Dot(off, low);
            if (want > is + 0.0005f) {
                for (int i = 0; i < 3; ++i)
                    off[i] += low[i] * (want - is);
                moved = true;
            }
        }
        return moved;
    }
};

// Which way the rays at the walls look: where a man has pushed the thing, or, that being nothing yet, where the nearest would push it, so what's there is known before he does. False: nobody by it.
constexpr float kNearBy = 1.0f, kAims = 0.006f;  // m: his middle from the thing's; ... so little pushed, that's only a way
inline bool Aim(const Men& men, const float* middle, float reach, const float* extra, float* out) {
    std::memcpy(out, extra, 3 * sizeof(float));
    if (Length(extra) > kAims)
        return true;
    float best = kNearBy + reach;
    bool any = false;
    for (int m = 0; m < men.n; ++m) {
        const float* const c = men.man[m].centre;
        const float d[3] = {middle[0] - c[0], 0.0f, middle[2] - c[2]};
        if (const float away = Length(d); away < best && away > 0.01f) {
            best = away, any = true;
            for (int i = 0; i < 3; ++i)
                out[i] = d[i] / away * kAims;
        }
    }
    return any;
}

// What's in the way of a hand that a man pushes, by rays of its own: one from where the world has it out past where he has it, and one a picture back at a face known there, however he turns it about.
struct HandLook {
    static constexpr float kPast = 0.25f;                 // m: so far past where he has it
    static constexpr unsigned long long kKept = 150;      // ms
    struct Face {
        unsigned long long at = 0;                        // (0: none)
        float point[3] = {}, normal[3] = {};              // (the world)
    } of[2];
    int asked = 0;                                        // which of them was asked again last
    // Which: 0 the way out, 1 the face asked again. hit: something solid there.
    void Answer(int which, bool hit, const float* point, const float* normal, unsigned long long at) {
        int k = which ? asked : -1;
        if (hit) {
            k = -1;
            for (int i = 0; i < 2; ++i) {
                const float d[3] = {point[0] - of[i].point[0], point[1] - of[i].point[1], point[2] - of[i].point[2]};
                if (of[i].at && Dot(normal, of[i].normal) > 0.98f && std::fabs(Dot(d, normal)) < 0.02f)
                    k = i;
            }
            if (k < 0)
                k = of[0].at <= of[1].at ? 0 : 1;
            of[k].at = at, std::memcpy(of[k].point, point, sizeof(of[k].point)), std::memcpy(of[k].normal, normal, sizeof(of[k].normal));
        } else if (k >= 0) {
            of[k].at = 0;
        }
    }
    void Put(Faces& f, const int* origin, const float* palm, const Cloud& c, const float* push, unsigned long long now) const {
        for (const Face& p : of)
            if (p.at && now <= p.at + kKept) {
                float at[3];
                for (int i = 0; i < 3; ++i)
                    at[i] = p.point[i] - static_cast<float>(origin[i]) - palm[i];
                f.Plane(p.normal, at, c, push);
            }
    }
    // Its rays (the world less origin): is, where the world has the palm; extra, so much further by a man. How many (ask[k]: from, to; which[k]: Answer's).
    int Rays(const int* origin, const float* is, const float* extra, unsigned long long now, float ask[2][2][3], int which[2]) {
        const float size = Length(extra);
        if (!(size > 0.005f))
            return 0;
        int n = 1;
        which[0] = 0;
        for (int i = 0; i < 3; ++i)
            ask[0][0][i] = is[i], ask[0][1][i] = is[i] + extra[i] * (1.0f + kPast / size);
        for (int twice = 0; twice < 2 && n == 1; ++twice) {
            asked = 1 - asked;
            const Face& p = of[asked];
            if (!p.at || now > p.at + kKept)
                continue;
            float off = 0.0f;
            for (int i = 0; i < 3; ++i)
                off += (is[i] + extra[i] + static_cast<float>(origin[i]) - p.point[i]) * p.normal[i];
            for (int i = 0; i < 3; ++i) {
                ask[1][0][i] = is[i] + extra[i] + p.normal[i] * (0.10f - off);
                ask[1][1][i] = is[i] + extra[i] - p.normal[i] * (0.05f + off);
            }
            which[n++] = 1;
        }
        return n;
    }
};

// The gun is so much further on by a man than the world's rules had it: the shot's start and its rays with it.
inline void GunWent(solid::World& w, const float* extra) {
    for (int i = 0; i < 3; ++i)
        w.shot.grip[i] += extra[i], w.shot.muzzle[i] += extra[i];
    for (int k = 0; k < w.asks; ++k)
        if (const int tag = w.ask[k].tag; tag == solid::kEye || tag == solid::kEyeGrip || tag == solid::kHeadMuzzle || tag == solid::kShoulderGrip)
            for (int i = 0; i < 3; ++i)
                w.ask[k].to[i] += extra[i];
}

}  // namespace solidmen
