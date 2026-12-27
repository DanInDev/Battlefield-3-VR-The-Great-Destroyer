#include "ground.h"

#include <windows.h>
#include <MinHook.h>
#include <intrin.h>
#include <malloc.h>  // _resetstkoflw

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>

#include "allsolid.h"
#include "camera.h"
#include "coarseshape.h"
#include "gamebuild.h"
#include "log.h"
#include "fanrules.h"
#include "floornames.h"
#include "solidpropsrun.h"
#include "stood.h"
#include "seenplacesdesk.h"
#include "unseenwall.h"

#pragma intrinsic(_ReturnAddress)

namespace {

using ground::Hit;
using ground::Source;
using ground::What;

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The game's, read in bf3_mem.exe (bf3.exe 1.6, not relocated; the floor study and its check, 2026-11-05). Its addresses, bytes and hashes here are
// that build's, as all the numbers in the comments: gamebuild.h gives the running build's own.

// The client's world, one for each level (0x860 bytes): its pointer is set by its constructor alone (00F93C58); the seven other stores to it all write
// 0, each in one of this world's own destructors once it has put its vtables back (00F897A0, 00F92B93, 00F942B9, 00F942FC, 00FAB71E, 00FABCC0,
// 00FAC062): a pointer that isn't 0 is a whole world. Its vtable, the ray caster it has at +0x840 (whose first slot, 0119A0B0, is its own copy of the
// cast by an interface: it walks the lists itself and never calls the cast), and at +0x844 the lists of what's where that a ray is tested against. The
// client level's update reads its world at +0xC0 (00F9848D).
constexpr gamebuild::Va kWorldAt = 0x023813A0;
constexpr gamebuild::Va kWorldVtable = 0x0213C578, kCasterVtable = 0x0213C570, kCasterFirst = 0x0119A0B0;
constexpr uint32_t kCasterAt = 0x840, kListsAt = 0x844, kLevelWorldAt = 0xC0;

// The cast: thiscall on the world, ret 1Ch: (a name it never reads, plain, from, to, the hit, the flags, things to leave out or null); al 1 if it hit.
// plain 1 is the plain way (0 adds the client soldier's hit boxes and forces the detail meshes, 011CCC80, 011CCC94). from and to are read with movaps
// (01779639, 01199AFD): 16-byte aligned, w 0.
constexpr gamebuild::Va kCastAt = 0x01199980;
// The lists' flush: thiscall on them, one byte, ret 4: what's been queued for them put in, under their own lock (+0x20). The client level's update
// (00F98470, ret 14h) has it done every frame inside its physics step (01882690, called from 00F985A2 alone), once the step has waited for the last
// step's jobs (018826AD-01882745) and before it starts the new step's (01882C18-01882DD5): it comes back to 018827AD. With no physics the update flushes
// them itself: back to 00F985CC. Its other callers (a writer once 1023 changes are queued, 0177EF90, and the rest) come back elsewhere. At its very end it
// starts the lists' own query jobs again (0177EE9B, 017740C0: queued on the job manager [022EAD98] at 01774160-01774166) and stops them only at the start
// of the next flush (0177ECA7, 017741E0: the stop at 017741F7, the wait at 01774201-0177420B): the casts here run beside those, as the game's own casts on
// this thread do (readers, by all that's been read of them). With the physics paused ([esi+240h] 0, 01882753) the step returns at 0188276E without a
// flush: nothing's cast then (groundat 0).
constexpr gamebuild::Va kFlushAt = 0x0177EC70, kStepFlushBack = 0x018827AD, kLevelFlushBack = 0x00F985CC;
constexpr gamebuild::Va kLevelUpdateAt = 0x00F98470;

// Every piece of the game's code it goes through, as bf3_mem.exe has it: the FNV-1a 64 of its bytes.
struct Code {
    gamebuild::Va at;
    uint32_t size;
    uint64_t fnv;
    const char* what;
};
constexpr Code kCode[] = {
    {0x01199980, 909, 0x1BDFFAAFDCC36DC2ull, "the ray cast"},
    {0x0177EC70, 629, 0x73EC5A2BD5D211B1ull, "the lists' flush"},
    {0x01882690, 285, 0x0E86617AFF6CC794ull, "the physics step, up to its flush"},
    {0x00F98470, 366, 0x56E985DAD36AF6F9ull, "the client level's update"},
    {0x00F93C10, 84, 0xAB1FAD757A779B4Eull, "the client world's constructor"},
};
// Byte for byte as well: where it hooks (MinHook's jump goes over the first 6 bytes of each), and the two calls of the flush it casts after.
constexpr uint8_t kCastStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0x44, 0x01, 0x00, 0x00, 0x53, 0x56, 0x57, 0x6A};
constexpr uint8_t kFlushStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8, 0xB8, 0xCC, 0x10, 0x01, 0x00, 0xE8, 0x20, 0xF1, 0xAF, 0xFF};
constexpr uint8_t kLevelStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x8B, 0x45, 0x18, 0xD9, 0x45, 0x10, 0x83, 0xEC, 0x4C, 0x56};
// mov ecx,[ebp+10h] / push 1 / call 0177EC70; and mov edx,[esi+0C0h] / mov ecx,[edx+844h] / push 1 / call 0177EC70.
constexpr uint8_t kStepFlushCall[] = {0x8B, 0x4D, 0x10, 0x6A, 0x01, 0xE8, 0xC3, 0xC4, 0xEF, 0xFF};
constexpr uint8_t kLevelFlushCall[] = {0x8B, 0x96, 0xC0, 0x00, 0x00, 0x00, 0x8B, 0x8A, 0x44, 0x08, 0x00, 0x00, 0x6A, 0x01, 0xE8, 0xA4, 0x66, 0x7E, 0x00};
struct Bytes {
    gamebuild::Va at;
    const uint8_t* bytes;
    uint32_t size;
    const char* what;
};
constexpr Bytes kBytes[] = {
    {kCastAt, kCastStart, sizeof(kCastStart), "the ray cast's start"},
    {kFlushAt, kFlushStart, sizeof(kFlushStart), "the flush's start"},
    {kLevelUpdateAt, kLevelStart, sizeof(kLevelStart), "the level update's start"},
    {kStepFlushBack.old - static_cast<uint32_t>(sizeof(kStepFlushCall)), kStepFlushCall, sizeof(kStepFlushCall), "the physics step's call of the flush"},
    {kLevelFlushBack.old - static_cast<uint32_t>(sizeof(kLevelFlushCall)), kLevelFlushCall, sizeof(kLevelFlushCall), "the level update's own call of the flush"},
};
static_assert(kCode[0].at.old == kCastAt.old);  // the census looks at the cast's whole again before each count

// The census's alone (the probe's count of the game's own casts by thread): the caster's own copy of the cast, by its interface (0119A0B0, slot 0 of the
// caster at the world's +0x840): thiscall on the caster, ret 18h: (a name it never reads, from, to, the hit, the flags, things to leave out or null); al 1
// if it hit. It reads the lists at the caster's +4 (0119A0EA) and walks them itself (009F28B0 at 0119A16E). As bf3_mem.exe has it: 0119A0B0-0119A269,
// its two ret 18h at 0119A252 and 0119A266, then int 3s. Looked at whole and byte for byte before each count, as the cast is; not in Verify: its code not
// as read leaves its count alone off, nothing else.
constexpr Code kInterfaceCode = {kCasterFirst, 441, 0xB5B1A3F1C8560EC7ull, "the caster's copy of the cast"};
constexpr uint8_t kInterfaceStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0x34, 0x01, 0x00, 0x00, 0x8B, 0x45, 0x1C, 0x53};

// The hit as the cast fills it (the game sets one up the same way first, 0108E2C0): +0 the point, from + (to - from) * along; +0x10 the normal; +0x20 the
// physics entity hit; +0x24 its material, whose +8 holds the material's index in its low 24 bits (the game reads it so at 00603BA9); +0x28 and +0x2C -1
// to begin with; +0x30 along, 0 at from and 1 at to (2.0 is nothing).
struct alignas(16) Vec4 {
    float v[4];
};
struct alignas(16) GameHit {
    float point[4];
    float normal[4];
    uint32_t entity;
    uint32_t material;
    int32_t part[2];
    float along;
    uint32_t spare[3];
};
static_assert(sizeof(GameHit) == 0x40 && offsetof(GameHit, entity) == 0x20 && offsetof(GameHit, material) == 0x24 && offsetof(GameHit, along) == 0x30);

#ifndef GROUND_CAST
#define GROUND_CAST gamebuild::Ptr(kCastAt)  // (tools/groundtest.cpp answers in the game's place)
#endif
using CastFn = bool(__fastcall*)(void* world, void* edx, const char* name, int plain, const Vec4* from, const Vec4* to, GameHit* hit, uint32_t flags,
                                 const void* leaveOut);
using InterfaceCastFn = bool(__fastcall*)(void* caster, void* edx, const char* name, const Vec4* from, const Vec4* to, GameHit* hit, uint32_t flags,
                                          const void* leaveOut);
using FlushFn = void(__fastcall*)(void* lists, void* edx, uint32_t now);
using LevelUpdateFn = void(__fastcall*)(void* level, void* edx, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e);

// The flags, each tested by the kind of entity it's about (005D1BF0, 005D1C75, 005C705E, 005CB9FF, 005995BC, 0060C6BE, 005D1511, 005C4FAE): 0x01 the detail
// meshes of the static, moving and breakable ones (what bullets and decals land on), 0x02 no second look at each hit (never set), 0x04 not water, 0x08
// not the terrain, 0x10 not bodies (RagdollEntity), 0x20 not characters (the player's own neither), 0x40 not groups of meshes (GroupPhysicsEntity: they
// may be the level's buildings, never set), 0x80 not trigger volumes. 0xB5: the detail meshes, through water, bodies, characters and trigger volumes. The
// probe's other, 0x34: the coarse meshes, trigger volumes too, as most of the game's own plain casts (its dropped weapons 0x14, the radio altimeter 0x30).
constexpr uint32_t kDefaultFlags = 0xB5, kCoarseFlags = 0x34;

// The physics entities by their vtables (each one's getType names it): what a hit was, and how long a ray that hit it is kept (what doesn't move, long;
// what may move or break, a moment: its ray is cast again when it's asked for after that, so a car driving off leaves nothing on the air).
struct Kind {
    gamebuild::Va vtable;
    What what;
    ULONGLONG keepMs;
    const char* name;
};
constexpr Kind kKinds[] = {
    {0x02082470, ground::kTerrain, 20000, "the terrain"},
    {0x02082810, ground::kStatic, 20000, "a static mesh"},
    {0x020842D8, ground::kGroup, 20000, "a group of meshes"},
    {0x020841B8, ground::kMoving, 400, "something that moves"},
    {0x020810B8, ground::kBreakable, 1000, "something breakable"},
    {0x02082678, ground::kWater, 20000, "water"},
    {0x020822A8, ground::kTrigger, 1000, "a trigger volume"},
    {0x0207FBD8, ground::kCharacter, 200, "a character"},
    {0x02082910, ground::kBody, 1000, "a body"},
};
constexpr ULONGLONG kUnknownKeepMs = 1000, kNothingKeepMs = 1500;
// PhysicsEntity's own vtable, never a live entity's: its constructor (005CA0F0, writing it at 005CA11E) is called only by the static mesh's (005CEDA6,
// which writes its own, 02082810, at 005CEDAD) and the moving one's (0060B8C9, which writes 020841B8 straight after), and its destructor (005C5070) writes
// it back first thing (005C5076) before it lets the body go; nothing else in bf3_mem.exe has it. A hit carrying it is an entity being built or taken
// apart while we cast, the very race the casting point is there to rule out: neither remembered nor answered (kOdd), and said once in the log.
constexpr gamebuild::Va kHalfMadeVtable = 0x02082388;

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Its own numbers.

// A ray answers for the points within 4 cm of where it was cast across, and no farther (the review: one ray answered for its whole 25 cm column, so by a
// crate's edge a magazine fell through the crate's top and lay inside it, or hung on the air beside it, held firm for up to 20 s); one cast farther off,
// in the point's own column or one beside it, is only carried over (kNear, not firm) till its own comes.
constexpr float kExact = 0.04f;
constexpr float kCell = 0.25f;           // the columns the rays near a point are looked for in (m)
static_assert(kExact < kCell);           // a ray within 4 cm of a point is in its column or one beside it
constexpr int kPerFrame = 6;             // rays cast in one of the game's frames, at most
constexpr int kWayPerFrame = 12;         // ... and the loose things' (ground::Way) besides, after all of those
constexpr float kWayMicros = 300.0f;     // ... on the game's thread at most: what's left then is lost (asked again)
constexpr float kLookMicros = 150.0f;    // ... and looking whose surface a coarse face is (CoarseAlone, up to 46 casts), for all of them: past it no more but
                                         // the frame's first, which is finished; asked again
constexpr int kWayQueued = 28;           // ... waiting at most: the rest of the queue is the others'
constexpr int kTakenMost = kPerFrame + kWayPerFrame;
constexpr int kQueueSize = 64;
constexpr ULONGLONG kStaleMs = 400;      // a ray asked for and not cast by then is let go of (asked again if it's still wanted)
constexpr int kRays = 512;               // rays known
constexpr float kLeastReach = 1.0f, kMostReach = 50.0f;
constexpr float kEyeHeight[3] = {1.6f, 1.0f, 0.3f};  // standing, crouched, prone
constexpr ULONGLONG kFeetEveryMs = 500, kInUseMs = 5000, kCountMs = 10000, kOddMs = 3000;
constexpr int kMapSide = 7, kMapCells = kMapSide * kMapSide;
constexpr float kMapStep = 0.5f, kMapReach = 4.0f, kProbeReach = 3.0f;
// The feet's ray's plane is carried this far from where it hit (m); beyond, its height, flat (a slope carried 4 m is 3 m off with a normal's y of 0.8).
constexpr float kFeetSlope = 0.5f;
// A fault in a cast: so long without casting (ms); the third this session leaves it off for the session.
constexpr ULONGLONG kRestMs = 5000;
constexpr int kMostFaults = 3;

// kForSurvey: the eight rays round the soldier when the one down from his eye found no floor at his feet (stood.h), kForSurveyCoarse the eye's own
// again with the probe's coarse flags (for the log alone: whether the coarse meshes see the floor the detail ones don't).
// kForSweep: a segment of the knife's blade (knifestrike.h), from -> to with its own flags: answered by its serial (Sweep, SweepBack), never remembered.
// kForWay: the same for the loose things (ground::Way, landing.h), after everything else and with its own count a frame.
enum Purpose : uint8_t { kForAsker, kForFeet, kForProbe, kForProbeCoarse, kForMap, kForSurvey, kForSurveyCoarse, kForSweep, kForWay };
// kLate: not cast, or not told whose surface it is, for want of time in that frame: lost, asked again.
enum Result : int8_t { kFaulted = -1, kMissed = 0, kHitIt = 1, kOdd = 2, kLate = 3 };

struct Request {
    float from[3];
    float to[3];      // a sweep's end (kForSweep); the others go straight down reach metres
    float reach;
    uint32_t flags;
    Purpose purpose;
    uint8_t index;    // the map's cell, the survey's ray
    uint32_t serial;  // the probe's, the map's or the survey's round
    ULONGLONG at;
    bool steady;      // the feet's: the soldier steady as it was asked (stood.h), his feet at feet
    float feet;
    bool named;       // a way whose mesh's name is asked for too (floornames.h)
    bool bare;        // a look down for the game's own shapes alone (Down without props, solidprops 1)
};

