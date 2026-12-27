// src/shapenear.h: the game's shapes as faces, out of a made-up memory laid out as the game's is, and out of pieces of the game's own memory where some were kept
// (build\shapenear\*.snap with the same place's faces as another reader found them, *.tri; never committed: skipped where they aren't). No game, no headset.
//   shapeneartest at <pid or snap file> <file of places: x y z material a line>   the face nearest to each: places the game's own rays met, out of the mod's log.
//   shapeneartest live <pid> <x y z> [radius] [snap file]   reads the running game from outside (only reads): what's round a place, and keeps what was read.
#include <windows.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>

#include "gamebuild.h"
#include "ground.h"
#include "shapenear.h"
#include "shapeprops.h"
#include "unseenwall.h"

namespace {

using namespace shapenear;
int g_failed = 0, g_counted = 0, g_skipped = 0;
void Check(const char* name, bool ok, const char* what) {
    ++g_counted, g_failed += !ok;
    std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", name, what);
}

// ---- a made-up memory ----
struct Memory {
    static constexpr uint32_t kFrom = 0x10000000;
    std::vector<uint8_t> b;
    std::set<uint32_t> shut;  // pages not to be read just now
    mutable unsigned reads = 0;
    uint32_t New(size_t n) {
        const size_t at = (b.size() + 31) / 16 * 16;
        b.resize(at + n + 256);
        return kFrom + static_cast<uint32_t>(at);
    }
    template <class T>
    void Put(uint32_t at, T v) { std::memcpy(&b[at - kFrom], &v, sizeof(v)); }
    void F(uint32_t at, std::initializer_list<float> v) {
        for (const float f : v)
            Put(at, f), at += 4;
    }
    template <class T>
    uint32_t Array(const std::vector<T>& v) {
        const uint32_t at = New(v.size() * sizeof(T) + 4) + (sizeof(T) == 2 ? 2 : 0);  // (words of two bytes begin anywhere in the game's)
        std::memcpy(&b[at - kFrom], v.data(), v.size() * sizeof(T));
        return at;
    }
    bool Read(uint32_t at, void* out, size_t n) const {
        ++reads;
        if (at < kFrom || at + n > kFrom + b.size())
            return false;
        for (uint32_t p = at >> 12; p <= (at + n - 1) >> 12; ++p)
            if (shut.count(p))
                return false;
        std::memcpy(out, &b[at - kFrom], n);
        return true;
    }
};
double Now() {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f);
    return static_cast<double>(t.QuadPart) * 1e6 / static_cast<double>(f.QuadPart);
}
struct FromMemory {
    Memory* m;
    bool operator()(uint32_t at, void* out, size_t n) const { return m->Read(at, out, n); }
    double Us() const { return Now(); }
};
constexpr uint32_t kTerrainV = 0x02080010, kStillV = 0x02080020, kGroupV = 0x02080030, kMovingV = 0x02080040, kBreakV = 0x02080050;

using V3 = std::array<float, 3>;
struct T3 {
    V3 p[3];
};
float Rand(float a, float b) { return a + (b - a) * static_cast<float>(std::rand()) / RAND_MAX; }

