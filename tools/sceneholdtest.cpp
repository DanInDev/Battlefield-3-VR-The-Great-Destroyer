// Arms at work in a scene are never left out of it (src/scenehold.h, src/sceneholdrun.h with src/hangarmsrun.h, header only, as skin.cpp runs them with weapon.txt
// "scenehold 1", the default), without the game. Each check prints PASS, FAIL or SKIP; the exit code is the number failed.
//   h1  the word: on with no line and no file, 0 off, its line alone taken out of the text ("scenearms" beside it whole)
//   h2  closed or open: the campaign's own hands (poses of the game's clips): the rope's closed, the toy's, the prisoner's and the one after the gas mask open
//   h3  moving, once a hand has closed: 30 cm a second is, 15 isn't, a cut to another place isn't; so long after it; open hands that never closed never; alike at 30, 45, 72, 90 and
//       144 pictures a second
//   h4  the toy and the injector by their meshes, nothing else of the pictures' own draws
//   s1  a whole scene of each, off the flat game's screen all the while: the rope's and the toy's arms never left out, the prisoner's and the hanging one's as before to the picture
//   s2  "scenehold 0": every one of them left out as before
//   s3  the hand that comes from the gas mask: left out a quarter of a second later than before at the most
//   s4  at rest and a gun's hold with no gun: as before, whatever a hand's fingers do
//   s5  the same toy in another man's hand 2.5 m off (the execution's): the arms left out to the picture as without it, and the log says so; with no placement of its own the card
//       is asked, four times at the most, and what it says goes
//   s6  a thing that rides with a palm: named in the log; "scenehold 2": his arms stay for it; a wall he passes, a thing that lies beside a still hand: never
//   s7  "scenearms 0": the scene's draws noted all the same while another word asks for them, and not one left out
//   w1  the wiring as skin.cpp has it (SKIP without src beside)

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace logx {
std::vector<std::string> g_lines;
void Write(const char* fmt, ...) {
    char text[2048];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(text, sizeof(text), fmt, a);
    va_end(a);
    g_lines.push_back(text);
}
}  // namespace logx

#include "../src/hangarmsrun.h"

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

// The hands of five moments, from the game's own clips: each fingertip and both palms (hangarms::Part's order) in the frame of his right collar bone, metres.
struct Pose {
    const char* what;
    float at[hangarms::kParts][3];
};
const Pose kPoses[] = {
    {"on the rope, waiting at the edge",
     {{-0.361f, 1.175f, 0.352f}, {-0.364f, 1.186f, 0.314f}, {-0.366f, 1.182f, 0.279f}, {-0.375f, 1.153f, 0.283f},
      {-0.449f, 1.153f, 0.355f}, {0.237f, 1.349f, 0.470f}, {0.333f, 1.383f, 0.560f}, {0.361f, 1.368f, 0.579f},
      {0.391f, 1.335f, 0.580f}, {0.362f, 1.350f, 0.548f}, {-0.413f, 1.222f, 0.237f}, {0.348f, 1.292f, 0.391f}}},
    {"on the rope, going down",
     {{-0.370f, 1.219f, 0.353f}, {-0.373f, 1.210f, 0.314f}, {-0.377f, 1.191f, 0.285f}, {-0.385f, 1.168f, 0.302f},
      {-0.458f, 1.202f, 0.368f}, {0.399f, 1.226f, 0.063f}, {0.448f, 1.165f, 0.175f}, {0.446f, 1.133f, 0.193f},
      {0.438f, 1.089f, 0.189f}, {0.444f, 1.122f, 0.158f}, {-0.425f, 1.211f, 0.233f}, {0.446f, 1.105f, -0.008f}}},
    {"after the gas mask, hanging",
     {{-0.458f, 1.347f, 0.311f}, {-0.398f, 1.375f, 0.379f}, {-0.394f, 1.382f, 0.375f}, {-0.354f, 1.394f, 0.361f},
      {-0.339f, 1.362f, 0.384f}, {-0.400f, 1.455f, 0.253f}, {-0.446f, 1.441f, 0.229f}, {-0.469f, 1.428f, 0.239f},
      {-0.478f, 1.430f, 0.279f}, {-0.511f, 1.460f, 0.247f}, {-0.346f, 1.295f, 0.239f}, {-0.443f, 1.555f, 0.348f}}},
    {"the prisoner's at Fear No Evil's end",
     {{-0.409f, 1.084f, 0.315f}, {-0.424f, 1.051f, 0.352f}, {-0.414f, 1.028f, 0.315f}, {-0.417f, 1.036f, 0.259f},
      {-0.491f, 1.046f, 0.332f}, {-0.380f, 1.115f, 0.298f}, {-0.432f, 1.085f, 0.288f}, {-0.430f, 1.056f, 0.298f},
      {-0.412f, 1.039f, 0.318f}, {-0.436f, 1.070f, 0.350f}, {-0.461f, 1.148f, 0.199f}, {-0.312f, 1.161f, 0.411f}}},
    {"round the toy dinosaur",
     {{-0.546f, 1.040f, 0.257f}, {-0.590f, 0.998f, 0.253f}, {-0.601f, 0.973f, 0.230f}, {-0.600f, 0.964f, 0.197f},
      {-0.640f, 1.018f, 0.220f}, {-0.311f, 0.975f, 0.491f}, {-0.327f, 0.920f, 0.513f}, {-0.322f, 0.893f, 0.498f},
      {-0.301f, 0.883f, 0.475f}, {-0.270f, 0.897f, 0.531f}, {-0.521f, 1.113f, 0.134f}, {-0.181f, 1.007f, 0.454f}}},
};
enum { kRopeWaits, kRopeDown, kMaskOver, kPrisoner, kToy };

