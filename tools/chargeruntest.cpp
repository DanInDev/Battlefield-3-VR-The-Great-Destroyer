// src/charges.cpp itself run without the game: its own code compiled here over a game made up below (the slots and the claymore's firing data in this
// program's memory, a floor at 0 that answers every cast, a clock of 72 Hz), hands and frames as hands.cpp and xr_runtime.cpp call it.
//   A  a gun up, its key: the hands held on the gun from the key till the gun's drawn again, the Fire kept from the game, nothing given meanwhile
//   B  the head turned while the key raises it: the shot still starts at the place
//   C  a grenade throw under way: refused, nothing pressed
//   D  the word off with one in the hand: out of it, its fingers with it, within two frames
//   E  the C4 and its clacker: the lever by the trigger, its own fingers over the first
//   F  the claymore whacked down (src/whackrun.cpp with it): there in that very frame, the game's shot onto the spot, the next at once, two in the time of
//      one, the copy's going as the game's own is found and seen, one let go of higher up falling, the first way with "whackdown 0"; a load's worlds, a floor
//      far under his, a shot that can't be steered, the one in the hand pushed at a wall
#include <windows.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/chargeposes.h"
#include "../src/charges.h"

namespace fake {
unsigned long long g_us = 5'000'000;  // the clock
inline ULONGLONG Ticks() { return g_us / 1000; }
inline BOOL Counter(LARGE_INTEGER* t) { return t->QuadPart = static_cast<LONGLONG>(g_us), TRUE; }
inline BOOL Frequency(LARGE_INTEGER* t) { return t->QuadPart = 1'000'000, TRUE; }
}  // namespace fake
#define GetTickCount64 fake::Ticks
#define QueryPerformanceCounter fake::Counter
#define QueryPerformanceFrequency fake::Frequency
#include "../src/charges.cpp"
#include "../src/whackrun.cpp"

namespace fake {
std::vector<std::string> g_log;
alignas(16) uint8_t g_firing[2][256], g_data[2][64], g_state[2][512];
struct Game {
    int raw = 0;                      // the slot up
    int chargeSlot[2] = {4, -1};
    bool raises = false;              // its key only raises it (else places at once)
    int pressed = -1, back = -1;      // slots whose key was pressed, waiting
    unsigned long long pressedAt = 0;
    int keys = 0, backs = 0, hidden = 0;
    int gunAgo = 0;                   // frames since the gun was drawn
    float yaw = 0.0f, pitch = 0.0f;
    bool throwing = false;
    unsigned long long hiddenTill = 0;
    int hiddenSlot = -1;
    float shot[9] = {};               // its data as the game's shot read it: start, speed, direction
    uint8_t camera = 9, visual = 9;   // ... and its two camera bytes
    float shotYaw = 0.0f, shotPitch = 0.0f;
    int placed = 0;
} g;
const float kEye[3] = {0.0f, 1.25f, 0.0f};
int& Count(int item) { return *reinterpret_cast<int*>(g_state[item] + grenade::data::kCountLoaded); }
void Reset() {
    g = Game{};
    for (int i = 0; i < 2; ++i) {
        std::memset(g_firing[i], 0, sizeof(g_firing[i])), std::memset(g_data[i], 0, sizeof(g_data[i])), std::memset(g_state[i], 0, sizeof(g_state[i]));
        const uint32_t vtable = static_cast<uint32_t>(static_cast<uintptr_t>(grenade::data::kFiringVtable));
        std::memcpy(g_firing[i], &vtable, 4);
        const float ahead[3] = {0, 0, 1}, speed[3] = {0, -2, 1}, delay = 0.25f;
        std::memcpy(g_firing[i] + grenade::data::kDirection, ahead, 12), std::memcpy(g_firing[i] + grenade::data::kSpeed, speed, 12);
        std::memcpy(g_firing[i] + grenade::data::kSpawnDelay, &delay, 4);
        g_firing[i][grenade::data::kToCamera] = g_firing[i][grenade::data::kVisualAtBone] = 1;
        const uint32_t projectile = 0x5550000u + static_cast<uint32_t>(i);
        std::memcpy(g_firing[i] + grenade::data::kProjectile, &projectile, 4);
        const uint32_t data = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_data[i])), firing = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_firing[i]));
        std::memcpy(g_state[i] + grenade::data::kStateData, &data, 4), std::memcpy(g_data[i] + grenade::data::kPrimaryFire, &firing, 4);
        Count(i) = 2;
    }
}
int ItemIn(int slot) { return slot >= 0 && slot == g.chargeSlot[0] ? 0 : slot >= 0 && slot == g.chargeSlot[1] ? 1 : -1; }
// One frame of the game: its keys answered, its shot.
void Step(bool fire) {
    g_us += 13889;
    const auto shoot = [](int item) {
        --Count(item), ++g.placed;
        std::memcpy(g.shot, g_firing[item] + grenade::data::kStart, 12), std::memcpy(g.shot + 3, g_firing[item] + grenade::data::kSpeed, 12);
        std::memcpy(g.shot + 6, g_firing[item] + grenade::data::kDirection, 12);
        g.camera = g_firing[item][grenade::data::kToCamera], g.visual = g_firing[item][grenade::data::kVisualAtBone];
        g.shotPitch = g.pitch;
        g.shotYaw = g.yaw;
    };
    const float since = static_cast<float>(g_us - g.pressedAt) * 1e-6f;
    if (g.pressed >= 0 && since > 0.1f)
        g.raw = g.pressed;
    if (g.pressed >= 0 && ItemIn(g.pressed) >= 0 && !g.raises && since > 0.45f)
        shoot(ItemIn(g.pressed)), g.raw = 0, g.pressed = -1;
    else if (g.pressed >= 0 && (g.raises || ItemIn(g.pressed) < 0) && since > 0.1f)
        g.pressed = -1;
    static bool s_was = false;
    if (fire && !s_was && ItemIn(g.raw) >= 0)
        shoot(ItemIn(g.raw));
    s_was = fire;
    static unsigned long long s_gunAt = 0;  // (the gun drawn again 0.25 s after its slot is back)
    if (g.raw != 0)
        s_gunAt = g_us + 250'000;
    g.gunAgo = g.raw == 0 && g_us >= s_gunAt ? 0 : g.gunAgo + 1;
}
}  // namespace fake

