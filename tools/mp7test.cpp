// The MP7 (Comrades' PLR from the parking deck on; Kaffarov's, The Great Destroyer's, SP_New_York's and Night Shift's) as a held gun, without the game:
// its rows (src/mp7rows.h) against the game's own hands and counts in its recordings, its zoomed eye on its irons, its own mesh and its magazines'
// sockets, its magazine by hand (the runbook's Z2) and the one the mod draws on a kit that brings none, and the places in the sources that carry it
// (docs/research/street-guns.md). The street guns' template (tools/f2000test.cpp, tools/streetrec.h), the gun one GunSpec. Each check prints PASS or
// FAIL, SKIP with the command that makes what it reads, or UNPROVEN (what only the game in play proves); then the totals. The exit code is the number
// failed. Reads only (but --rest).
//   T1  the rows themselves: its draws and bones, its rests (the stock turned 90 degrees about x, a turn; the others moved), its magazines' draws and
//       seats (raked 13.9 degrees), its sights along z at the muzzle's distance, what's measured (palms, eye) and what isn't (the kick, the reload), a
//       magazine button gun's block with no fitted hand (no hold, no fingers, no way: refused), its spread row after the SG 553's, 390 m/s, "mp7"
//   R1  the palms: Dima's gloves (entry 4 the left palm, 7 the right hand's root, skin.cpp's palm points) on the frame entry, the median of the still
//       frames before the first shot in both recordings (build\survey\MP7_partial.bin, MP7_empty.bin): spread 0.5 mm or less, the rows' within 1 mm;
//       the same read on every other entry of the body more than 5 mm off
//   R2  the frame rigid: every entry's rest on the frame (the still frames' medians) the rows' to 0.1 mm and 0.01 degrees, the stock's turn and all;
//       nothing of the gun off its rest (1 mm, 0.2 degrees) in either recording but the trigger while firing: its reloads move no part of its body (its
//       magazine a socket of its own, not drawn in the swap), the T handle never
//   R3  the kick: the first round on the frame against the frame before the count drops is cut by the second round's count 31 ms on in MP7_partial
//       (mp7rows.h kKickCutMs) and 16 ms on in MP7_empty: no first round of its own to read there. MP7_single.bin's (2026-12-16) five single rounds, each
//       over 0.5 s from the next: the middle one's back and rise are kick.tsv's recorded row (recoilguns.h: 1.75 cm, 2.27 degrees less the drift's), all
//       five within 0.15 cm and 1 degree of it; MP7_empty's held fire its held share; on its body and shape (the profile's id)
//   R4  the counts: the part-used reload full again at 21 (recoilguns.h's magazine) at 6.719 s; the empty one 20 (none chambered by the game's count) at
//       4.891 s, then 21 after its second reload at 10.172 s; each within 16 ms, nothing else rising
//   M1  the draws: the "skeleton" lines of the game's files' dumps (build\gamemesh\mp7_1p_mesh\: the body 4 2 3 1, the depth pass the same, its dots 1;
//       the regular magazine's three and the extended one's three, Wep_Mag 7 and Wep_Mag_Ammo 8 where the rows have them), the buffers' sizes the rows',
//       the frame entry the one with the most of the body's vertices; in both recordings the depth pass's entries the body's every frame, and none of
//       its magazines' draws (nor anything else with their counts and starts)
//   D1  tools/dimagloves.h's converter on both recordings (build\survey\MP7_*_gloves.bin): every record kept byte for byte, one Marines' gloves' record
//       after each of Dima's, its entries 1 and 37 Dima's 4 and 7 bit for bit, the palms read from them R1's to 0.01 mm
//   M2  the mesh posed at the rows' rests: the muzzle the frame's furthest (to 1 mm), its height and side its last centimetre's middle; the port inside
//       the frame's outline, on its right; the T handle's bar's middle (its ears out of both sides); the rear sight's ears the first of it within 1 cm of
//       the line ahead of the eye; the magazines' own boxes the rows'; the regular one seated by its rest: its top, its grab at its base, its hook (its
//       box's top front corner), its heel, its mouth (its top down its rake to the grip's lowest), its rounds inside it; the extended one's top the
//       regular's, longer; the release on the receiver's left side
//   M3  its irons' two dots' line from the mesh (the front dot, the rear pair's middle: level, centred) the rows'; the game's zoomed eye
//       (build\survey\MP7_zoom.txt, its frame's line) on it within 1.5 mm (the critic's 11th: kEyeMeasured true); the same eye in the handle's, the
//       stock's (turned) and the trigger's bones the frame's through their rests (the stock's turn read as the palette has it)
//   M4  the hand on the T handle (handmag::LeverHoldFor's, either hand; the Marines' gloves and Dima's), put on the same mesh exactly (tools/handinmesh.h):
//       its skin into the handle and into the rest of the gun, stock out, and their surfaces into it, at rest and at every 10 mm of the 60 drawn back:
//       1.5 mm at the most anywhere (the owner's line, 2026-12-12); the index and the middle on the handle, 1 mm off at the most (with no table there,
//       as till 2026-12-16, a closed fist hung 11 cm under it in the game)
//   B1  its magazine by hand given: its own fitted hold and way (the runbook's Z2, 2026-12-12), its row not reloadUnfitted, HeldMagGun giving it
//       with or without "unfitted 1"; its handle's hand the mod's own fit (2026-12-16: the game's reload never draws it), no bolt catch; X its button's drop
//   B2  the regular magazine required once it's in (partRequired, skin.cpp's rule, its text pinned in S1): never worked by hand with none of its own
//       drawn in the last 2 s, nor within 2 s of a draw of the extended one's (816/0, 468/816, 1284/1284); its rounds' and depth pass's draws note nothing
//   S1  skin.cpp: the row of its header's constants (its reload's note), its HeldMagBones (partRequired and the alt draws), the guard and the noting of
//       the draws, the word's nine sites (its default mp7rows::kOnByDefault in the flag, its reset and a read with no line, never a bare true, false, 1 or
//       0; its change line saying "the default" by it), kStreetGuns' row, kHeldParts' dots row and its kHeldEyes row, its scatter row and asserts (the
//       chain's last), IsBulletSpeed's 390 and never 420, the well's line
//   S2  the other tables: gunprofile's name (after the SG 553's), shaperecipes::Find("mp7") (its stock kept turned), gunbodies::For("mp7"), loose.cpp's
//       and casings.cpp's rows, magsound (polymer), kick.tsv's line and recoilguns.h's row, gamesounds' two waves and four cuts at mp7rows.h's times
//       (no lever clip: its T handle the shared one's, as the others'), holdpic's and gunbodyfit's rows, bulletspeedtest's 390, input.cpp's X (the
//       button guns' only)
//   S3  hands.cpp's seat: a gun with seatChambers (the MP7's) run dry has a round chambered as the fresh one goes home, inside the seat's
//       own block after ammo::Insert; handmag.h's flag false by default; the MP7's on, with no bolt catch; its sound there the home and the bolt after
//       it (mag_in_bolt) while it's dry, its mag_in else; neither with its bolt gone home on an empty chamber (g_heldHomeEmpty): its handle's then
// Its magazine drawn by the mod on a kit that brings none of its own (src/ownmag.h, mp7rows.h's kOwnMag; 2026-12-16):
//   O1  its mesh's file: packed and read back the same, each way it can be broken or another's refused; the piece cut for the mod
//       (build\parts\mp7_mag.bin: gamesounds --parts) the game's own mesh's two buffers to the last byte
//   O2  where it's drawn seated: each entry of the three draws' palettes, made from the body's, the game's own in the recordings of the kit that brings it
//       (build\survey\MP7R_partial.bin, MP7R_empty.bin) to 0.5 mm and 0.15 degrees; the seat the hands learn from it the game's
//   O3  whose it is: the mod's only with none of the game's drawn (the 2026-12-09 recordings), never beside the regular one or the extended one of a kit
//       that brings it (MP7R_*.bin, MP7X_*.bin), draw by draw; said once each time the gun comes into the hands and once when it changes; its draws in a
//       recording never taken for the game's
//   O4  in the game's own reload (X held) it goes where the game's own does, by the game's left hand: out, falling, in the hand, home, in the three
//       recorded; never out with no reload asked for, nor once more with R down from first to last; the three recorded on the kit that brings none (not
//       what its numbers were taken from) the same; its rules one by one (a paused game, a hand not seen, a reload broken off, one press one reload);
//       and no other move of the game's takes it out: a gun raised with R down (the AT4's raise as recorded, 15 made up), one put away after R on a full
//       gun, a sprint, a hand gone somewhere else first
//   O5  its rounds' texture coordinates on the cartridge painted on the gun's own texture, nothing else of the mesh changed
//   S4  skin.cpp: "mp7mag" (on by default, only ever with "mp7 1"), the draw after the body's in both ways it's drawn and before a hosted gun's, its
//       step each frame after the game's hands are taken (the sprint read by input.cpp's strict question), the refusal said only once it has stood 2 s,
//       with why the mod draws none; the mod's draws marked in the scan and the recording; its mesh looked for again only while the maker may make it
// The otherhandtest, profiletest, learntest, stretchtest and dimaarmstest rows hold its palms; loosetest drops its magazine.
// Usage: mp7test [build folder [src folder]]   (the recordings' and dumps' folder: build by default; the sources: this program's ..\src by default)
//        mp7test --rest <folder>               (writes the MP7 dumps' palettes at its rows' rests: gamesounds --mesh writes each bone as the identity)

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/gunbodies.h"
#include "../src/gunprofile.h"
#include "../src/magsound.h"
#include "../src/magvariant.h"
#include "../src/mp7rows.h"
#include "../src/recoilguns.h"
#include "../src/sg553rows.h"
#include "../src/seatrest.h"
#include "../src/shaperecipes.h"
#include "ownmagmade.h"
#include "streetrec.h"
#include "handinmesh.h"

