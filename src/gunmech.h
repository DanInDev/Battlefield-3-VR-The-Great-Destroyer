#pragma once
// Every gun as the real one (#72, #81): the magazine, the chamber and the bolt of one gun, driven by hand events. Engine-free; the hands and the
// game come later (#72's bench part: the hands turn controller poses into the events below; the game's count follows Rounds()). Tested by
// tools/gunmechtest.cpp.
// Ported from BF4-VR (DanInDev/bf4-vr, src/weapon/reload.hpp and reload.cpp, the AR/AK reload state machine, and src/weapon/gun_traits.hpp's
// five properties), then fitted to #72's list:
//   B on the trigger hand is the magazine release only (BF4-VR's button was also the catch); the catch is its own spot, and the trigger can send
//   the bolt home from the catch (an option: the owner's ask, 2026-12-06).
//   A released magazine that drops free falls (or into the hand on it); one that doesn't (a rock-in AK's, the F2000's) is unlatched and stays in
//   the well until the hand pulls it or a fresh one knocks it out. An unlatched magazine has left the feed lips: it feeds nothing, and its
//   follower holds no bolt back. On a paddle gun B frees it only with bOnPaddle (until the owner decides; the real paddle is the support hand's).
//   The charging handle has a stroke: past kCockStroke it cocks the hammer, past kFullStroke it extracts and feeds on the way home, short of that
//   it rides home and feeds nothing; eased past kCheckStroke it shows the chamber. A dry click, then a dead trigger until cocked again.
//   Open-bolt guns (the belt-feds) stay cocked between bursts and go home on an empty tray; cocking one takes the full stroke.
//   Turn bolts (cocked on the lift, as a Remington 700) and straight pulls; pumps with a stroke and the action lock (the 870's action release);
//   a double-action cylinder turning chamber by chamber.
//   Magazines keep their own rounds in the pouch: a half magazine stowed comes out half (#10).
// Nothing here reloads by itself: no event refills the gun but a magazine, a shell or a speedloader put in by hand, and a magazine put in
// chambers nothing until the catch, the trigger option or the handle.

#include <algorithm>
#include <vector>

