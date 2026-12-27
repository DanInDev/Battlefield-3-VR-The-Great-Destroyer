// An open hand laid flat on a wall, and any other touch bending the fingers that meet it (src/palmflat.h, header only, as src/palmflatrun.cpp runs it in the
// game) in a made-up world (tools/palmworld.h) without the game: the game's fan of rays, its answers one to three frames late, 60 to 120 frames a second.
// In every run, every frame: every number finite, nothing drawn deeper in than 1.5 mm (the glove's give), no step of its own past 1.5 cm or 12 degrees.
//   L   a wall come to at 0 to 70 degrees off facing it, from every side, slow and fast: the palm on it, each finger along it; past the range not forced
//   D   the press: flatter and further apart the harder, never in it; a hand far under the floor, lying down; too deep in a wall, let go, once
//   T   a still hand is still to a tenth of a millimetre, on uneven triangles too; a trembling one (half a millimetre, half a degree) far less than it trembles
//   S   sliding along with the hand; from one side of a corner to the other; into an inside corner
//   E   over a desk's edge, on a pipe, on a bonnet, on a slope, on uneven triangles
//   F   a fist on its knuckles, a finger pointed, fingertips first, the back of the hand, a door frame brushed, a post between the fingers
//   O   leaving: the tracked hand to the bit, how soon; a gate shut; a grip squeezed on a wall; a moving door
//   A   the arm: the wrist within its range, the shoulder not brought along
//   U   the thumb on its stick while the hand lies flat (weapon.txt "thumbstill"): laid all the same; a fist's goes with it
//   K   the tap: once a landing, by its speed
//   B   numbers that aren't, no rays at all, a jump
//   C   the time a frame takes, the rays it asks for
//   W   weapon.txt's word, the default off, the wiring read from src
//   M   the hands' own meshes (build's dumps; skipped without them): the same poses by every vertex of them
// Usage: palmflattest [new or old] [groups, as LDT] [trace]. new: as the hand slides (palmslide.h) alone, old: "handslide 0" alone; else one after the other.
// The exit code is the number of failed checks. trace: every frame of those groups told.

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "handinmesh.h"
#include "holdsweep/hand.h"
#include "palmworld.h"

namespace {

using namespace palmworld;

int g_failed = 0, g_counted = 0, g_skipped = 0;
bool g_trace = false;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s  %-4s %s: %s\n", pass ? "pass" : "FAIL", id, what, numbers);
}
double Now() {
    LARGE_INTEGER a, f;
    QueryPerformanceCounter(&a), QueryPerformanceFrequency(&f);
    return static_cast<double>(a.QuadPart) * 1e6 / static_cast<double>(f.QuadPart);
}

// (On it: within the glove's own give of 1.5 mm. The ball of the thumb gives 1.2 of it: what else touches is a hair off.)
constexpr float kRests = 0.0015f;
constexpr float kDeepest = 0.0015f, kStep = 0.015f, kTurn = 12.0f;
const Shape kWall = Half(0, 0, 0, 0, 0, -1);

// What's watched of a run, frame by frame.
struct Watch {
    float deepest = 0.0f, step = 0.0f, turn = 0.0f, joint = 0.0f;  // the most (metres, degrees) of its own in a frame of 1/72 s
    int deepAt = -1, deepFinger = -1, deepPart = 0, stepAt = -1, turnAt = -1, jointAt = -1, jointOf = -1;
    int frames = 0, landed = 0;
    float landSpeed = 0.0f;
    bool fine = true, have = false;
    float real[3], drawn[3];
    palmflat::Q realTurn, drawnTurn;
    palmflat::Joints realJoints, drawnJoints;
    Close last;
};
palmflat::Q TurnOf(const float* glove) {
    float m[12];
    std::memcpy(m, glove, sizeof(m));
    const float a[3] = {m[0], m[4], m[8]}, b[3] = {m[1], m[5], m[9]}, c[3] = {m[2], m[6], m[10]};
    float x[3];
    Cross(a, b, x);
    if (Dot(x, c) < 0.0f)
        m[0] = -m[0], m[4] = -m[4], m[8] = -m[8];
    return palmflat::FromRows(m);
}
float Between(const palmflat::Q& a, const palmflat::Q& b) {
    return palmflat::Degrees(a * palmflat::Back(b));
}
// (trace: where palmslide.h has it.)
void Slides(const Player& p, const Frame& f) {
    if (!p.slides)
        return;
    const palmflat::Hand& h = p.hand;
    const palmslide::Out& o = f.in.ride;
    if (!o.have && p.hand.have && p.hand.height < -0.001f)
        std::printf("      OFF\n");
    std::printf("      slide %s%s n %.2f %.2f %.2f way %.2f %.2f %.2f seat %.3f %.3f %.3f depth %.3f rolled %d edges %d sides %d low %.1f thin %d facing %.2f left %.3f pal %.2f %.2f %.2f (%s)\n", o.have ? "on" : "off", o.blocked ? "*" : "", o.n[0], o.n[1], o.n[2],
                o.way[0], o.way[1], o.way[2], o.seat[0], o.seat[1], o.seat[2], o.depth, o.rolled, o.edges, o.sides, h.low * 1000, o.thin, h.facing, solid::Length(h.slide.left), h.pal[0], h.pal[1], h.pal[2], h.slide.why);
    for (int k = 0; k < o.edges; ++k)
        std::printf("        edge %.2f %.2f %.2f at %.3f %.3f %.3f, %.3f off\n", o.edge[k].n[0], o.edge[k].n[1], o.edge[k].n[2], o.edge[k].p[0], o.edge[k].p[1], o.edge[k].p[2], o.edge[k].e);
}
void Look(Watch& w, const Player& p, const RealHand& real, const Frame& f, bool deep = true) {
    ++w.frames;
    w.fine = w.fine && solid::Fine(f.glove, 12) && solid::Fine(&f.bones[0][0], handpose::kBones * 12);
    World world = p.world;
    world.seconds -= p.dt;  // (as the frame had it)
    w.last = CloseOf(world, *p.skin, f.glove, f.bones);
    if (deep && w.last.deepest > w.deepest)
        w.deepest = w.last.deepest, w.deepAt = w.frames, w.deepFinger = w.last.worstFinger, w.deepPart = w.last.worstPart;
    float drawn[3];
    solid::Place(f.glove, p.skin->centre, drawn);
    const palmflat::Q realTurn = TurnOf(f.in.glove), drawnTurn = TurnOf(f.glove);
    palmflat::Joints rj, dj;
    palmflat::ReadJoints(real.bones, rj), palmflat::ReadJoints(f.bones, dj);
    const float per = std::fmax(p.dt * 72.0f, 0.5f);
    if (w.have) {
        const float s = std::fmax(solid::Apart(drawn, w.drawn) - solid::Apart(real.palm, w.real), 0.0f) / per;
        const float t = std::fmax(Between(drawnTurn, w.drawnTurn) - Between(realTurn, w.realTurn), 0.0f) / per;
        if (s > w.step)
            w.step = s, w.stepAt = w.frames;
        if (t > w.turn)
            w.turn = t, w.turnAt = w.frames;
        for (int k = 0; k < 5; ++k)
            for (int d = 0; d < 3; ++d) {
                const float j = std::fmax(Between(dj.of[k][d], w.drawnJoints.of[k][d]) - Between(rj.of[k][d], w.realJoints.of[k][d]), 0.0f) / per;
                if (j > w.joint)
                    w.joint = j, w.jointAt = w.frames, w.jointOf = k * 10 + d;
            }
    }
    w.have = true;
    std::memcpy(w.real, real.palm, 12), std::memcpy(w.drawn, drawn, 12);
    w.realTurn = realTurn, w.drawnTurn = drawnTurn, w.realJoints = rj, w.drawnJoints = dj;
    if (f.out.landed)
        ++w.landed, w.landSpeed = f.out.landSpeed;
    if (g_trace) {
        const palmflat::Hand& h = p.hand;
        std::printf("  %3d real %.3f %.3f %.3f | %s n %.2f %.2f %.2f h %.1f mm tilt %.0f lay %.2f flat %.2f hold %.2f wrist %.2f ease %.2f out %.1f mm%s | %s in %.2f mm (%d %d) palm %.2f fingers %.1f %.1f %.1f %.1f %.1f laid %.0f %.0f %.0f\n", w.frames,
                    real.palm[0], real.palm[1], real.palm[2], h.why, h.n[0], h.n[1], h.n[2], h.height * 1000, h.tilt, h.lay, h.flat, h.hold, h.wrist, h.easeLeft, h.pushedBy * 1000, h.gives ? " gives" : "",
                    f.out.set ? "drawn" : "real", w.last.deepest * 1000, w.last.worstFinger, w.last.worstPart, w.last.palm * 1000, w.last.finger[0] * 1000, w.last.finger[1] * 1000, w.last.finger[2] * 1000,
                    w.last.finger[3] * 1000, w.last.finger[4] * 1000, h.laid.finger[1][0], h.laid.finger[1][1], h.laid.finger[1][2]);
        Slides(p, f);
    }
}
bool Even(const Watch& w) {
    return w.fine && w.step <= kStep && w.turn <= kTurn && w.joint <= kTurn;
}
std::string Steps(const Watch& w) {
    char t[128];
    std::snprintf(t, sizeof(t), "steps %.1f mm (%d) %.1f deg (%d) %.1f deg (%d, joint %d)", w.step * 1000, w.stepAt, w.turn, w.turnAt, w.joint, w.jointAt, w.jointOf);
    return t;
}

// A hand's directions: facing the wall (+z), turned off it by tilt about the axis at `way` round it, its fingers up turned by roll.
void Aim(RealHand& r, float tilt, float way, float roll) {
    const float axis[3] = {std::cos(way), std::sin(way), 0.0f}, facing[3] = {0, 0, 1}, up[3] = {std::sin(roll), std::cos(roll), 0.0f};
    const palmflat::Q q = palmflat::About(axis, tilt);
    palmflat::Turn(q, facing, r.facing);
    palmflat::Turn(q, up, r.fingers);
}
void GoTo(RealHand& r, const float* to, float dt) {
    for (int i = 0; i < 3; ++i)
        r.velocity[i] = (to[i] - r.palm[i]) / dt, r.palm[i] = to[i];
}
Player PlayerOf(int which, float fps = 72.0f, int late = 2) {
    Player p;
    p.skin = &palmflat::kSkins[which];
    p.right = which % 2 == 1;
    p.dt = 1.0f / fps, p.late = late;
    return p;
}
void One(Player& p, RealHand& r, const float* to, Watch& w, Frame& f, bool deep = true) {
    GoTo(r, to, p.dt);
    p.Go(r, f);
    Look(w, p, r, f, deep);
}
// In a straight line at a speed, watched; the last frame out.
void Straight(Player& p, RealHand& r, const float* to, float speed, Watch& w, Frame& f, bool deep = true) {
    float from[3], way[3];
    std::memcpy(from, r.palm, 12);
    Less(to, from, way);
    const int n = std::max(1, static_cast<int>(std::ceil(Length(way) / speed / p.dt)));
    for (int i = 1; i <= n; ++i) {
        float at[3];
        Add(from, way, static_cast<float>(i) / static_cast<float>(n), at);
        One(p, r, at, w, f, deep);
    }
}
void Hold(Player& p, RealHand& r, float seconds, Watch& w, Frame& f, bool deep = true) {
    const int n = std::max(1, static_cast<int>(seconds / p.dt));
    for (int i = 0; i < n; ++i) {
        const float at[3] = {r.palm[0], r.palm[1], r.palm[2]};
        One(p, r, at, w, f, deep);
    }
}
bool Bits(const Frame& f, const RealHand& r) {
    return !f.out.set && std::memcmp(f.glove, f.in.glove, sizeof(f.glove)) == 0 && std::memcmp(f.bones, r.bones, sizeof(f.bones)) == 0;
}

