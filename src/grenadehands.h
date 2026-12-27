#pragma once

// Grenades by hand, the gestures (issue #60, for #54; the owner's layout of 2026-12-02): the off hand takes a grenade at the right chest
// (bodyzones' kGrenade, #56), the gun hand pulls the pin, a let-go throws it with the hand's speed, drops it at the hand (the pin out, the hand
// slow) or puts it back (the pin in, tracking lost). Engine-free: room metres (OpenXR LOCAL), no game calls, no logs, header only;
// tools/grenadehandstest.cpp runs it. The throw in the game is #54's; the grenade drawn in the hand and on the chest #55's.
//
// Ported from BF4-VR (..\..\bf4-vr): src/weapon/grenade_hands.* (grenade_hands::update, velocity_ending, release_velocity: the take, the pin
// with its squeeze grace, the teeth, either hand, the fastest 80 ms velocity of the last 0.15 s), and its tests/reload_test.cpp grenade cases.
// Changed here: the pin's reach 10 cm (BF4-VR 12; #60 as filed), the take's reach scaled with the player's height as bodyzones' radii are (#56's
// review), the place from bodyzones, and both grips the grenade's for the whole hold (#60's goal: the gun hand's grip belongs to the pin; BF4-VR
// claimed the pin hand's only within the pin's reach).

#include <cmath>

#include "bodyzones.h"

