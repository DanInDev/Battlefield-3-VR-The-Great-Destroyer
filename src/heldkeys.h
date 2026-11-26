#pragma once
// The record of which keys the mod has down for the game. Windows keeps an injected key down after the process that sent it is gone (the desktop then
// works as if it were held: Left Ctrl down turns every click a Ctrl click), so what the mod holds is let go as the game goes: input.cpp's LetGoAtExit
// at bf3's own exit (dllmain.cpp's DLL_PROCESS_DETACH) and at a crash, before it's handed on (dllmain.cpp's crash filter: a crash's report and a kill
// run no DLL_PROCESS_DETACH). Before (the recheck of 76a4ba2, 2026-11-25): LetGoAtExit let go of the crouch mapping's Left Ctrl and the stick's X or
// Z alone, and only at a clean exit. A kill runs nothing of the mod's, nor does a crash that never reaches the crash filter (a fail-fast: the C
// runtime's own reports, a /GS check): the injector lets go of every one of the mod's keys as the game has them by default once bf3's process is gone
// (keybind.h's kKeys; it had ten of them), and of every key this record had down then, from its copy (Shared: a player's own keys, the extended ones).
//
// A release Windows refuses (a window of higher rights in front, Task Manager's, or the secure desktop, UAC's) leaves the key down in Windows' state,
// the mod's own press's, for every window: Left Ctrl so turns every click a Ctrl click till bf3's end, and the game, back in front, takes no X while
// it's down. It's owed, and sent again alone once a second (SendOwed: input.cpp's KeepKeysUp, Sync's first step each frame and LetGo's) whatever
// window is in front, while the mod doesn't hold that key again itself, till Windows takes it (the check of d4ec848, finding B: it was never sent
// again while bf3 ran, the mouse buttons' alone were).
//
// The keys are DirectInput key codes as keybind.h has them (the key the player has an action on: SendInput's scan code is the code's low 7 bits, an
// extended key, the arrows or the right Ctrl, has 0x80 set), so a player's own bindings are let go as they went down.
//
// Header only and free of Windows: tools/inputrulestest.cpp runs it.

#include <cstddef>
#include <cstdint>
#include <cwchar>

