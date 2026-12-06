#pragma once
// Every gun as the real one (#72, #81): the magazine, the chamber and the bolt of one gun, driven by hand events. Engine-free; the hands and the
// game come later (#72's bench part: the hands turn controller poses into the events below; the game's count follows Rounds()). Tested by
// tools/gunmechtest.cpp.
// Ported from BF4-VR (DanInDev/bf4-vr, src/weapon/reload.hpp and reload.cpp, the AR/AK reload state machine, and src/weapon/gun_traits.hpp's
// five properties), then fitted to #72's list:
//   B on the trigger hand is the magazine release only (BF4-VR's button was also the catch); the catch is its own spot, and the trigger can send
//   the bolt home from the catch (an option: the owner's ask, 2026-12-06).
//   A paddle gun's B unlatches the magazine without dropping it (an option until the owner decides; the real gun's paddle is the support hand's);
//   a gun that isn't drop-free (F2000) unlatches too; the hand pulls the magazine out.
//   The charging handle has a stroke: past kFullStroke it cycles, short of it it rides home without feeding, and eased back past kCheckStroke it
//   shows the chamber. A dry click once, then nothing until the gun is cocked again (a single-action hammer or striker).
//   Open-bolt guns (the belt-feds) stay cocked between bursts and go home on an empty tray; the cover opens with the bolt back (an option).
//   Turn bolts and straight pulls, pumps with a stroke, and a double-action cylinder.
//   Magazines keep their own rounds in the pouch: a half magazine stowed comes out half (#10).
// Nothing here reloads by itself: no event refills the gun but a magazine, a shell or a speedloader put in by hand.

#include <algorithm>
#include <vector>

