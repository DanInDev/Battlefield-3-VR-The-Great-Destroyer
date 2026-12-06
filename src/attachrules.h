#pragma once
// The attachments used by hand the way the real ones are (#78, step 2; #83): engine-free rules the hands read, with no game or drawing in them.
//   - Tactical light and laser: the support hand's thumb on the part's switch. A tap toggles it; a press held past kMomentary lights it only while
//     held, as a real light's pressure switch does. Pressed while already on, it stays on whatever the press.
//   - Foregrip: the support hand closed within kGripReach of the grip takes it, and lets go when it opens. Held, the recoil the hands feel is scaled
//     by kForegripRecoil (steadier).
//   - Bipod: legs folded and unfolded by hand. It rests only with the legs out and a surface under the feet within the legs' length; rested, the
//     gun swings within the bipod's limits around where it was laid. Past them, or lifted off, it isn't rested any more; swung past them it is
//     laid again only once lifted clear (no flicker of re-laying at the limit).
//   - Parts that change the gun: the Straight Pull Bolt (a turn bolt cycles back and forward only), the Extended Mag, the M1014's tube extension.
//     They change a gunmech::Traits (#81).
//   - Optics: each one's magnification (#78's list) and whether it glints.
// Numbers marked "tuning" are first guesses for the headset to settle (docs/HEADSET-CHECKS.md once the hands use them).

#include <array>
#include <cmath>
#include <string_view>

#include "gunmech.h"

namespace attachrules {

// ---- Light and laser: a thumb switch ----
constexpr double kMomentary = 0.35;   // s: a press held longer is momentary, shorter a tap (tuning)
constexpr double kThumbReach = 0.03;  // m: the thumb tip this close to the switch presses it (tuning)

class ThumbSwitch {
public:
    // The thumb pressed on the switch at time t (s), `distance` from it: a press only within reach. Lit at once while pressed.
    bool Press(double t, double distance) {
        if (pressed_ || distance > kThumbReach)
            return false;
        pressed_ = true, pressedAt_ = t, wasOn_ = on_;
        return true;
    }
    // Let go at time t: a tap toggles what it was; a hold leaves it as it was (off again after a momentary press, still on if it was on).
    void Release(double t) {
        if (!pressed_)
            return;
        pressed_ = false;
        on_ = (t - pressedAt_ < kMomentary) ? !wasOn_ : wasOn_;
    }
    bool Lit() const { return pressed_ || on_; }
    bool Pressed() const { return pressed_; }

private:
    bool on_ = false, pressed_ = false, wasOn_ = false;
    double pressedAt_ = 0;
};

// ---- Foregrip ----
constexpr double kGripReach = 0.08;       // m: the support hand's palm this close to the grip takes it when it closes (tuning)
constexpr double kForegripRecoil = 0.8;   // the recoil the hands feel with the grip held (tuning)

class Foregrip {
public:
    // Each frame: the support hand's palm `distance` from the grip, and whether the hand is closed. Closing within reach takes it; opening lets go.
    // Held, it stays held wherever the hand is (the hand moves the gun).
    void Update(double distance, bool closed) {
        if (!closed)
            held_ = false;
        else if (!held_ && !wasClosed_ && distance <= kGripReach)
            held_ = true;  // (a fist made elsewhere and moved onto the grip doesn't take it: the hand closes on it)
        wasClosed_ = closed;
    }
    bool Held() const { return held_; }
    double RecoilScale() const { return held_ ? kForegripRecoil : 1.0; }

private:
    bool held_ = false, wasClosed_ = false;
};

// ---- Bipod ----
constexpr double kLegLength = 0.23;  // m: from the barrel to the feet, legs out (a Harris-type bipod's 6-9 in; tuning)
constexpr double kLiftSlack = 0.02;  // m: the feet this far off the surface lift it off
constexpr double kSwingYaw = 30;     // degrees either side of where it was laid (tuning)
constexpr double kSwingPitch = 15;   // degrees up or down (tuning)

class Bipod {
public:
    void Unfold() { out_ = true; }
    void Fold() { out_ = false, rested_ = false; }
    bool Out() const { return out_; }

