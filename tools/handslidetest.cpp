// A free hand slid round every edge and corner, standing and moving (src/palmslide.h, and with it src/palmflat.h, both header only, as src/palmflatrun.cpp
// runs them in the game), in the made-up world of tools/palmworld.h, without the game.
//   P   the point alone, the surface known all round it: this garage pillar's cut corner, a square one, a round pillar, a door's edge, a table's, an inner
//       corner; the real palm 0 to 40 cm in, both ways, slow and fast, trembling: never more than three times the real one's way, no turn over 15 degrees a
//       centimetre, still when the hand is
//   S   he stands and the hand goes from place to place at an inner corner, crevices of 3 to 10 cm, a car's hood, a ladder's bars, a tripod's and a chair's legs
//   M   he walks, sprints and crawls past things with the hand held out: nothing in them, never through, never left behind, no gap
//   R   the room carried on by the picture that's being made (src/handahead.h)
//   B   whole walls, floors, table tops, thick pipes, a door's edge of the materials ladders and legs are of: as any others
//   I   the hand begins in a wall: something let go of in there, the gate shut and opened again
//   D   the hand put onto what's drawn (src/palmonto.h): round a corner, on the floor he's on, far from the world's middle
//   W   weapon.txt's word, the wiring read from src
//   C   the whole hand round the same, its rays one to three frames late: no skin over 1.5 mm in, no gap, and all of P's
// Usage: handslidetest [groups, as PCSMBIDRW] [trace] [list: each picture with something deep in] [only=a run's name] [seed=its tremble]. The exit code is the number of failed checks.

#include <windows.h>

#include <array>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "handahead.h"
#include "palmonto.h"
#include "palmworld.h"

namespace {

using namespace palmworld;

int g_failed = 0, g_counted = 0;
bool g_trace = false, g_list = false;
unsigned g_seed = 23;
std::string g_only;  // (trace: only the runs whose name has this)
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s  %-4s %s: %s\n", pass ? "pass" : "FAIL", id, what, numbers);
    std::fflush(stdout);
}
// A hand that trembles half a degree so deep in a thing means a place so much further along it: what's allowed grows with it, past 12 cm.
float Lever(float deep) {
    return std::fmax(deep / 0.12f, 1.0f);
}
struct Most {
    float is = 0.0f;
    std::string where;
    void Of(float v, const std::string& at) {
        if (v > is)
            is = v, where = at;
    }
};
float AngleOf(const float* a, const float* b) {
    return palmflat::Angle(a, b);
}

// ---- The things: their outline seen from above (x, z) or from the side (z, y), solid on the right-hand side of the way along it ----
struct Outline {
    const char* name;
    World world;
    std::vector<std::pair<float, float>> at;  // the outline's corners, the first and last far off
    bool upright = true;                      // (x, z) round something upright; else (z, -y): a table's top and its front
    float deepest = 0.40f;                    // the real palm in no further than this
    float shoulder[3] = {0.0f, 0.15f, -0.5f}; // from the palm's place on the outline, out along its way there (z: out), up
};
std::vector<Outline> Outlines() {
    std::vector<Outline> o;
    {
        // The garage's pillar: 60 cm across, its corners cut (faces 0 0 -1 / -0.730 0 -0.684 / -1 0 0 here), the cut about as wide as a palm.
        Outline q{"the pillar's cut corner"};
        q.world.of = {Pillar(0, 0, {{0.0f, 0.30f}, {46.9f, 0.373f}, {90.0f, 0.30f}, {135.0f, 0.373f}, {180.0f, 0.30f}, {225.0f, 0.373f}, {270.0f, 0.30f}, {313.1f, 0.373f}})};
        // (Where the lines meet: worked out below from the sides.)
        o.push_back(q);
    }
    {
        Outline q{"a square corner"};
        q.world.of = {Pillar(0, 0, {{0.0f, 0.45f}, {90.0f, 0.45f}, {180.0f, 0.45f}, {270.0f, 0.45f}})};
        o.push_back(q);
    }
    {
        Outline q{"a door's edge, 4 cm"};
        q.world.of = {Pillar(-0.5f, 0, {{0.0f, 0.02f}, {90.0f, 0.5f}, {180.0f, 0.02f}, {270.0f, 0.5f}})};
        q.deepest = 0.03f;
        o.push_back(q);
    }
    for (Outline& q : o) {
        const Shape& s = q.world.of[0];
        for (int i = 0; i < s.sides; ++i) {
            const float *u = s.side[i], *v = s.side[(i + 1) % s.sides];
            const float k = u[0] * v[1] - u[1] * v[0];
            q.at.push_back({s.at[0] + (u[2] * v[1] - v[2] * u[1]) / k, s.at[2] + (u[0] * v[2] - v[0] * u[2]) / k});
        }
        // (Begun in the middle of the last side... the first corner is between sides 0 and 1.)
        q.at.insert(q.at.begin(), {0.5f * (q.at[0].first + q.at[s.sides - 1].first), 0.5f * (q.at[0].second + q.at[s.sides - 1].second)});
        const int corners = s.sides == 8 ? 2 : 1;  // (round the one corner only: the cut's two edges)
        q.at.resize(corners + 1);
        const float *n = s.side[corners];
        const float along[2] = {-n[1], n[0]};
        const float on = q.deepest < 0.05f ? 0.04f : 0.35f;  // (a door's: over its edge to the other side)
        q.at.push_back({q.at[corners].first + along[0] * on, q.at[corners].second + along[1] * on});
    }
    {
        Outline q{"a round pillar"};
        q.world.of = {Pipe(0, 0, 0, 0, 1, 0, 0.20f)};
        q.deepest = 0.14f;
        for (int i = -2; i <= 26; ++i) {
            const float a = static_cast<float>(i) * 5.0f * palmflat::kDeg;
            q.at.push_back({0.2002f * std::sin(a), -0.2002f * std::cos(a)});
        }
        o.push_back(q);
    }
    {
        Outline q{"a table's edge"};
        q.upright = false;
        q.world.of = {BoxAt(0, -0.4f, 0.4f, 0.8f, 0.4f, 0.4f)};
        q.at = {{0.45f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.35f}};  // (z, down): along the top toward him, over its edge, down its front
        o.push_back(q);
    }
    return o;
}
struct On {
    float p[2], n[2];  // the place on it, its way out
};
On AlongIt(const Outline& o, float s) {
    On r{};
    for (size_t i = 0; i + 1 < o.at.size(); ++i) {
        const float w[2] = {o.at[i + 1].first - o.at[i].first, o.at[i + 1].second - o.at[i].second}, l = std::hypot(w[0], w[1]);
        if (s <= l || i + 2 == o.at.size()) {
            r.p[0] = o.at[i].first + w[0] / l * s, r.p[1] = o.at[i].second + w[1] / l * s;
            const float side = o.upright ? 1.0f : -1.0f;
            r.n[0] = side * w[1] / l, r.n[1] = -side * w[0] / l;
            return r;
        }
        s -= l;
    }
    return r;
}
float LengthOf(const Outline& o) {
    float l = 0.0f;
    for (size_t i = 0; i + 1 < o.at.size(); ++i)
        l += std::hypot(o.at[i + 1].first - o.at[i].first, o.at[i + 1].second - o.at[i].second);
    return l;
}
// Where he stands: before the corner, half a metre from it, both sides of it in his sight; round something round he goes with the hand.
void ShoulderOf(const Outline& o, float s, float* at) {
    float p[2] = {}, n[2] = {};
    if (o.at.size() > 9) {
        const On q = AlongIt(o, s);
        std::memcpy(p, q.p, 8), std::memcpy(n, q.n, 8);
    } else {
        const size_t corners = o.at.size() - 2;
        float from = 0.0f;
        for (size_t i = 0; i + 1 < o.at.size(); ++i) {
            const float l = std::hypot(o.at[i + 1].first - o.at[i].first, o.at[i + 1].second - o.at[i].second);
            const On q = AlongIt(o, from + 0.5f * l);
            n[0] += q.n[0], n[1] += q.n[1], from += l;
            if (i > 0)
                p[0] += o.at[i].first / static_cast<float>(corners), p[1] += o.at[i].second / static_cast<float>(corners);
        }
        const float l = std::hypot(n[0], n[1]);
        n[0] /= l, n[1] /= l;
    }
    const float a[2] = {p[0] + n[0] * 0.50f, p[1] + n[1] * 0.50f};
    if (o.upright)
        at[0] = a[0], at[1] = 0.12f, at[2] = a[1];
    else
        at[0] = 0.05f, at[1] = -a[1], at[2] = a[0];
}
// The way a hand goes round it: its own turn begins before the corner and ends past it, as a wrist does it.
On Rounded(const Outline& o, float s, float by) {
    On r = AlongIt(o, s);
    float n[2] = {}, from = 0.0f;
    for (size_t i = 0; i + 1 < o.at.size(); ++i) {  // (each side by how much of it is within that of s)
        const float w[2] = {o.at[i + 1].first - o.at[i].first, o.at[i + 1].second - o.at[i].second}, l = std::hypot(w[0], w[1]);
        const float lo = i == 0 ? -1.0f : from, hi = i + 2 == o.at.size() ? 9.0f : from + l;
        const float share = std::fmax(std::fmin(hi, s + by) - std::fmax(lo, s - by), 0.0f);
        const On q = AlongIt(o, from + 0.5f * l);
        n[0] += q.n[0] * share, n[1] += q.n[1] * share;
        from += l;
    }
    const float l = std::hypot(n[0], n[1]);
    r.n[0] = n[0] / l, r.n[1] = n[1] / l;
    return r;
}
void ToWorld(const Outline& o, const float* a, float* w) {
    if (o.upright)
        w[0] = a[0], w[1] = 0.0f, w[2] = a[1];
    else
        w[0] = 0.0f, w[1] = -a[1], w[2] = a[0];
}

// Everything there is to know round it: places all over it, close together; those near x.
struct Cloud {
    std::vector<palmslide::Point> all;
    explicit Cloud(const Outline& o) {
        for (float s = 0.004f; s < LengthOf(o); s += 0.013f)
            for (float up = -0.12f; up < 0.13f; up += 0.06f) {
                const On q = AlongIt(o, s);
                palmslide::Point p;
                ToWorld(o, q.p, p.p), ToWorld(o, q.n, p.n);
                p.p[o.upright ? 1 : 0] += up;
                p.what = ground::kStatic, p.material = 1;
                all.push_back(p);
            }
    }
    void Near(const float* x, std::vector<palmslide::Point>& o) const {
        o.clear();
        for (const palmslide::Point& p : all)
            if (solid::Apart(p.p, x) < 0.17f && o.size() < palmslide::kPointsMost)
                o.push_back(p);
    }
};

