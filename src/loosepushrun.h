#pragma once
// The small things the game moves pushed by a hand and carried by its grip, at run time (loosepush.h has the rules, docs/research/loosegrab.md 3;
// weapon.txt "loosegrab 1"; 3: all of it but this). Off: one relaxed read at each of its three places, nothing else reached.

#include <cstdint>

namespace palmflat {
struct Hand;
struct HandIn;
struct HandOut;
}
namespace toygrabrun {
struct HandsIn;
}

namespace loosepushrun {

// The game's interaction hook is wanted for it (pickups.cpp). Any thread.
bool Wanted();
// The server's thread, for the player's own soldier, right after his interaction's update (pickups.cpp): the thing's knock, or its speed and turning.
void GameTick();

// The frame's thread. The grips, once the toy has had them (busy: that hand's squeeze is taken; set here for one that carries, or is taking).
void Grips(const toygrabrun::HandsIn& in, bool (&busy)[2]);
bool Holds(int hand);
// palmflatrun.cpp's, once a hand's frame is known (p as palmflat::Frame left it): what it asks of the server's, and a hand that
// carries drawn on the thing (o). velocity: its controller's own (what he walks and turns it by comes to that in here); met: the thing its rays met where it is (0: none).
void Hand(int side, const palmflat::HandIn& p, const float velocity[3], uint32_t met, palmflat::HandOut& o);

}  // namespace loosepushrun
