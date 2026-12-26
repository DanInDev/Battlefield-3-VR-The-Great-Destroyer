// The light and laser button (src/lightbutton.h, src/kaffarovwords.h, the key in src/keybind.h) without the game:
//   W1-W4  the words: each its own, off without its line and with the file gone, clamped, none inside another ("lightbuttontest", "sound lightswitch")
//   T1-T4  the table: one row a gun, each number the gun's own in recoilguns.h; every campaign laser's beam (laserrows.h) starting at its row's module;
//          the light's box and the laser's where the hand can reach them; with the guns' shapes (build\guns, or the folder given: SKIP without) every module
//          on its gun's surface
//   G1-G12 the press: by either hand, on both kinds of module, on a rolled one; settled, or quicker than that; a fist closing with the pull none; from too
//          far none (said once); a trigger held from before, or from out of sight, none; one pull one press; the front hand's tap only with "lightbutton 2"
//          and only a tap; no module drawn none; each refusal, by its word
//   L1-L5  the light against the gun's own parts, which the same trigger takes (handmag.cpp itself): each gun's own hand on its handle, either hand's,
//          over and under, keeps the handle (the G36C's, which folds out with the hand on it, out and still folded); a hand at the module's front has the
//          light on every gun; how much of each light's reach the handle still has;
//          the Saiga 12K played through, the pull at its laser and the next at its handle; a pull is whose it was till it's let go of
//   K1     the key: the game's T by its own concept, the player's own if moved
//   S1     the sources: the hooks, one line each, where they must stand (run from the project's folder)
// Usage: lightbuttontest [the shapes' folder]. The exit code is the number of failed checks.

#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/asvalrows.h"
#include "../src/f2000rows.h"
#include "../src/g36crows.h"
#include "../src/gunshape.h"
#include "../src/handmag.h"
#include "../src/kaffarovwords.h"
#include "../src/keybind.h"
#include "../src/laserrows.h"
#include "../src/lightbutton.h"
#include "../src/m249rows.h"
#include "../src/magposes.h"
#include "../src/mp7rows.h"
#include "../src/p90rows.h"
#include "../src/pkprows.h"
#include "../src/recoilguns.h"
#include "../src/saiga12krows.h"
#include "../src/scarhrows.h"
#include "../src/sg553rows.h"
#include "../src/sidelever.h"

