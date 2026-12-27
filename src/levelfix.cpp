// The level fixes at run time (levelfixrun.h; the rules and the reading in levelfix.h). The server's thread: pickups.cpp's interaction hook calls
// GameTick for the player's soldier after the game's own update; the sub-levels are walked every kWalkMs, the stretch resolved when its buses are new,
// the door's two models (the server's and the client's) looked for among the worlds' static models till found, each tick looked at and decided, and
// the game's own call made there (at most one a tick), as the game's own triggers fire on that thread (the client's model is only read from it). The
// render thread: the proofs once, and what the server's thread noted said in the log (it only formats its lines; the log's file is written here).
// Every address is a VA in bf3_mem.exe (bf3.exe 1.6.0.0, not relocated) or, in the 2026-12-10 update, its own (gamebuild1210_levelfix.h); they're all
// in one table (g_addr, g_table: set once, before the proofs), so tools/levelfixtest.cpp can point them at memory and functions of its own.

#include "levelfixrun.h"

#include <windows.h>

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "camera.h"
#include "gamebuild.h"
#include "levelfix.h"
#include "log.h"
#include "togetherpolicy.h"

namespace levelfix {
namespace {

// Every read of the game's memory: guarded (camera::SafeRead), never the first 64 KB.
struct GameReader {
    bool operator()(uint32_t address, void* out, size_t size) const {
        return address >= 0x10000 && address <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(address, out, size);
    }
};

Addr g_addr;                   // the game's (the test's own in tools/levelfixtest.cpp)
Table g_table = GameTable();
bool g_anyBase = false;        // the test: its memory isn't the game's image at 0x400000

constexpr unsigned long long kWalkMs = 250;      // the sub-levels walked
constexpr unsigned long long kRetryMs = 1000;    // a stretch not as read, read again
constexpr unsigned long long kAbsentMs = 2000;   // no stretch this long (a load): its life forgotten
constexpr unsigned long long kFindMs = 2000;     // the door's models looked for again while either isn't found (or is gone)
constexpr int kMostFinds = 30;                   // ... at most this many searches a stretch (a minute of them)

constexpr unsigned long long kThreadGoneMs = 3000; // the server's thread not ticking this long: ended with its level, the next one to tick is it

std::atomic<bool> g_on{kOnByDefault}, g_ready{false}, g_dead{false};
std::atomic<bool> g_triggers{false};  // the stretch's triggers fired too (levelfixes 2)
std::atomic<int> g_proved{0};  // 0 not looked at, 1 as read, -1 not
std::atomic<DWORD> g_thread{0};
std::atomic<bool> g_ticking{false};   // a tick under way: all of the server's thread's own below is under it
unsigned long long g_tickAt = 0;      // ... that thread's last
std::atomic<DWORD> g_otherThread{0};  // the first tick on another thread (the notes have one writer: the render thread says it)
bool g_saidOn = kOnByDefault, g_saidTriggers = false, g_saidOther = false;  // (the render thread's: the last said)

// ---- The notes: the server's thread formats them, the render thread writes them to the log ----
constexpr int kRing = 32, kText = 768;
struct NoteSlot {
    std::atomic<uint32_t> seq{0};  // 2n+1 while note n is written, 2n+2 once it is
    char text[kText];
};
NoteSlot g_notes[kRing];
std::atomic<uint32_t> g_written{0};
uint32_t g_said = 0;           // (the render thread's)

void Say(const char* format, ...) {
    const uint32_t n = g_written.load(std::memory_order_relaxed);
    NoteSlot& s = g_notes[n % kRing];
    s.seq.store(2 * n + 1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);
    va_list args;
    va_start(args, format);
    std::vsnprintf(s.text, sizeof(s.text), format, args);
    va_end(args);
    std::atomic_thread_fence(std::memory_order_release);
    s.seq.store(2 * n + 2, std::memory_order_release);
    g_written.store(n + 1, std::memory_order_release);
}

// ---- The server's thread's own ----
Walk g_walk;          // (filled in place: about 4 KB, kept off the game's stack)
Stretch g_stretch;
bool g_haveStretch = false, g_lost = false;
struct Seen {
    uint32_t entity = 0, bus = 0;
};
Seen g_seen[3];       // MeatMarket's, BridgeFight's and the cellar's sub-level entities and buses as the walk had them when the stretch was last read
unsigned long long g_walkAt = 0, g_resolveAt = 0, g_absentSince = 0, g_findAt = 0;
int g_resolves = 0, g_finds = 0;  // the stretch read (in all), the door's models looked for (this stretch)
bool g_saidFindsOut = false, g_saidGone[2] = {};
Life g_life;
uint32_t g_saidMeat = 0, g_saidBridge = 0;     // the stretch last said (its buses)
Why g_saidWhy = Why::kNone;
const char* g_saidWhose = "";
bool g_saidNetSend = false, g_saidCellar = false;

// ---- The game's calls, each guarded: 0 made, else the fault's code ----
using FireFn = void(__stdcall*)(uint32_t bus, uint32_t source, uint32_t id);  // 0x00548EE0: ret 0Ch
using TriggerFireFn = void(__fastcall*)(void* trigger, void* edx, void* event); // 0x00A313C0: thiscall, ret 4
struct GameEvent {  // an EntityEvent as 0x00548EE0 builds one on its stack: its vtable, its id, the bus the dispatch puts in for its time
    uint32_t vtable, id, bus;
};

DWORD FireGuarded(uint32_t function, uint32_t bus, uint32_t source, uint32_t id) {
    DWORD code = 0;
    __try {
        reinterpret_cast<FireFn>(static_cast<uintptr_t>(function))(bus, source, id);
    } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return code ? code : 1;
    }
    return 0;
}
DWORD TriggerFireGuarded(uint32_t function, uint32_t trigger, GameEvent* event) {
    DWORD code = 0;
    __try {
        reinterpret_cast<TriggerFireFn>(static_cast<uintptr_t>(function))(reinterpret_cast<void*>(static_cast<uintptr_t>(trigger)), nullptr, event);
    } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return code ? code : 1;
    }
    return 0;
}

