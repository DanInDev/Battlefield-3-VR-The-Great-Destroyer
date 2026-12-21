// The scout's look (src/browglance.h, the owner 2026-12-05): either hand put up flat to the eyebrow shows the round's objectives. Synthetic poses
// at 90 frames a second, the eyes 1.6 m up looking along -z. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the brow moves with the head; a salute (the grip 6.5 cm from the brow, above the eyes' line, the palm down) counts, either hand
//   2  shown after the 0.25 s dwell; kept while the hand stays near (even turned); hidden 0.35 s after it drops; a 0.2 s brush never shows
//   3  never: the gun shouldered (the grip under the cheek), the palm turned out, the hand above the head (18 cm off), the hand at the eye but
//      under the eyes' line, a busy hand, an untracked hand
//   4  the head pitched 30 degrees down and turned 60 degrees left: the same salute in the head's axes still counts
//   5  a hand lost at the brow (the headset's cameras don't see it there): kept 2 s, then hidden; seen again at the brow, kept on; seen elsewhere, or lost
//      away from the brow: hidden after the delay; it never starts the look
//   6  the fade (src/glancefade.h): up in 0.12 s, down in 0.2 s, no step over a frame's share, turned back half way from where it was
//   7  reaching for what's worn: the gadgets over either shoulder, the chest, the sling, the hip; the hands' way there and back passes no brow
//   8  more generous (#109): a sloppy salute, the fist 14.6 cm from the brow and the palm 80 degrees off the head's down, shows after the dwell; with the
//      old radius and palm (12 cm, cos 0.3) it didn't; the "never" cases of 3 and the reaches of 7 still never
// Usage: browglancetest

#include <cmath>
#include <cstdarg>
#include <cstdio>

#include "../src/browglance.h"
#include "../src/glancefade.h"

namespace {

using wristglance::Pose;
using wristglance::Q4;
using wristglance::V3;

int g_failed = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    g_failed += !ok;
}

constexpr float kFrame = 1.0f / 90.0f;
bool Close(float a, float b, float tolerance) { return std::fabs(a - b) <= tolerance; }

