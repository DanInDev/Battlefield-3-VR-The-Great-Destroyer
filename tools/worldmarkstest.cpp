// The rest of the HUD where it belongs (src/worldmarks.h, src/textpic.h; the owner 2026-12-16, issue #100), without the game. Each check prints PASS or
// FAIL; the exit code is the number failed.
//   1  the lines: people (percent-encoded too, a broken one skipped; the most the Lua tells fit the bridge's room, one cut short known), a hit's place, a kill's word, the prompt and its name; broken ones refused
//   2  people: carried between two tellings without a jump, a new life far off not slid across the map, faded in and out, gone when nothing is told; one gone
//      while nothing was drawn never shown at the next look
//   3  hits: a mark whole at once and gone in time; a kill turns its enemy's mark red, its own late hit adds none; two enemies, two marks
//   4  points: a kill and its headshot one sum, a later one a new sum; its words
//   5  the panel beside the barrel: on the holding hand's side as seen, its near edge behind the barrel and that part alone hidden, from both eyes;
//      nothing in front of the gun hidden; the same for the left hand
//   6  sizes: a panel at a place keeps its size in the view, none behind the head
//   7  pictures: a person's arrowhead points down; the hit's strokes leave the middle open; words drawn, against the side asked for
// Usage: worldmarkstest

#include "../src/bridgeline.h"
#include "../src/textpic.h"
#include "../src/worldmarks.h"

#include <cstdarg>
#include <cstdio>
#include <vector>

namespace {

using namespace worldmarks;

int g_failed = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    g_failed += !ok;
}
bool Close(float a, float b, float tolerance) { return std::fabs(a - b) <= tolerance; }

void Lines() {
    printf("1  the lines\n");
    People p;
    Check(ParsePeople("S%2C3%2C1.5%2C2%2C-3_junk_E,7,10,20,30 HTTP/1.1", p) && p.count == 2 && p.item[0].kind == 'S' && p.item[0].id == 3 && Close(p.item[0].pos[2], -3, 1e-4f) &&
              p.item[1].kind == 'E' && Close(p.item[1].pos[2], 30, 1e-4f),
          "a squad mate and an enemy read, the broken one skipped: %d", p.count);
    Check(ParsePeople("- HTTP/1.1", p) && p.count == 0, "\"-\": nobody");
    Check(!ParsePeople("X,1,2,3,4 HTTP/1.1", p), "an unknown kind refused");
    // The Lua's most (worldmarks.lua: 40), each as long as they come, every comma as VU's HTTP call sends it, with its headers.
    std::string full = "GET /people/";
    for (int i = 0; i < 40; ++i)
        full += std::string(i ? "_" : "") + "T%2C" + std::to_string(200 + i) + "%2C-1234.56%2C-123.45%2C-1234.56";
    const size_t line = full.size();
    full += " HTTP/1.1\r\n";
    Check(ParsePeople(full.c_str() + 12, p) && p.count == 40 && Close(p.item[39].pos[2], -1234.56f, 0.01f) && full.size() + 512 < bridgeline::kMost,
          "40 people, %zu characters: all read, and room for the headers", line);
    const std::string cut(bridgeline::kMost - 1, 'x'), ended = "GET /pose HTTP/1.1\r\n" + std::string(bridgeline::kMost, 'h');
    Check(bridgeline::Cut(cut.c_str(), cut.size()) && !bridgeline::Cut(ended.substr(0, bridgeline::kMost - 1).c_str(), bridgeline::kMost - 1) &&
              !bridgeline::Cut("GET /gun", 8),
          "a line with its end missing known; long headers after a whole line, and a short one, are not that");
    Check(ParsePeople("D,4,1,2,3_T,5,4,5,6 HTTP/1.1", p) && p.count == 2 && p.item[0].kind == 'D' && p.item[0].id == 4, "a teammate down (D) read");
    {
        unsigned char rgba[kMark * kMark * 4];
        RevivePicture(kReviveInk, rgba);
        const auto alpha = [&](int x, int y) { return rgba[(y * kMark + x) * 4 + 3]; };
        Check(alpha(32, 32) == 255 && alpha(32, 20) == 255 && alpha(20, 20) < 255 && alpha(32, 5) == 255 && alpha(1, 1) == 0,
              "the revive mark: a cross in a ring (middle %d, arm %d, between %d, ring %d, corner %d)", alpha(32, 32), alpha(32, 20), alpha(20, 20),
              alpha(32, 5), alpha(1, 1));
    }
    float at[3];
    char word = 0;
    Check(ParsePoint("-166.9_65.07_-509.5 HTTP/1.1", at) && Close(at[0], -166.9f, 1e-3f) && Close(at[2], -509.5f, 1e-3f), "a hit's place");
    Check(ParsePoint("1_2_3_h HTTP/1.1", at, &word) && word == 'h', "a headshot's kill");
    Check(!ParsePoint("1_2 HTTP/1.1", at) && !ParsePoint("nan_1_2 HTTP/1.1", at), "half a place and no number refused");
    Prompt q;
    bool ok = ParsePrompt("V_1_2_3_BMP2 HTTP/1.1", q);
    Check(ok && q.kind == 'V' && Words(q) == "Enter BMP-2M" && std::string(Button(q, false)) == "Y", "a vehicle (y_menu 0): %s %s", Button(q, false), Words(q).c_str());
    Check(std::string(Button(q)) == "X", "a vehicle with y_menu (the default, #128): X, the interact");
    Prompt mcom;
    Check(ParsePrompt("M_1_2_3_ HTTP/1.1", mcom) && std::string(Button(mcom)) == "X" && std::string(Button(mcom, false)) == "Y",
          "an M-COM: X with y_menu (it said Y, the menu), Y without (#128)");
    ok = ParsePrompt("K_1_2_3_ HTTP/1.1", q);
    Check(ok && std::string(Button(q)) == "X", "a kit: %s %s", Button(q), Words(q).c_str());
    Check(ParsePrompt("V_1_2_3_A_B%22%25 HTTP/1.1", q) && q.name == "A B", "a name kept to letters: \"%s\"", q.name.c_str());
    Check(ParsePrompt("- HTTP/1.1", q) && q.kind == 0 && !ParsePrompt("Z_1_2_3_x", q), "none, and an unknown kind refused");
}

