// The held gun knocks on what it hits (src/gunknock.h; src/gunknockrun.cpp itself, round a made-up game): in solidtest's made-up world (tools/solidtest.cpp
// taken in whole, its main left out), the gun with a hand's own half millimetre of noise and answers two pictures late, the rays, the sounds and the hands'
// motors this file's own.
//   K1  swung at a wall at 0.2, 1 and 3 m/s, at 72, 90 and 120 Hz: one knock each, the louder and the harder felt the faster
//   K2  leaned on it for 20 s and pushed 30 cm on; a tremble of 2 mm at it; slid along it, walked along it: one knock, or none
//   K3  tapped five times: five, its magazine on a table or lying down too; a snap turn at it: none; its stock and its magazine's side at a wall; walked into it; the barrel swung against a post's edge; lowered onto the floor; lying down
//   K4  a scene, a load, a seat, another gun, at the wall already: silent, and the next real hit heard; a shot over it: silent, no tap
//   K5  every ground its own recording; a plastic, a metal and a heavy gun; the takes; a clip that isn't there; the pan
//   K6  a magazine and the knife in a hand, the hand that holds it, standing, walking, strolling; one hand on the gun, both, free hands asleep
//   K7  what's let go of lands on what is there
//   K8  the words, broken numbers, the cost, the wiring
// Usage: gunknocktest. The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include <chrono>
#include <map>
#include <set>
#include <string>

#include "../src/gunknock.h"
#include "../src/gunknockrun.h"
#include "../src/gunprofile.h"
#include "../src/grenades.h"
#include "../src/input.h"
#include "../src/log.h"
#include "../src/skin.h"
#include "../src/sounds.h"

// ---- The game round it ----
struct Heard {
    std::string clip;
    float pan, gain, pitch, from, seconds;
    double at;
};
struct Felt {
    int side;
    float amplitude, seconds;
};
struct Game {
    double now = 100.0;
    bool trigger = false, fast = false;
    const char* shape = nullptr;
    std::vector<Heard> heard;
    std::vector<Felt> felt;
    std::vector<std::string> log;
    std::set<std::string> missing;
    std::map<int, int> physics;            // a material's
    std::map<int, uint8_t> floors;
    const std::vector<Box>* boxes = nullptr;
    struct Way {
        float from[3], to[3];
        double at;
    };
    std::map<uint32_t, Way> ways;
    uint32_t serial = 0;
    int asked = 0;
    void Clear() { heard.clear(), felt.clear(), log.clear(); }
} g_game;

namespace gunknock {
double TestClock() { return g_game.now; }
bool TestTrigger() { return g_game.trigger; }
}  // namespace gunknock
void Log(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_game.log.push_back(line);
}
namespace sounds {
void PlayPart(const char* name, float pan, float gain, float pitch, float from, float seconds) { g_game.heard.push_back({name, pan, gain, pitch, from, seconds, g_game.now}); }
void Preload(const char*) {}
bool Have(const char* name) { return !g_game.missing.count(name); }
}  // namespace sounds
namespace input {
void Buzz(int side, float amplitude, float seconds, float) { g_game.felt.push_back({side, amplitude, seconds}); }
}  // namespace input
namespace skin {
const char* HeldShape() { return g_game.shape; }
}  // namespace skin
namespace grenades {
bool Holding(int) { return false; }
}  // namespace grenades
namespace ground {
uint32_t Way(const float* from, const float* to, uint32_t, bool named) {
    if (!named)
        return 0;
    Game::Way w;
    std::memcpy(w.from, from, sizeof(w.from)), std::memcpy(w.to, to, sizeof(w.to));
    w.at = g_game.now;
    g_game.ways[++g_game.serial] = w;
    ++g_game.asked;
    return g_game.serial;
}
int SweepBack(uint32_t serial, SweepHit& out) {
    const auto i = g_game.ways.find(serial);
    if (i == g_game.ways.end())
        return -1;
    if (g_game.now - i->second.at < 0.025)
        return 0;
    out = SweepHit{};
    if (g_game.boxes && Cast(*g_game.boxes, i->second.from, i->second.to, out)) {
        out.physics = g_game.physics.count(out.material) ? g_game.physics[out.material] : -1;
        out.floor = g_game.floors.count(out.material) ? g_game.floors[out.material] : uint8_t{0};
    }
    g_game.ways.erase(i);
    return 1;
}
}  // namespace ground

