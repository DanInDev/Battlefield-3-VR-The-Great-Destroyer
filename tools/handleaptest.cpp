// A free hand's glove never leaps (src/handleap.h, as src/collide.cpp and hands.cpp run it) and a magazine in a hand always drawn (src/magfollow.h), without
// the game: scripted hands through, into and off the guns' own collision shapes (build\guns\*.bin of the game's folder, only read), the left hand and the
// right (through the mirror, as hands.cpp's KeepOutOfGunRight has it), at 40, 72, 90 and 120 pictures a second. For each run, of the glove as it's drawn:
//   leap  the most it moves in a picture beyond the hand's own way (cm)
//   in    the deepest any of its spheres is in the gun in a picture; on what's left of its way round, looked at in every picture; and on the straight line
//         between two pictures, which cuts the corners of that way (nobody sees it: printed only) (mm)
//   time  from the picture it sets out to the one it's there (s), the pictures its way is looked for in with them
//   looks places of the gun's shape looked at in a picture for all of it (what it costs, the same on any machine); and its time (ms, printed only)
//   A     the hand goes through the gun and on, four ways: the glove goes back to it round the gun in 0.08 to 0.15 s and the pictures its way is looked for in
//         (kWaitMost at the most), never more than 3 mm in the gun in a picture, the way it takes never more than 16 mm in it (it is looked over with 12 as the
//         gun turns, and brushed on along) (weapon.txt "gloveease 0" beside it: the leap the log had)
//   B     the hand comes into the gun from a side holding something, and lets go of it there: the glove comes out on that side, 2 cm a picture at the most
//   C     it is found in the gun, no side known, and leaves to a side: the glove is on that side 0.14 s after the hand is out at the latest, with no leap
//   D     pressed on the gun's wall as the gun is put away, or as the hand takes hold of something: 2 cm a picture at the most, never back and forth
//   E     onto the gun at 3 m/s: 2 cm a picture at the most
//   F     A again with the gun itself swung and carried across a hand that's still
//         In both: no picture takes it more than 9 m/s of way (kFastest) beyond the hand's own, nor more than it's meant to (handleap::JumpedOver: the log's line)
//   R     a hand going about at random round and through the gun for half a minute, 0.4 to 2 m/s: the same, no more than 3 mm in the gun in a picture
//   K     the right hand takes the pistol grip with its glove held off the gun: 2 cm a picture at the most until it's on it (OnGripYet, as RightGlove asks it)
//   H     the handguard let go of with the hands' line 60 and 85 degrees off where the right hand points the gun (steer.h, Input::eased): the gun back on it as
//         soon as before, under three quarters as far in any picture, and a tenth in the first
//   G     the hand's own place 50 cm on in a picture: the glove with it, its shift run out
// Usage: handleaptest [-v] [folder of the shapes]. The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "../src/collide.h"
#include "../src/gunshape.h"
#include "../src/handleap.h"
#include "../src/handpose.h"
#include "../src/magfollow.h"
#include "../src/steer.h"
#include "buildfolder.h"

namespace {

using handleap::Dot;
using handleap::Length;
int g_checks = 0, g_failed = 0, g_skipped = 0;
bool g_verbose = false;

void Check(bool ok, const char* format, ...) {
    ++g_checks;
    g_failed += !ok;
    if (ok && !g_verbose)
        return;
    std::printf(ok ? "  ok    " : "  FAIL  ");
    va_list args;
    va_start(args, format);
    std::vprintf(format, args);
    va_end(args);
    std::printf("\n");
}

void Transform(const float* m, const float* p, float* out) {
    for (int r = 0; r < 3; ++r)
        out[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
}
void Compose(const float* a, const float* b, float* out) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + (c == 3 ? a[r * 4 + 3] : 0.0f);
}
void InvertRigid(const float* m, float* out) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = m[c * 4 + r];
        out[r * 4 + 3] = -(m[r] * m[3] + m[4 + r] * m[7] + m[8 + r] * m[11]);
    }
}
void Normalize(float* v) {
    const float n = std::max(Length(v), 1e-9f);
    for (int i = 0; i < 3; ++i)
        v[i] /= n;
}
void Cross(const float* a, const float* b, float* out) {
    out[0] = a[1] * b[2] - a[2] * b[1], out[1] = a[2] * b[0] - a[0] * b[2], out[2] = a[0] * b[1] - a[1] * b[0];
}

// The hand's middle (collide.cpp's kMiddle) and its axes in the gloves' bind space: along the fingers, out of the palm.
constexpr float kMiddle[3] = {0.537f, 1.098f, 0.207f};
constexpr float kAlong[3] = {0.437f, -0.544f, 0.716f}, kPalm[3] = {-0.639f, -0.748f, -0.179f};

// A hand: open and relaxed, its palm towards `palm`, its fingers along `along` (the gun's space). right: the right one's, given through the mirror (the left's
// layout, its place times diag(-1, 1, 1): a mirrored turn).
struct Glove {
    float bones[handpose::kBones][12];
    float turn[9];
    std::vector<float> offset, radius;  // each sphere from the middle, turned (the gun's space)
};
Glove MakeGlove(const float* along, const float* palm, bool right) {
    Glove g;
    handpose::Fingers fingers;
    fingers.spread = 0.7f;
    if (right)
        handpose::PoseSafe(fingers, 1.0f, g.bones);
    else
        handpose::Pose(fingers, 1.0f, g.bones);
    const auto frame = [](const float* a, const float* b, float* u1, float* u2, float* u3) {
        std::memcpy(u1, a, 3 * sizeof(float));
        Normalize(u1);
        const float d = Dot(b, u1);
        for (int k = 0; k < 3; ++k)
            u2[k] = b[k] - d * u1[k];
        Normalize(u2);
        Cross(u1, u2, u3);
    };
    float u1[3], u2[3], u3[3], v1[3], v2[3], v3[3];
    frame(kAlong, kPalm, u1, u2, u3);
    frame(along, palm, v1, v2, v3);
    for (float& v : v3)
        v *= right ? -1.0f : 1.0f;  // (the mirrored turn)
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            g.turn[i * 3 + j] = v1[i] * u1[j] + v2[i] * u2[j] + v3[i] * u3[j];
    int count = 0;
    const collide::Sphere* spheres = collide::Spheres(count);
    for (int i = 0; i < count; ++i) {
        float c[3], d[3];
        Transform(g.bones[spheres[i].bone], spheres[i].centre, c);
        for (int k = 0; k < 3; ++k)
            d[k] = c[k] - kMiddle[k];
        for (int r = 0; r < 3; ++r)
            g.offset.push_back(g.turn[r * 3] * d[0] + g.turn[r * 3 + 1] * d[1] + g.turn[r * 3 + 2] * d[2]);
        g.radius.push_back(spheres[i].radius);
    }
    return g;
}
// How deep the glove is in the gun with its middle at m (metres; negative: off it).
float Deep(const Glove& g, const float* m) {
    float deepest = -1.0f;
    for (size_t i = 0; i < g.radius.size(); ++i) {
        const float p[3] = {m[0] + g.offset[i * 3], m[1] + g.offset[i * 3 + 1], m[2] + g.offset[i * 3 + 2]};
        float distance;
        if (gunshape::Distance(p, distance))
            deepest = std::max(deepest, g.radius[i] - distance);
    }
    return deepest;
}

