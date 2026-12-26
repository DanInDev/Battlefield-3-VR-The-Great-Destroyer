#pragma once
// The fingers that follow the player's own (weapon.txt "fingerfollow", "triggerfinger"): what a hand's controller senses, once a frame, made into how far
// each finger is off its control (0 resting on it, as the mod always drew it: 1 all the way off), and the thumb on or off. Pure, no game or runtime calls:
// src/fingerfollow.cpp feeds it, tools/fingerrulestest.cpp runs it.
//   - What was drawn before is what a finger resting on its control shows; a finger opens further only when the controller says it's off it.
//   - A control that doesn't sense (or a runtime that didn't take its binding): unknown, as before.
//   - Off only after two frames of it, never while the trigger or grip is pulled past kPulled; pulled: back on at once (the fire is never behind the finger's
//     picture by more than a few frames).
//   - Always eased, in straight lines a frame rate doesn't change: no snap.

#include <cmath>

#include "handpose.h"

namespace fingerrules {

// One hand's controls this frame. have...: the control senses a touch and the runtime gives it now.
struct Sense {
    bool haveTrigger = false, onTrigger = false;
    bool haveGrip = false, onGrip = false;
    bool haveThumb = false, thumbDown = false;  // the thumb on any of its surfaces (a button, the pad, the rest) but the stick, which is read as before
    float pull = 0.0f, squeeze = 0.0f;
    bool pullIsTouch = false;                   // no touch on the grip, but its squeeze is the fingers' own closeness (the Index's: 0 only with them off it)
    bool haveCurl = false;                      // the runtime's finger joints (0 straight, 1 closed; thumb, index ... little)
    float curl[5] = {};
};

struct Hand {
    int offFrames[2] = {};     // [0 the trigger, 1 the grip] frames in a row off it
    float index = 0.0f;        // the index off the trigger, 0-1
    float finger[3] = {};      // the middle, ring and little off the grip
    float thumb = 0.0f;        // the thumb down on something
    float curled[4] = {};      // the runtime's joints' own closing past relaxed (0 without them)
};

constexpr float kPulled = 0.05f, kGripFelt = 0.02f;
constexpr float kOffSeconds = 0.13f, kOnSeconds = 0.08f, kPulledSeconds = 0.045f;
constexpr int kOffFrames = 2;
// The runtime's joints: straight at or under kStraight, relaxed at kRelaxed, closed at 1; the index off the trigger under kIndexOff, on over kIndexOn.
constexpr float kStraight = 0.06f, kRelaxed = 0.22f, kIndexOff = 0.12f, kIndexOn = 0.2f;

// weapon.txt "fingersense N": 0 (as no line) nothing pretended, as every test word's 0 (-1); else 1 off the trigger, 2 off the grip, 4 the thumb down, added
// up, 8 all resting, 16 a thumbs up with either hand (fingerfollow::ThumbUp alone).
inline int Pretended(int n) { return n <= 0 ? -1 : n & 31; }

inline float Clamp(float v) { return !(v > 0.0f) ? 0.0f : v > 1.0f ? 1.0f : v; }

inline void Toward(float& v, float target, float seconds, float up, float down) {
    const float step = target > v ? seconds / up : seconds / down;
    v = std::fabs(target - v) <= step ? target : v + (target > v ? step : -step);
}

// on: the word's on (off: everything back to resting, as eased as ever). seconds: the frame's.
inline void Step(Hand& h, const Sense& s, bool on, float seconds) {
    if (!(seconds > 0.0f))
        seconds = 0.0f;
    if (seconds > 0.05f)
        seconds = 0.05f;
    const bool pulled = s.pull > kPulled, squeezed = s.squeeze > kPulled;
    bool offTrigger = false, offGrip = false;
    if (s.haveTrigger)
        offTrigger = !s.onTrigger;
    else if (s.haveCurl)
        offTrigger = s.curl[1] < (h.index > 0.0f ? kIndexOn : kIndexOff);
    if (s.haveGrip)
        offGrip = !s.onGrip;
    else if (s.pullIsTouch && !s.haveCurl)
        offGrip = !(s.squeeze > kGripFelt);
    h.offFrames[0] = on && offTrigger && !pulled ? (h.offFrames[0] < 1000 ? h.offFrames[0] + 1 : 1000) : 0;
    h.offFrames[1] = on && offGrip && !squeezed ? (h.offFrames[1] < 1000 ? h.offFrames[1] + 1 : 1000) : 0;
    Toward(h.index, h.offFrames[0] >= kOffFrames ? 1.0f : 0.0f, seconds, kOffSeconds, pulled ? kPulledSeconds : kOnSeconds);
    for (int i = 0; i < 3; ++i) {
        // (With joints and no touch on the grip, finger by finger: as straight as the player's own.)
        float open = h.offFrames[1] >= kOffFrames ? 1.0f : 0.0f;
        if (on && !s.haveGrip && s.haveCurl && !squeezed)
            open = Clamp((kRelaxed - s.curl[2 + i]) / (kRelaxed - kStraight));
        Toward(h.finger[i], open, seconds, kOffSeconds, squeezed ? kPulledSeconds : kOnSeconds);
    }
    for (int i = 0; i < 4; ++i)
        Toward(h.curled[i], on && s.haveCurl ? Clamp((s.curl[1 + i] - kRelaxed) / (0.85f - kRelaxed)) : 0.0f, seconds, kOnSeconds, kOnSeconds);
    Toward(h.thumb, on && s.haveThumb && s.thumbDown ? 1.0f : 0.0f, seconds, kOnSeconds, kOffSeconds);
}

// The free hand's fingers (its own pose: curls by the trigger and the grip, the thumb by the stick, as before) with what the controller senses of them.
// by (0-1): how much of it (less in a hand that hooks or holds something its own way).
inline void Free(const Hand& h, float squeeze, float by, handpose::Fingers& f) {
    by = Clamp(by);
    const float open[4] = {h.index, h.finger[0], h.finger[1], h.finger[2]};
    for (int i = 0; i < 4; ++i) {
        if (const float own = h.curled[i] * by; own > f.curl[i])
            f.curl[i] = own;
        f.open[i] = open[i] * by;  // (never straight and curled at once: handpose::Pose lets go of it as the finger curls)
    }
    if (const float thumb = h.thumb * by * (0.6f + 0.4f * Clamp(squeeze)); thumb > f.thumb)
        f.thumb = thumb;
}

// A hand's joints made into how far each finger is closed: the turn between its first bone (knuckle to middle joint) and its last (last joint to tip), and
// between its palm bone and its first, over what a fist turns. p: the runtime's 26 joints' places (XR_EXT_hand_tracking's order).
inline void Curls(const float p[26][3], float out[5]) {
    constexpr int kFirst[5] = {2, 6, 11, 16, 21};   // the thumb's metacarpal; each finger's metacarpal
    for (int f = 0; f < 5; ++f) {
        const int n = f == 0 ? 4 : 5;                // joints down to the tip
        float sum = 0.0f, before[3] = {};
        for (int j = 0; j + 1 < n; ++j) {
            float d[3], length = 0.0f;
            for (int i = 0; i < 3; ++i)
                d[i] = p[kFirst[f] + j + 1][i] - p[kFirst[f] + j][i], length += d[i] * d[i];
            length = std::sqrt(length);
            if (!(length > 1e-5f)) {
                sum = 0.0f;
                break;
            }
            for (float& v : d)
                v /= length;
            if (j > 0) {
                const float c = d[0] * before[0] + d[1] * before[1] + d[2] * before[2];
                sum += std::acos(c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c) * 57.29578f;
            }
            for (int i = 0; i < 3; ++i)
                before[i] = d[i];
        }
        out[f] = Clamp(sum / (f == 0 ? 90.0f : 230.0f));
    }
}

}  // namespace fingerrules