namespace gunmech {

enum class Feed {
    kBox,       // a box magazine pushed straight in (AR, SCAR, MP7, pistols)
    kRock,      // hooked at the front and rocked back (AK, SVD, G3): a fresh magazine can knock the old one out
    kTop,       // laid on top (P90)
    kDrum,      // a drum or a big box used like one (the USAS-12's drum, the MG36's)
    kBelt,      // a box under the gun, the belt laid on the tray under a cover
    kTube,      // shell by shell into a tube (870, M1014, SPAS-12, DAO-12's cylinder counts as one)
    kCylinder,  // a revolver
};

enum class Release {
    kButton,  // a button frees it (AR, SCAR, pistols)
    kPaddle,  // a paddle or lever behind the magwell (AK, SVD, G3, M14)
    kPull,    // a catch on the magazine itself, pressed as the hand takes it (P90)
    kLever,   // a cover (belt) or a latch (cylinder): B does nothing
};

enum class Cycle {
    kNone,          // semi or automatic: the gun cycles itself
    kBolt,          // a turn bolt: lift, back, forward, down
    kStraightPull,  // back and forward only
    kPump,          // the fore-end back and forward
    kDoubleAction,  // a revolver: the trigger turns the cylinder and cocks
};

struct Traits {
    Feed feed = Feed::kBox;
    Release release = Release::kButton;
    bool holdOpen = true;   // the last round locks the bolt back on the follower
    bool openBolt = false;  // fires from an open bolt (the belt-feds)
    Cycle cycle = Cycle::kNone;
    int capacity = 30;      // the magazine's, the tube's, the belt box's, the cylinder's
    bool dropFree = true;   // a released magazine falls out by its weight (the F2000's doesn't)
};

struct Options {
    bool bOnPaddle = true;           // B unlatches a paddle gun's magazine too (to decide by the owner, #72)
    bool triggerSendsBolt = true;    // the trigger sends a locked bolt home on a fed magazine (the owner's ask; to decide: setting or always)
    bool coverNeedsBoltBack = true;  // a belt-fed's cover opens only with the bolt back (real; to decide)
    bool dropKeepsRounds = false;    // a dropped magazine's rounds go back to the pouch's loose rounds
};

// The handle's (fore-end's, bolt's) travel, as a fraction of the real gun's stroke.
constexpr double kCheckStroke = 0.2;  // back this far the chamber shows through the port
constexpr double kFullStroke = 0.9;   // back this far the bolt clears the magazine: it extracts, and feeds on the way home

enum class Event {
    kNone,               // nothing happened (out of order, or nothing to do)
    kShot,
    kShotLocked,         // shot, and the bolt locked back on the empty magazine
    kDryClick,           // the hammer fell on an empty chamber: once, then the trigger is dead until cocked
    kRodeHomeEmpty,      // the bolt went home with nothing to feed (an open bolt on an empty tray, the catch on an empty magazine)
    kMagazineDropped,    // fell out (a button and drop-free), or let go in the air
    kMagazineUnlatched,  // freed but still in the well: the hand pulls it
    kMagazineOut,        // in the support hand
    kMagazineIn,
    kKnockedOut,         // a fresh magazine knocked the old one out (rock-in); the fresh one is still in the hand
    kMagazineTaken,      // from the pouch
    kMagazineStowed,     // back in the pouch, with its own rounds
    kChambered,          // a round fed into the chamber
    kBoltLocked,         // the handle let go on an empty magazine: the follower holds the bolt back
    kRoundEjected,       // a live round thrown out by the extractor (lost)
    kCaseEjected,        // a spent case thrown out
    kChamberShown,       // eased back far enough to see the chamber (State::chamber says what is there)
    kHandleRodeHome,     // let go short of the full stroke: back home, nothing fed
    kBoltCocked,         // an open bolt caught back on its sear: ready
    kBoltOpened,         // a turn bolt lifted out of its lugs
    kBoltClosed,         // turned down into them: it can fire
    kShellLoaded,
    kCoverOpened,
    kCoverClosed,
    kCoverBlocked,       // the cover won't open with the bolt home (coverNeedsBoltBack)
    kBeltLaid,
    kCylinderOpened,
    kCylinderClosed,
    kCylinderEmptied,
};

enum class Chamber { kEmpty, kLive, kSpent };

struct State {
    bool magIn = true;
    bool latched = true;  // the seated magazine is held by its catch
    int magRounds = 30;   // in the magazine, the tube, the belt's box; live rounds in a cylinder
    Chamber chamber = Chamber::kLive;
    bool cocked = true;      // the hammer, striker or open bolt is ready: the trigger has something to let go
    bool boltLocked = false; // held back by the follower (hold-open), or a handle let go on an empty magazine
    bool boltUp = false;     // a turn bolt lifted: it doesn't fire
    double handle = 0;       // the handle's pull now (0 home), and the most since it left home
    double handleMost = 0;
    bool extracted = false;  // this pull reached the full stroke and the chamber went out
    bool holding = false;    // the support hand holds a magazine (or a shell, a speedloader)
    int heldRounds = 0;
    std::vector<int> pouch;  // magazines (or belt boxes) carried, each with its own rounds
    int loose = 0;           // loose rounds: shells, revolver rounds
    bool coverOpen = false;  // belt
    bool beltLaid = true;    // the belt lies on the tray
    bool cylinderOpen = false;
    int spent = 0;           // spent cases in a cylinder
};

class Gun {
public:
    explicit Gun(const Traits& traits = {}, const Options& options = {}) : t_(traits), o_(options) {
        s_.magRounds = t_.capacity;
        if (t_.openBolt)
            s_.chamber = Chamber::kEmpty;  // an open bolt keeps nothing in the chamber
        if (t_.feed == Feed::kCylinder)
            s_.chamber = Chamber::kEmpty, s_.magRounds = t_.capacity;
    }

    const Traits& traits() const { return t_; }
    const State& state() const { return s_; }
    State& state() { return s_; }  // (tests and the adapter set up a gun as found)
    void set(const Options& options) { o_ = options; }

    // The rounds that can still be fired without a reload, as the game's count should read.
    int Rounds() const { return s_.magRounds + (s_.chamber == Chamber::kLive ? 1 : 0); }

