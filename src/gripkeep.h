#pragma once
// A controller's drop-out told from a hand opening (weapon.txt "gripkeep 1", playerfix.h): a wireless controller gone for a moment, or a headset's link
// that hiccups, reads as a grip at 0, both at once when it's the link, and the gun fell out of the player's hands (a review of the Quest Pro's sessions,
// 2026-12-03). A hand opens over a few frames, past 0.8, 0.5, 0.2; a drop-out is held to nothing in one. So a grip that was closed (kClosed) and reads
// nothing (kNothing) in the very next frame is kept as it was, and as read:
//   - when the runtime has no place at all for that controller, or doesn't give the grip at all: till it does again (the grip then as it reads), kGoneMs at most;
//   - when both grips went so in the same frame, on controllers whose grips are known to give values between open and closed (a grip that is a button
//     goes from 1 to 0 in a frame however it is let go): till one reads anything again, kBothMs at most.
// After that it's let go, as before. Anything else is as read, the same frame. Pure: tools/playerfixtest.cpp checks it.

#include <cmath>
#include <cstdint>

namespace gripkeep {

constexpr float kClosed = 0.5f, kNothing = 0.001f, kBack = 0.05f;
constexpr uint64_t kGoneMs = 400, kBothMs = 200;

struct Grip {  // as the runtime gave it this frame
    float value = 0.0f;
    bool read = false;    // its action active
    bool placed = false;  // the runtime gives the controller some place (seen or guessed)
};
struct State {
    float was[2] = {};      // last frame's, as given on
    bool graded[2] = {};    // this grip has given a value between open and closed
    bool kept[2] = {};
    bool gone[2] = {};      // kept because the controller is gone (else because both fell)
    float value[2] = {};    // as kept
    uint64_t since[2] = {};
};
enum class Say { kNone, kKept, kBackAgain, kLetGo };
struct Out {
    float value[2] = {};
    bool read[2] = {};
    Say say[2] = {};
    uint64_t ms[2] = {};  // how long it was kept (kBackAgain, kLetGo)
};

inline Out Step(State& s, bool on, uint64_t now, const Grip in[2]) {
    Out out;
    if (!on) {
        s = State{};
        for (int i = 0; i < 2; ++i)
            out.value[i] = in[i].value, out.read[i] = in[i].read;
        return out;
    }
    bool nothing[2], fell[2];
    for (int i = 0; i < 2; ++i) {
        const float v = in[i].read && std::isfinite(in[i].value) ? in[i].value : 0.0f;
        s.graded[i] = s.graded[i] || (v > 0.1f && v < 0.9f);
        nothing[i] = v <= kNothing;
        fell[i] = nothing[i] && !s.kept[i] && s.was[i] >= kClosed;
    }
    const bool both = fell[0] && fell[1] && s.graded[0] && s.graded[1];
    for (int i = 0; i < 2; ++i) {
        const bool gone = !in[i].read || !in[i].placed;
        if (fell[i] && (gone || both)) {
            s.kept[i] = true;
            s.gone[i] = gone;
            s.value[i] = s.was[i];
            s.since[i] = now;
            out.say[i] = Say::kKept;
        } else if (s.kept[i]) {
            const uint64_t ms = now - s.since[i];
            const bool here = s.gone[i] ? !gone : !nothing[i];  // (the controller there again: its grip as it reads, open too)
            if (here || ms > (s.gone[i] ? kGoneMs : kBothMs)) {
                s.kept[i] = false;
                out.say[i] = here && !nothing[i] ? Say::kBackAgain : Say::kLetGo;
                out.ms[i] = ms;
            }
        }
        out.value[i] = s.kept[i] ? s.value[i] : in[i].value;
        out.read[i] = s.kept[i] || in[i].read;
        s.was[i] = out.read[i] && std::isfinite(out.value[i]) ? out.value[i] : 0.0f;
    }
    return out;
}

}  // namespace gripkeep
