#pragma once
// Launchers used by hand the way the real ones are (#88; #39 wires them to the hands): engine-free, nothing of the game here.
//   - RPG-7V2: the round pushed into the muzzle, lined up with the tube; the hammer cocked by the thumb; fires loaded and cocked.
//   - SMAW: the spent container twisted loose and pulled off the back; a new one mated at the back, lined up, and twisted locked.
//   - FIM-92 Stinger / SA-18 Igla / FGM-148 Javelin: the gripstock (the Javelin's CLU) moved onto a new tube from the back, seated lined up;
//     the Stinger's IFF aerial lifted by hand after (as BF3's reload ends); a lock only with the sight at the eye; a shot only locked (BF3's).
//     The Javelin's seeker cool-down (about 10 s, the real one) is an option, off: BF3 has none.
//   - M320 (underslung or alone): the barrel release pushed, the breech swung out to the left; no extractor, so the case is pulled out by its
//     rim or tips out with the muzzle up; a round in only open and empty; swung shut it latches; double action only: fires shut and loaded.
//   - M26 MASS: gunmech's straight-pull bolt and a 5-round box (M26Traits).
// Sources: docs/research/weapons-catalog.md 3.2, 4.5, 4.10.9; docs/research/smaw.md; mp-loadouts.md (the RU names).
// Numbers marked "tuning" are first guesses for the headset.

#include <algorithm>
#include <string_view>

#include "gunmech.h"

namespace launcherrules {

// ---- Lining up: a round, a container or a tube brought to its place ----
constexpr double kMateReach = 0.08;  // m: the item's mating end this close to the load point (tuning)
constexpr double kLinedUp = 0.94;    // cos 20 degrees: the item's axis along the launcher's (tuning)

// `gap`: the item's mating end to the load point (m); `cosAxis`: the cosine between the item's axis and the launcher's.
inline bool Mates(double gap, double cosAxis) { return gap >= 0 && gap <= kMateReach && cosAxis >= kLinedUp; }

enum class Kind { kRpg7, kSmaw, kStinger, kIgla, kJavelin, kM320, kM26, kUnknown };
inline Kind KindOf(std::string_view name) {
    if (name == "SMAW")
        return Kind::kSmaw;
    if (name == "RPG-7V2")
        return Kind::kRpg7;
    if (name == "FIM-92 Stinger")
        return Kind::kStinger;
    if (name == "SA-18 Igla")
        return Kind::kIgla;
    if (name == "FGM-148 Javelin")
        return Kind::kJavelin;
    if (name == "M320")
        return Kind::kM320;
    if (name == "M26 MASS")
        return Kind::kM26;
    return Kind::kUnknown;  // (a typo or a launcher not here, the AT4: no launcher's rules by accident)
}

// ---- RPG-7V2 ----
class Rpg7 {
public:
    // The round's tail pushed into the muzzle (as carried: empty).
    bool Load(double gap, double cosAxis) {
        if (loaded_ || !Mates(gap, cosAxis))
            return false;
        loaded_ = true;
        return true;
    }
    // The thumb cocks the external hammer.
    bool CockHammer() {
        if (cocked_)
            return false;
        cocked_ = true;
        return true;
    }
    // The trigger: an uncocked hammer does nothing; a cocked one falls (fires a loaded round, clicks on none).
    bool Trigger() {
        if (!cocked_)
            return false;
        cocked_ = false;
        if (!loaded_)
            return false;
        loaded_ = false;
        return true;
    }
    bool Loaded() const { return loaded_; }
    bool Cocked() const { return cocked_; }

private:
    bool loaded_ = false, cocked_ = false;
};

// ---- SMAW ----
class Smaw {
public:
    enum class Back { kNone, kMated, kLocked };  // the container at the back: none, mated but loose, twisted locked

    // Twisted to lock (true) or loosen (false).
    bool Twist(bool lock) {
        if (lock && back_ == Back::kMated)
            return back_ = Back::kLocked, true;
        if (!lock && back_ == Back::kLocked)
            return back_ = Back::kMated, true;
        return false;
    }
    // Pulled off the back: only a loosened container comes off (a locked one doesn't).
    bool PullOff() {
        if (back_ != Back::kMated)
            return false;
        back_ = Back::kNone, spent_ = false;
        return true;
    }
    // A new container from the back mated, lined up, onto an empty back.
    bool Mate(double gap, double cosAxis) {
        if (back_ != Back::kNone || !Mates(gap, cosAxis))
            return false;
        back_ = Back::kMated, spent_ = false;
        return true;
    }
    bool Trigger() {
        if (back_ != Back::kLocked || spent_)
            return false;
        spent_ = true;
        return true;
    }
    Back BackState() const { return back_; }
    bool Spent() const { return spent_; }

private:
    Back back_ = Back::kLocked;  // as carried: a rocket locked on
    bool spent_ = false;
};

// ---- Stinger, Igla, Javelin: a gripstock (the CLU) on a throw-away tube ----
constexpr double kEyeReach = 0.10;       // m: the sight this close to the eye is at the eye (tuning)
constexpr double kAlongView = 0.97;      // cos 14 degrees: the tube along the view (tuning)
constexpr double kSeekerCoolTime = 10.0; // s: the Javelin's seeker cool-down, the real one's (only with Options::seekerCool)

struct TubeOptions {
    bool seekerCool = false;  // the Javelin's seeker cools after a new tube (real: about 10 s); BF3 has none
};

class TubeLauncher {
public:
    explicit TubeLauncher(Kind k, const TubeOptions& o = {}) : kind_(k), o_(o) {}

