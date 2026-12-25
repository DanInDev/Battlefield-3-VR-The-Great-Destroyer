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
// Each joint's bend with the finger off (knuckle, middle, last; degrees from the glove's own resting hand): nearly straight, the knuckle a little back,
// so it's beside the frame and not in it. Measured 2026-12-25 on the game's own hand on 21 guns against their meshes: straight only, the finger was 6 to
// 12 mm in the receiver of six (ACR, M27, M417, AUG, PDW-R, SCAR-L); this far back it's in none deeper than the game's own grip has it.
constexpr float kAlong[3] = {-15.0f, 4.0f, 2.0f};

// What the other hand has of the gun's, any of it a reload (a grenade in it isn't). A hand on a handle carries nothing, so the gloves' own "busy" leaves it out.
struct Work {
    bool magazine = false;  // a magazine, box or belt
    bool round = false;     // a shell, a speedloader or a launcher's round
    bool handle = false;    // the charging handle, the bolt or a pistol's slide
};
inline bool Reloads(const Work& w) {
    return w.magazine || w.round || w.handle;
}

// Whether the finger belongs off the trigger: a reload by hand under way on a gun that's in the hand (cannotFeed: no magazine in it, or a belt
// gun's lid up or belt not laid).
inline bool Off(bool together, bool gunHeld, const Work& other, bool cannotFeed, float pull) {
    return together && gunHeld && (Reloads(other) || cannotFeed) && !(pull > kPulled);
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

// Each joint's further bend (degrees, towards the palm: never above 0) for that share, from the bend the game's hand has there. The knuckle first, then
// the rest: out of the guard and then along the frame (the same measure: the other ways round it went up to 15 mm through the receiver on its way).
inline void Open(const float bends[3], float share, float out[3]) {
    const float s = std::clamp(share, 0.0f, 1.0f);
    const float by[3] = {std::min(1.0f, 2.0f * s), std::max(0.0f, 2.0f * s - 1.0f), std::max(0.0f, 2.0f * s - 1.0f)};
    for (int j = 0; j < 3; ++j)
        out[j] = std::isfinite(bends[j]) ? -std::max(0.0f, std::min(bends[j], 110.0f) - kAlong[j]) * by[j] : 0.0f;
}

}  // namespace triggerfinger