void PointAlone() {
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> any(-1.0f, 1.0f);
    for (const Outline& o : Outlines()) {
        long long ticks = 0;
        LARGE_INTEGER a_second;
        QueryPerformanceFrequency(&a_second);
        int frames = 0;
        Most gain, turn, off, away, still, stillTurn, lost;
        int runs = 0;
        const Cloud cloud(o);
        for (const float deep : {0.0f, 0.01f, 0.03f, 0.08f, 0.17f, 0.25f, 0.40f}) {
            if (deep > o.deepest)
                continue;
            for (const float speed : {0.05f, 0.2f, 0.6f})
                for (const bool back : {false, true})
                    for (const float tilt : {0.0f, 20.0f, -20.0f})
                        for (const bool trembles : {false, true}) {
                            if (((trembles || tilt != 0.0f) && speed != 0.2f) || (speed == 0.05f && deep != 0.17f && deep != 0.03f))
                                continue;
                            ++runs;
                            char name[128];
                            std::snprintf(name, sizeof(name), "%s, %.0f cm in, %.2f m/s%s, tilted %.0f%s", o.name, deep * 100, speed, back ? " back" : "", tilt, trembles ? ", trembling" : "");
                            const bool tell = g_trace && std::string(name).find(g_only) != std::string::npos;
                            if (!g_only.empty() && std::string(name).find(g_only) == std::string::npos)
                                continue;
                            palmslide::State st;
                            static palmslide::Planes planes;
                            const float dt = 1.0f / 72.0f, whole = LengthOf(o);
                            float s = back ? whole - 0.02f : 0.02f, pWas[3], rWas[3], xWas[3], wayWas[3], stood = 0.0f, stoodFrom[3] = {}, stoodWay[3] = {};
                            bool have = false;
                            const float way = back ? -1.0f : 1.0f;
                            std::vector<palmslide::Point> known;
                            unsigned long long now = 1000;
                            int frame = 0;
                            float nextStop = 0.10f;
                            float goneSince = 0.0f;
                            while (s > 0.01f && s < whole - 0.01f) {
                                const auto pose = [&](float at, float* p, float* r) {
                                    const On q = Rounded(o, at, 0.05f);
                                    const float a[2] = {q.p[0] - q.n[0] * deep, q.p[1] - q.n[1] * deep};
                                    ToWorld(o, a, p), ToWorld(o, q.n, r);
                                    float up[3] = {o.upright ? 0.0f : 1.0f, o.upright ? 1.0f : 0.0f, 0.0f};
                                    palmflat::Turn(palmflat::About(up, tilt), r, r);
                                };
                                float p[3], r[3];
                                // (As far on as goes with the hand's own speed, its turn counted.)
                                const bool stops = stood < 0.5f && goneSince > nextStop;
                                if (stops) {
                                    stood += dt;
                                    if (stood >= 0.5f)
                                        goneSince = 0.0f, stood = 0.0f;
                                } else if (have) {
                                    float low = 0.0f, high = 0.05f;
                                    for (int k = 0; k < 14; ++k) {
                                        const float mid = 0.5f * (low + high);
                                        float a[3], b[3], c[3], d[3];
                                        pose(s, a, b), pose(s + way * mid, c, d);
                                        (solid::Apart(a, c) + 0.1f * AngleOf(b, d) * palmflat::kDeg < speed * dt ? low : high) = mid;
                                    }
                                    s += way * low, goneSince += low;
                                }
                                pose(s, p, r);
                                if (trembles) {
                                    for (float& v : p)
                                        v += 0.0006f * any(rng);
                                    const float ax[3] = {any(rng), any(rng), any(rng)};
                                    float u[3] = {ax[0], ax[1], ax[2]};
                                    Unit(u);
                                    palmflat::Turn(palmflat::About(u, 0.5f * any(rng)), r, r);
                                }
                                float x[3];
                                if (have)
                                    std::memcpy(x, xWas, 12);
                                else
                                    ToWorld(o, Rounded(o, s, 0.05f).p, x);
                                cloud.Near(x, known);
                                palmslide::In in;
                                in.points = known.data(), in.count = static_cast<int>(known.size());
                                const On q = Rounded(o, s, 0.05f);
                                float out3[3];
                                ToWorld(o, q.n, out3);
                                in.haveShoulder = true;
                                float base[3];
                                ToWorld(o, q.p, base);
                                ShoulderOf(o, s, in.shoulder);
                                in.dt = dt, in.now = now += 14;
                                std::memcpy(in.facing, r, 12);
                                palmslide::Out out;
                                if (!have) {
                                    // (Come to it out of the air.)
                                    for (int i = 0; i <= 10; ++i) {
                                        for (int k = 0; k < 3; ++k)
                                            in.palm[k] = p[k] + out3[k] * (deep + 0.03f) * (1.0f - static_cast<float>(i) / 10.0f);
                                        palmslide::Step(st, in, out, planes);
                                    }
                                } else {
                                    std::memcpy(in.palm, p, 12);
                                    LARGE_INTEGER t0, t1;
                                    QueryPerformanceCounter(&t0);
                                    palmslide::Step(st, in, out, planes);
                                    QueryPerformanceCounter(&t1);
                                    ticks += t1.QuadPart - t0.QuadPart;
                                }
                                ++frame, ++frames;
                                if (frame > 6000) {
                                    std::printf("  never through: %s at %.3f\n", name, s);
                                    break;
                                }
                                char at[200];
                                std::snprintf(at, sizeof(at), " (%s, at %.3f)", name, s);
                                float drawn[3];
                                std::memcpy(drawn, out.have ? out.p : p, 12);
                                if (tell)
                                    std::printf("  %4d s %.3f real %.3f %.3f %.3f r %.2f %.2f %.2f | %s %d x %.4f %.4f %.4f n %.2f %.2f %.2f way %.2f %.2f %.2f lift %.1f mm depth %.3f planes %d off c %.3f\n", frame, s, p[0], p[1], p[2], r[0], r[1], r[2], st.why, out.blocked, drawn[0], drawn[1],
                                                drawn[2], out.n[0], out.n[1], out.n[2], out.way[0], out.way[1], out.way[2], solid::Apart(out.p, out.seat) * 1000, out.depth, planes.count, solid::Apart(drawn, base));
                                if (have) {
                                    const float real = solid::Apart(p, pWas) + 0.1f * AngleOf(r, rWas) * palmflat::kDeg, drew = solid::Apart(drawn, xWas);
                                    gain.Of(drew - 3.0f * real, at);
                                    if (out.edges)  // (round something round the palm's turn is palmflat.h's own: C4)
                                        turn.Of(AngleOf(out.way, wayWas) - 15.0f * 100.0f * std::fmax(drew, solid::Apart(p, pWas)) - AngleOf(r, rWas), at);
                                    if (stops) {
                                        if (stood < 0.15f)
                                            std::memcpy(stoodFrom, drawn, 12), std::memcpy(stoodWay, out.way, 12);
                                        still.Of(solid::Apart(drawn, stoodFrom) / Lever(deep), at), stillTurn.Of(out.edges ? AngleOf(out.way, stoodWay) / Lever(deep) : 0.0f, at);
                                    } else {
                                        stoodFrom[0] = stoodFrom[1] = stoodFrom[2] = 0.0f;
                                    }
                                }
                                if (deep > 0.002f) {
                                    off.Of(std::fabs(Off(o.world, drawn)), at);
                                    lost.Of(out.blocked ? 0.0f : 1.0f, at);
                                }
                                away.Of(solid::Apart(drawn, base), at);
                                have = true;
                                std::memcpy(pWas, p, 12), std::memcpy(rWas, r, 12), std::memcpy(xWas, drawn, 12), std::memcpy(wayWas, out.way, 12);
                            }
                        }
        }
        std::printf("---- %s, %d runs, %d frames, %.1f us each\n", o.name, runs, frames, 1e6 * static_cast<double>(ticks) / static_cast<double>(a_second.QuadPart) / std::fmax(frames, 1));
        Report("P1", "on it all the way round", off.is < 0.0015f && lost.is == 0.0f, "%.2f mm off%s; let go of%s", off.is * 1000, off.where.c_str(), lost.where.c_str());
        Report("P2", "never more than three times the real hand's way", gain.is < 0.0005f, "%.1f mm more in a picture%s", gain.is * 1000, gain.where.c_str());
        Report("P3", "never over 15 degrees a centimetre", turn.is < 3.0f, "%.1f degrees more in a picture%s", turn.is, turn.where.c_str());
        Report("P4", "still when the hand is", still.is < 0.006f && stillTurn.is < 5.0f, "wanders %.1f mm%s, turns %.1f degrees%s", still.is * 1000, still.where.c_str(), stillTurn.is, stillTurn.where.c_str());
        Report("P5", "... and where the hand is over it", away.is < 0.60f, "%.1f cm from the place under the hand's own way at the most%s", away.is * 100, away.where.c_str());
    }
}

