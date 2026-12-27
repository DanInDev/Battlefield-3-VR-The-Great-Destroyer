#pragma once
// A trigger pull that comes to nothing (weapon.txt "pulllog 1", playerfix.h). "It didn't work when shooting" (an Index player) left nothing in the log to
// tell what was refused: the rules that hold a pull off say so (input.cpp's FireButton), but a pull with another window in front of the game, one held off
// with the launcher empty, and one that went to the game and fired nothing said nothing. Each pull of the trigger that fires (past kPulled, till it's
// under kLetGo) is watched from here and gets one line at most:
//   - refused: not sent within kRefusedMs of its start, or let go before (its why: the caller's);
//   - sent, and the gun's rounds the same kShotMs after (or its magazine not known: nothing said).
// At most one line in kEveryMs, the ones between counted. Pure: tools/playerfixtest.cpp checks it.

#include <cstdint>

namespace pulllog {

constexpr float kPulled = 0.6f, kLetGo = 0.4f;
constexpr uint64_t kRefusedMs = 120, kShotMs = 700, kEveryMs = 3000;

struct In {
    uint64_t now = 0;
    float pull = 0.0f;
    bool sent = false;      // the game's fire button down for it
    bool said = false;      // a rule that refused it has said why already (a line of its own this pull)
    bool counted = false;   // the rounds in the gun are known
    int rounds = 0;
};
struct State {
    bool pulled = false, sent = false, told = false, fired = false;
    uint64_t at = 0, sentAt = 0;
    int rounds = 0;
    bool counted = false;
    bool waiting = false;  // let go: its shot still watched for
    uint64_t toldAt = 0;
    int unsaid = 0;
};
enum class What { kNothing, kRefused, kNoShot };
struct Out {
    What what = What::kNothing;
    int unsaid = 0;       // pulls like it not said since the last line
    int rounds = 0;
};

inline Out Tell(State& s, What what, const In& in) {
    Out out;
    s.told = true;
    if (s.toldAt && in.now - s.toldAt < kEveryMs) {
        ++s.unsaid;
        return out;
    }
    out.what = what, out.unsaid = s.unsaid, out.rounds = s.rounds;
    s.unsaid = 0;
    s.toldAt = in.now;
    return out;
}

inline Out Step(State& s, const In& in) {
    Out out;
    const bool pulled = s.pulled ? in.pull >= kLetGo : in.pull > kPulled;
    if (pulled && !s.pulled) {
        const uint64_t toldAt = s.toldAt;
        const int unsaid = s.unsaid;
        s = State{};
        s.toldAt = toldAt, s.unsaid = unsaid;
        s.pulled = true;
        s.at = in.now;
    } else if (!s.pulled && !s.waiting) {
        return out;
    }
    if (in.said)
        s.told = true;
    if (in.sent && !s.sent) {
        s.sent = true;
        s.sentAt = in.now;
        s.rounds = in.rounds;
        s.counted = in.counted;
    }
    if (s.sent && (!in.counted || in.rounds != s.rounds))
        s.fired = true;  // (a round gone, or a gun changed: not a pull that fired nothing)
    if (!s.sent && !s.told && s.pulled && (!pulled || in.now - s.at >= kRefusedMs))
        out = Tell(s, What::kRefused, in);
    s.waiting = s.sent && !s.told && !s.fired && s.counted;
    if (s.waiting && in.now - s.sentAt >= kShotMs) {
        out = Tell(s, What::kNoShot, in);
        s.waiting = false;
    }
    s.pulled = pulled;
    return out;
}

}  // namespace pulllog
