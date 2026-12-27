// The level fixes (src/levelfix.h, and src/levelfix.cpp compiled in with every call out of it stubbed) without the game: Operation Swordbreaker's
// laundry street door kept open from the fist fight's end, and the stretch's run-once triggers fired if the game's don't, on made-up memory laid out
// as bf3.exe 1.6.0.0 keeps it (a server world with its sub-levels in its class's segments; MeatMarket's, BridgeFight's and the cellar's buses, infos,
// blueprints and connections, the target tables holding the event and link connections' targets alone as 00553810 builds them, so not the hub; the
// DoorOpen sequence, its hub and the door's reference; the door's static model in each world's class segments, each on its reference's own bus; a
// client world with a client MeatMarket bus; the six triggers, their boxes and entities; the player's soldier).
//   L1  the proofs on the made-up image: every row borne out; each kind broken alone (a byte of code, a slot, a type's name, the class's two ids, the
//       class's ClassInfo not its vtable's): that one named
//   L2  the proofs against the real code (build\bf3_mem.exe and the 2026-12-10 update's, SKIP without them): every row of the table the DLL goes by; the network send's pointer as
//       the dump has it; the level's ids are its names' hashes
//   L3  the walk: the sub-levels of two segments, their names (any case), another type's entity and another type's data left out; the world's vtable
//       not the world's, the class past the lists' end: nothing
//   L4  the stretch: MeatMarket's OpenDoor connection #181, its DoorOpen sequence and its server entity, the hub and the door's reference (the hub in
//       no target table), the six triggers with their boxes and entities, the links up; each check broken alone: the part it's of left alone and
//       named (a second OpenDoor connection, its source not BridgeFight's, its type, its target's length, not among the server's connections, an
//       unsorted target table, the sequence's entity not the bus's, the hub's In2 link, the door's place, a trigger's signature, its OnEnter count,
//       its run-once, a box 0.2 m off, a box turned, a fifth box, the trigger's entity not the bus's, the cellar's bus gone); the door's models found
//       in both worlds, each search's checks broken alone (its bus another reference's, its parent another sub-level's or the other realm's or
//       another blueprint's, its data not its bus's object or not a model's, no client world, its vtable, the class past the lists' end, a second
//       model of the door's), a connected bus, the model's own Transform turned, indexed rows
//   L5  a look: the triggers' bits, the feet in a box (within it by the margins, not at its edge), the inside list with the player in it, the door's
//       turn from its models (both shut, both open, one open and one shut: the least turned, one gone, one 3 m off), the buses changed
//   L6  the rules live: nothing before the fight's end; the door fired once 3 s after it (the player in the cellar), read open 2.5 s on; the triggers
//       firing by themselves: said, never fired; the street crossed: nothing more
//   L7  the rules after a load: the corridor's trigger dead: fired 1.5 s after the feet were in it, once; a fast crossing of the street's trigger
//       (0.6 s inside): fired 1.5 s after; the walkway's hold by its fourth box; a trigger that fires itself 1.2 s in: never fired
//   L8  the door: shut 2.5 s after a fire: fired again 5 s after the last, three a life at most, then said; already open: not fired, a look under
//       30 degrees (the game's own swing replayed) not fired, fired once it has read shut a second; its state not read: fired once, said, never
//       again; the player north of the door, the cellar out, the street crossed, no calls: not fired
//   L9  lives: a death's reload (new buses, a new soldier): the door fired again; the stretch gone 2 s (a load) then back with the same keys: anew;
//       a look not read: the life kept (no second fire)
//   L10 the runtime (levelfix.cpp): the proofs once (its line); a tick resolves the stretch (its lines); the door's fire with MeatMarket's bus,
//       BridgeFight's reference and OpenDoor, on the ticking thread; a stuck trigger's own fire with an EntityEvent (its vtable, OnEnter, no bus);
//       one call a tick; the notes said in order
//   L11 the runtime's guards: on with no line, "levelfixes 0" (nothing, Wanted false), a fault in the game's call (off for the session, said once, nothing more), a
//       tick on another thread (nothing, said once), the network send not the game's own (nothing called, said once), a proof not borne out (never
//       ready), no Swordbreaker (another level: nothing, not a line), a stretch not as read (said once, read again within a second once right), a
//       death's reload (the stretch gone 2.5 s and back: a new life, the door fired again)
//   L12 the lines: none with the self-test's words for a failure (fail, error, exception)
//   L13 the door itself at run time (the review's finding 1): the server's model turned by the fire, yours not (the networked Start lost): shut as you
//       see it 2.5 s on, said with both turns, fired again, open once yours turns; your model found 3 s after the stretch (a late client part): said,
//       read from then on; a model gone (freed): said once, looked for again, found anew; neither found: searched every 2 s, 30 times at most, said
//       once, the door fired once and its turn said unread with why; both found only after the first fire's check: read shut, fired again
//   L14 the stretch read again only when the walk lists its sub-levels otherwise (the review's finding 2): the cellar listed with a bus that doesn't
//       attach (the street crossed) isn't read again every walk; a new cellar bus is
// Usage: levelfixtest [<folder with bf3_mem.exe>] [log] [lines]   (build by default, from the project's folder; log: a failed check shows the lines
// since its runtime row began; lines: every line the runtime wrote, at the end; the exit code is the number of failed checks)

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

// The game's clock, the test's.
static ULONGLONG g_now = 5000000;
static ULONGLONG FakeTicks() {
    return g_now;
}
#define GetTickCount64 FakeTicks
#include "../src/levelfix.cpp"
#undef GetTickCount64

namespace {

std::vector<std::string> g_log;
size_t g_logMark = 0;

}  // namespace

