#pragma once

// Where the drawn gun is against the game's own, for the client Lua (bfvr-sync's gunlights.lua): the weapon light's beam and the laser's dot
// are the game's light entities at its own gun, 30-50 cm from the one in the VR hand, and the Lua carries them over by this (#78).
//   gun  x y z (the game's gun)  x y z (the same point on the drawn gun)  the turn between them, three rows of three
// The place apart from the turn: a delta in the world alone turns about the world's origin, where four decimals of a turn are centimetres
// 500 m out, and a frame's walking between this and its use would swing the light. Pure: tools/gunwiretest.cpp.

#include <cmath>
#include <cstdio>

namespace gunwire {

// delta: row-major 4x4, a point of the game's gun to the drawn gun's, both in the world. body: the game's gun (3x4 rows, the place last).
// The length written, 0 when it doesn't fit or a number isn't finite.
inline int Format(char* out, size_t size, const float (&delta)[16], const float (&body)[12]) {
    const float from[3] = {body[3], body[7], body[11]};
    float to[3];
    bool sound = true;
    for (int r = 0; r < 3; ++r) {
        to[r] = delta[r * 4] * from[0] + delta[r * 4 + 1] * from[1] + delta[r * 4 + 2] * from[2] + delta[r * 4 + 3];
        sound = sound && std::isfinite(from[r]) && std::isfinite(to[r]) && std::isfinite(delta[r * 4]) && std::isfinite(delta[r * 4 + 1]) &&
                std::isfinite(delta[r * 4 + 2]);
    }
    if (!sound)
        return 0;
    const int n = std::snprintf(out, size, "gun %.4f %.4f %.4f %.4f %.4f %.4f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f", from[0], from[1], from[2],
                                to[0], to[1], to[2], delta[0], delta[1], delta[2], delta[4], delta[5], delta[6], delta[8], delta[9], delta[10]);
    return n > 0 && static_cast<size_t>(n) < size ? n : 0;
}

}  // namespace gunwire