namespace {

using namespace lightbutton;
int g_failed = 0, g_counted = 0;
void Check(const char* id, bool pass, const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s %-4s %s\n", pass ? "PASS" : "FAIL", id, text);
}

// ---- the words ----
void Read(std::initializer_list<const char*> lines) {
    kaffarov::BeginWords();
    for (const char* l : lines)
        kaffarov::WeaponLine(l);
    kaffarov::EndWords();
}
void WordRows() {
    thermallook::g_on = false;  // (weapon.txt "thermal 0": with no line the night sight's look is on, and its lens with it: W5)
    Check("W1", kDefaultMode == 0 && Mode() == 0 && !kitshoulders::On() && !moresights::g_rx01 && !moresights::g_m145 && !moresights::g_irnv, "all off at the start");
    Read({"lightbutton 1", "kitshoulders 1", "rx01guns 1", "m145sight 1", "irnvsight"});
    const bool on = Mode() == 1 && g_click && kitshoulders::On() && moresights::g_rx01 && moresights::g_m145 && moresights::g_irnv;
    Read({"lightbutton 2", "lightclick 0", "lightbuttontest 3"});
    const bool second = Mode() == 2 && !g_click && g_tests == 3 && !kitshoulders::On() && !moresights::g_rx01 && !moresights::g_m145 && !moresights::g_irnv;
    Read({});
    Check("W2", on && second && Mode() == 0 && g_click && kClickByDefault, "each on by its line and off again once its line is gone; the press is heard unless \"lightclick 0\"");
    thermallook::g_on = true;  // (weapon.txt "thermal": the night sight's look wants its lens)
    Read({"m145sight 1"});
    const bool looked = moresights::g_irnv && moresights::g_m145 && !moresights::g_rx01;
    thermallook::g_on = false;
    Read({});
    Check("W5", looked && !moresights::g_irnv, "the IRNV on dropped guns on with the thermal word alone, and off again with it; no other sight with it");
    g_tests = 0;
    Words w;
    const bool high = ReadWord("lightbutton 9\r", w) && w.mode == 2, low = ReadWord("lightbutton -4", w) && w.mode == 0, bare = ReadWord("lightbutton", w) && w.mode == 1;
    Check("W3", high && low && bare, "9 is 2, -4 is 0, the word alone 1");
    int taken = 0;
    for (const char* l : {"sound lightswitch", "lightmove 1", "nolightbutton 1", "rx01lens 1", "sightlens 10 0 0 0 0", "twoholsters 1", "laserdot 1", "holdlight 1"})
        taken += kaffarov::WeaponLine(l);
    Words t;
    const bool test = ReadWord("lightbuttontest 2", t) && t.tests == 2 && t.mode == 0;
    Check("W4", !taken && test, "no other word's line taken (%d); \"lightbuttontest\" isn't \"lightbutton\"", taken);
}

// ---- the table ----
void TableRows(const wchar_t* folder) {
    int twice = 0, wrong = 0, known = 0;
    std::string which;
    for (const Row& r : kRows) {
        for (const Row& o : kRows)
            twice += &o != &r && o.body == r.body;
        for (const recoilguns::Row& g : recoilguns::kRows)
            if (g.body == r.body && g.body > 1000) {
                ++known;
                if (std::strcmp(g.name, r.name) && std::string(g.name).find(r.name) == std::string::npos)
                    ++wrong, which += std::string(" ") + r.name + "/" + g.name;
            }
    }
    Check("T1", !twice && !wrong && known >= 20, "%d guns, each once; %d of them recoilguns.h's by their body, %d by another name%s", kRowCount, known, wrong, which.c_str());
    int lasers = 0;
    float worst = 0.0f;
    const char* at = "";
    for (const laserrows::LaserRow& l : laserrows::kRows) {
        const Row* row = nullptr;
        for (const Row& r : kRows)
            if (l.body ? r.body == l.body : !std::strcmp(r.name, l.name))
                row = &r;
        const float d = row ? Distance(row->part[1], l.emitter) : 1.0f;
        ++lasers;
        if (d > worst)
            worst = d, at = l.name;
    }
    Check("T2", lasers == laserrows::kRowCount && worst < 0.012f, "all %d campaign lasers' beams start at their row's module: %.1f mm off at most (%s)", lasers, worst * 1000.0f, at);
    int bad = 0;
    for (const Row& r : kRows)
        for (const Part& p : r.part) {
            if (p.kind == kNone)
                continue;
            const float roll = std::sqrt(p.x[0] * p.x[0] + p.x[1] * p.x[1]);
            bad += std::fabs(roll - 1.0f) > 0.002f || p.at[2] < 0.1f || p.at[2] > 1.0f || std::fabs(p.at[0]) > 0.06f || p.at[1] < -0.08f || p.at[1] > 0.13f;
            const float middle[3] = {p.at[0], p.at[1], p.at[2]};
            bad += Distance(p, middle) > 0.02f;
        }
    Check("T3", !bad && RowOf(12768) && RowOf(12768)->part[0].kind == kFlashLight && !RowOf(0) && !RowOf(999), "every module's place and roll sound (%d not)", bad);
    struct Shape {
        unsigned body;
        const wchar_t* file;
    };
    static constexpr Shape kShapes[] = {{12768, L"m416"},  {21585, L"aek971"}, {21723, L"ak74"},  {16188, L"an94"},   {15012, L"asval"},  {17991, L"aks74u"}, {24492, L"rpk"},
                                        {15237, L"kh2002"}, {23064, L"g3a3"},   {18720, L"f2000"}, {17937, L"sg553"},  {15030, L"scarh"},  {17013, L"m16a4"},  {22194, L"m4a1"},
                                        {21105, L"g36c"},   {24186, L"mp7"},    {16398, L"p90"},   {19314, L"ump45"},  {24291, L"m249"},   {23298, L"pkp"},    {27588, L"m240"},
                                        {12246, L"r870"},   {14970, L"saiga12k"}, {13377, L"m1014"}, {12456, L"mk11"}};
    int looked = 0;
    float most = 0.0f;
    const char* mostAt = "";
    for (const Shape& s : kShapes) {
        if (!gunshape::Load((std::wstring(folder) + L"\\" + s.file + L".bin").c_str()))
            continue;
        ++looked;
        for (const Part& p : RowOf(s.body)->part) {
            float d = 0.0f;
            if (p.kind == kNone)
                continue;
            if (!gunshape::Distance(p.at, d))
                d = 1.0f;
            if (d > most)
                most = d, mostAt = RowOf(s.body)->name;
        }
    }
    if (!looked)
        std::printf("SKIP T4   the modules against the guns' shapes: none in %ls\n", folder);
    else
        Check("T4", most < 0.03f, "on %d guns' shapes every module's foot is on the gun: %.1f mm off its surface at most (%s)", looked, most * 1000.0f, mostAt);
}

// ---- the press ----
struct Sim {
    State s;
    In in;
    int presses = 0, refusals = 0, misses = 0;
    Out last;
    Sim() {
        in.nowMs = 10000;
        in.mode = 1;
        in.row = RowOf(21585);  // the AEK-971: a light and a laser on its right side, rolled 9 degrees
        in.drawn[0] = in.drawn[1] = true;
        for (HandIn& h : in.hand) {
            h.read = h.empty = true;
            h.palm[0] = 0.5f, h.palm[1] = -0.5f, h.palm[2] = 0.0f;
        }
        Run(100);
    }
    void Run(int ms) {
        for (int t = 0; t < ms; t += 14) {
            in.nowMs += 14;
            const Out o = Step(s, in);
            presses += o.press, refusals += o.refused, misses += o.missed;
            if (o.press || o.refused || o.missed)
                last = o;
        }
    }
    void At(int side, float x, float y, float z) {
        in.hand[side].palm[0] = x, in.hand[side].palm[1] = y, in.hand[side].palm[2] = z;
    }
    void Pull(int side, float v) { in.hand[side].trigger = v; }
};
void PressRows() {
    for (int side = 0; side < 2; ++side) {
        Sim s;
        s.At(side, -0.09f, 0.07f, 0.66f);
        s.Run(200);
        const int before = s.presses;
        s.Pull(side, 1.0f);
        s.Run(90);
        const int early = s.presses;
        s.Run(600);
        const int one = s.presses;
        s.Pull(side, 0.0f);
        s.Run(300);
        s.Pull(side, 1.0f);
        s.Run(300);
        Check(side ? "G2" : "G1", !before && !early && one == 1 && s.presses == 2 && s.last.side == side && s.last.distance < kReach,
              "the %s hand at the AEK-971's module (%.1f cm off it): one press a pull, 120 ms after it (%d, %d, %d, %d)", side ? "right" : "left", s.last.distance * 100.0f, before,
              early, one, s.presses);
    }
    {
        Sim s;
        s.At(0, -0.09f, 0.07f, 0.66f);
        s.Pull(0, 1.0f);
        s.Run(60);
        s.Pull(0, 0.0f);
        s.Run(60);
        Check("G3", s.presses == 1, "a quick pull of 60 ms, let go before it settles, is one press (%d)", s.presses);
    }
    {
        Sim s;
        s.At(0, -0.09f, 0.07f, 0.66f);
        s.Pull(0, 1.0f);
        s.Run(42);
        s.in.hand[0].squeeze = 0.8f;
        s.Run(400);
        s.Pull(0, 0.0f);
        s.Run(100);
        const int fist = s.presses;
        s.in.hand[0].squeeze = 0.0f;
        s.in.hand[0].empty = false;  // (a magazine, a handle, a grenade in it)
        s.Pull(0, 1.0f);
        s.Run(400);
        Check("G4", !fist && !s.presses, "a fist closing with the pull is none (%d), nor a hand with something in it (%d)", fist, s.presses);
    }
    {
        Sim s;
        s.At(0, -0.25f, 0.07f, 0.66f);
        s.Pull(0, 1.0f);
        s.Run(500);
        const bool close = !s.presses && s.misses == 1 && !s.last.press;
        s.Pull(0, 0.0f);
        s.Run(50);
        s.At(0, -0.8f, 0.07f, 0.66f);
        s.Pull(0, 1.0f);
        s.Run(500);
        Check("G5", close && !s.presses && s.misses == 1, "20 cm off: none, said once; 77 cm off: none and nothing said (%d, %d)", s.presses, s.misses);
    }
    {
        Sim s;
        s.Pull(0, 1.0f);
        s.Run(300);  // (pulled away from the gun, then brought to the module)
        s.At(0, -0.09f, 0.07f, 0.66f);
        s.Run(500);
        const int brought = s.presses;
        Sim u;
        u.At(0, -0.09f, 0.07f, 0.66f);
        u.in.hand[0].read = false;
        u.Pull(0, 1.0f);
        u.Run(200);
        u.in.hand[0].read = true;
        u.Run(500);
        Check("G6", !brought && !u.presses, "a trigger held from before (%d) or from out of sight (%d) is no press", brought, u.presses);
    }
    {
        Sim s;
        s.in.row = RowOf(15237);  // the KH2002: its light under the barrel, turned a quarter
        s.in.drawn[1] = false;
        s.At(0, 0.0f, -0.09f, 0.62f);
        s.Pull(0, 1.0f);
        s.Run(200);
        const int light = s.presses, part = s.last.part;
        s.Pull(0, 0.0f);
        s.in.drawn[0] = false;
        s.Run(100);
        s.Pull(0, 1.0f);
        s.Run(300);
        Check("G7", light == 1 && part == 0 && s.presses == 1 && !s.misses, "the KH2002's light from below; with no module drawn on it nothing (%d, %d)", light, s.presses);
    }
    {
        Sim s;
        s.in.row = nullptr;
        s.At(0, -0.09f, 0.07f, 0.66f);
        s.Pull(0, 1.0f);
        s.Run(300);
        const int none = s.presses + s.misses + s.refusals;
        Sim o;
        o.in.mode = 0;
        o.At(0, -0.09f, 0.07f, 0.66f);
        o.Pull(0, 1.0f);
        o.Run(300);
        Check("G8", !none && !o.presses && !o.refusals && !o.misses, "no gun in the hand, or the word off: nothing at all");
    }
    {
        int taps[2] = {}, holds = 0, let = 0;
        for (int mode = 1; mode <= 2; ++mode) {
            Sim s;
            s.in.mode = mode;
            s.in.hand[0].empty = false, s.in.hand[0].front = true, s.in.hand[0].squeeze = 1.0f;
            s.At(0, 0.0f, -0.03f, 0.55f);
            s.Pull(0, 1.0f);
            s.Run(150);
            s.Pull(0, 0.0f);
            s.Run(100);
            taps[mode - 1] = s.presses;
            if (mode == 1)
                continue;
            s.Pull(0, 1.0f);
            s.Run(700);
            s.Pull(0, 0.0f);
            s.Run(100);
            holds = s.presses - taps[1];
            s.Pull(0, 1.0f);
            s.Run(60);
            s.in.hand[0].front = false, s.in.hand[0].empty = true, s.At(0, 0.5f, -0.5f, 0.0f);
            s.Run(30);
            s.Pull(0, 0.0f);
            s.Run(60);
            let = s.presses - taps[1] - holds;
        }
        Check("G9", !taps[0] && taps[1] == 1 && !holds && !let,
              "the front hand's trigger tapped: %d with 1, %d with 2; held 0.7 s: %d; the front let go of under it: %d", taps[0], taps[1], holds, let);
    }
    {
        struct Case {
            Why why;
            bool In::*what;
        };
        static constexpr Case kCases[] = {{Why::kScene, &In::scene}, {Why::kEvent, &In::event}, {Why::kSeat, &In::seat}, {Why::kMenu, &In::menu}};
        int right = 0, sent = 0;
        for (const Case& c : kCases) {
            Sim s;
            s.in.*c.what = true;
            s.At(0, -0.09f, 0.07f, 0.66f);
            s.Pull(0, 1.0f);
            s.Run(300);
            right += s.refusals == 1 && s.last.why == c.why && *WhyWord(c.why);
            sent += s.presses;
        }
        Check("G10", right == 4 && !sent, "a scene, an event's key, a seat, the menu: each refused once, by its name (%d of 4), none sent (%d)", right, sent);
    }
    {
        Sim s;  // both hands at once: one key, not two
        s.At(0, -0.09f, 0.07f, 0.66f), s.At(1, -0.08f, 0.05f, 0.62f);
        s.Pull(0, 1.0f), s.Pull(1, 1.0f);
        s.Run(500);
        const int both = s.presses;
        s.Pull(0, 0.0f), s.Pull(1, 0.0f);
        s.Run(100);
        Check("G11", both == 1 && s.presses == 1, "both hands at it in one frame: one press (%d)", both);
    }
    {
        NoteDraw(kFlashLight, 5000);
        Check("G12", Drawn(kFlashLight, 5100) && !Drawn(kFlashLight, 5400) && !Drawn(kPointer, 5100) && !Drawn(kNone, 5000) && KindOf(2058, 0) == kFlashLight &&
                         KindOf(1158, 0) == kPistolLaser && KindOf(2058, 2202) == kNone,
              "a module counts while it's drawn, a quarter of a second at most after");
    }
}

// ---- the light against the gun's own parts ----
// The guns the hand reloads by hand with a module near their handle. The rows of their own as they are; the others' (skin.cpp's own) by the places their
// takes go by and their fitted hands.
constexpr handmag::Gun Of(float x, float y, float z, const float (&grab)[3], const float* over, const float* under, const handmag::LeverHand (&right)[2]) {
    handmag::Gun g{};
    g.lever[0] = x, g.lever[1] = y, g.lever[2] = z;
    for (int i = 0; i < 3; ++i)
        g.grab[i] = grab[i];
    g.leverHold = over, g.leverUnderHold = under;
    g.rightLever[0] = right[0], g.rightLever[1] = right[1];
    return g;
}
constexpr handmag::Gun kAek = Of(-0.031f, 0.054f, 0.451f, {0.0f, -0.088f, 0.436f}, magposes::kAek971LeverHold, magposes::kAek971LeverUnderHold, sidelever::kAek971),
                       kAk74 = Of(-0.037f, 0.036f, 0.497f, {0.0f, -0.102f, 0.438f}, magposes::kAk74LeverHold, magposes::kAk74LeverUnderHold, sidelever::kAk74),
                       kAn94 = Of(-0.034f, 0.068f, 0.495f, {0.0f, -0.075f, 0.410f}, magposes::kAn94LeverHold, magposes::kAn94LeverUnderHold, sidelever::kAn94),
                       kAks = Of(-0.037f, 0.036f, 0.4715f, {0.0f, -0.092f, 0.430f}, magposes::kAks74uLeverHold, magposes::kAks74uLeverUnderHold, sidelever::kAks74u),
                       kRpk = Of(-0.05f, 0.04f, 0.48f, {0.0f, -0.10f, 0.46f}, magposes::kRpkLeverOverHold, magposes::kRpkLeverUnderHold, sidelever::kRpk),
                       kG3 = Of(0.022f, 0.078f, 0.770f, {0.0f, -0.055f, 0.450f}, magposes::kG3a3LeverHold, nullptr, sidelever::kG3a3),
                       kUmp = Of(0.026f, 0.061f, 0.5715f, {0.0f, -0.12f, 0.461f}, magposes::kUmp45LeverHold, nullptr, sidelever::kUmp45);
struct Hand {
    unsigned body;
    const handmag::Gun* gun;
};
constexpr Hand kHands[] = {{21585, &kAek},          {21723, &kAk74},          {16188, &kAn94},          {17991, &kAks},          {24492, &kRpk},
                           {23064, &kG3},           {19314, &kUmp},           {15012, &asvalrows::kMag}, {18720, &f2000rows::kMag}, {17937, &sg553rows::kMag},
                           {21105, &g36crows::kMag}, {24186, &mp7rows::kMag},  {16398, &p90rows::kMag},  {15030, &scarhrows::kMag}, {24291, &m249rows::kMag},
                           {23298, &pkprows::kMag}, {14970, &saiga12krows::kMag}};
constexpr float kGunHere[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
constexpr float kPalm[3] = {0.502f, 1.146f, 0.144f};        // hands.cpp's g_leftAnchor, the reach's; the right's mirrored
void Put(const float* m, int side, const float (&p)[3], float* out) {
    const float q[3] = {side == 1 ? -p[0] : p[0], p[1], p[2]};
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * q[0] + m[i * 4 + 1] * q[1] + m[i * 4 + 2] * q[2] + m[i * 4 + 3];
}
void Back(const float* m, float* out) {  // (a turn and a place, turned round)
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            out[i * 4 + j] = m[j * 4 + i];
        out[i * 4 + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
}
// The fitted hand on its handle as handmag.cpp has it there. One that folds out as it's taken (the G36C's) has the hand swung out with it, to that hand's own
// side: its table is of the handle folded, where no hand is (its fingers would be in the gun). onFolded: that same hand with the knob still in its fold, as a
// pull finds it.
void OnHandle(const handmag::Gun& gun, int side, const float* hold, bool onFolded, float* glove) {
    float still[12];
    Back(hold, still);
    const float swing = gun.leverSwing * handmag::SwingSide(gun, side), c = std::cos(swing), s = std::sin(swing);
    const float px = gun.leverPivot[0], pz = gun.leverPivot[1], turn[3][3] = {{c, 0.0f, s}, {0.0f, 1.0f, 0.0f}, {-s, 0.0f, c}};
    const float* knob = gun.lever;
    const float out[3] = {px + c * (knob[0] - px) + s * (knob[2] - pz), knob[1], pz - s * (knob[0] - px) + c * (knob[2] - pz)};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            glove[i * 4 + j] = turn[i][0] * still[j] + turn[i][1] * still[4 + j] + turn[i][2] * still[8 + j];
        glove[i * 4 + 3] += (onFolded ? knob : out)[i] - (turn[i][0] * knob[0] + turn[i][1] * knob[1] + turn[i][2] * knob[2]);
    }
}
float ToModule(const Row& row, const float* palm, int part = -1) {
    float least = 1e9f;
    for (int k = 0; k < 2; ++k)
        if (part < 0 || part == k)
            least = std::min(least, Distance(row.part[k], palm));
    return least;
}
void HandleRows() {
    // L1: the fitted hands. L2: a hand reaching from the gun's side with its palm 5 cm out from the module's front end. L3: every place within the light's
    // reach on a 1 cm lattice, the hand turned as over its handle: the share the gun's own parts would have had, and still have.
    int holds = 0, robbed = 0, fronts = 0, missed = 0;
    float closest = 1e9f, worstHad = 0.0f, worstHas = 0.0f;
    std::string who, missedWho, most;
    for (const Hand& h : kHands) {
        const Row& row = *RowOf(h.body);
        handmag::Frame idle;
        idle.dt = 1.0f / 72.0f;
        idle.gun = h.gun;
        std::memcpy(idle.gunPose, kGunHere, sizeof(kGunHere));
        handmag::Clear();
        handmag::Update(idle);
        for (int side = 0; side < 2; ++side) {
            for (int under = 0; under < 2; ++under) {
                float mirrored[12], glove[12], palm[3];
                const float (*fingers)[12] = nullptr;
                const float* hold = handmag::LeverHoldFor(*h.gun, side, under == 1, mirrored, &fingers);
                if (!hold)
                    continue;
                ++holds;
                for (int folded = 0; folded < (h.gun->leverSwing != 0.0f ? 2 : 1); ++folded) {
                    OnHandle(*h.gun, side, hold, folded == 1, glove);
                    Put(glove, side, kPalm, palm);
                    const float toModule = ToModule(row, palm), toGun = handmag::TriggerNear(*h.gun, kGunHere, glove, side);
                    Pull p;
                    if (toGun > 1.0f || LightHas(p, 1.0f, true, toModule, toGun))
                        ++robbed, who += std::string(" ") + row.name + (side ? "'s right" : "'s left") + (folded ? ", folded" : "");
                    closest = std::min(closest, toModule - toGun);
                }
            }
            float mirrored[12], glove[12];
            const float (*fingers)[12] = nullptr;
            const float* hold = handmag::LeverHoldFor(*h.gun, side, false, mirrored, &fingers);
            if (!hold)
                continue;
            Back(hold, glove);
            for (int part = 0; part < 2; ++part) {
                // (Its front end's middle, 5 cm out on the side it hangs on, the palm there.)
                const Part& m = row.part[part];
                const Mesh& mesh = kMesh[m.kind];
                const float out = mesh.hi[0] + 0.05f, y = 0.5f * (mesh.lo[1] + mesh.hi[1]);
                const float want[3] = {m.at[0] + m.x[0] * out - m.x[1] * y, m.at[1] + m.x[1] * out + m.x[0] * y, m.at[2] + mesh.hi[2]};
                float at[12], palm[3];
                std::memcpy(at, glove, sizeof(at));
                Put(at, side, kPalm, palm);
                for (int i = 0; i < 3; ++i)
                    at[i * 4 + 3] += want[i] - palm[i];
                Pull p;
                ++fronts;
                if (!LightHas(p, 1.0f, true, ToModule(row, want, part), handmag::TriggerNear(*h.gun, kGunHere, at, side)))
                    ++missed, missedWho += std::string(" ") + row.name + (part ? "'s laser" : "'s light") + (side ? " (right)" : " (left)");
            }
            if (side == 1)
                continue;
            int all = 0, had = 0, has = 0;
            for (int x = -16; x <= 16; ++x)
                for (int y = -16; y <= 16; ++y)
                    for (int z = -26; z <= 26; ++z) {
                        const float want[3] = {row.part[0].at[0] + 0.01f * x, row.part[0].at[1] + 0.01f * y, row.part[0].at[2] + 0.01f * z};
                        const float toModule = ToModule(row, want);
                        if (toModule > kReach || toModule < 0.02f)
                            continue;
                        float at[12], palm[3];
                        std::memcpy(at, glove, sizeof(at));
                        Put(at, 0, kPalm, palm);
                        for (int i = 0; i < 3; ++i)
                            at[i * 4 + 3] += want[i] - palm[i];
                        const float toGun = handmag::TriggerNear(*h.gun, kGunHere, at, 0);
                        Pull p;
                        ++all, had += toGun < 1.0f, has += !LightHas(p, 1.0f, true, toModule, toGun);
                    }
            const float before = 100.0f * had / std::max(all, 1), after = 100.0f * has / std::max(all, 1);
            char text[64];
            sprintf_s(text, " %s %.0f->%.0f", row.name, before, after);
            most += text;
            worstHad = std::max(worstHad, before), worstHas = std::max(worstHas, after);
        }
    }
    Check("L1", holds >= 40 && !robbed, "%d hands as fitted on %d guns' handles: every pull there the handle's (the module %.1f cm further off at the least)%s", holds,
          static_cast<int>(sizeof(kHands) / sizeof(kHands[0])), closest * 100.0f, who.c_str());
    Check("L2", fronts >= 60 && !missed, "%d hands at a module's front end: the light's, all of them (%d not:%s)", fronts, missed, missedWho.c_str());
    Check("L3", worstHas < worstHad && worstHas < 45.0f, "of the light's reach the gun's own parts had, and have now, in per cent:%s", most.c_str());
    // L4: the Saiga 12K, the left hand turned as over its handle: a pull with the palm at the laser's front half within 12 cm of the knob; as it was, the
    // handle's; now the light's, one press, the handle not taken; let go, the hand on the handle and a pull: the handle's, no press.
    {
        const Row& row = *RowOf(14970);
        const handmag::Gun& gun = saiga12krows::kMag;
        float fitted[12], at[12], palm[3];
        Back(gun.leverHold, fitted);
        std::memcpy(at, fitted, sizeof(at));
        // (Up the gun's side from the handle, a centimetre at a time, till the module is the nearer by enough: the first such place.)
        float toModule = 0.0f, toGun = 0.0f;
        for (int step = 0; step < 20; ++step) {
            Put(at, 0, kPalm, palm);
            toModule = ToModule(row, palm), toGun = handmag::TriggerNear(gun, kGunHere, at, 0);
            if (toGun > 1.0f || (toModule <= kReach && toModule + kHandleNearer <= toGun))
                break;
            at[11] += 0.01f;
        }
        const auto play = [&](bool ruled, int& levers, int& presses) {
            handmag::Clear();
            Pull pull;
            State light;
            In in;
            in.mode = 1, in.row = &row, in.drawn[0] = in.drawn[1] = true;
            bool busy = false;
            for (int i = 0; i < 300; ++i) {
                const float* glove = i < 150 ? at : fitted;
                const float trigger = (i >= 40 && i < 90) || i >= 200 ? 1.0f : 0.0f;
                Put(glove, 0, kPalm, palm);
                in.nowMs = 10000 + 14ull * i;
                handmag::Frame f;
                f.dt = 0.014f;
                f.gun = &gun;
                std::memcpy(f.gunPose, kGunHere, sizeof(kGunHere));
                f.left = true;
                std::memcpy(f.glove, glove, sizeof(f.glove));
                const bool has = LightHas(pull, trigger, !busy, ToModule(row, palm), handmag::TriggerNear(gun, kGunHere, glove, 0));
                f.trigger = ruled && has ? 0.0f : trigger;
                const handmag::Result r = handmag::Update(f);
                levers += r.leverTaken;
                in.hand[0].read = true, in.hand[0].empty = !busy, in.hand[0].trigger = trigger;
                std::memcpy(in.hand[0].palm, palm, sizeof(palm));
                presses += Step(light, in).press;
                busy = r.fist || r.holding || r.leverTaken;
            }
            handmag::Clear();
        };
        int levers = 0, presses = 0, leversWas = 0, pressesWas = 0;
        play(true, levers, presses);
        play(false, leversWas, pressesWas);
        Check("L4", toGun < 0.12f && levers == 1 && presses == 1 && leversWas == 2 && !pressesWas,
              "the Saiga 12K, the palm %.1f cm from its laser and the hand %.1f from its handle: the light pressed %d time, the handle taken %d (at the handle); as it was %d and %d",
              toModule * 100.0f, toGun * 100.0f, presses, levers, pressesWas, leversWas);
    }
    {
        Pull p;
        const bool first = LightHas(p, 0.5f, true, 0.05f, 0.10f), carried = LightHas(p, 1.0f, false, 0.30f, 0.02f), eased = LightHas(p, 0.35f, false, 0.30f, 0.02f),
                   over = LightHas(p, 0.1f, true, 0.05f, 0.10f), tie = LightHas(p, 1.0f, true, 0.05f, 0.06f), kept = LightHas(p, 1.0f, true, 0.01f, 0.12f);
        Pull q, r;
        const bool busy = LightHas(q, 1.0f, false, 0.05f, 1e9f), tooFar = LightHas(r, 1.0f, true, 0.12f, 1e9f);
        Check("L5", first && carried && eased && !over && !tie && !kept && !busy && !tooFar,
              "whose a pull is stays so till it's let go of; a tie is the gun's; a hand with something in it, or 12 cm off, has no light's pull");
    }
}

// ---- the key and the sources ----
void KeyRows() {
    const keybind::KeyInfo& k = keybind::kKeys[keybind::kWeaponLight];
    int named = 0;
    for (const char* c : keybind::kConcepts)
        named += !std::strcmp(c, "ConceptToggleWeaponLight");
    Check("K1", !std::strcmp(k.name, "ConceptToggleWeaponLight") && k.dik == 0x14 && named == 1, "the light's concept, the game's own key T without the player's (0x%02X)", k.dik);
}
std::string Source(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
void SourceRows() {
    const std::string skin = Source("src\\skin.cpp"), hands = Source("src\\hands.cpp"), input = Source("src\\input.cpp"), cuts = Source("tools\\gamesounds.cpp");
    if (skin.empty() || hands.empty() || input.empty()) {
        std::printf("SKIP S1   the sources aren't here (run it from the project's folder)\n");
        return;
    }
    const auto count = [](const std::string& s, const char* what) {
        int n = 0;
        for (size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1))
            ++n;
        return n;
    };
    const int begin = count(skin, "kaffarov::BeginWords()"), line = count(skin, "if (kaffarov::WeaponLine(line))"), end = count(skin, "kaffarov::EndWords()"),
              draw = count(skin, "lightbutton::NoteDraw("), step = count(hands, "LightButtonStep(t);"), key = count(input, "SendKey(kScanT, true);"),
              up = count(input, "SendKey(kScanT, false);"), clip = count(cuts, "{\"lightswitch\", \"generic\""),
              takes = count(hands, "trigger = TriggerForGun(t, ");
    Check("S1", begin == 2 && line == 1 && end == 2 && draw == 1 && step == 1 && key == 1 && up == 1 && clip == 1 && takes == 4,
          "the hooks: the words' reader %d %d %d, the draw %d, the step %d, the key down %d and up %d, the clip %d, the gun's own takes asked first %d", begin, line, end, draw, step,
          key, up, clip, takes);
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    WordRows();
    TableRows(argc > 1 ? argv[1] : L"build\\guns");
    PressRows();
    HandleRows();
    KeyRows();
    SourceRows();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
