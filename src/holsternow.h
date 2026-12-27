#pragma once
// A gun out of a holster is in the hand in the very picture of the squeeze (weapon.txt "holsternow 0/1", on without a line).
//
// Drawn from a shoulder, the neck or the hip, or picked with the D-pad or Y, a gun came with the game's own switch: its key, the game's slot 50 to 100 ms on,
// its first picture 0.32 to 0.35 s after the squeeze (owner's logs of 2026-12-22), the hand empty or on the old gun till then. The guns off the floor have had
// the cure since floorgrab.h: the mod keeps each gun's last draws (gunhost.h) and can draw them at a hand by itself. So here:
//
//   - the squeeze (or the pick) that sends the game its key shows the gun asked for in that hand in the same picture, by its kept draws, in both eyes, its
//     sight, silencer and magazine as it was put away; the hand is on that gun's own grip;
//   - every draw of the game's own weapon is left out meanwhile (HandTargets::stowed), the old gun's as the new one's first ones: one gun in every picture;
//   - the frame the game's own gun is the one in the hands, it's drawn there and the kept one no more: the same place, so nothing jumps;
//   - refused by the game, called off (the hand opened), a scene, a load: the kept one goes at once, and what the hands had is there again;
//   - the trigger never fires the game's old gun meanwhile. Pulled in that time, it's owed: pressed for the player as soon as the gun is his, till the first
//     round leaves (Trigger).
//
// A gun with nothing kept (never yet in the hands since the level was loaded) comes as before, with the game's own first picture; it says so in the log.
//
// Pure and header only: hands.cpp's holsternow.inl runs it in the game, tools/holsternowtest.cpp without it.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "gunprofile.h"
#include "handleap.h"
#include "knifehip.h"
#include "togetherpolicy.h"

namespace holsternow {

constexpr bool kOnByDefault = true;
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return togetherpolicy::On(togetherpolicy::Feature::kFloorGuns) && g_on.load(std::memory_order_relaxed); }
// The word, its line taken out of weapon.txt's text (null: no file). True: it changed.
inline bool ReadWord(char* text) {
    const bool on = handleap::TakeWord(text, "holsternow", kOnByDefault);
    return g_on.exchange(on, std::memory_order_relaxed) != on;
}
inline const char* WordLine() {
    return On() ? "Holster now: a gun drawn or picked is in the hand in the picture of the squeeze (weapon.txt holsternow 1, the default)"
                : "Holster now: off, a gun drawn or picked comes with the game's own first picture of it (weapon.txt holsternow 0)";
}

// Kept draws of the two guns drawn on a pose of their own (the M416, the SMAW) and the knife's have a kind of their own, so nothing that asks for a held
// gun's (a gun on the floor) finds them. (Never hostrules::kLooseBit, 0x40000000.)
constexpr uint32_t kOwnBit = 0x10000000;
constexpr uint32_t kKnife = 4380, kMachete = 3990;  // the blades by their colour draws (knifehand.h kDraws), as the guns are by their bodies'
inline bool Blade(uint32_t gun) { return gun == kKnife || gun == kMachete; }
inline uint32_t KeptKind(uint32_t gun) { return gun == gunprofile::kRifleId || gun == gunprofile::kSmawId || Blade(gun) ? gun | kOwnBit : gun; }

