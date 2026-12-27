// Grenades by hand, the gestures without the game (src/grenadehands.h, issue #60; BF4-VR's grenade_hands): the off hand takes a grenade at the
// right chest (bodyzones' grenade place, #56), the gun hand pulls the pin, a let-go throws with the hand's speed, drops it or puts it back. The
// cases are BF4-VR's tests/reload_test.cpp grenade tests carried over (its rig: 90 Hz, room metres), at this fork's place and pin reach.
// Each check prints PASS or FAIL; the exit code is the number failed.
//   1  take and throw: the hand at the grenade claims its grip, a squeeze takes one; the pin held alone doesn't arm, a 5 cm pull does; an
//      overarm and an underarm throw leave with the hand's speed (within 5 percent); the hand empty after
//   2  let-go: pin in, back to the chest; pin out and still, dropped at the hand; a hand stopped 0.1 s before the fingers open still throws;
//      no grenade left, nothing taken; tracking lost, back (never thrown from a stale pose)
//   3  the pin: a grip far from the grenade (on the gun, 20 cm off) pulls nothing; a squeeze made on the way counts on arriving, one held long
//      before doesn't; while a grenade is held the gun hand's grip is the pin's wherever the hand is (#60's goal), never the gun's
//   (1 and 2 also: the pull exact, 4 cm not, 5.5 cm out; the throw's line, 1.0 m/s dropped, 2.0 m/s thrown)
//   4  the teeth (BF4-VR's): held at the mouth a moment, yanked away arms it; swept past doesn't
//   5  either hand: with the gun away the gun hand takes it, the off hand pulls the pin, the gun hand throws; with the gun in hand never
//   6  the place: bodyzones' grenade place in the room, turned and sized with the player: the left hand there takes, 15 cm off it doesn't
//   7  the free-hand rule: a hand holding something (offFree, eitherHand false) neither takes nor claims; the other free one takes
//   9  the pin always: flung with it in, back; the hands pulled apart by either; the ring hooked on the left hand on the gun (BF4-VR's)
// Usage: grenadehandstest

#include <cmath>
#include <cstdarg>
#include <cstdio>

#include "../src/grenadehands.h"