namespace camera {
bool SafeRead(uintptr_t address, void* out, size_t size) {
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(address), size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
}  // namespace camera
namespace logx {
void Write(const char* fmt, ...) {
    char line[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx

namespace {

using namespace levelfix;

int g_failed = 0, g_counted = 0, g_skipped = 0;
bool g_showLog = false;

void Check(const char* id, bool pass, const char* format, ...) {
    char what[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(what, sizeof(what), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s\n", id, pass ? "PASS" : "FAIL", what);
    ++g_counted;
    if (!pass) {
        ++g_failed;
        if (g_showLog)
            for (size_t i = g_logMark; i < g_log.size(); ++i)
                std::printf("       log: %s\n", g_log[i].c_str());
    }
}
void Skip(const char* id, const char* what) {
    std::printf("%-4s SKIP  %s\n", id, what);
    ++g_skipped;
}
int Said(const char* text) {
    int n = 0;
    for (size_t i = g_logMark; i < g_log.size(); ++i)
        if (g_log[i].find(text) != std::string::npos)
            ++n;
    return n;
}
void Mark() {
    g_logMark = g_log.size();
}

// ------------------------------------------------------------- made-up memory -------------------------------------------------------------

constexpr size_t kArena = 16u << 20;
uint8_t* g_arena = nullptr;
uint32_t g_base = 0;
size_t g_used = 0;

uint32_t Alloc(size_t n, size_t align = 16) {
    g_used = (g_used + align - 1) & ~(align - 1);
    const uint32_t at = g_base + static_cast<uint32_t>(g_used);
    std::memset(g_arena + g_used, 0, n);
    g_used += n;
    return at;
}
template <class T> void Put(uint32_t at, T v) {
    std::memcpy(g_arena + (at - g_base), &v, sizeof(T));
}
template <class T> T Get(uint32_t at) {
    T v;
    std::memcpy(&v, g_arena + (at - g_base), sizeof(T));
    return v;
}
uint32_t Text(const char* s) {
    const size_t n = std::strlen(s) + 1;
    const uint32_t at = Alloc(n, 4);
    std::memcpy(g_arena + (at - g_base), s, n);
    return at;
}
// The pure functions' reader: what's been made, nothing past it.
struct ArenaReader {
    bool operator()(uint32_t at, void* out, size_t n) const {
        if (at < g_base || at - g_base + n > g_used)
            return false;
        std::memcpy(out, g_arena + (at - g_base), n);
        return true;
    }
};

// ------------------------------------------------------------- the made-up game -------------------------------------------------------------

struct Sub {
    uint32_t entity = 0, data = 0, bus = 0, info = 0, bp = 0, events = 0, props = 0, links = 0, descriptor = 0, targets = 0, entities = 0, link = 0;
    int eventCount = 0, propCount = 0, linkCount = 0, targetCount = 0;
};

struct Game {
    Addr a;
    std::vector<CodeRow> code;
    std::vector<SlotRow> slots;
    std::vector<NameRow> names;
    Table table{};
    uint32_t worldPtr = 0, world = 0, lists = 0, seg1 = 0, seg2 = 0, classInfo = 0;
    Sub meat, bridge, cellar, bazaar;
    uint32_t openDoorConn = 0, doorOpenData = 0, doorOpenEntity = 0, hubData = 0, doorData = 0;
    // The door's models: the server's and the client's, each on a bus of its reference's own, its rows; their data; the client's world and its
    // MeatMarket bus; each world's segment of static models (the door's among others).
    uint32_t modelData = 0, serverModel = 0, serverRefBus = 0, serverRows = 0, clientModel = 0, clientRefBus = 0, clientRows = 0;
    uint32_t clientWorldPtr = 0, clientWorld = 0, clientLists = 0, clientMeatBus = 0, clientMeatInfo = 0, serverModelSeg = 0, clientModelSeg = 0;
    uint32_t serverModelList = 0, clientModelList = 0;
    int serverModels = 0, clientModels = 0;
    uint32_t serverConns = 0;
    int serverConnCount = 0;
    uint32_t trigData[kTriggers] = {}, trigEntity[kTriggers] = {}, obb[kTriggers][4] = {};
    uint32_t soldier = 0, soldierRows = 0;
    uint32_t netSendPtr = 0;
    uint32_t sigTargets[kTriggers] = {};
};
Game g;

// A type: its vtable (slot 0 a getType stub: mov eax, <ClassInfo>; ret), its ClassInfo, its ClassInfoData, its name.
uint32_t MakeType(const char* name, uint32_t* infoOut = nullptr) {
    const uint32_t vt = Alloc(0x100), stub = Alloc(8), ci = Alloc(0x20), data = Alloc(0x10), text = Text(name);
    Put<uint8_t>(stub, 0xB8);
    Put<uint32_t>(stub + 1, ci);
    Put<uint8_t>(stub + 5, 0xC3);
    Put<uint32_t>(vt, stub);
    Put<uint32_t>(ci, data);
    Put<uint32_t>(data, text);
    if (infoOut)
        *infoOut = ci;
    return vt;
}

uint32_t Array(uint32_t entrySize, int count) {
    const uint32_t block = Alloc(4 + entrySize * static_cast<uint32_t>(count) + 16);
    Put<uint32_t>(block, static_cast<uint32_t>(count));
    return block + 4;
}

void PutEvent(uint32_t events, int i, uint32_t source, uint32_t target, uint32_t sourceEvent, uint32_t targetEvent, uint32_t type) {
    const uint32_t at = events + kEventConnSize * static_cast<uint32_t>(i);
    Put<uint32_t>(at, source), Put<uint32_t>(at + 4, target), Put<uint32_t>(at + 8, sourceEvent), Put<uint32_t>(at + 12, targetEvent),
        Put<uint32_t>(at + 16, type);
}
void PutField(uint32_t array, int i, uint32_t source, uint32_t target, uint32_t sourceField, uint32_t targetField) {
    const uint32_t at = array + kFieldConnSize * static_cast<uint32_t>(i);
    Put<uint32_t>(at, source), Put<uint32_t>(at + 4, target), Put<uint32_t>(at + 8, sourceField), Put<uint32_t>(at + 12, targetField);
}
uint32_t Data(uint32_t vt, uint16_t index, size_t size = 0x40) {
    const uint32_t d = Alloc(size);
    Put<uint32_t>(d, vt);
    Put<uint16_t>(d + kIndex, index);
    return d;
}

// A sub-level: its entity, its reference's data with its name, its bus, info and SubWorldData of that name.
void MakeSub(Sub& s, const char* name, uint32_t parentBus) {
    s.data = Data(g.a.subWorldRefVt, 1, 0x70);
    Put<uint32_t>(s.data + kRefName, Text(name));
    s.bp = Data(g.a.subWorldDataVt, 0, 0x30);
    Put<uint32_t>(s.bp + kBpName, Text(name));
    s.info = Alloc(0xC0);
    Put<uint32_t>(s.info + kInfoBlueprint, s.bp);
    s.bus = Alloc(0x40);
    Put<uint32_t>(s.bus, g.a.busVt);
    Put<uint32_t>(s.bus + kBusParent, parentBus);
    Put<uint32_t>(s.bus + kBusFlags, 1u << 29);
    Put<uint32_t>(s.bus + kBusRefData, s.data);
    Put<uint32_t>(s.bus + kBusInfo, s.info);
    s.entity = Alloc(0x80);
    Put<uint32_t>(s.entity, g.a.subLevelVt);
    Put<uint32_t>(s.entity + kEntityFlags, 1);
    Put<uint32_t>(s.entity + kSubOwnBus, parentBus);
    Put<uint32_t>(s.entity + kSubData, s.data);
    Put<uint32_t>(s.entity + kSubBus, s.bus);
    Put<uint8_t>(s.entity + kSubStreamed, 1);
    s.descriptor = Data(g.a.descriptorVt, 0, 0x20);
    Put<uint32_t>(s.bp + kBpDescriptor, s.descriptor);
}
// Its server target table (sorted data) and entities alongside.
void MakeTargets(Sub& s, std::vector<std::pair<uint32_t, uint32_t>> pairs) {
    for (size_t i = 0; i < pairs.size(); ++i)
        for (size_t k = i + 1; k < pairs.size(); ++k)
            if (pairs[k].first < pairs[i].first)
                std::swap(pairs[i], pairs[k]);
    s.targetCount = static_cast<int>(pairs.size());
    s.targets = Alloc(4 * pairs.size() + 4);
    s.entities = Alloc(4 * pairs.size() + 4);
    for (size_t i = 0; i < pairs.size(); ++i) {
        Put<uint32_t>(s.targets + 4 * static_cast<uint32_t>(i), pairs[i].first);
        Put<uint32_t>(s.entities + 4 * static_cast<uint32_t>(i), pairs[i].second);
    }
    Put<uint32_t>(s.info + kInfoServerTargets, s.targets);
    Put<uint32_t>(s.info + kInfoServerTargets + 4, s.targets + 4 * static_cast<uint32_t>(pairs.size()));
    Put<uint32_t>(s.bus + kBusEntities, s.entities);
}

void PutRows(uint32_t at, float degreesY, const float* place) {
    const float r = degreesY * 3.14159265f / 180.0f, c = std::cos(r), sn = std::sin(r);
    const float rows[16] = {c, 0, -sn, 0, 0, 1, 0, 0, sn, 0, c, 0, place[0], place[1], place[2], 1};
    for (int i = 0; i < 16; ++i)
        Put<float>(at + 4 * static_cast<uint32_t>(i), rows[i]);
}
// The door's models (the server's, the client's, or both) turned so far from shut.
void ServerDoorAt(float degrees) {
    PutRows(g.serverRows, degrees, kDoorAt);
}
void ClientDoorAt(float degrees) {
    PutRows(g.clientRows, degrees, kDoorAt);
}
void DoorAt(float degrees) {
    ServerDoorAt(degrees);
    ClientDoorAt(degrees);
}

void SetOn(int trigger, bool on) {
    const uint32_t flags = Get<uint32_t>(g.trigEntity[trigger] + kEntityFlags);
    Put<uint32_t>(g.trigEntity[trigger] + kEntityFlags, on ? flags | 0x10000u : flags & ~0x10000u);
}
bool IsOn(int trigger) {
    return (Get<uint32_t>(g.trigEntity[trigger] + kEntityFlags) & 0x10000u) != 0;
}
void Feet(float x, float y, float z) {
    Put<float>(g.soldierRows + 48, x), Put<float>(g.soldierRows + 52, y), Put<float>(g.soldierRows + 56, z);
}
void FeetIn(int trigger, int box = 0) {
    const Box& b = kRows[trigger].box[box];
    Feet(b.center[0], b.center[1] - b.half[1] + 0.3f, b.center[2]);
}
// The cellar, by the shelf (where a load puts the player).
void FeetInCellar() {
    Feet(-583.2f, 68.7f, -2108.5f);
}

uint32_t g_fakeCode[3] = {};
uint8_t g_codeBytes[3][40];
constexpr uint32_t kListCount = 0x100;  // each made-up world's class lists: classes 0x0200 to 0x02FF

// A static model of this type on a bus of its reference's own (its parent, its reference, its object): the model, its bus, its rows (shut).
uint32_t MakeModel(uint32_t modelVt, uint32_t parent, uint32_t ref, uint32_t object, uint32_t data, uint32_t* busOut = nullptr, uint32_t* rowsOut = nullptr) {
    const uint32_t bus = Alloc(0x24), model = Alloc(0x80), rows = Alloc(0x40);
    Put<uint32_t>(bus, g.a.refBusVt);
    Put<uint32_t>(bus + kRefBusParent, parent);
    Put<uint32_t>(bus + kRefBusRef, ref);
    Put<uint32_t>(bus + kRefBusObject, object);
    Put<uint32_t>(model, modelVt);
    Put<uint32_t>(model + kModelBus, bus);
    Put<uint32_t>(model + kModelData, data);
    Put<uint32_t>(model + kSoldierTransform, rows);
    PutRows(rows, 0.0f, kDoorAt);
    if (busOut)
        *busOut = bus;
    if (rowsOut)
        *rowsOut = rows;
    return model;
}
// A world's class list: one segment of these entities, the first `active` of them enabled (005557C0 keeps the rest after them).
uint32_t MakeClassList(uint32_t lists, uint16_t cls, const std::vector<uint32_t>& entities, int active, uint32_t* arrayOut = nullptr) {
    const uint32_t array = Alloc(4 * entities.size() + 4), segment = Alloc(0x20);
    for (size_t i = 0; i < entities.size(); ++i)
        Put<uint32_t>(array + 4 * static_cast<uint32_t>(i), entities[i]);
    Put<uint32_t>(segment, array), Put<uint32_t>(segment + 4, array + 4 * static_cast<uint32_t>(entities.size()));
    Put<uint32_t>(segment + kSegmentNext, 0), Put<int32_t>(segment + kSegmentActive, active);
    Put<uint32_t>(lists + 8 * (cls - 0x0200u), segment);
    if (arrayOut)
        *arrayOut = array;
    return segment;
}

void BuildGame() {
    g_used = 0;
    g = Game{};
    // The types (each a vtable whose getType names it), and the rest of the vtables.
    uint32_t subInfo = 0;
    g.a.subLevelVt = MakeType("ServerSubLevelEntity", &subInfo);
    g.a.subLevelType = subInfo;
    Put<uint16_t>(subInfo + kClassId, 0x025D);
    Put<uint16_t>(subInfo + kClassIdLast, 0x025D);
    g.a.subWorldRefVt = MakeType("SubWorldReferenceObjectData");
    g.a.subWorldDataVt = MakeType("SubWorldData");
    g.a.descriptorVt = MakeType("InterfaceDescriptorData");
    g.a.sequenceDataVt = MakeType("SequenceEntityData");
    g.a.sequenceVt = MakeType("SequenceEntity");
    g.a.hubDataVt = MakeType("TransformHubEntityData");
    g.a.hubVt = MakeType("TransformHubEntity");
    g.a.refDataVt = MakeType("ReferenceObjectData");
    g.a.triggerDataVt = MakeType("GeometryTriggerEntityData");
    g.a.triggerVt = MakeType("ServerAreaTriggerEntity");
    g.a.obbDataVt = MakeType("OBBData");
    g.a.eventVt = MakeType("EntityEvent");
    g.a.bridgeVt = MakeType("EntityBusBridge");
    uint32_t serverModelInfo = 0, clientModelInfo = 0;
    g.a.serverModelVt = MakeType("ServerStaticModelEntity", &serverModelInfo);
    g.a.serverModelType = serverModelInfo;
    Put<uint16_t>(serverModelInfo + kClassId, 0x02B0);  // (classes under it, as the game's: the ladders', the interactable's)
    Put<uint16_t>(serverModelInfo + kClassIdLast, 0x02B2);
    g.a.clientModelVt = MakeType("ClientStaticModelEntity", &clientModelInfo);
    g.a.clientModelType = clientModelInfo;
    Put<uint16_t>(clientModelInfo + kClassId, 0x028F);
    Put<uint16_t>(clientModelInfo + kClassIdLast, 0x0290);
    g.a.modelDataVt = MakeType("StaticModelEntityData");
    g.a.busVt = Alloc(0x100);
    g.a.refBusVt = Alloc(0x100);
    g.a.serverWorldVt = Alloc(0x100);
    g.a.clientWorldVt = Alloc(0x100);
    const NameRow names[] = {{g.a.subLevelVt, "ServerSubLevelEntity"},  {g.a.subWorldRefVt, "SubWorldReferenceObjectData"},
                             {g.a.subWorldDataVt, "SubWorldData"},      {g.a.descriptorVt, "InterfaceDescriptorData"},
                             {g.a.sequenceDataVt, "SequenceEntityData"}, {g.a.sequenceVt, "SequenceEntity"},
                             {g.a.hubDataVt, "TransformHubEntityData"}, {g.a.hubVt, "TransformHubEntity"},
                             {g.a.refDataVt, "ReferenceObjectData"},    {g.a.triggerDataVt, "GeometryTriggerEntityData"},
                             {g.a.triggerVt, "ServerAreaTriggerEntity"}, {g.a.obbDataVt, "OBBData"},
                             {g.a.eventVt, "EntityEvent"},              {g.a.bridgeVt, "EntityBusBridge"},
                             {g.a.serverModelVt, "ServerStaticModelEntity"}, {g.a.clientModelVt, "ClientStaticModelEntity"},
                             {g.a.modelDataVt, "StaticModelEntityData"}};
    g.names.assign(std::begin(names), std::end(names));
    // Code the proofs go by (bytes of the test's own), and slots.
    for (int i = 0; i < 3; ++i) {
        g_fakeCode[i] = Alloc(sizeof(g_codeBytes[i]));
        for (size_t k = 0; k < sizeof(g_codeBytes[i]); ++k)
            g_codeBytes[i][k] = static_cast<uint8_t>(0x55 + 7 * i + 13 * k);
        std::memcpy(g_arena + (g_fakeCode[i] - g_base), g_codeBytes[i], sizeof(g_codeBytes[i]));
        g.code.push_back({g_fakeCode[i], static_cast<uint32_t>(sizeof(g_codeBytes[i])), Fnv(g_codeBytes[i], sizeof(g_codeBytes[i])), "a piece of code"});
    }
    Put<uint32_t>(g.a.busVt + 0x18, g_fakeCode[0]);
    Put<uint32_t>(g.a.triggerVt + 0x10, g_fakeCode[1]);
    g.slots.push_back({g.a.busVt + 0x18, g_fakeCode[0], "the bus's slot 6"});
    g.slots.push_back({g.a.triggerVt + 0x10, g_fakeCode[1], "the trigger's slot 4"});
    g.table = {g.code.data(), static_cast<int>(g.code.size()), g.slots.data(), static_cast<int>(g.slots.size()), g.names.data(),
               static_cast<int>(g.names.size())};
    // The world and its class's lists: two segments.
    g.world = Alloc(0x900);
    g.worldPtr = Alloc(4);
    Put<uint32_t>(g.worldPtr, g.world);
    g.a.serverWorld = g.worldPtr;
    Put<uint32_t>(g.world, g.a.serverWorldVt);
    Put<uint16_t>(g.world + kWorldFirstClass, 0x0200);
    g.lists = Alloc(8 * kListCount);
    Put<uint32_t>(g.world + kWorldLists, g.lists);
    Put<uint32_t>(g.world + kWorldListsEnd, g.lists + 8 * kListCount);
    // The sub-levels.
    const uint32_t root = Alloc(0x40);
    Put<uint32_t>(root, g.a.busVt);
    MakeSub(g.meat, "Levels/SP_Earthquake/MeatMarket", root);
    MakeSub(g.bridge, "Levels/SP_Earthquake/BridgeFight", g.meat.bus);
    MakeSub(g.cellar, "levels/sp_earthquake/cellar", g.meat.bus);  // (any case)
    Put<uint32_t>(g.cellar.bp + kBpName, Text("Levels/SP_Earthquake/Cellar"));
    MakeSub(g.bazaar, "Levels/SP_Earthquake/Bazaar", root);
    // MeatMarket: its 193 event connections, #181 the OpenDoor; its property connections; its DoorOpen, hub and door.
    g.doorOpenData = Data(g.a.sequenceDataVt, kDoorOpenIndex);
    Put<int32_t>(g.doorOpenData + kSeqLength, kDoorOpenLength);
    const uint32_t closer = Data(g.a.sequenceDataVt, 319);
    Put<int32_t>(closer + kSeqLength, 500);
    g.hubData = Data(g.a.hubDataVt, kHubIndex, 0x220);
    g.doorData = Data(g.a.refDataVt, kDoorIndex, 0x60);
    PutRows(g.doorData + kRefTransform, 0.0f, kDoorAt);
    g.meat.eventCount = 193;
    g.meat.events = Array(kEventConnSize, g.meat.eventCount);
    for (int i = 0; i < g.meat.eventCount; ++i)
        PutEvent(g.meat.events, i, g.meat.data, closer, 0x1000 + i, kStart, 3);
    PutEvent(g.meat.events, 181, g.bridge.data, g.doorOpenData, kOpenDoor, kStart, kNetworkedClientAndServer);
    PutEvent(g.meat.events, 20, g.bridge.data, g.doorOpenData, kOpenDoor, kStart, 3);  // (the same, not networked: not it)
    PutEvent(g.meat.events, 158, g.bridge.data, closer, kStreetCrossed, 0x0B87D373, 3);
    Put<uint32_t>(g.meat.bp + kBpEvents, g.meat.events);
    g.openDoorConn = g.meat.events + kEventConnSize * 181;
    g.meat.propCount = 217;
    g.meat.props = Array(kFieldConnSize, g.meat.propCount);
    for (int i = 0; i < g.meat.propCount; ++i)
        PutField(g.meat.props, i, closer, g.doorData, 0x2000 + i, 0x3000 + i);
    PutField(g.meat.props, 40, closer, g.hubData, 0x3C85DB0, 0x0B87D373);
    PutField(g.meat.props, 41, g.doorOpenData, g.hubData, kDoorOpenField, kIn2);
    PutField(g.meat.props, 42, g.hubData, g.doorData, kOut, kBlueprintTransform);
    Put<uint32_t>(g.meat.bp + kBpProps, g.meat.props);
    g.serverConnCount = 60;
    g.serverConns = Alloc(4 * g.serverConnCount);
    for (int i = 0; i < g.serverConnCount; ++i)
        Put<uint32_t>(g.serverConns + 4 * static_cast<uint32_t>(i), g.meat.events + kEventConnSize * static_cast<uint32_t>(150 + i % 43));
    Put<uint32_t>(g.meat.info + kInfoServerConns, g.serverConns);
    Put<uint32_t>(g.meat.info + kInfoServerConns + 4, g.serverConns + 4 * static_cast<uint32_t>(g.serverConnCount));
    g.doorOpenEntity = Alloc(0x40);
    Put<uint32_t>(g.doorOpenEntity, g.a.sequenceVt);
    Put<uint32_t>(g.doorOpenEntity + kEntBus, g.meat.bus);
    Put<uint32_t>(g.doorOpenEntity + kEntData, g.doorOpenData);
    // MeatMarket's server target table: its event and link connections' targets (as 00553810 builds it), so not the hub (a property connection's
    // target alone) nor the door's reference.
    const uint32_t closerEntity = Alloc(0x40);
    MakeTargets(g.meat, {{g.doorOpenData, g.doorOpenEntity}, {closer, closerEntity}, {g.bridge.data, g.bridge.entity}, {g.cellar.data, g.cellar.entity}});
    // The door's models: their data (a StaticModelEntityData, its own Transform none), the server's on a bus of its reference's own under MeatMarket's
    // bus, the client's under a client bus of MeatMarket's blueprint, in a client world; each world's static models' segment, the door's after the
    // enabled ones and among others: another reference's, the door's reference under BridgeFight's bus, one whose data isn't its bus's object,
    // another type's entity; in the client's, one under the server's MeatMarket bus.
    const float origin[3] = {0.0f, 0.0f, 0.0f};
    g.modelData = Data(g.a.modelDataVt, 0, 0xA0);
    PutRows(g.modelData + kModelTransform, 0.0f, origin);
    const uint32_t otherData = Data(g.a.modelDataVt, 0, 0xA0);
    PutRows(otherData + kModelTransform, 0.0f, origin);
    const uint32_t otherRef = Data(g.a.refDataVt, 99, 0x60);
    g.serverModel = MakeModel(g.a.serverModelVt, g.meat.bus, g.doorData, g.modelData, g.modelData, &g.serverRefBus, &g.serverRows);
    const std::vector<uint32_t> serverModels = {MakeModel(g.a.serverModelVt, g.meat.bus, otherRef, otherData, otherData),
                                                MakeModel(g.a.serverModelVt, g.bridge.bus, g.doorData, g.modelData, g.modelData),
                                                MakeModel(g.a.serverModelVt, g.meat.bus, g.doorData, otherData, g.modelData),
                                                g.doorOpenEntity,
                                                g.serverModel};
    g.serverModels = static_cast<int>(serverModels.size());
    g.serverModelSeg = MakeClassList(g.lists, 0x02B0, serverModels, 2, &g.serverModelList);
    g.clientWorld = Alloc(0x900);
    g.clientWorldPtr = Alloc(4);
    Put<uint32_t>(g.clientWorldPtr, g.clientWorld);
    g.a.clientWorld = g.clientWorldPtr;
    Put<uint32_t>(g.clientWorld, g.a.clientWorldVt);
    Put<uint16_t>(g.clientWorld + kWorldFirstClass, 0x0200);
    g.clientLists = Alloc(8 * kListCount);
    Put<uint32_t>(g.clientWorld + kWorldLists, g.clientLists);
    Put<uint32_t>(g.clientWorld + kWorldListsEnd, g.clientLists + 8 * kListCount);
    g.clientMeatInfo = Alloc(0xC0);
    Put<uint32_t>(g.clientMeatInfo + kInfoBlueprint, g.meat.bp);
    g.clientMeatBus = Alloc(0x40);
    Put<uint32_t>(g.clientMeatBus, g.a.busVt);
    Put<uint32_t>(g.clientMeatBus + kBusFlags, 0);  // (the client's realm)
    Put<uint32_t>(g.clientMeatBus + kBusInfo, g.clientMeatInfo);
    g.clientModel = MakeModel(g.a.clientModelVt, g.clientMeatBus, g.doorData, g.modelData, g.modelData, &g.clientRefBus, &g.clientRows);
    const std::vector<uint32_t> clientModels = {MakeModel(g.a.clientModelVt, g.meat.bus, g.doorData, g.modelData, g.modelData), g.clientModel};
    g.clientModels = static_cast<int>(clientModels.size());
    g.clientModelSeg = MakeClassList(g.clientLists, 0x028F, clientModels, 2, &g.clientModelList);
    DoorAt(0.0f);
    // BridgeFight: its six triggers, their OnEnter connections (their counts, their signatures), their boxes, their entities.
    const uint32_t bf = g.bridge.descriptor;
    for (int i = 0; i < kTriggers; ++i) {
        const TriggerRow& r = kRows[i];
        g.trigData[i] = Data(g.a.triggerDataVt, r.index, 0xD0);
        Put<float>(g.trigData[i] + kTrigDelay, 0.0f);
        Put<uint8_t>(g.trigData[i] + kTrigRunOnce, 1);
        Put<uint8_t>(g.trigData[i] + kTrigResetOnEnable, i == kStairs || i == kExit ? 1 : 0);
    }
    g.sigTargets[kStairs] = g.trigData[kSquad];
    g.sigTargets[kExit] = g.trigData[kCrossing];
    g.sigTargets[kCorridor] = bf;
    g.sigTargets[kSquad] = Data(Alloc(0x10), 10);
    g.sigTargets[kCrossing] = bf;
    g.sigTargets[kHold] = Data(Alloc(0x10), 47);
    std::vector<EventConn> conns;
    for (int i = 0; i < kTriggers; ++i) {
        const TriggerRow& r = kRows[i];
        conns.push_back({g.trigData[i], g.sigTargets[i], kOnEnter, r.sigEvent, 3});
        for (int k = 1; k < r.onEnter; ++k)
            conns.push_back({g.trigData[i], Data(Alloc(0x10), static_cast<uint16_t>(400 + 10 * i + k)), kOnEnter, kStart, 3});
        if (r.byStart)
            conns.push_back({bf, g.trigData[i], kStart, kEnable, 3});
    }
    for (int k = 0; k < 40; ++k)
        conns.push_back({Data(Alloc(0x10), static_cast<uint16_t>(600 + k)), bf, kOnEnter, 0x4000u + static_cast<uint32_t>(k), 3});  // (other objects' OnEnter)
    g.bridge.eventCount = static_cast<int>(conns.size());
    g.bridge.events = Array(kEventConnSize, g.bridge.eventCount);
    for (int i = 0; i < g.bridge.eventCount; ++i)
        PutEvent(g.bridge.events, i, conns[i].source, conns[i].target, conns[i].sourceEvent, conns[i].targetEvent, conns[i].type);
    Put<uint32_t>(g.bridge.bp + kBpEvents, g.bridge.events);
    std::vector<FieldConn> links;
    for (int i = 0; i < kTriggers; ++i)
        for (int k = 0; k < kRows[i].boxes; ++k) {
            const Box& b = kRows[i].box[k];
            g.obb[i][k] = Data(g.a.obbDataVt, kRows[i].boxIndex[k], 0x60);
            PutRows(g.obb[i][k] + kObbTransform, 0.0f, b.center);
            for (int c = 0; c < 3; ++c)
                Put<float>(g.obb[i][k] + kObbHalf + 4 * static_cast<uint32_t>(c), b.half[c]);
            links.push_back({g.trigData[i], g.obb[i][k], kGeometry, 0});
        }
    for (int k = 0; k < 20; ++k)
        links.push_back({Data(Alloc(0x10), static_cast<uint16_t>(700 + k)), Data(g.a.obbDataVt, static_cast<uint16_t>(800 + k)), kGeometry, 0});
    g.bridge.linkCount = static_cast<int>(links.size());
    g.bridge.links = Array(kFieldConnSize, g.bridge.linkCount);
    for (int i = 0; i < g.bridge.linkCount; ++i)
        PutField(g.bridge.links, i, links[i].source, links[i].target, links[i].sourceField, links[i].targetField);
    Put<uint32_t>(g.bridge.bp + kBpLinks, g.bridge.links);
    std::vector<std::pair<uint32_t, uint32_t>> bfTargets;
    for (int i = 0; i < kTriggers; ++i) {
        g.trigEntity[i] = Alloc(0x50);
        Put<uint32_t>(g.trigEntity[i], g.a.triggerVt);
        Put<uint32_t>(g.trigEntity[i] + kEntityFlags, 1);
        Put<uint32_t>(g.trigEntity[i] + kTrigBus, g.bridge.bus);
        Put<uint32_t>(g.trigEntity[i] + kTrigData, g.trigData[i]);
        const uint32_t inside = Alloc(0x40);
        Put<uint32_t>(g.trigEntity[i] + kTrigInside, inside);
        Put<uint32_t>(g.trigEntity[i] + kTrigInsideEnd, inside);
        Put<uint32_t>(g.trigEntity[i] + kTrigNear, 5);
        bfTargets.push_back({g.trigData[i], g.trigEntity[i]});
    }
    for (int k = 0; k < 30; ++k)
        bfTargets.push_back({Data(Alloc(0x10), static_cast<uint16_t>(900 + k)), Alloc(0x20)});
    MakeTargets(g.bridge, bfTargets);
    // BridgeFight's and the cellar's links up: a bridge each.
    for (Sub* s : {&g.bridge, &g.cellar}) {
        s->link = Alloc(0x10);
        Put<uint32_t>(s->link, g.a.bridgeVt);
        Put<uint32_t>(s->link + 4, s->bus);
        Put<uint32_t>(s->link + 8, s->descriptor);
        Put<uint32_t>(s->bus + kBusLink, s->link);
    }
    // Small tables for the cellar and the bazaar (never read beyond their buses).
    MakeTargets(g.cellar, {{Alloc(0x10), Alloc(0x10)}});
    // The class's segments: [MeatMarket, the bazaar, an entity of another type], [BridgeFight, the cellar, a sub-level whose data isn't a reference].
    const uint32_t stranger = Alloc(0x40), oddSub = Alloc(0x80);
    Put<uint32_t>(stranger, g.a.triggerVt);
    Put<uint32_t>(oddSub, g.a.subLevelVt);
    Put<uint32_t>(oddSub + kSubData, Data(g.a.subWorldDataVt, 0));
    const uint32_t one = Alloc(16), two = Alloc(16);
    Put<uint32_t>(one, g.meat.entity), Put<uint32_t>(one + 4, g.bazaar.entity), Put<uint32_t>(one + 8, stranger);
    Put<uint32_t>(two, g.bridge.entity), Put<uint32_t>(two + 4, g.cellar.entity), Put<uint32_t>(two + 8, oddSub);
    g.seg1 = Alloc(0x20);
    g.seg2 = Alloc(0x20);
    Put<uint32_t>(g.seg1, one), Put<uint32_t>(g.seg1 + 4, one + 12), Put<uint32_t>(g.seg1 + kSegmentNext, g.seg2), Put<int32_t>(g.seg1 + kSegmentActive, 3);
    Put<uint32_t>(g.seg2, two), Put<uint32_t>(g.seg2 + 4, two + 16), Put<uint32_t>(g.seg2 + kSegmentNext, 0), Put<int32_t>(g.seg2 + kSegmentActive, 3);
    Put<uint32_t>(g.lists + 8 * (0x025D - 0x0200), g.seg1);
    // The player's soldier, in the cellar.
    g.soldier = Alloc(0x40);
    g.soldierRows = Alloc(0x40);
    Put<uint32_t>(g.soldier + kSoldierTransform, g.soldierRows);
    PutRows(g.soldierRows, 0.0f, kDoorAt);
    FeetInCellar();
    // The network send's pointer as the game sets it.
    g.netSendPtr = Alloc(4);
    g.a.netSendPointer = g.netSendPtr;
    g.a.netSend = 0x00A921F0;
    Put<uint32_t>(g.netSendPtr, g.a.netSend);
}

// ------------------------------------------------------------- the proofs -------------------------------------------------------------

struct FileImage {
    std::vector<uint8_t> bytes;
    bool operator()(uint32_t at, void* out, size_t n) const {
        if (at < 0x400000 || at - 0x400000 > bytes.size() || n > bytes.size() - (at - 0x400000))
            return false;
        std::memcpy(out, bytes.data() + (at - 0x400000), n);
        return true;
    }
};
bool LoadFile(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return false;
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    out.resize(size > 0 ? static_cast<size_t>(size) : 0);
    const size_t got = out.empty() ? 0 : std::fread(out.data(), 1, out.size(), f);
    std::fclose(f);
    return got == out.size() && !out.empty();
}

void L1() {
    BuildGame();
    const ArenaReader read;
    Proofs p = Prove(read, g.a, g.table);
    Check("L1", p.ok, "the made-up image's code, slots and types borne out (%s)", p.ok ? "all" : p.why);
    // A byte of code.
    Put<uint8_t>(g_fakeCode[1] + 7, static_cast<uint8_t>(Get<uint8_t>(g_fakeCode[1] + 7) ^ 1));
    p = Prove(read, g.a, g.table);
    Check("L1", !p.ok && std::strstr(p.why, "a piece of code"), "a byte of code changed: not borne out, named (%s)", p.why);
    Put<uint8_t>(g_fakeCode[1] + 7, static_cast<uint8_t>(Get<uint8_t>(g_fakeCode[1] + 7) ^ 1));
    // A slot.
    Put<uint32_t>(g.a.triggerVt + 0x10, g_fakeCode[2]);
    p = Prove(read, g.a, g.table);
    Check("L1", !p.ok && std::strstr(p.why, "the trigger's slot 4"), "a slot not as read: named (%s)", p.why);
    Put<uint32_t>(g.a.triggerVt + 0x10, g_fakeCode[1]);
    // A type's name.
    const uint32_t stub = Get<uint32_t>(g.a.hubVt), ci = Get<uint32_t>(stub + 1), text = Get<uint32_t>(Get<uint32_t>(ci));
    Put<char>(text + 3, 'x');
    p = Prove(read, g.a, g.table);
    Check("L1", !p.ok && std::strstr(p.why, "TransformHubEntity"), "a type behind its vtable named otherwise: named (%s)", p.why);
    Put<char>(text + 3, 'n');
    // The class's ids, and its ClassInfo.
    Put<uint16_t>(g.a.subLevelType + kClassIdLast, 0x025E);
    p = Prove(read, g.a, g.table);
    Check("L1", !p.ok && std::strstr(p.why, "ServerSubLevelEntity's class"), "the class's last id past its own (a class under it): named (%s)", p.why);
    Put<uint16_t>(g.a.subLevelType + kClassIdLast, 0x025D);
    Addr other = g.a;
    other.subLevelType = Alloc(0x20);
    Put<uint16_t>(other.subLevelType + kClassId, 0x025D);
    Put<uint16_t>(other.subLevelType + kClassIdLast, 0x025D);
    p = Prove(read, other, g.table);
    Check("L1", !p.ok && std::strstr(p.why, "ServerSubLevelEntity's class"), "the class's ClassInfo not the one its vtable's getType gives: named (%s)",
          p.why);
    // The static models' classes: the client's ClassInfo not its vtable's getType's; the server's without an id.
    Addr models = g.a;
    models.clientModelType = Alloc(0x20);
    Put<uint16_t>(models.clientModelType + kClassId, 0x028F);
    Put<uint16_t>(models.clientModelType + kClassIdLast, 0x0290);
    p = Prove(read, models, g.table);
    Check("L1", !p.ok && std::strstr(p.why, "ClientStaticModelEntity's class"),
          "the client's static model's ClassInfo not the one its vtable's getType gives: named (%s)", p.why);
    Put<uint16_t>(g.a.serverModelType + kClassId, 0);
    p = Prove(read, g.a, g.table);
    Check("L1", !p.ok && std::strstr(p.why, "ServerStaticModelEntity's class"), "the server's static model's class without an id: named (%s)", p.why);
    Put<uint16_t>(g.a.serverModelType + kClassId, 0x02B0);
    p = Prove(read, g.a, g.table);
    Check("L1", p.ok, "all put back: borne out again");
}

// The 2026-12-10 update's table (gamebuild1210_levelfix.h) against that build's image, every row as many as the original's.
void L2Update(const std::string& folder) {
    FileImage image;
    if (!LoadFile(folder + "\\bf3_mem_20261210_update.exe", image.bytes) || image.bytes.size() < 0x2000000) {
        Skip("L2", "no bf3_mem_20261210_update.exe in the folder: the update's real code not checked");
        return;
    }
    const Addr a = u1210::GameAddr();
    const Table t = u1210::GameTable();
    const Proofs p = Prove(image, a, t);
    Check("L2", p.ok && t.codes == GameTable().codes && t.slotRows == GameTable().slotRows && t.nameRows == GameTable().nameRows,
          "the 2026-12-10 update's real code: every row of its table borne out (%d pieces of code, %d slots, %d types, the class): %s", t.codes, t.slotRows,
          t.nameRows, p.ok ? "all" : p.why);
    uint32_t send = 0, eventVtInFire = 0, clientSet = 0;
    image(a.netSendPointer, &send, 4), image(a.fire + 0x21, &eventVtInFire, 4);
    Check("L2", send == a.netSend && eventVtInFire == a.eventVt, "the update's networked send's pointer (%08X) and its event fire's EntityEvent (%08X)", send,
          eventVtInFire);
    // The client's world's constructor names its pointer and its vtable (00F93C10's 84 bytes, moved).
    uint8_t made[84] = {};
    image(t.code[t.codes - 1].at, made, sizeof(made));
    bool vt = false;
    for (int i = 0; i + 4 <= 84; ++i) {
        uint32_t v = 0;
        std::memcpy(&v, made + i, 4);
        clientSet |= v == a.clientWorld ? 1u : 0u;
        vt |= v == a.clientWorldVt;
    }
    Check("L2", clientSet && vt, "the update's client world's constructor sets the pointer and the vtable of the table");
    const Proofs wrong = Prove(image, Addr{}, GameTable());
    Check("L2", !wrong.ok, "the original build's table isn't borne out on it (%s)", wrong.why);
}

void L2(const std::string& folder) {
    FileImage image;
    if (!LoadFile(folder + "\\bf3_mem.exe", image.bytes) || image.bytes.size() < 0x2000000) {
        Skip("L2", "no bf3_mem.exe in the folder (bf3.exe 1.6.0.0 decrypted): the real code not checked");
        return;
    }
    const Proofs p = Prove(image, Addr{}, GameTable());
    Check("L2", p.ok, "the real code (bf3_mem.exe): every row of the DLL's table borne out (%d pieces of code, %d slots, %d types, the class): %s",
          GameTable().codes, GameTable().slotRows, GameTable().nameRows, p.ok ? "all" : p.why);
    uint32_t send = 0, ev0 = 0;
    const Addr a;
    image(a.netSendPointer, &send, 4);
    image(a.eventVt, &ev0, 4);
    Check("L2", send == a.netSend, "the networked send's pointer as the dump of the running game has it: %08X (%08X wanted)", send, a.netSend);
    uint8_t fire[53];
    const bool fireRead = image(a.fire, fire, sizeof(fire));
    uint32_t eventVtInFire = 0;
    if (fireRead)
        std::memcpy(&eventVtInFire, fire + 0x21, 4);  // (00548F01: mov [esp+8], 02078D38)
    Check("L2", fireRead && eventVtInFire == a.eventVt, "the event fire builds its EntityEvent with the vtable the trigger's is made with (%08X)",
          eventVtInFire);
    const bool ids = Hash("OpenDoor") == kOpenDoor && Hash("Start") == kStart && Hash("Enable") == kEnable && Hash("OnEnter") == kOnEnter &&
                     Hash("In") == kIn && Hash("Impulse") == kImpulse && Hash("Geometry") == kGeometry && Hash("DoorOpen") == kDoorOpenField &&
                     Hash("In2") == kIn2 && Hash("Out") == kOut && Hash("BlueprintTransform") == kBlueprintTransform &&
                     static_cast<int32_t>(kStreetCrossed) == -247285555;
    Check("L2", ids, "the level's ids are its names' hashes (djb2-xor), the street crossing's as the level writes it (-247285555)");
    // The worlds' class lists begin at Entity's class and run to its last (the world's constructor: 00551A7F loads Entity's id): the static models'
    // classes (the dump has the ids the running game gave them) among them.
    uint16_t entityFirst = 0, entityLast = 0, serverModels = 0, clientModels = 0;
    uint8_t firstLoad[7] = {};
    const uint8_t wantLoad[7] = {0x0F, 0xB7, 0x05, 0x64, 0x6F, 0x3C, 0x02};  // movzx eax, word ptr [023C6F64] (Entity's ClassInfo 023C6F50 + 0x14)
    const bool classes = image(0x023C6F50 + kClassId, &entityFirst, 2) && image(0x023C6F50 + kClassIdLast, &entityLast, 2) &&
                         image(a.serverModelType + kClassId, &serverModels, 2) && image(a.clientModelType + kClassId, &clientModels, 2) &&
                         image(0x00551A7F, firstLoad, sizeof(firstLoad));
    Check("L2", classes && !std::memcmp(firstLoad, wantLoad, sizeof(wantLoad)) && serverModels >= entityFirst && serverModels <= entityLast &&
                    clientModels >= entityFirst && clientModels <= entityLast,
          "the worlds' class lists run over Entity's classes (00551A7F): the static models' (%04X, %04X) among them (%04X to %04X)", serverModels,
          clientModels, entityFirst, entityLast);
}

// ------------------------------------------------------------- the walk and the stretch -------------------------------------------------------------

void L3() {
    BuildGame();
    const ArenaReader read;
    Walk w = WalkSubLevels(read, g.a);
    const SubLevel* meat = Named(w, kMeatMarket);
    const SubLevel* bridge = Named(w, kBridgeFight);
    const SubLevel* cellar = Named(w, kCellar);
    Check("L3", w.read && w.count == 4 && w.seen == 7 && meat && bridge && cellar && meat->entity == g.meat.entity && meat->bus == g.meat.bus &&
                    bridge->ownBus == g.meat.bus && cellar->entity == g.cellar.entity && Named(w, "Levels/SP_Earthquake/Bazaar"),
          "the walk: two segments, 7 entries seen (the second's empty fourth, past its active count, read too), the 4 sub-levels kept (another type's entity and another type's data left out), names any case "
          "(%d kept, %d seen)",
          w.count, w.seen);
    Put<uint32_t>(g.world, g.a.serverWorldVt + 4);
    w = WalkSubLevels(read, g.a);
    Check("L3", !w.read && !w.count, "the world's vtable not the world's: nothing walked");
    Put<uint32_t>(g.world, g.a.serverWorldVt);
    Put<uint32_t>(g.world + kWorldListsEnd, g.lists + 8 * (0x025D - 0x0200));
    w = WalkSubLevels(read, g.a);
    Check("L3", !w.read && !w.count, "the class's place past the lists' end: nothing walked");
    Put<uint32_t>(g.world + kWorldListsEnd, g.lists + 8 * kListCount);
    Put<int32_t>(g.seg2 + kSegmentActive, 1);
    w = WalkSubLevels(read, g.a);
    Check("L3", w.count == 4 && Named(w, kBridgeFight) && Named(w, kCellar), "a segment's active count 1: every entry read all the same (%d)", w.count);
    Put<int32_t>(g.seg1 + kSegmentActive, 0), Put<int32_t>(g.seg2 + kSegmentActive, 0);
    w = WalkSubLevels(read, g.a);
    Check("L3", w.count == 4 && Named(w, kMeatMarket) && Named(w, kBridgeFight) && Named(w, kCellar),
          "both segments' active counts 0, as the game has its sub-levels (Swordbreaker's cellar, 2026-11-26): every entry read (%d)", w.count);
    // The game's layout (read live 2026-11-26): the sub-world's own bus at +0x14, another object (vtable 02079458, its +8 the parent's bus) at +0x1C.
    const uint32_t notBus = Alloc(0x40);
    Put<uint32_t>(notBus, 0x02079458u), Put<uint32_t>(notBus + 8, g.meat.bus);
    Put<uint32_t>(g.meat.entity + kSubBus, notBus), Put<uint32_t>(g.meat.entity + kSubBusAlt, g.meat.bus);
    w = WalkSubLevels(read, g.a);
    const SubLevel* meatLaid = Named(w, kMeatMarket);
    Check("L3", meatLaid && meatLaid->bus == g.meat.bus, "the game's layout, the own bus at +0x14 and another object at +0x1C: the +0x14 one taken (%08X)",
          meatLaid ? meatLaid->bus : 0u);
    Put<uint32_t>(g.meat.entity + kSubBusAlt, 0x02079458u);
    w = WalkSubLevels(read, g.a);
    meatLaid = Named(w, kMeatMarket);
    Check("L3", meatLaid && meatLaid->bus == notBus, "neither a connected bus: +0x1C's kept, for AttachBus to refuse as before (%08X)", meatLaid ? meatLaid->bus : 0u);
    Put<uint32_t>(g.meat.entity + kSubBus, g.meat.bus), Put<uint32_t>(g.meat.entity + kSubBusAlt, 0);
}

struct Break {
    const char* what;
    void (*apply)();
    void (*undo)();
    bool stretchOk;        // the stretch still resolves (the door can be opened)
    Why why;               // ... else the reason
    int trigger;           // a trigger left alone (-1 none)
    Why trigWhy;
    bool doorFound;        // the door's hub and reference still found
};

uint32_t g_saved[8];
void L4() {
    BuildGame();
    const ArenaReader read;
    const Walk w = WalkSubLevels(read, g.a);
    Stretch s = Resolve(read, g.a, w);
    bool trigs = s.found == kTriggers;
    for (int i = 0; i < kTriggers; ++i)
        trigs = trigs && s.trig[i].found && s.trig[i].data == g.trigData[i] && s.trig[i].entity == g.trigEntity[i] && s.trig[i].boxes == kRows[i].boxes;
    Check("L4", s.ok && s.openDoorIndex == 181 && s.openDoorConn == g.openDoorConn && s.doorOpenData == g.doorOpenData &&
                    s.doorOpenEntity == g.doorOpenEntity && s.haveCellar && s.meat.bus == g.meat.bus && s.bridge.bus == g.bridge.bus,
          "the stretch: MeatMarket's OpenDoor connection #181 (not #20, the same but not networked), its DoorOpen sequence and its server entity, the "
          "cellar in");
    Check("L4", s.door.found && s.door.hubData == g.hubData && s.door.doorData == g.doorData && !s.door.server.entity && !s.door.client.entity,
          "the door's hub and reference as the level has them (the hub in no target table: the game's own tables hold the event and link connections' "
          "targets alone), its models not looked for by the stretch's read");
    FindDoor(read, g.a, s);
    Check("L4", s.door.serverSeek == Seek::kFound && s.door.server.entity == g.serverModel && s.door.server.bus == g.serverRefBus &&
                    !s.door.server.connected && s.door.clientSeek == Seek::kFound && s.door.client.entity == g.clientModel &&
                    s.door.client.bus == g.clientRefBus && s.door.serverLooked == g.serverModels && s.door.clientLooked == g.clientModels,
          "the door's models: the server's (its bus its reference's own under MeatMarket's, past the enabled ones in its segment, among another "
          "reference's, one under BridgeFight's, one whose data isn't its bus's object, another type's entity) and the client's (under a client bus of "
          "MeatMarket's blueprint, beside one under the server's): %s and %s, %d and %d looked at",
          SeekWords(s.door.serverSeek), SeekWords(s.door.clientSeek), s.door.serverLooked, s.door.clientLooked);
    Check("L4", trigs && s.trig[kHold].boxes == 4 && !s.trig[kCorridor].resetOnEnable && s.trig[kStairs].resetOnEnable,
          "the six triggers with their boxes (the walkway's hold's four) and entities, ResetOnEnable as the level has it");
    Check("L4", s.bridgeLink.bridge && s.bridgeLink.bridgeOk && s.bridgeLink.parentOk && s.cellarLink.bridgeOk && s.cellarLink.parentOk,
          "the links up: BridgeFight's and the cellar's bridges their own, their parent MeatMarket's bus");

    const Break breaks[] = {
        {"a second networked OpenDoor connection",
         [] { g_saved[0] = Get<uint32_t>(g.meat.events + kEventConnSize * 20 + 16); Put<uint32_t>(g.meat.events + kEventConnSize * 20 + 16, 5); },
         [] { Put<uint32_t>(g.meat.events + kEventConnSize * 20 + 16, g_saved[0]); }, false, Why::kOpenDoor, -1, Why::kNone, false},
        {"the OpenDoor connection's source not BridgeFight's reference",
         [] { Put<uint32_t>(g.openDoorConn, g.cellar.data); }, [] { Put<uint32_t>(g.openDoorConn, g.bridge.data); }, false, Why::kOpenDoor, -1,
         Why::kNone, false},
        {"the OpenDoor connection not networked",
         [] { Put<uint32_t>(g.openDoorConn + 16, 3); }, [] { Put<uint32_t>(g.openDoorConn + 16, 5); }, false, Why::kOpenDoor, -1, Why::kNone, false},
        {"its sequence 2.5 s long",
         [] { Put<int32_t>(g.doorOpenData + kSeqLength, 2500); }, [] { Put<int32_t>(g.doorOpenData + kSeqLength, 2000); }, false, Why::kDoorOpen, -1,
         Why::kNone, false},
        {"its sequence another index",
         [] { Put<uint16_t>(g.doorOpenData + kIndex, 322); }, [] { Put<uint16_t>(g.doorOpenData + kIndex, kDoorOpenIndex); }, false, Why::kDoorOpen, -1,
         Why::kNone, false},
        {"not among the server's connections",
         [] { g_saved[0] = Get<uint32_t>(g.meat.info + kInfoServerConns + 4); Put<uint32_t>(g.meat.info + kInfoServerConns + 4, g.serverConns + 4 * 31); },
         [] { Put<uint32_t>(g.meat.info + kInfoServerConns + 4, g_saved[0]); }, false, Why::kServerConn, -1, Why::kNone, false},
        {"MeatMarket's target table unsorted",
         [] { g_saved[0] = Get<uint32_t>(g.meat.targets); g_saved[1] = Get<uint32_t>(g.meat.targets + 4); Put<uint32_t>(g.meat.targets, g_saved[1]);
              Put<uint32_t>(g.meat.targets + 4, g_saved[0]); },
         [] { Put<uint32_t>(g.meat.targets, g_saved[0]); Put<uint32_t>(g.meat.targets + 4, g_saved[1]); }, false, Why::kTargets, -1, Why::kNone, false},
        {"the sequence's entity another bus's",
         [] { Put<uint32_t>(g.doorOpenEntity + kEntBus, g.bridge.bus); }, [] { Put<uint32_t>(g.doorOpenEntity + kEntBus, g.meat.bus); }, false,
         Why::kDoorOpenEntity, -1, Why::kNone, false},
        {"MeatMarket's bus the client's",
         [] { Put<uint32_t>(g.meat.bus + kBusFlags, 0); }, [] { Put<uint32_t>(g.meat.bus + kBusFlags, 1u << 29); }, false, Why::kRealm, -1, Why::kNone,
         false},
        {"BridgeFight's blueprint another name",
         [] { g_saved[0] = Get<uint32_t>(g.bridge.bp + kBpName); Put<uint32_t>(g.bridge.bp + kBpName, Text("Levels/SP_Earthquake/BridgeFightX")); },
         [] { Put<uint32_t>(g.bridge.bp + kBpName, g_saved[0]); }, false, Why::kBlueprint, -1, Why::kNone, false},
        {"the hub's In2 link another field",
         [] { Put<uint32_t>(g.meat.props + kFieldConnSize * 41 + 12, 0x0B87D373); }, [] { Put<uint32_t>(g.meat.props + kFieldConnSize * 41 + 12, kIn2); },
         true, Why::kNone, -1, Why::kNone, false},
        {"the door 0.2 m off its place",
         [] { Put<float>(g.doorData + kRefTransform + 48, kDoorAt[0] + 0.2f); }, [] { Put<float>(g.doorData + kRefTransform + 48, kDoorAt[0]); }, true,
         Why::kNone, -1, Why::kNone, false},
        {"the door's reference another index",
         [] { Put<uint16_t>(g.doorData + kIndex, 212); }, [] { Put<uint16_t>(g.doorData + kIndex, kDoorIndex); }, true, Why::kNone, -1, Why::kNone, false},
        {"the corridor trigger's signature (its OpenDoor another event)",
         [] { g_saved[0] = 0; for (int i = 0; i < g.bridge.eventCount; ++i) if (Get<uint32_t>(g.bridge.events + kEventConnSize * i + 12) == kOpenDoor)
                  g_saved[0] = g.bridge.events + kEventConnSize * i + 12; Put<uint32_t>(g_saved[0], kStart); },
         [] { Put<uint32_t>(g_saved[0], kOpenDoor); }, true, Why::kNone, kCorridor, Why::kTrigger, true},
        {"the stairs' trigger with an OnEnter connection fewer",
         [] { g_saved[0] = 0; for (int i = 0; i < g.bridge.eventCount && !g_saved[0]; ++i) if (Get<uint32_t>(g.bridge.events + kEventConnSize * i) ==
                  g.trigData[kStairs] && Get<uint32_t>(g.bridge.events + kEventConnSize * i + 12) == kStart) g_saved[0] = g.bridge.events + kEventConnSize * i + 8;
              Put<uint32_t>(g_saved[0], kStart); },
         [] { Put<uint32_t>(g_saved[0], kOnEnter); }, true, Why::kNone, kStairs, Why::kTrigger, true},
        {"the street crossing's trigger not run-once",
         [] { Put<uint8_t>(g.trigData[kCrossing] + kTrigRunOnce, 0); }, [] { Put<uint8_t>(g.trigData[kCrossing] + kTrigRunOnce, 1); }, true, Why::kNone,
         kCrossing, Why::kTrigger, true},
        {"the squad's trigger with a delay",
         [] { Put<float>(g.trigData[kSquad] + kTrigDelay, 0.5f); }, [] { Put<float>(g.trigData[kSquad] + kTrigDelay, 0.0f); }, true, Why::kNone, kSquad,
         Why::kTrigger, true},
        {"a box of the walkway's hold 0.2 m off",
         [] { Put<float>(g.obb[kHold][2] + kObbTransform + 56, kRows[kHold].box[2].center[2] + 0.2f); },
         [] { Put<float>(g.obb[kHold][2] + kObbTransform + 56, kRows[kHold].box[2].center[2]); }, true, Why::kNone, kHold, Why::kShape, true},
        {"the corridor's box turned",
         [] { PutRows(g.obb[kCorridor][0] + kObbTransform, 30.0f, kRows[kCorridor].box[0].center); },
         [] { PutRows(g.obb[kCorridor][0] + kObbTransform, 0.0f, kRows[kCorridor].box[0].center); }, true, Why::kNone, kCorridor, Why::kShape, true},
        {"the exit's trigger with a second box",
         [] { g_saved[0] = g.bridge.links + kFieldConnSize * static_cast<uint32_t>(g.bridge.linkCount - 1); g_saved[1] = Get<uint32_t>(g_saved[0]);
              Put<uint32_t>(g_saved[0], g.trigData[kExit]); },
         [] { Put<uint32_t>(g_saved[0], g_saved[1]); }, true, Why::kNone, kExit, Why::kShape, true},
        {"the walkway trigger's entity another bus's",
         [] { Put<uint32_t>(g.trigEntity[kHold] + kTrigBus, g.meat.bus); }, [] { Put<uint32_t>(g.trigEntity[kHold] + kTrigBus, g.bridge.bus); }, true,
         Why::kNone, kHold, Why::kTriggerEntity, true},
    };
    for (const Break& b : breaks) {
        b.apply();
        const Stretch t = Resolve(read, g.a, WalkSubLevels(read, g.a));
        b.undo();
        bool pass = t.ok == b.stretchOk;
        if (!b.stretchOk)
            pass = pass && t.why == b.why;
        else {
            pass = pass && t.door.found == b.doorFound;
            for (int i = 0; i < kTriggers; ++i)
                pass = pass && t.trig[i].found == (i != b.trigger) && (i != b.trigger || t.trig[i].why == b.trigWhy);
        }
        Check("L4", pass, "%s: %s%s%s", b.what, t.ok ? "the stretch read" : WhyWords(t.why),
              b.trigger >= 0 ? ", that trigger left alone: " : t.ok && !t.door.found ? ", the door's turn not read: " : "",
              b.trigger >= 0 ? WhyWords(t.trig[b.trigger].why) : t.ok && !t.door.found ? WhyWords(t.door.why) : "");
    }
    // The cellar's bus gone (streamed out): the stretch still read, the cellar not in.
    Put<uint32_t>(g.cellar.entity + kSubBus, 0);
    s = Resolve(read, g.a, WalkSubLevels(read, g.a));
    Check("L4", s.ok && !s.haveCellar, "the cellar's bus gone (its part out): the stretch read, the cellar not in");
    Put<uint32_t>(g.cellar.entity + kSubBus, g.cellar.bus);
    s = Resolve(read, g.a, WalkSubLevels(read, g.a));
    Check("L4", s.ok && s.haveCellar && s.found == kTriggers && s.door.found, "all put back: everything read again");

    // The door's models' searches, each check broken alone: that realm's model not found, named; the other's found.
    struct ModelBreak {
        const char* what;
        void (*apply)();
        void (*undo)();
        bool client;      // the realm broken
        Seek seek;        // ... its search's end
        bool both = false;  // both realms broken alike
    };
    const ModelBreak modelBreaks[] = {
        {"the server's model's bus another reference's", [] { Put<uint32_t>(g.serverRefBus + kRefBusRef, g.hubData); },
         [] { Put<uint32_t>(g.serverRefBus + kRefBusRef, g.doorData); }, false, Seek::kNone},
        {"the server's model's bus under BridgeFight's", [] { Put<uint32_t>(g.serverRefBus + kRefBusParent, g.bridge.bus); },
         [] { Put<uint32_t>(g.serverRefBus + kRefBusParent, g.meat.bus); }, false, Seek::kNone},
        {"the server's model's data not its bus's object", [] { Put<uint32_t>(g.serverRefBus + kRefBusObject, g.hubData); },
         [] { Put<uint32_t>(g.serverRefBus + kRefBusObject, g.modelData); }, false, Seek::kNone},
        {"the models' data not a StaticModelEntityData (both realms')", [] { Put<uint32_t>(g.modelData, g.a.refDataVt); },
         [] { Put<uint32_t>(g.modelData, g.a.modelDataVt); }, false, Seek::kNone, true},
        {"the server's model's bus another kind's (neither a reference's own nor a connected one)", [] { Put<uint32_t>(g.serverRefBus, g.a.bridgeVt); },
         [] { Put<uint32_t>(g.serverRefBus, g.a.refBusVt); }, false, Seek::kNone},
        {"the server's model another type's (its vtable)", [] { Put<uint32_t>(g.serverModel, g.a.clientModelVt); },
         [] { Put<uint32_t>(g.serverModel, g.a.serverModelVt); }, false, Seek::kNone},
        {"the server's world's class past its lists' end", [] { Put<uint32_t>(g.world + kWorldListsEnd, g.lists + 8 * (0x02B0 - 0x0200)); },
         [] { Put<uint32_t>(g.world + kWorldListsEnd, g.lists + 8 * kListCount); }, false, Seek::kNoWorld},
        {"the client's model under a server's bus (MeatMarket's)", [] { Put<uint32_t>(g.clientRefBus + kRefBusParent, g.meat.bus); },
         [] { Put<uint32_t>(g.clientRefBus + kRefBusParent, g.clientMeatBus); }, true, Seek::kNone},
        {"the client's MeatMarket bus of another blueprint", [] { Put<uint32_t>(g.clientMeatInfo + kInfoBlueprint, g.bridge.bp); },
         [] { Put<uint32_t>(g.clientMeatInfo + kInfoBlueprint, g.meat.bp); }, true, Seek::kNone},
        {"the client's MeatMarket bus the server's realm", [] { Put<uint32_t>(g.clientMeatBus + kBusFlags, 1u << 29); },
         [] { Put<uint32_t>(g.clientMeatBus + kBusFlags, 0); }, true, Seek::kNone},
        {"no client world yet", [] { Put<uint32_t>(g.clientWorldPtr, 0); }, [] { Put<uint32_t>(g.clientWorldPtr, g.clientWorld); }, true, Seek::kNoWorld},
        {"the client's world's vtable not its own", [] { Put<uint32_t>(g.clientWorld, g.a.serverWorldVt); },
         [] { Put<uint32_t>(g.clientWorld, g.a.clientWorldVt); }, true, Seek::kNoWorld},
        {"a second server model of the door's (its segment's first)",
         [] { g_saved[0] = Get<uint32_t>(g.serverModelList); Put<uint32_t>(g.serverModelList, MakeModel(g.a.serverModelVt, g.meat.bus, g.doorData,
                                                                                                         g.modelData, g.modelData)); },
         [] { Put<uint32_t>(g.serverModelList, g_saved[0]); }, false, Seek::kTwo},
    };
    for (const ModelBreak& b : modelBreaks) {
        b.apply();
        Stretch t = Resolve(read, g.a, WalkSubLevels(read, g.a));
        FindDoor(read, g.a, t);
        b.undo();
        const Seek broken = b.client ? t.door.clientSeek : t.door.serverSeek, other = b.client ? t.door.serverSeek : t.door.clientSeek;
        const bool none = !(b.client ? t.door.client.entity : t.door.server.entity);
        const bool otherAsWanted = b.both ? other == b.seek && !(b.client ? t.door.server.entity : t.door.client.entity) : other == Seek::kFound;
        Check("L4", t.ok && t.door.found && broken == b.seek && none && otherAsWanted, "%s: that realm's model %s, the other's %s", b.what,
              SeekWords(broken), SeekWords(other));
    }
    // A door's blueprint with connections: its model on a connected bus (its reference at +0x2C): found.
    {
        const uint32_t connected = Alloc(0x40);
        Put<uint32_t>(connected, g.a.busVt);
        Put<uint32_t>(connected + kBusParent, g.meat.bus);
        Put<uint32_t>(connected + kBusFlags, 1u << 29);
        Put<uint32_t>(connected + kBusRefData, g.doorData);
        Put<uint32_t>(g.serverModel + kModelBus, connected);
        Stretch t = Resolve(read, g.a, WalkSubLevels(read, g.a));
        FindDoor(read, g.a, t);
        const Sense n = Look(read, g.a, t, g.soldier);
        Put<uint32_t>(g.serverModel + kModelBus, g.serverRefBus);
        Check("L4", t.door.server.entity == g.serverModel && t.door.server.connected && n.door.server.same && n.door.server.read,
              "the door's model on a connected bus (its blueprint with connections, its reference at +0x2C): found, read");
    }
    // The model's own Transform turned (its data's): its rows shut turned with it, so the door shut reads 0 degrees and turned 85 reads 85.
    {
        const float origin[3] = {0.0f, 0.0f, 0.0f};
        PutRows(g.modelData + kModelTransform, 90.0f, origin);
        Stretch t = Resolve(read, g.a, WalkSubLevels(read, g.a));
        FindDoor(read, g.a, t);
        DoorAt(90.0f);
        const Sense shut = Look(read, g.a, t, g.soldier);
        DoorAt(175.0f);
        const Sense open = Look(read, g.a, t, g.soldier);
        PutRows(g.modelData + kModelTransform, 0.0f, origin);
        DoorAt(0.0f);
        Check("L4", shut.door.read && shut.door.degrees < 0.5f && open.door.read && std::fabs(open.door.degrees - 85.0f) < 0.5f,
              "the model's own Transform turned 90 degrees: its rows shut turned with it (shut %.1f, turned 85: %.1f)", shut.door.degrees,
              open.door.degrees);
    }
    // Indexed rows (bit 0x40000 of +8: its +0x1C a block, its index at +6, the rows at +0x10 + 0x50 each): read through the index.
    {
        const uint32_t block = Alloc(0x10 + 0x50 * 3);
        Put<uint8_t>(block + 6, 2);
        PutRows(block + 0x10 + 0x50 * 2, 60.0f, kDoorAt);
        const uint32_t plain = Get<uint32_t>(g.clientModel + kSoldierTransform);
        Put<uint32_t>(g.clientModel + kSoldierTransform, block);
        Put<uint32_t>(g.clientModel + kEntityFlags, 0x40000);
        Stretch t = Resolve(read, g.a, WalkSubLevels(read, g.a));
        FindDoor(read, g.a, t);
        const Sense n = Look(read, g.a, t, g.soldier);
        Put<uint32_t>(g.clientModel + kSoldierTransform, plain);
        Put<uint32_t>(g.clientModel + kEntityFlags, 0);
        Check("L4", n.door.client.read && std::fabs(n.door.client.degrees - 60.0f) < 0.5f && n.door.server.read && n.door.server.degrees < 0.5f,
              "the client's model's rows indexed (bit 0x40000): read through its index (%.1f degrees), the server's as they are", n.door.client.degrees);
    }
}

// ------------------------------------------------------------- a look -------------------------------------------------------------

void L5() {
    BuildGame();
    const ArenaReader read;
    Stretch s = Resolve(read, g.a, WalkSubLevels(read, g.a));
    FindDoor(read, g.a, s);
    Sense n = Look(read, g.a, s, g.soldier);
    bool off = n.stretch && n.cellar && n.havePlayer;
    for (int i = 0; i < kTriggers; ++i)
        off = off && n.trig[i].read && !n.trig[i].on && !n.trig[i].feetInside;
    Check("L5", off && n.door.read && n.door.degrees < 0.5f && std::fabs(n.player[2] - (-2108.5f)) < 1e-3f,
          "a look before the fight's end: the triggers off, the feet in none, the door shut (%.1f degrees), you in the cellar", n.door.degrees);
    SetOn(kCorridor, true);
    FeetIn(kCorridor);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", n.trig[kCorridor].on && n.trig[kCorridor].feetInside && !n.trig[kStairs].feetInside, "the corridor's trigger on, the feet in its box");
    const Box& b = kRows[kCorridor].box[0];
    Feet(b.center[0] + b.half[0] - 0.10f, b.center[1] - b.half[1] + 0.3f, b.center[2]);
    n = Look(read, g.a, s, g.soldier);
    const bool edge = !n.trig[kCorridor].feetInside;
    Feet(b.center[0] + b.half[0] - 0.20f, b.center[1] - b.half[1] + 0.3f, b.center[2]);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", edge && n.trig[kCorridor].feetInside, "0.10 m from its side: not inside (the margin 0.15); 0.20 m: inside");
    Feet(b.center[0], b.center[1] - b.half[1] + 0.02f, b.center[2]);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", !n.trig[kCorridor].feetInside, "the feet 0.02 m above its floor: not inside (the margin 0.05)");
    for (int k = 0; k < 4; ++k) {
        FeetIn(kHold, k);
        n = Look(read, g.a, s, g.soldier);
        Check("L5", n.trig[kHold].feetInside, "the walkway's hold: the feet in its box %d", k + 1);
    }
    // The inside list with the player's soldier in it (a weak pointer to its +8).
    const uint32_t inside = Get<uint32_t>(g.trigEntity[kCorridor] + kTrigInside), weak = Alloc(8);
    Put<uint32_t>(weak, g.soldier + 8);
    Put<uint32_t>(inside, weak);
    Put<uint32_t>(g.trigEntity[kCorridor] + kTrigInsideEnd, inside + 8);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", n.trig[kCorridor].inside == 1 && n.trig[kCorridor].insideHasYou, "its inside list: one, you among them");
    Put<uint32_t>(g.trigEntity[kCorridor] + kTrigInsideEnd, inside);
    DoorAt(90.0f);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", n.door.read && std::fabs(n.door.degrees - 90.0f) < 0.1f && n.door.server.read && n.door.client.read,
          "both of the door's models turned 90 degrees: read %.1f", n.door.degrees);
    ServerDoorAt(87.0f);
    ClientDoorAt(2.0f);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", n.door.read && std::fabs(n.door.degrees - 2.0f) < 0.1f && std::fabs(n.door.server.degrees - 87.0f) < 0.1f &&
                    std::fabs(n.door.client.degrees - 2.0f) < 0.1f,
          "the server's model open (87 degrees), yours shut (2): the door reads %.1f, the least turned (shut while either is)", n.door.degrees);
    // Yours 3 m from the door: as found, but not the door's pose: not read; the door from the server's alone.
    const float away[3] = {kDoorAt[0] + 3.0f, kDoorAt[1], kDoorAt[2]};
    PutRows(g.clientRows, 90.0f, away);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", n.door.client.same && !n.door.client.read && n.door.read && std::fabs(n.door.degrees - 87.0f) < 0.1f,
          "your model 3 m from the door: not the door's pose, not read; the door from the server's alone (%.1f)", n.door.degrees);
    // The server's model gone too (its entity's vtable another's): not as found; neither read: the door not read.
    Put<uint32_t>(g.serverModel, g.a.triggerVt);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", !n.door.server.same && !n.door.server.read && !n.door.read, "the server's model gone too (its vtable another's): not as found, "
                                                                           "neither read, the door not read");
    Put<uint32_t>(g.serverModel, g.a.serverModelVt);
    // Your model's bus no longer its reference's own for the door's: not as found.
    Put<uint32_t>(g.clientRefBus + kRefBusRef, g.hubData);
    n = Look(read, g.a, s, g.soldier);
    Put<uint32_t>(g.clientRefBus + kRefBusRef, g.doorData);
    Check("L5", !n.door.client.same && n.door.server.same, "your model's bus no longer the door reference's: not as found");
    DoorAt(0.0f);
    Put<uint32_t>(g.trigEntity[kExit] + kTrigData, g.trigData[kStairs]);
    n = Look(read, g.a, s, g.soldier);
    Check("L5", !n.trig[kExit].read && n.trig[kStairs].read, "a trigger's entity no longer as resolved: that one not read");
    Put<uint32_t>(g.trigEntity[kExit] + kTrigData, g.trigData[kExit]);
    Put<uint32_t>(g.cellar.bus, 0);
    n = Look(read, g.a, s, g.soldier);
    const bool cellarOut = n.stretch && !n.cellar;
    Put<uint32_t>(g.cellar.bus, g.a.busVt);
    Put<uint32_t>(g.meat.info + kInfoBlueprint, g.bridge.bp);
    n = Look(read, g.a, s, g.soldier);
    Put<uint32_t>(g.meat.info + kInfoBlueprint, g.meat.bp);
    Check("L5", cellarOut && !n.stretch, "the cellar's bus gone: the cellar not in; MeatMarket's bus not as attached: no stretch this look");
}

// ------------------------------------------------------------- the rules -------------------------------------------------------------

// A sense made by hand: the stretch, the cellar in, every trigger read and off, the door shut, you at a place.
Sense S(float x, float y, float z) {
    Sense s;
    s.stretch = true, s.calls = true, s.cellar = true;
    s.meatBus = 0x1000, s.bridgeBus = 0x2000, s.soldier = 0x3000, s.corridor = 0x4000;
    s.havePlayer = true;
    s.player[0] = x, s.player[1] = y, s.player[2] = z;
    for (TriggerNow& t : s.trig)
        t.read = true;
    s.door.read = true, s.door.degrees = 0.0f;  // (the rules go by the door's least turned model alone)
    return s;
}
Sense Cellar() {
    return S(-583.2f, 68.7f, -2108.5f);
}
// The six with the bridge fight started: those Start switches on.
void Started(Sense& s) {
    for (int i = 0; i < kTriggers; ++i)
        s.trig[i].on = kRows[i].byStart;
}
struct Run {
    Life life;
    unsigned long long now = 1000000;
    std::vector<Step> steps;
    int doorFires = 0, trigFires[kTriggers] = {};
    std::vector<unsigned long long> doorAt, trigAt[kTriggers];
    int notes[16] = {};
    Step One(const Sense& s, unsigned long long ms = 33) {
        now += ms;
        const Step st = Decide(life, s, now);
        steps.push_back(st);
        if (st.act == Act::kOpenDoor)
            ++doorFires, doorAt.push_back(now);
        if (st.act == Act::kFireTrigger)
            ++trigFires[st.trigger], trigAt[st.trigger].push_back(now);
        for (int i = 0; i < st.notes; ++i)
            ++notes[static_cast<int>(st.note[i])];
        return st;
    }
    void For(const Sense& s, unsigned long long ms, unsigned long long tick = 33) {
        for (unsigned long long t = 0; t < ms; t += tick)
            One(s, tick);
    }
    int N(Note n) const { return notes[static_cast<int>(n)]; }
    int Calls() const {
        int c = doorFires;
        for (int f : trigFires)
            c += f;
        return c;
    }
};

void L6() {
    // Live: the fight, its end, the shelf (Start), the walk out with every trigger firing by itself.
    Run r;
    Sense s = Cellar();
    r.For(s, 60000);  // (the fight: nothing on)
    const bool nothingBefore = r.Calls() == 0 && r.N(Note::kStarted) == 0 && r.N(Note::kLife) == 1;
    Started(s);
    r.One(s);
    const unsigned long long startedAt = r.now;
    r.For(s, kSettleMs - 100);
    const bool notYet = r.doorFires == 0;
    r.For(s, 200);
    Check("L6", nothingBefore && r.N(Note::kStarted) == 1 && notYet && r.doorFires == 1 && r.doorAt[0] - startedAt >= kSettleMs &&
                    r.doorAt[0] - startedAt < kSettleMs + 100,
          "live: a minute of the fight, nothing; its end seen (the bridge fight's triggers on): the door fired once, %llu ms after (the settle %llu)",
          r.doorFires ? r.doorAt[0] - startedAt : 0ull, kSettleMs);
    // The door's sequence turns it: read open 2.5 s on.
    s.door.degrees = 85.0f;
    r.For(s, 2600);
    Check("L6", r.N(Note::kDoorOpen) == 1 && r.doorFires == 1, "read 2.5 s after the fire: open (said once), not fired again");
    // Up through the steel door: the corridor's trigger fires by itself, then the stairs', the exit's (the street crossing's on), the squad's.
    Sense t = S(-583.4f, 72.9f, -2099.3f);
    Started(t);
    t.door.degrees = 85.0f;
    t.trig[kCorridor].feetInside = true;
    r.For(t, 66);
    t.trig[kCorridor].on = false;
    t.trig[kCorridor].feetInside = false;
    r.For(t, 3000);
    t.trig[kStairs].on = false;
    t.trig[kSquad].on = true;
    r.For(t, 3000);
    t = S(-592.3f, 79.0f, -2075.6f);
    Started(t);
    t.door.degrees = 85.0f;
    t.trig[kCorridor].on = t.trig[kStairs].on = t.trig[kExit].on = false;
    t.trig[kSquad].on = false;
    t.trig[kCrossing].on = true;
    r.For(t, 2000);
    Check("L6", r.Calls() == 1 && r.N(Note::kFiredItself) == 4, "the corridor's, the stairs', the exit's and the squad's fired by themselves: said (%d), "
                                                               "never fired by us",
          r.N(Note::kFiredItself));
    // The street crossed: its trigger fires itself; the cellar part leaves; the door shut by the game: never fired again.
    t = S(-600.0f, 79.0f, -2066.0f);
    Started(t);
    t.trig[kCorridor].on = t.trig[kStairs].on = t.trig[kExit].on = t.trig[kSquad].on = false;
    t.trig[kCrossing].on = false;
    t.door.degrees = 0.0f;
    r.For(t, 1000);
    t.cellar = false;
    t.player[2] = -2085.0f;  // (back inside, even: the door's the game's now)
    r.For(t, 10000);
    Check("L6", r.N(Note::kCrossed) == 1 && r.doorFires == 1 && r.Calls() == 1, "the street crossed (its trigger fired by itself): said; the door shut "
                                                                              "by the game, the cellar out: never fired again");
}

void L7() {
    // After a load: the bridge fight starts a second in; the door fired; then the corridor's trigger is dead.
    Run r;
    Sense s = Cellar();
    r.For(s, 1000);
    Started(s);
    r.For(s, kSettleMs + 500);
    s.door.degrees = 88.0f;
    r.For(s, 3000);
    const int firesBefore = r.Calls();
    Sense t = S(-583.4f, 72.9f, -2099.3f);
    Started(t);
    t.door.degrees = 88.0f;
    t.trig[kCorridor].feetInside = true;
    r.For(t, 1400);
    const bool waited = r.trigFires[kCorridor] == 0;
    r.For(t, 200);
    Check("L7", firesBefore == 1 && waited && r.trigFires[kCorridor] == 1 && r.N(Note::kFiredItself) == 0,
          "after a load: the corridor's trigger on with the feet in it 1.4 s: not yet; at 1.5 s fired, once");
    // Our fire switched it off (its run-once): no note of its own, never again.
    t.trig[kCorridor].on = false;
    r.For(t, 3000);
    t.trig[kCorridor].on = true;  // (on again somehow: never a second)
    r.For(t, 3000);
    Check("L7", r.trigFires[kCorridor] == 1 && r.N(Note::kFiredItself) == 0, "off after our fire: no line of its own; on again: never fired twice");
    // The street crossing's trigger, crossed in 0.6 s (the feet in its box for that long, then past it): fired 1.5 s after the first look inside.
    Sense u = S(-600.0f, 79.0f, -2066.0f);
    Started(u);
    u.trig[kCorridor].on = false;
    u.door.degrees = 88.0f;
    u.trig[kCrossing].on = true;
    u.trig[kCrossing].feetInside = true;
    const unsigned long long in = r.now + 33;  // (the first look inside)
    r.For(u, 600);
    u.trig[kCrossing].feetInside = false;
    u.player[2] = -2060.0f;
    r.For(u, 1200);
    Check("L7", r.trigFires[kCrossing] == 1 && r.trigAt[kCrossing][0] - in >= kStuckMs && r.trigAt[kCrossing][0] - in < kStuckMs + 100,
          "a fast crossing of the street's trigger (0.6 s in its box): fired %llu ms after the first look inside, the feet past it by then",
          r.trigFires[kCrossing] ? r.trigAt[kCrossing][0] - in : 0ull);
    // The walkway's hold by its fourth box.
    u.trig[kCrossing].on = false;
    u.trig[kHold].feetInside = true;
    r.For(u, 1600);
    Check("L7", r.trigFires[kHold] == 1, "the walkway's hold, the feet in its fourth box: fired at 1.5 s");
    // A trigger that fires itself 1.2 s in (slow, but its own): never fired by us.
    Run q;
    Sense v = Cellar();
    Started(v);
    q.For(v, 2000);
    v.trig[kExit].feetInside = true;
    q.For(v, 1200);
    v.trig[kExit].on = false;
    q.For(v, 3000);
    Check("L7", q.trigFires[kExit] == 0 && q.N(Note::kFiredItself) == 1, "a trigger that fires itself 1.2 s after the feet are in it: never fired by us");
    // One call a tick: the door's first.
    Run w;
    Sense x = Cellar();
    Started(x);
    w.For(x, kSettleMs - 200);
    x.trig[kStairs].feetInside = true;  // (somehow in it at once)
    w.For(x, 1800);
    bool one = true;
    for (const Step& st : w.steps)
        one = one && (st.act == Act::kNone || st.act == Act::kOpenDoor || st.act == Act::kFireTrigger);
    int both = 0;
    for (const Step& st : w.steps)
        both += st.act != Act::kNone;
    Check("L7", one && w.doorFires == 1 && w.trigFires[kStairs] == 1 && both == 2, "one call a tick: the door's and the trigger's on ticks of their own");
}

void L8() {
    // The door shut 2.5 s after each fire: fired again 5 s after the last, three a life, then said.
    Run r;
    Sense s = Cellar();
    Started(s);
    r.For(s, 30000);
    Check("L8", r.doorFires == kDoorMost && r.doorAt[1] - r.doorAt[0] >= kDoorAgainMs && r.doorAt[2] - r.doorAt[1] >= kDoorAgainMs &&
                    r.doorAt[1] - r.doorAt[0] < kDoorAgainMs + 100 && r.N(Note::kDoorShut) == 2 && r.N(Note::kGaveUp) == 1,
          "the door still shut after each fire: fired again %llu ms and %llu ms after the last, %d a life, then said (%d, %d)",
          r.doorFires > 1 ? r.doorAt[1] - r.doorAt[0] : 0ull, r.doorFires > 2 ? r.doorAt[2] - r.doorAt[1] : 0ull, r.doorFires, r.N(Note::kDoorShut),
          r.N(Note::kGaveUp));
    // The corridor's own OpenDoor replaying the swing from shut (live): under 10 degrees 0.2 s, then opening: never fired again; shut for good later
    // (somehow): fired again once it has read shut a second.
    Run p;
    Sense ps = Cellar();
    Started(ps);
    p.For(ps, kSettleMs + 100);
    ps.door.degrees = 85.0f;
    p.For(ps, 6000);
    Sense pc = S(-583.4f, 72.9f, -2099.3f);
    Started(pc);
    pc.door.degrees = 0.0f;
    p.For(pc, 200);
    for (int k = 1; k <= 20; ++k) {
        pc.door.degrees = 4.5f * static_cast<float>(k);
        p.One(pc, 100);
    }
    p.For(pc, 3000);
    const bool replayLeft = p.doorFires == 1;
    pc.door.degrees = 0.0f;
    p.For(pc, 900);
    const bool notYet = p.doorFires == 1;
    p.For(pc, 300);
    Check("L8", replayLeft && notYet && p.doorFires == 2, "the game's own replay of the swing from shut (0.2 s under 10 degrees): never fired again; "
                                                         "shut for good: fired again once it read shut 1 s, not at 0.9 s");
    // Half shut (20 degrees) after the first: neither shut nor open, never fired again.
    Run h;
    Sense hs = Cellar();
    Started(hs);
    h.For(hs, 1200);
    hs.door.degrees = 20.0f;
    h.For(hs, 20000);
    Check("L8", h.doorFires == 1, "half open after the fire (20 degrees: not under 10): never fired again");
    // Already open as the fight ends: not fired, watched; one look under 30 degrees (the corridor's own OpenDoor replaying its swing from shut, 15
    // degrees at a look) not fired; read shut a second on end (the player still inside): fired, not before (the review's finding 3).
    Run o;
    Sense os = Cellar();
    os.door.degrees = 80.0f;
    Started(os);
    o.For(os, 5000);
    const bool notFired = o.doorFires == 0 && o.N(Note::kDoorAlreadyOpen) == 1;
    os.door.degrees = 15.0f;
    o.One(os);
    os.door.degrees = 60.0f;
    o.For(os, 1000);
    const bool openReplayLeft = o.doorFires == 0;
    os.door.degrees = 2.0f;
    o.For(os, 900);
    const bool openNotYet = o.doorFires == 0;
    o.For(os, 200);
    Check("L8", notFired && openReplayLeft && openNotYet && o.doorFires == 1, "already open as the fight ends: not fired, said once; a look at 15 degrees "
                                                                              "(the game's own swing replayed): not fired; read shut: fired once it had "
                                                                              "a second, not at 0.9 s");
    // Its state not read: fired once, said, never again.
    Run u;
    Sense us = Cellar();
    us.door.read = false;
    Started(us);
    u.For(us, 30000);
    Check("L8", u.doorFires == 1 && u.N(Note::kDoorUnread) == 1, "its turn not read: fired once, said, never again");
    // Not fired: north of the door, the cellar out, the street crossed, no calls; the player unknown.
    const auto none = [](void (*change)(Sense&), const char* what) {
        Run n;
        Sense ns = Cellar();
        change(ns);
        Started(ns);
        n.For(ns, 20000);
        Check("L8", n.doorFires == 0, "not fired: %s", what);
    };
    none([](Sense& x) { x.player[2] = -2078.0f; }, "the player north of the door (in the street)");
    none([](Sense& x) { x.cellar = false; }, "the cellar part out");
    none([](Sense& x) { x.calls = false; }, "the game's calls not allowed (its networked send not its own)");
    none([](Sense& x) { x.havePlayer = false; }, "the player's place not read");
    {
        Run n;
        Sense ns = Cellar();
        Started(ns);
        ns.trig[kCrossing].on = true;
        n.For(ns, 500);
        ns.trig[kCrossing].on = false;
        n.For(ns, 20000);
        Check("L8", n.doorFires == 0 && n.N(Note::kCrossed) == 1, "not fired: the street crossed (its trigger fired) before the door's turn came");
    }
    // Nothing before the fight's end, whatever else: the feet in every box, the door shut, the triggers off.
    Run b;
    Sense bs = S(-583.4f, 72.9f, -2099.3f);
    for (TriggerNow& t : bs.trig)
        t.feetInside = true;
    b.For(bs, 60000);
    Check("L8", b.Calls() == 0 && b.N(Note::kStarted) == 0, "before the fight's end (its triggers off): nothing at all, the feet in every box a minute");
    // The squad's or the street crossing's trigger on alone (Start's own off) isn't the fight's end.
    Run c;
    Sense cs = Cellar();
    cs.trig[kSquad].on = cs.trig[kCrossing].on = true;
    c.For(cs, 5000);
    Check("L8", c.Calls() == 0 && c.N(Note::kStarted) == 0, "the squad's and the crossing's on with Start's own off: not the fight's end, nothing");
}

void L9() {
    // A death's reload: new buses and a new soldier: a new life, the door fired again.
    Run r;
    Sense s = Cellar();
    Started(s);
    r.For(s, kSettleMs + 500);
    s.door.degrees = 80.0f;
    r.For(s, 5000);
    Sense t = Cellar();
    t.meatBus = 0x1100, t.bridgeBus = 0x2100, t.soldier = 0x3100;
    r.For(t, 2000);  // (a new life: its triggers off till its Start)
    Started(t);
    r.For(t, kSettleMs + 500);
    Check("L9", r.N(Note::kLife) == 2 && r.N(Note::kStarted) == 2 && r.doorFires == 2, "a death's reload (new buses, a new soldier): a new life, its "
                                                                                     "start, the door fired again");
    // A look not read (the buses not as attached for a tick): the life kept, nothing again.
    Sense none;
    r.For(none, 100);
    t.door.degrees = 0.0f;  // (read shut again)
    r.For(t, 33);
    Check("L9", r.N(Note::kLife) == 2 && r.doorFires == 2, "a look not read for a few ticks: the life kept (no new one, no fire on its own)");
    // Only the soldier new (the same buses): a new life too.
    Sense u = t;
    u.soldier = 0x3200;
    r.For(u, kSettleMs + 500);
    Check("L9", r.N(Note::kLife) == 3 && r.doorFires == 3, "the soldier new on the same buses: a new life, the door fired once it's started");
}

// ------------------------------------------------------------- the runtime -------------------------------------------------------------

struct Call {
    int kind = 0;  // 1 the event fire, 2 a trigger's fire
    uint32_t a = 0, b = 0, c = 0;
    DWORD thread = 0;
    GameEvent event{};
};
std::vector<Call> g_calls;
int g_fireMode = 0;  // 0 the door turns open (both its models), 1 nothing happens, 2 a fault, 3 the server's model alone turns (the networked Start lost)
float g_openTo = 87.0f;

void __stdcall TestFire(uint32_t bus, uint32_t source, uint32_t id) {
    Call c;
    c.kind = 1, c.a = bus, c.b = source, c.c = id, c.thread = GetCurrentThreadId();
    g_calls.push_back(c);
    if (g_fireMode == 2)
        RaiseException(0xC0000005, 0, 0, nullptr);
    if (bus == g.meat.bus && source == g.bridge.data && id == kOpenDoor) {
        if (g_fireMode == 0)
            DoorAt(g_openTo);
        else if (g_fireMode == 3)
            ServerDoorAt(g_openTo);
    }
}
void __fastcall TestTriggerFire(void* trigger, void*, void* event) {
    Call c;
    c.kind = 2, c.a = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(trigger)), c.thread = GetCurrentThreadId();
    std::memcpy(&c.event, event, sizeof(GameEvent));
    g_calls.push_back(c);
    for (int i = 0; i < kTriggers; ++i)
        if (g.trigEntity[i] == c.a)
            SetOn(i, false);  // (its run-once)
}

// Everything levelfix.cpp keeps, as at a launch, its addresses the made-up game's.
void ResetRun() {
    levelfix::g_addr = g.a;
    levelfix::g_addr.fire = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&TestFire));
    levelfix::g_addr.triggerFire = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&TestTriggerFire));
    levelfix::g_table = g.table;
    levelfix::g_anyBase = true;
    levelfix::g_on = true, levelfix::g_ready = false, levelfix::g_dead = false, levelfix::g_proved = 0, levelfix::g_thread = 0;
    levelfix::g_saidOn = true;
    levelfix::g_triggers = levelfix::g_saidTriggers = true;  // ("levelfixes 2": L15 has 1)
    levelfix::g_ticking = false, levelfix::g_tickAt = 0;
    for (auto& n : levelfix::g_notes)
        n.seq = 0;
    levelfix::g_written = 0, levelfix::g_said = 0;
    levelfix::g_walk = Walk{};
    levelfix::g_stretch = Stretch{};
    levelfix::g_haveStretch = false, levelfix::g_lost = false;
    for (auto& seen : levelfix::g_seen)
        seen = {};
    levelfix::g_walkAt = 0, levelfix::g_resolveAt = 0, levelfix::g_absentSince = 0, levelfix::g_findAt = 0;
    levelfix::g_resolves = 0, levelfix::g_finds = 0;
    levelfix::g_saidFindsOut = false, levelfix::g_saidGone[0] = levelfix::g_saidGone[1] = false;
    levelfix::g_life = Life{};
    levelfix::g_saidMeat = 0, levelfix::g_saidBridge = 0, levelfix::g_saidWhy = Why::kNone, levelfix::g_saidWhose = "";
    levelfix::g_saidNetSend = false, levelfix::g_saidCellar = false, levelfix::g_otherThread = 0, levelfix::g_saidOther = false;
    g_calls.clear();
    g_fireMode = 0;
    Mark();
}
void Ticks(unsigned long long ms, unsigned long long tick = 33) {
    for (unsigned long long t = 0; t < ms; t += tick) {
        g_now += tick;
        levelfix::GameTick(g.soldier);
        levelfix::OnFrame();
    }
}