// The world with its three grids, one cell each.
struct World {
    Memory m;
    uint32_t at = 0, world = 0, lists = 0;
    std::map<uint32_t, uint32_t> slot;
    int many = 0;
    std::vector<uint32_t> chunk;
    World() {
        at = m.New(16), world = m.New(0x900), lists = m.New(0x57000);
        m.Put(at, world), m.Put(world + 0x844, lists);
        for (const uint32_t g : {0x45CD0u, 0x4B820u, 0x51370u})
            m.Put(lists + g + 0x5B44, 1u);
    }
    Where Addresses() const {
        Where w;
        w.world = at, w.terrain = kTerrainV, w.still = kStillV, w.group = kGroupV, w.moving = kMovingV, w.breakable = kBreakV;
        return w;
    }
    void In(uint32_t entity, float x, float y, float z, float r) {
        const uint32_t cell = lists + 0x4B820 + 0x120;
        if (many % 64 == 0) {
            chunk.push_back(m.New(0x400 + 12 * 64));
            m.Put(cell + 4 * static_cast<uint32_t>(chunk.size() - 1), chunk.back());
            m.Put(cell + 0x800, static_cast<uint32_t>(chunk.size()));
        }
        const uint32_t c = chunk.back(), i = static_cast<uint32_t>(many++ % 64);
        m.F(c + 16 * i, {x, y, z, r});
        m.Put(c + 0x400 + 12 * i, entity);
        m.Put(cell + 0x804 + static_cast<uint32_t>(chunk.size() - 1), static_cast<uint8_t>(i + 1));
        slot[entity] = c + 0x400 + 12 * i;
    }
    uint32_t Shape(uint32_t type, uint32_t user = 0) {
        const uint32_t s = m.New(0x100);
        m.Put(s, 0x02200000u + type), m.Put(s + 4, 0x00010100u), m.Put(s + 8, user), m.Put(s + 12, type);
        return s;
    }
    uint32_t BoxShape(float x, float y, float z, float r = 0.0f, uint32_t user = 0) {
        const uint32_t s = Shape(4, user);
        m.F(s + 0x10, {r}), m.F(s + 0x20, {x, y, z, 0});
        return s;
    }
    uint32_t List(const std::vector<uint32_t>& c, uint32_t user = 0) {
        const uint32_t s = Shape(9, user), a = m.New(16 * c.size());
        for (size_t i = 0; i < c.size(); ++i)
            m.Put(a + 16 * static_cast<uint32_t>(i), c[i]);
        m.Put(s + 0x18, a), m.Put(s + 0x1C, static_cast<uint32_t>(c.size()));
        return s;
    }
    uint32_t Mopp(uint32_t c) {
        const uint32_t s = Shape(10);
        m.Put(s + 0x44, c);
        return s;
    }
    uint32_t Moved(uint32_t c, float x, float y, float z, uint32_t user = 0) {
        const uint32_t s = Shape(11, user);
        m.Put(s + 0x18, c), m.F(s + 0x20, {x, y, z, 0});
        return s;
    }
    uint32_t Turned(uint32_t c, const Place& p, uint32_t user = 0) {
        const uint32_t s = Shape(12, user);
        m.Put(s + 0x18, c);
        PutPlace(s + 0x20, p);
        return s;
    }
    void PutPlace(uint32_t a, const Place& p) {
        for (int k = 0; k < 4; ++k)
            m.F(a + 16 * k, {p.m[3 * k], p.m[3 * k + 1], p.m[3 * k + 2], k == 3 ? 1.0f : 0.0f});
    }
    // A slab's hull: a prism of `sides` corners, radius r, half height h.
    uint32_t Hull(int sides, float r, float h, uint32_t user = 0) {
        const uint32_t s = Shape(6, user);
        std::vector<float> c, pl;
        std::vector<V3> v;
        for (int i = 0; i < sides; ++i)
            for (int e = 0; e < 2; ++e) {
                const float t = 6.2831853f * i / sides;
                v.push_back({r * std::cos(t), e ? h : -h, r * std::sin(t)});
            }
        while (v.size() % 4)
            v.push_back(v.back());
        for (size_t i = 0; i < v.size(); i += 4)
            for (int k = 0; k < 3; ++k)
                for (int j = 0; j < 4; ++j)
                    c.push_back(v[i + j][k]);
        for (int i = 0; i < sides; ++i) {
            const float t = 6.2831853f * (i + 0.5f) / sides;
            for (const float f : {std::cos(t), 0.0f, std::sin(t), -r * std::cos(3.14159265f / sides)})
                pl.push_back(f);
        }
        for (const float f : {0.0f, 1.0f, 0.0f, -h, 0.0f, -1.0f, 0.0f, -h})
            pl.push_back(f);
        m.F(s + 0x20, {r, h, r, 0});
        m.Put(s + 0x40, m.Array(c)), m.Put(s + 0x4C, static_cast<uint32_t>(sides * 2)), m.Put(s + 0x50, m.Array(pl)), m.Put(s + 0x54, static_cast<uint32_t>(sides + 2));
        return s;
    }
    // A bumpy sheet, n by n squares of `step`, packed: chunks of 8 squares each way, the first row of each as a strip, the rest plain; every fifth square's two as big ones; a
    // second chunk set apart by a transform. What it is, exactly, into `out`.
    uint32_t Packed(int n, float step, float bump, std::vector<T3>& out, uint32_t material = 0) {
        constexpr float kErr = 0.001f;
        std::vector<float> y(static_cast<size_t>((n + 1) * (n + 1)));
        for (float& f : y)
            f = std::floor(Rand(0.0f, bump) / kErr) * kErr;
        const auto at = [&](int i, int j) { return V3{i * step, y[j * (n + 1) + i], j * step}; };
        std::vector<uint32_t> big, chunks;
        std::vector<float> bigv, turns = {0.5f, 0.25f, -0.125f, 0, 0, 0.6f, 0, 0.8f, 1, 1, 1, 0};
        const Place turn = shapenear::Turned(&turns[4], &turns[0]);
        int which = 0;
        for (int cj = 0; cj < n; cj += 8)
            for (int ci = 0; ci < n; ci += 8, ++which) {
                const int w = std::min(8, n - ci), h = std::min(8, n - cj);
                const bool apart = which % 3 == 2;
                std::vector<uint16_t> v, ix, st;
                // (Its corners from its own offset; apart: in the space its transform is from.)
                std::vector<V3> c;
                V3 lo = {1e9f, 1e9f, 1e9f};
                for (int j = 0; j <= h; ++j)
                    for (int i = 0; i <= w; ++i) {
                        V3 p = at(ci + i, cj + j);
                        if (apart) {
                            V3 q;
                            Back(turn, p.data(), q.data());
                            p = q;
                        }
                        c.push_back(p);
                        for (int k = 0; k < 3; ++k)
                            lo[k] = std::min(lo[k], p[k]);
                    }
                std::vector<V3> got;
                for (const V3& p : c) {
                    V3 g;
                    for (int k = 0; k < 3; ++k) {
                        const uint16_t u = static_cast<uint16_t>(std::lround((p[k] - lo[k]) / kErr));
                        v.push_back(u), g[k] = lo[k] + u * kErr;
                    }
                    if (apart) {
                        V3 q;
                        Put(turn, g.data(), q.data());
                        g = q;
                    }
                    got.push_back(g);
                }
                const auto id = [&](int i, int j) { return static_cast<uint16_t>(j * (w + 1) + i); };
                const auto tell = [&](uint16_t a, uint16_t b, uint16_t d) { out.push_back({{got[a], got[b], got[d]}}); };
                for (int i = 0; i <= w; ++i)
                    ix.push_back(id(i, 1)), ix.push_back(id(i, 0));
                st.push_back(static_cast<uint16_t>(ix.size()));
                // (0,1) (0,0) (1,1) is the strip's first: its way out must be up: a = (0,-1), b = (1,0) in (x,z): y = a.z * b.x - a.x * b.z = -1: down, so begin the other way.
                ix.clear();
                for (int i = 0; i <= w; ++i)
                    ix.push_back(id(i, 0)), ix.push_back(id(i, 1));
                for (size_t k = 0; k + 2 < ix.size(); ++k)
                    k & 1 ? tell(ix[k + 2], ix[k + 1], ix[k]) : tell(ix[k], ix[k + 1], ix[k + 2]);
                for (int j = 1; j < h; ++j)
                    for (int i = 0; i < w; ++i) {
                        const uint16_t q[6] = {id(i, j), id(i, j + 1), id(i + 1, j + 1), id(i, j), id(i + 1, j + 1), id(i + 1, j)};
                        if ((i + j) % 5 == 0) {
                            for (int t = 0; t < 2; ++t) {
                                const uint32_t f = static_cast<uint32_t>(bigv.size() / 4);
                                for (int k = 0; k < 3; ++k)
                                    for (int a = 0; a < 4; ++a)
                                        bigv.push_back(a < 3 ? got[q[3 * t + k]][a] : 0.0f);
                                for (const uint32_t u : {f | (f + 1) << 16, f + 2, 0u, material, 0xFFFF0000u})
                                    big.push_back(u);
                                tell(q[3 * t], q[3 * t + 1], q[3 * t + 2]);
                            }
                            continue;
                        }
                        for (const uint16_t u : q)
                            ix.push_back(u);
                        tell(q[0], q[1], q[2]), tell(q[3], q[4], q[5]);
                    }
                uint32_t w20[20] = {};
                std::memcpy(w20, lo.data(), 12);
                w20[4] = m.Array(v), w20[5] = static_cast<uint32_t>(v.size()), w20[7] = m.Array(ix), w20[8] = static_cast<uint32_t>(ix.size()), w20[10] = m.Array(st), w20[11] = 1;
                w20[17] = material, w20[18] = 0xFFFFu | (apart ? 0u : 0xFFFFu) << 16;
                chunks.insert(chunks.end(), w20, w20 + 20);
            }
        const uint32_t s = Shape(16, 0xFFFFFFFFu);
        m.Put(s + 0x2C, 0x00000106u);
        m.Put(s + 0x54, m.Array(turns)), m.Put(s + 0x58, 1u);
        m.Put(s + 0x60, m.Array(bigv)), m.Put(s + 0x64, static_cast<uint32_t>(bigv.size() / 4));
        m.Put(s + 0x6C, m.Array(big)), m.Put(s + 0x70, static_cast<uint32_t>(big.size() / 5));
        m.Put(s + 0x78, m.Array(chunks)), m.Put(s + 0x7C, static_cast<uint32_t>(chunks.size() / 20));
        m.F(s + 0x90, {kErr});
        shapenear::Box b;
        for (const T3& t : out)
            for (const V3& p : t.p)
                b.Take(p.data());
        m.F(s + 0xA0, {b.lo[0] - 0.001f, b.lo[1] - 0.001f, b.lo[2] - 0.001f, 0, b.hi[0] + 0.001f, b.hi[1] + 0.001f, b.hi[2] + 0.001f, 0});
        return s;
    }
    uint32_t Data(const std::vector<uint32_t>& materials, const std::vector<uint8_t>& which) {
        const uint32_t d = m.New(16), h = m.New(0x40);
        m.Put(d + 0xC, h), m.Put(h, static_cast<uint32_t>(which.size()));
        m.Put(h + 0x1C, static_cast<uint32_t>(which.size())), m.Put(h + 0x20, m.Array(which)), m.Put(h + 0x28, static_cast<uint32_t>(materials.size())), m.Put(h + 0x2C, m.Array(materials));
        return d;
    }
    uint32_t Body(uint32_t shape, const Place& p) {
        const uint32_t b = m.New(0x200);
        m.Put(b + 0x10, shape);
        PutPlace(b + 0xF0, p);
        m.F(b + 0x140, {p.m[9], p.m[10], p.m[11], 0});
        return b;
    }
    // A static or moving thing: parts' shapes (detail as one, or as a list of parts), each at its place.
    uint32_t Thing_(uint32_t vtable, uint32_t detail, const std::vector<uint32_t>& parts, const std::vector<Place>& places, uint32_t coarse, uint32_t data, float r = 5.0f) {
        const uint32_t e = m.New(0xB0), n = static_cast<uint32_t>(std::max<size_t>(parts.size(), 1));
        m.Put(e, vtable), m.Put(e + 0x1C, parts.size() > 1 && detail ? 0x80000000u : 0x01000000u);
        m.Put(e + 0x84, n), m.Put(e + 0x80, 0xFFFFFFFFu);
        const uint32_t at = m.New(64 * places.size());
        for (size_t i = 0; i < places.size(); ++i)
            PutPlace(at + 64 * static_cast<uint32_t>(i), places[i]);
        m.Put(e + 0x88, at);
        if (n > 1) {
            std::vector<uint8_t> index;
            for (uint32_t i = 0; i < n; ++i)
                index.push_back(static_cast<uint8_t>(std::min<size_t>(i, places.size() - 1)));
            m.Put(e + 0x90, m.Array(parts)), m.Put(e + 0x94, m.Array(index));
        } else {
            m.Put(e + 0x90, detail ? detail : coarse), m.Put(e + 0x94, 0u);
        }
        m.Put(e + 0x9C, data), m.Put(e + 0xA0, Body(coarse, places[0])), m.Put(e + 0xA4, detail);
        In(e, places[0].m[9], places[0].m[10], places[0].m[11], r);
        return e;
    }
    struct Member {
        uint32_t detail;
        std::vector<uint32_t> coarse;
        Place at;
        float q[4];
    };
    uint32_t Group(const std::vector<Member>& members, uint32_t data, uint32_t detailData) {
        const uint32_t e = m.New(0xE0), x = Shape(14), subs = m.New(0x40 * members.size()), table = m.New(8 * members.size());
        uint32_t part = 0, i = 0;
        for (const Member& k : members) {
            const uint32_t s = subs + 0x40 * i;
            m.Put(table + 8 * i, detailData), m.Put(table + 8 * i + 4, k.detail);
            std::vector<uint32_t> c = k.coarse;
            for (uint32_t j = 0; j < c.size(); ++j)
                m.Put(c[j] + 8, j | 1u << 8 | i << 16);
            m.Put(s + 0x10, part), m.Put(s + 0x14, m.Array(c)), m.Put(s + 0x18, static_cast<uint32_t>(c.size()));
            m.F(s + 0x20, {k.q[0], k.q[1], k.q[2], k.q[3], k.at.m[9], k.at.m[10], k.at.m[11], 0});
            part += static_cast<uint32_t>(c.size()), ++i;
        }
        m.Put(x + 0xB4, 16u), m.Put(x + 0xC4, subs), m.Put(x + 0xC8, i);
        m.Put(e, kGroupV), m.Put(e + 0x60, Body(Mopp(x), Place{})), m.Put(e + 0x68, 0xFFFFFFFFu), m.Put(e + 0x6C, part), m.Put(e + 0x70, data), m.Put(e + 0xCC, table), m.Put(e + 0xD0, i);
        In(e, 0, 0, 0, 100.0f);
        return e;
    }
};

using Made = Finder<FromMemory>;
nearfaces::Near g_near[2];
const int kNone[3] = {0, 0, 0};

int Rounds(Made& f, const float* at, float r, int n, int side = 0, const int* origin = kNone) {
    float mid[3];
    for (int i = 0; i < 3; ++i)
        mid[i] = at[i] - static_cast<float>(origin[i]);
    int ok = 0;
    for (int i = 0; i < n; ++i)
        ok = f.Round(side, origin, mid, r, g_near[side], 0);
    return ok;
}
// Whether what's in the faces is what's within its radius of `all` (corner for corner, the right way round); `wrong`: how many are too many, missing.
bool Same(const nearfaces::Near& s, const std::vector<T3>& all, int* few = nullptr, int* extra = nullptr) {
    int missing = 0, odd = 0;
    std::vector<char> met(all.size());
    for (int i = 0; i < s.count; ++i) {
        const nearfaces::Face& f = s.face[i];
        float best = 1e9f;
        size_t of = 0;
        for (size_t k = 0; k < all.size(); ++k)
            for (int t = 0; t < 3; ++t) {
                float d = 0.0f;
                for (int c = 0; c < 3; ++c)
                    for (int a = 0; a < 3; ++a)
                        d = std::max(d, std::fabs(f.p[c][a] + s.origin[a] - all[k].p[(c + t) % 3][a]));
                if (d < best && !met[k])
                    best = d, of = k;
            }
        if (best < 0.0004f)
            met[of] = 1;
        else
            ++odd;
    }
    for (size_t k = 0; k < all.size(); ++k) {
        nearfaces::Face f;
        for (int c = 0; c < 3; ++c)
            for (int a = 0; a < 3; ++a)
                f.p[c][a] = all[k].p[c][a] - s.origin[a];
        float at[3];
        if (!met[k] && nearfaces::WayOut(f) && nearfaces::Closest(f, s.middle, at) < s.radius - 0.001f)
            ++missing;
    }
    if (few)
        *few = missing;
    if (extra)
        *extra = odd;
    return !missing && !odd;
}
std::vector<T3> At(const std::vector<T3>& t, const Place& p) {
    std::vector<T3> r = t;
    for (T3& k : r)
        for (V3& v : k.p) {
            const V3 o = v;
            Put(p, o.data(), v.data());
        }
    return r;
}
int Open() {
    int n = 0;
    for (int i = 0; i < g_near[0].count; ++i)
        for (const nearfaces::Edge e : g_near[0].face[i].edge)
            n += e == nearfaces::kOpen;
    return n;
}
bool Outward(const nearfaces::Near& s, const float* mid) {
    for (int i = 0; i < s.count; ++i) {
        const float d[3] = {s.face[i].p[0][0] + s.origin[0] - mid[0], s.face[i].p[0][1] + s.origin[1] - mid[1], s.face[i].p[0][2] + s.origin[2] - mid[2]};
        if (nearfaces::Dot(d, s.face[i].n) <= 0.0f)
            return false;
    }
    return s.count > 0;
}
Place Spot(float x, float y, float z, float turn = 0.0f, float lean = 0.0f) {
    const float a = turn * 0.5f, b = lean * 0.5f, q[4] = {std::sin(b) * std::cos(a), std::cos(b) * std::sin(a), -std::sin(b) * std::sin(a), std::cos(b) * std::cos(a)}, at[3] = {x, y, z};
    return shapenear::Turned(q, at);
}

