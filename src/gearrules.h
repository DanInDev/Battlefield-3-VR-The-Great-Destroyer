#pragma once
// The empty gun's dry click, the gear's rustle and the charging handle's missing clacks (the owner's survey: "an empty gun clicks, the vest rustles, the
// charging handle clacks", certified; docs/research/gear-sounds.md): the rules alone, no game, no sound, no log. src/gearsounds.cpp runs them;
// tools/gearsoundstest.cpp tests every one.
//
// Three words of weapon.txt, each "<word> <0/1> <volume>" (volume 0-3, 1 without it: 1 is the game's own balance, below):
//   drysound    a fresh pull of the trigger on an empty gun clicks (every gun's graph in the game's data plays the one trigger_click_wave)
//   gearsound   the vest's and the sleeves' cloth as the player's own body and hands move, and the game's own aiming sound as the sights come to the eye
//   leversound  a charging handle let go of short of chambering springs home with a clack (silent before), and a fresh magazine touching the old one too
//               gently knocks as its own gun's (the SMAW's latch before); the volume is that of every charging handle's and bolt's clip
// "gearlog 1" says each rustle and each one kept quiet.
//
// Never doubled with the game's own: the game plays its vest with every step (so nothing of the body's while the stick walks), at a change of stance and
// at a jump; it plays its own click only for a pull it's sent, and the mod sends none on an empty gun; it plays its aiming sound only at its own zoom, which
// free hands never press.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

#include "ammozone.h"
#include "holster.h"
#include "magsound.h"
#include "weaponwords.h"

