#pragma once

// The menu pointer (issue #1): the right controller's aim ray onto the flat screen of theater mode, as a spot on the game's
// window. The flat screen is xr_runtime.cpp's quad: in the room space (LOCAL, recentered), centred at (0, 0, -distance),
// facing +z, `width` wide and `height` high. The spot: u from the left, v from the top, 0..1 across the picture.
// Together mode places the screen in front of the head instead (#93: xr_runtime.cpp's g_theaterPose): InScreen takes the aim into that screen's own
// frame (its centre the origin, facing +z), where Aim with a distance of 0 finds the spot. Without it the pointer aimed at the old screen straight
// ahead of the recenter, and after a death facing elsewhere the ray met nothing and the cursor never moved (the owner, 2026-12-21: "often times after
// death ... you cannot use the pointer").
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

inline Qn Conj(const Qn& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Qn Mul(const Qn& a, const Qn& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
// The aim (from, turn, in the room) in the frame of a screen at screenAt turned by screenTurn.
inline void InScreen(const V& screenAt, const Qn& screenTurn, V& from, Qn& turn) {
    const Qn back = Conj(screenTurn);
    from = Rotate(back, {from.x - screenAt.x, from.y - screenAt.y, from.z - screenAt.z});
    turn = Mul(back, turn);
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

// Why the pointer leaves the cursor alone this frame, or nullptr while it moves it (#112, the owner 2026-12-21: after switching between the flat view and
// VR the pointer "very often" didn't work; on the bench it worked after every switch, by the right B, the menu on Y and a death). MenuPointer logs it
// as it changes, so a headset log says which gate held it. In order: the first that holds is the one named.
inline const char* Held(bool aimKnown, bool gameInFront, bool spotOn, bool moving) {
    if (!aimKnown)
        return "the right controller's aim not known (not tracked, or the session not running)";
    if (!gameInFront)
        return "the game's window not in front (another window has the focus: the cursor and clicks would go there)";
    if (!spotOn)
        return "the controller's ray misses the flat screen (pointed away from it: B held twice places it in front again)";
    if (!moving)
        return "the controller held still over 2 s (the cursor left where it is, for the mouse; a move takes it back)";
    return nullptr;
}

}  // namespace menupointer
