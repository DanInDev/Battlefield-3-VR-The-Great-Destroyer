#pragma once

// Where a wrist panel (wristpanel.h) lands in each eye's picture (issue #22): a point of the room (OpenXR LOCAL, metres) seen from one eye of the
// head the eyes' views were built with, as the eye's own projection takes it (views.h LastCameras: the angle top to bottom and the width over
// height; EyeOffset: the eye along the head's right). Header only, no game: tools/wristdrawtest.cpp checks it against a projection worked out apart.
//
// The clip coordinates keep w (the depth in front of the eye), so a quad drawn from four of them is perspective-correct on the card. The depth
// written is a fixed share of w: the panel is drawn over the finished picture with no depth test (as BF4-VR's body HUD sits over the world), the
// HUD's way. A corner nearer than the near plane, or behind the eye: the panel isn't drawn in that eye (Clip false).

#include <cmath>

#include "wristglance.h"

namespace wristview {

using wristglance::Pose;
using wristglance::Q4;
using wristglance::V3;

struct Eye {
    float offset = 0.0f;        // metres along the head's right (the left eye negative)
    float tanHalfFovY = 0.0f;   // tan of half the angle top to bottom
    float aspect = 1.0f;        // the picture's width over its height
    float nearPlane = 0.06f;    // metres (the game's own 6 cm)
};

struct Clip4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
};

// q's conjugate times v (the inverse turn of a unit quaternion).
inline V3 Unrotate(const Q4& q, const V3& v) {
    const Q4 n = wristglance::detail::Normalized(q);
    return wristglance::Rotate({-n.x, -n.y, -n.z, n.w}, v);
}

// The room point in the head's frame (x right, y up, z back: the head looks along -z).
inline V3 InHead(const Pose& head, const V3& point) {
    return Unrotate(head.orientation, wristglance::detail::Sub(point, head.position));
}

// The room point in eye's clip space; false when it's behind the eye or nearer than its near plane, or the eye isn't known.
inline bool Clip(const Pose& head, const Eye& eye, const V3& point, Clip4& out) {
    if (!(eye.tanHalfFovY > 0.0f) || !(eye.aspect > 0.0f))
        return false;
    V3 p = InHead(head, point);
    p.x -= eye.offset;
    const float depth = -p.z;
    if (!(depth >= eye.nearPlane) || !std::isfinite(p.x) || !std::isfinite(p.y))
        return false;
    out.x = p.x / (eye.tanHalfFovY * eye.aspect);
    out.y = p.y / eye.tanHalfFovY;
    out.w = depth;
    out.z = depth * 0.5f;
    return true;
}

// A panel's four corners (wristpanel Quad's order) in eye's clip space, x y z w each; false if any corner can't be (Clip).
inline bool Corners(const Pose& head, const Eye& eye, const V3 (&quad)[4], float (&out)[4][4]) {
    for (int i = 0; i < 4; ++i) {
        Clip4 c;
        if (!Clip(head, eye, quad[i], c))
            return false;
        out[i][0] = c.x, out[i][1] = c.y, out[i][2] = c.z, out[i][3] = c.w;
    }
    return true;
}

// The bench's made-up glance (wristdraw "wristtest", nobody in the headset): the head 1.6 m up looking 45 degrees down, the right grip with its glance
// point (the inner wrist) 35 cm along that look, the palm's side (the right grip's -x) turned straight back to the eyes, the forearm level and
// pointing to the right (+z, towards the elbow, along the room's +x), as a wrist held across the body to read a watch.
// hand 0: the left wrist instead (#53), mirrored: the palm's side (the left grip's +x) to the eyes, the forearm pointing left. side: the glance point
// moved that many metres along the room's x (both wrists at once without one on the other).
inline void BenchPose(Pose& head, Pose& grip, int hand = 1, float side = 0.0f) {
    const float half = -0.39269908f;  // -45 degrees about x, halved: the look tipped down
    head.position = {0.0f, 1.6f, 0.0f};
    head.orientation = {std::sin(half), 0.0f, 0.0f, std::cos(half)};
    const V3 look = wristglance::Rotate(head.orientation, {0.0f, 0.0f, -1.0f});
    const V3 point{head.position.x + look.x * 0.35f + side, head.position.y + look.y * 0.35f, head.position.z + look.z * 0.35f};
    // The grip's axes: x along the look (so -x, the right palm's side, faces the eyes), z the room's +x, y = z x x; the left's both turned round y.
    const float m = hand == 0 ? -1.0f : 1.0f;
    const V3 x{look.x * m, look.y * m, look.z * m}, z{m, 0.0f, 0.0f};
    const V3 y{z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x};
    // The quaternion of the rotation whose columns are x, y, z (Shepperd's way, the trace's branch: it is positive here).
    const float trace = x.x + y.y + z.z;
    const float s = std::sqrt(trace + 1.0f) * 2.0f;
    grip.orientation = {(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, 0.25f * s};
    // The glance point sits 8 cm along +z from the grip (wristglance Config's offset).
    grip.position = {point.x - z.x * 0.08f, point.y - z.y * 0.08f, point.z - z.z * 0.08f};
}

// The pixel (from the eye picture's top left) a clip point lands on, in a picture width x height.
inline void ToPixel(const Clip4& c, float width, float height, float& px, float& py) {
    px = (c.x / c.w * 0.5f + 0.5f) * width;
    py = (0.5f - c.y / c.w * 0.5f) * height;
}

}  // namespace wristview
