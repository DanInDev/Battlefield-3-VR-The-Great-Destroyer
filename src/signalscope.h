#pragma once
// Cole's infrared signal seen through the M40A5's own scope (docs/research/night-shift.md). The level's check (ReconNest_LOGIC's LookAtTriggerEntityData
// 85E7DE4C) fires when the player looks within 5 degrees of the light with the M40A5 at the game's zoom level 1. The game's zoom takes the gun and both hands
// off the picture and magnifies nothing in VR, so with the rifle in the hands it isn't used: while an eye is at the scope's glass, the check's own
// ZoomLevel reads 0, the unzoomed one (as the level's other look-at checks have it), and 1 again as the eye leaves it. Only that one number of that one
// check: found by its place in the world to a millimetre, its angle, its weapon and its fields, all as the level's file has them, or nothing is written.
//
// Where it isn't found (1.5 s on the light), or it is and the scope has stayed on the light 4 s, the game's zoom is pressed after all, 0.7 s (its own
// transition takes 0.2): only with the scope on the light, from the nest (Pulse). Three times so, then every 12 s for as long as he looks there: the level
// asks for the light only once its four lamps are out and the Ospreys are down (the check's Enabled, false till then; nothing the mod reads tells it), so
// no press can be known to be the last one needed.
//
// Pure (tools/snipezoomtest.cpp); src/signalscope.cpp finds it in the game and writes.

#include <cmath>
#include <cstdint>
#include <cstring>

