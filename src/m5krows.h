// The M5K's rows (Weapons/XP2_MP5K/MP5K: HK's short MP5, its magazine a mesh of its own; dumped and recorded live on our server 2026-12-23, build\m5klive: its meshes with
// it in hand, "allrec" over the game's own two reloads, m5k_empty.bin and m5k_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/ownmagtest.cpp holds these rows to its dump and its recordings (its notch tools/boxmagtest.cpp), skipping without them.
//
// Places are on its frame bone (1): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/m5k.h"
}  // namespace magposes

namespace m5krows {

// Its draws (index count, start) and their bones: the body and its depth pass have the same three, and no magazine.
inline constexpr unsigned kBody = 17373, kBodyStart = 0, kDepth = 18333, kDepthStart = 18333;
inline constexpr int kFrameBone = 1, kTriggerBone = 2, kHandleBone = 0;
// The magazine, a mesh of its own (NoSecondaryAccessory's): its rounds first in its buffer, each part on its own bone 0, its depth pass on one bone.
inline constexpr unsigned kMagCount = 390, kMagStart = 237, kRoundsCount = 237, kRoundsStart = 0, kMagDepthCount = 627, kMagDepthStart = 627;
inline constexpr int kMagBone = 0, kRoundsBone = 0, kDepthMagBone = 0, kDepthRoundsBone = -1;
inline constexpr float kWellTurn = 0.0f;
// How far its handle is turned up in its notch, about what (x, y), and how far back it rests there.
inline constexpr float kHandleNotch = 0.6545f, kNotchAxis[2] = {0.0001f, 0.0868f}, kNotchBack = 0.0533f;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 380 m/s. Its two vaults aren't in it: 2.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 55;
inline constexpr float kSpeed = 380.0f;
inline constexpr const char* kShape = "m5k";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1084f, 0.5762f};
inline constexpr float kMuzzle[3] = {0.0004f, 0.0592f, 0.5762f};
inline constexpr float kPort[3] = {-0.0170f, 0.0600f, 0.4000f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0436f, -0.0552f, 0.2400f}, kLeftPalm[3] = {0.0294f, -0.0077f, 0.5199f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: out tipped 11 degrees forward; the fresh one straight for its last 4 cm.
inline constexpr float kSeat[3] = {0.0008f, 0.1101f, 0.3501f};
inline constexpr float kBoxMin[3] = {-0.0106f, -0.1884f, 0.0751f}, kBoxMax[3] = {0.0097f, -0.0927f, 0.1277f};
inline constexpr float kTop[3] = {0.0000f, 0.0174f, 0.4410f};
inline constexpr float kGrab[3] = {0.0000f, -0.0420f, 0.4520f};
inline constexpr float kHook[3] = {0.0000f, 0.0174f, 0.4565f};
inline constexpr float kLowestLip = -0.0050f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, the button on the right behind the well. No hold-open: the handle in its notch does that by hand.
inline constexpr float kRelease[3] = {-0.0150f, -0.0150f, 0.4150f};
// Its charging handle: on the left over the barrel; its own reload draws it 5.33 cm back (m5k_empty.bin 2.77 to 2.95 s) and turns it up 37.5 degrees into its notch (3.00 to 3.06 s) till the fresh magazine is in.
inline constexpr float kKnob[3] = {0.0185f, 0.0881f, 0.5263f};
inline constexpr float kHandleTravel = 0.0533f;

// Its back edge, seated, {y, z} at its top, middle and bottom.
inline constexpr float kBack[3][2] = {{0.0073f, 0.4263f}, {-0.0212f, 0.4301f}, {-0.0550f, 0.4368f}};

// The hand on the magazine FITTED from its own reload (magfit grip, m5k_partial.bin 3.800 to 3.860 s: the palm and every finger within 1.5 mm); a fist on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM5kHold, .fingers = magposes::kM5kFingers, .button = true, .noKnock = true,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .boltCatch = false, .leverNotch = kHandleNotch, .leverNotchAxis = {kNotchAxis[0], kNotchAxis[1]}, .leverNotchBack = kNotchBack};

// ---- Its Extended Mag's (#78, 2026-12-25; build\extlive, "dumpown" with it on the gun on our server) ----
// Thirty rounds: the same top and, within 2 mm, the same bend, 7.5 cm longer. The same hand holds it.
inline constexpr unsigned kExtMagCount = 558, kExtMagStart = 333, kExtDepthCount = 891, kExtDepthStart = 891;  // (its rounds 237/0, the regular one's)
inline constexpr unsigned kExtClampCount = 96, kExtClampStart = 237;  // a band round it, a draw of its own on the magazine's bone
inline constexpr int kExtDepthMagBone = 0, kExtDepthRoundsBone = -1;
inline constexpr float kExtBoxMin[3] = {-0.0106f, -0.2632f, 0.0751f}, kExtBoxMax[3] = {0.0097f, -0.0927f, 0.1626f};
inline constexpr handmag::Gun kExtMag = [] {
    handmag::Gun g = kMag;
    g.longer = kBoxMin[1] - kExtBoxMin[1];
    return g;
}();

}  // namespace m5krows
