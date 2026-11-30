#pragma once
// The record of which keys the mod has down for the game. Windows keeps an injected key down after the process that sent it is gone (the desktop then
// works as if it were held: Left Ctrl down turns every click a Ctrl click), so what the mod holds is let go as the game goes: input.cpp's LetGoAtExit
// at bf3's own exit (dllmain.cpp's DLL_PROCESS_DETACH) and at a crash, before it's handed on (dllmain.cpp's crash filter: a crash's report and a kill
// run no DLL_PROCESS_DETACH). Before (the recheck of 76a4ba2, 2026-11-25): LetGoAtExit let go of the crouch mapping's Left Ctrl and the stick's X or
// Z alone, and only at a clean exit. A kill runs nothing of the mod's, nor does a crash that never reaches the crash filter (a fail-fast: the C
// runtime's own reports, a /GS check): the injector's let-go once bf3's process is gone is all there is then, and the injector stays the cleared file
// (injector\main.cpp as it is since 86d14c3, the one reported to Microsoft: tools\package.ps1 refuses a changed one): W, A, S, D, Space, Left Ctrl, R,
// E, Left Shift, G and the mouse's two buttons once, Left Ctrl again for a minute. Nothing of this record goes to it, and the mod waits on nothing of
// it: the check of d4ec848's finding C had the injector make a page the mod copied its keys into, to let go of each after a kill, a player's own too;
// taken out (the injector isn't the mod's to change without the owner's go and a new Microsoft submission), so a kill can leave a key outside those
// ten down (X, Z, F, the picks, a player's own).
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

}  // namespace heldkeys
