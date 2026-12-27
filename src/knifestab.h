#pragma once
// When the knife's point is IN a man (the owner, 2026-12-22: "it's like a collision sort of situation where they can get stabbed by the knife ... if the
// player can sort of penetrate the knife into the enemy, it's an instant kill"). stabkill.h says who dies of it and how; stabkillrun.cpp runs both;
// weapon.txt "knifestab". The edge passing over or through him is the swing's (knifestrike.h, knifereact.cpp): it stays that.
//
// His body: his own joints as the game DRAWS him (knifebones.h Drawn: its capsules, each on its bone, by its bone's name) with a man's flesh put on them
// here: the game's own capsules are 5 to 10 cm wider than he looks, and the point must be IN him. So a man leaning at a corner, sitting, crouched behind a
// car or hurt on the ground is stabbed where he's seen. None of those: the server's own joints (brought up only as a shot comes near him: often no body's
// numbers at all, or standing bones on a man since crouched), else the same flesh posed by his stance and his facing.
//
// The rule, no speed in it (Contact): the tip was outside him and goes in through his skin; from there, in the frame of the part it went into (so a man
// running onto a held blade, or turning, counts as well), it has gone kNeed along the blade, no more than kAslant of that sideways (nor kAslantMost, nor
// farther than the blade is long: the blade lies in the hole it made), with that much of the blade inside. A slash goes in sideways: never. Between two frames the blade is tried every kStep, so a hard thrust is no different at 72 Hz.
//
// Never by accident: a blade first found inside him (drawn there, tracking come back, a jump, a gap, a load) does nothing till it has been out; an entry
// the hand itself didn't make (the player walking, the man walking or running onto it) counts only with the blade held out in front of the player, at the
// man: a knife hanging at the hip kills nobody; after a stab nothing till the point is out of every body; past the knife's reach, or with a wall between it
// and the game's own eye (a cast asked as the point nears him), never.
// Pure, header only: tools/stabkilltest.cpp runs it.

#include <cmath>
#include <cstdint>
#include <cstring>

#include "knifebones.h"
#include "knifehit.h"
#include "knifestrike.h"

namespace knifestab {

using knifehit::Dot;
using knifehit::Finite3;
using knifehit::Length;

// ---------------------------------------------------------------------- his body ----------------------------------------------------------------------
enum PartId : int { kTorso, kNeck, kHead, kThighR, kThighL, kShinR, kShinL, kArmR, kArmL, kParts };
inline const char* PartWord(int p) {
    static const char* const kWord[kParts] = {"torso", "neck", "head", "right thigh", "left thigh", "right shin", "left shin", "right arm", "left arm"};
    return p >= 0 && p < kParts ? kWord[p] : "?";
}
// The flesh, m: half widths at a part's two ends (estimates of a man in his kit, not measured on the soldiers' meshes).
constexpr float kTorsoLow = 0.17f, kTorsoHigh = 0.20f, kTorsoFlat = 0.68f;  // (its half depth that share of its half width)
constexpr float kNeckWide = 0.06f, kHeadWide = 0.11f, kThighHigh = 0.09f, kThighLow = 0.07f, kShinHigh = 0.065f, kShinLow = 0.05f, kArmWide = 0.055f;
constexpr float kTorsoUnderHead = 0.20f;  // m under the head's middle: the torso's upper end
constexpr float kHeadUp = 0.03f;

struct Part {
    bool on = false;
    float a[3] = {}, b[3] = {};
    float ra = 0.0f, rb = 0.0f, flat = 1.0f;
    float u[3] = {}, w[3] = {}, f[3] = {};  // along it, across it (its width), through it (its depth): one long, square to each other
    float length = 0.0f;
};
struct Flesh {
    Part part[kParts];
    bool bones = false;    // from his own joints, drawn or the server's (else posed)
    float headUp = 0.0f;   // m: the head's middle over his feet, by his bones
    float shinUp = 0.0f;   // ... and the lower knee
};
inline void Cross(const float* a, const float* b, float* o) {
    o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0];
}
inline bool Unit(float* v) {
    const float n = Length(v);
    if (!std::isfinite(n) || n < 1e-5f)
        return false;
    for (int i = 0; i < 3; ++i)
        v[i] /= n;
    return true;
}
// wide: about the way of its width.
inline void Make(Part& p, const float* a, const float* b, float ra, float rb, const float* wide, float flat = 1.0f) {
    for (int i = 0; i < 3; ++i)
        p.a[i] = a[i], p.b[i] = b[i], p.u[i] = b[i] - a[i];
    p.ra = ra, p.rb = rb, p.flat = flat;
    p.length = Length(p.u);
    if (!Unit(p.u))
        p.u[0] = p.u[2] = 0.0f, p.u[1] = 1.0f, p.length = 0.0f;
    Cross(p.u, wide, p.f);
    if (!Unit(p.f)) {
        const float up[3] = {0, 1, 0}, side[3] = {1, 0, 0};
        Cross(p.u, std::fabs(p.u[1]) < 0.9f ? up : side, p.f);
        Unit(p.f);
    }
    Cross(p.f, p.u, p.w);
    p.on = Finite3(p.a) && Finite3(p.b);
}
// How far outside a part's skin a point is, m (under 0: inside; how far in isn't exact through its thin side).
inline float Outside(const Part& p, const float* q, float* depth = nullptr) {
    float d[3] = {q[0] - p.a[0], q[1] - p.a[1], q[2] - p.a[2]};
    float along = Dot(d, p.u);
    along = along < 0.0f ? 0.0f : along > p.length ? p.length : along;
    const float t = p.length > 0.0f ? along / p.length : 0.0f, r = p.ra + (p.rb - p.ra) * t;
    for (int i = 0; i < 3; ++i)
        d[i] -= p.u[i] * along;
    if (p.flat != 1.0f) {
        const float k = Dot(d, p.f) * (1.0f / p.flat - 1.0f);
        for (int i = 0; i < 3; ++i)
            d[i] += p.f[i] * k;
    }
    if (depth)
        *depth = r * p.flat;
    return Length(d) - r;
}
inline float Outside(const Flesh& h, const float* q, int* part = nullptr) {
    float best = 1e9f;
    for (int i = 0; i < kParts; ++i) {
        if (!h.part[i].on)
            continue;
        const float d = Outside(h.part[i], q);
        if (d >= best)
            continue;
        best = d;
        if (part)
            *part = i;
    }
    return best;
}
inline void Into(const Part& p, const float* q, float* local) {
    const float d[3] = {q[0] - p.a[0], q[1] - p.a[1], q[2] - p.a[2]};
    local[0] = Dot(d, p.w), local[1] = Dot(d, p.u), local[2] = Dot(d, p.f);
}
inline void From(const Part& p, const float* local, float* q) {
    for (int i = 0; i < 3; ++i)
        q[i] = p.a[i] + p.w[i] * local[0] + p.u[i] * local[1] + p.f[i] * local[2];
}

