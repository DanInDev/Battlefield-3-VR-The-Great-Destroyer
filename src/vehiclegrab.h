#pragma once
// Getting into a vehicle on a server by taking hold of it (#165): the game's own way in, worked by the hand. Engine-free; tests in tools/vehiclegrabtest.cpp.
//
// The client Lua names the vehicle the use key would put us in (worldmarks.lua, the prompt "V") and says which hand is at its body (a ray from the eyes
// through the hand, kAt past it at most: worldmarks.lua). A free hand that closes there from open, and stays closed and empty for kSureMs, holds the game's
// interact (E) till it opens or we sit. Empty for that long is what tells it from the other things a fist closes on beside a jeep in a fight: the gun's front,
// a magazine and a grenade are in the hand well before that, and then it isn't empty.

namespace vehiclegrab {

constexpr float kClosed = 0.70f, kOpen = 0.40f;  // (kitgrab.h's)
constexpr unsigned kSureMs = 300;
constexpr unsigned kMaxHoldMs = 1500;

struct Hand {
    bool tracked = false;
    bool empty = false;  // holds nothing (hands::HandEmpty)
    bool at = false;     // at the vehicle's body, as the Lua last said
    float squeeze = 0.0f;
};
struct In {
    bool vehicle = false;  // the prompt names one, and we're on foot
    Hand hand[2];
    unsigned long long now = 0;
};
struct State {
    bool over[2] = {};
    bool open[2] = {};                     // the hand has been open, empty, since it came to the vehicle
    unsigned long long closedAt[2] = {};   // its fist closed there then (0: not)
    int holding = -1;
    unsigned long long heldAt = 0;
};
struct Out {
    bool hold = false;  // the interact (E) held this frame
    int buzz = -1;      // a hand that just came to it
    int took = -1;      // a hand whose fist takes it this frame
    int gaveUp = -1;    // a hand whose closed fist turned out to be for something else, or left
};

inline Out Step(State& s, const In& in) {
    Out o;
    for (int h = 0; h < 2; ++h) {
        const Hand& hand = in.hand[h];
        const bool can = in.vehicle && hand.tracked && hand.empty;
        const bool was = s.over[h];
        // (Once its fist has closed there the Lua's word may flicker: the hand is at the vehicle till it opens or isn't empty.)
        s.over[h] = can && (hand.at || s.closedAt[h] != 0);
        if (s.over[h] && !was)
            o.buzz = h;
        if (!s.over[h] || (s.closedAt[h] && hand.squeeze <= kOpen)) {
            if (s.closedAt[h] && s.holding != h)
                o.gaveUp = h;
            s.closedAt[h] = 0, s.open[h] = false;
        }
        if (s.over[h] && hand.squeeze <= kOpen)
            s.open[h] = true;
        if (s.over[h] && s.open[h] && !s.closedAt[h] && hand.squeeze >= kClosed && hand.at)
            s.closedAt[h] = in.now ? in.now : 1, s.open[h] = false;
    }
    if (s.holding >= 0 && (!s.closedAt[s.holding] || in.now - s.heldAt >= kMaxHoldMs))
        s.holding = -1;
    else if (s.holding < 0)
        for (int h = 0; h < 2 && s.holding < 0; ++h)
            if (s.closedAt[h] && in.now - s.closedAt[h] >= kSureMs && in.now - s.closedAt[h] < kSureMs + kMaxHoldMs)
                s.holding = h, s.heldAt = in.now, o.took = h;
    o.hold = s.holding >= 0;
    return o;
}

}  // namespace vehiclegrab
