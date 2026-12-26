// stabkilltest: the knife's point into an enemy kills him at once (src/stabkill.h, src/knifestab.h, and src/stabkillrun.cpp compiled in with every call
// out of it stubbed; docs/research/knife.md section 11).
//   J1  who may be killed, in made-up memory: enemies of 49, 75, 100 and 400 health; the damage's blocks: health + 100, the flag 8, a giver of type 5
//   J2  each refused with its own reason: a friend, a side not known, your own not known, your player missing or pointing elsewhere, no damage taken now,
//       another's health module, a module or a state of another man's, not a living state, no health, immortal by either byte, FakeImmortal, unarmed (and
//       let through by the word), freed, gone from the table, yourself; +0x544 with the immortal byte: killed, as the game has it
//   K1  a thrust is one stab, never two: at 0.05 to 6 m/s, from the front, both sides, behind, over the shoulder and 45 degrees across, into the torso,
//       neck, head, thigh, shin and upper arm, at 72, 90 and 120 pictures a second, 1 mm of noise, on his bones and on the posed shape
//   K2  ... on a man crouched, prone, running (toward the blade, away, legs going) and turning
//   K3  slashes: none is a stab
//   K4  nothing for: a push that stops 4 cm in, a blade 40 degrees off its way (35 is one), walking past with the knife hanging in either hand, walking
//       into him so, a hand hanging still, a blade first found inside him, a 30 cm jump into him, the tracking lost and back with the blade in him
//   K8  him walking onto a knife held low at the hip, the player standing or walking too: nothing; the hand then pushing it in, or him walking onto a
//       blade held out at him: a stab each
//   K5  him running onto a held blade; the player walking the blade held out into him: a stab each
//   K6  two men in a line: the first dies, the second only after the point has been out of both and in again; after a stab he falls off: the next man may
//       be stabbed; the pulse as it comes out once
//   K7  the machete's own guard and tip; past the knife's reach: refused
//   B1  his bones read by their names; old ones (standing bones on a man since crouched), unknown names, another's place, no number: the posed shape
//   W1  a wall between: refused once, never killed; the answer 1, 2, 3 and 6 frames late: a stab still; never back, lost for good, no cast to be had: none
//   H1  a swing held back: from behind a fast thrust makes the stab and no Fire; no stab: handed back within 120 ms, the same man and point; a slash from
//       behind and a thrust from the front: never held
//   F1  in what order he dies: from the front the game's Fire, its hit kills him at 80 ms: no call; it misses: the call at 130 ms; Fire not pressed: at
//       once; "knifestabwait 0", "knifestabfire" 0, 1 and 2; from behind: at once
//   R1  the whole of it at run time, from the front, the side and behind: the pulse, the call's order, arguments and 16-byte alignment, his death, the line;
//       from the side and behind the knife's Fire only once he's dead, never with another man near, never with "knifestabfire 1"
//   R10 a runtime that gives no speed: a stab all the same; its controller not located: none
//   R2  a friend, an immortal, an unarmed man: no pulse, no call, said once a man and a reason; "knifestab look": said, never called
//   R3  between the contact and the call a scene, a load, the player's new life, the word off, the knife put away, 300 ms without a server's tick: nothing
//       is called and nothing stays pending; one a tick; another thread's tick does nothing
//   R4  a man still alive after it: said, never called again for that stab; a prompt on Fire up (pickups.h's, or the hook's own word): the stab stays out
//   R5  a fault in the game's call: off for the session, said once
//   X1/X2 the game's code as read in both builds; the other build's table fails; a byte changed in any piece names it; the look-alike of the damage's way in
//       isn't taken; the takedown makes the same call with the same blocks; the game's friendly fire compares +0x31C with the soldier's +0xA4, his setter
//       writes there; a takedown can't begin on a dead man (his health's state asked first, only the living three saying yes)
//       (bf3_mem.exe, bf3_mem_20261210_update.exe beside the test, in KNIFEHIT_DUMPS, or in the project's build folder; SKIP without them)
//   S1  the wiring in src\
//   T   a frame's time with the knife in the hand and nobody within 4 m, and with 3 men near it; off
// The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

static ULONGLONG g_now = 5000000;
static ULONGLONG FakeTicks() {
    return g_now;
}
#define GetTickCount64 FakeTicks
#include "../src/stabkillrun.cpp"
#undef GetTickCount64
#include "../src/kniferows.h"

namespace {

int g_counted = 0, g_failed = 0;
void Report(const char* id, const char* what, bool ok, const char* format, ...) {
    char detail[1200];
    va_list args;
    va_start(args, format);
    std::vsnprintf(detail, sizeof(detail), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !ok;
    std::printf("%s %-3s %s\n         %s\n", ok ? "PASS" : "FAIL", id, what, detail);
    std::fflush(stdout);
}

// ---------------------------------------------------------------- made-up memory ----------------------------------------------------------------
constexpr size_t kArena = 1u << 20;
uint8_t* g_arena = nullptr;
uint32_t g_base = 0, g_used = 0;
uint32_t Alloc(uint32_t n) {
    g_used = (g_used + 15) & ~15u;
    const uint32_t at = g_base + g_used;
    std::memset(g_arena + g_used, 0, n);
    g_used += n;
    return at;
}
template <class T>
void Put(uint32_t at, T v) {
    std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(at)), &v, sizeof(v));
}
template <class T>
T Get(uint32_t at) {
    T v;
    std::memcpy(&v, reinterpret_cast<const void*>(static_cast<uintptr_t>(at)), sizeof(v));
    return v;
}
void Put3(uint32_t at, const float* v) {
    for (int i = 0; i < 3; ++i)
        Put(at + 4u * static_cast<uint32_t>(i), v[i]);
}

struct Vts {
    uint32_t soldier = 0, physics = 0, module = 0, living = 0, dead = 0, bones = 0, drawn = 0, drawnBones = 0;
} g_vt;
uint32_t g_table256 = 0, g_boneSkeleton = 0, g_boneParts = 0;
struct Soldier {
    uint32_t at = 0, physics = 0, proxy = 0, motion = 0, module = 0, state = 0, weapons = 0, capsules = 0, component = 0;
};
Soldier g_own, g_man[3];
uint32_t g_ownPlayer = 0;
// The same three as the game draws them (BuildDrawn): the client's context, its players' table, each man's player on both sides.
uint32_t g_context = 0, g_drawnTable = 0, g_server[3] = {}, g_client[3] = {};
Soldier g_drawn[3];
bool g_drawnThere = false;

// ---- The game's functions, the test's ----
struct Called {
    std::string order;
    stabkill::DamageInfo info{};
    uint32_t victim = 0, player = 0, type = 0;
    bool aligned = false;
    int calls = 0;
} g_called;
bool g_undying = false, g_faults = false;
void __fastcall TestGiverMake(void* g, void*) {
    std::memset(g, 0, sizeof(stabkill::DamageGiver));
    static_cast<uint32_t*>(g)[0] = 0x51CE;
    g_called.order += "make ";
}
void __fastcall TestGiverPlayer(void* g, void*, uint32_t player) {
    static_cast<uint32_t*>(g)[1] = player;
    g_called.order += "player ";
}
void __fastcall TestDamage(void* victim, void*, void* info, void* giver) {
    g_called.order += "damage ";
    ++g_called.calls;
    if (g_faults)
        *reinterpret_cast<volatile int*>(static_cast<uintptr_t>(8)) = 1;
    g_called.aligned = (reinterpret_cast<uintptr_t>(info) & 15) == 0;
    std::memcpy(&g_called.info, info, sizeof(g_called.info));
    const stabkill::DamageGiver* const g = static_cast<const stabkill::DamageGiver*>(giver);
    g_called.victim = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(victim));
    g_called.player = g->word[1], g_called.type = g->type;
    if (!g_undying)
        Put(g_called.victim + stabkill::kHealthAt, Get<float>(g_called.victim + stabkill::kHealthAt) - g_called.info.damage);
}
void __fastcall TestGiverEnd(void*, void*) {
    g_called.order += "end";
}
uint32_t Fn(const void* f) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(f));
}

const char* const kNames[9] = {"RightArm", "LeftArm", "Spine", "Head", "RightUpLeg", "LeftUpLeg", "RightLeg", "LeftLeg", "Head"};
Soldier MakeSoldier(int team, float health) {
    Soldier s;
    s.at = Alloc(0x600), s.physics = Alloc(0x200), s.proxy = Alloc(0x80), s.module = Alloc(0x500), s.state = Alloc(0x40), s.weapons = Alloc(0x80);
    const uint32_t phantom = Alloc(0x40);
    s.motion = Alloc(0x60);
    Put(s.at, g_vt.soldier), Put(s.at + 0x20, health), Put(s.at + 0xA4, team), Put(s.at + 0xA0, 0x0A5B1230u), Put(s.at + 0x194, s.physics);
    Put(s.at + 0x4E8, s.module), Put(s.at + 0x4EC, s.weapons), Put(s.weapons + 0x44, 0x00ABCDE0u);
    Put(s.module, g_vt.module), Put(s.module + 0x4B4, s.at), Put(s.module + 0x3E8, s.state);
    Put(s.state, g_vt.living), Put(s.state + 0x20, s.at);
    Put(s.physics, g_vt.physics), Put(s.physics + 0x60, s.proxy), Put(s.physics + 0x78, 1u), Put(s.proxy + 0x60, phantom), Put(phantom + 0x18, s.motion);
    // His bones' component: his list, two components, the second it; 9 capsules, the last for men far off.
    const uint32_t list = Alloc(0x40), other = Alloc(0x10), data = Alloc(0x80);
    s.component = Alloc(0x50), s.capsules = Alloc(9 * 0x50);
    Put(s.at + 0x08, 1u << 18), Put(s.at + 0x1C, list), Put(list, s.at), Put(list + 4, 2u << 8), Put(list + 0x10, other), Put(list + 0x20, s.component);
    Put(other, 0x1234u), Put(s.component, g_vt.bones), Put(s.component + 0x10, data), Put(s.component + 0x40, s.capsules), Put(data + 0x60, g_boneSkeleton);
    return s;
}
void Build() {
    g_used = 0;
    const auto vt = [] { return Alloc(4 * 128); };
    g_vt = {vt(), vt(), vt(), vt(), vt(), vt(), vt(), vt()};
    stabkill::Addr a;
    a.soldierVt = g_vt.soldier, a.moduleVt = g_vt.module, a.entities = g_table256 = Alloc(4 * 256);
    a.damage = Fn(&TestDamage), a.giverMake = Fn(&TestGiverMake), a.giverPlayer = Fn(&TestGiverPlayer), a.giverEnd = Fn(&TestGiverEnd);
    a.health = 0x5353, a.take = 0x6666, a.setTeam = 0x7272, a.give = 0x1111, a.stateTake = 0x2828;
    Put(g_vt.soldier + 4 * 53, a.health), Put(g_vt.soldier + 4 * 66, a.take), Put(g_vt.soldier + 4 * 72, a.setTeam);
    Put(g_vt.module, a.give), Put(g_vt.living + 4 * 28, a.stateTake), Put(g_vt.dead + 4 * 28, 0x2929u);
    stabkillrun::g_addr = a;
    static stabkill::CodeRow row[1];
    const uint32_t code = Alloc(32);
    for (uint32_t i = 0; i < 32; ++i)
        Put(code + i, static_cast<uint8_t>(i * 7));
    row[0] = {code, 32, stabkill::Fnv(reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(code)), 32), "a made-up piece"};
    stabkillrun::g_table = {row, 1};
    stabkillrun::g_anyBase = true;
    g_boneSkeleton = Alloc(0x20), g_boneParts = Alloc(16 + 9 * 0x90) + 16;
    Put(g_boneSkeleton + 0x0C, g_boneParts), Put(g_boneParts - 4, 9u);
    for (uint32_t i = 0; i < 9; ++i) {
        const uint32_t name = Alloc(16);
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(name)), kNames[i], std::strlen(kNames[i]) + 1);
        Put(g_boneParts + i * 0x90 + 0x20, name), Put(g_boneParts + i * 0x90 + 0x34, 0.1f), Put(g_boneParts + i * 0x90 + 0x80, static_cast<uint8_t>(i < 8));
    }
    g_own = MakeSoldier(1, 100.0f);
    g_ownPlayer = Alloc(0x400);
    // (As the running game's server has them, read on 2026-12-22: his soldier at +0x3C4, +0x3C8 and +0x3E8, and 0 at +0x3D8, the client player's place.)
    Put(g_own.at + 0x108, g_ownPlayer), Put(g_ownPlayer + 0x3C4, g_own.at), Put(g_ownPlayer + 0x3C8, g_own.at), Put(g_ownPlayer + 0x3E8, g_own.at), Put(g_ownPlayer + 0x3D8, 0u);
    for (Soldier& m : g_man)
        m = MakeSoldier(2, 75.0f);
    Put(g_table256 + 4 * 3, g_own.at);
    for (uint32_t i = 0; i < 3; ++i)
        Put(g_table256 + 4 * (10 + 7 * i), g_man[i].at);
    g_called = Called{};
    g_undying = g_faults = g_drawnThere = false;
}
// (As the running game has them, read on 2026-12-22: a table of 68, a man's player's number at +0x3B8 on the server's side and +0x3EC on the client's.)
void BuildDrawn() {
    const uint32_t manager = Alloc(0x100);
    g_context = Alloc(0x40), g_drawnTable = Alloc(4 * 68);
    Put(g_context + 0x30, manager), Put(manager + 0x08, 68u), Put(manager + 0xC0, g_drawnTable);
    for (uint32_t i = 0; i < 3; ++i) {
        const uint32_t number = 5 + 3 * i;
        g_drawn[i] = MakeSoldier(2, 75.0f);
        const Soldier& d = g_drawn[i];
        Put(d.at, g_vt.drawn), Put(d.at + 0x194, 0u), Put(d.at + poseread::kSoldierPhysics, d.physics), Put(d.component, g_vt.drawnBones);
        g_server[i] = Alloc(0x400), g_client[i] = Alloc(0x400);
        Put(g_man[i].at + 0x108, g_server[i]), Put(g_server[i] + 0x3B8, number);
        Put(g_client[i] + 0x3EC, number), Put(g_client[i] + 0x3D8, d.at), Put(g_drawnTable + 4 * number, g_client[i]);
    }
    g_drawnThere = true;
}
// A man's place, facing, stance and bones (by the joints given) into the made-up memory.
void Place(const Soldier& s, const knifehit::Man& m, const knifestab::Joints& j) {
    const float back[3] = {-m.forward[0], -m.forward[1], -m.forward[2]};  // (the game's is the way out of his back)
    Put3(s.motion + 0x30, m.at), Put3(s.physics + 0x120, back);
    Put(s.physics + 0x7C, static_cast<uint32_t>(m.pose)), Put(s.physics + poseread::kTarget, static_cast<uint32_t>(m.pose));
    const auto bone = [&](uint32_t i, const float* from, const float* to) {
        float u[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
        const float n = knifehit::Length(u);
        if (!knifestab::Unit(u))
            u[1] = 1.0f;
        const uint32_t c = s.capsules + i * 0x50;
        Put3(c + 0x10, u), Put3(c + 0x30, from), Put(c + 0x40, static_cast<uint8_t>(1));
        Put(g_boneParts + i * 0x90 + 0x30, n);  // (one data for all of them, as the game's: every man here has the same limbs)
    };
    for (uint32_t k = 0; k < 2; ++k)
        bone(k, j.shoulder[k], j.elbow[k]), bone(4 + k, j.hip[k], j.knee[k]), bone(6 + k, j.knee[k], j.ankle[k]);
    const float spine[3] = {0.5f * (j.hip[0][0] + j.hip[1][0]), 0.5f * (j.hip[0][1] + j.hip[1][1]) + 0.1f, 0.5f * (j.hip[0][2] + j.hip[1][2])};
    const float up[3] = {j.head[0], j.head[1] + 0.01f, j.head[2]}, chest[3] = {spine[0], spine[1] + 0.3f, spine[2]};
    bone(2, spine, chest), bone(3, j.head, up), bone(8, spine, chest);
}

// ---------------------------------------------------------------- the calls out of it ----------------------------------------------------------------
std::vector<std::string> g_log;
size_t g_logMark = 0;
int Said(const char* text) {
    int n = 0;
    for (size_t i = g_logMark; i < g_log.size(); ++i)
        n += g_log[i].find(text) != std::string::npos;
    return n;
}
const char* LastSaid(const char* text) {
    for (size_t i = g_log.size(); i > g_logMark; --i)
        if (g_log[i - 1].find(text) != std::string::npos)
            return g_log[i - 1].c_str();
    return "(not said)";
}
unsigned g_life = 7;
bool g_aside = false, g_standIn = false;
int g_buzz = 0, g_softBuzz = 0, g_hitFast = 0;
uint32_t g_sweep = 0;
bool g_wall = false, g_noCast = false;
int g_castWait = 2, g_castAge = 0;

}  // namespace