// His joints: the hips, the knees, the ankles, the head's middle, the shoulders and the elbows (0 the right, 1 the left).
struct Joints {
    float hip[2][3] = {}, knee[2][3] = {}, ankle[2][3] = {}, head[3] = {}, shoulder[2][3] = {}, elbow[2][3] = {};
    bool arms = false;
};
inline void Clothe(const Joints& j, Flesh& h) {
    float wide[3], hips[3], up[3], top[3], crown[3], shoulders[3];
    for (int i = 0; i < 3; ++i) {
        wide[i] = j.hip[0][i] - j.hip[1][i], hips[i] = 0.5f * (j.hip[0][i] + j.hip[1][i]);
        up[i] = j.head[i] - hips[i], shoulders[i] = j.shoulder[0][i] - j.shoulder[1][i];
    }
    // (His width between the hips' line and the shoulders': a man aiming has them 40 degrees apart.)
    if (Unit(wide) && j.arms && Unit(shoulders) && Dot(wide, shoulders) > 0.0f)
        for (int i = 0; i < 3; ++i)
            wide[i] += shoulders[i];
    const float tall = Length(up), torso = tall > kTorsoUnderHead + 0.10f ? 1.0f - kTorsoUnderHead / tall : 0.5f;
    for (int i = 0; i < 3; ++i) {
        top[i] = hips[i] + up[i] * torso;
        crown[i] = j.head[i] + (tall > 1e-3f ? up[i] / tall * kHeadUp : 0.0f);
    }
    Make(h.part[kTorso], hips, top, kTorsoLow, kTorsoHigh, wide, kTorsoFlat);
    Make(h.part[kNeck], top, j.head, kNeckWide, kNeckWide, wide);
    Make(h.part[kHead], j.head, crown, kHeadWide, kHeadWide, wide);
    for (int s = 0; s < 2; ++s) {
        Make(h.part[kThighR + s], j.hip[s], j.knee[s], kThighHigh, kThighLow, wide);
        Make(h.part[kShinR + s], j.knee[s], j.ankle[s], kShinHigh, kShinLow, wide);
        if (j.arms)
            Make(h.part[kArmR + s], j.shoulder[s], j.elbow[s], kArmWide, kArmWide, wide);
        else
            h.part[kArmR + s].on = false;
    }
}

// By his stance and facing alone (knifehit.h's Man; feetShare as its BodyOf's).
inline void Posed(const knifehit::Man& m, float feetShare, Joints& j) {
    const int p = m.pose >= 0 && m.pose <= 2 ? m.pose : 0;
    const float feet = m.at[1] - feetShare * knifehit::kMiddle[p];
    const float f[2] = {m.faced ? m.forward[0] : 0.0f, m.faced ? m.forward[2] : 1.0f};
    // (right, up over the feet, forward; the left's the same mirrored. Prone: along him, his place his middle.)
    struct Row {
        float hip[3], knee[3], ankle[3], head[3], shoulder[3], elbow[3];
    };
    static constexpr Row kRow[3] = {
        {{0.10f, 0.95f, 0.0f}, {0.12f, 0.50f, 0.02f}, {0.12f, 0.08f, -0.02f}, {0.0f, 1.62f, 0.04f}, {0.19f, 1.42f, 0.0f}, {0.25f, 1.17f, 0.08f}},
        {{0.10f, 0.50f, -0.05f}, {0.15f, 0.42f, 0.36f}, {0.13f, 0.08f, 0.05f}, {0.0f, 1.08f, 0.10f}, {0.19f, 0.88f, 0.05f}, {0.24f, 0.66f, 0.18f}},
        {{0.10f, 0.15f, -0.10f}, {0.14f, 0.09f, -0.52f}, {0.15f, 0.08f, -0.92f}, {0.0f, 0.32f, 0.68f}, {0.20f, 0.20f, 0.46f}, {0.28f, 0.08f, 0.62f}},
    };
    const auto at = [&](const float* r, float side, float* o) {
        o[0] = m.at[0] - side * r[0] * f[1] + r[2] * f[0];
        o[1] = feet + r[1];
        o[2] = m.at[2] + side * r[0] * f[0] + r[2] * f[1];
    };
    const Row& r = kRow[p];
    for (int s = 0; s < 2; ++s) {
        const float side = s == 0 ? 1.0f : -1.0f;
        at(r.hip, side, j.hip[s]), at(r.knee, side, j.knee[s]), at(r.ankle, side, j.ankle[s]);
        at(r.shoulder, side, j.shoulder[s]), at(r.elbow, side, j.elbow[s]);
    }
    at(r.head, 0.0f, j.head);
    j.arms = true;
}

