// The marks on the tank's map (src/cabinmen.h, src/cabinmap.cpp): lists laid out as the game's in this program's own memory, read by the mod's own guarded reads.
//   P  the game's code the reading rests on, in both builds (build\bf3_mem.exe, build\bf3_mem_20261210_update.exe; SKIP without them): all of it as read, one byte
//      of any piece changed and it is seen; a vehicle's life
//   M  a place in the world turned rightly into right, ahead and heading, whichever way the tank looks and wherever it stands (reckoned here by bearings)
//   W  who is what: enemies, friends, the squad; one mark for a crew; the own player, his tank and who sits in it left out; the dead, those without a man, without
//      a side, not in the world, without a front left out
//   N  never more than asked for, the vehicles kept first, then the squad, then the nearest
//   K  the list kept while the tank drives and turns on
//   B  broken lists: pointers to nowhere, to the wrong thing, into a guard page, numbers that are none, thousands of ways
//   L  what is left of the own tank's life
//   T  the time a look and a turn take; and in a program that isn't the game: no marks
// Usage: cabinmaptest [the folder with the images of the game]
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "../src/cabinmap.h"
#include "../src/cabinmen.h"
#include "../src/guardread.h"

static std::string g_logged;
namespace logx {
void Write(const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    g_logged = text;
}
}  // namespace logx

namespace {

using cabin::Blip;
using cabinmen::List;
using cabinmen::Mark;
using cabinmen::Proof;

int g_checks = 0, g_failed = 0;
bool Check(bool good, const char* name, const char* format = "", ...) {
    char text[600];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks;
    if (!good)
        ++g_failed;
    printf(good ? "ok   %s%s%s\n" : "FAIL %s%s%s\n", name, *text ? ": " : "", text);
    fflush(stdout);
    return good;
}
uint64_t g_seed = 88172645463325252ull;
uint32_t Any() {
    g_seed ^= g_seed << 13, g_seed ^= g_seed >> 7, g_seed ^= g_seed << 17;
    return static_cast<uint32_t>(g_seed >> 20);
}
double Any(double a, double b) { return a + (b - a) * (Any() / 4294967295.0); }
constexpr double kPi = 3.14159265358979323846;
double Wrapped(double a) { return std::remainder(a, 2.0 * kPi); }

struct Guarded {
    bool operator()(uint32_t at, void* out, size_t size) const { return at >= 0x10000 && guardread::Read(at, out, size); }
};

// ---- The game's lists, made up in this program's own memory
struct World {
    static constexpr uint32_t kRoom = 8u << 20;
    uint32_t base = 0, used = 0;
    Proof proof;
    uint32_t players = 0, table = 0, own = 0, most = 0;
    uint32_t vehicles = 0, others = 0, squads = 0;  // the tables of functions of a vehicle, of something else, of the squad's part of a player
    uint32_t lifeCode = 0;

