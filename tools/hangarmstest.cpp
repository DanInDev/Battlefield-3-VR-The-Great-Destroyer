// Arms that hang in a scripted moment, left out (src/hangarms.h, src/hangarmsrun.h and src/hangrests.inc, header only, as skin.cpp runs them with weapon.txt
// "scenearms 1", the default), without the game. Each check prints PASS, FAIL or SKIP; the exit code is the number failed.
//   h1  the word: 1 with no line, alone and with no file; 0, 1, 3; its line taken out of the text and no other touched; "sceneends 0" puts it off, its own line wins
//   s1  picture by picture: a pose 3 pictures old goes, 24 in a camera's first 36; longer after each time it came back, then never in that camera's run
//   s2  never with the gun drawn, something else in the hand, a key awaited, a fight, no arms sent, hands elsewhere, and never in play
//   s3  the band: in at the limit, out at twice it, nothing between switches it
//   o1  off the flat game's screen: the owner's hanging hand (44 degrees below, 42 to the right) is, one at a dying man's collar isn't, nor one on its way up
//   o2  ... picture by picture: 6 of them, longer after each time, never barred; not with a gun, a key or a thing; the pose's own count apart
//   f1  his arms alone gone: every draw of the Marines' and Dima's, the arms' bones on the shoulder each hangs from, the rest of him to the bit as it was
//   f2  the bare arms' levels: the arms, the cuff, the chain and one hand's copy gone, the torso, the strip and the body's depth copy without them, the legs as they are
//   p1  at rest: both arms' bones moved by one matrix; one hand 2 mm or 1 degree off isn't; a folded or unreadable bone isn't
//   p2  each gun's hold apart from itself 0, from every other by its own number; a hand's fingers opened 2 cm out of it
//   r1  the recordings of the guns' reloads as a scene that draws no gun: left out while they're carried, back while the hands work, the hold told by its name
//   r2  the same with the gun drawn: nothing left out
//   r3  Semper Fidelis' last scene (build\survey\ending_1216\ending_own_allrec.bin, his own hands at work): nothing ever left out, never within 10 limits
//   r4  the AT4's take: its 40 draws at rest, the only ones of all recordings
//   w1  the whole of it: draws in, the picture's word out; a picture in which they moved after all is drawn; the lines once a scene
//   w3  the picture his gun comes in: its draw before his arms' in it, they're drawn; after the first of them left out, all of them out
//   w2  the wiring as skin.cpp has it (SKIP without src beside)
// Usage: hangarmstest [<build\survey>]   (looked for beside the build folder and two worktrees up)

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

namespace logx {
std::vector<std::string> g_lines;
void Write(const char* fmt, ...);
}  // namespace logx

#include "../src/armlevels.h"
#include "../src/hangarmsrun.h"

void logx::Write(const char* fmt, ...) {
    char text[2048];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(text, sizeof(text), fmt, a);
    va_end(a);
    g_lines.push_back(text);
}

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
std::string F(const char* f, ...) {
    char text[4096];
    va_list a;
    va_start(a, f);
    std::vsnprintf(text, sizeof(text), f, a);
    va_end(a);
    return text;
}
void Check(const char* id, bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
}
void Skip(const char* id, const char* what) {
    ++g_skipped;
    std::printf("%-4s SKIP  %s\n", id, what);
}

using hangarms::Picture;
using hangarms::State;

// ---- The recordings: draws with their palettes (weapon.txt "allrec") ----
struct Draw {
    int count, picture, eye, start, ms;
    std::vector<float> bones;
};
std::vector<Draw> Read(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::vector<Draw> all;
    int h[8];
    while (f.read(reinterpret_cast<char*>(h), sizeof(h)) && h[7] >= 0 && h[7] <= 400) {
        Draw d{h[0], h[1], h[2], h[3], h[6], std::vector<float>(h[7] * 12)};
        f.read(reinterpret_cast<char*>(d.bones.data()), static_cast<std::streamsize>(d.bones.size() * 4));
        all.push_back(std::move(d));
    }
    return all;
}
// The draws' lists: skin.cpp's kArmDraws, then Dima's.
hangarmsrun::List ListOf(const Draw& d) {
    static const int kRows[][2] = {{13755, 15051}, {7617, 49995}, {2016, 13035}, {8529, 0}, {21189, 28806}, {4506, 8529}};
    int row = -1;
    for (int i = 0; i < 6; ++i)
        if (kRows[i][0] == d.count && kRows[i][1] == d.start)
            row = i;
    const hangarmsrun::List list = hangarmsrun::ListOf(row, dimaarms::DrawOf(d.count, d.start, 0), d.count, d.start, 0);
    return list.count > static_cast<int>(d.bones.size() / 12) ? hangarmsrun::List{} : list;
}
struct Seen {
    int ms;
    Picture p;
    int rest = -1;
};
// A recording's pictures (one eye's), read as the game's draws are.
std::vector<Seen> Pictures(const std::vector<Draw>& draws, int& atRest) {
    std::vector<Seen> out;
    atRest = 0;
    for (size_t at = 0; at < draws.size();) {
        size_t to = at;
        hangarms::Hands h;
        Seen s;
        s.ms = draws[at].ms;
        bool pair = false, rest = true;
        for (; to < draws.size() && draws[to].picture == draws[at].picture && draws[to].eye == draws[at].eye; ++to) {
            const hangarmsrun::List list = ListOf(draws[to]);
            if (!list.his || !list.bones)
                continue;
            s.p.arms = true;
            hangarms::Take(h, list.bones, list.count, draws[to].bones.data());
            const hangarms::Pair two = hangarms::PairOf(list.bones, list.count);
            if (two.left >= 0 && two.right >= 0) {
                const bool r = hangarms::AtRest(draws[to].bones.data() + two.left * 12, draws[to].bones.data() + two.right * 12);
                pair = true, rest = rest && r, atRest += r;
            }
        }
        s.p.atRest = pair && rest;
        if (h.Whole()) {
            const hangarms::Near n = hangarms::Nearest(hangarms::ShapeOf(h));
            s.p.score = n.score, s.rest = n.rest;
        }
        if (s.p.arms)
            out.push_back(s);
        at = to;
    }
    return out;
}
std::string g_survey;
std::string Survey(const char* given) {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string self(path);
    self.resize(self.find_last_of("\\/") + 1);
    for (const std::string& at : {given ? std::string(given) + "\\" : std::string(), self + "survey\\", self + "..\\..\\..\\..\\build\\survey\\", self + "..\\..\\build\\survey\\"})
        if (!at.empty() && std::ifstream(at + "ASVal_partial.bin", std::ios::binary))
            return at;
    return "";
}

