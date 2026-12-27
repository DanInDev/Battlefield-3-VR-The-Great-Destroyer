// The in-VR settings panel (src/vrsettings.h, #26), without the game. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the rows: each a weapon.txt word the mod reads (skin.cpp's own strstr for it), its fallback the mod's own value with no line
//   2  values read as the mod reads them: any line containing the word (a comment too), the last one winning; no number the mod's default; past the
//      bytes read the mod reads nothing; the turn speed with no line (or 0) bf3vr.ini's, as given
//   3  setting a row: the first line with its word replaced in place, the others with it dropped, others as they were, CRLF kept; a missing one put at
//      the end while the file fits in the bytes read, else at the top
//   4  a click: a switch flips, a number goes to its next step and round to the first
//   5  the layout: the tab at the top right, rows under it inside the panel, inside the picture; where a click lands
//   6  the trigger: a press on the tab opens it and the game gets neither its press nor its release; one on the game's picture is the game's to its
//      release even if it ends on the panel; a press on the open panel off a row is the panel's (nothing done)
//   7  the panel's own words clash with none the mod looks for in a line
//   8  the pages: every row on one, the longest inside the picture, a click on a name
//   9  the HUD's parts (hudparts.h): what the client Lua is told to leave out
//   10 the "Copy of you" button (copybutton.h): off, facing, beside, off; what it shows is the server's word; its line and the answer's path
// Usage: vrsettingstest [path to src\skin.cpp]
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/hudparts.h"
#include "../src/vrsettings.h"

namespace {
int g_failed = 0;
void Check(bool ok, const char* name, const std::string& what) {
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", name, what.c_str());
    if (!ok)
        ++g_failed;
}
const vrsettings::Row& RowOf(const char* key) {
    for (const vrsettings::Row& r : vrsettings::Rows())
        if (std::string(r.key) == key)
            return r;
    static vrsettings::Row none{"", "", 0, {}};
    return none;
}
}  // namespace