// A ray known: cast straight down from `from`, `reach` metres; what it found. cx, cz: the column it was cast in.
struct Ray {
    bool found;
    int cx, cz;
    float from[3], reach;
    float point[3], normal[3];
    int material;
    What what;
    ULONGLONG at, keep;  // at 0: unused
    bool bare, prop;     // asked of the game's own shapes alone; found one the game's physics doesn't know (solidprops.h)
};

// What one cast found, as the game's thread hands it on.
struct Cast {
    Request asked;
    Result result;
    float point[3], normal[3], along;
    uint32_t entity, vtable, material;  // the hit's entity, its vtable, its material's record
    int part;                           // which of a group's parts was met (-1; unseenwall.h)
    int index;                          // the material's index (-1)
    int physics;                        // what it's of (-1)
    What what;
    ULONGLONG keep;
    float micros;    // the ray's own cast
    float more;      // ... and what was cast with the coarse shapes and round it besides (CastBoth): how long, how many
    int moreCasts;
    bool coarse;     // found by the coarse shapes alone (CastBoth)
    uint8_t floor;   // ... what its mesh is by its name (floornames::Is; asked.named)
    bool prop;       // ... one the game's physics doesn't know (solidprops.h)
    DWORD fault;     // kFaulted: the exception's code
    bool stackLost;  // kFaulted by a stack overflow whose guard page couldn't be put back
};

std::atomic<bool> g_on{true}, g_wanted{false}, g_dead{false};
std::atomic<int> g_probe{0}, g_where{0};
std::atomic<uint32_t> g_flags{kDefaultFlags};
std::atomic<ULONGLONG> g_lastAsked{0};
std::atomic<int> g_queuedCount{0};  // g_queued, for the game's thread to pass by cheaply

// The threads, for the census (and the log): the level's update (where it casts), the render thread, the eye's, the askers'; and its own cast's
// thread while it casts (the census leaves those out).
std::atomic<DWORD> g_levelThread{0}, g_renderThread{0}, g_eyeThread{0}, g_askThread{0}, g_ourCast{0};

// Faults in a cast (the game's thread notes them, the render thread says them): how many this session, the last one's code, no casts till g_restUntil,
// and a stack overflow whose guard page couldn't be put back. A hit on an entity half built or half taken apart (its address, said once), and the like.
std::atomic<int> g_faults{0};
std::atomic<DWORD> g_faultCode{0};
std::atomic<ULONGLONG> g_restUntil{0};
std::atomic<bool> g_stackLost{false}, g_firstCast{false};
std::atomic<uint32_t> g_oddWorld{0}, g_halfMade{0};

// The render thread's own (OnFrame).
bool g_verified = false, g_flushHooked = false, g_levelHooked = false, g_used = false;
bool g_firstCastSaid = false, g_noEyeSaid = false, g_halfMadeSaid = false;
int g_faultsSaid = 0;
std::atomic<bool> g_censusWanted{false};  // the probe just turned on (weapon.txt's thread)
uint32_t g_oddWorldSaid = 0, g_worldWatched = 0;
ULONGLONG g_countFrom = 0, g_countUntil = 0, g_lastFeet = 0, g_lastProbe = 0, g_lastMap = 0, g_lastTally = 0, g_noEyeSince = 0;
const char* g_countedWhat = "";  // what the count couldn't see, for its line
FlushFn g_flush = nullptr;
LevelUpdateFn g_level = nullptr;
CastFn g_castOriginal = nullptr;
InterfaceCastFn g_interfaceOriginal = nullptr;
LARGE_INTEGER g_ticksPerSecond{};

// The game's thread's own (OnGameThread's, which one thread at a time comes into): what was cast while the lock was busy after, kept to be stored the
// next time it's had, with the generation it was cast for and when it was cast.
std::atomic<bool> g_inside{false};
Cast g_held[kTakenMost];
int g_heldCount = 0;
uint32_t g_heldGeneration = 0;
ULONGLONG g_heldAt = 0;

// The game's own casts counted by thread for the probe's first 10 s: in the client's world and in another (the server's), and how many of them came by
// the caster's interface.
struct Counted {
    std::atomic<DWORD> thread{0};
    std::atomic<uint32_t> client{0}, other{0}, byInterface{0};
};
Counted g_counted[12];
std::atomic<uint32_t> g_countedRest{0}, g_censusWorld{0};
std::atomic<bool> g_counting{false};

// Under g_mutex: the requests, the rays known, the eye, the feet's ray, the probe's and the map's latest, the tally; the knife's sweeps back.
std::mutex g_mutex;
struct SweepSlot {
    uint32_t serial = 0;  // (0: unused)
    Cast cast{};
};
constexpr int kSweepSlots = 96;  // the sweeps back kept for SweepBack (2 a frame and the loose things' 12, read back within a few frames)
SweepSlot g_sweeps[kSweepSlots];
int g_sweepNext = 0;
uint32_t g_sweepSerial = 0;
constexpr ULONGLONG kSweepLostMs = 400;  // a sweep asked this long ago and not back is lost (kStaleMs: let go of unasked then)
// The solid world's fan (AskFan): the one asked and not cast yet, the newest back and whether it's been read. g_fanWaiting: one asked, or one held by the
// game's thread to be stored (for OnGameThread to pass by cheaply). g_fanHeld: the game's thread's own, one cast while the lock was busy after.
struct FanAsked {
    uint32_t serial = 0;  // (0: none)
    int n = 0;
    ground::Segment segments[ground::kFanMost] = {};
    ULONGLONG at = 0;
};
constexpr float kFanMicros = 250.0f;  // a fan's casts on the game's thread, at most (then the rest of it is lost)
FanAsked g_fanAsked;
ground::FanAnswer g_fanBack;
bool g_fanNew = false;
uint32_t g_fanSerial = 0;
std::atomic<bool> g_fanWaiting{false};
ground::FanAnswer g_fanHeld;
uint32_t g_fanHeldGeneration = 0;
bool g_fanHeldHave = false;
// The second question of a fan (allsolid.h): the game's thread's own; what it met, for OnFrame's lines, under g_bothMutex; weapon.txt "allsolid 0/1/2 [log]".
allsolid::Both g_both;
allsolid::Said g_bothTold;
std::mutex g_bothMutex;
std::atomic<int> g_bothLevel{allsolid::kByDefault};
std::atomic<bool> g_bothForget{false}, g_bothLog{false};
Request g_queue[kQueueSize];
int g_queued = 0;
Ray g_rays[kRays];
int g_rayNext = 0;
uint32_t g_generation = 1;  // a new world, or Clear: what's cast for an older one is let go of
float g_eye[3] = {};
int g_stance = 0;
ULONGLONG g_eyeAt = 0;
bool g_inFan = false;  // the game's thread's own: a fan's rays being cast (Faulted)
std::atomic<int> g_fanFaults{0};  // a fan's own faults this session (fanrules.h)
int g_fanFaultsSaid = 0;           // OnFrame's
Ray g_feet{};
std::atomic<float> g_walkFeet{std::numeric_limits<float>::quiet_NaN()};  // his feet's height as last known (OnFrame): the floor he walks on (coarseshape::Walked)
uint32_t g_probeSerial = 0, g_probeSaid = 0;
ULONGLONG g_probeAsked = 0;
float g_probeEye[3] = {};
int g_probeStance = 0;
Cast g_probeCast[2]{};
bool g_probeIn[2] = {};
uint32_t g_mapSerial = 0, g_mapSaid = 0;
int g_mapNext = 0;  // the next of its cells to ask for (a few at a time: the queue's short)
ULONGLONG g_mapAsked = 0;
float g_mapEye[3] = {};
Cast g_mapCast[kMapCells]{};
bool g_mapIn[kMapCells] = {};
struct Tally {
    uint32_t casts, hits, odd, late;  // late: left for want of time, not cast or not told
    double micros;
    float most;
    uint32_t moreCasts;  // with the coarse shapes, and round what only those have (CastBoth)
    double more;
    float moreMost;      // ... for one ray
    uint32_t answers[6];  // by Source (Planes' kStood counted as well as the answers it was given in place of)
};
Tally g_tally{};
static_assert(ground::kStood < 6);
// The floor the soldier stands on where the rays see none (stood.h): his eye's steadiness, the survey round him, its verdict and the places kept; on
// foot as SetEye last said; the survey's coarse ray (the log's).
stood::Watch g_stood;
bool g_onFoot = false;
Cast g_surveyCoarse{};
bool g_surveyCoarseIn = false;
unsigned g_surveyCoarseSerial = 0;
// The render thread's: when and where the last verdict's line was said.
ULONGLONG g_stoodSaidAt = 0, g_edgeSaidAt = 0;
float g_stoodSaidEye[3] = {};

// ---------------------------------------------------------------------------------------------------------------------------------------------------

bool Read32(uintptr_t at, uint32_t& out) {
    return camera::SafeRead(at, &out, sizeof(out));
}

// Onto the end of a line, never past it.
void Append(char* line, size_t size, int& used, const char* format, ...) {
    if (used < 0 || static_cast<size_t>(used) + 1 >= size)
        return;
    va_list args;
    va_start(args, format);
    const int n = vsnprintf(line + used, size - static_cast<size_t>(used), format, args);
    va_end(args);
    if (n > 0)
        used = std::min(used + n, static_cast<int>(size) - 1);
}

uint64_t Fnv(const uint8_t* bytes, size_t size) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < size; ++i) {
        h ^= bytes[i];
        h *= 1099511628211ull;
    }
    return h;
}

// (Each as the running build has it, at its own place: gamebuild.h. Never in a build the mod has no table for.)
bool SameHash(const Code& c) {
    uint8_t now[1024];
    return c.size <= sizeof(now) && camera::SafeRead(c.at, now, c.size) && Fnv(now, c.size) == gamebuild::Fnv(gamebuild::Key(c.at), c.size, c.fnv);
}

bool SameBytes(const gamebuild::Va& at, const uint8_t* bytes, size_t size) {
    uint8_t now[32];
    return size <= sizeof(now) && camera::SafeRead(at, now, size) && gamebuild::Same(gamebuild::Key(at), bytes, now, size);
}

bool Finite3(const float* v) {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

const Kind* KindOf(uint32_t vtable) {
    for (const Kind& k : kKinds)
        if (k.vtable == vtable)
            return &k;
    return nullptr;
}

int CellOf(float v) {
    return static_cast<int>(std::clamp(std::floor(v / kCell), -1e8f, 1e8f));
}

// How long ago a stamp was; 0 for one after now (another thread's, stamped a moment after this one read the time: the review, a ray stored a moment
// ago looked expired then).
ULONGLONG Age(ULONGLONG now, ULONGLONG at) {
    return at > now ? 0 : now - at;
}

// Whether a ray known may still answer.
bool Fresh(const Ray& r, ULONGLONG now) {
    return r.at && Age(now, r.at) <= r.keep;
}

// Whether a ray cast from `from` is the one for the point at: within kExact of it across (x, z).
bool Exact(const float* from, const float* at) {
    const float dx = at[0] - from[0], dz = at[2] - from[2];
    return dx * dx + dz * dz <= kExact * kExact;
}

// Cast in the column (cx, cz) or one beside it: where the rays near a point are looked for (and the ones within 4 cm of it, first).
bool Around(const Ray& r, int cx, int cz) {
    return std::abs(r.cx - cx) <= 1 && std::abs(r.cz - cz) <= 1;
}

// A pointer the game could have given: not in the first 64 KB nor the last, never a 32-bit process's memory. A hit's material is -1 when it has none:
// each candidate's starts as that (017744E2) and is copied on into the hit (01774507-0177452D, 01199CD2); read at +8 it would fault at 7, on the game's
// thread, through every vectored handler first (the review).
bool Pointer(uint32_t p) {
    return p >= 0x10000 && p < 0xFFFF0000u;
}

// The height of a ray's plane right under (x, z); its point's own height if the plane's too steep to carry over.
float PlaneHeight(const Ray& r, float x, float z) {
    if (r.normal[1] < 0.3f)
        return r.point[1];
    return r.point[1] - (r.normal[0] * (x - r.point[0]) + r.normal[2] * (z - r.point[2])) / r.normal[1];
}

// Off for the session, said once. The render thread's.
void Fail(const char* why) {
    if (g_dead.exchange(true))
        return;
    Log("Ground: %s: left off for this session, the soldier's feet answer", why);
}

// Everything known let go of. Under g_mutex.
void ForgetLocked() {
    for (SweepSlot& s : g_sweeps)
        s.serial = 0;
    g_fanAsked = FanAsked{};
    g_fanNew = false;
    g_bothForget.store(true, std::memory_order_relaxed);
    seenplaces::TheDesk().forget.store(true, std::memory_order_relaxed);
    for (Ray& r : g_rays)
        r.at = 0;
    g_rayNext = 0;
    g_queued = 0;
    g_queuedCount.store(0, std::memory_order_relaxed);
    g_feet = Ray{};
    g_walkFeet.store(std::numeric_limits<float>::quiet_NaN(), std::memory_order_relaxed);
    g_stood.Clear();
    g_surveyCoarseIn = false;
    ++g_generation;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The game's thread: the casts.

// The cast itself, guarded: kHitIt, kMissed, or kFaulted (fault the exception's code). Every exception's caught; a stack overflow's leaves the thread
// without its guard page, put back here (_resetstkoflw: in the __except block, never in its filter, the stack's unwound by now), stackLost if it can't
// be (the next overflow would end the game without a word).
Result CastGuarded(uint32_t world, uint32_t flags, const Vec4* from, const Vec4* to, GameHit* hit, DWORD& fault, bool& stackLost) {
    DWORD code = 0;
    __try {
        return reinterpret_cast<CastFn>(GROUND_CAST)(reinterpret_cast<void*>(world), nullptr, "bf3vr ground", 1, from, to, hit, flags, nullptr) ? kHitIt
                                                                                                                                                       : kMissed;
    } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        fault = code;
        if (code == EXCEPTION_STACK_OVERFLOW && !_resetstkoflw())
            stackLost = true;
        return kFaulted;
    }
}

Cast CastOne(uint32_t world, const Request& q) {
    Cast c{};
    c.asked = q;
    c.index = c.physics = c.part = -1;
    // The cast's from, to and hit on this thread's own stack (the review: as globals, two threads casting would mix their rays), 16-byte aligned (from and
    // to are read with movaps); the hit set up as the game sets one up (0108E2C0): 0, its two parts -1.
    alignas(16) Vec4 from{{q.from[0], q.from[1], q.from[2], 0.0f}};
    alignas(16) Vec4 to{{q.from[0], q.from[1] - q.reach, q.from[2], 0.0f}};
    if (q.purpose == kForSweep || q.purpose == kForWay)
        to = Vec4{{q.to[0], q.to[1], q.to[2], 0.0f}};
    alignas(16) GameHit hit{};
    hit.part[0] = hit.part[1] = -1;
    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);
    g_ourCast.store(GetCurrentThreadId(), std::memory_order_relaxed);
    c.result = CastGuarded(world, q.flags, &from, &to, &hit, c.fault, c.stackLost);
    g_ourCast.store(0, std::memory_order_relaxed);
    QueryPerformanceCounter(&t1);
    if (g_ticksPerSecond.QuadPart > 0)
        c.micros = static_cast<float>(static_cast<double>(t1.QuadPart - t0.QuadPart) * 1e6 / static_cast<double>(g_ticksPerSecond.QuadPart));
    if (c.result != kHitIt)
        return c;
    // What it says it found, looked over: a point and a normal that are numbers, along the ray.
    const GameHit& h = hit;
    const float n = std::sqrt(h.normal[0] * h.normal[0] + h.normal[1] * h.normal[1] + h.normal[2] * h.normal[2]);
    if (!Finite3(h.point) || !std::isfinite(n) || n < 0.5f || n > 1.5f || !std::isfinite(h.along) || h.along < -0.001f || h.along > 1.001f) {
        c.result = kOdd;
        return c;
    }
    for (int i = 0; i < 3; ++i) {
        c.point[i] = h.point[i];
        c.normal[i] = h.normal[i] / n;
    }
    c.along = h.along;
    c.entity = h.entity;
    c.material = h.material;
    c.part = h.part[0];
    if (Pointer(c.entity))
        Read32(c.entity, c.vtable);
    if (c.vtable == kHalfMadeVtable) {
        // An entity half built or half taken apart: nothing of this ray's used (OnFrame says it once).
        g_halfMade.store(c.entity, std::memory_order_relaxed);
        c.result = kOdd;
        return c;
    }
    const Kind* kind = KindOf(c.vtable);
    c.what = kind ? kind->what : ground::kUnknown;
    c.keep = kind ? kind->keepMs : kUnknownKeepMs;
    // Its material's index from its record (+8, the low 24 bits); -1 (no material) and the like never read.
    uint32_t index = 0;
    if (Pointer(c.material) && Read32(c.material + 8, index))
        c.index = static_cast<int>(index & 0xFFFFFF);
    // (Its record as the game's own type of it has it, MaterialContainerPair: +8 FlagsAndIndex, +0xC PhysicsPropertyIndex, +0xD PhysicsMaterialIndex, a byte each.)
    if (uint32_t pair = 0; c.index >= 0 && Read32(c.material + 0xC, pair))
        c.physics = static_cast<int>((pair >> 8) & 0xFF);
    return c;
}

