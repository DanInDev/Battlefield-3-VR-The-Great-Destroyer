#pragma once
// The game's menus from the controllers: the main menu's pages, REPLAY MISSIONS and its difficulty, the pause menu, OPTIONS with its lists and sliders, the
// "are you sure" boxes, a death's screen. The owner, 2026-12-03, on the Quest Pro: "I couldn't select a mission with the quest controllers"; 2026-12-22: B
// held "is to open the actual game settings, right? Like in case somebody wanted to exit to the main menu or reload a checkpoint or restart the entire
// chapter mission". Nothing of the mod's chose a row before: B held opens and closes the pause menu (pausemenu.h), a row was the mouse's or the keyboard's.
//
// While a menu is up (menustate.h) and has been for kSettleMs:
//   either stick past kPush taps the arrow key of its way (its larger axis), again after kRepeatAfter and then every kRepeatEvery while it's held that way (a
//     slider runs on), back under kBack before another way;
//   the right A taps Enter as it goes down; the right stick's quick click does as it's let go (held longer it is the recenter's, as ever);
//   B tapped is Escape: a level back (at the pause menu's first page, back to the game). B held 1.5 s is pausemenu.h's, as ever.
// Trackpads instead of sticks: the right one clicked at its edge is the arrow, in its middle the click; the left one is no arrow (a thumb rests on it). A
// controller with no A or B (the Vive wands, Windows Mixed Reality's): the click picks, and the use button (their right or left menu button) is B's tap.
// One key at a time, a press meanwhile waits for the let-go. What was held as the menu came up does nothing in it till it's let go or back in the middle.
// The trigger isn't here: it is the mouse's left button in a menu, as in play.
//
// Gates: play's side of the same rule. While a menu is up no button and no stick reaches play, and what is held as it goes does nothing in play till it's let
// go: the A, B or trigger that closed it fires no shot, takes out no magazine, and the stick turns nobody. Grips: what the hands held as the menu came up
// they hold on, however the grips are let go or squeezed in it, and a moment after it (kGripMs), till the player's hand agrees again. An empty hand squeezed
// in it takes nothing after it either till it has opened, however long that is.
//
// weapon.txt "menubuttons 0": off, all as before. Header only, no game memory, no Windows calls: tools/menunavtest.cpp runs it.

#include <cmath>
#include <cstdint>