struct Most {
    float is = 0.0f;
    char where[160] = "";
    void Of(float v, const char* format, int frame) {
        if (v > is)
            is = v, std::snprintf(where, sizeof(where), "%s, frame %d)", format, frame);
    }
};
void Land() {
    Most deep, step, turn, joint, palmOff, fingerOff;
    int runs = 0, laid = 0, forced = 0, back = 0, once = 0, less = 0;
    char notOnce[160] = "";
    float slowBack = 0.0f;
    bool fine = true;
    for (const int tilt : {0, 10, 20, 30, 40, 50, 60, 70})
        for (int side = 0; side < 6; ++side)
            for (const float speed : {0.12f, 0.5f, 1.4f}) {
                const int which = runs % 6;
                const float fps[4] = {72, 90, 60, 120};
                Player p = PlayerOf(which, fps[runs % 4], 1 + runs % 3);
                p.world.of = {kWall};
                ++runs;
                RealHand r;
                Relaxed(r);
                Aim(r, static_cast<float>(tilt), 1.0472f * static_cast<float>(side), 0.3f * static_cast<float>(side % 3 - 1));
                r.palm[0] = 0.03f, r.palm[1] = 0.02f, r.palm[2] = -0.40f;
                const float to[3] = {0.05f, 0.03f, tilt <= 60 ? 0.010f : -0.05f}, away[3] = {0.02f, 0.0f, -0.42f};
                Watch w;
                Frame f;
                Hold(p, r, 0.1f, w, f);
                Straight(p, r, to, speed, w, f);
                Hold(p, r, 0.5f, w, f);
                char where[140];
                std::snprintf(where, sizeof(where), " (%d deg off, side %d, %.2f m/s, hand %d, %.0f fps, %d late", tilt, side, speed, which, 1.0f / p.dt, p.late);
                if (tilt <= 50 && p.hand.wrist < 0.99f) {
                    ++less;
                } else if (tilt <= 50) {
                    ++laid;
                    palmOff.Of(w.last.palm, where, 0);
                    for (int k = 0; k < 5; ++k)
                        fingerOff.Of(w.last.finger[k], where, k);
                } else if (tilt == 70) {
                    forced += palmflat::Degrees(p.hand.turned) > 25.0f;
                }
                Straight(p, r, away, speed, w, f);
                int n = 0;
                for (; !Bits(f, r) && n < 200; ++n)
                    Hold(p, r, p.dt, w, f);
                back += Bits(f, r);
                slowBack = std::fmax(slowBack, static_cast<float>(n) * p.dt);
                // (70 degrees off with its heel or its thumb's side foremost it may never touch it.)
                const bool one = w.landed == 1 || (tilt == 70 && w.landed == 0);
                once += one;
                if (!one)
                    std::snprintf(notOnce, sizeof(notOnce), "; %d%s)", w.landed, where);
                deep.Of(w.deepest, where, w.deepAt), step.Of(w.step, where, w.stepAt), turn.Of(w.turn, where, w.turnAt), joint.Of(w.joint, where, w.jointAt);
                fine = fine && w.fine;
            }
    Report("L1", "never in the wall, all the way there and back", fine && deep.is <= kDeepest, "%.2f mm at the most%s, %d runs", deep.is * 1000, deep.where, runs);
    Report("L2", "no step of its own: the place", step.is <= kStep, "%.1f mm in a frame%s", step.is * 1000, step.where);
    Report("L3", "... its turn", turn.is <= kTurn, "%.1f degrees%s", turn.is, turn.where);
    Report("L4", "... its joints'", joint.is <= kTurn, "%.1f degrees%s", joint.is, joint.where);
    Report("L5", "to 50 degrees off facing it: the palm's skin on it", palmOff.is <= kRests, "%.2f mm off at the most%s, %d runs (%d more turned less for the wrist's sake)", palmOff.is * 1000, palmOff.where, laid, less);
    Report("L6", "... every finger along it", fingerOff.is <= 0.003f, "%.2f mm off at the most%s", fingerOff.is * 1000, fingerOff.where);
    Report("L7", "70 degrees off: not forced round", forced == 0, "%d turned more than 25 degrees", forced);
    Report("L8", "gone: the tracked hand, to the bit", back == runs && slowBack <= 0.2f, "%d of %d, at most %.2f s after it stopped 40 cm off", back, runs, slowBack);
    Report("K1", "one landing each", once == runs, "%d of %d%s", once, runs, notOnce);
}

