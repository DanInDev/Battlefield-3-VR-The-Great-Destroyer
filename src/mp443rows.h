// The MP-443's rows (multiplayer; measured live 2026-12-18 from its dump, build\\mp443live: weapon.txt "dumpown 8265 0" with it in hand on our server),
// as the M9's (m9rows.h): skin.cpp holds the gun by them (its kHeldKinds row, together mode only) and tools/m9test.cpp holds them to its dump.
//
// Places are on its frame bone (4): x to its left, y up, z to the muzzle, metres. Its body 8265/0 (0 the magazine, 1 the hammer, 2 the trigger, 3 the slide, 4 the frame and grip) and its depth pass
// 8565/8565. The M1911's rig: its trigger at (0 0.0841 -0.0738) and its slide home at (0
// -0.0238 -0.2996) as the M1911's and the M9's; its magazine's seat (0 0.1140 -0.0273), the same 16 degrees.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "m1911rows.h"
#include "magposes.h"
#include "pistolposes.h"

namespace mp443rows {

inline constexpr unsigned kBody = 8265, kBodyStart = 0, kDepth = 8565;
inline constexpr int kFrameBone = 4, kMagBone = 0, kSlideBone = 3;
// Its scatter row the M1911's (its own GunSwayData not read yet); its name in gunprofile.h kNames, its loose body in gunbodies.h (gunbodyfit's).
inline constexpr size_t kSpreadRow = m1911rows::kSpreadRow;
inline constexpr const char* kShape = "mp443";

// Its sights: the slide's top at its front 0.0689 and its rear 0.0689: a level line, at the muzzle's z.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0689f, 0.2034f};
// The bore at the slide's face: its height not told apart in the mesh's front (vertices y 0.0306 to 0.0604), taken where the M1911's and the M9's
// measured bores sit on their slides (0.67 and 0.71 of the slide's height: 0.69 here).
inline constexpr float kMuzzle[3] = {0.0f, 0.0554f, 0.2034f};
// Its port on the slide's right, as the M1911's on its slide (1 cm under its top, 0.42 of its length from its rear): its shell effect not read yet.
inline constexpr float kPort[3] = {-0.0072f, 0.0584f, 0.0844f};
// The game's palms on it, as the learner read them on the bench (heldguns.txt, 2026-12-18).
inline constexpr float kRightPalm[3] = {-0.0603f, -0.0524f, -0.0310f}, kLeftPalm[3] = {0.0155f, -0.0626f, 0.0269f};
inline constexpr float kMagAt[3] = {0.0f, 0.1140f, -0.0273f};

// ---- Its magazine and slide by hand: the M1911's way on its own places (the same 16-degree well) ----
inline constexpr float kWellTurn = m1911rows::kWellTurn;
// The seated magazine on the well's frame: x -0.0130 to 0.0135, y -0.0794 to 0.0655, z 0.0315 to 0.0810. The grip's bottom over the well at -0.0675 (the
// M1911's measure: 0.8 cm above the grip's lowest vertex, -0.0757).
inline constexpr float kMagTop[3] = {0.0f, 0.0655f, 0.0563f}, kMagHook[3] = {0.0f, 0.0655f, 0.0711f};
inline constexpr float kMagMiddle[3] = {0.0f, -0.0069f, 0.0563f};
inline constexpr float kMagTake[3] = {0.0f, -0.0988f, 0.0432f};
inline constexpr float kMagBase[3] = {0.0f, -0.0794f, 0.0563f};
inline constexpr float kMagMouth = -0.1330f;
// The magazine button behind the trigger guard, the slide stop above the trigger, the slide's rear serrations: the M1911's places on its frame (the same rig).
inline constexpr float kMagButton[3] = {0.0165f, 0.0062f, 0.0398f}, kSlideStop[3] = {0.0165f, 0.0509f, 0.0687f}, kSlideRear[3] = {0.0012f, 0.0555f, -0.0072f};
inline constexpr float kSlideTravel = m1911rows::kSlideTravel, kSlideLock = m1911rows::kSlideLock;
// The magazine in its own vertices' space (bone 0), from the dump through its seat; no draw of its top round.
inline constexpr float kMagBoxMin[3] = {-0.0130f, -0.1814f, 0.0891f}, kMagBoxMax[3] = {0.0135f, -0.0365f, 0.1387f};
inline constexpr int kDepthMag = 0;
inline constexpr handmag::Gun kMag{.top = {kMagTop[0], kMagTop[1], kMagTop[2]}, .grab = {kMagTake[0], kMagTake[1], kMagTake[2]},
                                   .paddle = {kMagButton[0], kMagButton[1], kMagButton[2]}, .hook = {kMagHook[0], kMagHook[1], kMagHook[2]}, .mouth = kMagMouth,
                                   .lever = {kSlideRear[0], kSlideRear[1], kSlideRear[2]}, .leverTravel = kSlideTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM1911Hold, .fingers = magposes::kM1911Fingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kM1911SlideHold, .leverFingers = pistolposes::kSlide, .boltCatch = true, .release = {kSlideStop[0], kSlideStop[1], kSlideStop[2]},
                                   .wellTurn = kWellTurn, .leverLock = kSlideLock, .seatedHold = magposes::kM1911PinchHold, .seatedFingers = magposes::kM1911PinchFingers,
                                   .flatHold = magposes::kM1911FlatHold, .flatFingers = pistolposes::kFlat, .pushHold = magposes::kM1911PushHold,
                                   .pushFingers = pistolposes::kSeated, .base = {kMagBase[0], kMagBase[1], kMagBase[2]}};

}  // namespace mp443rows
