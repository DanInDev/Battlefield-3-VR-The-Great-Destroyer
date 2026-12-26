#pragma once
// Far rocks looking made of flat faces (the owner's list, item 51): the eyes' models and ground picked finer at a distance.
//
// What decides their shape (bf3.exe read 2026-12-21, both builds alike: docs/research/far-detail.md):
//   A model's (a rock, a house, a tree's trunk): its size in a picture as wide as the second number of the camera block's pair (views.cpp WriteFov), so
//   the wider that angle the coarser. The flat game picks at its 55 degrees; the eyes at [stereo] detail_fov (100 for players): 2.3 times coarser at
//   the same distance. The game's own MeshSettings.GlobalLodScale (Mesh Quality in its menu) goes on top.
//   The ground's (cliffs and slopes that are terrain): by distance alone, no angle in it: a square of it is split while its side is longer than its
//   distance times VisualTerrainSettings' own ratio (Terrain Quality), over a number each view has at +0x10C0: 1 as the game makes every view.
// So one number, N, does both for the eyes' two views: the angle's tangent divided by N, and N at +0x10C0. (A magnified scope's own picture is made from the left
// eye's view, scopeview.cpp: its ground is finer with it, its models go by its own angle as ever.) The screen's size, the headset's resolution and the game's own settings are left as they are.
//
// weapon.txt "fardetail 1" (off without it: kOnByDefault): N 1.5. "fardetail 1.25" to "fardetail 2.3": that N (2.3: a model at the detail the flat game
// has it at). Its cost is the game's and the card's both (more to draw, not more pixels), so it guards itself: three seconds running under kFloor frames
// a second (a 60 Hz headset: 56) and a quarter of it goes, down to none; back with the next life (a load, a level). Only play counts: the session focused,
// the player's soldier there, and not the first seconds of a life (a load runs at 30). Header only (tools/fardetailtest.cpp).

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace fardetail {

constexpr bool kOnByDefault = false;
constexpr float kOn = 1.5f, kMost = 2.3f;   // "fardetail 1"; the most
constexpr float kFloor = 62.0f;             // frames a second: under it three seconds running, a step down
constexpr float kFloorShare = 0.93f;        // (never over this share of what the headset shows)
constexpr int kSlowSeconds = 3, kSettle = 5, kSteps = 4;
constexpr int kKeep = 60;                   // seconds after a step before a new life gives it back
constexpr int kLifeSettle = 5;              // a new life's first seconds, not judged (the load's own end is in them)
constexpr int kHzKeep = 60;                 // seconds the headset's highest rate stands: a runtime that halves it for a slow game says the half (hzhint.h)
constexpr size_t kTerrainScale = 0x10C0;    // in a view's description (views.cpp kViewSize 0x1100): the ground's own divider

// weapon.txt's number: 1 none.
inline float ScaleOf(float word) {
    if (!(word > 0.0f) || (word < 1.0f))
        return 1.0f;
    return word == 1.0f ? kOn : word > kMost ? kMost : word;
}
// The angle models are picked by (radians), this many times finer.
inline float Angle(float detail, float scale) { return scale > 1.0f ? 2.0f * std::atan(std::tan(detail * 0.5f) / scale) : detail; }

// ---- The guard: once a second, the render thread ----
struct Guard {
    float asked = 1.0f, now = 1.0f;
    int slow = 0, since = 1 << 20;  // slow seconds running; seconds since the last step
    unsigned life = 0;
    int lifeFor = 1 << 20;          // seconds of this life
    double hz = 0.0;                // the headset's own rate: the most it said in kHzKeep seconds
    int hzFor = 0;
};
enum class Said { kNothing, kStepped, kBack };
// frames in ms milliseconds; paced: a whole second of play, shown in the headset, the session focused and the player's soldier there. A second that isn't
// one is a load's, a menu's or the headset taken off. hz: the pictures a second the headset says it shows (0 not known). life: another number for each
// new soldier (god::SoldierSerial: a load, a death, a level).
inline Said Step(Guard& g, float asked, int frames, double ms, bool paced, double hz = 72.0, unsigned life = 0) {
    if (asked != g.asked)
        g.asked = g.now = asked, g.slow = 0, g.since = 1 << 20;
    if (g.since < (1 << 20))
        ++g.since;
    if (g.lifeFor < (1 << 20))
        ++g.lifeFor;
    if (hz >= g.hz || ++g.hzFor > kHzKeep)
        g.hz = hz, g.hzFor = 0;
    if (life != g.life) {
        g.life = life, g.lifeFor = 0, g.slow = 0;
        if (g.now < g.asked && g.since > kKeep) {
            g.now = g.asked;
            return Said::kBack;
        }
    }
    if (!paced || !(ms > 0.0) || g.lifeFor < kLifeSettle) {
        g.slow = 0;
        return Said::kNothing;
    }
    const double floor = g.hz > 0.0 && g.hz * kFloorShare < kFloor ? g.hz * kFloorShare : kFloor;
    g.slow = frames * 1000.0 / ms < floor ? g.slow + 1 : 0;
    if (g.now <= 1.0f || g.slow < kSlowSeconds || g.since < kSettle)
        return Said::kNothing;
    g.now -= (g.asked - 1.0f) / kSteps;
    if (g.now < 1.001f)
        g.now = 1.0f;
    g.slow = 0, g.since = 0;
    return Said::kStepped;
}

// ---- As the mod runs it: the word (skin.cpp's reader), a second's pace (the render thread), each build of the views (the game's thread) ----
inline std::atomic<float> g_asked{kOnByDefault ? kOn : 1.0f}, g_now{kOnByDefault ? kOn : 1.0f};
inline std::atomic<bool> g_wrote{false};  // a view has had another number than the game's 1 since the start
inline float Now() { return g_now.load(std::memory_order_relaxed); }

// The word. True when it changed.
inline bool SetWord(float word) {
    const float scale = ScaleOf(word);
    if (g_asked.exchange(scale, std::memory_order_relaxed) == scale)
        return false;
    g_now.store(scale, std::memory_order_relaxed);
    return true;
}
inline Said NotePace(int frames, double ms, bool paced, double hz, unsigned life) {
    static Guard s_guard;
    const float asked = g_asked.load(std::memory_order_relaxed);
    if (asked <= 1.0f && s_guard.asked <= 1.0f)
        return Said::kNothing;
    const Said said = Step(s_guard, asked, frames, ms, paced, hz, life);
    g_now.store(s_guard.now, std::memory_order_relaxed);
    return said;
}

// The ground's number in one of the eyes' view descriptions: N while on, the game's 1 again after; any other number than those isn't what was read, and
// is left alone. Off from the start: nothing read or written.
inline void PutTerrain(uint8_t* view) {
    const float now = Now();
    if (now <= 1.0f && !g_wrote.load(std::memory_order_relaxed))
        return;
    static_assert(sizeof(float) == 4);
    float is = 0.0f;
    std::memcpy(&is, view + kTerrainScale, sizeof(is));
    if (!(is >= 1.0f && is <= kMost) || is == now)
        return;
    std::memcpy(view + kTerrainScale, &now, sizeof(now));
    g_wrote.store(true, std::memory_order_relaxed);
}

}  // namespace fardetail
