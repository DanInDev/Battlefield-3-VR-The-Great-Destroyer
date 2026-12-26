#pragma once
// Changing seats in a vehicle with one button (#146): the game has a key for each seat (F1 the first, F2 the second ... F8) and nothing a controller sends
// on a server. One tap asks for the next seat, and while the player stays where he is, the one after it: a seat that is taken or that the vehicle
// doesn't have does nothing. Given up after one round.
//
// Pure: no game, no Windows; tools/seatswitchtest.cpp. Milliseconds.

#include <cstdint>

namespace seatswitch {

constexpr int kSeats = 8;             // F1 to F8
constexpr uint64_t kAnswerMs = 350;   // how long the server has to answer before the next seat is tried
constexpr uint64_t kKeyMs = 80;       // how long a key is held

struct State {
    int from = -1;       // the seat the tap was made in (-1: nothing going on)
    int asked = -1;      // the seat asked for last
    int tried = 0;
    uint64_t at = 0;
};
struct Out {
    int seat = -1;       // ask for this seat now (0 the first)
    bool moved = false;  // it worked: he sits in another one
    bool gaveUp = false;
};

// Each frame. tap: the button was tapped now. seat: the one he sits in, 0 the first; -1 on foot or not known.
inline Out Step(State& s, bool tap, int seat, uint64_t now) {
    Out out;
    if (s.from >= 0) {
        if (seat != s.from) {
            // (Out of the vehicle, or a seat not read: nothing more is asked for.)
            out.moved = seat >= 0;
            s = {};
        } else if (now - s.at >= kAnswerMs) {
            if (s.tried >= kSeats - 1) {
                out.gaveUp = true;
                s = {};
            } else {
                s.asked = (s.asked + 1) % kSeats;
                ++s.tried, s.at = now;
                out.seat = s.asked;
            }
        }
        return out;  // (a tap meanwhile is the same wish)
    }
    if (tap && seat >= 0 && seat < kSeats) {
        s.from = seat, s.asked = (seat + 1) % kSeats, s.tried = 1, s.at = now;
        out.seat = s.asked;
    }
    return out;
}

}  // namespace seatswitch
