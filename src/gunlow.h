#pragma once
// The gun in hand from below, attachments and all (guntops.h's outline of it), out of gunlowdata.h. Pure: src/solidrun.cpp makes it as a gun comes into the hands, tools/guntopstest.cpp for its guns.

#include <cmath>
#include <cstring>

#include "gunlowdata.h"
#include "solid.h"

namespace gunlow {

struct Whole {
    static constexpr int kMost = 960;
    int n = 0;
    float at[kMost][3] = {};  // its own space: the lowest a centimetre at a time, at its right, from where to where it's lowest, and at its left: four each
};
inline void Add(Whole& w, const Outline* o, const float* by = nullptr) {
    for (int i = 0; o && i < o->n && w.n + 4 <= Whole::kMost; ++i)
        for (int k = 0; k < 4; ++k, ++w.n) {
            w.at[w.n][0] = static_cast<float>(o->slice[i].x[k]) * 1e-4f + (by ? by[0] : 0.0f);
            w.at[w.n][1] = static_cast<float>(o->slice[i].y[k == 0 ? 0 : k == 3 ? 2 : 1]) * 1e-4f + (by ? by[1] : 0.0f);
            w.at[w.n][2] = (static_cast<float>(o->slice[i].z) + 0.5f) * 0.01f + (by ? by[2] : 0.0f);
        }
}
// Of the gun of that shape; its grenade launcher on it or not; its foregrip's place on it, or none. False: not measured (its parts' points alone are known).
inline bool Make(Whole& w, const char* shape, bool launcher, const float* foregrip) {
    w.n = 0;
    Add(w, For(shape));
    if (!w.n)
        return false;
    if (launcher)
        Add(w, For("+m320"));
    if (foregrip)
        Add(w, For("+foregrip"), foregrip);
    return true;
}
// Its parts that may lie on something, for the gun's own rays and what keeps it out of a thing's sides (solidrun.cpp's were guesses: a point 3.6 cm under the bore, its body's few points): the lowest
// before its magazine, its front end's and its back's; its muzzle's end; what hangs between, a magazine and a grip; its stock.
inline int Parts(const Whole& w, float muzzle, solid::Probe* parts) {
    int n = 0;
    const float from[4] = {muzzle * 0.60f, muzzle * 0.5f, -0.08f, -FLT_MAX}, to[4] = {muzzle - 0.005f, FLT_MAX, muzzle * 0.5f, -0.08f};
    for (int part = 0; part < 4; ++part) {
        float low = FLT_MAX;
        const auto in = [&](int i) { return w.at[i][2] >= from[part] && w.at[i][2] < to[part]; };
        for (int i = 0; i < w.n; ++i)
            if (in(i))
                low = std::fmin(low, w.at[i][1]);
        if (low == FLT_MAX)
            continue;
        // (The lowest of it, its front and its back; its two sides; its two ends, whatever their height.)
        int its[10] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
        const auto better = [&](int k, int i, bool is) {
            if (its[k] < 0 || is)
                its[k] = i;
        };
        for (int i = 0; i < w.n; ++i) {
            if (!in(i))
                continue;
            const float* const p = w.at[i];
            if (p[1] < low + 0.012f)
                better(0, i, p[2] < w.at[its[0] < 0 ? i : its[0]][2]), better(1, i, p[2] > w.at[its[1] < 0 ? i : its[1]][2]);
            if (part == 0)
                continue;
            better(2, i, p[0] < w.at[its[2] < 0 ? i : its[2]][0]), better(3, i, p[0] > w.at[its[3] < 0 ? i : its[3]][0]);
            better(4, i, p[2] < w.at[its[4] < 0 ? i : its[4]][2]), better(5, i, p[2] > w.at[its[5] < 0 ? i : its[5]][2]);
            better(6, i, p[1] < w.at[its[6] < 0 ? i : its[6]][1]);
        }
        solid::Probe q;
        for (int k = 0; k < 10; ++k) {
            bool again = its[k] < 0 || q.n >= solid::Probe::kMost;
            for (int j = 0; j < k && !again; ++j)
                again = its[j] == its[k];
            if (again)
                continue;
            std::memcpy(q.points[q.n++], w.at[its[k]], sizeof(q.points[0]));
            for (int i = 0; i < 3; ++i)
                q.at[i] += w.at[its[k]][i];
        }
        for (float& a : q.at)
            a /= static_cast<float>(q.n);
        parts[n++] = q;
    }
    return n;
}

}  // namespace gunlow
