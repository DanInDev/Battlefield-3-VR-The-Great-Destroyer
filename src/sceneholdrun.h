#pragma once
// weapon.txt "scenehold" in the game: src/scenehold.h's word, what it's told of a scene's draws, and its log line. Called by hangarmsrun.h alone.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>

#include "log.h"
#include "scenehold.h"
#include "weaponwords.h"

namespace sceneholdrun {

inline std::atomic<int> g_mode{scenehold::kOnByDefault ? 1 : 0};
inline std::atomic<const char*> g_thing{nullptr};  // one of kThings his in this picture: what
inline std::atomic<bool> g_held{false};            // ... one that's his by its place: at his palm in this camera's run (the toy; weapon.txt "scenefocus" too)

inline bool On() { return g_mode.load(std::memory_order_relaxed) != 0; }

// ---- Where a thing drawn is, beside his palms ----
// His palms in the last picture and the camera of the one that's drawn: written between two pictures, read by its draws.
struct Seen {
    scenehold::Palms palms;
    float eye[3] = {};
    bool known = false;
};
inline Seen g_seen[2];
inline std::atomic<int> g_seenNow{0};
inline std::mutex g_mutex;  // those below
inline scenehold::Riders g_riders;
struct Told {  // of one that's his by its place, in this scene
    const char* what = nullptr;
    int draws = 0, instanced = 0, placed = 0, asked = 0;
    float least = scenehold::kFar;
    unsigned long long askedAt = 0;
    bool said = false;
};
inline Told g_told;

// From the whole of weapon.txt (null: no file): its line blanked, so no other word sees it.
inline void ReadWord(char* text) {
    int mode = scenehold::kOnByDefault ? 1 : 0;
    constexpr char kWord[] = "scenehold";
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
    Log("Scene hold: %s", mode == 2 ? "in a scripted moment his arms stay while anything rides with a palm, a hand is closed or on its way, off the flat game's screen too (weapon.txt scenehold 2)"
                          : mode    ? "in a scripted moment his arms stay while they hold a thing, a hand is closed or on its way, off the flat game's screen too (weapon.txt scenehold 1, the "
                               "default: scenehold.h)"
                             : "in a scripted moment his arms are left out off the flat game's screen whatever they do, as before 2026-12-23 (weapon.txt scenehold 0)");
}

// A draw of a scripted camera's picture that isn't his own body's: whether it's a thing he holds in a scene. rows: its own placement in the world as the mod's copy has it
// (null: none), bound(): whether that copy is this draw's; ask(rows): its placement from the card, which waits for it: four times a scene at the most, only for a thing
// that's his by its place and has none here. now: milliseconds.
template <class Bound, class Ask>
bool NoteDraw(uint32_t count, uint32_t start, const float* rows, bool instanced, unsigned long long now, Bound&& bound, Ask&& ask) {
    const scenehold::Thing* const t = scenehold::ThingOf(count, start);
    if (!t && !On())
        return false;
    if (!t || t->byPlace) {
        const Seen& s = g_seen[g_seenNow.load(std::memory_order_acquire)];
        const auto from = [&](const float* m, float* at) {
            for (int i = 0; i < 3; ++i)
                at[i] = m[i * 4 + 3] - s.eye[i];
            return scenehold::FromPalm(s.palms, at);
        };
        float at[3], off = s.known && rows && scenehold::Placement(rows) ? from(rows, at) : scenehold::kFar;
        if (!t) {
            if (off < scenehold::kRideWithin && bound()) {
                std::lock_guard lock(g_mutex);
                g_riders.Note(count, start, s.palms, at);
            }
            return false;
        }
        if (off < scenehold::kFar && !bound())
            off = scenehold::kFar;
        std::lock_guard lock(g_mutex);
        Told& o = g_told;
        o.what = t->what, ++o.draws, o.instanced += instanced;
        constexpr unsigned long long kWaits[] = {0, 500, 2000, 6000};
        // (Its own constants say another place: the card once, in case what's kept is another draw's.)
        if ((off >= scenehold::kFar || (off >= scenehold::kHeldWithin && !o.asked)) && s.known && !g_held.load(std::memory_order_relaxed) && o.asked < 4 && now - o.askedAt >= kWaits[o.asked]) {
            float m[12];
            ++o.asked, o.askedAt = now;
            if (ask(m) && scenehold::Placement(m))
                off = std::min(off, from(m, at));
        }
        o.placed += off < scenehold::kFar;
        o.least = std::min(o.least, off);
        if (off < scenehold::kHeldWithin)
            g_held.store(true, std::memory_order_relaxed);
        if (!g_held.load(std::memory_order_relaxed))
            return false;
        if (!o.said)
            Log("Scene hold: %s %.0f cm from his palm, drawn by %s, its place %s: his (scenehold %d)", t->what, off * 100.0f, instanced ? "DrawIndexedInstanced" : "DrawIndexed",
                o.asked ? "asked of the card" : "from its own constants", g_mode.load(std::memory_order_relaxed));
        o.said = true;
    }
    if (!On())
        return false;
    g_thing.store(t->what, std::memory_order_relaxed);
    return true;
}

// Between two pictures: his palms in the one just drawn, by its camera (the arms' space; null: not known); eye: the next one's camera in the world (null: not known).
// run: pictures from this scripted camera, whatever any word says.
inline void NotePalms(int run, const hangarms::Hands& hands, const double* camera, const float* eye) {
    const int next = 1 - g_seenNow.load(std::memory_order_relaxed);
    Seen& s = g_seen[next];
    s = Seen{};
    if (run > 0 && camera && eye) {
        s.palms = scenehold::PalmsOf(hands, camera);
        std::copy(eye, eye + 3, s.eye);
        s.known = s.palms.have[0] || s.palms.have[1];
    }
    g_seenNow.store(next, std::memory_order_release);
    if (run > 1)
        return;
    g_held.store(false, std::memory_order_relaxed);  // (another camera's, or none)
    std::lock_guard lock(g_mutex);
    if (g_told.draws && !g_told.said)
        Log("Scene hold: %s drawn %d times (%d by DrawIndexedInstanced) and not his: %s%.0f cm from his palm at the nearest, %.0f asked (its place read %d times)", g_told.what, g_told.draws,
            g_told.instanced, g_told.placed ? "" : "its place not read, ", g_told.least * 100.0f, scenehold::kHeldWithin * 100.0f, g_told.placed);
    g_told = Told{};
}

// Once a picture (hangarmsrun::Step, before the arms are judged): whether his arms are busy. off: they're past the flat game's screen in it; dt: seconds since the last;
// held: a thing in his hands.
inline bool Step(int run, const hangarms::Hands& hands, const scenehold::Collars& collars, bool off, float dt, bool& held) {
    static scenehold::State s_state;
    static struct Said {
        int pictures = 0, off = 0, kept = 0, closed = 0, moving = 0, thing = 0;
        const char* what = nullptr;
        float least = 9.0f;
    } s_run;
    const char* const what = g_thing.exchange(nullptr, std::memory_order_relaxed);
    const bool on = On();
    static struct Rode {
        uint32_t count, start;
        int hand;
        float from;
    } s_rode[4];
    static int s_rodes = 0;
    bool rides = false;
    {
        std::lock_guard lock(g_mutex);
        if (run <= 1 || !on)
            g_riders = scenehold::Riders{};
        else if (g_riders.Step())
            for (const scenehold::Rider& r : g_riders.r) {
                if (!r.rides)
                    continue;
                rides = true;
                bool known = s_rodes == 4;
                for (int i = 0; i < s_rodes; ++i)
                    known = known || (s_rode[i].count == r.count && s_rode[i].start == r.start);
                if (!known)
                    s_rode[s_rodes++] = {r.count, r.start, r.hand, r.from};
            }
    }
    held = what != nullptr || (rides && g_mode.load(std::memory_order_relaxed) == 2);
    const scenehold::Busy b = scenehold::Step(s_state, on ? run : 0, hands, collars, held, dt);
    if (run > 0 && on) {
        ++s_run.pictures;
        if (what)
            s_run.what = what;
        if (off)
            ++s_run.off, s_run.kept += b.Any(), s_run.closed += b.closed, s_run.moving += b.moving, s_run.thing += b.thing, s_run.least = std::min(s_run.least, b.grip);
        return b.Any();
    }
    for (int i = 0; i < s_rodes; ++i)
        Log("Scene hold: a thing rode with his %s palm: %u indices from %u, its middle %.0f cm from it%s", s_rode[i].hand ? "left" : "right", s_rode[i].count, s_rode[i].start,
            s_rode[i].from * 100.0f, g_mode.load(std::memory_order_relaxed) == 2 ? ": held" : " (scenehold 2: held as well)");
    s_rodes = 0;
    if (s_run.off >= 30)
        Log("Scene hold: off the flat game's screen in %d of the scene's %d pictures, at work in %d of those (a hand closed in %d, on its way in %d, %s in %d): not left out for the "
            "screen in them; the most closed hand %.1f cm from its fingertips to its palm (scenehold 1)",
            s_run.off, s_run.pictures, s_run.kept, s_run.closed, s_run.moving, s_run.what ? s_run.what : "no known thing in his hands", s_run.thing, s_run.least < 9.0f ? s_run.least * 100.0f : 0.0f);
    s_run = Said{};
    return false;
}

}  // namespace sceneholdrun
