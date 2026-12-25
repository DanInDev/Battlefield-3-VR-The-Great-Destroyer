// The ACR's rows (multiplayer's ACW-R, Weapons/XP2_ACR/ACR: Close Quarters' carbine; measured live 2026-12-20 on our server, build\acrlive: weapon.txt
// "dumpown 14619 0" and "dumpown 15108 15108" with it in hand, "allrec" over the game's own reloads: acr_partial.bin, a reload with a round left, and
// acr_empty.bin, the last round fired), in one place: skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only: the campaign
// never draws it) and tools/acrtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on the gun's frame bone (3, in both passes): x to its left, y up, z to the muzzle, metres. Its body 14619/0: 0 the trigger, 1 the charging
// handle with the bolt carrier (the knob on the receiver's left, forward, at z 0.540 to 0.557; the carrier's block inside the receiver, z 0.35 to 0.44),
// 2 the magazine, 3 the frame. Its depth pass 15108/15108 has the same four, then 4 the top round. Two draws of its own lie between them in the buffer,
// 321/14619 and 168/14940, each on the frame bone (the rail's covers and the receiver's inside: no round, nothing that moves).

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/acr.h"
#include "magposes/acr_lever.h"
}  // namespace magposes

namespace acrrows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 14619, kBodyStart = 0, kDepth = 15108, kDepthStart = 15108;
inline constexpr int kFrameBone = 3, kTriggerBone = 0, kHandleBone = 1, kMagBone = 2, kDepthRound = 4;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata: tools/recoil/stances.tsv, its jumping 7 and sprinting 5; its vaults its base, as every
// census row's), at its bullets' 500 m/s (the G36C's too: IsBulletSpeed has it). Its name in the held guns' (gunprofile.h kNames
// "acr"); its collision shape made on the player's PC once it's held (shapemake.h), its loose body in gunbodies.h (gunbodyfit, from build\acrlive).
inline constexpr size_t kSpreadRow = 27;  // after multiplayer's M1911's (26): skin.cpp asserts it is the table's last
inline constexpr const char* kShape = "acr";

// Its sights: a flat top with no irons drawn (its optics are attachments): the learner's line along the rail's top (y 0.0570) at the muzzle's z, level.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0570f, 0.9072f};
// Its muzzle: the frame's furthest vertices (z 0.9072), the bore's middle (the learner's: y 0.0112).
inline constexpr float kMuzzle[3] = {0.0f, 0.0112f, 0.9072f};
// Its ejection port, on the receiver's right above the well (the mesh's open side, x -0.0157, y 0.010 to 0.032 at z 0.40 to 0.46): its shell effect's
// place in its data not read yet.
inline constexpr float kPort[3] = {-0.0157f, 0.025f, 0.430f};
// The game's palms on it, as the learner read them on the bench (2026-12-20, heldguns.txt's row for body 14619).
inline constexpr float kRightPalm[3] = {-0.0583f, -0.1233f, 0.2197f}, kLeftPalm[3] = {0.0130f, -0.0446f, 0.5735f};

// ---- Its magazine and handle by hand (handmag; #72, #74) ----
// MEASURED: the magazine's seat, its bone on the frame in every still frame of both recordings: (0 0.0929 0.3023), unturned. Seated on the frame it is
// x -0.0131 to 0.0130, y -0.1851 to 0.0063 (its lips' top), z 0.3768 to 0.4643, curved forward; in its own vertices' space (its seat taken off) below.
inline constexpr float kSeat[3] = {0.0f, 0.0929f, 0.3023f};
inline constexpr float kBoxMin[3] = {-0.0131f, -0.2780f, 0.0745f}, kBoxMax[3] = {0.0130f, -0.0866f, 0.1620f};
// Its top's middle (its lips'), the middle of what hangs below the well (magfit's "middle below the well": y -0.121, z 0.419), its front top corner.
inline constexpr float kTop[3] = {0.0f, 0.0063f, 0.420f};
inline constexpr float kGrab[3] = {0.0f, -0.121f, 0.419f};
inline constexpr float kHook[3] = {0.0f, 0.0063f, 0.4643f};
// The well's lowest lip round it, -0.057 (the frame's walls at z 0.44, x +-0.0157): its top leaves the well 6.4 cm down (the mouth). MEASURED, the way
// the game's own reloads take it: straight down the well, unturned to 0.3 degrees till its top is out (acr_partial.bin 4.843 to 5.031 s; acr_empty.bin
// 3.95 to 4.05), then away to the left and turned; the fresh one up the same way, home at 6.093 (5.000 in the empty reload).
inline constexpr float kLowestLip = -0.057f;
inline constexpr float kMouth = -0.064f;
// DERIVED from the real gun (Magpul's ACR: an ambidextrous paddle release ahead of the trigger guard, under the well's back): the paddle at the well's
// back under the receiver (the frame's lowest there, y -0.069 at z 0.36 to 0.37, is the guard's front).
inline constexpr float kRelease[3] = {0.0f, -0.050f, 0.368f};
inline constexpr bool kButton = true;
// Its bolt holds open on an empty magazine (the real ACR's; the class issue's row: gunfacts.h "ACW-R", a catch). DERIVED: its bolt release on the
// receiver's left over the well's back, where the left thumb reaches from the magazine (the mesh has no part of its own for it; the SCAR-H's place on
// this receiver: 2.1 cm out, 1 cm up, at the well's back wall).
inline constexpr float kBoltRelease[3] = {0.0175f, 0.010f, 0.372f};
// Its charging handle: the knob on the receiver's left, forward (the handle bone's vertices outside the receiver: x 0.0247 to 0.0293, y 0.0421 to
// 0.0482, z 0.540 to 0.557), drawn straight back. The game never moves it: neither of its reloads draws the handle (the bone is still in both
// recordings to 0.01 mm), the bolt home by the release. Its travel DERIVED: the 5.56 carrier's stroke of the AR family the ACR's bolt is (9.5 cm),
// till a recording of its fire moves the bone (the bench's clicks fire nothing with no headset: no shot in acr_fire.bin).
inline constexpr float kKnob[3] = {0.027f, 0.045f, 0.548f};
inline constexpr float kHandleTravel = 0.095f;

// Every place above. The hand on the magazine FITTED from its own recorded reload (magposes/acr.h: the game's hand bringing the fresh one up the well,
// acr_partial.bin 5.600 to 5.800 s, magfit grip: the palm 2.0 mm off it, every finger within 5 mm); on the knob a fitted hand (acr_lever.h)
//. A button gun: X drops the magazine, the hand takes it straight down the well; nothing knocks it out (no back
// edge given, as the M4A1's).
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kAcrHold, .fingers = magposes::kAcrFingers, .button = kButton, .noKnock = false,
                                   .leverHold = magposes::kAcrLeverHold, .leverFingers = magposes::kAcrLeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]}, .leverUnderFist = true};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold == magposes::kAcrLeverHold && kMag.way == nullptr && kMag.rockIn == 0.0f,
              "the ACR: its magazine's hand fitted from its own reload, a fitted hand on its knob, straight down the well");

}  // namespace acrrows