namespace logx {
void Write(const char* fmt, ...) {
    char t[1024];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(t, sizeof(t), fmt, a);
    va_end(a);
    fake::g_log.push_back(t);
}
}  // namespace logx
namespace ammo {
int GameSlotRaw() { return fake::g.raw; }
void HideGameSlot(int slot, unsigned ms) { fake::g.hiddenSlot = slot, fake::g.hiddenTill = fake::Ticks() + ms; }
bool SlotCarried(int slot) { return slot == 0 || (fake::ItemIn(slot) >= 0 && fake::Count(fake::ItemIn(slot)) >= 0); }
const char* NameInSlot(int slot) { return fake::ItemIn(slot) >= 0 ? charge::kKind[fake::ItemIn(slot)].blueprint : "Weapons/M416/M416"; }
uintptr_t SlotFiringRead(int slot) { return fake::ItemIn(slot) >= 0 ? reinterpret_cast<uintptr_t>(fake::g_state[fake::ItemIn(slot)]) : 0; }
}  // namespace ammo
namespace camera {
bool GameWeaponAngles(float& yaw, float& pitch) { return yaw = fake::g.yaw, pitch = fake::g.pitch, true; }
}  // namespace camera
namespace grenades {
bool ThrowUnderway() { return fake::g.throwing; }
}  // namespace grenades
namespace ground {
std::vector<SweepHit> g_hits;
float g_floor = 0.0f, g_wall = 99.0f;  // the floor's height; a wall across the way ahead (z), 1 m high from the floor
uint32_t Sweep(const float* from, const float* to, uint32_t) {
    SweepHit h;
    if (from[1] > g_floor && to[1] < g_floor)
        h.hit = true, h.along = (from[1] - g_floor) / (from[1] - to[1]), h.normal[1] = 1.0f, h.physics = 17;
    if (from[2] < g_wall && to[2] > g_wall)
        if (const float s = (g_wall - from[2]) / (to[2] - from[2]); (!h.hit || s < h.along) && from[1] + (to[1] - from[1]) * s < g_floor + 1.0f)
            h.hit = true, h.along = s, h.normal[1] = 0.0f, h.normal[2] = -1.0f;
    if (h.hit) {
        for (int i = 0; i < 3; ++i)
            h.point[i] = from[i] + (to[i] - from[i]) * h.along;
    }
    g_hits.push_back(h);
    return static_cast<uint32_t>(g_hits.size());
}
int SweepBack(uint32_t serial, SweepHit& out) { return out = g_hits[serial - 1], 1; }
}  // namespace ground
namespace input {
bool M320ShotUnderway() { return false; }
unsigned long long GameReloadSince() { return ~0ull; }
int g_buzzes = 0;
void Buzz(int, float, float, float) { ++g_buzzes; }
bool ChargeKey(int slot) {
    fake::g.pressed = slot, fake::g.pressedAt = fake::g_us;
    ++(slot == 0 ? fake::g.backs : fake::g.keys);
    return true;
}
bool StandInOn() { return false; }
}  // namespace input
namespace skin {
int GunDrawnFramesAgo() { return fake::g.gunAgo; }
bool GameShotEye(float* out) { return std::memcpy(out, fake::kEye, 12), true; }
bool DimaArmsLately() { return false; }
}  // namespace skin
namespace sounds {
int g_knocks = 0;
void Play(const char*, float) {}
void PlayAt(const char* name, float, float, float, bool) { g_knocks += std::strncmp(name, "land_tarmac_v", 13) == 0; }
}  // namespace sounds
namespace tutorialrun {
void NoteCharges(int, int, int, bool) {}  // (the tip for the right chest: tutorial_run.cpp's own)
}  // namespace tutorialrun

