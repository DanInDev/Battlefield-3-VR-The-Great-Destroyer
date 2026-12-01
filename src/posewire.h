#pragma once

// The VR player's pose as the server mod (bf3-vr vu-server/mods/bfvr-sync) wants it, from the room-space poses OpenXR gives: one
// line of numbers, served on 127.0.0.1 (posebridge.cpp) to the game's client Lua, which sends it through our server to everyone,
// whose Lua bends this player's soldier to it (head turned, hands and gun where the controllers are).
// The body frame: the game's aim follows the gun (aim.h), so its flat forward is the right hand's aim flattened (the head's when no
// hand aims); up is the room's; left = up x forward. Hands relative to the eyes' middle, angles relative to the aim.
//   seq time_ms head_x head_y head_z yaw pitch roll left_x left_y left_z right_x right_y right_z flags
// head_x..z: the lean, flat (head_y 0). Pure: tools/posewiretest.cpp checks it. Room space: OpenXR's (x right,
// y up, -z forward, metres).

#include <cmath>
#include <cstdio>

namespace posewire {

struct V {
    float x = 0, y = 0, z = 0;
};
struct Qn {
    float x = 0, y = 0, z = 0, w = 1;
};
struct Pose {
    Qn q;
    V p;
};

inline V Rotate(const Qn& q, const V& v) {
    const float tx = 2 * (q.y * v.z - q.z * v.y), ty = 2 * (q.z * v.x - q.x * v.z), tz = 2 * (q.x * v.y - q.y * v.x);
    return {v.x + q.w * tx + (q.y * tz - q.z * ty), v.y + q.w * ty + (q.z * tx - q.x * tz), v.z + q.w * tz + (q.x * ty - q.y * tx)};
}
inline V Forward(const Qn& q) { return Rotate(q, {0, 0, -1}); }
inline V Right(const Qn& q) { return Rotate(q, {1, 0, 0}); }
inline float Dot(const V& a, const V& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V Sub(const V& a, const V& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

struct Wire {
    V head;                              // the lean: the head's move from its neutral place, flat (x left, z forward; y 0)
    float yaw = 0, pitch = 0, roll = 0;  // the head's, relative to the aim (left, up positive)
    V left, right;                       // the hands from the eyes' middle: x left, y up, z forward
    bool hasLeft = false, hasRight = false;
};

// The flat forward of a pose (unit, y 0), false when it looks straight up or down.
inline bool Flat(const Qn& q, V& out) {
    const V f = Forward(q);
    const float n = std::sqrt(f.x * f.x + f.z * f.z);
    if (n < 1e-4f)
        return false;
    out = {f.x / n, 0, f.z / n};
    return true;
}

// head: the eyes' middle and the head's turn. aim: the right hand's aim (nullptr: the head aims). hands: the grips (nullptr: untracked).
// lean: the head's move in the room as the view applies it (headmove.h RoomMove), or nullptr. Only its flat part is sent: a real
// crouch presses the game's own crouch, which everyone sees already.
inline bool Make(const Pose& head, const Pose* aim, const Pose* leftHand, const Pose* rightHand, Wire& out, const V* lean = nullptr) {
    V fwd;
    if (!(aim && Flat(aim->q, fwd)) && !Flat(head.q, fwd))
        return false;
    const V left = {fwd.z, 0, -fwd.x};  // up x forward with up (0, 1, 0): (1*fz - 0, 0, 0 - 1*fx)
    const V hf = Forward(head.q);
    const float headFlat = std::sqrt(hf.x * hf.x + hf.z * hf.z);
    out.yaw = std::atan2(Dot(hf, left), Dot(hf, fwd));
    const float headPitch = std::atan2(hf.y, headFlat);
    float aimPitch = 0;
    if (aim) {
        const V af = Forward(aim->q);
        aimPitch = std::atan2(af.y, std::sqrt(af.x * af.x + af.z * af.z));
    }
    out.pitch = headPitch - aimPitch;
    // roll: the head's right vector out of the flat (positive: the right ear down)
    out.roll = -std::asin(std::fmax(-1.0f, std::fmin(1.0f, Right(head.q).y)));
    auto rel = [&](const Pose& h, V& v) {
        const V d = Sub(h.p, head.p);
        v = {Dot(d, left), d.y, Dot(d, fwd)};
    };
    out.head = lean ? V{Dot(*lean, left), 0, Dot(*lean, fwd)} : V{};
    out.hasLeft = leftHand != nullptr;
    out.hasRight = rightHand != nullptr;
    if (leftHand)
        rel(*leftHand, out.left);
    if (rightHand)
        rel(*rightHand, out.right);
    return std::isfinite(out.yaw) && std::isfinite(out.pitch) && std::isfinite(out.roll);
}

// An untracked hand rests at the side (as an arm hangs): the Lua then bends the arm to there.
constexpr V kLeftRest = {0.22f, -0.55f, 0.05f}, kRightRest = {-0.22f, -0.55f, 0.05f};

// The line (flags: bit 0 left tracked, bit 1 right tracked). Returns the length written, 0 if it doesn't fit.
inline int Format(char* out, size_t size, unsigned seq, unsigned long long ms, const Wire& w) {
    const V l = w.hasLeft ? w.left : kLeftRest, r = w.hasRight ? w.right : kRightRest;
    const int flags = (w.hasLeft ? 1 : 0) | (w.hasRight ? 2 : 0);
    const int n = std::snprintf(out, size, "%u %llu %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %d", seq, ms, w.head.x, w.head.y,
                                w.head.z, w.yaw, w.pitch, w.roll, l.x, l.y, l.z, r.x, r.y, r.z, flags);
    return n > 0 && static_cast<size_t>(n) < size ? n : 0;
}

}  // namespace posewire
