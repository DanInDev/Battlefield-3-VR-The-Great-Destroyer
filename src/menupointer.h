#pragma once

// The menu pointer (issue #1): the right controller's aim ray onto the flat screen of theater mode, as a spot on the game's
// window. The flat screen is xr_runtime.cpp's quad: in the room space (LOCAL, recentered), centred at (0, 0, -distance),
// facing +z, `width` wide and `height` high. The spot: u from the left, v from the top, 0..1 across the picture.
// Pure: tools/menupointertest.cpp checks it.

#include <cmath>

namespace menupointer {

struct V {
    float x = 0, y = 0, z = 0;
};
struct Qn {
    float x = 0, y = 0, z = 0, w = 1;
};

struct Spot {
    bool on = false;  // the ray meets the screen, in front of the controller, inside its edges
    float u = 0, v = 0;
};

inline V Rotate(const Qn& q, const V& v) {
    const float tx = 2 * (q.y * v.z - q.z * v.y), ty = 2 * (q.z * v.x - q.x * v.z), tz = 2 * (q.x * v.y - q.y * v.x);
    return {v.x + q.w * tx + (q.y * tz - q.z * ty), v.y + q.w * ty + (q.z * tx - q.x * tz), v.z + q.w * tz + (q.x * ty - q.y * tx)};
}

// from: the aim pose's place; turn: its orientation (OpenXR: it points along -z).
inline Spot Aim(const V& from, const Qn& turn, float distance, float width, float height) {
    Spot s;
    const V dir = Rotate(turn, {0, 0, -1});
    if (dir.z > -1e-4f || width <= 0 || height <= 0)
        return s;  // pointing away from the screen, or along it
    const float t = (-distance - from.z) / dir.z;
    if (t <= 0)
        return s;  // the controller is past the screen
    const float x = from.x + dir.x * t, y = from.y + dir.y * t;
    s.u = x / width + 0.5f;
    s.v = 0.5f - y / height;
    s.on = s.u >= 0 && s.u <= 1 && s.v >= 0 && s.v <= 1;
    return s;
}

// A pointer that has stood still this long (a controller put down) stops moving the cursor; one that moves takes it again.
struct Stillness {
    float lastU = -1, lastV = -1;
    double stillFor = 0;
};

// True while the spot may move the cursor: it moved more than about a pixel's worth lately.
inline bool Moving(Stillness& s, const Spot& spot, double dt, double after = 2.0, float step = 0.002f) {
    if (!spot.on) {
        s.stillFor = after;
        return false;
    }
    if (std::fabs(spot.u - s.lastU) > step || std::fabs(spot.v - s.lastV) > step) {
        s.lastU = spot.u;
        s.lastV = spot.v;
        s.stillFor = 0;
        return true;
    }
    s.stillFor += dt;
    return s.stillFor < after;
}

}  // namespace menupointer