namespace {

using gunknock::Words;

// The Sim's frame into the module, the clock with it.
struct Rig {
    Sim s;
    bool onGun[2] = {false, true}, holds[2] = {}, knife[2] = {};
    solidhold::Beside at;
    void Join() {
        g_game.boxes = &s.boxes;
        s.stepped = [this](const solid::World& w, const solid::FrameIn& f, const solid::HandIn* both) {
            solidrun::HandIn in[2];
            for (int k = 0; k < 2; ++k) {
                in[k].onGun = onGun[k], in[k].holds = holds[k], in[k].knife = knife[k], in[k].drawn = both[k].drawn;
                std::memcpy(in[k].palm, both[k].palm, sizeof(in[k].palm));
            }
            g_game.now += f.dt;
            gunknock::Step(w, f, in, at);
        };
    }
};
void Start(Rig& r, float hz = 72.0f) {
    gunknock::ReadWords("gunknock 0");
    r.s = Sim{};
    r.s.hz = hz;
    r.s.words.gun = true;
    r.s.parts = true;
    r.Join();
    r.s.Frame();  // (off for a frame: all forgotten)
    gunknock::ReadWords("gunknock 1 log");
    g_game.trigger = false, g_game.shape = nullptr;
    g_game.missing.clear(), g_game.physics.clear(), g_game.floors.clear();
    g_game.now += 5.0;
    r.s.Run(0.5f);
    g_game.Clear();
}
// How many knocks: what was heard or felt at one moment is one.
int Knocks() {
    int n = 0;
    for (const std::string& l : g_game.log)
        n += l.rfind("Knock: ", 0) == 0 && l.find(" hits ") != std::string::npos && l.find("no sound") == std::string::npos && l.find("silent") == std::string::npos;
    return n;
}
float Loud() {  // the loudest, by the lines
    float most = -200.0f;
    for (const std::string& l : g_game.log)
        if (const size_t at = l.find("_loose at "); at != std::string::npos)
            most = std::fmax(most, static_cast<float>(std::atof(l.c_str() + at + 10)));
    return most;
}
float Hard() {
    float most = 0.0f;
    for (const Felt& f : g_game.felt)
        most = std::fmax(most, f.amplitude);
    return most;
}
bool Any(const char* clip) {
    for (const Heard& h : g_game.heard)
        if (h.clip.rfind(clip, 0) == 0)
            return true;
    return false;
}
// The gun swung straight on at speed, so far, and back as fast.
void Swing(Sim& s, float speed, float far_, float rest = 0.2f) {
    const float home = s.grip[2];
    const int n = static_cast<int>(std::ceil(far_ / speed * s.hz));
    for (int i = 1; i <= n; ++i)
        s.grip[2] = home - far_ * static_cast<float>(i) / static_cast<float>(n), s.Frame();
    s.Run(rest);
    for (int i = n - 1; i >= 0; --i)
        s.grip[2] = home - far_ * static_cast<float>(i) / static_cast<float>(n), s.Frame();
    s.Run(0.2f);
}

void KnockSwing() {
    for (const float hz : {72.0f, 90.0f, 120.0f}) {
        float loud[3], hard[3], seconds[3];
        int knocks[3];
        const float speeds[3] = {0.2f, 1.0f, 3.0f};
        for (int k = 0; k < 3; ++k) {
            Rig r;
            Start(r, hz);
            r.s.boxes.push_back(r.s.WallAhead(0.20f, 0.0f));
            r.s.Run(0.3f);
            Swing(r.s, speeds[k], 0.28f);
            knocks[k] = Knocks(), loud[k] = Loud(), hard[k] = Hard(), seconds[k] = g_game.felt.empty() ? 0.0f : g_game.felt[0].seconds;
        }
        Report("K1", "swung at a wall at 0.2, 1 and 3 m/s: one knock each, louder and felt harder the faster",
               knocks[0] == 1 && knocks[1] == 1 && knocks[2] == 1 && loud[0] < loud[1] - 5 && loud[1] < loud[2] - 3 && loud[2] <= -16.0f && loud[0] >= -40.0f && hard[0] < hard[1] && hard[1] < hard[2] && hard[0] > 0.1f &&
                   seconds[0] >= 0.0199f && seconds[2] <= 0.0401f && seconds[0] < seconds[2],
               "%.0f Hz: %d, %d and %d knocks; %.0f, %.0f and %.0f dB; taps %.2f, %.2f and %.2f, %.0f to %.0f ms", hz, knocks[0], knocks[1], knocks[2], loud[0], loud[1], loud[2], hard[0], hard[1], hard[2],
               seconds[0] * 1000, seconds[2] * 1000);
    }
}

void KnockLean() {
    std::mt19937 dice(3);
    std::normal_distribution<float> tremble(0.0f, 1.0f);
    for (const float deep : {0.0f, 0.05f, 0.30f}) {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.15f, 20.0f));
        r.s.Run(0.3f);
        const float home = r.s.grip[2];
        for (int i = 0; i < 72 * 20; ++i) {
            r.s.grip[2] = home - std::fmin(0.8f * i / 72.0f, 0.15f + deep) + 0.004f * std::sin(i * 0.31f) + 0.001f * tremble(dice);
            r.s.Frame();
        }
        Report("K2a", "leaned on a wall for 20 s: one knock", Knocks() == 1 && g_game.felt.size() == 1, "%.0f cm on: %d knocks, %zu taps", deep * 100, Knocks(), g_game.felt.size());
    }
    {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.10f, 0.0f));
        r.s.Run(0.3f);
        const float home = r.s.grip[2];
        for (int i = 0; i < 20; ++i)
            r.s.grip[2] = home - 0.0855f * (i + 1) / 20.0f, r.s.Frame();
        for (int i = 0; i < 72 * 10; ++i)
            r.s.grip[2] = home - 0.0855f + 0.002f * std::sin(i * 1.3f), r.s.Frame();
        Report("K2b", "a tremble of 2 mm right at the wall's face for 10 s: one knock", Knocks() == 1, "%d knocks", Knocks());
    }
    for (const bool walks : {false, true}) {
        Rig r;
        Start(r);
        Box wall = r.s.WallAhead(0.15f, 0.0f, 12.0f);
        r.s.boxes.push_back(wall);
        r.s.Run(0.3f);
        const float home = r.s.grip[2];
        for (int i = 0; i < 20; ++i)
            r.s.grip[2] = home - 0.17f * (i + 1) / 20.0f, r.s.Frame();
        const int before = Knocks();
        if (walks)
            r.s.walk[0] = 1.5f;
        for (int i = 0; i < 72 * 4; ++i) {
            if (!walks)
                r.s.grip[0] = 0.12f + 0.35f * std::sin(i * 0.05f);
            r.s.Frame();
        }
        r.s.walk[0] = 0.0f;
        r.s.Run(1.0f);
        Report("K2c", walks ? "walked 6 m along a wall with the muzzle on it, and stopped: nothing after the first" : "slid to and fro along it: nothing after the first", before == 1 && Knocks() == 1, "%d and then %d knocks", before,
               Knocks() - before);
    }
}

