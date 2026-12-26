#pragma once
// Whether a menu of the game's is up: the main menu's pages, the mission list, the pause menu, its options and "are you sure" boxes, a death's screen.
//
//   menustate::Up()      one is up now
//   menustate::Paused()  ... over a level that stands still (the pause menu and all that opens from it)
//
// Any thread, no lock, cheap. Both false once nothing has looked for 0.25 s (no frames: a stall, the mod's loop gone). menustate.cpp looks once a frame.
//
// How it is told. The game has one word for "the pointer is the interface's", in its mouse device, and reads it itself: a mouse move with the word at 0 is
// a look, and the pointer is put back to the window's middle (its window procedure's WM_MOUSEMOVE); at 1 the pointer is left where the player moves it, or
// no row could be picked with the mouse. The word is set by one setter (the original build's 00FC2650, the 2026-12-10 update's 00CE0790), and the device
// is reached with no address of either build: the game keeps it in its window's own extra bytes (SetWindowLong(window, 0, device) as it takes the window),
// where its window procedure finds it. Device +5Ch the window (checked), +71h the word. Read in both builds' code (original,
// update): the window procedure 00FD2040, 00CF0FE0; its test of the word 00FD236F, 00CF130F; the device put into the window 00FD44E7, 00CF3497. Not yet seen
// in the running game: every change is a line of the log.
//
// The word alone isn't enough to take the sticks from the player: with his soldier there, something else must say that the level stands still (both eyes'
// pictures from the game's blur, or the gun and hands drawn bit for bit the same for a quarter of a second) or that Escape was just pressed. Without the word
// (never read, or never yet seen at 1 this launch) the same signs are asked to agree with each other, more strictly, and never in a seat, a scene or a
// quick-time event. And a word that stays at 1 while the level plainly runs (a second of it with no sign, or a second of the gun moving behind the "menu")
// isn't believed over a level again till it has been 0: one odd sign never keeps the sticks from the player for good.
// A loading screen is no menu, nor a film (filmrun.h: the stick's click is its skip). A load is told by the game's client world (ground.h LevelThere): it is
// gone for all of one, 1.6 to 21 s in the 802 loads of the mod's logs of 2026-12-16 to 22, the first from the flat main menu among them, and the soldier
// came 0.6 to 2.3 s after the next one, while the main menu has one of its own for as long as it shows. In a level, also by no picture drawn for a moment.
//
// Pure but for the four words at the end: tools/menunavtest.cpp runs Judge.

#include <windows.h>

#include <atomic>
#include <cstdint>

