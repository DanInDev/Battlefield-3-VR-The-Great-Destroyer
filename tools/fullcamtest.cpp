// The targeting pod and the drone seen from inside (src/fullcam.h, header only, as src/fullcamrun.cpp runs it), without the game. The picture is followed all
// the way: a direction of the world through the eye's camera as views.cpp builds it (jetseat::EyeRows on fullcam::FrameFor's frame, the angle DrawnFov's) into
// the picture, and out of the headset where xr_runtime.cpp says the picture was seen from (the middle's turn, the usual angle).
//   p1  life size: every direction of the world comes out where it is, whatever the head's turn and roll
//   p2  enlarged 6 and 30 times: a flat picture (x, y) -> (M x, M y), and with the head turning within kStill of its middle nothing in it moves at all
//   p3  a head sweeping 60 degrees to each side: what it looks at stays where it is; no jump anywhere; the middle never more than kStill off the head
//   p4  the roll: the picture stays level in the room as the head tips
//   p5  a fast turn of the head: the picture's middle with it (the edge carried on is left for the picture's lateness), still nothing it looks at slides
//   z1  the left trigger: life size, 24 degrees, 5 (one press of the game's key), life size (one more); held as the seat is taken; the game's answer missed;
//       the drone's two steps, no key; the numbers of times
//   e1  the camera's steps of 30 a second against 72 pictures: a slow turn even, under 50 ms behind; standing still shown exactly; a camera turning with every
//       picture not held back; a cut at once; builds with no reading
//   e2  a camera new in every build, its pictures 14 and 28 ms apart: shown as it is read, to the bit; a tenth of the readings missing: the same
//   e3  a pod turning by steps in a jet that turns with every build: the jet's turn whole, the pod's evened; one turning with every build in it: as it is read
//   v1  the camera's swing for the VIGNETTE: none still or slow, by the turn as it is seen
//   s1  the stick: the pad's value turns the pod at the rate wanted by its measured table; the view goes by at 60 degrees a second at most; life size as before
//   h1  the symbols: the same direction in both eyes, on the picture's middle, the same size at every step and at both distances they hang at, some 60 degrees across
//   b1  the boxes' layer on an enlarged picture: a target's box comes out at the target in both eyes
//   r1  the dark rim's amount taken out, a short block left alone
//   w1  the words; w2 the wiring, read from src
// Usage: fullcamtest [from the project's folder or a worktree]. The exit code is the number of failed checks.

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/fullcam.h"
#include "../src/jethud.h"

using namespace fullcam;