namespace grenadehands {

using bodyzones::V3;

// The grenade's place in the room: bodyzones' right chest for a body at yaw with its levelled eyes at head (mirrored left-handed).
inline V3 GrenadePlace(const V3& head, float yaw, bool leftHanded, const bodyzones::Size& size) {
    return bodyzones::BodyPoint(head, yaw, bodyzones::kGrenade, leftHanded, size);
}

// The mouth, where the pin is bitten (the owner 2026-12-21: "bring the grenade below your eyes, near the mouth, to arm it"; BF4-VR's point, 2026-11-14):
// 10 cm below the eyes and 8 cm ahead of them, in the head's own frame (y up, -z ahead), so it turns and tips with the head. Its place in the room
// for the head's pose (eyes: the headset's own point between the eyes, not levelled: a head bowed brings its mouth down and forward with it).
inline constexpr V3 kMouthFromEyes{0.0f, -0.10f, -0.08f};
inline V3 MouthPoint(const V3& eyes, const bodyzones::Q4& q) {
    const V3 m = bodyzones::Rotate(q, kMouthFromEyes);
    return {eyes.x + m.x, eyes.y + m.y, eyes.z + m.z};
}

struct Frame {
    float seconds = 0.0f;  // since the last Update
    bool handsValid = false;
    V3 offHand;   // holds and throws the grenade
    V3 gunHand;   // pulls the pin
    V3 grenade;   // its place on the chest (GrenadePlace)
    bool offGrip = false, gunGrip = false;
    bool haveGrenade = true;  // the game still has one to throw
    // The gun away (dropped, on the sling): the gun hand may take the grenade too; it then holds and throws, and the off hand pulls the pin.
    bool eitherHand = false;
    // The off hand free to take one (grenadefree::MayTake: nothing in it; BF4-VR's off_holds_gun, made general). Together mode sets both from
    // hands.cpp's record: eitherHand the gun hand's, offFree the off hand's (the owner 2026-12-21: either hand, as long as it's a true free hand).
    bool offFree = true;
    // The mouth: a grenade held there a moment takes its pin in the teeth; yanked away, the pin comes out (BF4-VR, the owner's idea 2026-11-14).
    bool hasMouth = false;
    V3 mouth;
    // A let-go in a throw's motion throws with the pin still in: it comes out on the way (the owner's match of 2026-12-27: 12 taken, 10 "put back" 0.15 to
    // 2 s later, all meant as throws).
    bool quickThrow = false;
    float reachScale = 1.0f;  // bodyzones::Size::scale: the take's reach grows with the player
};

enum class Event {
    None,
    Taken,
    PinPulled,
    Thrown,   // velocity and position
    Dropped,  // the pin out, let go without a throw: falls at the hand
    PutBack,  // the pin in (or tracking lost): back on the chest
};

struct Result {
    Event event = Event::None;
    V3 velocity;  // Thrown, Dropped: the hand's at the let-go
    V3 position;  // where it leaves the hand
    bool holding = false;
    bool armed = false;
    bool offBusy = false;   // the off hand's grip is the grenade's, not the game's
    bool gunBusy = false;   // the gun hand's grip is the pin's (or the grenade's), not the gun's
    int hand = 0;           // the hand holding it: 0 the off hand, 1 the gun hand (eitherHand)
    bool pinBitten = false;  // the pin in the teeth: yank the grenade away to pull it
    bool biteNow = false;    // this Update the teeth took it (a tick)
    bool quick = false;      // Thrown with the pin still in (Frame::quickThrow)
    bool lost = false;       // PutBack: the hands' tracking lost, not a let-go
    float held = 0.0f;       // Thrown, Dropped, PutBack: seconds since it was taken
    bool byTeeth = false;    // PinPulled: by the teeth (pinBitten is already false on that Update: the pin is out of them)
};

struct Config {
    float reachTake = 0.14f;      // the grenade's place (times Frame::reachScale; 10 cm before #131, the owner: "much larger")
    float reachPin = 0.13f;       // the other hand this close to the grenade takes the pin (13 cm since #124: at 10 the owner couldn't find it, and two
                                  // controllers' rings bump before their grip points are 10 cm apart)
    float pinPull = 0.05f;        // pulled this far = the pin out
    float pinPressGrace = 0.4f;   // a squeeze this recent still takes the pin on arriving (not one held on the gun)
    float throwSpeed = 1.5f;      // m/s at the let-go that makes a throw
    float quickSpeed = 2.0f;      // m/s, the hand moving away from the chest: a throw with the pin in (quickThrow)
    float velocityWindow = 0.08f;  // seconds of the hand's motion in one velocity
    float releaseLookback = 0.15f;  // the throw is the fastest such velocity this long before the let-go
    float mouthReach = 0.10f;     // the holding hand this close to the mouth ...
    float biteSeconds = 0.15f;    // ... this long: the pin in the teeth
    float mouthPull = 0.18f;      // then this far from the mouth: the pin out
    // The launch (#124: "it does not throw very far at all": seven throws in the headset left the hand at 3.9-6.9 m/s and went to the game as they were,
    // where a real throw leaves at 15-20 and the game's own at 18): a throw's hand speed times throwScale, never past throwMost. A drop stays as slow as
    // the hand (LaunchVelocity).
    float throwScale = 2.5f;
    float throwMost = 18.25f;     // m/s: the game's own throw (its data's (0, 3, 18))
};

// The velocity the game is given for a let-go: a throw's scaled (Config::throwScale) and capped (throwMost), a drop's as the hand gave it.
inline V3 LaunchVelocity(const V3& hand, bool thrown, const Config& c = {}) {
    if (!thrown)
        return hand;
    V3 v{hand.x * c.throwScale, hand.y * c.throwScale, hand.z * c.throwScale};
    const float speed = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (speed > c.throwMost && speed > 0.0f) {
        const float k = c.throwMost / speed;
        v = {v.x * k, v.y * k, v.z * k};
    }
    return v;
}

// A grip as the grenade reads it (#124: taken, then "put back (the pin in)" 0.5 s later, twice in the headset): closed past kOn, open only once under kOff
// for kFrames frames in a row. A grip resting near half-closed read as open for one frame and let the grenade go. The campaign's grenade.h has the same
// numbers (kTake, kLetGo, letGoFrames).
struct GripLatch {
    static constexpr float kOn = 0.6f, kOff = 0.35f;
    static constexpr int kFrames = 2;
    bool closed = false;
    int under = 0;
    bool Step(float squeeze) {
        if (!closed) {
            closed = squeeze > kOn;
            under = 0;
        } else if (squeeze < kOff) {
            if (++under >= kFrames)
                closed = false, under = 0;
        } else {
            under = 0;
        }
        return closed;
    }
};

class Hands {
public:
    explicit Hands(const Config& config = {}) : config_(config) {}

