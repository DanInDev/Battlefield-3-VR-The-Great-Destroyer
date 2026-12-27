#pragma once

// Who is round the own tank, for the map on the cabin's lower monitor (docs/research/tank-cabin.md, "The map's marks"), from the game's own list of its players.
//
// Every soldier of a level is a player in that list, the computer's too, and a vehicle is found through whoever sits in it (in Thunder Run the game puts its own
// marks over 1,300 crews in ten seconds, and none over a man nobody plays or a vehicle with nobody in it). This reads for each what the game itself reads for
// the mark over his head: his side against the own player's, his squad, his man, the vehicle he sits in, and where that is. Whose tank it is comes from its crew;
// a tank with a dead crew or none is a wreck or scenery, and not on the map. Whatever isn't told surely is left out: no side, no life, not in the world, a front
// that can't be read, a pointer to something else.
//
// THE GAME'S LISTS: [[[bf3.exe+0x1F80B58]+0x30]] its players: +0x08 how many at most, +0xC0 the table by their numbers, +0xBC the own one. A player: +0x3EC his
// number (so a slot that has something else in it is seen), +0x31C his side, +0x3C0 his man (by a weak pointer), +0x3D0 the vehicle he sits in, and as far in as
// one word of the game says (0x420 in both builds) the squad's part of him, whose +0x4C is the squad's number, 0 none. A man: +0x20 his life, +0x78 his side,
// +0x164 his physics (knifehit.h: where he is, which way he faces, whether he is in the world). A vehicle: where it is by the same few lines the game asks for
// any thing's place with (PlaceOf).
//
// Not one of these was measured in a running game for this, nor is there a new address in here: each is an operand of the game's own code, in the function that
// draws the marks over the heads (nametags.h has its address in both builds) and those it calls, and Prove looks at that very code first, in whichever build
// runs. One piece not as read: no marks at all.
//
// Pure: memory read through the caller's reader. src/cabinmap.cpp has the game's; tools/cabinmaptest.cpp made-up lists and both saved images of the game.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "cabintypes.h"
#include "gamebuild.h"
#include "knifebones.h"  // (the players' table)
#include "knifehit.h"    // (a man's physics)
#include "nametags.h"    // (where the game draws the marks over the heads)
#include "poseread.h"
#include "seatread.h"    // (the own player, the vehicle a player sits in)

