#pragma once
// Others' VR poses kept through the game's animation (issue #66, remotepose.cpp): the bones bfvr-sync tagged (scale 1.0001) are
// put back after the animation's copy into the local pose, so simulation frames draw them too. Together mode only.

namespace remotepose {

void OnFrame();          // installs once, then a log line a second while it works
void SetOn(bool on);     // weapon.txt "remotepose 0|1" (default on): the A/B switch for the bench
void SetWho(bool on);    // weapon.txt "posewho 1": research (#24), every pose the animation copies, listed once a second

}