// By his bones: which of his capsules is which joint's, by their bones' names (BoneCollisionData's BoneName, +0x20: the eight of
// Characters/Soldiers/AISoldierBoneCollision, as the game's own data has them). Kept while the data is the same.
constexpr uint32_t kNameAt = 0x20;
enum BoneId : int { kBoneHead, kBoneSpine, kBoneThighR, kBoneThighL, kBoneShinR, kBoneShinL, kBoneArmR, kBoneArmL, kBones };
inline constexpr const char* kBoneName[kBones] = {"Head", "Spine", "RightUpLeg", "LeftUpLeg", "RightLeg", "LeftLeg", "RightArm", "LeftArm"};
struct BoneMap {
    uint32_t parts = 0;       // the data these are of (0: none yet)
    int count = 0;
    int at[kBones] = {-1, -1, -1, -1, -1, -1, -1, -1};
    bool whole = false;       // the head, the thighs and the shins found (the least a man is made of here)
    char names[160] = "";     // as the game has them (the log's)
};
template <class Reader>
void ReadMap(const Reader& read, uint32_t parts, uint32_t count, BoneMap& m) {
    m = BoneMap{};
    m.parts = parts, m.count = static_cast<int>(count);
    size_t said = 0;
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t hiLod = 0;
        if (!read(parts + i * knifebones::kPartStep + knifebones::kHiLodAt, &hiLod, 1) || !hiLod)
            continue;  // (the few big ones for men far off, some of the same names)
        char name[24] = {};
        const uint32_t at = poseread::Word(read, parts + i * knifebones::kPartStep + kNameAt);
        for (uint32_t k = 0; at && k < 23; ++k)
            if (!read(at + k, name + k, 1) || !name[k]) {
                name[k] = 0;
                break;
            }
        for (int b = 0; b < kBones; ++b)
            if (m.at[b] < 0 && std::strcmp(name, kBoneName[b]) == 0)
                m.at[b] = static_cast<int>(i);
        const size_t n = std::strlen(name);
        if (n && said + n + 2 < sizeof(m.names)) {
            if (said)
                m.names[said++] = ' ';
            for (size_t k = 0; k < n; ++k)
                m.names[said++] = name[k] >= ' ' && name[k] < 127 && name[k] != '%' ? name[k] : '?';
        }
    }
    m.whole = m.at[kBoneHead] >= 0 && m.at[kBoneThighR] >= 0 && m.at[kBoneThighL] >= 0 && m.at[kBoneShinR] >= 0 && m.at[kBoneShinL] >= 0;
}
// The head's middle over the feet a stance has, m: bones past it are another stance's, old.
constexpr float kHeadLeast[3] = {1.22f, 0.78f, 0.0f}, kHeadMost[3] = {1.90f, 1.30f, 0.62f};
constexpr float kBonesOff[3] = {0.45f, 0.50f, 1.0f};  // m, level: his hips from his own place
// ... and what the joints of a man as he's drawn keep to, whatever he does, m: the hips from his place (level, and over it), each thigh and shin, the head
// from the hips.
constexpr float kDrawnOff = 1.2f, kDrawnUp = 1.7f, kDrawnLimb[2] = {0.20f, 0.75f}, kDrawnTall[2] = {0.25f, 1.10f};
enum class Bones : uint8_t { kRead, kNone, kNames, kNoNumber, kStance, kPlace, kDrawn };
inline const char* BonesWord(Bones b) {
    switch (b) {
    case Bones::kDrawn: return "his bones as he's drawn";
    case Bones::kRead: return "his bones";
    case Bones::kNone: return "posed: his bones not kept now";
    case Bones::kNames: return "posed: his bones' names aren't as read";
    case Bones::kNoNumber: return "posed: his bones aren't a body's numbers";
    case Bones::kStance: return "posed: his bones are another stance's";
    default: return "posed: his bones are where he isn't";
    }
}
// (drawn: m the man as he's drawn, vtable his client's component's: kDrawn for kRead, and any posture a body can have.)
template <class Reader>
Bones ReadJoints(const Reader& read, const knifehit::Man& m, uint32_t vtable, BoneMap& map, Joints& j, float* headUp, float* shinUp, bool drawn = false) {
    using poseread::Word;
    const uint32_t c = vtable ? knifebones::Component(read, m.entity, vtable) : 0;
    const uint32_t data = c ? Word(read, c + knifebones::kDataAt) : 0, skeleton = data ? Word(read, data + knifebones::kSkeletonAt) : 0;
    const uint32_t parts = skeleton ? Word(read, skeleton + knifebones::kPartsAt) : 0, capsules = c ? Word(read, c + knifebones::kCapsulesAt) : 0;
    const uint32_t n = parts ? Word(read, parts - 4) : 0;
    if (!capsules || !n || n > 32)
        return Bones::kNone;
    if (map.parts != parts || map.count != static_cast<int>(n))
        ReadMap(read, parts, n, map);
    if (!map.whole)
        return Bones::kNames;
    float at[kBones][3] = {}, end[kBones][3] = {};
    bool have[kBones] = {};
    for (int b = 0; b < kBones; ++b) {
        if (map.at[b] < 0)
            continue;
        const uint32_t i = static_cast<uint32_t>(map.at[b]);
        uint8_t capsule[knifebones::kHoldsAt + 1] = {};
        float length = 0.0f, row[16];
        if (!read(capsules + i * knifebones::kCapsuleStep, capsule, sizeof(capsule)) || !(capsule[knifebones::kHoldsAt] & 1) ||
            !read(parts + i * knifebones::kPartStep + knifebones::kLengthAt, &length, 4))
            continue;
        std::memcpy(row, capsule, sizeof(row));
        length = std::fabs(length);
        const float one = Length(row + 4);
        if (!Finite3(row + 4) || !Finite3(row + 12) || !(one > 0.9f && one < 1.1f) || !(length < 1.2f))
            return Bones::kNoNumber;
        for (int k = 0; k < 3; ++k)
            at[b][k] = row[12 + k], end[b][k] = row[12 + k] + row[4 + k] * length;
        have[b] = true;
    }
    if (!have[kBoneHead] || !have[kBoneThighR] || !have[kBoneThighL] || !have[kBoneShinR] || !have[kBoneShinL])
        return Bones::kNone;
    std::memcpy(j.head, at[kBoneHead], sizeof(j.head));
    for (int s = 0; s < 2; ++s) {
        std::memcpy(j.hip[s], at[kBoneThighR + s], sizeof(j.hip[s]));
        std::memcpy(j.knee[s], at[kBoneShinR + s], sizeof(j.knee[s]));
        std::memcpy(j.ankle[s], end[kBoneShinR + s], sizeof(j.ankle[s]));
        std::memcpy(j.shoulder[s], at[kBoneArmR + s], sizeof(j.shoulder[s]));
        std::memcpy(j.elbow[s], end[kBoneArmR + s], sizeof(j.elbow[s]));
    }
    j.arms = have[kBoneArmR] && have[kBoneArmL];
    const float feet = std::fmin(j.ankle[0][1], j.ankle[1][1]) - 0.08f, up = j.head[1] - feet;
    if (headUp)
        *headUp = up;
    if (shinUp)
        *shinUp = std::fmin(j.knee[0][1], j.knee[1][1]) - feet;
    if (drawn) {
        const auto apart = [](const float* a, const float* b) {
            const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
            return Length(d);
        };
        const auto within = [](float v, const float* range) { return v > range[0] && v < range[1]; };
        const float hips[3] = {0.5f * (j.hip[0][0] + j.hip[1][0]), 0.5f * (j.hip[0][1] + j.hip[1][1]), 0.5f * (j.hip[0][2] + j.hip[1][2])};
        bool body = within(apart(j.head, hips), kDrawnTall);
        for (int s = 0; s < 2; ++s)
            body = body && within(apart(j.hip[s], j.knee[s]), kDrawnLimb) && within(apart(j.knee[s], j.ankle[s]), kDrawnLimb);
        if (!body)
            return Bones::kNoNumber;
        return std::hypot(hips[0] - m.at[0], hips[2] - m.at[2]) < kDrawnOff && std::fabs(hips[1] - m.at[1]) < kDrawnUp ? Bones::kDrawn : Bones::kPlace;
    }
    const int p = m.pose >= 0 && m.pose <= 2 ? m.pose : 0;
    if (!(up >= kHeadLeast[p] && up <= kHeadMost[p]))
        return Bones::kStance;
    const float x = 0.5f * (j.hip[0][0] + j.hip[1][0]) - m.at[0], z = 0.5f * (j.hip[0][2] + j.hip[1][2]) - m.at[2];
    if (std::hypot(x, z) > kBonesOff[p] || std::fabs(feet - m.at[1]) > 1.4f)
        return Bones::kPlace;
    return Bones::kRead;
}
// The flesh of a man: his bones' as he's drawn (drawn, with drawnVtable: knifebones.h Drawn; none: left out), else his server's, else posed. What it went by.
template <class Reader>
Bones FleshOf(const Reader& read, const knifehit::Man& m, uint32_t boneVtable, float feetShare, BoneMap& map, Flesh& h, const knifehit::Man* drawn = nullptr,
              uint32_t drawnVtable = 0) {
    Joints j;
    h = Flesh{};
    Bones b = drawn && drawnVtable ? ReadJoints(read, *drawn, drawnVtable, map, j, &h.headUp, &h.shinUp, true) : Bones::kNone;
    if (b != Bones::kDrawn) {
        h = Flesh{};
        b = ReadJoints(read, m, boneVtable, map, j = Joints{}, &h.headUp, &h.shinUp);
    }
    h.bones = b == Bones::kRead || b == Bones::kDrawn;
    if (!h.bones) {
        j = Joints{};
        Posed(m, feetShare, j);
    }
    Clothe(j, h);
    return b;
}