float Tips(const Frame& f, int a, int b) {
    const palmflat::Rig& rig = palmflat::TheRig();
    float x[3], y[3];
    solid::Place(f.bones[rig.bone[a][3]], rig.joint[a][3], x), solid::Place(f.bones[rig.bone[b][3]], rig.joint[b][3], y);
    return solid::Apart(x, y);
}
float Wander(Player& p, RealHand& r, float seconds, float shakePlace, float shakeTurn, Watch& w);
void Press() {
    Player p = PlayerOf(0);
    p.world.of = {kWall};
    RealHand r;
    Relaxed(r);
    Aim(r, 15.0f, 0.0f, 0.1f);
    r.palm[2] = -0.2f;
    Watch w;
    Frame f;
    Hold(p, r, 0.05f, w, f);
    float at[3] = {0, 0, 0.0f};
    Straight(p, r, at, 0.3f, w, f);
    Hold(p, r, 0.4f, w, f);
    const float light = Tips(f, 1, 4);
    palmflat::Joints a;
    palmflat::ReadJoints(f.bones, a);
    const auto lasts = [&] {  // (of the four fingers, their mean: which of a finger's joints gives the most is its own shape's)
        float sum = 0.0f;
        for (int k = 1; k < 5; ++k)
            sum += 0.25f * palmflat::BendAt(a.of[k][2], palmflat::TheRig().bend[k]);
        return sum;
    };
    const float lastLight = lasts();
    at[2] = 0.08f;
    Straight(p, r, at, 0.3f, w, f);
    Hold(p, r, 0.4f, w, f);
    const float hard = Tips(f, 1, 4);
    palmflat::ReadJoints(f.bones, a);
    const float lastHard = lasts();
    Report("D1", "pressed 8 cm: the fingers further apart, the last joints further back, never in it", hard > light + 0.006f && lastHard < lastLight - 1.0f && w.deepest <= kDeepest && Even(w),
           "index to little tips %.1f to %.1f mm, the last joints %.1f to %.1f degrees, %.2f mm in, %s", light * 1000, hard * 1000, lastLight, lastHard, w.deepest * 1000, Steps(w).c_str());
    // Too deep: let go of, once, eased; and not again till it's been out.
    at[2] = 0.13f;
    Straight(p, r, at, 0.4f, w, f, false);
    Hold(p, r, 0.4f, w, f, false);
    const bool gone = Bits(f, r);
    at[2] = 0.05f;
    Straight(p, r, at, 0.3f, w, f, false);
    Hold(p, r, 0.2f, w, f, false);
    const bool still = Bits(f, r);
    at[2] = -0.1f;
    Straight(p, r, at, 0.3f, w, f, false);
    at[2] = 0.005f;
    Straight(p, r, at, 0.3f, w, f, false);
    Hold(p, r, 0.4f, w, f, false);
    if (SlidesNow())  // (never by how deep it is: palmslide.h)
        Report("D2", "13 cm in a wall: on it still, at 5 cm too, and out and back", !gone && !still && w.deepest <= kDeepest && f.out.set && w.last.palm < 0.001f && Even(w), "%.2f mm in; out and back: %.2f mm off; %s", w.deepest * 1000, w.last.palm * 1000,
               Steps(w).c_str());
    else
        Report("D2", "13 cm in a wall: let go of, not taken again till it's been out", gone && still && f.out.set && w.last.palm < 0.001f && Even(w), "let go %d, at 5 cm still %d, out and back: %.2f mm off; %s", gone, still,
           w.last.palm * 1000, Steps(w).c_str());
}
// A wall, a door, a panel: the hand pushed on through it never comes to lie on its far side, its palm or its back first (the owner's build, 2026-12-22: at 41 cm in a
// wall 36 cm thick it stood behind it for three seconds); it's taken again at the near side once it's been out, and at the far one once he has gone round.
void ThinWalls() {
    int runs = 0, wrong = 0, wrongRuns = 0, notAgain = 0, notRound = 0;
    float furthest = 0.0f;
    char where[200] = "", whereAgain[160] = "", whereRound[160] = "";
    for (const float thick : {0.03f, 0.06f, 0.12f, 0.20f, 0.30f, 0.36f, 0.45f})
        for (const float tilt : {10.0f, 60.0f, 170.0f})
            for (const float deepMost : {palmflat::kDeepMost, 0.25f, 100.0f}) {
                if (deepMost > 1.0f && !SlidesNow())
                    continue;  // (never let go of by how deep it is: only palmslide.h's hand can do without)
                for (int which = 0; which < 2; ++which)
                    for (const bool rays : {true, false}) {
                        Player p = PlayerOf(which);
                        p.world.of = {BoxAt(0, 0, 0.5f * thick, 3.0f, 3.0f, 0.5f * thick)};
                        p.fixedShoulder = true, p.ownRays = rays, p.deepMost = deepMost;
                        p.shoulder[0] = 0.05f, p.shoulder[1] = 0.2f, p.shoulder[2] = -0.30f;
                        RealHand r;
                        Relaxed(r);
                        Aim(r, tilt, 0.0f, 0.1f);
                        r.palm[2] = -0.2f;
                        Frame f;
                        int bad = 0;
                        const auto to = [&](float x, float z, float speed, float rest) {
                            const float from[3] = {r.palm[0], r.palm[1], r.palm[2]};
                            const int n = std::max(1, static_cast<int>(std::ceil(std::hypot(x - from[0], z - from[2]) / speed / p.dt))), more = static_cast<int>(rest / p.dt);
                            for (int i = 1; i <= n + more; ++i) {
                                const float s = std::fmin(static_cast<float>(i) / static_cast<float>(n), 1.0f);
                                const float at[3] = {from[0] + (x - from[0]) * s, from[1], from[2] + (z - from[2]) * s};
                                GoTo(r, at, p.dt);
                                const float in_ = at[2];  // (the solid world's own hold, as in the game: at the near side to half a metre in)
                                p.plain[2] = p.shoulder[2] < 0.0f && in_ > 0.0f && in_ <= 0.50f && !p.moving ? -in_ : 0.0f;
                                p.Go(r, f);
                                float drawn[3];
                                solid::Place(f.glove, p.skin->centre, drawn);
                                if (g_trace && thick == 0.03f && tilt == 60.0f && deepMost > 0.2f && which == 1 && rays)
                                    std::printf("  real %.1f drawn %.1f set %d have %d latched %d hold %.2f n (%.2f %.2f %.2f) p %.1f height %.1f lay %.2f %s\n", at[2] * 100, drawn[2] * 100, f.out.set, p.hand.have, p.hand.latched, p.hand.hold,
                                                p.hand.n[0], p.hand.n[1], p.hand.n[2], p.hand.p[2] * 100, p.hand.height * 100, p.hand.lay, p.hand.why);
                                if (p.shoulder[2] < 0.0f && f.out.set && drawn[2] > 0.02f + 0.25f * thick) {
                                    ++bad;
                                    if (drawn[2] > furthest)
                                        furthest = drawn[2], std::snprintf(where, sizeof(where), " (%.0f cm thick, turned %.0f, let go of at %.0f, hand %d, rays %d: the real one %.0f cm in)", thick * 100, tilt, deepMost * 100, which, rays, at[2] * 100);
                                }
                            }
                        };
                        ++runs;
                        to(0.0f, 0.45f, 0.25f, 0.7f);   // straight in, and held there
                        to(0.5f, 0.45f, 0.4f, 0.3f);    // along in it
                        to(0.0f, 0.47f, 0.4f, 0.3f);
                        const bool deep = p.hand.latched;
                        to(0.0f, -0.12f, 0.4f, 0.1f);   // out, and on it again
                        to(0.0f, 0.004f, 0.3f, 0.5f);
                        float drawn[3];
                        solid::Place(f.glove, p.skin->centre, drawn);
                        if (tilt < 30.0f && !(f.out.set && std::fabs(drawn[2]) < 0.006f) && ++notAgain == 1)
                            std::snprintf(whereAgain, sizeof(whereAgain), " (%.0f cm thick, hand %d, rays %d, let go of %d: set %d, the palm at %.1f cm)", thick * 100, which, rays, deep, f.out.set, drawn[2] * 100);
                        // In once more, and he goes round to the other side with it: there it lies on that side.
                        to(0.0f, 0.45f, 0.4f, 0.1f);
                        p.moving = true;
                        p.shoulder[2] = thick + 0.45f;
                        Aim(r, 180.0f, 0.0f, 0.1f);
                        to(0.0f, thick + 0.15f, 0.8f, 0.3f);
                        p.moving = false;
                        to(0.0f, thick - 0.004f, 0.3f, 0.5f);
                        solid::Place(f.glove, p.skin->centre, drawn);
                        if (!(f.out.set && std::fabs(drawn[2] - thick) < 0.006f) && ++notRound == 1)
                            std::snprintf(whereRound, sizeof(whereRound), " (%.0f cm thick, hand %d, rays %d: set %d, the palm %.1f cm off, %s)", thick * 100, which, rays, f.out.set, (drawn[2] - thick) * 100, p.hand.why);
                        wrong += bad, wrongRuns += bad > 0;
                    }
            }
    Report("Q1", "pushed on through a wall, a door, a panel: never laid on its far side", wrong == 0, "%d of %d runs, %d frames, at most %.0f cm behind its near side%s", wrongRuns, runs, wrong, furthest * 100, where);
    Report("Q2", "out again: taken at the near side as ever", notAgain == 0, "%d not%s", notAgain, whereAgain);
    Report("Q3", "he goes round to the other side: it lies on that one", notRound == 0, "%d not%s", notRound, whereRound);
}
// The floor he's on, as the solid world has it: the hand lifted onto it by its lowest skin, however deep the real one is.
Player OnFloor(int which, const float* up) {
    Player p = PlayerOf(which);
    p.world.of = {Half(0, 0, 0, up[0], up[1], up[2])};
    p.hisFloor = true;
    std::memcpy(p.floorUp, up, 12);
    p.fixedShoulder = true;
    p.shoulder[0] = 0.05f, p.shoulder[1] = 0.22f, p.shoulder[2] = -0.35f;
    return p;
}
void Floors() {
    const float flat[3] = {0, 1, 0}, slope[3] = {0.24f, 0.95f, -0.2f};
    RealHand s;
    Relaxed(s);
    s.facing[0] = 0.1f, s.facing[1] = -0.95f, s.facing[2] = 0.2f, s.fingers[0] = 0.1f, s.fingers[1] = 0.1f, s.fingers[2] = 1.0f;
    s.palm[1] = 0.10f;
    for (const float* up : {flat, slope}) {
        Player q = OnFloor(up == flat ? 3 : 2, up);
        palmflat::Unit(q.floorUp);
        RealHand r = s;
        Watch v;
        Frame f;
        Hold(q, r, 0.05f, v, f);
        const float under[3] = {0, -0.35f, 0}, aside[3] = {0.1f, -0.55f, 0.1f};
        Straight(q, r, under, 0.8f, v, f);
        Hold(q, r, 1.0f, v, f);
        const float palm = v.last.palm;
        Straight(q, r, aside, 0.4f, v, f);
        Hold(q, r, 0.3f, v, f);
        Report(up == flat ? "D3" : "D4", up == flat ? "35 to 55 cm under the floor, lying down: flat on it, moved about there too" : "... under a slope: by its own way up", f.out.set && palm < kRests && v.last.palm < kRests && v.deepest <= kDeepest && Even(v) && v.landed == 1,
               "%.2f and %.2f mm off, %.2f mm in, %d landings; %s", palm * 1000, v.last.palm * 1000, v.deepest * 1000, v.landed, Steps(v).c_str());
        const float still = Wander(q, r, 1.0f, 0.0f, 0.0f, v), shaken = Wander(q, r, 1.0f, 0.0005f, 0.5f, v);
        Report("D5", "... and still there", still < 0.0001f && shaken < 0.003f, "a still hand wanders %.3f mm, one shaken by 0.5 mm and 0.5 degrees %.2f mm", still * 1000, shaken * 1000);
        // Crawling: the soldier moves; the floor still carries it, flat.
        q.moving = true;
        for (int i = 0; i < 70; ++i) {
            float at[3] = {r.palm[0], r.palm[1] + 0.02f * std::sin(static_cast<float>(i) * 0.5f), r.palm[2] + 0.7f * q.dt};
            One(q, r, at, v, f);
        }
        Report("D6", "... crawling along", f.out.set && v.last.palm < kRests && v.deepest <= kDeepest && Even(v) && v.landed == 1, "%.2f mm off, %.2f mm in, %d landings; %s", v.last.palm * 1000, v.deepest * 1000, v.landed, Steps(v).c_str());
        q.moving = false;
        const float over[3] = {r.palm[0], 0.35f, r.palm[2]};
        Straight(q, r, over, 1.0f, v, f);
        Report("D7", "... and lifted off", !f.out.set && Even(v), "the tracked hand %d; %s", !f.out.set, Steps(v).c_str());
    }
    {
        // Lain down with it under the floor already.
        Player u = OnFloor(1, flat);
        RealHand r = s;
        r.palm[1] = -0.33f;
        Watch x;
        Frame f;
        Hold(u, r, 0.6f, x, f);
        Report("D8", "begun 33 cm under the floor", f.out.set && x.last.palm < kRests && x.deepest <= kDeepest && Even(x), "%.2f mm off, %.2f mm in; %s", x.last.palm * 1000, x.deepest * 1000, Steps(x).c_str());
    }
    {
        // A desk's top, standing: the real hand let down 30 cm through it stays on it; drawn back over its edge it's let go of.
        Player u = PlayerOf(0);
        u.world.of = {BoxAt(0, -0.02f, 0.4f, 0.6f, 0.02f, 0.4f)};
        u.fixedShoulder = true;
        u.shoulder[0] = 0.05f, u.shoulder[1] = 0.45f, u.shoulder[2] = -0.25f;
        RealHand r = s;
        r.palm[2] = 0.15f;
        Watch x;
        Frame f;
        const float under[3] = {0, -0.30f, 0.15f}, off[3] = {0, -0.30f, -0.25f};
        Hold(u, r, 0.05f, x, f);
        Straight(u, r, under, 0.6f, x, f);
        Hold(u, r, 0.5f, x, f);
        const bool on = f.out.set && x.last.palm < 0.001f && x.deepest <= kDeepest;
        const float in = x.deepest;
        Straight(u, r, off, 0.6f, x, f, false);
        Hold(u, r, 0.3f, x, f, false);
        Report("D9", "a desk's top with the real hand 30 cm under it: on it; drawn back past its edge: let go of", on && Bits(f, r) && (SlidesNow() ? x.step < 0.05f : Even(x)), "on it %d, %.2f mm in; let go %d; %s", on, in * 1000, Bits(f, r), Steps(x).c_str());
    }
}

int g_wandered = -1;  // which: 0 the thumb's tip to 4 the little finger's, 5 the palm
// How far the drawn hand's own points wander over a while: the most any of five fingertips and the palm is off its first place.
float Wander(Player& p, RealHand& r, float seconds, float shakePlace, float shakeTurn, Watch& w) {
    std::mt19937 random(7);
    std::uniform_real_distribution<float> any(-1.0f, 1.0f);
    const RealHand still = r;
    const palmflat::Rig& rig = palmflat::TheRig();
    float first[6][3], most = 0.0f;
    g_wandered = -1;
    bool have = false;
    Frame f;
    for (int i = 0; i < static_cast<int>(seconds / p.dt); ++i) {
        r = still;
        if (shakePlace > 0.0f) {
            for (int k = 0; k < 3; ++k)
                r.palm[k] = still.palm[k] + shakePlace * any(random);
            float u[3] = {any(random), any(random), any(random) + 0.01f};
            Unit(u);
            const palmflat::Q q = palmflat::About(u, shakeTurn * any(random));
            palmflat::Turn(q, still.facing, r.facing), palmflat::Turn(q, still.fingers, r.fingers);
        }
        p.Go(r, f);
        Look(w, p, r, f);
        float at[6][3];
        for (int k = 0; k < 6; ++k) {
            float q[3];
            if (k < 5)
                solid::Place(f.bones[rig.bone[k][3]], rig.joint[k][3], q);
            else
                std::memcpy(q, p.skin->centre, 12);
            solid::Place(f.glove, q, at[k]);
        }
        if (!have)
            std::memcpy(first, at, sizeof(at)), have = true;
        for (int k = 0; k < 6; ++k)
            if (const float d = solid::Apart(at[k], first[k]); d > most)
                most = d, g_wandered = k;
    }
    r = still;
    return most;
}
void Still() {
    for (const int rough : {0, 1}) {
        Player p = PlayerOf(rough ? 1 : 0);
        p.world.of = {rough ? RoughWall(0.0f, 0.004f) : kWall};
        RealHand r;
        Relaxed(r);
        Aim(r, 20.0f, 0.8f, 0.2f);
        r.palm[0] = 0.034f, r.palm[1] = 0.021f, r.palm[2] = -0.2f;
        Watch w;
        Frame f;
        const float at[3] = {0.034f, 0.021f, 0.02f};
        Straight(p, r, at, 0.4f, w, f);
        Hold(p, r, 0.7f, w, f);
        const float still = Wander(p, r, 1.0f, 0.0f, 0.0f, w);
        const float shaken = Wander(p, r, 2.0f, 0.0005f, 0.5f, w);
        Report(rough ? "T2" : "T1", rough ? "on a wall of uneven triangles" : "on a flat wall", still < 0.0001f && shaken < 0.0012f && w.deepest <= (rough ? 0.002f : kDeepest) && Even(w),
               "a still hand wanders %.3f mm, one shaken by 0.5 mm and 0.5 degrees %.2f mm (point %d; its own fingertips over 2 mm); %.2f mm in; %s", still * 1000, shaken * 1000, g_wandered, w.deepest * 1000, Steps(w).c_str());
    }
}

