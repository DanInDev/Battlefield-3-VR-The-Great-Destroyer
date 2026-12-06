// Gadgets used by hand (src/gadgetrules.h; #86, #80's rules).
//   d1 placeables: C4 sticks to a wall, the ground or a vehicle within reach, out of reach flies (fast) or drops (slow); the mine, T-UGS, beacon
//      and mortar set on flat ground only (a wall, a 40-degree slope or a vehicle refused, out of reach dropped); the Claymore faces the hand's
//      way with its legs out
//   d2 the clacker: nothing with the bail on, nothing on a half squeeze, one firing on a firm squeeze with it off, not again until opened
//   d3 the defibrillator: one paddle charges nothing; rubbing too far apart or too slow charges nothing; rubbed 1 s charged; a press with the
//      paddles together, or off the chest, does nothing; both on the chest apart: one shock, then spent
//   d4 the repair tool: no weld out of reach or without the trigger; welds and heats; overheats after 5 s and stops; restarts only once cooled
//      below 0.3
//   d5 the bags: let go fast thrown, slowly near a surface set down, slowly in the air dropped
// The exit code is the failures.

#include <cstdio>
#include <string>

#include "../src/gadgetrules.h"

using namespace gadgetrules;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

Surface At(double distance, Vec normal, Kind kind = Kind::kWorld) { return {true, distance, normal, kind}; }

}  // namespace