V3 Sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 Mul(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 Norm(V3 a) {
    const float l = std::sqrt(Dot(a, a));
    return l > 1e-9f ? Mul(a, 1.0f / l) : a;
}

// An orientation whose x and z axes are the given directions (z made square to x); as wristglancetest's.
Q4 FromAxes(V3 x, V3 z) {
    x = Norm(x);
    z = Norm(Sub(z, Mul(x, Dot(z, x))));
    const V3 y = Cross(z, x);
    const float m[3][3] = {{x.x, y.x, z.x}, {x.y, y.y, z.y}, {x.z, y.z, z.z}};
    Q4 q;
    const float trace = m[0][0] + m[1][1] + m[2][2];
    if (trace > 0) {
        const float s = 0.5f / std::sqrt(trace + 1.0f);
        q = {(m[2][1] - m[1][2]) * s, (m[0][2] - m[2][0]) * s, (m[1][0] - m[0][1]) * s, 0.25f / s};
    } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        const float s = 2.0f * std::sqrt(1.0f + m[0][0] - m[1][1] - m[2][2]);
        q = {0.25f * s, (m[0][1] + m[1][0]) / s, (m[0][2] + m[2][0]) / s, (m[2][1] - m[1][2]) / s};
    } else if (m[1][1] > m[2][2]) {
        const float s = 2.0f * std::sqrt(1.0f + m[1][1] - m[0][0] - m[2][2]);
        q = {(m[0][1] + m[1][0]) / s, 0.25f * s, (m[1][2] + m[2][1]) / s, (m[0][2] - m[2][0]) / s};
    } else {
        const float s = 2.0f * std::sqrt(1.0f + m[2][2] - m[0][0] - m[1][1]);
        q = {(m[0][2] + m[2][0]) / s, (m[1][2] + m[2][1]) / s, 0.25f * s, (m[1][0] - m[0][1]) / s};
    }
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return {q.x / l, q.y / l, q.z / l, q.w / l};
}
Q4 Mul(Q4 a, Q4 b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

const V3 kEyes{0.0f, 1.6f, 0.0f};
const Pose kLevel{kEyes, {}};

// A grip in the head's axes: at local (head axes, from the eyes) with the given local x and z axes.
Pose InHead(const Pose& head, V3 local, V3 x, V3 z) { return {wristglance::TransformPoint(head, local), Mul(head.orientation, FromAxes(x, z))}; }

// The salute: the fist 4 cm to the hand's side, 6 cm up and 10 cm ahead of the eyes (6.5 cm from the brow), the palm down (the right grip's -x,
// the left's +x), the handle pointing ahead and across.
Pose Salute(const Pose& head, int hand) {
    const float side = hand == 1 ? 1.0f : -1.0f;
    return InHead(head, {0.04f * side, 0.06f, -0.10f}, {0.0f, side, 0.0f}, {0.5f * side, 0.0f, 1.0f});
}

struct Hands {
    Pose grips[2];
    bool tracked[2] = {true, true};
    bool busy[2] = {false, false};
};

// Hands at rest by the hips, for the hand not used.
Hands Rest() {
    Hands h;
    h.grips[0] = {{-0.25f, 0.9f, -0.1f}, {}};
    h.grips[1] = {{0.25f, 0.9f, -0.1f}, {}};
    return h;
}

int FramesUntil(browglance::Gesture& g, const Pose& head, const Hands& h, float limit, bool want) {
    for (int i = 1; static_cast<float>(i) * kFrame <= limit; ++i)
        if (g.Update(head, h.grips, h.tracked, h.busy, kFrame) == want)
            return i;
    return -1;
}

bool EverIn(const Pose& head, const Hands& h, float seconds) {
    browglance::Gesture g;
    bool any = false;
    for (int i = 0; static_cast<float>(i) * kFrame < seconds; ++i)
        any |= g.Update(head, h.grips, h.tracked, h.busy, kFrame);
    return any;
}

void Helpers() {
    printf("1  the brow and the salute\n");
    const browglance::Config c;
    const V3 b = browglance::Brow(kLevel);
    Check(Close(b.x, 0.0f, 1e-4f) && Close(b.y, 1.67f, 1e-4f) && Close(b.z, -0.05f, 1e-4f), "the level head's brow 7 cm up, 5 cm ahead (%.3f %.3f %.3f)", b.x, b.y, b.z);
    const Pose turned{kEyes, {0.0f, std::sin(0.785f), 0.0f, std::cos(0.785f)}};  // 90 degrees left
    const V3 bt = browglance::Brow(turned);
    Check(Close(bt.x, -0.05f, 1e-3f) && Close(bt.z, 0.0f, 1e-3f), "the head turned 90 degrees left: the brow 5 cm to the left (%.3f %.3f)", bt.x, bt.z);
    for (int hand = 0; hand < 2; ++hand) {
        const Pose s = Salute(kLevel, hand);
        const float d = std::sqrt(Dot(Sub(s.position, b), Sub(s.position, b)));
        const V3 palm = wristglance::PalmNormal(s, hand);
        Check(browglance::HandAtBrow(kLevel, s, hand, c, c.showRadius, true) && palm.y < -0.9f, "%s hand's salute counts (%.3f m from the brow, palm %.2f down)",
              hand == 1 ? "the right" : "the left", d, -palm.y);
    }
}

void Timing() {
    printf("2  timing\n");
    const browglance::Config c;
    Hands h = Rest();
    h.grips[1] = Salute(kLevel, 1);
    browglance::Gesture g;
    const int shown = FramesUntil(g, kLevel, h, 1.0f, true);
    Check(shown > 0 && Close(shown * kFrame, c.dwell, 2 * kFrame), "shown after %.2f s (%.3f s)", c.dwell, shown * kFrame);
    // Kept with the palm turned out, the hand still 14 cm from the brow (the stay radius 18), above the eyes.
    Hands kept = Rest();
    kept.grips[1] = InHead(kLevel, {0.10f, 0.06f, -0.12f}, {0, 0, 1}, {1, 0, 0});
    Check(FramesUntil(g, kLevel, kept, 2.0f, false) == -1, "kept 2 s while the hand stays near, turned");
    const int hidden = FramesUntil(g, kLevel, Rest(), 1.0f, false);
    Check(hidden > 0 && Close(hidden * kFrame, c.hideDelay, 2 * kFrame), "the hand dropped: hidden after %.2f s (%.3f s)", c.hideDelay, hidden * kFrame);
    // A brush past the brow, 0.2 s, then away.
    browglance::Gesture brush;
    bool any = false;
    for (int i = 0; i < 18; ++i)
        any |= brush.Update(kLevel, h.grips, h.tracked, h.busy, kFrame);
    const Hands rest = Rest();
    for (int i = 0; i < 90; ++i)
        any |= brush.Update(kLevel, rest.grips, rest.tracked, rest.busy, kFrame);
    Check(!any, "a 0.2 s brush past the brow never shows");
    // The left hand alone.
    Hands left = Rest();
    left.grips[0] = Salute(kLevel, 0);
    browglance::Gesture g2;
    Check(FramesUntil(g2, kLevel, left, 1.0f, true) > 0, "the left hand alone shows it");
}

void Never() {
    printf("3  never\n");
    struct Case {
        const char* what;
        Hands hands;
    };
    Case cases[6];
    for (auto& c : cases)
        c.hands = Rest();
    // The rifle shouldered: the gun hand under the cheek, 8 cm right, 15 cm down, 30 cm ahead (wristglancetest's aim).
    cases[0] = {"the gun shouldered", Rest()};
    cases[0].hands.grips[1] = {{0.08f, 1.45f, -0.30f}, FromAxes({0, 0.6f, 0.8f}, {1, 0, 0})};
    cases[1] = {"the palm turned out (away from the face)", Rest()};
    cases[1].hands.grips[1] = InHead(kLevel, {0.04f, 0.06f, -0.10f}, {0, 0, 1}, {1, 0, 0});
    cases[2] = {"the hand on top of the head, 18 cm off", Rest()};
    cases[2].hands.grips[1] = InHead(kLevel, {0.0f, 0.22f, 0.04f}, {0, 1, 0}, {0.5f, 0, 1});
    cases[3] = {"the hand at the eye, under the eyes' line", Rest()};
    cases[3].hands.grips[1] = InHead(kLevel, {0.04f, -0.01f, -0.09f}, {0, 1, 0}, {0.5f, 0, 1});
    cases[4] = {"the saluting hand busy (a magazine in it)", Rest()};
    cases[4].hands.grips[1] = Salute(kLevel, 1);
    cases[4].hands.busy[1] = true;
    cases[5] = {"the saluting hand not tracked", Rest()};
    cases[5].hands.grips[1] = Salute(kLevel, 1);
    cases[5].hands.tracked[1] = false;
    for (const auto& c : cases)
        Check(!EverIn(kLevel, c.hands, 3.0f), "%s: never in 3 s", c.what);
}

void Pitched() {
    printf("4  the head pitched and turned\n");
    // 60 degrees left about y, then 30 degrees down about the head's x.
    const Q4 yaw{0.0f, std::sin(0.524f), 0.0f, std::cos(0.524f)};
    const Q4 pitch{std::sin(-0.262f), 0.0f, 0.0f, std::cos(-0.262f)};
    const Pose head{kEyes, Mul(yaw, pitch)};
    Check(Close(wristglance::HeadPitchDown(head), 0.524f, 0.01f), "the head 30 degrees down (%.3f rad)", wristglance::HeadPitchDown(head));
    for (int hand = 0; hand < 2; ++hand) {
        Hands h = Rest();
        h.grips[hand] = Salute(head, hand);
        browglance::Gesture g;
        Check(FramesUntil(g, head, h, 1.0f, true) > 0, "%s hand's salute in the head's axes shows", hand == 1 ? "the right" : "the left");
    }
    // The level head's salute left where it was while the head turns 90 degrees left (and 30 down): the brow has moved away from it. (60 degrees
    // till #109: that moves the brow only 12.6 cm from the old salute, inside the 15 cm the scout's look now allows.)
    const Q4 farYaw{0.0f, std::sin(0.785f), 0.0f, std::cos(0.785f)};
    const Pose turnedAway{kEyes, Mul(farYaw, pitch)};
    Hands stale = Rest();
    stale.grips[1] = Salute(kLevel, 1);
    Check(!EverIn(turnedAway, stale, 1.0f), "the level head's salute, the head turned 90 degrees away: never");
}

void Lost() {
    printf("5  a hand lost at the brow\n");
    const browglance::Config c;
    Hands at = Rest(), lost = Rest();
    at.grips[1] = lost.grips[1] = Salute(kLevel, 1);
    lost.tracked[1] = false;
    browglance::Gesture g;
    FramesUntil(g, kLevel, at, 1.0f, true);
    const int hidden = FramesUntil(g, kLevel, lost, 5.0f, false);
    Check(hidden > 0 && Close(hidden * kFrame, c.lostStay + c.hideDelay, 3 * kFrame), "lost there: hidden %.2f s later (%.1f s and the delay)", hidden * kFrame, c.lostStay);
    browglance::Gesture again;
    FramesUntil(again, kLevel, at, 1.0f, true);
    bool kept = true;
    for (int round = 0; round < 4; ++round)
        kept = kept && FramesUntil(again, kLevel, lost, 1.5f, false) == -1 && FramesUntil(again, kLevel, at, 0.1f, false) == -1;
    Check(kept, "lost 1.5 s and seen again, four times: kept all along");
    FramesUntil(again, kLevel, lost, 1.0f, false);
    const int away = FramesUntil(again, kLevel, Rest(), 3.0f, false);
    Check(away > 0 && Close(away * kFrame, c.hideDelay, 2 * kFrame), "seen again down by the hip: hidden after the delay (%.2f s)", away * kFrame);
    Hands restLost = Rest();
    restLost.tracked[0] = restLost.tracked[1] = false;
    FramesUntil(again, kLevel, at, 1.0f, true);
    FramesUntil(again, kLevel, Rest(), 0.1f, false);
    const int gone = FramesUntil(again, kLevel, restLost, 3.0f, false);
    Check(gone > 0 && gone * kFrame < c.hideDelay, "lost on its way down, away from the brow: hidden after the delay");
    Hands busy = lost;
    busy.busy[1] = true;
    FramesUntil(again, kLevel, at, 1.0f, true);
    const int held = FramesUntil(again, kLevel, busy, 3.0f, false);
    Check(held > 0 && Close(held * kFrame, c.hideDelay, 2 * kFrame), "busy while lost: hidden after the delay");
}

void FadeChecks() {
    printf("6  the fade\n");
    glancefade::Fade f;
    int up = 0;
    float before = 0.0f, step = 0.0f;
    while (f.Level() < 1.0f && up < 100) {
        f.Step(true, kFrame);
        step = std::fmax(step, f.Level() - before), before = f.Level(), ++up;
    }
    Check(Close(up * kFrame, 0.12f, 1.5f * kFrame) && step < 0.1f, "all there after %.3f s, at most %.2f a frame", up * kFrame, step);
    for (int i = 0; i < 9; ++i)
        f.Step(false, kFrame);
    const float half = f.Level();
    Check(Close(half, 0.5f, 0.02f), "0.1 s after it ends half there (%.2f)", half);
    Check(Close(f.Step(true, kFrame), half + kFrame / 0.12f, 1e-4f), "shown again half way: on from there");
    for (int i = 0; i < 30; ++i)
        f.Step(false, kFrame);
    Check(f.Level() == 0.0f && f.Step(false, -1.0f) == 0.0f, "gone, and stays gone");
}

void Reaches() {
    printf("7  reaching for what's worn\n");
    // Each hand from the hip to a place and back, 0.35 s each way, 0.6 s there, its palm down or in as it comes (the turns that would count at the brow).
    struct Reach {
        const char* what;
        V3 at;
    };
    const Reach reaches[] = {{"over the right shoulder", {0.17f, 1.50f, 0.08f}}, {"over the left shoulder", {-0.17f, 1.50f, 0.08f}}, {"the left chest", {-0.12f, 1.28f, -0.14f}},
                             {"the sling", {0.12f, 1.10f, -0.15f}}, {"the sights at the eye, the grip under the cheek", {0.04f, 1.50f, -0.22f}}};
    const Hands rest = Rest();
    for (const Reach& r : reaches)
        for (int hand = 0; hand < 2; ++hand) {
            browglance::Gesture g;
            bool any = false;
            const V3 from = rest.grips[hand].position;
            for (float t = 0.0f; t < 1.3f; t += kFrame) {
                const float k = t < 0.35f ? t / 0.35f : t < 0.95f ? 1.0f : (1.3f - t) / 0.35f;
                Hands h = rest;
                h.grips[hand] = Salute(kLevel, hand);
                h.grips[hand].position = {from.x + (r.at.x - from.x) * k, from.y + (r.at.y - from.y) * k, from.z + (r.at.z - from.z) * k};
                any |= g.Update(kLevel, h.grips, h.tracked, h.busy, kFrame);
            }
            Check(!any, "the %s hand to %s and back: never", hand ? "right" : "left", r.what);
        }
}

}  // namespace

