// The attachments used by hand (src/attachrules.h; #83, #78 step 2).
//   a1 the light: a tap on, a tap off; a hold lights it only while held; a hold while on leaves it on; the thumb out of reach presses nothing
//   a2 the foregrip: taken by a hand closing within reach, not beyond it nor by a fist moved onto it; let go when it opens; steadier only while held
//   a3 the bipod: no rest folded or with no surface; rested on one within the legs' length; un-rested past the yaw or pitch limits, lifted, or folded
//   a4 the Straight Pull Bolt on an M40A5 (gunfacts): gunmech cycles it back and forward only; without it the bolt must be lifted
//   a5 the Extended Mag and the M1014's tube: capacities (a belt box 200; a tube +2; a part that doesn't fit changes nothing)
//   a6 the optics: all 13 with their magnifications, the IRNV thermal, the Ballistic glints
// The exit code is the failures.

#include <cstdio>
#include <string>

#include "../src/attachrules.h"
#include "../src/gunfacts.h"

using namespace attachrules;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

}  // namespace

int main() {
    // a1
    {
        ThumbSwitch s;
        bool ok = !s.Lit();
        ok = ok && !s.Press(0.0, kThumbReach + 0.01) && !s.Lit();  // out of reach
        ok = ok && s.Press(1.0, 0.01) && s.Lit();
        s.Release(1.1);  // a tap: on
        const bool tapOn = s.Lit();
        s.Press(2.0, 0.0);
        s.Release(2.1);  // a tap: off
        const bool tapOff = !s.Lit();
        s.Press(3.0, 0.0);
        const bool litWhileHeld = s.Lit();
        s.Release(3.0 + kMomentary + 0.5);  // a hold: momentary
        const bool momentaryOff = !s.Lit();
        s.Press(4.0, 0.0), s.Release(4.1);  // on
        s.Press(5.0, 0.0), s.Release(6.0);  // held while on: stays on
        const bool holdKeepsOn = s.Lit();
        s.Press(7.0, 0.0), s.Release(7.0 + kMomentary - 0.01);  // just under the momentary time: a tap, off
        const bool edge = !s.Lit();
        Check(ok && tapOn && tapOff && litWhileHeld && momentaryOff && holdKeepsOn && edge, "a1",
              "light: out of reach nothing; tap on, tap off; held lit only while held; held while on stays on; just under 0.35 s is a tap");
    }
    // a2
    {
        Foregrip g;
        g.Update(kGripReach + 0.02, false), g.Update(kGripReach + 0.02, true);
        const bool farNot = !g.Held();
        g.Update(0.0, true);  // a fist moved onto it
        const bool fistNot = !g.Held();
        g.Update(0.0, false), g.Update(kGripReach - 0.01, true);
        const bool taken = g.Held() && g.RecoilScale() == kForegripRecoil && kForegripRecoil < 1.0;
        g.Update(0.5, true);  // the hand carries the gun
        const bool stays = g.Held();
        g.Update(0.5, false);
        const bool letGo = !g.Held() && g.RecoilScale() == 1.0;
        Check(farNot && fistNot && taken && stays && letGo, "a2",
              "foregrip: not beyond reach, not by a fist moved onto it; taken closing within reach (recoil x0.8); held while moved; opened, let go (x1)");
    }
    // a3
    {
        Bipod b;
        b.Update(0.1, 0, 0);
        const bool foldedNot = !b.Rested();
        b.Unfold();
        b.Update(-1, 0, 0);
        const bool noSurfaceNot = !b.Rested();
        b.Update(kLegLength + 0.05, 0, 0);
        const bool tooHighNot = !b.Rested();
        b.Update(kLegLength - 0.01, 10, 0);
        const bool rested = b.Rested();
        b.Update(kLegLength - 0.01, 10 + kSwingYaw - 1, kSwingPitch - 1);
        const bool withinLimits = b.Rested();
        b.Update(kLegLength - 0.01, 10 + kSwingYaw + 1, 0);
        const bool yawOut = !b.Rested();
        b.Update(kLegLength - 0.01, 10 + kSwingYaw + 1, 0);
        const bool noRelay = !b.Rested();  // still on the surface at the limit: not laid again until lifted
        b.Update(-1, 0, 0), b.Update(0.1, 0, 0), b.Update(0.1, 0, -(kSwingPitch + 1));
        const bool pitchOut = !b.Rested();
        b.Update(-1, 0, 0), b.Update(0.1, 0, 0), b.Update(kLegLength + kLiftSlack + 0.01, 0, 0);
        const bool lifted = !b.Rested();
        b.Update(0.1, 179, 0), b.Update(0.1, -179, 0);  // across the wrap: 2 degrees
        const bool wrap = b.Rested();
        b.Fold();
        const bool folded = !b.Rested();
        Check(foldedNot && noSurfaceNot && tooHighNot && rested && withinLimits && yawOut && noRelay && pitchOut && lifted && wrap && folded, "a3",
              "bipod: folded, no surface, too high: not rested; laid within 0.23 m rested; swings within 30/15 deg; past yaw (and not re-laid until lifted), past pitch, lifted, folded: not");
    }
    // a4
    {
        const gunfacts::Gun* m40 = gunfacts::Find("M40A5");
        bool ok = m40 != nullptr;
        if (ok) {
            gunmech::Traits t = gunfacts::TraitsOf(*m40);
            t.capacity = 5;
            gunmech::Gun plain(t);
            plain.Trigger();
            const bool needsLift = plain.PullHandle(1.0) == gunmech::Event::kNone;  // a turn bolt: not without lifting
            gunmech::Gun sp(Apply(t, Parts{.straightPull = true}));
            const bool fired = sp.Trigger() == gunmech::Event::kShot;
            const bool back = sp.PullHandle(1.0) == gunmech::Event::kCaseEjected;
            const bool home = sp.LetGoHandle() == gunmech::Event::kChambered;
            const bool again = sp.Trigger() == gunmech::Event::kShot;
            const bool noLift = sp.LiftBolt() == gunmech::Event::kNone;
            const bool otherUntouched = Apply(gunfacts::TraitsOf(*gunfacts::Find("M416")), Parts{.straightPull = true}).cycle == gunmech::Cycle::kNone;
            ok = needsLift && fired && back && home && again && noLift && otherUntouched;
        }
        Check(ok, "a4", "Straight Pull Bolt on the M40A5: pulled back and pushed home without lifting, fires again; without it, no stroke unlifted; M416 untouched");
    }
    // a5
    {
        const gunmech::Traits m249 = gunfacts::TraitsOf(*gunfacts::Find("M249"));
        const gunmech::Traits m1014 = gunfacts::TraitsOf(*gunfacts::Find("M1014"));
        const gunmech::Traits m416 = gunfacts::TraitsOf(*gunfacts::Find("M416"));
        const gunmech::Traits rex = gunfacts::TraitsOf(*gunfacts::Find("MP412 Rex"));
        gunmech::Traits tube = m1014;
        tube.capacity = 5;
        gunmech::Traits mag = m416;
        mag.capacity = 30;
        gunmech::Traits cyl = rex;
        cyl.capacity = 6;
        const bool belt = Apply(m249, Parts{.extendedMag = 1}).capacity == 200;
        const bool tube7 = Apply(tube, Parts{.tubeExtension = true}).capacity == 7;
        const bool tubeNoMag = Apply(tube, Parts{.extendedMag = 20}).capacity == 5;
        const bool magExt = Apply(mag, Parts{.extendedMag = 45}).capacity == 45;
        const bool magNoTube = Apply(mag, Parts{.tubeExtension = true}).capacity == 30;
        const bool cylNot = Apply(cyl, Parts{.extendedMag = 20}).capacity == 6;
        gunmech::Gun g(Apply(tube, Parts{.tubeExtension = true}));
        const bool gunHolds = g.Rounds() == 8;  // 7 in the tube, one chambered
        Check(belt && tube7 && tubeNoMag && magExt && magNoTube && cylNot && gunHolds, "a5",
              "M249 box 200; M1014 tube 5 to 7 (gunmech holds 7+1), no Extended Mag on a tube; magazine 30 to 45, no tube extension; cylinder untouched");
    }
    // a6
    {
        bool ok = Optics().size() == 13;
        const auto mag = [](const char* n) { const Optic* o = FindOptic(n); return o ? o->magnification : -1.0; };
        ok = ok && mag("Iron sights") == 1 && mag("ACOG") == 4 && mag("Holographic") == 1 && mag("Kobra") == 1 && mag("PKA-S") == 1 &&
             mag("Reflex") == 1 && mag("IRNV") == 1 && mag("PK-A") == 3.4 && mag("M145") == 3.4 && mag("PSO-1") == 4 && mag("PKS-07") == 7 &&
             mag("Rifle scope") == 8 && mag("Ballistic") == 12;
        int thermal = 0, glint = 0;
        for (const Optic& o : Optics())
            thermal += o.thermal, glint += o.glint;
        ok = ok && FindOptic("IRNV")->thermal && thermal == 1 && glint == 1 && FindOptic("Ballistic")->glint && !FindOptic("ACOG")->glint && !FindOptic("Nope");
        Check(ok, "a6", "13 optics: iron, Holo, Kobra, PKA-S, Reflex, IRNV 1x; PK-A, M145 3.4x; ACOG, PSO-1 4x; PKS-07 7x; rifle scope 8x; Ballistic 12x; "
                        "only the IRNV thermal; the Ballistic glints, the ACOG not");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