int main(int argc, char** argv) {
    using namespace vrsettings;
    {
        std::ifstream f(argc > 1 ? argv[1] : "src/skin.cpp", std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        const std::string skin = ss.str();
        std::string missing;
        for (const Row& r : Rows())
            if (!r.own && skin.find(std::string("std::strstr(line, \"") + r.key + "\")") == std::string::npos &&
                skin.find(std::string("WordAt(line, \"") + r.key + "\")") == std::string::npos)
                missing += std::string(" ") + r.key;
        const bool fallbacks = RowOf("hitpulse").fallback == 1 && RowOf("gamerumble").fallback == 1 && RowOf("menuwide").fallback == 1 &&
                               RowOf("steadyhands").fallback == 1 && RowOf("turnspeed").fallback == 15;
        Check(!skin.empty() && missing.empty() && fallbacks && RowsOn(0).size() == 5, "1",
              "skin.cpp read " + std::to_string(skin.size()) + " bytes; rows its reader doesn't know:" + (missing.empty() ? " none" : missing) +
                  "; fallbacks the mod's (switches on, turn speed bf3vr.ini's 15) " + std::to_string(fallbacks));
    }
    {
        const std::string text = "standin 1\r\nhitpulse 1\r\n# hitpulse 0 test\r\nturnspeed 30\r\nmenuwide\r\n";
        std::string longText = "hitpulse 1\n" + std::string(weaponwords::kTextMost + 77, '#');
        longText += "\nhitpulse 0\n";
        const int hp = ValueIn(text, RowOf("hitpulse")), ts = ValueIn(text, RowOf("turnspeed")), gr = ValueIn(text, RowOf("gamerumble")),
                  mw = ValueIn("menuwide 0\nmenuwide\n", RowOf("menuwide")), late = ValueIn(longText, RowOf("hitpulse"));
        const int iniNone = ValueIn("standin 1\n", RowOf("turnspeed"), weaponwords::kTextMost, 30), iniZero = ValueIn("turnspeed 0\n", RowOf("turnspeed"), weaponwords::kTextMost, 30),
                  own = ValueIn("turnspeed 45\n", RowOf("turnspeed"), weaponwords::kTextMost, 30);
        const int zero = ValueIn("horizon 0\n", RowOf("horizon"), weaponwords::kTextMost, 50);  // (0 over bf3vr.ini's 50)
        Check(hp == 0 && ts == 30 && gr == 1 && mw == 1 && late == 1 && iniNone == 30 && iniZero == 30 && own == 45 && zero == 0, "2",
              "hitpulse with a later comment 0 (the mod's) " + std::to_string(hp) + ", turnspeed " + std::to_string(ts) + ", gamerumble (no line) " +
                  std::to_string(gr) + ", a bare menuwide last " + std::to_string(mw) + ", a line past the bytes read read " + std::to_string(late) +
                  "; the turn speed with bf3vr.ini at 30: no line " + std::to_string(iniNone) + ", turnspeed 0 " + std::to_string(iniZero) +
                  ", turnspeed 45 " + std::to_string(own));
    }
    {
        const std::string text = "standin 1\r\nhitpulse 0\r\nmp7 1\r\n# hitpulse 1 old\r\n";
        const std::string set = Set(text, RowOf("hitpulse"), 1);
        const std::string added = Set("standin 1\nmp7 1\n", RowOf("turnspeed"), 45);
        const std::string full = std::string(weaponwords::kTextMost - 8, '#') + "\n";
        const std::string addedFull = Set(full, RowOf("turnspeed"), 45);
        const bool inPlace = set == "standin 1\r\nhitpulse 1\r\nmp7 1\r\n";
        const bool end = added == "standin 1\nmp7 1\nturnspeed 45\n";
        const bool top = addedFull == "turnspeed 45\n" + full;
        const bool readBack = ValueIn(set, RowOf("hitpulse")) == 1 && ValueIn(added, RowOf("turnspeed")) == 45 && ValueIn(addedFull, RowOf("turnspeed")) == 45;
        Check(inPlace && end && top && readBack, "3",
              "in place, the other line with it dropped, CRLF kept " + std::to_string(inPlace) + "; a missing one at the end " + std::to_string(end) +
                  ", at the top when the end would pass bytes read " + std::to_string(top) + "; read back " + std::to_string(readBack));
    }
    {
        const Row& sw = RowOf("menuwide");
        const Row& ts = RowOf("turnspeed");
        const bool flips = Next(sw, 1) == 0 && Next(sw, 0) == 1;
        const bool steps = Next(ts, 15) == 20 && Next(ts, 60) == 5 && Next(ts, 17) == 20 && Next(ts, 100) == 5;
        Check(flips && steps && Says(sw, 1) == "ON" && Says(sw, 0) == "OFF" && Says(ts, 30) == "30", "4",
              "a switch flips " + std::to_string(flips) + "; the turn speed 15 -> 20, 60 -> 5, 17 -> 20 " + std::to_string(steps));
    }
    {
        const Layout l = LayoutFor(RowsOn(1).size());
        bool inside = l.panel.u0 > 0.5f && l.panel.u1 <= 1.0f && l.panel.v1 < 1.0f && l.tab.u1 <= 1.0f && l.tab.v0 >= 0.0f && l.panel.v0 > l.tab.v1;
        for (const Box& b : l.rows)
            inside = inside && b.u0 >= l.panel.u0 && b.u1 <= l.panel.u1 && b.v0 >= l.panel.v0 && b.v1 <= l.panel.v1;
        const Box& r2 = l.rows[2];
        const int onTab = HitAt(l, false, (l.tab.u0 + l.tab.u1) / 2, (l.tab.v0 + l.tab.v1) / 2);
        const int onRow = HitAt(l, true, (r2.u0 + r2.u1) / 2, (r2.v0 + r2.v1) / 2);
        const int closedRow = HitAt(l, false, (r2.u0 + r2.u1) / 2, (r2.v0 + r2.v1) / 2);
        const int onClose = HitAt(l, true, (l.close.u0 + l.close.u1) / 2, (l.close.v0 + l.close.v1) / 2);
        const int game = HitAt(l, true, 0.3f, 0.5f);
        Check(inside && onTab == kTab && onRow == 2 && closedRow == kNothing && onClose == kClose && game == kNothing, "5",
              "inside the picture " + std::to_string(inside) + "; the tab " + std::to_string(onTab) + ", row 2 open " + std::to_string(onRow) + ", closed " +
                  std::to_string(closedRow) + ", close " + std::to_string(onClose) + ", the game's picture " + std::to_string(game));
    }
    {
        const Layout l = LayoutFor(RowsOn(1).size());
        const float tu = (l.tab.u0 + l.tab.u1) / 2, tv = (l.tab.v0 + l.tab.v1) / 2;
        const Box& r0 = l.rows[0];
        Press p;
        const Did a = Step(p, true, l, false, true, tu, tv);
        const Did b = Step(p, true, l, false, true, 0.3f, 0.5f);  // (held, slid off)
        const Did c = Step(p, false, l, false, true, 0.3f, 0.5f);
        const bool tab = a.take && a.toggleOpen && b.take && !b.toggleOpen && c.take;
        Press q;
        const Did d = Step(q, true, l, true, true, 0.3f, 0.5f);
        const Did e = Step(q, true, l, true, true, (r0.u0 + r0.u1) / 2, (r0.v0 + r0.v1) / 2);
        const Did f = Step(q, false, l, true, true, (r0.u0 + r0.u1) / 2, (r0.v0 + r0.v1) / 2);
        const bool game = !d.take && !e.take && e.row < 0 && !f.take;
        Press r;
        const Did g = Step(r, true, l, true, true, (r0.u0 + r0.u1) / 2, (r0.v0 + r0.v1) / 2);
        const Did h = Step(r, true, l, true, true, l.panel.u0 + 0.001f, l.panel.v1 - 0.001f);
        Press s;
        const Did i = Step(s, true, l, true, true, l.panel.u0 + 0.001f, l.panel.v1 - 0.001f);
        Press t;
        const Did j = Step(t, true, l, true, false, tu, tv);
        const bool row = g.take && g.row == 0 && h.take && h.row < 0 && i.take && i.row < 0 && !i.close && !j.take && !j.toggleOpen;
        Check(tab && game && row, "6",
              "the tab's press and release the panel's " + std::to_string(tab) + "; a press on the game's picture the game's to its release " +
                  std::to_string(game) + "; a row's click once, the panel's edge the panel's, nothing while the flat screen's not up " + std::to_string(row));
    }
    {
        // The panel's own words: none of the words the mod reads in a weapon.txt line (its strstr finds them anywhere on it) is in one, nor one in another.
        std::ifstream f(argc > 1 ? argv[1] : "src/skin.cpp", std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        const std::string skin = ss.str(), call = "std::strstr(line, \"";
        std::string clash;
        int words = 0;
        for (size_t at = skin.find(call); at != std::string::npos; at = skin.find(call, at + 1)) {
            const size_t from = at + call.size();
            const std::string word = skin.substr(from, skin.find('"', from) - from);
            ++words;
            for (const Row& r : Rows())
                if (r.own && std::string(r.key).find(word) != std::string::npos)
                    clash += " " + word + " in " + r.key;
        }
        for (const Row& a : Rows())
            for (const Row& b : Rows())
                if (&a != &b && std::string(a.key).find(b.key) != std::string::npos)
                    clash += std::string(" ") + b.key + " in " + a.key;
        Check(words > 100 && clash.empty(), "7", std::to_string(words) + " words of the mod's; clashes:" + (clash.empty() ? " none" : clash));
    }
    {
        size_t most = 0, all = 0;
        for (int p = 0; p < kPageCount; ++p)
            most = std::max(most, RowsOn(p).size()), all += RowsOn(p).size();
        const Layout l = LayoutFor(most);
        bool pages = l.pages.size() == static_cast<size_t>(kPageCount) && l.panel.v1 < 1.0f && all == Rows().size();
        for (int p = 0; p < kPageCount; ++p) {
            const Box& b = l.pages[static_cast<size_t>(p)];
            Press press;
            const Did d = Step(press, true, l, true, true, (b.u0 + b.u1) / 2, (b.v0 + b.v1) / 2);
            pages = pages && d.take && d.page == p && d.row < 0 && b.u0 >= l.panel.u0 && b.u1 <= l.panel.u1;
        }
        Check(pages, "8", "each row on a page, the longest (" + std::to_string(most) + " rows) inside the picture, a page's name clicked opens it");
    }
    {
        const std::string gone = "SquadList LogMessage ChatLog TextField Crosshair Hitindicator ScoreAggregator InteractionManager CapturepointManager Nametags";
        const auto all = [](const char*) { return true; };
        const auto none = [](const char*) { return false; };
        const auto gesture = [](const char* k) { return !hudparts::GoneByGesture(k); };
        const auto chat = [](const char* k) { return !hudparts::GoneByGesture(k) || std::string(k) == "panelchat"; };
        const auto noMap = [](const char* k) { return std::string(k) != "panelmap"; };
        bool rows = true;
        for (const hudparts::Part& p : hudparts::kParts)
            rows = rows && RowOf(p.key).page == 1 && RowOf(p.key).fallback == 1;
        const bool same = hudparts::Without("-", all) == "-" && hudparts::Without(gone, gesture) == gone;
        const bool back = hudparts::Without(gone, chat) == "SquadList LogMessage Crosshair Hitindicator ScoreAggregator InteractionManager CapturepointManager Nametags";
        const bool off = hudparts::Without("-", noMap) == "Minimap Compass" && hudparts::Without(gone, none).find("Minimap Compass Ammo Health") != std::string::npos;
        Check(rows && same && back && off, "9", "nothing changed: as the gestures leave it " + std::to_string(same) + "; the chat put back by its own line " +
                                                     std::to_string(back) + "; a part off is left out, none twice " + std::to_string(off));
    }
    {
        using namespace copybutton;
        Button b;
        const bool fresh = b.Shown(0) == kOff && b.NextHow() == kFacing && !b.On();
        b.Ask(b.NextHow(), 1000);
        const bool asked = b.Shown(1500) == kAsked && b.Shown(1000 + kPatience) == kNoAnswer && b.On() && Line(b, 4, true) == "copy 1 1 4 1";
        b.Told(kFacing);
        const bool facing = b.Shown(9999999) == kFacing && b.NextHow() == kBeside;
        b.Told(kBeside);
        const bool beside = b.NextHow() == kOff;
        b.Told(kWaiting);
        const bool waiting = b.On() && b.NextHow() == kOff;
        b.Told(kInUse);
        const bool taken = !b.On() && b.NextHow() == kFacing;
        const bool path = StateIn("GET /copy/state/3 HTTP/1.1") == 3 && StateIn("GET /copy/state/6 HTTP/1.1") == -1 && StateIn("GET /copy/state/12") == -1 &&
                          StateIn("GET /copy HTTP/1.1") == -1;
        const Row& r = RowOf("panelmirror");
        const bool row = r.session && r.page == 3 && Says(r, kWaiting) == "WHEN YOU SPAWN" && Says(r, 99) == "?" && !RowOf("panelcopyfar").session;
        Check(fresh && asked && facing && beside && waiting && taken && path && row, "10",
              "off " + std::to_string(fresh) + ", asked, unanswered " + std::to_string(asked) + ", facing " + std::to_string(facing) + ", beside " + std::to_string(beside) +
                  ", waiting " + std::to_string(waiting) + ", another's " + std::to_string(taken) + "; the answer's path " + std::to_string(path) + "; the row " + std::to_string(row));
    }
    return g_failed;
}
