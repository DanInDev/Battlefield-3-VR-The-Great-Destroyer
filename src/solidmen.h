#pragma once
// The gun and the hands at other men: held at their drawn bodies (menshape.h), wherever they stand, kneel, walk or lie. weapon.txt "solidmen 0/1", 1 with no line.
//
// Till now a man was the physics' one upright body, thicker than he is: in the game on 2026-12-23 the gun stopped 13 to 23 cm before a comrade's vest, its muzzle in the air. And nothing that
// followed him: he walked into it and the gun jumped 8 to 13 cm in a picture.
//
// The rule (Step), for the gun and for each free hand alike. What's held is a cloud of points on it, each with its thickness. Every picture:
//   1. It starts from where it was drawn, taken along with the part of him it lay on.
//   2. It goes from there toward where the hand has it (or the world's walls), in steps of kStep, turned as the hand turns it; after each it's put out of him by the shortest way. So it can't
//      be through him between two pictures, it slides round him by itself, and it's never further from the hand than he makes it.
//   3. No faster toward the hand than the hand itself goes, he goes, and kCatches more: no leap when he steps away.
//   4. The hand is free on his other side and he's between: it goes round him (kRoundAfter, then kRounds); if that takes too long, it's let go of and goes home (kGoesHome).
//      He walks into it and it's kPressed off the hand: aside of him at once, not back on with him.
//   5. A wall has the last word: where he and a wall both have the place, it's out of the wall.
// He is never stopped nor moved by it, and the player neither: only what's drawn.
//   solidmen 0: as before, the physics' body.
//
// Pure, header only. Test: tools/closementest.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "menshape.h"
#include "solidmenword.h"

namespace solidmen {

// ---- Numbers ----
constexpr int kMen = 3;               // the nearest, no more
constexpr int kPoints = 240;          // of a gun with both hands on it (solidmenrun.cpp: 1 + 180 + 2 x 28); a hand alone has 28
constexpr float kStep = 0.02f;        // m: of the way at a time
constexpr int kStepsMost = 14, kTries = 7;
constexpr float kGap = 0.002f;        // m: kept before him (a hair, so it isn't in him by the table's own error)
constexpr float kCatches = 0.024f, kQuickens = 0.012f;  // m a picture (at 72): toward the hand, over what the hand and he do; come to that by so much more a picture
constexpr float kRoundHim = 0.036f;   // ... going round him
constexpr float kLies = 0.010f;       // m: on him, no further off than this, it goes along him as the hand goes
constexpr float kOwn = 0.007f, kSlopes = 0.10f, kSlopesAll = 0.40f;  // m a picture (at 72): ... and of itself toward the hand: none with that to the side by this share of how far off it is, all of it by that
constexpr float kTrembles = 0.0015f, kLeads = 0.3f;  // m: a step back by the way it came, more than this, is none while the hand and he do less than that share of it and where it was will do
constexpr float kOwnMore = 0.0015f;   // m a picture (at 72): ... and so much more than what it got on by the picture before: in a fold of him, with nowhere to go, it doesn't try all of that again and again
constexpr float kSettles = 0.010f;    // m a picture (at 72): down onto him where he gives way under it
constexpr float kOutFor = 0.06f, kOutBy = 0.03f;  // s, m: his way out where it lies, taken over so long and so far on: the fold of a sleeve doesn't turn it aside
constexpr float kAbout = 0.012f;      // m: ... of all of it that's no further off him than the nearest of it by this
constexpr float kLeap = 0.35f;        // m in a picture: he's been put elsewhere, or snapped round: afresh from the hand
constexpr float kRoundAfter = 0.05f, kRounds = 0.7f, kGoesHome = 0.15f;  // seconds
constexpr float kPressed = 0.2f, kComes = 0.2f;  // m off the hand, m/s: he walks into it and it's so far back: aside of him, not on back with him
constexpr float kFurthest = 0.70f;    // m off the hand: let go of
constexpr float kTouch = 0.006f;      // m: this near he has it
constexpr float kHandComes = 0.08f, kHandRate = 0.014f;  // m; m a picture (at 72): a hand that comes onto a gun pressed on him makes its own room so fast, not in one leap

struct Men {
    int n = 0;
    menshape::Body man[kMen];
};
struct Cloud {
    int n = 0, hand[2] = {};                         // hand: so many of the last of them are the left hand's on the gun, and after those the right's; the rest is the gun
    float at[kPoints][3] = {}, thick[kPoints] = {};  // from the anchor, the world's axes
    float reach = 0.0f;                              // the furthest of them
    void Done() {
        reach = 0.0f;
        for (int i = 0; i < n; ++i)
            reach = std::fmax(reach, std::sqrt(at[i][0] * at[i][0] + at[i][1] * at[i][1] + at[i][2] * at[i][2]) + thick[i]);
    }
};
struct Held {
    bool have = false;
    int n = 0, hand[2] = {};
    float comes[2] = {};                // m: a hand come onto the gun just now: so much of its thickness still left out
    float drawn[3] = {}, goal[3] = {};  // the anchor as drawn, and where it was to be, the picture before
    float at[kPoints][3] = {};          // the cloud then
    bool touches = false;
    uint32_t man = 0;
    int part = 0;
    float where[3] = {}, normal[3] = {};
    float stuck = 0.0f, round = 0.0f, home = 0.0f;  // seconds: he's been between; gone round him; left of the way home
    float axis[3] = {};
    float out[3] = {};                  // the way out of him where it lies, over the last few pictures
    float pace = 0.0f;                  // m a picture (at 72): what it went of itself the picture before
    float along = 0.0f, side[3] = {};   // ... along him, lying on him: how much of that got it nearer, and which way
    float went[3] = {};                 // ... its last step on him that was one
    bool off = false;                   // let go of till the hand's out of him
    float need = 0.0f;                  // m: how far off the hand he holds it, this picture (the log's)
};

inline float Length(const float* a) {
    return std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
}
inline float Dot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
inline void Cross(const float* a, const float* b, float* o) {
    o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0];
}