namespace gunmech {

enum class Feed {
    kBox,       // a box magazine pushed straight in (AR, SCAR, MP7, pistols)
    kRock,      // hooked at the front and rocked back (AK, SVD, M14): never drop-free; a fresh magazine can knock the old one out
    kTop,       // laid on top (P90)
    kDrum,      // a drum or a big box used like one (the MG36's C-Mag)
    kBelt,      // a box under the gun, the belt laid on the tray under a cover
    kTube,      // shell by shell into a tube (870, M1014, SPAS-12)
    kCylinder,  // a revolver
};

enum class Release {
    kButton,  // a button frees it (AR, SCAR, pistols)
    kPaddle,  // a paddle or lever behind the magwell (AK, SVD, G36, UMP)
    kPull,    // a catch on the magazine itself, pressed as the hand takes it (P90)
    kLever,   // a cover (belt) or a latch (cylinder), or a tube: B does nothing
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
    bool dropFree = true;   // a released magazine falls out by its weight (an AK's and the F2000's don't)
    bool boltCatch = true;  // a hold-open gun has a catch to press; false: only the handle sends it home (SVD, M14, SKS)
    bool hammerSpur = true; // a revolver's hammer can be thumbed back (single action); false: double action only (the DAO-12)
};

struct Options {
    bool bOnPaddle = true;           // B frees a paddle gun's magazine too (to decide by the owner, #72)
    bool triggerSendsBolt = true;    // the trigger sends a locked bolt home on a fed magazine (the owner's ask; to decide: setting or always)
    bool coverNeedsBoltBack = true;  // the drill, not the mechanism: a belt-fed's cover opened only with the bolt locked back (M249's
                                     // procedure; the cover itself would open). To decide by the owner.
    bool dropKeepsRounds = false;    // a dropped magazine's rounds go back to the pouch's loose rounds
};

// The handle's (fore-end's, bolt's) travel, as a fraction of the real gun's stroke. To tune with the controllers (#72's headset check).
constexpr double kCheckStroke = 0.2;  // back this far the chamber shows through the port
constexpr double kCockStroke = 0.4;   // back this far the carrier has cocked the hammer (past the hammer's reset)
constexpr double kFullStroke = 0.9;   // back this far the bolt clears the magazine: it extracts, and feeds on the way home

enum class Event {
    kNone,               // nothing happened (out of order, or nothing to do)
    kShot,
    kShotLocked,         // shot, and the bolt locked back on the empty magazine
    kDryClick,           // the hammer fell on an empty chamber (a spent case, in a revolver): then the trigger is dead until cocked
    kRodeHomeEmpty,      // the bolt went home with nothing to feed (an open bolt on an empty tray, the catch on an empty magazine)
    kMagazineDropped,    // fell out (released and drop-free), or let go in the air
    kMagazineUnlatched,  // freed but still in the well, off the feed lips: the hand pulls it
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
    kBoltOpened,         // a turn bolt lifted out of its lugs (and its striker cocked)
    kBoltClosed,         // turned down into them: it can fire
    kActionReleased,     // a pump's action release: the fore-end free to come back
    kShellLoaded,
    kCoverOpened,
    kCoverClosed,
    kCoverBlocked,       // the cover kept shut with the bolt home (coverNeedsBoltBack)
    kBeltLaid,
    kCylinderOpened,
    kCylinderClosed,
    kCylinderEmptied,
    kShellInPort,        // a shell dropped into the open action through the ejection port: chambered when the action closes (#84)
    kHammerBack,         // a revolver's hammer thumbed back, the next chamber turned under it (single action, #84)
};

enum class Chamber { kEmpty, kLive, kSpent };

struct State {
    bool magIn = true;
    bool latched = true;  // the seated magazine is held by its catch (and so on the feed lips)
    int magRounds = 30;   // in the magazine, the tube, the belt's box; live rounds in a cylinder
    Chamber chamber = Chamber::kLive;
    bool cocked = true;        // the hammer, striker or open bolt is ready: the trigger has something to let go
    bool boltLocked = false;   // held back by the follower (hold-open), or a handle let go on an empty magazine
    bool boltUp = false;       // a turn bolt lifted: it doesn't fire
    bool actionLocked = true;  // a pump's: locked with the hammer cocked and the fore-end home, until a shot or the action release
    double handle = 0;         // the handle's pull now (0 home), and the most since it left home
    double handleMost = 0;
    bool extracted = false;    // this pull reached the full stroke and the chamber went out
    bool holding = false;      // the support hand holds a magazine (or a shell, a speedloader)
    int heldRounds = 0;
    std::vector<int> pouch;    // magazines (or belt boxes) carried, each with its own rounds
    int loose = 0;             // loose rounds: shells, revolver rounds
    bool coverOpen = false;    // belt
    bool beltLaid = true;      // the belt lies on the tray
    bool cylinderOpen = false;
    std::vector<Chamber> cylinder;  // a revolver's chambers, and the one under the hammer
    int under = 0;
    bool portShell = false;    // a shell lies in the open action (dropped through the port), chambered when it closes
    bool hammerBack = false;   // a revolver's hammer thumbed back: the trigger drops it without turning the cylinder
};

class Gun {
public:
    explicit Gun(const Traits& traits = {}, const Options& options = {}) : t_(traits), o_(options) {
        s_.magRounds = t_.capacity;
        if (t_.openBolt)
            s_.chamber = Chamber::kEmpty;  // an open bolt keeps nothing in the chamber
        if (t_.feed == Feed::kCylinder) {
            s_.chamber = Chamber::kEmpty;
            s_.cylinder.assign(static_cast<size_t>(std::max(t_.capacity, 1)), Chamber::kLive);
            s_.under = static_cast<int>(s_.cylinder.size()) - 1;  // the first pull turns chamber 0 under the hammer
        }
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
            // Every pull turns the next chamber under the hammer and drops it: a live round fires, a spent case or an empty chamber clicks.
            if (s_.cylinderOpen || s_.cylinder.empty())
                return Event::kNone;
            if (s_.hammerBack)
                s_.hammerBack = false;  // single action: the chamber was turned under the hammer as it was thumbed back
            else
                s_.under = (s_.under + 1) % static_cast<int>(s_.cylinder.size());
            Chamber& c = s_.cylinder[static_cast<size_t>(s_.under)];
            if (c != Chamber::kLive)
                return Event::kDryClick;
            c = Chamber::kSpent;
            --s_.magRounds;
            return Event::kShot;
        }
        if (s_.boltLocked) {
            // Held back: no click. The trigger sends it home when the option is on, the gun has a catch, and a fed magazine is in.
            if (o_.triggerSendsBolt && t_.boltCatch && Feeds())
                return SendHome();
            return Event::kNone;
        }
        if (t_.openBolt) {
            if (!s_.cocked)
                return Event::kNone;
            if (Feeds()) {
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
        s_.cocked = false;
        s_.actionLocked = false;  // (a pump: the hammer's fall frees the action)
        if (s_.chamber != Chamber::kLive)
            return Event::kDryClick;
        s_.chamber = Chamber::kSpent;
        if (t_.cycle != Cycle::kNone)
            return Event::kShot;  // the hand works the bolt or the pump before the next
        // The gun cycles itself: the case out, the next round in, or the bolt held back on an empty magazine, or home on nothing.
        s_.chamber = Chamber::kEmpty;
        s_.cocked = true;
        if (Feeds()) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kShot;
        }
        if (FollowerHolds()) {
            s_.boltLocked = true;
            return Event::kShotLocked;
        }
        return Event::kShot;
    }