People One(char kind, int id, float x) {
    People p;
    p.count = 1;
    p.item[0].kind = kind, p.item[0].id = id, p.item[0].pos[0] = x;
    return p;
}

void Crowds() {
    printf("2  people between tellings\n");
    Crowd c;
    Crowd::Shown s[kMostPeople];
    uint64_t t = 1000;
    c.Tell(One('T', 4, 0.0f), t);
    c.Now(t, 0.01f, s);
    float most = 0.0f, last = 0.0f;
    // A soldier running at 5 m/s, told every 100 ms, drawn at 90 a second.
    for (int i = 1; i <= 180; ++i) {
        const uint64_t now = t + i * 11;
        if (i % 9 == 0)
            c.Tell(One('T', 4, (now - t) * 0.005f), now);
        const int n = c.Now(now, 0.011f, s);
        if (i > 20)
            most = std::fmax(most, std::fabs(s[0].pos[0] - last));
        last = s[0].pos[0];
        if (n != 1)
            most = 99.0f;
    }
    Check(most > 0.02f && most < 0.09f, "the largest step between frames %.3f m (5 m/s: 0.055 a frame)", most);
    Check(Close(s[0].level, 1.0f, 1e-4f), "faded in");
    c.Tell(One('T', 4, 500.0f), 3000);
    c.Now(3001, 0.011f, s);
    Check(Close(s[0].pos[0], 500.0f, 0.01f), "a new life 490 m off: there at once (%.1f)", s[0].pos[0]);
    People none;
    c.Tell(none, 3100);
    c.Now(3110, 0.05f, s);
    Check(s[0].level > 0.1f && s[0].level < 0.9f, "no longer told: fading (%.2f)", s[0].level);
    Check(c.Now(3400, 0.3f, s) == 0, "and gone");
    c.Tell(One('E', 9, 1.0f), 4000);
    c.Now(4010, 0.2f, s);
    c.Now(8000, 0.3f, s);
    Check(c.Now(8010, 0.1f, s) == 0, "nothing told for 4 s: gone");
    // Drawn, then the hand down (nothing drawn, still told every 0.5 s): the enemy long gone by the next look isn't flashed where they were.
    Crowd away;
    away.Tell(One('E', 9, 1.0f), 10000);
    away.Now(10010, 0.5f, s);
    away.Tell(One('T', 4, 2.0f), 10500);
    const int soon = away.Now(10510, 0.011f, s);
    for (uint64_t now = 11000; now <= 20000; now += 500)
        away.Tell(One('T', 4, 2.0f), now);
    const int later = away.Now(20010, 0.011f, s);
    Check(soon == 2 && later == 1 && s[0].id == 4, "no longer told while drawn: fading (%d shown); gone while nothing was drawn: not shown at the next look (%d)", soon, later);
}