namespace {

using namespace streetrec;
using namespace mp7rows;

const char* const kEntryNames[] = {"the T handle", "the stock", "the trigger", "the frame"};
constexpr int kEmptyCutMs = 16;  // MP7_empty.bin: its first two rounds counted 16 ms apart
GunSpec Spec() {
    GunSpec g{};
    g.name = "MP7";
    g.recordings[0] = "MP7_partial", g.recordings[1] = "MP7_empty";
    g.body = kBody, g.bodyStart = kBodyStart, g.bodyEntries = 4, g.frame = kFrameBone;
    g.depth = kDepth, g.depthEntries = 4;
    g.rounds = 0, g.roundsStart = 0, g.depthRounds = -1;  // (no rounds of its body: its magazine's are its own socket's, not drawn in the swap)
    g.entryNames = kEntryNames;
    g.physics = {};
    g.trigger = kTriggerBone;
    g.windows = {};  // (nothing of its body moves in its reloads)
    g.rises = {{0, 21, kPartialFullMs}, {1, 20, kEmptyReloadMs}, {1, 21, kSecondReloadMs}};
    return g;
}
const char* kMakeRecordings = "the main session's allrec over the MP7's reloads in Comrades, 2026-12-09: copy build\\survey\\MP7_partial.bin and "
                              "MP7_empty.bin from the main checkout's build\\survey (docs/research/street-guns.md)";
const char* kMakeMesh = "build\\gamesounds.exe --mesh weapons/mp7/mp7_1p_mesh --out build\\gamemesh\\mp7_1p_mesh";
const char* kMakeMags = "build\\gamesounds.exe --mesh weapons/mp7/mp7_regularmag_1p_mesh --out build\\gamemesh\\mp7_1p_mesh, and "
                        "weapons/mp7/mp7_extendedmag_1p_mesh the same";
const recoilguns::Row* RecoilRow() {
    for (const recoilguns::Row& r : recoilguns::kRows)
        if (std::strcmp(r.name, "MP7") == 0)
            return &r;
    return nullptr;
}
// Its body's bones' rests on the frame as 3x4s, by palette entry (the depth pass's the same four).
void Rests(float out[4][12]) {
    const float identity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    for (int e = 0; e < 4; ++e)
        std::memcpy(out[e], identity, sizeof(identity));
    out[kHandleBone][3] = kHandleRest[0], out[kHandleBone][7] = kHandleRest[1], out[kHandleBone][11] = kHandleRest[2];
    std::memcpy(out[kStockBone], kStockRest, sizeof(kStockRest));
    out[kTriggerBone][3] = kTriggerRest[0], out[kTriggerBone][7] = kTriggerRest[1], out[kTriggerBone][11] = kTriggerRest[2];
}

// ---------------------------------------------------------------- T: the rows

void T1() {
    const handmag::Gun& g = kMag;
    auto same = [](const float* a, const float* b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; };
    const bool draws = kBody == 24186 && kBodyStart == 0 && kDepth == 24294 && kDotsCount == 108 && kDotsStart == kBody &&
                       kIndexBytes == 2 * (kBody + kDotsCount + kDepth) && kHandleBone == 0 && kStockBone == 1 && kTriggerBone == 2 && kFrameBone == 3;
    // The stock's rest a turn (determinant 1, rigid) of 90 degrees about x; its magazine's and its rounds' seats the same turn of 13.9 degrees about x.
    const float stockTurn = std::acos(std::clamp((kStockRest[0] + kStockRest[5] + kStockRest[10] - 1.0f) * 0.5f, -1.0f, 1.0f)) / kDegree;
    const float magTurn = std::acos(std::clamp((kMagRest[0] + kMagRest[5] + kMagRest[10] - 1.0f) * 0.5f, -1.0f, 1.0f)) / kDegree;
    bool seats = std::fabs(Determinant(kStockRest) - 1.0f) < 1e-4f && OffTurn(kStockRest) < 1e-4f && Near(stockTurn, 90.0f, 0.01f) &&
                 std::fabs(Determinant(kMagRest) - 1.0f) < 1e-4f && OffTurn(kMagRest) < 1e-4f && Near(magTurn, 13.93f, 0.02f) &&
                 kMagRest[6] > 0.0f && kMagRest[9] < 0.0f;  // (bottom back, as the grip is raked)
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            seats = seats && kRoundsRest[i * 4 + j] == kMagRest[i * 4 + j];
    const bool mags = kMagIndexBytes == 2 * (kRoundsCount + kMagCount + kMagDepthCount) && kMagStart == kRoundsStart + kRoundsCount &&
                      kMagDepthStart == kMagDepthCount && kMagDepthCount == kRoundsCount + kMagCount && kExtIndexBytes == 2 * (kExtMagCount + kExtRoundsCount + kExtDepthCount) &&
                      kExtRoundsStart == kExtMagStart + kExtMagCount && kExtDepthStart == kExtDepthCount && kExtDepthCount == kExtMagCount + kExtRoundsCount &&
                      kMagBone == 0 && kRoundsBone == 0 && kDepthMagBone == 1 && kDepthRoundsBone == 0 && kExtMagBone == 0 && kExtRoundsBone == 0 &&
                      kExtDepthMagBone == 0 && kExtDepthRoundsBone == 1 && kExtBoxMax[1] == kBoxMax[1] && kExtBoxMin[1] < kBoxMin[1];
    const bool sights = kUp == 0.0f && kRight == 0.0f && kSights[0] == kMuzzle[0] && kSights[2] == kMuzzle[2] && kRearDotZ < kFrontDotZ &&
                        kFrontDotZ < kMuzzle[2] && kEyeZ < kRearDotZ && kRearZ > kEyeZ && kRearZ < kRearDotZ && kDataFlash[2] < kMuzzle[2] &&
                        kScanForward[2] == 1.0f;
    const bool measured = kPalmsMeasured && kEyeMeasured && kKickMeasured && kReloadMeasured && kKickCutMs == 31;
    const bool block = g.button && g.noKnock && !g.boltCatch && g.seatChambers && !g.straight && g.rockIn == 0.0f && g.kickLever == 0.0f && g.belt == nullptr &&
                       g.hold == magposes::kMp7Hold && g.fingers == magposes::kMp7Fingers && g.leverHold == magposes::kMp7LeverHold && g.leverFingers == magposes::kMp7LeverFingers && g.leverUnderHold == nullptr &&
                       g.way == &kWay && kWay.offCount == 17 && kWay.onCount == 8 && kWay.free == 0.08f && same(g.top, kTop) && same(g.grab, kGrab) && same(g.paddle, kHeel) && same(g.hook, kHook) && same(g.lever, kLever) &&
                       g.leverTravel == kLeverTravel && g.mouth == -kWay.free && g.release[0] == 0.0f && g.release[1] == 0.0f && g.release[2] == 0.0f && kBoltRelease[0] > 0.0f &&
                       kGrab[1] < kTop[1] && kHook[2] > kTop[2] && kHeel[2] < kGrab[2] && kMouth < 0.0f && std::strstr(kReloadDoc, "Z2") != nullptr;
    const bool rows = kSpreadRow == sg553rows::kSpreadRow + 1 && kSpeed == 390.0f && std::strcmp(kShape, "mp7") == 0;
    const bool counts = kPartialFullMs > 0 && kEmptyReloadMs < kSecondReloadMs;
    // Its waves' clips in their order, each inside its wave; its recordings' moments in them (each wave's 0 in its recording's time: 60 ms): the old one
    // off its seat in mag_out's, the fresh one home in mag_in's and mag_in_bolt's, the count full between the home and the bolt's slam.
    const bool waves = kMagOutFrom > 0.0 && kMagOutFrom < kMagOutTo && kMagOutTo < kMagInBoltFrom && kMagInBoltFrom < kBoltFrom && kBoltFrom < kBoltTo &&
                       kBoltTo == kMagInBoltTo && kMagInBoltTo < kLongWave && kMagInFrom < kMagInTo && kMagInTo < kShortWave && kShortWave < kLongWave;
    const double off = kEmptyOff - kLongStart, home = kEmptyHome - kLongStart, count = kEmptyCount - kLongStart, shortHome = kPartialHome - kShortStart;
    const bool moments = off >= kMagOutFrom && off <= kMagOutTo && home >= kMagInBoltFrom && home <= kBoltFrom - 0.2 && count > home && count <= kBoltFrom + 0.06 &&
                         count >= kBoltFrom - 0.06 && shortHome >= kMagInFrom && shortHome <= kMagInTo && kPartialOff < kPartialHome;
    char what[1100];
    std::snprintf(what, sizeof(what), "its draws and bones %d; its rests: the stock turned %.2f degrees about x, its magazine's and its rounds' seats %.2f, rigid %d; "
                                      "its magazines' draws (the regular one's three, the extended one's three, their bones) %d; its sights along z at the muzzle, the "
                                      "eye behind the rear sight %d; palms, eye, reload and kick (a burst's cut at %d ms) measured %d; a button gun's block with its own fitted "
                                      "hold and way (17 rows off, 8 on, free 8 cm), no bolt catch, a fresh one home chambering %d; its spread row %zu (the SG 553's + 1), 390 m/s, \"mp7\" %d; its counts' moments %d; "
                                      "its clips in order in its waves %d, its recorded reloads' moments in them (off %.3f, home %.3f, its count full %.3f of the long one; home "
                                      "%.3f of the short one) %d",
                  draws, stockTurn, magTurn, seats, mags, sights, kKickCutMs, measured, block, kSpreadRow, rows, counts, waves, off, home, count, shortHome, moments);
    Check(draws && seats && mags && sights && measured && block && rows && counts && waves && moments, "T1", what);
}

// ---------------------------------------------------------------- R, and M1's recordings: the game's own hands, counts and kick

Palms g_dimaPalms[2];  // R1's, for D1
bool g_haveDima[2] = {};

void R1(const std::vector<Frame>& frames, const std::vector<size_t>& body, const std::vector<size_t>& still, const GunSpec& g, int rec) {
    Palms p;
    const bool have = RestPalms(frames, body, still, g, kDima, g.frame, p);
    const float rOff = Distance(p.right, kRightPalm), lOff = Distance(p.left, kLeftPalm);
    float nearest = 1e9f;
    int nearestEntry = -1;
    for (int e = 0; e < g.bodyEntries; ++e) {
        if (e == g.frame)
            continue;
        Palms q;
        if (!RestPalms(frames, body, still, g, kDima, e, q))
            continue;
        const float off = std::min(Distance(q.right, kRightPalm), Distance(q.left, kLeftPalm));
        if (off < nearest)
            nearest = off, nearestEntry = e;
    }
    g_dimaPalms[rec] = p, g_haveDima[rec] = have;
    char what[600];
    std::snprintf(what, sizeof(what), "%s: Dima's palms on the frame over %d still frames before the first shot: right (%.4f %.4f %.4f), %.2f mm off the row's; left "
                                      "(%.4f %.4f %.4f), %.2f mm off; spread %.2f mm (0.5 at most); read on another entry the nearest %.1f mm off (%s; over 5 mm wanted)",
                  g.recordings[rec], p.frames, p.right[0], p.right[1], p.right[2], rOff * 1000.0f, p.left[0], p.left[1], p.left[2], lOff * 1000.0f,
                  p.spread * 1000.0f, nearest * 1000.0f, nearestEntry >= 0 ? g.entryNames[nearestEntry] : "none");
    Check(have && p.frames >= 20 && p.spread <= 0.0005f && rOff <= 0.001f && lOff <= 0.001f && nearest > 0.005f && nearestEntry >= 0, "R1", what);
}

void R2(const std::vector<Frame>& frames, const std::vector<size_t>& body, const std::vector<size_t>& still, const std::vector<size_t>& shots, const GunSpec& g,
        int rec) {
    float rows[4][12];
    Rests(rows);
    float restOff = 0.0f, restTurn = 0.0f;
    const char* worst = "none";
    float rest[4][12];
    for (int e = 0; e < g.bodyEntries; ++e) {
        RestOn(frames, body, still, g, e, rest[e]);
        const float off = PlaceApart(rest[e], rows[e]), turn = TurnBetween(rest[e], rows[e]);
        if (off * 100.0f + turn / kDegree > restOff * 100.0f + restTurn / kDegree)
            worst = g.entryNames[e];
        restOff = std::max(restOff, off), restTurn = std::max(restTurn, turn);
    }
    const int fireFrom = shots.empty() ? 0 : frames[body[shots.front()]].ms - 50, fireTo = shots.empty() ? 0 : frames[body[shots.back()]].ms + 150;
    int stray = 0;
    std::string seen;
    for (int e = 0; e < g.bodyEntries; ++e) {
        if (e == g.frame)
            continue;
        const auto exempt = [&](int ms) { return e == g.trigger && ms >= fireFrom && ms <= fireTo; };
        for (const Stretch& s : Moves(frames, body, g, e, rest[e], exempt)) {
            char one[160];
            std::snprintf(one, sizeof(one), "%s%s %d-%d ms (%.1f mm at %d)", seen.empty() ? "" : "; ", g.entryNames[e], s.fromMs, s.toMs, s.furthest * 1000.0f,
                          s.furthestMs);
            seen += one;
            ++stray;
        }
    }
    char what[900];
    std::snprintf(what, sizeof(what), "%s: every entry's rest on the frame the rows' (the stock turned) to %.3f mm and %.4f degrees (0.1, 0.01 wanted; the furthest: %s); "
                                      "off its rest but the trigger while firing: %s",
                  g.recordings[rec], restOff * 1000.0f, restTurn / kDegree, worst, seen.empty() ? "nothing" : seen.c_str());
    Check(restOff <= 0.0001f && restTurn <= 0.01f * kDegree && stray == 0, "R2", what);
}

void R3(const std::vector<Frame>& frames, const std::vector<size_t>& body, const std::vector<size_t>& shots, const GunSpec& g, int rec) {
    std::vector<size_t> burst;  // (its first burst: held fire over the reload that follows it would be none of its own)
    for (size_t at : shots) {
        if (!burst.empty() && frames[body[at]].ms - frames[body[burst.back()]].ms > 250)
            break;
        burst.push_back(at);
    }
    const Kick k = KickOf(frames, body, burst, g);
    const recoilguns::Row* row = RecoilRow();
    const int cut = k.secondMs - k.firstMs, wanted = rec == 0 ? kKickCutMs : kEmptyCutMs;
    // Cut before a rifle's first round peaks (the recorded guns' 31 to 78 ms): no first round of its own here; its own is MP7_single.bin's (Singles).
    const bool own = row && row->body == kBody && row->shape && std::strcmp(row->shape, kShape) == 0 && row->kind == recoil::Kind::kSmg &&
                     row->speed == kSpeed && Near(row->kick.back.peak, 0.0175f, 1e-6f) && Near(row->kick.rise.peak, 2.21f, 1e-6f) &&
                     (rec == 0 || std::fabs(k.held - row->kick.heldShare * row->kick.back.peak) < 0.0005f);
    char what[600];
    std::snprintf(what, sizeof(what), "%s: the second round counted %d ms after the first (%d wanted): its first round's kick cut at %.3f cm back (at %d ms), %.3f "
                                      "degrees up (at %d ms), no first round of its own there; held fire %.2f cm; recoilguns.h's row its own recording's (1.75 cm, 2.21 "
                                      "degrees, held share %.2f), on its body %u and shape \"mp7\" %d",
                  g.recordings[rec], cut, wanted, k.back * 100.0f, k.backMs, k.rise / kDegree, k.riseMs, k.held * 100.0f, row ? row->kick.heldShare : 0.0f,
                  row ? row->body : 0u, own);
    Check(k.ok && std::abs(cut - wanted) <= 1 && cut < 47 && k.backMs <= cut && k.riseMs <= cut && kKickMeasured && own, "R3", what);
}
// MP7_single.bin: every round on its own (the next over 0.5 s on), each read as KickOf's first round; the middle one's numbers the row's.
void Singles(const std::string& dir, const GunSpec& g) {
    const std::string path = dir + "\\survey\\MP7_single.bin";
    std::vector<Frame> frames;
    if (!Load(path, frames)) {
        Skip("R3", "no " + path + " (" + kMakeRecordings + ")");
        return;
    }
    const std::vector<size_t> body = WithBody(frames, g);
    const std::vector<size_t> shots = Shots(frames, body, g);
    std::vector<float> back, rise;
    bool alone = true, inTime = true;
    for (size_t s = 0; s + 1 < shots.size(); ++s) {
        const Kick k = KickOf(frames, body, {shots[s], shots[s + 1]}, g);
        alone = alone && k.ok && k.secondMs - k.firstMs > 500 && k.rounds == 2;
        inTime = inTime && k.backMs >= 16 && k.backMs <= 63 && k.riseMs >= 31 && k.riseMs <= 94;
        back.push_back(k.back * 100.0f), rise.push_back(k.rise / kDegree);
    }
    std::sort(back.begin(), back.end()), std::sort(rise.begin(), rise.end());
    const size_t n = back.size(), mid = n / 2;
    const bool together = n >= 4 && back[0] > 1.6f && back[n - 1] < 1.9f && rise[0] > 2.0f && rise[n - 1] < 3.1f;
    char what[400];
    std::snprintf(what, sizeof(what), "MP7_single: %zu rounds each on its own %d: back %.2f to %.2f cm (the middle %.2f), up %.2f to %.2f degrees (the middle %.2f), their "
                                      "peaks at a first round's times %d; kick.tsv's row 1.75 and 2.27",
                  n, alone, n ? back[0] : 0.0f, n ? back[n - 1] : 0.0f, n ? back[mid] : 0.0f, n ? rise[0] : 0.0f, n ? rise[n - 1] : 0.0f, n ? rise[mid] : 0.0f, inTime);
    Check(alone && inTime && together && std::fabs(back[mid] - 1.75f) < 0.06f && std::fabs(rise[mid] - 2.27f) < 0.15f, "R3", what);
}

void R4(const std::vector<Frame>& frames, const std::vector<size_t>& body, const GunSpec& g, int rec) {
    const recoilguns::Row* row = RecoilRow();
    const std::vector<CountRise> rises = Rises(frames, body, g);
    std::vector<Rise> want;
    for (const Rise& r : g.rises)
        if (r.recording == rec)
            want.push_back(r);
    bool ok = row && rises.size() == want.size();
    std::string seen;
    for (size_t i = 0; i < rises.size(); ++i) {
        char one[80];
        std::snprintf(one, sizeof(one), "%s%d to %d at %d ms", seen.empty() ? "" : ", ", rises[i].from, rises[i].to, rises[i].ms);
        seen += one;
        if (i < want.size())
            ok = ok && rises[i].to == want[i].to && std::abs(rises[i].ms - want[i].atMs) <= 16;
    }
    if (row && ok)
        ok = rec == 0 ? rises[0].to == row->magazine && rises[0].from > 0
                      : rises[0].from == 0 && rises[0].to == row->magazine - 1 && rises[1].to == row->magazine;
    char what[400];
    std::snprintf(what, sizeof(what), "%s: the count's rises %s (wanted %s); recoilguns.h's magazine %d", g.recordings[rec], seen.empty() ? "none" : seen.c_str(),
                  rec == 0 ? "to 21 at 6.719 s, full" : "to 20 at 4.891 s, none chambered, then to 21 at 10.172", row ? row->magazine : -1);
    Check(ok, "R4", what);
}

// The depth pass's entries the body's every frame; none of its magazines' draws (nor anything else with their counts and starts).
void M1Recording(const std::vector<Frame>& frames, const std::vector<size_t>& body, const GunSpec& g, int rec) {
    long depthFrames = 0, magDraws = 0;
    float worst = 0.0f;
    const unsigned mags[6][2] = {{kRoundsCount, kRoundsStart}, {kMagCount, kMagStart}, {kMagDepthCount, kMagDepthStart},
                                 {kExtMagCount, kExtMagStart}, {kExtRoundsCount, kExtRoundsStart}, {kExtDepthCount, kExtDepthStart}};
    for (const Frame& f : frames)
        for (const Record& r : f.records)
            for (const auto& m : mags)
                magDraws += r.head[0] == static_cast<int32_t>(m[0]) && r.head[3] == static_cast<int32_t>(m[1]);
    for (size_t k : body) {
        const Frame& f = frames[k];
        const Record* b = Find(f, g.body, g.bodyStart, g.bodyEntries);
        const Record* d = Find(f, g.depth, g.depth, g.depthEntries);
        if (!d)
            continue;
        ++depthFrames;
        for (int e = 0; e < g.bodyEntries; ++e)
            for (int i = 0; i < 12; ++i)
                worst = std::max(worst, std::fabs(Entry(*d, e)[i] - Entry(*b, e)[i]));
    }
    char what[300];
    std::snprintf(what, sizeof(what), "%s: %zu frames with the body; the depth pass in %ld, its four entries the body's to %.1e; draws with its magazines' counts and "
                                      "starts: %ld (none: the swap carried the AS Val's unlock)",
                  g.recordings[rec], body.size(), depthFrames, worst, magDraws);
    Check(body.size() > 500 && depthFrames == static_cast<long>(body.size()) && worst <= 1e-5f && magDraws == 0, "M1", what);
}

void Recordings(const std::string& dir, const GunSpec& g) {
    for (int rec = 0; rec < 2; ++rec) {
        const std::string path = dir + "\\survey\\" + g.recordings[rec] + ".bin";
        std::vector<Frame> frames;
        if (!Load(path, frames)) {
            for (const char* row : {"R1", "R2", "R3", "R4", "M1"})
                Skip(row, "no " + path + " (" + kMakeRecordings + ")");
            continue;
        }
        const std::vector<size_t> body = WithBody(frames, g);
        const std::vector<size_t> shots = Shots(frames, body, g);
        const std::vector<size_t> still = Still(frames, body, shots);
        R1(frames, body, still, g, rec);
        R2(frames, body, still, shots, g, rec);
        R3(frames, body, shots, g, rec);
        R4(frames, body, g, rec);
        M1Recording(frames, body, g, rec);
    }
    Singles(dir, g);
}

// ---------------------------------------------------------------- D1: Dima's recordings given the Marines' gloves

void D1(const std::string& dir, const GunSpec& g) {
    for (int rec = 0; rec < 2; ++rec) {
        const std::string in = dir + "\\survey\\" + g.recordings[rec] + ".bin", out = dir + "\\survey\\" + g.recordings[rec] + "_gloves.bin";
        FILE* a = nullptr;
        FILE* b = nullptr;
        if (fopen_s(&a, in.c_str(), "rb") || !a) {
            Skip("D1", "no " + in + " (" + kMakeRecordings + ")");
            continue;
        }
        if (fopen_s(&b, out.c_str(), "rb") || !b) {
            std::fclose(a);
            Skip("D1", "no " + out + " (build\\dimagloves.exe " + in + " " + out + ")");
            continue;
        }
        long kept = 0, added = 0, dima = 0, differ = 0, stray = 0, entriesOff = 0;
        Record r, s;
        bool cut = false;
        while (dimagloves::Read(a, r)) {
            if (!dimagloves::Read(b, s)) {
                cut = true;
                break;
            }
            if (std::memcmp(r.head, s.head, sizeof(r.head)) != 0 || r.bones != s.bones) {
                ++differ;
                continue;
            }
            ++kept;
            if (!dimagloves::Is(r, dimagloves::kDimaGloves))
                continue;
            ++dima;
            const long at = std::ftell(b);
            Record m;
            if (!dimagloves::Read(b, m) || m.head[0] != dimagloves::kMarineCount || m.head[3] != dimagloves::kMarineStart) {
                std::fseek(b, at, SEEK_SET);
                continue;
            }
            ++added;
            stray += m.head[1] != r.head[1] || m.head[2] != r.head[2] || m.head[6] != r.head[6] || m.head[4] != r.head[4] || m.head[5] != r.head[5];
            entriesOff += std::memcmp(Entry(m, kMarines.left), Entry(r, kDima.left), 48) != 0 || std::memcmp(Entry(m, kMarines.right), Entry(r, kDima.right), 48) != 0;
        }
        Record extra;
        const bool tail = !cut && !dimagloves::Read(b, extra);
        std::fclose(a);
        std::fclose(b);
        Palms marines;
        bool palms = false;
        float apart = 1.0f;
        std::vector<Frame> frames;
        if (Load(out, frames)) {
            const std::vector<size_t> body = WithBody(frames, g);
            const std::vector<size_t> still = Still(frames, body, Shots(frames, body, g));
            palms = RestPalms(frames, body, still, g, kMarines, g.frame, marines) && g_haveDima[rec];
            if (palms)
                apart = std::max(Distance(marines.right, g_dimaPalms[rec].right), Distance(marines.left, g_dimaPalms[rec].left));
        }
        char what[600];
        std::snprintf(what, sizeof(what), "%s: %ld records kept byte for byte (%ld differ, the end %s); %ld Marines' gloves' records added after %ld of Dima's (a frame "
                                          "with his fingers each), each its frame, eye, time and counts %s, its entries 1 and 37 his 4 and 7 bit for bit (%ld not); the "
                                          "palms read from them R1's to %.4f mm (0.01 wanted)",
                      out.c_str(), kept, differ, tail ? "as the recording's" : "NOT", added, dima, stray ? "NOT" : "", entriesOff, apart * 1000.0f);
        Check(kept > 1000 && differ == 0 && tail && added > 500 && added >= dima - dima / 50 && stray == 0 && entriesOff == 0 && palms && apart <= 1e-5f, "D1", what);
    }
}

// ---------------------------------------------------------------- M: the mesh

void M1(const std::string& dir) {
    const std::string files = dir + "\\gamemesh\\mp7_1p_mesh\\";
    const std::string bodyDump = ReadFile(files + "mesh_24186_0_dump.txt"), depthDump = ReadFile(files + "mesh_24294_24294_dump.txt"),
                      dotsDump = ReadFile(files + "mesh_108_24186_dump.txt");
    if (bodyDump.empty() || depthDump.empty() || dotsDump.empty()) {
        Skip("M1", "no MP7 dumps in " + files + " (" + kMakeMesh + ")");
        return;
    }
    const std::vector<int> body = Skeleton(bodyDump), depth = Skeleton(depthDump), dots = Skeleton(dotsDump);
    const bool lines = body == std::vector<int>{4, 2, 3, 1} && depth == body && dots == std::vector<int>{1} && dots[0] == body[kFrameBone];
    const bool sizes = SizeOf(bodyDump, "ib") == static_cast<long>(kIndexBytes) && SizeOf(bodyDump, "vb 0") == static_cast<long>(kVertexBytes) &&
                       SizeOf(depthDump, "ib") == static_cast<long>(kIndexBytes) && SizeOf(dotsDump, "vb 0") == static_cast<long>(kVertexBytes);
    const Mesh m = LoadMesh(files + "mesh_24186_0_", kBody, kBodyStart);
    int per[8] = {};
    for (int b : m.bone)
        if (b >= 0 && b < 8)
            ++per[b];
    const int most = static_cast<int>(std::max_element(per, per + 4) - per);
    // Its magazines (sockets of their own: their buffers' sizes, their palettes Wep_Mag 7 and Wep_Mag_Ammo 8 where the rows have them).
    struct MagDraw {
        unsigned count, start;
        int magEntry, roundsEntry;
        unsigned ib, vb;
    };
    const MagDraw magDraws[] = {{kRoundsCount, kRoundsStart, -1, kRoundsBone, kMagIndexBytes, kMagVertexBytes},
                                {kMagCount, kMagStart, kMagBone, -1, kMagIndexBytes, kMagVertexBytes},
                                {kMagDepthCount, kMagDepthStart, kDepthMagBone, kDepthRoundsBone, kMagIndexBytes, kMagVertexBytes},
                                {kExtMagCount, kExtMagStart, kExtMagBone, -1, kExtIndexBytes, kExtVertexBytes},
                                {kExtRoundsCount, kExtRoundsStart, -1, kExtRoundsBone, kExtIndexBytes, kExtVertexBytes},
                                {kExtDepthCount, kExtDepthStart, kExtDepthMagBone, kExtDepthRoundsBone, kExtIndexBytes, kExtVertexBytes}};
    int magsThere = 0, magsRight = 0;
    for (const MagDraw& d : magDraws) {
        const std::string dump = ReadFile(files + "mesh_" + std::to_string(d.count) + "_" + std::to_string(d.start) + "_dump.txt");
        if (dump.empty())
            continue;
        ++magsThere;
        const std::vector<int> s = Skeleton(dump);
        magsRight += s.size() == 2 && (d.magEntry < 0 || s[d.magEntry] == 7) && (d.roundsEntry < 0 || s[d.roundsEntry] == 8) &&
                     SizeOf(dump, "ib") == static_cast<long>(d.ib) && SizeOf(dump, "vb 0") == static_cast<long>(d.vb);
    }
    char what[700];
    std::snprintf(what, sizeof(what), "the skeleton lines (the body %d %d %d %d: Wep_Slide, Wep_Extra, Wep_Trigger, Wep_Root; the depth pass the same, its dots %d) %d; the "
                                      "buffers %u and %u bytes %d; the body's vertices by entry %d %d %d %d, the most the frame's (%d) %d; its magazines' six draws: %d "
                                      "there, %d with Wep_Mag and Wep_Mag_Ammo where the rows have them and their buffers' sizes",
                  body.size() > 3 ? body[0] : -1, body.size() > 3 ? body[1] : -1, body.size() > 3 ? body[2] : -1, body.size() > 3 ? body[3] : -1,
                  dots.empty() ? -1 : dots[0], lines, kIndexBytes, kVertexBytes, sizes, per[0], per[1], per[2], per[3], kFrameBone, m.ok && most == kFrameBone,
                  magsThere, magsRight);
    if (magsThere < 6)
        Skip("M1", "not all of the MP7's magazines' dumps in " + files + " (" + kMakeMags + ")");
    Check(lines && sizes && m.ok && most == kFrameBone && magsRight == magsThere, "M1", what);
}

void M2(const std::string& dir) {
    const std::string files = dir + "\\gamemesh\\mp7_1p_mesh\\";
    float rests[4][12];
    Rests(rests);
    const float* restOf[4] = {rests[0], rests[1], rests[2], rests[3]};
    const Mesh m = LoadMesh(files + "mesh_24186_0_", kBody, kBodyStart, restOf, 4);
    if (!m.ok) {
        Skip("M2", "no MP7 body dump " + files + "mesh_24186_0_* (" + kMakeMesh + ")");
        return;
    }
    // The muzzle: the frame's furthest forward, and the middle of its last centimetre.
    const Box frame = BoxOf(m, [](const float*, int b) { return b == kFrameBone; });
    const Box ring = BoxOf(m, [&](const float* q, int b) { return b == kFrameBone && q[2] > frame.hi[2] - 0.010f; });
    const float ringX = (ring.lo[0] + ring.hi[0]) * 0.5f, ringY = (ring.lo[1] + ring.hi[1]) * 0.5f;
    const bool muzzle = Near(frame.hi[2], kMuzzle[2], 0.001f) && Near(ringX, kMuzzle[0], 0.001f) && Near(ringY, kMuzzle[1], 0.001f);
    // The port: inside the frame's outline at its place, on the gun's right.
    const Box outline = BoxOf(m, [](const float* q, int b) { return b == kFrameBone && std::fabs(q[2] - kPort[2]) < 0.01f && std::fabs(q[1] - kPort[1]) < 0.01f; });
    const bool port = outline.n > 0 && kPort[0] > outline.lo[0] && kPort[0] < outline.hi[0] && kPort[0] < 0.0f;
    // The T handle's bar: its ears out of both sides (past 1 cm), their middle.
    const Box ears = BoxOf(m, [](const float* q, int b) { return b == kHandleBone && std::fabs(q[0]) > 0.01f; });
    const float bar[3] = {(ears.lo[0] + ears.hi[0]) * 0.5f, (ears.lo[1] + ears.hi[1]) * 0.5f, (ears.lo[2] + ears.hi[2]) * 0.5f};
    const bool handle = ears.n > 20 && Distance(bar, kLever) <= 0.001f;
    // The rear sight's ears: the first of the gun within 1 cm of its sights' line ahead of the eye.
    float first = 9.0f;
    for (size_t v = 0; v < m.bone.size(); ++v) {
        const float* q = m.At(v);
        if (q[2] > kEyeZ && std::fabs(q[0] - kSights[0]) < 0.01f && std::fabs(q[1] - kSights[1]) < 0.01f)
            first = std::min(first, q[2]);
    }
    const bool rear = Near(first, kRearZ, 0.001f);
    // The release: on the receiver's left side there (the frame's vertices within 1 cm of its height and length: their furthest left).
    const Box side = BoxOf(m, [](const float* q, int b) {
        return b == kFrameBone && std::fabs(q[2] - kBoltRelease[2]) < 0.01f && std::fabs(q[1] - kBoltRelease[1]) < 0.01f;
    });
    const bool release = side.n > 0 && Near(side.hi[0], kBoltRelease[0], 0.001f);
    // The magazines: in their own vertices' space, and the regular one seated by its rest (its rounds by theirs), with the grip.
    const float* magRests[2] = {kMagRest, kRoundsRest};     // (576/468 and 816/0: the magazine its entry 0)
    const float* roundsRests[2] = {kRoundsRest, kMagRest};  // (468/0: the rounds its entry 0)
    const Mesh magOwn = LoadMesh(files + "mesh_576_468_", kMagCount, kMagStart), extOwn = LoadMesh(files + "mesh_816_0_", kExtMagCount, kExtMagStart);
    const Mesh mag = LoadMesh(files + "mesh_576_468_", kMagCount, kMagStart, magRests, 2), ext = LoadMesh(files + "mesh_816_0_", kExtMagCount, kExtMagStart, magRests, 2);
    const Mesh rounds = LoadMesh(files + "mesh_468_0_", kRoundsCount, kRoundsStart, roundsRests, 2);
    if (!magOwn.ok || !extOwn.ok || !rounds.ok) {
        Skip("M2", "no MP7 magazine dumps in " + files + " (" + kMakeMags + ")");
        char what[600];
        std::snprintf(what, sizeof(what), "the frame's furthest z %.4f, its last centimetre's middle (%.4f %.4f): the muzzle %d; the port inside the frame on its right %d; "
                                          "the T handle's bar (%.4f %.4f %.4f) %d; the rear ears at z %.4f (the rows' %.4f) %d; the release on the left side (x %.4f) %d",
                      frame.hi[2], ringX, ringY, muzzle, port, bar[0], bar[1], bar[2], handle, first, kRearZ, rear, side.hi[0], release);
        Check(muzzle && port && handle && rear && release, "M2", what);
        return;
    }
    const Box own = BoxOf(magOwn, [](const float*, int b) { return b == kMagBone; }), extBox = BoxOf(extOwn, [](const float*, int b) { return b == kExtMagBone; });
    float boxOff = 0.0f;
    for (int i = 0; i < 3; ++i)
        boxOff = std::max({boxOff, std::fabs(own.lo[i] - kBoxMin[i]), std::fabs(own.hi[i] - kBoxMax[i]), std::fabs(extBox.lo[i] - kExtBoxMin[i]),
                           std::fabs(extBox.hi[i] - kExtBoxMax[i])});
    const Box seated = BoxOf(mag, [](const float*, int b) { return b == kMagBone; });
    const Box tops = BoxOf(mag, [&](const float* q, int b) { return b == kMagBone && q[1] > seated.hi[1] - 0.004f; });
    const Box base = BoxOf(mag, [&](const float* q, int b) { return b == kMagBone && q[1] < seated.lo[1] + 0.01f; });
    const float topMiddle[3] = {(tops.lo[0] + tops.hi[0]) * 0.5f, seated.hi[1], (tops.lo[2] + tops.hi[2]) * 0.5f};
    const float grab[3] = {(base.lo[0] + base.hi[0]) * 0.5f, (base.lo[1] + base.hi[1]) * 0.5f, (base.lo[2] + base.hi[2]) * 0.5f};
    const float corner[3] = {0.0f, kBoxMax[1], kBoxMax[2]};
    float hook[3];
    Apply(kMagRest, corner, hook);
    const float heelCorner[3] = {0.0f, seated.lo[1], seated.lo[2]};
    // Its mouth: its top drawn down its own rake (the seat's y axis) this far clears the grip's lowest (the frame's vertices under the receiver there).
    const Box grip = BoxOf(m, [&](const float* q, int b) { return b == kFrameBone && q[2] > seated.lo[2] - 0.01f && q[2] < seated.hi[2] + 0.01f && q[1] < -0.05f; });
    const float cleared = kTop[1] + kMouth * kMagRest[5];
    const Box roundsBox = BoxOf(rounds, [](const float*, int b) { return b == kRoundsBone; });
    const Box extSeated = BoxOf(ext, [](const float*, int b) { return b == kExtMagBone; });
    const bool magOk = boxOff <= 0.001f && Distance(topMiddle, kTop) <= 0.001f && Distance(grab, kGrab) <= 0.001f && Distance(hook, kHook) <= 0.001f &&
                       Distance(heelCorner, kHeel) <= 0.005f && grip.n > 0 && Near(cleared, grip.lo[1], 0.001f) && seated.Holds(roundsBox.lo, 0.0005f) &&
                       seated.Holds(roundsBox.hi, 0.0005f) && Near(extSeated.hi[1], seated.hi[1], 0.001f) && extSeated.lo[1] < seated.lo[1] - 0.05f;
    char what[1500];
    std::snprintf(what, sizeof(what), "the frame's furthest z %.4f, its last centimetre's middle (%.4f %.4f): the muzzle %d; the port inside the frame on its right %d; "
                                      "the T handle's bar (%.4f %.4f %.4f) %d; the rear ears at z %.4f (the rows' %.4f) %d; the release on the left side (x %.4f) %d; the "
                                      "magazines' own boxes the rows' to %.2f mm; seated: its top (%.4f %.4f %.4f), its grab at its base (%.4f %.4f %.4f), its hook "
                                      "(%.4f %.4f %.4f), its heel %.1f mm from its back bottom corner, its top drawn %.0f mm down its rake at y %.4f, the grip's lowest "
                                      "%.4f; its rounds inside it; the extended one's top %.4f, its bottom %.4f (the regular's %.4f): %d",
                  frame.hi[2], ringX, ringY, muzzle, port, bar[0], bar[1], bar[2], handle, first, kRearZ, rear, side.hi[0], release, boxOff * 1000.0f,
                  topMiddle[0], topMiddle[1], topMiddle[2], grab[0], grab[1], grab[2], hook[0], hook[1], hook[2], Distance(heelCorner, kHeel) * 1000.0f,
                  -kMouth * 1000.0f, cleared, grip.lo[1], extSeated.hi[1], extSeated.lo[1], seated.lo[1], magOk);
    Check(muzzle && port && handle && rear && release && magOk, "M2", what);
}

// "24186: the view in its bone <b>: eye (x y z), forward (x y z), the game's FOV f" from the zoomed scan.
bool ViewLine(const std::string& text, int bone, float* eye, float* forward, float& fov) {
    char head[64];
    std::snprintf(head, sizeof(head), "%u: the view in its bone %d: eye (", kBody, bone);
    const size_t at = text.find(head);
    if (at == std::string::npos)
        return false;
    return std::sscanf(text.c_str() + at + std::strlen(head), "%f %f %f), forward (%f %f %f), the game's FOV %f", &eye[0], &eye[1], &eye[2], &forward[0],
                       &forward[1], &forward[2], &fov) == 7;
}

void M3(const std::string& dir) {
    const std::string files = dir + "\\gamemesh\\mp7_1p_mesh\\";
    const Mesh dots = LoadMesh(files + "mesh_108_24186_", kDotsCount, kDotsStart);  // (on the frame, at rest the identity)
    const std::string scan = ReadFile(dir + "\\survey\\MP7_zoom.txt");
    float eye[3] = {}, forward[3] = {}, fov = 0.0f;
    const bool haveScan = !scan.empty() && ViewLine(scan, kFrameBone, eye, forward, fov);
    if (!dots.ok)
        Skip("M3", "no MP7 dots dump " + files + "mesh_108_24186_* (" + kMakeMesh + ")");
    if (!haveScan)
        Skip("M3", "no zoomed line in " + dir + "\\survey\\MP7_zoom.txt (the main session's drawscan 40, zoomed, in Comrades)");
    if (!dots.ok || !haveScan)
        return;
    // Its dots: the front one (its 13 vertices forward), the rear pair (either side): their middles.
    const Box front = BoxOf(dots, [](const float* q, int) { return q[2] > 0.3f; });
    const Box left = BoxOf(dots, [](const float* q, int) { return q[2] < 0.3f && q[0] > 0.0f; }), right = BoxOf(dots, [](const float* q, int) { return q[2] < 0.3f && q[0] < 0.0f; });
    const float fx = (front.lo[0] + front.hi[0]) * 0.5f, fy = (front.lo[1] + front.hi[1]) * 0.5f, fz = (front.lo[2] + front.hi[2]) * 0.5f;
    const float lx = (left.lo[0] + left.hi[0]) * 0.5f, rx = (right.lo[0] + right.hi[0]) * 0.5f;
    const float ry = (left.lo[1] + left.hi[1] + right.lo[1] + right.hi[1]) * 0.25f, rz = (left.lo[2] + left.hi[2] + right.lo[2] + right.hi[2]) * 0.25f;
    const float rearX = (lx + rx) * 0.5f;
    const float up = std::atan((ry - fy) / (fz - rz)) / kDegree, sideways = std::atan((rearX - fx) / (fz - rz)) / kDegree;
    const bool line = front.n == 13 && left.n == 13 && right.n == 13 && Near(fy, kSights[1], 0.001f) && Near(ry, kSights[1], 0.001f) && Near(fx, kSights[0], 0.001f) &&
                      Near(rearX, kSights[0], 0.001f) && Near(fz, kFrontDotZ, 0.001f) && Near(rz, kRearDotZ, 0.001f) && Near(lx, kRearDotX, 0.001f) &&
                      Near(-rx, kRearDotX, 0.001f) && std::fabs(up - kUp) <= 0.1f && std::fabs(sideways - kRight) <= 0.2f;
    // The eye on that line: its distance from it at its own z (the line level: its height and side), and the rows' own copy of the scan's line.
    const float lineY = fy + (ry - fy) * (fz - eye[2]) / (fz - rz), lineX = fx + (rearX - fx) * (fz - eye[2]) / (fz - rz);
    const float off = std::sqrt((eye[0] - lineX) * (eye[0] - lineX) + (eye[1] - lineY) * (eye[1] - lineY));
    bool rows = Near(fov, 40.0f, 0.01f) && Near(eye[2], kEyeZ, 0.0005f);
    for (int i = 0; i < 3; ++i)
        rows = rows && Near(eye[i], kScanEye[i], 0.0005f) && Near(forward[i], kScanForward[i], 0.0005f);
    // The same eye in its other bones: the frame's through each one's rest (the stock's a turn: read as the palette has it, rows).
    float rests[4][12];
    Rests(rests);
    float worstEye = 0.0f, worstForward = 0.0f;
    bool others = true;
    for (int b = 0; b < 3; ++b) {
        float e[3], f[3], v = 0.0f, inverse[12], want[3], wantForward[3];
        others = others && ViewLine(scan, b, e, f, v);
        if (!others)
            break;
        Invert(rests[b], inverse);
        Apply(inverse, eye, want);
        for (int i = 0; i < 3; ++i)
            wantForward[i] = inverse[i * 4] * forward[0] + inverse[i * 4 + 1] * forward[1] + inverse[i * 4 + 2] * forward[2];
        worstEye = std::max(worstEye, Distance(e, want));
        for (int i = 0; i < 3; ++i)
            worstForward = std::max(worstForward, std::fabs(f[i] - wantForward[i]));
    }
    char what[900];
    std::snprintf(what, sizeof(what), "its irons' two dots: the front (%.4f %.4f %.4f), the rear pair at x %.4f and %.4f, (%.4f %.4f %.4f) their middle: %.3f degrees up, "
                                      "%.3f sideways; the rows' line %d; the game's zoomed eye (%.3f %.3f %.3f), forward (%.4f %.4f %.4f), FOV %.2f: the rows' scan %d, "
                                      "%.2f mm off the dots' line (1.5 wanted: kEyeMeasured, its kHeldEyes row); in the handle's, the stock's and the trigger's bones "
                                      "the frame's through their rests to %.2f mm and %.4f %d",
                  fx, fy, fz, lx, rx, rearX, ry, rz, up, sideways, line, eye[0], eye[1], eye[2], forward[0], forward[1], forward[2], fov, rows, off * 1000.0f,
                  worstEye * 1000.0f, worstForward, others && worstEye <= 0.0015f && worstForward <= 0.002f);
    Check(line && rows && off <= 0.0015f && kEyeMeasured && others && worstEye <= 0.0015f && worstForward <= 0.002f, "M3", what);
}

// ---------------------------------------------------------------- B: its magazine by hand (skin.cpp's rules; their text pinned in S1)

// The hand on the T handle, against the mesh of M2.
void M4(const std::string& dir) {
    float rests[4][12];
    Rests(rests);
    const float* restOf[4] = {rests[0], rests[1], rests[2], rests[3]};
    const Mesh m = LoadMesh(dir + "\\gamemesh\\mp7_1p_mesh\\mesh_24186_0_", kBody, kBodyStart, restOf, 4);
    if (!m.ok) {
        Skip("M4", "no MP7 body dump " + dir + "\\gamemesh\\mp7_1p_mesh\\mesh_24186_0_* (" + kMakeMesh + ")");
        return;
    }
    meshdump::Mesh handle, rest;
    handle.pos = rest.pos = m.p;
    for (size_t t = 0; t + 2 < m.tri.size(); t += 3) {
        int on = 0;
        for (size_t c = 0; c < 3; ++c)
            on += m.bone[m.tri[t + c]] == kHandleBone;
        for (size_t c = 0; c < 3; ++c)
            (on == 3 ? handle : rest).tris.push_back(static_cast<int>(m.tri[t + c]));
    }
    const handinmesh::Piece handlePiece = handinmesh::PieceOf(handle), restPiece = handinmesh::PieceOf(rest);
    for (const bool dima : {false, true}) {
        const std::string what = dima ? "Dima's gloves" : "the Marines' gloves";
        handinmesh::Glove gloves[2];  // (the left, and the right itself: its mesh isn't the left's mirrored)
        const std::string his = dir + "\\gamemesh\\arms1p_rus_mesh";
        if (dima ? !handinmesh::LoadDimas(his, gloves[0]) || !handinmesh::LoadDimas(his, gloves[1], true)
                 : !handinmesh::LoadMarines(dir, gloves[0]) || !handinmesh::LoadMarines(dir, gloves[1], true)) {
            Skip("M4", what + ": no dump in " + dir + (dima ? " (gamemesh\\arms1p_rus_mesh: gamesounds --mesh)" : " (mesh_13755_15051_*: weapon.txt \"dump 13755 15051\")"));
            continue;
        }
        bool ok = true;
        std::string said;
        for (const int side : {0, 1}) {
            float made[12], left[12];
            const float (*fingers)[12] = nullptr;
            const float* hold = handmag::LeverHoldFor(kMag, side, false, made, &fingers);
            if (!hold || !fingers) {
                ok = false, said += side ? "; the right: no hand fitted on it" : "the left: no hand fitted on it";
                continue;
            }
            side ? handmag::MirrorHold(hold, 0.0f, left) : static_cast<void>(std::memcpy(left, hold, sizeof(left)));
            const handinmesh::Posed hand = handinmesh::Pose(gloves[side], fingers, left, side == 1);
            const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            const handinmesh::Depth on = handinmesh::Between(hand, handlePiece, still);
            handinmesh::Depth gun;
            for (int back = 0; back <= 6; ++back) {
                const float move[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -0.01f * static_cast<float>(back)};
                gun.Add(handinmesh::Between(hand, restPiece, move, 0.002f, 0.0f));
            }
            int onPart = 1, gunPart = 1;
            const float inHandle = on.Most(&onPart), inGun = gun.Most(&gunPart);
            ok = ok && inHandle <= 0.0015f && inGun <= 0.0015f && on.off[1] <= 0.001f && on.off[2] <= 0.001f;
            char text[300];
            std::snprintf(text, sizeof(text), "%s: %.2f mm into the handle or it into the hand (the %s), %.2f the gun over the travel (the %s); the index %.1f mm off the "
                                              "handle, the middle %.1f",
                          side ? "; the right" : "the left", inHandle * 1000.0f, handinmesh::kPartName[onPart], inGun * 1000.0f, handinmesh::kPartName[gunPart],
                          on.off[1] * 1000.0f, on.off[2] * 1000.0f);
            said += text;
        }
        Check(ok, "M4", (what + " on the T handle, at most (1.5 mm wanted, the two fingers 1 mm off at most): " + said).c_str());
    }
}

void B1() {
    // HeldMagGun: a row with reloadUnfitted and no standInReload gives no magazine (its reload the game's own) but for "unfitted 1". The MP7's reload is
    // measured (its own recorded reload, Z2): its row isn't reloadUnfitted, so its magazine is by hand wherever its row is on ("mp7 1"), X its drop.
    const bool fitted = kMag.hold == magposes::kMp7Hold && kMag.fingers == magposes::kMp7Fingers && kMag.way == &kWay && kMag.leverHold == magposes::kMp7LeverHold &&
                        kMag.leverFingers == magposes::kMp7LeverFingers && kMag.leverUnderHold == nullptr && kMag.rightLever[0].hold == magposes::kMp7LeverRightHold &&
                        kMag.rightLever[0].fingers == magposes::kMp7LeverRightFingers && !kMag.boltCatch && kMag.seatChambers;
    const bool reloadUnfitted = !kReloadMeasured, standInReload = false;
    const auto heldMagGun = [&](bool unfitted) { return reloadUnfitted && !standInReload && !unfitted ? nullptr : &kMag; };
    const bool given = heldMagGun(false) == &kMag && heldMagGun(true) == &kMag;
    char what[400];
    std::snprintf(what, sizeof(what), "its own fitted hold and way, its own fitted hand on the handle, the left's and the right's (kMp7Lever*), no bolt catch, a fresh one home chambering %d; its row not reloadUnfitted "
                                      "(kReloadMeasured true) %d: HeldMagGun gives it with or without unfitted 1 %d (\"%s\")",
                  fitted, !reloadUnfitted, given, kReloadDoc);
    Check(fitted && !reloadUnfitted && given, "B1", what);
}

void B2() {
    // skin.cpp's NoteMagDraws and the guard of HeldMagGun for a row with partRequired (kMp7Bones), as they are there: a clock in ms.
    struct Bones {
        unsigned partCount, partStart, partDepthCount, partDepthStart, roundsCount, roundsStart;
        unsigned altPartCount, altPartStart, altRoundsCount, altRoundsStart, altPartDepthCount, altPartDepthStart;
    };
    const Bones mag{kMagCount, kMagStart, kMagDepthCount, kMagDepthStart, kRoundsCount, kRoundsStart,
                    kExtMagCount, kExtMagStart, kExtRoundsCount, kExtRoundsStart, kExtDepthCount, kExtDepthStart};
    const auto isAlt = [&](unsigned count, unsigned start) {
        return (mag.altPartCount && count == mag.altPartCount && start == mag.altPartStart) ||
               (mag.altRoundsCount && count == mag.altRoundsCount && start == mag.altRoundsStart) ||
               (mag.altPartDepthCount && count == mag.altPartDepthCount && start == mag.altPartDepthStart);
    };
    unsigned long long part = 0, alt = 0;
    const auto note = [&](unsigned count, unsigned start, unsigned long long now) {
        if (mag.partCount && count == mag.partCount && start == mag.partStart)
            part = now;
        else if (isAlt(count, start))
            alt = now;
    };
    // (Since #78 the extended one is worked too, while it's the only one drawn: magvariant.h's choice, asked first.)
    const auto isLong = [&](unsigned long long now) { return magvariant::InGun(now, part, alt) == magvariant::Which::kLong; };
    const auto refuses = [&](unsigned long long now) { return !isLong(now) && (!part || now - part > 2000 || (alt && now - alt <= 2000)); };
    // None drawn: refused. Its rounds and its depth pass alone: still refused (they note nothing).
    bool ok = refuses(10000);
    note(kRoundsCount, kRoundsStart, 10000), note(kMagDepthCount, kMagDepthStart, 10000);
    ok = ok && refuses(10000) && part == 0 && alt == 0;
    // Its own magazine drawn: worked; 2 s on, still; 2.001 s on, refused.
    note(kMagCount, kMagStart, 10000);
    ok = ok && !refuses(10000) && !refuses(12000) && refuses(12001);
    // Drawn again, then the extended one's (each of its three draws): refused for 2 s from that draw, worked after.
    bool eachAlt = true;
    const unsigned alts[3][2] = {{kExtMagCount, kExtMagStart}, {kExtRoundsCount, kExtRoundsStart}, {kExtDepthCount, kExtDepthStart}};
    unsigned long long t = 20000;
    for (const auto& a : alts) {
        part = alt = 0;
        note(kMagCount, kMagStart, t);
        note(a[0], a[1], t + 100);
        eachAlt = eachAlt && refuses(t + 200) && refuses(t + 2000) && !refuses(t + 2050) && isLong(t + 2050);
        note(kMagCount, kMagStart, t + 2150);
        eachAlt = eachAlt && !refuses(t + 2200) && !isLong(t + 2200);
        t += 10000;
    }
    // The regular rounds (468/0) and the extended rounds (468/816): the same count, told apart by their starts.
    part = alt = 0;
    note(kRoundsCount, kRoundsStart, 50000);
    const bool apart = alt == 0 && part == 0 && kRoundsCount == kExtRoundsCount && kRoundsStart != kExtRoundsStart;
    char what[400];
    std::snprintf(what, sizeof(what), "its magazine by hand (once in) only with its own drawn in the last 2 s: none, its rounds or its depth pass alone refused, its own "
                                      "drawn worked till 2 s on %d; each of the extended one's three draws refuses both for 2 s, then the extended one is worked, then the regular again %d; the two rounds' draws (468) told apart by "
                                      "their starts %d",
                  ok, eachAlt, apart);
    Check(ok && eachAlt && apart, "B2", what);
}

// ---------------------------------------------------------------- O: its magazine drawn by the mod on a kit that brings none (ownmag.h, mp7rows.h kOwnMag)

// The build folder this program is in (its pieces and dumps, when the folder it's given has only the recordings).
std::string OwnBuild() {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string path = self;
    const size_t slash = path.find_last_of("\\/");
    path.resize(slash == std::string::npos ? 0 : slash);
    return path;
}
std::vector<uint8_t> Bytes(const std::string& path) {
    const std::string s = ReadFile(path);
    return std::vector<uint8_t>(s.begin(), s.end());
}
std::vector<uint8_t> Either(const std::string& dir, const std::string& name, std::string& at) {
    for (const std::string& folder : {dir, OwnBuild()}) {
        at = folder + "\\" + name;
        if (std::vector<uint8_t> bytes = Bytes(at); !bytes.empty())
            return bytes;
    }
    return {};
}
const char* kMakePiece = "build\\gamesounds.exe --parts";

// The game's mesh as its two buffers: the piece cut for the mod (parts\mp7_mag.bin), else the mesh's dump. Where from; empty: neither there.
std::string MagMesh(const std::string& dir, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices) {
    std::string at, why;
    if (ownmag::Unpack(kOwnMagPart, Either(dir, "parts\\mp7_mag.bin", at), vertices, indices, why))
        return at;
    vertices = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_576_468_vb0.bin", at), indices = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_576_468_ib.bin", at);
    return ownmag::Check(kOwnMagPart, vertices, indices, why) ? at : std::string();
}