// The walls the levels never draw (unseenwall.h; weapon.txt "unseenwalls", on): the gun's, the hands' and the loose things' rays go on through them. Not the feet's (he does
// stand on such a one), the probe's, nor the sweeps' (the knife's blade, the laser's dot: a bullet meets them). The game's thread's own, but for what's told.
struct GameRead {
    bool operator()(uint32_t at, void* out, size_t size) const { return camera::SafeRead(at, out, size); }
};
unseenwall::Walls<GameRead> g_unseen{GameRead{}};
std::atomic<bool> g_unseenOn{unseenwall::kOnByDefault}, g_unseenLog{false};
struct UnseenSaid {
    uint32_t serial = 0;  // how many times there was something new to say
    uint32_t entity = 0;
    int part = -1, material = -1, parts = 0, members = 0;
    bool group = false;
    float at[3] = {};
    char name[96] = {};
    unseenwall::Told told;
};
std::mutex g_unseenMutex;
UnseenSaid g_unseenSaid;

// Whether what a ray met is such a wall. The first of each thing's is noted for the log.
bool UnseenWall(const Cast& c) {
    if (c.what != ground::kGroup && c.what != ground::kStatic)
        return false;
    const bool group = c.what == ground::kGroup;
    const bool passed = Pointer(c.entity) && g_unseen.Of(c.entity, group, c.part, c.index, GetTickCount64()) == unseenwall::Is::kUnseen;
    static uint32_t s_entity[8] = {};
    static int s_next = 0;
    static ULONGLONG s_toldAt = 0;
    const ULONGLONG now = GetTickCount64();
    const bool first = passed && std::find(std::begin(s_entity), std::end(s_entity), c.entity) == std::end(s_entity);
    if (!first && now - s_toldAt < 1000)
        return passed;
    if (std::unique_lock lock(g_unseenMutex, std::try_to_lock); lock) {
        s_toldAt = now;
        g_unseenSaid.told = g_unseen.Tell();
        if (first) {
            s_entity[s_next] = c.entity, s_next = (s_next + 1) % static_cast<int>(std::size(s_entity));
            const unseenwall::Group* g = group ? g_unseen.Known(c.entity) : nullptr;
            g_unseenSaid.entity = c.entity, g_unseenSaid.group = group, g_unseenSaid.part = c.part, g_unseenSaid.material = c.index;
            g_unseenSaid.parts = g ? g->parts : 0, g_unseenSaid.members = g ? g->count : 0;
            std::copy(c.point, c.point + 3, g_unseenSaid.at);
            g_unseen.NameOf(c.entity, group, c.part, g_unseenSaid.name);
            if (unseenwall::NeverDrawn(c.index))
                std::snprintf(g_unseenSaid.name, sizeof(g_unseenSaid.name), "told by its material, which nothing drawn has");
            ++g_unseenSaid.serial;
        }
    }
    return passed;
}

// What a floor is by its mesh's name (floornames.h): the last few kept, for the next casing falls beside the last. A part of a group stays what it is while its level runs;
// asked again after ten seconds all the same, for another level's at the same place. The game's thread's own.
uint8_t FloorOf(const Cast& c) {
    if ((c.what != ground::kGroup && c.what != ground::kStatic) || !Pointer(c.entity))
        return floornames::kNone;
    struct Known {
        uint32_t entity = 0;
        int part = 0;
        uint8_t is = 0;
        ULONGLONG at = 0;
    };
    static Known s_known[6];
    static int s_next = 0;
    const ULONGLONG now = GetTickCount64();
    for (const Known& k : s_known)
        if (k.entity == c.entity && k.part == c.part && now - k.at < 10000)
            return k.is;
    char name[96];
    g_unseen.NameOf(c.entity, c.what == ground::kGroup, c.part, name);
    Known& k = s_known[s_next];
    s_next = (s_next + 1) % static_cast<int>(std::size(s_known));
    k.entity = c.entity, k.part = c.part, k.is = floornames::Of(name), k.at = now;
    return k.is;
}

// Whether nothing is drawn where a ray of the solid world met a mesh of the level (weapon.txt "seenplaces", seenplaces.h): behind, how near something is drawn behind it
// (sure: just there). The thing's name, asked for once a face: in a group of meshes the detail shapes' hit doesn't say which part it is (unseenwall.h), the coarse ones' at
// the same place does; that cast's time is c's too, and a fault in it is handed back in trouble.
seenplaces::Side g_seen;  // (the game's thread's own)
bool NothingDrawn(uint32_t world, Cast& c, const Request& q, float& behind, bool& sure, Cast& trouble) {
    behind = FLT_MAX, sure = false;
    if (q.purpose != kForSweep || (c.what != ground::kGroup && c.what != ground::kStatic) || !Pointer(c.entity))
        return false;
    const bool group = c.what == ground::kGroup;
    const float way[3] = {q.to[0] - q.from[0], q.to[1] - q.from[1], q.to[2] - q.from[2]};
    return g_seen.Passes(c.entity, group, c.index, c.physics, c.point, c.normal, way, GetTickCount64(), [&](char (&name)[96]) {
        int part = c.part;
        if (group) {
            Request k = q;
            k.flags &= ~1u;
            const Cast by = CastOne(world, k);
            c.micros += by.micros;
            if (by.result == kFaulted) {
                trouble = by;
                return false;
            }
            const float off[3] = {by.point[0] - c.point[0], by.point[1] - c.point[1], by.point[2] - c.point[2]};
            if (by.result != kHitIt || by.entity != c.entity || off[0] * off[0] + off[1] * off[1] + off[2] * off[2] > 0.15f * 0.15f)
                return true;
            part = by.part;
        }
        g_unseen.NameOf(c.entity, group, part, name);
        return true;
    }, behind, &sure);
}

// A ray for what's drawn: on through the walls nobody sees. All of its casts' time is its own.
Cast CastDrawn(uint32_t world, const Request& q) {
    Cast c = CastOne(world, q);
    if (!g_unseenOn.load(std::memory_order_relaxed))
        return c;
    const bool down = q.purpose != kForSweep && q.purpose != kForWay;
    const float to[3] = {down ? q.from[0] : q.to[0], down ? q.from[1] - q.reach : q.to[1], down ? q.from[2] : q.to[2]};
    const float way[3] = {to[0] - q.from[0], to[1] - q.from[1], to[2] - q.from[2]}, len = std::sqrt(seenplaces::Dot(way, way));
    const float unit[3] = {way[0] / std::fmax(len, 1e-6f), way[1] / std::fmax(len, 1e-6f), way[2] / std::fmax(len, 1e-6f)};
    int through = 0, most = unseenwall::kMost;
    const auto nothing = [&](float micros) {
        Cast none{};
        none.asked = q, none.index = none.physics = none.part = -1, none.result = kMissed, none.micros = micros;
        return none;
    };
    // What's met next from a centimetre behind a face (2 mm behind a far side); end: 1, or how much further than the ray's own end it's looked for (its along is over 1 then).
    const auto next = [&](const Cast& f, float end, float behind = unseenwall::kBehind) {
        Request k = q;
        float at = 1.0f;
        const float past[3] = {q.from[0] + way[0] * end, q.from[1] + way[1] * end, q.from[2] + way[2] * end};
        if (through++ >= most || !unseenwall::On(q.from, end > 1.0f ? past : to, f.along / end, k.from, at, behind))
            return nothing(f.micros);
        k.reach = q.reach * (1.0f - at);
        if (end > 1.0f)
            std::memcpy(k.to, past, sizeof(k.to));
        Cast b = CastOne(world, k);
        b.asked = q, b.micros += f.micros;
        if (b.result == kHitIt)
            b.along = unseenwall::Whole(at, b.along) * end;
        return b;
    };
    while (c.result == kHitIt) {
        if (UnseenWall(c)) {
            c = next(c, 1.0f);
            continue;
        }
        float behind = FLT_MAX;
        bool sure = false;
        Cast trouble{};
        trouble.result = kMissed;
        if (!NothingDrawn(world, c, q, behind, sure, trouble)) {
            if (trouble.result != kFaulted)
                return c;
            trouble.asked = q, trouble.micros = c.micros;
            return trouble;
        }
        // (The thing's own far side, met from inside of it, stops nothing: what's behind that is looked for.)
        most = seenplaces::kThrough;
        const float end = std::fmax(1.0f, c.along + seenplaces::Further(c.normal, unit, behind) / std::fmax(len, 1e-3f));
        Cast b = next(c, end);
        while (b.result == kHitIt && b.entity == c.entity && !(seenplaces::Dot(b.normal, way) < 0.0f))
            b = next(b, end, seenplaces::kFarSide);
        if (b.result != kHitIt && b.result != kMissed)
            return b;  // (a fault behind it is a fault all the same)
        if (!seenplaces::Reaches(c.point, c.normal, behind, b.result == kHitIt, b.point)) {
            // What's drawn close behind has no shape of its own there: this is its. A floor's as low as what's drawn.
            const float lower = seenplaces::Lower(c.normal, unit, behind, sure);
            g_seen.Held(lower > 0.0f);
            c.micros = b.micros;
            if (lower > 0.0f) {
                for (int i = 0; i < 3; ++i)
                    c.point[i] += unit[i] * lower;
                c.along += lower / len;
            }
            return c.along > 1.0f ? nothing(c.micros) : c;
        }
        g_seen.Passed();
        if (b.result == kHitIt && b.along > 1.0f)
            return nothing(b.micros);  // (past the ray's own end)
        c = b;
    }
    return c;
}

// What only the coarse shapes have (weapon.txt "groundcoarse", on; the rule: coarseshape.h). A magazine let go of over a prop with no detail shape fell
// through it (the owner, 2026-12-22: "dropping a magazine on top of a box or certain area it would still sink through"; 2026-11-26, on Swordbreaker's
// overpass: it "just falls right through the pavement"; there, in the logs of 2026-12-02 to 12-04, the ray down from his eye with the detail flags found
// nothing, and the same with the coarse ones his floor to the centimetre: a group of meshes, material 1173). So the rays that say where a loose thing lies
// are cast both ways, and the coarse answer counts where it's the only surface there.
struct CoarseSeen {
    uint32_t entity = 0;
    int cell[3] = {};
    int face = 0;       // which way it faces: its normal's greatest part (1 2 3, and its sign)
    bool alone = false;
    ULONGLONG at = 0;
};
CoarseSeen g_coarseSeen[64];  // (the game's thread's own)
int g_coarseNext = 0;
float g_lookMicros = 0.0f;    // ... this frame's looks (OnGameThread)
std::atomic<bool> g_coarseOn{true};
std::atomic<uint32_t> g_coarseFloors{0};
constexpr ULONGLONG kCoarseSeenMs = 4000;

coarseshape::Hit CoarseHit(const Cast& c) {
    coarseshape::Hit h;
    h.hit = c.result == kHitIt, h.stop = c.result == kFaulted || c.result == kLate;
    std::copy(c.point, c.point + 3, h.point), std::copy(c.normal, c.normal + 3, h.normal);
    h.along = c.along, h.entity = Pointer(c.entity) ? c.entity : 0;
    h.single = c.what == ground::kStatic || c.what == ground::kMoving || c.what == ground::kBreakable;
    h.drawn = h.single || c.what == ground::kGroup;
    return h;
}

// Whether the coarse hit b is the only surface there (kept a while for the half metre round it), its casts counted in c; a fault in one of them: out in
// fault. No time left for it this frame: late, nothing told.
bool CoarseAlone(uint32_t world, const Cast& b, uint32_t detailFlags, Cast& c, Cast& fault, bool& late) {
    const float* n = b.normal;
    const int cell[3] = {CellOf(b.point[0] * 0.5f), CellOf(b.point[1] * 0.5f), CellOf(b.point[2] * 0.5f)};  // (half a metre)
    const int most = std::fabs(n[1]) >= std::fabs(n[0]) && std::fabs(n[1]) >= std::fabs(n[2]) ? 1 : std::fabs(n[0]) >= std::fabs(n[2]) ? 0 : 2;
    const int face = n[most] < 0.0f ? -1 - most : 1 + most;
    const ULONGLONG now = GetTickCount64();
    for (const CoarseSeen& s : g_coarseSeen)
        if (s.entity == b.entity && s.at && now - s.at < kCoarseSeenMs && s.face == face && std::equal(cell, cell + 3, s.cell))
            return s.alone;
    if (g_lookMicros > kLookMicros) {
        late = true;
        return false;
    }
    const bool first = g_lookMicros <= 0.0f;
    const auto cast = [&](const float* from, const float* to, uint32_t flags) {
        if (late || (!first && g_lookMicros > kLookMicros)) {
            late = true;
            Cast none{};
            none.result = kLate;
            return none;
        }
        Request q{};
        std::memcpy(q.from, from, sizeof(q.from));
        std::memcpy(q.to, to, sizeof(q.to));
        q.flags = flags;
        q.purpose = kForWay;
        const Cast one = CastDrawn(world, q);
        c.more += one.micros, ++c.moreCasts, g_lookMicros += one.micros;
        if (one.result == kFaulted)
            fault = one;
        return one;
    };
    bool stop = false;
    const bool alone = coarseshape::Alone(CoarseHit(b), [&](const float* from, const float* to, bool detail) {
        return CoarseHit(cast(from, to, detail ? detailFlags : detailFlags & ~1u));
    }, stop);
    if (stop)
        return false;
    CoarseSeen& s = g_coarseSeen[g_coarseNext];
    g_coarseNext = (g_coarseNext + 1) % static_cast<int>(std::size(g_coarseSeen));
    s.entity = b.entity, s.at = now, s.face = face, s.alone = alone;
    std::copy(cell, cell + 3, s.cell);
    return s.alone;
}

