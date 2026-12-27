// Thunder Run's tank (src/tankseat.h, header only, as src/tankrun.cpp and src/input.cpp run it), without the game:
//   k  the seat told: the player's mesh (both levels') at entry 0 while he controls it; every other mesh, entry and read none; a read missed held
//   q  the quiet list, every line of it
//   w  weapon.txt's words: the defaults, each word, what isn't a number, two words that are parts of others' lines
//   d  the left stick: the gas, the brake or reverse, the steering, the keys; still at rest till it has been let go once
//   t  the right stick: the game's own curve turned round (a rate wanted, the pad's stick for it), its ease, still the frame it's let go; the most degrees a
//      second kept in a simulated turret 0.8 to 2 times as fast as the measured one, a frame or three late; its speeding up and its stop teach nothing
//   g  the turret never dies: a stop, the tank tipped, a hit, a pause, a scene, another seat, a long frame, rubbish read: full speed again at once
//   b  the buttons: each once or held as it should be, nothing held as the seat began
//   p  the picture: the level frame, its hand, the head's own turn on it, where its way is read from, the evening
//   m  the sight's own mesh by its draws; its glass in the same direction in both eyes; its bars and scan lines out of the tone map's constants, no other's
//   s  the sources: the gates in input.cpp, camera.cpp, mountseat.cpp, effects.cpp, skin.cpp and xr_runtime.cpp
// Usage: tankseattest. The exit code is the number of failed checks.

#include <windows.h>
#undef near
#undef far

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include "../src/tankseat.h"

