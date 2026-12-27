#pragma once
// The Great Destroyer (SP_Finale) past the train: what the grips, the hands and the pistol do at the moments nothing else answers. The rules alone, pure
// (no game calls, no logs), so tools/finaletest.cpp runs them; src/finalerun.cpp gives them the game (docs/research/great-destroyer.md).
//
//   jumpgrips   The game's jump prompts by either grip, beside the right stick's click (A never jumps). The window's (a use point on Jump, 2.0 m, one press)
//               and the train's (Street's sequence listens for Jump from 13.5 s to 24.0 s, and only from the gap between the cars). 1, the default:
//               those two. 2: every scripted jump prompt of any level (the bank's climbs, the sniper's wall, the other trains). 0: the stick alone.
//               Told by what the game itself awaits (its live trigger on Jump, its targeted use point's action): never by a guess at the scene.
//   mashcarry   A fist fight's mash (the last fight's Space, ten presses before its animation ends): a squeeze taps on 0.9 s after its let-go, so
//               somebody who squeezes slowly presses as often as somebody who holds. A single quick-time event the game wants tapped likewise
//               (the grip icon's [TAP GRIP]: Semper Fidelis' hanging from the train, lost at two squeezes a second, 7 tries of 7, 2026-12-22).
//               1 the default, 0 off.
//   climbkey    A climb on the game's Throttle (the manhole's): the stick pushed 0.7 s and the game showing no push of it: W goes down as well. 1 the
//               default, 0 off.
//   climbhands  That climb hand over hand: a grip squeezed takes a rung, pulled down he climbs. 0 the default.
//   ridepistol  The car ride's M9: its rounds the game's own and no reload by hand (the ride gives its rounds only to a pistol it sees empty). 1: from
//               the climb on. 2: only once the mod counts it and none is left in it (the one case that goes wrong), from there to the next life. 0 the
//               default: never.
//   flasheyes   A white-out (flashbangs) in one eye's picture only put into the other as well (flasheyes.h). 0 the default; 2 measures and says, changes
//               nothing.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "ladder.h"
#include "qte.h"
#include "qtefight.h"
#include "qtelist.h"
#include "weaponwords.h"