void KnockHits() {
    for (const float hz : {72.0f, 90.0f}) {
        Rig r;
        Start(r, hz);
        r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
        r.s.Run(0.3f);
        for (int i = 0; i < 5; ++i)
            Swing(r.s, 0.8f, 0.09f, 0.03f);
        std::set<std::string> takes;
        bool twice = false;
        std::string was;
        for (const Heard& h : g_game.heard)
            if (h.clip.rfind("hit_metal", 0) == 0)
                twice = twice || h.clip == was, was = h.clip, takes.insert(h.clip);
        Report("K3a", "tapped five times: five knocks, never the same take twice running", Knocks() == 5 && !twice && takes.size() >= 2, "%.0f Hz: %d knocks, %zu takes", hz, Knocks(), takes.size());
    }
    for (const float hz : {72.0f, 144.0f})
        for (const bool lies : {false, true}) {
            // The gun held up by something else all the while: its magazine on a table, or him lying down with it on the floor.
            Rig r;
            Start(r, hz);
            Box top;
            top.half[0] = top.half[2] = lies ? 20.0f : 1.0f, top.half[1] = lies ? 1.0f : 0.4f;
            const float under[3] = {r.s.grip[0], r.s.grip[1] - 0.17f + (lies ? 0.04f : 0.02f), r.s.grip[2]};
            r.s.ToWorld(under, top.at);
            top.at[1] -= top.half[1];
            if (lies)
                r.s.prone = true, r.s.head[1] = under[1] + 0.35f;
            r.s.boxes.push_back(top);
            r.s.Run(1.0f);
            g_game.Clear();
            r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
            r.s.Run(0.5f);
            const float up = r.s.world.rest.pushed + r.s.world.lift[0];
            for (int i = 0; i < 5; ++i)
                Swing(r.s, 0.8f, 0.09f, 0.03f), r.s.Run(0.3f);
            Report("K3f", lies ? "lying down with it, tapped at a wall five times: five" : "its magazine on a table, tapped at a wall five times: five", Knocks() == 5, "%.0f Hz: %d knocks, held %.1f cm up", hz, Knocks(), up * 100);
        }
    for (const float turn : {30.0f, 45.0f})
        for (const float off : {0.35f, 0.6f, 0.8f}) {
            // A wall at his side, one click of the stick toward it: the gun is at it, and nobody moved it.
            Rig r;
            Start(r);
            const float at[3] = {off, 1.4f, 0.0f};
            Box wall;
            r.s.ToWorld(at, wall.at);
            wall.at[0] += 0.1f, wall.half[0] = 0.1f, wall.half[1] = 2.0f, wall.half[2] = 6.0f;
            r.s.boxes.push_back(wall);
            r.s.Run(0.5f);
            g_game.Clear();
            for (int k = 0; k < 3; ++k)
                r.s.bodyYaw -= turn * kDeg, r.s.Run(0.8f);
            for (int k = 0; k < 6; ++k)
                r.s.bodyYaw += turn * kDeg, r.s.Run(0.8f);
            Report("K3g", "turned by the stick's steps with a wall at his side: no knock", Knocks() == 0 && g_game.felt.empty(), "%.0f degrees, the wall %.2f m off: %d knocks", turn, off, Knocks());
        }
#if __has_include("../src/gunslide.h")
    for (int part = 0; part < 3; ++part) {
        // Its stock driven back at a wall behind it; its magazine swung sideways at a low one (the barrel passes over that), at its side, and at its very top.
        Rig r;
        Start(r);
        Box wall;
        const float behind[3] = {r.s.grip[0], 1.4f, r.s.grip[2] + 0.25f + 0.10f + 0.1f}, low[3] = {r.s.grip[0] + 0.012f + 0.10f + 0.1f, r.s.grip[1] - (part == 1 ? 0.01f : 0.08f) - 1.0f, r.s.grip[2] - 0.15f};
        r.s.ToWorld(part ? low : behind, wall.at);
        wall.half[0] = part ? 0.1f : 2.0f, wall.half[1] = part ? 1.0f : 2.0f, wall.half[2] = part ? 1.0f : 0.1f;
        r.s.boxes.push_back(wall);
        r.s.Run(0.5f);
        g_game.Clear();
        const int axis = part ? 0 : 2;
        const float home = r.s.grip[axis];
        for (int pass = 0; pass < 3; ++pass) {
            for (int i = 1; i <= 20; ++i)
                r.s.grip[axis] = home + 0.01f * i, r.s.Frame();
            r.s.Run(1.0f);
            for (int i = 19; i >= 0; --i)
                r.s.grip[axis] = home + 0.01f * i, r.s.Frame();
            r.s.Run(0.5f);
        }
        Report("K3h", part == 2 ? "its magazine swung sideways at a lower one's top edge, three times: three" : part ? "its magazine swung sideways at a low wall, three times: three" : "its stock driven back at a wall, three times: three", Knocks() == 3 && g_game.felt.size() == 3, "%d knocks, %zu taps, %.0f dB", Knocks(),
               g_game.felt.size(), Loud());
    }
#endif
    {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.8f, 0.0f));
        r.s.walk[2] = -2.0f;
        r.s.Run(0.5f);
        r.s.walk[2] = 0.0f;
        r.s.Run(1.5f);
        Report("K3b", "walked into a wall at 2 m/s, the gun held still: one knock, as fast as he walks", Knocks() == 1 && Loud() > -24.0f, "%d knocks at %.0f dB", Knocks(), Loud());
    }
    {
        Rig r;
        Start(r);
        Box post = r.s.WallAhead(-0.35f, 0.0f, 0.03f, 1.0f);
        post.half[2] = 0.03f;
        post.at[0] += 0.25f;
        r.s.boxes.push_back(post);
        r.s.Run(0.3f);
        for (int i = 0; i < 30; ++i)
            r.s.grip[0] += 1.2f / 72.0f, r.s.Frame();
        Report("K3c", "the barrel's side swung against a post at 1.2 m/s: a knock", Knocks() == 1, "%d knocks at %.0f dB", Knocks(), Loud());
    }
    {
        Rig r;
        Start(r);
        Box table;
        table.half[0] = 1.0f, table.half[1] = 0.4f, table.half[2] = 1.0f;
        for (int i = 0; i < 3; ++i)
            table.at[i] = r.s.realTip[i];
        table.at[1] = r.s.realTip[1] - 0.30f - 0.4f;
        r.s.boxes.push_back(table);
        r.s.Run(0.3f);
        const float home = r.s.grip[1];
        for (int i = 0; i < 60; ++i)
            r.s.grip[1] = home - std::fmin(1.0f * i / 72.0f, 0.14f), r.s.Frame();
        r.s.Run(5.0f);
        Report("K3d", "put down on a table at 1 m/s and left there: one knock (three of its parts on it)", Knocks() == 1, "%d knocks at %.0f dB", Knocks(), Loud());
    }
    {
        // The floor under his own feet, and he lies down: his eye from 1.6 to 0.3 m, the gun in the ground.
        Rig r;
        Start(r);
        Box floor;
        floor.half[0] = floor.half[2] = 20.0f, floor.half[1] = 1.0f;
        floor.at[0] = static_cast<float>(r.s.body[0]), floor.at[1] = static_cast<float>(r.s.body[1]) - 1.0f, floor.at[2] = static_cast<float>(r.s.body[2]);
        r.s.boxes.push_back(floor);
        r.s.Run(0.5f);
        r.s.walk[1] = -1.6f;
        r.s.Run(1.3f / 1.6f);
        r.s.walk[1] = 0.0f, r.s.prone = true;
        r.s.Run(5.0f);
        const int down = Knocks();
        const float loud = Loud();
        // ... and crawls 5 m with it on the ground.
        r.s.walk[2] = -0.8f;
        r.s.Run(6.0f);
        r.s.walk[2] = 0.0f;
        r.s.Run(1.0f);
        Report("K3e", "lying down with the gun: one knock on the floor, a soft one; crawling with it lying there: none", down == 1 && loud < -24.0f && Knocks() == 1, "%d at %.0f dB, then %d", down, loud, Knocks() - down);
    }
}