    // The gripstock (CLU) taken off the tube: the tube dropped, the Stinger's aerial folded with it (as BF3's reload shows).
    bool TakeOff() {
        if (!onTube_)
            return false;
        onTube_ = false;
        if (kind_ == Kind::kStinger)
            aerialUp_ = false;
        return true;
    }
    // Onto a new tube from the back, lined up.
    bool Seat(double gap, double cosAxis) {
        if (onTube_ || !Mates(gap, cosAxis))
            return false;
        onTube_ = true, fired_ = false, cooled_ = 0;
        return true;
    }
    // The Stinger's IFF aerial lifted by hand (the others have none to lift).
    bool LiftAerial() {
        if (kind_ != Kind::kStinger || aerialUp_)
            return false;
        aerialUp_ = true;
        return true;
    }
    void Update(double dt) { cooled_ += dt; }
    // A lock allowed now: on a live tube, the aerial up (Stinger), cooled (option), the sight at the eye and the tube along the view.
    // The aerial is BF3's convention, not the real Stinger's: its IFF aerial only asks friend or foe (the seeker's lock needs the battery-coolant
    // unit), and it belongs to the gripstock. It stands in for BF3's reload, which ends with the hand lifting it.
    // `eyeGap`: the sight to the eye (m); `cosView`: the cosine between the tube's axis and the view.
    bool CanLock(double eyeGap, double cosView) const {
        if (!onTube_ || fired_)
            return false;
        if (kind_ == Kind::kStinger && !aerialUp_)
            return false;
        if (kind_ == Kind::kJavelin && o_.seekerCool && cooled_ < kSeekerCoolTime)
            return false;
        return eyeGap >= 0 && eyeGap <= kEyeReach && cosView >= kAlongView;
    }
    // The trigger: fires only locked (as BF3's), once per tube.
    bool Trigger(bool locked) {
        if (!onTube_ || fired_ || !locked)
            return false;
        fired_ = true;
        return true;
    }
    bool OnTube() const { return onTube_; }
    bool Fired() const { return fired_; }
    bool AerialUp() const { return aerialUp_; }

private:
    Kind kind_;
    TubeOptions o_;
    bool onTube_ = true, fired_ = false, aerialUp_ = true;
    double cooled_ = kSeekerCoolTime;  // as carried: ready
};

// ---- M320 ----
constexpr double kBreechOpen = 25.0;   // degrees: swung out this far the breech takes a round (tuning; the game's springs 15 open by itself)
constexpr double kBreechShut = 2.0;    // degrees: swung back within this it latches
constexpr double kBreechMax = 45.0;    // its stop
constexpr double kTipsOut = 0.7;       // the muzzle this far up (the barrel's axis against straight up, cosine): a spent case falls out (tuning)

class M320 {
public:
    enum class Chamber { kEmpty, kLive, kSpent };

    // The barrel release in front of the trigger guard pushed up: the breech is free to swing.
    bool PressRelease() {
        if (!latched_)
            return false;
        latched_ = false;
        return true;
    }
    // The hand swings the breech out to `degrees` (to the left); back to shut it latches.
    void Swing(double degrees) {
        if (latched_)
            return;
        angle_ = std::clamp(degrees, 0.0, kBreechMax);
        if (angle_ <= kBreechShut)
            angle_ = 0, latched_ = true;
    }
    bool Open() const { return !latched_ && angle_ >= kBreechOpen; }
    // No extractor: what is in the open breech, a spent case or a live round (unloading), pulled out by its rim or tipped out with the muzzle
    // up (`cosMuzzleUp`).
    bool PullCase() {
        if (!Open() || chamber_ == Chamber::kEmpty)
            return false;
        chamber_ = Chamber::kEmpty;
        return true;
    }
    bool Tip(double cosMuzzleUp) { return cosMuzzleUp >= kTipsOut && PullCase(); }
    // A round in: only open, empty and lined up.
    bool LoadRound(double gap, double cosAxis) {
        if (!Open() || chamber_ != Chamber::kEmpty || !Mates(gap, cosAxis))
            return false;
        chamber_ = Chamber::kLive;
        return true;
    }
    // Double action only: shut and loaded fires; nothing to cock.
    bool Trigger() {
        if (!latched_ || chamber_ != Chamber::kLive)
            return false;
        chamber_ = Chamber::kSpent;
        return true;
    }
    Chamber ChamberState() const { return chamber_; }
    bool Latched() const { return latched_; }

private:
    bool latched_ = true;
    double angle_ = 0;
    Chamber chamber_ = Chamber::kLive;  // as carried: loaded
};

// ---- M26 MASS: a straight-pull bolt on a 5-round box (gunmech runs it) ----
// The magazine release and whether the bolt holds open on empty are unchecked (a bench item): a button, no hold-open, as a first guess.
inline gunmech::Traits M26Traits() {
    gunmech::Traits t;
    t.feed = gunmech::Feed::kBox;
    t.release = gunmech::Release::kButton;
    t.holdOpen = false;
    t.boltCatch = false;
    t.cycle = gunmech::Cycle::kStraightPull;
    t.capacity = 5;
    t.dropFree = true;
    return t;
}

}  // namespace launcherrules
