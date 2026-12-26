#pragma once
// A vibration each controller really plays (the owner, 2026-12-21: "make sure that vibration works for all headsets even quest and Pimax", "make sure it
// works as a default"). The mod asks for short, light pulses (a holster's tick 0.25 for 20 ms, a refused grip's 0.5 for 15 ms, a rifle's shot 29 to 55 ms),
// which a Valve Index's or a Steam Frame's controllers play as asked and a Quest's, a Pico's or a Mixed Reality motor hardly begins: a Quest 3 over Steam
// Link gave nothing for 29 ms pulses and a clear one from 50 ms on. So here, in one place, for the runtime's name and the controller in use: the shortest and
// the weakest pulse it's given, how far apart two ticks must be to be felt as two, and whether a frequency is passed on at all.
// docs/research/vibration.md: where each number comes from, and which are this mod's own judgement.
// What's long and strong enough already is sent as it's asked for: a pulse never gets shorter, nor weaker. The Index's and the Steam Frame's go out as asked,
// every one of them, until somebody says that one of theirs can't be felt.
// Header only, no game, no OpenXR: tools/buzzplantest.cpp checks it. src/buzzrun.cpp runs it, input.cpp's Buzz sends what it says.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace buzzplan {

// ---- who plays it ----
enum Way { kOtherWay, kSteamVr, kVdxr, kPimax, kMeta, kWmr };  // the OpenXR runtime, by the name it gives itself
enum Pad { kOtherPad, kTouch, kIndex, kFrame, kWand, kMotion, kReverb, kCosmos, kFocus3, kPico, kSimple };  // the controller, by its interaction profile

inline bool Has(const char* text, const char* word) {  // (letters' case left out)
    if (!text || !word || !*word)
        return false;
    const auto low = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
    for (; *text; ++text) {
        size_t i = 0;
        while (word[i] && text[i] && low(text[i]) == low(word[i]))
            ++i;
        if (!word[i])
            return true;
    }
    return false;
}

inline Way WayOf(const char* runtime) {
    return Has(runtime, "steamvr")                                    ? kSteamVr  // "SteamVR/OpenXR"
           : Has(runtime, "virtualdesktop")                           ? kVdxr     // "VirtualDesktopXR"
           : Has(runtime, "pimax")                                    ? kPimax    // "PimaxXR (Unofficial)", and Pimax's own
           : Has(runtime, "oculus") || Has(runtime, "meta ")          ? kMeta     // "Oculus"
           : Has(runtime, "windows mixed reality")                    ? kWmr
                                                                      : kOtherWay;
}
inline const char* WayWords(Way w) {
    static const char* const k[] = {"another runtime", "SteamVR", "Virtual Desktop's runtime (VDXR)", "Pimax's runtime", "Meta's runtime", "Windows Mixed Reality's runtime"};
    return k[w >= kOtherWay && w <= kWmr ? w : kOtherWay];
}

inline Pad PadOf(const char* profile) {
    return Has(profile, "/touch_controller")               ? kTouch  // oculus/touch_controller, and Meta's newer touch_controller_plus and _pro
           : Has(profile, "/index_controller")             ? kIndex
           : Has(profile, "valve/frame_controller")        ? kFrame  // frame_controller, and frame_controller_valve
           : Has(profile, "htc/vive_controller")           ? kWand
           : Has(profile, "microsoft/motion_controller")   ? kMotion
           : Has(profile, "hp/mixed_reality_controller")   ? kReverb
           : Has(profile, "htc/vive_cosmos_controller")    ? kCosmos
           : Has(profile, "htc/vive_focus3_controller")    ? kFocus3
           : Has(profile, "bytedance/pico")                ? kPico
           : Has(profile, "khr/simple_controller")         ? kSimple
                                                           : kOtherPad;
}
inline const char* PadWords(Pad p) {
    static const char* const k[] = {"another controller", "Quest Touch", "Valve Index", "Steam Frame", "HTC Vive wand", "Windows Mixed Reality", "HP Reverb G2",
                                    "Vive Cosmos", "Vive Focus 3", "Pico", "simple controller"};
    return k[p >= kOtherPad && p <= kSimple ? p : kOtherPad];
}