double Ms() {
    static const double s_to = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1000.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_to;
}

// hands.cpp's part of it: one hand's glove picture by picture. middle: the real hand's in the view.
struct Rig {
    const Glove* g = nullptr;
    float rate = 72.0f;
    float gun[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};  // the gun's place in the view (its model space there)
    collide::State state;
    handleap::Drawn drawn;
    float shift[3] = {};  // as drawn (the view's)
    float lastHand[3] = {}, lastGlove[3] = {}, lastGloveGun[3] = {};
    bool any = false, touching = false;
    bool jumped = false;  // the log's line would say so (hands.cpp)
    bool quickly = false; // no time taken, nor what's between two pictures
    // of this picture
    float leap = 0.0f, in = 0.0f, between = 0.0f, route = -1.0f;
    double ms = 0.0;

    enum What { kFree, kHeld, kGone };  // free, holding something with the gun there, the gun gone
    void Step(const float* middle, What what, bool quick = false) {
        float inverse[12], toGun[12], view[12];
        // (The glove's place: its turn in the gun's space times the gun's in the view, about its middle.)
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c)
                view[r * 4 + c] = gun[r * 4] * g->turn[c] + gun[r * 4 + 1] * g->turn[3 + c] + gun[r * 4 + 2] * g->turn[6 + c];
            view[r * 4 + 3] = middle[r] - (view[r * 4] * kMiddle[0] + view[r * 4 + 1] * kMiddle[1] + view[r * 4 + 2] * kMiddle[2]);
        }
        InvertRigid(gun, inverse);
        Compose(inverse, view, toGun);
        float solved[3] = {}, touch[3], out[3];
        touching = false, ms = 0.0;
        if (what == kFree) {
            float s[3];
            const double start = Ms();
            touching = collide::KeepOut(g->bones, toGun, state, s, touch, 1.0f / rate);
            ms = Ms() - start;
            for (int r = 0; r < 3; ++r)
                solved[r] = gun[r * 4] * s[0] + gun[r * 4 + 1] * s[1] + gun[r * 4 + 2] * s[2];
        } else if (what == kHeld) {
            collide::Watch(g->bones, toGun, state);
        } else {
            collide::Reset(state);
        }
        handleap::Shift f;
        f.on = what == kFree, f.fresh = state.leap.fresh, f.quick = quick, f.seconds = 1.0f / rate;
        handleap::Step(drawn, f, solved, out);
        float glove[3], gloveGun[3];
        for (int i = 0; i < 3; ++i)
            glove[i] = middle[i] + out[i];
        Transform(inverse, glove, gloveGun);
        leap = any ? std::max(0.0f, handleap::Apart(glove, lastGlove) - handleap::Apart(middle, lastHand)) : 0.0f;
        jumped = any && handleap::Apart(glove, lastGlove) > handleap::JumpedOver(state.leap, handleap::Apart(middle, lastHand)) && handleap::Apart(middle, lastHand) < 0.03f;
        in = Deep(*g, gloveGun), between = in;
        if (any && !quickly)
            for (int k = 1; k < 24; ++k) {
                float p[3];
                for (int i = 0; i < 3; ++i)
                    p[i] = lastGloveGun[i] + (gloveGun[i] - lastGloveGun[i]) * k / 24.0f;
                between = std::max(between, Deep(*g, p));
            }
        route = -1.0f;
        if (const handleap::Walk& w = state.leap.walk; w.on && !w.waiting && !quickly)
            for (int n = 1; n < w.path.n; ++n)
                for (int k = 0; k <= 24; ++k) {
                    float p[3];
                    for (int i = 0; i < 3; ++i)
                        p[i] = w.path.at[n - 1][i] + (w.path.at[n][i] - w.path.at[n - 1][i]) * k / 24.0f;
                    route = std::max(route, Deep(*g, p));
                }
        any = true;
        std::memcpy(shift, out, sizeof(shift));
        std::memcpy(lastHand, middle, sizeof(lastHand));
        std::memcpy(lastGlove, glove, sizeof(lastGlove));
        std::memcpy(lastGloveGun, gloveGun, sizeof(lastGloveGun));
    }
};

struct Way {
    const char* name;
    float dir[3];  // the way the hand goes
};
constexpr Way kWays[4] = {{"left to right", {-1, 0, 0}}, {"right to left", {1, 0, 0}}, {"down", {0, -1, 0}}, {"up", {0, 1, 0}}};
constexpr float kRates[4] = {40.0f, 72.0f, 90.0f, 120.0f};
constexpr float kFastest = 9.0f;                                   // m/s: the glove round the gun beyond the hand's own way (kWalkFastest in its middle, and the
                                                                   // 2 cm on past a brush)
constexpr float kLongWay = 0.15f;                                  // seconds: the longest way round (0.75 m, the launcher's tube), without the looking for it
int LooksMost(float rate) { return handleap::LooksIn(1.0f / rate) + 4000; }  // a picture's share of the search, and the rest (the ways out, the way it has looked over)

Glove GloveFor(const float* dir, bool right) {
    // The palm the way the hand goes; the fingers up and a little forward for a side, forward for over and under.
    const float side[3] = {0.0f, 0.94f, 0.34f}, ahead[3] = {0.0f, 0.0f, 1.0f};
    return MakeGlove(std::fabs(dir[0]) > 0.5f ? side : ahead, dir, right);
}

// The gun's body: places on its length, in the middle of what's there.
struct Place {
    float at[3];
};
std::vector<Place> PlacesOf() {
    std::vector<Place> places;
    for (float z = -1.0f; z < 1.6f; z += 0.01f) {
        float low = 1e9f, high = -1e9f, x0 = 1e9f, x1 = -1e9f;
        for (float y = -0.35f; y < 0.35f; y += 0.01f)
            for (float x = -0.12f; x < 0.121f; x += 0.01f) {
                const float p[3] = {x, y, z};
                float d;
                if (gunshape::Distance(p, d) && d < -0.002f)
                    low = std::min(low, y), high = std::max(high, y), x0 = std::min(x0, x), x1 = std::max(x1, x);
            }
        if (high > low + 0.03f)
            places.push_back({{(x0 + x1) * 0.5f, (low + high) * 0.5f, z}});
    }
    if (places.size() < 5)
        return {};
    // A quarter, the half and seven tenths of the way along it.
    const size_t n = places.size();
    return {places[n / 4], places[n / 2], places[n * 7 / 10]};
}

