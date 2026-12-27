#pragma once
// When the player is told that a machine gun's feed cover comes first (weapon.txt "lidsign", on by default). With the cover shut the box can't be taken off, and
// nothing said so: over the PKP on 2026-12-22 the hand closed on its seated box some 25 times in 42 s, each one left for the front grip, before the cover was
// found. So the tip "[GRIP] LIFT THE LID" (tutorial.h's row kLiftLid, taught.h's "lift_lid") comes up by the cover, once in a player's life, as with the cover down
//   - a hand closes on the seated box to take it off (handmag's Result::lidFirst): at once with the gun run dry, else the second time within kTwice (one squeeze
//     alone may be a hand that holds the gun there);
//   - or a hand brings a box near.
// It is gone as the cover is up; one who lifts it by himself never sees it. It is asked for kAfter more, since the hand has to let go of the box to lift the cover;
// a moment without the gun's tracking (kLost) changes nothing.
// Pure: tools/lidsigntest.cpp runs it.

#include <cmath>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace lidsign {

constexpr bool kOnByDefault = true;
constexpr float kNear = 0.35f;     // m: the box from where it goes in
constexpr float kOver = 0.11f;     // m: the sign over the cover's back end, where a hand takes it, on the gun's own up
constexpr double kAfter = 8.0;     // s
constexpr double kTwice = 4.0;     // s: two squeezes at the seated box no further apart
constexpr double kLost = 1.0;      // s: such a gun not seen for longer is out of the hands

struct Seen {
    bool belt = false;       // a gun with a feed cover is in the hands, tracked, this frame
    bool up = false;         // its cover is up, or more than half way
    bool boxNear = false;    // a box in a hand near where it goes in
    bool boxTried = false;   // a hand has just closed on the seated box, and only the shut cover kept it in
    bool dry = false;        // the gun has run dry
    float at[3] = {};        // where the sign stands, off the head in the head's own axes
};

// top: the box's top at its seat, on the gun's frame; magPose, gunPose: the frame's, into the view's space (rows of 4, a turn and a place).
inline float Apart(const float* gunPose, const float* magPose, const float* top) {
    float sum = 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float d = (magPose[i * 4] - gunPose[i * 4]) * top[0] + (magPose[i * 4 + 1] - gunPose[i * 4 + 1]) * top[1] + (magPose[i * 4 + 2] - gunPose[i * 4 + 2]) * top[2] +
                        magPose[i * 4 + 3] - gunPose[i * 4 + 3];
        sum += d * d;
    }
    return std::sqrt(sum);
}
inline void PlaceOf(const float* gunPose, const float* grab, float* at) {
    for (int i = 0; i < 3; ++i)
        at[i] = gunPose[i * 4 + 1] * (grab[1] + kOver) + gunPose[i * 4 + 2] * grab[2] + gunPose[i * 4 + 3];
}

class Ask {
public:
    bool Step(double now, const Seen& s) {
        if (s.belt)
            seenAt_ = now;
        if (s.up || now - seenAt_ > kLost)
            nearAt_ = triedAt_ = -1e9;
        else if (s.boxNear || (s.boxTried && (s.dry || now - triedAt_ < kTwice)))
            nearAt_ = now;
        if (s.boxTried)
            triedAt_ = now;
        return now - nearAt_ < kAfter;
    }

private:
    double nearAt_ = -1e9, triedAt_ = -1e9, seenAt_ = -1e9;
};

// weapon.txt "lidsign 0/1". A line that isn't it: false.
inline bool Line(const char* line, bool& on) {
    const char* const at = weaponwords::WordAt(line, "lidsign");
    if (!at)
        return false;
    int v = 1;
    on = std::sscanf(at + std::strlen("lidsign"), "%d", &v) != 1 || v != 0;
    return true;
}

}  // namespace lidsign