// ---- h1 ----
void Word() {
    bool ends = true;
    const auto ReadWord = [&](char* text) { hangarmsrun::ReadWord(text, ends); };
    const auto read = [&](const char* text, std::string* left = nullptr) {
        std::string copy(text);
        ReadWord(copy.data());
        if (left)
            *left = copy.data();
        return hangarmsrun::g_mode.load();
    };
    std::string left;
    const bool values = read("scenearms 0") == 0 && read("scenearms 1\r\n") == 1 && read("scenearms 3") == 3 && read("scenearms\r\n") == 1;
    const bool none = read("standin 0\n") == 1 && (ReadWord(nullptr), hangarmsrun::g_mode.load() == 1);
    read("aimback 1\r\nscenearms 3\r\nhoverout 0\r\n", &left);
    const bool line = left == "aimback 1\r\n" + std::string(12, ' ') + "\nhoverout 0\r\n";
    ends = false;
    const bool off = read("") == 0 && read("scenearms 1") == 1;
    ends = true;
    read("");
    Check("h1", values && none && line && off, F("the word's values %d, 1 with none and no file %d, its line alone taken out %d, off with sceneends 0 but for its own line %d", values, none, line, off));
}

// ---- s1 to s3 ----
struct Machine {
    State s;
    int run = 0;
    Picture p;
    int out = 0;
    // so many pictures as p is, from a scripted camera; the ones left out as a string.
    std::string Run(int pictures) {
        std::string seen;
        for (int k = 0; k < pictures; ++k) {
            seen += s.out ? '.' : 'A';
            out += s.out;
            p.run = ++run;
            hangarms::Step(s, p);
        }
        return seen;
    }
};
Picture Hanging() {
    Picture p;
    p.arms = true, p.score = 0.2f;
    return p;
}
void States() {
    Machine a;
    a.p = Hanging();
    const std::string young = a.Run(60);
    Machine b;
    b.p = Hanging(), b.p.score = 9.0f;
    b.Run(100);
    std::string ways;
    std::vector<int> waits;
    for (int k = 0; k < 5; ++k) {
        b.p = Hanging();
        const std::string in = b.Run(80);
        waits.push_back(static_cast<int>(in.find('.')));
        b.p.score = 9.0f;
        const std::string back = b.Run(10);
        ways += back.substr(0, 3) + " ";
    }
    const bool longer = waits == std::vector<int>{3, 12, 36, -1, -1};
    b.p.run = b.run = 0;
    hangarms::Step(b.s, b.p);
    const bool fresh = !b.s.out && b.s.back == 0;
    Check("s1", young == std::string(24, 'A') + std::string(36, '.') && longer && fresh && ways.substr(0, 4) == ".AA ",
          F("a camera's first picture on: %s; later after %d, %d, %d pictures, then %d; back in the picture after (%s); play begins anew %d", young.substr(0, 28).c_str(), waits[0],
            waits[1], waits[2], waits[3], ways.c_str(), fresh));

    int wrong = 0;
    std::string which;
    const auto stays = [&](const char* name, const std::function<void(Picture&)>& with) {
        Machine m;
        m.p = Hanging();
        with(m.p);
        m.Run(400);
        Machine n;  // (left out, then it comes)
        n.p = Hanging();
        n.Run(100);
        const bool was = n.s.out;
        with(n.p);
        const std::string then = n.Run(3);
        if (m.out || !was || then != ".AA")
            ++wrong, which += F(" [%s: %d, %s]", name, m.out, then.c_str());
    };
    stays("his gun", [](Picture& p) { p.gun = true; });
    stays("a thing", [](Picture& p) { p.thing = true; });
    stays("a key", [](Picture& p) { p.key = true; });
    stays("a fight", [](Picture& p) { p.fight = true; });
    stays("no arms", [](Picture& p) { p.arms = false; });
    stays("hands elsewhere", [](Picture& p) { p.score = 14.0f; });
    stays("hands not read", [](Picture& p) { p.score = 999.0f; });
    State play;
    Picture p = Hanging();
    int inPlay = 0;
    for (int k = 0; k < 400; ++k)
        p.run = 0, p.atRest = true, hangarms::Step(play, p), inPlay += play.out;
    Check("s2", wrong == 0 && inPlay == 0, F("7 reasons to have them, each from the start and in the picture after it comes: %d wrong%s; in play left out of %d", wrong, which.c_str(), inPlay));

    Machine c;
    c.p = Hanging(), c.p.score = 1.2f;
    c.Run(200);
    const bool out = !c.s.out;
    c.p.score = 0.9f;
    c.Run(4);
    const bool in = c.s.out;
    c.p.score = 1.9f;
    c.Run(200);
    const bool held = c.s.out;
    c.p.score = 2.1f;
    c.Run(1);
    Check("s3", out && in && held && !c.s.out, F("1.2 limits off never goes %d, 0.9 goes %d, 1.9 stays gone %d, 2.1 is back %d", out, in, held, !c.s.out));
}

