// The hands on the held guns' levers that no reload of the game's shows (src/sidelever.h, handmag::LeverHoldFor), without the game: the right on the levers
// off the gun's middle and on the G36C's, folded out to the gun's right for it; either on the MP7's T handle; either on the M1014's bolt handle
// (src/m1014rows.h: a tube shotgun's, shellload.h's, measured as theirs).
// What was seen, 2026-12-16 08:32 (Comrades, the MP7's reload by hand, weapon.txt "heldtest 1"): the handle going back by itself and the hand a curled
// fist, palm up, 11 cm under it. A hand with no table of its own is a closed fist with its real wrist: put on the knob by a point 5.1 mm inside its own
// middle finger, with no hollow in it for a knob, and then pushed off the gun by the gun's shape, all of it, 2 to 10 cm (up to 18 as it closed).
//   L1  every held gun with a lever, either hand, over the top and from below: LeverHoldFor has a hand and its fingers, its hold a turn; the left's its
//       row's own, the right's that one mirrored on a handle on the gun's middle and its row's rightLever mirrored where it has one (every one off the
//       middle, the G36C's and the MP7's), never the left's. The hands with none yet (Row::bare) have none: said, and checked to be so
//   L2  the right's own (the M1014's left's too) on the guns' own meshes, exactly (tools/handinmesh.h), in both gloves that are drawn on them (the Marines',
//       Dima's: the right glove itself, whose mesh isn't the left's mirrored), the M1014's on Blackburn's bare hands too (Semper Fidelis and The Great
//       Destroyer have it), at rest, half way and drawn all the way back (swung out, a handle that swings): no finger, thumb, palm or cuff deeper than 1.5 mm
//       in the lever or the gun, nor they in it (every 4 mm of the travel as they were fitted); the hand closed on the lever: a finger within 1 mm of it
//       (within 6 on bare hands, whose fingers are that much thinner than the gloves the hands were fitted in), and fingers in front of its bar reaching past
//       the middle of its height (over the top down past it, from below up past it)
//   L3  the plain hook (magposes/bar_lever.h) on the bar it was made on, standing out of a plain wall, put there by sidelever::On, over the top and from
//       below, measured as in L2: nothing deeper than 1.5 mm, a finger on it
//   S1  skin.cpp's positional rows (its text): each one's lever as here and wrapped with its right hands (handmag::WithRight, sidelever.h's)
// Usage: sidelevertest [left] [a folder with the dumps ...] (build by default: mesh_<count>_<first>_* by weapon.txt "dump"; gamemesh\arms1p_rus_mesh by
// gamesounds --mesh; a gun or a glove with none is skipped and named; the MP7's is mp7test's M4). "left": how deep the left's hands from the game's own
// reloads are in their guns too (said, held to nothing: they are drawn as they were). Run from the worktree's root (S1 reads src\). Prints PASS or FAIL per
// check; the exit code is the failures.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "../src/asvalrows.h"
#include "../src/f2000rows.h"
#include "../src/g36crows.h"
#include "../src/handmag.h"
#include "../src/handpose.h"
#include "../src/m249rows.h"
#include "../src/magposes.h"
#include "../src/mp7rows.h"
#include "../src/pkprows.h"
#include "../src/saiga12krows.h"
#include "../src/scarhrows.h"
#include "../src/sg553rows.h"
#include "../src/shellload.h"
#include "../src/sidelever.h"
#include "handinmesh.h"
#include "meshdump.h"

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what.c_str());
    std::fflush(stdout);
}
void Skip(const std::string& what) {
    ++g_skipped;
    std::printf("SKIP %s\n", what.c_str());
}

constexpr float kPi = 3.14159265f;
constexpr float kDeepest = 0.0015f, kTouching = 0.001f, kBareTouching = 0.006f;  // the owner's: nothing deeper in anything drawn; the touching fingers really touch