int Alive(Hits& h, uint64_t now, int* kills = nullptr) {
    int n = 0;
    for (int i = 0; i < Hits::kMost; ++i)
        if (h.Level(i, now) > 0.0f) {
            ++n;
            if (kills && h.At(i).kill)
                ++*kills;
        }
    return n;
}

void Marks() {
    printf("3  hits\n");
    Hits h;
    const float a[3] = {0, 1, 0}, b[3] = {5, 1, 0}, a2[3] = {0.3f, 1.4f, 0};
    h.Add(a, false, 100);
    Check(Alive(h, 100) == 1 && Close(h.Level(0, 100), 1.0f, 1e-4f), "whole at once");
    Check(h.Level(0, 100 + kHitMs - 50) < 0.5f && Alive(h, 100 + kHitMs) == 0, "faded and gone after %d ms", static_cast<int>(kHitMs));
    h.Add(a, false, 1000), h.Add(b, false, 1010), h.Add(a2, true, 1020);
    int kills = 0;
    Check(Alive(h, 1030, &kills) == 2 && kills == 1, "two enemies, one killed: two marks, one red");
    h.Add(a2, false, 1040);
    kills = 0;
    Check(Alive(h, 1050, &kills) == 2 && kills == 1, "the kill's own hit told after it: no third");
    for (int i = 0; i < 30; ++i)
        h.Add(b, false, 2000 + i);
    Check(Alive(h, 2030) == Hits::kMost && h.Any(), "thirty at once: the newest %d", Hits::kMost);
}

