#pragma once
// Level fixes: places where the game itself leaves the player stuck, put right the game's own way. One today: Operation Swordbreaker (SP_Earthquake),
// the laundry's street door on the way out of the cellar (bf3.exe 1.6.0.0, read in build\bf3_mem.exe and the level's data 2026-11-25).
//
// The stretch. Blackburn breaches the street door (MeatMarketProps/AC7E9CC4, MetalDoor_01_Door at (-590.83, 77.35, -2079.42)), goes down through the
// laundry and a corridor to a crawl hole and drops into the cellar, where the fist fight is. The game shuts the door behind him at the crawl (the
// DoorCloser sequence MeatMarketFlow/3A5DAE8B) and opens it again on the way out: once the fight's checkpoint (CellarFight/34AB226C) is written or
// loaded and he steps by the fallen rack, the bridge fight starts (MeatMarket's gate 9B447AE7 -> BridgeFight's Start, which switches on its run-once
// area triggers); its corridor trigger (BridgeFightAssault/8FD254F5, right inside the steel door) sends OpenDoor up to MeatMarket, whose connection
// #181 (BridgeFight's SubWorldReferenceObjectData .OpenDoor -> the DoorOpen sequence 27FF962C .Start, networked to client and server) swings the door
// open through the hub 31A4846F. After that checkpoint is LOADED (resume, LOAD LAST CHECKPOINT, any death in the bridge fight: it is the level's last)
// the door never opens: proven in the plain game without the mod on 2026-11-25 (no walkway, no overpass M249, no truck). Which link of the corridor's
// chain stays dead isn't known; the trigger has the one flag its working siblings don't (ResetOnEnable False), and three more of the stretch's
// run-once triggers have it too: the street door's squad (28DBF32F), the street crossing (68133083: the cellar out and the truck's part in) and the
// walkway's hold (3343ED5B: the hold's timers, the M249, GET ON 50 CAL).
// The owner, 2026-11-25: "find a way to keep that door open all the time, because generally, the door is open because Blackburn ... opens it ... So
// right after he opens it, it should stay open." Never before the fight is over: that would let him skip it or walk into a street part not loaded.
//
// The lever, the game's own (the level's designers' "Bridge" start point opens it the same way): from the fight's end on (the bridge fight started:
// one of its Start's triggers switched on, which nothing can do before the fight's checkpoint), while the player is inside the building (south of the
// door), the cellar part still loaded and the street not yet crossed, MeatMarket's connection #181 is fired on MeatMarket's server bus exactly as the
// corridor's trigger fires it through BridgeFight's interface: the game's event fire (0x00548EE0(bus, source, id)) with BridgeFight's reference as the
// source and OpenDoor as the event. The bus finds the connection, sends it to the client (the door seen) and starts the server's sequence (the door's
// collision): nothing of the game's memory is written. Fired 3 s after the fight's end is seen (the player still in the cellar, 15 s and more from the
// door); once a life; again only while the door itself reads shut a second on end, 2.5 s and more after a fire (at most twice more, 5 s apart). The
// game's own close at the street crossing (when the cellar part leaves) is left alone.
// The door itself is read, not the hub between its sequence and it: the door's static model in each realm (the server's, its collision; the
// client's, what the player sees), found among each world's static models by the bus of its own its reference has, its rows read where the game's
// own getTransform reads them (01191180, what setTransform 0118C980 writes). It reads shut while either does. (The hub can't be found by a bus: a
// bus's target table holds the targets of the blueprint's event and link connections alone, 00553810, and the hub is a property connection's.)
// The stretch's other links "broken the same way": each of its six run-once triggers (0F58E222, 5C0AE4FB, 8FD254F5, 28DBF32F, 68133083, 3343ED5B)
// that is switched on and still on 1.5 s after the player's feet were first seen inside its box (the game's own boxes, read from its link connections,
// a little smaller; the feet may have gone on by then: the street crossing's box is under 3 m deep) is fired the game's own way: its own fire
// (0x00A313C0: run-once switches it off, then its OnEnter goes out through its bus as from his step), once a life. A working one fires the frame he
// steps in, and its run-once switches it off. That firing is weapon.txt "levelfixes 2" alone; with "levelfixes 1" (the door) such a trigger is only said
// (Sense::triggers). None of that is ever needed in a run where the game's triggers work: nothing happens then but the door
// opening a little sooner (the corridor's own OpenDoor then replays its 2 s swing from shut, 20 m away and out of sight).
//
// Every constant is borne out at startup (Prove: the code it calls or goes through by its FNV-1a 64, the vtables by their types' names, the vtable
// slots, the sub-levels' and the static models' classes); a sub-level, a bus, a connection, an object or an entity not as read leaves that part alone
// (said once). Plain heap and image memory only (the level's data and entities, the client's door model's too: read, never written), nothing the game
// mapped from the graphics card (AMD-safe). The calls are made on the server's own thread (pickups.cpp's interaction hook, the player's soldier: where
// the game's own triggers fire). Pure: memory is read through the caller's reader (levelfix.cpp's guarded one; a made-up image in
// tools/levelfixtest.cpp; bf3_mem.exe there too), never directly; nothing here calls the game.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace levelfix {

// ------------------------------------------- the game's (VAs: bf3.exe 1.6.0.0 loads at 0x400000, never relocated) -------------------------------------------

struct Addr {
    // The server's world, and the sub-levels' class (ServerSubLevelEntity's ClassInfo: its class id at +0x14, its last at +0x16).
    uint32_t serverWorld = 0x0236B60C, serverWorldVt = 0x020D60A8, subLevelType = 0x023E45A4;
    // The types by their vtables.
    uint32_t subLevelVt = 0x020DE6B0;      // ServerSubLevelEntity
    uint32_t subWorldRefVt = 0x02078A44;   // SubWorldReferenceObjectData
    uint32_t subWorldDataVt = 0x02078A34;  // SubWorldData
    uint32_t busVt = 0x020793A8;           // the connected EntityBus (its getType gives none: its slots are borne out instead)
    uint32_t descriptorVt = 0x02077C3C;    // InterfaceDescriptorData
    uint32_t sequenceDataVt = 0x02077C44;  // SequenceEntityData
    uint32_t sequenceVt = 0x0207B370;      // SequenceEntity
    uint32_t hubDataVt = 0x02077524;       // TransformHubEntityData
    uint32_t hubVt = 0x0207A9D0;           // TransformHubEntity
    uint32_t refDataVt = 0x020779E8;       // ReferenceObjectData
    uint32_t triggerDataVt = 0x021BDC0C;   // GeometryTriggerEntityData
    uint32_t triggerVt = 0x020D9758;       // ServerAreaTriggerEntity
    uint32_t obbDataVt = 0x02078914;       // OBBData
    uint32_t eventVt = 0x02078D38;         // EntityEvent
    uint32_t bridgeVt = 0x02078E40;        // EntityBusBridge (a sub-world's link up to its parent: the log's alone)
    // What's called: the event fire (__stdcall (bus, source, id), ret 0Ch) and the area trigger's fire (thiscall (trigger, EntityEvent*), ret 4); the
    // dispatch's networked send as the game sets its pointer at run time (looked at before each fire).
    uint32_t fire = 0x00548EE0, triggerFire = 0x00A313C0, netSendPointer = 0x0234F4B8, netSend = 0x00A921F0;
    // The door itself. The client's world (its pointer set by its constructor alone, 00F93C58: ground.cpp's and pickups.cpp's), the static models'
    // types in each realm (their vtables, their ClassInfos: each world keeps its entities by class, 005557C0), their data's, and the bus of its own a
    // reference to a blueprint without connections has (00556650 makes it, 005555C0; its getType gives none: its code and slot are borne out instead).
    uint32_t clientWorld = 0x023813A0, clientWorldVt = 0x0213C578;
    uint32_t serverModelVt = 0x020E2F80, serverModelType = 0x023E5448;  // ServerStaticModelEntity
    uint32_t clientModelVt = 0x0214A748, clientModelType = 0x023EB5B4;  // ClientStaticModelEntity
    uint32_t modelDataVt = 0x021BDF20;                                  // StaticModelEntityData
    uint32_t refBusVt = 0x02079400;                                     // a reference's own bus (no connections of its blueprint's)
};

// The layouts (read in the code: the walk as pickups.cpp's, the dispatch 0x005528D0, the local delivery 0x005517F0, the sub-level's constructor
// 0x0053DCF0 and its bus listener 0x00A7F4B0, the hub's constructor 0x00567DF0, the area trigger's fire 0x00A313C0, enter pass 0x00A32590 and load
// 0x00A323B0; the static models' as their slots 1 and 20 and setTransform read and write them, a reference's own bus as 005555C0 makes it and its
// slot 18 reads it; the data's by their type info).
constexpr uint32_t kWorldLists = 0x820, kWorldListsEnd = 0x824, kWorldFirstClass = 0x834, kClassId = 0x14, kClassIdLast = 0x16;
constexpr uint32_t kSegmentNext = 0x18, kSegmentActive = 0x1C;
constexpr uint32_t kEntityFlags = 0x08;   // bit 0: the realm (1 the server's)
constexpr uint32_t kEnabledByte = 0x0A;   // bit 0: enabled (the flags' bit 16)
constexpr uint32_t kSubOwnBus = 0x0C, kSubData = 0x10, kSubBusAlt = 0x14, kSubBus = 0x1C, kSubStreamed = 0x59;  // a sub-level's entity
constexpr uint32_t kRefName = 0x60;       // SubWorldReferenceObjectData's BundleName
constexpr uint32_t kRefTransform = 0x10;  // ReferenceObjectData's BlueprintTransform: rows right, up, forward, translation (16 bytes each)
constexpr uint32_t kBusParent = 0x08, kBusFlags = 0x14, kBusEntities = 0x1C, kBusRefData = 0x2C, kBusInfo = 0x30, kBusLink = 0x38, kBusRead = 0x3C;
constexpr uint32_t kInfoBlueprint = 0x68, kInfoServerTargets = 0x80, kInfoServerConns = 0xA8;  // +0x80/+0x84 and +0xA8/+0xAC: begin, end
constexpr uint32_t kBpName = 0x08, kBpProps = 0x0C, kBpLinks = 0x10, kBpEvents = 0x14, kBpDescriptor = 0x18, kBpRead = 0x1C;  // the counts at [array - 4]
constexpr uint32_t kIndex = 0x08;         // GameObjectData's IndexInBlueprint (16 bits)
constexpr uint32_t kSeqLength = 0x14;     // SequenceEntityData's SequenceLength (ms)
constexpr uint32_t kEntBus = 0x0C, kEntData = 0x10;      // a plain entity's bus and data (as the hub's constructor 00567DF0 sets them)
constexpr uint32_t kTrigBus = 0x10, kTrigData = 0x14, kTrigUpdate = 0x18, kTrigInside = 0x30, kTrigInsideEnd = 0x34, kTrigNear = 0x44, kTrigRead = 0x48;
constexpr uint32_t kTrigEnabled = 0x54, kTrigDelay = 0x60, kTrigRunOnce = 0x64, kTrigOnlyOnLeave = 0xBE, kTrigResetOnEnable = 0xBF;  // its data's
constexpr uint32_t kObbTransform = 0x10, kObbHalf = 0x50;  // OBBData's Transform (rows) and HalfExtents
constexpr uint32_t kSoldierTransform = 0x1C;               // an entity's transform (pickups.cpp's ReadTransform: with bit 0x40000 of +8, indexed)
constexpr uint32_t kModelBus = 0x10, kModelData = 0x14, kModelRead = 0x18;  // a static model's bus and data (its slot 1: 00ADEBD0, 010B1030)
constexpr uint32_t kModelTransform = 0x10;                 // its data's own Transform (SpatialEntityData's, as 01EF7E80 reads it)
constexpr uint32_t kRefBusParent = 0x08, kRefBusRef = 0x18, kRefBusObject = 0x1C, kRefBusRead = 0x20;  // a reference's own bus (005555C0, 005492C0)
constexpr int kMostModels = 16384;                         // a world's static models looked at in one search at most
constexpr uint32_t kEventConnSize = 0x14, kFieldConnSize = 0x10;
constexpr uint32_t kNetworkedClientAndServer = 5;          // EventConnectionTargetType: the dispatch sends 4 and 5 to the client
constexpr int kMostConnections = 4096, kMostTargets = 8192, kMostSegments = 64, kMostEntities = 4096;