// A held gun: its lever as its row has it, its mesh (its body's draw, the bone of its frame, the lever's), and the bar the hook goes over: from its root on
// the gun's side out to its end (x, m, + its own side), its middle's height and its front face (z). A handle that swings (the G3A3's) is written folded,
// along the gun: its front is the face towards the gun (root, x; the G36C's on the gun's middle, the one away from the side it swings out to, for either
// hand) and it runs from z to end (z).
struct Row {
    const char* name;
    const char* inSkin;  // its row's name in skin.cpp (null: its header's own)
    handmag::Gun gun;
    int count, first, frame, bone;
    float root, end, y, z;
    const char* bare = "";  // the hands with none yet: "right", "both" (a closed fist with the real wrist)
    bool leftOurs = false;  // the left's are made here too (no hand of the game's there): held to the rule as the right's
    bool bareArms = false;  // its missions have Blackburn's bare arms: measured on them too
};
constexpr handmag::Gun Lever(float x, float y, float z, float travel, const handmag::LeverHand (&right)[2], const float* hold, const float (*fingers)[12],
                             const float* underHold = nullptr, const float (*underFingers)[12] = nullptr, float swing = 0.0f, float px = 0.0f, float pz = 0.0f) {
    handmag::Gun gun{};
    gun.lever[0] = x, gun.lever[1] = y, gun.lever[2] = z;
    gun.leverTravel = travel;
    gun.leverHold = hold, gun.leverFingers = fingers;
    gun.leverUnderHold = underHold, gun.leverUnderFingers = underFingers;
    gun.leverSwing = swing;
    gun.leverPivot[0] = px, gun.leverPivot[1] = pz;
    return handmag::WithRight(gun, right);
}
// The M1014's bolt handle, a tube shotgun's (shellload::kM1014), as a held gun's lever is: its travel and its four hands as they ship.
handmag::Gun M1014() {
    const shellload::Gun& shells = shellload::kM1014;
    handmag::Gun gun{};
    std::copy(shells.handle, shells.handle + 3, gun.lever);
    gun.leverTravel = shells.travel;
    gun.leverHold = shells.handleHand[0][0].hold, gun.leverFingers = shells.handleHand[0][0].fingers;
    gun.leverUnderHold = shells.handleHand[0][1].hold, gun.leverUnderFingers = shells.handleHand[0][1].fingers;
    for (int below = 0; below < 2; ++below)
        gun.rightLever[below] = {shells.handleHand[1][below].hold, shells.handleHand[1][below].fingers};
    return gun;
}
const Row kRows[] = {
    {"AN-94", "kAn94Mag",
     Lever(-0.034f, 0.068f, 0.495f, 0.113f, sidelever::kAn94, magposes::kAn94LeverHold, magposes::kAn94LeverFingers, magposes::kAn94LeverUnderHold, magposes::kAn94LeverUnderFingers),
     16188, 0, 0, 2, 0.016f, 0.034f, 0.0673f, 0.4953f},
    {"RPK-74M", "kRpkMag",
     Lever(-0.05f, 0.04f, 0.48f, 0.10f, sidelever::kRpk, magposes::kRpkLeverOverHold, magposes::kRpkLeverOverFingers, magposes::kRpkLeverUnderHold, magposes::kRpkLeverUnderFingers),
     24492, 0, 3, 0, 0.024f, 0.053f, 0.040f, 0.481f},
    {"AEK-971", "kAek971Mag",
     Lever(-0.031f, 0.054f, 0.451f, 0.092f, sidelever::kAek971, magposes::kAek971LeverHold, magposes::kAek971LeverFingers, magposes::kAek971LeverUnderHold,
           magposes::kAek971LeverUnderFingers),
     21585, 0, 4, 2, 0.016f, 0.034f, 0.054f, 0.4532f},
    {"AK-74M", "kAk74Mag",
     Lever(-0.037f, 0.036f, 0.497f, 0.099f, sidelever::kAk74, magposes::kAk74LeverHold, magposes::kAk74LeverFingers, magposes::kAk74LeverUnderHold, magposes::kAk74LeverUnderFingers),
     21723, 0, 2, 1, 0.016f, 0.041f, 0.0357f, 0.4978f},
    {"AKS-74u", "kAks74uMag",
     Lever(-0.037f, 0.036f, 0.4715f, 0.094f, sidelever::kAks74u, magposes::kAks74uLeverHold, magposes::kAks74uLeverFingers, magposes::kAks74uLeverUnderHold,
           magposes::kAks74uLeverUnderFingers),
     17991, 0, 2, 0, 0.016f, 0.040f, 0.0357f, 0.4728f},
    {"G3A3", "kG3Mag",
     Lever(0.022f, 0.078f, 0.770f, 0.17f, sidelever::kG3a3, magposes::kG3a3LeverHold, magposes::kG3a3LeverFingers, nullptr, nullptr, 53.0f * kPi / 180.0f, 0.001f, 0.738f),
     23064, 0, 0, 3, 0.012f, 0.792f, 0.0776f, 0.752f},
    {"M240", "kM240Mag",
     Lever(-0.062f, -0.002f, 0.442f, 0.129f, sidelever::kM240, magposes::kM240LeverOverHold, magposes::kM240LeverOverFingers, magposes::kM240LeverUnderHold,
           magposes::kM240LeverUnderFingers),
     27588, 2364, 3, 2, 0.024f, 0.062f, -0.002f, 0.4511f},
    {"UMP-45", "kUmp45Mag", Lever(0.026f, 0.061f, 0.5715f, 0.083f, sidelever::kUmp45, magposes::kUmp45LeverHold, magposes::kUmp45LeverFingers), 19314, 234, 2, 1, 0.012f, 0.030f,
     0.0614f, 0.5789f},
    {"M249", nullptr, m249rows::kMag, m249rows::kBody, m249rows::kBodyStart, m249rows::kFrameBone, m249rows::kHandleBone, 0.040f, 0.075f, 0.021f, 0.4773f},
    {"PKP", nullptr, pkprows::kMag, pkprows::kBody, pkprows::kBodyStart, pkprows::kFrameBone, pkprows::kHandleBone, 0.024f, 0.054f, 0.018f, 0.4869f},
    {"Saiga 12K", nullptr, saiga12krows::kMag, saiga12krows::kBody, saiga12krows::kBodyStart, saiga12krows::kFrameBone, saiga12krows::kBoltBone, 0.020f, 0.045f, 0.0362f, 0.4785f},
    {"AS Val", nullptr, asvalrows::kMag, asvalrows::kBody, asvalrows::kBodyStart, asvalrows::kFrameBone, asvalrows::kSlideBone, 0.014f, 0.032f, 0.0257f, 0.4392f},
    {"SG 553", nullptr, sg553rows::kMag, sg553rows::kBody, sg553rows::kBodyStart, sg553rows::kFrameBone, sg553rows::kHandleBone, 0.0205f, 0.033f, 0.0359f, 0.5073f},
    {"F2000", nullptr, f2000rows::kMag, f2000rows::kBody, f2000rows::kBodyStart, f2000rows::kFrameBone, f2000rows::kHandleBone, 0.034f, 0.054f, 0.0498f, 0.560f},
    {"G36C", nullptr, g36crows::kMag, g36crows::kBody, g36crows::kBodyStart, g36crows::kFrameBone, g36crows::kHandleBone, -0.0084f, 0.541f, 0.0620f, 0.512f},
    {"SCAR-H", nullptr, scarhrows::kMag, scarhrows::kBody, scarhrows::kBodyStart, scarhrows::kFrameBone, scarhrows::kSlideBone, 0.012f, 0.030f, 0.0582f, 0.5588f, "all but the left over the top"}  /* (this fork's: the SCAR-L's fitted hand) */,
    {"MP7", nullptr, mp7rows::kMag, mp7rows::kBody, mp7rows::kBodyStart, mp7rows::kFrameBone, mp7rows::kHandleBone, 0.007f, 0.0153f, 0.0313f, 0.1930f},
    {"M1014", nullptr, M1014(), 13377, 0, 3, 0, 0.0162f, 0.0319f, 0.1047f, 0.4957f, "", true, true},
};