// ---------------------------------------------------------------------- the rule ----------------------------------------------------------------------
constexpr float kNeed = 0.05f;           // m in along the blade
constexpr float kNeedThin = 0.6f;        // ... or this share of a thin part's thickness
constexpr float kAslant = 0.7f;          // sideways, of the way along
constexpr float kAslantMost = 0.05f;     // m, sideways at most: the blade in the hole it made (a long slash's arc ends up along the blade, far from it)
constexpr float kOutBy = 0.02f;          // m out of him: out
constexpr float kStep = 0.01f;           // m between two of a frame's blades
constexpr int kStepsMost = 48;
constexpr float kLookNear = 0.25f;       // m from his skin, closing: a wall asked about
constexpr uint64_t kGapMs = knifestrike::kGapMostMs;
constexpr uint64_t kWallMs = 200;        // a stab waits this long for the wall's answer
constexpr uint64_t kWallGoodMs = 250;    // ... which is good this long, for a point this near the one asked
constexpr float kWallNear = 0.15f;
constexpr float kHandShare = 0.3f;       // the hand's own push under this share of the way in (else his walking or yours): only with the blade held out at him
constexpr float kHeldOut = 0.35f;        // m ahead of the eye
constexpr float kHeldTurn = 0.8192f;     // cos 35 degrees
constexpr uint64_t kFallMs = 500;        // after a stab: he has slid off it by then
constexpr uint64_t kClearMs = 60;        // the point out of every body this long: the next may come
constexpr uint64_t kOutPulseMs = 3000;   // its coming out felt till then
constexpr float kHisStepMost = 0.5f;     // m between two frames: more is a man put elsewhere
constexpr int kMost = 12;

