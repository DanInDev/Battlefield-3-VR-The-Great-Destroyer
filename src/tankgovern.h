#pragma once

// The tank's turret held to its most (src/tankseat.h, TurretStick). Pure: no game calls (tools/tankseattest.cpp).
//
// What it's for: the right stick asks for degrees a second, and the table (tankseat.h, kTurretPad) says what the pad's stick must be for them. With another
// player's own settings the game may turn the turret faster than the table says; then less is asked of it, by the share, so that a full push is still the
// most ("tankturn"). It is a finesse, never a brake: on 2026-12-22 one wrong measure (the thermal picture, a jolt) cut the share to 3 percent, below the
// pad's dead zone, and as it learned only while the turret turned there was no way back: the turret was dead for a minute. So:
//   - a cut only from three measures in a row, all well over what's asked and over the most there is, and all alike, the push steady all the while, and never under a half; two and a
//     half times what's asked and more is no turret but a jolt or a camera gone elsewhere, and never counts (in the zoom, of what the same push asks without
//     it: were the game not to slow the turret there, it would turn 2.65 times what's wanted, and just that has to be cut; the half is of the zoom's share then);
//   - a cut must prove itself: turning less than nine tenths of what's asked (what a turret with its half a second to speed up would do by now) for a tenth
//     of a second, the turret has it all back at once. So does any time its turning can't be read, and the stick let go before the cut was seen to hold.
// A turret at its stop, a tank tipped, hit or stuck, a pause, a long frame: all of them turn less than asked, and that only ever gives back.

#include <cmath>

namespace tankgovern {

constexpr float kLeast = 0.5f;
constexpr float kOver = 1.2f;     // times what's asked: more is a turret faster than the table
constexpr float kOverMost = 1.1f; // times the most: under it no push has turned the turret too fast. (Pushed aslant the game turns it by the stick's larger side,
                                  // 48 a second where 37 was asked, 2026-12-23: that is no other player's faster turret)
constexpr float kJolt = 2.5f;     // times: more is no turret's
constexpr float kAlike = 0.12f;   // the three measures' most apart, of their mean
constexpr float kFrom = 0.5f;     // of the most: a smaller push measures nothing
constexpr float kSteady = 0.35f;  // seconds a push has been steady before a measure counts
constexpr int kInARow = 3;
constexpr float kUnder = 0.9f;    // of what it would turn by now: less gives the share back
constexpr float kLow = 0.1f;      // seconds of it
constexpr float kSpeedUp = 0.3f;  // the turret's own (its time constant, a little longer than the measured one)
constexpr float kSeen = 0.15f;    // seconds till what's read shows a push begun (its window and the camera's lateness)
constexpr float kHolds = 0.5f;    // seconds a cut is seen to hold (within a tenth) before it outlasts a push
constexpr float kTold = 2.0f;     // degrees a second: a slower turning says nothing
constexpr float kBack = 0.03f;    // seconds, the share's way back to 1

enum class Said : int { kNothing = 0, kCut, kBackFull };

struct Governor {
    float share = 1.0f;
    float was = 0.0f, steady = 0.0f;
    double measured = -1.0;  // the last measure's time
    float row[kInARow] = {};
    int rows = 0;
    float would = 0.0f;  // what the turret would turn by now, along the push
    int way = 0;
    float low = 0.0f, since = 0.0f, holds = 0.0f;
    bool back = false, proven = false;
    Said said = Said::kNothing;  // this step's, with what was seen
    float saw = 0.0f, asked = 0.0f;
};
// The stick let go: a share seen to hold stays, any other is 1 again; what it was measuring is over.
inline void Rest(Governor& g) {
    if (!g.proven || g.back)
        g.share = 1.0f, g.proven = g.back = false;
    g.was = g.steady = g.would = g.low = g.since = g.holds = 0.0f;
    g.rows = g.way = 0;
    g.said = Said::kNothing;
}
// asked: this way's rate asked for; most: the most asked for at all; seen: the turret's own in its hull (degrees a second), measured at seenAt (seconds; the
// same number till the next measure); known: it could be read. zoom: what of the turning is wanted in the zoom (1 without).
inline void Step(Governor& g, float asked, float most, float seen, double seenAt, bool known, float dt, float zoom = 1.0f) {
    g.said = Said::kNothing;
    if (!std::isfinite(asked) || !(most > 0.0f))
        return;
    known = known && std::isfinite(seen);
    if (!(zoom > 0.0f && zoom < 1.0f))
        zoom = 1.0f;
    const int way = asked > 0.0f ? 1 : asked < 0.0f ? -1 : 0;
    const float along = known ? seen * static_cast<float>(way) : 0.0f, want = std::fabs(asked) * zoom;
    if (way != g.way) {  // (still turning the other way: it has to come round first)
        g.way = way;
        g.would = along < -want ? -want : along < 0.0f ? along : 0.0f;
        g.low = g.since = 0.0f;
    }
    g.since += dt;
    if (g.since > kSeen || want < g.would)
        g.would = want < g.would ? want : g.would + (want - g.would) * (1.0f - std::exp(-dt / kSpeedUp));

    if (g.share < 1.0f) {
        const bool under = !known || (g.would > kTold && along < kUnder * g.would);
        g.low = under && way ? g.low + dt : 0.0f;
        if (g.low >= kLow && !g.back) {
            g.back = true;
            g.said = Said::kBackFull;
            g.saw = along, g.asked = want;
        }
        g.holds = !under && known && g.would > kTold && std::fabs(along - want) < 0.1f * want ? g.holds + dt : 0.0f;
        g.proven = g.proven || g.holds >= kHolds;
        if (g.back) {
            g.proven = false;
            g.rows = 0, g.steady = 0.0f;
            g.share += (1.0f - g.share) * (1.0f - std::exp(-dt / kBack));
            if (g.share > 0.97f)
                g.share = 1.0f, g.back = false, g.low = 0.0f;
            return;
        }
    }

    if (std::fabs(asked - g.was) > 0.1f * most || std::fabs(asked) < kFrom * most || !known) {
        g.was = asked;
        g.steady = 0.0f;
        g.rows = 0;
        return;
    }
    g.steady += dt;
    if (g.steady < kSteady || seenAt == g.measured)
        return;
    g.measured = seenAt;
    if (!(along > kOver * want) || !(along > kOverMost * most * zoom) || along * zoom > kJolt * want) {
        g.rows = 0;
        return;
    }
    g.row[g.rows++] = along;
    if (g.rows < kInARow)
        return;
    float sum = 0.0f, lo = g.row[0], hi = g.row[0];
    for (float v : g.row)
        sum += v, lo = v < lo ? v : lo, hi = v > hi ? v : hi;
    const float mean = sum / kInARow;
    if (hi - lo > kAlike * mean) {  // (not alike: a jolt, or still changing; the last two may begin another three)
        for (int i = 1; i < kInARow; ++i)
            g.row[i - 1] = g.row[i];
        g.rows = kInARow - 1;
        return;
    }
    g.rows = 0;
    const float to = g.share * want / mean, share = to < kLeast * zoom ? kLeast * zoom : to;
    if (share < g.share) {
        g.share = share;
        g.steady = g.holds = 0.0f;  // (the next measure once this cut can be seen)
        g.proven = false;
        g.said = Said::kCut;
        g.saw = mean, g.asked = want;
    }
}

}  // namespace tankgovern
