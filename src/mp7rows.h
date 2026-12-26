// The MP7's rows (Weapons/MP7/MP7: the PLR's from Comrades' parking deck on; Kaffarov's, The Great Destroyer's, SP_New_York's and Night Shift's;
// lane-streetguns-1209, docs/research/street-guns.md), in one place: skin.cpp draws the gun by them (its kHeldKinds, HeldMagBones, kHeldParts and
// kHeldEyes rows), and tools/mp7test.cpp holds these very rows to the gun's own mesh, its recordings, its zoomed eye and its data, so an edit here is an
// edit the test sees.
//
// MEASURED IN THE GAME ON 2026-12-09 (Comrades' first checkpoint, nobody in the headset, the gun swapped in for the AS Val in Dima's hands: the main
// session's recordings build\survey\MP7_partial.bin, a burst then a tactical reload, MP7_empty.bin, fired dry, reloaded, two rounds, then a second
// reload, and MP7_zoom.txt, its draws scanned zoomed): the game's own hands at rest on it in Dima's arms (his gloves 9684/6759), its zoomed eye, its
// counts. Its draws and its mesh from the game's own files (tools\gamesounds.cpp --mesh weapons/mp7/mp7_1p_mesh, written into build\gamemesh\; the
// "skeleton" lines name each palette entry), its blueprint (gamesounds --dump weapons/mp7/: its firing data, its gun sway, its magazines' sockets).
// Its reload by hand is its own recorded reload's (the runbook's Z2, 2026-12-12: kMag below, kReloadMeasured), its regular magazine mapped in for that
// test; its handle's travel and its release below are the mesh's alone, that reload never touching them. The swap of 2026-12-09 drew none of its
// magazines (a socket's mesh comes with the gun's own unlocks), and the kit of Comrades' own gunmen brings none either, by the game's data (AI_Unlock, the
// AKS-74u's laser, NoOptics; NoSecondaryAccessory, the silencer or the flash suppressor is what draws one). On such a kit the mod draws the regular one
// itself, where the game's own would be (kOwnMag at the end, ownmag.h; weapon.txt "mp7mag").
//
// The mod's by default since 2026-12-21 (kOnByDefault below; the owner played it, his reload by hand "pretty fantastic", 2026-12-12; Night Shift's gun);
// "mp7 0" gives the game's own, drawn flat at the view. The game's own till then (the review of 2026-12-09: docs/research/street-guns.md 1.2).
//
// Places are on the gun's frame bone (palette entry 3, the skeleton's Wep_Root: receiver, grip, barrel): x to its left, y up, z to the muzzle, metres.
// The colour draw's palette (24186/0, vertices 48 bytes): 0 the T handle (Wep_Slide: the charging handle at the back of the receiver, its bar across
// at z 0.186 to 0.193), 1 the stock (Wep_Extra: the folding stock, its bone turned 90 degrees about x at rest), 2 the trigger, 3 the frame. The depth
// pass (24294/24294) has the same four in the same order. Its irons' two dots are a draw of their own after the body, 108/24186, on the frame (its
// palette's one entry). One buffer: 97176 index bytes (48588 indices: 24186 + 108 of colour, then 24294 of depth), 474528 vertex bytes
// (shaperecipes.h's row). No other held row has 24186 or 24294.

#pragma once

#include <cstddef>
#include <iterator>

#include "handmag.h"
#include "handpose.h"
#include "ownmag.h"

// Its fitted hand and its magazine's way (tools/magfit.cpp at the glove's own width, the left-hand lane's rule; tools/boxway.cpp), from its own
// recorded reload (the runbook's Z2, 2026-12-12: build/survey/MP7R_partial.bin), included here as the F2000's are.
namespace magposes {
#include "magposes/mp7.h"
#include "magposes/mp7_lever.h"
#include "magposes/mp7_lever_right.h"
#include "magposes/mp7_way.h"
}  // namespace magposes

