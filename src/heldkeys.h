#pragma once
// The record of which keys the mod has down for the game. Windows keeps an injected key down after the process that sent it is gone (the desktop then
// works as if it were held: Left Ctrl down turns every click a Ctrl click), so what the mod holds is let go as the game goes: input.cpp's LetGoAtExit
// at bf3's own exit (dllmain.cpp's DLL_PROCESS_DETACH) and at a crash, before it's handed on (dllmain.cpp's crash filter: a crash's report and a kill
// run no DLL_PROCESS_DETACH). Before (the recheck of 76a4ba2, 2026-11-25): LetGoAtExit let go of the crouch mapping's Left Ctrl and the stick's X or
// Z alone, and only at a clean exit. A kill runs nothing of the mod's: the injector lets go of every one of the mod's keys as the game has them by
// default once bf3's process is gone (keybind.h's kKeys; it had ten of them).
//
// The keys are DirectInput key codes as keybind.h has them (the key the player has an action on: SendInput's scan code is the code's low 7 bits, an
// extended key, the arrows or the right Ctrl, has 0x80 set), so a player's own bindings are let go as they went down.
//
// Header only and free of Windows: tools/inputrulestest.cpp runs it.

#include <cstdint>

namespace heldkeys {

// input.cpp's SendKey notes each of its sends (every key-down and key-up of the mod's goes through it, whoever sends it: the buttons' mappings, the
// move keys, R, the picks, the grenade launcher's reload, the stick's stance, the quick-time keys), by the key that went. A send that went (SendInput
// took it) sets the key's state; one Windows refused (a window of higher rights or the secure desktop in front) leaves it as it was: a press refused
// isn't down, a release refused still is (let go again at the end). Two of the mod's keys on one key share Windows' one state.
struct Down {
    bool key[256] = {};
};
inline void Note(Down& d, unsigned dik, bool down, bool went) {
    if (went && dik > 0 && dik < 256)
        d.key[dik] = down;
}
// Each key down now, lowest first: f(dik) once for each. No buffer (a crash's filter may run on a stack nearly spent).
template <class F>
inline void ForEachDown(const Down& d, F f) {
    for (unsigned dik = 1; dik < 256; ++dik)
        if (d.key[dik])
            f(static_cast<uint8_t>(dik));
}

}  // namespace heldkeys
