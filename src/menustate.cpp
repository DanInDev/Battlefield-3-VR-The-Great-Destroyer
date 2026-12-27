// Whether a menu of the game's is up, looked at once a frame (menustate.h has the rule and where the game's own word for it is).

#include "menustate.h"

#include "aim.h"
#include "camera.h"
#include "filmrun.h"
#include "god.h"
#include "ground.h"
#include "input.h"
#include "log.h"
#include "overlay.h"
#include "skin.h"
#include "views.h"
#include "window.h"

namespace {

std::atomic<bool> g_on{true};
menustate::State g_state;         // the render thread's
uintptr_t g_device = 0;           // the game's mouse device, its window at +5Ch checked
unsigned long long g_askedAt = 0; // when the window was last asked for it
bool g_said = false;
std::atomic<bool> g_escapeSent{false};

bool Byte(uintptr_t at, uint8_t& out) {
    __try {
        out = *reinterpret_cast<const volatile uint8_t*>(at);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// The game's word: the pointer is the interface's (1) or the look's (0). Asked of the window once a second, the byte read every frame.
bool Word(bool& word, unsigned long long now) {
    if (!g_askedAt || now - g_askedAt >= 1000 || !g_device) {
        if (g_askedAt && now - g_askedAt < 100)
            return false;
        g_askedAt = now;
        const HWND w = window::Game();
        const uintptr_t device =
            w && GetClassLongW(w, GCL_CBWNDEXTRA) >= 4 ? static_cast<uintptr_t>(static_cast<uint32_t>(GetWindowLongW(w, 0))) : 0;
        uint32_t its = 0;
        const bool good = device && camera::SafeRead(device + menustate::kDeviceWindow, &its, sizeof(its)) && its == static_cast<uint32_t>(reinterpret_cast<uintptr_t>(w));
        if (good && !g_said) {
            g_said = true;
            Log("Menu: the game's mouse device read at %08X (its window its own): the word that says the pointer is a menu's at +%02X", static_cast<unsigned>(device),
                menustate::kDevicePointer);
        }
        g_device = good ? device : 0;
    }
    uint8_t value = 0;
    if (!g_device || !Byte(g_device + menustate::kDevicePointer, value) || value > 1)
        return false;
    word = value != 0;
    return true;
}

}  // namespace

namespace menustate {

void Look(bool busy) {
    In in;
    in.nowMs = GetTickCount64();
    in.on = g_on.load(std::memory_order_relaxed);
    if (in.on) {
        in.wordRead = Word(in.word, in.nowMs);
        in.soldier = god::PlayerClientSoldier() != 0;
        in.pictures = views::RightEyeAtLeft() ? overlay::LastFramePictures() : -1;
        overlay::WatchBlur(true);  // (each frame: gearsounds.cpp turns it off with its own words)
        in.blurred = overlay::LastFrameBlurred();
        in.still = skin::GamePaused();
        in.moving = skin::GunMoving();
        in.world = ground::LevelThere();
        // (Windows is asked, some 10 us for the two, only with something that hints at a menu: never in ordinary play. The mod's own Escape is told by NoteEscape; the
        // keyboard's is looked for then: down now, or, the game's word at 1, pressed since the last look.)
        in.front = in.escape = false;
        if (in.word || in.blurred || !in.soldier || g_state.up) {
            DWORD pid = 0;
            GetWindowThreadProcessId(GetForegroundWindow(), &pid);
            in.front = pid == GetCurrentProcessId();
            const SHORT key = GetAsyncKeyState(VK_ESCAPE);
            in.escape = (key & 0x8000) != 0 || (in.word && (key & 1) != 0);
        }
        in.escape = g_escapeSent.exchange(false, std::memory_order_relaxed) || in.escape;
        // (A film by the game's own word, whatever the view and weapon.txt "filmscreen": asked likewise, never in ordinary play.)
        in.film = filmrun::Skippable() || ((in.word || in.blurred || !in.soldier || g_state.up) && filmrun::Read() == filmsign::Game::kPlays);
        in.busy = busy || (in.soldier && (input::OnFoot() == 0 || aim::Scripted()));
    }
    const Out out = Judge(g_state, in);
    g_upNow.store(g_state.up, std::memory_order_relaxed);
    g_pausedNow.store(g_state.paused, std::memory_order_relaxed);
    g_wordNow.store(in.wordRead && in.word, std::memory_order_relaxed);
    g_filmNow.store(in.film, std::memory_order_relaxed);
    g_lookedAt.store(in.nowMs, std::memory_order_relaxed);
    const char* const word = !in.wordRead ? "not read" : in.word ? "1" : "0";
    if (out.changed && g_state.up)
        Log("Menu: a menu of the game's is up (%s), by %s: the game's word %s, both pictures blurred %s, the gun still %s, %d pictures, Escape %s",
            g_state.paused ? "the level paused behind it" : "no soldier: the main menu's pages or a death's", g_state.by == By::kWord ? "the game's own word" : "the other signs",
            word, in.blurred ? "yes" : "no", in.still ? "yes" : "no", in.pictures, g_state.escapeAt && in.nowMs - g_state.escapeAt < kEscapeMs ? "just pressed" : "not pressed");
    else if (out.changed)
        Log("Menu: no menu now (the game's word %s, %s, %d pictures, its world %s%s)", word, !in.front ? "another window in front" : in.soldier ? "in the level" : "no soldier", in.pictures,
            in.world < 0 ? "not known" : in.world ? "there" : "gone: a load", in.film ? ", a film plays" : "");
    if (out.odd)
        Log("Menu: the game's word says the pointer is a menu's (1) while the level runs on: not taken as a menu, nor believed over a level till it has been 0 (said once)");
    if (out.runs)
        Log("Menu: the level runs on behind the menu (the gun moving %.0f s, no blur) though the game's word is still 1: no menu, and the word not believed over a level till it has "
            "been 0",
            kRunsMs / 1000.0);
    if (out.against)
        Log("Menu: a pause menu by every sign but the game's word (0): taken as one (said once)");
}

void NoteEscape() {
    g_escapeSent.store(true, std::memory_order_relaxed);
}

bool On() {
    return g_on.load(std::memory_order_relaxed);
}

void SetOn(bool on) {
    if (g_on.exchange(on) != on)
        Log("Menu: the game's menus %s", on ? "told (weapon.txt menustate 1, the default)" : "not told (weapon.txt menustate 0): the sticks and the buttons as in play in them");
}

}  // namespace menustate
