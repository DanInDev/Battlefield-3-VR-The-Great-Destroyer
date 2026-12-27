// Every first-person arm mesh the campaign gives the player, by its draws: which level has it and which of the mod's ways puts it on the player's own hands
// (docs\research\arms-by-level.md has the whole list with its numbers and where each comes from). And weapon.txt "armsall": Blackburn's bare arms (Semper Fidelis,
// The Great Destroyer) whole up to the shoulder wherever the hand is, instead of the forearm alone beyond the arm's reach. Header only and pure (no game calls, no
// logs), so tools\armlevelstest.cpp runs it without the game.
//
// The meshes are five, all of one skeleton and one bind pose (every bone's number is the same bone in each; only the order of a draw's palette differs):
//   the Marines'       bareglove03: gloves, bare forearms with a watch, short sleeves. Ten levels: by skin.cpp's own rows (kArmDraws).
//   Blackburn's bare   black_bare, and the same with the handcuff's draws first (black_bare_cuff): two levels: barestate.h, barehold.h.
//   Dima's             rus: gloves and sleeves. Comrades, and Kaffarov's first half: dimaarms.h, through the Marines' rows.
//   the pilot's        femalepilot: gloves and sleeves. Going Hunting: nothing here (in the seat they're pilotarms.h's, another file's; on foot it is a scripted walk).
//   the handcuff       handcuff_object: the chain and its open cuff, no arm: hidden with the bare body.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "armik.h"
#include "barehold.h"