float Det(const float* m) {
    return m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
}
bool Turn(const float* m) {
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j) {
            const float d = m[i * 4] * m[j * 4] + m[i * 4 + 1] * m[j * 4 + 1] + m[i * 4 + 2] * m[j * 4 + 2];
            if (std::fabs(d - (i == j ? 1.0f : 0.0f)) > 1e-3f)
                return false;
        }
    return std::fabs(Det(m) - 1.0f) < 2e-3f;
}
const char* Hand(int side) { return side ? "the right" : "the left"; }
const char* Way(bool below) { return below ? "from below" : "over the top"; }

// ---------------------------------------------------------------- L1: a hand for every one
void L1() {
    int hands = 0, fists = 0;
    std::string off;
    for (const Row& row : kRows) {
        const handmag::Gun& gun = row.gun;
        const bool beside = gun.rightLever[0].hold || handmag::OffMiddle(gun.lever[0]);  // (the right's its own)
        for (const int side : {0, 1})
            for (const bool below : {false, true}) {
                if (std::strcmp(row.bare, "both") == 0 || (*row.bare == 'a' && (side == 1 || below)) || (side == 1 && std::strcmp(row.bare, "right") == 0)) {
                    float none[12];
                    const float (*noFingers)[12] = nullptr;
                    ++fists;
                    if (handmag::LeverHoldFor(gun, side, below, none, &noFingers) || noFingers)
                        off += (off.empty() ? "" : "; ") + std::string(row.name) + ", " + Hand(side) + " " + Way(below) + ": has a hand, said to have none";
                    continue;
                }
                float made[12], mirrored[12];
                const float (*fingers)[12] = nullptr;
                const float* hold = handmag::LeverHoldFor(gun, side, below, made, &fingers);
                const std::string who = std::string(row.name) + ", " + Hand(side) + " " + Way(below);
                bool ok = hold && fingers && Turn(hold);
                const bool under = below && gun.leverUnderHold;
                if (ok && side == 0)
                    ok = hold == (under ? gun.leverUnderHold : gun.leverHold) && fingers == (under ? gun.leverUnderFingers : gun.leverFingers);
                if (ok && side == 1) {
                    const handmag::LeverHand& own = gun.rightLever[below && gun.rightLever[1].hold ? 1 : 0];
                    const float* from = beside ? own.hold : under ? gun.leverUnderHold : gun.leverHold;
                    ok = from != nullptr && fingers == (beside ? own.fingers : under ? gun.leverUnderFingers : gun.leverFingers);
                    if (ok) {
                        handmag::MirrorHold(from, 0.0f, mirrored);
                        ok = std::memcmp(mirrored, hold, sizeof(mirrored)) == 0;
                    }
                }
                ++hands;
                if (!ok)
                    off += (off.empty() ? "" : "; ") + who + (hold && fingers ? ": not its row's" : ": none");
            }
    }
    Check(off.empty(), "L1 " + std::to_string(std::size(kRows)) + " guns with a lever, either hand, over the top and from below: " + std::to_string(hands) +
                           " have a hand of their own on it, a turn, the left's its row's, the right's the left's mirrored on a handle on the gun's middle or its "
                           "row's right hand; " + std::to_string(fists) + " none yet (a bare fist, which hands.cpp pushes off the knob)" +
                           (off.empty() ? "" : "; not: " + off));
}