namespace camera {
bool SafeRead(uintptr_t address, void* out, size_t size) {
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(address), size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
}  // namespace camera
namespace logx {
void Write(const char* fmt, ...) {
    char line[2048];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx
namespace god {
uintptr_t PlayerServerSoldier() {
    return g_own.at;
}
unsigned SoldierSerial() {
    return g_life;
}
}  // namespace god
namespace ground {
uint32_t Sweep(const float*, const float*, uint32_t) {
    g_castAge = 0;
    return g_noCast ? 0 : ++g_sweep;
}
int SweepBack(uint32_t, SweepHit& h) {
    if (g_castAge < g_castWait)
        return 0;
    h = SweepHit{};
    h.hit = g_wall, h.along = 0.3f;
    return 1;
}
}  // namespace ground
namespace input {
void Buzz(int, float amplitude, float, float) {
    ++(amplitude > 0.5f ? g_buzz : g_softBuzz);
}
bool KnifeStandsAside() {
    return g_aside;
}
bool StandingIn() {
    return g_standIn;
}
}  // namespace input
namespace skin {
bool GameShotEye(float*) {
    return false;
}
}  // namespace skin
namespace knifereact {
bool ReadMan(uint32_t entity, knifehit::Man& out) {
    return knifehit::ReadSoldier(stabkillrun::g_read, entity, g_vt.soldier, g_vt.physics, true, out);
}
// (As knifereact.cpp's: the server's 256 read, the living within 4 m of the eye kept.)
int NearMen(const float* eye, uint64_t, knifehit::Man* out, int most, float* feetShare) {
    uint32_t slots[256] = {};
    camera::SafeRead(g_table256, slots, sizeof(slots));
    int n = 0;
    for (const uint32_t e : slots) {
        knifehit::Man m;
        if (!e || e == g_own.at || n == most || !ReadMan(e, m) || !m.live || m.health <= 0.0f)
            continue;
        const float d[3] = {m.at[0] - eye[0], m.at[1] - eye[1], m.at[2] - eye[2]};
        if (knifehit::Length(d) < 4.0f)
            out[n++] = m;
    }
    *feetShare = 0.0f;
    return n;
}
int MenAbout(const float* at, float, knifehit::Man* out, int most, float* feetShare) {
    return NearMen(at, 0, out, most, feetShare);
}
uint32_t ManBones(uint32_t) {
    return g_vt.bones;
}
uint32_t DrawnMan(const knifehit::Man& m, knifehit::Man& drawn) {
    return g_drawnThere && knifebones::Drawn(stabkillrun::g_read, m, g_context, g_vt.drawn, g_vt.physics, drawn) ? g_vt.drawnBones : 0;
}
void HitFast(uint64_t) {
    ++g_hitFast;
}
}  // namespace knifereact

namespace {

using knifehit::Man;
using knifestab::Flesh;
using knifestab::Joints;
using V = std::array<float, 3>;
V operator+(V a, V b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
V operator-(V a, V b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
V operator*(V a, float k) { return {a[0] * k, a[1] * k, a[2] * k}; }
V Way(V a) {
    const float n = knifehit::Length(a.data());
    return a * (1.0f / n);
}
void Out3(V v, float* o) {
    std::memcpy(o, v.data(), 12);
}
std::mt19937 g_rng(3);
float Rnd(float a, float b) {
    return std::uniform_real_distribution<float>(a, b)(g_rng);
}
V Noise() {
    std::normal_distribution<float> n(0.0f, 0.001f);
    return {n(g_rng), n(g_rng), n(g_rng)};
}

// ---------------------------------------------------------------- the contact ----------------------------------------------------------------
// A man standing at the origin facing +z unless told; the hands' thrusts as p07's: his front is +z.
struct Moving {
    int pose = 0;
    std::function<V(float)> at = [](float) { return V{0, 0, 0}; };
    std::function<float(float)> turn = [](float) { return 0.0f; };  // radians: his facing from +z
    bool legs = false;          // running: his legs going, 2 strides a second
    bool bones = true;          // read from the made-up memory (else posed)
    bool falls = false;         // gone from the living 60 ms after he's stabbed
};
struct Hand {
    std::function<V(float)> guard, tip;
    std::function<V(float)> eye;
    float tipArm = knifestrike::kTipArm;
    std::function<bool(float)> seen = [](float) { return true; };
    int hand = 1;
    float said = -1.0f;         // m/s: the speed the runtime gives (under 0: the hand's own)
};
struct Ran {
    int stabs = 0, no = 0, pulses = 0;
    knifestab::Stab first;
    std::vector<knifestab::Stab> all;
    knifestab::No why = knifestab::No::kNone;
    float at = -1.0f;
    std::string heads;
};
int g_castFrames = 2;   // the wall's answer this many frames after it was asked; -1 never, -2 not to be asked, -3 lost each time
bool g_castWall = false;
void FleshAt(const Moving& mv, float t, uint32_t entity, Man& m, Flesh& h, knifestab::BoneMap& map, const Soldier* mem) {
    m = Man{};
    m.entity = entity, m.live = true, m.pose = mv.pose, m.settled = true, m.health = 75.0f, m.team = 2, m.faced = true;
    Out3(mv.at(t), m.at);
    const float a = mv.turn(t);
    m.forward[0] = std::sin(a), m.forward[2] = std::cos(a);
    Joints j;
    knifestab::Posed(m, 0.0f, j);
    if (mv.legs)
        for (int s = 0; s < 2; ++s) {
            const float swing = 0.45f * std::sin(6.2832f * 2.0f * t + (s ? 3.1416f : 0.0f)), knee = 0.6f;
            for (int i = 0; i < 3; ++i) {
                const float f = m.forward[i], down = i == 1 ? -1.0f : 0.0f;
                j.knee[s][i] = j.hip[s][i] + 0.45f * (down * std::cos(swing) + f * std::sin(swing));
                j.ankle[s][i] = j.knee[s][i] + 0.42f * (down * std::cos(swing - knee) + f * std::sin(swing - knee));
            }
        }
    if (mv.bones && mem) {
        Place(*mem, m, j);
        const auto read = [](uint32_t at, void* out, size_t n) {
            std::memcpy(out, reinterpret_cast<const void*>(static_cast<uintptr_t>(at)), n);
            return true;
        };
        knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map, h);
    } else {
        h = Flesh{};
        knifestab::Clothe(j, h);
    }
}
Ran RunHand(const std::vector<Moving>& men, const Hand& hd, float T, int hz, bool noise = true, float from = 0.0f) {
    Ran r;
    knifestab::State s;
    knifestab::BoneMap maps[3];
    uint32_t serial = 0, asked = 0;
    int askedFrame = 0;
    V tipWas{}, guardWas{};
    bool had = false;
    const int n = static_cast<int>(T * hz);
    for (int i = 0; i < n; ++i) {
        const float t = from + static_cast<float>(i) / hz;
        knifestab::In in;
        in.nowMs = 1000 + static_cast<uint64_t>(i) * 1000 / hz;
        in.hand = hd.hand;
        const V guard = hd.guard(t) + (noise ? Noise() : V{}), tip = hd.tip(t) + (noise ? Noise() : V{});
        Out3(guard, in.guard), Out3(tip, in.tip), Out3(hd.eye(t), in.eye);
        in.seen = hd.seen(t);
        in.tipArm = hd.tipArm;
        if (had) {
            const V g = (guard - guardWas) * static_cast<float>(hz);
            in.speed = knifehit::Length(g.data());
            const V turn = Way(tip - guard) - Way(tipWas - guardWas);
            in.angular = knifehit::Length(turn.data()) * hz;
            if (hd.said >= 0.0f)
                in.speed = hd.said, in.angular = 0.0f;
        }
        guardWas = guard, tipWas = tip, had = true;
        Flesh flesh[3];
        for (size_t k = 0; k < men.size() && k < 3; ++k) {
            Man m;
            FleshAt(men[k], t, g_man[k].at, m, flesh[k], maps[k], &g_man[k]);
            if (men[k].falls && r.stabs && r.first.entity == m.entity && in.nowMs - r.first.at > 60)
                continue;
            knifestab::Near& w = in.man[in.men++];
            w.entity = m.entity;
            std::memcpy(w.at, m.at, sizeof(w.at));
            w.flesh = &flesh[k];
        }
        if (s.wall.serial && s.wall.serial == asked && g_castFrames >= 0 && i - askedFrame >= g_castFrames)
            in.castBack = 1, in.castHit = g_castWall, in.castAlong = 0.4f;
        else if (s.wall.serial && g_castFrames == -3)
            in.castBack = -1;
        const knifestab::Out o = knifestab::Step(s, in);
        if (o.ask) {
            asked = g_castFrames == -2 ? 0 : ++serial, askedFrame = i;
            knifestab::Asked(s, asked, in.nowMs);
        }
        if (o.stab) {
            if (!r.stabs)
                r.first = o.in, r.at = t;
            ++r.stabs;
            r.all.push_back(o.in);
        }
        if (o.no != knifestab::No::kNone)
            ++r.no, r.why = o.no;
        r.pulses += o.pulseOut;
    }
    return r;
}
// In from start along dir at v, held 0.25 s at reach, out again as fast.
Hand Thrust(V start, V dir, float v, float reach = 0.4f, float blade = 0.197f, V skew = {0, 0, 0}) {
    const V d = Way(dir), b = Way(skew[0] || skew[1] || skew[2] ? skew : dir);
    const float in = reach / v;
    const auto tip = [=](float t) {
        const float k = t < in ? v * t : t < in + 0.25f ? reach : reach - v * (t - in - 0.25f);
        return start + d * std::fmax(k, 0.0f);
    };
    Hand h;
    h.tip = tip;
    h.guard = [=](float t) { return tip(t) - b * blade; };
    const float level = std::hypot(d[0], d[2]);
    const V eye = level > 0.05f ? V{start[0] - d[0] / level * 0.35f, 1.6f, start[2] - d[2] / level * 0.35f} : V{start[0], 1.6f, start[2] + 0.35f};
    h.eye = [=](float) { return eye; };
    return h;
}
float ThrustTime(float v, float reach = 0.4f) {
    return 2.0f * reach / v + 0.25f + 0.5f;
}

void Contacts() {
    using knifestab::PartId;
    struct Row {
        const char* name;
        V start, dir;
        int part;  // expected; -1 any
    };
    const Row rows[] = {{"front", {0, 1.2f, 0.35f}, {0, 0, -1}, PartId::kTorso},
                        {"left side", {-0.50f, 1.10f, -0.02f}, {1, 0, 0}, PartId::kTorso},
                        {"right side", {0.50f, 1.10f, -0.02f}, {-1, 0, 0}, PartId::kTorso},
                        {"behind", {0.05f, 1.25f, -0.35f}, {0, 0, 1}, PartId::kTorso},
                        {"over the shoulder", {0.08f, 1.78f, 0.12f}, {-0.1f, -1, -0.25f}, -1},
                        {"45 across", {0.33f, 1.2f, 0.33f}, {-1, 0, -1}, -1},
                        {"neck", {0, 1.49f, 0.32f}, {0, 0, -1}, -1},
                        {"head", {0, 1.64f, 0.38f}, {0, 0, -1}, PartId::kHead},
                        {"thigh", {-0.105f, 0.70f, 0.32f}, {0, 0, -1}, PartId::kThighR},
                        {"shin", {-0.12f, 0.30f, 0.32f}, {0, 0, -1}, PartId::kShinR},
                        {"upper arm", {-0.21f, 1.32f, 0.33f}, {0, 0, -1}, PartId::kArmR}};
    {
        int runs = 0, wrong = 0;
        float deepest = 0.0f, shallow = 1.0f, longest = 0.0f;
        char said[900] = "";
        for (const int hz : {72, 90, 120})
            for (const bool bones : {true, false})
                for (const float v : {0.05f, 0.1f, 1.0f, 3.0f, 6.0f})
                    for (const Row& w : rows) {
                        if (v < 0.1f && hz != 72)
                            continue;  // (8 s of a push: once is enough)
                        Moving man;
                        man.bones = bones;
                        const Hand h = Thrust(w.start, w.dir, v);
                        const Ran r = RunHand({man}, h, ThrustTime(v), hz);
                        ++runs;
                        // (An upper arm is 11 cm through: at 6 m/s and 72 Hz the point is out of its far side and in the chest; whichever it's said, one.)
                        const bool part = w.part < 0 || r.first.part == w.part;
                        // (Pulled out slower than in 3 s: nothing felt any more.)
                        const bool ok = r.stabs == 1 && r.no == 0 && (r.pulses == 1 || (v < 0.11f && r.pulses == 0)) && part && r.first.depth >= 0.049f && r.first.depth < 0.12f;
                        if (r.stabs)
                            deepest = std::fmax(deepest, r.first.depth), shallow = std::fmin(shallow, r.first.depth), longest = std::fmax(longest, r.at - 0.0f);
                        if (!ok) {
                            ++wrong;
                            const size_t n = std::strlen(said);
                            std::snprintf(said + n, sizeof(said) - n, "; %s %.2f m/s %d Hz %s: %d stabs, %d refused, %d pulses, %s, %.3f", w.name, v, hz,
                                          bones ? "bones" : "posed", r.stabs, r.no, r.pulses, knifestab::PartWord(r.first.part), r.first.depth);
                        }
                    }
        Report("K1", "a thrust from any side into any part at any speed: one stab, one pulse as it comes out, never two", !wrong,
               "%d thrusts, %d wrong; decided %.1f to %.1f cm in%s", runs, wrong, shallow * 100.0f, deepest * 100.0f, said);
    }
    {
        char said[600] = "";
        bool ok = true;
        const auto one = [&](const char* name, const Moving& m, const Hand& h, float T, bool bones = true) {
            for (const int hz : {72, 90, 120})
                for (int way = bones ? 0 : 1; way < 2; ++way) {
                    Moving mm = m;
                    mm.bones = way == 0;
                    const Ran r = RunHand({mm}, h, T, hz);
                    const bool good = r.stabs == 1 && r.no == 0;
                    ok = ok && good;
                    if (!good || (hz == 72 && way == 0)) {
                        const size_t n = std::strlen(said);
                        std::snprintf(said + n, sizeof(said) - n, "%s%s: %d (%s, %.1f cm)", n ? "; " : "", name, r.stabs, knifestab::PartWord(r.first.part),
                                      r.first.depth * 100.0f);
                    }
                }
        };
        Moving crouched, prone, on, off, across, turning;
        crouched.pose = 1, prone.pose = 2;
        one("crouched, from the front", crouched, Thrust({0, 0.80f, 0.45f}, {0, 0, -1}, 1.5f, 0.45f), ThrustTime(1.5f, 0.45f));
        one("crouched, from behind", crouched, Thrust({0, 0.72f, -0.42f}, {0, 0, 1}, 1.5f, 0.45f), ThrustTime(1.5f, 0.45f));
        one("prone, from above", prone, Thrust({0.02f, 0.62f, 0.15f}, {0, -1, 0}, 1.5f, 0.45f), ThrustTime(1.5f, 0.45f));
        on.legs = off.legs = across.legs = true;
        on.at = [](float t) { return V{0, 0, -1.2f + 4.0f * t}; };
        one("running at the player, a thrust to meet him", on, Thrust({0, 1.2f, 0.9f}, {0, 0, -1}, 1.0f, 0.3f), 0.55f);
        off.turn = [](float) { return 3.14159f; };
        off.at = [](float t) { return V{0, 0, -4.0f * t}; };
        {
            Hand h = Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 3.0f, 0.4f);  // (the player runs after him)
            const Hand k = h;
            h.tip = [=](float t) { return k.tip(t) + V{0, 0, -4.0f * t}; };
            h.guard = [=](float t) { return k.guard(t) + V{0, 0, -4.0f * t}; };
            h.eye = [=](float t) { return k.eye(t) + V{0, 0, -4.0f * t}; };
            one("running away, chased, from behind", off, h, ThrustTime(3.0f));
        }
        across.turn = [](float) { return 1.5708f; };
        across.at = [](float t) { return V{-0.25f + 1.5f * t, 0, 0}; };
        one("running past, a thrust into his side", across, Thrust({0.0f, 1.15f, 0.45f}, {0, 0, -1}, 3.0f, 0.45f), 0.45f);
        turning.turn = [](float t) { return 3.0f * t; };
        one("turning round as it goes in", turning, Thrust({0, 1.15f, 0.40f}, {0, 0, -1}, 1.0f, 0.42f), 0.75f);
        Report("K2", "a man crouched, prone, running, turning: one stab each, at 72, 90 and 120 Hz, by his bones and posed", ok, "%s", said);
    }
    {
        // Slashes: the blade out from a hand on a circle round the shoulder, along the arm or up to 50 degrees across it, in a plane level to upright.
        int total = 0, taken = 0;
        char said[400] = "";
        for (const int hz : {72, 90, 120})
            for (int k = 0; k < 1500; ++k) {
                const V c = {Rnd(-0.3f, 0.3f), Rnd(0.9f, 1.6f), Rnd(0.55f, 0.95f)};
                const float tilt = Rnd(-0.85f, 0.85f), w = (Rnd(0, 1) < 0.5f ? -1.0f : 1.0f) * Rnd(3, 14), r = Rnd(0.35f, 0.6f), a0 = -std::copysign(1.4f, w);
                const float plane = k % 3 == 0 ? 0.0f : Rnd(0.0f, 1.57f), cp = std::cos(plane), sp = std::sin(plane);
                const auto at = [=](float a) { return V{std::sin(a) * cp, std::sin(a) * sp, -std::cos(a)}; };
                Hand h;
                h.tip = [=](float t) { return c + at(a0 + w * t) * r + at(a0 + w * t + tilt) * 0.247f; };
                h.guard = [=](float t) { return c + at(a0 + w * t) * r + at(a0 + w * t + tilt) * 0.05f; };
                h.eye = [=](float) { return V{c[0], 1.6f, c[2]}; };
                Moving man;
                man.bones = false;
                const Ran got = RunHand({man}, h, 2.8f / std::fabs(w), hz);
                ++total;
                if (got.stabs) {
                    ++taken;
                    if (std::strlen(said) < 300) {
                        const size_t n = std::strlen(said);
                        std::snprintf(said + n, sizeof(said) - n, "; tilt %.2f, %.1f rad/s, plane %.2f, %d Hz: %s %.1f cm", tilt, w, plane, hz,
                                      knifestab::PartWord(got.first.part), got.first.depth * 100.0f);
                    }
                }
            }
        Report("K3", "slashes, level to upright, the blade along the arm or across it: none is a stab", taken == 0, "%d slashes, %d taken as stabs%s", total, taken,
               said);
    }
    {
        Moving man;
        char said[500] = "";
        bool ok = true;
        const auto none = [&](const char* name, const Hand& h, float T, int hz = 72, float from = 0.0f) {
            const Ran r = RunHand({man}, h, T, hz, true, from);
            const bool good = r.stabs == 0 && r.pulses == 0;
            ok = ok && good;
            const size_t n = std::strlen(said);
            std::snprintf(said + n, sizeof(said) - n, "%s%s %d", n ? ", " : "", name, r.stabs);
        };
        // (How far from there his skin is, by his posed flesh.)
        Man still;
        still.faced = true, still.forward[2] = 1.0f;
        Joints sj;
        knifestab::Posed(still, 0.0f, sj);
        Flesh sf;
        knifestab::Clothe(sj, sf);
        float skin = 0.0f;
        for (float q[3] = {0, 1.2f, 0.35f}; knifestab::Outside(sf, q) > 0.0f; q[2] -= 0.001f)
            skin += 0.001f;
        none("4 cm in", Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.0f, skin + 0.04f), 1.6f);
        none("40 degrees off its way", Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.5f, 0.4f, 0.197f, {std::sin(0.698f), 0, -std::cos(0.698f)}), 1.2f);
        none("50 off", Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.5f, 0.4f, 0.197f, {0, -std::sin(0.873f), -std::cos(0.873f)}), 1.2f);
        for (const float side : {1.0f, -1.0f}) {  // (the hand hanging, the blade down and a little ahead, his body brushed at the arm's own speed)
            Hand h;
            h.guard = [=](float t) { return V{side * 0.25f, 0.85f, 2.0f - 1.4f * t}; };
            h.tip = [=](float t) { return V{side * 0.25f, 0.72f, 1.85f - 1.4f * t}; };
            h.eye = [=](float t) { return V{side * 0.45f, 1.6f, 2.0f - 1.4f * t}; };
            h.hand = side > 0.0f ? 1 : 0;
            none(side > 0.0f ? "walking past, right hand" : "walking past, left hand", h, 2.5f);
            h.guard = [=](float t) { return V{0.02f, 0.85f, 1.2f - 1.4f * std::fmin(t, 0.8f)}; };
            h.tip = [=](float t) { return V{0.02f, 0.75f, 1.03f - 1.4f * std::fmin(t, 0.8f)}; };
            h.eye = [=](float t) { return V{side * -0.2f, 1.6f, 1.25f - 1.4f * std::fmin(t, 0.8f)}; };
            none("walking into him so", h, 1.5f);
        }
        {
            Hand h;
            h.guard = [](float) { return V{0.02f, 1.1f, 0.33f}; };
            h.tip = [](float) { return V{0.02f, 1.1f, 0.13f}; };
            h.eye = [](float) { return V{0.0f, 1.6f, 0.7f}; };
            none("a hand hanging still at his skin", h, 5.0f);
            none("found inside (drawn there), pushed on", Thrust({0, 1.2f, 0.06f}, {0, 0, -1}, 0.5f, 0.10f), 0.35f);
            h.tip = [](float t) { return V{0, 1.2f, t < 0.3f ? 0.38f : 0.08f - 0.1f * (t - 0.3f)}; };
            h.guard = [](float t) { return V{0, 1.2f, t < 0.3f ? 0.577f : 0.277f - 0.1f * (t - 0.3f)}; };
            h.said = 0.3f;
            none("a 30 cm jump into him", h, 1.0f);
            Hand lost = Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.0f, 0.34f);
            lost.seen = [](float t) { return t < 0.15f || t > 0.38f; };
            const Ran r = RunHand({man}, lost, 0.55f, 72);  // (lost 7 cm short of him, back 11 cm in)
            ok = ok && r.stabs == 0;
            const size_t n = std::strlen(said);
            std::snprintf(said + n, sizeof(said) - n, ", tracking lost short of him and back in him %d", r.stabs);
        }
        const Ran at35 = RunHand({man}, Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.5f, 0.4f, 0.197f, {std::sin(0.541f), 0, -std::cos(0.541f)}), 1.2f, 72);
        ok = ok && at35.stabs == 1;
        Report("K4", "nothing by accident; a blade 31 degrees off its way still a stab", ok, "%s; 31 degrees off %d", said, at35.stabs);
    }
    {
        // The knife low at the hip, its blade 20 degrees down, the tip 24 cm ahead of the eye; he comes at the player at a walk, up against him.
        char said[600] = "";
        bool ok = true;
        const auto row = [&](const char* name, float his, float yours, float pushAt, bool out, int want) {
            for (const int hz : {72, 90, 120})
                for (const bool bones : {true, false}) {
                    const float close = 1.36f / (his + yours);  // s till he's 10 cm onto the point
                    Moving man;
                    man.bones = bones;
                    man.at = [=](float t) { return V{0, 0, -0.6f + his * std::fmin(t, close)}; };
                    Hand h;
                    const auto push = [=](float t) { return pushAt > 0.0f ? std::fmin(std::fmax(t - close - pushAt, 0.0f), 0.12f) : 0.0f; };
                    h.eye = [=](float t) { return V{0, 1.6f, 1.0f - yours * std::fmin(t, close)}; };
                    h.guard = [=](float t) { return h.eye(t) + (out ? V{0.05f, -0.35f, -0.30f} : V{0.05f, -0.65f, -0.055f}) + V{0, -0.342f, -0.94f} * push(t); };
                    h.tip = [=](float t) { return h.guard(t) + V{0, -0.0674f, -0.185f}; };
                    const Ran r = RunHand({man}, h, close + pushAt + 0.4f, hz);
                    const bool good = r.stabs == want && r.no == 0;
                    ok = ok && good;
                    if (!good || (hz == 72 && bones)) {
                        const size_t n = std::strlen(said);
                        std::snprintf(said + n, sizeof(said) - n, "%s%s%s %d", n ? ", " : "", good ? "" : "WRONG ", name, r.stabs);
                    }
                }
        };
        row("he walks onto it", 1.4f, 0.0f, 0.0f, false, 0);
        row("he runs onto it", 3.5f, 0.0f, 0.0f, false, 0);
        row("both walking", 0.7f, 0.7f, 0.0f, false, 0);
        row("then pushed in", 1.4f, 0.0f, 0.2f, false, 1);
        row("held out at him, he walks onto it", 1.4f, 0.0f, 0.0f, true, 1);
        row("held out, both walking", 0.7f, 0.7f, 0.0f, true, 1);
        Report("K8", "him walking onto a knife at the hip: nothing till the hand pushes it; onto one held out at him: a stab", ok, "%s", said);
    }
    {
        Moving run;
        run.at = [](float t) { return V{0, 0, -0.6f + 2.5f * t}; };
        run.legs = true;
        Hand held;
        held.guard = [](float) { return V{0, 1.2f, 0.75f}; };
        held.tip = [](float) { return V{0, 1.2f, 0.553f}; };
        held.eye = [](float) { return V{0.1f, 1.6f, 1.15f}; };
        Hand out;
        out.guard = [](float t) { return V{0.05f, 1.25f, 1.4f - 1.4f * std::fmin(t, 0.86f)}; };
        out.tip = [](float t) { return V{0.05f, 1.25f, 1.2f - 1.4f * std::fmin(t, 0.86f)}; };
        out.eye = [](float t) { return V{0, 1.6f, 1.75f - 1.4f * std::fmin(t, 0.86f)}; };
        bool ok = true;
        int a = 0, b = 0;
        bool carried = false;
        for (const int hz : {72, 90, 120}) {
            const Ran r = RunHand({run}, held, 0.55f, hz), w = RunHand({Moving{}}, out, 1.5f, hz);
            const Ran pushed = RunHand({Moving{}}, Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.0f), 0.55f, hz);
            ok = ok && r.stabs == 1 && w.stabs == 1 && r.first.carried && w.first.carried && pushed.stabs == 1 && !pushed.first.carried;
            a += r.stabs, b += w.stabs, carried = w.first.carried;
        }
        Report("K5", "him running onto a held blade, and the player walking the blade held out into him: a stab each", ok, "%d of 3, %d of 3 (by walking %d)", a, b,
               carried);
    }
    {
        // The first at the origin, the second 0.45 m behind him; the first gone from the living 60 ms after the stab; through both, out, and in again.
        Moving first, second;
        first.falls = true;
        second.at = [](float) { return V{0, 0, -0.45f}; };
        const auto tip = [](float t) {
            const float in = 0.80f, v = 1.5f, up = in / v;
            const float k = t < up ? v * t : t < up + 1.0f ? in : t < 2.0f * up + 1.0f ? in - v * (t - up - 1.0f) : v * (t - 2.0f * up - 1.0f);
            return V{0, 1.2f, 0.35f - std::fmin(k, in)};
        };
        Hand h;
        h.tip = tip;
        h.guard = [=](float t) { return tip(t) + V{0, 0, 0.197f}; };
        h.eye = [](float) { return V{0, 1.6f, 0.75f}; };
        const Ran r = RunHand({first, second}, h, 3.0f, 72);
        const bool order = r.stabs == 2 && r.all[0].entity == g_man[0].at && r.all[1].entity == g_man[1].at && r.all[1].at - r.all[0].at > 1400;
        // The same man again (he lived, or another in his place): only after the point has been out.
        Hand twice = Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.5f);
        const Hand k = twice;
        const float back = ThrustTime(1.5f) - 0.3f;
        twice.tip = [=](float t) { return k.tip(t < back ? t : t - back); };
        twice.guard = [=](float t) { return k.guard(t < back ? t : t - back); };
        const Ran again = RunHand({Moving{}}, twice, 2.0f * back, 72);
        Report("K6", "two men in a line: the first dies, the second only after the point has been out; the same man again only after it's out",
               order && again.stabs == 2 && again.pulses == 2, "%d stabs, the second %llu ms after the first; a man stabbed twice: %d, %d pulses out", r.stabs,
               static_cast<unsigned long long>(r.stabs > 1 ? r.all[1].at - r.all[0].at : 0), again.stabs, again.pulses);
    }
    {
        const float blade = kniferows::kMacheteGuard[1] - kniferows::kMacheteTip[1];
        Hand h = Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 3.0f, 0.4f, blade);
        h.tipArm = knifestrike::kMacheteTipArm;
        const Ran m = RunHand({Moving{}}, h, ThrustTime(3.0f), 72);
        Hand distant = Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 1.5f);
        distant.eye = [](float) { return V{0, 1.6f, 2.0f}; };
        const Ran f = RunHand({Moving{}}, distant, ThrustTime(1.5f), 72);
        Report("K7", "the machete's own guard and tip; past 1.7 m from the game's eye: refused, once", m.stabs == 1 && blade > 0.2f && f.stabs == 0 && f.no == 1 &&
               f.why == knifestab::No::kFar, "machete (%.0f cm of blade): %d; far: %d stabs, %d refused: %s", blade * 100.0f, m.stabs, f.stabs, f.no,
               knifestab::NoWord(f.why));
    }
}

