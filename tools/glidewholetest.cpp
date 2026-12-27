// The free hand by one rule on exact faces, the whole hand anew (src/glidewhole.h, weapon.txt "handglide 2"), measured in a made-up world, picture by picture, by all of its skin: never deeper
// than 1.5 mm in anything, never hovering while the real hand presses, no jump, no turn too quick, no to and fro, at the real hand again as soon as the way is free. No game, no headset.
//   glidewholetest                       its own small world's checks (and the big one's places, tools/glideworld.h, where that's in this checkout: its short round)
//   glidewholetest world [place [way]]   every place and way of that (or those whose names have these in them), the worst of each measure
//   glidewholetest trace <place> <way>   one way, picture by picture
//   glidewholetest stands                every way of O20 and O24: he stands (or leans to and fro) and holds his hand far through a board from below, a partition's side: it stays on his side
//   glidewholetest walks [way]           every way of O21 to O23: he walks through a doorway, past a post, past a table's corner, his hand held behind what's there; one of them picture by picture
//   glidewholetest overs [way]           every way of O25: over a box's edge, slowly down before its other face and back (and a partition's, listed only); one of them picture by picture
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../src/glideease.h"
#include "../src/glidewhole.h"
#include "../src/nearfaces.h"
#include "../src/palmflat.h"
#include "../src/shapeprops.h"
#include "palmskinfile.h"
#include "palmworld.h"
#if __has_include("glideworld.h")
#include "glideworld.h"
#define HAVE_WORLD 1
#endif