namespace finale {

// ---- The words ----

constexpr int kJumpGrips = 1;       // on: the window and the train are lost by whoever squeezes a grip there, as at every other prompt
constexpr bool kMashCarry = true;   // on: the last fight is lost by a slow squeezer
constexpr bool kClimbKey = true;    // on: a climb the stick doesn't reach never ends
constexpr bool kClimbHands = false;
constexpr int kRidePistol = 0;      // (2 is the one to flip it to: it acts only where the pistol would stay without a round to the ride's end)
constexpr int kFlashEyes = 0;

struct Words {
    int jumpGrips = kJumpGrips;
    bool mashCarry = kMashCarry, climbKey = kClimbKey, climbHands = kClimbHands;
    int ridePistol = kRidePistol, flashEyes = kFlashEyes;
};

// One line of weapon.txt: true when it's one of these words' (the word alone: 1).
inline bool ReadLine(const char* line, Words& w) {
    const struct {
        const char* word;
        int* number;
        bool* flag;
        int most;
    } kWords[] = {
        {"jumpgrips", &w.jumpGrips, nullptr, 2},     {"mashcarry", nullptr, &w.mashCarry, 1},   {"climbkey", nullptr, &w.climbKey, 1},
        {"climbhands", nullptr, &w.climbHands, 1},   {"ridepistol", &w.ridePistol, nullptr, 2}, {"flasheyes", &w.flashEyes, nullptr, 2},
    };
    for (const auto& k : kWords) {
        const char* at = weaponwords::WordAt(line, k.word);
        if (!at)
            continue;
        int v = 1;
        if (sscanf_s(at + std::strlen(k.word), "%d", &v) != 1)
            v = 1;
        if (k.number)
            *k.number = std::clamp(v, 0, k.most);
        else
            *k.flag = v != 0;
        return true;
    }
    return false;
}

// The whole file: a word without its line is its default.
inline Words ReadText(const char* text) {
    Words w;
    while (text && *text) {
        const char* end = std::strchr(text, '\n');
        const size_t length = end ? static_cast<size_t>(end - text) : std::strlen(text);
        char line[256];
        const size_t n = (std::min)(length, sizeof(line) - 1);
        std::memcpy(line, text, n);
        line[n] = 0;
        ReadLine(line, w);
        text = end ? end + 1 : nullptr;
    }
    return w;
}

// ---- What a live trigger is: its entity bus's blueprint by its name ----

// The first live trigger (or one whose add isn't applied yet) that listens for this action; its bus.
inline uint32_t LiveOf(const qtelist::List& list, uint32_t action, uint32_t& bus) {
    bus = 0;
    if (list.status != qtelist::Status::kOk)
        return 0;
    for (int i = 0; i < list.count; ++i)
        if (list.at[i].action == action) {
            bus = list.at[i].bus;
            return list.at[i].entity;
        }
    return 0;
}

// The name of the blueprint a bus was made from ("Levels/SP_Finale/Street_SUB"; a prefab's its own): the bus's info, its blueprint, the name.
template <class Reader>
bool BusName(const Reader& read, uint32_t bus, char* name, int size) {
    if (size > 0)
        name[0] = 0;
    uint32_t info = 0, blueprint = 0, text = 0;
    return qtelist::Pointer(bus) && read(bus + qtefight::kBusInfo, &info, 4) && qtelist::Pointer(info) && read(info + qtefight::kInfoBlueprint, &blueprint, 4) &&
           qtelist::Pointer(blueprint) && read(blueprint + qtefight::kBlueprintName, &text, 4) && qtefight::ReadText(read, text, name, size);
}

inline char Low(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}
inline bool Begins(const char* text, const char* with) {
    for (; *with; ++text, ++with)
        if (Low(*text) != Low(*with))
            return false;
    return true;
}
inline bool Contains(const char* text, const char* what) {
    for (; *text; ++text)
        if (Begins(text, what))
            return true;
    return false;
}

// ---- The jumps ----

constexpr int kUseJump = 12;  // a use point's action, the game's Jump (qtelist.h's 0x0C: the same enum)

// Where the train's jump is taken from: the game's own box (3A0B; its gate CC64 is open while he stands in it, and it draws its SPACE exactly then).
// Pressed anywhere else the key does no jump, takes the objective's marker off and one of its soldiers out: so a grip presses only here.
struct Box {
    float centre[3], half[3];
};
constexpr Box kGap{{1386.7468f, 68.3232f, 1010.8848f}, {3.4583f, 1.3903f, 1.7400f}};
constexpr float kGapSide = 0.35f;   // m past it along the ground: he is a body, not a point
constexpr float kGapUnder = 1.0f;   // m under it: his place is read at his feet, and the box may be asked with the middle of him
constexpr float kGapOver = 0.3f;
constexpr float kWindow[3] = {1405.4f, 81.6f, 1049.8f};  // the window's use point
constexpr float kWindowNear = 1.5f;

// How far outside the gap a place is (m, 0 inside).
inline float OffGap(const float* feet) {
    float off[3];
    for (int i = 0; i < 3; ++i) {
        const float d = feet[i] - kGap.centre[i];
        if (!std::isfinite(d))
            return 1e9f;
        const float over = kGap.half[i] + (i == 1 ? (d < 0.0f ? kGapUnder : kGapOver) : kGapSide);
        off[i] = (std::max)(0.0f, std::fabs(d) - over);
    }
    return std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]);
}