void BonesRead() {
    using knifestab::Bones;
    const auto read = [](uint32_t at, void* out, size_t n) { return camera::SafeRead(at, out, n); };
    Man m;
    m.entity = g_man[0].at, m.live = true, m.faced = true, m.forward[2] = 1.0f, m.health = 75.0f;
    Joints j;
    knifestab::Posed(m, 0.0f, j);
    Place(g_man[0], m, j);
    knifestab::BoneMap map;
    Flesh h, posed;
    const Bones good = knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map, h);
    const bool ok = good == Bones::kRead && h.bones && map.whole && h.headUp > 1.5f && h.headUp < 1.75f && h.shinUp > 0.4f && h.shinUp < 0.6f &&
                    std::strstr(map.names, "RightUpLeg") != nullptr;
    Man low = m;
    low.pose = 1;
    const Bones stance = knifestab::FleshOf(read, low, g_vt.bones, 0.0f, map, posed);
    const float over[3] = {0, 1.5f, 0.0f};
    const bool shape = !posed.bones && knifestab::Outside(posed, over) > 0.2f && knifestab::Outside(h, over) < 0.0f;
    Man away = m;
    away.at[0] = 1.2f;
    knifestab::BoneMap map2;
    const Bones place = knifestab::FleshOf(read, away, g_vt.bones, 0.0f, map2, posed);
    const Bones none = knifestab::FleshOf(read, m, 0, 0.0f, map2, posed);
    const uint32_t name = Get<uint32_t>(g_boneParts + 3 * 0x90 + 0x20);
    Put(name, 'X');
    knifestab::BoneMap map3;
    const Bones names = knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map3, posed);
    Put(name, 'H');
    Put(g_man[0].capsules + 4 * 0x50 + 0x10, std::nanf(""));
    knifestab::BoneMap map4;
    const Bones number = knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map4, posed);
    Place(g_man[0], m, j);
    Report("B1", "his bones by their names; old ones, unknown names, another's place, no number, none: the posed shape",
           ok && shape && stance == Bones::kStance && place == Bones::kPlace && none == Bones::kNone && names == Bones::kNames && number == Bones::kNoNumber,
           "%s, head %.2f m and knee %.2f m up, \"%s\"; crouched since: %s; %s; %s; %s; %s", knifestab::BonesWord(good), h.headUp, h.shinUp, map.names,
           knifestab::BonesWord(stance), knifestab::BonesWord(place), knifestab::BonesWord(none), knifestab::BonesWord(names), knifestab::BonesWord(number));
}