void Words() {
    Check("W1", ReadWord("").way == 1 && !ReadWord("").log && ReadWord("a\r\nshapenear 0\r\n").way == 0 && ReadWord("shapenear 2 log").way == 2 && ReadWord("shapenear 2 log").log && ReadWord("  shapenear").way == 1 && ReadWord("shapenear 1 seen log").seen && ReadWord("shapenear 1 seen log").log && !ReadWord("shapenear 1 log").seen && !ReadWord("").seen &&
                    ReadWord("shapenears 0\n# shapenear 0").way == 1 && Taken(" shapenear 1") && !Taken("shapenear1"),
          "the word: on without a line, 0, 1, 2, seen, log");
    bool same = true;
    for (const int m : unseenwall::kNeverDrawn)
        same = same && (m == 0x3080 || m == 0x216C || m == 0x218E);
    Check("W2", same && std::size(unseenwall::kNeverDrawn) == 3, "the materials left out are unseenwall.h's");
}

void Kinds() {
    {
        World w;
        const Place p = Spot(10, 2, 5, 0.7f, 0.2f);
        w.Thing_(kStillV, 0, {}, {p}, w.Moved(w.BoxShape(0.3f, 0.2f, 0.1f, 0.05f), 0.1f, 0, 0), w.Data({0x1000123}, {0}));
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {10, 2, 5};
        const int org[3] = {8, 0, 4};
        const int ok = Rounds(f, at, 0.6f, 5, 0, org);
        float mid[3];
        const float own[3] = {0.1f, 0, 0};
        Put(p, own, mid);
        float widest = 0.0f;
        for (int i = 0; i < g_near[0].count; ++i)
            for (int c = 0; c < 3; ++c) {
                float q[3], b[3];
                for (int a = 0; a < 3; ++a)
                    q[a] = g_near[0].face[i].p[c][a] + org[a];
                Back(p, q, b);
                widest = std::max(widest, std::max(std::fabs(std::fabs(b[0] - 0.1f) - 0.35f), std::max(std::fabs(std::fabs(b[1]) - 0.25f), std::fabs(std::fabs(b[2]) - 0.15f))));
            }
        Check("B1", ok && g_near[0].count == 12 && widest < 1e-5f && Outward(g_near[0], mid) && Open() == 0 && g_near[0].whole, "a coarse box moved in its thing's space: its 12 faces at its half size and its radius, all out");
        Check("B2", g_near[0].face[0].material == 0x123 && g_near[0].face[0].what == ground::kStatic && !g_near[0].face[0].sheet, "its material, what it is, a body behind it");
        const unsigned serial = g_near[0].serial;
        const int again = Rounds(f, at, 0.6f, 50, 0, org);
        Check("B3", again && g_near[0].serial == serial, "nothing changed: the same faces, the same number");
        const float step[3] = {10.05f, 2, 5};
        Rounds(f, step, 0.6f, 1, 0, org);
        const bool kept = g_near[0].serial == serial;
        const float more[3] = {10.3f, 2, 5};
        Rounds(f, more, 0.6f, 1, 0, org);
        Check("B4", kept && g_near[0].serial != serial, "a hand 5 cm on has the faces it had, 30 cm on others");
    }
    {
        World w;
        w.Thing_(kStillV, 0, {}, {Spot(0, 0, 0)}, w.Hull(9, 0.5f, 0.2f), 0);
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {0, 0, 0};
        Rounds(f, at, 0.9f, 5);
        Check("H1", g_near[0].count == 9 * 2 + 7 * 2 && Outward(g_near[0], at) && Open() == 0, "a hull of 9 sides: 32 faces, all out, joined all round");
    }
    for (const uint32_t type : {1u, 2u, 5u}) {
        World w;
        const uint32_t s = w.Shape(type);
        w.m.F(s + 0x10, {type == 2 ? 0.02f : 0.1f, 0.08f}), w.m.F(s + 0x20, {0, -0.2f, 0, 0}), w.m.F(s + 0x30, {0, 0.3f, 0, 0});
        w.Thing_(kStillV, 0, {}, {Spot(0, 0, 0)}, s, 0);
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {0, 0, 0};
        Rounds(f, at, 0.7f, 5);
        float least = 1e9f, most = 0.0f, hi = -1e9f;
        for (int i = 0; i < g_near[0].count; ++i)
            for (int c = 0; c < 3; ++c) {
                const float* p = g_near[0].face[i].p[c];
                hi = std::max(hi, p[1]);
                if (std::fabs(p[1]) < 0.15f && std::fabs(p[0]) + std::fabs(p[2]) > 0.01f && type != 1)
                    least = std::min(least, std::hypot(p[0], p[2])), most = std::max(most, std::hypot(p[0], p[2]));
                if (type == 1)
                    least = std::min(least, std::sqrt(nearfaces::Dot(p, p))), most = std::max(most, std::sqrt(nearfaces::Dot(p, p)));
            }
        if (type != 1)
            least = most = 0.1f;
        const float top = type == 1 ? 0.1f : type == 2 ? 0.32f : 0.4f;
        char what[96];
        snprintf(what, sizeof(what), "the kind %u, round: %d faces, up to %.3f, %.4f to %.4f wide", type, g_near[0].count, hi, least, most);
        Check("R1", g_near[0].count > 60 && Outward(g_near[0], at) && Open() == 0 && std::fabs(hi - top) < 0.001f && least > 0.099f && most < 0.1011f, what);
    }
}

void Meshes() {
    std::srand(7);
    World w;
    std::vector<T3> t;
    const uint32_t s = w.Packed(30, 0.08f, 0.06f, t, 1);
    const Place p = Spot(3, 1, -2, 0.4f, 0.3f);
    const uint32_t e = w.Thing_(kStillV, w.Mopp(s), {}, {p}, w.BoxShape(1, 1, 1), w.Data({0x5, 0x77}, {0}));
    Made f(FromMemory{&w.m}, w.Addresses());
    const std::vector<T3> all = At(t, p);
    bool good = true, whole = true;
    int most = 0;
    unsigned looked = 0;
    for (int k = 0; k < 60; ++k) {
        const float own[3] = {Rand(-0.2f, 2.5f), Rand(-0.3f, 0.3f), Rand(-0.2f, 2.5f)};
        float at[3];
        Put(p, own, at);
        const int org[3] = {k % 7 - 3, 0, k % 5};
        Rounds(f, at, Rand(0.2f, 0.55f), k ? 3 : 40, 0, org);
        int few = 0, extra = 0;
        good = Same(g_near[0], all, &few, &extra) && good;
        whole = whole && (g_near[0].whole || g_near[0].count == nearfaces::kFacesMost);
        most = std::max(most, g_near[0].count), ++looked;
        if (few || extra)
            std::printf("     at %d: %d missing, %d not its own of %d\n", k, few, extra, g_near[0].count);
    }
    char what[160];
    snprintf(what, sizeof(what), "a packed mesh of %zu faces (strips, plain ones, big ones, chunks with a transform) against all of them, at %u places, up to %d faces", t.size(), looked, most);
    Check("P1", good && whole, what);
    Check("P2", g_near[0].count && g_near[0].face[0].material == 0x77, "its material by its own index");
    // The nearest face to a place, and the first a line goes through, against all of them.
    int off = 0, line = 0;
    for (int k = 0; k < 200; ++k) {
        const float a0[3] = {Rand(0.2f, 2.2f), Rand(0.05f, 0.3f), Rand(0.2f, 2.2f)}, b0[3] = {a0[0] + Rand(-0.3f, 0.3f), -0.1f, a0[2] + Rand(-0.3f, 0.3f)};
        float a[3], b[3], least = 0.3f, first = 1.0f;
        Put(p, a0, a), Put(p, b0, b);
        for (const T3& q : all) {
            nearfaces::Face g;
            std::memcpy(g.p, &q, sizeof(g.p));
            float x[3], s = 2.0f;
            g.sheet = true;
            nearfaces::WayOut(g);
            least = std::min(least, nearfaces::Closest(g, a, x));
            if (nearfaces::Through(g, a, b, &s))
                first = std::min(first, s);
        }
        off += std::fabs(f.Nearest(a, 0.3f).off - least) > 1e-3f, line += std::fabs(f.Line(a, b).off - first) > 3e-3f;
    }
    snprintf(what, sizeof(what), "the nearest face, and the first a line goes through, for the proof: %d and %d of 200 not as all of them say", off, line);
    Check("P4", off == 0 && line == 0, what);
    int sheets = 0;
    const float own[3] = {1.2f, 0, 1.2f};
    float at[3];
    Put(p, own, at);
    Rounds(f, at, 0.4f, 60);
    for (int i = 0; i < g_near[0].count; ++i)
        sheets += g_near[0].face[i].sheet;
    snprintf(what, sizeof(what), "an open sheet has nothing behind it: %d of %d faces stop from both sides", sheets, g_near[0].count);
    Check("P3", sheets == g_near[0].count && sheets, what);

    // Going: its vtable another's; its memory not to be read for a moment; its part's bit cleared; out of the lists.
    w.m.shut.insert(e >> 12), w.m.shut.insert((e + 0xA8) >> 12);
    const int had = g_near[0].count;
    Rounds(f, at, 0.4f, 5);
    Check("V1", g_near[0].count == had && had > 0, "its memory not to be read for five calls: its faces stay");
    w.m.shut.clear();
    Rounds(f, at, 0.4f, 1);
    w.m.Put(e + 0x80, 0u);
    Rounds(f, at, 0.4f, 1);
    Check("V2", g_near[0].count == 0, "its part broken off (its bit): gone the same call");
    w.m.Put(e + 0x80, 1u);
    Rounds(f, at, 0.4f, 1);
    const bool back = g_near[0].count == had;
    w.m.Put(e, 0x02082388u);
    Rounds(f, at, 0.4f, 1);
    Check("V3", back && g_near[0].count == 0, "back again; another's vtable there: gone the same call");
    w.m.Put(e, kStillV);
    Rounds(f, at, 0.4f, 20);
    const bool again = g_near[0].count == had;
    w.m.Put(w.slot[e], 0u);
    Rounds(f, at, 0.4f, 1);
    Check("V4", again && g_near[0].count == 0, "met in the lists again; taken out of them: gone the same call");
    w.m.Put(w.at, 0u);
    Check("V5", !Rounds(f, at, 0.4f, 1) && !g_near[0].have, "no world: nothing known");
}