// The parts of the men that a cloud at x, and on its way to goal, can come to; and how far off each of its points is known to be at the least.
class Near {
public:
    // was: the cloud as it was turned the picture before (null: as now), between which it's looked at too.
    Near(const Men& men, const Cloud& cloud, const float (*was)[3], const float* x, const float* goal) : men_(men), cloud_(cloud), groups_((cloud.n + kGroup - 1) / kGroup) {
        const float mid[3] = {0.5f * (x[0] + goal[0]), 0.5f * (x[1] + goal[1]), 0.5f * (x[2] + goal[2])};
        const float way[3] = {goal[0] - x[0], goal[1] - x[1], goal[2] - x[2]};
        const float reach = cloud.reach + 0.5f * Length(way) + 0.05f;
        for (int m = 0; m < men.n; ++m) {
            const menshape::Body& b = men.man[m];
            const float d[3] = {b.centre[0] - mid[0], b.centre[1] - mid[1], b.centre[2] - mid[2]};
            if (!b.tables || Length(d) > b.reach + reach)
                continue;
            for (int p = 0; p < menshape::kParts && n_ < kMost; ++p) {
                const menshape::Part& q = b.part[p];
                const float r = b.tables->reach[p], half = 0.5f * menshape::kStretch[p].length;
                if (!(r > 0.0f))
                    continue;
                float to[3];
                for (int i = 0; i < 3; ++i)
                    to[i] = q.a[i] + q.u[i] * half - mid[i];
                if (Length(to) > r + half + reach)
                    continue;
                One& o = of_[n_++];
                o.man = m, o.part = p, o.radius = r, o.half = half;
                std::memcpy(o.way, q.u, sizeof(o.way));
                for (int i = 0; i < 3; ++i)
                    o.mid[i] = q.a[i] + q.u[i] * half;
                for (int g = 0; g < groups_; ++g)
                    o.all[g] = -1.0f, o.owes[g] = 1e6f;  // (nothing known of its points yet)
                for (int i = 0; i < cloud.n; ++i)
                    o.least[i] = -1.0f;
            }
        }
        if (!n_)
            return;
        // (Each eight points one after another in a ball: about their middle, as far as the furthest of them is, turned either way or between.)
        for (int g = 0; g < groups_; ++g) {
            ball_[g] = 0.0f;
            for (const float (*at)[3] : {cloud.at, was ? was : cloud.at}) {
                float c[3];
                Middle(at, g, c);
                for (int i = g * kGroup; i < Last(g); ++i) {
                    const float d[3] = {at[i][0] - c[0], at[i][1] - c[1], at[i][2] - c[2]};
                    ball_[g] = std::fmax(ball_[g], Length(d) + cloud.thick[i]);
                }
            }
        }
    }
    bool None() const { return n_ == 0; }
    // The deepest of the cloud's points at x (at: the cloud, from the anchor): how far it is out of him (negative: in). gone: how far any of them has moved since the last call.
    float Deepest(const float (*at)[3], const float* x, float gone, float* normal, float* where, int* man, int* part) {
        float best = 1e9f, n[3];
        int bi = -1;
        const One* bo = nullptr;
        gone *= 1.6f;  // (the table's distance isn't quite one: over a steep place it changes faster than he who crosses it)
        for (int k = 0; k < n_; ++k) {
            One& o = of_[k];
            const menshape::Body& b = men_.man[o.man];
            for (int g = 0; g < groups_; ++g) {
            o.owes[g] += gone, o.all[g] -= gone;
            if (o.all[g] > kTouch)
                continue;
            {
                float c[3];
                Middle(at, g, c);
                const float d[3] = {x[0] + c[0] - o.mid[0], x[1] + c[1] - o.mid[1], x[2] + c[2] - o.mid[2]}, along = Dot(d, o.way), side = Dot(d, d) - along * along, past = menshape::Most(std::fabs(along) - o.half, 0.0f);
                if (const float off = std::sqrt(menshape::Most(side, 0.0f) + past * past) - o.radius - ball_[g]; off > 0.03f) {
                    o.all[g] = off;
                    continue;
                }
            }
            const float owes = o.owes[g];
            float all = 1e9f;
            o.owes[g] = 0.0f;
            for (int i = g * kGroup, last = Last(g); i < last; ++i, all = menshape::Least(all, o.least[i - 1])) {
                float& least = o.least[i];
                least -= owes;
                if (least > 0.0f && (least > best || least > kTouch))
                    continue;
                const float p[3] = {x[0] + at[i][0], x[1] + at[i][1], x[2] + at[i][2]};
                // (By the stretch's own line first: the table only where that could be near.)
                const float d[3] = {p[0] - o.mid[0], p[1] - o.mid[1], p[2] - o.mid[2]}, along = Dot(d, o.way), side = Dot(d, d) - along * along, past = menshape::Most(std::fabs(along) - o.half, 0.0f);
                const float off = std::sqrt(menshape::Most(side, 0.0f) + past * past) - o.radius - cloud_.thick[i];
                if (off > 0.03f) {
                    least = off;
                    best = menshape::Least(best, menshape::Most(off, 0.03f));
                    continue;
                }
                const float is = menshape::FromPart(b, o.part, p, 0.25f, nullptr) - cloud_.thick[i];
                least = menshape::Least(is, 0.2f);
                if (is < best)
                    best = is, bi = i, bo = &o;
            }
            o.all[g] = all;
            }
        }
        if (bi < 0)
            return best;
        if (normal || where) {
            const float p[3] = {x[0] + at[bi][0], x[1] + at[bi][1], x[2] + at[bi][2]};
            menshape::FromPart(men_.man[bo->man], bo->part, p, 0.25f, n);
            for (int i = 0; i < 3; ++i) {
                if (normal)
                    normal[i] = n[i];
                if (where)
                    where[i] = p[i] - n[i] * cloud_.thick[bi];
            }
        }
        if (man)
            *man = bo->man;
        if (part)
            *part = bo->part;
        return best;
    }