    World() { base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(VirtualAlloc(nullptr, kRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))); }
    ~World() { VirtualFree(reinterpret_cast<void*>(static_cast<uintptr_t>(base)), 0, MEM_RELEASE); }
    World(const World&) = delete;
    static uint8_t* At(uint32_t at) { return reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(at)); }
    uint32_t New(uint32_t bytes) {
        const uint32_t at = base + used, whole = (bytes + 31u) & ~15u;
        used += whole;
        if (used > kRoom)
            std::abort();  // (this test's own room)
        std::memset(At(at), 0, whole);
        return at;
    }
    static void W(uint32_t at, uint32_t v) { std::memcpy(At(at), &v, 4); }
    static void F(uint32_t at, double v) {
        const float f = static_cast<float>(v);
        std::memcpy(At(at), &f, 4);
    }
    static void F3(uint32_t at, double x, double y, double z) { F(at, x), F(at + 4, y), F(at + 8, z); }
    uint32_t Code(std::initializer_list<int> bytes) {
        const uint32_t at = New(static_cast<uint32_t>(bytes.size()));
        uint32_t n = 0;
        for (const int b : bytes)
            At(at)[n++] = static_cast<uint8_t>(b);
        return at;
    }
    // A table of functions whose first one names the type, as the game's do.
    uint32_t Table(const char* name) {
        const uint32_t text = New(static_cast<uint32_t>(std::strlen(name)) + 1), data = New(16), info = New(16), table = New(4 * 64);
        std::memcpy(At(text), name, std::strlen(name) + 1);
        W(data, text), W(info, data);
        const uint32_t code = Code({0xB8, 0, 0, 0, 0, 0xC3});
        W(code + 1, info), W(table, code);
        return table;
    }
    void Begin(uint32_t mostPlayers, uint32_t squadsAt = 0x420) {
        used = 0x40;
        most = mostPlayers, own = 0;
        proof = {};
        proof.failed = nullptr;
        proof.soldier = Table("ClientSoldierEntity"), proof.physics = Table("CharacterPhysicsEntity"), vehicles = Table("ClientVehicleEntity");
        others = Table("ClientStaticModelEntity"), squads = Table("ClientSquad");
        W(squads + 4 * 6, Code({0x8B, 0x41, 0x4C, 0xC3}));
        proof.squadWord = New(4), W(proof.squadWord, squadsAt);
        const uint32_t context = New(0x100);
        proof.context = New(4), W(proof.context, context);
        players = New(0x200), table = New(4 * std::max<uint32_t>(most, 1));
        W(context + 0x30, players), W(players + 0x08, most), W(players + 0xC0, table);
    }
    struct Who {
        uint32_t player = 0, man = 0, physics = 0, vehicle = 0;
    };
    // A player with his man. front: his bearing, clockwise from the world's -z (seen from above), as a compass has it.
    Who Join(uint32_t number, uint32_t side, uint32_t squad, double x, double y, double z, double front, uint32_t vehicle = 0) {
        Who w;
        w.player = New(0x500), w.man = New(0x3A0), w.physics = New(0x220), w.vehicle = vehicle;
        const uint32_t held = New(16), proxy = New(0x100), phantom = New(0x80), motion = New(0x80);
        W(table + 4 * number, w.player);
        W(w.player + 0x3EC, number), W(w.player + 0x31C, side), W(w.player + 0x3C0, held), W(held, w.man + 4), W(w.player + 0x3D0, vehicle);
        W(w.player + 0x420, squads), W(w.player + 0x420 + 0x4C, squad);
        W(w.man, proof.soldier), F(w.man + 0x20, 100.0), W(w.man + 0x78, side), W(w.man + 0x164, w.physics);
        W(w.physics, proof.physics), W(w.physics + 0x60, proxy), W(w.physics + 0x78, vehicle ? 0 : 1), W(w.physics + 0x7C, 0);
        F3(w.physics + 0x120, -std::sin(front), 0.0, std::cos(front));  // (out of his back)
        W(proxy + 0x60, phantom), W(phantom + 0x18, motion), F3(motion + 0x30, x, y, z);
        return w;
    }
    uint32_t Vehicle(double x, double y, double z, double front, bool indexed) {
        const uint32_t v = New(0x300), holder = New(0x10 + 0x50 * 8);
        W(v, vehicles), W(v + 0x1C, holder);
        uint32_t at = holder;
        if (indexed) {
            const uint32_t which = Any() % 7;
            W(v + 8, 0x40000 | 0x3), At(holder)[6] = static_cast<uint8_t>(which);
            at = holder + 0x10 + 0x50 * which;
        }
        const double s = std::sin(front), c = std::cos(front);
        F3(at, -c, 0.0, -s), F3(at + 0x10, 0.0, 1.0, 0.0), F3(at + 0x20, s, 0.0, -c), F3(at + 0x30, x, y, z);
        return v;
    }
    void Me(const Who& w) { own = w.player, W(players + 0xBC, own); }
    void Parts(uint32_t vehicle, std::vector<std::pair<double, double>> all) {  // each part's most and now
        const uint32_t parts = New(0x40), list = New(16 * static_cast<uint32_t>(all.size()) + 16);
        W(vehicle + 0x200, parts), W(parts + 0x14, list), W(parts + 0x18, list + 16 * static_cast<uint32_t>(all.size()));
        for (size_t i = 0; i < all.size(); ++i) {
            const uint32_t most_ = New(16), at = list + 16 * static_cast<uint32_t>(i);
            F(most_, all[i].first), W(at, most_), F(at + 4, all[i].second);
        }
    }
};
bool Look(const World& w, List& out) {
    seatread::TypeCache types;
    return cabinmen::Look(Guarded{}, w.proof, types, out);
}
const Mark* Of(const List& l, uint32_t thing) {
    for (int i = 0; i < l.count; ++i)
        if (l.mark[i].thing == thing)
            return &l.mark[i];
    return nullptr;
}
void Ahead(double bearing, float* out) { out[0] = float(std::sin(bearing)), out[1] = 0.0f, out[2] = float(-std::cos(bearing)); }

