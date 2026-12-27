#pragma once

#include <cstdint>

// The ground under a point, the game's own (the user, 2026-11-05: "I want it to hit the floor. I want it to stay there for a minute... since I'm seated,
// it has a hard time trying to find the floor. But I think you'll find the way"): the game's own ray cast against its own collision, the terrain, the
// buildings, crates, cars and the rest, the same cast its dropped weapons find the ground with (theirs in the server's world, 0089DE8C; these in the
// client's). Asked from the render thread and answered from the rays already known; what isn't known is cast on the game's own thread a frame or two
// later, in the client level's update right after it has put its lists of what's where up to date and before its physics starts its step (the step's
// jobs not running then; the lists' own query jobs, which the flush starts again at its end, may be: readers, beside which the game's own casts on that
// thread run too), a few rays a frame at most. Each ray answers for the 4 cm round where it was cast; till a point has its own, one cast near it is carried
// over, not firm. Before anything's hooked or called, every piece of the game's code it goes through is checked byte for byte against bf3_mem.exe, and every
// pointer it reads is guarded; anything not as read leaves it off for the session, said once in the log, and the soldier's feet answer. A fault in a cast
// leaves it 5 s without casting (what's known and the feet answer meanwhile); the third this session, off for the session.
// Where the cast sees no floor under the soldier himself (Swordbreaker's overpass, the owner 2026-11-26: the boxes "just fall right through the pavement"),
// the floor he stands on is kept from his own eye's height (stood.h: the ray down from his eye and eight round him finding none at his feet) and stands in
// for what the rays say near it.
// The world here is the game's own space (metres, y up): the arms' space plus its origin in whole metres (skin.cpp's g_fpOrigin).
namespace ground {

// What a ray hit: its physics entity's kind, by its vtable.
enum What : uint8_t { kUnknown, kTerrain, kStatic, kGroup, kMoving, kBreakable, kWater, kTrigger, kCharacter, kBody };

// Where an answer came from.
enum Source : uint8_t {
    kNone,     // nothing known yet (a ray has been asked for: a frame or two), or nothing known at all
    kNothing,  // a ray cast within 4 cm of it found nothing as far down as asked
    kRay,      // a ray cast within 4 cm of it (straight down, from no lower): firm
    kNear,     // a ray cast near it (in its 25 cm column or one beside it), its plane carried over until its own comes: not firm, it lands a falling thing,
               // it never holds a lying one (by a crate's edge one cast a few cm off finds the floor beside it, or the crate's top)
    kFeet,     // the soldier's feet: the ray under the eye (cast twice a second while anything asks, and on foot once anything has; its plane within
               // 0.5 m of where it hit, flat at its height beyond), or the eye less its height for the stance
    kStood,    // the floor the soldier stood on where the rays see none (stood.h: Swordbreaker's overpass), within 1 m of where he stood: firm (Planes alone)
};
// Firm: the game's own ground (a ray's, or the floor the soldier stood on where the rays see none); a guess (one beside, the feet) is not.
inline bool Firm(Source s) {
    return s == kRay || s == kStood;
}

struct Hit {
    float point[3] = {};                   // on the ground, in the world
    float normal[3] = {0.0f, 1.0f, 0.0f};  // out of it, unit; facing down, the ray began inside something and found its underside
    int material = -1;                     // the game's own material index (what its impacts and footsteps go by); -1 not known
    What what = kUnknown;
    Source source = kNone;
};

// The first surface under at (the world), howFar metres down at most. True with it in out (kRay, kNear or kFeet); false with out.source kNothing (a ray
// found nothing that far down) or kNone (not known yet). A ray known already may have found it further down than asked: out.point says where. Any
// thread; never calls the game.
// Ask from a thing's top, or from where it was last, not from its middle: 3 cm into a surface still counts as on it, but a ray from deeper under it finds
// the next surface down (a thing that landed on a guess lower than the real floor, or moved fast near it, would be answered from under the floor: the
// review's item 14, for loose's and hands' callers to change).
// freshMs: a ray known for longer than this still answers, and is cast again meanwhile (0: only once it's no longer kept, up to 20 s: a crate shot from
// under a magazine left it in the air till then).
// props: what the game's physics doesn't know (solidprops.h) is a floor too: the loose things' (Planes); a thrown grenade's isn't, as the game's own falls through it.
bool Down(const float* at, float howFar, Hit& out, unsigned freshMs = 0, bool props = false);

// The same for the loose things (loose::FloorFn): the ground under a point of the arms' space, origin the arms' space's place in the world (whole
// metres), as a plane in the arms' space, looked for 6 m down and then 50. Only ground facing up (a normal's y over 0.05): an underside isn't a floor.
// How many planes it gave: 1; 0 none known now (a ray not back yet, or the ground found faces down); -1 nothing there: even the ray 50 m down found
// nothing (loose::FloorFn's -1: it falls; a caller passes it straight through, never a guess of its own in its place). Stairs and edges: ask at each
// corner. Where the soldier stood on a floor the rays don't see (stood.h), within 1 m of it, that floor (kStood, level, firm) in place of what they
// say when they find nothing there, know nothing yet, or find a floor more than 5 cm under it (the overpass's embankment 7 m down); never with ground
// off ("ground 0") or left off for the session: then the feet answer, as before stood.h.
struct Plane {
    float point[3];
    float normal[3];
    int material;
    What what;
    Source source;
};
int Planes(const float* atArms, const float* origin, Plane* planes, int most, unsigned freshMs = 0);  // freshMs: as Down's

// Each frame: the game's eye in the world and the soldier's stance (0 standing, 1 crouched, 2 prone: eye heights 1.6, 1.0 and 0.3 m), for the feet and
// the probe. For the floor he stands on where the rays see none (stood.h), kept only from his eye steady in his body's own pose as the game has it
// (input::BodyPose: 0-2 settled, -1 not read or changing: in a vehicle's seat, the truck's on 2026-11-26, the player's soldier isn't a
// ClientSoldierEntity, so -1) and on foot (not a cutscene's or a ride's scripted camera). Any thread.
void SetEye(const float* eye, int stance, bool onFoot = false, int bodyPose = -1);

// A segment of the knife's blade (knifestrike.h, the owner's real-time swings of 2026-12-02): the game's own cast from -> to (the world), with its own
// flags (knifestrike::kFlags: the detail meshes and the characters), on the game's own thread a frame or two later, ahead of every other ray asked
// (kPerFrame a frame in all), never remembered as the ground. Its serial; 0 when nothing's cast (ground off, left off for the session, the queue full
// of what can't wait). Any thread.
uint32_t Sweep(const float* from, const float* to, uint32_t flags);
struct SweepHit {
    bool hit = false;           // something met between from and to
    float point[3] = {};        // where (the world)
    float normal[3] = {};       // out of it
    float along = 0.0f;         // 0 at from, 1 at to
    What what = kUnknown;       // its physics entity's kind (kCharacter: a soldier's, the player's own included)
    uint32_t entity = 0;        // that entity (the player's own character is input's pose read's physics)
    float speed = -1.0f;        // how fast it goes itself (m/s), where the asker has looked it up (a soldier's: solidrun.cpp); under 0 not known
    int material = -1;          // the game's own material index
    int physics = -1;           // what it's of, one numbering for every level (the material grids'): 17 tarmac, 13 wood (brass.h)
    float micros = 0.0f;        // the cast's own time on the game's thread (the laser's dot logs it)
    bool coarse = false;        // a surface the coarse shapes alone have (Way's and Down's rays: "groundcoarse"; a fan's: "allsolid")
    uint8_t floor = 0;          // what the mesh met is by its name (floornames::Is: marble, tiles), of a way asked `named` only
};
// Its answer: 1 back (out filled; out.hit false: nothing met), 0 not back yet, -1 lost (an odd answer, or still queued past 0.4 s: let go of
// unasked). The caller gives up one not back after it's asked 0.4 s (knifestrike::kBackMostMs). Any thread.
int SweepBack(uint32_t serial, SweepHit& out);

// The same for the loose things (landing.h: from the eye to where one starts, along its way, round it): after every other ray and besides them, never in
// the place of one, 12 a frame at most and 0.3 ms; its answer by SweepBack. 0 when too many wait already (ask again next frame).
// named: told besides what the mesh met is by its name (SweepHit::floor: a casing's landing).
uint32_t Way(const float* from, const float* to, uint32_t flags, bool named = false);
// Whether rays can be had now: not turned off or left off for the session, not resting after a fault, the running bf3.exe known.
bool Casting();
// The floor the soldier stood on where the rays see none (stood.h's prints, within a metre), the highest under a place of the world: its height.
bool Stood(const float* world, float& height);
// weapon.txt "groundcoarse 0/1" (on): Way's rays and Down's cast with the coarse shapes too, and a surface only those have (a cardboard box, a metal shelf,
// Swordbreaker's overpass) is one.
void SetCoarse(bool on);
uint32_t CoarseFloors();  // how many answers were such a one so far

// A fan of short segments cast together, once a frame, for the solid world (solidrun.cpp: the gun and the hands at walls, the bullets' start): each as a
// sweep is (from -> to, the world, its own flags), in a place of its own beside the queue: it never takes a ray from the knife's, the feet's or the
// loose things' (kPerFrame), and is cast after them. A newer fan takes the place of one not cast yet: no backlog. At most kFanMicros on the game's thread
// a fan: what's left of it then is lost.
struct Segment {
    float from[3], to[3];
    uint32_t flags;
    uint8_t tag;  // the asker's own (which ray it is)
};
inline constexpr int kFanMost = 26;
struct FanAnswer {
    uint32_t serial = 0;
    int n = 0;
    Segment asked[kFanMost] = {};
    SweepHit hit[kFanMost];
    bool lost[kFanMost] = {};     // no answer for this one (an odd one, a fault, the time spent)
    bool spent = false;           // ... the time was, before all of it could be asked
    unsigned long long at = 0;    // when it was cast (GetTickCount64)
};
// Its serial; 0 when nothing's cast (ground off, resting after a fault or left off for the session; a segment with a number not finite or under 1 cm).
// The render thread's.
uint32_t AskFan(const Segment* segments, int n);
// weapon.txt "allsolid 0/1/2 [log]" (1 without a line): which of a thing's two shapes stops a fan's rays (allsolid.h); its lines taken out of the text (null: no file).
void ReadBothWord(char* text);
// weapon.txt "unseenwalls 0/1 [log]" (1 without a line): whether a fan's rays and the loose things' go on through the walls the levels never draw (unseenwall.h). The same way.
void ReadUnseenWord(char* text);
// weapon.txt "solidprops 0/1 [log]" (1 without a line): whether crates, barrels and heaps the game's physics doesn't know stop them too (solidprops.h). The same way.
void ReadPropsWord(char* text);
// The newest fan back, once each: true with it in out, false when none came since the last.
bool FanBack(FanAnswer& out);

// weapon.txt "ground 0": nothing of the game's hooked or called, the feet answer (the floor the soldier stood on too, kept from before, answers
// nothing: the feet-only baseline as it was). On by default; its hook goes on as the first level loads, and no ray's cast until something asks.
void SetOn(bool on);
// Somebody's own look at the world on the game's thread (weapon.txt "solidjudge", solidjudgerun.cpp; groundjudge.inl): called there once a step while set, after everybody's rays and on top of
// their time, over what's solid and drawn. Null: nobody (as it is without the word). A fault in one of its rays rests it alone for five seconds; after two it isn't called again.
class JudgeRays {
public:
    virtual void Round(const float* lo, const float* hi) = 0;                                       // where its rays will be, first
    virtual bool Cast(const float* from, const float* to, SweepHit& out, int& prop) = 0;            // false: a fault. Faces met from outside alone. prop: solidprops.h's mesh, or -1
    virtual void Name(const SweepHit& hit, int prop, char (&name)[96]) = 0;                         // of what was met; "" not known
    virtual bool Other(const float* from, const float* to, uint32_t self, SweepHit& out) = 0;       // what Cast goes through and the rules stop at: a soldier but self, a body, a floor only the coarse shapes have
    float micros = 0.0f;
    int rays = 0;

protected:
    ~JudgeRays() = default;
};
void Judge(void (*look)(JudgeRays&));
int JudgeFaults();
// weapon.txt "groundprobe 1": once a second a ray 3 m straight down from the eye, logged both ways (flags 0xB5 and 0x34): how far below the eye it hit,
// the normal, the material, what it was, the microseconds; and for its first 10 s the game's own casts counted by thread, both the cast and the caster's
// own copy of it by its interface (their hooks on for those 10 s alone; the count ends early, said, if the probe goes off). "groundprobe 2": a 7 x 7 map
// of heights round the eye every 5 s as well, 0.5 m apart (its rays only logged, never remembered).
void SetProbe(int level);
// weapon.txt "groundat 1", for a test only: cast at the end of the level's update instead of right after its flush. The physics' step doesn't wait for
// its new jobs before it returns (01882DEA-01882E01), so these casts run beside them; it's quiet only with the physics paused (its step then flushes
// nothing, and groundat 0 has nowhere to cast: the probe says so).
void SetWhere(int where);
// weapon.txt "groundflags 0xB5": the flags the rays are cast with (the rays known are forgotten).
void SetFlags(uint32_t flags);
// Forget every ray known (a change of level is seen by itself).
void Clear();
// Once a frame on the render thread: hooks once something's asked, the feet's ray, the probe, the log.
void OnFrame();
// The game's client world there now: 1; 0 none (a level or the main menu being loaded, or left); -1 not known (a bf3.exe the mod has no table for). Any thread.
int LevelThere();

}  // namespace ground
