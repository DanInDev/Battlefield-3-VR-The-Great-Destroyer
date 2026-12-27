#pragma once
// A made-up world of exact faces for the free hand's one rule (src/nearfaces.h; src/glideride.h, src/glidewhole.h: weapon.txt "handglide"), and a person's hand going about in it: boxes with
// sharp and rounded edges, crates on the ground, boards, posts, slits, corners, stairs, rubble, a rock, uneven ground, the game's own cars (tools/carshapes.py). Header only; no rule of the
// hand's own in it. tools/glidejudge.cpp judges by it, tools/glideview.cpp draws it, tools/glideworldtest.cpp holds it to its word.
//
//   glideworld::Place place = glideworld::PlaceNamed("crate");            // a world and the ways that fit it (Names(): all of them)
//   for (const glideworld::Way& way : place.ways) {
//       glideworld::World world = place.world;                            // (its own copy: things move, go away)
//       glideworld::Reader reader;                                        // what the game's side keeps from one picture to the next
//       glideworld::Now now;                                              // the real hand, his shoulder, his body, at a time
//       for (float t = 0; t < way.seconds; t += 1.0f / 72.0f) {
//           world.At(t);
//           way.At(t, now);
//           const palmflat::HandIn in = glideworld::HandOf(world, now, skin, right, 1.0f / 72.0f);
//           reader.Round(world, in.origin, middle, radius, near);         // near: nearfaces::Near, as shapenearrun::Round gives it
//           glideride::Step(state, in, near, out);
//       }
//   }
// Everything here is the world less World::base (whole metres, as the game's levels lie: at 1254 66 -838); what HandOf and Round give is less the picture's own origin, which goes on in whole
// metres as he walks. y up; he stands toward -z of a thing and looks toward +z.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "nearfaces.h"
#include "palmflat.h"
#include "palmskinfile.h"
#include "palmworld.h"

