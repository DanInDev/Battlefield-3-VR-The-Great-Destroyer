// magslotstest: each gun's magazine in or out on a server as the guns change (src/magslots.h, #72). No game needed.
//   g1 the rifle's out, the pistol drawn: the pistol's in; the rifle back: still out; pushed home, away and back: in
//   g2 another gun in the rifle's slot (a pickup, a give): its magazine in; the old one's word doesn't come back with a third
//   g3 a gadget or no slot read between: nothing changes; the same gun back: still out
//   g4 the soldier gone for a second: the next one's guns have theirs in; gone for a moment only: kept

#include <cstdio>

#include "../src/drykept.h"
#include "../src/magslots.h"

using magslots::Set;
using magslots::State;

int g_failures = 0;
void Check(bool ok, const char* id, const char* what) {
    std::printf("%s %s  %s\n", id, ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

// The one magazine-out word the mod has, set as Step says.
struct Hands {
    State s;
    bool out = false;
    unsigned long long now = 5000;
    bool See(int slot, const void* gun, bool carried = true, int ms = 16) {
        now += ms;
        const Set set = magslots::Step(s, slot, gun, carried, out, now);
        if (set != Set::kNothing)
            out = set == Set::kOut;
        return out;
    }
};

int main() {
    const char rifle[] = "M16A4", pistol[] = "M9", ak[] = "AK-74M";
    {
        Hands h;
        const bool met = !h.See(0, rifle);
        h.out = true;
        const bool stays = h.See(0, rifle), drawn = !h.See(1, pistol), back = h.See(0, rifle);
        h.out = false;
        const bool in = !h.See(1, pistol) && !h.See(0, rifle);
        Check(met && stays && drawn && back && in, "g1", "the rifle's magazine out: the pistol's in, the rifle's still out when it's back; pushed home it stays in");
    }
    {
        Hands h;
        h.See(0, rifle);
        h.out = true;
        const bool other = !h.See(0, ak), again = !h.See(0, rifle);
        Check(other && again, "g2", "another gun in its slot has its own in, and the first one given anew too");
    }
    {
        Hands h;
        h.See(0, rifle);
        h.out = true;
        const bool kept = h.See(3, nullptr) && h.See(-1, nullptr) && h.See(0, rifle);
        Check(kept, "g3", "a gadget or no slot read between: still out");
    }
    {
        Hands h;
        h.See(0, rifle);
        h.out = true;
        const bool moment = h.See(-1, nullptr, false) && h.See(-1, nullptr, false, 500) && h.See(0, rifle);
        h.See(-1, nullptr, false);
        const bool gone = !h.See(-1, nullptr, false, 1100), next = !h.See(0, rifle);
        Check(moment && gone && next, "g4", "nothing carried for a moment: kept; for a second: a new soldier's guns have theirs in");
    }
    {
        drykept::State s;
        int a = 0, b = 0;
        drykept::Away(s, nullptr, true);
        drykept::Away(s, &a, true);
        drykept::Away(s, &b, false);
        const bool kept = drykept::WasDry(s, &a) && !drykept::WasDry(s, &b) && !drykept::WasDry(s, nullptr);
        drykept::Away(s, &a, false);
        int many[12] = {};
        const bool cleared = !drykept::WasDry(s, &a);
        for (int& m : many)
            drykept::Away(s, &m, true);
        Check(kept && cleared && drykept::WasDry(s, &many[11]), "g5", "a gun put away dry is dry when it's back, another isn't; put away chambered it's forgotten");
    }
    {
        // The same kind of gun, another one (2026-12-24: a FAMAS fresh from the server took the empty chamber of the one before it).
        drykept::State s;
        int famas = 0, other = 0;
        drykept::Away(s, &famas, true, 0x1000);
        const bool same = !drykept::Another(s, &famas, 0x1000), fresh = drykept::Another(s, &famas, 0x2000), unread = !drykept::Another(s, &famas, 0);
        drykept::Away(s, &other, true);  // (its firing state never read: by its kind, as before)
        Check(same && fresh && unread && !drykept::Another(s, &other, 0x2000), "g7", "the gun put away dry is itself by its firing state; a new one of its kind isn't it; not read: kept");
    }
    {
        const drykept::Told t{true, 5000};
        Check(drykept::MayLead(1, 17) && drykept::MayLead(17, 1) && !drykept::MayLead(2, 1), "g6", "a jump may be the next gun's count, the last round fired isn't");
        Check(drykept::AtAway(t, false, 5400) && !drykept::AtAway(t, false, 6100) && drykept::AtAway({}, true, 400), "g6",
              "the next gun's count, told just before the change: the gun as it was; a second on, or none told: as it is");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
