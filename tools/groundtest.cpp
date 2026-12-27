// The game's rays as src/ground.cpp asks for them, without the game: the whole of ground.cpp compiled in here, its cast into the game's own code answered by
// a made-up world of boxes (each with the shapes a prop of the game's has: the detail one, the coarse one, both), its clocks turned by hand.
//   r1  whose rays go first, and how many a frame: the knife's and the ground's six, the loose things' twelve besides, the oldest first
//   r2  what's known answers for 20 s; asked for fresh, it's cast again meanwhile, and a crate gone from there is known to be gone
//   r3  what only the coarse shapes have counts (a floor of a group's), with "groundcoarse 0" not; the top of an unseen thing never
//   r4  the time on the game's thread: many rays at once over new places of such a floor, each answered in the end, no frame over its share
//   r5  whether rays can be had: turned off, resting after a fault, left off after the third, a bf3.exe not known
//   r6  the log's line: the rays, the coarse casts and those left for want of time each by themselves
//   r8  what isn't drawn (seenplaces.h) by the looks' answers: the fan's rays alone go on, never through glass, nor where something drawn behind it has no shape
//   r9  ... met from inside too, its far side stops nothing; a floor's shape over the drawn one taken as low as that; a fault behind such a face, or as its name's asked for, is one; the time
//   r7  a wall the level never draws (unseenwall.h): the fan's rays and the loose things' go on through it to what's behind, the feet's and a sweep don't
// Prints PASS or FAIL per check; the exit code is the failures.

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace {
unsigned long long g_tick = 1000000;
long long g_counter = 0;
unsigned long long FakeTick() { return g_tick; }
BOOL FakeCounter(LARGE_INTEGER* out) { return out->QuadPart = g_counter, TRUE; }
}  // namespace
void* CastHere();  // (this test's own, in the place of the game's)
#define GROUND_CAST CastHere()
#define GetTickCount64 FakeTick
#define QueryPerformanceCounter FakeCounter
#include "../src/ground.cpp"
#undef GetTickCount64
#undef QueryPerformanceCounter