namespace mp7rows {

// Whose MP7 it is with no "mp7" line in weapon.txt: true the mod's ("mp7 0" gives the game's own back), false the game's ("mp7 1" gives the mod's). The
// ONE place it is set (as asvalrows::kOnByDefault, the AS Val's review of 2026-12-09): skin.cpp's g_mp7 starts from it, its reset with no weapon.txt
// goes back to it, a read with no "mp7" line takes it, and its change line says "the default" by it (tools/mp7test.cpp S1 holds all four to it and
// fails on any of them written as a bare true, false, 1 or 0). True since 2026-12-21: its runbook's steps run by scripts and filmed (street-guns.md 7).
inline constexpr bool kOnByDefault = true;

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 24186, kBodyStart = 0, kDepth = 24294;
inline constexpr unsigned kDotsCount = 108, kDotsStart = 24186;
inline constexpr unsigned kIndexBytes = 97176, kVertexBytes = 474528;
inline constexpr int kHandleBone = 0, kStockBone = 1, kTriggerBone = 2, kFrameBone = 3;
// The skeleton's bones at rest on the frame (MEASURED: the recordings' still frames, every bone the same in both to 0.1 mm and 0.01 degrees; nothing of
// the gun moves in either recording but the trigger as it fires). The stock's bone turned 90 degrees about x (its rows 1 0 0 / 0 0 -1 / 0 1 0: the
// blueprint's own turn of Wep_Extra); the others only moved. mp7test --rest writes them into the dumps' palettes.
inline constexpr float kHandleRest[3] = {0.0f, -0.044864f, -0.204140f};
inline constexpr float kStockRest[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.201388f, 0.0f, 1.0f, 0.0f, 0.050112f};
inline constexpr float kTriggerRest[3] = {0.0f, 0.044840f, 0.174685f};

// Its magazines: sockets of their own (each its own buffer; their bones Wep_Mag and Wep_Mag_Ammo, which the body's palette doesn't have), from its
// unlocks (the blueprint's Mesh3pTransforms seat them inside the grip, raked 13.9 degrees, flush with its heel). The regular one (20 rounds;
// weapons/mp7/mp7_regularmag_1p_mesh: drawn with Weapons/Common/NoSecondaryAccessory, U_MP7_Silencer or U_MP7_Flash_Suppressor): its rounds 468/0
// (their palette Wep_Mag_Ammo, Wep_Mag: the rounds 0), the magazine 576/468 (Wep_Mag, Wep_Mag_Ammo: the magazine 0), its depth pass 1044/1044 (the
// rounds 0, the magazine 1); 4176 index bytes, 22944 vertex bytes. The extended one (40 rounds; U_MP7_ExtendedMag: Night Shift's kit, with the
// silencer, and the Kaffarov MERC's): the magazine 816/0 (the magazine 0), its rounds 468/816 (the rounds 0), its depth pass 1284/1284 (the magazine 0,
// the rounds 1); 5136 and 28384 bytes. skin.cpp's HeldMagBones: the regular one's draws its part, rounds and part depth; the extended one's its alt
// draws on the same bones (partRequired: the hand works only the regular one, and only once its draws come: the game's own, or the mod's on a kit that
// brings none, kOwnMag).
inline constexpr unsigned kRoundsCount = 468, kRoundsStart = 0, kMagCount = 576, kMagStart = 468, kMagDepthCount = 1044, kMagDepthStart = 1044;
inline constexpr unsigned kMagIndexBytes = 4176, kMagVertexBytes = 22944;
inline constexpr int kMagBone = 0, kRoundsBone = 0, kDepthMagBone = 1, kDepthRoundsBone = 0;
inline constexpr unsigned kExtMagCount = 816, kExtMagStart = 0, kExtRoundsCount = 468, kExtRoundsStart = 816, kExtDepthCount = 1284, kExtDepthStart = 1284;
inline constexpr unsigned kExtIndexBytes = 5136, kExtVertexBytes = 28384;
inline constexpr int kExtMagBone = 0, kExtRoundsBone = 0, kExtDepthMagBone = 0, kExtDepthRoundsBone = 1;
// Their seats on the frame (the blueprint's Wep_Mag and Wep_Mag_Ammo: turned 13.9 degrees about x, bottom back, as the grip is raked), and the
// magazines in their own vertices' space (the regular one 8.5 cm of it, the extended one 15.9).
inline constexpr float kMagRest[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.97058f, 0.240777f, 0.0375726f, 0.0f, -0.240777f, 0.97058f, 0.183243f};
inline constexpr float kRoundsRest[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.97058f, 0.240777f, 0.0809291f, 0.0f, -0.240777f, 0.97058f, 0.169557f};
inline constexpr float kBoxMin[3] = {-0.0117f, -0.1785f, 0.0754f}, kBoxMax[3] = {0.0117f, -0.0936f, 0.1313f};
inline constexpr float kExtBoxMin[3] = {-0.0117f, -0.2527f, 0.0725f}, kExtBoxMax[3] = {0.0117f, -0.0936f, 0.1313f};

// Its row in ClearRifleSpread's table (its own GunSwayData: standing base 1 to 7, moving 1.5, jumping 7, sprinting 3, both vaults 2.5, 0.06 a shot
// each; its recoil 10, 0.12 a shot, -0.45 to 0.45 sideways, 10, 20; zoomed 0.5 to 3 both; crouched and prone 1 and 1.25: tools/recoil/stances.tsv),
// its collision shape's name (shaperecipes.h) and its bullets' speed (its ShotConfigData's InitialSpeed: 390 m/s, no other gun's: bulletspeed.h's 4.6x30
// row). 21 rounds as the game counts them (20 and one).
inline constexpr size_t kSpreadRow = 23;  // after the SG 553's (22): skin.cpp's street chain asserts it is sg553rows::kSpreadRow + 1
inline constexpr const char* kShape = "mp7";
inline constexpr float kSpeed = 390.0f;

// Its sights: its irons' two dots' line (its body's own dots draw, 108/24186 on the frame: the front post's dot, 13 vertices about (-0.0001 0.0556) at
// z 0.4434, the rear sight's two, 13 each about x -0.0031 and 0.0031 at y 0.0556, z 0.2266: their middle (0 0.0556): level, centred: up 0, right 0), at
// the muzzle's distance: where its bullets start. MEASURED: the game's zoomed eye on it (MP7_zoom.txt: "the view in its bone 3: eye (0.000 0.056 0.074),
// forward (-0.0018 0.0007 1.0000)", one sample, its 0.10 degrees left and 0.04 up inside the sway, as the AS Val's single sample was taken along z) lies
// 0.4 mm off that line: the critic's 11th, an eye on the two dots within 1.5 mm (mp7test M3). The scan was taken with the AS Val's unlock carried, but
// the MP7's irons are its body's own mesh (no socket of theirs), drawn whatever sight the kit carries: the eye looked through these very dots.
// kEyeZ: the eye's z on the frame; kRearZ: the first of the gun within 1 cm of the line forward of the eye, its rear sight's ears (its mesh).
inline constexpr float kUp = 0.0f;
inline constexpr float kRight = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0556f, 0.5576f};
inline constexpr float kRearDotZ = 0.2266f, kFrontDotZ = 0.4434f, kRearDotX = 0.0031f;
inline constexpr bool kEyeMeasured = true;
inline constexpr float kEyeZ = 0.074f, kRearZ = 0.2085f;
inline constexpr float kScanEye[3] = {0.0f, 0.056f, 0.074f}, kScanForward[3] = {-0.0018f, 0.0007f, 1.0f};  // MP7_zoom.txt's line, bone 3
// Its muzzle: the barrel's front (the mesh: the frame's furthest vertices, z 0.5576, its last centimetre's middle (0 -0.0009)). Its data's 1p flash
// (at (0 -0.0003 0.5214), 3.6 cm inside it).
inline constexpr float kMuzzle[3] = {0.0f, -0.0009f, 0.5576f};
inline constexpr float kDataFlash[3] = {0.0f, -0.0003f, 0.5214f};
// Its ejection port: its 1p shell effect's place (at (-0.0112 -0.0017 0.3087), unturned, turned 9 degrees about y zoomed), on the receiver's right
// above the grip. Its brass the 9 mm's (casings.h's nearest of its four kinds to the 4.6x30: FLAGGED in casings.cpp's row).
inline constexpr float kPort[3] = {-0.0112f, -0.0017f, 0.3087f};
inline constexpr float kPortTurn[3] = {0.0f, 0.0f, 0.0f};
inline constexpr float kPortZoomTurn[3] = {0.0f, 9.0f, 0.0f};