    void Reset() { *this = Hands(config_); }
    bool Holding() const { return holding_; }
    int Holder() const { return holder_; }  // the hand holding it while Holding: 0 the off hand, 1 the gun hand

    Result Update(const Frame& f) {
        Result r;
        const bool offPressed = f.offGrip && !lastOffGrip_, offReleased = !f.offGrip && lastOffGrip_;
        const bool gunPressed = f.gunGrip && !lastGunGrip_, gunReleased = !f.gunGrip && lastGunGrip_;
        lastOffGrip_ = f.offGrip;
        lastGunGrip_ = f.gunGrip;
        clock_ += f.seconds;
        if (offPressed)
            offPressedAt_ = clock_;
        if (gunPressed)
            gunPressedAt_ = clock_;

        if (!f.handsValid) {
            // Tracking lost: a grenade held goes back (never a throw from a stale pose).
            if (holding_)
                r.event = Event::PutBack, r.lost = true, r.held = clock_ - takenAt_;
            holding_ = armed_ = pinHeld_ = bitten_ = false;
            biteTime_ = 0.0f;
            historyCount_ = 0;
            return r;
        }

        const float reach = config_.reachTake * (f.reachScale > 0.0f && std::isfinite(f.reachScale) ? f.reachScale : 1.0f);
        const bool offNear = f.offFree && Length(Minus(f.offHand, f.grenade)) < reach;
        const bool gunNear = f.eitherHand && Length(Minus(f.gunHand, f.grenade)) < reach;
        if (!holding_ && f.haveGrenade && ((offPressed && offNear) || (gunPressed && gunNear))) {
            holding_ = true;
            holder_ = offPressed && offNear ? 0 : 1;
            armed_ = pinHeld_ = bitten_ = false;
            biteTime_ = 0.0f;
            historyCount_ = 0;
            takenAt_ = clock_;
            r.event = Event::Taken;
        }
        // The holding hand and the pin's, by who took it.
        const bool gunHolds = holding_ && holder_ == 1;
        const V3 holder = gunHolds ? f.gunHand : f.offHand;
        const V3 puller = gunHolds ? f.offHand : f.gunHand;
        const bool pullerGrip = gunHolds ? f.offGrip : f.gunGrip;
        // A squeeze made on the way to the ring counts when the hand gets there (BF4-VR, the owner 2026-11-24: the pin by hand was hard).
        const bool pullerSqueezedLately = pullerGrip && clock_ - (gunHolds ? offPressedAt_ : gunPressedAt_) <= config_.pinPressGrace;
        const bool holderReleased = gunHolds ? gunReleased : offReleased;
        history_[historyNext_] = {clock_, holder};
        historyNext_ = (historyNext_ + 1) % kHistory;
        historyCount_ = historyCount_ < kHistory ? historyCount_ + 1 : kHistory;
        const float pinDistance = Length(Minus(puller, holder));

        if (holding_ && r.event != Event::Taken) {
            if (!armed_ && f.hasMouth) {
                const float toMouth = Length(Minus(holder, f.mouth));
                if (!bitten_) {
                    biteTime_ = toMouth < config_.mouthReach ? biteTime_ + f.seconds : 0.0f;
                    if (biteTime_ >= config_.biteSeconds)
                        bitten_ = r.biteNow = true;
                } else if (toMouth > config_.mouthPull) {
                    armed_ = true;
                    bitten_ = pinHeld_ = false;
                    r.event = Event::PinPulled;
                    r.byTeeth = true;
                }
            }
            if (!armed_) {
                if (!pinHeld_ && pullerSqueezedLately && pinDistance < config_.reachPin) {
                    pinHeld_ = true;
                    pinStart_ = puller;
                }
                if (pinHeld_ && !pullerGrip)
                    pinHeld_ = false;  // let go of the pin before it came out
                if (pinHeld_ && pinDistance > config_.reachPin * 0.5f && Length(Minus(puller, pinStart_)) >= config_.pinPull) {
                    armed_ = true;
                    pinHeld_ = bitten_ = false;
                    r.event = Event::PinPulled;
                }
            }
            if (holderReleased) {
                const V3 v = ReleaseVelocity();
                r.position = holder;
                r.velocity = v;
                r.held = clock_ - takenAt_;
                // (Away from its place on the chest: a hand quickly bringing it back there never throws it.)
                const V3 out = Minus(holder, f.grenade);
                r.quick = !armed_ && f.quickThrow && Length(v) >= config_.quickSpeed && v.x * out.x + v.y * out.y + v.z * out.z > 0.0f;
                r.event = r.quick ? Event::Thrown : !armed_ ? Event::PutBack : Length(v) >= config_.throwSpeed ? Event::Thrown : Event::Dropped;
                holding_ = armed_ = pinHeld_ = bitten_ = false;
                biteTime_ = 0.0f;
            }
        }

        r.holding = holding_;
        r.pinBitten = holding_ && bitten_;
        r.armed = armed_;
        r.hand = holder_;
        // Both grips are the grenade's for the whole hold: the holding hand's, and the pin hand's wherever it is (BF4-VR claimed the pin hand's only
        // within the pin's reach; here a grip let go of drops the gun (input.cpp: the right grip holds it), and the pin's own motion is "let go of
        // the gun, close the hand on the way to the ring": the gun must not see that let-go). A hand at the grenade's place claims its grip before.
        // (A hand near the place claims only with a grenade there to take: with none, a low-ready hand by the right chest keeps its own grip, #54's review.)
        r.offBusy = holding_ || (offNear && f.haveGrenade);
        r.gunBusy = holding_ || (gunNear && f.haveGrenade);
        return r;
    }

private:
    static constexpr int kHistory = 32;
    struct Sample {
        float time = 0.0f;
        V3 at;
    };