// The same man as he's drawn: his client's soldier's joints first, whatever the server's are.
void BonesDrawn() {
    using knifestab::Bones;
    const auto read = [](uint32_t at, void* out, size_t n) { return camera::SafeRead(at, out, n); };
    const auto drawn = [&](const Man& of, Man& d) { return knifebones::Drawn(read, of, g_context, g_vt.drawn, g_vt.physics, d); };
    Build();
    BuildDrawn();
    Man m;
    m.entity = g_man[0].at, m.live = true, m.faced = true, m.forward[2] = 1.0f, m.health = 75.0f, m.team = 2;
    Joints j;
    knifestab::Posed(m, 0.0f, j);
    Place(g_man[0], m, j);
    // The server's as the running game had them: no body's numbers, their first bit set.
    for (uint32_t i = 0; i < 9; ++i)
        for (uint32_t k = 0; k < 16; ++k)
            Put(g_man[0].capsules + i * 0x50 + 4 * k, k % 3 ? 2.17e21f : -0.0f);
    // Drawn crouched behind something, 0.3 m aside and turned a quarter; and lying hurt; his physics standing in both.
    Man c = m;
    c.at[0] = 0.3f, c.forward[0] = 1.0f, c.forward[2] = 0.0f;
    const auto as = [&](int pose, Joints& jc) {
        Man shape = c;
        shape.pose = pose;
        knifestab::Posed(shape, 0.0f, jc);
        Place(g_drawn[0], c, jc);
    };
    Joints jc;
    as(1, jc);
    Man d;
    const bool found = drawn(m, d) && d.entity == g_drawn[0].at && std::fabs(d.at[0] - 0.3f) < 1e-4f && d.pose == 0 && d.team == 2 && d.health == 75.0f;
    knifestab::BoneMap map;
    Flesh h, lying, posed;
    const Bones low = knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map, h, &d, g_vt.drawnBones);
    const float crouched[3] = {0.32f, 0.70f, 0.0f}, standing[3] = {0.0f, 1.30f, 0.0f}, ground[3] = {0.45f, 0.20f, 0.0f};
    const bool shape = h.bones && knifestab::Outside(h, crouched) < 0.0f && knifestab::Outside(h, standing) > 0.15f && h.headUp > 0.9f && h.headUp < 1.2f;
    as(2, jc);
    const Bones hurt = knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map, lying, &d, g_vt.drawnBones);
    const bool down = lying.bones && knifestab::Outside(lying, ground) < 0.0f && knifestab::Outside(lying, crouched) > 0.15f;
    // Not he, or not now: his number another's, past the table, no player, in a vehicle, put somewhere else, no client.
    as(1, jc);
    Man no;
    Man nobody = m;
    int refused = 0;
    const uint32_t number = Get<uint32_t>(g_server[0] + 0x3B8);
    Put(g_client[0] + 0x3EC, 99u), refused += !drawn(m, no), Put(g_client[0] + 0x3EC, number);
    Put(g_server[0] + 0x3B8, 68u), refused += !drawn(m, no), Put(g_server[0] + 0x3B8, number);
    Put(g_man[0].at + 0x108, 0u), refused += !drawn(m, no), Put(g_man[0].at + 0x108, g_server[0]);
    Put(g_drawn[0].at, 0x4321u), refused += !drawn(m, no), Put(g_drawn[0].at, g_vt.drawn);
    nobody.at[2] = 3.0f, refused += !drawn(nobody, no);
    refused += !knifebones::Drawn(read, m, 0, g_vt.drawn, g_vt.physics, no);
    const bool again = drawn(m, d);
    // Cleared there (+0x1DB's doing), or no body's: then the server's, which are none either: posed by his stance.
    Put3(g_drawn[0].capsules + 6 * 0x50 + 0x30, standing);
    const Bones torn = knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map, posed, &d, g_vt.drawnBones);
    const bool tornPosed = !posed.bones && knifestab::Outside(posed, standing) < 0.0f;
    for (uint32_t i = 0; i < 9; ++i)
        Put(g_drawn[0].capsules + i * 0x50 + 0x40, static_cast<uint8_t>(2));
    const Bones cleared = knifestab::FleshOf(read, m, g_vt.bones, 0.0f, map, posed, &d, g_vt.drawnBones);
    const bool clearedPosed = !posed.bones && knifestab::Outside(posed, standing) < 0.0f;
    Report("B2", "his bones as he's drawn, crouched or lying where his physics stands, the server's no body's; not he or not now: the posed shape",
           found && low == Bones::kDrawn && shape && hurt == Bones::kDrawn && down && refused == 6 && again && torn == Bones::kNoNumber && tornPosed &&
               cleared == Bones::kNoNumber && clearedPosed,
           "%s, head %.2f m up; lying: %s, %.2f m; %d of 6 refused; a knee 1 m off: %s; cleared: %s", knifestab::BonesWord(low), h.headUp, knifestab::BonesWord(hurt),
           lying.headUp, refused, knifestab::BonesWord(torn), knifestab::BonesWord(cleared));
}

void Walls() {
    const Hand h = Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 3.0f), slow = Thrust({0, 1.2f, 0.35f}, {0, 0, -1}, 0.3f);
    char said[400] = "";
    bool ok = true;
    g_castWall = true;
    const Ran wall = RunHand({Moving{}}, h, ThrustTime(3.0f), 72), wallSlow = RunHand({Moving{}}, slow, ThrustTime(0.3f), 72);
    ok = ok && wall.stabs == 0 && wall.no == 1 && wall.why == knifestab::No::kWall && wallSlow.stabs == 0 && wallSlow.no == 1 && wall.pulses == 0;
    g_castWall = false;
    for (const int late : {1, 2, 3, 6}) {
        g_castFrames = late;
        const Ran r = RunHand({Moving{}}, h, ThrustTime(3.0f), 72);
        ok = ok && r.stabs == 1 && r.no == 0;
        const size_t n = std::strlen(said);
        std::snprintf(said + n, sizeof(said) - n, "; %d frames late %d (%.0f ms after)", late, r.stabs, (r.at - static_cast<float>(r.first.at - 1000) / 1000.0f) * 1000.0f);
    }
    g_castFrames = -1;
    const Ran never = RunHand({Moving{}}, h, ThrustTime(3.0f), 72);
    g_castFrames = -3;
    const Ran lost = RunHand({Moving{}}, h, ThrustTime(3.0f), 72);
    g_castFrames = -2;
    const Ran noCast = RunHand({Moving{}}, h, ThrustTime(3.0f), 72);
    g_castFrames = 2;
    ok = ok && never.stabs == 0 && never.no == 1 && never.why == knifestab::No::kNoAnswer && lost.stabs == 0 && lost.no == 1 && noCast.stabs == 0 &&
         noCast.no == 1 && noCast.why == knifestab::No::kNoCast;
    Report("W1", "a wall between: refused once; a late answer still a stab; no answer, no cast: refused, never killed", ok,
           "a wall: %d stabs, %d refused (slowly %d, %d)%s; never back: %s; lost: %s; no cast: %s", wall.stabs, wall.no, wallSlow.stabs, wallSlow.no, said,
           knifestab::NoWord(never.why), knifestab::NoWord(lost.why), knifestab::NoWord(noCast.why));
}

// ---------------------------------------------------------------- who, and the blocks ----------------------------------------------------------------
void Who() {
    using stabkill::Judge;
    using stabkill::Why;
    const auto read = [](uint32_t at, void* out, size_t n) { return camera::SafeRead(at, out, n); };
    const stabkill::Addr& a = stabkillrun::g_addr;
    const Soldier& v = g_man[0];
    stabkill::Who w;
    bool ok = true;
    for (const float health : {49.0f, 75.0f, 100.0f, 400.0f}) {
        Put(v.at + 0x20, health);
        ok = ok && Judge(read, a, g_own.at, v.at, false, w) == Why::kNone && w.health == health && w.team == 2 && w.ownTeam == 1 && w.ownPlayer == g_ownPlayer;
        stabkill::DamageInfo d;
        const float at[3] = {1, 2, 3}, way[3] = {0, 0, -4}, nan[3] = {std::nanf(""), 0, 0};
        stabkill::Fill(d, at, way, health);
        const uint8_t* const b = reinterpret_cast<const uint8_t*>(&d);
        float damage = 0.0f;
        std::memcpy(&damage, b + 0x40, 4);
        ok = ok && damage == health + 100.0f && b[0x58] == 8 && b[0x59] == 0xFF && d.none == -1 && d.at[1] == 2.0f && d.way[2] == -1.0f && d.way[0] == 0.0f;
        for (int i = 0x20; i < 0x40; ++i)
            ok = ok && b[i] == 0;
        stabkill::Fill(d, at, nan, health);
        ok = ok && d.way[1] == -1.0f && d.way[0] == 0.0f;
    }
    Put(v.at + 0x20, 75.0f);
    Report("J1", "an enemy of 49 to 400 health may be killed; the blocks: his health + 100, the flag 8, a giver of type 5, never 1", ok && stabkill::kGiverType == 5 &&
           stabkill::kFlags == 8, "%d", ok);

    char said[700] = "";
    bool all = true;
    const auto refuse = [&](const char* name, Why want, const std::function<void()>& spoil, uint32_t own = 0, uint32_t victim = 0) {
        std::vector<uint8_t> was(g_arena, g_arena + g_used);
        spoil();
        stabkill::Who x;
        const Why got = Judge(read, a, own ? own : g_own.at, victim ? victim : v.at, false, x);
        std::memcpy(g_arena, was.data(), was.size());
        if (got != want) {
            all = false;
            const size_t n = std::strlen(said);
            std::snprintf(said + n, sizeof(said) - n, "; %s: %s", name, got == Why::kNone ? "KILLED" : stabkill::WhyWord(got));
        }
    };
    const auto nothing = [] {};
    refuse("a friend", Why::kFriend, [&] { Put(v.at + 0xA4, 1); });
    refuse("side 0", Why::kSideUnknown, [&] { Put(v.at + 0xA4, 0); });
    refuse("side 17", Why::kSideUnknown, [&] { Put(v.at + 0xA4, 17); });
    refuse("your side unknown", Why::kOwnUnknown, [&] { Put(g_own.at + 0xA4, 0); });
    refuse("no player of yours", Why::kOwnUnknown, [&] { Put(g_own.at + 0x108, 0u); });
    refuse("your player another's", Why::kOwnUnknown, [&] { Put(g_ownPlayer + 0x3C4, v.at), Put(g_ownPlayer + 0x3C8, v.at), Put(g_ownPlayer + 0x3E8, v.at), Put(g_ownPlayer + 0x3D8, g_own.at); });
    refuse("no damage taken now", Why::kNoDamage, [&] { Put(v.at + 0x4CC, static_cast<uint8_t>(1)); });
    refuse("another module", Why::kNotRead, [&] { Put(v.module, 0x1234u); });
    refuse("a module of another's", Why::kNotRead, [&] { Put(v.module + 0x4B4, g_man[1].at); });
    refuse("a state of another's", Why::kNotRead, [&] { Put(v.state + 0x20, g_man[1].at); });
    refuse("no state", Why::kNotRead, [&] { Put(v.module + 0x3E8, 0u); });
    refuse("a dead state", Why::kDead, [&] { Put(v.state, g_vt.dead); });
    refuse("no health", Why::kDead, [&] { Put(v.at + 0x20, 0.0f); });
    refuse("health no number", Why::kDead, [&] { Put(v.at + 0x20, std::nanf("")); });
    refuse("immortal", Why::kImmortal, [&] { Put(v.state + 0x18, static_cast<uint8_t>(1)); });
    refuse("immortal by the second byte", Why::kImmortal, [&] { Put(v.state + 0x19, static_cast<uint8_t>(1)); });
    refuse("kept alive", Why::kKeptAlive, [&] { Put(v.state + 0x1A, static_cast<uint8_t>(1)); });
    refuse("unarmed", Why::kUnarmed, [&] { Put(v.weapons + 0x44, 0u); });
    refuse("no weapons at all", Why::kUnarmed, [&] { Put(v.at + 0x4EC, 0u); });
    refuse("freed", Why::kGone, [&] { Put(v.at, 0xDDDDDDDDu); });
    refuse("gone from the table", Why::kGone, [&] { Put(g_table256 + 4 * 10, 0u); });
    refuse("an address of nothing", Why::kGone, nothing, 0, 0x00000010u);
    refuse("yourself", Why::kSelf, nothing, 0, g_own.at);
    refuse("mortal by +0x544", Why::kNone, [&] { Put(v.at + 0x544, static_cast<uint8_t>(1)), Put(v.state + 0x18, static_cast<uint8_t>(1)); });
    refuse("+0x544 doesn't undo FakeImmortal", Why::kKeptAlive, [&] { Put(v.at + 0x544, static_cast<uint8_t>(1)), Put(v.state + 0x1A, static_cast<uint8_t>(1)); });
    Put(v.weapons + 0x44, 0u);
    const bool word = Judge(read, a, g_own.at, v.at, true, w) == Why::kNone;
    Put(v.weapons + 0x44, 0x00ABCDE0u);
    Report("J2", "each man who may not be killed refused with his own reason", all && word, "24 spoilt one by one%s; unarmed with the word: %s", all ? ", all as they should be" : said,
           word ? "let through" : "REFUSED");
}