// The level's ids (djb2-xor of the names, h = h * 33 ^ c from 5381, as the level's own: its 439 named events all match).
constexpr uint32_t kOpenDoor = 0x809571E7, kStart = 0x0DC0EFA5, kEnable = 0x8BA423E4, kOnEnter = 0xFB35AD6C, kStreetCrossed = 0xF142B8CD;
constexpr uint32_t kIn = 0x00597302, kImpulse = 0x66B8ED9E, kGeometry = 0x31FB3B9F;  // a delay's In, a splitter's Impulse, a trigger's Geometry link
constexpr uint32_t kDoorOpenField = 0xC85DB027, kIn2 = 0x0B87D370, kOut = 0x0B87DF4B, kBlueprintTransform = 0xE790F446;
inline uint32_t Hash(const char* name) {
    uint32_t h = 5381;
    for (; *name; ++name)
        h = h * 33u ^ static_cast<uint8_t>(*name);
    return h;
}

// The stretch as the level has it.
constexpr char kMeatMarket[] = "Levels/SP_Earthquake/MeatMarket", kBridgeFight[] = "Levels/SP_Earthquake/BridgeFight", kCellar[] = "Levels/SP_Earthquake/Cellar";
constexpr uint16_t kDoorOpenIndex = 321, kHubIndex = 320, kDoorIndex = 211;  // MeatMarket's: the DoorOpen sequence, its hub, the door's reference
constexpr int32_t kDoorOpenLength = 2000;                                     // ms
constexpr float kDoorAt[3] = {-590.834f, 77.3503f, -2079.4189f};               // the door's BlueprintTransform's translation (its rotation none)
constexpr bool kOnByDefault = true;  // weapon.txt "levelfixes" without a line: the door opened, as with 1 (oldfaults.cpp). Seen in the 2026-12-10 version
                                      // of the game: out through it, and the mission went on
constexpr float kInsideZ = -2080.5f;  // the player south of this (inside the building: laundry, stairs, corridor, cellar), the door at z -2079.42

constexpr int kTriggers = 6;
enum TriggerId : int { kStairs = 0, kExit = 1, kCorridor = 2, kSquad = 3, kCrossing = 4, kHold = 5 };
struct Box {
    float center[3], half[3];
};
struct TriggerRow {
    const char* guid;      // the level's (for the log)
    const char* what;      // what it does
    uint16_t index;        // IndexInBlueprint in BridgeFight's SubWorldData
    int onEnter;           // its OnEnter connections
    uint32_t sigEvent;     // one of them: this event ...
    int sigTarget;         // ... on the object with this index (-1: BridgeFight's interface descriptor)
    bool byStart;          // switched on by BridgeFight's Start (the fight's over once one is on)
    int boxes;             // its OBBs (its Geometry links), the level's numbers
    uint16_t boxIndex[4];
    Box box[4];
};
constexpr TriggerRow kRows[kTriggers] = {
    {"0F58E222", "the stairs' foot: the six Marines, the walkway's soldiers' orders, the street door's squad trigger on", 14, 9, kEnable, 21, true, 1,
     {243}, {{{-584.6132f, 74.5399f, -2096.7788f}, {1.72699f, 1.63837f, 1.0f}}}},
    {"5C0AE4FB", "the street door's way out: the street crossing's trigger on, the walkway's soldiers mortal", 23, 2, kEnable, 22, true, 1, {199},
     {{{-592.2712f, 80.2395f, -2075.6052f}, {1.78029f, 2.27589f, 1.0f}}}},
    {"8FD254F5", "the corridor's: the two Littlebirds and the door's OpenDoor", 16, 2, kOpenDoor, -1, true, 1, {281},
     {{{-583.4627f, 74.1034f, -2099.3049f}, {0.93007f, 1.53844f, 2.07841f}}}},
    {"28DBF32F", "the street door's squad: Matkovic, Montes and Campo sent on", 21, 1, kIn, 10, false, 1, {244},
     {{{-591.9562f, 78.3916f, -2078.6826f}, {1.06095f, 1.22045f, 2.01849f}}}},
    {"68133083", "the street crossing: the cellar part out, the truck's part in, the walkway's soldiers' end", 22, 2, kStreetCrossed, -1, false, 1, {198},
     {{{-610.6531f, 82.2328f, -2066.0957f}, {37.05348f, 6.45688f, 1.45346f}}}},
    {"3343ED5B", "the walkway's hold: its timers, the waves, the M249, then GET ON 50 CAL", 45, 4, kImpulse, 47, true, 4, {241, 239, 240, 238},
     {{{-592.7852f, 80.4352f, -2041.1417f}, {1.71241f, 1.86862f, 2.17186f}},
      {{-636.4553f, 80.4741f, -2041.0531f}, {1.71241f, 1.86862f, 2.17186f}},
      {{-592.7339f, 80.2663f, -2023.2726f}, {1.71241f, 1.86862f, 2.17186f}},
      {{-636.3993f, 80.4092f, -2023.4576f}, {1.71241f, 1.86862f, 2.17186f}}}},
};

// The rules' numbers.
constexpr float kShrinkSide = 0.15f, kShrinkUp = 0.05f;  // m: "inside" a box is that much within it (x and z; y): the game's own inside too
constexpr float kBoxSlack = 0.05f;                       // m: a box read from the game differs from the level's by no more than this
constexpr unsigned long long kStuckMs = 1500;            // a trigger on, the feet inside its box this long ago, still on: it didn't fire
constexpr unsigned long long kDoorCheckMs = 2500;        // the door's sequence is 2 s long: read 2.5 s after a fire
constexpr unsigned long long kDoorAgainMs = 5000;        // ... and fired again no sooner than this after the last
constexpr int kDoorMost = 3;                             // fires a life
constexpr unsigned long long kShutForMs = 1000;          // ... a fire again only once it has read shut this long (the game's own OpenDoor replays its
                                                         // swing from shut: under kShutDegrees a moment)
constexpr float kOpenDegrees = 30.0f, kShutDegrees = 10.0f;  // the door's turn from its shut pose: open past, shut under
constexpr float kDoorSlack = 0.75f;                      // m: the hub's Out is the door's own pose (its translation this near the door's)
constexpr unsigned long long kSettleMs = 3000;           // the first fire no sooner than this after the fight's end is seen: a load's first seconds
                                                         // settled (the client's part of the level ready for the networked Start), still long before
                                                         // the player can reach the door (the rack, the stairs, the corridor: 15 s and more)

// ------------------------------------------------------------- reading -------------------------------------------------------------

inline bool Pointer(uint32_t p) {
    return p >= 0x10000 && p < 0xFFFF0000u && !(p & 3);
}

// A reader with a sticky "everything read" (one failed read and ok stays false; a value not read is 0).
template <class Reader> struct Mem {
    const Reader& read;
    bool ok = true;
    explicit Mem(const Reader& r) : read(r) {}
    bool Get(uint32_t at, void* out, size_t n) {
        if (!read(at, out, n)) {
            std::memset(out, 0, n);
            ok = false;
            return false;
        }
        return true;
    }
    uint32_t U32(uint32_t at) {
        uint32_t v = 0;
        Get(at, &v, 4);
        return v;
    }
    uint16_t U16(uint32_t at) {
        uint16_t v = 0;
        Get(at, &v, 2);
        return v;
    }
    uint8_t U8(uint32_t at) {
        uint8_t v = 0;
        Get(at, &v, 1);
        return v;
    }
    float F32(uint32_t at) {
        float v = 0.0f;
        Get(at, &v, 4);
        return v;
    }
};

// Letters at an address up to their end (at most size - 1 of them), a piece at a time. False: unreadable, or no end within size - 1.
template <class Reader> bool ReadText(const Reader& read, uint32_t at, char* text, int size) {
    if (size < 1)
        return false;
    text[0] = 0;
    if (at < 0x10000 || at >= 0xFFFF0000u)
        return false;
    int n = 0;
    while (n < size - 1) {
        char piece[16];
        int take = 16;
        if (!read(at + static_cast<uint32_t>(n), piece, sizeof(piece))) {
            take = 1;
            if (!read(at + static_cast<uint32_t>(n), piece, 1))
                return false;
        }
        for (int i = 0; i < take && n < size - 1; ++i) {
            text[n] = piece[i];
            if (!piece[i])
                return true;
            ++n;
        }
        text[n] = 0;
    }
    return false;
}

inline bool SameName(const char* a, const char* b) {
    for (;; ++a, ++b) {
        const char ca = *a >= 'a' && *a <= 'z' ? static_cast<char>(*a - 32) : *a, cb = *b >= 'a' && *b <= 'z' ? static_cast<char>(*b - 32) : *b;
        if (ca != cb)
            return false;
        if (!ca)
            return true;
    }
}

// The name of the type a vtable's getType gives (its slot 0: mov eax, <ClassInfo>; ret; [ClassInfo] its ClassInfoData, whose +0 is the name); the
// ClassInfo in *info.
template <class Reader> bool TypeName(const Reader& read, uint32_t vtable, char* name, int size, uint32_t* info = nullptr) {
    uint32_t getType = 0, ci = 0, data = 0, text = 0;
    uint8_t code[6] = {};
    if (size > 0)
        name[0] = 0;
    if (!read(vtable, &getType, 4) || !read(getType, code, 6) || code[0] != 0xB8 || code[5] != 0xC3)
        return false;
    std::memcpy(&ci, code + 1, 4);
    if (info)
        *info = ci;
    return read(ci, &data, 4) && read(data, &text, 4) && ReadText(read, text, name, size);
}

