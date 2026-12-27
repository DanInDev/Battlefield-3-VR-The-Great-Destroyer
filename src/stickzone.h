#pragma once
// The sticks' straight ways, two wishes of a player's (2026-12-26): "add a dead zone of a few degrees to the analog sticks for forward and backward movement. Right now, I have to
// aim perfectly straight ahead", and "when I try to crouch or go prone, I often end up spinning around because the stick is too sensitive".
// The left stick (the walk): a push within kStraight degrees of straight ahead or straight back is exactly that. From there the angle is spread evenly over the rest up to the side,
// so nothing jumps, sideways stays sideways, and how far the stick is pushed stays.
// The right stick on foot (the turn): a push as near straight down or up as the stance takes it (Upright, asked by stance.h: the crouch, lying down, standing up) turns nothing. Beside
// it the turn comes in evenly, and from kTurns on it's the stick's whole sideways part, as ever.
// weapon.txt "stickzone 0": both as before it (on with no line). Pure but for that switch: tools/inputrulestest.cpp 27, tools/stancetest.cpp.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>

namespace stickzone {

constexpr float kStraight = 10.0f;     // degrees to each side of straight ahead and straight back
constexpr float kUpright = 0.5f;       // |x| under this much of |y|: straight down or up (26.6 degrees to each side)
constexpr float kUprightBefore = 0.35f;  // ... and with "stickzone 0" (19.3 degrees)
constexpr float kTurns = 1.2f;         // |x| from this much of |y| on: the turn whole (50 degrees off straight down or up)

inline std::atomic<bool> g_on{true};
inline bool On() { return g_on.load(std::memory_order_relaxed); }

struct Push {
    float x = 0.0f, y = 0.0f;
};
// The left stick as the walk takes it. Not a number: as it came (inputrules::GameMove leaves such a stick alone).
inline Push Walk(float x, float y) {
    const float length = std::sqrt(x * x + y * y);
    if (!On() || !std::isfinite(length) || y == 0.0f)
        return {x, y};
    constexpr float kDegrees = 57.2957795f;
    const float off = std::atan2(std::fabs(x), std::fabs(y)) * kDegrees;  // 0 straight, 90 to the side
    const float now = off <= kStraight ? 0.0f : (off - kStraight) * 90.0f / (90.0f - kStraight) / kDegrees;
    return {std::copysign(length * std::sin(now), x), std::copysign(length * std::cos(now), y)};
}

// The right stick pushed straight enough down or up for the stance.
inline bool Upright(float x, float y) {
    return std::fabs(x) < (On() ? kUpright : kUprightBefore) * std::fabs(y);
}

// The right stick's sideways part as the turn takes it, on foot.
inline float Turn(float x, float y) {
    const float side = std::fabs(x), up = std::fabs(y);
    if (!On() || !(side < kTurns * up))
        return x;
    return x * std::max(0.0f, (side - kUpright * up) / ((kTurns - kUpright) * up));
}

// weapon.txt's word: its last line counts (one commented out isn't it); no line: on. True: it's new or changed.
inline bool ReadWord(const char* text) {
    bool on = true;
    for (const char* line = text; line && *line;) {
        while (*line == ' ' || *line == '\t')
            ++line;
        if (std::strncmp(line, "stickzone", 9) == 0 && (line[9] == ' ' || line[9] == '\t')) {
            const char* at = line + 9;
            while (*at == ' ' || *at == '\t')
                ++at;
            on = *at != '0';
        }
        const char* const end = std::strchr(line, '\n');
        line = end ? end + 1 : nullptr;
    }
    static bool s_said = false;
    const bool changed = g_on.exchange(on, std::memory_order_relaxed) != on || !s_said;
    s_said = true;
    return changed;
}

}  // namespace stickzone