// ---- o1, o2 ----
// Both hands with their points about a place in the camera's own axes (right, up, ahead), the camera anywhere.
void Off() {
    hangarms::Camera cam;
    cam.known = true;
    const float yaw = 0.7f, c = std::cos(yaw), s = std::sin(yaw);
    const float rows[9] = {c, 0, -s, 0, 1, 0, s, 0, c};  // right, up, back
    std::memcpy(cam.rows, rows, sizeof(rows));
    cam.eye[0] = 3.0, cam.eye[1] = -1.0, cam.eye[2] = 2.0;
    const auto hands = [&](float right, float up, float ahead, float apart) {
        hangarms::Hands h;
        for (int k = 0; k < hangarms::kParts; ++k) {
            const bool left = (k >= hangarms::kLeftTips && k < hangarms::kRightPalm) || k == hangarms::kLeftPalm;
            const float x = right + (left ? -apart : apart), at[3] = {x, up, -ahead};  // (its axes: right, up, back)
            float to[3] = {static_cast<float>(cam.eye[0]), static_cast<float>(cam.eye[1]), static_cast<float>(cam.eye[2])};
            for (int i = 0; i < 3; ++i)
                for (int r = 0; r < 3; ++r)
                    to[i] += rows[r * 3 + i] * at[r];
            float* m = h.m[k];
            for (int i = 0; i < 12; ++i)
                m[i] = i % 5 == 0 ? 1.0f : 0.0f;
            for (int i = 0; i < 3; ++i)
                m[i * 4 + 3] = to[i] - hangarms::kBind[k][i];
            h.have[k] = true;
        }
        return hangarms::PointsOf(h, hangarms::Forearms{}, cam);
    };
    const auto off = [&](const hangarms::Points& p) { return hangarms::OffScreen(p, nullptr); };
    const float t = 0.0174533f;
    const float his = off(hands(0.40f * std::tan(42 * t), -0.40f * std::tan(44 * t), 0.40f, 0.05f)), collar = off(hands(0.05f, -0.15f, 0.45f, 0.08f)), edge = off(hands(0.0f, -0.23f, 0.45f, 0.05f)),
                one = off(hands(-0.45f, -0.2f, 0.45f, 0.4f)), behind = off(hands(0.0f, 0.0f, -0.3f, 0.1f));
    // A hand that comes up from below at 1 m a second: drawn before it's in the picture; one that goes down isn't kept for it.
    const hangarms::Points before = hands(0.0f, -0.339f, 0.40f, 0.05f), now = hands(0.0f, -0.325f, 0.40f, 0.05f);
    const float rising = hangarms::OffScreen(now, &before), falling = hangarms::OffScreen(before, &now), still = hangarms::OffScreen(now, &now);
    hangarms::Camera none;
    hangarms::Hands empty;
    const float unread = hangarms::OffScreen(hangarms::PointsOf(empty, hangarms::Forearms{}, cam), nullptr);
    Check("o1", his > 1.5f && collar < 1.0f && edge < 1.0f && one < 1.0f && behind > 900.0f && still > 1.5f && rising < hangarms::kOffOut && falling > 1.5f && unread == 0.0f,
          F("half pictures from its middle: the owner's hanging hand %.2f, one at a collar %.2f, at the lower edge %.2f, one hand of two in it %.2f, behind %.0f; below it and still %.2f, "
            "coming up %.2f, going down %.2f; hands not read %.0f", his, collar, edge, one, behind, still, rising, falling, unread));

    Machine m;
    m.p.arms = true, m.p.off = 1.05f;
    m.Run(100);
    const bool never = !m.out;
    std::vector<int> waits;
    bool kept = true;
    for (int k = 0; k < 6; ++k) {
        m.p.off = 1.5f;
        waits.push_back(static_cast<int>(m.Run(60).find('.')));
        m.p.off = 1.15f;  // (between the two edges: stays gone)
        kept = kept && m.Run(20) == std::string(20, '.');
        m.p.off = 0.9f;
        kept = kept && m.Run(5) == ".AAAA";
    }
    const bool apart = m.s.back == 0;
    m.p.off = 1.5f, m.p.score = 0.3f;
    const int posed = static_cast<int>(m.Run(20).find('.'));
    int wrong = 0;
    for (int k = 0; k < 4; ++k) {
        Machine g;
        g.p.arms = true, g.p.off = 5.0f;
        (k == 0 ? g.p.gun : k == 1 ? g.p.key : k == 2 ? g.p.thing : g.p.fight) = true;
        g.Run(300);
        wrong += g.out;
    }
    Check("o2", never && waits == std::vector<int>{6, 12, 24, 36, 36, 36} && kept && apart && posed == 3 && !wrong,
          F("within a tenth of the edge never %d; gone after %d, %d, %d, %d, %d pictures, back at once when it's in, between the edges as it was %d; a gun's hold there has its own 3: %d; "
            "with a gun, a key, a thing or a fight left out of %d", never, waits[0], waits[1], waits[2], waits[3], waits[5], kept, posed, wrong));
}

