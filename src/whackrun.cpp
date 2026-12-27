#include "whackrun.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "brass.h"
#include "gamebuild.h"
#include "guardread.h"
#include "log.h"
#include "minefind.h"
#include "sounds.h"

namespace {

using whackdown::Put;
using whackdown::Stage;

// The two worlds (pickups.cpp's own, checked by their vtables before anything of them is read).
struct WorldAt {
    gamebuild::Va world, vtable;
    uint32_t data;
};
WorldAt g_world[2] = {{0x0236B60C, 0x020D60A8, minefind::kServerData}, {0x023813A0, 0x0213C578, minefind::kClientData}};
constexpr int kReads = 400;            // entities looked at in a frame, at most, of either world (read in place: guardread.h)
constexpr float kLookMost = 3.0f;      // s after its count went down one is looked for
constexpr float kRoundEvery = 0.5f;    // s between two looks once every one is found
constexpr int kFoundMost = 16;

std::mutex g_whackMutex;
whackdown::Words g_whackReading, g_whackWords, g_whackNow;

Put g_put[whackdown::kMost];
int g_lastId = 0, g_countWas = -1;
uint32_t g_data = 0;  // the shot's ProjectileData, kept once its weapon is gone with the last one
minefind::Look g_find[2];
minefind::Found g_found[2][kFoundMost];
int g_foundCount[2] = {};
float g_rest[2] = {};      // s till that world is looked at again
uint32_t g_worldWas[2] = {};  // each world as last seen while one is out, whatever the look for them made of it
float g_eye[3] = {}, g_look[3] = {};
ULONGLONG g_lookAt = 0;       // when those were told, 0 never
float g_lookMs = 0.0f;        // the longest look of a frame since the last line that said it

bool ReadGame(uint32_t at, void* out, size_t n) { return at > 0x10000 && guardread::Read(static_cast<uintptr_t>(at), out, n); }

// Whether a world one was put in has gone or is another now: through a load its pointer is null for seconds, then the next level's.
bool WorldLeft() {
    bool left = false;
    for (int w = 0; w < 2; ++w) {
        uint32_t world = 0, vt = 0;
        if (!ReadGame(static_cast<uint32_t>(static_cast<uintptr_t>(g_world[w].world)), &world, 4) || !world || !ReadGame(world, &vt, 4) ||
            vt != static_cast<uint32_t>(static_cast<uintptr_t>(g_world[w].vtable)))
            world = 0;
        left = left || (g_worldWas[w] && world != g_worldWas[w]);
        g_worldWas[w] = world;
    }
    return left;
}
bool CanBeSeen(const Put& p) { return !g_lookAt || GetTickCount64() - g_lookAt > 200 || whackdown::InPicture(g_eye, g_look, p.point); }

Put* ById(int id) {
    for (Put& p : g_put)
        if (p.stage != Stage::kFree && p.id == id)
            return &p;
    return nullptr;
}
float Apart(const float a[3], const float b[3]) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return grenade::detail::Length(d);
}

// The knock of it: the game's own sound of a gun let fall on that ground (as the magazines' first landing), louder the harder.
void Knock(int physics, int what, float speed) {
    const int g = brass::GroundOf(brass::Values{}, what, physics);
    const char* ground = g == brass::kWood ? "wood" : g == brass::kMetal ? "metal" : g == brass::kGrass || g == brass::kCarpet || g == brass::kSnow ? "grass"
                       : g == brass::kDirt || g == brass::kGravel || g == brass::kSand ? "dirt" : "tarmac";
    static int s_take = 0;
    char name[40];
    sprintf_s(name, "land_%s_v%d_loose", ground, s_take++ % 3);
    sounds::PlayAt(name, 0.0f, std::fmin(0.6f + 0.2f * std::fmax(speed, 0.0f), 1.2f), 1.0f);
}
int g_physics[whackdown::kMost] = {}, g_what[whackdown::kMost] = {};

void Say(const Put& p, int stands) {
    char at[2][120] = {"not found", "not found"};
    float m[16];
    for (int w = 0; w < 2; ++w)
        if (const uint32_t entity = w ? p.client : p.server; entity && minefind::TransformOf(ReadGame, entity, m)) {
            const float turn = std::acos(std::fmax(-1.0f, std::fmin(1.0f, m[8] * p.mine[2] + m[9] * p.mine[6] + m[10] * p.mine[10]))) * 57.29578f;
            sprintf_s(at[w], "at (%.2f %.2f %.2f), %.0f mm from the spot, turned %.0f degrees from the copy", m[12], m[13], m[14], Apart(m + 12, p.point) * 1000.0f, turn);
        }
    uint8_t fixed = 0;
    const bool read = p.server && ReadGame(p.server + minefind::kServerAttached, &fixed, 1);
    Log("Charge: the game's own claymore %d %s %.2f s after it was put (%d stood before it): the server's %s%s; the client's %s; the look for it %.2f ms of a frame at the most", p.id,
        p.stage == Stage::kStands ? "seen in both eyes, the mod's copy gone," : "not seen in both eyes yet, the mod's copy still there,", p.t, stands, at[0],
        !read ? "" : fixed ? ", fixed" : ", not fixed (falling, or let fall)", at[1], g_lookMs);
    g_lookMs = 0.0f;
}