// ---- M: places turned
void Turns() {
    World w;
    int wrong = 0, tried = 0;
    double worst = 0.0;
    for (int round = 0; round < 400; ++round) {
        w.Begin(64);
        const double ox = Any(-900, 900), oy = Any(-20, 60), oz = Any(-900, 900), a = Any(-kPi, kPi);
        w.Me(w.Join(3, 2, 1, ox, oy, oz, a, w.Vehicle(ox, oy, oz, Any(-kPi, kPi), round & 1)));
        const double b = Any(-kPi, kPi), r = Any(1, 440), c = Any(-kPi, kPi);
        const double x = ox + r * std::sin(b), y = oy + Any(-30, 30), z = oz - r * std::cos(b);
        const bool vehicle = round % 3 == 0;
        w.Join(9, 1, 1, x, y, z, vehicle ? 0.3 : c, vehicle ? w.Vehicle(x, y, z, c, round % 2 == 0) : 0);
        List l;
        Blip out[4];
        const float own[3] = {float(ox), float(oy), float(oz)};
        float ahead[3];
        Ahead(a, ahead);
        const int n = Look(w, l) ? cabinmen::Turned(l, own, ahead, out, 4) : -1;
        ++tried;
        if (n != 1 || out[0].vehicle != vehicle) {
            ++wrong;
            continue;
        }
        const double side = std::fabs(out[0].right - r * std::sin(b - a)), front = std::fabs(out[0].ahead - r * std::cos(b - a)), turn = std::fabs(Wrapped(out[0].heading - (c - a)));
        const double off = std::max({side, front, 100.0 * turn});
        worst = std::max(worst, off), wrong += off > 0.01;
    }
    Check(!wrong, "M1 right, ahead and heading as the bearings say", "%d tries, the worst off by %.4f (m, or a hundredth of a radian), %d wrong", tried, worst, wrong);

    // Said plainly: north is -z, so east, on the right of one who looks north, is +x.
    w.Begin(8);
    w.Me(w.Join(0, 1, 1, 100, 5, 200, 0));
    const auto east = w.Join(1, 2, 1, 150, 5, 200, 0), north = w.Join(2, 2, 1, 100, 5, 120, 0);
    List l;
    Blip out[8];
    const float own[3] = {100, 5, 200}, toNorth[3] = {0, 0, -1}, toEast[3] = {1, 0, 0}, notLevel[3] = {0, 0.8f, -0.6f};
    Look(w, l);
    const Mark* const e = Of(l, east.man);
    const Mark* const nn = Of(l, north.man);
    const int n = cabinmen::Turned(l, own, toNorth, out, 8);
    const auto near_ = [](float got, double want) { return std::fabs(got - want) < 1e-3; };
    const bool first = e && nn && n == 2 && near_(out[0].right, 50) && near_(out[0].ahead, 0) && near_(out[1].right, 0) && near_(out[1].ahead, 80);
    const bool raised = cabinmen::Turned(l, own, notLevel, out, 8) == 2 && near_(out[1].ahead, 80);
    const bool second = cabinmen::Turned(l, own, toEast, out, 8) == 2 && near_(out[0].ahead, 50) && near_(out[1].right, -80) && near_(out[1].heading, -kPi / 2);
    Check(first && raised && second, "M2 looking north, east is right; looking east, north is left; a raised look counts level", "%d %d %d", first, raised, second);
}