void Put(float* m, const float* at, const float* bind) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            m[r * 4 + c] = r == c ? 1.0f : 0.0f;
        m[r * 4 + 3] = at[r] - bind[r];
    }
}
hangarms::Hands HandsOf(const Pose& p, float x = 0.0f) {
    hangarms::Hands h;
    for (int k = 0; k < hangarms::kParts; ++k) {
        const float at[3] = {p.at[k][0] + x, p.at[k][1], p.at[k][2]};
        h.have[k] = true;
        Put(h.m[k], at, hangarms::kBind[k]);
    }
    return h;
}
scenehold::Collars Still() {
    scenehold::Collars c;
    const float none[3] = {};
    for (int k = 0; k < 2; ++k)
        c.have[k] = true, Put(c.m[k], none, none);
    return c;
}

void Word() {
    sceneholdrun::ReadWord(nullptr);
    const bool none = sceneholdrun::On();
    std::string text = "standin 0\nscenearms 1\nscenehold 0\nm67 1\n";
    sceneholdrun::ReadWord(text.data());
    const bool off = !sceneholdrun::On(), line = text.find("scenehold") == std::string::npos && text.find("standin 0\nscenearms 1\n") == 0 && text.find("\nm67 1\n") != std::string::npos;
    std::string other = "scenearms 3\n", one = "scenehold 1\n";
    sceneholdrun::ReadWord(other.data());
    const bool back = sceneholdrun::On() && other == "scenearms 3\n";
    sceneholdrun::ReadWord(one.data());
    Check("h1", none && off && line && back && sceneholdrun::On(), F("on with no file %d and no line %d, 0 off %d, its line alone taken out %d", none, back, off, line));
}

void Grips() {
    float g[5];
    for (int k = 0; k < 5; ++k)
        g[k] = scenehold::Grip(HandsOf(kPoses[k]));
    Check("h2", g[kRopeWaits] < 0.105f && g[kRopeDown] < 0.105f && g[kMaskOver] > 0.15f && g[kPrisoner] > 0.15f && g[kToy] > 0.15f && scenehold::Grip(hangarms::Hands{}) == 9.0f,
          F("fingertips to the palm, limit %.1f cm: on the rope %.1f and %.1f, after the gas mask %.1f, the prisoner's %.1f, round the toy %.1f; not read: none", scenehold::kClosed * 100.0f,
            g[0] * 100.0f, g[1] * 100.0f, g[2] * 100.0f, g[3] * 100.0f, g[4] * 100.0f));
}