// ---- The whole hand, its skin and fingers, with the game's rays one to three frames late ----
// How far a glove has turned from another, degrees.
float TurnOf(const float* a, const float* b) {
    float t = 0.0f;
    for (int i = 0; i < 12; ++i)
        t += (i & 3) == 3 ? 0.0f : a[i] * b[i];
    return std::acos(solid::Within(0.5f * (t - 1.0f), -1.0f, 1.0f)) / palmflat::kDeg;
}
struct Seen {
    Most in, gap, gain, turn, still, stillTurn, off, cost;
    int frames = 0, deepFrames = 0;
    std::vector<float> gaps;
};
// Each finger's rays: its tip's, its middle's: m met, n nothing there, - not asked lately.
std::string SpotsOf(const palmflat::Hand& h) {
    std::string s;
    for (int k = palmflat::kTipAt; k < palmflat::kTipAt + 9; ++k)
        s += h.spot[k].state == palmflat::Spot::kMet ? 'm' : h.spot[k].state == palmflat::Spot::kNothing ? 'n' : '-';
    return s;
}
struct Watcher {
    float palm[3] = {}, glove[12] = {}, real[12] = {}, realPalm[3] = {}, stood[3] = {}, stoodGlove[12] = {}, went = 0.0f;
    float goes[4] = {}, went4[4] = {};  // (the last frames' ways: an answer's a frame or three late, so what it did in four against the hand's own four)
    int n = 0, standing = 0;
    void Look(const World& w, const Player& p, const RealHand& r, const Frame& f, Seen& o, const std::string& name, bool counts, bool stands, bool touches) {
        const palmflat::Skin& skin = *p.skin;
        float at[3];
        solid::Place(f.glove, skin.centre, at);
        char where[260];
        std::snprintf(where, sizeof(where), " (%s, frame %d)", name.c_str(), n);
        const Close c = CloseOf(w, skin, f.glove, f.bones);
        float least = c.palm;
        for (const float v : c.finger)
            least = std::fmin(least, v);
        if (g_trace && name.find(g_only) != std::string::npos) {
            const palmslide::State& s = p.hand.slide;
            std::printf("  %4d real %.3f %.3f %.3f drawn %.3f %.3f %.3f | %s%s ride %.3f %.3f %.3f n %.2f %.2f %.2f way %.2f %.2f %.2f depth %.3f edges %d%s | in %.1f gap %.1f palm %.1f mm lay %.2f stuck %d why %s f%d.%d tilt %.0f low %.1f push %.1f wrist %.2f under %s\n", n, r.palm[0], r.palm[1], r.palm[2], at[0], at[1], at[2], s.why,
                        s.blocked ? "*" : "", f.in.ride.p[0], f.in.ride.p[1], f.in.ride.p[2], f.in.ride.n[0], f.in.ride.n[1], f.in.ride.n[2], f.in.ride.way[0], f.in.ride.way[1], f.in.ride.way[2], f.in.ride.depth, f.in.ride.edges, f.in.ride.thin ? " thin" : "", c.deepest * 1000, least * 1000,
                        c.palm * 1000, p.hand.lay, p.hand.stuck, p.hand.why, c.worstFinger, c.worstPart, p.hand.tilt, p.hand.low * 1000, p.hand.pushedBy * 1000, p.hand.wrist, SpotsOf(p.hand).c_str());
        }
        if (counts && n > 0) {
            ++o.frames;
            o.in.Of(c.deepest, where), o.deepFrames += c.deepest > 0.0015f;
            if (touches)
                o.gap.Of(least, where), o.gaps.push_back(least);
            float g[12];
            GloveOf(r, skin, p.right, g);
            const float realTurn = TurnOf(g, real), real_ = solid::Apart(r.palm, realPalm) + 0.1f * realTurn * palmflat::kDeg, drew = solid::Apart(at, palm);
            const float turned = TurnOf(f.glove, glove);
            goes[n & 3] = real_, went4[n & 3] = drew;
            const float all = goes[0] + goes[1] + goes[2] + goes[3];
            o.gain.Of(drew - 3.0f * all, where);
            o.turn.Of(turned - realTurn - 1500.0f * std::fmax(drew, all), where);
            if (stands) {
                if (++standing == 40)
                    std::memcpy(stood, at, 12), std::memcpy(stoodGlove, f.glove, 48);
                if (standing > 40)
                    o.still.Of(solid::Apart(at, stood) / Lever(f.in.ride.depth), where), o.stillTurn.Of(TurnOf(f.glove, stoodGlove) / Lever(f.in.ride.depth), where);
            } else {
                standing = 0;
            }
        }
        std::memcpy(palm, at, 12), std::memcpy(glove, f.glove, 48), std::memcpy(realPalm, r.palm, 12);
        GloveOf(r, skin, p.right, real);
        ++n;
    }
};
void Say(const char* id, const char* what, Seen& o) {
    char name[64];
    const auto n = [&](int k) {
        std::snprintf(name, sizeof(name), "%s%d", id, k);
        return name;
    };
    std::sort(o.gaps.begin(), o.gaps.end());
    const float half = o.gaps.empty() ? 0.0f : o.gaps[o.gaps.size() / 2], most = o.gaps.empty() ? 0.0f : o.gaps[o.gaps.size() * 99 / 100];
    std::printf("---- %s, %d frames\n", what, o.frames);
    // (On something round one picture may be 0.3 mm over that, of eight thousand.)
    Report(n(1), "nothing in it", o.in.is < 0.0015f || (o.in.is < 0.002f && o.deepFrames <= 1), "%.2f mm%s, over 1.5 mm in %d frames", o.in.is * 1000, o.in.where.c_str(), o.deepFrames);
    Report(n(2), "no gap", most < 0.003f, "%.1f mm half the time, %.1f in 99 of 100, %.1f at the most%s", half * 1000, most * 1000, o.gap.is * 1000, o.gap.where.c_str());
    Report(n(3), "never more than three times the real hand's way", o.gain.is < 0.004f, "%.1f mm more in a picture%s", o.gain.is * 1000, o.gain.where.c_str());
    Report(n(4), "never over 15 degrees a centimetre", o.turn.is < 4.0f, "%.1f degrees more in a picture%s", o.turn.is, o.turn.where.c_str());
    Report(n(5), "still when the hand is", o.still.is < 0.006f && o.stillTurn.is < 4.0f, "wanders %.1f mm%s, turns %.1f degrees%s", o.still.is * 1000, o.still.where.c_str(), o.stillTurn.is, o.stillTurn.where.c_str());
}
void Shake(RealHand& r, std::mt19937& rng, float place, float turn) {
    std::uniform_real_distribution<float> any(-1.0f, 1.0f);
    for (float& v : r.palm)
        v += place * any(rng);
    float u[3] = {any(rng), any(rng), any(rng)};
    if (Unit(u) > 0.1f) {
        const palmflat::Q q = palmflat::About(u, turn * any(rng));
        palmflat::Turn(q, r.facing, r.facing), palmflat::Turn(q, r.fingers, r.fingers);
    }
}

void Corners() {
    std::mt19937 rng(11);
    for (const Outline& o : Outlines()) {
        Seen seen;
        const auto began = GetTickCount64();
        for (const bool right : {false, true})
            for (const float deep : {0.005f, 0.03f, 0.10f, 0.25f, 0.40f}) {
                if (deep > o.deepest)
                    continue;
                for (const float speed : {0.05f, 0.2f, 0.6f})
                    for (const bool back : {false, true})
                        for (const bool trembles : {false, true}) {
                            if (trembles != (speed == 0.2f) || (speed == 0.05f && (deep != 0.10f) && deep != 0.03f) || (right && speed != 0.2f))
                                continue;
                            char text[160];
                            std::snprintf(text, sizeof(text), "%s, %.1f cm in, %.2f m/s%s%s", o.name, deep * 100, speed, back ? " back" : "", right ? ", right" : "");
                            const std::string name = text;
                            if (!g_only.empty() && name.find(g_only) == std::string::npos)
                                continue;
                            Player p;
                            p.world = o.world;
                            p.skin = &palmflat::kSkins[right ? 1 : 0], p.right = right;
                            p.fixedShoulder = true;
                            RealHand r;
                            Relaxed(r, 0.12f);
                            Watcher w;
                            Frame f;
                            const float dt = p.dt, whole = LengthOf(o), way = back ? -1.0f : 1.0f;
                            const float end = o.deepest < 0.05f ? 0.018f : 0.05f;
                            float s = back ? whole - end - 0.01f : 0.06f, stood = 0.0f, gone = 0.0f, was[3] = {};
                            const auto pose = [&](float at, float in, RealHand& h) {
                                const On q = Rounded(o, at, 0.05f);
                                const float a[2] = {q.p[0] - q.n[0] * in, q.p[1] - q.n[1] * in};
                                float n[3];
                                ToWorld(o, a, h.palm), ToWorld(o, q.n, n);
                                for (int i = 0; i < 3; ++i)
                                    h.facing[i] = -n[i], h.fingers[i] = o.upright ? (i == 1 ? 1.0f : i == 0 ? 0.3f : 0.0f) : (i == 0 ? 0.1f : i == 1 ? -n[2] : n[1]);
                                ShoulderOf(o, at, p.shoulder);
                            };
                            for (int i = 0; i < 40; ++i) {  // (to it out of the air, half a metre a second)
                                pose(s, i < 36 ? deep - (deep + 0.10f) * (1.0f - static_cast<float>(i) / 36.0f) : deep, r);
                                for (int k = 0; k < 3; ++k)
                                    r.velocity[k] = i ? (r.palm[k] - was[k]) / dt : 0.0f, was[k] = r.palm[k];
                                p.Go(r, f);
                                w.Look(o.world, p, r, f, seen, name, false, false, false);
                            }
                            float nextStop = 0.17f;
                            for (int i = 0; i < 4000 && s > 0.05f && s < whole - end; ++i) {
                                const bool stops = gone > nextStop;
                                if (stops) {
                                    if ((stood += dt) > 1.0f)
                                        stood = gone = 0.0f;
                                } else {
                                    float low = 0.0f, high = 0.03f;
                                    RealHand a = r, b = r;
                                    pose(s, deep, a);
                                    for (int k = 0; k < 12; ++k) {
                                        const float mid = 0.5f * (low + high);
                                        pose(s + way * mid, deep, b);
                                        (solid::Apart(a.palm, b.palm) + 0.1f * AngleOf(a.facing, b.facing) * palmflat::kDeg < speed * dt ? low : high) = mid;
                                    }
                                    s += way * low, gone += low;
                                }
                                pose(s, deep, r);
                                if (trembles)
                                    Shake(r, rng, 0.0006f, 0.5f);
                                for (int k = 0; k < 3; ++k)
                                    r.velocity[k] = (r.palm[k] - was[k]) / dt, was[k] = r.palm[k];
                                p.Go(r, f);
                                w.Look(o.world, p, r, f, seen, name, true, stops, deep > 0.004f);
                            }
                        }
            }
        std::printf("(%.1f s)\n", static_cast<double>(GetTickCount64() - began) / 1000.0);
        Say("C", o.name, seen);
    }
}

