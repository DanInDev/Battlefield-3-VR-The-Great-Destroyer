#pragma once
// The targeting pod's stick (Going Hunting): the camera turns as fast as the stick asks, at every step of its zoom. The arithmetic alone, nothing of the game's:
// fullcamrun.cpp asks it (weapon.txt "podpace", on without a line; 0: podscreen.h's table by itself), tools/fullcamtest.cpp checks it against models of the pod.
// docs/research/full-camera.md, "The pod's stick".
//
// What the game makes of the pad's right stick there (vehicles/f18_sp03/f16_sp_ride in its files; the runs of 2026-12-21 and 2026-12-23): 0.30 of the throw is taken
// off its middle, the seat's own curve makes the rest small (kCurve: nothing to 0.15 of it, then steep), and the close view holds that down to 0.08 of it. It
// pushes a heavy body: half a second to its speed, a tenth to its stand. The speed goes with the curve's value, some 1250 degrees a second for each whole of it, up to 7;
// more comes only with the stick nearly at its edge (10 at the most).
//
// So in the 24 degree view every speed from nothing to 7 lies between 0.405 and 0.43 of the pad's throw: a table read there asks 2.4 and gets 7.2, and a hair less gets nothing. The
// way out is to look what the camera does: Step gives the pad the table's value for the speed asked, a little more while the pod is slower than that, a little less while it
// is faster, and learns where the pod's own middle ends (learnt), once for the whole flight.

#include <algorithm>
#include <cmath>

namespace podpace {

constexpr float kMiddle = 0.30f;  // of the pad's throw: taken off by the game
constexpr float kCurve[][2] = {{0.15f, 0.0f}, {0.25f, 0.015f}, {0.75f, 0.03f}, {0.875f, 0.066f}, {0.95f, 0.1f}};
constexpr int kCurvePoints = 5;
constexpr float kClose = 0.08f;       // the close view's share
constexpr float kPerCurve = 1250.0f;  // degrees a second for a whole of the curve ...
constexpr float kFree = 7.1f;         // ... up to this speed
constexpr float kPast = 30.0f;        // ... and for a whole of it past that
constexpr float kFastest = 10.0f;

// The pad's value (0 to 1) at which the pod comes to that speed, by the table.
inline float PadFor(float rate, bool close) {
    if (!(rate > 0.0f))
        return 0.0f;
    const float whole = rate <= kFree ? rate / kPerCurve : kFree / kPerCurve + (rate - kFree) / kPast, y = close ? whole / kClose : whole;
    float x = 1.0f;
    for (int i = 1; i < kCurvePoints; ++i)
        if (y <= kCurve[i][1]) {
            x = kCurve[i - 1][0] + (kCurve[i][0] - kCurve[i - 1][0]) * (y - kCurve[i - 1][1]) / (kCurve[i][1] - kCurve[i - 1][1]);
            break;
        }
    return kMiddle + (1.0f - kMiddle) * x;
}
// How much faster it comes to be for a whole of the pad's throw, just past its middle.
inline float Steep(bool close) { return kPerCurve * kCurve[1][1] / (kCurve[1][0] - kCurve[0][0]) / (1.0f - kMiddle) * (close ? kClose : 1.0f); }

struct Tune {
    float lead = 0.5f;    // of what is missing of the speed: asked on top at once
    float learn = 0.6f;   // seconds the middle's end is learnt over
    float kick = 0.25f;   // seconds of the speed: asked on top as he begins to push, for the pod's weight ...
    float over = 0.1f;    // ... going out over this
};
constexpr float kLearntMost = 0.012f;  // of the pad's throw, either way
constexpr float kFindIt = 0.012f;      // ... a second, while the pod doesn't move at all
constexpr float kAtStop = 1.2f;        // seconds without a move: it stands at the end of its turn, nothing to learn

struct Loop {
    float learnt[2] = {}, good[2] = {};  // the pod's own middle against the table's, now and as it last was right
    float smooth[2] = {}, still[2] = {};
    float way[2] = {};                   // the push's way: -1, 0, 1
};

// asked: degrees a second to the right and up. turned: what the camera does (null: not known now, then by the table and what was learnt). out: the pad's value on
// each axis, -1 to 1. A picture's step.
inline void Step(Loop& l, const Tune& t, const float asked[2], const float* turned, bool close, float seconds, float out[2]) {
    const float dt = std::clamp(seconds, 0.0f, 0.1f);
    for (int i = 0; i < 2; ++i) {
        out[i] = 0.0f;
        const float a = std::fabs(asked[i]), way = asked[i] > 0.0f ? 1.0f : -1.0f;
        if (!(a >= 0.01f) || !std::isfinite(a)) {
            l.smooth[i] = l.still[i] = l.way[i] = 0.0f;
            continue;
        }
        if (way != l.way[i])
            l.smooth[i] = l.still[i] = 0.0f, l.way[i] = way;
        l.smooth[i] += (1.0f - std::exp(-dt / std::max(t.over, 1e-3f))) * (a - l.smooth[i]);
        float want = a + t.kick / std::max(t.over, 1e-3f) * std::max(0.0f, a - l.smooth[i]);
        if (turned && std::isfinite(turned[i])) {
            const float goes = turned[i] * way, missing = a - goes;
            want += t.lead * missing;
            if (goes < 0.05f * a) {
                l.still[i] += dt;
                if (l.still[i] < kAtStop)
                    l.learnt[i] += kFindIt * dt;
                else
                    l.learnt[i] = l.good[i];
            } else {
                l.still[i] = 0.0f;
                if (a < 0.95f * kFree) {
                    l.learnt[i] += missing / Steep(close) * dt / std::max(t.learn, 0.05f);
                    if (std::fabs(missing) < 0.25f * a)
                        l.good[i] = l.learnt[i];
                }
            }
            l.learnt[i] = std::clamp(l.learnt[i], -kLearntMost, kLearntMost);
        }
        if (want > 0.0f)
            out[i] = way * std::clamp(PadFor(std::min(want, kFastest), close) + l.learnt[i], 0.0f, 1.0f);
    }
}

// How fast the camera turns, from where it has come to: over the last kOver seconds.
struct Turned {
    static constexpr int kKeep = 16;
    static constexpr double kOver = 0.07;
    double at[kKeep] = {};
    float sum[kKeep][2] = {};
    int count = 0;  // (ever; the newest at (count - 1) % kKeep)
    void Note(double now, float right, float up) {
        if (count && now <= at[(count - 1) % kKeep])
            return;
        if (count && now - at[(count - 1) % kKeep] > 0.25)
            count = 0;
        at[count % kKeep] = now, sum[count % kKeep][0] = right, sum[count % kKeep][1] = up;
        ++count;
    }
    bool Rate(double now, float out[2]) const {  // degrees a second; false: nothing new for a while, or too little to tell
        if (count < 3 || now - at[(count - 1) % kKeep] > 0.1)
            return false;
        const int newest = (count - 1) % kKeep;
        int oldest = newest;
        for (int k = 1; k < std::min(count, kKeep); ++k) {
            oldest = (count - 1 - k) % kKeep;
            if (at[newest] - at[oldest] >= kOver)
                break;
        }
        const double over = at[newest] - at[oldest];
        if (!(over > 0.02))
            return false;
        for (int i = 0; i < 2; ++i)
            out[i] = static_cast<float>((sum[newest][i] - sum[oldest][i]) / over);
        return true;
    }
};

}  // namespace podpace