void Points() {
    printf("4  points\n");
    Score s;
    Check(s.Level(5) == 0.0f, "none yet");
    s.Add(100, 1000), s.Add(10, 1000), s.Kill(true, 1020);
    Check(s.Big() == "+110" && s.Small() == "HEADSHOT" && Close(s.Level(1200), 1.0f, 1e-4f), "a headshot: %s %s", s.Big().c_str(), s.Small().c_str());
    s.Add(100, 2000), s.Kill(false, 2010);
    Check(s.Big() == "+210" && s.Small() == "2 KILLS", "another within its time: %s %s", s.Big().c_str(), s.Small().c_str());
    Check(s.Level(2010 + Score::kShow) == 0.0f, "gone after %d ms", static_cast<int>(Score::kShow));
    s.Add(50, 9000);
    Check(s.Big() == "+50" && s.Small().empty(), "a flag's later: %s alone", s.Big().c_str());
    // (#104: the reason for points other than a kill's, by the game's StatEvent)
    s.Add(100, 20000, 63);
    Check(s.Big() == "+100" && s.Small() == "REVIVE", "a revive: %s %s", s.Big().c_str(), s.Small().c_str());
    s.Add(10, 30000, 70), s.Add(10, 30500, 70);
    Check(s.Big() == "+20" && s.Small() == "RESUPPLY", "two resupplies together: %s %s", s.Big().c_str(), s.Small().c_str());
    s.Add(200, 40000, 80), s.Add(50, 40100, 81);
    Check(s.Big() == "+250" && s.Small() == "CAPTURE ASSIST", "a capture and its assist: the last said, %s %s", s.Big().c_str(), s.Small().c_str());
    s.Add(20, 50000, 73), s.Add(100, 50100, 0), s.Kill(false, 50100);
    Check(s.Big() == "+120" && s.Small() == "KILL", "an assist then a kill: the kill's word, %s %s", s.Big().c_str(), s.Small().c_str());
    s.Add(30, 60000, 57);
    Check(s.Small() == "SPOT ASSIST", "a spot: %s", s.Small().c_str());
    s.Add(25, 70000, 9999), s.Add(5, 70000, -1);
    Check(s.Big() == "+30" && s.Small().empty(), "an unknown reason, or none told: the points alone");
    {
        // (#127: the column, each event a line, the newest flying in on top)
        Score c;
        Score::Placed col[Score::kLines + 1];
        c.Add(100, 1000), c.Add(10, 1000), c.Kill(true, 1020);
        int n = c.Column(1020, col);
        Check(n == 1 && col[0].text == "HEADSHOT +110" && col[0].fly < 0.3f, "a headshot's points and word one line, just flying in: %s (%.2f)", n ? col[0].text.c_str() : "-", n ? col[0].fly : 0.0f);
        n = c.Column(1300, col);
        Check(n == 1 && col[0].fly == 1.0f && col[0].slot == 0.0f && col[0].alpha == 1.0f, "in place after %d ms", static_cast<int>(Score::kFly));
        c.Add(25, 1500, 59);
        n = c.Column(1500, col);
        Check(n == 2 && col[0].text == "SUPPRESSION ASSIST +25" && col[0].alpha == 0.0f && col[1].slot == 0.0f, "a new one comes on top; the older not moved yet");
        n = c.Column(1590, col);
        Check(n == 2 && col[1].slot > 0.5f && col[1].slot < 1.0f && col[0].fly > 0.5f && col[0].fly < 1.0f, "halfway: the older %.2f lines down, the new %.2f in", n == 2 ? col[1].slot : 0.0f, n ? col[0].fly : 0.0f);
        c.Kill(false, 2000), c.Add(100, 2050);
        c.Add(10, 2500, 70), c.Add(10, 2700, 70);
        n = c.Column(3000, col);
        Check(n == 4 && col[0].text == "RESUPPLY +20" && col[1].text == "KILL +100" && col[3].text == "HEADSHOT +110" && col[3].slot == 3.0f,
              "a kill's word first then its points one line; a resupply again adds to its line: %s / %s / %s / %s", col[0].text.c_str(), col[1].text.c_str(),
              col[2].text.c_str(), col[3].text.c_str());
        c.Add(50, 3100, 80);
        n = c.Column(3100 + Score::kFly / 2, col);
        Check(n == 5 && col[4].text == "HEADSHOT +110" && col[4].alpha > 0.2f && col[4].alpha < 0.8f && col[4].slot > 3.0f, "a fifth pushes the oldest out, fading (%.2f)", n == 5 ? col[4].alpha : -1.0f);
        c.Add(20, 3400, 81);
        n = c.Column(3700, col);
        Check(n == 5 && col[4].text == "SUPPRESSION ASSIST +25" && col[4].alpha == 0.0f, "a sixth: the oldest gone, the next one out");
        Check(c.Column(3400 + Score::kShow, col) == 0 && c.Big() == "+325", "the column gone with the sum (%s)", c.Big().c_str());
        {
            // (The owner, 2026-12-27: up at least twice the 2 s they had, the VR settings' seconds; a later sum never takes a line away early.)
            Score t;
            t.Add(100, 1000, 63);
            Check(Score::kShow >= 4000 && t.Level(1000 + 3500) == 1.0f && t.Level(1000 + Score::kShow) == 0.0f, "up %d ms by default", static_cast<int>(Score::kShow));
            t.Add(10, 4000, 70);
            n = t.Column(4300, col);
            Check(n == 2 && t.Big() == "+10" && t.Level(4010) == 1.0f && col[0].text == "RESUPPLY +10" && col[1].text == "REVIVE +100",
                  "a new sum 3 s on: %s, the earlier line still under it, not faded in again", t.Big().c_str());
            t.Add(10, 6000, 70);
            n = t.Column(6300, col);
            Check(n == 2 && col[0].text == "RESUPPLY +10" && col[1].text == "RESUPPLY +10", "the first line's time over: gone at the next sum; the same reason in a new sum its own line");
            Score u;
            u.SetShow(10000), u.Add(100, 1000);
            Check(u.Level(10500) == 1.0f && u.Level(11000) == 0.0f, "set to 10 s");
            u.SetShow(0), u.Add(100, 20000);
            Check(u.Level(20500) == 1.0f && u.Level(21000) == 0.0f, "never under a second");
        }
        Score fresh;
        fresh.Add(100, 10);
        n = fresh.Column(200, col);
        Check(n == 1 && col[0].text == "+100", "points with no word: the number alone");
    }
    Check(std::string(Reason(0)).empty() && std::string(Reason(50)).empty() && std::string(Reason(63)) == "REVIVE" &&
              std::string(Reason(80)) == "FLAG CAPTURED" && std::string(Reason(88)) == "M-COM DESTROYED",
          "the kill's and headshot's own say nothing; the rest their words");
}