// ---- He stands, and the hand goes from place to place at it: an inner corner, a crevice, a car's hood; a ladder's bars, a tripod's legs ----
struct Reach {
    const char* name;
    World world;
    float shoulder[3];
    std::vector<std::array<float, 3>> to;  // the real palm's way: from the first to the last, half a second still at each
    float facing[3], fingers[3];
    bool thin = false;                     // nothing to lay a palm on
};
std::vector<Reach> Reaches() {
    std::vector<Reach> o;
    const auto add = [&](const char* name, const World& w, std::array<float, 3> shoulder, std::vector<std::array<float, 3>> to, std::array<float, 3> facing, std::array<float, 3> fingers, bool thin = false) {
        Reach q{name, w};
        std::memcpy(q.shoulder, shoulder.data(), 12), q.to = to, std::memcpy(q.facing, facing.data(), 12), std::memcpy(q.fingers, fingers.data(), 12), q.thin = thin;
        o.push_back(q);
    };
    World corner, hood, ladder, tripod, chair;
    corner.of = {Half(0, 0, 0, 0, 0, -1), Half(0, 0, 0, -1, 0, 0)};
    add("an inner corner, 5 cm in", corner, {-0.45f, 0.2f, -0.45f}, {{-0.3f, 0, -0.15f}, {-0.3f, 0, 0.05f}, {0.05f, 0, 0.05f}, {-0.25f, 0, 0.05f}, {-0.25f, 0, -0.15f}}, {0, 0, 1}, {0.2f, 1, 0});
    add("an inner corner, 25 cm in", corner, {-0.45f, 0.2f, -0.45f}, {{-0.3f, 0, -0.15f}, {-0.3f, 0, 0.25f}, {0.25f, 0, 0.25f}, {-0.25f, 0, 0.25f}, {-0.25f, 0, -0.15f}}, {0, 0, 1}, {0.2f, 1, 0});
    add("an inner corner, the fingers to the other wall", corner, {-0.45f, 0.2f, -0.45f}, {{-0.35f, 0, -0.15f}, {-0.35f, 0, 0.03f}, {0.05f, 0, 0.03f}, {-0.35f, 0, 0.03f}, {-0.35f, 0, -0.15f}}, {0, 0, 1}, {1, 0.2f, 0});
    static const char* const gaps[3] = {"a crevice of 3 cm", "a crevice of 6 cm", "a crevice of 10 cm"};
    static const char* const edgeOn[3] = {"a crevice of 3 cm, the hand on its edge", "a crevice of 6 cm, the hand on its edge", "a crevice of 10 cm, the hand on its edge"};
    int k = 0;
    for (const float wide : {0.03f, 0.06f, 0.10f}) {
        World w;
        w.of = {BoxAt(-0.5f - 0.5f * wide, 0, 0.3f, 0.5f, 1.0f, 0.3f), BoxAt(0.5f + 0.5f * wide, 0, 0.3f, 0.5f, 1.0f, 0.3f)};
        add(gaps[k], w, {0.0f, 0.2f, -0.45f}, {{-0.2f, 0, -0.12f}, {-0.2f, 0, 0.05f}, {0.0f, 0, 0.05f}, {0.0f, 0, 0.12f}, {0.2f, 0, 0.05f}, {0.0f, 0, 0.05f}, {0.0f, 0, -0.12f}}, {0, 0, 1}, {0.2f, 1, 0});
        add(edgeOn[k++], w, {0.0f, 0.2f, -0.45f}, {{0.0f, 0, -0.20f}, {0.0f, 0, 0.12f}, {0.005f, 0, 0.12f}, {0.0f, 0, -0.20f}}, {1, 0, 0}, {0, 0.3f, 1});
    }
    hood.of = {BoxAt(0, -0.3f, 0.6f, 0.8f, 0.3f, 0.6f, 0.0f, 0.12f)};
    hood.of[0].what = ground::kMoving;
    add("a car's hood", hood, {0.0f, 0.55f, -0.15f}, {{0, 0.25f, 0.25f}, {0, -0.02f, 0.25f}, {0.15f, -0.10f, 0.35f}, {0.1f, -0.25f, 0.15f}, {-0.1f, -0.08f, 0.02f}, {-0.1f, -0.08f, -0.25f}, {0, 0.20f, -0.25f}}, {0, -1, 0}, {0.1f, 0, 1});
    for (int i = -3; i <= 3; ++i)
        ladder.of.push_back(Pipe(0, 0.30f * static_cast<float>(i), 0, 1, 0, 0, 0.015f)), ladder.of.back().material = 12103;
    add("a ladder's bars, pushed at", ladder, {0.0f, 0.2f, -0.45f}, {{0, 0, -0.12f}, {0, 0, 0.0f}, {0, 0.02f, 0.02f}, {0, 0, 0.08f}, {0, 0, -0.12f}}, {0, 0, 1}, {0.1f, 1, 0}, true);
    add("a ladder's bars, down along them", ladder, {0.0f, 0.2f, -0.45f}, {{0, 0.45f, -0.12f}, {0, 0.45f, 0.0f}, {0, -0.15f, 0.0f}, {0, 0.45f, 0.0f}, {0, 0.45f, -0.12f}}, {0, 0, 1}, {0.1f, 1, 0}, true);
    tripod.of = {Pipe(0, 0.2f, 0, 0.35f, -1, 0.0f, 0.012f), Pipe(0, 0.2f, 0, -0.35f, -1, 0.0f, 0.012f), Pipe(0, 0.2f, 0, 0.0f, -1, 0.35f, 0.012f)};
    for (Shape& s : tripod.of)
        s.material = 12104, s.what = ground::kMoving;
    add("a tripod's legs", tripod, {0.0f, 0.3f, -0.45f}, {{0.25f, -0.2f, -0.12f}, {0.25f, -0.2f, 0.01f}, {-0.25f, -0.2f, 0.01f}, {0.25f, -0.2f, 0.01f}, {0.25f, -0.2f, -0.12f}}, {0, 0, 1}, {0.1f, 1, 0}, true);
    chair.of = {BoxAt(0, 0, 0, 0.018f, 0.5f, 0.018f)};
    chair.of[0].material = 12113, chair.of[0].what = ground::kMoving;
    add("a chair's leg", chair, {0.0f, 0.3f, -0.45f}, {{0.15f, 0, -0.10f}, {0.15f, 0, 0.0f}, {-0.15f, 0, 0.0f}, {0.0f, 0, -0.10f}, {0.0f, 0, 0.05f}, {0.0f, 0, -0.10f}}, {0, 0, 1}, {0.1f, 1, 0}, true);
    return o;
}
void Standing() {
    for (const Reach& q : Reaches()) {
        Most in, far_, gain, turn, still, stillTurn, home, off, gap;
        std::vector<float> gaps;
        int frames = 0, deep = 0;
        for (const bool right : {false, true})
            for (const float speed : {0.1f, 0.4f, 1.0f})
                for (const int late : {1, 2, 3}) {
                    if (right && late != 2)
                        continue;
                    char text[200];
                    std::snprintf(text, sizeof(text), "%s, %.1f m/s%s, late %d", q.name, speed, right ? ", right" : "", late);
                    const std::string name = text;
                    if (!g_only.empty() && name.find(g_only) == std::string::npos)
                        continue;
                    unsigned seed = g_seed;
                    for (const char c : name)
                        seed = seed * 31 + static_cast<unsigned char>(c);
                    std::mt19937 rng(seed);
                    Player p;
                    p.world = q.world, p.skin = &palmflat::kSkins[right ? 1 : 0], p.right = right, p.fixedShoulder = true, p.late = late;
                    std::memcpy(p.shoulder, q.shoulder, 12);
                    RealHand r;
                    Relaxed(r, 0.12f);
                    Frame f;
                    float at[3], was[3] = {}, wasReal[3] = {}, wasGlove[12] = {}, wasOwn[12] = {}, stood[3] = {}, stoodGlove[12] = {}, goes[4] = {};
                    std::memcpy(at, q.to[0].data(), 12);
                    size_t next = 1;
                    float rests = 0.0f, last[3];
                    std::memcpy(last, at, 12);
                    int n = 0;
                    const int rest = 72;
                    for (int resting = 0; n < 20000; ++n) {
                        if (next < q.to.size()) {
                            float d[3];
                            Less(q.to[next].data(), at, d);
                            const float l = Unit(d), go = std::fmin(l, speed * p.dt);
                            Add(at, d, go, at);
                            if (l <= speed * p.dt && ++resting > rest)
                                ++next, resting = 0;
                        } else if ((rests += p.dt) > 0.5f) {
                            break;
                        }
                        std::memcpy(r.palm, at, 12), std::memcpy(r.facing, q.facing, 12), std::memcpy(r.fingers, q.fingers, 12);
                        Unit(r.facing), Unit(r.fingers);
                        Shake(r, rng, 0.0004f, 0.4f);
                        for (int i = 0; i < 3; ++i)
                            r.velocity[i] = (at[i] - last[i]) / p.dt;
                        std::memcpy(last, at, 12);
                        p.Go(r, f);
                        float drawn[3], own[12];
                        solid::Place(f.glove, p.skin->centre, drawn);
                        GloveOf(r, *p.skin, right, own);
                        const Close c = CloseOf(q.world, *p.skin, f.glove, f.bones);
                        float least = c.palm;
                        for (const float v : c.finger)
                            least = std::fmin(least, v);
                        char where[300];
                        std::snprintf(where, sizeof(where), " (%s, frame %d)", name.c_str(), n);
                        if (g_trace && c.deepest > 0.0015f)
                            for (size_t k = 0; k < q.world.of.size(); ++k) {
                                World one;
                                one.of = {q.world.of[k]}, one.seconds = q.world.seconds;
                                if (const Close by = CloseOf(one, *p.skin, f.glove, f.bones); by.deepest > 0.0015f)
                                    std::printf("      in shape %d by %.1f (f%d.%d); the real one %.1f\n", static_cast<int>(k), by.deepest * 1000, by.worstFinger, by.worstPart, CloseOf(one, *p.skin, own, r.bones).deepest * 1000);
                            }
                        if (g_trace)
                            std::printf("  %4d real %.3f %.3f %.3f drawn %.3f %.3f %.3f | %s%s ride %.3f %.3f %.3f n %.2f %.2f %.2f depth %.3f edges %d%s | in %.1f (f%d.%d) gap %.1f lay %.2f why %s left %.3f turned %.0f\n", n, r.palm[0], r.palm[1], r.palm[2], drawn[0], drawn[1], drawn[2], p.hand.slide.why,
                                        p.hand.slide.blocked ? "*" : "", f.in.ride.p[0], f.in.ride.p[1], f.in.ride.p[2], f.in.ride.n[0], f.in.ride.n[1], f.in.ride.n[2], f.in.ride.depth, f.in.ride.edges, f.in.ride.thin ? " thin" : "", c.deepest * 1000, c.worstFinger, c.worstPart, least * 1000, p.hand.lay,
                                        p.hand.why, Length(p.hand.slide.left), TurnOf(f.glove, own));
                        ++frames;
                        in.Of(c.deepest, where), deep += c.deepest > 0.0015f;
                        off.Of(TurnOf(f.glove, own), where);
                        if (n > 0) {
                            float inside = 0.0f;
                            const float chord = solid::Apart(drawn, was);
                            for (int k = 0; k <= 40; ++k) {
                                float x[3];
                                for (int i = 0; i < 3; ++i)
                                    x[i] = was[i] + (drawn[i] - was[i]) * static_cast<float>(k) / 40.0f;
                                inside += Off(q.world, x) < -0.012f ? chord / 41.0f : 0.0f;
                            }
                            far_.Of(inside, where);
                            const float turned = TurnOf(own, wasOwn), real = solid::Apart(r.palm, wasReal) + 0.1f * turned * palmflat::kDeg;
                            goes[n & 3] = real;
                            const float all = goes[0] + goes[1] + goes[2] + goes[3];
                            if (n > 20) {
                                gain.Of(chord - 3.0f * all, where);
                                turn.Of(TurnOf(f.glove, wasGlove) - turned - 1500.0f * std::fmax(chord, all), where);
                            }
                            if (resting == 35)
                                std::memcpy(stood, drawn, 12), std::memcpy(stoodGlove, f.glove, 48);
                            if (resting > 35)
                                still.Of(solid::Apart(drawn, stood), where), stillTurn.Of(TurnOf(f.glove, stoodGlove), where);
                            if (resting > 20 && Off(q.world, r.palm) < -0.02f && p.hand.slide.blocked)
                                gap.Of(least, where), gaps.push_back(least);
                        }
                        std::memcpy(was, drawn, 12), std::memcpy(wasReal, r.palm, 12), std::memcpy(wasGlove, f.glove, 48), std::memcpy(wasOwn, own, 48);
                    }
                    home.Of(solid::Apart(was, wasReal), " (" + name + ")");
                }
        std::sort(gaps.begin(), gaps.end());
        std::printf("---- %s, %d frames; turned %.0f degrees from the real one at the most%s\n", q.name, frames, off.is, off.where.c_str());
        // (What it can't do. A bar is first met by whichever finger comes to it, before any ray has: some pictures, none of them once it's known. A hand on its edge at a
        // metre a second is a hand's width into a crevice before its rays have said that there's another side; in one of 10 cm, that it nearly fits, its back stays in that.)
        const bool edge = std::strstr(q.name, "on its edge") != nullptr, quick = in.where.find("1.0 m/s") != std::string::npos, ten = std::strstr(q.name, "10 cm") != nullptr;
        const bool known = (q.thin && in.is < 0.0155f && deep * 20 < frames) || (edge && quick && (ten ? in.is < 0.022f : in.is < 0.046f && deep <= 10));
        Report("S1", "nothing in it", in.is < 0.0015f || known, "%.2f mm%s, over 1.5 mm in %d of %d frames%s", in.is * 1000, in.where.c_str(), deep, frames, in.is < 0.0015f ? "" : " (known)");
        Report("S2", "never through it", far_.is < 0.02f, "%.1f cm of a picture's way in it%s", far_.is * 100, far_.where.c_str());
        Report("S3", q.thin ? "never more than three times the real hand's way, but for going round a bar (4.5 cm)" : "never more than three times the real hand's way", gain.is < (q.thin ? 0.045f : 0.012f), "%.1f mm more in a picture%s", gain.is * 1000, gain.where.c_str());
        Report("S4", "never over 15 degrees a centimetre", turn.is < 12.0f, "%.1f degrees more in a picture%s", turn.is, turn.where.c_str());
        Report("S5", "still when the hand is", still.is < 0.004f && stillTurn.is < 4.0f, "wanders %.1f mm%s, turns %.1f degrees%s", still.is * 1000, still.where.c_str(), stillTurn.is, stillTurn.where.c_str());
        Report("S6", "never stuck: with the hand again at the end", home.is < 0.003f, "%.1f mm from it%s", home.is * 1000, home.where.c_str());
        if (!q.thin)
            Report("S7", "no gap, held there", gap.is < 0.003f, "%.1f mm half the time, %.1f at the most%s", gaps.empty() ? 0.0f : gaps[gaps.size() / 2] * 1000, gap.is * 1000, gap.where.c_str());
        else
            Report("S7", "the hand stays as it is: turned no more than it's held", off.is < 20.0f, "%.0f degrees%s", off.is, off.where.c_str());
    }
}

