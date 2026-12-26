// The loose things pushed and carried, at run time (loosepushrun.h). The frame's thread: the hand on one, its grip, what it asks, the hand drawn on what it
// carries, the log. The server's thread (pickups.cpp's interaction hook, as the knife's stab: stabkillrun.cpp): the server's own thing looked at anew and the
// game's own functions called on it. The server's physics makes its whole step later in the same tick, on that thread, and waits for its end there
// (docs/research/loosegrab.md 3): none is under way here.
#include "loosepushrun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "camera.h"
#include "gamebuild.h"
#include "ground.h"
#include "input.h"
#include "log.h"
#include "loosepush.h"
#include "palmflat.h"
#include "palmflatrun.h"
#include "toygrabrun.h"

namespace {

using loosepush::Body;
using loosepush::No;
const char* const kSide[2] = {"left", "right"};
const auto g_read = [](uint32_t at, void* out, size_t n) { return camera::SafeRead(at, out, n); };

loosepush::Addr g_addr;
loosepush::Table g_table = loosepush::GameTable();
std::atomic<int> g_proved{0};  // 0 not looked at, 1 as read, -1 not
std::atomic<bool> g_dead{false};
std::atomic<DWORD> g_fault{0}, g_thread{0}, g_otherThread{0};

// ---- Asked and told: the lock held for a copy only, never over a call or a read of the game's ----
struct Asked {
    loosepush::Ask ask;
    float client[16] = {};  // the thing as drawn, that frame
};
struct Told {               // of what a hand asked last
    uint32_t client = 0, server = 0;
    No no = No::kNone;
    bool lost = false;      // the server's own one not found (of seen)
    int seen = 0, calls = 0;
    bool lifts = true;
    float kg = 0.0f, most = 0.0f;  // its weight; the hardest knock (N s)
    float from[3] = {}, at[3] = {};
    double micros = 0.0;
};
std::mutex g_mutex;
Asked g_asked[2];
Told g_told[2];
std::atomic<unsigned long long> g_askedAt{0};

LONGLONG Ticks() {
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}
double Seconds(LONGLONG n) {
    static const double s_each = [] {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart ? f.QuadPart : 1);
    }();
    return static_cast<double>(n) * s_each;
}

// ---- The server's thread's ----
using KnockFn = void(__fastcall*)(void* physics, void* edx, const float* knock, const float* at);  // thiscall, ret 8
using SpeedFn = void(__fastcall*)(void* physics, void* edx, const float* v);                        // thiscall, ret 4
DWORD KnockGuarded(uint32_t physics, const float* knock, const float* at) {
    __try {
        reinterpret_cast<KnockFn>(static_cast<uintptr_t>(g_addr.knock))(reinterpret_cast<void*>(static_cast<uintptr_t>(physics)), nullptr, knock, at);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return GetExceptionCode() ? GetExceptionCode() : 1;
    }
    return 0;
}
DWORD LeadGuarded(uint32_t physics, const float* speed, const float* turning) {
    __try {
        reinterpret_cast<SpeedFn>(static_cast<uintptr_t>(g_addr.speed))(reinterpret_cast<void*>(static_cast<uintptr_t>(physics)), nullptr, speed);
        reinterpret_cast<SpeedFn>(static_cast<uintptr_t>(g_addr.turning))(reinterpret_cast<void*>(static_cast<uintptr_t>(physics)), nullptr, turning);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return GetExceptionCode() ? GetExceptionCode() : 1;
    }
    return 0;
}
struct Pair {
    uint32_t client = 0, server = 0;
    unsigned long long tried = 0;
    int seen = 0;
};
Pair g_pair[4];
int g_pairNext = 0;
LONGLONG g_last = 0;

// The server's own of a client's thing, looked at now. kNone: b is it, and may be moved.
No Server(const Asked& q, Body& b, bool& lost, int& seen) {
    const unsigned long long now = GetTickCount64();
    lost = false;
    Pair* pair = nullptr;
    for (Pair& p : g_pair)
        if (p.client == q.ask.client)
            pair = &p;
    if (pair && pair->server) {
        const No no = loosepush::Look(g_read, g_addr, pair->server, true, b);
        const float d[3] = {b.pose[12] - q.client[12], b.pose[13] - q.client[13], b.pose[14] - q.client[14]};
        if (no != No::kGone && std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) < 2.0f)
            return no;
        pair->server = 0;  // (another in its place)
    } else if (pair && now - pair->tried < 500) {
        lost = true, seen = pair->seen;
        return No::kGone;
    }
    if (!pair)
        pair = &g_pair[g_pairNext++ % 4], *pair = Pair{};
    pair->client = q.ask.client, pair->tried = now;
    Body c;
    if (loosepush::Look(g_read, g_addr, q.ask.client, false, c) != No::kNone)
        return No::kGone;
    pair->server = loosepush::Twin(g_read, g_addr, c, pair->seen);
    seen = pair->seen;
    lost = !pair->server;
    return lost ? No::kGone : loosepush::Look(g_read, g_addr, pair->server, true, b);
}

