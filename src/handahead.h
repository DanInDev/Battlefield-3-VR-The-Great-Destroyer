#pragma once
// Where the room is in the world by the picture that's being made. The solid world knows it as the last picture showed it (solid.h's StepRoom, by the camera the
// game drew that with): with him walking that's a picture's way behind, 2 cm at a walk and 7 at a sprint, and a hand laid exactly on a wall there was drawn so
// far off it or in it. So it's carried on by one picture, by his own way over the last pictures. palmflatrun.cpp, with weapon.txt "handslide 1". Pure.
// Tested by tools/handslidetest.cpp (group R).

#include <cmath>
#include <cstring>

#include "solid.h"

namespace handahead {

inline constexpr float kStops = 0.033f;   // his way over so long says he has stopped (seconds): the camera's 30 ticks a second have one of theirs in it
inline constexpr float kMost = 0.12f;     // never further on than this (metres): put somewhere else, a door blown in
inline constexpr float kTurnMost = 0.12f; // ... nor turned by more (radians)

// toWorld (the HEAD's space -> the world less r.origin: solid.h's World::toWorld), carried on by dt. False: he's still, or it isn't known; out is toWorld as it is.
inline bool Ahead(const solid::Room& r, const float* headPose, const float* toWorld, float dt, float* out) {
    std::memcpy(out, toWorld, 12 * sizeof(float));
    if (!r.have || !r.moving || r.jumped || !headPose || !(dt > 0.0f) || dt > 0.1f)
        return false;
    // (The newest is this picture's own.)
    const auto before = [&](float seconds) -> const solid::Room::Sample* {
        const solid::Room::Sample* s = nullptr;
        for (int k = 2; k <= r.count; ++k) {
            s = &r.samples[(r.next - k + 2 * solid::Room::kSamples) % solid::Room::kSamples];
            if (r.time - s->at >= static_cast<double>(seconds) - 1e-4)
                break;
        }
        return s;
    };
    const float head[3] = {headPose[3], headPose[7], headPose[11]};
    const auto speed = [&](const solid::Room::Sample& s, float* v) {
        float now[3], was[3];
        solid::Place(r.toWorld, head, now), solid::Place(s.m, head, was);
        const float seconds = std::fmax(static_cast<float>(r.time - s.at), 0.001f);
        for (int i = 0; i < 3; ++i)
            v[i] = ((now[i] - was[i]) + static_cast<float>(r.origin[i] - s.origin[i])) / seconds;
        return seconds;
    };
    const solid::Room::Sample *then = before(solid::kMoveWindow), *late = before(kStops);
    if (!then || !late)
        return false;
    float v[3], last[3];
    const float seconds = speed(*then, v);
    if (seconds < 0.005f)
        return false;
    speed(*late, last);
    const float over = solid::Length(v), now = solid::Length(last), share = over > 1e-4f && now < 0.6f * over ? now / over : 1.0f;
    float yaw = solid::Wrap(solid::YawOf(r.toWorld) - solid::YawOf(then->m)) / seconds * dt;
    yaw = solid::Within(yaw, -kTurnMost, kTurnMost) * share;
    for (float& c : v)
        c *= share * dt;
    {
        // (His way turns with him, the stick's and the head's own round the room's middle alike: that was its way half that time ago.)
        const float a = solid::Within(0.5f * yaw * (seconds / dt + 1.0f), -0.3f, 0.3f), c = std::cos(a), s = std::sin(a), x = v[0], z = v[2];
        v[0] = c * x + s * z, v[2] = c * z - s * x;
    }
    solid::Clamped(v, kMost);
    // (About his head, which is where that space's own middle is, and which goes on by v.)
    const float c = std::cos(yaw), s = std::sin(yaw);
    for (int j = 0; j < 3; ++j) {
        const float x = toWorld[j], z = toWorld[8 + j];
        out[j] = c * x + s * z;
        out[8 + j] = c * z - s * x;
    }
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = toWorld[i * 4 + 3] + v[i];
    if (!solid::Fine(out, 12)) {
        std::memcpy(out, toWorld, 12 * sizeof(float));
        return false;
    }
    return true;
}

// The way into the world isn't known for a picture now and then (a picture paired with the wrong head, solid.h's StepRoom): the last good one stands in for it for
// a moment, else everything the hand knew was forgotten, and one held in a wall was drawn in it from then on.
inline constexpr unsigned long long kStandsIn = 200;  // ms
struct Last {
    float room[12] = {};
    int origin[3] = {};
    unsigned long long at = 0;
};
// The head's space -> the world less origin, and the room's: true where they're known, or were a moment ago.
inline bool Known(Last& l, const solid::Room& r, const float* headPose, unsigned long long now, float* toWorld, float* room, int* origin) {
    if (r.jumped)
        l.at = 0;  // (put somewhere else)
    if (r.have) {
        std::memcpy(l.room, r.toWorld, sizeof(l.room)), std::memcpy(l.origin, r.origin, sizeof(l.origin));
        l.at = now;
    } else if (!l.at || now > l.at + kStandsIn) {
        return false;
    }
    if (!headPose || !solid::Fine(headPose, 12))
        return false;
    std::memcpy(room, l.room, sizeof(l.room)), std::memcpy(origin, l.origin, sizeof(l.origin));
    solid::Then(l.room, headPose, toWorld);
    return solid::Fine(toWorld, 12);
}

}  // namespace handahead
