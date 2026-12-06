// Every multiplayer gun's traits in one table (src/gunfacts.h; #82), against the class issues and the rules (src/gunmech.h, #81).
//   f1 all 69 (13 assault, 11 carbines, 11 LMGs, 11 snipers, 15 shotguns and PDWs, 8 sidearms), no name twice
//   f2 the families agree: every belt-fed fires from an open bolt with a cover; only belt-feds have an open bolt; a rock-in magazine never drops
//      free and has a paddle; turn bolts and pumps don't hold open; a pump has a tube, a cylinder is double action; every gun that holds open has
//      a catch to press or a handle that sends the bolt home, and no gun without a hold-open has either; a slide stop only on a slide
//   f3 spot checks against the class issues' rows
//   f4 every gun through gunmech: fired dry, it locks its bolt back exactly when its row holds open
//   f5 the rows still marked "?" (counted, listed)
//   f6 B on every gun through gunmech: a drop-free magazine falls, one that isn't stays unlatched in the well, a pulled one (P90), a belt, a tube
//      or a cylinder: nothing; the catch works exactly on the guns that hold open with a catch to press (the SVD's handle instead)
// The exit code is the failures.

#include <cstdio>
#include <set>
#include <string>

#include "../src/gunfacts.h"

using namespace gunfacts;
using gunmech::Cycle;
using gunmech::Feed;
using gunmech::Release;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

int CountKit(Kit k) {
    int n = 0;
    for (const Gun& g : All())
        n += g.kit == k;
    return n;
}

}  // namespace

