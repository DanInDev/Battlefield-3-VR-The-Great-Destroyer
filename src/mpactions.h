#pragma once

// Multiplayer's own actions from the controllers in together mode (issue #41), header only so tools/mpactionstest.cpp checks them without the game:
//   - the scoreboard (Tab, ConceptScoreboard) held while the weapon-pick input is held (Touch's left menu button, Index's left trackpad press, a
//     WMR's D-pad up). In together mode that input pressed key 4, which is multiplayer's second gadget (C4 for the Support), not the campaign's
//     launcher: it does nothing useful there, and a VR shooter's scoreboard sits on the menu button.
//   - spotting (Q, ConceptCommMenu1): the free left hand pointed ahead of the face, its trigger pulled. A tap of Q is BF3's spot of whoever the
//     view's middle is on. The pull isn't the zoom then (input.cpp holds the right mouse button off for it).
//   - the quick knife (F, ConceptMeleeAttack): a fast thrust of the gun hand forward, along where the head faces. Ported from BF4-VR's
//     src/weapon/melee_gesture.cpp (melee_gesture::update, its issue #15) on plain floats: the same speeds, smoothing, cooldown and re-arm.
// The concept names are BF3's own (re/dumps/typeinfo-511c9356.json, the InputConceptIdentifiers enum); the keys the game's defaults (keybind.h).

#include <algorithm>
#include <cmath>

