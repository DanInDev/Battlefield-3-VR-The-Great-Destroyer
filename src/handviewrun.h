#pragma once
// weapon.txt "handeyes" in the game: what skin.cpp calls of src/handview.h (which says what it's for), its word, its counts and its log lines. Every call
// here is a flag's read, or a few numbers under a lock of its own; nothing is read of the game's.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <windows.h>

#include "handview.h"
#include "log.h"
#include "overlay.h"
#include "views.h"
#include "weaponwords.h"

namespace handviewrun {

inline std::atomic<bool> g_on{handview::kOnByDefault};
inline std::atomic<bool> g_unsettled{true};  // handview::State's, for the uploads
inline std::atomic<bool> g_armed{true};      // a hand-over is watched or may begin with the picture being drawn: each draw looked at
inline std::atomic<bool> g_drawn{false};     // the picture being drawn has a draw of the hands, the arms or a gun
inline std::atomic<bool> g_uncounted{false}; // handview::Counting's: the hands drawn and no eye's picture counted
inline std::mutex g_mutex;                   // (those below)
inline handview::State g_state;
inline handview::Watch g_watch;
inline handview::Picture g_picture;
inline handview::Counting g_counting;
inline handview::Halves g_halves;
inline handview::OldLook g_oldLook;
inline bool g_matched = false, g_seen = false;

inline bool On() { return g_on.load(std::memory_order_relaxed); }
inline bool Unsettled() { return g_unsettled.load(std::memory_order_relaxed); }
// The eyes' pictures gone onto the window so far, as the eyes are told by them: as they are with the word at 0; with it -1 where none is ever counted.
inline int Counted(int pictures) { return On() ? handview::Telling(pictures, g_uncounted.load(std::memory_order_relaxed)) : pictures; }
inline int Pictures() { return Counted(views::RightEyeAtLeft() ? overlay::EyePicturesSoFar() : -1); }

// The word, from the whole of weapon.txt (skin.cpp's ReadWeaponSelection; "" with no file): no line, handview::kOnByDefault.
inline void ReadWords(const char* text) {
    int on = handview::kOnByDefault;
    if (const char* w = weaponwords::WordAt(text, "handeyes")) {
        on = 1;
        sscanf_s(w + 8, "%d", &on);
    }
    static int s_said = -1;
    g_on.store(on != 0, std::memory_order_relaxed);
    if (s_said == (on != 0))
        return;
    s_said = on != 0;
    Log("Hand-over: %s", on ? "the hands, the arms and the gun told their own eye from the first picture after a scene, a load or a seat (weapon.txt handeyes 1, the "
                              "default: handview.h)"
                            : "a hand's eye by the last view noted, as before (weapon.txt handeyes 0): up to 2 s of one eye's place for both after a scene or a load");
}

// ---- The arms' views (skin.cpp HandEyesView) ----
// The eye of a per-view upload by its place among the picture's views of the arms, for where the pictures aren't counted (handview::Halves); -1 for another.
inline int ByHalves(const float* f) {
    float view[12];
    if (!On() || !views::Active() || !handview::ReadView(f, view))
        return -1;
    std::lock_guard lock(g_mutex);
    return g_halves.Next();
}
// One found at the game's own field of view. kept: its size was looked at without the word; every: a picture every size is looked at in (handview::OldLook).
inline void NoteMatched(bool kept, bool every) {
    std::lock_guard lock(g_mutex);
    g_matched = true;
    ++g_picture.matched;
    g_picture.missed += g_oldLook.Missed(kept, every);
}
inline void NoteSeen() {
    std::lock_guard lock(g_mutex);
    g_seen = true;
}
// One noted at another field of view: widened from this scale, or (0) the picture's already.
inline void NoteOther(float from) {
    std::lock_guard lock(g_mutex);
    handview::Picture& p = g_picture;
    if (!(from > 0.0f)) {
        ++p.wide;
        return;
    }
    p.from[0] = p.widened ? std::min(p.from[0], from) : from;
    p.from[1] = p.widened ? std::max(p.from[1], from) : from;
    ++p.widened;
}

// ---- The draws (skin.cpp NoteHandDraw) ----
inline bool WantsDraw() { return g_armed.load(std::memory_order_relaxed) || !g_drawn.load(std::memory_order_relaxed); }
// One of the hands', the arms' or a gun's: told this eye; at: the hand as it was placed (its pose in the arms' space) or null; view: the view it's really
// drawn with (handview::ReadView), or null; by: the eye of the view it was placed by; own: that was the one it's drawn with, read so; narrow: that view not
// as wide as the picture (handview::Narrow).
inline void NoteDraw(int told, const float* at, const float* view, const float* by, bool own, bool narrow) {
    g_drawn.store(true, std::memory_order_relaxed);
    if (!g_armed.load(std::memory_order_relaxed))
        return;
    if (!views::RightEyeAtLeft())
        return;
    const int eye = handview::EyeNow(Pictures());
    std::lock_guard lock(g_mutex);
    handview::Picture& p = g_picture;
    if (eye < 0) {
        ++p.noEye;
        return;
    }
    ++p.draws[eye][told == 0 || told == 1 ? told + 1 : 0];
    p.ownRead += own;
    p.unread += !view;
    if (narrow)
        ++(Unsettled() ? p.narrow : p.zoom);
    if (view) {
        const float d[3] = {by[0] - view[3], by[1] - view[7], by[2] - view[11]};
        p.place = std::max(p.place, std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
    }
    if (!at || !view || p.have[eye])
        return;
    const float hand[3] = {at[3], at[7], at[11]};
    handview::SeenBy(view, hand, p.hand[eye]);
    p.have[eye] = true;
}

// ---- Once a picture, as it ends (skin::Update) ----
inline void OnFrame(bool scripted, bool seated) {
    const float eyes = views::RightEyeAtLeft() ? views::EyeOffset(1) - views::EyeOffset(0) : 0.0f;
    const bool drawn = g_drawn.exchange(false, std::memory_order_relaxed);
    handview::Sum sum;
    bool said = false, uncounted = false;
    {
        std::lock_guard lock(g_mutex);
        if (views::RightEyeAtLeft())
            handview::Step(g_counting, drawn, overlay::LastFramePictures());  // (the picture just ended: overlay::NewFrame came before)
        uncounted = g_counting.none;
        g_halves.End();
        handview::Step(g_state, scripted, seated, g_matched, g_seen);
        g_matched = g_seen = false;
        g_unsettled.store(g_state.unsettled, std::memory_order_relaxed);
        said = handview::Step(g_watch, g_picture, drawn, scripted, seated, eyes, static_cast<double>(GetTickCount64()), sum);
        g_picture = handview::Picture{};
        g_armed.store(g_watch.Armed(), std::memory_order_relaxed);
    }
    if (g_uncounted.exchange(uncounted, std::memory_order_relaxed) != uncounted) {
        static uint64_t s_at = 0;
        if (const uint64_t now = GetTickCount64(); !s_at || now - s_at > 10000) {
            s_at = now;
            Log("Hand-over: %s", uncounted ? "a picture with the hands in it and no eye's picture counted onto the window: with handeyes 1 their eyes told by halves, the "
                                             "picture's first half of the arms' views the left's, till one is counted again"
                                           : "the eyes' pictures counted again: the hands' eyes told by them");
        }
    }
    if (!said)
        return;
    char text[1600];
    handview::Say(sum, On(), text, sizeof(text));
    Log("%s", text);
}

}  // namespace handviewrun