// ---- f1 ----
void Matrix(float* m, float yaw, float x, float y, float z) {
    const float c = std::cos(yaw), s = std::sin(yaw);
    const float to[12] = {c, 0, s, x, 0, 1, 0, y, -s, 0, c, z};
    std::memcpy(m, to, sizeof(to));
}
// Under a sign straight before his eyes (gripicon_run.cpp): the nearest of his hands there, along the look, less how thick he is.
void Signs() {
    const float rows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};  // looking along -z
    const float box[4] = {-0.09f, -0.10f, 0.09f, 0.055f};
    const auto hand = [&](float x, float y, float z, bool bones) {
        hangarms::Hands h;
        hangarms::Forearms f;
        for (int k = 0; k < hangarms::kParts; ++k) {
            const int palm = k >= hangarms::kLeftTips && k < hangarms::kRightPalm ? hangarms::kLeftPalm : k == hangarms::kLeftPalm ? hangarms::kLeftPalm : hangarms::kRightPalm;
            const float* b = hangarms::kBind[palm];
            Matrix(h.m[k], 0.0f, 2.0f + x - b[0], 1.7f + y - b[1], -3.0f - z - b[2]);  // (every bone of a hand moved alike: its palm at x, y, z before the eyes)
            h.have[k] = bones && palm == hangarms::kRightPalm;
        }
        const double eye[3] = {2.0, 1.7, -3.0};
        return hangarms::JointsOf(h, f, eye);
    };
    const float before = hangarms::Under(hand(0.0f, 0.0f, 0.36f, true), rows, box), beside = hangarms::Under(hand(0.40f, 0.0f, 0.36f, true), rows, box);
    const float behind = hangarms::Under(hand(0.0f, 0.0f, -0.36f, true), rows, box), none = hangarms::Under(hand(0.0f, 0.0f, 0.36f, false), rows, box);
    const float turned[9] = {0, 0, 1, 0, 1, 0, -1, 0, 0};  // the look turned away from it by a quarter
    const float away = hangarms::Under(hand(0.0f, 0.0f, 0.36f, true), turned, box);
    // A gas mask at his face: the game's camera looks 30 degrees down, the hand straight before it 0.36 m off, the head level. Drawn with the head's turn it's under the sight, no sign over it;
    // with the mask the turn is taken off, and it stands straight before him.
    const float a = 30.0f * 3.14159265f / 180.0f, co = std::cos(a), si = std::sin(a);
    const float down[9] = {1, 0, 0, 0, co, -si, 0, si, co}, level[9] = {1, 0, 0, 0, co, si, 0, -si, co}, none_[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};  // (its rows; the head's turn in its frame; none)
    float seen[9], held[9];
    hangarms::Turned(level, down, seen), hangarms::Turned(none_, down, held);
    const hangarms::Joints low = hand(0.0f, -0.36f * si, 0.36f * co, true);
    const float headTurned = hangarms::Under(low, seen, box), masked = hangarms::Under(low, held, box);
    const bool square = std::fabs(seen[4] - 1.0f) < 1e-6f && std::fabs(seen[5]) < 1e-6f && std::fabs(seen[7]) < 1e-6f;
    Check("u1", before > 0.18f && before < 0.316f && beside == 0.0f && behind == 0.0f && none == 0.0f && away == 0.0f && square && headTurned == 0.0f && masked > 0.18f && masked < 0.34f,
          F("a palm 0.36 m before the eyes begins %.3f m off; 40 cm beside the look %.3f, behind %.3f, unread %.3f, looked away from %.3f; before the game's camera 30 degrees down %.3f with the head's turn, "
            "%.3f with a mask at the face", before, beside, behind, none, away, headTurned, masked));
}

void Folds() {
    std::string which;
    int wrong = 0, some = 0, all = 0, none = 0;
    const auto one = [&](const char* name, const uint8_t* bones, int count, hangarms::Folded want) {
        std::vector<float> palette(static_cast<size_t>(count) * 12);
        for (int i = 0; i < count; ++i)
            Matrix(&palette[i * 12], 0.1f * static_cast<float>(bones[i] % 9), 0.01f * static_cast<float>(bones[i]), -1.4f, 0.3f);
        const std::vector<float> was = palette;
        const hangarms::Folded got = hangarms::Fold(bones, count, palette.data());
        bool ok = got == want;
        float at[2][3] = {};
        for (int i = 0; i < count && got == hangarms::Folded::kSome; ++i)
            for (int s = 0; s < 2; ++s)
                if (bones[i] == hangarms::kCollars[s])
                    hangarms::Moved(&was[i * 12], hangarms::kShoulderBind[s], at[s]);
        for (int i = 0; i < count; ++i) {
            const int side = hangarms::SideOf(bones[i]);
            if (got != hangarms::Folded::kSome || side < 0) {
                ok = ok && !std::memcmp(&palette[i * 12], &was[i * 12], 48);
                continue;
            }
            const float hand[3] = {0.5f, 1.1f, 0.2f};
            float to[3];
            hangarms::Moved(&palette[i * 12], hand, to);
            if (at[side][1] != 0.0f)  // (its collar is in the draw)
                ok = ok && std::fabs(to[0] - at[side][0]) + std::fabs(to[1] - at[side][1]) + std::fabs(to[2] - at[side][2]) < 1e-4f;
        }
        some += got == hangarms::Folded::kSome, all += got == hangarms::Folded::kAll, none += got == hangarms::Folded::kNone;
        if (!ok)
            ++wrong, which += F(" [%s]", name);
    };
    using hangarms::Folded;
    const Folded marines[] = {Folded::kAll, Folded::kAll, Folded::kAll, Folded::kSome, Folded::kSome, Folded::kSome};
    for (int r = 0; r < dimaarms::kRowCount; ++r)
        one(dimaarms::kMarineRows[r].what, dimaarms::kMarineRows[r].bones, dimaarms::kMarineRows[r].count, marines[r]);
    const Folded dima[] = {Folded::kNone, Folded::kAll, Folded::kAll, Folded::kSome, Folded::kSome, Folded::kSome, Folded::kSome};
    for (int d = 0; d < dimaarms::kDrawCount; ++d)
        one(dimaarms::kDraws[d].what, dimaarms::kDraws[d].bones, dimaarms::kDraws[d].boneCount, dima[d]);
    Check("f1", wrong == 0, F("%d draws of his folded, %d nothing but arms, %d without one: %d wrong%s", some, all, none, wrong, which.c_str()));
}

