// The 93R's rows (Weapons/M93R/M93R: Beretta's burst pistol, the M9 with a front grip and a longer magazine; dumped and recorded live on our server 2026-12-23,
// build\m93rlive: its mesh with it in hand, "allrec" over the game's own two reloads, m93r_empty.bin and m93r_partial.bin, and its shots), in one place:
// skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only) and tools/m9test.cpp holds them to its dump.
//
// Places are on its frame bone (5): x to its left, y up, z to the muzzle, metres. Its body 12837/0 (0 the magazine, 1 the hammer, 2 the trigger, 3 the
// slide, 4 the front grip, folded down in every recording, 5 the frame) and its depth pass 12837/12837. The M9's rig (m9rows.h): its magazine's seat at
// the same height and 16 degrees (0 0.1376 -0.0176), 7 mm further forward; its magazine 3.5 cm longer (20 rounds), 4 cm of it out of the grip.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "m1911rows.h"
#include "m9rows.h"
#include "magposes.h"
#include "pistolposes.h"

namespace m93rrows {

inline constexpr unsigned kBody = 12837, kBodyStart = 0, kDepth = 12837, kDepthStart = 12837;
inline constexpr int kFrameBone = 5, kMagBone = 0, kTriggerBone = 2, kSlideBone = 3, kHandleBone = kSlideBone, kDepthMag = 0, kDepthRound = -1, kDepthFrame = 5;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 380 m/s. Its two vaults aren't in it: 2.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 56;
inline constexpr float kSpeed = 380.0f;
inline constexpr const char* kShape = "m93r";

// Its sights: the rear's top (y 0.0703, z 0.034) to the front post's (0.0728, z 0.222), 0.76 degrees up from the frame's z; 0.0734 at the muzzle. The
// game's zoomed eye, measured beside the PDW-R's twice: 1.25 degrees up, 3 mm over the rear sight and 5 mm over the front post. The sights' own line here,
// as every pistol's.
inline constexpr float kUp = -0.76f;  // (degrees below z: they rise)
inline constexpr float kSights[3] = {0.0f, 0.0734f, 0.2661f};
// The barrel's crown: x +-0.008, y 0.0500 to 0.0651 at the front.
inline constexpr float kMuzzle[3] = {0.0f, 0.0576f, 0.2661f};
// Its port: the slide's open top over the chamber, on its right (its top drops to y 0.0521 at z 0.063 to 0.093), as the M9's.
inline constexpr float kPort[3] = {-0.0072f, 0.0560f, 0.0800f};
// The game's palms on it (the learner's, 2026-12-23): the left on the front grip.
inline constexpr float kRightPalm[3] = {-0.0588f, -0.0518f, -0.0253f}, kLeftPalm[3] = {0.0278f, -0.0429f, 0.1875f};
inline constexpr float kMagAt[3] = {0.0f, 0.1376f, -0.0176f};

// ---- Its magazine and slide by hand: the M9's way (handmag; #79) on its own places ----
inline constexpr float kWellTurn = m1911rows::kWellTurn;
// The seated magazine on the well's frame: x -0.0132 to 0.0130, y -0.1115 to 0.0350 (14.6 cm), z 0.0127 to 0.0692. The well's lip the M9's (its grip's
// lowest vertex the same, -0.0780).
inline constexpr float kMagTop[3] = {0.0f, 0.0350f, 0.0410f}, kMagHook[3] = {0.0f, 0.0350f, 0.0592f};
inline constexpr float kMagMiddle[3] = {0.0f, -0.0383f, 0.0410f};
inline constexpr float kMagBase[3] = {0.0f, -0.1115f, 0.0410f};
inline constexpr float kMagTake[3] = {0.0f, -0.1309f, 0.0279f};
inline constexpr float kMagMouth = -0.1046f;
// The magazine button, the slide stop and the slide's rear: the M9's places (the same frame and slide there).
inline constexpr float kMagButton[3] = {m9rows::kMagButton[0], m9rows::kMagButton[1], m9rows::kMagButton[2]};
inline constexpr float kSlideStop[3] = {m9rows::kSlideStop[0], m9rows::kSlideStop[1], m9rows::kSlideStop[2]};
inline constexpr float kSlideRear[3] = {m9rows::kSlideRear[0], m9rows::kSlideRear[1], m9rows::kSlideRear[2]};
// MEASURED: a shot drives its slide 4.57 cm back (m93r_shots.bin); run dry it stands 3.61 cm back (m93r_empty.bin).
inline constexpr float kSlideTravel = 0.0457f, kSlideLock = 0.0361f;
// The magazine in its own vertices' space (bone 0), from the dump through its seat; no draw of its top round.
inline constexpr float kMagBoxMin[3] = {-0.0132f, -0.2389f, 0.0675f}, kMagBoxMax[3] = {0.0130f, -0.0925f, 0.1240f};
inline constexpr const float (&kBoxMin)[3] = kMagBoxMin;
inline constexpr const float (&kBoxMax)[3] = kMagBoxMax;
// The M1911's hands on it, each by the floorplate, so moved down the well with this one's (3.1 cm lower than the M1911's): a table's hold takes the gun's
// frame to the glove, so the move goes in before its turn.
struct Hold {
    float m[12];
};
constexpr Hold Lower(const float (&h)[12]) {
    const float down = kMagBase[1] - m1911rows::kMagBase[1], y = 0.96137f * down, z = 0.27524f * down;  // (down the well, on the frame)
    Hold out{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c)
            out.m[r * 4 + c] = h[r * 4 + c];
        out.m[r * 4 + 3] -= h[r * 4 + 1] * y + h[r * 4 + 2] * z;
    }
    return out;
}
inline constexpr Hold kCarry = Lower(magposes::kM1911Hold), kPinch = Lower(magposes::kM1911PinchHold), kFlat = Lower(magposes::kM1911FlatHold),
                      kPush = Lower(magposes::kM1911PushHold);
inline constexpr handmag::Gun kMag{.top = {kMagTop[0], kMagTop[1], kMagTop[2]}, .grab = {kMagTake[0], kMagTake[1], kMagTake[2]},
                                   .paddle = {kMagButton[0], kMagButton[1], kMagButton[2]}, .hook = {kMagHook[0], kMagHook[1], kMagHook[2]}, .mouth = kMagMouth,
                                   .lever = {kSlideRear[0], kSlideRear[1], kSlideRear[2]}, .leverTravel = kSlideTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = kCarry.m, .fingers = magposes::kM1911Fingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kM1911SlideHold, .leverFingers = pistolposes::kSlide, .boltCatch = true, .release = {kSlideStop[0], kSlideStop[1], kSlideStop[2]},
                                   .wellTurn = kWellTurn, .leverLock = kSlideLock, .seatedHold = kPinch.m, .seatedFingers = magposes::kM1911PinchFingers,
                                   .flatHold = kFlat.m, .flatFingers = pistolposes::kFlat, .pushHold = kPush.m,
                                   .pushFingers = pistolposes::kSeated, .base = {kMagBase[0], kMagBase[1], kMagBase[2]}};

}  // namespace m93rrows