    // ---- The magazine ----
    // B on the trigger hand. handOnMagazine: the support hand already holds the seated magazine and catches it.
    Event PressB(bool handOnMagazine) {
        if (!Magazined() || !s_.magIn)
            return Event::kNone;
        switch (t_.release) {
        case Release::kButton: return Free(handOnMagazine);
        case Release::kPaddle: return o_.bOnPaddle ? Free(handOnMagazine) : Event::kNone;
        case Release::kPull:
        case Release::kLever: return Event::kNone;
        }
        return Event::kNone;
    }

    // The support hand's thumb on a paddle (the real way on an AK or a G36).
    Event PressPaddle() { return t_.release == Release::kPaddle && Magazined() && s_.magIn ? Free(false) : Event::kNone; }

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

    // What the support hand holds reaches the magwell (the loading port, the open cylinder). It never chambers a round by itself.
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
            // A speedloader into the open cylinder: a round into each empty chamber, from the first; spent cases hold theirs until emptied.
            if (!s_.cylinderOpen)
                return Event::kNone;
            int loaded = 0;
            for (Chamber& c : s_.cylinder)
                if (c == Chamber::kEmpty && loaded < s_.heldRounds)
                    c = Chamber::kLive, ++loaded;
            if (loaded == 0)
                return Event::kNone;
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

    // A shell in the hand dropped through the ejection port into the open action of a tube shotgun (the 870's fore-end held back at its full
    // stroke, the M1014's bolt locked back on an empty tube), the chamber empty: it lies on the lifter and is chambered when the action closes.
    // Not with shells in the tube: the open action has let one onto the carrier, and a second through the port would jam it (a double feed);
    // the shell stays in the hand. Not with one already lying there. A shell in the port isn't in Rounds() until it is chambered.
    Event PortLoad() {
        if (!s_.holding || t_.feed != Feed::kTube || s_.portShell || s_.chamber != Chamber::kEmpty || s_.magRounds > 0)
            return Event::kNone;
        const bool open = s_.boltLocked || (s_.extracted && s_.handle >= kFullStroke);
        if (!open)
            return Event::kNone;
        s_.portShell = true;
        if (--s_.heldRounds <= 0)
            s_.holding = false, s_.heldRounds = 0;
        return Event::kShellInPort;
    }

    // A revolver's hammer thumbed back (single action): the next chamber turns under it. Not with the cylinder open or without a spur.
    Event ThumbHammer() {
        if (t_.feed != Feed::kCylinder || t_.cycle != Cycle::kDoubleAction || !t_.hammerSpur || s_.cylinderOpen || s_.hammerBack ||
            s_.cylinder.empty())
            return Event::kNone;
        s_.under = (s_.under + 1) % static_cast<int>(s_.cylinder.size());
        s_.hammerBack = true;
        return Event::kHammerBack;
    }

    // ---- The bolt ----
    // The bolt catch's own spot (the AR's left side, the G36's trigger guard): a locked bolt goes home and feeds, or rides home on an empty
    // magazine. Nothing on a gun without a hold-open, without a catch (the SVD: the handle), or with the bolt forward.
    Event PressCatch() {
        if (!t_.holdOpen || !t_.boltCatch || !s_.boltLocked || t_.openBolt)
            return Event::kNone;
        return SendHome();
    }

    // A pump's action release (the 870's lever behind the trigger guard): the fore-end of a cocked gun free to come back.
    Event PressActionRelease() {
        if (t_.cycle != Cycle::kPump || !s_.actionLocked)
            return Event::kNone;
        s_.actionLocked = false;
        return Event::kActionReleased;
    }

