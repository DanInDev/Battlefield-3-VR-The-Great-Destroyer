#pragma once
// The pause menu in a scripted scene too (weapon.txt "scenemenu 0/1", 0 the default and with no line).
//
// B held 1.5 s opens the game's pause menu (pausemenu.h), but never in a scripted scene, lest it fall on a quick-time event. A long scene is then a trap: the
// owner held B twice in Comrades' ending (2026-12-17 09:02) and could neither pause nor quit. And a scene can say nothing of its own events by the triggers left
// live: Comrades' corridor fight is never stopped by its level, and its six triggers count as live in every scene after it.
//
// With the word at 1, in a scene the menu opens unless a key is awaited THIS moment (a trigger that takes one now, one the grips never press among them: qtewatch::Bar's
// Fire with a launcher in the hand; a fight's prompt up; or a frame that couldn't be read, which may hide one: Awaited) or a fist fight is running (its prompts come on each other's heels): Escape there could be the wrong key. Let go and hold again once it's over. Everything else that stops it (the
// game not in front, a prompt to use, a Ctrl or Windows key, the claymore's hold) stops it here as well, and in play nothing changes.
//
// Header only and pure: tools/scenefixtest.cpp runs it with pausemenu.h's own Step.

#include "pausemenu.h"
#include "qtewatch.h"

namespace scenemenu {

constexpr bool kOnByDefault = true;

// Whether the game awaits a key in this frame, whoever may press it (keys: those that count, qte::kKeysV2).
inline bool Awaited(const qtewatch::Frame& f, unsigned keys) { return (f.await & keys) != 0 || f.prompt || f.barred != 0 || f.unknown; }

// True: a scene plays and the menu may open in it (said when it does).
inline bool Allow(pausemenu::In& in, bool on, bool awaitedNow, bool fightNow) {
    if (!on || !in.scene)
        return false;
    in.scene = false;
    in.quickTime = awaitedNow || fightNow;
    return true;
}

}  // namespace scenemenu