const char* OnOff(bool on) {
    return on ? "on" : "off";
}

// A trigger's state for a line ("on, its update 5, 0 inside, near 5").
void TriggerState(const TriggerNow& t, char* text, size_t size) {
    if (!t.read) {
        std::snprintf(text, size, "not read");
        return;
    }
    char inside[48];
    if (t.inside < 0)
        std::snprintf(inside, sizeof(inside), "its inside list not readable");
    else
        std::snprintf(inside, sizeof(inside), "%d inside%s", t.inside, t.insideHasYou ? " (you among them)" : "");
    std::snprintf(text, size, "%s, its update %u, %s, near %u%s", OnOff(t.on), t.update, inside, t.nearFar, t.feetInside ? ", your feet in it" : "");
}

void LinkWords(const Link& l, char* text, size_t size) {
    if (l.tagged)
        std::snprintf(text, size, "its descriptor tagged (%08X), %s; parent %08X, reference %08X (%s)", l.link, l.bridgeOk ? "its own" : "not its own",
                      l.parent, l.refData, l.parentOk ? "as MeatMarket's" : "not as MeatMarket's");
    else if (l.bridge)
        std::snprintf(text, size, "a bridge %08X (bus %08X, descriptor %08X: %s); parent %08X, reference %08X (%s)", l.link, l.bridgeBus,
                      l.bridgeDescriptor, l.bridgeOk ? "its own" : "not its own", l.parent, l.refData,
                      l.parentOk ? "as MeatMarket's" : "not as MeatMarket's");
    else
        std::snprintf(text, size, "no bridge (%08X); parent %08X, reference %08X (%s)", l.link, l.parent, l.refData,
                      l.parentOk ? "as MeatMarket's" : "not as MeatMarket's");
}

