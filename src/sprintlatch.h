#pragma once
// One click keeps the sprint (weapon.txt "sprintlatch 1"; off by default). The game's sprint is a key held down, and the mod holds it as long as the left
// stick's own button is held in: pushed to its edge and pressed in at once, for as long as the run is. A thumb that slips loses it and the soldier walks on.
// Kaffarov's last run gives 8.0 s for about 31 m (docs/research/kaffarov-guns.md), which walking barely makes. With the word on, a click with the stick
// forward past half (stance.h's kSprintForward, the game's own bound) keeps the key down with the button let go, till:
//   - the stick comes back under half for kOverMs (a wobble shorter than that is none);
//   - a trigger is pulled (the game breaks a sprint off for a shot, and would run on after it with its key still down);
//   - the player crouches or lies down, sits in a vehicle or a gun's seat, or a scene has him.
// Clicking again changes nothing, so a player who holds the button in all the way, as before, notices no difference, and nor does one who presses again
// after a slip. A click without the stick forward is the button's own, as it was (the breath held in the game's zoom). Everything let go of (another window
// in front, the headset off) ends it too: LetGo, so no sprint waits for the player to come back.
//
// "sprintlatchtest N": the run made with nobody in the headset (StepTest): the stick all the way forward for N seconds, its button pressed in for 0.1 s
// once, 0.3 s in; with "sprintlatch 0" too, to see the walk one click gave before. Only with the stand-in on, bf3 in front and no controller seen.
// Pure, no game: tools/sprintlatchtest.cpp. input.cpp asks Step in its buttons' loop, and in the test's own with the headset off.

#include <atomic>
#include <cstdio>
#include <cstring>

#include "stance.h"
#include "weaponwords.h"

namespace sprintlatch {

constexpr bool kOnByDefault = true;
inline std::atomic<bool> g_on{kOnByDefault};

constexpr unsigned long long kOverMs = 150;  // the stick under half this long ends it
constexpr float kTrigger = 0.6f;             // a trigger pulled (input.cpp's own bound for one)

struct In {
    bool on = false;       // the word
    bool click = false;    // the stick's button, as read
    float forward = 0.0f;  // the forward the game is given (input.cpp's g_forwardNow, a frame old here)
    float triggers[2] = {};
    bool barred = false;   // a seat, a scene, the soldier crouched or lying, or going there
    unsigned long long now = 0;
};
enum class End { kNone, kStick, kTrigger, kBarred, kOff, kLetGo };
struct State {
    bool kept = false;                 // the key kept down
    unsigned long long lowSince = 0;   // the stick under half since (0: over it)
    End ended = End::kNone;            // why the last one ended
};

// The sprint's key: down or up now.
inline bool Step(State& s, const In& in) {
    const auto end = [&](End why) {
        if (s.kept)
            s.ended = why;
        s.kept = false;
        s.lowSince = 0;
        return in.click;
    };
    if (!in.on)
        return end(End::kOff);
    if (in.barred)
        return end(End::kBarred);
    const bool forward = in.forward > stance::kSprintForward;
    if (s.kept && (in.triggers[0] > kTrigger || in.triggers[1] > kTrigger))
        return end(End::kTrigger);
    if (s.kept && !forward) {
        if (!s.lowSince)
            s.lowSince = in.now ? in.now : 1;
        if (in.now - s.lowSince >= kOverMs)
            return end(End::kStick);
    } else {
        s.lowSince = 0;
    }
    if (in.click && forward && in.triggers[0] <= kTrigger && in.triggers[1] <= kTrigger)
        s.kept = true;
    return in.click || s.kept;
}

// Everything let go of: over, whatever the button does. Whether it was kept.
inline bool LetGo(State& s) {
    const bool was = s.kept;
    s = State{};
    s.ended = was ? End::kLetGo : End::kNone;
    return was;
}

// ---- "sprintlatchtest N" ----
constexpr unsigned long long kTestClickAt = 300, kTestClickFor = 100;  // ms into it
constexpr int kTestMost = 30;                                          // s
constexpr unsigned long long kTestStale = 500;                         // ms: not stepped for this long (no frames), it isn't under way
inline std::atomic<int> g_testOwed{0};                                 // s: the file's word, till one can begin
struct Test {
    int seconds = 0;  // 0: none under way
    unsigned long long from = 0, last = 0;
};
struct Thumb {
    bool on = false, click = false;
    float forward = 0.0f;
    bool began = false, over = false, cut = false;  // (cut: over because it may not go on)
};
// Once a frame. owed: a test asked for (seconds; taken as it begins). may: the stand-in on, bf3 in front, no controller seen.
inline Thumb StepTest(Test& t, int& owed, bool may, unsigned long long now) {
    Thumb o;
    if (!t.seconds && owed > 0 && may) {
        t = Test{owed < kTestMost ? owed : kTestMost, now, now};
        owed = 0;
        o.began = true;
    }
    if (!t.seconds)
        return o;
    t.last = now;
    const unsigned long long ms = now - t.from;
    if (!may || ms >= t.seconds * 1000ull) {
        o.over = true, o.cut = !may;
        t = Test{};
        return o;
    }
    o.on = true;
    o.forward = 1.0f;
    o.click = ms >= kTestClickAt && ms < kTestClickAt + kTestClickFor;
    return o;
}
inline bool Testing(const Test& t, unsigned long long now) { return t.seconds > 0 && now - t.last < kTestStale; }
// weapon.txt's "sprintlatchtest N" (seconds, 10 without a number). False: not its line.
inline bool ReadTest(const char* line, int& seconds) {
    const char* at = weaponwords::WordAt(line, "sprintlatchtest");
    if (!at)
        return false;
    int n = 10;
    sscanf_s(at + std::strlen("sprintlatchtest"), "%d", &n);
    seconds = n < 0 ? 0 : n;
    return true;
}

// weapon.txt's "sprintlatch 0" off, "sprintlatch 1" on; no number: on. False: not its line.
inline bool ReadWord(const char* line, bool& on) {
    const char* at = weaponwords::WordAt(line, "sprintlatch");
    if (!at)
        return false;
    at += std::strlen("sprintlatch");
    while (*at == ' ' || *at == '\t')
        ++at;
    on = *at != '0';
    return true;
}

}  // namespace sprintlatch
