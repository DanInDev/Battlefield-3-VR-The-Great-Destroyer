// mpactionstest: multiplayer's own actions from the controllers in together mode (src/mpactions.h, issue #41): the quick knife's thrust (BF4-VR's
// melee_gesture, ported), the spot's pointed hand and its trigger, and the scoreboard's input.

#include <cmath>
#include <cstdio>

#include "../src/mpactions.h"

namespace {

int g_failures = 0, g_checks = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failures;
}

// The head turned yaw radians about +y (0: looking along -z).
void Yaw(float yaw, float q[4]) {
    q[0] = 0.0f, q[1] = std::sin(yaw / 2), q[2] = 0.0f, q[3] = std::cos(yaw / 2);
}

// A thrust: the hand still for 0.2 s, then moving along (dx, dz) at speed m/s for 0.15 s, 90 frames a second. The strikes counted.
int Run(const float q[4], float dx, float dz, float speed, bool busy = false, float stillFor = 0.2f, mpactions::Thrust* keep = nullptr) {
    mpactions::Thrust local;
    mpactions::Thrust& t = keep ? *keep : local;
    const mpactions::ThrustConfig c;
    float hand[3] = {0.2f, 1.3f, -0.3f};
    const float dt = 1.0f / 90.0f;
    int strikes = 0;
    for (float s = 0; s < stillFor; s += dt)
        strikes += mpactions::StepThrust(t, c, q, hand, true, busy, dt);
    for (float s = 0; s < 0.15f; s += dt) {
        hand[0] += dx * speed * dt, hand[2] += dz * speed * dt;
        strikes += mpactions::StepThrust(t, c, q, hand, true, busy, dt);
    }
    return strikes;
}

}  // namespace

