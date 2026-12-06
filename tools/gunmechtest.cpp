// Every gun as the real one: the rules (src/gunmech.h; #72, #81), without a game.
//   g1  hold-open: an M416 fired dry locks its bolt back on the last round; the trigger then does nothing (no click)
//   g2  ride-forward: an AK-74M fired dry closes on an empty chamber; one dry click, then a dead trigger until racked
//   g3  B per release kind: a button drops the magazine free (or into the hand on it); a paddle unlatches it, still seated; a gun that isn't
//       drop-free (F2000) unlatches; a pull release (P90) and a belt or tube do nothing; with bOnPaddle off a paddle gun ignores B
//   g4  the catch: a fresh magazine and the catch chamber a round (30 in the gun); the catch on an empty magazine rides home empty; no catch on
//       an AK
//   g5  the trigger sends a locked bolt home on a fed magazine (the owner's ask), and not with the option off or the magazine empty
//   g6  tactical against empty: a reload with a round chambered keeps it (30+1)
//   g7  the handle: short of the full stroke it rides home and feeds nothing; eased back it shows the chamber; past it a live round flies out and
//       the next one feeds; a full rack on an empty magazine of a hold-open gun leaves the bolt locked back
//   g8  the AK reload: the paddle or a thumb on it frees the magazine, a pull alone doesn't; a fresh magazine knocks a seated one out and seats
//       next; an AR's seated magazine isn't knocked out
//   g9  the pouch: magazines keep their own rounds (a half one stowed comes out half; the fullest is taken first); a dropped one is lost
//   g10 nothing reloads by itself: a gun fired dry and triggered on keeps an empty magazine and the pouch as it was
//   g11 open bolt (M249): charged once, fires bursts with the bolt caught back; the box run dry slams the bolt home and it must be charged; the
//       cover won't open with the bolt home (the option), the box comes off only with the cover up, a new belt must be laid before it fires
//   g12 turn bolt (M40A5): lift, back (the case flies), forward (feeds), down; no shot with the bolt up or before it is worked; straight pull
//       back and forward only
//   g13 pump (870 MCS): a short stroke feeds nothing, a full one ejects and feeds; shells one at a time up to the tube's capacity
//   g14 revolver (.44 Magnum): double action fires each live round and clicks on spent cases; open, empty, a speedloader, close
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

