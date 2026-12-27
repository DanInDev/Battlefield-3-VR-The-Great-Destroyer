// What one write of the bullets' start does with one of the places the scatter's scan found (skin.cpp: g_rifleShot, ClearRifleSpread's shot data at
// the gun in hand's speed; written each frame from ShotStart by the M416's own path, DrawGun, and the held guns', DrawHeldPart): pure, no game, so
// tools/bulletspeedtest.cpp runs the very rule skin.cpp runs (lane-streetguns-1209, docs/research/street-guns.md).
//
// A place is written only while it is still a shot's data as it was left (its direction straight, its start none or what was last written there: else
// a load has moved it and this memory is something else's) and its speed is one of skin.cpp's IsBulletSpeed list; a place that isn't is dropped (its
// line said), as ever. One speed besides: 420 m/s, the P90's, which is the SCAR-H's too and has never been on that list: the SCAR-H's start is dropped
// at its first write and its bullets start where the game starts them (the main session's decision of 2026-12-09: "the SCAR-H stays exactly as on
// main"; adding 420 to the list would change it, a separate fix for later, to be proven by a hit test in Operation Guillotine). So 420 is taken only
// while the P90's row is the gun in hand (or the A-91's, 2026-12-20: its bullets fly at 420 too, a91rows.h; p90InHand is either):
//   the P90's row in hand: written;
//   the SCAR-H's in hand: dropped, as on main; one whose start the P90's row wrote (none on main) is first given its game's own start back (none:
//     the scan takes only those), so the SCAR-H's bullets start where the game starts them, exactly as on main, whichever gun's data it is (both
//     guns' data are 420 and the P90's scan finds both);
//   any other gun in hand: kept and not written, so the P90 back in hand writes it again (a place dropped with its start written is never found by a
//     scan again, and the P90 would fire from where its start was last left).
// Nothing of this changes any other speed's place.
//
// weapon.txt "scarhshot 1" (playerfix.h, 2026-12-21, off till that hit test): with the SCAR-H's row in hand its start is written too (OfScarh, asked
// before TakeOf). With the word off it is given back to the game where it was written, not written otherwise, and the place is kept either way: dropped,
// the word switched on had nothing to write till the next search, up to ten minutes on (the game's own run of 2026-12-21 22:10).

#pragma once

namespace shotplace {

enum class Take { kWrite, kDrop, kKeep, kRestore };  // kRestore: the game's own start (0 0 0) written back, then dropped

inline constexpr float kP90Speed = 420.0f;  // (p90rows::kSpeed once its row is in: skin.cpp must then assert the two agree)

// shaped: the place's data read back whole and as it was left (above); startNone: its start (0 0 0), never written or given back; listed: its speed
// one of IsBulletSpeed's; speed: its speed as the game has it (bulletspeed::Game's); p90InHand, scarhInHand: the held gun in hand is the P90's row,
// the SCAR-H's.
constexpr Take TakeOf(bool shaped, bool startNone, bool listed, float speed, bool p90InHand, bool scarhInHand) {
    if (!shaped)
        return Take::kDrop;
    if (listed)
        return Take::kWrite;
    if (speed != kP90Speed)
        return Take::kDrop;
    if (p90InHand)
        return Take::kWrite;
    if (scarhInHand)
        return startNone ? Take::kDrop : Take::kRestore;
    return Take::kKeep;
}

// With the SCAR-H's row in hand, before TakeOf: kWrite, kKeep, kRestore (its start given back, the place kept), or kDrop: not its place, TakeOf's to judge.
constexpr Take OfScarh(bool on, bool shaped, bool startNone, float speed) {
    if (!shaped || speed != kP90Speed)
        return Take::kDrop;
    return on ? Take::kWrite : startNone ? Take::kKeep : Take::kRestore;
}

}  // namespace shotplace
