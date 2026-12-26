#pragma once
// The VIGNETTE (VR SETTINGS; off by default): the edge of the view darkens while the player walks or turns by the stick, and is gone as he stands. A layer of
// the headset's own over each eye, never a pass of the game's. Pure: tools/vrmenutest.cpp; vrmenu.cpp shows it.

#include <algorithm>
#include <cmath>

namespace vignette {

constexpr int kSteps = 12;                        // the drawn steps from none to whole (none is no layer at all)
constexpr float kIn = 0.18f, kOut = 0.30f;        // seconds from none to whole, and back
struct Rings {
    float inner, outer;  // degrees from straight ahead: clear inside the one, dark past the other
    float dark;          // 0 to 1, how dark it gets there
};
constexpr Rings kRings[3] = {{90.0f, 90.0f, 0.0f}, {34.0f, 52.0f, 0.85f}, {22.0f, 38.0f, 1.0f}};  // off, soft, strong

// How much the player is moved without moving himself: the stick that walks him, the smooth turn (a snap is over before an eye sees it). 0 to 1. Each from
// where the stick begins to do anything (inputrules.h's kMoveDeadZone, mountgun.h's StickAmount): a stick at rest a little off its middle darkens nothing.
constexpr float kWalkFrom = 0.15f, kTurnFrom = 0.2f;
inline float Wanted(float walk, float turn) {
    const float w = std::isfinite(walk) ? std::clamp((std::fabs(walk) - kWalkFrom) / 0.45f, 0.0f, 1.0f) : 0.0f;
    const float t = std::isfinite(turn) ? std::clamp((std::fabs(turn) - kTurnFrom) / 0.3f, 0.0f, 1.0f) : 0.0f;
    return std::max(w, t);
}
inline float Ease(float now, float wanted, float dt) {
    const float most = dt / (wanted > now ? kIn : kOut);
    return now + std::clamp(wanted - now, -most, most);
}
inline int StepOf(float share) { return std::clamp(static_cast<int>(std::lround(share * kSteps)), 0, kSteps); }
// The darkness at `degrees` from straight ahead, at a share of the whole: it closes in as it comes.
inline float Dark(int kind, float share, float degrees) {
    if (kind <= 0 || kind > 2 || share <= 0.0f)
        return 0.0f;
    const Rings& r = kRings[kind];
    const float open = (1.0f - share) * 25.0f;  // (degrees further out while it isn't whole yet)
    const float t = std::clamp((degrees - r.inner - open) / (r.outer - r.inner), 0.0f, 1.0f);
    return r.dark * share * t * t * (3.0f - 2.0f * t);
}

}  // namespace vignette