// ---- Showing it ----
enum class From : uint8_t { kHolster, kPick, kKnife };  // (kKnife: the knife drawn, or a gun drawn, picked or put back to with it up: knifehip.h's switches)
struct Ask {
    From from = From::kHolster;
    int side = -1;        // the hand it comes into
    int slot = -1;        // the game's slot asked for
    uint32_t gun = 0;     // the gun in it (gunprofile's id; a knife's body)
    uint32_t inHand = 0;  // the game's weapon as it was asked for
};
enum class End : uint8_t { kNone, kTaken, kElsewhere, kRefused, kOpened, kAsleep, kScene, kLife, kLate, kReplaced, kOff, kOther, kStopped };
inline const char* Words(End e) {
    switch (e) {
    case End::kTaken: return "the game's own is in the hand";
    case End::kElsewhere: return "it came to its place, not into the hand";
    case End::kRefused: return "the game refused the switch: what the hand had is back";
    case End::kOpened: return "the hand opened";
    case End::kAsleep: return "free hands asleep";
    case End::kScene: return "a scripted scene began";
    case End::kLife: return "a load or a new life";
    case End::kLate: return "the game never drew it";
    case End::kReplaced: return "another was asked for";
    case End::kOff: return "holsternow 0";
    case End::kOther: return "the game switched to another gun";
    case End::kStopped: return "the mod's hands stopped (a seat, the game's own arms, or switched off)";
    default: return "";
    }
}

struct State {
    bool on = false;
    Ask ask;
    float since = 0.0f;    // s since the squeeze
    float landed = -1.0f;  // ... as the game's slot became the one asked for (-1: not yet)
    float clear = 0.0f;    // s its key has gone unanswered (a moment that holds the key back, the game's reload, counts for nothing: at most kHarmMost of it)
    float harmed = 0.0f;
    int frames = 0;
};

constexpr float kRefusedAfter = 0.35f;  // s: drawback.h's: over 299 switches the slot changed 0.035 to 0.156 s after the key, a refused one never
constexpr float kHarmMost = 1.0f;       // s
constexpr float kDrawnMost = 1.2f;      // s from the slot's change to the game's first picture (measured 0.23 to 0.30): longer, it isn't coming
constexpr float kSettle = 0.25f;        // s: the very gun the hands had asked for again: shown till a switch begun meanwhile is over

// Whether this frame sends a gun into a hand: a draw's key (the holster's first one, not the game's own way of it, nor an away gun taken up again), or a
// pick, into the hand that holds the gun now (the right with none in either). a.gun and a.inHand are the caller's.
struct Seen {
    int key = -1;                  // holster::Result::key
    bool waits = false;            // the holster's wait ...
    int slot = -1, side = -1, presses = 0;
    bool gameWay = false, giveBack = false;
    bool picked = false;           // holster::Frame::picked
    int pickSlot = -1, gameSlot = -1;
    bool held = false, put = false, front = false;  // the gun: by its grip, at its place, by its front alone
    int by = -1;                   // ... its grip's hand
    bool shown = false;            // one is shown now
};
inline bool Asks(const Seen& s, Ask& a) {
    if (s.key >= 0 && s.waits && s.slot == s.key && !s.gameWay && !s.giveBack && s.presses <= 1) {
        a.from = From::kHolster, a.side = s.side, a.slot = s.slot;
        return a.side == 0 || a.side == 1;
    }
    if (s.picked && s.pickSlot >= 0 && (s.pickSlot != s.gameSlot || s.shown) && (s.held || s.put || s.front)) {
        a.from = From::kPick, a.slot = s.pickSlot, a.side = s.held && (s.by == 0 || s.by == 1) ? s.by : 1;
        return true;
    }
    return false;
}

inline bool Shows(const Ask& a, bool kept) {
    return On() && kept && (a.side == 0 || a.side == 1) && a.slot >= 0 && a.gun != 0;
}
inline void Begin(State& s, const Ask& a) {
    s = State{};
    s.on = true;
    s.ask = a;
}

struct In {
    float dt = 0.0f;
    bool awake = false;    // free hands awake, or bridging the switch's pictures without a gun
    bool scene = false, newLife = false;
    int gameSlot = -1;     // the game's own current slot (-1: not read)
    uint32_t gun = 0;      // the gun in the hands as the hands know it
    bool bridged = false;  // ... the last one, kept through the switch's pictures without a gun
    bool drawn = false;    // the game draws that gun now
    bool held = false;     // a hand holds it by its pistol grip ...
    int by = -1;           // ... this one
    bool put = false;      // it's put away at its place
    bool waits = false;    // From::kHolster: the holster's own wait for it is on (its second key, its give-up); kKnife: a gun drawn at its place
    bool keeps = true;     // ... the hand still squeezes
    bool harm = false;     // a moment that holds the game's switch back
};

