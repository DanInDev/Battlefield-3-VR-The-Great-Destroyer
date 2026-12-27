#pragma once
// What is solid round a hand as exact faces: the triangles of the game's own shapes (src/shapenearrun.cpp reads them in the game), or, where a shape can't be read, small patches round
// the places rays met. Pure, header only. The free hand's one rule takes it (src/glideride.h, src/glidewhole.h: weapon.txt "handglide 1" and "2"); tools/nearfacestest.cpp tries it.

#include <cmath>
#include <cstdint>
#include <cstring>

namespace nearfaces {

inline constexpr int kFacesMost = 512;
inline constexpr float kLook = 0.40f;     // faces asked for so near the palm (metres): a hand's length past where it can be drawn
inline constexpr float kEven = 0.978f;    // faces less than 12 degrees apart: one goes on in the other
inline constexpr float kWeld = 0.0015f;   // corners so near each other are one (a mesh's parts keep theirs in steps of their own)

// What's past a side of a face: nothing known; one that goes on; one over an edge; one that stands up from it (an inner corner).
enum Edge : int8_t { kOpen, kFlat, kConvex, kConcave };

struct Face {
    float p[3][3] = {};       // its corners (the world less Near's origin), by the right hand round n
    float n[3] = {};          // its way out, a unit
    float v[3] = {};          // how fast it goes itself (m/s), 0 for what stands still
    int thing = 0;            // one number for all faces of one body
    int material = -1;        // the game's own index
    uint8_t what = 0;         // ground::What
    bool sheet = false;       // nothing behind it (a panel, a leaf): it stops from both sides
    bool guess = false;       // no face of a shape: a patch round a place a ray met, its ends not known
    int16_t next[3] = {-1, -1, -1};  // the face past its side p[i] to p[i + 1]
    Edge edge[3] = {kOpen, kOpen, kOpen};
};
struct Near {
    bool have = false;
    bool whole = false;       // every solid face within the radius is in it (else: a shape that couldn't be read, or too many: the nearest are)
    int origin[3] = {};
    float middle[3] = {}, radius = 0.0f;
    unsigned long long at = 0;       // ms: when it was read
    unsigned serial = 0;             // another number whenever its faces are others than before
    int count = 0;
    Face face[kFacesMost];
};

inline float Dot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
// The way out of a face by its corners; false: no face (a needle, a point).
inline bool WayOut(Face& f) {
    float a[3], b[3];
    for (int i = 0; i < 3; ++i)
        a[i] = f.p[1][i] - f.p[0][i], b[i] = f.p[2][i] - f.p[0][i];
    f.n[0] = a[1] * b[2] - a[2] * b[1], f.n[1] = a[2] * b[0] - a[0] * b[2], f.n[2] = a[0] * b[1] - a[1] * b[0];
    const float l = std::sqrt(Dot(f.n, f.n));
    if (!(l > 1e-9f))
        return false;
    f.n[0] /= l, f.n[1] /= l, f.n[2] /= l;
    return true;
}

// The place of a face nearest to x; what it's on: 0 the face itself, 1 to 3 its side p[i - 1] to p[i], 4 to 6 its corner p[i - 4]. Returns how far it is.
inline float Closest(const Face& f, const float* x, float* at, int* on = nullptr) {
    float ab[3], ac[3], ap[3], bp[3], cp[3];
    for (int i = 0; i < 3; ++i)
        ab[i] = f.p[1][i] - f.p[0][i], ac[i] = f.p[2][i] - f.p[0][i], ap[i] = x[i] - f.p[0][i], bp[i] = x[i] - f.p[1][i], cp[i] = x[i] - f.p[2][i];
    const float d1 = Dot(ab, ap), d2 = Dot(ac, ap), d3 = Dot(ab, bp), d4 = Dot(ac, bp), d5 = Dot(ab, cp), d6 = Dot(ac, cp);
    float v = 0.0f, w = 0.0f;
    int what = 0;
    const float vc = d1 * d4 - d3 * d2, vb = d5 * d2 - d1 * d6, va = d3 * d6 - d5 * d4;
    if (d1 <= 0.0f && d2 <= 0.0f)
        what = 4;
    else if (d3 >= 0.0f && d4 <= d3)
        v = 1.0f, what = 5;
    else if (d6 >= 0.0f && d5 <= d6)
        w = 1.0f, what = 6;
    else if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
        v = d1 / (d1 - d3), what = 1;
    else if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
        w = d2 / (d2 - d6), what = 3;
    else if (va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f)
        w = (d4 - d3) / ((d4 - d3) + (d5 - d6)), v = 1.0f - w, what = 2;
    else {
        const float all = 1.0f / (va + vb + vc);
        v = vb * all, w = vc * all;
    }
    float off[3];
    for (int i = 0; i < 3; ++i)
        at[i] = f.p[0][i] + ab[i] * v + ac[i] * w, off[i] = x[i] - at[i];
    if (on)
        *on = what;
    return std::sqrt(Dot(off, off));
}

// Whether the way from a to b goes in through a face (from its front; a sheet from either side): where on it, 0 at a to 1 at b.
inline bool Through(const Face& f, const float* a, const float* b, float* share = nullptr) {
    float d[3], e1[3], e2[3], s[3];
    for (int i = 0; i < 3; ++i)
        d[i] = b[i] - a[i], e1[i] = f.p[1][i] - f.p[0][i], e2[i] = f.p[2][i] - f.p[0][i], s[i] = a[i] - f.p[0][i];
    if (Dot(f.n, d) >= 0.0f && !f.sheet)
        return false;
    const float h[3] = {d[1] * e2[2] - d[2] * e2[1], d[2] * e2[0] - d[0] * e2[2], d[0] * e2[1] - d[1] * e2[0]};
    const float det = Dot(e1, h);
    if (std::fabs(det) < 1e-12f)
        return false;
    const float u = Dot(s, h) / det;
    const float q[3] = {s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]};
    const float v = Dot(d, q) / det, t = Dot(e2, q) / det;
    if (u < 0.0f || v < 0.0f || u + v > 1.0f || t < 0.0f || t > 1.0f)
        return false;
    if (share)
        *share = t;
    return true;
}