void KnockShut() {
    const char* const kWhat[] = {"a scene ends with the gun at a wall", "a load ends so", "he leaves a seat so", "another gun comes to hand so"};
    for (int k = 0; k < 4; ++k) {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.10f, 0.0f));
        r.s.Run(0.3f);
        if (k == 0 || k == 2)
            r.s.shut = k == 0 ? solid::Why::kScene : solid::Why::kSeat;
        else if (k == 3)
            r.s.gun = false;
        const float home = r.s.grip[2];
        for (int i = 0; i < 40; ++i) {
            if (k == 1 && i == 5)
                r.s.time += 6.0, g_game.now += 6.0, r.s.Frame(true);  // (6 s without a frame)
            else if (k != 1)
                r.s.Frame();
            r.s.grip[2] = home - 0.15f;
        }
        r.s.shut = solid::Why::kHolds, r.s.gun = true;
        r.s.Run(2.0f);
        const int silent = Knocks();
        r.s.grip[2] = home;
        r.s.Run(0.5f);
        Swing(r.s, 1.0f, 0.15f);
        Report("K4a", kWhat[k], silent == 0 && Knocks() == 1, "%d knocks as it came back, %d for a hit after", silent, Knocks() - silent);
    }
    {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
        r.s.Run(0.3f);
        g_game.trigger = true;
        Swing(r.s, 1.0f, 0.10f);
        g_game.trigger = false;
        const size_t heard = g_game.heard.size(), felt = g_game.felt.size();
        r.s.Run(0.5f);
        Swing(r.s, 1.0f, 0.10f);
        Report("K4b", "a hit while he fires: neither heard nor felt; half a second after, heard", heard == 0 && felt == 0 && Knocks() == 1, "%zu heard, %zu felt; then %d", heard, felt, Knocks());
    }
    {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
        r.s.Run(0.3f);
        gunknock::ReadWords("gunknock 0");
        const int asked = g_game.asked;
        Swing(r.s, 1.0f, 0.10f);
        Report("K4c", "gunknock 0: nothing heard, felt or asked", g_game.heard.empty() && g_game.felt.empty() && g_game.asked == asked, "%zu, %zu, %d", g_game.heard.size(), g_game.felt.size(), g_game.asked - asked);
    }
    {
        Rig r;
        Start(r);
        Box man = r.s.WallAhead(0.05f, 0.0f, 0.3f, 1.0f);
        man.what = ground::kCharacter, man.entity = 77;
        r.s.boxes.push_back(man);
        r.s.Run(3.0f);  // (till the ray up the trigger hand's arm, asked for a while after he was put here, rests: solid.h asks the soldiers' one only as far as that one's end then)
        Swing(r.s, 1.0f, 0.10f);
        Report("K4d", "a man who stands there: felt, not heard", g_game.heard.empty() && g_game.felt.size() == 1, "%zu heard, %zu felt", g_game.heard.size(), g_game.felt.size());
    }
}

