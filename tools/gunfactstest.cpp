// Every multiplayer gun's traits in one table (src/gunfacts.h; #82), against the class issues and the rules (src/gunmech.h, #81).
//   f1 all 69 (13 assault, 11 carbines, 11 LMGs, 11 snipers, 15 shotguns and PDWs, 8 sidearms), no name twice
//   f2 the families agree: every belt-fed fires from an open bolt with a cover; only belt-feds have an open bolt; a rock-in magazine never drops
//      free and has a paddle; turn bolts and pumps don't hold open; a pump has a tube, a cylinder is double action; every gun that holds open has
//      a catch to press or a handle that sends the bolt home, and no gun without a hold-open has either; a slide stop only on a slide; the turn
//      bolt and the pump each tied to their handle both ways
//   f3 spot checks against the class issues' rows
//   f4 every gun through gunmech: fired dry, it locks its bolt back exactly when its row holds open
//   f5 the rows still marked "?": exactly the 29 with a "?" in the class issues, and the 870 (departs from #77)
//   f6 B on every gun through gunmech: a drop-free magazine falls, one that isn't stays unlatched in the well, a pulled one (P90), a belt, a tube
//      or a cylinder: nothing; the catch works exactly on the guns that hold open with a catch to press (the SVD's handle instead)
//   f7 the handle letters the issues give (52), the hold-open column, the bullpups
//   f8 every row's other columns as the issues read: feed, release, drop-free, the handle's side, movement and type, the catch's spot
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

