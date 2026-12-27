#pragma once
// What stops a gun or a hand must be SEEN (weapon.txt "seenplaces 0/1 [log]", 1 without a line; docs/research/solid-world.md, "What isn't drawn doesn't stop").
// The rule for every level: what nobody can see holds neither the gun nor a hand. src/unseenwall.h knows the walls whose material or name says so;
// this is for all the others: where a ray of the solid world met a mesh of the level, the drawn world's own depth is asked whether anything is drawn there.
// Pure, header only: src/seenplacesrun.cpp runs it, src/seenplacesdraw.cpp asks the depth (a compute shader, the counts read back frames later, never waited for),
// tools/seenplacestest.cpp both, in a made-up world.
//
// A face met is a PLANE of a thing (its entity, its normal, how far along it), and on it a net of CELLS of 8 cm, 2.5 m across. Each picture of each eye looks at the
// cells round the places met, 8 by 8 of them on up to kPatches planes: 64 places over 12 cm round each cell's middle, another choice of them every time. Each place is
//   drawn    something drawn within 5 cm before the plane or 3 cm behind it (kNear, kNearBehind; a floor's 1 cm, kFloorBehind) and no further to the side than kAside:
//            the wall is seen;
//   nothing  what's drawn there is further behind than that, seen THROUGH the plane;
//   hidden   something nearer is in the way: the player's own gun and hands (the first person's mark in the stencil), a table, a man;
//   or outside the picture, or the plane seen from behind or along its face: nothing is known.
// A cell with one place drawn stops, at once. A cell where kLooks looks in a row (three pictures of both eyes) saw nothing at kNothing of the 64 places or more, none
// drawn, doesn't: remembered, and looked at again whenever something's near it (one place drawn there: it stops again; the second time for good). Everything else stops
// as before: what's outside the view, what's hidden, what hasn't been looked at yet.
//
// WHAT'S STRAIGHT BEHIND a place is asked too, not what the eye happens to see through it (level ground past a wall is seen through it close by, and there's nothing behind
// it all the same): from 16 of the places a line goes straight in behind the plane, 80 cm in steps of 5, each of its points as the picture has it: before what's drawn there
// (free), or just behind it (a surface met, to half a centimetre), or far behind something (lost out of sight), or not known. Half the lines free: nothing's behind there,
// and once three looks in a row said so that's never doubted again. Else the nearest surface.
//
// WHAT KEEPS A REAL THING SOLID, for a gun let into one is worse than one held by nothing:
//   - only the level's own meshes are asked about (a static thing, a group of meshes): never what breaks (windows), moves (cars, doors), the terrain;
//   - glass isn't in the depth, a wire or a leaf is thin: by their materials (SeeThrough: the ones the game's own files mark so, and glass by its sort) and by their
//     names (Kept) they always count as seen; so does what has neither a name nor a material;
//   - a shape can stand off what's drawn of it by more than 3 cm (sandbags, a ramp over steps, a shelf shut by its own box). So where something IS drawn straight behind the
//     plane within kBehindFar, the ray goes on only if it meets that thing's own shape there (Reaches: a barrier 5 cm before a parapet, whose own face then stops it); else the
//     first one was its shape, and stops. A FLOOR's (Lower) is then taken as low as what's drawn: nothing lies on the air over it, and nothing falls through;
//   - the depth is believed only while it shows a world: a "nothing" counts only in a picture where something is drawn within kWorldFar at kWorld of kWorldOf places all
//     over it (his own hands aside), or, within kSureMs of a cell that was drawn, where anything at all is at kAny of them (a balcony's view): never one that's empty, or
//     cleared; and what was drawn once needs the first of the two.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>

#include "ground.h"

