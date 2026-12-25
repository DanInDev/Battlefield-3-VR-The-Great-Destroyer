// The L85A2's rows (Weapons/XP1_L85A2/L85A2: Back to Karkand's bullpup rifle; measured live 2026-12-20 on our server, build\l85live: weapon.txt
// "dumpown 18435 0" and "dumpown 19119 19119" with it in hand, "allrec" over the game's own reloads: l85_partial.bin, a reload with a round left, and
// l85_empty.bin, the last round fired, then the reload), in one place: skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only:
// the campaign never draws it) and tools/l85a2test.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on the gun's frame bone (3, in both passes): x to its left, y up, z to the muzzle, metres. A bullpup: its magazine (z 0.138 to 0.220) is
// behind its pistol grip, under the shooter's cheek. Its body 18435/0: 0 the trigger (z 0.347 to 0.368, in front of the grip), 1 the charging handle
// (on the receiver's right over the magazine: x -0.0277 to -0.0060, z 0.181 to 0.196), 2 the magazine, 3 the frame. Its depth pass 19119/19119 has the
// same four, then 4 the top round.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/l85a2.h"
#include "magposes/l85a2_lever.h"
}  // namespace magposes

namespace l85a2rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 18435, kBodyStart = 0, kDepth = 19119, kDepthStart = 19119;
inline constexpr int kFrameBone = 3, kTriggerBone = 0, kHandleBone = 1, kMagBone = 2, kDepthRound = 4;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata: tools/recoil/stances.tsv, its jumping 7 and sprinting 4; its vaults 2.5, read
// in the client's memory: not its base, as the ACR's and M27's were), at its bullets' 600 m/s (IsBulletSpeed has it). Its name in the held guns' (gunprofile.h kNames "l85a2"); its collision shape
// made on the player's PC once it's held (shapemake.h), its loose body in gunbodies.h (gunbodyfit, from build\l85live).
inline constexpr size_t kSpreadRow = 29;  // after the M27's (28): skin.cpp asserts it is the table's last
inline constexpr const char* kShape = "l85a2";

// Its sights: the learner's line along the rail's top (y 0.050) at the muzzle's z, level (its SUSAT and irons are attachments).
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.050f, 0.7354f};
// Its muzzle: the frame's furthest vertices (z 0.7354), the bore's middle (the learner's: y 0.0132).
inline constexpr float kMuzzle[3] = {0.0f, 0.0132f, 0.7354f};
// Its ejection port, on the receiver's right over the magazine, behind the handle's slot; its shell effect's place in its data not read yet.
inline constexpr float kPort[3] = {-0.016f, 0.025f, 0.160f};
// The game's palms on it, as the learner read them on the bench (2026-12-20, heldguns.txt's row for body 18435).
inline constexpr float kRightPalm[3] = {-0.0420f, -0.0917f, 0.2371f}, kLeftPalm[3] = {0.0078f, -0.0612f, 0.4456f};

// ---- Its magazine and handle by hand (handmag; #72, #73) ----
// MEASURED: the magazine's seat, its bone on the frame in every still frame of both recordings: (0 0.0816 0.0944), unturned. Seated on the frame it is
// x -0.0119 to 0.0122, y -0.1957 to -0.0097 (its lips' top), z 0.1383 to 0.2200: a 30-round box curved forward; in its own vertices' space (its seat
// taken off) below. The game's hand pulls it down and swings it away fast (l85_partial.bin 4.09 to 4.25 s); the fresh one comes up and waits 6 cm under
// the well (5.13 to 5.25 s) before it's pushed home (5.33).
inline constexpr float kSeat[3] = {0.0f, 0.0816f, 0.0944f};
inline constexpr float kBoxMin[3] = {-0.0119f, -0.2773f, 0.0439f}, kBoxMax[3] = {0.0122f, -0.0913f, 0.1256f};
// Its top's middle (its lips', z 0.138 to 0.201), the middle of what hangs below the well (magfit's "middle below the well": y -0.131, z 0.177), its
// top's front corner (l85a2test 3).
inline constexpr float kTop[3] = {0.0f, -0.0097f, 0.170f};
inline constexpr float kGrab[3] = {0.0f, -0.131f, 0.177f};
inline constexpr float kHook[3] = {0.0f, -0.0097f, 0.201f};
// The well's lowest lip round it, -0.067 (the frame's walls beside the magazine, within 1 cm of its back and front: l85a2test 3): its top leaves the
// well 5.7 cm down (the mouth). The game yanks it: turned up to 2 degrees while its top is still in the well (l85a2test 4), where the M27's and
// ACR's slide out under 1.
inline constexpr float kLowestLip = -0.067f;
inline constexpr float kMouth = kLowestLip + 0.0097f;
// DERIVED from the real gun (the SA80's: the magazine catch a button on the body's left over the magazine's front, the bolt release above it): the
// body is 1.7 cm wide of the middle there (x 0.0172 at z 0.20). Right-handed only, as the real one (gunfacts.h).
inline constexpr float kRelease[3] = {0.018f, -0.030f, 0.212f};
inline constexpr bool kButton = true;
// Its bolt holds open on an empty magazine (the SA80's; gunfacts.h "L85A2", a catch). DERIVED: the bolt release button on the body's left above the
// magazine catch.
inline constexpr float kBoltRelease[3] = {0.019f, 0.000f, 0.215f};
// Its charging handle: on the receiver's right over the magazine (the handle bone's part out of the body: x -0.0277 to -0.016, y 0.018 to 0.050, z
// 0.180 to 0.196), drawn straight back. MEASURED: it rides the carrier; on the shot that fired the last round it went 9.29 cm back and home in 95 ms
// (l85_empty.bin 3.719 to 3.813 s, every frame: a 31 ms step saw only 7.5 cm of it); neither reload moves it.
inline constexpr float kKnob[3] = {-0.024f, 0.034f, 0.188f};
inline constexpr float kHandleTravel = 0.093f;
// A bullpup's take: the fitted hand's middle is 6.1 cm forward of the grab (it closes round the magazine from in front), past the 4.5 cm where a
// rifle's handguard starts; this gun's handguard is 27 cm ahead (its left palm at z 0.446), the right hand's pistol grip between (handmag::Gun
// grabForward).
inline constexpr float kGrabForward = 0.075f;

// Every place above. The hand on the magazine FITTED from its own recorded reload (magposes/l85a2.h: the game's hand taking the seated one from in
// front, l85_partial.bin 3.990 to 4.090 s, magfit grip: the palm 6.6 mm off it, every finger within 2 mm). A grip fit on the fresh one coming up left
// the palm 14 to 16 mm off, and the game's own pose there (vanilla) holds its thumb and index a centimetre inside the box. On the handle a fitted hand
// (l85a2_lever.h). A button gun: the magazine drops, the hand takes it straight down the well; nothing
// knocks it out.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kL85a2Hold, .fingers = magposes::kL85a2Fingers, .button = kButton, .noKnock = false,
                                   .leverHold = magposes::kL85a2LeverHold, .leverFingers = magposes::kL85a2LeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]},
                                   .grabForward = kGrabForward, .leverUnderFist = true};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold == magposes::kL85a2LeverHold && kMag.way == nullptr && kMag.rockIn == 0.0f,
              "the L85A2: its magazine's hand fitted from its own reload, a fitted hand on its handle, straight down the well");

}  // namespace l85a2rows