// The door as read ("87 degrees as you see it, 87 here (the server's)").
void DoorWords(const DoorNow& d, char* text, size_t size) {
    if (d.client.read && d.server.read)
        std::snprintf(text, size, "%.0f degrees as you see it, %.0f here (the server's)", d.client.degrees, d.server.degrees);
    else if (d.client.read)
        std::snprintf(text, size, "%.0f degrees as you see it (the server's model not read)", d.client.degrees);
    else if (d.server.read)
        std::snprintf(text, size, "%.0f degrees here (the server's; yours not read)", d.server.degrees);
    else
        std::snprintf(text, size, "not read");
}
// Why a model isn't read: not found (how the search ended), gone since, or its rows not the door's pose.
const char* PartWhy(const Model& m, Seek seek, const PartNow& now) {
    if (!m.entity)
        return SeekWords(seek);
    return !now.same ? "gone since it was found" : !now.read ? "its rows not the door's pose" : "read";
}

void SayResolve(const Stretch& s) {
    const bool sameBuses = s.meat.bus == g_saidMeat && s.bridge.bus == g_saidBridge;
    if (!s.ok) {
        if (sameBuses && s.why == g_saidWhy && s.whose == g_saidWhose)
            return;
        g_saidMeat = s.meat.bus, g_saidBridge = s.bridge.bus, g_saidWhy = s.why, g_saidWhose = s.whose;
        Say("Level fix: Operation Swordbreaker's laundry stretch: %s: %s: the street door is left as the game has it (read again every second)",
             s.whose, WhyWords(s.why));
        return;
    }
    if (sameBuses && g_saidWhy == Why::kNone && g_saidCellar == s.haveCellar)
        return;
    const bool again = sameBuses && g_saidWhy == Why::kNone;
    g_saidMeat = s.meat.bus, g_saidBridge = s.bridge.bus, g_saidWhy = Why::kNone, g_saidWhose = "", g_saidCellar = s.haveCellar;
    if (again) {
        Say("Level fix: the cellar's part is %s now", s.haveCellar ? "in" : "out");
        return;
    }
    char found[256] = "";
    int at = 0;
    for (int i = 0; i < kTriggers && at >= 0 && at < static_cast<int>(sizeof(found)); ++i)
        if (s.trig[i].found)
            at += std::snprintf(found + at, sizeof(found) - static_cast<size_t>(at), "%s%s%s", at ? ", " : "", kRows[i].guid,
                                s.trig[i].resetOnEnable ? "" : " (ResetOnEnable off)");
    Say("Level fix: Operation Swordbreaker's laundry stretch read: MeatMarket's bus %08X, BridgeFight's %08X, the cellar's %s; the door's OpenDoor is "
         "MeatMarket's connection #%d (%08X: BridgeFight's reference %08X to the DoorOpen sequence %08X, its server entity %08X); its hub and the door's "
         "reference %s; %d of the stretch's %d triggers as the level has them: %s",
         s.meat.bus, s.bridge.bus, s.haveCellar ? "in" : "not in", s.openDoorIndex, s.openDoorConn, s.bridge.data, s.doorOpenData, s.doorOpenEntity,
         s.door.found ? "as the level has them (the door's turn is read from its models)" : WhyWords(s.door.why), s.found, kTriggers,
         at ? found : "none");
    for (int i = 0; i < kTriggers; ++i)
        if (!s.trig[i].found)
            Say("Level fix: the bridge fight's trigger %s (%s): %s: left as the game has it", kRows[i].guid, kRows[i].what, WhyWords(s.trig[i].why));
    char bridge[200], cellar[200] = "not in";
    LinkWords(s.bridgeLink, bridge, sizeof(bridge));
    if (s.haveCellar)
        LinkWords(s.cellarLink, cellar, sizeof(cellar));
    Say("Level fix: the sub-worlds' links up to MeatMarket (the way the corridor's OpenDoor goes): BridgeFight's %s; the cellar's %s", bridge, cellar);
}

