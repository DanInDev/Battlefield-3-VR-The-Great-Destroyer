#pragma once
// The right hand on the levers off the gun's middle, which no reload of the game's shows (the left's tables reach them from the gun's other side): the plain
// hook (magposes/bar_lever.h: two or three fingers over a bar and down its front, the bar inside the curl) put on that gun's bar, over the top or, turned
// half round about the gun's length, from below; the bars it is too small for have hands of their own (below).
//
// What it replaces, 2026-12-16 (filmed in Comrades that morning on the MP7's T handle, which had no table either: the handle going back by itself, a curled
// fist hovering 11 cm under it): a closed fist with the real hand's wrist, put on the knob by a point inside its own fingers and then pushed off the gun by
// the collision (collide::KeepOut), 2 to 10 cm. A hand with a table is drawn on the lever by that alone, as the left's always were: no collision.
// None yet: the SCAR-H's (docs/research/street-guns.md 1.7). A handle on the gun's middle has the left's mirrored, or one of its own where the right glove
// itself clipped with that: the MP7's (magposes/mp7_lever_right.h), the G36C's, out to the gun's right for it (magposes/g36c_lever_right.h).
//
// Pure, header only. Each place checked on the gun's own mesh with both right gloves that can be drawn on it (the Marines', Dima's: the right glove itself,
// whose mesh isn't the left's mirrored, up to 5 mm between them), the hand in the gun and the gun in the hand, at rest and at every 4 mm of the lever's
// travel, bare and with the sights the campaign puts on that gun: nothing deeper than 1.5 mm, a finger within 1 mm of the lever (the figures beside each).
// tools/sidelevertest.cpp measures them again on the bare gun.

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/bar_lever.h"
#include "magposes/an94_lever_right.h"
#include "magposes/f2000_lever_right.h"
#include "magposes/f2000_lever_right_under.h"
#include "magposes/g3a3_lever_right.h"
#include "magposes/g3a3_lever_right_under.h"
#include "magposes/m240_lever_right.h"
#include "magposes/m240_lever_right_under.h"
#include "magposes/m249_lever_right.h"
#include "magposes/m249_lever_right_under.h"
#include "magposes/pkp_lever_right.h"
#include "magposes/pkp_lever_right_under.h"
#include "magposes/saiga12k_lever_right.h"
#include "magposes/sg553_lever_right.h"
#include "magposes/sg553_lever_right_under.h"
}  // namespace magposes