void Slide() {
    {
        Player p = PlayerOf(0);
        p.world.of = {kWall};
        RealHand r;
        Relaxed(r);
        Aim(r, 20.0f, 0.0f, 0.0f);
        r.palm[2] = -0.2f;
        Watch w;
        Frame f;
        float at[3] = {0, 0, 0.02f};
        Straight(p, r, at, 0.4f, w, f);
        Hold(p, r, 0.3f, w, f);
        float lag = 0.0f;
        for (int i = 0; i < 100; ++i) {
            at[0] += 0.5f * p.dt, at[1] += 0.1f * p.dt;
            One(p, r, at, w, f);
            float c[3];
            solid::Place(f.glove, p.skin->centre, c);
            lag = std::fmax(lag, std::hypot(c[0] - at[0], c[1] - at[1]));
        }
        Report("S1", "slid along a wall at half a metre a second: with the hand, on it all the way", lag < 0.0025f && w.last.palm < kRests && w.deepest <= kDeepest && Even(w) && w.landed == 1,
               "%.1f mm behind, %.2f mm off, %.2f mm in, %d landings; %s", lag * 1000, w.last.palm * 1000, w.deepest * 1000, w.landed, Steps(w).c_str());
    }
    {
        // Along the end of a wall, past its corner, back along its side, the hand turning with it.
        Player p = PlayerOf(1);
        p.world.of = {BoxAt(0, 0, 0.5f, 0.5f, 1.0f, 0.5f)};
        RealHand r;
        Relaxed(r);
        Watch w;
        Frame f;
        const auto pose = [&](float s) {
            const float turned = solid::Within((s - 0.04f) / 0.16f, 0.0f, 1.0f) * 80.0f;
            const float axis[3] = {0, 1, 0}, facing[3] = {0, 0, 1}, up[3] = {0.1f, 1, 0};
            const palmflat::Q q = palmflat::About(axis, -turned);
            palmflat::Turn(q, facing, r.facing), palmflat::Turn(q, up, r.fingers);
        };
        pose(0);
        r.palm[0] = 0.38f, r.palm[2] = -0.15f;
        float at[3] = {0.38f, 0, 0.01f};
        Straight(p, r, at, 0.4f, w, f);
        Hold(p, r, 0.3f, w, f);
        for (float s = 0.0f; s < 0.34f; s += 0.35f * p.dt) {
            pose(s);
            constexpr float c = 0.12f;
            const float to[3] = {s < c ? 0.38f + s : s < c + 0.05f ? 0.5f + (s - c) * 0.1f : 0.493f, 0, s < c ? 0.01f : s < c + 0.05f ? 0.01f + (s - c) * 0.6f : 0.04f + (s - c - 0.05f)};
            One(p, r, to, w, f);
        }
        Hold(p, r, 0.4f, w, f);
        // (The hand is put 12 mm aside in one picture there: the drawn one goes no more than three times that.)
        Report("S2", "round a wall's corner onto its side", w.deepest <= 0.003f && (SlidesNow() ? w.fine && w.step <= 0.026f && w.turn <= 25.0f && w.joint <= kTurn : Even(w)) && w.last.palm < kRests, "%.2f mm off its side at the end, %.2f mm in on the way (frame %d, finger %d part %d); %s", w.last.palm * 1000,
               w.deepest * 1000, w.deepAt, w.deepFinger, w.deepPart, Steps(w).c_str());
    }
    {
        Player p = PlayerOf(2);
        p.world.of = {kWall, Half(0, 0.14f, 0, 0, -1, 0)};
        RealHand r;
        Relaxed(r);
        Aim(r, 15.0f, 0.0f, 0.05f);
        r.palm[1] = -0.10f, r.palm[2] = -0.2f;
        Watch w;
        Frame f;
        float at[3] = {0, -0.10f, 0.01f};
        Straight(p, r, at, 0.4f, w, f);
        Hold(p, r, 0.3f, w, f);
        at[1] = 0.05f;
        Straight(p, r, at, 0.25f, w, f);
        Hold(p, r, 0.4f, w, f);
        float c[3];
        solid::Place(f.glove, p.skin->centre, c);
        Report("S3", "along a wall into an inside corner: the fingers never in the other wall", w.deepest <= 0.003f && Even(w) && w.last.palm < 0.003f, "the palm %.2f mm off its wall, held back %.1f cm, %.2f mm in; %s", w.last.palm * 1000,
               (at[1] - c[1]) * 100, w.deepest * 1000, Steps(w).c_str());
    }
}

struct Other {
    const char *id, *what;
    std::vector<Shape> of;
    RealHand from, to;
    float curl = 0.0f;
    int straight = -1;
    float fingersOff = 0.0f, palmOff = 0.0f;  // at most this far off (0: not asked)
    float in = kDeepest;                      // ... and in
};
RealHand HandAt(float x, float y, float z, float fx, float fy, float fz, float ux, float uy, float uz) {
    RealHand r;
    r.palm[0] = x, r.palm[1] = y, r.palm[2] = z;
    r.facing[0] = fx, r.facing[1] = fy, r.facing[2] = fz;
    r.fingers[0] = ux, r.fingers[1] = uy, r.fingers[2] = uz;
    return r;
}
std::vector<Other> Others() {
    std::vector<Other> all;
    const auto add = [&](const char* id, const char* what, std::vector<Shape> of, RealHand from, RealHand to, float palmOff = 0.0f, float fingersOff = 0.0f) -> Other& {
        Other o;
        o.id = id, o.what = what, o.of = of, o.from = from, o.to = to, o.palmOff = palmOff, o.fingersOff = fingersOff;
        all.push_back(o);
        return all.back();
    };
    add("E1", "over a desk's edge", {BoxAt(0, -0.03f, -0.5f, 0.6f, 0.03f, 0.5f)}, HandAt(0, 0.15f, -0.05f, 0, -1, 0.15f, 0.1f, 0.1f, 1), HandAt(0, -0.004f, -0.05f, 0, -1, 0.15f, 0.1f, 0.1f, 1), kRests, 0.0035f);
    add("E2", "on a thick pipe", {Pipe(0, 0, 0.09f, 0, 1, 0, 0.09f)}, HandAt(0, 0, -0.2f, 0.1f, -0.1f, 0.98f, 1, 0.1f, 0), HandAt(0, 0, 0.005f, 0.1f, -0.1f, 0.98f, 1, 0.1f, 0), 0.0022f, 0.0035f);
    add("E3", "on a car's bonnet", {Ball(0.05f, -0.8f, 0.1f, 0.8f)}, HandAt(0, 0.15f, 0, 0.05f, -0.95f, 0.25f, 0.2f, 0.25f, 1), HandAt(0, -0.01f, 0, 0.05f, -0.95f, 0.25f, 0.2f, 0.25f, 1), 0.002f, 0.003f)
        .of[0]
        .what = ground::kMoving;
    add("E4", "on a slope of 30 degrees", {Half(0, 0, 0, 0, 0.866f, -0.5f)}, HandAt(0, 0.2f, 0, 0, -1, 0.1f, 0, 0.1f, 1), HandAt(0, -0.005f, 0, 0, -1, 0.1f, 0, 0.1f, 1), kRests, 0.003f);
    add("E5", "on uneven triangles", {RoughWall(0, 0.004f)}, HandAt(0.03f, 0.05f, -0.2f, 0.1f, -0.2f, 1, 0, 1, 0.2f), HandAt(0.03f, 0.05f, 0.01f, 0.1f, -0.2f, 1, 0, 1, 0.2f), 0.002f, 0.0045f);
    add("E6", "on a car's wing", {Pipe(0, -0.35f, 0.05f, 1, 0, 0.1f, 0.35f)}, HandAt(0, 0.15f, 0, 0.05f, -0.97f, 0.15f, 0.1f, 0.1f, 1), HandAt(0, -0.006f, 0, 0.05f, -0.97f, 0.15f, 0.1f, 0.1f, 1), 0.0025f, 0.0037f)
        .of[0]
        .what = ground::kMoving;
    add("E7", "on a car's door, the fingers over the window opening's edge", {BoxAt(0, -0.40f, 0.03f, 0.6f, 0.42f, 0.03f)}, HandAt(0, -0.045f, -0.2f, 0.1f, -0.2f, 0.95f, -0.1f, 1, 0.2f), HandAt(0, -0.045f, 0.003f, 0.1f, -0.2f, 0.95f, -0.1f, 1, 0.2f), kRests)
        .of[0]
        .what = ground::kMoving;
    add("E8", "on a sandbag", {Pipe(0, -0.11f, 0, 1, 0, 0, 0.11f)}, HandAt(0, 0.15f, 0, 0.05f, -0.97f, 0.15f, 0.1f, 0.1f, 1), HandAt(0, -0.004f, 0, 0.05f, -0.97f, 0.15f, 0.1f, 0.1f, 1), 0.0022f, SlidesNow() ? 0.0045f : 0.004f);
    add("E9", "on a cardboard box, across its edge", {BoxAt(0, -0.2f, -0.1f, 0.2f, 0.2f, 0.2f, 0.5f)}, HandAt(0, 0.15f, 0, 0, -1, 0.1f, 0.1f, 0.1f, 1), HandAt(0, -0.004f, 0, 0, -1, 0.1f, 0.1f, 0.1f, 1), kRests);
    add("E10", "on a metal shelf's board, over its front", {BoxAt(0, -0.012f, -0.2f, 0.5f, 0.012f, 0.24f)}, HandAt(0, 0.15f, -0.03f, 0, -1, 0.1f, 0.1f, 0.1f, 1), HandAt(0, -0.004f, -0.03f, 0, -1, 0.1f, 0.1f, 0.1f, 1), kRests);
    add("F1", "a fist on its knuckles", {kWall}, HandAt(0, 0, -0.26f, 0.3f, -0.95f, 0, 0.05f, 0.05f, 1), HandAt(0, 0, -0.045f, 0.3f, -0.95f, 0, 0.05f, 0.05f, 1)).curl = 1.0f;
    {
        Other& o = add("F2", "a finger pointed at it", {kWall}, HandAt(0, 0, -0.28f, 0.3f, -0.95f, 0.1f, 0.05f, 0.1f, 1), HandAt(0, 0, -0.12f, 0.3f, -0.95f, 0.1f, 0.05f, 0.1f, 1));
        o.curl = 1.0f, o.straight = 1;
    }
    add("F3", "fingertips first", {kWall}, HandAt(0, 0, -0.26f, 0.1f, -0.97f, 0.1f, 0.05f, 0.12f, 1), HandAt(0, 0, -0.09f, 0.1f, -0.97f, 0.1f, 0.05f, 0.12f, 1));
    add("F4", "the back of the hand", {kWall}, HandAt(0, 0, -0.2f, 0.1f, 0.1f, -1, 0.1f, 1, 0.1f), HandAt(0, 0, 0.0f, 0.1f, 0.1f, -1, 0.1f, 1, 0.1f));
    add("F5", "fingertips brushing a door frame", {BoxAt(-0.20f, 0, 0.36f, 0.12f, 1.0f, 0.24f)}, HandAt(0, 0, -0.05f, -0.1f, -0.95f, 0, -1, 0.05f, 0), HandAt(0, 0, 0.10f, -0.1f, -0.95f, 0, -1, 0.05f, 0));
    // (Something this thin comes out only roughly: the rays that find it meet one point of it, a frame or more late. A finger can be as far in as it's thick for a few frames.)
    add("F6", "a thin post between the fingers, only roughly", {Pipe(0.0f, 0, 0.0f, 0, 1, 0, 0.012f)}, HandAt(0.0f, 0, -0.26f, 0.05f, -1, 0, 0, 0.05f, 1), HandAt(0.0f, 0, -0.09f, 0.05f, -1, 0, 0, 0.05f, 1)).in = 0.013f;
    return all;
}
// (A right hand's: all of it in the mirror.)
void Begin(const Other& o, Player& p, RealHand& r, float* to, float* away) {
    p.world.of = o.of;
    r = o.from;
    std::memcpy(to, o.to.palm, 12), std::memcpy(away, o.from.palm, 12);
    if (p.right) {
        for (Shape& s : p.world.of)
            s.at[0] = -s.at[0], s.n[0] = -s.n[0], s.yaw = -s.yaw;
        r.palm[0] = -r.palm[0], r.facing[0] = -r.facing[0], r.fingers[0] = -r.fingers[0], to[0] = -to[0], away[0] = -away[0];
    }
    Relaxed(r, o.curl, 0.0f, o.straight);
}
std::string g_only;
void Touches() {
    for (const Other& o : Others()) {
        if (g_only.size() > 1 && g_only != o.id)
            continue;
        float palm = 0, finger = 0, held = 0, changed = 0;
        int furthest = 0, by = 0;
        bool fine = true, back = true;
        Watch most;
        for (int which = 0; which < 6; ++which) {
            Player p = PlayerOf(which);
            RealHand r;
            float to[3], away[3];
            Begin(o, p, r, to, away);
            Watch w;
            Frame f;
            Hold(p, r, 0.1f, w, f);
            Straight(p, r, to, 0.35f, w, f);
            Hold(p, r, 0.6f, w, f);
            palm = std::fmax(palm, w.last.palm);
            for (int k = 0; k < 5; ++k)
                if (w.last.finger[k] > finger)
                    finger = w.last.finger[k], furthest = k;
            held = std::fmax(held, Length(p.hand.moved));
            for (int k = 1; k < 5; ++k)
                for (int d = 0; d < 3; ++d)
                    changed = std::fmax(changed, Between(w.drawnJoints.of[k][d], w.realJoints.of[k][d]));
            Straight(p, r, away, 0.5f, w, f);
            Hold(p, r, 0.3f, w, f);
            back = back && Bits(f, r);
            fine = fine && w.fine;
            if (w.deepest > most.deepest)
                most.deepest = w.deepest, most.deepAt = w.deepAt, most.deepFinger = w.deepFinger, most.deepPart = w.deepPart, by = which;
            if (w.step > most.step)
                most.step = w.step, most.stepAt = w.stepAt;
            if (w.turn > most.turn)
                most.turn = w.turn, most.turnAt = w.turnAt;
            if (w.joint > most.joint)
                most.joint = w.joint, most.jointAt = w.jointAt, most.jointOf = w.jointOf;
        }
        const bool pass = fine && back && most.deepest <= o.in && Even(most) && (o.palmOff == 0.0f || palm <= o.palmOff) && (o.fingersOff == 0.0f || finger <= o.fingersOff) &&
                          (o.curl < 1.0f || o.straight >= 0 || changed < 3.0f);
        Report(o.id, o.what, pass, "%.2f mm in (hand %d, frame %d, finger %d part %d), the palm %.1f mm off, the furthest finger %.1f (%d), moved %.1f cm, joints changed %.0f deg; %s%s", most.deepest * 1000, by, most.deepAt,
               most.deepFinger, most.deepPart, palm * 1000, finger * 1000, furthest, held * 100, changed, Steps(most).c_str(), back ? "" : "; NOT the tracked hand after");
    }
}