namespace {

using grenadehands::Event;
using grenadehands::V3;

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

float Length(V3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
bool Close(float a, float b, float e) { return std::fabs(a - b) <= e; }

// BF4-VR's grenade_rig: the head at the origin, the grenade low on the chest, the hands at rest.
struct Rig {
    grenadehands::Hands hands;
    grenadehands::Frame frame;
    Rig() {
        frame.seconds = 1.0f / 90.0f;
        frame.handsValid = true;
        frame.grenade = {0.0f, -0.7f, -0.1f};
        frame.offHand = {-0.25f, -0.4f, -0.3f};
        frame.gunHand = {0.15f, -0.25f, -0.35f};
    }
    grenadehands::Result Step() { return hands.Update(frame); }
    // The holding hand (the off hand, or the gun hand) moved to target in a straight line over seconds at 90 Hz; the last result.
    grenadehands::Result Move(V3 target, float seconds, bool gunHand = false) {
        V3& hand = gunHand ? frame.gunHand : frame.offHand;
        const V3 start = hand;
        const int steps = static_cast<int>(seconds * 90.0f + 0.5f);
        grenadehands::Result r;
        for (int i = 1; i <= steps; ++i) {
            const float f = static_cast<float>(i) / static_cast<float>(steps);
            hand = {start.x + (target.x - start.x) * f, start.y + (target.y - start.y) * f, start.z + (target.z - start.z) * f};
            r = Step();
        }
        return r;
    }
    // Take one and pull its pin (the gun hand 5 cm from the grenade, pulled 8 cm away); the grenade then at (-0.1, -0.3, -0.3).
    void TakeArmed() {
        frame.offHand = frame.grenade;
        Step();
        frame.offGrip = true;
        Step();
        Move({-0.1f, -0.3f, -0.3f}, 0.4f);
        frame.gunHand = {-0.06f, -0.3f, -0.3f};
        frame.gunGrip = true;
        Step();
        frame.gunHand = {0.02f, -0.3f, -0.3f};
        Step();
        frame.gunGrip = false;
        Step();
    }
};

void TakeAndThrow() {
    printf("1  take and throw\n");
    Rig g;
    g.Step();
    g.frame.offHand = g.frame.grenade;
    grenadehands::Result r = g.Step();
    Check(r.offBusy && !r.holding, "the left hand at the grenade claims its grip");
    g.frame.offGrip = true;
    r = g.Step();
    Check(r.event == Event::Taken && r.holding && r.hand == 0, "a squeeze there takes a grenade");
    g.Move({-0.1f, -0.3f, -0.3f}, 0.3f);
    g.frame.gunHand = {-0.05f, -0.28f, -0.3f};
    r = g.Step();
    Check(r.gunBusy, "the right hand at the grenade: its grip belongs to the pin");
    g.frame.gunGrip = true;
    r = g.Step();
    Check(!r.armed && r.event == Event::None, "the pin held alone doesn't arm");
    g.frame.gunHand = {-0.03f, -0.28f, -0.3f};
    r = g.Step();
    Check(!r.armed, "pulled 2 cm: not yet");
    g.frame.gunHand = {-0.01f, -0.28f, -0.3f};
    r = g.Step();
    Check(!r.armed, "pulled 4 cm: not yet");
    g.frame.gunHand = {0.005f, -0.28f, -0.3f};
    r = g.Step();
    Check(r.event == Event::PinPulled && r.armed, "pulled 5.5 cm away: the pin out");
    g.frame.gunGrip = false;
    g.Step();
    // Overarm: 0.5 m forward and up in 0.1 s.
    const V3 from = g.frame.offHand, to{-0.1f, -0.1f, -0.75f};
    g.Move(to, 0.1f);
    g.frame.offGrip = false;
    r = g.Step();
    const V3 hand{(to.x - from.x) / 0.1f, (to.y - from.y) / 0.1f, (to.z - from.z) / 0.1f};
    const float speed = Length(r.velocity), handSpeed = Length(hand);
    Check(r.event == Event::Thrown, "overarm, let go moving: thrown");
    Check(Close(speed, handSpeed, handSpeed * 0.05f) && r.velocity.z < -3.0f && r.velocity.y > 1.0f, "  at the hand's speed: %.2f m/s, the hand's %.2f",
          speed, handSpeed);
    Check(Close(r.position.x, to.x, 1e-3f) && Close(r.position.z, to.z, 1e-3f), "  from where the hand let go");
    Check(!r.holding && !r.offBusy && !r.armed, "the hand empty after the throw");

    // Underarm: low and forward, 3 m/s along -z and a little up.
    Rig u;
    u.TakeArmed();
    u.Move({-0.1f, -0.6f, -0.2f}, 0.3f);
    const V3 low = u.frame.offHand, ahead{-0.1f, -0.5f, -0.5f};
    u.Move(ahead, 0.1f);
    u.frame.offGrip = false;
    r = u.Step();
    const V3 under{(ahead.x - low.x) / 0.1f, (ahead.y - low.y) / 0.1f, (ahead.z - low.z) / 0.1f};
    Check(r.event == Event::Thrown && Close(Length(r.velocity), Length(under), Length(under) * 0.05f) && r.velocity.z < 0.0f,
          "underarm: thrown at the hand's %.2f m/s (%.2f)", Length(under), Length(r.velocity));
}

// 9: the pin as BF4-VR has it, and never a throw without it (the owner, 2026-12-28: "always be required to pull the pin").
void PinAlways() {
    printf("9  the pin always, BF4-VR's way\n");
    Rig f;
    f.frame.offHand = f.frame.grenade;
    f.Step();
    f.frame.offGrip = true;
    f.Step();
    f.Move({-0.1f, -0.2f, -0.8f}, 0.15f);
    f.frame.offGrip = false;
    grenadehands::Result r = f.Step();
    Check(r.event == Event::PutBack && !r.lost && Length(r.velocity) > 3.0f && r.held > 0.1f && r.held < 0.25f,
          "flung with the pin in (%.1f m/s, %.2f s after the take): back to the chest", Length(r.velocity), r.held);
    // The ring held still, the grenade pulled away from it; both moving together pull nothing.
    Rig g;
    g.frame.offHand = g.frame.grenade;
    g.Step();
    g.frame.offGrip = true;
    g.Step();
    g.Move({-0.1f, -0.3f, -0.3f}, 0.4f);
    g.frame.gunHand = {-0.02f, -0.3f, -0.3f};
    g.frame.gunGrip = true;
    g.Step();
    g.frame.offHand.y += 0.2f, g.frame.gunHand.y += 0.2f;
    r = g.Step();
    Check(!r.armed, "both hands moved 20 cm together: the pin still in");
    g.frame.offHand.x -= 0.06f;
    r = g.Step();
    Check(r.event == Event::PinPulled && r.armed, "the grenade pulled 6 cm away from the hand on the ring: the pin out");
    // The left hand on the gun: the right hand's grenade hooked on it, no squeeze.
    for (int k = 0; k < 2; ++k) {
        const bool onGun = k == 0;
        Rig h;
        h.frame.eitherHand = true, h.frame.offFree = false, h.frame.offHoldsGun = onGun;
        h.frame.offGrip = true;
        for (int i = 0; i < 90; ++i)
            h.Step();
        h.frame.gunHand = h.frame.grenade;
        h.Step();
        h.frame.gunGrip = true;
        r = h.Step();
        const bool took = r.event == Event::Taken && r.hand == 1;
        h.Move({-0.19f, -0.4f, -0.3f}, 0.4f, true);
        r = h.Move({0.0f, -0.35f, -0.35f}, 0.2f, true);
        Check(took && r.armed == onGun, onGun ? "hooked on the left hand on the gun and pulled away: the pin out" : "  a left hand not on the gun, its squeeze old: nothing");
    }
}

void LetGo() {
    printf("2  let-go\n");
    Rig g;
    g.frame.offHand = g.frame.grenade;
    g.Step();
    g.frame.offGrip = true;
    g.Step();
    g.Move({-0.1f, -0.3f, -0.3f}, 0.4f);
    g.frame.offGrip = false;
    grenadehands::Result r = g.Step();
    Check(r.event == Event::PutBack && !r.holding, "the pin in, let go: back to the chest");

    Rig d;
    d.TakeArmed();
    for (int i = 0; i < 20; ++i)
        d.Step();
    d.frame.offGrip = false;
    r = d.Step();
    Check(r.event == Event::Dropped && Length(r.velocity) < 1.5f, "the pin out, let go still: dropped at the hand");

    // The throw's line, 1.5 m/s: a let-go moving at 1.0 m/s drops, at 2.0 m/s throws (each straight for 0.1 s, so the hand's speed is exact).
    const float speeds[2] = {1.0f, 2.0f};
    for (float v : speeds) {
        Rig s;
        s.TakeArmed();
        for (int i = 0; i < 18; ++i)
            s.Step();  // (0.2 s still: the carry from the chest, 1.15 m/s, out of the 0.15 s looked back at)
        const V3 at = s.frame.offHand;
        s.Move({at.x, at.y, at.z - v * 0.1f}, 0.1f);
        s.frame.offGrip = false;
        r = s.Step();
        const bool thrown = v > 1.5f;
        Check(r.event == (thrown ? Event::Thrown : Event::Dropped) && Close(Length(r.velocity), v, v * 0.05f), "let go moving at %.1f m/s: %s (%.2f)", v,
              thrown ? "thrown" : "dropped", Length(r.velocity));
    }

    Rig late;
    late.TakeArmed();
    late.Move({-0.1f, -0.1f, -0.8f}, 0.1f);
    for (int i = 0; i < 9; ++i)
        late.Step();
    late.frame.offGrip = false;
    r = late.Step();
    Check(r.event == Event::Thrown, "the hand stopped 0.1 s before the fingers opened: still thrown (the fastest of the last 0.15 s)");
    Rig stale;
    stale.TakeArmed();
    stale.Move({-0.1f, -0.1f, -0.8f}, 0.1f);
    for (int i = 0; i < 27; ++i)
        stale.Step();
    stale.frame.offGrip = false;
    r = stale.Step();
    Check(r.event == Event::Dropped, "stopped 0.3 s before: dropped, the throw long over");

    Rig none;
    none.frame.haveGrenade = false;
    none.frame.offHand = none.frame.grenade;
    none.Step();
    none.frame.offGrip = true;
    r = none.Step();
    Check(r.event == Event::None && !r.holding, "no grenade left: nothing taken");

    Rig lost;
    lost.TakeArmed();
    lost.Move({-0.1f, -0.1f, -0.8f}, 0.1f);
    lost.frame.handsValid = false;
    r = lost.Step();
    Check(r.event == Event::PutBack && !r.holding && !r.armed, "tracking lost while moving fast: back, never a throw");
    lost.frame.handsValid = true;
    lost.frame.offGrip = false;
    r = lost.Step();
    Check(r.event == Event::None, "  and the let-go after it throws nothing");
}

void Pin() {
    printf("3  the pin\n");
    Rig far;
    far.frame.offHand = far.frame.grenade;
    far.Step();
    far.frame.offGrip = true;
    far.Step();
    far.Move({-0.1f, -0.3f, -0.3f}, 0.3f);
    far.frame.gunHand = {0.15f, -0.25f, -0.35f};  // on the gun, 27 cm off
    far.frame.gunGrip = true;
    grenadehands::Result r = far.Step();
    far.frame.gunHand = {0.25f, -0.25f, -0.35f};
    r = far.Step();
    Check(!r.armed, "the right hand's grip on the gun, far from the grenade: pulls nothing");
    far.frame.gunGrip = false;
    r = far.Step();
    Check(r.gunBusy && r.offBusy, "  its grip let go 35 cm from the grenade while one is held: the grenade's (the pin's), not the gun's");
    Rig before;
    before.Step();
    Check(!before.Step().gunBusy, "  no grenade held, the right hand away from the chest: its grip the gun's");
    far.frame.gunHand = {0.10f, -0.3f, -0.3f};  // 20 cm: just outside the reach
    far.frame.gunGrip = true;
    far.Step();
    far.frame.gunHand = {0.16f, -0.3f, -0.3f};
    r = far.Step();
    Check(!r.armed, "squeezed 20 cm from the grenade (outside the 18 cm reach) and pulled: nothing");

    for (int pass = 0; pass < 2; ++pass) {
        const bool late = pass == 1;
        Rig g;
        g.frame.gunGrip = true;  // the right hand holds the gun
        g.Step();
        g.frame.offHand = g.frame.grenade;
        g.frame.offGrip = true;
        g.Step();
        g.Move({-0.1f, -0.3f, -0.3f}, 0.3f);
        g.frame.gunGrip = false;  // lets go of the gun
        g.Step();
        g.frame.gunGrip = true;  // and closes 20 cm short of the grenade
        g.frame.gunHand = {0.1f, -0.28f, -0.3f};
        g.Step();
        for (int i = 0; i < (late ? 60 : 18); ++i)
            g.Step();
        g.frame.gunHand = {-0.05f, -0.28f, -0.3f};
        g.Step();
        g.frame.gunHand = {0.03f, -0.25f, -0.3f};
        r = g.Step();
        if (late)
            Check(!r.armed, "a squeeze held 0.7 s before arriving: the pin not taken");
        else
            Check(r.event == Event::PinPulled && r.armed, "squeezed on the way (0.2 s), arriving at the grenade: the pin out");
    }
}

void Teeth() {
    printf("4  the teeth\n");
    Rig g;
    g.frame.hasMouth = true;
    g.frame.mouth = {0.0f, -0.08f, -0.09f};
    g.Step();
    g.frame.offHand = g.frame.grenade;
    g.Step();
    g.frame.offGrip = true;
    grenadehands::Result r = g.Step();
    Check(r.event == Event::Taken, "a grenade taken");
    g.Move({0.0f, -0.08f, -0.12f}, 0.05f);
    r = g.Move({-0.25f, -0.35f, -0.35f}, 0.1f);
    Check(!r.armed && !r.pinBitten, "swept past the mouth: still pinned");
    g.Move({0.0f, -0.09f, -0.12f}, 0.2f);
    for (int i = 0; i < 27; ++i)
        r = g.Step();
    Check(r.pinBitten && !r.armed, "held at the mouth 0.3 s: the pin in the teeth");
    int pulled = 0;
    for (int i = 1; i <= 14; ++i) {
        g.frame.offHand = {-0.25f * i / 14.0f, -0.09f - 0.21f * i / 14.0f, -0.12f - 0.23f * i / 14.0f};
        r = g.Step();
        pulled += r.event == Event::PinPulled;
    }
    Check(pulled == 1 && r.armed, "yanked away: the pin out, its event once (for the sound): %d", pulled);

    // The owner 2026-12-21: "below your eyes, near the mouth". The mouth's place from the head (MouthPoint), the pull said as the teeth's.
    const bodyzones::Q4 level{};
    const V3 eyes{0.3f, 1.65f, -0.2f};
    const V3 m = grenadehands::MouthPoint(eyes, level);
    Check(Close(m.x, 0.3f, 1e-5f) && Close(m.y, 1.55f, 1e-5f) && Close(m.z, -0.28f, 1e-5f), "level head: the mouth 10 cm below the eyes, 8 cm ahead (%.2f %.2f %.2f)",
          m.x, m.y, m.z);
    const float s45 = 0.70710678f, c45 = 0.70710678f;  // (half of 90 degrees)
    const V3 turned = grenadehands::MouthPoint(eyes, {0.0f, s45, 0.0f, c45});  // turned 90 degrees left: ahead is -x
    Check(Close(turned.x, 0.22f, 1e-4f) && Close(turned.z, -0.2f, 1e-4f) && Close(turned.y, 1.55f, 1e-4f),
          "head turned left 90 degrees: the mouth turns with it (%.3f %.3f %.3f)", turned.x, turned.y, turned.z);
    const float s30 = 0.5f, c30 = 0.86602540f;  // (half of 60 degrees about x: looking down 60)
    const V3 bowed = grenadehands::MouthPoint(eyes, {-s30, 0.0f, 0.0f, c30});
    // (Bowed, the face turns down: the chin drops and comes back towards the neck, the mouth with it: lower, and less far ahead than level.)
    Check(bowed.y < m.y - 0.01f && bowed.z > m.z + 0.03f, "looking down 60 degrees: the mouth tips with the head (y %.3f, z %.3f)", bowed.y, bowed.z);

    // Where it is not: at the forehead (6 cm above the eyes), at the ear (12 cm to the side), at the chin's front (15 cm ahead): no bite.
    const V3 notMouth[3] = {{0.0f, 0.06f, -0.04f}, {0.12f, -0.05f, 0.0f}, {0.0f, -0.10f, -0.25f}};
    const char* names[3] = {"at the forehead", "at the ear", "a hand's width in front of the chin"};
    for (int k = 0; k < 3; ++k) {
        Rig h;
        h.frame.hasMouth = true;
        h.frame.mouth = grenadehands::MouthPoint({0.0f, 0.0f, 0.0f}, level);
        h.frame.offHand = h.frame.grenade;
        h.Step();
        h.frame.offGrip = true;
        h.Step();
        h.Move(notMouth[k], 0.2f);
        for (int i = 0; i < 45; ++i)
            r = h.Step();
        Check(!r.pinBitten && !r.armed, "held 0.5 s %s: no bite", names[k]);
    }

    // Either hand: the right holds it (the gun away) and bites; the pull is said as the teeth's (byTeeth), the bite ticked once.
    Rig right;
    right.frame.hasMouth = true;
    right.frame.eitherHand = true;
    right.frame.mouth = grenadehands::MouthPoint({0.0f, 0.0f, 0.0f}, level);
    right.frame.gunHand = right.frame.grenade;
    right.Step();
    right.frame.gunGrip = true;
    right.Step();
    right.Move({0.0f, -0.10f, -0.10f}, 0.2f, true);
    int bites = 0;
    for (int i = 0; i < 27; ++i)
        bites += right.Step().biteNow;
    bool byTeeth = false;
    pulled = 0;
    for (int i = 1; i <= 14; ++i) {
        right.frame.gunHand = {0.25f * i / 14.0f, -0.10f - 0.21f * i / 14.0f, -0.10f - 0.23f * i / 14.0f};
        r = right.Step();
        if (r.event == Event::PinPulled)
            ++pulled, byTeeth = r.byTeeth;
    }
    Check(bites == 1 && pulled == 1 && byTeeth && r.armed && r.hand == 1, "the right hand's grenade: bitten once (%d), pulled by the teeth (said so: %d)", bites,
          byTeeth);
    // A pin pulled by hand is never said as the teeth's.
    Rig hand;
    hand.TakeArmed();
    Check(hand.frame.offGrip && !hand.Step().byTeeth, "the pin by hand: byTeeth stays false");
}

void EitherHand() {
    printf("5  either hand\n");
    Rig plain;
    plain.Step();
    plain.frame.gunHand = plain.frame.grenade;
    plain.frame.gunGrip = true;
    grenadehands::Result r = plain.Step();
    Check(!r.holding, "the gun in the right hand: it never takes a grenade");

    Rig g;
    g.frame.eitherHand = true;
    g.Step();
    g.frame.gunHand = g.frame.grenade;
    r = g.Step();
    Check(r.gunBusy && !r.holding, "the gun away, the right hand at the grenade claims its grip");
    g.frame.gunGrip = true;
    r = g.Step();
    Check(r.event == Event::Taken && r.holding && r.hand == 1, "the right hand takes it");
    g.frame.gunHand = {0.1f, -0.3f, -0.3f};
    g.Step();
    g.frame.offHand = {0.05f, -0.28f, -0.3f};
    r = g.Step();
    Check(r.offBusy, "the left hand at the grenade claims its grip");
    g.frame.offGrip = true;
    g.Step();
    g.frame.offHand = {-0.03f, -0.25f, -0.3f};
    r = g.Step();
    Check(r.event == Event::PinPulled && r.armed, "the left hand pulls the pin");
    g.frame.offGrip = false;
    g.Step();
    g.Move({0.1f, -0.1f, -0.75f}, 0.1f, true);
    g.frame.gunGrip = false;
    r = g.Step();
    Check(r.event == Event::Thrown && r.velocity.z < -3.0f && Close(r.position.x, 0.1f, 1e-3f), "the right hand throws it, from where it is");
}

void Place() {
    printf("6  the place\n");
    // A player standing at (1, 1.7, 2) turned 90 degrees left: the grenade's place from bodyzones, the left hand there.
    const V3 head{1.0f, 1.7f, 2.0f};
    const float yaw = 1.5707964f;
    const V3 at = grenadehands::GrenadePlace(head, yaw, false, {});
    const V3 straight = grenadehands::GrenadePlace({0.0f, 1.7f, 0.0f}, 0.0f, false, {});
    Check(straight.x > 0.05f && straight.y < 1.5f, "looking along -z: right of the middle (x %.2f), on the chest (y %.2f)", straight.x, straight.y);
    Check(Close(at.y, straight.y, 1e-4f) && at.z < head.z - 0.05f, "turned 90 degrees left: the right side is towards -z (z %.2f)", at.z);
    Rig g;
    g.frame.grenade = at;
    g.frame.offHand = {at.x + 0.05f, at.y, at.z};
    g.Step();
    g.frame.offGrip = true;
    Check(g.Step().event == Event::Taken, "the left hand 5 cm from it takes");
    Rig off;
    off.frame.grenade = at;
    off.frame.offHand = {at.x, at.y - 0.15f, at.z};
    off.Step();
    off.frame.offGrip = true;
    Check(off.Step().event == Event::None, "15 cm below it: nothing");
    bodyzones::Size tall;
    tall.scale = 1.2f;
    Rig big;
    big.frame.grenade = at;
    big.frame.reachScale = tall.scale;
    big.frame.offHand = {at.x, at.y - 0.11f, at.z};
    big.Step();
    big.frame.offGrip = true;
    Check(big.Step().event == Event::Taken, "a player 1.2 times the reference: the reach 1.2 times too (11 cm takes)");
}

void FreeHand() {
    printf("7  the free-hand rule (grenadefree.h, the owner 2026-12-21): a hand that holds something takes nothing, and claims no grip\n");
    Rig held;
    held.frame.offFree = false;  // (the left on the handguard, or the defibrillator's paddle)
    held.frame.offHand = held.frame.grenade;
    grenadehands::Result r = held.Step();
    Check(!r.offBusy, "the left holding something at the grenade: its grip not claimed");
    held.frame.offGrip = true;
    r = held.Step();
    Check(r.event == Event::None && !r.holding, "its squeeze takes nothing");
    Rig right;
    right.frame.offFree = false;
    right.frame.eitherHand = true;  // (the T-UGS in the left, the right free)
    right.frame.gunHand = right.frame.grenade;
    right.Step();
    right.frame.gunGrip = true;
    r = right.Step();
    Check(r.event == Event::Taken && r.hand == 1, "the left busy, the right free: the right takes it");
    Rig both;
    both.frame.offFree = true;
    both.frame.eitherHand = true;
    both.frame.offHand = both.frame.grenade;
    both.Step();
    both.frame.offGrip = true;
    r = both.Step();
    Check(r.event == Event::Taken && r.hand == 0, "both free (the gun slung): the left takes as before");
    Rig neither;
    neither.frame.offFree = false;
    neither.frame.eitherHand = false;  // (the rifle two-handed, the defibrillator)
    neither.frame.offHand = neither.frame.grenade;
    neither.frame.gunHand = neither.frame.grenade;
    neither.Step();
    neither.frame.offGrip = neither.frame.gunGrip = true;
    r = neither.Step();
    Check(r.event == Event::None && !r.offBusy && !r.gunBusy, "neither free: nothing taken, no grip claimed");
}

void Feel() {
    printf("8  the feel (#124): the grip's latch, the throw's launch\n");
    grenadehands::GripLatch g;
    Check(!g.Step(0.55f) && g.Step(0.65f), "closed only past 0.6");
    Check(g.Step(0.45f) && g.Step(0.30f) && g.Step(0.6f) && g.Step(0.3f), "half-closed, or one frame under 0.35, stays closed");
    Check(!g.Step(0.30f), "two frames under 0.35: open");
    Check(!g.Step(0.5f), "and open stays open till past 0.6 again");
    const grenadehands::Config c;
    const V3 hand{3.26f, 3.26f, 1.73f};  // (throw 7 in the headset: 4.9 m/s)
    const V3 v = grenadehands::LaunchVelocity(hand, true);
    const float speed = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    Check(std::fabs(speed - 4.9f * c.throwScale) < 0.1f && std::fabs(v.x / v.z - hand.x / hand.z) < 1e-4f, "a 4.9 m/s throw leaves at %.1f m/s, its line kept", speed);
    const V3 fast = grenadehands::LaunchVelocity({0.0f, 4.0f, 9.0f}, true);
    const float fastSpeed = std::sqrt(fast.x * fast.x + fast.y * fast.y + fast.z * fast.z);
    Check(std::fabs(fastSpeed - c.throwMost) < 1e-3f, "a hard one capped at the game's own %.2f m/s", fastSpeed);
    const V3 drop = grenadehands::LaunchVelocity({0.5f, -0.2f, 0.9f}, false);
    Check(drop.x == 0.5f && drop.y == -0.2f && drop.z == 0.9f, "a drop as slow as the hand");
}

}  // namespace

int main() {
    TakeAndThrow();
    PinAlways();
    LetGo();
    Pin();
    Teeth();
    EitherHand();
    Place();
    FreeHand();
    Feel();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