void KnockGrounds() {
    struct Row {
        const char* name;
        int physics;
        uint8_t floor;
        const char *of, *on;
    };
    // (physics: the game's own materials', brass.h GroundOfPhysics)
    static constexpr Row kRows[] = {{"concrete", 2, 0, "hit_metal", "land_tarmac"}, {"tarmac", 17, 0, "hit_metal", "land_tarmac"}, {"tiles", 2, 2, "hit_metal", "land_tarmac"}, {"marble", 2, 1, "hit_metal", "land_tarmac"},
                                    {"wood", 13, 0, "hit_metal", "land_wood"},      {"metal", 3, 0, "hit_metal", "land_metal"},   {"dirt", 19, 0, nullptr, "land_dirt"},          {"gravel", 11, 0, "hit_metal", "land_dirt"},
                                    {"grass", 16, 0, nullptr, "land_grass"},        {"sand", 12, 0, nullptr, "land_dirt"},        {"cloth", 15, 0, nullptr, "land_grass"}};
    float pitch[3] = {};
    for (const Row& row : kRows) {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.12f, 0.0f));
        g_game.physics[100] = row.physics, g_game.floors[100] = row.floor;
        r.s.Run(0.3f);
        double sum = 0.0;
        int n = 0;
        bool stray = false;
        for (int k = 0; k < 6; ++k)
            Swing(r.s, 1.5f, 0.16f);
        for (const Heard& h : g_game.heard) {
            const bool of = row.of && h.clip.rfind(row.of, 0) == 0, on = h.clip.rfind(row.on, 0) == 0;
            stray = stray || !(of || on) || h.gain > 1.7f || h.gain <= 0.0f;
            if (of)
                sum += h.pitch, ++n;
        }
        if (&row - kRows < 4 && &row - kRows != 1)
            pitch[(&row - kRows) ? (&row - kRows) - 1 : 0] = static_cast<float>(sum / std::max(n, 1));
        Report("K5a", row.name, Knocks() == 6 && Any(row.on) && (!row.of || Any(row.of)) && !stray, "%d knocks, %zu recordings (%s%s%s), %.0f dB at the most", Knocks(), g_game.heard.size(), row.on, row.of ? " and " : "",
               row.of ? row.of : "", Loud());
    }
    Report("K5b", "concrete, tiles and marble told apart by their pitch", pitch[1] > pitch[2] + 0.02f && pitch[2] > pitch[0] + 0.02f, "%.2f, %.2f and %.2f", pitch[0], pitch[1], pitch[2]);
    for (const auto& [shape, clip] : {std::pair<const char*, const char*>{"mp7", "hit_plastic"}, {"m240", "hit_heavy"}, {"m4a1", "hit_metal"}}) {
        Rig r;
        Start(r);
        g_game.shape = shape;
        g_game.physics[100] = 2;
        // (The Sim's gun is the M416's number: another's here.)
        r.s.stepped = [&r](const solid::World& w, const solid::FrameIn& f, const solid::HandIn*) {
            solid::World copy = w;
            solid::FrameIn in = f;
            solidrun::HandIn hands[2];
            hands[1].onGun = true;
            copy.gunId = in.gunId = 4711;
            g_game.now += f.dt;
            gunknock::Step(copy, in, hands, r.at);
        };
        r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
        r.s.Run(0.3f);
        Swing(r.s, 1.5f, 0.10f);
        Report("K5c", "what the gun is of", Knocks() == 1 && Any(clip), "the %s: %d knocks, %s", shape, Knocks(), g_game.heard.empty() ? "nothing" : g_game.heard[0].clip.c_str());
    }
    {
        Rig r;
        Start(r);
        g_game.physics[100] = 16;
        for (int k = 0; k < 4; ++k)
            g_game.missing.insert("land_grass_v" + std::to_string(k) + "_loose");
        r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
        r.s.Run(0.3f);
        for (int k = 0; k < 3; ++k)
            Swing(r.s, 1.5f, 0.10f);
        int said = 0;
        for (const std::string& l : g_game.log)
            said += l.find("isn't among the sounds") != std::string::npos;
        Report("K5d", "a recording that isn't there: silence, one line, the tap all the same", g_game.heard.empty() && said == 1 && g_game.felt.size() == 3, "%zu heard, %d lines, %zu taps", g_game.heard.size(), said, g_game.felt.size());
    }
    float pans[2];
    for (int k = 0; k < 2; ++k) {
        Rig r;
        Start(r);
        r.s.grip[0] = k ? 0.35f : -0.35f;
        r.s.Run(0.3f);
        r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
        r.s.Run(0.3f);
        g_game.Clear();
        Swing(r.s, 1.0f, 0.10f);
        pans[k] = g_game.heard.empty() ? 0.0f : g_game.heard[0].pan;
    }
    Report("K5e", "heard from where it hits", pans[0] < -0.15f && pans[1] > 0.15f, "left %+.2f, right %+.2f", pans[0], pans[1]);
}

