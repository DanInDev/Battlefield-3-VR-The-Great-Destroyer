#pragma once

#include <cmath>
#include <cstdint>

#include "viewturn.h"

// Issue #32: does [aim] game_camera (bf3.exe+1F8AADC, +60: the game's weapon camera, which the look-angle search compares the
// angles it finds against and which the gun model is placed from) resolve in a VU client, and is it the player's camera there?
// Read only: camera.cpp's Probe reads the chain once a second in together mode and says what it holds against the render camera
// (the engine's view block, config.cpp), on the first reading, whenever the answer changes and every 30 s. Header only: the
// verdict and when to say it need no game (weaponcamtest).
namespace weaponcam {

enum class Verdict {
    kNoChain,    // a pointer on the way is null or unreadable
    kNotCamera,  // it resolves, but what's there isn't a camera transform (unit rows, zero w lanes)
    kNoRender,   // a camera, but the render camera can't be read to compare
    kNear,       // a camera within kNearMetres and kNearDegrees of the render camera: the player's
    kFar,        // a camera, but another place or way than the render camera's
};

constexpr float kNearMetres = 1.0f, kNearDegrees = 30.0f;

struct Seen {
    Verdict verdict = Verdict::kNoChain;
    float metres = 0.0f;   // between the two cameras' places (kNear, kFar)
    float degrees = 0.0f;  // between their forward rows
};

// weapon and render: 16 floats each (right, up, forward, translation rows), or null when not read.
inline Seen Compare(const float* weapon, const float* render) {
    Seen s;
    if (!weapon)
        return s;
    if (!viewturn::IsCamera(weapon)) {
        s.verdict = Verdict::kNotCamera;
        return s;
    }
    if (!render || !viewturn::IsCamera(render)) {
        s.verdict = Verdict::kNoRender;
        return s;
    }
    const float dx = weapon[12] - render[12], dy = weapon[13] - render[13], dz = weapon[14] - render[14];
    s.metres = std::sqrt(dx * dx + dy * dy + dz * dz);
    float dot = weapon[8] * render[8] + weapon[9] * render[9] + weapon[10] * render[10];
    dot = dot > 1.0f ? 1.0f : dot < -1.0f ? -1.0f : dot;
    s.degrees = std::acos(dot) * 57.2957795f;
    s.verdict = std::isfinite(s.metres) && s.metres <= kNearMetres && s.degrees <= kNearDegrees ? Verdict::kNear : Verdict::kFar;
    return s;
}

inline const char* Words(Verdict v) {
    switch (v) {
    case Verdict::kNoChain: return "doesn't resolve (a pointer on the way null or unreadable)";
    case Verdict::kNotCamera: return "resolves, but holds no camera transform";
    case Verdict::kNoRender: return "holds a camera; the render camera not readable to compare";
    case Verdict::kNear: return "holds a camera near the render camera's: the player's";
    case Verdict::kFar: return "holds a camera, but away from the render camera's";
    }
    return "?";
}

// Why 16 floats aren't a camera transform (IsCamera's two tests), for the line: a w lane not 0, or a row not unit length (NaN included); "" if they are.
inline const char* WhyNotCamera(const float* m) {
    if (m[3] != 0.0f || m[7] != 0.0f || m[11] != 0.0f)
        return "a w lane not 0";
    return viewturn::IsCamera(m) ? "" : "a row not unit length";
}

// When to say it: the first reading, a verdict other than the last one said, and every kAgainMs while it stays.
constexpr unsigned long long kAgainMs = 30000;
struct Say {
    bool said = false;
    Verdict last = Verdict::kNoChain;
    unsigned long long at = 0;
};
inline bool Due(Say& s, Verdict v, unsigned long long nowMs) {
    if (s.said && v == s.last && nowMs >= s.at && nowMs - s.at < kAgainMs)
        return false;
    s.said = true;
    s.last = v;
    s.at = nowMs;
    return true;
}

}  // namespace weaponcam