namespace sidelever {

struct Hold {
    float m[12];  // the gun's frame with the lever at rest into the left glove's bind space
};

// The plain hook on a bar: its root on the gun's side at x (+ the gun's left), its middle at y, its front face at z. below: the hook turned half round
// about the gun's length (the palm up).
constexpr Hold On(const float (&hook)[12], bool below, float x, float y, float z) {
    Hold h{};
    const float turn = below ? -1.0f : 1.0f;
    for (int i = 0; i < 3; ++i) {
        h.m[i * 4] = turn * hook[i * 4];
        h.m[i * 4 + 1] = turn * hook[i * 4 + 1];
        h.m[i * 4 + 2] = hook[i * 4 + 2];
        h.m[i * 4 + 3] = hook[i * 4 + 3] - (h.m[i * 4] * x + h.m[i * 4 + 1] * y + h.m[i * 4 + 2] * z);
    }
    return h;
}

// Each gun's, over the top and from below: the left hand that is the right's mirror image, on the gun mirrored across its middle (Gun::rightLever). A
// place: the bar's root out from the gun's middle, its middle's height, its front face. Beside it, the deepest of either glove, skin into the gun or the gun
// into the skin, anywhere over the travel (mm).
inline constexpr Hold kAn94Under = On(magposes::kBarLittleHold, true, 0.01830f, 0.06437f, 0.49672f);      // 0.41
inline constexpr Hold kRpkOver = On(magposes::kBarIndexHold, false, 0.02825f, 0.03900f, 0.47940f);        // 0.47
inline constexpr Hold kRpkUnder = On(magposes::kBarLittleHold, true, 0.02081f, 0.03966f, 0.48047f);       // 0.97
inline constexpr Hold kAek971Over = On(magposes::kBarIndexHold, false, 0.02243f, 0.05698f, 0.45068f);     // 0.49
inline constexpr Hold kAek971Under = On(magposes::kBarLittleHold, true, 0.02133f, 0.05086f, 0.45185f);    // 0.77
inline constexpr Hold kAk74Over = On(magposes::kBarIndexHold, false, 0.02154f, 0.03349f, 0.49724f);       // 0.48
inline constexpr Hold kAk74Under = On(magposes::kBarLittleHold, true, 0.01860f, 0.03336f, 0.49451f);      // 0.99
inline constexpr Hold kAks74uOver = On(magposes::kBarIndexHold, false, 0.01875f, 0.03475f, 0.47068f);     // 0.42
inline constexpr Hold kAks74uUnder = On(magposes::kBarLittleHold, true, 0.02006f, 0.03338f, 0.47119f);    // 0.50
inline constexpr Hold kUmp45Over = On(magposes::kBarLittleHold, false, -0.02435f, 0.06155f, 0.56746f);    // 0.53
inline constexpr Hold kUmp45Under = On(magposes::kBarIndexHold, true, -0.02464f, 0.06622f, 0.57654f);     // 0.54
inline constexpr Hold kSaiga12kUnder = On(magposes::kBarLittleHold, true, 0.02221f, 0.03443f, 0.47578f);  // 0.41
inline constexpr Hold kAsValOver = On(magposes::kBarIndexHold, false, 0.01693f, 0.02524f, 0.43704f);      // 0.14
inline constexpr Hold kAsValUnder = On(magposes::kBarLittleHold, true, 0.01819f, 0.02262f, 0.43664f);     // 0.49

inline constexpr handmag::LeverHand kAn94[2] = {{magposes::kAn94LeverRightHold, magposes::kAn94LeverRightFingers}, {kAn94Under.m, magposes::kBarLittleFingers}};
inline constexpr handmag::LeverHand kRpk[2] = {{kRpkOver.m, magposes::kBarIndexFingers}, {kRpkUnder.m, magposes::kBarLittleFingers}};
inline constexpr handmag::LeverHand kAek971[2] = {{kAek971Over.m, magposes::kBarIndexFingers}, {kAek971Under.m, magposes::kBarLittleFingers}};
inline constexpr handmag::LeverHand kAk74[2] = {{kAk74Over.m, magposes::kBarIndexFingers}, {kAk74Under.m, magposes::kBarLittleFingers}};
inline constexpr handmag::LeverHand kAks74u[2] = {{kAks74uOver.m, magposes::kBarIndexFingers}, {kAks74uUnder.m, magposes::kBarLittleFingers}};
inline constexpr handmag::LeverHand kG3a3[2] = {{magposes::kG3a3LeverRightHold, magposes::kG3a3LeverRightFingers}, {magposes::kG3a3LeverRightUnderHold, magposes::kG3a3LeverRightUnderFingers}};
inline constexpr handmag::LeverHand kM240[2] = {{magposes::kM240LeverRightHold, magposes::kM240LeverRightFingers}, {magposes::kM240LeverRightUnderHold, magposes::kM240LeverRightUnderFingers}};
inline constexpr handmag::LeverHand kM249[2] = {{magposes::kM249LeverRightHold, magposes::kM249LeverRightFingers}, {magposes::kM249LeverRightUnderHold, magposes::kM249LeverRightUnderFingers}};
inline constexpr handmag::LeverHand kPkp[2] = {{magposes::kPkpLeverRightHold, magposes::kPkpLeverRightFingers}, {magposes::kPkpLeverRightUnderHold, magposes::kPkpLeverRightUnderFingers}};
inline constexpr handmag::LeverHand kUmp45[2] = {{kUmp45Over.m, magposes::kBarLittleFingers}, {kUmp45Under.m, magposes::kBarIndexFingers}};
inline constexpr handmag::LeverHand kSaiga12k[2] = {{magposes::kSaiga12kLeverRightHold, magposes::kSaiga12kLeverRightFingers}, {kSaiga12kUnder.m, magposes::kBarLittleFingers}};
inline constexpr handmag::LeverHand kAsVal[2] = {{kAsValOver.m, magposes::kBarIndexFingers}, {kAsValUnder.m, magposes::kBarLittleFingers}};
inline constexpr handmag::LeverHand kSg553[2] = {{magposes::kSg553LeverRightHold, magposes::kSg553LeverRightFingers}, {magposes::kSg553LeverRightUnderHold, magposes::kSg553LeverRightUnderFingers}};
inline constexpr handmag::LeverHand kF2000[2] = {{magposes::kF2000LeverRightHold, magposes::kF2000LeverRightFingers}, {magposes::kF2000LeverRightUnderHold, magposes::kF2000LeverRightUnderFingers}};

}  // namespace sidelever
