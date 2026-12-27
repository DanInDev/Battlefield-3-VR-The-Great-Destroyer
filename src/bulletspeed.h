#pragma once
// Faster bullets (weapon.txt "bulletspeed F"; a player's ask on Discord 2026-11-26, the owner's "faster projectiles": every gun's, everyone's):
// each gun's bullets leave its muzzle F times as fast as the game has them (1.5 with no line), never past its round's real muzzle speed; "bulletspeed
// 1" is the game's own. A gun's speed is in its own firing data (its FiringFunctionData's shot: InitialSpeed.z at +0x88), which every soldier with
// that gun fires by: an enemy's bullets from a gun the player carries, or has carried, are as fast. ammo.cpp writes it for each gun in the
// soldier's slots (Update, twice a second, by the slot's name, its row in recoilguns.h); never a launcher, the grenade launcher, a grenade, a knife,
// a gadget or a scripted thing (no row of a bullet kind, or no entry here), nor a vehicle's or a mounted gun (never in the soldier's slots).
//
// The mark: a speed the mod wrote is its new speed's whole metres a second plus the game's own over 1024 (the M4A1's 580 m/s made 870 is
// 870 + 580/1024: exact in a float below 4096 m/s, and every game speed in kRounds a whole number). Whatever knows a gun by its speed (recoil's
// signature, recoilrun.cpp; the bullets' start and the scatter's scan, skin.cpp; the Mk11's own firing data, swayown.h through skin.cpp's SlotSway)
// reads the game's own back from it (Game), whatever factor wrote it, after a reload of the mod as well; a speed written is never made faster again.
// Pure, header only: ammo.cpp, recoilrun.cpp and skin.cpp; tools/bulletspeedtest.cpp checks it.

#include <cmath>
#include <cstring>

#include "recoil.h"
#include "recoilguns.h"
#include "togetherpolicy.h"

