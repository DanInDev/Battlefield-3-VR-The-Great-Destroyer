#pragma once
// The knife let go of (weapon.txt "knifefree 0/1"; on without a line, kOnByDefault). With the word off none of this runs: the knife stays in its hand till it's
// let go of at the rib cage (knifehip.h), as before.
//   - The hand that opens lets go of it, anywhere but at the rib cage: it flies with that hand's own speed and turn (loose.h, throwpeak.h), lies where it
//     falls, or stays by its point in earth, grass, sand or wood. The hand is free in that picture.
//   - It is back in its sheath 5 s after the let-go (kAwayMs), at once when either hand reaches for the sheath (squeezed there; or, once the knife no longer
//     flies, come there from elsewhere and slow: a hand that rests there or swings past ends no throw), and with everything that takes the hands (a scene, a
//     fight, a key in play, a prompt that waits for the knife, a seat: in the hand as the game has it, then in its sheath; a ladder; a new life).
//   - A hand that opens while the knife can't go (its controller lost, the knife not drawn in it) lets go of it as soon as it can, if it's open still.
//   - A squeeze within kCatch of it takes it: out of the hand that holds it, out of the air, off the ground, by either hand; a hand closed up to kEarlyMs early
//     counts.
//   - Two holds (kniferows.h's as ever, and blade up): the one the blade points the way of as the hand takes it.
// The knife stays the game's weapon through all that flies: so what is caught is in the hand in that picture, its stab, its swing and its trigger with it. Once
// it has come to rest his gun is the game's weapon again (PutBack: the rib cage's own put-back), if it was put away at its place, so the hands are as free as
// they are with a gun put away; a knife taken off the ground after that comes by its key, as at the rib cage.
// Pure and header only (tools/knifefreetest.cpp); knifefreerun.inl has it in the game.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "handleap.h"
#include "knifehand.h"
#include "knifehip.h"
#include "loose.h"

namespace knifefree {

constexpr bool kOnByDefault = true;  // no "knifefree" line (seen in the game on 2026-12-23: docs/research/knife.md 12)
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }
// "knifefreetest N" (nobody in the headset, the stand-in on): a scripted hand draws it, throws it, juggles it (kTest, knifefreerun.inl); 0 none. A new number starts it.
inline std::atomic<int> g_test{0};
// The words, their lines taken out of weapon.txt's text (null: no file). True: "knifefree" changed.
inline bool ReadWord(char* text) {
    int test = 0;
    for (const char* line = text; line && *line; line += std::strcspn(line, "\n"), line += *line == '\n')
        if (const char* at = weaponwords::WordAt(line, "knifefreetest"); at && at < line + std::strcspn(line, "\n"))
            test = std::atoi(at + std::strlen("knifefreetest"));
    handleap::TakeWord(text, "knifefreetest", false);
    g_test.store(test, std::memory_order_relaxed);
    const bool on = handleap::TakeWord(text, "knifefree", kOnByDefault);
    return g_on.exchange(on, std::memory_order_relaxed) != on;
}

using Ms = unsigned long long;
constexpr Ms kAwayMs = 5000;           // from the let-go till it is back in its sheath
constexpr Ms kGunBackMs = 1200;        // from the let-go, and lying: the gun put away is the game's weapon again
constexpr Ms kSheathedGunMs = 600;     // in its sheath with no hand there this long: the same
constexpr Ms kPutAgainMs = 3000;       // a gun's key the game didn't take: not again before
constexpr Ms kEarlyMs = 150;           // a hand closed this long before the knife is in its reach has it all the same
constexpr float kCatch = 0.15f;        // m from the hand's grip to the nearest of the knife (its handle and its blade)
constexpr float kTake = 0.12f;         // ... of one the other hand holds
constexpr float kSlow = 1.0f;          // m/s: a hand slower than this that opens just outside the rib cage puts it back, and one that comes there wants it
constexpr Ms kThereMs = 80;            // ... slow there for this long
constexpr Ms kOverMs = 500;            // a scene, a fight, a key, a prompt or a seat over for this long: the knife that was out as it began goes in its sheath
constexpr float kFirstFrom = -0.15f;   // the hold as ever, down to this much (the cosine) the other way round

