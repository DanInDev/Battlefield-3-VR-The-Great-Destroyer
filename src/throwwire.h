#pragma once

// A grenade's throw as the server mod wants it (#54): the arm's velocity and the hand's offset from the eyes, in the pose line's body frame
// (posewire.h: x the body's left, y up, z its flat forward, the gun's aim flattened or the head's). Our server (bfvr-sync's grenadethrow.lua)
// turns that into the M67's shot (its frame the soldier's aim, pitched) and the game's own throw then leaves from the hand, along the arm. The
// body frame is the soldier's because the game's aim yaw is the one the pose line's forward follows. Pure: tools/throwwiretest.cpp checks it.
//
// The line the pose bridge serves after the ammo line:  throw <seq> <vl> <vu> <vf> <ol> <ou> <of> [<what>]   (seq counts throws; 0 none yet; what a
// gadget's kind (#97, bagthrow.h's GadgetOf: the server finds it among the soldier's weapons, its own idea of the weapon out lagging the client's),
// left out for a grenade)

#include <cmath>
#include <cstdio>

#include "posewire.h"

namespace throwwire {

constexpr float kMaxSpeed = 30.0f;   // m/s (the server caps the same: BF4-VR's physical_grenade)
constexpr float kMaxOffset = 1.5f;   // m from the eyes

struct Throw {
    posewire::V velocity;  // body frame, m/s
    posewire::V offset;    // body frame, m from the eyes' middle
    int what = 0;          // 0 the M67, else bagthrow's kind
};

inline posewire::V Capped(const posewire::V& v, float most) {
    const float n = std::sqrt(posewire::Dot(v, v));
    if (!(n > most))
        return v;
    const float k = most / n;
    return {v.x * k, v.y * k, v.z * k};
}

// Room space (OpenXR: x right, y up, -z forward) to the body frame, as posewire::Make builds it: false when neither the aim nor the head has
// a flat forward (looking straight up or down with no gun), or a value isn't finite.
inline bool FromRoom(const posewire::Pose& head, const posewire::Pose* aim, const posewire::V& velocityRoom, const posewire::V& handRoom, Throw& out) {
    posewire::V fwd;
    if (!(aim && posewire::Flat(aim->q, fwd)) && !posewire::Flat(head.q, fwd))
        return false;
    const posewire::V left = {fwd.z, 0, -fwd.x};
    const posewire::V d = posewire::Sub(handRoom, head.p);
    out.velocity = Capped({posewire::Dot(velocityRoom, left), velocityRoom.y, posewire::Dot(velocityRoom, fwd)}, kMaxSpeed);
    out.offset = Capped({posewire::Dot(d, left), d.y, posewire::Dot(d, fwd)}, kMaxOffset);
    const float all[6] = {out.velocity.x, out.velocity.y, out.velocity.z, out.offset.x, out.offset.y, out.offset.z};
    for (float v : all)
        if (!std::isfinite(v))
            return false;
    return true;
}

// The bridge's line (no newline): its length, 0 if it doesn't fit.
inline int Format(char* out, size_t size, unsigned seq, const Throw& t) {
    const int n = t.what ? std::snprintf(out, size, "throw %u %.2f %.2f %.2f %.2f %.2f %.2f %d", seq, t.velocity.x, t.velocity.y, t.velocity.z, t.offset.x,
                                         t.offset.y, t.offset.z, t.what)
                         : std::snprintf(out, size, "throw %u %.2f %.2f %.2f %.2f %.2f %.2f", seq, t.velocity.x, t.velocity.y, t.velocity.z, t.offset.x,
                                         t.offset.y, t.offset.z);
    return n > 0 && static_cast<size_t>(n) < size ? n : 0;
}

}  // namespace throwwire