// ---- f3: an arm's bones ----
// The numbers mean what they mean everywhere else (armlevels.h PartOf, docs/research/arms-by-level.md): the collars 44 and 117 stay the chest's, the arm is gone from its upper arm on. And
// in the recordings the collar has the shoulder where the upper arm has it: the arm's cloth goes onto the joint, not beside it.
void Bones() {
    int wrong = 0, draws = 0;
    float most = 0.0f;
    std::string which;
    for (int b = 0; b <= 150; ++b) {
        if (b == 75 || b == 76 || b == 148 || b == 149)
            continue;  // (no mesh has them)
        int side = 0;
        const armlevels::Part part = armlevels::PartOf(b, side);
        const bool arms = part != armlevels::kCollar && part != armlevels::kTrunk;
        if (arms != (hangarms::SideOf(b) >= 0) || (arms && hangarms::SideOf(b) != side))
            ++wrong, which += F(" %d", b);
    }
    for (int s = 0; s < 2; ++s) {
        int side = 0;
        if (armlevels::PartOf(hangarms::kCollars[s], side) != armlevels::kCollar || side != s)
            ++wrong, which += F(" collar %d", hangarms::kCollars[s]);
    }
    for (const char* name : {"M4A1_partial.bin", "ASVal_partial.bin", "SCARH_partial.bin", "MP7_partial.bin"}) {
        if (g_survey.empty())
            break;
        for (const Draw& d : Read(g_survey + name)) {
            const hangarmsrun::List list = ListOf(d);
            if (d.picture % 8 || !list.his || !list.bones)
                continue;
            for (int s = 0; s < 2; ++s) {
                const int collar = dimaarms::IndexIn(list.bones, list.count, s ? 117 : 44), upper = dimaarms::IndexIn(list.bones, list.count, s ? 118 : 45);
                if (collar < 0 || upper < 0)
                    continue;
                float a[3], b[3];
                hangarms::Moved(&d.bones[collar * 12], hangarms::kShoulderBind[s], a);
                hangarms::Moved(&d.bones[upper * 12], hangarms::kShoulderBind[s], b);
                ++draws;
                for (int i = 0; i < 3; ++i)
                    most = std::max(most, std::fabs(a[i] - b[i]));
            }
        }
    }
    if (g_survey.empty())
        Skip("f3", "the recordings");
    Check("f3", wrong == 0 && most < 0.001f && (draws > 0 || g_survey.empty()),
          F("an arm's bones by armlevels::PartOf: %d wrong%s; the collar's shoulder %.2f mm from the upper arm's at most, %d of the recorded draws' arms", wrong, which.c_str(), most * 1000.0f, draws));
}

