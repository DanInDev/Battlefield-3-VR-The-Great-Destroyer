#pragma once
// Crates, barrels, boxes and rubble the game draws but its physics doesn't know (weapon.txt "solidprops 0/1 [log]", 1 without a line; docs/research/solid-props.md).
// Pure, header only: src/ground.cpp runs it on the game's thread (solidpropsrun.h), tools/solidpropstest.cpp in a made-up memory.
//
// No ray of the game's meets them: the parts a broken thing leaves lying (a debris cluster's: the game takes their physics away as they come to rest and draws them on), the
// members of a level's groups of meshes placed without a shape (heaps of rubble, posts, small boxes on the walls), a few things of their own. Of the twelve levels' things drawn
// without one, the kinds a hand should stop at have a simple shape here by their mesh's name (solidpropsdata.h: sizes, no places): a box, the faces of an open or a broken one,
// a barrel, or the heights of a heap. Where they are is read out of the running level as it goes:
//   - the client world's own lists of what's where (what the game's culling goes through: [world + 0x844] + 0x40180, 0x45CD0, 0x4B820, 0x51370): each a few cells of chunks of 64
//     balls (their middle and their size, 16 bytes) and 64 entries (12 bytes: the thing at +0); a thing's class by its own first function (mov eax, its class; ret);
//   - the debris manager's list of the clusters drawn (+0x5C): a cluster's parts (+0xD0: how many, how many gone, from +0x10 0x80 bytes each: +0x70 its place's number, +0x74 which
//     of the mesh's parts), the places in pages (+0xBC, a tree in order; 0x60 bytes each, a 4x4 matrix first), its thing (+0xD4 -> +0x98 the mesh).
// Only ever read, a few of them a picture; anything not as read is passed by. A thing that moves has no shape till it's seen to have lain still a quarter of a second (the broken
// things with a part that doesn't lie yet are looked at first); one gone loses it.
// Nothing of the soldier's own body, of a bullet or of the knife ever asks here (solidpropsrun.h).

#include <emmintrin.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "solidpropsdata.h"

namespace solidprops {

inline constexpr bool kOnByDefault = true;

// (std::fmin and std::fmax are calls here, and std::floor: these are asked hundreds of times a picture.)
inline float Less(float a, float b) { return a < b ? a : b; }
inline float More(float a, float b) { return a > b ? a : b; }
inline int Under(float v) {  // the whole number at or under it
    const int n = static_cast<int>(v);
    return n - (static_cast<float>(n) > v);
}

// ---------------------------------------------------------------- the word
struct Word {
    bool on = kOnByDefault, log = false;
};
inline bool Taken(const char* line, const char** rest = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "solidprops", 10) != 0 || (line[10] != 0 && line[10] != ' ' && line[10] != '\t' && line[10] != '\r' && line[10] != '\n'))
        return false;
    if (rest)
        *rest = line + 10;
    return true;
}
// Its lines blanked in the text, so no other reader sees them (text may be null: no file).
inline Word Take(char* text) {
    Word w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const char* rest = nullptr;
        if (Taken(line, &rest)) {
            w.on = true, w.log = false;  // (the word alone: on)
            for (; *rest && *rest != '\n'; ++rest) {
                if (*rest == '0' || *rest == '1')
                    w.on = *rest == '1';
                if (std::strncmp(rest, "log", 3) == 0)
                    w.log = true;
            }
            for (char* c = line; *c && *c != '\n' && *c != '\r'; ++c)
                *c = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

// ---------------------------------------------------------------- the shapes, each in its own space (metres)
enum Kind : uint8_t { kNone, kBox, kPanels, kBarrel, kHeights };

struct Met {
    float along = 2.0f;   // of from -> to; over 1: nothing met
    float normal[3] = {}; // out of it, toward where the ray came from; not unit in the world yet
};

struct Box3 {
    float lo[3], hi[3];
};
inline Box3 BoxOf(const data::Part& p) {
    Box3 b;
    for (int i = 0; i < 3; ++i)
        b.lo[i] = p.box[i] * 0.001f, b.hi[i] = p.box[3 + i] * 0.001f;
    return b;
}

// Where the ray is in the box: in and out (of 0 to 1), and by which face it came in (0-5; -1: it began inside). False: never in it.
inline bool Clip(const Box3& b, const float* from, const float* way, float& in, float& out, int& face) {
    in = 0.0f, out = 1.0f, face = -1;
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(way[i]) < 1e-9f) {
            if (from[i] < b.lo[i] || from[i] > b.hi[i])
                return false;
            continue;
        }
        float a = (b.lo[i] - from[i]) / way[i], c = (b.hi[i] - from[i]) / way[i];
        int side = 2 * i;
        if (a > c)
            std::swap(a, c), side = 2 * i + 1;
        if (a > in)
            in = a, face = side;
        out = Less(out, c);
        if (in > out)
            return false;
    }
    return true;
}

inline void Face(int side, float* normal) {
    normal[0] = normal[1] = normal[2] = 0.0f;
    normal[side >> 1] = side & 1 ? 1.0f : -1.0f;
}

// A closed box: from outside alone (a ray that began in it goes out unhindered, as the game's own shapes have it).
inline void MeetBox(const Box3& b, const float* from, const float* way, Met& m) {
    float in, out;
    int face;
    if (Clip(b, from, way, in, out, face) && face >= 0 && in < m.along)
        m.along = in, Face(face, m.normal);
}

// The faces there are of an open or a broken one: each a thin plate that stops from either side, several a side where it's dented, bent or open (24 a part, 60 at most).
inline void MeetPanels(const data::Part& p, const Box3& b, const float* from, const float* way, Met& m) {
    float per[3], in = 0.0f, most = Less(m.along, 1.0f);
    for (int i = 0; i < 3; ++i) {  // (past the box round them, most of the rays near one: nothing met)
        per[i] = std::fabs(way[i]) < 1e-9f ? 0.0f : 1.0f / way[i];
        const float l = b.lo[i] - 1e-4f - from[i], h = b.hi[i] + 1e-4f - from[i];
        if (per[i] == 0.0f ? l > 0.0f || h < 0.0f : (in = More(in, Less(l * per[i], h * per[i])), most = Less(most, More(l * per[i], h * per[i])), in > most))
            return;
    }
    for (int n = 0; n < p.how; ++n) {
        const uint32_t v = data::kPanels[p.from + n];
        const int side = v & 7, i = side >> 1, a = i == 0 ? 1 : 0, c = i == 2 ? 1 : 2;
        const float inset = static_cast<float>((v >> 3) & 0x1FFF) * 0.001f, at = side & 1 ? b.hi[i] - inset : b.lo[i] + inset, t = (at - from[i]) * per[i];
        if (!(t >= 0.0f && t <= most) || t >= m.along || per[i] == 0.0f)
            continue;
        const float pa = (from[a] + way[a] * t - b.lo[a]) * 14.0f / More(b.hi[a] - b.lo[a], 1e-4f),
                    pc = (from[c] + way[c] * t - b.lo[c]) * 14.0f / More(b.hi[c] - b.lo[c], 1e-4f);
        if (pa < static_cast<float>((v >> 16) & 15) || pa > static_cast<float>((v >> 20) & 15) || pc < static_cast<float>((v >> 24) & 15) || pc > static_cast<float>(v >> 28))
            continue;
        m.along = most = t, Face(2 * i + (way[i] < 0.0f ? 1 : 0), m.normal);
    }
}

