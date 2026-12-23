// Every gun as the real one: the rules (src/gunmech.h; #72, #81), without a game.
//   g1  hold-open: an M416 fired dry locks its bolt back on the last round; the trigger then does nothing (no click)
//   g2  ride-forward: an AK-74M fired dry closes on an empty chamber; a dry click, then a dead trigger; a short pull past the hammer's reset
//       recocks it (a second click); a fresh magazine chambers nothing by itself, a rack does
//   g3  B per release kind: a button drops the magazine free (or into the hand on it); an AK's paddle unlatches it, still seated; a G36's paddle
//       drops it free; a gun that isn't drop-free (F2000) unlatches; a pull release (P90), a belt or a tube: nothing; with bOnPaddle off a paddle
//       gun ignores B
//   g3b an unlatched magazine is off the feed lips: an AK or F2000 after B fires only its chambered round, feeds nothing, and an AR's unlatched
//       follower holds no bolt back
//   g4  the catch: a fresh magazine and the catch chamber a round (30 in the gun); the catch on an empty magazine rides home empty; no catch on a
//       gun without a hold-open even with its bolt held back; the SVD holds open, and only its handle sends the bolt home
//   g5  the trigger sends a locked bolt home on a fed magazine (the owner's ask), and not with the option off or the magazine empty
//   g6  tactical against empty: a reload with a round chambered keeps it (30+1)
//   g7  the handle: short of the full stroke it rides home and feeds nothing; eased back it shows the chamber; past it a live round flies out and
//       the next one feeds; a full rack on an empty magazine of a hold-open gun leaves the bolt locked back; a locked bolt slingshot from the
//       full stroke goes home and feeds a fresh magazine
//   g8  the AK reload: a thumb on the paddle frees the magazine, a pull alone doesn't; a fresh magazine knocks a seated one out and seats next; an
//       AR's seated magazine isn't knocked out
//   g9  the pouch: magazines keep their own rounds (a half one stowed comes out half; the fullest is taken first, wherever it is); a dropped one
//       is lost
//   g10 nothing reloads by itself: a gun fired dry and triggered on keeps an empty magazine and the pouch as it was
//   g11 open bolt (M249): charged once, fires bursts with the bolt caught back; the box run dry slams the bolt home and it must be charged; a
//       short pull doesn't cock it; the cover kept shut with the bolt home (the drill's option), the box comes off only with the cover up, a new
//       belt must be laid before it fires
//   g12 turn bolt (M40A5): lift (cocks), back (the case flies), forward (feeds), down; no shot with the bolt up or before it is worked; lifted and
//       closed without cycling it falls on the spent case; straight pull back and forward only
//   g13 pump (870 MCS): the action locked on a cocked gun until the release; a short stroke feeds nothing (the hammer then falls on the spent
//       case); a full one ejects and feeds; shells one at a time up to the tube's capacity
//   g14 revolver (.44 Magnum): double action, chamber by chamber: live rounds fire, spent cases and empty chambers click in their turn; open,
//       empty, a partial speedloader, close: shot, shot, click, click, click, shot
//   g15 the second review's holes: an AR's latched magazine doesn't come to a thumb; no shot out of battery; a turn bolt doesn't turn down drawn
//       back; no belt laid under a shut cover; B on an unlatched F2000 magazine does nothing; no handle on a revolver; no "chamber shown" on a
//       locked bolt or at the full stroke
//   g16 a shell through the open port (#84): the 870 with its fore-end back, the M1014 locked back, the tube empty; chambered as the action
//       closes, once; not with shells in the tube (a double feed), a shell already there, the action shut or half open, nor on a magazine gun
//   g17 single action (#84): the hammer thumbed back turns the next chamber, the trigger then fires it without turning; the cylinder won't open
//       with the hammer back; no thumbing an open cylinder or a gun without a spur (DAO-12)
//   g18 the third review's edges (#84): coverNeedsBoltBack off; an M249 fired with its cover open; the strokes from both sides (0.15, 0.95); a
//       paddle pressed on a button gun
// The exit code is the failures.

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/gunmech.h"

using namespace gunmech;

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

