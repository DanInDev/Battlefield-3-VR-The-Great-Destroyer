#pragma once
// Sidearm triggers as the real ones (#79; #87), read on the controller's analogue trigger (0 out, 1 all the way): engine-free.
//   - Single action (M1911, 93R): a short, light pull that breaks early. Double action / single action (M9, MP443): from a lowered hammer the
//     pull is long and breaks late; each shot's slide cocks the hammer, so the next pulls are short. Striker (G17C, G18): one middle pull.
//     Revolvers (.44 Magnum, MP412): double action, long, unless the hammer is thumbed back (#84), then short.
//   - A pull fires once at its break point; the trigger must be let out past the reset point before the next (auto: fires while held).
//   - The M9's decocker drops a cocked hammer without firing: the next pull is double action again.
//   - The 93R's front grip folds under the trigger guard: the support hand holds it only unfolded.
//   - The M1911's grip safety: an option (BF3 has no safety, off): it fires only with the grip held.
// The break and reset points are tuning for the controllers' triggers.

#include <string_view>

namespace pistolrules {

enum class Action { kSingle, kDoubleSingle, kStriker, kRevolver };

constexpr double kBreakSingle = 0.45;  // the trigger's travel where each action breaks (tuning)
constexpr double kBreakStriker = 0.65;
constexpr double kBreakDouble = 0.90;
constexpr double kReset = 0.25;  // let out below this, the trigger has reset (tuning)

inline Action ActionOf(std::string_view name) {
    if (name == "M1911" || name == "93R")
        return Action::kSingle;
    if (name == "M9" || name == "MP443")
        return Action::kDoubleSingle;
    if (name == ".44 Magnum" || name == "MP412 Rex")
        return Action::kRevolver;
    return Action::kStriker;  // G17C, G18
}

// What one pistol has beyond its action (the real guns, #79): the decocker is the M9's alone (the MP443 Grach has a frame safety, no
// decocker), the grip safety the M1911's alone (the 93R has none).
struct Features {
    Action action = Action::kStriker;
    bool decocker = false;
    bool gripSafety = false;
};
inline Features FeaturesOf(std::string_view name) {
    return {ActionOf(name), name == "M9", name == "M1911"};
}

struct Options {
    bool gripSafety = false;  // honour the M1911's grip safety (BF3 has none): the owner decides
};

class Trigger {
public:
    explicit Trigger(const Features& f, const Options& o = {}) : action_(f.action), f_(f), o_(o) {}
    explicit Trigger(std::string_view name, const Options& o = {}) : Trigger(FeaturesOf(name), o) {}

    // Where this pull breaks now.
    double BreakPoint() const {
        switch (action_) {
        case Action::kSingle: return kBreakSingle;
        case Action::kStriker: return kBreakStriker;
        case Action::kDoubleSingle: return hammerBack_ ? kBreakSingle : kBreakDouble;
        case Action::kRevolver: return thumbed_ ? kBreakSingle : kBreakDouble;
        }
        return kBreakStriker;
    }

    // Each frame: the trigger's travel, whether the hand holds the grip (for the grip safety), the gun on auto (the G18). True: a shot this frame
    // (the gun fires it, gunmech counts it; a DA/SA pistol's slide then cocks its hammer: Fired()).
    bool Update(double travel, bool gripHeld = true, bool automatic = false) {
        if (travel < kReset)
            reset_ = true;
        if (o_.gripSafety && f_.gripSafety && !gripHeld)
            return false;
        if (travel >= BreakPoint() && (reset_ || automatic)) {
            reset_ = false;
            hammerBack_ = false, thumbed_ = false;  // the hammer falls at the break; only a shot's slide cocks it again (Fired)
            return true;
        }
        return false;
    }
    // The shot's slide cycled: the DA/SA hammer is left cocked. Not called (an empty chamber, a dud): the next pull is double action.
    void Fired() {
        if (action_ == Action::kDoubleSingle)
            hammerBack_ = true;
    }
    // The M9's decocker: the hammer down without a shot.
    bool Decock() {
        if (!f_.decocker || !hammerBack_)
            return false;
        hammerBack_ = false;
        return true;
    }
    // A revolver's hammer thumbed back (gunmech::Gun::ThumbHammer turns the cylinder).
    void ThumbBack() {
        if (action_ == Action::kRevolver)
            thumbed_ = true;
    }
    // The slide racked by hand: a DA/SA hammer cocked (as each shot does).
    void Racked() {
        if (action_ == Action::kDoubleSingle)
            hammerBack_ = true;
    }
    bool HammerBack() const { return hammerBack_; }

private:
    Action action_;
    Features f_;
    Options o_;
    bool hammerBack_ = false;  // DA/SA: carried hammer down (the M9 decocked), so the first pull is double action
    bool thumbed_ = false;
    bool reset_ = true;
};

// The 93R's folding front grip.
class FrontGrip {
public:
    void Unfold() { out_ = true; }
    void Fold() { out_ = false, held_ = false; }
    // The support hand closes on it (within reach, as the hands find it): held only unfolded.
    bool Take(bool inReach) {
        held_ = out_ && inReach;
        return held_;
    }
    void LetGo() { held_ = false; }
    bool Held() const { return held_; }
    bool Out() const { return out_; }

private:
    bool out_ = false, held_ = false;
};

// Two hands on a pistol (#114; the owner, 2026-12-21 in the headset: "as soon as you put your off hand up ... if you just take your left hand a
// LITTLE away or do anything with it, the whole gun spazzes"). Together mode holds a pistol as a held gun, by the held guns' front grip, and that hold
// pointed the gun along the line from the trigger hand to the hold: a pistol's two hands are a few centimetres apart, so a centimetre of the off hand
// turned it by tens of degrees. The support hand steers only a gun that is not a pistol and whose hold sits at least kLeastSteerApart from the trigger
// hand's; otherwise it holds and the trigger hand alone points it, as the campaign's M9 (hands.cpp PistolSupport).
constexpr float kLeastSteerApart = 0.15f;
inline bool SupportSteers(bool steer, bool pistol, float holdApart) {
    return steer && !pistol && holdApart >= kLeastSteerApart;
}

}  // namespace pistolrules