// ---- The frame's thread's ----
struct Side {
    loosepush::Grip grip;
    uint32_t touched = 0;              // the client's physics entity of the one it's on, and when
    unsigned long long touchedAt = 0;
    uint32_t carries = 0;
    unsigned long long carriedAt = 0;
    float squeeze = 0.0f;
    bool haveBones = false;
    float bones[handpose::kBones][12] = {};  // its fingers before the grip closed
    // What it did, for the log.
    uint32_t doing = 0;
    unsigned long long lastAt = 0;
    float shownFrom[3] = {}, shownAt[3] = {};
    float fastest = 0.0f;
    bool carried = false;
    loosepush::Walk walk;              // how he goes himself, at that hand
};
Side g_side[2];
std::atomic<uint32_t> g_holds[2] = {};
uint32_t g_refused[16] = {};
int g_refusedNext = 0;

void Prove() {
    if (g_proved.load(std::memory_order_relaxed) != 0 || !gamebuild::Known())
        return;
    if (gamebuild::Current() == gamebuild::kUpdate1210)
        g_addr = loosepush::u1210::GameAddr(), g_table = loosepush::u1210::GameTable();
    const uint32_t base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    const char* const no = base != gamebuild::kImageBase ? "its image's place (0x400000)" : loosepush::NotAsRead(g_read, g_addr, g_table);
    if (no)
        Log("Loose grab: %s isn't as read in this bf3.exe: no hand pushes or carries the game's loose things this session", no);
    else
        Log("Loose grab: the game's own ways to move a loose thing are as read (%d pieces of code): a hand pushes a chair or a camera, its grip carries it, a swing throws it (weapon.txt loosegrab 1; 3: without this)",
            g_table.codes);
    g_proved.store(no ? -1 : 1, std::memory_order_release);
}
bool On() {
    return loosepushrun::Wanted() && g_proved.load(std::memory_order_relaxed) == 1 && !g_dead.load(std::memory_order_relaxed);
}
// Once for each thing that can't be moved.
void Refused(uint32_t client, const Told& t, const char* which) {
    for (uint32_t r : g_refused)
        if (r == client)
            return;
    g_refused[g_refusedNext++ % 16] = client;
    if (t.lost)
        Log("Loose grab: the thing by the %s hand isn't moved: the server's own one of it wasn't found (%d of its class looked at)", which, t.seen);
    else
        Log("Loose grab: the thing by the %s hand isn't moved: %s", which, loosepush::Text(t.no));
}
// Whether the server says it may be moved, as a hand by it asked.
bool May(int s, uint32_t client) {
    std::lock_guard lock(g_mutex);
    return g_told[s].client == client && g_told[s].server && g_told[s].no == No::kNone;
}
float Apart(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}
// A push or a carrying over for half a second: what came of it.
void Over(int s, unsigned long long now) {
    Side& h = g_side[s];
    if (!h.doing || now - h.lastAt < 500)
        return;
    Told t;
    {
        std::lock_guard lock(g_mutex);
        t = g_told[s];
    }
    if (t.client == h.doing && t.calls)
        Log("Loose grab: the %s hand %s a thing of %.1f kg: %d calls (%.0f us the last), the hardest knock %.1f N s, the hand at %.1f m/s at the most; the game's own went %.0f cm, the one drawn %.0f cm%s", kSide[s],
            h.carried ? "carried" : "pushed", static_cast<double>(t.kg), t.calls, t.micros, static_cast<double>(t.most), static_cast<double>(h.fastest), static_cast<double>(Apart(t.from, t.at) * 100.0f),
            static_cast<double>(Apart(h.shownFrom, h.shownAt) * 100.0f), t.lifts ? "" : ", too heavy to lift: dragged");
    h.doing = 0, h.fastest = 0.0f, h.carried = false;
}
void Does(int s, const Body& b, bool carries, float speed, unsigned long long now) {
    Side& h = g_side[s];
    if (h.doing != b.physics) {
        h.lastAt = 0;
        Over(s, now);
        h.doing = b.physics;
        std::memcpy(h.shownFrom, b.pose + 12, sizeof(h.shownFrom));
        std::lock_guard lock(g_mutex);
        Told& t = g_told[s];
        if (t.client != b.physics)
            t = Told{};
        t.calls = 0;  // (counted from here on; what it is, is known already)
    }
    h.lastAt = now;
    std::memcpy(h.shownAt, b.pose + 12, sizeof(h.shownAt));
    h.fastest = std::fmax(h.fastest, speed);
    h.carried = h.carried || carries;
}
void Put(int s, const Asked& q) {
    std::lock_guard lock(g_mutex);
    g_asked[s] = q;
    if (q.ask.client)
        g_askedAt.store(q.ask.at, std::memory_order_release);
}

}  // namespace