void Leaving() {
    {
        // A gate shut on the wall; then pulled away.
        Player p = PlayerOf(0);
        p.world.of = {kWall};
        RealHand r;
        Relaxed(r);
        Aim(r, 30.0f, 0.5f, 0.0f);
        r.palm[2] = -0.2f;
        Watch w;
        Frame f;
        const float at[3] = {0, 0, 0.02f};
        Straight(p, r, at, 0.4f, w, f);
        Hold(p, r, 0.4f, w, f);
        p.open = false;
        int n = 0;
        for (; (n == 0 || !Bits(f, r)) && n < 100; ++n)
            Hold(p, r, p.dt, w, f, false);
        const float shut = static_cast<float>(n) * p.dt;
        p.open = true;
        Hold(p, r, 0.4f, w, f, false);
        const bool again = f.out.set && w.last.palm < kRests;
        Report("O1", "a gate shut (walking off, a scene): eased out in about a tenth of a second, and in again after", shut >= 0.06f && shut <= 0.16f && again && Even(w), "%.3f s; back %d; %s", shut, again, Steps(w).c_str());
        float gone = -1.0f, off = 0.0f, t = 0.0f;
        while (r.palm[2] > -0.35f) {
            const float to[3] = {0, 0, r.palm[2] - 1.0f * p.dt};
            One(p, r, to, w, f);
            t += p.dt;
            if (gone < 0.0f && Bits(f, r))
                gone = t, off = -r.palm[2];
        }
        Report("O2", "pulled away at 1 m/s: the tracked hand", gone > 0.0f && off <= 0.20f && Even(w), "%.2f s after, %.0f cm off; %s", gone, off * 100, Steps(w).c_str());
    }
    {
        // The grip squeezed on the wall: the fingers go with the real ones at once.
        Player p = PlayerOf(1);
        p.world.of = {kWall};
        RealHand r;
        Relaxed(r);
        Aim(r, 10.0f, 0.0f, 0.0f);
        r.palm[2] = -0.2f;
        Watch w;
        Frame f;
        const float at[3] = {0, 0, 0.005f};
        Straight(p, r, at, 0.4f, w, f);
        Hold(p, r, 0.3f, w, f);
        float worst = 0.0f;
        for (int i = 1; i <= 40; ++i) {
            Relaxed(r, std::fmin(static_cast<float>(i) / 12.0f, 1.0f));
            One(p, r, at, w, f);
            if (i > 20)
                for (int k = 1; k < 5; ++k)
                    worst = std::fmax(worst, std::fabs(palmflat::BendOf(w.drawnJoints, k) - palmflat::BendOf(w.realJoints, k)));
        }
        Report("O3", "a fist made on the wall: the fingers' own, a quarter second on", worst < 25.0f && w.deepest <= 0.0025f && Even(w), "%.0f degrees of a finger's bend left at the most, %.2f mm in; %s", worst, w.deepest * 1000,
               Steps(w).c_str());
    }
    // (The ball of the thumb's 1.2 mm in as on anything; the rest is the door's speed told a frame or two late while it's still getting faster.)
    // A door swung slowly at the hand takes it along; a car driving at it doesn't.
    for (const float v : {0.25f, 3.0f}) {
        Player p = PlayerOf(0);
        Shape door = kWall;
        door.what = ground::kMoving, door.entity = 9;
        p.world.of = {door};
        RealHand r;
        Relaxed(r);
        Aim(r, 10.0f, 0.0f, 0.0f);
        r.palm[2] = -0.2f;
        Watch w;
        Frame f;
        const float at[3] = {0, 0, 0.0f};
        Straight(p, r, at, 0.4f, w, f);
        Hold(p, r, 0.3f, w, f);
        const float before = w.last.palm;
        Watch m;
        // (Up to its speed over a fifth of a second.)
        float gone = 0.0f, speed = 0.0f;
        for (int i = 0; i < static_cast<int>((v < 1.0f ? 0.45f : 0.3f) / p.dt); ++i) {
            speed = std::fmin(speed + v / 0.2f * p.dt, v);
            gone += speed * p.dt;
            p.world.of[0].velocity[2] = -speed;
            p.world.of[0].at[2] = speed * p.world.seconds - gone;
            One(p, r, at, m, f);
        }
        float c[3];
        solid::Place(f.glove, p.skin->centre, c);
        if (v < 1.0f) {
            Report("O4", "a door swung at it at 0.25 m/s: taken along, never through", before < 0.001f && m.deepest <= 0.005f && m.last.deepest <= 0.0035f && f.out.set && Even(m), "%.1f cm along, %.2f mm in at the most, %.2f once it goes evenly; %s", -c[2] * 100, m.deepest * 1000, m.last.deepest * 1000,
                   Steps(m).c_str());
        } else {
            Hold(p, r, 0.3f, m, f, false);
            Report("O5", "a car driving at it at 3 m/s: let go of", Bits(f, r) && m.fine, "the tracked hand %d; %s", Bits(f, r), Steps(m).c_str());
        }
    }
}

// The hand relaxed (or closed by curl) with its thumb folded so far, as its stick folds it.
void Thumbed(RealHand& r, float curl, float thumb) {
    handpose::Fingers f;
    for (float& c : f.curl)
        c = curl;
    f.thumb = thumb, f.spread = 0.7f;
    handpose::Pose(f, 1.0f, r.bones);
}
void ThumbOnStick() {
    Most without, with, deep, closing, closingWithout;
    float fist = 0.0f, was = 0.0f;
    bool even = true, laid = true;
    int runs = 0;
    for (int which = 0; which < 6; ++which)
        for (const bool floor : {false, true}) {
            char where[64];
            std::snprintf(where, sizeof(where), " (skin %d, %s", which, floor ? "the floor, crawling" : "a wall");
            for (const bool lies : {false, true}) {
                // Two hands alike, one's thumb up, the other's on its stick from before it lands, off and on it after.
                Player p[2];
                RealHand r[2];
                Watch w[2];
                Frame f[2];
                for (int k = 0; k < 2; ++k) {
                    p[k] = PlayerOf(which);
                    p[k].world.of = {floor ? Half(0, 0, 0, 0, 1, 0) : kWall};
                    p[k].thumbLies = lies;
                    r[k] = RealHand{};
                    Thumbed(r[k], 0.0f, k ? 0.6f : 0.0f);
                    if (floor)
                        r[k].facing[0] = 0.0f, r[k].facing[1] = -1.0f, r[k].facing[2] = 0.0f, r[k].fingers[0] = 0.0f, r[k].fingers[1] = 0.0f, r[k].fingers[2] = 1.0f, r[k].palm[1] = 0.2f, p[k].shoulder[1] = 0.35f;
                    else
                        Aim(r[k], 10.0f, 0.0f, 0.0f), r[k].palm[2] = -0.2f;
                    const float at[3] = {0, floor ? 0.005f : 0.0f, floor ? 0.0f : -0.005f};
                    Straight(p[k], r[k], at, 0.4f, w[k], f[k]);
                    Hold(p[k], r[k], 0.4f, w[k], f[k]);
                }
                laid = laid && f[0].out.set && f[1].out.set;
                for (int i = 0; i < 144; ++i) {
                    // (The thumb eased as hands.cpp does; crawling along the floor.)
                    was += ((i / 24 % 2 ? 1.0f : 0.0f) - was) * 0.35f;
                    for (int k = 0; k < 2; ++k) {
                        if (k)
                            Thumbed(r[k], 0.0f, was * 0.6f);
                        const float at[3] = {r[k].palm[0], r[k].palm[1], r[k].palm[2] + (floor ? 0.5f * p[k].dt : 0.0f)};
                        One(p[k], r[k], at, w[k], f[k]);
                    }
                    float apart = 0.0f;
                    for (int d = 0; d < 3; ++d)
                        apart = std::fmax(apart, Between(w[0].drawnJoints.of[0][d], w[1].drawnJoints.of[0][d]));
                    (lies ? with : without).Of(apart, where, i);
                }
                if (lies)
                    even = even && Even(w[1]), ++runs, deep.Of(w[1].deepest, where, w[1].deepAt);
                // Closed into a fist on it: the thumb's own again.
                for (int i = 1; i <= 40; ++i) {
                    const float c = std::fmin(static_cast<float>(i) / 12.0f, 1.0f);
                    Thumbed(r[1], c, 0.6f + 0.4f * c);
                    const float at[3] = {r[1].palm[0], r[1].palm[1], r[1].palm[2]};
                    One(p[1], r[1], at, w[1], f[1]);
                }
                // (... as the hand whose thumb was up, closed into the same fist without the word, goes.)
                for (int i = 1; !lies && i <= 40; ++i) {
                    const float c = std::fmin(static_cast<float>(i) / 12.0f, 1.0f);
                    Thumbed(r[0], c, c);
                    const float at[3] = {r[0].palm[0], r[0].palm[1], r[0].palm[2]};
                    One(p[0], r[0], at, w[0], f[0]);
                }
                if (!lies)
                    closingWithout.Of(w[0].deepest, where, w[0].deepAt);
                (lies ? closing : closingWithout).Of(w[1].deepest, where, w[1].deepAt);
                if (lies)
                    fist = std::fmax(fist, std::fabs(palmflat::BendOf(w[1].drawnJoints, 0) - palmflat::BendOf(w[1].realJoints, 0))), even = even && Even(w[1]);
            }
        }
    Report("U1", "a thumb on its stick, on and off it: it lies as the other hand's does", laid && with.is <= 0.5f && without.is > 10.0f && even, "%.2f degrees apart at the most%s, %d runs (without the word %.0f%s)", with.is, with.where, runs, without.is, without.where);
    Report("U2", "... never deeper in than any; a fist made there closes its own, the hand no deeper than one whose thumb was up", deep.is <= kDeepest && closing.is <= closingWithout.is && fist < 25.0f,
           "%.2f mm%s; while it closes %.2f mm%s, without the word %.2f%s; %.0f degrees of its bend left", deep.is * 1000, deep.where, closing.is * 1000, closing.where, closingWithout.is * 1000, closingWithout.where, fist);
}

