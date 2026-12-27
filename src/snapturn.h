#pragma once
// SNAP turning: the right stick pushed to a side turns the view at once by one step, once a push (VR SETTINGS, TURN: SNAP 30 or SNAP 45; off by default, the
// smooth turn as it always was). Pure: tools/vrmenutest.cpp; input.cpp's TakeTurn runs it.

#include <cmath>

namespace snapturn {

constexpr float kPush = 0.65f, kBack = 0.4f;
struct State {
    bool pushed = false;
};
// x: the stick, right positive. The turn to make now, in degrees, right positive (0: none).
inline float Step(State& s, float x, float degrees) {
    if (!std::isfinite(x) || std::fabs(x) < kBack) {
        s.pushed = false;
        return 0.0f;
    }
    if (s.pushed || std::fabs(x) < kPush)
        return 0.0f;
    s.pushed = true;
    return x > 0.0f ? degrees : -degrees;
}

}  // namespace snapturn
