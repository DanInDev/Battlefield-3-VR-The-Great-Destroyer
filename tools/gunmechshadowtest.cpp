// gunmechshadowtest: gunmech.h's rules following the gun in hand from the mod's own events (src/gunmechshadow.h, #72's bench part). An AR (the
// M16A3) and an AK (the AK-74M) through an empty reload and a tactical one, as #72's monitor check asks; the names the guns' table and the class
// issues spell otherwise; a belt-fed and a pistol met as the mod counts them. No game needed.
//   s1 the guns' table's names find their class issue rows (PKP, SG 553, 870 MCS, Glock 18 ...), and a launcher or a knife none
//   s2 the AR emptied: the last shot locks the bolt back, the trigger then fires nothing; the magazine out, a fresh one in: 30 counted (the mod's
//      count after Insert), the bolt still back; the catch sends it home: 29+1
//   s3 the AK emptied: no hold-open, the bolt rides home on the empty chamber and the trigger clicks dry; out, in: 30 in the magazine, nothing
//      chambered; the catch does nothing (it has none); the handle racked: 29+1
//   s4 the tactical reload on both: 15+1 out, 30 in, the chambered round kept: 30+1, the bolt never moved
//   s5 met as the mod counts: an open-bolt belt-fed keeps its chamber empty (200 in the box), a pistol 8+1; Adopt puts the rules back on the
//      mod's count after the two part
//   s6 the button that drops a magazine (B in together mode, X in the campaign) does so on exactly the held guns whose fact is a button and a magazine
//      that falls free (skin.cpp's rows and the rows' headers, read as text), the departures named here

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/gunmechshadow.h"

using gunmech::Event;
using gunmechshadow::Shadow;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

Shadow Meet(const char* tableName, int capacity, int rounds) {
    const gunfacts::Gun* f = gunmechshadow::FactOf(tableName);
    return f ? Shadow(*f, capacity, rounds) : Shadow();
}

// Fires until the rules stop; the shots, and the last event.
int Empty(Shadow& s, Event& last) {
    int shots = 0;
    for (int i = 0; i < 200; ++i) {
        last = s.Shot();
        if (last != Event::kShot && last != Event::kShotLocked)
            break;
        ++shots;
    }
    return shots;
}

}  // namespace

