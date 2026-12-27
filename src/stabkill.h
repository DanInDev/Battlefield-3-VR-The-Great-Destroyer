#pragma once
// The knife's point into an enemy kills him at once, from any side (the owner, 2026-12-22: "if the player can sort of penetrate the knife into the enemy,
// it's an instant kill"): how he dies and who may be killed. knifestab.h says when the point is in; stabkillrun.cpp runs both. weapon.txt "knifestab".
//
// How. The game has one way in for damage to anything living, 0x00A74EC0 (thiscall on the man, (DamageInfo*, DamageGiver*), ret 8): its listeners are
// asked (the missions' scripts among them), his health read (slot 53), his take-damage called (slot 66 0x00AC1A30: his health module's slot 0 0x008186F0,
// its state's slot 28 0x0081E260), the listeners told. The game's own takedown kills through it (0x00816F60, from its scene's update 0x00823AA5): damage =
// his health + the melee's KillDamage (100), the flag 8, the attacker's player as the giver, the giver's type 5. This makes the same call, on the same
// thread (the server's: pickups.cpp's interaction hook): his own death, ragdoll and voice, the kill the player's, the scripts told, all the game's. The
// call has no scene, no Fire, no aim, and writes nothing of the game's data (the Fire stabkillrun.cpp presses beside it for the blood has the knife's shot
// let go sooner, knifereact.cpp's HitFast: that one number of the game's, given back 0.6 s later; never with weapon.txt "knifefast 0").
//   One field isn't as the player's own takedown has it: the giver's +0x10, the data of the weapon he did it with (set at 0x008170E0 through 0x00A58780),
//   is left 0, as it is in a takedown the computer's soldiers do (begun with none: 0x00C62AF5, 0x00C690CC) and in most of the 33 givers the game makes
//   (three places call its setter). So the kill may be booked as one with no weapon (0x0081C6FC); every reader of it looked at takes the 0.
//   The flag 8 (DamageInfo +0x58): neither the takedown's lock on a man in a scene (0x0081872C) nor the damage's modifiers (0x00703DA8) apply. It does not
//   get past immortality: an immortal man takes no damage but from a giver of type 1 (0x0081871D). NEVER type 1 here.
//   Positive damage goes through in the call itself (0x0081E278: only healing waits), so his health read after it says whether he died.
//
// Who. An enemy on foot, alive, not kept alive by his mission: his side known and not the player's own (soldier +0xA4 against +0xA4; a neutral's is 0: the
// civilians', DefaultTeam TeamNeutral in Characters/Soldiers/CivilianExtra); not Immortal, not FakeImmortal (his health module's state's bytes +0x18 and
// +0x19, +0x1A: the soldier's data's own, set by the missions' scripts too; both True on every civilian); his state one of the living three (slot 28 is
// 0x0081E260 in those and in no other); armed (his weapons, +0x4EC, slots from +0x40: a prisoner has none; a guess: "knifestabunarmed 1" lets him through).
//
// Every address is a VA in bf3_mem.exe (bf3.exe 1.6.0.0, not relocated) and, in gamebuild1210_stabkill.h, the 2026-12-10 update's; borne out before
// anything is called (Prove: each piece of code by its FNV-1a 64, the slots it goes through). One not as read: no stab ever kills, said once.
// Pure, header only: memory through the caller's reader; tools/stabkilltest.cpp (made-up memory; both bf3_mem images).

#include <cmath>
#include <cstdint>
#include <cstring>