// ---- f2: the bare arms' levels ----
void BareFolds() {
    using hangarms::Folded;
    // What each of their draws comes to, in both states.
    struct Want {
        const char* what;
        barestate::Draw d;
        Folded want;
    };
    std::vector<Want> wants = {{"the strip", barestate::kStrip, Folded::kSome}, {"the chain", {3492, 0}, Folded::kAll}, {"its depth copy", {3492, 3492}, Folded::kAll}};
    for (const barestate::State& s : barestate::kStates) {
        wants.push_back({"the arms", s.arms, Folded::kAll});
        if (s.cuff.count)
            wants.push_back({"the cuff", s.cuff, Folded::kAll});
        wants.push_back({"the torso", s.torso, Folded::kSome});
        wants.push_back({"the legs", s.legs, Folded::kNone});
        wants.push_back({"the body's depth copy", s.bodyDepth, Folded::kSome});
        wants.push_back({"one hand's depth copy", s.handDepth, Folded::kAll});
    }
    int wrong = 0;
    std::string which;
    for (const Want& w : wants) {
        const hangarmsrun::List list = hangarmsrun::ListOf(-1, -1, w.d.count, w.d.start, 0);
        std::vector<float> palette(60 * 12);
        for (int i = 0; i < 60; ++i)
            Matrix(&palette[i * 12], 0.1f, 0.0f, -1.4f, 0.3f);
        const std::vector<float> was = palette;
        const Folded got = list.his ? hangarmsrun::Armless(list, palette.data()) : Folded::kNone;
        const bool judged = (list.bones != nullptr) == (w.d.count == 18108);  // (their poses are read from the arms' own draw alone)
        if (!list.his || !judged || got != w.want || (got != Folded::kSome && palette != was))
            ++wrong, which += F(" [%s %u from %u]", w.what, w.d.count, w.d.start);
    }
    const bool pistol = !hangarmsrun::ListOf(-1, -1, 11970, 11970, 0).his;
    // The recordings: his legs and chest to the bit, every arm's bone on the shoulder the collar has, the same as the arm's own has it there; both kinds alike.
    int draws = 0, off = 0;
    float most = 0.0f;
    for (const char* name : {"AKS74u_partial.bin", "aks_test_idle.bin"}) {
        if (g_survey.empty())
            break;
        for (const Draw& d : Read(g_survey + name)) {
            const barestate::Part part = barestate::PartOf(static_cast<uint32_t>(d.count), static_cast<uint32_t>(d.start), 0);
            if (d.picture % 8 || (part != barestate::kTorso && part != barestate::kStripPart && part != barestate::kBodyDepth) || d.bones.size() < 60 * 12)
                continue;
            const hangarmsrun::List list = hangarmsrun::ListOf(-1, -1, static_cast<uint32_t>(d.count), static_cast<uint32_t>(d.start), 0);
            std::vector<float> palette = d.bones;
            ++draws;
            if (hangarmsrun::Armless(list, palette.data()) != Folded::kSome) {
                ++off;
                continue;
            }
            for (int i = 0; i < 60; ++i) {
                const int side = i < list.folds ? hangarms::SideOf(list.fold[i]) : -1;
                if (side < 0) {
                    off += std::memcmp(&palette[i * 12], &d.bones[i * 12], 48) != 0;
                    continue;
                }
                if (part == barestate::kBodyDepth && i != (side ? 45 : 18))
                    continue;  // (its forearms' and hands' own bones have the shoulder where the elbow swings it)
                if (part == barestate::kTorso && (i == 4 || i == 12))
                    continue;
                float arm[3], to[3];
                const float hand[3] = {0.4f, 1.0f, 0.3f};
                hangarms::Moved(&d.bones[i * 12], hangarms::kShoulderBind[side], arm);
                hangarms::Moved(&palette[i * 12], hand, to);
                for (int a = 0; a < 3; ++a)
                    most = std::max(most, std::fabs(arm[a] - to[a]));
            }
        }
    }
    if (g_survey.empty())
        Skip("f2", "the recordings");
    Check("f2", wrong == 0 && pistol && off == 0 && most < 0.001f && (draws > 0 || g_survey.empty()),
          F("the bare arms' levels, %zu draws of theirs in both states: %d wrong%s; %d recorded ones of the body folded: %d bones off, the shoulder %.2f mm from the arm's own at most; the "
            "train's pistol his hand's thing %d", wants.size(), wrong, which.c_str(), draws, off, most * 1000.0f, pistol));
}

// ---- p1, p2 ----
void Poses() {
    float l[12], r[12];
    Matrix(l, 0.4f, 0.1f, -1.5f, 0.2f), Matrix(r, 0.4f, 0.1f, -1.5f, 0.2f);
    const bool same = hangarms::AtRest(l, r);
    r[7] += 0.002f;
    const bool moved = !hangarms::AtRest(l, r);
    Matrix(r, 0.4f + 0.0175f, 0.1f, -1.5f, 0.2f);
    const bool turned = !hangarms::AtRest(l, r);
    float zero[12] = {}, junk[12];
    std::fill(std::begin(junk), std::end(junk), NAN);
    const bool folded = !hangarms::AtRest(zero, zero) && !hangarms::AtRest(junk, junk);
    hangarms::Hands h;
    hangarms::Take(h, hangarms::kBones, hangarms::kParts, std::vector<float>(hangarms::kParts * 12, 0.0f).data());
    const bool unread = !h.Whole() && std::none_of(std::begin(h.have), std::end(h.have), [](bool b) { return b; });
    Check("p1", same && moved && turned && folded && unread, F("one matrix for both %d, 2 mm off %d, a degree off %d, folded or no numbers %d, their hands not read %d", same, moved, turned, folded, unread));

    float self = 0.0f, opened = 1e9f;
    std::string alike;
    int pairs = 0;
    for (const hangarms::Rest& a : hangarms::kRests) {
        self = std::max(self, hangarms::Apart(a.s, a.s));
        hangarms::Shape open = a.s;
        open.tips[1][1] += 0.024f;
        opened = std::min(opened, hangarms::Apart(open, a.s));
        for (const hangarms::Rest& b : hangarms::kRests)
            if (&a < &b && hangarms::Apart(a.s, b.s) < 1.0f)
                ++pairs, alike += F(" %s-%s", a.name, b.name);
    }
    Check("p2", std::size(hangarms::kRests) >= 25 && self < 0.25f && opened >= 1.99f, F("%zu guns' holds; from itself %.3f limits, a finger opened 24 mm %.2f; as good as the same: %d pairs%s",
                                                                                   std::size(hangarms::kRests), self, opened, pairs, alike.c_str()));
}