// A, F: through the gun and on.
struct Through {
    float leap = 0, in = -1, between = -1, route = -1, time = 0;
    int walks = 0, noWay = 0, broken = 0, looks = 0, pictures = 0, jumped = 0;
    bool there = true;
    float off = 0, handIn = 0;  // how far the glove is off its hand at the end, and how deep the hand's own is in the gun there
    double ms = 0;
};
Through RunThrough(const Glove& g, const float* at, const float* dir, float rate, float speed, float beyond, bool swing = false) {
    Through r;
    Rig rig;
    rig.g = &g, rig.rate = rate;
    const float dt = 1.0f / rate;
    float set = -1.0f;
    int walks = 0;
    for (float t = 0.0f; t < (0.4f + beyond) / speed + 0.5f; t += dt) {
        const float along = std::min(-0.4f + speed * t, beyond);
        float middle[3] = {at[0] + dir[0] * along, at[1] + dir[1] * along, at[2] + dir[2] * along};
        if (swing) {  // the hand still, the gun goes the other way, turning as it does
            const float a = 0.5f * std::sin(2.0f * t), c = std::cos(a), s = std::sin(a);
            const float turn[9] = {1, 0, 0, 0, c, -s, 0, s, c};
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j)
                    rig.gun[i * 4 + j] = turn[i * 3 + j];
                rig.gun[i * 4 + 3] = 0.0f;
            }
            float there[3];
            Transform(rig.gun, middle, there);
            for (int i = 0; i < 3; ++i)
                rig.gun[i * 4 + 3] = -there[i];
            middle[0] = middle[1] = middle[2] = 0.0f;
        }
        rig.Step(middle, Rig::kFree);
        r.ms = std::max(r.ms, rig.ms);
        r.leap = std::max(r.leap, rig.leap);
        r.looks = std::max(r.looks, rig.state.leap.looked), r.pictures = std::max(r.pictures, rig.state.leap.pictures);
        r.jumped += rig.jumped;
        if (rig.state.leap.walks != walks)
            walks = rig.state.leap.walks, set = t, ++r.walks;
        if (set >= 0.0f) {
            r.in = std::max(r.in, rig.in), r.between = std::max(r.between, rig.between), r.route = std::max(r.route, rig.route);
            if (!rig.state.leap.walk.on) {
                if (Length(rig.shift) < 0.001f)
                    r.time = std::max(r.time, t - set + dt);
                else
                    ++r.broken;  // (the hand in the gun again, near it: rested on it)
                set = -1.0f;
            }
        }
    }
    // (There: on its hand; or the hand itself stands in a part of the gun at the end of its way, and the glove against it.)
    float last[3], inverse[12];
    InvertRigid(rig.gun, inverse);
    Transform(inverse, rig.lastHand, last);
    r.off = Length(rig.shift), r.handIn = Deep(g, last);
    r.there = r.off < 0.002f;
    r.noWay = rig.state.leap.noWays;
    return r;
}

const char* kGuns[] = {"m416", "asval", "ak74", "m249", "mp7", "smaw", "r870", "m98b", "pkp", "f2000"};

void TestThrough(const char* gun, const std::vector<Place>& places, bool right) {
    const char* hand = right ? "right" : "left";
    for (const float rate : kRates)
        for (const bool swing : {false, true}) {
            int runs = 0, walked = 0, longs = 0, none = 0, jumped = 0, looks = 0, looked = 0;
            float worstTime = 0.0f, leastTime = 9.0f, worstIn = -1.0f, worstBetween = -1.0f, worstRoute = -1.0f, leap = 0.0f;
            double ms = 0.0;
            bool there = true;
            char where[160] = "";
            for (const Place& p : places)
                for (int way = 0; way < 4; way += swing ? 2 : 1) {
                    const Way& w = kWays[way];
                    const Glove g = GloveFor(w.dir, right);
                    const Through r = RunThrough(g, p.at, w.dir, rate, 1.6f, 0.45f, swing);
                    ++runs, walked += r.walks, none += r.noWay;
                    there = there && r.there;
                    leap = std::max(leap, r.leap), ms = std::max(ms, r.ms);
                    jumped += r.jumped, looks = std::max(looks, r.looks), looked = std::max(looked, r.pictures);
                    if (r.time > 0.0f)
                        worstTime = std::max(worstTime, r.time), leastTime = std::min(leastTime, r.time);
                    if (r.in > worstIn || r.route > worstRoute)
                        std::snprintf(where, sizeof(where), "%s at z %.2f", w.name, p.at[2]);
                    worstIn = std::max(worstIn, r.in), worstBetween = std::max(worstBetween, r.between), worstRoute = std::max(worstRoute, r.route);
                    longs += r.time > 0.0f && (r.time > kLongWay + (static_cast<float>(r.pictures) + 1.5f) / rate || r.time < handleap::kWalk - 0.5f / rate);
                    if (g_verbose)
                        std::printf("        %s %s z %.2f %s %3.0f Hz: walks %d, %.3f s, leap %.1f cm, in %.1f mm, on its way %.1f mm, between %.1f mm, %.2f ms%s\n", gun, hand, p.at[2], w.name, rate, r.walks,
                                    r.time, r.leap * 100, r.in * 1000, r.route * 1000, r.between * 1000, r.ms, r.there ? "" : ", NOT THERE");
                    if (g_verbose && !r.there)
                        std::printf("          %.1f cm off at the end, the hand itself %.1f mm in the gun\n", r.off * 100, r.handIn * 1000);
                }
            const char* what = swing ? "F" : "A";
            Check(there && !longs && looked <= handleap::kWaitMost * rate + 1.0f, "%s %s, the %s hand, %.0f Hz: back on the hand every time, %d of %d runs round, %.3f to %.3f s, its way looked for in %d pictures at the most",
                  what, gun, hand, rate, walked, runs, walked ? leastTime : 0.0f, worstTime, looked);
            Check(leap * rate <= kFastest && !jumped, "%s %s, the %s hand, %.0f Hz: no leap: %.1f cm a picture at the most (%.1f m/s), %d jumps in the log", what, gun, hand, rate, leap * 100, leap * rate, jumped);
            Check(looks <= LooksMost(rate), "%s %s, the %s hand, %.0f Hz: %d places of its shape looked at in a picture at the most", what, gun, hand, rate, looks);
            Check(worstIn <= 0.003f && worstRoute <= 0.016f && !none, "%s %s, the %s hand, %.0f Hz: never through it: %.1f mm in it in a picture, %.1f on its way, %d with no way round (%s)", what,
                  gun, hand, rate, worstIn * 1000, worstRoute * 1000, none, where);
            std::printf("  %s %-6s %-5s %3.0f Hz: %2d round in %2d runs, %.3f-%.3f s, %4.1f cm a picture at most, in %5.1f mm, on its way %5.1f, between %5.1f, %d pictures and %5d looks, %.2f ms\n", what, gun, hand, rate, walked, runs,
                        walked ? leastTime : 0.0f, worstTime, leap * 100, worstIn * 1000, worstRoute * 1000, worstBetween * 1000, looked, looks, ms);
        }
}

