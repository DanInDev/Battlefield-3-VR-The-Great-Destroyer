#pragma once
// What the levels never draw, and the gun and the hands (weapon.txt "unseen 0/1 [log]", 1 without a line; docs/research/solid-world.md, "The unseen walls").
// Pure, header only: src/ground.cpp asks it on the game's thread, tools/unseenwalltest.cpp in a made-up memory.
//
// The levels keep soldiers in with walls nobody sees: props/sp01/invisiblewall (538 of them: Night Shift 112, Uprising 116, Swordbreaker 112, Guillotine 146,
// Kaffarov 23, The Great Destroyer 18, Comrades 7), Thunder Run's blocks of 10, 20 and 40 m at the desert's edges (212). They have the shapes bullets meet, so the
// solid world's rays met them: a hand or a gun stopped at nothing in free air, and a magazine let go of over one lay on the air. By what they're made of they
// can't be told from what's drawn: read out of the game's own archives (all 3,148 physics files, 2026-12-22), the walls' material is that of whole streets' groups
// and of a bicycle's wreck, the blocks' (none) that of some 470 chairs and tyres. By their names they can.
//
// HOW A HIT HAS A NAME (the running game's memory, read from outside, 2026-12-22, and the code that fills a hit):
//   the hit's first part number (+0x28 of the cast's answer) is, in a group of meshes, the part of the group's physics data that was met: a part of the detail
//     shapes (005CE4EC: the shape's own number and the part's), of the coarse ones (005C9B0E) alike;
//   the group's physics entity: +0x30 its owner (whose own +0x30 is the entity again), +0x70 its physics data;
//   the owner's +0x14: its data (StaticModelGroupEntityData), whose +0x70 is the list of its members, how many in the word before it, 0x38 bytes each: +0x10 the
//     prop, +0x20 and +0x24 the first and the last of the member's parts (0xFFFFFFFF: it has none);
//   a prop's +0x74: its mesh, whose +8 is its name as text ("props/sp01/invisiblewall_Mesh");
//   the physics data's +0xC: its head: +0 how many parts, +0x1C and +0x20 how many of them have a material and which (a byte each), +0x28 and +0x2C how many materials
//     and what each is, whose low 24 bits are the index the hit's own material has.
//   A single thing (a static mesh of its own): its owner's data IS the prop.
//   (Corrected 2026-12-23: that part number is the part's own only where the COARSE shape was met, a prop without a detail one, as Thunder Run's blocks. A detail
//   shape's hit has the shape's own number for the face met, 262144 and more in the game's packed meshes, with the part's number added to it (005CE4EC), and the
//   detail shape's own material, not the group's (005CE516). So not one hit on an invisiblewall, whose detail is such a mesh, was ever let through by its name.)
//
// BY ITS MATERIAL (NeverDrawn): what such a hit does have is the detail shape's material. Of all 2,950 props' shapes in the game's files three materials are met only on
// meshes whose every surface has a shader that draws nothing (props/sp01/invisiblewall_s, objects/invisiblecharactercollision_01/invisible_01): 12416 (0x3080), the
// invisiblewall's and the invisiblebank's (and a hull round the big street lamp's head, 12 m up: lamppostbig_01), 8556 (0x216C), charactercollision_01's, 8590
// (0x218E), invisiblewalleq1's. The materials' numbers are the same in every level. Night Shift's balcony (-191.2 105.0 191.5) is part 852 of the group reconnest, an
// invisiblewall 10 m long: 75 stops by material 12416 in one evening's log, none let through.
//
// NOTHING IS LET THROUGH ON A GUESS: a group's members' parts have to follow each other without a gap from 0 to the last of the physics data's (that says the two
// count the same parts; so it is in all 172 groups of the campaign's levels, the most members 181), and the part met has to be of the very material the hit says.
// One of them not so: the thing stops as before.

#include <cmath>
#include <cstdint>
#include <cstring>