void Parts() {
    World w;
    // A list of three parts with a place each, the middle one not there; and one that moves.
    std::vector<uint32_t> parts = {w.BoxShape(0.1f, 0.1f, 0.1f, 0, 0), w.BoxShape(0.1f, 0.1f, 0.1f, 0, 1), w.BoxShape(0.1f, 0.1f, 0.1f, 0, 2)};
    const uint32_t e = w.Thing_(kMovingV, w.Mopp(w.List(parts)), parts, {Spot(0, 0, 0), Spot(0.3f, 0, 0), Spot(0.6f, 0, 0)}, w.BoxShape(1, 1, 1), 0);
    w.m.Put(e + 0x80, 5u);
    Made f(FromMemory{&w.m}, w.Addresses());
    const float at[3] = {0.3f, 0, 0};
    Rounds(f, at, 0.7f, 5);
    bool mid = false;
    for (int i = 0; i < g_near[0].count; ++i)
        mid = mid || std::fabs(g_near[0].face[i].p[0][0] - 0.3f) < 0.15f;
    Check("L1", g_near[0].count == 24 && !mid, "a list of parts, each with its own place, the one broken off left out");
    // It goes 2 m/s along z and turns: its faces with it.
    const uint32_t places = *reinterpret_cast<uint32_t*>(&w.m.b[e + 0x88 - Memory::kFrom]), body = *reinterpret_cast<uint32_t*>(&w.m.b[e + 0xA0 - Memory::kFrom]);
    w.m.F(body + 0x1B0, {0, 0, 2, 0, 0, 1, 0, 0});
    float z = 0.0f, off = 0.0f, speed = 0.0f;
    bool rose = true;
    for (int k = 0; k < 20; ++k) {
        z += 0.005f;
        w.PutPlace(places, Spot(0, 0, z)), w.PutPlace(places + 128, Spot(0.6f, 0, z));
        w.m.F(body + 0x140, {0.3f, 0, z, 0});
        const unsigned was = g_near[0].serial;
        Rounds(f, at, 0.7f, 1);
        rose = rose && g_near[0].serial != was;
        float hi = -1e9f;
        for (int i = 0; i < g_near[0].count; ++i)
            hi = std::max(hi, g_near[0].face[i].p[0][2]);
        off = std::max(off, std::fabs(hi - z - 0.1f));
        // (turning 1 rad/s round y about (0.3, z): v = w x r: at x = 0 (r = -0.3): z part = -1 * -0.3 = +0.3)
        for (int i = 0; i < g_near[0].count; ++i)
            if (g_near[0].face[i].p[0][0] < 0.15f && g_near[0].face[i].n[1] > 0.9f)
                speed = g_near[0].face[i].v[2];
    }
    char what[128];
    snprintf(what, sizeof(what), "what moves takes its faces along (%.5f m off), its speed and turning in them (%.3f m/s there)", off, speed);
    Check("L2", rose && off < 1e-4f && speed > 2.2f && speed < 2.4f, what);
    // The same by its places alone (a door the game swings): no speed of its body.
    w.m.F(body + 0x1B0, {0, 0, 0, 0, 0, 0, 0, 0});
    const double from = Now();
    const float z0 = z;
    while (Now() - from < 150000.0) {
        z = z0 + static_cast<float>((Now() - from) * 1e-6);
        w.PutPlace(places, Spot(0, 0, z)), w.PutPlace(places + 128, Spot(0.6f, 0, z));
        const float with[3] = {0.3f, 0, z};
        Rounds(f, with, 0.7f, 1);
        Sleep(5);
    }
    speed = g_near[0].count ? g_near[0].face[0].v[2] : 0.0f;
    snprintf(what, sizeof(what), "moved by hand at 1 m/s: %.3f m/s by its places", speed);
    Check("L3", speed > 0.8f && speed < 1.2f, what);
    Sleep(300);
    const float with[3] = {0.3f, 0, z};
    Rounds(f, with, 0.7f, 2);
    Check("L4", g_near[0].count == 24 && g_near[0].face[0].v[2] == 0.0f, "... standing again: none");
}

void Groups() {
    std::srand(11);
    World w;
    std::vector<T3> a, b;
    const uint32_t da = w.Mopp(w.Packed(8, 0.1f, 0.05f, a)), db = w.Mopp(w.Packed(8, 0.1f, 0.05f, b));
    std::vector<World::Member> members;
    std::vector<T3> all;
    for (int i = 0; i < 90; ++i) {
        World::Member k;
        k.detail = i % 3 == 0 ? da : i % 3 == 1 ? db : 0;
        k.coarse = {w.BoxShape(0.2f, 0.2f, 0.2f), w.BoxShape(0.2f, 0.2f, 0.2f)};
        if (!k.detail)
            k.coarse = {w.BoxShape(0.2f, 0.3f, 0.2f)};
        const float t = 0.1f * i;
        k.q[0] = 0, k.q[1] = std::sin(t), k.q[2] = 0, k.q[3] = std::cos(t);
        const float at[3] = {(i % 10) * 1.0f, 0, (i / 10) * 1.0f};
        k.at = shapenear::Turned(k.q, at);
        members.push_back(k);
        if (k.detail)
            for (const T3& f : At(i % 3 ? b : a, k.at))
                all.push_back(f);
    }
    const uint32_t e = w.Group(members, w.Data({9, 0x44}, std::vector<uint8_t>(1, 0)), w.Data({0x66}, {0}));
    const uint32_t bits = w.m.New(64);
    for (int i = 0; i < 64; i += 4)
        w.m.Put(bits + i, 0xFFFFFFFFu);
    w.m.Put(e + 0x68, bits);
    Made f(FromMemory{&w.m}, w.Addresses());
    const float at[3] = {4.0f, 0, 3.0f};
    Rounds(f, at, 0.5f, 40);
    // Member 34 is at (4, 3): 34 % 3 = 1: a detail; its neighbours 33 and 35 a metre off.
    std::vector<T3> boxless;
    int boxes = 0, own = 0, theirs = 0;
    nearfaces::Near got = g_near[0];
    got.count = 0;
    for (int i = 0; i < g_near[0].count; ++i) {
        const nearfaces::Face& n = g_near[0].face[i];
        own += n.material == 0x66, theirs += n.material == 0x44, boxes += n.material == 0x44;
        if (n.material == 0x66)
            got.face[got.count++] = n;
    }
    int few = 0, extra = 0;
    const bool same = Same(got, all, &few, &extra);
    char what[160];
    snprintf(what, sizeof(what), "a group: its members' detail shapes once each at their places (%d faces, %d missing, %d not theirs)", own, few, extra);
    Check("G1", same && own > 50 && g_near[0].whole, what);
    const float by[3] = {5.0f, 0, 3.0f};  // member 35: none of its own: the coarse one, with the group's material
    Rounds(f, by, 0.5f, 10);
    boxes = 0;
    for (int i = 0; i < g_near[0].count; ++i)
        boxes += g_near[0].face[i].material == 0x44;
    Check("G2", boxes == 12, "... a member without one: its coarse shape, the group's material");
    // Member 34's parts: 30 of the 34 before it have two parts... counted: one for each third.
    int part = 0;
    for (int i = 0; i < 34; ++i)
        part += i % 3 == 2 ? 1 : 2;
    Rounds(f, at, 0.5f, 5);
    const auto theirs34 = [&] {  // how many of member 34's faces are there
        std::vector<T3> its = At(b, members[34].at);
        int n = 0;
        for (int i = 0; i < g_near[0].count; ++i)
            for (const T3& k : its) {
                float d = 0.0f;
                for (int c = 0; c < 9; ++c)
                    d = std::max(d, std::fabs(g_near[0].face[i].p[c / 3][c % 3] - k.p[c / 3][c % 3]));
                n += d < 1e-4f;
            }
        return n;
    };
    const int had = theirs34(), all34 = g_near[0].count;
    w.m.Put(bits + 4 * (part / 32), ~(1u << (part % 32)));
    Rounds(f, at, 0.5f, 2);
    const bool stays = theirs34() == had && g_near[0].count == all34;
    w.m.Put(bits + 4 * (part / 32), ~(1u << (part % 32)) & ~(1u << ((part + 1) % 32)));
    if ((part + 1) / 32 != part / 32)
        w.m.Put(bits + 4 * ((part + 1) / 32), ~(1u << ((part + 1) % 32)));
    Rounds(f, at, 0.5f, 2);
    Check("G3", stays && had > 50 && theirs34() == 0 && g_near[0].count == all34 - had, "... there while one of its parts is, gone with the last");
}

