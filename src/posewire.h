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
    // The wrists' turn (issue #18), each in the right controller's aim frame (OpenXR's: x right, y up, -z forward): the left grip's turn
    // away from how it sits when the gun is held normally (GripNormal), the gun's cant (Cant). Identity: as the animation has them.
    Qn leftTurn, rightTurn;
    bool hasTurns = false;
    // The fingers (issue #21): each hand's grip squeeze and trigger pull, 0..1, so the others see the trigger finger move and a free hand
    // open and close. Sent only for a hand whose controller is read; the Lua leaves a hand without them as the animation has it.
    float grip[2] = {0, 0}, trigger[2] = {0, 0};
    bool hasFingers = false;
    bool leftOnGun = false;  // the left hand holds the gun (hands::TwoHands): its fingers stay as the animation grips it
    // The aim's pitch (radians, up positive; its yaw is the body frame's forward): the others turn the drawn gun to point exactly where the
    // right controller points, not where the remote soldier's animation holds it. Sent after the fingers' four places (zeros with flag 8
    // clear when there are none), the turns' eight before them (identity with flag 4 clear), so each number keeps its place.
    float aimPitch = 0;
    bool hasAim = false;
    bool inWorld = false;  // (MakeSeated: the yaw is the game world's)
    // The gun in neither hand (the owner, headset 2026-12-14): let go of onto the sling, lying, or flying into a hand. The others hang the
    // drawn gun on the soldier's sling instead of carrying it with the right hand (skeleton.lua slingGun). A flag only: nothing more is sent.
    bool gunAway = false;
    // The weapon in hand is in the left (hands.cpp's M67 drawn in the off hand, #54): the others carry the drawn weapon with the left hand
    // instead of the right (skeleton.lua leftCarry). A flag only.
    bool itemLeft = false;
    // The item in a VR hand drawn at its controller as the player's own view draws it (hands::ItemWhat; itemrows::KnifeInHand: the blade along
    // the controller's ray; GrenadeInHand: upright in the controller's frame): flag 256 the knife, 512 the M67. The others turn the drawn item
    // as the controller is (skeleton.lua itemFrame), not as the gun's aim or the animation holds it. With the item in the left (flag 128 too),
    // leftTurn is the left controller's aim in the right one's frame instead of the grip's turn from its seat on the gun.
    bool itemKnife = false, itemGrenade = false;
    // A reload by hand as the others see it (#21): a magazine in the left or the right hand (flags 2048, 4096), and the gun's own out of it (8192).
    // The others' drawn gun has its magazine on a bone of its own: they carry it in that hand, or hide it while it's out and in neither
    // (skeleton.lua magazine). Flags only.
    bool magIn[2] = {false, false}, magOut = false;
};

// A pull as sent: 0..1, two decimals (a finger can't show finer), NaN as 0.
inline float Pull(float v) { return std::isfinite(v) ? std::round(std::fmin(1.0f, std::fmax(0.0f, v)) * 100.0f) / 100.0f : 0.0f; }