namespace seenplaces {

inline constexpr bool kOnByDefault = true;
inline constexpr float kCell = 0.08f, kSpan = 0.12f;  // m: a cell; the square looked at round its middle
inline constexpr float kNear = 0.05f, kNearBehind = 0.03f;  // m: drawn this near before the plane, behind it: it's the wall
inline constexpr int kSide = 32, kPatch = 8, kSamples = 64;
inline constexpr int kPatches = 8;                    // planes a picture looks at
inline constexpr int kPlanes = 64;                    // planes known
inline constexpr int kNothing = 45;                   // of the 64 places
inline constexpr int kLooks = 6, kLooksAfter = 20;    // looks in a row with nothing there; ... where something had been drawn once
inline constexpr int kShutFor = 2, kClears = 3;       // stopped again so many times: for good; looks in a row with nothing straight behind: never doubted again
inline constexpr float kBehindFar = 0.80f, kBehindMore = 0.03f;  // m
inline constexpr float kFloorUp = 0.70f, kFloorBehind = 0.01f;   // a face whose normal is so far up is a floor's; m: drawn no further under it than this: it's the floor
inline constexpr float kAside = 0.13f;                // m: something drawn at the plane's depth but further off than this along the line of sight says nothing of this place
inline constexpr float kFarSide = 0.002f;             // m: on from so far behind a thing's far side (what stands right behind it isn't stepped over)
inline constexpr int kThrough = 8;                    // faces one ray goes through at the most, a closed thing's both ways counted
inline constexpr unsigned long long kSureMs = 60000;
inline constexpr int kWorldOf = 1024, kWorld = 50;    // places all over a picture; ... at so many of them something's near
inline constexpr int kAny = 16;                       // ... at so many anything at all, however far
inline constexpr float kWorldFar = 6.0f;              // m
inline constexpr float kSame = 0.015f, kSameTurn = 0.998f;  // m, a cosine: the same plane

// Materials (a hit's own index) never asked about: marked see-through in the game's own files (flag 8 over the index: all 2,950 props' shapes, 2026-12-23: glass, leaves,
// wire fences, paper, bread). Each has that flag wherever it's met.
inline bool SeeThrough(int material, int sort) {
    static constexpr int k[] = {0x6E,   0x48E,  0x563,  0x14DB, 0x156E, 0x1603, 0x2F4E, 0x3024, 0x3025, 0x3029, 0x302A, 0x302B, 0x302E, 0x3030,
                                0x3035, 0x3036, 0x3064, 0x307D, 0x307E, 0x3084, 0x310A, 0x3749, 0x57E7, 0x57F3, 0x5843, 0x6651};
    if (sort == 10)  // (the game's own sort of ground: glass, brass.h)
        return true;
    for (const int m : k)
        if (m == material)
            return true;
    return false;
}
// Plain ones (concrete, plaster, metal, wood: 12108 is that of 311 props and of the floor on Night Shift's last roof) that some shop's window has as well: asked about, but
// only with the thing's name known.
inline bool Plain(int material) {
    for (const int m : {0x48C, 0x1F6C, 0x2F47, 0x2F4C, 0x2F4D, 0x2F51, 0x2F87, 0x2F9D})
        if (m == material)
            return true;
    return false;
}
// Names never asked about ("": not known, then its material must be one that says enough).
inline bool Kept(const char* name, int material) {
    if (!name || !*name)
        return material <= 0 || Plain(material);
    char low[96];
    size_t n = 0;
    for (; n + 1 < sizeof(low) && name[n]; ++n)
        low[n] = name[n] >= 'A' && name[n] <= 'Z' ? static_cast<char>(name[n] + 32) : name[n];
    low[n] = 0;
    for (const char* w : {"glass", "window", "windscreen", "wire", "fence", "chainlink", "camonet", "camo_net", "tarp", "curtain", "plastic", "foliage", "bush", "hedge"})
        if (std::strstr(low, w))
            return true;
    for (const char* t = std::strstr(low, "tree"); t; t = std::strstr(t + 1, "tree"))
        if (t == low || t[-1] != 's')  // (not a street's things: props/streetprops/...)
            return true;
    return false;
}

inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// What a picture is asked: the middle of the first of 8 by 8 cells, a cell along each way, the plane's normal.
struct Patch {
    float at[3] = {}, across[3] = {}, up[3] = {}, normal[3] = {};
    float least = kNearBehind;  // m: drawn no further behind the plane than this: it's the wall
    int plane = -1, i = 0, j = 0;
    uint32_t made = 0;  // the plane's own number: another's in its place since, and the answer is nobody's
};
// Its answer, a cell each: how many of the 64 places are what (the rest: not known), and what's straight behind the plane there: 1 to 160 a surface, in half centimetres;
// 161 to 240 out of sight from so many centimetres (less 160) on, behind something that's behind the plane itself; kNotKnown; kClear nothing within 80 cm.
inline constexpr uint8_t kNotKnown = 254, kClear = 255, kHalves = 160;
struct Count {
    uint8_t drawn = 0, nothing = 0, hidden = 0, behind = kClear;
};

struct Cell {
    uint8_t looks = 0;    // in a row with nothing there
    uint8_t halves = 0;   // the nearest surface straight behind it, half centimetres (0: none met)
    uint8_t lost = 0;     // cm: out of sight from there on, by the newest look (0: not)
    uint8_t clears = 0;   // in a row with nothing straight behind it
    uint8_t shut = 0;     // how often it stopped again
    bool clear = false;   // nothing's straight behind it, for good
    bool drawn = false;   // something's drawn there
    bool open = false;    // it doesn't stop
};
struct Plane {
    uint32_t entity = 0, made = 0;
    float normal[3] = {}, at[3] = {}, across[3] = {}, up[3] = {};
    unsigned long long used = 0, looked = 0;
    int name = 0;           // 0 not asked for yet, 1 it may be let through, -1 never (Kept)
    bool told = false, toldHeld = false, anyOpen = false;
};

struct Told {
    uint32_t looks = 0, drawn = 0, open = 0, unsure = 0, passed = 0, kept = 0, again = 0;  // looks: of a patch by an eye; cells: drawn; become open; "nothing" not believed;
};                                                                                         // rays let on; held for what's behind; cells stopping again

// Where rays were let through, for who knows the things by their own faces and not by rays (src/shapenearrun.cpp): the middle of a plane's open cells, how far round it they lie.
struct Open {
    float at[3] = {}, normal[3] = {}, round = 0.0f;
};
inline constexpr int kOpens = 16;
inline bool NearOpen(const Open& o, const float* x, float radius) {
    const float d[3] = {x[0] - o.at[0], x[1] - o.at[1], x[2] - o.at[2]}, off = Dot(d, o.normal);
    return std::fabs(off) < radius && std::sqrt(std::fmax(Dot(d, d) - off * off, 0.0f)) < radius + o.round;
}

class Board {
public:
    int Opens(seenplaces::Open (&out)[kOpens]) const {  // (Open alone is this class's own question, below)
        int n = 0;
        for (int k = 0; k < kPlanes && n < kOpens; ++k) {
            const Plane& p = planes_[k];
            if (!p.entity || !p.told || !p.anyOpen)
                continue;
            int lo[2] = {kSide, kSide}, hi[2] = {-1, -1};
            for (int j = 0; j < kSide; ++j)
                for (int i = 0; i < kSide; ++i)
                    if (cells_[k][j][i].open)
                        lo[0] = std::min(lo[0], i), hi[0] = std::max(hi[0], i), lo[1] = std::min(lo[1], j), hi[1] = std::max(hi[1], j);
            if (hi[0] < 0)
                continue;
            seenplaces::Open& o = out[n++];
            const float a = (0.5f * static_cast<float>(lo[0] + hi[0]) - kSide / 2) * kCell, b = (0.5f * static_cast<float>(lo[1] + hi[1]) - kSide / 2) * kCell;
            const float w = 0.5f * static_cast<float>(hi[0] - lo[0] + 1) * kCell, h = 0.5f * static_cast<float>(hi[1] - lo[1] + 1) * kCell;
            for (int i = 0; i < 3; ++i)
                o.at[i] = p.at[i] + p.across[i] * a + p.up[i] * b, o.normal[i] = p.normal[i];
            o.round = std::sqrt(w * w + h * h);
        }
        return n;
    }
    void Forget() {
        for (Plane& p : planes_)
            p = Plane{};
        std::fill_n(&cells_[0][0][0], kPlanes * kSide * kSide, Cell{});
        sureAt_ = 0, wants_ = 0;
    }
    const Told& Tell() const { return told_; }

