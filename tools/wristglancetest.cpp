// The wrist glance (src/wristglance.h, issue #58; BF4-VR's forearm_glance), without the game: looking at the inside of a wrist shows what's worn
// there (the minimap on the left, #53; the ammo counter on the right, #22). BF4-VR's tests/gestures_test.cpp (test_helpers, test_forearm_glance,
// test_watch_glance_is_deliberate) carried over, and the right wrist's own. Synthetic poses at 90 frames a second. Each check prints PASS or FAIL;
// the exit code is the number failed.
//   0  the grip's axes (2026-12-16): a controller pointing straight ahead with its thumb up has the elbow straight behind it, the palm's side right
//      for the left hand; GripAlong puts the elbow and the palm's side where asked
//   1  the helpers: the gaze angle, a point carried by a pose, the palm's side (+x of the left grip, -x of the right), the head's pitch
//   2  the left wrist: the watch pose in view, the back of the hand not; shown after the 0.25 s dwell, kept within the hide cone, hidden 0.3 s
//      after looking away; a short glance does nothing; too far; a lost hand never shows, and a lost hand while shown hides 0.3 s later (a
//      one-frame dropout keeps it)
//   3  the left wrist is deliberate (BF4-VR #55): the support hand bracing the gun with a level head never in 3 s, nor at the low ready; the watch
//      pose with a level head; the arm stretched 65 cm out; the wrist turned 50 degrees away; busy (the handguard, a magazine, a grenade) never
//      shows and hides after the delay
//   4  the right wrist: its watch pose shows after the dwell, the back of the hand not; aiming down the sights (the head level along the gun),
//      the gun held at the low ready and shouldered never show; a sprint's swing through the pose (0.15 s at a time) never shows
//   5  left-handed: the minimap's glance on the right wrist (hand 1), the counter's on the left (hand 0): each wrist's own pose
//   6  the quick wrist (QuickWrist, the owner 2026-12-05): shown within 0.3 s (0.1 before #110), a wrist turned 50 degrees away counts (BF4-VR's doesn't), the back
//      of the hand still not; bracing the gun and the hand on the handguard at the low ready never
//   7  (the gun-hand magazine glance, removed with #92: the readout never shows for the gun hand alone)
//   8  the held magazine (HeldMagazine, #92): a magazine in the left hand brought up 30 cm and looked into shows after its dwell; the same hand at
//      the hip with the eyes ahead, held out 62 cm, its back to the eyes, or the glance told busy never; the right hand's mirrors (whether a hand
//      holds a magazine is hands::MagazineIn's, checked on the bench: a gun held with no magazine in hand, no readout in 10 s)
//   9  the magazine check made easier (#103): a magazine looked at 22 degrees off the look's middle, held 50 cm out, or turned over so the palm
//      is 100 degrees off the eyes now shows; Refusal names each failed condition (too far, not looked at, the palm turned away) and none when shown
//  10  the map only with the hand free (#110): MapHandBusy for the gun in two hands, something or a magazine in the hand; a busy hand at the
//      watch pose never shows the map in 3 s; the watch pose swept through for 0.15 s (a hand moving on the gun) doesn't show it, held 0.3 s does
// Usage: wristglancetest

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

#include "../src/wristglance.h"