// B: into the gun from a side with something in the hand, let go there. C: found there, leaving to a side.
void TestStart(const char* gun, const std::vector<Place>& places, bool right) {
    const char* hand = right ? "right" : "left";
    for (const float rate : kRates) {
        const float dt = 1.0f / rate;
        int runs = 0, wrong = 0, late = 0, wrongC = 0, inside = 0, found = 0;
        float leap = 0, leapC = 0, worstEnd = 0;
        double ms = 0;
        char where[160] = "", whereC[160] = "";
        for (const Place& p : places)
            for (const Way& w : kWays) {
                const Glove g = GloveFor(w.dir, right);
                if (Deep(g, p.at) < 0.005f)
                    continue;  // (the hand's middle there isn't in the gun: nothing to come out of)
                ++runs;
                {
                    Rig rig;
                    rig.g = &g, rig.rate = rate;
                    for (float t = 0.0f; t < 0.4f; t += dt) {
                        const float along = -0.4f + t;
                        const float m[3] = {p.at[0] + w.dir[0] * along, p.at[1] + w.dir[1] * along, p.at[2] + w.dir[2] * along};
                        rig.Step(m, Rig::kHeld);
                    }
                    int out = 0;
                    for (int k = 0; k * dt < 0.6f; ++k) {
                        rig.Step(p.at, Rig::kFree);
                        leap = std::max(leap, rig.leap), ms = std::max(ms, rig.ms);
                        if (rig.in > 0.003f)
                            out = k + 1;
                    }
                    const float toward = -Dot(rig.shift, w.dir), all = Length(rig.shift);
                    if (toward < 0.5f * all) {
                        ++wrong;
                        std::snprintf(where, sizeof(where), "%s at z %.2f: %.1f %.1f %.1f cm", w.name, p.at[2], rig.shift[0] * 100, rig.shift[1] * 100, rig.shift[2] * 100);
                    }
                    late += out * dt > 0.4f;
                    worstEnd = std::max(worstEnd, out * dt);
                }
                {  // C: the same place, never seen outside; still 0.2 s, then off to the side it would have come from (-dir) at 0.6 m/s
                    Rig rig;
                    rig.g = &g, rig.rate = rate;
                    bool said = false;
                    float outAt = -1.0f;
                    for (float t = 0.0f; t < 2.4f; t += dt) {
                        const float along = -0.6f * std::max(0.0f, t - 0.2f);
                        const float m[3] = {p.at[0] + w.dir[0] * along, p.at[1] + w.dir[1] * along, p.at[2] + w.dir[2] * along};
                        const bool was = rig.state.leap.walk.on;
                        rig.Step(m, Rig::kFree);
                        ms = std::max(ms, rig.ms);
                        if (!was && !rig.state.leap.walk.on)
                            leapC = std::max(leapC, rig.leap);
                        if (outAt < 0.0f && Deep(g, m) < 0.0f)
                            outAt = t;
                        if (!said && outAt >= 0.0f && t >= outAt + 0.14f) {
                            said = true;
                            ++found;
                            float glove[3], deepest = -1.0f;
                            for (int k = 0; k <= 20; ++k) {
                                for (int i = 0; i < 3; ++i)
                                    glove[i] = m[i] + rig.shift[i] * k / 20.0f;
                                deepest = std::max(deepest, Deep(g, glove));
                            }
                            if (Length(rig.shift) > 0.1f || deepest > 0.012f) {  // (the gun between the glove and the hand)
                                ++wrongC;
                                std::snprintf(whereC, sizeof(whereC), "%s back out at z %.2f: %.1f cm off 0.14 s after the hand is out", w.name, p.at[2], Length(rig.shift) * 100);
                            }
                        }
                    }
                    inside += Length(rig.shift) > 0.002f;
                }
            }
        if (!runs) {
            ++g_skipped;
            continue;
        }
        Check(!wrong && !late, "B %s, the %s hand, %.0f Hz: let go of in the gun it comes out on the side it came in from, %d of %d (%s), in %.2f s", gun, hand, rate, runs - wrong, runs, where, worstEnd);
        Check(leap <= 0.0201f, "B %s, the %s hand, %.0f Hz: %.1f cm in a picture at the most", gun, hand, rate, leap * 100);
        Check(!wrongC && !inside, "C %s, the %s hand, %.0f Hz: found in the gun, it's on the side it leaves to, %d of %d (%s)", gun, hand, rate, found - wrongC, found, whereC);
        Check(leapC <= 0.0201f, "C %s, the %s hand, %.0f Hz: %.1f cm in a picture at the most, but on its way round", gun, hand, rate, leapC * 100);
        std::printf("  B %-6s %-5s %3.0f Hz: %d runs, %d wrong side, %.1f cm a picture, out in %.2f s; C: %d wrong, %.1f cm; %.2f ms\n", gun, hand, rate, runs, wrong, leap * 100, worstEnd, wrongC,
                    leapC * 100, ms);
    }
}

