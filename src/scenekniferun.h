#pragma once
// weapon.txt "sceneknife" in the game: src/sceneknife.h's word, what it's told of a scene's draws, its step a picture and its log lines. Called by skin.cpp.

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <mutex>

#include "log.h"
#include "menustate.h"
#include "sceneknife.h"
#include "weaponwords.h"

namespace scenekniferun {

inline std::atomic<bool> g_on{sceneknife::kOnByDefault};
inline std::atomic<bool> g_waits{true};      // its draws left out of this picture, both eyes' and the shadows' alike
inline std::atomic<uint32_t> g_left{0};      // draws left out in the scene
inline std::mutex g_mutex;                   // those below
inline bool g_drawn = false, g_seen = false;  // in this picture; ... and its place read
inline float g_rows[12] = {};

// From the whole of weapon.txt (null: no file): its line blanked, so no other word sees it.
inline void ReadWord(char* text) {
    bool on = sceneknife::kOnByDefault;
    constexpr char kWord[] = "sceneknife";
    if (text)
        for (char* at = text; (at = const_cast<char*>(weaponwords::WordAt(at, kWord))) != nullptr;) {
            const char* p = at + sizeof(kWord) - 1;
            while (*p == ' ' || *p == '\t')
                ++p;
            on = *p != '0';
            while (at != text && at[-1] != '\n')
                --at;
            for (; *at && *at != '\n'; ++at)
                *at = ' ';
        }
    static int s_said = -1;
    g_on.store(on, std::memory_order_relaxed);
    if (s_said == static_cast<int>(on))
        return;
    s_said = on;
    Log("Scene knife: %s", on ? "the killer's knife at Fear No Evil's end not seen till his hand is at it (weapon.txt sceneknife 1, the default: sceneknife.h)"
                              : "the killer's knife hangs in the air till his hand comes for it, as the game draws it (weapon.txt sceneknife 0)");
}

// One of a scripted camera's draws with the knife's count and start. rows: its bone as the game sent it (null: not known); buffers(ib, vb): the sizes of those bound. True: left out.
template <class Buffers>
bool Draw(uint32_t count, uint32_t start, const float* rows, Buffers&& buffers) {
    if (!g_on.load(std::memory_order_relaxed) || !sceneknife::MayBe(count, start))
        return false;
    uint32_t ib = 0, vb = 0;
    buffers(ib, vb);
    if (!sceneknife::Is(count, start, ib, vb))
        return false;
    {
        std::lock_guard lock(g_mutex);
        g_drawn = true;
        if (rows && !g_seen) {
            g_seen = true;
            for (int i = 0; i < 12; ++i)
                g_rows[i] = rows[i];
        }
    }
    if (!g_waits.load(std::memory_order_relaxed))
        return false;
    g_left.fetch_add(1, std::memory_order_relaxed);
    return true;
}

// Once a picture, before the next one's draws. scene: the one just drawn was a scripted camera's.
inline void Step(bool scene) {
    static sceneknife::State s_state;
    static bool s_said = false;
    static ULONGLONG s_since = 0;
    static LARGE_INTEGER s_at{}, s_rate{};
    LARGE_INTEGER clock;
    QueryPerformanceCounter(&clock);
    if (!s_rate.QuadPart)
        QueryPerformanceFrequency(&s_rate);
    // (The whole of a halt: the scene goes on by the clock through it. With the pause menu up it stands.)
    const double seconds = s_at.QuadPart && !menustate::Paused() ? static_cast<double>(clock.QuadPart - s_at.QuadPart) / static_cast<double>(s_rate.QuadPart) : 0.0;
    s_at = clock;
    float rows[12];
    bool drawn = false, seen = false;
    {
        std::lock_guard lock(g_mutex);
        drawn = g_drawn, seen = g_seen, g_drawn = g_seen = false;
        for (int i = 0; i < 12; ++i)
            rows[i] = g_rows[i];
    }
    const bool known = s_state.known, waited = s_state.waits;
    const bool moved = sceneknife::Step(s_state, drawn, seen ? rows : nullptr, scene, seconds);
    if (s_state.known && !known) {
        s_since = GetTickCount64(), s_said = true;
        Log("Scene knife: the killer's knife waits at (%.2f %.2f %.2f) of the scene's space, at rest there after %d pictures, %.1f s into the scene: left out till his hand is at it, %.1f s into it (sceneknife 1)",
            s_state.at[0], s_state.at[1], s_state.at[2], s_state.pictures, s_state.time, sceneknife::kTaken);
    } else if (moved && s_state.time >= sceneknife::kTaken)
        Log("Scene knife: %.1f s into the scene, his hand is at it: drawn from here on (at most %.1f cm off its place till now); %u draws of it left out", s_state.time, s_state.most * 100.0f,
            g_left.load(std::memory_order_relaxed));
    else if (moved && !s_state.known)
        Log("Scene knife: never at rest in its first %d pictures (at (%.2f %.2f %.2f) now): a hand has it, drawn from here on", s_state.pictures, s_state.last[0], s_state.last[1], s_state.last[2]);
    else if (moved)
        Log("Scene knife: moved after %.1f s, %.1f cm by now: drawn from here on; %u draws of it left out", (GetTickCount64() - s_since) / 1000.0, s_state.most * 100.0f,
            g_left.load(std::memory_order_relaxed));
    else if (waited && !s_state.waits)
        Log("Scene knife: its place not to be read for %d pictures: drawn from here on as the game has it", sceneknife::kUnread);
    else if (known && !s_state.known && s_said) {
        s_said = false;
        Log("Scene knife: the scene is over; %u draws of the knife left out in it", g_left.exchange(0, std::memory_order_relaxed));
    }
    g_waits.store(sceneknife::Waits(s_state), std::memory_order_relaxed);
}

}  // namespace scenekniferun