struct Near {
    uint32_t entity = 0;
    float at[3] = {};              // his place now
    const Flesh* flesh = nullptr;  // null: too far off to touch
};
struct In {
    uint64_t nowMs = 0;
    bool barred = false;   // everything let go of (a scene, a seat, a fight, no knife in the hand, off)
    bool seen = false;     // the blade's place known this frame
    int hand = -1;
    float guard[3] = {}, tip[3] = {}, eye[3] = {};
    float speed = 0.0f, angular = 0.0f, tipArm = knifestrike::kTipArm;
    Near man[kMost];
    int men = 0;
    // The wall's cast asked last (State::wall.serial), as it came back: 1, 0 not yet, -1 lost.
    int castBack = 0;
    bool castHit = false;
    float castAlong = 0.0f;
};
enum class No : uint8_t { kNone, kWall, kNoAnswer, kNoCast, kFar };
inline const char* NoWord(No n) {
    switch (n) {
    case No::kWall: return "a wall is between him and you";
    case No::kNoAnswer: return "the game's cast for a wall between didn't come back in time";
    case No::kNoCast: return "the game can't be asked whether a wall is between";
    case No::kFar: return "past the knife's reach (1.7 m from the game's eye)";
    default: return "";
    }
}
struct Track {
    uint32_t entity = 0;
    bool had = false;      // the blade of the frame before known against him
    bool in = false;       // gone in through his skin
    bool spent = false;    // nothing till it has been out
    int part = 0;
    float entry[3] = {};   // in that part's frame
    float hand = 0.0f, all = 0.0f;  // m along the blade since: the hand's own (the eye's moving taken off), and all of it
    float at[3] = {}, guard[3] = {}, tip[3] = {};  // his place, and the blade from it, the frame before
    float away = 1e9f;     // m from his skin the frame before
};
struct Stab {
    uint32_t entity = 0;
    int part = 0;
    float depth = 0.0f, aslant = 0.0f;  // m in along the blade, and sideways
    float point[3] = {};   // where it went in (the world)
    float rel[3] = {};     // ... from his place
    float way[3] = {};     // the blade's, guard to tip
    float speed = 0.0f;
    bool carried = false;  // by walking, his or yours: the hand hardly pushed
    uint64_t at = 0;       // the point in by then
};
struct Wall {
    uint32_t serial = 0, entity = 0;
    uint64_t asked = 0, back = 0;
    float rel[3] = {}, from[3] = {}, to[3] = {};
    bool answered = false, wall = false;
    bool noCast = false;   // the last asked wasn't taken
};
struct State {
    Track track[kMost];
    int hand = -1;
    bool have = false;     // a frame before this one
    uint64_t at = 0;
    float eye[3] = {}, tip[3] = {};
    Wall wall;             // the wall's cast: asked as the point nears a man, or as it's in him
    Stab waiting;          // in, the wall's answer awaited (entity 0: none)
    // After a stab.
    bool after = false, outPulse = false;
    uint64_t stabbedAt = 0, clearSince = 0;
    uint32_t stabbed = 0;
    float backWay[3] = {}, backFrom[3] = {}, backBy = 0.0f;  // the blade's way, the tip from the eye, how far back is out
};
struct Out {
    bool ask = false;      // cast the world from the eye to askTo, then Asked
    float askTo[3] = {};
    bool stab = false;     // the point is in him, nothing between (in)
    No no = No::kNone;     // it is in him, but (in)
    Stab in;
    bool pulseOut = false;
    uint32_t heading = 0;  // the man it goes point first into now, or is in so
};

inline float Apart(const float* a, const float* b) {
    return knifestrike::Distance(a, b);
}
// How much of the blade is inside him, from the tip back, at most most.
inline float InsideBack(const Flesh& h, const float* tip, const float* way, float most) {
    float k = 0.0f;
    while (k < most) {
        const float next = k + 0.005f, q[3] = {tip[0] - way[0] * next, tip[1] - way[1] * next, tip[2] - way[2] * next};
        if (Outside(h, q) >= 0.0f)
            break;
        k = next;
    }
    return k;
}