// Where it is while it's in no hand.
enum class Where : uint8_t {
    kNone,      // nothing of this file's: in a hand, or in its sheath as ever
    kAir,       // flying, or rolling still
    kLies,      // lying
    kStuck,     // by its point in something, or in a man
    kSheathed,  // in its sheath, the knife still the game's weapon: in no hand
};
inline const char* WhereWord(Where w) {
    switch (w) {
    case Where::kAir: return "in the air";
    case Where::kLies: return "on the ground";
    case Where::kStuck: return "where it is stuck";
    case Where::kSheathed: return "in its sheath";
    default: return "in a hand";
    }
}
inline bool Out(Where w) { return w == Where::kAir || w == Where::kLies || w == Where::kStuck; }

enum class Event : uint8_t { kNone, kLetGo, kSheathed, kBackAtOnce, kCaught, kTaken, kDrawn, kStays, kGunBack };
// Why it went back, or stayed.
enum class Why : uint8_t { kNone, kTime, kReach, kNear, kDrawnAgain, kScene, kFight, kKey, kPrompt, kSeat, kLadder, kLife, kOff, kLost, kNotReady, kRaised, kUnseen, kPick, kHipOff, kOver };
inline const char* WhyWord(Why w) {
    switch (w) {
    case Why::kTime: return "5 s since it was let go of";
    case Why::kReach: return "a hand at its sheath";
    case Why::kNear: return "let go of at its sheath";
    case Why::kDrawnAgain: return "the knife drawn again";
    case Why::kScene: return "a scene";
    case Why::kFight: return "a fist fight";
    case Why::kKey: return "a quick-time key";
    case Why::kPrompt: return "a prompt waits for the knife";
    case Why::kSeat: return "a seat, or not on foot";
    case Why::kLadder: return "a ladder";
    case Why::kLife: return "a new life, or a load";
    case Why::kOff: return "weapon.txt knifefree 0";
    case Why::kLost: return "nothing under it, or no room for it among what lies";
    case Why::kNotReady: return "it can't be drawn out of the hand yet: let go of as soon as it can, the hand still open";
    case Why::kUnseen: return "its controller isn't seen and the hand isn't drawn: let go of as soon as it is, the hand still open";
    case Why::kPick: return "a pick's key is down: let go of after it, the hand still open";
    case Why::kHipOff: return "weapon.txt knifehip 0: it has no sheath";
    case Why::kOver: return "what took it is over and the hand is open";
    case Why::kRaised: return "the game raised it a moment ago";
    default: return "";
    }
}

struct State {
    Where where = Where::kNone;
    int by = -1;             // the hand that let it go
    Ms outAt = 0;            // when
    Ms sheathedAt = 0;       // back in its sheath since
    Ms putAt = 0;            // the gun's key held last
    bool squeezed = false;   // the hand that has it squeezed it since it has it: its opening lets go
    int had = -1;            // that hand
    bool up = false;         // held blade up (the second hold)
    bool owed = false;       // that hand opened and the knife couldn't go: it goes once it can
    int open = 0;            // frames that hand has been open
    bool aside = false;      // it was out as a scene, a fight, a key, a prompt or a seat began: in its sheath once that's over
    Ms asideAt = 0;          // ... that last there
    bool came[2] = {};       // each hand away from the sheath since the let-go
    Ms slowAt[2] = {};       // ... and slow there since
};
// The knife up and in no hand: both hands the player's own, no trigger the knife's.
inline bool NoHand(const State& st, const knifehip::State& hip) {
    return st.where != Where::kNone && (hip.phase == knifehip::Phase::kUp || hip.phase == knifehip::Phase::kReturning);
}