// MEASURED: where the game's palms rest on it, on its frame: Dima's gloves' right hand's root (its entry 7) and left palm (its entry 4) with skin.cpp's
// palm points, the median of the still frames before the first shot in both recordings (spread 0.1 mm; mp7test R1): the right on its grip, the left
// on the receiver's front under the barrel (the vertical fore grip folded away). The hands take the gun by them at once (palmsLearned false).
inline constexpr bool kPalmsMeasured = true;
inline constexpr float kRightPalm[3] = {-0.0463f, -0.0852f, 0.2509f}, kLeftPalm[3] = {0.0452f, -0.0627f, 0.4783f};

// Its kick, its own (kick.tsv's row, the runbook's Z3): MP7_single.bin (Comrades, 2026-12-16, recoil.txt off), five single rounds 0.6 s apart, each from a
// pull of 0.03 s (one of 0.06 s takes two: 63 ms a round): back 1.65 to 1.86 cm at 32 to 47 ms, the middle one 1.75; up 2.09 to 3.07 degrees at 47 to
// 78 ms, the middle one 2.27; held fire 3.13 cm over MP7_empty.bin's 21 rounds. A burst's first round can't be read: the second's count cuts it 31 ms on
// (MP7_partial.bin) and 16 ms on (MP7_empty.bin). (mp7test R3 reads them all.)
inline constexpr bool kKickMeasured = true;
inline constexpr int kKickCutMs = 31;