// ---- what it plays ----
struct Rule {
    float least = 0.0f;     // seconds: no pulse shorter (0: as asked)
    float weakest = 0.0f;   // 0-1: none weaker (0: as asked)
    float apart = 0.0f;     // seconds of rest between two ticks, to be felt as two
    bool hertz = true;      // a frequency asked for is passed on (false: 0, the runtime's own)
};
inline Rule RuleOf(Way way, Pad pad) {
    Rule r;
    switch (pad) {
    case kIndex:
    case kFrame: break;  // Valve's own, the finest of them: every pulse as it's asked for, to the last bit (nobody has said that one of them isn't felt)
    case kWand: r = {0.030f, 0.30f, 0.040f, true}; break;
    case kMotion:
    case kReverb: r = {0.050f, 0.40f, 0.060f, true}; break;  // an ordinary motor, the weakest of them: 40 to 70 ms by Microsoft's own advice
    default: r = {0.050f, 0.30f, 0.050f, true}; break;       // Touch, Pico, Focus 3, Cosmos, and whatever isn't known
    }
    if (way == kPimax)  // (it gives the controller one short tick a frame for as long as the pulse lasts: four frames' of them)
        r.least = std::max(r.least, 0.050f), r.apart = std::max(r.apart, 0.060f);
    if (way != kSteamVr && way != kVdxr)
        r.hertz = false;  // (Meta's and Pimax's leave it out by their own words; the others don't say)
    return r;
}
// weapon.txt "buzzleast": 0 every pulse as it's asked for, as before; 1 (no line) the controller's own rule; 5 to 200 so many milliseconds instead.
inline Rule WithWord(Rule r, int word) {
    if (word == 0)
        return Rule{};
    if (word >= 5)
        r.least = static_cast<float>(std::min(word, 200)) / 1000.0f, r.apart = std::max(r.apart, 0.040f);
    return r;
}

// A light pulse lifted to where it's felt, their order kept: from the weakest's half as much again on as asked (recoil's own begins at 0.45).
inline float Strength(const Rule& r, float asked) {
    const float a = std::min(asked, 1.0f), from = r.weakest * 1.5f;
    return a >= from || !(from > 0.0f) ? a : r.weakest + a * (from - r.weakest) / from;
}
// scale: a player's own word for these pulses, in what's asked already (recoil.txt's, holsters.txt's and grenades.txt's "buzz"). Under 1 he wants them
// lighter: the pulse lifted as the mod made it, his word on top, so that 0.5 is half of what 1 gives (never weaker than asked, his word in it).
inline float Strength(const Rule& r, float asked, float scale) {
    return scale > 0.0f && scale < 1.0f ? std::max(Strength(r, asked / scale) * scale, std::min(asked, 1.0f)) : Strength(r, asked);
}
// recoil.txt's own, for every shot (recoilrun.cpp puts it here each frame; input.cpp's BuzzAs reads it).
inline std::atomic<float> g_shotScale{1.0f};

// ---- one hand's pulses, one after another ----
struct Pulse {
    float amplitude = 0.0f, seconds = 0.0f, hertz = 0.0f;
};
// kTick: anything but a shot (a new one waits till the last was felt); kShot: recoil's, at once whatever plays; kAsIs: planned already.
// kBeat: a mounted gun's or a vehicle's shot (gunrumble.h), as kShot but as long as it's asked for: it's made for the weakest motor already, and
// gunrumble.h's Mixer has the least length put in as far as two beats leave room for it.
enum Kind { kTick, kShot, kAsIs, kBeat };
constexpr double kStream = 0.25;     // seconds: shots closer than this are automatic fire
constexpr float kOfTheGap = 0.8f;    // ... and take no more than this of the time between two, so that each is felt
constexpr float kShortTick = 0.040f;  // the longest pulse that waits for the last tick (a longer one, or a stronger, goes at once)
constexpr float kStronger = 1.25f;
constexpr double kStale = 0.25;  // a waiting tick this late is no answer to anything any more

struct Hand {
    double until = -1.0, asked = -1.0;  // when the last one sent ends, and when it would have as it was asked for
    float amplitude = 0.0f;             // its strength
    bool ofShot = false;                // it was a shot's
    double shot = -10.0;                // the last shot's time
    bool waits = false;                 // a tick waiting for its turn
    Pulse next;
    double due = 0.0;
    double nextAsked = 0.0;  // when it would have ended as it was asked for
};

inline void Sent(Hand& h, const Pulse& p, double asked, double now) {
    h.until = now + p.seconds, h.asked = asked;
    h.amplitude = p.amplitude;
    h.waits = h.ofShot = false;
}

// A pulse asked for now, made into the one to send. False: not now, it waits for the last one's end (Due gives it).
inline bool Take(Hand& h, const Rule& r, Kind kind, double now, Pulse& p, float scale = 1.0f) {
    if (kind == kAsIs)
        return true;
    const float asked = p.seconds;
    p.amplitude = Strength(r, p.amplitude, scale);
    p.seconds = std::max(asked, r.least);
    if (!r.hertz)
        p.hertz = 0.0f;
    if (kind == kBeat) {
        p.seconds = asked;
        Sent(h, p, now + asked, now);
        h.ofShot = true;
        return true;
    }
    if (kind == kShot) {
        const double gap = now - h.shot;
        h.shot = now;
        if (gap > 0.0 && gap < kStream)
            p.seconds = std::max(asked, std::min(p.seconds, static_cast<float>(gap) * kOfTheGap));
        Sent(h, p, now + asked, now);
        h.ofShot = true;
        return true;
    }
    // Two ticks 60 ms apart (a refused grip's) would run into one now that each is longer: the second waits. Only where they'd have been two as asked for.
    // Nor does anything of any length cut off the end a shot was given: it follows the shot at once (a tick after its rest).
    const bool longer = h.until > h.asked + 0.0005;
    const bool over = longer && now >= h.asked && p.amplitude < h.amplitude * kStronger;
    if (over && ((asked <= kShortTick && now < h.until + r.apart) || (h.ofShot && now < h.until))) {
        h.waits = true;
        h.next = p, h.nextAsked = now + asked;
        h.due = h.until + (asked <= kShortTick ? r.apart : 0.0f);
        return false;
    }
    Sent(h, p, now + asked, now);
    return true;
}