// What the game's side sees this frame, beside knifehip::In.
struct Seen {
    bool on = false;
    bool newLife = false, ladder = false;
    bool knife = false;               // the knife in slot 7 (not the machete)
    bool ready = false;               // it can be drawn out of a hand (its draws kept, things lie here)
    bool drawn = false;               // it was drawn in its hand last frame
    bool stowed = false;              // his gun was put away at its place as the knife came up
    float reach[2] = {1e9f, 1e9f};    // m from each hand's grip to the knife (flying, lying or in the other hand)
    float speed[2] = {};              // m/s of each hand
    float along[2] = {1.0f, 1.0f};    // the blade's way against the first hold's in each hand (the cosine), where the knife is ...
    float sheath[2] = {1.0f, 1.0f};   // ... and as it hangs in its sheath, its point down
    bool second = false;              // the second hold may be taken
};
struct Mine {
    Event event = Event::kNone;
    Why why = Why::kNone;
    int hand = -1;
    Where from = Where::kNone;  // where it was, for a catch or a return
    bool clear = false;         // what flies or lies is taken out of the world
    Ms after = 0;               // ms since the let-go
};

inline bool Second(const Seen& s, float along) { return s.second && along < kFirstFrom; }

// The gun again the game's weapon, by the rib cage's own put-back (knifehip.h kBack): its key into o. False with no gun to go back to.
inline bool PutBack(knifehip::State& hip, const knifehip::In& in, knifehip::Out& o) {
    const int slot = knifehip::BackSlot(hip, in);
    if (hip.phase != knifehip::Phase::kUp || slot < 0 || !(hip.hand == 0 || hip.hand == 1))
        return false;
    hip.phase = knifehip::Phase::kReturning;
    hip.since = in.nowMs;
    hip.again = false;
    hip.fromSlot = in.gameSlot;
    hip.drawSlot = hip.drawSide = -1;
    hip.drawPlace = holster::Place::kNone;
    hip.sw = knifehip::Switch{knifehip::SwitchKind::kBack, slot, hip.hand, holster::Place::kNone, in.nowMs, false};
    o.key = slotkeys::KeyOfSlot(slot);
    o.slot = slot;
    o.toKnife = false;
    return true;
}

// What takes the knife out of the world at once, kNone nothing.
inline Why Moment(const knifehip::In& in, const Seen& s) {
    return s.newLife       ? Why::kLife
           : in.scripted   ? Why::kScene
           : in.fight      ? Why::kFight
           : in.quickTime  ? Why::kKey
           : in.seat       ? Why::kSeat
                           : Why::kNone;
}