// Each face's neighbours over its three sides, and what's between them (Face::next, Face::edge). Once whenever the faces are others.
inline void Join(Near& s) {
    constexpr int kSlots = 4096;
    struct Room {
        int16_t first[kSlots], sides[kSlots];
        int16_t chain[kFacesMost * 3], id[kFacesMost * 3], after[kFacesMost * 3];
        float at[kFacesMost * 3][3];
    };
    static thread_local Room s_room;
    Room& room = s_room;  // (looked up once: a thread's own is slow to come by, and this is asked for in every loop here)
    int16_t* const first = room.first;
    int16_t* const sides = room.sides;
    int16_t* const chain = room.chain;
    int16_t* const id = room.id;
    int16_t* const after = room.after;
    float(*const at)[3] = room.at;
    std::memset(room.first, -1, sizeof(room.first)), std::memset(room.sides, -1, sizeof(room.sides));
    constexpr float kCell = 0.02f, kPerCell = 1.0f / kCell;  // (over twice kWeld: a corner looks in the two nearest cells each way at the most, in its own alone as a rule)
    const auto slot = [](int x, int y, int z) { return (static_cast<unsigned>(x) * 73856093u ^ static_cast<unsigned>(y) * 19349663u ^ static_cast<unsigned>(z) * 83492791u) & (kSlots - 1); };
    int corners = 0;
    for (int k = 0; k < s.count; ++k)
        for (int c = 0; c < 3; ++c) {
            const float* p = s.face[k].p[c];
            int cell[3][2], many[3];
            for (int i = 0; i < 3; ++i) {
                const float u = p[i] * kPerCell;
                int down = static_cast<int>(u);
                down -= static_cast<float>(down) > u;
                const float part = (u - static_cast<float>(down)) * kCell;
                cell[i][0] = down, many[i] = 1;
                if (part < kWeld)
                    cell[i][1] = cell[i][0] - 1, many[i] = 2;
                else if (part > kCell - kWeld)
                    cell[i][1] = cell[i][0] + 1, many[i] = 2;
            }
            int found = -1;
            for (int x = 0; x < many[0] && found < 0; ++x)
                for (int y = 0; y < many[1] && found < 0; ++y)
                    for (int z = 0; z < many[2] && found < 0; ++z)
                        for (int j = first[slot(cell[0][x], cell[1][y], cell[2][z])]; j >= 0; j = chain[j]) {
                            const float d[3] = {at[j][0] - p[0], at[j][1] - p[1], at[j][2] - p[2]};
                            if (Dot(d, d) <= kWeld * kWeld) {
                                found = j;
                                break;
                            }
                        }
            if (found < 0) {
                found = corners++;
                at[found][0] = p[0], at[found][1] = p[1], at[found][2] = p[2];
                const unsigned h = slot(cell[0][0], cell[1][0], cell[2][0]);
                chain[found] = first[h], first[h] = static_cast<int16_t>(found);
            }
            id[k * 3 + c] = static_cast<int16_t>(found);
        }
    // Its sides by their two corners.

    for (int k = 0; k < s.count; ++k)
        for (int c = 0; c < 3; ++c) {
            const unsigned h = slot(id[k * 3 + c], id[k * 3 + (c + 1) % 3], 7);
            after[k * 3 + c] = sides[h], sides[h] = static_cast<int16_t>(k * 3 + c);
        }
    for (int k = 0; k < s.count; ++k)
        for (int c = 0; c < 3; ++c) {
            Face& f = s.face[k];
            f.next[c] = -1, f.edge[c] = kOpen;
            const int a = id[k * 3 + c], b = id[k * 3 + (c + 1) % 3];
            float best = -2.0f;
            for (int j = sides[slot(b, a, 7)]; j >= 0; j = after[j]) {
                if (id[j] != b)
                    continue;
                const int o = j / 3, e = j - o * 3;
                if (o == k || id[e == 2 ? j - 2 : j + 1] != a)
                    continue;
                // (More than one there: the one that stands out furthest before this face is what a hand on it comes to.)
                const Face& g = s.face[o];
                float up[3];
                for (int i = 0; i < 3; ++i)
                    up[i] = g.p[(e + 2) % 3][i] - f.p[c][i];
                const float high = Dot(f.n, up), even = Dot(f.n, g.n), by = high > 0.0f ? 1.0f - even : even - 1.0f;
                if (by <= best)
                    continue;
                best = by, f.next[c] = static_cast<int16_t>(o);
                f.edge[c] = even > kEven ? kFlat : high > 0.0f ? kConcave : kConvex;
            }
        }
}

}  // namespace nearfaces