// ---- W: who is what
void Whose() {
    World w;
    w.Begin(100);
    const uint32_t mine = w.Vehicle(0, 0, 0, 0, true), theirs = w.Vehicle(100, 0, 0, 1, true), ours = w.Vehicle(-100, 0, 0, 1, false), wreck = w.Vehicle(50, 0, 50, 0, true),
                   empty = w.Vehicle(60, 0, 60, 0, true);
    const auto me = w.Join(7, 2, 3, 0, 0, 0, 0, mine);
    w.Me(me);
    const auto driver = w.Join(8, 2, 3, 0, 0, 0, 0, mine), loader = w.Join(9, 2, 3, 0, 0, 0, 0, mine);
    const auto mate = w.Join(10, 2, 3, 10, 0, 0, 0), friendly = w.Join(11, 2, 4, 20, 0, 0, 0), alone = w.Join(12, 2, 0, 30, 0, 0, 0);
    const auto enemy = w.Join(13, 1, 3, 40, 0, 0, 0);  // (his squad has the own one's number)
    const auto third = w.Join(14, 3, 3, 50, 0, 0, 0);
    const auto crew1 = w.Join(20, 1, 1, 0, 0, 0, 0, theirs), crew2 = w.Join(21, 1, 1, 0, 0, 0, 0, theirs), crew3 = w.Join(22, 1, 1, 0, 0, 0, 0, theirs);
    const auto our1 = w.Join(23, 2, 4, 0, 0, 0, 0, ours), our2 = w.Join(24, 2, 3, 0, 0, 0, 0, ours);
    const auto burnt1 = w.Join(25, 1, 1, 0, 0, 0, 0, wreck), burnt2 = w.Join(26, 1, 1, 0, 0, 0, 0, wreck);
    w.F(burnt1.man + 0x20, 0.0), w.F(burnt2.man + 0x20, -40.0);
    const auto dead = w.Join(30, 1, 1, 5, 0, 5, 0), hurt = w.Join(31, 1, 1, 6, 0, 6, 0), nobody = w.Join(32, 1, 1, 7, 0, 7, 0), gone = w.Join(33, 1, 1, 8, 0, 8, 0),
               sideless = w.Join(34, 1, 1, 9, 0, 9, 0), away = w.Join(35, 1, 1, 9, 0, 1, 0), frontless = w.Join(36, 1, 1, 9, 0, 2, 0), odd = w.Join(37, 1, 1, 9, 0, 3, 0),
               slot = w.Join(38, 1, 1, 9, 0, 4, 0), nan = w.Join(39, 1, 1, 9, 0, 5, 0), stood = w.Join(40, 1, 1, 9, 0, 6, 0, 0);
    w.F(dead.man + 0x20, 0.0), w.F(hurt.man + 0x20, 1.0);
    w.W(nobody.player + 0x3C0, 0);
    w.W(cabinmen::Word(Guarded{}, gone.player + 0x3C0), 0);  // (the weak pointer's own word emptied: his man is gone)
    w.W(sideless.man + 0x78, 0), w.W(away.physics + 0x78, 0), w.F3(frontless.physics + 0x120, 0, 0, 0), w.W(odd.man, w.others), w.W(slot.player + 0x3EC, 39);
    w.F(nan.man + 0x20, std::nan(""));
    w.W(stood.player + 0x3D0, w.New(0x40));  // (attached to something that is no vehicle: he stands there)
    List l;
    const bool read = Look(w, l);
    std::set<uint32_t> want = {mate.man, friendly.man, alone.man, enemy.man, third.man, theirs, ours, hurt.man, stood.man}, got;
    for (int i = 0; i < l.count; ++i)
        got.insert(l.mark[i].thing);
    Check(read && got == want && l.count == static_cast<int>(want.size()), "W1 those seen, and no one else",
          "%d marks, %d wanted; %d players, manless %d dead %d away %d sideless %d frontless %d broken %d", l.count, static_cast<int>(want.size()), l.players, l.manless, l.dead, l.away,
          l.sideless, l.frontless, l.broken);
    Check(l.manless == 2 && l.dead == 4 && l.away == 1 && l.sideless == 1 && l.frontless == 1 && l.broken == 2 && l.players == 25, "W2 and why the others have none");
    const auto is = [&](uint32_t thing, Blip::Kind kind, bool vehicle) {
        const Mark* const m = Of(l, thing);
        return m && m->kind == kind && m->vehicle == vehicle;
    };
    Check(is(mate.man, Blip::kSquad, false) && is(friendly.man, Blip::kFriend, false) && is(alone.man, Blip::kFriend, false) && is(enemy.man, Blip::kEnemy, false) &&
              is(third.man, Blip::kEnemy, false),
          "W3 squad, friend, enemy: by the side first, then by the squad's number");
    Check(is(theirs, Blip::kEnemy, true) && is(ours, Blip::kSquad, true), "W4 one mark for a crew: the enemy's, and the squad's if one of the squad is in it");
    bool seated = false;
    for (const uint32_t thing : {mine, me.man, driver.man, loader.man, crew1.man, crew2.man, crew3.man, our1.man, our2.man})
        seated |= got.count(thing) != 0;
    Check(!seated, "W5 not the own player, his tank, its crew, nor any crew's men by themselves");
    Check(!got.count(wreck) && !got.count(empty), "W6 no wreck with a dead crew, no vehicle nobody sits in");
    Check(l.side == 2 && l.squad == 3 && l.squads && l.vehicle == mine, "W7 the own side, squad and vehicle");

    // On foot himself: his own man isn't there, the tank he left is his crew's.
    w.W(me.player + 0x3D0, 0), w.W(me.physics + 0x78, 1);
    Look(w, l);
    Check(!l.vehicle && !Of(l, me.man) && Of(l, mine) && Of(l, mine)->kind == Blip::kSquad, "W8 out of his tank: it is his crew's");
    // No squad of his own: no one is of it.
    w.W(me.player + 0x3D0, mine), w.W(me.player + 0x420 + 0x4C, 0);
    Look(w, l);
    int squad = 0;
    for (int i = 0; i < l.count; ++i)
        squad += l.mark[i].kind == Blip::kSquad;
    const bool none = squad == 0 && Of(l, alone.man);
    // The squad's part not what it was read as: friends stay friends.
    w.W(me.player + 0x420 + 0x4C, 3), w.W(w.squads + 4 * 6, w.Code({0x8B, 0x41, 0x50, 0xC3}));
    Look(w, l);
    squad = 0;
    for (int i = 0; i < l.count; ++i)
        squad += l.mark[i].kind == Blip::kSquad;
    Check(none && squad == 0 && !l.squads && Of(l, mate.man) && Of(l, mate.man)->kind == Blip::kFriend, "W9 no squad of his own, or none that can be told: friends");
    // None of the lists there.
    w.W(w.players + 0xBC, 0);
    const bool noOwn = !Look(w, l) && !l.count;
    w.W(w.players + 0xBC, me.player), w.W(me.player + 0x31C, 0);
    const bool noSide = !Look(w, l) && !l.count;
    w.W(me.player + 0x31C, 2), w.W(w.proof.context, 0);
    const bool noGame = !Look(w, l) && !l.count;
    Check(noOwn && noSide && noGame, "W10 no own player, no side of his, no list: nothing", "%d %d %d", noOwn, noSide, noGame);
}