void KnockHands() {
    {
        Rig r;
        for (int both = 0; both < 2; ++both) {
            Start(r);
            r.onGun[0] = both != 0;
            r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
            r.s.Run(0.3f);
            Swing(r.s, 1.0f, 0.10f);
            const bool right = g_game.felt.size() == 1 && g_game.felt[0].side == 1, two = g_game.felt.size() == 2 && g_game.felt[0].side != g_game.felt[1].side;
            Report("K6a", both ? "both hands on the gun: a tap in both" : "one hand on it: in that one", both ? two : right, "%zu taps", g_game.felt.size());
        }
        // Free hands asleep: hands.cpp says of the left alone that it's on it; the right has its grip all the same. Awake, the left alone, the right one lost: in the left.
        for (const bool asleep : {true, false}) {
            Start(r);
            r.onGun[0] = true, r.onGun[1] = false;
            r.at.away[0] = r.at.away[1] = -1.0f, r.at.goes[0] = 1.0f, r.at.goes[1] = asleep ? 1.0f : 0.0f;
            r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
            r.s.Run(0.3f);
            Swing(r.s, 1.0f, 0.10f);
            const bool two = g_game.felt.size() == 2 && g_game.felt[0].side != g_game.felt[1].side, left = g_game.felt.size() == 1 && g_game.felt[0].side == 0;
            Report("K6a", asleep ? "free hands asleep, both hands on it: a tap in both" : "the left hand alone: in that one", asleep ? two : left, "%zu taps", g_game.felt.size());
        }
    }
    for (int k = 0; k < 3; ++k) {
        // He walks into a wall with a magazine in his left hand; the hand swung at the wall while he strolls along it; and only strolling, the hand well off it.
        Rig r;
        Start(r);
        g_game.physics[100] = 2;
        r.s.words.hands = true, r.s.hands = true, r.s.gun = false;
        for (int side = 0; side < 2; ++side)
            r.s.palm[side][0] = side ? 0.3f : -0.3f, r.s.palm[side][1] = 1.3f, r.s.palm[side][2] = -0.35f, r.s.hand[side].free = true;
        r.holds[0] = true, r.onGun[1] = false;
        Box wall;
        const float ahead[3] = {-0.3f, 1.3f, -0.35f - 0.108f - (k == 0 ? 0.6f : 0.12f) - 0.1f};
        r.s.ToWorld(ahead, wall.at);
        wall.half[0] = 12.0f, wall.half[1] = 2.0f, wall.half[2] = 0.1f;
        r.s.boxes.push_back(wall);
        r.s.Run(0.5f);
        g_game.Clear();
        r.s.walk[k == 0 ? 2 : 0] = k == 0 ? -1.5f : 0.6f;
        r.s.Run(k == 0 ? 0.45f : 0.6f);
        if (k == 1) {
            for (int i = 1; i <= 15; ++i)
                r.s.palm[0][2] = -0.35f - 0.20f * i / 15.0f, r.s.Frame();
            r.s.Run(0.5f);
        }
        if (k == 0)
            r.s.walk[2] = 0.0f;
        r.s.Run(2.0f);
        r.s.walk[0] = 0.0f;
        r.s.Run(1.0f);
        Report("K6c", k == 0 ? "walked into a wall with a magazine in the hand: one knock" : k == 1 ? "the hand swung at the wall while he strolls along it: one" : "only strolling along it: none",
               Knocks() == (k < 2) && g_game.felt.size() == static_cast<size_t>(k < 2), "%d knocks, %zu taps, %.0f dB", Knocks(), g_game.felt.size(), Loud());
    }
    for (int k = 0; k < 3; ++k) {
        Rig r;
        Start(r);
        g_game.shape = k == 1 ? "ak74" : "m4a1";
        g_game.physics[100] = 2;
        r.s.words.hands = true, r.s.hands = true, r.s.gun = false;
        for (int side = 0; side < 2; ++side) {
            r.s.palm[side][0] = side ? 0.3f : -0.3f, r.s.palm[side][1] = 1.3f, r.s.palm[side][2] = -0.35f;
            r.s.hand[side].free = true;
        }
        r.holds[0] = true, r.knife[0] = k == 2;
        r.onGun[1] = false;
        Box wall;
        wall.half[0] = wall.half[1] = 2.0f, wall.half[2] = 0.1f;
        float at[3];
        const float ahead[3] = {-0.3f, 1.3f, -0.35f - 0.108f - 0.15f};
        r.s.ToWorld(ahead, at);
        std::memcpy(wall.at, at, sizeof(at)), wall.at[2] -= 0.1f;
        r.s.boxes.push_back(wall);
        r.s.Run(0.5f);
        g_game.Clear();
        for (int pass = 0; pass < 2; ++pass) {
            for (int i = 1; i <= 15; ++i)
                r.s.palm[0][2] = -0.35f - 0.20f * i / 15.0f, r.s.palm[1][2] = r.s.palm[0][2], r.s.Frame();
            r.s.Run(1.0f);
            for (int i = 14; i >= 0; --i)
                r.s.palm[0][2] = -0.35f - 0.20f * i / 15.0f, r.s.palm[1][2] = r.s.palm[0][2], r.s.Frame();
            r.s.Run(0.4f);
        }
        bool left = true;
        for (const Felt& f : g_game.felt)
            left = left && f.side == 0;
        Report("K6b", k == 2 ? "the knife in the left hand hits a wall, the empty right one beside it" : k == 1 ? "a plastic magazine in it" : "a metal one", Knocks() == 2 && g_game.felt.size() == 2 && left && Any(k == 1 ? "hit_plastic" : "hit_metal"),
               "%d knocks of 2, %zu taps, in the left %s; %s", Knocks(), g_game.felt.size(), left ? "alone" : "NOT alone", g_game.heard.empty() ? "nothing" : g_game.heard[0].clip.c_str());
    }
}