// Each frame: the tick that waited, once it's its turn.
inline bool Due(Hand& h, double now, Pulse& p) {
    if (!h.waits || now < h.due)
        return false;
    h.waits = false;
    if (now > h.due + kStale)
        return false;
    p = h.next;
    Sent(h, p, h.nextAsked, now);
    return true;
}

// ---- the hello: one soft pulse in each hand as it's first up after a start ----
constexpr Pulse kHello = {0.40f, 0.060f, 0.0f};
constexpr double kHelloWait = 3.0;  // seconds one hand waits for the other, to be felt together
struct Hello {
    bool said[2] = {};
    double first = -1.0;
};
// up: each hand there and its controller's vibration taken. The hands to pulse now: bit 0 the left, bit 1 the right.
inline int HelloStep(Hello& s, const bool (&up)[2], double now) {
    if ((s.said[0] || !up[0]) && (s.said[1] || !up[1]))
        return 0;
    if (s.first < 0.0)
        s.first = now;
    const bool both = up[0] && up[1], one = s.said[0] || s.said[1];
    if (!both && !one && now - s.first < kHelloWait)
        return 0;
    int hands = 0;
    for (int i = 0; i < 2; ++i)
        if (up[i] && !s.said[i])
            s.said[i] = true, hands |= 1 << i;
    return hands;
}

// ---- the hint: a SteamVR binding without the vibration ----
// SteamVR names no source for an output, whatever the binding (67 of 67 starts of one PC, its D-pad's button named in the same instant), so its silence
// says nothing about the vibration. What does: the binding's own file (buzzsaved.h); and, where that can't be read, an input the mod has had for as long as
// the vibration, suggested for this controller, bound to nothing while the trigger is bound: a binding saved before it, which SteamVR keeps as it was saved.
inline bool OldBinding(int triggerSources, int asOldSources) { return triggerSources > 0 && asOldSources == 0; }
// ... said once in ten such starts. since: the starts since it was last said, as kept in build\buzzhint.txt (-1: never said); what to keep now, in it.
constexpr int kHintEvery = 10;
inline bool HintNow(int& since) {
    if (since < 0 || since + 1 >= kHintEvery) {
        since = 0;
        return true;
    }
    ++since;
    return false;
}
constexpr const char* kHintWhat = "Your SteamVR binding for this game has no vibration.";
constexpr const char* kHintTodo = "SteamVR > Settings > Controllers > Manage Controller Bindings > this game > Default.";
// Whether it's due for a hand: the binding's file without its vibration, or an old binding by its inputs with no file to say otherwise.
// saved: that hand's vibration in the file (1), not in it (0), no file read (-1).
inline bool HintDue(bool old, int saved) { return saved == 0 || (old && saved != 1); }

// ---- weapon.txt ----
//   "buzzhint 0"    no message about a SteamVR binding without vibration (1)
//   "buzzhello 0"   no pulse in the hands at the start (1)
//   "buzzleast 0"   every pulse as long and as strong as it's asked for, as before; 5 to 200: that many ms at least, on any controller (1: the controller's own)
struct Words {
    int hint = 1, hello = 1, least = 1;
    bool operator==(const Words& o) const { return hint == o.hint && hello == o.hello && least == o.least; }
};
inline bool ReadWord(const char* line, Words& w) {
    struct {
        const char* word;
        int* to;
    } const k[] = {{"buzzhint", &w.hint}, {"buzzhello", &w.hello}, {"buzzleast", &w.least}};
    for (const auto& one : k)
        if (const char* at = weaponwords::WordAt(line, one.word)) {
            int number = 1;
            if (std::sscanf(at + std::strlen(one.word), "%d", &number) != 1)
                number = 1;
            *one.to = std::max(number, 0);
            return true;
        }
    return false;
}
// The whole file's text ("" when there's none): each word as its line has it, else 1.
inline Words ReadAll(const char* text) {
    Words w;
    char line[256];
    for (const char* at = text ? text : ""; *at;) {
        const size_t n = std::strcspn(at, "\r\n");
        const size_t take = std::min(n, sizeof(line) - 1);
        std::memcpy(line, at, take);
        line[take] = 0;
        ReadWord(line, w);
        at += n;
        at += std::strspn(at, "\r\n");
    }
    return w;
}

}  // namespace buzzplan
