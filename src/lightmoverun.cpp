// The held gun's flashlight and laser light where the held gun is: lightmove.h has the why and the sums.
#include "lightmoverun.h"

#include <windows.h>

#include <atomic>
#include <mutex>

#include <MinHook.h>
#include "camera.h"
#include "gamebuild.h"
#include "laserrows.h"
#include "lightmove.h"
#include "log.h"
#include "skin.h"
#include "togetherpolicy.h"

namespace lightmove {
namespace {

// bool __thiscall (the lights' keeper; the light, what the frame's lights take, the transform or null). The transform is null for every light of the
// world; the first person's are asked each frame with one made from the light's own, the weapon camera and the eyes' camera.
constexpr gamebuild::Va kSpotAt = 0x017A86F0;
constexpr uint8_t kSpotStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x44, 0x53, 0x8B, 0x5D, 0x0C, 0x56, 0x8B, 0x75, 0x10, 0x57, 0x8B, 0x7D, 0x08};
constexpr size_t kLightData = 0x14, kLightRows = 0x20;                // the light: its data, its own transform (rows)
constexpr size_t kDataFov = 0xAC;                                     // its data's frustum, degrees
constexpr size_t kOutColour = 0x10, kOutColour2 = 0x40, kOutShadow = 0xEC;  // what it gives: its light's colour, its shine's, whether it casts shadows

using SpotFn = bool(__fastcall*)(void* self, void*, uint8_t* light, uint8_t* out, const float* rows);
SpotFn g_spot = nullptr;

std::atomic<int> g_mode{0};
std::atomic<float> g_ahead{kAheadByDefault};
std::atomic<bool> g_dark{false}, g_hooked{false};
std::atomic<uint32_t> g_frame{1};
std::atomic<ULONGLONG> g_darkAt{0};
bool g_hookFailed = false;
ULONGLONG g_hookFrom = 0;

// (The hook's alone: the game asks from one thread; the lock is for a level's end from another.)
std::mutex g_mutex;
constexpr int kLights = 8;
struct Light {
    const void* light = nullptr;
    unsigned kind = 0;
    Learned learned;
    Kept kept;
    Pace byOwn, byGame;
    uint32_t seen = 0;
    bool saidOn = false, saidOff = false, saidLearned = false;
    ULONGLONG said = 0;
};
Light g_lights[kLights];
Carried g_gun;
unsigned g_gunKind = 0;

Light& LightOf(const void* light, unsigned kind, uint32_t frame) {
    Light* oldest = &g_lights[0];
    for (Light& l : g_lights) {
        if (l.light == light && l.kind == kind) {
            l.seen = frame;
            return l;
        }
        if (!l.light || l.seen < oldest->seen)
            oldest = &l;
    }
    *oldest = Light{};
    oldest->light = light;
    oldest->kind = kind;
    oldest->seen = frame;
    return *oldest;
}

// The held gun's own laser: on its beam's line (laserrows.h: the beam's start on Wep_Root), as far ahead as the game has it.
void LaserAt(unsigned kind, const float* read, float* at) {
    const laserrows::LaserRow* row = laserrows::RowOf(kind);
    std::memcpy(at, read, 3 * sizeof(float));
    if (row)
        at[0] = row->emitter[0], at[1] = row->emitter[1], at[2] = row->light[2];
}

bool __fastcall SpotHook(void* self, void*, uint8_t* light, uint8_t* out, const float* rows) {
    const int mode = g_mode.load(std::memory_order_relaxed);
    const bool dark = g_dark.load(std::memory_order_relaxed);
    if (!rows || !light || !out || (!mode && !dark))
        return g_spot(self, nullptr, light, out, rows);
    const uint8_t* data = *reinterpret_cast<uint8_t* const*>(light + kLightData);
    float body[12], delta[16];
    bool moved = false;
    if (!data || !skin::DrawnGunWorld(body, delta, moved))
        return g_spot(self, nullptr, light, out, rows);
    const bool laser = LaserFov(*reinterpret_cast<const float*>(data + kDataFov));
    const float* own = reinterpret_cast<const float*>(light + kLightRows);
    const bool haveGun = moved && Finite(delta, 16);
    What what = kLeave;
    alignas(16) float placed[16];
    const float* give = rows;
    {
        std::lock_guard lock(g_mutex);
        const uint32_t frame = g_frame.load(std::memory_order_relaxed);
        const unsigned kind = skin::HeldGunKind();
        Light& l = LightOf(light, kind, frame);
        Note(l.byGame, rows);
        Note(l.byOwn, own);
        // Where it is on the game's gun: by its own transform (the weapon camera's: within 4 mm whatever the look does, in the game 2026-12-21), or by the one
        // the game made for the eyes' camera (3.5 cm aside, up and down with the look).
        const OnGun byGame = PlaceCarried(body, rows, l.byGame), byOwn = PlaceCarried(body, own, l.byOwn);
        const OnGun& on = byOwn.on ? byOwn : byGame;
        const float* read = byOwn.on ? own : rows;
        what = WhatFor(mode, Keep(l.kept, on, frame), laser, dark, haveGun);
        const bool learnt = on.on && Learn(l.learned, read, on.local);
        float at[3];
        std::memcpy(at, l.learned.have ? l.learned.at : kTorchAt, sizeof(at));
        if (laser)
            LaserAt(kind, l.learned.have ? l.learned.at : on.local, at);
        if (haveGun) {
            float drawn[12];
            Moved(delta, body, drawn);
            if (kind != g_gunKind)
                g_gun = Carried{};  // (another gun: its move isn't this one's)
            g_gunKind = kind;
            Note(g_gun, drawn, frame);
        }
        if (what == kMove) {
            float gun[12];
            Ahead(g_gun, g_ahead.load(std::memory_order_relaxed), gun);
            Transform(gun, at, l.kept.along, placed);
            if (Finite(placed, 16))
                give = placed;
        }
        const char* name = laser ? "laser" : "flashlight";
        if (on.on && !l.saidOn) {
            l.saidOn = true;
            Log("Lights: the held gun's %s (body %u): on the game's gun at (%.4f %.4f %.4f) by %s, its axis %+.3f along the barrel: %s", name, kind, on.local[0],
                on.local[1], on.local[2], byOwn.on ? "the weapon's camera" : "the eyes' camera", on.along,
                what == kMove  ? "from the drawn gun now"
                : what == kDark ? "no light from it, the mod's dot instead (laserdot 1)"
                : mode == 2     ? "left there (lightmove 2)"
                                : "left there (the gun isn't the mod's, or nothing moves it)");
        } else if (!on.on && !l.kept.have && !l.saidOff) {
            l.saidOff = true;
            Log("Lights: a first-person light (frustum %.2f degrees) left alone, not on the held gun (body %u): at (%.3f %.3f %.3f) on it, axis %+.3f, by the "
                "eyes' camera; (%.3f %.3f %.3f), %+.3f by the weapon's",
                *reinterpret_cast<const float*>(data + kDataFov), kind, byGame.local[0], byGame.local[1], byGame.local[2], byGame.along, byOwn.local[0],
                byOwn.local[1], byOwn.local[2], byOwn.along);
        }
        if (learnt && !l.saidLearned) {
            l.saidLearned = true;
            Log("Lights: the held gun's %s's place read: (%.4f %.4f %.4f) on it (body %u)", name, l.learned.at[0], l.learned.at[1], l.learned.at[2], kind);
        }
        if (const ULONGLONG now = GetTickCount64(); mode == 2 && now - l.said >= 1000) {
            l.said = now;
            Log("Lights: %s, frame %u: the light at (%.3f %.3f %.3f) in the world; on the game's gun (%.4f %.4f %.4f) axis %+.4f by the eyes' camera, (%.4f %.4f "
                "%.4f) %+.4f by the weapon's; the gun %s",
                name, frame, rows[12], rows[13], rows[14], byGame.local[0], byGame.local[1], byGame.local[2], byGame.along, byOwn.local[0], byOwn.local[1],
                byOwn.local[2], byOwn.along, haveGun ? "moved to the hand" : "not moved");
        }
    }
    const bool lit = g_spot(self, nullptr, light, out, give);
    if (lit && what == kDark) {
        // (Never "not lit": the game would take it out of its list and ask with no place in it the next frame.)
        std::memset(out + kOutColour, 0, 12);
        std::memset(out + kOutColour2, 0, 12);
        out[kOutShadow] = 0;
        g_darkAt.store(GetTickCount64(), std::memory_order_relaxed);
    }
    return lit;
}

void Hook() {
    const ULONGLONG now = GetTickCount64();
    if (!g_hookFrom)
        g_hookFrom = now;
    if (!gamebuild::Known()) {
        g_hookFailed = true;
        Log("Lights: this bf3.exe isn't one the mod knows: the held gun's lights stay the game's");
        return;
    }
    uint8_t code[sizeof(kSpotStart)] = {};
    if (!camera::SafeRead(kSpotAt, code, sizeof(code)) || !gamebuild::Same(gamebuild::Key(kSpotAt), kSpotStart, code, sizeof(code))) {
        if (now - g_hookFrom >= 10000) {
            g_hookFailed = true;
            Log("Lights: the game's code at %08X isn't as read: the held gun's lights stay the game's", static_cast<unsigned>(static_cast<uintptr_t>(kSpotAt)));
        }
        return;
    }
    void* const at = reinterpret_cast<void*>(static_cast<uintptr_t>(kSpotAt));
    if (MH_CreateHook(at, reinterpret_cast<void*>(&SpotHook), reinterpret_cast<void**>(&g_spot)) != MH_OK || MH_EnableHook(at) != MH_OK) {
        g_hookFailed = true;
        Log("Lights: could not hook the first person's lights: they stay the game's");
        return;
    }
    g_hooked.store(true, std::memory_order_relaxed);
    Log("Lights: hooked what the first person's lights give the frame (%08X)", static_cast<unsigned>(static_cast<uintptr_t>(kSpotAt)));
}

}  // namespace

