#pragma once

// The scout's look (the owner, 2026-12-05): either hand put up to the eyebrow, flat over the eyes as when looking out over a distance, shows
// the round's objectives (Conquest's flags, Rush's M-COM stations: their markers in the world, objmarks.h). Worked out on its own so tools/browglancetest.cpp
// runs it without the game: no game calls, no logs, header only. Poses as wristglance.h's (the controllers' grip poses and the eyes' midpoint
// in the room, OpenXR's axes, metres).
//
//   - the brow: 7 cm above the eyes and 5 cm ahead of them, in the head's own axes, so it moves with the head;
//   - a grip within 15 cm of it (12 till #109, the owner 2026-12-21: "a little more generous on the scouting move"; a controller held at the brow: its grip pose sits in the fist, a few cm under the back of the hand that
//     shades the eyes), and the hand above the eyes' line (not the gun shouldered: its grip is under the cheek, wristglancetest's aim);
//   - the palm's side turned down or towards the face (cos 0.1 with the head's down or its back, 0.3 till #109): a hand rubbing the brow from the side, the
//     palm facing out, doesn't count;
//   - held 0.25 s before it shows (0.15 s till 2026-12-16: a hand wiping past the brow on the bench brought the markers up); kept while the grip stays within 22 cm (18 till #109) and above the eyes' line; hidden 0.35 s after that fails;
//   - a hand that is busy (holding a magazine or a grenade, both hands on the gun: the caller's) counts as away. Either hand does it;
//   - a hand that isn't tracked counts as away, but one lost while it was at the brow stays for 2 s more: a controller held against the headset is
//     where its cameras don't see it (2026-12-16; the owner's test of 2026-12-06 saw the markers "mostly gone").

#include "wristglance.h"

namespace browglance {

using wristglance::Pose;
using wristglance::V3;

struct Config {
    float brow[3] = {0.0f, 0.07f, -0.05f};  // the brow from the eyes' midpoint, the head's axes (x right, y up, -z ahead)
    float showRadius = 0.15f;               // a grip within this of the brow to show, metres (#109: 0.12 before)
    float stayRadius = 0.22f;               // kept within this (#109: 0.18 before)
    float minAbove = 0.0f;                  // the grip at least this far above the eyes' line (the head's y), metres
    float palm = 0.1f;                      // cos: the palm's side at least this towards the head's down or back (#109: 0.3 before)
    float dwell = 0.25f;                    // seconds held before it shows
    float hideDelay = 0.35f;                // seconds away before it hides
    float lostStay = 2.0f;                  // seconds a hand lost at the brow still counts as there
};

namespace detail {
inline V3 Sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Length(V3 a) { return std::sqrt(Dot(a, a)); }
inline V3 HeadAxis(const Pose& head, V3 axis) {
    return wristglance::Rotate(wristglance::detail::Normalized(head.orientation), axis);
}
}  // namespace detail

// The brow's place in the room.
inline V3 Brow(const Pose& head, const Config& c = {}) { return wristglance::TransformPoint(head, {c.brow[0], c.brow[1], c.brow[2]}); }

// One hand's condition this frame: radius the show or the stay one; palm whether the palm's turn counts (only for showing).
inline bool HandAtBrow(const Pose& head, const Pose& grip, int hand, const Config& c, float radius, bool palm) {
    const V3 brow = Brow(head, c);
    const V3 off = detail::Sub(grip.position, brow);
    if (detail::Length(off) > radius)
        return false;
    // Above the eyes' line, along the head's own up.
    const V3 up = detail::HeadAxis(head, {0.0f, 1.0f, 0.0f});
    if (detail::Dot(detail::Sub(grip.position, head.position), up) < c.minAbove)
        return false;
    if (!palm)
        return true;
    const V3 n = wristglance::PalmNormal(grip, hand);
    const V3 down{-up.x, -up.y, -up.z};
    const V3 back = detail::HeadAxis(head, {0.0f, 0.0f, 1.0f});  // the head's +z: from the face back towards the eyes
    return detail::Dot(n, down) >= c.palm || detail::Dot(n, back) >= c.palm;
}

class Gesture {
public:
    explicit Gesture(const Config& config = {}) : config_(config) {}
    const Config& config() const { return config_; }

    // Whether the objectives are shown after this frame. hands[0] the left grip, [1] the right; tracked and busy per hand.
    bool Update(const Pose& head, const Pose (&grips)[2], const bool (&tracked)[2], const bool (&busy)[2], float seconds) {
        seconds = seconds > 0.0f ? seconds : 0.0f;
        bool show = false, stay = false;
        for (int h = 0; h < 2; ++h) {
            if (busy[h]) {
                there_[h] = false;
                continue;
            }
            if (!tracked[h]) {
                lost_[h] += seconds;
                there_[h] = there_[h] && lost_[h] <= config_.lostStay;
                stay = stay || there_[h];
                continue;
            }
            lost_[h] = 0.0f;
            show = show || HandAtBrow(head, grips[h], h, config_, config_.showRadius, true);
            there_[h] = HandAtBrow(head, grips[h], h, config_, config_.stayRadius, false);
            stay = stay || there_[h];
        }
        if (!visible_) {
            timer_ = show ? timer_ + seconds : 0.0f;
            if (show && timer_ >= config_.dwell) {
                visible_ = true;
                timer_ = 0.0f;
            }
        } else {
            timer_ = stay ? 0.0f : timer_ + seconds;
            if (!stay && timer_ >= config_.hideDelay) {
                visible_ = false;
                timer_ = 0.0f;
            }
        }
        return visible_;
    }
    bool Visible() const { return visible_; }

private:
    Config config_;
    bool visible_ = false;
    float timer_ = 0.0f;
    bool there_[2] = {};   // each hand within the stay radius when last seen
    float lost_[2] = {};   // seconds since it was seen
};

}  // namespace browglance