// ---- r1 to r4 ----
void Recordings() {
    if (g_survey.empty()) {
        for (const char* id : {"r1", "r2", "r3", "r4"})
            Skip(id, "no build\\survey here");
        return;
    }
    static const struct {
        const char *file, *name;
    } kGuns[] = {{"ASVal_partial", "ASVal"}, {"SCARH_partial", "SCARH"}, {"F2000_partial", "F2000"}, {"P90_partial", "P90"}, {"M4A1_partial", "M4A1"},
                 {"MP7R_partial_gloves", "MP7"}, {"AKS74u_partial_gloves", "AKS74u"}, {"R870_partial", "R870"}, {"PKP_partial", "PKP"}};
    int wrong = 0, gunDrawn = 0, guns = 0, rests = 0;
    std::string list;
    for (const auto& gun : kGuns) {
        const std::vector<Draw> draws = Read(g_survey + gun.file + ".bin");
        if (draws.empty())
            continue;
        ++guns;
        int atRest = 0;
        const std::vector<Seen> all = Pictures(draws, atRest);
        rests += atRest;
        State s, with;
        int out = 0, inPose = 0, wrongOut = 0, run = 100;  // (a scene already under way)
        for (const Seen& seen : all) {
            Picture p = seen.p;
            p.run = ++run;
            out += s.out;
            inPose += p.score < 1.0f;
            wrongOut += s.out && p.score >= 4.0f;  // (the hands well away from any hold: the picture they leave it in at most)
            hangarms::Step(s, p);
            p.gun = true;
            hangarms::Step(with, p);
            gunDrawn += with.out;
        }
        const bool ok = !all.empty() && inPose * 3 >= static_cast<int>(all.size()) && out * 4 >= inPose && wrongOut <= 6;
        wrong += !ok;
        list += F(" %s %zu/%d/%d/%d%s", gun.name, all.size(), inPose, out, wrongOut, ok ? "" : "!");
    }
    if (!guns)
        Skip("r1", "none of the guns' recordings here"), Skip("r2", "none of the guns' recordings here");
    else {
        Check("r1", wrong == 0, F("%d recorded reloads as a scene with no gun (pictures/in a hold/left out/left out with the hands gone): %d wrong;%s", guns, wrong, list.c_str()));
        Check("r2", gunDrawn == 0, F("the same with the gun drawn: left out of %d", gunDrawn));
    }
    const std::vector<Draw> ending = Read(g_survey + "ending_1216\\ending_own_allrec.bin");
    if (ending.empty()) {
        Skip("r3", "no recording of the last scene here");
    } else {
        int atRest = 0, out = 0, read = 0, run = 0;
        float least = 999.0f;
        State s;
        for (const Seen& seen : Pictures(ending, atRest)) {
            Picture p = seen.p;
            p.run = ++run;
            hangarms::Step(s, p);
            out += s.out, read += p.score < 999.0f, least = std::min(least, p.score);
        }
        Check("r3", read > 1000 && out == 0 && atRest == 0 && least > 10.0f,
              F("%d pictures of his own hands at work, %d read: left out of %d, at rest %d, nearest a gun's hold %.1f limits", run, read, out, atRest, least));
    }
    const std::vector<Draw> take = Read(g_survey + "AT4R_take.bin");
    if (take.empty()) {
        Skip("r4", "no recording of the AT4's take here");
    } else {
        int atRest = 0, from = -1, to = -1;
        for (const Seen& seen : Pictures(take, atRest))
            if (seen.p.atRest)
                from = from < 0 ? seen.ms : from, to = seen.ms;
        Check("r4", atRest > 0 && rests == 0 && to - from < 400, F("%d draws at rest, %d to %d ms of its take, no gun up; in the other recordings %d", atRest, from, to, rests));
    }
}

