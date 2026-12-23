// When the launch report says the controllers won't vibrate (#17): only when the runtime refuses a pulse. It was said when the runtime named nothing the
// buzz was bound to, and SteamVR never names a source for an output: the owner was told so on 2026-12-04 with every pulse taken and, made longer, felt.
// Pure, tested by tools/buzzreporttest.cpp; used by input.cpp SendBuzz.

#pragma once

#include <openxr/openxr.h>

namespace buzzreport {

// A pulse's result means the controllers won't vibrate: an error of the call itself. Not a success of any kind (a session not focused is one: nobody has
// the headset on), nor the session or the runtime going away, which ends far more than the buzz and is said elsewhere.
constexpr bool WontBuzz(XrResult result) {
    return result < 0 && result != XR_ERROR_SESSION_LOST && result != XR_ERROR_INSTANCE_LOST && result != XR_ERROR_SESSION_NOT_RUNNING;
}

// The line, with one %s: the error's name.
constexpr const char* Words(bool vdxr) {
    return vdxr ? "the controllers won't vibrate (no buzz on a shot, at a holster or a reload): Virtual Desktop's runtime (VDXR) refused a pulse (%s). "
                  "Send this log; Start BF3 VR.bat (SteamVR) is the way meanwhile"
                : "the controllers won't vibrate (no buzz on a shot, at a holster or a reload): the VR runtime refused a pulse (%s). In SteamVR's settings, "
                  "Controllers, Manage Controller Bindings: pick this game and choose its default binding (this mod's own), then start the game again";
}

}  // namespace buzzreport
