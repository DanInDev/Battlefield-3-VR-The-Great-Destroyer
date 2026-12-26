#pragma once
// What only the coarse shapes have (docs/research/landing.md). A prop has up to two shapes in the game's data: a coarse one that people run into, and a
// detail one that bullets hit, the one the mod's rays ask for. Of 1,393 props 315 have the coarse one alone: sandbags in walls, the metal shelf, the wall
// counter, the carrier's containers, the cardboard box, distant cars. A hand, a gun or a magazine goes through those.
//
// So such a ray is cast both ways, and the coarse answer counts only where there's no detail shape: coarse shapes are also ramps over stairs and boxes
// round a car, and there the detail is right. How that's told, of a coarse face met 6 cm or more before anything the detail ray met (Worth): five detail
// rays 1.5 m into the face, in its middle and 30 cm round it. What such a ray meets is
//   - this very prop (its own entity): it has a detail shape, and the coarse one is never used of it, however far off the drawn body it stands;
//   - another thing's, when the coarse shapes have a surface at that same place: the street under a sandbag, the wall behind a shelf: it tells nothing;
//   - else this prop's own detail surface, whose coarse shape is the face itself: a car's bonnet under its hull, the steps under a ramp.
// The middle ray meeting its own, or two of the others: the detail is right. (The entity alone can't say it: most props stand in the level's groups,
// hundreds of them one entity.)
// And a steep one counts with its top less than 1.2 m further up (a crate, a counter), or with nothing of its own 90 cm round it either (a container, a
// wall; not a window filled in the coarse shape). Only a mesh the level draws: one whose kind isn't known (the level's unseen walls) not at all, its top
// neither (a magazine would lie on the air over it; the floor the soldier himself stood on where no ray sees one is stood.h's).
// Pure: the caller casts (ground.cpp CastBoth, the game's thread; tools/landingtest.cpp, worlds of boxes).

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace coarseshape {

constexpr float kApart = 0.06f;     // m behind the coarse face: the detail's surface this near it is the same one
constexpr float kRound = 0.30f;     // m: the four detail rays round the place
constexpr float kWide = 0.90f;      // m: ... and round a high wall's
constexpr float kDeep = 1.50f;      // m: how far in they look
constexpr float kSame = 0.08f;      // m: the two shapes of one surface lie this near each other
constexpr float kUntold = 0.35f;    // m: whose it is not told by those rays: this far in it's another thing's
constexpr float kTop = 1.2f;        // m: the top of a steep one is this near over the place

struct Hit {
    bool hit = false;
    bool stop = false;              // the cast failed: nothing more to be cast (the caller keeps its own answer)
    float point[3] = {}, normal[3] = {}, along = 0.0f;
    uint32_t entity = 0;
    bool drawn = false;             // a mesh of the level's (static, a group of them, breakable, moving), not something unknown
    bool single = false;            // ... and its entity is that prop alone, not a group of them
};

// A floor he walks on himself whose two shapes lie near each other: the coarse one, a little over the detail's, is what he stands on and what the game's own dropped guns lie on (they're cast with
// 0x14), so what the mod puts down lies there too. The street outside Comrades' lobby has it 2 cm over the detail one, and the road as drawn is higher still: a gun let go of there lay in it to its
// middle, a magazine all but out of sight (2026-12-22, build 54). Only level, only at his own feet's height: a table's or a bonnet's box stands over what's drawn, and there the detail is right.
constexpr float kWalkLeast = 0.005f, kWalkMost = 0.04f, kWalkFlat = 0.97f, kWalkFeet = 0.30f;  // m, m, the normal's up, m
inline bool Walked(const Hit& detail, const Hit& coarse, float feet) {
    if (!detail.hit || !coarse.hit || detail.normal[1] < kWalkFlat || coarse.normal[1] < kWalkFlat)
        return false;
    const float up = coarse.point[1] - detail.point[1];
    return up >= kWalkLeast && up <= kWalkMost && std::fabs(coarse.point[1] - feet) <= kWalkFeet;  // (feet not a number: not known, no)
}

// Whether the coarse hit is worth a second look at all: it faces the ray, and the detail ray met nothing before it or right behind it.
// leastUp: its normal's up, no less (a ray down for a floor: 0.5; a thing's way: -0.3, no ceilings).
inline bool Worth(const Hit& detail, const Hit& coarse, const float* from, const float* to, float leastUp) {
    if (!coarse.hit || !coarse.entity || coarse.normal[1] < leastUp)
        return false;
    float into = 0.0f, off = 0.0f, alike = 0.0f;
    for (int i = 0; i < 3; ++i) {
        into += (to[i] - from[i]) * coarse.normal[i];
        off += (coarse.point[i] - detail.point[i]) * coarse.normal[i];
        alike += coarse.normal[i] * detail.normal[i];
    }
    if (into >= 0.0f)
        return false;               // (met from behind, from inside of it: nothing's told by that)
    // (Right behind it and facing another way: the ground met a finger's breadth inside a container.)
    return !detail.hit || (detail.along > coarse.along && (off >= kApart || alike < 0.7f));
}

// Whether it's the only surface there. cast(from, to, detail): a segment with the detail shapes, or the coarse ones. stop: a cast failed.
template <class CastFn>
bool Alone(const Hit& b, CastFn&& cast, bool& stop) {
    const float* n = b.normal;
    if (!b.drawn)
        return false;
    // Two ways across the face.
    float side[3] = {n[2], 0.0f, -n[0]}, l = std::sqrt(side[0] * side[0] + side[2] * side[2]);
    if (l < 0.1f)
        side[0] = 1.0f, side[2] = 0.0f, l = 1.0f;
    side[0] /= l, side[2] /= l;
    const float other[3] = {n[1] * side[2] - n[2] * side[1], n[2] * side[0] - n[0] * side[2], n[0] * side[1] - n[1] * side[0]};
    // What a detail ray into the face, beside its middle by u and v, says of whose surface there is.
    enum Says { kNothing, kOthers, kLevel, kOwn, kStop };
    const auto look = [&](float u, float v) {
        float from[3], to[3], under[3], past[3];
        for (int k = 0; k < 3; ++k) {
            const float on = b.point[k] + side[k] * u + other[k] * v;
            from[k] = on + n[k] * 0.10f, to[k] = on - n[k] * kDeep;
        }
        const Hit c = cast(from, to, true);
        if (c.stop)
            return kStop;
        if (!c.hit)
            return kNothing;
        if (b.single && c.entity == b.entity)
            return kOwn;
        const float in = c.along * (kDeep + 0.10f) - 0.10f;  // (how far behind the face)
        if (in < 0.04f)
            return kLevel;
        // The coarse shapes' own surface there? From inside this one's: what's met of its far sides (a board's underside) is passed.
        float at = 0.02f;
        for (int again = 0; again < 4; ++again) {
            const float reach = in + kSame - at;
            for (int k = 0; k < 3; ++k)
                under[k] = from[k] - n[k] * (0.10f + at), past[k] = under[k] - n[k] * reach;
            const Hit d = cast(under, past, false);
            if (d.stop)
                return kStop;
            if (!d.hit)
                return kOwn;
            const float met = at + d.along * reach;
            if (met > in - kSame)
                return kOthers;
            at = met + 0.01f;
        }
        return in > kUntold ? kOthers : kOwn;
    };
    const Says middle = look(0.0f, 0.0f);
    if (middle == kStop || middle == kOwn || middle == kLevel) {
        stop |= middle == kStop;
        return false;
    }
    int own = 0;
    for (int i = 0; i < 4; ++i) {
        const Says says = look(i == 0 ? kRound : i == 1 ? -kRound : 0.0f, i == 2 ? kRound : i == 3 ? -kRound : 0.0f);
        if (says == kStop) {
            stop = true;
            return false;
        }
        // (Level with the face, and nothing in its middle: a hole in a drawn wall. With another's surface behind it: a neighbour as high as it is.)
        own += says == kOwn ? (b.single ? 2 : 1) : says == kLevel && middle == kNothing;
        if (own >= 2)
            return false;
    }
    if (n[1] >= 0.5f)
        return true;
    // Steep: its top near, from over it and 5 cm in: a crate, a counter.
    const float to[3] = {b.point[0] - n[0] * 0.05f, b.point[1] - 0.05f, b.point[2] - n[2] * 0.05f}, from[3] = {to[0], b.point[1] + kTop, to[2]};
    const Hit c = cast(from, to, false);
    if (c.stop) {
        stop = true;
        return false;
    }
    if (c.hit && c.normal[1] >= 0.5f && c.entity == b.entity)
        return true;
    // Higher: a container, a wall. Not a window in a drawn wall: nothing of its own near it, 90 cm round.
    for (int i = 0; i < 4; ++i) {
        const Says says = look(i == 0 ? kWide : i == 1 ? -kWide : 0.0f, i == 2 ? kWide : i == 3 ? -kWide : 0.0f);
        stop |= says == kStop;
        if (says == kStop || says == kOwn || says == kLevel)
            return false;
    }
    return true;
}

}  // namespace coarseshape