namespace {
int g_failures = 0, g_checks = 0;
void Check(bool ok, const char* format, ...) {
    char what[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(what, sizeof(what), format, args);
    va_end(args);
    ++g_checks, g_failures += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
std::vector<std::string> g_log;

constexpr uint32_t kWorld = 0x00500000, kLists = 0x00600000, kEntity = 0x00700000;  // (numbers alone: SafeRead below answers for them)
constexpr int kDetail = 1, kCoarse = 2;
struct Prop {
    float low[3], high[3];
    int shapes;
    ground::What what;
    uint32_t entity;
    bool gone = false;
    int part = -1;
    uint32_t material = 0xFFFFFFFFu;
};
std::vector<Prop> g_props;
int g_casts = 0;
float g_cost = 5.0f;     // us a cast
bool g_fault = false, g_fromInside = false;  // every cast faults; the boxes are met from inside too, by their far side's outward normal
int g_faultWhen = 0;                      // 1: the casts begun behind x 1 fault; 2: the coarse ones do
std::vector<float> g_castX;  // each cast's from: x

// The game's cast: the ground at y 0 and the boxes, the detail shapes with flag 1, else the coarse ones.
bool __fastcall FakeCast(void*, void*, const char*, int, const Vec4* from, const Vec4* to, GameHit* hit, uint32_t flags, const void*) {
    ++g_casts;
    g_castX.push_back(from->v[0]);
    g_counter += static_cast<long long>(g_cost);
    if (g_fault || (g_faultWhen == 1 && from->v[0] > 1.0f) || (g_faultWhen == 2 && !(flags & 1u)))
        RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
    const float* a = from->v;
    const float d[3] = {to->v[0] - a[0], to->v[1] - a[1], to->v[2] - a[2]};
    float best = 2.0f, normal[3] = {};
    uint32_t entity = 0, material = 0xFFFFFFFFu;
    int part = -1;
    if (a[1] > 0.0f && to->v[1] <= 0.0f)
        best = a[1] / -d[1], normal[1] = 1.0f, entity = kEntity;
    for (const Prop& p : g_props) {
        if (p.gone || !(p.shapes & (flags & 1 ? kDetail : kCoarse)))
            continue;
        float in = -1e9f, out = 1e9f;
        int axis = 0, far_ = 0;
        bool missed = false;
        for (int i = 0; i < 3; ++i) {
            if (std::fabs(d[i]) < 1e-9f) {
                missed |= a[i] < p.low[i] || a[i] > p.high[i];
                continue;
            }
            const float t0 = ((d[i] > 0 ? p.low[i] : p.high[i]) - a[i]) / d[i], t1 = ((d[i] > 0 ? p.high[i] : p.low[i]) - a[i]) / d[i];
            if (t0 > in)
                in = t0, axis = i;
            if (t1 < out)
                out = t1, far_ = i;
        }
        if (g_fromInside && !missed && in < 0.0f && out > 0.0f && out < best && out <= 1.0f) {
            best = out, entity = p.entity, part = p.part, material = p.material;
            std::fill(normal, normal + 3, 0.0f);
            normal[far_] = d[far_] > 0 ? 1.0f : -1.0f;
            continue;
        }
        if (missed || in > out || in < 0.0f || in > 1.0f || in >= best)
            continue;
        best = in, entity = p.entity, part = p.part, material = p.material;
        std::fill(normal, normal + 3, 0.0f);
        normal[axis] = d[axis] > 0 ? -1.0f : 1.0f;
    }
    if (best > 1.0f)
        return false;
    for (int i = 0; i < 3; ++i)
        hit->point[i] = a[i] + d[i] * best, hit->normal[i] = normal[i];
    hit->entity = entity, hit->material = material, hit->along = best, hit->part[0] = part;
    return true;
}
void GameFrame(unsigned ms = 14) {
    g_tick += ms;
    OnGameThread(kLists, 0);
}
std::vector<std::pair<uint32_t, uint32_t>> g_words;  // more of the made-up memory: a place and what it holds
void Fresh() {
    ground::Clear();
    g_words.clear();
    g_props.clear();
    g_casts = 0, g_castX.clear(), g_cost = 5.0f, g_fault = false;
    std::fill(std::begin(g_coarseSeen), std::end(g_coarseSeen), CoarseSeen{});
    g_faults = 0, g_dead = false, g_restUntil = 0;
    g_tally = Tally{};
    ground::SetCoarse(true);
    g_tick += 60000;
}
// The ground asked for under a place till it's a ray's own answer: how many frames it took; its height in y.
int Asked(const float* at, float& y, ground::Hit& h, unsigned fresh = 0) {
    for (int i = 0; i < 200; ++i) {
        if (ground::Down(at, 6.0f, h, fresh) && h.source == ground::kRay) {
            y = h.point[1];
            return i;
        }
        GameFrame();
    }
    return -1;
}

void Shares() {
    Fresh();
    const float down[3] = {0.0f, -1.0f, 0.0f};
    uint32_t ways[20];
    for (int i = 0; i < 20; ++i) {
        const float a[3] = {100.0f + static_cast<float>(i), 1.0f, 0.0f}, b[3] = {a[0], down[1], 0.0f};
        ways[i] = ground::Way(a, b, 0xB4);  // (the coarse flags: one cast each)
        g_tick += 1;
    }
    ground::Hit h;
    for (int i = 0; i < 8; ++i) {
        const float a[3] = {static_cast<float>(i), 1.0f, 0.0f};
        ground::Down(a, 6.0f, h);
    }
    const float s0[3] = {50.0f, 1.0f, 0.0f}, s1[3] = {50.0f, -1.0f, 0.0f};
    const uint32_t sweep = ground::Sweep(s0, s1, 0xB5);
    ground::SetCoarse(true);
    GameFrame();
    int others = 0, mine = 0;
    bool sweepFirst = !g_castX.empty() && g_castX[0] == 50.0f, ordered = true;
    float last = 0.0f;
    for (float x : g_castX) {
        if (x >= 100.0f)
            ++mine, ordered &= x > last, last = x;
        else if (x != 50.0f)
            ++others;
    }
    ground::SweepHit back;
    Check(sweepFirst && ground::SweepBack(sweep, back) == 1 && back.hit && mine == 12 && ordered, "r1 the knife's ray first, then twelve of the loose things', the oldest first (%d)", mine);
    Check(others == 5 * 2, "r1 ... and five of the ground's in the six a frame left, each with both shapes (%d casts)", others);
    Check(ground::SweepBack(ways[0], back) == 1 && ground::SweepBack(ways[19], back) == 0, "r1 the first of them is back, the last not yet");
    GameFrame();
    Check(ground::SweepBack(ways[19], back) == 1 && back.hit && std::fabs(back.point[1]) < 0.001f, "r1 the rest a frame later");
}

void Memory() {
    Fresh();
    g_props.push_back({{-0.5f, 0.0f, -0.5f}, {0.5f, 1.0f, 0.5f}, kDetail | kCoarse, ground::kGroup, kEntity + 0x100});
    const float at[3] = {0.0f, 1.3f, 0.0f}, beside[3] = {0.03f, 1.02f, 0.0f};
    ground::Hit h;
    float y = -1.0f;
    const int took = Asked(at, y, h);
    Check(took >= 1 && took <= 2 && std::fabs(y - 1.0f) < 0.001f, "r2 the crate's top known after %d frames, at y %.2f", took, y);
    const int casts = g_casts;
    g_tick += 5500;
    bool same = ground::Down(beside, 6.0f, h) && h.source == ground::kRay && std::fabs(h.point[1] - 1.0f) < 0.001f;
    GameFrame();
    Check(same && g_casts == casts, "r2 3 cm beside and 5.5 s later it answers still, nothing cast (a group's kept 20 s, as before \"landing\")");
    g_props[0].gone = true;
    same = ground::Down(at, 6.0f, h) && std::fabs(h.point[1] - 1.0f) < 0.001f;
    Check(same, "r2 the crate gone: what's known says it's there");
    same = ground::Down(at, 6.0f, h, 200) && h.source == ground::kRay && std::fabs(h.point[1] - 1.0f) < 0.001f;
    GameFrame();
    const bool lower = ground::Down(at, 6.0f, h, 200) && h.source == ground::kRay && std::fabs(h.point[1]) < 0.001f;
    Check(same && lower, "r2 asked for no older than 0.2 s: the old answer once more, the ground under it the frame after (y %.2f)", h.point[1]);
    const int now = g_casts;
    ground::Down(at, 6.0f, h, 200);
    GameFrame();
    Check(g_casts == now, "r2 ... and not cast again before those 0.2 s are over");
}

void Coarse() {
    for (const ground::What what : {ground::kGroup, ground::kUnknown}) {
        Fresh();
        g_props.push_back({{-3.0f, 0.0f, -3.0f}, {3.0f, 0.8f, 3.0f}, kCoarse, what, kEntity + (what == ground::kGroup ? 0x100u : 0x900u)});
        const float at[3] = {0.2f, 1.1f, 0.2f}, in[3] = {0.2f, 0.5f, 0.2f};
        ground::Hit h;
        float y = -1.0f;
        Asked(at, y, h);
        const uint32_t way = ground::Way(at, in, 0xB5);
        GameFrame();
        ground::SweepHit s;
        const int back = ground::SweepBack(way, s);
        if (what == ground::kGroup) {
            Check(std::fabs(y - 0.8f) < 0.001f && back == 1 && s.hit && s.coarse && std::fabs(s.point[1] - 0.8f) < 0.001f, "r3 a group's floor only the coarse shapes have: y %.2f, met on a thing's way too", y);
            ground::SetCoarse(false);
            Asked(at, y, h);
            const uint32_t off = ground::Way(at, in, 0xB5);
            GameFrame();
            Check(std::fabs(y) < 0.001f && ground::SweepBack(off, s) == 1 && !s.hit, "r3 with \"groundcoarse 0\" the detail shapes alone: y %.2f", y);
        } else {
            Check(std::fabs(y) < 0.001f && back == 1 && !s.hit, "r3 the top of something unseen (no kind known) is no floor: y %.2f", y);
        }
    }
}

void Time() {
    Fresh();
    g_props.push_back({{-30.0f, 0.0f, -30.0f}, {30.0f, 0.8f, 30.0f}, kCoarse, ground::kGroup, kEntity + 0x100});
    g_cost = 10.0f;
    constexpr int kMany = 18;
    float worst = 0.0f;
    int most = 0, frames = 0, known = 0;
    uint32_t ways[kMany] = {};
    bool wayBack[kMany] = {};
    ground::Hit h;
    ground::SweepHit s;
    for (; frames < 200; ++frames) {
        known = 0;
        for (int i = 0; i < kMany; ++i) {
            const float at[3] = {-20.0f + 2.0f * static_cast<float>(i), 1.1f, 0.2f}, a[3] = {at[0], 1.1f, 9.0f}, b[3] = {at[0], 0.5f, 9.0f};
            known += ground::Down(at, 6.0f, h) && h.source == ground::kRay && std::fabs(h.point[1] - 0.8f) < 0.001f;
            if (wayBack[i])
                continue;
            const int back = ways[i] ? ground::SweepBack(ways[i], s) : -1;
            if (back == 1 && s.hit && s.coarse)
                wayBack[i] = true;
            else if (back < 0)
                ways[i] = ground::Way(a, b, 0xB5);
        }
        if (known == kMany && std::count(wayBack, wayBack + kMany, true) == kMany)
            break;
        const int casts = g_casts;
        const long long before = g_counter;
        GameFrame();
        most = std::max(most, g_casts - casts);
        worst = std::max(worst, static_cast<float>(g_counter - before));
    }
    // (The six's two casts each, the looks' 150 us and the loose things' 300, each with what was begun just before its end.)
    Check(known == kMany && std::count(wayBack, wayBack + kMany, true) == kMany, "r4 %d places of such a floor asked under and %d ways to it, all new, 10 us a cast: all known after %d frames", kMany,
          kMany, frames);
    Check(worst < 700.0f, "r4 ... no frame took more than %.0f us (%d casts)", worst, most);
    Check(g_tally.late > 0 && g_tally.moreCasts > 0 && g_tally.odd == 0, "r4 ... %u left for want of time, told apart from the odd (%u)", g_tally.late, g_tally.odd);
    g_lastTally = 0;
    g_log.clear();
    g_tick += 20000;
    SayTally(g_tick, 0);
    Check(g_log.size() == 1 && g_log[0].find("left for want of time)") != std::string::npos && g_log[0].find("(10 us each, at most 10)") != std::string::npos,
          "r6 the line: %s", g_log.empty() ? "none" : g_log[0].substr(0, 260).c_str());
}

// A group of three things (a bench: part 0; a wall nobody sees: parts 1 and 2; a pillar: part 3) laid out as the game's, its names letters in words.
void Walls() {
    const uint32_t group = kEntity + 0x100, owner = 0x00710000, data = 0x00711000, members = 0x00712000, physics = 0x00713000, head = 0x00714000, which = 0x00715000, kinds = 0x00716000,
                   record = 0x00717000;
    const auto name = [](uint32_t at, const char* text) {
        char padded[96] = {};
        std::strncpy(padded, text, sizeof(padded) - 1);
        for (uint32_t i = 0; i < sizeof(padded); i += 4) {
            uint32_t v;
            std::memcpy(&v, padded + i, 4);
            g_words.push_back({at + i, v});
        }
    };
    const auto make = [&](const char* wall) {
        g_words = {{group + 0x30, owner}, {owner + 0x30, group}, {owner + 0x14, data}, {data + 0x70, members}, {members - 4, 3}, {group + 0x70, physics}, {physics + 0xC, head},
                   {head, 4}, {head + 0x1C, 4}, {head + 0x20, which}, {head + 0x28, 2}, {head + 0x2C, kinds}, {which, 0x00010100}, {kinds, 0x02000005}, {kinds + 4, 9154},
                   {record + 8, 0x07000000 | 9154}, {record + 0xC, 0}, {record + 0x108, 5}, {record + 0x10C, 0}};
        const char* names[] = {"objects/bench_Mesh", wall, "architecture/pillar_Mesh"};
        const uint32_t first[] = {0, 1, 3}, last[] = {0, 2, 3};
        for (uint32_t i = 0; i < 3; ++i) {
            const uint32_t m = members + i * 0x38, prop = 0x00720000 + i * 0x1000;
            for (uint32_t w = 0; w < 0x38; w += 4)
                g_words.push_back({m + w, w == 0x10 ? prop : w == 0x20 ? first[i] : w == 0x24 ? last[i] : 0});
            g_words.push_back({prop + 0x74, prop + 0x100}), g_words.push_back({prop + 0x108, prop + 0x200});
            name(prop + 0x200, names[i]);
        }
    };
    for (const char* wall : {"props/sp01/invisiblewall_Mesh", "props/sp01/boardedwall_Mesh"}) {
        Fresh();
        g_unseen.Forget();
        make(wall);
        const bool unseen = std::strstr(wall, "invisible") != nullptr;
        // Along x: the wall's two leaves at 1.0 and 1.4, the pillar at 2; and over the floor at y 0 a leaf lying at y 0.8.
        g_props.push_back({{1.0f, 0.5f, -1.0f}, {1.05f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
        g_props.push_back({{1.4f, 0.5f, -1.0f}, {1.45f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 2, record});
        g_props.push_back({{2.0f, 0.5f, -1.0f}, {2.5f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 3, record});
        g_props.push_back({{5.0f, 0.7f, -1.0f}, {6.0f, 0.8f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
        const float a[3] = {0.0f, 1.5f, 0.0f}, b[3] = {3.0f, 1.5f, 0.0f}, over[3] = {5.5f, 1.2f, 0.0f}, under[3] = {5.5f, 0.5f, 0.0f};
        ground::Segment seg{};
        std::copy(a, a + 3, seg.from), std::copy(b, b + 3, seg.to), seg.flags = 0xB5;
        ground::FanAnswer fan;
        const uint32_t serial = ground::AskFan(&seg, 1), way = ground::Way(a, b, 0xB5), sweep = ground::Sweep(a, b, 0xB5), drop = ground::Way(over, under, 0xB5);
        for (int i = 0; i < 4; ++i)
            GameFrame();
        ground::SweepHit w, s, d;
        const bool back = serial && ground::FanBack(fan) && ground::SweepBack(way, w) == 1 && ground::SweepBack(sweep, s) == 1 && ground::SweepBack(drop, d) == 1;
        ground::Hit h;
        float y = -1.0f;
        Asked(over, y, h);
        const float at = unseen ? 2.0f : 1.0f;
        Check(back && fan.hit[0].hit && std::fabs(fan.hit[0].point[0] - at) < 0.001f && std::fabs(fan.hit[0].along - at / 3.0f) < 0.001f && std::fabs(w.point[0] - at) < 0.001f && std::fabs(s.point[0] - 1.0f) < 0.001f,
              "r7 %s: the fan's ray met x %.2f, a loose thing's way x %.2f, a sweep x %.2f", wall, fan.hit[0].point[0], w.point[0], s.point[0]);
        Check(d.hit == !unseen && std::fabs(y - (unseen ? 0.0f : 0.8f)) < 0.001f, "r7 ... let go of over one lying flat: the floor there is y %.2f%s", y, d.hit ? ", met on its way" : "");
        g_unseenOn = false;
        const uint32_t off = ground::Way(a, b, 0xB5);
        GameFrame();
        const bool got = ground::SweepBack(off, w) == 1;
        Check(got && std::fabs(w.point[0] - 1.0f) < 0.001f, "r7 ... with \"unseenwalls 0\" it stops: x %.2f", w.point[0]);
        g_unseenOn = true;
    }
    // What the eyes' depths say isn't drawn (seenplaces.h), the looks answered here by hand: nothing at the first leaf, the pillar drawn.
    for (const char* wall : {"levels/sp_paris/collisioncube_01/collisioncube_01_Mesh", "props/office_glasswall_01_Mesh"}) {
        for (const float behind : {2.55f, 0.20f}) {
            Fresh();
            g_unseen.Forget();
            make(wall);
            g_props.push_back({{1.0f, 0.5f, -1.0f}, {1.05f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
            g_props.push_back({{2.0f, 0.5f, -1.0f}, {2.5f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 3, record});
            ground::Segment seg[2] = {{{0.0f, 1.5f, 0.0f}, {3.0f, 1.5f, 0.0f}, 0xB5, 0}, {{1.6f, 1.0f, 0.0f}, {3.0f, 1.0f, 0.0f}, 0xB5, 1}};
            seenplaces::Desk& desk = seenplaces::TheDesk();
            int stopped = 0;
            float x = 0.0f, sweeps = 0.0f;
            for (int i = 0; i < 20; ++i) {
                ground::FanAnswer fan;
                ground::AskFan(seg, 2);
                const uint32_t sweep = ground::Sweep(seg[0].from, seg[0].to, 0xB5);
                GameFrame();
                ground::SweepHit s;
                if (ground::FanBack(fan) && fan.hit[0].hit)
                    x = fan.hit[0].point[0], stopped += x < 1.5f;
                if (ground::SweepBack(sweep, s) == 1)
                    sweeps = std::fmax(sweeps, s.point[0]);
                for (int eye = 0; eye < 2 && desk.backs < seenplaces::Desk::kBacks; ++eye) {
                    seenplaces::Looked& l = desk.back[desk.backs++];
                    l.asked = desk.asked, l.world = 500, l.any = 900;
                    for (int k = 0; k < l.asked.n; ++k)
                        for (seenplaces::Count& c : l.count[k])
                            c = l.asked.patch[k].at[0] < 1.5f ? seenplaces::Count{0, 64, 0, behind > 1.0f ? seenplaces::kClear : static_cast<uint8_t>(behind * 200.0f)} : seenplaces::Count{64, 0, 0, 255};
                }
            }
            const bool goes = std::strstr(wall, "cube") && behind > 1.0f;
            Check(goes ? std::fabs(x - 2.0f) < 0.001f && stopped >= 3 && stopped <= 8 : std::fabs(x - 1.0f) < 0.001f && stopped >= 18,
                  "r8 %s, %s behind it: the fan's ray met x %.2f, stopped at the first leaf %d frames of 20", wall, behind > 1.0f ? "nothing" : "something drawn with no shape 20 cm", x, stopped);
            Check(std::fabs(sweeps - 1.0f) < 0.001f, "r8 ... a sweep as before: x %.2f", sweeps);
            desk.backs = 0;
        }
    }
    // The rest of src/ground.cpp's own loop, one ray, every place within a metre behind x 1.5 (or over the floor) said not to be drawn, `code` straight behind it.
    const auto run = [&](const float* from, const float* to, uint8_t code, ground::FanAnswer& last) {
        seenplaces::Desk& desk = seenplaces::TheDesk();
        ground::Segment seg{};
        std::copy(from, from + 3, seg.from), std::copy(to, to + 3, seg.to), seg.flags = 0xB5;
        ground::Segment two[2] = {seg, {{8.0f, 1.0f, 0.0f}, {8.0f, 1.0f, 1.0f}, 0xB5, 1}};
        for (int i = 0; i < 20; ++i) {
            ground::AskFan(two, 2);
            GameFrame();
            ground::FanBack(last);
            for (int eye = 0; eye < 2 && desk.backs < seenplaces::Desk::kBacks; ++eye) {
                seenplaces::Looked& l = desk.back[desk.backs++];
                l.asked = desk.asked, l.world = 500, l.any = 900;
                for (int k = 0; k < l.asked.n; ++k)
                    for (seenplaces::Count& c : l.count[k])
                        c = l.asked.patch[k].at[0] < 1.5f || l.asked.patch[k].at[0] > 4.0f ? seenplaces::Count{0, 64, 0, code} : seenplaces::Count{64, 0, 0, seenplaces::kClear};
            }
        }
        desk.backs = 0;
    };
    const auto fresh = [&] {
        Fresh();
        g_unseen.Forget();
        g_fromInside = true, g_faultWhen = 0;
        make("levels/sp_paris/collisioncube_01/collisioncube_01_Mesh");
    };
    const float a[3] = {0.0f, 1.5f, 0.0f}, b[3] = {3.0f, 1.5f, 0.0f};
    ground::FanAnswer fan;
    fresh();
    g_props.push_back({{1.0f, 0.5f, -1.0f}, {1.03f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
    g_props.push_back({{1.05f, 0.5f, -1.0f}, {2.5f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 3, record});
    run(a, b, 10, fan);
    Check(fan.hit[0].hit && std::fabs(fan.hit[0].point[0] - 1.05f) < 0.001f && fan.hit[0].normal[0] < -0.5f && std::fabs(fan.hit[0].along - 0.35f) < 0.001f,
          "r9 a barrier 3 cm thick, 5 cm before a parapet: the parapet's own face, x %.3f", fan.hit[0].point[0]);
    fresh();
    g_props.push_back({{1.0f, 0.5f, -1.0f}, {1.045f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
    g_props.push_back({{1.05f, 0.5f, -1.0f}, {2.5f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 3, record});
    run(a, b, 10, fan);
    Check(fan.hit[0].hit && std::fabs(fan.hit[0].point[0] - 1.05f) < 0.001f, "r9 ... and 4.5 cm thick, its far side 5 mm before the parapet: x %.3f", fan.hit[0].point[0]);
    const float ends[3] = {1.04f, 1.5f, 0.0f};
    fresh();
    g_props.push_back({{1.0f, 0.5f, -1.0f}, {1.03f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
    g_props.push_back({{1.05f, 0.5f, -1.0f}, {2.5f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 3, record});
    run(a, ends, 10, fan);
    Check(!fan.lost[0] && !fan.hit[0].hit, "r9 ... a ray that ends between the two: nothing's in its way");
    fresh();
    g_props.push_back({{1.0f, 0.5f, -1.0f}, {1.8f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
    g_props.push_back({{2.0f, 0.5f, -1.0f}, {2.5f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 3, record});
    run(a, b, seenplaces::kClear, fan);
    Check(fan.hit[0].hit && std::fabs(fan.hit[0].point[0] - 2.0f) < 0.001f, "r9 a barrier 80 cm thick, its far side met from inside: what's behind it, x %.3f", fan.hit[0].point[0]);
    // A floor's shape 15 cm over what's drawn, nothing under it that has a shape: as low as what's drawn.
    fresh();
    g_props.push_back({{5.0f, 0.1f, -1.0f}, {6.0f, 0.8f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
    const float over[3] = {5.5f, 1.3f, 0.0f}, under[3] = {5.5f, 0.3f, 0.0f}, shy[3] = {5.5f, 0.7f, 0.0f};
    run(over, under, 30, fan);
    Check(fan.hit[0].hit && std::fabs(fan.hit[0].point[1] - 0.65f) < 0.001f && std::fabs(fan.hit[0].along - 0.65f) < 0.001f && fan.hit[0].normal[1] > 0.9f, "r9 a floor's shape 15 cm over the drawn floor: as low as that, y %.3f",
          fan.hit[0].point[1]);
    run(over, shy, 30, fan);
    Check(!fan.lost[0] && !fan.hit[0].hit, "r9 ... a ray that doesn't come so low meets nothing");
    fresh();
    g_props.push_back({{5.0f, 0.1f, -1.0f}, {6.0f, 0.8f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
    run(over, under, seenplaces::kHalves + 15, fan);
    Check(fan.hit[0].hit && std::fabs(fan.hit[0].point[1] - 0.8f) < 0.001f, "r9 ... where only the sight of what's under it ends: the shape's own height, y %.3f", fan.hit[0].point[1]);
    // Faults: the fan's own way with them, whichever of the casts it was. And the name's cast is in the ray's time.
    for (const int when : {1, 2}) {
        fresh();
        g_props.push_back({{1.0f, 0.5f, -1.0f}, {1.03f, 3.0f, 1.0f}, kDetail | kCoarse, ground::kGroup, group, false, 1, record});
        const int before = g_fanFaults.load();
        const int level = g_bothLevel.exchange(0);
        g_faultWhen = when;
        run(a, b, 10, fan);
        Check(g_fanFaults.load() > before, "r9 a fault %s: told (%d)", when == 1 ? "behind such a face" : "as its name's asked for", g_fanFaults.load() - before);
        g_faultWhen = 0;
        g_bothLevel = level, g_fanFaults = 0, g_faults = 0, g_dead = false, g_restUntil = 0;
    }
    g_fromInside = false;
    g_words.clear();
}

// A crate the game's physics doesn't know (solidprops.h) over the ground: a floor for a loose thing (Planes), none for a thrown grenade (Down), whoever asked first.
void Props() {
    Fresh();
    const float at[3] = {0.0f, 1.3f, 0.0f}, none[3] = {};
    const auto crate = [&] {  // (its answer as the game's thread hands it on)
        Cast c{};
        std::copy(at, at + 3, c.asked.from);
        c.asked.reach = 6.0f, c.asked.flags = g_flags.load(), c.asked.purpose = kForAsker;
        c.result = kHitIt, c.point[1] = 0.8f, c.normal[1] = 1.0f, c.index = c.physics = -1, c.what = ground::kStatic, c.keep = solidpropsrun::kKeepMs, c.prop = true;
        std::lock_guard lock(g_mutex);
        StoreLocked(c, g_generation, g_tick);
    };
    ground::Hit h;
    ground::Plane p[1];
    float y = -1.0f;
    crate();
    const bool rests = ground::Planes(at, none, p, 1) == 1 && p[0].source == ground::kRay && std::fabs(p[0].point[1] - 0.8f) < 0.001f;
    const bool first = ground::Down(at, 6.0f, h) && h.source == ground::kRay;
    Asked(at, y, h);
    Check(rests && !first && std::fabs(y) < 0.001f, "r8 a crate without physics known there: a magazine rests on it, a grenade's own floor is the ground under it (y %.2f)", y);
    const bool still = ground::Planes(at, none, p, 1) == 1 && std::fabs(p[0].point[1] - 0.8f) < 0.001f;
    Fresh();
    Asked(at, y, h);
    const bool own = ground::Planes(at, none, p, 1) != 1 || p[0].source != ground::kRay;  // (the grenade's answer isn't the magazine's: it asks for itself)
    char off[] = "solidprops 0\n", on[] = "solidprops 1\n";
    ground::ReadPropsWord(off);
    Fresh();
    Asked(at, y, h);
    const bool shared = ground::Planes(at, none, p, 1) == 1 && p[0].source == ground::kRay && std::fabs(p[0].point[1]) < 0.001f;
    ground::ReadPropsWord(on);
    Check(still && own && shared, "r8 ... neither answers for the other; with \"solidprops 0\" one ray does for both, as before");
}

void Can() {
    Fresh();
    Check(ground::Casting(), "r5 rays can be had");
    ground::SetOn(false);
    const bool off = ground::Casting();
    ground::SetOn(true);
    gamebuild::Set(gamebuild::kUnknown);
    const bool unknown = ground::Casting();
    gamebuild::Set(gamebuild::kOriginal);
    Check(!off && !unknown && ground::Casting(), "r5 not with \"ground 0\", nor in a bf3.exe not known");
    const float a[3] = {0.0f, 1.0f, 0.0f}, b[3] = {0.0f, -1.0f, 0.0f};
    for (int i = 0; i < 3; ++i) {
        g_fault = true;
        ground::Way(a, b, 0xB5);
        GameFrame();
        g_fault = false;
        const bool resting = !ground::Casting();
        g_tick += 5100;
        Check(resting && ground::Casting() == (i < 2), i < 2 ? "r5 a fault in a cast: none for 5 s, then again" : "r5 the third fault: none any more");
    }
}
}  // namespace

// ---------------------------------------------------------------- what ground.cpp calls
namespace camera {
bool SafeRead(uintptr_t address, void* out, size_t size) {
    // (The words of r7's group: any number of whole ones, or bytes of one.)
    if (!g_words.empty()) {
        std::vector<uint8_t> got(size + 8);
        const uintptr_t begin = address & ~uintptr_t{3};
        bool all = true;
        for (uintptr_t at = begin; at < address + size && all; at += 4) {
            const auto w = std::find_if(g_words.begin(), g_words.end(), [&](const auto& k) { return k.first == at; });
            if ((all = w != g_words.end()))
                std::memcpy(got.data() + (at - begin), &w->second, 4);
        }
        if (all) {
            std::memcpy(out, got.data() + (address - begin), size);
            return true;
        }
    }
    if (size != 4)
        return false;
    uint32_t v = 0;
    if (address == kWorldAt)
        v = kWorld;
    else if (address == kWorld)
        v = static_cast<uint32_t>(static_cast<uintptr_t>(kWorldVtable));
    else if (address == kWorld + kCasterAt)
        v = static_cast<uint32_t>(static_cast<uintptr_t>(kCasterVtable));
    else if (address == kWorld + kListsAt)
        v = kLists;
    else if (address == kEntity)
        v = 0x02082470;  // (the terrain)
    else if (address == kEntity + 0x100)
        v = 0x020842D8;  // (a group of meshes)
    else if (address == kEntity + 0x900)
        v = 0x02080000;  // (no kind of the table's)
    else
        return false;
    std::memcpy(out, &v, 4);
    return true;
}
}  // namespace camera
namespace logx {
void Write(const char* format, ...) {
    char line[1600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx
void* CastHere() { return reinterpret_cast<void*>(&FakeCast); }
MH_STATUS WINAPI MH_CreateHook(LPVOID, LPVOID, LPVOID*) { return MH_ERROR_NOT_INITIALIZED; }
MH_STATUS WINAPI MH_RemoveHook(LPVOID) { return MH_ERROR_NOT_INITIALIZED; }
MH_STATUS WINAPI MH_EnableHook(LPVOID) { return MH_ERROR_NOT_INITIALIZED; }
MH_STATUS WINAPI MH_DisableHook(LPVOID) { return MH_ERROR_NOT_INITIALIZED; }

int main() {
    g_ticksPerSecond.QuadPart = 1000000;
    Shares();
    Memory();
    Coarse();
    Time();
    Walls();
    Props();
    Can();
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures;
}
