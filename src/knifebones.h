#pragma once
// A soldier's own bones for the knife's blade (knifehit.h's one capsule a man stays for when they can't be read): the capsules the game's own server
// tests every shot against, each on its bone, where its animation has them now. By weapon.txt "knifebones" (on with "knifeswing 1").
//
// Where they are (bf3.exe 1.6.0.0's addresses; the 2026-12-10 update's code the same, elsewhere):
//   An entity with components has bit 18 of its +0x08 set and their list at +0x1C: +0x00 the entity, +0x05 how many (a byte), from +0x10 one each 16
//   bytes, its first word the component (the game's own finder of one by its type: 0x010C7D10, the server's 0x00ABCBD0).
//   ServerBoneCollisionComponent (vtable 0x020E0398, found by its type's name): from +0x10 the class the client's shares: +0x10 its data, whose +0x60 is
//   the SkeletonCollisionData, whose +0x0C is the array of BoneCollisionData (its count 4 bytes before it, 0x90 bytes each: CapsuleLength +0x30,
//   CapsuleRadius +0x34, ValidInHiLod +0x80, by the type info); +0x40 the capsules where they are now, 0x50 bytes each: a transform (rows right, up,
//   forward, place), then a byte whose bit 0 says it holds. Filled by 0x011C91F0 (each bone's transform turned so the capsule's own axis is its second
//   row, 0x011C3720, and the offset added), cleared by 0x011C37D0. The game's ray against them (0x011C32D0) goes from the place along the second row,
//   |length| long, with the radius round it: so does this.
//   Its update each step (slot 41, 0x00AC0780) keeps them for a man on the move; one nearly still has them brought up only as a shot comes near, so his
//   arms may be a moment old, never his place. Away from his own place (or fewer than kLeastParts hold): not used, the one capsule instead.
// An enemy's are 8 (Characters/Soldiers/AISoldierBoneCollision): the upper arms, the spine (0.25 m round), the head, the thighs and the shins.
//
// THE SAME MAN AS THE GAME DRAWS HIM (Drawn; 2026-12-22, read in the running game): till a shot comes near a man the server's capsules hold what the
// memory held before them (2e21, 0, bit 0 set or not: of 16 men the stab looked at none had a body's), so they are never what a blade is tried against
// first. The client's soldier has the same component (ClientBoneCollisionComponent, vtable 0x02144AF0, the same layout), and its update (slot 43,
// 0x0104B490) fills it EVERY step from the pose he is drawn in, whatever he does (only +0x1DB set clears it). Men in the game measured: the hips 0.98 m,
// the knees 0.55, the head 1.65 over their place on the floor, every part's end at the next one's start. Which client's soldier he is: his player's
// number, the same on both sides: the server's player (+0x108 of his soldier) +0x3B8, the client's +0x3EC, its place in the client's players' table (the
// client's context +0x30, +0xC0, +0x08 of them), whose soldier is at +0x3D8 (a vehicle's while he sits in one: then not this).
// Proved before use (Prove): the component's vtable by its type's name, its update and the clearing it calls by their bytes, which hold every offset
// here but the type info's. Pure, header only: tools/knifehittest.cpp (a made-up image; both bf3_mem images).

#include <cmath>
#include <cstdint>
#include <cstring>

#include "knifehit.h"

