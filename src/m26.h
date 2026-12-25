#pragma once

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

// The M26 under a rifle worked by hand on a server (#78): a five-shell box magazine and a straight-pull handle on its left side.
//
// The real one is a straight-pull bolt action, so the handle is worked after every shot, not only after a reload. The game rests its left hand on that handle and
// fires from there (its own reload, recorded 2026-12-25), so here too:
//   - a hand on the handle with a shell ready: that's the launcher's grip, its trigger fires it (input.cpp, launcherhand.h);
//   - fired, or empty behind a new magazine: the same hand pulls the handle, 9.86 cm straight back and forward again, and the next shell is in;
//   - a hand on the magazine below takes it out, whatever else; a new one comes from the belly while it's out, onto the well's line and up till it clicks.
// The count is the server's (loaded: the shell in the chamber and those in the magazine). All in the launcher's body's space (bone 0 of its draw): z forward, y up,
// x to the left. Engine-free: tools/m26test.cpp.
namespace m26 {

inline constexpr unsigned kIndices = 9651, kShellIndices = 450, kDepthIndices = 10101;  // its draws: 9651/0, the magazine's top shell 450/9651, both 10101/10101
inline constexpr int kBodyBone = 0, kBoltBone = 1, kHandleBone = 2, kMagBone = 3, kDepthShellBone = 4;
inline constexpr int kHolds = 6;           // five in the magazine, one in the chamber
inline constexpr float kStroke = 0.0986f;  // the handle's travel
inline constexpr float kHandleAt[3] = {0.068f, -0.010f, 0.776f};  // the hand's middle on it at home (the game's)
inline constexpr float kMagAt[3] = {0.041f, -0.158f, 0.785f};     // ... on the seated magazine
// The way out of the well: straight along the magazine's own down (it sits turned 11.6 degrees about x).
inline constexpr float kDown[3] = {0.0f, -0.9795f, -0.2016f};
inline constexpr float kReach = 0.075f;      // a fresh squeeze this near takes the magazine or the handle
inline constexpr float kUnlatch = 0.02f;     // pulled this far down it's unlatched (out, for the count) ...
inline constexpr float kFree = 0.06f;        // ... and this far, out of the well
inline constexpr float kMagRest[12] = {1, 0, 0, 0, 0, 0.9795f, 0.2016f, -0.1973f, 0, -0.2016f, 0.9795f, 0.2216f};  // its bone in the well
inline constexpr float kMagPoint[3] = {0.0f, -0.0400f, 0.5870f};  // its middle, on its bone: how near the line it is goes by that
inline constexpr float kLineNear = 0.035f;   // a carried one's top this near the well's line goes onto it ...
inline constexpr float kLineTurn = 0.80f;    // ... turned at most this from it (cosine: 37 degrees)
inline constexpr float kSeat = 0.008f;       // pushed up to here it clicks home
inline constexpr float kBackMost = 0.92f;    // of the stroke: back far enough to throw the case and pick up a shell
inline constexpr float kHome = 0.004f;       // m from home: shut
inline constexpr float kSpringSpeed = 1.2f;  // let go of, the handle runs home (m/s)
inline constexpr float kLetGo = 0.4f, kTake = 0.6f;

enum class Hand { kFree, kHandle, kMagazine, kCarry };
enum class Mag { kIn, kLine, kOut };

struct HandIn {
    bool tracked = false, busy = false, atBelly = false;
    float middle[3] = {};   // the hand's middle in the launcher's space
    float mag[12] = {};     // the magazine's bone as this hand carries one (the game's hold), in the launcher's space
    float squeeze = 0.0f;
};
struct Frame {
    float dt = 0.0f;
    bool active = false;    // the M26 under the gun in hand, by hand
    HandIn hand[2];
    int gunHand = 1;        // the hand on the rifle's grip is never at work
    bool rifleOpen = false; // the rifle wants a magazine too: the belly gives the one asked for last
    int loaded = 0, spare = 0;
};
struct Result {
    bool drawn = false;        // the module has its parts
    Mag mag = Mag::kIn;
    float magDown = 0.0f;      // in the well: this far down its line
    bool carried = false;      // one in the hand at work, free of the well
    float back = 0.0f;         // the handle's and the bolt's way back (m)
    bool shell = true;         // a shell to see at the magazine's top
    int side = 0;
    Hand hold = Hand::kFree;
    bool ready = true;         // the trigger fires it
    bool belly = false;        // the belly gives its magazine
    float aside = 0.0f, below = 0.0f, turned = 0.0f;  // a carried one: off the well's line and below home (m), the worse of its two turns (cosine)
    // Events this frame. magOut: the server keeps `chambered` rounds in it. liveOut: one round fewer.
    bool magOut = false, magIn = false, took = false, putBack = false, dropped = false, cancelled = false, liveOut = false;
    int chambered = 0;
    bool pulledBack = false, caseOut = false, shut = false, fired = false, reloaded = false, spentSqueeze = false;
};

struct State {
    bool have = false;
    Mag mag = Mag::kIn;
    float magDown = 0.0f, back = 0.0f;
    bool live = true, spent = false;  // the chamber: a live shell, a fired case, or nothing
    bool racked = false;              // this pull went all the way back
    Hand hold = Hand::kFree;
    int side = 0;
    bool fresh[2] = {true, true};
    float from = 0.0f;                // the hand along the stroke or the well's line as it took hold, less what it had moved by then
    float lost = 0.0f;
    int count = 0;                    // the rounds as they should be; the server's once it has answered
    float pending = 0.0f;             // s left for its answer to the hand's own work
    int expect[4] = {}, expects = 0;  // the counts it's still to tell for that work, in turn (a quick out and in: 0, then 5)
    int seen = 0;                     // its count as last told
    float away = 0.0f;                // s not in use (another gun up, a frame of it not seen)
    bool rifleWas = false, bellyMine = false;
};

inline constexpr float kAnswer = 3.0f;  // s a server has to answer in
inline constexpr float kAwayWait = 0.2f;  // out of use this long before the hand lets go of it (m320.cpp's)

inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Apart(const float* a, const float* b) { return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]); }
inline void At(const float* m, const float* p, float* out) {
    for (int r = 0; r < 3; ++r)
        out[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
}
// The magazine's bone this far down its line.
inline void MagBone(float down, float* out) {
    std::memcpy(out, kMagRest, sizeof(kMagRest));
    for (int r = 0; r < 3; ++r)
        out[r * 4 + 3] += kDown[r] * down;
}
inline int InMagazine(const State& s) { return s.mag == Mag::kIn ? std::max(0, s.count - (s.live ? 1 : 0)) : 0; }
inline bool Ready(const State& s) { return s.live && s.count >= 1 && s.back <= kHome; }

// The launcher as it is now.
inline void Show(const State& s, const Frame& f, Result& r) {
    r.drawn = true;
    r.mag = s.mag;
    r.magDown = s.magDown;
    r.carried = s.hold == Hand::kCarry;
    r.back = s.back;
    r.shell = s.mag == Mag::kIn ? InMagazine(s) >= 1 : f.spare >= 1;
    r.side = s.side;
    r.hold = s.hold;
    r.ready = Ready(s);
    r.belly = s.mag == Mag::kOut && s.bellyMine;
}

inline Result Step(State& s, const Frame& f) {
    Result r;
    if (!f.active) {
        if (!s.have)
            return r;
        // A frame's dip keeps everything as it is; longer, the hand lets go and the launcher keeps what's in it for when it's back (a fired case isn't gone by a look at the pistol).
        const bool was = s.away <= kAwayWait;
        s.away += f.dt;
        if (s.away <= kAwayWait) {
            Show(s, f, r);
            return r;
        }
        if (was) {
            r.cancelled = s.hold == Hand::kCarry || s.mag == Mag::kLine;
            s.hold = Hand::kFree;
            if (s.mag == Mag::kLine)
                s.mag = Mag::kOut;
            s.magDown = s.back = 0.0f;
            if (std::exchange(s.racked, false))
                s.live = InMagazine(s) >= 1;
        }
        return r;
    }
    if (std::exchange(s.away, 0.0f) > kAwayWait) {
        if (s.live && s.expects == 0 && f.loaded == s.count - 1)  // (fired just before it was put away, told since)
            s.count = f.loaded, s.live = false, s.spent = true;
        if (f.loaded != s.count)  // (another kit's, or loaded meanwhile: as a new one)
            s.have = false;
        s.pending = 0.0f, s.expects = 0, s.seen = f.loaded;
        for (int i = 0; i < 2; ++i)
            s.fresh[i] = f.hand[i].squeeze < kLetGo;
    }
    if (!s.have) {
        s = State{};
        s.have = true;
        s.count = s.seen = f.loaded;
        s.live = f.loaded >= 1;
        for (int i = 0; i < 2; ++i)
            s.fresh[i] = f.hand[i].squeeze < kLetGo;
    }
    // ---- The count ----
    const int before = std::exchange(s.seen, f.loaded);
    const bool changed = f.loaded != before;
    const bool waiting = s.expects > 0;
    if (waiting) {
        s.pending = std::max(0.0f, s.pending - f.dt);
        if (changed) {
            int k = 0;
            while (k < s.expects && s.expect[k] != f.loaded)
                ++k;
            if (k < s.expects) {  // (its answer, or a later one: those before it came and went between two looks)
                std::copy(s.expect + k + 1, s.expect + s.expects, s.expect);
                s.expects -= k + 1;
            } else if (s.live && f.loaded == before - 1) {  // (a shot meanwhile)
                r.fired = true;
                s.live = false, s.spent = true;
                if (f.loaded == s.count - 1)
                    s.count = f.loaded, s.expects = 0;
            }
        }
        if (s.pending <= 0.0f)
            s.expects = 0;
    }
    if (f.loaded != s.count && s.expects == 0) {
        if (f.loaded > s.count) {  // a new kit's, the game's own reload, or a server that never took the magazine out
            r.reloaded = true;
            r.cancelled = s.hold == Hand::kCarry;
            s.mag = Mag::kIn, s.magDown = 0.0f, s.back = 0.0f, s.live = true, s.spent = s.racked = false;
            s.hold = Hand::kFree;
        } else if (!waiting && s.live) {
            r.fired = true;
            s.live = false, s.spent = true;
        } else if (f.loaded < 1) {  // (the server gave nothing for the magazine: empty)
            s.live = false;
        }
        s.count = f.loaded;
    }
    const auto told = [&](int count) {
        s.count = count;
        s.pending = kAnswer;
        const int last = s.expects > 0 ? s.expect[s.expects - 1] : s.seen;
        if (count != last && s.expects < 4)
            s.expect[s.expects++] = count;
    };

    // ---- Whose the belly is: the one opened last ----
    if (s.mag == Mag::kIn)
        s.bellyMine = false;
    else if (f.rifleOpen && !s.rifleWas)
        s.bellyMine = false;
    else if (!f.rifleOpen)
        s.bellyMine = true;
    s.rifleWas = f.rifleOpen;

    // ---- What a hand takes ----
    for (int i = 0; i < 2; ++i)
        if (f.hand[i].squeeze < kLetGo)
            s.fresh[i] = true;
    for (int i = 0; i < 2 && s.hold == Hand::kFree; ++i) {
        const HandIn& h = f.hand[i];
        if (i == f.gunHand || !h.tracked || h.busy || h.squeeze < kTake)
            continue;
        const float way = i == 0 ? 1.0f : -1.0f;
        const float handle[3] = {kHandleAt[0], kHandleAt[1], kHandleAt[2] - s.back};  // (on its left alone: the right hand reaches across to it)
        const float mag[3] = {way * kMagAt[0], kMagAt[1] + kDown[1] * s.magDown, kMagAt[2] + kDown[2] * s.magDown};
        const float toHandle = Apart(h.middle, handle), toMag = Apart(h.middle, mag);
        // (The handle needs no fresh squeeze: the hand that fired it is on it, and pulls it.)
        if (toHandle < kReach && toHandle <= toMag && !Ready(s)) {
            s.hold = Hand::kHandle;
            s.from = h.middle[2] + s.back;
        } else if (s.fresh[i] && s.mag != Mag::kOut && toMag < kReach && toMag < toHandle) {
            s.hold = Hand::kMagazine;
            s.from = Dot(h.middle, kDown) - s.magDown;
        } else if (s.fresh[i] && s.mag == Mag::kOut && s.bellyMine && h.atBelly && f.spare >= 1) {
            s.hold = Hand::kCarry;
            r.took = true;
        } else {
            continue;
        }
        s.side = i;
        s.lost = 0.0f;
        s.fresh[i] = false;
        r.spentSqueeze = true;
    }

    // ---- What it does with it ----
    const HandIn& h = f.hand[s.side];
    const bool open = h.squeeze < kLetGo;
    if (s.hold != Hand::kFree) {
        s.lost = h.tracked ? 0.0f : s.lost + f.dt;
        if (s.lost > 1.0f || s.side == f.gunHand) {
            r.cancelled = s.hold == Hand::kCarry;
            s.hold = Hand::kFree;
        }
    }
    if (s.hold == Hand::kHandle && h.tracked) {
        s.back = std::clamp(s.from - h.middle[2], 0.0f, kStroke);
        if (open)
            s.hold = Hand::kFree;
    } else if (s.hold == Hand::kMagazine && h.tracked) {
        s.magDown = std::max(0.0f, Dot(h.middle, kDown) - s.from);
        if (s.mag == Mag::kIn && s.magDown >= kUnlatch) {
            s.mag = Mag::kLine;
            s.bellyMine = true;
            r.magOut = true;
            r.chambered = s.live ? 1 : 0;
            told(std::min(s.count, r.chambered));
        } else if (s.mag == Mag::kLine && s.magDown <= kSeat) {
            s.mag = Mag::kIn;
            s.magDown = 0.0f;
            s.hold = Hand::kFree;
            r.magIn = true;
            told(s.count + std::min(kHolds - 1, f.spare));
        }
        if (s.mag == Mag::kLine && s.magDown >= kFree) {
            s.mag = Mag::kOut;
            s.magDown = 0.0f;
            s.hold = Hand::kCarry;
        }
        if (open)
            s.hold = Hand::kFree;
    } else if (s.hold == Hand::kCarry && h.tracked) {
        // Onto the well's line from below, the right way up.
        float at[3], home[3];
        At(h.mag, kMagPoint, at);
        At(kMagRest, kMagPoint, home);
        const float off[3] = {at[0] - home[0], at[1] - home[1], at[2] - home[2]}, down = Dot(off, kDown);
        const float aside[3] = {off[0] - kDown[0] * down, off[1] - kDown[1] * down, off[2] - kDown[2] * down};
        const float up[3] = {h.mag[1], h.mag[5], h.mag[9]}, ahead[3] = {h.mag[2], h.mag[6], h.mag[10]};
        const float restAhead[3] = {kMagRest[2], kMagRest[6], kMagRest[10]};
        r.aside = std::sqrt(Dot(aside, aside)), r.below = down, r.turned = std::min(-Dot(up, kDown), Dot(ahead, restAhead));
        if (open) {
            s.hold = Hand::kFree;
            r.putBack = h.atBelly;
            r.dropped = !h.atBelly;
        } else if (s.mag == Mag::kOut && down > kSeat && down < kFree - 0.005f && r.aside < kLineNear && r.turned > kLineTurn) {
            s.mag = Mag::kLine;
            s.magDown = down;
            s.hold = Hand::kMagazine;
            s.from = Dot(h.middle, kDown) - down;
        }
    }
    // Nobody's hand on it: latched it springs up home, unlatched it drops out of the well.
    if (s.hold != Hand::kMagazine && s.magDown > 0.0f) {
        if (s.mag == Mag::kIn) {
            s.magDown = std::max(0.0f, s.magDown - 0.4f * f.dt);
        } else {
            s.mag = Mag::kOut;
            s.magDown = 0.0f;
            r.dropped = true;
        }
    }

    // ---- The handle: back throws out what's in the chamber, home picks up the next ----
    if (s.hold != Hand::kHandle && s.back > 0.0f)
        s.back = std::max(0.0f, s.back - kSpringSpeed * f.dt);
    if (!s.racked && s.back >= kBackMost * kStroke) {
        s.racked = r.pulledBack = true;
        r.caseOut = s.spent;
        if (s.live && s.count >= 1) {
            r.liveOut = true;
            told(s.count - 1);
        }
        s.live = s.spent = false;
    } else if (s.racked && s.back <= kHome) {
        s.racked = false;
        s.back = 0.0f;
        s.live = InMagazine(s) >= 1;
        r.shut = true;
        if (s.live && s.hold == Hand::kHandle)
            s.hold = Hand::kFree;  // (loaded: the hand on it is the launcher's grip from here, its trigger fires)
    }

    Show(s, f, r);
    return r;
}

}  // namespace m26