// Each frame after the hands know who holds what. kNone: shown on.
inline End Step(State& s, const In& in) {
    if (!s.on)
        return End::kNone;
    if (in.dt > 0.0f && std::isfinite(in.dt))
        s.since += in.dt;
    ++s.frames;
    End e = End::kNone;
    const bool same = s.ask.gun == s.ask.inHand;  // (two guns of one kind, or the one just put away asked for again: no change of gun tells it)
    const bool there = in.gameSlot == s.ask.slot;
    if (!there && same && s.landed >= 0.0f && in.gameSlot >= 0 && s.since < kRefusedAfter)
        s.landed = -1.0f, s.clear = 0.0f;  // (asked for back while its slot was still the game's: the switch before it comes first)
    if (there && s.landed < 0.0f)
        s.landed = s.since;
    if (!there && s.landed < 0.0f) {
        if (in.harm && s.harmed < kHarmMost)
            s.harmed += in.dt, s.clear = 0.0f;
        else
            s.clear += in.dt;
    }
    const bool here = in.gun == s.ask.gun && !in.bridged && (!same || (there && in.drawn && s.since >= kSettle));
    const bool had = same && in.held && in.by == s.ask.side;  // (... in that hand already as the hands know it, the game's switch still on its way)
    if (!On())
        e = End::kOff;
    else if (in.newLife)
        e = End::kLife;
    else if (in.scene)
        e = End::kScene;
    else if (!in.awake)
        e = End::kAsleep;
    else if (here && in.held && in.by == s.ask.side)
        e = End::kTaken;
    else if (here && (in.held || (in.put && !(s.ask.from == From::kHolster && in.waits && in.keeps))))
        e = End::kElsewhere;
    else if (s.ask.from == From::kHolster && !had && in.waits && !in.keeps)
        e = End::kOpened;
    else if (s.ask.from == From::kKnife && in.waits && !in.keeps)
        e = End::kOpened;
    else if (s.ask.from == From::kHolster && !had && !in.waits)
        e = there ? End::kElsewhere : End::kRefused;  // (the wait gave up: the gun he had is back by "drawback")
    else if (s.ask.from != From::kHolster && s.landed < 0.0f && s.clear >= kRefusedAfter)
        e = End::kRefused;
    else if (s.landed >= 0.0f && !there && in.gameSlot >= 0)
        e = End::kOther;
    else if (s.since - (s.landed >= 0.0f ? s.landed : 0.0f) > kDrawnMost + (s.landed < 0.0f ? s.harmed : 0.0f))
        e = End::kLate;
    if (e != End::kNone)
        s.on = false;
    return e;
}

// Whether the hands missed a frame (a gun's seat, the jet's, the van's knock-back, the mod's hands off: Update leaves before any of this runs): what was shown is
// over, and so is a pull made meanwhile. stepped: the last frame they ran in; frame: the one that begins now.
inline bool Missed(uint32_t stepped, uint32_t frame) { return stepped + 1u != frame; }

// A gun of his own that lies on the floor as another is drawn: the game goes on drawing it there till its switch comes, so its draws aren't left out till then.
// From the first picture without one it's the mod's own copy that lies there, and every draw of the game's weapon is left out as with any other. lies: whether it
// did last frame (as it began: loose); drawn: the game draws that gun still.
inline bool LiesOn(bool lies, bool loose, bool drawn) { return lies && loose && drawn; }

// Whether the arms (and what's in them) are still the mod's so long after the game last drew a gun: 30 pictures; while one is shown as long as a switch in the
// middle of a switch has none, by the clock too (90 pictures are 0.62 s at 144 a second, less than the 0.65 s such a one takes).
constexpr uint32_t kArmsFrames = 30, kArmsFramesShown = 90;
constexpr unsigned long long kArmsMsShown = 1400;
inline bool ArmsStay(uint32_t framesAgo, unsigned long long msAgo, bool shown) {
    return framesAgo <= (shown ? kArmsFramesShown : kArmsFrames) || (shown && msAgo <= kArmsMsShown);
}