namespace stabkill {

constexpr bool kOnByDefault = true;  // no "knifestab" line (the owner asked for it by name, 2026-12-22)

struct Addr {
    uint32_t soldierVt = 0x020E1268;  // ServerSoldierEntity
    uint32_t moduleVt = 0x020B46C0;   // its health module
    uint32_t entities = 0x022B8EE4;   // the server's soldiers, kEntitySlots of them
    uint32_t damage = 0x00A74EC0;     // the damage's way in
    uint32_t giverMake = 0x00A62D80, giverPlayer = 0x00A66020, giverEnd = 0x00A5F730;
    uint32_t health = 0x00A71B40, take = 0x00AC1A30, setTeam = 0x00AB7DA0;  // the soldier's slots 53, 66 and 72
    uint32_t give = 0x008186F0;       // the module's slot 0
    uint32_t stateTake = 0x0081E260;  // the living states' slot 28
};
struct CodeRow {
    uint32_t at, size;
    uint64_t fnv;
    const char* what;
};
constexpr CodeRow kCode[] = {
    {0x00A74EC0, 85, 0xBB2B1A31A095CF4Eull, "the damage's way in"},
    {0x00A74690, 76, 0x528AC1828F9D7596ull, "its listeners asked"},
    {0x00A746E0, 68, 0x9DEC169409B9238Cull, "its listeners told"},
    {0x00A62D80, 37, 0xDB5D00BCB37736BFull, "the damage giver's making"},
    {0x00A66020, 238, 0x9271CCB1F0309234ull, "the damage giver's player"},
    {0x00A5F730, 227, 0x410AC7E62AEFBAEFull, "the damage giver's end"},
    {0x00AC1A30, 117, 0x3463AEFFD0F1F9EBull, "the soldier's take-damage (slot 66)"},
    {0x008186F0, 479, 0x15A839E9ABE3277Dull, "his health module's (slot 0: friendly fire, immortality)"},
    {0x0081E260, 119, 0xB46CF8A6BB8AC156ull, "a living state's take-damage (slot 28)"},
    {0x0081C1C0, 373, 0xF5B85CE3E8D1355Full, "the state's damage taken"},
    {0x00703D10, 364, 0xBF5482D8566401E1ull, "the health left by it"},
    {0x00A99AC0, 26, 0xCA6653AC51B3F8AFull, "a player's soldier (+0x3D8)"},
    {0x00814710, 48, 0x22450839A045E11Bull, "whether he's immortal (soldier +0x544, the state's bytes)"},
    {0x006F84E0, 25, 0xBC706EA2841DFD14ull, "a state's Immortal"},
    {0x006F8500, 6, 0xE1C8AC73C7C1177Cull, "a state's FakeImmortal"},
};
struct Table {
    const CodeRow* code;
    int codes;
};
inline Table GameTable() {
    return {kCode, static_cast<int>(sizeof(kCode) / sizeof(kCode[0]))};
}

constexpr uint32_t kImageBase = 0x00400000;
constexpr int kEntitySlots = 256;
constexpr int kHealthSlot = 53, kTakeSlot = 66, kTeamSlot = 72, kGiveSlot = 0, kStateTakeSlot = 28;
// The soldier's.
constexpr uint32_t kHealthAt = 0x20, kTeamAt = 0xA4, kPlayerAt = 0x108, kNoTakeAt = 0x4CC, kModuleAt = 0x4E8, kWeaponsAt = 0x4EC, kMortalAt = 0x544;
constexpr uint32_t kWeaponSlotsAt = 0x40;
constexpr int kWeaponSlots = 10;
// The server's player's: his soldier, three times over (read in the running game on 2026-12-22: the same three in five of five, the player's, two comrades' and
// an enemy's). +0x3D8 is the CLIENT's player's; the server's has 0 there, and asked for it every man was refused as kOwnUnknown.
constexpr uint32_t kPlayerSoldierAt[] = {0x3C4, 0x3C8, 0x3E8};
constexpr uint32_t kModuleStateAt = 0x3E8, kModuleSoldierAt = 0x4B4;  // the health module's: its state now, whose it is
constexpr uint32_t kStateImmortalAt = 0x18, kStateSoldierAt = 0x20;   // the state's: Immortal in two bytes, FakeImmortal in the third; whose it is

inline uint64_t Fnv(const uint8_t* bytes, size_t size) {
    uint64_t h = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < size; ++i)
        h = (h ^ bytes[i]) * 0x100000001B3ull;
    return h;
}

}  // namespace stabkill

#include "gamebuild1210_stabkill.h"