    // The way out of him for all of the cloud at x that lies about on him (nearest: what Deepest just said there): each place's own way, the nearer the more. False: nothing of it.
    bool About(const float (*at)[3], const float* x, float nearest, float* out) const {
        float sum[3] = {};
        const float lim = nearest + kAbout;
        for (int k = 0; k < n_; ++k) {
            const One& o = of_[k];
            const menshape::Body& b = men_.man[o.man];
            for (int g = 0; g < groups_; ++g) {
                if (o.all[g] > lim)
                    continue;
                for (int i = g * kGroup, last = Last(g); i < last; ++i) {
                    if (o.least[i] - o.owes[g] > lim)
                        continue;
                    const float p[3] = {x[0] + at[i][0], x[1] + at[i][1], x[2] + at[i][2]};
                    float n[3];
                    const float is = menshape::FromPart(b, o.part, p, 0.25f, n) - cloud_.thick[i];
                    if (!(is < lim))
                        continue;
                    const float say = menshape::Least(1.0f - (is - nearest) / kAbout, 1.0f);
                    for (int j = 0; j < 3; ++j)
                        sum[j] += n[j] * say * say;
                }
            }
        }
        const float size = Length(sum);
        if (!(size > 1e-4f))
            return false;
        for (int j = 0; j < 3; ++j)
            out[j] = sum[j] / size;
        return true;
    }

private:
    static constexpr int kMost = 24, kGroup = 8, kGroups = (kPoints + kGroup - 1) / kGroup;
    int Last(int g) const { return (g + 1) * kGroup < cloud_.n ? (g + 1) * kGroup : cloud_.n; }
    void Middle(const float (*at)[3], int g, float* c) const {
        c[0] = c[1] = c[2] = 0.0f;
        const int last = Last(g);
        for (int i = g * kGroup; i < last; ++i)
            c[0] += at[i][0], c[1] += at[i][1], c[2] += at[i][2];
        const float each = 1.0f / static_cast<float>(last - g * kGroup);
        c[0] *= each, c[1] *= each, c[2] *= each;
    }
    struct One {
        int man = 0, part = 0;
        float mid[3] = {}, way[3] = {}, half = 0.0f, radius = 0.0f, least[kPoints], all[kGroups], owes[kGroups];
    };
    const Men& men_;
    const Cloud& cloud_;
    One of_[kMost];
    int n_ = 0, groups_ = 0;
    float ball_[kGroups];
};