Traits Ar() { return {Feed::kBox, Release::kButton, true, false, Cycle::kNone, 30, true}; }
Traits Ak() { return {Feed::kRock, Release::kPaddle, false, false, Cycle::kNone, 30, true}; }
Traits F2000() { return {Feed::kBox, Release::kButton, false, false, Cycle::kNone, 30, false}; }
Traits P90() { return {Feed::kTop, Release::kPull, false, false, Cycle::kNone, 50, false}; }
Traits M249() { return {Feed::kBelt, Release::kLever, false, true, Cycle::kNone, 200, true}; }
Traits M40() { return {Feed::kBox, Release::kButton, false, false, Cycle::kBolt, 5, true}; }
Traits StraightPull() { return {Feed::kBox, Release::kButton, false, false, Cycle::kStraightPull, 5, true}; }
Traits Pump() { return {Feed::kTube, Release::kLever, false, false, Cycle::kPump, 7, true}; }
Traits Magnum() { return {Feed::kCylinder, Release::kLever, false, false, Cycle::kDoubleAction, 6, true}; }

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
        Gun g(Ak());
        const int shots = FireDry(g);
        const Event a = g.Trigger(), b = g.Trigger();
        Check(shots == 31 && !g.state().boltLocked && a == Event::kNone && b == Event::kNone, "g2",
              "AK-74M: 31 shots, the bolt home on an empty chamber (the last shot's trigger already clicked nothing more)");
        // (FireDry stopped on the click: the first trigger after the last round.)
        Gun h(Ak());
        h.state().magRounds = 0;
        const Event click = h.Trigger(), shot = h.Trigger(), dead = h.Trigger();  // the chambered round, then empty
        Check(click == Event::kShot && shot == Event::kDryClick && dead == Event::kNone, "g2",
              "one round left: the shot, one dry click, then a dead trigger");
        h.state().magRounds = 0;
        h.TakeFromPouch();  // (empty pouch: nothing)
        h.state().pouch = {30};
        h.PressB(false), h.PressPaddle(), h.GrabMagazine(true), h.LetGo(false), h.TakeFromPouch(), h.Insert();
        const Event still = h.Trigger();
        const Event racked = Rack(h);
        Check(still == Event::kNone && racked == Event::kChambered && h.Trigger() == Event::kShot, "g2",
              "a fresh magazine alone doesn't wake the trigger; a rack chambers and it fires");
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
        const Event unlatched = paddle.PressB(false);
        Check(unlatched == Event::kMagazineUnlatched && paddle.state().magIn && !paddle.state().latched, "g3",
              "paddle: B unlatches, the magazine stays in the well");
        Gun f2000(F2000());
        Check(f2000.PressB(false) == Event::kMagazineUnlatched && f2000.state().magIn && f2000.GrabMagazine(false) == Event::kMagazineOut, "g3",
              "F2000 (not drop-free): B unlatches, the hand pulls it out");
        Gun p90(P90()), belt(M249()), tube(Pump());
        Check(p90.PressB(false) == Event::kNone && belt.PressB(true) == Event::kNone && tube.PressB(false) == Event::kNone &&
                  p90.GrabMagazine(true) == Event::kMagazineOut,
              "g3", "P90, M249, 870: B does nothing; the P90's magazine comes off with the thumb on its catch");
        Options real;
        real.bOnPaddle = false;
        Gun strict(Ak(), real);
        Check(strict.PressB(false) == Event::kNone && strict.state().latched && strict.PressPaddle() == Event::kMagazineUnlatched, "g3",
              "bOnPaddle off: B leaves an AK latched, the support thumb on the paddle frees it");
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
        FireDry(ak);
        Check(ak.PressCatch() == Event::kNone, "g4", "an AK has no catch");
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
        Check(shown == Event::kChamberShown && early == Event::kHandleRodeHome && g.Rounds() == before &&
                  g.state().chamber == Chamber::kLive,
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
        g.state().pouch = {30, 30};
        for (int i = 0; i < 15; ++i)
            g.Trigger();
        g.PressB(true);
        const int half = g.state().heldRounds;
        g.LetGo(true);
        g.TakeFromPouch();
        const int first = g.state().heldRounds;
        g.Insert();
        g.PressB(true), g.LetGo(true);  // the full one back
        g.TakeFromPouch(), g.LetGo(true);
        std::vector<int> pouch = g.state().pouch;
        std::sort(pouch.begin(), pouch.end());
        Check(half == 15 && first == 30 && pouch.size() == 3 && pouch[0] == 15 && pouch[1] == 30 && pouch[2] == 30, "g9",
              "the 15-round magazine stowed stays 15; the fullest is taken first; the pouch holds 15, 30, 30");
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
        const Event cocked = Rack(g);
        int shots = 0;
        for (int i = 0; i < 10; ++i)
            shots += g.Trigger() == Event::kShot;
        Check(nothing == Event::kNone && blocked == Event::kCoverBlocked && cocked == Event::kBoltCocked && shots == 10 && g.state().cocked &&
                  g.state().chamber == Chamber::kEmpty,
              "g11", "M249: dead with the bolt home, the cover won't open; charged once, 10 shots with the bolt caught back, nothing in the chamber");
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
        Gun s(StraightPull());
        s.Trigger();
        const Event sOut = s.PullHandle(1.0);
        const Event sFed = s.LetGoHandle();
        Check(s.LiftBolt() == Event::kNone && sOut == Event::kCaseEjected && sFed == Event::kChambered && s.Trigger() == Event::kShot, "g12",
              "straight pull: no lift, back and forward, fires");
    }
    // g13
    {
        Gun g(Pump());
        g.state().loose = 3;
        g.Trigger();
        g.PullHandle(0.7);
        const Event shortStroke = g.LetGoHandle();
        const Event stillDead = g.Trigger();
        const Event caseOut = g.PullHandle(1.0);
        const Event fed = g.LetGoHandle();
        Check(shortStroke == Event::kHandleRodeHome && stillDead == Event::kNone && caseOut == Event::kCaseEjected && fed == Event::kChambered &&
                  g.state().magRounds == 6,
              "g13", "870: a short stroke feeds nothing, the trigger stays dead; a full one throws the case and feeds (6 in the tube)");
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
        const Event emptied = g.EmptyCylinder();
        g.TakeFromPouch();
        const Event loaded = g.Insert();
        const Event closedFire = g.Trigger();
        g.CloseCylinder();
        Check(shots == 6 && click == Event::kDryClick && noRoom == Event::kNone && emptied == Event::kCylinderEmptied && loaded == Event::kMagazineIn &&
                  closedFire == Event::kNone && g.Trigger() == Event::kShot && g.state().magRounds == 5,
              "g14", ".44 Magnum: 6 shots, a click on spent cases; no room until emptied; a speedloader; no shot open; closed it fires (5 left)");
    }
    std::printf("%s (%d failed)\n", g_failures ? "FAILED" : "ALL PASS", g_failures);
    return g_failures;
}
