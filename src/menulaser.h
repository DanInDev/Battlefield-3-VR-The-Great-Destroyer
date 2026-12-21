#pragma once

// The menu pointer drawn as a laser (#105, #20; BF4-VR's menu laser): a thin beam from the right controller to where its ray meets the flat screen,
// and a dot there, two quads of the headset's own beside the screen's (xr_runtime.cpp MenuLaser). The beam turns about its own line to face the eyes,
// so it never shows edge-on. Off the screen: a short beam along the ray, no dot. Pure: tools/menulasertest.cpp checks it.

#include <cmath>

#include "menupointer.h"

namespace menulaser {

using menupointer::Qn;
using menupointer::V;

constexpr float kBeamWidth = 0.003f;  // m
constexpr float kDotSize = 0.016f;
constexpr float kFromController = 0.03f;  // the beam starts this far ahead of the controller's aim point
constexpr float kMissLength = 0.6f;       // pointing past the screen
constexpr float kDotLift = 0.004f;        // the dot this far in front of the screen

struct Quad {
    bool on = false;
    V at;    // its middle
    Qn turn; // its frame: it lies in x and y, faces +z
    float width = 0, height = 0;
};
struct Laser {
    Quad beam, dot;
    menupointer::Spot spot;
};

inline V Add(const V& a, const V& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V Sub(const V& a, const V& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V Scale(const V& a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float Dot(const V& a, const V& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V Cross(const V& a, const V& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Length(const V& a) { return std::sqrt(Dot(a, a)); }
inline V Unit(const V& a) {
    const float l = Length(a);
    return l > 1e-9f ? Scale(a, 1.0f / l) : V{};
}

// The turn whose columns are x, y, z (each a unit vector, at right angles, right-handed).
inline Qn FromBasis(const V& x, const V& y, const V& z) {
    const float tr = x.x + y.y + z.z;
    Qn q;
    if (tr > 0) {
        const float s = 2 * std::sqrt(1 + tr);
        q = {(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, s / 4};
    } else if (x.x > y.y && x.x > z.z) {
        const float s = 2 * std::sqrt(1 + x.x - y.y - z.z);
        q = {s / 4, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s};
    } else if (y.y > z.z) {
        const float s = 2 * std::sqrt(1 + y.y - x.x - z.z);
        q = {(y.x + x.y) / s, s / 4, (z.y + y.z) / s, (z.x - x.z) / s};
    } else {
        const float s = 2 * std::sqrt(1 + z.z - x.x - y.y);
        q = {(z.x + x.z) / s, (z.y + y.z) / s, s / 4, (x.y - y.x) / s};
    }
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return {q.x / n, q.y / n, q.z / n, q.w / n};
}

// from, turn: the controller's aim in the room (OpenXR's: it points along -z). The screen: its middle and turn in the room (it faces +z), its size.
// eye: between the eyes, in the room.
inline Laser Make(const V& from, const Qn& turn, const V& screenAt, const Qn& screenTurn, float width, float height, const V& eye) {
    Laser l;
    V inFrom = from;
    Qn inTurn = turn;
    menupointer::InScreen(screenAt, screenTurn, inFrom, inTurn);
    l.spot = menupointer::Aim(inFrom, inTurn, 0.0f, width, height);
    const V dir = Unit(menupointer::Rotate(turn, {0, 0, -1}));
    const V start = Add(from, Scale(dir, kFromController));
    V end = Add(from, Scale(dir, kMissLength));
    if (l.spot.on) {
        const V local{(l.spot.u - 0.5f) * width, (0.5f - l.spot.v) * height, 0.0f};
        const V hit = Add(screenAt, menupointer::Rotate(screenTurn, local));
        end = hit;
        l.dot.on = true;
        l.dot.at = Add(hit, Scale(menupointer::Rotate(screenTurn, {0, 0, 1}), kDotLift));
        l.dot.turn = screenTurn;
        l.dot.width = l.dot.height = kDotSize;
    }
    const V along = Sub(end, start);
    const float length = Dot(along, dir);
    if (length <= 0.01f)
        return l;  // (the controller at the screen itself)
    l.beam.on = true;
    l.beam.at = Add(start, Scale(dir, length * 0.5f));
    const V y = dir;
    V x = Unit(Cross(y, Sub(eye, l.beam.at)));
    if (Length(x) < 0.5f)  // (looking straight down the beam: any side will do)
        x = Unit(Cross(y, std::fabs(y.y) < 0.9f ? V{0, 1, 0} : V{1, 0, 0}));
    const V z = Cross(x, y);
    l.beam.turn = FromBasis(x, y, z);
    l.beam.width = kBeamWidth;
    l.beam.height = length;
    return l;
}

}  // namespace menulaser