void O1(const std::string& dir) {
    const ownmag::Part& part = kOwnMagPart;
    std::vector<uint8_t> vertices, indices, v, i;
    ownmagmade::Make(part, vertices, indices);
    std::string why, said;
    const std::vector<uint8_t> file = ownmag::Pack(part, vertices, indices, why);
    const bool round = file.size() == ownmag::FileBytes(part) && ownmag::Unpack(part, file, v, i, why) && v == vertices && i == indices;
    // What isn't that file whole, each refused.
    int refused = 0, tried = 0;
    const auto refuse = [&](std::vector<uint8_t> bytes) {
        ++tried;
        const bool no = !ownmag::Unpack(part, bytes, v, i, why) && !why.empty();
        refused += no;
        if (!no)
            said += " " + std::to_string(tried);
    };
    std::vector<uint8_t> other = file;
    other.pop_back(), refuse(other);                                             // 1 cut short
    other = file, other.push_back(0), refuse(other);                             // 2 longer
    other = file, other[sizeof(ownmag::Head) + 5000] ^= 1, refuse(other);        // 3 a byte of it changed
    other = file, other[7] = '2', refuse(other);                                 // 4 another version's
    other = file, other[24] ^= 1, refuse(other);                                 // 5 other draws in its head
    refuse({});                                                                  // 6 empty
    // ... and what isn't that mesh, never packed.
    const auto unpacked = [&](const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
        ++tried;
        const bool no = ownmag::Pack(part, a, b, why).empty() && !why.empty();
        refused += no;
        if (!no)
            said += " " + std::to_string(tried);
    };
    other = indices, other[part.section[1].start * 2] = 0xFF, other[part.section[1].start * 2 + 1] = 0x7F, unpacked(vertices, other);  // 7 a vertex not there
    other = vertices, other[8] = other[9] = other[10] = other[11] = 2, unpacked(other, indices);                                     // 8 a third bone
    other = vertices, ownmag::PutHalf(0.5f, other.data() + 2), unpacked(other, indices);                                             // 9 outside its box
    other = vertices, other.resize(other.size() - 48), unpacked(other, indices);                                                     // 10 another size
    char what[900];
    std::snprintf(what, sizeof(what), "the piece's file: a made-up mesh of its draws packed (%zu bytes) and read back the same %d; a file cut short, longer, changed, of "
                                      "another version or of other draws, and a mesh naming a vertex it hasn't, on a third bone, outside its box or of another size, "
                                      "refused %d of %d%s%s",
                  file.size(), round, refused, tried, said.empty() ? "" : ", not", said.c_str());
    Check(round && refused == tried && tried == 10, "O1", what);
    // The real one, cut from the game's own files: the dumps' bytes (gamesounds --mesh writes the same mesh's two buffers whole).
    std::string at, vb, ib;
    const std::vector<uint8_t> cut = Either(dir, "parts\\mp7_mag.bin", at), dumpV = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_576_468_vb0.bin", vb),
                               dumpI = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_576_468_ib.bin", ib);
    if (cut.empty()) {
        Skip("O1", "no parts\\mp7_mag.bin in " + dir + " or " + OwnBuild() + " (" + kMakePiece + ")");
        return;
    }
    const bool whole = ownmag::Unpack(part, cut, v, i, why);
    const uint32_t sum = whole ? ownmag::Sum(i.data(), i.size(), ownmag::Sum(v.data(), v.size())) : 0;
    const bool same = dumpV.empty() || dumpI.empty() ? true : v == dumpV && i == dumpI;
    std::snprintf(what, sizeof(what), "%s: whole%s%s, its buffers' sum %08x (d757dfb2 wanted), the game's own mesh's dumps' bytes %s", at.c_str(), whole ? "" : " NOT: ",
                  whole ? "" : why.c_str(), sum, dumpV.empty() || dumpI.empty() ? "not here to compare" : same ? "to the last one" : "NOT");
    Check(whole && same && sum == 0xd757dfb2u, "O1", what);
}