namespace menustate {

constexpr int kDeviceWindow = 0x5C, kDevicePointer = 0x71;

constexpr unsigned long long kOnMs = 100;         // the signs hold this long before a menu is up (never one odd frame's)
constexpr unsigned long long kOffMs = 60;         // ... and are gone this long before it isn't (never one odd frame's either); the word at 0 ends it at once
constexpr unsigned long long kEscapeMs = 2000;    // Escape this recently: a sign of the pause menu
constexpr unsigned long long kLoadMs = 300;       // no picture this long with no soldier: a loading screen
constexpr unsigned long long kNoSoldierMs = 1000; // without the word: no soldier but pictures this long, for a menu
constexpr unsigned long long kWorldMs = 2500;     // a new world this long with no soldier: the main menu's, no level about to begin
constexpr unsigned long long kRunsMs = 1000;      // the level seen running this long with the word at 1: the word not believed over it
constexpr unsigned long long kStaleMs = 250;

struct In {
    unsigned long long nowMs = 0;
    bool on = true;            // weapon.txt "menustate"
    bool front = false;        // the game's window in front
    bool wordRead = false;     // the game's word read this frame
    bool word = false;         // ... 1: the pointer is the interface's
    bool soldier = false;      // the player's soldier there
    int pictures = 0;          // finished pictures the frame before put onto the window (-1: not counted, the view flat)
    bool blurred = false;      // both came from the game's blur
    bool still = false;        // the gun and hands bit for bit the same for a quarter of a second
    bool moving = false;       // ... drawn and not the same just now
    int world = -1;            // the game's client world there: 1, 0 none (a load), -1 not known
    bool escape = false;       // Escape down now (the mod's or the keyboard's)
    bool film = false;         // a film plays: never a menu
    bool busy = false;         // a seat, a scripted scene, a quick-time event: only the word can say a menu is up there
};

enum class By : uint8_t { kNone, kWord, kSigns };

struct State {
    bool up = false, paused = false;
    By by = By::kNone;                  // what says so
    bool wordSeen = false;              // the word at 1 seen this launch: from then on it alone can say a menu is up
    unsigned long long since = 0;       // the signs together since (0: not)
    unsigned long long lost = 0;        // up, the signs gone since (0: not)
    unsigned long long escapeAt = 0;
    unsigned long long noPictureSince = 0, noSoldierSince = 0;
    unsigned long long oddSince = 0;    // the word at 1 with a level running on (0: not)
    bool oddSaid = false;
    unsigned long long runsSince = 0;   // the level running behind a "menu" of the word's since (0: not)
    bool distrust = false;              // the word stood at 1 over a level that ran: not believed over one till it has been 0
    bool worldSeen = false;             // a client world read this launch
    unsigned long long worldSince = 0;  // ... this one there since (0: none)
    unsigned long long wordAt = 0;      // the word last seen at 1 with the player's soldier there
    bool againstSaid = false;
};

struct Out {
    bool changed = false;  // up or paused changed this frame
    bool odd = false;      // the word has been at 1 for a second with the level running on: said once a launch
    bool against = false;  // a pause menu by every other sign with the word at 0 all along: taken as one, said once a launch
    bool runs = false;     // a menu ended because the level runs behind it, the word still at 1
};

inline bool Loading(const State& s, const In& in) {
    if (in.soldier)
        return false;
    if (s.worldSeen && in.world >= 0 && (!s.worldSince || in.nowMs - s.worldSince < kWorldMs))
        return true;
    return s.noPictureSince && in.nowMs - s.noPictureSince >= kLoadMs;
}

inline Out Judge(State& s, const In& in) {
    Out o;
    if (in.escape)
        s.escapeAt = in.nowMs;
    s.noSoldierSince = in.soldier ? 0 : s.noSoldierSince ? s.noSoldierSince : in.nowMs;
    s.noPictureSince = in.pictures != 0 ? 0 : s.noPictureSince ? s.noPictureSince : in.nowMs;
    const bool world = in.soldier || in.world == 1;
    s.worldSeen |= in.world == 1;
    s.worldSince = !world ? 0 : s.worldSince ? s.worldSince : in.nowMs;
    if (in.wordRead && in.word) {
        s.wordSeen = true;
        if (in.soldier)
            s.wordAt = in.nowMs;
    } else if (in.wordRead) {
        s.distrust = false;
    }
    // (Behind a menu of the word's the gun moving on with no sign of a pause for kRunsMs: the level runs.)
    const bool runs = s.up && s.by == By::kWord && in.soldier && in.moving && !in.still && !in.blurred;
    s.runsSince = !runs ? 0 : s.runsSince ? s.runsSince : in.nowMs;
    if (!s.distrust && s.runsSince && in.nowMs - s.runsSince >= kRunsMs)
        s.distrust = o.runs = true;
    const bool escaped = s.escapeAt && in.nowMs - s.escapeAt < kEscapeMs;
    const bool byWord = in.wordRead && s.wordSeen && !(s.distrust && in.soldier);
    bool now = false, against = false;
    if (in.on && in.front && !in.film) {
        if (byWord && in.word) {
            now = in.soldier ? (s.up && s.paused) || in.blurred || in.still || escaped : !Loading(s, in);
        } else if (byWord) {
            // (The word at 0. The pause menu never sets it after all: every other sign at once, Escape with them, and the word not at 1 lately.)
            now = in.soldier && !in.busy && in.blurred && in.still && (escaped || (s.up && s.by == By::kSigns)) &&
                  (!s.wordAt || in.nowMs - s.wordAt >= 2 * kEscapeMs);
            against = now;
        } else if (!in.busy) {
            now = in.soldier ? in.blurred && (in.still || escaped || (s.up && s.paused))
                             : in.pictures != 0 && in.nowMs - s.noSoldierSince >= kNoSoldierMs && !Loading(s, in) && (in.pictures > 0 || s.worldSeen);
            // (The flat view counts no picture: there a menu without the word asks for the world, or a load would be one.)
        }
    }
    // The word at 1 with nothing else to say so: a level running on. Not taken as a menu; said once.
    const bool odd = in.on && in.front && !in.film && byWord && in.word && in.soldier && !now;
    s.oddSince = !odd ? 0 : s.oddSince ? s.oddSince : in.nowMs;
    if (s.oddSince && in.nowMs - s.oddSince >= kRunsMs) {
        s.distrust = true;
        o.odd = !s.oddSaid;
        s.oddSaid = true;
    }

    const bool wasUp = s.up, wasPaused = s.paused;
    if (now) {
        s.lost = 0;
        s.since = s.since ? s.since : in.nowMs;
        if (s.up || in.nowMs - s.since >= kOnMs) {
            s.up = true;
            s.paused = in.soldier;
            s.by = byWord && in.word ? By::kWord : By::kSigns;
            if (against && !s.againstSaid)
                s.againstSaid = o.against = true;
        }
    } else {
        s.since = 0;
        s.lost = s.lost ? s.lost : in.nowMs;
        // (The word at 0, another window in front or the word of weapon.txt: at once. A sign that blinks: a moment more.)
        if (!in.on || !in.front || in.film || (s.by == By::kWord && !in.word) || in.nowMs - s.lost >= kOffMs) {
            s.up = s.paused = false;
            s.by = By::kNone;
        }
    }
    o.changed = s.up != wasUp || s.paused != wasPaused;
    return o;
}

// As of the last look (menustate.cpp's Look): when, and what it found.
inline std::atomic<unsigned long long> g_lookedAt{0};
inline std::atomic<bool> g_upNow{false}, g_pausedNow{false};
inline std::atomic<bool> g_wordNow{false}, g_filmNow{false};

inline bool Fresh() {
    return GetTickCount64() < g_lookedAt.load(std::memory_order_relaxed) + kStaleMs;
}
inline bool Up() {
    return g_upNow.load(std::memory_order_relaxed) && Fresh();
}
inline bool Paused() {
    return g_pausedNow.load(std::memory_order_relaxed) && Fresh();
}
// The game's word itself at 1, the pointer the interface's, whatever is made of it (menuflat.h); and a film playing, as the last look had it.
inline bool Pointer() {
    return g_wordNow.load(std::memory_order_relaxed) && Fresh();
}
inline bool Film() {
    return g_filmNow.load(std::memory_order_relaxed) && Fresh();
}

// Once a frame, before the controllers are read (input.cpp's Sync). busy: In::busy.
void Look(bool busy);
// The mod has just pressed Escape for the pause menu (input.cpp's PauseStep).
void NoteEscape();
// weapon.txt "menustate 0": no menu is ever up as far as the mod knows (the sticks and A as in play in them). 1, or no line: on.
void SetOn(bool on);
bool On();

}  // namespace menustate