// A ray cast with the detail shapes, and for the loose things' rays the coarse ones' answer where theirs is the only surface.
Cast CastBoth(uint32_t world, const Request& q) {
    const bool loose = q.purpose == kForAsker || q.purpose == kForWay;
    Cast c = loose ? CastDrawn(world, q) : CastOne(world, q);
    if (!loose || !(q.flags & 1u) || (c.result != kHitIt && c.result != kMissed) ||
        !g_coarseOn.load(std::memory_order_relaxed))
        return c;
    Request k = q;
    k.flags = q.flags & ~1u;
    const Cast b = CastDrawn(world, k);
    c.more = b.micros, c.moreCasts = 1;
    if (b.result == kFaulted)
        return b;  // (the caller rests the casting)
    if (q.purpose == kForAsker && coarseshape::Walked(CoarseHit(c), CoarseHit(b), g_walkFeet.load(std::memory_order_relaxed))) {
        c.point[1] = b.point[1], c.along = b.along;  // (what it's made of: the detail's)
        std::copy(b.normal, b.normal + 3, c.normal);
        return c;
    }
    const float down[3] = {q.from[0], q.from[1] - q.reach, q.from[2]};
    if (!coarseshape::Worth(CoarseHit(c), CoarseHit(b), q.from, q.purpose == kForWay ? q.to : down, q.purpose == kForWay ? -0.3f : 0.5f))
        return c;
    Cast fault{};
    bool late = false;
    const bool alone = CoarseAlone(world, b, q.flags, c, fault, late);
    if (fault.result == kFaulted)
        return fault;
    if (late)
        c.result = kLate;
    if (!alone)
        return c;
    Cast out = b;
    out.asked = q;
    out.micros = c.micros, out.more = c.more, out.moreCasts = c.moreCasts;
    out.coarse = true;
    g_coarseFloors.fetch_add(1, std::memory_order_relaxed);
    return out;
}

// Up to kPerFrame of the requests, the stale ones let go of: the probe's first, then the feet's, the survey round the soldier's (asked only where the
// feet's found no floor at his feet: a frame or two of them, before what's let go of there has its own far ray back), the loose things', the map's.
// Under g_mutex.
int TakeLocked(Request* out, ULONGLONG now) {
    int kept = 0;
    for (int i = 0; i < g_queued; ++i)
        if (Age(now, g_queue[i].at) <= kStaleMs)
            g_queue[kept++] = g_queue[i];
    g_queued = kept;
    int n = 0;
    for (const Purpose p : {kForSweep, kForProbe, kForProbeCoarse, kForFeet, kForSurvey, kForSurveyCoarse, kForAsker, kForMap}) {
        int left = 0;
        for (int i = 0; i < g_queued; ++i) {
            if (g_queue[i].purpose == p && n < kPerFrame)
                out[n++] = g_queue[i];
            else
                g_queue[left++] = g_queue[i];
        }
        g_queued = left;
    }
    // The loose things' (ground::Way), the oldest first, besides those.
    int left = 0, ways = 0;
    for (int i = 0; i < g_queued; ++i) {
        if (g_queue[i].purpose == kForWay && ways < kWayPerFrame)
            out[n++] = g_queue[i], ++ways;
        else
            g_queue[left++] = g_queue[i];
    }
    g_queued = left;
    g_queuedCount.store(g_queued, std::memory_order_relaxed);
    return n;
}

// A ray known from now on: in place of one cast within 4 cm of it from about as high (the same place asked again), or the oldest. Under g_mutex.
void RememberLocked(const Ray& ray) {
    Ray* slot = nullptr;
    for (Ray& r : g_rays)
        if (r.at && Exact(r.from, ray.from) && std::fabs(r.from[1] - ray.from[1]) < 0.3f && r.bare == ray.bare) {
            slot = &r;
            break;
        }
    if (!slot) {
        slot = &g_rays[g_rayNext];
        g_rayNext = (g_rayNext + 1) % kRays;
    }
    *slot = ray;
}

Ray RayOf(const Cast& c, ULONGLONG now) {
    Ray r{};
    r.found = c.result == kHitIt;
    r.cx = CellOf(c.asked.from[0]);
    r.cz = CellOf(c.asked.from[2]);
    std::memcpy(r.from, c.asked.from, sizeof(r.from));
    r.reach = c.asked.reach;
    std::memcpy(r.point, c.point, sizeof(r.point));
    std::memcpy(r.normal, c.normal, sizeof(r.normal));
    r.material = c.index;
    r.what = c.what;
    r.at = now ? now : 1;
    r.keep = r.found ? c.keep : kNothingKeepMs;
    r.bare = c.asked.bare, r.prop = c.prop;
    return r;
}

void EnqueueLocked(const float* from, float reach, uint32_t flags, Purpose purpose, uint8_t index, uint32_t serial, ULONGLONG now, bool steady = false,
                   float feet = 0.0f, bool bare = false);

// The feet's ray back, steady as it was asked: what it says of the floor under the soldier (stood.h). No floor at his feet and no verdict there yet: the
// eight rays round him asked for (the probe's 3 m each, from his eye's height), and the eye's own again with the coarse flags for the log, if the queue
// has room for all nine (else none: the next miss asks again). Under g_mutex.
void FeetBackLocked(const Cast& c, ULONGLONG now) {
    if (!g_stood.EyeBack(now, c.asked.from, c.asked.steady, c.asked.feet, c.result == kHitIt, c.normal[1], c.point[1]))
        return;
    if (g_queued + stood::kRound + 1 > kQueueSize) {
        g_stood.GiveUp();
        return;
    }
    const stood::Survey& s = g_stood.survey();
    const uint32_t flags = g_flags.load(std::memory_order_relaxed);
    for (int i = 0; i < stood::kRound; ++i) {
        float from[3];
        stood::RoundFrom(s.eye, i, from);
        EnqueueLocked(from, kProbeReach, flags, kForSurvey, static_cast<uint8_t>(i), s.serial, now);
    }
    g_surveyCoarseIn = false;
    g_surveyCoarseSerial = s.serial;
    EnqueueLocked(s.eye, kProbeReach, kCoarseFlags, kForSurveyCoarse, 0, s.serial, now);
}

// A cast's answer put where it's wanted. Under g_mutex.
void StoreLocked(const Cast& c, uint32_t generation, ULONGLONG now) {
    if (c.result == kLate)
        ++g_tally.late;
    g_tally.moreCasts += static_cast<uint32_t>(c.moreCasts);
    g_tally.more += c.more;
    g_tally.moreMost = std::max(g_tally.moreMost, c.more);
    if (c.result != kFaulted && c.result != kLate) {
        ++g_tally.casts;
        g_tally.hits += c.result == kHitIt;
        g_tally.odd += c.result == kOdd;
        g_tally.micros += c.micros;
        g_tally.most = std::max(g_tally.most, c.micros);
    }
    if (generation != g_generation || c.result == kFaulted)
        return;
    const Purpose p = c.asked.purpose;
    // A sweep of the knife's blade: kept by its serial for SweepBack (an odd answer kept as lost), never remembered as the ground.
    if (p == kForSweep || p == kForWay) {
        SweepSlot& slot = g_sweeps[g_sweepNext];
        g_sweepNext = (g_sweepNext + 1) % kSweepSlots;
        slot.serial = c.asked.serial;
        slot.cast = c;
        return;
    }
    if ((p == kForProbe || p == kForProbeCoarse) && c.asked.serial == g_probeSerial) {
        g_probeCast[p == kForProbe ? 0 : 1] = c;
        g_probeIn[p == kForProbe ? 0 : 1] = true;
    }
    if (p == kForMap && c.asked.serial == g_mapSerial && c.asked.index < kMapCells) {
        g_mapCast[c.asked.index] = c;
        g_mapIn[c.asked.index] = true;
    }
    // The survey round the soldier (stood.h): told to the watch, never remembered (cast from his eye's height round him, as the map's: the review's
    // reason); an odd answer finds no floor of his. Its coarse ray kept for the log.
    if (p == kForSurvey) {
        g_stood.Round(now, c.asked.serial, c.asked.index, c.result == kHitIt, c.normal[1], c.point[1]);
        return;
    }
    if (p == kForSurveyCoarse) {
        if (c.asked.serial == g_surveyCoarseSerial)
            g_surveyCoarse = c, g_surveyCoarseIn = true;
        return;
    }
    // Remembered (and so answering what's asked) unless it's odd or late, the probe's coarse ray, the map's (cast from the eye's height on its 0.5 m grid, they'd
    // answer for whatever is under them while the probe's on: the review), or cast with flags that are no longer the ones.
    if (c.result == kOdd || c.result == kLate || p == kForProbeCoarse || p == kForMap || c.asked.flags != g_flags.load(std::memory_order_relaxed))
        return;
    const Ray ray = RayOf(c, now);
    if (p == kForFeet || p == kForProbe)
        g_feet = ray;
    if (p == kForFeet)
        FeetBackLocked(c, now);
    RememberLocked(ray);
}

// One thread at a time in OnGameThread (only ever the level update's: a second one coming in meanwhile would cast nothing), so what it holds is its own.
struct Inside {
    const bool in = !g_inside.exchange(true, std::memory_order_acquire);
    ~Inside() {
        if (in)
            g_inside.store(false, std::memory_order_release);
    }
};

// A cast that faulted. The game guards its own entity ray tests against faults (01774260, its filter at 017742D7) and the cast writes nothing of the
// game's: one is most likely a passing race (the review). 5 s without casting, then on again; the third this session, or a stack whose guard page
// couldn't be put back, leaves it off for the session. OnFrame says each.
// A fan's (the solid world's) counts apart: after fanrules::kMostFaults of its own no more fans, the other rays going on as before.
void Faulted(const Cast& c) {
    if (g_inFan && !c.stackLost) {
        g_faultCode.store(c.fault, std::memory_order_relaxed);
        g_restUntil.store(GetTickCount64() + kRestMs, std::memory_order_relaxed);
        g_fanFaults.fetch_add(1, std::memory_order_release);
        return;
    }
    const int faults = g_faults.load(std::memory_order_relaxed) + 1;
    g_faultCode.store(c.fault, std::memory_order_relaxed);
    if (faults >= kMostFaults || c.stackLost) {
        g_stackLost.store(c.stackLost, std::memory_order_relaxed);
        g_dead.store(true, std::memory_order_relaxed);
    } else {
        g_restUntil.store(GetTickCount64() + kRestMs, std::memory_order_relaxed);
    }
    g_faults.store(faults, std::memory_order_release);
}

// The fan taken off to be cast: one held from a busy lock stored first; a fan asked too long ago (a load) let go of. Under g_mutex.
void TakeFanLocked(FanAsked& fan, ULONGLONG now) {
    if (g_fanHeldHave && g_fanHeldGeneration == g_generation)
        g_fanBack = g_fanHeld, g_fanNew = true;
    g_fanHeldHave = false;
    if (g_fanAsked.serial && Age(now, g_fanAsked.at) <= kStaleMs)
        fan = g_fanAsked;
    g_fanAsked = FanAsked{};
    g_fanWaiting.store(false, std::memory_order_relaxed);
}

// Whether a thing met has no detail shape at all: its detail body (a static, moving or breakable one's, +0xA4) not there, its coarse one (+0xA0) there. A
// group of meshes has a table of them, a place for each of its parts whether that has one or not (+0xD0 long, a 16-bit number): empty only where the level
// gave it no table. So this never tells of ONE part of a group (a sandbag among the street's props) that it has none: the hit doesn't say which was met.
// The game's own ray test reads the same (005D1BA0, 005D1500).
bool NoDetail(const ground::SweepHit& h) {
    uint32_t coarse = 0, detail = 1;
    if (!Pointer(h.entity))
        return false;
    if (h.what == ground::kGroup)
        return Read32(h.entity + 0xD0, detail) && !(detail & 0xFFFF);
    return Read32(h.entity + 0xA0, coarse) && Pointer(coarse) && Read32(h.entity + 0xA4, detail) && !detail;
}

// One cast of the second question's (allsolid.h).
struct BothCast {
    uint32_t world;
    bool& faulted;
    allsolid::Met operator()(const float* from, const float* to, uint32_t flags) const {
        Request q{};
        std::memcpy(q.from, from, sizeof(q.from));
        std::memcpy(q.to, to, sizeof(q.to));
        q.flags = flags;
        q.purpose = kForSweep;
        const Cast c = CastDrawn(world, q);
        if (c.result == kFaulted) {
            Faulted(c);
            faulted = true;
        }
        allsolid::Met m;
        m.fault = c.result == kFaulted;
        m.ok = c.result == kHitIt || c.result == kMissed;
        m.hit.micros = c.micros;
        if (c.result == kHitIt) {
            m.hit.hit = true;
            std::memcpy(m.hit.point, c.point, sizeof(m.hit.point));
            std::memcpy(m.hit.normal, c.normal, sizeof(m.hit.normal));
            m.hit.along = c.along, m.hit.what = c.what, m.hit.entity = c.entity, m.hit.material = c.index;
        }
        return m;
    }
};
// The coarse shapes asked for too, where the detail ones left something open, in what's left of kFanMicros: before the fan's own rays (which of them comes
// first: 0 but after a fan whose time ran out) and after them.
int AskBothFirst(uint32_t world, ground::FanAnswer& out, float& spent, bool& faulted) {
    if (g_bothForget.exchange(false, std::memory_order_relaxed))
        g_both.Forget();
    return g_both.First(out, spent, kFanMicros, g_bothLevel.load(std::memory_order_relaxed), GetTickCount64(), BothCast{world, faulted}, NoDetail);
}
void AskBoth(uint32_t world, ground::FanAnswer& out, float& spent, bool& faulted) {
    const int level = g_bothLevel.load(std::memory_order_relaxed);
    if (level <= 0 || faulted)
        return;
    g_both.Run(out, spent, kFanMicros, level, GetTickCount64(), BothCast{world, faulted}, NoDetail);
    if (std::unique_lock lock(g_bothMutex, std::try_to_lock); lock)
        g_bothTold = g_both.Told();
}

// The fan cast, each segment as a sweep is (CastOne), kFanMicros in all at most. A fault rests the casting as any other's does.
void CastFan(uint32_t world, const FanAsked& fan, ground::FanAnswer& out) {
    out = ground::FanAnswer{};
    out.serial = fan.serial;
    out.n = fan.n;
    float spent = 0.0f;
    bool faulted = false;
    for (int i = 0; i < fan.n; ++i)
        out.asked[i] = fan.segments[i], out.lost[i] = true;
    const int first = AskBothFirst(world, out, spent, faulted);
    for (int n = 0; n < fan.n; ++n) {
        const int i = (first + n) % fan.n;
        const ground::Segment& s = out.asked[i];
        if (faulted || g_both.Done(i) || spent > kFanMicros)
            continue;
        Request q{};
        std::memcpy(q.from, s.from, sizeof(q.from));
        std::memcpy(q.to, s.to, sizeof(q.to));
        q.flags = s.flags;
        q.purpose = kForSweep;
        q.serial = fan.serial;
        const Cast c = CastDrawn(world, q);
        spent += c.micros;
        if (c.result == kFaulted) {
            Faulted(c);
            faulted = true;
        }
        if (c.result == kFaulted || c.result == kOdd)
            continue;
        ground::SweepHit& h = out.hit[i];
        out.lost[i] = false;
        h.hit = c.result == kHitIt;
        h.micros = c.micros;
        if (h.hit) {
            std::memcpy(h.point, c.point, sizeof(h.point));
            std::memcpy(h.normal, c.normal, sizeof(h.normal));
            h.along = c.along;
            h.what = c.what;
            h.entity = c.entity;
            h.material = c.index;
        }
    }
    AskBoth(world, out, spent, faulted);
    g_seen.Done(GetTickCount64());
    out.at = GetTickCount64();
    out.spent = spent > kFanMicros;
}

const char* WhatText(ground::What what) {
    for (const Kind& k : kKinds)
        if (k.what == what)
            return k.name;
    return "nothing";
}