namespace bulletspeed {

constexpr float kDefault = 1.5f;  // no "bulletspeed" line in weapon.txt
constexpr float kMost = 3.0f;     // the most a line asks for ("bulletspeed 5" is 3)
// A game speed of a bullet's: a whole number of metres a second in this range (the campaign's slowest 300, buckshot; its fastest 650).
constexpr float kSlowest = 250.0f, kFastest = 1023.0f;
constexpr float kMark = 1024.0f;         // the game's own speed over this: the fraction of a speed the mod wrote
constexpr float kMostWritten = 4096.0f;  // (below it a float holds a whole number and 1024ths exactly)

// Where a gun's shot is in its FiringFunctionData (its ShotConfigData: InitialPosition, InitialDirection, InitialSpeed, each padded to 16 bytes, then
// its InheritWeaponSpeedAmount; recoilrun.cpp's kSpeedZ, swayown.h's kSpeedAt, skin.cpp's ClearRifleSpread's shot + 10 floats).
constexpr unsigned kShotAt = 0x60, kSpeedAt = 0x88;
constexpr int kShotFloats = 13, kSpeedFloat = 10;
static_assert(kShotAt + kSpeedFloat * 4 == kSpeedAt, "the speed is the shot's float 10");

// A gun's round: its row's name in recoilguns.h's table, its bullets' speed in the game (its row's own; a shotgun's flechettes 450, which the campaign's
// M1014 and Saiga 12K carry as well: skin.cpp's ClearRifleSpread finds both), and that round's muzzle speed from that gun in the real world, about
// (m/s, the usual load from the gun's own barrel). A gun the game already fires at its round's speed or faster stays as the game has it.
struct Round {
    const char* gun;
    float game, real;
};
inline constexpr Round kRounds[] = {
    // pistols
    {"M9", 380.0f, 380.0f},          // 9x19 from the M9's 4.9 in (the game's own already)
    {"M1911", 300.0f, 253.0f},       // .45 ACP 230 gr ball from 5 in (the game's faster)
    {"MP-443", 320.0f, 460.0f},      // 9x19 7N21 from the Grach
    {"Glock 18", 375.0f, 375.0f},    // 9x19 from 4.5 in (the game's own already)
    {".44 Magnum", 460.0f, 440.0f},  // .44 Magnum from 6.5 in (the game's faster)
    // submachine guns
    {"UMP-45", 320.0f, 285.0f},  // .45 ACP from 8 in (the game's faster)
    {"MP7", 390.0f, 735.0f},     // 4.6x30
    {"P90", 420.0f, 715.0f},     // 5.7x28
    {"PP-2000", 360.0f, 600.0f}, // 9x19 7N31
    {"PDW-R", 430.0f, 760.0f},   // 5.56 from a short barrel
    {"AS Val", 333.0f, 295.0f},  // 9x39, subsonic (the game's faster)
    // rifles
    {"AKS-74u", 440.0f, 735.0f},  // 5.45 from 8.1 in
    {"M4A1", 580.0f, 880.0f},     // 5.56 from 14.5 in
    {"SCAR-H", 420.0f, 790.0f},   // 7.62 NATO
    {"G36C", 500.0f, 750.0f},     // 5.56 from 9 in
    {"SG 553", 430.0f, 700.0f},   // 5.56 from 9 in
    {"M416", 600.0f, 880.0f},     // 5.56 from 14.5 in
    {"AK-74M", 600.0f, 900.0f},   // 5.45
    {"AN-94", 600.0f, 900.0f},    // 5.45
    {"AEK-971", 580.0f, 880.0f},  // 5.45
    {"KH2002", 650.0f, 900.0f},   // 5.56
    {"G3A3", 500.0f, 800.0f},     // 7.62 NATO
    {"F2000", 600.0f, 900.0f},    // 5.56
    {"M16A4", 650.0f, 945.0f},    // 5.56 from 20 in
    {"A-91", 420.0f, 860.0f},     // 5.56
    {"L85A2", 600.0f, 940.0f},    // 5.56 from 20.4 in (the game's speed read live on our server, bfvr.sync gundata, 2026-12-20)
    {"ACW-R", 500.0f, 880.0f},    // 5.56 from 14.5 in (the same)
    // machine guns
    {"RPK-74M", 600.0f, 960.0f},  // 5.45 from 23 in
    {"M240B", 610.0f, 850.0f},    // 7.62 NATO
    {"M249", 620.0f, 915.0f},     // 5.56
    {"PKP", 560.0f, 825.0f},      // 7.62x54R
    {"Type 88", 600.0f, 895.0f},  // 5.8x42
    {"M60E4", 560.0f, 850.0f},    // 7.62 NATO
    {"M27 IAR", 650.0f, 900.0f},  // 5.56 from 16.5 in
    // shotguns: 00 buckshot, and flechettes
    {"870 MCS", 300.0f, 400.0f},
    {"M1014", 300.0f, 400.0f},
    {"M1014", 450.0f, 500.0f},
    {"Saiga 12K", 300.0f, 400.0f},
    {"Saiga 12K", 450.0f, 500.0f},
    {"USAS-12", 300.0f, 400.0f},
    {"DAO-12", 300.0f, 400.0f},
    // marksman and sniper rifles
    {"Mk11 Mod 0", 550.0f, 790.0f},  // 7.62 NATO from 20 in
    {"M39 EMR", 570.0f, 835.0f},     // 7.62 NATO from 22 in
    {"SVD", 530.0f, 830.0f},         // 7.62x54R
    {"M82A3", 560.0f, 855.0f},       // .50 BMG from 20 in
    {"M40A5", 490.0f, 790.0f},       // 7.62 NATO from 25 in
    {"M40A5", 550.0f, 790.0f},       // the same with its silencer: Night Shift's, on the overwatch and off it
    {"M98B", 650.0f, 930.0f},        // .338 Lapua Magnum
    {"SV-98", 520.0f, 820.0f},       // 7.62x54R
    // multiplayer's alone (gunshipped.h; the game's speeds read live, bfvr.sync gundata, 2026-12-23)
    {"FAMAS", 630.0f, 930.0f},
    {"G53", 450.0f, 750.0f},
    {"L96", 540.0f, 850.0f},
    {"MG36", 550.0f, 900.0f},
    {"PP-19", 320.0f, 330.0f},
    {"QBB-95", 670.0f, 970.0f},
    {"QBU-88", 550.0f, 895.0f},
    {"QBZ-95B", 490.0f, 790.0f},
    {"MK3A1", 300.0f, 400.0f},
    {"M417", 450.0f, 790.0f},
    {"JNG-90", 560.0f, 850.0f},
    {"L86A2", 640.0f, 970.0f},
    {"LSAT", 620.0f, 920.0f},
    {"M5K", 380.0f, 375.0f},
    {"MTAR-21", 570.0f, 890.0f},
    {"SPAS-12", 300.0f, 400.0f},
    {"AUG A3", 670.0f, 930.0f},
    {"SCAR-L", 580.0f, 870.0f},
    {"SKS", 440.0f, 735.0f},
    {"93R", 380.0f, 375.0f},
    {"MP412 Rex", 370.0f, 430.0f},
};

// A kind that fires bullets: never a launcher (the M320, a rocket's, a missile's, the AT4) or none (grenades, knives, gadgets, scripted things).
inline bool BulletKind(recoil::Kind k) {
    using K = recoil::Kind;
    return k == K::kPistol || k == K::kSmg || k == K::kRifle || k == K::kMg || k == K::kShotgun || k == K::kMarksman || k == K::kBolt;
}

// The factor weapon.txt's "bulletspeed F" asks for, as used: 1 (the game's own) to kMost; below 1 ("bulletspeed 0") is 1, a number not read the default.
inline float Factor(float asked) {
    // The speed is the gun's data, shared by every soldier with that gun, and BF3 registers hits on the shooter's client: on a server, the game's own.
    if (!togetherpolicy::On(togetherpolicy::Feature::kBulletSpeed))
        return 1.0f;
    if (asked >= 1.0f)
        return asked < kMost ? asked : kMost;
    if (asked < 1.0f)
        return 1.0f;
    return kDefault;  // (a NaN)
}

// A whole number of metres a second that kRounds has as a game speed (the only ones ever marked).
inline bool RoundSpeed(float v) {
    if (!(v >= kSlowest && v <= kFastest) || v != std::floor(v))
        return false;
    for (const Round& r : kRounds)
        if (r.game == v)
            return true;
    return false;
}

// Whether v is a speed the mod wrote (the mark above), and the game's own it was made from: its fraction a game speed of kRounds' over 1024, its
// whole metres at least one faster and at most kMost times it.
inline bool Written(float v, float* game = nullptr) {
    if (!(v > kSlowest && v < kMostWritten))  // (a NaN too)
        return false;
    const float whole = std::floor(v);
    const float own = (v - whole) * kMark;  // (exact: v - whole is, and 1024 a power of two)
    if (!(whole >= own + 1.0f) || !(whole <= std::floor(own * kMost)) || !RoundSpeed(own))
        return false;
    if (game)
        *game = own;
    return true;
}

// The game's own speed of a speed read from a gun's shot: the one a speed the mod wrote was made from, or itself.
inline float Game(float v) {
    float own = 0.0f;
    return Written(v, &own) ? own : v;
}

// The speed to write for a gun's bullets at `game` m/s (the game's own) whose round's real muzzle speed is `real`: game times the factor, never past
// real, its whole metres marked with game; game itself where that is no faster by a whole metre a second (a factor of 1, a gun the game already fires
// at its round's speed or faster) or game isn't a speed kRounds has.
inline float Wanted(float game, float real, float factor) {
    if (!RoundSpeed(game))
        return game;
    float to = std::floor(game * Factor(factor));
    if (real < to)
        to = std::floor(real);
    if (!(to >= game + 1.0f))
        return game;
    return to + game / kMark;  // (exact: at most 3069 and 1023/1024)
}

// The round a slot's gun fires at that game speed: its row (recoilguns.h, by the slot's name) a bullet gun's, and kRounds' entry for that name and
// speed; nullptr for anything else (a launcher's, a grenade's, a gun at a speed not known: left as the game has it).
inline const Round* RoundOf(const recoilguns::Row* row, float game) {
    if (!row || !row->name || !BulletKind(row->kind))
        return nullptr;
    for (const Round& r : kRounds)
        if (r.game == game && std::strcmp(r.gun, row->name) == 0)
            return &r;
    return nullptr;
}

// What a gun's shot as read (kShotFloats from its FiringFunctionData's kShotAt) wants, the gun its slot's name says: its speed as wanted already, to be
// written (to), or left alone: not a bullet's shot straight along the gun (its way (0 0 1), its speed along it alone, none of the gun's own speed taken
// on: never a rocket's, whose way is tilted), or not a round kRounds knows for that gun. Its start isn't looked at (the game's none, or the bullets'
// start skin.cpp writes there each frame).
enum class What { kAsWanted, kWrite, kNotShot, kNotKnown };
struct Look {
    What what = What::kNotShot;
    float now = 0.0f, game = 0.0f, to = 0.0f;  // the speed as read, the game's own, as wanted
    const Round* round = nullptr;
};
inline Look Decide(const recoilguns::Row* row, const float shot[kShotFloats], float factor) {
    Look l;
    l.now = shot[kSpeedFloat];
    l.game = Game(l.now);
    if (!(shot[4] == 0.0f && shot[5] == 0.0f && shot[6] == 1.0f && shot[8] == 0.0f && shot[9] == 0.0f && shot[12] == 0.0f))
        return l;
    l.round = RoundOf(row, l.game);
    if (!l.round) {
        l.what = What::kNotKnown;
        return l;
    }
    l.to = Wanted(l.game, l.round->real, factor);
    l.what = l.to == l.now ? What::kAsWanted : What::kWrite;
    return l;
}

}  // namespace bulletspeed
