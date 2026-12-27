#pragma once

#include <cstdint>

#include "turnbolt.h"

// A turn bolt's gun in play (the M40A5, the SV-98, the M98B): its chamber kept in step with the game's count of rounds. turnbolt.h has the bolt under the
// hand; here is what the count says to it: a shot fired (the round chambered is a fired case now: nothing fires till the bolt's been worked), the game's
// own reload (X: a round chambered, the bolt home), another gun in the hands (its chamber as it was left). Pure: no game calls, no logs
// (tools/bolt40test.cpp runs it).
//
// The mod's count: the rounds that fire and one the trigger's stop keeps (pickrules.h, StaysAtEject), so what fires is the count less one, and with a live
// round chambered it's one of those: the rest are in the magazine.
namespace boltplay {

struct Kept {
    uint32_t firing = 0;  // the game's gun (its firing state's address: compared, never read)
    turnbolt::Chamber chamber = turnbolt::Chamber::kEmpty;
};

struct Play {
    const turnbolt::Gun* gun = nullptr;  // the gun fed last
    uint32_t firing = 0;
    int was = -1;              // its count last frame (-1 not known)
    float sinceShot = 100.0f;  // s
    Kept kept[4];              // the guns put away lately
    int next = 0;
};

struct In {
    float dt = 0.0f;
    const turnbolt::Gun* gun = nullptr;  // null: no such gun in the hands
    uint32_t firing = 0;
    bool counted = false;                // loaded is this gun's own count now (not another's in its slot, not waited for)
    int loaded = 0;
    bool magOut = false;
    bool seated = false;                 // a magazine went home by hand this frame
    bool spent = false;                  // the bolt threw a live round out this frame: its round taken off the count already
    bool oneIsNone = true;               // a count of one is an empty gun (weapon.txt "racklive": without it a full one's is one too, its magazine out)
};

enum class Seen { kNone, kShot, kReloaded, kAnother, kWorked };

inline void Forget(Play& p) {
    p = Play{};
}

// Rounds in the seated magazine for the bolt to feed (turnbolt::Frame::magazine): -1 none seated.
inline int Magazine(int loaded, bool magOut, turnbolt::Chamber chamber) {
    if (magOut)
        return -1;
    const int fires = loaded > 1 ? loaded - 1 : 0;
    return chamber == turnbolt::Chamber::kLive && fires > 0 ? fires - 1 : fires;
}

// The game's own reload (X held: the gun in the hands is the bolt's own, or another), a gun the game gave (neither), a new life: only the bolt's own reload
// closes it on a round. Put away it stays as it was left, and a gun given has its chamber by its own count (See, another firing state).
inline void Chambered(Play& p, bool newLife, bool bolts) {
    if (newLife || bolts)
        turnbolt::Reset(turnbolt::Chamber::kLive);
    if (newLife)
        Forget(p);  // (its chamber by its count again)
}

// The magazine button held asks for the game's own reload. That does nothing while the gun is full as the game counts it (the first shot of a full one just
// fired, or a fresh magazine just put in by hand) or no round is spare: the rifle only went on clicking on its fired case. There the hold works the bolt itself.
// chamber: HeldBoltChamber's (-1 no turn bolt by hand, 0 nothing to fire, 1 a live round); floor: an empty gun's count; hidden: its rounds out of the
// game's count; capacity: a magazine's.
inline bool HoldWorksIt(int chamber, bool magOut, int loaded, int floor, int spare, int hidden, int capacity) {
    return chamber == 0 && !magOut && loaded > floor && capacity > 0 && (spare <= 0 || loaded + hidden >= capacity);
}

// A live round where the count has none to fire isn't there, whatever put it down as one: nothing fires till the bolt's been worked.
inline Seen ByCount(const In& in) {
    const turnbolt::Result now = turnbolt::Now();
    if (in.oneIsNone && in.loaded <= 1 && now.locked && now.chamber == turnbolt::Chamber::kLive)
        turnbolt::Reset(turnbolt::Chamber::kEmpty);
    return Seen::kNone;
}

// Once a frame, after the hand's own work on the bolt.
inline Seen See(Play& p, const In& in) {
    p.sinceShot += in.dt;
    if (!in.gun || !in.counted)
        return Seen::kNone;
    const turnbolt::Result now = turnbolt::Now();
    if (in.gun != p.gun || in.firing != p.firing) {
        // The one put away: a round on its way in counts as in (it's taken out again with its bolt home).
        if (p.gun) {
            Kept* k = nullptr;
            for (Kept& each : p.kept)
                if (each.firing == p.firing)
                    k = &each;
            if (!k)
                k = &p.kept[p.next], p.next = (p.next + 1) % 4;
            k->firing = p.firing;
            k->chamber = now.roundUp ? turnbolt::Chamber::kLive : now.chamber;
        }
        turnbolt::Chamber chamber = in.loaded > 1 ? turnbolt::Chamber::kLive : turnbolt::Chamber::kEmpty;
        for (const Kept& each : p.kept)
            if (each.firing && each.firing == in.firing && p.gun)
                chamber = each.chamber;
        turnbolt::Reset(chamber);
        p.gun = in.gun;
        p.firing = in.firing;
        p.was = in.loaded;
        p.sinceShot = 100.0f;
        return Seen::kAnother;
    }
    const int was = p.was;
    p.was = in.loaded;
    if (in.magOut && was == 2 && in.loaded == 1 && !in.spent && turnbolt::Fire()) {  // (with the magazine out the chamber's own round, fired)
        p.sinceShot = 0.0f;
        return Seen::kShot;
    }
    if (was < 0 || in.magOut || in.seated || in.spent || in.loaded == was)
        return ByCount(in);
    if (in.loaded > was) {  // (the game's own reload: it works the bolt itself)
        turnbolt::Reset(turnbolt::Chamber::kLive);
        return Seen::kReloaded;
    }
    if (turnbolt::Fire()) {
        p.sinceShot = 0.0f;
        return Seen::kShot;
    }
    return ByCount(in);
}

// Why the trigger fires nothing now, or null. (The magazine out is the caller's own word.)
inline const char* Why(const turnbolt::Result& now) {
    if (!now.locked)
        return now.back > 0.0f ? "the bolt is open: push it home and turn it down" : "the bolt is turned up: turn it down";
    if (now.chamber == turnbolt::Chamber::kFired)
        return "the bolt hasn't been worked since the shot: turn it up, draw it back, push it home, turn it down";
    if (now.chamber == turnbolt::Chamber::kEmpty)
        return "nothing is chambered: work the bolt";
    return nullptr;
}

}  // namespace boltplay