// ---- N: never more than asked for
void Many() {
    World w;
    w.Begin(256);
    w.Me(w.Join(0, 1, 1, 0, 0, 0, 0, w.Vehicle(0, 0, 0, 0, true)));
    std::vector<double> men;
    int squad = 0, vehicles = 0, far_ = 0;
    for (uint32_t i = 1; i < 256; ++i) {
        const double b = Any(-kPi, kPi), r = i % 8 == 0 ? Any(20, 1500) : Any(20, 600), x = r * std::sin(b), z = -r * std::cos(b);
        if (i % 8 == 0) {
            w.Join(i, i % 16 == 0 ? 2 : 1, 9, 0, 0, 0, 0, w.Vehicle(x, 0, z, b, i % 3 == 0)), (r <= cabinmen::kFarthestVehicle ? vehicles : far_) += 1;
        } else {
            const bool mate = i % 50 == 1;
            w.Join(i, mate ? 1 : 1 + i % 2, mate ? 1 : 5, x, 0, z, b);
            if (r > cabinmen::kFarthestMan)
                ++far_;
            else if (mate)
                ++squad;
            else
                men.push_back(r);
        }
    }
    std::sort(men.begin(), men.end());
    List l;
    const bool read = Look(w, l);
    const float own[3] = {0, 0, 0}, ahead[3] = {0, 0, -1};
    bool good = read && l.count == 255;
    std::string said;
    for (const int most : {256, 100, 64, 40, 12, 3, 1, 0, -5}) {
        std::vector<Blip> out(300);
        for (Blip& b : out)
            b.right = 12345.0f;
        const int n = cabinmen::Turned(l, own, ahead, out.data(), most), all = vehicles + squad + static_cast<int>(men.size());
        int tanks = 0, mates = 0, others = 0;
        double last = 0.0;
        for (int i = 0; i < n; ++i) {
            const double r = std::hypot(out[i].right, out[i].ahead);
            if (out[i].vehicle)
                ++tanks, good &= r <= cabinmen::kFarthestVehicle + 0.01;
            else if (out[i].kind == Blip::kSquad)
                ++mates;
            else
                ++others, last = std::max(last, r);
        }
        good &= n == std::min(std::max(most, 0), all) && out[std::max(n, 0)].right == 12345.0f;
        good &= tanks == std::min(n, vehicles) && mates == std::min(n - tanks, squad) && (others == 0 || std::fabs(last - men[others - 1]) < 0.01);
        said += std::to_string(most) + ": " + std::to_string(n) + " (" + std::to_string(tanks) + "+" + std::to_string(mates) + "+" + std::to_string(others) + ") ";
    }
    Check(good, "N1 never more than asked for; vehicles, then the squad, then the nearest men", "%s; %d too far", said.c_str(), far_);
    // More players than the game can have: not a list.
    w.W(w.players + 0x08, 257);
    const bool tooMany = !Look(w, l);
    w.W(w.players + 0x08, 0xFFFFFFFFu);
    const bool nonsense = !Look(w, l);
    w.W(w.players + 0x08, 0);
    Check(tooMany && nonsense && !Look(w, l), "N2 a count that is none: no list");
}