Traits Ar() { return {Feed::kBox, Release::kButton, true, false, Cycle::kNone, 30, true, true}; }
Traits Ak() { return {Feed::kRock, Release::kPaddle, false, false, Cycle::kNone, 30, false, true}; }
Traits G36() { return {Feed::kBox, Release::kPaddle, true, false, Cycle::kNone, 30, true, true}; }
Traits Svd() { return {Feed::kRock, Release::kPaddle, true, false, Cycle::kNone, 10, false, false}; }
Traits F2000() { return {Feed::kBox, Release::kButton, false, false, Cycle::kNone, 30, false, true}; }
Traits P90() { return {Feed::kTop, Release::kPull, false, false, Cycle::kNone, 50, false, true}; }
Traits M249() { return {Feed::kBelt, Release::kLever, false, true, Cycle::kNone, 200, true, true}; }
Traits M40() { return {Feed::kBox, Release::kPaddle, false, false, Cycle::kBolt, 5, true, true}; }
Traits StraightPull() { return {Feed::kBox, Release::kButton, false, false, Cycle::kStraightPull, 5, true, true}; }
Traits Pump() { return {Feed::kTube, Release::kLever, false, false, Cycle::kPump, 7, true, true}; }
Traits Magnum() { return {Feed::kCylinder, Release::kLever, false, false, Cycle::kDoubleAction, 6, true, true}; }
Traits Dao() { return {Feed::kCylinder, Release::kLever, false, false, Cycle::kDoubleAction, 12, true, true, false}; }  // no hammer spur

// Fires until the gun stops shooting; returns the shots.
int FireDry(Gun& g) {
    int shots = 0;
    for (int i = 0; i < 1000; ++i) {
        const Event e = g.Trigger();
        if (e != Event::kShot && e != Event::kShotLocked)
            break;
        ++shots;
    }
    return shots;
}

// A full rack: handle all the way back and let go.
Event Rack(Gun& g) {
    g.PullHandle(1.0);
    return g.LetGoHandle();
}

}  // namespace

