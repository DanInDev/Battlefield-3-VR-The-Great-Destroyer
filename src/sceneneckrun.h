#pragma once
// weapon.txt "sceneneck" in the game: src/sceneneck.h's word, its step a build of the views (camera.cpp BeginViews), the head's way (headmove.cpp Build), his body's draws
// (skin.cpp) and its log lines.

#include <windows.h>

#include <atomic>
#include <cstdint>

#include "log.h"
#include "sceneneck.h"
#include "weaponwords.h"

namespace sceneneckrun {

inline std::atomic<int> g_mode{static_cast<int>(sceneneck::kDefault)};
inline sceneneck::Mode ModeNow() { return static_cast<sceneneck::Mode>(g_mode.load(std::memory_order_relaxed)); }
inline std::atomic<ULONGLONG> g_bodyAt{0};  // his own body's last draw in a scripted picture
inline std::atomic<bool> g_armsAlone{false};  // his chest and legs out of the pictures to come: the view builder's wish
inline std::atomic<uint32_t> g_armsAloneFor{0};  // ... of this one (its serial + 1; 0 none): every pass of it and both eyes alike
inline std::atomic<uint32_t> g_out{0};        // draws so far without them
inline sceneneck::State g_state;              // the view builder's thread only, with ...
inline float g_dt = 0.0f;                     // ... seconds between its last two builds

// From the whole of weapon.txt (null: no file): its line blanked, so no other word sees it.
inline void ReadWord(char* text) {
    int mode = static_cast<int>(sceneneck::kDefault);
    constexpr char kWord[] = "sceneneck";
    if (text)
        for (char* at = text; (at = const_cast<char*>(weaponwords::WordAt(at, kWord))) != nullptr;) {
            const char* p = at + sizeof(kWord) - 1;
            while (*p == ' ' || *p == '\t')
                ++p;
            mode = *p == '0' ? 0 : *p == '2' ? 2 : 1;
            while (at != text && at[-1] != '\n')
                --at;
            for (; *at && *at != '\n'; ++at)
                *at = ' ';
        }
    static int s_said = -1;
    g_mode.store(mode, std::memory_order_relaxed);
    if (s_said == mode)
        return;
    s_said = mode;
    Log("Scene neck: %s", mode == 0   ? "a scene's straight ahead and the head's way in it as before 2026-12-23 (weapon.txt sceneneck 0)"
                          : mode == 2 ? "in every scene with his body in it the eye where the game's camera is, only the turning free; his neck never before his eyes (weapon.txt sceneneck 2)"
                                      : "in a scene his own neck stays behind him, never before his eyes (weapon.txt sceneneck 1, the default: sceneneck.h)");
}

// A draw of his own body in a scripted picture (skin.cpp, by the player's own palette).
inline void NoteBody() { g_bodyAt.store(GetTickCount64(), std::memory_order_relaxed); }

// As a build of the views begins: what the last one made of its scripted camera (viewturn::Level), taken: it had one.
template <class Level>
void Latch(Level& level, bool taken) {
    const sceneneck::Mode mode = ModeNow();
    level.upright = mode != sceneneck::Mode::kOff;
    const bool was = g_state.on;
    static LARGE_INTEGER s_last{}, s_rate{};
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!s_rate.QuadPart)
        QueryPerformanceFrequency(&s_rate);
    g_dt = s_last.QuadPart ? std::clamp(static_cast<float>(now.QuadPart - s_last.QuadPart) / static_cast<float>(s_rate.QuadPart), 0.0f, 0.05f) : 0.0f;
    s_last = now;
    if (mode == sceneneck::Mode::kOff) {
        g_state = sceneneck::State{}, g_armsAlone.store(false, std::memory_order_relaxed);
        return;
    }
    if (!taken && !g_state.known)
        return;
    const float turned = g_state.turned;
    const bool mine = GetTickCount64() - g_bodyAt.load(std::memory_order_relaxed) < 250;
    sceneneck::Step(g_state, taken, mine, level.rows, level.back, g_dt);
    g_armsAlone.store(g_state.on, std::memory_order_relaxed);
    static ULONGLONG s_from = 0;
    if (g_state.on && !was) {
        s_from = GetTickCount64();
        g_out.store(0, std::memory_order_relaxed);
        Log("Scene neck: the scene's camera looks %.0f degrees down with his neck %.0f cm over the eye and before it: straight ahead brought round till it's behind, the head's way taken off, his "
            "chest and legs not drawn (sceneneck %d)",
            std::asin(level.rows[7] < 1.0f ? level.rows[7] : 1.0f) * 57.29578f, g_state.neck[1] * 100.0f, static_cast<int>(mode));
    } else if (was && !g_state.on) {
        Log("Scene neck: %s after %.1f s: straight ahead brought round %.0f degrees in all, %u draws of his chest and legs left out", g_state.known ? "he's upright again" : "the scene over",
            (GetTickCount64() - s_from) / 1000.0, turned * 57.29578f, g_out.load(std::memory_order_relaxed));
    }
}
// The head's way in the room as headmove.h made it for this build (metres, the world's axes).
inline void Keep(bool scripted, float* move) {
    if (ModeNow() != sceneneck::Mode::kOff && (scripted || g_state.share > 0.0f || g_state.guard > 0.0f))
        sceneneck::Keep(g_state, ModeNow(), move, scripted, g_dt);
}
// Between two pictures (skin.cpp NoteScriptedRun): the wish as it stands goes for the whole of the next one.
inline void NextPicture(uint32_t serial) { g_armsAloneFor.store(g_armsAlone.load(std::memory_order_relaxed) ? serial + 1u : 0u, std::memory_order_relaxed); }
// Whether his chest and legs are out of this draw of the picture: what of it is drawn then.
inline sceneneck::Kept BodyOut(uint32_t count, uint32_t start, int32_t base, uint32_t serial) {
    return g_armsAloneFor.load(std::memory_order_relaxed) == serial + 1u ? sceneneck::KeptOf(count, start, base) : sceneneck::Kept{};
}

}  // namespace sceneneckrun