int main() {
    // f1
    {
        std::set<std::string_view> names;
        bool unique = true;
        for (const Gun& g : All())
            unique = names.insert(g.name).second && unique;
        const bool counts = CountKit(Kit::kAssault) == 13 && CountKit(Kit::kCarbine) == 11 && CountKit(Kit::kLmg) == 11 && CountKit(Kit::kSniper) == 11 &&
                            CountKit(Kit::kShotgun) + CountKit(Kit::kPdw) == 15 && CountKit(Kit::kSidearm) == 8;
        Check(All().size() == 69 && unique && counts, "f1", std::to_string(All().size()) + " guns, 13/11/11/11/15/8 by kit, no name twice");
    }
    // f2
    {
        int bad = 0;
        const auto rule = [&](bool ok, const Gun& g, const char* what) {
            if (!ok)
                ++bad, std::printf("    %s: %s\n", std::string(g.name).c_str(), what);
        };
        for (const Gun& g : All()) {
            const gunmech::Traits& t = g.traits;
            rule(t.feed != Feed::kBelt || (t.openBolt && t.release == Release::kLever && !t.holdOpen && g.handle == Handle::kBelt), g,
                 "a belt-fed: open bolt, cover, no hold-open, the belt handle");
            rule(!t.openBolt || t.feed == Feed::kBelt, g, "an open bolt only on a belt-fed");
            rule(t.feed != Feed::kRock || (!t.dropFree && t.release == Release::kPaddle), g, "a rock-in magazine: paddle, not drop-free");
            rule(!(t.cycle == Cycle::kBolt || t.cycle == Cycle::kPump) || !t.holdOpen, g, "a turn bolt or pump doesn't hold open");
            rule(t.cycle != Cycle::kBolt || g.handle == Handle::kTurnBolt, g, "a turn bolt's handle");
            rule(t.cycle != Cycle::kPump || (t.feed == Feed::kTube && g.handle == Handle::kPump), g, "a pump: tube and fore-end");
            rule(t.feed != Feed::kCylinder || t.cycle == Cycle::kDoubleAction, g, "a cylinder: double action");
            rule(!t.holdOpen || g.catchSpot != Catch::kNone || g.byHandle, g, "holds open: a catch or the handle sends it home");
            rule(t.holdOpen || (g.catchSpot == Catch::kNone && !g.byHandle), g, "no hold-open: no catch");
            rule((g.catchSpot == Catch::kSlideStop) == (g.handle == Handle::kSlide), g, "a slide stop exactly on a slide");
            rule(!g.byHandle || g.catchSpot == Catch::kNone, g, "sent home by the handle: no catch as well");
        }
        Check(bad == 0, "f2", "the families agree (belt, open bolt, rock-in, bolt and pump, cylinder, catch, slide)");
    }
    // f3
    {
        const Gun* m416 = Find("M416");
        const Gun* ak = Find("AK-74M");
        const Gun* f2000 = Find("F2000");
        const Gun* p90 = Find("P90");
        const Gun* m249 = Find("M249");
        const Gun* rpk = Find("RPK-74M");
        const Gun* svd = Find("SVD");
        const Gun* m1014 = Find("M1014");
        const Gun* rex = Find("MP412 Rex");
        bool ok = m416 && ak && f2000 && p90 && m249 && rpk && svd && m1014 && rex;
        ok = ok && m416->traits.release == Release::kButton && m416->traits.holdOpen && m416->catchSpot == Catch::kLeft && m416->handle == Handle::kRearT;
        ok = ok && ak->traits.feed == Feed::kRock && !ak->traits.holdOpen && ak->handle == Handle::kAkRight && ak->moves;
        ok = ok && !f2000->traits.dropFree && f2000->bullpup && !f2000->traits.holdOpen;
        ok = ok && p90->traits.feed == Feed::kTop && p90->traits.release == Release::kPull;
        ok = ok && m249->traits.openBolt && m249->traits.feed == Feed::kBelt;
        ok = ok && !rpk->traits.openBolt && rpk->traits.feed == Feed::kRock;  // (an AK with a bipod: closed bolt)
        ok = ok && svd->traits.holdOpen && svd->byHandle && svd->handle == Handle::kOpRod;
        ok = ok && m1014->traits.feed == Feed::kTube && m1014->traits.holdOpen && m1014->catchSpot == Catch::kUnderPort;
        ok = ok && rex->traits.feed == Feed::kCylinder && rex->traits.cycle == Cycle::kDoubleAction;
        Check(ok && !Find("M16"), "f3",
              "M416 AR controls; AK-74M rock-in, no hold-open, moving handle; F2000 not drop-free; P90 pulled; M249 open bolt; RPK closed bolt; "
              "SVD held open, home by the handle; M1014 catch under the port; MP412 double action");
    }
    // f4
    {
        int bad = 0;
        for (const Gun& g : All()) {
            gunmech::Traits t = TraitsOf(g);
            t.capacity = 5;
            gunmech::Gun gun(t);
            gun.state().loose = 0;
            if (t.openBolt)
                gun.state().cocked = true;
            for (int i = 0; i < 50; ++i) {
                const gunmech::Event e = gun.Trigger();
                if (t.cycle == Cycle::kBolt || t.cycle == Cycle::kStraightPull || t.cycle == Cycle::kPump) {
                    if (e == gunmech::Event::kShot) {  // worked by hand after each shot
                        if (t.cycle == Cycle::kBolt)
                            gun.LiftBolt();
                        gun.PullHandle(1.0), gun.LetGoHandle();
                        if (t.cycle == Cycle::kBolt)
                            gun.TurnBoltDown();
                    }
                }
            }
            const bool expected = t.holdOpen && t.cycle == Cycle::kNone && !t.openBolt && t.feed != Feed::kCylinder;  // (the M1014's too)
            if (gun.state().boltLocked != expected)
                ++bad, std::printf("    %s: locked %d, expected %d\n", std::string(g.name).c_str(), gun.state().boltLocked, expected);
            if (gun.Rounds() != 0)
                ++bad, std::printf("    %s: %d rounds left after firing dry\n", std::string(g.name).c_str(), gun.Rounds());
        }
        Check(bad == 0, "f4", "every gun fired dry through gunmech: the bolt locked back exactly on the hold-open rows, nothing left");
    }
    // f5
    {
        std::string open;
        int n = 0;
        for (const Gun& g : All())
            if (!g.checked)
                ++n, open += (open.empty() ? "" : ", ") + std::string(g.name);
        std::printf("f5  INFO  %d rows still marked \"?\" (the model decides once seen): %s\n", n, open.c_str());
        Check(n < static_cast<int>(All().size()), "f5", "fewer unchecked rows than rows");
    }
    // f6
    {
        int bad = 0;
        using gunmech::Event;
        for (const Gun& g : All()) {
            gunmech::Traits t = TraitsOf(g);
            t.capacity = 5;
            gunmech::Gun gun(t);
            const Event b = gun.PressB(false);
            const bool magazine = t.feed != Feed::kBelt && t.feed != Feed::kTube && t.feed != Feed::kCylinder && t.release != Release::kPull;
            const Event expected = !magazine ? Event::kNone : t.dropFree ? Event::kMagazineDropped : Event::kMagazineUnlatched;
            if (b != expected)
                ++bad, std::printf("    %s: B gave %d, expected %d\n", std::string(g.name).c_str(), static_cast<int>(b), static_cast<int>(expected));
            gunmech::Gun dry(t);
            for (int i = 0; i < 50; ++i)
                dry.Trigger();
            const bool catchWorks = dry.PressCatch() != Event::kNone;
            const bool catchExpected = t.holdOpen && !g.byHandle && t.cycle == Cycle::kNone && !t.openBolt && t.feed != Feed::kCylinder;
            if (catchWorks != catchExpected)
                ++bad, std::printf("    %s: the catch %s\n", std::string(g.name).c_str(), catchWorks ? "worked" : "did nothing");
        }
        Check(bad == 0, "f6", "B and the catch on every gun as its row says (drop-free falls, rock-in unlatches, the SVD's handle, no catch elsewhere)");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
