// A free hand stays outside a mounted gun's metal (src/turretmetal.h, src/gunshape.cpp's While, through src/collide.cpp as src/roofhands.inc runs it), without the game: an open glove, left and
// right, brought at 72 Hz to the handles, into the back plate, onto the lid, from under and from the side, each path
// going on 8 cm into the metal and back, and along the gun 3 cm in; the gun still, and swinging.
//   m1  each gun's shape: its handles' grip points (mountgun::kRoofGuns' rows) in it or within 5 mm of it, the gunner's eye and the air behind the handles not
//   m2  every path: no sphere of the glove deeper than 1.5 mm; without the rule 2 cm and more (the fault seen in the game, build 94)
//   m3  no leap: the glove never goes more than 2 cm farther in a picture than its hand did (but one back to a hand gone 20 cm from it: collide.cpp)
//   m4  away from the gun the glove is where its hand is
//   m5  the held gun's shape is asked again after it, and nothing at all is kept out before the shape is made
//   m6  hooked in: roofhands.inc's calls, the word, the gun's place in the room
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/collide.h"
#include "../src/gunshape.h"
#include "../src/handleap.h"
#include "../src/handpose.h"
#include "../src/roofgun.h"
#include "../src/turretmetal.h"

namespace {

int g_checks = 0, g_failed = 0;
void Report(const char* id, const char* what, bool ok, const char* format, ...) {
    char text[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::printf("%-4s %s  %s | %s\n", id, ok ? "PASS" : "FAIL", what, text);
    ++g_checks, g_failed += !ok;
}

constexpr float kDt = 1.0f / 72.0f;
// The left glove's way along its fingers and its palm's face in the gloves' bind space, and the free hand's fingers' spread (tools/collidetest.cpp's).
constexpr float kAlong[3] = {0.437f, -0.544f, 0.716f}, kPalmFace[3] = {-0.639f, -0.748f, -0.179f};
constexpr float kSpread = 0.7f;
float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

struct Glove {
    float bones[handpose::kBones][12];
    float palm[3] = {};
};
void Transform(const float* m, const float* p, float* o) {
    for (int i = 0; i < 3; ++i)
        o[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}
void Unit(float* v) {
    const float n = std::sqrt(Dot(v, v));
    for (int i = 0; i < 3; ++i)
        v[i] /= n;
}
void Cross(const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0]; }
Glove Make(float curl) {
    Glove g;
    handpose::Fingers fingers;
    for (float& c : fingers.curl)
        c = curl;
    fingers.spread = kSpread;
    handpose::Pose(fingers, 1.0f, g.bones);
    int count = 0, palms = 0;
    const collide::Sphere* s = collide::Spheres(count);
    for (int i = 0; i < count; ++i)
        if (s[i].finger == -1) {
            float c[3];
            Transform(g.bones[s[i].bone], s[i].centre, c);
            for (int k = 0; k < 3; ++k)
                g.palm[k] += c[k];
            ++palms;
        }
    for (float& v : g.palm)
        v /= static_cast<float>(palms);
    return g;
}
// The glove's place in the gun's frame: its fingers along `along`, its palm's face towards `face`, its palm at p.
void Place(const Glove& g, const float* along, const float* face, const float* p, float* m) {
    const auto frame = [](const float* a, const float* b, float (*u)[3]) {
        std::memcpy(u[0], a, 12), Unit(u[0]);
        const float d = Dot(b, u[0]);
        for (int k = 0; k < 3; ++k)
            u[1][k] = b[k] - d * u[0][k];
        Unit(u[1]), Cross(u[0], u[1], u[2]);
    };
    float u[3][3], v[3][3];
    frame(kAlong, kPalmFace, u), frame(along, face, v);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            m[i * 4 + j] = v[0][i] * u[0][j] + v[1][i] * u[1][j] + v[2][i] * u[2][j];
        m[i * 4 + 3] = p[i] - (m[i * 4] * g.palm[0] + m[i * 4 + 1] * g.palm[1] + m[i * 4 + 2] * g.palm[2]);
    }
}
float Deepest(const Glove& g, const float* m, const float* shift) {
    int count = 0;
    const collide::Sphere* s = collide::Spheres(count);
    float deep = -1.0f;
    for (int i = 0; i < count; ++i) {
        float c[3], p[3], d;
        Transform(g.bones[s[i].bone], s[i].centre, c), Transform(m, c, p);
        for (int k = 0; k < 3; ++k)
            p[k] += shift[k];
        if (gunshape::Distance(p, d))
            deep = std::max(deep, s[i].radius - d);
    }
    return deep;
}

struct Path {
    const char* name;
    float along[3], face[3];  // the left hand's: its fingers' way, its palm's face
    float through[3], way[3];  // its palm comes along `way` towards `through` (the gun's frame) till the glove first touches, on 8 cm, and back ...
    float slide;               // ... in between so far along the gun
};
// How far before `through` the glove first touches the gun, coming from 90 cm off (m; under 0: past it).
float FirstTouch(const Glove& g, const Path& p, const float* way, bool mirror, float mid) {
    const float none[3] = {};
    for (float s = 0.90f; s > -0.30f; s -= 0.002f) {
        float palm[3], m[12];
        for (int i = 0; i < 3; ++i)
            palm[i] = p.through[i] - way[i] * s;
        Place(g, p.along, p.face, palm, m);
        if (mirror) {
            for (int j = 0; j < 4; ++j)
                m[j] = -m[j];
            m[3] += 2.0f * mid;
        }
        if (Deepest(g, m, none) > 0.0f)
            return s;
    }
    return -1.0f;
}

float Dist(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return std::sqrt(Dot(d, d));
}

std::string Source(const char* name) {
    std::string best;
    for (const char* up : {"", "../", "../../", "../../../", "../../../../"}) {
        std::ifstream in(std::string(up) + name, std::ios::binary);
        if (in) {
            best.assign(std::istreambuf_iterator<char>(in), {});
            break;
        }
    }
    best.erase(std::remove(best.begin(), best.end(), '\r'), best.end());
    return best;
}

}  // namespace