int main() {
    const Vec up{0, 1, 0}, wall{1, 0, 0}, slope40{0.6428, 0.7660, 0};
    // d1
    {
        const bool c4 = LetGo(Placeable::kC4, At(0.05, wall), 0.2, 0).outcome == Outcome::kStuck &&
                        LetGo(Placeable::kC4, At(0.05, up), 0.2, 0).outcome == Outcome::kStuck &&
                        LetGo(Placeable::kC4, At(0.05, wall, Kind::kVehicle), 0.2, 0).outcome == Outcome::kStuck &&
                        LetGo(Placeable::kC4, At(kPlaceReach + 0.05, up), 3.0, 0).outcome == Outcome::kThrown &&
                        LetGo(Placeable::kC4, Surface{}, 0.5, 0).outcome == Outcome::kDropped;
        bool ground = true;
        for (Placeable p : {Placeable::kMine, Placeable::kTugs, Placeable::kBeacon, Placeable::kMortar})
            ground = ground && LetGo(p, At(0.05, up), 0.1, 0).outcome == Outcome::kSet && LetGo(p, At(0.05, wall), 0.1, 0).outcome == Outcome::kRefused &&
                     LetGo(p, At(0.05, slope40), 0.1, 0).outcome == Outcome::kRefused &&
                     LetGo(p, At(0.05, up, Kind::kVehicle), 0.1, 0).outcome == Outcome::kRefused &&
                     LetGo(p, At(0.5, up), 3.0, 0).outcome == Outcome::kDropped;
        const Vec slope20{0.3420, 0.9397, 0};
        const bool edges = LetGo(Placeable::kMine, At(0.05, slope20), 0.1, 0).outcome == Outcome::kSet &&      // 20 degrees: still ground
                           LetGo(Placeable::kC4, Surface{}, kThrowSpeed - 0.1, 0).outcome == Outcome::kDropped &&  // just under the throw speed
                           LetGo(Placeable::kC4, Surface{}, kThrowSpeed + 0.1, 0).outcome == Outcome::kThrown;
        const Placed claymore = LetGo(Placeable::kClaymore, At(0.05, up), 0.1, 72.5);
        const bool faced = claymore.outcome == Outcome::kSet && claymore.facingYaw == 72.5 && claymore.legsOut;
        Check(c4 && ground && edges && faced, "d1",
              "C4 sticks to a wall, the ground, a vehicle; flies above 1.5 m/s, drops below; mine/T-UGS/beacon/mortar on flat ground only (wall, 40 deg, vehicle "
              "refused, 20 deg set; out of reach dropped); Claymore faced the hand's way, legs out");
    }
    // d2
    {
        Clacker c;
        const bool bailOn = !c.Squeeze(1.0);
        c.Squeeze(0.0);
        c.FlipBail(true);
        const bool half = !c.Squeeze(0.5);
        const bool fires = c.Squeeze(1.0);
        const bool once = !c.Squeeze(1.0);  // held closed: not again
        c.Squeeze(0.0);
        const bool again = c.Squeeze(kFirmSqueeze);
        c.Squeeze(0.0);
        c.FlipBail(false);
        const bool backOn = !c.Squeeze(1.0);
        Check(bailOn && half && fires && once && again && backOn, "d2",
              "clacker: bail on nothing; half squeeze nothing; firm squeeze fires once, again after opening; bail back on nothing");
    }
    // d3
    {
        const Vec chest{0, 1.0, 0};
        Defib d;
        const Vec a{0, 1.2, 0.3}, b{0.05, 1.2, 0.3};
        d.Update(true, false, a, b, 1.0, 2.0);
        const bool oneNot = !d.Charged();
        d.Update(true, true, a, Vec{0.5, 1.2, 0.3}, 1.0, 2.0);
        const bool farNot = !d.Charged();
        d.Update(true, true, a, b, 0.1, 2.0);
        const bool slowNot = !d.Charged();
        for (int i = 0; i < 5; ++i)
            d.Update(true, true, a, b, 1.0, 0.1);
        d.Update(true, true, a, Vec{0.5, 1.2, 0.3}, 1.0, 0.1);  // parted: the rub starts again
        for (int i = 0; i < 9; ++i)
            d.Update(true, true, a, b, 1.0, 0.1);
        const bool notYet = !d.Charged();
        d.Update(true, true, a, b, 1.0, 0.1);
        const bool charged = d.Charged();
        const bool together = !d.Press(Vec{0.02, 1.05, 0}, Vec{0.0, 1.05, 0}, chest);
        const bool offChest = !d.Press(Vec{-0.1, 1.6, 0}, Vec{0.1, 1.6, 0}, chest) && !d.Press(Vec{-0.1, 1.05, 0}, Vec{0.1, 1.6, 0}, chest) &&
                              !d.Press(Vec{-0.1, 1.6, 0}, Vec{0.1, 0.95, 0}, chest);  // (each paddle off the chest alone)
        d.Update(true, false, a, b, 0.0, 0.1);
        const bool onePaddle = !d.Press(Vec{-0.1, 1.05, 0}, Vec{0.1, 0.95, 0}, chest) && d.Charged();  // one let go: no shock, still charged
        d.Update(true, true, a, b, 0.0, 0.1);
        const bool shock = d.Press(Vec{-0.1, 1.05, 0}, Vec{0.1, 0.95, 0}, chest);
        const bool spent = !d.Charged() && !d.Press(Vec{-0.1, 1.05, 0}, Vec{0.1, 0.95, 0}, chest);
        Check(oneNot && farNot && slowNot && notYet && charged && together && offChest && onePaddle && shock && spent, "d3",
              "defib: one paddle, too far, too slow: no charge; a parted rub starts again; 0.9 s not yet, 1 s charged; together, either paddle off the "
              "chest, or one let go: nothing; on the chest apart: "
              "one shock, then spent");
    }
    // d4
    {
        RepairTool t;
        const bool far = !t.Update(kWeldReach + 0.1, true, 0.1) && !t.Update(-1, true, 0.1);
        const bool noTrigger = !t.Update(0.1, false, 0.1);
        bool welding = true;
        for (int i = 0; i < 49; ++i)
            welding = welding && t.Update(0.1, true, 0.1);
        const bool heated = welding && !t.Overheated() && t.Heat() > 0.95;
        t.Update(0.1, true, 0.1);
        const bool over = t.Overheated() && !t.Update(0.1, true, 0.1);
        for (int i = 0; i < 26; ++i)
            t.Update(0.1, true, 0.1);  // trigger held while cooling: 2.7 s down from 1.0 by 0.25/s is still above 0.3
        const bool stillOver = t.Overheated();
        for (int i = 0; i < 4; ++i)
            t.Update(0.1, true, 0.1);
        const bool restarted = !t.Overheated() && t.Update(0.1, true, 0.1);
        Check(far && noTrigger && heated && over && stillOver && restarted, "d4",
              "repair tool: not out of reach, not without the trigger; welds 4.9 s heating; overheats at 5 s and stops; restarts only below 0.3");
    }
    // d5
    {
        const bool ok = LetGoBag(At(0.05, up), 3.0) == Outcome::kThrown && LetGoBag(At(0.05, up), 0.5) == Outcome::kSet &&
                        LetGoBag(Surface{}, 0.5) == Outcome::kDropped && LetGoBag(At(kPlaceReach + 0.1, up), 0.5) == Outcome::kDropped;
        Check(ok, "d5", "bags: fast thrown; slow near a surface set down; slow in the air or out of reach dropped");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