// D: pressed on a wall, then the gun is gone, or the hand takes hold. E: fast onto the gun.
void TestEnd(const char* gun, const std::vector<Place>& places, bool right) {
    const char* hand = right ? "right" : "left";
    for (const float rate : kRates) {
        const float dt = 1.0f / rate;
        float leapGone = 0, leapHold = 0, leapFast = 0, most = 0, gone = 0, hold = 0;
        int back = 0, runs = 0;
        for (const Place& p : places)
            for (const Way& w : kWays) {
                const Glove g = GloveFor(w.dir, right);
                for (const int kind : {0, 1}) {
                    Rig rig;
                    rig.g = &g, rig.rate = rate;
                    float m[3];
                    for (float t = 0.0f; t < 0.25f; t += dt) {  // 40 cm to the middle at 3 m/s, and still there
                        const float along = std::min(-0.4f + 3.0f * t, 0.0f);
                        for (int i = 0; i < 3; ++i)
                            m[i] = p.at[i] + w.dir[i] * along;
                        const bool walked = rig.state.leap.walk.on;
                        rig.Step(m, Rig::kFree);
                        if (!walked && !rig.state.leap.walk.on)
                            leapFast = std::max(leapFast, rig.leap);
                    }
                    const float was = Length(rig.shift);
                    most = std::max(most, was);
                    ++runs;
                    float last = was, took = 0.0f;
                    for (int k = 0; k * dt < 0.7f; ++k) {
                        rig.Step(m, kind ? Rig::kHeld : Rig::kGone, kind != 0);
                        (kind ? leapHold : leapGone) = std::max(kind ? leapHold : leapGone, rig.leap);
                        const float now = Length(rig.shift);
                        back += now > last + 1e-5f;
                        last = now;
                        if (now > 0.0005f)
                            took = (k + 1) * dt;
                    }
                    back += last > 1e-4f;
                    (kind ? hold : gone) = std::max(kind ? hold : gone, took);
                }
            }
        Check(leapGone <= 0.0201f && leapHold <= 0.0201f && !back,
              "D %s, the %s hand, %.0f Hz: up to %.1f cm off the hand, the gun put away %.1f cm a picture (%.2f s), a hold taken %.1f (%.2f s), %d back and forth or left", gun, hand, rate, most * 100,
              leapGone * 100, gone, leapHold * 100, hold, back);
        Check(leapFast <= 0.0201f, "E %s, the %s hand, %.0f Hz: onto the gun at 3 m/s, %.1f cm beyond the hand's own way", gun, hand, rate, leapFast * 100);
        std::printf("  D %-6s %-5s %3.0f Hz: %d runs, off by up to %4.1f cm; put away %.1f cm a picture, %.2f s; hold %.1f, %.2f s; E %.1f cm\n", gun, hand, rate, runs, most * 100, leapGone * 100, gone,
                    leapHold * 100, hold, leapFast * 100);
    }
}

// As the log had it: "gloveease 0".
void TestAsBefore(const char* gun, const std::vector<Place>& places) {
    handleap::g_on = false;
    const Glove g = GloveFor(kWays[0].dir, false);
    float leap = 0;
    int walks = 0;
    for (const Place& p : places) {
        const Through r = RunThrough(g, p.at, kWays[0].dir, 72.0f, 1.6f, 0.45f);
        leap = std::max(leap, r.leap), walks += r.walks;
    }
    Rig rig;
    rig.g = &g;
    float m[3];
    for (int k = 0; k < 30; ++k) {
        for (int i = 0; i < 3; ++i)
            m[i] = places[1].at[i] + kWays[0].dir[i] * std::min(-0.4f + 0.02f * k, -0.02f);
        rig.Step(m, Rig::kFree);
    }
    const float was = Length(rig.shift);
    rig.Step(m, Rig::kGone);
    Check(leap > 0.15f && !walks && Length(rig.shift) == 0.0f, "%s, gloveease 0: as before, a leap of %.1f cm in a picture, and %.1f cm gone at once with the gun", gun, leap * 100, was * 100);
    std::printf("  %s, gloveease 0: a leap of %.1f cm in a picture, %.1f cm gone at once with the gun\n", gun, leap * 100, was * 100);
    handleap::g_on = true;
}

// The word turned off with the glove on its way round (or waiting for it): nothing of it goes on, a hand laid on the gun touches it again at once.
void TestOffOnTheWay(const char* gun, const std::vector<Place>& places) {
    const Glove g = GloveFor(kWays[0].dir, false);
    for (const bool waiting : {false, true}) {
        Rig rig;
        float m[3];
        bool going = false;
        for (const float step : {waiting ? 0.07f : 0.022f, 0.09f, 0.11f, 0.13f}) {  // (fast enough for its way not to be found before it's to set out)
            rig = Rig{};
            rig.g = &g;
            for (int k = 0; k * step < 0.9f && !going; ++k) {
                for (int i = 0; i < 3; ++i)
                    m[i] = places[1].at[i] + kWays[0].dir[i] * (-0.4f + step * k);
                rig.Step(m, Rig::kFree);
                going = rig.state.leap.walk.on && rig.state.leap.walk.waiting == waiting;
            }
            if (going)
                break;
        }
        if (waiting && !going)
            continue;  // (its way found at once however it comes: nothing to turn off)
        handleap::g_on = false;
        rig.Step(m, Rig::kFree);
        const float at = Length(rig.shift);
        bool touched = false;
        for (int k = 0; k < 60; ++k) {
            const float along = 0.45f - 0.01f * k;
            for (int i = 0; i < 3; ++i)
                m[i] = places[1].at[i] + kWays[0].dir[i] * along;
            rig.Step(m, Rig::kFree);
            touched = touched || rig.touching;
        }
        handleap::g_on = true;
        Check(going && !rig.state.leap.walk.on && at < 0.2f && touched, "%s: gloveease 0 while the glove %s: at its hand or on the gun in the next picture (%.1f cm), and the hand touches the gun again", gun,
              waiting ? "waits for its way" : "is on its way", at * 100);
    }
}

// K: the right hand takes the pistol grip with its glove held off it by the gun: its blend as hands.cpp's (0.2 a picture), the shift running out for a hold,
// drawn as RightGlove has it: its own glove, moved by the shift, till OnGripYet, then the game's own hand on the grip.
void TestGrip() {
    for (const float rate : kRates)
        for (const float off : {0.04f, 0.08f, 0.12f, 0.19f}) {
            float most[2] = {}, took[2] = {};
            for (const bool now : {false, true}) {
                handleap::Drawn d;
                const float held[3] = {off, 0.0f, 0.0f};
                float out[3];
                for (int k = 0; k < static_cast<int>(rate); ++k)
                    handleap::Step(d, {true, k == 0, false, 1.0f / rate}, held, out);
                float blend = 0.0f, was = out[0];
                for (int k = 0; k < static_cast<int>(rate); ++k) {
                    handleap::Step(d, {false, false, blend == 0.0f, 1.0f / rate}, held, out);
                    blend = std::min(blend + 0.2f, 1.0f);
                    const bool onGrip = now ? handleap::OnGripYet(true, blend, true, out) : blend >= 1.0f;  // (as it was: at the blend's end)
                    const float drawn = onGrip ? 0.0f : out[0];
                    most[now] = std::max(most[now], was - drawn);
                    if (drawn > 0.0f)
                        took[now] = (k + 2) / rate;
                    was = drawn;
                }
            }
            Check(most[1] <= 0.0201f && took[1] <= std::max(0.17f, (off / handleap::kPerPicture + 1.5f) / rate) && (off < 0.1f || most[0] > 0.03f), "K %.0f Hz, the glove %.0f cm off as the hand takes the grip: %.1f cm a picture at the most, on it in %.2f s (it was %.1f cm at once)", rate, off * 100,
                  most[1] * 100, took[1], most[0] * 100);
            std::printf("  K %3.0f Hz, %2.0f cm off as the right hand takes the grip: %.1f cm a picture at the most, on it in %.2f s (it was %.1f cm at once)\n", rate, off * 100, most[1] * 100, took[1], most[0] * 100);
        }
    const float none[3] = {}, some[3] = {0.05f, 0.0f, 0.0f};
    Check(!handleap::OnGripYet(false, 1.0f, true, none) && !handleap::OnGripYet(true, 0.8f, true, none) && handleap::OnGripYet(true, 1.0f, true, none) && handleap::OnGripYet(true, 1.0f, false, some),
          "K: on the grip only there and eased onto it; with the grip's hand not known, or nothing of a shift, as ever");
}

