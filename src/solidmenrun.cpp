#include "solidmenrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>

#include "camera.h"
#include "collide.h"
#include "gunshape.h"
#include "input.h"
#include "knifebones.h"
#include "log.h"
#include "menbones.h"
#include "palmflatrun.h"
#include "seatread.h"
#include "solidmen.h"
#include "solidmenwalls.h"

namespace {

using menshape::kBones;

const auto g_read = [](uint32_t at, void* out, size_t n) { return camera::SafeRead(at, out, n); };
uint32_t Base() {
    static const uint32_t base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    return base;
}

// ---- The men near him (hands::Update's thread) ----
constexpr float kLooked = 4.5f;      // m from the eye: read each picture, the nearest of them
constexpr float kEyeReach = 2.6f;    // ... taken into the rule: an arm and a gun, a man's half width on
constexpr ULONGLONG kListEvery = 100;  // ms: who's near at all, from the client's players
constexpr int kNearMost = 8;

struct One {
    uint32_t soldier = 0, physics = 0, component = 0;
    ULONGLONG since = 0, seen = 0, trustedAt = 0, dressAt = 0;
    bool trusted = false, said = false, was = false, bare = false;
    int tries = 0;
    menbones::Skeleton bones;
    menshape::Dress dress;    // (as Fill had it; the draws' own: g_dress)
    menshape::Tables tables;
    menshape::Body body;
    int origin[3] = {};
    float away = 1e9f;
};
One g_men[kNearMost];
int g_order[solidmen::kMen] = {}, g_ordered = 0;
uint32_t g_vtable = 0;        // the soldiers' drawn capsules' own, proved
int g_vtableTries = 0;
bool g_off = false;           // ... they aren't as read: the physics' bodies stay
ULONGLONG g_listAt = 0;
LARGE_INTEGER g_spent = {};
double g_micros = 0.0, g_worst = 0.0;
int g_pictures = 0;

// What the draws know of them: the bones a draw is told by, for each man, and what he's had on. Under g_mutex.
struct Told {
    uint32_t soldier = 0;
    bool wants = false;
    float bone[kBones][3];
    menshape::Dress dress;
    uint32_t draws = 0;
};
std::mutex g_mutex;
Told g_told[kNearMost];
std::atomic<bool> g_wants{false};

double Micros(const LARGE_INTEGER& a) {
    LARGE_INTEGER b, f;
    QueryPerformanceCounter(&b), QueryPerformanceFrequency(&f);
    return static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(f.QuadPart);
}

const char* NameOf(int mesh, const char* none) {
    return mesh >= 0 ? menshape::kMesh[mesh].name : none;
}

// Who's near: every player of the client's with a soldier of his own out, less the player. Those known stay in their place.
void List(const float* eye, uint32_t self, ULONGLONG now) {
    using poseread::Word;
    const uint32_t vtable = Base() + static_cast<uint32_t>(poseread::kSoldierVtable), physicsVtable = Base() + static_cast<uint32_t>(poseread::kPhysicsVtable);
    const uint32_t context = Word(g_read, Base() + static_cast<uint32_t>(seatread::kClientGameContext)), manager = context ? Word(g_read, context + knifebones::kManagerAt) : 0;
    const uint32_t most = manager ? Word(g_read, manager + knifebones::kManagerMostAt) : 0, table = manager ? Word(g_read, manager + knifebones::kManagerTableAt) : 0;
    uint32_t players[256] = {};
    if (!table || !most || most > 256 || !g_read(table, players, most * 4))
        return;
    struct Found {
        uint32_t soldier, physics;
        float away;
    } found[kNearMost];
    int n = 0;
    for (uint32_t i = 0; i < most; ++i) {
        const uint32_t soldier = players[i] ? Word(g_read, players[i] + knifebones::kDrawnSoldierAt) : 0;
        if (!soldier || Word(g_read, soldier) != vtable)
            continue;
        knifehit::Man m;
        if (!knifehit::ReadPhysics(g_read, Word(g_read, soldier + poseread::kSoldierPhysics), physicsVtable, m) || m.physics == self)
            continue;
        const float d[3] = {m.at[0] - eye[0], m.at[1] - eye[1], m.at[2] - eye[2]};
        Found f{soldier, m.physics, knifehit::Length(d)};
        if (!(f.away < kLooked))
            continue;
        for (int k = 0; k < n; ++k)
            if (f.away < found[k].away)
                std::swap(f, found[k]);
        if (n < kNearMost)
            found[n++] = f;
    }
    for (int k = 0; k < n; ++k) {
        One* at = nullptr;
        for (One& o : g_men)
            if (o.soldier == found[k].soldier && o.physics == found[k].physics)
                at = &o;
        for (One& o : g_men)
            if (!at && now - o.seen > 2 * kListEvery + 50 && (!o.soldier || now - o.seen > 20000))
                at = &o;
        if (!at) {  // (the one gone longest)
            for (One& o : g_men)
                if (now - o.seen > 2 * kListEvery + 50 && (!at || o.seen < at->seen))
                    at = &o;
        }
        if (!at)
            continue;
        if (at->soldier != found[k].soldier || at->physics != found[k].physics) {
            *at = One{};
            at->soldier = found[k].soldier, at->physics = found[k].physics, at->since = now;
            menshape::Fill(at->dress, false, at->tables);
            std::lock_guard lock(g_mutex);
            Told& t = g_told[at - g_men];
            t.soldier = at->soldier, t.wants = false, t.dress = menshape::Dress{}, t.draws = 0;
        }
        at->seen = now;
    }
}

// One man's pose this picture. False: not known (the physics' body, then).
bool Pose(One& o, ULONGLONG now) {
    if (!g_vtable && !g_off) {
        uint32_t v = 0;
        if (knifebones::Component(g_read, o.soldier, 0, &v, knifebones::kDrawnType)) {
            const bool proved = knifebones::Prove(g_read, v, true);
            if (proved)
                g_vtable = v;
            else
                g_off = ++g_vtableTries >= 5;
            if (proved || g_off)
                Log("Solid men: the soldiers' bones as the game draws them %s", proved ? "found: the gun and the hands are held at those" : "aren't as read: the physics' one body for a man stays");
        }
    }
    if (!g_vtable)
        return false;
    if (!o.component || poseread::Word(g_read, o.component) != g_vtable || now - o.trustedAt > 3000)
        o.component = knifebones::Component(g_read, o.soldier, g_vtable), o.trusted = o.trusted && o.component && now - o.trustedAt <= 3000;
    if (!menbones::Read(g_read, o.component, o.bones))
        return false;
    if (!o.trusted) {
        if (o.tries > 60 && now - o.trustedAt < 1000)
            return false;
        const char* why = "";
        o.trusted = menbones::Trusted(g_read, o.component, o.bones, why);
        o.trustedAt = now, ++o.tries;
        if (!o.trusted && o.tries == 60 && !o.said)
            o.said = true, Log("Solid men: a man near (%08X) isn't as read: %s; the physics' body for him", o.soldier, why);
    }
    return o.trusted;
}

// ---- The gun's own surface, in its own space: found a slice a picture the first time it's held ----
constexpr float kSlice = 0.03f;
constexpr int kGunPoints = 180;
struct GunCloud {
    uint32_t id = 0;
    const void* body = nullptr;
    float low[3] = {}, high[3] = {}, bore[2] = {};
    int slice = 0, slices = 0, n = 0;
    bool shaped = false, done = false;
    float at[kGunPoints][3] = {};
    int tries = 0;
} g_gun;
void Add(GunCloud& g, float x, float y, float z) {
    if (g.n < kGunPoints)
        g.at[g.n][0] = x, g.at[g.n][1] = y, g.at[g.n][2] = z, ++g.n;
}
// From outside at p along axis k (its sign the way), to where the gun begins. False: past it.
bool In(float* p, int k, float to) {
    const float way = to > p[k] ? 1.0f : -1.0f;
    for (int i = 0; i < 40 && (to - p[k]) * way > 0.0f; ++i) {
        float d = 1.0f;
        if (!gunshape::Distance(p, d))
            d = 0.01f;
        if (d < 0.0015f)
            return true;
        p[k] += way * std::fmax(d, 0.0015f);
    }
    return false;
}
void BuildGun(const solid::FrameIn& f, const solidrun::GunIn& in) {
    GunCloud& g = g_gun;
    if (g.id != in.id || g.body != in.profile->body) {
        g = GunCloud{};
        g.id = in.id, g.body = in.profile->body;
        std::memcpy(g.low, in.profile->boxMin, sizeof(g.low)), std::memcpy(g.high, in.profile->boxMax, sizeof(g.high));
        const loose::Spec* body = in.profile->body;
        for (int i = 0; body && body->hull && i < body->hullPoints; ++i)
            for (int k = 0; k < 3; ++k)
                g.low[k] = std::fmin(g.low[k], body->hull[i][k]), g.high[k] = std::fmax(g.high[k], body->hull[i][k]);
        g.high[2] = std::fmax(g.high[2], f.tip[2]);
        g.bore[0] = f.tip[0], g.bore[1] = f.tip[1];
        g.slices = std::clamp(static_cast<int>((g.high[2] - g.low[2]) / kSlice) + 1, 2, 28);
    }
    if (g.done || in.shown)
        return;
    // (Its shape isn't there yet, or it has none: the hull's points and the barrel's line, Cloud below.)
    const float mid[3] = {g.bore[0], 0.5f * (g.low[1] + g.high[1]), 0.5f * (g.low[2] + g.high[2])};
    if (float d = 0.0f; !g.shaped && !gunshape::Distance(mid, d)) {
        g.done = ++g.tries > 1500;
        return;
    }
    g.shaped = true;
    for (int k = 0; k < 3 && g.slice < g.slices; ++k, ++g.slice) {
        const float z = std::fmin(g.low[2] + 0.002f + (g.high[2] - g.low[2] - 0.004f) * static_cast<float>(g.slice) / static_cast<float>(g.slices - 1), f.tip[2]);
        float top[3] = {g.bore[0], g.high[1] + 0.01f, z}, under[3] = {g.bore[0], g.low[1] - 0.01f, z};
        const bool up = In(top, 1, g.low[1]), down = up && In(under, 1, g.high[1]);
        if (!up || !down)
            continue;
        Add(g, top[0], top[1], z);
        if (top[1] - under[1] > 0.008f)
            Add(g, under[0], under[1], z);
        const float tall = top[1] - under[1];
        for (int h = 0; h < (tall > 0.03f ? 2 : 1); ++h) {
            const float y = under[1] + tall * (tall > 0.03f ? (h ? 0.78f : 0.22f) : 0.5f);
            float left[3] = {g.high[0] + 0.01f, y, z}, right[3] = {g.low[0] - 0.01f, y, z};
            if (In(left, 0, g.bore[0]))
                Add(g, left[0], y, z);
            if (In(right, 0, g.bore[0]))
                Add(g, right[0], y, z);
        }
    }
    if (g.slice >= g.slices) {
        g.done = true;
        Log("Solid men: the gun's own surface: %d places on it, %d slices", g.n, g.slices);
    }
}

// ---- What's held ----
solidmen::Men g_near;
solidmen::Held g_held[3];                // the gun, the left hand, the right
int g_origin[3] = {};
struct OnGun {                           // a hand on the gun, as it was the last picture, in the gun's space
    bool have = false;
    int n = 0;
    float at[solid::kSpheresMost][3] = {}, thick[solid::kSpheresMost] = {};
} g_onGun[2];
bool g_reading = false;                  // this picture's men are known
uint32_t g_known[kNearMost] = {};        // ... their physics
int g_knownCount = 0;

struct Said {
    ULONGLONG at = 0;
    const char* why = "";
    bool on = false;
    float most = 0.0f;
} g_said[3];
void Say(int which, const solidmen::Held& h, ULONGLONG now) {
    static constexpr const char* kWhat[3] = {"the gun", "the left hand", "the right hand"};
    Said& s = g_said[which];
    const bool on = h.have && h.need > 0.02f && !h.off;
    if (on)
        s.most = std::fmax(s.most, h.need);
    if (on == s.on || now - s.at < 1000)
        return;
    s.at = now, s.on = on;
    if (on) {
        const menshape::Dress* d = nullptr;
        for (const One& o : g_men)
            if (o.soldier == h.man)
                d = &o.dress;
        Log("Solid men: %s is held at a man's %s, %.1f cm off where the hand has it (he wears %s, %s, %s)", kWhat[which], menshape::kStretch[h.part].name, static_cast<double>(h.need * 100.0f),
            d ? NameOf(d->upper, "an upper body not known") : "?", d ? NameOf(d->lower, "legs not known") : "?", d && d->ons ? NameOf(d->on[0], "") : "nothing known on his head");
        s.most = h.need;
    } else {
        Log("Solid men: %s is off him%s (%.1f cm at the most)", kWhat[which], h.off ? ": let go of, he was between it and the hand too long, or too far" : "", static_cast<double>(s.most * 100.0f));
        s.most = 0.0f;
    }
}

constexpr uint8_t kHandTag = 250;        // (after all the others' tags: each hand's two rays at the walls a man pushes it to)
solidmen::HandLook g_look[2];
float g_further[2][3] = {};              // each hand's push by a man, the last picture's (the world's axes)

void Forget() {
    for (solidmen::Held& h : g_held)
        h = solidmen::Held{};
    for (solidmen::HandLook& l : g_look)
        l = solidmen::HandLook{};
    std::memset(g_further, 0, sizeof(g_further));
}
// The room's way into the world not known for a moment, a wrong pair of a picture and a head: all stays as it's drawn (solid.h's StepGun does the same).
bool Waits(const solid::World& w, const solid::FrameIn& f) {
    return !w.room.have && !w.room.jumped && w.mapAt && f.now - w.mapAt <= solid::kMapWaits && solid::Fine(w.toWorld, 12);
}

// This picture's men in the world less the room's own zero, the three nearest.
void Place(const int* origin) {
    if (std::memcmp(origin, g_origin, sizeof(g_origin)) != 0) {
        const float by[3] = {static_cast<float>(g_origin[0] - origin[0]), static_cast<float>(g_origin[1] - origin[1]), static_cast<float>(g_origin[2] - origin[2])};
        for (solidmen::Held& h : g_held)
            solidmen::Shift(h, by);
        for (One& o : g_men)
            menshape::Shift(o.body, by);
        std::memcpy(g_origin, origin, sizeof(g_origin));
    }
    g_near.n = 0;
    for (int k = 0; k < g_ordered; ++k) {
        One& o = g_men[g_order[k]];
        o.body.id = o.soldier, o.body.tables = &o.tables;
        menshape::Pose(o.body, [&](int b) { return o.bones.At(b, origin); }, o.was);
        o.was = true;
        g_near.man[g_near.n++] = o.body;
    }
    for (One& o : g_men) {
        bool in = false;
        for (int k = 0; k < g_ordered; ++k)
            in = in || &g_men[g_order[k]] == &o;
        o.was = o.was && in;
    }
}

}  // namespace