void Generous() {
    printf("8  more generous (#109)\n");
    // The fist 10 cm aside, 15 cm up and 2 cm behind the eyes: 14.6 cm from the brow; the palm's side (the right grip's -x) turned 80 degrees
    // off straight down, out to the side.
    const float tip = 1.396f;
    const Pose sloppy = InHead(kLevel, {0.10f, 0.15f, 0.02f}, {std::sin(tip), std::cos(tip), 0.0f}, {0.0f, 0.0f, 1.0f});
    const browglance::Config c;
    browglance::Config old;
    old.showRadius = 0.12f, old.palm = 0.3f;
    Check(browglance::HandAtBrow(kLevel, sloppy, 1, c, c.showRadius, true), "the sloppy salute counts now");
    Check(!browglance::HandAtBrow(kLevel, sloppy, 1, old, old.showRadius, true), "  (with 12 cm and cos 0.3 it didn't)");
    Hands h = Rest();
    h.grips[1] = sloppy;
    Check(EverIn(kLevel, h, 1.0f), "the sloppy salute held: shown");
}

int main() {
    Helpers();
    Timing();
    Never();
    Pitched();
    Lost();
    FadeChecks();
    Reaches();
    Generous();
    printf("%s: %d failed\n", g_failed ? "FAIL" : "PASS", g_failed);
    return g_failed;
}
