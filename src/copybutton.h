#pragma once
// The "Copy of you" button on the in-VR settings panel (vrsettings.h, its TEST page): a bot on our server that does what this player does, to see how the others see
// them (docs/TOGETHER.md "A bot that copies you"). A click is a request with a number; the client Lua asks for it twice a second (GET /copy: "copy <seq> <how>
// <metres> <fire>"), sends each new one to the server and tells back what came of it (GET /copy/state/<n>). The panel shows what the server said, never only what
// was asked for. Nothing is kept for the next game. Engine-free: tools/vrsettingstest.cpp.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace copybutton {

// The server's answers (bfvr-sync's copyState), then what the panel says while there is none.
enum State { kOff, kFacing, kBeside, kWaiting, kInUse, kRefused, kAsked, kNoAnswer, kStates };
inline constexpr const char* kSays[kStates] = {"OFF", "FACING", "BESIDE", "WHEN YOU SPAWN", "IN USE", "NOT ALLOWED", "...", "NO ANSWER"};
constexpr uint64_t kPatience = 4000;  // ms without an answer: no bfvr-sync 0.2.45 there, or not on a server at all

struct Button {
    unsigned seq = 0;
    int how = kOff;  // asked for last: kOff, kFacing or kBeside
    int state = kOff;
    bool asked = false;
    uint64_t askedAt = 0;

    void Ask(int what, uint64_t now) { how = what, asked = true, askedAt = now, ++seq; }
    void Told(int said) { state = said, asked = false; }
    int Shown(uint64_t now) const { return !asked ? state : now - askedAt < kPatience ? kAsked : kNoAnswer; }
    bool On() const { return asked ? how != kOff : state == kFacing || state == kBeside || state == kWaiting; }
    // A click: off, face to face, side by side, off. From what the server last said, or from what was asked for if it hasn't answered; waiting for the spawn: off.
    int NextHow() const {
        const int from = asked ? how : state == kWaiting ? kBeside : state;
        return from == kOff || from > kBeside ? kFacing : from == kFacing ? kBeside : kOff;
    }
};

inline std::string Line(const Button& b, int metres, bool fire) {
    char text[64];
    std::snprintf(text, sizeof(text), "copy %u %d %d %d", b.seq, b.how, metres, fire ? 1 : 0);
    return text;
}

// "GET /copy/state/<n>": n, or -1 for anything else.
inline int StateIn(const char* request) {
    static constexpr char kPath[] = "GET /copy/state/";
    if (std::strncmp(request, kPath, sizeof(kPath) - 1) != 0)
        return -1;
    const char* at = request + sizeof(kPath) - 1;
    return *at >= '0' && *at <= '0' + kRefused && (at[1] == ' ' || at[1] == '\0') ? *at - '0' : -1;
}

}  // namespace copybutton