inline uint64_t Fnv(const uint8_t* bytes, size_t size) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < size; ++i) {
        h ^= bytes[i];
        h *= 1099511628211ull;
    }
    return h;
}

// Its place in a sorted table, -1: not in it.
inline int Place(const uint32_t* table, int n, uint32_t v) {
    int lo = 0, hi = n;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (table[mid] < v)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo < n && table[lo] == v ? lo : -1;
}

// ------------------------------------------------------------- the proofs -------------------------------------------------------------

struct CodeRow {
    uint32_t at, size;
    uint64_t fnv;
    const char* what;
};
struct SlotRow {
    uint32_t at, value;
    const char* what;
};
struct NameRow {
    uint32_t vtable;
    const char* name;
};
// What's called and what it goes through, as bf3_mem.exe has it.
constexpr CodeRow kCode[] = {
    {0x00548EE0, 53, 0x9E74668F31FBA5D8ull, "the event fire (an EntityEvent built, the bus's slot 6 called)"},
    {0x00553C40, 5, 0x3CFE89BE32E98C31ull, "the connected bus's slot 6 (on to its dispatch)"},
    {0x005528D0, 481, 0x23B039D2B569F518ull, "the bus's dispatch (the connections found, sent to the client, delivered)"},
    {0x005517F0, 115, 0x337E7C354C9D39BFull, "the bus's delivery to a target"},
    {0x0054C830, 204, 0x86E7880017F39650ull, "the bus's connection table's search"},
    {0x0054CA90, 63, 0x9BA4E965E31D9B5Dull, "the bus's target table's search"},
    {0x0054F300, 100, 0x421EC2F9161C9805ull, "the bus bridge's forward (only its own interface's events)"},
    {0x0057AA20, 174, 0x69137785F47A5339ull, "SequenceEntity's event handler (Start)"},
    {0x00575030, 77, 0x7C351A05DBBE39EDull, "a sequence's play asked"},
    {0x00574240, 100, 0x3D54BC44225BE38Dull, "the sequence manager's queue"},
    {0x00A921F0, 440, 0x7F58BA45D46C43E3ull, "the server's networked event send"},
    {0x00A313C0, 284, 0x16B9DDC48F36903Cull, "the area trigger's fire (its delay, its run-once, its event out)"},
    {0x011914F0, 61, 0x5482154D2C17F6B8ull, "an entity's disable (the run-once's)"},
    {0x00A322D0, 222, 0x3FFA35A777D22209ull, "the area trigger's disable (its slot 39)"},
    {0x011954F0, 77, 0x1B15E08CF8728B09ull, "an entity's own disable"},
    {0x00545C90, 24, 0x2640302D80421EEEull, "an event sent from an entity"},
    {0x00548CC0, 49, 0x444718E783697123ull, "the event fire (its OnDisabled)"},
    {0x011953E0, 68, 0x3930E7A150F5838Full, "an entity's update switch"},
    {0x01195430, 108, 0x4F00B878F2C8AF6Dull, "an entity's event handler (Enable, Disable)"},
    {0x00A2FAE0, 72, 0xB06C47EC8DDB6B22ull, "the area trigger's enable (its slot 38)"},
    // The door itself: its models' rows, how they follow the hub, their buses, the worlds they're kept in.
    {0x01191180, 64, 0x868C43EEE2B1D72Aull, "an entity's transform (its slot 20: its +0x1C, or with bit 0x40000 of +8 the indexed rows)"},
    {0x011911C0, 15, 0xE597E1895B8826BEull, "an entity's slot 21 (its setTransform, on to 0118C980)"},
    {0x0118C980, 117, 0xB8D1D2690E985C40ull, "an entity's setTransform (the new rows written where its slot 20 reads them)"},
    {0x00ADEBD0, 172, 0x3E47707508EE6772ull, "the server's static model's property change (its BlueprintTransform set; +0x10 its bus, +0x14 its data)"},
    {0x010B1030, 293, 0x1903CDF628335D82ull, "the client's static model's property change (its BlueprintTransform set)"},
    {0x00556650, 186, 0xC2DB3FF70A5F8587ull, "a reference's bus chosen (an ObjectBlueprint's a bus of its own, a WorldPartData's its parent's)"},
    {0x005555C0, 233, 0x1A8F87AC5C7CB537ull, "a reference's own bus made (+8 its parent, +0x18 its reference, +0x1C its object)"},
    {0x005492C0, 87, 0x04F7729F857ED67Full, "a reference's own bus's property target passed up to its parent (its slot 18)"},
    {0x005557C0, 95, 0xCFD4DA6F356589E1ull, "a world's entity kept by its class (each class's segments, the enabled first)"},
    {0x00F93C10, 84, 0xAB1FAD757A779B4Eull, "the client's world's constructor (its pointer at 023813A0, its vtable)"},
};
constexpr SlotRow kSlots[] = {
    {0x020793A8 + 0x18, 0x00553C40, "the connected bus's slot 6"},
    {0x020793A8 + 0x40, 0x00551870, "the connected bus's slot 16 (its getEntity)"},
    {0x0207B370 + 0x10, 0x0057AA20, "SequenceEntity's slot 4"},
    {0x020D9758 + 0x10, 0x01195430, "the area trigger's slot 4"},
    {0x020D9758 + 0x78, 0x00A360C0, "the area trigger's slot 30 (its update)"},
    {0x020D9758 + 0x98, 0x00A2FAE0, "the area trigger's slot 38"},
    {0x020D9758 + 0x9C, 0x00A322D0, "the area trigger's slot 39"},
    {0x0206A510, 0x00000000, "the trigger fire's 0.0 (no delay)"},
    {0x020E2F80 + 0x04, 0x00ADEBD0, "the server's static model's slot 1"},
    {0x020E2F80 + 0x50, 0x01191180, "the server's static model's slot 20 (its transform)"},
    {0x020E2F80 + 0x54, 0x011911C0, "the server's static model's slot 21 (its setTransform)"},
    {0x0214A748 + 0x04, 0x010B1030, "the client's static model's slot 1"},
    {0x0214A748 + 0x50, 0x01191180, "the client's static model's slot 20 (its transform)"},
    {0x0214A748 + 0x54, 0x011911C0, "the client's static model's slot 21 (its setTransform)"},
    {0x02079400 + 0x48, 0x005492C0, "a reference's own bus's slot 18"},
};
constexpr NameRow kNames[] = {
    {0x020DE6B0, "ServerSubLevelEntity"},     {0x02078A44, "SubWorldReferenceObjectData"}, {0x02078A34, "SubWorldData"},
    {0x02077C3C, "InterfaceDescriptorData"},  {0x02077C44, "SequenceEntityData"},          {0x0207B370, "SequenceEntity"},
    {0x02077524, "TransformHubEntityData"},   {0x0207A9D0, "TransformHubEntity"},          {0x020779E8, "ReferenceObjectData"},
    {0x021BDC0C, "GeometryTriggerEntityData"}, {0x020D9758, "ServerAreaTriggerEntity"},    {0x02078914, "OBBData"},
    {0x02078D38, "EntityEvent"},              {0x02078E40, "EntityBusBridge"},             {0x020E2F80, "ServerStaticModelEntity"},
    {0x0214A748, "ClientStaticModelEntity"},  {0x021BDF20, "StaticModelEntityData"},
};
struct Table {
    const CodeRow* code;
    int codes;
    const SlotRow* slots;
    int slotRows;
    const NameRow* names;
    int nameRows;
};
inline Table GameTable() {
    return {kCode, static_cast<int>(sizeof(kCode) / sizeof(kCode[0])), kSlots, static_cast<int>(sizeof(kSlots) / sizeof(kSlots[0])), kNames,
            static_cast<int>(sizeof(kNames) / sizeof(kNames[0]))};
}

}  // namespace levelfix

#include "gamebuild1210_levelfix.h"  // (the 2026-12-10 update's: Addr, Table)