// ---------------------------------------------------------------- the swing held, the order ----------------------------------------------------------------
void Holds() {
    using knifestab::Hold;
    knifestrike::State s;
    knifestrike::Out strike;
    strike.strike = true, strike.kind = knifestrike::Kind::kSoldier, strike.entity = 7, strike.point[1] = 1.2f, strike.speed = 3.0f, strike.hand = 1;
    // A stab 60 ms on: the strike never comes out.
    knifestab::Held h;
    s.aiming = s.pressSoldier = true, s.aimUntil = 1450;
    knifestrike::Out o = strike;
    Hold(h, s, o, 7, true, 0, 1000);
    const bool held = !o.strike && h.on;
    o = knifestrike::Out{};
    Hold(h, s, o, 7, true, 0, 1040);
    const bool still = !o.strike;
    o = knifestrike::Out{};
    Hold(h, s, o, 7, true, 7, 1060);
    const bool taken = !o.strike && !h.on && !s.aiming && !s.pressSoldier;
    // No stab: back within 120 ms, or the moment the point heads elsewhere, as it was.
    uint64_t back = 0, away = 0;
    bool same = false;
    for (int way = 0; way < 2; ++way) {
        h = knifestab::Held{};
        s = knifestrike::State{};
        s.aiming = true, s.aimUntil = 1450;
        o = strike;
        Hold(h, s, o, 7, true, 0, 1000);
        for (uint64_t t = 1014; t < 1400; t += 14) {
            o = knifestrike::Out{};
            if (Hold(h, s, o, way && t > 1040 ? 0u : 7u, true, 0, t)) {
                (way ? away : back) = t - 1000;
                same = o.strike && o.entity == 7 && o.point[1] == 1.2f && o.speed == 3.0f && s.aimUntil == 1450 + t - 1000;
                break;
            }
        }
    }
    const auto free_ = [&](uint32_t heading, bool behind) {
        knifestab::Held f;
        knifestrike::Out x = strike;
        Hold(f, s, x, heading, behind, 0, 1000);
        return x.strike && !f.on;
    };
    Report("H1", "a point-first swing from behind held for the stab, given back within 120 ms with none; a slash, or one from his front, never held",
           held && still && taken && back > 100 && back <= 134 && away && away <= 56 && same && free_(0, true) && free_(7, false) && free_(9, true),
           "held %d, taken by the stab %d; back after %llu ms, at once when it turns away (%llu ms), as it was %d", held, taken,
           static_cast<unsigned long long>(back), static_cast<unsigned long long>(away), same);

    using knifestab::Do;
    using knifestab::Kill;
    struct Died {
        Do end = Do::kNothing;
        bool fired = false;
        uint64_t at = 9999;  // the call, ms after the point was in
    };
    const auto run = [](bool front, int fire, uint64_t wait, int pressed, uint64_t diesAt, uint64_t swing) {
        Died r;
        uint64_t callAt = 0;
        Kill k;
        knifestab::KillBegin(k, 7, 1000, 1000, front, fire, swing);
        bool pressNext = false;
        for (uint64_t t = 1000; t < 2000 && k.on; t += 10) {
            if (pressNext)
                knifestab::KillFired(k, pressed > 0), pressNext = false;
            const bool alive = t < 1000 + diesAt && !(callAt && t > callAt + 20);
            const Do d = knifestab::KillStep(k, t, wait, true, alive, callAt && t > callAt + 20 ? 1 : 0);
            if (d == Do::kFire)
                r.fired = true, pressNext = pressed >= 0;
            if (d == Do::kCall)
                callAt = t;
            if (d != Do::kNothing && d != Do::kFire && d != Do::kCall)
                r.end = d;
        }
        r.at = callAt ? callAt - 1000 : 9999;
        return r;
    };
    bool ok = true;
    char said[500] = "";
    const auto row = [&](const char* name, const Died& r, Do want, bool wantF, uint64_t lo, uint64_t hi) {
        const uint64_t c = r.at;
        const bool good = r.end == want && r.fired == wantF && c >= lo && c <= hi;
        ok = ok && good;
        const size_t n = std::strlen(said);
        std::snprintf(said + n, sizeof(said) - n, "%s%s%s: %s", n ? "; " : "", good ? "" : "WRONG ", name,
                      c == 9999 ? "no call" : ("the call at " + std::to_string(c) + " ms").c_str());
    };
    row("front, Fire's hit at 80 ms", run(true, 1, 130, 1, 80, 0), Do::kGames, true, 9999, 9999);
    row("Fire misses", run(true, 1, 130, 1, 5000, 0), Do::kKilled, true, 130, 140);
    row("Fire barred", run(true, 1, 130, 0, 5000, 0), Do::kKilled, true, 0, 20);
    row("Fire's word never comes", run(true, 1, 130, -1, 5000, 0), Do::kKilled, true, 100, 120);
    row("a swing's Fire 100 ms before", run(true, 1, 130, 1, 5000, 900), Do::kKilled, false, 130, 140);
    row("knifestabwait 0", run(true, 1, 0, 1, 5000, 0), Do::kKilled, true, 0, 20);
    row("knifestabfire 0", run(true, 0, 130, 1, 5000, 0), Do::kKilled, false, 0, 0);
    row("knifestabfire 2, behind", run(false, 2, 130, 1, 5000, 0), Do::kKilled, false, 0, 0);
    row("behind", run(false, 1, 130, 1, 5000, 0), Do::kKilled, false, 0, 0);
    row("dead already", run(false, 1, 130, 1, 0, 0), Do::kGone, false, 9999, 9999);
    Report("F1", "in what order he dies", ok, "%s", said);
}

// ---------------------------------------------------------------- the whole of it ----------------------------------------------------------------
// The word's line read, the proofs; the game's thread ticks 30 times a second, the frames 72.
void Words(const char* const* lines, int n) {
    for (int i = 0; i < n; ++i)
        if (!stabkillrun::Word(lines[i]))
            g_log.push_back("NOT A WORD");
    stabkillrun::WordsEnd();
}
void Fresh(const char* line) {
    Build();
    stabkillrun::g_proved = 0, stabkillrun::g_dead = false, stabkillrun::g_thread = 0, stabkillrun::g_otherThread = 0, stabkillrun::g_fault = 0;
    stabkillrun::g_state = knifestab::State{}, stabkillrun::g_held = knifestab::Held{};
    stabkillrun::g_dying[0] = stabkillrun::g_dying[1] = stabkillrun::Dying{};
    stabkillrun::g_fire = stabkillrun::Fire{};
    stabkillrun::g_request[0] = stabkillrun::g_request[1] = stabkill::Request{};
    stabkillrun::g_asked = 0;
    stabkillrun::g_swingFired = 0, stabkillrun::g_swingFiredOn = 0;
    std::memset(stabkillrun::g_saids, 0, sizeof(stabkillrun::g_saids));
    for (stabkillrun::Answer& a : stabkillrun::g_answer)
        a = stabkillrun::Answer{};
    stabkillrun::g_count = 0, stabkillrun::g_listAt = 0;
    g_now += 100000;
    g_wall = g_noCast = g_aside = false;
    g_castWait = 2;
    g_buzz = g_softBuzz = g_hitFast = 0;
    const char* const lines[] = {line};
    Words(lines, 1);
    g_logMark = g_log.size();
    stabkillrun::OnFrame();
    stabkillrun::GameTick(g_own.at);
}
struct Whole {
    int fires = 0, strikes = 0;
    float calledAt = -1.0f, firedLast = -1.0f;
    bool firedLiving = false;                     // the stab's own Fire while he still lived
    V firedAt{};
};
struct Plan {
    float facing = 0.0f;                          // radians from his front to the player
    std::function<void(float)> each = [](float) {};  // each frame, before it
    std::function<bool(float)> ticks = [](float) { return true; };
    bool fireWorks = true;                        // the tap presses
    float hitKills = 1e9f;                        // the game's own hit, s after its press
    float knifeIn = 1e9f;                         // from then no knife in a hand
    float sceneFrom = 1e9f;
    std::function<bool(float)> swing = [](float) { return false; };  // the lane's own strike on him this frame
    float speed = 3.0f, T = 1.2f;
    int man = 0;
    V aside{0, 0, 0};                             // the hand this far from where the thrust has it
    V looks{0, -0.2f, -1};                        // the head's way
    V start{0, 1.2f, 0.35f}, dir{0, 0, -1};
    bool aimable = true;
    bool speeds = true, located = true;           // the runtime gives the controller's speed; has it located
    bool letGo = false;                           // ... for the hand opened ("knifefree")
    bool prompt = false;                          // the hook's word: a prompt on the game's Fire targeted
    float others = 50.0f;                         // m from him to the next man
};
Whole Drive(const Plan& p) {
    Whole w;
    knifestrike::State s;
    const Hand h = Thrust(p.start, p.dir, p.speed);
    V guardWas = h.guard(0) + p.aside, tipWas = h.tip(0) + p.aside;
    double tick = 0.0;
    float pressedAt = 1e9f;
    const int calls = g_called.calls;
    const ULONGLONG t0 = g_now;
    for (int i = 0; i < static_cast<int>(p.T * 72); ++i) {
        const float t = static_cast<float>(i) / 72.0f;
        g_now = t0 + static_cast<ULONGLONG>(i * 1000 / 72);
        p.each(t);
        for (; tick <= t; tick += 1.0 / 30.0)
            if (p.ticks(t) && stabkillrun::Wanted())
                stabkillrun::GameTick(g_own.at, p.prompt);
        if (t >= pressedAt + p.hitKills)
            Put(g_man[p.man].at + 0x20, 0.0f), pressedAt = 1e9f;
        if (g_called.calls != calls && w.calledAt < 0.0f)
            w.calledAt = t;
        Man m;
        m.faced = true, m.forward[0] = std::sin(p.facing), m.forward[2] = std::cos(p.facing);
        Joints j;
        knifestab::Posed(m, 0.0f, j);
        Place(g_man[p.man], m, j);
        for (int k = 0; k < 3; ++k)
            if (k != p.man) {
                Man distant = m;
                distant.at[0] = p.others + 3.0f * (k - 1);
                Joints jf;
                knifestab::Posed(distant, 0.0f, jf);
                Place(g_man[k], distant, jf);
            }
        knifestrike::In in;
        in.nowMs = g_now;
        in.hand = t < p.knifeIn ? 1 : -1;
        in.scene = in.barred = t >= p.sceneFrom;
        in.placed = true, in.tracked = p.located, in.seen = p.located && p.speeds;
        const V guard = h.guard(t) + p.aside, tip = h.tip(t) + p.aside, v = (guard - guardWas) * 72.0f;
        Out3(guard, in.guard), Out3(tip, in.tip), Out3(h.eye(t), in.eye);
        in.speed = in.seen ? knifehit::Length(v.data()) : 0.0f;
        guardWas = guard, tipWas = tip;
        ++g_castAge;
        stabkillrun::OnFrame();
        if (in.hand < 0) {
            stabkillrun::Away(in, p.letGo);
            continue;
        }
        knifestrike::Out swing;
        if (p.swing(t)) {
            swing.strike = swing.aim = true, swing.kind = knifestrike::Kind::kSoldier, swing.entity = g_man[p.man].at, swing.speed = in.speed, swing.hand = 1;
            s.aiming = s.pressSoldier = true, s.aimUntil = g_now + knifestrike::kAimMs;
        }
        const V f = Way(p.looks);
        const float seenFrom[12] = {0, 0, -f[0], 0, 0, 0, -f[1], 0, 0, 0, -f[2], 0};
        stabkillrun::Facing(p.aimable ? seenFrom : nullptr, 30.0f);
        const knifestrike::Out o = stabkillrun::Step(s, in, swing);
        if (o.strike) {
            if (stabkillrun::OwnFire())
                w.firedAt = {o.point[0], o.point[1], o.point[2]}, w.firedLast = t, w.firedLiving = w.firedLiving || Get<float>(g_man[p.man].at + 0x20) > 0.0f;
            ++(stabkillrun::OwnFire() ? w.fires : w.strikes);
            stabkillrun::Pressed(p.fireWorks);
            if (p.fireWorks)
                pressedAt = t;
        }
    }
    return w;
}
bool Settled();
// The hand opened with the blade in him ("knifefree"): the stab's kill goes on, and the knife stays in him.
void Left() {
    const auto open = [](bool letGo, float at, bool front) {
        Fresh("knifestab 1");
        Plan p;
        p.facing = front ? 0.0f : 3.14159f;
        p.letGo = letGo, p.knifeIn = at;
        const Whole w = Drive(p);
        return std::pair<int, float>(g_called.calls, w.calledAt);
    };
    // (From the front: the stab, the hand open before the damage is called.)
    float stabAt = -1.0f;
    {
        Fresh("knifestab 1");
        Plan p;
        p.each = [&](float t) {
            if (stabAt < 0.0f && stabkillrun::g_dying[0].k.on)
                stabAt = t;
        };
        Drive(p);
    }
    int killed = 0, before = 0;
    float latest = 0.0f;
    for (int k = 0; k < 8; ++k) {
        const float at = stabAt + static_cast<float>(k) * 0.013f;
        const auto o = open(true, at, true);
        const bool ok = o.first == 1 && Said("killed by the game's own takedown damage") == 1 && Said("let go of: a scene") == 0 && Settled();
        killed += ok;
        latest = std::fmax(latest, o.second - at);
        before += open(false, at, true).first == 0;
    }
    const auto behind = open(true, stabAt + 0.013f, false);
    Report("TH6", "the hand opened just after a stab from the front: he dies of it all the same (the knife put away: not, as before)",
           stabAt > 0.0f && killed == 8 && before >= 6 && behind.first == 1 && latest < 0.2f, "the point in at %.2f s; opened 0 to 91 ms after: dead %d of 8, %.0f ms after at the most; put away: alive %d of 8",
           stabAt, killed, latest * 1000.0f, before);
    // The knife stays in him.
    const Hand h = Thrust(Plan{}.start, Plan{}.dir, Plan{}.speed);
    const auto knife = [&](float t, float fallen, float* pose) {
        V y = h.guard(t) - h.tip(t), z{};
        const float x[3] = {1, 0, 0};
        const float n = knifehit::Length(y.data());
        for (float& c : y)
            c /= n;
        knifestab::Cross(x, y.data(), z.data());
        const V tip = h.tip(t);
        for (int i = 0; i < 3; ++i)
            pose[i * 4] = x[i], pose[i * 4 + 1] = y[i], pose[i * 4 + 2] = z[i], pose[i * 4 + 3] = tip[i] - y[i] * knifehand::kTip[1];
        const float cs = std::cos(fallen), sn = std::sin(fallen);  // (over backwards with him, about his feet)
        for (int c = 0; c < 4; ++c) {
            const float a = pose[4 + c] + (c == 3 ? 0.12f * fallen : 0.0f), b = pose[8 + c];
            pose[4 + c] = a * cs + b * sn, pose[8 + c] = b * cs - a * sn;
        }
    };
    const auto place = [&](float fallen) {
        Man m;
        m.faced = true, m.forward[2] = 1.0f;
        Joints j;
        knifestab::Posed(m, 0.0f, j);
        Place(g_man[0], m, j);
        const auto over = [&](float* q) {
            const float a = q[1] + 0.12f * fallen, b = q[2];
            q[1] = a * std::cos(fallen) + b * std::sin(fallen), q[2] = b * std::cos(fallen) - a * std::sin(fallen);
        };
        for (int s = 0; s < 2; ++s)
            for (float* q : {j.hip[s], j.knee[s], j.ankle[s], j.shoulder[s], j.elbow[s]})
                over(q);
        over(j.head);
        Place(g_drawn[0], m, j);
    };
    const auto dies = [] {
        Put(g_man[0].at + 0x20, 0.0f), Put(g_client[0] + 0x3D8, 0u);
    };
    const float in = stabAt + 0.03f;
    const auto stab = [&](bool on) {
        knifefree::g_on = on;
        Fresh("knifestab 1");
        BuildDrawn();
        place(0.0f);
        stabkillrun::g_in = stabkillrun::ThrownIn{};
        stabkillrun::g_stabbed = {};
        Plan p;
        p.T = in;
        Drive(p);
    };
    float pose[12], held[12], off = 0.0f;
    // Alive as it opens: it goes over with him, and stays once he lies.
    stab(true);
    knife(in, 0.0f, pose);
    const bool taken = stabkillrun::ThrownLeft(g_now, pose);
    dies();
    const char* falls = nullptr;
    for (int i = 0; i < 72 * 4 && !falls; ++i) {
        g_now += 14;
        const float fallen = std::fmin(1.45f, 3.0f * static_cast<float>(i) / 72.0f);
        place(fallen);
        falls = stabkillrun::ThrownHeld(g_now, held);
        knife(in, fallen, pose);
        for (int k = 0; k < 3 && !falls; ++k)
            off = std::fmax(off, std::fabs(held[k * 4 + 3] - pose[k * 4 + 3]));
    }
    // Dead and fallen as it opens, his joints still from then on.
    stab(true);
    dies();
    place(1.45f);
    g_now += 700;
    knife(in, 1.45f, pose);
    bool lying = stabkillrun::ThrownLeft(g_now, pose);
    for (int i = 0; i < 72 * 3 && lying; ++i)
        g_now += 14, lying = !stabkillrun::ThrownHeld(g_now, held);
    // Dead, his joints as they stood: nobody's, it falls.
    stab(true);
    dies();
    g_now += 100;
    knife(in, 0.0f, pose);
    const char* frozen = stabkillrun::ThrownLeft(g_now, pose) ? nullptr : "not taken";
    for (int i = 0; i < 72 && !frozen; ++i)
        g_now += 14, frozen = stabkillrun::ThrownHeld(g_now, held);
    // Not in him: beside him, long after, his joints not to be read, the word off.
    stab(true);
    knife(in, 0.0f, pose);
    pose[3] += 0.6f;
    const bool beside = stabkillrun::ThrownLeft(g_now, pose);
    pose[3] -= 0.6f;
    const bool late = stabkillrun::ThrownLeft(g_now + 1500, pose), much = stabkillrun::ThrownLeft(g_now + 3500, pose);
    g_drawnThere = false;
    for (uint32_t k = 0; k < 9; ++k)
        Put(g_drawn[0].capsules + k * 0x50 + 0x40, static_cast<uint8_t>(0));
    const bool unread = stabkillrun::ThrownLeft(g_now, pose);
    stab(false);
    knife(in, 0.0f, pose);
    const bool wordOff = stabkillrun::ThrownLeft(g_now, pose);
    knifefree::g_on = knifefree::kOnByDefault;
    Report("TH7", "let go of in the man just stabbed: it stays in him as he falls and as he lies; never where he isn't, nor in the air",
           taken && !falls && off < 0.02f && lying && frozen && std::string(frozen).find("stand still") != std::string::npos && !beside && !late && !much && !unread && !wordOff,
           "as he falls %d (%.1f mm off his chest's own way%s%s), as he lies %d, his joints a picture that stands: \"%s\"; beside %d, 1.5 s on and he lives %d, 3.5 s %d, not to be read %d, the word off %d",
           taken && !falls, off * 1000.0f, falls ? ", " : "", falls ? falls : "", lying, frozen ? frozen : "stays", beside, late, much, unread, wordOff);
}
bool Settled() {
    return !stabkillrun::g_asked.load() && !stabkillrun::g_request[0].serial && !stabkillrun::g_request[1].serial && !stabkillrun::g_dying[0].k.on &&
           !stabkillrun::g_dying[1].k.on;
}