namespace menunav {

constexpr uint8_t kScanEnter = 0x1C, kScanEscape = 0x01;                                  // DirectInput codes: Enter, Escape,
constexpr uint8_t kScanUp = 0xC8, kScanDown = 0xD0, kScanLeft = 0xCB, kScanRight = 0xCD;  // the arrows (extended keys)
constexpr unsigned long long kTapMs = 100;     // a key held this long (the game reads its keys once a frame of its own: pausemenu.h's tap)
constexpr unsigned long long kSettleMs = 250;  // a menu up this long before anything goes to it
constexpr float kPush = 0.7f;                  // the stick this far steps once
constexpr float kBack = 0.35f;                 // ... and back under this before another way
constexpr unsigned long long kRepeatAfter = 500, kRepeatEvery = 250;  // held that way: a step again after this, then every this
constexpr unsigned long long kQuickMs = 500;   // B or the click let go within this: a tap
constexpr float kRest = 0.3f;                  // a stick held as the menu goes is play's again once back under this
constexpr unsigned long long kGripMs = 2000;   // the grips as they were for this long after the menu
constexpr float kClosed = 0.5f, kOpen = 0.3f;  // a grip squeezed over the one, let go under the other
constexpr float kPulled = 0.3f;                // a trigger over this as the menu goes waits for its let-go

enum Way : int { kNone = 0, kUp, kDown, kLeft, kRight, kBlocked };
enum class From : uint8_t { kNothing, kA, kClick, kB, kRightStick, kLeftStick };

struct In {
    unsigned long long nowMs = 0;
    bool menu = false;            // a menu up now
    bool a = false;               // the right A as read
    bool click = false;           // the right stick's click (a trackpad's: in its middle)
    bool b = false;               // B as read (a controller without one: its use button)
    bool modifier = false;        // a Ctrl, Alt or Windows key down: no Escape (pausemenu.h's Modifier)
    float x = 0.0f, y = 0.0f;     // the right stick (x right, y up)
    float lx = 0.0f, ly = 0.0f;   // the left one (0 for a trackpad)
};

// A button that taps as it's let go.
struct Tap {
    bool was = false, armed = false;
    unsigned long long since = 0;
};
struct Stick {
    int way = kNone;  // the way held now (kBlocked: pushed from before, nothing till it's back)
    unsigned long long nextStep = 0;
};

struct State {
    bool menuWas = false;
    unsigned long long menuSince = 0;
    bool aWas = false, aArmed = false;  // A up since the menu came up: a press now is the menu's
    Tap click, b;
    Stick sticks[2];                    // the right, the left
    uint8_t key = 0;                    // a key down by this now (0: none)
    unsigned long long keyUntil = 0;
    uint8_t owed = 0;                   // pressed while another tap was down: at its let-go (Enter and Escape before an arrow)
    From owedFrom = From::kNothing;
};

struct Out {
    uint8_t release = 0;  // a key up now (sent first)
    uint8_t press = 0;    // a key down now
    From from = From::kNothing;
};

inline uint8_t KeyOf(int way) {
    return way == kUp ? kScanUp : way == kDown ? kScanDown : way == kLeft ? kScanLeft : way == kRight ? kScanRight : 0;
}
inline const char* KeyWord(uint8_t key) {
    return key == kScanEnter ? "Enter" : key == kScanEscape ? "Escape" : key == kScanUp ? "up" : key == kScanDown ? "down" : key == kScanLeft ? "left"
           : key == kScanRight ? "right" : "nothing";
}
inline const char* FromWord(From f) {
    return f == From::kA ? "A" : f == From::kClick ? "the right stick's click" : f == From::kB ? "B tapped" : f == From::kRightStick ? "the right stick"
           : f == From::kLeftStick ? "the left stick" : "nothing";
}

// The stick's way past kPush (the larger axis), kNone under kBack, -1 between the two (as it was).
inline int WayOf(float x, float y) {
    const float ax = std::fabs(x), ay = std::fabs(y);
    if (!std::isfinite(ax) || !std::isfinite(ay))
        return kNone;
    const float most = ax > ay ? ax : ay;
    if (most < kBack)
        return kNone;
    if (most < kPush)
        return -1;
    return ay >= ax ? (y > 0.0f ? kUp : kDown) : (x > 0.0f ? kRight : kLeft);
}

// One stick's step this frame: the arrow it asks for (0 none).
inline uint8_t StepStick(Stick& s, float x, float y, unsigned long long now, bool settled) {
    const int w = WayOf(x, y);
    if (w == kNone) {
        s.way = kNone;
        return 0;
    }
    if (w < 0)
        return 0;
    if (s.way == kNone) {
        s.way = settled ? w : static_cast<int>(kBlocked);
        s.nextStep = now + kRepeatAfter;
        return settled ? KeyOf(w) : 0;
    }
    if (s.way != w || now < s.nextStep)
        return 0;
    s.nextStep += kRepeatEvery;  // (on the beat from the first step, not the frame's: no drift)
    if (s.nextStep <= now)
        s.nextStep = now + kRepeatEvery;  // (after a stall: no catching up)
    return KeyOf(w);
}

// True as a press of the menu's own is let go in time.
inline bool StepTap(Tap& t, bool down, unsigned long long now, bool settled) {
    bool tapped = false;
    if (down && !t.was) {
        t.armed = settled;
        t.since = now;
    } else if (!down && t.was) {
        tapped = t.armed && now - t.since < kQuickMs;
        t.armed = false;
    }
    t.was = down;
    return tapped;
}

inline Out Step(State& s, const In& in) {
    Out o;
    // The key down let go once its time is up, or at once as the menu goes.
    if (s.key && (in.nowMs >= s.keyUntil || !in.menu)) {
        o.release = s.key;
        s.key = 0;
    }
    if (!in.menu) {
        if (s.menuWas)
            s = State{};
        return o;
    }
    if (!s.menuWas) {
        s = State{};
        s.menuWas = true;
        s.menuSince = in.nowMs;
        s.aWas = in.a;
        s.click.was = in.click;
        s.b.was = in.b;
        s.sticks[0].way = WayOf(in.x, in.y) == kNone ? kNone : kBlocked;
        s.sticks[1].way = WayOf(in.lx, in.ly) == kNone ? kNone : kBlocked;
    }
    const bool settled = in.nowMs - s.menuSince >= kSettleMs;
    const uint8_t arrow = StepStick(s.sticks[0], in.x, in.y, in.nowMs, settled), left = StepStick(s.sticks[1], in.lx, in.ly, in.nowMs, settled);
    const bool picked = in.a && !s.aWas && settled;
    s.aWas = in.a;
    const bool clicked = StepTap(s.click, in.click, in.nowMs, settled), back = StepTap(s.b, in.b, in.nowMs, settled);
    const auto owe = [&s](uint8_t key, From from) {
        s.owed = key;
        s.owedFrom = from;
    };
    const bool big = s.owed == kScanEnter || s.owed == kScanEscape;
    if (picked || clicked)
        owe(kScanEnter, picked ? From::kA : From::kClick);
    else if (back && !in.modifier)
        owe(kScanEscape, From::kB);
    else if ((arrow || left) && !big)
        owe(arrow ? arrow : left, arrow ? From::kRightStick : From::kLeftStick);
    // One key at a time, never pressed in the frame the same key was let go (the game would see it held on).
    if (!s.key && s.owed && s.owed != o.release) {
        o.press = s.key = s.owed;
        o.from = s.owedFrom;
        s.keyUntil = in.nowMs + kTapMs;
        owe(0, From::kNothing);
    }
    return o;
}

// Everything let go (input.cpp's ReleaseAll): the key that was down, its release owed now (0 none).
inline uint8_t LetGo(State& s) {
    const uint8_t key = s.key;
    s = State{};
    return key;
}

// ---- Play's side ----
// The buttons and sticks by their own handles; the same one asked again in a frame gives the same.
struct Gates {
    static constexpr int kMost = 24;
    unsigned long long who[kMost] = {};
    bool wait[kMost] = {};
    int count = 0;

