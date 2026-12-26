#pragma once
// The seated magazine taken where its fitted hand is drawn on it. A hand is on it within 9 cm of its grab point and no more than 4.5 cm ahead (handmag.cpp's kGrabReach
// and kGrabForward, pouch.cpp's the same), a measure made for hands beside the magazine: one that goes round its front edge has its middle 2 to 6 cm ahead, so a hand
// closing exactly where the glove had just been was at the edge of it, or by the KH2002's pistol grip took that. A gun whose hand is one of fits1223.h's
// (Gun::takeByHold), and the M416's with one (pouchfit.h), is taken there as well: the hand's middle within kReach of where its own hold has it, its palm not up
// (a hand on its way to the handguard, as everywhere), and nearer that than the front grip. What it says is how far off it is, so the nearer of the magazine and the
// pistol grip has the squeeze (grasp.h's claimFrom). Every other gun: never, as before. No game calls: tools/fits1223test.cpp, tools/otherhandtest.cpp h7.

#include <cmath>

namespace holdtake {

inline constexpr float kReach = 0.05f;
inline constexpr float kNever = 1e9f;

// How far (m) the hand's middle is from where the hold has it on the gun, the magazine seated; kNever where that takes nothing. hold: the gun's frame in that side's
// glove; middle: the hand's middle in that glove; onGun: the hand's middle on the gun; palmUp: how far its palm faces up (over most: none); toFront: how far the
// front grip's place is.
inline float Off(const float* hold, const float* middle, const float* onGun, float palmUp, float most, float toFront) {
    if (!hold || !(palmUp <= most))
        return kNever;
    const float d[3] = {middle[0] - hold[3], middle[1] - hold[7], middle[2] - hold[11]};
    float sum = 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float at = hold[i] * d[0] + hold[4 + i] * d[1] + hold[8 + i] * d[2] - onGun[i];
        sum += at * at;
    }
    const float off = std::sqrt(sum);
    return off <= kReach && off < toFront ? off : kNever;
}

}  // namespace holdtake
