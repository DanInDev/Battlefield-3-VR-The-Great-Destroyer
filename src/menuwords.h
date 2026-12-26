#pragma once
// weapon.txt's words for the game's menus, each standing alone on its line (skin.cpp's ReadWeaponSelection: one call a line, one after the last); all on
// without their lines:
//   menubuttons 0/1   the sticks, A, the stick's click and B in the game's menus, and play kept out of them (menunav.h)
//   menustate 0/1     whether a menu is up told at all (menustate.h)
//   pauseguard 0/1    B held refused in the middle of a fight (pauseguard.h)
//   menuflat 0/1      the main menu after a mission on the flat screen again, as when the game starts (menuflat.h)

#include <cstdio>

#include "input.h"
#include "log.h"
#include "menuflat.h"
#include "menustate.h"
#include "weaponwords.h"

namespace menuwords {

struct Words {
    bool buttons = true, state = true, guard = true, flat = true;
    bool Read(const char* line) {
        int on = 1;
        if (const char* b = weaponwords::WordAt(line, "menubuttons")) {
            sscanf_s(b + 11, "%d", &on);
            buttons = on != 0;
        } else if (const char* s = weaponwords::WordAt(line, "menustate")) {
            sscanf_s(s + 9, "%d", &on);
            state = on != 0;
        } else if (const char* g = weaponwords::WordAt(line, "pauseguard")) {
            sscanf_s(g + 10, "%d", &on);
            guard = on != 0;
        } else if (const char* f = weaponwords::WordAt(line, "menuflat")) {
            sscanf_s(f + 8, "%d", &on);
            flat = on != 0;
        } else {
            return false;
        }
        return true;
    }
    void Done() const {
        menustate::SetOn(state);
        input::SetMenuButtons(buttons, guard);
        if (menuflat::g_on.exchange(flat) != flat)
            Log("Menu: the main menu after a mission %s", flat ? "on the flat screen again, as when the game starts (weapon.txt menuflat 1, the default)"
                                                              : "stays in the two eyes, its backdrop black (weapon.txt menuflat 0)");
    }
};

}  // namespace menuwords
