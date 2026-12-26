#pragma once
// From one rule for the free hand to another (weapon.txt "handglide"): where the things' faces come to be known, or aren't known any more, the hand is drawn by other rules from one picture to
// the next, and each has it its own way off the real one. The difference goes over some tenth of a second instead of in that picture. src/palmflatrun.cpp calls it with each picture's hand.

#include <cmath>
#include <cstring>

#include "palmflat.h"

namespace glideease {

inline constexpr float kOver = 0.045f;                     // the difference falls to a third in so many seconds
inline constexpr float kMost = 0.30f, kLeast = 0.0005f;    // further apart than this isn't the same hand; nearer is nothing (metres)

struct State {
    bool have = false, glides = false;
    float was[3] = {};                                     // the drawn palm off the real one, as last drawn (the world's axes)
    palmflat::Q turned;                                    // ... and how far it was turned against that
    float left[3] = {};
    palmflat::Q leftTurn;
};
inline void Forget(State& s) {
    s = State{};
}
// in.glove: the hand as tracked. out: as this picture's rule has it, the lift in it as everywhere in palmflat.h. Drawn from where the rule before had it. True: it's on its way.
inline bool Over(State& s, bool glides, const palmflat::HandIn& in, palmflat::HandOut& out) {
    if (!in.skin || !in.open || !solid::Fine(in.glove, 12) || (out.set && !solid::Fine(out.glove, 12))) {
        Forget(s);
        return false;
    }
    float raised[12], real[3], drawn[3], by[12] = {};
    std::memcpy(raised, in.glove, sizeof(raised));
    raised[7] += in.lift;
    solid::Place(raised, in.skin->centre, real);
    if (!out.set)  // (as the solid world has it by its rays)
        for (int i = 0; i < 3; ++i)
            raised[i * 4 + 3] += in.plain[i];
    const float* glove = out.set ? out.glove : raised;
    solid::Place(glove, in.skin->centre, drawn);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            by[i * 4 + j] = glove[i * 4] * raised[j * 4] + glove[i * 4 + 1] * raised[j * 4 + 1] + glove[i * 4 + 2] * raised[j * 4 + 2];
    const palmflat::Q turned = palmflat::FromRows(by);
    float off[3];
    for (int i = 0; i < 3; ++i)
        off[i] = drawn[i] - real[i];
    if (s.have && s.glides != glides) {
        for (int i = 0; i < 3; ++i)
            s.left[i] = s.was[i] - off[i];
        s.leftTurn = palmflat::Unit(s.turned * palmflat::Back(turned));
        if (solid::Length(s.left) > kMost)
            s.left[0] = s.left[1] = s.left[2] = 0.0f, s.leftTurn = palmflat::Q{};
    }
    s.have = true, s.glides = glides;
    const float keep = std::exp(-solid::Seconds(in.dt) / kOver), far_ = solid::Length(s.left);
    const bool goes = far_ > kLeast || palmflat::Degrees(s.leftTurn) > 0.2f;
    if (goes) {
        for (float& v : s.left)
            v *= keep;
        s.leftTurn = palmflat::Share(s.leftTurn, keep);
        float turn[12] = {}, whole[12], c[3];
        palmflat::Rows(s.leftTurn, turn);
        solid::Then(turn, glove, whole);
        solid::Turn(whole, in.skin->centre, c);
        for (int i = 0; i < 3; ++i)
            whole[i * 4 + 3] = drawn[i] + s.left[i] - c[i], off[i] += s.left[i];
        s.turned = palmflat::Unit(s.leftTurn * turned);
        if (!out.set)
            std::memcpy(out.bones, in.bones, sizeof(out.bones)), out.set = true;
        std::memcpy(out.glove, whole, sizeof(whole));
    } else {
        s.left[0] = s.left[1] = s.left[2] = 0.0f, s.leftTurn = palmflat::Q{};
        s.turned = turned;
    }
    std::memcpy(s.was, off, sizeof(off));
    return goes;
}

}  // namespace glideease