    // A ray met a mesh of the level at a point of a face: which plane that is, to be looked at. name(): whether it may ever be let through (1, -1 never, 0 not known now:
    // asked once a plane, only when the picture says nothing's there). True: nothing is drawn there, the ray may go on; behind: how near something is straight behind it
    // (m; FLT_MAX nothing), sure: that's a surface's own place, not only where the sight of it ends. Then Passed or Held.
    template <class Name>
    bool Passes(uint32_t entity, const float* point, const float* normal, unsigned long long now, const Name& name, float& behind, bool* sure = nullptr) {
        behind = FLT_MAX, last_ = -1;
        if (sure)
            *sure = false;
        int i = 0, j = 0;
        Plane* p = Find(entity, point, normal, i, j, now);
        if (!p)
            return false;
        p->used = now;
        Want_(static_cast<int>(p - planes_), i, j);
        const Cell& c = cells_[p - planes_][j][i];
        if (!c.open || p->name < 0)
            return false;
        last_ = static_cast<int>(p - planes_);
        if (!p->name)
            p->name = static_cast<int>(name());
        if (p->name <= 0)
            return false;
        if (!c.clear && c.halves)
            behind = 0.005f * static_cast<float>(c.halves);
        else if (!c.clear && c.lost)
            behind = 0.01f * static_cast<float>(c.lost);
        if (!(behind < kBehindFar))
            behind = FLT_MAX;
        if (sure)
            *sure = behind < kBehindFar && c.halves;
        return true;
    }
    // Whether nothing's known to be drawn there, only read (the judge's: groundjudge.inl): not asked for, not counted, nothing kept.
    // behind, sure: as Passes has them.
    bool Open(uint32_t entity, const float* point, const float* normal, float& behind, bool& sure) const {
        behind = FLT_MAX, sure = false;
        for (const Plane& p : planes_) {
            if (p.entity != entity || !(Dot(p.normal, normal) > kSameTurn))
                continue;
            const float d[3] = {point[0] - p.at[0], point[1] - p.at[1], point[2] - p.at[2]};
            const int i = static_cast<int>(std::floor(Dot(d, p.across) / kCell + 0.5f)) + kSide / 2, j = static_cast<int>(std::floor(Dot(d, p.up) / kCell + 0.5f)) + kSide / 2;
            if (std::fabs(Dot(d, p.normal)) < kSame && i >= 0 && i < kSide && j >= 0 && j < kSide) {
                const Cell& c = cells_[&p - planes_][j][i];
                if (!c.clear && (c.halves || c.lost))
                    behind = c.halves ? 0.005f * static_cast<float>(c.halves) : 0.01f * static_cast<float>(c.lost);
                sure = behind < kBehindFar && c.halves;
                return c.open && p.name > 0;
            }
        }
        return false;
    }
    int Last() const { return last_; }  // (the plane of the face Passes was asked for last; -1: none)
    // What became of the ray after Passes said so: it went on, or was held for what's behind. True: the first time for that plane.
    bool Passed() {
        ++told_.passed;
        return last_ >= 0 && !std::exchange(planes_[last_].told, true);
    }
    bool Held() {
        ++told_.kept;
        return last_ >= 0 && !std::exchange(planes_[last_].toldHeld, true);
    }

