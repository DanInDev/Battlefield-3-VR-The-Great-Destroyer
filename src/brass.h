#pragma once
// The brass of the gun in the hands, heard where it lands (weapon.txt "casingclink 0/1 [volume]", on without a line): each round fired throws a casing that
// isn't drawn, out of the drawn gun's own port along the game's own throw (casings::ShotStart), with the gun's own speed there; it falls as anything does,
// through the game's own world by its own rays, a stretch of its way at a time and asked ahead, so where and when it lands is known before it's due. Its
// first touch plays the game's own recording of a casing landing on that ground, a hop on hard ground a much quieter one. Which rounds sound, how loud and
// which take: below, all pure (tools/brasstest.cpp); the game's side is brassrun.cpp. Every sound is the game's own (tools/gamesounds.cpp's brass_*).
// docs/research/casings.md. The user, 2026-12-22: "is there clinging sounds of bullet casings dropping on the floor".

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "floornames.h"

namespace brass {

constexpr bool kOnByDefault = true;  // "casingclink" without a line
// How loud without a number. Recorded in the game on 2026-12-22 at 1 (Comrades' garage, the UMP-45): the mod's casings land at -58 to -65 dBA, the game's
// own beside them at -50 to -56, the player's steps at -39 to -50, the shots at -24 to -28: well under his footsteps, as the owner asked ("make sure
// those casings hitting the floor isn't too loud"). (0.4 stood here for half an hour: the -42 dBA it went by was the game's own casing, found by its wave
// at speed 1, where the mod never plays one.)
constexpr float kVolume = 1.0f;

// ---------------------------------------------------------------- the words
struct Values {
    bool on = kOnByDefault;
    float volume = kVolume;  // "casingclink 1 0.7"
    bool log = false;     // "casingclinklog 1": each landing, a line
    struct Named {        // "casingground 22 marble": that physics material of the game's sounds as that ground, over the table below
        int physics = -1;
        int ground = 0;
    } named[48];
    int namedCount = 0;
};

// The grounds, by how a casing sounds on them.
enum Ground : int { kDirt, kGravel, kGrass, kSand, kSnow, kCarpet, kPavement, kConcrete, kHard, kTiles, kMarble, kWood, kMetal, kWater, kGrounds };
constexpr const char* kGroundNames[kGrounds] = {"dirt", "gravel", "grass", "sand",   "snow", "carpet", "pavement",
                                                "concrete", "hard", "tiles", "marble", "wood", "metal",  "water"};

inline bool Word(const char* line, const char* word, const char** rest = nullptr) {
    while (*line == ' ' || *line == '\t')
        ++line;
    const size_t n = std::strlen(word);
    if (std::strncmp(line, word, n) != 0 || (line[n] && !std::strchr(" \t\r\n", line[n])))
        return false;
    if (rest)
        *rest = line + n;
    return true;
}
// One of these words' lines, for the reader's chain to pass over.
inline bool Taken(const char* line) {
    for (const char* word : {"casingclink", "casingclinklog", "casingground", "casingsmesh", "casingspasses", "casingsanycontext", "casingslog", "casingsspeed", "casingsspin"})
        if (Word(line, word))
            return true;
    return false;  // ("casings" itself is the reader's own, for effects.cpp)
}
// The whole file's text ("" none).
inline Values Read(const char* text) {
    Values v;
    for (const char* at = text ? text : ""; *at;) {
        char line[96] = {};
        const char* end = std::strchr(at, '\n');
        const size_t length = end ? static_cast<size_t>(end - at) : std::strlen(at);
        std::memcpy(line, at, std::min(length, sizeof(line) - 1));
        const char* rest = nullptr;
        int n = 0;
        float x = 0.0f;
        char name[16] = {};
        if (Word(line, "casingclinklog", &rest))
            v.log = std::atoi(rest) != 0;
        else if (Word(line, "casingclink", &rest)) {
            const int got = sscanf_s(rest, "%d %f", &n, &x);
            if (got >= 1)
                v.on = n != 0;
            if (got == 2 && std::isfinite(x))
                v.volume = std::clamp(x, 0.0f, 3.0f);
        } else if (Word(line, "casingground", &rest) && sscanf_s(rest, "%d %15s", &n, name, static_cast<unsigned>(sizeof(name))) == 2 && n >= 0 &&
                   v.namedCount < static_cast<int>(std::size(v.named))) {
            const char* known = std::strcmp(name, "tarmac") == 0 ? "pavement" : std::strcmp(name, "earth") == 0 ? "dirt" : name;
            for (int g = 0; g < kGrounds; ++g)
                if (std::strcmp(known, kGroundNames[g]) == 0)
                    v.named[v.namedCount++] = {n, g};
        }
        if (!end)
            break;
        at = end + 1;
    }
    return v;
}

// ---------------------------------------------------------------- the guns
enum Kind : int { kNone = -1, k9, k545, k556, k762, k50, kHull, kKinds };
constexpr const char* kKindNames[kKinds] = {"9 mm", "5.45", "5.56", "7.62", ".50", "a shotgun hull"};
// A gun by the name the mod knows it by (recoilguns::Row): what it throws, and whose throw (casings::EmitterFor): its own where the mod holds that gun, the
// likest one's where it doesn't yet; its port on the frame bone where that isn't the emitter's.
struct Gun {
    const char* name;
    Kind kind;
    const char* thrower;
    bool ownPort;
    float port[3];
};
// None: the 870 (its hull is thrown at the pump, with its own landing: hands.cpp), the bolt guns (their bolt's round likewise), the revolvers and the DAO-12
// (they keep theirs), every launcher.
inline constexpr Gun kGuns[] = {
    {"M9", k9, "m9"},           {"MP-443", k9, "m9"},      {"Glock 18", k9, "m9"},      {"UMP-45", k9, "ump45"},     {"MP7", k9, "mp7"},
    {"P90", k9, "p90"},         {"PP-2000", k9, "mp7"},    {"PDW-R", k556, "m416"},     {"AS Val", k545, "asval"},   {"AKS-74u", k545, "aks74u"},
    {"M4A1", k556, "m4a1"},     {"SCAR-H", k762, "scarh"}, {"G36C", k556, "g36c"},      {"SG 553", k556, "sg553"},   {"M416", k556, "m416"},
    {"AK-74M", k545, "ak74"},   {"AN-94", k545, "an94"},   {"AEK-971", k545, "aek971"}, {"KH2002", k556, "kh2002"},  {"G3A3", k762, "g3a3"},
    {"F2000", k556, "f2000"},   {"M16A4", k556, "m16a4"},  {"A-91", k556, "f2000"},     {"RPK-74M", k545, "rpk"},    {"M240B", k762, "m240"},
    {"M249", k556, "m249"},     {"PKP", k762, "pkp"},      {"Type 88", k545, "m249"},   {"M60E4", k762, "scarh"},    {"M27 IAR", k556, "m416"},
    {"Mk11 Mod 0", k762, "mk11"}, {"M39 EMR", k762, "g3a3"}, {"SVD", k762, "g3a3"},     {"M82A3", k50, "g3a3"},
    {"M1014", kHull, "g3a3", true, {-0.017f, 0.110f, 0.48f}},
    {"Saiga 12K", kHull, "ak74"}, {"USAS-12", kHull, "g3a3"},
    // Multiplayer's, this fork's, each thrown from its own port (casings.cpp):
    {"L85A2", k556, "l85a2"}, {"ACW-R", k556, "acr"}, {"FAMAS", k556, "famas"}, {"G53", k556, "g53"},
    {"MG36", k556, "mg36"}, {"PP-19", k9, "pp19"}, {"QBB-95", k556, "qbb"}, {"QBU-88", k556, "qbu"},
    {"QBZ-95B", k556, "qbz"}, {"M417", k762, "m417"}, {"L86A2", k556, "l86"}, {"LSAT", k556, "lsat"},
    {"M5K", k9, "m5k"}, {"MTAR-21", k556, "mtar21"}, {"AUG A3", k556, "aug"}, {"SCAR-L", k556, "scarl"},
    {"SKS", k762, "sks"}, {"93R", k9, "m93r"},
};
inline const Gun* GunNamed(const char* name) {
    if (name)
        for (const Gun& g : kGuns)
            if (std::strcmp(g.name, name) == 0)
                return &g;
    return nullptr;
}

// ---------------------------------------------------------------- the grounds
// What a ray met (ground::What, by number, so this stays pure: brassrun.cpp's static_asserts hold them).
constexpr int kWhatTerrain = 1, kWhatStatic = 2, kWhatGroup = 3, kWhatMoving = 4, kWhatBreakable = 5, kWhatWater = 6;
// The game's physics materials, one numbering for all its levels, by each level's material grid: the material's sound id (the soldier's steps and what is dropped
// go by it) and the knife's impact on it (docs/research/casings.md). -1: none of these.
inline int GroundOfPhysics(int physics) {
    switch (physics) {
    case 2: case 8: case 14: case 22: case 23: case 67: case 161: return kConcrete;  // (tiles, stone and marble among them: the game keeps them one)
    case 9: case 142: return kHard;
    case 10: return kTiles;  // glass
    case 17: case 120: case 140: return kPavement;  // tarmac, and it wet
    case 13: case 89: return kWood;
    case 3: case 4: case 90: case 95: case 97: case 98: case 99: case 117: return kMetal;
    case 11: case 138: return kGravel;
    case 12: case 126: return kSand;
    case 16: case 20: case 21: case 103: case 136: return kGrass;
    case 15: case 93: case 94: case 118: return kCarpet;  // cloth, foliage
    case 18: return kWater;
    case 19: return kDirt;
    default: return -1;
    }
}
// The ground of the very thing a casing lands on: as "casingground" names its physics material, else by the table, else by what kind of thing it is: the
// terrain dirt, buildings and what stands hard, what drives or moves metal, what breaks wood, water water.
// floor: what the mesh there is by its name (floornames.h): marble or tiles, which the game's own materials keep with the concrete. "casingground" stands over it.
inline Ground GroundOf(const Values& v, int what, int physics, int floor = 0) {
    if (physics >= 0)
        for (int i = v.namedCount; i-- > 0;)
            if (v.named[i].physics == physics)
                return static_cast<Ground>(v.named[i].ground);
    if (what == kWhatWater)
        return kWater;
    const int g = GroundOfPhysics(physics);
    if (floor && (g == kConcrete || g == kHard || (g < 0 && (what == kWhatStatic || what == kWhatGroup))))
        return floor == floornames::kMarble ? kMarble : kTiles;
    if (g >= 0)
        return static_cast<Ground>(g);
    switch (what) {
    case kWhatTerrain: return kDirt;
    case kWhatMoving: return kMetal;
    case kWhatBreakable: return kWood;
    default: return kHard;
    }
}

// What the ray up from the head met is a roof, a room's sound under it: anything but a tree's leaves (or cloth).
constexpr float kRoof = 25.0f;  // m up: a bank's hall, a station's
inline bool RoofOf(bool hit, int physics) { return hit && GroundOfPhysics(physics) != kCarpet; }

// How a casing sounds on it, from the game's own recordings alone, told apart by which take, how long it rings, its pitch and its level (the user,
// 2026-12-22: "make sure it equates to whatever ground we're on, whether it's hard floor, pavement, marble, tiles, concrete or grassy terrain and dirt").
enum Set : int { kRing, kDry, kTar, kOutdoor, kHullIn, kHullOut, kBigOut, kSets };
struct Takes {
    const char* clip;  // with its take
    int count;
    float pitch, db;  // turned to beside the brass_* clips' own -24 dB
    float seconds;    // the longest take
};
inline constexpr Takes kTakes[kSets] = {
    {"brass_in_v%d_loose", 4, 1.0f, 0.0f, 0.70f},   // indoors, whole: the room rings and it hops on
    {"brass_dry_v%d_loose", 4, 1.0f, 0.0f, 0.28f},  // its first touch alone
    {"brass_tar_v%d_loose", 4, 1.0f, 0.0f, 0.50f},  {"brass_out_v%d_loose", 3, 1.0f, 0.0f, 0.40f},
    {"brass_hull_v%d_loose", 3, 1.0f, 0.0f, 0.40f}, {"shell_land_v%d_m1014", 8, 1.0f, 8.0f, 0.36f},
    {"case_land_v%d_m320", 10, 1.38f, 0.0f, 1.0f},  // (the .50's own landing, cut at the 40 mm case's pitch of 0.725: turned back up to its own)
};
// Never too loud (the user, 2026-12-22): the loudest 50 ms of one casing on the hardest ground at his feet is -31 dB of full scale at the most: under a
// magazine dropping out (-26, lane soundsall's handlevels.h), a shell's own landing (-29), and far under the shot.
constexpr float kBaseDb = -7.0f;  // on the clips' -24
struct Feel {
    Set set;
    float db, pitch, bounce;  // beside kBaseDb; how much of its fall it hops back with
};
inline constexpr Feel kFeels[kGrounds] = {
    {kOutdoor, -9.0f, 0.90f, 0.08f},   // dirt: a dull tick
    {kOutdoor, -7.0f, 1.02f, 0.08f},   // gravel
    {kOutdoor, -17.0f, 0.90f, 0.0f},   // grass: next to nothing
    {kOutdoor, -18.0f, 0.85f, 0.0f},   // sand
    {kOutdoor, -19.0f, 0.85f, 0.0f},   // snow
    {kOutdoor, -16.0f, 0.82f, 0.0f},   // carpet, cloth, leaves
    {kTar, -3.0f, 0.95f, 0.28f},       // pavement, tarmac, kerbs: duller
    {kDry, -1.5f, 1.0f, 0.32f},        // concrete: dry
    {kRing, -1.0f, 1.0f, 0.34f},       // a hard floor, not known better
    {kRing, 0.0f, 1.12f, 0.40f},       // tiles: the brightest
    {kRing, 0.0f, 1.07f, 0.42f},       // marble, stone: as bright and the longest ring
    {kDry, -6.0f, 0.80f, 0.22f},       // wood: hollow and soft
    {kDry, 0.0f, 1.05f, 0.38f},        // metal: sharp and short
    {kOutdoor, -99.0f, 1.0f, 0.0f},    // water: nothing
};
// Under the open sky no room rings: a hard ground not known better is the tarmac's recording, tiles and marble the first touch alone.
inline Set SetOf(Kind kind, Ground ground, bool roof) {
    Set set = kFeels[ground].set;
    if (set == kRing && !roof)
        set = ground == kHard ? kTar : kDry;
    if (kind == kHull)
        return set == kOutdoor ? kHullOut : kHullIn;
    return kind == k50 ? kBigOut : set;
}
// The smaller the casing the higher it rings, beside the 7.62 the recordings are of; the hulls' and the .50's are their own.
constexpr float kKindPitch[kKinds] = {1.10f, 1.06f, 1.06f, 1.0f, 1.0f, 1.0f};
constexpr float kKindDb[kKinds] = {-1.5f, -1.0f, -1.0f, 0.0f, 2.0f, 0.0f};

// ---------------------------------------------------------------- the loudness
constexpr float kNear = 1.5f, kFar = 14.0f;      // m from the ear: as recorded within the first, nothing past the second
constexpr float kHopDb = -17.0f, kWallDb = -13.0f;  // a hop's landing, a knock on a wall, beside the first landing
constexpr float kLeastDb = -34.0f;               // under the clip's own: not played
constexpr int kMostSounding = 6;                 // clinks sounding at once
constexpr double kSounds = 0.45;                 // s a clink counts as sounding
constexpr double kLeastApart = 0.055;            // s between two
inline float Fall(float metres) { return metres <= kNear ? 0.0f : metres >= kFar ? -99.0f : -20.0f * std::log10(metres / kNear); }

struct Play {
    char clip[32] = {};
    float gain = 0.0f, pitch = 1.0f, pan = 0.0f;
    Ground ground = kHard;
    Kind kind = k556;
    float db = 0.0f, metres = 0.0f;
    int material = -1, physics = -1, what = 0;
    int hop = 0;           // 0 the first landing, 1 the hop's, -1 a wall
    double after = 0.0;    // s after its round
    float at[3] = {};
};

struct Random {
    uint32_t s = 0x9E3779B9u;
    float Next() {
        s ^= s << 13, s ^= s >> 17, s ^= s << 5;
        return static_cast<float>(s >> 8) * (1.0f / 16777216.0f);
    }
};

// Which landings sound: a trickle under automatic fire, never a wall of noise. A few at once at most, each new one the quieter the more sound, their levels
// spread by chance, never the same take twice running.
class Mixer {
public:
    // now: s. False: this one isn't heard (too many, too close on the last, too quiet).
    bool Take(double now, Kind kind, Ground ground, bool roof, float metres, int hop, float volume, Random& random, Play& out) {
        int sounding = 0, landings = 0;
        for (int i = 0; i < kMostSounding; ++i) {
            const bool still = now - at_[i] < kSounds && now >= at_[i] - 1e-6;
            sounding += still, landings += still && !hop_[i];
        }
        const float chance = random.Next();
        const float spread = -6.0f * random.Next();
        float db = kFeels[ground].db + Fall(metres) + kKindDb[kind] + spread + (hop > 0 ? kHopDb : hop < 0 ? kWallDb : 0.0f);
        const Set set = SetOf(kind, ground, roof);
        if (db < kLeastDb || !(volume > 0.0f))
            return false;
        db += kBaseDb + kTakes[set].db - 10.0f * std::log10(1.0f + 0.5f * static_cast<float>(sounding)) + 20.0f * std::log10(volume);
        // (A hop never costs a landing its sound: single shots are all heard but for two landing as one.)
        if (now - (hop ? std::fmax(last_, lastHop_) : last_) < kLeastApart || sounding >= kMostSounding || (landings >= 3 && chance < 0.35f))
            return false;
        if (hop != 0 && sounding >= 3)
            return false;  // (in a stream only the landings)
        const int count = kTakes[set].count;
        int take = std::min(static_cast<int>(random.Next() * static_cast<float>(count)), count - 1);
        if (take == take_[set])
            take = (take + 1) % count;
        take_[set] = take;
        sprintf_s(out.clip, kTakes[set].clip, take);
        out.db = db;
        out.gain = std::pow(10.0f, db / 20.0f);
        out.pitch = kTakes[set].pitch * (kind == k50 || kind == kHull ? 1.0f : kFeels[ground].pitch) * kKindPitch[kind] * (0.96f + 0.08f * random.Next());
        out.kind = kind, out.ground = ground, out.metres = metres, out.hop = hop;
        at_[slot_] = now, hop_[slot_] = hop != 0;
        (hop ? lastHop_ : last_) = now;
        slot_ = (slot_ + 1) % kMostSounding;
        return true;
    }

private:
    double at_[kMostSounding] = {-1e9, -1e9, -1e9, -1e9, -1e9, -1e9};
    bool hop_[kMostSounding] = {};
    double last_ = -1e9, lastHop_ = -1e9;
    int slot_ = 0;
    int take_[kSets] = {-1, -1, -1, -1, -1, -1, -1};
};

// ---------------------------------------------------------------- the fall
// The game's rays: Ask from one place of the world to another (0: no room now, ask again), Back its answer (1 back, 0 not yet, -1 lost).
struct Met {
    bool hit = false;
    float point[3] = {}, normal[3] = {};
    float along = 1.0f;
    int what = 0, material = -1, physics = -1;
    int floor = 0;  // (floornames::Is)
};
struct Rays {
    void* user = nullptr;
    uint32_t (*ask)(void* user, const float* from, const float* to) = nullptr;
    int (*back)(void* user, uint32_t serial, Met& out) = nullptr;
};
struct Ear {
    float at[3] = {}, right[3] = {1.0f, 0.0f, 0.0f};  // the head in the world, and its right
    float feet = 0.0f;                                // the height of the ground the player stands on, for when no ray comes back
    bool roof = false;                                // something over the head within a few metres: a room's sound
};

constexpr int kMost = 24;                // casings on their way at once
constexpr float kG = 9.81f;
constexpr float kStretch = 0.25f;        // s of the way a ray looks along: its bow over the straight line is under 8 cm, the landing 0.02 s early at most
constexpr int kStream = 5;               // this many in the air or about to land: automatic fire, no hops (they'd not be heard: the Mixer's), none of their rays
constexpr double kAway = 0.5;            // s without a step (a scene, a death, a load): what was in the air then is let go of
constexpr double kLongest = 3.0;         // s in the air: gone (over an edge, out of the world)
constexpr double kLate = 0.35;           // s after it was due: not played any more
constexpr double kGiveUp = 0.5;          // s without an answer: the feet's height
constexpr float kFloor = 0.55f;          // a normal's y from this on is ground

class Falls {
public:
    void Clear() {
        for (Casing& c : c_)
            c = Casing{};
        due_ = 0;
    }
    int Flying() const {
        int n = 0;
        for (const Casing& c : c_)
            n += c.on;
        return n;
    }
    // One in the air, or down and its moment not come yet (a landing is known before it's due).
    bool Busy() const { return due_ > 0 || Flying() > 0; }
    // At each frame's start. True: the last was too long ago, everything from before it let go of.
    bool Away(double now) {
        const bool away = now - last_ > kAway;
        last_ = now;
        if (away)
            Clear();
        return away;
    }
    // A casing thrown at now from p (the world) at v (m/s).
    void Throw(double now, const float* p, const float* v, Kind kind) {
        for (int i = 0; i < 3; ++i)
            if (!std::isfinite(p[i]) || !std::isfinite(v[i]) || std::fabs(v[i]) > 60.0f)
                return;
        Casing* to = &c_[0];
        for (Casing& c : c_) {
            if (!c.on) {
                to = &c;
                break;
            }
            if (c.thrown < to->thrown)
                to = &c;
        }
        *to = Casing{};
        to->on = true, to->thrown = to->at = to->since = now, to->kind = kind;
        std::memcpy(to->p, p, sizeof(to->p));
        std::memcpy(to->v, v, sizeof(to->v));
    }
    // Once a frame: the answers in, the next stretches asked.
    void Step(double now, const Rays& rays, const Ear& ear, const Values& values) {
        for (Casing& c : c_) {
            // (Two stretches a frame at most: an answer in and the next asked.)
            for (int pass = 0; c.on && pass < 2; ++pass) {
                float to[3], end[3];
                At(c, kStretch, to, end);
                if (!c.serial) {
                    if (now - c.since > kGiveUp) {
                        Feet(c, ear, now);
                        break;
                    }
                    c.serial = rays.ask ? rays.ask(rays.user, c.p, to) : 0;
                    if (c.serial)
                        c.askedAt = now;
                    break;
                }
                Met met;
                const int back = rays.back ? rays.back(rays.user, c.serial, met) : -1;
                if (back == 0 && now - c.askedAt <= 0.4)
                    break;
                c.serial = 0;
                if (back <= 0)
                    continue;  // (lost: asked again)
                c.since = now;
                const float facing = met.normal[0] * c.v[0] + met.normal[1] * c.v[1] + met.normal[2] * c.v[2];
                float hitV[3];
                const float dt = met.hit ? std::clamp(met.along, 0.0f, 1.0f) * kStretch : kStretch;
                float mid[3];
                At(c, dt, mid, hitV);
                if (!met.hit || (facing >= 0.0f && met.normal[1] < kFloor)) {  // (nothing there, or out through a back it began behind)
                    if (met.hit)
                        At(c, kStretch, mid, hitV);
                    std::memcpy(c.p, mid, sizeof(c.p));
                    std::memcpy(c.v, hitV, sizeof(c.v));
                    c.at += met.hit ? kStretch : dt;
                    if (c.at - c.thrown > kLongest)
                        c.on = false;
                    continue;
                }
                Land(c, met, hitV, c.at + dt, values);
            }
        }
    }
    // The landings whose moment has come, one after another: false when there's none (left).
    bool Next(double now, const Ear& ear, const Values& values, Mixer& mixer, Random& random, Play& out) {
        for (int i = 0; i < due_;) {
            Due& d = d_[i];
            if (now < d.at) {
                ++i;
                continue;
            }
            const Due is = d;
            d_[i] = d_[--due_];
            if (now - is.at > kLate)
                continue;
            float to[3] = {is.p[0] - ear.at[0], is.p[1] - ear.at[1], is.p[2] - ear.at[2]};
            const float metres = std::sqrt(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
            out = Play{};
            out.material = is.material, out.physics = is.physics, out.what = is.what, out.after = is.at - is.thrown;
            std::memcpy(out.at, is.p, sizeof(out.at));
            if (is.hop == 0) {
                ++landed;
                ++on[is.ground];
            }
            if (!mixer.Take(now, is.kind, is.ground, ear.roof, metres, is.hop, values.volume, random, out))
                continue;
            if (metres > 0.01f)
                out.pan = std::clamp((to[0] * ear.right[0] + to[1] * ear.right[1] + to[2] * ear.right[2]) / metres, -0.8f, 0.8f);
            return true;
        }
        return false;
    }
    int landed = 0, on[kGrounds] = {}, byFeet = 0;  // for the log's line

private:
    struct Casing {
        bool on = false;
        float p[3] = {}, v[3] = {};
        double thrown = -1e9, at = 0.0;  // its round's moment; the moment it's at p
        double since = 0.0, askedAt = 0.0;
        uint32_t serial = 0;
        Kind kind = k556;
        int hops = 0, walls = 0;
    };
    struct Due {
        double at, thrown;
        float p[3];
        Kind kind;
        Ground ground;
        int hop, material, physics, what;
    };
    static void At(const Casing& c, float dt, float* p, float* v) {
        for (int i = 0; i < 3; ++i)
            p[i] = c.p[i] + c.v[i] * dt, v[i] = c.v[i];
        p[1] -= 0.5f * kG * dt * dt;
        v[1] -= kG * dt;
    }
    void Say(const Casing& c, double at, const float* p, Ground ground, int hop, const Met& met) {
        if (due_ < static_cast<int>(std::size(d_)))
            d_[due_++] = {at, c.thrown, {p[0], p[1], p[2]}, c.kind, ground, hop, met.material, met.physics, met.what};
    }
    void Land(Casing& c, const Met& met, const float* v, double when, const Values& values) {
        const Ground ground = GroundOf(values, met.what, met.physics, met.floor);
        const float into = -(met.normal[0] * v[0] + met.normal[1] * v[1] + met.normal[2] * v[2]);
        const float bounce = c.kind == kHull ? kFeels[ground].bounce * 0.5f : kFeels[ground].bounce;
        const bool floor = met.normal[1] >= kFloor || (met.normal[1] < -kFloor && v[1] < 0.0f);  // (a floor hit from inside faces down)
        if (floor) {
            Say(c, when, met.point, ground, c.hops, met);
            // A hop worth hearing: on hard ground, up a couple of centimetres at least, and not in a stream of them.
            if (c.hops > 0 || bounce * into < 0.7f || Flying() + due_ > kStream) {
                c.on = false;
                return;
            }
            ++c.hops;
        } else {
            if (into > 1.0f)
                Say(c, when, met.point, ground, -1, met);
            if (++c.walls > 3) {
                c.on = false;
                return;
            }
        }
        for (int i = 0; i < 3; ++i) {
            const float along = v[i] + into * met.normal[i];
            c.v[i] = along * 0.6f + met.normal[i] * into * std::fmax(bounce, 0.1f);
            c.p[i] = met.point[i] + met.normal[i] * 0.01f;
        }
        c.at = when;
    }
    // No ray's answer to be had: the ground the player stands on, unknown what it's of.
    void Feet(Casing& c, const Ear& ear, double now) {
        c.on = false;
        const float up = c.p[1] - ear.feet;
        if (!(up > 0.0f) || c.hops > 0 || !std::isfinite(ear.feet))
            return;
        const float dt = (c.v[1] + std::sqrt(c.v[1] * c.v[1] + 2.0f * kG * up)) / kG;
        float p[3], v[3];
        At(c, dt, p, v);
        ++byFeet;
        Say(c, std::fmax(c.at + dt, now - 0.1), p, ear.roof ? kHard : kDirt, 0, Met{});
    }
    Casing c_[kMost];
    Due d_[kMost * 3];
    int due_ = 0;
    double last_ = -1e9;
};

// A casing that's seen ("casings 2") has touched something, a short ray down past the place answered (or lost) and a floor under it or none: Play::hop for it.
// A wall's touch in the air is a knock and leaves the landing to come. down: that casing's own, whether it has landed.
inline int TouchOf(bool answered, bool floor, bool& down) {
    if (answered && !floor)
        return -1;
    const int hop = down ? 1 : 0;
    down = true;
    return hop;
}

// Rounds fired by the count in the gun going down between two frames: 1 to 3, the fire button down lately, nothing written into it by the mod meanwhile.
inline int Rounds(int before, int now, bool wrote, bool triggerLately) {
    const int fired = before - now;
    return before >= 0 && now >= 0 && !wrote && triggerLately && fired >= 1 && fired <= 3 ? fired : 0;
}

}  // namespace brass
