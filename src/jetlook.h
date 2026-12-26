#pragma once
// Going Hunting's checklist, its two looks before the takeoff (weapon.txt "jetlook", on without a line; "jetlook 0": as before).
//
// The level doesn't ask whether the player's head looks there. Each look is a trigger on the game's own camera, which must come within 10 degrees of a place
// 128 to the left of the nose, then within 15 of one 129 to the right, both 2 degrees down (read from the level). That camera follows the head (jetsteer.h), so
// the head itself had to turn some 118 degrees to the left and 114 to the right. That's further than a neck goes in a chair, nothing says so, and the mission waits
// there for good. In the logs of 2026-12 each step came as the camera arrived, 0.3 to 0.8 s after the head; with the head at 103 to 105 degrees it never came.
//
// So while the game asks for a look, its camera goes ahead of the head: from kFrom degrees of the head's turn to the side asked for, all the way by kWhole. The
// right stick, which does nothing else in that seat, pushed to that side does it too, for whoever can't turn even so far. Nothing in the picture moves: what
// each eye sees is the player's own head (camera.cpp TurnToHead), only where the game takes him to be looking is ahead of it, for that moment. By the default
// steering ("jetsteer 2").
// Header only, no game and no Windows: tools/jetlooktest.cpp flies it through a simulated seat; src/jetlookrun.h is the game's side.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace jetlook {

constexpr bool kOnByDefault = true;
constexpr float kPlaceYaw = 126.0f, kPlacePitch = -2.0f;  // degrees: where the camera goes, to the side asked for: well in both cones, and off the edge at 130, where its lowest pitch changes
constexpr float kFrom = 35.0f, kWhole = 60.0f;            // degrees of the head's turn to that side
constexpr float kStickFrom = 0.3f, kStickWhole = 0.8f;    // ... or of the right stick's push
constexpr uint64_t kAskedMs = 250;                        // the prompt is made anew every frame it stands: so long after its last frame the look is asked for no more

inline std::atomic<bool> g_on{kOnByDefault};  // weapon.txt "jetlook"
inline std::atomic<float> g_stick{0.0f};      // the right stick, + to the right (input.cpp)
inline std::atomic<int> g_side{0};            // the look asked for last: -1 left, 1 right
inline std::atomic<uint64_t> g_askedAt{0};    // ... its prompt's last frame, GetTickCount64's clock

// The side a prompt's text id asks the player to look to: -1 left, 1 right, 0 any other text.
inline int SideOf(const char* sid) {
    if (!sid)
        return 0;
    if (!std::strcmp(sid, "ID_H_OBJ_SP_JET_CHECK_LEFT_SIDE_FLAPS_AND_STABILAZORS"))
        return -1;
    return !std::strcmp(sid, "ID_H_OBJ_SP_JET_CHECK_RIGHT_SIDE_FLAPS_AND_STABILAZORS") ? 1 : 0;
}
inline void Asked(int side, uint64_t now) {
    g_side.store(side, std::memory_order_relaxed);
    g_askedAt.store(now, std::memory_order_release);
}
// The look the game waits for now: -1, 1, or 0 none (or the word off).
inline int Side(uint64_t now) {
    const uint64_t at = g_askedAt.load(std::memory_order_acquire);
    return g_on.load(std::memory_order_relaxed) && at && now <= at + kAskedMs ? g_side.load(std::memory_order_relaxed) : 0;
}

// How much of the way ahead of the head the camera goes, 0 to 1.
inline float Share(int side, float headYaw, float stick) {
    const auto part = [](float v, float from, float whole) { return std::clamp((v - from) / (whole - from), 0.0f, 1.0f); };
    return side ? (std::max)(part(static_cast<float>(side) * headYaw, kFrom, kWhole), part(static_cast<float>(side) * stick, kStickFrom, kStickWhole)) : 0.0f;
}
// Where the camera is sent (yaw, pitch: the head's own direction), so far ahead of it.
inline void Further(int side, float stick, float& yaw, float& pitch) {
    const float t = Share(side, yaw, stick);
    yaw += (static_cast<float>(side) * kPlaceYaw - yaw) * t;
    pitch += (kPlacePitch - pitch) * t;
}

}  // namespace jetlook