    bool* Of(unsigned long long id) {
        for (int i = 0; i < count; ++i)
            if (who[i] == id)
                return &wait[i];
        if (count >= kMost)
            return nullptr;
        who[count] = id;
        return &wait[count++];
    }
    // The button as play has it. through: a menu's own too (a trigger, the mouse's click there), but still waited for once the menu goes.
    bool Pass(unsigned long long id, bool menu, bool down, bool through = false) {
        bool* const w = Of(id);
        if (!w)
            return down && (!menu || through);
        if (menu) {
            *w = down;
            return down && through;
        }
        if (!down)
            *w = false;
        return down && !*w;
    }
    bool PassStick(unsigned long long id, bool menu, float x, float y) {
        const float most = std::fabs(x) > std::fabs(y) ? std::fabs(x) : std::fabs(y);
        bool* const w = Of(id);
        if (!w)
            return !menu;
        if (menu) {
            *w = most >= kRest;
            return false;
        }
        if (most < kRest)
            *w = false;
        return !*w;
    }
};

struct Grip {
    bool paused = false;            // held as it was now
    bool was = false;               // ... closed
    float value = 0.0f;             // ... at this
    unsigned long long until = 0;   // after the menu, a closed one: till then, or till the player's hand agrees (0: the menu's up)
};
// The grip as the hands have it. paused: the pause menu's up (the level behind it); read: the controller's read this frame.
inline float StepGrip(Grip& g, bool paused, bool read, float value, unsigned long long now) {
    if (!read)
        return value;
    if (paused) {
        if (!g.paused) {
            g.paused = true;
            g.was = value > kClosed;
            g.value = value;
        }
        g.until = 0;
        return g.value;
    }
    if (!g.paused)
        return value;
    if (!g.until)
        g.until = now + kGripMs;
    if (g.was ? value > kClosed || now >= g.until : value < kOpen)
        g.paused = false;
    return g.paused ? g.value : value;
}

}  // namespace menunav