void Many() {
    std::srand(3);
    World w;
    std::vector<T3> t;
    w.Thing_(kStillV, w.Mopp(w.Packed(40, 0.02f, 0.01f, t)), {}, {Spot(0, 0, 0)}, w.BoxShape(1, 1, 1), 0);
    Made f(FromMemory{&w.m}, w.Addresses());
    const float at[3] = {0.4f, 0, 0.4f};
    Rounds(f, at, 0.4f, 60);
    char what[128];
    const bool same = Same(g_near[0], t);
    snprintf(what, sizeof(what), "more faces than there's room for: the nearest %d, all of them out to %.3f m, and it says so", g_near[0].count, g_near[0].radius);
    Check("M1", same && g_near[0].count == nearfaces::kFacesMost && !g_near[0].whole && g_near[0].radius < 0.4f && g_near[0].radius > 0.15f, what);
    const unsigned serial = g_near[0].serial;
    Rounds(f, at, 0.15f, 1);
    Check("M2", g_near[0].serial == serial || g_near[0].whole, "a smaller reach within them asks for nothing new");
    f.Tell();
}

void TerrainGround() {
    World w;
    // 64 x 64 samples, tiles of 16, a height of i * 100 + j * 30 at 0.005 m; the second tile row with every second sample.
    const uint32_t h = w.m.New(0x160);
    const auto high = [](int x, int z) { return static_cast<uint16_t>(x * 100 + z * 30); };
    std::vector<uint32_t> tiles;
    for (int tz = 0; tz < 4; ++tz)
        for (int tx = 0; tx < 4; ++tx) {
            const int shift = tz == 1 ? 1 : 0;
            std::vector<uint16_t> v(17 * 17);
            for (int j = 0; j < 17; ++j)
                for (int i = 0; i < 17; ++i)
                    v[j * 17 + i] = high(tx * 16 + (i << shift), tz * 16 + (j << shift));
            tiles.push_back(static_cast<uint32_t>(tx * 16) | static_cast<uint32_t>(tz * 16) << 16), tiles.push_back(static_cast<uint32_t>(shift) << 16), tiles.push_back(w.m.Array(v)), tiles.push_back(0);
        }
    w.m.Put(h + 0x64, 4u), w.m.Put(h + 0x68, 4u), w.m.Put(h + 0x70, w.m.Array(tiles)), w.m.Put(h + 0x104, 17u), w.m.F(h + 0x154, {0.005f});
    const uint32_t s = w.Shape(13);
    w.m.Put(s + 0x10, 64u), w.m.Put(s + 0x14, 64u), w.m.F(s + 0x20, {1, 1, 1, 0, 1, 1, 1, 0}), w.m.Put(s + 0x60, h);
    const uint32_t e = w.m.New(0xB0);
    w.m.Put(e, kTerrainV), w.m.Put(e + 0x80, w.Body(s, Spot(-32, 0, -32)));
    w.In(e, 0, 0, 0, 100);
    Made f(FromMemory{&w.m}, w.Addresses());
    float off = 0.0f, up = 1.0f;
    int faces = 0;
    for (const float x : {0.3f, -14.2f, 9.7f}) {
        const float z = -4.6f, y = ((x + 32) * 100 + (z + 32) * 30) * 0.005f, at[3] = {x, y + 0.05f, z};
        Rounds(f, at, 0.4f, 5);
        faces += g_near[0].count;
        for (int i = 0; i < g_near[0].count; ++i) {
            up = std::min(up, g_near[0].face[i].n[1]);
            for (const auto& c : g_near[0].face[i].p)
                off = std::max(off, std::fabs(c[1] - static_cast<float>(high(static_cast<int>(std::lround(c[0] + 32)) & ~1, static_cast<int>(std::lround(c[2] + 32)) & ~1)) * 0.005f));
        }
    }
    char what[128];
    snprintf(what, sizeof(what), "the terrain's squares round a hand: %d faces, every corner %.5f m off its height, all up", faces, off);
    Check("T1", faces >= 6 && off < 1e-4f && up > 0.5f && g_near[0].face[0].what == ground::kTerrain, what);
}