// ---- The knife's switches (knifehip.h, stepped before this each frame): the knife drawn at the rib cage, a gun drawn at its place with the knife up, the knife
// put back, a gun picked with it up. ----
// The knife in the hand as another weapon was asked for is gone from it from that picture on (away: the game goes on drawing it till its own switch is over), the
// hands the player's own till the gun comes, or it's there again if the game refuses.
struct KnifeWay {
    bool away = false;
    bool shoulder = false;  // ... by a draw at a gun's place: into the hand while it squeezes
    unsigned long long at = 0;
    unsigned long long switchAt = 0;                 // knifehip's switch last seen
    knifehip::Phase phase = knifehip::Phase::kAway;  // ... and its phase
};
struct KnifeSeen {
    unsigned long long now = 0;
    const knifehip::State* hip = nullptr;
    bool quiet = false;   // a scene, a new life, the mod's hands off: nothing asked
    bool awake = false;   // free hands awake (never with the knife in the hand)
    bool inHand = false;  // the knife drawn in a hand, last picture
    bool up = false;      // the knife the game's weapon
    bool picked = false;
    int pickSlot = -1, gameSlot = -1;
    uint32_t gun = 0;     // the gun in the hands' own profile
    uint32_t wasGun = 0;  // the gun as the knife came up ...
    int wasHand = -1;     // ... and the hand that held it
    bool wasPut = false;  // ... put away at its place: it stays there
    uint32_t (*in)(int slot) = nullptr;  // the gun in a slot, 0 none the hands know
};
struct KnifeAsk {
    bool asked = false;
    Ask ask;            // its side -1: no hand (a gun put back to that stays at its place)
    bool pick = false;
};
inline KnifeAsk KnifeStep(KnifeWay& k, const KnifeSeen& s) {
    KnifeAsk o;
    if (!s.hip || !s.in)
        return o;
    const bool drawn = s.hip->phase == knifehip::Phase::kDrawing && k.phase != knifehip::Phase::kDrawing;
    k.phase = s.hip->phase;
    const knifehip::Switch& sw = s.hip->sw;
    const bool switched = sw.kind != knifehip::SwitchKind::kNone && sw.atMs != k.switchAt;
    if (switched)
        k.switchAt = sw.atMs;
    const unsigned long long since = s.now - k.at;
    if (k.away && (s.quiet || s.awake || (s.up && since > static_cast<unsigned long long>(kRefusedAfter * 1000.0f)) || since > 1500))
        k.away = false;
    if (s.quiet)
        return o;
    o.ask.from = From::kKnife;
    if (drawn && s.awake && (s.hip->hand == 0 || s.hip->hand == 1)) {
        o.ask.side = s.hip->hand, o.ask.slot = knifehip::kKnifeSlot, o.ask.gun = s.in(o.ask.slot), o.ask.inHand = s.gun;
        k.shoulder = false;
        o.asked = true;
        return o;
    }
    const bool pick = s.picked && s.pickSlot >= 0 && s.pickSlot != s.gameSlot;
    if (s.awake || !(s.inHand || k.away) || !(switched || pick))
        return o;
    o.ask.slot = switched ? sw.slot : s.pickSlot;
    o.ask.gun = s.in(o.ask.slot);
    if (!o.ask.gun || Blade(o.ask.gun))
        return o;
    k.shoulder = switched && sw.kind == knifehip::SwitchKind::kShoulder;
    o.pick = !switched;
    o.ask.side = k.shoulder ? sw.side : o.pick ? 1 : s.wasPut || o.ask.gun != s.wasGun ? -1 : s.wasHand;
    o.asked = true;
    return o;
}
// What was asked for is shown, or has no hand to be shown in: the knife goes.
inline void KnifeGoes(KnifeWay& k, unsigned long long now) { k.away = true, k.at = now; }

