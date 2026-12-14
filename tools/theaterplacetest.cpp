// src/theaterplace.h: the flat screen straight ahead of the head when it comes up (#93). The exit code is the number of failed checks.

#include <cmath>
#include <cstdio>

#include "../src/theaterplace.h"

namespace {
int g_failed = 0;
void Check(const char* what, bool ok) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failed;
}
bool Near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) < eps; }
theaterplace::Q4 Yaw(float degrees) {
    const float r = degrees * 3.14159265f / 180.0f;
    return {0.0f, std::sin(r / 2), 0.0f, std::cos(r / 2)};
}
theaterplace::Q4 Mul(const theaterplace::Q4& a, const theaterplace::Q4& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
}  // namespace

int main() {
    using theaterplace::Pose;
    Pose p{};
    // At the recenter's place, looking ahead: as before the change (the quad at (0, 0, -d), unturned).
    Check("ahead: (0, 1.6, -2.5), unturned", theaterplace::InFront({0, 1.6f, 0}, Yaw(0), 2.5f, p) && Near(p.position.x, 0) && Near(p.position.y, 1.6f) &&
                                                 Near(p.position.z, -2.5f) && Near(p.orientation.y, 0) && Near(p.orientation.w, 1));
    // Turned round (the owner's case: the screen was behind): in front again, at +z, facing the head.
    Check("turned 180: in front at +z", theaterplace::InFront({0, 1.6f, 0}, Yaw(180), 2.5f, p) && Near(p.position.x, 0) && Near(p.position.z, 2.5f) &&
                                            Near(std::fabs(p.orientation.y), 1));
    // Turned left 90 (yaw positive is left): ahead is -x.
    Check("turned left 90: at -x", theaterplace::InFront({0, 1.6f, 0}, Yaw(90), 2.0f, p) && Near(p.position.x, -2.0f) && Near(p.position.z, 0));
    // Walked: follows the head's place, at its height.
    Check("walked to (1, 1.7, 3): 2 m ahead of it", theaterplace::InFront({1, 1.7f, 3}, Yaw(0), 2.0f, p) && Near(p.position.x, 1) &&
                                                       Near(p.position.y, 1.7f) && Near(p.position.z, 1));
    // Looking down 60 degrees and rolled: only the yaw counts, the screen upright at eye height.
    const float pitch = -60.0f * 3.14159265f / 180.0f, roll = 20.0f * 3.14159265f / 180.0f;
    const theaterplace::Q4 down{std::sin(pitch / 2), 0, 0, std::cos(pitch / 2)}, rolled{0, 0, std::sin(roll / 2), std::cos(roll / 2)};
    Check("looking down and rolled: upright, level, ahead", theaterplace::InFront({0, 1.6f, 0}, Mul(Mul(Yaw(30), down), rolled), 2.0f, p) &&
                                                              Near(p.orientation.x, 0) && Near(p.orientation.z, 0) && Near(p.position.y, 1.6f) &&
                                                              Near(std::hypot(p.position.x, p.position.z), 2.0f) && p.position.x < 0);
    // A lost frame: nothing placed, the old place kept.
    Pose kept{{0, 0, 0, 1}, {9, 9, 9}};
    Check("a NaN head: refused, kept", !theaterplace::InFront({NAN, 1.6f, 0}, Yaw(0), 2.0f, kept) && kept.position.x == 9);
    Check("a zero quaternion: refused", !theaterplace::InFront({0, 1.6f, 0}, {0, 0, 0, 0}, 2.0f, kept) && kept.position.x == 9);
    // A not-quite-unit quaternion from the runtime is still taken (normalised).
    const theaterplace::Q4 y = Yaw(180);
    Check("a 1.1-length quaternion: taken as unit", theaterplace::InFront({0, 1.6f, 0}, {y.x * 1.1f, y.y * 1.1f, y.z * 1.1f, y.w * 1.1f}, 2.5f, p) &&
                                                       Near(p.position.z, 2.5f));
    std::printf("%d failed\n", g_failed);
    return g_failed;
}