inline Qn Mul(const Qn& a, const Qn& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Qn Conj(const Qn& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Qn Normal(const Qn& q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Qn{q.x / n, q.y / n, q.z / n, q.w / n} : Qn{};
}
// The angle of a turn (radians, 0..pi).
inline float Angle(const Qn& q) { return 2.0f * std::acos(std::fmin(1.0f, std::fabs(Normal(q).w))); }

// The left grip's usual seat on the gun, learned while the gun is held in two hands the usual way (the right on the pistol grip, the
// left on its front): the average of the grip's turn in the aim frame. Ready after a second and a half of such frames; it keeps learning.
struct GripNormal {
    Qn sum{0, 0, 0, 0};
    unsigned frames = 0;
    static constexpr unsigned kReady = 90;
    // A frame held so: rel = conj(aim) * grip.
    void Add(const Qn& rel) {
        const float sign = frames && sum.x * rel.x + sum.y * rel.y + sum.z * rel.z + sum.w * rel.w < 0.0f ? -1.0f : 1.0f;  // one hemisphere
        sum = {sum.x + sign * rel.x, sum.y + sign * rel.y, sum.z + sign * rel.z, sum.w + sign * rel.w};
        if (frames < 100000)
            ++frames;
    }
    bool Ready() const { return frames >= kReady; }
    Qn Normal() const { return posewire::Normal(sum); }
    // The grip's turn away from its usual seat, in the aim frame: rel = turn * normal, so turn = rel * conj(normal).
    Qn Turn(const Qn& rel) const { return Ready() ? posewire::Normal(Mul(rel, Conj(Normal()))) : Qn{}; }
};

// The gun's cant: the aim's roll about its own forward against the level frame with the same forward and the room's up, as the turn
// that takes the level frame to the aim, in the aim frame: about its z (OpenXR's x right, y up, z back). Identity straight up or down.
inline Qn Cant(const Qn& aim) {
    const V f = Forward(aim), r = Right(aim);
    const float n = std::sqrt(f.z * f.z + f.x * f.x);
    if (n < 1e-3f)
        return {};
    const V r0 = {-f.z / n, 0, f.x / n};  // the level right: forward x up
    const V b0 = {-f.x, -f.y, -f.z};      // back
    const V u0 = {b0.y * r0.z - b0.z * r0.y, b0.z * r0.x - b0.x * r0.z, b0.x * r0.y - b0.y * r0.x};  // the level up: back x right
    const float alpha = std::atan2(Dot(r, u0), Dot(r, r0));  // r = cos a r0 + sin a u0: the level frame turned by a about z
    return {0, 0, std::sin(alpha / 2), std::cos(alpha / 2)};
}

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
    out.hasAim = aim != nullptr;
    out.aimPitch = aimPitch;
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

// In a vehicle's seat (#24): the head's yaw as the picture shows it in the game's world, left positive (flag 1024), and the client Lua takes the seat's
// own yaw out of it. Nothing here knows the seat: the body follows neither the hand nor the game's camera, which the mod steers after the head, and the
// room's forward was 30 degrees off a driver's (bench, 2026-12-25). `ahead`: the game yaw the room's forward shows (camera::ShownTurn's two added,
// right positive); nullptr with no view turned (the flat screen): the seat's own look, no flag. The head alone: the hands are the seat's.
inline bool MakeSeated(const Pose& head, const float* ahead, Wire& out) {
    const Pose room{};
    out = {};
    if ((ahead && !std::isfinite(*ahead)) || !Make(head, &room, nullptr, nullptr, out))
        return false;
    out.hasAim = false;
    if (ahead) {
        out.yaw = std::remainder(out.yaw - *ahead, 2 * 3.14159265f);
        out.inWorld = true;
    } else {
        out.yaw = out.pitch = out.roll = 0;
    }
    return true;
}

// An untracked hand rests at the side (as an arm hangs): the Lua then bends the arm to there.
constexpr V kLeftRest = {0.22f, -0.55f, 0.05f}, kRightRest = {-0.22f, -0.55f, 0.05f};

// The line (flags: bit 0 left tracked, bit 1 right tracked, bit 2 the wrists' turns follow: two quaternions x y z w, the left grip's and
// the gun's cant, issue #18; bit 3 the fingers follow, after the turns when both: left grip, left trigger, right grip, right trigger, 0..1,
// issue #21; bit 4 the left hand holds the gun; bit 5 the aim's pitch follows, last, the turns' and fingers' places always written before it
// (identity and zeros when their bits are clear); bit 6 the gun in neither hand (on the sling); bit 7 the weapon in hand in the left hand;
// bit 8 the knife, bit 9 the M67 drawn at a VR hand's controller (Wire::itemKnife, itemGrenade); bit 10 the yaw the world's, in a seat;
// bits 11 and 12 a magazine in the left and the right hand, bit 13 the gun's own magazine out of it (Wire::magIn, magOut).
// Returns the length written, 0 if it doesn't fit.
inline int Format(char* out, size_t size, unsigned seq, unsigned long long ms, const Wire& w) {
    const V l = w.hasLeft ? w.left : kLeftRest, r = w.hasRight ? w.right : kRightRest;
    const int flags = (w.hasLeft ? 1 : 0) | (w.hasRight ? 2 : 0) | (w.hasTurns ? 4 : 0) | (w.hasFingers ? 8 : 0) | (w.leftOnGun ? 16 : 0) |
                      (w.hasAim ? 32 : 0) | (w.gunAway ? 64 : 0) | (w.itemLeft ? 128 : 0) | (w.itemKnife ? 256 : 0) |
                      (w.itemGrenade ? 512 : 0) | (w.inWorld ? 1024 : 0) | (w.magIn[0] ? 2048 : 0) | (w.magIn[1] ? 4096 : 0) | (w.magOut ? 8192 : 0);
    int n = std::snprintf(out, size, "%u %llu %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %d", seq, ms, w.head.x, w.head.y, w.head.z,
                          w.yaw, w.pitch, w.roll, l.x, l.y, l.z, r.x, r.y, r.z, flags);
    if (n > 0 && (w.hasTurns || w.hasAim) && static_cast<size_t>(n) < size) {
        const Qn a = w.hasTurns ? Normal(w.leftTurn) : Qn{}, b = w.hasTurns ? Normal(w.rightTurn) : Qn{};
        const int more = std::snprintf(out + n, size - n, " %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f", a.x, a.y, a.z, a.w, b.x, b.y, b.z, b.w);
        n = more > 0 ? n + more : -1;
    }
    if (n > 0 && (w.hasFingers || w.hasAim) && static_cast<size_t>(n) < size) {
        const bool f = w.hasFingers;
        const int more = std::snprintf(out + n, size - n, " %.2f %.2f %.2f %.2f", f ? Pull(w.grip[0]) : 0.0f, f ? Pull(w.trigger[0]) : 0.0f,
                                       f ? Pull(w.grip[1]) : 0.0f, f ? Pull(w.trigger[1]) : 0.0f);
        n = more > 0 ? n + more : -1;
    }
    if (n > 0 && w.hasAim && static_cast<size_t>(n) < size) {
        const float p = std::isfinite(w.aimPitch) ? std::fmax(-1.5708f, std::fmin(1.5708f, w.aimPitch)) : 0.0f;
        const int more = std::snprintf(out + n, size - n, " %.4f", p);
        n = more > 0 ? n + more : -1;
    }
    return n > 0 && static_cast<size_t>(n) < size ? n : 0;
}

}  // namespace posewire
