#pragma once
// Where the flat screen (theater mode) hangs in together mode (issue #93): straight ahead of the head as it is when the flat screen comes
// up (a death, the deploy screen, the round's end, the pause view by the right B or F8), not where the head was at the session's last
// recenter. The owner, 2026-12-14, in the headset: after a death or the pause the picture was black; the screen had stayed at the first
// spawn's place in the room, behind or beside a player who had turned or walked since.
//
// Only the head's yaw turns the screen (it stands upright, never tilted with a look down or a lean), at the eyes' height, `distance` metres
// ahead. Header-only and engine-free (tools/theaterplacetest.cpp); xr_runtime.cpp locates the head and keeps the pose until the next entry.

#include <cmath>

namespace theaterplace {

struct V3 {
    float x, y, z;
};
struct Q4 {
    float x, y, z, w;
};
struct Pose {
    Q4 orientation;
    V3 position;
};

// The head's yaw about +y (turning left positive), as OpenXR's views have it: looking along -z is 0.
inline float YawOf(const Q4& q) {
    const float fx = -2.0f * (q.x * q.z + q.w * q.y);
    const float fz = -(1.0f - 2.0f * (q.x * q.x + q.y * q.y));
    return std::atan2(-fx, -fz);
}

// The screen's pose in the same space as the head's: false (out untouched) for a head pose that isn't finite or a quaternion far from unit
// length (a lost tracking frame): the caller keeps the place it had.
inline bool InFront(const V3& headAt, const Q4& head, float distance, Pose& out) {
    const float len = std::sqrt(head.x * head.x + head.y * head.y + head.z * head.z + head.w * head.w);
    if (!std::isfinite(len) || len < 0.5f || len > 1.5f || !std::isfinite(headAt.x) || !std::isfinite(headAt.y) || !std::isfinite(headAt.z) ||
        !std::isfinite(distance))
        return false;
    const Q4 unit{head.x / len, head.y / len, head.z / len, head.w / len};
    const float yaw = YawOf(unit);
    if (!std::isfinite(yaw))
        return false;
    out.orientation = {0.0f, std::sin(yaw / 2), 0.0f, std::cos(yaw / 2)};
    // (0, 0, -distance) turned by the yaw: x = -sin(yaw) d, z = -cos(yaw) d.
    out.position = {headAt.x - std::sin(yaw) * distance, headAt.y, headAt.z - std::cos(yaw) * distance};
    return true;
}

}  // namespace theaterplace