// One man against this frame's blade. follows: its way since the frame before is the hand's own. True: the point is in him by the rule.
inline bool Contact(Track& t, const In& in, const Near& m, bool follows, const float* eyeMoved, Stab& s, bool& pointFirst) {
    const Flesh& h = *m.flesh;
    pointFirst = false;
    float guard[3], tip[3];
    for (int i = 0; i < 3; ++i)
        guard[i] = in.guard[i] - m.at[i], tip[i] = in.tip[i] - m.at[i];
    const float here = Outside(h, in.tip);
    const auto keep = [&] {
        t.away = here;
        std::memcpy(t.guard, guard, sizeof(guard)), std::memcpy(t.tip, tip, sizeof(tip)), std::memcpy(t.at, m.at, sizeof(t.at));
        t.had = true;
    };
    if (!t.had || !follows || Apart(m.at, t.at) > kHisStepMost) {
        t.in = false;
        t.spent = here < 0.0f;  // (found inside: nothing till it has been out)
        keep();
        return false;
    }
    float way[3] = {tip[0] - guard[0], tip[1] - guard[1], tip[2] - guard[2]}, goes[3] = {tip[0] - t.tip[0], tip[1] - t.tip[1], tip[2] - t.tip[2]};
    const float blade = Length(way), gone = Length(goes);
    if (!Unit(way) || std::fmin(here, t.away) > gone + kLookNear + 0.05f) {
        t.in = t.spent = false;
        keep();
        return false;
    }
    float pushed[3];
    for (int i = 0; i < 3; ++i)
        pushed[i] = in.tip[i] - t.at[i] - t.tip[i] - eyeMoved[i];
    const float hand = Dot(pushed, way), all = Dot(goes, way);
    const bool wasIn = t.in;
    if (wasIn)
        t.hand += hand, t.all += all;
    bool found = false;
    const int steps = gone > kStep * (kStepsMost - 1) ? kStepsMost : 1 + static_cast<int>(gone / kStep);
    float was[3] = {m.at[0] + t.tip[0], m.at[1] + t.tip[1], m.at[2] + t.tip[2]};
    // (Outside him the frame before: by his body then, or as it is now. A leg swung onto the point between the two goes in where the point stood.)
    bool wasOut = !t.spent && !t.in && (t.away >= 0.0f || Outside(h, was) >= 0.0f);
    for (int k = 1; k <= steps && !found; ++k) {
        const float x = static_cast<float>(k) / static_cast<float>(steps);
        float q[3], b[3];
        for (int i = 0; i < 3; ++i) {
            q[i] = m.at[i] + t.tip[i] + (tip[i] - t.tip[i]) * x;
            b[i] = q[i] - (m.at[i] + t.guard[i] + (guard[i] - t.guard[i]) * x);
        }
        int part = 0;
        const float d = Outside(h, q, &part);
        if (d >= 0.0f) {
            if (d > kOutBy)
                t.in = t.spent = false;
            wasOut = !t.spent && !t.in;
            std::memcpy(was, q, sizeof(was));
            continue;
        }
        if (!t.in && wasOut) {
            float lo[3], hi[3];
            std::memcpy(lo, was, sizeof(lo)), std::memcpy(hi, q, sizeof(hi));
            for (int i = 0; i < 12; ++i) {
                const float c[3] = {0.5f * (lo[0] + hi[0]), 0.5f * (lo[1] + hi[1]), 0.5f * (lo[2] + hi[2])};
                std::memcpy(Outside(h, c) < 0.0f ? hi : lo, c, sizeof(c));
            }
            Outside(h, hi, &part);
            t.in = true;
            t.part = part;
            Into(h.part[part], hi, t.entry);
            t.hand = hand, t.all = all;
        }
        wasOut = false;
        std::memcpy(was, q, sizeof(was));
        if (!t.in || !Unit(b))
            continue;
        float entry[3], v[3], half = 0.0f;
        From(h.part[t.part], t.entry, entry);
        for (int i = 0; i < 3; ++i)
            v[i] = q[i] - entry[i];
        const float f = Dot(v, b), aslant = std::sqrt(std::fmax(0.0f, Dot(v, v) - f * f));
        Outside(h.part[t.part], q, &half);
        const float need = std::fmin(kNeed, kNeedThin * 2.0f * half);
        if (f < need || f > blade + kOutBy || aslant > kAslant * f || aslant > kAslantMost || InsideBack(h, q, b, std::fmin(blade, kNeed + 0.005f)) < need - 0.0026f)
            continue;
        s = Stab{};
        s.entity = m.entity, s.part = t.part, s.depth = f, s.aslant = aslant;
        for (int i = 0; i < 3; ++i)
            s.point[i] = entry[i], s.rel[i] = entry[i] - m.at[i], s.way[i] = b[i];
        s.speed = in.speed;
        s.carried = t.hand < kHandShare * std::fmax(t.all, f);  // (f: his leg swung onto a blade held still is no way of his place's)
        s.at = in.nowMs;
        found = true;
    }
    // Point first, at him or in him: a swing that would press the game's attack meanwhile is held (Hold).
    if (!t.spent) {
        const float side = std::sqrt(std::fmax(0.0f, gone * gone - all * all));
        for (float k = 0.0f; all > 0.0f && side <= kAslant * all && k <= 0.30f && !pointFirst; k += 0.03f) {
            const float q[3] = {in.tip[0] + way[0] * k, in.tip[1] + way[1] * k, in.tip[2] + way[2] * k};
            pointFirst = Outside(h, q) < 0.0f;
        }
        if (t.in && !pointFirst && all > -0.002f) {  // (in him, all but still now)
            float entry[3], v[3];
            From(h.part[t.part], t.entry, entry);
            for (int i = 0; i < 3; ++i)
                v[i] = in.tip[i] - entry[i];
            const float f = Dot(v, way);
            pointFirst = f > 0.0f && std::sqrt(std::fmax(0.0f, Dot(v, v) - f * f)) <= std::fmin(kAslant * f, kAslantMost);
        }
    }
    keep();
    return found;
}

// The blade held out in front of the player, at the man: what a point carried in by walking needs.
inline bool HeldOut(const In& in, const Stab& s, const Near& m) {
    float to[3] = {m.at[0] - in.eye[0], 0.0f, m.at[2] - in.eye[2]};
    if (!Unit(to))
        return false;
    const float ahead[3] = {in.tip[0] - in.eye[0], 0.0f, in.tip[2] - in.eye[2]};
    return Dot(ahead, to) >= kHeldOut && Dot(s.way, to) >= kHeldTurn;
}

// The wall's cast asked for (serial 0: not taken).
inline void Asked(State& s, uint32_t serial, uint64_t now) {
    s.wall.serial = serial;
    s.wall.asked = now;
    s.wall.answered = false;
    s.wall.noCast = serial == 0;
}
// It is in him and he isn't one to be killed (stabkill.h's Judge): nothing felt as it comes out either.
inline void Refused(State& s) {
    s.outPulse = false;
}