namespace {

using palmflat::Add;
using palmflat::Less;
using solid::Dot;
using solid::Length;

int g_failed = 0, g_counted = 0;
void Check(const char* name, bool ok, const char* format, ...) {
    char text[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_counted, g_failed += !ok;
    std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", name, text);
}

// How far a point is off all solid there (in it: less than nothing), by the nearest place of each body's faces and the side it's on.
struct Bodies {
    const nearfaces::Near* s = nullptr;
    std::vector<int> near_;
    void Round(const nearfaces::Near& n, const float* at, float round) {
        s = &n;
        near_.clear();
        for (int k = 0; k < n.count; ++k) {
            float p[3];
            if (nearfaces::Closest(n.face[k], at, p) < round)
                near_.push_back(k);
        }
    }
    float Off(const float* x) const {
        float all = 0.03f;
        int things[16], count = 0;
        for (const int k : near_) {
            const int thing = s->face[k].thing;
            bool had = false;
            for (int i = 0; i < count; ++i)
                had = had || things[i] == thing;
            if (!had && count < 16)
                things[count++] = thing;
        }
        for (int i = 0; i < count; ++i) {
            float least = 0.03f, most = 0.0f, high = 0.0f;
            for (const int k : near_) {
                const nearfaces::Face& f = s->face[k];
                if (f.thing != things[i])
                    continue;
                const float over = Dot(f.n, x) - Dot(f.n, f.p[0]);
                if (std::fabs(over) > least + 2e-6f)
                    continue;
                float at[3], off[3];
                const float d = nearfaces::Closest(f, x, at);
                if (d > least + 2e-6f)
                    continue;
                Less(x, at, off);
                const float side = f.sheet ? 1.0f : Dot(f.n, off);
                if (d < least - 2e-6f)
                    most = 0.0f;
                if (std::fabs(side) >= most)
                    most = std::fabs(side), high = side;
                least = std::fmin(least, d);
            }
            all = std::fmin(all, high < 0.0f ? -least : least);
        }
        return all;
    }
};

struct Seen {
    float deepest = 0.0f, hover = 0.0f, step = 0.0f, turn = 0.0f, late = 0.0f, still = 0.0f, stillTurn = 0.0f, finger = 0.0f;
    int fro = 0, hovers = 0;
    float at[8] = {};  // when
    double micros = 0.0, most = 0.0;
    int pictures = 0;
};
constexpr float kHoverMost = 0.0020f;

struct Watch {
    bool have = false;
    double was[3] = {}, realWas[3] = {}, stepWas[3] = {};
    float rows[12] = {}, realRows[12] = {};
    float free_ = 0.0f;
    std::vector<float> drawn;
    float still0[3] = {}, stillRows[12] = {};
    bool stills = false;
};

float TurnOf(const float* a, const float* b) {
    float m[12] = {};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i * 4 + j] = a[i * 4] * b[j * 4] + a[i * 4 + 1] * b[j * 4 + 1] + a[i * 4 + 2] * b[j * 4 + 2];
    return palmflat::Degrees(palmflat::FromRows(m));
}

// One picture looked at. free_: nothing between the drawn hand and the real one.
void Look(Watch& w, Seen& o, const palmflat::HandIn& in, const palmflat::HandOut& out, const nearfaces::Near& n, const glidewhole::State& state, float t, float dt, bool still, bool open, float* deepNow, float* hoverNow) {
    float glove[12], raised[12];
    std::memcpy(raised, in.glove, sizeof(raised));
    raised[7] += in.lift;
    std::memcpy(glove, out.set ? out.glove : raised, sizeof(glove));
    const float(*bones)[12] = out.set ? out.bones : in.bones;
    float palm[3], real[3];
    solid::Place(glove, in.skin->centre, palm), solid::Place(raised, in.skin->centre, real);
    // The skin.
    Bodies b;
    float mid[3];
    solid::Place(glove, in.skin->centre, mid);
    b.Round(n, mid, 0.19f);
    float deepest = 0.0f, nearest = 0.03f;
    int worst = -1;
    for (int i = 0; i < in.skin->count; ++i) {
        float q[3], x[3];
        palmflat::Skinned(in.skin->points[i], bones, q);
        solid::Place(glove, q, x);
        const float d = b.Off(x);
        nearest = std::fmin(nearest, d);
        if (-d > deepest)
            deepest = -d, worst = i;
    }
    (void)worst;
    const auto most = [&](float& a, float v, int k) {
        if (v > a)
            a = v, o.at[k] = t;
    };
    most(o.deepest, deepest, 0);
    const float real_ = [&] {
        Bodies r;
        r.Round(n, real, 0.06f);
        return r.Off(real);
    }();
    const float hover = real_ < -0.010f ? std::fmax(nearest, 0.0f) : 0.0f;
    most(o.hover, hover, 1);
    o.hovers += hover > kHoverMost;
    *deepNow = deepest, *hoverNow = hover;
    double at[3], realAt[3], step[3];
    float l = 0.0f, r = 0.0f;
    for (int i = 0; i < 3; ++i) {
        at[i] = static_cast<double>(palm[i]) + in.origin[i], realAt[i] = static_cast<double>(real[i]) + in.origin[i];
        step[i] = at[i] - w.was[i];
        l += static_cast<float>(step[i] * step[i]), r += static_cast<float>((realAt[i] - w.realWas[i]) * (realAt[i] - w.realWas[i]));
    }
    l = std::sqrt(l), r = std::sqrt(r);
    if (w.have) {
        const bool on = state.c.touches || state.c.on;
        // (Per picture of 1/72 s.)
        const float k = 1.0f / (dt * 72.0f);
        most(o.step, on ? std::fmax(l * k - 2.5f * r * k, 0.0f) : 0.0f, 2);
        most(o.turn, on ? std::fmax((TurnOf(glove, w.rows) - TurnOf(raised, w.realRows)) * k, 0.0f) : 0.0f, 3);
        const double back = step[0] * w.stepWas[0] + step[1] * w.stepWas[1] + step[2] * w.stepWas[2];
        if (on && back < 0.0 && l > 0.003f && std::sqrt(w.stepWas[0] * w.stepWas[0] + w.stepWas[1] * w.stepWas[1] + w.stepWas[2] * w.stepWas[2]) > 0.003)
            ++o.fro, o.at[4] = t;
    }
    const bool away = solid::Apart(palm, real) > 0.002f || TurnOf(glove, raised) > 2.0f;
    w.free_ = open && away ? w.free_ + dt : 0.0f;
    most(o.late, w.free_, 5);
    if (still) {
        float p[3];
        for (int i = 0; i < 3; ++i)
            p[i] = static_cast<float>(at[i] - std::floor(w.still0[i]));
        (void)p;
        if (!w.stills)
            w.stills = true, std::memcpy(w.stillRows, glove, sizeof(glove)), w.still0[0] = palm[0], w.still0[1] = palm[1], w.still0[2] = palm[2];
        most(o.still, solid::Apart(palm, w.still0), 6);
        most(o.stillTurn, TurnOf(glove, w.stillRows), 7);
    } else {
        w.stills = false;
    }
    std::memcpy(w.was, at, sizeof(at)), std::memcpy(w.realWas, realAt, sizeof(at)), std::memcpy(w.stepWas, step, sizeof(step));
    std::memcpy(w.rows, glove, sizeof(glove)), std::memcpy(w.realRows, raised, sizeof(raised));
    w.have = true;
    w.drawn.insert(w.drawn.end(), {static_cast<float>(at[0] - 1254.0), static_cast<float>(at[1] - 66.0), static_cast<float>(at[2] + 838.0)});
}

#ifdef HAVE_WORLD
std::unique_ptr<glidewhole::State> g_state = std::make_unique<glidewhole::State>();
nearfaces::Near g_near;

struct Run {
    Seen seen;
    std::vector<float> drawn;
};
Run Goes(const glideworld::Place& place, const glideworld::Way& way, int model, float fps, bool trace) {
    using namespace glideworld;
    Run r;
    World world = place.world;
    Reader reader;
    Now now;
    glidewhole::Forget(*g_state);
    g_state->c = glidewhole::Core{};
    g_state->w.known = false;
    Watch w;
    float bones[handpose::kBones][12];
    const float dt = 1.0f / fps;
    const palmflat::Skin& skin = palmflat::kSkins[model];
    for (int i = 0; static_cast<float>(i) * dt < way.seconds; ++i) {
        const float t = static_cast<float>(i) * dt;
        world.At(t);
        way.At(t, now);
        const palmflat::HandIn in = HandOf(world, now, skin, (model & 1) != 0, dt, bones);
        float real[3], drawn[3], middle[3], off = 0.0f;
        solid::Place(in.glove, skin.centre, real);
        real[1] += in.lift;
        const bool apart = glidewhole::Drawn(*g_state, in.origin, drawn);
        for (int k = 0; k < 3; ++k)
            middle[k] = apart ? 0.5f * (real[k] + drawn[k]) : real[k], off += apart ? (real[k] - drawn[k]) * (real[k] - drawn[k]) : 0.0f;
        reader.Round(world, in.origin, middle, std::fmin(nearfaces::kLook + 0.5f * std::sqrt(off), 0.75f), g_near);
        palmflat::HandOut out;
        const int rounds = g_state->c.rounds;
        const auto from = std::chrono::steady_clock::now();
        const bool known = glidewhole::Step(*g_state, in, g_near, out);
        const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count();
        r.seen.micros += us, r.seen.most = std::max(r.seen.most, us), ++r.seen.pictures;
        if (!known) {
            std::printf("not known: %s\n", g_state->c.why);
            break;
        }
        bool still = false;
        for (const Still_& q : way.still)
            still = still || (t > q.from + 0.3f && t < q.to);
        // (Free: nothing within the hand's own size of the real one, nor between the two.)
        float palm[3], raised[12];
        std::memcpy(raised, in.glove, sizeof(raised));
        raised[7] += in.lift;
        solid::Place(raised, in.skin->centre, palm);
        bool open = true;
        for (int k = 0; k < g_near.count && open; ++k) {
            float p[3];
            open = nearfaces::Closest(g_near.face[k], palm, p) > 0.17f && !nearfaces::Through(g_near.face[k], in.shoulder, palm) && (!out.set || !nearfaces::Through(g_near.face[k], g_state->c.at, palm));
        }
        float deep, hover;
        const Seen before = r.seen;
        Look(w, r.seen, in, out, g_near, *g_state, t, dt, still, open, &deep, &hover);
        if (trace) {
            const glidewhole::Core& c = g_state->c;
            const double* d = w.was;
            std::printf("%6.3f real %.3f %.3f %.3f drawn %.3f %.3f %.3f | way %.2f %.2f %.2f turn %5.1f share %.2f laid %.2f | in %.1f deep %4.1f hover %4.1f low %4.1f step %4.1f | %s%s%s gives %d%d%d%d%d fng %.0f %.0f %.0f %.0f th %.0f us %.0f\n", static_cast<double>(t),
                        w.realWas[0] - 1254, w.realWas[1] - 66, w.realWas[2] + 838, d[0] - 1254, d[1] - 66, d[2] + 838, static_cast<double>(c.way[0]), static_cast<double>(c.way[1]), static_cast<double>(c.way[2]),
                        static_cast<double>(palmflat::Degrees(c.turned)), static_cast<double>(c.share), static_cast<double>(c.laid), static_cast<double>(c.deep * 100), static_cast<double>(deep * 1000), static_cast<double>(hover * 1000), static_cast<double>(c.low * 1000),
                        std::sqrt(w.stepWas[0] * w.stepWas[0] + w.stepWas[1] * w.stepWas[1] + w.stepWas[2] * w.stepWas[2]) * 1000, c.why, c.touches ? " T" : "", c.rounds != rounds ? " ROUND" : "", c.giveWay[0], c.giveWay[1], c.giveWay[2], c.giveWay[3],
                        c.giveWay[4], static_cast<double>(c.laidAs.finger[0][0]), static_cast<double>(c.laidAs.finger[1][0]), static_cast<double>(c.laidAs.finger[2][0]), static_cast<double>(c.laidAs.finger[3][0]), static_cast<double>(c.laidAs.thumbOut), us);
        }
        if (trace && std::getenv("GW_MORE")) {
            const glidewhole::Core& c = g_state->c;
            const auto less = [&](const float* a, int k) { return static_cast<double>(a[k]) + c.origin[k] - world.base[k]; };
            std::printf("       x %.4f %.4f %.4f g %.4f %.4f %.4f used %.4f %.4f %.4f goes %d comes %d stuck %.2f clear %.2f\n", less(c.x, 0), less(c.x, 1), less(c.x, 2), less(c.g, 0), less(c.g, 1), less(c.g, 2), less(c.used, 0),
                        less(c.used, 1), less(c.used, 2), c.goes, c.comes, static_cast<double>(c.stuck), static_cast<double>(c.clear));
        }
        (void)before;
    }
    r.drawn = w.drawn;
    return r;
}
struct Bad {
    float by;
    std::string what;
};
void Worst(const char* name, std::vector<Bad>& v, float allowed, const char* unit, float k, int show) {
    std::sort(v.begin(), v.end(), [](const Bad& a, const Bad& b) { return a.by > b.by; });
    int over = 0;
    for (const Bad& b : v)
        over += b.by > allowed;
    std::printf("%s: %d of %d ways over %.1f %s\n", name, over, static_cast<int>(v.size()), static_cast<double>(allowed * k), unit);
    for (int i = 0; i < show && i < static_cast<int>(v.size()) && v[static_cast<size_t>(i)].by > allowed; ++i)
        std::printf("      %7.2f  %s\n", static_cast<double>(v[static_cast<size_t>(i)].by * k), v[static_cast<size_t>(i)].what.c_str());
}
// Returns how many ways are over in: skin, hover, step, turn, to and fro, late, still.
void World_(const char* placed, const char* called, int every, int models, int show, int* over) {
    std::vector<Bad> bad[8];
    std::map<std::string, int> failing;
    double sum = 0.0, most = 0.0;
    long pictures = 0;
    int k = 0;
    for (const std::string& name : glideworld::Names()) {
        if (placed && name.find(placed) == std::string::npos)
            continue;
        const glideworld::Place p = glideworld::PlaceNamed(name);
        if (!p.there)
            continue;
        for (const glideworld::Way& way : p.ways) {
            if ((called && way.name.find(called) == std::string::npos) || k++ % every)
                continue;
            for (int m = 0; m < models; ++m) {
                const int model = models == 1 ? (k / every) % 6 : m;
                const Run r = Goes(p, way, model, 72.0f, false);
                const Seen& s = r.seen;
                const float v[8] = {s.deepest, s.hover, s.step, s.turn, static_cast<float>(s.fro), s.late, s.still, s.stillTurn};
                static const float allowed[8] = {0.0015f, kHoverMost, 0.003f, 7.0f, 0.5f, 0.15f, 0.002f, 1.0f};
                for (int i = 0; i < 8; ++i) {
                    char text[300];
                    std::snprintf(text, sizeof(text), "%s | %s (hand %d) at %.2f s%s%s", name.c_str(), way.name.c_str(), model, static_cast<double>(s.at[i]), i == 1 ? ", pictures " : "", i == 1 ? std::to_string(s.hovers).c_str() : "");
                    bad[i].push_back({v[i], text});
                    if (v[i] > allowed[i])
                        ++failing[name];
                }
                sum += s.micros, most = std::max(most, s.most), pictures += s.pictures;
            }
        }
    }
    static const char* const names[8] = {"deepest skin", "hovers", "a step past 2.5 times the real hand's", "its turn a picture", "to and fro", "late at the real hand", "still: moves", "still: turns"};
    static const float limits[8] = {0.0015f, kHoverMost, 0.003f, 7.0f, 0.5f, 0.15f, 0.002f, 1.0f}, scale[8] = {1000, 1000, 1000, 1, 1, 1000, 1000, 1};
    static const char* const units[8] = {"mm", "mm", "mm", "degrees", "times", "ms", "mm", "degrees"};
    for (int i = 0; i < 8; ++i) {
        Worst(names[i], bad[i], limits[i], units[i], scale[i], show);
        if (over) {
            over[i] = 0;
            for (const Bad& b : bad[i])
                over[i] += b.by > limits[i];
        }
    }
    if (show > 0) {
        std::printf("by place:");
        for (const auto& f : failing)
            std::printf(" %s %d", f.first.c_str(), f.second);
        std::printf("\n");
    }
    std::printf("cost: %.1f us a picture, %.0f the most, %ld pictures\n", sum / std::max(pictures, 1L), most, pictures);
}
#endif

// ---- Its own small world: a box, its lid 0.5 by 0.4, a hand by a few places over it. Less the world's origin. ----
nearfaces::Near Box(const float* low, const float* high) {
    nearfaces::Near n;
    n.have = n.whole = true, n.serial = 1;
    for (int axis = 0; axis < 3; ++axis)
        for (int side = 0; side < 2; ++side) {
            const int u = (axis + 1) % 3, v = (axis + 2) % 3;
            float c[4][3];
            for (int k = 0; k < 4; ++k) {
                c[k][axis] = side ? high[axis] : low[axis];
                c[k][u] = (k == 1 || k == 2) ? high[u] : low[u];
                c[k][v] = k >= 2 ? high[v] : low[v];
            }
            for (int t = 0; t < 2; ++t) {
                nearfaces::Face& f = n.face[n.count++];
                f = nearfaces::Face{};
                const int a = 0, b = t + 1, d = t + 2;
                std::memcpy(f.p[0], c[a], 12), std::memcpy(f.p[1], c[side ? b : d], 12), std::memcpy(f.p[2], c[side ? d : b], 12);
                f.n[axis] = side ? 1.0f : -1.0f;
                f.thing = 1, f.material = 4;
            }
        }
    nearfaces::Join(n);
    return n;
}
struct Hand_ {
    std::unique_ptr<glidewhole::State> state = std::make_unique<glidewhole::State>();
    palmworld::RealHand real;
    float bones[handpose::kBones][12], was[3] = {}, step = 0.0f, deepest = 0.0f, gap = 0.0f, drawn[3] = {}, down[3] = {}, tracked[3] = {};
    int skin = 0, pictures = 0;
    std::vector<std::array<float, 3>> points;  // its skin as drawn
    bool known = false, set = false;
    double lift = 0.0;
    float along[3] = {0, 0, 1}, facing[3] = {0, -1, 0}, curl = 0.0f, shoulder[3] = {0.1f, 0.45f, -0.45f}, lowest = 0.0f;
    void Go(const nearfaces::Near& n, const float* low, const float* high, float x, float y, float z, float dt = 1.0f / 72.0f, bool open = true) {
        const palmflat::Skin& s = palmflat::kSkins[skin];
        palmflat::HandIn in;
        real.palm[0] = x, real.palm[1] = y - static_cast<float>(lift), real.palm[2] = z;
        std::memcpy(real.facing, facing, 12), std::memcpy(real.fingers, along, 12);
        palmworld::Relaxed(real, curl);
        std::memcpy(bones, real.bones, sizeof(bones));
        palmworld::GloveOf(real, s, (skin & 1) != 0, in.glove);
        in.open = open, in.haveShoulder = true, in.skin = &s, in.bones = bones, in.dt = dt, in.lift = static_cast<float>(lift);
        std::memcpy(in.shoulder, shoulder, sizeof(shoulder));
        palmflat::HandOut out;
        known = glidewhole::Step(*state, in, n, out);
        set = out.set;
        in.glove[7] += in.lift;  // (nobody's hand is still lifted onto the floor he's on)
        const float* glove = out.set ? out.glove : in.glove;
        const float(*b)[12] = out.set ? out.bones : in.bones;
        float at[3];
        solid::Place(glove, s.centre, at);
        solid::Place(in.glove, s.centre, tracked);
        solid::Turn(glove, s.down, down);
        step = pictures++ ? solid::Apart(at, was) : 0.0f;
        std::memcpy(was, at, 12), std::memcpy(drawn, at, 12);
        // (In the box: how deep by its nearest side; else how far off it.)
        deepest = 0.0f, gap = lowest = FLT_MAX;
        points.resize(static_cast<size_t>(s.count));
        for (int i = 0; i < s.count; ++i) {
            float q[3], p[3], in_ = FLT_MAX, off = 0.0f;
            palmflat::Skinned(s.points[i], b, q);
            solid::Place(glove, q, p);
            points[static_cast<size_t>(i)] = {p[0], p[1], p[2]};
            lowest = std::fmin(lowest, p[1]);
            for (int k = 0; k < 3; ++k) {
                const float d = std::fmax(low[k] - p[k], p[k] - high[k]);
                in_ = std::fmin(in_, -d), off += d > 0.0f ? d * d : 0.0f;
            }
            deepest = std::fmax(deepest, in_), gap = std::fmin(gap, in_ > 0.0f ? 0.0f : std::sqrt(off));
        }
    }
};
// From one rule to another, and a hand held still.
void Eases(const nearfaces::Near& box, const float* low, const float* high) {
    glideease::State s;
    palmflat::HandIn in;
    float bones[handpose::kBones][12] = {};
    for (int b = 0; b < handpose::kBones; ++b)
        bones[b][0] = bones[b][5] = bones[b][10] = 1.0f;
    in.skin = &palmflat::kSkins[0], in.open = true, in.bones = bones, in.dt = 1.0f / 72.0f;
    in.glove[0] = in.glove[5] = in.glove[10] = 1.0f;
    float was = 0.0f, most = 0.0f, last = 0.0f;
    bool as = true;
    for (int i = 0; i < 90; ++i) {
        palmflat::HandOut out;
        const bool glides = i < 30;
        if (glides)  // (5 cm up on something; then the other rule has it as tracked)
            out.set = true, std::memcpy(out.glove, in.glove, sizeof(out.glove)), out.glove[7] += 0.05f, std::memcpy(out.bones, bones, sizeof(bones));
        glideease::Over(s, glides, in, out);
        const float y = out.set ? out.glove[7] : in.glove[7];
        as = as && (!glides || y == 0.05f);
        if (i > 0)
            most = std::fmax(most, std::fabs(y - was));
        was = last = y;
    }
    Check("O11", as && most < 0.015f && last == 0.0f, "from one rule to another 5 cm off it: at most %.1f mm a picture, there at the end (%.2f mm)", static_cast<double>(most * 1000), static_cast<double>(last * 1000));
    Hand_ h;
    for (int i = 0; i < 60; ++i)
        h.Go(box, low, high, 0.0f, std::fmax(0.10f - 0.0025f * static_cast<float>(i), -0.03f), 0.0f);
    float moved = 0.0f, at[3] = {};
    for (int i = 0; i < 100; ++i) {
        const float shake = 0.0005f * std::sin(static_cast<float>(i) * 1.7f);
        h.Go(box, low, high, shake, -0.03f, shake);
        if (i > 60)
            moved = std::fmax(moved, solid::Apart(at, h.drawn));
        std::memcpy(at, h.drawn, sizeof(at));
    }
    Check("O12", moved < 1e-6f && h.known, "he holds still, trembling by half a millimetre: it lies still (%.6f mm)", static_cast<double>(moved * 1000));
}
// The ground, one skin of it, among a box's faces.
void Ground(nearfaces::Near& n) {
    for (int k = 0; k < 2; ++k) {
        nearfaces::Face& f = n.face[n.count++];
        f = nearfaces::Face{};
        const float c[4][3] = {{-4, 0, -4}, {-4, 0, 4}, {4, 0, 4}, {4, 0, -4}};
        std::memcpy(f.p[0], c[0], 12), std::memcpy(f.p[1], c[k + 1], 12), std::memcpy(f.p[2], c[k + 2], 12);
        f.n[1] = 1.0f, f.thing = 2, f.material = 16657, f.sheet = true;
    }
    nearfaces::Join(n);
}
// He crawls at 1 m/s past a crate, his hand held 4 or 16 cm under the ground: it's left behind the crate, and an arm's length off it's at the real one the next picture, on the ground, not back
// through the crate.
void LeftBehind() {
    const float low[3] = {-0.35f, -0.02f, 0.0f}, high[3] = {0.35f, 0.42f, 0.6f};
    nearfaces::Near n = Box(low, high);
    Ground(n);
    for (const float under : {0.04f, 0.16f}) {
        Hand_ h;
        float deepest = 0.0f, lowest = 0.0f, off = 0.0f, last[3] = {};
        int leaps = 0, through = 0;
        for (int i = 0; i < 260; ++i) {
            const float t = static_cast<float>(i) / 72.0f, z = -0.8f + 1.0f * std::fmax(t - 0.6f, 0.0f), y = std::fmax(0.12f - 0.5f * t, -under);
            h.shoulder[0] = 0.10f, h.shoulder[1] = 0.25f, h.shoulder[2] = z - 0.36f;
            h.Go(n, low, high, 0.0f, y, z);
            deepest = std::fmax(deepest, h.deepest), lowest = std::fmin(lowest, h.lowest);
            through += h.deepest > 0.0015f || h.lowest < -0.0015f;
            leaps += i > 0 && solid::Apart(last, h.drawn) > 0.08f;
            std::memcpy(last, h.drawn, sizeof(last));
            if (i > 240)
                off = std::fmax(off, std::hypot(h.drawn[0] - h.tracked[0], h.drawn[2] - h.tracked[2]));
        }
        Check("O14", through == 0 && leaps <= 1 && off < 0.05f, "crawling past a crate at 1 m/s, the hand %.0f cm under the ground: %.1f mm in the crate and %.1f in the ground at the most, %d leaps, then %.0f mm from the real one", static_cast<double>(under * 100),
              static_cast<double>(deepest * 1000), static_cast<double>(-lowest * 1000), leaps, static_cast<double>(off * 1000));
    }
}
// He crawls through a crate the game's physics doesn't know, so it doesn't stop him (filmed 2026-12-24: his hand stayed behind by up to 1.2 m, then lay in it for 10 s): not there for his hand from
// when his shoulder is in it till they're out (shapeprops.h, In), or he alone for so long: a hand still in it begins anew on his side of it.
void Through() {
    const float low[3] = {-0.35f, -0.02f, 0.0f}, high[3] = {0.35f, 0.42f, 0.6f};
    nearfaces::Near with = Box(low, high), without;
    Ground(with);
    without.have = without.whole = true;
    Ground(without);
    solidprops::Thing crate;
    crate.of = 1;
    std::memcpy(crate.own.lo, low, 12), std::memcpy(crate.own.hi, high, 12);  // (its place and its way back: none)
    for (int k = 0; solidprops::data::kParts[k].kind != solidprops::kBox; ++k)
        crate.part = static_cast<uint16_t>(k + 1);
    for (const float speed : {0.35f, 1.0f})
        for (const float ahead : {0.36f, -0.20f}) {  // the hand ahead of his shoulder; or trailing behind it, and he stops just past the crate
            Hand_ h;
            shapeprops::In in;
            shapeprops::Him him;
            him.have[0] = true;
            float far_ = 0.0f, after = 0.0f, deepest = 0.0f, step = 0.0f, inFor = 0.0f, outFor = 0.0f;
            int anew = 0;
            for (int i = 0; i < 1400; ++i) {
                const float t = static_cast<float>(i) / 72.0f, at = -0.9f + speed * std::fmax(t - 0.5f, 0.0f), z = ahead < 0.0f ? std::fmin(at, high[2] + 0.06f) : at, y = std::fmax(0.12f - 0.5f * t, -0.04f);
                if (at > high[2] + 1.6f)
                    break;
                const bool he = z > low[2] && z < high[2];
                inFor = he ? inFor + 1.0f / 72.0f : 0.0f, outFor = z > high[2] ? outFor + 1.0f / 72.0f : 0.0f;
                h.shoulder[0] = 0.10f, h.shoulder[1] = 0.25f, h.shoulder[2] = z;
                const float palm[3] = {0.0f, y, z + ahead};
                std::memcpy(him.shoulder[0], h.shoulder, 12), std::memcpy(him.palm[0], palm, 12);
                const bool gone = in.Is(1, crate, him, 1000 + static_cast<unsigned long long>(t * 1000.0f));
                if (in.Anew(0))
                    glidewhole::Forget(*h.state), ++anew;
                const float before[3] = {h.drawn[0], h.drawn[1], h.drawn[2]};
                h.Go(gone ? without : with, low, high, palm[0], palm[1], palm[2]);
                const float off = std::hypot(h.drawn[0] - h.tracked[0], h.drawn[2] - h.tracked[2]);
                far_ = std::fmax(far_, off);
                if ((inFor > 0.0f || outFor > 0.0f) && off > 0.05f)  // (along the ground it goes no faster than ever)
                    after += 1.0f / 72.0f;
                if (outFor > static_cast<float>(shapeprops::kOutForMs) * 0.001f + 0.1f || (z < low[2] && i > 0))
                    deepest = std::fmax(deepest, h.deepest);
                if (i > 0 && !(anew && outFor > 0.0f))
                    step = std::fmax(step, solid::Apart(before, h.drawn));
            }
            Check("O26", far_ < (ahead > 0.0f ? ahead + 0.20f : 0.30f) && (ahead < 0.0f || after < 0.8f) && deepest < 0.0015f && step < 0.10f && anew == (ahead < 0.0f),
                  "he crawls through a crate at %.2f m/s, his hand %.0f cm %s him: at most %.0f cm off, for %.2f s more than 5 cm once he's in it himself, %.1f mm in it otherwise, %.0f mm a picture, begun anew %d times",
                  static_cast<double>(speed), static_cast<double>(std::fabs(ahead) * 100), ahead < 0.0f ? "behind" : "ahead of", static_cast<double>(far_ * 100), static_cast<double>(after), static_cast<double>(deepest * 1000),
                  static_cast<double>(step * 1000), anew);
        }
}
// Rubbed along the ground straight at a crate's upright edge and 21 cm on through it, as in the game (2026-12-23, 23:03): one finger comes past the edge, the others stand against the other
// face. It comes back off that and goes on along a side: not left there, no leap, not to and fro.
void Foot() {
    const float low[3] = {-0.65f, -0.06f, -0.65f}, high[3] = {0.0f, 0.42f, 0.0f};
    nearfaces::Near n = Box(low, high);
    Ground(n);
    for (const float speed : {0.35f, 1.0f})
        for (const float turned : {-0.31f, 0.0f, 0.31f, 0.707f}) {
            Hand_ h;
            h.along[0] = -std::sqrt(1.0f - turned * turned), h.along[1] = 0.0f, h.along[2] = -turned;
            float deepest = 0.0f, leap = 0.0f, stood = 0.0f, longest = 0.0f, before[3] = {}, last[3] = {};
            int fro = 0;
            for (int i = 0;; ++i) {
                const float t = static_cast<float>(i) / 72.0f, s = t < 1.0f ? 0.155f : 0.155f - speed * (t - 1.0f), y = std::fmax(0.12f - 0.4f * t, -0.11f);
                if (s < -0.215f)
                    break;
                h.Go(n, low, high, s * 0.7071f, y, s * 0.7071f);
                deepest = std::fmax(deepest, h.deepest);
                float step[3];
                Less(h.drawn, last, step);
                if (t > 1.0f) {
                    leap = std::fmax(leap, h.step - speed / 72.0f);
                    fro += Dot(step, before) < 0.0f && Length(step) > 0.004f && Length(before) > 0.004f;
                    stood = h.step < 0.0005f && s < -0.04f ? stood + 1.0f / 72.0f : 0.0f, longest = std::fmax(longest, stood);
                }
                std::memcpy(before, step, 12), std::memcpy(last, h.drawn, 12);
            }
            const float aside = std::fabs(h.drawn[0] - h.drawn[2]);
            const bool askew = turned > 0.2f && turned < 0.5f;  // (as in the game; straight at the edge it may as well stand there)
            Check("O13", deepest < 0.0015f && leap < 0.025f && fro <= 2 && (!askew || (longest < 0.15f && aside > 0.08f)),
                  "straight at a crate's upright edge along the ground, %.2f m/s, its fingers %.0f degrees off square to its side: %.1f mm in, %.0f mm a picture past the real hand's, %d turns back, stood %.2f s, %.0f mm along a side at the end",
                  static_cast<double>(speed), static_cast<double>(std::asin(turned) / palmflat::kDeg ), static_cast<double>(deepest * 1000), static_cast<double>(leap * 1000), fro, static_cast<double>(longest), static_cast<double>(aside * 1000));
        }
}
// The next ones as he does them (the review of 2026-12-23): behind something, a constant lift, faces left out, a thing that moves.
void Reviewed() {
    // Through a doorway, the hand out to the side of it held back by the wall beside it; he stops past it, the hand in the open there: it comes to his hand.
    {
        int stuck = 0, all = 0;
        float deepest = 0.0f, longest = 0.0f;
        for (const float side : {0.10f, 0.20f})
            for (const float speed : {0.6f, 1.5f})
                for (const float past : {0.15f, 0.30f})
                    for (const int skin : {0, 1}) {
                        const float low[3] = {0.0f, -1.2f, 0.0f}, high[3] = {2.0f, 1.2f, 0.12f}, stop = 0.24f + past;
                        const auto wall = Box(low, high);
                        Hand_ h;
                        h.skin = skin;
                        float z = -0.6f;
                        for (int i = 0; z < stop; ++i) {
                            z = std::fmin(-0.6f + speed / 72.0f * static_cast<float>(i), stop);
                            h.shoulder[0] = -0.20f, h.shoulder[1] = 0.25f, h.shoulder[2] = z - 0.35f;
                            h.Go(wall, low, high, side, 0.0f, z);
                            deepest = std::fmax(deepest, h.deepest);
                        }
                        if (h.shoulder[2] + 0.35f * 0.20f / (0.20f + side) <= 0.12f)
                            continue;  // (the wall is between his shoulder and that hand)
                        int until = 0;
                        for (int k = 0; k < 216; ++k) {
                            h.Go(wall, low, high, side + 0.004f * std::sin(static_cast<float>(k) * 0.2f), 0.0f, z);
                            until = solid::Apart(h.drawn, h.tracked) > 0.02f ? k + 1 : until;
                        }
                        ++all, stuck += until >= 216;
                        longest = std::fmax(longest, static_cast<float>(until) / 72.0f);
                    }
        Check("O15", all >= 8 && stuck == 0 && longest < 1.5f, "through a doorway, the hand behind the jamb, stopped past it: %d of %d still behind the wall 3 s later, there after %.2f s at most", stuck, all, static_cast<double>(longest));
    }
    // Pushed through a partition and a post, then he comes round himself: his shoulder on that side of it.
    for (const float half : {0.025f, 0.075f})
        for (const int skin : {0, 1}) {
            const float low[3] = {-half, -0.8f, half > 0.05f ? -half : -0.5f}, high[3] = {half, 0.8f, -low[2]};
            const auto box = Box(low, high);
            Hand_ h;
            h.skin = skin;
            h.shoulder[0] = -half - 0.45f, h.shoulder[1] = 0.25f, h.shoulder[2] = 0.0f;
            const float end = half + 0.12f;
            float x = 0.0f, deepest = 0.0f;
            for (int i = 0; i < 160; ++i) {
                x = std::fmin(-half - 0.25f + 0.35f / 72.0f * static_cast<float>(i), end);
                h.Go(box, low, high, x, 0.0f, 0.0f);
            }
            h.shoulder[0] = half + 0.45f;
            int until = 0;
            for (int k = 0; k < 144; ++k) {
                h.Go(box, low, high, x, 0.0f, 0.0f);
                until = solid::Apart(h.drawn, h.tracked) > 0.02f ? k + 1 : until;
                deepest = std::fmax(deepest, h.deepest);
            }
            Check("O16", until < 72 && deepest < 0.0015f, "through something %.0f cm thick, and round it himself: at his hand after %.2f s, %.1f mm in it at most", static_cast<double>(half * 200), until / 72.0, static_cast<double>(deepest * 1000));
        }
    // The whole hand lifted by as much all the time (the gun's lift), lowered on the ground: no jump where the ground comes among the faces, on it in the end.
    for (const float lift : {0.05f, 0.12f}) {
        const float low[3] = {-1.0f, -0.5f, -1.0f}, high[3] = {1.0f, 0.0f, 1.0f};
        const auto ground_ = Box(low, high);
        Hand_ h;
        h.lift = lift;
        float was = 0.0f, most = 0.0f;
        for (int i = 0; i < 110; ++i) {
            h.Go(ground_, low, high, 0.0f, 0.40f - 0.35f / 72.0f * static_cast<float>(i) + lift, 0.0f);
            if (i > 0)
                most = std::fmax(most, std::fabs(h.drawn[1] - was));
            was = h.drawn[1];
        }
        Check("O17", most < 0.012f && std::fabs(was) < 0.03f, "lifted by %.0f cm all the time, lowered on the ground at 0.35 m/s: %.1f mm a picture at most, its palm %.1f mm over it in the end", static_cast<double>(lift * 100), static_cast<double>(most * 1000), static_cast<double>(was * 1000));
    }
    // More faces there than are kept: only while those round the hand are all known.
    {
        const float low[3] = {-0.4f, -0.5f, -0.4f}, high[3] = {0.4f, 0.0f, 0.4f};
        auto cut = Box(low, high);
        Hand_ h;
        cut.whole = false;
        for (int i = 0; i < 3; ++i)
            cut.middle[i] = 0.0f, cut.origin[i] = 0.0;
        const auto known = [&](float radius) {
            cut.radius = radius;
            h.Go(cut, low, high, 0.0f, 0.03f, 0.0f);
            return h.known;
        };
        const bool far_ = known(0.60f), close = known(0.10f), again = known(0.60f);
        Check("O18", far_ && !close && again, "some faces left out: its own while the nearest of those is 60 cm away (%d), the older rules' at 10 cm (%d), its own again (%d)", far_, close, again);
    }
    // A box that rises under the hand, and one that slides away under it.
    for (const int side : {0, 1})
        for (const float speed : {0.3f, 1.0f}) {
            float low[3] = {-0.6f, -0.5f, -0.6f}, high[3] = {0.6f, 0.0f, 0.6f};
            nearfaces::Near n = Box(low, high);
            Hand_ h;
            for (int i = 0; i < 100; ++i)
                h.Go(n, low, high, 0.0f, std::fmax(0.15f - 0.004f * static_cast<float>(i), -0.01f), 0.0f);
            float start[3], deepest = 0.0f;
            std::memcpy(start, h.drawn, sizeof(start));
            const int pictures = static_cast<int>(0.25f / speed * 72.0f);
            const float by = speed / 72.0f;
            int held = 0;
            for (int k = 0; k < pictures; ++k) {
                low[1 - side] += by, high[1 - side] += by;
                for (int f = 0; f < n.count; ++f) {
                    for (auto& p : n.face[f].p)
                        p[1 - side] += by;
                    n.face[f].v[1 - side] = speed, n.face[f].what = ground::kMoving;
                }
                nearfaces::Join(n);
                n.serial = static_cast<unsigned>(2 + k);
                h.Go(n, low, high, 0.0f, -0.01f, 0.0f);
                deepest = std::fmax(deepest, h.deepest), held += h.state->c.held;
            }
            const float went = h.drawn[1 - side] - start[1 - side], whole = by * static_cast<float>(pictures);
            Check("O19", deepest < 0.0015f && held <= 1 && std::fabs(went - (side ? 0.0f : whole)) < 0.02f, "a box that %s at %.1f m/s for %.0f cm: %.1f mm in it at most, the hand went %.1f cm, its turn and fingers kept back by the step's limit in %d of %d pictures", side ? "slides away under it" : "rises under it", static_cast<double>(speed), static_cast<double>(whole * 100), static_cast<double>(deepest * 1000), static_cast<double>(went * 100), held, pictures);
        }
}

// ---- He walks, or he doesn't: what holds his hand lets it come along, or keeps it ----
struct Block {
    float low[3], high[3];
};
nearfaces::Near Of(const std::vector<Block>& all) {
    nearfaces::Near n;
    for (const Block& b : all) {
        const nearfaces::Near one = Box(b.low, b.high);
        const int thing = 1 + static_cast<int>(&b - all.data());
        for (int k = 0; k < one.count; ++k)
            n.face[n.count] = one.face[k], n.face[n.count++].thing = thing;
    }
    n.have = n.whole = true, n.serial = 1;
    nearfaces::Join(n);
    return n;
}
// The deepest of the drawn hand's skin in any of them.
float DeepIn(const Hand_& h, const std::vector<Block>& all) {
    float deep = 0.0f;
    for (const Block& b : all)
        for (const std::array<float, 3>& p : h.points) {
            float in = FLT_MAX;
            for (size_t a = 0; a < 3; ++a)
                in = std::fmin(in, std::fmin(p[a] - b.low[a], b.high[a] - p[a]));
            deep = std::fmax(deep, in);
        }
    return deep;
}
struct Walk {
    std::vector<Block> of;
    float hand[3], shoulder[3], from, to;      // the real hand by his body, his shoulder by that, his way along z
    float facing[3], along[3];
    float speed = 1.0f, fps = 72.0f, curl = 0.0f, stands = 1.0f;  // (stands: so long at the end)
    int skin = 0;
};
template <typename C>
std::string More(const C& c) {
    char text[120] = "";
    if constexpr (requires { c.fetch.tries; })
        std::snprintf(text, sizeof(text), " (way %d of %d, part %d, place %d of %d%s, gone on %.0f cm)", c.fetch.at, c.fetch.tries, c.fetch.leg, c.fetch.next, c.fetch.places, c.fetch.open ? ", open" : "", static_cast<double>(c.left_ * 100));
    return text;
}
struct Walked {
    float leap = 0.0f, leapAt = 0.0f, deep = 0.0f, late = 0.0f, far_ = 0.0f, end = 0.0f;  // a picture's step past the real hand's (metres in 1/72 s), when; the deepest skin; so long he saw the real one in the open and the drawn one wasn't there; so far off that; in the end
    int leaps = 0, came = 0;
};
Walked Go(const Walk& w, bool say = false) {
    Walked r;
    const nearfaces::Near n = Of(w.of);
    Hand_ h;
    h.skin = w.skin, h.curl = w.curl;
    std::memcpy(h.facing, w.facing, 12), std::memcpy(h.along, w.along, 12);
    const float dt = 1.0f / w.fps, none[3] = {9, 9, 9}, some[3] = {9.1f, 9.1f, 9.1f};
    const int walks = static_cast<int>((w.to - w.from) / w.speed * w.fps), all = walks + static_cast<int>(w.stands * w.fps);
    float real[3] = {}, last[3] = {}, late = 0.0f;
    for (int i = 0; i <= all; ++i) {
        // (He starts and stops within 0.2 s.)
        const float t = static_cast<float>(i) * dt, soft = 0.2f;
        const auto gone = [&](float s) { return s < soft ? 0.5f * s * s / soft : s - 0.5f * soft; };
        const float z = std::fmin(w.from + w.speed * gone(t), w.to);
        for (int k = 0; k < 3; ++k)
            h.shoulder[k] = w.shoulder[k] + (k == 2 ? z : 0.0f);
        h.Go(n, none, some, w.hand[0], w.hand[1], w.hand[2] + z, dt);
        const float step = i ? solid::Apart(h.drawn, last) - solid::Apart(h.tracked, real) : 0.0f, off = solid::Apart(h.drawn, h.tracked);
        if (const float s = step / (dt * 72.0f); s > r.leap)
            r.leap = s, r.leapAt = t;
        r.leaps += step > 0.06f * dt * 72.0f;
        const float deep = DeepIn(h, w.of);
        r.deep = std::fmax(r.deep, deep);
        // (He sees the real palm, and all of a hand is in the open there.)
        bool sees = true;
        for (int k = 0; k < n.count && sees; ++k) {
            float at[3];
            sees = !nearfaces::Through(n.face[k], h.shoulder, h.tracked) && nearfaces::Closest(n.face[k], h.tracked, at) > 0.11f;
        }
        late = sees && off > 0.03f ? late + dt : 0.0f;
        r.late = std::fmax(r.late, late), r.far_ = std::fmax(r.far_, off);
        r.end = off;
        if (say)
            std::printf("%6.3f z %.3f real %.3f %.3f %.3f drawn %.3f %.3f %.3f off %5.1f step+ %5.1f deep %.1f %s%s comes %d%s stuck %.2f why %s\n", static_cast<double>(t), static_cast<double>(z), static_cast<double>(h.tracked[0]), static_cast<double>(h.tracked[1]),
                        static_cast<double>(h.tracked[2]), static_cast<double>(h.drawn[0]), static_cast<double>(h.drawn[1]), static_cast<double>(h.drawn[2]), static_cast<double>(off * 100), static_cast<double>(step * 1000), static_cast<double>(deep * 1000), sees ? "S" : "-",
                        h.state->c.anew ? "J" : "", h.state->c.comes, More(h.state->c).c_str(), static_cast<double>(h.state->c.stuck), h.state->c.why);
        std::memcpy(last, h.drawn, 12), std::memcpy(real, h.tracked, 12);
    }
    r.came = h.state->c.cameRound;
    return r;
}
std::string Say_(int fps, bool fist, int skin, int in) {
    char text[100];
    std::snprintf(text, sizeof(text), "hand %d%s, %d cm in from the edge, %d a second", skin, fist ? ", a fist" : "", in, fps);
    return text;
}
// He stands, and holds his hand far through something for 4 s, or leans to and fro as he does: it stays on his side of it.
struct Stood {
    float leap = 0.0f, off = 0.0f, deep = 0.0f, end = 0.0f;  // the largest step past the real hand's own (metres in 1/72 s); how far from where it was held it came; the deepest skin; so far off the real one when that's back
    int came = 0;
};
Stood Stand(const Block& b, const float* from, const float* into, const float* shoulder, const float* facing, const float* along, float fps, float curl, int skin, float leans) {
    Stood r;
    std::vector<Block> all(1, b);
    const nearfaces::Near n = Of(all);
    Hand_ h;
    h.skin = skin, h.curl = curl;
    std::memcpy(h.facing, facing, 12), std::memcpy(h.along, along, 12);
    const float dt = 1.0f / fps, none[3] = {9, 9, 9}, some[3] = {9.1f, 9.1f, 9.1f};
    float real[3] = {}, last[3] = {}, held[3] = {};
    bool set = false;
    for (int i = 0; i * dt < 6.4f; ++i) {
        const float t = static_cast<float>(i) * dt, in = solid::Smooth(0.4f, 1.0f, t) - solid::Smooth(5.0f, 5.6f, t), lean = leans * std::sin(6.2832f * 0.5f * std::fmax(t - 1.0f, 0.0f)) * (1.0f - solid::Smooth(4.8f, 5.0f, t));
        for (int k = 0; k < 3; ++k)
            h.shoulder[k] = shoulder[k] + (k == 2 ? lean : k == 0 ? 0.6f * lean : 0.0f);
        h.Go(n, none, some, from[0] + (into[0] - from[0]) * in, from[1] + (into[1] - from[1]) * in, from[2] + (into[2] - from[2]) * in, dt);
        if (i)
            r.leap = std::fmax(r.leap, (solid::Apart(h.drawn, last) - solid::Apart(h.tracked, real)) / (dt * 72.0f));
        if (t > 1.0f && !set)
            std::memcpy(held, h.drawn, 12), set = true;
        if (set && t < 5.0f)
            r.off = std::fmax(r.off, solid::Apart(h.drawn, held));
        r.deep = std::fmax(r.deep, DeepIn(h, all));
        r.end = solid::Apart(h.drawn, h.tracked);
        std::memcpy(last, h.drawn, 12), std::memcpy(real, h.tracked, 12);
    }
    r.came = h.state->c.cameRound;
    return r;
}
void Stands_(bool list) {
    static const Block board = {{-0.6f, 0.0f, 0.0f}, {0.6f, 0.03f, 0.8f}}, wall = {{0.0f, -1.0f, 0.0f}, {0.05f, 1.0f, 0.6f}};
    for (int k = 0; k < 4; ++k) {
        Stood most;
        std::string far_;
        int count = 0, away = 0, leaps = 0;
        for (const float fps : {36.0f, 72.0f, 144.0f})
            for (const float curl : {0.0f, 1.0f})
                for (int skin = 0; skin < 6; ++skin)
                    for (const float in : {0.10f, 0.18f}) {
                        const bool up = k % 2 == 0;
                        const float from[3] = {up ? 0.0f : -0.15f, up ? -0.15f : 0.0f, in}, into[3] = {up ? 0.0f : 0.35f, up ? 0.45f : 0.0f, in};
                        const float shoulder[3] = {up ? 0.0f : -0.25f, up ? 0.35f : 0.25f, -0.25f};
                        const float facing[3] = {up ? 0.0f : 1.0f, up ? 1.0f : 0.0f, 0.0f}, along[3] = {0, 0, 1};
                        const Stood r = Stand(up ? board : wall, from, into, shoulder, facing, along, fps, curl, skin, k < 2 ? 0.0f : 0.14f);
                        ++count, away += r.off > 0.06f, leaps += r.leap > 0.03f;
                        if (r.off > most.off)
                            most.off = r.off, far_ = Say_(static_cast<int>(fps), curl > 0.0f, skin, static_cast<int>(in * 100));
                        most.leap = std::fmax(most.leap, r.leap), most.deep = std::fmax(most.deep, r.deep), most.end = std::fmax(most.end, r.end), most.came += r.came;
                        if (list)
                            std::printf("%s%s: %s: step %.0f mm, went %.0f mm from there, %.1f mm in, %.0f mm in the end, came %d\n", up ? "a board from below" : "a partition's side", k < 2 ? "" : ", leaning", Say_(static_cast<int>(fps), curl > 0.0f, skin, static_cast<int>(in * 100)).c_str(),
                                        static_cast<double>(r.leap * 1000), static_cast<double>(r.off * 1000), static_cast<double>(r.deep * 1000), static_cast<double>(r.end * 1000), r.came);
                    }
        Check(k < 2 ? "O20" : "O24", away == 0 && leaps == 0 && most.deep < 0.0015f && most.end < 0.01f, "%s held far through %s for 4 s, %d ways: %d came away from there (%.0f mm at most: %s), %d with a leap (%.0f mm in 1/72 s at most), %.1f mm in it at most", k < 2 ? "standing," : "standing and leaning 14 cm to and fro,",
              k % 2 == 0 ? "a board from below" : "a partition's side", count, away, static_cast<double>(most.off * 1000), far_.c_str(), leaps, static_cast<double>(most.leap * 1000), static_cast<double>(most.deep * 1000));
    }
}
// The ways he walks: through a doorway with the hand out to the side behind its jamb, past a post, past a table's corner.
struct Named {
    std::string name;
    Walk walk;
};
std::vector<Named> Walks(int place) {
    std::vector<Named> all;
    const std::vector<Block> door = {{{0.0f, -1.2f, 0.0f}, {2.0f, 1.0f, 0.12f}}, {{-2.9f, -1.2f, 0.0f}, {-0.9f, 1.0f, 0.12f}}};
    const std::vector<Block> post = {{{-0.05f, -1.2f, -0.05f}, {0.05f, 1.2f, 0.05f}}};
    const std::vector<Block> table = {{{0.0f, -0.03f, 0.0f}, {1.4f, 0.0f, 0.8f}}, {{0.04f, -0.75f, 0.04f}, {0.10f, -0.03f, 0.10f}}};
    struct Held_ {
        const char* name;
        float facing[3], along[3];
    };
    static const Held_ held[3] = {{"palm down, fingers ahead", {0, -1, 0}, {0, 0, 1}}, {"palm to him, fingers up", {-0.9f, 0.1f, -0.3f}, {0.1f, 0.95f, 0.2f}}, {"palm ahead, fingers up", {0.1f, -0.25f, 0.95f}, {0.1f, 0.95f, 0.25f}}};
    for (const Held_& g : held)
        for (const float curl : {0.0f, 1.0f})
            for (const float side : place == 0 ? std::vector<float>{0.10f, 0.20f} : place == 1 ? std::vector<float>{-0.02f, 0.03f} : std::vector<float>{0.05f, 0.10f})
                for (const float speed : {1.0f, 2.0f, 4.0f})
                    for (const int skin : {0, 1})
                        for (const float fps : {36.0f, 72.0f, 144.0f}) {
                            Walk w;
                            w.of = place == 0 ? door : place == 1 ? post : table;
                            const float back = place == 0 ? 0.35f : -0.10f;  // (out before him; or trailing behind his shoulder)
                            const float hand[3] = {side, place == 2 ? -0.015f : 0.0f, back}, shoulder[3] = {place == 0 ? -0.20f : -0.35f, 0.25f, 0.0f};
                            std::memcpy(w.hand, hand, 12), std::memcpy(w.shoulder, shoulder, 12);
                            std::memcpy(w.facing, g.facing, 12), std::memcpy(w.along, g.along, 12);
                            w.from = -0.45f - back - 0.1f * speed, w.to = place == 0 ? 0.35f + 0.5f * speed : place == 1 ? 0.6f + 0.5f * speed : 1.4f + 0.5f * speed;
                            w.speed = speed, w.fps = fps, w.curl = curl, w.skin = skin;
                            char text[200];
                            std::snprintf(text, sizeof(text), "%s, %s%s, %.0f cm %s, %.0f m/s, hand %d, %.0f a second", place == 0 ? "a doorway" : place == 1 ? "a post" : "a table's corner", g.name, curl > 0.0f ? ", a fist" : "", static_cast<double>(side * 100), place == 1 ? "beside its middle" : "in", static_cast<double>(speed),
                                          skin, static_cast<double>(fps));
                            all.push_back({text, w});
                        }
    return all;
}
void WalksOn(bool list) {
    static const char* const names[3] = {"through a doorway", "past a post", "past a table's corner"};
    for (int place = 0; place < 3; ++place) {
        float leap = 0.0f, late = 0.0f, deep = 0.0f, end = 0.0f;
        int leaps = 0, count = 0, came = 0;
        std::string worst, latest, deepest;
        for (const Named& q : Walks(place)) {
            const Walked r = Go(q.walk);
            ++count, leaps += r.leaps > 0, came += r.came > 0;
            if (r.leap > leap)
                leap = r.leap, worst = q.name;
            if (r.late > late)
                late = r.late, latest = q.name;
            if (r.deep > deep)
                deep = r.deep, deepest = q.name;
            end = std::fmax(end, r.end);
            if (list)
                std::printf("%5.0f mm at %.2f s, leaps %d, late %.2f s, %4.1f mm in, off %3.0f cm at most, %.0f mm in the end, came %d | %s\n", static_cast<double>(r.leap * 1000), static_cast<double>(r.leapAt), r.leaps, static_cast<double>(r.late), static_cast<double>(r.deep * 1000), static_cast<double>(r.far_ * 100), static_cast<double>(r.end * 1000), r.came, q.name.c_str());
        }
        Check(place == 0 ? "O21" : place == 1 ? "O22" : "O23", leaps == 0 && deep < 0.0015f && late < 0.9f && end < 0.01f, "%s at 1, 2 and 4 m/s, %d ways: in %d a leap, the largest step %.0f mm in 1/72 s past the real hand's own (%s), behind for %.2f s at most (%s), %.1f mm in it (%s)", names[place], count, leaps,
              static_cast<double>(leap * 1000), worst.c_str(), static_cast<double>(late), latest.c_str(), static_cast<double>(deep * 1000), deepest.c_str());
    }
}

// Over an edge and slowly down before it, and back: the hand goes where the real one has gone, at every speed and at every number of pictures a second.
struct Over_ {
    std::string name;
    std::vector<Block> of;
    std::vector<std::array<float, 3>> way;     // the real palm's, corner by corner; the middle of them it's held at
    float facing[3], along[3], shoulder[3], speed = 0.35f, fps = 72.0f, curl = 0.0f;
    int skin = 0, held = 0;
    std::vector<float> fresh;                  // every 2 cm down before the other face: how far off a hand is that comes there from before it, straight in
    float in = 0.0f;                           // so far in the first face
};
struct Went_ {
    float behind = 0.0f, behindAt = 0.0f, far_ = 0.0f, farAt = 0.0f, leap = 0.0f, leapAt = 0.0f, deep = 0.0f, gap = 0.0f, gapAt = 0.0f, end = 0.0f;  // so long further than 8 cm behind the nearest place there is for it; the furthest from the real one; a step past the real hand's (metres in 1/72 s); skin in it; off it while it's held by it; in the end
    std::vector<std::array<float, 3>> at;      // where the drawn palm was, 36 times a second
};
// How far the nearest place in the open is for a palm there (its middle lies about 2.5 cm off what it lies on, sideways to it).
float Nearest_(const std::vector<Block>& of, const float* at) {
    float most = 0.0f;
    for (const Block& b : of) {
        float in = FLT_MAX;
        for (size_t a = 0; a < 3; ++a)
            in = std::fmin(in, std::fmin(at[a] - b.low[a], b.high[a] - at[a]));
        most = std::fmax(most, in + 0.025f);
    }
    return most;
}
Went_ GoOver(const Over_& o, bool say = false) {
    Went_ r;
    const nearfaces::Near n = Of(o.of);
    Hand_ h;
    h.skin = o.skin, h.curl = o.curl;
    std::memcpy(h.facing, o.facing, 12), std::memcpy(h.along, o.along, 12), std::memcpy(h.shoulder, o.shoulder, 12);
    const float dt = 1.0f / o.fps, none[3] = {9, 9, 9}, some[3] = {9.1f, 9.1f, 9.1f};
    // (Each part of the way begun and ended softly, within 0.1 s.)
    size_t leg = 0;
    float s = 0.0f, waits = 0.0f, behind = 0.0f, real[3] = {}, last[3] = {};
    for (int i = 0; leg + 1 < o.way.size() || waits < 0.6f; ++i) {
        const float t = static_cast<float>(i) * dt;
        float at[3];
        if (leg + 1 < o.way.size()) {
            const float l = solid::Apart(o.way[leg].data(), o.way[leg + 1].data()), soft = std::fmin(0.1f, 0.5f * l / o.speed), whole = l / o.speed + soft;
            const float gone = s < soft ? 0.5f * o.speed * s * s / soft : s > whole - soft ? l - 0.5f * o.speed * (whole - s) * (whole - s) / soft : o.speed * (s - 0.5f * soft);
            for (size_t k = 0; k < 3; ++k)
                at[k] = o.way[leg][k] + (o.way[leg + 1][k] - o.way[leg][k]) * solid::Within(gone / l, 0.0f, 1.0f);
            s += dt;
            if (s >= whole) {
                if (static_cast<int>(leg) + 1 == o.held && waits < 0.6f)
                    s = whole - 1e-5f, waits += dt;
                else
                    ++leg, s = 0.0f, waits = 0.0f;
            }
        } else {
            std::memcpy(at, o.way.back().data(), 12), waits += dt;
        }
        h.Go(n, none, some, at[0], at[1], at[2], dt);
        const float off = solid::Apart(h.drawn, h.tracked), step = i ? solid::Apart(h.drawn, last) - solid::Apart(h.tracked, real) : 0.0f;
        float could = Nearest_(o.of, h.tracked);
        if (!o.fresh.empty()) {  // (on the first face, or as a hand is that comes there from the other's side)
            could = o.in + 0.025f;
            if (leg == 2 || leg == 3) {
                const float down = solid::Apart(h.tracked, o.way[2].data()), k = std::fmin(down / 0.02f, static_cast<float>(o.fresh.size()) - 1.001f);
                const size_t a = static_cast<size_t>(k);
                could = std::fmin(could + down, o.fresh[a] + (o.fresh[a + 1] - o.fresh[a]) * (k - static_cast<float>(a)));
            }
        }
        behind = off > could + 0.08f ? behind + dt : 0.0f;
        if (behind > r.behind)
            r.behind = behind, r.behindAt = t;
        if (off > r.far_)
            r.far_ = off, r.farAt = t;
        if (const float q = step / (dt * 72.0f); q > r.leap)
            r.leap = q, r.leapAt = t;
        const float deep = DeepIn(h, o.of);
        r.deep = std::fmax(r.deep, deep);
        float gap = FLT_MAX;
        for (const Block& b : o.of)
            for (const std::array<float, 3>& p : h.points) {
                float far = 0.0f;
                for (size_t a = 0; a < 3; ++a)
                    if (const float d = std::fmax(b.low[a] - p[a], p[a] - b.high[a]); d > 0.0f)
                        far += d * d;
                gap = std::fmin(gap, far);
            }
        gap = std::sqrt(gap);
        if (off > 0.02f && gap > r.gap)
            r.gap = gap, r.gapAt = t;
        r.end = off;
        if (i % static_cast<int>(o.fps / 36.0f + 0.5f) == 0)
            r.at.push_back({h.drawn[0], h.drawn[1], h.drawn[2]});
        if (say)
            std::printf("%6.3f real %.3f %.3f %.3f drawn %.3f %.3f %.3f off %5.1f (%4.1f) step+ %5.1f deep %.1f gap %.1f %s%s comes %d%s stuck %.2f why %s\n", static_cast<double>(t), static_cast<double>(h.tracked[0]), static_cast<double>(h.tracked[1]), static_cast<double>(h.tracked[2]),
                        static_cast<double>(h.drawn[0]), static_cast<double>(h.drawn[1]), static_cast<double>(h.drawn[2]), static_cast<double>(off * 100), static_cast<double>(could * 100), static_cast<double>(step * 1000), static_cast<double>(deep * 1000), static_cast<double>(gap * 1000),
                        behind > 0.0f ? "B" : "-", h.state->c.anew ? "J" : "", h.state->c.comes, More(h.state->c).c_str(), static_cast<double>(h.state->c.stuck), h.state->c.why);
        std::memcpy(last, h.drawn, 12), std::memcpy(real, h.tracked, 12);
    }
    return r;
}
std::vector<Over_> Overs() {
    std::vector<Over_> all;
    struct Kind {
        const char* name;
        std::vector<Block> of;
        std::array<float, 3> edge, out, over;  // where the edge is, the way out of the first face and of the other
        float facing[3], along[3], shoulder[3], down;
    };
    // (A box 50 by 40, 40 high, its front toward him; a partition's end; a bonnet's front, 3 cm of it bevelled off.)
    const std::vector<Block> box = {{{-0.25f, -0.4f, 0.0f}, {0.25f, 0.0f, 0.4f}}}, wall = {{{0.0f, -1.0f, 0.0f}, {0.05f, 1.0f, 0.9f}}};
    const std::vector<Kind> kinds = {
        {"a box's lid, its front, fingers into it", box, {0, 0, 0}, {0, 1, 0}, {0, 0, -1}, {0, -1, 0}, {0, 0, 1}, {0.10f, 0.35f, -0.40f}, 0.29f},
        {"a box's lid, its front, a little askew", box, {0, 0, 0}, {0, 1, 0}, {0, 0, -1}, {0.12f, -0.97f, 0.2f}, {0.35f, 0.2f, 0.9f}, {0.10f, 0.35f, -0.40f}, 0.29f},
        {"a box's lid, its side, fingers along it", box, {-0.25f, 0, 0.15f}, {0, 1, 0}, {-1, 0, 0}, {0, -1, 0}, {0, 0, 1}, {-0.10f, 0.35f, -0.35f}, 0.29f},
        {"a box's front, its side, fingers up", box, {-0.25f, -0.15f, 0}, {0, 0, -1}, {-1, 0, 0}, {0, -0.1f, 1}, {0.1f, 1, 0.1f}, {-0.10f, 0.25f, -0.35f}, 0.29f},
        {"a partition's side, its end, fingers up", wall, {0, 0, 0}, {-1, 0, 0}, {0, 0, -1}, {1, -0.1f, 0}, {0.1f, 1, 0.1f}, {-0.10f, 0.30f, -0.45f}, 0.17f},
        {"a partition's side, its end, fingers ahead", wall, {0, 0, 0}, {-1, 0, 0}, {0, 0, -1}, {1, 0, 0}, {0, 0.1f, 1}, {-0.10f, 0.30f, -0.45f}, 0.17f},
    };
    for (const Kind& k : kinds)
        for (const float in : {0.0f, 0.02f, 0.05f})
            for (const float speed : {0.1f, 0.35f, 1.0f})
                for (const int skin : {0, 1})
                    for (const float fps : {36.0f, 72.0f, 144.0f}) {
                        Over_ o;
                        o.of = k.of;
                        const auto at = [&](float back, float in_, float down) {  // (so far from the edge along the first face, so far in it, so far down beside the other)
                            std::array<float, 3> p;
                            for (size_t a = 0; a < 3; ++a)
                                p[a] = k.edge[a] - k.over[a] * (back > 0.0f ? back : in) - k.out[a] * (in_ + down);
                            return p;
                        };
                        const float pressed = std::fmax(in, 0.01f);
                        o.way = {at(0.13f, -0.10f, 0), at(0.13f, pressed, 0), at(0, pressed, 0), at(0, pressed, k.down), at(0, pressed, 0), at(0.13f, pressed, 0), at(0.13f, -0.10f, 0)};
                        o.held = 3;
                        std::memcpy(o.facing, k.facing, 12), std::memcpy(o.along, k.along, 12);
                        palmflat::Unit(o.facing), palmflat::Unit(o.along);
                        for (size_t a = 0; a < 3; ++a)
                            o.shoulder[a] = k.edge[a] + k.shoulder[a];
                        o.speed = speed, o.fps = fps, o.skin = skin, o.in = pressed;
                        char text[200];
                        std::snprintf(text, sizeof(text), "%s, %.0f cm inside, %.2f m/s, hand %d, %.0f a second", k.name, static_cast<double>(in * 100), static_cast<double>(speed), skin, static_cast<double>(fps));
                        o.name = text;
                        all.push_back(o);
                    }
    return all;
}
// ... and a hand that comes there from the other face's own side, straight in: where that's drawn is where any hand belongs there.
void Fresh(Over_& o, std::map<std::string, std::vector<float>>& all) {
    std::vector<float>& f = all[o.name.substr(0, o.name.find(" cm inside")) + (o.skin ? " 1" : " 0")];
    if (f.empty()) {
        const float l = solid::Apart(o.way[2].data(), o.way[3].data());
        for (float down = 0.0f; down < l + 0.02f; down += 0.02f) {
            Over_ a = o;
            std::array<float, 3> there, before;
            float out[3];
            for (size_t k = 0; k < 3; ++k)
                there[k] = o.way[2][k] + (o.way[3][k] - o.way[2][k]) * down / l, out[k] = o.way[2][k] - o.way[1][k];
            palmflat::Unit(out);
            for (size_t k = 0; k < 3; ++k)
                before[k] = there[k] + out[k] * 0.16f;
            a.way = {before, there}, a.held = 1, a.fps = 72.0f, a.speed = 0.35f;
            f.push_back(GoOver(a).end);
        }
    }
    o.fresh = f;
}
void OversOn(bool list) {
    float behind = 0.0f, mean = 0.0f, far_ = 0.0f, leap = 0.0f, deep = 0.0f, gap = 0.0f, end = 0.0f, rates = 0.0f;
    int count = 0, late = 0, longer = 0, leaps = 0, apart = 0, off = 0;
    std::string latest, worst, furthest;
    std::vector<Went_> three;
    std::map<std::string, std::vector<float>> fresh;
    for (Over_& o : Overs()) {
        const bool box = o.name.rfind("a box", 0) == 0;
        if (!box && !list)
            continue;
        Fresh(o, fresh);
        const Went_ r = GoOver(o);
        if (box) {
            ++count, late += r.behind > 0.2f, longer += r.behind > 1.0f, leaps += r.leap > 0.03f, off += r.gap > 0.008f, mean += r.behind;
            if (r.behind > behind)
                behind = r.behind, latest = o.name;
            if (r.leap > leap)
                leap = r.leap, worst = o.name;
            far_ = std::fmax(far_, r.far_), deep = std::fmax(deep, r.deep), gap = std::fmax(gap, r.gap), end = std::fmax(end, r.end);
        }
        three.push_back(r);
        float between = 0.0f, betweenAt = 0.0f;
        if (three.size() == 3) {
            for (const Went_* a : {&three[0], &three[2]})
                for (size_t i = 0; i < a->at.size() && i < three[1].at.size(); ++i) {
                    float d = FLT_MAX;  // (within a tenth of a second)
                    for (size_t j = i < 4 ? 0 : i - 4; j <= i + 4 && j < three[1].at.size(); ++j)
                        d = std::fmin(d, solid::Apart(a->at[i].data(), three[1].at[j].data()));
                    if (d > between)
                        between = d, betweenAt = static_cast<float>(i) / 36.0f;
                }
            apart += box && between > 0.02f;
            if (box && between > rates)
                rates = between, furthest = o.name;
            three.clear();
        }
        if (list)
            std::printf("behind %.2f s at %5.2f, off %3.0f cm at %5.2f, step %4.0f mm at %5.2f, %4.1f mm in, gap %3.0f mm at %5.2f, end %.0f mm%s | %s\n", static_cast<double>(r.behind), static_cast<double>(r.behindAt), static_cast<double>(r.far_ * 100), static_cast<double>(r.farAt), static_cast<double>(r.leap * 1000),
                        static_cast<double>(r.leapAt), static_cast<double>(r.deep * 1000), static_cast<double>(r.gap * 1000), static_cast<double>(r.gapAt), static_cast<double>(r.end * 1000), between > 0.0f ? (", rates " + std::to_string(static_cast<int>(between * 1000)) + " mm at " + std::to_string(betweenAt)).c_str() : "", o.name.c_str());
    }
    mean /= static_cast<float>(count ? count : 1);
    // (The partition's end is only listed: the way round it is longer than kRoundMost, and there it stays on his side.)
    Check("O25", mean < 0.25f && longer <= 3 && leaps == 0 && off <= 50 && deep < 0.0015f && end < 0.01f,
          "over a box's edge, down before its other face and back, %d ways: further than 8 cm behind the nearest place for %.2f s on average, for more than a second in %d (%.2f s at most: %s), %d with a step of more than 3 cm in 1/72 s past the real hand's own (%.0f mm: %s), %d ever off it by more than 8 mm (%.0f mm), %.1f mm in at most", count,
          static_cast<double>(mean), longer, static_cast<double>(behind), latest.c_str(), leaps, static_cast<double>(leap * 1000), worst.c_str(), off, static_cast<double>(gap * 1000), static_cast<double>(deep * 1000));
    if (list)
        std::printf("%d of %d further behind for more than 0.2 s, %.0f cm from the real hand at most; %d of %d further than 2 cm from each other at 36, 72 and 144 a second (%.0f mm: %s)\n", late, count, static_cast<double>(far_ * 100), apart, count / 3, static_cast<double>(rates * 1000), furthest.c_str());
}

void Own() {
    const float low[3] = {-0.25f, -0.2f, -0.2f}, high[3] = {0.25f, 0.0f, 0.2f};
    const nearfaces::Near box = Box(low, high);
    for (int skin = 0; skin < 6; ++skin) {
        Hand_ h;
        h.skin = skin;
        float deepest = 0.0f, gap = 0.0f, off = 0.0f, step = 0.0f, still[3] = {}, moved = 0.0f, over = 0.0f, late = 0.0f;
        for (int i = 0; i < 400; ++i) {  // down onto it, 5 cm in, along it, held there and shaken a little, up again
            const float t = static_cast<float>(i) / 72.0f, y = t < 0.6f ? 0.16f - 0.35f * t : t < 4.0f ? -0.05f : std::fmin(-0.05f + 0.5f * (t - 4.0f), 0.3f), x = t < 0.6f ? -0.1f : std::fmin(-0.1f + 0.2f * (t - 0.6f), 0.08f);
            const float shake = t > 2.5f && t < 4.0f ? 0.001f * std::sin(t * 60.0f) : 0.0f;
            h.Go(box, low, high, x + shake, y, 0.0f + 0.7f * shake);
            deepest = std::fmax(deepest, h.deepest);
            if (t > 0.7f && t < 4.0f)
                gap = std::fmax(gap, h.gap), off = std::fmax(off, std::fabs(h.drawn[1]));
            if (t > 0.7f && t < 2.2f)
                step = std::fmax(step, h.step), over = std::fmax(over, std::acos(solid::Within(-h.down[1], -1.0f, 1.0f)) / palmflat::kDeg);
            if (t > 2.45f && t < 2.5f)
                std::memcpy(still, h.drawn, 12);
            if (t > 2.6f && t < 4.0f)
                moved = std::fmax(moved, solid::Apart(still, h.drawn));
            if (t > 4.6f)
                late = std::fmax(late, solid::Apart(h.drawn, h.tracked));
        }
        Check("O1", deepest < 0.0015f && gap < 0.002f && off < 0.03f, "hand %d on a lid, the real one 5 cm in: the deepest skin %.1f mm, never further off than %.1f, its palm %.0f mm from it", skin, static_cast<double>(deepest * 1000), static_cast<double>(gap * 1000), static_cast<double>(off * 1000));
        Check("O2", step < 0.010f && over < 25.0f, "... along it no faster than %.1f mm a picture (the real one 2.8), its palm at most %.0f degrees from flat", static_cast<double>(step * 1000), static_cast<double>(over));
        Check("O3", moved < 0.002f, "... shaken by a millimetre it moves %.1f", static_cast<double>(moved * 1000));
        Check("O4", late < 0.002f, "... up again: it's the real hand (%.1f mm)", static_cast<double>(late * 1000));
    }
    {
        // From the lid over the front edge and down before it, the real hand 3 cm in; and back.
        Hand_ h;
        float deepest = 0.0f, most = 0.0f;
        for (int i = 0; i < 560; ++i) {
            const float t = static_cast<float>(i) / 72.0f, go = t < 1.0f ? 0.0f : t < 4.0f ? 0.1f * (t - 1.0f) : std::fmax(0.3f - 0.1f * (t - 4.0f), 0.0f);
            const float z = -0.02f - std::fmin(go, 0.15f), y = t < 0.5f ? 0.2f - 0.46f * t : -0.03f - std::fmax(go - 0.15f, 0.0f);
            h.Go(box, low, high, 0.0f, y, z);
            deepest = std::fmax(deepest, h.deepest);
            if (t > 1.0f)
                most = std::fmax(most, h.step);
        }
        Check("O5", deepest < 0.0015f && h.state->c.rounds >= 1, "over the lid's edge, down before it and back: the deepest skin %.1f mm, %d times round an edge, at most %.1f mm a picture", static_cast<double>(deepest * 1000), h.state->c.rounds, static_cast<double>(most * 1000));
    }
    {
        Hand_ h;
        nearfaces::Near none = box;
        none.count = 0;
        h.Go(none, low, high, 0.0f, 0.1f, 0.0f);
        Check("O6", h.known && solid::Apart(h.drawn, h.tracked) < 1e-6f, "nothing near: as tracked");
        none.have = false;
        h.Go(none, low, high, 0.0f, 0.1f, 0.0f);
        Check("O7", !h.known && !h.set, "nothing known here: the rules before it have it");
        for (int i = 0; i < 60; ++i)
            h.Go(box, low, high, 0.0f, 0.10f - 0.0025f * static_cast<float>(i), 0.0f);
        h.Go(box, low, high, 0.0f, -0.05f, 0.0f, 1.0f / 72.0f, false);
        Check("O8", !h.known && !h.set && !h.state->c.have, "a hand that takes hold of something: forgotten at once");
        Hand_ a, b;
        float apart = 0.0f, over = 0.0f;
        for (int i = 0; i < 200; ++i) {
            const float y = std::fmax(0.10f - 0.0025f * static_cast<float>(i), -0.03f);
            a.Go(box, low, high, 0.0f, y, 0.0f);
            // (Go takes the lift off the place it's given.)
            b.lift = std::fmax(0.02f - y, 0.0f);
            b.Go(box, low, high, 0.0f, y + static_cast<float>(b.lift), 0.0f);
            (y > 0.0f ? over : apart) = std::fmax(y > 0.0f ? over : apart, solid::Apart(a.drawn, b.drawn));
        }
        Check("O9", apart < 0.0005f && over < 0.003f, "lifted onto the floor he's on, and that among the faces: they hold it, not the lift (%.2f mm apart; over it %.2f)", static_cast<double>(apart * 1000), static_cast<double>(over * 1000));
        Hand_ c;
        c.lift = 0.12;
        for (int i = 0; i < 20; ++i)
            c.Go(box, low, high, 0.0f, 0.60f, 0.0f);
        Check("O9", solid::Apart(c.drawn, c.tracked) < 0.0005f, "lifted 12 cm with that floor not among them: what's given back has it in it (%.2f mm apart)", static_cast<double>(solid::Apart(c.drawn, c.tracked) * 1000));
        for (const float dt : {0.3f, 1.0f}) {
            Hand_ c;
            for (int i = 0; i < 60; ++i)
                c.Go(box, low, high, 0.0f, std::fmax(0.1f - 0.003f * static_cast<float>(i), -0.03f), 0.0f);
            c.Go(box, low, high, 0.15f, -0.06f, 0.05f, dt);
            Check("O10", c.known && c.deepest < 0.0015f, "a picture of %.1f s: %.1f mm in", static_cast<double>(dt), static_cast<double>(c.deepest * 1000));
        }
        Eases(box, low, high);
    }
    Foot();
    LeftBehind();
    Through();
    Reviewed();
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IOFBF, 1 << 16);
    if (palmskinfile::Missing("glidewholetest"))
        return palmskinfile::Count("glidewholetest", 0, 0), 0;
#ifdef HAVE_WORLD
    if (argc > 1 && std::strcmp(argv[1], "world") == 0) {
        World_(argc > 2 && std::strcmp(argv[2], "all") != 0 ? argv[2] : nullptr, argc > 3 && std::strcmp(argv[3], "all") != 0 ? argv[3] : nullptr, argc > 4 ? std::atoi(argv[4]) : 1, argc > 5 ? std::atoi(argv[5]) : 1, argc > 6 ? std::atoi(argv[6]) : 8, nullptr);
        return 0;
    }
    if (argc > 3 && std::strcmp(argv[1], "trace") == 0) {
        for (const std::string& name : glideworld::Names())
            if (name == argv[2]) {
                const glideworld::Place p = glideworld::PlaceNamed(name);
                for (const glideworld::Way& way : p.ways)
                    if (way.name.find(argv[3]) != std::string::npos) {
                        std::printf("%s | %s\n", name.c_str(), way.name.c_str());
                        Goes(p, way, argc > 4 ? std::atoi(argv[4]) : 0, argc > 5 ? static_cast<float>(std::atof(argv[5])) : 72.0f, true);
                        return 0;
                    }
            }
        return 1;
    }
#endif
    if (argc > 1 && std::strcmp(argv[1], "walks") == 0) {
        if (argc > 2) {
            for (int place = 0; place < 3; ++place)
                for (const Named& q : Walks(place))
                    if (q.name.find(argv[2]) != std::string::npos) {
                        std::printf("%s\n", q.name.c_str());
                        Go(q.walk, true);
                        return 0;
                    }
            return 1;
        }
        WalksOn(true);
        return 0;
    }
    if (argc > 1 && std::strcmp(argv[1], "stands") == 0) {
        Stands_(true);
        return 0;
    }
    if (argc > 1 && std::strcmp(argv[1], "overs") == 0) {
        if (argc > 2) {
            for (const Over_& o : Overs())
                if (o.name.find(argv[2]) != std::string::npos) {
                    std::printf("%s\n", o.name.c_str());
                    GoOver(o, true);
                    return 0;
                }
            return 1;
        }
        OversOn(true);
        return 0;
    }
    Own();
    Stands_(false);
    WalksOn(false);
    OversOn(false);
    std::printf("glidewholetest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed != 0;
}