namespace {

using namespace tankseat;

int g_failed = 0, g_counted = 0;
void Report(const char* id, const char* what, bool pass, const char* format = "", ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
constexpr float kNan = std::numeric_limits<float>::quiet_NaN();
constexpr double kFrame = 1.0 / 72.0;

mountgun::SeatRead ReadOf(const char* name, int entry, bool controls, bool known = true, bool vehicle = true) {
    mountgun::SeatRead r;
    r.known = known, r.vehicle = vehicle, r.entry = entry, r.name = name, r.controls = controls;
    return r;
}
constexpr char kPlayer[] = "vehicles/m1a2/m1abrams_sp007_Mesh";

void Seats() {
    Report("k1", "the player's tank at entry 0 while he controls it, whatever its letters' case",
           Tell(ReadOf(kPlayer, 0, true), true) == Kind::kDriver && Tell(ReadOf("Vehicles/M1A2/M1Abrams_SP007_mesh", 0, true), true) == Kind::kDriver);
    int wrong = 0;
    for (const char* name : {"vehicles/m1a2/m1abrams_ai_sp007_Mesh", "vehicles/m1a2/m1abrams_Mesh", "vehicles/m1a2/m1a2_screen_sp_tank_Mesh",
                             "vehicles/f18_sp03/f16_sp_ride_Mesh", "vehicles/humvee/humvee_Mesh", "", static_cast<const char*>(nullptr)})
        wrong += Tell(ReadOf(name, 0, true), true) != Kind::kNone;
    for (int entry : {-1, 1, 2, 3})
        wrong += Tell(ReadOf(kPlayer, entry, true), true) != Kind::kNone;
    wrong += Tell(ReadOf(kPlayer, 0, false), true) != Kind::kNone;
    wrong += Tell(ReadOf(kPlayer, 0, true, false), true) != Kind::kNone;
    wrong += Tell(ReadOf(kPlayer, 0, true, true, false), true) != Kind::kNone;
    wrong += Tell(ReadOf(kPlayer, 0, true), false) != Kind::kNone;
    Report("k2", "none: the others' tanks, the multiplayer one, the jet, the Humvee, no name, another entry, his own soldier kept, not read, tankseat 0", wrong == 0,
           "%d wrong", wrong);
    Hold h;
    const bool begins = HoldStep(h, Kind::kDriver, true, 10.0) == Kind::kDriver;
    const bool held = HoldStep(h, Kind::kNone, false, 10.1) == Kind::kDriver && HoldStep(h, Kind::kNone, false, 10.3) == Kind::kDriver;
    const bool gone = HoldStep(h, Kind::kNone, false, 10.36) == Kind::kNone;
    HoldStep(h, Kind::kDriver, true, 11.0);
    const bool left = HoldStep(h, Kind::kNone, true, 11.01) == Kind::kNone;
    Report("k3", "a read missed held a quarter of a second, then none; a read of another seat ends it at once", begins && held && gone && left, "%d %d %d %d", begins,
           held, gone, left);
}

void QuietList() {
    int wrong = 0, noneQuiet = 0;
    for (int w = 0; w < mountgun::kWhatCount; ++w) {
        const bool kept = w == mountgun::kFire || w == mountgun::kUse || w == mountgun::kRecenter || w == mountgun::kQuickTimeGrips || w == mountgun::kSprintKey;
        wrong += Quiet(Kind::kDriver, static_cast<mountgun::What>(w)) == kept;
        noneQuiet += Quiet(Kind::kNone, static_cast<mountgun::What>(w));
    }
    Report("q1", "in the tank all but the fire, the use button, the recenter, the grips' quick-time presses and the boost; off it nothing", wrong == 0 && !noneQuiet,
           "%d wrong, %d quiet off it", wrong, noneQuiet);
}

void WordsRead() {
    const Words d;
    Report("w1", "without a line: on, the box hidden, the glass drawn, 48 degrees a second, up up, no log",
           d.seat && d.box && d.hud == kGlassBoth && d.bright == 2 && !d.bars && !d.invert && !d.log && d.turn == 48.0f && d.view == 0 && d.smooth == 0.0f && d.full == 0.0f && !d.raw.asked);
    Words w;
    int took = 0;
    for (const char* line : {"tankseat 0", "tankbox 0", "tankhud 0", "tankinvert 1", "tanklog", "tankturn 45", "tankview 1", "tanksmooth 0.2", "tankgas 60", "tanksteer 0.24",
                             "tankbars 1", "tankbright 3", "tankfull 120", "tanktest 64 0 0.5 -0.25 0 3"})
        took += ReadWord(line, w);
    Report("w2", "each word", took == 14 && !w.seat && !w.box && w.hud == kGlassHidden && w.bars && w.bright == 3 && w.invert && w.log && w.turn == 45.0f && w.view == 1 && w.smooth == 0.2f && w.gas == 60 &&
                                  w.steer == 0.24f && w.full == 120.0f && w.raw.asked && w.raw.rt == 64 && w.raw.steer == 0.5f && w.raw.turnX == -0.25f &&
                                  w.raw.seconds == 3.0f,
           "%d taken", took);
    Words o;
    const bool others = !ReadWord("steer 1", o) && !ReadWord("jetseat 0", o) && !ReadWord("tankseats 0", o) && !ReadWord("", o) && !ReadWord(nullptr, o) && o.seat;
    ReadWord("tankturn", o);
    const bool bare = o.turn == 48.0f;
    ReadWord("tankturn 9000", o);
    const bool much = o.turn == 360.0f;
    ReadWord("tanktest 64", o);
    Report("w3", "no other's word taken; a word alone its default, too much its most, a test without its numbers none", others && bare && much && !o.raw.asked, "%d %d %d",
           others, bare, much);
}

DriveOut Pushed(float x, float y, const Words& w = Words{}) {
    Drive d;
    DriveStick(d, 0.0f, 0.0f, w);
    return DriveStick(d, x, y, w);
}

void LeftStick() {
    const DriveOut rest = Pushed(0.05f, -0.08f), full = Pushed(0.0f, 1.0f), back = Pushed(0.0f, -1.0f), little = Pushed(0.0f, 0.13f);
    Report("d1", "at rest nothing; forward the right trigger to 255, back the left one; just past the rest the smallest byte",
           !rest.rt && !rest.lt && !rest.steer && full.rt == 255 && !full.lt && back.lt == 255 && !back.rt && little.rt >= 10 && little.rt <= 16 && !little.steer,
           "just past %d", little.rt);
    int falls = 0, both = 0, before = 0;
    for (int i = 0; i <= 100; ++i) {
        const DriveOut o = Pushed(0.0f, i / 100.0f);
        falls += o.rt < before;
        before = o.rt;
    }
    for (int i = 0; i < 360; ++i) {
        const DriveOut o = Pushed(std::cos(i * kDeg), std::sin(i * kDeg));
        both += o.rt && o.lt;
    }
    Report("d2", "more push, never less gas; never both triggers, any way round", !falls && !both, "%d, %d", falls, both);
    const DriveOut right = Pushed(1.0f, 0.0f), left = Pushed(-1.0f, 0.0f), some = Pushed(0.14f, 0.0f), diagonal = Pushed(0.7071f, 0.7071f), nearly = Pushed(0.15f, 0.98f),
                   aside = Pushed(0.98f, -0.15f);
    Report("d3", "sideways the steering, from its dead zone to its whole; a push nearly straight forward doesn't steer, nor one aside creep; on the diagonal both",
           right.steer == 32767 && left.steer == -32767 && !right.rt && !right.lt && some.steer >= 10485 && some.steer < 10900 && !nearly.steer && nearly.rt > 220 &&
               !aside.lt && !aside.rt && aside.steer > 30000 && diagonal.rt > 230 && diagonal.steer > 17000,
           "just past %d; diagonal gas %d steer %d", some.steer, diagonal.rt, diagonal.steer);
    Drive held;
    const DriveOut lurch = DriveStick(held, 0.0f, 1.0f, Words{});
    DriveStick(held, 0.0f, 0.0f, Words{});
    const DriveOut after = DriveStick(held, 0.0f, 1.0f, Words{});
    const DriveOut nan = Pushed(kNan, 1.0f), inf = Pushed(0.0f, std::numeric_limits<float>::infinity());
    Report("d4", "a stick held as the seat began waits to be let go once; not a number is rest", !lurch.rt && !lurch.w && after.rt == 255 && !nan.rt && !inf.rt && !nan.steer);
    const DriveOut keys = Pushed(-0.6f, 0.6f), under = Pushed(0.4f, -0.4f);
    Report("d5", "the keys at half", keys.w && keys.a && !keys.s && !keys.d && !under.w && !under.s && !under.a && !under.d);
    Words w;
    w.gas = 90, w.steer = 0.1f;
    Report("d6", "tankgas and tanksteer move where they begin", Pushed(0.0f, 0.13f, w).rt >= 90 && Pushed(0.13f, 0.0f, w).steer < 4000);
}

// The game's turret as measured: its rate by the pad's stick.
float RateOf(float pad) {
    constexpr int n = static_cast<int>(std::size(kTurretPad));
    if (!(pad > kTurretPad[0].pad))
        return 0.0f;
    for (int i = 1; i < n; ++i)
        if (pad <= kTurretPad[i].pad) {
            const PadRate &a = kTurretPad[i - 1], &b = kTurretPad[i];
            return a.rate + (b.rate - a.rate) * (pad - a.pad) / (b.pad - a.pad);
        }
    return kTurretFull;
}
// A turret as another player may have it: that, faster or slower, its angle seen late.
struct Sim {
    float full = kTurretFull, slow = 0.0f;  // (slow: the seconds it takes to speed up)
    int late = 2;
    float yaw = 0.0f, stop = 1e9f, rate = 0.0f, spin = 0.0f;
    std::vector<float> seen{0.0f};
    void Step(short rx) {
        const float v = std::fabs(rx / 32767.0f);
        const float to = full / kTurretFull * RateOf(v) * (rx < 0 ? -1.0f : 1.0f);
        spin += slow > 0.0f ? (to - spin) * (1.0f - std::exp(-static_cast<float>(kFrame) / slow)) : to - spin;
        rate = spin;
        const float was = yaw;
        yaw = std::clamp(yaw + rate * static_cast<float>(kFrame), -stop, stop);
        rate = (yaw - was) / static_cast<float>(kFrame);
        seen.push_back(yaw);
    }
    float Seen() const { return seen[seen.size() > static_cast<size_t>(late) ? seen.size() - 1 - late : 0]; }
};
struct Run {
    Turret t;
    Rates r;
    double at = 0.0;
    TurretOut Step(Sim& s, float x, float y, const Words& w) {
        at += kFrame;
        RatesStep(r, std::remainder(s.Seen(), 360.0f), 0.0f, at);
        const TurretOut o = TurretStick(t, x, y, static_cast<float>(kFrame), w, r.yawRate, r.pitchRate, r.known, r.at);
        s.Step(o.rx);
        return o;
    }
};

void RightStick() {
    const Words w;
    {
        Sim s;
        Run r;
        const TurretOut held = r.Step(s, 1.0f, 0.0f, w);
        const TurretOut rest = r.Step(s, 0.0f, 0.0f, w);
        TurretOut o;
        for (int i = 0; i < 40; ++i)
            o = r.Step(s, 0.14f, 0.0f, w);
        const float first = RateOf(o.rx / 32767.0f);
        const TurretOut gone = r.Step(s, 0.05f, 0.0f, w);
        Report("t1", "held as the seat began nothing; at rest nothing; a little push a small part of a degree a second; let go, still the same frame",
               !held.rx && !rest.rx && first > 0.05f && first < 0.5f && !gone.rx && !gone.ry, "a little push %.3f deg/s at %d", first, o.rx);
    }
    {
        float worst = 0.0f;
        const auto rate = [&](float x, float y) {
            Turret t;
            TurretStick(t, 0, 0, 0.0139f, w, 0, 0, false);
            TurretOut o;
            for (int i = 0; i < 100; ++i)
                o = TurretStick(t, x, y, static_cast<float>(kFrame), w, 0, 0, false);
            return RateOf(std::sqrt(static_cast<float>(o.rx) * o.rx + static_cast<float>(o.ry) * o.ry) / 32767.0f);
        };
        for (int i = 13; i <= 100; ++i)
            for (float way : {0.0f, 45.0f, 90.0f}) {
                const float v = i / 100.0f, want = 48.0f * std::pow((v - kRest) / (1.0f - kRest), 1.5f);
                worst = std::max(worst, std::fabs(rate(v * std::cos(way * kDeg), v * std::sin(way * kDeg)) - want));
            }
        Report("t0", "the game's curve turned round: the turret turns 48 a second times the push to the power of 1.5, whichever way it's pushed", worst < 0.05f,
               "%.3f deg/s off at most; a quarter push %.2f, half %.2f, the most %.2f", worst, rate(0.34f, 0), rate(0.56f, 0), rate(1.0f, 0));
    }
    {
        Turret t;
        TurretStick(t, 0, 0, 0.0139f, w, 0, 0, false);
        float at = 0.0f, reached = -1.0f, steps = 0;
        float before = 0.0f;
        for (int i = 0; i < 40; ++i) {
            const TurretOut o = TurretStick(t, 1.0f, 0.0f, static_cast<float>(kFrame), w, 0, 0, false);
            at += static_cast<float>(kFrame);
            const float v = RateOf(o.rx / 32767.0f) / 48.0f;
            steps = std::max(steps, v - before);
            before = v;
            if (reached < 0.0f && v >= 0.9f)
                reached = at;
        }
        Report("t2", "eased in: nine tenths within 0.21 s, no jump", reached > 0.1f && reached <= 0.21f && steps < 0.2f, "%.3f s, the largest step %.2f", reached, steps);
    }
    {
        const auto settled = [](float x, float y, const Words& words) {
            Turret t;
            TurretStick(t, 0, 0, 0.0139f, words, 0, 0, false);
            TurretOut o;
            for (int i = 0; i < 100; ++i)
                o = TurretStick(t, x, y, static_cast<float>(kFrame), words, 0, 0, false);
            return o;
        };
        Words inverted;
        inverted.invert = true;
        const TurretOut up = settled(0.0f, 1.0f, w), down = settled(0.0f, 1.0f, inverted), half = settled(0.56f, 0.0f, w), cross = settled(0.6f, 0.6f, w);
        const TurretOut nan = settled(kNan, 1.0f, w), sides = settled(0.6f, 0.0f, inverted);
        Report("t3", "forward is up, tankinvert down and only that; half a push about a third of the most; both ways at once alike; not a number nothing",
               up.ry > 32500 && !up.rx && down.ry == -up.ry && std::fabs(RateOf(half.rx / 32767.0f) / 48.0f - 0.354f) < 0.01f && cross.rx == cross.ry && !nan.rx &&
                   !nan.ry && sides.rx > 0,
               "half %d, diagonal %d %d", half.rx, cross.rx, cross.ry);
    }
    int wrong = 0;
    float most = 0.0f, longest = 0.0f, least = 1e9f;
    for (float full : {0.8f * kTurretFull, kTurretFull, 1.5f * kTurretFull, 2.0f * kTurretFull})
        for (int late : {1, 3})
            for (float turn : {20.0f, 30.0f, 48.0f}) {
                Sim s;
                s.full = full, s.late = late;
                Run r;
                Words words;
                words.turn = turn;
                r.Step(s, 0, 0, words);
                // (the first push finds the rate; then others, both ways)
                float over = 0.0f, last = 0.0f;
                for (int push = 0; push < 4; ++push) {
                    const float way = push & 1 ? -1.0f : 1.0f;
                    for (int i = 0; i < 144; ++i) {
                        r.Step(s, way, 0.0f, words);
                        if (push == 0 && std::fabs(s.rate) > 1.15f * turn)
                            over = (i + 1) * static_cast<float>(kFrame);
                        if (push > 0)
                            most = std::max(most, std::fabs(s.rate) / turn);
                    }
                    last = std::fabs(s.rate);
                    for (int i = 0; i < 10; ++i)
                        r.Step(s, 0, 0, words);
                }
                longest = std::max(longest, over);
                const float should = std::min(turn, full / kTurretFull * turn);
                least = std::min(least, last / should);
                wrong += last > 1.16f * turn || last < 0.85f * should;
            }
    Report("t4", "the most a second kept whatever the turret's own rate (39, 48, 72, 97) and its lateness; found in the first push", wrong == 0 && most < 1.4f && longest < 1.0f,
           "%d wrong; over by more than 15%% for %.2f s at the first push, %.2f of it at most after; the slowest settled %.2f of what it should", wrong, longest, most, least);
    {
        // The turret as measured, half a second to its speed: pushes of every size and length, none of them teaches it anything.
        Sim s;
        s.slow = 0.25f;
        Run r;
        r.Step(s, 0, 0, w);
        float lowest = 1.0f;
        for (int push = 0; push < 40; ++push) {
            const float v = (push * 7 % 10 + 1) / 10.0f * (push & 1 ? -1.0f : 1.0f);
            for (int i = 0; i < 20 + push * 13 % 90; ++i)
                r.Step(s, v, 0.0f, w), lowest = std::min(lowest, r.t.yaw.share);
        }
        Report("t7", "the turret's own speeding up and slowing down teach it nothing", lowest > 0.97f, "%.3f at the least", lowest);
    }
    {
        Sim s;
        s.full = 266.0f;
        Run r;
        r.Step(s, 0, 0, w);
        for (int i = 0; i < 144; ++i)
            r.Step(s, 1.0f, 0.0f, w);
        const float found = r.t.yaw.share;
        Words old;
        old.govern = false;
        Sim q0;
        q0.full = 266.0f;
        Run r0;
        r0.Step(q0, 0, 0, old);
        for (int i = 0; i < 144; ++i)
            r0.Step(q0, 1.0f, 0.0f, old);
        Report("t5", "what turns 5.5 times what's asked is taken for a jolt, nothing cut; tankgovern 0 as before", found == 1.0f && r0.t.yaw.share < 0.3f, "%.3f, before %.3f",
               found, r0.t.yaw.share);
        Words measured;
        measured.full = 240.0f;
        Sim q;
        q.full = 240.0f;
        Run g;
        g.Step(q, 0, 0, measured);
        float first = 0.0f;
        for (int i = 0; i < 72; ++i)
            g.Step(q, 1.0f, 0.0f, measured), first = std::max(first, std::fabs(q.rate));
        Report("t6", "another rate given (tankfull): the most from the first push", first < 48.5f && first > 47.0f, "%.1f", first);
    }
}

// The turret in his hands (as measured, 48.3 a second at the pad's full stick, its half a second to speed up) beside its twin with "tankfull 48.3": what
// happens to them happens to both, and what the governed one reads of its turning may be anything.
struct Pair {
    Words now, fixed;
    Sim a, b;
    Turret ta, tb;
    Rates r;
    double at = 100.0;
    float wrong = 0.0f;  // degrees read off, on top of the turret's own
    float lowest = 1.0f;
    short rx = 0, twin = 0;
    Pair() {
        fixed.full = 48.3f;
        a.slow = b.slow = 0.25f;
        Step(0.0f);
    }
    void Step(float x, bool known = true, double dt = kFrame, bool seat = true) {
        at += dt;
        if (known)
            RatesStep(r, std::remainder(a.Seen() + wrong, 360.0f), 0.0f, at);
        else
            r = Rates{};
        TurretOut oa, ob;
        if (seat) {
            oa = TurretStick(ta, x, 0.0f, static_cast<float>(dt), now, r.yawRate, r.pitchRate, r.known, r.at);
            ob = TurretStick(tb, x, 0.0f, static_cast<float>(dt), fixed, 0.0f, 0.0f, false);
        } else {
            ta = Turret{}, tb = Turret{}, r = Rates{};
        }
        for (double left = dt; left > 0.5 * kFrame; left -= kFrame)
            a.Step(oa.rx), b.Step(ob.rx);
        lowest = std::min(lowest, ta.yaw.share);
        rx = oa.rx, twin = ob.rx;
    }
    void For(double seconds, float x) {
        for (double t = 0.0; t < seconds; t += kFrame)
            Step(x);
    }
    // From here on the stick full: seconds till the pad has as much as its twin's, for good; the turret itself then as fast as its twin within its own
    // half a second to speed up (else 99).
    double Back(float x = 1.0f) {
        double last = 0.0;
        for (double t = 0.0; t < 2.0; t += kFrame) {
            Step(x);
            if (std::fabs(rx) < std::fabs(twin) - 40)
                last = t + kFrame;
            if (t > 1.4 && std::fabs(a.rate) < std::fabs(b.rate) - 0.02f * kTurretFull)
                return 99.0;
        }
        return std::fabs(a.rate) > 0.98f * kTurretFull ? last : 99.0;
    }
};

void NeverDead() {
    double longest = 0.0;
    int wrong = 0;
    const auto after = [&](const char* what, Pair& p, float x = 1.0f) {
        const double s = p.Back(x);
        longest = std::max(longest, s);
        wrong += !(s <= 0.5);
        std::printf("     %-46s back in %.2f s, the share %.2f at the least, %.1f deg/s in the end\n", what, s, p.lowest, std::fabs(p.a.rate));
    };
    {
        Pair p;
        p.For(1.0, 1.0f);
        p.a.stop = p.b.stop = std::fabs(p.a.yaw);
        p.For(3.0, 1.0f);
        p.a.stop = p.b.stop = 1e9f;
        after("the turret at its stop for 3 s", p);
    }
    {
        Pair p;
        p.For(1.0, 1.0f);
        for (double t = 0.0; t < 1.5; t += kFrame)
            p.wrong += 200.0f * static_cast<float>(kFrame), p.Step(1.0f);
        after("the tank tipping, 200 deg/s read for 1.5 s", p);
    }
    {
        Pair p;
        p.For(1.0, 1.0f);
        p.wrong += 40.0f;
        after("a hit: one step of 40 degrees", p);
        p.For(0.5, -1.0f);
        for (int i = 0; i < 20; ++i)
            p.wrong -= 3.0f, p.Step(-1.0f);
        after("a hit: a jolt of 60 degrees in 0.3 s", p, -1.0f);
    }
    {
        Pair p;
        p.For(0.6, 1.0f);
        for (double t = 0.0; t < 3.0; t += kFrame) {  // (paused: nothing turns)
            p.at += kFrame;
            RatesStep(p.r, std::remainder(p.a.Seen(), 360.0f), 0.0f, p.at);
            TurretStick(p.ta, 1.0f, 0.0f, static_cast<float>(kFrame), p.now, p.r.yawRate, 0.0f, p.r.known, p.r.at);
            TurretStick(p.tb, 1.0f, 0.0f, static_cast<float>(kFrame), p.fixed, 0.0f, 0.0f, false);
        }
        p.a.spin = p.b.spin = 0.0f;
        after("the game paused with the stick held, 3 s", p);
    }
    {
        Pair p;
        p.For(1.0, 1.0f);
        for (double t = 0.0; t < 4.0; t += kFrame)
            p.wrong += 90.0f * static_cast<float>(kFrame), p.Step(1.0f, true, kFrame, false);
        p.Step(1.0f);
        const bool waits = !p.rx && !p.twin;
        p.Step(0.0f);
        const double s = p.Back();
        Report("g2", "held through a scene, a hatch, another seat it waits to be let go, then full at once", waits && s <= 0.5, "%.2f s", s);
    }
    {
        Pair p;
        p.For(1.0, 1.0f);
        for (int i = 0; i < 3; ++i)
            p.Step(1.0f, true, 0.3);
        after("three frames of 300 ms", p);
        for (int i = 0; i < 72; ++i)
            p.Step(1.0f, i % 7 != 0, i % 5 ? kFrame : 0.1);
        after("its camera not read now and then, long frames", p);
    }
    {
        Pair p;
        p.For(1.0, 1.0f);
        p.ta.now[0].share = p.ta.now[1].share = 0.5f;
        after("the share at its least, however it came there", p);
        p.For(0.5, 0.0f);
        p.ta.now[0].share = p.ta.now[1].share = 0.5f;
        after("the same, from rest", p, -1.0f);
        p.For(0.5, 0.0f);
        p.ta.now[0].share = 0.5f;
        for (int i = 0; i < 72; ++i)
            p.Step(0.3f);
        Report("g3", "a small push, a share never seen to hold: all of it again", p.ta.now[0].share > 0.99f, "%.2f", p.ta.now[0].share);
    }
    Report("g1", "whatever happened, the turret follows a full stick as with tankfull 48.3 within half a second", wrong == 0, "%d wrong, %.2f s the longest", wrong, longest);
    {
        // Rubbish read for up to 3 s (any rate up to 400 a second, new every so often), the stick anywhere: then a full push.
        unsigned seed = 7;
        const auto dice = [&] { return static_cast<float>((seed = seed * 1664525u + 1013904223u) >> 8) / 16777216.0f; };
        double most = 0.0;
        int late = 0, cut = 0;
        for (int run = 0; run < 3000; ++run) {
            Pair p;
            float rate = 0.0f, x = 1.0f;
            const int frames = static_cast<int>(dice() * 216.0f);
            for (int i = 0; i < frames; ++i) {
                if (dice() < 0.05f)
                    rate = (dice() * 2.0f - 1.0f) * 400.0f;
                if (dice() < 0.01f)
                    x = dice() * 2.0f - 1.0f;
                p.wrong += rate * static_cast<float>(kFrame);
                p.Step(x, dice() > 0.02f, dice() < 0.02f ? 0.3 : kFrame);
            }
            cut += p.lowest < 0.99f;
            const double s = p.Back(dice() < 0.5f ? 1.0f : -1.0f);
            most = std::max(most, s);
            late += !(s <= 0.5);
        }
        Report("g4", "3000 times rubbish read, then a full push: as with tankfull within half a second", late == 0 && cut > 30, "%d late, %.2f s the longest; cut in %d", late,
               most, cut);
    }
    {
        // The owner's minute: the thermal picture and a jolt cut it, the old way never came back.
        Pair p;
        p.now.govern = false;
        p.For(1.0, 1.0f);
        for (double t = 0.0; t < 1.5; t += kFrame)
            p.wrong += 200.0f * static_cast<float>(kFrame), p.Step(1.0f);
        const double s = p.Back();
        Report("g5", "(tankgovern 0: the same tipping leaves it dead)", s > 1.0, "%.2f s, the share %.2f", s, p.ta.yaw.share);
    }
    {
        // Aslant (Thunder Run, 2026-12-23): 37 asked to the side and 30 up, the game turned 48.
        Turret t;
        const Words w;
        TurretStick(t, 0.0f, 0.0f, static_cast<float>(kFrame), w, 0.0f, 0.0f, false);
        float least = 1.0f;
        for (int i = 0; i < 288; ++i) {
            TurretStick(t, 0.78f, 0.625f, static_cast<float>(kFrame), w, 48.0f, 38.0f, true, i / 6 * 0.083);
            least = std::min({least, t.yaw.share, t.pitch.share});
        }
        Report("g7", "pushed aslant the game turns it by the stick's larger side: nothing cut", least == 1.0f, "%.2f", least);
    }
    Words w;
    const bool on = w.govern;
    ReadWord("tankgovern 0", w);
    Report("g6", "tankgovern on without a line, 0 as before", on && !w.govern);
}

void ButtonsRouted() {
    Buttons b;
    ButtonsIn in;
    double now = 0.0;
    const auto step = [&](double seconds) {
        ButtonsOut sum;
        const int frames = std::max(1, static_cast<int>(seconds / kFrame));
        int counts[4] = {};
        for (int i = 0; i < frames; ++i) {
            const ButtonsOut o = RouteButtons(b, Kind::kDriver, in, now += kFrame);
            counts[0] += o.smoke, counts[1] += o.change, counts[2] += o.thermal, counts[3] += o.reload;
            sum = o;
        }
        sum.smoke = counts[0] == 1, sum.change = counts[1] == 1, sum.thermal = counts[2] == 1, sum.reload = counts[3] == 1;
        if (counts[0] > 1 || counts[1] > 1 || counts[3] > 1)
            sum.fire = sum.boost = sum.smoke = true, ++g_failed;
        return sum;
    };
    in.rightTrigger = in.leftTrigger = 1.0f, in.a = in.x = in.leftClick = true;
    const ButtonsOut begun = step(2.0);
    Report("b1", "all of them held as the seat began: nothing", !begun.fire && !begun.boost && !begun.smoke && !begun.change && !begun.reload);
    in = ButtonsIn{};
    step(0.1);
    in.rightTrigger = 0.7f;
    const bool fires = step(0.0).fire;
    in.rightTrigger = 0.5f;
    const bool keeps = step(0.1).fire;
    in.rightTrigger = 0.3f;
    const bool stops = !step(0.0).fire;
    in.rightTrigger = 0.5f;
    const bool notYet = !step(0.1).fire;
    in.rightTrigger = kNan;
    const bool nan = !step(0.1).fire;
    Report("b2", "the right trigger fires past 0.6, on till 0.4; not a number never", fires && keeps && stops && notYet && nan, "%d %d %d %d %d", fires, keeps, stops, notYet, nan);
    in = ButtonsIn{};
    in.leftTrigger = 1.0f, in.a = true;
    const ButtonsOut held = step(2.0);
    in = ButtonsIn{};
    step(0.05);
    in.a = true;
    const ButtonsOut again = step(0.1);
    Report("b3", "the left trigger's smoke and A's change once a press", held.smoke && held.change && again.change && !again.smoke && !held.fire);
    in = ButtonsIn{};
    in.x = true;
    const ButtonsOut shortX = step(0.4);
    in.x = false;
    step(0.05);
    in.x = true;
    const ButtonsOut longX = step(2.0);
    Report("b4", "X tapped nothing, held the reload once", !shortX.reload && longX.reload);
    in = ButtonsIn{};
    step(0.05);
    in.leftClick = true;
    const bool boosts = step(1.0).boost;
    in.leftClick = false;
    const bool ends = !step(0.0).boost;
    in.rightClick = true;
    const bool thermal = RouteButtons(b, Kind::kDriver, in, now += kFrame).thermal;
    in.rightClick = false;
    const bool once = !RouteButtons(b, Kind::kDriver, in, now += kFrame).thermal;
    Report("b5", "the left click held the boost; the right one's quick click the thermal camera", boosts && ends && thermal && once);
    in.rightTrigger = 1.0f, in.leftClick = true;
    step(0.1);
    const ButtonsOut left = RouteButtons(b, Kind::kNone, in, now += kFrame);
    const ButtonsOut back = RouteButtons(b, Kind::kDriver, in, now += kFrame);
    Report("b6", "off the tank nothing, and back in it what's still held waits", !left.fire && !left.boost && !back.fire && !back.boost);
}

void Picture() {
    float worst = 0.0f;
    bool hands = true;
    for (int i = 0; i < 360; i += 5) {
        for (int hand : {1, -1}) {
            jetseat::Frame f;
            LevelFrame(i * kDeg, hand, f);
            const float rows[16] = {f.right[0], f.right[1], f.right[2], 0, f.up[0], f.up[1], f.up[2], 0, f.back[0], f.back[1], f.back[2], 0, 0, 0, 0, 1};
            hands = hands && jetseat::HandOf(rows) == hand;
            float yaw = 0.0f;
            YawOf(f.back, yaw);
            worst = std::max(worst, std::fabs(std::remainder(yaw - i * kDeg, 2 * kPi)));
            worst = std::max(worst, std::fabs(jetseat::Dot3(f.right, f.back)) + std::fabs(f.right[1]) + std::fabs(f.back[1]));
        }
    }
    Report("p1", "the frame level, square, of the game camera's hand and at its way", worst < 1e-5f && hands, "%.1e off", worst);
    // The gun up 15 degrees and the hull tilted: the frame level still, the head's own turn whole on it.
    const float back[3] = {std::sin(0.5f) * std::cos(0.26f), -std::sin(0.26f), std::cos(0.5f) * std::cos(0.26f)};
    float yaw = 0.0f;
    YawOf(back, yaw);
    jetseat::Frame f;
    LevelFrame(yaw, 1, f);
    float m[16] = {};
    const float q[4] = {std::sin(0.2f), 0.0f, 0.0f, std::cos(0.2f)};  // the head up 0.4
    jetseat::EyeRows(f, q, m);
    Report("p2", "the gun's rise isn't the picture's; the head's look up is", std::fabs(yaw - 0.5f) < 1e-5f && std::fabs(PitchOf(back) - 0.26f) < 1e-5f &&
                                                                              std::fabs(PitchOf(m + 8) - 0.4f) < 1e-4f && std::fabs(m[1]) < 1e-6f,
           "the gun %.3f, the picture %.3f", PitchOf(back), PitchOf(m + 8));
    // The hull turning 37 degrees a second under a turret the stick turns at 20: 20 is what the governor is told (jetseat's gimbal in the hull).
    Rates r;
    for (int i = 0; i < 72; ++i) {
        const float t = static_cast<float>(i * kFrame), hull = 37.0f * t * kDeg, sight = 57.0f * t * kDeg;
        jetseat::Frame h, g;
        LevelFrame(-hull, 1, h);
        LevelFrame(-sight, 1, g);
        const float rows[9] = {g.right[0], g.right[1], g.right[2], g.up[0], g.up[1], g.up[2], g.back[0], g.back[1], g.back[2]};
        float gy = 0.0f, gp = 0.0f;
        jetseat::Gimbal(h, rows, gy, gp);
        RatesStep(r, gy, gp, i * kFrame);
    }
    Report("p6", "the turret's own rate, the hull's turning taken out", r.known && std::fabs(r.yawRate - 20.0f) < 0.05f && std::fabs(r.pitchRate) < 0.05f, "%.2f deg/s",
           r.yawRate);
    Sight s;
    const bool none = SightStep(s, 0, false, 1.0f, false, 2.0f, 0.0f, 0.01f) == From::kNone && !s.have;
    const bool camera = SightStep(s, 0, false, 1.0f, true, 2.0f, 0.0f, 0.01f) == From::kCamera && s.shown == 2.0f;
    const bool weapon = SightStep(s, 0, true, 1.0f, true, 2.0f, 0.0f, 0.01f) == From::kWeapon && s.shown == 1.0f;
    const bool held = SightStep(s, 0, false, 9.0f, false, 9.0f, 0.0f, 0.01f) == From::kHeld && s.shown == 1.0f;
    const bool other = SightStep(s, 1, true, 1.0f, true, 2.0f, 0.0f, 0.01f) == From::kCamera && SightStep(s, 1, true, 1.0f, false, 2.0f, 0.0f, 0.01f) == From::kWeapon;
    Report("p3", "its way the weapon camera's, else the picture camera's own, else the last; tankview 1 the picture camera's first; before any, no picture",
           none && camera && weapon && held && other, "%d %d %d %d %d", none, camera, weapon, held, other);
    Sight e;
    SightStep(e, 0, true, 3.1f, false, 0, 0.1f, 0.01f);
    for (int i = 0; i < 10; ++i)
        SightStep(e, 0, true, -3.1f, false, 0, 0.1f, 0.01f);
    const float part = std::fabs(std::remainder(e.shown + 3.1f, 2 * kPi));
    Report("p4", "evened: the short way round, two thirds of it in its time", part > 0.02f && part < 0.04f, "%.4f of 0.083 left", part);
    float y = 0.0f;
    const float down[3] = {0.0f, 1.0f, 0.0f}, bad[3] = {kNan, 0.0f, 1.0f};
    Report("p5", "a way straight up or not a number isn't read", !YawOf(down, y) && !YawOf(bad, y));
}

void Mesh() {
    unsigned at = 0, opaque = 0, depth = 0;
    bool whole = true;
    for (const Section& s : kSections) {
        whole = whole && s.start == at && s.count % 3 == 0;
        at += s.count;
        (s.stride == 16 ? depth : s.what == kBox ? opaque : at) += s.stride == 16 || s.what == kBox ? s.count : 0;
    }
    Report("m1", "the sight's sections follow one another to the mesh's 4542 indices, the depth's the box's and the lamps' together", whole && at == 4542 && opaque == depth,
           "%u indices, %u and %u", at, opaque, depth);
    Report("m2", "each told by its count and first index together; the glass isn't the box", SectionOf(1170, 0) == 0 && SectionOf(42, 1170) == 1 && SectionOf(1080, 1212) == 2 &&
                                                                                           SectionOf(2250, 2292) == 3 && SectionOf(1170, 1) < 0 && SectionOf(42, 0) < 0 &&
                                                                                           SectionOf(6, 0) < 0 && !(kSections[1].what & kBox));
    // The crosshair 0.23 m ahead of the game's camera, the eyes 32 mm to its sides and 5 cm up: where each eye has it, moved.
    const float game[3] = {1200.0f, 90.0f, -800.0f}, mark[3] = {game[0] + 0.02f, game[1] - 0.01f, game[2] + 0.23f};
    float seen[2][2], before[2];
    bool moves = true;
    for (int e = 0; e < 2; ++e) {
        const float eye[3] = {game[0] + (e ? 0.032f : -0.032f), game[1] + 0.05f, game[2]};
        float move[16], at[3];
        moves = moves && GlassMove(eye, game, move);
        for (int i = 0; i < 3; ++i)
            at[i] = move[4 * i] * mark[0] + move[4 * i + 1] * mark[1] + move[4 * i + 2] * mark[2] + move[4 * i + 3] - eye[i];
        seen[e][0] = std::atan2(at[0], at[2]) / kDeg, seen[e][1] = std::atan2(at[1], at[2]) / kDeg;
        before[e] = std::atan2(mark[0] - eye[0], mark[2] - eye[2]) / kDeg;
    }
    const float far3[3] = {game[0] + 2.0f, game[1], game[2]}, bad[3] = {kNan, 0.0f, 0.0f};
    float move[16];
    const float aim = std::atan2(0.02f, 0.23f) / kDeg;
    Report("m3", "the glass stands in the game's own direction in both eyes; an eye over a metre off, or not a number, isn't the seat's",
           moves && std::fabs(seen[0][0] - seen[1][0]) < 0.1f && std::fabs(seen[0][1] - seen[1][1]) < 0.1f && std::fabs(seen[0][0] - aim) < 0.1f && std::fabs(before[0] - before[1]) > 10.0f &&
               !GlassMove(far3, game, move) && !GlassMove(bad, game, move),
           "%.3f and %.3f degrees right (the game had them %.1f apart)", seen[0][0], seen[1][0], before[0] - before[1]);
    float tone[108] = {}, plain[108] = {};
    tone[96] = 0.1111f, tone[97] = 4.3333f, tone[98] = 2.8f, tone[103] = 0.031f, tone[72] = -0.0005f, tone[73] = 0.4688f, tone[69] = tone[70] = tone[71] = 0.1f, tone[40] = 0.7f;
    plain[96] = plain[97] = 1.8889f, plain[98] = 3.0f, plain[103] = 0.5f, plain[72] = 2.3438f, plain[73] = 4.6875f, plain[69] = 0.1f;
    // (the shader's own darkening 2 percent from the picture's top, before and after)
    const auto dark = [](const float* c) { return 1.0f - 0.733f * c[103] * std::pow(0.48f * c[97] * 0.48f * c[97], c[98]); };
    const float was = dark(tone);
    const int left = LeaveSightEffect(tone, 108), other = LeaveSightEffect(plain, 108), little = LeaveSightEffect(plain, 60);
    Report("m4", "the sight's bars (black before) and its flat grain taken out, an ordinary vignette and grain kept, too small a buffer not touched",
           was < 0.0f && left == 3 && dark(tone) == 1.0f && !tone[69] && !tone[71] && tone[40] == 0.7f && !other && !little && plain[103] == 0.5f && plain[69] == 0.1f, "%.2f, then %.2f", was,
           dark(tone));
}

std::string Source(const char* name) {
    for (const char* root : {"src\\", "..\\src\\"}) {
        std::ifstream in(std::string(root) + name, std::ios::binary);
        if (!in)
            continue;
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        return text;
    }
    return {};
}

void Sources() {
    const std::string input = Source("input.cpp"), camera = Source("camera.cpp"), seat = Source("mountseat.cpp"), effects = Source("effects.cpp"), skin = Source("skin.cpp"),
                      runtime = Source("xr_runtime.cpp");
    if (input.empty() || camera.empty() || seat.empty() || effects.empty() || skin.empty() || runtime.empty()) {
        std::printf("s    SKIP  the sources not read here (run from the project's folder)\n");
        return;
    }
    const auto has = [](const std::string& text, const char* what) { return text.find(what) != std::string::npos; };
    const auto count = [](const std::string& text, const char* what) {
        int n = 0;
        for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
            ++n;
        return n;
    };
    const size_t tankFire = input.find("m.action == &g_fire && tank) {\n            down = tankrun::Fire();"), gunFire = input.find("m.action == &g_fire && seated) {"),
                 quiet = input.find("if (seated && m.action != &g_fire && m.action != &g_use)"), boost = input.find("down = tankrun::Boost();");
    Report("s1", "input.cpp: the fire before the gun seat's rule, the boost after the seat's quiet line, the click never a jump, the sticks not the head's, everything let go",
           tankFire != std::string::npos && tankFire < gunFire && quiet != std::string::npos && quiet < boost && boost != std::string::npos &&
               has(input, "g_tankClick = out.jump && tankrun::Driving();") && has(input, "TankSticks(session, keys, want);") && has(input, "tankrun::Release(!g_focused, &TankKey);") &&
               has(input, "    if (tank)\n        g_stickTurn = 0.0f;"));
    const size_t rows = camera.find("g_weaponRows[3 * r + k].store"), gate = camera.find("if (tankrun::Driving())\n                continue;"),
                 turn = camera.find("if (jetseat::WeaponCameraTurned(view.active, jetSeat) && !(view.turn.ride && cockpit::SightOnGun(seat))) {");
    Report("s2", "camera.cpp: the weapon camera read, then left as the game wrote it", rows != std::string::npos && rows < gate && gate < turn && turn != std::string::npos);
    Report("s3", "mountseat.cpp, xr_runtime.cpp: the seat, its quiet list, in a vehicle, its picture; the look from the game's camera after it",
           has(seat, "tankrun::Frame(read, s.controllable, now, &JetTransform);") && has(seat, "if (tankrun::Quiet(w))\n        return true;") && has(seat, "if (tankrun::Driving())\n        return true;") &&
               has(seat, "return tankrun::Build(gameRows, cameraKind, rowsLeft, frame, fov);") && has(runtime, "tankrun::Driving()) && !podrun::OneView()) {") &&
               has(runtime, "g_bodyStale |= tankrun::Driving() && !g_cutscene;"));
    Report("s4", "effects.cpp: every way an indexed draw comes asks for the sight's box; skin.cpp: the words first of all",
           count(effects, "|| tankrun::Hide(") == 3 && count(skin, "tankrun::ReadBegin()") == 2 && count(skin, "tankrun::ReadEnd()") == 2 &&
               skin.find("tankrun::ReadWord(line)") < skin.find("std::strstr(line, \"bodystereo\")"));
    const std::string pin = Source("postpin.cpp"), views = Source("views.cpp"), run = Source("tankrun.cpp");
    Report("s5", "the glass asked for wherever an indexed draw comes, after the hidden ones; each build's eyes noted; the bars and lines taken out of the tone map's copy",
           count(effects, "if (tankrun::Glass(") == 2 && count(skin, "if (tankrun::Glass(") == 1 &&
               skin.find("effects::NoteDrawIndexed(ctx, count, start, base)") < skin.find("if (tankrun::Glass(") && has(views, "tankrun::NoteEyes(gameEye,") &&
               has(pin, "if (sight && kind == kVignette) {") && has(pin, "tankseat::LeaveSightEffect(") && has(run, "postpin::SetSight("));
}

}  // namespace

int main() {
    Seats();
    QuietList();
    WordsRead();
    LeftStick();
    RightStick();
    NeverDead();
    ButtonsRouted();
    Picture();
    Mesh();
    Sources();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
