#pragma once
// weapon.txt "scenestab" in the game: src/scenestab.h's word, what it's told of a scene's draws, its step a picture with the thump, the buzz and the log line. Called by skin.cpp.

#include <windows.h>

#include <atomic>
#include <cstdint>

#include "hangarmsrun.h"
#include "input.h"
#include "log.h"
#include "scenestab.h"
#include "sounds.h"
#include "weaponwords.h"

namespace scenestabrun {

inline std::atomic<bool> g_on{scenestab::kOnByDefault};
inline bool g_seen = false;       // the injector drawn in this picture (the render thread's, all of these)
inline bool g_was = false;        // ... or in the last
inline bool g_down = false;       // ... and pointing down, as it's pressed
inline scenestab::Picture g_now;  // this picture's
inline scenestab::State g_state;

// From the whole of weapon.txt (null: no file): its line blanked, so no other word sees it.
inline void ReadWord(char* text) {
    bool on = scenestab::kOnByDefault;
    constexpr char kWord[] = "scenestab";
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
    Log("Scene stab: %s", on ? "the adrenaline shot goes home: the hand and the injector moved the 7 to 9 cm its end stops short of his chest (weapon.txt scenestab 1, the default: "
                               "scenestab.h)"
                             : "the adrenaline shot as the game has it, short of his chest (weapon.txt scenestab 0)");
}

// The injector's draw in a scene (its palette as the game sent it, its first bones at least): true for its colour and its depth pass.
inline bool IsInjector(uint32_t count, uint32_t start) { return count == 1359 && (start == 0 || start == 1359); }
inline void NoteInjector(const float* palette) {
    if (g_seen || !g_on.load(std::memory_order_relaxed) || !hangarms::Rigid(palette))
        return;
    g_seen = true;
    for (int r = 0; r < 3; ++r)
        g_now.axis[r] = palette[r * 4 + 2];
    g_down = -g_now.axis[1] > scenestab::kDown - 0.1f;
}
// His own arms' draw while the injector is about: the left palm from the game's own camera.
inline bool About() { return g_seen || g_was; }
// ... and pointing down in this picture or the last, or still moved: its own palette wanted whole too.
inline bool Pressing() { return g_down || g_state.share > 0.0f; }
inline void NoteArms(const hangarmsrun::List& list, const float* palette) {
    if (g_now.palm || !list.bones)
        return;
    hangarms::Hands h;
    hangarms::Take(h, list.bones, list.count, palette);
    if (!h.have[hangarms::kLeftPalm])
        return;
    float at[3];
    hangarms::Moved(h.m[hangarms::kLeftPalm], hangarms::kBind[hangarms::kLeftPalm], at);
    std::lock_guard lock(hangarmsrun::g_mutex);
    const hangarms::Camera& c = hangarmsrun::g_camera;
    if (!c.known)
        return;
    const float d[3] = {static_cast<float>(at[0] - c.eye[0]), static_cast<float>(at[1] - c.eye[1]), static_cast<float>(at[2] - c.eye[2])};
    for (int r = 0; r < 3; ++r)
        g_now.at[r] = (r == 2 ? -1.0f : 1.0f) * (c.rows[r * 3] * d[0] + c.rows[r * 3 + 1] * d[1] + c.rows[r * 3 + 2] * d[2]);
    g_now.palm = true;
}
inline bool Moving() { return g_state.share > 0.0f; }

// Once a picture, before the next one's draws (beside hangarmsrun::Step, before it forgets the picture's camera).
inline void Step() {
    static LARGE_INTEGER s_last{}, s_rate{};
    static int s_unknown = 0;
    if (!g_seen && !g_was)
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!s_rate.QuadPart)
        QueryPerformanceFrequency(&s_rate);
    g_now.dt = g_was ? static_cast<float>(now.QuadPart - s_last.QuadPart) / static_cast<float>(s_rate.QuadPart) : 0.0f;
    s_last = now;
    g_now.injector = g_seen && g_on.load(std::memory_order_relaxed);
    const bool was = g_state.on;
    s_unknown = g_seen && !g_now.palm ? s_unknown + 1 : 0;
    if (s_unknown == 72)
        Log("Scene stab: the injector drawn for 72 pictures with his left palm not known in them: nothing moved");
    if (scenestab::Step(g_state, g_now)) {
        sounds::PlayAt("hit_plastic_v0_loose", 0.0f, 1.0f, 0.75f);
        input::Buzz(0, 0.5f, 0.06f);
        Log("Scene stab: the injector's end on his chest %.2f s into the press: the hand and it moved %.1f cm along it by now, a thump and a buzz in the left hand (scenestab 1)", g_state.since,
            100.0f * std::sqrt(g_state.shift[0] * g_state.shift[0] + g_state.shift[1] * g_state.shift[1] + g_state.shift[2] * g_state.shift[2]));
    }
    if (was && !g_state.on)
        Log("Scene stab: the hand lifts after %.1f s: let go in 0.2 s", g_state.since);
    g_was = g_seen;
    g_down = g_down && g_seen;
    g_seen = false;
    g_now = scenestab::Picture{};
}

}  // namespace scenestabrun
