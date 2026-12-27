#pragma once
// Where a card stands (cardshow.h): low in front, clear of the sight and the cross, at arm's length and a half, the same place for both eyes.
//   On foot it goes with him and is drawn softly after his look, upright by the world: still while he looks about a little.
//   In the tank's cabin (cabinrun.h) it stands before the screen there, not behind it: nearer, and as large to the eye.
//   In a seat it stands in front of the seat, where he looked as it came up, and turns with the seat (a tank's turret, a jet in its roll). Only when he has
//   looked away from it for a while does it come round in front of him again; and when he looks down onto it (at men beside the road, over a gun's sight) it
//   makes way, down to under his look, and comes back up once he looks up again.
// Pure: tools/cardshowtest.cpp runs it.

#include <algorithm>
#include <cmath>
#include <cstring>

#include "gripicon.h"

namespace cardplace {

using gripicon::Camera;
using gripicon::kDegree;

constexpr float kAway = 1.30f;          // m
constexpr float kAwayCabin = 0.44f;     // ... in the tank's cabin: its screens are half a metre from his eyes, and what is drawn over them but stands behind them can't be looked at
constexpr float kDegrees = 14.0f;       // the words' width at its most, as seen (cardart.h kWordsWide)
constexpr float kUnder = 15.5f;         // degrees: the ring's middle under the middle of the look
constexpr float kAsideDriving = -16.0f; // ... and in the tank's driver's seat so far to its left: under the look lies the tank's own line there (CANNON AP RDY, 20 under; it and the little tank beside it reach
                                        // from 7 degrees left to 13 right), and a card over it hid it for the whole lesson (2026-12-23)
constexpr float kHighest = 30.0f;       // ... never further over the level. (Under it there is no end: looking at his own feet it is past them, still clear of the look.)
constexpr float kStill = 5.0f;          // on foot: it stays while its place is this near to where it is
constexpr float kSettled = 0.6f;
constexpr float kLost = 27.0f;          // in a seat: this far from where it would come up, he doesn't see it ...
constexpr double kLostFor = 1.2;        // ... s
constexpr float kClear = 9.0f;          // in a seat: the look this near to its middle (its glow begins 5.6 above that) ...
constexpr float kClearOver = 13.0f;     // ... or, with the card over the look, this near (its words end 10 under its middle) ...
constexpr double kClearFor = 0.3;       // ... for so long, it makes way; then ...
constexpr float kBack = 10.0f;          // ... this far from where it would come up is enough for it to come back
constexpr float kLean = 0.25f;          // m: in a seat it lets him lean so far beside it, then it goes along
constexpr float kWordsUnits = 416.0f;   // cardart.h kWordsWide
constexpr float kSoft = 4.5f;           // it comes after his look by this share a second

struct Frame {               // the world itself on foot, a seat in a vehicle: right, up, back in the world
    float rows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
};
// The room he sits in, in the world: the picture's camera with his own head's turn (its pose in the room, x y z w) taken back out. What is still in it turns with
// the vehicle.
inline void SeatOf(const float* cameraRows, const float* q, float (&rows)[9]) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float axis[3][3] = {{1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)},   // his right in the room
                              {2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)},   // up
                              {2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)}};  // back
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i)
            rows[3 * j + i] = axis[0][j] * cameraRows[i] + axis[1][j] * cameraRows[3 + i] + axis[2][j] * cameraRows[6 + i];
}
inline float Turned(float a) { return std::remainder(a, 360.0f); }

