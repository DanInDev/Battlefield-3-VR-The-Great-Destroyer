#pragma once
// A fist fight's guard between its prompts too (weapon.txt "fightguard 1"; off without it, everything as before).
//
// qtefight.h's guard holds the wrong quick-time keys back from the frame a prompt is read open. The game takes its keys at its own ticks, about 33 ms apart,
// so one that went down in the frame or two before that read can still meet the open prompt, and a fight of one press (Kaffarov's first and third) is
// lost by it. With this the same six keys (E, F, Space, Z, both mouse buttons) are held back between a running fight's prompts as well: from the frame its
// triggers are live and read, its fail gate open (qtefight.h: open while the fight runs, shut once it's won or failed), to the frame a prompt opens. There
// qtefight's own guard takes over, and this one again as the prompt closes.
//
// Never a key the game awaits then (another quick-time trigger's, a barred or a riding one), never a release, never outside a scripted moment or a fight's
// own run, never with the fail gate not read, never more than kMostMs without a prompt: nothing of play waits on a fight left behind. Left as it was
// over a frame the fights couldn't be read, and not set again for qtefight::kGuardMs it lapses by itself, both as qtefight's guard.
//
// A key held back and still held as a prompt that awaits that very key opens goes down then (Give): pressed a frame early, it would otherwise be lost.
//
// Pure, no game: input.cpp runs it (QteStep, HeldUp, Sync's mappings), tools/qtetest.cpp 25f-25i tests it.

#include <atomic>
#include <cstdio>

#include "qtefight.h"
#include "weaponwords.h"

namespace fightgap {

constexpr bool kOnByDefault = true;
inline std::atomic<bool> g_on{kOnByDefault};

// weapon.txt's reader: a line of "fightguard" (true).
inline bool ReadWord(const char* line, bool& on) {
    const char* at = weaponwords::WordAt(line, "fightguard");
    if (!at)
        return false;
    int n = 1;
    sscanf_s(at + 10, "%d", &n);
    on = n != 0;
    return true;
}

constexpr unsigned long long kMostMs = 60000;  // (as qtefight.h's kStaleArmedMs: a minute with nothing changing is no fight)

struct State {
    bool on = false;               // between a running fight's prompts now
    unsigned allowed = 0;          // the keys the game awaits now (a prompt's answer; between them another trigger's)
    unsigned long long since = 0;  // ... since when (0: not)
    unsigned long long until = 0;  // ... lapses then
    bool fight = false;            // a fight runs (its prompts too), for the lines
    bool tooLong = false;          // no prompt for kMostMs: let be till one opens
    unsigned owed = 0;             // the keys held back, not seen let go since
    unsigned said = 0;             // the keys said held back in this fight
    int held = 0, given = 0;       // this fight's
};
struct In {
    bool word = false;     // weapon.txt "fightguard 1"
    bool unknown = false;  // the fights couldn't be read this frame
    bool prompt = false;   // a fight's prompt is up (qtefight's guard has the keys)
    bool moment = false;   // a scripted moment, or a fight's own run (input.cpp's g_qteFightNow)
    int armed = 0;         // fights read with their fail gate open (qtefight::Frame::armed)
    unsigned allowed = 0;  // the prompt's answer, or the keys awaited all the same
    unsigned long long nowMs = 0;
};
struct Out {
    bool began = false, ended = false, tooLong = false;  // to be said, once each a fight
    int held = 0, given = 0;                             // (ended)
};

inline Out Frame(State& s, const In& in) {
    Out out;
    if (in.unknown)
        return out;
    if (!in.word || !in.moment || in.armed <= 0) {
        if (s.fight)
            out.ended = true, out.held = s.held, out.given = s.given;
        s = State{};
        return out;
    }
    out.began = !s.fight;
    s.fight = true;
    s.allowed = in.allowed;
    if (in.prompt) {
        s.on = s.tooLong = false;
        s.since = 0;
        return out;
    }
    if (!s.since || in.nowMs < s.since)
        s.since = in.nowMs ? in.nowMs : 1;
    if (!s.tooLong && in.nowMs - s.since >= kMostMs)
        s.tooLong = out.tooLong = true;
    s.on = !s.tooLong;
    s.until = in.nowMs + qtefight::kGuardMs;
    return out;
}

inline bool On(const State& s, unsigned long long nowMs) { return s.on && nowMs < s.until; }

// A quick-time key on its way (qte::Key bits, by what the key is to the game): held back (drop), said once a key a fight. A release never is.
inline qtefight::Pass Key(State& s, unsigned key, bool down, unsigned long long nowMs) {
    qtefight::Pass p;
    key &= qte::kKeysV2;
    if (!down || !key || !On(s, nowMs) || (key & s.allowed))
        return p;
    p.drop = true;
    p.say = !(s.said & key);
    s.said |= key;
    s.owed |= key;
    ++s.held;
    return p;
}

// A control that holds this key, each frame (held: its button down, and it was the frame before): whether its key goes down now after all, the game
// awaiting it. Its button let go: nothing owed.
inline bool Give(State& s, unsigned key, bool held) {
    if (!(s.owed & key))
        return false;
    if (held && !(s.allowed & key))
        return false;
    s.owed &= ~key;
    s.given += held;
    return held;
}

}  // namespace fightgap