// ---------------------------------------------------------------- L2: on the meshes
std::vector<std::string> g_folders;
bool LoadGun(const Row& row, meshdump::Mesh& lever, meshdump::Mesh& rest) {
    for (const std::string& folder : g_folders) {
        meshdump::Mesh all;
        if (!meshdump::LoadDraw(folder, row.count, row.frame, {}, all, -1, 0, row.first))
            continue;
        lever = rest = meshdump::Mesh{};
        lever.pos = rest.pos = all.pos;
        for (size_t t = 0; t + 2 < all.tris.size(); t += 3) {
            int on = 0;
            for (size_t c = 0; c < 3; ++c)
                on += all.part[static_cast<size_t>(all.tris[t + c])] == row.bone;
            for (size_t c = 0; c < 3; ++c)
                (on == 3 ? lever : rest).tris.push_back(all.tris[t + c]);
        }
        return !lever.tris.empty();
    }
    return false;
}

handinmesh::Glove gloves[3][2];  // [the Marines', Dima's, Blackburn's bare hands][left, right]
bool have[3] = {};
const char* const kGlove[3] = {"the Marines' gloves", "Dima's gloves", "bare hands"};
void LoadGloves() {
    for (const std::string& folder : g_folders) {
        have[0] = have[0] || (handinmesh::LoadMarines(folder, gloves[0][0]) && handinmesh::LoadMarines(folder, gloves[0][1], true));
        const std::string his = folder + "\\gamemesh\\arms1p_rus_mesh";
        have[1] = have[1] || (handinmesh::LoadDimas(his, gloves[1][0]) && handinmesh::LoadDimas(his, gloves[1][1], true));
        have[2] = have[2] || (handinmesh::LoadBare(folder, gloves[2][0]) && handinmesh::LoadBare(folder, gloves[2][1], true));
    }
    if (!have[0])
        Skip("L2, L3 the Marines' gloves: no mesh_13755_15051_* (weapon.txt \"dump 13755 15051\")");
    if (!have[1])
        Skip("L2, L3 Dima's gloves: no gamemesh\\arms1p_rus_mesh (gamesounds --mesh)");
    if (!have[2])
        Skip("L2 the bare hands: no mesh_18108_16053_* (weapon.txt \"dump 18108 16053\")");
}