// ---- K: the list kept as the tank drives and turns
void Kept() {
    World w;
    w.Begin(16);
    w.Me(w.Join(0, 1, 1, 0, 0, 0, 0));
    w.Join(1, 2, 1, 30, 0, -200, 1.0), w.Join(2, 2, 1, 0, 0, 0, 0.5, w.Vehicle(-60, 0, -300, 0.5, true));
    List l;
    Look(w, l);
    double worst = 0.0;
    int wrong = 0;
    for (int i = 0; i <= 90; ++i) {  // three seconds at 12 m/s, the turret turning by 40 degrees a second, from one look at the list
        const double t = i / 30.0, a = t * 40.0 * kPi / 180.0, x = 12.0 * t * 0.3, z = -12.0 * t;
        const float own[3] = {float(x), 0, float(z)};
        float ahead[3];
        Ahead(a, ahead);
        Blip out[8];
        if (cabinmen::Turned(l, own, ahead, out, 8) != 2) {
            ++wrong;
            continue;
        }
        const double at[2][3] = {{-60, -300, 0.5}, {30, -200, 1.0}};
        for (int k = 0; k < 2; ++k) {
            const double dx = at[k][0] - x, dz = at[k][1] - z, b = std::atan2(dx, -dz), r = std::hypot(dx, dz);
            const double side = std::fabs(out[k].right - r * std::sin(b - a)), front = std::fabs(out[k].ahead - r * std::cos(b - a));
            worst = std::max({worst, side, front, std::fabs(Wrapped(out[k].heading - (at[k][2] - a)))});
        }
    }
    const float bad[3] = {std::nanf(""), 0, 0}, up[3] = {0, 1, 0}, good[3] = {0, 0, -1}, own[3] = {0, 0, 0};
    Blip out[8];
    Check(!wrong && worst < 2e-3 && !cabinmen::Turned(l, bad, good, out, 8) && !cabinmen::Turned(l, own, bad, out, 8) && !cabinmen::Turned(l, own, up, out, 8),
          "K1 kept places go by as the tank drives and turns; a place or a way that is none: no marks", "the worst off by %.5f, %d wrong", worst, wrong);
}

// ---- B: broken lists
void Broken() {
    World w;
    // A page that isn't there, and one that Windows guards (as the end of a thread's stack).
    uint8_t* const pages = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x20000, MEM_RESERVE, PAGE_NOACCESS));
    VirtualAlloc(pages + 0x4000, 0x1000, MEM_COMMIT, PAGE_READWRITE);
    uint8_t* const guard = pages + 0x8000;
    VirtualAlloc(guard, 0x1000, MEM_COMMIT, PAGE_READWRITE | PAGE_GUARD);
    const uint32_t last = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pages + 0x4FF0)), guarded = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(guard + 0x100));
    w.Begin(48);
    const uint32_t mine = w.Vehicle(0, 0, 0, 0, true);
    w.Me(w.Join(0, 1, 1, 0, 0, 0, 0, mine));
    w.Parts(mine, {{1000, 700}, {0, 0}, {500, 500}});
    for (uint32_t i = 1; i < 40; ++i)
        w.Join(i, 1 + i % 2, i % 3, Any(-300, 300), 0, Any(-300, 300), Any(-3, 3), i % 5 == 0 ? w.Vehicle(Any(-300, 300), 0, Any(-300, 300), 1, i % 2 == 0) : 0);
    std::vector<uint8_t> whole(World::At(w.base), World::At(w.base) + w.used);
    // (Only words that hold something: the empty room between them is never read.)
    std::vector<uint32_t> words;
    for (uint32_t at = 0; at + 4 <= w.used; at += 4) {
        uint32_t v = 0;
        std::memcpy(&v, whole.data() + at, 4);
        if (v)
            words.push_back(at);
    }
    const float own[3] = {0, 0, 0}, ahead[3] = {0.6f, 0, -0.8f};
    int wrong = 0, none = 0, fewer = 0, rounds = 0, all = 0;
    {
        List l;
        Look(w, l), all = l.count;
    }
    const DWORD until = GetTickCount() + 12000;
    for (; rounds < 30000 && GetTickCount() < until; ++rounds) {
        const int breaks = 1 + Any() % 12;
        std::vector<uint32_t> done;
        for (int k = 0; k < breaks; ++k) {
            const uint32_t at = words[Any() % words.size()];
            uint32_t v = 0;
            switch (Any() % 9) {
            case 0: v = Any(); break;                                              // anything
            case 1: v = w.base + Any() % w.used; break;                            // another thing of the lists, or its middle
            case 2: v = w.base + (Any() % w.used & ~15u); break;
            case 3: v = last; break;                                               // the end of a page, nothing behind it
            case 4: v = guarded; break;
            case 5: v = 0xFFFFFFF0u + Any() % 16; break;
            case 6: v = Any() % 0x10000; break;
            case 7: v = 0x7FC00000u; break;                                        // no number
            default: v = 0x7F000000u + Any() % 0x800000u; break;                   // one far too great
            }
            World::W(w.base + at, v), done.push_back(at);
        }
        List l;
        Blip out[20];
        const bool read = Look(w, l);
        const int n = cabinmen::Turned(l, own, ahead, out, 20);
        none += !read, fewer += read && l.count < all;
        bool good = n >= 0 && n <= 20 && l.count >= 0 && l.count <= 256 && (read || !l.count) && !(l.life > 1.0f) && std::isfinite(l.life);
        for (int i = 0; i < n; ++i) {
            const Blip& b = out[i];
            good &= std::hypot(b.right, b.ahead) <= cabinmen::kFarthestVehicle + 0.1 && std::fabs(b.heading) < 3.1416f && b.kind >= Blip::kFriend && b.kind <= Blip::kEnemy;
        }
        wrong += !good;
        for (const uint32_t at : done)
            std::memcpy(World::At(w.base + at), whole.data() + at, 4);
    }
    MEMORY_BASIC_INFORMATION m{};
    VirtualQuery(guard, &m, sizeof(m));
    List l;
    const bool again = Look(w, l) && l.count == all;
    Check(!wrong && again && rounds >= 5000, "B1 broken lists: never a crash, never a mark that is none", "%d of them; no list %d times, fewer marks %d times; %d wrong", rounds, none,
          fewer, wrong);
    Check((m.Protect & PAGE_GUARD) != 0, "B2 the guard page touched is a guard page still", "%u armed again, %u not", guardread::g_armed.load(), guardread::g_left.load());
    VirtualFree(pages, 0, MEM_RELEASE);
}