void WalkAndResolve(const GameReader& read, unsigned long long now) {
    WalkSubLevelsInto(read, g_addr, g_walk);
    const SubLevel* meat = Named(g_walk, kMeatMarket);
    const SubLevel* bridge = Named(g_walk, kBridgeFight);
    const SubLevel* cellar = Named(g_walk, kCellar);
    if (!meat || !bridge) {
        if (!g_absentSince)
            g_absentSince = now ? now : 1;
        if (g_haveStretch)
            g_haveStretch = false;
        if (g_life.live && now - g_absentSince >= kAbsentMs)
            g_life = Life{};
        return;
    }
    g_absentSince = 0;
    // Read again once the walk has the three sub-levels otherwise than when the stretch was last read (each one's entity and bus as listed,
    // attached or not: a cellar listed whose bus doesn't attach, from the street crossing on, is no reason to read it all again every walk).
    const Seen seen[3] = {{meat->entity, meat->bus}, {bridge->entity, bridge->bus}, {cellar ? cellar->entity : 0u, cellar ? cellar->bus : 0u}};
    bool same = g_haveStretch && !g_lost;
    for (int i = 0; i < 3 && same; ++i)
        same = g_seen[i].entity == seen[i].entity && g_seen[i].bus == seen[i].bus;
    if (same && (g_stretch.ok || now - g_resolveAt < kRetryMs))
        return;
    ResolveInto(read, g_addr, g_walk, g_stretch);
    ++g_resolves;
    for (int i = 0; i < 3; ++i)
        g_seen[i] = seen[i];
    g_resolveAt = now;
    g_haveStretch = true;
    g_lost = false;
    g_findAt = 0, g_finds = 0, g_saidFindsOut = false, g_saidGone[0] = g_saidGone[1] = false;  // (its door's models looked for at once)
    SayResolve(g_stretch);
}

// The door's models looked for where not found (FindDoor): at once for a stretch newly read or a model gone, then every kFindMs, kMostFinds a
// stretch. The first search's outcome said, then each model as it's found.
void FindParts(const GameReader& read, unsigned long long now) {
    Door& d = g_stretch.door;
    if (!g_haveStretch || !g_stretch.ok || !d.found || (d.server.entity && d.client.entity))
        return;
    if (g_finds >= kMostFinds) {
        if (!g_saidFindsOut) {
            g_saidFindsOut = true;
            Say("Level fix: the laundry's street door's models searched for %d times: here (the server's) %s, in your view (the client's) %s; its turn is "
                 "read from %s",
                 kMostFinds, d.server.entity ? "found" : SeekWords(d.serverSeek), d.client.entity ? "found" : SeekWords(d.clientSeek),
                 d.server.entity ? "the server's alone" : d.client.entity ? "yours alone" : "neither (the door is fired once a life, not again)");
        }
        return;
    }
    if (g_findAt && now - g_findAt < kFindMs)
        return;
    g_findAt = now ? now : 1;
    const bool hadServer = d.server.entity != 0, hadClient = d.client.entity != 0;
    FindDoor(read, g_addr, g_stretch);
    if (++g_finds == 1) {
        Say("Level fix: the laundry's street door itself: its model here (the server's, its collision) %s (%d static models looked at), in your view "
             "(the client's) %s (%d); %s",
             d.server.entity ? "found" : SeekWords(d.serverSeek), d.serverLooked, d.client.entity ? "found" : SeekWords(d.clientSeek), d.clientLooked,
             d.server.entity && d.client.entity ? "its turn is read from both" : "looked for again every 2 s");
        return;
    }
    if (!hadServer && d.server.entity)
        Say("Level fix: the laundry's street door's model here (the server's) found (search %d, %d static models looked at): its turn read from it",
             g_finds, d.serverLooked);
    if (!hadClient && d.client.entity)
        Say("Level fix: the laundry's street door's model in your view (the client's) found (search %d, %d static models looked at): its turn read "
             "from it",
             g_finds, d.clientLooked);
}
// A model found and gone since (freed: a load's, a part streamed out): let go of, looked for again at once.
void Gone(bool client) {
    Door& d = g_stretch.door;
    (client ? d.client : d.server) = Model{};
    (client ? d.clientSeek : d.serverSeek) = Seek::kGone;
    g_findAt = 0;
    if (!g_saidGone[client ? 1 : 0]) {
        g_saidGone[client ? 1 : 0] = true;
        Say("Level fix: the laundry's street door's model %s isn't as found any more (gone): looked for again", client ? "in your view" : "here");
    }
}