struct Touching {
    bool touches;
    uint32_t man;
    int part;
    float where[3], normal[3];
};
inline Touching Touch(const Held& h) {
    return {h.touches, h.man, h.part, {h.where[0], h.where[1], h.where[2]}, {h.normal[0], h.normal[1], h.normal[2]}};
}
inline void Touch(Held& h, const Touching& t) {
    h.touches = t.touches, h.man = t.man, h.part = t.part;
    std::memcpy(h.where, t.where, sizeof(h.where)), std::memcpy(h.normal, t.normal, sizeof(h.normal));
}

// Out of him by the shortest way, from where x is. What's left in him (0: none), and the last thing it was put out of in h.
inline float Out(Near& near_, const float (*at)[3], float* x, float gone, Held& h, const Men& men) {
    float normal[3], where[3], d = 1e9f;
    int man = 0, part = 0;
    for (int k = 0; k < kTries; ++k) {
        d = near_.Deepest(at, x, gone, normal, where, &man, &part);
        if (d < kTouch) {
            h.touches = true, h.man = men.man[man].id, h.part = part;
            std::memcpy(h.where, where, sizeof(where)), std::memcpy(h.normal, normal, sizeof(normal));
        }
        if (d >= kGap - 0.0005f || k == kTries - 1)
            break;
        // (Far in him, put there by himself, a step at a time: he has more than one way out.)
        gone = std::fmin(kGap - d, 0.05f);
        for (int i = 0; i < 3; ++i)
            x[i] += normal[i] * gone;
    }
    return std::fmax(-d, 0.0f);
}

// Onto him from x along out: off him as far as it's in him, and down on him by down at the most where it's off him. What's left in him, and what it lies on in h (touches false: nothing there).
inline float Settle(Near& near_, const float (*at)[3], float* x, const float* out, float gone, float down, Held& h, const Men& men) {
    float normal[3] = {}, where[3] = {}, d = 1e9f, up = 0.0f;
    int man = 0, part = 0;
    h.touches = false;
    for (int k = 0; k < kTries; ++k) {
        d = near_.Deepest(at, x, gone, normal, where, &man, &part);
        const bool known = d < 0.03f;
        if (known && d < kTouch) {
            h.touches = true, h.man = men.man[man].id, h.part = part;
            std::memcpy(h.where, where, sizeof(where)), std::memcpy(h.normal, normal, sizeof(normal));
        }
        const float need = kGap - d;
        if (std::fabs(need) < 0.0005f || k == kTries - 1 || (need < 0.0f && up <= -down + 1e-5f))
            break;
        const float slope = known ? Dot(normal, out) : 1.0f;
        float by = 0.0f;
        if (need > 0.0f && slope < 0.35f) {  // (against the side of something on him: off that by its own way)
            by = std::fmin(need, 0.05f);
            for (int i = 0; i < 3; ++i)
                x[i] += normal[i] * by;
        } else {
            by = need > 0.0f ? std::fmin(need / slope, 0.05f) : std::fmax(known ? need * 0.9f / std::fmax(slope, 0.5f) : -down, -down - up);
            up += by;
            for (int i = 0; i < 3; ++i)
                x[i] += out[i] * by;
        }
        gone = std::fabs(by);
    }
    return std::fmax(-d, 0.0f);
}

// The cloud as it was the picture before, place for place as this one's are: the gun and each hand by themselves, since a hand comes onto the gun and off it. One that wasn't there: as now.
inline void AsBefore(Held& h, const Cloud& c) {
    if (h.n == c.n && h.hand[0] == c.hand[0] && h.hand[1] == c.hand[1])
        return;
    float was[kPoints][3];
    std::memcpy(was, c.at, sizeof(float) * 3 * static_cast<size_t>(c.n));
    const int size[3] = {c.n - c.hand[0] - c.hand[1], c.hand[0], c.hand[1]}, had[3] = {h.n - h.hand[0] - h.hand[1], h.hand[0], h.hand[1]};
    for (int k = 0, to = 0, from = 0; k < 3; to += size[k], from += had[k], ++k)
        if (size[k] == had[k])
            std::memcpy(was[to], h.at[from], sizeof(float) * 3 * static_cast<size_t>(size[k]));
    std::memcpy(h.at, was, sizeof(float) * 3 * static_cast<size_t>(c.n));
}

