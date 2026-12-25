// The A-91's rows (Weapons/A91/A91: the engineer's bullpup carbine; measured live 2026-12-20 on our server, build\a91live: weapon.txt "dumpown 21522 0"
// and "dumpown 22818 22818" with it in hand, "allrec" over the game's own reloads: a91_partial.bin, a reload with a round left, and a91_empty.bin, the
// last round fired), in one place: skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only: the campaign never draws it) and
// tools/a91test.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on the gun's frame bone (2, in both passes): x to its left, y up, z to the muzzle, metres. A bullpup with an AK's curved magazine (z 0.132
// to 0.244) behind its pistol grip and an AK's paddle behind that. Its body 21522/0: 0 the trigger, 1 the charging handle with its carrier (the knob on
// the left, x 0.020 to 0.036 at z 0.370 to 0.387; the carrier z 0.237 to 0.411), 2 the frame, 3 the magazine. Its depth pass 22818/22818 has the same
// four, then 4 the top round.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/a91.h"
#include "magposes/a91_lever.h"
}  // namespace magposes

namespace a91rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 21522, kBodyStart = 0, kDepth = 22818, kDepthStart = 22818;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kHandleBone = 1, kMagBone = 3, kDepthRound = 4;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata: tools/recoil/stances.tsv, its jumping 7 and sprinting 3; its vaults 2.5, read
// in the client's memory: not its base), at its bullets' 420 m/s: the P90's and the SCAR-H's speed, which IsBulletSpeed has never had, so shotplace.h takes 420 while
// this row is in hand as it does the P90's (skin.cpp's two writes). Its name in the held guns' (gunprofile.h kNames "a91"); its collision shape made
// on the player's PC once it's held (shapemake.h), its loose body in gunbodies.h (gunbodyfit, from build\a91live).
inline constexpr size_t kSpreadRow = 30;  // after the L85A2's (29): skin.cpp asserts it is the table's last
inline constexpr float kSpeed = 420.0f;
inline constexpr const char* kShape = "a91";

// Its sights: the learner's line along its top (y 0.0869) at the muzzle's z, level.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0869f, 0.6538f};
// Its muzzle: the frame's furthest vertices (z 0.6538), the bore's middle (the learner's: y 0.0031).
inline constexpr float kMuzzle[3] = {0.0f, 0.0031f, 0.6538f};
// Its ejection port: DERIVED, on the receiver's right over the magazine as the other bullpups' (the real A-91 throws its cases forward along its right
// side; its shell effect's place in its data not read yet).
inline constexpr float kPort[3] = {-0.017f, 0.030f, 0.190f};
// The game's palms on it, as the learner read them on the bench (2026-12-20, heldguns.txt's row for body 21522).
inline constexpr float kRightPalm[3] = {-0.0252f, -0.1021f, 0.2430f}, kLeftPalm[3] = {-0.0046f, -0.0970f, 0.4368f};

// ---- Its magazine and handle by hand (handmag; #72, #73) ----
// MEASURED: the magazine's seat, its bone on the frame in every still frame of both recordings: (0 0.0798 0.0970), unturned. Seated on the frame it is
// x -0.0134 to 0.0141, y -0.2030 to -0.0013 (its lips' top), z 0.1322 to 0.2439, an AK's curve forward; in its own vertices' space (its seat taken off)
// below.
inline constexpr float kSeat[3] = {0.0f, 0.0798f, 0.0970f};
inline constexpr float kBoxMin[3] = {-0.0134f, -0.2828f, 0.0352f}, kBoxMax[3] = {0.0141f, -0.0811f, 0.1469f};
// Its top's middle (its lips', z 0.1365 to 0.186), the middle of what hangs below the well (magfit's "middle below the well": y -0.116, z 0.188; it leans
// 17 degrees forward there), its top's front corner: the hook it rocks about (a91test 3 measures it).
inline constexpr float kTop[3] = {0.0f, -0.0013f, 0.162f};
inline constexpr float kGrab[3] = {0.0f, -0.116f, 0.188f};
inline constexpr float kHook[3] = {0.0f, -0.0013f, 0.186f};
// Its back edge, seated, {y, z} on the frame at its top, its middle and its bottom (the magazine's vertices within 4 mm of each height: z 0.139 at its
// top, 0.1446 at y -0.08, 0.1775 at its bottom; y -0.10 has no vertex of its back): what a fresh one knocks it out by, as the AKs'.
inline constexpr float kBack[3][2] = {{-0.0013f, 0.1365f}, {-0.080f, 0.1446f}, {-0.200f, 0.1775f}};
// The well's lowest lip round it, -0.0695 (the frame's walls beside the magazine, within 1 cm of its back and front: the stock's front behind it, at
// z 0.12 to 0.13; a91test 3): its top leaves the well 6.8 cm down (the mouth).
inline constexpr float kLowestLip = -0.0695f;
inline constexpr float kMouth = kLowestLip + 0.0013f;
// MEASURED, the way the game's own reloads take it: pulled down and forward along its curve, turned up to 5.7 degrees (a91_partial.bin 4.16 to 4.28
// s); the fresh one brought in turned 4.5 degrees, bottom forward, about its front (5.31 to 5.41 s), then straight up the last 5 cm, home at 5.50: its
// rock in. The AKs' rows rock 25 degrees by their own reloads; this one's barely rocks.
inline constexpr float kRockIn = 4.5f * 3.14159265f / 180.0f;
// DERIVED from the real gun (the AK's: a paddle behind the magazine, here under the stock's front, behind the well): no button, no hold-open (gunfacts.h
// "A-91": rocked in, a paddle).
inline constexpr float kRelease[3] = {0.0f, -0.040f, 0.128f};
// Its charging handle: the knob on the left (the handle bone's part out of the body: x 0.020 to 0.036, y 0.022 to 0.035, z 0.370 to 0.387), drawn
// straight back. MEASURED, every frame: the last shot's cycle took it 8.1 cm back and home (a91_empty.bin 3.70 to 3.80 s); then, the empty reload done,
// the game's hand drew it 10.74 cm back, held it 50 ms and let it go (6.34 to 6.58 s): no hold-open, so it's charged. The tactical reload never
// moves it. (The game's hand on it there could be fitted, magfit's lever modes: a fist for now.)
inline constexpr float kKnob[3] = {0.028f, 0.028f, 0.378f};
inline constexpr float kHandleTravel = 0.107f;
// A bullpup's take (as the L85A2's, handmag::Gun grabForward): the fitted hand's middle is 6.7 cm forward of the grab, past the rifle handguard's
// 4.5 cm; this gun's handguard is 25 cm ahead (its left palm at z 0.437).
inline constexpr float kGrabForward = 0.080f;

// Every place above. The hand on the magazine FITTED from the L85A2's take (magposes/a91.h: the palm 8.3 mm off it, every finger within 1.5 mm); on the
// handle a fitted hand (a91_lever.h). A paddle gun: rocked out about its hook by hand, a fresh one can
// knock it out by its back edge, and comes in rocked 4.5 degrees.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kA91Hold, .fingers = magposes::kA91Fingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kA91LeverHold, .leverFingers = magposes::kA91LeverFingers, .boltCatch = false, .grabForward = kGrabForward, .leverUnderFist = true};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold == magposes::kA91LeverHold && kMag.way == nullptr && !kMag.button && kMag.rockIn > 0.0f,
              "the A-91: its magazine's hand fitted, a fitted hand on its handle, rocked in by a paddle");

}  // namespace a91rows