// A barrel: round about its axis (how & 3), its ends closed (4, 8) or open. A closed one from outside alone; an open one's inside stops too.
inline void MeetBarrel(const data::Part& p, const Box3& b, const float* from, const float* way, Met& m) {
    const int k = p.how & 3, u = k == 0 ? 1 : 0, v = k == 2 ? 1 : 2;
    const float mu = (b.lo[u] + b.hi[u]) * 0.5f, mv = (b.lo[v] + b.hi[v]) * 0.5f, ru = More((b.hi[u] - b.lo[u]) * 0.5f, 1e-3f), rv = More((b.hi[v] - b.lo[v]) * 0.5f, 1e-3f);
    const float fu = (from[u] - mu) / ru, fv = (from[v] - mv) / rv, wu = way[u] / ru, wv = way[v] / rv;
    const bool closed = (p.how & 12) == 12, inside = fu * fu + fv * fv < 1.0f && from[k] > b.lo[k] && from[k] < b.hi[k];
    if (closed && inside)
        return;
    const float A = wu * wu + wv * wv, B = fu * wu + fv * wv, C = fu * fu + fv * fv - 1.0f, D = B * B - A * C;
    if (A > 1e-12f && D > 0.0f) {
        const float r = std::sqrt(D);
        for (const float t : {(-B - r) / A, (-B + r) / A}) {
            const float at = from[k] + way[k] * t;
            if (!(t >= 0.0f) || t > 1.0f || t >= m.along || at < b.lo[k] || at > b.hi[k])
                continue;
            float n[3] = {};
            n[u] = (fu + wu * t) / ru, n[v] = (fv + wv * t) / rv;
            const float against = n[u] * way[u] + n[v] * way[v];
            for (float& x : n)
                x = against > 0.0f ? -x : x;
            m.along = t, std::copy(n, n + 3, m.normal);
            break;
        }
    }
    for (int e = 0; e < 2; ++e) {
        if (!(p.how & (4 << e)) || std::fabs(way[k]) < 1e-9f)
            continue;
        const float t = ((e ? b.hi[k] : b.lo[k]) - from[k]) / way[k];
        if (!(t >= 0.0f) || t > 1.0f || t >= m.along)
            continue;
        const float pu = fu + wu * t, pv = fv + wv * t;
        if (pu * pu + pv * pv <= 1.0f)
            m.along = t, Face(2 * k + (way[k] < 0.0f ? 1 : 0), m.normal);
    }
}

// A heap's height over a place of its floor (its own space). False: nothing of it there.
inline bool HeightAt(const data::Part& p, const Box3& b, float x, float z, float& y) {
    const data::Grid& g = data::kGrids[p.from];
    const float fx = (x - b.lo[0]) / (b.hi[0] - b.lo[0]) * g.nx - 0.5f, fz = (z - b.lo[2]) / (b.hi[2] - b.lo[2]) * g.nz - 0.5f;
    const int nx = Under(fx + 0.5f), nz = Under(fz + 0.5f);
    if (nx < 0 || nz < 0 || nx >= g.nx || nz >= g.nz)
        return false;
    const uint8_t own = data::kCells[g.cell + nz * g.nx + nx];
    if (own == 255)
        return false;
    const auto at = [&](int ix, int iz) {  // (a place beside it where there's nothing: as high as its own)
        const uint8_t c = ix < 0 || iz < 0 || ix >= g.nx || iz >= g.nz ? uint8_t{255} : data::kCells[g.cell + iz * g.nx + ix];
        return static_cast<float>(c == 255 ? own : c);
    };
    const int ix = Under(fx), iz = Under(fz);
    const float ax = fx - static_cast<float>(ix), az = fz - static_cast<float>(iz);
    const float v = (at(ix, iz) * (1.0f - ax) + at(ix + 1, iz) * ax) * (1.0f - az) + (at(ix, iz + 1) * (1.0f - ax) + at(ix + 1, iz + 1) * ax) * az;
    y = b.lo[1] + v / 254.0f * (b.hi[1] - b.lo[1]);
    return true;
}

