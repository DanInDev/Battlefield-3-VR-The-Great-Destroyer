// The M40A5's rows (Weapons/M40A5/M40A5: the recon's bolt action; measured live 2026-12-22 on our server, build\m40a5live: "dumpown 14127 0",
// "dumpown 552 14127" and "dumpown 16011 16011" with it in hand, "allrec" over the game's own reload after the last round, m40a5_empty.bin, on the plain
// bench: the sim bench's reload is the server's refill, with no animation), in one place: skin.cpp holds it and takes its magazine by hand by them (its
// kHeldKinds row, together mode only); its bolt by hand is turnboltrows.h's (as before); tools/boltmagtest.cpp holds these rows to its dump and its
// recording, skipping without them.
//
// Its body 14127 from index 0: 0 the trigger, 1 the bolt with its handle, 2 the magazine, 3 the frame; its rounds 552/14127 (0 the rounds in the magazine,
// 1 the one at the bolt's face); its depth pass 16011/16011, the body's four bones, then 4 the rounds, 5 the one at the face (turnboltrows.h). Places are
// on the frame bone, metres: x to its left, y up, z to the muzzle.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/m40a5_mp.h"
#include "magposes/m40a5_base.h"
}  // namespace magposes

namespace m40a5mprows {

inline constexpr unsigned kBody = 14127, kBodyStart = 0, kDepth = 16011, kDepthStart = 16011, kRoundsCount = 552, kRoundsStart = 14127;
inline constexpr int kFrameBone = 3, kBoltBone = 1, kMagBone = 2, kRoundsBone = 0;
inline constexpr int kDepthFrame = 3, kDepthMag = 2, kDepthRound = 4;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-22: standing 4, moving 5, jumping 7, sprinting 7, 1.2 a shot; its recoil
// 10, 2 a shot, none sideways, 10, 15; zoomed 0 and 1; crouched 3.5 and 4.5; prone 3 and 4; its vaults not read: its base), at 490 m/s (no other
// row's: IsBulletSpeed has it by this row). Its name in the held guns' (gunprofile.h "m40a5"); its collision shape made on the player's PC once held.
inline constexpr size_t kSpreadRow = 36;  // after the M60E4's (35)
inline constexpr float kSpeed = 490.0f;
inline constexpr const char* kShape = "m40a5";

// Its sights, muzzle and the game's palms on it, as the learner read them on the bench (heldguns.txt's row for body 14127). The port DERIVED: the
// receiver's right over the magazine (the bolt throws the case itself: turnbolt).
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0670f, 1.2061f};
inline constexpr float kMuzzle[3] = {0.0f, 0.0437f, 1.2061f};
inline constexpr float kPort[3] = {-0.010f, 0.040f, 0.460f};
inline constexpr float kRightPalm[3] = {-0.0567f, -0.0793f, 0.2593f}, kLeftPalm[3] = {0.0009f, -0.0433f, 0.6398f};

// ---- Its magazine by hand (handmag; #76) ----
// MEASURED on the dump: its seat, the magazine's bone on the frame (0 0.0702 0.3781), unturned; the box its own vertices from there (on the frame x
// -0.011 to 0.010, y -0.043 to 0.001, z 0.442 to 0.530: 4.4 cm tall, its bottom 1.2 cm under the stock's lowest round it, y -0.0312).
inline constexpr float kSeat[3] = {0.0f, 0.0702f, 0.3781f};
inline constexpr float kBoxMin[3] = {-0.0107f, -0.1135f, 0.0641f}, kBoxMax[3] = {0.0104f, -0.0690f, 0.1521f};
inline constexpr float kTop[3] = {0.0f, 0.0012f, 0.4863f};
inline constexpr float kHook[3] = {0.0f, 0.0012f, 0.5230f};  // its top's front
inline constexpr float kGrab[3] = {0.0f, -0.0360f, 0.4863f};  // the middle of what hangs below the stock
inline constexpr float kBack[3][2] = {{0.0002f, 0.4444f}, {-0.0200f, 0.4435f}, {-0.0413f, 0.4426f}};
inline constexpr float kLowestLip = -0.0312f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// MEASURED, the game's own reload (m40a5_empty.bin): out rocked 21 degrees about its front as it drops (4.81 to 5.06 s), the fresh one held straight
// 13.6 cm under its seat (5.31 to 5.50 s), then rocked home through 30 degrees (5.56 to 5.88 s): an AK's rock.
inline constexpr float kRockIn = 30.0f * 3.14159265f / 180.0f;
// DERIVED from the real gun (its detachable magazine's release in front of the trigger guard, behind the magazine): a paddle, no button.
inline constexpr float kRelease[3] = {0.0f, -0.035f, 0.435f};

// No handle of handmag's: the bolt is turnboltrows.h's (lever none, its travel 0). The hand on the magazine by its middle (magposes/m40a5_mp.h) or by
// its floor plate (magposes/m40a5_base.h).
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {0.0f, 0.0f, 0.0f}, .leverTravel = 0.0f, .rockIn = kRockIn,
                                   .handOffset = {0.0f, 0.0f, 0.0f}, .hold = magposes::kM40a5MpHold, .fingers = magposes::kM40a5MpFingers, .button = false,
                                   .noKnock = false, .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .boltCatch = false, .baseHold = magposes::kM40a5BaseHold, .baseFingers = magposes::kM40a5BaseFingers,
                                   .basePlate = magposes::kM40a5BasePlate};

}  // namespace m40a5mprows
