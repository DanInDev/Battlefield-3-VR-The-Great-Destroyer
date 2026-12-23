// The MK3A1's rows (Weapons/XP1_Jackhammer/Jackhammer: the automatic 12 gauge with a drum behind its grip; dumped and recorded live on our server
// 2026-12-23, build\mk3a1live: its meshes with it in hand, "allrec" over the game's own two reloads, mk3a1_empty.bin and mk3a1_partial.bin), in one place:
// skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only) and tools/mk3a1test.cpp holds these rows to its dump and its recording,
// skipping without them.
//
// Its body 14562/0: 0 the trigger, 1 the front grip, 2 the frame, 3 the barrel's shroud, 4 the drum. The drum's other material is a draw of its own
// (2250/14562, its one bone the drum's). Its depth pass 16812/16812 has both, on the body's bones in the same order. Places are on the frame bone (2): x to
// its left, y up, z to the muzzle, metres.
//
// Its reload, the game's (mk3a1_empty.bin): the front grip slid 4.7 cm FORWARD at 2.75 to 2.78 s, and the drum falls straight out from 2.89 s; the grip stays
// forward; a fresh drum up from below 4.4 to 4.9 s; the grip home 5.16 to 5.19 s, in 30 ms; then forward and home once more, 6.09 to 6.38 s, the round
// chambered. With one in the chamber (mk3a1_partial.bin) that last stroke isn't made. By hand the same (handmag::Gun::foreslide).

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/mk3a1.h"
#include "magposes/mk3a1_lever.h"
}  // namespace magposes

namespace mk3a1rows {

inline constexpr unsigned kBody = 14562, kBodyStart = 0, kDepth = 16812, kDepthStart = 16812, kDrumCount = 2250, kDrumStart = 14562;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kGripBone = 1, kShroudBone = 3, kDrumBone = 4, kDepthFrame = 2;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 300 m/s. Its two vaults aren't in it: 4, read in the client's memory.
inline constexpr size_t kSpreadRow = 60;
inline constexpr float kSpeed = 300.0f;
inline constexpr const char* kShape = "mk3a1";

// Its sights as drawn, bones of its frame: the rear ring's hole's middle (y 0.1134 to 0.1182, z 0.2455) to the front post's tip (y 0.1155, z 0.555): 0.06
// degrees below z.
inline constexpr float kRearSight[3] = {0.0f, 0.1158f, 0.2455f}, kFrontSight[3] = {0.0f, 0.1155f, 0.5550f};
inline constexpr float kUp = 0.06f;
inline constexpr float kSights[3] = {0.0f, 0.1153f, 0.7523f};
// The barrel's end, its bore the learner's. Its port DERIVED (its right side, over the drum's front; the gun's own effect not read).
inline constexpr float kMuzzle[3] = {0.0f, 0.0535f, 0.7523f};
inline constexpr float kPort[3] = {-0.0300f, 0.0500f, 0.2500f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0439f, -0.0936f, 0.2334f}, kLeftPalm[3] = {0.0034f, -0.0607f, 0.4567f};
// The drum in its own bone's space (its bone rests on the frame moved by kDrumAt, unturned): 12 cm across, 8 cm long, between the frame's back plate (z 0.107)
// and its grip (z 0.188), open below.
inline constexpr float kDrumAt[3] = {0.0f, 0.1449f, 0.0814f};
inline constexpr float kBoxMin[3] = {-0.0600f, -0.2107f, 0.0259f}, kBoxMax[3] = {0.0600f, -0.0933f, 0.1065f};

// ---- By hand (handmag; #77) ----
// The drum's top; the fitted hand's middle under it; its top's front; its plates' lowest edge beside it (y -0.0655), which its top has to clear: 11.7 cm down.
inline constexpr float kTop[3] = {0.0f, 0.0514f, 0.1476f};
inline constexpr float kGrab[3] = {-0.0193f, -0.1042f, 0.1458f};
inline constexpr float kHook[3] = {0.0f, 0.0514f, 0.1878f};
inline constexpr float kLowestLip = -0.0655f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// Its front grip: the fitted hand's middle on it, and its slide forward in the game's own two strokes (4.7 cm; the empty reload's second 4.5).
inline constexpr float kGripAt[3] = {0.0047f, -0.0588f, 0.4576f};
inline constexpr float kGripTravel = 0.0470f;
// No button: the grip's stroke lets the drum go.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {0.0f, -0.0600f, 0.1074f},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kGripAt[0], kGripAt[1], kGripAt[2]},
                                   .leverTravel = kGripTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kMk3a1Hold, .fingers = magposes::kMk3a1Fingers, .button = false, .noKnock = true,
                                   .leverHold = magposes::kMk3a1LeverHold, .leverFingers = magposes::kMk3a1LeverFingers, .straight = true, .foreslide = true};

}  // namespace mk3a1rows
