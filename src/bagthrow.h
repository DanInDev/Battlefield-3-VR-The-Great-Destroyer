#pragma once

// The medic bag, the ammo box, C4, the mines, the T-UGS and the radio beacon let go of by hand (#97, gadgetrules' LetGoBag and LetGo): engine-free, the hands feed it a frame at a
// time. (C4 as a bag: thrown or let go at the hand, sticking where it lands; the claymore and the M15 are never thrown: let go, they're set down
// at the hand and fall to the ground below it, the T-UGS and the beacon stand on it at once: SetDown.)
// A bag in a VR hand (the game's weapon, drawn at that glove: itemrows' kMedicBag, kAmmoBox) is held while that hand's grip is: the grip closed
// on it as it came into the hand (drawn from the shoulder with the grip held) or closed again later. Opening the grip:
//   - back within placeReach of its own place (the shoulder it hangs at): put back, the weapon before taken again;
//   - faster than throwSpeed (gadgetrules::kThrowSpeed): thrown at the hand's speed (our server writes the bag's shot, as the M67's: the bench of
//     2026-12-20 had a bag leave at exactly the 15 m/s written);
//   - slower: let go at the hand (the game's throw at that small speed: it falls there).
// The hand's speed is grenadehands' (BF4-VR's release_velocity): the fastest 80 ms of the last 0.15 s, as hands slow just before the fingers open.
// Tracking lost while held: nothing thrown from a stale pose. Pure: tools/bagthrowtest.cpp checks it.

#include <cmath>

#include "bodyzones.h"
#include "gadgetrules.h"

namespace bagthrow {

using V3 = bodyzones::V3;

struct Config {
    float throwSpeed = static_cast<float>(gadgetrules::kThrowSpeed);  // m/s at the let-go that makes a throw
    float placeReach = 0.20f;      // m: let go this close to its place, it's put back (tuning)
    float velocityWindow = 0.08f;  // s of the hand's motion in one velocity
    float releaseLookback = 0.15f;  // s: the throw is the fastest such velocity this long before the let-go
};

enum class Event { None, Held, Thrown, Dropped, PutBack, Lost };

struct Frame {
    float seconds = 0.0f;   // since the last Update
    bool bagInHand = false;  // a bag is the game's weapon and drawn at this hand
    bool handValid = false;  // the hand tracked
    V3 hand;                 // its grip point (room)
    bool grip = false;       // its grip closed
    V3 place;                // the bag's own place on the body (room)
};

struct Result {
    Event event = Event::None;
    V3 velocity;  // Thrown, Dropped: the hand's at the let-go (room, m/s)
    V3 position;  // where it left the hand
    bool holding = false;
};

inline const char* EventName(Event e) {
    switch (e) {
    case Event::None: return "none";
    case Event::Held: return "held";
    case Event::Thrown: return "thrown";
    case Event::Dropped: return "let go at the hand";
    case Event::PutBack: return "put back";
    case Event::Lost: return "tracking lost";
    }
    return "?";
}

class Hand {
public:
    explicit Hand(const Config& config = {}) : config_(config) {}

    bool Holding() const { return holding_; }

    Result Update(const Frame& f) {
        Result r;
        clock_ += f.seconds > 0.0f && std::isfinite(f.seconds) ? f.seconds : 0.0f;
        const bool gripPressed = f.grip && !lastGrip_, bagCame = f.bagInHand && !lastBag_;
        lastGrip_ = f.grip;
        lastBag_ = f.bagInHand;
        if (!f.bagInHand) {
            holding_ = false;  // (thrown, put away or switched by a key: nothing of it left to let go of)
            count_ = 0;
            r.holding = false;
            return r;
        }
        if (!f.handValid || !Finite(f.hand)) {
            if (holding_)
                r.event = Event::Lost;
            holding_ = false;
            count_ = 0;
            return r;
        }
        if (!holding_ && f.grip && (gripPressed || bagCame)) {
            holding_ = true;
            count_ = 0;
            r.event = Event::Held;
        }
        if (holding_)
            Note(f.hand);
        if (holding_ && !f.grip) {
            holding_ = false;
            r.position = f.hand;
            const V3 d{f.hand.x - f.place.x, f.hand.y - f.place.y, f.hand.z - f.place.z};
            if (Finite(f.place) && Length(d) < config_.placeReach) {
                r.event = Event::PutBack;
            } else {
                r.velocity = ReleaseVelocity();
                r.event = Length(r.velocity) >= config_.throwSpeed ? Event::Thrown : Event::Dropped;
            }
            count_ = 0;
        }
        r.holding = holding_;
        return r;
    }

private:
    struct Sample {
        float time = 0.0f;
        V3 at;
    };
    static constexpr int kHistory = 64;

