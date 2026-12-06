// Fire selectors as the real ones (src/firecontrol.h; #85, #72's selector item).
//   c1 every gun has one entry: the 69 menu names of src/gunfacts.h (#82), listed here, no name twice; modes and order well formed
//   c2 the game's modes as the catalog gives them (weapons-catalog.md 4.1.10 and the gun sheets): every sourced row (45), burst exactly on
//      4.1.10's guns, and the defaults (AN-94 2-round
//      burst, KH2002 and M4 burst, the rest auto where they have it)
//   c3 an AK's lever steps auto then single and stops at the end; back to auto and stops; with the safe option: safe, auto, single
//   c4 an AR (M416): single, auto; the M16A4 single, burst (no auto); the G36C's 2-round burst the game's extra last position; the SG553's
//      S, 1, 3, 20 order
//   c5 the AUG: no stepping; a half pull single, a full pull auto; turn bolts, revolvers and pistols: nothing to step
//   c6 one pull: single 1, the burst's count (2 or 3), auto while held, safe nothing; safe only with the option
//   c7 the hand: an AR's thumb, an AK's trigger finger, a bullpup's rear selector by the support hand, the G18's by the support thumb
// The exit code is the failures.

#include <cstdio>
#include <set>
#include <string>

#include "../src/firecontrol.h"

using namespace firecontrol;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

}  // namespace