// One frame: knifehip's own step, and this round it. With s.on false: knifehip's alone.
inline knifehip::Out Step(State& st, knifehip::State& hip, const knifehip::In& given, const Seen& s, Mine& mine) {
    using knifehip::Phase;
    mine = Mine{};
    const Ms now = given.nowMs;
    if (!s.on || !s.knife) {
        if (st.where != Where::kNone)
            mine.event = Event::kBackAtOnce, mine.why = s.on ? Why::kLife : Why::kOff, mine.from = st.where, mine.clear = true;
        st = State{};
        return knifehip::Step(hip, given);
    }
    const holster::Settings& set = knifehip::SettingsOf(given);
    knifehip::In in = given;
    if (NoHand(st, hip) && hip.phase == Phase::kUp)
        in.on = false;  // (nothing to take or put back at the rib but what is below)
    const bool downWas[2] = {hip.grip[0].down, hip.grip[1].down};
    const int handWas = hip.phase == Phase::kUp ? hip.hand : -1;
    const Phase phaseWas = hip.phase;
    knifehip::Out o = knifehip::Step(hip, in);
    const bool mineToSay = o.event == knifehip::Event::kNone;
    bool acted = !mineToSay && o.event != knifehip::Event::kRefused;
    const auto back = [&](Event e, Why why) {
        mine.event = e, mine.why = why, mine.from = st.where, mine.hand = st.by, mine.clear = true, mine.after = now - st.outAt;
    };
    const auto size = [&](int h, float more = 0.0f) {
        return given.body && given.hand[h].seen == holster::Seen::kSeen ? knifehip::SizeAt(given.hand[h].at, set, more) : 1e9f;
    };
    const auto away = [&](int h) {  // (past the sheath's egg, whatever is cut out of it)
        return given.body && given.hand[h].seen == holster::Seen::kSeen && holster::Size(knifehip::EggOf(set), given.hand[h].at, 0.0f) > knifehip::kLeaveSize;
    };
    const auto fresh = [&](int h, Ms within) {
        const knifehip::Grip& g = hip.grip[h];
        return g.down && g.fresh && !g.spent && now >= g.crossAt && now - g.crossAt <= within;
    };
    const auto free = [&](int h) {
        const knifehip::Hand& hand = given.hand[h];
        return knifehip::HandWhy(given, h) == knifehip::Why::kNone && !hand.carries && !hand.grenade && !hand.floor;
    };
    const auto has = [&](int h, bool up) {  // (in that hand from this frame on, its squeeze the knife's)
        hip.hand = h;
        hip.left = !hip.grip[h].in;
        hip.grip[h].spent = hip.grip[h].claimed = true;
        st.where = Where::kNone;
        st.had = h, st.squeezed = true, st.up = up;
        st.owed = st.aside = false;
    };
    const Why moment = Moment(given, s);

    // Raised again (its key, B, a script) while the one let go of is out there: that one is this one.
    if (o.event == knifehip::Event::kDrawn || o.event == knifehip::Event::kUpByGame || o.event == knifehip::Event::kInHand) {
        if (st.where != Where::kNone)
            back(Event::kBackAtOnce, s.newLife ? Why::kLife : Why::kDrawnAgain);  // (a new life: knifehip's state is cleared before this)
        st.where = Where::kNone;
        st.owed = st.aside = false;
        if (o.event == knifehip::Event::kDrawn)
            st.up = o.hand >= 0 && Second(s, s.sheath[o.hand]);
        else if (o.event == knifehip::Event::kUpByGame)
            st.up = false;
        st.had = -1;
    } else if (o.event == knifehip::Event::kTaken && o.hand >= 0) {
        st.up = Second(s, s.sheath[o.hand]);
    } else if ((o.event == knifehip::Event::kGunBack || o.event == knifehip::Event::kGone) && st.where != Where::kNone) {
        o.event = knifehip::Event::kNone;  // (it isn't at the rib cage: said by this file)
        mine.event = Event::kGunBack, mine.from = st.where;
        if (st.where == Where::kSheathed)
            st.where = Where::kNone;
    }
    // What ends it at once. A prompt on Fire takes the knife in the hand: it's there again, as the game has it.
    if (st.where != Where::kNone && (moment != Why::kNone || s.ladder || (given.prompt && NoHand(st, hip)))) {
        const bool ladder = moment == Why::kNone && s.ladder;
        back(Event::kBackAtOnce, moment != Why::kNone ? moment : ladder ? Why::kLadder : Why::kPrompt);
        if (ladder)
            PutBack(hip, given, o);
        st.where = Where::kNone;
        st.owed = false;
        st.aside = moment != Why::kLife && hip.phase == Phase::kUp;  // (in the hand as the game has it, till that's over)
        st.asideAt = now;
        acted = true;
    }
    if (st.aside) {
        if (hip.phase != Phase::kUp || !(hip.hand == 0 || hip.hand == 1)) {
            st.aside = false;
        } else if (moment != Why::kNone || s.ladder || given.prompt) {
            st.asideAt = now;
        } else if (hip.grip[hip.hand].down) {
            st.aside = false;  // (he holds it)
        } else if (now - st.asideAt >= kOverMs) {
            st.aside = false;
            mine.event = Event::kSheathed, mine.why = Why::kOver, mine.hand = hip.hand;
            st.where = Where::kSheathed, st.by = hip.hand, st.sheathedAt = now, st.putAt = 0;
            acted = true;
        }
    }
    if (Out(st.where) && now - st.outAt >= kAwayMs) {
        back(Event::kSheathed, Why::kTime);
        o.sound = knifehip::Sound::kStow;
        st.where = Where::kSheathed, st.sheathedAt = now;
    }
    // A squeeze that takes it: the nearer hand first.
    if (Out(st.where) && !acted) {
        const int first = s.reach[1] <= s.reach[0] ? 1 : 0;
        for (int i = 0; i < 2 && Out(st.where); ++i) {
            const int h = i == 0 ? first : 1 - first;
            if (!(s.reach[h] <= kCatch) || !fresh(h, kEarlyMs) || !free(h))
                continue;
            const bool up = Second(s, s.along[h]);
            if (hip.phase == Phase::kUp) {
                back(Event::kCaught, Why::kNone);
                mine.hand = h;
                has(h, up);
            } else if (hip.phase == Phase::kAway && knifehip::DrawWhy(given, h) == knifehip::Why::kNone) {
                back(Event::kDrawn, Why::kNone);
                mine.hand = h;
                has(h, up);
                hip.phase = Phase::kDrawing;
                hip.since = now;
                hip.again = false;
                hip.fromSlot = given.gameSlot;
                o.key = slotkeys::KeyOfSlot(knifehip::kKnifeSlot);
                o.slot = knifehip::kKnifeSlot;
                o.toKnife = true;
            } else {
                continue;
            }
            acted = true;
            o.click = true, o.hand = h;
        }
    }
    // A hand that reaches for the sheath: it's there. In the air a squeeze there alone: the free hand may rest there, a throw end there.
    if (Out(st.where))
        for (int h = 0; h < 2 && Out(st.where); ++h) {
            const bool there = size(h) <= 1.0f && !given.hand[h].holds && !given.hand[h].carries;
            st.came[h] = st.came[h] || away(h);
            if (!there || !st.came[h] || !(s.speed[h] < kSlow))
                st.slowAt[h] = 0;
            else if (!st.slowAt[h])
                st.slowAt[h] = now;
            const bool waits = st.slowAt[h] && now - st.slowAt[h] >= kThereMs && st.where != Where::kAir;
            if (there && (waits || fresh(h, knifehip::kDrawWindowMs))) {
                back(Event::kSheathed, Why::kReach);
                st.where = Where::kSheathed, st.sheathedAt = now;
            }
        }
    if (st.where == Where::kSheathed && hip.phase == Phase::kAway)
        st.where = Where::kNone;  // (a gun the game's weapon: the rib cage's own from here on)
    // In its sheath, still the game's weapon: a squeeze there has it at once.
    if (st.where == Where::kSheathed && hip.phase == Phase::kUp && !acted)
        for (int h = 0; h < 2; ++h)
            if (size(h) <= 1.0f && fresh(h, knifehip::kDrawWindowMs) && free(h) && !given.hand[1 - h].grenade) {
                mine.event = Event::kTaken, mine.hand = h, mine.from = Where::kSheathed;
                has(h, Second(s, s.sheath[h]));
                hip.left = false;
                o.click = true, o.hand = h, o.sound = knifehip::Sound::kDraw;
                acted = true;
                break;
            }
    // His gun the game's again.
    if (st.where != Where::kNone && hip.phase == Phase::kUp && !acted && !given.pick && (!st.putAt || now - st.putAt >= kPutAgainMs)) {
        const bool atSheath = size(0) <= 1.2f || size(1) <= 1.2f;
        const bool due = st.where == Where::kSheathed ? now - st.sheathedAt >= kSheathedGunMs && !atSheath
                                                      : st.where != Where::kAir && s.stowed && now - st.outAt >= kGunBackMs;
        if (due) {
            st.putAt = now;
            PutBack(hip, given, o);
            acted = true;
        }
    }
    // In a hand: its opening, and the other hand's squeeze on it.
    if (st.where == Where::kNone && hip.phase == Phase::kUp && (hip.hand == 0 || hip.hand == 1)) {
        const int k = hip.hand, other = 1 - k;
        if (st.had != k)
            st.had = k, st.squeezed = st.owed = false;
        st.open = given.hand[k].read && given.hand[k].squeeze < knifehip::kLetGo ? st.open + 1 : 0;
        if (hip.grip[k].down)
            st.squeezed = true, st.owed = false;
        else if (downWas[k] && !given.hand[k].read && st.squeezed)
            st.owed = true;  // (its grip not read any more: open as it's read again, it lets go)
        const bool raised = hip.holdOff && now < hip.holdOff;
        const Why barred = moment != Why::kNone ? moment
                           : given.prompt       ? Why::kPrompt
                           : given.pick         ? Why::kPick
                           : !given.on          ? Why::kHipOff
                           : raised             ? Why::kRaised
                                                : Why::kNone;
        if (barred != Why::kNone && barred != Why::kPick)
            st.owed = false;
        const bool late = st.owed && st.open >= knifehip::kLetGoFrames && handWas == k && phaseWas == Phase::kUp && barred == Why::kNone && s.ready && s.drawn;
        const bool letGo = phaseWas == Phase::kUp && handWas == k && downWas[k] && !hip.grip[k].down && given.hand[k].read;
        const bool refusedThere = o.event == knifehip::Event::kRefused && o.letGo && o.why == knifehip::Why::kNothingBack;
        if (((letGo && st.squeezed) || late) && (mineToSay || refusedThere)) {
            st.squeezed = st.owed = false;
            // (Where the runtime guesses it counts here: a hand at his own ribs is often out of its cameras' sight.)
            const bool inside = given.body && given.hand[k].seen != holster::Seen::kNone && knifehip::SizeAt(given.hand[k].at, set, knifehip::kLetGoMore) <= 1.0f;
            const bool beside = !inside && s.speed[k] < kSlow && given.body && given.hand[k].seen == holster::Seen::kSeen &&
                              knifehip::NearBy(given.hand[k].at, set, knifehip::kLetGoMore) > 0.0f;
            mine.hand = k;
            if (barred != Why::kNone) {
                mine.event = Event::kStays, mine.why = barred;
                st.owed = barred == Why::kPick;
            } else if (!s.ready || !s.drawn) {
                mine.event = Event::kStays, mine.why = given.hand[k].seen != holster::Seen::kSeen && !s.drawn ? Why::kUnseen : Why::kNotReady;
                st.owed = true;
            } else if (inside || beside) {
                st.where = Where::kSheathed, st.by = k, st.outAt = st.sheathedAt = now, st.putAt = now;
                mine.event = Event::kSheathed, mine.why = Why::kNear, mine.from = Where::kNone;
                PutBack(hip, given, o);
                o.sound = knifehip::Sound::kStow, o.click = true, o.hand = k;
            } else {
                st.where = Where::kAir, st.by = k, st.outAt = now, st.putAt = 0;
                st.came[0] = st.came[1] = false, st.slowAt[0] = st.slowAt[1] = 0;
                mine.event = Event::kLetGo;
            }
            o.nearMiss = false;
            if (refusedThere)
                o.event = knifehip::Event::kNone, o.doubleClick = false;
        } else if (mineToSay && moment == Why::kNone && !given.prompt && s.drawn && handWas == k && s.reach[other] <= kTake &&
                   fresh(other, kEarlyMs) && free(other)) {
            mine.event = Event::kTaken, mine.hand = other, mine.from = Where::kNone;
            has(other, Second(s, s.along[other]));
            o.click = true, o.hand = other;
        }
    }
    // What the rest hears: the knife's hand, the sheath, whose squeeze is the knife's.
    const bool up = hip.phase == Phase::kUp || hip.phase == Phase::kReturning;
    o.knifeHand = o.knifeUp && up && st.where == Where::kNone ? hip.hand : -1;
    if (st.where != Where::kNone)
        o.live = given.on;
    for (int h = 0; h < 2; ++h) {
        if (st.where != Where::kNone && up)
            o.at[h] = o.at[h] || (given.on && size(h) <= 1.0f);
        o.busy[h] = hip.grip[h].claimed && hip.grip[h].down;
    }
    return o;
}