namespace levelfix {

struct Proofs {
    bool ok = false;
    char why[160] = {};  // the first not borne out
};
// Every row of the table, then the sub-levels' class: its id the same at +0x14 and +0x16 (no class under it), its ClassInfo the one
// ServerSubLevelEntity's getType gives.
template <class Reader> Proofs Prove(const Reader& read, const Addr& a, const Table& t) {
    Proofs p;
    const auto say = [&](const char* format, const char* what, uint32_t at) {
        std::snprintf(p.why, sizeof(p.why), format, what, at);
        return p;
    };
    for (int i = 0; i < t.codes; ++i) {
        const CodeRow& c = t.code[i];
        uint8_t bytes[512];
        if (c.size > sizeof(bytes) || !read(c.at, bytes, c.size) || Fnv(bytes, c.size) != c.fnv)
            return say("%s (at %08X)", c.what, c.at);
    }
    for (int i = 0; i < t.slotRows; ++i) {
        const SlotRow& s = t.slots[i];
        uint32_t v = 0;
        if (!read(s.at, &v, 4) || v != s.value)
            return say("%s (at %08X)", s.what, s.at);
    }
    for (int i = 0; i < t.nameRows; ++i) {
        char name[64];
        if (!TypeName(read, t.names[i].vtable, name, sizeof(name)) || std::strcmp(name, t.names[i].name) != 0)
            return say("the type behind the vtable %s (%08X)", t.names[i].name, t.names[i].vtable);
    }
    uint16_t id = 0, last = 0;
    uint32_t info = 0;
    char name[64];
    if (!read(a.subLevelType + kClassId, &id, 2) || !read(a.subLevelType + kClassIdLast, &last, 2) || !id || id != last ||
        !TypeName(read, a.subLevelVt, name, sizeof(name), &info) || info != a.subLevelType)
        return say("%s's class (at %08X)", "ServerSubLevelEntity", a.subLevelType);
    // The static models' classes: each the ClassInfo its vtable's getType gives, with an id (classes under them: the ladders', the interactable's).
    const uint32_t models[2][2] = {{a.serverModelVt, a.serverModelType}, {a.clientModelVt, a.clientModelType}};
    for (int k = 0; k < 2; ++k) {
        uint16_t mid = 0, mlast = 0;
        uint32_t minfo = 0;
        if (!read(models[k][1] + kClassId, &mid, 2) || !read(models[k][1] + kClassIdLast, &mlast, 2) || !mid || mlast < mid ||
            !TypeName(read, models[k][0], name, sizeof(name), &minfo) || minfo != models[k][1])
            return say("%s's class (at %08X)", k ? "ClientStaticModelEntity" : "ServerStaticModelEntity", models[k][1]);
    }
    p.ok = true;
    return p;
}

// ------------------------------------------------------------- the sub-levels -------------------------------------------------------------

constexpr int kMostSubLevels = 48, kName = 64;
struct SubLevel {
    uint32_t entity = 0, data = 0, ownBus = 0, bus = 0;  // its entity, its reference's data, the bus it lives on, its own sub-world's bus (0 none)
    bool streamed = false;                               // its streamed-in byte (the log's)
    char name[kName] = {};                               // its BundleName ("" not read)
};
struct Walk {
    bool read = false;  // the world and its list of the class were read
    int count = 0, seen = 0;
    SubLevel at[kMostSubLevels];
};
// The server world's ServerSubLevelEntity entities (its class's own segments, as pickups.cpp walks its pickups'): each with its data, its name and
// its buses; those not of the type, or whose data isn't a SubWorldReferenceObjectData, left out. Into w (its entries past its count left as they
// were: the server's thread keeps one, about 4 KB, rather than one on its stack each walk); WalkSubLevels gives one.
template <class Reader> void WalkSubLevelsInto(const Reader& read, const Addr& a, Walk& w) {
    w.read = false;
    w.count = w.seen = 0;
    Mem<Reader> m(read);
    const uint32_t world = m.U32(a.serverWorld);
    if (!m.ok || !Pointer(world) || m.U32(world) != a.serverWorldVt)
        return;
    const uint16_t first = m.U16(world + kWorldFirstClass), cls = m.U16(a.subLevelType + kClassId);
    const uint32_t lists = m.U32(world + kWorldLists), listsEnd = m.U32(world + kWorldListsEnd);
    if (!m.ok || cls < first || !Pointer(lists))
        return;
    const uint32_t at = lists + 8u * (cls - first);
    if (at + 8 > listsEnd)
        return;
    uint32_t segment = m.U32(at);
    if (!m.ok)
        return;
    w.read = true;
    for (int guard = 0; segment && guard < kMostSegments; ++guard) {
        Mem<Reader> s(read);
        const uint32_t begin = s.U32(segment), end = s.U32(segment + 4), next = s.U32(segment + kSegmentNext);
        if (!s.ok || !Pointer(segment))
            break;
        const int all = end >= begin && end - begin <= 4u * kMostEntities ? static_cast<int>((end - begin) / 4) : 0;
        // Every entry of the segment, the enabled ones and the rest after them (as FindModel reads its class's): in the game every sub-level's
        // entity lies past its segment's active count, which is 0 (read live 2026-11-26 in Swordbreaker's cellar: both segments, 4 and 17
        // sub-levels, MeatMarket, BridgeFight and Cellar among them, active 0; reading [0, active) alone found none, and the fix did nothing).
        const int live = all;
        bool readAll = true;
        for (int from = 0; from < live && readAll; from += kMostSubLevels) {
            uint32_t entities[kMostSubLevels] = {};
            const int take = live - from < kMostSubLevels ? live - from : kMostSubLevels;
            if (!read(begin + 4u * static_cast<uint32_t>(from), entities, 4u * static_cast<uint32_t>(take))) {
                readAll = false;
                break;
            }
            for (int i = 0; i < take; ++i) {
                ++w.seen;
                const uint32_t e = entities[i];
                Mem<Reader> r(read);
                if (!Pointer(e) || r.U32(e) != a.subLevelVt || !r.ok)
                    continue;
                SubLevel l;
                l.entity = e;
                l.data = r.U32(e + kSubData);
                l.ownBus = r.U32(e + kSubOwnBus);
                l.bus = r.U32(e + kSubBus);
                const uint32_t alt = r.U32(e + kSubBusAlt);
                // Its own sub-world's bus: whichever of +0x1C and +0x14 is a connected bus, +0x1C first. In the game it's +0x14 (read live
                // 2026-11-26 in Swordbreaker's cellar: MeatMarket's, BridgeFight's and the cellar's +0x14 each the connected bus whose info's
                // blueprint is the SubWorldData of its own name; their +0x1C another object, vtable 02079458, whose +8 is the parent's bus, so
                // AttachBus refused MeatMarket "not the connected bus" and the fix did nothing).
                if (Pointer(alt)) {
                    Mem<Reader> v(read);
                    const bool here = Pointer(l.bus) && v.U32(l.bus) == a.busVt && v.ok;
                    Mem<Reader> v2(read);
                    if (!here && v2.U32(alt) == a.busVt && v2.ok)
                        l.bus = alt;
                }
                if (!l.bus)
                    l.bus = alt;
                l.streamed = r.U8(e + kSubStreamed) != 0;
                if (!r.ok || !Pointer(l.data) || r.U32(l.data) != a.subWorldRefVt || !r.ok)
                    continue;
                if (!ReadText(read, r.U32(l.data + kRefName), l.name, kName))
                    l.name[0] = 0;
                if (w.count < kMostSubLevels)
                    w.at[w.count++] = l;
            }
        }
        if (!readAll)
            break;
        segment = next;
    }
}
template <class Reader> Walk WalkSubLevels(const Reader& read, const Addr& a) {
    Walk w;
    WalkSubLevelsInto(read, a, w);
    return w;
}
inline const SubLevel* Named(const Walk& w, const char* name) {
    for (int i = 0; i < w.count; ++i)
        if (SameName(w.at[i].name, name))
            return &w.at[i];
    return nullptr;
}

// What didn't read as the level has it (each said once a stretch, its first).
enum class Why : uint8_t {
    kNone,
    kNoBus,          // the sub-level has no bus of its own (not streamed in), or it isn't the connected bus
    kRealm,          // ... not the server's
    kBlueprint,      // its info's blueprint isn't a SubWorldData of its own name
    kEvents,         // a blueprint's event connections not readable, none, or too many
    kOpenDoor,       // MeatMarket's OpenDoor connection: not exactly one, or not from BridgeFight's reference
    kDoorOpen,       // ... its target isn't the DoorOpen sequence (its type, index, length)
    kServerConn,     // ... not among the server's connections the dispatch searches
    kTargets,        // a bus's server target table: not readable, empty, too big, or not sorted
    kDoorOpenEntity, // the DoorOpen sequence's server entity not as the bus delivers to it
    kProps,          // MeatMarket's property connections not readable
    kHub,            // the DoorOpen sequence's hub (its DoorOpen into the hub's In2) not as the level has it
    kDoor,           // the hub's door (its Out into the door's BlueprintTransform) not as the level has it
    kDescriptor,     // BridgeFight's interface descriptor not readable
    kLinks,          // BridgeFight's link connections not readable
    kTrigger,        // a trigger's data: not exactly one, or its OnEnter connections or its fields not as the level has them
    kShape,          // a trigger's boxes not as the level has them
    kTriggerEntity,  // a trigger's server entity not as the bus has it
};
inline const char* WhyWords(Why w) {
    switch (w) {
    case Why::kNone: return "as read";
    case Why::kNoBus: return "its sub-world has no bus of its own (not streamed in), or not the connected bus";
    case Why::kRealm: return "its bus isn't the server's";
    case Why::kBlueprint: return "its bus's blueprint isn't the SubWorldData of its name";
    case Why::kEvents: return "its event connections couldn't be read";
    case Why::kOpenDoor: return "MeatMarket's OpenDoor connection from BridgeFight isn't there once";
    case Why::kDoorOpen: return "the OpenDoor connection's target isn't the DoorOpen sequence (its type, index or length)";
    case Why::kServerConn: return "the OpenDoor connection isn't among the server's connections";
    case Why::kTargets: return "a bus's server target table couldn't be read as sorted";
    case Why::kDoorOpenEntity: return "the DoorOpen sequence's server entity isn't as the bus delivers to it";
    case Why::kProps: return "MeatMarket's property connections couldn't be read";
    case Why::kHub: return "the door's hub (DoorOpen into its In2) isn't as the level has it";
    case Why::kDoor: return "the hub's door (its Out into the door's BlueprintTransform) isn't as the level has it";
    case Why::kDescriptor: return "BridgeFight's interface descriptor couldn't be read";
    case Why::kLinks: return "BridgeFight's link connections couldn't be read";
    case Why::kTrigger: return "its data isn't there once with its OnEnter connections and fields as the level has them";
    case Why::kShape: return "its boxes aren't as the level has them";
    case Why::kTriggerEntity: return "its server entity isn't as the bus has it";
    }
    return "?";
}

// A sub-level's own bus, attached: the connected bus, the server's, its info's blueprint the SubWorldData of its own name.
struct Bus {
    uint32_t entity = 0, data = 0, bus = 0, info = 0, blueprint = 0, parent = 0, refData = 0, link = 0;
    bool streamed = false;
};
template <class Reader> Why AttachBus(const Reader& read, const Addr& a, const SubLevel& s, Bus& out) {
    out = Bus{};
    out.entity = s.entity, out.data = s.data, out.streamed = s.streamed;
    Mem<Reader> m(read);
    uint32_t b[kBusRead / 4] = {};
    if (!Pointer(s.bus) || !read(s.bus, b, sizeof(b)) || b[0] != a.busVt)
        return Why::kNoBus;
    if (((b[kBusFlags / 4] >> 29) & 3) != 1)
        return Why::kRealm;
    out.bus = s.bus;
    out.info = b[kBusInfo / 4];
    out.parent = b[kBusParent / 4];
    out.refData = b[kBusRefData / 4];
    out.link = b[kBusLink / 4];
    out.blueprint = Pointer(out.info) ? m.U32(out.info + kInfoBlueprint) : 0;
    char name[kName];
    if (!m.ok || !Pointer(out.blueprint) || m.U32(out.blueprint) != a.subWorldDataVt || !m.ok ||
        !ReadText(read, m.U32(out.blueprint + kBpName), name, kName) || !SameName(name, s.name))
        return Why::kBlueprint;
    return Why::kNone;
}
// The bus as attached still (each look): its vtable, realm, info and blueprint unchanged.
template <class Reader> bool SameBus(const Reader& read, const Addr& a, const Bus& b) {
    uint32_t w[kBusRead / 4] = {};
    if (!b.bus || !read(b.bus, w, sizeof(w)) || w[0] != a.busVt || ((w[kBusFlags / 4] >> 29) & 3) != 1 || w[kBusInfo / 4] != b.info)
        return false;
    uint32_t bp = 0;
    return read(b.info + kInfoBlueprint, &bp, 4) && bp == b.blueprint;
}

// A blueprint's array (event, property or link connections) of `size`-byte entries: its count at [array - 4]. Into out (most entries); false: none,
// not readable, or more than most.
template <class Reader> bool ReadArray(const Reader& read, uint32_t blueprint, uint32_t field, uint32_t size, void* out, int most, int& count) {
    count = 0;
    uint32_t array = 0, n = 0;
    if (!read(blueprint + field, &array, 4) || !Pointer(array) || !read(array - 4, &n, 4) || !n || n > static_cast<uint32_t>(most))
        return false;
    if (!read(array, out, n * size))
        return false;
    count = static_cast<int>(n);
    return true;
}
template <class Reader> uint32_t ArrayAt(const Reader& read, uint32_t blueprint, uint32_t field) {
    uint32_t array = 0;
    return read(blueprint + field, &array, 4) ? array : 0;
}

struct EventConn {
    uint32_t source, target, sourceEvent, targetEvent, type;
};
struct FieldConn {
    uint32_t source, target, sourceField, targetField;
};
static_assert(sizeof(EventConn) == kEventConnSize && sizeof(FieldConn) == kFieldConnSize, "the connections' sizes");

// A bus's server target table (sorted data pointers) and its entities alongside (the delivery's own lookup: 0x005517F0).
struct Targets {  // (no initializers: a static one is zero, and ReadTargets sets count first)
    int count;
    uint32_t table[kMostTargets];
    uint32_t entities[kMostTargets];
};
template <class Reader> bool ReadTargets(const Reader& read, const Bus& b, Targets& t) {
    t.count = 0;
    uint32_t range[2] = {}, entities = 0;
    if (!read(b.info + kInfoServerTargets, range, sizeof(range)) || !Pointer(range[0]) || range[1] < range[0] || ((range[1] - range[0]) & 3))
        return false;
    const uint32_t n = (range[1] - range[0]) / 4;
    if (!n || n > static_cast<uint32_t>(kMostTargets) || !read(range[0], t.table, n * 4) || !read(b.bus + kBusEntities, &entities, 4) ||
        !Pointer(entities) || !read(entities, t.entities, n * 4))
        return false;
    for (uint32_t i = 1; i < n; ++i)
        if (t.table[i - 1] >= t.table[i])
            return false;
    t.count = static_cast<int>(n);
    return true;
}
inline uint32_t EntityOf(const Targets& t, uint32_t data) {
    const int k = Place(t.table, t.count, data);
    return k >= 0 ? t.entities[k] : 0;
}

// The link a sub-world's bus has up to its parent (the dispatch's forward: +0x38 a bridge, or its descriptor tagged with 1), for the log: what the
// cellar's (known to work after a load) and the bridge fight's look like side by side.
struct Link {
    uint32_t link = 0, parent = 0, refData = 0, bridgeBus = 0, bridgeDescriptor = 0;
    bool bridge = false;      // +0x38 an EntityBusBridge
    bool tagged = false;      // +0x38 its descriptor | 1
    bool parentOk = false;    // its parent the MeatMarket bus and its reference the sub-level's own data
    bool bridgeOk = false;    // the bridge's +4 its bus and +8 its blueprint's descriptor (or the tagged descriptor its blueprint's)
};
template <class Reader> Link ReadLink(const Reader& read, const Addr& a, const Bus& b, uint32_t meatBus) {
    Link l;
    Mem<Reader> m(read);
    l.link = b.link, l.parent = b.parent, l.refData = b.refData;
    l.parentOk = b.parent == meatBus && b.refData == b.data;
    const uint32_t descriptor = m.U32(b.blueprint + kBpDescriptor);
    if (l.link & 1) {
        l.tagged = true;
        l.bridgeOk = m.ok && (l.link & ~1u) == descriptor;
    } else if (Pointer(l.link)) {
        l.bridge = m.U32(l.link) == a.bridgeVt;
        l.bridgeBus = m.U32(l.link + 4);
        l.bridgeDescriptor = m.U32(l.link + 8);
        l.bridgeOk = m.ok && l.bridge && l.bridgeBus == b.bus && l.bridgeDescriptor == descriptor;
    }
    return l;
}

// ------------------------------------------------------------- the stretch -------------------------------------------------------------

struct Trigger {
    bool found = false;
    Why why = Why::kNone;
    uint32_t data = 0, entity = 0;
    int boxes = 0;
    Box box[4] = {};   // the game's own (read from its OBBs)
    bool resetOnEnable = false;
};
// The door's static model in one realm: the model, its bus (its reference's own), its data (that bus's object, the door's blueprint's), the bus's
// parent; its rows shut (its data's own Transform on the door's BlueprintTransform: where the game puts it, 0056D280).
struct Model {
    uint32_t entity = 0, bus = 0, data = 0, parent = 0;
    bool connected = false;  // its bus a connected one (its reference at +0x2C), not a plain one (at +0x18)
    float shutRight[3] = {}, shutAt[3] = {};
};
// How a search for a door's model ended (the log's).
enum class Seek : uint8_t {
    kNotYet,   // not looked for
    kFound,
    kNoWorld,  // the world, or its list of the class, couldn't be read
    kNone,     // none of its static models is the door's
    kTwo,      // two are (neither used)
    kGone,     // found, then gone (its entity freed or put to another use): to be looked for again
};
inline const char* SeekWords(Seek s) {
    switch (s) {
    case Seek::kNotYet: return "not looked for yet";
    case Seek::kFound: return "found";
    case Seek::kNoWorld: return "its world's static models couldn't be read";
    case Seek::kNone: return "not among its world's static models";
    case Seek::kTwo: return "two of its world's static models are it (neither used)";
    case Seek::kGone: return "gone since it was found";
    }
    return "?";
}
struct Door {
    bool found = false;  // the hub and the door's reference as the level has them: the door's models can be looked for
    Why why = Why::kNone;
    uint32_t hubData = 0, doorData = 0;
    float doorAt[3] = {}, doorRight[3] = {}, doorRows[16] = {};  // the reference's BlueprintTransform: the door shut
    Model server, client;                                        // the door itself in each realm (FindModel): none till found
    Seek serverSeek = Seek::kNotYet, clientSeek = Seek::kNotYet;
    int serverLooked = 0, clientLooked = 0;                      // the static models the last search looked at (the log's)
};
struct Stretch {
    bool ok = false;     // MeatMarket and BridgeFight attached, the OpenDoor connection and its sequence found: the door can be opened
    Why why = Why::kNone;
    const char* whose = "";  // ... which part's (ok false)
    Bus meat, bridge, cellar;
    bool haveCellar = false;
    uint32_t openDoorConn = 0, doorOpenData = 0, doorOpenEntity = 0;
    int openDoorIndex = -1;
    Door door;
    Trigger trig[kTriggers];
    int found = 0;       // triggers found
    Link bridgeLink, cellarLink;
    bool Same(const Stretch& o) const {
        return ok == o.ok && meat.bus == o.meat.bus && bridge.bus == o.bridge.bus && meat.entity == o.meat.entity && bridge.entity == o.bridge.entity;
    }
};

// The door's parts in MeatMarket: the hub the DoorOpen sequence writes (its DoorOpen into the hub's In2), the door the hub moves (its Out into the
// door's BlueprintTransform: the door's reference, whose transform is the door shut). Its models are looked for apart (FindModel).
template <class Reader> Door ResolveDoor(const Reader& read, const Addr& a, const Bus& meat, uint32_t doorOpenData) {
    Door d;
    static FieldConn props[kMostConnections];  // (one thread: the game's)
    int n = 0;
    if (!ReadArray(read, meat.blueprint, kBpProps, kFieldConnSize, props, kMostConnections, n)) {
        d.why = Why::kProps;
        return d;
    }
    int hubs = 0, doors = 0;
    for (int i = 0; i < n; ++i)
        if (props[i].source == doorOpenData && props[i].sourceField == kDoorOpenField && props[i].targetField == kIn2)
            d.hubData = props[i].target, ++hubs;
    Mem<Reader> m(read);
    if (hubs != 1 || !Pointer(d.hubData) || m.U32(d.hubData) != a.hubDataVt || m.U16(d.hubData + kIndex) != kHubIndex || !m.ok) {
        d.why = Why::kHub;
        return d;
    }
    for (int i = 0; i < n; ++i)
        if (props[i].source == d.hubData && props[i].sourceField == kOut && props[i].targetField == kBlueprintTransform)
            d.doorData = props[i].target, ++doors;
    float rows[16] = {};
    if (doors != 1 || !Pointer(d.doorData) || m.U32(d.doorData) != a.refDataVt || m.U16(d.doorData + kIndex) != kDoorIndex || !m.ok ||
        !read(d.doorData + kRefTransform, rows, sizeof(rows))) {
        d.why = Why::kDoor;
        return d;
    }
    for (int i = 0; i < 3; ++i) {
        d.doorRight[i] = rows[i];
        d.doorAt[i] = rows[12 + i];
    }
    rows[3] = rows[7] = rows[11] = 0.0f, rows[15] = 1.0f;  // (the rows' fourth floats: padding)
    for (float v : rows)
        if (!std::isfinite(v)) {
            d.why = Why::kDoor;
            return d;
        }
    for (int i = 0; i < 3; ++i)
        if (std::fabs(d.doorAt[i] - kDoorAt[i]) > 0.05f) {
            d.why = Why::kDoor;
            return d;
        }
    std::memcpy(d.doorRows, rows, sizeof(rows));
    d.found = true;
    return d;
}

// Rows on rows (LinearTransforms as the game multiplies them, row vectors: local on parent).
inline void OnRows(const float* local, const float* parent, float* out) {
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 3; ++c)
            out[4 * r + c] = local[4 * r] * parent[c] + local[4 * r + 1] * parent[4 + c] + local[4 * r + 2] * parent[8 + c] + (r == 3 ? parent[12 + c] : 0.0f);
    out[3] = out[7] = out[11] = 0.0f;
    out[15] = 1.0f;
}

