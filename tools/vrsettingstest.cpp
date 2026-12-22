// The in-VR settings panel (src/vrsettings.h, #26), without the game. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the rows: each a weapon.txt word the mod reads (skin.cpp's own strstr for it), its fallback the mod's own value with no line
//   2  values from the file's text: a row's line wins, a line only containing the word elsewhere doesn't, past the 1023 bytes the mod reads doesn't
//   3  setting a row: its line replaced in place, a second line of it dropped, others as they were, CRLF kept; a missing one put at the top
//   4  a click: a switch flips, a number goes to its next step and round to the first
//   5  the layout: the tab at the top right, rows under it inside the panel, inside the picture; where a click lands
//   6  the trigger: a press on the tab opens it and the game gets neither its press nor its release; one on the game's picture is the game's to its
//      release even if it ends on the panel; a press on the open panel off a row is the panel's (nothing done)
// Usage: vrsettingstest [path to src\skin.cpp]
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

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
            if (skin.find(std::string("std::strstr(line, \"") + r.key + "\")") == std::string::npos)
                missing += std::string(" ") + r.key;
        const bool fallbacks = RowOf("hitpulse").fallback == 1 && RowOf("gamerumble").fallback == 1 && RowOf("menuwide").fallback == 1 &&
                               RowOf("steadyhands").fallback == 1 && RowOf("turnspeed").fallback == 15;
        Check(!skin.empty() && missing.empty() && fallbacks && Rows().size() == 5, "1",
              "skin.cpp read " + std::to_string(skin.size()) + " bytes; rows its reader doesn't know:" + (missing.empty() ? " none" : missing) +
                  "; fallbacks the mod's (switches on, turn speed bf3vr.ini's 15) " + std::to_string(fallbacks));
    }
    {
        const std::string text = "standin 1\r\n# hitpulse 0 is a comment\r\nhitpulse 0\r\nturnspeed 30\r\n";
        std::string longText(1100, '#');
        longText += "\nhitpulse 0\n";
        const int hp = ValueIn(text, RowOf("hitpulse")), ts = ValueIn(text, RowOf("turnspeed")), gr = ValueIn(text, RowOf("gamerumble")),
                  late = ValueIn(longText, RowOf("hitpulse"));
        Check(hp == 0 && ts == 30 && gr == 1 && late == 1, "2",
              "hitpulse " + std::to_string(hp) + ", turnspeed " + std::to_string(ts) + ", gamerumble (no line) " + std::to_string(gr) +
                  ", a line past the 1023 bytes read " + std::to_string(late));
    }
    {
        const std::string text = "standin 1\r\nhitpulse 0\r\nmp7 1\r\nhitpulse 1\r\n";
        const std::string set = Set(text, RowOf("hitpulse"), 1);
        const std::string added = Set("standin 1\nmp7 1\n", RowOf("turnspeed"), 45);
        const bool inPlace = set == "standin 1\r\nhitpulse 1\r\nmp7 1\r\n";
        const bool top = added == "turnspeed 45\nstandin 1\nmp7 1\n";
        const bool readBack = ValueIn(set, RowOf("hitpulse")) == 1 && ValueIn(added, RowOf("turnspeed")) == 45;
        Check(inPlace && top && readBack, "3",
              "in place, the second dropped, CRLF kept " + std::to_string(inPlace) + "; a missing one at the top " + std::to_string(top) + "; read back " +
                  std::to_string(readBack));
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
        const Layout l = LayoutFor(Rows().size());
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
        const Layout l = LayoutFor(Rows().size());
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
    return g_failed;
}