// Every one of count by f, on as many threads as there are.
template <typename F>
void Each(size_t count, F f) {
    std::atomic<size_t> next{0};
    std::vector<std::thread> threads;
    for (unsigned i = 0; i < std::clamp(std::thread::hardware_concurrency(), 1u, 16u); ++i)
        threads.emplace_back([&] {
            for (size_t k; (k = next++) < count;)
                f(k);
        });
    for (std::thread& t : threads)
        t.join();
}

// One hand on one gun's lever in one pair of gloves.
struct Job {
    const Row* row;
    int side, glove;
    bool below, ours;  // ours: held to the rule (the right's own); the others' said with "left"
    const handinmesh::Piece *lever, *rest;
    bool ok = false;
    std::string said;
};
void Measure(Job& job) {
    const Row& row = *job.row;
    const handmag::Gun& gun = row.gun;
    const int side = job.side;
    const bool below = job.below;
    float made[12], left[12];
    const float (*fingers)[12] = nullptr;
    const float* hold = handmag::LeverHoldFor(gun, side, below, made, &fingers);
    if (!hold || !fingers) {
        job.said = "no hand";
        return;
    }
    side ? handmag::MirrorHold(hold, 0.0f, left) : static_cast<void>(std::memcpy(left, hold, sizeof(left)));
    float skin[handpose::kBones][12];
    if (job.glove == 2) {  // (bare skin: the table without the glove's widening)
        handpose::SkinTable(fingers, skin);
        fingers = skin;
    }
    // The lever as this hand has it: swung out to its side, a handle that swings (not from below with the left's own hand there, fitted on it folded).
    // (Every move is the hand's with the lever from its rest, so the lever itself is measured at rest, the gun along the way.)
    const bool folded = gun.leverSwing != 0.0f;
    const float angle = below && gun.leverUnderHold ? 0.0f : gun.leverSwing * handmag::SwingSide(gun, side);
    const float c = std::cos(angle), s = std::sin(angle), px = gun.leverPivot[0], pz = gun.leverPivot[1];
    const handinmesh::Posed hand = handinmesh::Pose(gloves[job.glove][side], fingers, left, side == 1);
    const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    const handinmesh::Depth on = handinmesh::Between(hand, *job.lever, still, 0.002f, job.glove == 2 ? 0.01f : 0.004f);
    handinmesh::Depth in;
    for (const float back : {0.0f, 0.5f * gun.leverTravel, gun.leverTravel}) {
        const float move[12] = {c, 0, s, px - (c * px + s * pz), 0, 1, 0, 0, -s, 0, c, pz - (-s * px + c * pz) - back};
        in.Add(handinmesh::Between(hand, *job.rest, move, 0.002f, 0.0f));
    }
    // The fingers in front of the bar: how far past its middle they go, within its length.
    float past = -1.0f, nearest = 1.0f;
    int which = 1;
    const float out = gun.lever[0] < -0.01f ? -1.0f : gun.lever[0] > 0.01f ? 1.0f : side == 1 ? -1.0f : 1.0f;
    for (size_t t = 0; t < hand.all.Count(); ++t) {
        if (hand.all.label[t] < 1 || hand.all.label[t] > 4)
            continue;
        for (int v = 0; v < 3; ++v) {
            const float* p = hand.all.Tri(t) + v * 3;
            const float before = folded ? row.root - p[0] * out : p[2] - row.z, along = folded ? p[2] : p[0] * out;
            if (before > -0.001f && before < 0.03f && along > (folded ? row.z : row.root) && along < row.end + 0.001f)
                past = std::max(past, below ? p[1] - row.y : row.y - p[1]);
        }
    }
    for (int f = 0; f < 5; ++f)
        if (on.off[f] < nearest)
            nearest = on.off[f], which = f;
    int onPart = 1, inPart = 1;
    const float inLever = on.Most(&onPart), inGun = in.Most(&inPart);
    job.ok = inLever <= kDeepest && inGun <= kDeepest && nearest <= (job.glove == 2 ? kBareTouching : kTouching) && past > 0.0f;
    char text[400];
    std::snprintf(text, sizeof(text), "%s: %.2f mm in the lever or it in the hand (the %s), %.2f in the gun over its travel (the %s), the %s %.1f mm off the lever, in front of it "
                                      "%.1f mm past its middle",
                  kGlove[job.glove], inLever * 1000.0f, handinmesh::kPartName[onPart], inGun * 1000.0f, handinmesh::kPartName[inPart], handinmesh::kPartName[which],
                  nearest * 1000.0f, past * 1000.0f);
    job.said = text;
}