void Runtime() {
    const float kBehindHim = 3.14159f, kSide = 1.5708f;
    const auto health = [](int i) { return Get<float>(g_man[i].at + 0x20); };
    {
        Fresh("knifestab 1");
        const bool proved = Said("is as read (1 pieces") == 1 && stabkillrun::On() && stabkillrun::Wanted();
        Plan back;
        back.facing = kBehindHim;
        const Whole b = Drive(back);
        const Called c = g_called;
        const bool behind = b.fires == 1 && !b.firedLiving && b.strikes == 0 && b.calledAt < 0.2f && c.calls == 1 && c.order == "make player damage end" && c.aligned && c.victim == g_man[0].at &&
                            c.player == g_ownPlayer && c.type == 5 && c.info.damage == 175.0f && c.info.flags == 8 && std::fabs(c.info.way[2] + 1.0f) < 1e-3f &&
                            std::fabs(c.info.at[1] - 1.2f) < 0.02f && std::fabs(c.info.at[2] - 0.126f) < 0.03f && health(0) <= 0.0f && g_buzz == 1 &&
                            g_softBuzz == 1 && Said("killed by the game's own takedown damage") == 1 && Said("from behind") == 1 && Settled();
        const std::string line = LastSaid("killed by");
        Fresh("knifestab 1");
        Plan side;
        side.facing = kSide, side.speed = 0.3f, side.T = 3.0f;
        const Whole sd = Drive(side);
        const bool sideOk = sd.fires == 1 && !sd.firedLiving && g_called.calls == 1 && Said("from his side") == 1 && g_buzz == 1 && g_softBuzz == 1;
        Fresh("knifestab 1");
        const Whole f = Drive(Plan{});
        const bool front = f.fires == 1 && g_called.calls == 1 && g_hitFast == 1 && Said("from his front") == 1 && f.calledAt > 0.2f && f.calledAt < 0.32f;
        const float missAt = f.calledAt;
        Fresh("knifestab 1");
        Plan games;
        games.hitKills = 0.08f;
        const Whole g = Drive(games);
        const bool gamesOk = g.fires == 1 && g_called.calls == 0 && Said("killed by the knife's own hit") == 1;
        Fresh("knifestab 1");
        Plan barred;
        barred.fireWorks = false;
        const Whole n = Drive(barred);
        const bool barredOk = n.fires == 1 && g_called.calls == 1 && n.calledAt < missAt - 0.05f;
        Fresh("knifestabfire 1");  // (its own word, "knifestab" left as with no line: on or off by default)
        const bool alone = stabkillrun::On() == stabkill::kOnByDefault;
        const char* const two[] = {"knifestab 1", "knifestabfire 1"};
        Words(two, 2);
        stabkillrun::OnFrame();
        const Whole never = Drive(back);
        bool afterOk = never.fires == 0 && g_called.calls == 1 && never.calledAt < 0.2f;
        // Another man 1.5 m off him: no Fire after it (it could begin the takedown on that one); from the front as with nobody near.
        Fresh("knifestab 1");
        Plan crowd = back;
        crowd.others = 1.5f;
        const Whole near_ = Drive(crowd);
        afterOk = afterOk && near_.fires == 0 && g_called.calls == 1 && Said("no Fire of the knife's after it") == 1 && Settled();
        Fresh("knifestab 1");
        crowd.facing = 0.0f;
        const Whole nearFront = Drive(crowd);
        afterOk = afterOk && nearFront.fires == 1 && g_called.calls == 1;
        Report("R1", "a stab at run time: from behind and the side the call at once and Fire only once he's dead, from the front Fire and the call after it",
               proved && behind && sideOk && front && gamesOk && barredOk && alone && afterOk,
               "proved %d, behind %d (Fire %.0f ms after the call), side %d, front %d (the call %.0f ms in), the game's own hit %d, Fire barred %d, knifestabfire 1 and "
               "another man near %d; \"%s\"", proved, behind, (b.firedLast - b.calledAt) * 1000.0f, sideOk, front, missAt * 1000.0f, gamesOk, barredOk, afterOk, line.c_str());
    }
    {
        Fresh("knifestab 1");
        Plan p;
        p.speeds = false;
        Drive(p);
        const std::string line = LastSaid("killed by");
        const bool still = g_called.calls == 1 && g_buzz == 1 && line.find("at 3.0 m/s") != std::string::npos;
        Fresh("knifestab 1");
        p.located = false;
        Drive(p);
        Report("R10", "a runtime that gives no speed for the hand: a stab all the same, its speed the tip's own; the controller not located: none",
               still && g_called.calls == 0 && g_buzz == 0, "%d; \"%s\"", still, line.c_str());
    }
    {
        // A fast thrust from behind that is a swing's strike too: its Fire never comes, the stab kills (its own Fire once he's dead).
        Fresh("knifestab 1");
        Plan p;
        p.facing = kBehindHim;
        p.swing = [](float t) { return t >= 0.055f && t < 0.069f; };
        const Whole a = Drive(p);
        const bool stab = a.strikes == 0 && a.fires == 1 && !a.firedLiving && g_called.calls == 1;
        Fresh("knifestab 1");
        Plan q;
        q.swing = p.swing;
        const Whole b = Drive(q);
        const bool front = b.strikes == 1 && b.fires == 0 && g_called.calls == 1;  // (the swing's own Fire is the stab's)
        Report("H2", "at run time: a fast thrust from behind makes the kill and no Fire; from the front the swing's own Fire, and no second", stab && front,
               "behind: %d strikes, %d calls; front: %d strikes, %d stab's own", a.strikes, g_called.calls, b.strikes, b.fires);
    }
    {
        char said[500] = "";
        bool ok = true;
        const auto none = [&](const char* name, const char* word, const char* why, const std::function<void()>& spoil) {
            Fresh(word);
            spoil();
            for (int k = 0; k < 2; ++k)
                Drive(Plan{});
            const bool good = g_called.calls == 0 && g_buzz == 0 && g_softBuzz == 0 && health(0) == 75.0f && Said(why) == 1 && Settled();
            ok = ok && good;
            if (!good) {
                const size_t n = std::strlen(said);
                std::snprintf(said + n, sizeof(said) - n, "; %s: %d calls, %d pulses, said %d", name, g_called.calls, g_buzz, Said(why));
            }
        };
        none("a friend", "knifestab 1", "refused: he's on your side", [] { Put(g_man[0].at + 0xA4, 1); });
        none("a neutral", "knifestab 1", "refused: his side isn't known", [] { Put(g_man[0].at + 0xA4, 0); });
        none("an immortal", "knifestab 1", "refused: his mission has him immortal", [] { Put(g_man[0].state + 0x18, static_cast<uint8_t>(1)); });
        none("kept alive", "knifestab 1", "refused: his mission keeps him alive", [] { Put(g_man[0].state + 0x1A, static_cast<uint8_t>(1)); });
        none("unarmed", "knifestab 1", "refused: he carries no weapon", [] { Put(g_man[0].weapons + 0x44, 0u); });
        none("a wall", "knifestab 1", "refused: a wall is between", [] { g_wall = true; });
        none("no cast", "knifestab 1", "refused: the game can't be asked", [] { g_noCast = true; });
        Fresh("knifestab look");
        Drive(Plan{});
        const bool look = g_called.calls == 0 && health(0) == 75.0f && Said("would be killed now") == 1 && Said("a stab would kill him") >= 1 && Settled() && !stabkillrun::Wanted();
        Report("R2", "a friend, a neutral, an immortal, a man kept alive, unarmed, behind a wall: nothing felt, nothing called, said once; \"look\": said, never called",
               ok && look, "%s%s; look: %s", ok ? "all" : "WRONG", said, LastSaid("Knife stab look: 0"));
    }
    {
        char said[600] = "";
        bool ok = true;
        // (The stab is decided about 0.1 s in at 3 m/s; from the front the call waits 130 ms more: whatever comes between.)
        const auto stopped = [&](const char* name, Plan p, int calls) {
            Fresh("knifestab 1");
            const float was = health(0);
            Drive(p);
            const bool good = g_called.calls == calls && Settled() && (calls || health(0) == was || health(0) == 0.0f) && g_buzz == 1;
            ok = ok && good;
            const size_t n = std::strlen(said);
            std::snprintf(said + n, sizeof(said) - n, "%s%s%s %d", n ? ", " : "", good ? "" : "WRONG ", name, g_called.calls);
        };
        Plan scene, load, off, away, dead;
        scene.sceneFrom = 0.18f;
        stopped("a scene", scene, 0);
        load.each = [](float t) {
            if (t > 0.18f && t < 0.2f)
                ++g_life, Put(g_man[0].at, 0xDDDDDDDDu);  // (another life, the men gone)
        };
        stopped("a load", load, 0);
        off.each = [](float t) {
            static bool s_done = false;
            if (t < 0.1f)
                s_done = false;
            if (t > 0.18f && !s_done) {
                const char* const none[] = {"knifestab 0"};
                Words(none, 1), s_done = true;
            }
        };
        stopped("the word off", off, 0);
        away.knifeIn = 0.18f;
        stopped("the knife put away", away, 0);
        // The server's thread standing still from the stab's frame on: asked, never served; dropped, and taken up late it does nothing.
        Plan still;
        still.facing = kBehindHim;
        still.ticks = [](float t) { return t < 0.05f || t > 0.6f; };
        stopped("no server's tick for 0.5 s", still, 0);
        // A new life between the asking and the tick.
        Fresh("knifestab 1");
        stabkill::Request r;
        r.serial = 77, r.victim = g_man[0].at, r.life = g_life, r.at = g_now, r.way[2] = 1.0f;
        const auto ask = [&] { stabkillrun::g_request[0] = r, stabkillrun::g_asked = 1; };
        ask(), ++g_life;
        stabkillrun::GameTick(g_own.at);
        const bool life = g_called.calls == 0 && Settled();
        ask(), --g_life, g_now += 260;
        stabkillrun::GameTick(g_own.at);
        const bool late = g_called.calls == 0 && Settled();
        // Two asked: one a tick. Another thread's tick: nothing.
        r.at = g_now, r.life = g_life;
        stabkillrun::g_request[0] = r, r.serial = 78, r.victim = g_man[1].at, stabkillrun::g_request[1] = r, stabkillrun::g_asked = 2;
        std::thread([] { stabkillrun::GameTick(g_own.at); }).join();
        const bool other = g_called.calls == 0;
        stabkillrun::GameTick(g_own.at);
        const bool first = g_called.calls == 1 && g_called.victim == g_man[0].at;
        stabkillrun::GameTick(g_own.at);
        const bool second = g_called.calls == 2 && g_called.victim == g_man[1].at && Settled();
        stabkillrun::OnFrame();
        const bool otherSaid = Said("a tick came on another thread") == 1;
        Report("R3", "a scene, a load, the word off, the knife away, no server's tick between the contact and the call: nothing called, nothing left; one a tick",
               ok && life && late && other && first && second && otherSaid, "calls: %s; another life %d, 260 ms old %d, another thread %d, one a tick %d %d", said, life, late,
               other && otherSaid, first, second);
    }
    {
        Fresh("knifestab 1");
        g_undying = true;
        Plan p;
        p.facing = kBehindHim;
        Drive(p);
        const bool lives = g_called.calls == 1 && Said("STILL ALIVE after") == 1 && Settled();
        Fresh("knifestab 1");
        g_aside = true;
        Drive(p);
        bool aside = g_called.calls == 0 && g_buzz == 0;
        Fresh("knifestab 1");  // (dropped guns off: pickups.h has no word of the game's target, the hook's tick has)
        Plan prompt = p;
        prompt.prompt = true;
        Drive(prompt);
        aside = aside && g_called.calls == 0 && g_buzz == 0;
        Drive(p);
        aside = aside && g_called.calls == 1;
        Fresh("knifestab 0");
        Drive(p);
        const bool off = g_called.calls == 0 && g_buzz == 0 && !stabkillrun::On() && !stabkillrun::Wanted();
        // Where its Fire goes: his thigh outside the aim's limit under a level look: a higher point of him; looking away, or the aim not the hand's: none.
        Fresh("knifestab 1");
        Plan thigh;
        thigh.start = {-0.105f, 0.70f, 0.32f}, thigh.looks = {0, 0, -1};
        const Whole up = Drive(thigh);
        const float d[3] = {up.firedAt[0], up.firedAt[1] - 1.6f, up.firedAt[2] - 0.67f}, level[3] = {0, 0, -1};
        const bool higher = up.fires == 1 && g_called.calls == 1 && up.firedAt[1] > 0.9f && knifestrike::WithinAim(d, level, 30.0f);
        Fresh("knifestab 1");
        Plan elsewhere;
        elsewhere.looks = {1, 0, 0};
        const Whole no = Drive(elsewhere);
        const bool none = no.fires == 0 && g_called.calls == 1 && no.calledAt < 0.2f && Settled();
        Fresh("knifestab 1");
        elsewhere.looks = {0, 0, -1}, elsewhere.aimable = false;
        const Whole head = Drive(elsewhere);
        Report("R9", "from the front its own Fire only where the game can be aimed at him: a thigh's at a higher point of him, looking away none and the call at once",
               higher && none && head.fires == 0 && g_called.calls == 1, "aimed %.2f m up; looking away %d Fires, the call %.0f ms in; the aim not the hand's %d",
               up.firedAt[1], no.fires, no.calledAt * 1000.0f, head.fires);
        // No line at all: on, as he asked; its default said once.
        Fresh("knifestab 0");
        stabkillrun::WordsEnd();
        const bool byDefault = stabkill::kOnByDefault && stabkillrun::g_words.mode == 1 && !stabkillrun::g_words.look && Said("Knife stab: on: the knife's point 5 cm") == 1;
        Report("R8", "with no line: on", byDefault, "\"%s\"", LastSaid("Knife stab: on"));
        Report("R4", "a man who survives it: said, never called again for that stab; a prompt on Fire up, or off: the stab stays out", lives && aside && off, "%d %d %d; \"%s\"",
               lives, aside, off, "ok");
        Fresh("knifestab 1");
        g_faults = true;
        Drive(p);
        const int calls = g_called.calls;
        Drive(p);
        Report("R5", "a fault in the game's own damage: off for the session, said once, nothing more", calls == 1 && g_called.calls == 1 && !stabkillrun::On() &&
               !stabkillrun::Wanted() && Said("the game faulted in its own damage") == 1, "%d calls; \"%s\"", g_called.calls, LastSaid("faulted"));
        // "knifestab test" with the stand-in: a thrust at the nearest man every 3 s, whatever its hand does; never with a player's own hands.
        Plan far_;
        far_.facing = kBehindHim, far_.aside = {0, 0.9f, 0.4f}, far_.T = 6.5f;
        bool testing = !stabkillrun::Testing();  // (after R5's fault: off)
        Fresh("knifestab 1");
        testing = testing && !stabkillrun::Testing();
        Fresh("knifestab look");
        testing = testing && !stabkillrun::Testing();
        Fresh("knifestab test");
        testing = testing && stabkillrun::Testing();  // (input.cpp's KnifeAlone presses its Fire with nobody in the headset)
        Drive(far_);
        const int noStandIn = g_called.calls;
        Fresh("knifestab test");
        g_standIn = true;
        g_undying = true;
        Drive(far_);
        g_standIn = false;
        Report("R7", "\"knifestab test\": the stand-in's own thrust at the nearest man every 3 s, one stab each; with no stand-in none", noStandIn == 0 && testing &&
               g_called.calls >= 2 && g_called.calls <= 3 && g_buzz == g_called.calls, "%d with a player, %d in 6.5 s with the stand-in", noStandIn, g_called.calls);
        Fresh("knifestab 1");
        stabkillrun::g_proved = 0;
        const uint32_t code = stabkillrun::g_table.code[0].at;
        Put(code + 3, static_cast<uint8_t>(0xCC));
        stabkillrun::OnFrame();
        const bool named = !stabkillrun::On() && Said("a made-up piece isn't as read") == 1;
        Report("R6", "the game's code not as read: no stab, said with which", named, "\"%s\"", LastSaid("isn't as read"));
    }
}