// A heap: from above and from its sides; a ray that began under its top goes out of it unhindered. Gone along in the grid's own numbers (its cells, its 254 heights).
inline void MeetHeights(const data::Part& p, const Box3& b, const float* from, const float* way, Met& m) {
    float in, out;
    int face;
    if (!Clip(b, from, way, in, out, face) || in >= m.along)
        return;
    const data::Grid& g = data::kGrids[p.from];
    const uint8_t* const cells = data::kCells + g.cell;
    const float kx = static_cast<float>(g.nx) / (b.hi[0] - b.lo[0]), kz = static_cast<float>(g.nz) / (b.hi[2] - b.lo[2]), ky = 254.0f / (b.hi[1] - b.lo[1]);
    const float x0 = (from[0] - b.lo[0]) * kx, z0 = (from[2] - b.lo[2]) * kz, y0 = (from[1] - b.lo[1] + 1e-4f) * ky, dx = way[0] * kx, dz = way[2] * kz, dy = way[1] * ky;
    // Over all of what's under it: nothing met (most of the rays round one).
    const float xa = x0 + dx * in, xe = x0 + dx * out, za = z0 + dz * in, ze = z0 + dz * out, least = y0 + Less(dy * in, dy * out);
    const int ix0 = std::max(0, Under(Less(xa, xe) - 0.5f)), ix1 = std::min(g.nx - 1, Under(More(xa, xe) + 0.5f)), iz0 = std::max(0, Under(Less(za, ze) - 0.5f)), iz1 = std::min(g.nz - 1, Under(More(za, ze) + 0.5f));
    int highest = -1;
    for (int z = iz0; z <= iz1; ++z)
        for (int x = ix0; x <= ix1; ++x)
            if (const int c = cells[z * g.nx + x]; c != 255 && c > highest)
                highest = c;
    if (least >= static_cast<float>(highest))
        return;
    const float cell = Less((b.hi[0] - b.lo[0]) / g.nx, (b.hi[2] - b.lo[2]) / g.nz);
    const float across = std::sqrt(way[0] * way[0] + way[2] * way[2]) * (out - in);
    const int steps = std::min(200, 1 + static_cast<int>(across / cell));
    const auto under = [&](float t, bool& there) {  // (HeightAt's own, without its divisions)
        const float fx = x0 + dx * t - 0.5f, fz = z0 + dz * t - 0.5f;
        const int nx = Under(fx + 0.5f), nz = Under(fz + 0.5f);
        there = false;
        if (nx < 0 || nz < 0 || nx >= g.nx || nz >= g.nz)
            return false;
        const uint8_t own = cells[nz * g.nx + nx];
        if (own == 255)
            return false;
        there = true;
        const auto at = [&](int ix, int iz) {
            const uint8_t c = ix < 0 || iz < 0 || ix >= g.nx || iz >= g.nz ? uint8_t{255} : cells[iz * g.nx + ix];
            return static_cast<float>(c == 255 ? own : c);
        };
        const int ix = Under(fx), iz = Under(fz);
        const float ax = fx - static_cast<float>(ix), az = fz - static_cast<float>(iz);
        return y0 + dy * t < (at(ix, iz) * (1.0f - ax) + at(ix + 1, iz) * ax) * (1.0f - az) + (at(ix, iz + 1) * (1.0f - ax) + at(ix + 1, iz + 1) * ax) * az;
    };
    bool there = false, was = false;
    bool above = !under(in, there) || (face >= 0 && face != 2);  // (in by its floor: from under it; by a side or from over it: from outside)
    was = there && face < 0;
    float last = in;
    for (int i = face >= 0 ? 0 : 1; i <= steps; ++i) {
        const float t = in + (out - in) * static_cast<float>(i) / static_cast<float>(steps);
        const bool now = under(t, there);
        if (now && above) {
            float a = last, c = t;
            for (int n = 0; n < 10 && c - a > 1e-6f; ++n) {
                const float mid = (a + c) * 0.5f;
                bool on = false;
                (under(mid, on) ? c : a) = mid;
            }
            if (c >= m.along)
                return;
            // Its slope there; at an edge, where there's nothing before it, the way the ray came.
            const float x = from[0] + way[0] * c, z = from[2] + way[2] * c, d = cell * 0.5f;
            float y = 0.0f, xa = 0.0f, xc = 0.0f, za = 0.0f, zc = 0.0f;
            HeightAt(p, b, x, z, y);
            const bool l = HeightAt(p, b, x - d, z, xa), r = HeightAt(p, b, x + d, z, xc), f = HeightAt(p, b, x, z - d, za), k = HeightAt(p, b, x, z + d, zc);
            const float gx = l && r ? (xc - xa) / (2.0f * d) : r ? (xc - y) / d : l ? (y - xa) / d : 0.0f, gz = f && k ? (zc - za) / (2.0f * d) : k ? (zc - y) / d : f ? (y - za) / d : 0.0f;
            const float n = 1.0f / std::sqrt(gx * gx + gz * gz + 1.0f);
            float normal[3] = {-gx * n, n, -gz * n};
            const float py = from[1] + way[1] * c;
            const bool side = !was || y - py > 0.03f;
            if (side || normal[0] * way[0] + normal[1] * way[1] + normal[2] * way[2] >= 0.0f) {
                const float h = std::sqrt(way[0] * way[0] + way[2] * way[2]);
                if (h > 1e-6f && side)
                    normal[0] = -way[0] / h, normal[1] = 0.0f, normal[2] = -way[2] / h;
                else
                    normal[0] = 0.0f, normal[1] = 1.0f, normal[2] = 0.0f;
            }
            m.along = c, std::copy(normal, normal + 3, m.normal);
            return;
        }
        above = !now, was = there, last = t;
    }
}

inline void Meet(const data::Part& p, const Box3& b, const float* from, const float* way, Met& m) {
    switch (p.kind) {
        case kBox: MeetBox(b, from, way, m); break;
        case kPanels: MeetPanels(p, b, from, way, m); break;
        case kBarrel: MeetBarrel(p, b, from, way, m); break;
        case kHeights: MeetHeights(p, b, from, way, m); break;
        default: break;
    }
}
inline void Meet(const data::Part& p, const float* from, const float* way, Met& m) { Meet(p, BoxOf(p), from, way, m); }

// ---------------------------------------------------------------- a thing placed
// A place as the game has it: rows of a turn (its size in them), then where. Row vectors: world = own * rows + place.
struct Place {
    float m[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
};
inline Place Then(const Place& a, const Place& b) {  // a's own space into b's, b's into the world
    Place o;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 3; ++c)
            o.m[3 * r + c] = a.m[3 * r] * b.m[c] + a.m[3 * r + 1] * b.m[3 + c] + a.m[3 * r + 2] * b.m[6 + c] + (r == 3 ? b.m[9 + c] : 0.0f);
    return o;
}
// Whether it's a place at all: finite, its rows square to each other, sizes from 0.05 to 20.
inline bool Sound(const Place& p) {
    float len[3];
    for (int r = 0; r < 3; ++r) {
        const float* v = p.m + 3 * r;
        len[r] = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
        if (!(len[r] > 0.0025f && len[r] < 400.0f))
            return false;
    }
    for (int r = 0; r < 3; ++r) {
        const float *a = p.m + 3 * r, *b = p.m + 3 * ((r + 1) % 3), d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        if (!(d * d < 0.0025f * len[r] * len[(r + 1) % 3]))
            return false;
    }
    return std::fabs(p.m[9]) < 50000.0f && std::fabs(p.m[10]) < 50000.0f && std::fabs(p.m[11]) < 50000.0f;
}
inline float Moved(const Place& a, const Place& b) {  // how far a point a metre off its middle went, at the most about
    float d = 0.0f, t = 0.0f;
    for (int i = 0; i < 9; ++i)
        d = More(d, std::fabs(a.m[i] - b.m[i]));
    for (int i = 9; i < 12; ++i)
        t = More(t, std::fabs(a.m[i] - b.m[i]));
    return d + t;
}

struct Thing {
    uint32_t of = 0;         // the thing in the game's memory (a cluster's: the cluster), 0 none
    uint16_t sub = 0;        // ... which of its parts' places
    int16_t mesh = -1;       // data::kMeshes
    uint16_t part = 0;       // data::kParts
    uint8_t how = 0;         // which kind of thing of the game's it is (Class)
    uint8_t pass = 0;        // the last time through the lists it was there
    uint32_t vt = 0, asset = 0, holder = 0;  // its class, its mesh and what holds that, as they were
    Place place, back;       // into the world, and back
    Box3 own = {};           // its box in its own space
    float lo[3] = {}, hi[3] = {};  // round it in the world
    unsigned long long stillAt = 0;  // it was last seen to have moved, or to be new; 0: it lay there before it was found
    unsigned long long seenAt = 0;   // ... and last looked at
};