void Notices() {
    printf("4b a gun the hands don't fully know (#107)\n");
    Notice n;
    n.Hands("G36C", "", 1000);
    Check(n.Level(1500) == 0.0f, "a gun that's done: nothing");
    n.Hands("SVD", "GAME RELOAD ONLY", 2000);
    Check(Close(n.Level(2500), 1.0f, 1e-4f) && n.Big() == "SVD" && n.Small() == "GAME RELOAD ONLY", "the SVD drawn: %s %s", n.Big().c_str(), n.Small().c_str());
    n.Hands("SVD", "GAME RELOAD ONLY", 2100);
    Check(n.Level(2000 + Notice::kShow) == 0.0f, "held on: gone after %d ms", static_cast<int>(Notice::kShow));
    n.Hands("M1911", "", 9000), n.Hands("SVD", "GAME RELOAD ONLY", 10000);
    Check(n.Level(10500) == 0.0f, "back to it within a minute: not said again");
    n.Hands("M9", "HAND RELOAD UNTRIED", 11000);
    Check(n.Level(11500) > 0.9f && n.Small() == "HAND RELOAD UNTRIED", "another gun: said");
    n.Hands("", "", 20000), n.Hands("SVD", "GAME RELOAD ONLY", 2000 + Notice::kAgain + 1);
    Check(n.Level(2000 + Notice::kAgain + 500) > 0.9f, "the SVD after a minute: said again");
    // A grab for a magazine with none left (the owner, 2026-12-22): said at once over any gun's notice, kept up while the squeezes go on.
    Notice e;
    e.Hands("SVD", "GAME RELOAD ONLY", 50000);
    e.Say("NO MAGAZINES", "the pouch is empty", 50500);
    Check(e.Big() == "NO MAGAZINES" && e.Small() == "the pouch is empty" && e.Level(50500 + 80) > 0.9f, "empty: said over the SVD's");
    e.Say("NO MAGAZINES", "the pouch is empty", 52500);
    Check(e.Level(50500 + Notice::kShow + 100) > 0.9f && e.Level(52500 + Notice::kShow) == 0.0f, "squeezed again: kept up, gone kShow after the last");
    std::vector<unsigned char> emptyCover;
    const int empty = textpic::Draw(emptyCover, 256, 128, "NO MAGAZINES", 8, 248, 20, kNoticeBig, textpic::Align::kLeft);
    Check(empty > 0 && empty <= 240, "\"NO MAGAZINES\" fits the panel (%d px)", empty);
    // The longest name and words fit the 256-wide panel between its margins at the notice's sizes.
    std::vector<unsigned char> cover;
    const int name = textpic::Draw(cover, 256, 128, "ACW-R (ACR)", 8, 248, 20, kNoticeBig, textpic::Align::kLeft);
    cover.clear();
    const int words = textpic::Draw(cover, 256, 128, "HAND RELOAD UNTRIED", 10, 246, 84, kNoticeSmall, textpic::Align::kLeft);
    // (#123: the longest of the points' reasons at the points' own size: made smaller to fit, inside the panel's margins, nothing past them)
    for (const char* reason : {"SUPPRESSION ASSIST", "EXPLOSIVE DESTROYED", "NEUTRALIZE ASSIST", "FLAG NEUTRALIZED"}) {
        std::vector<unsigned char> c;
        const int wide = textpic::Draw(c, 256, 128, reason, 10, 246, 80, 36, textpic::Align::kLeft);
        int inkLeft = 256, inkRight = -1;
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 256; ++x)
                if (c[y * 256 + x] > 64)
                    inkLeft = x < inkLeft ? x : inkLeft, inkRight = x > inkRight ? x : inkRight;
        Check(wide > 150 && wide <= 236 && inkLeft >= 9 && inkRight <= 247, "\"%s\" fits: %d pixels, ink from %d to %d", reason, wide, inkLeft, inkRight);
    }
    Check(name > 0 && name <= 240 && words > 0 && words <= 236, "\"ACW-R (ACR)\" %d and \"HAND RELOAD UNTRIED\" %d pixels: inside the panel", name, words);
}