// ---------------------------------------------------------------- the game's own code ----------------------------------------------------------------
std::string OwnFolder() {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    const std::string s = self;
    return s.substr(0, s.find_last_of("\\/") + 1);
}
// A man drawn 0.45 m beside where the server has him (leaning out, running): stabbed where he's seen, not where he isn't; with no client's man as before.
void WhereDrawn() {
    const auto run = [](bool there, float aside) {
        Fresh("knifestab 1");
        BuildDrawn();
        g_drawnThere = there;
        Man m;
        m.faced = true, m.forward[2] = 1.0f;
        Joints j;
        knifestab::Posed(m, 0.0f, j);
        for (int s = 0; s < 2; ++s)
            for (float* p : {j.hip[s], j.knee[s], j.ankle[s], j.shoulder[s], j.elbow[s]})
                p[0] += 0.45f;
        j.head[0] += 0.45f;
        Place(g_drawn[0], m, j);
        Plan p;
        p.aside = {aside, 0, 0};
        const Whole w = Drive(p);
        return std::pair<float, bool>(w.calledAt, Said("his bones as he's drawn") > 0);
    };
    const auto seen = run(true, 0.45f), empty = run(true, 0.0f), before = run(false, 0.0f), beside = run(false, 0.45f);
    Report("R12", "a man drawn 45 cm beside the server's place: the stab where he's seen kills, the one at the empty place doesn't",
           seen.first > 0.0f && seen.second && empty.first < 0.0f && before.first > 0.0f && !before.second && beside.first < 0.0f,
           "where he's drawn %.2f s, where the server has him %.2f; with the server's alone %.2f there and %.2f beside (under 0: no kill)", seen.first, empty.first,
           before.first, beside.first);
}