// The game's side of it, which no test runs: the lines of src\\hands.cpp and skin.cpp that ask the rules above (from the worktree's folder; skipped elsewhere).
std::string Source(const char* path) {
    std::string text;
    if (FILE* f = nullptr; !fopen_s(&f, path, "rb") && f) {
        char part[65536];
        for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
            text.append(part, n);
        std::fclose(f);
    }
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}
void TestAsked() {
    const std::string hands = Source("src/hands.cpp"), skin = Source("src/skin.cpp");
    if (hands.empty() || skin.empty()) {
        std::printf("  (src\\hands.cpp and src\\skin.cpp not here: what they ask not looked at)\n");
        ++g_skipped;
        return;
    }
    const auto in = [](const std::string& s, const char* what) { return s.find(what) != std::string::npos; };
    Check(in(hands, "if (handleap::OnGripYet(onGrip, g_rightBlend, work.collided && g_rightWorks && g_haveRightGrip && g_rightGripFor == g_profile.id, work.shift)) {\n        t.rightGlove = skin::kRightOnGrip;"),
          "hands.cpp: RightGlove draws the game's hand on the grip only once OnGripYet says so");
    Check(in(hands, "handleap::JumpedOver(g_collide.leap, Length(real))") && in(hands, "handleap::JumpedOver(g_collideBy[1].leap, own)"), "hands.cpp: both gloves' lines by JumpedOver");
    Check(in(hands, "g_steerIn.eased = handleap::LetGoOn();"), "hands.cpp: the gun's turn back by letgoease alone");
    // A magazine let go of while the game's own moves play falls because it was drawn: the followed branch gives the draw's seat bones and the hand's magazine to
    // the same keepDrop and drawCopies as the mod's own pulls, keepDrop notes where it was drawn, and the fall and loose start from that.
    const size_t followed = skin.find("} else if (mag && magfollow::On()) {"), over = skin.find("} else if (mag && t.mag && colour) {", followed);
    const std::string branch = followed != std::string::npos && over != std::string::npos ? skin.substr(followed, over - followed) : "";
    Check(in(branch, "HeldSeats(*mag, colour, depth, count, start, seatBone, seatIndex);") && in(branch, "magDraw = true;") && in(branch, "Compose(t.magPose, g_heldSeats.seat[seatIndex[s]]"),
          "skin.cpp: with the game's moves followed the hand's magazine is one of the draw's (magDraw), at the hand by its seat");
    Check(in(skin, "if (magDraw) {  // where it falls from if it's let go of\n") && in(skin, "d.heldSeen[i] = true;\n                    d.heldAt[i] = nowSeconds;"), "... and any drawn there is noted as where it falls from");
    Check(in(skin, "seen[i] = fromHand ? d.heldSeen[i] && now - d.heldAt[i] < (t_lostMagazine ? lostfall::kKept : 0.1) : d.seen[i];"), "... which is all a let-go asks for");
    Check(in(branch, "if (what.hideBelt && beltDraw)\n                return true;") && in(branch, "Compose(t.launcherPose, t.heldBeltBones[b], bones + (beltFirst + b) * 12);"), "skin.cpp: ... a belt gun's belt with its box");
}

// R: about at random, round and through it.
void TestRandom(const char* gun, const std::vector<Place>& places) {
    for (const float rate : {40.0f, 72.0f, 90.0f}) {
        std::mt19937 rng(7);
        const auto u = [&] { return static_cast<float>(rng()) / 2147483648.0f - 1.0f; };
        int pictures = 0, walks = 0, fast = 0, deep = 0, jumped = 0, none = 0, looks = 0, waited = 0;
        float most = 0.0f, deepest = -1.0f, still = 0.0f;
        for (int run = 0; run < 16; ++run) {
            const Way& w = kWays[run % 4];
            const Glove g = GloveFor(w.dir, (run & 4) != 0);
            Rig rig;
            rig.g = &g, rig.rate = rate, rig.quickly = true;
            const Place& c = places[static_cast<size_t>(run) % places.size()];
            float a[3], b[3];
            for (int i = 0; i < 3; ++i)
                a[i] = c.at[i] + (i == 0 ? 0.42f : 0.1f * u());  // (clear of the gun: one found in it is C's)
            for (int leg = 0; leg < 12; ++leg) {
                for (int i = 0; i < 3; ++i)
                    b[i] = c.at[i] + 0.35f * u();
                const float whole = 1.5f * handleap::Apart(a, b) / (0.4f + 0.8f * (u() + 1.0f));
                for (float t = 0.0f; t < whole; t += 1.0f / rate) {
                    const float s = handleap::Smooth(t / whole);
                    const float m[3] = {a[0] + (b[0] - a[0]) * s, a[1] + (b[1] - a[1]) * s, a[2] + (b[2] - a[2]) * s};
                    const bool was = rig.state.leap.walk.on;
                    rig.Step(m, Rig::kFree);
                    ++pictures, waited += rig.state.leap.walk.waiting;
                    most = std::max(most, rig.leap), deepest = std::max(deepest, rig.in), looks = std::max(looks, rig.state.leap.looked);
                    fast += rig.leap * rate > kFastest, deep += rig.in > 0.003f, jumped += rig.jumped;
                    if (!was && !rig.state.leap.walk.on)
                        still = std::max(still, rig.leap);
                }
                std::memcpy(a, b, sizeof(a));
            }
            walks += rig.state.leap.walks, none += rig.state.leap.noWays;
        }
        Check(!fast && !jumped && still <= 0.0201f, "R %s, %.0f Hz: %d pictures, %d ways round: %.1f cm a picture at the most (%.1f m/s), %.1f not on its way, %d jumps in the log", gun, rate, pictures, walks,
              most * 100, most * rate, still * 100, jumped);
        Check(!deep && !none, "R %s, %.0f Hz: %.1f mm in the gun in a picture at the most (%d over 3), %d with no way round", gun, rate, deepest * 1000, deep, none);
        Check(looks <= LooksMost(rate), "R %s, %.0f Hz: %d places of its shape looked at in a picture at the most", gun, rate, looks);
        std::printf("  R %-6s %3.0f Hz: %4d pictures, %3d round (%d pictures waited), %4.1f cm a picture (%.1f m/s), %.1f not on its way, in %.1f mm, %d none, %d looks\n", gun, rate, pictures, walks, waited,
                    most * 100, most * rate, still * 100, deepest * 1000, none, looks);
    }
}