// ---- w1: draws in, the picture's word out ----
void Whole() {
    // Palettes of the gloves' draw and the body's depth pass: at rest, or a gun's hold rebuilt from its recording's shape (each palm with its fingers).
    const hangarmsrun::List gloves = hangarmsrun::ListOf(0, -1, 13755, 15051, 0), body = hangarmsrun::ListOf(4, -1, 21189, 28806, 0);
    std::vector<float> rest(static_cast<size_t>(std::max(gloves.count, body.count)) * 12), moved = rest;
    for (size_t k = 0; k * 12 < rest.size(); ++k)
        Matrix(&rest[k * 12], 0.0f, 0.0f, 0.0f, 0.0f), Matrix(&moved[k * 12], 0.3f * static_cast<float>(k % 7), 0.02f * static_cast<float>(k), 0.0f, 0.0f);
    uint32_t serial = 1000;
    int run = 0;
    uint64_t now = 100000;
    const auto end = [&](int r) {
        hangarmsrun::In in;
        in.run = run = r, in.next = ++serial, in.now = now += 14;
        hangarmsrun::Step(in);
    };
    // A picture as skin.cpp has it: true when its draws of him were left out (all or none).
    int mixed = 0;
    const auto picture = [&](const std::vector<float>& pose) {
        int out = 0;
        for (int pass = 0; pass < 6; ++pass) {
            const hangarmsrun::List& list = pass % 3 == 0 ? body : gloves;
            if (hangarmsrun::Scene())
                hangarmsrun::Take(list, pose.data(), serial);
            out += hangarmsrun::LeftOut(serial);
            if (hangarmsrun::LeftOut(serial))
                hangarmsrun::NoteLeft(serial);
        }
        mixed += out != 0 && out != 6;
        return out == 6;
    };
    logx::g_lines.clear();
    hangarmsrun::ReadWord(nullptr, true);
    for (int k = 0; k < 50; ++k)
        picture(rest), end(0);
    const bool play = !hangarmsrun::Scene() && logx::g_lines.empty();
    end(1);
    std::string seen;
    for (int k = 0; k < 40; ++k)
        seen += picture(rest) ? '.' : 'A', end(run + 1);
    const bool goes = seen == std::string(24, 'A') + std::string(16, '.');
    const bool first = picture(moved);  // (the picture in which he moves: drawn)
    end(run + 1);
    const bool then = picture(moved);
    end(0);
    const bool afterwards = picture(rest);
    end(0);
    const size_t lines = logx::g_lines.size();
    std::string said;
    for (const std::string& l : logx::g_lines)
        said += " | " + l;
    // His gun comes in: its draw before his arms' in the picture, they're drawn with it; after the first of them, all of them out till the next.
    hangarmsrun::ReadWord(nullptr, true);
    const auto gunComes = [&](bool sooner) {
        for (int k = 1; k < 60; ++k)
            end(k), picture(rest);
        end(60);
        if (sooner)
            hangarmsrun::NoteThing(serial);
        int out = 0;
        for (int pass = 0; pass < 6; ++pass) {
            hangarmsrun::Take(pass % 3 == 0 ? body : gloves, rest.data(), serial);
            if (hangarmsrun::LeftOut(serial))
                ++out, hangarmsrun::NoteLeft(serial);
            if (pass == 1 && !sooner)
                hangarmsrun::NoteThing(serial);
        }
        end(61);
        const bool next = !picture(rest);
        end(0);
        return next ? out : -1;
    };
    const int soonerOut = gunComes(true), laterOut = gunComes(false);
    Check("w3", soonerOut == 0 && laterOut == 6, F("his gun drawn in the picture they were to be left out of: before them %d of 6 draws left out, after the first %d (all or none); drawn in the next", soonerOut, laterOut));
    // Watch only: the same said, nothing left out.
    logx::g_lines.clear();
    std::string three = "scenearms 3\n";
    hangarmsrun::ReadWord(three.data(), true);
    int watched = 0;
    for (int k = 1; k < 60; ++k)
        end(k), watched += picture(rest);
    end(0);
    const size_t threes = logx::g_lines.size();
    logx::g_lines.clear();
    std::string zero = "scenearms 0\n";
    hangarmsrun::ReadWord(zero.data(), true);
    int off = 0;
    for (int k = 1; k < 60; ++k)
        end(k), off += picture(rest) || hangarmsrun::Scene();
    end(0);
    Check("w1", play && goes && !first && !then && !afterwards && !mixed && lines == 2 && watched == 0 && threes == 3 && off == 0 && logx::g_lines.size() == 1,
          F("in play nothing asked %d; at rest from the scene's first picture %s; moved: drawn in that very picture %d; play's first drawn %d; %d pictures half drawn; %zu lines "
            "(%zu with 3, %zu with 0)%s",
            play, seen.c_str(), !first, !afterwards, mixed, lines, threes, logx::g_lines.size(), said.c_str()));
    hangarmsrun::ReadWord(nullptr, true);
}

// ---- w2 ----
void Wiring() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string self(path), skin;
    self.resize(self.find_last_of("\\/") + 1);
    for (const std::string& at : {self + "..\\src\\skin.cpp", std::string("src\\skin.cpp")})
        if (std::ifstream f(at, std::ios::binary); f && skin.empty())
            skin.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    if (skin.empty())
        return Skip("w2", "no src here");
    skin.erase(std::remove(skin.begin(), skin.end(), '\r'), skin.end());
    int wrong = 0;
    std::string which;
    const auto at = [&](const char* text) {
        const size_t p = skin.find(text);
        if (p == std::string::npos || skin.find(text, p + 1) != std::string::npos)
            ++wrong, which += F(" [not once: %s]", text);
        return p;
    };
    const size_t ends = at("    sceneendsrun::ReadWords(text);"), word = at("    hangarmsrun::ReadWord(text, sceneendsrun::On());"), chain = skin.find("for (char* line = text; line && *line;)");
    at("        hangarmsrun::ReadWord(nullptr, sceneendsrun::On());");
    const size_t note = at("        if (hangarmsrun::Scene())\n            NoteSceneArms(ctx, key, dimaDraw);"), roof = at("        if (roofrun::AtGun() && DrawRoofArms("),
                 bare = at("                moved = DrawBareArms(which, ctx, count, start, base, bare == barestate::kCuff);"),
                 out = at("        if (FlatAfterScene(ctx, key, dimaDraw) || SceneArmsOut(which, ctx, key, dimaDraw)) {"), step = at("    hangarmsrun::Step(arms);"),
                 held = skin.find("            else if (DrawHeldPart(which, ctx, count, start, base)) {");
    at("    arms.gun = GunDrawnJustNow(), arms.key = input::QteKeyAwaited(), arms.fight = input::QteFightHolds();");
    at("    arms.run = run > 0 ? run : s_unturned, arms.next = ");
    at("        const hangarms::Folded folded = hangarmsrun::Armless(list, reinterpret_cast<float*>(t_armless.data()));");
    at("    if (!hangarmsrun::g_whole.load(std::memory_order_relaxed)) {\n        thread_local std::vector<uint8_t> t_armless;");
    const bool order = ends < word && word < chain && note < roof && roof < bare && bare < held && held < out && out < step;
    Check("w2", !wrong && order, F("the word after \"sceneends\" and before the lines are split, his hands read before any way of the mod's, left out after all of them, once a picture "
                                   "with the scene's run: order %d, %d wrong%s", order, wrong, which.c_str()));
}

}  // namespace

int main(int argc, char** argv) {
    g_survey = Survey(argc > 1 ? argv[1] : nullptr);
    Word();
    States();
    Off();
    Signs();
    Folds();
    BareFolds();
    Bones();
    Poses();
    Recordings();
    Whole();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