// A hand's walls: the faces the world has it at. off (from the hand, the world's axes) stays at least so far along each.
struct Faces {
    struct One {
        float normal[3], least;
    } of[3];
    int n = 0;
    void Add(const float* normal, float least) {
        if (n < 3)
            std::memcpy(of[n].normal, normal, sizeof(of[n].normal)), of[n++].least = least;
    }
    // A plane a ray met (point: from the anchor) for a cloud there, never further out than the world itself has it (push).
    void Plane(const float* normal, const float* point, const Cloud& c, const float* push) {
        float least = -1e9f;
        const float at = Dot(point, normal);
        for (int i = 0; i < c.n; ++i)
            least = std::fmax(least, at + c.thick[i] - Dot(c.at[i], normal));
        Add(normal, std::fmin(least, Dot(push, normal)));
    }
    bool operator()(float* off) const {
        bool moved = false;
        for (int k = 0; k < n; ++k)
            if (const float is = Dot(off, of[k].normal); is < of[k].least - 0.0005f) {
                for (int i = 0; i < 3; ++i)
                    off[i] += of[k].normal[i] * (of[k].least - is);
                moved = true;
            }
        return moved;
    }
};

// The world's part of it: puts a push (from the hand, the world's axes) out of the walls known; true: it moved it. None in Step's default.
struct NoWalls {
    bool operator()(float*) const { return false; }
};

