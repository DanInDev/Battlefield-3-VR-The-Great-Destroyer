// Sidearm triggers as the real ones (src/pistolrules.h; #87, #79).
//   p1 the actions by name: M1911 and 93R single, M9 and MP443 DA/SA, G17C and G18 striker, the revolvers double action
//   p2 single action: no shot short of 0.45, one at it; held, no second; let out past the reset, the next
//   p3 DA/SA (M9): the first pull breaks at 0.90 (not at 0.6); fired, the hammer is back and the next breaks at 0.45; the decocker drops it
//      (the next long again); a decocker on a lowered hammer or a striker does nothing; a racked slide cocks it
//   p4 striker (G17C) at 0.65 every time; the G18 on auto fires every frame held past it, on single once
//   p5 revolver: long (0.90) double action; thumbed back, short (0.45), then long again after the shot
//   p6 the 93R's front grip: folded, the support hand can't hold it; unfolded within reach it can; folded again, let go
//   p7 the grip safety: off, the M1911 fires without the grip held (BF3); on, only with it held; the M9 is untouched by it
// The exit code is the failures.

#include <cstdio>
#include <string>

#include "../src/pistolrules.h"

using namespace pistolrules;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

// A full pull from out to `to` in small steps: the shots it gave.
int Pull(Trigger& t, double to, bool grip = true, bool automatic = false) {
    int shots = 0;
    for (double x = 0.0; x <= to + 1e-9; x += 0.05)
        shots += t.Update(x, grip, automatic);
    return shots;
}

}  // namespace

int main() {
    // p1
    Check(ActionOf("M1911") == Action::kSingle && ActionOf("93R") == Action::kSingle && ActionOf("M9") == Action::kDoubleSingle &&
              ActionOf("MP443") == Action::kDoubleSingle && ActionOf("G17C") == Action::kStriker && ActionOf("G18") == Action::kStriker &&
              ActionOf(".44 Magnum") == Action::kRevolver && ActionOf("MP412 Rex") == Action::kRevolver,
          "p1", "M1911, 93R single; M9, MP443 DA/SA; G17C, G18 striker; .44 Magnum, MP412 double action");
    // p2
    {
        Trigger t(Action::kSingle);
        const bool short_ = Pull(t, 0.40) == 0;
        const bool breaks = t.Update(0.45);
        const bool held = !t.Update(0.9) && !t.Update(0.5);
        const bool notReset = !t.Update(0.3) && !t.Update(0.5);  // 0.3 is above the reset
        t.Update(0.2);
        const bool next = t.Update(0.5);
        Check(short_ && breaks && held && notReset && next, "p2", "single action: nothing to 0.40, a shot at 0.45; held no second; reset below 0.25, the next");
    }
    // p3
    {
        Trigger m9(Action::kDoubleSingle);
        const bool longFirst = Pull(m9, 0.60) == 0 && m9.BreakPoint() == kBreakDouble && m9.Update(0.90);
        m9.Fired();
        m9.Update(0.0);
        const bool shortNext = m9.HammerBack() && m9.BreakPoint() == kBreakSingle && Pull(m9, 0.50) == 1;
        m9.Fired();
        const bool decocked = m9.Decock() && !m9.HammerBack() && m9.BreakPoint() == kBreakDouble;
        const bool decockAgain = !m9.Decock();
        Trigger glock(Action::kStriker);
        const bool strikerNo = !glock.Decock();
        m9.Racked();
        const bool racked = m9.HammerBack() && m9.BreakPoint() == kBreakSingle;
        Check(longFirst && shortNext && decocked && decockAgain && strikerNo && racked, "p3",
              "M9: first pull long (not at 0.60, at 0.90); then short (0.45); decocked long again; no decock lowered or on a striker; racked short");
    }
    // p4
    {
        Trigger g(Action::kStriker);
        const bool middle = Pull(g, 0.60) == 0 && g.Update(0.65);
        g.Fired();
        g.Update(0.0);
        const bool same = g.BreakPoint() == kBreakStriker && Pull(g, 0.60) == 0;
        Trigger g18(Action::kStriker);
        int autoShots = 0, singleShots = 0;
        for (int i = 0; i < 10; ++i)
            autoShots += g18.Update(0.8, true, true);
        g18.Update(0.0);
        for (int i = 0; i < 10; ++i)
            singleShots += g18.Update(0.8, true, false);
        Check(middle && same && autoShots == 10 && singleShots == 1, "p4", "striker: 0.65 every pull; the G18 on auto fires each frame held, on single once");
    }
    // p5
    {
        Trigger r(Action::kRevolver);
        const bool da = r.BreakPoint() == kBreakDouble && Pull(r, 0.85) == 0;
        r.Update(0.0);
        r.ThumbBack();
        const bool sa = r.BreakPoint() == kBreakSingle && Pull(r, 0.50) == 1;
        r.Fired();
        const bool daAgain = r.BreakPoint() == kBreakDouble;
        Trigger m9(Action::kDoubleSingle);
        m9.ThumbBack();
        const bool notOnPistol = m9.BreakPoint() == kBreakDouble;
        Check(da && sa && daAgain && notOnPistol, "p5", "revolver: double action long (nothing at 0.85); thumbed back short; long again after the shot");
    }
    // p6
    {
        FrontGrip g;
        const bool folded = !g.Take(true) && !g.Held();
        g.Unfold();
        const bool far = !g.Take(false);
        const bool held = g.Take(true) && g.Held();
        g.Fold();
        const bool foldedLetGo = !g.Held() && !g.Out();
        Check(folded && far && held && foldedLetGo, "p6", "93R grip: folded not held; unfolded out of reach not; within reach held; folded again, let go");
    }
    // p7
    {
        Trigger plain(Action::kSingle);
        const bool bf3 = plain.Update(0.5, false);
        Trigger safe(Action::kSingle, Options{.gripSafety = true});
        const bool noGrip = !safe.Update(0.5, false);
        safe.Update(0.0, true);
        const bool withGrip = safe.Update(0.5, true);
        Trigger m9(Action::kDoubleSingle, Options{.gripSafety = true});
        const bool m9Untouched = m9.Update(0.95, false);
        Check(bf3 && noGrip && withGrip && m9Untouched, "p7", "grip safety off: the M1911 fires ungripped; on: only gripped; the M9 untouched by it");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
