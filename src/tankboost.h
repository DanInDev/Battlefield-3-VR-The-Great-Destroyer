#pragma once

// The tank's boost by one click of the left stick (weapon.txt "tankboost", on by default). Pure: no game calls (tools/tankzoomtest.cpp, section b).
//
// The game's boost is its sprint key held: 9.9 m/s without, 13.2 with it, and tapped once a second 10.6 (measured on Fear No Evil's plaza, 2026-12-23): who
// clicks and lets go, as for the run on foot, feels nothing. So one click switches it on, till the stick is let go or clicked again; the button held in all the
// way does what it did. The turbine's whistle is the game's own (its sound for this tank plays it by the engine's boost, docs/research/tank.md) and comes with
// the key kept down. In the hands: a kick as it goes on, a light tap as it's clicked off, and the engine's pull for as long as the tank gains speed by it; at
// its top speed nothing, so a long drive doesn't hum in the hands.

#include <cmath>
#include <cstdio>

#include "weaponwords.h"

namespace tankboost {

constexpr bool kOnByDefault = true;
struct Words {
    bool on = kOnByDefault;  // 0: held only, as before, and nothing in the hands
    float feel = 1.0f;       // the second number, 0 to 2: how strong in the hands
};
inline bool ReadWord(const char* line, Words& w) {
    const char* at = weaponwords::WordAt(line, "tankboost");
    if (!at)
        return false;
    int on = 1;
    float feel = 1.0f;
    const int n = sscanf_s(at + 9, "%d %f", &on, &feel);
    w.on = n < 1 || on != 0;
    w.feel = n < 2 || !std::isfinite(feel) ? 1.0f : feel < 0.0f ? 0.0f : feel > 2.0f ? 2.0f : feel;
    return true;
}

constexpr float kPushed = 0.35f;    // the stick's push that's still a drive (the steering's dead zone is 0.32)
constexpr double kLetGo = 0.25;     // seconds under it: let go (from forward to back it passes the middle in less)
enum class End : int { kNone = 0, kStick, kClick, kSeat };
struct State {
    bool on = false, was = false, off = false;  // the key; the button last frame; clicked off, till it's let up
    double since = 0.0, lowAt = -1.0;
    End ended = End::kNone;  // why, the frame it ends
    bool began = false;      // the frame it begins
};
// click: the stick's button (a press held since before the seat began isn't one: tankseat's Button); push: how far the stick is from its middle; drives: the
// seat's controls work now. True: the key down.
inline bool Step(State& s, bool click, float push, bool drives, double now) {
    s.began = false, s.ended = End::kNone;
    const auto end = [&](End why) {
        if (s.on)
            s.ended = why;
        s.on = false, s.lowAt = -1.0;
    };
    const bool pressed = click && !s.was;
    s.was = click;
    if (!click)
        s.off = false;
    if (!drives) {
        end(End::kSeat);
        return false;
    }
    if (pressed && s.on) {
        end(End::kClick);
        s.off = true;
        return false;
    }
    if (pressed)
        s.on = s.began = true, s.since = now, s.lowAt = -1.0;
    if (s.on && !(push >= kPushed) && !click) {
        if (s.lowAt < 0.0)
            s.lowAt = now;
        if (now - s.lowAt >= kLetGo)
            end(End::kStick);
    } else {
        s.lowAt = -1.0;
    }
    return s.on;
}

// What the hands get now: amplitude 0 none.
struct Pulse {
    float amplitude = 0.0f, seconds = 0.0f, hertz = 0.0f;
};
constexpr double kSample = 0.2, kEvery = 0.2, kAfterShot = 0.6;
constexpr float kPullFrom = 0.4f, kPullFull = 3.0f;  // metres a second gained a second
// The hull's place comes in steps (the game's own 30 a second, read at the pictures' times) and the tank bumps: from one fifth of a second to the next the speed
// is out by up to 8 m/s a second at a steady 13. So the speed is taken over the last 0.8 s, and only one kRise over the highest since the click is a gain: a
// steady drive has no more of those once it's there, however uneven what's read. Slowed down, the highest comes down after it to kForget times the speed.
constexpr int kPlaces = 5;
constexpr double kSpan = 0.55, kFlat = 0.45;  // seconds: the least a speed is taken over; without a gain, and the pull is over
constexpr float kRise = 0.15f, kForget = 1.33f, kFastest = 40.0f;  // (faster is a checkpoint's jump, no drive)
struct Feel {
    float at[kPlaces][3] = {};
    double when[kPlaces] = {};
    int places = 0;
    double next = 0.0, shotAt = -1000.0, bestAt = 0.0;
    float speed = -1.0f, best = -1.0f, gain = 0.0f;
};
// place: the hull's (null: not read); fire: the trigger held (the cannon's own kick is never cut short by these).
inline Pulse FeelStep(Feel& f, const State& s, const float* place, bool fire, double now) {
    if (fire)
        f.shotAt = now;
    const auto afresh = [&] { f.places = 0, f.speed = f.best = -1.0f, f.gain = 0.0f; };
    if (!place || (!s.on && s.ended == End::kNone) || (f.places && now - f.when[f.places - 1] > 1.0))
        afresh();
    if (place && s.on && (!f.places || now - f.when[f.places - 1] >= kSample)) {
        if (f.places == kPlaces) {
            for (int k = 1; k < kPlaces; ++k) {
                f.when[k - 1] = f.when[k];
                for (int i = 0; i < 3; ++i)
                    f.at[k - 1][i] = f.at[k][i];
            }
            --f.places;
        }
        for (int i = 0; i < 3; ++i)
            f.at[f.places][i] = place[i];
        f.when[f.places++] = now;
        const float *a = f.at[0], *b = f.at[f.places - 1], d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        const double span = now - f.when[0];
        const float speed = span >= kSpan ? std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / static_cast<float>(span) : -1.0f;
        if (!(speed < kFastest)) {
            afresh();
        } else if (speed >= 0.0f) {
            f.speed = speed;
            if (f.best < 0.0f || f.best > kForget * speed) {
                f.best = f.best < 0.0f ? speed : kForget * speed, f.bestAt = now, f.gain = 0.0f;
            } else if (speed > f.best + kRise) {
                f.gain = (speed - f.best) / static_cast<float>(now - f.bestAt);
                f.best = speed, f.bestAt = now;
            } else if (now - f.bestAt > kFlat) {
                f.gain = 0.0f;
            }
        }
    }
    if (now - f.shotAt < kAfterShot)
        return {};
    if (s.began) {
        f.next = now + 0.22;
        return {0.65f, 0.16f, 0.0f};
    }
    if (s.ended == End::kClick)
        return {0.3f, 0.03f, 0.0f};
    if (!s.on || now < f.next || !(f.gain > kPullFrom))
        return {};
    f.next = now + kEvery;
    const float pull = f.gain > kPullFull ? 1.0f : (f.gain - kPullFrom) / (kPullFull - kPullFrom);
    return {0.12f + 0.23f * pull, 0.12f, 0.0f};
}

}  // namespace tankboost