void Moving() {
    const auto run = [](float metresASecond, float cut, bool worked = true, int rate = 72) {
        const float perPicture = metresASecond / static_cast<float>(rate);
        scenehold::State s;
        s.worked = worked;
        int moving = 0;
        float x = 0.0f;
        for (int k = 2; k <= 1 + rate * 40 / 72; ++k) {
            x += k == 20 ? cut + perPicture : perPicture;
            moving += scenehold::Step(s, k, HandsOf(kPoses[kPrisoner], x), Still(), false, 1.0f / static_cast<float>(rate)).moving;
        }
        return moving;
    };
    const int fast = run(0.30f, 0.0f), slow = run(0.15f, 0.0f), cut = run(0.0f, 0.5f), swing = run(0.30f, 0.0f, false);
    bool rates = true;
    for (const int rate : {30, 45, 90, 144})
        rates = rates && run(0.30f, 0.0f, true, rate) > rate * 40 / 72 - rate / 7 - 3 && !run(0.20f, 0.0f, true, rate);
    scenehold::State s;
    s.worked = true;
    int after = 0;
    float x = 0.0f;
    for (int k = 2; k <= 81; ++k) {
        x += k < 30 ? 0.4f / 72.0f : 0.0f;
        const bool m = scenehold::Step(s, k, HandsOf(kPoses[kPrisoner], x), Still(), false, 1.0f / 72.0f).moving;
        after += k >= 30 && m;
    }
    Check("h3", !swing && fast >= 33 && slow == 0 && cut == 0 && after >= 17 && after <= 18 + 6 && rates,
          F("30 cm a second moving in %d of 40 pictures, 15 in %d, put half a metre off in one picture %d; %d pictures more after it stops; so at 30, 45, 90 and 144 pictures a second %d", fast, slow, cut, after, rates));
}

void Things() {
    int toy = 0, his = 0;
    for (const scenehold::Thing& t : scenehold::kThings) {
        toy += scenehold::ThingOf(t.count, t.start) == &t;
        his += hangarmsrun::ListOf(-1, dimaarms::DrawOf(t.count, t.start, 0), t.count, t.start, 0).his;
    }
    Check("h4", toy == static_cast<int>(std::size(scenehold::kThings)) && !his && !scenehold::ThingOf(16626, 1) && !scenehold::ThingOf(13755, 15051), F("%d draws known by their mesh, %d of them his own", toy, his));
}