// ---- Where the knife is, and how it meets what it flies at. pose: its own space (its blade along -y) into the world's ----
inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length(const float* a) { return std::sqrt(Dot(a, a)); }
// The blade's way: from the handle to the tip.
inline void Along(const float* pose, float* out) { out[0] = -pose[1], out[1] = -pose[5], out[2] = -pose[9]; }
// How far a point is from the knife's own line, pommel to tip.
inline float Reach(const float* pose, const float* at) {
    float a[3], b[3], ab[3], ap[3];
    knifehand::Transform(pose, knifehand::kPommel, a);
    knifehand::Transform(pose, knifehand::kTip, b);
    for (int i = 0; i < 3; ++i)
        ab[i] = b[i] - a[i], ap[i] = at[i] - a[i];
    float t = Dot(ap, ab) / Dot(ab, ab);
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    for (int i = 0; i < 3; ++i)
        ap[i] -= ab[i] * t;
    const float d = Length(ap);
    return std::isfinite(d) ? d : 1e9f;
}

constexpr float kAhead = 0.14f;        // s: a surface is asked for this far ahead of the tip (its answer comes a picture or two later)
constexpr float kStickSpeed = 2.0f;    // m/s of the tip into it, at least
constexpr float kStickCos = 0.50f;     // the blade within 60 degrees of straight in
constexpr float kDeepMost = 0.07f, kDeepLeast = 0.025f;  // m the point goes in
// Whether it stays by its point in what a surface is made of.
inline bool Soft(int ground) {
    return ground == 0 /* dirt */ || ground == 2 /* grass */ || ground == 3 /* sand */ || ground == 4 /* snow */ || ground == 11 /* wood */;
}
// A surface met ahead: a place on it and the way out of it.
struct Face {
    bool have = false;
    float point[3] = {}, normal[3] = {};
    int ground = 8;  // (brass::kHard)
    Ms at = 0;
};
// The knife this frame against it: whether its tip is through it within the next dt by its point, and where it stays then (out: the same turn, moved along its
// own way till the tip is as deep as its speed takes it). velocity: the tip's.
inline bool Sticks(const Face& f, const float* pose, const float* velocity, float dt, float* out) {
    if (!f.have || !Soft(f.ground))
        return false;
    float tip[3], to[3], way[3], across[3];
    knifehand::Transform(pose, knifehand::kTip, tip);
    Along(pose, way);
    for (int i = 0; i < 3; ++i)
        to[i] = tip[i] - f.point[i];
    const float off = Dot(to, f.normal), into = -Dot(velocity, f.normal), straight = -Dot(way, f.normal);
    if (!(into >= kStickSpeed) || !(straight >= kStickCos) || off > into * dt + 0.01f || off < -0.12f)
        return false;
    for (int i = 0; i < 3; ++i)
        across[i] = to[i] - f.normal[i] * off;
    if (Length(across) > 0.5f)
        return false;  // (another place than the one asked about)
    float deep = into * 0.008f;
    deep = deep < kDeepLeast ? kDeepLeast : deep > kDeepMost ? kDeepMost : deep;
    const float move = (off + deep * straight) / straight;
    std::memcpy(out, pose, 12 * sizeof(float));
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += way[i] * move;
    return knifehand::Finite(out, 12);
}

