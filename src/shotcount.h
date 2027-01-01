#pragma once

// Rounds fired, counted from the gun in hand's loaded count between two frames (the drawn kick and the firing buzz: recoilrun.cpp), and in together
// mode where that count comes from (issue #34). Pure: no game, no logs; tools/shotcounttest.cpp.
//
// In the campaign the count is the game's own soldier's (ammo.cpp ReadRaw on the slot's firing state). On a VU server the client has no soldier of the
// game's to read in this process, but the client Lua tells the gun in hand's loaded rounds as this client has them, each frame they change (its own
// count, the trigger's: GET /ammo/state), and which slot is in hand (GET /gun/slots). Measured on the bench (2026-12-03, the M249): each round the
// client fired dropped the told count in the same frame the kick was asked for (200, 199, 198 at 50 ms apart).

namespace shotcount {

// Rounds fired between a frame with lastLoaded and one with loaded: 1 to 3 (a burst between two frames); none for a count not known (-1) either side,
// a count that went up (a magazine in), or one that fell by more than 3 (a magazine out and another in between frames, not shots).
inline int Fired(int lastLoaded, int loaded) {
    if (lastLoaded < 0 || loaded < 0)
        return 0;
    const int fired = lastLoaded - loaded;
    return fired >= 1 && fired <= 3 ? fired : 0;
}

// The told count stands for the slot asked about only while that slot is the one in hand (the Lua tells the gun in hand's count alone): told, the Lua's
// slots and counts were told at all; current, the slot it says is in hand; toldLoaded, its loaded count. False (and out untouched) otherwise.
inline bool ToldRounds(bool told, int current, int slot, int toldLoaded, int& out) {
    if (!told || slot < 0 || current != slot || toldLoaded < 0)
        return false;
    out = toldLoaded;
    return true;
}

// A magazine taken out by hand on a server: the server sets the gun to what stays in it (1 chambered, 0 in an open bolt's), and that comes back here as
// a told count a moment later, with nothing of the mod's own written (ammo::CountWrites): with 2 to 4 rounds left it looked like 1 to 3 shots, and the
// gun kicked for it. Each magazine out takes one such drop, the first to land on 1 or 0 from 2 or more within kAnswer seconds. A shot before it from 3 or
// more lands higher and counts, the chambered round's after it begins at 1 and counts; only one fired from just 2 in that moment is taken for the drop.
class HandOut {
public:
    static constexpr double kAnswer = 1.0;  // the Lua's poll, the way to the server and the count's way back

    // outs: the magazines taken out by hand so far (posebridge::MagazinesOut). True for the magazine's own drop. Asked every frame.
    bool Drop(double now, unsigned outs, int lastLoaded, int loaded) {
        if (outs != outs_) {
            if (known_)
                until_ = now + kAnswer;
            outs_ = outs, known_ = true;
        }
        known_ = true;
        if (now < until_ && lastLoaded >= 2 && (loaded == 0 || loaded == 1)) {
            until_ = -1.0;
            return true;
        }
        return false;
    }
    // The rounds fired (Fired), none for that drop.
    int Step(double now, unsigned outs, int lastLoaded, int loaded) { return Drop(now, outs, lastLoaded, loaded) ? 0 : Fired(lastLoaded, loaded); }

private:
    unsigned outs_ = 0;
    bool known_ = false;
    double until_ = -1.0;
};

}  // namespace shotcount