int main() {
    // c1
    {
        static const char* kNames[] = {
            "M16A3", "M416", "AEK-971", "M16A4", "F2000", "AN-94", "G3A3", "KH2002", "AK-74M", "FAMAS", "L85A2", "SCAR-L", "AUG A3",
            "G36C", "AKS-74u", "M4A1", "SG553", "G53", "QBZ-95B", "ACW-R", "MTAR-21", "SCAR-H", "M4", "A-91",
            "M249", "PKP Pecheneg", "M240B", "RPK-74M", "M60E4", "Type 88 LMG", "QBB-95", "MG36", "L86A2", "LSAT", "M27 IAR",
            "SVD", "MK11 Mod 0", "M40A5", "QBU-88", "L96", "M417", "JNG-90", "SV98", "SKS", "M98B", "M39 EMR",
            "M1014", "Saiga 12K", "870MCS", "DAO-12", "USAS-12", "MK3A1", "SPAS-12", "UMP-45", "PP-2000", "PDW-R", "P90", "MP7", "AS VAL",
            "PP-19", "M5K",
            "M1911", "M9", "G17C", "MP443", "G18", ".44 Magnum", "93R", "MP412 Rex",
        };
        int missing = 0;
        for (const char* n : kNames)
            if (!Find(n))
                ++missing, std::printf("    missing %s\n", n);
        std::set<std::string_view> seen;
        bool unique = true, formed = true;
        for (const Gun& g : All()) {
            unique = seen.insert(g.name).second && unique;
            formed = formed && !g.modes.empty() && !g.order.empty() && g.modes.find_first_not_of("A23S") == std::string_view::npos &&
                     g.order.find_first_not_of("-1BA") == std::string_view::npos && !Positions(g).empty();
        }
        Check(missing == 0 && All().size() == 69 && sizeof(kNames) / sizeof(kNames[0]) == 69 && unique && formed, "c1",
              "69 guns, gunfacts' names, none twice; modes and orders well formed, every gun with a position");
    }
    // c2
    {
        const auto modes = [](const char* n) { const Gun* g = Find(n); return g ? std::string(g->modes) : std::string("?"); };
        const bool ok = modes("M416") == "AS" && modes("AN-94") == "2AS" && modes("AEK-971") == "A3S" && modes("KH2002") == "3S" &&
                        modes("G36C") == "A2S" && modes("SG553") == "A3S" && modes("M249") == "A" && modes("M60E4") == "A" && modes("SVD") == "S" &&
                        modes("M40A5") == "S" && modes("USAS-12") == "AS" && modes("P90") == "AS" && modes("M4") == "3S";
        const bool defaults = DefaultMode(*Find("AN-94")) == Mode::kBurst && DefaultMode(*Find("KH2002")) == Mode::kBurst &&
                              DefaultMode(*Find("M4")) == Mode::kBurst && DefaultMode(*Find("AEK-971")) == Mode::kAuto &&
                              DefaultMode(*Find("SVD")) == Mode::kSingle;
        Check(ok && defaults, "c2", "M416 auto/single, AN-94 2-burst first, AEK 3-burst, KH2002 burst no auto, G36C 2-burst, SG553 3-burst, belts auto, "
                                    "SVD and M40A5 single, M4 burst first");
        // Every row whose modes are sourced, as the catalog's "BF3 [data]" lines and 4.1.10 (and #73/#74 for the M16A4, the M4 and the AUG)
        // give them, the default first; transcribed from those lines on 2026-12-06.
        static const std::pair<std::string_view, std::string_view> kSourced[] = {
            {"M416", "AS"}, {"AEK-971", "A3S"}, {"M16A4", "3S"}, {"F2000", "AS"}, {"AN-94", "2AS"}, {"G3A3", "AS"}, {"KH2002", "3S"},
            {"AK-74M", "AS"}, {"AUG A3", "AS"}, {"G36C", "A2S"}, {"AKS-74u", "AS"}, {"M4A1", "AS"}, {"SG553", "A3S"}, {"SCAR-H", "AS"}, {"M4", "3S"},
            {"M249", "A"}, {"PKP Pecheneg", "A"}, {"M240B", "A"}, {"RPK-74M", "AS"}, {"M60E4", "A"}, {"Type 88 LMG", "A"}, {"M27 IAR", "AS"},
            {"SVD", "S"}, {"MK11 Mod 0", "S"}, {"M40A5", "S"}, {"L96", "S"}, {"JNG-90", "S"}, {"SV98", "S"}, {"M98B", "S"}, {"M39 EMR", "S"},
            {"M1014", "S"}, {"Saiga 12K", "S"}, {"870MCS", "S"}, {"DAO-12", "S"}, {"USAS-12", "AS"}, {"PP-2000", "AS"}, {"P90", "AS"}, {"MP7", "AS"},
            {"AS VAL", "AS"}, {"M1911", "S"}, {"M9", "S"}, {"G17C", "S"}, {"MP443", "S"}, {".44 Magnum", "S"}, {"MP412 Rex", "S"},
        };
        int bad = 0, sourced = 0;
        for (const auto& [name, want] : kSourced) {
            const Gun* g = Find(name);
            if (!g || g->modes != want || !g->modesSourced)
                ++bad, std::printf("    %s: %s, the catalog %s\n", std::string(name).c_str(), g ? std::string(g->modes).c_str() : "missing",
                                   std::string(want).c_str());
        }
        for (const Gun& g : All())
            sourced += g.modesSourced;
        // 4.1.10: burst only on the AN-94 (2), AEK-971 (3), KH2002 (3), G36C (2), SG553 (3), UMP-45 and PDW-R; and the M16A4 and M4 (#73, #74).
        static const std::set<std::string_view> kBurst = {"AN-94", "AEK-971", "KH2002", "G36C", "SG553", "UMP-45", "PDW-R", "M16A4", "M4"};
        for (const Gun& g : All())
            if (g.modesSourced || kBurst.count(g.name))
                if (Has(g, Mode::kBurst) != (kBurst.count(g.name) != 0))
                    ++bad, std::printf("    %s: burst %d against 4.1.10\n", std::string(g.name).c_str(), Has(g, Mode::kBurst));
        Check(bad == 0 && sourced == 45, "c2",
              "all 45 sourced rows' modes as the catalog and issues give them; burst exactly on 4.1.10's guns (UMP-45, PDW-R too) and the M16A4, M4");
    }
    // c3
    {
        Selector ak(*Find("AK-74M"));
        const bool start = ak.Current() == Mode::kAuto;
        const bool down = ak.Step(+1) && ak.Current() == Mode::kSingle;
        const bool stopsDown = !ak.Step(+1) && ak.Current() == Mode::kSingle;
        const bool up = ak.Step(-1) && ak.Current() == Mode::kAuto;
        const bool stopsUp = !ak.Step(-1) && ak.Current() == Mode::kAuto;
        Selector safeAk(*Find("AK-74M"), Options{.withSafe = true});
        const bool order = safeAk.Positions() == std::vector<Mode>{Mode::kSafe, Mode::kAuto, Mode::kSingle} && safeAk.Current() == Mode::kAuto;
        const bool toSafe = safeAk.Step(-1) && safeAk.Current() == Mode::kSafe && !safeAk.Step(-1);
        Check(start && down && stopsDown && up && stopsUp && order && toSafe, "c3",
              "AK lever: auto, down to single, stops; up to auto, stops; with the safe: safe (up), auto, single");
    }
    // c4
    {
        const bool m416 = Positions(*Find("M416")) == std::vector<Mode>{Mode::kSingle, Mode::kAuto};
        const bool m16a4 = Positions(*Find("M16A4")) == std::vector<Mode>{Mode::kSingle, Mode::kBurst};
        const bool g36 = Positions(*Find("G36C")) == std::vector<Mode>{Mode::kSingle, Mode::kAuto, Mode::kBurst};
        const bool sg = Positions(*Find("SG553")) == std::vector<Mode>{Mode::kSingle, Mode::kBurst, Mode::kAuto};
        Selector m4(*Find("M4"));
        const bool m4Starts = m4.Current() == Mode::kBurst && m4.Step(-1) && m4.Current() == Mode::kSingle;
        Check(m416 && m16a4 && g36 && sg && m4Starts, "c4",
              "M416 single, auto; M16A4 single, burst; G36C single, auto, then the game's 2-burst; SG553 1, 3, 20; the M4 starts in burst");
    }
    // c5
    {
        Selector aug(*Find("AUG A3"));
        const bool augNoStep = !aug.Step(+1) && !aug.Step(-1);
        const bool halfFull = aug.Firing(0.5) == Mode::kSingle && aug.Firing(0.95) == Mode::kAuto && aug.Firing(Selector::kProgressiveAuto) == Mode::kAuto;
        Selector m40(*Find("M40A5")), rex(*Find("MP412 Rex")), m9(*Find("M9"));
        const bool nothing = !m40.Step(+1) && !rex.Step(+1) && !m9.Step(-1) && m40.Current() == Mode::kSingle;
        Selector ak(*Find("AK-74M"));
        const bool othersIgnorePull = ak.Firing(0.3) == Mode::kAuto;
        Check(augNoStep && halfFull && nothing && othersIgnorePull, "c5",
              "AUG: no selector, a half pull single, a full pull auto; M40A5, MP412, M9: nothing to step; an AK fires its mode at any pull");
    }
    // c6
    {
        const Gun& an94 = *Find("AN-94");
        const Gun& sg = *Find("SG553");
        const bool counts = ShotsPerPull(an94, Mode::kBurst) == 2 && ShotsPerPull(sg, Mode::kBurst) == 3 && ShotsPerPull(sg, Mode::kSingle) == 1 &&
                            ShotsPerPull(sg, Mode::kAuto) == -1 && ShotsPerPull(sg, Mode::kSafe) == 0;
        bool noSafe = true;
        for (const Gun& g : All())
            for (Mode m : Positions(g))
                noSafe = noSafe && m != Mode::kSafe;
        Selector belt(*Find("M249"), Options{.withSafe = true});
        const bool beltSafe = belt.Positions() == std::vector<Mode>{Mode::kSafe, Mode::kAuto} && belt.Current() == Mode::kAuto;
        Check(counts && noSafe && beltSafe, "c6",
              "one pull: AN-94 burst 2, SG553 burst 3, single 1, auto while held, safe 0; no gun has a safe without the option; the M249's crossbolt with it");
    }
    // c7
    {
        const bool ok = HandFor(Find("M4A1")->kind) == Hand::kTriggerThumb && HandFor(Find("AK-74M")->kind) == Hand::kTriggerFinger &&
                        HandFor(Find("L85A2")->kind) == Hand::kSupport && HandFor(Find("G18")->kind) == Hand::kSupport &&
                        HandFor(Find("P90")->kind) == Hand::kTriggerFinger && HandFor(Find("M40A5")->kind) == Hand::kNone;
        Check(ok, "c7", "M4A1 the thumb; AK the trigger finger; L85A2 and G18 the support hand; P90's dial the trigger finger; M40A5 none");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
