#pragma once
// The trigger hand's index finger during a reload by hand (#72): off the trigger, straight along the frame, while the other hand has a magazine, the
// handle or the lid, or the gun has no magazine in it. The trigger pulled takes it back at once. Each gun's grip bends that finger its own way, so
// what straightens it is measured from the game's own hand as it's drawn (handpose::RightIndexBends), not a number a gun. No game in here:
// tools/triggerfingertest.cpp.
#include <algorithm>
#include <cmath>

namespace triggerfinger {

constexpr float kOutSeconds = 0.10f;   // about how long the finger takes off the trigger
constexpr float kBackSeconds = 0.035f; // ... and back onto it
constexpr float kPulled = 0.05f;       // the trigger pulled this far: the finger is on it
// What's left of each joint's bend with the finger off (knuckle, middle, last; degrees from the glove's own resting hand): nearly straight, not stiff.
constexpr float kAlong[3] = {4.0f, 4.0f, 2.0f};

// Whether the finger belongs off the trigger: a reload by hand under way on a gun that's in the hand.
inline bool Off(bool together, bool gunHeld, bool otherHandBusy, bool magazineOut, float pull) {
    return together && gunHeld && (otherHandBusy || magazineOut) && !(pull > kPulled);
}

// The finger waits this long after the other hand let go: between the magazine and the handle it stays where it is, not back for an instant.
constexpr float kLinger = 0.4f;
// Off, held on for kLinger once it stops, but for a pull: waited is the seconds since it was last asked for (kept by the caller, from kLinger).
inline bool Lingers(bool off, float pull, float seconds, float& waited) {
    if (off)
        waited = 0.0f;
    else if (pull > kPulled || !(waited < kLinger))
        waited = kLinger;
    else if (seconds > 0.0f)
        waited += seconds;
    return waited < kLinger;
}

// The share off (0 on the trigger, 1 along the frame), eased.
inline float Step(float share, bool off, float seconds) {
    if (!(share >= 0.0f && share <= 1.0f))
        share = 0.0f;
    if (!(seconds > 0.0f))
        return share;
    const float target = off ? 1.0f : 0.0f;
    share += (target - share) * (1.0f - std::exp(-seconds * 2.5f / (off ? kOutSeconds : kBackSeconds)));
    return std::fabs(target - share) < 0.004f ? target : share;
}

// Each joint's further bend (degrees, towards the palm: never above 0) for that share, from the bend the game's hand has there.
inline void Open(const float bends[3], float share, float out[3]) {
    for (int j = 0; j < 3; ++j)
        out[j] = std::isfinite(bends[j]) ? -std::max(0.0f, std::min(bends[j], 110.0f) - kAlong[j]) * std::clamp(share, 0.0f, 1.0f) : 0.0f;
}

}  // namespace triggerfinger
