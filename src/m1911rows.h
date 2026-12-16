// The M1911's rows (multiplayer: every US kit's default sidearm, "M1911 Tact."; measured live 2026-12-06, docs/research/m1911.md), in one place:
// skin.cpp holds the gun by them (its kHeldKinds row and its row in ClearRifleSpread's table) and tools/m1911test.cpp holds these very rows to the
// dumps they were read from (build\m1911live), so an edit here is an edit the test sees.
//
// Places are on the gun's frame bone (1): x to its left, y up, z to the muzzle, metres. Its body 9828/0 (0 the magazine, 1 the frame and grip, 2 the
// trigger, 3 the hammer, 4 the slide) and its depth pass 10380/10380 (the same five in the same order, and 5 for the magazine's top round 468/9912)
// share one index and one vertex buffer. The same skeleton as the campaign's train M9 (skin.cpp kPistolSeat, kPistolSlideHome): one rig for both.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "magposes.h"
#include "pistolposes.h"

namespace m1911rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 9828, kBodyStart = 0, kDepth = 10380;
inline constexpr int kFrameBone = 1, kMagBone = 0, kTriggerBone = 2, kHammerBone = 3, kSlideBone = 4;
// Its row in ClearRifleSpread's table (its own GunSwayData in Weapons/M1911/M1911, c3918bf9), and its collision shape's name (shaperecipes.h).
inline constexpr size_t kSpreadRow = 26;  // after the P90's (25), the original's last; skin.cpp asserts it is the table's last
inline constexpr const char* kShape = "m1911";
inline constexpr float kSpeed = 300.0f;  // its bullets' InitialSpeed (m/s), the same file

// Its iron sights: the rear blade at z 0.040 to 0.041 with its notch 2.7 mm wide (x -0.0015 to 0.0012), its floor at y 0.0650; the front post 1 mm
// wide at z 0.219 to 0.221, its top at y 0.0646. The line drops 0.4 mm over 17.8 cm: 0.14 degrees below z, y 0.0646 at the muzzle's z. No zoomed
// sample (the bench aims down no sights without a headset).
inline constexpr float kUp = 0.14f;
inline constexpr float kSights[3] = {0.0f, 0.0646f, 0.2284f};
// The barrel's crown, on the frame bone, 1.6 mm ahead of the slide's face: a ring round (0 0.052) at z 0.2284, 5.7 mm inside (an 11.4 mm bore: the
// .45's) and 7.5 mm outside. (The ring lower on the slide's face, round y 0.0316, is the recoil spring's plug in the bushing, not the bore.)
inline constexpr float kMuzzle[3] = {0.0f, 0.052f, 0.2284f};
// Its port where its shell effect is in its data (FX_ShellEjection_45cal at (-0.0072 0.0562 0.1083), turned 45 degrees about y): on the slide's right.
inline constexpr float kPort[3] = {-0.0072f, 0.0562f, 0.1083f};
// The game's palms at rest on it (the gloves 13755/15051 in the mod's convention, tools\allrec.ps1 -Palm's points; still to 1 mm over all 32 samples
// of the recording): its two-handed hold, the left hand cupped under the right at the grip.
inline constexpr float kRightPalm[3] = {-0.052f, -0.052f, -0.025f}, kLeftPalm[3] = {0.025f, -0.072f, 0.027f};
// Where its moving bones' origins rest on the frame (the trigger, the hammer cocked, the slide home: z -0.2996, the train M9's kPistolSlideHome).
inline constexpr float kTriggerAt[3] = {0.0f, 0.0840f, -0.0738f}, kSlideAt[3] = {0.0f, -0.0238f, -0.2996f};
// The magazine's seat: bone 0 on the frame, 16.0 degrees about x (the train M9's kPistolSeat: 0.96137, 0.27524), 15.3 cm up its origin's line.
inline constexpr float kMagAt[3] = {0.0f, 0.1534f, -0.0022f};
inline constexpr float kMagRake = 16.0f;  // degrees