enum class Jump : uint8_t {
    kNone,      // no jump of the game's awaited here
    kWindow,    // the window's prompt
    kTrain,     // the train's, from the gap
    kTrainOut,  // the train's, him outside the gap: no press
    kOther,     // another level's ("jumpgrips 2")
};
inline const char* JumpName(Jump j) {
    switch (j) {
    case Jump::kWindow: return "the jump out of the window";
    case Jump::kTrain:
    case Jump::kTrainOut: return "the jump onto the train";
    case Jump::kOther: return "a scripted jump";
    default: return "no jump";
    }
}

struct JumpIn {
    int word = 0;
    bool taken = false;      // a quick-time key or a fight's prompt is up (or can't be told): theirs alone
    bool trigger = false;    // the game's input triggers have one on play's Jump
    const char* level = "";  // ... its bus's name, "" not read
    bool feet = false;       // the soldier's place read
    float at[3] = {};
    bool use = false;        // a use point is targeted (its prompt up)
    bool enabled = false;
    int action = -1;
    float hold = 0.0f;
    unsigned uses = 0, mostUses = 0;
    const char* sid = "";
    bool world = false;
    float point[3] = {};
};

inline Jump JumpNow(const JumpIn& in) {
    if (!in.word || in.taken)
        return Jump::kNone;
    if (in.use && in.enabled && in.action == kUseJump && !(in.hold > 0.0f) && (!in.mostUses || in.uses < in.mostUses)) {
        const float d[3] = {in.point[0] - kWindow[0], in.point[1] - kWindow[1], in.point[2] - kWindow[2]};
        const bool there = in.world && std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) < kWindowNear;
        if ((Contains(in.sid, "SP_FINALE") && Contains(in.sid, "JUMP")) || there)
            return Jump::kWindow;
        if (in.word >= 2)
            return Jump::kOther;
    }
    if (in.trigger && !Contains(in.level, "Credits")) {  // (the credits' leaves them: never by a grip at rest)
        const float off = in.feet ? OffGap(in.at) : 0.0f;
        const bool street = Begins(in.level, "Levels/SP_Finale/Street");
        if (street || (in.feet && !(off > 0.0f)))
            return off > 0.0f ? Jump::kTrainOut : Jump::kTrain;
        if (in.word >= 2)
            return Jump::kOther;
    }
    return Jump::kNone;
}
constexpr bool Presses(Jump j) {
    return j == Jump::kWindow || j == Jump::kTrain || j == Jump::kOther;
}

// In a scripted moment the game's play Jump is awaited as a quick-time key is (qtelist.h's Awaited), so its Space is in the frame's keys already (the look
// turned by the game on the street is one, with no gun in his hand). Awaited alone and by no quick-time action proper, it's the jump's all the same: by
// the rule above, from the gap alone and once a squeeze.
constexpr bool OwnJump(bool trigger, unsigned await, unsigned proper) {
    return trigger && (await & qte::kKeysV2) == qte::kKeySpace && !(proper & qte::kKeySpace);
}
// The frame's keys by it: the jump's Space put in (jumpKey), or, in there by itself, taken out while he stands outside the gap.
struct JumpKeys {
    unsigned await = 0, hold = 0;
    unsigned jumpKey = 0;  // of await, what the jump put in: no quick-time event's
    bool press = false;    // the Space is a jump's: once a squeeze
};
constexpr JumpKeys KeysBy(Jump j, bool own, unsigned await, unsigned hold) {
    JumpKeys k{await, hold, 0, Presses(j)};
    if (k.press && !own)
        k.await |= qte::kKeySpace, k.jumpKey = qte::kKeySpace;
    else if (own && j == Jump::kTrainOut)
        k.await &= ~qte::kKeySpace, k.hold &= ~qte::kKeySpace;
    return k;
}

// ---- The mash ----

constexpr unsigned long long kCarryMs = 900;  // a squeeze a second is enough

