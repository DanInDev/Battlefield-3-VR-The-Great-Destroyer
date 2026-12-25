// The launcher under a rifle in multiplayer (src/underbarrel.h, #78), on the slots our server told on 2026-12-25.
//   1  the M320's three draws are its own; the M26's, the GP-30's and the rifles' aren't
//   2  slot 2 by the rifle's name, selected: the launcher; the rifle is what the hands hold
//   3  the rifle selected with the launcher carried: the rifle
//   4  the M320 on its own (its own name), another gun or nothing in slot 0, no soldier: as told
//   5  the draws are the ones skin.cpp's M320PartOf knows (SKIP without src\skin.cpp)
//   6  by the hand on its grip (src/launcherhand.h): the launcher in the hands while it's held, the rifle's trigger never firing it, the rifle back after
//   7  a pull: fires once it's there, the button let go as its round leaves; not ready, the release; empty, nothing; never there, dropped
//   8  the rifle's trigger with a hand on its grip: the rifle wanted, and the launcher again a moment after
//   9  selected with the buttons, a gadget, a death: nothing asked
//  10  selected with the buttons, its grip taken and let go of: still selected; the slots untold for a moment: still the grip's
//  11  let go of before the switch is done: the rifle back, its trigger never the launcher's
//  12  the rifle's trigger pulled during the switch: held till the rifle's back; a switch that never came: free again
// Usage: underbarreltest (from the project's folder). Reads only.

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/launcherhand.h"
#include "../src/underbarrel.h"

static int failed = 0;
static void check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    failed += !ok;
}
static gunslots::Slots Of(int current, const char* rifle, const char* gadget) {
    gunslots::Slots s;
    s.current = current;
    strcpy_s(s.name[0], rifle);
    strcpy_s(s.name[1], "Weapons/M9/M9");
    strcpy_s(s.name[2], gadget);
    return s;
}

// The launcher's hand on a game that takes `after` ms to switch and drops the count `shot` ms after the button.
struct Game {
    launcherhand::State s;
    launcherhand::In in;
    launcherhand::Out out;
    launcherhand::Ms asked = 0, pressed = 0, after = 500, shot = 40;
    int going = -1;  // a key pressed: the slot it goes to, there whatever's wanted by then
    bool passed = false;  // the rifle's trigger let through with the launcher in the hands or on its way
    int slot = 0, fires = 0, shots = 0, releases = 0;
    bool rifleHeldOff = true;  // no frame let the rifle's trigger through with the launcher in the hands
    Game() { in.now = 1000, in.carried = true, in.loaded = 1; }
    void Run(launcherhand::Ms ms) {
        using launcherhand::Want;
        for (const launcherhand::Ms end = in.now + ms; in.now < end; in.now += 10) {
            in.selected = slot == 2, in.rifle = slot == 0;
            const bool fireWas = out.fire;
            out = launcherhand::Step(s, in);
            in.gripPull = false;
            fires += out.fire && !fireWas, shots += out.fired, releases += out.release;
            if (slot == 2 && s.mine && !out.holdRifle)
                rifleHeldOff = false;
            const int wanted = out.want == Want::kLauncher ? 2 : out.want == Want::kRifle ? 0 : slot;
            in.pressed = false;
            if (in.rifleTrigger && !out.holdRifle && (slot == 2 || going == 2))
                passed = true;
            if (going >= 0) {
                if (in.now - asked >= after)
                    slot = going, going = -1;
            } else if (wanted != slot) {
                going = wanted, asked = in.now;
                in.pressed = wanted == 2;
            }
            if (!out.fire)
                pressed = 0;
            else if (!pressed)
                pressed = in.now;
            else if (in.now - pressed >= shot && slot == 2)
                in.loaded = 0;
        }
    }
};