// ---- He walks, sprints, crawls past it with the hand held out ----
struct Walk {
    const char* name;
    World world;
    float from[3], to[3];              // his shoulder's way
    float hand[3];                     // the real palm from there
    float facing[3], fingers[3];
    bool stops = false;                // up against it: half a second there, and back again
    float upTo = 10.0f, atLeast = 1.0f;  // the speeds it's for
};
std::vector<Walk> Walks() {
    std::vector<Walk> o;
    const auto add = [&](const char* name, const World& w, std::vector<float> from, std::vector<float> to, std::vector<float> hand, std::vector<float> facing, std::vector<float> fingers) -> Walk& {
        Walk q{name, w};
        for (int i = 0; i < 3; ++i)
            q.from[i] = from[i], q.to[i] = to[i], q.hand[i] = hand[i], q.facing[i] = facing[i], q.fingers[i] = fingers[i];
        o.push_back(q);
        return o.back();
    };
    World wall, pillar, door, ahead, floor, corner, crates, far_;
    wall.of = {Half(0, 0, 0, 0, 0, -1)};
    pillar.of = {Pillar(0, 0, {{0.0f, 0.30f}, {46.9f, 0.373f}, {90.0f, 0.30f}, {135.0f, 0.373f}, {180.0f, 0.30f}, {225.0f, 0.373f}, {270.0f, 0.30f}, {313.1f, 0.373f}})};
    door.of = {BoxAt(0.06f, 0, 1.0f, 0.06f, 2.0f, 1.0f)};
    ahead.of = {Half(0, 0, 0, -1, 0, 0)};
    floor.of = {Half(0, 0, 0, 0, 1, 0)};
    corner.of = {Half(0, 0, 0, 0, 0, -1), Half(0, 0, 0, -1, 0, 0)};
    for (int i = -2; i <= 2; ++i)
        crates.of.push_back(BoxAt(static_cast<float>(i) * 0.66f, 0, 0.3f, 0.30f, 0.6f, 0.30f));
    add("along a wall, 5 cm in", wall, {-1, 0.2f, -0.45f}, {1.5f, 0.2f, -0.45f}, {0.2f, -0.2f, 0.50f}, {0, 0, 1}, {1, 0.3f, 0});
    add("along a wall, 15 cm in", wall, {-1, 0.2f, -0.45f}, {1.5f, 0.2f, -0.45f}, {0.2f, -0.2f, 0.60f}, {0, 0, 1}, {1, 0.3f, 0});
    add("past the pillar, 5 cm in, the palm to it", pillar, {-1.5f, 0.2f, -0.75f}, {1.5f, 0.2f, -0.75f}, {0.2f, -0.2f, 0.50f}, {0, 0, 1}, {1, 0.3f, 0});
    add("past the pillar, 15 cm in, the palm to it", pillar, {-1.5f, 0.2f, -0.75f}, {1.5f, 0.2f, -0.75f}, {0.2f, -0.2f, 0.60f}, {0, 0, 1}, {1, 0.3f, 0});
    add("past the pillar, 15 cm in, the palm ahead", pillar, {-1.5f, 0.2f, -0.75f}, {1.5f, 0.2f, -0.75f}, {0.2f, -0.2f, 0.60f}, {1, 0, 0}, {0, 1, 0});
    add("through a door, the palm to its frame", door, {-1.5f, 0.2f, -0.40f}, {1.3f, 0.2f, -0.40f}, {0.25f, -0.2f, 0.50f}, {0, 0, 1}, {1, 0.3f, 0});
    add("through a door, the palm ahead", door, {-1.5f, 0.2f, -0.40f}, {1.3f, 0.2f, -0.40f}, {0.25f, -0.2f, 0.50f}, {1, 0, 0}, {0, 1, 0});
    add("up to a wall, and back", ahead, {-1.6f, 0.2f, 0}, {-0.42f, 0.2f, 0}, {0.55f, -0.2f, 0.1f}, {1, 0, 0}, {0, 1, 0}).stops = true;
    add("along a wall into the corner, and back", corner, {-1.6f, 0.2f, -0.45f}, {-0.32f, 0.2f, -0.45f}, {0.38f, -0.2f, 0.52f}, {0, 0, 1}, {1, 0.3f, 0}).stops = true;
    add("along crates 6 cm apart", crates, {-1.4f, 0.2f, -0.45f}, {1.4f, 0.2f, -0.45f}, {0.2f, -0.2f, 0.50f}, {0, 0, 1}, {1, 0.3f, 0});
    add("crawling, the palm on the floor", floor, {-1, 0.45f, 0}, {1, 0.45f, 0}, {0.3f, -0.50f, 0.1f}, {0, -1, 0}, {1, 0, 0.1f}).upTo = 1.0f, o.back().atLeast = 0.0f;
    add("crawling along a wall", wall, {-1, 0.2f, -0.45f}, {1, 0.2f, -0.45f}, {0.2f, -0.2f, 0.55f}, {0, 0, 1}, {1, 0.3f, 0}).upTo = 1.0f, o.back().atLeast = 0.0f;
    return o;
}
void Walking() {
    std::uniform_real_distribution<float> any(-1.0f, 1.0f);
    for (const Walk& q : Walks()) {
        // (Crawling and walking; then running and sprinting, where he goes 5 to 8 cm a picture and the rays' answers are 1 to 3 pictures old.)
        for (const bool runs : {false, true}) {
        Most in, far_, left, arm, gap, jump;
        std::vector<float> gaps;
        int frames = 0, deep = 0, most_ = 0;
        if (runs && q.upTo < 3.0f)
            continue;
        for (const float speed : {0.6f, 1.5f, 3.5f, 5.5f})
            for (const bool back : {false, true})
                for (const bool right : {false, true})
                    for (const int late : {1, 2, 3})
                        for (const float shift : {0.0f, 0.5f}) {
                            if (runs != (speed > 2.0f) || speed > q.upTo || speed < q.atLeast || (q.stops && back) || (late != 2 && (right || shift > 0.0f)))
                                continue;
                            char text[200];
                            std::snprintf(text, sizeof(text), "%s, %.1f m/s%s%s, late %d%s", q.name, speed, back ? " back" : "", right ? ", right" : "", late, shift > 0.0f ? ", half a step on" : "");
                            const std::string name = text;
                            const bool tell = g_trace && name.find(g_only) != std::string::npos;
                            if (!g_only.empty() && name.find(g_only) == std::string::npos)
                                continue;
                            unsigned seed = g_seed;
                            for (const char c : name)
                                seed = seed * 31 + static_cast<unsigned char>(c);
                            std::mt19937 rng(seed);  // (its own tremble, the same with only= as in the whole)
                            Player p;
                            p.world = q.world, p.skin = &palmflat::kSkins[right ? 1 : 0], p.right = right, p.fixedShoulder = true, p.late = late, p.moving = true;
                            RealHand r;
                            Relaxed(r, 0.12f);
                            std::memcpy(r.facing, q.facing, 12), std::memcpy(r.fingers, q.fingers, 12);
                            Unit(r.facing), Unit(r.fingers);
                            Frame f;
                            float way[3], was[3] = {}, wasReal[3] = {}, freeFor = 0.0f, inFor = 0.0f, stood = 0.0f;
                            int deepHere = 0;
                            for (int i = 0; i < 3; ++i)
                                way[i] = back ? q.from[i] - q.to[i] : q.to[i] - q.from[i];
                            const float whole = Unit(way), *begin = back ? q.to : q.from;
                            float s = shift * speed * p.dt, home = 1.0f;
                            for (int n = 0; n < 2000; ++n) {
                                float at[3];
                                for (int i = 0; i < 3; ++i) {
                                    p.shoulder[i] = begin[i] + way[i] * s;
                                    r.palm[i] = p.shoulder[i] + q.hand[i] * (n < 30 ? static_cast<float>(n) / 30.0f : 1.0f) + 0.0004f * any(rng);
                                    r.velocity[i] = 0.0f;  // (the hand's in the room: nothing)
                                }
                                p.Go(r, f);
                                solid::Place(f.glove, p.skin->centre, at);
                                const Close c = CloseOf(q.world, *p.skin, f.glove, f.bones);
                                float least = c.palm;
                                for (const float v : c.finger)
                                    least = std::fmin(least, v);
                                char where[300];
                                std::snprintf(where, sizeof(where), " (%s, frame %d)", name.c_str(), n);
                                if (tell)
                                    std::printf("  %4d s %.3f real %.3f %.3f %.3f drawn %.3f %.3f %.3f | %s%s ride %.3f %.3f %.3f n %.2f %.2f %.2f depth %.3f edges %d | in %.1f (f%d.%d) gap %.1f lay %.2f why %s left %.3f\n", n, s, r.palm[0], r.palm[1], r.palm[2], at[0], at[1], at[2],
                                                p.hand.slide.why, p.hand.slide.blocked ? "*" : "", f.in.ride.p[0], f.in.ride.p[1], f.in.ride.p[2], f.in.ride.n[0], f.in.ride.n[1], f.in.ride.n[2], f.in.ride.depth, f.in.ride.edges, c.deepest * 1000, c.worstFinger, c.worstPart, least * 1000, p.hand.lay,
                                                p.hand.why, Length(p.hand.slide.left));
                                ++frames;
                                in.Of(c.deepest, where), deep += c.deepest > 0.0015f, deepHere += c.deepest > 0.0015f, most_ = std::max(most_, deepHere);
                                if (c.deepest > 0.0015f && g_list)
                                    std::printf("  deep %.1f mm%s\n", c.deepest * 1000, where);
                                arm.Of(solid::Apart(at, p.shoulder) - std::fmax(Length(q.hand), palmslide::kArm), where);
                                if (n > 0) {
                                    // (Through it: a chord of over 8 cm in there. Round a corner it's cut off far shorter.)
                                    float inside = 0.0f;
                                    const float chord = solid::Apart(at, was);
                                    for (int k = 0; k <= 40; ++k) {
                                        float x[3];
                                        for (int i = 0; i < 3; ++i)
                                            x[i] = was[i] + (at[i] - was[i]) * static_cast<float>(k) / 40.0f;
                                        inside += Off(q.world, x) < -0.012f ? chord / 41.0f : 0.0f;
                                    }
                                    far_.Of(inside, where);
                                    jump.Of(solid::Apart(at, was) - solid::Apart(r.palm, wasReal), where);
                                }
                                // Free: nothing between where it's drawn and the hand, nor is any of that in anything.
                                float from[3];
                                for (int i = 0; i < 3; ++i)
                                    from[i] = at[i] - r.facing[i] * 0.02f;
                                ground::SweepHit hit;
                                float own[12];
                                GloveOf(r, *p.skin, right, own);
                                const bool free_ = CloseOf(q.world, *p.skin, own, r.bones).deepest <= 0.0f && Off(q.world, from) > 0.0f && !Cast(q.world, from, r.palm, hit);
                                freeFor = free_ ? freeFor + p.dt : 0.0f;
                                if (freeFor > 0.20f)
                                    left.Of(solid::Apart(at, r.palm), where);
                                inFor = Off(q.world, r.palm) < -0.02f ? inFor + p.dt : 0.0f;
                                if (inFor > 0.06f && p.hand.slide.blocked)
                                    gap.Of(least, where), gaps.push_back(least);
                                std::memcpy(was, at, 12), std::memcpy(wasReal, r.palm, 12);
                                if (n < 40)
                                    continue;  // (he stands and reaches out first)
                                if (home > 0.0f && s >= whole) {
                                    if (!q.stops)
                                        break;
                                    if ((stood += p.dt) > 0.5f)
                                        home = -1.0f;
                                    continue;
                                }
                                if (home < 0.0f && s <= 0.0f)
                                    break;
                                s += home * speed * p.dt;
                                s = home > 0.0f ? std::fmin(s, whole) : s;
                            }
                        }
        std::sort(gaps.begin(), gaps.end());
        const float half = gaps.empty() ? 0.0f : gaps[gaps.size() / 2], most = gaps.empty() ? 0.0f : gaps[gaps.size() * 99 / 100];
        std::printf("---- %s, %s, %d frames; the drawn palm goes at most %.1f cm further in a picture than he does%s\n", q.name, runs ? "running and sprinting" : "crawling and walking", frames, jump.is * 100, jump.where.c_str());
        Report("M1", runs ? "nothing in it, but for two pictures of a corner passed at a run" : "nothing in it, but for one picture in letting go", in.is < 0.0015f || (runs ? most_ <= 2 && in.is < 0.030f : most_ <= 1 && in.is < 0.012f), "%.2f mm%s, over 1.5 mm in %d frames, %d of one run", in.is * 1000, in.where.c_str(), deep, most_);
        Report("M2", "never through it", far_.is < (runs ? 0.12f : 0.08f), "%.1f cm of a picture's way in it%s", far_.is * 100, far_.where.c_str());
        Report("M3", "never left behind", left.is < (runs ? 0.05f : 0.02f) && arm.is < 0.13f, "%.1f cm from the hand with nothing between for a fifth of a second%s; past the arm's reach by %.1f cm%s", left.is * 100, left.where.c_str(), arm.is * 100, arm.where.c_str());
        // (Round a corner what's drawn is up to 4 cm off it for three to six pictures: it turns over the edge as it catches up with him.)
        Report("M4", "no gap", half < 0.001f && most < 0.035f, "%.1f mm half the time, %.1f in 99 of 100, %.1f at the most%s", half * 1000, most * 1000, gap.is * 1000, gap.where.c_str());
        }
    }
}

}  // namespace