    // The planes met since the last time this was asked, the ones whose cell isn't known yet first, then by how long ago they were looked at.
    int Ask(Patch (&out)[kPatches], unsigned long long now) {
        int n = 0;
        while (n < kPatches && wants_) {
            // (The one not known yet first, then the one whose plane was looked at longest ago.)
            int best = 0;
            const auto unknown = [&](const Want& w) { const Cell& c = cells_[w.plane][w.j][w.i]; return !c.open && !c.drawn; };
            for (int k = 1; k < wants_; ++k) {
                const bool a = unknown(want_[k]), b = unknown(want_[best]);
                if (a != b ? a : planes_[want_[k].plane].looked < planes_[want_[best].plane].looked)
                    best = k;
            }
            const Want w = want_[best];
            Plane& p = planes_[w.plane];
            Patch& o = out[n++];
            o.plane = w.plane, o.made = p.made, p.looked = now;
            o.least = p.normal[1] > kFloorUp ? kFloorBehind : kNearBehind;
            o.i = std::clamp(w.i - kPatch / 2, 0, kSide - kPatch), o.j = std::clamp(w.j - kPatch / 2, 0, kSide - kPatch);
            for (int k = 0; k < 3; ++k) {
                o.across[k] = p.across[k] * kCell, o.up[k] = p.up[k] * kCell, o.normal[k] = p.normal[k];
                o.at[k] = p.at[k] + o.across[k] * static_cast<float>(o.i - kSide / 2) + o.up[k] * static_cast<float>(o.j - kSide / 2);
            }
            // (Those it looks at too are done with.)
            int left = 0;
            for (int k = 0; k < wants_; ++k)
                if (want_[k].plane != w.plane || want_[k].i < o.i || want_[k].i >= o.i + kPatch || want_[k].j < o.j || want_[k].j >= o.j + kPatch)
                    want_[left++] = want_[k];
            wants_ = left;
        }
        wants_ = 0;
        return n;
    }