    // Each frame: the surface's distance under the bipod's hinge (negative or huge: none), the gun's yaw and pitch (degrees).
    void Update(double surfaceBelow, double yaw, double pitch) {
        const bool touching = out_ && surfaceBelow >= 0 && surfaceBelow <= kLegLength;
        if (!rested_) {
            if (!touching)
                needLift_ = false;  // clear of the surface: it can be laid again
            else if (!needLift_)
                rested_ = true, yaw0_ = yaw, pitch0_ = pitch;  // laid: the swing is measured from here
            return;
        }
        const bool lifted = !out_ || surfaceBelow < 0 || surfaceBelow > kLegLength + kLiftSlack;
        const bool swungOut = std::fabs(Wrap(yaw - yaw0_)) > kSwingYaw || std::fabs(pitch - pitch0_) > kSwingPitch;
        if (lifted || swungOut)
            rested_ = false, needLift_ = swungOut && !lifted;  // swung off its feet: laid again only after lifting it clear
    }
    bool Rested() const { return rested_; }

private:
    static double Wrap(double d) {
        while (d > 180)
            d -= 360;
        while (d < -180)
            d += 360;
        return d;
    }
    bool out_ = false, rested_ = false, needLift_ = false;
    double yaw0_ = 0, pitch0_ = 0;
};

// ---- Parts that change the gun ----
struct Parts {
    bool straightPull = false;  // the Straight Pull Bolt (turn-bolt rifles)
    int extendedMag = 0;        // the Extended Mag's capacity (the gun's own number: #37); a belt-fed's box is 200 whatever is given
    bool tubeExtension = false; // the M1014's tube extension: two more shells
};
constexpr int kBeltBoxExtended = 200;  // #78: the LMGs' Extended Mag is the 200-round box
constexpr int kTubeExtension = 2;      // #78: the M1014's 5 to 7

// The traits with the parts on. A part that doesn't fit the gun changes nothing (a straight pull on a gun without a turn bolt, a tube extension
// on a magazine gun, an extended magazine on a tube or cylinder).
inline gunmech::Traits Apply(gunmech::Traits t, const Parts& p) {
    using gunmech::Cycle;
    using gunmech::Feed;
    if (p.straightPull && t.cycle == Cycle::kBolt)
        t.cycle = Cycle::kStraightPull;
    if (p.tubeExtension && t.feed == Feed::kTube)
        t.capacity += kTubeExtension;
    if (p.extendedMag > 0 && t.feed != Feed::kTube && t.feed != Feed::kCylinder)
        t.capacity = t.feed == Feed::kBelt ? kBeltBoxExtended : p.extendedMag;
    return t;
}

// ---- Optics ----
struct Optic {
    std::string_view name;
    double magnification;  // 1 for a red dot or holographic sight; the view through the glass at the eye
    bool thermal;          // the IRNV: the thermal picture only through the glass
    bool glint;            // a scope glint seen by others
    bool checked;          // false: "?" in #78 (the rifle scope may be two models: 6x and 8x; glints besides the Ballistic's to see)
};

inline const std::array<Optic, 13>& Optics() {
    static const std::array<Optic, 13> kOptics = {{
        {"Iron sights", 1, false, false, true},
        {"ACOG", 4, false, false, true},
        {"Holographic", 1, false, false, true},
        {"Kobra", 1, false, false, true},
        {"PKA-S", 1, false, false, true},
        {"Reflex", 1, false, false, true},
        {"IRNV", 1, true, false, true},
        {"PK-A", 3.4, false, false, true},
        {"M145", 3.4, false, false, true},
        {"PSO-1", 4, false, false, true},
        {"PKS-07", 7, false, false, false},
        {"Rifle scope", 8, false, false, false},
        {"Ballistic", 12, false, true, true},
    }};
    return kOptics;
}

inline const Optic* FindOptic(std::string_view name) {
    for (const Optic& o : Optics())
        if (o.name == name)
            return &o;
    return nullptr;
}

}  // namespace attachrules
