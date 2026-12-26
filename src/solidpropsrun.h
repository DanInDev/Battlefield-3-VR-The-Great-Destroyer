#pragma once
// The shapes of what the game's physics doesn't know (solidprops.h) beside the game's own rays: src/ground.cpp's alone, on the game's thread. Of its rays only the loose things'
// (a dropped gun, a magazine, a casing: ground::Planes, ground::Way) and the fan's (the gun, the hands: solid.h) ask; never those of the feet, of where a shot starts, at soldiers,
// nor a sweep (the knife's blade, the laser's dot), a thrown grenade's (ground::Down: the game's own grenade meets the game's shapes alone) or the look for a roof over him. The nearest counts, the game's own or this. weapon.txt "solidprops 0": not a byte read, every answer as the game gave it.

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>

#include "camera.h"
#include "gamebuild.h"
#include "ground.h"
#include "log.h"
#include "solidprops.h"

namespace solidpropsrun {

struct GameRead {
    bool operator()(uint32_t at, void* out, size_t size) const { return camera::SafeRead(at, out, size); }
};
// The debris manager's place, in the build the mod was made for and in the 2026-12-10 update (its draw, 00995580 and 0131C8F0, begins with it); another build: none.
inline uint32_t ManagerAt() {
    return gamebuild::Current() == gamebuild::kOriginal ? 0x0236B094u : gamebuild::Current() == gamebuild::kUpdate1210 ? 0x02398CA4u : 0u;
}

// Which of the fan's rays (solid.h's tags) these never stop: from his eye, his head and his shoulder to the gun (where a shot starts), at soldiers, at the floor he's on.
inline bool LetsThrough(uint8_t tag) {
    static constexpr uint8_t kThem[] = {1, 2, 3, 4, 5, 10, 11, 12, 17};  // kEye to kShoulderGrip, kBarrelBody, kBody0, kBody1, kFeet
    return std::find(std::begin(kThem), std::end(kThem), tag) != std::end(kThem);
}
inline constexpr unsigned long long kKeepMs = 700;  // a floor of these is known this long, then asked again: it may break or be moved

struct Near {
    int mesh = -1, part = 0;
    float at[3] = {}, size[3] = {};
    float top[4][3] = {};  // its four highest corners
    bool lies = false;
    uint8_t kind = 0;
};
// The four highest corners of a thing's own box, in the world (the log's: where to put a hand at it by a script).
inline void Tops(const solidprops::Thing& t, float (&top)[4][3]) {
    float y[4] = {-1e9f, -1e9f, -1e9f, -1e9f};
    for (int i = 0; i < 8; ++i) {
        const float x[3] = {i & 1 ? t.own.hi[0] : t.own.lo[0], i & 2 ? t.own.hi[1] : t.own.lo[1], i & 4 ? t.own.hi[2] : t.own.lo[2]};
        float w[3];
        for (int c = 0; c < 3; ++c)
            w[c] = t.place.m[9 + c] + x[0] * t.place.m[c] + x[1] * t.place.m[3 + c] + x[2] * t.place.m[6 + c];
        for (int k = 0; k < 4; ++k)
            if (w[1] > y[k]) {
                for (int q = 3; q > k; --q)
                    y[q] = y[q - 1], std::copy(top[q - 1], top[q - 1] + 3, top[q]);
                y[k] = w[1], std::copy(w, w + 3, top[k]);
                break;
            }
    }
}
struct Said {
    solidprops::Told told;
    Near near_[6];
    int nears = 0;
    float most = 0.0f, sum = 0.0f;  // us a picture
    uint32_t pictures = 0;
    uint8_t lastKind = 0;
};
inline std::atomic<bool> g_on{solidprops::kOnByDefault}, g_log{false};
inline solidprops::Finder<GameRead> g_finder{GameRead{}};  // (the game's thread's own, and what follows)
inline bool g_ready = false;
inline float g_micros = 0.0f, g_centre[3] = {};
inline unsigned long long g_centreAt = 0;
inline uint8_t g_lastKind = 0;
inline std::mutex g_saidMutex;
inline Said g_said;

struct Clock {
    LARGE_INTEGER a{};
    Clock() { QueryPerformanceCounter(&a); }
    ~Clock() {
        static const float s_each = [] {
            LARGE_INTEGER f{};
            QueryPerformanceFrequency(&f);
            return f.QuadPart ? 1e6f / static_cast<float>(f.QuadPart) : 0.0f;
        }();
        LARGE_INTEGER b{};
        QueryPerformanceCounter(&b);
        g_micros += static_cast<float>(b.QuadPart - a.QuadPart) * s_each;
    }
};

// Where a request's ray ends: a way's own end, or straight down.
template <class Request>
void EndOf(const Request& q, bool way, float* to) {
    if (way)
        std::copy(q.to, q.to + 3, to);
    else
        to[0] = q.from[0], to[1] = q.from[1] - q.reach, to[2] = q.from[2];
}

// The picture's rays about to be cast: what's near him looked at, and which of it they can meet. isWay, isDown: a loose thing's way, its look straight down.
template <class Request, class Fan, class IsWay, class IsDown>
void Begin(uint32_t lists, const Request* todo, int n, const Fan& fan, IsWay isWay, IsDown isDown) {
    g_ready = false;
    if (!g_on.load(std::memory_order_relaxed))
        return;
    const unsigned long long now = GetTickCount64();
    const float* from = nullptr;
    for (int i = 0; i < fan.n && !from; ++i)
        from = fan.segments[i].from;
    for (int i = 0; i < n && !from && now - g_centreAt > 2000; ++i)  // (no gun, no hands asked for a while: round the loose thing)
        if (isWay(todo[i]) || isDown(todo[i]))
            from = todo[i].from;
    if (from)
        std::copy(from, from + 3, g_centre), g_centreAt = now;
    if (!g_centreAt)
        return;
    const Clock clock;
    uint32_t manager = 0;
    if (const uint32_t at = ManagerAt(); !at || !camera::SafeRead(at, &manager, sizeof(manager)))
        manager = 0;
    g_finder.Watch(g_log.load(std::memory_order_relaxed));
    g_finder.Step(lists, manager, g_centre, now);
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    const auto take = [&](const float* p) {
        for (int c = 0; c < 3; ++c)
            lo[c] = std::fmin(lo[c], p[c]), hi[c] = std::fmax(hi[c], p[c]);
    };
    for (int i = 0; i < fan.n; ++i)
        if (!LetsThrough(fan.segments[i].tag))
            take(fan.segments[i].from), take(fan.segments[i].to);
    for (int i = 0; i < n; ++i) {
        if (!isWay(todo[i]) && !isDown(todo[i]))
            continue;
        float to[3];
        EndOf(todo[i], isWay(todo[i]), to);
        take(todo[i].from), take(to);
    }
    g_ready = lo[0] <= hi[0] && g_finder.Round(lo, hi) > 0;
}

inline bool Nearer(const float* from, const float* to, bool have, float along, float* point, float* normal, float& at, bool loose) {
    solidprops::Met m;
    int thing = -1;
    if (!g_finder.Ray(from, to, have ? along : 1.0f, m, thing))
        return false;
    for (int c = 0; c < 3; ++c)
        point[c] = from[c] + (to[c] - from[c]) * m.along;
    std::copy(m.normal, m.normal + 3, normal);
    at = m.along;
    g_lastKind = solidprops::data::kParts[g_finder.At(thing).part].kind;
    g_finder.Stopped(thing, point, loose);
    return true;
}

// One of ground.cpp's casts back, of a loose thing's: one of these nearer than what it met is what it met (true). hit, missed: its results; way: as Begin's.
template <class Cast, class Result>
bool Meet(Cast& c, bool way, bool down, Result hit, Result missed) {
    if (!g_ready || (!way && !down) || (c.result != hit && c.result != missed))
        return false;
    const Clock clock;
    float to[3], point[3], normal[3], at = 0.0f;
    EndOf(c.asked, way, to);
    if (!Nearer(c.asked.from, to, c.result == hit, c.along, point, normal, at, true))
        return false;
    std::copy(point, point + 3, c.point), std::copy(normal, normal + 3, c.normal);
    c.result = hit, c.along = at, c.what = ground::kStatic, c.entity = c.vtable = c.material = 0, c.part = c.index = c.physics = -1, c.coarse = false, c.floor = 0;
    c.keep = kKeepMs;
    return true;
}

// The fan back: the same, for the gun and the hands.
template <class Answer>
void MeetFan(Answer& out) {
    if (g_ready) {
        const Clock clock;
        for (int i = 0; i < out.n; ++i) {
            const ground::Segment& s = out.asked[i];
            ground::SweepHit& h = out.hit[i];
            float point[3], normal[3], at = 0.0f;
            if (out.lost[i] || LetsThrough(s.tag) || !Nearer(s.from, s.to, h.hit, h.along, point, normal, at, false))
                continue;
            std::copy(point, point + 3, h.point), std::copy(normal, normal + 3, h.normal);
            h.hit = true, h.along = at, h.what = ground::kStatic, h.entity = 0, h.material = h.physics = -1, h.coarse = false, h.floor = 0;
        }
    }
}

// The picture's done with: what the log says of it. Never waits.
inline void End() {
    if (!g_on.load(std::memory_order_relaxed))
        return;
    std::unique_lock lock(g_saidMutex, std::try_to_lock);
    if (lock) {
        g_said.told = g_finder.Tell(), g_said.lastKind = g_lastKind;
        g_said.most = std::fmax(g_said.most, g_micros), g_said.sum += g_micros, ++g_said.pictures;
        static unsigned long long s_at = 0;
        if (const unsigned long long now = GetTickCount64(); g_log.load(std::memory_order_relaxed) && now - s_at > 1000) {
            s_at = now, g_said.nears = 0;
            float off[7];
            for (int i = 0; i < g_finder.Things(); ++i) {
                const solidprops::Thing& t = g_finder.At(i);
                Near a;
                float d = 0.0f;
                for (int c = 0; c < 3; ++c)
                    a.at[c] = (t.lo[c] + t.hi[c]) * 0.5f, a.size[c] = t.hi[c] - t.lo[c], d += (a.at[c] - g_centre[c]) * (a.at[c] - g_centre[c]);
                a.mesh = t.mesh, a.part = t.sub, a.lies = g_finder.Lies(t), a.kind = solidprops::data::kParts[t.part].kind;
                Tops(t, a.top);
                int k = g_said.nears;
                if (k == static_cast<int>(std::size(g_said.near_)) && d >= off[k - 1])
                    continue;
                k -= k == static_cast<int>(std::size(g_said.near_));
                for (; k > 0 && off[k - 1] > d; --k)
                    off[k] = off[k - 1], g_said.near_[k] = g_said.near_[k - 1];
                off[k] = d, g_said.near_[k] = a;
                g_said.nears = std::min(g_said.nears + 1, static_cast<int>(std::size(g_said.near_)));
            }
        }
    }
    g_micros = 0.0f;
}

inline const char* KindText(uint8_t kind) {
    return kind == solidprops::kBox ? "a box" : kind == solidprops::kPanels ? "its faces" : kind == solidprops::kBarrel ? "a barrel" : "a heap";
}

// Said by the render thread (ground::OnFrame): the first ray each thing stopped, at most one every 2 s; what isn't as read, once; with "solidprops 1 log" the counts and the
// nearest of them with their places every 5 s.
inline void Say(unsigned long long now) {
    static uint32_t s_met = 0;
    static int s_mesh = -1;
    static float s_place[3] = {};
    static unsigned long long s_at = 0, s_logAt = 0;
    static bool s_odd = false, s_another = false;
    if (!g_on.load(std::memory_order_relaxed))
        return;
    Said t;
    const bool log = g_log.load(std::memory_order_relaxed) && now - s_logAt > 5000;
    {
        std::unique_lock lock(g_saidMutex, std::try_to_lock);
        if (!lock)
            return;
        t = g_said;
        if (log)
            g_said.most = g_said.sum = 0.0f, g_said.pictures = 0;
    }
    const auto d = [](float v) { return static_cast<double>(v); };
    if (t.told.met != s_met && t.told.lastMesh >= 0 && now - s_at > 2000) {
        s_met = t.told.met;
        const float *a = t.told.lastAt, off = std::fabs(a[0] - s_place[0]) + std::fabs(a[1] - s_place[1]) + std::fabs(a[2] - s_place[2]);
        if (t.told.lastMesh != s_mesh || off > 2.0f) {
            s_at = now, s_mesh = t.told.lastMesh, std::copy(a, a + 3, s_place);
            Log("Solid: a thing the game's physics doesn't know stops %s: %s (part %d, %s) at %.2f %.2f %.2f", t.told.lastLoose ? "what's dropped" : "the gun and the hands",
                solidprops::data::kMeshes[s_mesh].called, t.told.lastPart, KindText(t.lastKind), d(a[0]), d(a[1]), d(a[2]));
        }
    }
    if (t.told.odd && !s_odd) {
        s_odd = true;
        Log("Solid: note: %s isn't as the mod knows it: what is only there has no shape for the gun and the hands, as before (said once)", t.told.odd);
    }
    if (t.told.another && !s_another) {
        s_another = true;
        Log("Solid: note: %s has another size in this level than the one measured: no shape for it, as before (said once)", solidprops::data::kMeshes[t.told.anotherMesh].called);
    }
    if (log) {
        s_logAt = now;
        Log("Solid: things without physics: %d within %.0f m (%d heaps of parts), %u found since the level began, %u times through its %d things; %u rays stopped, %u left for want of room; "
            "%.1f us a picture, %.1f at most",
            t.told.things, d(solidprops::Finder<GameRead>::kNear), t.told.clusters, t.told.found, t.told.passes, t.told.balls, t.told.met, t.told.left,
            d(t.pictures ? t.sum / static_cast<float>(t.pictures) : 0.0f), d(t.most));
        for (int i = 0; i < t.nears; ++i) {
            const Near& k = t.near_[i];
            Log("Solid:   %s (part %d, %s, %.2f x %.2f x %.2f m) round %.2f %.2f %.2f%s | its highest corners %.3f %.3f %.3f, %.3f %.3f %.3f, %.3f %.3f %.3f, %.3f %.3f %.3f",
                solidprops::data::kMeshes[k.mesh].called, k.part, KindText(k.kind), d(k.size[0]), d(k.size[1]), d(k.size[2]), d(k.at[0]), d(k.at[1]), d(k.at[2]), k.lies ? "" : ", moving",
                d(k.top[0][0]), d(k.top[0][1]), d(k.top[0][2]), d(k.top[1][0]), d(k.top[1][1]), d(k.top[1][2]), d(k.top[2][0]), d(k.top[2][1]), d(k.top[2][2]), d(k.top[3][0]),
                d(k.top[3][1]), d(k.top[3][2]));
        }
        std::string names;
        for (int i = 0; i < t.told.strangers; ++i)
            names.append(i ? ", " : "").append(t.told.stranger[i]);
        if (!names.empty())
            Log("Solid:   drawn within 2.5 m and not measured (the game's own shape answers for it, or none): %s", names.c_str());
    }
}

// weapon.txt "solidprops 0/1 [log]" (null: no file).
inline void ReadWord(char* text) {
    const solidprops::Word w = solidprops::Take(text);
    g_log.store(w.log, std::memory_order_relaxed);
    if (g_on.exchange(w.on) != w.on)
        Log("Solid: crates, barrels, boxes and heaps the game's physics doesn't know %s",
            w.on ? "stop the gun, the hands and what's dropped (solidprops 1)" : "let the gun, the hands and what's dropped through as before (solidprops 0)");
}

}  // namespace solidpropsrun