// What a round of that world found, given to the ones put down.
void Take(int w) {
    const minefind::Found* found = g_found[w];
    const int n = g_foundCount[w];
    const auto has = [&](uint32_t e) { return std::any_of(found, found + n, [&](const minefind::Found& f) { return f.entity == e; }); };
    const auto of = [w](Put& p) -> uint32_t& { return w ? p.client : p.server; };
    for (Put& p : g_put)
        if (p.stage != Stage::kFree && of(p)) {
            if (has(of(p))) {
                p.lost = w && p.server ? p.lost : 0;
            } else if (w && p.server) {
                p.client = 0;  // (the server's says whether it's there)
            } else if (++p.lost >= 2) {
                Log("Charge: the game's own claymore %d gone from its world (gone off, or taken away)%s", p.id, p.stage == Stage::kStands ? "" : ": the mod's copy with it");
                p = Put{};
            }
        }
    for (int i = 0; i < n; ++i) {
        if (std::any_of(std::begin(g_put), std::end(g_put), [&](Put& p) { return p.stage != Stage::kFree && of(p) == found[i].entity; }))
            continue;
        Put* nearest = nullptr;
        for (Put& p : g_put)
            if ((p.stage == Stage::kAsked || p.stage == Stage::kOut) && !of(p) && (!nearest || Apart(found[i].at + 12, p.point) < Apart(found[i].at + 12, nearest->point)))
                nearest = &p;
        if (nearest)
            of(*nearest) = found[i].entity;
    }
}

}  // namespace