void KnockLanding() {
    std::vector<Box> boxes;
    Box floor;
    floor.at[0] = 612.0f, floor.at[1] = 39.0f, floor.at[2] = -1044.0f, floor.half[0] = floor.half[2] = 5.0f, floor.half[1] = 1.0f;
    boxes.push_back(floor);
    g_game.boxes = &boxes;
    static int s_id = 1000;
    const int origin[3] = {612, 40, -1044};
    for (const auto& [physics, kind, word] : {std::tuple<int, int, const char*>{17, 5, "tarmac"}, {2, 2, "tarmac"}, {17, 4, "tarmac"}, {13, 5, "wood"}, {3, 1, "metal"}, {16, 5, "grass"}, {19, 5, "dirt"}}) {
        g_game.physics[100] = physics, g_game.Clear();
        gunknock::ReadWords("");
        g_game.now += 200.0;
        const int id = ++s_id;
        loose::Result r;
        r.poses = 1;
        r.pose[0].id = id, r.pose[0].kind = kind;
        r.pose[0].bone[0] = r.pose[0].bone[5] = r.pose[0].bone[10] = 1.0f;
        for (int i = 0; i < 30; ++i) {
            const float t = i / 72.0f;
            r.pose[0].bone[7] = 1.0f - 4.9f * t * t;
            gunknock::Fall(r, origin);
            g_game.now += 1.0 / 72.0;
        }
        const float at[3] = {0.05f, 0.0f, 0.02f};
        float pitch = 1.0f;
        const std::string got = gunknock::LandsOn(id, at, origin, "dirt", pitch);
        Report("K7a", "let fall on it", got == word && pitch > 0.8f && pitch < 1.25f, "physics material %d, kind %d: as on %s, pitch %.2f", physics, kind, got.c_str(), pitch);
        gunknock::ReadWords("landground 0");
        pitch = 1.0f;
        const std::string was = gunknock::LandsOn(id, at, origin, "dirt", pitch);
        if (physics == 17)
            Report("K7b", "landground 0: dirt, as before", was == "dirt" && pitch == 1.0f, "%s", was.c_str());
    }
    gunknock::ReadWords("");
    g_game.now += 200.0;
    float pitch = 1.0f;
    const float far_[3] = {50.0f, 0.0f, 0.0f};
    Report("K7c", "nothing known there: as before", std::string(gunknock::LandsOn(1, far_, origin, "dirt", pitch)) == "dirt" && pitch == 1.0f, "dirt");
}

