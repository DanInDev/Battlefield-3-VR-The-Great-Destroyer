#pragma once
// The thumbs, still (weapon.txt "thumbstill"): a hand's thumb down or up by everything the controller feels of it, the stick and the buttons, the pad and the
// rest beside it taken as ONE surface. A thumb that rolls on the stick leaves one of them and touches the next several times a second (the Steam Frame's left
// has its D-pad and View right beside the stick: Dima's thumb flicked, the owner, 2026-12-22), and one that pushes the stick only walks: neither is a move of
// his thumb. Pure, no game or runtime calls: src/fingerfollow.cpp feeds it once a sync, tools/thumbstilltest.cpp runs it.
//   - Down once it has been felt for kDownAfter in all, small gaps and all; up only once it's been off everything for kUpAfter.
//   - While its stick is pushed, and kWalkHold after, it stays as it was before the push, half way down too (Hand::held: hands.cpp's easing waits).
//   - A fist (grip and trigger closed) made on purpose has its thumb all the same: down where it's felt, up where it's off everything (a thumbs up). Only an
//     empty hand's: one on a gun aims or fires so.
//   - A controller that feels no thumb: never down, as ever, and never a thumbs up.

#include <cmath>

namespace thumbstill {

inline constexpr bool kDefault = true;  // weapon.txt "thumbstill" without its line (a repair: 0 puts back each touch as it comes)

inline constexpr float kDownAfter = 0.06f, kUpAfter = 0.25f, kWalkHold = 0.5f;  // seconds
// The stick pushed (the left, the right): where it begins to walk or turn him (inputrules.h kMoveDeadZone, mountgun.h StickAmount). Under that a worn one
// may rest for ever, and the thumb would be held for ever with it.
inline constexpr float kPushed[2] = {0.15f, 0.2f};
inline constexpr float kClosed = 0.5f, kOpen = 0.35f;      // the grip and the trigger closed, both: from the first on, till one is under the second
inline constexpr float kLongest = 0.1f;                    // a frame counts for no more (the headset off for a while)

struct Sense {
    bool feels = false;    // the controller can feel this thumb on something, and the runtime gives it now
    bool touched = false;  // ... and it's on something: its stick, a button, the pad, the rest
    float push = 0.0f;     // its stick, 0 to 1
    float least = kPushed[0];  // ... past this it's pushed
    bool empty = true;     // the hand has nothing in it and is on nothing
    float pull = 0.0f, squeeze = 0.0f;
};

struct Hand {
    float felt = 0.0f;             // seconds it has been felt since it was last off everything for good
    float off = 0.0f;              // seconds it's been off everything (0: on something)
    float still = kWalkHold;       // seconds since its stick was last pushed
    bool feels = false, fist = false;
    bool down = false;             // the thumb as it's drawn
    bool held = false;             // ... kept as it is, wherever it's on its way
};

inline float Number(float v) { return std::isfinite(v) ? v : 0.0f; }

// The controller feels all a thumb can lie on, so off everything is off everything. stick: its stick's touch is read; others: the touches beside it are;
// hasOthers: it has such surfaces (left out or refused, a thumb on one of them would pass for one in the air).
inline bool FeelsAll(bool stick, bool others, bool hasOthers) { return others || (stick && !hasOthers); }

// One reading. Returns the thumb as it's drawn: down on something (or folded onto a fist), or up.
inline bool Step(Hand& h, const Sense& s, float seconds) {
    seconds = seconds > 0.0f ? (seconds < kLongest ? seconds : kLongest) : 0.0f;
    const bool pushed = std::fabs(Number(s.push)) > s.least;
    h.feels = s.feels;
    // (A stick that's pushed has the thumb on it, whatever its touch says: one pushed by its rim loses it.)
    if (s.feels && (s.touched || pushed)) {
        h.off = 0.0f;
        h.felt = h.felt < 10.0f ? h.felt + seconds : h.felt;
    } else {
        h.off = h.off < 10.0f ? h.off + seconds : h.off;
        if (h.off >= kUpAfter)
            h.felt = 0.0f;
    }
    h.still = pushed ? 0.0f : h.still < 10.0f ? h.still + seconds : h.still;
    const float least = h.fist ? kOpen : kClosed;
    h.fist = Number(s.pull) > least && Number(s.squeeze) > least;
    h.held = h.still < kWalkHold && !(h.fist && s.empty);
    if (h.held)
        return h.down;
    if (!h.down)
        h.down = h.off == 0.0f && h.felt >= kDownAfter;
    else if (h.off >= kUpAfter)
        h.down = false;
    return h.down;
}

// A thumbs up: a fist with the thumb off everything for kUpAfter. Never on a controller that can't feel it.
inline bool Up(const Hand& h) { return h.feels && h.fist && h.off >= kUpAfter; }

}  // namespace thumbstill