// ---- what a review of 2026-12-23 found, each as it was met ----
struct FromSlow {  // a memory whose every read takes half a microsecond, and nothing else any time
    Memory* m;
    double* us;
    bool operator()(uint32_t at, void* out, size_t n) const { return *us += 0.5, m->Read(at, out, n); }
    double Us() const { return *us; }
};
void Again() {
    char what[256];
    {
        // Over 4 MB of shapes known, he walks away from them, and another level comes: its boxes, each of its own width, have no other's.
        std::srand(21);
        World w;
        for (int i = 0; i < 17; ++i) {
            std::vector<T3> t;
            w.Thing_(kStillV, w.Mopp(w.Packed(60, 0.02f, 0.01f, t)), {}, {Spot(0, 0.1f * i, 0)}, w.BoxShape(1, 1, 1), 0);
        }
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {0.5f, 0.5f, 0.5f}, away[3] = {50, 0, 0};
        for (int i = 0; i < 4000 && (i < 20 || f.Tell().waiting); ++i)
            Rounds(f, at, 0.3f, 1);
        const size_t had = f.Tell().bytes;
        Rounds(f, away, 0.3f, 10);
        const size_t left = f.Tell().bytes;
        const uint32_t cell = w.lists + 0x4B820 + 0x120;
        int wrong = 0, faces = 0;
        size_t most = 0;
        for (int load = 0; load < 6; ++load) {
            w.m.Put(w.at, 0u);
            Rounds(f, at, 0.3f, 1);
            w.many = 0, w.chunk.clear(), w.m.Put(cell + 0x800, 0u);
            for (int i = 0; i < 70; ++i) {
                const float r = 0.05f + 0.002f * i + 0.0003f * load;
                w.Thing_(kStillV, 0, {}, {Spot(i * 1.0f, 0, 0)}, w.BoxShape(r, r, r), 0, 0.5f);
            }
            for (int i = 0; i < 5; ++i) {
                std::vector<T3> t;
                w.Thing_(kStillV, w.Mopp(w.Packed(60, 0.02f, 0.01f, t)), {}, {Spot(0, 1.2f + 0.1f * i, 0)}, w.BoxShape(1, 1, 1), 0);
            }
            w.m.Put(w.at, w.world);
            for (int i = 0; i < 70; ++i) {
                const float by[3] = {i * 1.0f, 0, 0}, r = 0.05f + 0.002f * i + 0.0003f * load;
                Rounds(f, by, 0.4f, 6);
                for (int k = 0; k < g_near[0].count; ++k, ++faces)
                    for (const float(&p)[3] : g_near[0].face[k].p)
                        wrong += std::fabs(std::fabs(p[1]) - r) > 1e-4f;
            }
            most = std::max(most, f.Tell().bytes);
        }
        snprintf(what, sizeof(what), "six other levels after %.1f MB of shapes (%.1f once he's away): %d corners of %d boxes' faces another shape's; %.1f MB counted at the most", had / 1048576.0, left / 1048576.0, wrong, faces, most / 1048576.0);
        Check("A1", had > (4u << 20) && left < had && !wrong && faces > 2000 && most > (1u << 19) && most < (3u << 20), what);
    }
    {
        // A box that comes at 1 m/s to a hand that holds still.
        World w;
        const uint32_t e = w.Thing_(kMovingV, 0, {}, {Spot(1.4f, 0, 0)}, w.BoxShape(0.2f, 0.2f, 0.2f), 0, 0.4f), places = *reinterpret_cast<uint32_t*>(&w.m.b[e + 0x88 - Memory::kFrom]);
        const uint32_t ball = w.slot[e] - 0x400;
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {0, 0, 0};
        Rounds(f, at, 0.4f, 10);
        const int before = g_near[0].count;
        float first = -1.0f, off = 0.0f;
        for (int k = 0; k < 80; ++k) {
            const float x = 1.4f - k / 72.0f;
            w.PutPlace(places, Spot(x, 0, 0)), w.m.F(ball, {x, 0, 0, 0.4f});
            Rounds(f, at, 0.4f, 1);
            if (g_near[0].count && first < 0.0f)
                first = x - 0.2f;
            float lo = 1e9f;
            for (int i = 0; i < g_near[0].count; ++i)
                for (const float(&p)[3] : g_near[0].face[i].p)
                    lo = std::min(lo, p[0]);
            if (g_near[0].count)
                off = std::max(off, std::fabs(lo - (x - 0.2f)));
        }
        snprintf(what, sizeof(what), "a box comes to a hand that holds still: its faces from %.2f m off on, at most %.4f m from where it is", first, off);
        Check("A2", !before && first > 0.40f && off < 1e-3f, what);
    }
    {
        // The hand on a member of a group of 901; another thing's shape near by, still waiting to be decoded, is gone.
        std::srand(5);
        World w;
        std::vector<T3> a, b, c;
        const uint32_t da = w.Mopp(w.Packed(8, 0.1f, 0.05f, a)), gone = w.Packed(60, 0.02f, 0.01f, b), its = w.Packed(8, 0.1f, 0.05f, c), other = w.Mopp(its);
        std::vector<World::Member> members;
        for (int i = 0; i < 901; ++i) {
            World::Member k;
            k.detail = i == 5 ? other : da, k.coarse = {w.BoxShape(0.2f, 0.2f, 0.2f)};
            const float q[4] = {0, 0, 0, 1}, at[3] = {(i % 30) * 1.0f, 0, (i / 30) * 1.0f};
            std::memcpy(k.q, q, sizeof(q)), k.at = shapenear::Turned(q, at);
            members.push_back(k);
        }
        const uint32_t e = w.Group(members, w.Data({9, 0x44}, {0}), w.Data({0x66}, {0})), bits = w.m.New(128);
        for (int i = 0; i < 128; i += 4)
            w.m.Put(bits + i, 0xFFFFFFFFu);
        w.m.Put(e + 0x68, bits);
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {4.4f, 0, 0.4f};
        for (int i = 0; i < 5000 && (i < 50 || f.Tell().waiting); ++i)
            Rounds(f, at, 0.4f, 1);
        const int had = g_near[0].count;
        const bool sure = Rounds(f, at, 0.4f, 1) != 0;
        w.Thing_(kStillV, w.Mopp(gone), {}, {Spot(5.6f, 0, 0.4f)}, w.BoxShape(0.1f, 0.1f, 0.1f), 0, 1.5f);
        int least = had, no = 0;
        for (int i = 0; i < 4; ++i)
            no += !Rounds(f, at, 0.4f, 1), least = std::min(least, g_near[0].count);
        // (its chunks' memory: another's words)
        const uint32_t chunks = *reinterpret_cast<uint32_t*>(&w.m.b[gone + 0x78 - Memory::kFrom]), many = *reinterpret_cast<uint32_t*>(&w.m.b[gone + 0x7C - Memory::kFrom]);
        for (uint32_t i = 0; i < many; ++i)
            w.m.Put(chunks + 80 * i + 0x14, 0u);
        w.m.Put(gone + 0x90, 0.5f);
        for (int i = 0; i < 400; ++i)
            no += !Rounds(f, at, 0.4f, 1), least = std::min(least, g_near[0].count);
        snprintf(what, sizeof(what), "another thing's shape gone as it's decoded: of the hand's %d faces %d there all the while, %d calls it was its rays'", had, least, no);
        Check("A3", sure && had > 50 && least == had && !no, what);
        // One of the group's own, 60 cm off, is another shape now (one more thing comes that has it): the whole group is built anew, and the hand's faces stay all the while.
        w.m.F(its + 0xA0, {-0.5f});
        w.Thing_(kStillV, w.Mopp(its), {}, {Spot(4.4f, 1.5f, 0.4f)}, w.BoxShape(0.1f, 0.1f, 0.1f), 0, 1.0f);
        int anew = 0;
        no = 0;
        for (int i = 0; i < 600; ++i)
            no += !Rounds(f, at, 0.4f, 1), least = std::min(least, g_near[0].count);
        for (const auto& t : f.Things())
            anew += t->at == e ? t->redone : 0;
        snprintf(what, sizeof(what), "... one of the group's own another now: built anew %d times, %d of the hand's faces there all the while, %d calls its rays'", anew, least, no);
        Check("A3", least == had && anew == 1 && !no, what);
    }
    {
        // A shape where another was that things still have: they, and no others, are built anew; not one call without faces.
        World w;
        const uint32_t s = w.BoxShape(0.2f, 0.2f, 0.2f), l = w.Mopp(s), e = w.Thing_(kStillV, 0, {}, {Spot(0, 0, 0)}, l, 0);
        (void)e;
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {0, 0, 0};
        Rounds(f, at, 0.5f, 5);
        w.m.F(s + 0x20, {0.3f, 0.3f, 0.3f, 0});
        w.Thing_(kStillV, 0, {}, {Spot(3, 0, 0)}, w.Mopp(s), 0, 2.5f);  // (another comes that has it: the change is seen)
        int least = 99;
        for (int i = 0; i < 20; ++i)
            Rounds(f, at, 0.5f, 1), least = std::min(least, g_near[0].count);
        float hi = 0.0f;
        for (int i = 0; i < g_near[0].count; ++i)
            for (const float(&p)[3] : g_near[0].face[i].p)
                hi = std::max(hi, p[0]);
        snprintf(what, sizeof(what), "another shape at the address of one a thing has: %d faces at the least, %.2f m wide at last", least, hi);
        Check("A4", least == 12 && std::fabs(hi - 0.3f) < 1e-5f, what);
    }
    {
        // A hand that asks again 20 m on: nothing is said to be known before it was looked for there.
        World w;
        w.Thing_(kStillV, 0, {}, {Spot(20, 0, 0)}, w.BoxShape(0.2f, 0.2f, 0.2f), 0, 0.4f);
        for (int i = 0; i < 3000; ++i)
            w.Thing_(kStillV, 0, {}, {Spot(100.0f + i, 0, 0)}, 0, 0, 0.4f);
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {0, 0, 0}, on[3] = {20.3f, 0, 0};
        const bool here = Rounds(f, at, 0.4f, 60) != 0;
        int no = 0, lies = 0;
        for (int i = 0; i < 60; ++i) {
            const bool ok = Rounds(f, on, 0.4f, 1) != 0;
            no += !ok, lies += ok && !g_near[0].count;
        }
        snprintf(what, sizeof(what), "asked for again 20 m on, among 3000 things: its rays' for %d calls, given to faces with none there for %d", no, lies);
        Check("A5", here && no > 0 && no < 40 && !lies && g_near[0].count == 12, what);
    }
    {
        // A group's member of a kind not known: near it the hand is its rays', a metre from it not.
        World w;
        std::vector<World::Member> members;
        for (int i = 0; i < 6; ++i) {
            World::Member k;
            k.detail = i == 3 ? w.Shape(3) : 0, k.coarse = {w.BoxShape(0.2f, 0.2f, 0.2f)};
            const float q[4] = {0, 0, 0, 1}, at[3] = {i * 1.5f, 0, 0};
            std::memcpy(k.q, q, sizeof(q)), k.at = shapenear::Turned(q, at);
            members.push_back(k);
        }
        w.Group(members, w.Data({9, 0x44}, {0}), w.Data({0x66}, {0}));
        Made f(FromMemory{&w.m}, w.Addresses());
        const float by[3] = {4.5f, 0.3f, 0}, from[3] = {2.9f, 0.3f, 0};
        const bool is = Rounds(f, from, 0.4f, 60) != 0;
        const int faces = g_near[0].count;
        const bool at = Rounds(f, by, 0.4f, 60) != 0, back = Rounds(f, from, 0.4f, 20) != 0;
        snprintf(what, sizeof(what), "a member of a kind that can't be read: near it the hand is its rays' (Round: false), by the next member it has its faces (%d: %d, %d, %d: %s)", faces, is, at, back, f.At(0).why);
        Check("A6", is && faces >= 10 && !at && back, what);
    }
    {
        // Each read half a microsecond and thirty things near: looking again takes the time there is, and all are built all the same.
        World w;
        double us = 0.0;
        for (int i = 0; i < 40; ++i)
            w.Thing_(kStillV, 0, {}, {Spot(0.02f * i, 0, 0)}, w.BoxShape(0.05f, 0.05f, 0.05f), 0, 0.3f);
        Finder<FromSlow> f(FromSlow{&w.m, &us}, w.Addresses());
        const float mid[3] = {0.3f, 0, 0};
        int k = 0;
        for (; k < 3000 && !(g_near[1].count == 40 * 12 && f.Tell().waiting == 0); ++k)
            f.Round(1, kNone, mid, 0.5f, g_near[1], 0);
        std::vector<T3> t;
        w.Thing_(kStillV, w.Packed(8, 0.05f, 0.01f, t), {}, {Spot(0.3f, 0.3f, 0)}, w.BoxShape(1, 1, 1), 0, 1.0f);
        int j = 0;
        for (; j < 3000 && g_near[1].count <= 40 * 12; ++j)
            f.Round(1, kNone, mid, 0.5f, g_near[1], 0);
        snprintf(what, sizeof(what), "slow reads and forty things near: all there after %d calls, a new one's faces %d calls after it came", k, j);
        Check("A7", k < 300 && j < 100, what);
    }
    {
        // A box shape as the last of its memory: another takes it, and it's the same shape still.
        World w;
        w.Thing_(kStillV, 0, {}, {Spot(0, 0, 0)}, w.BoxShape(0.1f, 0.1f, 0.1f), 0);
        const uint32_t e = w.Thing_(kStillV, 0, {}, {Spot(0.3f, 0, 0)}, 0, 0), body = *reinterpret_cast<uint32_t*>(&w.m.b[e + 0xA0 - Memory::kFrom]);
        w.m.b.resize((w.m.b.size() + 0xFFF) / 0x1000 * 0x1000);
        const uint32_t s = Memory::kFrom + static_cast<uint32_t>(w.m.b.size());
        w.m.b.resize(w.m.b.size() + 0x40);
        w.m.Put(s + 4, 0x00010001u), w.m.Put(s + 12, 4u), w.m.F(s + 0x20, {0.1f, 0.1f, 0.1f, 0}), w.m.Put(body + 0x10, s);
        Decoder<FromMemory> d(FromMemory{&w.m});
        uint32_t a[48], b[48];
        const bool one = d.Words(s, a);
        w.m.Put(s + 4, 0x00010002u);
        const bool two = d.Words(s, b);
        Check("A8", one && two && !std::memcmp(a, b, sizeof(a)), "a shape at the end of its memory: who has it isn't part of what it is");
    }
    {
        // A shape whose memory isn't there as its thing is built, and is a little later.
        World w;
        w.m.New(0x1000);
        const uint32_t s = w.BoxShape(0.2f, 0.2f, 0.2f);
        w.m.New(0x1000);
        w.Thing_(kStillV, 0, {}, {Spot(0, 0, 0)}, s, 0, 0.4f);
        w.m.shut.insert(s >> 12), w.m.shut.insert((s + 0xFF) >> 12);
        Made f(FromMemory{&w.m}, w.Addresses());
        const float at[3] = {0, 0, 0};
        const bool without = Rounds(f, at, 0.5f, 30) != 0;
        w.m.shut.clear();
        int k = 0;
        while (k < 1000 && !Rounds(f, at, 0.5f, 1))
            ++k;
        snprintf(what, sizeof(what), "a shape not to be read as its thing is built: the hand is its rays'; read %d calls after it's there again", k);
        Check("A9", !without && k < 200 && g_near[0].count == 12, what);
    }
}