// What the second question met, said (OnFrame): each floor held on a thing not held on before, at most every 2 s; a thing with no detail shape that the detail
// ray passed, once a session; with "allsolid N log" the counts every 5 s.
void SayBoth(ULONGLONG now) {
    static uint32_t s_entity = 0, s_floors = 0, s_sides = 0;
    static ULONGLONG s_at = 0, s_logAt = 0;
    static bool s_bare = false;
    allsolid::Said t;
    {
        std::unique_lock lock(g_bothMutex, std::try_to_lock);
        if (!lock)
            return;
        t = g_bothTold;
    }
    const ground::SweepHit& h = t.last;
    if (t.bare && !s_bare) {
        s_bare = true;
        Log("Solid: note: a thing with no detail shape (%s, material %d, at %.2f %.2f %.2f) wasn't met by the detail ray: its coarse shape stops the gun and the "
            "hands instead (said once)",
            WhatText(h.what), h.material, static_cast<double>(h.point[0]), static_cast<double>(h.point[1]), static_cast<double>(h.point[2]));
    }
    if ((t.floors != s_floors || t.sides != s_sides) && h.entity != s_entity && Age(now, s_at) > 2000) {
        s_entity = h.entity, s_at = now;
        Log("Solid: %s only the coarse shapes have (%s, material %d, at %.2f %.2f %.2f) counts for the gun and the hands", t.sides != s_sides ? "a side" : "a floor",
            WhatText(h.what), h.material, static_cast<double>(h.point[0]), static_cast<double>(h.point[1]), static_cast<double>(h.point[2]));
    }
    s_floors = t.floors, s_sides = t.sides;
    if (g_bothLog.load(std::memory_order_relaxed) && Age(now, s_logAt) > 5000) {
        s_logAt = now;
        const ground::SweepHit& p = t.lastPassed;
        Log("Solid: both shapes: %u asked twice, %u left for want of time; %u floors, %u sides, %u without a detail shape held; %u sides passed by, the last %s, "
            "material %d, at %.2f %.2f %.2f",
            t.asked, t.unasked, t.floors, t.sides, t.bare, t.passed, WhatText(p.what), p.material, static_cast<double>(p.point[0]), static_cast<double>(p.point[1]),
            static_cast<double>(p.point[2]));
    }
}

// The walls nobody sees that a ray went on through, said (OnFrame): the first of each group of meshes (or thing of its own), at most every 2 s; one by its name whose
// material wasn't the hit's, once a session (its numbering would be another: it stops as before); with "unseenwalls 1 log" the counts every 5 s.
void SayUnseen(ULONGLONG now) {
    static uint32_t s_serial = 0;
    static ULONGLONG s_at = 0, s_logAt = 0;
    static bool s_other = false;
    UnseenSaid t;
    {
        std::unique_lock lock(g_unseenMutex, std::try_to_lock);
        if (!lock)
            return;
        t = g_unseenSaid;
    }
    if (t.serial != s_serial && Age(now, s_at) > 2000) {
        s_serial = t.serial, s_at = now;
        char of[64] = "a thing of its own";
        if (t.group)
            std::snprintf(of, sizeof(of), "part %d of %d, %d kinds of things", t.part, t.parts, t.members);
        Log("Solid: a wall nobody sees doesn't stop the gun, the hands or a dropped thing: %s (%s, material %d) at %.2f %.2f %.2f", t.name[0] ? t.name : "its name not read", of,
            t.material, static_cast<double>(t.at[0]), static_cast<double>(t.at[1]), static_cast<double>(t.at[2]));
    }
    if (t.told.other && !s_other) {
        s_other = true;
        Log("Solid: note: a wall nobody sees by its name has material %d in the group's own data and %d in the hit: it stops the gun and the hands as before (said once)",
            t.told.otherOwn, t.told.otherHit);
    }
    if (g_unseenLog.load(std::memory_order_relaxed) && Age(now, s_logAt) > 5000) {
        s_logAt = now;
        Log("Solid: walls nobody sees: %u passed, %u of them by their material; %u not passed, their name alone being such a wall's", t.told.passed, t.told.byMaterial, t.told.other);
    }
}

#include "groundjudge.inl"

// Right after the lists are flushed (lists: theirs, groundat 0) or the level's update is over (level: it, groundat 1): what's asked for, cast.
void OnGameThread(uintptr_t lists, uintptr_t level) {
    if (!g_on.load(std::memory_order_relaxed) || g_dead.load(std::memory_order_relaxed))
        return;
    g_levelThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    const Inside inside{};
    if (!inside.in || (g_queuedCount.load(std::memory_order_relaxed) == 0 && g_heldCount == 0 && !g_fanWaiting.load(std::memory_order_relaxed) && !g_judge.load(std::memory_order_relaxed)))
        return;
    // Resting after a fault.
    if (const ULONGLONG rest = g_restUntil.load(std::memory_order_relaxed); rest && GetTickCount64() < rest)
        return;
    // The client's world as read, the one whose lists were just flushed or whose level this is.
    uint32_t world = 0, vtable = 0, caster = 0, worldLists = 0;
    if (!Read32(kWorldAt, world) || !world)
        return;
    if (!Read32(world, vtable) || vtable != kWorldVtable || !Read32(world + kCasterAt, caster) || caster != kCasterVtable ||
        !Read32(world + kListsAt, worldLists) || !worldLists) {
        g_oddWorld.store(world, std::memory_order_relaxed);
        return;
    }
    if (lists && lists != worldLists)
        return;
    if (level) {
        uint32_t levelWorld = 0;
        if (!Read32(level + kLevelWorldAt, levelWorld) || levelWorld != world)
            return;
    }
    Request todo[kTakenMost];
    FanAsked fan;
    uint32_t generation = 0;
    int n = 0;
    {
        // The lock's never waited for on the game's thread: the render thread holds it in every Down, in SetEye and in OnFrame, and a wait here would be a
        // hitch in the game's frame (the review). Busy, nothing's cast this frame: what's asked for waits a frame.
        std::unique_lock lock(g_mutex, std::try_to_lock);
        if (!lock.owns_lock())
            return;
        for (int i = 0; i < g_heldCount; ++i)
            StoreLocked(g_held[i], g_heldGeneration, g_heldAt);
        g_heldCount = 0;
        generation = g_generation;
        n = TakeLocked(todo, GetTickCount64());
        TakeFanLocked(fan, GetTickCount64());
    }
    if (!n && !fan.n) {
        JudgeOnGameThread(world);
        return;
    }
    Cast done[kTakenMost];
    int cast = 0;
    float wayMicros = 0.0f;
    g_lookMicros = 0.0f;
    const auto isWay = [](const Request& q) { return q.purpose == kForWay && !(q.to[1] - q.from[1] > 10.0f); };  // (10 m up: the look for a roof over him, no thing's way)
    const auto isDown = [](const Request& q) { return q.purpose == kForAsker && !q.bare; };
    solidpropsrun::Begin(worldLists, todo, n, fan, isWay, isDown);  // (what the game's physics doesn't know, asked beside its rays: solidprops.h)
    while (cast < n) {
        if (todo[cast].purpose == kForWay && wayMicros > kWayMicros) {  // (the loose things' time is up: these are lost, asked again)
            done[cast] = Cast{};
            done[cast].asked = todo[cast];
            done[cast++].result = kLate;
            continue;
        }
        done[cast] = CastBoth(world, todo[cast]);
        if (todo[cast].named && done[cast].result == kHitIt)
            done[cast].floor = FloorOf(done[cast]);
        done[cast].prop = solidpropsrun::Meet(done[cast], isWay(todo[cast]), isDown(todo[cast]), kHitIt, kMissed);
        if (todo[cast].purpose == kForWay)
            wayMicros += done[cast].micros + done[cast].more;
        if (done[cast++].result == kFaulted) {
            Faulted(done[cast - 1]);
            fan.n = 0;  // (resting now: nothing more cast)
            break;
        }
    }
    ground::FanAnswer fanned;
    if (fan.n) {
        g_inFan = true;
        CastFan(world, fan, fanned);
        g_inFan = false;
        solidpropsrun::MeetFan(fanned);
    }
    JudgeOnGameThread(world);  // (weapon.txt "solidjudge": its own rays, nobody else's touched)
    solidpropsrun::End();
    // Stamped with when they were cast, and stored; the lock busy, held for the next time it's had (the casts before then wait for it).
    const ULONGLONG castAt = GetTickCount64();
    {
        std::unique_lock lock(g_mutex, std::try_to_lock);
        if (lock.owns_lock()) {
            for (int i = 0; i < cast; ++i)
                StoreLocked(done[i], generation, castAt);
            if (fanned.n && generation == g_generation)
                g_fanBack = fanned, g_fanNew = true;
        } else {
            std::copy(done, done + cast, g_held);
            g_heldCount = cast;
            g_heldGeneration = generation;
            g_heldAt = castAt;
            if (fanned.n) {
                g_fanHeld = fanned;
                g_fanHeldGeneration = generation;
                g_fanHeldHave = true;
                g_fanWaiting.store(true, std::memory_order_relaxed);
            }
        }
    }
    g_firstCast.store(true, std::memory_order_relaxed);
}

void __fastcall FlushHook(void* lists, void* edx, uint32_t now) {
    g_flush(lists, edx, now);
    const auto back = reinterpret_cast<uintptr_t>(_ReturnAddress());
    if ((back == kStepFlushBack || back == kLevelFlushBack) && g_where.load(std::memory_order_relaxed) == 0)
        OnGameThread(reinterpret_cast<uintptr_t>(lists), 0);
}

// groundat 1, for a test only: the physics' step has come back without waiting for its new jobs (01882DEA-01882E01), so these casts run beside them;
// quiet only with the physics paused.
void __fastcall LevelHook(void* level, void* edx, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) {
    g_level(level, edx, a, b, c, d, e);
    if (g_where.load(std::memory_order_relaxed) == 1)
        OnGameThread(0, reinterpret_cast<uintptr_t>(level));
}

// The census: each of the game's own casts counted by its thread, its own left out. On whatever thread the game casts from: atomics only.
void Count(DWORD thread, bool client, bool byInterface) {
    for (Counted& c : g_counted) {
        DWORD seen = c.thread.load(std::memory_order_relaxed);
        if (seen == 0 && c.thread.compare_exchange_strong(seen, thread, std::memory_order_relaxed))
            seen = thread;
        if (seen == thread) {
            (client ? c.client : c.other).fetch_add(1, std::memory_order_relaxed);
            if (byInterface)
                c.byInterface.fetch_add(1, std::memory_order_relaxed);
            return;
        }
    }
    g_countedRest.fetch_add(1, std::memory_order_relaxed);
}

bool __fastcall CastHook(void* world, void* edx, const char* name, int plain, const Vec4* from, const Vec4* to, GameHit* hit, uint32_t flags,
                         const void* leaveOut) {
    if (g_counting.load(std::memory_order_relaxed)) {
        const DWORD thread = GetCurrentThreadId();
        if (g_ourCast.load(std::memory_order_relaxed) != thread)
            Count(thread, reinterpret_cast<uintptr_t>(world) == g_censusWorld.load(std::memory_order_relaxed), false);
    }
    return g_castOriginal(world, edx, name, plain, from, to, hit, flags, leaveOut);
}

