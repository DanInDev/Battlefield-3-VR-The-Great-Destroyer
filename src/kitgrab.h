#pragma once
// A dropped kit or gun on a server taken by reaching for it (#23): the game's own pickup, worked by the hand. Engine-free; tests in tools/kitgrabtest.cpp.
//
// In the campaign a dropped gun is taken by reaching for it and gripping (pickups.cpp, the campaign server's interaction update). On a server that
// hook is off (togetherpolicy kPickupsByHand), and the game decides who may take what: the client Lua names the nearest dropped kit within 1.8 m of the
// feet (worldmarks.lua, the prompt "K"), and the game's reload key held (R, its "HOLD [R]") swaps the kit: the left X's while a kit is named (StepKey). Until
// 2026-12-28 both sent the interact (E), which does nothing at a kit. Here a free hand does it instead: a hand that
// holds nothing comes within reach of the kit (a buzz says so, once), its grip closes there, and the key is held for as long as the fist stays
// closed (at most kMaxHoldMs, as the game's HOLD wants about a second). A fist closed before the hand got there never takes it (no grab by walking
// over a kit with a closed hand), and after a take the grip must open before it can take again.
//
// Places are in the tracking space the controllers are read in (input::HandPose); worldmarks.cpp puts the kit's world place there each frame it's drawn.

#include <cmath>

namespace kitgrab {

constexpr float kReach = 0.30f;     // metres from the kit's middle a hand counts as on it
constexpr float kLeave = 0.38f;     // ... and stops counting (a little more, so a hand at the edge doesn't buzz over and over)
constexpr float kClosed = 0.70f;    // a grip this squeezed is a fist
constexpr float kOpen = 0.40f;      // ... and this little an open hand again
constexpr unsigned kMaxHoldMs = 3000;

struct Hand {
    bool tracked = false;
    bool empty = false;  // holds nothing (hands::HandEmpty): not the gun, a magazine or anything carried
    float at[3] = {};
    float squeeze = 0.0f;
};
struct In {
    bool kit = false;  // a dropped kit named by the server mod and placed lately
    float kitAt[3] = {};
    Hand hand[2];
    unsigned long long now = 0;
};
struct State {
    bool over[2] = {};
    bool openSince[2] = {};  // the grip has been open since the hand came over the kit (a closing there is a take)
    int holding = -1;        // the hand holding the key, or -1
    unsigned long long heldAt = 0;
    bool waitOpen[2] = {};   // after a take: no new one till this hand's grip opens
};
struct Out {
    bool hold = false;  // the game's pickup key (R) held this frame
    int buzz = -1;      // a hand that just came over the kit
    int took = -1;      // a hand whose fist closed on it this frame
    int letGo = -1;     // the hand whose hold ended this frame
};

inline float Distance(const float (&a)[3], const float (&b)[3]) {
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return std::sqrt(x * x + y * y + z * z);
}

inline Out Step(State& s, const In& in) {
    Out o;
    for (int h = 0; h < 2; ++h) {
        const Hand& hand = in.hand[h];
        if (hand.squeeze <= kOpen)
            s.waitOpen[h] = false;
        const bool can = in.kit && hand.tracked && hand.empty;
        const float d = can ? Distance(hand.at, in.kitAt) : 1e9f;
        const bool wasOver = s.over[h];
        s.over[h] = can && d <= (wasOver ? kLeave : kReach);
        if (s.over[h] && !wasOver) {
            o.buzz = h;
            s.openSince[h] = hand.squeeze <= kOpen;
        }
        if (!s.over[h])
            s.openSince[h] = false;
        else if (hand.squeeze <= kOpen)
            s.openSince[h] = true;
    }
    if (s.holding >= 0) {
        const int h = s.holding;
        const bool keep = in.kit && in.hand[h].tracked && in.hand[h].squeeze > kOpen && in.now - s.heldAt < kMaxHoldMs;
        if (!keep) {
            o.letGo = h;
            s.holding = -1;
            s.waitOpen[h] = in.hand[h].squeeze > kOpen;
        }
    }
    if (s.holding < 0)
        for (int h = 0; h < 2; ++h)
            if (s.over[h] && s.openSince[h] && !s.waitOpen[h] && in.hand[h].squeeze >= kClosed && o.letGo != h) {
                s.holding = h, s.heldAt = in.now, o.took = h;
                s.openSince[h] = false;
                break;
            }
    o.hold = s.holding >= 0;
    return o;
}

// ---- The key: X held (or the fist) at a named kit is the game's pickup key, R held ----

constexpr unsigned kTapMs = 200;      // X let go sooner sends nothing: a short R is the game's reload
constexpr unsigned kKitGoneMs = 400;  // the kit not named for this long: taken or gone, R let go (a longer hold would reload the new gun)

struct KeyState {
    bool xWas = false;
    bool atKit = false;  // this press of X went down with a kit named: it stays the kit's till let go, never the interact
    bool done = false;   // the kit went while the key was held: nothing more till X and the fist are let go
    unsigned long long xSince = 0, kitAt = 0;
};
struct KeyOut {
    bool r = false;     // R held this frame
    bool mute = false;  // X isn't the interact (E) this frame
};
inline KeyOut StepKey(KeyState& s, bool kit, bool x, bool fist, unsigned long long now) {
    if (kit)
        s.kitAt = now;
    if (x && !s.xWas)
        s.atKit = kit, s.xSince = now;
    if (!x)
        s.atKit = false;
    s.xWas = x;
    if (!s.atKit && !fist)
        s.done = false;
    else if (now - s.kitAt > kKitGoneMs)
        s.done = true;
    return {!s.done && (fist || (s.atKit && now - s.xSince >= kTapMs)), s.atKit};
}

}  // namespace kitgrab