inline Out Step(State& s, const In& in) {
    Out o;
    const uint64_t now = in.nowMs;
    if (in.barred || in.hand != s.hand) {
        s = State{};
        s.hand = in.barred ? -1 : in.hand;
        if (in.barred)
            return o;
    }
    // The wall's answer (a lost one: asked again).
    if (s.wall.serial && in.castBack != 0) {
        s.wall.answered = in.castBack > 0;
        s.wall.back = now;
        s.wall.wall = in.castBack > 0 && knifehit::WallBefore(in.castHit, in.castAlong, s.wall.from, s.wall.to);
        s.wall.serial = 0;
    }
    const auto man = [&](uint32_t entity) -> const Near* {
        for (int i = 0; i < in.men; ++i)
            if (in.man[i].entity == entity)
                return &in.man[i];
        return nullptr;
    };
    const auto answered = [&](uint32_t entity, const float* rel, uint64_t good) {
        return s.wall.answered && s.wall.entity == entity && now - s.wall.back <= good && Apart(s.wall.rel, rel) <= kWallNear;
    };
    const auto askFor = [&](uint32_t entity, const float* rel, const float* at) {
        if (s.wall.serial && now >= s.wall.asked && now - s.wall.asked < kWallMs)
            return;  // (one at a time)
        o.ask = true;
        s.wall.entity = entity, s.wall.answered = false;
        for (int i = 0; i < 3; ++i)
            s.wall.rel[i] = rel[i], s.wall.from[i] = in.eye[i], o.askTo[i] = s.wall.to[i] = at[i];
    };
    const bool seen = in.seen && Finite3(in.guard) && Finite3(in.tip) && Finite3(in.eye);
    if (seen) {
        float eyeMoved[3] = {};
        const float eyeWent = s.have ? Apart(in.eye, s.eye) : 0.0f;
        const bool follows = s.have && now >= s.at && now - s.at <= kGapMs && eyeWent < 1.0f &&
                             Apart(in.tip, s.tip) <= knifestrike::JumpLimit(in.speed, in.angular, now - s.at, in.tipArm) + eyeWent;
        for (int i = 0; i < 3 && s.have; ++i)
            eyeMoved[i] = in.eye[i] - s.eye[i];
        for (Track& t : s.track) {  // (one who's gone, or too far off, forgotten)
            const Near* m = t.entity ? man(t.entity) : nullptr;
            if (!m || !m->flesh)
                t = Track{};
        }
        float least = 1e9f, closing = kLookNear;
        bool outOfStabbed = true;
        const Near* nearest = nullptr;
        const Track* nearestTrack = nullptr;
        for (int i = 0; i < in.men; ++i) {
            const Near& m = in.man[i];
            Track* t = nullptr;
            for (Track& k : s.track)
                if (m.flesh && k.entity == m.entity)
                    t = &k;
            for (Track& k : s.track)
                if (m.flesh && !t && !k.entity)
                    t = &k, k.entity = m.entity;
            if (!t)
                continue;
            const float before = t->had ? t->away : 1e9f;
            Stab found;
            bool pointFirst = false;
            const bool stab = Contact(*t, in, m, follows, eyeMoved, found, pointFirst);
            if (pointFirst)
                o.heading = m.entity;
            least = std::fmin(least, t->away);
            if (m.entity == s.stabbed && t->away < kOutBy)
                outOfStabbed = false;
            if (!t->spent && t->away < closing && (t->away < 0.0f || t->away < before - 1e-4f))
                closing = t->away, nearest = &m, nearestTrack = t;
            if (stab && !(found.speed > 0.0f) && now > s.at)  // (its controller's speed not given: the tip's own, for the lines)
                found.speed = 1000.0f * Apart(in.tip, s.tip) / static_cast<float>(now - s.at);
            // (Carried onto him by walking with the blade not held out at him: tried again each frame, the hand may push it in yet.)
            if (stab && !s.after && !s.waiting.entity && (!found.carried || HeldOut(in, found, m)))
                s.waiting = found;
        }
        // The point near a man: whether a wall is between asked before it's in him (the answer is a frame or three on its way).
        if (nearest && !s.waiting.entity && !s.after) {
            float to[3], rel[3], way[3] = {in.tip[0] - in.guard[0], in.tip[1] - in.guard[1], in.tip[2] - in.guard[2]};
            Unit(way);
            for (int i = 0; i < 3; ++i)
                to[i] = in.tip[i] + way[i] * std::fmax(closing, 0.0f);
            if (nearestTrack->in)  // (in him already: the point it went in at)
                From(nearest->flesh->part[nearestTrack->part], nearestTrack->entry, to);
            for (int i = 0; i < 3; ++i)
                rel[i] = to[i] - nearest->at[i];
            if (!answered(nearest->entity, rel, kWallGoodMs / 2))
                askFor(nearest->entity, rel, to);
        }
        // After a stab: nothing till the point is back out by the hand, or he has fallen off it, and it's out of every living body.
        if (s.after || s.outPulse) {
            float gone[3];
            for (int i = 0; i < 3; ++i)
                gone[i] = in.tip[i] - in.eye[i] - s.backFrom[i];
            const bool pulled = -Dot(gone, s.backWay) >= s.backBy, lives = man(s.stabbed) != nullptr;
            if (s.outPulse && (pulled || (lives && outOfStabbed)))
                o.pulseOut = true, s.outPulse = false;
            else if (now - s.stabbedAt > kOutPulseMs)
                s.outPulse = false;
            const bool off = pulled || (lives ? outOfStabbed : now - s.stabbedAt >= kFallMs);
            if (!off || least < kOutBy)
                s.clearSince = 0;
            else if (!s.clearSince)
                s.clearSince = now ? now : 1;
            if (s.clearSince && now - s.clearSince >= kClearMs)
                s.after = false;
        }
        std::memcpy(s.eye, in.eye, sizeof(s.eye)), std::memcpy(s.tip, in.tip, sizeof(s.tip));
        s.at = now;
        s.have = true;
    }
    // In him: a stab once nothing is between.
    if (s.waiting.entity) {
        Stab w = s.waiting;
        const Near* m = man(w.entity);
        for (int i = 0; i < 3 && m; ++i)
            w.point[i] = w.rel[i] + m->at[i];
        No no = No::kNone;
        bool decided = true;
        if (seen && Apart(w.point, in.eye) > knifestrike::kReach)
            no = No::kFar;
        else if (answered(w.entity, w.rel, kWallGoodMs))
            no = s.wall.wall ? No::kWall : No::kNone;
        else if (now - w.at > kWallMs)
            no = s.wall.noCast ? No::kNoCast : No::kNoAnswer;
        else
            decided = false;
        if (!decided && seen)
            askFor(w.entity, w.rel, w.point);
        if (decided) {
            s.waiting = Stab{};
            s.after = true;
            s.outPulse = no == No::kNone;
            s.stabbed = w.entity;
            s.stabbedAt = now;
            s.clearSince = 0;
            s.backBy = w.depth + kOutBy;
            for (int i = 0; i < 3; ++i)
                s.backWay[i] = w.way[i], s.backFrom[i] = s.tip[i] - s.eye[i];
            o.stab = no == No::kNone;
            o.no = no;
            o.in = w;
        }
    }
    return o;
}

