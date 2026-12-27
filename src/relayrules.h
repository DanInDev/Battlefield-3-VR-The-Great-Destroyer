#pragma once
// The server's pose relay (bfvr-sync's Server Lua, 'bfvr:sync:pose' -> 'bfvr:sync:from'): who gets a VR player's pose, and how often, by the
// distance between the two soldiers (docs/MULTIPLAYER.md "Scaling to 64"). Engine-free: the rules and their numbers live here and in the Lua
// alike; tools/relayruletest.cpp checks the Lua's numbers against these.
//   - Bots get none: fun-bots' bots are players with no connection (onlineId 0, its Utilities:isBot), and with 8-32 of them most of every
//     pose's sends went nowhere.
//   - Within kClose every pose: hands and a gun beside you move at full rate. A client with another VR player that close sends as often as the
//     server steps, at most kCloseRate (ext/Shared/posesend.lua): 30 a second on a 30 Hz server, 60 on a 60 Hz one (vu-server.ps1 -Hz 60).
//   - Out to kNear at most one every kNearEvery seconds: all of a 30 a second client's.
//   - Out to kFar at most one every kMidEvery seconds, past it one every kFarEvery: a head and hands 30 m off are a few pixels.
//   - A receiver with no soldier (dead, spectating, deploying) gets every pose: whatever it's looking at, the camera may be near anyone.
//   - The stand-in's mirror (a bench check) is sent at full rate whatever the distance.
// Every relayed pose costs about kPoseBytes; Budget says what the server sends a second for n VR players at full rate within kNear and the
// rest of the field split as given, for the milestones' sums (M1 4, M2 8, M3 32, M4 64).

namespace relayrules {

inline constexpr float kClose = 12.0f;       // m
inline constexpr float kNear = 30.0f;        // m
inline constexpr float kFar = 100.0f;        // m
inline constexpr float kNearEvery = 0.033f;  // s: 30 a second between kClose and kNear
inline constexpr float kMidEvery = 0.1f;     // s: 10 a second between kNear and kFar
inline constexpr float kFarEvery = 0.33f;    // s: 3 a second past kFar
inline constexpr float kRate = 30.0f;        // poses a second a VR client sends
inline constexpr float kCloseRate = 60.0f;   // ... at most, with another VR player within kClose, on a server that steps as fast
inline constexpr float kPoseBytes = 150.0f;  // one 'bfvr:sync:from' with its turns, VU's NetEvent overhead included (an estimate)

// The least seconds between two poses of one sender to one receiver; distance < 0: the receiver has no soldier (every pose).
inline float Every(float distance) {
    if (distance < 0.0f || distance <= kClose)
        return 0.0f;
    if (distance <= kNear)
        return kNearEvery;
    return distance <= kFar ? kMidEvery : kFarEvery;
}

// Whether this pose goes to that receiver: not a bot, not the sender, and its last one from this sender at least Every ago. sinceLast < 0: none
// sent yet. (A pose a few ms early would wait a whole client frame: kSlack takes the client's own jitter.)
inline constexpr float kSlack = 0.01f;
inline bool Due(bool receiverIsBot, bool self, float distance, float sinceLast) {
    if (receiverIsBot || self)
        return false;
    return sinceLast < 0.0f || sinceLast + kSlack >= Every(distance);
}

// Poses a second one receiver gets from one sender at that distance.
inline float PerSecond(float distance) {
    const float every = Every(distance);
    return every <= 0.0f || 1.0f / every >= kRate ? kRate : 1.0f / every;
}

// Bytes a second the server sends for n VR players, each one's pose to the n-1 others, a share `near` of the pairs within kNear, `mid` between
// kNear and kFar, the rest past kFar. All near: the plain relay's n(n-1) x 30 x 150 B.
inline float Budget(int n, float nearShare, float midShare) {
    if (n < 2)
        return 0.0f;
    const float farShare = 1.0f - nearShare - midShare;
    const float perPair = nearShare * PerSecond(0.0f) + midShare * PerSecond(kNear + 1.0f) + (farShare > 0.0f ? farShare : 0.0f) * PerSecond(kFar + 1.0f);
    return static_cast<float>(n) * static_cast<float>(n - 1) * perPair * kPoseBytes;
}

}  // namespace relayrules
