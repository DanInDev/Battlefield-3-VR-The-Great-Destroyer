#pragma once
// A gun's other fitted holds on its magazine, to choose among live while the owner judges them by their pictures and in the headset (handmag::Gun::picks):
// weapon.txt's word (the F2000's "f2000base", f2000base.h) says which one is on for the guns that have any; 0, the gun's own table, everything exactly as
// without this header. Header only, no game calls: tools/f2000basetest.cpp runs it.

#include <atomic>
#include <cmath>

namespace magpick {

struct Pick {
    const float* hold = nullptr;           // as Gun::hold: the gun's frame with the magazine seated -> the gloves' bind space (3x4)
    const float (*fingers)[12] = nullptr;  // as Gun::fingers
    const char* what = "";                 // for the log
};

inline std::atomic<int> g_on{0};  // which: 1 the gun's first pick, and so on; 0 its own hold

// The pick on for a gun with n of them, 1 to n; 0: its own hold.
inline int Of(const Pick* picks, int n) {
    if (!picks)
        return 0;
    const int on = g_on.load(std::memory_order_relaxed);
    return on >= 1 && on <= n ? on : 0;
}
inline const float* Hold(const float* own, const Pick* picks, int n) {
    const int on = Of(picks, n);
    return on ? picks[on - 1].hold : own;
}
inline const float (*Fingers(const float (*own)[12], const Pick* picks, int n))[12] {
    const int on = Of(picks, n);
    return on ? picks[on - 1].fingers : own;
}

// Where a hold has a point of the left glove on the gun's frame, the magazine seated (the hold's inverse).
inline void PlaceOf(const float* hold, const float* inGlove, float* out) {
    const float d[3] = {inGlove[0] - hold[3], inGlove[1] - hold[7], inGlove[2] - hold[11]};
    for (int i = 0; i < 3; ++i)
        out[i] = hold[i] * d[0] + hold[4 + i] * d[1] + hold[8 + i] * d[2];
}

// A base hold's hand is under the magazine, 7 to 9 cm below the point the seated one is taken about (handmag's kGrabReach is 9 cm from it): with a pick on
// the seated one is also taken where that hold has the hand, within this of it (as the base grip's take, handmag's kBaseReach).
inline constexpr float kReach = 0.06f;
// from: the hand's middle from grab, on the gun's frame; middle: the hand's middle in the left glove. Either hand (the right's hold is the left's mirrored).
// Only from under grab by more than low, and no further to the muzzle than forward: as every other take of the seated one (handmag's kGrabLow and
// kGrabForward; a hand higher up beside it, its palm up, is going for the gun). Every pick's own place is well inside both.
inline bool Near(const Pick* picks, int n, const float* grab, const float* from, const float* middle, float low, float forward) {
    const int on = Of(picks, n);
    if (!on || from[1] >= -low || from[2] > forward)
        return false;
    float at[3];
    PlaceOf(picks[on - 1].hold, middle, at);
    const float x = std::fabs(from[0]) - std::fabs(at[0] - grab[0]), y = from[1] - (at[1] - grab[1]), z = from[2] - (at[2] - grab[2]);
    return x * x + y * y + z * z <= kReach * kReach;
}

}  // namespace magpick
