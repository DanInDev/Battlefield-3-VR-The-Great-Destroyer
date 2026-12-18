// The Glock 18's rows (multiplayer; measured live 2026-12-18 from its dump, build\\glock18live: weapon.txt "dumpown 9144 0" with it in hand on our server),
// as the M9's (m9rows.h): skin.cpp holds the gun by them (its kHeldKinds row, together mode only) and tools/m9test.cpp holds them to its dump.
//
// Places are on its frame bone (0): x to its left, y up, z to the muzzle, metres. Its body 9144/0 (0 the frame and grip, 1 the magazine, 2 the trigger, 3 the slide: no hammer, a striker) and its depth pass
// 9180/9180. A cousin of the M1911's rig: its slide home at z -0.2996 as theirs (1.0 cm lower: y
// -0.0320), its magazine's seat (0 0.1367 -0.0393) at the same 16 degrees, its trigger 1.7 cm lower and 1.3 cm further back (0 0.0670 -0.0870).

#pragma once

#include <cstddef>

#include "handmag.h"
#include "m1911rows.h"
#include "magposes.h"
#include "pistolposes.h"

namespace glock18rows {

inline constexpr unsigned kBody = 9144, kBodyStart = 0, kDepth = 9180;
inline constexpr int kFrameBone = 0, kMagBone = 1, kSlideBone = 3;
// Its scatter row the M1911's (its own GunSwayData not read yet); its name in gunprofile.h kNames, its loose body in gunbodies.h (gunbodyfit's).
inline constexpr size_t kSpreadRow = m1911rows::kSpreadRow;
inline constexpr const char* kShape = "glock18";

// Its sights: the slide's top at its front 0.0575 and its rear 0.0578: a level line, at the muzzle's z.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0578f, 0.1975f};
// The bore at the slide's face: its height not told apart in the mesh's front (vertices y 0.0142 to 0.0490), taken where the M1911's and the M9's
// measured bores sit on their slides (0.67 and 0.71 of the slide's height: 0.69 here).
inline constexpr float kMuzzle[3] = {0.0f, 0.0453f, 0.1975f};
// Its port on the slide's right, as the M1911's on its slide (1 cm under its top, 0.42 of its length from its rear): its shell effect not read yet.
inline constexpr float kPort[3] = {-0.0072f, 0.0473f, 0.0828f};
// The game's palms on it, as the learner read them on the bench (heldguns.txt, 2026-12-18).
inline constexpr float kRightPalm[3] = {-0.0603f, -0.0562f, -0.0311f}, kLeftPalm[3] = {0.0153f, -0.0665f, 0.0270f};
inline constexpr float kMagAt[3] = {0.0f, 0.1367f, -0.0393f};

// ---- Its magazine and slide by hand: the M1911's way on its own places (the same 16-degree well) ----
inline constexpr float kWellTurn = m1911rows::kWellTurn;
// The seated magazine on the well's frame: x -0.0117 to 0.0117, y -0.0835 to 0.0283, z -0.0078 to 0.0446. The grip's bottom over the well at -0.0820 (the
// M1911's measure: 0.8 cm above the grip's lowest vertex, -0.0902).
inline constexpr float kMagTop[3] = {0.0f, 0.0283f, 0.0184f}, kMagHook[3] = {0.0f, 0.0283f, 0.0347f};
inline constexpr float kMagMiddle[3] = {0.0f, -0.0276f, 0.0184f};
inline constexpr float kMagTake[3] = {0.0f, -0.1029f, 0.0053f};
inline constexpr float kMagBase[3] = {0.0f, -0.0835f, 0.0184f};
inline constexpr float kMagMouth = -0.1103f;
// The magazine button behind the trigger guard, the slide stop above the trigger, the slide's rear serrations: the M1911's places on its frame moved with its trigger (1.7 cm down, 1.3 cm back on the frame).
inline constexpr float kMagButton[3] = {0.0166f, -0.0138f, 0.0319f}, kSlideStop[3] = {0.0166f, 0.0308f, 0.0606f}, kSlideRear[3] = {0.0012f, 0.0452f, -0.0028f};
inline constexpr float kSlideTravel = m1911rows::kSlideTravel, kSlideLock = m1911rows::kSlideLock;
// The magazine in its own vertices' space (bone 1), from the dump through its seat; no draw of its top round.
inline constexpr float kMagBoxMin[3] = {-0.0117f, -0.2041f, 0.0676f}, kMagBoxMax[3] = {0.0117f, -0.0923f, 0.1200f};
inline constexpr int kDepthMag = 1;
inline constexpr handmag::Gun kMag{.top = {kMagTop[0], kMagTop[1], kMagTop[2]}, .grab = {kMagTake[0], kMagTake[1], kMagTake[2]},
                                   .paddle = {kMagButton[0], kMagButton[1], kMagButton[2]}, .hook = {kMagHook[0], kMagHook[1], kMagHook[2]}, .mouth = kMagMouth,
                                   .lever = {kSlideRear[0], kSlideRear[1], kSlideRear[2]}, .leverTravel = kSlideTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM1911Hold, .fingers = magposes::kM1911Fingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kM1911SlideHold, .leverFingers = pistolposes::kSlide, .boltCatch = true, .release = {kSlideStop[0], kSlideStop[1], kSlideStop[2]},
                                   .wellTurn = kWellTurn, .leverLock = kSlideLock, .seatedHold = magposes::kM1911PinchHold, .seatedFingers = magposes::kM1911PinchFingers,
                                   .flatHold = magposes::kM1911FlatHold, .flatFingers = pistolposes::kFlat, .pushHold = magposes::kM1911PushHold,
                                   .pushFingers = pistolposes::kSeated, .base = {kMagBase[0], kMagBase[1], kMagBase[2]}};

}  // namespace glock18rows