// G: a tracking jump.
void TestJump(const std::vector<Place>& places) {
    const Glove g = GloveFor(kWays[0].dir, false);
    for (const float rate : kRates) {
        Rig rig;
        rig.g = &g, rig.rate = rate;
        float m[3];
        for (int k = 0; k < 40; ++k) {
            for (int i = 0; i < 3; ++i)
                m[i] = places[1].at[i] + kWays[0].dir[i] * std::min(-0.4f + 0.02f * k, 0.0f);
            rig.Step(m, Rig::kFree);
        }
        const float was = Length(rig.shift);
        m[0] += 0.5f;
        rig.Step(m, Rig::kFree);
        const float first = rig.leap;
        const bool touched = rig.touching;
        float leap = 0;
        for (int k = 0; k < static_cast<int>(rate * 0.5f); ++k) {
            rig.Step(m, Rig::kFree);
            leap = std::max(leap, rig.leap);
        }
        Check(!touched && first <= 0.0201f && leap <= 0.0201f && Length(rig.shift) < 1e-4f, "G %.0f Hz: the hand 50 cm on in a picture with the glove %.1f cm off it: with it, then %.1f cm a picture", rate,
              was * 100, std::max(first, leap) * 100);
    }
}

// H: the gun back to the right hand's aim as the left lets go.
void TestLetGo() {
    for (const float rate : kRates)
        for (const float degrees : {60.0f, 85.0f}) {
            float most[2] = {}, first[2] = {}, done[2] = {};
            for (const int eased : {0, 1}) {
                steer::State state;
                steer::Input in;
                in.holding = in.lineOk = in.limited = true, in.apart = 0.35f, in.dt = 1.0f / rate, in.eased = eased != 0;
                in.fullAngle = 120.0f * steer::kDegree, in.noneAngle = 150.0f * steer::kDegree;
                in.from[2] = 1.0f;
                in.to[0] = std::sin(degrees * steer::kDegree), in.to[2] = std::cos(degrees * steer::kDegree);
                for (int k = 0; k < static_cast<int>(rate); ++k)
                    steer::Update(in, state);
                float was = steer::AngleOf(steer::Update(in, state).turn);
                in.holding = in.lineOk = false;
                for (int k = 0; k < static_cast<int>(rate); ++k) {
                    const float now = steer::AngleOf(steer::Update(in, state).turn);
                    if (!k)
                        first[eased] = (was - now) / steer::kDegree;
                    most[eased] = std::max(most[eased], (was - now) / steer::kDegree);
                    was = now;
                    if (now > 0.05f * degrees * steer::kDegree)
                        done[eased] = (k + 2) / rate;
                }
                Check(was == 0.0f, "H %.0f Hz, %.0f degrees%s: all the way back", rate, degrees, eased ? ", eased" : "");
            }
            Check(most[1] <= 0.72f * most[0] && first[1] <= 0.12f * degrees && done[1] <= done[0] + 0.5f / rate,
                  "H %.0f Hz, let go %.0f degrees off: %.1f degrees in a picture at the most (%.1f before), %.1f in the first (%.1f), 95 %% back in %.3f s (%.3f)", rate, degrees, most[1], most[0],
                  first[1], first[0], done[1], done[0]);
            std::printf("  H %3.0f Hz, let go %.0f degrees off: %.1f degrees in a picture at the most (%.1f before), %.1f in the first (%.1f), 95 %% back in %.3f s (%.3f)\n", rate, degrees, most[1],
                        most[0], first[1], first[0], done[1], done[0]);
        }
}