namespace {

int g_failed = 0, g_passed = 0;
void Check(bool ok, const char* what, double a = 0, double b = 0, double c = 0) {
    std::printf("%s  %s", ok ? "ok    " : "FAILED", what);
    if (a != 0 || b != 0 || c != 0)
        std::printf("  (%.6g %.6g %.6g)", a, b, c);
    std::printf("\n");
    ++(ok ? g_passed : g_failed);
}

Quat Ypr(float yaw, float pitch, float roll) {  // degrees; yaw to the left, pitch up
    const Quat y{0, std::sin(yaw * kDeg / 2), 0, std::cos(yaw * kDeg / 2)}, p{std::sin(pitch * kDeg / 2), 0, 0, std::cos(pitch * kDeg / 2)},
        r{0, 0, std::sin(roll * kDeg / 2), std::cos(roll * kDeg / 2)};
    return Mul(Mul(y, p), r);
}
constexpr float kEye = 105.9f * kDeg;

// The game's camera in a jet banking over the ground.
jetseat::Frame GameFrame(int hand = 1) {
    float r[9];
    ToRows(Ypr(37, -48, 21), r);
    jetseat::Frame f;
    for (int i = 0; i < 3; ++i)
        f.right[i] = r[i] * hand, f.up[i] = r[3 + i], f.back[i] = r[6 + i];
    return f;
}

// A direction (x, y, -1) from the game camera's middle, as the headset shows it in the room, for a picture's middle.
bool Shown(const jetseat::Frame& game, const Quat& middle, float magnify, float x, float y, float out[3]) {
    jetseat::Frame given;
    FrameFor(game, middle, magnify, given);
    float m16[16] = {};
    const float q[4] = {middle.x, middle.y, middle.z, middle.w};
    jetseat::EyeRows(given, q, m16);
    const float l = std::sqrt(x * x + y * y + 1), room[3] = {x / l, y / l, -1 / l};
    float w[3];
    jetseat::OutOfJet(game, room, w);
    const float v[3] = {jetseat::Dot3(w, m16), jetseat::Dot3(w, m16 + 4), jetseat::Dot3(w, m16 + 8)};
    if (!(v[2] < -1e-4f))
        return false;
    const float drawn = TanHalf(DrawnFov(kEye, magnify)), told = TanHalf(kEye);
    const float px = v[0] / -v[2] / drawn, py = v[1] / -v[2] / drawn;
    float d[3] = {px * told, py * told, -1};
    const float k = std::sqrt(d[0] * d[0] + d[1] * d[1] + 1);
    for (float& a : d)
        a /= k;
    Turn(middle, d, out);
    return true;
}
float Between(const float* a, const float* b) {
    float c[3];
    jetseat::Cross3(a, b, c);
    return std::atan2(std::sqrt(jetseat::Dot3(c, c)), jetseat::Dot3(a, b)) / kDeg;
}

void Pictures() {
    float worst = 0;
    for (int hand : {1, -1})
        for (float yaw = -170; yaw <= 170; yaw += 34)
            for (float pitch = -80; pitch <= 80; pitch += 40)
                for (float roll = -40; roll <= 40; roll += 40) {
                    Middle m;
                    const Quat head = Ypr(yaw, pitch, roll), at = MiddleStep(m, head, false);
                    float f[3], ahead[3] = {0.2f, 0.3f, -1}, back[3];
                    Turn(head, ahead, f);
                    if (f[2] > -0.05f)
                        continue;  // (this test's points are given by the camera's own middle)
                    float s[3];
                    if (Shown(GameFrame(hand), at, 1, f[0] / -f[2], f[1] / -f[2], s)) {
                        for (int i = 0; i < 3; ++i)
                            back[i] = f[i];
                        worst = std::max(worst, Between(s, back));
                    }
                }
    Check(worst < 0.01f, "p1 life size: the world where it is, degrees off at the worst", worst);

    for (float M : {6.2f, 30.3f}) {
        float flat = 0, moved = 0;
        for (float x = -0.9f; x <= 0.9f; x += 0.45f)
            for (float y = -0.9f; y <= 0.9f; y += 0.45f) {
                const float want[3] = {x, y, -1};
                Middle m;
                float first[3];
                Shown(GameFrame(), MiddleStep(m, Ypr(0, 0, 0), true), M, x / M, y / M, first);
                flat = std::max(flat, Between(first, want));
                for (int i = 0; i < 40; ++i) {  // a head within 2.9 degrees, any way
                    const float a = 0.7f * i, r = 2.9f * (i % 5) / 4;
                    float s[3];
                    Shown(GameFrame(), MiddleStep(m, Ypr(r * std::cos(a), r * std::sin(a), 0), true), M, x / M, y / M, s);
                    moved = std::max(moved, Between(s, first));
                }
            }
        Check(flat < 0.01f, "p2 enlarged: a flat picture M times as large, degrees off at the worst", M, flat);
        Check(moved < 0.01f, "p2 enlarged: nothing moves with the head within 3 degrees of the middle", M, moved);
    }

    for (float M : {6.2f, 30.3f}) {
        // Swept to each side at 0.5 degrees a picture: the point the head looks at now, next picture: where is it?
        Middle m;
        float slid = 0, side = 0, off = 0, jump = 0;
        for (float yaw = -60; yaw < 60; yaw += 0.5f) {
            const Quat head = Ypr(yaw, 12, 0), next = Ypr(yaw + 0.5f, 12, 0);
            Middle now = m;
            const Quat at = MiddleStep(now, head, true);
            off = std::max(off, Angle(at, head) / kDeg);
            Middle then = now;
            const Quat after = MiddleStep(then, next, true);
            if (yaw > -60)
                jump = std::max(jump, Angle(at, after) / kDeg);
            // The points seen at the head's middle and 30 degrees beside it: found by turning back through the picture.
            for (float beside : {0.0f, 30.0f}) {
                const float looks[3] = {-std::sin(beside * kDeg), 0, -std::cos(beside * kDeg)};
                float d[3], in[3], w[3];
                Turn(head, looks, d);
                Turn(Back(at), d, in);
                const float cam[3] = {in[0] / -in[2] / M, in[1] / -in[2] / M, -1};
                Turn(CameraFor(at, M), cam, w);
                float s0[3], s1[3];
                Shown(GameFrame(), at, M, w[0] / -w[2], w[1] / -w[2], s0);
                Shown(GameFrame(), after, M, w[0] / -w[2], w[1] / -w[2], s1);
                (beside == 0 ? slid : side) = std::max(beside == 0 ? slid : side, Between(s0, s1));
            }
            m = now;
        }
        Check(off < 3.01f, "p3 the picture's middle at most 3 degrees off the head", M, off);
        Check(jump < 0.51f, "p3 ... and never faster than the head", M, jump);
        Check(slid < 0.05f, "p3 a head's step of 0.5 degrees, 60 degrees to each side: what it looks at slides, degrees", M, slid);
        Check(side < 0.2f, "p3 ... and what is 30 degrees beside that", M, side);
    }
    {
        Middle m;
        float a[3], b[3];
        MiddleStep(m, Ypr(8, 5, 0), true);
        Shown(GameFrame(), MiddleStep(m, Ypr(8, 5, 0), true), 6.2f, 0.05f, 0.02f, a);
        Shown(GameFrame(), MiddleStep(m, Ypr(8, 5, 25), true), 6.2f, 0.05f, 0.02f, b);
        Check(Between(a, b) < 0.15f, "p4 the head tipped 25 degrees: the picture stays as it stands, degrees", Between(a, b));
    }
    for (float M : {4.2f, 30.3f}) {
        // At rest off the middle, then 200 degrees a second (up to it in 0.1 s) for half a second, then still.
        Middle m;
        const float dt = 1.0f / 72.0f;
        MiddleStep(m, Ypr(-40, 5, 0), true, dt);
        float yaw = -40, speed = 0, off = 0, slid = 0, after = 0;
        for (int i = 0; i < 100; ++i) {
            const float t = i * dt;
            speed = t < 0.1f ? 2000.0f * t : t < 0.5f ? 200.0f : std::max(0.0f, 200.0f - 2000.0f * (t - 0.5f));
            const Quat was = Ypr(yaw, 5, 0);
            const Quat at = m.at;
            yaw += speed * dt;
            const Quat now = MiddleStep(m, Ypr(yaw, 5, 0), true, dt);
            if (t > 0.2f && t < 0.5f)
                off = std::max(off, Angle(now, m.head) / kDeg);
            if (t > 0.7f)
                after = std::max(after, Angle(at, now) / kDeg);
            // What the head looked at a picture ago, now.
            float in[3], w[3], s0[3], s1[3];
            const float ahead[3] = {0, 0, -1};
            float d[3];
            Turn(was, ahead, d);
            Turn(Back(at), d, in);
            const float cam[3] = {in[0] / -in[2] / M, in[1] / -in[2] / M, -1};
            Turn(CameraFor(at, M), cam, w);
            Shown(GameFrame(), at, M, w[0] / -w[2], w[1] / -w[2], s0);
            Shown(GameFrame(), now, M, w[0] / -w[2], w[1] / -w[2], s1);
            slid = std::max(slid, Between(s0, s1));
        }
        Check(off < 0.2f, "p5 a turn of 200 degrees a second: the middle with the head, degrees off", M, off);
        Check(slid < 0.12f && after < 0.01f, "p5 ... what it looked at slides, degrees a picture (the picture goes by at 2.8); still again after", M, slid, after);
    }
}

void Zooms() {
    using podscreen::Zoom;
    fullcam::Zoom z;
    Zoom game = Zoom::kOut;
    double now = 0;
    bool keyWas = false;
    int presses = 0;
    bool deaf = false;
    const auto run = [&](bool pull, double seconds) {
        for (double t = 0; t < seconds; t += 1.0 / 72) {
            now += 1.0 / 72;
            const bool key = fullcam::ZoomStep(z, pull, game, true, now);
            if (key && !keyWas) {
                ++presses;
                if (!deaf)
                    game = game == Zoom::kIn ? Zoom::kOut : Zoom::kIn;  // (the game toggles)
            }
            keyWas = key;
        }
    };
    z.pulled = true;
    run(true, 1);
    Check(z.step == Step::kLife && presses == 0, "z1 a trigger held as the seat is taken does nothing");
    run(false, 0.2);
    run(true, 0.3);
    Check(z.step == Step::kView && presses == 0 && game == Zoom::kOut, "z1 the first pull: the game's view of 24 degrees, no key of the game's");
    run(false, 0.2);
    run(true, 2);
    Check(z.step == Step::kClose && presses == 1 && game == Zoom::kIn, "z1 the second, held 2 s: its close view, one press");
    run(false, 1);
    run(true, 0.1);
    Check(z.step == Step::kLife && presses == 2 && game == Zoom::kOut, "z1 the third: life size at once, the game's zoom out again");
    run(false, 1);
    deaf = true;
    run(true, 0.1), run(false, 0.3), run(true, 0.1), run(false, 0.2);
    Check(z.step == Step::kClose, "z1 (the game hasn't answered yet)");
    run(false, 1);
    Check(z.step == Step::kView, "z1 the game never zoomed: its wide view is what is shown");
    deaf = false;
    game = Zoom::kIn;  // (by itself)
    run(false, 1);
    Check(z.step == Step::kClose, "z1 the game zoomed by itself: told");
    fullcam::Zoom d;
    bool key = false;
    std::string steps;
    for (int i = 0; i < 3; ++i) {
        key |= fullcam::ZoomStep(d, true, Zoom::kOut, false, i), key |= fullcam::ZoomStep(d, false, Zoom::kOut, false, i + 0.5);
        steps += static_cast<char>('0' + static_cast<int>(d.step));
    }
    Check(steps == "101" && !key, "z1 the drone: its view over the whole view and back, no key");
    const float a = Magnify(Step::kView, kEye, 24 * kDeg), b = Magnify(Step::kClose, kEye, 5 * kDeg), c = Magnify(Step::kView, kEye, 35 * kDeg);
    Check(a > 6.1f && a < 6.4f && b > 30 && b < 30.5f && c > 4.1f && c < 4.3f, "z1 times life size: 24, 5 and 35 degrees over 105.9", a, b, c);
    Check(Magnify(Step::kLife, kEye, 5 * kDeg) == 1 && Magnify(Step::kView, 0, 1) == 1 && Magnify(Step::kView, kEye, 0) == 1, "z1 life size, and nothing known: once");
}

void Evening() {
    // A pod turning at 4 degrees a second, its angle stepped at 30 a second (the steps falling a little early and late), 72 pictures a second.
    for (float rate : {0.5f, 4.0f, 30.0f}) {
        Even e;
        float last = 0, worst = 0, least = 1e9f, lag = 0;
        for (int i = 0; i < 72 * 4; ++i) {
            const double t = i / 72.0;
            const double tick = std::floor(t * 30 + 0.13 * std::sin(i * 1.7)) / 30;
            const Quat r = Ypr(static_cast<float>(rate * tick), 0, 0);
            const Quat s = EvenStep(e, &r, t);
            float v[3];
            Vector(s, v);
            const float yaw = v[1] / kDeg;
            if (i > 72) {
                worst = std::max(worst, yaw - last), least = std::min(least, yaw - last);
                lag = std::max(lag, static_cast<float>(t - 0.5 / 30) - yaw / rate);
            }
            last = yaw;
        }
        const float even = rate / 72;
        Check(worst < 1.5f * even && least > 0.5f * even, "e1 a turn by steps of 30 a second: each picture's step against the even one (without: 0 and 2.4)", rate, least / even, worst / even);
        Check(lag < 0.050f, "e1 ... behind, seconds", rate, lag);
    }
    {
        Even e;
        const Quat a = Ypr(10, -20, 5), b = Ypr(11, -20, 5);
        for (int i = 0; i < 10; ++i)
            EvenStep(e, &a, i / 72.0);
        const Quat still = EvenStep(e, &a, 1);
        Check(Angle(still, a) == 0 || Angle(still, a) < 1e-6f, "e1 standing still: exactly the game's");
        EvenStep(e, &b, 1.01);
        const Quat there = EvenStep(e, &b, 1.08);
        Check(Angle(there, b) < 1e-6f, "e1 stopped: there within 70 ms");
        const Quat far_ = Ypr(80, 0, 0);
        Check(Angle(EvenStep(e, &far_, 1.1), far_) < 1e-6f, "e1 a cut: at once");
        Check(Angle(EvenStep(e, nullptr, 1.2), far_) < 1e-6f, "e1 a build with no reading: the last one stays");
        Even none;
        EvenStep(none, nullptr, 1);
        Check(!none.have, "e1 no reading ever: nothing");
    }
    {
        Even e;
        float behind = 0;
        for (int i = 0; i < 200; ++i) {
            const Quat r = Ypr(i * 0.3f, 0, 0);
            const Quat s = EvenStep(e, &r, i / 72.0);
            if (i > 60)
                behind = std::max(behind, Angle(s, r));
        }
        Check(behind < 1e-5f, "e1 a camera that turns with every picture: not held back", behind);
    }
    // The drone's: a new reading in every build, the pictures as they came in the game (72 a second with one in three or one in five missed; 40 to 60 a second).
    for (int missing : {0, 10})
        for (int every : {3, 5, 2}) {
            Even e;
            double t = 0;
            float off = 0, jump = 0, last = 0, lastRaw = 0;
            unsigned r = 7;
            for (int i = 0; i < 600; ++i) {
                r = r * 1103515245u + 12345u;
                t += ((r >> 16) % every == 0 ? 2 : 1) / 72.0;
                const Quat q = Ypr(static_cast<float>(5.5 * t), 0, 0);
                const bool read = !missing || (r >> 8) % missing != 0;
                const Quat s = EvenStep(e, read ? &q : nullptr, t);
                float v[3];
                Vector(s, v);
                if (i > 20) {
                    if (read)
                        off = std::max(off, Angle(s, q) / kDeg);
                    jump = std::max(jump, std::fabs((v[1] / kDeg - last) - (static_cast<float>(5.5 * t) - lastRaw)));
                }
                last = v[1] / kDeg, lastRaw = static_cast<float>(5.5 * t);
            }
            Check(off < 0.001f && !e.steps && (missing || jump < 0.001f), missing ? "e2 ... one in ten not read: the others as they are read" : "e2 a camera new in every build, 14 and 28 ms pictures: as it is read, degrees off, a picture's jump",
                  every, off, jump);
        }
    // The pod's: 8 degrees a second by steps of 30 a second in a jet that turns with every build; and one that turns with every build itself.
    for (float jetRate : {0.5f, 3.0f, 25.0f})
        for (bool stepped : {true, false}) {
            Even e;
            float worst = 0, least = 1e9f, raw = 0, last[3] = {}, off = 0;
            Quat before;
            const float even = 8.0f / 72;
            float lastRaw = 0;
            for (int i = 0; i < 72 * 4; ++i) {
                const double t = i / 72.0;
                const Quat jet = Mul(Ypr(20, 10, 0), Ypr(static_cast<float>(jetRate * t), 0, 0));
                const float turned = static_cast<float>(8 * (stepped ? std::floor(t * 30 + 0.13 * std::sin(i * 1.7)) / 30 : t));
                const Quat in = Ypr(turned, 0, 0), reading = Mul(jet, in);
                const Quat s = EvenOn(e, &jet, &reading, t);
                float v[3];
                Vector(Mul(Back(before), s), v);
                if (i > 72) {
                    const float step = v[1] / kDeg - jetRate / 72;
                    worst = std::max(worst, step), least = std::min(least, step), raw = std::max(raw, turned - lastRaw);
                    if (!stepped)
                        off = std::max(off, Angle(s, reading) / kDeg);
                }
                before = s, lastRaw = turned;
                (void)last;
            }
            if (stepped)
                Check(worst < 1.6f * even && least > 0.4f * even && e.steps, "e3 the pod by steps in a turning jet: its steps against the even one (without: 0 and 2.4)", jetRate, least / even, worst / even);
            else
                Check(off < 0.001f && !e.steps, "e3 ... turning with every build itself: as it is read, degrees off", jetRate, off);
        }
    {
        Even e;
        const Quat jet = Ypr(30, -4, 50), other = Ypr(31, -4, 50), pod = Ypr(0, -30, 0), a = Mul(jet, pod);
        EvenOn(e, &jet, &a, 0);
        Check(Angle(EvenOn(e, &other, nullptr, 0.014), Mul(other, pod)) < 1e-5f, "e3 a build with no reading of the pod: where it hangs in the jet now");
    }
    Check(SwingOf(0.0f, 30) == 0 && SwingOf(5 * kDeg, 1) == 0 && SwingOf(4 * kDeg, 6.2f) == 0 && SwingOf(10 * kDeg, 6.2f) > 0.5f && SwingOf(3 * kDeg, 30) == 1 && SwingOf(NAN, 1) == 0,
          "v1 the swing: nothing while it's still or slow, whole at 70 degrees a second in the view");
    float worst = 0;
    for (float yaw = -180; yaw < 180; yaw += 23)
        for (float pitch = -85; pitch < 90; pitch += 17)
            for (float roll = -170; roll < 180; roll += 45) {
                float r[9], again[9];
                ToRows(Ypr(yaw, pitch, roll), r);
                ToRows(OfRows(r), again);
                for (int i = 0; i < 9; ++i)
                    worst = std::max(worst, std::fabs(r[i] - again[i]));
            }
    Check(worst < 1e-5f, "e1 rows to a turn and back", worst);
}

void Sticks() {
    // The pod's measured table (podscreen.h).
    const auto turns = [](float pad, bool in) {
        if (in)
            return pad <= 0.41f ? 0.0f : 8.0f * (pad - 0.41f) / 0.59f;
        return pad <= 0.41f ? 0.0f : pad <= 0.48f ? 8.5f * (pad - 0.41f) / 0.07f : 8.5f + 3.0f * (pad - 0.48f) / 0.52f;
    };
    float worst = 0, fastest = 0;
    bool grows = true;
    for (float M : {6.2f, 30.3f}) {
        float last = 0;
        for (float x = 0.16f; x <= 1.0f; x += 0.04f) {
            short sx = 0, sy = 0;
            fullcam::Stick(x, 0, jetseat::kLookRest, M, M > 10, sx, sy);
            const float rate = turns(sx / 32767.0f, M > 10), want = x <= jetseat::kLookRest ? 0 : RateFor((x - jetseat::kLookRest) / (1 - jetseat::kLookRest), M, M > 10);
            worst = std::max(worst, std::fabs(rate - want));
            fastest = std::max(fastest, rate * M);
            grows &= rate >= last - 0.02f && sy == 0;
            last = rate;
        }
    }
    Check(worst < 0.03f, "s1 the pad's value turns the pod as asked, degrees a second off", worst);
    Check(fastest < 61 && fastest > 55 && grows, "s1 the view goes by at 60 degrees a second at most", fastest);
    short a[2], b[2];
    fullcam::Stick(0.5f, -0.4f, jetseat::kLookRest, 1, false, a[0], a[1]);
    podscreen::Stick(0.5f, -0.4f, jetseat::kLookRest, false, b[0], b[1]);
    Check(a[0] == b[0] && a[1] == b[1] && a[0] > 0 && a[1] < 0, "s1 at life size: as on the flat screen");
    {
        // The drone's: through the 0.30 the game takes off and the seat's own curve, the speed goes with the push.
        const auto curve = [](float v) {
            for (int i = 1; i < 5; ++i)
                if (v <= kDroneCurve[i][0])
                    return kDroneCurve[i - 1][1] + (kDroneCurve[i][1] - kDroneCurve[i - 1][1]) * (v - kDroneCurve[i - 1][0]) / (kDroneCurve[i][0] - kDroneCurve[i - 1][0]);
            return kDroneCurve[4][1];
        };
        float off = 0;
        for (float x = 0.2f; x <= 1.0f; x += 0.05f) {
            short px = 0, py = 0;
            const float share = fullcam::DroneStick(-x, 0, jetseat::kLookRest, px, py), got = curve((-px / 32767.0f - 0.30f) / 0.70f) / kDroneCurve[4][1];
            off = std::max(off, std::fabs(got - share) + std::fabs(static_cast<float>(py)));
        }
        short px = 0, py = 0, rx = 0, ry = 0;
        fullcam::DroneStick(-1, 0, jetseat::kLookRest, px, py);
        fullcam::DroneStick(0.05f, 0.05f, jetseat::kLookRest, rx, ry);
        Check(off < 0.01f && px == -32767 && py == 0 && rx == 0 && ry == 0, "s1 the drone's: its speed even over the throw, whole at the edge, nothing at rest", off);
    }
    fullcam::Stick(-0.7f, 0.7f, jetseat::kLookRest, 6.2f, false, a[0], a[1]);
    Check(a[0] < 0 && a[1] == -a[0], "s1 along the push");
}

// A model of the pod: what the game's files and the runs tell of it (podpace.h), each number of it a good deal off either way, and late.
struct Pod {
    float weight = 0.5f, strong = 1.0f, middle = 0.30f, late = 0.07f;  // seconds to its speed, times the table's, of the pad's throw, seconds from the pad to the turn
    float rate = 0, at = 0, atStop = 1e9f;                           // degrees a second, degrees, where it can't go on
    float pads[64] = {};
    int n = 0;
    static float Curve(float x) {
        for (int i = 1; i < podpace::kCurvePoints; ++i)
            if (x <= podpace::kCurve[i][0])
                return x <= podpace::kCurve[0][0] ? 0.0f
                                                  : podpace::kCurve[i - 1][1] + (podpace::kCurve[i][1] - podpace::kCurve[i - 1][1]) * (x - podpace::kCurve[i - 1][0]) / (podpace::kCurve[i][0] - podpace::kCurve[i - 1][0]);
        return 0.1f;
    }
    void Go(float pad, float dt, bool close) {
        pads[n % 64] = pad;
        const int back = static_cast<int>(late / dt + 0.5f);
        const float p = n >= back ? pads[(n - back) % 64] : 0.0f;
        ++n;
        const float y = Curve((std::fabs(p) - middle) / (1 - middle)) * (close ? podpace::kClose : 1.0f), way = p > 0 ? 1.0f : -1.0f;
        for (int k = 0; k < 4; ++k) {
            const float h = dt / 4, top = podpace::kFree + podpace::kPast * y, goes = std::min(top, podpace::kPerCurve * strong * y) * way;
            if (!(y > 0))
                rate -= rate / 0.13f * h;
            else if (rate * way < 0 || std::fabs(rate) > std::fabs(goes))
                rate += (goes - rate) / 0.13f * h;
            else
                rate = std::clamp(rate + (podpace::kPerCurve * strong * y * way - rate) / weight * h, -top, top);
            at += rate * h;
            if (at > atStop)
                at = atStop, rate = 0;
        }
    }
};

void Paces() {
    float last = 0;
    bool grows = true;
    for (float r = 0.05f; r < 10; r += 0.05f) {
        const float pad = podpace::PadFor(r, false);
        grows &= pad > last && pad <= 1.0f && podpace::PadFor(r, true) >= pad;
        last = pad;
    }
    Check(grows && podpace::PadFor(0, false) == 0 && podpace::PadFor(0.1f, false) > 0.40f && podpace::PadFor(2.4f, false) < 0.416f && podpace::PadFor(7.0f, false) < 0.435f && podpace::PadFor(9.5f, false) > 0.8f,
          "p1 the table: in the wide view all speeds up to 7 a second between 0.405 and 0.435 of the pad's throw", podpace::PadFor(2.4f, false), podpace::PadFor(7.0f, false));
    constexpr float dt = 1.0f / 72;
    struct Seen {
        float first, whole, ripple, coast;
    };
    // A push held for three seconds, then let go of: the first second, the last one and a half, against what was asked.
    const auto push = [&](podpace::Loop* l, Pod& pod, podpace::Turned& turned, double& t, float a, bool close, float M) {
        Seen s{};
        float least = 1e9f, most = 0, from = pod.at, mid = 0;
        for (int i = 0; i < 72 * 4; ++i, t += dt) {
            const float asked[2] = {i < 72 * 3 ? a : 0, 0};
            float goes[2], out[2] = {};
            turned.Note(t, pod.at, 0);
            if (l)
                podpace::Step(*l, podpace::Tune{}, asked, turned.Rate(t, goes) ? goes : nullptr, close, dt, out);
            else
                out[0] = PadForRate(asked[0], close);  // (as before)
            pod.Go(out[0], dt, close);
            if (i == 71)
                s.first = (pod.at - from) / a;
            if (i == 107)
                mid = pod.at;
            if (i >= 108 && i < 216)
                least = std::min(least, pod.rate), most = std::max(most, pod.rate);
            if (i == 215)
                s.whole = (pod.at - mid) / 1.5f / a, s.ripple = (most - least) / a, from = pod.at;
        }
        s.coast = (pod.at - from) * M;
        return s;
    };
    float least = 1e9f, most = 0, ripple = 0, first = 1e9f, firstMost = 0, before = 0;
    int n = 0;
    for (float weight : {0.12f, 0.3f, 0.5f, 0.8f})
        for (float strong : {0.6f, 1.0f, 1.6f})
            for (float middle : {0.294f, 0.300f, 0.306f})
                for (float late : {0.03f, 0.07f, 0.12f}) {
                    Pod pod{weight, strong, middle, late};
                    Pod old = pod;
                    podpace::Loop l;
                    podpace::Turned turned, turnedOld;
                    double t = 1, tOld = 1;
                    for (bool close : {false, true}) {
                        const float M = close ? 30.3f : 6.2f;
                        push(&l, pod, turned, t, PaceFor(0.5f, M, close), close, M);  // (its first push: the pod's middle learnt)
                        for (float p : {0.25f, 0.5f, 0.75f}) {
                            const float a = PaceFor(p, M, close);
                            const Seen s = push(&l, pod, turned, t, a, close, M);
                            least = std::min(least, s.whole), most = std::max(most, s.whole), ripple = std::max(ripple, s.ripple);
                            first = std::min(first, s.first), firstMost = std::max(firstMost, s.first);
                            ++n;
                            if (!close && p == 0.5f)
                                before = std::max(before, push(nullptr, old, turnedOld, tOld, a, close, M).whole);
                        }
                    }
                }
    Check(least > 0.6f && most < 1.45f && ripple < 0.6f && before > 2.0f, "p2 as fast as asked, 108 pods each off in its own way, both zoomed views (times what was asked: least, most; by the table alone)", least, most, before);
    Check(ripple < 0.6f, "p2 ... and steady (its rate's swing over the last second and a half, of what was asked)", ripple);
    Check(first > 0.3f && firstMost < 1.7f, "p2 ... and its first second", first, firstMost);
    {
        // The pod as it is most likely: near what's asked, soon.
        Pod pod;
        podpace::Loop l;
        podpace::Turned turned;
        double t = 1;
        push(&l, pod, turned, t, 2.4f, false, 6.2f);
        const Seen s = push(&l, pod, turned, t, 2.4f, false, 6.2f), c = push(&l, pod, turned, t, 0.5f, true, 30.3f);
        Check(std::fabs(s.whole - 1) < 0.08f && std::fabs(c.whole - 1) < 0.12f && s.first > 0.6f && s.coast < 3.0f, "p3 the pod of the files: at 24 and at 5 degrees; let go of it stands within 3 degrees of the view", s.whole, c.whole, s.coast);
        // Held against its stop for five seconds: what was learnt stays.
        const float learnt = l.learnt[0];
        pod.atStop = pod.at + 1.0f;
        push(&l, pod, turned, t, 2.4f, false, 6.2f), push(&l, pod, turned, t, 2.4f, false, 6.2f);
        Check(std::fabs(l.learnt[0] - learnt) < 0.002f, "p3 held against the end of its turn: nothing learnt of it", learnt, l.learnt[0]);
    }
    {
        podpace::Loop l;
        const float asked[2] = {2.4f, -1.0f}, none[2] = {0, 0};
        float out[2] = {}, off[2] = {1, 1};
        for (int i = 0; i < 60; ++i)
            podpace::Step(l, podpace::Tune{}, asked, nullptr, false, dt, out);
        podpace::Step(l, podpace::Tune{}, none, nullptr, false, dt, off);
        Check(std::fabs(out[0] - podpace::PadFor(2.4f, false)) < 2e-4f && std::fabs(out[1] + podpace::PadFor(1.0f, false)) < 2e-4f && off[0] == 0 && off[1] == 0 && l.learnt[0] == 0,
              "p4 the camera's turning not known: by the table; let go of: at rest");
        float a[2];
        const float r = PaceAsked(1, 0.02f, 0.12f, 6.2f, false, a), life = PaceAsked(0.0f, -1.0f, 0.12f, 1, false, a);
        float b[2];
        PaceAsked(0.1f, 0, 0.12f, 1, false, b);
        Check(std::fabs(r - 60 / 6.2f) < 0.01f && std::fabs(life - podpace::kFastest) < 0.05f && a[0] == 0 && std::fabs(a[1] + life) < 1e-4f && b[0] == 0 && b[1] == 0,
              "p4 what is asked: 60 a second of the view at the edge, the pod's whole speed at life size, nothing at rest", r, life);
    }
}

void Symbols() {
    // Kilometres out, the pictures' middle a little behind the camera.
    float hung9[9], shown9[9];
    ToRows(Ypr(37, -48, 21), hung9);
    ToRows(Ypr(37.2f, -48.1f, 21), shown9);
    const float camera[3] = {2310.4f, 1502.9f, -1822.6f};
    float off = 0, sizeLeast = 1e9f, sizeMost = 0, apart = 0, same = 0;
    struct Case {
        float hung, magnify;
    };
    for (const Case c : {Case{8, 1}, Case{8, 6.2f}, Case{38.92f, 30.3f}, Case{38.92f, 1}, Case{8, 30.3f}}) {
        const float share = SymbolShare(kHung[kPodHud], c.hung, c.magnify);
        float dir[2][3];
        for (int e = 0; e < 2; ++e) {
            const float eye[3] = {camera[0] + (e ? 0.032f : -0.032f) / c.magnify, camera[1] + 0.01f, camera[2]};
            float world[16], relative[16];
            SymbolMove(hung9, shown9, camera, eye, share, world, relative);
            for (int corner = 0; corner < 2; ++corner) {
                const float local[3] = {corner ? 3.4f : 0, corner ? 1.7f : 0, -c.hung};  // (right, up, back) of the camera
                float less[3], at[3];
                for (int i = 0; i < 3; ++i)
                    less[i] = local[0] * hung9[i] + local[1] * hung9[3 + i] + local[2] * hung9[6 + i] + camera[i] - eye[i];
                for (int r = 0; r < 3; ++r)
                    at[r] = relative[4 * r] * less[0] + relative[4 * r + 1] * less[1] + relative[4 * r + 2] * less[2] + relative[4 * r + 3];
                float by[3];  // the same by the other matrix, for a point as it stands
                for (int r = 0; r < 3; ++r)
                    by[r] = static_cast<float>(double(world[4 * r]) * (less[0] + double(eye[0])) + double(world[4 * r + 1]) * (less[1] + double(eye[1])) +
                                               double(world[4 * r + 2]) * (less[2] + double(eye[2])) + world[4 * r + 3] - eye[r]);
                same = std::max(same, Between(at, by) * c.magnify);
                // As seen on the headset: the picture's own frame, M times as large.
                const float x = jetseat::Dot3(at, shown9), y = jetseat::Dot3(at, shown9 + 3), z = jetseat::Dot3(at, shown9 + 6);
                const float px = c.magnify * x / -z, py = c.magnify * y / -z;
                if (!corner)
                    off = std::max(off, std::atan(std::sqrt(px * px + py * py)) / kDeg);
                else {
                    const float s = std::atan(std::sqrt(px * px + py * py)) / kDeg;
                    sizeLeast = std::min(sizeLeast, s), sizeMost = std::max(sizeMost, s);
                    dir[e][0] = px, dir[e][1] = py, dir[e][2] = -1;
                }
            }
        }
        apart = std::max(apart, Between(dir[0], dir[1]));
    }
    Check(off < 0.01f, "h1 the cross on the picture's middle, degrees off", off);
    Check(apart < 0.01f, "h1 the same in both eyes, degrees apart", apart);
    Check(sizeMost - sizeLeast < 0.05f && sizeLeast > 20 && sizeMost < 28, "h1 the corner letters the same way off at every step, degrees", sizeLeast, sizeMost);
    Check(same < 0.05f, "h1 the two matrices say the same, degrees in the view", same);
    const float drone = std::atan(kHung[kDroneHud].halfHigh * SymbolShare(kHung[kDroneHud], 1.58f, 1) / 1.58f) / kDeg;
    Check(drone > 15 && drone < 30, "h1 the drone's symbols' half height, degrees", drone);
    for (const Hung& h : kHung)
        for (float at : {h.wide, h.close}) {
            const float side = std::atan(h.halfWide * SymbolShare(h, at, 1) / at) / kDeg;
            Check(side > 28 && side < 31, "h1 the symbols to each side, degrees: some 60 across", side);
        }
}

void Boxes() {
    // An eye's view and projection as the game makes them, for an enlarged picture; the target 6 degrees right and 3 up of the game's camera.
    const jetseat::Frame game = GameFrame();
    float worst = 0;
    for (float M : {1.0f, 6.2f, 30.3f})
        for (int look = 0; look < 3; ++look) {
            const Quat middle = Ypr(look * 12.0f, look * -7.0f, look * 5.0f);
            jetseat::Frame given;
            FrameFor(game, middle, M, given);
            float m16[16] = {};
            const float q[4] = {middle.x, middle.y, middle.z, middle.w};
            jetseat::EyeRows(given, q, m16);
            float view[16] = {}, proj[16] = {};
            for (int r = 0; r < 3; ++r)
                for (int i = 0; i < 3; ++i)
                    view[4 * r + i] = m16[4 * r + i];
            const float t = TanHalf(DrawnFov(kEye, M));
            proj[0] = proj[5] = 1 / t, proj[14] = -1, proj[10] = -1;
            const float gameFov = (M > 10 ? 5.0f : 24.0f) * kDeg;
            const float x = 0.8f * TanHalf(gameFov), y = 0.4f * TanHalf(gameFov);
            const float room[3] = {x, y, -1};
            float w[3], ahead[3];
            jetseat::OutOfJet(game, room, w);
            for (int i = 0; i < 3; ++i)
                ahead[i] = -game.back[i];
            float to9[9];
            if (!jethud::LayerFor(view, proj, game.right, game.up, ahead, TanHalf(gameFov), jethud::kLayerWide, to9)) {
                Check(false, "b1 no layer");
                continue;
            }
            const float v[3] = {jetseat::Dot3(w, m16), jetseat::Dot3(w, m16 + 4), jetseat::Dot3(w, m16 + 8)};
            const float px = v[0] / -v[2] / t, py = v[1] / -v[2] / t;  // where the target is in the picture
            float l[3];
            for (int r = 0; r < 3; ++r)
                l[r] = to9[3 * r] * px + to9[3 * r + 1] * py + to9[3 * r + 2];
            worst = std::max(worst, std::max(std::fabs(l[0] / l[2] - 0.4f), std::fabs(l[1] / l[2] - 0.4f)));  // (where the game drew it on its flat layer)
        }
    Check(worst < 1e-3f, "b1 a target's box at the target in the enlarged picture, of the layer's half", worst);
}

std::string Read(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::string out;
    for (char c : s)
        if (c != '\r')
            out += c;
    return out;
}

void WordsAndWiring() {
    float c[104];
    for (int i = 0; i < 104; ++i)
        c[i] = 0.5f;
    Check(LeaveRim(c, 104) && c[103] == 0 && c[102] == 0.5f && !LeaveRim(c, 104), "r1 the rim's amount to nothing, once");
    c[103] = 1;
    Check(!LeaveRim(c, 103) && c[103] == 1, "r1 a block too short: left alone");
    Words w;
    Check(w.on == 1 && w.eyes == 1 && w.even == 1 && w.rim == 0, "w1 on without a line");
    Check(ReadLine("podfull 0", w) && w.on == 0 && ReadLine("podfull", w) && w.on == 1, "w1 podfull 0, podfull");
    Check(ReadLine("podeyes 0.5", w) && w.eyes == 0.5f && ReadLine("podeyes 9", w) && w.eyes == 2, "w1 podeyes");
    Check(ReadLine("podeven 0", w) && w.even == 0 && ReadLine("podrim 1", w) && w.rim == 1 && ReadLine("podhudsize 1.2", w) &&
              std::fabs(w.size - 1.2f) < 1e-6f,
          "w1 the others");
    Check(ReadLine("podpace 0", w) && !w.pace && ReadLine("podpace 1 0.4 1", w) && w.pace && w.tune.lead == 0.4f && w.tune.learn == 1 && w.tune.kick == podpace::Tune{}.kick, "w1 podpace and its numbers");
    Check(!ReadLine("podscreen 1", w) && !ReadLine("podzoom hold", w) && !ReadLine("podstick 0", w), "w1 the flat screen's words left to it");

    const std::string pod = Read("src/podrun.cpp"), views = Read("src/views.cpp"), xr = Read("src/xr_runtime.cpp"), run = Read("src/fullcamrun.cpp"), skin = Read("src/skin.cpp"),
                      effects = Read("src/effects.cpp"), post = Read("src/postpin.cpp"), crew = Read("src/crewrun.cpp"), hud = Read("src/jethuddraw.cpp");
    if (pod.empty() || views.empty() || xr.empty() || run.empty()) {
        std::printf("skipped w2: src isn't here (run it from the project's folder)\n");
        return;
    }
    const auto has = [](const std::string& in, const char* what) { return in.find(what) != std::string::npos; };
    Check(has(pod, "const bool full = fullcamrun::On(), pod = PodSeat() && !full;"), "w2 no flat screen, no one view asked while it's on");
    Check(has(pod, "if (fullcamrun::Word(line))") && has(pod, "fullcamrun::WordsRead();"), "w2 the words read");
    Check(has(views, "const bool full = !ride && !jetSeat && fullcamrun::Build(") && has(views, "* (full ? fullcamrun::EyeShare() : 1.0f);") && has(views, "fullcamrun::WriteFov(m + kFovPair / 4, fov);") &&
              has(views, "float drawn = full && fov > 0.0f ? fov"),
          "w2 the eyes' cameras: turn, distance, angle; the headset told the usual angle");
    Check(has(xr, "|| fullcamrun::On() || tankrun::Driving()) && !podrun::OneView()) {") && has(xr, "const bool middle = fullcamrun::Head(turn.head);") && has(xr, "fullcamrun::TurnPose(&head.x, turn.head, ") &&
              has(xr, "wide = wide && !fullcamrun::On();"),
          "w2 the head's turn published, the pose handed over with it, the angle fix off");
    Check(has(skin, "fullcamrun::Wants(count, start) && fullcamrun::Draw(which,") && has(effects, "fullcamrun::Draw(0, c,") && has(effects, "fullcamrun::Draw(1, c,"), "w2 the symbols' draws");
    Check(has(hud, "return fullcamrun::TakeLayer(out)") && has(hud, "fullcamrun::LayerReady();"), "w2 the boxes' layer");
    Check(has(post, "rim && kind == kVignette && fullcam::LeaveRim(") && has(run, "postpin::SetRim(on && !g_words.rim);"), "w2 the rim");
    Check(has(crew, "fullcamrun::DroneTrigger("), "w2 the drone's trigger");
    Check(has(run, "Quat shown = EvenOn(g_evened, inJet ? &g_jet : nullptr, rowsLeft ? nullptr : &reading, now);") && has(run, "mountseat::PodFrame(gameRows, f)"), "w2 the pod evened in the jet's frame");
    Check(has(Read("src/hudplacerun.cpp"), "g_env.head.rows[k] *= fullcamshare::Times();") && has(run, "fullcamshare::g_times.store(m.magnify"), "w2 the tags of men and places on an enlarged picture");
    const std::string menu = Read("src/vrmenu.cpp");
    Check(has(menu, "fullcamshare::g_picked.store(g_kept.choices.set[vrpanel::kCamera]") && has(menu, "fullcamshare::g_swing.load(") && has(run, "fullcamshare::g_picked.load("), "w2 VR SETTINGS: TARGET CAM, the VIGNETTE by the camera's swing");
    const std::string seat = Read("src/mountseat.cpp");
    Check(has(seat, "jetcalm::Led(j.calm, yaw, pitch);") && has(seat, "jetsteer::Step(j.observer, in, aimYaw, aimPitch);") && has(hud, "jetcalm::Swing(ahead, b.shown, turn);") &&
              has(run, "jetcalm::Word(line, g_calmReading)"),
          "w2 the back seat's circle calm: the counts by the head led, the glass swung to it, its word");
    // (The game's camera itself is only read: what aims by it sees what it always saw.)
    Check(!has(run, "WriteProcessMemory") && !has(run, "SetLook("), "w2 nothing of the game's aim written");
}

}  // namespace

int main() {
    Pictures();
    Zooms();
    Evening();
    Sticks();
    Paces();
    Symbols();
    Boxes();
    WordsAndWiring();
    std::printf("fullcamtest: %d passed, %d failed\n", g_passed, g_failed);
    return g_failed;
}
