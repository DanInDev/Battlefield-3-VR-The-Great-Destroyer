// Launchers used by hand as the real ones (src/launcherrules.h; #88, #39).
//   l1 the names: SMAW, RPG-7V2, FIM-92 Stinger, SA-18 Igla, FGM-148 Javelin, M320, M26 MASS (any other name, the AT4 or a typo: no launcher); lining up pinned at its edges (0.08 m, cos 0.94)
//   l2 RPG-7V2: off-line or too far, no load; loaded, a second refused; uncocked, the trigger does nothing; cocked and loaded, one shot; the
//      hammer falls on an empty tube (a click, no shot) and must be cocked again
//   l3 SMAW: as carried it fires once; a locked container won't come off; loosened it does; a new one mated only on an empty back and lined
//      up; mated but loose it doesn't fire; locked, it fires once; an empty back can't be twisted or fired
//   l4 Stinger: a lock only at the eye and along the view (each edge pinned); taken off its tube the aerial folds; seated off-line refused;
//      on a new tube no lock until the aerial is lifted; fires only locked, once per tube; the Igla has no aerial to lift and locks without it; taken off an unfired tube, no lock and no shot;
//      the cool-down option touches only the Javelin
//   l5 Javelin: the CLU onto a new tube; the seeker cool-down only with the option (10 s, pinned), none without it
//   l6 M320: shut, a round won't go in; the release, then swung to 24.9 degrees not open, to 25 open; the spent case stays (no extractor)
//      until pulled or tipped out muzzle up (0.7 pinned); a round only open and empty, and a live one
//      pulled out again (unloading); open it won't fire; swung to 2 it latches and fires
//   l7 M26 MASS on gunmech: a straight pull (no lift), 5 rounds plus the chambered one (6 shots, then none), the bolt back and forward between shots
// The exit code is the failures.

#include <cstdio>
#include <string>

#include "../src/launcherrules.h"

using namespace launcherrules;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

constexpr double kOn = 1.0;  // lined up exactly

}  // namespace