    // The charging handle (a pump's fore-end, a turn bolt's handle) pulled to `fraction` of its stroke. Past kCockStroke the hammer is cocked;
    // reaching the full stroke the extractor throws out what is in the chamber; eased past kCheckStroke it shows it.
    Event PullHandle(double fraction) {
        fraction = std::clamp(fraction, 0.0, 1.0);
        if (t_.cycle == Cycle::kDoubleAction || t_.feed == Feed::kCylinder)
            return Event::kNone;
        if (t_.cycle == Cycle::kBolt && !s_.boltUp)
            return Event::kNone;  // a turn bolt comes back only lifted
        if (t_.cycle == Cycle::kPump && s_.actionLocked && s_.handle <= 0)
            return Event::kNone;  // a pump's action is locked until a shot or the release
        const double before = s_.handle;
        s_.handle = fraction;
        s_.handleMost = std::max(s_.handleMost, fraction);
        if (fraction >= kCockStroke && !t_.openBolt)
            s_.cocked = true;  // (an open bolt is caught on its sear only at the full stroke: LetGoHandle)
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
    // by the follower on an empty magazine of a hold-open gun; an open bolt is caught on its sear. Short of it, the bolt rides home and feeds
    // nothing (cocked if it passed kCockStroke). A locked bolt slingshot from the full stroke goes home and feeds.
    Event LetGoHandle() {
        if (s_.handle <= 0 && s_.handleMost <= 0)
            return Event::kNone;
        const bool full = s_.extracted;
        s_.handle = 0, s_.handleMost = 0, s_.extracted = false;
        if (t_.cycle == Cycle::kPump && s_.cocked)
            s_.actionLocked = true;  // home with the hammer cocked: the action locks again
        if (!full)
            return Event::kHandleRodeHome;
        s_.cocked = true;
        if (t_.openBolt)
            return Event::kBoltCocked;
        s_.boltLocked = false;
        if (s_.portShell) {
            s_.portShell = false, s_.chamber = Chamber::kLive;  // the shell in the port, not one off the tube
            return Event::kChambered;
        }
        if (Feeds()) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        if (FollowerHolds() && t_.cycle == Cycle::kNone) {
            s_.boltLocked = true;
            return Event::kBoltLocked;
        }
        return Event::kRodeHomeEmpty;
    }

    // A turn bolt: lifted out of its lugs (which cocks its striker, as a Remington 700's), turned down into them (locked).
    Event LiftBolt() {
        if (t_.cycle != Cycle::kBolt || s_.boltUp)
            return Event::kNone;
        s_.boltUp = true;
        s_.cocked = true;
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
        if (t_.feed != Feed::kCylinder || s_.cylinderOpen || s_.hammerBack)
            return Event::kNone;  // (the hammer back locks the cylinder in the frame)
        s_.cylinderOpen = true;
        return Event::kCylinderOpened;
    }
    // The ejector pushed (or the frame broken open): cases and rounds fall out; live ones back to the loose rounds only with dropKeepsRounds.
    Event EmptyCylinder() {
        if (t_.feed != Feed::kCylinder || !s_.cylinderOpen)
            return Event::kNone;
        bool any = false;
        for (Chamber& c : s_.cylinder)
            any = any || c != Chamber::kEmpty, c = Chamber::kEmpty;
        if (!any)
            return Event::kNone;
        if (o_.dropKeepsRounds)
            s_.loose += s_.magRounds;
        s_.magRounds = 0;
        return Event::kCylinderEmptied;
    }
    Event CloseCylinder() {
        if (t_.feed != Feed::kCylinder || !s_.cylinderOpen)
            return Event::kNone;
        s_.cylinderOpen = false;
        return Event::kCylinderClosed;
    }

private:
    bool Magazined() const { return t_.feed != Feed::kBelt && t_.feed != Feed::kTube && t_.feed != Feed::kCylinder; }
    // A round can come off the magazine (the tray, the tube) into the chamber: seated, latched (on the feed lips), with rounds; a belt laid under
    // a shut cover.
    bool Feeds() const {
        if (!s_.magIn || !s_.latched || s_.magRounds <= 0)
            return false;
        return t_.feed != Feed::kBelt || (!s_.coverOpen && s_.beltLaid);
    }
    // The empty magazine's follower catches the bolt: a hold-open gun with its magazine seated and latched (the M1014's tube: its carrier latch).
    bool FollowerHolds() const { return t_.holdOpen && t_.feed != Feed::kBelt && t_.feed != Feed::kCylinder && s_.magIn && s_.latched; }
    // The locked bolt let go (the catch, the trigger): it feeds, or rides home on an empty magazine.
    Event SendHome() {
        s_.boltLocked = false;
        s_.cocked = true;
        if (s_.portShell) {
            s_.portShell = false, s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        if (Feeds()) {
            --s_.magRounds;
            s_.chamber = Chamber::kLive;
            return Event::kChambered;
        }
        return Event::kRodeHomeEmpty;
    }
    // Released: a drop-free magazine falls (or into the support hand on it); one that isn't stays in the well, unlatched.
    Event Free(bool handOnMagazine) {
        if (!t_.dropFree) {
            if (!s_.latched)
                return Event::kNone;
            s_.latched = false;
            return Event::kMagazineUnlatched;
        }
        if (handOnMagazine && !s_.holding)
            return Out();
        return Drop(TakeSeated());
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