namespace whackrun {

bool ReadWord(const char* line) { return whackdown::ReadLine(line, g_whackReading); }
void BeginWords() { g_whackReading = whackdown::Words{}; }
void EndWords() {
    std::lock_guard lock(g_whackMutex);
    const bool changed = g_whackReading.on != g_whackWords.on || g_whackReading.back != g_whackWords.back || g_whackReading.steep != g_whackWords.steep || g_whackReading.speed != g_whackWords.speed ||
                         g_whackReading.solid != g_whackWords.solid;
    g_whackWords = g_whackReading;
    if (changed)
        Log("Charge: weapon.txt: whackdown %d, whackstart %.0f %.0f %.1f, chargesolid %d", g_whackWords.on ? 1 : 0, g_whackWords.back * 100.0f, g_whackWords.steep, g_whackWords.speed, g_whackWords.solid ? 1 : 0);
}
const whackdown::Words& Now() { return g_whackNow; }

int Add(int side, const float point[3], const float normal[3], const float front[3], const float held[12], float gap, int physics, int what, float speed) {
    Put p;
    p.stage = Stage::kWaits;
    p.side = side, p.gap = gap, p.falls = whackdown::FallTime(gap);
    std::memcpy(p.point, point, 12), std::memcpy(p.normal, normal, 12), std::memcpy(p.front, front, 12), std::memcpy(p.held, held, 48);
    if (!whackdown::Stand(point, normal, front, p.mine, p.copy))
        return 0;
    Put* to = nullptr;
    for (const Stage s : {Stage::kFree, Stage::kStands, Stage::kOut}) {  // (no room: the oldest whose own stands, else the oldest that's out)
        for (Put& q : g_put)
            if (q.stage == s && (!to || q.id < to->id))
                to = &q;
        if (to)
            break;
    }
    if (!to)
        return 0;
    p.id = ++g_lastId;
    *to = p;
    const int i = static_cast<int>(to - g_put);
    g_physics[i] = physics, g_what[i] = what;
    if (p.falls <= 0.0f)
        to->landed = true, Knock(physics, what, speed);
    g_rest[0] = g_rest[1] = 0.0f;
    return p.id;
}
const Put* Due() {
    const Put* due = nullptr;
    for (const Put& p : g_put)
        if (p.stage == Stage::kWaits && (!due || p.id < due->id))
            due = &p;
    return due && due->t >= due->falls - whackdown::kAskEarly ? due : nullptr;
}
void Asked(int id) {
    if (Put* p = ById(id))
        p->stage = Stage::kAsked;
}
void Out(int id) {
    if (Put* p = ById(id))
        p->stage = Stage::kOut;
}
void Drop(int id) {
    if (Put* p = ById(id))
        *p = Put{};
}
int Pending() {
    return static_cast<int>(std::count_if(std::begin(g_put), std::end(g_put), [](const Put& p) { return p.stage == Stage::kWaits || p.stage == Stage::kAsked; }));
}
bool Any() {
    return std::any_of(std::begin(g_put), std::end(g_put), [](const Put& p) { return p.stage != Stage::kFree; });
}
bool ClearFor(const float body[12]) {
    const Put* last = nullptr;
    for (const Put& p : g_put)
        if (p.stage != Stage::kFree && (!last || p.id > last->id))
            last = &p;
    for (const Put& p : g_put) {
        if (p.stage == Stage::kFree)
            continue;
        float now[12];
        whackdown::FallPose(p.held, p.mine, p.copy, p.gap, p.t, now);
        if (!whackdown::ClearOf(body, p.mine, now, &p == last))
            return false;
    }
    return true;
}
void NoteLook(const float eye[3], const float look[3]) {
    std::memcpy(g_eye, eye, 12), std::memcpy(g_look, look, 12);
    g_lookAt = GetTickCount64();
}

void Frame(float dt, uint32_t data, int count) {
    {
        std::lock_guard lock(g_whackMutex);
        g_whackNow = g_whackWords;
    }
    const int drawn[2] = {g_drawn[0].exchange(0, std::memory_order_relaxed), g_drawn[1].exchange(0, std::memory_order_relaxed)};
    if (!Any()) {
        g_worldWas[0] = g_worldWas[1] = g_data = 0;
        g_foundCount[0] = g_foundCount[1] = 0;
        g_find[0] = g_find[1] = minefind::Look{};
        g_countWas = count >= 0 ? count : g_countWas;
        g_watch.store(false, std::memory_order_relaxed);
        return;
    }
    if (WorldLeft()) {  // (a level's end or a checkpoint's load: nothing of this one stands in the next, nor is anything of it to be looked for there)
        const int n = static_cast<int>(std::count_if(std::begin(g_put), std::end(g_put), [](const Put& p) { return p.stage != Stage::kFree && p.stage != Stage::kStands; }));
        Log("Charge: the level those claymores were put in is gone (a load): %d of the mod's copies gone with it", n);
        for (Put& p : g_put)
            p = Put{};
        g_data = 0;
        g_foundCount[0] = g_foundCount[1] = 0;
        g_find[0] = g_find[1] = minefind::Look{};
        g_countWas = count;
        g_watch.store(false, std::memory_order_relaxed);
        return;
    }
    // More carried than before: a checkpoint loaded, or a new life: what stood there is not this one's. (One whose own was found is looked for again: gone
    // from the world, it goes with it.)
    if (count >= 0 && g_countWas >= 0 && count > g_countWas)
        for (Put& p : g_put)
            if (p.stage != Stage::kStands && !p.server && !p.client)
                p = Put{}, g_rest[0] = g_rest[1] = 0.0f;
    if (count >= 0)
        g_countWas = count;
    bool waits = false, looking = false;
    int stands = 0;
    for (const Put& p : g_put)
        stands += p.stage == Stage::kStands && CanBeSeen(p);
    for (Put& p : g_put) {
        if (p.stage == Stage::kFree)
            continue;
        p.t += dt;
        if (!p.landed && p.t >= p.falls)
            p.landed = true, Knock(g_physics[&p - g_put], g_what[&p - g_put], whackdown::kGravity * p.falls);
        if (HandsOver(p, drawn, stands, dt)) {
            p.stage = Stage::kStands;
            Say(p, stands);
            ++stands;
        } else if (p.stage == Stage::kOut && !p.said && p.outFor > 3.0f) {
            p.said = true;
            Say(p, stands);
        }
        waits = waits || p.stage == Stage::kOut;
        looking = looking || ((p.stage == Stage::kAsked || p.stage == Stage::kOut) && p.outFor < kLookMost && (!p.server || !p.client));
    }
    g_watch.store(waits, std::memory_order_relaxed);
    if (data)
        g_data = data;
    if (!g_data)
        return;
    LARGE_INTEGER from, to, rate;
    QueryPerformanceCounter(&from);
    for (int w = 0; w < 2; ++w) {
        if ((g_rest[w] -= dt) > 0.0f && !(looking && g_find[w].learned >= 0))
            continue;
        if (!looking && g_find[w].learned < 0)
            continue;  // (never found: looked for no more)
        if (g_find[w].list == 0 && g_find[w].left <= 0 && !g_find[w].segment)
            g_foundCount[w] = 0;
        const bool through = minefind::Step(ReadGame, g_find[w], static_cast<uint32_t>(static_cast<uintptr_t>(g_world[w].world)), static_cast<uint32_t>(static_cast<uintptr_t>(g_world[w].vtable)),
                                            g_world[w].data, g_data, kReads, g_found[w], kFoundMost, g_foundCount[w]);
        if (!through)
            continue;
        Take(w);
        g_rest[w] = looking ? 0.05f : kRoundEvery;
    }
    QueryPerformanceCounter(&to), QueryPerformanceFrequency(&rate);
    g_lookMs = std::fmax(g_lookMs, static_cast<float>(to.QuadPart - from.QuadPart) * 1000.0f / static_cast<float>(rate.QuadPart));
}

int Copies(float world[][12], int origin[][3]) {
    int n = 0;
    for (const Put& p : g_put) {
        if (p.stage == Stage::kFree || p.stage == Stage::kStands)
            continue;
        whackdown::FallPose(p.held, p.mine, p.copy, p.gap, p.t, world[n]);
        for (int i = 0; i < 3; ++i)
            origin[n][i] = static_cast<int>(std::floor(world[n][i * 4 + 3])), world[n][i * 4 + 3] -= static_cast<float>(origin[n][i]);
        ++n;
    }
    return n;
}

}  // namespace whackrun
