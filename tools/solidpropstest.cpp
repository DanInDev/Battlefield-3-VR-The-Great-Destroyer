// Crates, barrels, boxes and heaps the game's physics doesn't know (src/solidprops.h and src/solidpropsrun.h, header only, as src/ground.cpp runs them): the real walk through a
// made-up memory (tools/propsmemory.h), the real merging with the game's rays, in solidtest's made-up world (tools/allsolidtest.cpp taken in whole, its main left out).
//   A   a hand on a box, on a barrel, on a box turned 30 degrees and leaning, on a pile of three, at their sides and on top; a rifle pushed into each: as at the game's own;
//       both at a broken crate's dented sides
//   L   a magazine let fall on each: it lies on top (tools/solidpropsdrop.cpp, landingtest's made-up game)
//   S   every part's shape under rays: what's met is on it, turned to the ray, nothing met by a ray that began in a closed one; an open crate; a barrel's round; a heap's heights
//   T   the table: in order, nothing pointing past its end, the names' numbers as the game's names give them
//   M   the walk: found near him, not far; moved, switched off, gone, another class, another size; the next level
//   D   a broken thing's parts: found, still first, one of them gone, all of them; among 39 others: none solid while it flies, one gone from under a hand at once
//   G   rubbish read anywhere: never a thing that isn't, never a stop
//   W   the word; with 0 nothing read and every answer to the bit; whose rays; the wiring read from src
//   C   the time with 2,000 of them in a level and 8,000 things of no matter: C1 under the 10 us a picture that are wanted; C2, eight big heaps over one another and 169 round him,
//       is over them (its own limit is there to tell a change that makes it slower)
// Usage: solidpropstest. The exit code is the number of failed checks.
#include <windows.h>
static unsigned long long g_tick = 5000000;
static unsigned long long FakeTick() { return g_tick; }

#define ALLSOLID_WORLD_ONLY
#include "allsolidtest.cpp"

#define GetTickCount64 FakeTick
#include "../src/solidpropsrun.h"
#undef GetTickCount64

#include "propsmemory.h"

#include <memory>

namespace {

namespace data = solidprops::data;
using propsmemory::Boxed;
using solidprops::Place;

propsmemory::World* g_world = nullptr;
uint32_t g_reads = 0;
std::string g_logged;

constexpr const char* kPallet = "Objects/DieselBarrelPallet_01/DieselBarrelPallet_01_cluster_Mesh";  // four barrels, a lid that is a closed box
constexpr const char* kCrates = "props/StreetProps/SupplyAirDrop_02/SupplyAirDrop_02_cluster_Mesh";
constexpr const char* kRubble = "objects/DebrisPile_02/DebrisPile_02_A_Mesh";
constexpr const char* kPost = "levels/SP_Tank/Props/FencePost_Mesh";
constexpr const char* kCable = "objects/CableBoxSystem_01/CableBox_01_Mesh";
constexpr const char* kBomb = "Objects/NukeCrate_01/NukeCrate_Bomb_01_Mesh";
constexpr const char* kBrick = "objects/Brick_01/Brick_01_Mesh";

int MeshFor(const char* name) { return solidprops::MeshOf(solidprops::Hash(name)); }
int FirstOf(int mesh, uint8_t kind) {
    for (int i = 0; i < std::max<int>(data::kMeshes[mesh].parts, 1); ++i)
        if (data::kParts[data::kMeshes[mesh].part + i].kind == kind && data::kParts[data::kMeshes[mesh].part + i].turn < 0)
            return i;
    return -1;
}
Boxed BoxedOf(const Box& b) {
    Boxed g;
    std::copy(b.at, b.at + 3, g.at), std::copy(b.half, b.half + 3, g.half);
    Axes(b, g.axis);
    return g;
}

struct FakeFan {
    int n = 0;
    ground::Segment segments[ground::kFanMost];
};
struct FakeRequest {
    float from[3], to[3], reach;
    int purpose;  // 1 a way, 2 a look down, 0 another
};
const auto IsWay = [](const FakeRequest& q) { return q.purpose == 1; };
const auto IsDown = [](const FakeRequest& q) { return q.purpose == 2; };
struct FakeCast {
    FakeRequest asked;
    int result = 0;
    float point[3] = {}, normal[3] = {}, along = 0.0f;
    uint32_t entity = 0, vtable = 0, material = 0;
    int part = 0, index = 0, physics = 0;
    ground::What what = ground::kUnknown;
    unsigned long long keep = 0;
    bool coarse = false;
    uint8_t floor = 0;
};

void Fresh(propsmemory::World* w) {
    solidpropsrun::g_finder.Forget();
    solidpropsrun::g_centreAt = 0;
    g_world = w;
    g_tick += 5000;
}
// The things wanted, each as a broken thing's part: a crate's or a barrel's.
void Lay(propsmemory::World& w, const std::vector<Boxed>& boxes, const std::vector<int>& kinds) {
    const int pallet = MeshFor(kPallet), rubble = MeshFor(kRubble);
    for (size_t i = 0; i < boxes.size(); ++i) {
        if (kinds[i] == 2) {
            w.Add("CompositeMeshEntity", kRubble, data::kMeshes[rubble].box, propsmemory::Over(data::kMeshes[rubble].part, boxes[i]), 4.0f);
            continue;
        }
        if (kinds[i] == 3) {  // (a broken crate's: 21 plates, several a side)
            const int crates = MeshFor(kCrates);
            w.Cluster(kCrates, crates, {{1, propsmemory::Over(data::kMeshes[crates].part + 1, boxes[i])}});
            continue;
        }
        const int part = FirstOf(pallet, kinds[i] ? solidprops::kBarrel : solidprops::kBox);
        w.Cluster(kPallet, pallet, {{part, propsmemory::Over(data::kMeshes[pallet].part + part, boxes[i])}});
    }
}
// Seen and lain still long enough.
void Settle(const float* near_) {
    FakeRequest q{};
    std::copy(near_, near_ + 3, q.from), std::copy(near_, near_ + 3, q.to);
    q.purpose = 1;
    solidpropsrun::g_centreAt = 0;
    for (int i = 0; i < 12; ++i) {
        g_tick += 50;
        solidpropsrun::Begin(g_world->lists, &q, 1, FakeFan{}, IsWay, IsDown);
        solidpropsrun::End();
    }
}
void Merge(ground::FanAnswer& a) {
    FakeFan fan;
    fan.n = a.n;
    std::copy(a.asked, a.asked + a.n, fan.segments);
    g_tick += 14;
    solidpropsrun::Begin(g_world ? g_world->lists : 0x10000u, static_cast<const FakeRequest*>(nullptr), 0, fan, IsWay, IsDown);
    solidpropsrun::MeetFan(a);
    solidpropsrun::End();
}
}  // namespace

namespace camera {
bool SafeRead(uintptr_t address, void* out, size_t size) {
    ++g_reads;
    if (address == solidpropsrun::ManagerAt()) {
        if (!g_world)
            return false;
        std::memcpy(out, &g_world->manager, 4);
        return true;
    }
    return guardread::Read(address, out, size);
}
}  // namespace camera
namespace logx {
void Write(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_logged += line, g_logged += '\n';
}
}  // namespace logx

// ---- what tools/solidpropsdrop.cpp asks ----
struct WantedBox {
    float at[3], half[3], axis[3][3];
    int kind;
};
static std::unique_ptr<propsmemory::World> g_dropWorld;
void PropsWorld(const WantedBox* boxes, int n) {
    auto w = std::make_unique<propsmemory::World>();
    std::vector<Boxed> b(n);
    std::vector<int> kinds(n);
    for (int i = 0; i < n; ++i)
        std::memcpy(&b[i], &boxes[i], sizeof(Boxed)), kinds[i] = boxes[i].kind;
    Lay(*w, b, kinds);
    Fresh(w.get());
    g_dropWorld = std::move(w);
    Settle(boxes[0].at);
}
bool PropsCast(const float* from, const float* to, float& along, float* point, float* normal) {
    FakeRequest q{};
    std::copy(from, from + 3, q.from), std::copy(to, to + 3, q.to);
    q.purpose = 1;
    FakeCast c;
    c.asked = q, c.result = along < 1.0f ? 1 : 0, c.along = along;
    g_tick += 2;
    solidpropsrun::Begin(g_world->lists, &q, 1, FakeFan{}, IsWay, IsDown);
    solidpropsrun::Meet(c, true, false, 1, 0);
    solidpropsrun::End();
    if (c.what != ground::kStatic)
        return false;
    along = c.along, std::copy(c.point, c.point + 3, point), std::copy(c.normal, c.normal + 3, normal);
    return true;
}
int MagazinesOnProps(int& checks);