void SayNotes(const Step& step, const Sense& s) {
    for (int i = 0; i < step.notes; ++i) {
        const int t = step.noteTrigger[i];
        switch (step.note[i]) {
        case Note::kLife:
            Say("Level fix: a life on Swordbreaker's laundry stretch (MeatMarket's bus %08X, BridgeFight's %08X, your soldier %08X): the street door is "
                 "kept open from the fist fight's end, the stretch's triggers watched",
                 s.meatBus, s.bridgeBus, s.soldier);
            break;
        case Note::kStarted: {
            char line[kText];
            int at = std::snprintf(line, sizeof(line), "Level fix: the fist fight is over (the bridge fight's triggers on); you at (%.2f, %.2f, %.2f); "
                                                       "its triggers as the game has them:",
                                   s.player[0], s.player[1], s.player[2]);
            for (int k = 0; k < kTriggers && at >= 0 && at < static_cast<int>(sizeof(line)); ++k) {
                char state[128];
                TriggerState(s.trig[k], state, sizeof(state));
                at += std::snprintf(line + at, sizeof(line) - static_cast<size_t>(at), " %s %s;", kRows[k].guid, state);
            }
            Say("%s", line);
            break;
        }
        case Note::kDoorAlreadyOpen: {
            char door[128];
            DoorWords(s.door, door, sizeof(door));
            Say("Level fix: the laundry's street door reads open already (%s): left as it is, watched", door);
            break;
        }
        case Note::kDoorOpen: {
            char door[128];
            DoorWords(s.door, door, sizeof(door));
            Say("Level fix: the laundry's street door turned %s: open", door);
            break;
        }
        case Note::kDoorShut: {
            char door[128];
            DoorWords(s.door, door, sizeof(door));
            Say("Level fix: the laundry's street door still reads shut %.1f s on (%s): fired again %.1f s after the last if it stays so",
                 static_cast<double>(kDoorCheckMs) / 1000.0, door, static_cast<double>(kDoorAgainMs) / 1000.0);
            break;
        }
        case Note::kDoorUnread: {
            const Door& d = g_stretch.door;
            if (d.found)
                Say("Level fix: the laundry's street door's turn isn't read (its model here: %s; in your view: %s): fired once this life, again only "
                     "if it's read shut later",
                     PartWhy(d.server, d.serverSeek, s.door.server), PartWhy(d.client, d.clientSeek, s.door.client));
            else
                Say("Level fix: the laundry's street door's turn isn't read (%s): fired once this life, not again", WhyWords(d.why));
            break;
        }
        case Note::kGaveUp: {
            char door[128];
            DoorWords(s.door, door, sizeof(door));
            Say("Level fix: the laundry's street door still reads shut after %d fires (%s): left as it is this life", kDoorMost, door);
            break;
        }
        case Note::kFiredItself:
            Say("Level fix: the bridge fight's trigger %s fired by itself (the game's own way): nothing done", TriggerName(t));
            break;
        case Note::kStuck:
            Say("Level fix: the bridge fight's trigger %s (%s) stayed on %.1f s after your feet were in it: left as the game has it (weapon.txt levelfixes 2 "
                 "fires it)",
                 TriggerName(t), t >= 0 && t < kTriggers ? kRows[t].what : "?", static_cast<double>(kStuckMs) / 1000.0);
            break;
        case Note::kCrossed:
            Say("Level fix: the street is crossed (%s fired): the door is left to the game from here on (it shuts it as the cellar part leaves)",
                 TriggerName(kCrossing));
            break;
        }
    }
}

