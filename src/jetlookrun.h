#pragma once
// The checklist's two looks in the game (src/jetlook.h). weapon.txt "jetlook 0/1", 1 without a line.

#include <windows.h>

#include <cstdint>

#include "handleap.h"
#include "jetlook.h"
#include "log.h"
#include "mountseat.h"

namespace jetlookrun {

// skin.cpp's read: the whole file's text, its line taken out (null: no file).
inline void ReadWord(char* text) {
    const bool on = handleap::TakeWord(text, "jetlook", jetlook::kOnByDefault);
    if (jetlook::g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Jet: the checklist's two looks %s", on ? "come with the head turned 60 degrees, or by the right stick (weapon.txt jetlook 1, the default)" : "by the head alone, turned nearly 120 degrees (weapon.txt jetlook 0)");
}

// gripprompts.cpp's TagHook, for every prompt in the world the game makes a frame of: whether it is one of the two (its text ids, the game's own strings, read where they lie).
inline void NotePrompt(uint32_t words, uint32_t name) {
    if (mountseat::Jet() != jetseat::Kind::kBack)
        return;
    int side = 0;
    __try {
        for (const uint32_t at : {name, words})
            if (at && !side)
                side = jetlook::SideOf(reinterpret_cast<const char*>(static_cast<uintptr_t>(at)));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    if (side)
        jetlook::Asked(side, GetTickCount64());
}

// mountseat.cpp's JetObserve, each step of the back seat's steering: yaw and pitch, where the game's camera is to go, taken ahead of the head while a look is
// asked for. headYaw: the head's own turn, cameraYaw: the game's camera's as last read, for the log.
inline void Lead(float& yaw, float& pitch, float headYaw, float cameraYaw) {
    static struct {
        int side = 0;
        uint64_t since = 0, at = 0;
        float head = 0.0f, camera = 0.0f, stick = 0.0f;
    } s;  // the look being asked for, and the last step of it
    const uint64_t now = GetTickCount64();
    const int side = jetlook::Side(now);
    if (s.side && now - s.at > 1000)
        s.side = 0;  // (the seat left meanwhile, or a checkpoint's load: nothing to say of that one)
    if (side != s.side) {
        if (s.side)
            Log("Jet: the look to the %s is asked for no more, %.1f s after it was: the head at %+.0f degrees then, the game's camera at %+.0f, the right stick at %+.1f", s.side < 0 ? "left" : "right",
                static_cast<double>(now - s.since) / 1000.0, s.head, s.camera, s.stick);
        if (side)
            Log("Jet: the game asks for a look to the %s: its camera goes ahead of the head, from %.0f degrees of its turn to that side and there by %.0f, or with the right stick pushed that way "
                "(weapon.txt jetlook 1, the default)", side < 0 ? "left" : "right", jetlook::kFrom, jetlook::kWhole);
        s.side = side, s.since = now;
    }
    if (!side)
        return;
    s.at = now, s.head = headYaw, s.camera = cameraYaw, s.stick = jetlook::g_stick.load(std::memory_order_relaxed);
    jetlook::Further(side, s.stick, yaw, pitch);
}

}  // namespace jetlookrun
