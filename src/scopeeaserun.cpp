#include "scopeeaserun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "camera.h"
#include "ground.h"
#include "input.h"
#include "laserdotmath.h"
#include "log.h"
#include "proneaimrun.h"
#include "recoilguns.h"
#include "scopeease.h"
#include "scopeview.h"
#include "skin.h"
#include "solidrun.h"

namespace scopeeaserun {
namespace {

struct Glass {
    uint32_t gun = 0;
    float at[3] = {}, fall = 0.0f, power = 0.0f;
    ULONGLONG when = 0;
};
std::mutex g_mutex;
Glass g_glass;  // under g_mutex: the last drawn
struct Round {
    const recoilguns::Row* row = nullptr;
    float speed = 0.0f, gravity = 0.0f;
};
Round g_rounds[8];  // under g_mutex: the slots' guns
int g_nextRound = 0;

// hands::Update's thread alone:
scopeease::State g_steady;
scopeease::Held g_held;
scopeease::Placed g_placed;
// The ray to what the cross is on (ground.h's, as the laser's dot asks: through glass and his own body), one at a time, 15 a second while an eye is at a scope.
struct Ray {
    uint32_t serial = 0;
    ULONGLONG askedAt = 0;
    float from[3] = {}, on[3] = {}, end[3] = {};
    int links = 0;
};
Ray g_ray;
float g_range = scopeease::kRangeFirst, g_least = 0.0f, g_most = 0.0f;  // metres; ... since an eye came to it
bool g_met = false;  // ... by a ray
float g_micros = 0.0f;  // the dearest of them, on the game's thread
Round g_round;       // the gun's at the eye
constexpr uint32_t kRayFlags = 0x85;  // (laserdot.cpp's: the detail shapes, soldiers and bodies)
constexpr ULONGLONG kRayEvery = 66, kRayLost = 400;
constexpr float kRayFrom = 0.6f;  // metres before the glass: past his own body
float g_power = 0.0f;
bool g_resting = false;
ULONGLONG g_slideAt = 0, g_steadyAt = 0;
bool g_said = false;       // an eye at it, said
ULONGLONG g_since = 0, g_otherSince = 0;
float g_mostTurned = 0.0f; // degrees, since then
double g_turned = 0.0;     // ... squared
int g_frames = 0;
constexpr ULONGLONG kFresh = 120;  // milliseconds

const char* StanceName(int stance) { return stance == 2 ? "lying" : stance == 1 ? "crouched" : "standing"; }

// How far off what the sight's line meets is: g_range, by the last ray back. at, line: the glass and its line in the head's space.
void StepRange(const float at[3], const float line[3], ULONGLONG now) {
    if (g_ray.serial) {
        ground::SweepHit hit;
        const int back = ground::SweepBack(g_ray.serial, hit);
        if (back == 0 && now - g_ray.askedAt < kRayLost)
            return;
        g_ray.serial = 0;
        if (back == 1) {
            g_micros = std::fmax(g_micros, hit.micros);
            const int next = laserdot::ChainNextOf(laserdot::Classify(hit.hit, static_cast<int>(hit.what), hit.entity, input::PlayerPhysics()), g_ray.links);
            if (next == laserdot::kChainOn) {
                float from[3];
                for (int i = 0; i < 3; ++i)
                    from[i] = hit.point[i] + laserdot::kChainStep * g_ray.on[i];
                g_ray.serial = ground::Sweep(from, g_ray.end, kRayFlags);
                ++g_ray.links;
                return;
            }
            if (next == laserdot::kChainKeep) {
                g_range = std::sqrt((hit.point[0] - g_ray.from[0]) * (hit.point[0] - g_ray.from[0]) + (hit.point[1] - g_ray.from[1]) * (hit.point[1] - g_ray.from[1]) +
                                    (hit.point[2] - g_ray.from[2]) * (hit.point[2] - g_ray.from[2]));
                g_least = g_met ? std::fmin(g_least, g_range) : g_range, g_most = g_met ? std::fmax(g_most, g_range) : g_range;
                g_met = true;
            }
        }
    }
    float to[12], origin[3];
    if (now - g_ray.askedAt < kRayEvery || !ground::Casting() || !skin::LatestSeenFrom(to, origin))
        return;
    g_ray = Ray{};
    g_ray.askedAt = now;
    float from[3];
    for (int i = 0; i < 3; ++i) {
        g_ray.from[i] = to[i * 4] * at[0] + to[i * 4 + 1] * at[1] + to[i * 4 + 2] * at[2] + to[i * 4 + 3] + origin[i];
        g_ray.on[i] = to[i * 4] * line[0] + to[i * 4 + 1] * line[1] + to[i * 4 + 2] * line[2];
        from[i] = g_ray.from[i] + kRayFrom * g_ray.on[i];
        g_ray.end[i] = g_ray.from[i] + scopeease::kRangeMost * g_ray.on[i];
    }
    if (scopeease::Finite3(from) && scopeease::Finite3(g_ray.end))
        g_ray.serial = ground::Sweep(from, g_ray.end, kRayFlags);
}

}  // namespace

void NoteRound(const recoilguns::Row* row, uintptr_t fire, float speed) {
    uint32_t projectile = 0;
    float gravity = 0.0f, lives = 0.0f;
    uint8_t instant = 1;
    if (!row || !fire || !camera::SafeRead(fire + 0x98, &projectile, sizeof(projectile)) || !projectile || !camera::SafeRead(projectile + 0x78, &lives, sizeof(lives)) ||
        !camera::SafeRead(projectile + 0xCC, &gravity, sizeof(gravity)) || !camera::SafeRead(projectile + 0x105, &instant, sizeof(instant)) || instant || !(lives > 0.0f && lives < 60.0f) ||
        !(scopeease::Lean(speed, gravity, 100.0f) > 0.0f))
        gravity = 0.0f;  // (not a round that falls, or not read: the glass along the sight's own line)
    std::lock_guard lock(g_mutex);
    Round* r = nullptr;
    for (Round& known : g_rounds)
        if (known.row == row)
            r = &known;
    if (!r) {
        r = &g_rounds[g_nextRound];
        g_nextRound = (g_nextRound + 1) % static_cast<int>(sizeof(g_rounds) / sizeof(g_rounds[0]));
    }
    *r = Round{row, speed, gravity};
}

void ReadWords(char* text) {
    bool drop = true;
    const bool on = scopeease::WordIn(text, &drop);
    if (scopeease::g_drop.exchange(drop, std::memory_order_relaxed) != drop && on)
        Log("Scope ease: the glass looks %s", drop ? "at where the round lands" : "along the sight's own line, the round's drop left out (weapon.txt scopeease 2)");
    if (scopeease::g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Scope ease: %s", on ? "on (weapon.txt scopeease 1, or no line): the picture in the middle of the glass, the scope to the eye, the hands' tremble taken out"
                                 : "off (weapon.txt scopeease 0): the scopes as before");
}

void NoteGlass(uint32_t gun, const float glass[3], float fall, float power) {
    if (!scopeease::Finite3(glass) || !std::isfinite(fall))
        return;
    std::lock_guard lock(g_mutex);
    g_glass.gun = gun, g_glass.fall = fall, g_glass.power = power;
    std::memcpy(g_glass.at, glass, sizeof(g_glass.at));
    g_glass.when = GetTickCount64();
}

steer::Output Steady(const steer::Output& s, const Gun& gun) {
    const ULONGLONG now = GetTickCount64();
    const float at = scopeease::On() && now - g_slideAt < kFresh ? g_held.at : 0.0f;
    if (!(at > 0.0f) && !(g_steady.weight > 0.0f)) {
        g_steady.have = false;
        return s;
    }
    if (!gun.turn || !gun.headPose)
        return s;
    if (now - g_steadyAt > kFresh)
        g_steady = scopeease::State{};
    g_steadyAt = now;
    float room[9];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            room[i * 3 + j] = gun.headPose[i * 4] * gun.turn[j] + gun.headPose[i * 4 + 1] * gun.turn[3 + j] + gun.headPose[i * 4 + 2] * gun.turn[6 + j];
    const steer::Quat own = s.weight > 0.0f ? s.turn : steer::Quat{};
    const steer::Quat raw = steer::Normalized(steer::Mul(scopeease::FromRows(room), own));
    const float cut = scopeease::CutOff(gun.twoHands, input::StanceIndex(), g_resting, g_power);
    const steer::Quat turn = scopeease::Steady(g_steady, raw, gun.seconds, at, cut);
    const float degrees = scopeease::Angle(turn) / steer::kDegree;
    if (!(g_steady.weight > 0.0f) || !std::isfinite(degrees))
        return s;
    g_mostTurned = std::fmax(g_mostTurned, degrees);
    g_turned += static_cast<double>(degrees) * degrees;
    ++g_frames;
    steer::Output out = s;
    out.turn = steer::Normalized(steer::Mul(own, turn));
    if (!(out.weight > 0.0f))
        out.weight = 1e-4f;  // (hands.cpp turns the gun by it only with a weight: as stockrun's)
    return out;
}

float Slide(uint32_t gun, bool inHand, const float* held, const float* drawn, const float eyes[2][3], const float* moved, float seconds, float aside[2]) {
    const ULONGLONG now = GetTickCount64();
    scopeease::Held h;
    Glass glass;
    if (scopeease::On() && inHand && held && drawn && eyes) {
        {
            std::lock_guard lock(g_mutex);
            glass = g_glass;
        }
        if (glass.gun == gun && glass.when && now - glass.when < kFresh && glass.power > scopeease::kPower) {
            // The eyes as they are to the gun as it's drawn: out of the held gun's space, into the drawn one's (both turns alone and a place).
            // ... and to it before a floor or a wall moved it.
            float in[2][3], own[2][3];
            for (int e = 0; e < 2; ++e) {
                float v[3];
                for (int i = 0; i < 3; ++i)
                    v[i] = held[i * 4] * eyes[e][0] + held[i * 4 + 1] * eyes[e][1] + held[i * 4 + 2] * eyes[e][2] + held[i * 4 + 3] - drawn[i * 4 + 3];
                for (int i = 0; i < 3; ++i) {
                    in[e][i] = drawn[i] * v[0] + drawn[4 + i] * v[1] + drawn[8 + i] * v[2];
                    own[e][i] = in[e][i] + (moved ? drawn[i] * moved[0] + drawn[4 + i] * moved[1] + drawn[8 + i] * moved[2] : 0.0f);
                }
            }
            h = scopeview::Able() ? scopeease::AtGlass(glass.at, glass.fall, in, g_placed.eye, moved ? own : nullptr) : scopeease::Held{};
        }
    }
    g_held = h;
    g_slideAt = now;
    if (h.at > 0.0f)
        g_power = glass.power;
    const float slide = scopeease::Place(g_placed, h, seconds);
    aside[0] = h.aside[0], aside[1] = h.aside[1];
    scopeease::g_back.store(h.back, std::memory_order_relaxed);
    for (int e = 0; e < 2; ++e)
        scopeease::g_dark[e].store(g_placed.dark[e], std::memory_order_relaxed);
    // ---- The round's drop: how far off what the cross is on is, and the glass leant to where the round lands there ----
    float lean = 0.0f;
    if (h.at > 0.0f) {
        const recoilguns::Row* const row = recoilguns::ByBody(gun);
        {
            std::lock_guard lock(g_mutex);
            g_round = Round{};
            for (const Round& r : g_rounds)
                if (row && r.row && std::strcmp(r.row->name, row->name) == 0)
                    g_round = r;
        }
        if (g_round.gravity < 0.0f && scopeease::g_drop.load(std::memory_order_relaxed)) {
            float line[3], at[3], way[3];
            scopeease::LineOf(glass.fall, line);
            for (int i = 0; i < 3; ++i) {
                at[i] = drawn[i * 4] * glass.at[0] + drawn[i * 4 + 1] * glass.at[1] + drawn[i * 4 + 2] * glass.at[2] + drawn[i * 4 + 3];
                way[i] = drawn[i * 4] * line[0] + drawn[i * 4 + 1] * line[1] + drawn[i * 4 + 2] * line[2];
            }
            StepRange(at, way, now);
            const float to = scopeease::Lean(g_round.speed, g_round.gravity, g_range), was = scopeease::g_lean.load(std::memory_order_relaxed);
            lean = was > 0.0f ? scopeease::StepLean(was, to, seconds) : to;
        }
    }
    scopeease::g_lean.store(lean, std::memory_order_relaxed);
    g_resting = solidrun::Lift(0) > 0.001f || proneaimrun::Rests() || (moved && moved[0] * moved[0] + moved[1] * moved[1] + moved[2] * moved[2] > 1e-6f);
    // ---- The lines: an eye come to a scope, and off it (each held 0.3 s, so a pass by the face says nothing) ----
    if ((h.at > 0.5f) == g_said) {
        g_otherSince = 0;
    } else {
        if (!g_otherSince)
            g_otherSince = now;
        if (now - g_otherSince >= 300) {
            g_otherSince = 0;
            g_said = !g_said;
            if (g_said) {
                char drop[120] = "the round's drop left out (its gravity not read, or scopeease 2)";
                if (lean > 0.0f)
                    std::snprintf(drop, sizeof(drop), "the round's drop at %.0f m%s %.0f cm (%.0f m/s, %.2f m/s/s)", g_range, g_met ? "" : " (no ray back)", lean * g_range * 100.0f, g_round.speed,
                                  g_round.gravity);
                Log("Scope ease: an eye (%s) at the scope (%.2fx): its glass %.1f cm before the eye at its own place, %.1f cm off its line; slid back %.1f cm to it%s; %s%s, the tremble "
                    "cut from %.2f Hz up; %s",
                    h.eye == 0 ? "left" : "right", glass.power, -h.from[2] * 100.0f, std::hypot(h.from[0], h.from[1]) * 100.0f, slide * 100.0f,
                    h.aside[0] != 0.0f || h.aside[1] != 0.0f ? ", kept to it over the gun's push" : "", StanceName(input::StanceIndex()), g_resting ? ", the gun on something" : "",
                    g_steady.hz, drop);
                g_since = now;
                g_mostTurned = 0.0f, g_turned = 0.0, g_frames = 0;
            } else {
                char ranges[120] = "";
                if (g_met)
                    std::snprintf(ranges, sizeof(ranges), "; the cross on things %.0f to %.0f m off, the dearest ray to them %.0f us", g_least, g_most, g_micros);
                Log("Scope ease: the eye off the scope after %.1f s (%s): the gun's turn steadied by %.2f degrees (rms), %.2f at the most%s",
                    static_cast<double>(now - g_since) / 1000.0,
                    !scopeease::On() ? "switched off" : !scopeview::Able() ? "the scopes' own picture held back or off" : !inHand ? "the gun not in a hand" : !(glass.when && now - glass.when < kFresh) ? "no scope drawn on it" : "beside it or too far behind",
                    g_frames ? std::sqrt(g_turned / g_frames) : 0.0, g_mostTurned, ranges);
                g_met = false, g_micros = 0.0f;
            }
        }
    }
    return slide;
}

}  // namespace scopeeaserun