// One thing for this picture. anchor: where the hand has it; push: how far the world's walls put it off that; cloud as the hand turns it. extra: how much further he does. False: nothing (extra 0).
// (The cloud's own: a hand just come onto the gun is thinner in it for a moment.)
template <class Walls = NoWalls>
bool Step(const Men& men, Cloud& cloud, const float* anchor, const float* push, float dt, Held& h, float* extra, const Walls& walls = Walls()) {
    extra[0] = extra[1] = extra[2] = 0.0f;
    h.need = 0.0f;
    float goal[3] = {anchor[0] + push[0], anchor[1] + push[1], anchor[2] + push[2]}, came[3], x[3];
    for (int i = 0; i < 3; ++i)
        came[i] = goal[i] - h.goal[i];
    const auto keep = [&](const float* at) {
        h.have = true, h.n = cloud.n, h.hand[0] = cloud.hand[0], h.hand[1] = cloud.hand[1];
        std::memcpy(h.goal, goal, sizeof(goal)), std::memcpy(h.drawn, at, sizeof(goal));
        std::memcpy(h.at, cloud.at, sizeof(float) * 3 * static_cast<size_t>(cloud.n));
    };
    const bool afresh = !h.have || !(Length(came) < kLeap);
    const float dtAt = std::fmin(std::fmax(dt, 0.0f), 0.1f), pictures = std::fmin(dtAt * 72.0f, 3.0f);
    if (afresh) {
        h = Held{}, std::memcpy(x, goal, sizeof(x));
    } else {
        std::memcpy(x, h.drawn, sizeof(x));
        for (int s = 0, last = cloud.n; s < 2; ++s) {
            h.comes[s] = !cloud.hand[s] ? 0.0f : !h.hand[s] ? kHandComes : std::fmax(h.comes[s] - kHandRate * pictures, 0.0f);
            const int first = s ? last - cloud.hand[1] : last - cloud.hand[1] - cloud.hand[0];
            for (int i = first; h.comes[s] > 0.0f && i < first + cloud.hand[s]; ++i)
                cloud.thick[i] -= h.comes[s];
        }
        AsBefore(h, cloud);
    }
    // 1. With the part of him it lay on.
    float his = 0.0f, with[3] = {};
    if (h.touches)
        for (int m = 0; m < men.n; ++m)
            if (men.man[m].id == h.man && men.man[m].moved) {
                float by[3];
                menshape::Goes(men.man[m], h.part, h.where, by);
                his = Length(by);
                if (his < 0.3f)
                    for (int i = 0; i < 3; ++i)
                        x[i] += by[i], with[i] = by[i];
                break;
            }
    Near near_(men, cloud, afresh ? nullptr : h.at, x, goal);
    if (near_.None()) {
        // (No man near it: home, no faster than ever.)
        h.touches = h.off = false, h.stuck = h.round = h.home = 0.0f;
        const float left[3] = {goal[0] - x[0], goal[1] - x[1], goal[2] - x[2]}, far_ = Length(left);
        h.pace = std::fmin(kCatches, h.pace + kQuickens * pictures);
        const float may = Length(came) + his + h.pace * pictures;
        const float share = far_ > may ? may / far_ : 1.0f;
        for (int i = 0; i < 3; ++i)
            x[i] = share < 1.0f ? x[i] + left[i] * share : goal[i];
        if (!(share < 1.0f))
            h.pace = 0.0f;
        keep(x);
        for (int i = 0; i < 3; ++i)
            extra[i] = x[i] - goal[i];
        return share < 1.0f;
    }
    const bool touched = h.touches;
    const float normalWas[3] = {h.normal[0], h.normal[1], h.normal[2]}, from[3] = {x[0], x[1], x[2]};
    h.touches = false;
    float at[kPoints][3];
    // Let go of: home over kGoesHome, through him if it must be; held again once the hand is out of him.
    if (h.off) {
        const bool out = near_.Deepest(cloud.at, goal, 0.0f, nullptr, nullptr, nullptr, nullptr) > 0.0f;
        const float share = h.home > dtAt ? dtAt / h.home : 1.0f;
        for (int i = 0; i < 3; ++i)
            x[i] += (goal[i] - x[i]) * share;
        h.home = std::fmax(h.home - dtAt, 0.0f);
        h.off = !(out && h.home <= 0.0f);
        keep(x);
        for (int i = 0; i < 3; ++i)
            extra[i] = x[i] - goal[i];
        return Length(extra) > 0.0f;
    }
    // 2 and 3. Toward the hand, turned with it.
    float turned = 0.0f;
    if (!afresh)
        for (int i = 0; i < cloud.n; ++i) {
            const float d[3] = {cloud.at[i][0] - h.at[i][0], cloud.at[i][1] - h.at[i][1], cloud.at[i][2] - h.at[i][2]};
            turned = std::fmax(turned, Dot(d, d));
        }
    turned = std::sqrt(turned);
    float left[3] = {goal[0] - x[0], goal[1] - x[1], goal[2] - x[2]};
    const float far_ = Length(left);
    const bool rounds = h.round > 0.0f && touched;
    const float led = Length(came) + turned + his;  // what the hand and he do in this picture
    const float may = led + (rounds ? kRoundHim : std::fmin(kCatches, h.pace + kQuickens * pictures)) * pictures;  // all the way it goes in this picture, however that winds
    const int steps = far_ > 1e-5f || turned > 1e-5f ? static_cast<int>(std::fmin(std::ceil(may / kStep), static_cast<float>(kStepsMost))) : 0;
    const float each = steps ? may / static_cast<float>(steps) : 0.0f, turn = steps ? turned / static_cast<float>(steps) : 0.0f;
    float gone = 0.0f, inHim = 0.0f, own = 0.0f;
    if (afresh || !steps)
        inHim = Out(near_, cloud.at, x, 0.0f, h, men);
    if (rounds)
        std::memcpy(h.normal, normalWas, sizeof(normalWas)), h.touches = true;
    // Lying on him with the hand behind his surface: along him as the hand goes over him, a little of itself to where the hand is, and always down on him: no hanging at a fold and hopping over it.
    bool lies = false;
    if (steps && touched && !rounds && Dot(left, h.out) < 0.0f && near_.Deepest(h.at, x, 0.0f, nullptr, nullptr, nullptr, nullptr) < kLies) {
        float over[3];
        const float rel[3] = {came[0] - with[0], came[1] - with[1], came[2] - with[2]}, up = Dot(rel, h.out);
        for (int i = 0; i < 3; ++i)
            over[i] = rel[i] - h.out[i] * up, left[i] -= over[i];
        const float all = Length(left), into = Dot(left, h.out);
        float side[3], toward[3] = {x[0], x[1], x[2]};
        bool nearer = false;
        for (int i = 0; i < 3; ++i)
            side[i] = left[i] - h.out[i] * into;
        if (const float size = Length(side); all > 1e-5f && size > 1e-5f) {
            // (Turned round since: from slow again, or it goes to and fro over a fold, picture by picture.)
            own = std::fmin(kOwn, h.along * std::fmax(Dot(side, h.side) / size, 0.0f) + kOwnMore) * pictures * std::fmin(std::fmax((size / all - kSlopes) / (kSlopesAll - kSlopes), 0.0f), 1.0f);
            const float by = std::fmin(own, size) / size;
            for (int i = 0; i < 3; ++i)
                side[i] /= size, over[i] += side[i] * by * size, toward[i] = x[i] + over[i] - side[i] * by * size;
            nearer = true;
        }
        const float toHim[3] = {side[0], side[1], side[2]};
        if (nearer)
            std::memcpy(h.side, side, sizeof(h.side));
        const float went = Length(over);
        const int parts = static_cast<int>(std::fmin(std::fmax(std::ceil((went + turned) / kStep), 1.0f), static_cast<float>(kStepsMost)));
        const float share = 1.0f / static_cast<float>(parts), down = kSettles * pictures * share + 0.5f * went * share;
        lies = true;
        for (int k = 1; k <= parts; ++k) {
            const float was[3] = {x[0], x[1], x[2]};
            for (int i = 0; i < 3; ++i)
                x[i] += over[i] * share;
            const float (*now)[3] = cloud.at;
            if (k < parts) {
                now = at;
                for (int i = 0; i < cloud.n; ++i)
                    for (int j = 0; j < 3; ++j)
                        at[i][j] = h.at[i][j] + (cloud.at[i][j] - h.at[i][j]) * share * static_cast<float>(k);
            }
            inHim = Settle(near_, now, x, h.out, (went + turned) * share, down, h, men);
            if (inHim > kGap) {
                // (No way out along that: by the shortest there is.)
                inHim = Out(near_, now, x, 0.0f, h, men);
                if (inHim > kGap) {
                    const float back[3] = {x[0] - was[0], x[1] - was[1], x[2] - was[2]};
                    std::memcpy(x, was, sizeof(was));
                    inHim = Out(near_, cloud.at, x, Length(back) + turned, h, men);
                    break;
                }
            }
            if (!h.touches)
                continue;
            const float new_ = 1.0f - std::exp(-(went * share / kOutBy + dtAt * share / kOutFor));
            float n[3], about[3] = {h.normal[0], h.normal[1], h.normal[2]};
            near_.About(now, x, near_.Deepest(now, x, 0.0f, nullptr, nullptr, nullptr, nullptr), about);
            for (int i = 0; i < 3; ++i)
                n[i] = h.out[i] + (about[i] - h.out[i]) * new_;
            if (const float size = Length(n); size > 0.1f)
                for (int i = 0; i < 3; ++i)
                    h.out[i] = n[i] / size;
        }
        const float got[3] = {x[0] - toward[0], x[1] - toward[1], x[2] - toward[2]};
        h.along = nearer && pictures > 0.0f ? std::fmin(std::fmax(Dot(got, toHim) / pictures, 0.0f), kOwn) : 0.0f;
        // (In a fold of him, his neck and his shoulder, it went to and fro between the two by 8 mm, picture by picture, under a hand held still.)
        const float step[3] = {x[0] - from[0], x[1] - from[1], x[2] - from[2]}, size = Length(step);
        if (size > kTrembles && led < kLeads * size && Dot(step, h.went) < -0.5f * size * Length(h.went)) {
            Held stays = h;
            float stay[3] = {from[0], from[1], from[2]};
            const float in = Settle(near_, cloud.at, stay, h.out, size, 0.0f, stays, men);
            const float by[3] = {stay[0] - from[0], stay[1] - from[1], stay[2] - from[2]};
            if (in <= kGap && stays.touches && Length(by) < kLeads * size)
                h = stays, std::memcpy(x, stay, sizeof(stay)), inHim = in;
        } else if (size > kTrembles) {
            std::memcpy(h.went, step, sizeof(step));
        }
    } else {
        h.along = 0.0f;
    }
    for (int k = 1; k <= steps && !lies; ++k) {
        const float share = static_cast<float>(k) / static_cast<float>(steps), was[3] = {x[0], x[1], x[2]};
        const bool last = k == steps;
        for (int i = 0; i < 3; ++i)
            left[i] = goal[i] - x[i];
        const float all = Length(left);
        float way[3] = {};
        if (gone < may && rounds && h.touches && Dot(left, h.normal) < -0.15f * all) {
            Cross(h.axis, h.normal, way);  // 4. Round him: along him, always the same way, till the hand is before it and not behind him.
        } else if (gone < may && all > 0.0f) {
            // (Against him: the part of the way that goes into him left out, so the rest of it is made good along him.)
            const float into = h.touches ? std::fmin(Dot(left, h.normal), 0.0f) : 0.0f;
            for (int i = 0; i < 3; ++i)
                way[i] = left[i] - h.normal[i] * into * 0.9f;
        }
        const float size = Length(way), by = std::fmin(rounds ? each : std::fmin(each, size), all);
        const bool there = !rounds && !h.touches && each >= all;
        for (int i = 0; i < 3 && size > 1e-6f; ++i)
            x[i] = there ? goal[i] : x[i] + way[i] / size * by;
        const float (*now)[3] = cloud.at;
        if (!last) {
            now = at;
            for (int i = 0; i < cloud.n; ++i)
                for (int j = 0; j < 3; ++j)
                    at[i][j] = h.at[i][j] + (cloud.at[i][j] - h.at[i][j]) * share;
        }
        const float moved[3] = {x[0] - was[0], x[1] - was[1], x[2] - was[2]};
        const Touching before = Touch(h);
        h.touches = false;
        const float step = Length(moved);
        inHim = Out(near_, now, x, step + turn, h, men);
        float net[3] = {x[0] - was[0], x[1] - was[1], x[2] - was[2]};
        if (step > 0.0f && (inHim > kGap || Length(net) > 1.3f * step + 2.0f * turn + 0.004f)) {
            // (Nowhere to go there but through him, or a long way round: it stays where it was, turned.)
            const float back = Length(net);
            std::memcpy(x, was, sizeof(was));
            h.touches = false;
            inHim = Out(near_, now, x, back, h, men);
            if (!h.touches)
                Touch(h, before);
            for (int i = 0; i < 3; ++i)
                net[i] = x[i] - was[i];
        }
        gone += Length(net);
    }
    if (!lies && h.touches) {  // (come onto him just now)
        std::memcpy(h.out, h.normal, sizeof(h.out));
        near_.About(cloud.at, x, near_.Deepest(cloud.at, x, 0.0f, nullptr, nullptr, nullptr, nullptr), h.out);
    }
    // 5. The walls.
    bool walled = false;
    for (int k = 0; k < 2; ++k) {
        float off[3] = {x[0] - anchor[0], x[1] - anchor[1], x[2] - anchor[2]};
        const float was[3] = {off[0], off[1], off[2]};
        if (!walls(off))
            break;
        walled = true;
        const float by[3] = {off[0] - was[0], off[1] - was[1], off[2] - was[2]};
        for (int i = 0; i < 3; ++i)
            x[i] = anchor[i] + off[i];
        if (k == 0)
            inHim = Out(near_, cloud.at, x, Length(by), h, men);
    }
    // (Between him and a wall there's no room for it, and the way out of both is far: no leap there, it goes no faster than ever, in him meanwhile.)
    if (const float net[3] = {x[0] - from[0], x[1] - from[1], x[2] - from[2]}; walled && Length(net) > may) {
        float off[3];
        for (int i = 0; i < 3; ++i)
            off[i] = from[i] + net[i] * may / Length(net) - anchor[i];
        walls(off);
        for (int i = 0; i < 3; ++i)
            x[i] = anchor[i] + off[i];
    }
    for (int i = 0; i < 3; ++i)
        left[i] = goal[i] - x[i];
    const float still = Length(left);
    h.need = still;
    {
        const float net[3] = {x[0] - from[0], x[1] - from[1], x[2] - from[2]};
        h.pace = !lies && still > 1e-5f && pictures > 0.0f ? std::fmin(std::fmax(Length(net) - led, 0.0f) / pictures, kCatches) : 0.0f;
    }
    // Is he between it and a hand that's free of him? Then round him.
    if (h.touches && still > 0.03f) {
        const float ahead = Dot(left, h.normal) / still;
        const bool closer = far_ - still > (lies ? std::fmax(0.3f * own, 0.0005f) : 0.004f);
        const bool comes = his > kComes * dtAt && still > kPressed;  // (he walks into it)
        if (ahead > -0.15f) {
            h.stuck = 0.0f;
            if (rounds)
                h.round = 0.0f;
        } else if (comes && !rounds) {
            // Aside: level, off his middle.
            const float up[3] = {0.0f, 1.0f, 0.0f};
            float level[3], off[3] = {left[0] / still, 0.0f, left[2] / still};
            Cross(up, h.normal, level);
            for (int m = 0; m < men.n; ++m)
                if (men.man[m].id == h.man)
                    for (int i = 0; i < 3; ++i)
                        off[i] = off[i] * 0.1f + h.where[i] - men.man[m].centre[i];
            const float side = Dot(level, off) >= 0.0f ? 1.0f : -1.0f;
            for (int i = 0; i < 3; ++i)
                h.axis[i] = up[i] * side;
            h.round = 1e-4f;
        } else if (rounds && his > kComes * dtAt) {
            h.round += dtAt;
        } else if (rounds || !closer) {
            float (*const same)[3] = const_cast<float(*)[3]>(cloud.at);
            Near there(men, cloud, nullptr, goal, goal);
            const bool free = there.None() || there.Deepest(same, goal, 0.0f, nullptr, nullptr, nullptr, nullptr) > kGap;
            if (!free)
                h.stuck = h.round = 0.0f;
            else if (rounds)
                h.round += dtAt;
            else if ((h.stuck += dtAt) > kRoundAfter) {
                // The way round: level, on the side of him the hand is.
                const float up[3] = {0.0f, std::fabs(h.normal[1]) > 0.8f ? 0.0f : 1.0f, std::fabs(h.normal[1]) > 0.8f ? 1.0f : 0.0f};
                float level[3];
                Cross(up, h.normal, level);
                const float side = Dot(level, left) >= 0.0f ? 1.0f : -1.0f;
                for (int i = 0; i < 3; ++i)
                    h.axis[i] = up[i] * side;
                h.round = 1e-4f;
            }
        }
    } else {
        h.stuck = h.round = 0.0f;
    }
    if (h.round > kRounds || still > kFurthest)
        h.off = true, h.home = kGoesHome, h.stuck = h.round = 0.0f;
    (void)inHim;
    keep(x);
    for (int i = 0; i < 3; ++i)
        extra[i] = still > 1e-5f ? x[i] - goal[i] : 0.0f;
    return still > 1e-5f;
}

// Everything known of a thing's last picture in the world's new zero.
inline void Shift(Held& h, const float* d) {
    for (int i = 0; i < 3; ++i)
        h.drawn[i] += d[i], h.goal[i] += d[i], h.where[i] += d[i];
}

}  // namespace solidmen