namespace mpactions {

// --- The quick knife: a thrust of the gun hand (BF4-VR melee_gesture) ---

struct ThrustConfig {
    float forwardSpeed = 2.5f;  // m/s of hand speed along the head's level forward that strikes
    float smoothing = 0.03f;    // seconds: a low-pass on the hand's velocity against tracking noise
    float cooldown = 0.8f;      // seconds between strikes (the knife's swing is about that long)
    float rearmSpeed = 0.8f;    // the hand slows below this before the next strike
};

struct Thrust {
    bool hasLast = false;
    float last[3] = {};
    float velocity[3] = {};
    float forward = 0.0f;  // the last frame's speed along the head's level forward (the log's)
    float cooldown = 0.0f;
    bool armed = true;
};

// headQ: the head's orientation (x, y, z, w; OpenXR's -z ahead); hand: the gun hand's grip position (the same space, metres). busy: the hand
// carries something (a magazine, a round) or the mod's hands are off. seconds: since the last call. True on the frame that strikes.
inline bool StepThrust(Thrust& t, const ThrustConfig& c, const float headQ[4], const float hand[3], bool tracked, bool busy, float seconds) {
    seconds = std::max(seconds, 0.0f);
    t.cooldown = std::max(t.cooldown - seconds, 0.0f);
    if (!tracked) {
        t.hasLast = false;
        t.forward = 0.0f;
        t.velocity[0] = t.velocity[1] = t.velocity[2] = 0.0f;
        return false;
    }
    if (t.hasLast && seconds > 0.0f) {
        const float blend = c.smoothing > 0.0f ? std::min(seconds / c.smoothing, 1.0f) : 1.0f;
        for (int a = 0; a < 3; ++a)
            t.velocity[a] += ((hand[a] - t.last[a]) / seconds - t.velocity[a]) * blend;
    }
    for (int a = 0; a < 3; ++a)
        t.last[a] = hand[a];
    t.hasLast = true;
    // The head's forward (-z) flattened: a strike goes where you face, whatever the head's pitch.
    float fx = -2.0f * (headQ[0] * headQ[2] + headQ[1] * headQ[3]);
    float fz = -(1.0f - 2.0f * (headQ[0] * headQ[0] + headQ[1] * headQ[1]));
    const float length = std::sqrt(fx * fx + fz * fz);
    if (length < 1e-4f)
        return false;
    fx /= length;
    fz /= length;
    t.forward = t.velocity[0] * fx + t.velocity[2] * fz;
    const float speed = std::sqrt(t.velocity[0] * t.velocity[0] + t.velocity[1] * t.velocity[1] + t.velocity[2] * t.velocity[2]);
    if (speed < c.rearmSpeed)
        t.armed = true;
    if (busy || !t.armed || t.cooldown > 0.0f || t.forward < c.forwardSpeed)
        return false;
    t.armed = false;
    t.cooldown = c.cooldown;
    return true;
}

// --- Spotting: the free left hand pointed ahead, its trigger pulled ---

inline constexpr float kPointAhead = 0.40f;    // the hand at least this far ahead of the eyes along the head's level forward (an arm held out)
inline constexpr float kPointLowest = 0.35f;   // and no more than this below them (raised towards what you look at, not hanging at the side)
inline constexpr float kPointSide = 0.30f;     // and no more than this to either side of the head's line
inline constexpr float kPullOn = 0.6f, kPullOff = 0.4f;  // the trigger's press, as the grips' (drawrules::GripHeld)

// Where the hand is from the eyes, in the head's level frame: ahead (along the flattened forward), up (world up) and side.
struct HandFromHead {
    float ahead = 0.0f, up = 0.0f, side = 0.0f;
};

inline HandFromHead Measure(const float headQ[4], const float head[3], const float hand[3]) {
    HandFromHead r;
    float fx = -2.0f * (headQ[0] * headQ[2] + headQ[1] * headQ[3]);
    float fz = -(1.0f - 2.0f * (headQ[0] * headQ[0] + headQ[1] * headQ[1]));
    const float length = std::sqrt(fx * fx + fz * fz);
    if (length < 1e-4f)
        return r;
    fx /= length;
    fz /= length;
    const float dx = hand[0] - head[0], dy = hand[1] - head[1], dz = hand[2] - head[2];
    r.ahead = dx * fx + dz * fz;
    r.side = dx * -fz + dz * fx;  // (right of the line positive: forward (fx, fz) turned a quarter clockwise seen from above is (-fz, fx))
    r.up = dy;
    return r;
}

inline bool Pointing(const HandFromHead& h) {
    return h.ahead >= kPointAhead && h.up >= -kPointLowest && std::fabs(h.side) <= kPointSide;
}

struct Spot {
    bool pulled = false;  // the trigger past its press (hysteresis)
    bool asSpot = false;  // this pull began pointing: it's the spot's, never the zoom's, till let go
};

struct SpotOut {
    bool tap = false;      // Q tapped this frame
    bool holdZoom = false; // the left trigger isn't the zoom this frame (a spot's pull)
};

// empty: the left hand holds nothing (hands::HandEmpty: not the handguard, no magazine); together: together mode. A spot is judged once, as the
// trigger goes down: a pull begun elsewhere doesn't become one by moving the hand.
inline SpotOut StepSpot(Spot& s, bool together, bool tracked, bool empty, const HandFromHead& h, float trigger) {
    SpotOut o;
    const bool was = s.pulled;
    s.pulled = was ? trigger > kPullOff : trigger >= kPullOn;
    if (!s.pulled) {
        s.asSpot = false;
        return o;
    }
    if (!was) {
        s.asSpot = together && tracked && empty && Pointing(h);
        o.tap = s.asSpot;
    }
    o.holdZoom = s.asSpot;
    return o;
}

// --- The scoreboard: the weapon-pick input held, in together mode ---

// Whether the pick input is the scoreboard's: together mode only; elsewhere it's the campaign's pick as before.
inline bool PickIsScoreboard(bool together) { return together; }

// --- No weapon picked by a button where the holsters switch (#95) ---

// The owner, 2026-12-14: in together mode weapons are switched only through the holsters (a squeeze at the item's place on the body), never by a
// controller button. So with [together] holsters on, the rifle's pick and Y held pick nothing; with them off (a player who turned them off), or in
// the campaign, the buttons pick as before.
inline bool PickByButton(bool together, bool holsters) { return !(together && holsters); }

}  // namespace mpactions