// The recordings of 2026-12-12, on the kit that brings a magazine (the regular one, the extended one), and of 2026-12-09, on one that brings none.
const char* kMakeMagRecordings = "the main session's allrec over the MP7's reloads in Comrades with a magazine's unlock mapped in, 2026-12-12 (the runbook's Z2): copy "
                                 "build\\survey\\MP7R_partial.bin, MP7R_empty.bin, MP7X_partial.bin and MP7X_empty.bin from the main checkout's build\\survey "
                                 "(docs/research/street-guns.md 4.10)";
constexpr double kFrameMs = 1000.0 / 72.0;  // the recorder's own ticks are 15.6 ms apart: a frame's time by its number

// A palette's entry against another: mm apart (of the point middle of it), degrees.
float Off(const float* a, const float* b, const float* middle, float& degrees) {
    float p[3], q[3];
    Apply(a, middle, p), Apply(b, middle, q);
    degrees = TurnBetween(a, b) / kDegree;
    return Distance(p, q) * 1000.0f;
}

void O2(const std::string& dir) {
    const double off[2] = {kPartialOff, kEmptyOff};
    const char* const names[2] = {"MP7R_partial", "MP7R_empty"};
    for (int rec = 0; rec < 2; ++rec) {
        const std::string path = dir + "\\survey\\" + names[rec] + ".bin";
        std::vector<Frame> frames;
        if (!Load(path, frames)) {
            Skip("O2", "no " + path + " (" + kMakeMagRecordings + ")");
            continue;
        }
        // Each still frame before the reload: what the mod would draw from this frame's body, against what the game drew, the six entries of the three draws.
        int compared = 0;
        float most = 0.0f, mostTurn = 0.0f, loose[12] = {};
        ownmag::Place place;
        std::memcpy(place.mag, kOwnMag.seat, sizeof(place.mag));
        std::memcpy(place.rounds, kOwnMag.rounds, sizeof(place.rounds));
        seatrest::Seats seats;
        seatrest::Watch watch[4] = {};
        int learned = 0;
        float seatApart = 0.0f;
        for (const Frame& f : frames) {
            const Record* body = Find(f, kBody, kBodyStart, 4);
            if (!body || f.ms > static_cast<int>(off[rec] * 1000.0) - 700)
                continue;
            for (int s = 0; s < ownmag::kSections; ++s) {
                const ownmag::Section& section = kOwnMagPart.section[s];
                const Record* draw = Find(f, section.count, section.start, 2);
                if (!draw)
                    continue;
                float bones[8 * 12] = {};
                ownmag::Palette(Entry(*body, kFrameBone), place, kOwnMagPart.magBone[s], kOwnMagPart.roundsBone[s], bones);
                for (int e = 0; e < 2; ++e) {
                    float turn = 0.0f;
                    const float* middle = e == kOwnMagPart.magBone[s] ? kOwnMag.middle : loose;
                    const float apart = Off(bones + e * 12, Entry(*draw, e), middle, turn);
                    most = std::max(most, apart), mostTurn = std::max(mostTurn, turn);
                    ++compared;
                }
            }
            // The hands' own way to its seat (seatrest.h's Take as skin.cpp's DrawHeldPart asks it, the palms known and at rest): from the mod's draw, the game's.
            float inverse[12], on[12], bones[2 * 12] = {};
            Invert(Entry(*body, kFrameBone), inverse);
            ownmag::Palette(Entry(*body, kFrameBone), place, kMagBone, 1, bones);
            Compose(inverse, bones + kMagBone * 12, on);
            learned += seatrest::Take(seats, 0, watch[0], on, true, false, false, false, static_cast<uint64_t>(f.ms)) == seatrest::Took::kByPalms;
            if (const Record* games = Find(f, kMagCount, kMagStart, 2)) {
                float gamesOn[12], turn = 0.0f;
                Compose(inverse, Entry(*games, kMagBone), gamesOn);
                seatApart = std::max(seatApart, Off(seats.seat[0], gamesOn, kOwnMag.middle, turn));
            }
        }
        char what[700];
        std::snprintf(what, sizeof(what), "%s: seated, the palettes the mod makes for the magazine's three draws from the body's against the game's own, %d entries of "
                                          "still frames: %.2f mm and %.3f degrees apart at most (0.5 and 0.15 wanted); the seat the hands learn from the mod's draw %d times, "
                                          "the game's to %.2f mm",
                      names[rec], compared, most, mostTurn, learned, seatApart);
        Check(compared > 500 && most <= 0.5f && mostTurn <= 0.15f && learned > 50 && seatApart <= 0.5f, "O2", what);
    }
}