// A scene as skin.cpp runs it: count pictures of a pose, the camera turned from it all the while (it's behind: off the screen); true: left out.
struct Scene {
    uint32_t serial = 5000;
    int run = 0;
    uint64_t now = 1000;
    std::string seen;
    const float* eye = nullptr;
    bool also = false;
    void End(int r) {
        hangarmsrun::In in;
        in.eye = eye, in.also = also;
        in.run = run = r, in.next = ++serial, in.now = now += 14;
        hangarmsrun::Step(in);
    }
    // thing: the toy drawn at the hands; at: another place of it, from the hands' right palm (metres); mesh: another thing; card: its placement only the card's
    void Pictures(const Pose& p, int count, float metres = 0.0f, bool thing = false, bool onScreen = false, const float* at = nullptr, const scenehold::Thing& mesh = scenehold::kThings[0],
                  bool card = false, bool stays = false) {
        static const float kWorld[3] = {1203.0f, 55.0f, -820.0f};
        eye = kWorld;
        for (int k = 0; k < count; ++k) {
            hangarmsrun::g_hands = HandsOf(p, metres * static_cast<float>(count - 1 - k) / static_cast<float>(count));
            hangarmsrun::g_collars = Still();
            hangarmsrun::g_arms = true;
            hangarmsrun::g_camera = hangarms::Camera{};
            hangarmsrun::g_camera.known = true;
            const float palm[3] = {p.at[hangarms::kRightPalm][0], p.at[hangarms::kRightPalm][1], p.at[hangarms::kRightPalm][2]};
            for (int i = 0; i < 3; ++i)
                hangarmsrun::g_camera.eye[i] = palm[i] + (i == 2 ? onScreen ? 1.0 : -1.5 : 0.0);  // (looking down -z: ahead of it, or behind)
            hangarmsrun::g_camera.rows[0] = hangarmsrun::g_camera.rows[4] = hangarmsrun::g_camera.rows[8] = 1.0f;
            const float beside[3] = {0.06f, 0.04f, 0.05f}, *from = at ? at : beside;
            float rows[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            for (int i = 0; i < 3; ++i)  // (in the world: by the camera's place there)
                rows[i * 4 + 3] = static_cast<float>(kWorld[i] + palm[i] - hangarmsrun::g_camera.eye[i] + from[i]);
            if (!stays)
                rows[3] += metres * static_cast<float>(count - 1 - k) / static_cast<float>(count);
            if (thing && sceneholdrun::NoteDraw(mesh.count, mesh.start, card ? nullptr : rows, false, now, [] { return true; }, [&](float (&m)[12]) {
                    ++asked;
                    std::copy(rows, rows + 12, m);
                    return true;
                }))
                hangarmsrun::NoteThing(serial);
            seen += hangarmsrun::LeftOut(serial) ? '.' : 'A';
            End(run + 1);
        }
    }
    int asked = 0;
    int Left() const { return static_cast<int>(std::count(seen.begin(), seen.end(), '.')); }
};
int g_asked = 0;
int LeftWith(const Pose& p, const float* at, const scenehold::Thing& mesh, bool card, float metres, bool stays) {
    Scene s;
    s.End(1);
    s.Pictures(p, 60, metres, true, false, at, mesh, card, stays);
    s.Pictures(p, 240, 0.0f, true, false, at, mesh, card, stays);
    s.End(0);
    g_asked = s.asked;
    return s.Left();
}
int Lines(const char* text) {
    return static_cast<int>(std::count_if(logx::g_lines.begin(), logx::g_lines.end(), [&](const std::string& l) { return l.find(text) != std::string::npos; }));
}
int Left(const Pose& p, bool toy, bool moves = false) {
    Scene s;
    s.End(1);
    if (moves)
        s.Pictures(p, 40, 0.6f);
    s.Pictures(p, 60, 0.0f, toy);
    s.Pictures(p, 240);
    s.End(0);
    return s.Left();
}

void Scenes() {
    hangarmsrun::ReadWord(nullptr, true);
    std::string zero = "scenehold 0\n";
    int now[5], before[5];
    logx::g_lines.clear();
    sceneholdrun::ReadWord(nullptr);
    for (int k = 0; k < 5; ++k)
        now[k] = Left(kPoses[k], k == kToy);
    int said = 0;
    for (const std::string& l : logx::g_lines)
        said += l.find("Scene hold: off the flat game's screen in") == 0;
    sceneholdrun::ReadWord(zero.data());
    for (int k = 0; k < 5; ++k)
        before[k] = Left(kPoses[k], k == kToy);
    Check("s1", !now[kRopeWaits] && !now[kRopeDown] && !now[kToy] && now[kMaskOver] == before[kMaskOver] && now[kPrisoner] == before[kPrisoner] && now[kPrisoner] > 270 && said == 5,
          F("of 300 pictures left out: on the rope %d and %d, round the toy, 1 s of it drawn, %d, after the gas mask %d (before %d), the prisoner's %d (before %d); %d lines", now[0], now[1], now[4],
            now[2], before[2], now[3], before[3], said));
    Check("s2", before[kRopeWaits] > 270 && before[kRopeDown] > 270 && before[kToy] > 270, F("scenehold 0: the rope %d and %d, the toy %d of 300", before[0], before[1], before[4]));
    const int late0 = Left(kPoses[kMaskOver], false, true);
    sceneholdrun::ReadWord(nullptr);
    const int late1 = Left(kPoses[kMaskOver], false, true);
    Check("s3", late1 == late0 && late1 > 240, F("an open hand that comes down 60 cm in half a second and hangs: left out of %d pictures, before %d", late1, late0));
    // The toy in another's hand; asked of the card.
    const float his[3] = {0.4f, 0.3f, 2.4f}, mine[3] = {0.06f, 0.04f, 0.05f};
    const scenehold::Thing &toy = scenehold::kThings[0], other{1234, 60, "?", false};
    logx::g_lines.clear();
    const int far0 = LeftWith(kPoses[kPrisoner], his, toy, false, 0.0f, false), said5 = Lines("and not his"), askedOwn = g_asked;
    const int far1 = LeftWith(kPoses[kPrisoner], his, toy, true, 0.0f, false), askedFar = g_asked, near1 = LeftWith(kPoses[kToy], mine, toy, true, 0.0f, false), askedNear = g_asked;
    Check("s5", far0 == now[kPrisoner] && far1 == now[kPrisoner] && said5 == 1 && askedFar == 3 && askedOwn == 1 && !near1 && askedNear == 1,
          F("2.5 m from the tied hands: left out of %d pictures, without it %d, %d line; asked of the card %d times in 4.2 s: %d; at his palm by the card's word, asked %d time: %d", far0,
            now[kPrisoner], said5, askedFar, far1, askedNear, near1));
    // Riding with an open hand that moves 20 cm in 0.8 s; a thing that stands still beside it, one beside a hand that's still.
    logx::g_lines.clear();
    const int rode = LeftWith(kPoses[kPrisoner], mine, other, false, 0.2f, false), said6 = Lines("a thing rode with his right palm: 1234 indices from 60");
    std::string two = "scenehold 2\n";
    sceneholdrun::ReadWord(two.data());
    const int held = LeftWith(kPoses[kPrisoner], mine, other, false, 0.2f, false);
    logx::g_lines.clear();
    const int passed = LeftWith(kPoses[kPrisoner], mine, other, false, 0.2f, true), lies = LeftWith(kPoses[kPrisoner], mine, other, false, 0.0f, false), said7 = Lines("a thing rode");
    sceneholdrun::ReadWord(nullptr);
    Check("s6", rode == now[kPrisoner] && said6 == 1 && !held && passed == rode && lies == rode && !said7,
          F("rides 20 cm: left out of %d, named %d; \"scenehold 2\" %d; one he passes %d, one beside a still hand %d, named %d", rode, said6, held, passed, lies, said7));
    std::string armsOff = "scenearms 0\n";
    hangarmsrun::ReadWord(armsOff.data(), true);
    Scene off;
    off.End(1);
    const bool alone = hangarmsrun::Scene();
    off.also = true;
    off.End(2);
    const bool noted = hangarmsrun::Scene();
    off.Pictures(kPoses[kPrisoner], 120);
    off.End(0);
    const bool over = !hangarmsrun::Scene();
    hangarmsrun::ReadWord(nullptr, true);
    Check("s7", !alone && noted && over && !off.Left(), F("scenearms 0: noted alone %d, with another word %d, play's again %d; left out of %d pictures", alone, noted, over, off.Left()));
    // At rest: every bone by one matrix.
    Scene s;
    s.End(1);
    for (int k = 0; k < 60; ++k) {
        hangarmsrun::g_arms = hangarmsrun::g_pair = hangarmsrun::g_atRest = true;
        hangarmsrun::g_hands = HandsOf(kPoses[kRopeDown]);
        s.seen += hangarmsrun::LeftOut(s.serial) ? '.' : 'A';
        s.End(s.run + 1);
    }
    s.End(0);
    Check("s4", s.Left() == 36, F("at rest with a closed hand: left out of %d of 60, the first 24 drawn", s.Left()));
}

void Wiring() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string self(path), skin;
    self.resize(self.find_last_of("\\/") + 1);
    if (std::ifstream f(self + "..\\src\\skin.cpp", std::ios::binary); f)
        skin.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    if (skin.empty()) {
        ++g_skipped;
        std::printf("w1   SKIP  no src here\n");
        return;
    }
    const auto at = [&](const char* text) { return skin.find(text); };
    const size_t word = at("    sceneholdrun::ReadWord(text);"), arms = at("    hangarmsrun::ReadWord(text, sceneendsrun::On());"), none = at("        sceneholdrun::ReadWord(nullptr);"),
                 note = at("    NoteSceneThing(ctx, key.indexCount, key.startIndex, 0, false);"), watch = at("    if (!hangarmsrun::g_watching.load(std::memory_order_relaxed) || dimaDraw >= 0");
    const bool all = word != std::string::npos && none != std::string::npos && note != std::string::npos;
    Check("w1", all && word < arms && note < watch, F("both readers and the draws' note there %d, a thing asked for before the hands are watched %d", all, note < watch));
}

}  // namespace

int main() {
    Word();
    Grips();
    Moving();
    Things();
    Scenes();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