void Arm() {
    float brought = 0.0f, most = 0.0f, apart = 0.0f, longer = 0.0f;
    const float whole = solid::Apart(armik::kWrist, armik::kElbow);
    int looked = 0;
    int clamped = 0, runs = 0, less = 0;
    char where[160] = "";
    for (const int tilt : {0, 20, 40, 55})
        for (int side = 0; side < 8; ++side)
            for (const float up : {-0.25f, 0.0f, 0.25f})
                for (const float out : {0.25f, 0.42f}) {
                    Player p = PlayerOf(0);
                    p.world.of = {kWall};
                    p.shoulder[0] = 0.05f, p.shoulder[1] = up, p.shoulder[2] = -out;
                    RealHand r;
                    Relaxed(r);
                    Aim(r, static_cast<float>(tilt), 0.7854f * static_cast<float>(side), 0.0f);
                    r.palm[2] = -0.2f;
                    Watch w;
                    Frame f;
                    // (All the way there, on it, and back: the hand's wrist at the forearm's end, the forearm as long as it is.)
                    armik::Params params;
                    armik::State a, b, way;
                    const auto look = [&] {
                        const float sideways[3] = {-1, 0, 0}, upwards[3] = {0, 1, 0}, back[3] = {0, 0, -1};
                        armik::Result x;
                        armik::Solve(f.glove, f.in.shoulder, sideways, upwards, back, false, params, way, x);
                        float hand[3], end[3], elbow[3];
                        solid::Place(f.glove, armik::kWrist, hand);
                        for (int k = 0; k < 3; ++k)
                            solid::Place(x.frame[k], armik::kWrist, end), apart = std::fmax(apart, solid::Apart(hand, end));
                        solid::Place(x.frame[0], armik::kElbow, elbow);
                        longer = std::fmax(longer, std::fabs(solid::Apart(elbow, hand) - whole));
                        ++looked;
                    };
                    for (int i = 1; i <= 8; ++i) {
                        const float on[3] = {0, 0, -0.2f + 0.215f * static_cast<float>(i) / 8.0f};
                        Straight(p, r, on, 0.0625f, w, f), look();
                    }
                    Hold(p, r, 0.4f, w, f), look();
                    armik::Result real, drawn;
                    const float sideways[3] = {-1, 0, 0}, upwards[3] = {0, 1, 0}, back[3] = {0, 0, -1};
                    for (int i = 0; i < 30; ++i) {
                        armik::Solve(f.in.glove, f.in.shoulder, sideways, upwards, back, false, params, a, real);
                        armik::Solve(f.glove, f.in.shoulder, sideways, upwards, back, false, params, b, drawn);
                    }
                    ++runs;
                    clamped += drawn.clamped && !real.clamped;
                    less += p.hand.wrist < 0.99f;
                    const float was = solid::Apart(real.shoulder, f.in.shoulder), is = solid::Apart(drawn.shoulder, f.in.shoulder);
                    most = std::fmax(most, is);
                    if (is - was > brought)
                        brought = is - was, std::snprintf(where, sizeof(where), " (%d deg off, side %d, the shoulder %.2f up, %.2f back; %.1f cm for the real hand)", tilt, side, up, out, was * 100);
                }
    Report("A1", "the shoulder brought no more than 5 cm further along than the real hand brings it", brought <= 0.05f, "%.1f cm%s; at its range's end for %d of %d that weren't; %d laid less for the arm's sake; %.1f cm at the most in all",
           brought * 100, where, clamped, runs, less, most * 100);
    Report("A2", "the hand and the forearm meet at the wrist, all the way there and on it; the forearm as long as it is", apart < 0.0002f && longer < 0.0002f, "%.3f mm apart, %.3f mm longer or shorter at the most, looked at %d times", apart * 1000, longer * 1000, looked);
}

void Tap() {
    bool grows = true;
    for (float v = 0.0f; v < 2.0f; v += 0.05f)
        grows = grows && palmflat::Tap(v + 0.05f) >= palmflat::Tap(v);
    Report("K2", "the tap by how fast it came", grows && palmflat::Tap(0.0f) == 0.15f && std::fabs(palmflat::Tap(3.0f) - 0.4f) < 1e-6f, "%.2f at rest, %.2f at half a metre a second, %.2f fast", palmflat::Tap(0), palmflat::Tap(0.5f),
           palmflat::Tap(3));
    // Slid and trembling on a wall: no second one; lifted off and put back: one more.
    Player p = PlayerOf(0);
    p.world.of = {RoughWall(0, 0.003f)};
    RealHand r;
    Relaxed(r);
    Aim(r, 10.0f, 0.0f, 0.0f);
    r.palm[2] = -0.2f;
    Watch w;
    Frame f;
    float at[3] = {0, 0, 0.0f};
    Straight(p, r, at, 0.6f, w, f);
    const float speed = w.landSpeed;
    Hold(p, r, 0.3f, w, f);
    for (int i = 0; i < 200; ++i) {
        at[0] += 0.3f * p.dt, at[2] = 0.004f * std::sin(static_cast<float>(i) * 0.7f);
        One(p, r, at, w, f);
    }
    const int one = w.landed;
    float off[3] = {at[0], 0, -0.12f};
    Straight(p, r, off, 0.4f, w, f);
    off[2] = 0.0f;
    Straight(p, r, off, 0.4f, w, f);
    Hold(p, r, 0.2f, w, f);
    Report("K3", "one tap a landing, none while sliding", one == 1 && w.landed == 2 && std::fabs(speed - 0.6f) < 0.2f, "%d after sliding over uneven triangles, %d after it was lifted and put back; it came at %.2f m/s (0.60)", one, w.landed,
           speed);
}

void Bad() {
    Player p = PlayerOf(0);
    p.world.of = {kWall};
    RealHand r;
    Relaxed(r);
    r.palm[2] = -0.2f;
    Watch w;
    Frame f;
    const float at[3] = {0, 0, 0.01f};
    Straight(p, r, at, 0.4f, w, f);
    Hold(p, r, 0.3f, w, f);
    const float nan = std::nanf("");
    bool fine = true;
    RealHand bad = r;
    bad.palm[0] = nan;
    p.Go(bad, f);
    fine = fine && !f.out.set;
    bad = r, bad.bones[7][3] = nan;
    p.Go(bad, f);
    fine = fine && !f.out.set;
    bad = r, bad.velocity[1] = nan;
    p.Go(bad, f);
    fine = fine && (!f.out.set || solid::Fine(f.glove, 12));
    bad = r, bad.palm[0] += 3.0f;
    p.Go(bad, f);
    fine = fine && !f.out.set;
    Watch v;
    Hold(p, r, 0.4f, v, f);
    RealHand wide = r;  // (a wide old palm: not a hand it does anything with)
    handpose::Fingers old;
    handpose::Pose(old, 1.15f, wide.bones);
    p.Go(wide, f);
    const bool left = !f.out.set;
    Report("B1", "numbers that aren't, a jump, an old wide hand: the tracked hand, and well again after", fine && left && v.fine && v.last.palm < 0.001f, "%s, %s, %.2f mm off after", fine ? "yes" : "NO", left ? "left alone" : "TOUCHED",
           v.last.palm * 1000);
    Player q = PlayerOf(0);
    RealHand s;
    Relaxed(s);
    Watch u;
    Hold(q, s, 0.5f, u, f);
    Report("B2", "nothing anywhere: the tracked hand to the bit", Bits(f, s) && u.fine, "%d frames", u.frames);
}