// e as the door's static model: of the realm's type, on a bus of its reference's own for the door's reference (a plain one, its object e's data; or
// a connected one, for a blueprint with connections), its data a StaticModelEntityData. Into c (its parent the bus's, its shut rows the data's own
// Transform on the door's).
template <class Reader> bool ModelOf(const Reader& read, const Addr& a, uint32_t e, uint32_t modelVt, const Door& d, Model& c) {
    uint32_t w[kModelRead / 4] = {};
    if (!Pointer(e) || !read(e, w, sizeof(w)) || w[0] != modelVt || !Pointer(w[kModelBus / 4]) || !Pointer(w[kModelData / 4]))
        return false;
    const uint32_t bus = w[kModelBus / 4], data = w[kModelData / 4];
    uint32_t b[kRefBusRead / 4] = {};
    if (!read(bus, b, sizeof(b)))
        return false;
    bool connected = false;
    if (b[0] == a.refBusVt) {
        if (b[kRefBusRef / 4] != d.doorData || b[kRefBusObject / 4] != data)
            return false;
    } else if (b[0] == a.busVt) {
        uint32_t ref = 0;
        if (!read(bus + kBusRefData, &ref, 4) || ref != d.doorData)
            return false;
        connected = true;
    } else {
        return false;
    }
    uint32_t dataVt = 0;
    float local[16] = {};
    if (!read(data, &dataVt, 4) || dataVt != a.modelDataVt || !read(data + kModelTransform, local, sizeof(local)))
        return false;
    local[3] = local[7] = local[11] = 0.0f, local[15] = 1.0f;  // (padding)
    for (float v : local)
        if (!std::isfinite(v))
            return false;
    float shut[16];
    OnRows(local, d.doorRows, shut);
    c = Model{};
    c.entity = e, c.bus = bus, c.data = data, c.parent = b[kRefBusParent / 4], c.connected = connected;
    for (int i = 0; i < 3; ++i)
        c.shutRight[i] = shut[i], c.shutAt[i] = shut[12 + i];
    return true;
}
// The model's bus's parent the realm's MeatMarket: the server's its bus itself; the client's a client bus of its blueprint (the level's data is one
// for both realms).
template <class Reader> bool ParentIs(const Reader& read, const Addr& a, bool client, const Bus& meat, uint32_t parent) {
    if (!client)
        return parent == meat.bus;
    uint32_t p[kBusRead / 4] = {};
    if (!Pointer(parent) || !read(parent, p, sizeof(p)) || p[0] != a.busVt || ((p[kBusFlags / 4] >> 29) & 3) != 0 || !Pointer(p[kBusInfo / 4]))
        return false;
    uint32_t bp = 0;
    return read(p[kBusInfo / 4] + kInfoBlueprint, &bp, 4) && bp == meat.blueprint;
}
// The door's static model in a realm's world: among the world's entities of the realm's static model class (every one of each of its segments:
// 005557C0 keeps a class's entities there, the enabled first, the rest after them), the one that is the door's (ModelOf) under the realm's MeatMarket
// (ParentIs). kMostModels looked at at most; *looked the count.
template <class Reader> Seek FindModel(const Reader& read, const Addr& a, bool client, const Bus& meat, const Door& d, Model& out, int* looked = nullptr) {
    out = Model{};
    if (looked)
        *looked = 0;
    Mem<Reader> m(read);
    const uint32_t world = m.U32(client ? a.clientWorld : a.serverWorld);
    if (!m.ok || !Pointer(world) || m.U32(world) != (client ? a.clientWorldVt : a.serverWorldVt))
        return Seek::kNoWorld;
    const uint16_t first = m.U16(world + kWorldFirstClass), cls = m.U16((client ? a.clientModelType : a.serverModelType) + kClassId);
    const uint32_t lists = m.U32(world + kWorldLists), listsEnd = m.U32(world + kWorldListsEnd);
    if (!m.ok || cls < first || !Pointer(lists) || lists + 8u * (cls - first) + 8 > listsEnd)
        return Seek::kNoWorld;
    uint32_t segment = m.U32(lists + 8u * (cls - first));
    if (!m.ok)
        return Seek::kNoWorld;
    const uint32_t modelVt = client ? a.clientModelVt : a.serverModelVt;
    int seen = 0, found = 0;
    Model hit;
    for (int guard = 0; segment && guard < kMostSegments && seen < kMostModels; ++guard) {
        uint32_t head[kSegmentActive / 4] = {};  // begin, end, ..., next at +0x18
        if (!Pointer(segment) || !read(segment, head, sizeof(head)))
            break;
        const uint32_t begin = head[0], end = head[1], next = head[kSegmentNext / 4];
        const int all = end >= begin && end - begin <= 4u * kMostEntities && !((end - begin) & 3) ? static_cast<int>((end - begin) / 4) : 0;
        bool readAll = true;
        for (int from = 0; from < all && seen < kMostModels && readAll; from += 64) {
            uint32_t entities[64];
            const int take = all - from < 64 ? all - from : 64;
            if (!read(begin + 4u * static_cast<uint32_t>(from), entities, 4u * static_cast<uint32_t>(take))) {
                readAll = false;
                break;
            }
            for (int i = 0; i < take && seen < kMostModels; ++i) {
                ++seen;
                Model c;
                if (ModelOf(read, a, entities[i], modelVt, d, c) && ParentIs(read, a, client, meat, c.parent) && ++found == 1)
                    hit = c;
            }
        }
        if (!readAll)
            break;
        segment = next;
    }
    if (looked)
        *looked = seen;
    if (found > 1)
        return Seek::kTwo;
    if (!found)
        return Seek::kNone;
    out = hit;
    return Seek::kFound;
}

