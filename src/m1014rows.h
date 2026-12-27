#pragma once
// The M1014's own hands (docs/research/m1014.md): on its bolt handle, and on its shell. Its places (the ports, the handle's knob, the bolt's travel) are
// shellload.cpp's kM1014, which takes the handle's; the shell's is skin.cpp's kHeldTubes' to give (weapon.txt "shell1014").
//
// Its handle, by its mesh (mesh_13377_0, bone 0, the bolt with the handle on it): a round bar straight out of the bolt to the gun's right, from the
// receiver's wall (x -0.0162) to its end at x -0.0319, 7.5 mm across, its last 3 mm 9.7, its middle at y 0.1047, z 0.4920 with the bolt home; the bolt
// goes 6.0 cm back. The game never pulls it, in neither reload, so there is no hand of the game's to take it from. Till 2026-12-16 the left was a hand
// closed to a fist where it took the knob, up to 7 cm off it, and the right wasn't even closed. Now the plain hook of the rifles' levers
// (magposes/bar_lever.h, put on the bar by sidelever::On), each way for each hand the one whose two fingers come over the bar from its own side:
//   the left  over the top: reaching over the receiver, the little finger by it and the ring finger beside it down in front of the bar
//             from below:   the forearm under the gun's right side, the index by the receiver and the middle finger beside it up in front of the bar
//   the right over the top: the index by the receiver, the middle finger beside it
//             from below:   the little finger by it, the ring finger beside it
//
// Measured on the gun's own mesh by the skins themselves, both ways (the hand's points in the gun, the gun's in the hand), on the Marines' gloves and on
// Dima's, the right hand in the right glove's own skin, with the bolt at every 5 mm of its travel, the gun bare (Comrades') and with the Kobra (the one
// sight the campaign puts on it, Semper Fidelis's and The Great Destroyer's): the deepest in mm beside each (the owner's most: 1.5).
// tools/shellloadtest.cpp T16 runs the module with them, tools/sidelevertest.cpp measures them again.

#include "handpose.h"
#include "shellload.h"
#include "sidelever.h"

namespace magposes {
#include "magposes/m1014_shell.h"
}  // namespace magposes

namespace m1014rows {

inline constexpr sidelever::Hold kLeftOver = sidelever::On(magposes::kBarLittleHold, false, -0.01636f, 0.10560f, 0.49479f);   // 0.53
inline constexpr sidelever::Hold kLeftUnder = sidelever::On(magposes::kBarIndexHold, true, -0.01814f, 0.10474f, 0.49492f);    // 0.39
// (The right's: a left hand's on the gun mirrored across its middle, as sidelever.h writes them.)
inline constexpr sidelever::Hold kRightOver = sidelever::On(magposes::kBarIndexHold, false, 0.01802f, 0.10456f, 0.49448f);    // 0.17
inline constexpr sidelever::Hold kRightUnder = sidelever::On(magposes::kBarLittleHold, true, 0.01664f, 0.10311f, 0.49437f);   // 0.37

// Its own left hand on its shell (magposes/m1014_shell.h: the game's own hand at the loading port's mouth, M1014_partial.bin at 3.922 s, its middle
// finger out of the shell and its thumb closed on it), given to shellload for this gun alone (skin.cpp's kHeldTubes) in place of the pinch
// (shellposes.h), which is no hand of the game's: 72 degrees round from how the game holds this shell.
// On the way up the port it is drawn where it was measured clear of the gun, every part of it at most 1.4 mm in anything, on the Marines' gloves and on
// Dima's hands, the left and the right, the bolt home and held open:
//   - its roll about the shell's line, the left's 31 degrees round from the way's own turn as the game's lies there, the right's, its mirror, the other
//     way. Up to 1 cm up the way it is clear at any roll; 2 cm up the left is clear from -80 to 0, the right from 0 to 80 (past 0 the index finger's end
//     meets the receiver: 2 to 5 mm). And the shell gone on out of the fingers leans a little in them as the way levels out: 20 degrees round from its
//     own the middle finger is 1.2 in it, 30 round 2.0. So the hand's own roll is kept within 20 of the game's.
//   - no further up than the shell's catch, 2 cm, and there till the shell has gone on 3.5 cm, out of its fingers, and the player's hand is no longer
//     pushed on past it (it went up to 11 mm into the gun after that hand): then it comes away and opens.
//   - no further back down the port's line than 5 cm, as far as it was measured (the way lets go of it 6 cm back from its furthest push).
// The shell goes on out of the fingers as they hold it (OwnHold::loose the same table: nothing has to open for its rim).
// At the ejection port nothing draws the hand on the gun: it is the player's own there till the shell is laid in, 4.5 cm short of the port's middle. In
// this hand a shell brought nose first, its line turned 45 degrees to the port, is clear of the gun with the palm to it, either hand; held along the
// gun's side, its line the bore's, only with the palm flat to the gun (docs/research/m1014.md, section 7: every way round, in mm, beside the pinch's).
inline constexpr shellload::OwnHold kShellHold{&shellload::kM1014, magposes::kM1014ShellHold, magposes::kM1014ShellFingers, magposes::kM1014ShellFingers, {-31.0f, 31.0f}, 20.0f, 0.02f, 0.035f, 0.05f};
// Whose hand it is with no "shell1014" line in weapon.txt, set here alone: true, this one for every player ("shell1014 0" the pinch); false, the pinch,
// and "shell1014 1" gives this one. skin.cpp's g_shell1014 starts from it, its reset with no weapon.txt goes back to it, a read with no line takes it,
// and its change line says "the default" by it (tools/pumptest.cpp S4). True since 2026-12-16: seen right in the game that evening (both hands, the
// port's mouth and the way up), and the pinch it stands in for opens its fingers in the port's mouth at every let-go, through the receiver for 8 to 28
// frames, up to 29 mm, in every one of the review's 30 rounds (docs/research/m1014.md 7.2).
inline constexpr bool kShellHoldFitted = true;

}  // namespace m1014rows