// Whether it lies (his gun may come back): loose has put it to rest, or it hardly rocks any more.
inline bool Lying(bool resting, Ms age, float tipSpeed) { return resting || (age >= 2000 && tipSpeed < 0.10f); }

// The knife as a thing that falls (loose::Spec's hull: its pommel, its guard, its blade's edges and its tip, as its mesh has them).
inline constexpr float kHull[13][3] = {{-0.0168f, 0.0870f, -0.0158f}, {0.0163f, 0.0870f, -0.0158f}, {-0.0168f, 0.0870f, 0.0162f}, {0.0163f, 0.0870f, 0.0162f},
                                       {-0.0434f, -0.0476f, -0.0120f}, {0.0444f, -0.0476f, -0.0120f}, {-0.0434f, -0.0476f, 0.0124f}, {0.0444f, -0.0476f, 0.0124f},
                                       {-0.0204f, -0.1600f, -0.0022f}, {0.0183f, -0.1600f, -0.0022f}, {-0.0204f, -0.1600f, 0.0026f}, {0.0183f, -0.1600f, 0.0026f},
                                       {0.0f, -0.2449f, 0.0f}};
inline const loose::Spec& Body() {
    static const loose::Spec s_spec = [] {
        loose::Spec s{};
        s.name = "knife";
        // (Its weight nearer the handle than its length's middle; it touches by its hull. The box is a little thicker than it is: with its own thickness it
        // rocked between its guard and its tip for good and 5 of 60 throws came to rest, with this one 59: knifefreetest; the last one: Lying.)
        s.boxMin[0] = -0.030f, s.boxMin[1] = -0.170f, s.boxMin[2] = -0.020f;
        s.boxMax[0] = 0.030f, s.boxMax[1] = 0.087f, s.boxMax[2] = 0.020f;
        s.massEmpty = 0.35f;
        s.bounce = 0.7f;
        s.hull = kHull;
        s.hullPoints = static_cast<int>(sizeof(kHull) / sizeof(kHull[0]));
        return s;
    }();
    return s_spec;
}

}  // namespace knifefree
