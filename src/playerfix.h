#pragma once
// The players' small fixes' switches (2026-12-21), each its own weapon.txt word, every one off without its line (the constants below flip a default):
//   "canalbodies 1"   Operation Guillotine's canal: the bodies there kept the game's own time (canalbodies.h)
//   "novrbox 1"       a box on the monitor and a sound when no headset is there or VR can't start (novr.h, novrbox.cpp)
//   "relink 1"        VR comes back by itself after its session was lost (relink.h, xr_runtime.cpp)
//   "gripkeep 1"      a controller's drop-out is no let-go of its grip (gripkeep.h)
//   "hzhint 1"        a line in the launch report when the headset asks for more pictures a second than the game makes (hzhint.h)
//   "pulllog 1"       a trigger pull that comes to nothing said in the log with why (pulllog.h)
//   "scarhshot 1"     the SCAR-H's bullets start on its sights' line, as every other gun's (shotplace.h)
//   "playerfixes 1"   all of them (a word's own line, before it or after it, still decides that one)
// The whole of weapon.txt is read here at once (Read), before skin.cpp's reader goes through its lines; Own then says which lines were these, so none of
// them reaches the reader's chain. Header only, no game: tools/playerfixtest.cpp checks it.

#include <atomic>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace playerfix {

constexpr bool kCanalBodies = false;
constexpr bool kNoVrBox = false;
constexpr bool kRelink = true;
constexpr bool kGripKeep = true;
constexpr bool kHzHint = true;
constexpr bool kPullLog = false;
constexpr bool kScarhShot = false;

struct Switch {
    const char* word;
    const char* what;  // the log's words for it
    bool byDefault;
    std::atomic<bool> on;
};
inline Switch g_switch[] = {
    {"canalbodies", "Operation Guillotine's canal: the bodies there kept the game's own time", kCanalBodies, {kCanalBodies}},
    {"novrbox", "a box and a sound when no headset is there or VR can't start", kNoVrBox, {kNoVrBox}},
    {"relink", "VR back by itself after its session was lost", kRelink, {kRelink}},
    {"gripkeep", "a controller's drop-out is no let-go of its grip", kGripKeep, {kGripKeep}},
    {"hzhint", "the headset's refresh rate named when the game can't keep up with it", kHzHint, {kHzHint}},
    {"pulllog", "a trigger pull that comes to nothing said with why", kPullLog, {kPullLog}},
    {"scarhshot", "the SCAR-H's bullets start on its sights' line", kScarhShot, {kScarhShot}},
};
constexpr int kSwitches = static_cast<int>(sizeof(g_switch) / sizeof(g_switch[0]));
constexpr const char* kAll = "playerfixes";

inline bool On(int i) { return g_switch[i].on.load(std::memory_order_relaxed); }
inline bool CanalBodies() { return On(0); }
inline bool NoVrBox() { return On(1); }
inline bool Relink() { return On(2); }
inline bool GripKeep() { return On(3); }
inline bool HzHint() { return On(4); }
inline bool PullLog() { return On(5); }
inline bool ScarhShot() { return On(6); }

// A line's switch: 0 to kSwitches - 1, kSwitches the word for all of them, -1 none of these. on: "word", "word 1" on, "word 0" off.
inline int Of(const char* line, bool& on) {
    for (int i = 0; i <= kSwitches; ++i) {
        const char* word = i < kSwitches ? g_switch[i].word : kAll;
        const char* at = weaponwords::WordAt(line, word);
        if (!at)
            continue;
        int number = 1;
        if (std::sscanf(at + std::strlen(word), "%d", &number) != 1)
            number = 1;
        on = number != 0;
        return i;
    }
    return -1;
}

// weapon.txt as read (its lines not yet cut apart; "" when it isn't there): every switch as its line says, else as "playerfixes" does, else its default.
// say: a line for each that changed.
inline void Read(const char* text, void (*say)(const char*)) {
    int asked[kSwitches + 1];
    for (int& a : asked)
        a = -1;
    char line[256];
    for (const char* p = text; p && *p;) {
        const char* end = std::strchr(p, '\n');
        const size_t n = end ? static_cast<size_t>(end - p) : std::strlen(p);
        const size_t kept = n < sizeof(line) - 1 ? n : sizeof(line) - 1;
        std::memcpy(line, p, kept);
        line[kept] = 0;
        bool on = false;
        if (const int i = Of(line, on); i >= 0)
            asked[i] = on;
        p = end ? end + 1 : nullptr;
    }
    for (int i = 0; i < kSwitches; ++i) {
        const bool want = asked[i] >= 0 ? asked[i] != 0 : asked[kSwitches] >= 0 ? asked[kSwitches] != 0 : g_switch[i].byDefault;
        if (g_switch[i].on.exchange(want, std::memory_order_relaxed) == want || !say)
            continue;
        char said[256];
        std::snprintf(said, sizeof(said), "Players' fixes: %s: %s (weapon.txt \"%s %d\")", g_switch[i].what, want ? "on" : "off", g_switch[i].word, want ? 1 : 0);
        say(said);
    }
}

// One line of weapon.txt as the reader's chain comes to it: true, one of these (Read has it). "offcenter", as half the world spells it, is made the
// "offcentre" the chain knows (a player's line of 2026-12-17 did nothing for a day): the same length, in place.
inline bool Own(char* line) {
    if (char* us = std::strstr(line, "offcenter"))
        std::memcpy(us, "offcentre", 9);
    bool on = false;
    return Of(line, on) >= 0;
}

}  // namespace playerfix