    // ---- The trigger ----
    Event Trigger() {
        if (t_.cycle == Cycle::kDoubleAction) {
            if (s_.cylinderOpen)
                return Event::kNone;
            if (s_.magRounds > 0) {
                --s_.magRounds, ++s_.spent;
                return Event::kShot;
            }
            return Event::kDryClick;  // (double action: every pull turns the cylinder and falls on a spent case or an empty chamber)
        }
        if (s_.boltLocked) {
            // Held back: no click. The trigger sends it home when the option is on and a fed magazine is in (the owner's ask).
            if (o_.triggerSendsBolt && s_.magIn && s_.magRounds > 0 && !t_.openBolt)
                return SendHome();
            return Event::kNone;
        }
        if (t_.openBolt) {
            if (!s_.cocked)
                return Event::kNone;
            if (!s_.coverOpen && s_.beltLaid && s_.magIn && s_.magRounds > 0) {
                --s_.magRounds;  // fired from the tray; the bolt comes back and is caught again
                return Event::kShot;
            }
            s_.cocked = false;  // nothing on the tray: the bolt slams home empty and has to be charged
            return Event::kRodeHomeEmpty;
        }
        if (s_.boltUp || s_.handle > 0)
            return Event::kNone;  // a lifted bolt, or a handle held back: the gun is out of battery
        if (!s_.cocked)
            return Event::kNone;  // the hammer is down: a dead trigger
        if (s_.chamber != Chamber::kLive) {
            s_.cocked = false;
            return Event::kDryClick;
        }
        s_.chamber = Chamber::kSpent;
        if (t_.cycle != Cycle::kNone) {
            s_.cocked = false;  // the hand works the bolt or the pump before the next
            return Event::kShot;
        }
        // The gun cycles itself: the case out, the next round in, or the bolt held back on an empty magazine, or home on nothing.
        s_.chamber = Chamber::kEmpty;
        s_.cocked = true;
        if (s_.magIn && s_.magRounds > 0) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kShot;
        }
        if (s_.magIn && t_.holdOpen) {
            s_.boltLocked = true;
            return Event::kShotLocked;
        }
        return Event::kShot;
    }

    // ---- The magazine ----
    // B on the trigger hand. handOnMagazine: the support hand already holds the seated magazine and catches it.
    Event PressB(bool handOnMagazine) {
        if (t_.feed == Feed::kBelt || t_.feed == Feed::kTube || t_.feed == Feed::kCylinder || !s_.magIn)
            return Event::kNone;
        switch (t_.release) {
        case Release::kButton:
            if (!t_.dropFree)
                return Unlatch();
            if (handOnMagazine && !s_.holding)
                return Out();
            return Drop(TakeSeated());
        case Release::kPaddle: return o_.bOnPaddle ? Unlatch() : Event::kNone;
        case Release::kPull:
        case Release::kLever: return Event::kNone;
        }
        return Event::kNone;
    }

    // The support hand's thumb on a paddle (the real way on an AK): the magazine unlatched, still in the well.
    Event PressPaddle() { return t_.release == Release::kPaddle && s_.magIn ? Unlatch() : Event::kNone; }

    // The support hand closes on the seated magazine. thumbOnRelease: on the paddle or the magazine's own catch as it takes it (the AK's and the
    // P90's motion). A belt box comes off only with the cover open (its belt lies under the cover).
    Event GrabMagazine(bool thumbOnRelease) {
        if (!s_.magIn || s_.holding || t_.feed == Feed::kTube || t_.feed == Feed::kCylinder)
            return Event::kNone;
        if (t_.feed == Feed::kBelt) {
            if (!s_.coverOpen)
                return Event::kNone;
            s_.beltLaid = false;
            return Out();
        }
        if (s_.latched && !(thumbOnRelease && (t_.release == Release::kPaddle || t_.release == Release::kPull)))
            return Event::kNone;  // latched: a pull alone doesn't free it
        return Out();
    }

    // The support hand at the pouch: a magazine (the fullest), a shell, or a speedloader.
    Event TakeFromPouch() {
        if (s_.holding)
            return Event::kNone;
        if (t_.feed == Feed::kTube || t_.feed == Feed::kCylinder) {
            if (s_.loose <= 0)
                return Event::kNone;
            s_.heldRounds = t_.feed == Feed::kTube ? 1 : std::min(t_.capacity, s_.loose);
            s_.loose -= s_.heldRounds;
        } else {
            if (s_.pouch.empty())
                return Event::kNone;
            const auto fullest = std::max_element(s_.pouch.begin(), s_.pouch.end());
            s_.heldRounds = *fullest;
            s_.pouch.erase(fullest);
        }
        s_.holding = true;
        return Event::kMagazineTaken;
    }