// Its magazine by hand (handmag.h), the mesh's places: a magazine button (the paddle at the grip's heel: X drops it, as the F2000's), a magazine deep in
// the grip that nothing knocks out. Seated: its top's middle, where the hand takes it (its base, out of the heel), its top's front corner, how far its
// top goes down the grip to clear the heel, the T handle's bar's middle and its travel (DERIVED: the T bar's slot in the receiver's back, 6 cm), the
// release on the receiver's left (the mesh's; unused: the game's reload never touches it). Its own reload (the runbook's Z2, recorded 2026-12-12 on
// Comrades' street: build/survey/MP7R_partial.bin and MP7R_empty.bin, the extended magazine's MP7X_*): X's drop lets the old one fall free straight
// down the grip (4.078 to 4.297 s: 8 cm straight, then it tumbles), the left hand brings the fresh one from the pouch, holds it at the grip's mouth
// from below (5.141 to 5.297 s) and pushes it home (5.265 to 5.375 s), its palm under it 0.2 s more. The handle never moves (0.1 mm, both reloads)
// and its empty reload has no bolt or handle (20 loaded at once): a fresh one home chambers (seatChambers), no bolt catch.
inline constexpr float kTop[3] = {0.0f, -0.0304f, 0.3108f};
inline constexpr float kGrab[3] = {0.0f, -0.104f, 0.319f};
inline constexpr float kHeel[3] = {0.0f, -0.110f, 0.293f};
inline constexpr float kHook[3] = {0.0f, -0.0217f, 0.3332f};
inline constexpr float kMouth = -0.078f;
inline constexpr float kLever[3] = {0.0f, 0.0313f, 0.1893f};
inline constexpr float kLeverTravel = 0.06f;
inline constexpr float kBoltRelease[3] = {0.0188f, -0.008f, 0.310f};
// Its magazine's way (tools/boxway.cpp, MP7R_partial.bin): off, X's drop straight down the grip's well, free once its top is 8 cm down past the
// heel (4.078 to 4.297 s); on, the fresh one pushed home from 6 cm below the seat, tilted 9.5 degrees (5.265 to 5.375 s).
inline constexpr handmag::BoxWay kWay{magposes::kMp7WayOff, static_cast<int>(std::size(magposes::kMp7WayOff)), magposes::kMp7WayFree,
                                      magposes::kMp7WayOn, static_cast<int>(std::size(magposes::kMp7WayOn))};
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kHeel[0], kHeel[1], kHeel[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = -magposes::kMp7WayFree, .lever = {kLever[0], kLever[1], kLever[2]},
                                   .leverTravel = kLeverTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f}, .hold = magposes::kMp7Hold, .fingers = magposes::kMp7Fingers,
                                   .button = true, .noKnock = true, .back = {}, .leverHold = magposes::kMp7LeverHold, .leverFingers = magposes::kMp7LeverFingers, .boltCatch = false,
                                   .way = &kWay, .seatChambers = true, .rightLever = {{magposes::kMp7LeverRightHold, magposes::kMp7LeverRightFingers}, {}}};