namespace {

// ---- A: a hand and a rifle ----
struct Wanted {
    std::vector<Box> boxes;
    std::vector<int> kinds;
};
using Want = std::function<Wanted(Sim&)>;
// The same things as the mod's own (mine) or the game's (the Sim's boxes), put before him.
Set Putting(const Want& want, bool mine, std::vector<std::unique_ptr<propsmemory::World>>& keep, Wanted* tell = nullptr) {
    return [&want, mine, &keep, tell](Sim& s, Both&) {
        const Wanted g = want(s);
        if (tell)
            *tell = g;
        if (!mine) {
            s.boxes = g.boxes;
            return;
        }
        keep.push_back(std::make_unique<propsmemory::World>());
        std::vector<Boxed> b;
        for (const Box& x : g.boxes)
            b.push_back(BoxedOf(x));
        Lay(*keep.back(), b, g.kinds);
        Fresh(keep.back().get());
        Settle(g.boxes[0].at);
        const auto before = s.after;
        s.after = [before](ground::FanAnswer& a, unsigned long long now) {
            before(a, now);
            Merge(a);
        };
    };
}
struct End {
    float move[3] = {}, past = -1.0f, sway = 0.0f;  // sway: how far it goes from frame to frame while held still
    int held = 0, frames = 0;
    bool in = false, fine = true;
};
float Off(const End& a, const End& b) {
    return std::fmax(std::fabs(a.move[0] - b.move[0]), std::fmax(std::fabs(a.move[1] - b.move[1]), std::fabs(a.move[2] - b.move[2])));
}
// A hand (or the gun) pushed on into them, 6 cm past where it meets them, from `from` to `to` of the room.
End Pushed(const Want& want, bool mine, bool gun, const float* from, const float* to) {
    std::vector<std::unique_ptr<propsmemory::World>> keep;
    Wanted there;
    Sim s = Ready(gun);
    Both b;
    b.Join(s);
    Putting(want, mine, keep, &there)(s, b);
    End e;
    for (int n = 0; n < 220; ++n) {
        const float t = std::fmin(n / 110.0f, 1.0f), rate = n < 110 ? 72.0f / 110.0f : 0.0f;
        for (int i = 0; i < 3; ++i) {
            (gun ? s.grip[i] : s.palm[1][i]) = from[i] + (to[i] - from[i]) * t;
            s.palmVelocity[1][i] = (to[i] - from[i]) * rate;
        }
        const float* const now = gun ? s.move : s.handMove[1];
        const float was[3] = {now[0], now[1], now[2]};
        s.Frame();
        if (n < 150)
            continue;
        for (int i = 0; i < 3; ++i)
            e.sway = std::fmax(e.sway, std::fabs(now[i] - was[i]));
        ++e.frames, e.held += gun ? s.moved : s.handMoved[1];
        for (const Box& x : there.boxes) {
            if (gun)
                e.in |= Inside(x, s.drawnTip);
            else
                e.past = std::fmax(e.past, InBox(s, 1, x));
        }
    }
    std::copy(gun ? s.move : s.handMove[1], (gun ? s.move : s.handMove[1]) + 3, e.move);
    e.fine = s.finite;
    s.after = nullptr;
    g_world = nullptr;
    return e;
}

void RowsHand() {
    const Want crate = [](Sim& s) { return Wanted{{Before(s, 0.45f, 0.0f, 0.9f, 1.6f, 0.6f, 41)}, {0}}; };
    const Want low = [](Sim& s) { return Wanted{{Before(s, 0.15f, 0.0f, 0.9f, 1.0f, 0.6f, 41)}, {0}}; };
    const Want barrel = [](Sim& s) { return Wanted{{Before(s, 0.45f, 0.0f, 0.62f, 1.6f, 0.62f, 42, 0.2f)}, {1}}; };
    const Want barrelAhead = [](Sim& s) { return Wanted{{Before(s, 0.45f, 0.0f, 0.62f, 1.6f, 0.62f, 42)}, {1}}; };
    const Want barrelLow = [](Sim& s) { return Wanted{{Before(s, 0.10f, 0.0f, 0.62f, 1.0f, 0.62f, 42, 0.2f)}, {1}}; };
    const Want pile = [](Sim& s) {
        Wanted w{{Before(s, 0.45f, 0.0f, 0.6f, 0.6f, 0.6f, 43, -0.32f), Before(s, 0.45f, 0.0f, 0.6f, 0.6f, 0.6f, 44, 0.32f), Before(s, 0.45f, 0.6f, 0.7f, 0.6f, 0.6f, 45)}, {0, 0, 0}};
        return w;
    };
    const auto row = [](const char* id, const char* what, const Got& g, float most) {
        Report(id, what, g.held == g.frames && g.past < most && g.fine, "held %d of %d frames, %.1f mm past its face at the most (%.0f)", g.held, g.frames, static_cast<double>(g.past * 1000.0f),
               static_cast<double>(most * 1000.0f));
    };
    std::vector<std::unique_ptr<propsmemory::World>> keep;
    row("A1", "a hand 5 cm into a crate's side", HandAtSide(Putting(crate, true, keep), 1.2f), 0.004f);
    row("A1", "a hand 5 cm into a crate's top", HandOnTop(Putting(low, true, keep), 1.0f), 0.004f);
    row("A1", "a rifle 10 cm into a crate's side", GunAtSide(Putting(crate, true, keep), 1.3f), 0.006f);
    row("A2", "a hand 5 cm into a barrel's round", HandAtSide(Putting(barrel, true, keep), 1.2f), 0.006f);
    row("A2", "a hand 5 cm into a barrel's end", HandOnTop(Putting(barrelLow, true, keep), 1.0f), 0.004f);
    row("A2", "a rifle 10 cm into a barrel's round", GunAtSide(Putting(barrelAhead, true, keep), 1.3f), 0.006f);
    row("A4", "a hand 5 cm into the top one of a pile of three", HandAtSide(Putting(pile, true, keep), 0.9f), 0.004f);
    row("A4", "a hand 5 cm into one of the two under it", HandAtSide(Putting(pile, true, keep), 0.4f), 0.004f);
    row("A4", "a rifle 10 cm into the top one", GunAtSide(Putting(pile, true, keep), 0.9f), 0.006f);
    g_world = nullptr;
    // Turned 30 degrees and leaning, pushed from ahead, from the side and from above: held where the game's own box holds it.
    const Want leaning = [](Sim& s) {
        Box b = Before(s, 0.50f, 0.3f, 0.6f, 1.2f, 0.6f, 46, 0.15f);
        b.yaw += 0.5236f, b.pitch = 0.3f;
        return Wanted{{b}, {0}};
    };
    const float hand[4][2][3] = {{{0.2f, 1.1f, -0.20f}, {0.2f, 1.1f, -0.52f}}, {{0.05f, 0.9f, -0.20f}, {0.05f, 0.9f, -0.60f}}, {{0.15f, 1.75f, -0.75f}, {0.15f, 1.45f, -0.75f}}, {{0.30f, 1.3f, -0.2f}, {0.25f, 1.2f, -0.55f}}};
    for (int k = 0; k < 4; ++k) {
        const End a = Pushed(leaning, true, false, hand[k][0], hand[k][1]), b = Pushed(leaning, false, false, hand[k][0], hand[k][1]);
        Report("A3", "a hand pushed into a box turned 30 degrees and leaning", a.fine && Off(a, b) < 0.002f && a.held == b.held && a.past <= b.past + 0.001f && (k > 1 || a.held == a.frames),
               "way %d: held %d of %d frames (the game's own box: %d), %.1f mm in (%.1f), %.2f mm from where that has it", k, a.held, a.frames, b.held, static_cast<double>(a.past * 1000.0f),
               static_cast<double>(b.past * 1000.0f), static_cast<double>(Off(a, b) * 1000.0f));
    }
    const float rifle[2][2][3] = {{{0.15f, 0.95f, 0.25f}, {0.15f, 0.95f, 0.05f}}, {{0.25f, 1.3f, 0.25f}, {0.2f, 1.2f, -0.05f}}};
    for (int k = 0; k < 2; ++k) {
        const End a = Pushed(leaning, true, true, rifle[k][0], rifle[k][1]), b = Pushed(leaning, false, true, rifle[k][0], rifle[k][1]);
        Report("A3", "a rifle pushed into it", a.fine && Off(a, b) < 0.002f && a.held == b.held && a.held > 0 && !a.in, "way %d: held %d of %d frames (the game's own box: %d), its muzzle %s, %.2f mm from where that has it",
               k, a.held, a.frames, b.held, a.in ? "IN IT" : "out of it", static_cast<double>(Off(a, b) * 1000.0f));
    }
    // A broken crate, several plates a side, half of the side before him broken out: held where there's wood, and still; where it's gone he reaches in.
    const Want dented = [](Sim& s) { return Wanted{{Before(s, 0.45f, 0.4f, 0.8f, 0.9f, 0.6f, 48)}, {3}}; };
    for (int k = 0; k < 5; ++k) {
        const float y = 0.65f + 0.12f * k, x = 0.05f + 0.08f * k, from[3] = {x, y, -0.15f}, to[3] = {x, y, -0.56f};
        const End a = Pushed(dented, true, false, from, to), g = Pushed(dented, true, true, from, to);
        Report("A5", "a hand and a rifle pushed into a broken crate", a.fine && g.fine && a.sway < 0.0015f && g.sway < 0.0015f && (k < 3 ? a.held == a.frames && g.held == g.frames && a.past < 0.004f : !a.held && !g.held),
               "%s, %.2f m high: the hand held %d of %d frames, %.1f mm past its box at the most, %.2f mm from frame to frame; the rifle held %d, %.2f mm", k < 3 ? "at its wood" : "where it's broken out", static_cast<double>(y), a.held, a.frames,
               static_cast<double>(a.past * 1000.0f), static_cast<double>(a.sway * 1000.0f), g.held, static_cast<double>(g.sway * 1000.0f));
    }
    // Nothing there: to the bit as without the mod's things.
    const Want far_ = [](Sim& s) { return Wanted{{Before(s, 6.0f, 0.0f, 0.9f, 1.6f, 0.6f, 47)}, {0}}; };
    const End a = Pushed(far_, true, false, hand[0][0], hand[0][1]), b = Pushed(far_, false, false, hand[0][0], hand[0][1]);
    Report("A6", "none within reach: the hand as real", !a.held && !b.held && Off(a, b) == 0.0f, "held %d and %d frames", a.held, b.held);
}

// ---- S: each shape under rays ----
float Rand(std::mt19937& r, float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(r);
}
void RowsShapes() {
    std::mt19937 r(5);
    int rays = 0, met = 0, wrong = 0, behind = 0, inside = 0, odd = 0;
    for (const data::Part& p : data::kParts) {
        if (p.kind == solidprops::kNone)
            continue;
        const solidprops::Box3 b = solidprops::BoxOf(p);
        for (int n = 0; n < 120; ++n) {
            float a[3], e[3], way[3];
            const bool begun = n % 6 == 0;
            for (int i = 0; i < 3; ++i) {
                const float m = (b.hi[i] - b.lo[i]) * 0.5f + 0.4f, c = (b.hi[i] + b.lo[i]) * 0.5f;
                a[i] = begun ? Rand(r, b.lo[i], b.hi[i]) : c + Rand(r, -m, m), e[i] = c + Rand(r, -m, m), way[i] = e[i] - a[i];
            }
            solidprops::Met m;
            solidprops::Meet(p, a, way, m);
            ++rays;
            if (m.along > 1.0f)
                continue;
            ++met;
            const float in[3] = {a[0] + way[0] * m.along, a[1] + way[1] * m.along, a[2] + way[2] * m.along};
            for (int i = 0; i < 3; ++i)
                wrong += !(in[i] > b.lo[i] - 0.002f && in[i] < b.hi[i] + 0.002f);
            behind += !(m.normal[0] * way[0] + m.normal[1] * way[1] + m.normal[2] * way[2] < 0.0f);
            odd += !(m.along >= 0.0f);
            const bool strictly = a[0] > b.lo[0] && a[0] < b.hi[0] && a[1] > b.lo[1] && a[1] < b.hi[1] && a[2] > b.lo[2] && a[2] < b.hi[2];
            inside += p.kind == solidprops::kBox && strictly;
        }
    }
    Report("S1", "every part under rays from anywhere", !wrong && !behind && !odd && !inside && met > rays / 10,
           "%d rays, %d met: %d off its box, %d with a face turned away, %d not ahead, %d from inside a closed box", rays, met, wrong, behind, odd, inside);
    // A barrel's round: what's met is at its radius; from inside a closed one nothing.
    int round = 0, off = 0, began = 0;
    for (const data::Part& p : data::kParts) {
        if (p.kind != solidprops::kBarrel)
            continue;
        const solidprops::Box3 b = solidprops::BoxOf(p);
        const int k = p.how & 3, u = k ? 0 : 1, v = k == 2 ? 1 : 2;
        for (int n = 0; n < 200; ++n) {
            const float angle = 0.0314159f * static_cast<float>(n), mu = (b.lo[u] + b.hi[u]) * 0.5f, mv = (b.lo[v] + b.hi[v]) * 0.5f, ru = (b.hi[u] - b.lo[u]) * 0.5f, rv = (b.hi[v] - b.lo[v]) * 0.5f;
            float a[3], way[3];
            a[k] = (b.lo[k] + b.hi[k]) * 0.5f, a[u] = mu + 3.0f * ru * std::cos(angle), a[v] = mv + 3.0f * rv * std::sin(angle);
            way[k] = 0.0f, way[u] = -4.0f * ru * std::cos(angle), way[v] = -4.0f * rv * std::sin(angle);
            solidprops::Met m;
            solidprops::Meet(p, a, way, m);
            ++round, off += std::fabs(m.along - 0.5f) > 0.001f;
            if ((p.how & 12) != 12)
                continue;
            solidprops::Met i;
            a[u] = mu, a[v] = mv;
            solidprops::Meet(p, a, way, i);
            began += i.along <= 1.0f;
        }
    }
    Report("S2", "barrels all round", round > 1000 && !off && !began, "%d rays at %d barrels' middles: %d not met at the radius, %d stopped on their way out from inside", round, round / 200, off, began);
    // An open crate, one of those of the kind with neither lid nor bottom: a hand goes in from above and stops at its walls from either side.
    const int crates = MeshFor(kCrates);
    int open = -1;
    for (int i = 0; crates >= 0 && i < data::kMeshes[crates].parts && open < 0; ++i) {
        const data::Part& p = data::kParts[data::kMeshes[crates].part + i];
        if (p.kind != solidprops::kPanels || p.turn >= 0)
            continue;
        const solidprops::Box3 b = solidprops::BoxOf(p);
        const float c[3] = {(b.lo[0] + b.hi[0]) * 0.5f, b.hi[1] + 0.3f, (b.lo[2] + b.hi[2]) * 0.5f}, down[3] = {0, b.lo[1] - b.hi[1] - 0.6f, 0};
        solidprops::Met m;
        solidprops::Meet(p, c, down, m);
        if (m.along > 1.0f && b.hi[1] - b.lo[1] > 0.3f)
            open = data::kMeshes[crates].part + i;
    }
    if (open >= 0) {
        const data::Part& p = data::kParts[open];
        const solidprops::Box3 b = solidprops::BoxOf(p);
        const float c[3] = {(b.lo[0] + b.hi[0]) * 0.5f, (b.lo[1] + b.hi[1]) * 0.5f, (b.lo[2] + b.hi[2]) * 0.5f};
        const float above[3] = {c[0], b.hi[1] + 0.3f, c[2]}, down[3] = {0, -1.0f, 0}, out[3] = {c[0] + 1.0f, c[1], c[2]}, in[3] = {-1.0f, 0, 0}, from[3] = {c[0], c[1], c[2]}, way[3] = {1.0f, 0, 0};
        solidprops::Met a, w, i;
        solidprops::Meet(p, above, down, a), solidprops::Meet(p, out, in, w), solidprops::Meet(p, from, way, i);
        Report("S3", "an open crate", a.along > 1.0f && w.along < 1.0f && i.along < 1.0f && w.normal[0] > 0.0f && i.normal[0] < 0.0f,
               "a ray down into it goes through where there's neither lid nor bottom; its wall stops from outside at %.2f and from inside at %.2f", static_cast<double>(w.along), static_cast<double>(i.along));
    } else {
        Report("S3", "an open crate", false, "none in the table");
    }
    // Heaps: straight down onto each place: its height; up from under it: out.
    int columns = 0, high = 0, up = 0, slopes = 0;
    for (const data::Part& p : data::kParts) {
        if (p.kind != solidprops::kHeights)
            continue;
        const solidprops::Box3 b = solidprops::BoxOf(p);
        const data::Grid& g = data::kGrids[p.from];
        for (int z = 0; z < g.nz; ++z)
            for (int x = 0; x < g.nx; ++x) {
                const uint8_t cell = data::kCells[g.cell + z * g.nx + x];
                if (cell == 255)
                    continue;
                const float at = b.lo[1] + cell / 254.0f * (b.hi[1] - b.lo[1]);
                const float a[3] = {b.lo[0] + (x + 0.5f) * (b.hi[0] - b.lo[0]) / g.nx, b.hi[1] + 1.0f, b.lo[2] + (z + 0.5f) * (b.hi[2] - b.lo[2]) / g.nz}, way[3] = {0, -(b.hi[1] - b.lo[1] + 2.0f), 0};
                solidprops::Met m;
                solidprops::Meet(p, a, way, m);
                ++columns;
                high += !(m.along <= 1.0f) ? cell > 1 : std::fabs(a[1] + way[1] * m.along - at) > 0.004f;
                slopes += m.along <= 1.0f && !(m.normal[1] > 0.05f);
                const float from[3] = {a[0], b.lo[1] - 0.5f, a[2]}, lift[3] = {0, -way[1], 0};
                solidprops::Met n;
                solidprops::Meet(p, from, lift, n);
                up += n.along <= 1.0f;
            }
    }
    Report("S4", "heaps from above and from under", columns > 3000 && !high && !up && !slopes, "%d places: %d not at their height, %d faces not up, %d stopped a ray up from under it", columns, high, slopes, up);
    // A thing turned, leaning, bigger and mirrored: as the ray in its own space.
    int turned = 0, differs = 0;
    for (int n = 0; n < 4000; ++n) {
        const int part = std::uniform_int_distribution<int>(0, static_cast<int>(std::size(data::kParts)) - 1)(r);
        const data::Part& p = data::kParts[part];
        if (p.kind == solidprops::kNone || p.turn >= 0)
            continue;
        Box b{};
        b.yaw = Rand(r, -3.0f, 3.0f), b.pitch = Rand(r, -1.4f, 1.4f);
        float axis[3][3];
        Axes(b, axis);
        Place at;
        const float size = Rand(r, 0.5f, 3.0f), mirror = n & 1 ? -1.0f : 1.0f;
        for (int k = 0; k < 3; ++k)
            for (int c = 0; c < 3; ++c)
                at.m[3 * k + c] = axis[k][c] * size * (k == 0 ? mirror : 1.0f);
        for (int c = 0; c < 3; ++c)
            at.m[9 + c] = Rand(r, -3000.0f, 3000.0f);
        solidprops::Thing t;
        t.part = static_cast<uint16_t>(part);
        if (!solidprops::Sound(at) || !solidprops::Put(t, at)) {
            ++differs;
            continue;
        }
        const solidprops::Box3 o = solidprops::BoxOf(p);
        float a[3], e[3], way[3], wa[3], we[3];
        for (int i = 0; i < 3; ++i) {
            const float m = (o.hi[i] - o.lo[i]) * 0.5f + 0.4f, c = (o.hi[i] + o.lo[i]) * 0.5f;
            a[i] = c + Rand(r, -m, m), e[i] = c + Rand(r, -m, m), way[i] = e[i] - a[i];
        }
        for (int c = 0; c < 3; ++c) {
            wa[c] = a[0] * at.m[c] + a[1] * at.m[3 + c] + a[2] * at.m[6 + c] + at.m[9 + c];
            we[c] = e[0] * at.m[c] + e[1] * at.m[3 + c] + e[2] * at.m[6 + c] + at.m[9 + c];
        }
        solidprops::Met own, world;
        solidprops::Meet(p, a, way, own);
        solidprops::MeetThing(t, wa, we, world);
        ++turned;
        const bool grazes = (own.along <= 1.0f) != (world.along <= 1.0f);  // (4,000 m off a float has a quarter of a millimetre)
        differs += grazes ? 0 : own.along <= 1.0f && std::fabs(own.along - world.along) > 0.02f;
        rays += grazes;
        if (world.along <= 1.0f) {
            const float *v = world.normal, len = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
            differs += std::fabs(len - 1.0f) > 1e-3f || v[0] * (we[0] - wa[0]) + v[1] * (we[1] - wa[1]) + v[2] * (we[2] - wa[2]) >= 0.0f;
        }
    }
    Report("S5", "turned, leaning, bigger, mirrored, kilometres off", turned > 2000 && differs <= turned / 200, "%d of them, %d not as in its own space", turned, differs);
}

// ---- T: the table ----
void RowsTable() {
    int order = 0, past = 0, turns = 0;
    const int parts = static_cast<int>(std::size(data::kParts)), meshes = static_cast<int>(std::size(data::kMeshes));
    for (int i = 0; i < meshes; ++i) {
        const data::Mesh& m = data::kMeshes[i];
        order += i && !(data::kMeshes[i - 1].name < m.name);
        past += m.part + std::max<int>(m.parts, 1) > parts || m.box[3] < m.box[0] || m.box[4] < m.box[1] || m.box[5] < m.box[2] || m.parts > 256;
    }
    for (const data::Part& p : data::kParts) {
        past += p.kind > 4;
        past += p.kind == solidprops::kPanels && (!p.how || p.from + p.how > static_cast<int>(std::size(data::kPanels)));
        past += p.kind == solidprops::kHeights && p.from >= std::size(data::kGrids);
        past += p.kind == solidprops::kBarrel && (p.how & 3) == 3;
        turns += p.turn >= static_cast<int>(std::size(data::kTurns));
    }
    for (const data::Grid& g : data::kGrids)
        past += g.cell + g.nx * g.nz > static_cast<int>(std::size(data::kCells)) || g.nx < 2 || g.nz < 2;
    Report("T1", "the table", !order && !past && !turns, "%d meshes, %d parts, %d panels: %d out of order, %d past an end, %d turns that aren't there", meshes, parts,
           static_cast<int>(std::size(data::kPanels)), order, past, turns);
    int named = 0;
    for (const char* n : {kPallet, kCrates, kRubble, kPost, kCable, kBomb, kBrick})
        named += MeshFor(n) >= 0;
    Report("T2", "the game's names, in its own letters", named == 7 && MeshFor("objects/brick_01/brick_01_mes") < 0 && MeshFor("") < 0, "%d of 7 found; a name that isn't there: none", named);
}

// ---- M: the walk ----
Place At(float x, float y, float z, float yaw = 0.0f) {
    Place p;
    p.m[0] = std::cos(yaw), p.m[2] = -std::sin(yaw), p.m[6] = std::sin(yaw), p.m[8] = std::cos(yaw), p.m[9] = x, p.m[10] = y, p.m[11] = z;
    return p;
}
using Finder = solidprops::Finder<propsmemory::Read>;
void Steps(Finder& f, const propsmemory::World& w, const float* centre, int n, unsigned long long& now) {
    for (int i = 0; i < n; ++i)
        f.Step(w.lists, w.manager, centre, now += 14), f.Round(centre, centre);
}
int Of(const Finder& f, uint32_t of) {
    for (int i = 0; i < f.Things(); ++i)
        if (f.At(i).of == of)
            return i;
    return -1;
}
void RowsWalkMemory() {
    auto w = std::make_unique<propsmemory::World>();
    auto finder = std::make_unique<Finder>(propsmemory::Read{});
    Finder& f = *finder;
    const auto box = [](const char* n) { return data::kMeshes[MeshFor(n)].box; };
    const float him[3] = {-1265.0f, 67.0f, 838.0f};
    unsigned long long now = 1000;
    const int16_t some[6] = {-50, 0, -50, 50, 100, 50};
    for (int i = 0; i < 700; ++i)
        w->Add(i % 3 ? "CompositeMeshEntity" : i % 2 ? "ClientSoldierEntity" : "SomeEntity", "props/a/something_Mesh", some, At(him[0] + (i % 40) - 20.0f, him[1], him[2] + i / 40 - 8.0f));
    const uint32_t composite = w->Add("CompositeMeshEntity", kCable, box(kCable), At(him[0] + 1, him[1], him[2])), rigid = w->Add("RigidMeshEntity", kPost, box(kPost), At(him[0] + 2, him[1], him[2])),
                   proxy = w->Add("MeshProxyEntity", kCable, box(kCable), At(him[0] - 1, him[1], him[2])), model = w->Add("ClientStaticModelEntity", kBomb, box(kBomb), At(him[0], him[1], him[2] + 2)),
                   away = w->Add("CompositeMeshEntity", kCable, box(kCable), At(him[0] + 14, him[1], him[2]));
    int16_t other[6];
    std::copy(box(kBrick), box(kBrick) + 6, other), other[3] += 20;
    const uint32_t odd = w->Add("CompositeMeshEntity", kBrick, other, At(him[0], him[1], him[2] - 1));
    Steps(f, *w, him, 12, now);
    Report("M1", "found by their classes near him", f.Things() == 4 && Of(f, composite) >= 0 && Of(f, rigid) >= 0 && Of(f, proxy) >= 0 && Of(f, model) >= 0 && Of(f, away) < 0 && Of(f, odd) < 0 && f.Tell().another > 0 &&
                                                              f.Tell().balls == 706 && !f.Tell().odd,
           "%d things of %d, the one 14 m off and the one of another size not", f.Things(), f.Tell().balls);
    const float further[3] = {him[0] + 9, him[1], him[2]};
    Steps(f, *w, further, 20, now);
    const bool nearNow = Of(f, away) >= 0;
    Steps(f, *w, him, 20, now);
    Report("M2", "walked on: the next one", nearNow && Of(f, composite) >= 0, "the one 14 m off is there after 9 m");
    // A ray at the post, before and after it's moved, still, switched off, gone.
    const auto stops = [&](float x) {
        const float a[3] = {x - 0.5f, him[1] + 0.5f, him[2]}, b[3] = {x + 0.5f, him[1] + 0.5f, him[2]};
        solidprops::Met m;
        int thing = -1;
        const float lo[3] = {a[0], a[1], a[2]};
        f.Round(lo, b);
        return f.Ray(a, b, 1.0f, m, thing);
    };
    const bool there = stops(him[0] + 2);
    propsmemory::World::Matrix(rigid + 0x10, At(him[0] + 4, him[1], him[2]));
    Steps(f, *w, him, 2, now);
    const bool leaves = !stops(him[0] + 2), moving = !stops(him[0] + 4);
    Steps(f, *w, him, 24, now);
    const bool lies = stops(him[0] + 4);
    propsmemory::Memory::Put(rigid + 8, 0x2000u);
    Steps(f, *w, him, 2, now);
    const bool hidden = !stops(him[0] + 4);
    Report("M3", "one that's moved, then hidden", there && leaves && moving && lies && hidden, "its shape left behind %s, none while it moves %s, there again once it lies %s, none hidden %s", leaves ? "no" : "YES",
           moving ? "yes" : "NO", lies ? "yes" : "NO", hidden ? "yes" : "NO");
    propsmemory::Memory::Put(composite, w->Class("SomeEntity"));
    propsmemory::Memory::Put(proxy, 0u);
    Steps(f, *w, him, 20, now);
    Report("M4", "one whose memory is another thing's now, one's gone", Of(f, composite) < 0 && Of(f, proxy) < 0 && Of(f, model) >= 0, "let go of");
    // The next level: other lists.
    auto next = std::make_unique<propsmemory::World>();
    const uint32_t first = next->Add("CompositeMeshEntity", kRubble, box(kRubble), At(him[0], him[1], him[2] + 3), 4.0f);
    Steps(f, *next, him, 2, now);
    const bool only = f.Things() == 1 && Of(f, first) >= 0;
    w.reset();
    Steps(f, *next, him, 4, now);
    Report("M5", "the next level", only && f.Things() == 1, "what was of the last one's let go of at once, the new one's found; the last one's memory gone: nothing");
    // Begun again after a while of not being asked.
    now += 5000;
    f.Step(next->lists, next->manager, him, now += 14);
    Report("M6", "asked again after a scene", f.Things() == 1, "found again that picture");
}

// ---- D: a broken thing's parts ----
void RowsClusters() {
    auto w = std::make_unique<propsmemory::World>();
    auto finder = std::make_unique<Finder>(propsmemory::Read{});
    Finder& f = *finder;
    const float him[3] = {200.0f, 10.0f, -300.0f};
    unsigned long long now = 1000;
    const int crates = MeshFor(kCrates);
    // (Others first, far off: the numbers go on to the third page.)
    for (int i = 0; i < 60; ++i)
        w->Cluster(kCrates, crates, {{9, At(him[0] + 40.0f + i, him[1], him[2])}, {8, At(him[0] + 40.0f + i, him[1], him[2])}});
    std::vector<propsmemory::World::Piece> pieces;
    int solid = 0;
    for (int i = 0; i < data::kMeshes[crates].parts; ++i)
        pieces.push_back({i, At(him[0] + 0.4f * (i % 5), him[1], him[2] + 0.4f * (i / 5), 0.3f * i)}), solid += data::kParts[data::kMeshes[crates].part + i].kind != solidprops::kNone;
    std::vector<uint32_t> numbers;
    const uint32_t c = w->Cluster(kCrates, crates, pieces, &numbers);
    Steps(f, *w, him, 12, now);
    int lying = 0, right = 0;
    const auto count = [&] {
        lying = right = 0;
        for (int i = 0; i < f.Things(); ++i) {
            const solidprops::Thing& t = f.At(i);
            lying += f.Lies(t);
            solidprops::Thing want;
            want.part = t.part;
            solidprops::Put(want, pieces[t.sub].place);
            right += !std::memcmp(want.place.m, t.place.m, sizeof(want.place.m)) && t.of == c;
        }
    };
    count();
    const int found = f.Things(), before = lying;
    Steps(f, *w, him, 20, now);
    count();
    Report("D1", "a crate's parts lying about", found == solid && right == solid && before == 0 && lying == solid, "%d of %d found, %d at their own places on three pages; %d count at once, %d after a quarter of a second", found,
           solid, right, before, lying);
    // One of them rolls.
    propsmemory::World::Matrix(w->NodeAt(numbers[9]), At(him[0] + 3.0f, him[1] + 1.0f, him[2]));
    Steps(f, *w, him, 2, now);
    const float all[2][3] = {{him[0] - 9, him[1] - 9, him[2] - 9}, {him[0] + 9, him[1] + 9, him[2] + 9}};
    int rolls = 0;
    for (int i = 0; i < 3; ++i) {
        f.Round(all[0], all[1]);
        f.Step(w->lists, w->manager, him, now += 14);
        f.Step(w->lists, w->manager, him, now += 14);
        count();
        rolls = std::max(rolls, solid - lying);
    }
    Steps(f, *w, him, 24, now);
    count();
    Report("D2", "one of them kicked away", rolls == 1 && lying == solid, "%d without a shape while it rolls, %d with one after", rolls, lying);
    // One taken away: the game puts the last in its place and counts one gone.
    const uint32_t parts = propsmemory::Memory::Word(c + 0xD0), many = static_cast<uint32_t>(pieces.size());
    const uint32_t last = parts + 0x10 + 0x80 * (many - 1), third = parts + 0x10 + 0x80 * 9;
    propsmemory::Memory::Put(third + 0x70, propsmemory::Memory::Word(last + 0x70)), propsmemory::Memory::Put(third + 0x74, propsmemory::Memory::Word(last + 0x74));
    propsmemory::Memory::Put(parts + 4, 1u);
    Steps(f, *w, him, 30, now);
    int gone = 0;
    for (int i = 0; i < f.Things(); ++i)
        gone += f.At(i).part == data::kMeshes[crates].part + 9;
    Report("D3", "one of them gone", !gone && f.Things() == solid - 1, "%d left of %d, none of its shape", f.Things(), solid);
    propsmemory::Memory::Put(w->manager + 0x60, propsmemory::Memory::Word(w->manager + 0x60) - 4);
    Steps(f, *w, him, 24, now);
    Report("D4", "the whole of it gone from the list", f.Things() == 0 && f.Tell().clusters == 0, "%d left", f.Things());
}

// Many other broken things near him: a part that flies is never solid where it has been, one that came to rest is soon, and one gone from under his hand lets go at once.
void RowsCrowd() {
    const int crates = MeshFor(kCrates);
    const int part = 9;
    const float him[3] = {200.0f, 10.0f, -300.0f}, lo[3] = {him[0] - 2, him[1] - 2, him[2] - 2}, hi[3] = {him[0] + 2, him[1] + 2, him[2] + 2};
    int ghosts = 0, pictures = 0, rest = 0, late = 0, wrong = 0;
    for (const int ms : {14, 33})
        for (const int others : {0, 1, 9, 19, 39}) {
            auto w = std::make_unique<propsmemory::World>();
            auto f = std::make_unique<Finder>(propsmemory::Read{});
            unsigned long long now = 1000;
            for (int i = 0; i < others; ++i)
                w->Cluster(kCrates, crates, {{part, At(him[0] + 3.0f + 0.1f * i, him[1], him[2] + 4.0f)}});
            Steps(*f, *w, him, 200, now);
            std::vector<uint32_t> number;
            const uint32_t c = w->Cluster(kCrates, crates, {{part, At(him[0] + 1.0f, him[1], him[2])}}, &number);
            const auto solid = [&](float x) {  // it has a shape; more than 1 cm from where it is: a ghost
                for (int i = 0; i < f->Things(); ++i)
                    if (f->At(i).of == c && Finder::Lies(f->At(i)))
                        return std::fabs(f->At(i).place.m[9] - x) > 0.01f ? 2 : 1;
                return 0;
            };
            const auto picture = [&] { f->Step(w->lists, w->manager, him, now += ms), f->Round(lo, hi); };
            for (float t = 0.0f; t < 1.5f; t += ms * 0.001f, ++pictures) {
                const float x = him[0] + 1.0f + 4.0f * t;
                propsmemory::World::Matrix(w->NodeAt(number[0]), At(x, him[1], him[2]));
                picture();
                ghosts += solid(x) != 0;
            }
            propsmemory::World::Matrix(w->NodeAt(number[0]), At(him[0] + 1.0f, him[1], him[2]));
            int n = 0;
            for (; n < 400 && !solid(him[0] + 1.0f); ++n)
                picture();
            rest = std::max(rest, n * ms);
            for (int i = 0; i < 50; ++i)
                picture(), wrong += solid(him[0] + 1.0f) != 1;
            propsmemory::World::Matrix(w->NodeAt(number[0]), At(him[0] + 3.0f, him[1], him[2]));
            for (n = 0; n < 400 && (!n || solid(him[0] + 3.0f)); ++n)
                picture();
            late = std::max(late, n);
        }
    Report("D5", "a part that flies past up to 39 other broken things", !ghosts, "solid in %d of %d pictures", ghosts, pictures);
    Report("D6", "... come to rest", rest >= 250 && rest <= 600 && !wrong, "solid after %d ms at the most, and stays so", rest);
    Report("D7", "... and gone from under his hand", late <= 3, "after %d pictures at the most", late);
}

// ---- G: rubbish ----
void RowsRubbish() {
    std::mt19937 r(11);
    int things = 0, odd = 0, wrong = 0;
    for (int run = 0; run < 300; ++run) {
        auto w = std::make_unique<propsmemory::World>();
        auto finder = std::make_unique<Finder>(propsmemory::Read{});
        const float him[3] = {0, 0, 0};
        const int crates = MeshFor(kCrates);
        for (int i = 0; i < 60; ++i)
            w->Add(i % 2 ? "CompositeMeshEntity" : i % 3 ? "MeshProxyEntity" : "ClientStaticModelEntity", kCable, data::kMeshes[MeshFor(kCable)].box, At(Rand(r, -5, 5), 0, Rand(r, -5, 5)));
        for (int i = 0; i < 6; ++i)
            w->Cluster(kCrates, crates, {{9, At(Rand(r, -5, 5), 0, 0)}, {8, At(0, 0, Rand(r, -5, 5))}});
        unsigned long long now = 1000;
        const auto spoil = [&](int n) {
            for (int i = 0; i < n; ++i) {
                const uint32_t at = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(w->m.base)) + 64 + (std::uniform_int_distribution<uint32_t>(0, w->m.used - 80)(r) & ~3u);
                static constexpr uint32_t kBad[] = {0, 1, 0xFFFFFFFFu, 0x7FC00000u, 0x10000u, 0x80000000u, 0x3F800000u, 0xCDCDCDCDu, 0x00400000u};
                const int k = std::uniform_int_distribution<int>(0, 11)(r);
                propsmemory::Memory::Put(at, k < 9 ? kBad[k] : k == 9 ? at : static_cast<uint32_t>(r()));
            }
        };
        const uint32_t heads[] = {w->lists + 0x40180 + 0x5B44, w->lists + 0x40180 + 0x120, w->lists + 0x40180 + 0x120 + 0x800, w->manager + 0x5C, w->manager + 0x60, w->manager + 0xBC, w->nodes[0], w->nodes[1], w->nodes[1] + 4,
                                  w->nodes[0] + 8, w->nodes[2] + 0x10};
        for (int step = 0; step < 40; ++step) {
            finder->Step(w->lists, w->manager, him, now += 14);
            const float a[3] = {-3, 0.05f, 0}, b[3] = {3, 0.05f, 0};
            const float lo[3] = {-9, -9, -9}, hi[3] = {9, 9, 9};
            finder->Round(lo, hi);
            solidprops::Met m;
            int thing = -1;
            if (finder->Ray(a, b, 1.0f, m, thing))
                wrong += !(m.along >= 0.0f && m.along <= 1.0f && std::isfinite(m.normal[0]) && std::isfinite(m.normal[1]) && std::isfinite(m.normal[2]));
            for (int i = 0; i < finder->Things(); ++i)
                for (float v : finder->At(i).place.m)
                    wrong += !std::isfinite(v);
            if (step % 4 == 3) {
                spoil(300);
                propsmemory::Memory::Put(heads[std::uniform_int_distribution<int>(0, static_cast<int>(std::size(heads)) - 1)(r)], step & 4 ? static_cast<uint32_t>(r()) : heads[step % std::size(heads)]);
            }
        }
        things += finder->Things(), odd += finder->Tell().odd != nullptr;
    }
    Report("G1", "300 levels spoiled as they're read", !wrong && odd > 0, "%d things left in them, %d said not to be as read, %d numbers that aren't", things, odd, wrong);
}