void SetWord(int mode, float ahead) {
    mode = std::clamp(mode, 0, 2);
    ahead = std::isfinite(ahead) ? std::clamp(ahead, 0.0f, 3.0f) : kAheadByDefault;
    const float wasAhead = g_ahead.exchange(ahead, std::memory_order_relaxed);
    const int was = g_mode.exchange(mode, std::memory_order_relaxed);
    if (was == mode && (wasAhead == ahead || !mode))
        return;
    if (mode) {
        std::lock_guard lock(g_mutex);
        for (Light& l : g_lights)
            l = Light{};  // (each said again)
    }
    if (mode == 1)
        Log("Lights: on: the held gun's flashlight and laser light from the held gun (weapon.txt lightmove 1; its move carried %.1f frames on)", ahead);
    else if (mode == 2)
        Log("Lights: their lines alone, nothing moved (lightmove 2)");
    else
        Log("Lights: off: the held gun's lights where the game has them");
}

void WantDark(bool on) { g_dark.store(on, std::memory_order_relaxed); }

bool LaserDark() {
    const ULONGLONG at = g_darkAt.load(std::memory_order_relaxed);
    return at && GetTickCount64() - at <= 150;
}

void OnFrame() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kGameLights))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    g_frame.fetch_add(1, std::memory_order_relaxed);
    if (!g_hooked.load(std::memory_order_relaxed) && !g_hookFailed && (g_mode.load(std::memory_order_relaxed) || g_dark.load(std::memory_order_relaxed)))
        Hook();
}

}  // namespace lightmove
