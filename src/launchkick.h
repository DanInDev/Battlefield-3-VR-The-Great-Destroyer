#pragma once
// A tube launcher's kick (the SMAW's, the Stinger's, the Javelin's, the AT4's: never the grenade launcher's) struck once its rocket has surely left the
// tube, with the look held on the hands' own line from the round's leaving till the kick has settled: nothing the kick turns can steer a rocket
// (recoilrun.cpp, recoil.txt "launchwait" and "launchaim"; hands.cpp aims along the gun as held while it says so). Pure: tools/launchkicktest.cpp.
#include <cmath>

#include "recoil.h"

namespace launchkick {

constexpr float kWait = 0.067f;       // seconds from the round seen leaving to its kick: the rocket (40 m/s and more) is 2.7 m out of the tube by then
constexpr float kWaitMost = 0.5f;
constexpr double kHoldMost = 3.0;     // seconds the look is held at most
constexpr double kTriggerLately = 1.0;  // a count going down with the fire button not down within this long isn't a round (a load, a script)

inline bool Tube(recoil::Kind k) { return k == recoil::Kind::kRocket || k == recoil::Kind::kMissile || k == recoil::Kind::kAt4; }

// The rounds from the frame they are seen leaving until they strike, `wait` seconds on (0: that frame). Not held, or another gun: none waits (none
// struck later). A round seen while others wait strikes with them (at most recoil::kMostShots).
struct Launch {
    int waiting = 0;
    float left = 0.0f;
};
inline int Launched(Launch& l, int seen, bool held, bool newGun, float wait, float dt) {
    if (!held || newGun)
        l = Launch{};
    if (!held)
        return 0;
    if (seen > 0) {
        if (!l.waiting)
            l.left = std::isfinite(wait) ? std::fmin(std::fmax(wait, 0.0f), kWaitMost) : 0.0f;
        l.waiting = l.waiting + seen < recoil::kMostShots ? l.waiting + seen : recoil::kMostShots;
    } else if (l.waiting) {
        l.left -= std::isfinite(dt) ? std::fmax(dt, 0.0f) : 0.0f;
    }
    if (l.waiting && l.left <= 1e-6f) {
        const int n = l.waiting;
        l = Launch{};
        return n;
    }
    return 0;
}

// The look held on the hands' line: from a round seen leaving, through its wait and its kick, till the kick has settled (or kHoldMost, or the gun no
// longer held).
enum class Ended { kNo, kSettled, kLate, kLetGo };
struct Aim {
    double since = -1.0;  // the last round seen leaving (the caller's clock); below 0: not held
    bool Held() const { return since >= 0.0; }
};
inline Ended StepAim(Aim& a, int seen, bool held, bool waiting, const recoil::Output& kick, double now) {
    if (held && seen > 0)
        a.since = now;
    if (!a.Held())
        return Ended::kNo;
    Ended end = Ended::kNo;
    const float turn = std::sqrt(kick.pitch * kick.pitch + kick.yaw * kick.yaw);
    if (!held)
        end = Ended::kLetGo;
    else if (now - a.since > kHoldMost)
        end = Ended::kLate;
    else if (seen <= 0 && !waiting && (!kick.active || (turn < 0.05f && std::fabs(kick.lift) < 0.001f && std::fabs(kick.back) < 0.001f)))
        end = Ended::kSettled;
    if (end != Ended::kNo)
        a = Aim{};
    return end;
}

}  // namespace launchkick