namespace heldkeys {

constexpr unsigned long long kAgainMs = 1000;  // an owed release sent again this long after Windows refused it

// input.cpp's SendKey notes each of its sends (every key-down and key-up of the mod's goes through it, whoever sends it: the buttons' mappings, the
// move keys, R, the picks, the grenade launcher's reload, the stick's stance, the quick-time keys), by the key that went. A send that went (SendInput
// took it) sets the key's state; one Windows refused (a window of higher rights or the secure desktop in front) leaves it as it was: a press refused
// isn't down, a release refused still is, and owed (SendOwed; let go again at the end too). Two of the mod's keys on one key share Windows' one state.
struct Down {
    bool key[256] = {};
    bool owed[256] = {};                     // its last release refused by Windows: still down, sent again alone (SendOwed)
    unsigned long long refusedAt[256] = {};  // ... when (ms): sent again from kAgainMs on
};
inline void Note(Down& d, unsigned dik, bool down, bool went, unsigned long long nowMs = 0) {
    if (dik == 0 || dik >= 256)
        return;
    if (went) {
        d.key[dik] = down;
        d.owed[dik] = false;
    } else if (!down && d.key[dik]) {
        d.owed[dik] = true;
        d.refusedAt[dik] = nowMs;
    }
}
// Each key down now, lowest first: f(dik) once for each. No buffer (a crash's filter may run on a stack nearly spent).
template <class F>
inline void ForEachDown(const Down& d, F f) {
    for (unsigned dik = 1; dik < 256; ++dik)
        if (d.key[dik])
            f(static_cast<uint8_t>(dik));
}

// The owed releases due now, once a frame: each owed key kAgainMs after Windows refused it (or the clock gone back), unless the mod holds that key again
// itself (holds(dik): one of its keys down on it by its own record, a press of its own after the refusal that Windows refused too; that key's own
// release comes then), sent alone by send(dik), true when Windows took it: the key up, nothing owed; refused again, owed kAgainMs more. Returns how
// many were sent (taken or not).
template <class Holds, class Send>
inline int SendOwed(Down& d, unsigned long long nowMs, Holds holds, Send send) {
    int sent = 0;
    for (unsigned dik = 1; dik < 256; ++dik) {
        if (!d.owed[dik])
            continue;
        const unsigned long long at = d.refusedAt[dik];
        if (nowMs >= at && nowMs - at < kAgainMs)
            continue;
        if (holds(static_cast<uint8_t>(dik)))
            continue;
        ++sent;
        if (send(static_cast<uint8_t>(dik))) {
            d.key[dik] = false;
            d.owed[dik] = false;
        } else {
            d.refusedAt[dik] = nowMs;
        }
    }
    return sent;
}

// The record's copy for the injector (injector\main.cpp), so a kill, or a crash that never reaches the crash filter, still has every key the mod held
// let go once bf3's process is gone, as it went down (a player's own key, an extended one), not the game's default keys alone (the check of d4ec848,
// finding C): a page the injector makes before it loads the mod, named for bf3's process (SharedName), which input.cpp writes each key's state into as
// it notes its own (a byte a key, 1 down; its magic the injector's, set as it makes it). The injector keeps it open, so it outlives bf3's process.
constexpr uint32_t kSharedMagic = 0x6B336662u;  // "bf3k"
struct Shared {
    uint32_t magic;
    uint8_t key[256];
};
// Its name for bf3's process id ("Local\bf3vr.keys.<pid>": the injector's session, as bf3's).
inline void SharedName(wchar_t* out, size_t count, unsigned long pid) {
    std::swprintf(out, count, L"Local\\bf3vr.keys.%lu", pid);
}
// A key's state into the copy (none: nothing).
inline void Mirror(Shared* s, const Down& d, unsigned dik) {
    if (s && dik > 0 && dik < 256)
        s->key[dik] = d.key[dik] ? 1 : 0;
}
// The keys the copy has down once bf3's process is gone, lowest first: f(dik) once for each; nothing unless the injector made it (its magic).
template <class F>
inline void ForEachShared(const Shared* s, F f) {
    if (!s || s->magic != kSharedMagic)
        return;
    for (unsigned dik = 1; dik < 256; ++dik)
        if (s->key[dik])
            f(static_cast<uint8_t>(dik));
}

// ---- The injector's let-go once bf3's process is gone (injector\main.cpp's LetGo: a kill, a crash that never reached the crash filter) ----
// The keys: the mod's own by the game's defaults (keybind.h's kKeys, given), then every key the copy had down that isn't among them, each once.
struct KeyList {
    uint8_t key[256] = {};
    int count = 0;
};
inline KeyList InjectorKeys(const uint8_t* defaults, int n, const Shared* held) {
    KeyList l;
    bool listed[256] = {};
    const auto add = [&](uint8_t dik) {
        if (dik && !listed[dik] && l.count < 256) {
            listed[dik] = true;
            l.key[l.count++] = dik;
        }
    };
    for (int k = 0; k < n; ++k)
        add(defaults[k]);
    ForEachShared(held, add);
    return l;
}
// Each key let go once (up(dik): its key-up sent).
template <class Up>
inline void UpAll(const KeyList& l, Up up) {
    for (int k = 0; k < l.count; ++k)
        up(l.key[k]);
}
// Then, while any of them reads down in Windows' state (readsDown(dik): an elevated window in front, Task Manager's, takes no key-up of the
// injector's), each that does let go again every kRetryMs, kRetries times at most (a minute); wait(ms) sleeps. Left Ctrl's alone were before (the
// check of d4ec848, finding C): Left Shift's sprint, W's walk, a quick-time key stayed down. Returns the rounds waited (0: none reads down).
constexpr int kRetries = 240;
constexpr unsigned kRetryMs = 250;
template <class Up, class ReadsDown, class Wait>
inline int UntilUp(const KeyList& l, Up up, ReadsDown readsDown, Wait wait) {
    int rounds = 0;
    for (; rounds < kRetries; ++rounds) {
        bool any = false;
        for (int k = 0; k < l.count && !any; ++k)
            any = readsDown(l.key[k]);
        if (!any)
            break;
        wait(kRetryMs);
        for (int k = 0; k < l.count; ++k)
            if (readsDown(l.key[k]))
                up(l.key[k]);
    }
    return rounds;
}

}  // namespace heldkeys