static_assert(kMag.leverHold != nullptr && kMag.leverFingers != nullptr && kMag.rightLever[0].hold != nullptr && kMag.rightLever[0].fingers != nullptr,
              "the MP7's T handle has a hand of its own, the left and the right (magposes/mp7_lever.h, mp7_lever_right.h)");
// Its reload by hand is its own recorded reload's (Z2, 2026-12-12): its hold the game's own (magfit vanilla, MP7R_partial_gloves.bin 5.141 to 5.297 s,
// steadiest 5.234: the fresh one at the grip's mouth standing between thumb and index, the hand under it; 4 mm back so the thumb's tip isn't in it,
// its fingers closed onto it: nothing deeper than the glove's 1.5 mm. The first fit, magfit grip, wrapped the index 6.5 mm into it) and its way (boxway: the drop and the push home) measured; its handle and release the game's reload never uses (the
// hand on the handle the mod's own fit, 2026-12-16: magposes/mp7_lever.h, the right's mp7_lever_right.h; no bolt catch). True: skin.cpp's row gives it (reloadUnfitted false) wherever the MP7's row is on ("mp7 1"; kOnByDefault, on).
inline constexpr bool kReloadMeasured = true;
inline constexpr const char* kReloadDoc = "docs/research/street-guns.md 4.10, the MP7's own recorded reload (the runbook's Z2)";
static_assert(!kReloadMeasured || (kMag.hold != nullptr && kMag.fingers != nullptr && kMag.way != nullptr),
              "the MP7's reload measured only with its own fitted hold and its own way (Z2's recordings)");

// Its counts (MEASURED, the recordings): MP7_partial.bin 21 down to 13 by 2.188 s, full again (21) at 6.719 s; MP7_empty.bin 21 down to 0 by 4.0 s, 20
// at 4.891 s (none chambered by the game's count), two rounds at 5.516 and 5.594 s (20 to 18), then the second reload's 21 at 10.172 s.
inline constexpr int kPartialFullMs = 6719, kEmptyReloadMs = 4891, kSecondReloadMs = 10172;

// Its reloads, by its own waves (gamesounds --wav mp7_reload: mp7/mp7_reload_short_wave, 3.367 s, and _long_wave, 3.567 s; 10 ms levels, not heard),
// held against its recordings' bones (MP7R_partial.bin and MP7R_empty.bin, 2026-12-12: tools/mp7test.cpp T1). The long one (from empty; its 0 at 2.24 s
// in MP7R_empty): the button at 0.61, the old one dropping out 0.67 to 0.74, the fresh one pushed home 1.70 to 1.80, the release touched 2.01 to 2.06
// and the bolt home 2.08 to 2.21, the wave's loudest and not in the short one. The short one (its 0 at 3.45 s in MP7R_partial): the old one out 0.64 to
// 0.68, the fresh one home 1.87 to 1.93. Neither draws the T handle: the handle by hand plays the shared "lever" (hands.cpp's PlayGunsOwn), as the
// M16's, the M4A1's and the M416's. Run dry, the fresh one home plays the home and the bolt after it as that empty reload has them, one clip
// (mag_in_bolt: kMag.seatChambers, nothing left to draw).
inline constexpr double kShortWave = 3.367, kLongWave = 3.567;
inline constexpr double kShortStart = 3.45, kLongStart = 2.24;         // the waves' 0 in MP7R_partial.bin's and MP7R_empty.bin's time
inline constexpr double kMagOutFrom = 0.595, kMagOutTo = 0.785;        // long: the button and the old one dropping out
inline constexpr double kMagInFrom = 1.865, kMagInTo = 1.955;          // short: the fresh one pushed home
inline constexpr double kMagInBoltFrom = 1.695, kMagInBoltTo = 2.275;  // long: the fresh one home and the bolt after it
inline constexpr double kBoltFrom = 2.075, kBoltTo = 2.275;            // long: the bolt home alone
// The recordings' own moments (ms / 1000): the old one first off its seat, the fresh one home, the empty one's count full.
inline constexpr double kPartialOff = 4.078, kPartialHome = 5.375, kEmptyOff = 2.891, kEmptyHome = 4.047, kEmptyCount = 4.281;