struct Carry {
    unsigned long long until[2] = {};
};
// Each frame, before the grips' step: in a mash's prompt a grip let go of stays squeezed as the step sees it till kCarryMs on. True while one is so.
inline bool StepCarry(Carry& c, bool mash, bool unknown, unsigned long long now, const bool* read, float* squeeze) {
    if (!mash) {
        if (!unknown)  // (a frame the fight couldn't be read: as it was)
            c = Carry{};
        return false;
    }
    bool carried = false;
    for (int h = 0; h < 2; ++h) {
        if (read[h] && squeeze[h] > qte::kPress) {
            c.until[h] = now + kCarryMs;
        } else if (read[h] && now < c.until[h] && c.until[h] - now <= kCarryMs) {
            squeeze[h] = 1.0f;
            carried = true;
        }
    }
    return carried;
}

// A single quick-time event (no fight's prompt) that wants its key tapped (tap: the grip icon shows [TAP GRIP], by the game's own clip or a press that didn't end
// it), with a key of the grips' awaited: a mash as a fight's is.
inline bool SingleTap(bool tap, bool prompt, bool unknown, unsigned awaited) { return tap && !prompt && !unknown && (awaited & qte::kKeysV2) != 0; }
// Such an event is mostly known for one only once a press didn't end it (gripicon.h kStillWanted, 0.35 s on), a quick squeeze let go of by then: it taps on from
// its own let-go all the same. Each frame, right before StepEase. one: a single's key awaited, tapped or not known to be yet.
struct SingleCarry {
    unsigned long long last[2] = {};
    bool was = false;
};
inline void StepSingle(SingleCarry& s, Carry& c, bool one, bool single, bool unknown, unsigned long long now, const bool* read, const float* squeeze) {
    if (unknown)
        return;
    for (int h = 0; h < 2; ++h) {
        if (!one)
            s.last[h] = 0;
        else if (read[h] && squeeze[h] > qte::kPress)
            s.last[h] = now;
        if (single && !s.was && s.last[h])
            c.until[h] = s.last[h] + kCarryMs;
    }
    s.was = single;
}

// The frame's squeezes and taps before the grips' step (finalerun::Ease): a jump once a squeeze, however long it's held; a fight's mash carried on where the
// step taps again by itself (in.mash as qte::TapRule made it: "qtemash 0", one tap a squeeze, carries nothing, or a squeeze's let-go would never be seen).
inline bool StepEase(Carry& c, bool word, bool jump, bool prompt, bool promptMash, bool unknown, qte::In& in) {
    if (jump)
        in.mash = false;
    return word && StepCarry(c, prompt && promptMash && in.mash, unknown, in.nowMs, in.read, in.squeeze);
}

// ---- The climb out of the sewer ----

constexpr const char* kSewerClimb = "Levels/SP_Finale/Prefabs/anim/ClimbUp_Sewer";

// W beside the stick: the stick pushed for kKeyAfter and the game's Throttle showing nothing of it all that while. Down till the push ends.
constexpr float kPushed = 0.3f, kSeen = 0.05f, kKeyAfter = 0.7f;
struct ClimbKey {
    float pushed = 0.0f;
    bool down = false;
};
inline bool StepClimbKey(ClimbKey& k, bool climb, float forward, bool seenRead, float seen, float dt) {
    if (!climb || !(forward > kPushed)) {
        k = ClimbKey{};
        return false;
    }
    if (k.down)
        return true;
    if (seenRead && seen > kSeen) {
        k.pushed = 0.0f;
        return false;
    }
    k.pushed += std::clamp(dt, 0.0f, 0.1f);
    k.down = k.pushed >= kKeyAfter;
    return k.down;
}

