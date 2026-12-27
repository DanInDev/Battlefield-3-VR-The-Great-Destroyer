#pragma once
// TANK CONTROLS in VR SETTINGS (docs/research/tank-cabin.md): what drives the tank while the player sits back in its inside. The thumbsticks always do; with
// MOTION (EXPERIMENTAL) the two sticks his hands hold do as well, tilted by the hands themselves: the left one drives, the right one turns the turret. The row
// is kept with the panel's others (vrkeep.h) and counts at once: vrmenu.cpp says it here, cabinrun.cpp asks once a frame. Any thread. The words
// themselves: vrpanel.h. Offline tests: vrmenutest, vrmenuruntest.

#include <atomic>

namespace tankcontrols {

inline std::atomic<bool> g_motion{false};  // false: THUMBSTICKS, how the mod comes
inline bool Motion() { return g_motion.load(std::memory_order_relaxed); }

}  // namespace tankcontrols