// Its regular magazine drawn by the mod (ownmag.h) on a kit that brings none of its magazines. All of it MEASURED in the recordings
// of the kit that brings it (build/survey/MP7R_partial.bin and MP7R_empty.bin, and their _gloves files for the game's left hand, 2026-12-12), on a
// steady clock of 13.89 ms a frame (the recorder's own ticks are 15.6 ms apart); tools/mp7test.cpp O2 and O4 hold it to them.
// Seated (the same in every still frame of both): the blueprint's seat (kMagRest) turned 0.85 degrees to its side, its base 1.3 mm off it; its rounds
// straight up it by 45.4 mm and back 2.8.
inline constexpr float kMagSeat[12] = {0.999889f, -0.014902f, 0.0f, -0.001380f, 0.014464f, 0.970472f, 0.240777f, 0.037563f, -0.003588f, -0.240751f, 0.970580f, 0.183246f};
inline constexpr float kRoundsOnMag[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.045377f, 0.0f, 0.0f, 1.0f, -0.002845f};
// The old one let go of: straight down the grip, then tumbling, to where the game swings the same magazine over to the hand for the fresh one. With
// rounds left it falls at 0.71 m/s, from none at 0.35.
inline constexpr ownmag::Fall kPartFall[] = {
    {0.0f, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}},          {77.4f, {0.7f, -54.7f, 1.6f}, {0.0f, 0.0f, 0.0f}},
    {91.2f, {0.9f, -64.6f, 1.0f}, {0.1f, 0.0f, 0.0f}},       {105.1f, {1.5f, -74.9f, -0.1f}, {1.3f, -0.4f, 0.2f}},
    {132.9f, {3.7f, -96.1f, -4.1f}, {8.0f, -2.4f, 1.4f}},    {160.7f, {14.3f, -126.9f, -21.8f}, {16.9f, -2.4f, -0.8f}},
    {174.6f, {18.6f, -147.7f, -34.7f}, {21.7f, -2.6f, -2.3f}},   {188.5f, {22.2f, -171.8f, -49.9f}, {26.8f, -2.8f, -4.0f}},
    {202.4f, {23.5f, -197.0f, -65.0f}, {30.5f, -3.5f, -5.5f}},   {230.1f, {6.4f, -257.5f, -92.9f}, {26.6f, -9.2f, -5.8f}},
    {257.9f, {-14.4f, -319.6f, -121.9f}, {22.6f, -14.9f, -6.5f}},   {271.8f, {-23.6f, -407.4f, -191.1f}, {14.6f, -18.8f, -9.6f}},
    {285.7f, {-30.5f, -587.8f, -353.5f}, {-3.5f, -24.0f, -17.1f}},  {299.6f, {-37.1f, -764.7f, -518.7f}, {-22.0f, -28.9f, -24.4f}},
};
inline constexpr ownmag::Fall kEmptyFall[] = {
    {0.0f, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}},          {46.5f, {0.2f, -16.0f, -1.1f}, {0.1f, 0.0f, 0.0f}},
    {60.4f, {0.2f, -20.9f, -0.4f}, {0.0f, 0.0f, -0.1f}},     {74.3f, {0.2f, -27.3f, -0.2f}, {1.1f, 0.0f, 0.0f}},
    {102.1f, {0.4f, -42.9f, -0.4f}, {5.3f, 0.0f, 0.1f}},     {129.8f, {-1.1f, -54.5f, -2.7f}, {7.7f, -2.1f, 1.3f}},
    {157.6f, {5.6f, -68.6f, -9.7f}, {9.4f, -2.4f, -0.5f}},   {171.5f, {8.6f, -80.0f, -12.9f}, {10.9f, -2.4f, -1.8f}},
    {199.3f, {9.4f, -120.5f, -15.5f}, {16.6f, -2.4f, -5.4f}},    {213.2f, {5.6f, -153.8f, -31.9f}, {18.5f, -5.1f, -5.8f}},
    {241.0f, {-3.2f, -225.1f, -69.3f}, {22.0f, -11.2f, -6.3f}},  {268.8f, {-14.2f, -300.6f, -111.4f}, {25.0f, -16.8f, -6.8f}},
    {296.5f, {-38.0f, -377.9f, -160.2f}, {26.0f, -14.1f, -10.7f}},  {324.3f, {-61.6f, -452.9f, -204.9f}, {28.0f, -11.4f, -15.1f}},
};
// The fresh one on the game's left palm's bone (the two reloads' 4 mm and 6 degrees apart), steady to 1 or 2 mm but for the fetch's fastest moments. The
// palm leaves its rest 0.52 to 0.55 s before the old one leaves its seat and is past 20 cm to the left and 20 under the frame 300 ms before (299.6 and
// 300.3 in the two reloads with rounds left, 309.0 in the one from none, the crossing taken between frames); the fresh one is in it 366 to 380 ms after;
// its push home 56 ms. The empty one's rounds are sunk 55 mm down it from that reload's first moments, and the fresh one's are up 495 ms after the old
// one left. As the old one leaves its seat the palm is at (271 -350 101) mm on the frame in the two with rounds left and (282 -308 125) in the one from
// none, within 22 mm of it from 100 ms before till 200 after; in the three reloads recorded on the kit that brings none (MP7_partial.bin, MP7_empty.bin:
// 17.6 ms a frame) the same to 3 mm.
inline constexpr ownmag::Gun kOwnMag{
    .seat = {kMagSeat[0], kMagSeat[1], kMagSeat[2], kMagSeat[3], kMagSeat[4], kMagSeat[5], kMagSeat[6], kMagSeat[7], kMagSeat[8], kMagSeat[9], kMagSeat[10], kMagSeat[11]},
    .rounds = {kRoundsOnMag[0], kRoundsOnMag[1], kRoundsOnMag[2], kRoundsOnMag[3], kRoundsOnMag[4], kRoundsOnMag[5], kRoundsOnMag[6], kRoundsOnMag[7], kRoundsOnMag[8],
               kRoundsOnMag[9], kRoundsOnMag[10], kRoundsOnMag[11]},
    .middle = {0.0f, -0.136f, 0.1034f},
    .palmPoint = {0.537f, 1.098f, 0.207f},
    .rest = {kLeftPalm[0], kLeftPalm[1], kLeftPalm[2]},
    .downRight = 0.2f, .downBelow = -0.2f,
    .handAfter = 369.0f, .roundsAfter = 495.0f, .pushMs = 56.0f,
    .nearSeat = 0.052f, .roundsDown = 0.055f,
    .part = {kPartFall, static_cast<int>(std::size(kPartFall)),
             {-0.21093f, -0.82031f, 0.53160f, 0.31217f, 0.51246f, -0.55591f, -0.65449f, 1.04093f, 0.83240f, 0.13437f, 0.53763f, 0.22160f}, 300.0f, {0.271f, -0.350f, 0.101f}, false},
    .empty = {kEmptyFall, static_cast<int>(std::size(kEmptyFall)),
              {-0.29409f, -0.79881f, 0.52479f, 0.31906f, 0.55111f, -0.59033f, -0.58974f, 1.03135f, 0.78089f, 0.11578f, 0.61384f, 0.20968f}, 309.0f, {0.282f, -0.308f, 0.125f}, true}};
inline constexpr const ownmag::Part& kOwnMagPart = ownmag::kMp7Mag;
static_assert(kOwnMagPart.indexBytes == kMagIndexBytes && kOwnMagPart.vertexBytes == kMagVertexBytes &&
                  kOwnMagPart.section[ownmag::kRounds].count == kRoundsCount && kOwnMagPart.section[ownmag::kRounds].start == kRoundsStart &&
                  kOwnMagPart.section[ownmag::kMagazine].count == kMagCount && kOwnMagPart.section[ownmag::kMagazine].start == kMagStart &&
                  kOwnMagPart.section[ownmag::kDepth].count == kMagDepthCount && kOwnMagPart.section[ownmag::kDepth].start == kMagDepthStart &&
                  kOwnMagPart.roundsBone[ownmag::kRounds] == kRoundsBone && kOwnMagPart.magBone[ownmag::kMagazine] == kMagBone &&
                  kOwnMagPart.magBone[ownmag::kDepth] == kDepthMagBone && kOwnMagPart.roundsBone[ownmag::kDepth] == kDepthRoundsBone,
              "the mod's own magazine for the MP7 is its regular one, its draws on the same bones (skin.cpp draws it by the game's own rows)");

}  // namespace mp7rows