// Whose the magazine is, over a whole recording: what skin.cpp's OwnMagDraw tells the watch, draw by draw in the order the game made them.
bool IsMp7Mag(const Record& r) {
    const struct { unsigned count, start; } draws[] = {{kRoundsCount, kRoundsStart}, {kMagCount, kMagStart}, {kMagDepthCount, kMagDepthStart},
                                                       {kExtMagCount, kExtMagStart}, {kExtRoundsCount, kExtRoundsStart}, {kExtDepthCount, kExtDepthStart}};
    for (const auto& d : draws)
        if (r.head[0] == static_cast<int32_t>(d.count) && r.head[3] == static_cast<int32_t>(d.start))
            return true;
    return false;
}
// An MP7 in the hands for so many frames, drawn for each eye in two passes, its depth first, its kit bringing a magazine of its own (a draw in the first pass,
// two in the other) or not, as skin.cpp's OwnMagDraw and DrawOwnMag ask the watch. said: a letter for each line it gives, m the mod's, g the game's. How many
// passes had both.
int InHands(ownmag::Watch& w, uint32_t& frame, int frames, bool brings, std::string& said) {
    int both = 0;
    for (const uint32_t end = frame + static_cast<uint32_t>(frames); frame != end; ++frame)
        for (int pass = 0; pass < 4; ++pass) {
            const bool colour = pass % 2 == 1;
            w.Body(frame, colour);
            const bool ours = w.Ours();
            if (ours && colour && w.Says(ownmag::Watch::kMods))
                said += 'm';
            both += ours && brings;
            for (int draw = colour ? 0 : 1; draw < 2 && brings; ++draw) {
                w.Games();
                if (w.Says(ownmag::Watch::kGames))
                    said += 'g';
            }
        }
    return both;
}
void O3(const std::string& dir) {
    // The rule: none of the game's for eight of the body's colour draws, and the mod's from that one; the game's, and at once not.
    uint32_t frame = 100;
    {
        ownmag::Watch w;
        bool rule = true;
        for (int i = 0; i < ownmag::Watch::kNone; ++i)
            rule = rule && !w.Ours(), w.Body(frame += i % 2, false), rule = rule && !w.Ours(), w.Body(frame, true);
        rule = rule && w.Ours();
        w.Games();
        rule = rule && !w.Ours();
        for (int i = 0; i < 5 * ownmag::Watch::kNone; ++i)  // a kit that brings one: after every body's
            w.Body(frame += i % 2, true), rule = rule && !w.Ours(), w.Games();
        Check(rule, "O3", "whose the magazine is: the mod's from the eighth of the body's colour draws with none of the game's since, the game's the moment it draws one, "
                          "never the mod's beside a kit's own");
    }
    // ... and said: once each time the gun has come into the hands, and once when that changes, so a log tells one gun's kit from the next one's in the same
    // launch. A gun a moment out of sight is the same one, and so it is with a draw of the frame before come late from another thread.
    {
        ownmag::Watch w;
        std::string said, first;
        int both = InHands(w, frame, 72, false, said);
        w.Body(frame - 2, true);
        frame += 10, both += InHands(w, frame, 72, false, said), first = said;
        frame += 40, both += InHands(w, frame, 72, false, said);  // another gun in the hands for 40 frames, then one whose kit brings none
        const int none = both;
        frame += 40, both += InHands(w, frame, 72, true, said);  // ... one that brings it: the mod's in its first pass alone, not said
        frame += 40, both += InHands(w, frame, 72, true, said);
        both += InHands(w, frame, 72, false, said);  // a change of kit with the gun in the hands
        both += InHands(w, frame, 72, true, said);
        char what[500];
        std::snprintf(what, sizeof(what), "... said once each time the gun comes into the hands and once when it changes (m the mod's, g the game's): a kit that brings none "
                                          "\"%s\" (m, with a draw come late and 10 frames out of sight between); then, 40 frames away before each, none, one, one, and changed in the hands to none and to one "
                                          "\"%s\" (mmggmg); both in one pass %d times (2, the first after such a change), never of a kit that brings none %d",
                      first.c_str(), said.c_str(), both, none);
        Check(first == "m" && said == "mmggmg" && both == 2 && none == 0, "O3", what);
    }
    // The mod's own draws written down: in a recording none is taken for the game's of as many indices.
    {
        Record mods, games;
        games.head[0] = mods.head[0] = static_cast<int32_t>(kMagCount), games.head[7] = mods.head[7] = 2;
        games.head[3] = ownmag::RecordedStart(kMagStart, false), mods.head[3] = ownmag::RecordedStart(kMagStart, true);
        games.bones.resize(24), mods.bones.resize(24);
        Frame kitsOwn, bare;
        kitsOwn.records = {mods, games}, bare.records = {mods};
        bool apart = IsMp7Mag(games) && !IsMp7Mag(mods) && Find(bare, kMagCount, kMagStart, 2) == nullptr && Find(kitsOwn, kMagCount, kMagStart, 2) == &kitsOwn.records[1];
        for (const ownmag::Section& section : kOwnMagPart.section)
            apart = apart && ownmag::RecordedStart(section.start, false) == static_cast<int>(section.start) &&
                    ownmag::RecordedStart(section.start, true) == static_cast<int>(section.start | ownmag::kOwnDraw) && section.start < ownmag::kOwnDraw;
        Check(apart, "O3", "the mod's own draws in a recording (weapon.txt allrec): their starts are no draw's of the game's, so no reader takes a bare kit's for one that brings a "
                           "magazine");
    }
    const struct { const char* name; bool brings; } recordings[] = {{"MP7_partial", false}, {"MP7_empty", false}, {"MP7R_partial", true}, {"MP7R_empty", true}, {"MP7X_partial", true}, {"MP7X_empty", true}};
    for (const auto& r : recordings) {
        const std::string path = dir + "\\survey\\" + r.name + ".bin";
        std::vector<Frame> frames;
        if (!Load(path, frames)) {
            Skip("O3", "no " + path + " (" + (r.brings ? kMakeMagRecordings : kMakeRecordings) + ")");
            continue;
        }
        ownmag::Watch watch;
        int bodies = 0, mags = 0, ours = 0, firstOurs = 0, gap = 0, longest = 0;
        std::string said;
        bool drawn = false;  // (its body: a magazine's draw before any of those isn't looked at, as a recording's first may be)
        for (const Frame& f : frames)
            for (const Record& d : f.records) {
                if (d.head[0] == static_cast<int32_t>(kDepth) && d.head[3] == static_cast<int32_t>(kDepth)) {
                    watch.Body(static_cast<uint32_t>(f.serial), false), drawn = true;
                } else if (d.head[0] == static_cast<int32_t>(kBody) && d.head[3] == static_cast<int32_t>(kBodyStart)) {
                    watch.Body(static_cast<uint32_t>(f.serial), true), drawn = true;
                    ++bodies, longest = std::max(longest, ++gap);
                    if (watch.Ours() && !ours++)
                        firstOurs = bodies;
                    if (watch.Ours() && watch.Says(ownmag::Watch::kMods))
                        said += 'm';
                } else if (drawn && IsMp7Mag(d)) {
                    watch.Games();
                    if (watch.Says(ownmag::Watch::kGames))
                        said += 'g';
                    ++mags, gap = 0;
                }
            }
        char what[400];
        std::snprintf(what, sizeof(what), "%s, a kit that brings %s: the body drawn %d times, a magazine of the game's %d; the mod's after %d of them (from the %dth), the "
                                          "body %d times running with none of the game's at most; said \"%s\"",
                      r.name, r.brings ? "one" : "none", bodies, mags, ours, firstOurs, longest, said.c_str());
        Check(bodies > 300 && (r.brings ? mags > 300 && ours == 0 && longest <= 2 && said == "g" : mags == 0 && ours == bodies - 7 && firstOurs == 8 && said == "m"), "O3", what);
    }
}

// The game's own reload followed (ownmag::Follower), by Dima's left hand in a recording: what's drawn against the game's own magazine there.
bool OnGun(const Frame& f, unsigned count, unsigned start, int entry, float* out) {
    const Record* body = Find(f, kBody, kBodyStart, 4);
    const Record* draw = Find(f, count, start, entry + 1);
    if (!body || !draw)
        return false;
    Relative(Entry(*body, kFrameBone), Entry(*draw, entry), out);
    return true;
}
struct Reload {  // one of the game's: its old one off its seat (3 mm), its fresh one home (1 mm), and the count then, which picks its animation
    double offMs = 0.0, homeMs = 0.0;
    int count = 0;
};
std::vector<Reload> GamesReloads(const std::vector<Frame>& frames) {
    std::vector<Reload> out;
    bool off = false;
    for (const Frame& f : frames) {
        float mag[12], turn = 0.0f;
        if (!OnGun(f, kMagCount, kMagStart, kMagBone, mag))
            continue;
        const double ms = (f.serial - frames.front().serial) * kFrameMs;
        const float apart = Off(mag, kOwnMag.seat, kOwnMag.middle, turn);
        if (!off && apart > 3.0f)
            off = true, out.push_back({ms, 0.0, Find(f, kBody, kBodyStart, 4)->head[4]});
        else if (off && apart < 1.0f)
            off = false, out.back().homeMs = ms;
    }
    return out;
}
struct Followed {
    int frames = 0, seated = 0, falling = 0, hidden = 0, inHand = 0, pushed = 0, roundsWrong = 0, roundsSeen = 0;
    float seatedOff = 0.0f, fallingOff = 0.0f, handOff = 0.0f, handMiddle = 0.0f, pushedOff = 0.0f, turned = 0.0f;
    float palmOff = 0.0f;               // the palm from where the reload has it, as the old one leaves its seat, at most
    std::vector<double> outMs, homeMs;  // the old one off its seat, the fresh one home
    std::vector<double> tookMs;         // from the hand gone for it till home
    bool pushedHome = true;
};
// asked: when the reload's key goes down (0.2 s each), by the recording's time; none: never asked for. held: down from first to last instead.
Followed Follow(const std::vector<Frame>& frames, const std::vector<double>& asked, double frameMs = kFrameMs, bool held = false) {
    Followed r;
    ownmag::Follower follower;
    ownmag::Place place;
    std::vector<float> hand;
    auto was = follower.Now();
    bool out = false;
    for (const Frame& f : frames) {
        const Record* body = Find(f, kBody, kBodyStart, 4);
        if (!body)
            continue;
        float palm[12], mag[12], rounds[12];
        ownmag::Follower::In in;
        in.ms = (f.serial - frames.front().serial) * frameMs;
        for (double key : asked)
            if (in.ms >= key)
                in.keyMs = in.ms < key + 200.0 ? 0.0 : in.ms - key - 200.0;
        if (held)
            in.keyMs = 0.0;
        in.rounds = body->head[4];
        in.palm = OnGun(f, kDima.count, kDima.start, kDima.left, palm) ? palm : nullptr;
        follower.Run(kOwnMag, in, place);
        ++r.frames;
        const auto now = follower.Now();
        const bool moved = std::memcmp(place.mag, kOwnMag.seat, sizeof(place.mag)) != 0;
        if (place.shown && moved && !out)
            out = true, r.outMs.push_back(in.ms);
        if (was != ownmag::Follower::Step::kSeated && now == ownmag::Follower::Step::kSeated)
            out = false, r.homeMs.push_back(in.ms), r.tookMs.push_back(follower.Took()), r.pushedHome = r.pushedHome && follower.Home(),
            r.palmOff = std::max(r.palmOff, follower.Off());
        was = now;
        if (!OnGun(f, kMagCount, kMagStart, kMagBone, mag))
            continue;
        float turn = 0.0f;
        const float apart = Off(place.mag, mag, kOwnMag.middle, turn);
        if (!place.shown) {
            ++r.hidden;
            continue;
        }
        if (!moved) {
            ++r.seated, r.seatedOff = std::max(r.seatedOff, apart);
        } else if (now == ownmag::Follower::Step::kPushed) {
            ++r.pushed, r.pushedOff = std::max(r.pushedOff, apart);
        } else if (in.ms - r.outMs.back() < 350.0) {
            ++r.falling, r.fallingOff = std::max(r.fallingOff, apart), r.turned = std::max(r.turned, turn);
        } else {
            ++r.inHand, r.handOff = std::max(r.handOff, apart), r.turned = std::max(r.turned, turn);
            hand.push_back(apart);
        }
        if (OnGun(f, kRoundsCount, kRoundsStart, kRoundsBone, rounds)) {
            float onMag[12];  // how high up it its rounds stand, the game's and the mod's
            Relative(mag, rounds, onMag);
            ++r.roundsSeen;
            r.roundsWrong += std::fabs(onMag[7] - place.rounds[7]) > 0.004f;
        }
    }
    r.handMiddle = Median(hand);
    return r;
}
void O4(const std::string& dir) {
    const struct { const char* name; int reloads; } recordings[] = {{"MP7R_partial", 1}, {"MP7R_empty", 2}};
    for (const auto& rec : recordings) {
        const std::string path = dir + "\\survey\\" + rec.name + ".bin";
        std::vector<Frame> frames;
        if (!Load(path, frames)) {
            Skip("O4", "no " + path + " (" + kMakeMagRecordings + ")");
            continue;
        }
        const std::vector<Reload> games = GamesReloads(frames);
        std::vector<double> asked;
        std::string counts;
        for (const Reload& g : games)
            asked.push_back(g.offMs - 600.0), counts += (counts.empty() ? "" : ", ") + std::to_string(g.count);
        // (And with the key down from the recording's first frame to its last: the same reloads, and not one move more.)
        const Followed r = Follow(frames, asked), quiet = Follow(frames, {}), held = Follow(frames, {}, kFrameMs, true);
        const bool cycles = static_cast<int>(games.size()) == rec.reloads && r.outMs.size() == games.size() && r.homeMs.size() == games.size() && r.pushedHome &&
                            held.outMs == r.outMs && held.homeMs == r.homeMs && held.pushedHome;
        float late = 0.0f, home = 0.0f;
        for (size_t i = 0; cycles && i < games.size(); ++i) {
            late = std::max(late, static_cast<float>(std::fabs(r.outMs[i] - games[i].offMs)));
            home = std::max(home, static_cast<float>(std::fabs(r.homeMs[i] - games[i].homeMs)));
        }
        const int each = rec.reloads;
        char what[1000];
        std::snprintf(what, sizeof(what), "%s: the game's own %zu reloads (with %s rounds in it) followed by its left hand, each out and pushed home, the same with R down from first to "
                                          "last %d: the old one off its seat %.0f ms from the game's at most, the fresh one home %.0f (30 wanted), the palm then %.1f mm from where its "
                                          "reload has it (10 wanted); against the game's own magazine: seated %d frames to %.1f mm, "
                                          "falling %d to %.1f, in the hand %d to %.1f (the middle one %.1f), pushed home %d to %.1f; hidden %d frames, the game swinging it from the "
                                          "floor to the hand; turned %.1f degrees off at most; its rounds as high in it but in %d of %d frames (the empty one's, still in the "
                                          "grip); with no reload asked for, out %zu times",
                      rec.name, games.size(), counts.c_str(), cycles, late, home, r.palmOff * 1000.0f, r.seated, r.seatedOff, r.falling, r.fallingOff, r.inHand, r.handOff,
                      r.handMiddle, r.pushed, r.pushedOff, r.hidden, r.turned, r.roundsWrong, r.roundsSeen, quiet.outMs.size());
        Check(cycles && late <= 30.0f && home <= 30.0f && r.palmOff <= 0.010f && r.seatedOff <= 12.0f && r.falling >= 15 * each && r.fallingOff <= 40.0f && r.inHand >= 45 * each && r.handMiddle <= 2.5f &&
                  r.handOff <= 25.0f && r.pushed >= 2 * each && r.pushedOff <= 20.0f && r.hidden >= 1 && r.hidden <= 6 * each && r.turned <= 10.0f && r.roundsWrong <= 25 &&
                  r.roundsSeen > 800 && quiet.outMs.empty() && quiet.homeMs.empty(),
              "O4", what);
    }
    // The kit it's for, which brings none: its own recorded reloads, none of them what the follower's numbers were taken from. There's no magazine of the
    // game's to hold it against there, so its hand: off the gun for each reload and nothing else though R is down from first to last, where the numbers have it as
    // the old one leaves, and the fresh one home in it as long after as on the other kit (1597, 1472 and 1597 ms).
    const struct { const char* name; size_t reloads; double tookMs[2]; } bare[] = {{"MP7_partial", 1, {1597.0, 0.0}}, {"MP7_empty", 2, {1472.0, 1597.0}}};
    for (const auto& rec : bare) {
        const std::string path = dir + "\\survey\\" + rec.name + ".bin";
        std::vector<Frame> frames;
        if (!Load(path, frames)) {
            Skip("O4", "no " + path + " (" + kMakeRecordings + ")");
            continue;
        }
        const double frameMs = static_cast<double>(frames.back().ms - frames.front().ms) / (frames.back().serial - frames.front().serial);
        const Followed r = Follow(frames, {}, frameMs, true);
        bool each = r.outMs.size() == rec.reloads && r.homeMs.size() == rec.reloads && r.pushedHome;
        std::string took;
        for (size_t i = 0; i < r.tookMs.size(); ++i) {
            took += (took.empty() ? "" : ", ") + std::to_string(static_cast<int>(r.tookMs[i]));
            each = each && std::fabs(r.tookMs[i] - rec.tookMs[i]) <= 120.0;
        }
        char what[500];
        std::snprintf(what, sizeof(what), "%s, a kit that brings none (%.1f ms a frame), R down from first to last: out %zu times and home %zu (%zu wanted), each pushed home %d, %s ms after "
                                          "the hand went for it; the palm %.1f mm at most from where its reload has it as the old one leaves (15 wanted)",
                      rec.name, frameMs, r.outMs.size(), r.homeMs.size(), rec.reloads, r.pushedHome, took.c_str(), r.palmOff * 1000.0f);
        Check(each && r.palmOff <= 0.015f, "O4", what);
    }
    // Its rules with a hand put where they need it: a palm's bone, unturned, its point there on the gun's frame; or with the fresh one it holds at its seat.
    const auto at = [](float x, float y, float z, float* palm) {
        const float m[12] = {1, 0, 0, x - kOwnMag.palmPoint[0], 0, 1, 0, y - kOwnMag.palmPoint[1], 0, 0, 1, z - kOwnMag.palmPoint[2]};
        std::memcpy(palm, m, sizeof(m));
    };
    float rest[12], down[12], bringing[12], fromPalm[12];
    at(kOwnMag.rest[0], kOwnMag.rest[1], kOwnMag.rest[2], rest), at(0.30f, -0.30f, 0.20f, down);
    Invert(kOwnMag.part.inPalm, fromPalm), Compose(kOwnMag.seat, fromPalm, bringing);
    using Step = ownmag::Follower::Step;
    ownmag::Follower follower;
    ownmag::Place place;
    double ms = 1000.0, keyAt = -1.0;
    // n frames with the hand there, moving a hair each (a drawn hand's never bit for bit still but in a paused game).
    const auto run = [&](const float* palm, int n, bool paused = false) {
        for (int i = 0; i < n; ++i) {
            float moved[12];
            if (palm)
                std::memcpy(moved, palm, sizeof(moved)), moved[3] += paused ? 0.0f : 1e-5f * static_cast<float>(i % 2 + 1);
            ownmag::Follower::In in{ms, keyAt < 0.0 ? -1.0 : ms - keyAt, palm ? moved : nullptr, 9};
            follower.Run(kOwnMag, in, place);
            ms += kFrameMs;
        }
        return follower.Now();
    };
    const auto inGun = [&] { return place.shown && std::memcmp(place.mag, kOwnMag.seat, sizeof(place.mag)) == 0; };
    const bool atRest = run(rest, 72) == Step::kSeated && (keyAt = ms, run(rest, 72) == Step::kSeated) && inGun();       // asked for with a full gun: the hand stays
    const bool unasked = (keyAt = -1.0, run(down, 72) == Step::kSeated) && inGun() && run(rest, 10) == Step::kSeated;    // the hand down, nothing asked for: a melee's, a sprint's
    const bool old = (keyAt = ms - 2600.0, run(down, 20) == Step::kSeated) && run(rest, 10) == Step::kSeated;           // asked for longer ago than any reload takes to send it
    keyAt = ms;
    const bool goes = run(rest, 10) == Step::kSeated && run(down, 5) == Step::kReaching && inGun();  // the hand gone for the fresh one: the old one still in the grip
    const bool falls = run(down, 20) == Step::kOut && place.shown && !inGun();                  // ... let go of and falling
    ownmag::Place before = place;
    const bool stands = run(down, 1, true) == Step::kOut && (before = place, run(down, 500, true) == Step::kOut) &&
                        std::memcmp(&before, &place, sizeof(place)) == 0;  // a paused game: it hangs where it is, however long
    const bool hides = run(down, 25) == Step::kOut && (before = place, true) && !inGun();
    float held[12];
    Compose(down, kOwnMag.part.inPalm, held);
    float turn = 0.0f;
    const bool carried = place.shown && Off(place.mag, held, kOwnMag.middle, turn) < 0.1f && turn < 0.01f;  // in the hand, as it carries it
    const bool pushed = run(bringing, 2) == Step::kPushed && run(bringing, 5) == Step::kSeated && inGun() && follower.Home() && !follower.Empty();
    const bool once = run(down, 72) == Step::kSeated && run(rest, 10) == Step::kSeated;  // the same press takes no second one out
    keyAt = ms;
    const bool lost = run(down, 40) == Step::kOut && run(nullptr, 1) == Step::kSeated && inGun() && !follower.Home() && run(down, 72) == Step::kSeated && run(rest, 10) == Step::kSeated;
    keyAt = ms;
    const bool broken = run(down, 40) == Step::kOut && run(rest, 1) == Step::kSeated && inGun() && !follower.Home();  // its reload broken off: the hand back on the gun
    keyAt = ms + 1.0;
    const bool another = (ms += 20.0, run(down, 40) == Step::kOut) && (follower.Reset(ms), run(nullptr, 1) == Step::kSeated) && inGun() && run(down, 72) == Step::kSeated;
    run(rest, 10), keyAt = ms;
    const bool ends = run(down, 180) == Step::kOut && run(down, 60) == Step::kSeated && inGun();  // never out for good, whatever the hand does
    const int right = atRest + unasked + old + goes + falls + stands + hides + carried + pushed + once + lost + broken + another + ends;
    char what[700];
    std::snprintf(what, sizeof(what), "its rules: in the gun with the hand on it %d, with the hand down and no reload asked for %d or one too long ago %d; asked for and the "
                                      "hand down, still in the grip %d, then falling %d, standing with a paused game %d, gone %d, in the hand as it carries it %d, pushed home at its "
                                      "seat %d, once for one press %d; back in the gun with the hand not seen %d, back on the gun %d, another gun %d, or after 3 s %d",
                  atRest, unasked, old, goes, falls, stands, hides, carried, pushed, once, lost, broken, another, ends);
    Check(right == 14, "O4", what);
}