namespace loosepushrun {

bool Wanted() { return toygrabrun::g_mode.load(std::memory_order_relaxed) == 1 && palmflatrun::Slides(); }  // (it goes by the hand that slides: "palmflat 1")

void GameTick() {
    const unsigned long long now = GetTickCount64();
    if (loosepush::Old(g_askedAt.load(std::memory_order_acquire), now) || g_proved.load(std::memory_order_acquire) != 1 || g_dead.load(std::memory_order_relaxed))
        return;
    const DWORD me = GetCurrentThreadId();
    DWORD first = 0;
    if (!g_thread.compare_exchange_strong(first, me, std::memory_order_relaxed) && first != me) {
        DWORD none = 0;
        g_otherThread.compare_exchange_strong(none, me, std::memory_order_relaxed);  // (said by the frame's thread)
        return;
    }
    Asked q[2];
    {
        std::unique_lock lock(g_mutex, std::try_to_lock);
        if (!lock)
            return;  // (the next tick)
        q[0] = g_asked[0], q[1] = g_asked[1];
    }
    const LONGLONG t0 = Ticks();
    double dt = g_last ? Seconds(t0 - g_last) : 1.0;
    g_last = t0;
    if (dt > 0.25)
        dt = 1.0 / 60.0;  // (the first of a push: little, whatever the tick is)
    Told told[2];
    bool did[2] = {};
    alignas(16) float a[4] = {}, c[4] = {};
    const auto fresh = [&](int s) { return q[s].ask.client && !loosepush::Old(q[s].ask.at, now); };
    loosepush::Part part[2];
    const loosepush::Ask asks[2] = {q[0].ask, q[1].ask};
    const bool freshNow[2] = {fresh(0), fresh(1)};
    const int hands = loosepush::Parts(asks, freshNow, part);
    for (int s = 0; s < 2 && !g_dead.load(std::memory_order_relaxed); ++s) {
        if (part[s] != loosepush::Part::kMoves)
            continue;
        Body b;
        Told& t = told[s];
        did[s] = true;
        t.client = q[s].ask.client;
        t.no = Server(q[s], b, t.lost, t.seen);
        t.server = b.physics;
        if (t.no != No::kNone)
            continue;
        t.kg = 1.0f / b.light;
        std::memcpy(t.at, b.pose + 12, sizeof(t.at));
        DWORD fault = 0;
        if (q[s].ask.carries) {
            float to[2][16], together[16];
            std::memcpy(to[0], q[s].ask.to, sizeof(to[0])), std::memcpy(to[1], q[1 - s].ask.to, sizeof(to[1]));
            if (hands == 2) {
                const float held[2][3] = {{q[s].ask.held[0], q[s].ask.held[1], q[s].ask.held[2]}, {q[1 - s].ask.held[0], q[1 - s].ask.held[1], q[1 - s].ask.held[2]}};
                if (loosepush::Together(b.pose, to, held, together))
                    std::memcpy(to[0], together, sizeof(together)), std::memcpy(to[1], together, sizeof(together));
            }
            const loosepush::Lead l = loosepush::Follow(b, to, hands, static_cast<float>(dt));
            t.lifts = l.lifts;
            std::memcpy(a, l.speed, sizeof(l.speed)), std::memcpy(c, l.turning, sizeof(l.turning));
            fault = LeadGuarded(b.physics, a, c);
            t.calls = 1;
        } else {
            // (Where the hand touches the one that's drawn, on the server's own: that one is a moment further on.)
            loosepush::Push p = q[s].ask.push;
            float shown[12], own[12], point[12] = {1, 0, 0, p.at[0], 0, 1, 0, p.at[1], 0, 0, 1, p.at[2]}, local[12];
            loosepush::ThingAsRows(q[s].client, shown), loosepush::ThingAsRows(b.pose, own);
            loosepush::From(shown, point, local), loosepush::Then(own, local, point);
            for (int i = 0; i < 3; ++i)
                p.at[i] = point[i * 4 + 3];
            const float j = loosepush::Knock(b, p, static_cast<float>(dt));
            if (j > 0.0f) {
                for (int i = 0; i < 3; ++i)
                    a[i] = p.way[i] * j, c[i] = p.at[i];
                fault = KnockGuarded(b.physics, a, c);
                t.calls = 1, t.most = j;
            }
        }
        if (fault) {
            g_fault.store(fault, std::memory_order_relaxed);
            g_dead.store(true, std::memory_order_release);
        }
    }
    for (int s = 0; s < 2; ++s)
        if (part[s] == loosepush::Part::kTold && did[1 - s]) {
            told[s] = told[1 - s], did[s] = true;
            if (hands != 2)
                told[s].calls = 0, told[s].most = 0.0f;  // (the other's doing)
        }
    const double micros = Seconds(Ticks() - t0) * 1e6;
    std::lock_guard lock(g_mutex);
    for (int s = 0; s < 2; ++s) {
        if (!did[s])
            continue;
        Told& t = g_told[s];
        if (t.client != told[s].client || !t.calls) {
            t = told[s];
            std::memcpy(t.from, t.at, sizeof(t.from));
        } else {
            const int calls = t.calls + told[s].calls;
            const float most = std::fmax(t.most, told[s].most);
            float from[3];
            std::memcpy(from, t.from, sizeof(from));
            t = told[s];
            t.calls = calls, t.most = most;
            std::memcpy(t.from, from, sizeof(from));
        }
        t.micros = micros;
    }
}

bool Holds(int hand) { return Wanted() && hand >= 0 && hand < 2 && g_holds[hand].load(std::memory_order_relaxed) != 0; }

void Grips(const toygrabrun::HandsIn& in, bool (&busy)[2]) {
    static int s_saidFlat = -1;
    if (const int flat = !toygrabrun::Things() || palmflatrun::Slides() ? 0 : 1; flat != s_saidFlat) {
        s_saidFlat = flat;
        if (flat)
            Log("Loose grab: only the toy: the rest goes by the hand that's laid on things, and that's off (weapon.txt \"palmflat 1\" with it, no \"handslide 0\")");
    }
    if (!Wanted() && !g_holds[0].load(std::memory_order_relaxed) && !g_holds[1].load(std::memory_order_relaxed))
        return;
    if (Wanted())
        Prove();
    static bool s_saidDead = false, s_saidOther = false;
    if (g_dead.load(std::memory_order_acquire) && !s_saidDead) {
        s_saidDead = true;
        Log("Loose grab: the game faulted as a loose thing was moved (%08lX): none is pushed or carried any more this session", g_fault.load(std::memory_order_relaxed));
    }
    if (const DWORD other = g_otherThread.load(std::memory_order_relaxed); other && !s_saidOther) {
        s_saidOther = true;
        Log("Loose grab: a tick came on another thread (%lu, the server's is %lu): nothing done on it", other, g_thread.load(std::memory_order_relaxed));
    }
    const unsigned long long now = GetTickCount64();
    const bool on = On();
    for (int s = 0; s < 2; ++s) {
        Side& h = g_side[s];
        const toygrabrun::HandIn& i = in.hand[s];
        h.squeeze = i.squeeze;
        loosepush::GripIn g;
        g.on = on, g.tracked = i.tracked && in.world, g.read = i.read, g.empty = i.empty && !busy[s], g.scene = in.scene, g.squeeze = i.squeeze;
        g.at = h.touched && now - h.touchedAt < 150;
        g.there = now - h.carriedAt < 400;
        const loosepush::GripOut o = loosepush::Step(h.grip, g, in.dt);
        busy[s] = busy[s] || o.busy;
        if (o.did == loosepush::Did::kTook) {
            h.carries = h.touched, h.carriedAt = now;
            input::Buzz(s, 0.35f, 0.04f);
            Log("Loose grab: the %s hand's grip takes a thing of the game's", kSide[s]);
        } else if (o.did == loosepush::Did::kLet) {
            if (g_side[1 - s].carries == h.carries)
                g_side[1 - s].grip.again = true;
            h.carries = 0;
            Put(s, Asked{});
            Log("Loose grab: the %s hand lets go of it: %s", kSide[s], o.why);
        } else if (h.carries && h.grip.unseen > 0.0f) {
            // (Not seen for a moment: it stays where the hand had it last.)
            std::lock_guard lock(g_mutex);
            if (Asked& a = g_asked[s]; a.ask.client == h.carries && a.ask.carries)
                a.ask.at = now, h.carriedAt = now, g_askedAt.store(now, std::memory_order_release);
        }
        g_holds[s].store(h.carries, std::memory_order_relaxed);
        Over(s, now);
    }
}

void Hand(int s, const palmflat::HandIn& p, const float velocity[3], uint32_t met, palmflat::HandOut& o) {
    if (!On())
        return;
    Side& h = g_side[s];
    const float origin[3] = {static_cast<float>(p.origin[0]), static_cast<float>(p.origin[1]), static_cast<float>(p.origin[2])};
    Asked q;
    // The real hand's way through the world: its controller's own, and how he walks and turns.
    float way[3];
    {
        const float palm[3] = {p.palm[0] + origin[0], p.palm[1] + origin[1] - p.lift, p.palm[2] + origin[2]};
        h.walk.Step(palm, velocity, p.dt, p.now, way);
        for (int i = 0; i < 3; ++i)
            way[i] += velocity[i];
    }
    if (h.carries && h.grip.holds && p.skin) {
        Body b;
        if (loosepush::Look(g_read, g_addr, h.carries, false, b) != No::kNone)
            return;  // (Grips lets go of it, a moment later)
        h.carriedAt = p.now;
        float real[12], drawn[12];
        std::memcpy(real, p.glove, sizeof(real));
        std::memcpy(drawn, o.set ? o.glove : p.glove, sizeof(drawn));
        if (!o.set)
            drawn[7] += p.lift;
        for (int i = 0; i < 3; ++i)
            real[i * 4 + 3] += origin[i] - p.slid[i], drawn[i * 4 + 3] += origin[i];
        loosepush::Carry(h.grip, b.pose, drawn, real, p.skin->centre, p.dt, o.glove, q.ask.to, q.ask.held);
        for (int i = 0; i < 3; ++i)
            o.glove[i * 4 + 3] -= origin[i];
        if (h.haveBones || p.bones)
            std::memcpy(o.bones, h.haveBones ? h.bones : p.bones, sizeof(o.bones));
        o.set = true, o.landed = false;
        q.ask.client = h.carries, q.ask.carries = true, q.ask.at = p.now;
        std::memcpy(q.client, b.pose, sizeof(q.client));
        Put(s, q);
        Does(s, b, true, loosepush::detail::Length(way), p.now);
    } else {
        // (Before the grip closes: a fist would be in the thing it takes.)
        if (h.squeeze < 0.2f && p.bones) {
            std::memcpy(h.bones, o.set ? o.bones : p.bones, sizeof(h.bones));
            h.haveBones = true;
        }
        if (p.ride.have && p.ride.what == ground::kMoving && p.loose) {
            const float place[3] = {p.ride.p[0] + origin[0], p.ride.p[1] + origin[1], p.ride.p[2] + origin[2]};
            const loosethings::Thing* const t = p.loose->Touched(place, loosepush::kOn, met);  // (a face known from a moment ago may be where it was)
            Body b;
            if (t && loosepush::Look(g_read, g_addr, t->entity, false, b) == No::kNone) {
                const float off = (p.palm[0] - p.ride.p[0]) * p.ride.n[0] + (p.palm[1] - p.ride.p[1]) * p.ride.n[1] + (p.palm[2] - p.ride.p[2]) * p.ride.n[2];
                const bool by = loosepush::Within(b, place, loosepush::kOn) && (p.ride.blocked || std::fabs(off) < loosepush::kReach);
                if (by)  // (by it alone: asked whether it may be moved at all, nothing more)
                    q.ask.client = t->entity, q.ask.at = p.now, std::memcpy(q.client, b.pose, sizeof(q.client));
                if (by && May(s, t->entity))
                    h.touched = t->entity, h.touchedAt = p.now;
                if (by && p.ride.blocked) {
                    std::memcpy(q.ask.push.at, place, sizeof(place));
                    for (int i = 0; i < 3; ++i)
                        q.ask.push.way[i] = -p.ride.n[i];
                    q.ask.push.speed = loosepush::detail::Dot(way, q.ask.push.way);
                    q.ask.push.depth = std::fmax(-off, 0.0f);
                    Does(s, b, false, q.ask.push.speed, p.now);
                }
            }
        }
        Put(s, q);
    }
    if (q.ask.client) {
        Told t;
        {
            std::lock_guard lock(g_mutex);
            t = g_told[s];
        }
        if (t.client == q.ask.client && (t.no != No::kNone || t.lost))
            Refused(t.client, t, kSide[s]);
    }
}

}  // namespace loosepushrun