    // One eye's answer for a patch asked. world, any: of kWorldOf places all over that picture, where something's drawn near; where anything's drawn at all.
    void Back(const Patch& a, const Count (&count)[kPatch * kPatch], int world, int any, unsigned long long now) {
        if (a.plane < 0 || a.plane >= kPlanes || planes_[a.plane].made != a.made || !planes_[a.plane].entity)
            return;
        Plane& p = planes_[a.plane];
        ++told_.looks;
        for (const Count& c : count)
            if (c.drawn)
                sureAt_ = now;
        const bool near_ = world >= kWorld, sure = near_ || (any >= kAny && sureAt_ && now - sureAt_ <= kSureMs);
        for (int j = 0; j < kPatch; ++j)
            for (int i = 0; i < kPatch; ++i) {
                const Count& c = count[j * kPatch + i];
                Cell& k = cells_[a.plane][a.j + j][a.i + i];
                if (c.drawn) {
                    told_.drawn += !k.drawn, told_.again += k.open;
                    const int shut = std::min(k.shut + k.open, 255);
                    k = Cell{};
                    k.drawn = true, k.shut = static_cast<uint8_t>(shut);
                } else if (c.nothing >= kNothing && (!sure || (k.drawn && !near_))) {
                    ++told_.unsure;
                } else if (c.nothing >= kNothing) {
                    if (c.behind == kNotKnown && !k.clear && !k.halves && !k.lost)
                        continue;  // (nothing there, but what's straight behind isn't to be seen from here)
                    k.clears = c.behind == kClear ? static_cast<uint8_t>(std::min(k.clears + 1, kClears)) : c.behind == kNotKnown ? k.clears : uint8_t{0};
                    k.clear = k.clear || k.clears >= kClears;
                    if (c.behind <= kHalves && c.behind)
                        k.halves = k.halves ? std::min(k.halves, c.behind) : c.behind;
                    if (c.behind != kNotKnown)
                        k.lost = c.behind > kHalves && c.behind < kNotKnown ? static_cast<uint8_t>(c.behind - kHalves) : uint8_t{0};
                    k.looks = static_cast<uint8_t>(std::min(k.looks + 1, 255));
                    if (!k.open && k.shut < kShutFor && k.looks >= (k.drawn ? kLooksAfter : kLooks)) {
                        k.open = true, k.drawn = false, p.anyOpen = true;
                        ++told_.open;
                    }
                }
            }
    }

private:
    struct Want {
        int plane, i, j;
    };
    static constexpr int kWants = 32;
    void Want_(int plane, int i, int j) {
        for (int k = 0; k < wants_; ++k)
            if (want_[k].plane == plane && want_[k].i == i && want_[k].j == j)
                return;
        if (wants_ < kWants)
            want_[wants_++] = {plane, i, j};
    }