// ---- Where: a gun's frame (rows: rotation | translation) in the hand that has the frame from: its grip where the other's is, its sights along the same line. ----
struct Grip {
    float at[3] = {};               // the hand's place on the gun's frame (Profile::anchor)
    float up = 0.0f, right = 0.0f;  // its sights' line (gunprofile::SightsTurn)
};
inline bool Onto(const float* from, const Grip& had, const Grip& has, float* out) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(from[i]))
            return false;
    float a[9], b[9], turn[9];
    gunprofile::SightsTurn(had.up, had.right, a);
    gunprofile::SightsTurn(has.up, has.right, b);
    // from . a^T . b
    for (int r = 0; r < 3; ++r) {
        float line[3];
        for (int c = 0; c < 3; ++c)
            line[c] = from[r * 4] * a[c * 3] + from[r * 4 + 1] * a[c * 3 + 1] + from[r * 4 + 2] * a[c * 3 + 2];
        for (int c = 0; c < 3; ++c)
            turn[r * 3 + c] = line[0] * b[c] + line[1] * b[3 + c] + line[2] * b[6 + c];
    }
    for (int r = 0; r < 3; ++r) {
        const float at = from[r * 4] * had.at[0] + from[r * 4 + 1] * had.at[1] + from[r * 4 + 2] * had.at[2] + from[r * 4 + 3];
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = turn[r * 3 + c];
        out[r * 4 + 3] = at - (turn[r * 3] * has.at[0] + turn[r * 3 + 1] * has.at[1] + turn[r * 3 + 2] * has.at[2]);
    }
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(out[i]))
            return false;
    return true;
}

// ---- The trigger ----
// While the gun is shown the game's weapon is the old one, or the new one not raised yet: no pull goes to the game. A fresh pull in that time is owed: once
// the game's own gun is in the hand its fire button is pressed, up for a moment after every kAgain (a gun of single shots takes only a press that begins while it
// may fire), till a round has left or kOweMost is over. A trigger held from before the squeeze fires nothing till it's let go. One on its way down as the gun
// comes, or pulled within kFreshMost of it (the game may still be raising it), is such a pull too.
constexpr float kPull = 0.6f, kLetGo = 0.4f;  // input.cpp's
constexpr unsigned long long kAgain = 100, kUp = 25, kOweMost = 1000, kFreshMost = 400;  // ms (kUp: at least, and at least one picture: a picture at 30 a second is 33)
constexpr unsigned long long kBlindPress = 219;  // ms: one press, where nothing tells that it has fired (the knife, a gun whose rounds can't be read)
constexpr unsigned long long kBeatMost = 250;    // ms without a frame of the hands': nothing is held back for them any more