void Make(const Step& step, const Sense& s, const GameReader& read, unsigned long long now) {
    if (step.act == Act::kOpenDoor) {
        char state[160];
        if (step.doorRead) {
            char door[128];
            DoorWords(s.door, door, sizeof(door));
            std::snprintf(state, sizeof(state), "reads shut (%s)", door);
        } else {
            std::snprintf(state, sizeof(state), "its turn not read");
        }
        const DWORD code = FireGuarded(g_addr.fire, g_stretch.meat.bus, g_stretch.bridge.data, kOpenDoor);
        if (code) {
            g_dead.store(true, std::memory_order_relaxed);
            Say("Level fix: the game's event fire faulted (%08X) opening the laundry's street door: the level fixes are off for this session", code);
            return;
        }
        Say("Level fix: the fist fight is over and the laundry's street door %s: opened the game's own way (MeatMarket's connection #%d, BridgeFight's "
             "OpenDoor as the corridor sends it, %.1f s after the fight's end) [%d of %d this life]",
             state, g_stretch.openDoorIndex, static_cast<double>(now - g_life.startedAt) / 1000.0, step.doorFire, kDoorMost);
        return;
    }
    if (step.act != Act::kFireTrigger || step.trigger < 0 || step.trigger >= kTriggers)
        return;
    const Trigger& t = g_stretch.trig[step.trigger];
    const TriggerNow& now0 = s.trig[step.trigger];
    uint8_t enabled = 0;
    if (!t.found || !read(t.entity + kEnabledByte, &enabled, 1) || !(enabled & 1))
        return;  // (off since the look: the game's own fire came after all)
    char state[160];
    TriggerState(now0, state, sizeof(state));
    GameEvent event{g_addr.eventVt, kOnEnter, 0};
    const DWORD code = TriggerFireGuarded(g_addr.triggerFire, t.entity, &event);
    if (code) {
        g_dead.store(true, std::memory_order_relaxed);
        Say("Level fix: the game's trigger fire faulted (%08X) on %s: the level fixes are off for this session", code, kRows[step.trigger].guid);
        return;
    }
    Say("Level fix: the bridge fight's trigger %s (%s) stayed on %.1f s after your feet were in it: fired the game's own way (its run-once off, its "
         "OnEnter out through its bus) [it was %s; ResetOnEnable %s]",
         kRows[step.trigger].guid, kRows[step.trigger].what, static_cast<double>(kStuckMs) / 1000.0, state, t.resetOnEnable ? "on" : "off");
}

}  // namespace

void SetOn(bool on, bool triggers) {
    g_triggers.store(on && triggers, std::memory_order_relaxed);
    g_on.store(on, std::memory_order_relaxed);
}
bool On() {
    return g_on.load(std::memory_order_relaxed);
}
bool Wanted() {
    return g_on.load(std::memory_order_relaxed) && g_proved.load(std::memory_order_relaxed) == 1 && !g_dead.load(std::memory_order_relaxed);
}

void GameTick(uint32_t soldier) {
    if (!g_ready.load(std::memory_order_acquire) || g_dead.load(std::memory_order_relaxed) || !soldier)
        return;
    if (g_ticking.exchange(true, std::memory_order_acquire))
        return;  // (another thread's tick under way)
    const struct Done {
        ~Done() { g_ticking.store(false, std::memory_order_release); }
    } done;
    const DWORD me = GetCurrentThreadId();
    const unsigned long long now = GetTickCount64();
    if (const DWORD first = g_thread.load(std::memory_order_relaxed); first != me) {
        if (first && now - g_tickAt < kThreadGoneMs) {
            DWORD none = 0;
            g_otherThread.compare_exchange_strong(none, me, std::memory_order_relaxed);  // (said by the render thread)
            return;
        }
        g_thread.store(me, std::memory_order_relaxed);
        if (first) {  // (another level's server on a thread of its own: everything read anew)
            g_life = Life{};
            g_haveStretch = g_lost = false;
            g_walkAt = g_absentSince = 0;
            Say("Level fix: the game's server ticks on another thread now (%lu; %lu hasn't for %.1f s): gone on with there", me, first,
                static_cast<double>(now - g_tickAt) / 1000.0);
        }
    }
    g_tickAt = now;
    const GameReader read;
    if (!g_walkAt || now - g_walkAt >= kWalkMs) {
        g_walkAt = now;
        WalkAndResolve(read, now);
    }
    FindParts(read, now);
    Sense s;
    if (g_haveStretch && g_stretch.ok) {
        s = Look(read, g_addr, g_stretch, soldier);
        if (!s.stretch)
            g_lost = true;
        // A model found and since gone (its entity freed or put to another use): looked for again.
        if (s.stretch && g_stretch.door.server.entity && !s.door.server.same)
            Gone(false);
        if (s.stretch && g_stretch.door.client.entity && !s.door.client.same)
            Gone(true);
    }
    // The dispatch sends the door's connection to the client through the game's own networked send: its pointer as the game sets it, or no call.
    uint32_t send = 0;
    s.calls = read(g_addr.netSendPointer, &send, 4) && send == g_addr.netSend;
    if (s.stretch && !s.calls && !g_saidNetSend) {
        g_saidNetSend = true;
        Say("Level fix: the game's networked event send isn't its own (%08X, not %08X): nothing of the game's is called", send, g_addr.netSend);
    }
    s.triggers = g_triggers.load(std::memory_order_relaxed);
    const Step step = Decide(g_life, s, now);
    SayNotes(step, s);
    Make(step, s, read, now);
}