    static V3 Minus(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    static float Length(const V3& a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

    // The holding hand's mean velocity over velocityWindow, ending at the sample back samples old (0 the newest).
    V3 VelocityEnding(int back) const {
        if (historyCount_ - back < 2)
            return {};
        const Sample& newest = history_[(historyNext_ + kHistory - 1 - back) % kHistory];
        const Sample* oldest = &newest;
        for (int i = back + 2; i <= historyCount_; ++i) {
            const Sample& s = history_[(historyNext_ + kHistory - i) % kHistory];
            oldest = &s;
            if (newest.time - s.time >= config_.velocityWindow)
                break;
        }
        const float dt = newest.time - oldest->time;
        if (dt <= 1e-4f)
            return {};
        const V3 d = Minus(newest.at, oldest->at);
        return {d.x / dt, d.y / dt, d.z / dt};
    }

    // Hands slow down just before the fingers open: the fastest motion shortly before the let-go.
    V3 ReleaseVelocity() const {
        if (historyCount_ == 0)
            return {};
        const float now = history_[(historyNext_ + kHistory - 1) % kHistory].time;
        V3 best;
        float bestSpeed = -1.0f;
        for (int back = 0; back < historyCount_; ++back) {
            if (now - history_[(historyNext_ + kHistory - 1 - back) % kHistory].time > config_.releaseLookback)
                break;
            const V3 v = VelocityEnding(back);
            const float speed = Length(v);
            if (speed > bestSpeed)
                bestSpeed = speed, best = v;
        }
        return best;
    }

    Config config_;
    bool lastOffGrip_ = false, lastGunGrip_ = false;
    bool holding_ = false;
    int holder_ = 0;
    bool armed_ = false, pinHeld_ = false, bitten_ = false;
    float biteTime_ = 0.0f;
    V3 pinStart_;
    float clock_ = 0.0f, takenAt_ = 0.0f;
    float offPressedAt_ = -1e9f, gunPressedAt_ = -1e9f;
    Sample history_[kHistory];
    int historyCount_ = 0, historyNext_ = 0;
};

inline const char* EventName(Event e) {
    switch (e) {
    case Event::None: return "none";
    case Event::Taken: return "taken";
    case Event::PinPulled: return "pin pulled";
    case Event::Thrown: return "thrown";
    case Event::Dropped: return "dropped";
    case Event::PutBack: return "put back";
    }
    return "?";
}

}  // namespace grenadehands
