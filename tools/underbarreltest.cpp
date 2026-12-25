// The launcher under a rifle in multiplayer (src/underbarrel.h, #78), on the slots our server told on 2026-12-25.
//   1  the M320's three draws are its own; the M26's, the GP-30's and the rifles' aren't
//   2  slot 2 by the rifle's name, selected: the launcher; the rifle is what the hands hold
//   3  the rifle selected with the launcher carried: the rifle
//   4  the M320 on its own (its own name), another gun or nothing in slot 0, no soldier: as told
//   5  the draws are the ones skin.cpp's M320PartOf knows (SKIP without src\skin.cpp)
// Usage: underbarreltest (from the project's folder). Reads only.

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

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
    std::printf("%d failed\n", failed);
    return failed;
}
