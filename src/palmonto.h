#pragma once
// The hand as palmflat.h has it, put onto what's drawn where the game's own shape there stands off that (palmgap.h): where it's looked at, and how far the hand goes.
// palmflatrun.cpp calls it, with palmgaprun.cpp's readings; tools/handslidetest.cpp (group D) with a made-up world's. Pure, header only.
//
//   - What it's moved by is kept as a way in the world, not as so much along whatever face it's at: round an edge that leapt from the one face's way to the other's.
//   - Coming to an edge the hand is let back onto the shape (kEdge), as far as it has gone, and past it in again: so there's nothing of it left as the face changes.
//   - Whatever would still take it into a new face is taken back quickly; along the old one's way it goes as it came.
//   - The floor he's on lifts the hand (solid.h): the real one is under it, where it would be without that.

#include <cmath>

#include "palmflat.h"
#include "palmgap.h"

namespace palmonto {

inline constexpr float kEdge = 0.045f;  // from so far off an edge: less and less in
inline constexpr float kLifted = 0.002f;

struct State {
    palmgap::State gap;
    bool said = false;  // (its news told: once the hand is really moved)
};

// Where to look. want false: at an edge's other side, across a gap, at nothing: the shapes alone.
inline void Look(const palmflat::Hand& h, const palmflat::HandIn& p, palmgap::Look& look) {
    look = palmgap::Look{};
    if (!h.have || p.ride.gap || p.ride.thin || (h.slide.have && !(solid::Dot(h.slide.n, h.n) > 0.985f)))
        return;
    double palm[3];
    float fingers[3], at[3];
    for (int i = 0; i < 3; ++i) {
        palm[i] = h.drawn ? static_cast<double>(h.at[i]) : static_cast<double>(p.palm[i]) + p.origin[i];
        at[i] = static_cast<float>(static_cast<double>(h.p[i]) - p.origin[i]);  // (h.p is the world's)
    }
    palmflat::FingersOf(p, fingers);
    palmgap::Make(look, palm, h.n, at, p.origin, fingers);
}

// One picture: the hand's place in out moved by what's known. How far that is.
inline float Put(State& s, const palmflat::Hand& h, const palmflat::HandIn& p, const palmgap::Look& look, palmflat::HandOut& out) {
    const bool on = look.want && h.drawn && h.have, lifted = p.lift > kLifted && h.n[1] > 0.7f;
    float to = 0.0f, behind = 0.0f;  // (how far the drawn palm is out before the real one, the floor's lift not in that)
    for (int i = 0; i < 3 && on; ++i)
        behind += static_cast<float>(static_cast<double>(h.at[i]) - p.origin[i] - p.palm[i] + (i == 1 && lifted ? p.lift : 0.0f)) * h.n[i];
    behind = std::fmax(behind, 0.0f);
    if (on)
        to = palmgap::To(s.gap, look, h.slide.blocked || lifted);
    if (to < 0.0f) {
        float edge = kEdge;
        for (int i = 0; i < p.ride.edges; ++i)
            edge = std::fmin(edge, std::fmax(p.ride.edge[i].e, 0.0f));
        to = std::fmax(to * edge / kEdge, -behind);
    }
    palmgap::Move(s.gap, h.n, on, to, -behind, p.dt, p.ride.went);
    const float by = solid::Length(s.gap.by);
    if (!out.set || !(by > 0.0f))
        return 0.0f;
    for (int i = 0; i < 3; ++i)
        out.glove[3 + 4 * i] += s.gap.by[i];
    return by;
}

}  // namespace palmonto
