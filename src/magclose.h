#pragma once
// The fingers on a magazine carried, for a gun whose hand opens where the magazine goes in: the MP7's stands so deep in its grip that the thumb and the index, on
// its sides as it's carried, would go into the grip with it. So there are two of the same hand: Gun::carryFingers, on the magazine's sides, while it's
// clear of the gun, and Gun::fingers, stood off it, as it goes in; between the two each bone turns about its own joint. How far over goes by how far the
// magazine is from its seat, never by a clock: a hand that stops half way has its fingers half way, out of the grip they close again as it comes. Neither
// table given (every other gun, and the MP7 with weapon.txt "fits1223" off): Gun::fingers all the way, as before. No game calls: handmag.cpp's Update says
// how far (Result::carry), hands.cpp draws them; tools/fits1223test.cpp.

#include <algorithm>
#include <cmath>

#include "handmag.h"
#include "handpose.h"

namespace magclose {

// How far a magazine is from its seat (m): how far its grab point is from where it's when seated, on the gun. Negative: not known.
inline float Off(const handmag::Gun& gun, const float* gunPose, const float* magPose) {
    if (!gunPose || !magPose)
        return -1.0f;
    float d[3];
    for (int i = 0; i < 3; ++i)
        d[i] = (magPose[i * 4] - gunPose[i * 4]) * gun.grab[0] + (magPose[i * 4 + 1] - gunPose[i * 4 + 1]) * gun.grab[1] + (magPose[i * 4 + 2] - gunPose[i * 4 + 2]) * gun.grab[2] +
               magPose[i * 4 + 3] - gunPose[i * 4 + 3];
    const float off = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    return std::isfinite(off) ? off : -1.0f;
}

// How far over to the carrying fingers (0 to 1) at that distance: none within carryOpen of the seat, all of the way from carryShut on, smooth at both ends. Not
// known: all of it (Now has what the hand had instead, where it had one).
inline float Share(const handmag::Gun& gun, float off) {
    if (!gun.carryFingers)
        return 0.0f;
    if (off < 0.0f)
        return 1.0f;
    const float x = std::clamp((off - gun.carryOpen) / std::max(gun.carryShut - gun.carryOpen, 1e-4f), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

// ... this frame, from handmag.cpp's Update. By where the magazine is, whenever that's known. The gun or the hand out of sight for a moment: as it was, a hand by the
// grip never closes for want of a reading. The gun in neither hand, the magazine carried on (Frame::carried): over to the carrying ones. What it had meanwhile runs
// back to the distance's in kCatchUp seconds at the most, never in a leap.
inline constexpr float kCatchUp = 0.15f;
inline float Now(const handmag::Gun& gun, const handmag::Frame& f, const handmag::Result& r) {
    static struct {
        const handmag::Gun* gun;
        float share;
        bool have, behind;  // behind: the share isn't its distance's yet
    } s{};
    if (!(r.took || r.grabbed || r.holding)) {
        s.have = false;
        return s.gun == &gun ? s.share : 0.0f;
    }
    const float off = Off(gun, f.gunTracked ? f.gunPose : nullptr, r.mag ? r.magPose : nullptr);
    const bool same = s.have && s.gun == &gun && !r.took && !r.grabbed;
    const float want = off >= 0.0f || !same || f.carried ? Share(gun, off) : s.share;
    s.behind = same && (s.behind || off < 0.0f);
    const float step = std::clamp(f.dt, 0.0f, 0.05f) / kCatchUp;
    s.share = s.behind ? std::clamp(want, s.share - step, s.share + step) : want;
    s.behind = s.behind && (off < 0.0f || s.share != want);
    s.gun = &gun, s.have = true;
    return s.share;
}

// Whether this frame's fingers are the magazine's by Result::carry (not a hand holding it by its base: Gun::baseFingers).
inline bool Goes(const handmag::Gun& gun, const handmag::Result& r) { return gun.carryFingers && !(r.byBase && gun.baseFingers); }

// The fingers now. blend: hands.cpp's BlendAbout (a bone from one place to another by a share, about a point). The table stays after the last of it, for the hand
// easing off it (handmag::EaseFingers keeps its address).
template <typename Blend>
const float (*Fingers(const handmag::Gun& gun, const handmag::Result& r, Blend blend))[12] {
    static float s_table[2][handpose::kBones][12];
    static bool s_made[2] = {};
    const int side = r.side == 1 ? 1 : 0;
    float (*const table)[12] = s_table[side];
    if (!(r.took || r.grabbed || r.holding))  // (nothing in the hand: as it was let go of)
        return s_made[side] ? table : gun.fingers;
    s_made[side] = true;
    for (int b = 0; b < handpose::kBones; ++b) {
        float pivot[3];
        handpose::Pivot(b, pivot);
        blend(gun.fingers[b], gun.carryFingers[b], r.carry, pivot, table[b]);
    }
    return table;
}

}  // namespace magclose