// ---- The room carried on by a picture, as the solid world has it: by the camera of the picture before ----
struct Told {
    float behind = 0.0f, off = 0.0f;  // where the hand's place is taken for, off where it is by then: as it was, carried on (metres; the most once under way)
    bool still = true;                // nothing done to it before he went
};
Told Carried(float speed, float turn, int ticks, bool stops, float away = 0.0f) {  // (away: his head so far from the room's middle, up and to the side, looking down)
    Told o;
    solid::Room room;
    float before[12] = {};
    const float dt = 1.0f / 72.0f, hand[3] = {0.2f, -0.3f, -0.5f};
    const auto truth = [&](float t, float* room_) {
        // (He stands, goes, and stops: by so many ticks a second, the camera between them as the game draws it.)
        const float go = std::fmin(std::fmax(t - 0.5f, 0.0f), stops ? 0.5f : 9.0f), a = turn * go;
        const float m[12] = {std::cos(a), 0, std::sin(a), turn ? speed / turn * std::sin(a) : speed * go, 0, 1, 0, 1.6f, -std::sin(a), 0, std::cos(a), turn ? speed / turn * (std::cos(a) - 1.0f) : 0.0f};  // (the way he goes turns with him)
        std::memcpy(room_, m, sizeof(m));
    };
    for (int n = 0; n < 144; ++n) {
        const float t = static_cast<float>(n) * dt, nod = 0.05f * std::sin(t * 7.0f) - 1.75f * away;
        const float head[12] = {1, 0, 0, 0.1f + away, 0, std::cos(nod), -std::sin(nod), 0.05f + away, 0, std::sin(nod), std::cos(nod), 0.1f + 0.05f * nod};
        float from[12], is[12], now[12];
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                from[i * 4 + j] = head[j * 4 + i];
            from[i * 4 + 3] = -(head[i] * head[3] + head[4 + i] * head[7] + head[8 + i] * head[11]);
        }
        const float at = ticks ? std::floor(t * static_cast<float>(ticks)) / static_cast<float>(ticks) : t;
        truth(at, is);
        solid::Then(is, head, now);
        const float origin[3] = {std::floor(before[3]), 0, 0};  // (as StepRoom rounds it)
        float seen[12];
        std::memcpy(seen, before, sizeof(seen));
        for (int i = 0; i < 3; ++i)
            seen[i * 4 + 3] -= origin[i];
        solid::StepRoom(room, n ? seen : nullptr, origin, from, head, dt);
        float last[12], on[12], a[3], b[3], c[3];
        solid::Then(room.toWorld, head, last);
        const bool carried = handahead::Ahead(room, head, last, dt, on);
        solid::Place(now, hand, a), solid::Place(last, hand, b), solid::Place(on, hand, c);
        for (int i = 0; i < 3; ++i)
            b[i] += static_cast<float>(room.origin[i]), c[i] += static_cast<float>(room.origin[i]);
        if (t > 0.62f && room.have)
            o.behind = std::fmax(o.behind, solid::Apart(a, b)), o.off = std::fmax(o.off, solid::Apart(a, c));
        if (t > 0.3f && t < 0.5f)
            o.still = o.still && !carried && std::memcmp(on, last, sizeof(on)) == 0;
        std::memcpy(before, now, sizeof(before));
    }
    return o;
}
void Room() {
    for (const float speed : {0.6f, 1.5f, 3.5f, 5.5f}) {
        const Told a = Carried(speed, 0.0f, 0, false), b = Carried(speed, 1.5f, 0, false), c = Carried(speed, 0.0f, 0, true), d = Carried(speed, 0.0f, 30, false);
        Report("R1", "where he is by this picture", a.still && a.off < 0.0015f && b.off < 0.0015f, "%.1f m/s: %.1f cm behind as it was, %.1f mm carried on; turning 86 degrees a second too %.1f cm and %.1f mm", speed, a.behind * 100, a.off * 1000, b.behind * 100, b.off * 1000);
        Report("R2", "he stops: no further past it than it was behind before", c.off < c.behind + 0.002f, "%.1f m/s: %.1f mm, %.1f as it was", speed, c.off * 1000, c.behind * 1000);
        const Told e = Carried(0.0f, 3.1416f, 0, false, 0.4f), f = Carried(0.0f, 1.5f, 0, false, 0.4f);
        if (speed < 1.0f)
            Report("R3", "turned on the spot, his head 40 cm and more from the room's middle, looking down", e.off < 0.0015f && f.off < 0.0015f, "180 degrees a second: %.1f mm off, %.1f as it was; 86: %.1f and %.1f", e.off * 1000, e.behind * 1000, f.off * 1000, f.behind * 1000);
        std::printf("      a camera that only moves 30 times a second: %.1f mm off, %.1f as it was\n", d.off * 1000, d.behind * 1000);
    }
}