namespace {

using wristglance::Pose;
using wristglance::Q4;
using wristglance::V3;

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

constexpr float kFrame = 1.0f / 90.0f;
bool Close(float a, float b, float tolerance = 1e-3f) { return std::fabs(a - b) <= tolerance; }

V3 Add(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 Sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 Mul(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 Norm(V3 a) {
    const float l = std::sqrt(Dot(a, a));
    return l > 1e-9f ? Mul(a, 1.0f / l) : a;
}

// An orientation whose x and z axes are the given directions (z made square to x); BF4-VR's from_axes.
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

Q4 AboutY(float radians) { return {0.0f, std::sin(radians / 2), 0.0f, std::cos(radians / 2)}; }
Q4 Mul(Q4 a, Q4 b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

// A head at position looking at target, y about up.
Pose LookAt(V3 position, V3 target) {
    const V3 back = Norm(Sub(position, target));
    const V3 right = Norm(Cross({0, 1, 0}, back));
    return {position, FromAxes(right, back)};
}

// A grip whose point at offset lands on target, its +x along x, the forearm back towards elbow: worked out here, apart from GripAlong. Straight back from
// where a Touch controller points is 60 degrees from its handle's +z about x, so +z is 60 degrees from the elbow's way: e cos 60 - (e x x) sin 60.
Pose GripWithPoint(V3 target, V3 x, V3 elbow, const float (&offset)[3]) {
    x = Norm(x);
    const V3 e = Norm(Sub(elbow, Mul(x, Dot(elbow, x))));
    const Q4 r = FromAxes(x, Sub(Mul(e, 0.5f), Mul(Cross(e, x), 0.8660254f)));
    return {Sub(target, wristglance::Rotate(r, {offset[0], offset[1], offset[2]})), r};
}

const V3 kEyes{0.0f, 1.6f, 0.0f};

struct Scene {
    Pose head, watch, back;
};

// The wrist pulled in about 40 cm below and ahead of the eyes, the head about 50 degrees down (BF4-VR's glance scene); x mirrored for the right.
Scene Glance(const wristglance::Config& c) {
    const float side = c.hand == 0 ? 1.0f : -1.0f;
    const V3 point{-0.05f * side, 1.28f, -0.28f};
    const V3 toEyes = Sub(kEyes, point);
    const V3 elbow = c.hand == 0 ? V3{-1, 0, 0} : V3{1, 0, 0};
    const float offset[3] = {c.hand == 1 ? -c.offset[0] : c.offset[0], c.offset[1], c.offset[2]};
    return {LookAt(kEyes, point), GripWithPoint(point, Mul(toEyes, side), elbow, offset), GripWithPoint(point, Mul(toEyes, -side), elbow, offset)};
}

// Frames until the detector's answer is want (or -1 within limit seconds).
int FramesUntil(wristglance::Glance& g, const Pose& head, const Pose& grip, bool tracked, float limit, bool want, bool busy = false) {
    for (int i = 1; static_cast<float>(i) * kFrame <= limit; ++i)
        if (g.Update(head, grip, tracked, kFrame, busy) == want)
            return i;
    return -1;
}

void Helpers() {
    printf("1  the helpers\n");
    const Pose head{kEyes, {}};
    Check(Close(wristglance::GazeAngle(head, {0.0f, 1.6f, -1.0f}), 0.0f), "a point straight ahead: gaze angle 0");
    Check(Close(wristglance::GazeAngle(head, {1.0f, 1.6f, 0.0f}), 1.5707963f), "a point to the right: 90 degrees off");
    const Pose turned{{1, 2, 3}, AboutY(1.5707963f)};
    const V3 out = wristglance::TransformPoint(turned, {0, 0, -1});
    Check(Close(out.x, 0.0f) && Close(out.y, 2.0f) && Close(out.z, 3.0f), "a point carried by a pose (-z turned left is -x)");
    const V3 left = wristglance::PalmNormal(Pose{}, 0), right = wristglance::PalmNormal(Pose{}, 1);
    Check(Close(left.x, 1.0f) && Close(right.x, -1.0f), "the palm's side: +x of the left grip, -x of the right");
    Check(Close(wristglance::HeadPitchDown(head), 0.0f), "a level head: pitch 0");
}

void LeftWrist() {
    printf("2  the left wrist\n");
    wristglance::Glance g(wristglance::LeftWrist());
    const Scene s = Glance(g.config());
    Check(wristglance::InView(s.head, s.watch, g.config()), "the watch pose is in view");
    Check(!wristglance::InView(s.head, s.back, g.config()), "the back of the hand isn't");
    const int shown = FramesUntil(g, s.head, s.watch, true, 1.0f, true);
    Check(shown > 0 && Close(shown * kFrame, g.config().dwell, 2 * kFrame), "shown after the dwell (%.3f s, %.2f)", shown * kFrame, g.config().dwell);
    const Pose slightly{kEyes, Mul(AboutY(0.4f), s.head.orientation)};
    Check(FramesUntil(g, slightly, s.watch, true, 1.0f, false) == -1, "kept while within the hide cone (looked 23 degrees aside)");
    const Pose away{kEyes, {}};
    const int hidden = FramesUntil(g, away, s.watch, true, 1.0f, false);
    Check(hidden > 0 && Close(hidden * kFrame, g.config().hideDelay, 2 * kFrame), "hidden 0.3 s after looking away (%.3f s)", hidden * kFrame);
    g.Reset();
    Check(FramesUntil(g, s.head, s.watch, true, 0.1f, true) == -1 && FramesUntil(g, away, s.watch, true, 0.5f, true) == -1, "a short glance does nothing");
    Check(FramesUntil(g, s.head, s.back, true, 2.0f, true) == -1, "the back of the hand never shows");
    Check(FramesUntil(g, s.head, s.watch, false, 2.0f, true) == -1, "a lost hand never shows");
    FramesUntil(g, s.head, s.watch, true, 1.0f, true);
    const bool dropout = g.Update(s.head, s.watch, false, kFrame) && g.Update(s.head, s.watch, true, kFrame);
    Check(dropout, "shown, a one-frame tracking dropout keeps it");
    const int lost = FramesUntil(g, s.head, s.watch, false, 1.0f, false);
    Check(lost > 0 && Close(lost * kFrame, g.config().hideDelay, 2 * kFrame), "shown, the hand lost: hidden 0.3 s later (%.3f s)", lost * kFrame);
    wristglance::Config shortReach = g.config();
    shortReach.maxDistance = 0.3f;
    Check(!wristglance::InView(s.head, s.watch, shortReach), "beyond the reach");
}

void Deliberate() {
    printf("3  the left wrist is deliberate\n");
    const wristglance::Config c = wristglance::LeftWrist();
    const Pose level{kEyes, {}};
    const Scene s = Glance(c);
    Check(wristglance::HeadPitchDown(s.head) > 0.75f, "the glance looks about 50 degrees down (%.0f)", wristglance::HeadPitchDown(s.head) * 57.29578f);
    // The support hand on the handguard 44 cm ahead and a little low, the forearm back to the elbow, the inner forearm turned to a level head.
    const V3 handguard{-0.03f, 1.47f, -0.42f};
    const Pose brace = GripWithPoint(handguard, Sub(kEyes, handguard), {-0.3f, -0.3f, 1.0f}, c.offset);
    Check(!wristglance::InView(level, brace, c), "the support hand bracing the gun, the head level: not in view");
    wristglance::Glance g(c);
    bool shown = false;
    for (int i = 0; i < 270; ++i)
        shown |= g.Update(level, brace, true, kFrame);
    Check(!shown, "3 s of bracing never show");
    // The low ready: the head 30 degrees down at the gun, the support hand on the handguard 50 cm ahead and 35 cm down.
    const V3 lowGuard{-0.04f, 1.25f, -0.50f};
    const Pose lowHead = LookAt(kEyes, {0.0f, 1.6f - std::tan(0.52f), -1.0f});
    const Pose low = GripWithPoint(lowGuard, Sub(kEyes, lowGuard), {-0.3f, -0.3f, 1.0f}, c.offset);
    g.Reset();
    shown = false;
    for (int i = 0; i < 270; ++i)
        shown |= g.Update(lowHead, low, true, kFrame);
    Check(!shown, "3 s at the low ready, the head 30 degrees down: never");
    Check(!wristglance::InView(level, s.watch, c), "the watch pose with a level head: not in view");
    wristglance::Config anyPitch = c;
    anyPitch.minHeadPitch = 0.0f;
    Check(wristglance::InView(level, brace, anyPitch), "  (the pitch is what keeps the brace out: with no pitch rule it counts)");
    const V3 farPoint = Add(kEyes, Mul(Norm({-0.1f, -1.0f, -1.0f}), 0.65f));
    const Pose farWrist = GripWithPoint(farPoint, Sub(kEyes, farPoint), {-1, 0, 0}, c.offset);
    const Pose farHead = LookAt(kEyes, farPoint);
    wristglance::Config longReach = c;
    longReach.maxDistance = 0.8f;
    Check(!wristglance::InView(farHead, farWrist, c) && wristglance::InView(farHead, farWrist, longReach),
          "the arm stretched 65 cm out: not in view (with a 0.8 m reach it would be)");
    const V3 point{-0.05f, 1.28f, -0.28f};
    const V3 toEyes = Norm(Sub(kEyes, point));
    const V3 side = Norm(Cross(toEyes, {-1, 0, 0}));
    const Pose halfTurned = GripWithPoint(point, Add(Mul(toEyes, std::cos(0.87f)), Mul(side, std::sin(0.87f))), {-1, 0, 0}, c.offset);
    wristglance::Config wide = c;
    wide.facing = 0.5f;
    Check(!wristglance::InView(s.head, halfTurned, c) && wristglance::InView(s.head, halfTurned, wide),
          "the wrist turned 50 degrees away: not in view (within 60 it would be)");
    g.Reset();
    shown = false;
    for (int i = 0; i < 90; ++i)
        shown |= g.Update(s.head, s.watch, true, kFrame, true);
    Check(!shown, "busy (the handguard, a magazine, a grenade): never shows");
    FramesUntil(g, s.head, s.watch, true, 1.0f, true);
    const int hidden = FramesUntil(g, s.head, s.watch, true, 1.0f, false, true);
    Check(hidden > 0 && Close(hidden * kFrame, c.hideDelay, 2 * kFrame), "shown, then busy: hidden after the delay (%.3f s)", hidden * kFrame);
}

void RightWrist() {
    printf("4  the right wrist\n");
    const wristglance::Config c = wristglance::RightWrist();
    Check(c.hand == 1, "the right wrist is the right controller's");
    wristglance::Glance g(c);
    const Scene s = Glance(c);
    Check(wristglance::InView(s.head, s.watch, c) && !wristglance::InView(s.head, s.back, c), "its watch pose in view, the back of the hand not");
    const int shown = FramesUntil(g, s.head, s.watch, true, 1.0f, true);
    Check(shown > 0 && Close(shown * kFrame, c.dwell, 2 * kFrame), "shown after the dwell (%.3f s)", shown * kFrame);
    // Aiming down the sights: the right hand on the pistol grip at the cheek's height 30 cm ahead, the palm towards the gun (left), the handle
    // down and forward; the head level along the gun.
    const V3 aimGrip{0.08f, 1.45f, -0.30f};
    const Pose aiming = GripWithPoint(aimGrip, {1, 0, 0}, {0.0f, 0.6f, 0.8f}, c.offset);  // +x into the right palm: the palm faces -x (left)
    const Pose aimHead = LookAt(kEyes, {0.0f, 1.55f, -1.0f});
    // The gun at the low ready and shouldered: the hand at the belly, the head down at the gun 30 degrees.
    const Pose lowGrip = GripWithPoint({0.15f, 1.15f, -0.35f}, {1, 0, 0}, {0.0f, 0.7f, 0.7f}, c.offset);
    const Pose lowHead = LookAt(kEyes, {0.0f, 1.6f - std::tan(0.52f), -1.0f});
    const Pose shoulder = GripWithPoint({0.10f, 1.40f, -0.25f}, {1, 0, 0}, {0.0f, 0.7f, 0.7f}, c.offset);
    const Pose shoulderHead = LookAt(kEyes, {0.05f, 1.35f, -1.0f});
    const struct {
        const char* what;
        Pose head, grip;
    } never[] = {{"aiming down the sights", aimHead, aiming}, {"the gun at the low ready", lowHead, lowGrip}, {"the gun shouldered, looking a little down", shoulderHead, shoulder}};
    for (const auto& n : never) {
        g.Reset();
        bool any = false;
        for (int i = 0; i < 270; ++i)
            any |= g.Update(n.head, n.grip, true, kFrame);
        Check(!any && !wristglance::InView(n.head, n.grip, c), "%s: never in 3 s", n.what);
    }
    // A sprint: the arm swings through the watch pose for 0.15 s, out for 0.35 s, again and again.
    g.Reset();
    bool any = false;
    for (int i = 0; i < 540; ++i) {
        const bool through = (i % 45) < 14;  // 14 frames (0.156 s) of 45 (0.5 s)
        any |= g.Update(s.head, through ? s.watch : lowGrip, true, kFrame);
    }
    Check(!any, "a sprint's swing through the pose, 0.15 s at a time for 6 s: never");
}

void LeftHanded() {
    printf("5  left-handed\n");
    const wristglance::Config map = wristglance::LeftWrist(true), ammo = wristglance::RightWrist(true);
    Check(map.hand == 1 && ammo.hand == 0, "the minimap on the right wrist, the counter on the left");
    const Scene m = Glance(map), a = Glance(ammo);
    Check(wristglance::InView(m.head, m.watch, map) && !wristglance::InView(m.head, m.back, map), "the minimap's glance at the right wrist");
    Check(wristglance::InView(a.head, a.watch, ammo) && !wristglance::InView(a.head, a.back, ammo), "the counter's glance at the left wrist");
}

void QuickWrist() {
    printf("6  the quick wrist (the owner, 2026-12-05: quicker than BF4-VR's)\n");
    const wristglance::Config c = wristglance::QuickWrist(), slow = wristglance::LeftWrist();
    Check(c.hand == 0 && c.dwell < slow.dwell && c.showCone > slow.showCone && c.minHeadPitch < slow.minHeadPitch, "the left wrist, a shorter dwell, a wider cone, less head pitch");
    wristglance::Glance g(c);
    const Scene s = Glance(c);
    const int shown = FramesUntil(g, s.head, s.watch, true, 1.0f, true);
    Check(shown > 0 && shown * kFrame <= 0.3f, "the watch pose shows within 0.3 s (%.3f s; 0.1 before #110)", shown * kFrame);
    Check(!wristglance::InView(s.head, s.back, c), "the back of the hand still doesn't");
    // A quick glance: the head only 15 degrees down, the wrist 25 degrees off the look, the palm's side 50 degrees off the eyes.
    const V3 point{-0.05f, 1.28f, -0.28f};
    const Pose shallow = LookAt(kEyes, {0.0f, 1.6f - std::tan(0.26f), -1.0f});
    const V3 toEyes = Norm(Sub(kEyes, point));
    const V3 side = Norm(Cross(toEyes, {-1, 0, 0}));
    const Pose turned = GripWithPoint(point, Add(Mul(toEyes, std::cos(0.87f)), Mul(side, std::sin(0.87f))), {-1, 0, 0}, c.offset);
    const Pose looked = LookAt(kEyes, Add(point, {0.0f, 0.06f, 0.0f}));
    Check(wristglance::InView(looked, turned, c) && !wristglance::InView(looked, turned, slow), "the wrist turned 50 degrees away: quick yes, BF4-VR's no");
    Check(wristglance::GazeAngle(shallow, point) > slow.showCone, "  (the 15-degree look leaves the wrist outside BF4-VR's 20-degree cone)");
    // Still deliberate: the support hand on the handguard with a level head, and at the low ready (its palm to the gun).
    const V3 handguard{-0.03f, 1.47f, -0.42f};
    const Pose brace = GripWithPoint(handguard, Sub(kEyes, handguard), {-0.3f, -0.3f, 1.0f}, c.offset);
    const Pose level{kEyes, {}};
    const V3 lowGuard{-0.04f, 1.25f, -0.50f};
    const Pose lowHead = LookAt(kEyes, {0.0f, 1.6f - std::tan(0.52f), -1.0f});
    const Pose onGun = GripWithPoint(lowGuard, {1, 0, 0}, {-0.3f, -0.3f, 1.0f}, c.offset);  // the palm's side (+x) towards the gun, square to the eyes
    bool any = false;
    g.Reset();
    for (int i = 0; i < 270; ++i)
        any |= g.Update(level, brace, true, kFrame) | g.Update(lowHead, onGun, true, kFrame);
    Check(!any, "bracing with a level head, and the hand on the handguard at the low ready: never in 3 s");
}

}  // namespace

// A magazine in the hand, looked into: the left hand 30 cm ahead of and 15 cm under the eyes, its palm to the eyes, the controller pointing down.
void HeldMagazine() {
    printf("8  the held magazine\n");
    for (int hand = 0; hand < 2; ++hand) {
        const wristglance::Config c = wristglance::HeldMagazine(hand);
        const float side = hand == 0 ? 1.0f : -1.0f;  // (the palm's side: +x of the left grip, -x of the right)
        Check(c.hand == hand && c.kind == wristglance::Facing::kPalm && c.minHeadPitch == 0.0f && c.maxDistance <= 0.6f,
              "hand %d: its own, the palm's side, any head pitch, near", hand);
        const V3 mag{-0.04f * side, 1.45f, -0.30f};
        const Pose held = GripWithPoint(mag, {0, 0, side}, {0, 1, 0}, c.offset);
        const Pose look = LookAt(kEyes, mag);
        wristglance::Glance g(c);
        const int shown = FramesUntil(g, look, held, true, 1.0f, true);
        Check(shown > 0 && Close(shown * kFrame, c.dwell, 2 * kFrame), "hand %d: looked into at 32 cm: shown after %.2f s (%.3f s)", hand, c.dwell,
              shown * kFrame);
        const V3 hip{0.20f * side * -1.0f, 0.95f, -0.10f};
        const V3 far{-0.04f * side, 1.40f, -0.62f};
        const struct {
            const char* what;
            Pose head, grip;
            bool busy;
        } never[] = {
            {"at the hip, the eyes ahead", LookAt(kEyes, {0.0f, 1.6f, -1.0f}), GripWithPoint(hip, {0, 0, side}, {0, 1, 0}, c.offset), false},
            {"held out 62 cm and looked at", LookAt(kEyes, far), GripWithPoint(far, {0, 0, side}, {0, 1, 0}, c.offset), false},
            {"its back to the eyes", look, GripWithPoint(mag, {0, 0, -side}, {0, 1, 0}, c.offset), false},
            {"the glance told busy (as wristdraw tells it with no magazine in a hand: hands::MagazineIn, the bench's check)", look, held, true},
        };
        for (const auto& n : never) {
            g.Reset();
            bool any = false;
            for (int i = 0; i < 270; ++i)
                any |= g.Update(n.head, n.grip, true, kFrame, n.busy);
            Check(!any, "hand %d: %s: never in 3 s", hand, n.what);
        }
    }
}

void GripAxes() {
    printf("0  the grip's axes\n");
    // The aim straight ahead (-z), the thumb up: the grip is the aim turned 60 degrees up about x (the mod's learned Touch: simxr.cpp kGripFromAim).
    const Pose ahead{{0.0f, 1.2f, -0.4f}, {0.5f, 0.0f, 0.0f, 0.8660254f}};
    const V3 wrist = wristglance::detail::GlancePoint(ahead, wristglance::LeftWrist());
    Check(std::fabs(wrist.x) < 1e-4f && std::fabs(wrist.y - 1.2f) < 1e-3f && std::fabs(wrist.z + 0.32f) < 1e-3f,
          "pointing ahead: the wrist 8 cm straight behind the grip (%.3f %.3f %.3f)", wrist.x, wrist.y, wrist.z);
    const V3 ways[4][2] = {{{0, 0, 1}, {-1, 0, 0}}, {{0, 1, 0}, {0, 0, 1}}, {{0.3f, 0.8f, 0.5f}, {-0.9f, -0.2f, 0.3f}}, {{-1, 0, 0}, {0, -0.4f, 0.9f}}};
    float worst = 0.0f;
    for (const auto& w : ways) {
        const V3 x = Norm(w[0]), e = Norm(Sub(w[1], Mul(x, Dot(w[1], x))));
        const Q4 q = wristglance::GripAlong(w[0], w[1]);
        const float* k = wristglance::kToElbow;
        const V3 dx = Sub(wristglance::Rotate(q, {1, 0, 0}), x), de = Sub(wristglance::Rotate(q, {k[0], k[1], k[2]}), e);
        worst = std::fmax(worst, std::fmax(std::sqrt(Dot(dx, dx)), std::sqrt(Dot(de, de))));
        worst = std::fmax(worst, std::fabs(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w - 1.0f));
    }
    Check(worst < 1e-3f, "GripAlong: the palm's side and the elbow where asked, four ways (%.5f off at most)", worst);
}

// The magazine check's wider glance and its refusal reasons (#103).
void MagazineCheck() {
    printf("9  the magazine check made easier\n");
    const wristglance::Config c = wristglance::HeldMagazine(0);
    const V3 mag{0.04f, 1.45f, -0.30f};
    const Pose held = GripWithPoint(mag, {0, 0, 1}, {0, 1, 0}, c.offset);
    Check(wristglance::Refusal(LookAt(kEyes, mag), held, c) == nullptr, "looked into: no refusal");
    // About 20 degrees off the look's middle (the old cone was 17): the look kept on where the magazine was, the magazine 12 cm aside.
    const V3 aside{mag.x + 0.12f, mag.y, mag.z};
    const Pose asideHeld = GripWithPoint(aside, {0, 0, 1}, {0, 1, 0}, c.offset);
    const float asideAngle = wristglance::GazeAngle(LookAt(kEyes, mag), wristglance::detail::GlancePoint(asideHeld, c));
    Check(asideAngle > 0.30f && wristglance::InView(LookAt(kEyes, mag), asideHeld, c), "%.0f degrees off the look's middle: read",
          asideAngle * 57.3f);
    // 50 cm out (the old limit was 45).
    const V3 out{0.04f, 1.45f, -0.48f};
    Check(wristglance::InView(LookAt(kEyes, out), GripWithPoint(out, {0, 0, 1}, {0, 1, 0}, c.offset), c), "held 50 cm out: read");
    // The palm 100 degrees off the way to the eyes (the old rule wanted it within 90: a magazine turned over to read its top tips it past).
    const float tip = 1.745f;
    const Pose turned = GripWithPoint(mag, {0, std::sin(tip), std::cos(tip)}, {0, 0, 1}, c.offset);
    Check(wristglance::InView(LookAt(kEyes, mag), turned, c), "the palm 100 degrees off: read");
    {
        // Held so for 3 s: shown once and never hidden again (the stay condition was stricter than the show: a flicker every 0.45 s).
        wristglance::Glance g(c);
        int changes = 0;
        bool was = false;
        for (int i = 0; i < 270; ++i) {
            const bool now = g.Update(LookAt(kEyes, mag), turned, true, kFrame);
            changes += now != was;
            was = now;
        }
        Check(was && changes == 1, "the palm 100 degrees off held 3 s: shown once, never hidden (%d changes)", changes);
    }
    // Each refusal named.
    const V3 far{0.04f, 1.40f, -0.70f};
    const char* tooFar = wristglance::Refusal(LookAt(kEyes, far), GripWithPoint(far, {0, 0, 1}, {0, 1, 0}, c.offset), c);
    Check(tooFar != nullptr && std::strstr(tooFar, "far") != nullptr, "70 cm out: \"%s\"", tooFar ? tooFar : "(none)");
    const char* away = wristglance::Refusal(LookAt(kEyes, {0.0f, 1.6f, -1.0f}), held, c);
    Check(away != nullptr && std::strstr(away, "looked at") != nullptr, "the eyes ahead: \"%s\"", away ? away : "(none)");
    const char* back = wristglance::Refusal(LookAt(kEyes, mag), GripWithPoint(mag, {0, 0, -1}, {0, 1, 0}, c.offset), c);
    Check(back != nullptr && std::strstr(back, "palm") != nullptr, "its back to the eyes: \"%s\"", back ? back : "(none)");
}

// The map only with the hand free (#110).
void MapHandFree() {
    printf("10 the map only with the hand free\n");
    Check(!wristglance::MapHandBusy(false, false, false, false), "a free hand: not busy");
    Check(wristglance::MapHandBusy(true, false, false, false) && wristglance::MapHandBusy(false, true, false, false) &&
              wristglance::MapHandBusy(false, false, true, false) && wristglance::MapHandBusy(false, false, false, true),
          "the gun in two hands, something in the hand, a magazine in it, the hand on the gun alone: each busy");
    {
        // The wiring (the verifier's REJECT: the handguard alone, a regrip, the grip in the left were none of the first three): wristdraw passes
        // the left hand's every hold, the gun's own included.
        FILE* f = nullptr;
        std::string src;
        if (fopen_s(&f, "src/wristdraw.cpp", "rb") == 0 && f) {
            char buf[4096];
            size_t n;
            while ((n = fread(buf, 1, sizeof buf, f)) > 0)
                src.append(buf, n);
            fclose(f);
        }
        Check(!src.empty() && src.find("wristglance::MapHandBusy(hands::TwoHands(), hands::HoldsSomething(0), hands::MagazineIn(0), hands::HandInUse(0))") !=
                                  std::string::npos,
              "wristdraw.cpp passes HandInUse(0) (the gun's own holds of the left)");
    }
    const wristglance::Config c = wristglance::QuickWrist();
    const Scene s = Glance(c);
    wristglance::Glance g(c);
    bool any = false;
    for (int i = 0; i < 270; ++i)
        any |= g.Update(s.head, s.watch, true, kFrame, true);
    Check(!any, "busy at the watch pose: never in 3 s");
    // Swept through: 0.15 s at the pose, 0.3 s away, over and over.
    g.Reset();
    any = false;
    for (int round = 0; round < 6; ++round) {
        for (int i = 0; i < 13; ++i)
            any |= g.Update(s.head, s.watch, true, kFrame);
        for (int i = 0; i < 27; ++i)
            any |= g.Update(s.head, s.back, true, kFrame);
    }
    Check(!any, "the watch pose swept through for 0.15 s at a time: never");
    g.Reset();
    const int shown = FramesUntil(g, s.head, s.watch, true, 1.0f, true);
    Check(shown > 0 && shown * kFrame <= 0.3f, "held at the pose: shown at %.2f s", shown * kFrame);
}

int main() {
    GripAxes();
    Helpers();
    LeftWrist();
    Deliberate();
    RightWrist();
    LeftHanded();
    QuickWrist();
    HeldMagazine();
    MagazineCheck();
    MapHandFree();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