void KnockWords() {
    const Words none = gunknock::Read(nullptr), off = gunknock::Read("a 1\r\ngunknock 0\r\nb\r\n"), log = gunknock::Read("gunknock 1 log"), vol = gunknock::Read("gunknock 1 log 0.5\nlandground 0\n"), bad = gunknock::Read("gunknock 1 nan\ngunknock2 0\n"),
                again = gunknock::Read("gunknock 0\ngunknock 1 0.7");
    Report("K8a", "the words", none.on && none.lands && !none.log && none.volume == 1.0f && !off.on && log.on && log.log && vol.log && vol.volume == 0.5f && !vol.lands && bad.on && bad.volume == 1.0f && again.on && again.volume == 0.7f, "");
    Report("K8b", "whose lines they are", gunknock::Taken("gunknock 1") && gunknock::Taken("  landground 0\r\n") && gunknock::Taken("gunknock") && !gunknock::Taken("gunknocks 1") && !gunknock::Taken("landing 1"), "");
    // Numbers that are none.
    {
        gunknock::Track t;
        gunknock::Knock k;
        std::mt19937 dice(9);
        std::uniform_real_distribution<float> any(-3.0f, 3.0f);
        int knocks = 0;
        bool fine = true;
        for (int i = 0; i < 20000; ++i) {
            gunknock::Seen s;
            s.known = i % 97 != 0, s.answered = i % 3 != 0, s.held = i % 5 == 0;
            for (int n = 0; n < i % 9; ++n) {
                gunknock::Touch c;
                for (int j = 0; j < 3; ++j)
                    c.at[j] = i % 11 == 0 ? NAN : any(dice), c.normal[j] = any(dice);
                c.gap = i % 13 == 0 ? INFINITY : any(dice), c.toward = i % 17 == 0 ? NAN : any(dice);
                s.Add(c);
            }
            if (t.Step(i / 72.0, s, k))
                ++knocks, fine = fine && solid::Fine(k.touch.at, 3) && std::isfinite(k.speed) && k.speed > 0.0f;
        }
        gunknock::Choice choice;
        for (int st = 0; st < gunknock::kStuffs; ++st)
            for (int g = 0; g < brass::kGrounds; ++g)
                for (const float v : {0.0f, 0.05f, 0.5f, 3.0f, 14.0f})
                    for (const float m : {0.0f, 0.5f, 3.0f}) {
                        const gunknock::Sound s = gunknock::SoundOf(static_cast<gunknock::Stuff>(st), static_cast<brass::Ground>(g), v, m, 1.0f, choice);
                        for (int n = 0; n < s.n; ++n)
                            fine = fine && s.part[n].piece && s.part[n].piece->clip && s.part[n].gain > 0.0f && s.part[n].gain <= 1.6f && s.part[n].pitch >= 0.5f && s.part[n].pitch <= 2.0f && s.part[n].db <= gunknock::kLoudest + 0.01f;
                        const gunknock::Tap tap = gunknock::TapOf(static_cast<gunknock::Stuff>(st), static_cast<brass::Ground>(g), v);
                        fine = fine && tap.amplitude >= 0.0f && tap.amplitude <= 0.9f && tap.seconds >= 0.0199f && tap.seconds <= 0.0401f;
                    }
        Report("K8c", "rubbish in: never a number that is none out, never two knocks in a tenth of a second", fine && knocks > 0 && knocks < 20000 / 72 * 10, "%d knocks in %d s", knocks, 20000 / 72);
    }
    {
        Rig r;
        Start(r);
        r.s.boxes.push_back(r.s.WallAhead(0.05f, 0.0f));
        r.s.grip[2] -= 0.10f;
        double spent = 0.0;
        const auto inner = r.s.stepped;
        r.s.stepped = [&](const solid::World& w, const solid::FrameIn& f, const solid::HandIn* h) {
            const auto from = std::chrono::steady_clock::now();
            inner(w, f, h);
            spent += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count();
        };
        const int asked = g_game.asked;
        r.s.Run(20.0f);
        Report("K8d", "20 s at a wall: what a picture costs, and its own rays", spent / 1440.0 < 20.0 && g_game.asked - asked < 40, "%.2f us a picture, %d rays", spent / 1440.0, g_game.asked - asked);
    }
    std::string run, skinText, handsText, soundText;
    Slurp("src\\solidrun.cpp", run), Slurp("src\\skin.cpp", skinText), Slurp("src\\hands.cpp", handsText), Slurp("src\\sounds.cpp", soundText);
    Report("K8e", "the wiring", InOrder(run, {"solid::StepHand(g_world", "    Send();", "gunknock::Step(g_world, g_in, in, g_beside);"}) && InOrder(skinText, {"gunknock::ReadWords(\"\");", "gunknock::ReadWords(text);", "gunknock::TakenLine(line)"}) &&
                                            InOrder(handsText, {"gunknock::Fall(r, f.origin);", "gunknock::LandsOn(hit.id", "gunknock::LandsOn(hit.id", "sounds::PlayAt(name, pan, 1.0f, landPitch);"}) &&
                                            InOrder(soundText, {"if (seconds > 0.0f) {", "void PlayPart("}),
           "solidrun.cpp %zu, skin.cpp %zu, hands.cpp %zu, sounds.cpp %zu bytes", run.size(), skinText.size(), handsText.size(), soundText.size());
}

}  // namespace

int main() {
    KnockSwing();
    KnockLean();
    KnockHits();
    KnockShut();
    KnockGrounds();
    KnockHands();
    KnockLanding();
    KnockWords();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