    // The support hand opens: at the pouch it stows what it holds, with its own rounds; anywhere else it drops it.
    Event LetGo(bool atPouch) {
        if (!s_.holding)
            return Event::kNone;
        const int rounds = s_.heldRounds;
        s_.holding = false, s_.heldRounds = 0;
        if (atPouch) {
            if (t_.feed == Feed::kTube || t_.feed == Feed::kCylinder)
                s_.loose += rounds;
            else
                s_.pouch.push_back(rounds);
            return Event::kMagazineStowed;
        }
        return Drop(rounds);
    }

    // What the support hand holds reaches the magwell (the loading port, the open cylinder).
    Event Insert() {
        if (!s_.holding)
            return Event::kNone;
        if (t_.feed == Feed::kTube) {
            if (s_.magRounds >= t_.capacity)
                return Event::kNone;  // full: the shell stays in the hand
            s_.magRounds += s_.heldRounds;
            s_.holding = false, s_.heldRounds = 0;
            return Event::kShellLoaded;
        }
        if (t_.feed == Feed::kCylinder) {
            const int room = t_.capacity - s_.magRounds - s_.spent;  // (spent cases hold their chambers until emptied)
            if (!s_.cylinderOpen || room <= 0)
                return Event::kNone;
            const int loaded = std::min(room, s_.heldRounds);
            s_.magRounds += loaded;
            s_.loose += s_.heldRounds - loaded;
            s_.holding = false, s_.heldRounds = 0;
            return Event::kMagazineIn;
        }
        if (s_.magIn) {
            // A rock-in gun: the fresh magazine knocks the old one out against the paddle (latched or not); the fresh one stays in the hand.
            if (t_.feed != Feed::kRock)
                return Event::kNone;
            Drop(TakeSeated());
            return Event::kKnockedOut;
        }
        s_.magIn = true, s_.latched = true;
        s_.magRounds = s_.heldRounds;
        s_.holding = false, s_.heldRounds = 0;
        if (t_.feed == Feed::kBelt)
            s_.beltLaid = false;  // a new box: its belt hangs out until laid on the tray
        return Event::kMagazineIn;
    }

    // ---- The bolt ----
    // The bolt catch's own spot (the AR's left side, the G36C's trigger guard): a locked bolt goes home and feeds, or rides home on an empty
    // magazine. Nothing on a gun without a hold-open, or with the bolt forward.
    Event PressCatch() {
        if (!t_.holdOpen || !s_.boltLocked || t_.openBolt)
            return Event::kNone;
        return SendHome();
    }

    // The charging handle (a pump's fore-end, a turn bolt's handle) pulled to `fraction` of its stroke. Reaching the full stroke the extractor
    // throws out what is in the chamber; eased past kCheckStroke it shows it.
    Event PullHandle(double fraction) {
        fraction = std::clamp(fraction, 0.0, 1.0);
        if (t_.cycle == Cycle::kDoubleAction || t_.feed == Feed::kCylinder)
            return Event::kNone;
        if (t_.cycle == Cycle::kBolt && !s_.boltUp)
            return Event::kNone;  // a turn bolt comes back only lifted
        const double before = s_.handle;
        s_.handle = fraction;
        s_.handleMost = std::max(s_.handleMost, fraction);
        if (fraction >= kFullStroke && !s_.extracted) {
            s_.extracted = true;
            if (t_.openBolt)
                return Event::kNone;
            const Chamber was = s_.chamber;
            s_.chamber = Chamber::kEmpty;
            return was == Chamber::kLive ? Event::kRoundEjected : was == Chamber::kSpent ? Event::kCaseEjected : Event::kNone;
        }
        if (before < kCheckStroke && fraction >= kCheckStroke && fraction < kFullStroke && !s_.boltLocked)
            return Event::kChamberShown;
        return Event::kNone;
    }