// ---- W: the word, whose rays, the wiring ----
void RowsWordProps() {
    char text[] = "unseenwalls 0\r\n  solidprops 0 log\r\nsolidpropsy 1\r\n# solidprops 1\r\nsolidgun 1\r\n";
    const size_t length = std::strlen(text);
    const solidprops::Word w = solidprops::Take(text), none = solidprops::Take(nullptr);
    char on[] = "solidprops 1\n", alone[] = "solidprops";
    const solidprops::Word one = solidprops::Take(on), bare = solidprops::Take(alone);
    Report("W1", "solidprops 0/1 [log]", !w.on && w.log && none.on && !none.log && one.on && !one.log && bare.on && std::strlen(text) == length && !std::strstr(text, "solidprops 0") && std::strstr(text, "unseenwalls 0") &&
                                              std::strstr(text, "solidpropsy 1") && std::strstr(text, "# solidprops 1") && std::strstr(text, "solidgun 1"),
           "on with no line; its own line alone, taken out of the text");
    using solidpropsrun::LetsThrough;
    int stops = 0, through = 0;
    for (int tag : {static_cast<int>(solid::kBarrel), static_cast<int>(solid::kPalm0), static_cast<int>(solid::kPalm1), static_cast<int>(solid::kAhead0), static_cast<int>(solid::kAhead1), static_cast<int>(solid::kUnder),
                    static_cast<int>(solid::kUnderLast), static_cast<int>(solid::kFloor0), static_cast<int>(solid::kFloor1), static_cast<int>(solid::kKeep0), static_cast<int>(solid::kKeep1), static_cast<int>(solid::kArmIn),
                    static_cast<int>(solid::kRound0), static_cast<int>(solid::kRoundLast), static_cast<int>(palmflat::kFirstTag)})
        stops += !LetsThrough(static_cast<uint8_t>(tag));
    for (int tag : {static_cast<int>(solid::kEye), static_cast<int>(solid::kEyeGrip), static_cast<int>(solid::kEyeHead), static_cast<int>(solid::kHeadMuzzle), static_cast<int>(solid::kShoulderGrip),
                    static_cast<int>(solid::kBarrelBody), static_cast<int>(solid::kBody0), static_cast<int>(solid::kBody1), static_cast<int>(solid::kFeet)})
        through += LetsThrough(static_cast<uint8_t>(tag));
    Report("W2", "whose rays", stops == 15 && through == 9, "the gun's and the hands' stop (%d of 15); a shot's own way, those at soldiers and the floor he's on don't (%d of 9)", stops, through);
    // Off: nothing read, the answers to the bit.
    auto world = std::make_unique<propsmemory::World>();
    Box b{};
    b.half[0] = b.half[1] = b.half[2] = 0.5f;
    Lay(*world, {BoxedOf(b)}, {0});
    const int16_t some[6] = {-50, 0, -50, 50, 100, 50};
    world->Add("CompositeMeshEntity", "props/a/a_long_way_down/crate_nobody_measured_01_Mesh", some, At(-1.0f, 0, 0.8f)), world->Add("RigidMeshEntity", "props/a/far_off_Mesh", some, At(8.0f, 0, 0));
    Fresh(world.get());
    const float at[3] = {0, 0, 0};
    Settle(at);
    const auto fan = [] {
        ground::FanAnswer a;
        a.n = 3;
        for (int i = 0; i < 3; ++i) {
            ground::Segment& s = a.asked[i];
            const float from[3] = {-2.0f, 0.1f * i, 0.0f}, to[3] = {2.0f, 0.1f * i, 0.0f};
            std::copy(from, from + 3, s.from), std::copy(to, to + 3, s.to);
            s.flags = solid::kWorldFlags, s.tag = i == 1 ? static_cast<uint8_t>(solid::kEye) : static_cast<uint8_t>(solid::kPalm0);
        }
        a.hit[2].hit = true, a.hit[2].along = 0.2f, a.hit[2].what = ground::kTerrain, a.hit[2].entity = 77;
        return a;
    };
    ground::FanAnswer a = fan();
    Merge(a);
    Report("W3", "a fan's answers", a.hit[0].hit && std::fabs(a.hit[0].along - 0.375f) < 1e-4f && a.hit[0].normal[0] < -0.999f && a.hit[0].what == ground::kStatic && !a.hit[0].entity && !a.hit[1].hit && a.hit[2].hit && a.hit[2].entity == 77 &&
                                          a.hit[2].what == ground::kTerrain,
           "the hand's ray stopped at %.3f, the shot's not, one the game's own wall is nearer for as it was", static_cast<double>(a.hit[0].along));
    FakeCast down;
    down.asked = {{0, 2.0f, 0}, {0, 0, 0}, 6.0f, 2}, down.result = 1, down.along = 0.9f, down.floor = 1;  // (the game's own floor under it: marble)
    FakeCast feet = down;
    feet.asked.purpose = 0, feet.result = 0, feet.floor = 0;
    solidpropsrun::Begin(world->lists, &down.asked, 1, FakeFan{}, IsWay, IsDown);
    solidpropsrun::Meet(down, false, true, 1, 0), solidpropsrun::Meet(feet, false, false, 1, 0);
    solidpropsrun::End();
    Report("W4", "a look down under a loose thing", down.result == 1 && std::fabs(down.point[1] - 0.5f) < 1e-3f && down.normal[1] > 0.999f && down.keep == solidpropsrun::kKeepMs && !down.floor && feet.result == 0,
           "the crate's top at %.3f, and it's no longer of the marble under it; the feet's own not", static_cast<double>(down.point[1]));
    char off[] = "solidprops 0\n";
    g_logged.clear();
    solidpropsrun::ReadWord(off);
    const uint32_t before = g_reads;
    ground::FanAnswer c = fan();
    const ground::FanAnswer was = fan();
    Merge(c);
    solidpropsrun::Begin(world->lists, &down.asked, 1, FakeFan{}, IsWay, IsDown);
    FakeCast same;
    same.asked = down.asked;
    solidpropsrun::Meet(same, false, true, 1, 0);
    solidpropsrun::End();
    solidpropsrun::Say(g_tick);
    bool alike = c.n == was.n;
    for (int i = 0; i < c.n; ++i) {
        const ground::SweepHit &h = c.hit[i], &k = was.hit[i];
        alike = alike && h.hit == k.hit && !std::memcmp(h.point, k.point, sizeof(h.point)) && !std::memcmp(h.normal, k.normal, sizeof(h.normal)) && !std::memcmp(&h.along, &k.along, 4) && h.what == k.what &&
                h.entity == k.entity && h.material == k.material && h.physics == k.physics && h.coarse == k.coarse && c.lost[i] == was.lost[i];
    }
    Report("W5", "solidprops 0", g_reads == before && alike && !same.result && g_logged.find("as before (solidprops 0)") != std::string::npos, "%u reads, the answers to the bit; one line: %s", g_reads - before,
           g_logged.c_str());
    char back[] = "solidprops 1 log\n";
    g_logged.clear();
    solidpropsrun::ReadWord(back);
    Settle(at);
    ground::FanAnswer d = fan();
    g_tick += 6000;
    Merge(d);
    for (int i = 0; i < 30; ++i)
        Merge(d = fan());
    g_tick += 1100;
    Merge(d = fan());
    solidpropsrun::Say(g_tick);
    solidpropsrun::Say(g_tick + 10);
    const bool said = g_logged.find("a thing the game's physics doesn't know stops the gun and the hands: dieselbarrelpallet_01_cluster (part") != std::string::npos &&
                      g_logged.find("things without physics: 1 within 10 m") != std::string::npos && g_logged.find("a box, 1.00 x 1.00 x 1.00 m) round 0.00 0.00 0.00") != std::string::npos &&
                      g_logged.find("crate_nobody_measured_01_Mesh\n") != std::string::npos && g_logged.find("far_off") == std::string::npos;
    std::printf("%s", g_logged.c_str());
    Report("W6", "the log", said && d.hit[0].hit && std::count(g_logged.begin(), g_logged.end(), '\n') == 5, "on again, what stopped it, the counts, the nearest with its place, what's drawn beside him and not measured, once each");
    char plain[] = "";
    solidpropsrun::ReadWord(plain);
    Fresh(nullptr);
    std::string ground, header, skin;
    const bool read = Slurp("src\\ground.cpp", ground) && Slurp("src\\ground.h", header) && Slurp("src\\skin.cpp", skin);
    const std::string cast = Body(ground, "void OnGameThread(uintptr_t lists, uintptr_t level) {");
    Report("X1", "ground.cpp", read && InOrder(cast, {"solidpropsrun::Begin(worldLists, todo, n, fan, isWay, isDown);", "done[cast] = CastBoth(world, todo[cast]);", "done[cast].prop = solidpropsrun::Meet(done[cast], isWay(todo[cast]), isDown(todo[cast]), kHitIt, kMissed);",
                                                      "CastFan(world, fan, fanned);", "solidpropsrun::MeetFan(fanned);", "solidpropsrun::End();", "StoreLocked(done[i], generation, castAt);"}) &&
                                  Has(cast, "q.purpose == kForWay && !(q.to[1] - q.from[1] > 10.0f);") && Has(cast, "q.purpose == kForAsker && !q.bare;") && Has(ground, "    solidpropsrun::Say(now);\n") && Has(header, "void ReadPropsWord(char* text);"),
           "asked beside the game's rays, before they're stored; said by the render thread");
    Report("X2", "skin.cpp", Has(skin, "ground::ReadPropsWord(nullptr);") && Has(skin, "ground::ReadPropsWord(text);"), "the word read, and with no file as with no line");
}

