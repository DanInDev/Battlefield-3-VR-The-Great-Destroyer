#pragma once
// The main menu reached from a mission (EXIT TO MENU): back on the flat screen in the room, as it is when the game starts (weapon.txt "menuflat 0/1", on
// without a line).
//
// Seen 2026-12-22 14:56 (build 61, both eyes): as the game starts the night city, the tank and the soldiers fill the screen behind the menu; after a mission
// both eyes had black there with a few scraps of light, the menu's words over it. The headset's view goes to two eyes once a launch, as the first soldier is
// in, and never went back: the menu's backdrop, a small stage for its own camera of 25 degrees, was drawn as a level for two eyes 106 degrees wide.
//
// So: no soldier in this world since it came, the pointer the interface's by the game's own word, and the menu's own narrow camera drawing it: the flat
// screen, at once. By the word alone, without the camera (its field of view not read): as soon as menustate.h calls it a menu, 2.5 s after its world came.
// Once a visit: F8 pressed there afterwards stays as the player has it. The next soldier brings the two eyes back (xr_runtime.cpp, PollHotkeys).
// A death's screen has had its soldier in the same world, a load has no world or no camera of that kind, a film isn't a menu: none of them is taken for one.
// The next mission's loading picture and its opening film are then on the flat screen too, whole, as the first mission's always were.
//
// Pure but for the word: tools/menunavtest.cpp runs Step (m13).

#include <atomic>

namespace menuflat {

inline std::atomic<bool> g_on{true};               // weapon.txt "menuflat" (menuwords.h)

constexpr float kStageMost = 0.61f;                // rad (35 degrees): the menu's own camera has 25; a level's 55, a film's behind it none
constexpr unsigned long long kStageMs = 150;       // the signs with the camera hold this long
constexpr unsigned long long kMenuMs = 100;        // ... a menu by menustate.h, no soldier yet in this world, this long

struct In {
    unsigned long long nowMs = 0;
    bool on = true;        // weapon.txt "menuflat"
    bool eyes = false;     // the headset's view is two eyes' now
    bool soldier = false;  // the player's soldier there
    int world = -1;        // the game's client world: 1 there, 0 gone, -1 not known (then never)
    bool word = false;     // the game's word: the pointer is the interface's
    bool film = false;     // a film plays
    bool menu = false;     // menustate.h: a menu up, no level behind it
    float fov = 0.0f;      // the drawing camera's own field of view, rad; 0 not known
};

struct State {
    bool soldierHere = true;        // a soldier seen in this world (true till a world is known to have come: never by a guess)
    bool gone = false;              // the world was gone since
    bool done = false;              // this visit's turn to the flat screen done
    unsigned long long stage = 0, menu = 0;
};

// True: to the flat screen now.
inline bool Step(State& s, const In& in) {
    if (in.world == 0) {
        s.gone = true;
        s.soldierHere = false;
        s.done = false;
    }
    if (in.soldier)
        s.soldierHere = true;
    const bool might = in.on && in.world == 1 && s.gone && !s.soldierHere && !in.film;
    const bool stage = might && in.word && in.fov > 0.0f && in.fov < kStageMost;
    const bool menu = might && in.menu;
    s.stage = !stage ? 0 : s.stage ? s.stage : in.nowMs;
    s.menu = !menu ? 0 : s.menu ? s.menu : in.nowMs;
    if (s.done || !((s.stage && in.nowMs - s.stage >= kStageMs) || (s.menu && in.nowMs - s.menu >= kMenuMs)))
        return false;
    s.done = true;  // (seen flat already: this visit is done as well, F8 is the player's)
    return in.eyes;
}

}  // namespace menuflat