// Its place taken: the way back and the box round it. False: it can't be turned back.
inline bool Put(Thing& t, const Place& at) {
    const data::Part& p = data::kParts[t.part];
    Place own;
    if (p.turn >= 0)
        std::copy(data::kTurns[p.turn], data::kTurns[p.turn] + 12, own.m);
    t.place = p.turn >= 0 ? Then(own, at) : at;
    const float* m = t.place.m;
    const float c0 = m[4] * m[8] - m[5] * m[7], c1 = m[5] * m[6] - m[3] * m[8], c2 = m[3] * m[7] - m[4] * m[6], det = m[0] * c0 + m[1] * c1 + m[2] * c2;
    if (!(std::fabs(det) > 1e-6f))
        return false;
    const float k = 1.0f / det;
    float* b = t.back.m;
    b[0] = c0 * k, b[1] = (m[2] * m[7] - m[1] * m[8]) * k, b[2] = (m[1] * m[5] - m[2] * m[4]) * k;
    b[3] = c1 * k, b[4] = (m[0] * m[8] - m[2] * m[6]) * k, b[5] = (m[2] * m[3] - m[0] * m[5]) * k;
    b[6] = c2 * k, b[7] = (m[1] * m[6] - m[0] * m[7]) * k, b[8] = (m[0] * m[4] - m[1] * m[3]) * k;
    for (int c = 0; c < 3; ++c)
        b[9 + c] = -(m[9] * b[c] + m[10] * b[3 + c] + m[11] * b[6 + c]);
    const Box3 box = t.own = BoxOf(p);
    for (int c = 0; c < 3; ++c) {
        t.lo[c] = t.hi[c] = m[9 + c];
        for (int r = 0; r < 3; ++r) {
            const float a = box.lo[r] * m[3 * r + c], e = box.hi[r] * m[3 * r + c];
            t.lo[c] += Less(a, e), t.hi[c] += More(a, e);
        }
        t.lo[c] -= 0.001f, t.hi[c] += 0.001f;
    }
    return true;
}