// ("knifestab test", the stand-in's: a thrust from the eye's side at the middle of his torso, in at 1.8 m/s, held there 0.2 s and out again, one each
// kTestEveryMs. False: he's too far off for the blade to reach him so.)
constexpr uint64_t kTestEveryMs = 3000, kTestInMs = 250, kTestHoldMs = 200;
constexpr float kTestFrom = 0.45f;  // m: the tip from his middle at rest
inline bool TestBlade(uint64_t now, const float* eye, const Flesh& h, float* guard, float* tip, float* speed) {
    const Part& torso = h.part[kTorso];
    if (!torso.on || !Finite3(eye))
        return false;
    float mid[3], way[3];
    for (int i = 0; i < 3; ++i)
        mid[i] = 0.5f * (torso.a[i] + torso.b[i]), way[i] = mid[i] - eye[i];
    if (Length(way) > knifestrike::kReach || !Unit(way))
        return false;
    const uint64_t t = now % kTestEveryMs, back = kTestInMs + kTestHoldMs;
    const float in = t < kTestInMs ? static_cast<float>(t) / kTestInMs : t < back ? 1.0f : t < back + kTestInMs ? 1.0f - static_cast<float>(t - back) / kTestInMs : 0.0f;
    for (int i = 0; i < 3; ++i)
        tip[i] = mid[i] - way[i] * kTestFrom * (1.0f - in), guard[i] = tip[i] - way[i] * 0.197f;
    *speed = t < kTestInMs || (t >= back && t < back + kTestInMs) ? 1000.0f * kTestFrom / kTestInMs : 0.0f;
    return true;
}

// ------------------------------------------------------------------ the swing held back ------------------------------------------------------------------
// A fast thrust from behind is a swing's strike too (knifestrike.h), and its Fire there may begin the game's takedown, its scene and its camera, before
// the point is 5 cm in. Such a strike, on the man the point is heading into, waits kHoldMs at most: a stab takes its place; no stab, it's handed back as
// it was. A slash is never held, nor anything from his front.
constexpr uint64_t kHoldMs = 120;
struct Held {
    bool on = false;
    uint64_t at = 0;
    knifestrike::Out strike;
};
// o: this frame's strike, if any. heading: Out::heading. fromBehind: whether the game may play its takedown on the strike's man. stabbed: he's being
// killed by a stab as of this frame. True: a strike was handed back now.
inline bool Hold(Held& h, knifestrike::State& s, knifestrike::Out& o, uint32_t heading, bool fromBehind, uint32_t stabbed, uint64_t now) {
    if (stabbed) {
        if (h.on || o.strike)
            knifestrike::Unpressed(s), o.strike = o.aim = false;
        h.on = false;
        return false;
    }
    if (h.on) {
        if (o.strike) {  // (another one: this one's over)
            h.on = false;
            return false;
        }
        if (heading == h.strike.entity && now - h.at < kHoldMs)
            return false;
        h.on = false;
        const knifestrike::Out& w = h.strike;
        o.strike = true, o.kind = w.kind, o.speed = w.speed, o.distance = w.distance, o.material = w.material, o.entity = w.entity, o.hand = w.hand;
        o.fromEye = w.fromEye;
        std::memcpy(o.point, w.point, sizeof(o.point));
        s.aimUntil += now - h.at;
        return true;
    }
    if (o.strike && o.kind == knifestrike::Kind::kSoldier && heading && o.entity == heading && fromBehind) {
        h.on = true;
        h.at = now;
        h.strike = o;
        o.strike = false;
    }
    return false;
}

// ------------------------------------------------------------------ in what order he dies ------------------------------------------------------------------
// From behind or his side, or his facing not known: the game's damage called at once, no Fire before it (it might begin the takedown); once he's dead of it
// the knife's own Fire for its blood and its sound (kFireWord 2; stabkillrun.cpp: with nobody else near. The takedown can't begin on a dead man: the way
// there from the knife's attack, 0x008341E0, asks his health's state first, and only the living three say yes: stabkilltest X1). From his front: the
// game's own Fire at the point it went in for its blood and its sound (a swing's pressed just before does), and the call kWait after the point was in if
// he still lives; Fire not pressed, the call at once.
constexpr int kFireWord = 2;             // weapon.txt "knifestabfire", with no line
constexpr uint64_t kWait = 130;          // weapon.txt "knifestabwait"
constexpr uint64_t kSwingFireMs = 350;   // a swing's own Fire this short before is the stab's
constexpr uint64_t kFireWordMs = 100;    // whether it pressed is known by then
constexpr uint64_t kAnswerMs = 400;      // the server's thread has answered by then
struct Kill {
    bool on = false;
    uint32_t entity = 0;
    uint64_t since = 0;
    bool wantsFire = false, asked = false, pressed = false, barred = false, called = false;
    uint64_t calledAt = 0;
};
enum class Do : uint8_t { kNothing, kFire, kCall, kGames, kGone, kKilled, kLives, kLost };
// fire: weapon.txt "knifestabfire" (0 never, 1 from his front, 2 also after his death from behind); swingFired: when a swing last pressed it (0 never).
inline void KillBegin(Kill& k, uint32_t entity, uint64_t since, uint64_t now, bool front, int fire, uint64_t swingFired) {
    k = Kill{};
    k.on = true;
    k.entity = entity, k.since = since;
    k.wantsFire = front && fire >= 1;
    if (k.wantsFire && swingFired && now >= swingFired && now - swingFired <= kSwingFireMs)
        k.asked = k.pressed = true;
}
inline void KillFired(Kill& k, bool pressed) {
    if (k.on && k.asked && !k.pressed)
        (pressed ? k.pressed : k.barred) = true;
}
// known, alive: he, now. answer: the server's thread's to the call: 0 none yet, 1 dead of it, 2 still alive, -1 not made.
inline Do KillStep(Kill& k, uint64_t now, uint64_t wait, bool known, bool alive, int answer) {
    if (!k.on)
        return Do::kNothing;
    const auto over = [&](Do d) {
        k.on = false;
        return d;
    };
    if (k.called) {
        if (answer)
            return over(answer == 1 ? Do::kKilled : answer == 2 ? Do::kLives : Do::kLost);
        return now - k.calledAt > kAnswerMs ? over(Do::kLost) : Do::kNothing;
    }
    if (!known || !alive)
        return over(k.pressed ? Do::kGames : Do::kGone);
    if (k.wantsFire && !k.asked) {
        k.asked = true;
        return Do::kFire;
    }
    const bool noFire = !k.wantsFire || k.barred || (!k.pressed && now - k.since > kFireWordMs);
    if (!noFire && (!k.pressed || now - k.since < wait))
        return Do::kNothing;
    k.called = true;
    k.calledAt = now;
    return Do::kCall;
}

}  // namespace knifestab