void L10() {
    BuildGame();
    ResetRun();
    levelfix::OnFrame();
    Check("L10", levelfix::Wanted() && Said("Level fix: the game's code is as read") == 1, "the proofs once: borne out, said; wanted");
    Ticks(2000);
    Check("L10", Said("Level fix: Operation Swordbreaker's laundry stretch read") == 1 && Said("MeatMarket's connection #181") == 1 &&
                     Said("6 of the stretch's 6 triggers") == 1 && Said("the sub-worlds' links up to MeatMarket") == 1 && Said("a life on") == 1 &&
                     g_calls.empty(),
          "a tick: the stretch read and said (connection #181, the six triggers, the links up), a life; nothing called before the fight's end");
    Check("L10", Said("Level fix: the laundry's street door itself: its model here (the server's, its collision) found") == 1 &&
                     Said("in your view (the client's) found") == 1 && Said("its turn is read from both") == 1 && levelfix::g_finds == 1,
          "the door's models: both found at the first search, said once (%d searches)", levelfix::g_finds);
    // The fight's end: the bridge fight's triggers on.
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    const DWORD me = GetCurrentThreadId();
    Ticks(kSettleMs + 500);
    Check("L10", g_calls.size() == 1 && g_calls[0].kind == 1 && g_calls[0].a == g.meat.bus && g_calls[0].b == g.bridge.data &&
                     g_calls[0].c == kOpenDoor && g_calls[0].thread == me && Said("the fist fight is over (the bridge fight's triggers on)") == 1 &&
                     Said("opened the game's own way (MeatMarket's connection #181") == 1,
          "the fight's end: the event fire with MeatMarket's bus, BridgeFight's reference and OpenDoor, on the ticking thread, said");
    Ticks(3000);
    Check("L10", g_calls.size() == 1 && Said("the laundry's street door turned 87 degrees as you see it, 87 here (the server's): open") == 1,
          "the door read open 2.5 s on (both its models), said; nothing more called");
    // The corridor's trigger dead: the feet in it 1.5 s: its own fire, with an EntityEvent.
    FeetIn(kCorridor);
    Ticks(1700);
    const bool fired = g_calls.size() == 2 && g_calls[1].kind == 2 && g_calls[1].a == g.trigEntity[kCorridor] &&
                       g_calls[1].event.vtable == g.a.eventVt && g_calls[1].event.id == kOnEnter && g_calls[1].event.bus == 0 &&
                       g_calls[1].thread == me && !IsOn(kCorridor);
    Check("L10", fired && Said("the bridge fight's trigger 8FD254F5") == 1 && Said("fired the game's own way (its run-once off") == 1,
          "the corridor's trigger on with the feet in it 1.5 s: its own fire with an EntityEvent (its vtable, OnEnter, no bus), on the ticking thread, "
          "said with its state");
    Ticks(3000);
    Check("L10", g_calls.size() == 2 && Said("8FD254F5 fired by itself") == 0, "off after it (its run-once): no line of its own, nothing more");
    // The stairs' trigger fires itself: said, nothing done.
    FeetIn(kStairs);
    Ticks(100);
    SetOn(kStairs, false);
    Ticks(2000);
    Check("L10", g_calls.size() == 2 && Said("0F58E222 fired by itself") == 1, "the stairs' trigger fired by itself: said, nothing called");
    // The cellar's part out: said once.
    Put<uint32_t>(g.cellar.entity + kSubBus, 0);
    Ticks(600);
    Check("L10", Said("the cellar's part is out now") == 1, "the cellar's part out: said once");
    Put<uint32_t>(g.cellar.entity + kSubBus, g.cellar.bus);
}

