#pragma once
// gunmech.h's rules following the gun in hand from the mod's own events (#72's bench part, the first slice): the shots the game's count says were
// fired, the magazine out and in by hand (ammo.cpp's Eject and Insert), the bolt sent home. It writes nothing to the game: it says where the real
// gun's rules and the mod's count part (gunmechrun.cpp logs it), so the headset sessions show what wiring the rules into the count will change.
// Engine-free; tools/gunmechshadowtest.cpp walks an AR and an AK through an empty and a tactical reload.

#include <cstdio>
#include <string>

#include "gunfacts.h"
#include "gunmech.h"
#include "recoilguns.h"

namespace gunmechshadow {

// The class issues' name for a gun the guns' table (recoilguns.h) names otherwise: the table's names are the logs'.
inline const gunfacts::Gun* FactOf(const char* tableName) {
    if (!tableName)
        return nullptr;
    struct Alias {
        const char* table;
        const char* facts;
    };
    // (The Glock 18's blueprint is drawn by the G17C as well, #44: taken as the G18, the one whose blueprint it is. The M16A4's by the M16A3 too:
    // their rows are the same.)
    static constexpr Alias kAliases[] = {{"PKP", "PKP Pecheneg"}, {"Type 88", "Type 88 LMG"}, {"Glock 18", "G18"}, {"MP-443", "MP443"},
                                         {"SG 553", "SG553"},     {"870 MCS", "870MCS"},     {"SV-98", "SV98"},   {"Mk11 Mod 0", "MK11 Mod 0"},
                                         {"AS Val", "AS VAL"}};
    for (const Alias& a : kAliases)
        if (recoilguns::SameName(a.table, tableName))
            return gunfacts::Find(a.facts);
    for (const gunfacts::Gun& g : gunfacts::All()) {
        const std::string name(g.name);
        if (recoilguns::SameName(name.c_str(), tableName))
            return &g;
    }
    return nullptr;
}

inline const char* EventName(gunmech::Event e) {
    using gunmech::Event;
    switch (e) {
    case Event::kNone: return "nothing";
    case Event::kShot: return "shot";
    case Event::kShotLocked: return "shot, the bolt locked back";
    case Event::kDryClick: return "a dry click";
    case Event::kRodeHomeEmpty: return "the bolt rode home empty";
    case Event::kMagazineDropped: return "the magazine dropped";
    case Event::kMagazineUnlatched: return "the magazine unlatched, still in the well";
    case Event::kMagazineOut: return "the magazine out in the hand";
    case Event::kMagazineIn: return "the magazine in";
    case Event::kKnockedOut: return "the old magazine knocked out";
    case Event::kChambered: return "a round chambered";
    case Event::kBoltLocked: return "the bolt held back";
    case Event::kRoundEjected: return "a live round ejected";
    case Event::kCaseEjected: return "a case ejected";
    case Event::kHandleRodeHome: return "the handle rode home, nothing fed";
    case Event::kBoltCocked: return "the bolt cocked";
    default: return "another step";
    }
}

class Shadow {
public:
    Shadow() = default;
    // The gun as found: its row, its magazine's size (the game's), the rounds in it as the mod counts them (the chamber's and the magazine's).
    Shadow(const gunfacts::Gun& fact, int capacity, int rounds) : fact_(&fact) {
        gunmech::Traits t = gunfacts::TraitsOf(fact);
        t.capacity = capacity > 0 ? capacity : 1;
        gun_ = gunmech::Gun(t);
        Adopt(rounds);
    }

    bool known() const { return fact_ != nullptr; }
    const gunfacts::Gun* fact() const { return fact_; }
    const gunmech::Gun& gun() const { return gun_; }
    int Rounds() const { return fact_ ? gun_.Rounds() : 0; }

    // Set to the mod's count after the two part (or at meeting): a closed bolt keeps one in the chamber, the rest in the magazine; an open bolt keeps
    // its chamber empty. The bolt forward, a magazine in; with the magazine out and a round or none, only the chamber set.
    void Adopt(int rounds) {
        if (!fact_)
            return;
        gunmech::State& s = gun_.state();
        rounds = rounds < 0 ? 0 : rounds;
        if (!s.magIn && rounds <= 1) {
            // (The magazine out, a round or none in the chamber: the hand's reload under way. The rest as it is.)
            s.chamber = rounds == 1 ? gunmech::Chamber::kLive : gunmech::Chamber::kEmpty;
            return;
        }
        const bool chamber = !gun_.traits().openBolt && gun_.traits().feed != gunmech::Feed::kCylinder && rounds > 0;
        s.magIn = true;
        s.latched = true;
        s.chamber = chamber ? gunmech::Chamber::kLive : gunmech::Chamber::kEmpty;
        s.magRounds = rounds - (chamber ? 1 : 0);
        s.boltLocked = false;
        s.cocked = true;
        s.holding = false;
        s.heldRounds = 0;
        s.boltUp = false;
        s.portShell = false;
        s.coverOpen = false;
        s.beltLaid = true;
    }