namespace solidmenrun {

void Look(const solid::FrameIn& f, const float* eye) {
    g_ordered = g_knownCount = 0;
    g_reading = false;
    if (!solidmen::On() || g_off || f.shut != solid::Why::kHolds || !f.self || !eye || !solid::Fine(eye, 3)) {
        g_wants.store(false, std::memory_order_relaxed);
        if (g_near.n || g_held[0].have || g_held[1].have || g_held[2].have)
            Forget(), g_near.n = 0;
        for (One& o : g_men)
            o.was = false;
        return;
    }
    QueryPerformanceCounter(&g_spent);
    g_reading = true;
    const ULONGLONG now = f.now;
    if (now - g_listAt >= kListEvery) {
        g_listAt = now;
        List(eye, f.self, now);
    }
    bool wants = false;
    for (One& o : g_men) {
        o.away = 1e9f;
        if (!o.soldier || now - o.seen > 2 * kListEvery + 50 || !Pose(o, now)) {
            o.was = false;
            continue;
        }
        const menshape::Bone hips = o.bones.At(4, nullptr), head = o.bones.At(45, nullptr);
        const float a[3] = {hips.at[9] - eye[0], hips.at[10] - eye[1], hips.at[11] - eye[2]}, b[3] = {head.at[9] - eye[0], head.at[10] - eye[1], head.at[11] - eye[2]};
        o.away = std::fmin(solid::Length(a), solid::Length(b));
        if (!(o.away < kLooked + 1.0f)) {
            o.away = 1e9f;
            continue;
        }
        // What he has on: what his draws have told since the last picture.
        std::lock_guard lock(g_mutex);
        Told& t = g_told[&o - g_men];
        const bool changed = !(t.dress == o.dress);
        if (changed)
            o.dress = t.dress, o.dressAt = now;
        const bool bare = o.dress.upper >= 0 && o.dressAt && now - o.dressAt > 700;
        if (changed || bare != o.bare) {
            o.bare = bare;
            menshape::Fill(o.dress, bare, o.tables);
            if (bare)
                Log("Solid men: a man near is told by his draws: %s, %s, %s, %d thing%s on it%s%s", NameOf(o.dress.upper, "?"), NameOf(o.dress.lower, "legs not told"), NameOf(o.dress.head, "no bare head"),
                    o.dress.ons, o.dress.ons == 1 ? "" : "s", o.dress.ons ? ", the first " : "", o.dress.ons ? NameOf(o.dress.on[0], "") : "");
        }
        t.wants = !bare || now - o.since < 3000 || now % 2000 < 100;  // (told: looked at again now and then, he may have put something on)
        wants = wants || t.wants;
        for (int k = 0; k < kBones && t.wants; ++k)
            for (int i = 0; i < 3; ++i)
                t.bone[k][i] = o.bones.bone[0][i] + (k ? o.bones.bone[k][i] : 0.0f);
    }
    g_wants.store(wants, std::memory_order_relaxed);
    for (int k = 0; k < solidmen::kMen; ++k) {
        int best = -1;
        for (int i = 0; i < kNearMost; ++i) {
            bool taken = !(g_men[i].away < kEyeReach);
            for (int j = 0; j < g_ordered; ++j)
                taken = taken || g_order[j] == i;
            if (!taken && (best < 0 || g_men[i].away < g_men[best].away))
                best = i;
        }
        if (best < 0)
            break;
        g_order[g_ordered++] = best;
    }
    // (One more within reach than are taken: the physics' body for him. Those further off: neither.)
    for (int i = 0; i < kNearMost; ++i) {
        bool in = g_men[i].away >= kEyeReach && g_men[i].away < 1e8f;
        for (int j = 0; j < g_ordered; ++j)
            in = in || g_order[j] == i;
        if (in)
            g_known[g_knownCount++] = g_men[i].physics;
    }
    g_micros += Micros(g_spent);
}

void Answered(ground::FanAnswer& a, uint32_t self) {
    if (!g_reading)
        return;
    for (int i = 0; i < a.n; ++i) {
        ground::SweepHit& h = a.hit[i];
        if (const int k = static_cast<int>(a.asked[i].tag) - kHandTag; k >= 0 && k < 4) {
            const float way[3] = {a.asked[i].to[0] - a.asked[i].from[0], a.asked[i].to[1] - a.asked[i].from[1], a.asked[i].to[2] - a.asked[i].from[2]};
            if (!a.lost[i])
                g_look[k >> 1].Answer(k & 1, h.hit && solid::Fine(h.point, 3) && solid::Stops(h.what, h.normal, way), h.point, h.normal, a.at);
            continue;
        }
        if (!h.hit || h.what != ground::kCharacter || !h.entity || h.entity == self)
            continue;
        for (int k = 0; k < g_knownCount; ++k)
            if (h.entity == g_known[k])
                h.hit = false;
    }
}

bool Gun(solid::World& w, const solid::FrameIn& f, const solidrun::GunIn& in, bool on, bool moved, float move[3]) {
    if (g_reading && Waits(w, f)) {
        g_near.n = 0;
        return moved;
    }
    w.slide.men[0] = w.slide.men[1] = w.slide.men[2] = 0.0f;
    if (!g_reading)
        return moved;
    LARGE_INTEGER from;
    QueryPerformanceCounter(&from);
    if (!w.room.have || w.room.jumped)
        Forget();
    if (w.room.have)
        Place(w.room.origin);
    else
        g_near.n = 0;
    if (!on || !f.gun || !in.pose || !in.profile || !w.room.have || !solid::Fine(w.toWorld, 12) || !solid::Fine(f.gunPose, 12)) {
        g_held[0] = solidmen::Held{};
        g_onGun[0].have = g_onGun[1].have = false;
        g_micros += Micros(from);
        return moved;
    }
    BuildGun(f, in);
    bool result = moved;
    if (g_near.n || g_held[0].have) {
        static solidmen::Cloud s_cloud;
        solidmen::Cloud& c = s_cloud;
        float pose[12], grip[3];
        solid::Then(w.toWorld, f.gunPose, pose);
        pose[7] += solid::Within(w.lift[0], 0.0f, solid::kFloorMost);  // (lifted onto the floor he's on: this picture's comes after, solidrun.cpp's Hands, the last one's is close)
        solid::Place(pose, f.grip, grip);
        c.n = c.hand[0] = c.hand[1] = 0;
        const auto add = [&](const float* at, float thick) {
            if (c.n >= solidmen::kPoints)
                return;
            float p[3];
            solid::Place(pose, at, p);
            for (int i = 0; i < 3; ++i)
                c.at[c.n][i] = p[i] - grip[i];
            c.thick[c.n++] = thick;
        };
        add(f.tip, 0.004f);
        if (g_gun.shaped && g_gun.done) {
            for (int i = 0; i < g_gun.n; ++i)
                add(g_gun.at[i], 0.001f);
        } else {
            for (float z = f.grip[2]; z < f.tip[2]; z += 0.03f) {
                const float on[3] = {f.tip[0], f.tip[1], z};
                add(on, 0.015f);
            }
            for (int k = 0; k < f.probes; ++k)
                for (int i = 0; i < f.probe[k].n; ++i)
                    add(f.probe[k].points[i], 0.0f);
        }
        for (int s = 0; s < 2; ++s) {
            const OnGun& h = g_onGun[s];
            const int was = c.n;
            for (int i = 0; h.have && i < h.n; ++i)
                add(h.at[i], h.thick[i]);
            c.hand[s] = c.n - was;
        }
        c.Done();
        const bool carries = solid::Length(w.carried) > 0.0f;
        float own[3];
        solid::Turn(w.toWorld, move, own);  // (with "solidwalk 0" w.push has nothing of what the gun was moved)
        const float* push = carries ? w.carried : moved ? own : w.push;
        solid::Moving m;
        std::memcpy(m.toWorld, w.toWorld, sizeof(m.toWorld));
        std::memcpy(m.grip, grip, sizeof(grip));
        solid::Place(pose, f.tip, m.tip);
        for (int i = 0; i < 3; ++i)
            m.forward[i] = m.tip[i] - m.grip[i];
        const float length = std::fmax(solid::Length(m.forward), 0.01f);
        for (float& a : m.forward)
            a /= length;
        solid::PlacesOf(f, pose, m);
        solidmen::GunWalls walls{w, m, f.now, push, std::fmax(f.roomToEyes, 0.0f), {}};
        const float under[3] = {0.0f, -1.0f, 0.0f};
        solid::Turn(pose, under, walls.low);
        float extra[3];
        const float seconds = f.dt;
        if (solidmen::Step(g_near, c, grip, push, seconds, g_held[0], extra, walls) && solid::Fine(extra, 3)) {
            float by[3];
            solid::TurnBack(w.toWorld, extra, by);
            solidmen::GunWent(w, extra);
            if (carries || f.gunShut == solid::Why::kReload) {
                for (int i = 0; i < 3; ++i)
                    w.carried[i] += extra[i];
            } else {
                for (int i = 0; i < 3; ++i)
                    w.push[i] += extra[i], move[i] += by[i];
                result = true;
            }
        }
        float middle[3], looks[3];  // (the next picture's look for walls where he has it, gunslide.h's MenAsks)
        for (int i = 0; i < 3; ++i)
            middle[i] = 0.5f * (m.grip[i] + m.tip[i]) + (solid::Fine(push, 3) ? push[i] : 0.0f);
        if (solidmen::Aim(g_near, middle, 0.5f * length, extra, looks) && solid::Fine(looks, 3))
            std::memcpy(w.slide.men, looks, sizeof(looks));
        Say(0, g_held[0], f.now);
    }
    g_micros += Micros(from);
    return result;
}

bool Hands(solid::World& w, const solid::FrameIn& f, const solidrun::HandIn in[2], bool moved[2], float move[2][3], float lift[3][3]) {
    if (!g_reading)
        return false;
    LARGE_INTEGER from;
    QueryPerformanceCounter(&from);
    bool lifted = false;
    int count = 0;
    const collide::Sphere* spheres = collide::Spheres(count);
    count = std::min(count, solid::kSpheresMost);
    float toGun[12];
    if (f.gun)
        std::memcpy(toGun, f.gunPose, sizeof(toGun));
    const bool waits = Waits(w, f);
    for (int side = 0; side < 2; ++side) {
        const solidrun::HandIn& h = in[side];
        solidmen::Held& held = g_held[1 + side];
        OnGun& on = g_onGun[side];
        const bool known = h.drawn && h.glove && h.bones && spheres && count > 0 && w.room.have && solid::Fine(h.palm, 3);
        // ("solidmen 1 log": what this hand is to him, a line a second.)
        static ULONGLONG s_told[2] = {};
        const auto tell = [&](const char* what, float off, int part) {
            if (!solidmen::g_log.load(std::memory_order_relaxed) || f.now - s_told[side] < 1000)
                return;
            s_told[side] = f.now;
            Log("Solid men: %s: %s (drawn %d, free %d, holds %d, on the gun %d, knife %d); %d men near; the hand %.1f cm out of his %s, held %.1f cm off it%s", side ? "right" : "left", what, h.drawn, h.free, h.holds,
                h.onGun, h.knife, g_near.n, static_cast<double>(off * 100.0f), part >= 0 ? menshape::kStretch[part].name : "-", static_cast<double>(held.need * 100.0f), held.off ? ", let go of" : "");
        };
        const float* glove = h.glove;
        const float (*bones)[12] = h.bones;
        float face[3] = {};
        bool faced = false;
        const bool laid = h.drawn && palmflatrun::On() && palmflatrun::Drawn(side, glove, bones, face, faced);  // (palmflat.h draws it itself: from there on)
        // So much further, by whichever of them moves it.
        const auto further = [&](const float* extra) {
            float by[3];
            solid::TurnBack(w.toWorld, extra, by);
            std::memcpy(g_further[side], extra, sizeof(g_further[side]));
            if (!h.free) {
                for (int i = 0; i < 3; ++i)
                    lift[1 + side][i] += by[i];
                lifted = true;
            } else if (laid) {
                palmflatrun::Further(side, by);
            } else {
                for (int i = 0; i < 3; ++i)
                    move[side][i] = (moved[side] ? move[side][i] : 0.0f) + by[i];
                moved[side] = true;
            }
        };
        if (waits) {  // (as it was)
            if (h.drawn && held.have && (h.free || h.holds) && !h.knife && solid::Length(g_further[side]) > 0.0f)
                further(g_further[side]);
            continue;
        }
        g_further[side][0] = g_further[side][1] = g_further[side][2] = 0.0f;
        on.have = false;
        if (!known || h.knife || (!h.free && !h.holds)) {
            held = solidmen::Held{};
            if (!known || !h.onGun || !f.gun) {
                tell("not asked for", 0.0f, -1);
                continue;
            }
        }
        static solidmen::Cloud s_cloud;
        solidmen::Cloud& c = s_cloud;
        c.n = 0;
        float palm[3], own[3], at_[3], drawn[3];  // (its palm's middle: the real one's, in the glove, and as the palm's rules draw it)
        solid::Place(w.toWorld, h.palm, palm);
        for (int i = 0; i < 3; ++i)
            at_[i] = h.palm[i] - h.glove[i * 4 + 3];
        solid::TurnBack(h.glove, at_, own);
        solid::Place(glove, own, drawn);
        float middle[3];
        solid::Place(w.toWorld, drawn, middle);
        for (int i = 0; i < count; ++i) {
            float at[3], head[3], place[3];
            solid::Place(bones[spheres[i].bone], spheres[i].centre, at);
            solid::Place(glove, at, head);
            if (h.onGun && f.gun) {  // (with the gun, the next picture)
                const float d[3] = {head[0] - f.gunPose[3], head[1] - f.gunPose[7], head[2] - f.gunPose[11]};
                solid::TurnBack(f.gunPose, d, on.at[i]);
                on.thick[i] = spheres[i].radius;
                continue;
            }
            solid::Place(w.toWorld, head, place);
            for (int k = 0; k < 3; ++k)
                c.at[i][k] = place[k] - middle[k];
            c.thick[i] = spheres[i].radius;
        }
        if (h.onGun && f.gun) {
            on.n = count, on.have = true;
            tell("with the gun", 0.0f, -1);
            continue;
        }
        c.n = count;
        c.Done();
        if (!g_near.n && !held.have) {
            tell("nobody near", 0.0f, -1);
            continue;
        }
        float push[3], pushed[3];
        for (int i = 0; i < 3; ++i)
            pushed[i] = drawn[i] - h.palm[i] + (moved[side] ? move[side][i] : 0.0f) + lift[1 + side][i];
        solid::Turn(w.toWorld, pushed, push);
        // (The face it's at, the palm's own or by how far it was put off it; and one met on beyond, where a man pushes it.)
        solidmen::Faces walls;
        if (faced && laid) {
            walls.Add(face, solid::Dot(push, face));
        } else if (const float size = solid::Length(push); size > 0.002f) {
            const float away[3] = {push[0] / size, push[1] / size, push[2] / size};
            walls.Add(away, size);
        }
        g_look[side].Put(walls, w.room.origin, palm, c, push, f.now);
        float extra[3];
        if (solidmen::Step(g_near, c, palm, push, f.dt, held, extra, walls) && solid::Fine(extra, 3)) {
            further(extra);
        }
        const float is[3] = {palm[0] + push[0], palm[1] + push[1], palm[2] + push[2]};
        if (solidmen::g_log.load(std::memory_order_relaxed)) {
            solidmen::Near near_(g_near, c, nullptr, is, is);
            int man = 0, part = -1;
            const float off = near_.None() ? 9.99f : near_.Deepest(c.at, is, 0.0f, nullptr, nullptr, &man, &part);
            tell(laid ? "drawn by the palm's rules" : "drawn where it is", off, part);
        }
        if (float looks[3]; solidmen::Aim(g_near, is, 0.1f, extra, looks) && solid::Fine(looks, 3)) {
            float ask[2][2][3];
            int which[2];
            for (int k = 0, n = g_look[side].Rays(w.room.origin, is, looks, f.now, ask, which); k < n; ++k)
                solid::Ask(w, kHandTag + side * 2 + which[k], ask[k][0], ask[k][1]);
        }
        Say(1 + side, held, f.now);
    }
    const double all = g_micros + Micros(from);
    g_micros = 0.0;
    // What it takes: a line each ten seconds with men near and something held at them, no more.
    static double s_sum = 0.0;
    static bool s_held = false;
    static ULONGLONG s_at = 0;
    if (g_near.n) {
        s_sum += all, g_worst = std::fmax(g_worst, all), ++g_pictures;
        for (const solidmen::Held& h : g_held)
            s_held = s_held || h.need > 0.0f;
        if (s_held && f.now - s_at > 10000 && g_pictures > 100) {
            Log("Solid men: %d pictures with a man near: %.0f us each, %.0f the worst", g_pictures, s_sum / g_pictures, g_worst);
            s_at = f.now, s_sum = g_worst = 0.0, g_pictures = 0, s_held = false;
        }
    }
    return lifted;
}

bool Wants(uint32_t count, uint32_t start) {
    return g_wants.load(std::memory_order_relaxed) && menshape::DrawOf(count, start) >= 0;
}

void SawDraw(uint32_t count, uint32_t start, const float* bones) {
    if (!bones)
        return;
    std::lock_guard lock(g_mutex);
    for (int d = menshape::DrawOf(count, start); d >= 0 && d < menshape::kDrawCount && menshape::kDraws[d].count == count && menshape::kDraws[d].start == start; ++d) {
        const menshape::Draw& draw = menshape::kDraws[d];
        float at[3];
        menbones::PlaceOf(bones, draw.rest, at);
        const int bone = menshape::kRest[draw.rest].bone;
        Told* his = nullptr;
        float best = 0.10f, next = 1e9f;
        for (Told& t : g_told) {
            if (!t.wants || !t.soldier)
                continue;
            const float by[3] = {at[0] - t.bone[bone][0], at[1] - t.bone[bone][1], at[2] - t.bone[bone][2]}, away = solid::Length(by);
            if (away < best)
                next = best, best = away, his = &t;
            else
                next = std::fmin(next, away);
        }
        if (!his || next < 2.0f * best)
            continue;
        ++his->draws;
        his->dress.Add(draw.mesh);
        return;
    }
}

}  // namespace solidmenrun
