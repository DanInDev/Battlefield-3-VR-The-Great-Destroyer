#pragma once
// Night Shift's sniper zoom (docs/research/night-shift.md; weapon.txt "snipezoom", on by default: nightwords.h). The overwatch's first signal, the infrared one, comes
// only once the game itself has its M40A5 zoomed (its own aim down the sight, the right mouse button) within a few degrees of it, and with free hands
// the left trigger no longer presses that button: the level stood still there. So with this gun, and no other, the game's zoom is pressed:
//   - the mod not holding it as one of its own guns (as of today: drawn by the game, in the game's own arms): by the trigger of the hand that doesn't
//     fire, held as long as the trigger is;
//   - the mod holding it (its own row, m40a5rows.h): an eye at the scope's eyepiece is all the player does, the scope showing its own picture; the game's
//     zoom, which takes the gun and both hands off the picture, isn't pressed but for the signal's sake as a last resort (signalscope.h).
// Let go for a reload (the game never starts one zoomed: its data's HoldOffReloadUntilZoomRelease; the bolt works zoomed), in scripted scenes and
// quick-time moments, in a seat, and in the pause menu.
// Pure but for the last part (the eyes' note from hands.cpp's thread and the word's flag, atomics), no game calls: tools/snipezoomtest.cpp and
// tools/inputrulestest.cpp run it. input.cpp's SnipeZoomWanted fills In, once a frame, and presses.

#include <atomic>
#include <cstdint>

#include "scopeease.h"