    static bool Finite(const V3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
    static float Length(const V3& a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

    void Note(const V3& at) {
        samples_[next_] = {clock_, at};
        next_ = (next_ + 1) % kHistory;
        if (count_ < kHistory)
            ++count_;
    }
    const Sample& Back(int back) const { return samples_[(next_ + kHistory - 1 - back) % kHistory]; }

    // The hand's mean velocity over velocityWindow, ending at the sample back samples old (0 the newest).
    V3 VelocityEnding(int back) const {
        if (count_ - back < 2)
            return {};
        const Sample& newest = Back(back);
        const Sample* oldest = &newest;
        for (int i = back + 1; i < count_; ++i) {
            oldest = &Back(i);
            if (newest.time - oldest->time >= config_.velocityWindow)
                break;
        }
        const float dt = newest.time - oldest->time;
        if (!(dt > 1e-4f))
            return {};
        return {(newest.at.x - oldest->at.x) / dt, (newest.at.y - oldest->at.y) / dt, (newest.at.z - oldest->at.z) / dt};
    }

    // Hands slow down just before the fingers open: the fastest motion shortly before the let-go.
    V3 ReleaseVelocity() const {
        if (count_ == 0)
            return {};
        const float now = Back(0).time;
        V3 best;
        float bestSpeed = -1.0f;
        for (int back = 0; back < count_; ++back) {
            if (now - Back(back).time > config_.releaseLookback)
                break;
            const V3 v = VelocityEnding(back);
            if (const float s = Length(v); s > bestSpeed)
                bestSpeed = s, best = v;
        }
        return best;
    }

    Config config_;
    bool holding_ = false, lastGrip_ = false, lastBag_ = false;
    float clock_ = 0.0f;
    Sample samples_[kHistory];
    int count_ = 0, next_ = 0;
};

// The gadgets let go of by hand, by kind (the throw line's seventh word, grenadethrow.lua's bags[]).
enum Kind { kNone = 0, kMedicBag = 1, kAmmoBox = 2, kC4 = 3, kClaymore = 4, kM15 = 5, kTugs = 6, kBeacon = 7, kMortar = 8, kKinds = 9 };
inline const char* NameOf(int kind) {
    static const char* const names[kKinds] = {"nothing", "the medic bag", "the ammo box", "the C4", "the claymore", "the M15 mine", "the T-UGS",
                                              "the radio beacon", "the mortar"};
    return kind > 0 && kind < kKinds ? names[kind] : names[0];
}
// Set down, never thrown: a mine let go at any speed leaves the hand at 0 m/s (gadgetrules::LetGo: a placeable out of reach drops). The T-UGS and the
// radio beacon stand on the ground straight below the start written for them, whatever its height (the game's own doing: the bench of 2026-12-23,
// docs/research/server-grenade.md); often enough the game
// refuses (why isn't found) and the hand keeps it.
inline bool SetDown(int kind) {
    return kind == kClaymore || kind == kM15 || kind == kTugs || kind == kBeacon || kind == kMortar;
}
// Written into its shot by our server before the game's fire (grenadethrow.lua's bags[]). The mortar has no shot: its fire sets it up on the ground
// and the player at it (the bench, 2026-12-24), so letting it go is that fire alone.
inline bool WrittenByServer(int kind) {
    return kind != kMortar;
}
// Thrown by the game's aim button, not its fire: C4, whose fire is the detonator's (its fire logic 5; the bench of 2026-12-23: fire left its count at
// 1/5, aim threw one, 1/5 -> 1/4). The others leave by fire. So with C4 out the VR trigger, the game's fire as ever, sets off what was thrown.
inline bool ThrownByAim(int kind) {
    return kind == kC4;
}

// A gadget's kind by its slot name (the told slots; itemrows' names), kNone for anything else.
inline int GadgetOf(const char* name) {
    if (!name)
        return 0;
    auto has = [&](const char* part) {
        for (const char* p = name; *p; ++p) {
            const char* a = p;
            const char* b = part;
            while (*a && *b && *a == *b)
                ++a, ++b;
            if (!*b)
                return true;
        }
        return false;
    };
    return has("Medicbag/MedicBag")   ? kMedicBag
           : has("Ammobag/Ammobag")   ? kAmmoBox
           : has("Gadgets/C4/C4")     ? kC4
           : has("Claymore/Claymore") ? kClaymore
           : has("Gadgets/M15/M15")   ? kM15
           : has("T-UGS/T-UGS")       ? kTugs
           : has("RadioBeacon/Radio_Beacon") ? kBeacon
           : has("M224/M224") && !has("M224_SP") ? kMortar
                                      : kNone;
}

}  // namespace bagthrow