// ---- Slid along what isn't one whole wall: seams, steps, other walls, a car's curves; and a frame that takes far too long ----
struct Slid {
    float deep = 0.0f, off = 0.0f, turned = 0.0f;
    float wanders = 0.0f;  // the drawn palm's middle, off the face: how far between its nearest and its furthest in one go
    int over = 0, frames = 0;  // (over: frames more than 5 mm in it)
    char where[96] = "";
};
// All six hands along x at a speed, from a way along it: to is where the real palm is there (the world); before, brought to the first place out of the air (back) and rested there; after, held.
template <class ToWorld, class ToReal, class At>
void SlideAll(Slid& o, const char* what, float from, float till, float speed, const float* back, ToWorld world, ToReal real, At at, float held = 0.0f) {
    for (int which = 0; which < 6; ++which) {
        Player p = PlayerOf(which);
        world(p);
        RealHand r;
        Relaxed(r);
        real(r);
        Frame f;
        float first[3], low = FLT_MAX, high = -FLT_MAX;
        at(from, first);
        const auto go = [&](const float* to, bool look) {
            GoTo(r, to, p.dt);
            palmflat::Joints a, b;
            palmflat::ReadJoints(f.bones, a);
            p.Go(r, f);
            palmflat::ReadJoints(f.bones, b);
            const Close c = CloseOf(p.world, *p.skin, f.glove, f.bones);
            if (look && g_trace && std::getenv("ONLY") && std::strstr(what, std::getenv("ONLY")) && which == std::atoi(std::getenv("HAND") ? std::getenv("HAND") : "0")) {
                float at_[3];
                solid::Place(f.glove, p.skin->centre, at_);
                std::printf("  real %.3f %.3f %.3f drawn %.3f %.3f %.3f %s h %.1f lay %.2f in %.1f mm (%d %d) palm %.1f out %.1f\n", to[0], to[1], to[2], at_[0], at_[1], at_[2], p.hand.why, p.hand.height * 1000, p.hand.lay, c.deepest * 1000, c.worstFinger, c.worstPart, c.palm * 1000, p.hand.pushedBy * 1000);
                Slides(p, f);
            }
            if (look) {
                if (c.deepest > o.deep)
                    o.deep = c.deepest, std::snprintf(o.where, sizeof(o.where), " (%s, hand %d, at %.3f, finger %d part %d)", what, which, to[0], c.worstFinger, c.worstPart);
                o.off = std::fmax(o.off, c.palm), o.over += c.deepest > 0.005f, ++o.frames;
                float drawn[3];
                solid::Place(f.glove, p.skin->centre, drawn);
                const float up = Dot(drawn, back) / Length(back);
                low = std::fmin(low, up), high = std::fmax(high, up);
                o.wanders = std::fmax(o.wanders, high - low);
                for (int k = 1; k < 5; ++k)
                    for (int d = 0; d < 3; ++d)
                        o.turned = std::fmax(o.turned, palmflat::Degrees(b.of[k][d] * palmflat::Back(a.of[k][d])));
            }
        };
        for (int i = 0; i <= 40; ++i) {
            float to[3];
            for (int k = 0; k < 3; ++k)
                to[k] = first[k] + back[k] * (1.0f - static_cast<float>(i) / 40.0f);
            if (i == 0)
                std::memcpy(r.palm, to, 12);
            go(to, false);
        }
        for (int i = 0; i < 40; ++i)
            go(first, false);
        const float way = till > from ? 1.0f : -1.0f;
        float to[3] = {first[0], first[1], first[2]};
        for (float x = from; x * way < till * way; x += way * speed * p.dt)
            at(x, to), go(to, true);
        for (int i = 0; i < static_cast<int>(held / p.dt); ++i)
            go(to, true);
    }
}
const float kOut[3] = {0, 0, -0.1f}, kUpOut[3] = {0, 0.1f, 0};
void AcrossSeams() {
    for (const float gap : {0.0f, 0.005f}) {
        Slid o;
        for (const bool top : {false, true})
            for (const float way : {1.0f, -1.0f})
                for (const float speed : {0.12f, 0.3f, 1.0f})
                    for (const float in : {0.005f, 0.05f}) {
                        if (in > 0.01f && speed != 0.3f)
                            continue;
                        char what[48];
                        std::snprintf(what, sizeof(what), "%s, %.2f m/s, pressed %.0f mm", top ? "tops" : "walls", way * speed, in * 1000);
                        SlideAll(
                            o, what, -0.2f * way, 0.2f * way, speed, top ? kUpOut : kOut,
                            [&](Player& p) {
                                const float x = 0.5f + 0.5f * gap;
                                if (top) {
                                    p.world.of = {BoxAt(-x, -0.4f, 0, 0.5f, 0.4f, 0.5f), BoxAt(x, -0.4f, 0, 0.5f, 0.4f, 0.5f)};
                                    p.shoulder[1] = 0.45f, p.shoulder[2] = -0.2f;
                                } else {
                                    p.world.of = {BoxAt(-x, 0, 0.5f, 0.5f, 1, 0.5f), BoxAt(x, 0, 0.5f, 0.5f, 1, 0.5f)};
                                }
                            },
                            [&](RealHand& r) {
                                if (top)
                                    r.facing[1] = -1, r.facing[2] = 0, r.fingers[1] = 0, r.fingers[2] = 1;
                            },
                            [&](float x, float* to) { to[0] = x, to[1] = top ? -in : 0.0f, to[2] = top ? 0.0f : in; });
                    }
        Report(gap > 0.0f ? "J2" : "J1", gap > 0.0f ? "... with a gap of 5 mm between them" : "slid over the seam of two walls, two crates side by side: as if they were one, either way", o.deep <= kDeepest && o.off < kRests + 0.5f * gap && o.wanders < 0.001f,
               "%.2f mm in at the most%s, the palm %.2f mm off at the most and no more than %.2f mm nearer or further on the way, %d frames", o.deep * 1000, o.where, o.off * 1000, o.wanders * 1000, o.frames);
    }
}
void IntoCorners() {
    for (int side = 0; side < 3; ++side) {
        Slid o;
        for (const float left : {0.05f, 0.02f, 0.0f})
            for (const float in : {0.005f, 0.02f}) {
                char what[48];
                std::snprintf(what, sizeof(what), "real palm to %.0f mm, pressed %.0f mm", left * 1000, in * 1000);
                SlideAll(
                    o, what, 0.0f, 0.3f - left, 0.3f, kOut,
                    [&](Player& p) { p.world.of = {kWall, side == 0 ? Half(0.3f, 0, 0, -1, 0, 0) : side == 1 ? Half(-0.3f, 0, 0, 1, 0, 0) : Half(0, 0.3f, 0, 0, -1, 0)}; }, [](RealHand&) {},
                    [&](float x, float* to) { to[0] = side == 0 ? x : side == 1 ? -x : 0.0f, to[1] = side == 2 ? x : 0.0f, to[2] = in; }, 0.5f);
            }
        static constexpr const char* kSay[3] = {"slid sideways into another wall, 5, 2 and 0 cm from the real palm: held beside it, on its own", "... to the other side", "... its fingers first"};
        Report(side == 0 ? "N1" : side == 1 ? "N2" : "N3", kSay[side], o.deep <= kDeepest && o.off < kRests && o.turned <= kTurn, "%.2f mm in at the most%s, the palm %.2f mm off its wall at the most, %d frames", o.deep * 1000, o.where, o.off * 1000, o.frames);
    }
    // What the solid world alone would hold it off by: along the face that stays, out of the face this has its own.
    Player p = PlayerOf(0);
    p.world.of = {kWall};
    RealHand r;
    Relaxed(r);
    r.palm[2] = -0.1f;
    Watch w;
    Frame f;
    const float to[3] = {0, 0, 0.01f};
    Straight(p, r, to, 0.4f, w, f);
    Hold(p, r, 0.4f, w, f);
    float at[3], then[3];
    solid::Place(f.glove, p.skin->centre, at);
    p.plain[0] = -0.03f, p.plain[2] = -0.01f, p.beside = true;
    Hold(p, r, 0.4f, w, f);
    solid::Place(f.glove, p.skin->centre, then);
    Report("N4", "the solid world holding it 3 cm to one side: laid there", std::fabs(at[0] - then[0] - 0.03f) < 0.003f && std::fabs(at[2] - then[2]) < 0.001f && w.last.palm < kRests && w.deepest <= kDeepest, "%.1f mm aside, %.2f mm off, %.2f mm in",
           (at[0] - then[0]) * 1000, w.last.palm * 1000, w.deepest * 1000);
}
void OverSteps() {
    for (const bool moves : {false, true})
        for (const bool up : {false, true}) {
            Slid slow, fast;
            for (const float high : {0.01f, 0.02f, 0.04f})
                for (const float speed : {0.3f, 0.8f}) {
                    char what[48];
                    std::snprintf(what, sizeof(what), "%.0f mm, %.1f m/s", high * 1000, speed);
                    const float way = up ? -1.0f : 1.0f, z = up ? high + 0.005f : 0.01f;
                    SlideAll(
                        speed < 0.5f ? slow : fast, what, -0.25f * way, 0.25f * way, speed, kOut,
                        [&](Player& p) {
                            p.world.of = {BoxAt(-0.5f, 0, 0.5f, 0.5f, 1, 0.5f), BoxAt(0, 0, 0.5f + high, 1, 1, 0.5f)};
                            for (Shape& o : p.world.of)
                                o.entity = 9, o.what = moves ? ground::kMoving : o.what;
                        },
                        [](RealHand& r) { r.fingers[0] = 0, r.fingers[1] = 1; }, [&](float x, float* to) { to[0] = x, to[1] = 0.0f, to[2] = z; });
                }
            // (Over an edge up at 0.8 m/s, a centimetre a frame, a finger can't lift out of it within the frame.)
            Report(up ? "G2" : "G1", up ? (moves ? "... up, a parked car's" : "... up") : moves ? "slid down over a step of 1, 2, 4 cm, a parked car's" : "slid down over a step of 1, 2, 4 cm in a wall", slow.deep <= 0.003f && fast.deep <= (up ? 0.007f : 0.0025f) && slow.over == 0 && fast.over <= 2,
                   "%.2f mm in at the most%s; at 0.8 m/s %.2f mm%s, %d of %d frames over 5 mm", slow.deep * 1000, slow.where, fast.deep * 1000, fast.where, fast.over, fast.frames);
        }
    for (const bool moves : {false, true}) {
        Slid o;
        for (const float round : {0.8f, 0.35f, 0.2f})
            for (const float speed : {0.3f, 0.8f}) {
                char what[48];
                std::snprintf(what, sizeof(what), "round by %.2f m, %.1f m/s", round, speed);
                const float far_ = std::fmin(0.6f * round, 0.25f);
                SlideAll(
                    o, what, -far_, far_, speed, kUpOut,
                    [&](Player& p) {
                        Shape a = Pipe(0, -round, 0, 0, 0, 1, round);
                        a.entity = 9, a.what = moves ? ground::kMoving : a.what;
                        p.world.of = {a};
                        p.shoulder[1] = 0.4f, p.shoulder[2] = -0.3f;
                    },
                    [](RealHand& r) { r.facing[1] = -1, r.facing[2] = 0.1f, r.fingers[1] = 0.1f, r.fingers[2] = 1; }, [&](float x, float* to) { to[0] = x, to[1] = std::sqrt(round * round - x * x) - round - 0.01f, to[2] = 0.0f; });
            }
        Report(moves ? "G4" : "G3", moves ? "... a parked car's: the same, no speed made up of its curve" : "slid over something round", o.deep <= (SlidesNow() ? 0.0035f : 0.0025f), "%.2f mm in at the most%s, %d frames", o.deep * 1000, o.where, o.frames);
    }
}
void LongFrames() {
    for (const bool desk : {false, true}) {
        float deep = 0.0f, bend = 0.0f;
        for (const int ms : {120, 300, 500})
            for (int which = 0; which < 6; ++which) {
                Player p = PlayerOf(which);
                p.world.of = {desk ? BoxAt(0, -0.03f, -0.5f, 0.6f, 0.03f, 0.5f) : Half(0, 0, 0, 0, 1, 0)};
                p.shoulder[1] = 0.4f, p.shoulder[2] = -0.3f;
                RealHand r;
                Relaxed(r);
                r.facing[1] = -1, r.facing[2] = 0.15f, r.fingers[1] = 0.1f, r.fingers[2] = 1, r.palm[1] = 0.15f, r.palm[2] = -0.05f;
                Watch w;
                Frame f;
                const float to[3] = {0, -0.02f, -0.05f};
                Straight(p, r, to, 0.3f, w, f);
                Hold(p, r, 0.8f, w, f);
                // (Its own two rays as old as solid.h's Renewed leaves them.)
                for (solid::Ray& s : p.seen)
                    s.at += ms - 50;
                for (auto& c : p.flying)
                    c.at += c.solidRay >= 0 ? ms - 50 : 0;
                p.dt = static_cast<float>(ms) / 1000.0f;
                for (int i = 0; i < 40; ++i, p.dt = 1.0f / 72.0f) {
                    palmflat::Joints a, b;
                    palmflat::ReadJoints(f.bones, a);
                    One(p, r, to, w, f);
                    palmflat::ReadJoints(f.bones, b);
                    for (int k = 1; k < 5; ++k)
                        for (int d = 0; d < 3; ++d)
                            bend = std::fmax(bend, palmflat::Degrees(b.of[k][d] * palmflat::Back(a.of[k][d])));
                    deep = std::fmax(deep, w.last.deepest);
                }
            }
        Report(desk ? "H2" : "H1", desk ? "... its fingers over a desk's edge" : "still on a floor, a frame of 120, 300, 500 ms: as if there had been none", deep <= kDeepest && bend < 1.0f, "a joint turns %.1f degrees in a frame at the most, %.2f mm in", bend, deep * 1000);
    }
}