namespace glideworld {

using nearfaces::Face;
using nearfaces::Near;

struct P {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float& operator[](int i) { return (&x)[i]; }
    float operator[](int i) const { return (&x)[i]; }
    const float* f() const { return &x; }
    float* f() { return &x; }
};
inline P operator+(P a, P b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline P operator-(P a, P b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline P operator*(P a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float Dot(P a, P b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline P Cross(P a, P b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Length(P a) { return std::sqrt(Dot(a, a)); }
inline P Unit(P a) {
    const float l = Length(a);
    return l > 1e-9f ? a * (1.0f / l) : P{0, 1, 0};
}
inline P Of(const float* a) { return {a[0], a[1], a[2]}; }
inline P Mix(P a, P b, float k) { return a + (b - a) * k; }
inline constexpr float kDeg = 3.14159265f / 180.0f;
// v turned about the unit a by so many degrees.
inline P About(P v, P a, float degrees) {
    const float c = std::cos(degrees * kDeg), s = std::sin(degrees * kDeg);
    return v * c + Cross(a, v) * s + a * (Dot(a, v) * (1.0f - c));
}

// A seed's own numbers, the same everywhere.
struct Dice {
    uint32_t s;
    explicit Dice(uint32_t seed) : s(seed * 2654435761u + 0x9E3779B9u) {}
    uint32_t Next() {
        s ^= s << 13, s ^= s >> 17, s ^= s << 5;
        return s;
    }
    float Even(float low, float high) { return low + (high - low) * static_cast<float>(Next() & 0xFFFFFF) / 16777215.0f; }
};

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Meshes: triangles by the right hand round their way out.

using Mesh = std::vector<Face>;

inline void Tri(Mesh& m, P a, P b, P c) {
    Face f;
    const P q[3] = {a, b, c};
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < 3; ++i)
            f.p[k][i] = q[k][i];
    if (nearfaces::WayOut(f))
        m.push_back(f);
}
inline void Quad(Mesh& m, P a, P b, P c, P d) {  // (round its way out)
    Tri(m, a, b, c), Tri(m, a, c, d);
}
inline Mesh Moved(Mesh m, P by) {
    for (Face& f : m)
        for (auto& q : f.p)
            for (int i = 0; i < 3; ++i)
                q[i] += by[i];
    return m;
}
inline Mesh Turned(Mesh m, P axis, float degrees, P round = {}) {
    axis = Unit(axis);
    for (Face& f : m) {
        for (auto& q : f.p) {
            const P o = round + About(Of(q) - round, axis, degrees);
            for (int i = 0; i < 3; ++i)
                q[i] = o[i];
        }
        nearfaces::WayOut(f);
    }
    return m;
}
inline Mesh Joined(Mesh a, const Mesh& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}
inline Mesh Sheet(Mesh m) {  // (nothing behind it: it stops from both sides)
    for (Face& f : m)
        f.sheet = true;
    return m;
}
// A box round 0 by its halves, its edges and corners rounded by r in n steps a quarter's half (0: sharp).
inline Mesh Box(P half, float r = 0.0f, int n = 1) {
    Mesh m;
    if (r <= 0.0f)
        n = 0;
    const int most = 2 * n + 1;  // (points a side: n + 1 to the left, n + 1 to the right)
    for (int axis = 0; axis < 3; ++axis)
        for (int side = -1; side <= 1; side += 2) {
            const int u = (axis + 1) % 3, v = (axis + 2) % 3;
            const auto at = [&](int i, int j) {
                const auto turn = [&](int k) { return n == 0 ? 0.0f : std::tan((k <= n ? static_cast<float>(k - n) : static_cast<float>(k - n - 1)) / static_cast<float>(n) * 45.0f * kDeg); };
                P way, o;
                way[axis] = static_cast<float>(side), way[u] = turn(i), way[v] = turn(j);
                way = Unit(way);
                o[axis] = static_cast<float>(side) * (half[axis] - r), o[u] = (i <= n ? -1.0f : 1.0f) * (half[u] - r), o[v] = (j <= n ? -1.0f : 1.0f) * (half[v] - r);
                return o + way * r;
            };
            for (int i = 0; i < most; ++i)
                for (int j = 0; j < most; ++j) {
                    if (side > 0)
                        Quad(m, at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1));
                    else
                        Quad(m, at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j));
                }
        }
    return m;
}
// An outline (x, z; seen from above against the clock is out... by its own turn either way) drawn up from y0 to y1, closed.
inline Mesh Drawn(std::vector<std::pair<float, float>> outline, float y0, float y1) {
    Mesh m;
    float area = 0.0f;
    const size_t n = outline.size();
    for (size_t i = 0; i < n; ++i)
        area += outline[i].first * outline[(i + 1) % n].second - outline[(i + 1) % n].first * outline[i].second;
    if (area > 0.0f)
        std::reverse(outline.begin(), outline.end());
    for (size_t i = 0; i < n; ++i) {
        const auto a = outline[i], b = outline[(i + 1) % n];
        Quad(m, {a.first, y0, a.second}, {b.first, y0, b.second}, {b.first, y1, b.second}, {a.first, y1, a.second});
    }
    for (size_t i = 1; i + 1 < n; ++i) {  // (a convex one's ends)
        const auto a = outline[0], b = outline[i], c = outline[i + 1];
        Tri(m, {a.first, y1, a.second}, {b.first, y1, b.second}, {c.first, y1, c.second});
        Tri(m, {a.first, y0, a.second}, {c.first, y0, c.second}, {b.first, y0, b.second});
    }
    return m;
}
inline Mesh Post(float radius, int sides, float y0, float y1, float turn = 0.0f) {  // (radius: to its corners)
    std::vector<std::pair<float, float>> o;
    for (int i = 0; i < sides; ++i) {
        const float a = (static_cast<float>(i) * 360.0f / static_cast<float>(sides) + turn) * kDeg;
        o.push_back({radius * std::cos(a), radius * std::sin(a)});
    }
    return Drawn(o, y0, y1);
}
inline Mesh SquarePost(float width, float y0, float y1, float turn = 0.0f) { return Post(width * 0.70710678f, 4, y0, y1, 45.0f + turn); }
// A board: its top at y 0, wide (x), deep (z), thick.
inline Mesh Board(float wide, float deep, float thick) { return Moved(Box({wide * 0.5f, thick * 0.5f, deep * 0.5f}), {0.0f, -thick * 0.5f, 0.0f}); }
// Two blocks with a slit between them, their fronts at z 0 facing -z.
inline Mesh Slit(float gap) {
    return Joined(Moved(Box({0.5f, 0.6f, 0.25f}), {-0.5f - gap * 0.5f, 0.0f, 0.25f}), Moved(Box({0.5f, 0.6f, 0.25f}), {0.5f + gap * 0.5f, 0.0f, 0.25f}));
}
// A floor at y 0 and a wall at z 0 as one mesh with their line in common; the floor toward -z.
inline Mesh CornerJoined(float size = 2.0f) {
    Mesh m;
    Quad(m, {-size, 0, 0}, {size, 0, 0}, {size, 0, -size}, {-size, 0, -size});
    Quad(m, {size, 0, 0}, {-size, 0, 0}, {-size, size, 0}, {size, size, 0});
    return m;
}
// Stairs going up toward +z from z 0, y 0; closed.
inline Mesh Stairs(int steps, float rise, float deep, float wide) {
    Mesh m;
    const float h = wide * 0.5f, back = static_cast<float>(steps) * deep, low = -0.3f;
    for (int i = 0; i < steps; ++i) {
        const float y0 = i == 0 ? low : static_cast<float>(i) * rise, y1 = static_cast<float>(i + 1) * rise, z0 = static_cast<float>(i) * deep, z1 = z0 + deep;
        Quad(m, {h, y0, z0}, {-h, y0, z0}, {-h, y1, z0}, {h, y1, z0});
        Quad(m, {h, y1, z0}, {-h, y1, z0}, {-h, y1, z1}, {h, y1, z1});
        Quad(m, {-h, low, z0}, {h, low, z0}, {h, low, z1}, {-h, low, z1});
        // (Its sides and its back, a piece for each step's height, so that every corner is a corner for all.)
        for (int j = 0; j <= i; ++j) {
            const float a = j == 0 ? low : static_cast<float>(j) * rise, b = static_cast<float>(j + 1) * rise;
            Quad(m, {-h, a, z0}, {-h, a, z1}, {-h, b, z1}, {-h, b, z0});
            Quad(m, {h, a, z1}, {h, a, z0}, {h, b, z0}, {h, b, z1});
            if (i == steps - 1)
                Quad(m, {-h, a, back}, {h, a, back}, {h, b, back}, {-h, b, back});
        }
    }
    return m;
}
// A stone: a ball of 20 x 4^steps faces, each corner in and out by up to so much of its size.
inline Mesh Rock(P half, float rough, uint32_t seed, int steps = 2) {
    const float g = 1.6180340f;
    const P c[12] = {{-1, g, 0}, {1, g, 0}, {-1, -g, 0}, {1, -g, 0}, {0, -1, g}, {0, 1, g}, {0, -1, -g}, {0, 1, -g}, {g, 0, -1}, {g, 0, 1}, {-g, 0, -1}, {-g, 0, 1}};
    const int t[20][3] = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
                          {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
    struct T {
        P a, b, c;
    };
    std::vector<T> now;
    for (const auto& k : t)
        now.push_back({Unit(c[k[0]]), Unit(c[k[1]]), Unit(c[k[2]])});
    for (int s = 0; s < steps; ++s) {
        std::vector<T> next;
        for (const T& k : now) {
            const P ab = Unit(Mix(k.a, k.b, 0.5f)), bc = Unit(Mix(k.b, k.c, 0.5f)), ca = Unit(Mix(k.c, k.a, 0.5f));
            next.push_back({k.a, ab, ca}), next.push_back({ab, k.b, bc}), next.push_back({ca, bc, k.c}), next.push_back({ab, bc, ca});
        }
        now.swap(next);
    }
    const auto out = [&](P w) {
        // (By the place alone, so that a corner is the same for all its faces: a few waves.)
        Dice d(seed);
        float k = 0.0f;
        for (int i = 0; i < 6; ++i) {
            const P q = Unit({d.Even(-1, 1), d.Even(-1, 1), d.Even(-1, 1)});
            const float f = d.Even(2.0f, 7.0f), p = d.Even(0.0f, 6.28f);
            k += std::sin(Dot(q, w) * f + p) / 3.0f;
        }
        const float r = 1.0f + rough * k;
        return P{w.x * half.x * r, w.y * half.y * r, w.z * half.z * r};
    };
    Mesh m;
    for (const T& k : now)
        Tri(m, out(k.a), out(k.b), out(k.c));
    return m;
}
// Uneven ground round 0: squares of `cell`, each corner up or down by up to `bump`; its long waves so high. Open, facing up.
inline float GroundAt(float x, float z, float waves) { return waves * (std::sin(x * 2.1f + 0.7f) * 0.5f + std::sin(z * 1.7f - 0.4f) * 0.5f); }
inline Mesh Ground(float x0, float x1, float z0, float z1, float cell, float bump, float waves, uint32_t seed) {
    const int nx = static_cast<int>(std::lround((x1 - x0) / cell)), nz = static_cast<int>(std::lround((z1 - z0) / cell));
    std::vector<P> q;
    Dice d(seed);
    for (int j = 0; j <= nz; ++j)
        for (int i = 0; i <= nx; ++i) {
            const float x = x0 + static_cast<float>(i) * cell, z = z0 + static_cast<float>(j) * cell;
            q.push_back({x, GroundAt(x, z, waves) + d.Even(-bump, bump), z});
        }
    Mesh m;
    const auto at = [&](int i, int j) { return q[static_cast<size_t>(j * (nx + 1) + i)]; };
    for (int j = 0; j < nz; ++j)
        for (int i = 0; i < nx; ++i)
            Quad(m, at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j));
    return m;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The world: things, each its own body in the game; some move, some go away.

struct Thing {
    std::string name;
    int first = 0, count = 0;
    bool closed = true;                              // something inside it (else a skin: a ground, a car's panels)
    ground::What what = ground::kStatic;
    int material = 7;
    bool skin = false;                               // of panels with room behind them (a car): what's behind a face of it isn't in it if it went there round it
    float gone = FLT_MAX;                            // from this second on it isn't there
    std::function<void(float t, float* m)> move;     // its place at a time (3x4), or none: it stands
};
inline void Still(float* m) {
    const float one[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    std::memcpy(m, one, sizeof(one));
}
struct World {
    std::vector<Face> rest, now;                     // (now: as its things are at this second)
    std::vector<P> low, high;                        // each face's own box, now
    std::vector<Thing> things;
    int base[3] = {1254, 66, -838};
    bool floor = false;                              // thing 0 is the ground he's on
    float seconds = 0.0f;
    unsigned changes = 0;                            // one more whenever its faces are others than before

    int Add(const Mesh& m, const char* name, ground::What what = ground::kStatic, int material = 7, bool closed = true) {
        Thing t;
        t.name = name, t.first = static_cast<int>(rest.size()), t.count = static_cast<int>(m.size()), t.what = what, t.material = material, t.closed = closed;
        const int k = static_cast<int>(things.size());
        for (Face f : m) {
            f.thing = k + 1, f.what = static_cast<uint8_t>(what), f.material = material;
            rest.push_back(f);
        }
        things.push_back(t);
        now = rest;
        low.resize(rest.size()), high.resize(rest.size());
        for (size_t i = 0; i < now.size(); ++i)
            Edges(i);
        ++changes;
        return k;
    }
    void Edges(size_t i) {
        for (int a = 0; a < 3; ++a) {
            low[i][a] = std::fmin(now[i].p[0][a], std::fmin(now[i].p[1][a], now[i].p[2][a]));
            high[i][a] = std::fmax(now[i].p[0][a], std::fmax(now[i].p[1][a], now[i].p[2][a]));
        }
    }
    bool There(int thing, float t) const { return t < things[static_cast<size_t>(thing)].gone; }
    void PlaceOf(int thing, float t, float* m) const {
        Still(m);
        if (things[static_cast<size_t>(thing)].move)
            things[static_cast<size_t>(thing)].move(t, m);
    }
    void At(float t) {
        for (size_t k = 0; k < things.size(); ++k) {
            const Thing& g = things[k];
            if (g.gone < FLT_MAX && (seconds < g.gone) != (t < g.gone))
                ++changes;
            if (!g.move)
                continue;
            float m[12], b[12], e[12];
            g.move(t, m), g.move(t - 0.002f, b), g.move(t + 0.002f, e);
            bool same = true;
            for (int i = g.first; i < g.first + g.count; ++i) {
                Face& f = now[static_cast<size_t>(i)];
                const Face& r = rest[static_cast<size_t>(i)];
                P mid, v0, v1;
                for (int c = 0; c < 3; ++c) {
                    float x[3];
                    solid::Place(m, r.p[c], x);
                    same = same && std::memcmp(x, f.p[c], sizeof(x)) == 0;
                    std::memcpy(f.p[c], x, sizeof(x));
                    mid = mid + Of(r.p[c]) * (1.0f / 3.0f);
                }
                solid::Place(b, mid.f(), v0.f()), solid::Place(e, mid.f(), v1.f());
                for (int a = 0; a < 3; ++a)
                    f.v[a] = (v1[a] - v0[a]) / 0.004f;
                nearfaces::WayOut(f);
                Edges(static_cast<size_t>(i));
            }
            changes += !same;
        }
        seconds = t;
    }
    bool Lies(size_t i) const { return There(now[i].thing - 1, seconds); }
};

// The first face a way from a to b goes in through, from its front (a sheet's either); at: 0 at a.
inline int First(const World& w, P a, P b, float* at = nullptr) {
    float best = 2.0f;
    int which = -1;
    P lo, hi;
    for (int i = 0; i < 3; ++i)
        lo[i] = std::fmin(a[i], b[i]), hi[i] = std::fmax(a[i], b[i]);
    for (size_t i = 0; i < w.now.size(); ++i) {
        if (w.low[i].x > hi.x || w.high[i].x < lo.x || w.low[i].y > hi.y || w.high[i].y < lo.y || w.low[i].z > hi.z || w.high[i].z < lo.z || !w.Lies(i))
            continue;
        float t = 0.0f;
        if (nearfaces::Through(w.now[i], a.f(), b.f(), &t) && t < best)
            best = t, which = static_cast<int>(i);
    }
    if (at)
        *at = which < 0 ? 1.0f : best;
    return which;
}
// ... as the game's own cast answers it (what palmflat.h's rays ask): from and to less World::base.
inline bool Cast(const World& w, const float* from, const float* to, ground::SweepHit& hit) {
    hit = ground::SweepHit{};
    float at = 0.0f;
    const P a = Of(from), b = Of(to);
    const int k = First(w, a, b, &at);
    if (k < 0)
        return false;
    const Face& f = w.now[static_cast<size_t>(k)];
    hit.hit = true, hit.along = at, hit.what = static_cast<ground::What>(f.what), hit.entity = static_cast<uint32_t>(f.thing), hit.material = f.material;
    const P p = Mix(a, b, at);
    const float side = Dot(Of(f.n), b - a) > 0.0f ? -1.0f : 1.0f;
    for (int i = 0; i < 3; ++i)
        hit.point[i] = p[i], hit.normal[i] = f.n[i] * side;
    return true;
}
// Down (or by any other way) onto what's there: the place and its way out. False: nothing within 3 m.
inline bool Onto(const World& w, P from, P way, P& at, P& out) {
    ground::SweepHit hit;
    const P to = from + Unit(way) * 3.0f;
    if (!Cast(w, from.f(), to.f(), hit))
        return false;
    at = Of(hit.point), out = Of(hit.normal);
    return true;
}

// What the game's side keeps for one hand (src/shapenearrun.h's Round, by its words there): the faces within a radius, joined; the same ones left as they are; their order any.
struct Reader {
    std::vector<int> have;
    int origin[3] = {};
    P middle;
    float radius = -1.0f;
    unsigned changes = 0, serial = 100;
    const World* of = nullptr;
    float spare = 0.10f;   // so much further is read than asked, for the next pictures

    bool Round(const World& w, const int from[3], const float* round, float want, Near& s) {
        P m;  // (less base)
        for (int i = 0; i < 3; ++i)
            m[i] = round[i] + static_cast<float>(from[i] - w.base[i]);
        if (of == &w && changes == w.changes && std::memcmp(origin, from, sizeof(origin)) == 0 && Length(m - middle) + want <= radius)
            return true;
        std::vector<std::pair<float, int>> in;
        const float r = want + spare;
        for (size_t i = 0; i < w.now.size(); ++i) {
            const P &lo = w.low[i], &hi = w.high[i];
            if (lo.x > m.x + r || hi.x < m.x - r || lo.y > m.y + r || hi.y < m.y - r || lo.z > m.z + r || hi.z < m.z - r || !w.Lies(i))
                continue;
            float at[3];
            if (const float off = nearfaces::Closest(w.now[i], m.f(), at); off <= r)
                in.push_back({off, static_cast<int>(i)});
        }
        s.whole = in.size() <= static_cast<size_t>(nearfaces::kFacesMost);
        if (!s.whole) {
            std::sort(in.begin(), in.end());
            in.resize(static_cast<size_t>(nearfaces::kFacesMost));
        }
        std::vector<int> now;
        for (const auto& k : in)
            now.push_back(k.second);
        std::sort(now.begin(), now.end());
        const bool same = of == &w && changes == w.changes && now == have && std::memcmp(origin, from, sizeof(origin)) == 0;
        of = &w, changes = w.changes, middle = m, radius = s.whole ? r : (in.empty() ? r : in.back().first);
        std::memcpy(origin, from, sizeof(origin));
        s.have = true;
        std::memcpy(s.origin, from, sizeof(s.origin));
        std::memcpy(s.middle, round, sizeof(s.middle));
        s.radius = radius;
        s.at = static_cast<unsigned long long>(w.seconds * 1000.0f) + 100000;
        if (same)
            return true;
        have = now;
        s.serial = ++serial;
        s.count = static_cast<int>(have.size());
        Dice d(serial);
        std::vector<int> order = have;
        for (size_t i = order.size(); i > 1; --i)
            std::swap(order[i - 1], order[d.Next() % i]);
        for (int k = 0; k < s.count; ++k) {
            Face f = w.now[static_cast<size_t>(order[static_cast<size_t>(k)])];
            for (auto& q : f.p)
                for (int i = 0; i < 3; ++i)
                    q[i] += static_cast<float>(w.base[i] - from[i]);
            s.face[k] = f;
        }
        nearfaces::Join(s);
        return true;
    }
};

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// A person's hand.

struct Now {
    P palm, facing{0, -1, 0}, fingers{0, 0, 1};  // the middle of the palm's skin; out of the palm; the way the fingers point
    P velocity;                                  // the hand's own (m/s), without his body's
    P shoulder, body;                            // body: how far he has gone since the way began
    bool walks = false;
    float curl = 0.0f;
    int straight = -1;                           // that finger straight, the others curled
};
struct Key {
    P palm, facing, fingers;
    float speed = 0.35f;  // on the way to it (m/s)
    float hold = 0.0f;    // ... and there so long (seconds)
};
struct Sample {
    P palm, facing, fingers, velocity, body;
};
struct Still_ {
    float from, to;  // held still there (but for its tremble)
};
struct Way {
    std::string name;
    float seconds = 0.0f, speed = 0.35f;
    std::vector<Sample> at;                      // every kEvery seconds
    P shoulder;                                  // as the way begins; it goes with his body
    bool walks = false;
    uint32_t seed = 1;
    float shake = 0.001f, wag = 0.5f;            // his hand's tremble (metres, degrees)
    float curl = 0.0f;
    int straight = -1;
    std::vector<Still_> still;
    static constexpr float kEvery = 0.002f;

    void At(float t, Now& n) const {
        const float u = solid::Within(t, 0.0f, seconds) / kEvery;
        const size_t k = (std::min)(static_cast<size_t>(u), at.size() - 2);
        const float part = solid::Within(u - static_cast<float>(k), 0.0f, 1.0f);
        const Sample &a = at[k], &b = at[k + 1];
        n.palm = Mix(a.palm, b.palm, part), n.facing = Unit(Mix(a.facing, b.facing, part)), n.fingers = Unit(Mix(a.fingers, b.fingers, part));
        n.velocity = Mix(a.velocity, b.velocity, part), n.body = Mix(a.body, b.body, part);
        n.walks = walks, n.curl = curl, n.straight = straight;
        // His tremble: three waves a way, 1.7 to 9 a second.
        Dice d(seed);
        P off, going, turn;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j) {
                const float f = d.Even(1.7f + 2.4f * static_cast<float>(j), 4.1f + 2.4f * static_cast<float>(j)) * 6.2831853f, p = d.Even(0.0f, 6.28f), q = d.Even(0.0f, 6.28f);
                const float size = shake * (0.5f - 0.13f * static_cast<float>(j)) * 0.8f;
                off[i] += size * std::sin(f * t + p), going[i] += size * f * std::cos(f * t + p);
                turn[i] += wag * (0.5f - 0.13f * static_cast<float>(j)) * 0.8f * std::sin(f * t + q);
            }
        n.palm = n.palm + off, n.velocity = n.velocity + going;
        if (const float l = Length(turn); l > 1e-6f)
            n.facing = About(n.facing, turn * (1.0f / l), l), n.fingers = About(n.fingers, turn * (1.0f / l), l);
        n.shoulder = shoulder + n.body;
    }
};
// A way through its keys, with soft starts and stops: the plain one, evened twice over `soft` seconds.
inline Way Go(std::string name, const std::vector<Key>& keys, P shoulder, P walk = {}, float curl = 0.0f, uint32_t seed = 0) {
    Way w;
    w.name = std::move(name), w.shoulder = shoulder, w.walks = Length(walk) > 0.01f, w.curl = curl;
    for (const char c : w.name)
        seed = seed * 31u + static_cast<uint32_t>(c);
    w.seed = seed;
    float most = 0.0f;
    std::vector<Sample> raw;
    const auto put = [&](const Sample& s) { raw.push_back(s); };
    Sample s;
    s.palm = keys[0].palm, s.facing = Unit(keys[0].facing), s.fingers = Unit(keys[0].fingers);
    const float before = 0.35f;
    for (int i = 0; i < static_cast<int>((before + keys[0].hold) / Way::kEvery); ++i)
        put(s);
    std::vector<Still_> still;
    for (size_t k = 1; k < keys.size(); ++k) {
        const Key &a = keys[k - 1], &b = keys[k];
        const float far_ = Length(b.palm - a.palm), turn = std::acos(solid::Within(Dot(Unit(a.facing), Unit(b.facing)), -1.0f, 1.0f)) / kDeg,
                    twist = std::acos(solid::Within(Dot(Unit(a.fingers), Unit(b.fingers)), -1.0f, 1.0f)) / kDeg;
        const float takes = std::fmax(far_ / b.speed, std::fmax(turn, twist) / 160.0f);
        most = std::fmax(most, far_ > 0.0f ? b.speed : 0.0f);
        const int n = (std::max)(1, static_cast<int>(takes / Way::kEvery));
        for (int i = 1; i <= n; ++i) {
            const float u = static_cast<float>(i) / static_cast<float>(n);
            s.palm = Mix(a.palm, b.palm, u), s.facing = Unit(Mix(Unit(a.facing), Unit(b.facing), u)), s.fingers = Unit(Mix(Unit(a.fingers), Unit(b.fingers), u));
            put(s);
        }
        const float from = static_cast<float>(raw.size()) * Way::kEvery;
        for (int i = 0; i < static_cast<int>(b.hold / Way::kEvery); ++i)
            put(s);
        if (b.hold >= 0.8f && !w.walks)
            still.push_back({from, static_cast<float>(raw.size()) * Way::kEvery});
    }
    for (int i = 0; i < static_cast<int>(0.45f / Way::kEvery); ++i)
        put(s);
    w.speed = most;
    // (His body: from the first key's end on, softly.)
    for (size_t i = 0; i < raw.size() && w.walks; ++i)
        raw[i].body = walk * std::fmax(0.0f, static_cast<float>(i) * Way::kEvery - before);
    const float soft = most > 1.5f ? 0.14f : 0.10f;
    const int half = static_cast<int>(soft * 0.5f / Way::kEvery);
    for (int pass = 0; pass < 2; ++pass) {
        std::vector<Sample> out(raw.size());
        Sample sum;
        const int n = static_cast<int>(raw.size());
        const auto get = [&](int i) -> const Sample& { return raw[static_cast<size_t>((std::max)(0, (std::min)(n - 1, i)))]; };
        const auto add = [&](const Sample& q, float k) { sum.palm = sum.palm + q.palm * k, sum.facing = sum.facing + q.facing * k, sum.fingers = sum.fingers + q.fingers * k, sum.body = sum.body + q.body * k; };
        for (int i = -half; i <= half; ++i)
            add(get(i), 1.0f);
        const float one = 1.0f / static_cast<float>(2 * half + 1);
        for (int i = 0; i < n; ++i) {
            out[static_cast<size_t>(i)].palm = sum.palm * one, out[static_cast<size_t>(i)].facing = Unit(sum.facing), out[static_cast<size_t>(i)].fingers = Unit(sum.fingers), out[static_cast<size_t>(i)].body = sum.body * one;
            add(get(i + half + 1), 1.0f), add(get(i - half), -1.0f);
        }
        raw.swap(out);
    }
    for (Sample& q : raw)
        q.palm = q.palm + q.body;
    for (size_t i = 0; i < raw.size(); ++i) {
        const size_t a = i >= 4 ? i - 4 : 0, b = (std::min)(i + 4, raw.size() - 1);
        raw[i].velocity = ((raw[b].palm - raw[b].body) - (raw[a].palm - raw[a].body)) * (1.0f / (static_cast<float>(b - a) * Way::kEvery));
    }
    for (Still_& q : still)
        if (q.from += 0.35f; q.to - 0.12f > q.from)
            w.still.push_back({q.from, q.to - 0.12f});
    w.at.swap(raw);
    w.seconds = static_cast<float>(w.at.size() - 1) * Way::kEvery;
    return w;
}

// What palmflat.h's rules, and the one rule, are given of it: `in.bones` is `bones`, to be kept as long as `in`. His floor's as the game's side has it (the way up under the palm, and how far
// the hand is lifted onto it), where World::floor.
inline palmflat::HandIn HandOf(const World& w, const Now& n, const palmflat::Skin& skin, bool right, float dt, float (*bones)[12]) {
    palmflat::HandIn in;
    palmworld::RealHand real;
    P body = n.shoulder;
    for (int i = 0; i < 3; ++i)
        in.origin[i] = w.base[i] + static_cast<int>(std::floor(body[i]));
    const P less{static_cast<float>(w.base[0] - in.origin[0]), static_cast<float>(w.base[1] - in.origin[1]), static_cast<float>(w.base[2] - in.origin[2])};
    for (int i = 0; i < 3; ++i)
        real.palm[i] = n.palm[i] + less[i], real.facing[i] = n.facing[i], real.fingers[i] = n.fingers[i], in.velocity[i] = n.velocity[i], in.shoulder[i] = n.shoulder[i] + less[i];
    palmworld::Relaxed(real, n.curl, 0.0f, n.straight);
    std::memcpy(bones, real.bones, sizeof(real.bones));
    in.open = true, in.moving = n.walks, in.haveShoulder = true, in.skin = &skin, in.bones = bones, in.slides = true;
    in.dt = dt, in.now = static_cast<unsigned long long>(100000.5 + static_cast<double>(w.seconds) * 1000.0);
    palmworld::GloveOf(real, skin, right, in.glove);
    P at, up;
    if (w.floor) {
        World const& g = w;
        float best = -FLT_MAX;
        for (int i = g.things[0].first; i < g.things[0].first + g.things[0].count; ++i) {
            const Face& f = g.now[static_cast<size_t>(i)];
            const size_t k = static_cast<size_t>(i);
            if (g.low[k].x > n.palm.x || g.high[k].x < n.palm.x || g.low[k].z > n.palm.z || g.high[k].z < n.palm.z)
                continue;
            float t = 0.0f;
            const P a{n.palm.x, 5.0f, n.palm.z}, b{n.palm.x, -5.0f, n.palm.z};
            if (nearfaces::Through(f, a.f(), b.f(), &t) && 5.0f - 10.0f * t > best)
                best = 5.0f - 10.0f * t, up = Of(f.n);
        }
        if (best > -4.0f && up.y > 0.5f) {
            in.haveFloor = true;
            float lowest = 0.0f;
            const P foot = P{n.palm.x, best, n.palm.z} + less;
            for (int i = 0; i < 3; ++i)
                in.floorUp[i] = up[i], in.floorAt[i] = foot[i];
            for (int i = 0; i < skin.count; ++i) {
                float q[3], x[3];
                palmflat::Skinned(skin.points[i], bones, q);
                solid::Place(in.glove, q, x);
                lowest = std::fmin(lowest, Dot(Of(x) - foot, up) / up.y);
            }
            in.lift = lowest < -0.002f ? 0.002f - lowest : 0.0f;
        }
    }
    return in;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The places, and the ways that fit each.

struct Flat {   // a face of it with room to slide
    const char* name;
    P at, out, along;
    float room;
};
struct Edge {   // where one goes over into another: the first one's side of it, then the other's
    const char* name;
    P at, out, over, along;
    float before, after;  // how long each face is from it
};
struct Place {
    std::string name, group;
    World world;
    std::vector<Way> ways;
    bool there = true;     // false: its file of triangles isn't in this checkout
    std::string from = "python -I tools\\carshapes.py makes its triangles";  // ... and where it comes from
};

inline P Shoulder(const std::vector<Key>& keys, P out) {
    P lo{9e9f, 9e9f, 9e9f}, hi{-9e9f, -9e9f, -9e9f};
    for (const Key& k : keys)
        for (int i = 0; i < 3; ++i)
            lo[i] = std::fmin(lo[i], k.palm[i]), hi[i] = std::fmax(hi[i], k.palm[i]);
    const P middle = Mix(lo, hi, 0.5f);
    // From before the face he works on, from above it and toward him; no further from any of it than his arm.
    P way = Unit(out) * 1.0f + P{0.10f, 0.45f, -0.55f};
    if (out.y < -0.5f)
        way = P{0.10f, -0.35f, -1.0f};
    way = Unit(way);
    float off = 0.46f;
    for (int turn = 0; turn < 60; ++turn) {
        float most = 0.0f;
        for (const Key& k : keys)
            most = std::fmax(most, Length(k.palm - (middle + way * off)));
        if (most <= 0.70f)
            break;
        off -= 0.01f;
    }
    return middle + way * off;
}
// How a person lays it on a face: the palm to it, a little askew; the fingers up a wall, away from him on a top.
inline void Lay(P out, P& facing, P& fingers, float askew = 12.0f) {
    const P f = out * -1.0f;
    P up = std::fabs(out.y) > 0.6f ? P{0.18f, 0.0f, 1.0f} : P{0.0f, 1.0f, 0.0f};
    up = Unit(up - f * Dot(up, f));
    const P across = Cross(up, f);
    facing = Unit(About(About(f, across, askew), up, -askew * 0.6f));
    fingers = Unit(About(up, f, 14.0f));
}
inline std::string Say(const char* what, float value, const char* unit) {
    char text[64];
    std::snprintf(text, sizeof(text), "%s%g%s", what, static_cast<double>(value), unit);
    return text;
}

// Along a face, in and out of it, pressed, turned, walked past.
inline void OnFlat(Place& p, const Flat& f, bool more = true) {
    P facing, fingers;
    Lay(f.out, facing, fingers);
    const P u = Unit(f.along);
    const float r = std::fmin(f.room, 0.24f);
    const auto on = [&](float along, float deep, float speed, float hold = 0.0f) { return Key{f.at + u * along - f.out * deep, facing, fingers, speed, hold}; };
    const auto add = [&](const std::string& name, const std::vector<Key>& keys, P walk = {}, float curl = 0.0f) { p.ways.push_back(Go(std::string(f.name) + " " + name, keys, Shoulder(keys, f.out), walk, curl)); };
    const auto along = [&](float deep, float speed) {
        add("along " + Say("", deep * 100.0f, " cm deep at ") + Say("", speed, " m/s"), {on(-r, -0.10f, speed), on(-r, deep, std::fmin(speed, 0.6f)), on(r, deep, speed), on(-r, deep, speed), on(r * 0.5f, deep, speed), on(r * 0.5f, -0.12f, speed)});
    };
    for (const float deep : {0.0f, 0.02f, 0.05f, 0.10f})
        along(deep, 0.35f);
    if (more)
        along(0.05f, 0.1f), along(0.05f, 1.0f), along(0.05f, 2.0f), along(0.0f, 1.0f);
    add("60 cm straight in, held, out", {on(0.0f, -0.10f, 0.4f), on(0.0f, 0.55f, 0.4f, 1.2f), on(0.0f, -0.10f, 0.5f)});
    if (more)
        add("30 cm straight in at 2 m/s, held, out", {on(0.02f, -0.18f, 2.0f), on(0.02f, 0.30f, 2.0f, 1.0f), on(0.02f, -0.18f, 2.0f)});
    add("in at a slant", {on(-r, -0.14f, 0.5f), on(r, 0.16f, 0.5f, 0.4f), on(-r, -0.10f, 0.5f)});
    add("pressed 3 cm and held still", {on(0.0f, -0.08f, 0.35f), on(0.0f, 0.03f, 0.35f, 2.5f), on(0.0f, -0.08f, 0.35f)});
    // The wrist turning as it goes.
    {
        std::vector<Key> k = {on(-r, -0.08f, 0.35f), on(-r, 0.03f, 0.35f), on(0.0f, 0.03f, 0.3f), on(r, 0.03f, 0.3f), on(0.0f, 0.03f, 0.3f), on(0.0f, -0.10f, 0.35f)};
        const P by = f.out;
        k[2].fingers = About(fingers, by, 45.0f), k[2].facing = About(facing, Cross(by, u), 20.0f);
        k[3].fingers = About(fingers, by, 80.0f), k[3].facing = About(facing, u, 25.0f);
        k[4].fingers = About(fingers, by, 30.0f);
        add("the wrist turning, 3 cm deep", k);
    }
    // Edge-on, the back of the hand, a fist: it only stops there.
    {
        P up = Unit(fingers - f.out * Dot(fingers, f.out));
        const auto held = [&](float along, float deep, P face, P point, float hold = 0.0f) { return Key{f.at + u * along - f.out * deep, face, point, 0.4f, hold}; };
        add("fingertips first, 8 cm in", {held(0, -0.22f, up, f.out * -1.0f), held(0, -0.02f, up, f.out * -1.0f, 0.5f), held(0.06f, -0.02f, up, f.out * -1.0f), held(0, -0.22f, up, f.out * -1.0f)});
        add("its back first, 5 cm in", {held(0, -0.14f, f.out, up), held(0, 0.05f, f.out, up, 0.5f), held(0.06f, 0.05f, f.out, up), held(0, -0.14f, f.out, up)});
        add("a fist, 5 cm in", {held(0, -0.22f, up * -1.0f, f.out * -1.0f), held(0, -0.02f, up * -1.0f, f.out * -1.0f, 0.5f), held(0.06f, -0.02f, up * -1.0f, f.out * -1.0f), held(0, -0.22f, up * -1.0f, f.out * -1.0f)}, {}, 1.0f);
    }
    if (more) {
        std::vector<Key> k = {on(-0.05f, -0.10f, 0.35f), on(-0.05f, 0.05f, 0.35f, 1.2f), on(-0.05f, -0.10f, 0.35f)};
        add("past it as he walks 1 m/s, 5 cm deep", k, u * 1.0f);
    }
}
// Over an edge and back: so far inside of it (cutting it), at it, outside.
inline void OverEdge(Place& p, const Edge& e, bool more = true) {
    P f1, g1, f2, g2;
    Lay(e.out, f1, g1), Lay(e.over, f2, g2);
    const float c = Dot(e.out, e.over);
    const P on = Unit(e.over - e.out * c), down = Unit(e.out - e.over * c) * -1.0f;  // along the first toward the edge; along the other away from it
    const float b = std::fmin(e.after, 0.22f);
    const auto add = [&](const std::string& name, float in, float speed, bool turns) {
        const float a = std::fmin(e.before - std::fmax(in, 0.0f) - 0.03f, 0.20f);
        // (in: so far inside both faces; its corner is where the two ways meet.)
        const P corner = e.at - e.out * in - e.over * in;
        const auto key = [&](P at, bool second, float hold = 0.0f) { return Key{at, turns && second ? f2 : f1, turns && second ? g2 : g1, speed, hold}; };
        const std::vector<Key> k = {key(corner - on * a + e.out * (in + 0.10f), false), key(corner - on * a, false), key(corner, false), key(corner + down * b, true), key(corner, true), key(corner - on * a, false),
                                    key(corner - on * a + e.out * (in + 0.10f), false)};
        p.ways.push_back(Go(std::string(e.name) + " " + name + Say(" at ", speed, " m/s") + (turns ? ", the wrist with it" : ""), k, Shoulder(k, Unit(e.out + e.over))));
    };
    add("round it 3 cm outside", -0.03f, 0.35f, true);
    add("round it 1 cm outside", -0.01f, 0.35f, false);
    for (const float in : {0.0f, 0.01f, 0.02f, 0.035f, 0.05f, 0.08f})
        add(Say("cutting it by ", in * 100.0f, " cm"), in, 0.35f, false);
    add("cutting it by 3 cm", 0.03f, 0.35f, true);
    if (more) {
        for (const float speed : {0.1f, 1.0f, 2.0f})
            add("cutting it by 2 cm", 0.02f, speed, false), add("cutting it by 5 cm", 0.05f, speed, false);
        add("cutting it by 5 cm", 0.05f, 1.0f, true);
    }
    // Straight across it: from over the first face down through the edge at a slant.
    {
        const P over = e.at - on * 0.05f, m = e.at - on * 0.05f - e.out * 0.05f;
        const std::vector<Key> k = {{over + e.out * 0.10f, f1, g1, 0.35f, 0.0f}, {m, f1, g1, 0.35f, 0.3f}, {m - e.out * (b - 0.02f), f1, g1, 0.35f, 0.5f}, {m, f1, g1, 0.35f, 0.3f}, {over + e.out * 0.10f, f1, g1, 0.35f, 0.0f}};
        p.ways.push_back(Go(std::string(e.name) + " straight down through it, 5 cm inside the other face", k, Shoulder(k, Unit(e.out + e.over))));
    }
    // Along the edge, half over it.
    {
        const P u = Unit(e.along), in = e.at - e.out * 0.02f - e.over * 0.01f;
        const std::vector<Key> k = {{in - u * 0.18f + e.out * 0.10f, f1, g1, 0.35f, 0.0f}, {in - u * 0.18f, f1, g1, 0.35f, 0.0f}, {in + u * 0.18f, f1, g1, 0.35f, 0.0f}, {in - u * 0.18f, f1, g1, 0.35f, 0.0f}, {in - u * 0.18f + e.out * 0.10f, f1, g1, 0.35f, 0.0f}};
        p.ways.push_back(Go(std::string(e.name) + " along it, half over", k, Shoulder(k, Unit(e.out + e.over))));
    }
}
// Into an inner corner: along the first face into the other, up along that, and back.
inline void IntoCorner(Place& p, const Edge& e) {
    P f1, g1, f2, g2;
    Lay(e.out, f1, g1), Lay(e.over, f2, g2);
    const P from = e.over, up = e.out;  // (away from the corner along the first; along the second)
    for (const float deep : {0.0f, 0.03f, 0.08f})
        for (const float speed : {0.35f, 1.0f}) {
            if (deep == 0.0f && speed > 0.5f)
                continue;
            const P c = e.at - e.out * deep - e.over * deep;
            const std::vector<Key> k = {{c + from * 0.26f + up * (0.10f + deep), f1, g1, speed, 0.0f}, {c + from * 0.26f, f1, g1, speed, 0.0f}, {c, f1, g1, speed, 0.9f}, {c + up * 0.26f, f2, g2, speed, 0.0f}, {c, f2, g2, speed, 0.0f}, {c + from * 0.26f, f1, g1, speed, 0.0f},
                                        {c + from * 0.26f + up * (0.10f + deep), f1, g1, speed, 0.0f}};
            p.ways.push_back(Go(std::string(e.name) + Say(" into it ", deep * 100.0f, " cm deep") + Say(" at ", speed, " m/s"), k, Shoulder(k, Unit(e.out + e.over))));
        }
    // Straight into the second one, so far over the first.
    for (const float over : {0.02f, 0.05f, 0.10f, 0.20f}) {
        const P a = e.at + up * over;
        const std::vector<Key> k = {{a + from * 0.22f, f1, g1, 0.4f, 0.2f}, {a - from * 0.28f, f1, g1, 0.4f, 0.8f}, {a - from * 0.28f + up * 0.10f, f1, g1, 0.4f, 0.2f}, {a + from * 0.22f, f1, g1, 0.4f, 0.2f}};
        p.ways.push_back(Go(std::string(e.name) + Say(" straight into the second, ", over * 100.0f, " cm over the first"), k, Shoulder(k, Unit(e.out + e.over))));
    }
}
// Pressed far into both faces of an inner corner, held there, along it by a hand's width and out: the palm on the first, and edgewise (the fingers into the second, the hand's edge on the first, the thumb out).
inline void PressedInCorner(Place& p, const Edge& e) {
    P f1, g1;
    Lay(e.out, f1, g1);
    const P along = Unit(e.along);
    for (const bool blade : {false, true})
        for (const float deep : {0.05f, 0.15f})
            for (const float speed : {0.35f, 1.0f}) {
                const P f = blade ? Unit(Cross(e.out, e.over * -1.0f) + e.out * -0.10f) : f1, g = blade ? Unit(e.over * -1.0f + e.out * 0.12f) : g1;
                const P c = e.at - e.out * deep - e.over * deep, off = e.over * (0.30f + deep) + e.out * (0.14f + deep);
                const std::vector<Key> k = {{c + off, f, g, speed, 0.0f}, {c, f, g, speed, 1.0f}, {c + along * 0.10f, f, g, speed, 0.6f}, {c + off, f, g, speed, 0.0f}};
                p.ways.push_back(Go(std::string(e.name) + (blade ? " edgewise, pressed " : " flat, pressed ") + Say("", deep * 100.0f, " cm into both") + Say(" at ", speed, " m/s"), k, Shoulder(k, Unit(e.out + e.over))));
            }
}
// Round an upright thing at so far from its middle (across a quarter turn and half, there and back), and straight at it from before and beside its middle.
inline void RoundPost(Place& p, const char* name, P middle, float radius, bool more = true) {
    for (const float deep : {0.0f, 0.02f, 0.05f}) {
        for (const float speed : {0.35f, 1.0f}) {
            if (speed > 0.5f && (deep != 0.02f || !more))
                continue;
            const float r = radius - (std::min)(deep, radius * 0.8f);
            std::vector<Key> k;
            const int n = 16;
            for (int i = 0; i <= 2 * n; ++i) {
                const int j = i <= n ? i : 2 * n - i;
                const float a = (-170.0f + static_cast<float>(j) * 10.0f) * kDeg;  // (from his right side past the front to his left)
                const P out{std::cos(a), 0.0f, std::sin(a)};
                P f, g;
                Lay(out, f, g);
                k.push_back({middle + out * r, f, g, speed, 0.0f});
            }
            const P first = Unit(k.front().palm - middle);
            k.insert(k.begin(), Key{k.front().palm + first * 0.12f, k.front().facing, k.front().fingers, speed, 0.0f});
            k.push_back(Key{k.back().palm + first * 0.12f, k.back().facing, k.back().fingers, speed, 0.0f});
            p.ways.push_back(Go(std::string(name) + Say(" round it ", deep * 100.0f, " cm deep") + Say(" at ", speed, " m/s"), k, Shoulder(k, {0, 0, -1})));
        }
    }
    P f, g;
    Lay({0, 0, -1}, f, g);
    for (const float aside : {0.0f, 0.4f, 0.9f}) {
        const float x = aside * radius, front = -std::sqrt(std::fmax(radius * radius - x * x, 0.0f));
        const std::vector<Key> k = {{middle + P{x, 0, front - 0.14f}, f, g, 0.4f, 0.0f}, {middle + P{x, 0, front + 0.25f}, f, g, 0.4f, 0.9f}, {middle + P{x, 0, front - 0.14f}, f, g, 0.4f, 0.0f}};
        p.ways.push_back(Go(std::string(name) + (aside == 0.0f ? " straight at its middle, 25 cm in" : Say(" straight at it, ", aside * 100.0f, " % of its half beside its middle, 25 cm in")), k, Shoulder(k, {0, 0, -1})));
    }
    {  // Brushed past.
        const std::vector<Key> k = {{middle + P{-0.24f, 0, -radius + 0.02f}, f, g, 0.5f, 0.0f}, {middle + P{0.24f, 0, -radius + 0.02f}, f, g, 0.5f, 0.0f}, {middle + P{-0.24f, 0, -radius + 0.02f}, f, g, 0.5f, 0.0f}};
        p.ways.push_back(Go(std::string(name) + " swept across its front, 2 cm deep", k, Shoulder(k, {0, 0, -1})));
    }
}

inline Mesh FloorPlate(float size = 3.0f) {
    Mesh m;
    Quad(m, {-size, 0, -size}, {-size, 0, size}, {size, 0, size}, {size, 0, -size});
    return m;
}
// A file of the game's own triangles (tools/carshapes.py's glide_*: a triangle a line, its part and nine numbers; or nine alone). Each part a thing of its own, a skin. False: not there.
inline bool FromTriangles(World& w, const char* file, const std::function<P(P)>& put, ground::What what = ground::kStatic, int material = 7) {
    for (const char* where : {"", "../", "../../", "../../../"}) {
        std::FILE* f = std::fopen((std::string(where) + file).c_str(), "rb");
        if (!f)
            continue;
        std::string text;
        char piece[4096];
        for (size_t n; (n = std::fread(piece, 1, sizeof(piece), f)) > 0;)
            text.append(piece, n);
        std::fclose(f);
        std::vector<std::pair<int, Mesh>> parts;
        const char* line = std::strchr(text.c_str(), '\n');
        while (line && *++line) {
            const char* end = std::strchr(line, '\n');
            float v[10];
            int n = 0;
            char* next = nullptr;
            for (const char* c = line; n < 10 && (!end || c < end); c = next) {
                v[n] = std::strtof(c, &next);
                if (next == c || (end && next > end))
                    break;
                ++n;
            }
            if (n >= 9) {
                const int part = n == 10 ? static_cast<int>(v[0]) : 0;
                const float* q = n == 10 ? v + 1 : v;
                auto it = std::find_if(parts.begin(), parts.end(), [&](const auto& x) { return x.first == part; });
                if (it == parts.end())
                    parts.push_back({part, {}}), it = parts.end() - 1;
                Tri(it->second, put(Of(q)), put(Of(q + 3)), put(Of(q + 6)));
            }
            line = end;
        }
        for (const auto& k : parts)
            w.things[static_cast<size_t>(w.Add(k.second, ("part " + std::to_string(k.first)).c_str(), what, material, false))].skin = true;
        return !parts.empty();
    }
    return false;
}

inline std::vector<std::string> Names() {
    return {"box", "box r1", "box r3", "box r8", "box turned", "box r3 turned", "crate", "crate askew", "crate corner first", "airdrop", "corner", "corner one mesh", "corner of three", "board 2", "board 3", "board 5", "partition 2", "partition 5",
            "post 3", "post 6", "post 15", "post 40", "post 3 square", "post 6 square", "post 15 square", "post 40 square", "garage pillar", "rail", "slit 2", "slit 5", "slit 9", "stairs", "rubble", "rubble 2", "rock", "rock 2",
            "ground", "ground crawled", "ground and a crate crawled past", "car", "car in one skin", "car parked", "car in the game", "door", "crate rocking", "crate gone", "pillar walked past"};
}

inline Place PlaceNamed(const std::string& name) {
    Place p;
    p.name = name, p.group = name.substr(0, name.find(' '));
    World& w = p.world;
    const auto is = [&](const char* n) { return name == n; };
    const P up{0, 1, 0}, to{0, 0, -1}, aside{1, 0, 0};
    if (name.rfind("box", 0) == 0) {
        const P h{0.35f, 0.24f, 0.43f};
        const float r = name.find("r1") != std::string::npos ? 0.01f : name.find("r3") != std::string::npos ? 0.03f : name.find("r8") != std::string::npos ? 0.08f : 0.0f;
        Mesh m = Box(h, r, r > 0.02f ? 2 : 1);
        const bool turned = name.find("turned") != std::string::npos;
        const auto turn = [&](P v) { return turned ? About(About(v, {0, 1, 0}, 31.0f), {1, 0, 0}, -17.0f) : v; };
        if (turned)
            m = Turned(Turned(m, {0, 1, 0}, 31.0f), {1, 0, 0}, -17.0f);
        w.Add(m, "box");
        const P u = turn(up), f = turn(to), s = turn(aside), mid = turn({0, h.y, -0.12f});
        OnFlat(p, {"top:", mid, u, s, 0.2f});
        OnFlat(p, {"front:", turn({0, 0, -h.z}), f, s, 0.2f}, !turned);
        OverEdge(p, {"top to front:", turn({0.05f, h.y, -h.z}), u, f, s, 0.4f, 0.4f});
        OverEdge(p, {"front to side:", turn({h.x, 0.0f, -h.z}), f, s, u, 0.4f, 0.4f}, !turned);
        if (!turned)
            OverEdge(p, {"front to underside:", turn({-0.05f, -h.y, -h.z}), f, u * -1.0f, s, 0.4f, 0.3f}, false);
    } else if (is("crate") || is("crate rocking") || is("crate gone")) {
        // The crate of 2026-12-23 19:16 (Rock and a Hard Place): 0.69 x 0.48 x 0.87 m on the ground, its front toward him; its top 0.42 m over the ground.
        w.floor = true;
        w.Add(FloorPlate(), "the ground", ground::kTerrain, 16657, false);
        const int k = w.Add(Moved(Box({0.43f, 0.24f, 0.345f}), {0, 0.18f, 0.345f}), "the crate", is("crate") ? ground::kStatic : ground::kMoving);
        const P f{0, -0.96f, 0.28f}, g{0.1f, 0.1f, 1.0f};
        if (is("crate")) {
            OnFlat(p, {"top:", {0, 0.42f, 0.2f}, up, aside, 0.2f}, false);
            OverEdge(p, {"top to front:", {0.05f, 0.42f, 0}, up, to, aside, 0.4f, 0.30f}, false);
            IntoCorner(p, {"its foot:", {0, 0, 0}, up, to, aside, 0.4f, 0.4f});
            // As it was in the game: down onto the lid and 25 cm through it, toward him and down before the front, then in through that, held, up again in it.
            const P s{0.0f, 0.72f, -0.32f};
            for (const float high : {0.05f, 0.12f, 0.20f, 0.02f}) {
                const std::vector<Key> k2 = {{{0, 0.65f, 0.12f}, f, g, 0.4f, 0.2f}, {{0, high, 0.12f}, f, g, 0.4f, 0.5f}, {{0, high, -0.32f}, f, g, 0.4f, 0.3f}, {{0, high, 0.12f}, f, g, 0.4f, 1.0f}, {{0, 0.65f, 0.12f}, f, g, 0.4f, 0.3f}};
                p.ways.push_back(Go(Say("onto the lid, over the edge, back in through the front ", high * 100.0f, " cm over the ground, up again"), k2, s));
            }
            const std::vector<Key> k3 = {{{0.1f, 0.22f, -0.20f}, {0, 0, 1}, {0, 1, 0.1f}, 0.4f, 0.0f}, {{0.1f, 0.22f, 0.40f}, {0, 0, 1}, {0, 1, 0.1f}, 0.4f, 1.2f}, {{0.1f, 0.22f, -0.20f}, {0, 0, 1}, {0, 1, 0.1f}, 0.4f, 0.0f}};
            p.ways.push_back(Go("straight into its front, 40 cm deep", k3, {0.05f, 0.62f, -0.18f}));
            for (const float beside : {0.03f, 0.07f, 0.12f}) {
                const float x = 0.43f - beside;
                const std::vector<Key> k4 = {{{x, 0.22f, -0.20f}, {0, 0, 1}, {0, 1, 0.1f}, 0.4f, 0.0f}, {{x, 0.22f, 0.35f}, {0, 0, 1}, {0, 1, 0.1f}, 0.4f, 1.2f}, {{x, 0.22f, -0.20f}, {0, 0, 1}, {0, 1, 0.1f}, 0.4f, 0.0f}};
                p.ways.push_back(Go(Say("straight into its front ", beside * 100.0f, " cm from its side's edge, 35 cm deep"), k4, {x - 0.05f, 0.60f, -0.20f}));
            }
        } else {
            const std::vector<Key> on = {{{0.05f, 0.55f, 0.15f}, f, g, 0.35f, 0.2f}, {{0.05f, 0.38f, 0.15f}, f, g, 0.35f, 2.0f}, {{-0.10f, 0.38f, 0.10f}, f, g, 0.35f, 0.4f}, {{0.05f, 0.55f, 0.15f}, f, g, 0.35f, 0.2f}};
            const std::vector<Key> at = {{{0.05f, 0.22f, -0.14f}, {0, 0, 1}, {0, 1, 0.1f}, 0.35f, 0.2f}, {{0.05f, 0.22f, 0.06f}, {0, 0, 1}, {0, 1, 0.1f}, 0.35f, 2.0f}, {{0.05f, 0.22f, -0.14f}, {0, 0, 1}, {0, 1, 0.1f}, 0.35f, 0.2f}};
            Way a = Go("a hand on its lid", on, {0.05f, 0.80f, -0.20f}), b = Go("a hand on its front, 6 cm deep", at, {0.05f, 0.62f, -0.40f});
            if (is("crate rocking")) {
                w.things[static_cast<size_t>(k)].move = [](float t, float* m) {  // (about the edge at its back, by up to 5 degrees, and off along x)
                    const float u = solid::Within((t - 1.2f) / 0.3f, 0.0f, 1.0f), a2 = 5.0f * kDeg * u * std::sin((t - 1.2f) * 5.0f) * std::sin((t - 1.2f) * 5.0f), c = std::cos(a2), s2 = std::sin(a2);
                    const float r[12] = {1, 0, 0, 0.12f * u * std::sin((t - 1.2f) * 1.6f), 0, c, -s2, 0.69f * s2, 0, s2, c, 0.69f - 0.69f * c};
                    std::memcpy(m, r, sizeof(r));
                };
                a.still.clear(), b.still.clear();
            } else {
                w.things[static_cast<size_t>(k)].gone = 1.9f;
                a.still.clear(), b.still.clear();
            }
            p.ways.push_back(a), p.ways.push_back(b);
        }
    } else if (is("crate askew")) {
        // The whole crate as it stood in the game on 2026-12-23, 19:41: 0.71 x 0.46 x 0.84 m, turned by 9 degrees; the hand straight at its front, 12 cm over the ground, near its left side.
        w.floor = true;
        w.Add(FloorPlate(), "the ground", ground::kTerrain, 16657, false);
        w.Add(Turned(Moved(Box({0.355f, 0.23f, 0.42f}), {0, 0.20f, 0.42f}), {0, 1, 0}, 9.2f), "the crate");
        const P f{0, -0.26f, 0.97f}, g{0, 0.97f, 0.26f};
        for (const float beside : {0.05f, 0.08f, 0.14f, 0.22f})
            for (const float speed : {0.35f, 1.0f}) {
                const float x = beside - 0.355f;
                const std::vector<Key> k = {{{x, 0.45f, -0.24f}, f, g, 0.5f, 0.0f}, {{x, 0.12f, -0.19f}, f, g, 0.5f, 0.1f}, {{x, 0.12f, 0.31f}, f, g, speed, 0.0f}, {{x, 0.12f, -0.19f}, f, g, speed, 0.4f}, {{x, 0.45f, -0.24f}, f, g, 0.5f, 0.0f}};
                p.ways.push_back(Go(Say("low into its front, 12 cm over the ground, ", beside * 100.0f, " cm from its left side") + Say(" at ", speed, " m/s"), k, {x - 0.02f, 0.72f, -0.36f}));
            }
    } else if (is("crate corner first")) {
        // The same one at 45 degrees, an upright edge toward him (2026-12-23, 22:50 and 23:04), and the hand's ways as they were in the game: over the lid to its corner and down the edge, over the left
        // side's edge, over the right one's; the palm rubbed along the ground straight at that upright edge and 37 cm on through it, up through the lid, back.
        w.floor = true;
        w.Add(FloorPlate(), "the ground", ground::kTerrain, 16657, false);
        w.Add(Turned(Moved(Box({0.325f, 0.23f, 0.405f}), {0.325f, 0.20f, 0.405f}), {0, 1, 0}, -45.0f), "the crate");
        const P f{0, -0.97f, 0.22f}, g{0.1f, 0.22f, 0.97f};
        const auto way = [&](const char* name, std::initializer_list<P> at) {
            for (const float speed : {0.35f, 1.0f}) {
                std::vector<Key> k;
                for (const P& x : at)
                    k.push_back({x, f, g, speed, 0.0f});
                k.insert(k.begin(), Key{*at.begin() + P{0, 0.16f, 0}, f, g, 0.5f, 0.1f}), k.push_back({(at.end() - 1)[0] + P{0, 0.16f, 0}, f, g, 0.5f, 0.1f});
                p.ways.push_back(Go(name + Say(" at ", speed, " m/s"), k, {-0.02f, 0.86f, -0.24f}));
            }
        };
        way("over the lid to its corner, down the edge", {{0, 0.42f, 0.22f}, {0, 0.42f, -0.07f}, {0, 0.19f, 0.05f}, {0, 0.42f, -0.07f}, {0, 0.42f, 0.22f}});
        way("over its left edge and down that side", {{-0.08f, 0.42f, 0.26f}, {-0.38f, 0.42f, 0.14f}, {-0.18f, 0.19f, 0.31f}, {-0.38f, 0.42f, 0.14f}, {-0.08f, 0.42f, 0.26f}});
        way("over its right edge and down that side", {{0.05f, 0.42f, 0.26f}, {0.36f, 0.42f, 0.12f}, {0.19f, 0.19f, 0.30f}, {0.36f, 0.42f, 0.12f}, {0.05f, 0.42f, 0.26f}});
        way("its foot: along the ground straight at the edge, 21 cm past it, up through the lid", {{0, 0.12f, -0.16f}, {0, -0.05f, -0.16f}, {0, -0.05f, 0.21f}, {0, 0.42f, 0.16f}, {0, -0.05f, -0.16f}});
        way("its foot: along the ground straight at the edge, 37 cm past it, and back", {{0, 0.12f, -0.16f}, {0, -0.05f, -0.16f}, {0, -0.05f, 0.37f}, {0, -0.05f, -0.16f}});
    } else if (is("airdrop")) {
        // Its three closed boxes (src/solidpropsdata.h, supplyairdrop_02_cluster's parts 7, 9 and 13) as they lie on its pallet, a hand's breadth from each other.
        w.floor = true;
        w.Add(FloorPlate(), "the ground", ground::kTerrain, 16657, false);
        const auto put = [&](P lo, P hi) { w.Add(Moved(Box((hi - lo) * 0.5f), (lo + hi) * 0.5f + P{0, -0.47f, 0.60f}), "a crate of it"); };
        put({-0.539f, 0.476f, 0.0f}, {0.581f, 1.083f, 0.338f});
        put({-0.615f, 0.473f, -0.60f}, {-0.037f, 0.811f, 0.0f});
        put({-0.015f, 0.473f, -0.55f}, {0.742f, 0.875f, 0.0f});
        OnFlat(p, {"the low one's top:", {-0.32f, 0.341f, 0.2f}, up, aside, 0.18f}, false);
        OverEdge(p, {"the low one's top to its front:", {-0.32f, 0.341f, 0.0f}, up, to, aside, 0.4f, 0.3f}, false);
        IntoCorner(p, {"the low one's top and the high one's side:", {-0.32f, 0.341f, 0.60f}, up, to, aside, 0.4f, 0.3f});
        P f, g;
        Lay(up, f, g);
        const std::vector<Key> across = {{{-0.20f, 0.45f, 0.2f}, f, g, 0.35f, 0.0f}, {{-0.20f, 0.30f, 0.2f}, f, g, 0.35f, 0.0f}, {{0.15f, 0.30f, 0.2f}, f, g, 0.35f, 0.3f}, {{-0.20f, 0.30f, 0.2f}, f, g, 0.35f, 0.0f}, {{-0.20f, 0.45f, 0.2f}, f, g, 0.35f, 0.0f}};
        p.ways.push_back(Go("across from the low one onto the higher one beside it, 4 cm deep", across, {-0.02f, 0.70f, -0.15f}));
        P f2, g2;
        Lay(to, f2, g2);
        const std::vector<Key> front = {{{-0.25f, 0.20f, -0.08f}, f2, g2, 0.35f, 0.0f}, {{-0.25f, 0.20f, 0.09f}, f2, g2, 0.35f, 0.0f}, {{0.20f, 0.20f, 0.09f}, f2, g2, 0.35f, 0.3f}, {{-0.25f, 0.20f, 0.09f}, f2, g2, 0.35f, 0.0f}, {{-0.25f, 0.20f, -0.08f}, f2, g2, 0.35f, 0.0f}};
        p.ways.push_back(Go("along their fronts over the gap between them, 5 to 9 cm deep", front, {-0.02f, 0.50f, -0.38f}));
    } else if (name.rfind("corner", 0) == 0) {
        w.floor = false;
        if (is("corner one mesh")) {
            w.Add(CornerJoined(), "a floor and a wall", ground::kStatic, 7, false);
        } else {
            w.Add(FloorPlate(), "a floor", ground::kStatic, 7, false);
            w.Add(Moved(Box({2.0f, 1.2f, 0.15f}), {0, 1.0f, 0.15f}), "a wall");  // (it goes on down through the floor, as walls do)
        }
        if (is("corner of three"))
            w.Add(Moved(Box({0.15f, 1.2f, 1.5f}), {0.15f, 1.0f, -1.0f}), "another wall");
        const P at = is("corner of three") ? P{-0.05f, 0, 0} : P{0, 0, 0};
        IntoCorner(p, {"floor and wall:", at, up, to, aside, 1.0f, 1.0f});
        PressedInCorner(p, {"floor and wall:", is("corner of three") ? P{-0.25f, 0, 0} : at, up, to, aside, 1.0f, 1.0f});
        if (is("corner of three")) {
            IntoCorner(p, {"wall and wall:", {0, 0.35f, 0}, to, {-1, 0, 0}, up, 1.0f, 1.0f});
            PressedInCorner(p, {"wall and wall:", {0, 0.35f, 0}, to, {-1, 0, 0}, up, 1.0f, 1.0f});
            P f, g;
            Lay(up, f, g);
            for (const float deep : {0.0f, 0.05f}) {
                const std::vector<Key> k = {{{-0.28f, 0.12f, -0.28f}, f, g, 0.35f, 0.0f}, {{0.02f + deep, -deep, 0.02f + deep}, f, g, 0.35f, 1.0f}, {{-0.28f, 0.12f, -0.28f}, f, g, 0.35f, 0.0f}};
                p.ways.push_back(Go(Say("into all three ", deep * 100.0f, " cm deep"), k, {-0.30f, 0.50f, -0.42f}));
            }
        } else {
            OnFlat(p, {"the wall's foot:", {0, 0.10f, 0}, to, aside, 0.24f}, false);
        }
    } else if (name.rfind("board", 0) == 0) {
        const float thick = static_cast<float>(name.back() - '0') * 0.01f;
        w.Add(Moved(Board(1.2f, 0.6f, thick), {0, 0, 0.3f}), "a board");
        OnFlat(p, {"top:", {0, 0, 0.2f}, up, aside, 0.24f});
        OnFlat(p, {"from below:", {0, -thick, 0.2f}, up * -1.0f, aside, 0.24f}, false);
        OverEdge(p, {"top over its front:", {0.05f, 0, 0}, up, to, aside, 0.4f, thick + 0.12f});
        P f, g, f2, g2, f3, g3;
        Lay(up, f, g), Lay(to, f2, g2), Lay(up * -1.0f, f3, g3);
        for (const float in : {0.0f, 0.02f, 0.05f})
            for (const float speed : {0.35f, 1.0f}) {
                // Over the top, round its front, on along its underside, and back.
                const float dy = (std::min)(in, thick * 0.4f);
                const std::vector<Key> k = {{{0, 0.10f, 0.14f}, f, g, speed, 0.0f}, {{0, -dy, 0.14f}, f, g, speed, 0.0f}, {{0, -dy, in}, f, g, speed, 0.0f}, {{0, -thick + dy, in}, f3, g3, speed, 0.0f}, {{0, -thick + dy, 0.14f}, f3, g3, speed, 0.3f},
                                            {{0, -thick + dy, in}, f3, g3, speed, 0.0f}, {{0, -dy, in}, f, g, speed, 0.0f}, {{0, -dy, 0.14f}, f, g, speed, 0.0f}, {{0, 0.10f, 0.14f}, f, g, speed, 0.0f}};
                p.ways.push_back(Go(Say("round its front to its underside and back, ", in * 100.0f, " cm inside") + Say(" at ", speed, " m/s"), k, {0.05f, 0.18f, -0.42f}));
            }
        {   // Straight through it from above, 12 cm under it, held; and from below.
            const std::vector<Key> k = {{{0, 0.12f, 0.12f}, f, g, 0.35f, 0.0f}, {{0, -thick - 0.12f, 0.12f}, f, g, 0.35f, 1.2f}, {{0, 0.12f, 0.12f}, f, g, 0.35f, 0.0f}};
            p.ways.push_back(Go("from above to 12 cm under it, 12 cm behind its front", k, {0.05f, 0.40f, -0.35f}));
            const std::vector<Key> k2 = {{{0, -thick - 0.14f, 0.15f}, f3, g3, 0.35f, 0.0f}, {{0, 0.10f, 0.15f}, f3, g3, 0.35f, 1.2f}, {{0, -thick - 0.14f, 0.15f}, f3, g3, 0.35f, 0.0f}};
            p.ways.push_back(Go("from below to 10 cm over it", k2, {0.05f, -0.20f, -0.40f}));
            const std::vector<Key> k3 = {{{0, -thick * 0.5f, -0.20f}, f2, g2, 0.4f, 0.0f}, {{0, -thick * 0.5f, 0.15f}, f2, g2, 0.4f, 1.0f}, {{0, -thick * 0.5f, -0.20f}, f2, g2, 0.4f, 0.0f}};
            p.ways.push_back(Go("straight at its front, 15 cm in", k3, {0.05f, 0.30f, -0.42f}));
        }
    } else if (name.rfind("partition", 0) == 0) {
        const float thick = static_cast<float>(name.back() - '0') * 0.01f, h = thick * 0.5f;
        w.Add(Moved(Box({h, 0.8f, 0.6f}), {0, 0.2f, 0.6f}), "a partition");  // (its end toward him, a side to his left and one to his right)
        const P left{-1, 0, 0};
        OnFlat(p, {"its left side:", {-h, 0.1f, 0.2f}, left, {0, 0, 1}, 0.18f}, false);
        OnFlat(p, {"its right side:", {h, 0.1f, 0.2f}, aside, {0, 0, 1}, 0.18f}, false);
        OverEdge(p, {"its left side over its end:", {-h, 0.1f, 0}, left, to, up, 0.4f, thick + 0.12f}, false);
        P f, g, f2, g2, f3, g3;
        Lay(left, f, g), Lay(aside, f2, g2), Lay(to, f3, g3);
        const std::vector<Key> end = {{{0, 0.1f, -0.20f}, f3, g3, 0.4f, 0.0f}, {{0, 0.1f, 0.20f}, f3, g3, 0.4f, 1.0f}, {{0, 0.1f, -0.20f}, f3, g3, 0.4f, 0.0f}};
        p.ways.push_back(Go("end-on, 20 cm in", end, {0.05f, 0.40f, -0.38f}));
        const std::vector<Key> through = {{{-0.14f, 0.1f, 0.15f}, f, g, 0.4f, 0.0f}, {{h + 0.10f, 0.1f, 0.15f}, f, g, 0.4f, 1.2f}, {{-0.14f, 0.1f, 0.15f}, f, g, 0.4f, 0.0f}};
        p.ways.push_back(Go("from its left side to 10 cm past the other", through, {-0.15f, 0.40f, -0.35f}));
        for (const float in : {0.02f, 0.06f}) {
            const std::vector<Key> k = {{{-0.12f, 0.1f, 0.16f}, f, g, 0.5f, 0.0f}, {{-h * 0.5f, 0.1f, 0.16f}, f, g, 0.5f, 0.0f}, {{-h * 0.5f, 0.1f, in}, f, g, 0.5f, 0.0f}, {{h * 0.5f, 0.1f, in}, f2, g2, 0.5f, 0.0f}, {{h * 0.5f, 0.1f, 0.16f}, f2, g2, 0.5f, 0.3f},
                                        {{h * 0.5f, 0.1f, in}, f2, g2, 0.5f, 0.0f}, {{-h * 0.5f, 0.1f, in}, f, g, 0.5f, 0.0f}, {{-h * 0.5f, 0.1f, 0.16f}, f, g, 0.5f, 0.0f}, {{-0.12f, 0.1f, 0.16f}, f, g, 0.5f, 0.0f}};
            p.ways.push_back(Go(Say("round its end from the left side to the right and back, ", in * 100.0f, " cm inside"), k, {0.02f, 0.42f, -0.38f}));
        }
    } else if (name.rfind("post", 0) == 0 || is("garage pillar") || is("rail") || is("pillar walked past")) {
        const bool square = name.find("square") != std::string::npos;
        const float wide = is("garage pillar") ? 1.18f : is("pillar walked past") ? 0.40f : is("rail") ? 0.05f : static_cast<float>(std::atoi(name.c_str() + 5)) * 0.01f;
        if (is("rail")) {
            // A round rail across him, 5 cm thick.
            w.Add(Turned(Post(0.025f, 10, -0.8f, 0.8f), {0, 0, 1}, 90.0f), "a rail");
            P f, g, f2, g2;
            Lay(up, f, g), Lay(to, f2, g2);
            const std::vector<Key> k = {{{0, 0.14f, 0}, f, g, 0.35f, 0.0f}, {{0, 0.01f, 0}, f, g, 0.35f, 1.0f}, {{0.15f, 0.01f, 0}, f, g, 0.35f, 0.0f}, {{-0.15f, 0.01f, 0}, f, g, 0.35f, 0.0f}, {{0, 0.14f, 0}, f, g, 0.35f, 0.0f}};
            p.ways.push_back(Go("onto it from above, along it, 1.5 cm deep", k, {0.05f, 0.42f, -0.30f}));
            const std::vector<Key> k2 = {{{0, 0.12f, 0.02f}, f, g, 0.35f, 0.0f}, {{0, -0.18f, 0.02f}, f, g, 0.35f, 1.0f}, {{0, 0.12f, 0.02f}, f, g, 0.35f, 0.0f}};
            p.ways.push_back(Go("down through it", k2, {0.05f, 0.42f, -0.30f}));
            const std::vector<Key> k3 = {{{0, 0.0f, -0.16f}, f2, g2, 0.35f, 0.0f}, {{0, 0.0f, 0.16f}, f2, g2, 0.35f, 1.0f}, {{0, 0.0f, -0.16f}, f2, g2, 0.35f, 0.0f}};
            p.ways.push_back(Go("straight at it", k3, {0.05f, 0.35f, -0.40f}));
        } else {
            const int sides = is("garage pillar") ? 6 : wide < 0.1f ? 10 : wide < 0.3f ? 12 : 16;
            w.Add(square ? SquarePost(wide, -1.0f, 1.0f, 8.0f) : Post(wide * 0.5f, sides, -1.0f, 1.0f, is("garage pillar") ? 0.0f : 5.0f), "a post");
            if (is("garage pillar")) {
                const float in = 0.512f;
                OnFlat(p, {"its front:", {0, 0, -in}, to, aside, 0.2f}, false);
                const float s = std::sin(60.0f * kDeg), c = std::cos(60.0f * kDeg);
                OverEdge(p, {"its corner of 120 degrees:", {0.2956f, 0, -in}, to, {s, 0, -c}, up, 0.4f, 0.4f});
            } else if (is("pillar walked past")) {
                // He walks past it with his hand 6 cm deep in its side, and past it on the other side of his real hand: that ends behind it, then beside it in the open.
                P f, g;
                Lay({-1, 0, 0}, f, g);
                for (const float deep : {0.03f, 0.08f, 0.14f}) {
                    const std::vector<Key> k = {{{-0.20f + deep, 0, -0.75f}, f, g, 0.35f, 0.5f}, {{-0.20f + deep, 0, -0.74f}, f, g, 0.35f, 0.9f}};
                    p.ways.push_back(Go(Say("past it at 1 m/s, the hand ", deep * 100.0f, " cm in its side"), k, {-0.45f, 0.35f, -0.95f}, {0, 0, 1.0f}));
                }
                Lay(to, f, g);
                const std::vector<Key> k = {{{0.0f, 0, -0.32f}, f, g, 0.5f, 0.0f}, {{0.0f, 0, 0.02f}, f, g, 0.5f, 0.4f}, {{0.0f, 0, 0.02f}, f, g, 0.5f, 1.2f}};
                p.ways.push_back(Go("20 cm in from before it as he walks on beside it, the hand in it, behind it, out", k, {-0.40f, 0.35f, -0.38f}, {0, 0, 0.45f}));
            } else {
                RoundPost(p, "", {}, wide * 0.5f, wide > 0.10f);
            }
        }
    } else if (name.rfind("slit", 0) == 0) {
        const float gap = static_cast<float>(name.back() - '0') * 0.01f;
        w.Add(Slit(gap), "two blocks");
        P f, g;
        Lay(to, f, g);
        const P s{0.05f, 0.30f, -0.42f};
        for (const float deep : {0.0f, 0.03f, 0.08f})
            for (const float speed : {0.35f, 1.0f}) {
                if (speed > 0.5f && deep != 0.03f)
                    continue;
                const std::vector<Key> k = {{{-0.20f, 0, -0.10f}, f, g, speed, 0.0f}, {{-0.20f, 0, deep}, f, g, speed, 0.0f}, {{0.20f, 0, deep}, f, g, speed, 0.0f}, {{-0.20f, 0, deep}, f, g, speed, 0.0f}, {{-0.20f, 0, -0.10f}, f, g, speed, 0.0f}};
                p.ways.push_back(Go(Say("across it ", deep * 100.0f, " cm deep") + Say(" at ", speed, " m/s"), k, s));
            }
        const std::vector<Key> in = {{{0, 0, -0.18f}, f, g, 0.4f, 0.0f}, {{0, 0, 0.18f}, f, g, 0.4f, 0.9f}, {{0, 0, -0.18f}, f, g, 0.4f, 0.0f}};
        p.ways.push_back(Go("the flat hand straight at it, 18 cm in", in, s));
        // Edge-on: its palm to the side, its fingers ahead (3 cm thick: into the wide one it goes).
        const P face{1, 0, 0}, point{0, 0.1f, 1};
        const std::vector<Key> blade = {{{-0.015f, 0, -0.26f}, face, point, 0.4f, 0.0f}, {{-0.015f, 0, 0.10f}, face, point, 0.4f, 0.8f}, {{-0.015f, 0.10f, 0.10f}, face, point, 0.4f, 0.0f}, {{-0.015f, 0, -0.26f}, face, point, 0.4f, 0.0f}};
        p.ways.push_back(Go("edge-on into it", blade, {0.03f, 0.28f, -0.50f}));
    } else if (is("stairs")) {
        w.floor = true;
        w.Add(FloorPlate(), "the ground", ground::kTerrain, 16657, false);
        w.Add(Stairs(6, 0.17f, 0.28f, 1.4f), "stairs");
        const P n = Unit({0, 0.28f, -0.17f});  // out of the line of their edges
        const P run = Unit({0, 0.17f, 0.28f});
        P f, g;
        Lay(up, f, g);
        for (const float deep : {-0.01f, 0.03f, 0.08f, 0.14f})
            for (const float speed : {0.35f, 1.0f}) {
                if (speed > 0.5f && deep != 0.03f)
                    continue;
                const P a = P{0, 0.17f, 0} - n * deep;
                const std::vector<Key> k = {{a + n * 0.14f, f, g, speed, 0.0f}, {a, f, g, speed, 0.0f}, {a + run * 0.62f, f, g, speed, 0.3f}, {a, f, g, speed, 0.0f}, {a + n * 0.14f, f, g, speed, 0.0f}};
                p.ways.push_back(Go(Say("up over their edges and down again, ", deep * 100.0f, " cm deep") + Say(" at ", speed, " m/s"), k, a + run * 0.31f + n * 0.40f + P{0.05f, 0.05f, -0.10f}));
            }
        OnFlat(p, {"the second step:", {0, 0.34f, 0.42f}, up, aside, 0.24f}, false);
        OverEdge(p, {"the second step's edge:", {0, 0.34f, 0.28f}, up, to, aside, 0.2f, 0.13f}, false);
        IntoCorner(p, {"the second step and the third's front:", {0, 0.34f, 0.56f}, up, to, aside, 0.26f, 0.15f});
    } else if (name.rfind("rubble", 0) == 0 || name.rfind("rock", 0) == 0) {
        w.floor = true;
        w.Add(FloorPlate(), "the ground", ground::kTerrain, 16657, false);
        const uint32_t seed = name.back() == '2' ? 77 : 5;
        if (name[1] == 'u') {
            Dice d(seed);
            for (int i = 0; i < 26; ++i) {
                const float big = d.Even(0.05f, 0.17f);
                Mesh m = Box({big, big * d.Even(0.35f, 0.9f), big * d.Even(0.5f, 1.0f)});
                m = Turned(Turned(m, {0, 1, 0}, d.Even(0.0f, 360.0f)), Unit({d.Even(-1, 1), 0.2f, d.Even(-1, 1)}), d.Even(5.0f, 50.0f));
                const float x = d.Even(-0.45f, 0.45f), z = d.Even(0.0f, 0.8f), high = 0.22f * std::exp(-(x * x + (z - 0.4f) * (z - 0.4f)) * 7.0f);
                w.Add(Moved(m, {x, high, z}), "a stone");
            }
        } else {
            w.Add(Moved(Rock({0.42f, 0.33f, 0.36f}, 0.16f, seed), {0, 0.12f, 0.36f}), "a rock");
        }
        P f, g, f2, g2;
        Lay(up, f, g), Lay(to, f2, g2);
        P top, out;
        w.At(0);
        const auto high = [&](float x, float z) { return Onto(w, {x, 2.0f, z}, {0, -1, 0}, top, out) ? top.y : 0.0f; };
        const P s{0.05f, 0.80f, -0.12f};
        for (const float deep : {0.0f, 0.03f, 0.07f})
            for (const float speed : {0.1f, 0.35f, 1.0f}) {
                if (speed != 0.35f && deep != 0.03f)
                    continue;
                // Over it as it is, evened as a hand does it (its heights' mean over some 10 cm), side to side and away from him.
                std::vector<Key> k;
                const auto go = [&](P a, P b, int n) {
                    for (int i = 0; i <= n; ++i) {
                        const P q = Mix(a, b, static_cast<float>(i) / static_cast<float>(n));
                        float sum = 0.0f;
                        for (int j = -1; j <= 1; ++j)
                            for (int l = -1; l <= 1; ++l)
                                sum += high(q.x + 0.05f * static_cast<float>(j), q.z + 0.05f * static_cast<float>(l)) / 9.0f;
                        k.push_back({{q.x, sum - deep, q.z}, f, g, speed, 0.0f});
                    }
                };
                go({-0.22f, 0, 0.30f}, {0.24f, 0, 0.30f}, 8), go({0.24f, 0, 0.30f}, {0.0f, 0, 0.14f}, 5), go({0.0f, 0, 0.14f}, {0.02f, 0, 0.42f}, 5), go({0.02f, 0, 0.42f}, {-0.22f, 0, 0.30f}, 5);
                k.insert(k.begin(), Key{k.front().palm + P{0, 0.14f, 0}, f, g, speed, 0.0f});
                k.push_back({k.back().palm + P{0, 0.14f, 0}, f, g, speed, 0.0f});
                p.ways.push_back(Go(Say("over it ", deep * 100.0f, " cm deep") + Say(" at ", speed, " m/s"), k, s));
            }
        for (const float x : {-0.15f, 0.0f, 0.12f}) {
            const float y = high(x, 0.30f);
            const std::vector<Key> down = {{{x, y + 0.14f, 0.30f}, f, g, 0.4f, 0.0f}, {{x, y - 0.18f, 0.30f}, f, g, 0.4f, 1.2f}, {{x, y + 0.14f, 0.30f}, f, g, 0.4f, 0.0f}};
            p.ways.push_back(Go(Say("down into it 18 cm at x ", x * 100.0f, " cm"), down, s));
        }
        const std::vector<Key> at = {{{0.02f, 0.16f, -0.26f}, f2, g2, 0.4f, 0.0f}, {{0.02f, 0.16f, 0.25f}, f2, g2, 0.4f, 1.0f}, {{0.02f, 0.16f, -0.26f}, f2, g2, 0.4f, 0.0f}};
        p.ways.push_back(Go("straight at it from before it", at, {0.05f, 0.55f, -0.28f}));
    } else if (name.rfind("ground", 0) == 0) {
        w.floor = true;
        w.Add(Ground(-1.2f, 1.2f, -1.2f, 6.0f, 0.12f, 0.012f, 0.05f, 9), "the ground", ground::kTerrain, 16657, false);
        const auto high = [&](float x, float z) { return GroundAt(x, z, 0.05f); };
        P f{0.05f, -0.9f, 0.3f}, g{0.2f, 0.25f, 1.0f};
        if (is("ground")) {
            // Lying down: his real hand far under it, rubbing it.
            const P s{0.10f, high(0, 0) + 0.22f, -0.36f};
            for (const float deep : {0.0f, 0.03f, 0.10f, 0.22f})
                for (const float speed : {0.35f, 1.0f, 2.0f}) {
                    if (speed > 0.5f && deep != 0.10f)
                        continue;
                    const float y = high(0, 0) - deep;
                    std::vector<Key> k = {{{0.0f, y + deep + 0.12f, 0.02f}, f, g, 0.5f, 0.0f}, {{0.0f, y, 0.02f}, f, g, 0.5f, 0.3f}};
                    for (int i = 0; i <= 24; ++i) {
                        const float a = static_cast<float>(i) * 30.0f * kDeg;
                        k.push_back({{0.13f * std::sin(a), y, 0.15f - 0.13f * std::cos(a)}, f, g, speed, 0.0f});
                    }
                    k.push_back({{0.0f, y, 0.02f}, f, g, speed, 1.0f}), k.push_back({{0.0f, y + deep + 0.12f, 0.02f}, f, g, 0.5f, 0.0f});
                    p.ways.push_back(Go(Say("rubbed in circles, the hand ", deep * 100.0f, " cm under it") + Say(" at ", speed, " m/s"), k, s));
                }
            OnFlat(p, {"flat:", {0, high(0, 0), 0.0f}, up, aside, 0.2f}, false);
        } else {
            if (is("ground and a crate crawled past"))
                w.Add(Moved(Turned(Box({0.35f, 0.24f, 0.43f}), {0, 1, 0}, 20.0f), {0.10f, 0.22f, 2.2f}), "a crate");
            for (const float speed : {0.5f, 1.0f})
                for (const float deep : {0.04f, 0.16f}) {
                    const float y = high(-0.15f, 0.0f) - deep;
                    const std::vector<Key> k = {{{-0.15f, y + deep + 0.10f, 0.0f}, f, g, 0.4f, 0.0f}, {{-0.15f, y, 0.0f}, f, g, 0.4f, 1.0f}, {{0.0f, y, 0.12f}, f, g, 0.4f, 1.0f}, {{-0.15f, y, 0.0f}, f, g, 0.4f, 0.6f}};
                    p.ways.push_back(Go(Say("the hand ", deep * 100.0f, " cm under it") + Say(" as he crawls at ", speed, " m/s"), k, {-0.05f, high(0, 0) + 0.24f, -0.36f}, {0, 0, speed}));
                }
        }
    } else if (is("car") || is("car in one skin") || is("car parked")) {
        // Rock and a Hard Place's car (tools/carshapes.py): its front to his right, its right... his side of it toward -z here. Its own x -0.66 is the bonnet's edge toward him.
        w.floor = true;
        w.Add(FloorPlate(4.0f), "the ground", ground::kTerrain, 16657, false);
        const char* file = is("car") ? "build/survey/cars/glide_04.txt" : is("car in one skin") ? "build/survey/cars/glide_04_whole.txt" : "build/survey/cars/glide_03.txt";
        // (Its front end toward +x: his right; its left side toward him.)
        p.there = FromTriangles(w, file, [](P c) { return P{c.z - 1.45f, c.y, c.x + 0.66f}; }, ground::kStatic, 12104);
        if (p.there) {
            // (c.z, c.y, c.x is a mirror: each face's own way round is put right again.)
            for (size_t i = static_cast<size_t>(w.things[0].count); i < w.rest.size(); ++i) {
                for (Face* q : {&w.rest[i], &w.now[i]}) {
                    for (int a = 0; a < 3; ++a)
                        std::swap(q->p[1][a], q->p[2][a]);
                    nearfaces::WayOut(*q);
                }
            }
            w.At(0);
            P top, out, f, g;
            const auto on = [&](float x, float z) { return Onto(w, {x, 1.3f, z}, {0, -1, 0}, top, out) ? top.y : 0.8f; };
            const P s{0.0f, 1.10f, -0.42f};
            Lay(up, f, g);
            // As it was in the game: palm down, 5 cm under the bonnet; along it 30 cm and back, over its edge, down its side 5 cm deep, and back.
            for (const float ahead : {0.0f, 0.22f, 0.36f})
                for (const float speed : {0.35f, 1.2f}) {
                    const float y = on(ahead, 0.17f) - 0.05f;
                    const P a{ahead, y, 0.17f}, b{ahead - 0.30f, on(ahead - 0.30f, 0.17f) - 0.05f, 0.17f}, c{ahead - 0.08f, y, 0.17f};
                    const std::vector<Key> k = {{a + P{0, 0.20f, 0}, f, g, speed, 0.0f}, {a, f, g, speed, 0.2f}, {b, f, g, speed, 0.0f}, {c, f, g, speed, 0.0f}, {{c.x, y, 0.0f}, f, g, speed, 0.0f}, {{c.x, y - 0.27f, 0.02f}, f, g, speed, 0.4f}, {{c.x, y, 0.0f}, f, g, speed, 0.0f},
                                                {c, f, g, speed, 0.0f}, {c + P{0, 0.20f, 0}, f, g, speed, 0.0f}};
                    p.ways.push_back(Go(Say("the bonnet 5 cm deep, over its edge, down the side, back, ", ahead * 100.0f, " cm further to the front") + Say(" at ", speed, " m/s"), k, s + P{ahead - 0.1f, 0, 0}));
                }
            const float y = on(-0.05f, 0.25f), slope = (on(0.10f, 0.25f) - on(-0.20f, 0.25f)) / 0.30f;
            OnFlat(p, {"the bonnet:", {-0.05f, y, 0.25f}, Unit({-slope, 1, 0}), Unit({1, slope, 0}), 0.2f});
            // Over the front end and down it; across the fender from the bonnet to the side, not as deep, and at the edge.
            for (const float deep : {0.0f, 0.02f, 0.05f}) {
                std::vector<Key> k;
                for (int i = 0; i <= 6; ++i)
                    k.push_back({{0.20f + 0.05f * static_cast<float>(i), on(0.20f + 0.05f * static_cast<float>(i > 5 ? 5 : i), 0.35f) - deep, 0.35f}, f, g, 0.35f, 0.0f});
                P last = k.back().palm;
                last.x = 0.60f - deep;
                k.back().palm.x = last.x;
                k.push_back({last + P{0, -0.22f, 0}, f, g, 0.35f, 0.4f});
                const size_t n = k.size();
                for (size_t i = n - 1; i-- > 0;)
                    k.push_back(k[i]), k.back().hold = 0.0f;
                k.insert(k.begin(), Key{k.front().palm + P{0, 0.12f, 0}, f, g, 0.35f, 0.0f}), k.push_back({k.back().palm + P{0, 0.12f, 0}, f, g, 0.35f, 0.0f});
                p.ways.push_back(Go(Say("over the bonnet's front end and down before it, ", deep * 100.0f, " cm deep"), k, {0.42f, 1.10f, -0.05f}));
                const float yy = on(-0.25f, 0.18f) - deep;
                const std::vector<Key> k2 = {{{-0.25f, yy + deep + 0.12f, 0.18f}, f, g, 0.35f, 0.0f}, {{-0.25f, yy, 0.18f}, f, g, 0.35f, 0.0f}, {{-0.25f, yy, -0.06f + deep}, f, g, 0.35f, 0.0f}, {{-0.25f, yy - 0.18f, -0.08f + deep}, f, g, 0.35f, 0.3f}, {{-0.25f, yy, -0.06f + deep}, f, g, 0.35f, 0.0f},
                                             {{-0.25f, yy, 0.18f}, f, g, 0.35f, 0.0f}, {{-0.25f, yy + deep + 0.12f, 0.18f}, f, g, 0.35f, 0.0f}};
                p.ways.push_back(Go(Say("over the fender, ", deep * 100.0f, " cm deep"), k2, {-0.20f, 1.10f, -0.42f}));
            }
            P f2, g2, sideAt, sideOut;
            Lay(to, f2, g2);
            for (const float deep : {0.02f, 0.08f})
                if (Onto(w, {-0.75f, 0.68f, -0.8f}, {0, 0, 1}, sideAt, sideOut)) {
                    const float z = sideAt.z + deep;
                    const std::vector<Key> k = {{{-0.75f, 0.68f, z - deep - 0.12f}, f2, g2, 0.35f, 0.0f}, {{-0.75f, 0.68f, z}, f2, g2, 0.35f, 0.0f}, {{-0.35f, 0.66f, z}, f2, g2, 0.35f, 0.0f}, {{-0.60f, 0.60f, z}, f2, g2, 0.35f, 0.8f}, {{-0.75f, 0.68f, z}, f2, g2, 0.35f, 0.0f}, {{-0.75f, 0.68f, z - deep - 0.12f}, f2, g2, 0.35f, 0.0f}};
                    p.ways.push_back(Go(Say("along its side, ", deep * 100.0f, " cm deep"), k, {-0.50f, 1.05f, z - 0.45f}));
                }
            const std::vector<Key> in = {{{0.0f, 0.62f, -0.30f}, f2, g2, 0.5f, 0.0f}, {{0.0f, 0.62f, 0.25f}, f2, g2, 0.5f, 1.0f}, {{0.0f, 0.62f, -0.30f}, f2, g2, 0.5f, 0.0f}};
            p.ways.push_back(Go("straight into its side over the wheel", in, {0.05f, 1.02f, -0.32f}));
        }
    } else if (is("car in the game")) {
        // The same model as it stands in Rock and a Hard Place, with the ground under it, read in the running game on 2026-12-23: a turn (no mirror) so that its bonnet's side edge is toward him. (Its faces end two metres off.)
        p.from = "its faces were read in the running game; python -I tools\\carshapes.py game <that reading> makes the file";
        p.there = FromTriangles(w, "build/survey/cars/game_car.txt", [](P c) { return P{c.z, c.y, -c.x}; }, ground::kStatic, 12104);
        if (p.there) {
            w.At(0);
            P top, out, f, g;
            const auto on = [&](float x, float z) { return Onto(w, {x, 1.2f, z}, {0, -1, 0}, top, out) ? top.y : 0.6f; };
            // Where the bonnet ends toward him: the last place its top is still there.
            const auto edge = [&](float x) {
                float z = 0.40f;
                while (z > -0.40f && on(x, z) > 0.35f)
                    z -= 0.01f;
                return z + 0.01f;
            };
            Lay(up, f, g);
            // As it was tried in the game: 5 cm under the bonnet, 30 cm along it and back, over the edge toward him, 27 cm down, and back; and nearer to its face.
            for (const float x : {-0.10f, 0.10f, 0.30f})
                for (const float speed : {0.35f, 1.2f})
                    for (const float deep : {0.02f, 0.05f}) {
                        const float z = edge(x) + 0.17f, y = on(x, z) - deep, side = edge(x) + deep;
                        const P a{x, y, z}, b{x - 0.30f, on(x - 0.30f, z) - deep, z};
                        const std::vector<Key> k = {{a + P{0, 0.18f, 0}, f, g, speed, 0.0f}, {a, f, g, speed, 0.2f}, {b, f, g, speed, 0.0f}, {a, f, g, speed, 0.0f}, {{x, y, side}, f, g, speed, 0.0f}, {{x, y - 0.27f, side}, f, g, speed, 0.4f},
                                                    {{x, y, side}, f, g, speed, 0.0f}, {a, f, g, speed, 0.0f}, {a + P{0, 0.18f, 0}, f, g, speed, 0.0f}};
                        p.ways.push_back(Go(Say("the bonnet ", deep * 100.0f, " cm deep and over its edge") + Say(" at ", x * 100.0f, " cm") + Say(", ", speed, " m/s"), k, {x - 0.10f, 0.95f, edge(x) - 0.40f}));
                        // (Straight out over the edge toward him, off it in the air, and back onto it.)
                        const std::vector<Key> o = {{a + P{0, 0.18f, 0}, f, g, speed, 0.0f}, {a, f, g, speed, 0.0f}, {{x, y, edge(x) - 0.15f}, f, g, speed, 0.3f}, {a, f, g, speed, 0.2f}, {a + P{0, 0.18f, 0}, f, g, speed, 0.0f}};
                        p.ways.push_back(Go(Say("out over its edge and back, ", deep * 100.0f, " cm deep") + Say(" at ", x * 100.0f, " cm") + Say(", ", speed, " m/s"), o, {x - 0.10f, 0.95f, edge(x) - 0.40f}));
                    }
        }
    } else if (is("door")) {
        // A door swinging toward him and away under his hand, its hinge to his left; and its edge.
        const int k = w.Add(Moved(Box({0.45f, 1.0f, 0.022f}), {0.45f, 0, 0}), "a door", ground::kMoving);
        w.things[static_cast<size_t>(k)].move = [](float t, float* m) {
            const float u = solid::Within((t - 1.0f) / 0.4f, 0.0f, 1.0f), a = 18.0f * kDeg * u * std::sin((t - 1.0f) * 2.0f), c = std::cos(a), s = std::sin(a);
            const float r[12] = {c, 0, s, 0, 0, 1, 0, 0, -s, 0, c, 0};
            std::memcpy(m, r, sizeof(r));
        };
        P f, g;
        Lay(to, f, g);
        for (const float x : {0.35f, 0.70f}) {
            const std::vector<Key> on = {{{x, 0.05f, -0.16f}, f, g, 0.35f, 0.1f}, {{x, 0.05f, 0.03f}, f, g, 0.35f, 3.2f}, {{x, 0.05f, -0.40f}, f, g, 0.5f, 0.2f}};
            p.ways.push_back(Go(Say("a hand on it as it swings, ", x * 100.0f, " cm from its hinge"), on, {x - 0.05f, 0.30f, -0.52f}));
            p.ways.back().still.clear();
        }
        const std::vector<Key> slides = {{{0.30f, 0.05f, -0.24f}, f, g, 0.35f, 0.0f}, {{0.30f, 0.05f, 0.06f}, f, g, 0.35f, 0.0f}, {{0.65f, 0.05f, 0.06f}, f, g, 0.35f, 0.3f}, {{0.30f, 0.05f, 0.06f}, f, g, 0.35f, 0.4f}, {{0.30f, 0.05f, -0.30f}, f, g, 0.35f, 0.2f}};
        p.ways.push_back(Go("slid along it as it swings", slides, {0.45f, 0.30f, -0.50f}));
    }
    // (No further from his shoulder than his arm: he leans in for what's further.)
    for (Way& way : p.ways) {
        P lo{9e9f, 9e9f, 9e9f}, hi{-9e9f, -9e9f, -9e9f};
        for (const Sample& q : way.at)
            for (int i = 0; i < 3; ++i)
                lo[i] = std::fmin(lo[i], q.palm[i] - q.body[i]), hi[i] = std::fmax(hi[i], q.palm[i] - q.body[i]);
        for (int turn = 0; turn < 60; ++turn) {
            float most = 0.0f;
            for (const Sample& q : way.at)
                most = std::fmax(most, Length(q.palm - q.body - way.shoulder));
            if (most <= 0.705f)
                break;
            way.shoulder = Mix(way.shoulder, Mix(lo, hi, 0.5f), 0.03f);
        }
    }
    return p;
}

}  // namespace glideworld