// Hand over hand: the ladder's rungs (ladder::StepHands) on a ladder made up of the climb. He is as far up it as the game's Throttle has carried him (the
// climb's time is that Throttle's sum, so it runs as fast as it is pushed), and the hands' pull is given as that Throttle. He never sinks: a hand moved up
// again holds him where he is.
struct ClimbHands {
    ladder::Hands hands;
    float up = 0.0f, given = 0.0f;
    bool on = false;
};
struct ClimbHand {
    bool tracked = false, read = false, free = false;
    float at[3] = {};
    float squeeze = 0.0f;
};
inline float StepClimbHands(ClimbHands& s, const ClimbHand* hand, float stick, bool seenRead, float seen, float dt, ladder::HandsOut& out) {
    if (!s.on)
        s = ClimbHands{}, s.on = true;
    dt = std::isfinite(dt) ? std::clamp(dt, 0.0f, 0.1f) : 0.0f;
    s.up += std::clamp(seenRead && std::isfinite(seen) ? seen : s.given, 0.0f, 1.0f) * ladder::kSpeed * dt;
    ladder::Read r;
    r.ok = r.climbing = true;
    r.miss = ladder::Miss::kNone;
    r.state = ladder::kClimbing;
    r.phase = ladder::kClimb;
    r.up = s.up;
    r.height = 100.0f;
    ladder::HandsIn in;
    in.dt = dt;
    for (int h = 0; h < 2; ++h) {
        ladder::HandIn& to = in.hand[h];
        to.tracked = hand[h].tracked, to.read = hand[h].read, to.free = hand[h].free;
        std::memcpy(to.at, hand[h].at, sizeof(to.at));
        to.squeeze = hand[h].squeeze;
    }
    // (No belly or chest to keep clear of on this one: his holsters and pouches are the game's here.)
    const float clear = 10.0f;
    in.neck[0] = hand[0].at[0] + clear, in.neck[1] = hand[0].at[1] + clear, in.neck[2] = hand[0].at[2] + clear;
    out = ladder::StepHands(s.hands, in, r);
    s.given = std::clamp((std::max)(std::isfinite(stick) ? stick : 0.0f, out.climb), 0.0f, 1.0f);
    return stick < 0.0f && !(out.climb > 0.0f) ? stick : s.given;
}

// ---- The car ride's pistol ----

// From the climb out of the sewer (the game's own trigger, by its prefab's name) to the next life: every gun is taken 2 s into the climb but an M9 set to no
// rounds, and the ride (45 s) gives it its rounds when it sees the pistol empty. The mod's count, kept a round above the player's, never showed it empty.
struct Ride {
    bool on = false;
    unsigned life = 0;
    int bare = 0;       // looks in a row that found it without a round
    bool left = false;  // the game's own from then to the next life ("ridepistol 2")
};
inline bool StepRide(Ride& r, bool sewerClimb, unsigned life) {
    if (r.on && life != r.life)
        r = Ride{};
    if (sewerClimb)
        r.on = true, r.life = life;
    return r.on;
}

// "ridepistol 2" tells the case by itself, ten looks a second: the mod counts the pistol (counted: the game's own count has its hidden round in it, so the
// ride never sees it empty, and takes back what the ride would give) and none is left in it. True as it's left to the game. While the game plays the ride
// with its own arms the mod counts nothing, and nothing is done.
constexpr int kBareLooks = 3;
inline bool StepBare(Ride& r, bool counted, int loaded) {
    r.bare = r.on && counted && loaded >= 0 && loaded <= 1 ? r.bare + 1 : 0;
    if (r.left || r.bare < kBareLooks)
        return false;
    r.left = true;
    return true;
}
constexpr bool RideLeft(const Ride& r, int word) {
    return r.on && (word == 1 || (word >= 2 && r.left));
}

// ---- A white-out in one eye alone ----

// Each eye's own picture's brightness (0 to 1, the mean over it), as they went onto the window. The two eyes see one scene from 6 cm apart: nothing makes
// their means differ by kFlashApart but an effect that only one of them got. How much white goes over the darker one, so its mean is the brighter one's.
constexpr float kFlashBright = 0.6f, kFlashFull = 0.7f, kFlashApart = 0.12f, kFlashWhole = 0.2f;
inline float FlashLift(float own, float other) {
    if (!std::isfinite(own) || !std::isfinite(other) || other < kFlashBright || other - own <= kFlashApart || own >= 1.0f)
        return 0.0f;
    const float all = (std::min)(1.0f, (other - own) / (1.0f - own));  // (in over a little range of both, never a step: a flash fades through them)
    return all * std::clamp((other - own - kFlashApart) / (kFlashWhole - kFlashApart), 0.0f, 1.0f) *
           std::clamp((other - kFlashBright) / (kFlashFull - kFlashBright), 0.0f, 1.0f);
}