void Beside() {
    printf("5  beside the barrel\n");
    // Eyes at the origin looking along -z; a rifle held at the shoulder, its muzzle 80 cm ahead, 12 cm down.
    const V3 muzzle{0.05f, -0.12f, -0.80f}, eyes[2] = {{-0.032f, 0, 0}, {0.032f, 0, 0}};
    V3 back{0.02f, 0.04f, 1.0f};
    const float l = std::sqrt(back.x * back.x + back.y * back.y + back.z * back.z);
    back = {back.x / l, back.y / l, back.z / l};
    for (int hand = 1; hand >= 0; --hand) {
        const wristpanel::Quad q = ScoreQuad(muzzle, back, {0, 0, 0}, hand, 0.78f, 0.5f);
        Check((q.centre.x > muzzle.x) == (hand == 1) && std::fabs(q.centre.x - muzzle.x) > 0.03f, "the %s hand's: its middle %.0f mm to the %s", hand ? "right" : "left",
              1000 * std::fabs(q.centre.x - muzzle.x), q.centre.x > muzzle.x ? "right" : "left");
        for (int e = 0; e < 2; ++e) {
            int hidden = 0, hiddenFar = 0, all = 0;
            for (int y = 0; y < 20; ++y)
                for (int x = 0; x < 40; ++x) {
                    const float u = (x + 0.5f) / 40 - 0.5f, v = 0.5f - (y + 0.5f) / 20;
                    const V3 p{q.centre.x + q.right.x * q.width * u + q.up.x * q.height * v, q.centre.y + q.right.y * q.width * u + q.up.y * q.height * v,
                               q.centre.z + q.right.z * q.width * u + q.up.z * q.height * v};
                    const bool gone = SeenPast(eyes[e], p, muzzle, back, 0.78f) < 0.5f;
                    hidden += gone, ++all;
                    hiddenFar += gone && (hand ? u > 0.25f : u < -0.25f);
                }
            Check(hidden * 100 > all * 3 && hidden * 100 < all * 45 && hiddenFar == 0, "  the %s eye: %d percent behind the gun, its outer quarter: %d", e ? "right" : "left",
                  hidden * 100 / all, hiddenFar);
        }
    }
    // Held out at arm's length, the stock between the eyes and the barrel's end (the bench's one-handed hold): hidden by the stock too.
    const V3 far_{0.02f, -0.10f, -1.15f}, level{0, 0, 1};
    Check(SeenPast({0, 0, 0}, {0.03f, -0.13f, -1.20f}, far_, level, 0.78f) < 0.01f, "the gun held out: what its stock covers hidden");
    Check(SeenPast({0, 0, 0}, {0.0f, 0.0f, -5.0f}, {0, -0.06f, -0.6f}, level, 0.78f) > 0.99f, "the stock at the cheek, looking along the sights: nothing hidden");
    Check(SeenPast({0, 0, 0}, {0.05f, -0.12f, -0.5f}, muzzle, {0, 0, -1}, 0.78f) > 0.99f, "a point nearer than the gun: seen");
    float s = 0.0f;
    Check(Close(Apart({0, 0, 0}, {0, 0, -2}, {-1, 0.3f, -1}, {1, 0.3f, -1}, &s), 0.3f, 1e-4f) && Close(s, 0.5f, 1e-4f), "two crossing stretches 0.3 apart, half way along");
}

