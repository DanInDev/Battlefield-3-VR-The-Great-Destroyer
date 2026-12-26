#pragma once
// The bag over the player's head at the end of Fear No Evil (weapon.txt "scenebag 0/1", on without a line). The rules, without Windows or the game:
// tools/scenebagtest.cpp runs them; scenebagdraw.cpp draws, scenebagrun.cpp ties both to the game.
//
// The scene has one loose sandbag, objects/sandbags/sandbags_single_mesh, held before his face: 56 x 43 x 15 cm, its nearest point 19 cm from his eyes, its farthest 48. It's still for
// three seconds, goes up by a metre in the fourth and is gone. It fills a flat screen nearly whole. Round a head it's a cloth before the nose: the room with the killer in it stands over its upper
// edge (14 degrees up) and past both its sides (45 to 53 degrees), from the first light on (seen in both eyes, 2026-12-23). So while it's there everything farther from an eye than
// the bag is black in that eye's picture, by that eye's own depth, as it is in a bag. As it's pulled off, the light comes in from below: what lies lower than the bag's lower edge is
// seen, the dark goes up with it and is gone before the bag is.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scenebag {

inline constexpr bool kOnByDefault = true;
constexpr float kDegrees = 57.29578f;

// ---- Its draws ----
// Colour and depth of the near mesh, and of the one for far off; with the sizes of the buffers bound no other mesh of the game's 4125 has all four numbers.
inline bool MayBe(uint32_t count, uint32_t start) { return (count == 420 && (start == 0 || start == 420)) || (count == 144 && (start == 0 || start == 144)); }
inline bool Is(uint32_t count, uint32_t start, uint32_t indexBytes, uint32_t vertexBytes) {
    return MayBe(count, start) && (count == 420 ? indexBytes == 1680 && vertexBytes == 3872 : indexBytes == 576 && vertexBytes == 1440);
}

// ---- Its place and its way (the scene's own data: levels/sp_tank_b, animtrackdata, "sandbag") ----
inline constexpr float kRest[3] = {295.672f, 300.774f, -1812.133f};  // still there, in the level's space; the level may have more of these bags, none at this place
constexpr float kAtRest = 0.06f;     // m from there: still
constexpr float kWay = 0.25f;        // m aside of it on its way up at the most (its track: 0.15)
constexpr float kHead = 0.9f;        // m from there to the middle of his eyes: it's over his head (0.21 by the game's own camera, and whatever he leans)
constexpr double kStill = 3.0;       // s
constexpr float kUp = 1.007f;        // m in the second after, soft at both ends
constexpr double kLongest = 6.0;     // s: whatever happens, over by then
inline float RiseAt(double seconds) {
    const float u = std::clamp(static_cast<float>(seconds - kStill), 0.0f, 1.0f);
    return kUp * u * u * (3.0f - 2.0f * u);
}

// ---- The dark ----
// Seen from his eyes the bag's lower edge stands so many degrees over the level (the mesh, the track and his eye, tools/meshtris.py): 67 down while it's still, 58 down 10 cm up, 41 down
// at 22 cm, 2 down at 35, 38 up at 50, 66 up at 79. All that's higher than this is dark. While it's still that is everything: nothing's seen under a bag on his shoulders.
constexpr float kSoft = 12.0f;  // degrees to each side of it the dark fades in
struct Point {
    float rise, cut;
};
inline constexpr Point kCuts[] = {{0.0f, -105.0f}, {0.03f, -90.0f}, {0.105f, -61.0f}, {0.217f, -43.0f}, {0.354f, -4.0f}, {0.503f, 36.0f}, {0.65f, 62.0f}, {0.80f, 105.0f}};
inline float CutAt(float rise) {
    constexpr int n = static_cast<int>(sizeof(kCuts) / sizeof(kCuts[0]));
    if (!(rise > kCuts[0].rise))
        return kCuts[0].cut;
    for (int i = 1; i < n; ++i)
        if (rise < kCuts[i].rise)
            return kCuts[i - 1].cut + (kCuts[i].cut - kCuts[i - 1].cut) * (rise - kCuts[i - 1].rise) / (kCuts[i].rise - kCuts[i - 1].rise);
    return kCuts[n - 1].cut;
}
// How dark a thing is: so far from the eye (m), so many degrees over the level. The bag itself, his chest and a hand that takes the bag aren't; the shader does the same.
constexpr float kNear = 0.52f, kFar = 0.72f;
inline float Smooth(float a, float b, float x) {
    const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
inline float DarkOf(float away, float degrees, float cut) { return Smooth(kNear, kFar, away) * Smooth(cut - kSoft, cut + kSoft, degrees); }

// ---- The scene ----
struct State {
    bool on = false;
    double since = 0.0;   // when it was first seen
    double readAt = 0.0;  // when its place was last read
    float rise = 0.0f;    // how far up it was then
};
inline float Away(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
// One of its draws: its place and the middle of the eyes it's drawn for, in the level's space. True: it's over his head from here on.
inline bool Note(State& s, const float* at, const float* eyes, double now) {
    const float up = at[1] - kRest[1], aside = std::hypot(at[0] - kRest[0], at[2] - kRest[2]);
    if (!s.on || now < s.since) {
        if (!(Away(at, kRest) < kAtRest) || !(Away(eyes, kRest) < kHead))
            return false;
        s = State{true, now, now, 0.0f};
        return true;
    }
    if (aside < kWay && up > -kAtRest && up < kUp + kAtRest)
        s.rise = (std::max)(up, 0.0f), s.readAt = now;
    return false;
}
// The dark's lower edge for an eye's picture that's going out, degrees; false: none (over, or never on). Where the bag isn't drawn, his head turned away from it, its own time goes on.
inline bool Dark(State& s, const float* eyes, double now, float& cut) {
    if (!s.on)
        return false;
    const float rise = now - s.readAt < 0.1 ? s.rise : (std::max)(s.rise, RiseAt(now - s.since));
    if (now < s.since || now - s.since > kLongest || rise >= kCuts[sizeof(kCuts) / sizeof(kCuts[0]) - 1].rise || !(Away(eyes, kRest) < kHead)) {
        s.on = false;
        return false;
    }
    cut = CutAt(rise);
    return true;
}

}  // namespace scenebag