namespace armlevels {

// ---- The meshes ----
enum Way : uint8_t { kNoWay, kRows, kDima, kBare, kPilot, kChain };
enum Use : uint8_t {
    kHands,     // the hands (gloves or bare), with the forearms or without
    kForearms,  // the forearms alone
    kSleeves,   // the sleeves and what of the chest is drawn with them
    kBody,      // the body: never on the arms
    kDepth,     // a depth-only copy
    kCuff,      // the handcuff round the wrist, or its chain
};
struct Section {
    uint32_t count, start;
    Use use;
};
struct Mesh {
    const char* name;   // the game's (characters/arms/...)
    const char* whose;  // for the log and the pictures
    Way way;
    const Section* sections;
    int count;
};
inline constexpr Section kMarineSections[] = {{8529, 0, kSleeves}, {4506, 8529, kBody}, {2016, 13035, kForearms}, {13755, 15051, kHands}, {21189, 28806, kDepth}, {7617, 49995, kDepth}};
inline constexpr Section kBareSections[] = {{7545, 0, kBody}, {5604, 7545, kSleeves}, {222, 13149, kSleeves}, {18108, 13371, kHands}, {23664, 31479, kDepth}, {7815, 55143, kDepth}};
inline constexpr Section kBareCuffSections[] = {{5604, 0, kSleeves}, {7545, 5604, kBody},   {222, 13149, kSleeves},  {2682, 13371, kCuff},
                                                {18108, 16053, kHands}, {26346, 34161, kDepth}, {7815, 60507, kDepth}};
inline constexpr Section kDimaSections[] = {{6759, 0, kBody}, {9684, 6759, kHands}, {4890, 16443, kHands}, {6039, 21333, kBody}, {3882, 27372, kSleeves}, {22194, 31254, kDepth}, {9060, 53448, kDepth}};
inline constexpr Section kPilotSections[] = {{15939, 0, kBody}, {18390, 15939, kHands}, {9822, 34329, kBody}, {37773, 44151, kDepth}, {6378, 81924, kDepth}};
template <int N>
constexpr int Count(const Section (&)[N]) {
    return N;
}
inline constexpr Mesh kMeshes[] = {
    {"arms1p_bareglove03_mesh", "the Marines' (gloves, bare forearms, short sleeves)", kRows, kMarineSections, Count(kMarineSections)},
    {"arms1p_black_bare_mesh", "Blackburn's bare arms (rolled sleeves)", kBare, kBareSections, Count(kBareSections)},
    {"arms1p_black_bare_cuff_mesh", "Blackburn's bare arms, handcuffed", kBare, kBareCuffSections, Count(kBareCuffSections)},
    {"arms1p_rus_mesh", "Dima's (gloves, long sleeves)", kDima, kDimaSections, Count(kDimaSections)},
    {"arms1p_femalepilot_mesh", "the pilot's (gloves, flight suit's sleeves)", kPilot, kPilotSections, Count(kPilotSections)},
};
constexpr int kMeshCount = static_cast<int>(sizeof(kMeshes) / sizeof(kMeshes[0]));
enum MeshNumber { kMarines, kBareArms, kBareCuffed, kDimas, kPilots };

// Which mesh a draw is of (its base vertex 0), -1: none of them. The strip (222 from 13149) is in both of Blackburn's: the first is said.
constexpr int MeshOf(uint32_t count, uint32_t start, int32_t base) {
    if (base != 0)
        return -1;
    for (int m = 0; m < kMeshCount; ++m)
        for (int s = 0; s < kMeshes[m].count; ++s)
            if (kMeshes[m].sections[s].count == count && kMeshes[m].sections[s].start == start)
                return m;
    return -1;
}

// ---- The levels ----
// Each campaign level's own arms, in the order the player has them (its bundle's meshes; the level's own name for its texture's variation, "" the mesh's own).
struct Level {
    const char* file;
    const char* mission;
    int8_t mesh[2];  // -1: no second
    const char* skin;
};
inline constexpr Level kLevels[] = {
    {"SP_New_York", "Semper Fidelis", {kBareCuffed, kBareArms}, ""},
    {"SP_Earthquake", "Operation Swordbreaker", {kMarines, -1}, ""},
    {"SP_Earthquake2", "Uprising", {kMarines, -1}, "earthquake"},
    {"SP_Jet", "Going Hunting", {kPilots, -1}, ""},
    {"SP_Bank", "Operation Guillotine", {kMarines, -1}, ""},
    {"SP_Paris", "Comrades", {kDimas, -1}, ""},
    {"SP_Tank", "Thunder Run", {kMarines, -1}, "miller"},
    {"SP_Tank_b", "Fear No Evil", {kMarines, -1}, "miller"},
    {"SP_Sniper", "Night Shift", {kMarines, -1}, ""},
    {"SP_Valley", "Rock and a Hard Place", {kMarines, -1}, ""},
    {"SP_Villa", "Kaffarov", {kDimas, kMarines}, "dima"},
    {"SP_Finale", "The Great Destroyer", {kBareCuffed, kBareArms}, ""},
};
constexpr int kLevelCount = static_cast<int>(sizeof(kLevels) / sizeof(kLevels[0]));

// ---- The skeleton ----
// What each of the first-person skeleton's bones is on an arm (the same in every mesh): the palette entry by its skeleton bone goes with that part of the solved
// arm. side: 0 left, 1 right.
enum Part : uint8_t { kElbowEnd, kTwistA, kTwistB, kUpperArm, kCollar, kHand, kTrunk };
constexpr Part PartOf(int bone, int& side) {
    side = bone >= 117 ? 1 : 0;
    switch (bone) {
    case 47: case 77: case 120: case 150: return kElbowEnd;
    case 48: case 121: return kTwistA;
    case 49: case 122: return kTwistB;
    case 45: case 46: case 118: case 119: return kUpperArm;
    case 44: case 80: case 81: case 117: return kCollar;
    default: break;
    }
    return (bone >= 50 && bone <= 74) || bone >= 123 ? kHand : kTrunk;
}

// ---- weapon.txt "armsall" ----
// Blackburn's sleeve kept on the arm beyond the arm's reach. barehold.h's SleeveStays takes a sleeve off once the hand has brought its shoulder more than 12 cm
// along: the shoulder's cloth is tied to the chest, whose bones all fold onto one point between the shoulders, and further out it was drawn out between the two, a
// pointed tail. What was left was the forearm alone, its elbow end capped: an arm cut off at the elbow, and it came and went as the hand did (the owner's ask of
// the bare-arm levels: his full arms). Instead, past those 12 cm (Step, over a fifth of a second), that arm's sleeve lets go of the chest:
// the chest's bones and the collar's, for that sleeve alone, draw in to one point behind the arm's own armpit
// (EndOf), so the cloth that ran on over the chest closes there as an end, and the sleeve goes with the arm like the arm itself. (The chest's alone, the collar whole:
// its cloth stood off the end in flaps.) The two sleeves are one draw and share the chest's bones: while an arm is past its reach the draw is made once a side, the
// other side's bones folded away with the chest.
// With the word off nothing of this runs (the sleeve comes off at 12 cm as before). Until an arm goes past the 12 cm, and again once it is back within 10 and its sleeve on the
// chest, both are the same to the bit.
constexpr bool kOnByDefault = false;
constexpr float kEndFrom = barehold::kSleeveShoulderMost, kEndTo = kEndFrom + 0.045f;  // (short: on the way the cloth's end hangs ragged)
inline float Share(float broughtAlong) {
    const float t = std::clamp((broughtAlong - kEndFrom) / (kEndTo - kEndFrom), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
// Where a point goes from a to b by share.
inline void Between(const float* a, const float* b, float share, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = a[i] + (b[i] - a[i]) * share;
}
// The arm's shoulder joint on its own upper arm's frame (barehold's kFrameUpper), and where its sleeve closes: the armpit's back, on the same frame. The torso has no
// back: its cloth ends in an open edge down behind each armpit (four points that lean about half on the arm, x 0.15 to 0.18, y 1.29 to 1.42, z -0.08 to -0.16 in the bind
// pose), so closed at the joint itself the end stood open there. Closed on the middle of that edge, the edge shuts on itself, under the arm, and the shoulder over it
// stays round.
constexpr float kEnd[3] = {0.176f, 1.354f, -0.112f};
constexpr float kEndKeep = 0.004f;  // what's left of the collar's size there (a millimetre or two; not nothing: a zero matrix has no normals)
inline void EndOf(const float* upper, int side, float* joint, float* end) {
    const float sx = side ? -1.0f : 1.0f;
    const float s[3] = {armik::kShoulder[0] * sx, armik::kShoulder[1], armik::kShoulder[2]}, e[3] = {kEnd[0] * sx, kEnd[1], kEnd[2]};
    barehold::detail::Point(upper, s, joint);
    barehold::detail::Point(upper, e, end);
}
// The sleeves' draw in one or two goes: n of them, each with the sides it draws, the point its chest folds onto and its arms' frames (Place). No arm past its
// reach: one, both sides on the chest's point and their frames as given, as before.
struct Goes {
    int n = 0;
    bool on[2][2] = {};
    float chest[2][3] = {};
    float frames[2][barehold::kArmFrames][12] = {};  // by side
};
inline Goes GoesOf(const bool on[2], const float share[2], const float (*const frames[2])[12], const float* chest) {
    Goes g;
    for (int side = 0; side < 2; ++side)
        std::memcpy(g.frames[side], frames[side], sizeof(g.frames[side]));
    if (!(on[0] && share[0] > 0.0f) && !(on[1] && share[1] > 0.0f)) {
        g.n = 1, g.on[0][0] = on[0], g.on[0][1] = on[1];
        std::memcpy(g.chest[0], chest, sizeof(g.chest[0]));
        return g;
    }
    for (int side = 0; side < 2; ++side) {
        if (!on[side])
            continue;
        float joint[3], end[3];
        EndOf(frames[side][barehold::kFrameUpper], side, joint, end);
        g.on[g.n][side] = true;
        Between(chest, end, share[side], g.chest[g.n]);
        // The collar's cloth drawn in to the same end (down to kEndKeep of its size), as the chest's point goes there. (Ahead of it, a tail was left on the way.)
        const float keep = 1.0f - share[side] * (1.0f - kEndKeep);
        float* m = g.frames[side][barehold::kFrameCollar];
        for (int i = 0; i < 3; ++i) {
            const float at = joint[i] + (end[i] - joint[i]) * share[side];
            m[i * 4 + 3] = at + (m[i * 4 + 3] - joint[i]) * keep;
            for (int j = 0; j < 3; ++j)
                m[i * 4 + j] *= keep;
        }
        ++g.n;
    }
    return g;
}
// One go's palette (barehold::PlaceSleeves: the torso's or the strip's roles, map and count), in place.
inline void Place(const Goes& g, int go, const char* roles, const int8_t* map, int count, float* bones) {
    const float (*const frames[2])[12] = {g.frames[0], g.frames[1]};
    barehold::PlaceSleeves(roles, map, count, g.on[go], frames, g.chest[go], bones);
}

// How near an eye is to an arm's own line, from its shoulder joint to its elbow (metres). upper: the solved upper arm's frame; eye in the same space.
inline float FromArm(const float* upper, int side, const float* eye) {
    const float sx = side ? -1.0f : 1.0f;
    const float s[3] = {armik::kShoulder[0] * sx, armik::kShoulder[1], armik::kShoulder[2]}, e[3] = {armik::kElbow[0] * sx, armik::kElbow[1], armik::kElbow[2]};
    float joint[3], elbow[3];
    barehold::detail::Point(upper, s, joint);
    barehold::detail::Point(upper, e, elbow);
    float along = 0, length = 0, off = 0;
    for (int i = 0; i < 3; ++i)
        along += (elbow[i] - joint[i]) * (eye[i] - joint[i]), length += (elbow[i] - joint[i]) * (elbow[i] - joint[i]);
    const float t = length > 0.0f ? std::clamp(along / length, 0.0f, 1.0f) : 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float d = eye[i] - (joint[i] + (elbow[i] - joint[i]) * t);
        off += d * d;
    }
    return std::sqrt(off);
}
// One arm's sleeve from frame to frame with the word on.
//   beyond  its shoulder brought along past what the cloth takes, with barehold's own memory (on past 12 cm, off within 10).
//   atEye   past it, an eye close to the upper arm: a hand reached up or across the face brings the upper arm onto the line of sight, and the sleeve filled an eye
//           (tools\armlevelstest.cpp a10). The sleeve is left out then, the forearm alone, as with the word off. Never within the reach.
//   let     how far it has let go of the chest. It goes over kLetGo seconds, not with the distance: tied to the distance alone, a hand held out at 14 cm brought along had
//           the shoulder's cloth flap nine times as far as the hand swayed. (Only a hand flung out faster than that is followed by the distance: AtLeast.)
constexpr float kLetGo = 0.2f;
constexpr float kEyeNear = 0.14f, kEyeClear = 0.17f;  // metres from the arm's line: left out nearer than the first, back beyond the second
struct Sleeve {
    bool seen = false, beyond = false, atEye = false;
    float let = 0.0f;    // 0 to 1, by time
    float share = 0.0f;  // what's drawn (Goes' share)
};
// The least it has let go at a distance, whatever the time: the cloth never drawn out between the two.
inline float AtLeast(float broughtAlong) { return Share(broughtAlong - 0.02f); }
// The frame's: whether the sleeve is on the arm (s.share how far let go). fresh: the arm wasn't there the frame before (nothing to go on from: at once where it goes).
inline bool Step(Sleeve& s, float broughtAlong, const float* upper, int side, const float eyes[2][3], float seconds, bool fresh) {
    if (fresh || !s.seen)
        s = Sleeve{};
    s.beyond = !barehold::SleeveStays(broughtAlong, !s.beyond);
    const float eye = std::min(FromArm(upper, side, eyes[0]), FromArm(upper, side, eyes[1]));
    s.atEye = s.beyond && !(eye >= (s.atEye ? kEyeClear : kEyeNear));  // (a number not finite: left out)
    const float to = s.beyond ? 1.0f : 0.0f, step = std::max(seconds, 0.0f) / kLetGo;
    s.let = s.atEye ? 1.0f : !s.seen ? to : s.let < to ? std::min(s.let + step, to) : std::max(s.let - step, to);  // (left out, it goes on closed: nothing of it seen)
    s.seen = true;
    s.share = std::max(s.let * s.let * (3.0f - 2.0f * s.let), AtLeast(broughtAlong));
    return !s.atEye;
}

}  // namespace armlevels