void L2(bool leftToo) {
    if (!have[0] && !have[1])
        return;
    struct Pieces {
        bool there = false;
        handinmesh::Piece lever, rest;
    };
    std::vector<Pieces> pieces(std::size(kRows));
    Each(pieces.size(), [&](size_t i) {
        meshdump::Mesh lever, rest;
        if (std::strcmp(kRows[i].name, "MP7") != 0 && LoadGun(kRows[i], lever, rest))  // (the MP7's on its own mesh: mp7test M4)
            pieces[i] = {true, handinmesh::PieceOf(lever), handinmesh::PieceOf(rest)};
    });
    std::vector<Job> jobs;
    for (size_t i = 0; i < pieces.size(); ++i) {
        const Row& row = kRows[i];
        const handmag::Gun& gun = row.gun;
        if (!pieces[i].there) {
            if (std::strcmp(row.name, "MP7") != 0)
                Skip(std::string("L2 the ") + row.name + ": no mesh_" + std::to_string(row.count) + "_" + std::to_string(row.first) + "_* at rest");
            continue;
        }
        const bool beside = gun.rightLever[0].hold || handmag::OffMiddle(gun.lever[0]);
        for (const int side : {0, 1}) {
            const bool ours = side == 1 ? beside : row.leftOurs;
            if (side == 1 ? !gun.rightLever[0].hold : !(leftToo || ours) || !gun.leverHold)
                continue;
            for (const bool below : {false, true}) {
                if (below && !(side == 1 && beside ? gun.rightLever[1].hold : gun.leverUnderHold))
                    continue;  // (the same hand both ways)
                for (int g = 0; g < (row.bareArms ? 3 : 2); ++g)
                    if (have[g])
                        jobs.push_back({&row, side, g, below, ours, &pieces[i].lever, &pieces[i].rest});
            }
        }
    }
    Each(jobs.size(), [&](size_t i) { Measure(jobs[i]); });
    for (const Job& job : jobs) {
        const std::string what = std::string("the ") + job.row->name + ", " + Hand(job.side) + " " + Way(job.below) + ", " + job.said;
        if (job.ours)
            Check(job.ok, "L2 " + what);
        else
            std::printf("INFO L2 (the game's own hand there, as it was) %s\n", what.c_str());
    }
}

// ---------------------------------------------------------------- L3: the plain hook on its own bar
// A box between two corners, its faces outwards.
void Box(const float* a, const float* b, meshdump::Mesh& m) {
    const int at = static_cast<int>(m.pos.size() / 3);
    for (int c = 0; c < 8; ++c)
        for (int k = 0; k < 3; ++k)
            m.pos.push_back(c >> k & 1 ? std::max(a[k], b[k]) : std::min(a[k], b[k]));
    for (const int t : {0, 2, 3, 0, 3, 1, 4, 5, 7, 4, 7, 6, 0, 1, 5, 0, 5, 4, 2, 6, 7, 2, 7, 3, 0, 4, 6, 0, 6, 2, 1, 3, 7, 1, 7, 5})
        m.tris.push_back(at + t);
}