// No other move of the game's takes it out of the gun, R pressed or not. A way of the game's left palm, off its rest on the gun (mm) by the frame: the AT4's
// raise and put-away as the game played them, the only two recorded (build\\survey\\AT4R_hit_ok.bin from its first frame, AT4R_take.bin from 13.156 s; the
// MP7's own never were), laid on the MP7's rest.
struct Way { float frame, x, y, z; };
constexpr Way kRaise[] = {{0, 157, -649, -199}, {2, 135, -625, -180}, {6, 110, -591, -156}, {10, 83, -546, -133}, {15, 57, -483, -110}, {20, 36, -410, -98},
                          {25, 22, -336, -88},  {30, 14, -262, -79},  {35, 11, -201, -69},  {40, 9, -148, -59},   {45, 5, -106, -49},   {50, 1, -70, -40},
                          {55, -2, -40, -32},   {60, -5, -22, -24},   {65, -7, -8, -16},    {70, -7, -1, -8},     {77, -6, 0, 0},       {90, 0, 0, 0}};
constexpr Way kPutAway[] = {{0, 0, 0, 0},         {5, 4, -3, -2},       {8, 19, -14, -12},    {10, 37, -34, -25},   {12, 63, -66, -40},   {14, 100, -107, -56},
                            {16, 136, -140, -67}, {18, 171, -163, -63}, {20, 199, -181, -51}, {24, 229, -218, -21}, {28, 250, -266, -7},  {32, 289, -292, 4},
                            {36, 344, -287, 15},  {40, 399, -296, 3},   {44, 426, -319, -22}, {48, 433, -329, -34}, {52, 438, -338, -46}, {59, 444, -354, -70}};
// The follower played a frame at a time, the palm's bone unturned with its point where the rule needs it on the gun's frame.
struct Played {
    ownmag::Follower follower;
    ownmag::Place place;
    double ms = 1000.0, downAt = -1.0, upAt = 0.0;  // the reload's key: down from (below 0: never), let go at
    int rounds = 9, frames = 0, moved = 0;          // moved: the frames with the magazine anywhere but seated in the gun
    bool sprint = false, left = false;              // left: the old one ever let go of

    void Key(double forMs) { downAt = ms, upAt = ms + forMs; }
    bool InGun() const { return place.shown && std::memcmp(place.mag, kOwnMag.seat, sizeof(place.mag)) == 0; }
    void At(float x, float y, float z) {
        const float hair = 1e-5f * static_cast<float>(++frames % 2);  // (a drawn hand's never bit for bit still but in a paused game)
        const float palm[12] = {1, 0, 0, x - kOwnMag.palmPoint[0] + hair, 0, 1, 0, y - kOwnMag.palmPoint[1], 0, 0, 1, z - kOwnMag.palmPoint[2]};
        ownmag::Follower::In in;
        in.ms = ms, in.palm = palm, in.rounds = rounds, in.sprint = sprint;
        in.keyMs = downAt < 0.0 ? -1.0 : ms < upAt ? 0.0 : ms - upAt;
        follower.Run(kOwnMag, in, place);
        moved += !InGun(), left = left || follower.Left();
        ms += kFrameMs;
    }
    void Stay(const float* at, int forFrames) {
        for (int i = 0; i < forFrames; ++i)
            At(at[0], at[1], at[2]);
    }
    template <size_t N>
    void Go(const Way (&way)[N]) {
        size_t k = 1;
        for (float f = way[0].frame; f <= way[N - 1].frame; f += 1.0f) {
            while (k + 1 < N && f > way[k].frame)
                ++k;
            const Way &a = way[k - 1], &b = way[k];
            const float t = (f - a.frame) / (b.frame - a.frame);
            At(kOwnMag.rest[0] + (a.x + t * (b.x - a.x)) * 0.001f, kOwnMag.rest[1] + (a.y + t * (b.y - a.y)) * 0.001f, kOwnMag.rest[2] + (a.z + t * (b.z - a.z)) * 0.001f);
        }
    }
    // A raise straight from there to the rest in so many ms, slow at both ends: made up, for those the game was never recorded playing.
    void Straight(const float* from, double forMs) {
        for (double t = 0.0; t <= forMs; t += kFrameMs) {
            const float s = static_cast<float>(t / forMs), part = s * s * (3.0f - 2.0f * s);
            At(from[0] + part * (kOwnMag.rest[0] - from[0]), from[1] + part * (kOwnMag.rest[1] - from[1]), from[2] + part * (kOwnMag.rest[2] - from[2]));
        }
    }
};
void O4Moves() {
    using Step = ownmag::Follower::Step;
    using End = ownmag::Follower::End;
    const float* const rest = kOwnMag.rest;
    const float* const reach = kOwnMag.part.reach;
    // Every raise: the recorded one, and 15 made up, from three places the left hand might come from.
    constexpr float kFroms[3][3] = {{0.21f, -0.21f, 0.20f}, {0.25f, -0.35f, 0.15f}, {0.30f, -0.45f, 0.05f}};
    constexpr double kLong[5] = {300.0, 450.0, 600.0, 800.0, 1000.0};
    constexpr int kRaises = 16;
    const auto raise = [&](Played& p, int which) {
        if (which == 0)
            p.Go(kRaise);
        else
            p.Straight(kFroms[(which - 1) / 5], kLong[(which - 1) % 5]);
    };
    char what[900];

    // 1 A gun taken with X held: R down before it's in the hands, all through its raise or let go 0.2 s into it, with rounds in it and dry (a reload's asked for
    // in every frame then, as with R down throughout: OwnMagAsked). In the gun in every frame; and its next reload is followed as ever.
    int runs = 0, moved = 0, left = 0, next = 0;
    for (int which = 0; which < kRaises; ++which)
        for (const double held : {1.0e9, 200.0})
            for (const int rounds : {9, 0}) {
                Played p;
                p.rounds = rounds;
                p.follower.Reset(p.ms);
                p.Key(held);
                raise(p, which);
                p.Stay(rest, 30);
                ++runs, moved += p.moved, left += p.left;
                p.Key(200.0);
                p.Stay(rest, 5), p.Stay(rounds ? reach : kOwnMag.empty.reach, 40);
                next += p.follower.Now() == Step::kOut && !p.InGun();
            }
    std::snprintf(what, sizeof(what), "a gun taken with X held, %d raises (the AT4's as recorded, 15 made up; R down all through or 0.2 s, rounds in it or none): the magazine out of the gun "
                                      "in %d frames and let go of in %d of them (none wanted); the next reload followed in %d (every one)",
                  runs, moved, left, next);
    Check(runs == 64 && moved == 0 && left == 0 && next == runs, "O4", what);

    // 2 R on a full gun (the game does nothing), then the gun put away within the 2.5 s a reload may take to come of it: in the gun till it's gone. And the next
    // MP7 raised right after, for this one, R down again.
    runs = moved = left = next = 0;
    int elsewhere = 0;
    float nearest = 9.0f;
    for (int which = 0; which < kRaises; ++which)
        for (const int after : {4, 40, 120}) {
            Played p;
            p.Stay(rest, 72);
            p.Key(200.0);
            p.Stay(rest, after);
            p.Go(kPutAway);
            elsewhere += p.follower.Ended() == End::kElsewhere && p.follower.Now() == Step::kSeated;
            nearest = std::min(nearest, p.follower.Off());
            p.Key(1.0e9);
            raise(p, which);
            ++runs, moved += p.moved, left += p.left;
        }
    std::snprintf(what, sizeof(what), "R on a full gun, then it's put away (the AT4's as recorded) 0.06, 0.6 or 1.7 s on, and another MP7 raised for it with R down, %d times: the magazine out of "
                                      "the gun in %d frames, let go of in %d (none wanted); told by its hand, %.0f cm at the nearest from where its reload has it (15), each time %d",
                  runs, moved, left, nearest * 100.0f, elsewhere);
    Check(runs == 48 && moved == 0 && left == 0 && elsewhere == runs && nearest > 0.3f, "O4", what);

    // 3 A pose (prone, crouched) has the palm 8 cm off its rest on the gun: each reload followed all the same, and one broken off over the moment the hand's back there.
    const float posed[3] = {rest[0] + 0.045f, rest[1] + 0.050f, rest[2] - 0.045f}, posedReach[3] = {reach[0] + 0.045f, reach[1] + 0.050f, reach[2] - 0.045f};
    int followed = 0, back = 0;
    {
        Played p;
        for (int i = 0; i < 2; ++i) {
            p.Stay(posed, 20), p.Key(200.0), p.Stay(posed, 5), p.Stay(posedReach, 60);
            followed += p.follower.Now() == Step::kOut && !p.InGun();
            p.Stay(posed, 1);
            back += p.follower.Now() == Step::kSeated && p.InGun() && p.follower.Ended() == End::kBroken;
        }
    }
    // 4 A sprint begun in the middle of it, which breaks the game's reload off, R still down and the fresh one in the hand: back in the gun at once, and there
    // it stays. One already held as R is pressed is no such thing; and one begun after R, before the hand's gone for it, leaves nothing asked for.
    bool sprints = false, onlyBegun = false, forgets = false;
    {
        Played p;
        p.Stay(rest, 10), p.Key(1.0e9), p.Stay(rest, 5), p.Stay(reach, 60);
        const bool inHand = p.follower.Now() == Step::kOut && p.place.shown && !p.InGun();
        p.sprint = true, p.Stay(reach, 1);
        const bool atOnce = p.InGun() && p.follower.Now() == Step::kSeated;
        p.moved = 0, p.Stay(reach, 72);
        sprints = inHand && atOnce && p.moved == 0;
        Played q;
        q.sprint = true, q.Stay(rest, 10), q.Key(200.0), q.Stay(rest, 5), q.Stay(reach, 60);
        onlyBegun = q.follower.Now() == Step::kOut && !q.InGun();
        Played r;
        r.Stay(rest, 10), r.Key(100.0), r.Stay(rest, 10), r.sprint = true, r.Stay(rest, 1), r.Stay(reach, 72);
        forgets = !r.left && r.moved == 0;
    }
    // 5 A hand that left the gun for somewhere else and came to the fresh one's place from there: no reload, however near that place it is.
    bool slow = false;
    {
        Played p;
        const float aside[3] = {0.18f, -0.18f, 0.25f};
        p.Stay(rest, 10), p.Key(1.0e9), p.Stay(aside, 30), p.Stay(reach, 72);
        slow = !p.left && p.moved == 0;
    }
    std::snprintf(what, sizeof(what), "a pose with the palm 8 cm off its rest: followed %d times of 2, and over the moment the hand's back there %d; a sprint begun with the fresh one in the "
                                      "hand: back in the gun at once and there it stays, R still down %d; one held from before R no such thing %d, one begun between R and the hand's "
                                      "going leaving nothing asked for %d; a hand that came to the fresh one's place by way of somewhere else (0.4 s off the gun) not followed %d",
                  followed, back, sprints, onlyBegun, forgets, slow);
    Check(followed == 2 && back == 2 && sprints && onlyBegun && forgets && slow, "O4", what);
}