// One of BridgeFight's six triggers by its row: its data the one GeometryTriggerEntityData of its index whose OnEnter connections are its own (their
// count, its signature among them), its fields as the level has them (run once, no delay, not only on leave, off till switched on), its boxes (its
// Geometry links' OBBs, each of its own index, unturned, within kBoxSlack of the level's), its server entity the bus's own for it.
template <class Reader> Trigger ResolveTrigger(const Reader& read, const Addr& a, const Bus& bridge, const Targets& targets, const EventConn* events,
                                               int eventCount, const FieldConn* links, int linkCount, uint32_t descriptor, const TriggerRow& row) {
    Trigger t;
    const auto fail = [&](Why w) {
        Trigger bad;
        bad.why = w;
        return bad;
    };
    // Its data: the sources of OnEnter connections that are triggers of its index.
    uint32_t data = 0;
    int datas = 0, onEnter = 0;
    bool signature = false;
    for (int i = 0; i < eventCount; ++i) {
        const EventConn& c = events[i];
        if (c.sourceEvent != kOnEnter || !Pointer(c.source))
            continue;
        Mem<Reader> m(read);
        if (m.U32(c.source) != a.triggerDataVt || m.U16(c.source + kIndex) != row.index || !m.ok)
            continue;
        if (c.source != data) {
            if (data)
                return fail(Why::kTrigger);  // (two of that index)
            data = c.source;
            ++datas;
        }
        ++onEnter;
        if (c.targetEvent == row.sigEvent) {
            if (row.sigTarget < 0)
                signature = signature || c.target == descriptor;
            else if (Pointer(c.target)) {
                Mem<Reader> n(read);
                signature = signature || (n.U16(c.target + kIndex) == static_cast<uint16_t>(row.sigTarget) && n.ok);
            }
        }
    }
    if (datas != 1 || onEnter != row.onEnter || !signature)
        return fail(Why::kTrigger);
    Mem<Reader> m(read);
    const float delay = m.F32(data + kTrigDelay);
    const uint8_t runOnce = m.U8(data + kTrigRunOnce), onlyOnLeave = m.U8(data + kTrigOnlyOnLeave), enabled = m.U8(data + kTrigEnabled);
    t.resetOnEnable = m.U8(data + kTrigResetOnEnable) != 0;
    if (!m.ok || delay != 0.0f || runOnce != 1 || onlyOnLeave != 0 || enabled != 0)
        return fail(Why::kTrigger);
    // Its boxes.
    bool used[4] = {};
    for (int i = 0; i < linkCount; ++i) {
        const FieldConn& l = links[i];
        if (l.source != data || l.sourceField != kGeometry)
            continue;
        if (t.boxes == row.boxes)
            return fail(Why::kShape);  // (more than the level's)
        float obb[16] = {}, half[3] = {};
        Mem<Reader> o(read);
        if (!Pointer(l.target) || o.U32(l.target) != a.obbDataVt || !o.ok)
            return fail(Why::kShape);
        const uint16_t index = o.U16(l.target + kIndex);
        if (!o.ok || !read(l.target + kObbTransform, obb, sizeof(obb)) || !read(l.target + kObbHalf, half, sizeof(half)))
            return fail(Why::kShape);
        int which = -1;
        for (int k = 0; k < row.boxes; ++k)
            if (row.boxIndex[k] == index && !used[k])
                which = k;
        if (which < 0)
            return fail(Why::kShape);
        used[which] = true;
        const float unturned[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        for (int k = 0; k < 12; ++k)
            if ((k & 3) != 3 && !(std::fabs(obb[k] - unturned[k]) <= 1e-3f))
                return fail(Why::kShape);
        Box& b = t.box[t.boxes++];
        for (int k = 0; k < 3; ++k) {
            b.center[k] = obb[12 + k];
            b.half[k] = half[k];
            if (!(std::fabs(b.center[k] - row.box[which].center[k]) <= kBoxSlack) || !(std::fabs(b.half[k] - row.box[which].half[k]) <= kBoxSlack))
                return fail(Why::kShape);
        }
    }
    if (t.boxes != row.boxes)
        return fail(Why::kShape);
    // Its entity.
    t.data = data;
    t.entity = EntityOf(targets, data);
    Mem<Reader> e(read);
    if (!Pointer(t.entity) || e.U32(t.entity) != a.triggerVt || e.U32(t.entity + kTrigBus) != bridge.bus || e.U32(t.entity + kTrigData) != data || !e.ok)
        return fail(Why::kTriggerEntity);
    t.found = true;
    return t;
}

// The stretch from the sub-levels walked: MeatMarket's and BridgeFight's buses (both needed), the cellar's (its presence), MeatMarket's OpenDoor
// connection (#181: BridgeFight's reference .OpenDoor -> the DoorOpen sequence .Start, networked to client and server; exactly one; among the server's
// connections the dispatch searches) and the sequence's server entity; the door's hub and door; BridgeFight's six triggers; the links up (the log's).
// Into s (the server's thread keeps one; Resolve gives one). The door's models aren't looked for here (FindModel: the runtime looks again till found).
template <class Reader> void ResolveInto(const Reader& read, const Addr& a, const Walk& w, Stretch& s) {
    s = Stretch{};
    const SubLevel* meat = Named(w, kMeatMarket);
    const SubLevel* bridge = Named(w, kBridgeFight);
    const SubLevel* cellar = Named(w, kCellar);
    const auto fail = [&](const char* whose, Why why) {
        s.ok = false;
        s.whose = whose;
        s.why = why;
    };
    if (!meat)
        return fail("MeatMarket", Why::kNoBus);
    if (!bridge)
        return fail("BridgeFight", Why::kNoBus);
    Why why = AttachBus(read, a, *meat, s.meat);
    if (why != Why::kNone)
        return fail("MeatMarket", why);
    why = AttachBus(read, a, *bridge, s.bridge);
    if (why != Why::kNone)
        return fail("BridgeFight", why);
    s.haveCellar = cellar && AttachBus(read, a, *cellar, s.cellar) == Why::kNone;
    // MeatMarket's OpenDoor connection.
    static EventConn events[kMostConnections];  // (one thread: the game's)
    int n = 0;
    if (!ReadArray(read, s.meat.blueprint, kBpEvents, kEventConnSize, events, kMostConnections, n))
        return fail("MeatMarket", Why::kEvents);
    int found = 0;
    for (int i = 0; i < n; ++i)
        if (events[i].sourceEvent == kOpenDoor && events[i].targetEvent == kStart && events[i].type == kNetworkedClientAndServer)
            s.openDoorIndex = i, ++found;
    if (found != 1 || events[s.openDoorIndex].source != s.bridge.data)
        return fail("MeatMarket", Why::kOpenDoor);
    s.openDoorConn = ArrayAt(read, s.meat.blueprint, kBpEvents) + kEventConnSize * static_cast<uint32_t>(s.openDoorIndex);
    s.doorOpenData = events[s.openDoorIndex].target;
    {
        Mem<Reader> m(read);
        if (!Pointer(s.doorOpenData) || m.U32(s.doorOpenData) != a.sequenceDataVt || m.U16(s.doorOpenData + kIndex) != kDoorOpenIndex ||
            static_cast<int32_t>(m.U32(s.doorOpenData + kSeqLength)) != kDoorOpenLength || !m.ok)
            return fail("MeatMarket", Why::kDoorOpen);
    }
    {
        uint32_t range[2] = {};
        static uint32_t conns[kMostConnections];
        if (!read(s.meat.info + kInfoServerConns, range, sizeof(range)) || !Pointer(range[0]) || range[1] < range[0] || ((range[1] - range[0]) & 3) ||
            (range[1] - range[0]) / 4 > static_cast<uint32_t>(kMostConnections) || !read(range[0], conns, range[1] - range[0]))
            return fail("MeatMarket", Why::kServerConn);
        bool in = false;
        for (uint32_t i = 0; i < (range[1] - range[0]) / 4 && !in; ++i)
            in = conns[i] == s.openDoorConn;
        if (!in)
            return fail("MeatMarket", Why::kServerConn);
    }
    static Targets meatTargets;
    if (!ReadTargets(read, s.meat, meatTargets))
        return fail("MeatMarket", Why::kTargets);
    s.doorOpenEntity = EntityOf(meatTargets, s.doorOpenData);
    {
        Mem<Reader> m(read);
        if (!Pointer(s.doorOpenEntity) || m.U32(s.doorOpenEntity) != a.sequenceVt || m.U32(s.doorOpenEntity + kEntBus) != s.meat.bus ||
            m.U32(s.doorOpenEntity + kEntData) != s.doorOpenData || !m.ok)
            return fail("MeatMarket", Why::kDoorOpenEntity);
    }
    s.ok = true;
    s.door = ResolveDoor(read, a, s.meat, s.doorOpenData);
    // BridgeFight's triggers (each its own: one not as read leaves that one alone).
    static EventConn bfEvents[kMostConnections];
    static FieldConn bfLinks[kMostConnections];
    static Targets bfTargets;
    int ne = 0, nl = 0;
    uint32_t descriptor = 0;
    Why all = Why::kNone;
    if (!ReadArray(read, s.bridge.blueprint, kBpEvents, kEventConnSize, bfEvents, kMostConnections, ne))
        all = Why::kEvents;
    else if (!ReadArray(read, s.bridge.blueprint, kBpLinks, kFieldConnSize, bfLinks, kMostConnections, nl))
        all = Why::kLinks;
    else if (!ReadTargets(read, s.bridge, bfTargets))
        all = Why::kTargets;
    else {
        Mem<Reader> m(read);
        descriptor = m.U32(s.bridge.blueprint + kBpDescriptor);
        if (!m.ok || !Pointer(descriptor) || m.U32(descriptor) != a.descriptorVt || !m.ok)
            all = Why::kDescriptor;
    }
    for (int i = 0; i < kTriggers; ++i) {
        if (all != Why::kNone) {
            s.trig[i].why = all;
            continue;
        }
        s.trig[i] = ResolveTrigger(read, a, s.bridge, bfTargets, bfEvents, ne, bfLinks, nl, descriptor, kRows[i]);
        s.found += s.trig[i].found ? 1 : 0;
    }
    s.bridgeLink = ReadLink(read, a, s.bridge, s.meat.bus);
    if (s.haveCellar)
        s.cellarLink = ReadLink(read, a, s.cellar, s.meat.bus);
}
template <class Reader> Stretch Resolve(const Reader& read, const Addr& a, const Walk& w) {
    Stretch s;
    ResolveInto(read, a, w, s);
    return s;
}
// The door's models looked for where not found yet (both realms): the stretch's door as resolved.
template <class Reader> void FindDoor(const Reader& read, const Addr& a, Stretch& s) {
    Door& d = s.door;
    if (!s.ok || !d.found)
        return;
    if (!d.server.entity)
        d.serverSeek = FindModel(read, a, false, s.meat, d, d.server, &d.serverLooked);
    if (!d.client.entity)
        d.clientSeek = FindModel(read, a, true, s.meat, d, d.client, &d.clientLooked);
}

// ------------------------------------------------------------- each look -------------------------------------------------------------

// The player's feet inside a box: within it by kShrinkSide on x and z, kShrinkUp on y (the game's own test is then sure to have him inside).
inline bool Inside(const Box& b, const float* p) {
    return std::fabs(p[0] - b.center[0]) <= b.half[0] - kShrinkSide && std::fabs(p[2] - b.center[2]) <= b.half[2] - kShrinkSide &&
           p[1] >= b.center[1] - b.half[1] + kShrinkUp && p[1] <= b.center[1] + b.half[1] - kShrinkUp;
}
inline bool InsideAny(const Trigger& t, const float* p) {
    for (int i = 0; i < t.boxes; ++i)
        if (Inside(t.box[i], p))
            return true;
    return false;
}

struct TriggerNow {
    bool read = false;          // its entity as resolved (vtable, bus, data)
    bool on = false;            // enabled
    bool feetInside = false;    // the player's feet inside one of its boxes (Inside)
    uint32_t update = 0;        // its update's switch (0: none)
    uint32_t nearFar = 0;       // its +0x44
    int inside = 0;             // soldiers in its inside list (-1: not readable as one)
    bool insideHasYou = false;  // ... the player's soldier among them
};
struct PartNow {                // one realm's model of the door
    bool same = false;          // the model as found (its vtable, bus and data, its bus the door's reference's): else gone, looked for again
    bool read = false;          // its rows read as the door's pose (unit rows, its place the door's own)
    float degrees = 0.0f;       // its turn from its rows shut
    float at[3] = {};
};
struct DoorNow {
    bool read = false;          // either model's rows read
    float degrees = 0.0f;       // the least turned of those read: the rules' door (it reads shut while either does)
    PartNow server, client;     // the server's model (its collision), the client's (what the player sees)
};
struct Sense {
    bool stretch = false;       // the stretch resolved (Stretch::ok) and its buses as attached
    bool calls = true;          // the game's calls may be made (its networked send its own: the caller's to say)
    bool cellar = false;        // the cellar part still in (its bus attached as before)
    uint32_t meatBus = 0, bridgeBus = 0, soldier = 0, corridor = 0;  // the life's keys (with the corridor trigger's entity)
    bool havePlayer = false;
    float player[3] = {};       // the player's soldier's feet (the server's)
    TriggerNow trig[kTriggers];
    DoorNow door;
    bool triggers = true;       // a trigger that stays on may be fired (weapon.txt levelfixes 2: the caller's to say); else only said
};

// An entity's transform (rows right, up, forward, translation) as pickups.cpp reads it: its +0x1C, or with bit 0x40000 of +8 an index into rows.
template <class Reader> bool ReadTransform(const Reader& read, uint32_t entity, float* out16) {
    uint32_t at = 0, flags = 0;
    if (!read(entity + kSoldierTransform, &at, 4) || !Pointer(at) || !read(entity + kEntityFlags, &flags, 4))
        return false;
    if (flags & 0x40000) {
        uint8_t index = 0;
        if (!read(at + 6, &index, 1))
            return false;
        at = at + 0x10 + 0x50u * index;
    }
    float m[16];
    if (!read(at, m, sizeof(m)))
        return false;
    for (float v : m)
        if (!std::isfinite(v))
            return false;
    std::memcpy(out16, m, sizeof(m));
    return true;
}

inline float Length3(const float* v) {
    return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}
// The angle between two directions (degrees).
inline float Degrees(const float* a, const float* b) {
    const float la = Length3(a), lb = Length3(b);
    if (!(la > 1e-6f) || !(lb > 1e-6f))
        return 0.0f;
    float c = (a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / (la * lb);
    c = c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c;
    return std::acos(c) * 57.2957795f;
}

// A found model as found still: of its realm's type, its bus and data as found, its bus still its reference's own for the door's.
template <class Reader> bool SameModel(const Reader& read, const Addr& a, bool client, const Model& m, uint32_t doorData) {
    uint32_t w[kModelRead / 4] = {};
    if (!m.entity || !read(m.entity, w, sizeof(w)) || w[0] != (client ? a.clientModelVt : a.serverModelVt) || w[kModelBus / 4] != m.bus ||
        w[kModelData / 4] != m.data)
        return false;
    uint32_t vt = 0, ref = 0;
    return read(m.bus, &vt, 4) && vt == (m.connected ? a.busVt : a.refBusVt) && read(m.bus + (m.connected ? kBusRefData : kRefBusRef), &ref, 4) &&
           ref == doorData;
}
// The door's pose in one realm: its model's rows where the game's getTransform reads them (ReadTransform: 01191180), unit length, its place its
// shut place's (the slack: the hinge's), its turn from its shut rows.
template <class Reader> PartNow ReadPart(const Reader& read, const Addr& a, bool client, const Model& m, const Door& d) {
    PartNow n;
    if (!d.found || !m.entity || !SameModel(read, a, client, m, d.doorData))
        return n;
    n.same = true;
    float rows[16];
    if (!ReadTransform(read, m.entity, rows))
        return n;
    for (int r = 0; r < 3; ++r)
        if (std::fabs(Length3(rows + 4 * r) - 1.0f) > 0.02f)
            return n;
    float off[3];
    for (int i = 0; i < 3; ++i) {
        n.at[i] = rows[12 + i];
        off[i] = rows[12 + i] - m.shutAt[i];
    }
    if (Length3(off) > kDoorSlack)
        return n;
    n.degrees = Degrees(rows, m.shutRight);
    n.read = true;
    return n;
}
// The door as the rules see it: both models read, the least turned of them (it reads shut while either does: the player can't go through a door
// either realm holds shut).
template <class Reader> DoorNow ReadDoor(const Reader& read, const Addr& a, const Door& d) {
    DoorNow n;
    n.server = ReadPart(read, a, false, d.server, d);
    n.client = ReadPart(read, a, true, d.client, d);
    if (n.server.read && n.client.read)
        n.read = true, n.degrees = n.server.degrees < n.client.degrees ? n.server.degrees : n.client.degrees;
    else if (n.server.read || n.client.read)
        n.read = true, n.degrees = n.server.read ? n.server.degrees : n.client.degrees;
    return n;
}

// One look: the buses as attached, the cellar's still there, each trigger's entity as resolved (on or off, the feet in its boxes, and its state for the
// log), the door's two models' poses, the player's feet. Cheap (a few hundred bytes): every tick of the player's soldier.
template <class Reader> Sense Look(const Reader& read, const Addr& a, const Stretch& s, uint32_t soldier) {
    Sense n;
    if (!s.ok || !SameBus(read, a, s.meat) || !SameBus(read, a, s.bridge))
        return n;
    n.stretch = true;
    n.cellar = s.haveCellar && SameBus(read, a, s.cellar);
    n.meatBus = s.meat.bus;
    n.bridgeBus = s.bridge.bus;
    n.soldier = soldier;
    n.corridor = s.trig[kCorridor].entity;
    float t[16];
    if (soldier && ReadTransform(read, soldier, t)) {
        n.havePlayer = true;
        n.player[0] = t[12], n.player[1] = t[13], n.player[2] = t[14];
    }
    for (int i = 0; i < kTriggers; ++i) {
        const Trigger& g = s.trig[i];
        if (!g.found)
            continue;
        uint32_t w[kTrigRead / 4] = {};
        if (!read(g.entity, w, sizeof(w)) || w[0] != a.triggerVt || w[kTrigBus / 4] != s.bridge.bus || w[kTrigData / 4] != g.data)
            continue;
        TriggerNow& now = n.trig[i];
        now.read = true;
        now.on = ((w[kEnabledByte / 4] >> (8 * (kEnabledByte & 3))) & 1) != 0;
        now.feetInside = n.havePlayer && InsideAny(g, n.player);
        now.update = w[kTrigUpdate / 4];
        now.nearFar = w[kTrigNear / 4];
        const uint32_t begin = w[kTrigInside / 4], end = w[kTrigInsideEnd / 4];
        if (end >= begin && end - begin <= 8u * 64 && !((end - begin) & 7) && (begin == end || Pointer(begin))) {
            now.inside = static_cast<int>((end - begin) / 8);
            for (int k = 0; k < now.inside && k < 8 && soldier; ++k) {
                Mem<Reader> m(read);
                const uint32_t weak = m.U32(begin + 8u * static_cast<uint32_t>(k));
                const uint32_t who = Pointer(weak) ? m.U32(weak) : 0;
                if (m.ok && who && who - 8 == soldier)
                    now.insideHasYou = true;
            }
        } else {
            now.inside = -1;
        }
    }
    n.door = ReadDoor(read, a, s.door);
    return n;
}

// ------------------------------------------------------------- the rules -------------------------------------------------------------

enum class Note : uint8_t {
    kLife,             // a life on this stretch (its keys new: a load, a death's reload)
    kStarted,          // the fight is over: the bridge fight's Start's triggers on
    kDoorAlreadyOpen,  // the door reads open as the fight ends: not fired (watched)
    kDoorOpen,         // the door read kDoorCheckMs after a fire: open (degrees)
    kDoorShut,         // ... still shut (degrees): fired again kDoorAgainMs after the last while it stays so
    kDoorUnread,       // ... its state couldn't be read (fired once, never again)
    kGaveUp,           // the door read shut after the last fire a life allows
    kFiredItself,      // a trigger fired by itself, the game's own way (nothing done)
    kCrossed,          // the street crossed (its trigger fired): the door left to the game from here on
    kStuck,            // a trigger on kStuckMs after the feet were in it, left so (Sense::triggers false)
};
enum class Act : uint8_t { kNone, kOpenDoor, kFireTrigger };

struct TriggerLife {
    bool seenOn = false, fired = false, firedByUs = false, saidStuck = false;
    unsigned long long enteredAt = 0;  // the first look with it on and the feet inside one of its boxes (0 none)
};
struct Life {
    bool live = false;
    uint32_t meatBus = 0, bridgeBus = 0, soldier = 0, corridor = 0;
    bool started = false, crossed = false;
    unsigned long long startedAt = 0;
    int doorFires = 0;
    unsigned long long doorFiredAt = 0;
    unsigned long long shutSince = 0;  // the first look of the door reading shut since it last read otherwise (0: not shut)
    bool doorChecked = true, saidAlreadyOpen = false, saidGaveUp = false;
    TriggerLife trig[kTriggers];
};
constexpr int kMostNotes = 12;
struct Step {
    Act act = Act::kNone;
    int trigger = -1;                // kFireTrigger: which
    int doorFire = 0;                // kOpenDoor: its number this life (1 the first)
    bool doorRead = false;           // ... the door's state as it was fired
    float doorDegrees = 0.0f;
    int notes = 0;
    Note note[kMostNotes] = {};
    int noteTrigger[kMostNotes] = {};
    float noteDegrees[kMostNotes] = {};
    void Add(Note n, int trigger = -1, float degrees = 0.0f) {
        if (notes < kMostNotes) {
            note[notes] = n, noteTrigger[notes] = trigger, noteDegrees[notes] = degrees;
            ++notes;
        }
    }
};

// One look's rules (the server's thread, each tick of the player's soldier). At most one of the game's calls a tick: the door's first.
//   - No stretch this look (another level, another part of this one, a look that didn't read): nothing (the caller forgets the life once the stretch
//     has been gone a while: a load).
//   - A new life when its keys change (MeatMarket's bus, BridgeFight's, the soldier: a load makes them all anew).
//   - The fight is over once one of the bridge fight's Start's triggers is on: before that nothing at all, whatever else is read.
//   - The door: fired once the fight is over (kSettleMs on), while the cellar part is in, the street not crossed and the player inside the building
//     (south of the door), unless it reads open (then watched: fired once it has read shut kShutForMs on end); read kDoorCheckMs after each fire;
//     fired again only once it has read shut (under kShutDegrees) kShutForMs on end, kDoorAgainMs after the last, kDoorMost a life. The door: the
//     least turned of its two models read (the server's, the client's: ReadDoor).
//   - Each trigger: on, the feet inside one of its boxes at a look, still on kStuckMs after that first look: fired, once a life, with Sense::triggers;
//     without it said, once a life, and left. One that goes off by
//     itself fired the game's own way (said).
//   - No call at all while the caller says none may be made (Sense::calls).
inline Step Decide(Life& life, const Sense& s, unsigned long long nowMs) {
    Step out;
    if (!s.stretch)
        return out;
    if (!life.live || life.meatBus != s.meatBus || life.bridgeBus != s.bridgeBus || life.soldier != s.soldier) {
        life = Life{};
        life.live = true;
        life.meatBus = s.meatBus, life.bridgeBus = s.bridgeBus, life.soldier = s.soldier, life.corridor = s.corridor;
        out.Add(Note::kLife);
    }
    // The triggers' own history: on, then off without us (fired by itself).
    for (int i = 0; i < kTriggers; ++i) {
        const TriggerNow& t = s.trig[i];
        TriggerLife& l = life.trig[i];
        if (!t.read)
            continue;
        if (t.on) {
            l.seenOn = true;
        } else if (l.seenOn && !l.fired) {
            l.fired = true;
            out.Add(Note::kFiredItself, i);
        }
    }
    if (!life.started)
        for (int i = 0; i < kTriggers; ++i)
            if (kRows[i].byStart && s.trig[i].read && s.trig[i].on) {
                life.started = true;
                life.startedAt = nowMs;
                out.Add(Note::kStarted);
                break;
            }
    if (!life.started)
        return out;
    if (!life.crossed && life.trig[kCrossing].fired) {
        life.crossed = true;
        out.Add(Note::kCrossed);
    }
    // The door: its read after a fire.
    if (life.doorFires && !life.doorChecked && nowMs - life.doorFiredAt >= kDoorCheckMs) {
        life.doorChecked = true;
        if (!s.door.read)
            out.Add(Note::kDoorUnread);
        else if (s.door.degrees >= kOpenDegrees)
            out.Add(Note::kDoorOpen, -1, s.door.degrees);
        else if (life.doorFires < kDoorMost)
            out.Add(Note::kDoorShut, -1, s.door.degrees);
        else if (!life.saidGaveUp) {
            life.saidGaveUp = true;
            out.Add(Note::kGaveUp, -1, s.door.degrees);
        }
    }
    // ... and its fires.
    if (s.door.read && s.door.degrees < kShutDegrees) {
        if (!life.shutSince)
            life.shutSince = nowMs ? nowMs : 1;
    } else {
        life.shutSince = 0;
    }
    const bool may = s.calls && s.cellar && !life.crossed && s.havePlayer && s.player[2] < kInsideZ;
    if (may && life.doorFires == 0 && nowMs - life.startedAt >= kSettleMs) {
        if (s.door.read && s.door.degrees >= kOpenDegrees) {
            if (!life.saidAlreadyOpen) {
                life.saidAlreadyOpen = true;
                out.Add(Note::kDoorAlreadyOpen, -1, s.door.degrees);
            }
        } else if (!life.saidAlreadyOpen || (life.shutSince && nowMs - life.shutSince >= kShutForMs)) {
            // (Once it has read open, only once it has read shut a second on end, as for a fire again: the game's own swing from shut, its
            // corridor's OpenDoor replayed, is left to open it.)
            out.act = Act::kOpenDoor;
        }
    } else if (may && life.doorFires > 0 && life.doorChecked && life.shutSince && nowMs - life.shutSince >= kShutForMs && life.doorFires < kDoorMost &&
               nowMs - life.doorFiredAt >= kDoorAgainMs) {
        out.act = Act::kOpenDoor;
    }
    if (out.act == Act::kOpenDoor) {
        life.doorFires++;
        life.doorFiredAt = nowMs;
        life.doorChecked = false;
        out.doorFire = life.doorFires;
        out.doorRead = s.door.read;
        out.doorDegrees = s.door.degrees;
    }
    // The triggers that didn't fire with the feet in them.
    for (int i = 0; i < kTriggers; ++i) {
        const TriggerNow& t = s.trig[i];
        TriggerLife& l = life.trig[i];
        if (!t.read || !t.on || l.fired) {
            l.enteredAt = 0;
            continue;
        }
        if (t.feetInside && !l.enteredAt)
            l.enteredAt = nowMs ? nowMs : 1;
        if (!s.triggers) {
            if (l.enteredAt && !l.saidStuck && nowMs - l.enteredAt >= kStuckMs)
                l.saidStuck = true, out.Add(Note::kStuck, i);
            continue;
        }
        if (s.calls && l.enteredAt && nowMs - l.enteredAt >= kStuckMs && out.act == Act::kNone) {
            out.act = Act::kFireTrigger;
            out.trigger = i;
            l.fired = l.firedByUs = true;
        }
    }
    return out;
}

// ------------------------------------------------------------- the log's words -------------------------------------------------------------

inline const char* TriggerName(int i) {
    return i >= 0 && i < kTriggers ? kRows[i].guid : "?";
}

}  // namespace levelfix