void L3() {
    float deepest = 0.0f, loosest = 0.0f;
    int measured = 0;
    bool turns = true;
    for (const bool index : {false, true})
        for (const bool below : {false, true}) {
            // The left hand that is the right's mirror image, on the gun mirrored: the bar's root 2 cm out, as bar_lever.h has the bar (44 mm out of its wall: to
            // its own side with the index by the gun, to the other's with the little finger), from below turned half round with the hook.
            const float root[3] = {0.02f, 0.04f, 0.5f};
            const sidelever::Hold hold = sidelever::On(index ? magposes::kBarIndexHold : magposes::kBarLittleHold, below, root[0], root[1], root[2]);
            turns = turns && Turn(hold.m);
            const float turn = below ? -1.0f : 1.0f;
            const float boxes[2][2][2][3] = {{{{-0.044f, -0.0050f, -0.0145f}, {0.004f, 0.0050f, 0.0f}}, {{0.0f, -0.14f, -0.25f}, {0.06f, 0.030f, 0.14f}}},
                                             {{{-0.004f, -0.0055f, -0.018f}, {0.044f, 0.0055f, 0.0f}}, {{-0.06f, -0.14f, -0.25f}, {0.0f, 0.14f, 0.14f}}}};
            meshdump::Mesh parts[2];  // (the bar, the wall; on the gun itself: x the other way)
            for (int i = 0; i < 2; ++i) {
                const float(&c)[2][3] = boxes[index][i];
                const float a[3] = {-(root[0] + turn * c[0][0]), root[1] + turn * c[0][1], root[2] + c[0][2]}, b[3] = {-(root[0] + turn * c[1][0]), root[1] + turn * c[1][1], root[2] + c[1][2]};
                Box(a, b, parts[i]);
            }
            const handinmesh::Piece pieces[2] = {handinmesh::PieceOf(parts[0]), handinmesh::PieceOf(parts[1])};
            const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            for (int g = 0; g < 2; ++g) {
                if (!have[g])
                    continue;
                ++measured;
                const handinmesh::Posed hand = handinmesh::Pose(gloves[g][1], index ? magposes::kBarIndexFingers : magposes::kBarLittleFingers, hold.m, true);
                const handinmesh::Depth on = handinmesh::Between(hand, pieces[0], still), in = handinmesh::Between(hand, pieces[1], still, 0.002f, 0.0f);
                deepest = std::max({deepest, on.Most(), in.Most()});
                loosest = std::max(loosest, *std::min_element(on.off, on.off + 5));
            }
        }
    char what[400];
    std::snprintf(what, sizeof(what), "L3 the plain hook, the index or the little finger by the gun, over the top and from below, on the bar it was made on (%d right hands): a turn, %.2f mm in "
                                      "the bar or its wall at the most (1.5 wanted), a finger %.1f mm off it at the most (1)",
                  measured, deepest * 1000.0f, loosest * 1000.0f);
    Check(turns && deepest <= kDeepest && loosest <= kTouching, what);
}

// ---------------------------------------------------------------- S1: skin.cpp's rows
void S1() {
    std::ifstream in("src\\skin.cpp", std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    const std::string text = s.str();
    if (text.empty()) {
        Skip("S1: no src\\skin.cpp (run from the worktree's root)");
        return;
    }
    std::string off;
    int rows = 0;
    for (const Row& row : kRows) {
        if (!row.inSkin || row.bare[0])
            continue;
        ++rows;
        const size_t at = text.find(std::string("constexpr handmag::Gun ") + row.inSkin + " = handmag::WithRight(");
        const std::string line = at == std::string::npos ? std::string() : text.substr(at, text.find('\n', at) - at);
        // (The numbers as the row writes them, read back.)
        bool same = false;
        for (size_t brace = line.find('{'); brace != std::string::npos && !same; brace = line.find('{', brace + 1)) {
            float v[4] = {};
            if (std::sscanf(line.c_str() + brace, "{%ff, %ff, %ff}, %ff", &v[0], &v[1], &v[2], &v[3]) == 4)
                same = std::fabs(v[0] - row.gun.lever[0]) < 1e-6f && std::fabs(v[1] - row.gun.lever[1]) < 1e-6f && std::fabs(v[2] - row.gun.lever[2]) < 1e-6f &&
                       std::fabs(v[3] - row.gun.leverTravel) < 1e-6f;
        }
        const std::string name = std::string(row.inSkin).substr(0, std::strlen(row.inSkin) - 3);  // (k<Gun>Mag: sidelever.h's k<Gun>)
        const bool wrapped = line.find("sidelever::" + (name == "kG3" ? std::string("kG3a3") : name) + ");") != std::string::npos;
        if (!same || !wrapped)
            off += (off.empty() ? "" : "; ") + std::string(row.inSkin) + (line.empty() ? " not wrapped in WithRight" : !same ? "'s lever isn't the one here" : "'s hands aren't its own");
    }
    Check(off.empty(), "S1 skin.cpp's " + std::to_string(rows) + " positional rows with a side lever: each the lever measured here, its right hands sidelever.h's" +
                           (off.empty() ? "" : "; not: " + off));
}

}  // namespace

int main(int argc, char** argv) {
    bool leftToo = false;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "left") == 0)
            leftToo = true;
        else
            g_folders.push_back(argv[i]);
    if (g_folders.empty())
        g_folders.push_back("build");
    LoadGloves();
    L1();
    L2(leftToo);
    L3();
    S1();
    std::printf("sidelevertest: %d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