// ---- C: the time ----
void RowsCost(int crowd) {
    std::mt19937 r(3);
    const int others = crowd ? 40 : 14, broken = crowd ? 6 : 2, heaps = crowd ? 40 : 1;
    auto w = std::make_unique<propsmemory::World>();
    const float him[3] = {100.0f, 20.0f, 100.0f};
    const int16_t some[6] = {-50, 0, -50, 50, 100, 50};
    static constexpr const char* kNames[] = {kCable, kPost, kBrick, kRubble, kBomb};
    static constexpr const char* kClasses[] = {"CompositeMeshEntity", "RigidMeshEntity", "MeshProxyEntity"};
    int mine = 0;
    // A level 200 m by 200 m: 8,000 things of no matter, 2,000 of these, round him 14 of them (a heap among them) and 2 broken crates (34 parts); crowded: 40 (8 heaps), 6.
    for (int i = 0; i < 10000; ++i) {
        const bool his = i % 5 == 0, close = his && mine < others;
        const float x = close ? him[0] + Rand(r, -5, 5) : Rand(r, 0, 200), z = close ? him[2] + Rand(r, -5, 5) : Rand(r, 0, 200);
        const char* name = his ? kNames[close && mine % 5 == 3 && mine / 5 >= heaps ? 0 : mine % 5] : "props/a/other_Mesh";
        mine += his;
        w->Add(kClasses[i % 3], name, his ? data::kMeshes[MeshFor(name)].box : some, At(x, 20.0f, z, Rand(r, -3, 3)), 1.2f);
    }
    const int crates = MeshFor(kCrates);
    for (int c = 0; c < 60; ++c) {
        std::vector<propsmemory::World::Piece> pieces;
        const float x = c < broken ? him[0] + Rand(r, -4, 4) : Rand(r, 0, 200), z = c < broken ? him[2] + Rand(r, -4, 4) : Rand(r, 0, 200);
        for (int i = 0; i < data::kMeshes[crates].parts; ++i)
            pieces.push_back({i, At(x + Rand(r, -1, 1), 20.0f, z + Rand(r, -1, 1), Rand(r, -3, 3))});
        w->Cluster(kCrates, crates, pieces);
    }
    auto finder = std::make_unique<Finder>(propsmemory::Read{});
    unsigned long long now = 1000;
    LARGE_INTEGER hz{}, a{}, b{};
    QueryPerformanceFrequency(&hz);
    std::vector<float> each;
    double sum = 0.0, walking = 0.0;
    float rays[38][2][3];
    for (auto& q : rays)
        for (int c = 0; c < 3; ++c)
            q[0][c] = him[c] + Rand(r, -0.6f, 0.6f), q[1][c] = q[0][c] + Rand(r, -0.7f, 0.7f);
    int met = 0;
    for (int n = 0; n < 6000; ++n) {
        const float walk = std::sin(n * 0.01f) * 3.0f, centre[3] = {him[0] + walk, him[1] + 1.2f, him[2]};
        QueryPerformanceCounter(&a);
        finder->Step(w->lists, w->manager, centre, now += 14);
        QueryPerformanceCounter(&b);
        walking += 1e6 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(hz.QuadPart);
        float lo[3] = {centre[0] - 1.4f, centre[1] - 2.4f, centre[2] - 1.4f}, hi[3] = {centre[0] + 1.4f, centre[1] + 1.4f, centre[2] + 1.4f};
        finder->Round(lo, hi);
        for (const auto& q : rays) {
            const float from[3] = {q[0][0] + walk, q[0][1] + 0.6f, q[0][2]}, to[3] = {q[1][0] + walk, q[1][1] + 0.3f, q[1][2]};
            solidprops::Met m;
            int thing = -1;
            met += finder->Ray(from, to, 1.0f, m, thing);
        }
        QueryPerformanceCounter(&b);
        const double us = 1e6 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(hz.QuadPart);
        sum += us, each.push_back(static_cast<float>(us));
    }
    // Judged by the quietest of twenty stretches (other programs run beside this test); the whole told too.
    float middle = 1e9f;
    for (size_t k = 0; k < 20; ++k) {
        std::vector<float> part(each.begin() + k * 300, each.begin() + (k + 1) * 300);
        std::nth_element(part.begin(), part.begin() + 150, part.end());
        middle = std::min(middle, part[150]);
    }
    std::sort(each.begin(), each.end());
    const float most = crowd ? 45.0f : 10.0f;
    Report(crowd ? "C2" : "C1", crowd ? "the same in the thick of them (over the 10 wanted: its own limit)" : "2,000 of them among 10,000 things and 60 broken crates, 38 rays a picture", middle < most && finder->Things() > 25 && met > 100 && finder->Tell().passes > 100,
           "%.1f us a picture (%.1f in the middle of them all), %.1f on average (%.1f of it the walk), %.1f for the 99th of 100 (%.0f); %d near him, once through all %d in %d pictures, %d rays stopped", static_cast<double>(middle), static_cast<double>(each[each.size() / 2]), sum / 6000.0, walking / 6000.0,
           static_cast<double>(each[each.size() * 99 / 100]), static_cast<double>(most), finder->Things(), finder->Tell().balls, 6000 / std::max<int>(1, static_cast<int>(finder->Tell().passes)), met);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "cost")) {
        RowsCost(0), RowsCost(1);
        return g_failed;
    }
    std::printf("solidpropstest: crates, barrels, boxes and heaps the game's physics doesn't know (src/solidprops.h)\n");
    RowsTable();
    RowsShapes();
    RowsWalkMemory();
    RowsClusters();
    RowsCrowd();
    RowsRubbish();
    RowsWordProps();
    RowsHand();
    int checks = 0;
    const int bad = MagazinesOnProps(checks);
    g_counted += checks, g_failed += bad;
    RowsCost(0), RowsCost(1);
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