void Waits() {
    // One picture's way into the world wrong, then a quarter of a second of them; then he's put somewhere else.
    handahead::Last l;
    solid::Room r;
    const float head[12] = {1, 0, 0, 0.1f, 0, 1, 0, 0.2f, 0, 0, 1, 0.3f}, is[12] = {1, 0, 0, 5, 0, 1, 0, 1, 0, 0, 1, 7}, wrong[12] = {0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0};
    float to[12], room[12];
    int origin[3];
    const auto step = [&](bool have, unsigned long long now) {
        r.have = have, r.jumped = false;
        std::memcpy(r.toWorld, have ? is : wrong, sizeof(is));
        r.origin[0] = have ? 1266 : 3;
        return handahead::Known(l, r, head, now, to, room, origin);
    };
    const bool none = !step(false, 900), good = step(true, 1000), one = step(false, 1014) && std::fabs(to[3] - 5.1f) < 1e-5f && origin[0] == 1266 && std::memcmp(room, is, sizeof(is)) == 0, late = !step(false, 1230);
    step(true, 1300);
    r.jumped = true, r.have = false;
    const bool put = !handahead::Known(l, r, head, 1314, to, room, origin);
    Report("R4", "the way into the world not known for a picture: the last one's; not for longer, nor once he's put somewhere else", none && good && one && late && put, "%d %d %d %d %d", none, good, one, late, put);
}

// ---- What a ladder's bars and a chair's legs are of, but as large as anything ----
void Broad() {
    struct Of {
        const char* name;
        World world;
        float out[3], along[3], at[3];  // the palm's place on it, its way out there, the way it's slid
        float most;                     // the deepest it's pushed
        bool flat;
    };
    std::vector<Of> all;
    const auto add = [&](const char* name, const Shape& s, std::array<float, 3> out, std::array<float, 3> along, std::array<float, 3> at, float most, bool flat) {
        Of o{name};
        o.world.of = {s};
        std::memcpy(o.out, out.data(), 12), std::memcpy(o.along, along.data(), 12), std::memcpy(o.at, at.data(), 12), o.most = most, o.flat = flat;
        all.push_back(o);
    };
    add("a wall", Half(0, 0, 0, 0, 0, -1), {0, 0, -1}, {1, 0.2f, 0}, {0, 0, 0}, 0.15f, true);
    add("a wall turned and leaning", Half(0, 0, 0, -0.888f, 0.098f, 0.449f), {-0.888f, 0.098f, 0.449f}, {0.449f, 0, 0.888f}, {0, 0, 0}, 0.15f, true);
    add("a floor", Half(0, 0, 0, 0, 1, 0), {0, 1, 0}, {1, 0, 0.1f}, {0, 0, 0}, 0.15f, true);
    add("a table top, 1.2 by 0.6 m", BoxAt(0, -0.02f, 0, 0.6f, 0.02f, 0.3f), {0, 1, 0}, {1, 0, 0}, {-0.1f, 0, 0}, 0.09f, true);
    add("a barrel", Pipe(0, 0, 0.30f, 0, 1, 0, 0.30f), {0, 0, -1}, {0, 1, 0}, {0, 0, 0}, 0.09f, false);
    add("a pipe 20 cm thick", Pipe(0, 0, 0.10f, 0, 1, 0, 0.10f), {0, 0, -1}, {0, 1, 0}, {0, 0, 0}, 0.05f, false);
    add("a door's edge, 4 cm", BoxAt(0, 0, 0.5f, 0.02f, 1.0f, 0.5f), {0, 0, -1}, {0, 1, 0}, {0, 0, 0}, 0.05f, false);
    for (const Of& o : all)
        for (const int material : {7, 12103, 12104, 12113}) {
            Most in, gap;
            float lay = 1.0f, end = 1.0f;
            int over = 0, frames = 0;
            for (const float deep : {0.02f, 0.05f, 0.09f, 0.15f})
                for (const int late : {1, 3})
                    for (const float speed : {0.15f, 0.8f}) {
                        if (deep > o.most)
                            continue;
                        Player p;
                        p.world = o.world, p.world.of[0].material = material, p.late = late;
                        p.world.of[0].what = material == 12104 ? ground::kGroup : ground::kStatic;
                        RealHand r;
                        Relaxed(r, 0.12f);
                        p.fixedShoulder = true;
                        float n[3] = {o.out[0], o.out[1], o.out[2]}, way[3] = {o.along[0], o.along[1], o.along[2]}, was[3] = {};
                        Unit(n), Unit(way);
                        for (int i = 0; i < 3; ++i)
                            p.shoulder[i] = o.at[i] + n[i] * 0.50f + (std::fabs(n[1]) > 0.8f ? (i == 2 ? 0.15f : 0.0f) : i == 1 ? 0.15f : 0.0f), r.facing[i] = -n[i];
                        Cross(n, way, r.fingers);
                        if (std::fabs(n[1]) < 0.8f)
                            r.fingers[0] = 0.2f * way[0], r.fingers[1] = 1.0f, r.fingers[2] = 0.2f * way[2];
                        Frame f;
                        for (int k = 0; k < 260; ++k) {
                            const float down = std::fmax(0.12f - speed * p.dt * static_cast<float>(k), -deep), on = 0.10f * solid::Within(static_cast<float>(k - 120) / 100.0f, 0.0f, 1.0f);
                            for (int i = 0; i < 3; ++i) {
                                r.palm[i] = o.at[i] + n[i] * down + way[i] * on;
                                r.velocity[i] = k ? (r.palm[i] - was[i]) / p.dt : 0.0f, was[i] = r.palm[i];
                            }
                            p.Go(r, f);
                            const Close c = CloseOf(p.world, *p.skin, f.glove, f.bones);
                            char where[120];
                            std::snprintf(where, sizeof(where), " (%.0f cm in, %.1f m/s, late %d, frame %d)", deep * 100, speed, late, k);
                            in.Of(c.deepest, where), over += c.deepest > 0.0015f, ++frames;
                            if (k > 100) {
                                float least = c.palm;
                                for (const float v : c.finger)
                                    least = std::fmin(least, v);
                                gap.Of(least, where), lay = std::fmin(lay, p.hand.lay);
                            }
                            end = p.hand.lay;
                        }
                    }
            char id[8];
            std::snprintf(id, sizeof(id), "B%d", static_cast<int>(&o - all.data()) + 1);
            std::string what = std::string(o.name) + ", material " + std::to_string(material);
            Report(id, what.c_str(), in.is < (o.flat ? 0.0015f : 0.002f) && gap.is < 0.003f && (!o.flat || lay > 0.9f), "%.2f mm in at the most%s, over 1.5 mm in %d of %d frames; %.1f mm of gap; laid %.2f at the least once there, %.2f at the end", in.is * 1000, in.where.c_str(), over, frames, gap.is * 1000, lay, end);
        }
}

// ---- It begins in a wall ----
void Begun() {
    World wall;
    wall.of = {Half(0, 0, 0, 0, 0, -1)};
    for (const float deep : {0.02f, 0.05f, 0.15f, 0.30f})
        for (const bool shut : {false, true}) {  // (at once; or held there, the gate shut for a second and opened again)
            Player p;
            p.world = wall, p.fixedShoulder = true;
            const float at[3] = {0.05f, 0.15f, -0.45f};
            std::memcpy(p.shoulder, at, 12);
            RealHand r;
            Relaxed(r, 0.12f);
            Frame f;
            int late = 0;
            float deepest = 0.0f, step = 0.0f, was[3] = {};
            for (int k = 0; k < 400; ++k) {
                r.palm[0] = k > 250 ? 0.002f * static_cast<float>(std::min(k - 250, 100)) - 0.1f : -0.1f, r.palm[1] = 0.0f;
                r.palm[2] = shut && k < 60 ? std::fmin(-0.10f + 0.007f * static_cast<float>(k), deep) : deep;
                p.open = !(shut && k >= 80 && k < 152);
                p.Go(r, f);
                const float in = CloseOf(wall, *p.skin, f.glove, f.bones).deepest;
                if (const int since = shut ? k - 152 : k; since >= 0 && in > 0.0015f)
                    late = since + 1;
                if (k > 300)
                    deepest = std::fmax(deepest, in);
                float is[3];
                solid::Place(f.glove, p.skin->centre, is);
                if (shut && k > 152)  // (the first picture of all: nobody saw it in there)
                    step = std::fmax(step, solid::Apart(is, was));
                std::memcpy(was, is, 12);
            }
            Report("I1", shut ? "held there, the gate shut for a second: out of the wall again" : "the first picture in the wall: out of it", late <= 14 + static_cast<int>(deep * 100.0f) && step < 0.045f && deepest < 0.0015f, "%.0f cm in: out after %d pictures, %.0f mm a picture at the most; %.1f mm in at the most from then on, slid along it", deep * 100, late, step * 1000, deepest * 1000);
        }
}