void L11() {
    Check("L11", levelfix::kOnByDefault, "no \"levelfixes\" line in weapon.txt: on");
    // "levelfixes 0": nothing, not wanted; on again: as before.
    BuildGame();
    ResetRun();
    levelfix::SetOn(false);
    levelfix::OnFrame();
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(5000);
    Check("L11", !levelfix::Wanted() && g_calls.empty() && Said("Level fix: off (weapon.txt levelfixes 0)") == 1 && Said("stretch read") == 0,
          "levelfixes 0: not wanted, nothing read or called, said");
    levelfix::SetOn(true);
    Ticks(kSettleMs + 1000);
    Check("L11", levelfix::Wanted() && g_calls.size() == 1 && Said("Level fix: on (weapon.txt levelfixes 1, or no line)") == 1, "on again: wanted, the door fired");
    // A fault in the game's call: off for the session, said once, nothing more.
    BuildGame();
    ResetRun();
    g_fireMode = 2;
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(5000);
    FeetIn(kCorridor);
    Ticks(3000);
    Check("L11", g_calls.size() == 1 && !levelfix::Wanted() && Said("the game's event fire faulted (C0000005)") == 1,
          "a fault in the event fire: caught, the level fixes off for the session, said once, nothing more called (%zu calls)", g_calls.size());
    // Another thread's tick: nothing, said once.
    BuildGame();
    ResetRun();
    levelfix::OnFrame();
    Ticks(500);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    std::thread other([] {
        for (int k = 0; k < 60; ++k) {
            g_now += 33;
            levelfix::GameTick(g.soldier);
        }
    });
    other.join();
    levelfix::OnFrame();
    Check("L11", g_calls.empty() && Said("a tick came on another thread") == 1, "ticks on another thread: nothing read or called, said once");
    Ticks(kSettleMs + 1000);
    Check("L11", g_calls.size() == 1 && g_calls[0].thread == GetCurrentThreadId(), "the first thread's ticks go on: the door fired on it");
    // The network send not the game's own: nothing called, said once.
    BuildGame();
    ResetRun();
    Put<uint32_t>(g.netSendPtr, 0x12345678);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(5000);
    FeetIn(kCorridor);
    Ticks(3000);
    Check("L11", g_calls.empty() && Said("the game's networked event send isn't its own (12345678") == 1, "the networked send not the game's own: "
                                                                                                         "nothing called, said once");
    // A proof not borne out: never ready.
    BuildGame();
    ResetRun();
    Put<uint8_t>(g_fakeCode[0], 0x90);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(5000);
    Check("L11", !levelfix::Wanted() && g_calls.empty() && Said("isn't as this bf3.exe has it: the level fixes are off") == 1,
          "a proof not borne out: off for the session, said, nothing read or called");
    // Another level (no Swordbreaker's parts): nothing, and no line about it.
    BuildGame();
    ResetRun();
    Put<uint32_t>(g.meat.data + kRefName, Text("Levels/SP_Bank/Bank"));
    Put<uint32_t>(g.bridge.data + kRefName, Text("Levels/SP_Bank/Lobby"));
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(10000);
    Check("L11", g_calls.empty() && Said("laundry stretch") == 0 && Said("a life on") == 0 && Said("bridge fight") == 0,
          "another level (no MeatMarket, no BridgeFight): nothing, not a line of the stretch");
    // A stretch not as read (MeatMarket's OpenDoor connection not networked): said once, never called; put right: read again within a second.
    BuildGame();
    ResetRun();
    Put<uint32_t>(g.openDoorConn + 16, 3);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(6000);
    const bool saidOnce = Said("Level fix: Operation Swordbreaker's laundry stretch: MeatMarket: MeatMarket's OpenDoor connection from BridgeFight isn't "
                               "there once") == 1 &&
                          g_calls.empty();
    Put<uint32_t>(g.openDoorConn + 16, kNetworkedClientAndServer);
    Ticks(1100);
    const bool readAgain = Said("Level fix: Operation Swordbreaker's laundry stretch read") == 1;
    Ticks(kSettleMs + 500);
    Check("L11", saidOnce && readAgain && g_calls.size() == 1, "a stretch not as read: said once in 6 s, nothing called; put right: read again within "
                                                               "a second, the door fired");
    // A death and the reload: the stretch gone 2 s, then back anew: the door fired again.
    BuildGame();
    ResetRun();
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(kSettleMs + 1000);
    const size_t first = g_calls.size();
    const uint32_t meatName = Get<uint32_t>(g.meat.data + kRefName);
    Put<uint32_t>(g.meat.data + kRefName, Text("gone"));
    Ticks(2500);
    Put<uint32_t>(g.meat.data + kRefName, meatName);
    DoorAt(0.0f);
    Ticks(kSettleMs + 1000);
    Check("L11", first == 1 && g_calls.size() == 2 && Said("a life on") == 2, "the stretch gone 2.5 s (a load) and back: a new life, the door fired again");
}