// ---- Its magazine and slide by hand (handmag: the held guns' way, either hand; #79) ----
// The well's frame: the frame turned 15.97 degrees about x (the magazine's seat, kMagRake: asin 0.27514 from the dump's seat rows), so its y is the
// well's line. Every place below is on it (handmag.h wellTurn), measured from build\m1911live with the seat's turn (m1911test 8).
inline constexpr float kWellTurn = 0.27870f;  // radians
// The seated magazine on the well's frame: x -0.0071 to 0.0070, y -0.0806 to 0.0548 (13.5 cm), z 0.0316 to 0.0746; its top 5 mm at z 0.0409 to
// 0.0647. The grip's bottom over the well at y -0.0663: 1.4 cm of it (its floorplate) out of the grip, so its top leaves the well 12.1 cm down.
inline constexpr float kMagTop[3] = {0.0f, 0.0548f, 0.0528f}, kMagHook[3] = {0.0f, 0.0548f, 0.0647f};
inline constexpr float kMagMiddle[3] = {0.0f, -0.0129f, 0.0531f};
// Where the hand is taken as on the seated magazine (handmag.h grab: its middle within 9 cm of this): not the magazine's middle, 5.4 cm up inside the
// grip, but under the grip's bottom, between the carry's hand (its middle at y -0.094 z 0.069 here) and the floorplate pinch's (x 0.060, y -0.147,
// z 0.013: the palm well under the grip), 3.5 and 8.1 cm from it; on the gun's middle, the right's hold mirrored about it.
inline constexpr float kMagTake[3] = {0.0f, -0.100f, 0.040f};
// Its floorplate's middle, seated, on the well's frame: the hand pushing a fresh one in turns about it going over to the flat base (handmag.h base).
inline constexpr float kMagBase[3] = {0.0f, -0.0806f, 0.0531f};
inline constexpr float kMagMouth = -0.1211f;
// The magazine button on the frame's left behind the trigger guard (the frame's grip panel's edge at x 0.0155, its middle at y -0.005 z 0.040 on the
// frame); the slide stop's lever on the frame's left above the trigger (x 0.0144, y 0.030, z 0.080 on the frame: the raised strip the mesh has there),
// both on the well's frame here. The slide's rear serrations: the middle of its last 2 cm (285 vertices, (0.0012 0.0525 0.0311) on the frame).
inline constexpr float kMagButton[3] = {0.0155f, 0.0062f, 0.0398f}, kSlideStop[3] = {0.0144f, 0.0509f, 0.0687f}, kSlideRear[3] = {0.0012f, 0.0590f, 0.0155f};
// Its slide's travel: 45.6 mm along the frame's z, as it cycles when fired (build\survey\M1911_fire.bin, bone 4 from -299.6 to -345.2 mm on the
// frame, every shot alike; 2026-12-06). The game's empty reload draws it back 50.1 mm with no hand on it (an animation's overshoot, not the gun's
// stop) and never holds it open on the last shot; the real gun does, on the slide stop: where it locks is the train M9's gap short of the full
// travel (4.7 mm), the game giving none to measure.
inline constexpr float kSlideTravel = 0.0456f, kSlideLock = 0.0409f;
// The magazine in its own vertices' space (the dump's, bone 0), and its draws: its colour bone 0, its top round 468/9912 (its own palette's bone 0),
// the depth pass's bone 0 the magazine and 5 the round.
inline constexpr float kMagBoxMin[3] = {-0.0071f, -0.2275f, 0.0759f}, kMagBoxMax[3] = {0.0070f, -0.0922f, 0.1189f};
inline constexpr unsigned kRoundsCount = 468, kRoundsStart = 9912;
inline constexpr int kDepthMag = 0, kDepthRound = 5;
// Its magazine by hand: a button (B drops it free, as the M16's; the hand can draw it straight down the well too), nothing knocks it out (its well is
// deep and straight); the slide is the lever, racked from its rear; the slide stop is the bolt catch, the slide held open on it while dry. The hands
// fitted on it (magposes/m1911.h), the train M9's own (pistolposes.h): the carry G2, the index up its front; the slide S1, overhand on the rear
// serrations, the fingers over its right side; a fresh one pushed in going over to the flat base, then the push home. Every finger the M9's but
// G2's index, middle and thumb, opened a little round this deeper magazine. Its seated magazine, all but its floorplate inside the grip, is pinched by
// that between the thumb and the index until it's out, then eased into the carry (the M9 has no take of it by hand).
inline constexpr handmag::Gun kMag{.top = {kMagTop[0], kMagTop[1], kMagTop[2]}, .grab = {kMagTake[0], kMagTake[1], kMagTake[2]},
                                   .paddle = {kMagButton[0], kMagButton[1], kMagButton[2]}, .hook = {kMagHook[0], kMagHook[1], kMagHook[2]}, .mouth = kMagMouth,
                                   .lever = {kSlideRear[0], kSlideRear[1], kSlideRear[2]}, .leverTravel = kSlideTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM1911Hold, .fingers = magposes::kM1911Fingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kM1911SlideHold, .leverFingers = pistolposes::kSlide, .boltCatch = true, .release = {kSlideStop[0], kSlideStop[1], kSlideStop[2]},
                                   .wellTurn = kWellTurn, .leverLock = kSlideLock, .seatedHold = magposes::kM1911PinchHold, .seatedFingers = magposes::kM1911PinchFingers,
                                   .flatHold = magposes::kM1911FlatHold, .flatFingers = pistolposes::kFlat, .pushHold = magposes::kM1911PushHold,
                                   .pushFingers = pistolposes::kSeated, .base = {kMagBase[0], kMagBase[1], kMagBase[2]}};

}  // namespace m1911rows