struct Stand {
    bool have = false, seat = false;
    float yaw = 0.0f, pitch = 0.0f;  // degrees: right of the frame's front, over its level
    // seatRows: the seat's own axes (SeatOf), null on foot. moved: where his head is in them, m (null: it isn't known). fresh: a card that comes up with none
    // before it. aside: degrees to the right of the look it stands (kAsideDriving). away: m from his eyes; one that is up glides there. Gives where it stands
    // and how it lies in the world.
    bool Step(const Camera& c, const float* seatRows, const float* moved, double dt, bool fresh, gripicon::Placed& p, float aside = 0.0f, float away = kAway) {
        Frame f;
        if (seatRows)
            std::memcpy(f.rows, seatRows, sizeof(f.rows));
        const float back[3] = {c.rows[6], c.rows[7], c.rows[8]};
        const float x = -gripicon::Dot(back, f.rows), y = -gripicon::Dot(back, f.rows + 3), z = gripicon::Dot(back, f.rows + 6);
        if (!std::isfinite(x + y + z))
            return false;
        const bool level = std::fabs(y) < 0.97f;  // (straight up or down his look has no side)
        const float lookYaw = !level && have ? yaw : std::atan2(x, z) / kDegree, lookPitch = std::asin(std::clamp(y, -1.0f, 1.0f)) / kDegree;
        const float wantYaw = !level && have ? lookYaw : Turned(lookYaw + aside), wantPitch = (std::min)(lookPitch - kUnder, kHighest);
        if (seat != (seatRows != nullptr))
            fresh = true, seat = seatRows != nullptr;
        away_ = !have || fresh ? away : away_ + (away - away_) * (1.0f - std::exp(-static_cast<float>(dt) * kSoft));
        if (!have || fresh) {
            yaw = wantYaw, pitch = wantPitch;
            have = true, going_ = low_ = false, lost_ = near_ = 0.0;
            for (int i = 0; i < 3; ++i)
                from_[i] = moved ? moved[i] : 0.0f;
        } else {
            const float dy = Turned(wantYaw - yaw), dp = wantPitch - pitch, off = std::sqrt(dy * dy + dp * dp);
            if (seat) {
                const float a = yaw * kDegree, b = pitch * kDegree;
                const float toIt = std::acos(std::clamp((x * std::sin(a) + z * std::cos(a)) * std::cos(b) + y * std::sin(b), -1.0f, 1.0f)) / kDegree;
                near_ = toIt < (pitch > lookPitch ? kClearOver : kClear) ? near_ + dt : 0.0;
                lost_ = off > (low_ ? kBack : kLost) ? lost_ + dt : 0.0;
                if (going_)
                    going_ = off > kSettled;
                else if (near_ > kClearFor)
                    going_ = low_ = true;
                else if (lost_ > kLostFor)
                    going_ = true, low_ = false;
            } else {
                going_ = going_ ? off > kSettled : off > kStill;
            }
            if (going_) {
                const float k = 1.0f - std::exp(-static_cast<float>(dt) * kSoft);
                yaw = Turned(yaw + dy * k), pitch += dp * k;
            }
        }
        const float a = yaw * kDegree, b = pitch * kDegree;
        const float to[3] = {std::sin(a) * std::cos(b), std::sin(b), -std::cos(a) * std::cos(b)};
        const float right[3] = {std::cos(a), 0.0f, std::sin(a)};
        const float up[3] = {-std::sin(a) * std::sin(b), std::cos(b), std::cos(a) * std::sin(b)};
        for (int i = 0; i < 3; ++i) {
            const auto world = [&](const float* v) { return f.rows[i] * v[0] + f.rows[3 + i] * v[1] + f.rows[6 + i] * v[2]; };
            p.at[i] = c.eye[i] + away_ * world(to);
            p.right[i] = world(right), p.up[i] = world(up);
        }
        if (seat && moved) {  // (he leans: the card stays where it is)
            float by[3] = {}, l = 0.0f;
            for (int i = 0; i < 3; ++i)
                by[i] = moved[i] - from_[i];
            l = std::sqrt(gripicon::Dot(by, by));
            const float k = l > kLean ? kLean / l : 1.0f;
            for (int i = 0; i < 3; ++i)
                p.at[i] -= k * (f.rows[i] * by[0] + f.rows[3 + i] * by[1] + f.rows[6 + i] * by[2]);
        }
        p.distance = away_;
        p.unit = 2.0f * away_ * std::tan(0.5f * kDegrees * kDegree) / kWordsUnits;
        p.ok = std::isfinite(p.at[0]) && std::isfinite(p.at[1]) && std::isfinite(p.at[2]);
        return p.ok;
    }
    void Forget() { *this = Stand{}; }

private:
    float from_[3] = {}, away_ = kAway;
    bool going_ = false, low_ = false;  // low_: it made way for a look down
    double lost_ = 0.0, near_ = 0.0;
};

}  // namespace cardplace