    // The game fired a round: the trigger, as the rules have it. Returns what the rules did (a shot is the two agreeing).
    gunmech::Event Shot() { return fact_ ? gun_.Trigger() : gunmech::Event::kNone; }

    // The magazine out by hand (the mod's Eject: B, or the hand pulling it): released into the hand that takes it.
    gunmech::Event MagazineOut() {
        if (!fact_ || !gun_.state().magIn)
            return gunmech::Event::kNone;
        gunmech::Event e = gun_.PressB(true);
        if (e == gunmech::Event::kMagazineUnlatched || e == gunmech::Event::kNone)
            e = gun_.GrabMagazine(true);  // a paddle gun, or one not drop-free: the hand pulls it
        if (gun_.state().magIn)  // (still in: the rules have no way out by B on this gun; the mod took it out, so take it)
            gun_.state().magIn = false, gun_.state().holding = true, e = gunmech::Event::kMagazineOut;
        // The old one goes away (stowed or dropped: the mod doesn't say); the hand is free for the fresh one.
        gun_.state().holding = false;
        gun_.state().heldRounds = 0;
        return e;
    }

    // A fresh magazine pushed home by hand (the mod's Insert), rounds in it.
    gunmech::Event MagazineIn(int rounds) {
        if (!fact_)
            return gunmech::Event::kNone;
        gunmech::State& s = gun_.state();
        if (s.magIn)  // (the mod put one in without taking one out: the old one first)
            MagazineOut();
        s.holding = true;
        s.heldRounds = rounds;
        return gun_.Insert();
    }

    // The bolt sent home (the catch, a slingshot, the game's own reload): from locked back by the catch where it has one; otherwise a full pull of
    // the handle and let go. Nothing when there's a round in the chamber already and the bolt is forward.
    gunmech::Event BoltHome() {
        if (!fact_)
            return gunmech::Event::kNone;
        const gunmech::State& s = gun_.state();
        if (s.boltLocked && gun_.traits().boltCatch) {
            const gunmech::Event e = gun_.PressCatch();
            if (e != gunmech::Event::kNone)
                return e;
        }
        if (s.chamber == gunmech::Chamber::kLive && !s.boltLocked)
            return gunmech::Event::kNone;
        gun_.PullHandle(1.0);
        return gun_.LetGoHandle();
    }

    // One line for the log: "29+1, the bolt forward, a magazine in".
    std::string Line() const {
        if (!fact_)
            return "no gun the rules know";
        const gunmech::State& s = gun_.state();
        char out[160];
        std::snprintf(out, sizeof(out), "%d+%d, the bolt %s, %s", s.magRounds, s.chamber == gunmech::Chamber::kLive ? 1 : 0,
                      s.boltLocked ? "locked back" : s.boltUp ? "up" : "forward", s.magIn ? (s.latched ? "a magazine in" : "the magazine unlatched") : "no magazine");
        return out;
    }

    // Its kind for the log: "box, button, holds open on a catch".
    std::string Kind() const {
        if (!fact_)
            return "";
        const gunmech::Traits& t = gun_.traits();
        static const char* const kFeeds[] = {"box", "rocked in", "on top", "drum", "belt", "tube", "cylinder"};
        static const char* const kReleases[] = {"button", "paddle", "pulled", "lever"};
        std::string k = std::string(kFeeds[static_cast<int>(t.feed)]) + ", " + kReleases[static_cast<int>(t.release)];
        k += t.openBolt ? ", open bolt" : t.holdOpen ? (t.boltCatch ? ", holds open on a catch" : ", holds open, the handle sends it home") : ", no hold-open";
        if (t.cycle == gunmech::Cycle::kBolt)
            k += ", turn bolt";
        else if (t.cycle == gunmech::Cycle::kPump)
            k += ", pump";
        return k;
    }

private:
    const gunfacts::Gun* fact_ = nullptr;
    gunmech::Gun gun_;
};

}  // namespace gunmechshadow