namespace stabkill {

template <class Reader>
uint32_t Word(const Reader& read, uint32_t at) {
    uint32_t v = 0;
    return at >= 0x10000 && read(at, &v, 4) ? v : 0;
}

// The first thing that isn't as read, or null: every piece of code, then the slots the call goes through.
template <class Reader>
const char* NotAsRead(const Reader& read, const Addr& a, const Table& t) {
    uint8_t bytes[512];
    for (int i = 0; i < t.codes; ++i) {
        const CodeRow& c = t.code[i];
        if (c.size > sizeof(bytes) || !read(c.at, bytes, c.size) || Fnv(bytes, c.size) != c.fnv)
            return c.what;
    }
    const auto slot = [&](uint32_t vtable, int n) { return Word(read, vtable + 4u * static_cast<uint32_t>(n)); };
    if (slot(a.soldierVt, kHealthSlot) != a.health || slot(a.soldierVt, kTakeSlot) != a.take || slot(a.soldierVt, kTeamSlot) != a.setTeam)
        return "a soldier's slots";
    if (slot(a.moduleVt, kGiveSlot) != a.give)
        return "his health module's slot 0";
    return nullptr;
}

// ---------------------------------------------------------------------- who ----------------------------------------------------------------------
enum class Why : uint8_t {
    kNone,         // he may be killed
    kOwnUnknown,   // the player's own soldier, player or side not read
    kGone,         // not a soldier any more, or gone from the server's table
    kSelf,
    kDead,
    kSideUnknown,  // neutral, or not read
    kFriend,
    kNoDamage,     // the game takes no damage for him now (+0x4CC)
    kNotRead,      // his health module or its state not as read
    kImmortal,
    kKeptAlive,    // FakeImmortal: his health never let under a little
    kUnarmed,
};
inline const char* WhyWord(Why w) {
    switch (w) {
    case Why::kOwnUnknown: return "your own soldier or side isn't known now";
    case Why::kGone: return "he isn't one of the server's soldiers now";
    case Why::kSelf: return "your own soldier";
    case Why::kDead: return "he's dead already, or no longer in a living state";
    case Why::kSideUnknown: return "his side isn't known (a neutral: a civilian)";
    case Why::kFriend: return "he's on your side";
    case Why::kNoDamage: return "the game takes no damage for him now";
    case Why::kNotRead: return "his health isn't kept as read";
    case Why::kImmortal: return "his mission has him immortal";
    case Why::kKeptAlive: return "his mission keeps him alive (FakeImmortal)";
    case Why::kUnarmed: return "he carries no weapon (a prisoner or a civilian; weapon.txt knifestabunarmed 1 lets it through)";
    default: return "";
    }
}
struct Who {
    uint32_t victim = 0, own = 0, ownPlayer = 0, victimPlayer = 0, module = 0, state = 0;
    int team = -1, ownTeam = -1;
    float health = 0.0f;
    uint8_t immortal = 0, immortal2 = 0, fake = 0, mortal = 0, noTake = 0;  // (state +0x18, +0x19, +0x1A; soldier +0x544, +0x4CC)
    bool living = false;  // his state one of the living three
    int weapons = 0;
};

// Everything read of him, then the first thing against it.
template <class Reader>
Why Judge(const Reader& read, const Addr& a, uint32_t own, uint32_t victim, bool unarmedToo, Who& w) {
    w = Who{};
    w.victim = victim, w.own = own;
    const auto byte = [&](uint32_t at) {
        uint8_t v = 0xFF;
        return read(at, &v, 1) ? v : static_cast<uint8_t>(0xFF);
    };
    if (!victim || Word(read, victim) != a.soldierVt)
        return Why::kGone;
    uint32_t slots[kEntitySlots] = {};
    bool listed = false;
    if (read(a.entities, slots, sizeof(slots)))
        for (const uint32_t e : slots)
            listed = listed || e == victim;
    if (!listed)
        return Why::kGone;
    const uint32_t team = Word(read, victim + kTeamAt);
    w.team = team <= 16 ? static_cast<int>(team) : -1;
    w.victimPlayer = Word(read, victim + kPlayerAt);
    if (!read(victim + kHealthAt, &w.health, 4) || !std::isfinite(w.health))
        w.health = 0.0f;
    w.noTake = byte(victim + kNoTakeAt), w.mortal = byte(victim + kMortalAt);
    w.module = Word(read, victim + kModuleAt);
    const bool moduleOk = w.module && Word(read, w.module) == a.moduleVt && Word(read, w.module + kModuleSoldierAt) == victim;
    w.state = moduleOk ? Word(read, w.module + kModuleStateAt) : 0;
    const uint32_t stateVt = w.state ? Word(read, w.state) : 0;
    const bool stateOk = stateVt && Word(read, w.state + kStateSoldierAt) == victim;
    w.living = stateOk && Word(read, stateVt + 4u * kStateTakeSlot) == a.stateTake;
    if (stateOk)
        w.immortal = byte(w.state + kStateImmortalAt), w.immortal2 = byte(w.state + kStateImmortalAt + 1), w.fake = byte(w.state + kStateImmortalAt + 2);
    if (const uint32_t weapons = Word(read, victim + kWeaponsAt)) {
        uint32_t held[kWeaponSlots] = {};
        if (read(weapons + kWeaponSlotsAt, held, sizeof(held)))
            for (const uint32_t h : held)
                w.weapons += h > 0x10000;
    }
    if (victim == own)
        return Why::kSelf;
    if (!own || Word(read, own) != a.soldierVt)
        return Why::kOwnUnknown;
    w.ownPlayer = Word(read, own + kPlayerAt);
    const uint32_t ownTeam = Word(read, own + kTeamAt);
    w.ownTeam = ownTeam <= 16 ? static_cast<int>(ownTeam) : -1;
    bool his = false;
    for (const uint32_t at : kPlayerSoldierAt)
        his = his || (w.ownPlayer && Word(read, w.ownPlayer + at) == own);
    if (!his || w.ownTeam < 1)
        return Why::kOwnUnknown;
    if (w.team < 1)
        return Why::kSideUnknown;
    if (w.team == w.ownTeam)
        return Why::kFriend;
    if (!moduleOk || !stateOk)
        return Why::kNotRead;
    if (!(w.health > 0.0f) || !w.living)
        return Why::kDead;
    if (w.noTake)
        return Why::kNoDamage;
    // (The game's own order, 0x00814710: a soldier with +0x544 set is never Immortal; FakeImmortal, 0x00814730, doesn't look at it.)
    if (!w.mortal && (w.immortal || w.immortal2))
        return Why::kImmortal;
    if (w.fake)
        return Why::kKeptAlive;
    if (!w.weapons && !unarmedToo)
        return Why::kUnarmed;
    return Why::kNone;
}

// ------------------------------------------------------------------- the call's blocks -------------------------------------------------------------------
constexpr float kKillDamage = 100.0f;  // the takedown's own over his health (MeleeEntityCommonData +0x54)
constexpr uint8_t kFlags = 0x08;
constexpr uint32_t kGiverType = 5;     // the takedown's own. Never 1: it gets past immortality
struct alignas(16) DamageInfo {
    float at[4];       // +0x00 where the point went in
    float way[4];      // +0x10 the blade's way, one long
    float zero[8];     // +0x20
    float damage;      // +0x40
    uint32_t zero2[4]; // +0x44
    int32_t none;      // +0x54 -1
    uint8_t flags;     // +0x58
    uint8_t part;      // +0x59 0xFF
    uint8_t zero3[6];  // +0x5A
};
static_assert(sizeof(DamageInfo) == 0x60 && offsetof(DamageInfo, damage) == 0x40 && offsetof(DamageInfo, none) == 0x54 && offsetof(DamageInfo, flags) == 0x58 &&
              offsetof(DamageInfo, part) == 0x59);
struct DamageGiver {
    uint32_t word[10];  // (+0x10, the weapon's data: left 0, see the top)
    uint32_t type;     // +0x28
};
static_assert(sizeof(DamageGiver) == 0x2C && offsetof(DamageGiver, type) == 0x28);
inline void Fill(DamageInfo& d, const float* at, const float* way, float health) {
    std::memset(&d, 0, sizeof(d));
    float n = 0.0f;
    for (int i = 0; i < 3; ++i)
        n += way[i] * way[i];
    n = std::sqrt(n);
    const bool good = std::isfinite(n) && n > 1e-4f;
    for (int i = 0; i < 3; ++i) {
        d.at[i] = at[i];
        d.way[i] = good ? way[i] / n : i == 1 ? -1.0f : 0.0f;  // (the takedown's own: straight down)
    }
    d.damage = health + kKillDamage;
    d.none = -1;
    d.flags = kFlags;
    d.part = 0xFF;
}

// ------------------------------------------------------------------- a kill asked for -------------------------------------------------------------------
// From the frame's thread to the server's: made within kStaleMs of being asked, for the soldier the player had then, or never.
constexpr uint64_t kStaleMs = 250;
struct Request {
    uint32_t serial = 0;    // 0 none
    uint32_t victim = 0;
    unsigned life = 0;      // god::SoldierSerial() as it was asked
    uint64_t at = 0;
    float point[3] = {}, way[3] = {};
};
inline bool Fresh(const Request& r, uint64_t now, unsigned life) {
    return r.serial && now >= r.at && now - r.at <= kStaleMs && life == r.life;
}

}  // namespace stabkill
