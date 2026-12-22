// The SV-98's rows (Weapons/SV98/SV98: the recon's bolt action; measured live 2026-12-22 on our server, build\sv98live: "dumpown 16866 0",
// "dumpown 678 16866" and "dumpown 17598 17598" with it in hand, "allrec" over the game's own reload after the last round, sv98_empty.bin, on the plain
// bench), in one place: skin.cpp holds it and takes its magazine by hand by them (its kHeldKinds row, together mode only); its bolt by hand is
// turnboltrows.h's (as before); tools/boltmagtest.cpp holds these rows to its dump and its recording, skipping without them.
//
// Its body 16866 from index 0: 0 the trigger, 1 the bolt with its handle, 2 the frame, 3 the magazine; its rounds 678/16866; its depth pass
// 17598/17598, the body's four bones first. Places are on the frame bone, metres: x to its left, y up, z to the muzzle.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/sv98.h"
#include "magposes/sv98_base.h"
}  // namespace magposes

namespace sv98rows {

inline constexpr unsigned kBody = 16866, kBodyStart = 0, kDepth = 17598, kDepthStart = 17598, kRoundsCount = 678, kRoundsStart = 16866;
inline constexpr int kFrameBone = 2, kBoltBone = 1, kMagBone = 3, kRoundsBone = 0;
inline constexpr int kDepthFrame = 2, kDepthMag = 3, kDepthRound = 4;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-22: standing 3.5, moving 4.5, jumping 7, sprinting 5, 1.2 a shot; its
// recoil 10, 2 a shot, none sideways, 10, 15; zoomed 0 and 1.5; crouched 3 and 4; prone 2.5 and 3.5; its vaults not read: its base), at 520 m/s (no
// other row's: IsBulletSpeed has it by this row).
inline constexpr size_t kSpreadRow = 35;  // after the M40A5's (34)
inline constexpr float kSpeed = 520.0f;
inline constexpr const char* kShape = "sv98";

// Its sights, muzzle and the game's palms on it, as the learner read them on the bench (heldguns.txt's row for body 16866). The port DERIVED: the
// receiver's right over the magazine (the bolt throws the case itself: turnbolt).
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0880f, 1.2812f};
inline constexpr float kMuzzle[3] = {0.0f, 0.0487f, 1.2812f};
inline constexpr float kPort[3] = {-0.012f, 0.050f, 0.470f};
inline constexpr float kRightPalm[3] = {-0.0565f, -0.0620f, 0.2743f}, kLeftPalm[3] = {-0.0004f, -0.0504f, 0.6420f};

// ---- Its magazine by hand (handmag; #76) ----
// MEASURED on the dump: its seat, the magazine's bone on the frame (0 0.0846 0.3982), unturned; the box its own vertices from there (on the frame x
// -0.013 to 0.013, y -0.072 to 0, z 0.452 to 0.559: 7.2 cm tall, its top 1.2 cm under the stock between two cheeks reaching y -0.050).
inline constexpr float kSeat[3] = {0.0f, 0.0846f, 0.3982f};
inline constexpr float kBoxMin[3] = {-0.0133f, -0.1563f, 0.0538f}, kBoxMax[3] = {0.0133f, -0.0850f, 0.1604f};
inline constexpr float kTop[3] = {0.0f, -0.0004f, 0.5053f};
inline constexpr float kHook[3] = {0.0f, -0.0004f, 0.5503f};  // its top's front
inline constexpr float kGrab[3] = {0.0f, -0.0606f, 0.5053f};  // the middle of what hangs below the cheeks
inline constexpr float kBack[3][2] = {{-0.0020f, 0.4522f}, {-0.0300f, 0.4520f}, {-0.0500f, 0.4588f}};
inline constexpr float kLowestLip = -0.0496f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// MEASURED, the game's own reload (sv98_empty.bin): out tipped 13.6 degrees forward, then straight down (5.30 to 5.94 s); the fresh one straight up
// and home (6.31 to 6.38 s): no rock.
inline constexpr float kRockIn = 0.0f;
// DERIVED from the real gun (its catch at the back of the well): a paddle behind the magazine.
inline constexpr float kRelease[3] = {0.0f, -0.040f, 0.446f};

// No handle of handmag's: the bolt is turnboltrows.h's. The hand on the magazine by its middle (magposes/sv98.h) or by its floor
// plate (magposes/sv98_base.h).
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {0.0f, 0.0f, 0.0f}, .leverTravel = 0.0f, .rockIn = kRockIn,
                                   .handOffset = {0.0f, 0.0f, 0.0f}, .hold = magposes::kSv98Hold, .fingers = magposes::kSv98Fingers, .button = false,
                                   .noKnock = false, .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .boltCatch = false, .straight = true, .baseHold = magposes::kSv98BaseHold, .baseFingers = magposes::kSv98BaseFingers,
                                   .basePlate = magposes::kSv98BasePlate};

}  // namespace sv98rows