void Sizes() {
    printf("6  sizes\n");
    const Pose head;
    wristpanel::Quad a, b;
    const bool both = QuadAt(head, {0, 0, -5}, 2.0f, 1.0f, 0.5f, a) && QuadAt(head, {0, 0, -50}, 2.0f, 1.0f, 0.5f, b);
    Check(both && Close(a.width / 5, b.width / 50, 1e-5f), "2 degrees at 5 m and at 50: %.2f and %.2f m",
          a.width, b.width);
    Check(!QuadAt(head, {0, 0, 5}, 2.0f, 1.0f, 0.5f, a) && !QuadAt(head, {0, 0, -0.2f}, 2.0f, 1.0f, 0.5f, a), "none behind the head or in the face");
    Check(PersonDegrees(5) > PersonDegrees(60) && Close(PersonDegrees(300), 1.1f, 1e-4f), "a person's %.2f degrees at 5 m, %.2f at 60, never under 1.1", PersonDegrees(5), PersonDegrees(60));
}

void Pictures() {
    printf("7  pictures\n");
    static unsigned char rgba[kMark * kMark * 4];
    const auto alpha = [&](int x, int y) { return static_cast<int>(rgba[(y * kMark + x) * 4 + 3]); };
    PersonPicture(kEnemyInk, rgba);
    Check(alpha(32, 48) > 200 && alpha(14, 14) > 200 && alpha(14, 48) == 0 && alpha(0, 0) == 0, "an arrowhead, wide above, its point below");
    HitPicture(kHitInk, rgba);
    Check(alpha(32, 32) == 0 && alpha(46, 46) > 200 && alpha(18, 46) > 200 && alpha(32, 6) == 0, "four strokes, the middle open");
    std::vector<unsigned char> cover, out;
    const int w = textpic::Draw(cover, 256, 128, "+110", 8, 248, 6, 72, textpic::Align::kLeft);
    int left = 256, right = 0;
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 256; ++x)
            if (cover[y * 256 + x] > 128)
                left = x < left ? x : left, right = x > right ? x : right;
    Check(w > 80 && w < 240 && left >= 8 && left < 24 && right < 8 + w + 2, "\"+110\" %d pixels wide, drawn from %d to %d", w, left, right);
    const unsigned char ink[3] = {255, 255, 255};
    textpic::Ink(cover, 256, 128, ink, 3, out);
    int bright = 0, dark = 0;
    for (size_t i = 0; i < out.size(); i += 4)
        bright += out[i] > 200, dark += out[i] < 20 && out[i + 3] > 100;
    Check(bright > 500 && dark > 300, "inked with a dark edge: %d bright pixels, %d dark", bright, dark);
}

}  // namespace

int main() {
    printf("worldmarkstest: the rest of the HUD where it belongs (#100)\n");
    Lines();
    Crowds();
    Marks();
    Points();
    Notices();
    Beside();
    Sizes();
    Pictures();
    printf("%s (%d failed)\n", g_failed ? "FAIL" : "PASS", g_failed);
    return g_failed;
}