void Costs() {
    struct Row {
        const char* what;
        std::vector<Shape> of;
        float z, tilt;
        double most;  // microseconds a hand
    };
    const Row rows[] = {{"nothing near", {}, 0, 0, 20.0}, {"on a wall", {kWall}, 0.01f, 20, 75.0}, {"on uneven triangles", {RoughWall(0, 0.004f)}, 0.01f, 20, 90.0}, {"fingertips pushed at a wall", {kWall}, -0.06f, 88, 75.0}};
    for (const Row& row : rows) {
        double best = 1e9;
        for (int go = 0; go < 5; ++go) {
            Player p = PlayerOf(0);
            p.world.of = row.of;
            RealHand r;
            Relaxed(r);
            Aim(r, row.tilt, 3.14159f, 0.0f);
            r.palm[2] = -0.25f;
            Watch w;
            Frame f;
            const float at[3] = {0, 0, row.z};
            Straight(p, r, at, 0.5f, w, f);
            Hold(p, r, 0.2f, w, f);
            p.clock = Now;
            // (Batches short enough to run through on a busy machine: the best of them.)
            for (int i = 0; i < 60; ++i) {
                p.spent = 0, p.frames = 0;
                for (int k = 0; k < 8; ++k)
                    p.Go(r, f);
                best = std::fmin(best, p.spent / static_cast<double>(p.frames));
            }
        }
        const double most = row.most + (SlidesNow() ? 25.0 : 0.0);  // (palmslide.h's own share)
        Report("C1", row.what, best <= most, "%.1f us a hand a frame (%.0f the most asked)", best, most);
    }
    Player p = PlayerOf(1);
    p.world.of = {kWall};
    RealHand r;
    Relaxed(r);
    Aim(r, 20, 1, 0);
    r.palm[2] = -0.03f;
    int most = 0;
    bool fine = true;
    for (int i = 0; i < 300; ++i) {
        Frame f;
        p.Go(r, f);
        ground::Segment ask[ground::kFanMost];
        palmflat::Hand copy = p.hand;
        const int n = palmflat::Ask(copy, f.in, 1, ask, 0, ground::kFanMost, 3);
        most = std::max(most, n);
        for (int k = 0; k < n; ++k)
            fine = fine && solid::Fine(ask[k].from, 3) && solid::Fine(ask[k].to, 3) && solid::Apart(ask[k].from, ask[k].to) < 0.35f && solid::Apart(ask[k].from, ask[k].to) >= 0.02f && ask[k].tag >= palmflat::kFirstTag && ask[k].tag >= solid::kTags;
        palmflat::Hand full = p.hand;
        fine = fine && palmflat::Ask(full, f.in, 1, ask, ground::kFanMost, ground::kFanMost, 3) == ground::kFanMost;
    }
    Report("C2", "its rays: three a frame at the most, short, none past the fan's room", most == 3 && fine, "%d", most);
    {
        // (A ray under a centimetre has the whole fan refused, the gun's own rays with it: a fist pulled back, its fingers' rays ending where they begin.)
        float least = FLT_MAX;
        int asked = 0;
        for (const float curl : {0.0f, 0.5f, 1.0f})
            for (int way = 0; way < 26; ++way)
                for (const float speed : {0.5f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 4.0f}) {
                    Player q = PlayerOf(way % 6);
                    RealHand h;
                    Relaxed(h, curl);
                    Frame f;
                    q.Go(h, f);
                    float v[3] = {static_cast<float>((way + 1) % 3 - 1), static_cast<float>((way + 1) / 3 % 3 - 1), static_cast<float>((way + 1) / 9 % 3 - 1)};
                    if (palmflat::Unit(v) < 0.5f)
                        continue;
                    for (int i = 0; i < 3; ++i)
                        h.velocity[i] = v[i] * speed;
                    q.Go(h, f);
                    for (palmflat::Spot& s : q.hand.spot)
                        s.since = 60;
                    ground::Segment ask[palmflat::kPlaces];
                    const int n = palmflat::Ask(q.hand, f.in, q.right ? 1 : 0, ask, 0, palmflat::kPlaces, palmflat::kPlaces);
                    asked += n;
                    for (int k = 0; k < n; ++k)
                        least = std::fmin(least, solid::Apart(ask[k].from, ask[k].to));
                }
        Report("C3", "... none too short for the fan, any hand pulled any way", asked > 1000 && least >= 0.0199f, "the shortest %.1f cm of %d", least * 100, asked);
    }
    {
        // (Each some ten microseconds on the game's own thread.)
        const auto rays = [](bool wall, float speed, float from) {
            Player q = PlayerOf(0);
            if (wall)
                q.world.of = {kWall};
            RealHand h;
            Relaxed(h);
            Frame f;
            int sum = 0;
            for (int i = 0; i < 144; ++i) {
                const float to[3] = {speed * static_cast<float>(i) * q.dt, 0.0f, from};
                if (i == 0)
                    std::memcpy(h.palm, to, 12);
                GoTo(h, to, q.dt);
                q.Go(h, f);
                palmflat::Hand copy = q.hand;
                sum += i < 72 ? 0 : palmflat::Rays(copy, f.in, false);
            }
            return static_cast<float>(sum) / 72.0f;
        };
        const float still = rays(false, 0.0f, -0.5f), moved = rays(false, 1.0f, -0.5f), at = rays(true, 0.3f, 0.01f);
        Report("C4", "how many a frame: nothing near, still and moved; on a wall", still < 0.35f && moved <= 1.0f && at == 4.0f, "%.2f, %.2f; %.2f", still, moved, at);
    }
}

std::string ReadText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    const std::string s{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    std::string o;
    for (const char c : s)
        if (c != '\r')
            o += c;
    return o;
}
std::string Above() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string s = path;
    s.resize(s.find_last_of("\\/"));
    s.resize(s.find_last_of("\\/") + 1);
    return s;
}
void Words() {
    using palmflat::Read;
    using palmflat::Taken;
    const bool by = palmflat::kOnByDefault;
    const bool words = Read("").on == by && Read("solidhands 1\n").on == by && Read("a 1\npalmflat 1\nb 2").on && !Read("palmflat 1\npalmflat 0\n").on && Read("palmflat\n").on && Read("palmflat 1 log").log && !Read("palmflat 1").log &&
                       !Read("palmflat 0 log").on && Read("xpalmflat 1").on == by && Read("palmflatter 1").on == by && Taken("palmflat 1") && Taken("  palmflat") && !Taken("palmflatter 1") && !Taken("solidhands 1") && !Taken(nullptr);
    Report("W1", "weapon.txt \"palmflat 0/1 [log]\", its default without its line", words, "%s", words ? "as it should" : "NOT");
    const bool kept = !Read("palmflat 1\nsolidhands 0\n").on && Read("palmflat 1\nsolidhands 0\n").kept && !Read("solidhands 0\npalmflat 1").on && !Read("solidhands 0").on && Read("solidhands 0\nsolidhands 1\npalmflat 1").on && Read("palmflat 1\nsolidhands 1 0.1").on &&
                      Read("palmflat 1\nsolidgun 0").on && !Read("palmflat 0\nsolidhands 0").kept && Read("palmflat 1\n# solidhands 0").on;
    Report("W6", "\"solidhands 0\" leaves the free hands as tracked, by this too", kept, "%s", kept ? "as it should" : "NOT");
    std::string src = Above() + "src\\";
    std::string solidrun = ReadText(src + "solidrun.cpp");
    if (solidrun.empty())
        src = "src\\", solidrun = ReadText(src + "solidrun.cpp");
    const std::string hands = ReadText(src + "hands.cpp"), skin = ReadText(src + "skin.cpp"), run = ReadText(src + "palmflatrun.cpp");
    const auto order = [](const std::string& s, std::initializer_list<const char*> of) {
        size_t at = 0;
        for (const char* o : of) {
            at = s.find(o, at);
            if (at == std::string::npos)
                return false;
            at += std::strlen(o);
        }
        return true;
    };
    Report("W2", "solidrun.cpp: its rays after the solid world's, its hands after those, only with the word on",
           order(solidrun, {"if (palmflatrun::On())\n        g_world.asks = palmflatrun::Ask(g_world.ask, g_world.asks);", "ground::AskFan(g_world.ask", "|| palmflatrun::On()", "g_on.hands = g_on.hands || palmflatrun::On();",
                            "ground::FanBack(s_answer)", "palmflatrun::Answered(s_answer);", "solid::StepHand(", "if (palmflatrun::On())\n        palmflatrun::Hands(", "Send();"}),
           "read from %s", src.c_str());
    Report("W3", "hands.cpp: put where they lie after the solid world's own move, before the arms",
           order(hands, {"solidrun::Hands(in, moved, move, lift);", "if (palmflatrun::On())\n        palmflatrun::Put(t, g_leftAnchor);", "SolidHands(t, fromHead, toView,", "PlaceForearms(t, fromHead, toView,"}), "read");
    Report("W4", "skin.cpp: the word", order(skin, {"palmflatrun::ReadWords(\"\");", "palmflatrun::ReadWords(text);", "solidrun::ReadWords(text);", "if (palmflatrun::Taken(line)) {"}), "read");
    Report("W5", "a tap at a landing alone", run.find("input::Buzz(") != std::string::npos && run.find("input::Buzz(") == run.rfind("input::Buzz(") && order(run, {"if (g_out[s].landed) {", "input::Buzz(s, palmflat::Tap("}), "one call");
}

// The same poses by the hands' whole meshes.
void Meshes() {
    std::string build;
    for (const std::string& b : {Above() + "build", std::string("build"), Above() + "..\\..\\..\\build", std::string("..\\..\\..\\build")})
        if (std::ifstream(b + "\\mesh_13755_15051_vb0.bin", std::ios::binary)) {
            build = b;
            break;
        }
    if (build.empty()) {
        ++g_skipped;
        std::printf("skip  M1   no dumps of the hands under build (weapon.txt \"dump\")\n");
        return;
    }
    for (int which = 0; which < kHands; ++which) {
        HandMesh h;
        if (!LoadHandOf(build, build + "\\gamemesh\\arms1p_rus_mesh", which, h)) {
            ++g_skipped;
            std::printf("skip  M1   no mesh of %s\n", kHandName[which]);
            continue;
        }
        float deepest = 0, palm = 0, finger = 0;
        const char *deepIn = "", *palmIn = "", *fingerIn = "";
        for (const Other& o : Others()) {
            Player p = PlayerOf(which);
            RealHand r;
            float to[3], away[3];
            Begin(o, p, r, to, away);
            Watch w;
            Frame f;
            Straight(p, r, to, 0.35f, w, f);
            Hold(p, r, 0.6f, w, f);
            std::vector<float> at;
            PoseAll(h, f.bones, f.glove, at);
            float near_[6] = {1, 1, 1, 1, 1, 1};
            for (size_t i = 0; i < h.v.size(); ++i) {
                if (h.setOf[i] == 21)
                    continue;
                const float d = Off(p.world, &at[i * 3]);
                if (-d > deepest && o.in < 0.01f)  // (not the thin post's)
                    deepest = -d, deepIn = o.id;
                const int part = h.setOf[i] == 0 || (h.setOf[i] - 1) % 4 == 0 ? 0 : 1 + (h.setOf[i] - 1) / 4;
                near_[part] = std::fmin(near_[part], d);
            }
            if (o.palmOff > 0.0f && near_[0] - o.palmOff > palm)
                palm = near_[0] - o.palmOff, palmIn = o.id;
            for (int k = 1; k < 6 && o.fingersOff > 0.0f; ++k)
                if (near_[k] - o.fingersOff > finger)
                    finger = near_[k] - o.fingersOff, fingerIn = o.id;
        }
        char what[96];
        std::snprintf(what, sizeof(what), "every vertex of %s in all of those poses", kHandName[which]);
        Report("M1", what, deepest <= 0.0022f && palm <= 0.0005f && finger <= 0.0005f, "%.2f mm in (%s); the palm %.2f mm further off than asked %s, a finger %.2f %s", deepest * 1000, deepIn, palm * 1000, palmIn, finger * 1000,
               fingerIn);
    }
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    bool both = true;  // as it slides along what it touches (palmslide.h), then as before that ("handslide 0")
    if (argc > 1 && std::string(argv[1]) == "old")
        SlidesNow() = false, both = false, --argc, ++argv;
    else if (argc > 1 && std::string(argv[1]) == "new")
        both = false, --argc, ++argv;
    const std::string of = argc > 1 ? argv[1] : "";
    g_trace = argc > 2;
    g_only = of.size() == 2 && of[1] >= '0' && of[1] <= '9' ? of : "";
    const bool bare = palmskinfile::Missing("palmflattest");  // (the words and the wiring alone then)
    const auto go = [&](const char* groups, void (*run)()) {
        if (bare && *groups != 'W')
            ++g_skipped;
        else if (of.empty() || of.find_first_of(groups) != std::string::npos)
            run();
    };
    for (int turn = 0; turn < (both ? 2 : 1); ++turn) {
    if (turn)
        SlidesNow() = false, std::printf("---- handslide 0\n");
    go("L", Land), go("P", Press), go("D", Floors), go("T", Still), go("S", Slide), go("EF", Touches), go("O", Leaving), go("U", ThumbOnStick), go("A", Arm), go("K", Tap), go("B", Bad), go("C", Costs);
    go("J", AcrossSeams), go("N", IntoCorners), go("G", OverSteps), go("H", LongFrames), go("Q", ThinWalls);
    go("M", Meshes);
    }
    go("W", Words);
    std::printf("palmflattest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