namespace cabinmen {

using poseread::Matches;
using poseread::Word;

// ---- What the reading rests on ----
constexpr uint32_t kSideAt = 0x31C, kManAt = 0x3C0, kVehicleAt = 0x3D0, kNumberAt = knifebones::kDrawnNumberAt;  // a player's
constexpr uint32_t kSquadNumberAt = 0x4C, kSquadNumberSlot = 6;                                                 // ... in the squad's part of him
constexpr uint32_t kLifeAt = 0x20, kLifeSlot = 53, kMansSideAt = 0x78;                                          // a man's
constexpr uint32_t kPartsAt = 0x200, kPartsFrom = 0x14, kPartsTo = 0x18, kPartBytes = 16;                       // a vehicle's life: its parts
constexpr uint32_t kMostPlayers = 256;
constexpr const char* kSoldierType = "ClientSoldierEntity";
constexpr const char* kPhysicsType = "CharacterPhysicsEntity";

// In the function that draws the mark over a player's head, so far behind its beginning (which the mod's names on the men have a jump of their own at):
constexpr uint32_t kSidesFrom = 0x32, kWhoseFrom = 0x38E, kSquadWordFrom = 0x3A5, kSquadCallFrom = 0x3B4, kManCallFrom = 0xAEB;
constexpr const char* kSidesBytes = "8B 80 1C 03 00 00 3B 81 1C 03 00 00";  // the own player's side against his
constexpr const char* kWhoseBytes =                                          // 1 an enemy's, 4 the squad's, 2 a friend's; the man's own side decides
    "8B 4D 10 8B 41 78 BF 01 00 00 00 85 C0 74 31 3B 44 24 5C 75 2B 8B 15 ?? ?? ?? ?? 8B 45 08 8D 0C 02 8B 54 24 20 52 E8 ?? ?? ?? ?? 84 C0 74 0C C6 44 24 16 01 "
    "BF 04 00 00 00 EB 05 BF 02 00 00 00";
constexpr const char* kSquadBytes =                                          // "the own squad's?": the same side, a squad at all, the same number
    "A1 ?? ?? ?? ?? 56 8B F1 2B C8 8B 91 1C 03 00 00 8B 4C 24 08 3B 91 1C 03 00 00 74 06 32 C0 5E C2 04 00 83 7E 4C 00 74 F4 03 C8 8B 01 8B 50 18 FF D2 33 C9 39 "
    "46 4C 5E 0F 94 C1 8A C1 C2 04 00";
constexpr const char* kSquadNumberBytes = "8B 41 4C C3";                     // the squad's part: its number
constexpr const char* kManBytes = "8B 81 C0 03 00 00 85 C0 74 0A 8B 00 85 C0 74 04 83 C0 FC C3 33 C0 C3";  // a player's man
constexpr const char* kLifeBytes = "D9 41 20 C3";                            // a man's life
// In the one that asks for a man's middle, just before: where a thing is.
constexpr uint32_t kPlaceFrom = 0x24;
constexpr const char* kPlaceBytes = "8B 46 08 8B 76 1C C1 E8 12 A8 01 74 0E 0F B6 46 06 8D 0C 80 C1 E1 04 8D 74 31 10";
// A vehicle's life, by its own table of functions: the least of its parts' shares, times the most any of them can have.
constexpr const char* kVehiclesLifeBytes = "8B 89 00 02 00 00 E9";
constexpr const char* kPartsBytes =
    "83 EC 08 8B 41 18 2B 41 14 F3 0F 10 15 ?? ?? ?? ?? F3 0F 10 0D ?? ?? ?? ?? 53 56 C1 F8 04 32 DB 33 F6 F3 0F 11 54 24 0C F3 0F 11 4C 24 08 85 C0 0F 86 7C 00 00 00 "
    "0F 57 DB 57 8B 79 14 33 D2 90 8B 04 3A F3 0F 10 00 0F 2E C3 9F F6 C4 44 7B 41";

struct Proof {
    const char* failed = "not looked at yet";  // which piece isn't as read; nullptr: all of them are
    uint32_t context = 0;                      // where the way to the players begins
    uint32_t squadWord = 0;                    // the game's word that says how far into a player the squad's part of him lies
    uint32_t soldier = 0, physics = 0;         // the tables of functions of a man and of his physics: what tells one
};
template <class Reader>
uint32_t Called(const Reader& read, uint32_t at) {  // where a call (or a jump) there goes
    uint8_t code[5] = {};
    int32_t by = 0;
    if (!read(at, code, 5) || (code[0] != 0xE8 && code[0] != 0xE9))
        return 0;
    std::memcpy(&by, code + 1, 4);
    return at + 5 + static_cast<uint32_t>(by);
}
template <class Reader>
Proof Prove(const Reader& read) {
    Proof p;
    const auto no = [&p](const char* what) {
        p.failed = what;
        return p;
    };
    const gamebuild::Build build = gamebuild::Current();
    if (!gamebuild::Known())
        return no("a bf3.exe the mod doesn't know");
    const auto in = [](const gamebuild::Rva& r) { return gamebuild::kImageBase + static_cast<uint32_t>(r); };
    const uint32_t mark = nametags::At(build, nametags::kPlayersAt), middle = nametags::At(build, nametags::kMiddleAt);
    if (!seatread::Prove(read, gamebuild::kImageBase, seatread::kLayout).ok)
        return no("which vehicle a player sits in");
    if (!mark || !Matches(read, mark + kSidesFrom, kSidesBytes))
        return no("a player's side");
    if (!Matches(read, mark + kWhoseFrom, kWhoseBytes))
        return no("a friend or an enemy");
    if (!Matches(read, Called(read, mark + kSquadCallFrom), kSquadBytes))
        return no("whose squad he is in");
    if (!Matches(read, Called(read, mark + kManCallFrom), kManBytes))
        return no("a player's man");
    if (!middle || !Matches(read, middle + kPlaceFrom, kPlaceBytes))
        return no("where a thing is");
    p.soldier = in(poseread::kSoldierVtable), p.physics = in(poseread::kPhysicsVtable);
    if (!poseread::TypeNamed(read, p.soldier, kSoldierType) || !Matches(read, Word(read, p.soldier + 4 * kLifeSlot), kLifeBytes))
        return no("a man and his life");
    if (!poseread::TypeNamed(read, p.physics, kPhysicsType))
        return no("a man's physics");
    p.squadWord = Word(read, mark + kSquadWordFrom);
    p.context = in(seatread::kClientGameContext);
    p.failed = nullptr;
    return p;
}

// ---- One look at the list ----
struct Mark {
    uint32_t thing = 0;   // the man or the vehicle
    float at[3] = {};     // in the world
    float nose[2] = {};   // the way he faces or it stands, level: x and z, a unit
    cabin::Blip::Kind kind = cabin::Blip::kFriend;
    bool vehicle = false;
};
struct List {
    Mark mark[kMostPlayers];
    int count = 0;
    uint32_t side = 0, squad = 0, vehicle = 0;  // the own player's; the vehicle he sits in
    bool squads = false;                        // the squads can be told
    float life = -1.0f;                         // what is left of the own vehicle's life, 0 to 1; -1: can't be told
    // For the log: the players there, and why some have no mark: no man, no life left, not in the world, no side, no front, not as a player is.
    int players = 0, manless = 0, dead = 0, away = 0, sideless = 0, frontless = 0, broken = 0;
};

inline bool Sound(const float* v, int n) {  // numbers, and such as a place in a level can be
    for (int i = 0; i < n; ++i)
        if (!(std::fabs(v[i]) < 1e6f))
            return false;
    return true;
}
inline bool Side(uint32_t s) { return s >= 1 && s <= 16; }

struct Player {
    uint32_t side = 0, man = 0, vehicle = 0, number = 0;
};
template <class Reader>
bool PlayerAt(const Reader& read, uint32_t at, Player& out) {
    uint32_t w[(kNumberAt - kSideAt) / 4 + 1];
    if (!at || !read(at + kSideAt, w, sizeof(w)))
        return false;
    const auto word = [&w](uint32_t from) { return w[(from - kSideAt) / 4]; };
    out.side = word(kSideAt), out.vehicle = word(kVehicleAt), out.number = word(kNumberAt);
    const uint32_t held = word(kManAt) ? Word(read, word(kManAt)) : 0;
    out.man = held > 4 ? held - 4 : 0;
    return true;
}
// The number of a player's squad, 0 none. part: how far into him the squad's part lies.
template <class Reader>
uint32_t SquadOf(const Reader& read, uint32_t player, uint32_t part) {
    const uint32_t table = part ? Word(read, player + part) : 0;
    return table && Matches(read, Word(read, table + 4 * kSquadNumberSlot), kSquadNumberBytes) ? Word(read, player + part + kSquadNumberAt) : 0;
}
// Where a thing of the game's is and which way its front points, level (its transform's rows: right, up, front, place).
template <class Reader>
bool PlaceOf(const Reader& read, uint32_t thing, float* at, float* nose, bool& front) {
    uint32_t flags = 0, from = 0;
    if (!read(thing + 0x08, &flags, 4) || !read(thing + 0x1C, &from, 4) || !from)
        return false;
    if (flags & 0x40000) {
        uint8_t which = 0;
        if (!read(from + 6, &which, 1))
            return false;
        from += 0x10 + 0x50u * which;
    }
    float m[16] = {};
    if (!read(from, m, sizeof(m)) || !Sound(m + 12, 3) || !Sound(m + 8, 3))
        return false;
    at[0] = m[12], at[1] = m[13], at[2] = m[14];
    const float level = std::sqrt(m[8] * m[8] + m[10] * m[10]);
    front = level > 0.2f && level < 1.1f;
    if (front)
        nose[0] = m[8] / level, nose[1] = m[10] / level;
    return true;
}
// What is left of a vehicle's life, 0 to 1, as the game reckons it for the bar beside a vehicle's mark: the least share of its parts.
template <class Reader>
bool LifeOf(const Reader& read, uint32_t vehicle, float& share) {
    const uint32_t table = vehicle ? Word(read, vehicle) : 0, its = table ? Word(read, table + 4 * kLifeSlot) : 0;
    if (!its || !Matches(read, its, kVehiclesLifeBytes) || !Matches(read, Called(read, its + 6), kPartsBytes))
        return false;
    const uint32_t parts = Word(read, vehicle + kPartsAt), from = parts ? Word(read, parts + kPartsFrom) : 0, to = parts ? Word(read, parts + kPartsTo) : 0;
    if (!from || to <= from || (to - from) / kPartBytes > 64)
        return false;
    bool any = false;
    float least = 1.0f;
    for (uint32_t at = from; at + kPartBytes <= to; at += kPartBytes) {
        uint32_t most = 0;
        float now = 0.0f, all = 0.0f;
        if (!read(at, &most, 4) || !read(at + 4, &now, 4) || !read(most, &all, 4) || !std::isfinite(now) || !std::isfinite(all))
            return false;
        if (all > 0.0f)
            least = std::min(least, now / all), any = true;
    }
    share = std::max(least, 0.0f);
    return any;
}

// The list as it is now. False: there is none (a menu, a load, no own player in it yet), and nothing in it.
template <class Reader>
bool Look(const Reader& read, const Proof& p, seatread::TypeCache& types, List& out) {
    out = List{};
    const uint32_t context = p.failed ? 0 : Word(read, p.context), players = context ? Word(read, context + knifebones::kManagerAt) : 0;
    if (!players)
        return false;
    const uint32_t most = Word(read, players + knifebones::kManagerMostAt), table = Word(read, players + knifebones::kManagerTableAt),
                   own = Word(read, players + seatread::kLocalPlayer);
    uint32_t slot[kMostPlayers];
    Player me;
    if (!own || !table || most < 1 || most > kMostPlayers || !read(table, slot, 4 * most) || !PlayerAt(read, own, me) || me.number >= most ||
        slot[me.number] != own || !Side(me.side))
        return false;
    const char* const kVehicle = seatread::kLayout.vehicleType.value;
    uint32_t part = Word(read, p.squadWord);
    if (part < 4 || part > 0x4000 || part % 4)
        part = 0;
    out.squads = part && Matches(read, Word(read, Word(read, own + part) + 4 * kSquadNumberSlot), kSquadNumberBytes);
    out.side = me.side, out.squad = out.squads ? SquadOf(read, own, part) : 0;
    out.vehicle = me.vehicle && seatread::Named(read, types, Word(read, me.vehicle), kVehicle) ? me.vehicle : 0;
    if (float life = 0.0f; out.vehicle && LifeOf(read, out.vehicle, life))
        out.life = life;

    for (uint32_t i = 0; i < most; ++i) {
        if (!slot[i] || slot[i] == own)
            continue;
        ++out.players;
        Player him;
        if (!PlayerAt(read, slot[i], him) || him.number != i) {
            ++out.broken;
            continue;
        }
        if (!him.man) {
            ++out.manless;
            continue;
        }
        uint32_t man[kMansSideAt / 4 + 1];
        if (!read(him.man, man, sizeof(man)) || man[0] != p.soldier) {
            ++out.broken;
            continue;
        }
        float life = 0.0f;
        std::memcpy(&life, &man[kLifeAt / 4], 4);
        const uint32_t side = man[kMansSideAt / 4];
        if (!(life > 0.0f) || !std::isfinite(life)) {
            ++out.dead;
            continue;
        }
        if (!Side(side)) {
            ++out.sideless;
            continue;
        }
        Mark m;
        m.kind = side != me.side ? cabin::Blip::kEnemy : out.squad && SquadOf(read, slot[i], part) == out.squad ? cabin::Blip::kSquad : cabin::Blip::kFriend;
        bool front = false;
        if (him.vehicle && seatread::Named(read, types, Word(read, him.vehicle), kVehicle)) {
            if (him.vehicle == out.vehicle)
                continue;  // (in the own tank with the player)
            Mark* const first = std::find_if(out.mark, out.mark + out.count, [&](const Mark& o) { return o.thing == him.vehicle; });
            if (first != out.mark + out.count) {  // one mark for a whole crew
                if (m.kind == cabin::Blip::kSquad && first->kind == cabin::Blip::kFriend)
                    first->kind = cabin::Blip::kSquad;
                continue;
            }
            m.thing = him.vehicle, m.vehicle = true;
            if (!PlaceOf(read, him.vehicle, m.at, m.nose, front)) {
                ++out.broken;
                continue;
            }
        } else {
            knifehit::Man body;
            m.thing = him.man;
            if (!knifehit::ReadPhysics(read, Word(read, him.man + poseread::kSoldierPhysics), p.physics, body) || !Sound(body.at, 3)) {
                ++out.broken;
                continue;
            }
            if (!body.live) {
                ++out.away;
                continue;
            }
            std::copy_n(body.at, 3, m.at);
            m.nose[0] = body.forward[0], m.nose[1] = body.forward[2], front = body.faced;
        }
        if (!front) {
            ++out.frontless;
            continue;
        }
        out.mark[out.count++] = m;
    }
    return true;
}

// ---- As the own tank has them ----
// Further off than this a mark says nothing: past the map's edge it only shows the way there, and that is worth something for a tank's gun, not for a man.
constexpr float kFarthestVehicle = 1200.0f, kFarthestMan = 450.0f;

// The marks as seen from `own` (a place in the world) with `ahead` straight ahead (its level part counts). At most `most`: the vehicles before the men, the
// squad before all other men, the nearer before the further. How many.
inline int Turned(const List& list, const float* own, const float* ahead, cabin::Blip* out, int most) {
    float to[2] = {ahead[0], ahead[2]};
    const float level = std::sqrt(to[0] * to[0] + to[1] * to[1]);
    if (!Sound(own, 3) || !Sound(ahead, 3) || !(level > 0.05f) || most <= 0)
        return 0;
    to[0] /= level, to[1] /= level;
    struct Which {
        float order;
        int mark;
    } which[kMostPlayers];
    int count = 0;
    for (int i = 0; i < list.count; ++i) {
        const Mark& m = list.mark[i];
        const float x = m.at[0] - own[0], z = m.at[2] - own[2], away = std::sqrt(x * x + z * z);
        if (away <= (m.vehicle ? kFarthestVehicle : kFarthestMan))
            which[count++] = {away + (m.vehicle ? 0.0f : m.kind == cabin::Blip::kSquad ? 1e4f : 2e4f), i};
    }
    std::sort(which, which + count, [](const Which& a, const Which& b) { return a.order < b.order; });
    count = std::min(count, most);
    for (int i = 0; i < count; ++i) {
        const Mark& m = list.mark[which[i].mark];
        const float x = m.at[0] - own[0], z = m.at[2] - own[2];
        cabin::Blip b;
        // (The game's world is right-handed with y up: right of a way (x, z) is (-z, x).)
        b.right = z * to[0] - x * to[1], b.ahead = x * to[0] + z * to[1];
        b.heading = std::atan2(m.nose[1] * to[0] - m.nose[0] * to[1], m.nose[0] * to[0] + m.nose[1] * to[1]);
        b.kind = m.kind, b.vehicle = m.vehicle;
        out[i] = b;
    }
    return count;
}

}  // namespace cabinmen