// Its rounds' look: their texture coordinates laid on the cartridge painted on the gun's own texture (ownmag::PaintRounds), on the mesh itself.
void O5(const std::string& dir) {
    std::vector<uint8_t> vertices, indices;
    const std::string from = MagMesh(dir, vertices, indices);
    if (from.empty()) {
        Skip("O5", "neither its piece (" + std::string(kMakePiece) + ") nor its mesh's dump (" + kMakeMags + ") in " + dir + " or " + OwnBuild());
        return;
    }
    const ownmag::Part& part = kOwnMagPart;
    const ownmag::Section& rounds = part.section[ownmag::kRounds];
    std::vector<uint8_t> painted = vertices;
    ownmag::PaintRounds(part, painted);
    // Only the rounds' coordinates change (bytes 32 to 35 of each of their vertices).
    int elsewhere = 0, changed = 0;
    for (size_t i = 0; i < vertices.size(); ++i) {
        const bool coordinate = i >= rounds.vertexOffset && i < rounds.vertexOffset + static_cast<size_t>(rounds.vertices) * rounds.stride &&
                                (i - rounds.vertexOffset) % rounds.stride >= 32 && (i - rounds.vertexOffset) % rounds.stride < 36;
        const bool differs = vertices[i] != painted[i];
        elsewhere += differs && !coordinate, changed += differs && coordinate;
    }
    // The cartridge's outline on the texture (mp7_d, 2048 by 2048, measured on it 2026-12-16): the case, then the bullet column by column; the head's circle.
    const struct { float x, low, high; } outline[] = {{1124, 1222, 1262}, {1128, 1220, 1262}, {1132, 1218, 1265}, {1136, 1216, 1267}, {1140, 1215, 1268},
                                                      {1144, 1213, 1269}, {1148, 1212, 1271}, {1152, 1211, 1271}, {1231, 1211, 1271}};
    const float headX = 897.5f, headY = 1194.0f, headRadius = 31.5f;
    std::vector<int> side(rounds.vertices, 0);  // 1 on the case or the bullet, 2 on the head, 0 neither
    float margin = 99.0f;
    for (uint32_t v = 0; v < rounds.vertices; ++v) {
        const uint8_t* uv = painted.data() + rounds.vertexOffset + static_cast<size_t>(v) * rounds.stride + 32;
        const float u = ownmag::Half(uv) - 1.0f, w = ownmag::Half(uv + 2) + 1.0f;
        const float x = u * ownmag::kPaint - 0.5f, y = w * ownmag::kPaint - 0.5f;
        const float inHead = headRadius - std::sqrt((x - headX) * (x - headX) + (y - headY) * (y - headY));
        float inSide = -99.0f;
        for (size_t k = 1; k < std::size(outline); ++k)
            if (x >= outline[k - 1].x && x <= outline[k].x) {
                const float t = (x - outline[k - 1].x) / (outline[k].x - outline[k - 1].x);
                const float low = outline[k - 1].low + t * (outline[k].low - outline[k - 1].low), high = outline[k - 1].high + t * (outline[k].high - outline[k - 1].high);
                inSide = std::min({y - low, high - y, x - outline[0].x, outline[std::size(outline) - 1].x - x});
            }
        side[v] = inSide > 0.0f ? 1 : inHead > 0.0f ? 2 : 0;
        margin = std::min(margin, std::max(inSide, inHead));
    }
    int across = 0, ofCase = 0, ofHead = 0;
    for (uint32_t t = 0; t + 2 < rounds.count; t += 3) {
        uint16_t i[3];
        std::memcpy(i, indices.data() + (static_cast<size_t>(rounds.start) + t) * 2, 6);
        if (side[i[0]] == 0 || side[i[0]] != side[i[1]] || side[i[0]] != side[i[2]])
            ++across;
        else
            (side[i[0]] == 1 ? ofCase : ofHead)++;
    }
    char what[700];
    std::snprintf(what, sizeof(what), "its two rounds' texture coordinates (%s): all %u vertices on the painted cartridge of the gun's own texture, %.1f pixels or more inside it "
                                      "(1.5 wanted); %d triangles on its side and %d on its head, %d across the two or off them; %d bytes of them changed, %d of anything else",
                  from.c_str(), rounds.vertices, margin, ofCase, ofHead, across, changed, elsewhere);
    Check(margin >= 1.5f && across == 0 && ofCase > 50 && ofHead > 10 && changed > 0 && elsewhere == 0, "O5", what);
}

// ---------------------------------------------------------------- S: the sources

std::string Function(const std::string& text, const char* first) {
    const size_t at = text.find(first);
    if (at == std::string::npos)
        return {};
    const size_t end = text.find("\n}\n", at);
    return text.substr(at, end == std::string::npos ? std::string::npos : end - at);
}

void S1(const std::string& src) {
    const std::string skin = ReadText(src + "\\skin.cpp");
    if (skin.empty()) {
        Skip("S1", "no " + src + "\\skin.cpp");
        return;
    }
    const bool row = Has(skin, "#include \"mp7rows.h\"") &&
                     Has(skin, "{mp7rows::kBody, mp7rows::kFrameBone, mp7rows::kUp, {mp7rows::kSights[0], mp7rows::kSights[1], mp7rows::kSights[2]},") &&
                     Has(skin, "{mp7rows::kMuzzle[0], mp7rows::kMuzzle[1], mp7rows::kMuzzle[2]}, {mp7rows::kPort[0], mp7rows::kPort[1], mp7rows::kPort[2]},") &&
                     Has(skin, "{mp7rows::kRightPalm[0], mp7rows::kRightPalm[1], mp7rows::kRightPalm[2]},") &&
                     Has(skin, "{mp7rows::kLeftPalm[0], mp7rows::kLeftPalm[1], mp7rows::kLeftPalm[2]}, &kMp7Bones, mp7rows::kDepth, mp7rows::kSpreadRow,") &&
                     Has(skin, "mp7rows::kShape, mp7rows::kBodyStart, -1, 0, mp7rows::kRight, !mp7rows::kPalmsMeasured, !mp7rows::kEyeMeasured, kOptInMp7,") &&
                     Has(skin, "     !mp7rows::kReloadMeasured},");
    const bool bones = Has(skin, "constexpr HeldMagBones kMp7Bones{.gun = &mp7rows::kMag, .colour = -1, .spareColour = -1, .roundsCount = mp7rows::kRoundsCount,") &&
                       Has(skin, ".roundsStart = mp7rows::kRoundsStart, .rounds = mp7rows::kRoundsBone, .depth = {-1, -1}, .spareDepth = -1,") &&
                       Has(skin, ".partCount = mp7rows::kMagCount,") && Has(skin, ".partStart = mp7rows::kMagStart, .partBone = mp7rows::kMagBone, .partDepthCount = mp7rows::kMagDepthCount,") &&
                       Has(skin, ".partDepthStart = mp7rows::kMagDepthStart, .partDepth = {mp7rows::kDepthMagBone, mp7rows::kDepthRoundsBone},") &&
                       Has(skin, ".partRequired = true, .altPartCount = mp7rows::kExtMagCount, .altPartStart = mp7rows::kExtMagStart,") &&
                       Has(skin, ".altRoundsCount = mp7rows::kExtRoundsCount, .altRoundsStart = mp7rows::kExtRoundsStart,") &&
                       Has(skin, ".altPartDepthCount = mp7rows::kExtDepthCount, .altPartDepthStart = mp7rows::kExtDepthStart,") &&
                       Has(skin, ".altPartDepth = {mp7rows::kExtDepthMagBone, mp7rows::kExtDepthRoundsBone}, .altGun = &mp7xrows::kMag,") &&
                       Has(skin, ".altBoxMin = mp7rows::kExtBoxMin, .altBoxMax = mp7rows::kExtBoxMax, .reloadDoc = mp7rows::kReloadDoc};");
    // The rules B1 and B2 run: their text as skin.cpp has it.
    const bool rules = Has(skin, "    return (mag.altPartCount && count == mag.altPartCount && start == mag.altPartStart) ||\n"
                                 "           (mag.altRoundsCount && count == mag.altRoundsCount && start == mag.altRoundsStart) ||\n"
                                 "           (mag.altPartDepthCount && count == mag.altPartDepthCount && start == mag.altPartDepthStart);") &&
                       Has(skin, "    if (!mag.partRequired)\n        return;\n    if (mag.partCount && count == mag.partCount && start == mag.partStart)\n"
                                 "        g_magPartSeenAt.store(now, std::memory_order_relaxed);\n    else if (IsAltMagDraw(mag, count, start))\n"
                                 "        g_magAltSeenAt.store(now, std::memory_order_relaxed);") &&
                       Has(skin, "            NoteMagDraws(*mag, count, start, now);") && Has(skin, "    if (mag && mag->partRequired) {") &&
                       Has(skin, "        if (!part || now - part > 2000 || (alt && now - alt <= 2000)) {") &&
                       Has(skin, "    if (kind.reloadUnfitted && !kind.standInReload && !g_unfitted.load(std::memory_order_relaxed)) {") &&
                       Has(skin, "kind.mag && kind.mag->reloadDoc ? kind.mag->reloadDoc : \"docs/research/scar-h.md 10.2\"") &&
                       Has(skin, "static_assert(UnfittedRowsRefused(), ") && Has(skin, "           IsAltMagDraw(mag, count, start);");
    const bool sites[9] = {
        // Its default in one place (the review of 2026-12-09, as asvaltest A7 holds the AS Val's): mp7rows::kOnByDefault where g_mp7 starts, where it goes
        // back with no weapon.txt and what a read with no line takes, none of them a bare true, false, 1 or 0.
        Has(skin, "std::atomic<bool> g_mp7{mp7rows::kOnByDefault};") && !Has(skin, "g_mp7{true}") && !Has(skin, "g_mp7{false}"),
        Has(skin, "g_mp7.store(mp7rows::kOnByDefault, std::memory_order_relaxed);") && !Has(skin, "g_mp7.store(true") && !Has(skin, "g_mp7.store(false"),
        Has(skin, "    int mp7 = mp7rows::kOnByDefault ? 1 : 0;") && !Has(skin, "int mp7 = 1;") && !Has(skin, "int mp7 = 0;"),
        Has(skin, "if (const char* mw = weaponwords::WordAt(line, \"mp7\")) {"),
        Has(skin, "if (g_mp7.exchange(mp7 != 0) != (mp7 != 0)) {") &&
            Has(skin, "(mp7 != 0) == mp7rows::kOnByDefault ? (mp7 ? \", the default\" : \", or no line: the default\") : \"\";") &&
            Has(skin, "Log(\"Held gun: the MP7 the game's own, as before it (its hold and its reload: weapon.txt mp7 0%s)\", byDefault);") &&
            Has(skin, "Log(\"Held gun: the MP7 held and worked by the mod (weapon.txt mp7 1%s: its hold,") &&
            Has(skin, "Log(\"Held gun: the MP7 held by the mod (weapon.txt mp7 1%s: its hold,") && !Has(skin, "weapon.txt mp7 1, the default"),
        Has(skin, "constexpr int kOptInF2000 = kOptInAsVal + 1, kOptInG36c = kOptInF2000 + 1, kOptInSg553 = kOptInG36c + 1, kOptInMp7 = kOptInSg553 + 1,"),
        Has(skin, "case kOptInMp7:\n        return g_mp7.load(std::memory_order_relaxed);"),
        Has(skin, "!mp7rows::kEyeMeasured, kOptInMp7,"),
        Has(skin, "{kOptInMp7, mp7rows::kBody, mp7rows::kEyeMeasured, mp7rows::kReloadMeasured},"),
    };
    int site = 0;
    for (bool s : sites)
        site += s;
    const bool parts = Has(skin, "{mp7rows::kBody, mp7rows::kDotsCount, mp7rows::kDotsStart},") && Has(skin, "{mp7rows::kBody, mp7rows::kEyeZ, mp7rows::kRearZ},");
    const bool spread = Has(skin, "mp7rows::kSpeed},  // the MP7 (mp7rows::kSpreadRow)") && Has(skin, "\"mp7rows.h's spread row is the MP7's\"") &&
                        Has(skin, "sg553rows::kSpreadRow + 1 == mp7rows::kSpreadRow && ") &&
                        (Has(skin, "std::size(kGuns) == mp7rows::kSpreadRow + 1,") || Has(skin, "mp7rows::kSpreadRow + 1 == "));  // (the table's last, or a row after it)
    const std::string speeds = Function(skin, "bool IsBulletSpeed(float v) {");
    const bool listed = Has(speeds, "if (v == 430.0f || v == 390.0f)") && !Has(speeds, "420.0f");
    const bool well = Has(skin, ": std::strcmp(shape, \"mp7\") == 0    ? -mp7rows::kMag.mouth");
    char what[700];
    std::snprintf(what, sizeof(what), "skin.cpp: its kHeldKinds row of its header's constants (reloadUnfitted, its reload's own note) %d, its HeldMagBones (its "
                                      "magazine's socket, partRequired, the extended one's draws) %d, the rules B1 and B2 run, as there %d, the word's nine sites (its "
                                      "default mp7rows::kOnByDefault, %s, in the flag, its reset and a read with no line, never a bare value; its change line's \"the "
                                      "default\" by it) %d of 9, kHeldParts' dots row and its kHeldEyes row %d, its scatter row and asserts (the chain's last) %d, "
                                      "IsBulletSpeed's 390 and never 420 %d, the well's line %d",
                  row, bones, rules, mp7rows::kOnByDefault ? "on" : "off", site, parts, spread, listed, well);
    Check(row && bones && rules && site == 9 && parts && spread && listed && well, "S1", what);
}

void S2(const std::string& src) {
    const std::string tools = src + "\\..\\tools";
    const bool name = std::strcmp(gunprofile::NameOf("mp7"), "MP7") == 0 && gunprofile::RowOf("mp7") == gunprofile::RowOf("sg553") + 1;
    // Its shape: the frame with its T handle left out, its stock kept turned as it rests (the critic's 10th), its trigger at rest.
    const shaperecipes::Recipe* recipe = shaperecipes::Find("mp7");
    bool shape = recipe && recipe->frameBone == kFrameBone && std::strcmp(recipe->leaveOut, "0") == 0 && recipe->drawCount == 1 &&
                 recipe->draws[0].count == kBody && recipe->draws[0].start == kBodyStart && recipe->draws[0].ibBytes == kIndexBytes &&
                 recipe->draws[0].vbBytes == kVertexBytes && recipe->draws[0].bones == 4 && recipe->draws[0].restCount == 2;
    if (shape) {
        const shaperecipes::Rest& stock = recipe->draws[0].rest[0];
        const shaperecipes::Rest& trigger = recipe->draws[0].rest[1];
        shape = stock.bone == kStockBone && stock.turned && stock.at[0] == kStockRest[3] && stock.at[1] == kStockRest[7] && stock.at[2] == kStockRest[11] &&
                trigger.bone == kTriggerBone && !trigger.turned && trigger.at[0] == kTriggerRest[0] && trigger.at[1] == kTriggerRest[1] &&
                trigger.at[2] == kTriggerRest[2];
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                shape = shape && stock.turn[i * 3 + j] == kStockRest[i * 4 + j];
    }
    const gunbodies::Body* body = gunbodies::For("mp7");
    const bool fitted = body && body->spec && body->spec->capacity == 20 && body->spec->massRound == 0.0064f && body->spec->massEmpty == 1.9f &&
                        Near(body->hullMax[2], kMuzzle[2], 0.001f) && body->spec->hullPoints > 8;
    const bool sound = magsound::Of("mp7") == magsound::Stuff::kPlastic;
    const recoilguns::Row* r = RecoilRow();
    const bool recoil = r && r->body == kBody && r->shape && std::strcmp(r->shape, "mp7") == 0 && r->kind == recoil::Kind::kSmg && r->magazine == 21 &&
                        r->speed == kSpeed;
    const std::string loose = ReadText(src + "\\loose.cpp"), casings = ReadText(src + "\\casings.cpp"), kick = ReadText(tools + "\\recoil\\kick.tsv"),
                      sounds = ReadText(tools + "\\gamesounds.cpp"), holdpic = ReadText(tools + "\\holdpic.cpp"), fit = ReadText(tools + "\\gunbodyfit.cpp"),
                      speeds = ReadText(tools + "\\bulletspeedtest.cpp"), input = ReadText(src + "\\input.cpp");
    if (loose.empty() || casings.empty() || kick.empty() || sounds.empty() || holdpic.empty() || fit.empty() || speeds.empty() || input.empty()) {
        Skip("S2", "the sources not all there (" + src + ", " + tools + ")");
        return;
    }
    char want[400];
    std::snprintf(want, sizeof(want), "{\"mp7\", {%.4ff, %.4ff, %.4ff}, {%.4ff, %.4ff, %.4ff}, 0.0f, 0.0f, 0.05f, 0.0064f, 20, 1.15f},", kBoxMin[0], kBoxMin[1],
                  kBoxMin[2], kBoxMax[0], kBoxMax[1], kBoxMax[2]);
    const bool looseRow = Has(loose, want);
    std::snprintf(want, sizeof(want), "{\"mp7\", casings::k9, {%.3ff, %.3ff, %.3ff}, {%.1ff, %.1ff, %.1ff}, {%.1ff, %.1ff, %.1ff},", kPort[0], kPort[1], kPort[2],
                  kPortTurn[0], kPortTurn[1], kPortTurn[2], kPortZoomTurn[0], kPortZoomTurn[1], kPortZoomTurn[2]);
    const bool casing = Has(casings, want);
    std::snprintf(want, sizeof(want), "MP7\tweapons/mp7/mp7\tsmg\t%u\tmp7\trecorded\t1.75\t47\t2.27\t63\t-\t0\tauto\t0.9\t0.25\t0.1\t1\t0\t3.13\t-\t", kBody);
    const bool kickLine = Has(kick, want);
    // gamesounds: its two waves, its four cuts at mp7rows.h's times, on the study's and the reload list; no lever clip (neither wave draws its handle).
    bool clips = Has(sounds, "static const char* const kMp7Long = \"mp7/mp7_reload_long_wave\";") &&
                 Has(sounds, "static const char* const kMp7Short = \"mp7/mp7_reload_short_wave\";") && !Has(sounds, "{\"lever\", \"mp7\"") &&
                 Has(sounds, "    \"mp7/mp7_reload_long_wave\", \"mp7/mp7_reload_short_wave\",\n");
    const struct {
        const char* clip;
        const char* wave;
        double from, to;
    } cuts[] = {{"mag_out", "kMp7Long", kMagOutFrom, kMagOutTo},
                {"mag_in", "kMp7Short", kMagInFrom, kMagInTo},
                {"mag_in_bolt", "kMp7Long", kMagInBoltFrom, kMagInBoltTo},
                {"bolt", "kMp7Long", kBoltFrom, kBoltTo}};
    for (const auto& c : cuts) {
        std::snprintf(want, sizeof(want), "{\"%s\", \"mp7\", %s, %.3f, %.3f, ", c.clip, c.wave, c.from, c.to);
        clips = clips && Has(sounds, want);
    }
    std::snprintf(want, sizeof(want), "{\"mp7\", \"MP7_partial_gloves.bin\", %u, %u, \"mesh_24186_0_\", %d, {%.4ff, %.4ff, %.4ff}, {%.4ff, %.4ff, %.4ff}, false},", kBody,
                  kBodyStart, kFrameBone, kRightPalm[0], kRightPalm[1], kRightPalm[2], kLeftPalm[0], kLeftPalm[1], kLeftPalm[2]);
    const bool hold = Has(holdpic, want);
    const bool fitRow = Has(fit, "{\"mp7\", \"MP7\", \"Mp7\", 24186, 0, 3, 3, 1u << 0, 1.9f, 0.0064f, 20, 1.0f, kPolymer, false, {}, {}, {}},");
    const bool bullets = Has(speeds, "constexpr float kStreetSpeeds[] = {430, 390};");
    const bool x = Has(input, "if (const handmag::Gun* gun = skin::HeldMagGun(); gun && gun->button) {");
    char what[800];
    std::snprintf(what, sizeof(what), "gunprofile's name after the SG 553's %d; its shape's recipe (frame 3, its T handle left out, its stock kept turned as it rests, its "
                                      "trigger) %d; its loose body (20 of 6.4 g, 1.9 kg, the hull to its muzzle) %d; its magazine polymer %d; recoilguns.h's row (its body, "
                                      "its shape, 21, 390 m/s) %d; loose.cpp's row %d, casings.cpp's (9 mm brass, flagged) %d, kick.tsv's recorded line on its body %d; "
                                      "gamesounds' two waves and four cuts, no lever clip %d; holdpic's row %d, gunbodyfit's %d; bulletspeedtest's 390 %d; input.cpp's X for button guns, through HeldMagGun %d",
                  name, shape, fitted, sound, recoil, looseRow, casing, kickLine, clips, hold, fitRow, bullets, x);
    Check(name && shape && fitted && sound && recoil && looseRow && casing && kickLine && clips && hold && fitRow && bullets && x, "S2", what);
}

