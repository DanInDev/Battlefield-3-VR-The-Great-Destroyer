#pragma once
// A hand on a ladder and the stick, both at once (weapon.txt "ladderhands"; ladder.h StepHands and StepClimb).
//
// The hand's pull is a place: he goes to where the hand has him, and stays there while it's still. The stick is a speed. Pushed with a hand on the ladder
// it used to carry him away from that place, up to half a metre owed the other way, and let go it was all paid back: he sank again. So while the stick
// climbs, and for the moment his climb takes to come to rest after it (the game takes a throttle a tick or two late), the hand's place goes along with him
// and only what it has pulled itself is owed. The same way they add up; against each other the stick has it and the hand's pull is let slip.
//
// Pure, header only (tools/laddertest.cpp).

#include <algorithm>
#include <cmath>

namespace laddermix {

constexpr float kTail = 0.20f;  // s after the stick that his own way on is still its
constexpr float kOwed = 0.10f;  // m the hand's pull may be ahead of him meanwhile

struct Mix {
    float stick = 0.0f;    // the stick's own climb, up positive, as last given (ladder.cpp; 0: at rest)
    float since = 1e3f;    // s since it was
    float up = 0.0f;       // where he was a frame ago, a hand on the ladder
    bool known = false;
    float hand = 0.0f;     // the hands' climb given then
    bool on = false;       // the place goes along with him this frame
};

// Both as one climb, -1..1.
inline float Both(float stick, float hands) {
    if (stick == 0.0f)
        return hands;
    return stick * hands > 0.0f ? std::clamp(stick + hands, -1.0f, 1.0f) : stick;
}

// Each frame with a hand on the ladder: the place it has him at (target), before this frame's pull. speed: m/s at a whole throttle.
inline float Carry(Mix& m, float target, float up, float dt, float speed) {
    m.since = m.stick != 0.0f ? 0.0f : m.since + dt;
    m.on = m.known && m.since < kTail;
    if (m.on) {
        float owed = target - m.up;
        const float share = Both(m.stick, m.hand) - m.stick, paid = share * speed * dt;  // (what of his way was the hand's)
        owed = owed > 0.0f ? (std::max)(owed - (std::max)(paid, 0.0f), 0.0f) : (std::min)(owed - (std::min)(paid, 0.0f), 0.0f);
        if (m.stick * owed < 0.0f)
            owed = 0.0f;
        target = up + owed;
    }
    m.up = up;
    m.known = true;
    return target;
}

}  // namespace laddermix
