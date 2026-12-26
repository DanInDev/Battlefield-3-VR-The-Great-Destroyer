#pragma once
// The box on the monitor when VR isn't there (weapon.txt "novrbox 1", playerfix.h; its window: novrbox.cpp): what is wrong in a line, and the one thing to
// do. A player whose headset wasn't connected, or whose PC had no VR runtime for the game, got a flat game and nothing else; the reason was in the log.
// Shown kStartMs after the mod's first try with no session yet (SteamVR takes a while to start), kLostMs after a link was lost. Gone at once when VR is
// there, with a click, or by itself after kShowMs; a cause shown once isn't shown again till it changes or VR has been there in between. One sound with it.
// Pure: tools/playerfixtest.cpp checks it.

#include <cstdint>
#include <string>

#include "xrcheck.h"

namespace novr {

// kSession: the runtime and the headset there, the session refused (or a call before it); kOldLevel: the game's Direct3D feature level too low for the runtime.
enum class Cause { kNone, kRuntime, kNotReady, kNoHeadset, kSession, kWrongCard, kOldLevel, kNotD3d11, kLost };

constexpr uint64_t kStartMs = 20000, kLostMs = 4000, kSettleMs = 5000, kShowMs = 60000;

struct State {
    uint64_t since = 0;         // this stretch without VR began (0: VR is there, or never asked)
    Cause cause = Cause::kNone;
    uint64_t causeAt = 0;
    Cause shown = Cause::kNone;  // the cause last shown this stretch
    bool up = false;
    uint64_t upAt = 0;
};
enum class Do { kNothing, kShow, kHide };

inline Do Step(State& s, bool on, bool vr, Cause cause, bool closed, uint64_t now) {
    if (!on || vr) {
        const bool up = s.up;
        s = State{};
        return up ? Do::kHide : Do::kNothing;
    }
    if (!s.since)
        s.since = now ? now : 1;
    if (cause != s.cause) {
        s.cause = cause;
        s.causeAt = now;
    }
    if (s.up && (closed || now - s.upAt >= kShowMs)) {
        s.up = false;
        return Do::kHide;
    }
    if (cause == Cause::kNone || cause == s.shown)
        return Do::kNothing;
    const bool lost = cause == Cause::kLost;
    // (Another cause than the one it began with, SteamVR starting and then seeing no headset: only once it has stood a while.)
    if (now - s.since < (lost ? kLostMs : kStartMs) || now - s.causeAt < (lost ? 0 : kSettleMs))
        return Do::kNothing;
    s.shown = cause;
    s.up = true;
    s.upAt = now;
    return Do::kShow;
}

struct Words {
    std::string title, what, todo, foot;
};
// kind: whose VR program the game uses (xrcheck.h). todo: xrcheck's own finding for a runtime that can't work ("" when it has none); what: its reason.
// comesBack: the mod tries again by itself.
inline Words Text(Cause cause, xrcheck::Runtime kind, bool comesBack, const std::string& what, const std::string& todo) {
    using xrcheck::Runtime;
    const bool vdxr = kind == Runtime::kVdxr, steam = kind == Runtime::kSteamVr, meta = kind == Runtime::kMeta;
    const std::string program = vdxr ? "Virtual Desktop" : steam ? "SteamVR" : meta ? "The Quest's PC app" : "This PC's VR program";
    const auto sentence = [](std::string s) {
        if (s[0] >= 'a' && s[0] <= 'z')
            s[0] = static_cast<char>(s[0] - 32);
        return s + ".";
    };
    Words w;
    w.title = "Battlefield 3 VR: no headset";
    switch (cause) {
    case Cause::kNoHeadset:
        w.what = vdxr ? "Virtual Desktop is running on this PC, but no headset is connected to it." : program + (steam ? " is running, but it sees no headset." : " sees no headset.");
        w.todo = vdxr    ? "On the headset, open Virtual Desktop and connect it to this PC."
                 : steam ? "Turn the headset on and connect it to this PC, so that SteamVR shows it (a Quest: with Steam Link or Virtual Desktop)."
                 : meta  ? "Turn the headset on and connect it to this PC with Link or Air Link."
                         : "Turn the headset on and connect it to this PC, so that its own program shows it.";
        break;
    case Cause::kNotReady:
        w.what = program + (vdxr ? " isn't ready on this PC." : " isn't ready.");
        w.todo = vdxr    ? "Start the Virtual Desktop Streamer on this PC, then connect Virtual Desktop on the headset to it."
                 : steam ? "Start SteamVR and connect the headset."
                 : meta  ? "Start the Quest's PC app and connect the headset with Link or Air Link."
                         : "Start the headset's own program on this PC and connect the headset.";
        break;
    case Cause::kRuntime:
        w.title = "Battlefield 3 VR: VR can't start";
        w.what = !what.empty() ? sentence(what) : vdxr ? "Virtual Desktop's VR part for this game wouldn't start." : "No VR program for this game would start on this PC.";
        w.todo = !todo.empty() ? sentence(todo)
                 : vdxr        ? "Start the Virtual Desktop Streamer on this PC, connect the headset to it, then start the game again."
                               : "Install SteamVR from Steam (free), start it once, then start the game again.";
        break;
    case Cause::kSession:
        w.title = "Battlefield 3 VR: VR can't start";
        w.what = program + " sees the headset, but wouldn't start VR for this game.";
        w.todo = vdxr    ? "Close Virtual Desktop on the headset and connect it to this PC again."
                 : steam ? "Close SteamVR and start it again with the headset connected."
                         : "Close the headset's own program on this PC and start it again with the headset connected.";
        break;
    case Cause::kWrongCard:
        w.title = "Battlefield 3 VR: VR can't start";
        w.what = "The game runs on another graphics card than the headset.";
        w.todo = "In Windows' settings, System, Display, Graphics: add bf3.exe, choose the graphics card the headset uses, then start the game again.";
        break;
    case Cause::kOldLevel:
        w.title = "Battlefield 3 VR: VR can't start";
        w.what = "The game's picture is made with an older Direct3D level than the headset's program takes.";
        w.todo = "Update the graphics card's driver, then start the game again.";
        break;
    case Cause::kNotD3d11:
        w.title = "Battlefield 3 VR: VR can't start";
        w.what = "The game's picture isn't made with Direct3D 11.";
        w.todo = "Take other programs that change the game's graphics out of its folder, then start the game again.";
        break;
    case Cause::kLost:
        w.title = "Battlefield 3 VR: the headset's link was lost";
        w.what = steam ? "SteamVR closed, or lost the headset." : program + " lost the headset.";
        w.todo = !comesBack ? "Connect the headset, then start the game again: it goes on from the last checkpoint."
                 : vdxr     ? "Connect Virtual Desktop on the headset to this PC again."
                 : steam    ? "Start SteamVR again if it closed, and connect the headset."
                            : "Connect the headset to this PC again.";
        break;
    case Cause::kNone:
        break;
    }
    if (cause == Cause::kWrongCard || cause == Cause::kOldLevel || cause == Cause::kNotD3d11 || !comesBack)
        w.foot = "Click to close.";
    else
        w.foot = "VR starts by itself as soon as the headset is there. Click to close.";
    return w;
}

}  // namespace novr
