// A tube shotgun's shells by hand on a server (issue #38): the count is the server mod's (bfvr-sync's ammo, posebridge::ServerAmmoTold), never
// the game's memory (#49: together mode reads no firing state). A shell pushed home by hand is told to the server (posebridge::NoteShell, the pose
// reply's "ammo" line), which puts it in the gun and takes it from the spare ones (bfvr-sync 0.2.5's shell). Till the server's count shows it, it's
// "pending": counted here so a second shell right after the first sees a fuller tube, and given up if the server hasn't shown it in a while (it
// refused: the gun full by its own count, no shells left, ammo off).
//
// The chamber, the bolt and the pump are the game's on a server (it fires and works the action by itself; the server's count is what's left), so
// the state is made afresh from the count each look: a shell chambered if there is any, the rest in the tube (shotgunammo::FromCount).
// Engine-free: tools/togethertubetest.cpp.
#pragma once

#include "shotgunammo.h"

namespace togethertube {

constexpr unsigned long long kPendingMs = 1500;  // a shell the server hasn't shown by then was refused

struct Told {
    bool known = false;  // the server has told a count for the gun in hand
    int loaded = 0;      // the rounds in the gun, the chambered one with them (the game's own count)
    int spare = 0;       // the shells left to load
    int capacity = 0;    // the most the gun holds, the chambered one with them (the server's capacityOf)
};

struct Count {
    int pending = 0;                   // shells told to the server and not yet in its count
    unsigned long long pendingAt = 0;  // when the last was told
    int lastLoaded = -1;               // the server's count at the last look (-1: none yet)
    int lastCapacity = -1;             // its capacity then: another gun drawn when it changes
};

// The server's word folded in: a rise of its count takes as many pending; another gun, or the pending ones too old, none pending.
inline void See(Count& c, const Told& t, unsigned long long now) {
    if (!t.known) {
        c = Count{};
        return;
    }
    if (c.lastCapacity != t.capacity) {
        c = Count{};
    } else if (c.lastLoaded >= 0 && t.loaded > c.lastLoaded) {
        c.pending -= t.loaded - c.lastLoaded;
        if (c.pending < 0)
            c.pending = 0;
    }
    if (c.pending > 0 && now - c.pendingAt > kPendingMs)
        c.pending = 0;
    c.lastLoaded = t.loaded;
    c.lastCapacity = t.capacity;
}

// The shells in the gun as this side has them: the server's and the pending ones.
inline int Loaded(const Count& c, const Told& t) {
    return t.loaded + c.pending;
}

inline int Spare(const Count& c, const Told& t) {
    const int s = t.spare - c.pending;
    return s > 0 ? s : 0;
}

// The tube's own size: the capacity less the chambered shell.
inline int TubeCapacity(const Told& t) {
    return t.capacity > 1 ? t.capacity - 1 : 1;
}

inline shotgunammo::State StateOf(const Count& c, const Told& t, bool pump) {
    const int total = Loaded(c, t);
    return pump ? shotgunammo::FromCountPump(total) : shotgunammo::FromCount(total);
}

// A shell pushed home by hand: told to the server (kIn, one more pending), or not (the gun full, or none left to load).
inline shotgunammo::Load Shell(Count& c, const Told& t, unsigned long long now) {
    if (!t.known || t.capacity < 1)
        return shotgunammo::Load::kNoShell;
    if (Loaded(c, t) >= t.capacity)
        return shotgunammo::Load::kFull;
    if (Spare(c, t) < 1)
        return shotgunammo::Load::kNoShell;
    ++c.pending;
    c.pendingAt = now;
    return shotgunammo::Load::kIn;
}

}  // namespace togethertube
