// The gun on a thin top (src/gunstay.h), in solidtest's made-up world (tools/solidtest.cpp taken in whole, its main left out): let down on a desk and pushed on through it, by the very movements that
// failed in the game on 2026-12-23 (sitting walls-1: T4n, T6, T7), the guns with their own hulls. What the tests before this one lacked, each of which let the failure by:
//   - a top 3 cm thick on legs, open below and in front (slideguntest's table is a block down to the floor: from the shoulder there's always something between it and a hand under its top);
//   - rays that begin inside a thing: the game's meet no back face and go on to what's behind it, solidtest's stop where they come out (Through, below);
//   - the hand led further down than the top is thick, held there, and led about under it;
//   - an eye near the sights as the gun comes down (crouched before the desk): then the tops had another rule, 6 cm and let go.
// In every picture:
//   sunk    how deep the lowest of what's over the top (its hull's points, its barrel) is under it, while the hand came from over it
//   over    how far that is over it instead, the gun being held by it
//   leap    a step of the drawn gun past the real hand's own and his: over 5 cm only on the way back into the hands
//   back    how long it's drawn elsewhere than in the hands with that way free, nothing of the gun as they have it nor of the straight way there near anything: 0.15 s and the answers' lateness at the most
// Usage: deskguntest [row [72 1 [L]]] (that row picture by picture, so many a second, its rays' answers so many pictures late; L: by the gun's outline). The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include <array>

#include "../src/gunbodies.h"
#include "../src/gunlow.h"

