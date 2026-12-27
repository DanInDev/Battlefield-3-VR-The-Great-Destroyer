// The shine on a gun to pick up, one clock for both eyes, in the game: the hook, the word and the lines. pickupshine.h has the why and the rule.
#include "pickupshine.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>

#include <MinHook.h>

#include "camera.h"
#include "handleap.h"
#include "log.h"
#include "togetherpolicy.h"

namespace pickupshine {
namespace {

using StepFn = void(__fastcall*)(uint8_t* drawer, void*, void* what, float seconds);
StepFn g_step = nullptr;

std::atomic<bool> g_on{kOnByDefault};
std::atomic<float> g_apart{0.0f};  // how far a clock was from the one it was given, seconds: said once
std::mutex g_mutex;                // the clock (each view is stepped by a job of its own, on any thread)
Clock g_clock;

bool g_done = false, g_said = false;
ULONGLONG g_from = 0;

double Now() {
    LARGE_INTEGER t, second;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&second);
    return static_cast<double>(t.QuadPart) / static_cast<double>(second.QuadPart);
}

void __fastcall StepHook(uint8_t* drawer, void*, void* what, float seconds) {
    g_step(drawer, nullptr, what, seconds);
    if (!g_on.load(std::memory_order_relaxed))
        return;
    float& clock = *reinterpret_cast<float*>(drawer + kClockAt);
    const float own = clock;
    {
        std::lock_guard lock(g_mutex);
        clock = g_clock.Give(drawer, own, seconds, Now());
    }
    if (clock != own) {
        const float off = std::fabs(clock - own), part = off - std::floor(off);
        g_apart.store(2.0f * std::min(part, 1.0f - part), std::memory_order_relaxed);
    }
}

}  // namespace

void ReadWord(char* text) {
    const bool on = handleap::TakeWord(text, "pickupshine", kOnByDefault);
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Pickups: the shine on a gun to take: %s", on ? "one clock for both eyes" : "a clock for each eye, as the game has it (pickupshine 0)");
}

void OnFrame() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kGameLights))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    if (g_done) {
        if (const float apart = g_said ? 0.0f : g_apart.load(std::memory_order_relaxed)) {
            g_said = true;
            Log("Pickups: the two eyes' clocks of that shine were %.2f s apart, and are one now", apart);
        }
        return;
    }
    if (!g_on.load(std::memory_order_relaxed) || !gamebuild::Known())
        return;
    const ULONGLONG now = GetTickCount64();
    if (!g_from)
        g_from = now;
    const unsigned at = static_cast<unsigned>(static_cast<uintptr_t>(kStepAt));
    uint8_t code[sizeof(kStep)] = {};
    if (!camera::SafeRead(kStepAt, code, sizeof(code)) || !gamebuild::Same(gamebuild::Key(kStepAt), kStep, code, sizeof(code))) {
        g_done = now - g_from >= 10000;
        if (g_done)
            Log("Pickups: the game's code at %08X isn't as read: the shine on a gun to take keeps a clock for each eye", at);
        return;
    }
    g_done = true;
    void* const target = gamebuild::Ptr(kStepAt);
    if (MH_CreateHook(target, reinterpret_cast<void*>(&StepHook), reinterpret_cast<void**>(&g_step)) != MH_OK || MH_EnableHook(target) != MH_OK) {
        Log("Pickups: the game's step at %08X couldn't be hooked: the shine on a gun to take keeps a clock for each eye", at);
        return;
    }
    Log("Pickups: the shine on a gun to take runs on one clock for both eyes (%08X)", at);
}

}  // namespace pickupshine