namespace knifebones {

constexpr const char* kType = "ServerBoneCollisionComponent";
constexpr uint32_t kFlagsAt = 0x08, kListAt = 0x1C, kHasList = 1u << 18, kListCountAt = 0x05, kListFrom = 0x10, kListStep = 0x10;
constexpr uint32_t kDataAt = 0x10, kSkeletonAt = 0x60, kPartsAt = 0x0C, kCapsulesAt = 0x40;
constexpr uint32_t kPartStep = 0x90, kLengthAt = 0x30, kRadiusAt = 0x34, kHiLodAt = 0x80, kCapsuleStep = 0x50, kHoldsAt = 0x40;
constexpr int kUpdateSlot = 41;
constexpr uint32_t kUpdateClearsAt = 0x40, kUpdateCallAt = 0x4C;  // (in the update: the soldier's test and the call of the clearing; that call itself)
constexpr const char* kUpdateBytes = "80 BE 0B 02 00 00 00 74 10 8D 4F 10 E8 ?? ?? ?? ?? 5F 5E 8B E5 5D C2 08 00";
// The client's: its type, its update's slot, the soldier's test in it and the call of the same clearing.
constexpr const char* kDrawnType = "ClientBoneCollisionComponent";
constexpr int kDrawnUpdateSlot = 43;
constexpr uint32_t kDrawnClearsAt = 0x33, kDrawnCallAt = 0x3F;
constexpr const char* kDrawnUpdateBytes = "80 BE DB 01 00 00 00 74 0D 8D 4F 10 E8 ?? ?? ?? ?? 5F 5E C2 08 00";
constexpr const char* kClearBytes = "8B 01 8B 50 60 8B 42 0C 56 8B 70 FC 85 F6 76 14 33 D2 8B 41 30 80 64 10 40 FE 03 C2 83 C2 50 83 EE 01 75 EE 5E C3";

constexpr int kMostParts = 16;
constexpr int kLeastParts = 4;    // fewer holding: his one capsule
constexpr float kGive = 0.04f;    // m round each: the server's pose is a step or two from the drawn one
constexpr float kOffMost = 0.8f;  // m: a part's place this far, level, from his own: old, not used
// ... and as he's drawn (never old: filled every step): the parts' middle from his place, and any one of them. A man who lies, kneels or bends by an animation has his place's
// stance "standing" and a leg or his head farther than kOffMost off: his bones thrown away for it, a swing went by the one upright capsule and killed him a metre over his back
// (the game, 2026-12-22, 08:54:46).
constexpr float kDrawnOffPlace = 1.2f, kDrawnPartOff = 2.2f;

// (drawn: the client's, else the server's.)
template <class Reader>
bool Prove(const Reader& read, uint32_t vtable, bool drawn = false) {
    const uint32_t update = poseread::Word(read, vtable + 4u * static_cast<uint32_t>(drawn ? kDrawnUpdateSlot : kUpdateSlot));
    if (!update || !poseread::TypeNamed(read, vtable, drawn ? kDrawnType : kType) ||
        !poseread::Matches(read, update + (drawn ? kDrawnClearsAt : kUpdateClearsAt), drawn ? kDrawnUpdateBytes : kUpdateBytes))
        return false;
    const uint32_t call = update + (drawn ? kDrawnCallAt : kUpdateCallAt);
    return poseread::Matches(read, call + 5u + poseread::Word(read, call + 1u), kClearBytes);
}

// The soldier's component whose vtable is the one given; with vtable 0 the first of that type's name, its vtable in found. 0: none.
template <class Reader>
uint32_t Component(const Reader& read, uint32_t entity, uint32_t vtable, uint32_t* found = nullptr, const char* type = kType) {
    using poseread::Word;
    if (!entity || !(Word(read, entity + kFlagsAt) & kHasList))
        return 0;
    const uint32_t list = Word(read, entity + kListAt);
    uint8_t count = 0;
    if (!list || Word(read, list) != entity || !read(list + kListCountAt, &count, 1))
        return 0;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t c = Word(read, list + kListFrom + i * kListStep), v = c ? Word(read, c) : 0;
        if (!v || (vtable ? v != vtable : !poseread::TypeNamed(read, v, type)))
            continue;
        if (found)
            *found = v;
        return c;
    }
    return 0;
}

// The same man as he's drawn: his client's soldier, with the place, the stance and the facing it has (his health and side the server's still). False: he
// has none now (no player, in a vehicle, only just put there).
constexpr uint32_t kPlayerAt = 0x108, kPlayerNumberAt = 0x3B8;                       // the server's soldier's player; its number
constexpr uint32_t kManagerAt = 0x30, kManagerMostAt = 0x08, kManagerTableAt = 0xC0;  // the client's context's players, how many at most, by their numbers
constexpr uint32_t kDrawnNumberAt = 0x3EC, kDrawnSoldierAt = 0x3D8;                  // the client's player's number, and what he goes about in
constexpr float kDrawnOffMost = 2.5f;                                                // m between the two: a running man's are a step or two apart
template <class Reader>
bool Drawn(const Reader& read, const knifehit::Man& m, uint32_t context, uint32_t soldierVtable, uint32_t physicsVtable, knifehit::Man& out) {
    using poseread::Word;
    const uint32_t player = m.entity ? Word(read, m.entity + kPlayerAt) : 0, manager = context ? Word(read, context + kManagerAt) : 0;
    bool read_ = false;
    const uint32_t number = player ? Word(read, player + kPlayerNumberAt, &read_) : 0;
    if (!read_ || !manager)
        return false;
    const uint32_t most = Word(read, manager + kManagerMostAt), table = Word(read, manager + kManagerTableAt);
    if (!table || most > 256 || number >= most)
        return false;
    const uint32_t his = Word(read, table + 4u * number), soldier = his && Word(read, his + kDrawnNumberAt) == number ? Word(read, his + kDrawnSoldierAt) : 0;
    knifehit::Man d;
    if (!soldier || Word(read, soldier) != soldierVtable || !knifehit::ReadPhysics(read, Word(read, soldier + poseread::kSoldierPhysics), physicsVtable, d))
        return false;
    const float off[3] = {d.at[0] - m.at[0], d.at[1] - m.at[1], d.at[2] - m.at[2]};
    if (!(knifehit::Length(off) < kDrawnOffMost))
        return false;
    d.entity = soldier, d.health = m.health, d.team = m.team;
    out = d;
    return true;
}

