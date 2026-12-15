#pragma once

// A held sidearm cupped by the off hand (#90, the owner 2026-12-06 and 2026-12-14: "the second hand on the pistol doesn't take hold"; it must work
// properly two-handed, as BF4-VR's Rex and the campaign's M9). A pistol has no handguard: the rifle's support rule (hands.cpp Support: the palm
// within kGuardReach of the handguard's line and the hands more than kHandsTogether apart) refuses every cup, where the hands touch. The cup's
// rule instead: the off hand's grip squeezed (fresh: a squeeze begun elsewhere never cups), its wrist within kReach of the gun hand's, nothing in
// it (a magazine, the slide); only the grip let go lets go. Steering: with the hands this close their line is no line, so the gun hand points
// the gun and the cupping glove rides on it; the kick sees two hands (recoil.h's blend: a smaller, steadier kick, as a real two-handed hold).
// Header only, no game calls: tools/pistolcuptest.cpp runs it.

namespace pistolcup {

inline constexpr float kReach = 0.16f;     // the wrists within this take the cup (controllers touching: 8-12 cm wrist to wrist)
inline constexpr float kTake = 0.6f;       // the grip's squeeze to take hold (as the handguard's)
inline constexpr float kLetGo = 0.4f;      // ... and below which it lets go

struct In {
    bool sidearm = false;    // the gun in the other hand is a sidearm (the kit's slot 1)
    float squeeze = 0.0f;    // the off hand's grip, 0-1
    bool fresh = false;      // the squeeze began with the hand free (it fell under kLetGo since the last hold or use)
    bool carrying = false;   // the off hand holds something (a magazine, the slide, a prompt's use)
    float wrists = 1.0f;     // metres between the two wrists
};

enum class Step { kNone, kTake, kKeep, kLetGo };

// This frame's step for a hand that is (cupping) or isn't on the pistol.
inline Step Next(bool cupping, const In& in) {
    if (cupping)
        return !in.sidearm || in.squeeze < kLetGo ? Step::kLetGo : Step::kKeep;
    if (in.sidearm && in.fresh && !in.carrying && in.squeeze > kTake && in.wrists < kReach)
        return Step::kTake;
    return Step::kNone;
}

}  // namespace pistolcup
