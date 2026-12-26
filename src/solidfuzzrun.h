#pragma once
// weapon.txt "solidfuzz <seed> <seconds> [m/s]" in the game (solidfuzz.h), with the scripted hands alone (weapon.txt "standin 1", neither controller tracked). The drawing thread's own.

#include <openxr/openxr.h>

#include <cmath>

#include "log.h"
#include "solidfuzz.h"

namespace solidfuzzrun {

struct State {
    solidfuzz::Word word;
    solidfuzz::Wander wander;
    bool going = false, moves = false;  // moves: the gun's hand goes by it this picture
    solidfuzz::Hand hands[2];
};
inline State g_state;

// weapon.txt's whole text before its reader's lines: its own line taken out. The same line read again (another word changed) goes on; another begins.
inline void ReadWord(char* text) {
    const solidfuzz::Word w = solidfuzz::Take(text);
    State& s = g_state;
    if (w.on == s.word.on && (!w.on || (w.seed == s.word.seed && w.seconds == s.word.seconds && w.speed == s.word.speed)))
        return;
    s.word = w;
    s.going = w.on, s.moves = false;
    if (w.on)
        s.wander.Start(w), Log("Solid: the scripted hands wander: seed %u, %.0f s, up to %.1f m/s (weapon.txt solidfuzz; only with standin 1 and no controller tracked; pressing on what holds them only with solidjudge on)", w.seed, static_cast<double>(w.seconds),
                               static_cast<double>(w.speed));
    else
        Log("Solid: the scripted hands wander no more (weapon.txt solidfuzz)");
}

// The scripted right hand's aim (input.cpp's StandIn), at: from the head, both in the room's axes; yaw: the head's.
inline void GunHand(float yaw, XrQuaternionf& turn, XrVector3f& at) {
    if (!g_state.moves)
        return;
    const solidfuzz::Hand& h = g_state.hands[1];
    const float c = std::cos(yaw), s = std::sin(yaw), y = 0.5f * (yaw + h.yaw), p = 0.5f * h.up;
    at = {c * h.at[0] + s * h.at[2], h.at[1], -s * h.at[0] + c * h.at[2]};
    // (About the up by yaw, then its own x by up.)
    turn = {std::cos(y) * std::sin(p), std::sin(y) * std::cos(p), -std::sin(y) * std::sin(p), std::cos(y) * std::cos(p)};
}

}  // namespace solidfuzzrun