namespace unseenwall {

inline constexpr bool kOnByDefault = true;

// Whether a mesh's name is one of a wall nobody sees. Not every name with "collision" in it: a rock's simple shape (rock_01wall_simplecollision), Uprising's gate and
// Swordbreaker's broken road (..._collision) are what stops one at a thing that IS drawn; invisiblebank (Guillotine) and the small boxes put here and there
// (invisiblecollision_01, collisioncube_01) may be too: those stop as before till they've been looked at in the game.
inline bool Name(const char* name) {
    char low[96];
    size_t n = 0;
    for (; n + 1 < sizeof(low) && name[n]; ++n)
        low[n] = name[n] >= 'A' && name[n] <= 'Z' ? static_cast<char>(name[n] + 32) : name[n];
    low[n] = 0;
    const char* last = low;
    for (const char* p = low; *p; ++p)
        if (*p == '/')
            last = p + 1;
    return !std::strncmp(last, "invisiblewall", 13) || (std::strstr(low, "/invisiblecollision_02/") && !std::strncmp(last, "block_", 6));
}

// The materials only things nobody sees have (above; tools of the files, 2026-12-23), as a hit has them.
inline constexpr int kNeverDrawn[] = {0x3080, 0x216C, 0x218E};
inline bool NeverDrawn(int material) {
    for (const int m : kNeverDrawn)
        if (material == m)
            return true;
    return false;
}

// A ray that met such a wall goes on from a centimetre behind it, through four at the most (one that's closed all round is met twice: from without, from within); past
// the fourth, or where nothing's left of it, it met nothing.
inline constexpr float kBehind = 0.01f;
inline constexpr int kMost = 4;
// Where it goes on: met at `along` of from -> to (0 to 1), its new beginning (next) and that place's own share of the whole way (at). False: nothing's left.
inline bool On(const float* from, const float* to, float along, float (&next)[3], float& at, float behind = kBehind) {
    const float w[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
    const float len = std::sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
    at = len > 0.0f ? (along > 0.0f ? along : 0.0f) + behind / len : 1.0f;
    if (!(at < 1.0f))
        return false;
    for (int i = 0; i < 3; ++i)
        next[i] = from[i] + w[i] * at;
    return true;
}
// ... and what the rest of the way met at `along` of its own, as a share of the whole.
inline float Whole(float at, float along) { return at + along * (1.0f - at); }

inline constexpr uint32_t kOwner = 0x30, kPhysicsData = 0x70, kOwnersData = 0x14, kMembers = 0x70, kMember = 0x38, kMembersProp = 0x10, kMembersFirst = 0x20, kMembersLast = 0x24,
                          kPropsMesh = 0x74, kMeshsName = 8, kHead = 0xC, kHeadParts = 0, kHeadIndices = 0x1C, kHeadIndicesAt = 0x20, kHeadMaterials = 0x28, kHeadMaterialsAt = 0x2C;
inline constexpr uint32_t kNoPart = 0xFFFFFFFFu;
inline constexpr int kMembersMost = 4096, kPartsMost = 65536;

enum class Is : uint8_t { kSolid, kUnseen, kNotYet };  // kNotYet: the group's names are being read (a few a frame): it stops as before

struct Range {
    int first = 0, last = -1;
};

// One group of meshes known: which of its parts nobody sees.
struct Group {
    static constexpr int kRanges = 16;  // (the levels' own have 3 at most)
    uint32_t entity = 0, owner = 0, data = 0, members = 0, head = 0;
    int count = 0, parts = 0;
    int next = 0, reached = 0;  // the next member to read; the parts of those read follow each other up to here
    bool done = false, odd = false;
    Range unseen[kRanges];
    int n = 0;
    unsigned long long used = 0, looked = 0;  // when it was last asked for; when it was last seen to be the group that was read
};
struct Single {
    uint32_t entity = 0, owner = 0;
    bool unseen = false;
    unsigned long long at = 0;
};

// What's told (the log): how many were passed, and a wall by its name whose material wasn't the hit's (the numbering of the two would be another then).
struct Told {
    uint32_t passed = 0, other = 0;
    uint32_t byMaterial = 0;  // (of the passed)
    int otherHit = -1, otherOwn = -1;
};

// Read: bool(uint32_t at, void* out, size_t size), false where there's nothing to read (camera::SafeRead).
template <class Read>
class Walls {
public:
    static constexpr int kGroups = 12, kSingles = 32, kAFrame = 96;  // (members read a frame at most: four reads each)
    static constexpr unsigned long long kAgainMs = 1000;             // a thing known is looked at again this often: a level let go of leaves its place to another's

    explicit Walls(Read read) : read_(read) {}

    // Whether what a ray met is a wall nobody sees. now: the frame's own time in ms (what's read a frame is counted by it).
    Is Of(uint32_t entity, bool group, int part, int material, unsigned long long now) {
        if (now != frame_)
            frame_ = now, left_ = kAFrame;
        if (entity && NeverDrawn(material)) {
            ++told_.passed, ++told_.byMaterial;
            return Is::kUnseen;
        }
        return group ? Group_(entity, part, material, now) : Single_(entity, now);
    }
    const Told& Tell() const { return told_; }
    void Forget() {
        for (Group& g : groups_)
            g = Group{};
        for (Single& s : singles_)
            s = Single{};
    }
    // For the log: a group as it's known (null: not asked for yet), and the name of what a part of it, or a single thing, is ("" when it isn't to be read).
    const Group* Known(uint32_t entity) const {
        for (const Group& g : groups_)
            if (g.entity == entity && g.entity)
                return &g;
        return nullptr;
    }
    void NameOf(uint32_t entity, bool group, int part, char (&name)[96]) const {
        name[0] = 0;
        const uint32_t owner = Owner(entity);
        uint32_t data = 0, members = 0, count = 0, m[kMember / 4];
        if (!owner || !U32(owner + kOwnersData, data))
            return;
        if (!group) {
            PropsName(data, name);
            return;
        }
        if (!U32(data + kMembers, members) || !U32(members - 4, count))
            return;
        for (uint32_t i = 0; i < count && i < static_cast<uint32_t>(kMembersMost); ++i) {
            if (!read_(members + i * kMember, m, sizeof(m)))
                return;
            if (m[kMembersFirst / 4] != kNoPart && static_cast<uint32_t>(part) >= m[kMembersFirst / 4] && static_cast<uint32_t>(part) <= m[kMembersLast / 4]) {
                PropsName(m[kMembersProp / 4], name);
                return;
            }
        }
    }

private:
    bool U32(uint32_t at, uint32_t& out) const { return Fine(at) && read_(at, &out, 4u); }
    static bool Fine(uint32_t p) { return p >= 0x10000 && p < 0xFFFF0000u && !(p & 3u); }

    // The owner of an entity, by the way there and back.
    uint32_t Owner(uint32_t entity) const {
        uint32_t owner = 0, back = 0;
        return U32(entity + kOwner, owner) && Fine(owner) && U32(owner + kOwner, back) && back == entity ? owner : 0;
    }
    bool PropsName(uint32_t prop, char (&name)[96]) const {
        uint32_t mesh = 0, at = 0;
        name[0] = 0;
        if (!U32(prop + kPropsMesh, mesh) || !U32(mesh + kMeshsName, at) || at < 0x10000)
            return false;
        // (A name near the end of what's there to read: letter by letter.)
        size_t n = sizeof(name) - 1;
        if (!read_(at, name, n))
            for (n = 0; n < sizeof(name) - 1; ++n)
                if (!read_(at + static_cast<uint32_t>(n), name + n, 1u)) {
                    name[0] = 0;
                    return false;
                } else if (!name[n]) {
                    break;
                }
        name[n] = 0;
        for (const char* p = name; *p; ++p)
            if (*p < 32 || *p > 126) {
                name[0] = 0;
                return false;
            }
        return name[0] != 0;
    }

    // Whether the group is still the one that was read (a level let go of, another's group at the same place).
    bool Same(const Group& g) const {
        uint32_t owner = Owner(g.entity), data = 0, members = 0, count = 0, physics = 0, head = 0, parts = 0;
        return owner && owner == g.owner && U32(owner + kOwnersData, data) && data == g.data && U32(data + kMembers, members) && members == g.members &&
               U32(members - 4, count) && count == static_cast<uint32_t>(g.count) && U32(g.entity + kPhysicsData, physics) && U32(physics + kHead, head) && head == g.head &&
               U32(head + kHeadParts, parts) && parts == static_cast<uint32_t>(g.parts);
    }
    bool Begin(Group& g, uint32_t entity) const {
        g = Group{};
        g.entity = entity;
        uint32_t count = 0, physics = 0, parts = 0;
        g.owner = Owner(entity);
        const bool ok = g.owner && U32(g.owner + kOwnersData, g.data) && U32(g.data + kMembers, g.members) && Fine(g.members) && U32(g.members - 4, count) && count &&
                        count <= static_cast<uint32_t>(kMembersMost) && U32(entity + kPhysicsData, physics) && U32(physics + kHead, g.head) &&
                        U32(g.head + kHeadParts, parts) && parts && parts <= static_cast<uint32_t>(kPartsMost);
        g.count = static_cast<int>(count), g.parts = static_cast<int>(parts);
        g.odd = g.done = !ok;
        return ok;
    }
    void ReadOn(Group& g) {
        for (; !g.done && left_ > 0; --left_) {
            uint32_t m[kMember / 4];
            if (g.next >= g.count) {
                g.done = true;
                g.odd = g.reached != g.parts;
                break;
            }
            if (!read_(g.members + static_cast<uint32_t>(g.next) * kMember, m, sizeof(m))) {
                g.done = g.odd = true;
                break;
            }
            ++g.next;
            const uint32_t first = m[kMembersFirst / 4], last = m[kMembersLast / 4];
            if (first == kNoPart || last == kNoPart)
                continue;
            if (first != static_cast<uint32_t>(g.reached) || last < first || last >= static_cast<uint32_t>(g.parts)) {
                g.done = g.odd = true;
                break;
            }
            g.reached = static_cast<int>(last) + 1;
            char name[96];
            if (!PropsName(m[kMembersProp / 4], name) || !Name(name))
                continue;
            if (g.n && g.unseen[g.n - 1].last + 1 == static_cast<int>(first))
                g.unseen[g.n - 1].last = static_cast<int>(last);  // (one kind after another: one range)
            else if (g.n < Group::kRanges)
                g.unseen[g.n++] = {static_cast<int>(first), static_cast<int>(last)};
        }
    }

    // The material the physics data gives a part, as the hit has it (-1: not to be read).
    int MaterialOf(const Group& g, int part) const {
        uint32_t n = 0, at = 0, kinds = 0, kindsAt = 0, kind = 0;
        uint8_t which = 0;
        if (!U32(g.head + kHeadIndices, n) || static_cast<uint32_t>(part) >= n || !U32(g.head + kHeadIndicesAt, at) || at < 0x10000 || !U32(g.head + kHeadMaterials, kinds) ||
            !U32(g.head + kHeadMaterialsAt, kindsAt) || !read_(at + static_cast<uint32_t>(part), &which, 1u) || which >= kinds || !U32(kindsAt + 4u * which, kind))
            return -1;
        return static_cast<int>(kind & 0xFFFFFFu);
    }

    Is Group_(uint32_t entity, int part, int material, unsigned long long now) {
        Group* g = nullptr;
        Group* oldest = &groups_[0];
        for (Group& k : groups_) {
            if (k.entity == entity)
                g = &k;
            if (k.used < oldest->used)
                oldest = &k;
        }
        if (!g || (now - g->looked > kAgainMs && !Same(*g))) {
            if (!g)
                g = oldest;
            Begin(*g, entity);
            g->looked = now;
        } else if (now - g->looked > kAgainMs) {
            g->looked = now;
        }
        g->used = now;
        ReadOn(*g);
        if (!g->done)
            return Is::kNotYet;
        if (g->odd || part < 0)
            return Is::kSolid;
        for (int i = 0; i < g->n; ++i) {
            if (part < g->unseen[i].first || part > g->unseen[i].last || !Same(*g))
                continue;
            const int own = MaterialOf(*g, part);
            if (material >= 0 && own == material) {
                ++told_.passed;
                return Is::kUnseen;
            }
            ++told_.other, told_.otherHit = material, told_.otherOwn = own;
            break;
        }
        return Is::kSolid;
    }
    Is Single_(uint32_t entity, unsigned long long now) {
        Single& s = singles_[(entity >> 4) % kSingles];
        if (s.entity != entity || now - s.at > kAgainMs) {
            s = Single{};
            s.entity = entity, s.at = now;
            uint32_t data = 0;
            char name[96];
            s.owner = Owner(entity);
            s.unseen = s.owner && U32(s.owner + kOwnersData, data) && PropsName(data, name) && Name(name);
        }
        if (!s.unseen || Owner(entity) != s.owner)
            return Is::kSolid;
        ++told_.passed;
        return Is::kUnseen;
    }

    Read read_;
    Group groups_[kGroups];
    Single singles_[kSingles];
    unsigned long long frame_ = 0;
    int left_ = kAFrame;
    Told told_;
};

// The word: "unseenwalls 0" (they stop the gun and the hands as before), "unseenwalls 1" (as without a line), either with "log" (the counts every 5 s).
struct Word {
    bool on = kOnByDefault, log = false;
};
inline bool Taken(const char* line, const char** rest = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "unseenwalls", 11) != 0 || (line[11] != 0 && line[11] != ' ' && line[11] != '\t' && line[11] != '\r' && line[11] != '\n'))
        return false;
    if (rest)
        *rest = line + 11;
    return true;
}
// Its lines blanked in the text, so no other reader sees them (text may be null: no file).
inline Word Take(char* text) {
    Word w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const char* rest = nullptr;
        if (Taken(line, &rest)) {
            w.on = true, w.log = false;  // (the word alone: on)
            for (; *rest && *rest != '\n'; ++rest) {
                if (*rest == '0' || *rest == '1')
                    w.on = *rest == '1';
                if (std::strncmp(rest, "log", 3) == 0)
                    w.log = true;
            }
            for (char* c = line; *c && *c != '\n' && *c != '\r'; ++c)
                *c = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace unseenwall
