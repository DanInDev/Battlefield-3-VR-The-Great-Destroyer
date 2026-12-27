// The whole gun on tops of every kind (src/guntops.h), in solidtest's made-up world (tools/solidtest.cpp taken in whole, its main left out): the four places where it failed in the game on 2026-12-23,
// each with "solidtops 0" (as it was) and with it on. The places are the game's own things: a torn-open wooden crate by its own faces
// (solidpropsdata.h's supplyairdrop_02_cluster), two desks with a slit between them, a desk with four folders on it, a book, a keyboard, a pallet, a kerb.
//
// What judges it knows nothing of the rules: the things' faces, and the gun's outline as the game's meshes have it (gunlowdata.h), a column of it every centimetre along and five aside, from its lowest
// to over its barrel. In every picture:
//   in      how far the gun would have to go, up, down or to any side, to be out of the worst thing it's in (the least of those ways)
//   over    pressed down on something (as the hands have it it's in that): how far above what's under it it lies, a finger's way before and behind an edge not counted
//   step    how far the drawn gun went past the hand's own way in this picture
// It must be within the limits at 72 pictures a second with answers a picture late (as in the game). At 40, at 90 and with answers two late it's told of: "OPEN" is a row outside of them, known and not
// solved (docs/research/solid-world.md, 14). A hand anywhere over a crate (R3, R6 ...): never deeper than with "solidtops 0", which isn't the same as not in it.
// Usage: guntopstest [quick] [row [hz late [0]]] (that row picture by picture; 0: with "solidtops 0"). The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include <algorithm>
#include <array>
#include <chrono>

#include "../src/gunbodies.h"
#include "../src/gunlow.h"
#include "../src/guntopsrun.h"
#include "../src/solidprops.h"