void L13() {
    // The fire turns the server's model, yours not (its networked Start lost on the way to the client): 2.5 s on the door reads shut as you see it,
    // said with both turns; fired again 5 s after the first; that one turns yours: open, said. (Read from its hub, the door read open while you
    // faced it shut, and was never fired again: the review's finding 1.)
    BuildGame();
    ResetRun();
    g_fireMode = 3;
    levelfix::OnFrame();
    Ticks(1000);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(kSettleMs + 500);
    const bool firedOnce = g_calls.size() == 1;
    Ticks(kDoorCheckMs);
    const bool saidShut = Said("the laundry's street door still reads shut 2.5 s on (0 degrees as you see it, 87 here (the server's))") == 1;
    g_fireMode = 0;
    Ticks(kDoorAgainMs - kDoorCheckMs);
    const bool again = g_calls.size() == 2 && Said("[2 of 3 this life]") == 1;
    Ticks(kDoorCheckMs + 500);
    Check("L13", firedOnce && saidShut && again && Said("the laundry's street door turned 87 degrees as you see it, 87 here (the server's): open") == 1 &&
                     g_calls.size() == 2,
          "the server's model turned by the fire, yours not: shut as you see it 2.5 s on (said with both turns), fired again 5 s after the first, open "
          "once yours turned (%zu fires)",
          g_calls.size());

    // Your model found 3 s after the stretch is read (the client's part late after a load): the first search says where each stands; yours found
    // on a later one, said; read from then on.
    BuildGame();
    ResetRun();
    Put<uint32_t>(g.clientWorldPtr, 0);
    levelfix::OnFrame();
    Ticks(3000);
    const bool firstSaid = Said("in your view (the client's) its world's static models couldn't be read (0); looked for again every 2 s") == 1 &&
                           !levelfix::g_stretch.door.client.entity && levelfix::g_stretch.door.server.entity == g.serverModel;
    Put<uint32_t>(g.clientWorldPtr, g.clientWorld);
    ClientDoorAt(45.0f);
    Ticks(2500);
    Sense n = Look(ArenaReader(), levelfix::g_addr, levelfix::g_stretch, g.soldier);
    ClientDoorAt(0.0f);
    Check("L13", firstSaid && Said("the laundry's street door's model in your view (the client's) found (search") == 1 &&
                     levelfix::g_stretch.door.client.entity == g.clientModel && n.door.client.read && std::fabs(n.door.client.degrees - 45.0f) < 0.5f,
          "your model's world there 3 s after the stretch: the first search said so, a later one found it (said), its turn read from it (%.1f)",
          n.door.client.degrees);

    // Your model gone (its entity freed and put to another use, a new one in its place): said once, looked for again at once, found anew.
    BuildGame();
    ResetRun();
    levelfix::OnFrame();
    Ticks(1000);
    const bool both = levelfix::g_stretch.door.client.entity == g.clientModel && levelfix::g_stretch.door.server.entity == g.serverModel;
    uint32_t freshRows = 0;
    const uint32_t fresh = MakeModel(g.a.clientModelVt, g.clientMeatBus, g.doorData, g.modelData, g.modelData, nullptr, &freshRows);
    PutRows(freshRows, 30.0f, kDoorAt);
    Put<uint32_t>(g.clientModel, g.a.triggerVt);
    Put<uint32_t>(g.clientModelList + 4, fresh);
    Ticks(500);
    n = Look(ArenaReader(), levelfix::g_addr, levelfix::g_stretch, g.soldier);
    Check("L13", both && Said("the laundry's street door's model in your view isn't as found any more (gone): looked for again") == 1 &&
                     levelfix::g_stretch.door.client.entity == fresh && Said("in your view (the client's) found (search 2") == 1 && n.door.client.read &&
                     std::fabs(n.door.client.degrees - 30.0f) < 0.5f,
          "your model gone (freed, another in its place): said once, looked for again at once, the new one found and read (%.1f)", n.door.client.degrees);

    // Neither model found (the worlds' static models' lists empty): searched every 2 s, 30 times at most, said once at the end; the door fired once,
    // its turn said unread with why, never fired again.
    BuildGame();
    ResetRun();
    Put<uint32_t>(g.lists + 8 * (0x02B0 - 0x0200), 0);
    Put<uint32_t>(g.clientLists + 8 * (0x028F - 0x0200), 0);
    levelfix::OnFrame();
    Ticks(1000);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(70000);
    Check("L13", levelfix::g_finds == levelfix::kMostFinds && Said("the laundry's street door's models searched for 30 times") == 1 && g_calls.size() == 1 &&
                     Said("the laundry's street door's turn isn't read (its model here: not among its world's static models; in your view: not among its "
                          "world's static models): fired once this life, again only if it's read shut later") == 1,
          "neither model found: %d searches, said once at the end; the door fired once (%zu calls), its turn said unread with why", levelfix::g_finds,
          g_calls.size());

    // Both models found only after the first fire's check (its turn said unread then): read shut from then on: fired again.
    BuildGame();
    ResetRun();
    g_fireMode = 1;
    const uint32_t serverModelsList = Get<uint32_t>(g.lists + 8 * (0x02B0 - 0x0200));
    Put<uint32_t>(g.lists + 8 * (0x02B0 - 0x0200), 0);
    Put<uint32_t>(g.clientWorldPtr, 0);
    levelfix::OnFrame();
    Ticks(1000);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(kSettleMs + kDoorCheckMs + 500);
    const bool unread = g_calls.size() == 1 && Said("the laundry's street door's turn isn't read (its model here: not among its world's static models; in "
                                                    "your view: its world's static models couldn't be read)") == 1;
    Put<uint32_t>(g.lists + 8 * (0x02B0 - 0x0200), serverModelsList);
    Put<uint32_t>(g.clientWorldPtr, g.clientWorld);
    Ticks(6000);
    Check("L13", unread && g_calls.size() == 2 && Said("[2 of 3 this life]") == 1,
          "both models found only after the first fire's check (its turn said unread): read shut from then on, fired again (%zu fires)", g_calls.size());
}