// The pure parts alone.
void TestPure() {
    // Drawn: a shift that ends as it still runs in, a gap in time, not a number.
    handleap::Drawn d;
    float out[3];
    const float at[3] = {0.1f, 0.0f, 0.0f}, bad[3] = {NAN, 0.0f, 0.0f};
    handleap::Shift on{true, true, false, 1.0f / 72.0f}, off{false, false, false, 1.0f / 72.0f}, gap{true, true, false, 0.5f};
    float last = 0.0f, most = 0.0f;
    for (int k = 0; k < 4; ++k) {
        handleap::Step(d, on, at, out);
        on.fresh = false;
        most = std::max(most, std::fabs(out[0] - last)), last = out[0];
    }
    const float mid = last;
    for (int k = 0; k < 40; ++k) {
        handleap::Step(d, off, at, out);
        most = std::max(most, std::fabs(out[0] - last)), last = out[0];
    }
    Check(mid > 0.005f && mid < 0.095f && most <= 0.01801f && last == 0.0f, "a shift ended as it still ran in (%.1f cm of 10): %.2f cm a picture, and none left", mid * 100, most * 100);
    handleap::Step(d, gap, at, out);
    Check(out[0] == 0.1f && !d.easing, "after a gap of half a second: afresh");
    handleap::Step(d, on, bad, out);
    handleap::Step(d, off, at, out);
    Check(std::isfinite(out[0]) && std::isfinite(d.last[0]), "a shift that isn't a number leaves nothing behind");
    // The magazine (magfollow.h).
    const auto of = [](bool hand, bool drawing, bool gone, bool asked) { return magfollow::Of({hand, drawing, gone, asked}); };
    magfollow::Now n = of(true, false, true, false);
    Check(n.drawHeld && n.hideSeat && n.hideSpare, "magfollow: one in the hand, the gun's out: drawn in the hand, none in the well, no spare");
    n = of(true, false, false, false);
    Check(n.drawHeld && !n.hideSeat && n.hideSpare, "magfollow: a fresh one in the hand, the gun's still in: both drawn, no spare");
    n = of(true, true, false, false);
    Check(n.drawHeld && n.hideSeat, "magfollow: being rocked out: the hand's alone");
    n = of(false, false, true, false);
    Check(!n.drawHeld && n.hideSeat && n.hideSpare, "magfollow: let go of with the gun's out: none in the well");
    n = of(false, false, true, true);
    Check(!n.drawHeld && !n.hideSeat && !n.hideSpare, "magfollow: the game's own reload asked for, no magazine in a hand: the game's magazines as it has them");
    n = of(true, false, true, true);
    Check(n.drawHeld && n.hideSeat, "magfollow: ... with one in a hand: that one alone");
    n = of(false, false, false, false);
    Check(!n.drawHeld && !n.hideSeat && !n.hideSpare, "magfollow: nothing of it in a hand: all as the game has it");
    // A belt gun's belt with it.
    const auto belt = [](bool hand, bool drawing, bool gone, bool asked, bool held) { return magfollow::Of({hand, drawing, gone, asked, true, held}); };
    n = belt(true, false, true, false, false);
    Check(n.hideSeat && n.hideBelt && !n.drawBelt, "magfollow: a belt gun's box in the hand: neither box nor belt at the feed");
    n = belt(false, false, true, false, false);
    Check(n.hideSeat && n.hideBelt, "magfollow: ... let go of: neither");
    n = belt(false, false, true, true, false);
    Check(!n.hideSeat && !n.hideBelt && !n.drawBelt, "magfollow: ... the game's own reload asked for: box and belt as the game has them, together");
    n = belt(true, true, false, false, false);
    Check(n.hideSeat && !n.hideBelt, "magfollow: ... the hand only closed on the box: the belt still lies in the feed, as in the mod's own pulls");
    n = belt(false, false, false, false, true);
    Check(!n.hideSeat && !n.hideBelt && n.drawBelt, "magfollow: ... the box home and its belt in the hand: drawn there");
    n = belt(false, false, false, false, false);
    Check(!n.hideBelt && !n.drawBelt, "magfollow: ... nothing of it in a hand: as the game has it");
    for (int k = 0; k < 32; ++k) {
        const magfollow::Now with = magfollow::Of({(k & 1) != 0, (k & 2) != 0, (k & 4) != 0, (k & 8) != 0, true, (k & 16) != 0}),
                             none = magfollow::Of({(k & 1) != 0, (k & 2) != 0, (k & 4) != 0, (k & 8) != 0, false, (k & 16) != 0});
        if (with.hideBelt && (!with.hideSeat || with.drawBelt) || none.hideBelt || none.drawBelt || with.hideSeat != none.hideSeat || with.drawHeld != none.drawHeld)
            Check(false, "magfollow: case %d: a belt gone with its box still there, or a gun with no belt told of one", k);
    }
    // The log's line (JumpedOver): 8 cm, but the way round the gun as meant is no jump; one of its own is.
    handleap::Keep keep;
    Check(handleap::JumpedOver(keep, 0.02f) == 0.08f, "the log's line: 8 cm for a glove not on its way round");
    keep.meant = 0.085f;
    Check(handleap::JumpedOver(keep, 0.02f) > 0.11f && handleap::JumpedOver(keep, 0.02f) < 0.15f, "... %.1f cm for one meant to go 8.5 in this picture", handleap::JumpedOver(keep, 0.02f) * 100);
    // The words.
    char text[] = "mp7 1\r\n  gloveease 0\r\nmagfollow 0 (as before)\r\ngloveeasement 1\r\n";
    const bool a = handleap::ReadWords(text), b = magfollow::ReadWords(text);
    char aim[] = "letgoease 0\n", back[] = "mp7 1\n";
    Check(handleap::LetGoOn(), "letgoease: on, whatever gloveease says");
    handleap::ReadWords(back);
    Check(handleap::ReadWords(aim) && handleap::On() && !handleap::LetGoOn() && !std::strstr(aim, "letgo") && handleap::ReadWords(back) && handleap::LetGoOn(), "letgoease 0: the gun's turn back alone; no line: on");
    char glove[] = "gloveease 0\n";
    handleap::ReadWords(glove);
    Check(a && b && !handleap::On() && !magfollow::On() && std::strstr(text, "mp7 1") && !std::strstr(text, "gloveease 0") && !std::strstr(text, "magfollow") && std::strstr(text, "gloveeasement"),
          "weapon.txt gloveease 0 and magfollow 0 read, their lines taken, the others left");
    char again[] = "gloveease 0\nmagfollow 0\n", ones[] = "gloveease 1\nmagfollow\n";
    Check(!handleap::ReadWords(again) && !magfollow::ReadWords(again), "... read again: nothing changed");
    Check(handleap::ReadWords(ones) && magfollow::ReadWords(ones) && handleap::On() && magfollow::On(), "... 1, and the word alone: on");
    char zero[] = "gloveease 0\nmagfollow 0\n";
    handleap::ReadWords(zero), magfollow::ReadWords(zero);
    Check(handleap::ReadWords(nullptr) && magfollow::ReadWords(nullptr) && handleap::On() && magfollow::On(), "... no file: both on again");
}

}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::string folder = buildfolder::With("guns\\m416.bin") + "\\guns\\";
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-v"))
            g_verbose = true;
        else
            folder = argv[i];
    }
    if (folder.back() != '\\' && folder.back() != '/')
        folder += '\\';
    TestPure();
    TestLetGo();
    TestGrip();
    TestAsked();
    int guns = 0;
    for (const char* gun : kGuns) {
        const std::string path = folder + gun + ".bin";
        if (!gunshape::Load(std::wstring(path.begin(), path.end()).c_str())) {
            std::printf("  (no shape %s: skipped)\n", path.c_str());
            ++g_skipped;
            continue;
        }
        const std::vector<Place> places = PlacesOf();
        if (places.empty()) {
            std::printf("  (%s: no body found: skipped)\n", gun);
            ++g_skipped;
            continue;
        }
        ++guns;
        for (const bool right : {false, true}) {
            TestThrough(gun, places, right);
            TestStart(gun, places, right);
            TestEnd(gun, places, right);
        }
        TestRandom(gun, places);
        TestAsBefore(gun, places);
        TestOffOnTheWay(gun, places);
        if (guns == 1)
            TestJump(places);
    }
    {  // A bad number in a hand's place: no way, and an answer at all (the steps along it had no end).
        const auto air = [](const float*, float) { return 1.0f; };
        const float at[3] = {}, none[3] = {std::nanf(""), 0, 0}, endless[3] = {INFINITY, 0, 0}, away[3] = {4.0e6f, 0, 0}, by[3] = {0.3f, 0, 0};
        const bool ends = !handleap::Straight(air, at, none, 0.0f) && !handleap::Straight(air, none, at, 0.0f) && !handleap::Straight(air, at, endless, 0.0f) && !handleap::Straight(air, away, at, 0.0f);
        Check(ends && handleap::Straight(air, at, by, 0.0f), "N1 straight to a place that is no number, endless or 4,000 km off: no way (%d); 30 cm through the air: a way", ends);
    }
    std::printf("%d checks, %d failed, %d skipped (%d guns)\n", g_checks, g_failed, g_skipped, guns);
    return g_failed;
}
