#pragma once
// Both shotguns' own hands on both their shells, shell by shell (the owner, 2026-12-17: "both shotguns use both holds and switch shell by shell, so it
// doesn't look the same every time"; both hands as he saw them in the fits' pictures, the M1014's middle finger out as it is). Each gun's shells are
// taken in its own hand (m1014rows.h's, r870rows.h's kShellHold) and in the other gun's by turns, the first of a count in its own, each kept
// from its take till it's home, dropped or put back (shellload::SetOwnHold's other), whichever hand takes it: weapon.txt "shellmix" (skin.cpp's
// g_shellMix: on without its line; "shellmix 0", each gun's own alone, as before it). Only where the gun's own hand is: the M1014's for every player
// ("shell1014 0", the pinch alone), the 870's with "shell870 1". A count starts again at shellload::Clear (a death, a swap, the other shotgun drawn:
// ammo.cpp's ForgetTube; the hands turned off), not at a pistol or a rifle drawn in between: the gun's count goes on where it was.
// Each hand on the other's shell by the shells' own frames: the two guns' shells are one mesh, 134 points, the 870's 6.69 mm further back on its bone and
// 0.18 mm higher (0.25 at most between them anywhere); OwnHold::lineUp lines a hand up on it by their bases' middles and their lines. Each keeps its own
// roll about the shell (the M1014's drawn within 15 degrees of it on the 870, not 20: below) and how far the shell goes on out of its fingers, measured
// on the gun it's put on; drawn up to the catch, as each gun's own row.
// Measured as the fits are: the skins against the meshes' own triangles both ways, the Marines' gloves and Dima's hands, the left and the right (its
// mirror about the shell's own line, with the right hand's own skin), carried and on the way from 5 cm short of the port's mouth to 2 cm up it, rolled
// within 20 degrees of the hand's own, the bolt or the action home and open; and as shellload draws them (tools/shellloadtest.cpp T18, T19).

#include "m1014rows.h"
#include "r870rows.h"
#include "shellload.h"

namespace magposes {
#include "magposes/m1014_shell_on870.h"
}  // namespace magposes

namespace shellmix {

// The 870's hand on the M1014's shell, as it is: not moved, not a joint (r870_shell.h's table, its fingers, its loose ones once the shell is out of
// them). On the M1014 1.33 mm at most, the Marines' left index finger's end, the shell into it, as on its own gun (1.34); the M1014 nowhere. Its roll
// about the shell within 5 degrees of its own as on its own gun; the shell going on out of its loose fingers at the catch, rolled anywhere it's drawn,
// either hand: 1.33 at most (the M1014's own hand 1.22).
inline constexpr shellload::OwnHold kR870HandOnM1014{&shellload::kM1014, magposes::kR870ShellHold, magposes::kR870ShellFingers, magposes::kR870ShellLoose,
                                                     {-15.0f, 21.0f}, 5.0f, 0.02f, 0.02f, 0.05f, {0.0f, 0.00018f, -0.00669f}};
// The M1014's hand on the 870's shell: its fingers as they are, the hand turned 22.5 degrees on the shell and 5.5 mm back along it, off the 870's
// trigger guard and pistol grip (m1014_shell_on870.h: lined up untouched it went 22 to 30 mm into them). On the 870 0.81 mm at most. Drawn within 15
// degrees of its own roll there, not 20 as on its own gun: rolled 20 off, the shell's rim went 1.94 mm into the Marines' left middle finger's end as it
// slid on out of the fingers at the catch; within 15, 1.31 at most. Its fingers stay as they hold the shell till it's 3.5 cm on out of them, as on its own.
inline constexpr shellload::OwnHold kM1014HandOn870{&r870rows::kShells, magposes::kM1014ShellOn870Hold, magposes::kM1014ShellFingers, magposes::kM1014ShellFingers,
                                                    {-31.0f, 31.0f}, 15.0f, 0.02f, 0.035f, 0.05f, {0.0f, -0.00018f, 0.00669f}};

}  // namespace shellmix