int main() {
    // g1
    {
        Gun g(Ar());
        const int shots = FireDry(g);
        const bool locked = g.state().boltLocked && g.state().chamber == Chamber::kEmpty;
        Options off;
        off.triggerSendsBolt = false;
        g.set(off);
        const Event after = g.Trigger();
        Check(shots == 31 && locked && after == Event::kNone && g.state().boltLocked, "g1",
              "M416: 31 shots (30+1), the bolt locked back, the trigger does nothing (no click), still locked");
    }
    // g2
    {
        Gun h(Ak());
        h.state().magRounds = 0;
        const Event shot = h.Trigger(), click = h.Trigger(), dead = h.Trigger();
        Check(shot == Event::kShot && click == Event::kDryClick && dead == Event::kNone && !h.state().boltLocked, "g2",
              "AK-74M, one round left: the shot, the bolt home on an empty chamber, one dry click, then a dead trigger");
        h.PullHandle(0.3), h.LetGoHandle();
        const Event stillDead = h.Trigger();
        h.PullHandle(0.5), h.LetGoHandle();
        const Event recocked = h.Trigger();
        Check(stillDead == Event::kNone && recocked == Event::kDryClick && h.Rounds() == 0, "g2",
              "a pull to 30 % doesn't reach the hammer's reset; to 50 % recocks it: a second dry click, nothing fed");
        h.state().pouch = {30};
        h.PressB(false), h.GrabMagazine(true), h.LetGo(false), h.TakeFromPouch(), h.Insert();
        const bool nothingChambered = h.state().chamber == Chamber::kEmpty && h.Rounds() == 30;
        const Event still = h.Trigger();
        const Event racked = Rack(h);
        Check(nothingChambered && still == Event::kNone && racked == Event::kChambered && h.Trigger() == Event::kShot, "g2",
              "a fresh magazine chambers nothing by itself (30 in the gun, the chamber empty), the trigger stays dead; a rack chambers, it fires");
    }
    // g3
    {
        Gun button(Ar());
        const Event drop = button.PressB(false);
        Gun caught(Ar());
        const Event out = caught.PressB(true);
        Check(drop == Event::kMagazineDropped && !button.state().magIn && out == Event::kMagazineOut && caught.state().holding &&
                  caught.state().heldRounds == 30,
              "g3", "button: B drops the magazine free; with the support hand on it, into the hand with its 30");
        Gun paddle(Ak());
        const Event unlatched = paddle.PressPaddle();
        Check(unlatched == Event::kMagazineUnlatched && paddle.state().magIn && !paddle.state().latched, "g3",
              "AK paddle under the support thumb: unlatched, the magazine stays in the well");
        Gun g36(G36());
        Check(g36.PressB(false) == Event::kNone && g36.state().magIn && g36.PressPaddle() == Event::kMagazineDropped && !g36.state().magIn, "g3",
              "G36: B does nothing (the owner, 2026-12-23), its paddle drops the magazine free");
        Gun f2000(F2000());
        Check(f2000.PressB(false) == Event::kMagazineUnlatched && f2000.state().magIn && f2000.GrabMagazine(false) == Event::kMagazineOut, "g3",
              "F2000 (not drop-free): B unlatches, the hand pulls it out");
        Gun p90(P90()), belt(M249()), tube(Pump());
        Check(p90.PressB(false) == Event::kNone && belt.PressB(true) == Event::kNone && tube.PressB(false) == Event::kNone &&
                  p90.GrabMagazine(true) == Event::kMagazineOut,
              "g3", "P90, M249, 870: B does nothing; the P90's magazine comes off with the thumb on its catch");
        Gun strict(Ak());
        Check(strict.PressB(false) == Event::kNone && strict.state().latched && strict.PressPaddle() == Event::kMagazineUnlatched, "g3",
              "B leaves an AK latched (the default), the support thumb on the paddle frees it");
    }
    // g3b
    {
        Gun ak(Ak());
        ak.PressPaddle();
        const int shots = FireDry(ak);
        Gun f(F2000());
        f.PressB(false);
        const int fShots = FireDry(f);
        Check(shots == 1 && ak.state().magRounds == 30 && ak.state().chamber == Chamber::kEmpty && fShots == 1 && f.state().magRounds == 30, "g3b",
              "the AK after its paddle, the F2000 after B: the chambered round fires, the unlatched magazine (30) feeds nothing");
        Gun ar(Ar(), [] {
            Options o;
            o.dropKeepsRounds = false;
            return o;
        }());
        ar.state().magRounds = 0;
        ar.state().latched = false;  // (as if half out)
        ar.Trigger();
        Check(!ar.state().boltLocked, "g3b", "an AR's unlatched empty magazine: its follower holds no bolt back");
        Gun rack(Ak());
        rack.PressPaddle();
        Rack(rack);
        Check(rack.state().chamber == Chamber::kEmpty && rack.state().magRounds == 30, "g3b", "a rack on an unlatched magazine feeds nothing");
    }
    // g4
    {
        Gun g(Ar());
        g.state().pouch = {30};
        FireDry(g);
        g.PressB(false), g.TakeFromPouch(), g.Insert();
        const Event fed = g.PressCatch();
        Check(fed == Event::kChambered && g.Rounds() == 30 && !g.state().boltLocked && g.Trigger() == Event::kShot, "g4",
              "M416 from empty: a fresh magazine, the catch: 30 in the gun, it fires");
        Gun e(Ar());
        FireDry(e);
        const Event empty = e.PressCatch();
        Check(empty == Event::kRodeHomeEmpty && !e.state().boltLocked && e.Trigger() == Event::kDryClick, "g4",
              "the catch on the empty magazine: the bolt rides home empty, the trigger clicks");
        Gun ak(Ak());
        ak.state().boltLocked = true;  // (held back by hand, say: an AK still has no catch to press)
        ak.state().chamber = Chamber::kEmpty;
        Check(ak.PressCatch() == Event::kNone && ak.state().boltLocked, "g4", "a gun without a hold-open has no catch, even with its bolt back");
        Gun svd(Svd());
        svd.state().pouch = {10};
        const int svdShots = FireDry(svd);
        const bool svdLocked = svd.state().boltLocked;
        svd.PressPaddle(), svd.GrabMagazine(true), svd.LetGo(false), svd.TakeFromPouch(), svd.Insert();
        const Event svdCatch = svd.PressCatch(), svdTrigger = svd.Trigger();
        const Event svdHandle = Rack(svd);
        Check(svdShots == 11 && svdLocked && svdCatch == Event::kNone && svdTrigger == Event::kNone && svdHandle == Event::kChambered, "g4",
              "SVD: held open on the empty magazine; no catch and no trigger release, the handle sends it home and feeds");
    }
    // g5
    {
        Gun g(Ar());
        g.state().pouch = {30};
        FireDry(g);
        g.PressB(false), g.TakeFromPouch(), g.Insert();
        const Event home = g.Trigger();
        Check(home == Event::kChambered && g.Rounds() == 30 && !g.state().boltLocked, "g5",
              "a locked bolt and a fresh magazine: the trigger sends it home and chambers (no shot)");
        Options off;
        off.triggerSendsBolt = false;
        Gun h(Ar(), off);
        h.state().pouch = {30};
        FireDry(h);
        h.PressB(false), h.TakeFromPouch(), h.Insert();
        Gun e(Ar());
        FireDry(e);
        Check(h.Trigger() == Event::kNone && h.state().boltLocked && e.Trigger() == Event::kNone && e.state().boltLocked, "g5",
              "the option off, or the empty magazine still in: the trigger leaves the bolt locked");
    }
    // g6
    {
        Gun g(Ar());
        g.state().pouch = {30};
        for (int i = 0; i < 10; ++i)
            g.Trigger();
        g.PressB(true), g.LetGo(true), g.TakeFromPouch(), g.Insert();
        const Event catchPress = g.PressCatch();
        Check(g.Rounds() == 31 && catchPress == Event::kNone && g.state().pouch.size() == 1 && g.state().pouch[0] == 20, "g6",
              "tactical: 30+1 in the gun, the catch does nothing (the bolt is home), the old magazine in the pouch with its 20");
    }
    // g7
    {
        Gun g(Ar());
        const int before = g.Rounds();
        const Event shown = g.PullHandle(0.3);
        const Event early = g.LetGoHandle();
        Check(shown == Event::kChamberShown && early == Event::kHandleRodeHome && g.Rounds() == before && g.state().chamber == Chamber::kLive,
              "g7", "eased back 30 %: the chamber shows; let go short of the stroke: home, nothing fed, nothing lost");
        Gun h(Ar());
        h.PullHandle(0.6);
        h.PullHandle(0.85);
        const Event shortRide = h.LetGoHandle();
        Check(shortRide == Event::kHandleRodeHome && h.Rounds() == 31, "g7", "85 % of the stroke: still short, nothing ejected");
        const Event ejected = h.PullHandle(1.0);
        const Event fed = h.LetGoHandle();
        Check(ejected == Event::kRoundEjected && fed == Event::kChambered && h.Rounds() == 30, "g7",
              "a full rack on a loaded gun: the live round flies out, the next feeds (30 left)");
        Gun e(Ar());
        e.state().magRounds = 0;
        e.state().chamber = Chamber::kEmpty;
        const Event locked = Rack(e);
        Check(locked == Event::kBoltLocked && e.state().boltLocked, "g7", "a rack on an empty magazine: the follower holds the bolt back");
        Gun s(Ar());
        s.state().pouch = {30};
        FireDry(s);
        s.PressB(false), s.TakeFromPouch(), s.Insert();
        s.PullHandle(0.5);
        const Event half = s.LetGoHandle();
        const bool stillLocked = s.state().boltLocked;
        const Event sling = Rack(s);
        Check(half == Event::kHandleRodeHome && stillLocked && sling == Event::kChambered && s.Rounds() == 30 && !s.state().boltLocked, "g7",
              "a locked bolt: a half pull leaves it locked; slingshot from the full stroke, it goes home and feeds (30)");
    }
    // g8
    {
        Gun g(Ak());
        Check(g.GrabMagazine(false) == Event::kNone && g.state().magIn, "g8", "AK: a pull alone doesn't free a latched magazine");
        Check(g.GrabMagazine(true) == Event::kMagazineOut && g.state().heldRounds == 30, "g8", "a thumb on the paddle as the hand takes it: out");
        Gun k(Ak());
        k.state().pouch = {30};
        k.state().magRounds = 4;
        k.TakeFromPouch();
        const Event knocked = k.Insert();
        const bool stillHeld = k.state().holding && !k.state().magIn;
        const Event seated = k.Insert();
        Check(knocked == Event::kKnockedOut && stillHeld && seated == Event::kMagazineIn && k.state().magRounds == 30, "g8",
              "a fresh magazine knocks the old one out (still in the hand), then seats with its 30");
        Gun ar(Ar());
        ar.state().pouch = {30};
        ar.TakeFromPouch();
        Check(ar.Insert() == Event::kNone && ar.state().magRounds == 30 && ar.state().holding, "g8",
              "an AR's seated magazine isn't knocked out: the fresh one stays in the hand");
    }
    // g9
    {
        Gun g(Ar());
        g.state().pouch = {12, 30, 20};
        g.state().magRounds = 15;
        g.PressB(true);
        const int half = g.state().heldRounds;
        g.LetGo(true);
        g.TakeFromPouch();
        const int first = g.state().heldRounds;
        g.Insert();
        std::vector<int> pouch = g.state().pouch;
        std::sort(pouch.begin(), pouch.end());
        Check(half == 15 && first == 30 && pouch == std::vector<int>({12, 15, 20}), "g9",
              "pouch 12, 30, 20: the 30 taken first (the middle one), the 15-round magazine stowed stays 15 (12, 15, 20 left)");
        Gun d(Ar());
        d.state().pouch = {30};
        d.TakeFromPouch();
        d.LetGo(false);
        Check(d.state().pouch.empty() && d.state().loose == 0, "g9", "a magazine let go in the air is lost (dropKeepsRounds off)");
    }
    // g10
    {
        Gun g(Ak());
        g.state().pouch = {30, 12};
        FireDry(g);
        for (int i = 0; i < 20; ++i)
            g.Trigger();
        Check(g.state().magIn && g.state().magRounds == 0 && g.Rounds() == 0 && g.state().pouch.size() == 2, "g10",
              "fired dry and triggered on: the magazine stays empty, the pouch as it was");
    }
    // g11
    {
        Gun g(M249());
        g.state().cocked = false;  // as found: the bolt home
        const Event nothing = g.Trigger();
        const Event blocked = g.OpenCover();
        g.PullHandle(0.7), g.LetGoHandle();
        const bool shortCocked = g.state().cocked;
        const Event cocked = Rack(g);
        int shots = 0;
        for (int i = 0; i < 10; ++i)
            shots += g.Trigger() == Event::kShot;
        Check(nothing == Event::kNone && blocked == Event::kCoverBlocked && !shortCocked && cocked == Event::kBoltCocked && shots == 10 &&
                  g.state().cocked && g.state().chamber == Chamber::kEmpty,
              "g11",
              "M249: dead with the bolt home, the cover kept shut; a 70 % pull doesn't catch the sear; charged once, 10 shots with the bolt "
              "caught back, nothing in the chamber");
        g.state().magRounds = 1;
        const Event last = g.Trigger(), slam = g.Trigger();
        Check(last == Event::kShot && slam == Event::kRodeHomeEmpty && !g.state().cocked && g.Trigger() == Event::kNone, "g11",
              "the last round, then the bolt slams home on the empty tray and must be charged");
        g.state().pouch = {200};
        Rack(g);
        const Event grabShut = g.GrabMagazine(true);
        g.OpenCover();
        const Event boxOut = g.GrabMagazine(true);
        g.LetGo(false), g.TakeFromPouch(), g.Insert();
        g.CloseCover();
        const Event notLaid = g.Trigger();
        Check(grabShut == Event::kNone && boxOut == Event::kMagazineOut, "g11", "the box comes off only with the cover up");
        Check(notLaid == Event::kRodeHomeEmpty, "g11", "a new box with its belt not laid: nothing on the tray, the bolt goes home");
        Rack(g);
        g.OpenCover();
        const Event laid = g.LayBelt();
        g.CloseCover();
        Check(laid == Event::kBeltLaid && g.Trigger() == Event::kShot && g.state().magRounds == 199, "g11",
              "the belt laid, the cover shut, charged: it fires from the new box (199 left)");
    }
    // g12
    {
        Gun g(M40());
        const Event first = g.Trigger();
        const Event again = g.Trigger();
        const Event pullDown = g.PullHandle(1.0);
        g.LetGoHandle();
        g.LiftBolt();
        const Event upShot = g.Trigger();
        const Event caseOut = g.PullHandle(1.0);
        const Event fed = g.LetGoHandle();
        const Event early = g.Trigger();
        const Event down = g.TurnBoltDown();
        const Event second = g.Trigger();
        Check(first == Event::kShot && again == Event::kNone && pullDown == Event::kNone && upShot == Event::kNone && caseOut == Event::kCaseEjected &&
                  fed == Event::kChambered && early == Event::kNone && down == Event::kBoltClosed && second == Event::kShot,
              "g12", "M40A5: a shot, a dead trigger; the bolt won't come back unlifted; lift, back (the case flies), forward (feeds), down, fires");
        g.LiftBolt();
        g.TurnBoltDown();
        Check(g.Trigger() == Event::kDryClick && g.state().chamber == Chamber::kSpent, "g12",
              "lifted (cocked) and closed without cycling: the striker falls on the spent case, a click");
        Gun s(StraightPull());
        s.Trigger();
        const Event sOut = s.PullHandle(1.0);
        const Event sFed = s.LetGoHandle();
        Check(s.LiftBolt() == Event::kNone && sOut == Event::kCaseEjected && sFed == Event::kChambered && s.Trigger() == Event::kShot, "g12",
              "straight pull: no lift, back and forward, fires");
    }
    // g13
    {
        Gun lockedPump(Pump());
        const Event refused = lockedPump.PullHandle(1.0);
        const Event released = lockedPump.PressActionRelease();
        const Event live = lockedPump.PullHandle(1.0);
        lockedPump.LetGoHandle();
        Check(refused == Event::kNone && released == Event::kActionReleased && live == Event::kRoundEjected && lockedPump.state().actionLocked &&
                  lockedPump.Rounds() == 7,
              "g13", "870 cocked and unfired: the action is locked; the release frees it, a pump throws the live round out, the action locks again");
        Gun g(Pump());
        g.state().loose = 3;
        g.Trigger();
        g.PullHandle(0.7);
        const Event shortStroke = g.LetGoHandle();
        const Event onCase = g.Trigger();
        const Event caseOut = g.PullHandle(1.0);
        const Event fed = g.LetGoHandle();
        Check(shortStroke == Event::kHandleRodeHome && onCase == Event::kDryClick && caseOut == Event::kCaseEjected && fed == Event::kChambered &&
                  g.state().magRounds == 6,
              "g13",
              "a short stroke feeds nothing (the cocked hammer falls on the spent case: a click); a full one throws the case and feeds (6 in the tube)");
        g.TakeFromPouch();
        const Event loaded = g.Insert();
        g.TakeFromPouch();
        const Event full = g.Insert();
        Check(loaded == Event::kShellLoaded && g.state().magRounds == 7 && full == Event::kNone && g.state().holding && g.state().loose == 1, "g13",
              "one shell at a time: 7 in the tube, the next stays in the hand");
    }
    // g14
    {
        Gun g(Magnum());
        g.state().loose = 6;
        int shots = 0;
        for (int i = 0; i < 6; ++i)
            shots += g.Trigger() == Event::kShot;
        const Event click = g.Trigger();
        g.OpenCylinder();
        g.TakeFromPouch();
        const Event noRoom = g.Insert();
        g.LetGo(true);
        Check(shots == 6 && click == Event::kDryClick && noRoom == Event::kNone && g.Trigger() == Event::kNone, "g14",
              ".44 Magnum: 6 shots, a click on a spent case; open: no room among the cases, no shot");
        Gun h(Magnum());
        h.state().loose = 3;
        h.Trigger();  // chamber 0 fired
        h.OpenCylinder();
        h.EmptyCylinder();  // the five live rounds go too (dropKeepsRounds off)
        h.TakeFromPouch();  // a speedloader with 3
        const Event loaded = h.Insert();  // into chambers 0, 1, 2
        h.CloseCylinder();
        std::string order;
        for (int i = 0; i < 6; ++i)
            order += h.Trigger() == Event::kShot ? 'S' : 'c';
        Check(loaded == Event::kMagazineIn && order == "SScccS", "g14",
              "one fired, emptied, three loaded into the first chambers: in turn " + order + " (expected SScccS: chambers 1, 2, then 3-5 empty, "
              "then 0)");
    }
    // g15 (the second review's holes, 2026-12-06)
    {
        Gun ar(Ar());
        const bool thumbNot = ar.GrabMagazine(true) == Event::kNone && ar.state().magIn && ar.state().latched;  // an AR's magazine needs its button
        Gun oob(Ar());
        oob.PullHandle(0.5);
        const bool outOfBattery = oob.Trigger() == Event::kNone;
        oob.LetGoHandle();
        const bool backInBattery = oob.Trigger() == Event::kShot;
        Gun bolt(M40());
        bolt.Trigger(), bolt.LiftBolt(), bolt.PullHandle(1.0);
        const bool noTurnBack = bolt.TurnBoltDown() == Event::kNone && bolt.state().boltUp;  // a Remington 700 can't lock with its bolt drawn back
        Gun belt(M249());
        belt.state().beltLaid = false, belt.state().coverOpen = false;
        const bool shutCover = belt.LayBelt() == Event::kNone;
        belt.state().coverOpen = true;
        const bool openCover = belt.LayBelt() == Event::kBeltLaid;
        Gun f(F2000());
        f.PressB(false);
        const bool secondB = f.PressB(false) == Event::kNone && f.state().magIn && !f.state().latched;  // unlatched stays in the well
        Gun rev(Magnum());
        const bool noHandle = rev.PullHandle(1.0) == Event::kNone && rev.state().handle == 0 && !rev.state().extracted;
        Gun locked(Ar());
        for (int i = 0; i < 40; ++i)
            locked.Trigger();
        const bool lockedNoShow = locked.state().boltLocked && locked.PullHandle(0.5) != Event::kChamberShown;
        Gun full(Ar());
        full.PullHandle(1.0), full.PullHandle(0.0);
        const bool fullNoShow = full.PullHandle(1.0) != Event::kChamberShown;
        Check(thumbNot && outOfBattery && backInBattery && noTurnBack && shutCover && openCover && secondB && noHandle && lockedNoShow && fullNoShow,
              "g15",
              "an AR's latched magazine doesn't come to a thumb; no shot out of battery (handle back), one once home; a turn bolt doesn't turn down drawn "
              "back; no belt laid under a shut cover; B again on an unlatched F2000 magazine: nothing; a revolver has no handle; the chamber isn't "
              "'shown' on a locked bolt nor at the full stroke");
    }
    // g16 a shell through the open port (#84)
    {
        Gun p(Pump());
        p.state().magRounds = 0, p.state().loose = 2;
        p.Trigger();  // the chambered shell fired: the action is free
        const Event noShell = (p.PullHandle(1.0), p.PortLoad());  // nothing in the hand
        p.TakeFromPouch();
        const Event inPort = p.PortLoad();
        const Event home = p.LetGoHandle();
        const bool fromPort = inPort == Event::kShellInPort && home == Event::kChambered && p.state().magRounds == 0 && p.Rounds() == 1 &&
                              !p.state().holding && p.Trigger() == Event::kShot;
        p.PullHandle(1.0);
        const bool usedOnce = p.LetGoHandle() == Event::kRodeHomeEmpty && p.Rounds() == 0;  // the port's shell is gone: nothing from nowhere
        Gun twice(Pump());
        twice.state().magRounds = 0, twice.state().loose = 2;
        twice.Trigger(), twice.PullHandle(1.0), twice.TakeFromPouch(), twice.PortLoad(), twice.TakeFromPouch();
        const bool secondRefused = twice.PortLoad() == Event::kNone && twice.state().holding;
        Gun shut(Pump());
        shut.state().magRounds = 0, shut.state().loose = 2;
        shut.Trigger(), shut.PullHandle(1.0), shut.LetGoHandle();  // the case out, home on an empty tube: an empty chamber, the action shut
        shut.TakeFromPouch();
        const Event closed = shut.PortLoad();  // the action closed
        shut.PressActionRelease(), shut.PullHandle(0.5);  // (cocked: the release first)
        const Event halfOpen = shut.PortLoad();  // short of the full stroke: the port isn't open
        Gun tubeFull(Pump());
        tubeFull.state().magRounds = 3, tubeFull.state().loose = 1;
        tubeFull.Trigger(), tubeFull.PullHandle(1.0), tubeFull.TakeFromPouch();
        const Event doubleFeed = tubeFull.PortLoad();  // a shell already on the carrier from the tube: refused, still in the hand
        const bool tubeKept = doubleFeed == Event::kNone && tubeFull.state().holding && tubeFull.LetGoHandle() == Event::kChambered &&
                              tubeFull.state().magRounds == 2;  // the tube's shell chambered
        const Traits m1014t{Feed::kTube, Release::kLever, true, false, Cycle::kNone, 7, true, true};
        Gun m(m1014t);
        m.state().magRounds = 0, m.state().loose = 1;
        const Event lastShot = m.Trigger();
        m.TakeFromPouch();
        const Event mPort = m.PortLoad();
        const Event released = m.PressCatch();
        const bool m1014 = lastShot == Event::kShotLocked && mPort == Event::kShellInPort && released == Event::kChambered &&
                            m.Trigger() == Event::kShotLocked &&  // fired, and locked back again on the empty tube
                            m.PressCatch() == Event::kRodeHomeEmpty && m.Rounds() == 0;  // released again: empty, the port's shell used once
        Gun rifle(Ar());
        for (int i = 0; i < 40; ++i)
            rifle.Trigger();
        rifle.state().pouch = {30};
        rifle.TakeFromPouch();
        const Event notTube = rifle.PortLoad();
        Check(noShell == Event::kNone && fromPort && usedOnce && secondRefused && closed == Event::kNone && halfOpen == Event::kNone && tubeKept &&
                  m1014 && notTube == Event::kNone,
              "g16",
              "870 fore-end back, tube empty: a shell through the port chambers as it goes home, once (the next rack is empty, a second shell refused); "
              "not with shells in the tube (a double feed), the action shut or half open"
              "; M1014 locked back: port, bolt release, shot (locked back again); not on a magazine gun");
    }
    // g17 single action (#84)
    {
        Gun r(Magnum());
        const int u0 = r.state().under;
        const Event back = r.ThumbHammer();
        const bool turned = r.state().under == (u0 + 1) % 6;
        const Event again = r.ThumbHammer();
        const Event noOpen = r.OpenCylinder();
        const Event sa = r.Trigger();
        const bool notTurnedAgain = r.state().under == (u0 + 1) % 6 && r.state().cylinder[static_cast<size_t>((u0 + 1) % 6)] == Chamber::kSpent;
        const Event da = r.Trigger();
        const bool daTurns = r.state().under == (u0 + 2) % 6;
        const Event opens = r.OpenCylinder();
        const Event openNoThumb = r.ThumbHammer();
        Gun dao(Dao());
        const Event noSpur = dao.ThumbHammer();
        Check(back == Event::kHammerBack && turned && again == Event::kNone && noOpen == Event::kNone && sa == Event::kShot && notTurnedAgain &&
                  da == Event::kShot && daTurns && opens == Event::kCylinderOpened && openNoThumb == Event::kNone && noSpur == Event::kNone,
              "g17",
              "revolver: the hammer thumbed back turns the next chamber; the cylinder won't open then; the trigger fires it without turning again; "
              "double action turns; no thumbing with the cylinder open; no spur (DAO-12), no single action");
    }
    // g18 the third review's edges (#84)
    {
        Options off;
        off.coverNeedsBoltBack = false;
        Gun coverOff(M249(), off);
        coverOff.state().cocked = false;
        const Event opened = coverOff.OpenCover();
        Gun coverOn(M249());
        coverOn.state().cocked = false;
        const Event blocked = coverOn.OpenCover();
        Gun openFire(M249());
        openFire.state().cocked = true, openFire.state().coverOpen = true;
        const int before = openFire.state().magRounds;
        const Event slam = openFire.Trigger();
        const bool coverFire = slam == Event::kRodeHomeEmpty && openFire.state().magRounds == before;
        Gun shortPull(Ar());
        const Event shortOf = shortPull.PullHandle(0.15);  // (numbers, not the constants: they pin kCheckStroke and kFullStroke)
        shortPull.LetGoHandle();
        Gun nearFull(Ar());
        const Event ejected = nearFull.PullHandle(0.95);
        Gun button(Ar());
        const bool noPaddle = button.PressPaddle() == Event::kNone && button.state().magIn && button.state().latched;
        Check(opened == Event::kCoverOpened && blocked == Event::kCoverBlocked && coverFire && shortOf == Event::kNone &&
                  ejected == Event::kRoundEjected && noPaddle,
              "g18",
              "coverNeedsBoltBack off: the cover opens with the bolt home (on: blocked); an M249 fired with its cover open slams home empty; 0.15 shows "
              "nothing, 0.95 is a full stroke; a paddle pressed on a button gun: nothing");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