// from -> to (the world) at it: nearer than what m has already, m is it (the normal unit, in the world).
inline bool MeetThing(const Thing& t, const float* from, const float* to, Met& m) {
    float a[3], w[3];
    const float d[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
    const float* b = t.back.m;
    for (int c = 0; c < 3; ++c) {
        a[c] = from[0] * b[c] + from[1] * b[3 + c] + from[2] * b[6 + c] + b[9 + c];
        w[c] = d[0] * b[c] + d[1] * b[3 + c] + d[2] * b[6 + c];
    }
    Met n;
    n.along = m.along;
    Meet(data::kParts[t.part], t.own, a, w, n);
    if (!(n.along < m.along))
        return false;
    float o[3];  // (a normal goes out by the way back, turned over)
    for (int c = 0; c < 3; ++c)
        o[c] = b[3 * c] * n.normal[0] + b[3 * c + 1] * n.normal[1] + b[3 * c + 2] * n.normal[2];
    const float len = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
    if (!(len > 1e-9f))
        return false;
    m.along = n.along;
    for (int c = 0; c < 3; ++c)
        m.normal[c] = o[c] / len;
    return true;
}
inline bool Beside(const Thing& t, const float* lo, const float* hi) {
    return t.lo[0] <= hi[0] && t.hi[0] >= lo[0] && t.lo[1] <= hi[1] && t.hi[1] >= lo[1] && t.lo[2] <= hi[2] && t.hi[2] >= lo[2];
}

// Whether a place of the world is in it, so far in from its sides (metres; less than 0: no further out than that). An open or a broken crate counts as its whole box; a heap up to its top.
inline bool Holds(const Thing& t, const float* x, float in) {
    const float *b = t.back.m, *m = t.place.m;
    float a[3], by[3];
    for (int c = 0; c < 3; ++c) {
        const float size = std::sqrt(m[3 * c] * m[3 * c] + m[3 * c + 1] * m[3 * c + 1] + m[3 * c + 2] * m[3 * c + 2]);
        a[c] = x[0] * b[c] + x[1] * b[3 + c] + x[2] * b[6 + c] + b[9 + c];
        by[c] = in / More(size, 1e-3f);
        if (!(a[c] > t.own.lo[c] + by[c] && a[c] < t.own.hi[c] - by[c]))
            return false;
    }
    if (data::kParts[t.part].kind != kHeights)
        return true;
    float top = 0.0f;
    return HeightAt(data::kParts[t.part], t.own, a[0], a[2], top) && a[1] < top - by[1];
}

// The same of boxes kept for it, four numbers at once: asked of every one beside him for every ray.
struct Box4 {
    float lo[4] = {}, hi[4] = {};
};
inline bool Beside(const Box4& t, __m128 lo, __m128 hi) {
    return _mm_movemask_ps(_mm_and_ps(_mm_cmple_ps(_mm_loadu_ps(t.lo), hi), _mm_cmpge_ps(_mm_loadu_ps(t.hi), lo))) == 15;
}

// ---------------------------------------------------------------- the names
inline uint32_t Hash(const char* name) {  // FNV-1a 32, small letters
    uint32_t h = 0x811C9DC5u;
    for (; *name; ++name)
        h = (h ^ static_cast<uint8_t>(*name >= 'A' && *name <= 'Z' ? *name + 32 : *name)) * 0x01000193u;
    return h;
}
inline int MeshOf(uint32_t hash) {
    const auto* end = std::end(data::kMeshes);
    const auto* at = std::lower_bound(std::begin(data::kMeshes), end, hash, [](const data::Mesh& m, uint32_t h) { return m.name < h; });
    return at != end && at->name == hash ? static_cast<int>(at - std::begin(data::kMeshes)) : -1;
}
inline bool SameBox(const data::Mesh& m, const float* lo, const float* hi) {
    for (int i = 0; i < 3; ++i)
        if (!(std::fabs(lo[i] - m.box[i] * 0.01f) < 0.03f && std::fabs(hi[i] - m.box[3 + i] * 0.01f) < 0.03f))
            return false;
    return true;
}

// ---------------------------------------------------------------- where they are
enum Class : uint8_t { kOther, kComposite, kRigid, kProxy, kModel, kCluster };

struct Told {
    int things = 0, clusters = 0;       // near him now, and of how many heaps of parts
    uint32_t passes = 0, found = 0, left = 0;  // times through the lists; things found since the level began; ones there was no room for
    uint32_t met = 0, another = 0;      // rays stopped; meshes whose box wasn't the one measured (left without a shape)
    int anotherMesh = -1;
    int lastMesh = -1, lastPart = 0;    // what stopped the last ray, where, whose
    float lastAt[3] = {};
    bool lastLoose = false;
    int balls = 0;                      // of the last time through: what the lists hold
    const char* odd = nullptr;          // what isn't as read
    int strangers = 0;                  // with Watch: drawn right by him and none of the meshes measured: the ends of their names
    char stranger[8][40] = {};
};

// Read: bool(uint32_t at, void* out, size_t size), false where there's nothing to read (camera::SafeRead).
template <class Read>
class Finder {
public:
    static constexpr int kMost = 512, kClustersMost = 2048, kNearClusters = 128;
    static constexpr float kNear = 10.0f;    // things whose nearest is this near him have a shape (m)
    static constexpr float kStill = 0.004f;  // moved less than this between two looks: it lies
    static constexpr unsigned long long kStillMs = 250;
    static constexpr unsigned long long kNoneMs = 2000;  // a broken thing none of whose parts has a shape here (glass, seats): asked again no sooner
    static constexpr int kChunks = 8, kLook = 12, kClusters = 24;  // every other picture, the first and the rest in turn: chunks of the lists gone through, things looked at again, clusters asked where they are
    static constexpr unsigned long long kGapMs = 1500;  // not asked for longer than this (a scene, a menu): begun again

    explicit Finder(Read read) : read_(read) {}

    void Forget() {
        n_ = beside_ = besideNext_ = 0, lastParts_ = 0, turn_ = false, lists_ = 0, list_ = cell_ = chunk_ = 0, look_ = 0, balls_ = 0, closeN_ = 0, cluster_ = clusters_ = 0, manager_ = 0, pages_ = 0;
        for (Asset& a : assets_)
            a = Asset{};
        for (Type& t : types_)
            t = Type{};
        const uint32_t met = told_.met;
        told_ = Told{};
        told_.met = met;
    }

    // Once a picture, on the game's thread right after its lists are up to date. lists: [world + 0x844]; manager: the debris manager (0: none); centre: him.
    void Step(uint32_t lists, uint32_t manager, const float* centre, unsigned long long now) {
        if (lists != lists_ || (now_ > 1 && now - now_ > kGapMs)) {
            Forget();
            lists_ = lists;
        }
        std::copy(centre, centre + 3, centre_);
        now_ = now ? now : 1;
        if (told_.strangers && std::fabs(centre[0] - strangeAt_[0]) + std::fabs(centre[2] - strangeAt_[1]) > 1.0f)
            told_.strangers = 0;  // (walked on)
        if ((turn_ = !turn_)) {
            Lists();
        } else {
            Clusters(manager);
            LookAgain();
        }
        told_.things = n_, told_.clusters = closeN_;
    }

    void Watch(bool on) { watch_ = on; }  // (for the log: Told::stranger)

    // The nearest of them from -> to meets, if nearer than `along` (over 1: nothing met yet). lo, hi: round every ray to come (Round), first.
    int Round(const float* lo, const float* hi) {
        beside_ = 0;
        for (int i = 0; i < n_; ++i)
            if (const Thing& t = things_[i]; Beside(t, lo, hi) && Lies(t)) {
                std::copy(t.lo, t.lo + 3, besideBox_[beside_].lo), std::copy(t.hi, t.hi + 3, besideBox_[beside_].hi);
                besides_[beside_++] = static_cast<int16_t>(i);
            }
        return beside_;
    }
    bool Ray(const float* from, const float* to, float along, Met& out, int& thing) const {
        Met m;
        m.along = along;
        thing = -1;
        const __m128 a = _mm_setr_ps(from[0], from[1], from[2], 0.0f), way = _mm_sub_ps(_mm_setr_ps(to[0], to[1], to[2], 0.0f), a);
        __m128 b = _mm_add_ps(a, _mm_mul_ps(way, _mm_set1_ps(Less(along, 1.0f)))), lo = _mm_min_ps(a, b), hi = _mm_max_ps(a, b);
        for (int k = 0; k < beside_; ++k)
            if (Beside(besideBox_[k], lo, hi) && MeetThing(things_[besides_[k]], from, to, m)) {
                thing = besides_[k];  // (no further than it now)
                b = _mm_add_ps(a, _mm_mul_ps(way, _mm_set1_ps(m.along))), lo = _mm_min_ps(a, b), hi = _mm_max_ps(a, b);
            }
        if (thing < 0)
            return false;
        out = m;
        return true;
    }
    void Stopped(int thing, const float* at, bool loose) {
        ++told_.met;
        told_.lastMesh = things_[thing].mesh, told_.lastPart = things_[thing].sub, told_.lastLoose = loose;
        std::copy(at, at + 3, told_.lastAt);
    }
    const Told& Tell() const { return told_; }
    int Things() const { return n_; }
    const Thing& At(int i) const { return things_[i]; }
    // Only a look says it lies: one a quarter of a second or more after it last moved that found it where it was (not looked at since, it may be anywhere).
    static bool Lies(const Thing& t) { return !t.stillAt || t.seenAt >= t.stillAt + kStillMs; }

private:
    static constexpr int kBeside = kMost;
    struct Known;
    struct Type {
        uint32_t vt = 0;
        uint8_t is = 0;
    };
    struct Asset {
        uint32_t at = 0, name = 0;  // the mesh, and where its name is
        uint32_t first = 0;         // ... the name's own word there (its 16th to 19th letters: "looked at again")
        int16_t mesh = -1;
        unsigned long long looked = 0;
    };

    template <class T>
    bool Get(uint32_t at, T& out) const {
        return at >= 0x10000u && read_(at, &out, sizeof(out));
    }
    static bool Pointer(uint32_t p) { return p >= 0x10000u && !(p & 3); }
    // A mesh right by him that isn't one of those measured: the end of its name kept for the log.
    void Stranger(uint32_t asset, uint32_t nameAt) {
        uint32_t name = 0;
        char text[128] = {};
        if (told_.strangers >= static_cast<int>(std::size(told_.stranger)) || !Get(asset + nameAt, name) || !Get(name, text))
            return;
        text[127] = 0;
        const size_t length = std::strlen(text);
        const char* end = text + (length > 39 ? length - 39 : 0);
        for (int i = 0; i < told_.strangers; ++i)
            if (!std::strcmp(told_.stranger[i], end))
                return;
        for (const char* c = end; *c; ++c)
            if (*c < 32)
                return;  // (no name)
        std::memcpy(told_.stranger[told_.strangers++], end, std::strlen(end) + 1);
        strangeAt_[0] = centre_[0], strangeAt_[1] = centre_[2];
    }

    // A thing's class by its name: its first function gives it (mov eax, class; ret).
    uint8_t ClassOf(uint32_t vt) {
        Type& t = types_[(vt >> 2) * 2654435761u >> 24];
        if (t.vt == vt)
            return t.is;
        t.vt = vt, t.is = kOther;
        uint32_t fn = 0, info = 0, data = 0, name = 0;
        uint8_t code[6] = {};
        char text[32] = {};
        if (Get(vt, fn) && Get(fn, code) && code[0] == 0xB8 && code[5] == 0xC3) {
            std::memcpy(&info, code + 1, 4);
            if (Get(info, data) && Get(data, name) && Get(name, text)) {
                text[31] = 0;
                t.is = !std::strcmp(text, "CompositeMeshEntity") ? kComposite
                       : !std::strcmp(text, "RigidMeshEntity")   ? kRigid
                       : !std::strcmp(text, "MeshProxyEntity")   ? kProxy
                       : !std::strcmp(text, "ClientStaticModelEntity") ? kModel
                                                                       : kOther;
            }
        }
        return t.is;
    }

    // Which of the meshes measured this one is (-1: none). boxAt: where its own box is in it, nameAt: where the pointer to its name.
    int MeshAt(uint32_t asset, uint32_t nameAt, uint32_t boxAt, uint32_t boxHi) {
        if (!Pointer(asset))
            return -1;
        Asset& a = assets_[(asset >> 4) * 2654435761u >> 23];
        uint32_t name = 0;
        if (a.at == asset && now_ - a.looked < 2000)
            return a.mesh;
        if (!Get(asset + nameAt, name))
            return -1;
        if (a.at == asset && a.name == name) {
            uint32_t first = 0;
            if (Get(name + 16, first) && first == a.first) {
                a.looked = now_;
                return a.mesh;
            }
        }
        a = Asset{};
        a.at = asset, a.name = name, a.looked = now_;
        char text[128] = {};
        if (!Get(name, text))
            return -1;
        text[127] = 0;
        std::memcpy(&a.first, text + 16, 4);
        const int mesh = MeshOf(Hash(text));
        if (mesh < 0)
            return -1;
        float lo[3], hi[3];
        if (!Get(asset + boxAt, lo) || !Get(asset + boxHi, hi) || !SameBox(data::kMeshes[mesh], lo, hi)) {
            ++told_.another, told_.anotherMesh = mesh;
            return -1;
        }
        a.mesh = static_cast<int16_t>(mesh);
        return mesh;
    }

    // A thing of the lists: its mesh and its place now. False: none of ours, or not to be read.
    bool Look(uint32_t of, uint8_t is, int& mesh, uint32_t& asset, uint32_t& holder, Place& at) {
        uint32_t head[8] = {};  // (its first 0x20 bytes)
        if (!Get(of, head))
            return false;
        float m[16];
        uint32_t thing = 0;
        asset = holder = 0;
        if (is == kModel) {
            uint32_t from = head[7];  // (+0x1C: its place, or the lot of its components', where +8's bit 18 says so)
            if (!Get(head[5] + 0x74, asset))
                return false;
            mesh = MeshAt(asset, 8, 0x30, 0x40);
            if (mesh < 0)
                return false;
            if ((head[2] >> 18) & 1) {
                uint8_t which = 0;
                if (!Get(from + 6, which))
                    return false;
                from += 0x10 + 0x50u * which;
            }
            if (!Get(from, m))
                return false;
        } else {
            if (!(head[2] & 0x8000u))
                return false;  // (switched off: not drawn)
            if (is == kProxy ? !Get(of + 0x60, holder) || !Pointer(thing = holder) : !Get(of + (is == kComposite ? 0x68 : 0x50), holder) || !Get(holder, thing))
                return false;
            if (!Get(thing + 0x10, asset))
                return false;
            mesh = MeshAt(asset, 0x58, 0x10, 0x20);
            if (mesh < 0 || !Get(of + (is == kProxy ? 0x20 : 0x10), m))
                return false;
        }
        if (data::kMeshes[mesh].parts)
            return false;  // (a cluster's mesh placed whole: not seen in any level)
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 3; ++c)
                at.m[3 * r + c] = m[4 * r + c];
        return Sound(at);
    }

    float Off(const Thing& t) const {  // how far the box round it is from him, squared
        float d = 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float o = More(0.0f, More(t.lo[i] - centre_[i], centre_[i] - t.hi[i]));
            d += o * o;
        }
        return d;
    }

    // One of ours seen: known already (Still), or a new one (New). fresh: just come to be (a broken thing's part): it has to lie still first.
    void Seen(uint32_t of, uint16_t sub, uint8_t is, int mesh, uint16_t part, uint32_t vt, uint32_t asset, uint32_t holder, const Place& at, uint8_t pass, bool fresh) {
        for (int i = 0; i < n_; ++i)
            if (of_[i] == of && things_[i].sub == sub) {
                Still(i, mesh, part, vt, asset, holder, at, pass);
                return;
            }
        New(of, sub, is, mesh, part, vt, asset, holder, at, pass, fresh);
    }
    void Still(int i, int mesh, uint16_t part, uint32_t vt, uint32_t asset, uint32_t holder, const Place& at, uint8_t pass) {
        Known& t = things_[i];
        if (t.part != part || t.asset != asset || t.vt != vt)
            t.stillAt = now_, t.part = part, t.asset = asset, t.vt = vt, t.mesh = static_cast<int16_t>(mesh), t.at = Place{};
        t.pass = pass, t.holder = holder, t.seenAt = now_;
        const float moved = Moved(t.at, at);
        if (moved == 0.0f)
            return;
        if (moved > kStill)
            t.stillAt = now_;
        t.at = at;
        if (!Put(t, at) || Off(t) > (kNear + 1.0f) * (kNear + 1.0f))
            Drop(i);
    }
    void New(uint32_t of, uint16_t sub, uint8_t is, int mesh, uint16_t part, uint32_t vt, uint32_t asset, uint32_t holder, const Place& at, uint8_t pass, bool fresh) {
        Known t;
        t.of = of, t.sub = sub, t.mesh = static_cast<int16_t>(mesh), t.part = part, t.how = is, t.pass = pass, t.vt = vt, t.asset = asset, t.holder = holder, t.at = at, t.stillAt = fresh ? now_ : 0, t.seenAt = now_;
        if (!Put(t, at) || Off(t) > kNear * kNear)
            return;
        if (n_ >= kMost) {
            ++told_.left;
            return;
        }
        of_[n_] = of;
        things_[n_++] = t;
        ++told_.found;
    }
    void Drop(int i) { things_[i] = things_[--n_], of_[i] = of_[n_]; }

    // The world's lists, kChunks a picture; the last of them reached: what wasn't there any more is let go of.
    void Lists() {
        static constexpr uint32_t kLists[4] = {0x40180, 0x45CD0, 0x4B820, 0x51370};
        for (int left = kChunks; left > 0;) {
            if (list_ >= 4) {
                for (int i = n_ - 1; i >= 0; --i)
                    if (things_[i].how != kCluster && things_[i].pass != pass_)
                        Drop(i);
                ++pass_, list_ = cell_ = chunk_ = 0;
                told_.balls = balls_, balls_ = 0, ++told_.passes;
                return;  // (a level with little in it: once through a picture)
            }
            const uint32_t list = lists_ + kLists[list_];
            uint32_t cells = 0;
            if (!Get(list + 0x5B44, cells) || cells > 9) {
                told_.odd = "the world's lists of what's where";
                ++list_, cell_ = chunk_ = 0, --left;
                continue;
            }
            if (cell_ >= static_cast<int>(cells)) {
                ++list_, cell_ = chunk_ = 0;
                continue;
            }
            const uint32_t cell = list + 0x120 + 0xA04u * static_cast<uint32_t>(cell_);
            uint32_t chunks = 0, chunk = 0;
            if (!Get(cell + 0x800, chunks) || chunks > 512) {
                told_.odd = "a cell of the world's lists";
                ++cell_, chunk_ = 0, --left;
                continue;
            }
            if (chunk_ >= static_cast<int>(chunks)) {
                ++cell_, chunk_ = 0;
                continue;
            }
            const uint32_t at = static_cast<uint32_t>(chunk_++);
            --left;
            uint8_t many = 0;
            float balls[64][4];
            if (!Get(cell + 0x804 + at, many) || !many || many > 64 || !Get(cell + 4 * at, chunk) || !Pointer(chunk) || !read_(chunk, balls, 16u * many))
                continue;
            balls_ += many;
            for (int i = 0; i < many; ++i) {
                const float *b = balls[i], d[3] = {b[0] - centre_[0], b[1] - centre_[1], b[2] - centre_[2]}, r = kNear + b[3];
                if (!(b[3] < 40.0f) || !(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] < r * r))
                    continue;  // (too far, or far too big for one of ours)
                uint32_t of = 0, vt = 0;
                if (!Get(chunk + 0x400 + 12u * static_cast<uint32_t>(i), of) || !Pointer(of) || !Get(of, vt) || !Pointer(vt))
                    continue;
                const uint8_t is = ClassOf(vt);
                int mesh = -1;
                uint32_t asset = 0, holder = 0;
                Place place;
                if (is != kOther && Look(of, is, mesh, asset, holder, place))
                    Seen(of, 0, is, mesh, data::kMeshes[mesh].part, vt, asset, holder, place, pass_, false);
                else if (watch_ && is != kOther && mesh < 0 && asset && d[0] * d[0] + d[1] * d[1] + d[2] * d[2] < 6.25f)
                    Stranger(asset, is == kModel ? 8 : 0x58);
            }
        }
    }

    // The things known looked at where they are now: those the last picture's rays went by, and kLook of the others in turn: moved, switched off, gone.
    void LookAgain() {
        for (int k = beside_ - 1, left = kLook; k >= 0 && left > 0; --k)  // (from the last: one let go of has the last one put in its place)
            if (besides_[k] < n_ && things_[besides_[k]].how != kCluster)
                --left, Again(besides_[k]);
        beside_ = 0;
        for (int k = 0; k < kLook && n_ > 0; ++k) {
            if (look_ >= n_)
                look_ = 0;
            look_ += things_[look_].how == kCluster || Again(look_);  // (a cluster's looked at as a whole)
        }
    }
    // One of them: its first 0x70 bytes hold all that can have changed. False: let go of.
    bool Again(int i) {
        Known& t = things_[i];
        if (t.how == kModel) {
            uint32_t vt = 0, asset = 0, holder = 0;
            int mesh = -1;
            Place at;
            if (!Get(t.of, vt) || vt != t.vt || !Look(t.of, t.how, mesh, asset, holder, at) || asset != t.asset) {
                Drop(i);
                return false;
            }
            const int before = n_;
            Still(i, mesh, t.part, vt, asset, holder, at, t.pass);
            return n_ == before;
        }
        uint32_t is[28];
        if (!Get(t.of, is) || is[0] != t.vt || !(is[2] & 0x8000u) || is[(t.how == kProxy ? 0x60 : t.how == kComposite ? 0x68 : 0x50) / 4] != t.holder) {
            Drop(i);
            return false;
        }
        float m[16];
        std::memcpy(m, is + (t.how == kProxy ? 8 : 4), sizeof(m));
        Place at;
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 3; ++c)
                at.m[3 * r + c] = m[4 * r + c];
        if (!std::memcmp(at.m, t.at.m, sizeof(at.m))) {
            t.seenAt = now_;
            return true;
        }
        if (!Sound(at)) {
            Drop(i);
            return false;
        }
        const int before = n_;
        Still(i, t.mesh, t.part, t.vt, t.asset, t.holder, at, t.pass);
        return n_ == before;
    }

    // The clusters of parts: which are near, a few a picture; the near ones' parts, two clusters a picture.
    void Clusters(uint32_t manager) {
        if (manager != manager_) {
            DropClusters();
            manager_ = manager, cluster_ = clusters_ = 0, closeN_ = 0;
        }
        if (!Pointer(manager))
            return;
        if (cluster_ >= clusters_) {  // (through them all: which weren't there any more, and the list as it is now)
            for (int i = 0; i < closeN_;) {
                if (close_[i].pass == clusterPass_)
                    ++i;
                else
                    DropCluster(close_[i].at), close_[i] = close_[--closeN_];
            }
            ++clusterPass_, cluster_ = clusters_ = 0;
            uint32_t ends[2] = {};
            if (!Get(manager + 0x5C, ends) || ends[1] < ends[0] || (ends[1] - ends[0]) / 4 > 65536) {
                told_.odd = "the broken things' list";
                return;
            }
            clusters_ = std::min(kClustersMost, static_cast<int>((ends[1] - ends[0]) / 4));
            if (clusters_ && !read_(ends[0], clusterAt_, 4u * static_cast<uint32_t>(clusters_)))
                clusters_ = 0;
        }
        for (int k = 0; k < kClusters && cluster_ < clusters_; ++k) {
            const uint32_t c = clusterAt_[cluster_++];
            float box[8];
            if (!Pointer(c) || !Get(c + 0x10, box))
                continue;
            float off = 0.0f;
            for (int i = 0; i < 3; ++i) {
                const float o = More(0.0f, More(box[i] - centre_[i], centre_[i] - box[4 + i]));
                off += o * o;
            }
            int is = 0;
            while (is < closeN_ && close_[is].at != c)
                ++is;
            if (!(off < kNear * kNear))
                continue;
            if (is == closeN_) {
                if (closeN_ >= kNearClusters)
                    continue;
                close_[closeN_++] = {c, clusterPass_};
                LookAt(is);
            }
            close_[is].pass = clusterPass_;
        }
        // The parts of one of those the last picture's rays went by (the only one: it again), of one with a part that doesn't lie yet, and of one of them all, each in turn.
        uint32_t by = 0;
        for (int k = 0; k < beside_; ++k) {
            const int i = besides_[(besideNext_ + k) % beside_];
            if (i >= n_ || things_[i].how != kCluster)
                continue;
            by = of_[i];
            if (by != lastParts_) {
                besideNext_ = (besideNext_ + k) % beside_;
                break;
            }
        }
        lastParts_ = by;
        for (int i = 0; by && i < closeN_; ++i)
            if (close_[i].at == by) {
                LookAt(i);
                break;
            }
        InTurn(looseNext_, [&](const NearCluster& c) { return c.is == kLoose && c.looked != now_; });
        InTurn(closeNext_, [&](const NearCluster& c) { return c.looked != now_ && (c.is != kNoneOfOurs || now_ - c.looked > kNoneMs); });
    }
    void LookAt(int i) {
        const uint8_t is = Parts(close_[i].at);
        close_[i].is = is, close_[i].looked = now_;
    }
    template <class Which>
    void InTurn(int& next, Which which) {
        for (int k = 0; k < closeN_; ++k) {
            next = (next + 1) % closeN_;
            if (which(close_[next])) {
                LookAt(next);
                return;
            }
        }
    }
    void DropCluster(uint32_t c) {
        for (int i = n_ - 1; i >= 0; --i)
            if (of_[i] == c && things_[i].how == kCluster)
                Drop(i);
    }
    void DropClusters() {
        for (int i = n_ - 1; i >= 0; --i)
            if (things_[i].how == kCluster)
                Drop(i);
    }

    // The place of a number: which page (in the tree's order), which of the page's.
    bool PlaceOf(uint32_t number, Place& at) {
        const int page = static_cast<int>(number >> 16) - 1;
        if (page < 0 || page >= 64)
            return false;
        if (pagesAt_ != now_ || page >= pages_) {  // (the pages as they are this picture, as far as asked)
            if (pagesAt_ != now_)
                pages_ = 0;
            pagesAt_ = now_;
            uint32_t node = pages_ ? pageNode_ : 0;
            while (pages_ <= page) {
                if (!pages_ ? !Get(manager_ + 0xBC, node) : !Next(node))
                    return false;
                uint32_t object = 0, base = 0;
                if (!Pointer(node) || !Get(node + 0x10, object) || !Get(object + 4, base) || !Pointer(base))
                    return false;
                pageNode_ = node, page_[pages_++] = base;
            }
        }
        float m[16];
        if (!Get(page_[page] + 0x60u * (number & 0xFFFFu), m))
            return false;
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 3; ++c)
                at.m[3 * r + c] = m[4 * r + c];
        return true;
    }
    // The tree's next (as the game's own 004D3500: +0 the greater side, +4 the lesser, +8 the one above, its lowest bit a colour).
    bool Next(uint32_t& node) const {
        uint32_t n[3];
        if (!Get(node, n))
            return false;
        if (n[0]) {
            node = n[0];
            for (int i = 0; i < 64; ++i) {
                if (!Get(node, n))
                    return false;
                if (!n[1])
                    return true;
                node = n[1];
            }
            return false;
        }
        for (int i = 0; i < 64; ++i) {
            const uint32_t up = n[2] & ~1u;
            uint32_t u[3];
            if (!Get(up, u))
                return false;
            if (u[0] != node) {
                node = up;
                return true;
            }
            node = up, std::copy(u, u + 3, n);
        }
        return false;
    }

    enum Held : uint8_t { kLying, kLoose, kNoneOfOurs };  // a cluster near: all of its parts lie, one doesn't yet, none of them has a shape here
    uint8_t Parts(uint32_t c) {
        uint32_t at[2] = {}, thing = 0, asset = 0, count[2] = {};
        if (!Get(c + 0xD0, at) || !Pointer(at[0]) || !Pointer(at[1]) || !Get(at[1] + 0x98, thing) || !Get(thing + 0x10, asset) || !Get(at[0], count)) {
            DropCluster(c);
            return kLying;
        }
        const int mesh = MeshAt(asset, 0x58, 0x10, 0x20);
        if (mesh < 0 || !data::kMeshes[mesh].parts || count[0] > 256 || count[1] > count[0]) {
            DropCluster(c);
            float box[8];
            if (watch_ && mesh < 0 && Get(c + 0x10, box) && box[0] < centre_[0] + 1.0f && box[4] > centre_[0] - 1.0f && box[2] < centre_[2] + 1.0f && box[6] > centre_[2] - 1.0f)
                Stranger(asset, 0x58);
            return kNoneOfOurs;
        }
        const data::Mesh& m = data::kMeshes[mesh];
        const int many = static_cast<int>(count[0] - count[1]);
        uint8_t held = kLying;
        bool there[256] = {};
        int16_t known[256];
        std::fill(known, known + 256, int16_t{-1});
        for (int i = 0; i < n_; ++i)
            if (of_[i] == c && things_[i].how == kCluster && things_[i].sub < 256)
                known[things_[i].sub] = static_cast<int16_t>(i);
        for (int i = 0; i < many; ++i) {
            uint32_t p[2] = {};
            Place place;
            if (!Get(at[0] + 0x10 + 0x80u * static_cast<uint32_t>(i) + 0x70, p) || !p[0] || p[1] >= m.parts)
                continue;
            const uint16_t part = static_cast<uint16_t>(m.part + p[1]);
            if (data::kParts[part].kind == kNone || !PlaceOf(p[0], place))
                continue;
            if (const int k = known[i]; k >= 0 && things_[k].part == part && things_[k].asset == asset && !std::memcmp(things_[k].at.m, place.m, sizeof(place.m))) {
                there[i] = true, things_[k].seenAt = now_;  // (as it lay)
                held = Lies(things_[k]) ? held : static_cast<uint8_t>(kLoose);
                continue;
            }
            if (!Sound(place))
                continue;
            there[i] = true, held = kLoose;  // (new, or moved)
            if (known[i] < 0) {
                New(c, static_cast<uint16_t>(i), kCluster, mesh, part, 0, asset, 0, place, 0, true);
                continue;
            }
            const int before = n_;
            Still(known[i], mesh, part, 0, asset, 0, place, 0);
            if (n_ != before)  // (let go of, and the last one has its place: looked for anew next time)
                return kLoose;
        }
        for (int i = n_ - 1; i >= 0; --i)
            if (of_[i] == c && things_[i].how == kCluster && (things_[i].sub >= many || !there[things_[i].sub]))
                Drop(i);
        return held;
    }

    // A thing, and its place as it was read (Thing::place has its part's own turn in it).
    struct Known : Thing {
        Place at;
    };

    Read read_;
    Known things_[kMost];
    uint32_t of_[kMost] = {};  // (each one's `of`, together: looked through often)
    int n_ = 0;
    int16_t besides_[kBeside] = {};
    Box4 besideBox_[kBeside];
    int beside_ = 0, besideNext_ = 0;
    uint32_t lastParts_ = 0;
    bool turn_ = false;
    uint32_t lists_ = 0, manager_ = 0;
    int list_ = 0, cell_ = 0, chunk_ = 0, look_ = 0, balls_ = 0;
    uint8_t pass_ = 1, clusterPass_ = 1;
    float centre_[3] = {};
    unsigned long long now_ = 1, pagesAt_ = 0;
    struct NearCluster {
        uint32_t at = 0;
        uint8_t pass = 0, is = 0;  // is: Held
        unsigned long long looked = 0;
    };
    NearCluster close_[kNearClusters];
    int closeN_ = 0, closeNext_ = 0, looseNext_ = 0, cluster_ = 0, clusters_ = 0;
    uint32_t clusterAt_[kClustersMost] = {};
    uint32_t page_[64] = {}, pageNode_ = 0;
    int pages_ = 0;
    Type types_[256];
    Asset assets_[512];
    Told told_;
    bool watch_ = false;
    float strangeAt_[2] = {};  // where he was (x, z) as they were kept
};

}  // namespace solidprops