struct Parts {
    int count = 0;
    knifehit::Body part[kMostParts];
};
// His capsules now. False (none) when they can't be read or aren't where he is.
template <class Reader>
bool Read(const Reader& read, const knifehit::Man& m, uint32_t vtable, Parts& out, bool drawn = false) {
    using poseread::Word;
    out.count = 0;
    const uint32_t c = vtable ? Component(read, m.entity, vtable) : 0;
    const uint32_t data = c ? Word(read, c + kDataAt) : 0, skeleton = data ? Word(read, data + kSkeletonAt) : 0;
    const uint32_t parts = skeleton ? Word(read, skeleton + kPartsAt) : 0, capsules = c ? Word(read, c + kCapsulesAt) : 0;
    const uint32_t n = parts ? Word(read, parts - 4) : 0;
    if (!capsules || !n || n > 32)
        return false;
    const float most = drawn ? kDrawnPartOff : m.pose == 2 ? 1.4f : kOffMost;
    float middle[2] = {};
    for (uint32_t i = 0; i < n && out.count < kMostParts; ++i) {
        uint8_t capsule[kHoldsAt + 1] = {}, hiLod = 0;
        float size[2] = {}, row[16];
        if (!read(parts + i * kPartStep + kHiLodAt, &hiLod, 1) || !hiLod)
            continue;  // (the few big ones for men far off)
        if (!read(capsules + i * kCapsuleStep, capsule, sizeof(capsule)) || !(capsule[kHoldsAt] & 1) ||
            !read(parts + i * kPartStep + kLengthAt, size, sizeof(size)))
            continue;
        std::memcpy(row, capsule, sizeof(row));
        const float *axis = row + 4, *at = row + 12, length = std::fabs(size[0]), one = knifehit::Length(axis);
        if (!knifehit::Finite3(axis) || !knifehit::Finite3(at) || !(one > 0.9f && one < 1.1f) || !(length < 1.2f) || !(size[1] > 0.02f && size[1] < 0.6f))
            return out.count = 0, false;  // (not as read: none of it)
        if (std::hypot(at[0] - m.at[0], at[2] - m.at[2]) > most || std::fabs(at[1] - m.at[1]) > 2.2f)
            return out.count = 0, false;
        middle[0] += at[0] - m.at[0], middle[1] += at[2] - m.at[2];
        knifehit::Body& b = out.part[out.count++];
        for (int k = 0; k < 3; ++k)
            b.a[k] = at[k], b.b[k] = at[k] + axis[k] * length;
        b.radius = size[1] + kGive;
    }
    if (out.count < kLeastParts || (drawn && std::hypot(middle[0], middle[1]) > kDrawnOffPlace * static_cast<float>(out.count)))
        out.count = 0;
    return out.count != 0;
}

// knifehit::Meets against each of his parts: the one the sweep comes to first.
inline bool Meets(const float* guardWas, const float* tipWas, const float* guard, const float* tip, const Parts& parts, float* point, float* along) {
    bool met = false;
    for (int i = 0; i < parts.count; ++i) {
        float p[3], s = 0.0f;
        if (!knifehit::Meets(guardWas, tipWas, guard, tip, parts.part[i], p, &s) || (met && s >= *along))
            continue;
        met = true;
        *along = s;
        std::memcpy(point, p, sizeof(p));
    }
    return met;
}

}  // namespace knifebones