int main() {
    float ahead[4];
    Yaw(0.0f, ahead);
    // The thrust.
    Check(Run(ahead, 0, -1, 3.5f) == 1, "m1 a thrust ahead at 3.5 m/s: one strike");
    Check(Run(ahead, 0, -1, 1.5f) == 0, "m2 a push ahead at 1.5 m/s (bringing the gun up): none");
    Check(Run(ahead, 0, 1, 3.5f) == 0, "m3 the hand pulled back fast (recoil, a reload's pull): none");
    Check(Run(ahead, 1, 0, 3.5f) == 0, "m4 a fast sweep to the side: none");
    Check(Run(ahead, 0, -1, 3.5f, true) == 0, "m5 the gun hand carrying a magazine: none");
    {
        float turned[4];
        Yaw(1.5707964f, turned);  // looking along -x
        Check(Run(turned, -1, 0, 3.5f) == 1 && Run(turned, 0, -1, 3.5f) == 0, "m6 the head turned a quarter left: a thrust along -x strikes, along -z doesn't");
    }
    {
        float down[4] = {std::sin(-0.6f), 0.0f, 0.0f, std::cos(-0.6f)};  // the head pitched 69 degrees down
        Check(Run(down, 0, -1, 3.5f) == 1, "m7 the head looking down: the strike still goes along the level forward");
    }
    {
        mpactions::Thrust t;
        const int first = Run(ahead, 0, -1, 3.5f, false, 0.2f, &t);
        const int again = Run(ahead, 0, -1, 3.5f, false, 0.0f, &t);  // at once, no pause
        const int later = Run(ahead, 0, -1, 3.5f, false, 0.9f, &t);  // after the cooldown, the hand still meanwhile
        Check(first == 1 && again == 0 && later == 1, "m8 a second thrust inside 0.8 s: none; after a still pause: one");
    }
    {
        mpactions::Thrust t;
        const mpactions::ThrustConfig c;
        float hand[3] = {0, 1.3f, -0.3f};
        mpactions::StepThrust(t, c, ahead, hand, true, false, 0.011f);
        hand[2] -= 0.5f;  // a jump of half a metre while untracked
        const bool lost = mpactions::StepThrust(t, c, ahead, hand, false, false, 0.011f);
        const bool back = mpactions::StepThrust(t, c, ahead, hand, true, false, 0.011f);
        Check(!lost && !back, "m9 the controller lost and found again elsewhere: no strike from the jump");
    }
    // Where the hand is from the head.
    {
        const float head[3] = {0, 1.6f, 0};
        const float out[3] = {0.1f, 1.45f, -0.55f};
        const mpactions::HandFromHead h = mpactions::Measure(ahead, head, out);
        Check(std::fabs(h.ahead - 0.55f) < 1e-4f && std::fabs(h.up + 0.15f) < 1e-4f && std::fabs(h.side - 0.1f) < 1e-4f,
              "p1 the hand 55 cm ahead, 15 cm low, 10 cm right: measured so");
        Check(mpactions::Pointing(h), "p2 that hand points");
        float turned[4];
        Yaw(1.5707964f, turned);  // looking along -x: the same hand is 10 cm behind the eyes and 55 cm to the right
        const mpactions::HandFromHead t = mpactions::Measure(turned, head, out);
        Check(std::fabs(t.ahead + 0.1f) < 1e-4f && std::fabs(t.side - 0.55f) < 1e-4f && !mpactions::Pointing(t),
              "p3 the head turned a quarter left: that hand 55 cm to the right, not pointing");
        const float hanging[3] = {-0.2f, 1.0f, -0.45f};
        Check(!mpactions::Pointing(mpactions::Measure(ahead, head, hanging)), "p4 a hand 60 cm below the eyes (arm hanging): not pointing");
        const float close[3] = {-0.15f, 1.35f, -0.30f};
        Check(!mpactions::Pointing(mpactions::Measure(ahead, head, close)), "p5 the hand 30 cm ahead (on the handguard's place): not pointing");
    }
    // The spot's pull.
    {
        mpactions::HandFromHead point;
        point.ahead = 0.55f, point.up = -0.1f;
        mpactions::HandFromHead low;
        low.ahead = 0.3f, low.up = -0.5f;
        mpactions::Spot s;
        const float pull[] = {0.0f, 0.3f, 0.7f, 0.9f, 0.5f, 0.3f, 0.0f};
        int taps = 0, zoomHeld = 0;
        for (float p : pull) {
            const mpactions::SpotOut o = mpactions::StepSpot(s, true, true, true, point, p);
            taps += o.tap, zoomHeld += o.holdZoom;
        }
        Check(taps == 1 && zoomHeld == 3, "s1 a pull while pointing: one Q tap, the zoom held off for the pull's 3 frames (0.7, 0.9, 0.5)");
        mpactions::Spot n;
        taps = zoomHeld = 0;
        for (float p : pull) {
            const mpactions::SpotOut o = mpactions::StepSpot(n, true, true, true, low, p);
            taps += o.tap, zoomHeld += o.holdZoom;
        }
        Check(taps == 0 && zoomHeld == 0, "s2 a pull with the hand low: no tap, the zoom as ever");
        mpactions::Spot g;
        Check(!mpactions::StepSpot(g, true, true, false, point, 0.9f).tap, "s3 the left hand on the handguard (not empty): no tap");
        mpactions::Spot c;
        Check(!mpactions::StepSpot(c, false, true, true, point, 0.9f).tap, "s4 the campaign: no tap");
        mpactions::Spot m;
        mpactions::StepSpot(m, true, true, true, low, 0.9f);  // pulled low (zooming)
        const mpactions::SpotOut moved = mpactions::StepSpot(m, true, true, true, point, 0.9f);
        Check(!moved.tap && !moved.holdZoom, "s5 a zoom's pull begun low, the hand raised while held: stays the zoom, no tap");
        mpactions::Spot u;
        Check(!mpactions::StepSpot(u, true, false, true, point, 0.9f).tap, "s6 the left controller not tracked: no tap");
    }
    // The scoreboard's input.
    Check(mpactions::PickIsScoreboard(true) && !mpactions::PickIsScoreboard(false), "b1 the pick input is the scoreboard in together mode only");
    // No pick by a button where the holsters switch (#95).
    Check(!mpactions::PickByButton(true, true), "h1 together mode with the holsters: no weapon picked by a button");
    Check(mpactions::PickByButton(true, false) && mpactions::PickByButton(false, true) && mpactions::PickByButton(false, false),
          "h2 the holsters off, or the campaign: the buttons pick as before");
    std::printf("%d of %d checks failed\n", g_failures, g_checks);
    return g_failures ? 1 : 0;
}