namespace signalscope {

inline constexpr float kLight[3] = {-268.181f, 66.1761f, 122.821f};  // the check's place, as in the level's file
inline constexpr float kNest[3] = {-191.0f, 105.0f, 190.0f};         // the overwatch it's looked at from
inline constexpr float kNestReach = 45.0f;                            // so far round it (m) the check is looked for, and the zoom pressed
inline constexpr float kAngle = 5.0f;                                 // its FOV

// The place from the soldier's eye.
inline bool AtNest(const float eye[3]) {
    const float x = eye[0] - kNest[0], y = eye[1] - kNest[1], z = eye[2] - kNest[2];
    return x * x + y * y + z * z <= kNestReach * kNestReach;  // (a NaN: no)
}

// ---- The check in the game's memory ----
// Its fields in the file's order from its FOV on: FOV, Weapon, ZoomLevel, MinDistanceToObject, MaxDistanceToObject, then two flags in one word
// (StartTriggerLookingAt 1, CheckOcclusion 0; the two bytes after them padding).
inline constexpr float kSame = 0.001f;     // (the file as read out gives six digits)
inline constexpr size_t kTransform = 16;   // floats: right, up, forward, trans, each padded to four
inline constexpr size_t kLookFrom = 40;    // its FOV within so many floats after its transform
inline constexpr size_t kFloats = kTransform + kLookFrom + 6;
// f: kFloats floats (as read). Where its ZoomLevel is, in floats from f; -1: not that check. zoom: what a ZoomLevel may read (1, or 0 written by the mod).
inline int ZoomAt(const float* f, bool written = false) {
    for (int i = 0; i < 3; ++i)
        if (!(std::fabs(f[12 + i] - kLight[i]) < kSame))
            return -1;
    static constexpr float kUnturned[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    for (int i = 0; i < 12; ++i)
        if (i % 4 != 3 && f[i] != kUnturned[i])
            return -1;
    for (size_t at = kTransform; at + 6 <= kFloats; ++at) {
        if (f[at] != kAngle)
            continue;
        uint32_t w[5];
        std::memcpy(w, f + at + 1, sizeof(w));
        if (w[0] >= 0x10000 && (w[0] & 3) == 0 && (w[1] == 1 || (written && w[1] == 0)) && w[2] == 0 && w[3] == 0 && (w[4] & 0xFFFF) == 1)
            return static_cast<int>(at + 2);
    }
    return -1;
}

// How many places a chunk of so many floats is looked at for it, and so how far on the next chunk begins: each place once, none at a seam missed or twice.
constexpr size_t Places(size_t floats) { return floats < kFloats ? 0 : floats - kFloats + 1; }

// ---- When it's looked for ----
// In the nest with the M40A5 in a hand, not found (or its place no longer its): a look at once, then every 10 s, six of them; afresh after a while away
// from the nest (another life, a checkpoint).
struct Seek {
    unsigned long long at = 0, seen = 0;
    int tries = 0;
};
inline constexpr unsigned long long kSeekMs = 10000, kAwayMs = 5000;
inline constexpr int kTries = 6;
inline bool Look(Seek& s, bool wanted, bool found, unsigned long long now) {
    if (!wanted)
        return false;
    if (!s.seen || now - s.seen > kAwayMs)
        s.tries = 0, s.at = 0;
    s.seen = now;
    if (found || s.tries >= kTries || (s.at && now - s.at < kSeekMs))
        return false;
    s.at = now, ++s.tries;
    return true;
}

// ---- The scope on the light ----
// The game's look (radians: yaw atan2(-x, z) of the way looked, growing turning right; pitch up) within `within` degrees of the light from that eye.
inline float CosTo(const float to[3], const float eye[3], float yaw, float pitch) {
    const float d[3] = {to[0] - eye[0], to[1] - eye[1], to[2] - eye[2]};
    const float away = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!(away > 1.0f))
        return -1.0f;
    const float way[3] = {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
    return (way[0] * d[0] + way[1] * d[1] + way[2] * d[2]) / away;
}
inline bool OnLight(const float eye[3], float yaw, float pitch, float within) {
    return CosTo(kLight, eye, yaw, pitch) >= std::cos(within * 3.14159265f / 180.0f);
}
// Two of the four lamps he shoots out before it hang nearly on the same line from the nest (2 and 4.2 degrees off it): the look nearer one of them than the light.
inline constexpr float kLamps[2][3] = {{-252.723f, 74.5718f, 140.075f}, {-268.908f, 74.5718f, 125.529f}};
inline bool AtLamp(const float eye[3], float yaw, float pitch) {
    const float light = CosTo(kLight, eye, yaw, pitch);
    return CosTo(kLamps[0], eye, yaw, pitch) > light || CosTo(kLamps[1], eye, yaw, pitch) > light;
}
// A round gone from the magazine since the last look (loaded under 0: not read).
inline bool Shot(int& last, int loaded) {
    const bool shot = loaded >= 0 && last > loaded;
    if (loaded >= 0)
        last = loaded;
    return shot;
}

// ---- The game's zoom after all ----
// The zoom takes the gun away, so the eye is off its scope while it's pressed: a pulse begun is held to its end whatever the eye says. kQuick of them soon,
// the next each kSlowMs (a player who watches the light isn't blinked at every few seconds, and one who watched it too early isn't left with none); soon
// again once the light has been left alone kForgetMs. At a lamp: the slow wait from the first. Never within kShotMs of a shot (he's shooting the lamps).
struct Pulse {
    unsigned long long since = 0;   // on the light since (0: off it)
    unsigned long long until = 0;   // the pulse on now ends (0: none)
    unsigned long long lastOn = 0;  // last on the light
    unsigned long long calm = 0;    // none before this (a shot)
    int count = 0;
    bool Zoom(bool on, bool found, unsigned long long now, bool lamp = false, bool shot = false) {
        if (shot)
            calm = now + kShotMs;
        if (until && now < until)
            return true;
        if (until)
            until = 0, since = 0;
        if (!on) {
            since = 0;
            return false;
        }
        if (count && now - lastOn >= kForgetMs)
            count = 0;
        lastOn = now;
        if (!since)
            since = now ? now : 1;
        if (now < calm || now - since < (lamp || count >= kQuick ? kSlowMs : found ? kWaitMs : kUnfoundMs))
            return false;
        ++count, until = now + kForMs;
        return true;
    }
    bool Now(unsigned long long now) const { return until && now < until; }
    static constexpr unsigned long long kWaitMs = 4000, kUnfoundMs = 1500, kForMs = 700, kForgetMs = 10000, kSlowMs = 12000, kShotMs = 5000;
    static constexpr int kQuick = 3;
};

// ---- The game's side (signalscope.cpp) ----
// Once a frame while the M40A5 is the gun in hand and the mod holds it: scope, an eye at its glass (or a test's); loaded, the rounds in it (under 0: not
// read); true: press the game's zoom now.
bool Frame(bool scope, int loaded, unsigned long long now);
// Any other frame: the check's number back as the game has it.
void Idle();
// Whether the game's zoom is being pressed for the light now (the gun isn't drawn meanwhile: Frame is still to be called).
bool Pressing(unsigned long long now);

}  // namespace signalscope