// The mod's own shapes as faces against the rays they stop as they are (solidprops.h), each kind.
float ByFaces(const std::vector<Tri>& t, const float* from, const float* way) {
    float best = 2.0f;
    for (const Tri& k : t) {
        nearfaces::Face f;
        std::memcpy(f.p, k.p, sizeof(k.p));
        nearfaces::WayOut(f);
        f.sheet = k.behind == kSheet;
        const float to[3] = {from[0] + way[0], from[1] + way[1], from[2] + way[2]};
        float s;
        if (nearfaces::Through(f, from, to, &s))
            best = std::min(best, s);
    }
    return best;
}
void OwnShapes() {
    std::srand(5);
    static const char* const kNames[] = {"", "boxes", "panels", "barrels", "heaps"};
    for (int kind = 1; kind <= 4; ++kind) {
        int rays = 0, near5 = 0, near20 = 0, parts = 0, one = 0;
        size_t most = 0;
        for (const solidprops::data::Part& p : solidprops::data::kParts) {
            if (p.kind != kind || (kind == 1 && std::rand() % 8))
                continue;
            ++parts;
            std::vector<Tri> t;
            for (int c = 0; c < shapeprops::Clusters(p); ++c)
                shapeprops::Make(p, c, t);
            most = std::max(most, t.size());
            const solidprops::Box3 b = solidprops::BoxOf(p);
            for (int k = 0; k < 40; ++k) {
                float from[3], way[3], to[3];
                for (int i = 0; i < 3; ++i) {
                    const float s = b.hi[i] - b.lo[i];
                    from[i] = Rand(b.lo[i] - s, b.hi[i] + s), to[i] = Rand(b.lo[i], b.hi[i]);
                }
                if (from[1] < b.hi[1] + 0.02f)
                    from[1] = b.hi[1] + 0.02f;
                for (int i = 0; i < 3; ++i)
                    way[i] = (to[i] - from[i]) * 1.5f;
                solidprops::Met m;
                solidprops::Meet(p, from, way, m);
                const float f = ByFaces(t, from, way), l = std::sqrt(nearfaces::Dot(way, way));
                if (m.along > 1.0f && f > 1.0f)
                    continue;
                ++rays;
                if ((m.along > 1.0f) != (f > 1.0f)) {
                    ++one;
                    continue;
                }
                near5 += std::fabs(m.along - f) * l < 0.005f, near20 += std::fabs(m.along - f) * l < 0.02f;
            }
        }
        char what[192];
        snprintf(what, sizeof(what), "%s of the mod's own as faces: %d shapes (%zu faces the most), %d rays that met one: %.1f %% within 5 mm, %.1f %% within 2 cm, %d met one way only", kNames[kind], parts, most, rays,
                 100.0 * near5 / std::max(rays, 1), 100.0 * near20 / std::max(rays, 1), one);
        Check("O1", rays > 100 && one * 25 < rays && (kind == 4 ? near20 * 100 > rays * 80 : near5 * 100 > rays * 97), what);
    }
    // In a hand's faces, with a thing of the game's; gone when it's not given any more.
    World w;
    w.Thing_(kStillV, 0, {}, {Spot(0, 0, 0)}, w.BoxShape(0.2f, 0.1f, 0.2f), 0);
    Made f(FromMemory{&w.m}, w.Addresses());
    int box = 0;
    while (solidprops::data::kParts[box].kind != solidprops::kBox || solidprops::BoxOf(solidprops::data::kParts[box]).hi[0] > 0.3f)
        ++box;
    Made::Given g[2];
    g[0].id = 0x123450010000ull, g[0].kind = box, g[0].at = Spot(0.1f, 0.2f, 0);
    const float at[3] = {0, 0.1f, 0};
    Rounds(f, at, 0.5f, 5);
    const int alone = g_near[0].count;
    for (int i = 0; i < 5; ++i)
        f.Props(g, 1, shapeprops::Of), Rounds(f, at, 0.5f, 1);
    const int both = g_near[0].count;
    const unsigned serial = g_near[0].serial;
    for (int i = 0; i < 5; ++i)
        f.Props(g, 1, shapeprops::Of), Rounds(f, at, 0.5f, 1);
    const bool still = g_near[0].serial == serial;
    f.Props(nullptr, 0, shapeprops::Of), Rounds(f, at, 0.5f, 1);
    char what[128];
    snprintf(what, sizeof(what), "one of them beside a thing of the game's: %d faces, %d with it, %d once it's gone", alone, both, g_near[0].count);
    Check("O2", alone == 12 && both > 12 && still && g_near[0].count == 12, what);
}

// He crawls through a crate the game's physics doesn't know (filmed 2026-12-24): it isn't there for his hands while he's in it himself.
void HeIsInIt() {
    int box = 0, heap = 0;
    while (solidprops::data::kParts[box].kind != solidprops::kBox || solidprops::BoxOf(solidprops::data::kParts[box]).hi[0] < 0.25f || solidprops::BoxOf(solidprops::data::kParts[box]).hi[1] < 0.2f)
        ++box;
    while (solidprops::data::kParts[heap].kind != solidprops::kHeights)
        ++heap;
    // Turned 40 degrees, twice its size, far out in the world.
    const float c = std::cos(0.7f) * 2.0f, s = std::sin(0.7f) * 2.0f, at[3] = {1255.6f, 66.9f, -836.4f};
    solidprops::Place place;
    const float rows[12] = {c, 0, s, 0, 2.0f, 0, -s, 0, c, at[0], at[1], at[2]};
    std::memcpy(place.m, rows, sizeof(rows));
    solidprops::Thing t;
    t.of = 0x12345, t.part = static_cast<uint16_t>(box);
    solidprops::Put(t, place);
    const auto world = [&](const solidprops::Thing& of, float x, float y, float z, float* w) {
        for (int i = 0; i < 3; ++i)
            w[i] = of.place.m[9 + i] + x * of.place.m[i] + y * of.place.m[3 + i] + z * of.place.m[6 + i];
    };
    const solidprops::Box3& b = t.own;
    const float mid[3] = {0.5f * (b.lo[0] + b.hi[0]), 0.5f * (b.lo[1] + b.hi[1]), 0.5f * (b.lo[2] + b.hi[2])}, deep = b.hi[2] - b.lo[2];
    char what[224];
    // Through it along its z, the hand so far ahead: it goes at the shoulder's way in, and is there again as he's through. In its own numbers (half a metre each).
    for (int way = 0; way < 3; ++way) {  // 0: the hand ahead of him; 1: he stops just out of it, the hand behind him in it; 2: past its side, two centimetres off
        shapeprops::In in;
        shapeprops::Him him;
        him.have[0] = true;
        int early = 0, late = 0, wrong = 0, anew = 0, pictures = 0;
        unsigned long long now = 1000, back = 0, out = 0;
        for (float z = b.lo[2] - 0.6f; z < b.hi[2] + 0.6f; ++pictures) {
            const float x = way == 2 ? b.hi[0] + 0.01f : mid[0], hand = way == 1 ? -0.12f : 0.17f;
            world(t, x, mid[1], z, him.shoulder[0]), world(t, x, mid[1], z + hand, him.palm[0]);
            const bool he = z > b.lo[2] && z < b.hi[2] && way != 2, gone = in.Is(7, t, him, now);
            const bool sure = std::fabs(z - b.lo[2]) > 0.02f && std::fabs(z - b.hi[2]) > 0.02f;  // (at its sides either is right)
            early += sure && z < b.lo[2] && gone, late += sure && he && !gone, wrong += way == 2 && gone;
            if (z > b.hi[2] && !out)
                out = now;
            if (out && !gone && !back)
                back = now;
            anew += in.Anew(0), anew += 100 * in.Anew(1);
            now += 14;
            if (way != 1 || z < b.hi[2] + 0.03f)
                z += 0.5f * 0.5f * 0.014f;
            else if (now > out + 3000)
                break;
        }
        snprintf(what, sizeof(what), "%s: %d pictures, there for his hand while he's in it %d, gone before or beside it %d and %d; there again %llu ms after he's out, the hand begun anew %d times",
                 way == 0 ? "he crawls through a crate, his hand ahead" : way == 1 ? "... and stops just past it, his hand behind him in it" : "... past its side", pictures, late, early, wrong, back - out, anew);
        Check("O3", way == 2 ? !wrong && !early && !anew : !early && !late && (way == 0 ? anew == 0 && back - out < 400 : anew == 1 && back - out >= shapeprops::kOutForMs - 100 && back - out < shapeprops::kOutForMs + 100), what);
    }
    (void)deep;
    // Over a heap he isn't in it, in it he is.
    solidprops::Thing h;
    h.of = 0x54321, h.part = static_cast<uint16_t>(heap);
    solidprops::Put(h, solidprops::Place{});
    int over = 0, under = 0, of = 0;
    for (int i = 0; i < 400; ++i) {
        const float x = Rand(h.own.lo[0], h.own.hi[0]), z = Rand(h.own.lo[2], h.own.hi[2]);
        float top;
        if (!solidprops::HeightAt(solidprops::data::kParts[heap], h.own, x, z, top) || top < h.own.lo[1] + 0.06f || top > h.own.hi[1] - 0.04f)
            continue;
        float w[3];
        ++of;
        world(h, x, top + 0.02f, z, w), over += solidprops::Holds(h, w, 0.0f);
        world(h, x, top - 0.02f, z, w), under += solidprops::Holds(h, w, 0.0f);
    }
    snprintf(what, sizeof(what), "a heap at %d places: two centimetres over its top in it %d times, under it %d", of, over, under);
    Check("O3", of > 40 && !over && under > of * 9 / 10, what);
}