int main() {
    // ---- s1 ----
    {
        const char* const kTable[] = {"PKP", "Type 88", "Glock 18", "MP-443", "SG 553", "870 MCS", "SV-98", "Mk11 Mod 0", "AS Val", "M16A4", "AK-74M", "M1911", "M249"};
        const char* const kFacts[] = {"PKP Pecheneg", "Type 88 LMG", "G18", "MP443", "SG553", "870MCS", "SV98", "MK11 Mod 0", "AS VAL", "M16A4", "AK-74M", "M1911", "M249"};
        int right = 0;
        std::string wrong;
        for (size_t i = 0; i < std::size(kTable); ++i) {
            const gunfacts::Gun* f = gunmechshadow::FactOf(kTable[i]);
            if (f && f->name == kFacts[i])
                ++right;
            else
                wrong += std::string(" ") + kTable[i];
        }
        const bool none = !gunmechshadow::FactOf("SMAW") && !gunmechshadow::FactOf("Knife") && !gunmechshadow::FactOf("M82A3") && !gunmechshadow::FactOf(nullptr);
        // Every row of the guns' table of a gun kind the class issues have (not the campaign's M82A3): its facts found.
        int rows = 0, found = 0;
        std::string missing;
        for (const recoilguns::Row& row : recoilguns::kRows) {
            const bool gun = row.kind == recoil::Kind::kPistol || row.kind == recoil::Kind::kSmg || row.kind == recoil::Kind::kRifle ||
                             row.kind == recoil::Kind::kMg || row.kind == recoil::Kind::kShotgun || row.kind == recoil::Kind::kMarksman ||
                             row.kind == recoil::Kind::kBolt;
            if (!gun || std::string(row.name) == "M82A3")
                continue;
            ++rows;
            if (gunmechshadow::FactOf(row.name))
                ++found;
            else
                missing += std::string(" ") + row.name;
        }
        Check(right == static_cast<int>(std::size(kTable)) && none && found == rows, "s1",
              "the table's names find their class issue rows (" + std::to_string(right) + " spot names" + (wrong.empty() ? "" : ", wrong:" + wrong) +
                  "); every gun row of the table " + std::to_string(found) + " of " + std::to_string(rows) + (missing.empty() ? "" : ", missing:" + missing) +
                  "; a launcher, a knife, the campaign's M82A3 none");
    }

    // ---- s2: the AR's empty reload ----
    {
        Shadow ar = Meet("M16A4", 30, 31);
        Event last = Event::kNone;
        const std::string start = ar.Line();
        const int shots = Empty(ar, last);
        const bool locked = ar.gun().state().boltLocked && ar.Rounds() == 0;
        const Event after = ar.Shot();
        const std::string empty = ar.Line();
        const Event out = ar.MagazineOut();
        const Event in = ar.MagazineIn(30);
        const int counted = ar.Rounds();
        const bool stillBack = ar.gun().state().boltLocked;
        const Event home = ar.BoltHome();
        Check(ar.known() && shots == 31 && locked && after == Event::kNone && out == Event::kMagazineOut && in == Event::kMagazineIn && counted == 30 && stillBack &&
                  home == Event::kChambered && ar.Line() == "29+1, the bolt forward, a magazine in",
              "s2", "M16A4 (" + ar.Kind() + "): " + start + "; 31 shots (" + std::to_string(shots) + "), " + empty + ", the trigger then " +
                        gunmechshadow::EventName(after) + "; out: " + gunmechshadow::EventName(out) + "; in: " + std::to_string(counted) +
                        " counted, the bolt " + (stillBack ? "still back" : "forward") + "; the catch: " + gunmechshadow::EventName(home) + ", " + ar.Line());
    }

    // ---- s3: the AK's empty reload ----
    {
        Shadow ak = Meet("AK-74M", 30, 31);
        Event last = Event::kNone;
        const int shots = Empty(ak, last);
        const std::string empty = ak.Line();
        const Event out = ak.MagazineOut();
        const Event in = ak.MagazineIn(30);
        const int counted = ak.Rounds();
        const bool chamberEmpty = ak.gun().state().chamber == gunmech::Chamber::kEmpty;
        const Event catchPress = ak.gun().traits().boltCatch ? gunmech::Gun(ak.gun()).PressCatch() : Event::kNone;
        const Event home = ak.BoltHome();
        Check(ak.known() && shots == 31 && last == Event::kDryClick && !ak.gun().traits().holdOpen && empty == "0+0, the bolt forward, a magazine in" &&
                  out == Event::kMagazineOut && in == Event::kMagazineIn && counted == 30 && chamberEmpty && catchPress == Event::kNone &&
                  home == Event::kChambered && ak.Line() == "29+1, the bolt forward, a magazine in",
              "s3", "AK-74M (" + ak.Kind() + "): 31 shots (" + std::to_string(shots) + "), then " + gunmechshadow::EventName(last) + ": " + empty +
                        "; out: " + gunmechshadow::EventName(out) + "; in: " + std::to_string(counted) + " counted, " +
                        (chamberEmpty ? "nothing chambered" : "a round chambered") + "; the catch: " + gunmechshadow::EventName(catchPress) +
                        "; the handle racked: " + gunmechshadow::EventName(home) + ", " + ak.Line());
    }

    // ---- s4: the tactical reload ----
    {
        bool ok = true;
        std::string lines;
        for (const char* name : {"M16A4", "AK-74M"}) {
            Shadow g = Meet(name, 30, 16);
            const Event out = g.MagazineOut();
            const Event in = g.MagazineIn(30);
            const Event home = g.BoltHome();  // (the game's reload sends nothing: the bolt never moved)
            ok = ok && g.known() && out == Event::kMagazineOut && in == Event::kMagazineIn && home == Event::kNone && g.Rounds() == 31 &&
                 g.Line() == "30+1, the bolt forward, a magazine in";
            lines += std::string(lines.empty() ? "" : "; ") + name + " 15+1 -> " + g.Line();
        }
        Check(ok, "s4", "the tactical reload keeps the chambered round: " + lines);
    }

    // ---- s5: met as the mod counts ----
    {
        Shadow belt = Meet("M249", 200, 200);
        Shadow pistol = Meet("M1911", 8, 9);
        const bool beltOk = belt.known() && belt.gun().traits().openBolt && belt.gun().state().chamber == gunmech::Chamber::kEmpty && belt.Rounds() == 200;
        const bool pistolOk = pistol.known() && pistol.Line() == "8+1, the bolt forward, a magazine in";
        Shadow ar = Meet("M16A4", 30, 31);
        ar.Shot(), ar.Shot();
        ar.Adopt(12);
        const bool adopted = ar.Rounds() == 12 && ar.Line() == "11+1, the bolt forward, a magazine in";
        Shadow out = Meet("M16A4", 30, 16);
        out.MagazineOut();
        out.Adopt(0);
        const bool outKept = !out.gun().state().magIn && out.Rounds() == 0 && out.Line() == "0+0, the bolt forward, no magazine";
        Shadow none;
        Check(beltOk && pistolOk && adopted && outKept && !none.known() && none.Shot() == Event::kNone && none.Line() == "no gun the rules know", "s5",
              "M249 " + belt.Line() + " (" + belt.Kind() + "); M1911 " + pistol.Line() + "; an AR put back on the mod's 12: " + ar.Line() + "; its magazine out, put on 0: " + out.Line() +
                  "; no gun: " + none.Line());
    }

    // ---- s6: the magazine button by the facts ----
    {
        auto read = [](const std::string& path) {
            std::ifstream in(path, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), {});
        };
        struct Row {
            const char* name;    // gunfacts.h's
            const char* file;    // the row's header, or "" for one of skin.cpp's positional rows
            const char* symbol;  // skin.cpp's
        };
        const Row rows[] = {{"AN-94", "", "kAn94Mag"}, {"RPK-74M", "", "kRpkMag"}, {"AEK-971", "", "kAek971Mag"}, {"AK-74M", "", "kAk74Mag"}, {"G3A3", "", "kG3Mag"},
                            {"KH2002", "", "kKh2002Mag"}, {"M16A4", "", "kM16Mag"}, {"M4A1", "", "kM4Mag"}, {"M240B", "", "kM240Mag"}, {"AKS-74u", "", "kAks74uMag"},
                            {"UMP-45", "", "kUmp45Mag"}, {"MK11 Mod 0", "", "kMk11Mag"}, {"A-91", "a91rows.h", ""}, {"ACW-R", "acrrows.h", ""}, {"AS VAL", "asvalrows.h", ""},
                            {"F2000", "f2000rows.h", ""}, {"G36C", "g36crows.h", ""}, {"G18", "glock18rows.h", ""}, {"L85A2", "l85a2rows.h", ""}, {"M1911", "m1911rows.h", ""},
                            {"M249", "m249rows.h", ""}, {"M27 IAR", "m27rows.h", ""}, {"M39 EMR", "m39rows.h", ""}, {"M40A5", "m40a5mprows.h", ""}, {"MK3A1", "mk3a1rows.h", ""}, {"LSAT", "lsatrows.h", ""}, {"M60E4", "m60rows.h", ""},
                            {"M98B", "m98brows.h", ""}, {"M9", "m9rows.h", ""}, {"MP443", "mp443rows.h", ""}, {"MP7", "mp7rows.h", ""}, {"P90", "p90rows.h", ""},
                            {"PDW-R", "pdwrrows.h", ""}, {"PKP Pecheneg", "pkprows.h", ""}, {"PP-2000", "pp2000rows.h", ""}, {"Saiga 12K", "saiga12krows.h", ""},
                            {"SCAR-H", "scarhrows.h", ""}, {"SG553", "sg553rows.h", ""}, {"SV98", "sv98rows.h", ""}, {"SVD", "svdrows.h", ""},
                            {"Type 88 LMG", "type88rows.h", ""}, {"USAS-12", "usas12rows.h", ""},
                            {"FAMAS", "famasrows.h", ""}, {"SCAR-L", "scarlrows.h", ""}, {"MTAR-21", "mtar21rows.h", ""}, {"M417", "m417rows.h", ""}, {"G53", "g53rows.h", ""}, {"AUG A3", "augrows.h", ""}, {"QBZ-95B", "qbzrows.h", ""}, {"L86A2", "l86rows.h", ""}, {"QBU-88", "qburows.h", ""}, {"SKS", "sksrows.h", ""}, {"PP-19", "pp19rows.h", ""}, {"QBB-95", "qbbrows.h", ""}, {"MG36", "mg36rows.h", ""}, {"L96", "l96rows.h", ""}, {"JNG-90", "jngrows.h", ""}, {"M5K", "m5krows.h", ""}, {"93R", "m93rrows.h", ""}};
        // The departures: the G3A3's row works its paddle (it has both); the MP7's paddle is under the trigger hand's thumb and #72 has it drop free;
        // the SV98's and the JNG-90's button is a "?" in #76, their rows a paddle.
        const char* const kDepart[] = {"G3A3", "MP7", "SV98", "JNG-90"};
        const std::string skin = read("src/skin.cpp");
        std::string wrong;
        int buttons = 0;
        for (const Row& r : rows) {
            bool found = false, button = false;
            if (r.file[0]) {
                const std::string text = read(std::string("src/") + r.file);
                const size_t mag = text.find("handmag::Gun kMag{"), at = mag == std::string::npos ? mag : text.find(".button = ", mag);
                if (at != std::string::npos) {
                    const std::string word = text.substr(at + 10, 7);
                    found = word.rfind("true", 0) == 0 || word.rfind("false", 0) == 0 || word.rfind("kButton", 0) == 0;
                    button = word.rfind("true", 0) == 0 || (word.rfind("kButton", 0) == 0 && text.find("bool kButton = true") != std::string::npos);
                }
            } else {
                const size_t gun = skin.find(std::string("constexpr handmag::Gun ") + r.symbol), at = gun == std::string::npos ? gun : skin.find("Fingers, ", gun);
                if (at != std::string::npos && at < skin.find(";", gun)) {
                    found = true;
                    button = skin.compare(at + 9, 4, "true") == 0;
                }
            }
            const gunfacts::Gun* fact = gunfacts::Find(r.name);
            bool want = fact && fact->traits.release == gunmech::Release::kButton && fact->traits.dropFree;
            for (const char* d : kDepart)
                if (fact && fact->name == d)
                    want = !want;
            buttons += button;
            if (!fact || !found || button != want)
                wrong += std::string(" ") + r.name + (fact ? found ? button ? " (drops)" : " (doesn't)" : " (row not found)" : " (no fact)");
        }
        const size_t inTable = [&] {
            size_t n = 0;
            for (size_t at = 0; (at = skin.find("constexpr HeldMagBones k", at)) != std::string::npos; ++at)
                ++n;
            return n;
        }();
        Check(wrong.empty() && inTable == std::size(rows) + 2, "s6"  /* (the campaign's own M9 and M40A5, the train's and Night Shift's, beside multiplayer's) */,
              "the button drops the magazine of " + std::to_string(buttons) + " of " + std::to_string(std::size(rows)) + " held guns (" + std::to_string(inTable) +
                  " in skin.cpp), as the facts say but for the G3A3, the MP7, the SV98 and the JNG-90" + (wrong.empty() ? "" : "; wrong:" + wrong));
    }

    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