void L14() {
    // The cellar listed with a bus that doesn't attach (from the street crossing on: its part out): the stretch read once, not again every walk (it
    // was 19 times in 5 s: the review's finding 2); a new cellar bus that attaches: read again, the cellar in.
    BuildGame();
    ResetRun();
    Put<uint32_t>(g.cellar.bus, 0);
    levelfix::OnFrame();
    Ticks(5000);
    const int once = levelfix::g_resolves;
    const bool out = levelfix::g_haveStretch && levelfix::g_stretch.ok && !levelfix::g_stretch.haveCellar;
    const uint32_t fresh = Alloc(0x40);
    Put<uint32_t>(fresh, g.a.busVt);
    Put<uint32_t>(fresh + kBusParent, g.meat.bus);
    Put<uint32_t>(fresh + kBusFlags, 1u << 29);
    Put<uint32_t>(fresh + kBusRefData, g.cellar.data);
    Put<uint32_t>(fresh + kBusInfo, g.cellar.info);
    Put<uint32_t>(g.cellar.entity + kSubBus, fresh);
    Ticks(1000);
    Check("L14", once == 1 && out && levelfix::g_resolves == 2 && levelfix::g_stretch.haveCellar && Said("the cellar's part is in now") == 1,
          "the cellar listed with a bus that doesn't attach: the stretch read %d time in 5 s; a new cellar bus: read again (%d), the cellar in", once,
          levelfix::g_resolves);
}

