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

}  // namespace shotcount