// One flash for the log: from the first bright picture to the last.
struct FlashTale {
    bool on = false;
    int pictures = 0, apart = 0;
    float most[2] = {}, gap = 0.0f, gapOwn = 0.0f, gapOther = 0.0f;
};
constexpr float kFlashTell = 0.7f;  // either eye's mean past this begins one
// True as one ends: the tale is whole in out.
inline bool StepFlash(FlashTale& t, float left, float right, FlashTale& out) {
    const float brightest = (std::max)(left, right);
    if (!(brightest >= (t.on ? kFlashBright : kFlashTell))) {
        const bool ended = t.on;
        if (ended)
            out = t;
        t = FlashTale{};
        return ended;
    }
    t.on = true;
    ++t.pictures;
    t.most[0] = (std::max)(t.most[0], left), t.most[1] = (std::max)(t.most[1], right);
    const float gap = std::fabs(left - right);
    t.apart += gap > kFlashApart;
    if (gap > t.gap)
        t.gap = gap, t.gapOwn = left, t.gapOther = right;
    return false;
}


// The view after a flash: each eye's picture is toned by an exposure of its own (docs/research/eye-effects.md), so an eye that had more of the white comes
// back later. Each eye's mean over the last second of three after it, and whether they are apart. Every other pass a flash can change works on the eye's
// own picture alike.
constexpr int kAfterPictures = 216, kAfterMean = 72;
constexpr float kAfterApart = 0.15f;  // of the brighter's (a hand or a gun nearer one eye makes some hundredths)
struct AfterFlash {
    int left = 0;  // pictures still to come
    int count = 0;
    double sum[2] = {};
};
inline bool StepAfter(AfterFlash& a, bool ended, bool flash, float left, float right, float* mean) {
    if (ended || flash) {  // (another one begun: that one's end is told instead)
        a = AfterFlash{};
        a.left = ended ? kAfterPictures : 0;
        return false;
    }
    if (!a.left)
        return false;
    if (a.left-- <= kAfterMean)
        a.sum[0] += left, a.sum[1] += right, ++a.count;
    if (a.left)
        return false;
    mean[0] = static_cast<float>(a.sum[0] / a.count), mean[1] = static_cast<float>(a.sum[1] / a.count);
    return true;
}
inline bool AfterApart(const float* mean) {
    return std::fabs(mean[0] - mean[1]) > (std::max)(kAfterApart * (std::max)(mean[0], mean[1]), 0.02f);
}

// A fade to black (the car ride's, two of them after the rocket): from the first picture that is black in an eye to the last. Apart: the other still shows
// its scene.
constexpr float kDarkTell = 0.012f, kDarkOver = 0.03f, kDarkApart = 0.08f;
struct FadeTale {
    bool on = false;
    int pictures = 0, apart = 0;
    float gap = 0.0f;
    int eye = 0;  // the black one there
};
inline bool StepFade(FadeTale& t, float left, float right, FadeTale& out) {
    const float darkest = (std::min)(left, right);
    if (!(darkest <= (t.on ? kDarkOver : kDarkTell))) {
        const bool ended = t.on;
        if (ended)
            out = t;
        t = FadeTale{};
        return ended;
    }
    t.on = true;
    ++t.pictures;
    const float gap = std::fabs(left - right);
    t.apart += gap > kDarkApart;
    if (gap > t.gap)
        t.gap = gap, t.eye = left < right ? 0 : 1;
    return false;
}

}  // namespace finale