void L15() {
    // "levelfixes 1": the door alone. A trigger that stays on with the feet in it is said once and never fired; "levelfixes 2" set then: fired.
    BuildGame();
    ResetRun();
    levelfix::SetOn(true);
    levelfix::OnFrame();
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    Ticks(kSettleMs + 500);
    const bool door = g_calls.size() == 1 && g_calls[0].kind == 1;
    FeetIn(kCorridor);
    Ticks(6000);
    Check("L15", door && g_calls.size() == 1 && IsOn(kCorridor) && Said("stayed on 1.5 s after your feet were in it: left as the game has it") == 1,
          "levelfixes 1: the door fired; the corridor's trigger still on with the feet in it 6 s: never fired, said once (%zu calls)", g_calls.size());
    levelfix::SetOn(true, true);
    Ticks(200);
    Check("L15", g_calls.size() == 2 && g_calls[1].kind == 2 && Said("Level fix: on (weapon.txt levelfixes 2)") == 1, "levelfixes 2: fired then, said");
    // The server's thread ended with its level (no tick of it for 3 s): another thread's ticks are the server's from there, the stretch read anew, the
    // door fired on that thread; the old one's ticks then nothing.
    BuildGame();
    ResetRun();
    levelfix::OnFrame();
    Ticks(1000);
    for (int i = 0; i < kTriggers; ++i)
        SetOn(i, kRows[i].byStart);
    g_now += levelfix::kThreadGoneMs;
    DWORD id = 0;
    std::thread next([&id] {
        id = GetCurrentThreadId();
        for (unsigned long long t = 0; t < kSettleMs + 1000; t += 33) {
            g_now += 33;
            levelfix::GameTick(g.soldier);
        }
    });
    next.join();
    levelfix::OnFrame();
    const bool fired = g_calls.size() == 1 && g_calls[0].thread == id && Said("the game's server ticks on another thread now") == 1 && Said("a life on") == 2;
    Ticks(1000);
    Check("L15", fired && g_calls.size() == 1 && Said("a tick came on another thread") == 1,
          "the server's thread gone 3 s: another one's ticks taken for it, its life anew, the door fired there; the old one's then left alone");
}