// The caster's own copy of the cast, by its interface: the caster is the world's +0x840. Neither calls the other (their calls go to the same helpers of
// the lists'), so nothing's counted twice.
bool __fastcall InterfaceCastHook(void* caster, void* edx, const char* name, const Vec4* from, const Vec4* to, GameHit* hit, uint32_t flags,
                                  const void* leaveOut) {
    if (g_counting.load(std::memory_order_relaxed)) {
        const DWORD thread = GetCurrentThreadId();
        if (g_ourCast.load(std::memory_order_relaxed) != thread)
            Count(thread, reinterpret_cast<uintptr_t>(caster) - kCasterAt == g_censusWorld.load(std::memory_order_relaxed), true);
    }
    return g_interfaceOriginal(caster, edx, name, from, to, hit, flags, leaveOut);
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The askers' side: what's known.

// Whether a ray cast within 4 cm of a point at `at` answers for it looking howFar down: cast from no lower than it (2 cm let off), and the surface it
// found under it (3 cm into it still counts, as a thing lying there may be; from deeper, the ray it asks for finds the next surface down: callers ask
// from a thing's top or its last place, the review's item 14), or nothing found all the way down as far as asked.
bool Covers(const Ray& r, const float* at, float howFar) {
    if (at[1] > r.from[1] + 0.02f)
        return false;
    if (!r.found)
        return at[1] - howFar >= r.from[1] - r.reach - 0.01f;
    return at[1] >= PlaneHeight(r, at[0], at[2]) - 0.03f;
}

// The newest ray cast within 4 cm of the point that answers for it, found something or not (the review: any ray of its 25 cm column answered, firm).
// Under g_mutex. bare: only the game's own shapes count; else no ray that asked for those alone.
const Ray* KnownLocked(const float* at, float howFar, ULONGLONG now, bool bare) {
    const int cx = CellOf(at[0]), cz = CellOf(at[2]);
    const Ray* best = nullptr;
    for (const Ray& r : g_rays) {
        if (!Around(r, cx, cz) || !Exact(r.from, at) || !Fresh(r, now) || !Covers(r, at, howFar) || (bare ? r.prop : r.bare))
            continue;
        if (!best || r.at > best->at)
            best = &r;
    }
    return best;
}

// Meanwhile: the nearest ray cast round it, in its own column or one beside it, whose ground (facing up) is under the point and not far below it, cast
// from about its height. Under g_mutex.
const Ray* NearLocked(const float* at, float howFar, ULONGLONG now, bool bare) {
    const int cx = CellOf(at[0]), cz = CellOf(at[2]);
    const Ray* best = nullptr;
    float bestDistance = 0.0f;
    for (const Ray& r : g_rays) {
        if (!Around(r, cx, cz) || !r.found || !Fresh(r, now) || r.normal[1] < 0.3f || at[1] > r.from[1] + 0.5f || (bare ? r.prop : r.bare))
            continue;
        const float h = PlaneHeight(r, at[0], at[2]);
        if (at[1] < h - 0.03f || at[1] - h > howFar + 0.25f)
            continue;
        const float dx = at[0] - r.from[0], dz = at[2] - r.from[2], distance = dx * dx + dz * dz;
        if (!best || distance < bestDistance)
            best = &r, bestDistance = distance;
    }
    return best;
}

void FillLocked(Hit& out, const Ray& r, const float* at, Source source) {
    out.point[0] = at[0];
    out.point[1] = PlaneHeight(r, at[0], at[2]);
    out.point[2] = at[2];
    if (r.normal[1] < 0.3f)
        std::memcpy(out.point, r.point, sizeof(out.point));
    std::memcpy(out.normal, r.normal, sizeof(out.normal));
    out.material = r.material;
    out.what = r.what;
    out.source = source;
}

// The soldier's feet: the last ray under the eye while it's fresh and near (its plane within 0.5 m of where it hit; beyond, its height, flat: the review,
// its slope carried 4 m), or the eye less its height for the stance; not for a point well below them. Under g_mutex.
bool FeetLocked(const float* at, ULONGLONG now, Hit& out) {
    if (g_feet.at && g_feet.found && Age(now, g_feet.at) < 3000 && g_feet.normal[1] >= 0.3f) {
        const float dx = at[0] - g_feet.point[0], dz = at[2] - g_feet.point[2], distance = dx * dx + dz * dz;
        const bool sloped = distance <= kFeetSlope * kFeetSlope;
        const float y = sloped ? PlaneHeight(g_feet, at[0], at[2]) : g_feet.point[1];
        if (distance < 16.0f && at[1] >= y - 0.5f) {
            FillLocked(out, g_feet, at, ground::kFeet);
            if (!sloped) {
                out.point[1] = y;
                out.normal[0] = 0.0f, out.normal[1] = 1.0f, out.normal[2] = 0.0f;
            }
            return true;
        }
    }
    if (g_eyeAt && Age(now, g_eyeAt) < 1000) {
        const float y = g_eye[1] - kEyeHeight[g_stance];
        const float dx = at[0] - g_eye[0], dz = at[2] - g_eye[2];
        if (dx * dx + dz * dz < 16.0f && at[1] >= y - 0.5f) {
            out = Hit{};
            out.point[0] = at[0], out.point[1] = y, out.point[2] = at[2];
            out.source = ground::kFeet;
            return true;
        }
    }
    return false;
}

// A ray asked for, unless one that will most likely answer for it is asked for already: within 4 cm of it, from no lower, reaching at least half as far
// below it (what it finds answers for every point above it there; a thing falling asks a little lower each frame). The feet's carry the soldier's
// steadiness as it was asked (stood.h). Under g_mutex.
void EnqueueLocked(const float* from, float reach, uint32_t flags, Purpose purpose, uint8_t index, uint32_t serial, ULONGLONG now, bool steady, float feet, bool bare) {
    if (purpose == kForAsker)
        for (int i = 0; i < g_queued; ++i) {
            const Request& q = g_queue[i];
            if (q.purpose == kForAsker && Exact(q.from, from) && q.flags == flags && q.bare == bare && q.from[1] >= from[1] - 0.02f &&
                q.from[1] - q.reach <= from[1] - 0.5f * reach)
                return;
        }
    if (g_queued == kQueueSize) {
        // Full: a loose thing's waits for the next frame (and a survey's, which asks only with room for all of it); the probe's and the feet's make
        // room by letting the oldest loose thing's go.
        if (purpose == kForAsker || purpose == kForMap || purpose == kForSurvey || purpose == kForSurveyCoarse)
            return;
        int oldest = -1;
        for (int i = 0; i < g_queued; ++i)
            if ((g_queue[i].purpose == kForAsker || g_queue[i].purpose == kForMap) && (oldest < 0 || g_queue[i].at < g_queue[oldest].at))
                oldest = i;
        if (oldest < 0)
            return;
        g_queue[oldest] = g_queue[--g_queued];
    }
    Request& q = g_queue[g_queued++];
    std::memcpy(q.from, from, sizeof(q.from));
    q.reach = std::clamp(reach, 0.05f, kMostReach);
    q.flags = flags;
    q.purpose = purpose;
    q.index = index;
    q.serial = serial;
    q.at = now;
    q.steady = steady;
    q.feet = feet;
    q.bare = bare;
    g_queuedCount.store(g_queued, std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The render thread: the checks, the hooks, what's asked for each frame, the log.

bool Verify() {
    // A level first: before one, the game's code may still be being unpacked, and there's no world to cast in anyway.
    uint32_t world = 0;
    if (!Read32(kWorldAt, world) || !world)
        return false;
    uint32_t vtable = 0, caster = 0, first = 0;
    if (!Read32(world, vtable) || vtable != kWorldVtable || !Read32(world + kCasterAt, caster) || caster != kCasterVtable || !Read32(kCasterVtable, first) ||
        first != kCasterFirst) {
        // A level ending just then (its pointer goes before its world does), or one still being built (looked at from its load on), isn't a world that
        // isn't as read: only the same one, odd for kOddMs, is.
        static uint32_t s_odd = 0;
        static ULONGLONG s_since = 0;
        const ULONGLONG now = GetTickCount64();
        uint32_t still = 0;
        if (!Read32(kWorldAt, still) || still != world) {
            s_odd = 0;
            return false;
        }
        if (s_odd != world) {
            s_odd = world;
            s_since = now;
            return false;
        }
        if (now - s_since < kOddMs)
            return false;
        char why[200];
        snprintf(why, sizeof(why), "the client's world isn't as read (at %08X: its vtable %08X, its ray caster's %08X, that one's first slot %08X)", world,
                 vtable, caster, first);
        Fail(why);
        return false;
    }
    for (const Code& c : kCode)
        if (!SameHash(c)) {
            char why[160];
            snprintf(why, sizeof(why), "the game's code isn't as read: %s (%u bytes at %08X)", c.what, c.size, static_cast<unsigned>(c.at));
            Fail(why);
            return false;
        }
    for (const Bytes& b : kBytes)
        if (!SameBytes(b.at, b.bytes, b.size)) {
            char why[160];
            snprintf(why, sizeof(why), "the game's code isn't as read: %s (at %08X)", b.what, static_cast<unsigned>(b.at));
            Fail(why);
            return false;
        }
    QueryPerformanceFrequency(&g_ticksPerSecond);
    g_verified = true;
    uint32_t lists = 0;
    Read32(world + kListsAt, lists);
    Log("Ground: the game's code is as read (the ray cast, the lists' flush, the physics step, the level's update, the world's constructor); the client's "
        "world at %08X, its lists at %08X",
        world, lists);
    return true;
}

// One of the game's functions hooked, its first bytes looked at again just before (nothing else of the mod's hooks these). original is set before the
// hook goes on: the game's thread may come through straight away.
bool HookOne(const gamebuild::Va& at, const uint8_t* start, size_t size, void* detour, void** original, const char* what) {
    char why[160];
    if (!SameBytes(at, start, size)) {
        snprintf(why, sizeof(why), "%s isn't as read any more (at %08X)", what, static_cast<unsigned>(at));
        Fail(why);
        return false;
    }
    void* trampoline = nullptr;
    if (MH_CreateHook(gamebuild::Ptr(at), detour, &trampoline) != MH_OK || !trampoline) {
        snprintf(why, sizeof(why), "%s couldn't be hooked", what);
        Fail(why);
        return false;
    }
    *original = trampoline;
    if (MH_EnableHook(gamebuild::Ptr(at)) != MH_OK) {
        MH_RemoveHook(gamebuild::Ptr(at));
        *original = nullptr;
        snprintf(why, sizeof(why), "%s's hook couldn't be turned on", what);
        Fail(why);
        return false;
    }
    return true;
}

// The hook where it casts, for groundat 0 or 1 (each put on when it's first wanted; neither taken off: the other's casts are left out).
bool HookWhere() {
    const int where = g_where.load(std::memory_order_relaxed);
    if (where == 0 && !g_flushHooked) {
        if (!HookOne(kFlushAt, kFlushStart, sizeof(kFlushStart), reinterpret_cast<void*>(&FlushHook), reinterpret_cast<void**>(&g_flush), "the lists' flush"))
            return false;
        g_flushHooked = true;
        Log("Ground: casting in the client level's update, right after it has flushed its lists and before its physics' step starts (groundat 0)");
    }
    if (where == 1 && !g_levelHooked) {
        if (!HookOne(kLevelUpdateAt, kLevelStart, sizeof(kLevelStart), reinterpret_cast<void*>(&LevelHook), reinterpret_cast<void**>(&g_level),
                     "the level's update"))
            return false;
        g_levelHooked = true;
        Log("Ground: casting at the end of the client level's update (groundat 1, for a test only: its physics' new step runs in its jobs then, quiet only "
            "with the physics paused)");
    }
    return true;
}

// The census, while the probe's on: the game's own casts counted by thread for 10 s (less if the probe or ground goes off first, the review: it was left
// counting for the session), by the cast and by the caster's own copy of it (0119A0B0: it never calls the cast, so the cast's hook alone could count
// too few, or none). Their hooks are on for the count alone: made the first time, each one's code looked at whole and byte for byte before it goes on,
// taken off after with MH_DisableHook, never MH_RemoveHook (a game thread may be inside a trampoline then: it's never let go of). Either failing leaves
// the other's count, and the rest, as it is.
const char* ThreadLabel(DWORD thread) {
    if (thread && thread == g_levelThread.load(std::memory_order_relaxed))
        return " (the level's update: where these are cast)";
    if (thread && thread == g_renderThread.load(std::memory_order_relaxed))
        return " (the render thread)";
    if (thread && thread == g_eyeThread.load(std::memory_order_relaxed))
        return " (where the eye comes from)";
    return "";
}

// One of the census's hooks. The render thread's own.
struct CensusHook {
    const Code* code;      // its whole function
    const uint8_t* start;  // its first bytes (MinHook's jump goes over the first 6)
    size_t size;
    void* detour;
    void** original;  // set before the hook first goes on: the game's threads may come through straight away
    const char* what;
    bool made = false, on = false, broken = false;
};
CensusHook g_castCensus{&kCode[0], kCastStart, sizeof(kCastStart), reinterpret_cast<void*>(&CastHook), reinterpret_cast<void**>(&g_castOriginal),
                        "the cast"};
CensusHook g_interfaceCensus{&kInterfaceCode, kInterfaceStart, sizeof(kInterfaceStart), reinterpret_cast<void*>(&InterfaceCastHook),
                             reinterpret_cast<void**>(&g_interfaceOriginal), "the caster's copy of the cast"};

// On for a count. Its code is looked at each time (while it's off its bytes are the game's own again); not as read, or not hookable, it's said once and
// never tried again.
bool CensusOn(CensusHook& h) {
    if (h.on)
        return true;
    if (h.broken)
        return false;
    void* const at = gamebuild::Ptr(h.code->at);
    const char* failed = nullptr;
    if (!SameBytes(h.code->at, h.start, h.size) || !SameHash(*h.code)) {
        failed = "its code isn't as read";
    } else if (!h.made) {
        void* trampoline = nullptr;
        if (MH_CreateHook(at, h.detour, &trampoline) != MH_OK || !trampoline) {
            failed = "it couldn't be hooked";
        } else {
            *h.original = trampoline;
            h.made = true;
        }
    }
    if (!failed && MH_EnableHook(at) != MH_OK)
        failed = "its hook couldn't be turned on";
    if (failed) {
        h.broken = true;
        Log("Ground: the game's own casts by %s can't be counted (%s, at %08X); the rest goes on", h.what, failed, static_cast<unsigned>(h.code->at));
        return false;
    }
    h.on = true;
    return true;
}

// Off after a count: MH_DisableHook puts the game's own first bytes back; the trampoline stays.
void CensusOff(CensusHook& h) {
    if (!h.on)
        return;
    if (MH_DisableHook(gamebuild::Ptr(h.code->at)) != MH_OK) {
        Log("Ground: the census's hook on %s couldn't be turned off: left on, counting nothing (tried again after the next count)", h.what);
        return;
    }
    h.on = false;
}

void StartCount(ULONGLONG now) {
    const bool cast = CensusOn(g_castCensus), byInterface = CensusOn(g_interfaceCensus);
    if (!cast && !byInterface)
        return;
    for (Counted& c : g_counted) {
        c.thread.store(0, std::memory_order_relaxed);
        c.client.store(0, std::memory_order_relaxed);
        c.other.store(0, std::memory_order_relaxed);
        c.byInterface.store(0, std::memory_order_relaxed);
    }
    g_countedRest.store(0, std::memory_order_relaxed);
    g_countFrom = now;
    g_countUntil = now + kCountMs;
    g_countedWhat = cast && byInterface ? ""
                    : cast              ? " (by the cast alone: its copy by the caster's interface can't be counted)"
                                        : " (by the caster's copy alone: the cast itself can't be counted)";
    g_counting.store(true, std::memory_order_relaxed);
    Log("Ground: counting the game's own ray casts by thread for 10 s%s", g_countedWhat);
}

// The count over: at its 10 s, or sooner (why: the probe or ground went off). Its hooks off, and what it counted said.
void EndCount(ULONGLONG now, const char* why) {
    g_counting.store(false, std::memory_order_relaxed);
    CensusOff(g_castCensus);
    CensusOff(g_interfaceCensus);
    char line[1600] = {};
    int used = 0, threads = 0;
    uint32_t all = 0;
    for (const Counted& c : g_counted) {
        const DWORD thread = c.thread.load(std::memory_order_relaxed);
        if (!thread)
            continue;
        const uint32_t client = c.client.load(std::memory_order_relaxed), other = c.other.load(std::memory_order_relaxed),
                       byInterface = c.byInterface.load(std::memory_order_relaxed);
        all += client + other;
        ++threads;
        Append(line, sizeof(line), used, "%s thread %lu%s %u in the client's world, %u in another", threads > 1 ? ";" : "", static_cast<unsigned long>(thread),
               ThreadLabel(thread), client, other);
        if (byInterface)
            Append(line, sizeof(line), used, " (%u of them by the caster's interface)", byInterface);
    }
    const uint32_t rest = g_countedRest.load(std::memory_order_relaxed);
    const double seconds = static_cast<double>(now - g_countFrom) / 1000.0;
    char when[96];
    if (why)
        snprintf(when, sizeof(when), "in %.1f s (%s: the count stopped there)", seconds, why);
    else
        snprintf(when, sizeof(when), "in %.0f s", seconds);
    Log("Ground: %s the game cast %u rays of its own on %d thread%s:%s%s%s; its rays here cast on thread %lu, asked for on %lu, the eye given on %lu, the "
        "render thread %lu",
        when, all + rest, threads, threads == 1 ? "" : "s", threads ? line : " none", rest ? " (and more threads than counted)" : "", g_countedWhat,
        static_cast<unsigned long>(g_levelThread.load(std::memory_order_relaxed)), static_cast<unsigned long>(g_askThread.load(std::memory_order_relaxed)),
        static_cast<unsigned long>(g_eyeThread.load(std::memory_order_relaxed)), static_cast<unsigned long>(g_renderThread.load(std::memory_order_relaxed)));
}

void Census(ULONGLONG now) {
    if (g_counting.load(std::memory_order_relaxed)) {
        if (now >= g_countUntil)
            EndCount(now, nullptr);
        return;
    }
    if (g_censusWanted.exchange(false, std::memory_order_relaxed))
        StartCount(now);
}

// The client's world changing: what was known of the last one let go of.
void WatchWorld() {
    uint32_t world = 0;
    Read32(kWorldAt, world);
    g_censusWorld.store(world, std::memory_order_relaxed);
    if (world == g_worldWatched)
        return;
    const uint32_t was = g_worldWatched;
    g_worldWatched = world;
    {
        std::lock_guard lock(g_mutex);
        ForgetLocked();
    }
    if (!g_verified)
        return;
    if (world) {
        uint32_t lists = 0;
        Read32(world + kListsAt, lists);
        Log("Ground: the client's world at %08X, its lists at %08X%s", world, lists, was ? " (another level)" : "");
    } else {
        Log("Ground: the client's world is gone (the level's ending): what was known of it is let go of");
    }
}

const char* KindName(uint32_t vtable) {
    const Kind* k = KindOf(vtable);
    return k ? k->name : "something else";
}

void SayCast(const char* what, const Cast& c, const float* eye, float reach, const char* more) {
    if (c.result == kMissed) {
        Log("Ground: %s: nothing within %.1f m, %.0f us%s", what, reach, c.micros, more);
    } else if (c.result == kOdd && c.vtable == kHalfMadeVtable) {
        Log("Ground: %s: an entity half built or half taken apart (entity %08X, vtable %08X), not used, %.0f us%s", what, c.entity, c.vtable, c.micros, more);
    } else if (c.result == kOdd) {
        Log("Ground: %s: an odd answer (a point or normal that isn't one), %.0f us%s", what, c.micros, more);
    } else {
        Log("Ground: %s: %.2f m below the eye (y %.2f), normal %.2f %.2f %.2f, material %d (its record at %08X), physics material %d, %s (entity %08X, vtable %08X), along %.3f, "
            "%.0f us%s",
            what, eye[1] - c.point[1], c.point[1], c.normal[0], c.normal[1], c.normal[2], c.index, c.material, c.physics, KindName(c.vtable), c.entity, c.vtable,
            c.along, c.micros, more);
    }
}

// The probe's two rays as they come in (or a second on, what hasn't).
void SayProbe(ULONGLONG now) {
    Cast cast[2];
    bool in[2];
    float eye[3];
    int stance;
    uint32_t serial;
    {
        std::lock_guard lock(g_mutex);
        serial = g_probeSerial;
        if (!serial || serial == g_probeSaid || (!(g_probeIn[0] && g_probeIn[1]) && now - g_probeAsked < 1000))
            return;
        g_probeSaid = serial;
        cast[0] = g_probeCast[0], cast[1] = g_probeCast[1];
        in[0] = g_probeIn[0], in[1] = g_probeIn[1];
        std::memcpy(eye, g_probeEye, sizeof(eye));
        stance = g_probeStance;
    }
    if (!in[0] && !in[1]) {
        Log("Ground: probe from the eye at %.2f %.2f %.2f: no ray cast within a second (the level's flush hasn't come by: its physics paused? groundat 1, "
            "for a test only, casts at the end of its update instead; or resting after a fault)",
            eye[0], eye[1], eye[2]);
        return;
    }
    char what[96], more[64];
    snprintf(what, sizeof(what), "probe (0x%02X) from the eye at %.2f %.2f %.2f", g_flags.load(std::memory_order_relaxed), eye[0], eye[1], eye[2]);
    snprintf(more, sizeof(more), "; the stance would say %.2f m", kEyeHeight[stance]);
    if (in[0])
        SayCast(what, cast[0], eye, kProbeReach, more);
    snprintf(what, sizeof(what), "probe (0x%02X), the same ray", kCoarseFlags);
    if (in[1])
        SayCast(what, cast[1], eye, kProbeReach, "");
}

// The map round the eye once it's all in (or two seconds on): each cell's ground in cm over the ground under the eye.
void SayMap(ULONGLONG now) {
    Cast cast[kMapCells];
    bool in[kMapCells];
    float eye[3];
    {
        std::lock_guard lock(g_mutex);
        if (!g_mapSerial || g_mapSerial == g_mapSaid)
            return;
        int count = 0;
        for (bool b : g_mapIn)
            count += b;
        if (count < kMapCells && now - g_mapAsked < 3000)
            return;
        g_mapSaid = g_mapSerial;
        std::copy(std::begin(g_mapCast), std::end(g_mapCast), cast);
        std::copy(std::begin(g_mapIn), std::end(g_mapIn), in);
        std::memcpy(eye, g_mapEye, sizeof(eye));
    }
    const int middle = kMapCells / 2;
    const bool base = in[middle] && cast[middle].result == kHitIt;
    const float under = base ? cast[middle].point[1] : eye[1] - kEyeHeight[0];
    Log("Ground: heights round the eye at %.2f %.2f %.2f, in cm over the ground under it (y %.2f%s), %.1f m apart; rows from z %+.1f to %+.1f m, each from x "
        "%+.1f to %+.1f m; -- nothing within %.0f m, ?? not cast",
        eye[0], eye[1], eye[2], under, base ? "" : ", the stance's", kMapStep, -kMapStep * (kMapSide / 2), kMapStep * (kMapSide / 2),
        -kMapStep * (kMapSide / 2), kMapStep * (kMapSide / 2), kMapReach);
    for (int row = 0; row < kMapSide; ++row) {
        char line[200] = {};
        int used = 0;
        for (int column = 0; column < kMapSide; ++column) {
            const Cast& c = cast[row * kMapSide + column];
            if (!in[row * kMapSide + column])
                Append(line, sizeof(line), used, "    ??");
            else if (c.result != kHitIt)
                Append(line, sizeof(line), used, "    --");
            else
                Append(line, sizeof(line), used, " %+5.0f", (c.point[1] - under) * 100.0f);
        }
        Log("Ground:  %s", line);
    }
}

// A survey's verdict round the soldier (stood.h): a floor the rays don't see, kept (said again 3 m on, or 10 s on), or an edge of one they do (once in
// 30 s); the coarse meshes' ray from his eye with the first. The render thread's.
void SayStood(ULONGLONG now, const stood::Verdict& v, const Cast& coarse, bool coarseIn, int prints) {
    char eyeRay[96];
    if (v.eyeFound)
        snprintf(eyeRay, sizeof(eyeRay), "found a floor %.2f m below his feet", v.feet - v.eyeY);
    else
        snprintf(eyeRay, sizeof(eyeRay), "found nothing within %.0f m", kProbeReach);
    if (!v.unseen) {
        if (g_edgeSaidAt && now - g_edgeSaidAt < 30000)
            return;
        g_edgeSaidAt = now;
        Log("Ground: the ray down from the soldier's eye (at %.2f %.2f %.2f) %s, but %d of the %d rays %.1f m round him found his floor (y %.2f): an "
            "edge he stands at, nothing kept",
            v.eye[0], v.eye[1], v.eye[2], eyeRay, v.atFeet, stood::kRound, stood::kRoundAt, v.feet);
        return;
    }
    const float dx = v.eye[0] - g_stoodSaidEye[0], dz = v.eye[2] - g_stoodSaidEye[2];
    if (g_stoodSaidAt && now - g_stoodSaidAt < 10000 && dx * dx + dz * dz < 9.0f)
        return;
    g_stoodSaidAt = now;
    std::memcpy(g_stoodSaidEye, v.eye, sizeof(g_stoodSaidEye));
    Log("Ground: no floor the game's ray cast sees under the soldier (his eye at %.2f %.2f %.2f, his feet at y %.2f): the ray down from his eye %s, %d "
        "of the %d rays %.1f m round him found his floor; where he stands is kept as the floor for what's let go of within %.1f m of it (%d places kept)",
        v.eye[0], v.eye[1], v.eye[2], v.feet, eyeRay, v.atFeet, stood::kRound, stood::kRoundAt, stood::kReach, prints);
    if (coarseIn) {
        char what[96];
        snprintf(what, sizeof(what), "the same ray down from his eye with the coarse meshes (0x%02X)", kCoarseFlags);
        SayCast(what, coarse, v.eye, kProbeReach, "");
    }
}

// Once a second with the probe on, every 10 s otherwise (when anything happened): the rays cast and the answers given.
void SayTally(ULONGLONG now, int probe) {
    if (now - g_lastTally < (probe > 0 ? 1000u : 10000u))
        return;
    const double seconds = g_lastTally ? static_cast<double>(now - g_lastTally) / 1000.0 : 1.0;
    g_lastTally = now;
    Tally t;
    {
        std::lock_guard lock(g_mutex);
        t = g_tally;
        g_tally = Tally{};
    }
    uint32_t answers = 0;
    for (uint32_t a : t.answers)
        answers += a;
    if (!t.casts && !answers)
        return;
    char more[200] = "";
    if (t.moreCasts || t.late)
        snprintf(more, sizeof(more), " (and %u with the coarse shapes and round them, %.0f us in all, at most %.0f for one ray; %u rays left for want of time)", t.moreCasts, t.more,
                 static_cast<double>(t.moreMost), t.late);
    const uint32_t stoodAnswers = t.answers[ground::kStood];
    answers -= stoodAnswers;  // (each given in place of one of the others)
    Log("Ground: in the last %.0f s, %u rays cast on thread %lu (%.0f us each, at most %.0f), %u hit, %u odd%s; %u answers asked on thread %lu: %u from a ray "
        "here, %u from one beside, %u the feet, %u nothing below, %u not known yet; %u given the floor the soldier stood on in their place (where the rays "
        "see none)",
        seconds, t.casts, static_cast<unsigned long>(g_levelThread.load(std::memory_order_relaxed)), t.casts ? t.micros / t.casts : 0.0,
        static_cast<double>(t.most), t.hits, t.odd, more, answers, static_cast<unsigned long>(g_askThread.load(std::memory_order_relaxed)),
        t.answers[ground::kRay], t.answers[ground::kNear], t.answers[ground::kFeet], t.answers[ground::kNothing], t.answers[ground::kNone], stoodAnswers);
}

}  // namespace

namespace ground {

uint32_t Sweep(const float* from, const float* to, uint32_t flags) {
    if (!from || !to || !Finite3(from) || !Finite3(to) || !g_on.load(std::memory_order_relaxed) || g_dead.load(std::memory_order_relaxed))
        return 0;
    g_wanted.store(true, std::memory_order_relaxed);
    g_askThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    std::lock_guard lock(g_mutex);
    const ULONGLONG now = GetTickCount64();
    g_lastAsked.store(now, std::memory_order_relaxed);
    if (g_queued == kQueueSize) {
        // Full: room made by letting the oldest loose thing's or map's ray go (as the feet's and the probe's are).
        int oldest = -1;
        for (int i = 0; i < g_queued; ++i)
            if ((g_queue[i].purpose == kForAsker || g_queue[i].purpose == kForMap) && (oldest < 0 || g_queue[i].at < g_queue[oldest].at))
                oldest = i;
        if (oldest < 0)
            return 0;
        g_queue[oldest] = g_queue[--g_queued];
    }
    if (++g_sweepSerial == 0)
        g_sweepSerial = 1;
    Request& q = g_queue[g_queued++];
    q = Request{};
    std::memcpy(q.from, from, sizeof(q.from));
    std::memcpy(q.to, to, sizeof(q.to));
    q.reach = 0.0f;
    q.flags = flags;
    q.purpose = kForSweep;
    q.serial = g_sweepSerial;
    q.at = now;
    g_queuedCount.store(g_queued, std::memory_order_relaxed);
    return g_sweepSerial;
}

uint32_t Way(const float* from, const float* to, uint32_t flags, bool named) {
    if (!from || !to || !Finite3(from) || !Finite3(to) || !g_on.load(std::memory_order_relaxed) || g_dead.load(std::memory_order_relaxed))
        return 0;
    const float d[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
    if (!(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] >= 0.01f * 0.01f))
        return 0;  // (the cast divides by the length)
    const ULONGLONG now = GetTickCount64();
    if (const ULONGLONG rest = g_restUntil.load(std::memory_order_relaxed); rest && now < rest)
        return 0;
    g_wanted.store(true, std::memory_order_relaxed);
    g_askThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    std::lock_guard lock(g_mutex);
    g_lastAsked.store(now, std::memory_order_relaxed);
    int ways = 0;
    for (int i = 0; i < g_queued; ++i)
        ways += g_queue[i].purpose == kForWay;
    if (ways >= kWayQueued || g_queued >= kQueueSize - 12)
        return 0;  // (room left for the others')
    if (++g_sweepSerial == 0)
        g_sweepSerial = 1;
    Request& q = g_queue[g_queued++];
    q = Request{};
    std::memcpy(q.from, from, sizeof(q.from));
    std::memcpy(q.to, to, sizeof(q.to));
    q.flags = flags;
    q.purpose = kForWay;
    q.named = named;
    q.serial = g_sweepSerial;
    q.at = now;
    g_queuedCount.store(g_queued, std::memory_order_relaxed);
    return g_sweepSerial;
}

bool Casting() {
    if (!g_on.load(std::memory_order_relaxed) || g_dead.load(std::memory_order_relaxed) || !gamebuild::Known())
        return false;
    const ULONGLONG rest = g_restUntil.load(std::memory_order_relaxed);
    return !rest || GetTickCount64() >= rest;
}

bool Stood(const float* world, float& height) {
    if (!world || !Finite3(world) || !g_on.load(std::memory_order_relaxed))
        return false;
    std::lock_guard lock(g_mutex);
    return g_stood.Under(world, height);
}

void SetCoarse(bool on) {
    if (g_coarseOn.exchange(on) != on) {
        Clear();
        Log("Ground: %s", on ? "what only the coarse shapes have counts too (groundcoarse 1)" : "the detail shapes alone, as before (groundcoarse 0)");
    }
}
void ReadBothWord(char* text) {
    const allsolid::Word w = allsolid::Take(text);
    g_bothLog.store(w.log, std::memory_order_relaxed);
    if (g_bothLevel.exchange(w.level) != w.level) {
        g_bothForget.store(true, std::memory_order_relaxed);
        Log("Solid: %s", w.level == 0   ? "the detail shapes alone stop the gun and the hands (allsolid 0)"
                         : w.level == 1 ? "the floor he's on stops the gun and the hands too where only the coarse shapes have it (allsolid 1)"
                                        : "a floor or a side only the coarse shapes have stops the gun and the hands too (allsolid 2, a test)");
    }
}
void ReadUnseenWord(char* text) {
    const unseenwall::Word w = unseenwall::Take(text);
    g_unseenLog.store(w.log, std::memory_order_relaxed);
    seenplaces::TheDesk().walls.store(w.on, std::memory_order_relaxed);  // (off, and the rule by the picture is off with it)
    if (g_unseenOn.exchange(w.on) != w.on)
        Log("Solid: the walls nobody sees %s", w.on ? "don't stop the gun, the hands or a dropped thing (unseenwalls 1)" : "stop the gun and the hands as before (unseenwalls 0)");
}
void ReadPropsWord(char* text) { solidpropsrun::ReadWord(text); }
uint32_t CoarseFloors() { return g_coarseFloors.load(std::memory_order_relaxed); }

int SweepBack(uint32_t serial, SweepHit& out) {
    out = SweepHit{};
    if (!serial)
        return -1;
    std::lock_guard lock(g_mutex);
    for (const SweepSlot& s : g_sweeps) {
        if (s.serial != serial)
            continue;
        const Cast& c = s.cast;
        if (c.result == kOdd || c.result == kLate)
            return -1;
        out.hit = c.result == kHitIt;
        out.micros = c.micros;
        if (out.hit) {
            std::memcpy(out.point, c.point, sizeof(out.point));
            std::memcpy(out.normal, c.normal, sizeof(out.normal));
            out.along = c.along;
            out.what = c.what;
            out.entity = c.entity;
            out.material = c.index;
            out.physics = c.physics;
            out.coarse = c.coarse;
            out.floor = c.floor;
        }
        return 1;
    }
    // Not back yet: still queued, being cast on the game's thread, or held there a frame (the caller gives it up kBackMostMs after it asked); one
    // still queued past kSweepLostMs is lost (the queue lets it go unasked).
    for (int i = 0; i < g_queued; ++i)
        if ((g_queue[i].purpose == kForSweep || g_queue[i].purpose == kForWay) && g_queue[i].serial == serial && Age(GetTickCount64(), g_queue[i].at) > kSweepLostMs)
            return -1;
    return 0;
}

uint32_t AskFan(const Segment* segments, int n) {
    if (!segments || n < 1 || n > kFanMost || !g_on.load(std::memory_order_relaxed) || g_dead.load(std::memory_order_relaxed) ||
        g_fanFaults.load(std::memory_order_relaxed) >= fanrules::kMostFaults)
        return 0;
    const ULONGLONG now = GetTickCount64();
    if (const ULONGLONG rest = g_restUntil.load(std::memory_order_relaxed); rest && now < rest)
        return 0;
    for (int i = 0; i < n; ++i) {
        const Segment& s = segments[i];
        if (!Finite3(s.from) || !Finite3(s.to))
            return 0;
        const float d[3] = {s.to[0] - s.from[0], s.to[1] - s.from[1], s.to[2] - s.from[2]};
        if (!(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] >= 0.01f * 0.01f))
            return 0;  // (the cast divides by the length)
    }
    g_wanted.store(true, std::memory_order_relaxed);
    g_askThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    g_lastAsked.store(now, std::memory_order_relaxed);
    std::lock_guard lock(g_mutex);
    if (!++g_fanSerial)
        ++g_fanSerial;  // (0 is none)
    g_fanAsked.serial = g_fanSerial;
    g_fanAsked.n = n;
    const int first = fanrules::First(g_fanBack, segments, n);  // (what the last one had no time for, first)
    for (int i = 0; i < n; ++i)
        g_fanAsked.segments[i] = segments[(first + i) % n];
    g_fanAsked.at = now;
    g_fanWaiting.store(true, std::memory_order_relaxed);
    return g_fanSerial;
}

bool FanBack(FanAnswer& out) {
    std::lock_guard lock(g_mutex);
    if (!g_fanNew)
        return false;
    out = g_fanBack;
    g_fanNew = false;
    return true;
}

bool Down(const float* at, float howFar, Hit& out, unsigned freshMs, bool props) {
    out = Hit{};
    if (!at || !Finite3(at) || !std::isfinite(howFar))
        return false;
    howFar = std::clamp(howFar, 0.01f, kMostReach);
    g_wanted.store(true, std::memory_order_relaxed);
    g_askThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    const bool casting = g_on.load(std::memory_order_relaxed) && !g_dead.load(std::memory_order_relaxed);
    std::lock_guard lock(g_mutex);
    // The time read with the lock held: what the game's thread stores under it is stamped no later than this (the review: read before it, a ray stored a
    // moment ago looked expired, was cast again, and the near rays and the feet passed it by).
    const ULONGLONG now = GetTickCount64();
    g_lastAsked.store(now, std::memory_order_relaxed);
    const bool bare = !props && solidpropsrun::g_on.load(std::memory_order_relaxed);
    if (casting) {
        if (const Ray* r = KnownLocked(at, howFar, now, bare)) {
            if (freshMs && Age(now, r->at) > freshMs)  // (what it lies on may be gone: asked again, this one answering till that's back)
                EnqueueLocked(at, std::max(howFar, kLeastReach), g_flags.load(std::memory_order_relaxed), kForAsker, 0, 0, now, false, 0.0f, bare);
            if (r->found) {
                FillLocked(out, *r, at, kRay);
                ++g_tally.answers[kRay];
                return true;
            }
            out.source = kNothing;
            ++g_tally.answers[kNothing];
            return false;
        }
        EnqueueLocked(at, std::max(howFar, kLeastReach), g_flags.load(std::memory_order_relaxed), kForAsker, 0, 0, now, false, 0.0f, bare);
        if (const Ray* r = NearLocked(at, howFar, now, bare)) {
            FillLocked(out, *r, at, kNear);
            ++g_tally.answers[kNear];
            return true;
        }
    }
    if (FeetLocked(at, now, out)) {
        ++g_tally.answers[kFeet];
        return true;
    }
    out.source = kNone;
    ++g_tally.answers[kNone];
    return false;
}

int Planes(const float* atArms, const float* origin, Plane* planes, int most, unsigned freshMs) {
    if (!atArms || !origin || !planes || most < 1)
        return 0;
    const float at[3] = {atArms[0] + origin[0], atArms[1] + origin[1], atArms[2] + origin[2]};
    Hit h;
    int n = 0;  // the rays': 1 a floor facing up, 0 none known now (or an underside), -1 nothing as far as 50 m
    bool found = Down(at, 6.0f, h, freshMs, true);
    if (!found && h.source == kNothing) {
        found = Down(at, kMostReach, h, freshMs, true);
        // Nothing there even 50 m down (off an edge, say): -1, loose's "nothing there", never 0 (the review: hands.cpp then put its guess under it, and a
        // thing dropped there lay in the air at the feet's height).
        if (!found && h.source == kNothing)
            n = -1;
    }
    if (n == 0 && found && h.normal[1] > 0.05f)
        n = 1;
    // The floor the soldier stood on where the rays see none (stood.h), within its reach of the point and under it: in place of the rays' answer when
    // they know nothing, find nothing, or only a guess or a floor further down than his (Swordbreaker's overpass: the embankment 7 m under the deck).
    // A floor of theirs at his height or above it (a crate on the deck) is theirs. Not with ground off ("ground 0") or left off for the session: the
    // feet alone answer then, as before it (the review of a2c8c2e: prints kept from before made "ground 0" no longer the feet-only baseline).
    if (g_on.load(std::memory_order_relaxed) && !g_dead.load(std::memory_order_relaxed)) {
        std::lock_guard lock(g_mutex);
        float y = 0.0f;
        if (g_stood.Under(at, y)) {
            const stood::Rays rays = n < 0                                ? stood::Rays::kNothing
                                     : n == 0 || h.source == kFeet        ? stood::Rays::kNone
                                     : h.source == kRay                   ? stood::Rays::kFloor
                                                                          : stood::Rays::kGuess;
            if (stood::StandsIn(rays, h.point[1], y)) {
                Plane& p = planes[0];
                p.point[0] = atArms[0], p.point[1] = y - origin[1], p.point[2] = atArms[2];
                p.normal[0] = 0.0f, p.normal[1] = 1.0f, p.normal[2] = 0.0f;
                p.material = -1;
                p.what = kUnknown;
                p.source = kStood;
                ++g_tally.answers[kStood];
                return 1;
            }
        }
    }
    if (n != 1)
        return n;
    Plane& p = planes[0];
    for (int i = 0; i < 3; ++i) {
        p.point[i] = h.point[i] - origin[i];
        p.normal[i] = h.normal[i];
    }
    p.material = h.material;
    p.what = h.what;
    p.source = h.source;
    return 1;
}

void SetEye(const float* eye, int stance, bool onFoot, int bodyPose) {
    if (!eye || !Finite3(eye))
        return;
    g_eyeThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    std::lock_guard lock(g_mutex);
    std::memcpy(g_eye, eye, sizeof(g_eye));
    g_stance = std::clamp(stance, 0, 2);
    g_eyeAt = GetTickCount64();
    g_onFoot = onFoot;
    // (His feet for the floor kept go by his body's own pose alone: a belief's or the head's crouch the game didn't take would put them 0.6 m off.)
    const bool known = bodyPose >= 0 && bodyPose <= 2;
    g_stood.Eye(g_eyeAt, g_eye, known ? bodyPose : 0, onFoot && known);
}

void SetOn(bool on) {
    if (g_on.exchange(on) != on)
        Log("Ground: %s", on ? "on: the game's own ray cast once something asks (ground 1)" : "off: nothing of the game's called, the feet answer (ground 0)");
}

void SetProbe(int level) {
    level = std::clamp(level, 0, 2);
    const int was = g_probe.exchange(level);
    if (was == level)
        return;
    if (level > 0 && was <= 0)
        g_censusWanted.store(true, std::memory_order_relaxed);
    Log("Ground: the probe %s", level == 0 ? "off" : level == 1 ? "on (groundprobe 1: a ray down from the eye each second)"
                                                                : "on (groundprobe 2: a ray down from the eye each second, a map of heights every 5 s)");
}

void SetWhere(int where) {
    where = where == 1 ? 1 : 0;
    if (g_where.exchange(where) != where)
        Log("Ground: casting %s", where == 1 ? "at the end of the level's update (groundat 1, for a test only: quiet only with the physics paused)"
                                             : "right after the level's flush of its lists (groundat 0)");
}

void SetFlags(uint32_t flags) {
    flags &= 0xFF;
    if (g_flags.exchange(flags) == flags)
        return;
    Clear();
    Log("Ground: rays cast with flags 0x%02X (groundflags)", flags);
}

void Clear() {
    std::lock_guard lock(g_mutex);
    ForgetLocked();
}

int LevelThere() {
    uint32_t world = 0;
    return gamebuild::Known() && Read32(kWorldAt, world) ? world != 0 : -1;
}

void Judge(void (*look)(JudgeRays&)) {
    g_judge.store(look, std::memory_order_release);
}
int JudgeFaults() {
    return g_judgeFaults.load(std::memory_order_relaxed);
}

void OnFrame() {
    g_renderThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    const ULONGLONG now = GetTickCount64();
    // Each fault in a cast said: 5 s without casting after one; the third this session, or a stack whose guard page couldn't be put back, off for it.
    if (const int faults = g_faults.load(std::memory_order_acquire); faults > g_faultsSaid) {
        g_faultsSaid = faults;
        const unsigned long code = static_cast<unsigned long>(g_faultCode.load(std::memory_order_relaxed));
        if (g_stackLost.load(std::memory_order_relaxed))
            Log("Ground: the game's ray cast overflowed the stack (exception %08lX) and its guard page couldn't be put back: no more rays this session, the "
                "soldier's feet answer",
                code);
        else if (faults >= kMostFaults)
            Log("Ground: the game's ray cast faulted (exception %08lX, %d times this session): no more rays this session, the soldier's feet answer", code,
                faults);
        else
            Log("Ground: the game's ray cast faulted (exception %08lX, %d of %d this session before it's left off): no rays for 5 s, what's known and the "
                "soldier's feet answer meanwhile",
                code, faults, kMostFaults);
    }
    SayBoth(now);
    SayUnseen(now);
    solidpropsrun::Say(now);
    if (const uint32_t entity = g_halfMade.load(std::memory_order_relaxed); entity && !g_halfMadeSaid) {
        g_halfMadeSaid = true;
        Log("Ground: warning: a ray hit an entity half built or half taken apart (entity %08X, vtable %08X: PhysicsEntity's own, there only while one is "
            "being built or taken apart): the game was changing its world while it cast. That ray's not used; said once, however many more",
            entity, static_cast<unsigned>(kHalfMadeVtable));
    }
    if (const int faults = g_fanFaults.load(std::memory_order_acquire); faults > g_fanFaultsSaid) {
        g_fanFaultsSaid = faults;
        Log("Ground: the game's ray cast faulted in one of the solid world's rays (exception %08lX, %d of %d this session): %s", static_cast<unsigned long>(g_faultCode.load(std::memory_order_relaxed)),
            faults, fanrules::kMostFaults, faults >= fanrules::kMostFaults ? "no more of those this session, the gun and the hands stop at no wall; the other rays go on in 5 s" : "no rays for 5 s");
    }
    const int probe = g_probe.load(std::memory_order_relaxed);
    // A count of the game's own casts ends at its 10 s, or as soon as the probe or ground goes off, its hooks off with it.
    if (g_counting.load(std::memory_order_relaxed) && (probe <= 0 || !g_on.load(std::memory_order_relaxed) || g_dead.load(std::memory_order_relaxed)))
        EndCount(now, probe <= 0 ? "the probe went off" : "ground's off");
    if (!g_on.load(std::memory_order_relaxed) || g_dead.load(std::memory_order_relaxed) || !gamebuild::Known())  // (a bf3.exe the mod has no table for: no rays)
        return;
    WatchWorld();
    const bool inUse = g_wanted.load(std::memory_order_relaxed) && Age(now, g_lastAsked.load(std::memory_order_relaxed)) < kInUseMs;
    // Its hook goes on as the first level loads, about a second before its first picture, not at the first gun or magazine let go of: MinHook stops every
    // thread of the game while it writes the jump and waits for each to come to rest, the graphics driver's idle ones too. That's 0.1 s as a rule (the
    // one long frame of the owner's play on 2026-12-11) and seconds with every processor busy, an idle thread coming to rest only once it's had its turn
    // (5 s on 2026-12-03 in the owner's play, 24 s on 2026-12-16): the picture standing still in the headset. Behind a loading screen nobody sees it.
    if (!g_verified && !Verify())
        return;
    if (!HookWhere())
        return;
    // No ray, and nothing said, before something has asked.
    if (!g_used && !inUse && probe <= 0)
        return;
    g_used = true;
    if (g_firstCast.load(std::memory_order_relaxed) && !g_firstCastSaid) {
        g_firstCastSaid = true;
        Log("Ground: the first rays cast, on thread %lu", static_cast<unsigned long>(g_levelThread.load(std::memory_order_relaxed)));
    }
    if (const uint32_t odd = g_oddWorld.load(std::memory_order_relaxed); odd && odd != g_oddWorldSaid) {
        g_oddWorldSaid = odd;
        Log("Ground: the client's world at %08X isn't as read when casting: nothing cast in it", odd);
    }
    if (probe > 0)
        Census(now);
    // The feet's ray twice a second while anything asks, and on foot once anything has (hooked: here, by now): the floor under the soldier looked at
    // before anything's let go of on it (stood.h: one the rays don't see is kept from his eye); the probe's each second, its map every 5 s.
    bool eyeFresh = false;
    stood::Verdict verdict;
    bool sayVerdict = false, coarseIn = false;
    Cast coarse{};
    int prints = 0;
    {
        std::lock_guard lock(g_mutex);
        eyeFresh = g_eyeAt && Age(now, g_eyeAt) < 500;
        const uint32_t flags = g_flags.load(std::memory_order_relaxed);
        if (float stands = 0.0f; eyeFresh && g_stood.Steady(now, stands))
            g_walkFeet.store(stands, std::memory_order_relaxed);
        if (eyeFresh && probe > 0 && now - g_lastProbe >= 1000) {
            g_lastProbe = g_lastFeet = now;
            ++g_probeSerial;
            g_probeAsked = now;
            std::memcpy(g_probeEye, g_eye, sizeof(g_probeEye));
            g_probeStance = g_stance;
            g_probeIn[0] = g_probeIn[1] = false;
            EnqueueLocked(g_eye, kProbeReach, flags, kForProbe, 0, g_probeSerial, now);
            EnqueueLocked(g_eye, kProbeReach, kCoarseFlags, kForProbeCoarse, 0, g_probeSerial, now);
        } else if (eyeFresh && (inUse || g_onFoot) && now - g_lastFeet >= kFeetEveryMs) {
            g_lastFeet = now;
            float feet = 0.0f;
            const bool steady = g_stood.Steady(now, feet);
            EnqueueLocked(g_eye, kProbeReach, flags, kForFeet, 0, 0, now, steady, feet);
        }
        // The survey's time out, and while the floor round him is one the rays don't see, the places he walks to kept; a new verdict to say (one of unseen
        // with its coarse ray, once that's back or 0.3 s on).
        g_stood.Frame(now, eyeFresh ? g_eye : nullptr);
        if (!g_stood.Said()) {
            const stood::Verdict& v = g_stood.verdict();
            const bool coarseBack = g_surveyCoarseIn && g_surveyCoarseSerial == v.serial;
            if (!v.have || !v.unseen || coarseBack || (now > v.at && now - v.at > 300)) {
                g_stood.Say();
                verdict = v;
                sayVerdict = v.have;
                coarse = g_surveyCoarse;
                coarseIn = coarseBack;
                prints = g_stood.Prints();
            }
        }
        if (eyeFresh && probe >= 2 && now - g_lastMap >= 5000 && g_mapSerial == g_mapSaid) {
            g_lastMap = now;
            ++g_mapSerial;
            g_mapAsked = now;
            g_mapNext = 0;
            std::memcpy(g_mapEye, g_eye, sizeof(g_mapEye));
            std::fill(std::begin(g_mapIn), std::end(g_mapIn), false);
        }
        // Its cells a few at a time, leaving the queue room for the rest: the map waits behind everything else (TakeLocked), and has 3 s.
        while (g_mapSerial != g_mapSaid && g_mapNext < kMapCells && g_queued < kQueueSize - 8) {
            const int i = g_mapNext++;
            const float from[3] = {g_mapEye[0] + kMapStep * static_cast<float>(i % kMapSide - kMapSide / 2), g_mapEye[1],
                                   g_mapEye[2] + kMapStep * static_cast<float>(i / kMapSide - kMapSide / 2)};
            EnqueueLocked(from, kMapReach, flags, kForMap, static_cast<uint8_t>(i), g_mapSerial, now);
        }
    }
    // The probe can't start without the eye: said once, 3 s on, for whoever wires it up.
    if (probe > 0 && !eyeFresh) {
        if (!g_noEyeSince)
            g_noEyeSince = now;
        else if (!g_noEyeSaid && now - g_noEyeSince > 3000) {
            g_noEyeSaid = true;
            Log("Ground: the probe waits for the eye (nothing's given it through ground::SetEye for 3 s)");
        }
    } else {
        g_noEyeSince = 0;
    }
    if (sayVerdict)
        SayStood(now, verdict, coarse, coarseIn, prints);
    SayProbe(now);
    SayMap(now);
    SayTally(now, probe);
}

}  // namespace ground