int main() {
    using namespace underbarrel;
    check(M320Draw(7848, 0) && M320Draw(1440, 7848) && M320Draw(9288, 9288) && !M320Draw(9651, 0) && !M320Draw(6666, 0) && !M320Draw(17013, 312) && !M320Draw(7848, 1),
          "1 the M320's three draws, not the M26's, the GP-30's or the M16A4's");
    const char* const kM16 = "Weapons/M16A4/M16A4";
    check(Selected(Of(2, kM16, kM16)) && HeldSlot(Of(2, kM16, kM16)) == 0, "2 the launcher selected: the rifle is what the hands hold");
    check(!Selected(Of(0, kM16, kM16)) && HeldSlot(Of(0, kM16, kM16)) == 0 && HeldSlot(Of(1, kM16, kM16)) == 1, "3 the rifle, or the sidearm, with it carried: as told");
    check(HeldSlot(Of(2, kM16, "Weapons/Gadgets/M320/M320")) == 2 && HeldSlot(Of(2, "", "")) == 2 && HeldSlot(Of(-1, kM16, kM16)) == -1 && !Selected(Of(2, "", "")),
          "4 the M320 on its own, empty slots, no soldier: as told");
    std::ifstream f("src\\skin.cpp", std::ios::binary);
    if (!f) {
        std::printf("SKIP  5 skin.cpp's own draws: no src\\skin.cpp\n");
    } else {
        const std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const size_t at = s.find("int M320PartOf(");
        const std::string part = at == std::string::npos ? "" : s.substr(at, 400);
        bool all = !part.empty();
        for (const Draw& d : kM320Draws)
            all &= part.find("DrawKey{" + std::to_string(d.count) + ", " + std::to_string(d.start) + ", 0}") != std::string::npos;
        check(all, "5 the same draws as skin.cpp's M320PartOf");
    }
    using launcherhand::Want;
    {
        Game g;
        g.Run(200);
        const bool before = g.out.want == Want::kNone;
        g.in.onGrip = true;
        g.Run(1000);
        const bool there = g.slot == 2 && g.out.want == Want::kLauncher && g.out.holdRifle && !g.out.fire;
        g.in.onGrip = false;
        g.Run(1000);
        check(before && there && g.slot == 0 && g.out.want == Want::kNone && !g.out.holdRifle && g.rifleHeldOff && !g.fires,
              "6 its grip held: in the hands, the rifle's trigger held off; let go of: the rifle back, nothing more asked");
    }
    {
        Game g;
        g.in.onGrip = g.in.gripPull = true;
        g.Run(1500);
        const bool once = g.fires == 1 && g.shots == 1 && !g.out.fire && g.slot == 2;
        g.in.ready = false, g.in.gripPull = true;
        g.Run(100);
        const bool release = g.releases == 1 && g.fires == 1;
        g.in.byHand = false, g.in.ready = true, g.in.gripPull = true;
        g.Run(100);
        const bool empty = g.fires == 1 && !g.s.pulledAt;
        Game never;
        never.after = 100000, never.in.onGrip = never.in.gripPull = true;
        never.Run(3000);
        Game letGo;
        letGo.shot = 200, letGo.in.onGrip = true;
        letGo.Run(700);
        letGo.in.gripPull = true;
        letGo.Run(50);
        letGo.in.onGrip = false;
        letGo.Run(1500);
        Game dud;
        dud.shot = 100000, dud.in.onGrip = dud.in.gripPull = true;
        dud.Run(1500);
        check(once && release && empty && !never.fires && !never.s.pulledAt && letGo.shots == 1 && letGo.slot == 0 && dud.fires == 1 && !dud.shots && !dud.out.fire,
              "7 a pull fires one round once it's there; not ready: the release; empty, or never there: nothing; let go of mid-shot: the shot, then the rifle");
    }
    {
        Game g;
        g.in.onGrip = true;
        g.Run(1000);
        g.in.rifleTrigger = true;
        g.Run(1000);
        const bool rifle = g.slot == 0 && !g.out.holdRifle && !g.out.fire;
        g.in.rifleTrigger = false;
        g.Run(500);
        const bool kept = g.slot == 0;
        g.Run(1000);
        check(rifle && kept && g.slot == 2 && !g.fires && g.rifleHeldOff, "8 the rifle's trigger pulled with a hand on its grip: the rifle, then the launcher again");
    }
    {
        Game buttons;
        buttons.slot = 2;
        buttons.Run(500);
        Game gadget;
        gadget.in.onGrip = true;
        gadget.Run(1000);
        gadget.slot = 4;
        gadget.Run(100);
        Game dead;
        dead.in.onGrip = dead.in.gripPull = true;
        dead.Run(100);
        dead.in.carried = false;
        dead.Run(100);
        check(buttons.out.want == Want::kNone && !buttons.out.holdRifle && buttons.slot == 2 && gadget.out.want == Want::kNone && !gadget.s.mine &&
                  dead.out.want == Want::kNone && !dead.s.pulledAt && !dead.out.fire,
              "9 selected with the buttons, something else taken out, a death: nothing asked");
    }
    {
        Game buttons;  // selected with the buttons, then a hand on its grip: its trigger fires it, and it stays selected
        buttons.slot = 2;
        buttons.Run(200);
        buttons.in.onGrip = true;
        buttons.Run(300);
        buttons.in.gripPull = true;
        buttons.Run(300);
        buttons.in.onGrip = false;
        buttons.Run(2000);
        Game untold;  // by its grip, the slots untold for a moment: still the grip's, the rifle back after
        untold.Run(100);
        untold.in.onGrip = true;
        untold.Run(1000);
        untold.in.carried = false;
        untold.Run(100);
        untold.in.carried = true;
        untold.Run(300);
        untold.in.onGrip = false;
        untold.Run(1500);
        check(buttons.shots == 1 && buttons.slot == 2 && buttons.out.want == Want::kNone && untold.slot == 0 && !untold.s.mine && !untold.s.ours,
              "10 selected with the buttons and its grip let go of: still selected; by its grip, untold for a moment: the rifle back");
    }
    {
        bool back = true, held = true;
        for (const launcherhand::Ms hold : {50, 200, 400, 490, 600}) {  // let go of before the game's there, or just after
            Game brush;
            brush.Run(100);
            brush.in.onGrip = true;
            brush.Run(hold);
            brush.in.onGrip = false;
            brush.in.rifleTrigger = true;
            brush.Run(3000);
            back &= brush.slot == 0 && !brush.s.mine && !brush.out.holdRifle;
            held &= !brush.passed;
        }
        check(back && held, "11 its grip let go of before the switch is done: the rifle back, its trigger waiting till then");
        Game pull;  // the rifle's trigger pulled in the middle of the switch, the hand still on the grip
        pull.Run(100);
        pull.in.onGrip = true;
        pull.Run(200);
        pull.in.rifleTrigger = true;
        pull.Run(3000);
        Game never;  // the key pressed and nothing came of it: the rifle's trigger free again soon
        never.after = 1000000;
        never.Run(100);
        never.in.onGrip = true;
        never.Run(100);
        never.in.onGrip = false;
        never.Run(1500);
        check(!pull.passed && pull.slot == 0 && !pull.out.holdRifle && !never.out.holdRifle && !never.s.mine,
              "12 the rifle's trigger pulled during the switch: it waits for the rifle; a switch that never came: free again");
    }
    std::printf("%d failed\n", failed);
    return failed;
}