void OnFrame() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kCampaignFixes))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    // (Nothing looked at while it's off, nor before the mod knows which bf3.exe it's in.)
    if (g_proved.load(std::memory_order_relaxed) == 0 && g_on.load(std::memory_order_relaxed) && gamebuild::Known()) {
        if (!g_anyBase && gamebuild::Current() == gamebuild::kUpdate1210)
            g_addr = u1210::GameAddr(), g_table = u1210::GameTable();
        const uint32_t base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
        if (!g_anyBase && base != 0x00400000u) {
            g_proved.store(-1, std::memory_order_relaxed);
            Log("Level fix: the game's image isn't at 0x400000 (%08X): the level fixes are off for this session", base);
        } else {
            const Proofs p = Prove(GameReader(), g_addr, g_table);
            g_proved.store(p.ok ? 1 : -1, std::memory_order_relaxed);
            if (p.ok)
                Log("Level fix: the game's code is as read (its event fire and the bus's dispatch, the sequence's start, the area trigger's fire and its "
                    "run-once, the static models' rows and the worlds that keep them: %d pieces of code, %d slots, %d types): Operation Swordbreaker's "
                    "laundry street door is kept open from the fist fight's end (weapon.txt levelfixes 1, or no line), and with levelfixes 2 the stretch's triggers "
                    "fired if the game's don't",
                    g_table.codes, g_table.slotRows, g_table.nameRows);
            else
                Log("Level fix: %s isn't as this bf3.exe has it: the level fixes are off for this session (the game as it is)", p.why);
        }
    }
    const bool on = g_on.load(std::memory_order_relaxed);
    const bool triggers = g_triggers.load(std::memory_order_relaxed);
    if (on != g_saidOn || (on && triggers != g_saidTriggers)) {
        g_saidOn = on, g_saidTriggers = triggers;
        Log(!on        ? "Level fix: off (weapon.txt levelfixes 0): the game's doors and triggers as they are"
            : triggers ? "Level fix: on (weapon.txt levelfixes 2): the laundry's street door, and the bridge fight's triggers that stay on fired"
                       : "Level fix: on (weapon.txt levelfixes 1, or no line): the laundry's street door alone");
    }
    if (const DWORD other = g_otherThread.load(std::memory_order_relaxed); other && !g_saidOther) {
        g_saidOther = true;
        Log("Level fix: a tick came on another thread (%lu, the server's is %lu): nothing done on it", other, g_thread.load(std::memory_order_relaxed));
    }
    g_ready.store(on && g_proved.load(std::memory_order_relaxed) == 1 && !g_dead.load(std::memory_order_relaxed), std::memory_order_release);
    // What the server's thread noted, in order.
    const uint32_t written = g_written.load(std::memory_order_acquire);
    if (written - g_said > static_cast<uint32_t>(kRing)) {
        Log("Level fix: %u notes came too fast for the log", written - g_said - kRing);
        g_said = written - kRing;
    }
    for (; g_said != written; ++g_said) {
        NoteSlot& slot = g_notes[g_said % kRing];
        const uint32_t before = slot.seq.load(std::memory_order_acquire);
        char text[kText];
        std::memcpy(text, slot.text, sizeof(text));
        std::atomic_thread_fence(std::memory_order_acquire);
        if (before != 2 * g_said + 2 || slot.seq.load(std::memory_order_relaxed) != before)
            continue;  // (written over meanwhile)
        text[kText - 1] = 0;
        Log("%s", text);
    }
}

}  // namespace levelfix