    Plane* Find(uint32_t entity, const float* point, const float* normal, int& i, int& j, unsigned long long now) {
        const float len = std::sqrt(Dot(normal, normal));
        if (!entity || !(len > 0.5f && len < 2.0f) || !(std::fabs(point[0]) + std::fabs(point[1]) + std::fabs(point[2]) < 1e6f))
            return nullptr;
        const float n[3] = {normal[0] / len, normal[1] / len, normal[2] / len};
        Plane* free = nullptr;
        for (Plane& p : planes_) {
            if (p.entity == entity && Dot(p.normal, n) > kSameTurn) {
                const float d[3] = {point[0] - p.at[0], point[1] - p.at[1], point[2] - p.at[2]};
                i = static_cast<int>(std::floor(Dot(d, p.across) / kCell + 0.5f)) + kSide / 2, j = static_cast<int>(std::floor(Dot(d, p.up) / kCell + 0.5f)) + kSide / 2;
                if (std::fabs(Dot(d, p.normal)) < kSame && i >= 0 && i < kSide && j >= 0 && j < kSide)
                    return &p;
            }
            // (Another's place: an empty one, else the one met longest ago; of those with a place that doesn't stop only when a minute old.)
            const auto worth = [&](const Plane& q) { return !q.entity ? 0ull : q.used + (q.anyOpen ? 60000ull : 1ull); };
            if (!free || worth(p) < worth(*free))
                free = &p;
        }
        if (free->entity && free->used == now)
            return nullptr;  // (more faces met in one frame than are kept: this one stops)
        Plane& p = *free;
        for (int k = 0; k < wants_;)  // (what was still to be looked at of the one before it here)
            if (want_[k].plane == static_cast<int>(free - planes_))
                want_[k] = want_[--wants_];
            else
                ++k;
        p = Plane{};
        std::fill_n(&cells_[free - planes_][0][0], kSide * kSide, Cell{});
        p.entity = entity, p.made = ++made_;
        std::memcpy(p.normal, n, sizeof(n)), std::memcpy(p.at, point, sizeof(p.at));
        const float up[3] = {std::fabs(n[1]) > 0.9f ? 1.0f : 0.0f, std::fabs(n[1]) > 0.9f ? 0.0f : 1.0f, 0.0f};
        const float a[3] = {up[1] * n[2] - up[2] * n[1], up[2] * n[0] - up[0] * n[2], up[0] * n[1] - up[1] * n[0]};
        const float l = std::sqrt(Dot(a, a));
        for (int k = 0; k < 3; ++k)
            p.across[k] = a[k] / l;
        p.up[0] = n[1] * p.across[2] - n[2] * p.across[1], p.up[1] = n[2] * p.across[0] - n[0] * p.across[2], p.up[2] = n[0] * p.across[1] - n[1] * p.across[0];
        i = j = kSide / 2;
        return &p;
    }

