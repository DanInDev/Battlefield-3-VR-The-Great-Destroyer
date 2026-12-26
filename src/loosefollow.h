#pragma once
// What a hand knows of a small thing that's moving goes with it (weapon.txt "loosegrab 1"; docs/research/loosegrab.md 3). A hand keeps where its rays met
// something for a while, as places of the world: of a chair being pushed those were left standing where it had been, a second long, and the hand stood still
// at them while the chair went on. So each picture they're taken along by as much as the thing went. Pure, header only; tools/loosepushtest.cpp.

#include "loosethings.h"
#include "palmflat.h"

namespace loosefollow {

inline constexpr float kOf = 0.05f;  // m: a place so far off its box isn't its

inline void Move(const loosethings::Thing& t, const float* was, float* p, float* n) {
    float o[3];
    if (p)
        loosethings::Along(was, t.pose, p, o), std::memcpy(p, o, sizeof(o));
    if (n)
        loosethings::Turned(was, t.pose, n, o), std::memcpy(n, o, sizeof(o));
}

// (... and where the hand itself was drawn last, for a hand that keeps that with its skin as the last word on where it may go: it was on the thing.)
template <class AnyHand>
void Drawn(const loosethings::Thing& t, const float* was, AnyHand& h) {
    if constexpr (requires { h.guard.have, h.guard.posed, h.guard.n, h.guard.glove[0], h.guard.origin[0], h.guard.x[0], h.guard.y[0], h.guard.z[0]; }) {
        auto& g = h.guard;
        if (!g.have)
            return;
        const auto go = [&](float& x, float& y, float& z) {
            float p[3] = {x + static_cast<float>(g.origin[0]), y + static_cast<float>(g.origin[1]), z + static_cast<float>(g.origin[2])};
            Move(t, was, p, nullptr);
            x = p[0] - static_cast<float>(g.origin[0]), y = p[1] - static_cast<float>(g.origin[1]), z = p[2] - static_cast<float>(g.origin[2]);
        };
        for (int i = 0; i < 3; ++i) {
            float a[3] = {g.glove[i], g.glove[4 + i], g.glove[8 + i]};
            Move(t, was, nullptr, a);
            g.glove[i] = a[0], g.glove[4 + i] = a[1], g.glove[8 + i] = a[2];
        }
        go(g.glove[3], g.glove[7], g.glove[11]);
        for (int i = 0; i < g.n && g.posed; ++i)
            go(g.x[i], g.y[i], g.z[i]);
    }
}
inline void Take(const loosethings::Thing& t, palmflat::Hand& h) {
    if (!t.entity || !t.moved)
        return;
    const float* const was = t.Before();
    const auto of = [&](const float* p) { return loosethings::InBox(t.low, t.high, was, p, kOf); };
    for (int i = 0; i < palmflat::Past::kMost; ++i)
        if (h.past.at[i] && h.past.moves[i] && of(h.past.p[i]))
            Move(t, was, h.past.p[i], h.past.n[i]);
    for (palmflat::Spot& s : h.spot)
        if (s.state == palmflat::Spot::kMet && s.entity == t.entity)
            Move(t, was, s.point, s.normal), s.speed = s.lately = 0.0f;  // (its way is in its place already)
    for (int i = 0; i < palmbar::kPoints; ++i)
        if (h.bars.at[i] && h.bars.moves[i] && of(h.bars.p[i]))
            Move(t, was, h.bars.p[i], h.bars.n[i]), Move(t, was, nullptr, h.bars.axis1[i]);
    // Where it is on it.
    palmslide::State& s = h.slide;
    const float at[3] = {static_cast<float>(s.at[0]), static_cast<float>(s.at[1]), static_cast<float>(s.at[2])};
    if (s.have && s.blocked && of(at)) {
        float to[3];
        loosethings::Along(was, t.pose, at, to);
        for (int i = 0; i < 3; ++i)
            s.at[i] += static_cast<double>(to[i]) - static_cast<double>(at[i]);
        Move(t, was, nullptr, s.n), Move(t, was, nullptr, s.way);
        if (h.have && h.what == ground::kMoving)
            Move(t, was, h.p, h.n);
        if (h.rode)
            Move(t, was, h.seat, h.pal);
        Drawn(t, was, h);
    }
    if (h.inWall && of(h.inP))
        Move(t, was, h.inP, h.inN);
}
// A ray of the solid world's (less origin), cast a moment ago: as it would meet the thing now.
inline void Seen(const loosethings::Known* k, const int* origin, solid::Ray& r) {
    if (!k || !r.have || !r.hit || r.what != ground::kMoving)
        return;
    float p[3];
    for (int i = 0; i < 3; ++i)
        p[i] = r.point[i] + static_cast<float>(origin[i]);
    for (const loosethings::Thing& t : k->of) {
        const float* const then = t.entity ? t.At(r.at) : nullptr;
        if (!then || !loosethings::InBox(t.low, t.high, then, p, 0.02f))
            continue;
        if (!std::memcmp(then, t.pose, sizeof(t.pose)))
            return;
        Move(t, then, p, r.normal);
        for (int i = 0; i < 3; ++i)
            r.point[i] = p[i] - static_cast<float>(origin[i]);
        return;
    }
}
// Which thing a ray met by a place (the world): the nearest of the hand's own rays that met something that moves. 0: none so near.
inline uint32_t Met(const palmflat::Hand& h, const float* place) {
    uint32_t best = 0;
    float least = 0.10f * 0.10f;
    for (const palmflat::Spot& s : h.spot) {
        if (s.state != palmflat::Spot::kMet || s.what != ground::kMoving || !s.entity)
            continue;
        const float d[3] = {s.point[0] - place[0], s.point[1] - place[1], s.point[2] - place[2]}, l = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        if (l < least)
            least = l, best = s.entity;
    }
    return best;
}
inline void Take(const loosethings::Known* k, palmflat::Hand& h) {
    if (k)
        for (const loosethings::Thing& t : k->of)
            Take(t, h);
}

}  // namespace loosefollow