// ---------------------------------------------------------------- --rest

void S3(const std::string& src) {
    const std::string hands = ReadText(src + "\\hands.cpp"), mag = ReadText(src + "\\handmag.h");
    if (hands.empty() || mag.empty()) {
        Skip("S3", "no " + src + "\\hands.cpp or handmag.h");
        return;
    }
    const char* kRule = "if (seatChambers) {";
    const size_t seat = hands.find("if (heldMag.seated) {");
    const size_t insert = seat == std::string::npos ? std::string::npos : hands.find("ammo::Insert();", seat);
    const size_t rule = insert == std::string::npos ? std::string::npos : hands.find(kRule, insert);
    const size_t next = seat == std::string::npos ? std::string::npos : hands.find("if (heldMag.leverTaken)", seat);
    const bool inSeat = rule != std::string::npos && next != std::string::npos && rule < next;
    const size_t after = rule == std::string::npos ? std::string::npos : hands.find_first_not_of(" \t\r\n", rule + std::strlen(kRule));
    const bool clears = after != std::string::npos && hands.compare(after, 18, "g_heldDry = false;") == 0 && hands.find(kRule, rule + 1) == std::string::npos;
    const bool byDefault = Has(mag, "bool seatChambers = false;");
    const bool mp7 = kMag.seatChambers && !kMag.boltCatch;
    // Its sound there: the home and the bolt after it (its own empty reload's) while the gun is still dry, before the rule clears it; its mag_in else.
    const char* kSound = "if (!(seatChambers && PlayGunsOwnOnly(\"mag_in_bolt\")))\n                PlayGunsOwn(\"mag_in\", \"mag_in\");";
    const size_t sound = insert == std::string::npos ? std::string::npos : hands.find(kSound, insert);
    const bool sounded = sound != std::string::npos && rule != std::string::npos && sound < rule;
    // Which it is, read after the magazine's rounds went in: a flagged gun run dry, and not its own empty magazine back in ("magrounds 1").
    const size_t which = insert == std::string::npos ? std::string::npos
                                                     : hands.find("const bool noneIn = gundetail::MagRounds() && ammo::Get(loaded, spare) && loaded <= 1;\n            "
                                                                  "const bool seatChambers = magGun && magGun->seatChambers && g_heldDry && !g_heldHomeEmpty && !noneIn;", insert);
    const bool told = which != std::string::npos && sound != std::string::npos && which < sound;
    char what[400];
    std::snprintf(what, sizeof(what), "the rule inside the seat's block after ammo::Insert %d, clearing the dry chamber, once %d; handmag.h's flag false by default %d; "
                                      "the MP7's on, no bolt catch %d; the sound of a dry one the home and the bolt after it, before the rule clears it %d; none with an empty one pushed back in %d",
                  inSeat, clears, byDefault, mp7, sounded, told);
    Check(inSeat && clears && byDefault && mp7 && sounded && told, "S3", what);
}

void S4(const std::string& src) {
    const std::string skin = ReadText(src + "\\skin.cpp");
    if (skin.empty()) {
        Skip("S4", "no " + src + "\\skin.cpp");
        return;
    }
    const auto times = [&](const char* what) {
        int n = 0;
        for (size_t at = skin.find(what); at != std::string::npos; at = skin.find(what, at + 1))
            ++n;
        return n;
    };
    // The word: on by default in the flag, its reset and a read with no line; read before "mp7"; its change said.
    const size_t magWord = skin.find("if (const char* mg = weaponwords::WordAt(line, \"mp7mag\")) {"), word = skin.find("if (const char* mw = weaponwords::WordAt(line, \"mp7\")) {");
    const bool named = Has(skin, "std::atomic<bool> g_mp7Mag{true};") && Has(skin, "g_mp7Mag.store(true, std::memory_order_relaxed);") && Has(skin, "    int mp7Mag = 1;") &&
                       magWord != std::string::npos && word != std::string::npos && magWord < word && Has(skin, "sscanf_s(mg + 6, \"%d\", &mp7Mag);") &&
                       Has(skin, "if (g_mp7Mag.exchange(mp7Mag != 0) != (mp7Mag != 0))");
    // The hook: each draw looked at once, before anything draws; the magazine after the body however that's drawn, before a gun the mod hosts; nowhere else.
    // (Where the game's own way draws the body, others' lines may stand between: what's drawn after Dima's arms'. Nothing that leaves in between. The draw may stand under
    // "dimabody"'s question too, which leaves out pieces of Dima's own body alone: never set for a gun's draw.)
    const size_t own = skin.find("\n        DrawOwnMag(which, ctx, ownMag, false);\n");
    size_t drawn = own == std::string::npos ? own : skin.rfind("\n        g_origDrawIndexed[which](ctx, count, start, base);\n", own);
    const size_t asked = own == std::string::npos ? own : skin.rfind("\n        if (bodyOut == DimaOut::kNone)\n            g_origDrawIndexed[which](ctx, count, start, base);\n", own);
    if (asked != std::string::npos && Has(skin, "        const DimaOut bodyOut = dimaDraw >= 0 ? DimaBodyOut(ctx, dimaDraw) : DimaOut::kNone;\n") && (drawn == std::string::npos || asked > drawn))
        drawn = asked;
    const size_t hosted = own == std::string::npos ? own : skin.find("\n        HostLying(which, ctx);", own);
    const bool asGame = drawn != std::string::npos && hosted != std::string::npos && skin.find("return;", drawn) > hosted && skin.find("\n    }\n", drawn) > hosted;
    const bool hook = times("OwnMagDraw(ctx, count, start, base);") == 1 && times("DrawOwnMag(which, ctx, ownMag, ") == 2 && asGame &&
                      Has(skin, "            else if (DrawHeldPart(which, ctx, count, start, base)) {\n                DrawOwnMag(which, ctx, ownMag, true);\n                HostLying(which, ctx);");
    // What a draw is to it: nothing at all without both words; only the player's own in the first person's pass; the game's own magazine ends it.
    const std::string what = Function(skin, "OwnMagPass OwnMagDraw(");
    const bool asks = Has(what, "    if (!g_mp7.load(std::memory_order_relaxed) || !g_mp7Mag.load(std::memory_order_relaxed) || base != 0)\n        return kOwnMagNone;") &&
                      Has(what, "!PlayersOwn(u.bytes)") && Has(what, "if (stencil != kFirstPersonStencil)\n        return kOwnMagNone;") &&
                      Has(what, "        g_ownMagWatch.Games();\n        if (g_ownMagWatch.Says(ownmag::Watch::kGames))\n            Log(") &&
                      Has(what, "std::memory_order_relaxed);\n    g_ownMagWatch.Body(frame, colour);\n    if (!g_ownMagWatch.Ours())\n        return kOwnMagNone;");
    // The draws go the game's own way (DrawHeldPart, by its counts), the body's buffers and its block put back after.
    const std::string draw = Function(skin, "void DrawOwnMag(");
    const size_t swapped = draw.find("t_upload.bytes.swap(t_ownBlock);"), part = draw.find("DrawHeldPart(which, ctx, section.count, section.start, 0);"),
                 back = swapped == std::string::npos ? std::string::npos : draw.find("t_upload.bytes.swap(t_ownBlock);", swapped + 1);
    const bool draws = part != std::string::npos && swapped < part && back != std::string::npos && part < back && Has(draw, "    const ownmagdraw::Stream body(ctx);") &&
                       Has(draw, "    if (!body.Takes(part.section[first]))\n        return;") && Has(skin, "    if (partSay && !t_ownMag)");
    const bool steps = Has(skin, "        TakeFrameOfRig();\n        StepOwnMag(ownMagAsked);");
    // The sprint that breaks a reload off: read before anything's asked whose it is (its beginning is what counts), by the key and the stick alone: never by
    // Sprinting, true lying prone and a second after one.
    const std::string asking = Function(skin, "ownmag::Follower::In OwnMagAsked("), input = ReadText(src + "\\input.cpp");
    const size_t sprint = asking.find("    in.sprint = input::SprintHeld();"), leaves = asking.find("return in;");
    const bool sprints = sprint != std::string::npos && sprint < leaves && !Has(asking, "= input::Sprinting()") &&
                         Has(input, "bool SprintHeld() {\n    return g_sprintDownNow && g_forwardNow > stance::kSprintForward;\n}");
    // What's written down of the mod's own draws marked as the mod's: the recording, the scan's line and its once-a-launch key; whose the magazine is said each
    // time the watch has it to say, not once a launch.
    const std::string scan = Function(skin, "void ScanOwnDraw(");
    const bool marks = Has(scan, "Record(count, -1, ownmag::RecordedStart(start, t_ownMag), u.bytes, kPaletteBones);") && Has(scan, "^ (t_ownMag ? 1ull << 63 : 0ull)).second)") &&
                       Has(scan, "    Log(\"Draw scan: %s%u %u %d stride") && Has(scan, "t_ownMag ? \"the mod's own \" : \"\",") && Has(scan, "if (count < 4000 && !t_ownMag && g_glassDump") &&
                       draw.find("        t_ownMag = true;") < draw.find("            ScanOwnDraw(ctx, section.count, section.start, 0);") &&
                       Has(draw, "    if (pass == kOwnMagColour && g_ownMagWatch.Says(ownmag::Watch::kMods)) {");
    // Its mesh not there: looked for again only while the maker may still be at it, and once after.
    const std::string want = Function(skin, "void WantOwnMag(");
    const bool looks = Has(want, "!(state == kOwnMagMissing && !g_ownMagLastLook.load(std::memory_order_relaxed) &&") &&
                       Has(want, "    g_ownMagLastLook.store(!sounds::PartsMaking(), std::memory_order_relaxed);\n    if (HANDLE thread = CreateThread(");
    // The refusal, as before where the mod has no mesh to draw: still refused, its line said once it has stood 2 s, with why.
    const std::string says = Function(skin, "static void SayMagWaits(");
    const bool refuses = Has(skin, "            SayMagWaits(kind, *mag, now, alt && now - alt <= 2000);\n            return nullptr;") && Has(says, "< 2000 || s_partSaid.exchange(true") &&
                         Has(says, "magazine by hand waits for its own magazine's draw (%u/%u not drawn on this one for 2 s") && Has(says, "weapon.txt mp7mag 0");
    char said[900];
    std::snprintf(said, sizeof(said), "skin.cpp: \"mp7mag\" on by default and read before \"mp7\" %d; each draw looked at once, the magazine after the body both ways and "
                                      "before a hosted gun %d; nothing without both words, only the player's own in the first person's pass, the game's own ending it %d; the "
                                      "game's own way of drawing it, all put back after %d; its step after the game's hands are taken %d; the refusal after 2 s, and why %d",
                  named, hook, asks, draws, steps, refuses);
    Check(named && hook && asks && draws && steps && refuses, "S4", said);
    std::snprintf(said, sizeof(said), "skin.cpp and input.cpp: the sprint read for it first, by its key and the stick alone %d; the mod's own draws marked as the mod's in the recording, the "
                                      "scan's line and its key, whose it is said each time it's the watch's to say %d; its mesh looked for again only while the maker may make it, and once "
                                      "after %d",
                  sprints, marks, looks);
    Check(sprints && marks && looks, "S4", said);
}

int WriteRest(const std::string& dir) {
    float rests[4][12];
    Rests(rests);
    const float identity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    auto put = [&](unsigned count, unsigned start, std::initializer_list<const float*> entries) {
        // gamesounds --mesh's palette file: 1024 floats, each entry a 3x4 (the identity past the draw's own), its last 4 floats 0.
        std::vector<float> palette(1024, 0.0f);
        for (size_t b = 0; b < palette.size() / 12; ++b)
            std::memcpy(&palette[b * 12], identity, sizeof(identity));
        size_t b = 0;
        for (const float* e : entries)
            std::memcpy(&palette[b++ * 12], e, 12 * sizeof(float));
        const std::string stem = dir + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_";
        if (!Exists(stem + "vb0.bin")) {
            std::printf("mp7test --rest: no dump %u/%u in %s (%s, %s, then copy them there)\n", count, start, dir.c_str(), kMakeMesh, kMakeMags);
            return false;
        }
        std::ofstream o(stem + "bones.bin", std::ios::binary);
        o.write(reinterpret_cast<const char*>(palette.data()), static_cast<std::streamsize>(palette.size() * sizeof(float)));
        std::printf("mp7test --rest: %sbones.bin\n", stem.c_str());
        return static_cast<bool>(o);
    };
    const bool ok = put(kBody, kBodyStart, {rests[0], rests[1], rests[2], rests[3]}) && put(kDepth, kDepth, {rests[0], rests[1], rests[2], rests[3]}) &&
                    put(kDotsCount, kDotsStart, {identity}) && put(kRoundsCount, kRoundsStart, {kRoundsRest, kMagRest}) &&
                    put(kMagCount, kMagStart, {kMagRest, kRoundsRest}) && put(kMagDepthCount, kMagDepthStart, {kRoundsRest, kMagRest}) &&
                    put(kExtMagCount, kExtMagStart, {kMagRest, kRoundsRest}) && put(kExtRoundsCount, kExtRoundsStart, {kRoundsRest, kMagRest}) &&
                    put(kExtDepthCount, kExtDepthStart, {kMagRest, kRoundsRest});
    return ok ? 0 : 1;
}

std::string OwnSources() {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string path = self;
    for (int up = 0; up < 2; ++up) {
        const size_t slash = path.find_last_of("\\/");
        if (slash == std::string::npos)
            return "src";
        path.resize(slash);
    }
    return path + "\\src";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2 && std::strcmp(argv[1], "--rest") == 0)
        return WriteRest(argv[2]);
    const std::string dir = argc > 1 ? argv[1] : "build";
    const std::string src = argc > 2 ? argv[2] : OwnSources();
    std::printf("The MP7 as a held gun (offline): the recordings and dumps in %s, the sources in %s\n", dir.c_str(), src.c_str());
    const GunSpec g = Spec();
    T1();
    Recordings(dir, g);
    D1(dir, g);
    M1(dir);
    M2(dir);
    M3(dir);
    M4(dir);
    B1();
    B2();
    O1(dir);
    O2(dir);
    O3(dir);
    O4(dir);
    O4Moves();
    O5(dir);
    S1(src);
    S2(src);
    S3(src);
    S4(src);
    return Totals("mp7test");
}
