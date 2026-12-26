#pragma once

// What the mod's controller (pad.cpp) hands the game, so that the game ends up with the number meant. Pure: tools/globalpadtest.cpp.
//
// The game's dead zone (read in its code, 0x00FCB7C0, each stick on its own): the stick's length r, whichever way it points, less the player's own
// GstInput.Deadzone d (his profile; 0.30 on the owner's PC), gives (r - d) / (1 - d) along the same way, each axis cut off at whole.
//
// A vehicle's layout on a controller (the game's data, Input/VeniceTankInputConcepts, VeniceHeliInputConcepts and VeniceJetInputConcepts, the PC's maps):
// the right trigger the throttle (a helicopter's up), the left the brake and reverse (its down), the left stick's sideways the wheel, the rudder or the
// pedals, the right stick roll and pitch. The left stick's up and down is nothing there: a stick pushed forward drove nothing (the bench, 2026-12-26).

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace padmath {

constexpr float kDeadZone = 0.24f;  // with no profile read: what the mod's walking stick always went by (XInput's own)

// The stick to give so the game reads (x, y): anything from 0 to whole on both axes at once.
inline void Stick(float x, float y, float dead, float& outX, float& outY) {
    x = std::isfinite(x) ? std::clamp(x, -1.0f, 1.0f) : 0.0f, y = std::isfinite(y) ? std::clamp(y, -1.0f, 1.0f) : 0.0f;
    const float length = std::sqrt(x * x + y * y);
    const float scale = length > 0.001f ? (dead + (1.0f - dead) * length) / length : 0.0f;
    outX = std::clamp(x * scale, -1.0f, 1.0f), outY = std::clamp(y * scale, -1.0f, 1.0f);
}

struct Vehicle {
    float stickX = 0.0f;
    uint8_t brake = 0, throttle = 0;  // the left and the right trigger
};
// steer: right positive; drive: 1 all of the throttle, -1 all of the brake.
inline Vehicle Drive(float steer, float drive, float dead) {
    Vehicle v;
    float none = 0.0f;
    Stick(steer, 0.0f, dead, v.stickX, none);
    drive = std::isfinite(drive) ? std::clamp(drive, -1.0f, 1.0f) : 0.0f;
    v.throttle = static_cast<uint8_t>(std::lround(std::max(drive, 0.0f) * 255.0f));
    v.brake = static_cast<uint8_t>(std::lround(std::max(-drive, 0.0f) * 255.0f));
    return v;
}

}  // namespace padmath