void L12() {
    int bad = 0;
    std::string first;
    for (const std::string& line : g_log) {
        std::string lower = line;
        for (char& c : lower)
            c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
        if (lower.find("level fix") == std::string::npos)
            continue;
        if (lower.find("fail") != std::string::npos || lower.find("error") != std::string::npos || lower.find("exception") != std::string::npos) {
            if (!bad)
                first = line;
            ++bad;
        }
    }
    Check("L12", bad == 0, "the level fixes' %zu lines: none with the self-test's words for a failure (fail, error, exception)%s%s", g_log.size(),
          bad ? ": " : "", first.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    std::string folder = "build";
    bool lines = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "log") == 0)
            g_showLog = true;
        else if (std::strcmp(argv[i], "lines") == 0)
            lines = true;
        else
            folder = argv[i];
    }
    g_arena = static_cast<uint8_t*>(VirtualAlloc(nullptr, kArena, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    g_base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_arena));
    if (!g_arena) {
        std::printf("no memory for the made-up game\n");
        return 1;
    }
    L1();
    L2(folder);
    L2Update(folder);
    L3();
    L4();
    L5();
    L6();
    L7();
    L8();
    L9();
    L10();
    L11();
    L13();
    L14();
    L15();
    L12();
    if (lines)
        for (const std::string& line : g_log)
            std::printf("     | %s\n", line.c_str());
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
