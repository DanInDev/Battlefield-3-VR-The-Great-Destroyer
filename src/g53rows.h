// The G53's rows (Weapons/XP1_HK53/HK53: HK's roller-locked carbine; dumped and recorded live on our server 2026-12-23, build\g53live: its meshes with
// it in hand, "allrec" over the game's own two reloads, g53_empty.bin and g53_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (2): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/g53.h"
}  // namespace magposes

namespace g53rows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 14589, kBodyStart = 0, kDepth = 15198, kDepthStart = 15198;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kHandleBone = 1, kMagBone = 3, kDepthMag = 3, kDepthRound = 4, kDepthFrame = 2;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 237, kRoundsStart = 14961;
// Another piece of its magazine, drawn apart on the magazine's bone as its own bone 0.
inline constexpr unsigned kPartCount = 372, kPartStart = 14589;
// How far its handle swings out, about what (x, z), and how far it's turned up in its notch, about what (x, y), and how far back it rests there.
inline constexpr float kHandleSwing = 1.0963f, kHandlePivot[2] = {0.0006f, 0.6162f};
inline constexpr float kHandleNotch = 0.5655f, kNotchAxis[2] = {0.0001f, 0.0481f}, kNotchBack = 0.1054f;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 450 m/s. Its vaults aren't in it: ASSUMED 2.5.
inline constexpr size_t kSpreadRow = 44;
inline constexpr float kSpeed = 450.0f;
inline constexpr const char* kShape = "g53";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.0752f, 0.7588f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0273f, 0.7588f};
inline constexpr float kPort[3] = {-0.0170f, 0.0500f, 0.4400f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0423f, -0.0865f, 0.2479f}, kLeftPalm[3] = {-0.0012f, -0.0344f, 0.5489f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: rocked out 10 degrees, straight for its last 3 cm in.
inline constexpr float kSeat[3] = {0.0000f, 0.0961f, 0.3807f};
inline constexpr float kBoxMin[3] = {-0.0119f, -0.2607f, 0.0485f}, kBoxMax[3] = {0.0133f, -0.0885f, 0.1447f};
inline constexpr float kTop[3] = {0.0000f, 0.0076f, 0.4470f};
inline constexpr float kGrab[3] = {0.0000f, -0.0930f, 0.4630f};
inline constexpr float kHook[3] = {0.0000f, 0.0076f, 0.4830f};
inline constexpr float kLowestLip = -0.0150f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, the button on the right behind the well. No hold-open: the handle in its notch does that by hand.
inline constexpr float kRelease[3] = {-0.0180f, -0.0300f, 0.4270f};
// Its charging handle: folded forward along the left of the tube over the barrel. Its own reload (g53_empty.bin): swung out 62.8 degrees about its pivot 2.50 to 2.61 s, drawn 10.5 cm back by 2.85, turned up 32.4 degrees about the tube's middle into its notch by 2.98, left there while the magazine is changed, knocked down 5.06 and home by 5.16. The pivot and the axis solved from those poses, its vertices within 0.4 mm.
inline constexpr float kKnob[3] = {0.0099f, 0.0484f, 0.6500f};
inline constexpr float kHandleTravel = 0.1054f;

// The hand on the magazine FITTED from its own reload (magfit grip, g53_empty.bin 3.440 to 3.500 s, the seated one taken: every finger and the palm within 3 mm); a fist on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kG53Hold, .fingers = magposes::kG53Fingers, .button = true, .noKnock = true,
                                   .boltCatch = false, .leverSwing = kHandleSwing, .leverPivot = {kHandlePivot[0], kHandlePivot[1]},
                                   .leverNotch = kHandleNotch, .leverNotchAxis = {kNotchAxis[0], kNotchAxis[1]}, .leverNotchBack = kNotchBack};

}  // namespace g53rows