struct Trigger {
    enum class Phase : uint8_t { kNone, kShown, kOwed };
    Phase phase = Phase::kNone;
    int side = -1;
    bool ready = false;    // seen let go since the squeeze
    bool owed = false;     // pulled since
    bool stale = false;    // held from before: nothing till it's let go
    unsigned long long from = 0;
    int rounds = -1, calls = 0;
    bool up = false;       // the button up between two presses ...
    unsigned long long turned = 0;  // ... or down, since
    int presses = 0;
    unsigned long long freshTill = 0, beat = 0;
};
inline void Shown(Trigger& t, int side) {
    const bool on = t.phase == Trigger::Phase::kShown && t.side == side;  // (another gun asked for meanwhile: the pull is still owed, to that one)
    const Trigger was = t;
    t = Trigger{};
    t.phase = Trigger::Phase::kShown;
    t.side = side;
    t.beat = was.beat;
    if (on)
        t.ready = was.ready, t.owed = was.owed;
}
inline void Owe(Trigger& t, unsigned long long now) {
    t.phase = Trigger::Phase::kOwed;
    t.stale = false, t.freshTill = 0;
    t.from = t.turned = now;
    t.rounds = -1, t.calls = 0, t.presses = 1, t.up = false;
}
// The show is over: in the hand (the game's own gun), or not. True: a pull is owed (its hand's trigger fires at once, not only once let go).
inline bool Over(Trigger& t, bool inHand, unsigned long long now) {
    if (t.phase != Trigger::Phase::kShown)
        return false;
    const bool owed = inHand && t.owed;
    t.stale = !inHand || (!owed && !t.ready);
    t.freshTill = inHand && !owed && t.ready ? now + kFreshMost : 0;
    t.phase = Trigger::Phase::kNone;
    if (owed)
        Owe(t, now);
    return owed;
}
// The hands' frame ran: what's held back for them goes on (FireStep: not for longer than kBeatMost without one).
inline void Beat(Trigger& t, unsigned long long now) { t.beat = now; }
// Nothing shown nor owed any more, whatever was: a trigger still down fires nothing till it's let go.
inline void Drop(Trigger& t) {
    if (t.phase == Trigger::Phase::kNone && !t.freshTill)
        return;
    const int side = t.side;
    t = Trigger{};
    t.side = side, t.stale = true;
}
struct Fire {
    bool block = false;    // no trigger fires
    bool press = false;    // the fire button down, whatever the trigger
    bool fresh = false;    // this pull is a fresh one: not held off as one from before the gun was in that hand
    bool holdOff = false;  // held off till it's let go
    const char* over = nullptr;  // what was owed is over this frame: how (for the log; ms and presses: how long the game was given it, in how many presses)
    unsigned long long ms = 0;
    int presses = 0;
};
// As input works out its fire button. pull: each hand's; rounds: in the gun's magazine, -1 not read.
inline Fire FireStep(Trigger& t, const float pull[2], int rounds, unsigned long long now) {
    Fire f;
    if (t.phase == Trigger::Phase::kNone && !t.stale && !t.freshTill)
        return f;
    const float p = t.side == 0 || t.side == 1 ? pull[t.side] : 0.0f;
    if (t.phase == Trigger::Phase::kShown && t.beat && now > t.beat + kBeatMost)
        Drop(t);
    if (t.phase == Trigger::Phase::kShown) {
        f.block = true;
        if (!(p >= kLetGo))
            t.ready = true;
        else if (t.ready && p >= kPull)
            t.owed = true;
        return f;
    }
    if (t.phase == Trigger::Phase::kNone && t.freshTill) {
        if (now >= t.freshTill) {
            t.freshTill = 0;
            return f;
        }
        f.fresh = true;
        if (!(p >= kPull))
            return f;
        Owe(t, now);
    }
    if (t.phase == Trigger::Phase::kNone) {
        if (p >= kLetGo)
            f.holdOff = true;
        t.stale = false;
        return f;
    }
    f.fresh = true;
    const unsigned long long since = now - t.from;
    const bool shot = t.calls > 0 && rounds >= 0 && t.rounds > rounds && t.rounds - rounds <= 3;
    ++t.calls;
    const bool empty = t.calls > 2 && rounds == 0;
    t.rounds = rounds;
    if (shot || empty || since > (rounds < 0 ? kBlindPress : kOweMost)) {
        t.phase = Trigger::Phase::kNone;  // (still pulled: an ordinary pull from here)
        f.over = shot ? "its round left" : empty ? "nothing in it to fire" : rounds < 0 ? "one press of it, its rounds not read" : "no round left in that time";
        f.ms = since, f.presses = t.presses;
        return f;
    }
    if (rounds >= 0 && now - t.turned >= (t.up ? kUp : kAgain))
        t.up = !t.up, t.turned = now, t.presses += !t.up;
    (t.up ? f.block : f.press) = true;
    return f;
}
// The fire button refused by another rule (an empty chamber, a hull not pumped out): said once, not pressed again and again.
inline void Refused(Trigger& t) {
    if (t.phase == Trigger::Phase::kOwed)
        t.phase = Trigger::Phase::kNone;
}
inline Trigger g_trigger;  // (hands.cpp's Update tells it, input.cpp's fire button asks it: one thread)

}  // namespace holsternow