    Plane planes_[kPlanes];  // (apart from their cells: every hit is looked for through all of them)
    Cell cells_[kPlanes][kSide][kSide];
    Want want_[kWants];
    int wants_ = 0, last_ = -1;
    uint32_t made_ = 0;
    unsigned long long sureAt_ = 0;
    Told told_;
};

// Whether the ray that went on through such a face (point, normal) met, not further behind it than what's drawn there (behind; FLT_MAX nothing: it needs nothing), that
// thing's own shape.
inline bool Reaches(const float* point, const float* normal, float behind, bool hit, const float* next) {
    if (!(behind < kBehindFar))
        return true;
    const float d[3] = {point[0] - next[0], point[1] - next[1], point[2] - next[2]};
    return hit && Dot(d, normal) <= behind + kBehindMore;
}

// How far on along the ray (m, past the face) that has to be looked for: past the ray's own end maybe, so what's behind is known before the ray comes to it.
inline float Further(const float* normal, const float* unit, float behind) {
    return behind < kBehindFar ? (behind + kBehindMore + 0.02f) / std::clamp(-Dot(normal, unit), 0.2f, 1.0f) : 0.0f;
}
// A floor's shape held over what's drawn of it: how far on along the ray (m) what's drawn is. 0: no floor, or not met from above, or not known where: the face it is.
inline float Lower(const float* normal, const float* unit, float behind, bool sure) {
    const float down = -Dot(normal, unit);
    return sure && behind < kBehindFar && normal[1] > kFloorUp && down > 0.2f ? behind / down : 0.0f;
}

// The rays that look ahead, so a place is known before the gun or a hand is there: one more a frame, in turn, going on from where the barrel's, a palm's and its way's
// end (their direction, kAheadFar further), and one from the eye onto the floor before him (what's surely drawn: kSureMs). Their answers are nobody's: the tag is past
// every other's. ask: the fan as it stands; back: how many it has now.
inline constexpr uint8_t kTag = 250;
inline constexpr float kAheadFar = 0.40f;
inline int Ahead(ground::Segment* ask, int asks, int most, uint32_t turn, uint32_t flags, const uint8_t (&from)[5], uint8_t feet) {
    if (asks <= 0 || asks >= most)
        return asks;
    const auto find = [&](int tag) -> const ground::Segment* {
        for (int i = 0; i < asks; ++i)
            if (ask[i].tag == tag)
                return ask + i;
        return nullptr;
    };
    for (uint32_t t = 0; t < 6; ++t) {
        const uint32_t k = (turn + t) % 6;
        const ground::Segment* s = find(k < 5 ? from[k] : feet);
        if (!s)
            continue;
        ground::Segment o{};
        float way[3] = {s->to[0] - s->from[0], s->to[1] - s->from[1], s->to[2] - s->from[2]};
        if (k < 5) {
            const float len = std::sqrt(Dot(way, way));
            if (!(len > 0.05f && len < 5.0f))
                continue;
            for (int i = 0; i < 3; ++i)
                o.from[i] = s->to[i] - way[i] / len * 0.02f, o.to[i] = s->to[i] + way[i] / len * kAheadFar;
        } else {
            const ground::Segment* b = find(from[0]);
            const float x = b ? b->to[0] - b->from[0] : 0.0f, z = b ? b->to[2] - b->from[2] : 0.0f, len = std::sqrt(x * x + z * z);
            if (!(len > 0.05f && len < 5.0f))
                continue;
            for (int i = 0; i < 3; ++i)
                o.from[i] = s->from[i];
            o.to[0] = s->from[0] + x / len * 2.2f, o.to[1] = s->from[1] - 1.9f, o.to[2] = s->from[2] + z / len * 2.2f;
        }
        o.flags = flags, o.tag = kTag;
        ask[asks] = o;
        return asks + 1;
    }
    return asks;
}

// The word: "seenplaces 0" (as before), "seenplaces 1" (as without a line), either with "log" (the counts every 5 s).
struct Word {
    bool on = kOnByDefault, log = false;
};
inline Word Take(char* text) {
    Word w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const char* p = line;
        while (*p == ' ' || *p == '\t')
            ++p;
        if (!std::strncmp(p, "seenplaces", 10) && (!p[10] || std::strchr(" \t\r\n", p[10]))) {
            w = Word{true, false};
            for (p += 10; *p && *p != '\n'; ++p) {
                if (*p == '0' || *p == '1')
                    w.on = *p == '1';
                if (!std::strncmp(p, "log", 3))
                    w.log = true;
            }
            for (char* c = line; *c && *c != '\n' && *c != '\r'; ++c)
                *c = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace seenplaces