void Code() {
    constexpr uint32_t kBase = 0x400000;
    char* dumps = nullptr;
    size_t n = 0;
    _dupenv_s(&dumps, &n, "KNIFEHIT_DUMPS");
    const std::string env = dumps ? std::string(dumps) + "\\" : "";
    std::free(dumps);
    for (int build = 0; build < 2; ++build) {
        const char* const id = build ? "X2" : "X1";
        const char* const file = build ? "bf3_mem_20261210_update.exe" : "bf3_mem.exe";
        std::vector<char> bytes;
        for (const std::string& folder : {env, OwnFolder(), OwnFolder() + "..\\..\\..\\..\\build\\"}) {
            if (folder.empty() || bytes.size() >= 0x2000000)
                continue;
            std::ifstream f(folder + file, std::ios::binary);
            if (f)
                bytes.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        if (bytes.size() < 0x2000000) {
            std::printf("SKIP %-3s no %s to be found: the game's code not checked\n", id, file);
            continue;
        }
        const auto read = [&](uint32_t at, void* out, size_t size) {
            if (at < kBase || at - kBase > bytes.size() || size > bytes.size() - (at - kBase))
                return false;
            std::memcpy(out, bytes.data() + (at - kBase), size);
            return true;
        };
        const stabkill::Addr a = build ? stabkill::u1210::GameAddr() : stabkill::Addr{}, wrongA = build ? stabkill::Addr{} : stabkill::u1210::GameAddr();
        const stabkill::Table t = build ? stabkill::u1210::GameTable() : stabkill::GameTable(), wrongT = build ? stabkill::GameTable() : stabkill::u1210::GameTable();
        const char* const no = stabkill::NotAsRead(read, a, t);
        const bool wrong = stabkill::NotAsRead(read, wrongA, wrongT) != nullptr && stabkill::NotAsRead(read, a, wrongT) != nullptr;
        // A byte changed in the middle of each piece: that piece named.
        int named = 0;
        for (int i = 0; i < t.codes; ++i) {
            char& b = bytes[t.code[i].at - kBase + t.code[i].size / 2];
            b ^= 0x10;
            const char* const said = stabkill::NotAsRead(read, a, t);
            named += said && std::strcmp(said, t.code[i].what) == 0;
            b ^= 0x10;
        }
        const auto slotOff = [&](uint32_t at) {
            bytes[at - kBase] ^= 0x10;
            const bool bad = stabkill::NotAsRead(read, a, t) != nullptr;
            bytes[at - kBase] ^= 0x10;
            return bad;
        };
        const bool slots = slotOff(a.soldierVt + 4 * 53) && slotOff(a.soldierVt + 4 * 66) && slotOff(a.soldierVt + 4 * 72) && slotOff(a.moduleVt);
        // The look-alike, and every address the call goes by is a row's own.
        uint8_t like[85] = {};
        read(build ? 0x00E8B5B0u : 0x00A7EE50u, like, sizeof(like));
        const bool look = stabkill::Fnv(like, sizeof(like)) != t.code[0].fnv;
        bool rows = true;
        for (const uint32_t at : {a.damage, a.giverMake, a.giverPlayer, a.giverEnd, a.take, a.give, a.stateTake}) {
            bool found = false;
            for (int i = 0; i < t.codes; ++i)
                found = found || t.code[i].at == at;
            rows = rows && found;
        }
        // The takedown's own kill: health + KillDamage, the flag 8, the attacker's player, the giver's type 5, the damage's way in.
        using poseread::Matches;
        const uint32_t kill = build ? 0x008F8D30u : 0x00816F60u;
        std::vector<uint8_t> body(0x1C0);
        read(kill, body.data(), body.size());
        const auto has = [&](std::initializer_list<uint8_t> w) {
            return std::search(body.begin(), body.end(), w.begin(), w.end()) != body.end();
        };
        bool calls = false;
        for (uint32_t i = 0; i + 5 < body.size(); ++i) {
            int32_t rel = 0;
            std::memcpy(&rel, body.data() + i + 1, 4);
            calls = calls || (body[i] == 0xE8 && kill + i + 5 + static_cast<uint32_t>(rel) == a.damage);
        }
        const bool recipe = has({0x80, 0x4C, 0x24, 0x78, 0x08}) && has({0x6A, 0x05}) && has({0x8B, 0x87, 0x08, 0x01, 0x00, 0x00}) && has({0xD9, 0x42, 0x54}) &&
                            has({0xC7, 0x44, 0x24, 0x74, 0xFF, 0xFF, 0xFF, 0xFF}) && has({0xC6, 0x44, 0x24, 0x79, 0xFF}) && calls;
        // The side: the game's friendly fire (the module's slot 0) compares the player's +0x31C with the soldier's +0xA4; his setter has the same field.
        const bool side = Matches(read, a.give + 0x98, "8B 97 1C 03 00 00 3B 90 A4 00 00 00 75") && Matches(read, a.setTeam, knifehit::kTeamBytes) &&
                          Matches(read, a.give + 0x2D, "83 F8 01") && Matches(read, a.give + 0x3C, "F6 46 58 08") && knifehit::kTeamAt == stabkill::kTeamAt;
        // The way from the knife's attack to the takedown asks both men's +0x104 (slot 3: the health module's slot 5: his state's slot 5) before anything:
        // yes in the living three, no in the other five. So "knifestabfire 2"'s Fire can't begin one on a man just killed.
        const uint32_t may = build ? 0x00915E30u : 0x008341E0u, moduleAsk = poseread::Word(read, a.moduleVt + 4 * 5);
        const uint32_t faceAsk = poseread::Word(read, (build ? 0x021993D0u : 0x020E11D0u) + 4 * 3);
        bool dead = Matches(read, may + 0x66, "8B 4C 24 18 8B 91 04 01 00 00 8B 42 0C 81 C1 04 01 00 00 FF D0 84 C0 0F 84") &&
                    Matches(read, faceAsk, "8B 89 E4 03 00 00 8B 01 8B 50 14 FF E2") && Matches(read, moduleAsk, "8B 89 E8 03 00 00 8B 01 8B 50 14 FF E2");
        const uint32_t states[2][8] = {{0x020B3F68, 0x020B4298, 0x020B4440, 0x020B3EC8, 0x020B4008, 0x020B40A8, 0x020B4148, 0x020B41E8},
                                       {0x0211BB10, 0x0211BE40, 0x0211BFE8, 0x0211BA70, 0x0211BBB0, 0x0211BC50, 0x0211BCF0, 0x0211BD90}};
        for (int i = 0; i < 8; ++i)
            dead = dead && (poseread::Word(read, states[build][i] + 4 * 28) == a.stateTake) == (i < 3) &&
                   Matches(read, poseread::Word(read, states[build][i] + 4 * 5), i < 3 ? "B0 01 C3" : "32 C0 C3");
        Report(id, "the game's code as read; the other build's table, a changed byte and the look-alike refused; the takedown makes the same call; the side; no takedown "
                   "on a dead man", !no && wrong && named == t.codes && slots && look && rows && recipe && side && dead,
               "%s: %s; the other table refused %d; %d of %d pieces named; slots %d; the look-alike %d; rows %d; the takedown's recipe %d; the side %d; none on the dead %d",
               file, no ? no : "as read", wrong, named, t.codes, slots, look, rows, recipe, side, dead);
    }
}

bool Slurp(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    std::ostringstream s;
    s << f.rdbuf();
    out.clear();
    for (const char c : s.str())
        if (c != '\r')
            out += c;
    return !out.empty();
}
void Source() {
    std::string hands, input, pickups, skin, xr, react, own;
    bool read = false;
    for (const std::string& root : {OwnFolder() + "..\\src\\", std::string("src\\")})
        read = read || (Slurp(root + "hands.cpp", hands) && Slurp(root + "input.cpp", input) && Slurp(root + "pickups.cpp", pickups) && Slurp(root + "skin.cpp", skin) &&
                        Slurp(root + "xr_runtime.cpp", xr) && Slurp(root + "knifereact.cpp", react) && Slurp(root + "stabkillrun.cpp", own));
    const auto has = [](const std::string& s, const char* w) { return s.find(w) != std::string::npos; };
    const auto before = [](const std::string& s, const char* a, const char* b) {
        const size_t i = s.find(a);
        return i != std::string::npos && s.find(b, i) != std::string::npos;
    };
    const bool handsOk = before(hands, "stabkillrun::Facing(aimable && seenOk ? seenFrom : nullptr, limit);", "stabkillrun::Step(g_strike, in,") && has(hands, "if ((mode == knifestrike::kModeOff && !stabkillrun::On()) || in.hand < 0) {") && has(hands, "stabkillrun::Away(in, g_knifeInNoHand.load(std::memory_order_relaxed));") &&
                         before(hands, "const knifestrike::Out o = stabkillrun::Step(g_strike, in, knifestrike::Step(g_strike, in));", "knifereact::Struck(o, in);") &&
                         before(hands, "knifereact::Pressed(pressed);", "stabkillrun::Pressed(pressed);") && has(hands, "in.tracked = in.hand == 1 ? g_rightSeen : t.left;");
    const bool inputOk = has(input, "if (hands::KnifeStrikeMode() == 0 && !(strike && stabkillrun::OwnFire())) {") && has(input, "bool KnifeStandsAside() {") &&
                         before(input, "bool KnifeAloneOn() {", "|| stabkillrun::Testing()) &&\n           g_standIn.load(std::memory_order_relaxed) && GameHasFocus();");
    const bool pickOk = before(pickups, "if (stabkillrun::Wanted()) {", "stabkillrun::GameTick(own, FirePrompt(comp));") &&
                        has(pickups, "const bool hookWanted = g_levelNow != 0 || levelfix::Wanted() || stabkillrun::Wanted() ||");
    const bool skinOk = has(skin, "if (stabkillrun::Word(line)) {") && before(skin, "stabkillrun::WordsEnd();  // (the knife's stab as with no line", "    sceneWords.Done();\n    stabkillrun::WordsEnd();");
    const bool xrOk = before(xr, "    stabkillrun::OnFrame();", "    pickups::OnFrame();");
    const bool reactOk = has(react, "void HitFast(uint64_t nowMs) {\n    if (g_words.fast != 0)") && has(react, "        DelayFast(nowMs);\n}");
    // Nothing of the game's written there (HitFast's one number is knifereact.cpp's), and the giver's type 1 never: the only call is the damage's.
    const bool ownOk = !has(own, "WriteFloats") && !has(own, "SafeWrite") && !has(own, "VirtualProtect") && has(own, "g_giver.type = stabkill::kGiverType;") &&
                       has(own, "in.barred || in.scene || in.hand < 0 || !ticking || input::KnifeStandsAside()");
    Report("S1", "the wiring", read && handsOk && inputOk && pickOk && skinOk && xrOk && reactOk && ownOk, "read %d, hands %d, input %d, pickups %d, skin %d, xr %d, react %d, own %d",
           read, handsOk, inputOk, pickOk, skinOk, xrOk, reactOk, ownOk);
}

// ---------------------------------------------------------------- the knife thrown ----------------------------------------------------------------
// (src/knifethrown.h, src/knifethrown.inl; weapon.txt "knifefree".) A knife that flies at the first man, 4 m off and facing it, at a speed and a turn, its blade
// or its handle ahead as it gets there; then what becomes of it while he dies.
struct Flown {
    int in = 0, knocks = 0, calls = 0;
    float metAt = -1.0f, calledAt = -1.0f, tipIn = 0.0f, slant = 0.0f, stays = 0.0f, off = 0.0f;
    std::string falls;
    bool aligned = true;
};
struct Flight {
    float speed = 8.0f, turns = 0.0f, lead = 0.0f;  // m/s, turns a second, radians the blade is off the way as it meets him (0 point first, pi handle first)
    float high = 1.15f;
    bool drawn = true;          // his joints as he's drawn are to be read
    int after = 0;              // dead: 0 his joints fall, 1 stand still, 2 not to be read, 3 he lives on
    bool wall = false;
    float walks = 0.0f;         // m/s, sideways, the while
    std::function<bool()> ticks = [] { return true; };
};
Flown Fly(const Flight& p, const std::function<void()>& prepare = [] {}) {
    Flown w;
    Fresh("knifestab 1");
    BuildDrawn();
    g_drawnThere = p.drawn;
    prepare();
    stabkillrun::g_in = stabkillrun::ThrownIn{};
    stabkillrun::g_thrown[0] = stabkillrun::g_thrown[1] = stabkillrun::Dying{};
    stabkillrun::g_thrownCount = 0, stabkillrun::g_thrownAt = 0;
    const float arrive = (4.0f - 0.35f) / p.speed;
    const auto knife = [&](float t, float* pose) {  // its blade's way in the plane of the throw (z to him and y), its middle at its height
        const float a = p.lead + 6.2832f * p.turns * (t - arrive), way[3] = {0.0f, std::sin(a), -std::cos(a)};
        const float y[3] = {-way[0], -way[1], -way[2]}, x[3] = {1, 0, 0};
        float z[3];
        knifestab::Cross(x, y, z);
        const float at[3] = {0.0f, p.high, 4.0f - p.speed * t};
        for (int i = 0; i < 3; ++i)
            pose[i * 4] = x[i], pose[i * 4 + 1] = y[i], pose[i * 4 + 2] = z[i], pose[i * 4 + 3] = at[i] + y[i] * 0.05f;
    };
    float was[12], pose[12], deadAt = -1.0f;
    knife(0.0f, was);
    const float from[3] = {0.0f, p.high, 4.0f};
    knifefree::Face wall;
    wall.have = p.wall, wall.normal[2] = 1.0f, wall.point[1] = 1.0f, wall.point[2] = 1.0f;
    const ULONGLONG t0 = g_now;
    bool inHim = false;
    float held[12] = {};
    for (int i = 1; i < 72 * 3; ++i) {
        const float t = static_cast<float>(i) / 72.0f;
        g_now = t0 + static_cast<ULONGLONG>(i * 1000 / 72);
        if (i % 2 == 0 && p.ticks())
            stabkillrun::GameTick(g_own.at);
        if (p.after == 3 && !g_undying)
            g_undying = true;
        const bool dead = Get<float>(g_man[0].at + 0x20) <= 0.0f;
        if (dead && deadAt < 0.0f)
            deadAt = t;
        if (g_called.calls && w.calledAt < 0.0f)
            w.calledAt = t;
        Man m;
        m.faced = true, m.forward[2] = 1.0f, m.at[0] = p.walks * t;
        Joints j;
        knifestab::Posed(m, 0.0f, j);
        Place(g_man[0], m, j);
        const float fallen = dead && p.after == 0 ? std::fmin(1.45f, 3.0f * (t - deadAt)) : 0.0f;  // (radians: over backwards, about his feet)
        const auto over = [&](float* q) {
            const float y = q[1] + 0.12f * fallen;
            q[1] = y * std::cos(fallen), q[2] -= y * std::sin(fallen);
        };
        for (int s = 0; s < 2; ++s)
            for (float* q : {j.hip[s], j.knee[s], j.ankle[s], j.shoulder[s], j.elbow[s]})
                over(q);
        over(j.head);
        Place(g_drawn[0], m, j);
        if (dead) {
            Put(g_client[0] + 0x3D8, 0u);  // (his player has no soldier any more)
            if (p.after == 2)
                for (uint32_t k = 0; k < 9; ++k)
                    Put(g_drawn[0].capsules + k * 0x50 + 0x40, static_cast<uint8_t>(0));
        }
        for (int k = 1; k < 3; ++k) {
            Man distant = m;
            distant.at[0] = 30.0f + 3.0f * k;
            Joints jf;
            knifestab::Posed(distant, 0.0f, jf);
            Place(g_man[k], distant, jf), Place(g_drawn[k], distant, jf);
        }
        if (inHim) {
            if (const char* why = stabkillrun::ThrownHeld(g_now, pose)) {
                w.falls = why;
                for (int k = 0; k < 40; ++k)
                    g_now += 14, p.ticks() ? stabkillrun::GameTick(g_own.at) : void(), stabkillrun::ThrownPending(g_now);
                break;
            }
            w.stays = t - w.metAt;
            const float moved[3] = {pose[3] - held[3], pose[7] - held[7], pose[11] - held[11]};
            const float his = p.walks * (t - w.metAt);
            if (!dead)
                w.off = std::fmax(w.off, std::hypot(moved[0] - his, moved[1], moved[2]));
            else if (p.after == 0 && fallen >= 1.45f)
                w.off = std::fmax(w.off, moved[1] > -0.2f ? 9.0f : 0.0f);
            continue;
        }
        knife(t, pose);
        float out[12];
        const stabkillrun::ThrownHit hit = stabkillrun::ThrownStep(was, pose, 1.0f / 72.0f, from, wall, g_now, out);
        std::memcpy(was, pose, sizeof(was));
        if (hit.what == stabkillrun::ThrownHit::kKnock) {
            ++w.knocks, w.metAt = t;
            float v[3];
            const float speed[3] = {0, 0, -p.speed};
            knifethrown::Off(hit.met, speed, v);
            w.aligned = v[2] > 0.0f && knifehit::Length(v) < p.speed;
            for (int k = 0; k < 20; ++k)
                g_now += 14, stabkillrun::GameTick(g_own.at), stabkillrun::ThrownPending(g_now);
            break;
        }
        if (hit.what == stabkillrun::ThrownHit::kIn) {
            ++w.in, w.metAt = t, inHim = true;
            std::memcpy(held, out, sizeof(held));
            float tip[3];
            knifehand::Transform(out, knifehand::kTip, tip);
            knifestab::Flesh h;
            Joints now;
            Man here = m;
            knifestab::Posed(here, 0.0f, now);
            knifestab::Clothe(now, h);
            w.tipIn = -knifestab::Outside(h, tip);
            w.slant = -(out[9] * -1.0f);  // (the blade's way along -z, straight into his front: 1)
            w.aligned = std::fabs(out[1] * out[1] + out[5] * out[5] + out[9] * out[9] - 1.0f) < 1e-3f;
        }
    }
    w.calls = g_called.calls;
    return w;
}
void Thrown() {
    const auto kills = [](const Flown& w) { return w.in == 1 && w.knocks == 0 && w.calls == 1 && w.calledAt - w.metAt < 0.06f && w.aligned && w.tipIn > 0.03f && Said("killed by the game's own takedown") == 1; };
    const Flown point = Fly({});
    const std::string line = LastSaid("killed by");
    const bool order = g_called.order == "make player damage end" && g_called.type == 5 && g_called.victim == g_man[0].at && g_called.info.way[2] < -0.5f;
    Flight spun;
    spun.turns = 3.0f, spun.lead = 0.9f, spun.speed = 11.0f;
    const Flown turning = Fly(spun);
    const bool turningOk = kills(turning);
    Flight walker;
    walker.walks = 0.6f, walker.high = 1.2f, walker.after = 1;
    const Flown walks = Fly(walker);
    Report("TH1", "the thrown knife's blade first, straight and turning: in him, his kill the stab's own call within 60 ms, once; it goes where he goes",
           kills(point) && order && turningOk && walks.in == 1 && point.off < 0.02f && walks.off < 0.03f && point.stays > 1.5f && point.falls.empty(),
           "point first %d (%.0f ms after, the point %.1f cm in, off his own way %.1f mm, %.1f s in him%s), turning %d, a man who walks %.1f mm; \"%s\"", kills(point),
           (point.calledAt - point.metAt) * 1000.0f, point.tipIn * 100.0f, point.off * 1000.0f, point.stays, point.falls.c_str(), turningOk, walks.off * 1000.0f, line.c_str());
    Flight handle;
    handle.lead = 3.14159f;
    const Flown byHandle = Fly(handle);
    const bool handleOk = byHandle.in == 0 && byHandle.knocks == 1 && byHandle.calls == 0 && byHandle.aligned && Said("its handle came first") == 1;
    Flight slow;
    slow.speed = 1.6f;
    const Flown slowly = Fly(slow);
    const bool slowOk = slowly.in == 0 && slowly.knocks == 1 && slowly.calls == 0 && Said("too slow to go in") == 1;
    Flight wide;
    wide.high = 2.6f;
    const Flown over = Fly(wide);
    const bool overOk = over.in == 0 && over.knocks == 0 && over.calls == 0;
    Flight wall;
    wall.wall = true;
    const Flown behind = Fly(wall);
    const bool wallOk = behind.in == 0 && behind.calls == 0 && Said("a wall is between") == 1;
    Report("TH2", "handle first, too slow, over his head, a wall before him: he lives", handleOk && slowOk && overOk && wallOk,
           "handle %d, slow %d, over %d, wall %d", handleOk, slowOk, overOk, wallOk);
    const Flown mate = Fly({}, [] { Put(g_man[0].at + 0xA4, 1); });
    const bool friendOk = mate.in == 0 && mate.knocks == 1 && mate.calls == 0 && Said("a friend's") >= 1;
    const Flown kept = Fly({}, [] { Put(g_man[0].state + stabkill::kStateImmortalAt, static_cast<uint8_t>(1)); });
    const bool keptOk = kept.in == 0 && kept.knocks == 1 && kept.calls == 0;
    const std::string keptLine = LastSaid("it knocks against him");
    const Flown off = Fly({}, [] {
        const char* const no[] = {"knifestab 0"};
        Words(no, 1);
    });
    const bool offOk = off.in == 0 && off.knocks == 1 && off.calls == 0;
    Report("TH3", "a friend, a man the mission keeps, \"knifestab 0\": it knocks and nothing of the game's is called", friendOk && keptOk && offOk,
           "friend %d, kept %d, off %d; \"%s\"", friendOk, keptOk, offOk, keptLine.c_str());
    Flight still;
    still.after = 1;
    const Flown frozen = Fly(still);
    still.after = 2;
    const Flown gone = Fly(still);
    still.after = 3;
    const Flown lives = Fly(still);
    g_undying = false;
    still.after = 0;
    still.drawn = false;
    const Flown posed = Fly(still);
    Flight dead;
    dead.ticks = [] { return false; };
    const Flown silent = Fly(dead);
    const bool fallsOk = frozen.in == 1 && frozen.falls.find("stand still") != std::string::npos && frozen.stays < 0.6f && gone.in == 1 &&
                         gone.falls.find("aren't to be read") != std::string::npos && lives.in == 1 && lives.falls.find("didn't die") != std::string::npos &&
                         posed.in == 1 && posed.calls == 1 && !posed.falls.empty() && silent.calls == 0 && !(silent.in == 1 && silent.falls.empty());
    Report("TH4", "dead and his joints standing still, not to be read, he lives on, never read, the server's thread silent: it falls out of him, never left in the air", fallsOk,
           "still \"%s\" (%.2f s), gone \"%s\", lives \"%s\", posed \"%s\", silent in %d knocks %d \"%s\"", frozen.falls.c_str(), frozen.stays, gone.falls.c_str(), lives.falls.c_str(),
           posed.falls.c_str(), silent.in, silent.knocks, silent.falls.c_str());
    // A frame of it against three men a step away.
    Fresh("knifestab 1");
    double us = 1e9;
    for (int k = 0; k < 3; ++k) {
        Man m;
        m.faced = true, m.forward[2] = 1.0f, m.at[0] = 0.9f + 0.1f * k;
        Joints j;
        knifestab::Posed(m, 0.0f, j);
        Place(g_man[k], m, j);
    }
    float a[12] = {1, 0, 0, 0, 0, 1, 0, 1.2f, 0, 0, 1, 0}, b[12], out[12];
    std::memcpy(b, a, sizeof(b));
    b[11] = 0.12f;
    const float from[3] = {0, 1.2f, 3.0f};
    int hits = 0;
    for (int run = 0; run < 40; ++run) {
        const auto start = std::chrono::steady_clock::now();
        for (int k = 0; k < 50; ++k)
            g_now += 14, hits += stabkillrun::ThrownStep(a, b, 0.014f, from, knifefree::Face{}, g_now, out).what != 0;
        us = std::fmin(us, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count() / 50);
    }
    Report("TH5", "a frame of its flight past three men: under 150 us", us < 150.0 && hits == 0, "%.1f us", us);
}

void Time() {
    knifestrike::State s;
    const auto best = [&](const char* word, float menAt, bool still) {
        Fresh(word);
        for (int k = 0; k < 3; ++k) {
            Man m;
            m.faced = true, m.forward[2] = 1.0f, m.at[0] = menAt + 0.7f * k;
            Joints j;
            knifestab::Posed(m, 0.0f, j);
            Place(g_man[k], m, j);
        }
        double us = 1e9;
        int i = 0;
        for (int run = 0; run < 40; ++run) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int k = 0; k < 144; ++k, ++i) {
                g_now = 9000000 + static_cast<ULONGLONG>(run) * 100000 + static_cast<ULONGLONG>(k) * 14;
                if (k % 2 == 0)
                    stabkillrun::GameTick(g_own.at);
                knifestrike::In in;
                in.nowMs = g_now, in.hand = 1, in.seen = in.placed = true, in.speed = 0.5f;
                const float x = still ? 0.0f : 0.05f * std::sin(0.1f * k);
                const float g[3] = {x, 1.2f, 0.55f}, t[3] = {x, 1.2f, 0.35f}, e[3] = {0, 1.6f, 0.8f};
                std::memcpy(in.guard, g, 12), std::memcpy(in.tip, t, 12), std::memcpy(in.eye, e, 12);
                ++g_castAge;
                stabkillrun::Step(s, in, knifestrike::Out{});
            }
            us = std::fmin(us, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 144);
        }
        return us;
    };
    const double alone = best("knifestab 1", 30.0f, false), near3 = best("knifestab 1", 0.0f, false), off = best("knifestab 0", 0.0f, false);
    Report("T", "a frame with the knife in the hand: nobody within 4 m under 30 us; 3 men at the blade under 150 us; off next to nothing", alone < 30.0 && near3 < 150.0 && off < 2.0,
           "%.2f us, %.2f us, %.2f us", alone, near3, off);
}

}  // namespace

int main() {
    gamebuild::Set(gamebuild::kOriginal);
    g_arena = static_cast<uint8_t*>(VirtualAlloc(nullptr, kArena, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    g_base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_arena));
    Build();
    Who();
    BonesRead();
    BonesDrawn();
    Contacts();
    Walls();
    Holds();
    Runtime();
    WhereDrawn();
    Code();
    Source();
    Thrown();
    Left();
    Time();
    std::printf("\nstabkilltest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