// The class issues' handle letters (a-l), '-' none (a revolver).
char handleLetter(Handle h) {
    switch (h) {
    case Handle::kRearT: return 'a';
    case Handle::kAkRight: return 'c';
    case Handle::kOpRod: return 'd';
    case Handle::kHkNotch: return 'e';
    case Handle::kSide: return 'f';
    case Handle::kTop: return 'g';
    case Handle::kBelt: return 'h';
    case Handle::kTurnBolt: return 'i';
    case Handle::kPump: return 'j';
    case Handle::kSlide: return 'k';
    case Handle::kDrumKey: return 'l';
    default: return '-';
    }
}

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
            rule((t.cycle == Cycle::kBolt || t.cycle == Cycle::kStraightPull) == (g.handle == Handle::kTurnBolt), g, "a turn bolt's handle, and only a turn bolt's");
            rule(t.cycle != Cycle::kPump || t.feed == Feed::kTube, g, "a pump: a tube");
            rule((t.cycle == Cycle::kPump) == (g.handle == Handle::kPump), g, "a pump by its fore-end, and only a pump");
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
        ok = ok && !TraitsOf(*Find("DAO-12")).hammerSpur && TraitsOf(*rex).hammerSpur;  // the DAO-12 double action only (#84)
        Check(ok, "f3",
              "M416 AR controls; AK-74M rock-in, no hold-open, moving handle; F2000 not drop-free; P90 pulled; M249 open bolt; RPK closed bolt; "
              "SVD held open, home by the handle; M1014 catch under the port; MP412 double action with a spur, DAO-12 without");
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
        // The rows with a "?" in the class issues (#73-#77, #79), as listed there on 2026-12-06: unchecked exactly these.
        static const std::set<std::string_view> kQuestioned = {
            "FAMAS", "L85A2", "AUG A3",                                                   // #73
            "QBZ-95B", "ACW-R", "A-91",                                                   // #74
            "M60E4", "Type 88 LMG", "QBB-95", "MG36", "L86A2", "LSAT",                    // #75
            "M40A5", "QBU-88", "L96", "JNG-90", "SV98", "SKS", "M98B",                    // #76
            "USAS-12", "MK3A1", "SPAS-12", "PP-2000", "MP7", "PP-19", "M5K",              // #77
            "MP443", ".44 Magnum", "MP412 Rex",                                           // #79
            "870MCS",  // no "?" in #77, but the row departs from it (no hold-open, as the real 870) until #77 settles it
        };
        int wrong = 0;
        for (const Gun& g : All())
            if (g.checked == (kQuestioned.count(g.name) != 0))
                ++wrong, std::printf("    %s: checked %d, the issue's row %s a \"?\"\n", std::string(g.name).c_str(), g.checked,
                                     g.checked ? "has" : "has no");
        Check(wrong == 0 && n == 30 && kQuestioned.size() == 30, "f5", "unchecked exactly the 29 rows with a \"?\" in the class issues, and the 870");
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
            const Event expected = !magazine || t.release == Release::kPaddle ? Event::kNone : t.dropFree ? Event::kMagazineDropped : Event::kMagazineUnlatched;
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
        Check(bad == 0, "f6", "B and the catch on every gun as its row says (a button's drop-free falls, a paddle gun's does nothing, the SVD's handle, no catch elsewhere)");
    }
    // f7: each row against the class issues' columns, transcribed apart from the table (2026-12-06)
    {
        // The handle letter where the issue's Handle column gives one (a-l); the "?" rows give none.
        static const std::pair<std::string_view, char> kHandle[] = {
            {"M16A3", 'a'}, {"M416", 'a'}, {"AEK-971", 'c'}, {"M16A4", 'a'}, {"F2000", 'f'}, {"AN-94", 'c'}, {"G3A3", 'e'}, {"KH2002", 'g'},
            {"AK-74M", 'c'}, {"SCAR-L", 'f'}, {"G36C", 'g'}, {"AKS-74u", 'c'}, {"M4A1", 'a'}, {"SG553", 'c'}, {"G53", 'e'}, {"SCAR-H", 'f'}, {"M4", 'a'},
            {"M249", 'h'}, {"PKP Pecheneg", 'h'}, {"M240B", 'h'}, {"RPK-74M", 'c'}, {"MG36", 'g'}, {"M27 IAR", 'a'}, {"SVD", 'd'}, {"MK11 Mod 0", 'a'},
            {"M40A5", 'i'}, {"L96", 'i'}, {"M417", 'a'}, {"JNG-90", 'i'}, {"SV98", 'i'}, {"M98B", 'i'}, {"M39 EMR", 'd'}, {"M1014", 'f'},
            {"Saiga 12K", 'c'}, {"870MCS", 'j'}, {"DAO-12", 'l'}, {"USAS-12", 'f'}, {"SPAS-12", 'j'}, {"UMP-45", 'e'}, {"PP-2000", 'g'}, {"PDW-R", 'f'},
            {"P90", 'f'}, {"MP7", 'a'}, {"AS VAL", 'c'}, {"PP-19", 'c'}, {"M5K", 'e'}, {"M1911", 'k'}, {"M9", 'k'}, {"G17C", 'k'}, {"MP443", 'k'},
            {"G18", 'k'}, {"93R", 'k'},
        };
        // The Hold-open column says "yes" (or names the catch) on exactly these; "no", "open bolt" or "-" on the rest, except the undecided.
        static const std::set<std::string_view> kHoldsOpen = {
            "M16A3", "M416", "M16A4", "L85A2", "SCAR-L", "AUG A3", "G36C", "M4A1", "SG553", "ACW-R", "MTAR-21", "SCAR-H", "M4", "MG36", "L86A2",
            "M27 IAR", "SVD", "MK11 Mod 0", "M417", "SKS", "M39 EMR", "M1014", "UMP-45", "MP7", "M1911", "M9", "G17C", "MP443", "G18", "93R",
        };
        static const std::set<std::string_view> kUndecided = {"QBU-88", "USAS-12", "MK3A1", "870MCS"};  // "?" in the column, or the 870 (its note)
        // Bullpups: the real guns' layout (the magazine behind the grip).
        static const std::set<std::string_view> kBullpups = {"F2000", "KH2002", "FAMAS", "L85A2", "AUG A3", "QBZ-95B", "MTAR-21", "A-91",
                                                             "QBB-95", "L86A2", "QBU-88", "MK3A1", "PDW-R", "P90"};
        const auto letter = [](Handle h) {
            switch (h) {
            case Handle::kRearT: return 'a';
            case Handle::kAkRight: return 'c';
            case Handle::kOpRod: return 'd';
            case Handle::kHkNotch: return 'e';
            case Handle::kSide: return 'f';
            case Handle::kTop: return 'g';
            case Handle::kBelt: return 'h';
            case Handle::kTurnBolt: return 'i';
            case Handle::kPump: return 'j';
            case Handle::kSlide: return 'k';
            case Handle::kDrumKey: return 'l';
            default: return '-';
            }
        };
        int bad = 0, handles = 0;
        for (const auto& [name, want] : kHandle) {
            const Gun* g = Find(name);
            ++handles;
            if (!g || letter(g->handle) != want)
                ++bad, std::printf("    %s: handle %c, the issue (%c)\n", std::string(name).c_str(), g ? letter(g->handle) : '?', want);
        }
        for (const Gun& g : All()) {
            if (!kUndecided.count(g.name) && g.traits.holdOpen != (kHoldsOpen.count(g.name) != 0))
                ++bad, std::printf("    %s: holds open %d against the issue's column\n", std::string(g.name).c_str(), g.traits.holdOpen);
            if (g.bullpup != (kBullpups.count(g.name) != 0))
                ++bad, std::printf("    %s: bullpup %d\n", std::string(g.name).c_str(), g.bullpup);
        }
        const bool sg = Find("SG553")->moves && Find("AUG A3")->moves && Find("UMP-45")->catchSpot == Catch::kLeft &&
                        Find("PP-19")->traits.feed == Feed::kRock && !Find("PP-19")->traits.dropFree;
        Check(bad == 0 && handles == 52 && sg, "f7",
              "52 handle letters, the hold-open column on 65 rows, the 14 bullpups as the issues say; SG553 and AUG handles move, UMP-45 catch left, "
              "PP-19 rocked in");
    }
    // f8: the rest of each row's columns, all 69, as the issues' Feed, Handle and Hold-open columns read (checked word by word against each row's
    // text on 2026-12-06: "box (D)" is the rock-in family; an AR's "catch left" is the catch's side, its handle at the back). Per row seven letters:
    //   feed     X box, R rocked in, T top, D drum, L belt, U tube, C cylinder     release  b button, p paddle, u pull, l lever (cover, gate, latch)
    //   drop-free d or -                       handle side  L left, R right (or both, or at the back)        handle  m moves with each shot, s still
    //   catch    - none, l left, g trigger guard, w behind the magwell, t top-left, u under the port, h the trigger hand's thumb, s slide stop
    //   handle type (a seventh letter, the third review of #82): the issues' letters a-l from their words where a row gives none ("top, under the
    //            carry handle" g; "right, reciprocating" on a non-Kalashnikov f; a belt-fed's h), - a revolver
    {
        static const std::pair<std::string_view, std::string_view> kColumns[] = {
            {"M16A3", "XbdRsla"}, {"M416", "XbdRsla"}, {"AEK-971", "Rp-Rm-c"}, {"M16A4", "XbdRsla"}, {"F2000", "Xb-Ls-f"}, {"AN-94", "Rp-Rm-c"},
            {"G3A3", "XbdLs-e"}, {"KH2002", "XbdRs-g"}, {"AK-74M", "Rp-Rm-c"}, {"FAMAS", "XbdRs-g"}, {"L85A2", "XbdRmtf"}, {"SCAR-L", "XbdLmlf"},
            {"AUG A3", "XbdLmwf"}, {"G36C", "XpdRsgg"}, {"AKS-74u", "Rp-Rm-c"}, {"M4A1", "XbdRsla"}, {"SG553", "XpdRmlc"}, {"G53", "XbdLs-e"},
            {"QBZ-95B", "XpdRs-g"}, {"ACW-R", "XbdLslf"}, {"MTAR-21", "XpdLswf"}, {"SCAR-H", "XbdLmlf"}, {"M4", "XbdRsla"}, {"A-91", "Rp-Rs-f"},
            {"M249", "LldRs-h"}, {"PKP Pecheneg", "LldRs-h"}, {"M240B", "LldRs-h"}, {"RPK-74M", "Rp-Rm-c"}, {"M60E4", "LldRs-h"},
            {"Type 88 LMG", "LldRs-h"}, {"QBB-95", "DpdRs-g"}, {"MG36", "DpdRsgg"}, {"L86A2", "XbdRmtf"}, {"LSAT", "LldRs-h"}, {"M27 IAR", "XbdRsla"},
            {"SVD", "Rp-Rm-d"}, {"MK11 Mod 0", "XbdRsla"}, {"M40A5", "XpdRs-i"}, {"QBU-88", "XpdRm-f"}, {"L96", "XpdRs-i"}, {"M417", "XbdRsla"},
            {"JNG-90", "XbdRs-i"}, {"SV98", "XbdRs-i"}, {"SKS", "XpdRm-f"}, {"M98B", "XpdRs-i"}, {"M39 EMR", "Rp-Rm-d"}, {"M1014", "UldRmuf"},
            {"Saiga 12K", "Rp-Rm-c"}, {"870MCS", "UldRs-j"}, {"DAO-12", "CldRs-l"}, {"USAS-12", "XbdLs-f"}, {"MK3A1", "XbdRs-f"}, {"SPAS-12", "UldRs-j"},
            {"UMP-45", "XpdLsle"}, {"PP-2000", "XbdRm-g"}, {"PDW-R", "XbdRs-f"}, {"P90", "Tu-Rs-f"}, {"MP7", "XpdRsha"}, {"AS VAL", "Rp-Rm-c"},
            {"PP-19", "Rp-Rm-c"}, {"M5K", "XbdLs-e"}, {"M1911", "XbdRssk"}, {"M9", "XbdRssk"}, {"G17C", "XbdRssk"}, {"MP443", "XbdRssk"},
            {"G18", "XbdRssk"}, {".44 Magnum", "CldRs--"}, {"93R", "XbdRssk"}, {"MP412 Rex", "CldRs--"},
        };
        const auto code = [](const Gun& g) {
            std::string c;
            switch (g.traits.feed) {
            case Feed::kBox: c += 'X'; break;
            case Feed::kRock: c += 'R'; break;
            case Feed::kTop: c += 'T'; break;
            case Feed::kDrum: c += 'D'; break;
            case Feed::kBelt: c += 'L'; break;
            case Feed::kTube: c += 'U'; break;
            case Feed::kCylinder: c += 'C'; break;
            }
            switch (g.traits.release) {
            case Release::kButton: c += 'b'; break;
            case Release::kPaddle: c += 'p'; break;
            case Release::kPull: c += 'u'; break;
            case Release::kLever: c += 'l'; break;
            }
            c += g.traits.dropFree ? 'd' : '-';
            c += g.left ? 'L' : 'R';
            c += g.moves ? 'm' : 's';
            switch (g.catchSpot) {
            case Catch::kNone: c += '-'; break;
            case Catch::kLeft: c += 'l'; break;
            case Catch::kTriggerGuard: c += 'g'; break;
            case Catch::kBehindMagwell: c += 'w'; break;
            case Catch::kTopLeft: c += 't'; break;
            case Catch::kUnderPort: c += 'u'; break;
            case Catch::kThumb: c += 'h'; break;
            case Catch::kSlideStop: c += 's'; break;
            }
            c += handleLetter(g.handle);
            return c;
        };
        int bad = 0, rows = 0;
        for (const auto& [name, want] : kColumns) {
            const Gun* g = Find(name);
            ++rows;
            const std::string got = g ? code(*g) : std::string("missing");
            if (got != want)
                ++bad, std::printf("    %s: %s, the issue %s\n", std::string(name).c_str(), got.c_str(), std::string(want).c_str());
        }
        Check(bad == 0 && rows == 69 && rows == static_cast<int>(All().size()), "f8",
              "all 69 rows: feed, release, drop-free, the handle's side, movement and type, the catch's spot as the issues' columns read");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