namespace {

const char* g_only = nullptr;
bool g_quick = false;  // ("quick": only the rows that count, none of those told of)
int g_open = 0, g_told = 0;
bool g_trace = false;
float g_hz = 72.0f;
int g_late = 1;
bool g_whole = false;

// A gun as solidrun.cpp's ReadGun has it, moved so that the hand is at the made-up gun's own place (0, 0, 0), its bore 45 mm over that.
struct Gun {
    float muzzle = 0.0f;
    std::vector<solid::Probe> parts;
    gunlow::Whole whole;                // ... and as the game has it since "solidtops": by its outline from below (gunlowdata.h),
    std::vector<solid::Probe> lowParts;  // its parts by that,
    float native[3] = {};               // and all of it in its own space
};
Gun GunOf(const float (*hull)[3], int N, float gripAt, const char* shape, bool launcher = false) {
    float tip[3] = {0.0f, 0.0f, -1.0f};
    for (int k = 0; k < N; ++k)
        tip[2] = std::fmax(tip[2], hull[k][2]);
    int n = 0;
    for (int k = 0; k < N; ++k)
        if (const float* const p = hull[k]; p[2] > tip[2] - 0.02f)
            tip[0] += p[0], tip[1] += p[1], ++n;
    tip[0] /= static_cast<float>(n), tip[1] /= static_cast<float>(n);
    Gun g;
    g.muzzle = tip[2] - gripAt;
    const auto own = [&](const float* p, float* out) { out[0] = p[0] - tip[0], out[1] = p[1] - tip[1] + 0.045f, out[2] = p[2] - gripAt; };
    solid::Probe guard;
    const float under[3] = {tip[0], tip[1] - 0.036f, tip[2] * 0.6f};
    own(under, guard.at), own(under, guard.points[0]);
    guard.n = 1;
    g.parts.push_back(guard);
    for (int part = 0; part < 3; ++part) {
        const float from = part == 0 ? 0.5f * tip[2] : part == 1 ? -0.08f : -FLT_MAX, to = part == 0 ? FLT_MAX : part == 1 ? 0.5f * tip[2] : -0.08f;
        solid::Probe q;
        for (int k = 0; k < N; ++k)
            if (const float* const p = hull[k]; p[2] >= from && p[2] < to && q.n < solid::Probe::kMost) {
                own(p, q.points[q.n]);
                for (int i = 0; i < 3; ++i)
                    q.at[i] += q.points[q.n][i];
                ++q.n;
            }
        if (!q.n)
            continue;
        for (float& a : q.at)
            a /= static_cast<float>(q.n);
        g.parts.push_back(q);
    }
    gunlow::Make(g.whole, shape, launcher, nullptr);
    solid::Probe its[4];
    const int parts = gunlow::Parts(g.whole, tip[2], its);
    for (int k = 0; k < parts; ++k) {
        for (int i = 0; i < its[k].n; ++i) {
            const float p[3] = {its[k].points[i][0], its[k].points[i][1], its[k].points[i][2]};
            own(p, its[k].points[i]);
        }
        const float p[3] = {its[k].at[0], its[k].at[1], its[k].at[2]};
        own(p, its[k].at);
        g.lowParts.push_back(its[k]);
    }
    for (int i = 0; i < g.whole.n; ++i) {
        const float p[3] = {g.whole.at[i][0], g.whole.at[i][1], g.whole.at[i][2]};
        own(p, g.whole.at[i]);
    }
    g.native[0] = tip[0], g.native[1] = tip[1] - 0.045f, g.native[2] = gripAt;
    return g;
}
Gun OfShape(const char* shape, float gripAt = 0.26f) {
    const gunbodies::Body* const b = gunbodies::For(shape);
    return GunOf(b->spec->hull, b->spec->hullPoints, gripAt, shape);
}
Gun AsVal() { return OfShape("asval"); }
Gun M40() { return OfShape("m40a5"); }
Gun Aks() { return OfShape("aks74u", 0.25f); }

// The game's own rays: one that begins in a thing doesn't meet it at all, and what's behind it is met.
bool Through(const std::vector<Box>& world, const float* a, const float* b, ground::SweepHit& hit, uint32_t flags) {
    std::vector<Box> others;
    others.reserve(world.size());
    uint32_t within = 0;  // (a post of three boxes is one thing: begun in one of them, none of them is met)
    for (const Box& x : world) {
        float axis[3][3];
        Axes(x, axis);
        const float d[3] = {a[0] - x.at[0], a[1] - x.at[1], a[2] - x.at[2]};
        if (x.entity >= 90 && std::fabs(Dot(d, axis[0])) < x.half[0] && std::fabs(Dot(d, axis[1])) < x.half[1] && std::fabs(Dot(d, axis[2])) < x.half[2])
            within = x.entity;
    }
    for (const Box& x : world) {
        float axis[3][3];
        Axes(x, axis);
        const float d[3] = {a[0] - x.at[0], a[1] - x.at[1], a[2] - x.at[2]};
        bool in = true;
        for (int k = 0; k < 3; ++k)
            in = in && std::fabs(Dot(d, axis[k])) < x.half[k];
        if (!in && !(within && x.entity == within))
            others.push_back(x);
    }
    return Cast(others, a, b, hit, flags);
}

Box Make(float x0, float x1, float y0, float y1, float z0, float z1, uint32_t entity = 40, int material = 12633) {
    Box b;
    b.at[0] = 0.5f * (x0 + x1), b.at[1] = 0.5f * (y0 + y1), b.at[2] = 0.5f * (z0 + z1);
    b.half[0] = 0.5f * std::fabs(x1 - x0), b.half[1] = 0.5f * std::fabs(y1 - y0), b.half[2] = 0.5f * std::fabs(z1 - z0);
    b.entity = entity, b.material = material, b.what = ground::kGroup;
    return b;
}

// One command of the hand: to a place from his eyes at so many m/s; or a while with nothing.
struct Step {
    float to[3] = {};
    float speed = 0.3f;
    float wait = 0.0f;   // ... then so long
    float walk[2] = {};  // m/s meanwhile, and in the wait
    float turn = 0.0f;   // degrees a second
    float snap = 0.0f;   // degrees, at once, as it begins
    float down = 0.0f;   // m/s he sinks by (crouching)
    const char* what = "";
};

struct Course {
    const char* what;
    Gun gun;
    std::vector<Box> boxes;
    float eyes = 1.6f;
    std::vector<Step> steps;
    float way[3] = {0, 0, -1};
    int face = 1;              // ... by which of its ways: its top; 0 its side toward +x
    int tops = 1;              // how many of the boxes, from the first, are what it's to lie on
    bool stays = true;         // never under them; false: put there on purpose, never thrown up onto them
    bool ends = false;         // ... at the end it's in the hands
    float over = 0.030f;       // over it at the most
    float sunk = 0.006f;
    bool reload = false;       // a hand at work on it all along
    bool rough = false;        // a hand that trembles, and the game's thread short of time: every seventh ray lost, every fifth picture only 7 of them
    bool off = false;          // weapon.txt "solidwalk 0": nothing of all this
    float leftHanded = 1.0f;
    // No top: he walks along a car's side; no further in any of the boxes than half his step of a picture and 1.2 cm, no step of over 5 cm beyond his own, and the gun does come to them. (Answers three
    // pictures late, as the game's are for a moment at the worst: 3 cm more. They're 0.6 to 0.9 pictures old there as a rule.)
    bool along = false;
    float leapMost = 0.05f;
    const float (*track)[2] = nullptr;  // where he went, 31 ms apart, from the first step on: a walk of the game's own
    int tracked = 0;
    float high = 0.0f;         // all of it so much higher in the level
    int noMap = 0;             // so many pictures, from then on, without the room's way into the world
    float noMapAt = 0.0f;
    bool timed = true;         // ... and how soon it's back is judged
    bool outline = false;      // by its outline alone: no such gun is without one in the game
    float corner = 0.0f;       // (by its outline) so far in a rail's side, a magazine's corner, at the most
    bool snaps = false;        // ... he snaps round: that picture's step is his own, and how far it goes to where it's to be then
};

struct Told {
    float sunk = 0.0f, over = 0.0f, leap = 0.0f, back = 0.0f, most = 0.0f, at[4] = {}, rays = 0.0f, backAt = 0.0f;
    int wrong = 0, frames = 0, held = 0, leaps = 0;
    bool home = false, finite = true, thrown = false, stayed = false;
};

Told Play(const Course& c, float hz, int late, bool whole) {
    Sim s;
    s.hz = hz, s.late = late, s.smooth = true;
    s.words.gun = true, s.words.walk = !c.off, s.words.whole = true;
    s.parts = true, s.ownParts = whole ? c.gun.lowParts : c.gun.parts, s.muzzle = c.gun.muzzle;
    if (whole)
        s.low = c.gun.whole.at, s.lows = c.gun.whole.n, std::memcpy(s.native, c.gun.native, sizeof(s.native));
    s.shoulderX = 0.18f * c.leftHanded;
    if (c.rough)
        s.noise = 0.0006f, s.loseEvery = 7, s.spendEvery = 5, s.spendAt = 7;
    std::memcpy(s.way, c.way, sizeof(s.way));
    s.after = [&](ground::FanAnswer& f, unsigned long long) {
        for (int i = 0; i < f.n; ++i)
            if (!f.lost[i])
                Through(s.boxes, f.asked[i].from, f.asked[i].to, f.hit[i], f.asked[i].flags), f.hit[i].micros = 5.0f;
    };
    s.body[1] += c.high, s.bodyDrawn[1] = s.body[1];
    const double start[3] = {s.body[0], s.body[1], s.body[2]};
    const auto place = [&](float* at) {
        for (int i = 0; i < 3; ++i)
            at[i] += static_cast<float>(start[i]);
    };
    for (Box b : c.boxes)
        place(b.at), s.boxes.push_back(b);
    // (Crouched: the room so much lower.)
    s.body[1] -= 1.6 - c.eyes, s.bodyDrawn[1] = s.body[1];
    float hand[3] = {c.steps[0].to[0], c.steps[0].to[1], c.steps[0].to[2]};
    const auto put = [&] {
        for (int i = 0; i < 3; ++i)
            s.grip[i] = s.head[i] + hand[i];
        // (An eye along its sights, and the room to it: as solidrun.cpp asks.)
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
    s.gunShut = c.reload ? solid::Why::kReload : solid::Why::kHolds;
    Told t;
    float drawnWas[3], tipWas[3], gripWas[3], moveWas[3] = {}, freeFor = 0.0f, overFor = 0.0f, ownWas = 0.0f;
    int without = 0;
    bool have = false, above = c.stays, cameOver = false;
    float time = 0.0f;
    int inFor = 0;
    float nowIn = 0.0f;
    const auto askedAt = s.asked;
    const auto picture = [&](const char* what) {
        put();
        if (c.track) {
            const float at = std::fmin(std::fmax(time - 0.3f + 1.0f / hz, 0.0f) / 0.0313f, static_cast<float>(c.tracked - 1));
            const int k = std::min(static_cast<int>(at), c.tracked - 2);
            for (int i = 0; i < 2; ++i)
                s.walk[i * 2] = static_cast<float>(start[i * 2] + c.track[k][i] + (c.track[k + 1][i] - c.track[k][i]) * (at - static_cast<float>(k)) - c.track[0][i] - s.body[i * 2]) * hz;
        }
        if (without < c.noMap && time >= c.noMapAt)
            s.pictured = false, ++without;
        s.Frame();
        time += 1.0f / hz, ++t.frames;
        t.finite = t.finite && s.finite;
        t.stayed = t.stayed || s.world.slide.stay.was || s.world.slide.stay.top.have;
        float move[3], drawnGrip[3];
        for (int i = 0; i < 3; ++i)
            move[i] = s.drawnTip[i] - s.realTip[i], drawnGrip[i] = s.realGrip[i] + move[i];
        // Its lowest over a top, as it's drawn and as the hands have it: its hull's points, the barrel from the hand on.
        std::vector<std::array<float, 3>> points;
        const auto its = [&](const float* p) {
            float at[3];
            solid::Place(s.drawnGun, p, at);
            points.push_back({at[0] + s.drawnOrigin[0], at[1] + s.drawnOrigin[1], at[2] + s.drawnOrigin[2]});
        };
        for (const solid::Probe& p : c.gun.parts)
            for (int i = 0; i < p.n && !whole; ++i)
                its(p.points[i]);
        for (int i = 0; i < c.gun.whole.n && whole; ++i)
            its(c.gun.whole.at[i]);
        for (int k = 0; k <= 60; ++k)
            points.push_back({drawnGrip[0] + (s.drawnTip[0] - drawnGrip[0]) * k / 60.0f, drawnGrip[1] + (s.drawnTip[1] - drawnGrip[1]) * k / 60.0f - 0.01f, drawnGrip[2] + (s.drawnTip[2] - drawnGrip[2]) * k / 60.0f});
        float sunk = -1.0f, realIn = -1.0f;
        for (const auto& p : points)
            for (int k = 0; k < c.tops; ++k) {
                const Box& b = s.boxes[k];
                float axis[3][3];
                Axes(b, axis);
                const auto in = [&](const std::array<float, 3>& at) {
                    const float d[3] = {at[0] - b.at[0], at[1] - b.at[1], at[2] - b.at[2]};
                    return std::fabs(Dot(d, axis[1 - c.face])) < b.half[1 - c.face] && std::fabs(Dot(d, axis[2])) < b.half[2] ? b.half[c.face] - Dot(d, axis[c.face]) : -1.0f;
                };
                sunk = std::fmax(sunk, in(p));
                realIn = std::fmax(realIn, in({p[0] - move[0], p[1] - move[1], p[2] - move[2]}));
            }
        // (By its outline: how far it'd have to go to be out of it, up or to a side, the least of those, as long as its barrel is over it where it's in: a magazine's front a hair's breadth in a rail's side
        // isn't in it by all its length. The barrel under the top: fallen through, all of it.)
        if (whole && sunk > 0.0f) {
            float least = 0.0f;
            for (int k = 0; k < c.tops; ++k) {
                const Box& b = s.boxes[k];
                float axis[3][3], ways[5] = {};
                Axes(b, axis);
                bool through = false;
                for (const auto& p : points) {
                    const float d[3] = {p[0] - b.at[0], p[1] - b.at[1], p[2] - b.at[2]}, side = Dot(d, axis[1 - c.face]), on = Dot(d, axis[2]), under = b.half[c.face] - Dot(d, axis[c.face]);
                    if (std::fabs(side) >= b.half[1 - c.face] || std::fabs(on) >= b.half[2] || under <= 0.0f)
                        continue;
                    const float share = ((p[0] - drawnGrip[0]) * (s.drawnTip[0] - drawnGrip[0]) + (p[2] - drawnGrip[2]) * (s.drawnTip[2] - drawnGrip[2])) /
                                        std::fmax((s.drawnTip[0] - drawnGrip[0]) * (s.drawnTip[0] - drawnGrip[0]) + (s.drawnTip[2] - drawnGrip[2]) * (s.drawnTip[2] - drawnGrip[2]), 1e-6f);
                    float bore[3];
                    for (int i = 0; i < 3; ++i)
                        bore[i] = (i == 1 ? drawnGrip[1] + (s.drawnTip[1] - drawnGrip[1]) * share : p[i]) - b.at[i];
                    through = through || b.half[c.face] - Dot(bore, axis[c.face]) > 0.0f;
                    const float its[5] = {under, b.half[1 - c.face] - side, b.half[1 - c.face] + side, b.half[2] - on, b.half[2] + on};
                    for (int i = 0; i < 5; ++i)
                        ways[i] = std::fmax(ways[i], its[i]);
                }
                least = std::fmax(least, through || c.face != 1 ? ways[0] : *std::min_element(ways, ways + 5));
            }
            sunk = least;
        }
        cameOver = cameOver || (sunk > -0.10f && sunk < 0.0f);
        const float off = solid::Length(move);
        if (c.along) {
            float deepNow = 0.0f;
            for (const auto& p : points) {
                float in = 0.0f;
                for (const Box& b : s.boxes) {
                    if (b.what == ground::kCharacter)
                        continue;
                    float axis[3][3], least = FLT_MAX;
                    Axes(b, axis);
                    const float d[3] = {p[0] - b.at[0], p[1] - b.at[1], p[2] - b.at[2]};
                    for (int k = 0; k < 3; ++k)
                        least = std::fmin(least, b.half[k] - std::fabs(Dot(d, axis[k])));
                    in = std::fmax(in, least);
                }
                if (in > t.sunk)
                    t.sunk = in, t.at[0] = time;
                deepNow = std::fmax(deepNow, in);
            }
            nowIn = deepNow;
            // (After a snap: how many pictures running.)
            inFor = deepNow > c.sunk ? inFor + 1 : 0;
            t.wrong = std::max(t.wrong, inFor);
        }
        t.most = std::fmax(t.most, off), t.held += off > 0.003f;
        if (c.stays) {
            if (sunk > t.sunk)
                t.sunk = sunk, t.at[0] = time;
            t.wrong += sunk > c.sunk;
            // (Let down on it after a step, a magazine past its edge: that's a moment over it. 0.15 s till guntops.h: no more than 2.8 cm of it in a picture now.)
            overFor = realIn > 0.03f && -sunk > c.over ? overFor + 1.0f / hz : 0.0f;
            if (realIn > 0.03f && sunk > -1.0f && -sunk > t.over && (overFor == 0.0f || overFor > (hz < 60.0f ? 0.35f : 0.20f)))
                t.over = -sunk, t.at[1] = time;
        } else {
            t.thrown = t.thrown || off > 0.05f;
        }
        if (have) {
            const float own = std::fmax(solid::Apart(tipWas, s.realTip), solid::Apart(gripWas, s.realGrip));
            const float step = std::fmin(solid::Apart(drawnWas, s.drawnTip), solid::Apart(move, moveWas)) - own;
            if (step > t.leap)
                t.leap = step, t.at[2] = time;
            // (On its way back into the hands, each picture nearer them.)
            const bool goes = step > 0.05f && step < solid::kFast / hz + 0.01f && off < solid::Length(moveWas);
            ownWas = own;
            if (step > std::fmax(c.leapMost, hz < 60.0f ? std::fmax(own, guntops::Once(1.0f / hz) + 0.02f) : 0.0f) && !goes && !c.snaps)
                ++t.leaps, t.at[3] = time;
        }
        // The way back into the hands: free, the gun as they have it and all the straight way there.
        const float shoulderRoom[3] = {s.shoulderX, 1.4f, 0.05f};
        float shoulder[3];
        s.ToWorld(shoulderRoom, shoulder);
        ground::SweepHit arm;
        bool free = off > 0.003f && !Cast(s.boxes, shoulder, s.realGrip, arm);  // (nor his arm through anything: gunslide.h waits for that)
        const int legs = static_cast<int>(off / 0.02f) + 1;
        for (int n = 0; n <= legs && free; ++n)
            for (const auto& p : points)
                for (const Box& b : s.boxes) {
                    float axis[3][3];
                    Axes(b, axis);
                    const float left = static_cast<float>(n) / static_cast<float>(legs), near_ = 0.03f + ownWas * 1.5f;
                    const float d[3] = {p[0] - move[0] * left - b.at[0], p[1] - move[1] * left - b.at[1], p[2] - move[2] * left - b.at[2]};
                    // (Where it's drawn itself it may be right at what holds it.)
                    const float gap = n == 0 ? -0.002f : n < legs ? 0.0f : near_;
                    free = free && !(std::fabs(Dot(d, axis[0])) < b.half[0] + gap && std::fabs(Dot(d, axis[1])) < b.half[1] + gap && std::fabs(Dot(d, axis[2])) < b.half[2] + gap);
                }
        freeFor = free ? freeFor + 1.0f / hz : 0.0f;
        if (freeFor > t.back)
            t.back = freeFor, t.backAt = time;
        if (g_trace)
            std::printf("%6.3f %-12s hand (%5.2f %5.2f %5.2f)  moved %5.1f (%5.1f %5.1f %5.1f)  sunk %5.1f  real in %5.1f  aligned %.2f  held %d arm %d why %s rays %d\n", time, what, hand[0], hand[1], hand[2], off * 100, move[0] * 100, move[1] * 100, move[2] * 100,
                        sunk * 100, realIn * 100, s.aligned, s.world.slide.held, s.world.slide.armAt, solid::WhyText(s.world.gun.why), s.world.asks);
        if (g_trace) {
            const solid::Stay& y = s.world.slide.stay;
            std::printf("       stay %.1f by %d near %d top %d (%.2f) end %d %d;", y.up * 100, y.by, y.near_, y.top.have, y.top.at[1] - static_cast<float>(start[1]), y.end[0].have, y.end[1].have);
            for (int k = 0; k < 4; ++k)
                std::printf(" %d %.2f drawn %.2f", y.under[k].have, y.under[k].at[1] - static_cast<float>(start[1]), y.drawn[k][1] + static_cast<float>(s.world.room.origin[1] - start[1]));
            for (int k = 0; k < 3; ++k)
                if (const solid::Ray r = solid::Now(s.world, solid::kUnder + k, static_cast<unsigned long long>(100000.0 + s.time * 1000.0)); true)
                    std::printf(" [%d%d %.2f %.2f %.2f>%.2f: %.2f %.2f]", r.have, r.hit, r.from[0] + 0 * s.head[0], r.from[1] + static_cast<float>(s.world.room.origin[1] - start[1]), r.from[2] + static_cast<float>(s.world.room.origin[2] - start[2]), r.to[1] + static_cast<float>(s.world.room.origin[1] - start[1]), r.point[1] + static_cast<float>(s.world.room.origin[1] - start[1]), r.normal[1]);
            for (const solid::Patch& p : s.world.slide.patch)
                if (p.have)
                    std::printf(" {n %.1f %.1f %.1f at %.2f %.2f %.2f tag %d span %.2f %.2f, %.2f %.2f}", p.normal[0], p.normal[1], p.normal[2], p.at[0] - start[0], p.at[1] - start[1], p.at[2] - start[2], p.tag, p.span[0], p.span[1], p.span[2], p.span[3]);
            if (c.along)
                std::printf(" yaw %.0f now in %.1f for %d, in %.1f, a shot %s %.0f back; by", s.bodyYaw / kDeg, nowIn * 100, inFor, t.sunk * 100, solid::StartText(solid::ShotStart(s.world.shot).how), solid::ShotStart(s.world.shot).shortBy * 100);
            for (int k = 0; c.along && k < solid::Slide::kPatches; ++k)
                std::printf(" %d:%d(%d %.2f, %d %.2f)", s.world.slide.patch[k].by, static_cast<int>(100000.0 + s.time * 1000.0) - static_cast<int>(s.world.slide.patch[k].seen), s.world.slide.patch[k].side[0].known, s.world.slide.patch[k].side[0].to, s.world.slide.patch[k].side[1].known, s.world.slide.patch[k].side[1].to);
            std::printf("; over %.1f %.1f %.1f left %.2f %s\n", s.world.slide.drawn[0] * 100, s.world.slide.drawn[1] * 100, s.world.slide.drawn[2] * 100, s.world.slide.left, y.why);
        }
        std::memcpy(drawnWas, s.drawnTip, sizeof(drawnWas)), std::memcpy(tipWas, s.realTip, sizeof(tipWas)), std::memcpy(gripWas, s.realGrip, sizeof(gripWas)), std::memcpy(moveWas, move, sizeof(moveWas));
        have = true;
        t.home = off < 0.003f;
    };
    (void)above;
    for (const Step& k : c.steps) {
        const float from[3] = {hand[0], hand[1], hand[2]};
        const float whole = solid::Apart(from, k.to);
        const int n = static_cast<int>(whole / k.speed * hz + 0.99f), m = static_cast<int>(k.wait * hz + 0.5f);
        s.bodyYaw += k.snap * kDeg;
        for (int i = 1; i <= n + m; ++i) {
            // (He sets off, and stops, in a fifth of a second, as the game has him.)
            const float ease = std::fmin(1.0f, 5.0f / hz), to[3] = {k.walk[0], -k.down, k.walk[1]};
            for (int j = 0; j < 3; ++j)
                s.walk[j] += (to[j] - s.walk[j]) * ease;
            s.stickTurn += (k.turn - s.stickTurn) * ease;
            const float share = i >= n ? 1.0f : static_cast<float>(i) / static_cast<float>(n);
            for (int j = 0; j < 3; ++j)
                hand[j] = from[j] + (k.to[j] - from[j]) * share;
            picture(k.what);
        }
    }
    t.rays = static_cast<float>(s.asked - askedAt) / static_cast<float>(t.frames);
    return t;
}

void Judge(const char* id, const Course& c) {
    if (g_only && std::strcmp(g_only, id) != 0)
        return;
    for (const bool whole : {false, true})  // (by its body's few points; by its outline from below, in its own space, as the game has it: "L")
      for (const float hz : {30.0f, 45.0f, 72.0f, 90.0f, 144.0f})
        for (const int late : {1, 2, 3}) {
            if (whole ? !c.gun.whole.n || c.off : c.outline)
                continue;
            if (static_cast<float>(late) > hz / 22.0f)  // (0.6 to 0.9 pictures in the game: at 30 a second one, at 45 two)
                continue;
            if (g_trace && (hz != g_hz || late != g_late || whole != g_whole))
                continue;
            if (g_quick && !(whole ? hz == 72.0f && late == 1 : late < 3))
                continue;
            const Told t = Play(c, hz, late, whole);
            // (Snapped round: the mod knows of it a picture after the camera's turn. Into a wall no ray had met: in it till the first answer from there is back.)
            // (Under 60 a second no way over is done in 0.15 s with 5 cm a picture: the step goes before the time. What he comes to is learnt two and three times as late, in his own way and in the world's:
            // so much further in for that, a step as long as his own beside it, and along the cars two pictures of getting out of it at once.)
            const bool few = hz < 60.0f;
            const float sunk = std::fmax(c.sunk, whole ? c.corner : 0.0f) + (!few ? 0.0f : c.along ? 0.045f * late : 0.01f);
            // (Two pictures more than the way itself: by its outline what lies on the end goes on further than the four places did, and since 2026-12-24 what comes after the end has to be known first, guntops.h's Doubt; the slow rates wait longest for that.)
            const bool soon = !c.timed || t.back <= 0.15f + static_cast<float>(late + 3) / hz + (few ? 0.1f : 0.0f) + 0.001f;
            const bool pass = soon && (c.snaps ? t.finite && t.wrong <= late + 1 && t.held > 0 : c.along ? t.finite && t.leaps <= (few ? 2 : 0) && t.sunk <= sunk + (late > 2 ? 0.03f : 0.0f) && t.held > t.frames / 20 : c.off ? t.finite && !t.stayed : t.finite && (c.stays ? t.sunk <= sunk && t.over <= c.over + (late > 2 ? 0.04f : 0.0f) : !t.thrown) && t.leaps == 0 && (!c.ends || t.home));
            char its[16], row[200];
            std::snprintf(its, sizeof(its), whole ? "%s L" : "%s", id);
            // (By its outline as guntopstest has it: 72 a second and answers a picture late, as the game is, must be right; the rest is told of.)
            // (Three pictures late is told of too: the game's are one. What isn't known isn't free, so the gun waits that long at every end.)
            const bool needed = whole ? hz == 72.0f && late == 1 : late < 3;
            if (!needed)
                ++g_told, g_open += !pass;
            std::snprintf(row, sizeof(row), "%s%s", !needed && !pass ? "OPEN, not counted: " : "", c.what);
            Report(its, row, pass || !needed, "%.0f a second, answers %d late: %s; %.1f cm in the top at the most (%.2f s; %d of %d pictures wrong), %.1f over it (%.2f s); moved %.1f at the most; a step of %.1f past the hand's own (%.2f s), %d leaps (%.2f s), %.0f ms back into the hands (%.2f s); %s; %.1f rays a picture", hz,
                   late, c.stays ? "it stays on it" : t.thrown ? "MOVED" : "never moved", t.sunk * 100, t.at[0], t.wrong, t.frames, t.over * 100, t.at[1], t.most * 100, t.leap * 100, t.at[2], t.leaps, t.at[3], t.back * 1000, t.backAt, t.home ? "in the hands at the end" : "not in the hands at the end",
                   t.rays);
        }
}

// The office's desk before him: a top 3 cm thick, 0.74 m up, its front edge 0.33 m before his eyes, two frames of legs under it, another desk beside it, a box of files on it, the wall behind it.
std::vector<Box> Desk() {
    return {Make(-0.95f, 0.55f, 0.71f, 0.74f, -1.13f, -0.33f), Make(0.565f, 2.0f, 0.71f, 0.74f, -1.13f, -0.33f),       Make(-0.75f, -0.71f, 0.0f, 0.71f, -1.0f, -0.45f, 41, 12548),
            Make(0.31f, 0.35f, 0.0f, 0.71f, -1.0f, -0.45f, 41, 12548), Make(-4, 4, 0, 3, -1.45f, -1.25f, 43, 1164)};
}

Step To(float x, float y, float z, const char* what = "", float wait = 0.0f, float speed = 0.3f) {
    Step s;
    s.to[0] = x, s.to[1] = y, s.to[2] = z, s.wait = wait, s.what = what, s.speed = speed;
    return s;
}

void Desks() {
    {
        Course c{"T4n: standing, one hand, on through a desk's top, along, back, up", AsVal(), Desk()};
        c.tops = 2, c.ends = true;
        c.steps = {To(0.10f, -0.50f, -0.42f, "over", 0.3f), To(0.10f, -0.85f, -0.42f, "down"), To(0.10f, -1.05f, -0.42f, "down"), To(0.10f, -1.25f, -0.42f, "deep", 0.5f), To(0.35f, -1.05f, -0.42f, "along"), To(-0.10f, -1.05f, -0.42f, "along", 0.3f),
                   To(-0.10f, -1.05f, 0.10f, "back"), To(-0.10f, -0.50f, 0.10f, "up"), To(0.10f, -0.50f, -0.42f, "home", 0.4f)};
        Judge("T4", c);
    }
    {
        Course c{"T6: crouched, one hand, an eye near its sights as it comes down", Aks(), Desk()};
        c.tops = 2, c.eyes = 1.04f, c.ends = true;
        c.steps = {To(0.10f, -0.12f, -0.40f, "over", 0.3f), To(0.10f, -0.35f, -0.45f, "down"), To(0.10f, -0.50f, -0.45f, "down"), To(0.10f, -0.70f, -0.45f, "deep", 0.5f), To(0.30f, -0.60f, -0.45f, "along"), To(-0.10f, -0.60f, -0.45f, "along", 0.3f),
                   To(-0.10f, -0.60f, 0.10f, "back"), To(-0.10f, -0.15f, 0.10f, "up"), To(0.10f, -0.12f, -0.40f, "home", 0.4f)};
        Judge("T6", c);
    }
    {
        Course c{"T7: crouched, both hands", Aks(), Desk()};
        c.tops = 2, c.eyes = 1.04f, c.ends = true;
        c.steps = {To(0.10f, -0.12f, -0.30f, "over", 0.3f), To(0.10f, -0.35f, -0.30f, "down", 0.3f), To(0.10f, -0.55f, -0.30f, "deep", 0.4f), To(-0.05f, -0.55f, -0.30f, "along"), To(0.10f, -0.12f, -0.30f, "home", 0.4f, 0.38f)};
        Judge("T7", c);
    }
    const auto deep = [](const char* what, Gun gun, std::vector<Step> then) {
        Course c{what, gun, Desk()};
        c.tops = 2;
        c.steps = {To(0.10f, -0.50f, -0.42f, "over", 0.3f), To(0.10f, -1.15f, -0.42f, "deep", 0.3f, 0.6f)};
        c.steps.insert(c.steps.end(), then.begin(), then.end());
        return c;
    };
    // The same three with a trembling hand and rays lost.
    {
        Course c = deep("a hand that trembles, rays lost: about under it, out by the front and up", AsVal(), {To(-0.20f, -1.05f, -0.42f, "along", 0.2f), To(-0.10f, -1.05f, 0.10f, "back"), To(-0.10f, -0.50f, 0.10f, "up"), To(0.10f, -0.50f, -0.42f, "home", 0.4f)});
        c.rough = true, c.ends = true, c.sunk = 0.012f, c.over = 0.05f;
        Judge("V1", c);
        c = deep("... let down slowly, and held there for long", Aks(), {To(0.10f, -1.15f, -0.42f, "there", 4.0f), To(0.10f, -0.45f, -0.42f, "up", 0.4f)});
        c.rough = true, c.ends = true, c.sunk = 0.012f;
        Judge("V2", c);
    }
    // A car's bonnet, its top falling away from him by 9 degrees, and toward him; its roof.
    for (const float tilt : {-9.0f, 9.0f}) {
        Course c = deep(tilt < 0.0f ? "a bonnet that rises toward him" : "a bonnet that falls toward him", AsVal(), {To(-0.20f, -1.05f, -0.42f, "along", 0.2f), To(-0.10f, -1.05f, 0.05f, "back"), To(-0.10f, -0.45f, 0.05f, "up"), To(0.10f, -0.45f, -0.42f, "home", 0.4f)});
        Box b = Make(-1.4f, 1.4f, 0.80f, 0.83f, -1.45f, -0.40f);
        b.pitch = tilt * kDeg;
        c.boxes = {b, Make(-1.35f, 1.35f, 0.20f, 0.68f, -1.35f, -0.50f)};
        c.tops = 1, c.ends = true, c.steps[0].to[1] = -0.40f;
        Judge(tilt < 0.0f ? "B1" : "B2", c);
    }
    // A thin partition he stands beside, its near end at his side: the gun pushed through it sideways.
    {
        const auto beside = [](const char* what, Gun gun, float end, std::vector<Step> steps) {
            Course c{what, gun, {Make(-0.18f, -0.15f, 0.0f, 2.2f, -2.5f, end)}};
            c.face = 0, c.ends = true, c.sunk = 0.01f;  // (0.7 cm for the one picture it's met in, learnt as late as any wall)
            c.steps = steps;
            return c;
        };
        Judge("N1", beside("a partition to his left that goes on past him, the hand pushed on through it, and back", AsVal(), 0.8f, {To(0.10f, -0.35f, -0.42f, "beside", 0.3f), To(-0.50f, -0.35f, -0.42f, "through", 0.6f), To(-0.45f, -0.45f, -0.55f, "along", 0.3f), To(0.10f, -0.35f, -0.42f, "home", 0.4f)}));
        Judge("N2", beside("... low, far through, and kept there", Aks(), 0.8f, {To(0.10f, -0.55f, -0.35f, "beside", 0.3f), To(-0.60f, -0.55f, -0.25f, "through", 2.0f), To(-0.50f, -0.30f, -0.30f, "up", 0.3f), To(0.10f, -0.35f, -0.42f, "home", 0.4f)}));
    }
    {
        Course c = deep("with \"solidwalk 0\" nothing of it is asked or known", AsVal(), {});
        c.off = true;
        Judge("O1", c);
    }
    // The same with him getting up, the hand deep in it from over it; and a picture, or three, without the room's way into the world.
    for (int k = 0; k < 6; ++k) {
        static const char* const kWhat[] = {"standing, the hand deep, one picture without the room's way into the world", "... three pictures", "crouched, one picture", "... three pictures", "a wall has the gun back, one picture without that way", "... three pictures"};
        static const char* const kId[] = {"M1", "M2", "M3", "M4", "M5", "M6"};
        Course c = deep(kWhat[k], k == 2 || k == 3 ? Aks() : AsVal(), {To(0.10f, -1.05f, -0.42f, "there", 1.0f), To(0.10f, -0.45f, -0.42f, "up", 0.4f)});
        c.ends = true, c.noMap = k & 1 ? 3 : 1, c.noMapAt = 1.8f;
        if (k == 2 || k == 3)
            c.eyes = 1.04f, c.steps = {To(0.10f, -0.12f, -0.40f, "over", 0.3f), To(0.10f, -0.65f, -0.45f, "deep", 1.5f, 0.6f), To(0.10f, -0.12f, -0.40f, "up", 0.4f)};
        if (k > 3) {
            c.boxes = {Make(-3, 3, 0, 3, -1.2f, -0.9f, 43, 1164)};
            c.stays = false, c.along = true, c.sunk = 0.012f;
            c.steps = {To(0.10f, -0.30f, -0.05f, "stands", 0.3f), To(0.10f, -0.30f, -0.45f, "into it", 2.0f), To(0.10f, -0.30f, -0.05f, "back", 0.4f)};
        }
        Judge(kId[k], c);
    }
    {
        Step up = To(0.10f, -1.15f, -0.42f, "gets up", 0.8f);
        up.down = -0.5f;
        Course c = deep("gets up before it, the hand deep, over a half metre of the level's height", Aks(), {up, To(0.10f, -1.15f, -0.42f, "stands", 0.4f)});
        c.eyes = 1.4f, c.steps[0] = To(0.10f, -0.35f, -0.42f, "over", 0.3f), c.steps[1] = To(0.10f, -1.15f, -0.42f, "deep", 0.3f, 0.6f);
        Judge("W5", c);
    }
    // Fast: a push of 2 m/s down through it and about under it.
    {
        Course c = deep("pushed through at 2 m/s, about under it, out by the front and up", AsVal(), {});
        c.ends = true;
        c.steps = {To(0.10f, -0.50f, -0.42f, "over", 0.3f), To(0.10f, -1.20f, -0.42f, "down", 0.2f, 2.0f), To(-0.40f, -1.10f, -0.50f, "along", 0.0f, 2.0f), To(0.20f, -1.10f, -0.42f, "along", 0.1f, 2.0f), To(0.20f, -0.45f, -0.42f, "up", 0.4f, 2.0f)};
        Judge("F1", c);
    }
    // Off its left end: over it, past it, down to the hand; and back under it, on purpose now: it's not thrown up onto it.
    {
        Course c = deep("off the desk's end sideways, the hand deep", AsVal(), {To(-0.75f, -1.15f, -0.42f, "along", 0.0f, 0.5f), To(-1.20f, -1.15f, -0.42f, "off", 0.4f, 0.5f)});
        c.ends = true;
        Judge("E1", c);
        c = deep("... the hand 75 cm deep", AsVal(), {To(-0.75f, -1.45f, -0.42f, "along", 0.0f, 0.5f), To(-1.20f, -1.45f, -0.42f, "off", 0.6f, 0.5f)});
        c.ends = true, c.steps[1] = To(0.10f, -1.45f, -0.42f, "deep", 0.3f, 0.6f);
        Judge("E2", c);
        // A long way back from a wall: he steps aside past its end.
        Course d{"a wall has the gun 86 cm back, he steps past its end", M40(), {Make(-2.0f, 0.55f, 0.0f, 2.5f, -1.2f, -0.55f, 43, 1164)}};
        d.along = true, d.stays = false, d.sunk = 0.012f + 0.5f * 1.2f / 72.0f;
        Step w = To(0.12f, -0.35f, -0.45f, "aside", 1.0f);
        w.walk[0] = 1.2f;
        d.steps = {To(0.12f, -0.35f, -0.45f, "stands", 0.6f), w, To(0.12f, -0.35f, -0.45f, "stops", 0.4f)};
        Judge("E3", d);
    }
    // He walks off with the hand deep under it: back, and along it.
    {
        Step back = To(0.10f, -1.15f, -0.42f, "walks back", 1.2f);
        back.walk[1] = 1.2f;
        Course c = deep("walks back from it, the hand deep: the gun comes with him", AsVal(), {back, To(0.10f, -1.15f, -0.42f, "stands", 0.4f)});
        c.ends = true, c.over = 0.05f;  // (part after part of it off the edge at a walk: down by one step into the next)
        Judge("W1", c);
        Step along = To(0.10f, -1.15f, -0.42f, "walks along", 0.6f);
        along.walk[0] = 1.2f;
        Judge("W2", deep("walks along it, the hand deep", AsVal(), {along, To(0.10f, -1.15f, -0.42f, "stands", 0.4f)}));
        Step turns = To(0.10f, -1.15f, -0.42f, "turns", 1.0f);
        turns.turn = 60.0f;
        Judge("W3", deep("turns on the spot, the hand deep", Aks(), {turns, To(0.10f, -1.15f, -0.42f, "stands", 0.4f)}));
        Step down = To(0.10f, -1.15f, -0.42f, "crouches", 0.45f);
        down.down = 1.1f;
        Judge("W4", deep("crouches down before it, the hand deep", Aks(), {down, To(0.10f, -1.15f, -0.42f, "stands", 0.4f)}));
    }
    // A reload while it's there; the barrel down, up; the left hand.
    {
        Course c = deep("a reload with the hand deep", AsVal(), {To(-0.10f, -1.05f, -0.42f, "along", 0.3f), To(0.10f, -0.45f, -0.42f, "up", 0.4f)});
        c.reload = true, c.ends = true;
        Judge("L1", c);
        c = deep("the barrel 20 degrees down", AsVal(), {To(-0.20f, -1.05f, -0.45f, "along", 0.3f), To(0.10f, -0.35f, -0.42f, "up", 0.4f)});
        c.way[1] = -0.342f, c.way[2] = -0.940f, c.ends = true;
        c.steps[0].to[1] = c.steps[1].to[1] = -0.35f, c.steps[1].to[1] = -1.15f;
        Judge("P1", c);
        c = deep("the barrel 20 degrees up", Aks(), {To(-0.20f, -1.05f, -0.45f, "along", 0.3f), To(0.10f, -0.45f, -0.42f, "up", 0.4f)});
        c.way[1] = 0.342f, c.way[2] = -0.940f, c.ends = true;
        Judge("P2", c);
        c = deep("the barrel across it, 40 degrees to the left", Aks(), {To(-0.20f, -1.05f, -0.55f, "along", 0.3f), To(0.10f, -0.45f, -0.42f, "up", 0.4f)});
        c.way[0] = -0.643f, c.way[2] = -0.766f, c.ends = true;
        Judge("P3", c);
        c = deep("in the left hand", Aks(), {To(-0.20f, -1.05f, -0.45f, "along", 0.3f), To(0.10f, -0.45f, -0.42f, "up", 0.4f)});
        c.leftHanded = -1.0f, c.ends = true;
        Judge("P4", c);
    }
    // Under it on purpose, from in front, never over it: there as he holds it.
    {
        Course c{"walked under the desk with the gun low: it stays under it", Aks(), Desk()};
        c.stays = false;
        for (Box& b : c.boxes)
            b.at[2] -= 1.2f;
        Step in = To(0.10f, -1.15f, -0.42f, "walks in", 1.1f);
        in.walk[1] = -1.0f;
        c.steps = {To(0.10f, -1.15f, -0.42f, "low", 0.5f), in, To(-0.20f, -1.10f, -0.45f, "along", 0.3f), To(0.10f, -1.02f, -0.42f, "up", 0.5f)};
        Judge("U1", c);
        // ... he gets up 20 cm there, the hand kept as far under the top: over a half metre of the level's own height, where the room's origin goes a metre up, and not.
        for (const float high : {0.0f, 0.2f}) {
            Course d{high > 0.0f ? "... the same 20 cm higher in the level" : "under the desk with the gun, he gets up 20 cm: it's never thrown up onto it", Aks(), c.boxes};
            d.stays = false, d.eyes = 1.04f, d.high = high;
            Step walks = To(0.10f, -0.62f, -0.42f, "walks in", 1.1f), up = To(0.10f, -0.82f, -0.42f, "gets up", 0.0f);
            walks.walk[1] = -1.0f, up.down = -0.3f;
            d.steps = {To(0.10f, -0.62f, -0.42f, "low", 0.5f), walks, up, To(0.10f, -0.82f, -0.42f, "stays", 1.0f)};
            Judge(high > 0.0f ? "U3" : "U2", d);
        }
    }
    // Other thin things.
    const auto on = [](const char* what, Gun gun, std::vector<Box> boxes, int tops, float high, float to) {
        Course c{what, gun, boxes};
        c.tops = tops, c.ends = true;
        c.steps = {To(0.10f, high, -0.42f, "over", 0.3f), To(0.10f, to, -0.42f, "deep", 0.3f), To(-0.20f, to + 0.05f, -0.45f, "along", 0.3f), To(0.05f, to + 0.05f, -0.35f, "along", 0.1f), To(0.10f, high, -0.42f, "up", 0.4f)};
        return c;
    };
    Judge("S1", on("a shelf, 25 cm deep, 2 cm thick", AsVal(), {Make(-1.0f, 1.0f, 1.08f, 1.10f, -0.80f, -0.55f)}, 1, -0.25f, -0.75f));
    Judge("S2", on("a railing's top, 6 cm across", AsVal(), {Make(-2.0f, 2.0f, 0.91f, 0.95f, -0.70f, -0.64f), Make(-0.62f, -0.58f, 0.0f, 0.91f, -0.69f, -0.65f), Make(0.58f, 0.62f, 0.0f, 0.91f, -0.69f, -0.65f)}, 1, -0.40f, -0.95f));
    // The same shelf and railing under guns of every build: a bore high over the hand's own line (the shotguns) and right on it, long magazines, a launcher.
    {
        static char what[24][96];
        int n = 0;
        for (const char* shape : {"r870", "m1014", "g3a3", "sg553", "m4a1", "mp7", "p90", "m416"})
            for (const bool rail : {false, true}) {
                const gunbodies::Body* const b = gunbodies::For(shape);
                const bool launcher = std::strcmp(shape, "m416") == 0;
                std::snprintf(what[n], sizeof(what[0]), "%s under the %s%s", rail ? "a railing's top" : "a shelf", shape, launcher ? " with its launcher" : "");
                char id[16];
                std::snprintf(id, sizeof(id), "G%d", n + 1);
                if (b) {
                    Course c = on(what[n], GunOf(b->spec->hull, b->spec->hullPoints, launcher ? 0.20f : 0.26f, shape, launcher),
                                  rail ? std::vector<Box>{Make(-2.0f, 2.0f, 0.91f, 0.95f, -0.70f, -0.64f)} : std::vector<Box>{Make(-1.0f, 1.0f, 1.08f, 1.10f, -0.80f, -0.55f)}, 1, rail ? -0.40f : -0.25f, rail ? -0.95f : -0.75f);
                    c.outline = true, c.corner = rail ? 0.02f : 0.0f;
                    if (rail && std::strcmp(shape, "m4a1") == 0)
                        c.sunk = 0.02f, c.over = 0.055f;  // (its magazine's corner at the railing's side for 0.3 s, and as it leaves the railing sideways 5.4 cm over it for a moment, since 2026-12-24)
                    Judge(id, c);
                }
                ++n;
            }
    }
    Judge("S3", on("a railing's top under its magazine", Aks(), {Make(-2.0f, 2.0f, 0.91f, 0.95f, -0.64f, -0.57f)}, 1, -0.40f, -0.95f));
    Judge("S4", on("a crate's lid, the crate under it", Aks(), {Make(-0.45f, 0.45f, 0.0f, 0.80f, -1.20f, -0.40f)}, 1, -0.45f, -1.15f));
    Judge("S5", on("a counter with a front", AsVal(), {Make(-1.5f, 1.5f, 1.00f, 1.04f, -0.95f, -0.38f), Make(-1.5f, 1.5f, 0.0f, 1.00f, -0.90f, -0.43f)}, 1, -0.30f, -0.90f));
    {
        Course c = on("lying before a low bench", Aks(), {Make(-0.60f, 0.60f, 0.12f, 0.15f, -0.90f, -0.36f)}, 1, 0.02f, -0.28f);
        c.eyes = 0.36f;
        Judge("S6", c);
    }
    {
        Course c = deep("a box of files on it, the hand to its right and back through it", AsVal(), {To(0.35f, -1.05f, -0.42f, "along", 0.2f), To(-0.10f, -1.05f, -0.42f, "along", 0.3f)});
        c.boxes.push_back(Make(0.22f, 0.40f, 0.74f, 1.02f, -1.10f, -0.85f, 42, 1164));
        Judge("X1", c);
    }
}

// His own ways past the garage's pillar (its middle at 0, 0), of the four walks in which 3 to 6 cm of the muzzle were in it (2026-12-23, 13:31): a comrade stood before it.
constexpr float kFull[][2] = {
    {0.597f, 1.978f}, {0.599f, 1.948f}, {0.603f, 1.888f}, {0.607f, 1.810f}, {0.612f, 1.720f}, {0.617f, 1.621f}, {0.622f, 1.516f}, {0.625f, 1.408f}, {0.626f, 1.297f}, {0.637f, 1.207f},
    {0.642f, 1.106f}, {0.640f, 0.997f}, {0.635f, 0.886f}, {0.624f, 0.772f}, {0.609f, 0.656f}, {0.589f, 0.538f}, {0.629f, 0.446f}, {0.668f, 0.354f}, {0.692f, 0.254f}, {0.696f, 0.147f},
    {0.696f, 0.037f}, {0.684f, -0.076f}, {0.657f, -0.189f}, {0.619f, -0.304f}, {0.573f, -0.418f}, {0.523f, -0.533f}, {0.473f, -0.648f}, {0.426f, -0.765f}, {0.386f, -0.883f},
    {0.355f, -1.000f}, {0.339f, -1.116f}, {0.334f, -1.229f}};
constexpr float kRun[][2] = {
    {0.654f, 2.303f}, {0.653f, 2.262f}, {0.652f, 2.195f}, {0.620f, 2.093f}, {0.567f, 1.968f}, {0.500f, 1.828f}, {0.425f, 1.678f}, {0.322f, 1.425f}, {0.361f, 1.391f}, {0.364f, 1.312f},
    {0.411f, 1.259f}, {0.459f, 1.192f}, {0.497f, 1.122f}, {0.544f, 1.051f}, {0.592f, 0.973f}, {0.640f, 0.891f}, {0.688f, 0.806f}, {0.729f, 0.715f}, {0.758f, 0.617f}, {0.778f, 0.513f},
    {0.784f, 0.404f}, {0.774f, 0.291f}, {0.753f, 0.176f}, {0.715f, 0.063f}, {0.666f, -0.050f}, {0.613f, -0.163f}, {0.565f, -0.280f}, {0.519f, -0.397f}, {0.477f, -0.515f}, {0.443f, -0.633f},
    {0.419f, -0.751f}, {0.408f, -0.867f}, {0.406f, -0.980f}, {0.416f, -1.090f}, {0.433f, -1.196f}, {0.457f, -1.300f}};
constexpr float kVal[][2] = {
    {0.513f, 1.822f}, {0.516f, 1.792f}, {0.520f, 1.734f}, {0.525f, 1.656f}, {0.531f, 1.566f}, {0.538f, 1.469f}, {0.544f, 1.365f}, {0.562f, 1.282f}, {0.575f, 1.187f}, {0.582f, 1.082f},
    {0.585f, 0.973f}, {0.584f, 0.861f}, {0.581f, 0.748f}, {0.573f, 0.633f}, {0.618f, 0.545f}, {0.657f, 0.452f}, {0.696f, 0.359f}, {0.713f, 0.257f}, {0.708f, 0.149f}, {0.685f, 0.038f},
    {0.673f, -0.076f}, {0.646f, -0.191f}, {0.610f, -0.307f}, {0.571f, -0.423f}, {0.530f, -0.540f}, {0.490f, -0.658f}, {0.455f, -0.776f}, {0.427f, -0.895f}, {0.410f, -1.011f},
    {0.402f, -1.126f}, {0.407f, -1.237f}};
constexpr float kValRun[][2] = {
    {0.528f, 2.138f}, {0.530f, 2.104f}, {0.533f, 2.043f}, {0.538f, 1.963f}, {0.511f, 1.851f}, {0.463f, 1.719f}, {0.402f, 1.574f}, {0.333f, 1.420f}, {0.372f, 1.379f}, {0.376f, 1.297f},
    {0.425f, 1.239f}, {0.471f, 1.168f}, {0.515f, 1.079f}, {0.551f, 0.970f}, {0.557f, 0.858f}, {0.568f, 0.748f}, {0.581f, 0.638f}, {0.592f, 0.526f}, {0.634f, 0.428f}, {0.677f, 0.329f},
    {0.702f, 0.224f}, {0.715f, 0.114f}, {0.711f, 0.001f}, {0.695f, -0.115f}, {0.670f, -0.231f}, {0.640f, -0.349f}, {0.605f, -0.467f}, {0.568f, -0.586f}, {0.532f, -0.705f}, {0.499f, -0.825f},
    {0.474f, -0.944f}, {0.455f, -1.062f}, {0.446f, -1.179f}, {0.445f, -1.294f}};

// Along a parked car: its side in pieces that stand out by so much (wheel arches, doors, a mirror, a bumper), the next car behind it, the rifle low in both hands, he so far from it.
void Along() {
    static char names[64][160];
    int n = 0;
    for (const float speed : {1.4f, 3.0f, 3.5f})  // (3.3 to 3.6 is the stick all the way forward, in the game's own records)
        for (const float off : {0.4f, 0.6f, 0.8f})
            for (int hold = off < 0.5f ? 0 : off < 0.7f ? 1 : 2; hold < 3; ++hold) {  // (held further ahead than that it never comes to the car)
                std::snprintf(names[n], sizeof(names[n]), "along a row of cars at %.1f m/s, %.1f m off, %s", speed, off, hold == 0 ? "the gun ahead, low" : hold == 1 ? "the gun turned toward them" : "the gun across to them, low");
                Course c{names[n], M40(), {}};
                c.along = true, c.stays = false, c.sunk = 0.012f + 0.5f * speed / 72.0f, c.leapMost = speed > 3.2f ? 0.06f : 0.05f;  // (5.8 at the most, once in a walk, and only with answers three pictures late)
                const float way[3][3] = {{0.35f, -0.10f, -0.93f}, {0.60f, -0.10f, -0.79f}, {0.85f, -0.20f, -0.50f}};
                std::memcpy(c.way, way[hold], sizeof(c.way));
                const float size = solid::Length(c.way);
                for (float& v : c.way)
                    v /= size;
                // (0.3 to 1 m apart, 5 to 20 cm deep; between two cars a gap of 0.6 m.)
                const float lengths[] = {0.35f, 0.8f, 0.55f, 1.0f, 0.3f, 0.7f}, outs[] = {0.0f, 0.12f, 0.05f, 0.20f, 0.08f, 0.15f};
                float z = 0.2f;
                for (int k = 0; k < 12; ++k) {
                    const float l = lengths[k % 6], out = outs[(k * 5 + 1) % 6];
                    c.boxes.push_back(Make(off + 0.05f - out, off + 1.8f, 0.15f, k % 6 == 4 ? 0.75f : 1.45f, z - l, z, 50 + k / 6, k % 2 ? 1165 : 12104));
                    z -= l + (k == 5 ? 0.6f : 0.0f);
                }
                Step s = To(0.12f, -0.45f, -0.28f, "along", 5.5f / speed);
                s.walk[1] = -speed;
                c.steps = {To(0.12f, -0.45f, -0.28f, "stands", 0.3f), s, To(0.12f, -0.45f, -0.28f, "stops", 0.4f)};
                char id[8];
                std::snprintf(id, sizeof(id), "K%d", ++n);
                Judge(id, c);
            }
    // Turning on the stick beside them, as at the mall's start: at 116 degrees a second.
    {
        Course c{"turning toward a car beside him on the stick, the rifle low", M40(), {Make(0.55f, 2.3f, 0.15f, 1.45f, -2.0f, 0.5f, 50, 1165), Make(0.62f, 2.3f, 0.15f, 1.45f, 0.5f, 1.6f, 51, 12104)}};
        c.along = true, c.stays = false, c.sunk = 0.02f;
        Step s = To(0.12f, -0.45f, -0.28f, "turns", 1.6f);
        s.turn = -116.0f;
        c.steps = {To(0.12f, -0.45f, -0.28f, "stands", 0.3f), s, To(0.12f, -0.45f, -0.28f, "stops", 0.4f)};
        Judge("KT", c);
    }
    // The rifle over a heap, half a metre high, a taller one beside it: turned toward that on the stick; shoved along by somebody else, no hand moved (the mall, 2026-12-23, 13:12:41: 36 cm in a picture; not seen here before the repair either).
    for (int k = 0; k < 3; ++k) {
        static const char* const kWhat[] = {"over a heap, turned at 116 degrees a second toward a taller one", "over a heap, turned at 60 degrees a second", "over a heap, turned and shoved"};
        Course c{kWhat[k], M40(), {Make(-1.0f, 0.75f, 0.0f, 0.52f, -1.6f, -0.45f, 60, 20), Make(0.75f, 2.0f, 0.0f, 1.3f, -1.6f, 0.8f, 61, 20)}};
        c.eyes = 1.04f, c.along = true, c.stays = false, c.sunk = 0.02f;
        Step s = To(0.12f, -0.40f, -0.28f, "goes", 1.3f);
        s.turn = k == 1 ? -60.0f : -116.0f;
        s.walk[0] = k == 2 ? 0.4f : 0.0f;
        c.steps = {To(0.12f, -0.40f, -0.28f, "stands", 0.4f), s, To(0.12f, -0.40f, -0.28f, "stops", 0.4f)};
        char id[8];
        std::snprintf(id, sizeof(id), "H%d", k + 1);
        Judge(id, c);
    }
    // A snap of the stick at a wall, 30 degrees: in no picture in it (walls-1, W7: 11 to 14 cm in for one).
    for (int k = 0; k < 2; ++k) {
        Course c{k ? "a snap turn away from a wall and back to it" : "snap turns beside a wall, along it into it", M40(), {Make(0.55f, 0.8f, 0.0f, 3.0f, -6.0f, 6.0f, 70, 1164)}};
        c.along = true, c.stays = false, c.sunk = 0.02f, c.snaps = true;
        const Step stands = To(0.12f, -0.35f, -0.28f, "stands", 0.5f);
        Step in = To(0.12f, -0.35f, -0.28f, "snap in", 0.5f), out = To(0.12f, -0.35f, -0.28f, "snap out", 0.5f);
        in.snap = -30.0f, out.snap = 30.0f;
        c.steps = k ? std::vector<Step>{stands, in, in, out, in, out, out} : std::vector<Step>{stands, in, in, in, in, in, in};
        Judge(k ? "Z2" : "Z1", c);
    }
    // A six-sided post, the gun in the left hand 45 degrees to the left of his way: past its corner (the garage, G15 to G22: 3 to 6 cm in).
    for (int k = 0; k < 4; ++k) {
        static const char* const kWhat[] = {"past a six-sided post at 3 m/s, the gun left-handed, 45 degrees to it", "... a short gun", "... at 4 m/s", "... at 1.4 m/s"};
        Course c{kWhat[k], k == 1 ? Aks() : AsVal(), {}};
        for (int i = 0; i < 3; ++i) {
            Box b = Make(-0.512f, 0.512f, 0.0f, 3.0f, -0.2956f, 0.2956f, 90, 12108);
            b.at[0] = -0.70f, b.at[2] = -2.2f, b.yaw = 60.0f * static_cast<float>(i) * kDeg;
            c.boxes.push_back(b);
        }
        const float speed = k == 2 ? 4.0f : k == 3 ? 1.4f : 3.0f;
        c.leapMost = speed > 3.8f ? 0.095f : 0.05f;  // (at a run it's to be gone in time: kFast)
        c.along = true, c.stays = false, c.leftHanded = -1.0f, c.sunk = 0.012f + 0.5f * speed / 72.0f;
        c.way[0] = -0.7071f, c.way[1] = 0.0f, c.way[2] = -0.7071f;
        Step s = To(-0.24f, -0.35f, -0.34f, "past", 3.6f / speed);
        s.walk[1] = -speed;
        c.steps = {To(-0.24f, -0.35f, -0.34f, "stands", 0.3f), s, To(-0.24f, -0.35f, -0.34f, "stops", 0.4f)};
        char id[8];
        std::snprintf(id, sizeof(id), "Y%d", k + 1);
        Judge(id, c);
    }
    // ... by his own ways there, the comrade before it.
    for (int k = 0; k < 8; ++k) {
        static const char* const kWhat[] = {"past the garage's pillar as he went, a short gun", "... at a run", "... the AS Val", "... at a run", "past the pillar as he went, no comrade there, a short gun", "... at a run", "... the AS Val", "... at a run"};
        static const float (*const kWays[])[2] = {kFull, kRun, kVal, kValRun};
        static const int kMany[] = {static_cast<int>(std::size(kFull)), static_cast<int>(std::size(kRun)), static_cast<int>(std::size(kVal)), static_cast<int>(std::size(kValRun))};
        const int w = k & 3;
        Course c{kWhat[k], w < 2 ? Aks() : AsVal(), {}};
        c.track = kWays[w], c.tracked = kMany[w];
        const float x = -c.track[0][0], z = -c.track[0][1];
        for (int i = 0; i < 3; ++i) {
            Box b = Make(-0.512f, 0.512f, 0.0f, 3.0f, -0.2956f, 0.2956f, 90, 12108);
            b.at[0] = x, b.at[2] = z, b.yaw = 60.0f * static_cast<float>(i) * kDeg;
            c.boxes.push_back(b);
        }
        for (int i = 0; i < 2 && k < 4; ++i) {
            Box man = Make(-0.23f, 0.23f, 0.0f, 1.8f, -0.23f, 0.23f, 91, 4488);
            man.at[0] = x - 0.20f, man.at[2] = z + 1.02f, man.yaw = 45.0f * static_cast<float>(i) * kDeg, man.what = ground::kCharacter;
            c.boxes.push_back(man);
        }
        c.along = true, c.stays = false, c.leftHanded = -1.0f, c.sunk = 0.02f, c.leapMost = w & 1 ? 0.12f : 0.065f;  // (shoved aside by it meanwhile: his own speed is told a few pictures late. At a run, into the comrade: 12)
        c.way[0] = -0.7071f, c.way[1] = 0.0f, c.way[2] = -0.7071f;
        const float right = w < 2 ? -0.24f : -0.16f;
        c.steps = {To(right, -0.26f, -0.34f, "goes", 0.3f + 0.0313f * static_cast<float>(c.tracked)), To(right, -0.26f, -0.34f, "stands", 0.4f)};
        char id[8];
        std::snprintf(id, sizeof(id), "Q%d", k + 1);
        Judge(id, c);
    }
}

}  // namespace

int main(int argc, char** argv) {
    g_quick = argc == 2 && std::strcmp(argv[1], "quick") == 0;
    g_only = argc > 1 && !g_quick ? argv[1] : nullptr;
    g_trace = argc > 2;
    g_hz = argc > 2 ? static_cast<float>(std::atof(argv[2])) : g_hz, g_late = argc > 3 ? std::atoi(argv[3]) : g_late, g_whole = argc > 4;
    std::printf("deskguntest: the gun stays on a top however far the hand is pushed through it (src/gunstay.h)\n");
    Desks();
    Along();
    std::printf("OPEN: %d of the %d rows by the outline at other rates than the game's are outside of the limits\n", g_open, g_told);
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