namespace gearrules {

constexpr bool kOnByDefault = true;  // the words without a line (heard in the game on 2026-12-21 and played with since) ...
constexpr bool kDryOnByDefault = true;  // ... and the dry click's: he asked for it on every empty gun, a tap in the hand with it (2026-12-21; leverfeel.h)

struct Words {
    bool dry = kDryOnByDefault, gear = kOnByDefault, lever = kOnByDefault;
    float dryVolume = 1.0f, gearVolume = 1.0f, leverVolume = 1.0f;
    bool log = false;
    bool operator==(const Words& o) const {
        return dry == o.dry && gear == o.gear && lever == o.lever && dryVolume == o.dryVolume && gearVolume == o.gearVolume && leverVolume == o.leverVolume &&
               log == o.log;
    }
};
constexpr float kMostVolume = 3.0f;
// What follows a word on its line: "0", "1", "1 0.7"; nothing: on at 1. A volume that isn't a number, or below 0: 1.
inline void ReadWord(const char* rest, bool& on, float& volume) {
    int is = 1;
    float v = 1.0f;
    const int n = rest ? sscanf_s(rest, "%d %f", &is, &v) : 0;
    on = n < 1 || is != 0;
    volume = n == 2 && std::isfinite(v) && v >= 0.0f ? std::min(v, kMostVolume) : 1.0f;
}
// A line of weapon.txt: whether it's one of the four words', then read into w (skin.cpp's ReadWeaponSelection asks it first: "sound" is in three of them).
inline bool ReadLine(const char* line, Words& w) {
    if (const char* d = weaponwords::WordAt(line, "drysound"))
        return ReadWord(d + 8, w.dry, w.dryVolume), true;
    if (const char* g = weaponwords::WordAt(line, "gearsound"))
        return ReadWord(g + 9, w.gear, w.gearVolume), true;
    if (const char* l = weaponwords::WordAt(line, "leversound"))
        return ReadWord(l + 10, w.lever, w.leverVolume), true;
    float unused = 1.0f;
    if (const char* s = weaponwords::WordAt(line, "gearlog"))
        return ReadWord(s + 7, w.log, unused), true;
    return false;
}

inline float Amplitude(float db) {
    return std::isfinite(db) ? std::pow(10.0f, std::clamp(db, -40.0f, 12.0f) / 20.0f) : 1.0f;
}
// A small random number of its own (xorshift), never 0.
inline uint32_t Next(uint32_t& seed) {
    if (!seed)
        seed = 0x9E3779B9u;
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    return seed;
}
inline float Within(uint32_t& seed, float low, float high) {
    return low + (high - low) * static_cast<float>(Next(seed) % 10001u) / 10000.0f;
}
// One of n takes, never the last one again (n 1: always 0).
inline int Take(int n, int last, uint32_t& seed) {
    if (n <= 1)
        return 0;
    if (last < 0 || last >= n)
        return static_cast<int>(Next(seed) % static_cast<uint32_t>(n));
    const int k = static_cast<int>(Next(seed) % static_cast<uint32_t>(n - 1));
    return k >= last ? k + 1 : k;
}

// ---- The dry click ----
// The game's own balance: in its guns' handling graph the click plays at 0.13 where the deploy's grab (take.wav, at the table's gain) plays at 0.37.
constexpr float kDryDb = -9.1f;
// The M320's, the M1014's and the 870's own clicks ("dry_m320": the same cut, played by their own code since they were built): with drysound on as loud as
// every other gun's; with it off as they were.
inline bool IsDry(const char* name) {
    return name && !std::strncmp(name, "dry_", 4);
}
inline float DryGain(const Words& w) {
    return w.dry ? Amplitude(kDryDb) * w.dryVolume : 1.0f;
}
struct DryIn {
    bool allowed = false;      // on foot, in play (Allowed)
    bool fresh = false;        // a pull that hasn't fired: the one that fired the last round, still held, never clicks
    bool launcher = false;     // the SMAW with no rocket, the Stinger with its aerial down, a spent AT4
    bool gun = false;          // a gun whose trigger the mod minds
    bool chamberEmpty = false; // nothing chambered, its bolt caught back, its belt not laid
    bool magazineOut = false;
    int loaded = -1;           // the game's count, the mod's hidden round with it; -1 not read
};
// A gun with its magazine out and a round still chambered isn't empty (the mod refuses the pull only so the game doesn't reload by itself): silent.
inline bool DryClick(const DryIn& in) {
    if (!in.allowed || !in.fresh)
        return false;
    if (in.launcher)
        return true;
    return in.gun && (in.chamberEmpty || (!in.magazineOut && in.loaded >= 0 && in.loaded <= 1));
}

// ---- The charging handle ----
constexpr float kLeverHeard = 0.02f;  // m: drawn less, nothing was heard as it was drawn (handmag.cpp's and reload.cpp's own)
constexpr float kM416ToCharge = 0.045f;  // m: the M416's chambers drawn this far (reload.cpp's kPullToCharge: the test compares the two)
// A handle let go of short of chambering, its bolt springing home: how loud its gun's own bolt clip plays (dB; the shorter the draw, the softer), or none
// (NaN): not drawn far enough to be heard, far enough to chamber (that clack is the hands' own, as ever), or its bolt caught back (nothing springs home).
inline float ShortClackDb(float drawn, bool chambers, bool caught = false) {
    if (chambers || caught || !(drawn > kLeverHeard))
        return std::numeric_limits<float>::quiet_NaN();
    return -14.0f + 8.0f * std::clamp((drawn - kLeverHeard) / 0.05f, 0.0f, 1.0f);
}
// The clips the leversound's volume goes for: every charging handle's, bolt's and fore-end's ("lever_an94", "bolt", "notch_ump45", "pump_back_r870").
inline bool IsLever(const char* name) {
    if (!name)
        return false;
    for (const char* part : {"lever", "bolt", "notch", "pump"})
        if (const size_t n = std::strlen(part); !std::strncmp(name, part, n) && (!name[n] || name[n] == '_'))
            return true;
    return false;
}
// A fresh magazine touching the old one too gently to knock it out: the gun's own strike where its reload has one alone, else its magazine's kind's knock.
constexpr float kTouchDb = -10.0f;
struct Clip {
    const char* format = "";  // of one %d (the take), or a whole name (takes 1)
    int takes = 1;
};
inline Clip TouchClip(const char* shape) {
    if (shape && !std::strcmp(shape, "an94"))
        return {"mag_touch_an94", 1};
    if (shape && !std::strcmp(shape, "aek971"))
        return {"mag_touch_aek971", 1};
    switch (magsound::Of(shape)) {
    case magsound::Stuff::kPlastic: return {"hit_plastic_v%d_loose", 6};
    case magsound::Stuff::kCloth: return {"sleeve_v%d", 8};
    default: return {"hit_metal_v%d_loose", 5};
    }
}

// ---- The gear ----
enum class Rustle : uint8_t { kNone, kReach, kSweep, kBody, kRaise };
inline const char* Word(Rustle r) {
    switch (r) {
    case Rustle::kReach: return "a hand at";
    case Rustle::kSweep: return "a swing of";
    case Rustle::kBody: return "the body turned or leant";
    case Rustle::kRaise: return "the sights at the eye";
    default: return "none";
    }
}
constexpr int kTakes = 8;  // of each: rustle_v0-7 (the vest), sleeve_v0-7 (the cloth), aim_v0-7 (the aiming sound)
inline const char* Format(Rustle r) {
    return r == Rustle::kBody ? "rustle_v%d" : r == Rustle::kRaise ? "aim_v%d" : "sleeve_v%d";
}

// The game's own vest heard now: the stick walks (0.4 s after too), a stance's change or a jump (1.5 s: up, down and landed).
struct OwnSound {
    double walkedAt = -1e9, stanceAt = -1e9, jumpAt = -1e9;
    int stance = -1;
    bool Heard(double now, bool walks, int stanceNow, bool jump) {
        if (stanceNow != stance)
            stance = stanceNow, stanceAt = now;
        if (walks)
            walkedAt = now;
        if (jump)
            jumpAt = now;
        return now - walkedAt < 0.4 || now - stanceAt < 1.5 || now - jumpAt < 1.5;
    }
};

struct HandIn {
    bool tracked = false;
    bool empty = false;   // it holds nothing at all (hands::HandEmpty): only an empty hand reaches for a pouch
    float at[3] = {};     // its grip point from the neck point in the body's axes (right, up, forward; m)
};
struct GearIn {
    double now = 0.0;         // s
    bool allowed = false;     // on foot, in play, nothing scripted, no menu
    bool ownSound = false;    // the game rustles by itself now (OwnSound)
    bool sprint = false;      // ... or sprints: nothing at all
    bool ownClip = false;     // a clip of the mod's own began a moment ago (a put-away's rustle, a magazine)
    bool body = false;        // the body is placed (the hands' measures count)
    float neck[3] = {};       // in the room (m)
    float yaw = 0.0f;         // the body's heading (rad)
    HandIn hand[2];
    bool atEye = false;       // the sights at the eye, the gun held by its grip
};
struct GearOut {
    Rustle what = Rustle::kNone;
    int take = 0;
    float db = 0.0f, pitch = 1.0f, pan = 0.0f;
    int hand = -1;            // kReach, kSweep: whose
    const char* place = "";   // kReach: where
    const char* quiet = "";   // what was due and kept quiet, and why ("" nothing was)
};

struct Zone {
    const char* name;
    holster::Egg egg;
};
constexpr int kZones = 8;
// The body's places a hand reaches for, both sides alike (a left-hander's mirrored holsters are the same eggs).
inline const Zone* Zones() {
    static const holster::Settings s{};
    static const Zone zones[kZones] = {
        {"the right shoulder", s.shoulder},
        {"the left shoulder", holster::Mirrored(s.shoulder)},
        {"the back", s.neck},
        {"the left rib cage", s.rib},
        {"the right rib cage", holster::Mirrored(s.rib)},
        {"the left chest", holster::kLeftChestEgg},
        {"the right chest", holster::Mirrored(holster::kLeftChestEgg)},
        {"the belly", {{ammozone::kBelly[0], ammozone::kBelly[1], ammozone::kBelly[2]},
                       {ammozone::kBellyRadii[0], ammozone::kBellyRadii[1], ammozone::kBellyRadii[2]}}},
    };
    return zones;
}

constexpr float kClear = 0.08f;          // m a hand must have been out of every place, for kClearFor s, before one is reached for afresh
constexpr double kClearFor = 0.15;
constexpr float kReachSpeed = 0.30f;     // m/s at least as it arrives: a hand drifting on a lap is none
constexpr double kReachGap = 0.8;        // s between two of one hand's
constexpr float kSweepLag = 0.32f;       // m a hand is ahead of where it lately was (kSweepOver s): 0.8 m/s kept up, or a 40 cm swing
constexpr double kSweepOver = 0.40, kSweepGap = 2.0;
constexpr double kSweepWaits = 0.30;     // s an empty hand's swing waits: a reach for a shoulder is one until it arrives, and then it's the reach's
constexpr float kLeanLag = 0.13f;        // m the neck point alike, level with the ground (up and down is the game's own crouch)
constexpr float kTurnLag = 0.70f;        // rad the body's heading alike (40 degrees)
constexpr double kBodyOver = 0.60, kBodyGap = 1.6;
constexpr double kRaiseGap = 1.0, kDownFor = 0.25;
constexpr double kAnyGap = 0.40, kSoftGap = 1.0;  // between any two rustles; before a sweep or the body's
constexpr int kMost = 5;                 // in kMostOver s: never a rattle
constexpr double kMostOver = 7.0;
constexpr double kSettle = 0.5;          // s in play before the first
constexpr float kReachDb = -12.0f, kSweepDb = -16.0f, kBodyDb = -13.0f;  // (the clips' loudest 10 ms is -20 dB: the fastest reach's, 5 dB over this,
                                         // as loud as the put-away's stow.wav, -27; none louder)
constexpr float kRaiseDb = -6.3f;        // the game's own balance: 0.18 where the deploy's grab plays at 0.37

struct HandTrack {
    bool had = false;
    float last[3] = {}, ref[3] = {};
    float speed = 0.0f;       // smoothed over about 0.06 s
    double clearSince = -1.0; // out of every place since (-1 in one)
    bool armed = false;
    double reachAt = -1e9, sweepAt = -1e9;
    double sweepDue = -1.0;   // an empty hand's swing heard then, unless it arrives at a place first (-1 none)
    float sweepLoud = 0.0f;
};
struct Gear {
    HandTrack hand[2];
    double lastNow = -1.0, inPlaySince = -1.0;
    bool hadBody = false;
    float neckLast[3] = {}, neckRef[3] = {}, yawLast = 0.0f, yawRef = 0.0f;
    double bodyAt = -1e9, bodyWait = kBodyGap;
    bool atEyeWas = false;
    double downSince = -1e9, raiseAt = -1e9;
    double anyAt = -1e9;
    double played[kMost] = {-1e9, -1e9, -1e9, -1e9, -1e9};
    int playedNext = 0;
    int lastTake[3] = {-1, -1, -1};  // the vest's, the sleeves', the aiming sound's
    uint32_t seed = 0;
};

inline bool Finite3(const float* v) {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}
inline float Apart3(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}
inline float Wrap(float a) {
    constexpr float kPi = 3.14159265f;
    return a - 2.0f * kPi * std::round(a / (2.0f * kPi));
}
// Everything measured forgotten (its gaps and takes kept): not in play, a recenter, a hitch.
inline void Forget(Gear& g) {
    for (HandTrack& h : g.hand)
        h.had = false, h.armed = false, h.clearSince = h.sweepDue = -1.0, h.speed = 0.0f;
    g.hadBody = false;
    g.atEyeWas = true;  // (sights already at the eye as play comes back: no raise)
    g.downSince = -1e9;
}

// One frame: at most one rustle.
inline GearOut Step(Gear& g, const GearIn& in) {
    GearOut out;
    const double dt = g.lastNow >= 0.0 ? in.now - g.lastNow : -1.0;
    g.lastNow = in.now;
    if (!in.allowed || !(dt > 0.0) || dt > 0.25) {
        Forget(g);
        if (!in.allowed)
            g.inPlaySince = -1.0;
        return out;
    }
    if (g.inPlaySince < 0.0)
        g.inPlaySince = in.now;
    const float step = static_cast<float>(dt);

    Rustle want = Rustle::kNone;
    float loud = 0.0f;  // 0-1: how fast, for its level
    // The body: ahead of where it lately was (the reference follows, kBodyOver s behind).
    bool bodyMoved = false;
    if (!in.body || !Finite3(in.neck) || !std::isfinite(in.yaw)) {
        g.hadBody = false;
    } else {
        const float across = g.hadBody ? std::hypot(in.neck[0] - g.neckLast[0], in.neck[2] - g.neckLast[2]) : 0.0f;
        const float turned = g.hadBody ? std::fabs(Wrap(in.yaw - g.yawLast)) : 0.0f;
        if (!g.hadBody || across > 0.20f || turned > 0.6f) {  // (a recenter, tracking found again: no movement of his)
            std::memcpy(g.neckRef, in.neck, sizeof(g.neckRef));
            g.yawRef = in.yaw;
            for (HandTrack& h : g.hand)
                h.had = false;
        } else {
            const float share = 1.0f - static_cast<float>(std::exp(-dt / kBodyOver));
            for (int i = 0; i < 3; ++i)
                g.neckRef[i] += (in.neck[i] - g.neckRef[i]) * share;
            g.yawRef = Wrap(g.yawRef + Wrap(in.yaw - g.yawRef) * share);
        }
        g.hadBody = true;
        std::memcpy(g.neckLast, in.neck, sizeof(g.neckLast));
        g.yawLast = in.yaw;
        const float lean = std::hypot(in.neck[0] - g.neckRef[0], in.neck[2] - g.neckRef[2]) / kLeanLag;
        const float turn = std::fabs(Wrap(in.yaw - g.yawRef)) / kTurnLag;
        if (std::fmax(lean, turn) >= 1.0f) {
            bodyMoved = true;
            loud = std::clamp(std::fmax(lean, turn) - 1.0f, 0.0f, 1.0f);
            std::memcpy(g.neckRef, in.neck, sizeof(g.neckRef));
            g.yawRef = in.yaw;
        }
    }
    // The hands: an empty one arriving at a place from well outside every one; any, swung.
    int reach = -1, sweep = -1;
    const char* place = "";
    float reachLoud = 0.0f, sweepLoud = 0.0f;
    for (int s = 0; s < 2; ++s) {
        HandTrack& h = g.hand[s];
        const HandIn& hand = in.hand[s];
        if (!in.body || !hand.tracked || !Finite3(hand.at)) {
            h.had = false, h.armed = false, h.clearSince = h.sweepDue = -1.0;
            continue;
        }
        if (!h.had || Apart3(hand.at, h.last) > 0.30f) {  // (found again elsewhere: no swing)
            h.had = true, h.armed = false, h.clearSince = h.sweepDue = -1.0, h.speed = 0.0f;
            std::memcpy(h.last, hand.at, sizeof(h.last));
            std::memcpy(h.ref, hand.at, sizeof(h.ref));
        }
        const float now = Apart3(hand.at, h.last) / step;
        h.speed += (now - h.speed) * (1.0f - static_cast<float>(std::exp(-dt / 0.06)));
        std::memcpy(h.last, hand.at, sizeof(h.last));
        const float share = 1.0f - static_cast<float>(std::exp(-dt / kSweepOver));
        for (int i = 0; i < 3; ++i)
            h.ref[i] += (hand.at[i] - h.ref[i]) * share;
        const Zone* zones = Zones();
        int inside = -1;
        bool clear = true;
        for (int z = 0; z < kZones; ++z) {
            if (inside < 0 && holster::Size(zones[z].egg, hand.at) < 1.0f)
                inside = z;
            clear = clear && holster::Size(zones[z].egg, hand.at, kClear) >= 1.0f;
        }
        if (!clear)
            h.clearSince = -1.0;
        else if (h.clearSince < 0.0)
            h.clearSince = in.now;
        if (clear && in.now - h.clearSince >= kClearFor)
            h.armed = true;
        if (inside >= 0 && h.armed) {
            h.armed = false;
            h.sweepDue = -1.0;
            if (hand.empty && h.speed >= kReachSpeed && in.now - h.reachAt >= kReachGap && reach < 0) {
                reach = s, place = zones[inside].name;
                reachLoud = std::clamp((h.speed - kReachSpeed) / 1.5f, 0.0f, 1.0f);
            }
        }
        if (Apart3(hand.at, h.ref) >= kSweepLag) {
            std::memcpy(h.ref, hand.at, sizeof(h.ref));
            if (h.sweepDue < 0.0 && in.now - h.sweepAt >= kSweepGap) {
                h.sweepLoud = std::clamp((h.speed - 0.8f) / 2.0f, 0.0f, 1.0f);
                h.sweepDue = hand.empty ? in.now + kSweepWaits : in.now;
            }
        }
        if (h.sweepDue >= 0.0 && in.now >= h.sweepDue) {
            h.sweepDue = -1.0;
            sweep = s, sweepLoud = h.sweepLoud;
        }
    }
    // The sights come up to the eye, from away a moment at least.
    bool raise = false;
    if (in.atEye) {
        raise = !g.atEyeWas && in.now - g.downSince >= kDownFor && in.now - g.raiseAt >= kRaiseGap;
        g.atEyeWas = true;
    } else {
        if (g.atEyeWas)
            g.downSince = in.now;
        g.atEyeWas = false;
    }

    // One of them, the plainest first; the soft ones keep further off everything.
    if (raise)
        want = Rustle::kRaise, loud = 0.5f;
    else if (reach >= 0)
        want = Rustle::kReach, loud = reachLoud, out.hand = reach, out.place = place;
    else if (bodyMoved)
        want = Rustle::kBody;
    else if (sweep >= 0)
        want = Rustle::kSweep, loud = sweepLoud, out.hand = sweep;
    if (want == Rustle::kNone)
        return out;
    const bool soft = want == Rustle::kBody || want == Rustle::kSweep;
    const char* quiet = "";
    if (in.now - g.inPlaySince < kSettle)
        quiet = "play has only just begun";
    else if (in.sprint)
        quiet = "sprinting: the game's own vest is heard";
    else if (soft && in.ownSound)
        quiet = "the game rustles by itself (walking, a stance's change, a jump)";
    else if (soft && in.ownClip)
        quiet = "a clip of the mod's own a moment ago";
    else if (in.now - g.anyAt < (soft ? kSoftGap : kAnyGap))
        quiet = "just after another";
    else if (want == Rustle::kBody && in.now - g.bodyAt < g.bodyWait)
        quiet = "just after the body's last";
    else if (in.now - g.played[g.playedNext] < kMostOver)
        quiet = "enough of them lately";
    if (*quiet) {
        out.what = want;
        out.quiet = quiet;
        return out;
    }
    g.anyAt = in.now;
    g.played[g.playedNext] = in.now;
    g.playedNext = (g.playedNext + 1) % kMost;
    if (want == Rustle::kRaise)
        g.raiseAt = in.now;
    else if (want == Rustle::kReach)
        g.hand[reach].reachAt = g.hand[reach].sweepAt = in.now;
    else if (want == Rustle::kSweep)
        g.hand[sweep].sweepAt = in.now;
    else
        g.bodyAt = in.now, g.bodyWait = kBodyGap + Within(g.seed, 0.0f, 1.0f);
    const int kind = want == Rustle::kBody ? 0 : want == Rustle::kRaise ? 2 : 1;
    g.lastTake[kind] = Take(kTakes, g.lastTake[kind], g.seed);
    out.what = want;
    out.take = g.lastTake[kind];
    const float base = want == Rustle::kReach ? kReachDb : want == Rustle::kSweep ? kSweepDb : want == Rustle::kBody ? kBodyDb : kRaiseDb;
    out.db = base + (want == Rustle::kRaise ? 0.0f : 4.0f * loud) + Within(g.seed, -1.0f, 1.0f);
    out.pitch = Within(g.seed, 0.95f, 1.05f);
    // (His own body's: hardly off the middle. The aiming sound and the vest in it, as the reloads.)
    out.pan = out.hand >= 0 ? std::clamp(in.hand[out.hand].at[0] * 0.8f, -0.3f, 0.3f) : 0.0f;
    return out;
}

}  // namespace gearrules