    // The handle let go (slingshot), or pushed home (a pump's fore-end, a bolt). From the full stroke the bolt feeds on its way home, or is held back
    // by the follower on an empty magazine of a hold-open gun; an open bolt is caught on its sear. Short of it, the bolt rides home and nothing
    // changes.
    Event LetGoHandle() {
        if (s_.handle <= 0 && s_.handleMost <= 0)
            return Event::kNone;
        const bool full = s_.extracted;
        s_.handle = 0, s_.handleMost = 0, s_.extracted = false;
        if (!full)
            return Event::kHandleRodeHome;
        s_.cocked = true;
        if (t_.openBolt)
            return Event::kBoltCocked;
        s_.boltLocked = false;
        if (s_.magIn && s_.magRounds > 0 && (t_.feed != Feed::kBelt || (!s_.coverOpen && s_.beltLaid))) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        if (s_.magIn && t_.holdOpen && t_.cycle == Cycle::kNone) {
            s_.boltLocked = true;
            return Event::kBoltLocked;
        }
        return Event::kRodeHomeEmpty;
    }

    // A turn bolt: lifted out of its lugs (it won't fire), turned down into them (locked).
    Event LiftBolt() {
        if (t_.cycle != Cycle::kBolt || s_.boltUp)
            return Event::kNone;
        s_.boltUp = true;
        return Event::kBoltOpened;
    }
    Event TurnBoltDown() {
        if (t_.cycle != Cycle::kBolt || !s_.boltUp || s_.handle > 0)
            return Event::kNone;
        s_.boltUp = false;
        return Event::kBoltClosed;
    }

    // ---- Belt and cylinder ----
    Event OpenCover() {
        if (t_.feed != Feed::kBelt || s_.coverOpen)
            return Event::kNone;
        if (o_.coverNeedsBoltBack && t_.openBolt && !s_.cocked)
            return Event::kCoverBlocked;
        s_.coverOpen = true;
        return Event::kCoverOpened;
    }
    Event CloseCover() {
        if (t_.feed != Feed::kBelt || !s_.coverOpen)
            return Event::kNone;
        s_.coverOpen = false;
        return Event::kCoverClosed;
    }
    Event LayBelt() {
        if (t_.feed != Feed::kBelt || !s_.coverOpen || !s_.magIn || s_.magRounds <= 0 || s_.beltLaid)
            return Event::kNone;
        s_.beltLaid = true;
        return Event::kBeltLaid;
    }
    Event OpenCylinder() {
        if (t_.feed != Feed::kCylinder || s_.cylinderOpen)
            return Event::kNone;
        s_.cylinderOpen = true;
        return Event::kCylinderOpened;
    }
    // The ejector pushed (or the gun tipped muzzle up): cases and rounds fall out; live ones back to the loose rounds only with dropKeepsRounds.
    Event EmptyCylinder() {
        if (t_.feed != Feed::kCylinder || !s_.cylinderOpen || s_.magRounds + s_.spent == 0)
            return Event::kNone;
        if (o_.dropKeepsRounds)
            s_.loose += s_.magRounds;
        s_.magRounds = 0, s_.spent = 0;
        return Event::kCylinderEmptied;
    }
    Event CloseCylinder() {
        if (t_.feed != Feed::kCylinder || !s_.cylinderOpen)
            return Event::kNone;
        s_.cylinderOpen = false;
        return Event::kCylinderClosed;
    }

private:
    // The locked bolt let go (the catch, the trigger): it feeds, or rides home on an empty magazine.
    Event SendHome() {
        s_.boltLocked = false;
        s_.cocked = true;
        if (s_.magIn && s_.magRounds > 0) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        return Event::kRodeHomeEmpty;
    }
    Event Unlatch() {
        if (!s_.latched)
            return Event::kNone;
        s_.latched = false;
        return Event::kMagazineUnlatched;
    }
    int TakeSeated() {
        const int rounds = s_.magRounds;
        s_.magIn = false, s_.latched = false, s_.magRounds = 0;
        return rounds;
    }
    Event Out() {
        s_.heldRounds = TakeSeated();
        s_.holding = true;
        return Event::kMagazineOut;
    }
    Event Drop(int rounds) {
        if (o_.dropKeepsRounds)
            s_.loose += rounds;
        return Event::kMagazineDropped;
    }

    Traits t_;
    Options o_;
    State s_;
};

}  // namespace gunmech