int main() {
    const float none[3] = {};
    const Glove open = Make(0.0f), half = Make(0.35f);
    // m5's first half: nothing is kept out before the shape is made.
    bool early = false;
    {
        const gunshape::While w("the Abrams' M2", turretmetal::kAbrams, static_cast<int>(std::size(turretmetal::kAbrams)));
        float d;
        const float in[3] = {0.0635f, 0.086f, -0.452f};
        early = w.ready || gunshape::Distance(in, d);
    }
    float worst = -1.0f, before = -1.0f, leap = 0.0f, idle = 0.0f, slowest = 0.0f;
    const char *worstAt = "", *leapAt = "";
    int leaps[2] = {}, counted[2] = {};  // (onto the gun; along it)
    int worstMount = 0, worstSide = 0, leapMount = 0, leapSide = 0;
    float worstT = 0.0f, leapT = 0.0f;
    int paths = 0, hitched = 0, across[2] = {}, swung = 0, stuck[2] = {};
    float longest[2] = {}, swungIn = -1.0f, swungStep = 0.0f;
    float farthest[2] = {};
    bool held = true;
    for (int mount = 0; mount < roofgun::kMountCount; ++mount) {
        const turretmetal::Metal* metal = turretmetal::Of(mount);
        mountgun::Geometry geo;
        const bool rows = metal && roofgun::GeometryOf(mount, roofgun::Words{}, geo);
        for (int k = 0; k < 400; ++k) {
            const gunshape::While w(metal->name, metal->boxes, metal->count);
            if (w.ready)
                break;
            Sleep(10);
        }
        const gunshape::While shape(metal->name, metal->boxes, metal->count);
        float at[2] = {1, 1}, eye = 0.0f, behind = 1.0f;
        for (int s = 0; s < 2 && rows; ++s) {
            const float p[3] = {geo.handle[s].x, geo.handle[s].y, geo.handle[s].z}, b[3] = {p[0], p[1], p[2] - 0.05f};
            float d = 1.0f;
            gunshape::Distance(p, d), at[s] = d;
            if (gunshape::Distance(b, d))
                behind = std::min(behind, d);
        }
        const float e[3] = {geo.camera.x, geo.camera.y, geo.camera.z};
        const bool eyeOut = !gunshape::Distance(e, eye) || eye > 0.03f;
        Report("m1", metal->name, shape.ready && rows && at[0] < 0.005f && at[1] < 0.005f && eyeOut && behind > 0.010f, "its handles' grip points %.1f and %.1f mm in the metal, 5 cm behind them %.1f mm of air",
               -at[0] * 1000.0f, -at[1] * 1000.0f, behind * 1000.0f);
        if (!shape.ready || !rows)
            continue;
        const float hx = geo.handle[0].x, hy = geo.handle[0].y, hz = geo.handle[0].z, mid = 0.5f * (geo.handle[0].x + geo.handle[1].x);
        // (a hand moving about in the free air 25 cm behind the handles)
        {
            collide::State state;
            for (float t = 0.0f; t < 1.0f; t += kDt) {
                const float along[3] = {0, 0.2f, 1}, face[3] = {-1, 0, 0}, palm[3] = {mid + 0.12f * std::sin(t * 9.0f), hy + 0.10f * std::cos(t * 7.0f), hz - 0.36f};
                float m[12], shift[3] = {}, touch[3];
                Place(open, along, face, palm, m);
                collide::KeepOut(open.bones, m, state, shift, touch, kDt);
                idle = std::max(idle, std::sqrt(Dot(shift, shift)));
            }
        }
        const Path list[] = {
            {"at its handle, the palm ahead, the fingers up", {0, 1, 0.3f}, {0, 0, 1}, {hx, hy, hz}, {0, 0, 1}, 0},
            {"beside its handle, the fingers ahead", {0, 0, 1}, {-1, 0, 0}, {hx + 0.03f, hy, hz}, {0, 0, 1}, 0},
            {"between the handles, the fingers ahead (the game's picture of build 94)", {-0.2f, 0.1f, 1}, {0, -1, 0}, {mid + 0.03f, hy, hz}, {0, 0, 1}, 0},
            {"down on its lid", {0, 0, 1}, {0, -1, 0}, {mid, hy, hz + 0.18f}, {0, -1, 0}, 0},
            {"up from under it", {0, 0, 1}, {0, 1, 0}, {mid, hy, hz + 0.18f}, {0, 1, 0}, 0},
            {"from the side", {0, 0.2f, 1}, {-1, 0, 0}, {mid, hy - 0.02f, hz + 0.22f}, {-1, 0, 0}, 0},
            {"from the side into its handle", {0, 0.2f, 1}, {-1, 0, 0}, {hx, hy, hz - 0.01f}, {-1, 0, 0}, 0},
            {"over its lid, along it", {0, 0, 1}, {0, -1, 0}, {mid, hy, hz + 0.05f}, {0, -1, 0}, 0.30f},
            {"along its side", {0, 0, 1}, {-1, 0, 0}, {mid, hy, hz + 0.05f}, {-1, 0, 0}, 0.30f},
        };
        for (const Path& p : list)
            for (int side = 0; side < 2; ++side)
                for (const Glove* g : {&open, &half})
                    for (int swing = 0; swing < 2; ++swing) {
                        const float to = FirstTouch(*g, p, p.way, side == 1, mid);
                        if (to < 0.0f)
                            continue;
                        ++paths;
                        collide::State state;
                        handleap::Drawn drawnBy;
                        float pathLeap = 0.0f, pathLeapT = 0.0f;
                        float last[3] = {}, lastHand[3] = {};
                        bool have = false;
                        for (float t = 0.0f; t < 1.8f; t += kDt) {
                            // 12 cm before the first touch, on to 8 cm past it (along the gun: 3 cm), and back; half a second each way.
                            const auto ease = [](float u) { return u <= 0.0f ? 0.0f : u >= 1.0f ? 1.0f : u * u * (3.0f - 2.0f * u); };
                            const float in = ease(t / 0.5f) - ease((t - 1.2f) / 0.5f), on = ease((t - 0.5f) / 0.35f) - ease((t - 0.85f) / 0.35f);
                            float palm[3], m[12], shift[3] = {}, touch[3];
                            for (int i = 0; i < 3; ++i)
                                palm[i] = p.through[i] - p.way[i] * (to + 0.12f - (p.slide != 0.0f ? 0.15f : 0.20f) * in) + (i == 2 ? p.slide * on : 0.0f);
                            float along[3], face[3];
                            std::memcpy(along, p.along, 12), std::memcpy(face, p.face, 12);
                            // (the gun swinging under the hand: the hand's place in the gun turned back round the pivot, 34 degrees a second at the most)
                            const float a = swing ? 0.12f * std::sin(t * 5.0f) : 0.0f, c = std::cos(a), sn = std::sin(a);
                            const auto turn = [&](float* v) {
                                const float x = v[0] * c - v[2] * sn, z = v[0] * sn + v[2] * c;
                                v[0] = x, v[2] = z;
                            };
                            turn(palm), turn(along), turn(face);
                            Place(*g, along, face, palm, m);
                            // The right hand's: the left's seen in a mirror between the handles, as KeepOutOfGunRight gives it (its spheres on the left's bones, their place a mirror's).
                            if (side) {
                                for (int j = 0; j < 4; ++j)
                                    m[j] = -m[j];
                                m[3] += 2.0f * mid;
                            }
                            before = std::max(before, Deepest(*g, m, none));
                            LARGE_INTEGER f, q0, q1;
                            QueryPerformanceFrequency(&f), QueryPerformanceCounter(&q0);
                            collide::KeepOut(g->bones, m, state, shift, touch, kDt);
                            QueryPerformanceCounter(&q1);
                            slowest = std::max(slowest, static_cast<float>(q1.QuadPart - q0.QuadPart) * 1000.0f / static_cast<float>(f.QuadPart));
                            const float deep = Deepest(*g, m, shift);
                            // (as it's drawn: hands.cpp's LeapShift)
                            handleap::Shift step;
                            step.on = true, step.fresh = state.leap.fresh, step.quick = false, step.seconds = kDt;
                            const float solved[3] = {shift[0], shift[1], shift[2]};
                            handleap::Step(drawnBy, step, solved, shift);
                            if (deep > worst)
                                worst = deep, worstAt = p.name, worstMount = mount, worstSide = side, worstT = t;
                            float hand[3], drawn[3];
                            Transform(m, g->palm, hand);
                            for (int i = 0; i < 3; ++i)
                                drawn[i] = hand[i] + shift[i];
                            if (have) {
                                float dh[3], dd[3];
                                for (int i = 0; i < 3; ++i)
                                    dh[i] = hand[i] - lastHand[i], dd[i] = drawn[i] - last[i];
                                const float more = std::sqrt(Dot(dd, dd)) - std::sqrt(Dot(dh, dh));
                                if (more > pathLeap)
                                    pathLeap = more, pathLeapT = t;
                                if (more > leap)
                                    leap = more, leapAt = p.name, leapMount = mount, leapSide = side, leapT = t;
                            }
                            have = true;
                            std::memcpy(last, drawn, 12), std::memcpy(lastHand, hand, 12);
                        }
                        leaps[p.slide != 0.0f] += pathLeap > 0.02f, counted[p.slide != 0.0f] += 1;
                        if (pathLeap > 0.010f && std::getenv("METAL_ALL"))
                            std::printf("     %s, %s, %s hand, fingers %s%s: %.0f mm at %.2f s\n", metal->name, p.name, side ? "right" : "left", g == &open ? "open" : "half bent", swing ? ", swinging" : "",
                                        pathLeap * 1000.0f, pathLeapT);
                    }
        // A hand pushed in past the gun's middle, and a picture that takes 0.15 s: the glove stays on its side of the gun. Begun afresh there (as before 2026-12-23) it came out on the other.
        for (int side = 0; side < 2; ++side)
            for (const Path& p : list) {
                const float to = p.slide != 0.0f ? -1.0f : FirstTouch(open, p, p.way, side == 1, mid);
                if (to < 0.0f)
                    continue;
                ++hitched;
                for (int anew = 0; anew < 2; ++anew) {
                    collide::State state;
                    float was[3] = {}, is[3] = {};
                    const auto drawn = [&](float t, float dt, float* out) {
                        float palm[3], m[12], shift[3] = {}, touch[3];
                        const float u = t < 0.6f ? t / 0.6f : 1.0f, in = u * u * (3.0f - 2.0f * u);
                        for (int i = 0; i < 3; ++i)
                            palm[i] = p.through[i] - p.way[i] * (to + 0.12f - 0.25f * in);  // (12 cm before the first touch, on to 13 past it)
                        Place(open, p.along, p.face, palm, m);
                        if (side) {
                            for (int j = 0; j < 4; ++j)
                                m[j] = -m[j];
                            m[3] += 2.0f * mid;
                        }
                        collide::KeepOut(open.bones, m, state, shift, touch, dt);
                        Transform(m, open.palm, out);
                        for (int i = 0; i < 3; ++i)
                            out[i] += shift[i];
                    };
                    for (float t = 0.0f; t < 0.8f; t += kDt)
                        drawn(t, kDt, was);
                    if (anew)
                        collide::Reset(state);
                    drawn(0.95f, 0.1f, is);
                    for (float t = 0.95f; t < 1.2f; t += kDt)
                        drawn(t, kDt, is);
                    const float d[3] = {is[0] - was[0], is[1] - was[1], is[2] - was[2]}, far_ = std::sqrt(Dot(d, d));
                    across[anew] += far_ > 0.05f, farthest[anew] = std::max(farthest[anew], far_);
                }
            }
        // The gun swung onto a free hand at rest and past it, and held there: the hand clear on its other side, the glove pushed along on this one. Back on the hand soon, round the gun, never through it.
        for (int side = 0; side < 2; ++side)
            for (float along : {0.10f, 0.16f, 0.22f}) {
                const Path over = {"swung onto the hand", {0, 0.2f, 1}, {-1, 0, 0}, {mid, hy - 0.02f, hz + along}, {-1, 0, 0}, 0};
                const float other[3] = {1, 0, 0}, from = FirstTouch(open, over, over.way, side == 1, mid), to = FirstTouch(open, over, other, side == 1, mid);
                if (from < 0.0f || to < 0.0f)
                    continue;
                ++swung;
                for (int soon = 0; soon < 2; ++soon) {
                    collide::State state;
                    float clearAt = -1.0f, backAt = -1.0f, last[3] = {};
                    for (float t = 0.0f; t < 1.6f; t += kDt) {
                        const float u = std::min(t / 0.3f, 1.0f), in = u * u * (3.0f - 2.0f * u);
                        float palm[3] = {mid + (from + 0.03f) - (from + to + 0.05f) * in, over.through[1], over.through[2]}, m[12], shift[3] = {}, touch[3], is[3];
                        Place(open, over.along, over.face, palm, m);
                        if (side) {
                            for (int j = 0; j < 4; ++j)
                                m[j] = -m[j];
                            m[3] += 2.0f * mid;
                        }
                        state.leap.round = soon ? 0.15f : 0.0f;
                        collide::KeepOut(open.bones, m, state, shift, touch, kDt);
                        const float far_ = std::sqrt(Dot(shift, shift));
                        if (soon)
                            swungIn = std::max(swungIn, Deepest(open, m, shift));
                        Transform(m, open.palm, is);
                        for (int i = 0; i < 3; ++i)
                            is[i] += shift[i];
                        if (soon && t > 0.0f)
                            swungStep = std::max(swungStep, Dist(is, last));
                        std::memcpy(last, is, 12);
                        if (clearAt < 0.0f && u >= 1.0f && Deepest(open, m, none) <= 0.0f)
                            clearAt = t;
                        if (clearAt >= 0.0f && backAt < 0.0f && far_ < 0.005f)
                            backAt = t;
                    }
                    const float took = clearAt < 0.0f ? 9.0f : backAt < 0.0f ? 1.6f - clearAt : backAt - clearAt;
                    longest[soon] = std::max(longest[soon], took), stuck[soon] += took > 0.5f;
                }
            }
        held = held && shape.ready;
    }
    Report("m8", "the gun swung onto a free hand and past it: the hand clear on the other side has its glove back within half a second, round the gun; before, not till it was 20 cm off", swung > 0 && stuck[0] > 0 && stuck[1] == 0 &&
           longest[1] < 0.5f && swungIn < 0.0015f && swungStep < 0.12f,
           "%d swings: %.2f s at the longest, %.2f mm in, %.0f mm the longest step; before %d of them stuck, %.2f s and more", swung, longest[1], swungIn * 1000.0f, swungStep * 1000.0f, stuck[0], longest[0]);
    Report("m7", "a picture that takes 0.15 s, the hand pushed in past the middle: the glove stays on its side of the gun; begun afresh there it was on the other", across[0] == 0 && farthest[0] < 0.01f && across[1] > 0,
           "%d of %d pushes across, %.1f mm at the most; begun afresh %d, %.0f mm", across[0], hitched, farthest[0] * 1000.0f, across[1], farthest[1] * 1000.0f);
    Report("m2", "no path takes a finger into the metal", worst < 0.0015f && before > 0.02f, "%.2f mm at the deepest of %d paths (%s, %s, the %s hand, at %.2f s); without the rule %.0f mm", worst * 1000.0f, paths,
           worstAt, turretmetal::Of(worstMount)->name, worstSide ? "right" : "left", worstT, before * 1000.0f);
    Report("m3", "no leap of the glove onto the gun, nor along it but for a rare one (3 cm in, 1.3 m/s, over a part that stands out)", leaps[0] == 0 && leaps[1] <= counted[1] / 50,
           "%d of %d onto it, %d of %d along it; the farthest %.1f mm more than its hand went in a picture (%s, %s, the %s hand, at %.2f s); the slowest picture %.2f ms", leaps[0], counted[0],
           leaps[1], counted[1], leap * 1000.0f, leapAt, turretmetal::Of(leapMount)->name, leapSide ? "right" : "left", leapT, slowest);
    Report("m4", "off the gun the glove is where its hand is", idle < 0.0005f, "%.2f mm", idle * 1000.0f);
    float d;
    const float in[3] = {0.0635f, 0.086f, -0.452f};
    Report("m5", "no shape before it's made, none left when it's done with", !early && held && !gunshape::Distance(in, d), "early %d, after %d", early, gunshape::Distance(in, d));
    const std::string roof = Source("src/roofhands.inc"), run = Source("src/roofrun.cpp"), words = Source("src/turretwords.h");
    const auto has = [](const std::string& s, const char* t) { return s.find(t) != std::string::npos; };
    const size_t left = roof.find("KeepOutOfGun(t, gunView, fingers, touch, dt, !held, out.glove[0], true, held);"), right = roof.find("KeepOutOfGunRight(gunView, drawn, fingers, width, off, touch, dt, !held, true, held);"),
                 arms = roof.find("PlaceForearms(t, fromHead, toView, false);");
    Report("m6", "hooked in: both hands before their arms are solved, only while neither holds the gun; the word; the gun in the room by the build's own head",
           left != std::string::npos && right != std::string::npos && arms != std::string::npos && left < arms && right < arms && has(roof, "turretwords::On(turretwords::kMetal) && roofrun::GunInRoom(gunRoom, mount)") &&
               has(run, "rec.haveHead = camera::FrameHead(rec.head);") && has(words, "\"turretmetal\"") && has(roof, "if (!shape.ready || !s_metal || (gunNow && !lately))") &&
               has(roof, "const turretmetal::Metal* const metal = gunNow || gunKept ? turretmetal::Of(mount) : nullptr;"),
           "%d %d %d", left != std::string::npos, right != std::string::npos, arms != std::string::npos);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
