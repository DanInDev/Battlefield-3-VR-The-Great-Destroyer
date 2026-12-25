#pragma once

#include <cmath>

// Where a gadget set down by hand (the radio beacon, the T-UGS; #97) is to stand: engine-free, placecheck.cpp feeds it the game's own check.
//
// The game takes a spot only when a man's room is free there (the beacon's box is 0.70 x 0.70 x 1.80 m, 0.2 m over the ground; read and measured on
// 2026-12-25, docs/research/server-grenade.md), and the player's own game asked that of a place 25 cm ahead of the feet, whatever place our server
// had written from the hand. So the hand's own place is asked, and when a wall, a kerb or a crate is in that room, the nearest place round it that has it.
namespace placespot {

struct Spot {
    float left = 0.0f, ahead = 0.0f;  // m from the soldier's feet, along its own left and forward (throwwire::Throw's offset x and z)
};

inline constexpr float kStep = 0.125f;
inline constexpr float kMost = 0.5f;  // from the hand at the furthest: beyond, it would no longer be where the hand let go of it
inline constexpr int kAround = 12;
inline constexpr float kSpare = 0.06f;  // room to spare on the far side of a place moved to: the server asks again, and saw the very edge otherwise

// The spot in the world, on the soldier's transform (16 floats, rows left, up, forward, the feet): the height is the game's own business.
inline void World(const float soldier[16], const Spot& s, float out[3]) {
    for (int k = 0; k < 3; ++k)
        out[k] = soldier[12 + k] + soldier[k] * s.left + soldier[8 + k] * s.ahead;
}

// The nearest spot to the hand's that free(spot) takes, in rings of kStep out to kMost, in each the ones ahead first (never one behind the soldier's own
// feet, which the player couldn't see) and with kSpare to spare; false when none does.
template <typename Free>
bool Nearest(const Spot& hand, Free&& free, Spot& out) {
    for (int ring = 1; ring * kStep <= kMost + 1e-4f; ++ring) {
        for (int i = 0; i < kAround; ++i) {
            const int step = (i + 1) / 2 * (i % 2 ? 1 : -1);  // 0, 1, -1, 2, -2 ... 6
            const float turn = step * 6.2831853f / kAround;
            const Spot at{hand.left + std::sin(turn) * ring * kStep, hand.ahead + std::cos(turn) * ring * kStep};
            if (at.ahead < 0.0f && at.ahead < hand.ahead)
                continue;
            const Spot past{at.left + std::sin(turn) * kSpare, at.ahead + std::cos(turn) * kSpare};
            if (free(at) && free(past)) {
                out = at;
                return true;
            }
        }
    }
    return false;
}

}  // namespace placespot