// ---- a piece of the game's own memory ----
struct Snap {
    std::unordered_map<uint32_t, std::vector<uint8_t>> page;
    HANDLE from = nullptr;
    unsigned reads = 0;
    bool Read(uint32_t at, void* out, size_t n) {
        ++reads;
        uint8_t* o = static_cast<uint8_t*>(out);
        while (n) {
            const uint32_t p = at >> 12, in = at & 0xFFF;
            const size_t k = std::min<size_t>(n, 0x1000 - in);
            auto f = page.find(p);
            if (f == page.end() || from) {
                if (!from)
                    return false;
                std::vector<uint8_t> b(0x1000);
                SIZE_T got = 0;
                if (!ReadProcessMemory(from, reinterpret_cast<const void*>(static_cast<uintptr_t>(p << 12)), b.data(), b.size(), &got) || got != b.size())
                    return false;
                f = page.insert_or_assign(p, std::move(b)).first;
            }
            std::memcpy(o, f->second.data() + in, k);
            o += k, at += static_cast<uint32_t>(k), n -= k;
        }
        return true;
    }
    bool Save(const char* file) const {
        FILE* f = std::fopen(file, "wb");
        if (!f)
            return false;
        for (const auto& [p, b] : page)
            std::fwrite(&p, 4, 1, f), std::fwrite(b.data(), 1, b.size(), f);
        std::fclose(f);
        return true;
    }
    bool Load(const char* file) {
        FILE* f = std::fopen(file, "rb");
        if (!f)
            return false;
        uint32_t p;
        while (std::fread(&p, 4, 1, f) == 1) {
            std::vector<uint8_t> b(0x1000);
            if (std::fread(b.data(), 1, b.size(), f) != b.size())
                break;
            page[p] = std::move(b);
        }
        std::fclose(f);
        return true;
    }
};
struct FromSnap {
    Snap* s;
    bool operator()(uint32_t at, void* out, size_t n) const { return s->Read(at, out, n); }
    double Us() const { return s->from ? Now() * 0.01 : Now(); }  // (from outside a read is many times as long)
};
Where GamesOwn() {  // the build of 2026-12-10, which the pieces are of
    const auto now = [](uint32_t old) { return gamebuild::MapVa(gamebuild::kUpdate1210, old); };
    Where w;
    w.world = now(0x023813A0), w.terrain = now(0x02082470), w.still = now(0x02082810), w.group = now(0x020842D8), w.moving = now(0x020841B8), w.breakable = now(0x020810B8);
    return w;
}
void Tell(Finder<FromSnap>& f) {
    const auto& t = f.Tell();
    std::printf("     %d faces of %d things, whole %d, out to %.3f; known %d things, %d pieces, %d shapes, %zu bytes, %d waiting; %.1f us a time, %.0f the most\n", g_near[0].count, f.At(0).things, g_near[0].whole, g_near[0].radius,
                t.things, t.pieces, t.meshes, t.bytes, t.waiting, t.rounds ? t.us / t.rounds : 0.0, t.most);
    std::printf("     the longest: looking again %.0f, the lists %.0f, building %.0f, the queue %.0f, a cluster %.0f, gathering %.0f us\n", t.part[0], t.part[1], t.part[2], t.part[3], t.part[4], t.part[5]);
    for (const Unread& u : f.Unreads())
        std::printf("     not read: kind %u vtable %08X of %08X (%d) part %d, %u times\n", u.type, u.vtable, u.entity, u.kind, u.part, u.times);
    for (const Unread& u : f.Strangers())
        std::printf("     not known: vtable %08X, %u times\n", u.vtable, u.times);
}

int Live(int argc, char** argv) {
    if (argc < 6)
        return 1;
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    static Snap s;
    s.from = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, static_cast<DWORD>(std::atoi(argv[2])));
    if (!s.from) {
        std::printf("not to be opened: %lu\n", GetLastError());
        return 1;
    }
    const float at[3] = {static_cast<float>(std::atof(argv[3])), static_cast<float>(std::atof(argv[4])), static_cast<float>(std::atof(argv[5]))};
    const float r = argc > 6 ? static_cast<float>(std::atof(argv[6])) : 0.4f;
    const int org[3] = {static_cast<int>(at[0]), static_cast<int>(at[1]), static_cast<int>(at[2])};
    const float mid[3] = {at[0] - org[0], at[1] - org[1], at[2] - org[2]};
    static Finder<FromSnap> f(FromSnap{&s}, GamesOwn());
    int k = 0;
    for (; k < 4000; ++k) {
        f.Round(0, org, mid, r, g_near[0], 0);
        if (k > 40 && g_near[0].whole && !f.Tell().waiting)
            break;
    }
    std::printf("%d calls\n", k);
    Tell(f);
    std::map<std::string, int> kinds;
    for (int i = 0; i < g_near[0].count; ++i) {
        char b[80];
        snprintf(b, sizeof(b), "%08X what %d material %d sheet %d", g_near[0].face[i].thing, g_near[0].face[i].what, g_near[0].face[i].material, g_near[0].face[i].sheet);
        ++kinds[b];
    }
    for (const auto& [b, n] : kinds)
        std::printf("     %4d %s\n", n, b.c_str());
    if (argc > 7)
        std::printf("kept %zu pages: %d\n", s.page.size(), s.Save(argv[7]));
    return 0;
}

int Places_(int argc, char** argv) {
    if (argc < 4)
        return 1;
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    static Snap s;
    const bool kept = std::strstr(argv[2], ".snap") != nullptr;
    if (kept ? !s.Load(argv[2]) : !(s.from = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, static_cast<DWORD>(std::atoi(argv[2])))))
        return 1;
    FILE* file = std::fopen(argv[3], "r");
    if (!file)
        return 1;
    static Finder<FromSnap> f(FromSnap{&s}, GamesOwn());
    float at[3];
    int material, n = 0, five = 0, same = 0;
    while (std::fscanf(file, "%f %f %f %d", at, at + 1, at + 2, &material) == 4) {
        const int org[3] = {static_cast<int>(at[0]), static_cast<int>(at[1]), static_cast<int>(at[2])};
        const float mid[3] = {at[0] - org[0], at[1] - org[1], at[2] - org[2]};
        for (int k = 0; k < 1000 && !(k > 20 && g_near[0].whole && !f.Tell().waiting); ++k)
            f.Round(0, org, mid, 0.4f, g_near[0], 0);
        const auto h = f.Nearest(at, 0.3f);
        ++n, five += h.off < 0.01f, same += h.off < 0.01f && h.material == material;
        std::printf("%.2f %.2f %.2f: %.1f cm from kind %d %08X part %d shape %u material %d (the ray's %d)%s\n", at[0], at[1], at[2], h.off * 100.0f, h.kind, h.entity, h.part, h.type, h.material, material, g_near[0].whole ? "" : " NOT WHOLE");
    }
    std::printf("%d places, %d within 1 cm (the log's own step), %d of them of the same material\n", n, five, same);
    Tell(f);
    return 0;
}

void Pieces() {
    WIN32_FIND_DATAA d;
    const HANDLE h = FindFirstFileA("build\\shapenear\\*.snap", &d);
    if (h == INVALID_HANDLE_VALUE) {
        std::printf("skip S1: no piece of the game's memory here (build\\shapenear\\*.snap)\n");
        ++g_skipped;
        return;
    }
    do {
        const std::string snap = std::string("build\\shapenear\\") + d.cFileName, tri = snap.substr(0, snap.size() - 5) + ".tri";
        FILE* file = std::fopen(tri.c_str(), "rb");
        if (!file) {
            std::printf("skip S1: %s has no faces beside it\n", snap.c_str());
            ++g_skipped;
            continue;
        }
        float head[4];
        std::vector<T3> all;
        if (std::fread(head, 4, 4, file) == 4)
            for (T3 t; std::fread(&t, sizeof(t), 1, file) == 1;)
                all.push_back(t);
        std::fclose(file);
        Snap s;
        s.Load(snap.c_str());
        auto f = std::make_unique<Finder<FromSnap>>(FromSnap{&s}, GamesOwn());
        const int org[3] = {static_cast<int>(head[0]), static_cast<int>(head[1]), static_cast<int>(head[2])};
        const float mid[3] = {head[0] - org[0], head[1] - org[1], head[2] - org[2]};
        int k = 0;
        for (; k < 2000 && !(k > 40 && g_near[0].whole && !f->Tell().waiting); ++k)
            f->Round(0, org, mid, head[3], g_near[0], 0);
        int few = 0, extra = 0;
        const bool same = Same(g_near[0], all, &few, &extra);
        const double most = f->Tell().most;
        Tell(*f);
        // A hand going round there: what a time costs.
        f->Rest();
        const double was = f->Tell().us;
        const unsigned rounds = f->Tell().rounds, gathers = f->Tell().gathers;
        std::vector<double> times;
        for (int i = 0; i < 2000; ++i) {
            const float t = i / 72.0f, a[3] = {mid[0] + 0.12f * std::sin(t * 2.1f), mid[1] + 0.1f * std::sin(t * 1.3f), mid[2] + 0.12f * std::cos(t * 1.7f)};
            const double from1 = Now();
            f->Round(0, org, a, 0.45f, g_near[0], 0);
            times.push_back(Now() - from1);
        }
        std::sort(times.begin(), times.end());
        std::printf("     a hand going round: half of the calls under %.1f us, 95 of 100 under %.0f, 99 under %.0f, 998 of 1000 under %.0f\n", times[1000], times[1900], times[1980], times[1996]);
        const auto& t = f->Tell();
        double from = Now();
        for (int i = 0; i < 200; ++i)
            nearfaces::Join(g_near[0]);
        const double join = (Now() - from) / 200;
        from = Now();
        for (int i = 0; i < 200; ++i) {
            const float a[3] = {mid[0] + (i & 1 ? 0.12f : 0.0f), mid[1], mid[2]};
            f->Round(0, org, a, 0.45f, g_near[0], 0);
        }
        std::printf("     gathered anew each time: %.1f us, %.1f of it joining (%d faces)\n", (Now() - from) / 200, join, g_near[0].count);
        char what[256];
        snprintf(what, sizeof(what), "%s: %d faces against another reader's %zu: %d missing, %d not there; known after %d calls, the longest %.0f us; then %.1f us a time (%.0f the most), gathered %u of %u times", d.cFileName,
                 g_near[0].count, all.size(), few, extra, k, most, (t.us - was) / (t.rounds - rounds), t.most, t.gathers - gathers, t.rounds - rounds);
        Check("S1", same && !all.empty(), what);
        Tell(*f);
    } while (FindNextFileA(h, &d));
    FindClose(h);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "live"))
        return Live(argc, argv);
    if (argc > 1 && !std::strcmp(argv[1], "at"))
        return Places_(argc, argv);
    Words();
    Kinds();
    Meshes();
    Parts();
    Groups();
    Many();
    TerrainGround();
    Again();
    OwnShapes();
    HeIsInIt();
    Pieces();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