// ---- L: what is left of the own tank's life
void Lives() {
    World w;
    w.Begin(4);
    const uint32_t v = w.Vehicle(0, 0, 0, 0, true);
    w.Me(w.Join(0, 1, 1, 0, 0, 0, 0, v));
    // A vehicle's own function as the game has it: a jump to the one that goes over its parts.
    const uint32_t reckons = w.New(0x100), its = w.New(16);
    uint8_t want[96], mask[96];
    const size_t n = gamebuild::ParseHex(cabinmen::kPartsBytes, want, mask, sizeof(want)), m = gamebuild::ParseHex(cabinmen::kVehiclesLifeBytes, World::At(its), mask, 16);
    std::memcpy(World::At(reckons), want, n);
    w.W(its + static_cast<uint32_t>(m), reckons - (its + static_cast<uint32_t>(m) + 4)), w.W(w.vehicles + 4 * 53, its);
    const auto life = [&] {
        List l;
        return Look(w, l) ? l.life : -2.0f;
    };
    const float before = life();  // (no parts at all)
    w.Parts(v, {{1000, 650}, {0, 77}, {500, 500}, {200, 180}});
    const float some = life();
    w.Parts(v, {{1000, 0}, {500, 500}});
    const float gone = life();
    w.Parts(v, {{1000, 1400}});
    const float over = life();
    w.Parts(v, {{0, 0}});
    const float nothing = life();
    w.Parts(v, {{1000, 650}}), World::At(reckons)[40] ^= 1;
    const float other = life();
    Check(n > 60, "L0 the piece of code looked at is long enough to tell", "%d bytes", static_cast<int>(n));
    Check(before == -1.0f && std::fabs(some - 0.65f) < 1e-5f && gone == 0.0f && over == 1.0f && nothing == -1.0f && other == -1.0f,
          "L1 the least share of its parts, those that can't be hurt left out; not told: not told", "%.2f %.2f %.2f %.2f %.2f %.2f", before, some, gone, over, nothing, other);
}