int main() {
    // l1
    {
        const bool names = KindOf("SMAW") == Kind::kSmaw && KindOf("RPG-7V2") == Kind::kRpg7 && KindOf("FIM-92 Stinger") == Kind::kStinger &&
                           KindOf("SA-18 Igla") == Kind::kIgla && KindOf("FGM-148 Javelin") == Kind::kJavelin && KindOf("M320") == Kind::kM320 &&
                           KindOf("M26 MASS") == Kind::kM26 && KindOf("AT4") == Kind::kUnknown && KindOf("smaw") == Kind::kUnknown;
        const bool edges = Mates(0.08, kOn) && !Mates(0.0805, kOn) && Mates(0.0, 0.94) && !Mates(0.0, 0.9395) && !Mates(-0.01, kOn);
        Check(names && edges, "l1", "names; lined up at 0.08 m and cos 0.94, not 0.0805 m or cos 0.9395");
    }
    // l2
    {
        Rpg7 r;
        const bool refused = !r.Load(0.0, 0.5) && !r.Load(0.2, kOn) && !r.Loaded();
        const bool loaded = r.Load(0.02, kOn) && r.Loaded() && !r.Load(0.02, kOn);
        const bool uncocked = !r.Trigger() && r.Loaded();
        const bool cocked = r.CockHammer() && !r.CockHammer() && r.Trigger() && !r.Loaded() && !r.Cocked();
        r.CockHammer();
        const bool click = !r.Trigger() && !r.Cocked() && !r.Trigger();
        Check(refused && loaded && uncocked && cocked && click, "l2",
              "RPG-7V2: muzzle-loaded lined up; uncocked nothing; cocked one shot; on an empty tube the hammer falls with no shot");
    }
    // l3
    {
        Smaw s;
        const bool carried = s.Trigger() && s.Spent() && !s.Trigger();
        const bool lockedStays = !s.PullOff() && s.BackState() == Smaw::Back::kLocked;
        const bool loosened = s.Twist(false) && s.BackState() == Smaw::Back::kMated && !s.Twist(false) && s.PullOff() && s.BackState() == Smaw::Back::kNone;
        const bool emptyBack = !s.Twist(true) && !s.Twist(false) && !s.Trigger() && s.BackState() == Smaw::Back::kNone;  // nothing to twist or fire
        const bool mateRefused = !s.Mate(0.0, 0.5) && !s.Mate(0.3, kOn);
        const bool mated = s.Mate(0.03, kOn) && !s.Mate(0.03, kOn) && !s.Spent();
        const bool looseNoFire = !s.Trigger();
        const bool locked = s.Twist(true) && !s.Twist(true) && s.Trigger() && !s.Trigger();
        Check(carried && lockedStays && loosened && emptyBack && mateRefused && mated && looseNoFire && locked, "l3",
              "SMAW: fires once; locked stays on; loosened comes off; mated lined up on an empty back; loose won't fire; locked fires once");
    }
    // l4
    {
        TubeLauncher st(Kind::kStinger);
        const bool eye = st.CanLock(0.10, 0.97) && !st.CanLock(0.1005, 0.97) && !st.CanLock(0.05, 0.9695) && !st.CanLock(-0.01, kOn);
        const bool noLockNoShot = !st.Trigger(false) && !st.Fired();
        const bool shot = st.Trigger(true) && !st.Trigger(true) && !st.CanLock(0.05, kOn);
        const bool off = st.TakeOff() && !st.AerialUp() && !st.TakeOff() && !st.Trigger(true);
        const bool seatRefused = !st.Seat(0.0, 0.5) && !st.OnTube();
        const bool seated = st.Seat(0.02, kOn) && !st.Seat(0.02, kOn) && !st.CanLock(0.05, kOn);
        const bool aerial = st.LiftAerial() && !st.LiftAerial() && st.CanLock(0.05, kOn) && st.Trigger(true);
        TubeLauncher igla(Kind::kIgla);
        igla.Trigger(true);
        igla.TakeOff();
        igla.Seat(0.02, kOn);
        const bool iglaNoAerial = !igla.LiftAerial() && igla.CanLock(0.05, kOn);
        TubeLauncher live(Kind::kIgla);
        const bool noTube = live.TakeOff() && !live.Fired() && !live.CanLock(0.05, kOn) && !live.Trigger(true);  // off an unfired tube: nothing
        TubeLauncher coolStinger(Kind::kStinger, TubeOptions{.seekerCool = true});
        coolStinger.TakeOff();
        coolStinger.Seat(0.02, kOn);
        coolStinger.LiftAerial();
        const bool coolJavelinOnly = coolStinger.CanLock(0.05, kOn);  // the cool-down option is the Javelin's alone
        Check(eye && noLockNoShot && shot && off && seatRefused && seated && aerial && iglaNoAerial && noTube && coolJavelinOnly, "l4",
              "Stinger: lock at the eye (0.10 m, cos 0.97); only locked, once a tube; off the tube the aerial folds; lifted, it locks; the Igla has none");
    }
    // l5
    {
        TubeLauncher plain(Kind::kJavelin);
        plain.Trigger(true);
        plain.TakeOff();
        const bool noAerial = plain.AerialUp();  // (the CLU has none: taking it off folds nothing)
        plain.Seat(0.02, kOn);
        const bool noWait = plain.CanLock(0.05, kOn);
        TubeLauncher cool(Kind::kJavelin, TubeOptions{.seekerCool = true});
        const bool readyCarried = cool.CanLock(0.05, kOn);
        cool.Trigger(true);
        cool.TakeOff();
        cool.Seat(0.02, kOn);
        cool.Update(9.99);
        const bool warm = !cool.CanLock(0.05, kOn);
        cool.Update(0.01);
        const bool cooled = cool.CanLock(0.05, kOn);
        Check(noAerial && noWait && readyCarried && warm && cooled, "l5", "Javelin: a new tube locks at once; with the option not before 10 s, then it does");
    }
    // l6
    {
        M320 m;
        const bool shutRefused = !m.LoadRound(0.02, kOn);
        const bool fires = m.Trigger() && m.ChamberState() == M320::Chamber::kSpent && !m.Trigger();
        m.Swing(30);
        const bool latchedNoSwing = !m.Open();
        const bool released = m.PressRelease() && !m.PressRelease() && !m.Open();  // (the swing while latched moved nothing)
        m.Swing(24.9);
        const bool notYet = !m.Open() && !m.PullCase();
        m.Swing(25.0);
        const bool open = m.Open() && m.ChamberState() == M320::Chamber::kSpent;  // no extractor: the case stays
        const bool noRoundOverCase = !m.LoadRound(0.02, kOn);
        const bool notTipped = !m.Tip(0.69) && m.ChamberState() == M320::Chamber::kSpent;
        const bool tipped = m.Tip(0.7) && m.ChamberState() == M320::Chamber::kEmpty;
        const bool loadRefused = !m.LoadRound(0.0, 0.5);
        const bool unload = m.LoadRound(0.02, kOn) && m.PullCase() && m.ChamberState() == M320::Chamber::kEmpty;  // a live round comes out too
        const bool loaded = m.LoadRound(0.02, kOn) && !m.LoadRound(0.02, kOn);
        const bool openNoFire = !m.Trigger();
        m.Swing(2.1);
        const bool notLatched = !m.Latched();
        m.Swing(2.0);
        const bool latched = m.Latched() && m.Trigger();
        m.PressRelease();
        m.Swing(45);
        const bool pulled = m.PullCase() && m.ChamberState() == M320::Chamber::kEmpty;
        m.Swing(0);
        const bool shutEmptyRefused = m.Latched() && !m.LoadRound(0.02, kOn) && m.ChamberState() == M320::Chamber::kEmpty;
        Check(shutRefused && fires && latchedNoSwing && released && notYet && open && noRoundOverCase && notTipped && tipped && loadRefused && unload &&
                  loaded && openNoFire && notLatched && latched && pulled && shutEmptyRefused,
              "l6", "M320: shut no round; released, open at 25 degrees; the case stays until tipped (0.7) or pulled; open no shot; latched at 2, fires");
    }
    // l7
    {
        gunmech::Gun g(M26Traits());
        int shots = 0;
        bool cycled = true;
        for (int i = 0; i < 6; ++i) {
            if (g.Trigger() == gunmech::Event::kShot)
                ++shots;
            const bool noSecond = g.Trigger() != gunmech::Event::kShot;  // a straight pull: no shot until cycled
            g.PullHandle(1.0);
            g.LetGoHandle();
            cycled = cycled && noSecond;
        }
        const bool emptyNow = g.Trigger() != gunmech::Event::kShot && g.Rounds() == 0;
        const auto t = M26Traits();
        Check(t.cycle == gunmech::Cycle::kStraightPull && t.capacity == 5 && g.LiftBolt() == gunmech::Event::kNone && shots == 6 && cycled && emptyNow,
              "l7", "M26 MASS: straight pull, 5 rounds plus the chambered one (6 shots, a shot per cycle, then none), no lift");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
