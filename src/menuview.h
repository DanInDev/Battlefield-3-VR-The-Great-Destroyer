#pragma once

// Together mode's flat view while the game's own menu is up (#102). Before, each press of the menu button switched the view, so a menu closed any other
// way (RESUME clicked, a suicide, the game itself) left the player alive on the flat screen, and the next press opened the menu inside the 3D view, the
// two swapped from then on. Now the view follows the game's screens, told by the client Lua (hudelements.lua, UI:PushScreen; the bench, 2026-12-21):
// IngameMenuMP comes up with the menu, and the HUD's own (HudScreen, HudMPScreen, ...) come up again when it closes, whatever closed it.
// A server without that line (bfvr-sync before 0.2.22): nothing told, the button switches the view as before (inputrules.h StepMenuX).

#include <cstring>

namespace menuview {

enum class Screen { kOther, kMenu, kHud };

// A screen by its name. Everything else (the crosshair's, the menu's own pages and questions) says nothing of whether the menu is up.
inline Screen Of(const char* name) {
    if (!name)
        return Screen::kOther;
    if (std::strcmp(name, "IngameMenuMP") == 0)
        return Screen::kMenu;
    const size_t n = std::strlen(name);
    if (n >= 9 && std::strncmp(name, "Hud", 3) == 0 && std::strcmp(name + n - 6, "Screen") == 0)
        return Screen::kHud;
    return Screen::kOther;
}

enum class Do { kNothing, kFlat, kHeadset };

struct State {
    bool wasOpen = false;
    bool flatByMenu = false;  // the flat screen is the menu's own switch: only that one is taken back
};

// Once a frame. open: the last screen told of was the menu's; alive: the player's soldier in the round; flat: the flat screen is up now. Only the moment
// the menu opens or closes switches, so F8 and B held still do what they do in between.
inline Do Step(State& s, bool open, bool alive, bool flat) {
    const bool opened = open && !s.wasOpen, closed = !open && s.wasOpen;
    s.wasOpen = open;
    if (!alive || (!flat && !opened)) {  // (dead: the deploy screen's own switch; in the headset's view already: nothing to take back)
        s.flatByMenu = false;
        return Do::kNothing;
    }
    if (opened && !flat) {
        s.flatByMenu = true;
        return Do::kFlat;
    }
    if (closed && s.flatByMenu) {
        s.flatByMenu = false;
        return Do::kHeadset;
    }
    return Do::kNothing;
}

}  // namespace menuview