namespace {

int g_ran = 0, g_failed = 0;
void Say(const char* id, const char* what, bool ok, const char* f = "", double a = 0, double b = 0) {
    char t[160];
    std::snprintf(t, sizeof(t), f, a, b);
    ++g_ran, g_failed += !ok;
    std::printf("%s %-3s %s%s%s\n", ok ? "PASS" : "FAIL", id, what, *t ? ": " : "", t);
}
// The player: his right hand, the trigger and the words, a frame at a time in the mod's order (hands, then the frame).
struct Player {
    charges::HandsIn in;
    charges::HandsOut out;
    int item = 0;
    float lift[3][3] = {};  // what hands.cpp's lift is after the claymore's own (the head at the room's middle)
    bool fired = false;    // the game's Fire reached the game while a charge was up, but for the placing's tap
    bool shown = false;    // the game's slot not hidden from the hands in a frame of a view hold
    Player() {
        fake::Reset();
        in.dt = 1.0f / 72.0f, in.awake = in.body = in.world = true;
        in.neck[1] = 1.2f;
        grenadedraw::Identity(in.roomToArms);
        for (auto& h : in.hand) {
            grenadedraw::Identity(h.grip), grenadedraw::Identity(h.glove);
            h.tracked = h.read = h.own = h.empty = true;
        }
        Put(0, -0.3f, 0.8f, -0.4f), Put(1, 0.3f, 0.8f, -0.4f);
    }
    // That hand there, what's held upright in it at the same place.
    void Put(int side, float x, float y, float z) {
        charges::HandIn& h = in.hand[side];
        float body[12], back[12];
        grenadedraw::Identity(body);
        h.grip[3] = body[3] = x, h.grip[7] = body[7] = y, h.grip[11] = body[11] = z;
        grenadedraw::Invert(chargeposes::kOn[item][side][0], back);
        grenadedraw::Compose(body, back, h.glove);
    }
    void Words(const char* a, const char* b = "") {
        charges::BeginWords(), charges::ReadWord(a), charges::ReadWord(b), charges::EndWords();
    }
    void Run(int n) {
        for (int i = 0; i < n; ++i) {
            const bool tap = charges::Tap(), down = charges::FireNow(in.hand[1].trigger > 0.5f);
            fired = fired || (down && !tap && fake::ItemIn(fake::g.raw) >= 0);
            fake::Step(down);
            if (charges::Any() || charges::Holding(0) || charges::Holding(1))  // (hands.cpp ChargeHands' own gate)
                charges::Hands(in, out);
            float fromHead[12];
            grenadedraw::Identity(fromHead);
            charges::HoldOut(fromHead, lift, false);
            charges::OnFrame();
            shown = shown || (charges::ViewHands() && !(fake::g.hiddenSlot == fake::g.chargeSlot[item] && fake::Ticks() < fake::g.hiddenTill));
        }
    }
    void Take() { Put(1, 0.08f, 1.02f, -0.12f), in.hand[1].squeeze = 0.9f, Run(3); }
};
bool Same(const uint8_t* a, const std::vector<uint8_t>& b) { return std::memcmp(a, b.data(), b.size()) == 0; }

// Where the game's own mine is fixed on the floor by the shot it read: its ray from the start along its way (charges.md, section 8).
void Landed(float at[3], float way[3]) {
    grenade::Basis b;
    float start[3];
    grenade::ShotBasis(fake::g.shotYaw, fake::g.shotPitch, b), grenade::FromShot(b, fake::g.shot, start), grenade::FromShot(b, fake::g.shot + 6, way);
    for (int i = 0; i < 3; ++i)
        start[i] = fake::kEye[i] + (fake::g.camera ? 0.0f : start[i]);
    const float s = way[1] < 0.0f ? start[1] / -way[1] : 99.0f;
    for (int i = 0; i < 3; ++i)
        at[i] = start[i] + way[i] * s;
}

void ByKey(bool raises) {
    Player p;
    fake::g.raises = raises;
    const std::vector<uint8_t> before(fake::g_firing[0], fake::g_firing[0] + 256);
    p.Words("heldclaymore 1"), p.Run(5), p.Take();
    const bool taken = charges::Holding(1);
    p.Put(1, 0.2f, 0.35f, -0.6f), p.Run(5);
    const bool shut = !charges::ViewHands();
    p.in.hand[1].trigger = 1.0f, p.Run(1);
    const bool held = charges::ViewHands() && fake::g.keys == 1;
    // (The trigger held on all through it, the head turning: the game's Fire never with it, the shot still at the place.)
    int gap = 0, frames = 1, given = 0;
    for (; frames < 400 && charges::ViewHands(); ++frames) {
        fake::g.yaw = 0.9f * std::sin(static_cast<float>(frames) * 0.05f), fake::g.pitch = -0.3f;
        p.Run(1);
        gap += !charges::ViewHands() && fake::g.gunAgo > 0;
        given += charges::Holding(0) || charges::Holding(1);
    }
    Say(raises ? "A3" : "A1", raises ? "a gun up, its key only raising it: the hands on the gun from the key till the gun's drawn again" : "a gun up, its key placing it: the hands on the gun from the key till the gun's drawn again",
        taken && shut && held && gap == 0 && frames < 400 && fake::g.raw == 0 && !p.shown, "%.2f s", frames / 72.0);
    Say(raises ? "A4" : "A2", "placed once, the trigger never the game's meanwhile, none given, its data as before", fake::g.placed == 1 && fake::Count(0) == 1 && !p.fired && !given && Same(fake::g_firing[0], before));
    float at[3], way[3];
    Landed(at, way);
    const float off = std::hypot(at[0] - 0.2f, at[1], at[2] + 0.6f);
    Say(raises ? "B2" : "B1", "the head turned meanwhile: the shot starts at the place all the same", off < 0.05f, "%.3f m off, the head at %.2f rad", off, fake::g.shotYaw);
    p.in.hand[1].trigger = 0.0f, p.Run(100);
    Say(raises ? "A6" : "A5", "over: nothing held on to", !charges::ViewHands() && !charges::Holding(0) && !charges::Holding(1) && charges::GripShare(1) == 0.0f && charges::FireNow(true));
}
void Refused() {
    Player p;
    p.Words("heldclaymore 1"), p.Run(5), p.Take(), p.Put(1, 0.2f, 0.35f, -0.6f), p.Run(5);
    fake::g.throwing = true;
    p.in.hand[1].trigger = 1.0f, p.Run(20);
    Say("C1", "a grenade throw under way: not placed, no key, it stays in the hand", fake::g.keys == 0 && fake::g.placed == 0 && !charges::ViewHands() && charges::Holding(1) && fake::Count(0) == 2);
    charge::Empty(g_state);
}
void WordOff() {
    Player p;
    p.Words("heldclaymore 1"), p.Run(5), p.Take(), p.Run(5);
    const float share = charges::GripShare(1);
    p.Words("heldclaymore 0"), p.Run(2);
    charges::Drawn d;
    charges::DrawNow(d);
    Say("D1", "the word off with one in the hand: out of it, the hand its own again in two frames", share == 1.0f && charges::GripShare(1) == 0.0f && !charges::Holding(1) && !d.any, "%.2f, then %.2f", share, charges::GripShare(1));
}
void Clacker() {
    Player p;
    p.item = 1;
    fake::g.chargeSlot[0] = -1, fake::g.chargeSlot[1] = 4;
    p.Words("heldc4 1"), p.Run(5), p.Take(), p.Put(1, 0.2f, 0.35f, -0.6f), p.Run(5);
    charges::Drawn d;
    charges::DrawNow(d);
    const bool block = d.any && !d.clacker && d.item == charge::kC4 && std::memcmp(d.hold, chargeposes::kOn[chargeposes::kC4][1][0], 48) == 0;
    p.in.hand[1].trigger = 1.0f, p.Run(3), p.in.hand[1].trigger = 0.0f, p.Run(200);
    Say("E0", "the C4's shot as it was before the claymore's: its camera bytes let be, its way the aim", fake::g.placed == 1 && fake::g.camera == 1 && fake::g.visual == 1 && fake::g.shot[8] == 1.0f);
    charges::DrawNow(d);
    const bool rest = d.any && d.clacker && d.hand == 1 && std::memcmp(d.part, chargeposes::kPart[0], sizeof(d.part)) == 0;
    p.in.hand[1].trigger = 0.3f, p.Run(1);
    charges::DrawNow(d);
    float table[23][12], whole = 0.0f, lever = 0.0f, det = 0.0f;
    const bool fingers = charges::GripTable(1, false, table, whole) && std::memcmp(table, chargeposes::kFingers[chargeposes::kClacker][1][0], sizeof(table)) == 0 &&
                         charges::GripTable(1, true, table, lever) && std::memcmp(table, chargeposes::kClackerIn[1][0], sizeof(table)) == 0;
    // (Its lever's bone, the colour draw's 3, half as far turned as squeezed.)
    const auto apart = [](const float* a, const float* b) {
        float t = 0.0f;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                t += a[i * 4 + j] * b[i * 4 + j];
        return std::acos(std::min(1.0f, (t - 1.0f) * 0.5f)) * 57.29578f;
    };
    for (const auto& m : d.part)
        det = std::max(det, std::fabs(grenadedraw::Det3(m) - 1.0f));
    const float to = apart(d.part[3], chargeposes::kPart[0][3]), all = apart(chargeposes::kPart[1][3], chargeposes::kPart[0][3]);
    Say("E1", "the C4 in the hand the game's own way, then its clacker, let be", block && rest);
    Say("E2", "its lever by the trigger, each part still rigid, and the fingers with it", fingers && whole == 1.0f && lever > 0.45f && lever < 0.55f && std::fabs(to / all - lever) < 0.02f && det < 1e-3f, "%.1f of %.1f degrees", to, all);
    p.in.hand[1].trigger = 1.0f, p.Run(3);
    Say("E3", "squeezed: the C4's key, the hands on the gun meanwhile", charges::ViewHands() && fake::g.pressed == 4);
    p.in.hand[1].trigger = 0.0f, p.Run(400);
    Say("E4", "and the gun again after", !charges::ViewHands() && fake::g.raw == 0);
}

// The mall: the game's claymore up, empty hands with it, three carried.
int ClaymoreGear() {
    for (int g = 0; g < emptyhands::kGearCount; ++g)
        if (charge::ItemOf(emptyhands::kGear[g].blueprint) == charge::kClaymore)
            return g;
    return -1;
}
struct Mall : Player {
    int drawn[2] = {};  // the game's own mines' draws a picture, by eye
    Mall(const char* word = "") {
        g_state = {}, g_was = {};
        for (auto& p : g_put)
            p = {};
        g_countWas = -1, g_lookAt = 0;
        ground::g_floor = 0.0f, ground::g_wall = 99.0f;
        fake::g.raw = 4, fake::Count(0) = 3;
        in.awake = false;
        Words("heldclaymore 1", word);
        Put(1, 0.3f, 0.6f, -0.4f), Go(10);
    }
    void Go(int n) {
        for (int i = 0; i < n; ++i) {
            charges::NoteEmptyHands(fake::ItemIn(fake::g.raw) == 0 && fake::Count(0) > 0 ? ClaymoreGear() : -1);
            for (int e = 0; e < 2; ++e)
                whackrun::g_drawn[e] += drawn[e];
            Run(1);
        }
    }
    // The hand down onto the floor at (x, z) from 40 cm up at so many m/s, till it's put down; the frames it took, 0 never.
    int Whack(float x, float z, float speed) {
        const int before = g_lastId;
        for (int k = 0; k < 200; ++k) {
            const float y = 0.5f - speed * static_cast<float>(k) / 72.0f;
            Put(1, x, y > -0.05f ? y : -0.05f, z), Go(1);
            if (g_lastId != before)
                return k + 1;
        }
        return 0;
    }
};
// A made-up server's and client's world with the game's own mines in one list each.
struct Worlds {
    alignas(16) uint32_t world[2][0x240] = {}, list[2][2 * 3] = {}, segment[2][8] = {}, entities[2][4] = {}, entity[2][4][0x50] = {};
    float place[2][4][16] = {};
    int n = 0;
    static uint32_t At(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }
    uint32_t pointer[2] = {};
    Worlds() {
        for (int w = 0; w < 2; ++w) {
            pointer[w] = At(world[w]);
            world[w][0] = 0x700 + static_cast<uint32_t>(w), world[w][0x820 / 4] = At(list[w]), world[w][0x824 / 4] = At(list[w]) + 24;
            list[w][4] = At(segment[w]);
            segment[w][0] = At(entities[w]), segment[w][1] = At(entities[w]) + 16;
            g_world[w].world = At(&pointer[w]), g_world[w].vtable = 0x700u + static_cast<uint32_t>(w);
        }
    }
    void Add(const float at[3], const float way[3]) {
        const float l = std::hypot(way[0], way[2]), m[16] = {way[2] / l, 0, -way[0] / l, 0, 0, 1, 0, 0, way[0] / l, 0, way[2] / l, 0, at[0], at[1], at[2], 0};
        for (int w = 0; w < 2; ++w) {
            std::memcpy(place[w][n], m, 64);
            entities[w][n] = At(entity[w][n]);
            entity[w][n][(w ? minefind::kClientData : minefind::kServerData) / 4] = 0x5550000u;
            entity[w][n][minefind::kTransform / 4] = At(place[w][n]);
            entity[w][n][minefind::kServerAttached / 4] = 1;
            segment[w][7] = static_cast<uint32_t>(n + 1);
        }
        ++n;
    }
    void Remove(int k) {
        for (int w = 0; w < 2; ++w)
            entities[w][k] = entities[w][n - 1], segment[w][7] = static_cast<uint32_t>(n - 1);
        --n;
    }
};

void WhackedDown() {
    Mall p;
    const std::vector<uint8_t> before(fake::g_firing[0], fake::g_firing[0] + 256);
    static Worlds worlds;
    Say("F0", "the game's claymore in the right hand by itself", charges::Holding(1));
    sounds::g_knocks = input::g_buzzes = 0;
    fake::g.yaw = 0.8f, fake::g.pitch = -0.33f;
    const int took = p.Whack(0.2f, -0.6f, 2.0f);
    charges::Drawn d;
    charges::DrawNow(d);
    const float spot[3] = {d.world[0][3] + d.origin[0][0], d.world[0][7] + d.origin[0][1], d.world[0][11] + d.origin[0][2]};
    Say("F1", "whacked down at 2 m/s: in that very frame it stands there, the hand empty, a knock and a buzz", took > 0 && d.placed == 1 && d.hand < 0 && !charges::Holding(1) && sounds::g_knocks == 1 && input::g_buzzes == 1 &&
        std::hypot(spot[0] - 0.2f, spot[2] + 0.6f) < 0.03f && std::fabs(spot[1] - whackdown::kGrowUp) < 0.001f, "%.0f mm across from the hand", std::hypot(spot[0] - 0.2f, spot[2] + 0.6f) * 1000.0f);
    p.Go(40);
    const bool waited = !charges::Holding(1);
    float y = 0.1f;
    int next = 0;
    for (; next < 60 && !charges::Holding(1); ++next)
        p.Put(1, 0.2f, y += 1.0f / 72, -0.6f), p.Go(1);
    float high[12];
    charges::HandIn& hand = p.in.hand[1];
    BodyWorld(hand, 1, charge::kClaymore, high);
    Say("F2", "the next one not while the hand is still at that one; in it as it's lifted clear", waited && charges::Holding(1) && next <= 30 && whackrun::ClearFor(high), "%.2f s, %.0f cm up", next / 72.0, y * 100.0);
    // A second one, before the game has done with the first.
    const int again = p.Whack(-0.3f, -0.5f, 3.0f);
    charges::DrawNow(d);
    const int both = d.placed;
    float at[3], way[3];
    int shots = 0, off = 0, frames = 0;
    const float want[2][2] = {{0.2f, -0.6f}, {-0.3f, -0.5f}};
    static bool s_first = true;
    (void)s_first;
    for (int was = fake::g.placed; frames < 200 && fake::g.placed < 2; ++frames) {
        p.Go(1);
        (void)was;
    }
    Landed(at, way);
    off = std::hypot(at[0] - want[1][0], at[2] - want[1][1]) > 0.05f || std::fabs(at[1]) > 0.001f;
    shots = fake::g.placed;
    Say("F3", "a second 0.3 s after the first: both stand, the game asked for the one after the other", again > 0 && both == 2 && shots == 2 && !off && fake::Count(0) == 1, "%.0f standing, %.2f s", both, frames / 72.0);
    Say("F4", "its shot from the hand, not the eye (both camera bytes off), its way down with the held one's heading", fake::g.camera == 0 && fake::g.visual == 0 && way[1] < -0.9f && way[2] > 0.2f && std::fabs(way[0]) < 0.02f, "(%.2f, %.2f)", way[1], way[2]);
    p.Go(60);
    Say("F5", "its data as before after", Same(fake::g_firing[0], before));
    // The game's own: found, but not seen; seen in one eye; in both.
    charges::DrawNow(d);
    const bool stay = d.placed == 2;
    const float a[3] = {0.2f, 0.0f, -0.6f}, b[3] = {-0.3f, 0.0f, -0.5f};
    worlds.Add(a, way), worlds.Add(b, way);
    p.drawn[0] = 2, p.Go(100);
    charges::DrawNow(d);
    const bool oneEye = d.placed == 2;
    p.drawn[1] = 2, p.Go(3);
    charges::DrawNow(d);
    Say("F6", "the copies stay till the game's own are found and seen in both eyes, then go", stay && oneEye && d.placed == 0);
    worlds.Remove(0), p.Go(120);
    int left = 0;
    for (const auto& q : g_put)
        left += q.stage != whackdown::Stage::kFree;
    Say("F7", "one gone off: forgotten, the other kept", left == 1, "%.0f", left);
}
// A load: the worlds' pointers null for seconds, then the next level's. gap: whether there is one; seen: the first one's own found and handed over before.
int Loaded(bool gap, bool found, bool handed, int again) {
    Mall p;
    static Worlds here, next;
    here.n = 0, here.segment[0][7] = here.segment[1][7] = 0;
    for (int w = 0; w < 2; ++w)
        here.pointer[w] = Worlds::At(here.world[w]), g_world[w].world = Worlds::At(&here.pointer[w]);
    p.Whack(0.2f, -0.6f, 2.0f), p.Go(60);
    const float at[3] = {0.2f, 0, -0.6f}, way[3] = {0, -0.9f, 0.3f};
    if (found)
        here.Add(at, way);
    p.drawn[0] = p.drawn[1] = handed ? 1 : 0;
    p.Go(100);
    p.drawn[0] = p.drawn[1] = 0;
    if (gap)
        here.pointer[0] = here.pointer[1] = 0, p.Go(100);
    for (int w = 0; w < 2; ++w)
        here.pointer[w] = Worlds::At(next.world[w]);
    fake::Count(0) = again, p.Go(200);
    charges::Drawn d;
    charges::DrawNow(d);
    int kept = 0;
    for (const auto& q : g_put)
        kept += q.stage != whackdown::Stage::kFree;
    return d.placed + kept;
}
void Loads() {
    int left = 0;
    for (const bool gap : {true, false})
        for (const int again : {2, 3})
            left += Loaded(gap, false, false, again) + Loaded(gap, true, false, again) + Loaded(gap, true, true, again);
    Say("F12", "a level's load with its gap or without: none of the mod's copies in the next, nor anything of them", left == 0, "%.0f left", left);
}
// What the look for one costs while it isn't found: two worlds of 6000 entities with none of the claymore's.
void Cost() {
    Mall p;
    static Worlds none;
    static std::vector<uint32_t> bodies(6000 * 0x50), all[2];
    for (int w = 0; w < 2; ++w) {
        for (int i = 0; i < 6000; ++i)
            all[w].push_back(Worlds::At(&bodies[static_cast<size_t>((i * 2971) % 6000) * 0x50]));
        none.segment[w][0] = Worlds::At(all[w].data()), none.segment[w][1] = none.segment[w][0] + 6000 * 4, none.segment[w][7] = 6000;
        g_world[w].world = Worlds::At(&none.pointer[w]);
    }
    p.Whack(0.2f, -0.6f, 2.0f), p.Go(5);
    std::vector<double> ms;
    for (int k = 0; k < 150; ++k) {
        const auto from = std::chrono::steady_clock::now();
        whackrun::Frame(1.0f / 72, 0x5550000u, 2);
        ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
    }
    std::sort(ms.begin(), ms.end());
    p.Go(300);  // (3 s after its count went down: looked for no more, the copy still there)
    const int at = g_find[0].entities;
    p.Go(10);
    charges::Drawn d;
    charges::DrawNow(d);
    Say("F18", "looked for among 6000 entities a world and not there: cheap, given up after 3 s, the copy stays", ms[75] < 0.2 && g_find[0].entities == at && d.placed == 1, "%.3f ms a frame, half of them under", ms[75]);
}
void OverALedge() {
    // He stands on a landing, its floor 1.35 m further down than his feet: 2.6 m and more from the eye.
    Mall p;
    ground::g_floor = -1.35f;
    p.Go(5), p.in.hand[1].squeeze = 0.9f, p.Go(5), p.Put(1, 0.3f, 0.25f, -0.6f), p.Go(10), p.in.hand[1].squeeze = 0.0f;
    charges::Drawn d;
    int gone = 0;
    for (int k = 0; k < 100; ++k)
        p.Go(1), charges::DrawNow(d), gone += k > 5 && d.placed != 1;
    float at[3], way[3];
    Landed(at, way);
    for (int i = 0; i < 3; ++i)
        at[i] += way[i] * (1.35f / -way[1]);
    Say("F13", "let go of 1.5 m over a floor below his: it falls and stands there, the game's own on that very spot", gone == 0 && fake::g.placed == 1 && fake::g.camera == 0 && std::hypot(at[0] - 0.3f, at[2] + 0.6f) < 0.03f,
        "%.0f pictures without it, %.0f mm off", gone, std::hypot(at[0] - 0.3f, at[2] + 0.6f) * 1000.0f);
    // Its data not found: nothing shown, nothing asked, still in the hand; found again: put down.
    Mall q;
    const uint32_t bad = 0;
    uint32_t good;
    std::memcpy(&good, fake::g_firing[0], 4), std::memcpy(fake::g_firing[0], &bad, 4);
    sounds::g_knocks = 0;
    const int id = g_lastId;
    q.Whack(0.2f, -0.6f, 2.0f);
    const bool stays = g_lastId == id && charges::Holding(1) && !sounds::g_knocks && fake::g.placed == 0;
    std::memcpy(fake::g_firing[0], &good, 4), q.Go(5);
    Say("F14", "the game's shot not to be steered: no copy, no knock, it stays in the hand; then whacked down as ever", stays && q.Whack(0.2f, -0.6f, 2.0f) > 0 && !charges::Holding(1));
}
// The claymore in the hand pushed at a wall and into the floor: how far it's in them as drawn, how far off.
void PushedAtThings() {
    Mall p;
    ground::g_wall = -0.2f;
    const charge::Kind& kind = charge::kKind[charge::kClaymore];
    float in = 0, off = 0, jump = 0, last[3] = {};
    const auto drawn = [&](const whackdown::Plane& plane, float raw) {
        float body[12];
        BodyWorld(p.in.hand[1], 1, charge::kClaymore, body);
        const float was = whackdown::GapTo(kind, body, plane);
        for (int i = 0; i < 3; ++i)
            body[i * 4 + 3] += p.lift[2][i];
        const float gap = whackdown::GapTo(kind, body, plane);
        in = std::fmin(in, gap);
        if (was < raw)
            off = std::fmax(off, gap);
        for (int i = 0; i < 3; ++i)
            jump = std::fmax(jump, std::fabs(body[i * 4 + 3] - last[i])), last[i] = body[i * 4 + 3];
    };
    whackdown::Plane wall;
    wall.normal[1] = 0.0f, wall.normal[2] = -1.0f, wall.point[2] = -0.2f;
    float z = -0.5f;
    for (const float speed : {0.03f, 0.15f, 1.0f, 3.0f}) {
        for (z = -0.5f; z < 0.3f; z += speed / 72)
            p.Put(1, 0.3f, 0.6f, z), p.Go(1), drawn(wall, -0.01f);
        p.Go(100), drawn(wall, -0.01f);          // (held there)
        for (; z > -0.5f; z -= 1.5f / 72)
            p.Put(1, 0.3f, 0.6f, z), p.Go(1), drawn(wall, -0.01f);
    }
    Say("F15", "pushed 50 cm into a wall at 3 cm to 3 m a second, held there, pulled back: on it as drawn, never in it, never off", in > -0.0005f && off < 0.0005f && charges::Holding(1), "%.1f mm in, %.1f off", -in * 1000, off * 1000);
    // Along it and up over its top: let go of there, eased.
    for (z = -0.5f; z < 0.0f; z += 0.5f / 72)
        p.Put(1, 0.3f, 0.6f, z), p.Go(1), drawn(wall, -0.01f);
    float y = 0.6f;
    jump = 0;
    for (; y < 1.4f; y += 0.5f / 72)
        p.Put(1, 0.3f, y, z), p.Go(1), drawn(wall, 1.0f);
    const float left = std::fabs(p.lift[2][2]);
    Say("F16", "slid up over the wall's top: with the hand again within a few pictures, no jump past 10 cm", left < 0.001f && jump < 0.1f, "%.0f cm a picture at the most", jump * 100);
    p.Words("heldclaymore 1", "chargesolid 0"), p.Go(3);
    for (z = -0.5f; z < 0.0f; z += 0.5f / 72)
        p.Put(1, 0.3f, 0.6f, z), p.Go(1);
    Say("F17", "\"chargesolid 0\": the hand's lift let be", p.lift[2][0] == 0.0f && p.lift[2][1] == 0.0f && p.lift[2][2] == 0.0f);
}
void TheLast() {
    Mall p;
    fake::Count(0) = 1, fake::g.gunAgo = 300, p.Go(5);
    p.Whack(0.2f, -0.6f, 2.0f);
    int k = 0;
    for (; k < 60 && fake::g.placed == 0; ++k)
        p.Go(1);
    p.Go(1);
    const bool gone = charges::LastGone() && !charges::Holding(1);
    p.Go(20);
    const bool on = charges::LastGone();
    fake::g.raw = 0;
    int back = 0;
    for (; back < 200 && charges::LastGone(); ++back)
        p.Go(1);
    charges::Drawn d;
    charges::DrawNow(d);
    Say("F11", "the last one: the hands empty and his own till his gun is drawn, its copy still there after", gone && on && back < 30 && d.placed == 1, "%.2f s", back / 72.0);
}
void LetGoHigher() {
    Mall p;
    p.Go(5), p.in.hand[1].squeeze = 0.9f, p.Go(5);
    p.Put(1, 0.3f, 0.9f, -0.5f), p.Go(10);
    p.in.hand[1].squeeze = 0.0f;
    sounds::g_knocks = 0;
    int k = 0;
    charges::Drawn d;
    for (; k < 10 && charges::Holding(1); ++k)
        p.Go(1);
    charges::DrawNow(d);
    const float from = d.world[0][7] + d.origin[0][1];
    const bool falls = d.placed == 1 && from > 0.7f && sounds::g_knocks == 0 && fake::g.placed == 0;
    int land = 0, placedAt = 0;
    float y = from, last = from;
    bool down = true;
    for (; land < 100 && !sounds::g_knocks; ++land) {
        p.Go(1), charges::DrawNow(d);
        y = d.world[0][7] + d.origin[0][1];
        down = down && y <= last + 1e-4f, last = y;
        if (!placedAt && fake::g.placed)
            placedAt = land;
    }
    for (int i = 0; i < 20 && !placedAt; ++i)
        p.Go(1), placedAt = fake::g.placed ? land + i : 0;
    Say("F8", "let go of 80 cm up: it falls, knocks and stands", falls && down && land > 20 && land < 40 && std::fabs(y - whackdown::kGrowUp) < 0.03f, "%.2f s, then %.3f m", land / 72.0, y);
    Say("F9", "the game's own asked for as it lands", placedAt >= land - 9 && placedAt <= land + 6 && placedAt > 0, "%.0f frames, the landing at %.0f", placedAt, land);
}
void FirstWay() {
    Mall p("whackdown 0");
    const int took = p.Whack(0.2f, -0.6f, 2.0f);
    p.Put(1, 0.2f, 0.14f, -0.6f), p.in.hand[1].squeeze = 0.9f, p.Go(5), p.in.hand[1].squeeze = 0.0f, p.Go(20);
    Say("F10", "\"whackdown 0\": no whack; let go of at the floor the first way, the start 5 cm over it, the way along the aim, the camera bytes let be",
        took == 0 && fake::g.placed == 1 && fake::g.camera == 1 && fake::g.visual == 1 && fake::g.shot[8] == 1.0f && std::fabs(fake::g.shot[1] + fake::kEye[1] - charge::kLift) < 0.01f);
}

}  // namespace

int main() {
    ByKey(false), ByKey(true), Refused(), WordOff(), Clacker(), WhackedDown(), Loads(), Cost(), OverALedge(), PushedAtThings(), TheLast(), LetGoHigher(), FirstWay();
    if (g_failed)
        for (const std::string& l : fake::g_log)
            std::printf("  log: %s\n", l.c_str());
    std::printf("%d checks, %d failed\n", g_ran, g_failed);
    return g_failed ? 1 : 0;
}