// ---- P: the game's own code
void Codes(std::string folder) {
    const struct {
        gamebuild::Build build;
        const char* file;
        uint32_t squadWord, vehicles, context;
    } images[] = {{gamebuild::kOriginal, "bf3_mem.exe", 0x022B5F54, 0x02148040, 0x02380B58},
                  {gamebuild::kUpdate1210, "bf3_mem_20261210_update.exe", 0x022C09DC, 0x0217C960, 0x0237465C}};
    int which = 0;
    for (const auto& i : images) {
        ++which;
        std::vector<uint8_t> image;
        for (const std::string& from : {folder, std::string("build"), std::string("..\\..\\..\\build")}) {
            std::ifstream in(from.empty() ? i.file : from + "\\" + i.file, std::ios::binary);
            if (in)
                image.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            if (image.size() > 0x2000000)
                break;
        }
        if (image.size() <= 0x2000000) {
            printf("SKIP P%d no %s here: the game's code not looked at\n", which, i.file);
            continue;
        }
        gamebuild::Set(i.build);
        const auto read = [&image](uint32_t at, void* out, size_t n) {
            const size_t from = at - gamebuild::kImageBase;
            if (at < gamebuild::kImageBase || from >= image.size() || n > image.size() - from)
                return false;
            std::memcpy(out, image.data() + from, n);
            return true;
        };
        const Proof p = cabinmen::Prove(read);
        const uint32_t in = cabinmen::Word(read, p.squadWord);
        Check(!p.failed && p.squadWord == i.squadWord && in == 0x420 && p.context == i.context,
              which == 1 ? "P1 the game's code as read, the build the mod was made for" : "P2 the game's code as read, the update of 2026-12-10",
              "%s; the squad's part at +%X (by %08X), the players by %08X", p.failed ? p.failed : "all of it", in, p.squadWord, p.context);
        // One byte of each piece another: seen.
        const uint32_t mark = nametags::At(i.build, nametags::kPlayersAt), middle = nametags::At(i.build, nametags::kMiddleAt);
        const uint32_t squad = cabinmen::Called(read, mark + cabinmen::kSquadCallFrom), man = cabinmen::Called(read, mark + cabinmen::kManCallFrom);
        const uint32_t life = cabinmen::Word(read, p.soldier + 4 * 53);
        const uint32_t pieces[] = {mark + 0x34, mark + 0x3A, mark + 0x393, mark + 0x39C, mark + 0x3B4, mark + 0x3C2, mark + 0xAEB, squad + 13, squad + 37, squad + 55,
                                   man + 2, man + 18, middle + 0x26, middle + 0x29, middle + 0x3E, life + 2, p.soldier, p.physics};
        int seen = 0, tried = 0;
        for (const uint32_t at : pieces) {
            uint8_t& b = image[at - gamebuild::kImageBase];
            b ^= 0x15, ++tried, seen += cabinmen::Prove(read).failed != nullptr, b ^= 0x15;
        }
        Check(seen == tried && !cabinmen::Prove(read).failed, which == 1 ? "P1b any piece changed is seen" : "P2b any piece changed is seen", "%d of %d", seen, tried);
        const uint32_t its = cabinmen::Word(read, i.vehicles + 4 * 53);
        Check(poseread::TypeNamed(read, i.vehicles, "ClientVehicleEntity") && cabinmen::Matches(read, its, cabinmen::kVehiclesLifeBytes) &&
                  cabinmen::Matches(read, cabinmen::Called(read, its + 6), cabinmen::kPartsBytes),
              which == 1 ? "P1c a vehicle's life by the code read" : "P2c a vehicle's life by the code read", "%08X", its);
        gamebuild::Set(gamebuild::kUnknown);
        Check(cabinmen::Prove(read).failed != nullptr, which == 1 ? "P1d a build not known: no" : "P2d a build not known: no");
        gamebuild::Set(gamebuild::kOriginal);
    }
}

// ---- T: the time, and not in the game
void Times() {
    World w;
    w.Begin(256);
    const uint32_t mine = w.Vehicle(0, 0, 0, 0, true);
    w.Me(w.Join(0, 1, 1, 0, 0, 0, 0, mine));
    for (uint32_t i = 1; i < 90; ++i)
        w.Join(i, 1 + i % 2, i % 3, Any(-300, 300), 0, Any(-300, 300), Any(-3, 3), i % 4 == 0 ? w.Vehicle(Any(-300, 300), 0, Any(-300, 300), 1, true) : 0);
    const Guarded read;
    seatread::TypeCache types;
    static List l;
    const auto clock = [] { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    double look = 1e9, turn = 1e9;
    const float own[3] = {0, 0, 0}, ahead[3] = {0, 0, -1};
    Blip out[cabin::kMostBlips];
    int n = 0;
    for (int k = 0; k < 30; ++k) {  // (the quickest of thirty: the PC does other things too)
        double t = clock();
        for (int j = 0; j < 20; ++j)
            cabinmen::Look(read, w.proof, types, l);
        look = std::min(look, (clock() - t) / 20);
        t = clock();
        for (int j = 0; j < 100; ++j)
            n = cabinmen::Turned(l, own, ahead, out, cabin::kMostBlips);
        turn = std::min(turn, (clock() - t) / 100);
    }
    Check(l.count == 89 && n == cabin::kMostBlips && look < 400 && turn < 40, "T1 the time",
          "a look at 90 players %.1f us (ten times a second), a picture's turn of %d marks %.1f us", look, l.count, turn);

    g_logged.clear();
    float life = 0.5f;
    const bool nothing = !cabinmap::Blips(own, ahead, out, 64) && !cabinmap::Blips(own, ahead, out, 64) && !cabinmap::OwnLife(life) && life == 0.5f;
    const std::string said = g_logged;
    const bool none = !cabinmap::Blips(nullptr, ahead, out, 64) && !cabinmap::Blips(own, nullptr, out, 64) && !cabinmap::Blips(own, ahead, nullptr, 64) &&
                      !cabinmap::Blips(own, ahead, out, 0);
    Check(nothing && none && !said.empty(), "T2 in a program that isn't the game: no marks, and the log says why", "\"%s\"", said.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    Codes(argc > 1 ? argv[1] : "");
    Turns();
    Whose();
    Many();
    Kept();
    Broken();
    Lives();
    Times();
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
