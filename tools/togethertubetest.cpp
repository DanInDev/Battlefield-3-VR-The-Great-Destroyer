// A tube shotgun's shells by hand on a server (src/togethertube.h, header only; issue #38): the count from the server's word, a shell told and
// pending till the server's count shows it. Each check prints PASS or FAIL, then the totals; the exit code is the number failed.
//   T1  unknown (no word from the server): nothing loads, no state
//   T2  an M1014 told 3 of 8 with 20 spare: a shell chambered, 2 in the tube of 7; a shell by hand is told (pending 1), the gun counted 4, 19 spare
//   T3  the server's count rises by one: the pending one taken, none left; a rise of two takes both of two
//   T4  a pending shell the server never shows (it refused) is given up after kPendingMs, not before
//   T5  full (8 of 8, or 7 told with one pending) refuses; no spare (0, or 1 with one pending) refuses
//   T6  another gun (its capacity told differently) forgets the pending ones; a shot (the count falls) leaves them pending
//   T7  empty: no chamber, the M1014's bolt held open; the 870's (pump) never held open
#include <cstdio>

#include "../src/togethertube.h"

namespace {

using namespace togethertube;
using shotgunammo::Load;

int g_failed = 0, g_counted = 0;

void Check(bool ok, const char* row, const char* what) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", row, what);
}

Told T(int loaded, int spare, int capacity = 8) {
    Told t;
    t.known = true, t.loaded = loaded, t.spare = spare, t.capacity = capacity;
    return t;
}

}  // namespace

int main() {
    {
        Count c;
        Told none;
        See(c, none, 0);
        Check(Shell(c, none, 0) == Load::kNoShell && c.pending == 0, "T1", "no word from the server: nothing loads");
    }
    {
        Count c;
        const Told t = T(3, 20);
        See(c, t, 0);
        const shotgunammo::State s = StateOf(c, t, false);
        const bool before = s.chamber == shotgunammo::Chamber::kLive && s.tube == 2 && TubeCapacity(t) == 7;
        const bool in = Shell(c, t, 100) == Load::kIn;
        Check(before && in && c.pending == 1 && Loaded(c, t) == 4 && Spare(c, t) == 19 && StateOf(c, t, false).tube == 3, "T2",
              "told 3 of 8, 20 spare: one chambered, 2 of 7 in the tube; a shell told: pending 1, 4 in the gun, 19 spare");
    }
    {
        Count c;
        See(c, T(3, 20), 0);
        Shell(c, T(3, 20), 10);
        See(c, T(4, 19), 200);
        const bool one = c.pending == 0 && Loaded(c, T(4, 19)) == 4;
        Shell(c, T(4, 19), 300);
        Shell(c, T(4, 19), 310);
        See(c, T(6, 17), 400);
        Check(one && c.pending == 0 && Loaded(c, T(6, 17)) == 6, "T3", "the server's count rising takes the pending ones, one for one");
    }
    {
        Count c;
        See(c, T(3, 20), 0);
        Shell(c, T(3, 20), 1000);
        See(c, T(3, 20), 1000 + kPendingMs);
        const bool kept = c.pending == 1;
        See(c, T(3, 20), 1000 + kPendingMs + 1);
        Check(kept && c.pending == 0, "T4", "a shell the server never shows is given up after kPendingMs, not before");
    }
    {
        Count c;
        See(c, T(8, 20), 0);
        const bool full = Shell(c, T(8, 20), 0) == Load::kFull;
        Count d;
        See(d, T(7, 20), 0);
        const bool first = Shell(d, T(7, 20), 0) == Load::kIn;
        const bool fullPending = Shell(d, T(7, 20), 1) == Load::kFull;
        Count e;
        See(e, T(3, 0), 0);
        const bool none = Shell(e, T(3, 0), 0) == Load::kNoShell;
        Count f;
        See(f, T(3, 1), 0);
        const bool last = Shell(f, T(3, 1), 0) == Load::kIn && Shell(f, T(3, 1), 1) == Load::kNoShell;
        Check(full && first && fullPending && none && last, "T5", "full (or full with the pending) and no spare (or none past the pending) refuse");
    }
    {
        Count c;
        See(c, T(3, 20), 0);
        Shell(c, T(3, 20), 0);
        See(c, T(2, 20), 50);  // (a shot: the count falls)
        const bool shot = c.pending == 1 && Loaded(c, T(2, 20)) == 3;
        See(c, T(5, 30, 5), 60);  // (another gun)
        Check(shot && c.pending == 0, "T6", "a shot leaves the pending one; another gun forgets it");
    }
    {
        Count c;
        See(c, T(0, 20), 0);
        const shotgunammo::State m = StateOf(c, T(0, 20), false);
        const shotgunammo::State p = StateOf(c, T(0, 20, 5), true);
        Check(m.chamber == shotgunammo::Chamber::kNone && m.locked && m.tube == 0 && p.pump && !p.locked && p.chamber == shotgunammo::Chamber::kNone,
              "T7", "empty: the M1014's bolt held open, the 870's action never held");
    }
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
