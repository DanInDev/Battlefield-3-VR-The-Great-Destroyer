#include "launchers.h"

#include <cstdio>

#include "log.h"
#include "weaponwords.h"

namespace launchers {
namespace {
// The read under way (ReadWeaponSelection's, one thread): what its lines have said so far.
int g_readOn = -1, g_readBreakOpen = -1;

int Number(const char* after) {
    int n = 1;  // (the word alone: on)
    sscanf_s(after, "%d", &n);
    return n != 0 ? 1 : 0;
}
}  // namespace

bool TakeLine(const char* line) {
    if (const char* at = weaponwords::WordAt(line, "launchers")) {
        g_readOn = Number(at + 9);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "m320breakopen")) {
        g_readBreakOpen = Number(at + 13);
        return true;
    }
    return false;
}

void ReadDone() {
    const bool on = g_readOn < 0 ? kOnByDefault : g_readOn != 0;
    const bool openWas = BreakOpen();
    if (g_on.exchange(on) != on)
        Log("Launchers: %s", on ? "on (weapon.txt launchers 1): the M320 fires from its own grip alone, the standalone M320 is loaded by hand, a tube "
                                  "launcher's kick waits for its rocket to have left"
                                : "as before (launchers 0, or no line)");
    g_breakOpen = g_readBreakOpen;
    if (BreakOpen() != openWas)
        Log("M320: the standalone one's reload by hand %s", BreakOpen() ? "on: its trigger opens it once fired, the case out, a round from the belly, shut"
                                                                       : "off: the game's own reload");
    g_readOn = g_readBreakOpen = -1;
}

}  // namespace launchers