namespace {

const char* g_only = nullptr;
bool g_quick = false;
guntops::Tops* g_tops = nullptr;  // (what was known as its gun lay deepest: the cost's)
bool g_trace = false;
float g_hz = 72.0f;
int g_late = 1, g_which = 1;

struct Gun {
    std::vector<solid::Probe> parts;
    gunlow::Whole whole;
    float muzzle = 0.0f;
    float native[3] = {};  // (its hand's place in the gun's own space, all of it given in that: Sim::native)
};
// As solidrun.cpp's ReadGun has it, moved so that the hand is at (0, 0, 0) and the bore 45 mm over that.
Gun GunOf(const float (*hull)[3], int points, float gripAt, const char* shape, bool launcher = false, const float* foregrip = nullptr) {
    float tip[3] = {0.0f, 0.0f, -1.0f};
    for (int i = 0; i < points; ++i)
        tip[2] = std::fmax(tip[2], hull[i][2]);
    int n = 0;
    for (int i = 0; i < points; ++i)
        if (hull[i][2] > tip[2] - 0.02f)
            tip[0] += hull[i][0], tip[1] += hull[i][1], ++n;
    tip[0] /= static_cast<float>(n), tip[1] /= static_cast<float>(n);
    Gun g;
    gunlow::Make(g.whole, shape, launcher, foregrip);
    solid::Probe guard;
    guard.at[0] = guard.points[0][0] = tip[0], guard.at[1] = guard.points[0][1] = tip[1] - 0.036f, guard.at[2] = guard.points[0][2] = tip[2] * 0.6f, guard.n = 1;
    g.parts.push_back(guard);
    if (g_which) {
        solid::Probe its[4];
        g.parts.assign(its, its + gunlow::Parts(g.whole, tip[2], its));
    }
    for (int part = 0; part < 3 && !g_which; ++part) {
        const float from = part == 0 ? 0.5f * tip[2] : part == 1 ? -0.08f : -FLT_MAX, to = part == 0 ? FLT_MAX : part == 1 ? 0.5f * tip[2] : -0.08f;
        solid::Probe q;
        for (int k = 0; k < points; ++k)
            if (hull[k][2] >= from && hull[k][2] < to && q.n < solid::Probe::kMost) {
                std::memcpy(q.points[q.n++], hull[k], 3 * sizeof(float));
                for (int i = 0; i < 3; ++i)
                    q.at[i] += hull[k][i];
            }
        if (!q.n)
            continue;
        for (float& a : q.at)
            a /= static_cast<float>(q.n);
        g.parts.push_back(q);
    }
    const auto own = [&](float* p) { p[0] -= tip[0], p[1] += 0.045f - tip[1], p[2] -= gripAt; };
    for (solid::Probe& p : g.parts) {
        own(p.at);
        for (int i = 0; i < p.n; ++i)
            own(p.points[i]);
    }
    for (int i = 0; i < g.whole.n; ++i)
        own(g.whole.at[i]);
    g.muzzle = tip[2] - gripAt;
    g.native[0] = tip[0], g.native[1] = tip[1] - 0.045f, g.native[2] = gripAt;
    return g;
}
Gun Launcher() { return GunOf(gunbody::kM416Hull, static_cast<int>(std::size(gunbody::kM416Hull)), 0.20f, "m416", true); }
Gun OfShape(const char* shape, float gripAt = 0.26f) {
    const gunbodies::Body* const b = gunbodies::For(shape);
    return GunOf(b->spec->hull, b->spec->hullPoints, gripAt, shape);
}

// ---- The things: boxes, and thin plates (a crate's own faces) ----
struct Plate {
    float at[3], u[3], v[3], n[3], hu, hv;  // its middle, its two ways and how far, its way out
};
struct Place {
    std::vector<Box> boxes;
    std::vector<Plate> plates;
    std::vector<Box> slits;  // (what's between two tops of a height, for "over" alone: as high as they are)
};
Box Make(float x0, float x1, float y0, float y1, float z0, float z1, uint32_t entity = 40, int material = 12633, float yaw = 0.0f) {
    Box b;
    b.at[0] = 0.5f * (x0 + x1), b.at[1] = 0.5f * (y0 + y1), b.at[2] = 0.5f * (z0 + z1);
    b.half[0] = 0.5f * std::fabs(x1 - x0), b.half[1] = 0.5f * std::fabs(y1 - y0), b.half[2] = 0.5f * std::fabs(z1 - z0);
    b.entity = entity, b.material = material, b.what = ground::kGroup, b.yaw = yaw;
    return b;
}
// The crate: that part's own faces, its lowest at y, its middle at x and z, turned about the up.
void Crate(Place& p, int part, float x, float y, float z, float yaw) {
    const solidprops::data::Part& d = solidprops::data::kParts[part];
    const solidprops::Box3 b = solidprops::BoxOf(d);
    const float c = std::cos(yaw), s = std::sin(yaw), mid[3] = {0.5f * (b.lo[0] + b.hi[0]), b.lo[1], 0.5f * (b.lo[2] + b.hi[2])};
    const auto turn = [&](const float* a, float* o, bool place) {
        const float q[3] = {a[0] - (place ? mid[0] : 0.0f), a[1] - (place ? mid[1] : 0.0f), a[2] - (place ? mid[2] : 0.0f)};
        o[0] = c * q[0] + s * q[2] + (place ? x : 0.0f), o[1] = q[1] + (place ? y : 0.0f), o[2] = -s * q[0] + c * q[2] + (place ? z : 0.0f);
    };
    for (int k = 0; k < d.how; ++k) {
        const uint32_t v = solidprops::data::kPanels[d.from + k];
        const int side = v & 7, i = side >> 1, a = i == 0 ? 1 : 0, e = i == 2 ? 1 : 2;
        const float inset = static_cast<float>((v >> 3) & 0x1FFF) * 0.001f;
        float lo[3], hi[3];
        lo[i] = hi[i] = side & 1 ? b.hi[i] - inset : b.lo[i] + inset;
        lo[a] = b.lo[a] + (b.hi[a] - b.lo[a]) * static_cast<float>((v >> 16) & 15) / 14.0f, hi[a] = b.lo[a] + (b.hi[a] - b.lo[a]) * static_cast<float>((v >> 20) & 15) / 14.0f;
        lo[e] = b.lo[e] + (b.hi[e] - b.lo[e]) * static_cast<float>((v >> 24) & 15) / 14.0f, hi[e] = b.lo[e] + (b.hi[e] - b.lo[e]) * static_cast<float>(v >> 28) / 14.0f;
        Plate q;
        const float m[3] = {0.5f * (lo[0] + hi[0]), 0.5f * (lo[1] + hi[1]), 0.5f * (lo[2] + hi[2])};
        float A[3] = {}, E[3] = {}, N[3] = {};
        A[a] = E[e] = N[i] = 1.0f;
        turn(m, q.at, true), turn(A, q.u, false), turn(E, q.v, false), turn(N, q.n, false);
        q.hu = 0.5f * (hi[a] - lo[a]), q.hv = 0.5f * (hi[e] - lo[e]);
        p.plates.push_back(q);
    }
}
// The game's rays: one that begins in a thing doesn't meet it; a plate stops it from either side.
void Rays(const std::vector<Box>& boxes, const std::vector<Plate>& plates, const float* a, const float* b, ground::SweepHit& hit, uint32_t flags) {
    std::vector<Box> others;
    for (const Box& x : boxes) {
        float axis[3][3];
        Axes(x, axis);
        const float d[3] = {a[0] - x.at[0], a[1] - x.at[1], a[2] - x.at[2]};
        if (!(std::fabs(Dot(d, axis[0])) < x.half[0] && std::fabs(Dot(d, axis[1])) < x.half[1] && std::fabs(Dot(d, axis[2])) < x.half[2]))
            others.push_back(x);
    }
    Cast(others, a, b, hit, flags);
    if (!(flags & 0x20))
        return;
    const float way[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    for (const Plate& p : plates) {
        const float d[3] = {p.at[0] - a[0], p.at[1] - a[1], p.at[2] - a[2]}, per = Dot(way, p.n);
        if (std::fabs(per) < 1e-7f)
            continue;
        const float t = Dot(d, p.n) / per;
        if (t < 0.0f || t > (hit.hit ? hit.along : 1.0f))
            continue;
        const float q[3] = {way[0] * t - d[0], way[1] * t - d[1], way[2] * t - d[2]};
        if (std::fabs(Dot(q, p.u)) > p.hu || std::fabs(Dot(q, p.v)) > p.hv)
            continue;
        hit = ground::SweepHit{};
        hit.hit = true, hit.along = t, hit.what = ground::kGroup, hit.entity = 77, hit.material = 12595;
        for (int i = 0; i < 3; ++i)
            hit.point[i] = a[i] + way[i] * t, hit.normal[i] = p.n[i] * (per < 0.0f ? 1.0f : -1.0f);
    }
}

// ---- The judge ----
struct Column {
    float x, z, lo, hi;
    int slice;
};
std::vector<Column> ColumnsOf(const Gun& g, const float* m, const float* origin) {
    std::vector<Column> out;
    const auto place = [&](const float* p, float* o) {
        solid::Place(m, p, o);
        for (int i = 0; i < 3; ++i)
            o[i] += origin[i];
    };
    for (int i = 0; i + 3 < g.whole.n; i += 4) {
        const float(*s)[3] = &g.whole.at[i];
        const float bore[3] = {s[1][0], 0.057f, s[1][2]};
        float P[4][3], B[3];
        for (int k = 0; k < 4; ++k)
            place(s[k], P[k]);
        place(bore, B);
        for (const auto& [a, b, t] : {std::tuple{0, 1, 0.0f}, std::tuple{0, 1, 0.5f}, std::tuple{1, 2, 0.0f}, std::tuple{1, 2, 0.5f}, std::tuple{1, 2, 1.0f}, std::tuple{2, 3, 0.5f}, std::tuple{2, 3, 1.0f}}) {
            Column c;
            c.x = P[a][0] + (P[b][0] - P[a][0]) * t, c.lo = P[a][1] + (P[b][1] - P[a][1]) * t, c.z = P[a][2] + (P[b][2] - P[a][2]) * t;
            // (Between its side and its lowest place it isn't known how it goes: as low as the higher of the two.)
            if (t == 0.5f && a != 1)
                c.lo = std::fmax(P[a][1], P[b][1]);
            c.hi = std::fmax(B[1], c.lo + 0.01f), c.slice = i / 4;
            out.push_back(c);
        }
    }
    return out;
}
// How far it would have to go to be out of a box, the least of its ways; no box as thin as a plate.
float InBox(const Box& b, const std::vector<Column>& gun) {
    float axis[3][3], ways[6] = {};
    Axes(b, axis);
    bool any = false;
    for (const Column& c : gun) {
        const float d[3] = {c.x - b.at[0], 0.0f, c.z - b.at[2]}, u = Dot(d, axis[0]), v = Dot(d, axis[2]), top = b.at[1] + b.half[1], under = b.at[1] - b.half[1];
        if (std::fabs(u) >= b.half[0] || std::fabs(v) >= b.half[2] || c.lo >= top || c.hi <= under)
            continue;
        any = true;
        const float its[6] = {top - c.lo, c.hi - under, b.half[0] - u, b.half[0] + u, b.half[2] - v, b.half[2] + v};
        for (int k = 0; k < 6; ++k)
            ways[k] = std::fmax(ways[k], its[k]);
    }
    return any ? *std::min_element(ways, ways + 6) : 0.0f;
}
float InPlate(const Plate& p, const std::vector<Column>& gun) {
    if (std::fabs(p.n[1]) > 0.7f) {  // (a level one: as a box a millimetre thick)
        float ways[6] = {};
        bool any = false;
        for (const Column& c : gun) {
            const float d[3] = {c.x - p.at[0], 0.0f, c.z - p.at[2]}, u = Dot(d, p.u), v = Dot(d, p.v);
            if (std::fabs(u) >= p.hu || std::fabs(v) >= p.hv || c.lo >= p.at[1] || c.hi <= p.at[1])
                continue;
            any = true;
            const float its[6] = {p.at[1] - c.lo, c.hi - p.at[1], p.hu - u, p.hu + u, p.hv - v, p.hv + v};
            for (int k = 0; k < 6; ++k)
                ways[k] = std::fmax(ways[k], its[k]);
        }
        return any ? *std::min_element(ways, ways + 6) : 0.0f;
    }
    // (One that stands: does the gun go through it, and by how much, over its edge, under it, or back out along its normal.)
    const bool uUp = std::fabs(p.u[1]) > 0.7f;
    const float* const level = uUp ? p.v : p.u;
    const float half = uUp ? p.hv : p.hu, high = p.at[1] + (uUp ? p.hu : p.hv), low = p.at[1] - (uUp ? p.hu : p.hv);
    float before = 0.0f, behind = 0.0f, up = 0.0f, down = 0.0f, side[2] = {};
    for (size_t i = 0; i < gun.size(); ++i) {
        const Column& c = gun[i];
        const float d[3] = {c.x - p.at[0], 0.0f, c.z - p.at[2]}, u = Dot(d, level), n = Dot(d, p.n);
        if (std::fabs(u) >= half || c.lo >= high || c.hi <= low)
            continue;
        before = std::fmax(before, -n), behind = std::fmax(behind, n);
        // (Right at it, a centimetre to either side: what crosses it.)
        if (std::fabs(n) < 0.006f)
            up = std::fmax(up, high - c.lo), down = std::fmax(down, c.hi - low), side[0] = std::fmax(side[0], half - u), side[1] = std::fmax(side[1], half + u);
    }
    if (!(before > 0.0f && behind > 0.0f && up > 0.0f))
        return 0.0f;
    return std::min({before, behind, up, down, side[0], side[1]});
}
float In(const Place& w, const std::vector<Column>& gun) {
    float in = 0.0f;
    for (const Box& b : w.boxes)
        if (b.what != ground::kCharacter)
            in = std::fmax(in, InBox(b, gun));
    for (const Plate& p : w.plates)
        in = std::fmax(in, InPlate(p, gun));
    return in;
}
// The highest there is at a place, under a height; an edge's way before and behind it with it (a centimetre up for each it's nearer).
float HighAt(const Place& w, float x, float z, float under) {
    float high = -FLT_MAX;
    const auto level = [&](float u, float v, float hu, float hv, float top) {
        const float du = std::fmax(std::fabs(u) - hu, 0.0f), dv = std::fmax(std::fabs(v) - hv, 0.0f), off = std::hypot(du, dv);
        if (off < 0.10f && top <= under)
            high = std::fmax(high, top - off);
    };
    for (const auto* set : {&w.boxes, &w.slits})
        for (const Box& b : *set) {
            float axis[3][3];
            Axes(b, axis);
            const float d[3] = {x - b.at[0], 0.0f, z - b.at[2]};
            level(Dot(d, axis[0]), Dot(d, axis[2]), b.half[0], b.half[2], b.at[1] + b.half[1]);
        }
    for (const Plate& p : w.plates) {
        const float d[3] = {x - p.at[0], 0.0f, z - p.at[2]};
        if (std::fabs(p.n[1]) > 0.7f)
            level(Dot(d, p.u), Dot(d, p.v), p.hu, p.hv, p.at[1]);
        else if (const bool uUp = std::fabs(p.u[1]) > 0.7f; true)
            level(Dot(d, uUp ? p.v : p.u), Dot(d, p.n), uUp ? p.hv : p.hu, 0.0f, p.at[1] + (uUp ? p.hu : p.hv));
    }
    return high;
}
float Over(const Place& w, const std::vector<Column>& gun) {
    float least = FLT_MAX;
    for (const Column& c : gun)
        least = std::fmin(least, c.lo - HighAt(w, c.x, c.z, c.lo + 0.006f));
    return least;
}

struct Step {
    float to[3] = {}, speed = 0.3f, wait = 0.0f, walk[2] = {}, way[3] = {0, 0, 0};
    bool recorded = false;  // he goes as kSteps has it
};
// His own steps to the right in Comrades' office (2026-12-24, 12:44:38.13 on, out of the judge's file): how far to the right and how high, millimetres, 72 a second.
constexpr short kSteps[][2] = {{0, 0}, {0, 0}, {18, 0}, {30, 0}, {42, 0}, {56, 0}, {71, 0}, {87, 0}, {104, 0}, {122, 0}, {141, 0}, {160, 1}, {180, 1}, {202, 1}, {222, 0}, {244, -1}, {266, -2}, {288, -3}, {311, -4}, {333, -5}, {355, -6},
                               {377, -6}, {399, -6}, {420, -5}, {442, -5}, {464, -4}, {485, -3}, {507, -2}, {528, 0}, {548, 1}, {570, 2}, {590, 3}, {611, 4}, {632, 5}, {651, 6}, {671, 7}, {689, 7}, {707, 8}, {725, 8}, {743, 8}, {761, 8},
                               {779, 7}, {797, 6}, {815, 5}, {834, 4}, {854, 4}, {874, 4}, {893, 4}, {914, 5}, {935, 6}, {955, 7}, {975, 6}, {995, 6}, {1013, 5}, {1032, 4}, {1049, 3}, {1067, 2}, {1086, 1}, {1104, 0}, {1122, -2}, {1140, -3}};
Step To(float x, float y, float z, float speed, float wait = 0.0f, float walkX = 0.0f, float walkZ = 0.0f) {
    Step s;
    s.to[0] = x, s.to[1] = y, s.to[2] = z, s.speed = speed, s.wait = wait, s.walk[0] = walkX, s.walk[1] = walkZ;
    return s;
}
struct Course {
    std::string what;
    Gun gun;
    Place place;
    float eyes = 1.6f;
    float way[3] = {0, 0, -1};
    std::vector<Step> steps;
    bool both = false;        // (the left hand on it too: palms and gloves)
    float in = 0.005f, over = 0.005f, step = 0.028f;
    float inFor = 0.0f;       // ... longer than this over it (seconds; a new thing met at speed is learnt a picture or three late)
    bool wide = false;        // (a hand anywhere, a hollow crate's inside and all: no worse than it was; what's left is gunslide.h's own)
    bool rises = true;        // the gun ends up pushed (held), not in the hands
    int spendEvery = 0, spendAt = 7, spendFrom = 0;  // every so many-th fan's time spent after so many of its rays, the first of them so much sooner
    bool free = false;        // the left hand free, pressed 2 cm into a desk beside the gun
    float freeAt[3] = {-0.35f, -0.88f, -0.62f}, lateFrom = 0.0f;
};
struct Told {
    float in = 0.0f, over = 0.0f, step = 0.0f, at[3] = {}, rays = 0.0f, longIn = 0.0f, micros = 0.0f, most = 0.0f, late = 0.0f, lateAt = 0.0f;  // (late: how deep once he's past the folders)
    int frames = 0, bad = 0;
    bool finite = true;
};

Told Play(const Course& c, float hz, int late, bool on) {
    Sim s;
    s.hz = hz, s.late = late, s.smooth = true;
    s.words.gun = true, s.words.whole = on, s.words.corners = c.free;
    s.spendEvery = c.spendEvery, s.spendAt = c.spendAt, s.serial = c.spendFrom;
    s.parts = true, s.ownParts = c.gun.parts, s.muzzle = c.gun.muzzle;
    s.low = c.gun.whole.at, s.lows = c.gun.whole.n;
    std::memcpy(s.native, c.gun.native, sizeof(s.native));
    std::memcpy(s.way, c.way, sizeof(s.way));
    Place w = c.place;
    const double start[3] = {s.body[0], s.body[1], s.body[2]};
    for (auto* set : {&w.boxes, &w.slits})
        for (Box& b : *set)
            for (int i = 0; i < 3; ++i)
                b.at[i] += static_cast<float>(start[i]);
    for (Plate& p : w.plates)
        for (int i = 0; i < 3; ++i)
            p.at[i] += static_cast<float>(start[i]);
    s.boxes = w.boxes;
    s.after = [&](ground::FanAnswer& f, unsigned long long) {
        for (int i = 0; i < f.n; ++i)
            if (!f.lost[i])
                Rays(w.boxes, w.plates, f.asked[i].from, f.asked[i].to, f.hit[i], f.asked[i].flags), f.hit[i].micros = 5.0f;
    };
    s.body[1] -= 1.6 - c.eyes, s.bodyDrawn[1] = s.body[1];
    if (c.free) {
        s.words.hands = s.hands = true, s.away[0] = 0.40f, s.away[1] = -1.0f, s.hand[0].free = true;
        s.world.byFaces[0] = !std::getenv("RAYS");
        for (int i = 0; i < 3; ++i)
            s.palm[0][i] = s.head[i] + c.freeAt[i] + (i == 0 ? c.steps[0].to[0] : 0.0f), s.palm[1][i] = s.head[i] + c.steps[0].to[i];
    }
    float hand[3] = {c.steps[0].to[0], c.steps[0].to[1], c.steps[0].to[2]}, way[3] = {c.way[0], c.way[1], c.way[2]};
    const auto put = [&] {
        for (int i = 0; i < 3; ++i)
            s.grip[i] = s.head[i] + hand[i];
        std::memcpy(s.way, way, sizeof(way));
        float gun[12], inverse[12], eyes[2][3];
        GunAlong(s.grip, s.way, gun), InverseOf(gun, inverse);
        for (int e = 0; e < 2; ++e) {
            const float at[3] = {s.head[0] + (e ? 0.032f : -0.032f), s.head[1], s.head[2]};
            solid::Place(inverse, at, eyes[e]);
        }
        const float line[3] = {0.0f, 0.109f, c.gun.muzzle};
        s.aligned = solid::Aligned(eyes, line, 0.0f, -0.12f), s.roomToEyes = solid::RoomToEyes(eyes, line, 0.0f, -0.12f, solid::kGunHeld);
    };
    put();
    s.Run(0.5f);
    Told t;
    float moveWas[3] = {}, inFor = 0.0f, time = 0.0f;
    bool have = false;
    const auto askedAt = s.asked;
    double spent = 0.0;
    float lies[64] = {};
    constexpr float kOverFor = 0.07f;
    const auto picture = [&] {
        put();
        const auto t0 = std::chrono::steady_clock::now();
        s.Frame();
        spent += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
        time += 1.0f / hz, ++t.frames;
        t.finite = t.finite && s.finite;
        float move[3];
        for (int i = 0; i < 3; ++i)
            move[i] = s.drawnTip[i] - s.realTip[i];
        const std::vector<Column> gun = ColumnsOf(c.gun, s.drawnGun, s.drawnOrigin);
        std::vector<Column> real = gun;
        for (Column& k : real)
            k.x -= move[0], k.z -= move[2], k.lo -= move[1], k.hi -= move[1];
        const float in = In(w, gun), pressed = In(w, real), over = Over(w, gun), step = have ? solid::Apart(move, moveWas) : 0.0f;
        inFor = in > c.in ? inFor + 1.0f / hz : 0.0f;
        if (in > t.in)
            t.in = in, t.at[0] = time;
        if (c.lateFrom > 0.0f && s.body[0] - start[0] > c.lateFrom && in > t.late)
            t.late = in, t.lateAt = time;
        t.longIn = std::fmax(t.longIn, inFor), t.bad += in > c.in;
        // (Straight up from the hands: lying on something. To the side of a thing it's no top's.)
        // (For so long: behind an edge it goes down again in a few pictures, not in one.)
        lies[t.frames % 64] = pressed > 0.01f && std::hypot(move[0], move[2]) < 0.005f && move[1] > 0.012f ? over : 0.0f;
        float still = FLT_MAX;
        for (int i = 0; i <= static_cast<int>(kOverFor * hz) && i < 64; ++i)
            still = std::fmin(still, t.frames > i ? lies[(t.frames - i) % 64] : 0.0f);
        if (still > t.over)
            t.over = still, t.at[1] = time;
        // (The hand's own way through it: what the gun lay on carries it on, that's no step of its own.)
        const float own = have ? solid::Length(move) - solid::Length(moveWas) : 0.0f;
        (void)own;
        static float handWas[3];
        float handStep = 0.0f, drawnStep[3];
        static float drawnWas[3];
        for (int i = 0; i < 3; ++i)
            drawnStep[i] = s.drawnTip[i] - drawnWas[i];
        handStep = have ? solid::Apart(s.realTip, handWas) : 0.0f;
        const float beyond = have ? std::fmin(step, std::fmax(solid::Length(drawnStep) - handStep, 0.0f)) : 0.0f;
        std::memcpy(handWas, s.realTip, sizeof(handWas)), std::memcpy(drawnWas, s.drawnTip, sizeof(drawnWas));
        if (beyond > t.step)
            t.step = beyond, t.at[2] = time;
        t.most = std::fmax(t.most, solid::Length(move));
        if (g_trace) {
            const solid::Stay& y = s.world.slide.stay;
            std::printf("%6.3f hand (%5.2f %5.2f %5.2f) moved (%5.1f %5.1f %5.1f) in %4.1f over %4.1f step %4.1f; stay %5.1f by %d lift %.1f tops %d near %d best %d (%.3f)%s\n", time, hand[0], hand[1], hand[2], move[0] * 100, move[1] * 100, move[2] * 100, in * 100, over > 1 ? 99.0f : over * 100, beyond * 100,
                        y.up * 100, y.by, s.world.lift[0] * 100, y.tops.n, y.tops.near_, y.tops.best, y.tops.best >= 0 ? y.tops.s[y.tops.best].at[1] + s.world.room.origin[1] - start[1] : 0.0, y.have && y.sure + 12 < y.tops.now ? y.free ? " free" : " unsure" : "");
            if (std::getenv("DOUBTS"))
                for (int k = 0; k < y.tops.doubts; ++k) {
                    const float p[3] = {y.tops.doubt[k][0], 0.0f, y.tops.doubt[k][1]}, a = guntops::Along(y.tops, p) - y.tops.first, x = guntops::Aside(y.tops, p);
                    float da = 9.0f, dx = 9.0f;
                    for (int i = 0; i < y.tops.n; ++i)
                        if (const float ea = std::fabs(y.tops.a[i] - a), ex = std::fabs(y.tops.x[i] - x); ea + 2 * ex < da + 2 * dx)
                            da = ea, dx = ex;
                    std::printf("         doubt %d: %.1f cm on of %d, %.1f aside; the nearest known %.1f on, %.1f aside of it\n", k, a * 100, y.tops.bins, x * 100, da * 100, dx * 100);
                }
            if (std::getenv("TOPS"))
                for (int k = 0; k < y.tops.bins; k += 3)
                    std::printf("         bin %.3f n %d x %.3f %.3f %.3f %.3f y %.3f %.3f %.3f\n", y.tops.first + k * 0.01f, y.tops.bin[k].n, y.tops.bin[k].x[0], y.tops.bin[k].x[1], y.tops.bin[k].x[2], y.tops.bin[k].x[3], y.tops.bin[k].y[0] - hand[1], y.tops.bin[k].y[1] - hand[1], y.tops.bin[k].y[2] - hand[1]);
            if (std::getenv("TOPS"))
                for (int i = 0; i < y.tops.n; ++i)
                    if (const auto& q = y.tops.s[i]; q.hit)
                        std::printf("         top a %.3f x %.3f h %.3f about %.3f from %.3f floor %d age %d\n", guntops::Along(y.tops, q.at), guntops::Aside(y.tops, q.at), q.at[1] + s.world.room.origin[1] - start[1], q.about, q.from + s.world.room.origin[1] - start[1], q.floor, static_cast<int>(100000.0 + s.time * 1000.0) - static_cast<int>(q.seen));
            if (c.free)
                std::printf("       free hand pushed %.1f by %d, its rays %d %d; spent %d\n", s.world.hands[0].pushed * 100, s.world.handBy[0], s.world.rays[solid::kPalm0].hit, s.world.rays[solid::kAhead0].hit, 100000.0 + s.time * 1000.0 < s.world.spentTill);
            std::printf("       held %d arm %d drawn (%.1f %.1f %.1f) left %.2f rays %d why %s |", s.world.slide.held, s.world.slide.armAt, s.world.slide.drawn[0] * 100, s.world.slide.drawn[1] * 100, s.world.slide.drawn[2] * 100, s.world.slide.left, s.world.asks, solid::WhyText(s.world.gun.why));
            for (const solid::Patch& p : s.world.slide.patch)
                if (p.have)
                    std::printf(" {n %.1f %.1f %.1f at %.2f %.2f %.2f tag %d by %d}", p.normal[0], p.normal[1], p.normal[2], p.at[0] - start[0], p.at[1] - start[1], p.at[2] - start[2], p.tag, p.by);
            std::printf("\n");
        }
        std::memcpy(moveWas, move, sizeof(moveWas));
        have = true;
        if (g_tops && s.world.slide.stay.tops.n >= g_tops->n)
            *g_tops = s.world.slide.stay.tops;
    };
    for (const Step& k : c.steps) {
        const float from[3] = {hand[0], hand[1], hand[2]}, was[3] = {way[0], way[1], way[2]};
        const float whole = solid::Apart(from, k.to);
        const int n = static_cast<int>(whole / k.speed * hz + 0.99f), m = k.recorded ? static_cast<int>((std::size(kSteps) - 1) * hz / 72.0f) : static_cast<int>(k.wait * hz + 0.5f);
        const double stood[2] = {s.body[0], s.body[1]};
        for (int i = 1; i <= n + m; ++i) {
            if (k.recorded && i > n) {
                const float at = std::fmin(static_cast<float>(i - n) * 72.0f / hz, static_cast<float>(std::size(kSteps) - 1));
                const int a = static_cast<int>(at), b = std::min(a + 1, static_cast<int>(std::size(kSteps) - 1));
                s.body[0] = stood[0] + (kSteps[a][0] + (kSteps[b][0] - kSteps[a][0]) * (at - a)) * 0.001, s.body[1] = stood[1] + (kSteps[a][1] + (kSteps[b][1] - kSteps[a][1]) * (at - a)) * 0.001;
            }
            const float ease = std::fmin(1.0f, 5.0f / hz), to[3] = {k.walk[0], 0.0f, k.walk[1]};
            for (int j = 0; j < 3; ++j)
                s.walk[j] += (to[j] - s.walk[j]) * ease;
            const float share = i >= n ? 1.0f : static_cast<float>(i) / static_cast<float>(n);
            for (int j = 0; j < 3; ++j) {
                hand[j] = from[j] + (k.to[j] - from[j]) * share;
                if (k.way[0] != 0.0f || k.way[2] != 0.0f)
                    way[j] = was[j] + (k.way[j] - was[j]) * share;
            }
            picture();
        }
    }
    t.rays = static_cast<float>(s.asked - askedAt) / static_cast<float>(t.frames), t.micros = static_cast<float>(spent / t.frames);
    return t;
}

int g_failedBefore = 0, g_before = 0, g_open = 0, g_told = 0, g_slits = 0;
void Judge(const char* id, const std::function<Course()>& make, bool must = true) {
    if (g_only && std::strncmp(g_only, id, std::strlen(g_only)) != 0)
        return;
    // (As it was, once: 72 pictures a second, answers a picture late.)
    float wasIn = g_quick ? 1.0f : 0.0f, wasStep = wasIn;
    std::string was;
    if (!g_quick && (!g_trace || g_which == 0)) {
        g_which = 0;
        const Course c = make();
        const Told t = Play(c, g_trace ? g_hz : 72.0f, g_trace ? g_late : 1, false);
        const bool fails = t.in > c.in + 0.002f || t.over > c.over + 0.002f || t.step > c.step + 0.002f;
        char text[160];
        std::snprintf(text, sizeof(text), " (\"solidtops 0\": %.1f in, %.1f over, a step of %.1f)", t.in * 100, t.over * 100, t.step * 100);
        was = text, wasIn = t.in, wasStep = t.step;
        ++g_before, g_failedBefore += fails;
        if (!must && fails)
            ++g_slits;
        if (g_trace)
            return;
    }
    g_which = 1;
    const Course c = make();
    for (const float hz : {40.0f, 72.0f, 90.0f})
        for (const int late : {1, 2}) {
            if (late > 1 && hz < 60.0f)
                continue;
            if ((g_trace || g_quick) && (hz != g_hz || late != g_late))
                continue;
            const Told t = Play(c, hz, late, true);
            const float few = 72.0f / hz > 1.0f ? 72.0f / hz : 1.0f;
            const float deep = c.wide ? std::fmax(c.in, wasIn) : c.in, far_ = c.wide ? std::fmax(c.step, wasStep) : c.step;
            const bool pass = t.finite && (t.in <= deep || t.longIn <= c.inFor * few) && t.over <= c.over && t.step <= far_ * few + 0.0005f;
            // (As the game is: 72 a second, answers a picture late at the most, 0.6 to 0.9 as measured. The rest is told of, "open" where it's outside of the limits.)
            const bool needed = hz == 72.0f && late == 1;
            if (!needed)
                ++g_told, g_open += !pass;
            char row[200];
            std::snprintf(row, sizeof(row), "%s%s", !needed && !pass ? "OPEN, not counted: " : "", c.what.c_str());
            Report(id, row, pass || !needed, "%.0f a second, answers %d late: %.1f cm in (%.2f s; %.0f ms on end), %.1f over (%.2f s), a step of %.1f (%.2f s); moved %.1f; %.1f rays, %.0f us a picture%s", hz, late, t.in * 100, t.at[0], t.longIn * 1000, t.over * 100, t.at[1], t.step * 100, t.at[2],
                   t.most * 100, t.rays, t.micros, was.c_str());
        }
}

constexpr int kCrate = 875 + 8;  // supplyairdrop_02_cluster's: 0.56 x 0.34 x 0.70 m, its lid torn open: a strip round it, a hole
Box Road() { return Make(-8, 8, -0.5f, 0.0f, -8, 8, 30, 77); }

// The crate on the road at Rock and a Hard Place: its rim 0.39 up. The gun straight down onto it, over its near rim and the hole.
Course OnCrate(const char* what, Gun gun, float speed, float yaw, float tip, float eyes = 1.04f, float deepest = -0.90f) {
    Course c;
    c.what = what;
    c.gun = gun, c.eyes = eyes;
    c.over = 0.009f;  // (a strip a hand wide round a hole, no two of its boards quite of one height: over the hole's corner it lies on both)
    c.place.boxes = {Road()};
    Crate(c.place, kCrate, 0.10f, 0.05f, -0.75f, yaw);
    c.way[1] = tip;
    c.steps = {To(0.10f, eyes < 1.2f ? -0.30f : -0.75f, -0.25f, 0.35f, 0.3f), To(0.10f, eyes < 1.2f ? deepest : -1.40f, -0.25f, speed, 0.5f), To(0.10f, eyes < 1.2f ? -0.30f : -0.75f, -0.25f, speed, 0.3f)};
    return c;
}

void Crates() {
    int n = 0;
    for (const float speed : {0.35f, 1.0f, 2.0f})
        for (const float yaw : {0.0f, 30.0f, 60.0f, 90.0f}) {
            char id[16], what[160];
            std::snprintf(id, sizeof(id), "C%d", ++n), std::snprintf(what, sizeof(what), "the M416 with its launcher down onto a torn crate at %.2f m/s, %.0f degrees to it", speed, yaw);
            Judge(id, [&] { return OnCrate(what, Launcher(), speed, yaw * kDeg, 0.0f); });
        }
    Judge("C20", [&] { return OnCrate("... its muzzle 20 degrees down", Launcher(), 0.35f, 0.0f, -0.36f); }, false);
    Judge("C21", [&] { return OnCrate("... its muzzle 20 degrees up", Launcher(), 0.35f, 0.0f, 0.36f); }, false);
    Judge("C22", [&] { return OnCrate("... standing", Launcher(), 0.6f, 0.0f, 0.0f, 1.6f); });
    Judge("C23", [&] {  // (his head straight over it: down with all of him)
        Course c = OnCrate("... the gun at 0.4 m/s, along the crate over its middle", Launcher(), 0.4f, 0.0f, 0.0f);
        for (Step& s : c.steps)
            s.to[2] += 0.25f;
        return c;
    });
    int k = 30;
    for (const char* gun : {"m249", "pkp", "m240", "m40a5", "mk11", "r870", "asval", "rpk", "scarh"}) {
        char id[16], what[160];
        std::snprintf(id, sizeof(id), "C%d", k++), std::snprintf(what, sizeof(what), "the %s down onto the crate", gun);
        Judge(id, [&] { return OnCrate(what, OfShape(gun), 0.35f, 30.0f * kDeg, 0.0f); }, false);
    }
}

// ---- Two desks 5 cm apart, the gun along the slit, he walks sideways ----
Course Slit(const char* what, Gun gun, float wide, float speed, float hz_ = 0.0f, float yaw = 0.0f, float second = 0.0f) {
    (void)hz_;
    Course c;
    c.what = what, c.gun = gun;
    c.place.boxes = {Road(), Make(-3.0f, -wide * 0.5f, 0.71f, 0.74f, -1.35f, -0.20f), Make(wide * 0.5f, 3.0f, 0.71f, 0.74f + second, -1.35f, -0.20f)};
    if (wide <= 0.12f)
        c.place.slits = {Make(-wide * 0.5f, wide * 0.5f, 0.71f, 0.74f, -1.35f, -0.20f)};
    c.way[0] = std::sin(yaw), c.way[2] = -std::cos(yaw);
    const float walks = 1.2f / speed;
    c.step = wide > 0.10f ? 0.035f : c.step;  // (as wide as is glided over at all)
    c.steps = {To(-0.50f, -0.62f, -0.45f, 0.3f, 0.3f), To(-0.50f, -1.02f, -0.45f, 0.4f, 0.2f), To(-0.50f, -1.02f, -0.45f, 0.3f, walks, speed), To(-0.50f, -1.02f, -0.45f, 0.3f, 0.2f), To(-0.50f, -1.02f, -0.45f, 0.3f, walks, -speed), To(-0.50f, -1.02f, -0.45f, 0.3f, 0.3f)};
    return c;
}
void Slits() {
    int n = 0;
    for (const float wide : {0.02f, 0.05f, 0.08f, 0.11f})
        for (const float speed : {0.5f, 1.0f, 2.0f}) {
            char id[16], what[160];
            std::snprintf(id, sizeof(id), "S%d", ++n), std::snprintf(what, sizeof(what), "along a slit of %.0f cm between two desks, walking over it at %.1f m/s", wide * 100, speed);
            Judge(id, [&] { return Slit(what, OfShape("asval"), wide, speed); }, false);
        }
    // (The office of Comrades, 2026-12-23: the hand 1.05 m under the eye, 1.5 to 2 m/s to the right, a fan's time spent now and then: 6 cm down and 135 mm in the next desk for 13 pictures. With no ray for the tops for 0.15 s
    // after it, as it was, four of these 24 are in the desk.)
    int spent = 30;
    for (const int every : {5, 29})
        for (int moment = 0; moment < 12; ++moment) {
            char id[16], what[160];
            std::snprintf(id, sizeof(id), "S%d", spent++), std::snprintf(what, sizeof(what), "... of 5 cm at 2.0 m/s, every %dth fan's time spent after 3 rays, moment %d", every, moment);
            Judge(id, [&] {
                Course c = Slit(what, OfShape("asval"), 0.05f, 2.0f);
                c.spendEvery = every, c.spendAt = 3, c.spendFrom = moment * every / 12;
                return c;
            }, false);
        }
    // (There again, 2026-12-24, 8 cm in for 2 pictures and back up: his left hand lay on the desk, and a fan's time spent with a free hand at something was no ray for the tops at all for 0.15 s. As it was there: his hand
    // before the desk's edge, the gun's front end over it, held up by the folders on the near desk till he was past them, then over the slit.)
    // Every moment and turn of it.
    const auto inOffice = [&](const char* what, bool free, int every, int moment, int turn, bool ends = false) {
        Course c;
        c.what = what, c.gun = OfShape("asval");
        c.place.boxes = {Road(), Make(-3.0f, -0.03f, 0.71f, 0.74f, -1.90f, -0.50f), Make(0.03f, 3.0f, 0.71f, 0.74f, -1.90f, -0.50f), Make(-0.44f, -0.11f, 0.74f, 1.04f, -1.30f, -0.98f, 52, 12193)};
        c.place.slits = {Make(-0.03f, 0.03f, 0.71f, 0.74f, -1.90f, -0.50f)};
        if (ends)  // (the near desk ends right behind the folders, nothing after it: held back by them over it, his hand past its end)
            c.place.boxes = {Road(), Make(-3.0f, -0.09f, 0.71f, 0.74f, -1.90f, -0.50f), Make(-0.44f, -0.11f, 0.74f, 1.04f, -1.30f, -0.98f, 52, 12193)}, c.place.slits.clear();
        c.steps = {To(-0.52f, -0.80f, -0.488f, 0.4f, 0.4f), To(-0.52f, -0.974f, -0.488f, 0.4f, 0.3f + static_cast<float>(turn) / 72.0f), To(-0.52f, -0.974f, -0.488f, 0.3f, 1.0f), To(-0.52f, -0.974f, -0.488f, 0.3f, 0.3f)};
        c.steps[2].recorded = true;
        c.spendEvery = every, c.spendAt = 14, c.spendFrom = moment, c.free = free, c.lateFrom = 0.44f;
        c.step = 0.09f, c.inFor = every == 13 ? 0.045f : 0.03f;  // (from beside the folders to the hand: gunslide.h's own way home; every 13 is hardly ever a whole fan: a picture more)
        return c;
    };
    // (And with his hand further back, 2026-12-24, 15:56:43 and seven times more: 28 cm before the desks' front edge and 10 cm under their tops, the magazine's front corner alone over them, 26 cm up; he walks to either
    // side over the slit, and it came down 12 cm in three pictures there and up again. How far back: every centimetre.)
    const auto atTheEdge = [&](const char* what, const char* gun, float back, float under, float speed, int every, int moment, int turn) {
        Course c;
        c.what = what, c.gun = OfShape(gun);
        c.place.boxes = {Road(), Make(-3.0f, -0.03f, 0.71f, 0.74f, -1.90f, -0.50f), Make(0.03f, 3.0f, 0.71f, 0.74f, -1.90f, -0.50f)};
        c.place.slits = {Make(-0.03f, 0.03f, 0.71f, 0.74f, -1.90f, -0.50f)};
        const float z = -0.50f + back, y = 0.74f - 1.6f - under, walks = 0.9f / speed;
        c.steps = {To(-0.45f, -0.55f, z, 0.4f, 0.3f), To(-0.45f, y, z, 0.4f, 0.3f + static_cast<float>(turn) / 72.0f), To(-0.45f, y, z, 0.3f, walks, speed), To(-0.45f, y, z, 0.3f, 0.3f), To(-0.45f, y, z, 0.3f, walks, -speed), To(-0.45f, y, z, 0.3f, 0.3f)};
        c.spendEvery = every, c.spendAt = 14, c.spendFrom = moment, c.lateFrom = 0.0f;
        return c;
    };
    if (g_only && std::strncmp(g_only, "W", 1) == 0) {
        const char* const gun = std::getenv("GUN") ? std::getenv("GUN") : "asval";
        int all = 0, bad = 0;
        float worst = 0.0f;
        for (int cm = 0; cm <= 60; cm += 2) {
            std::string line;
            float most = 0.0f, lifted = 0.0f;
            for (const float speed : {0.5f, 1.0f, 1.5f, 2.0f})
                for (const int every : {0, 23}) {
                    float in = 0.0f;
                    int n = 0;
                    for (int turn = 0; turn < 4; ++turn) {
                        if (const char* one = std::getenv("ONE")) {  // "cm speed every turn"
                            int a = 0, e = 0, u = 0;
                            float v = 0;
                            if (std::sscanf(one, "%d %f %d %d", &a, &v, &e, &u) != 4 || a != cm || std::fabs(v - speed) > 0.01f || e != every || u != turn)
                                continue;
                            g_trace = true;
                        }
                        const Told t = Play(atTheEdge("", gun, static_cast<float>(cm) * 0.01f, 0.10f, speed, every, turn * 5, turn), g_hz, g_late, true);
                        in = std::fmax(in, t.in), n += t.in > 0.01f, ++all, bad += t.in > 0.01f, lifted = std::fmax(lifted, t.most);
                    }
                    char say[64];
                    std::snprintf(say, sizeof(say), "  %4.1f (%d)", in * 100, n);
                    line += say, most = std::fmax(most, in), worst = std::fmax(worst, in);
                }
            std::printf("W: %s, his hand %2d cm before the desks' edge (up %4.1f): the most in, cm (how many of 4 walks over 1): 0.5, 1.0, 1.5, 2.0 m/s, each without and with a fan's time spent:%s\n", gun, cm, lifted * 100, line.c_str());
        }
        std::printf("W: %d of %d walks over 1 cm in, the most %.1f cm\n", bad, all, worst * 100);
    }
    if (g_only && std::strncmp(g_only, "V", 1) == 0)
        for (const bool free : {false, true})
            for (const int every : {0, 23, 13}) {
                int bad[2] = {}, n = 0;
                float worst[2] = {}, sum[2] = {};
                for (int moment = 0; moment < std::max(every, 1); ++moment)
                    for (int turn = 0; turn < 4; ++turn, ++n) {
                        if (const char* one = std::getenv("ONE")) {  // "free every moment turn": that walk alone, told picture by picture
                            int f = 0, e = 0, m = 0, u = 0;
                            if (std::sscanf(one, "%d %d %d %d", &f, &e, &m, &u) != 4 || (f != 0) != free || e != every || m != moment || u != turn)
                                continue;
                            g_trace = true;
                        }
                        const Told t = Play(inOffice("", free, every, moment, turn), g_hz, g_late, true);
                        const float its[2] = {t.in, t.late};
                        for (int k = 0; k < 2; ++k)
                            bad[k] += its[k] > 0.015f, worst[k] = std::fmax(worst[k], its[k]), sum[k] += its[k];
                        if ((t.late > 0.015f || t.in > 0.017f) && std::getenv("ROWS"))
                            std::printf("  free %d every %d moment %d turn %d: %.1f cm past them at %.3f s; %.1f in all, %.0f ms on end\n", free, every, moment, turn, t.late * 100, t.lateAt, t.in * 100, t.longIn * 1000);
                    }
                std::printf("V: %s, a fan's time spent every %d: %d walks; at the folders and all: over 15 mm in %d, %.1f cm at the most, %.1f on average; past them, over the slit: over 15 mm in %d, %.1f cm at the most\n",
                            free ? "a free hand on the desk" : "no hand free", every, n, bad[0], worst[0] * 100, sum[0] * 100 / n, bad[1], worst[1] * 100);
            }
    for (int k = 0; k < 24; ++k) {
        static char ids[24][8];
        std::snprintf(ids[k], sizeof(ids[k]), "S%d", 132 + k);
        Judge(ids[k], [&] {
            Course c = inOffice("his steps past the folders, and the desk ends right behind them", k >= 12, k % 12 < 4 ? 0 : k % 12 < 8 ? 23 : 13, (k % 4) * 5, k % 4, true);
            c.over = 0.12f;  // (off its end it comes down as fast as it may)
            return c;
        }, false);
    }
    int office = 60;
    for (const bool free : {false, true})
        for (const int every : {0, 23, 13})
            for (int moment = 0; moment < 12; ++moment) {
                char id[16], what[200];
                std::snprintf(id, sizeof(id), "S%d", office++);
                std::snprintf(what, sizeof(what), "his steps in the office, past the folders and over the slit%s; a fan's time spent after 14 rays every %d, moment %d", free ? ", the free hand on the desk" : "", every, moment);
                Judge(id, [&] { return inOffice(what, free, every, moment * every / 12, moment); }, false);
            }
    Judge("S20", [&] { return Slit("... 30 degrees to it", OfShape("asval"), 0.05f, 1.0f, 0, 30 * kDeg); }, false);
    Judge("S21", [&] { return Slit("... the launcher's gun", Launcher(), 0.05f, 1.0f); }, false);
    Judge("S22", [&] {  // a pallet: slats 10 cm wide, 6 apart
        Course c = Slit("a pallet's slats", Launcher(), 0.05f, 0.7f);
        c.place.boxes = {Road()}, c.place.slits.clear();
        for (int i = -12; i < 12; ++i)
            c.place.boxes.push_back(Make(i * 0.16f, i * 0.16f + 0.10f, 0.70f, 0.72f, -1.3f, -0.2f)), c.place.slits.push_back(Make(i * 0.16f + 0.10f, i * 0.16f + 0.16f, 0.70f, 0.72f, -1.3f, -0.2f));
        return c;
    }, false);
}

// ---- What lies on a desk, and low edges ----
Course Small(const char* what, Gun gun, std::vector<Box> on, float x0, float x1, float speed, float down = -1.00f, float yaw = 0.0f) {
    Course c;
    c.what = what, c.gun = gun;
    c.place.boxes = {Road(), Make(-3.0f, 3.0f, 0.71f, 0.74f, -1.9f, -0.10f)};
    c.place.boxes.insert(c.place.boxes.end(), on.begin(), on.end());
    c.way[0] = std::sin(yaw), c.way[2] = -std::cos(yaw);
    c.steps = {To(x0, -0.62f, -0.45f, 0.3f, 0.3f), To(x0, down, -0.45f, 0.4f, 0.2f), To(x1, down, -0.45f, speed, 0.3f), To(x0, down, -0.45f, speed, 0.3f)};
    return c;
}
void Things() {
    int n = 0;
    for (const float high : {0.01f, 0.025f, 0.05f})
        for (const float speed : {0.35f, 1.0f}) {
            char id[16], what[160];
            std::snprintf(id, sizeof(id), "B%d", ++n), std::snprintf(what, sizeof(what), "along a desk over a book %.1f cm thick at %.2f m/s and back", high * 100, speed);
            Judge(id, [&] { return Small(what, OfShape("asval"), {Make(-0.10f, 0.12f, 0.74f, 0.74f + high, -1.0f, -0.70f, 51, 90)}, -0.45f, 0.45f, speed); }, false);
        }
    Judge("B10", [&] { return Small("... the launcher's gun over a keyboard", Launcher(), {Make(-0.10f, 0.12f, 0.74f, 0.765f, -1.0f, -0.55f, 51, 90)}, -0.45f, 0.45f, 0.5f); }, false);
    Judge("B11", [&] {  // pushed on ahead over a book's near edge
        Course c = Small("... pushed straight ahead over a book", OfShape("asval"), {Make(-0.30f, 0.32f, 0.74f, 0.77f, -1.6f, -1.25f, 51, 90)}, 0.1f, 0.1f, 0.5f);
        c.steps = {To(0.1f, -0.62f, -0.35f, 0.3f, 0.3f), To(0.1f, -1.00f, -0.35f, 0.4f, 0.2f), To(0.1f, -1.00f, -0.80f, 0.5f, 0.3f), To(0.1f, -1.00f, -0.35f, 0.5f, 0.3f)};
        return c;
    }, false);
    // Four folders standing on the desk, 30 cm high, 28 wide, 24 deep: pushed at from in front, from beside, from over them.
    const std::vector<Box> folders = {Make(-0.14f, 0.14f, 0.74f, 1.04f, -1.45f, -1.15f, 52, 90)};
    int f = 0;
    for (const float speed : {0.35f, 0.8f})
        for (const int from : {0, 1, 2}) {
            char id[16], what[160];
            std::snprintf(id, sizeof(id), "F%d", ++f), std::snprintf(what, sizeof(what), "at four folders 30 cm high on the desk, from %s, at %.2f m/s", from == 0 ? "in front" : from == 1 ? "beside" : "over them", speed);
            Judge(id, [&] {
                Course c = Small(what, OfShape("asval"), folders, -0.45f, 0.45f, speed);
                c.inFor = 0.03f, c.over = from == 2 ? 0.014f : 0.007f, c.step = 0.03f;  // (from over them: past their edge it stays up a moment longer since what lay on them is asked about at its very place, 2026-12-24)
                if (from == 0)
                    c.steps = {To(0.05f, -0.70f, -0.25f, 0.3f, 0.3f), To(0.05f, -0.70f, -0.75f, speed, 0.4f), To(0.05f, -0.45f, -0.75f, speed, 0.3f), To(0.05f, -0.70f, -0.75f, speed, 0.3f), To(0.05f, -0.70f, -0.25f, speed, 0.4f)};
                else if (from == 1)
                    c.steps = {To(-0.45f, -0.62f, -0.75f, 0.3f, 0.3f), To(0.05f, -0.62f, -0.75f, speed, 0.4f), To(-0.45f, -0.62f, -0.75f, speed, 0.3f)};
                else
                    c.steps = {To(0.0f, -0.35f, -0.75f, 0.3f, 0.3f), To(0.0f, -0.80f, -0.75f, speed, 0.4f), To(0.30f, -0.80f, -0.75f, speed, 0.4f), To(0.0f, -0.35f, -0.75f, speed, 0.3f)};
                return c;
            }, false);
        }
    // A kerb 14 cm high, crouched; a stair's edge.
    Judge("K1", [&] {
        Course c = Small("over a kerb 14 cm high, crouched, sideways and back", OfShape("asval"), {}, 0, 0, 0.5f);
        c.inFor = 0.03f, c.over = 0.009f;
        c.eyes = 1.04f, c.place.boxes = {Road(), Make(0.0f, 4.0f, 0.0f, 0.14f, -4, 4, 31, 78)};
        c.steps = {To(-0.45f, -0.30f, -0.35f, 0.3f, 0.3f), To(-0.45f, -1.00f, -0.35f, 0.5f, 0.2f), To(0.35f, -1.00f, -0.35f, 0.5f, 0.3f), To(-0.45f, -1.00f, -0.35f, 0.5f, 0.3f)};
        return c;
    }, false);
}

// ---- A free hand anywhere: seeded walks over the crate, the desks and what's on them ----
void Walks() {
    for (int seed = 1; seed <= (g_only ? 40 : 24); ++seed) {
        char id[16];
        std::snprintf(id, sizeof(id), "R%d", seed);
        Judge(id, [&] {
            std::mt19937 dice(static_cast<unsigned>(seed));
            const auto of = [&](float a, float b) { return a + (b - a) * std::uniform_real_distribution<float>(0.0f, 1.0f)(dice); };
            Course c;
            const int where = seed % 3;
            c.gun = seed % 2 ? Launcher() : OfShape(seed % 4 ? "asval" : "m249");
            char what[120];
            std::snprintf(what, sizeof(what), "a hand anywhere for 20 s, %s, seed %d", where == 0 ? "over the crate" : where == 1 ? "over two desks and a slit" : "over a desk with things on it", seed);
            c.what = what;
            c.place.boxes = {Road()};
            const bool low = where == 0;
            // (His barrel swings at up to 2 m/s in these. Over the crate's hole: it's let down into it once that's known to be one, two or three pictures later than on 2026-12-23, and 2 to 5 cm in where it was 5 to 8.)
            c.wide = low, c.in = 0.02f, c.over = low ? 0.041f : 0.035f, c.step = 0.055f;  // (up to 2.8 cm over a desk's things for a moment in some of its wild runs since 2026-12-24, 1.5 before)
            c.eyes = low ? 1.04f : 1.6f;
            if (where == 0)
                Crate(c.place, kCrate, 0.10f, 0.05f, -0.75f, of(0.0f, 1.57f));
            else if (where == 1)
                c.place = Slit("", OfShape("asval"), of(0.02f, 0.11f), 1.0f).place;
            else
                c.place = Small("", OfShape("asval"), {Make(-0.10f, 0.12f, 0.74f, 0.77f, -1.0f, -0.70f, 51, 90), Make(0.25f, 0.45f, 0.74f, 0.75f, -0.9f, -0.5f, 53, 90), Make(-0.60f, -0.30f, 0.74f, 0.79f, -1.2f, -0.75f, 54, 90)}, 0, 0, 1).place;
            c.steps = {To(0.0f, low ? -0.25f : -0.60f, -0.45f, 0.35f, 0.4f)};
            for (float time = 0.0f; time < 20.0f;) {
                Step s = To(of(-0.35f, 0.35f), low ? of(-0.90f, -0.30f) : of(-1.10f, -0.60f), of(-0.60f, -0.30f), of(0.2f, 0.9f), of(0.0f, 0.3f));
                const float yaw = of(-0.6f, 0.6f);
                s.way[0] = std::sin(yaw), s.way[1] = of(-0.3f, 0.25f), s.way[2] = -std::cos(yaw);
                const float* const was = c.steps.back().to;
                time += solid::Apart(was, s.to) / s.speed + s.wait;
                c.steps.push_back(s);
            }
            return c;
        }, false);
    }
}

// What it costs a picture: all of guntops.h's own over a desk with things on it, as full as it gets. (The rays are ground.h's: 4 to 6 us each in the game.)
void Cost() {
    if (g_only && std::strcmp(g_only, "T1") != 0)
        return;
    const Course c = Small("", Launcher(), {Make(-0.10f, 0.12f, 0.74f, 0.77f, -1.0f, -0.70f, 51, 90), Make(0.25f, 0.45f, 0.74f, 0.75f, -0.9f, -0.5f, 53, 90)}, -0.45f, 0.30f, 0.35f);
    static guntops::Tops kept;
    g_tops = &kept;
    Play(c, 72.0f, 1, true);
    g_tops = nullptr;
    float took[4] = {1e9f, 1e9f, 1e9f, 1e9f};
    for (int turn = 0; turn < 40; ++turn) {
        static guntops::Tops t;
        t = kept;
        float where[3], plane[3], slope[2], from[guntops::kAsks][3], to[guntops::kAsks][3], pose[12];
        std::memcpy(pose, kept.drawn, sizeof(pose));
        pose[7] -= 0.3f;
        const float grip[3] = {kept.grip[0], kept.grip[1], kept.grip[2]}, tip[3] = {kept.tip[0], kept.tip[1], kept.tip[2]}, push[3] = {0.0f, 0.3f, 0.0f};
        const auto now = [] { return std::chrono::steady_clock::now(); };
        const auto a = now();
        guntops::Shape(t, pose, c.gun.whole.at, c.gun.whole.n, kept.bore, grip, tip, 1.0f / 72.0f);
        const auto b = now();
        guntops::Settle(t, 0);
        const auto d = now();
        guntops::Need(t, true, 0.0f, where, plane, slope), guntops::Need(t, false, 0.0f, where, plane, slope);
        const auto e = now();
        guntops::Asks(t, push, 0, guntops::kAsks, from, to);
        const auto f = now();
        const auto micros = [](auto x, auto y) { return std::chrono::duration<float, std::micro>(y - x).count(); };
        took[0] = std::fmin(took[0], micros(a, b)), took[1] = std::fmin(took[1], micros(b, d)), took[2] = std::fmin(took[2], micros(d, e)), took[3] = std::fmin(took[3], micros(e, f));
    }
    const float all = took[0] + took[1] + took[2] + took[3];
    Report("T1", "what it costs a picture, its rays not in it", all < 1500.0f, "%.0f us with %d places known: the gun from below %.0f, what's known sorted %.0f, how high %.0f, what to ask %.0f", all, kept.n, took[0], took[1], took[2], took[3]);
}
// The word, and the gun's own numbers as the mod takes them.
void Words() {
    if (g_only && std::strcmp(g_only, "W1") != 0)
        return;
    const struct {
        const char* text;
        bool on;
    } its[] = {{"", true}, {"solidtops 0\n", false}, {"  solidtops 0\r\nsolidwalk 1\r\n", false}, {"// solidtops 0\n", true}, {"solidtops 1", true}, {"solidtops 0\nsolidtops 1\n", true}, {"solidtopsx 0\n", true}, {"solidtops\n", true}};
    bool all = guntopsrun::Read(nullptr);
    for (const auto& i : its)
        all = all && guntopsrun::Read(i.text) == i.on;
    Report("W1", "\"solidtops 0/1\", on with no line", all, "%s", "");
    int known = 0, bad = 0;
    float least = 1.0f, most = 0.0f;
    for (const gunbodies::Body& b : gunbodies::kBodies) {
        static guntopsrun::Low l;
        guntopsrun::Make(l, b.shape, false, nullptr, 0.7f);
        known += l.known;
        const float deep = l.known ? guntopsrun::Deepest(l, 0.0f) : 0.1f;
        least = std::fmin(least, deep), most = std::fmax(most, deep), bad += !(deep > 0.03f && deep < 0.40f);
    }
    static guntopsrun::Low bare, with;
    guntopsrun::Make(bare, "m416", false, nullptr, 0.7f), guntopsrun::Make(with, "m416", true, nullptr, 0.7f);
    Report("W2", "each gun from below", bad == 0 && known >= 30 && bare.known && with.whole.n > bare.whole.n, "%d of %d guns known; their lowest %.1f to %.1f cm under their own middle's line", known, static_cast<int>(std::size(gunbodies::kBodies)), least * 100, most * 100);
}

// Lying with an eye at the sights the tops leave the gun to that eye (gunstay.h TopsKnown; proneaimtest C1: crawling up to a kerb the sights' line went 8.5 mm off it): crawling up to a kerb it's drawn
// where "solidtops 0" has it, in every picture. Off the sights they're there again.
void Lies() {
    if (g_only && std::strcmp(g_only, "L1") != 0)
        return;
    const Gun gun = Launcher();
    static Sim s[2];
    float apart = 0.0f, lifted = 0.0f;
    int asleep = 0, frames = 0, awake = 0;
    for (int on = 0; on < 2; ++on) {
        Sim& m = s[on];
        m.words.gun = true, m.words.whole = on == 1, m.smooth = true, m.parts = true, m.ownParts = gun.parts, m.muzzle = gun.muzzle;
        m.low = gun.whole.at, m.lows = gun.whole.n;
        std::memcpy(m.native, gun.native, sizeof(m.native));
        m.prone = true, m.aligned = 1.0f;
        m.body[1] -= 1.3, m.bodyDrawn[1] = m.body[1];
        const float x = static_cast<float>(m.body[0]), y = static_cast<float>(m.body[1]) + 1.3f, z = static_cast<float>(m.body[2]);
        for (const Box& b : {Make(-8, 8, -0.5f, 0.0f, -8, 8, 30, 77), Make(-3, 3, 0.0f, 0.10f, -4.0f, -1.15f, 31, 77)}) {
            Box at = b;
            at.at[0] += x, at.at[1] += y, at.at[2] += z;
            m.boxes.push_back(at);
        }
        m.grip[0] = 0.0f, m.grip[1] = 1.41f, m.grip[2] = -0.35f;
        m.Run(0.5f);
    }
    for (int k = 0; k < 72 * 3; ++k) {
        for (Sim& m : s) {
            m.walk[2] = k < 72 * 2 ? -0.35f : 0.0f;
            if (k == 72 * 5 / 2)
                m.aligned = 0.0f;
            m.Frame();
        }
        const bool eye = k < 72 * 5 / 2;
        if (eye)
            ++frames, apart = std::fmax(apart, solid::Apart(s[0].drawnTip, s[1].drawnTip)), lifted = std::fmax(lifted, s[1].drawnTip[1] - s[1].realTip[1]), asleep += !s[1].world.slide.stay.tops.on;
        else
            awake += s[1].world.slide.stay.tops.on;
    }
    Report("L1", "lying, an eye at the sights, crawling up to a kerb 10 cm high", apart < 0.0005f && asleep == frames && awake > 30 && lifted > 0.01f, "drawn at most %.1f mm from where \"solidtops 0\" has it (it's lifted by up to %.1f cm); known again %d pictures off the sights", apart * 1000, lifted * 100, awake);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "quick") == 0) {  // (72 pictures a second, answers one late, nothing of how it was)
        g_quick = true, g_hz = 72.0f, g_late = 1, --argc, ++argv;
    }
    if (argc > 1)
        g_only = argv[1];
    if (argc > 3)
        g_trace = true, g_hz = static_cast<float>(std::atof(argv[2])), g_late = std::atoi(argv[3]);
    if (argc > 4)
        g_which = std::atoi(argv[4]);
    Crates();
    Slits();
    Things();
    Walks();
    Cost();
    Words();
    Lies();
    if (!g_quick && !g_only) {
        Report("Z1", "\"solidtops 0\", as it was, fails at most of these places", g_failedBefore * 2 > g_before && g_slits > 0, "%d of %d", g_failedBefore, g_before);
        std::printf("OPEN: %d of the %d rows at 40 and 90 pictures a second and with answers two late are outside of the limits\n", g_open, g_told);
    }
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