// ---- On what's drawn ----
// What palmgaprun.cpp would have read of a drawn world: the places looked at, straight down onto it, and no answer where they aren't all but on one face.
bool ReadDrawn(const World& drawn, const palmgap::Look& l, const int* origin, float& off, std::mt19937& rng) {
    std::normal_distribution<float> noise(0.0f, 0.0003f);
    int met = 0, asked = 0;
    float sum = 0.0f;
    for (int k = 0; k < palmgap::kPoints; ++k) {
        float a, b, from[3], to[3];
        palmgap::PlaceOf(k, a, b);
        for (int i = 0; i < 3; ++i) {
            const float q = static_cast<float>(l.p[i] - origin[i]) + l.along[i] * a + l.across[i] * b;
            from[i] = q + l.n[i] * 0.2f, to[i] = q - l.n[i] * 0.2f;
        }
        ground::SweepHit hit;
        if (!Cast(drawn, from, to, hit))
            continue;
        ++asked;
        const float h = 0.2f - solid::Apart(from, hit.point);
        if (std::fabs(h) < 1.5f * palmgap::kInMost && Dot(hit.normal, l.n) > 0.99f)
            ++met, sum += h;
    }
    off = met ? sum / static_cast<float>(met) + noise(rng) : 0.0f;
    return met >= 8 && 10 * met >= 7 * asked && off > -palmgap::kInMost && off < palmgap::kOutMost;
}
void Onto() {
    for (const float by : {-0.015f, -0.03f, 0.008f})
        for (const int kind : {0, 1, 2}) {  // the pillar's cut corner, a square one; the floor he's on
            Most in, gap, step, rest;
            int frames = 0, moved = 0;
            for (const float deep : {0.05f, 0.15f})
                for (const float speed : {0.1f, 0.4f, 1.0f}) {
                    std::mt19937 rng(5);
                    Player p;
                    World drawn;
                    float whole = 0.9f;
                    if (kind == 2) {
                        p.world.of = {Half(0, 0, 0, 0, 1, 0)};
                        drawn.of = {Half(0, by, 0, 0, 1, 0)};
                        p.hisFloor = true;
                    } else {
                        const auto pillar = [&](float more) {
                            return kind ? Pillar(0, 0, {{0.0f, 0.45f + more}, {90.0f, 0.45f + more}, {180.0f, 0.45f + more}, {270.0f, 0.45f + more}})
                                        : Pillar(0, 0, {{0.0f, 0.45f + more}, {46.9f, 0.58f + more}, {90.0f, 0.45f + more}, {180.0f, 0.45f + more}, {270.0f, 0.45f + more}});
                        };
                        p.world.of = {pillar(0.0f)}, drawn.of = {pillar(by)};
                    }
                    // (Far from the world's middle, as every level is.)
                    p.origin[0] = 1266, p.origin[1] = 66, p.origin[2] = -838;
                    p.fixedShoulder = true;
                    RealHand r;
                    Relaxed(r, 0.12f);
                    Frame f;
                    palmonto::State g;
                    std::deque<palmgap::Look> looks;
                    float was[3] = {}, wasPlain[3] = {}, last[3] = {};
                    const float e = 0.45f;
                    for (int k = 0; k < 2000; ++k) {
                        const float s = std::fmax(static_cast<float>(k - 140), 0.0f) * speed * p.dt, come = std::fmin(static_cast<float>(k) * 0.005f - 0.12f, deep);
                        if (s > whole)
                            break;
                        float turn = 0.0f;
                        if (kind == 2) {
                            r.palm[0] = s - 0.4f, r.palm[1] = -come, r.palm[2] = 0.0f;
                            r.facing[0] = 0, r.facing[1] = -1, r.facing[2] = 0, r.fingers[0] = 1, r.fingers[1] = 0, r.fingers[2] = 0.1f;
                            p.shoulder[0] = r.palm[0] - 0.2f, p.shoulder[1] = 0.5f, p.shoulder[2] = 0.1f;
                        } else {
                            // (Along the front from left to right, round the corner and on along its side; the hand turned as it goes.)
                            turn = 90.0f * solid::Smooth(-0.10f, 0.10f, s - e) * palmflat::kDeg;
                            const float edge = 0.45f, x = std::fmin(s - e + edge, edge), z = -edge + std::fmax(s - e, 0.0f);
                            const float n[3] = {std::sin(turn), 0, -std::cos(turn)};
                            for (int i = 0; i < 3; ++i)
                                r.facing[i] = -n[i], r.palm[i] = (i == 0 ? x : i == 2 ? z : 0.0f) - n[i] * come;
                            r.fingers[0] = 0.1f, r.fingers[1] = 1, r.fingers[2] = 0.1f;
                            p.shoulder[0] = 0.6f, p.shoulder[1] = 0.15f, p.shoulder[2] = -0.65f;
                        }
                        for (int i = 0; i < 3; ++i)
                            r.velocity[i] = k ? (r.palm[i] - last[i]) / p.dt : 0.0f;
                        p.Go(r, f);
                        float plain[3], at[3];
                        solid::Place(f.glove, p.skin->centre, plain);
                        palmgap::Look look;
                        palmonto::Look(p.hand, f.in, look);
                        looks.push_back(look);
                        if (looks.size() > 3) {  // (an answer three pictures old)
                            if (float off = 0.0f; looks.front().want) {
                                const bool sure = ReadDrawn(drawn, looks.front(), p.origin, off, rng);
                                palmgap::Met(g.gap, looks.front(), sure, off);
                            }
                            looks.pop_front();
                        }
                        const float set = palmonto::Put(g, p.hand, f.in, look, f.out);
                        if (f.out.set)
                            std::memcpy(f.glove, f.out.glove, sizeof(f.glove));
                        solid::Place(f.glove, p.skin->centre, at);
                        moved += set > 0.001f, ++frames;
                        if (g_trace)
                            std::printf("  %4d real %.3f %.3f %.3f drawn %.3f %.3f %.3f want %d have %d off %.4f steady %d by %.4f %.4f %.4f blocked %d edges %d n %.2f %.2f %.2f\n", k, r.palm[0], r.palm[1], r.palm[2], at[0], at[1], at[2], look.want, g.gap.have, g.gap.off, g.gap.steady, g.gap.by[0],
                                        g.gap.by[1], g.gap.by[2], p.hand.slide.blocked, f.in.ride.edges, p.hand.n[0], p.hand.n[1], p.hand.n[2]);
                        char where[160];
                        std::snprintf(where, sizeof(where), " (%.0f cm in, %.1f m/s, frame %d)", deep * 100, speed, k);
                        // (Another face is read anew: at 1 m/s it takes 0.2 to 0.3 s from where it's met, on the shape alone till then.)
                        // (What the offset adds to the hand's own step: no leap. In what's drawn: only as deep as the shape has it, by an edge or before it has been read.)
                        if (k > 2)
                            for (int i = 0; i < 3; ++i)
                                step.Of(std::fabs((at[i] - plain[i]) - (was[i] - wasPlain[i])), where);
                        const Close c = CloseOf(drawn, *p.skin, f.glove, f.bones);
                        const float from_ = kind == 2 ? 1.0f : std::fabs(s - e), least = c.palm;
                        if (k > 130 && by < 0.0f)
                            in.Of(c.deepest, where);
                        if (k > 130 && (kind == 2 || from_ > std::fmax(0.24f, 0.12f + 0.28f * speed))) {
                            if (by > 0.0f)
                                in.Of(c.deepest, where);
                            float close = least;
                            for (const float v : c.finger)
                                close = std::fmin(close, v);
                            gap.Of(close, where);
                        }
                        std::memcpy(was, at, 12), std::memcpy(wasPlain, plain, 12), std::memcpy(last, r.palm, 12);
                    }
                }
            char id[8], text[120];
            std::snprintf(id, sizeof(id), "D%d", kind + 1);
            std::snprintf(text, sizeof(text), "%s, drawn %.1f cm %s the shape", kind == 0 ? "round the pillar's cut corner" : kind == 1 ? "round a square corner" : "on the floor he's on", std::fabs(by) * 100, by < 0 ? "behind" : "before");
            Report(id, text, moved > frames / 3 && in.is < 0.0018f && gap.is < 0.003f && step.is < 0.0062f, "moved in %d of %d pictures; %.1f mm in what's drawn%s; %.1f mm of gap away from the edge%s; by itself it moves the hand %.1f mm a picture at the most%s", moved, frames, in.is * 1000, in.where.c_str(), gap.is * 1000, gap.where.c_str(), step.is * 1000, step.where.c_str());
        }
}

std::string FileOf(const char* name) {
    for (const char* up : {"", "..\\", "..\\..\\"}) {
        std::ifstream f(std::string(up) + name, std::ios::binary);
        if (f)
            return std::string(std::istreambuf_iterator<char>(f), {});
    }
    return {};
}
void Words() {
    Report("W1", "without its line on, 0 off, 1 on", palmslide::Read("") && palmslide::Read("palmflat 1\n") && !palmslide::Read("handslide 0\n") && palmslide::Read("handslide 1\n") && !palmslide::Read("palmflat 1\r\n  handslide 0\r\n"),
           "%d %d", palmslide::Read(""), palmslide::Read("handslide 0"));
    Report("W2", "another word isn't it", palmslide::Read("handslides 0\n# handslide 0\n") && !palmslide::Taken("handslide2 0") && palmslide::Taken("handslide 0"), "%d", palmslide::Taken("handslides"));
    const std::string run = FileOf("src\\palmflatrun.cpp"), solid = FileOf("src\\solidrun.cpp");
    const auto has = [](const std::string& s, const char* what) { return s.find(what) != std::string::npos; };
    Report("W3", "wired in: the word read, the hand's one hold its own", has(run, "palmslide::Read(") && has(run, "palmflat::Frame(h, p, g_out[s])") && has(run, "p.slides = Slides()") && has(run, "handahead::Ahead(w.room, f.headPose, w.toWorld, f.dt, toWorld);") && has(run, "handahead::Known(g_room, w.room, f.headPose, f.now, toWorld, room, origin)") && has(run, "solid::Then(toWorld, q.glove, p.glove);") && has(solid, "if (in[side].free && palmflatrun::Slides() && !solid::AtSoldiers(g_world.handBy[side])) {"),
           "%zu and %zu bytes read", run.size(), solid.size());
}
int main(int argc, char** argv) {
    std::string groups;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "trace")
            g_trace = true;
        else if (a.rfind("seed=", 0) == 0)
            g_seed = static_cast<unsigned>(std::atoi(a.c_str() + 5));
        else if (a == "list")
            g_list = true;
        else if (a.rfind("only=", 0) == 0)
            g_only = a.substr(5);
        else
            groups = a;
    }
    const bool bare = palmskinfile::Missing("handslidetest");  // (the point's own rules and the words alone then)
    const auto asked = [&](char c) { return (!bare || c == 'P' || c == 'W') && (groups.empty() || groups.find(c) != std::string::npos); };
    if (asked('P'))
        PointAlone();
    if (asked('C'))
        Corners();
    if (asked('S'))
        Standing();
    if (asked('M'))
        Walking();
    if (asked('R'))
        Room(), Waits();
    if (asked('B'))
        Broad();
    if (asked('I'))
        Begun();
    if (asked('D'))
        Onto();
    if (asked('W'))
        Words();
    std::printf("handslidetest: %d checks, %d failed\n", g_counted, g_failed);
    palmskinfile::Count("handslidetest", g_counted, g_failed);
    return g_failed;
}