namespace snipezoom {

inline constexpr const char* kGun = "M40A5";      // its slot's name (recoilguns.h)
inline constexpr uint32_t kBody = 14127;          // its body's colour draw: a held gun's id (recoilrun::In's id)
inline constexpr float kEyepiece[3] = {0.0f, 0.1035f, 0.3983f};  // its night scope's back lens on its frame, from the game's files (z to the muzzle)

// ---- An eye at the eyepiece ----
// p: an eye in the gun's model space. Behind the lens, near the scope's line; taken from 3 cm off the line and 15 cm behind the lens, let go of past 4.5
// and 20 (so the zoom doesn't chatter at the edge); as far as 2 cm past the lens (an eye pressed to it).
inline bool AtGlass(const float p[3], bool was) {
    const float x = p[0] - kEyepiece[0], y = p[1] - kEyepiece[1], behind = kEyepiece[2] - p[2];
    const float off = was ? 0.045f : 0.03f, back = was ? 0.20f : 0.15f;
    return behind >= -0.02f && behind <= back && x * x + y * y <= off * off;  // (a NaN: no)
}
// With the scope made easy (scopeease.h, weapon.txt "scopeease") its cross is seen from further off, so that far counts as at it: 5.5 cm off the line and
// 28 behind the lens, let go of past 6.5 and 32.
inline bool AtEasyGlass(const float p[3], bool was) {
    const float x = p[0] - kEyepiece[0], y = p[1] - kEyepiece[1], behind = kEyepiece[2] - p[2];
    const float off = was ? 0.065f : 0.055f, back = was ? 0.32f : 0.28f;
    return behind >= -0.02f && behind <= back && x * x + y * y <= off * off;
}

// ---- What's asked and what's in the way ----
struct In {
    bool on = true;        // the word
    bool gun = false;      // the gun in hand (the game's current weapon) is the M40A5
    bool held = false;     // the mod holds it as one of its own
    bool eye = false;      // ... and the signal wants the game's zoom (signalscope::Frame, an eye at the eyepiece: AtGlass)
    bool pull = false;     // the other hand's trigger pulled
    bool busy = false;     // ... for something else (a grenade's ring, its throw), or the gun put away
    bool reload = false;   // a reload asked for or under way (Reload below)
    bool scene = false;    // a scripted scene, a quick-time moment, a fight
    bool seat = false;     // in a vehicle's or a gun's seat
    bool menu = false;     // the pause menu
};
enum class Why { kZoom, kOff, kNotThisGun, kNotAsked, kMenu, kScene, kSeat, kReload, kBusy };
inline const char* Name(Why w) {
    switch (w) {
        case Why::kZoom: return "zoomed";
        case Why::kOff: return "weapon.txt snipezoom 0";
        case Why::kNotThisGun: return "another gun in hand";
        case Why::kNotAsked: return "the trigger let go, or the eye off the scope";
        case Why::kMenu: return "the pause menu";
        case Why::kScene: return "a scripted moment";
        case Why::kSeat: return "in a seat";
        case Why::kReload: return "a reload (the game starts none zoomed)";
        case Why::kBusy: return "the hand has something else, or the gun is put away";
    }
    return "";
}
inline Why Decide(const In& in) {
    if (!in.on)
        return Why::kOff;
    if (!in.gun)
        return Why::kNotThisGun;
    if (!(in.held ? in.eye : in.pull))
        return Why::kNotAsked;
    return in.menu ? Why::kMenu : in.scene ? Why::kScene : in.seat ? Why::kSeat : in.busy ? Why::kBusy : in.reload ? Why::kReload : Why::kZoom;
}

// ---- A reload ----
// Kept unzoomed from the reload's asking (X or R down) till its rounds are in and 0.3 s more, at most as long as the game's longest (4.6 s; a full
// magazine asks for none), and as long from the magazine shot empty (the game reloads it by itself). loaded, full: the rounds in it and as many as it
// takes (loaded under 0: not read).
struct Reload {
    int before = -1;                    // the rounds as the reload began
    int last = -1;                      // ... as last read
    bool wasAsked = false;
    unsigned long long until = 0;       // ms
};
inline constexpr unsigned long long kReloadMs = 4600, kAfterMs = 300, kEmptyMs = 6000;
inline bool Reloading(Reload& r, bool asked, int loaded, int full, unsigned long long now) {
    const bool begins = asked && !r.wasAsked && (loaded < 0 || loaded < full);
    const bool dry = loaded == 0 && r.last > 0;
    r.wasAsked = asked;
    if (begins || dry)
        r.before = loaded, r.until = now + (dry ? kEmptyMs : kReloadMs);
    else if (now < r.until && loaded >= 0 && r.before >= 0 && loaded > r.before)
        r.until = now + kAfterMs < r.until ? now + kAfterMs : r.until, r.before = loaded;  // (each more round in, 0.3 s from it)
    if (loaded >= 0)
        r.last = loaded;
    return now < r.until;
}

// ---- The pause menu ----
// Nothing reads the game's menu: the mod's own Escape opens it (B held). From that Escape the zoom waits for a new asking (the trigger let go and pulled
// again, the eye off the scope and back), so it never goes down in the menu by itself.
struct Menu {
    bool was = false, waits = false;
};
inline bool InMenu(Menu& m, bool escape, bool asked) {
    if (escape && !m.was)
        m.waits = true;
    else if (!asked && !escape)
        m.waits = false;
    m.was = escape;
    return m.waits || escape;
}

// ---- The word, and the eyes as hands.cpp has them ----
inline std::atomic<bool> g_on{true};
inline std::atomic<bool> g_test{false};              // weapon.txt "snipezoom 2": a test, the eye taken as at the eyepiece while a hand holds it
inline std::atomic<unsigned long long> g_heldAt{0};  // when the mod last had this gun in a hand (ms), 0 never
inline std::atomic<bool> g_eye{false};               // ... with an eye at its eyepiece
inline bool On() { return g_on.load(std::memory_order_relaxed); }
// Each frame, the gun the hands hold (id: its body; eyes: both, in its model space; held: by a hand).
inline void NoteEyes(uint32_t id, bool held, const float eyes[2][3], unsigned long long now) {
    if (id != kBody)
        return;
    const bool was = g_eye.load(std::memory_order_relaxed);
    const bool easy = scopeease::On() && (AtEasyGlass(eyes[0], was) || AtEasyGlass(eyes[1], was));
    g_eye.store(held && (g_test.load(std::memory_order_relaxed) || easy || AtGlass(eyes[0], was) || AtGlass(eyes[1], was)), std::memory_order_relaxed);
    g_heldAt.store(now, std::memory_order_relaxed);
}
inline bool HeldNow(unsigned long long now) {
    const unsigned long long at = g_heldAt.load(std::memory_order_relaxed);
    return at && now - at <= 200;
}

}  // namespace snipezoom
