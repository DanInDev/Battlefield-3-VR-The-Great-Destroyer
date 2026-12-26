#pragma once
// Night Shift's M40A5 with its bolt and its magazine worked by hand (weapon.txt "bolt40 0/1", on without its line: kOnByDefault; seen in the game on
// 2026-12-23). With the word off nothing here is asked: the rifle lies in the hands as m40a5rows.h has it, its bolt and its reload the game's own.
//
// The bolt: after a shot nothing fires till it's been worked. Its handle, on the gun's right, turned up, drawn back to its stop (the empty case out of the
// port there), pushed home (the next round goes in), turned down; by either hand, taken by the grip near its knob; let go of anywhere it stays. turnbolt.h is
// the bolt, handbolt.h the hand on it, boltplay.h its chamber by the game's count of rounds, boltrun.h what's heard, felt and thrown (hands.cpp). The game's
// own cycle after each shot is switched off for the player's own rifle alone (boltmode.h), so it moves nothing, plays nothing and lets go of no zoom.
//
// Its numbers are from the game's own files: its mesh and its own clips (its bolt after a shot, its reload with rounds left, its empty reload), decoded at 60
// frames a second. On the gun's frame bone: x to its left, y up, z to the muzzle, metres. docs/research/m40a5-bolt.md; tools/bolt40test.cpp.

#include <atomic>
#include <cstdio>

#include "handmag.h"
#include "handpose.h"
#include "m40a5rows.h"
#include "turnbolt.h"
#include "weaponwords.h"

namespace magposes {
#include "magposes/m40a5.h"
#include "magposes/m40a5_bolt_right.h"
#include "magposes/m40a5_bolt_right_turned.h"
#include "magposes/m40a5_bolt_left.h"
#include "magposes/m40a5_bolt_left_under.h"
}  // namespace magposes

namespace bolt40 {

inline constexpr bool kOnByDefault = true;

// ---- Its bolt ----
// The bolt turns about its own body's line (its bone's x, and the middle of its round body: 2.4 mm under the bore's) by 75 degrees and is drawn 83.1 mm, in the
// game's own cycle. The case goes at the stop, less what a hand may leave of it; the next round rises in front of it there.
inline constexpr float kLine[2] = {-0.000625415f, 0.0403f}, kKnob[3] = {-0.046f, 0.006f, 0.411f}, kRest[3] = {-0.000625415f, -0.0365671f, 0.0335933f};
inline constexpr float kLiftDegrees = 75.0f, kTravel = 0.0831f, kOutAt = 0.076f, kFeedAt = 0.078f, kReach = 0.12f;
inline constexpr float kGameCycle = 1.1f + 0.35f;  // s: the game's own after a shot (its BoltActionTime, and its start after the shot), where it isn't off
inline constexpr turnbolt::Gun kBolt{{kLine[0], kLine[1]}, {kKnob[0], kKnob[1], kKnob[2]}, kLiftDegrees * 3.14159265f / 180.0f, kTravel, kOutAt, kOutAt, kFeedAt,
                                     kReach, kGameCycle};
static_assert(kOutAt < kFeedAt && kFeedAt < kTravel - 0.003f, "a case is out before the next round rises, and that before the bolt's stop");

// ---- Its magazine ----
// A steel box of ten, its front hooked in first and rocked home (both its reloads: tipped 27 to 33 degrees). Its catch lets it drop by the player's magazine
// button, as the M416's does.
inline constexpr float kBoxMin[3] = {-0.0107f, -0.1136f, 0.0641f}, kBoxMax[3] = {0.0105f, -0.0690f, 0.1521f};  // in its own bone's space
inline constexpr float kMouth = -0.016f;  // the stock's underside at the well
inline constexpr handmag::Gun kMag{.top = {0.0f, 0.001f, 0.484f}, .grab = {0.0f, -0.029f, 0.487f}, .paddle = {0.0f, -0.018f, 0.435f}, .hook = {0.0f, 0.001f, 0.522f},
                                   .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]}, .leverTravel = kTravel, .rockIn = 31.0f * 3.14159265f / 180.0f,
                                   .handOffset = {0.0f, 0.0f, 0.0f}, .hold = magposes::kM40a5Hold, .fingers = magposes::kM40a5Fingers, .button = true, .noKnock = true,
                                   .back = {{0.000f, 0.446f}, {-0.021f, 0.443f}, {-0.042f, 0.4435f}}, .leverHold = magposes::kM40a5BoltLeftHold,
                                   .leverFingers = magposes::kM40a5BoltLeftFingers, .leverUnderHold = magposes::kM40a5BoltLeftUnderHold,
                                   .leverUnderFingers = magposes::kM40a5BoltLeftUnderFingers, .leverNotchAxis = {kLine[0], kLine[1]},
                                   .rightLever = {{magposes::kM40a5BoltRightHold, magposes::kM40a5BoltRightFingers}, {}}, .bolt = &kBolt,
                                   .boltTurned = {magposes::kM40a5BoltLeftTurned, magposes::kM40a5BoltRightTurned, magposes::kM40a5BoltLeftUnderTurned}};
static_assert(kMag.button && kMag.noKnock && !kMag.boltCatch && kMag.kickLever == 0.0f, "the M40A5: its magazine drops by the button, its bolt stays where the hand leaves it");

// ---- The word ----
// "bolt40 1" by hand; "bolt40 1 0" by hand with the game's own cycle left running unseen (boltmode.h's switch not thrown: to tell the two apart in a test).
struct Words {
    bool on = kOnByDefault, quiet = true;
    bool Take(const char* line) {
        const char* at = weaponwords::WordAt(line, "bolt40");
        if (!at)
            return false;
        int n = 1, q = 1;
        std::sscanf(at + 6, "%d %d", &n, &q);
        on = n != 0, quiet = q != 0;
        return true;
    }
    template <typename Say>
    void Apply(Say say) const;
};
inline std::atomic<bool> g_on{kOnByDefault}, g_quiet{true};
inline bool On() { return g_on.load(std::memory_order_relaxed); }
inline bool Quiet() { return On() && g_quiet.load(std::memory_order_relaxed); }  // the game's own cycle to be off
template <typename Say>
void Words::Apply(Say say) const {
    const bool was = g_on.exchange(on, std::memory_order_relaxed), wasQuiet = g_quiet.exchange(quiet, std::memory_order_relaxed);
    if (was == on && (!on || wasQuiet == quiet))
        return;
    say(!on      ? "Held bolt: the M40A5's bolt and its reload the game's own (weapon.txt bolt40 0)"
        : quiet ? "Held bolt: the M40A5's bolt and its magazine worked by hand (weapon.txt bolt40 1, or no line: the default): after a shot its handle up, back, home and down; the game's own cycle off"
                : "Held bolt: the M40A5's bolt and its magazine worked by hand (weapon.txt bolt40 1 0): the game's own cycle left running, unseen (a test)");
}

}  // namespace bolt40
