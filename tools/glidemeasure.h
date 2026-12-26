#pragma once
// What's wrong with a free hand as it is DRAWN, picture by picture, against exact faces (tools/glideworld.h), by its whole skin (src/palmskin.h): how deep it is in anything, or through it;
// how far off what it is held by; its step, its turn, its going to and fro against the real hand's; how late it is at the real hand once the way there is free; whether it lies where the real
// hand is nearest or has wandered off; further than an arm; still when the hand is. Knows nothing of any rule. tools/glidejudge.cpp and tools/glideview.cpp use it; header only.

#include <array>
#include <vector>

#include "glideworld.h"

namespace glidemeasure {

using namespace glideworld;

// The measures. Lengths in metres, a picture's at 72 a second (at another rate as much more or less).
inline constexpr float kDeepest = 0.0015f;                // any skin in anything
inline constexpr float kHeldIn = 0.010f, kGap = 0.002f;   // the real palm further in than the first: some skin within the second of what holds it
inline constexpr float kFingerGap = 0.003f;               // the palm flat on a face that goes on under a finger: that finger no further off it
inline constexpr float kStepTimes = 2.5f, kStepMore = 0.003f, kStepFree = 0.045f;
inline constexpr float kTurnMost = 7.0f, kTurnFast = 14.0f;  // degrees, up to half a metre a second; at two metres a second (and on its way back through the free)
inline constexpr float kFroMost = 0.003f, kFroFor = 0.30f;
inline constexpr float kJerkMost = 8.0f, kSidewaysMost = 20.0f;  // degrees: a finger's joint in one picture at 72 (one being let go or taken: as fast as the hand may turn on its way back, twice that); a finger off its own way sideways
inline constexpr float kFoldMost = 0.015f;  // a fingertip's way out and back within kFroFor, by the hand itself (shut and open again)
inline constexpr float kLateFor = 0.15f, kThere = 0.002f, kThereTurn = 2.0f;
inline constexpr float kOffHimMore = 0.003f, kOffHimTimes = 0.5f, kHangs = 0.06f;  // the way to the real hand free for so long and its palm in nothing, however near to anything: the drawn one no further off it than what lifts his skin out, and this (touching something: half of that lift more, for a slant or two faces at once)
inline constexpr float kArm = 0.72f;
inline constexpr float kAwayTimes = 1.25f, kAwayMore = 0.04f, kAwayFor = 0.25f;  // further from the real palm than the nearest place on its own side of the thing by so much, for so long
inline constexpr float kDeepIn = 0.12f;                   // ... in deeper than this it may have gone round to a nearer side or stayed: either is right
inline constexpr float kOther = 75.0f, kOtherIn = 0.03f;  // lying on faces that look so far another way than those (degrees), the real hand so far in
inline constexpr float kStillPlace = 0.002f, kStillTurn = 1.2f, kStillTip = 0.005f;
inline constexpr float kStandsOff = 25.0f;  // degrees: a finger's knuckle bent so much more or less than the next finger's, over what his own two are apart (index to little; two that stand off together show against the third)

enum What { kDeep, kThrough, kGapped, kFingers, kStep, kTurn, kFro, kLate, kLateTurn, kAway, kSide, kArmed, kStillAt, kStillTurned, kFolds, kJerks, kSideways, kRestless, kStands, kOffHim, kWhats };
inline const char* const kName[kWhats] = {"deep", "through", "gap", "finger gap", "step", "turn", "to and fro", "late", "late turn", "away", "other side", "arm", "not still", "turns still", "fingers fold", "finger jerk", "finger sideways", "fingers not still", "finger stands off", "off his hand"};
inline const char* const kUnit[kWhats] = {"mm", "", "mm", "mm", "mm", "deg", "mm", "mm", "deg", "mm", "deg", "mm", "mm", "deg", "mm", "deg", "deg", "mm", "deg", "mm"};

struct Fault {
    float worst = 0.0f, at = 0.0f, limit = 0.0f;  // the worst over its limit there, in kUnit's; when
    int pictures = 0;
};
struct Result {
    std::array<Fault, kWhats> of;
    int pictures = 0, held = 0, unknown = 0;
    float deepest = 0.0f, gap = 0.0f, turnMost = 0.0f, stepMost = 0.0f, froMost = 0.0f, awayMost = 0.0f;  // (as they were, fault or not)
    bool Clean() const {
        for (const Fault& f : of)
            if (f.pictures)
                return false;
        return true;
    }
    // Plain to see for whoever's hand it is, not only out of measure: a hop over 3 cm, more than 5 mm in, 8 mm off, 1.5 cm to and fro, left on another side of it...
    bool Plain(size_t i) const {
        static const float seen[kWhats] = {5, 0, 8, 15, 30, 12, 15, 30, 10, 0, 0, 0, 5, 4, 40, 20, 30, 10, 45, 15};
        return of[i].pictures && of[i].worst > seen[i];
    }
    bool Plain() const {
        for (size_t i = 0; i < kWhats; ++i)
            if (Plain(i))
                return true;
        return false;
    }
    // How bad in one number, for the order: how far over its limit each is, and how long.
    float Bad() const {
        static const float weight[kWhats] = {3, 6, 1, 0.5f, 2, 1, 2, 1, 0.4f, 2.5f, 3, 1, 0.7f, 0.7f, 2, 1.5f, 3, 4, 1.5f, 1};
        float sum = 0.0f;
        for (int i = 0; i < kWhats; ++i)
            if (of[static_cast<size_t>(i)].pictures) {
                const Fault& f = of[static_cast<size_t>(i)];
                const float over = i == kThrough ? 8.0f : std::fmin(f.worst / std::fmax(f.limit, 1e-3f), 60.0f);
                sum += weight[i] * (std::log2(1.0f + over) + 0.3f * std::log2(1.0f + static_cast<float>(f.pictures)));
            }
        return sum;
    }
};

// A thing's faces with, for each side, whether another goes on there (its open sides are no end of something solid).
struct Sides {
    std::vector<std::array<bool, 3>> open;
    void Make(const World& w) {
        open.assign(w.rest.size(), {false, false, false});
        for (const Thing& t : w.things) {
            std::vector<std::pair<uint64_t, int>> all;
            const auto corner = [](const float* p) {
                uint64_t h = 1469598103934665603ull;
                for (int i = 0; i < 3; ++i)
                    h = (h ^ static_cast<uint64_t>(static_cast<int64_t>(std::lround(p[i] * 2000.0f)))) * 1099511628211ull;
                return h;
            };
            const auto side = [](uint64_t a, uint64_t b) { return a * 31ull + (b ^ (b >> 17)) * 1000003ull; };
            for (int i = t.first; i < t.first + t.count; ++i)
                for (int c = 0; c < 3; ++c)
                    all.push_back({side(corner(w.rest[static_cast<size_t>(i)].p[c]), corner(w.rest[static_cast<size_t>(i)].p[(c + 1) % 3])), 0});
            std::sort(all.begin(), all.end());
            for (int i = t.first; i < t.first + t.count; ++i)
                for (int c = 0; c < 3; ++c) {
                    const uint64_t want = side(corner(w.rest[static_cast<size_t>(i)].p[(c + 1) % 3]), corner(w.rest[static_cast<size_t>(i)].p[c]));
                    const auto it = std::lower_bound(all.begin(), all.end(), std::make_pair(want, 0));
                    open[static_cast<size_t>(i)][static_cast<size_t>(c)] = it == all.end() || it->first != want;
                }
        }
    }
};

// A hand's skin in the world less World::base, and the places in its flesh each part of it is about.
inline constexpr int kFlesh = 21;
struct Flesh {
    int of[palmflat::kPointsMost] = {};  // each skin point's own
    float bind[kFlesh][3] = {};          // in the glove's space, before the fingers bend
    int bone[kFlesh] = {};               // ... with which bone (-1: the palm's)
    void Make(const palmflat::Skin& s) {
        const palmflat::Rig& r = palmflat::TheRig();
        const P down = Of(s.down), centre = Of(s.centre);
        P along = Of(r.joint[2][0]) - centre;
        along = Unit(along - down * Dot(along, down));
        const auto put = [&](int k, P p, int b) { std::memcpy(bind[k], p.f(), 12), bone[k] = b; };
        put(0, centre - down * 0.012f, -1);
        put(1, centre - down * 0.014f - along * 0.035f, -1);
        for (int f = 1; f < 5; ++f)
            put(1 + f, Mix(Of(r.joint[f][0]), centre - down * 0.012f, 0.35f), -1);
        int k = 6;
        for (int f = 0; f < 5; ++f)
            for (int d = 0; d < 3; ++d) {
                const P a = Of(r.joint[f][d]), b = Of(r.joint[f][d + 1]);
                put(k++, Mix(a, b, d == 2 ? 0.62f : 0.5f), r.bone[f][d + 1]);
            }
        for (int i = 0; i < s.count; ++i) {
            const palmflat::SkinPoint& p = s.points[i];
            float least = FLT_MAX;
            for (int j = 0; j < kFlesh; ++j) {
                const bool palm = j < 6;
                if (p.finger < 0 || p.part == 0 ? !palm : (palm || (j - 6) / 3 != p.finger))
                    continue;
                if (const float l = Length(Of(p.at) - Of(bind[j])); l < least)
                    least = l, of[i] = j;
            }
        }
    }
};
struct Posed {
    int n = 0;
    P skin[palmflat::kPointsMost], flesh[kFlesh], centre, down;
    void Take(const palmflat::Skin& s, const Flesh& f, const float* glove, const float (*bones)[12], P less) {  // (less: from the glove's origin to base)
        n = s.count;
        float q[3];
        for (int i = 0; i < n; ++i)
            palmflat::Skinned(s.points[i], bones, q), solid::Place(glove, q, skin[i].f()), skin[i] = skin[i] + less;
        for (int j = 0; j < kFlesh; ++j) {
            std::memcpy(q, f.bind[j], 12);
            if (f.bone[j] >= 0)
                solid::Place(bones[f.bone[j]], f.bind[j], q);
            solid::Place(glove, q, flesh[j].f()), flesh[j] = flesh[j] + less;
        }
        solid::Place(glove, s.centre, centre.f()), centre = centre + less;
        solid::Turn(glove, s.down, down.f());  // (into the face it lies on: against that one's way out)
        down = Unit(down);
    }
};

// Faces near a place, by thing.
struct Close {
    std::vector<int> face;   // (by thing, as the world has them)
    std::vector<int> from;   // thing k's: from[k] to from[k + 1]
    const int* begin(int thing) const { return face.data() + from[static_cast<size_t>(thing)]; }
    const int* end(int thing) const { return face.data() + from[static_cast<size_t>(thing) + 1]; }
    bool Has(int thing) const { return from[static_cast<size_t>(thing)] < from[static_cast<size_t>(thing) + 1]; }
    P lo, hi;
    void Take(const World& w, P low, P high, float more) {
        lo = low - P{more, more, more}, hi = high + P{more, more, more};
        face.clear();
        from.assign(w.things.size() + 2, 0);
        for (size_t k = 0; k < w.things.size(); ++k) {
            from[k + 1] = static_cast<int>(face.size());
            const Thing& t = w.things[k];
            for (size_t i = static_cast<size_t>(t.first); i < static_cast<size_t>(t.first + t.count) && w.There(static_cast<int>(k), w.seconds); ++i)
                if (!(w.low[i].x > hi.x || w.high[i].x < lo.x || w.low[i].y > hi.y || w.high[i].y < lo.y || w.low[i].z > hi.z || w.high[i].z < lo.z))
                    face.push_back(static_cast<int>(i));
        }
        from[w.things.size() + 1] = static_cast<int>(face.size());
    }
};
inline float BoxOff(const World& w, int i, P x) {
    const P &lo = w.low[static_cast<size_t>(i)], &hi = w.high[static_cast<size_t>(i)];
    const float dx = std::fmax(std::fmax(lo.x - x.x, x.x - hi.x), 0.0f), dy = std::fmax(std::fmax(lo.y - x.y, x.y - hi.y), 0.0f), dz = std::fmax(std::fmax(lo.z - x.z, x.z - hi.z), 0.0f);
    return dx * dx + dy * dy + dz * dz;
}
// How far a place is off a thing (less than none: in it), by its nearest face; FLT_MAX: nothing of it near.
inline float Off(const World& w, const Sides& sides, const Close& c, int thing, P x, P* at = nullptr, P* out = nullptr) {
    float best = FLT_MAX, steep = -1.0f;
    bool in = false;
    for (const int* p = c.begin(thing); p != c.end(thing); ++p) {
        const int i = *p;
        const Face& f = w.now[static_cast<size_t>(i)];
        if (best < FLT_MAX && BoxOff(w, i, x) > (best + 2e-5f) * (best + 2e-5f))
            continue;
        float q[3];
        int on = 0;
        const float d = nearfaces::Closest(f, x.f(), q, &on);
        if (d > best + 1e-5f)
            continue;
        const P off = x - Of(q);
        const float up = Dot(off, Of(f.n)), s = d > 1e-7f ? std::fabs(up) / d : 1.0f;
        if (d < best - 1e-5f || s > steep) {
            best = std::fmin(best, d), steep = s, in = up < 0.0f;
            if (on >= 1 && on <= 3 && sides.open[static_cast<size_t>(i)][static_cast<size_t>(on - 1)])
                in = false;  // (past an open side of it: beside it)
            if (at)
                *at = Of(q);
            if (out)
                *out = Of(f.n);
        }
    }
    return in ? -best : best;
}
// How often a way goes in through a thing's faces, less how often it comes out through them.
inline int Crossed(const World& w, const Close& faces, int thing, P a, P b, int* went = nullptr) {
    P lo, hi;
    for (int i = 0; i < 3; ++i)
        lo[i] = std::fmin(a[i], b[i]), hi[i] = std::fmax(a[i], b[i]);
    float in[8], out[8];
    int ins = 0, outs = 0;
    for (const int* p = faces.begin(thing); p != faces.end(thing); ++p) {
        const size_t k = static_cast<size_t>(*p);
        if (w.low[k].x > hi.x || w.high[k].x < lo.x || w.low[k].y > hi.y || w.high[k].y < lo.y || w.low[k].z > hi.z || w.high[k].z < lo.z)
            continue;
        const Face& f = w.now[k];
        float t = 0.0f;
        const bool front = Dot(Of(f.n), b - a) < 0.0f;
        if (front ? nearfaces::Through(f, a.f(), b.f(), &t) : nearfaces::Through(f, b.f(), a.f(), &t)) {
            float* list = front ? in : out;
            int& n = front ? ins : outs;
            bool had = false;  // (a line two faces share is met once)
            for (int j = 0; j < n; ++j)
                had = had || std::fabs(list[j] - (front ? t : 1.0f - t)) < 1e-4f;
            if (!had && n < 8)
                list[n++] = front ? t : 1.0f - t;
        }
    }
    if (went)
        *went = ins;
    return ins - outs;
}
inline bool Blocked(const World& w, const std::vector<int>& faces, P a, P b) {
    P lo, hi;
    for (int i = 0; i < 3; ++i)
        lo[i] = std::fmin(a[i], b[i]), hi[i] = std::fmax(a[i], b[i]);
    for (const int i : faces) {
        const size_t k = static_cast<size_t>(i);
        if (!(w.low[k].x > hi.x || w.high[k].x < lo.x || w.low[k].y > hi.y || w.high[k].y < lo.y || w.low[k].z > hi.z || w.high[k].z < lo.z) && nearfaces::Through(w.now[k], a.f(), b.f()))
            return true;
    }
    return false;
}

// Where a small ball that can't go through anything comes to, drawn after the real palm along what it touches, and looking 14 cm along that for a nearer place: the nearest place on its own side.
struct Nearest {
    static constexpr float kBall = 0.008f;
    P ball, out{0, 1, 0};
    bool on = false;
    int thing = 0;
    unsigned turn = 0;
    Close own;
    // Out of whatever it's in or too near to. (Its faces from their fronts, a skin's too.)
    static bool Free(const World& w, const Close& c, P& b, P& n, P from, int* of = nullptr) {
        bool touched = false;
        for (int turn = 0; turn < 4; ++turn) {
            float least = kBall;
            P best, way;
            int t = 0;
            for (const int i : c.face) {
                if (BoxOff(w, i, b) > least * least)
                    continue;
                const Face& f = w.now[static_cast<size_t>(i)];
                if (!f.sheet && Dot(from - Of(f.p[0]), Of(f.n)) < -1e-4f)
                    continue;
                float q[3];
                const float d = nearfaces::Closest(f, b.f(), q);
                if (d < least)
                    least = d, best = Of(q), way = d > 1e-5f ? (b - Of(q)) * (1.0f / d) : Of(f.n), t = f.thing;
            }
            if (!t)
                return touched;
            b = best + way * (kBall + 1e-5f), n = way, touched = true;
            if (of)
                *of = t;
        }
        return touched;
    }
    // From where it is to a place, along what's between.
    static void Roll(const World& w, const Close& c, P& b, P to, P& n, bool& on, int* of = nullptr) {
        on = false;
        for (int k = 0; k < 160; ++k) {
            const P d = to - b;
            const float l = Length(d);
            if (l < 1e-5f)
                break;
            const P was = b;
            P next = b + d * (std::fmin(l, kBall * 0.6f) / l);
            if (Blocked(w, c.face, was, next))
                next = was;
            P m = n;
            if (Free(w, c, next, m, was, of)) {
                if (Blocked(w, c.face, was, next))
                    break;
                on = true, n = m;
            } else {
                on = false;
            }
            b = next;
            if (Length(to - b) > l - 2e-5f && on)
                break;
        }
    }
    void Step(const World& w, P real, P moved, bool looks = true) {
        ball = ball + moved;
        own.Take(w, {std::fmin(ball.x, real.x), std::fmin(ball.y, real.y), std::fmin(ball.z, real.z)}, {std::fmax(ball.x, real.x), std::fmax(ball.y, real.y), std::fmax(ball.z, real.z)}, 0.03f);
        const Close& c = own;
        Roll(w, c, ball, real, out, on, &thing);
        if (!on || !looks || (++turn & 1u))  // (every other picture)
            return;
        own.Take(w, ball, ball, 0.18f);
        // Round it: sixteen ways along the surface, 1.4 cm at a time.
        for (int again = 0; again < 3; ++again) {
            const float now = Length(ball - real);
            float best = now;
            P there = ball, thereOut = out;
            const P u = Unit(std::fabs(out.y) < 0.9f ? Cross(out, P{0, 1, 0}) : Cross(out, P{1, 0, 0}));
            for (int a = 0; a < 16; ++a) {
                P b = ball, n = out, way = About(u, out, static_cast<float>(a) * 22.5f);
                float gone = 0.0f;
                for (int s = 0; s < 10; ++s) {
                    const P was = b;
                    P next = b + way * 0.014f - n * 0.002f, m = n;
                    bool touched = false;
                    if (Blocked(w, c.face, was, next))
                        break;
                    if (!Free(w, c, next, m, was)) {
                        // (Over an edge: down onto what's past it.)
                        P d2 = next - n * 0.016f - way * 0.006f;
                        if (!Blocked(w, c.face, next, d2) && Free(w, c, d2, m, next))
                            next = d2, touched = true;
                        else if (Blocked(w, c.face, next, d2)) {
                            next = next - n * 0.004f;
                            touched = Free(w, c, next, m, was);
                        }
                    } else {
                        touched = true;
                    }
                    if (!touched || Blocked(w, c.face, was, next))
                        break;
                    way = Unit(way - m * Dot(way, m)), n = m;
                    gone += Length(next - was), b = next;
                    if (const float l = Length(b - real); l < best - 0.02f - 0.2f * gone + 0.0f)
                        best = l, there = b, thereOut = n;
                }
            }
            if (best >= now)
                break;
            ball = there, out = thereOut;
            own.Take(w, ball, ball, 0.18f);
        }
    }
};

struct Drawn {
    float glove[12];
    float bones[handpose::kBones][12];
};

// One hand's run judged.
struct Judge {
    const World* w = nullptr;
    const palmflat::Skin* skin = nullptr;
    Sides sides;
    Flesh flesh;
    Posed drawn, real, last, before;
    float gloveWas[12] = {}, realGloveWas[12] = {};
    float dt = 1.0f / 72.0f, speed = 0.35f;
    bool begun = false, moves = false;
    std::vector<std::array<int, kFlesh>> gone;  // for each thing that's a skin: how often each place of the flesh went in through it
    std::vector<P> path, realPath;
    P ridden;                   // how far what it lay on has gone in all
    std::array<std::array<std::array<float, 9>, 3>, 5> joints{}, realJoints{};
    std::array<std::vector<P>, 5> tips, realTips;  // each fingertip by the hand itself
    std::vector<float> times;
    float openFor = 0.0f;       // nothing between his shoulder and the real hand, that in nothing, so long: the drawn one, held on another side, may come round to it
    float freeFor = 0.0f, hisFor = 0.0f, awayFor = 0.0f, heldFor = 0.0f, flatFor = 0.0f;
    Nearest nearest, plain;   // (plain: it doesn't look round it)
    float otherFor = 0.0f;
    std::vector<P> on;        // the ways out of what its skin is on
    Close close, wide, all;
    std::vector<Still_> still;
    std::vector<std::array<float, 12>> stillDrawn, stillReal;
    std::vector<P> stillPlace, stillRealPlace;
    std::array<std::vector<P>, 5> stillTips;
    size_t stillAt = 0;
    Result result;
    bool heldNow = false, freeNow = false;
    float deepNow = 0.0f, gapNow = 0.0f;

    void Begin(const World& world, const palmflat::Skin& s, const Way& way, float every) {
        w = &world, skin = &s, dt = every, speed = way.speed, still = way.still;
        sides.Make(world), flesh.Make(s);
        gone.assign(world.things.size() + 1, {});
        for (const Thing& t : world.things)
            moves = moves || t.move || t.gone < FLT_MAX;
    }
    void Bad(What what, float value, float limit, float t) {
        Fault& f = result.of[what];
        ++f.pictures;
        if (value - limit > f.worst - f.limit || f.pictures == 1)
            f.worst = value, f.limit = limit, f.at = t;
    }
    static float Turned(const float* a, const float* b) {
        float trace = 0.0f;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                trace += a[i * 4 + j] * b[i * 4 + j];
        return std::acos(solid::Within((trace - 1.0f) * 0.5f, -1.0f, 1.0f)) / kDeg;
    }
    // A finger's bone by the one before it (the palm for the first): its turn alone.
    static void Joint(const float (*bones)[12], const Flesh& flesh, int f, int k, float* r) {
        const float* m = bones[flesh.bone[6 + f * 3 + k]];
        const float* p = k ? bones[flesh.bone[5 + f * 3 + k]] : nullptr;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                r[i * 3 + j] = p ? p[i] * m[j] + p[4 + i] * m[4 + j] + p[8 + i] * m[8 + j] : m[i * 4 + j];
    }
    static float Between(const float* a, const float* b) {
        float trace = 0.0f;
        for (int i = 0; i < 9; ++i)
            trace += a[i] * b[i];
        return std::acos(solid::Within((trace - 1.0f) * 0.5f, -1.0f, 1.0f)) / kDeg;
    }
    void EndStill() {
        if (stillPlace.size() < 10)
            return;
        const auto spread = [](const std::vector<P>& p) {
            P mid;
            for (const P& q : p)
                mid = mid + q * (1.0f / static_cast<float>(p.size()));
            float most = 0.0f;
            for (const P& q : p)
                most = std::fmax(most, Length(q - mid));
            return most;
        };
        const auto turn = [](const std::vector<std::array<float, 12>>& g) {
            float most = 0.0f;
            for (const auto& q : g)
                most = std::fmax(most, Turned(q.data(), g[g.size() / 2].data()));
            return most;
        };
        const float a = spread(stillPlace), b = spread(stillRealPlace), c = turn(stillDrawn), d = turn(stillReal);
        const float most = std::fmax(kStillPlace, b * 1.2f), mostTurn = std::fmax(kStillTurn, d * 1.2f);
        if (a > most)
            Bad(kStillAt, a * 1000.0f, most * 1000.0f, times.back());
        if (c > mostTurn)
            Bad(kStillTurned, c, mostTurn, times.back());
        for (const std::vector<P>& tip : stillTips)  // (a finger that finds no rest while he holds still)
            if (const float e = spread(tip); e > kStillTip)
                Bad(kRestless, e * 1000.0f, kStillTip * 1000.0f, times.back());
    }
    // One picture: the world at its second, the real hand as given, the hand as drawn (both gloves less `origin`).
    void Picture(float t, const palmflat::HandIn& in, const Now& now, const Drawn& d) {
        const World& world = *w;
        const P less{static_cast<float>(in.origin[0] - world.base[0]), static_cast<float>(in.origin[1] - world.base[1]), static_cast<float>(in.origin[2] - world.base[2])};
        const float rate = dt * 72.0f;
        drawn.Take(*skin, flesh, d.glove, d.bones, less);
        real.Take(*skin, flesh, in.glove, in.bones, less);
        P lo = drawn.skin[0], hi = lo;
        for (int i = 1; i < drawn.n; ++i)
            for (int a = 0; a < 3; ++a)
                lo[a] = std::fmin(lo[a], drawn.skin[i][a]), hi[a] = std::fmax(hi[a], drawn.skin[i][a]);
        close.Take(world, lo, hi, 0.03f);
        for (int i = 0; i < real.n; ++i)
            for (int a = 0; a < 3; ++a)
                lo[a] = std::fmin(lo[a], real.skin[i][a]), hi[a] = std::fmax(hi[a], real.skin[i][a]);
        for (const P& q : {now.shoulder, begun ? last.centre : drawn.centre, begun ? nearest.ball : drawn.centre, begun ? plain.ball : drawn.centre}) {
            for (int a = 0; a < 3; ++a)
                lo[a] = std::fmin(lo[a], q[a]), hi[a] = std::fmax(hi[a], q[a]);
        }
        wide.Take(world, lo, hi, 0.16f);
        const int things = static_cast<int>(world.things.size());

        // Gone through anything: each place of the flesh, its way since the picture before (with the thing's own).
        bool through = false;
        P carried;  // how far what it lies on has gone since
        std::vector<bool> about(static_cast<size_t>(things + 1), false);
        for (const int i : wide.face)
            about[static_cast<size_t>(world.now[static_cast<size_t>(i)].thing)] = true;
        for (int k = 1; k <= things && begun; ++k) {
            if (!about[static_cast<size_t>(k)])
                continue;
            const Thing& g = world.things[static_cast<size_t>(k - 1)];
            float a[12], b[12];
            const auto with = [&](P x) {
                if (!g.move)
                    return x;
                P o, y;
                // (Back into the thing as it was, out again as it is.)
                const P off = x - P{a[3], a[7], a[11]};
                o = {a[0] * off.x + a[4] * off.y + a[8] * off.z, a[1] * off.x + a[5] * off.y + a[9] * off.z, a[2] * off.x + a[6] * off.y + a[10] * off.z};
                solid::Place(b, o.f(), y.f());
                return y;
            };
            if (g.move) {
                g.move(t - dt, a), g.move(t, b);
                if (Off(world, sides, wide, k, last.centre) < 0.08f)
                    carried = with(last.centre) - last.centre;
            }
            for (int j = 0; j < kFlesh; ++j) {
                int went = 0;
                const int c = Crossed(world, wide, k, with(last.flesh[j]), drawn.flesh[j], &went);
                if (went > 0 && j == 0)
                    through = true;
                if (g.skin)
                    gone[static_cast<size_t>(k)][static_cast<size_t>(j)] += c;
            }
            if (g.skin && !Blocked(world, wide.face, now.shoulder, drawn.flesh[0]))
                for (int j = 0; j < kFlesh; ++j)  // (nothing between his shoulder and it: it's outside; the rest of it by its way from there)
                    gone[static_cast<size_t>(k)][static_cast<size_t>(j)] = Crossed(world, wide, k, drawn.flesh[0], drawn.flesh[j]);
        }
        // Its skin: in anything how deep, and how near to anything.
        float deepest = 0.0f, gap = FLT_MAX;
        on.clear();
        const auto touches = [&](P out) {
            for (const P& q : on)
                if (Dot(q, out) > 0.95f)
                    return;
            on.push_back(out);
        };
        for (int i = 0; i < drawn.n; ++i) {
            const P x = drawn.skin[i];
            const int j = flesh.of[i];
            for (int k = 1; k <= things; ++k) {
                const Thing& g = world.things[static_cast<size_t>(k - 1)];
                if (!close.Has(k))
                    continue;
                float least = 1e9f;
                for (const int* f = close.begin(k); f != close.end(k); ++f)
                    least = std::fmin(least, BoxOff(world, *f, x));
                if (least > 0.12f * 0.12f)
                    continue;
                if (!g.skin) {
                    P out;
                    const float off = Off(world, sides, close, k, x, nullptr, &out);
                    if (off == FLT_MAX)
                        continue;
                    if (off < 0.015f)
                        touches(out);
                    if (off < 0.0f)
                        deepest = std::fmax(deepest, -off);
                    else
                        gap = std::fmin(gap, off);
                    // (Out on the other side of something thinner than the finger is.)
                    if (off >= 0.0f && least <= 0.03f * 0.03f && Crossed(world, close, k, drawn.flesh[j], x) == 0 && off < 0.02f && Blocked(world, close.face, drawn.flesh[j], x) && Off(world, sides, close, k, drawn.flesh[j]) > 0.0f) {
                        const float l = Length(x - drawn.flesh[j]);
                        float at = 1.0f;
                        for (const int f : close.face)
                            if (float s = 0.0f; world.now[static_cast<size_t>(f)].thing == k && nearfaces::Through(world.now[static_cast<size_t>(f)], drawn.flesh[j].f(), x.f(), &s))
                                at = std::fmin(at, s);
                        deepest = std::fmax(deepest, l * (1.0f - at));
                    }
                } else {
                    P out;
                    const float off = std::fabs(Off(world, sides, close, k, x, nullptr, &out));
                    if (off < 0.015f)
                        touches(out);
                    if (gone[static_cast<size_t>(k)][static_cast<size_t>(j)] + Crossed(world, close, k, drawn.flesh[j], x) > 0)
                        deepest = std::fmax(deepest, off);
                    else
                        gap = std::fmin(gap, off);
                }
            }
        }
        // (Far in, its nearest faces are further than was looked: the places in its flesh against all of the thing.)
        all.Take(world, lo, hi, 0.70f);
        for (int k = 1; k <= things; ++k) {
            if (world.things[static_cast<size_t>(k - 1)].skin || !all.Has(k))
                continue;
            for (const int j : {0, 1, 8, 11, 14, 17, 20})
                if (const float off = Off(world, sides, all, k, drawn.flesh[j]); off < 0.0f)
                    deepest = std::fmax(deepest, -off);
        }
        if (deepest > 0.0f)
            gap = 0.0f;
        deepNow = deepest, gapNow = gap;
        result.deepest = std::fmax(result.deepest, deepest);
        if (deepest > kDeepest)
            Bad(kDeep, deepest * 1000.0f, kDeepest * 1000.0f, t);
        if (through)
            Bad(kThrough, 1.0f, 0.0f, t);

        // Held: the real palm more than a centimetre in something, or something between the drawn hand and it.
        float realIn = 0.0f;
        for (int k = 1; k <= things; ++k)
            if (!world.things[static_cast<size_t>(k - 1)].skin)
                realIn = std::fmax(realIn, -std::fmin(Off(world, sides, all, k, real.centre), 0.0f));
        const float apart = Length(drawn.centre - real.centre);
        const bool blocked = apart > 0.003f && Blocked(world, wide.face, drawn.flesh[0], real.flesh[0]);
        const bool held = realIn > kHeldIn || (blocked && apart > 0.015f);
        heldNow = held;
        heldFor = held ? heldFor + dt : 0.0f;
        result.held += held;
        if (held) {
            result.gap = std::fmax(result.gap, std::fmin(gap, 0.1f));
            if (gap > kGap)
                Bad(kGapped, std::fmin(gap, 0.1f) * 1000.0f, kGap * 1000.0f, t);
        }
        // The whole hand's way to the real one.
        bool clear = !blocked;
        for (int j = 1; j < kFlesh && clear; ++j)
            clear = !Blocked(world, wide.face, drawn.flesh[j], real.flesh[j]);
        for (int i = 0; i < drawn.n && clear; i += 11)
            clear = !Blocked(world, wide.face, drawn.skin[i], real.skin[i]);
        // Flat on a face that goes on under its fingers: they lie on it.
        {
            P at, out;
            bool flat = false;
            float least = 0.004f;
            for (int k = 1; k <= things && heldFor > 0.0f; ++k) {
                P a, o;
                if (const float off = Off(world, sides, close, k, drawn.centre, &a, &o); std::fabs(off) < least)
                    least = std::fabs(off), at = a, out = o, flat = Dot(out, drawn.down) < -0.94f;
            }
            flatFor = flat ? flatFor + dt : 0.0f;
            if (flat && flatFor > 0.3f) {
                float worst = 0.0f;
                for (int f = 1; f < 5; ++f) {
                    bool under = true;
                    for (int s = 0; s < 3 && under; ++s) {
                        const P x = s == 0 ? Mix(drawn.flesh[1 + f], drawn.flesh[6 + f * 3], 0.7f) : drawn.flesh[6 + f * 3 + s];
                        const P onto = x - out * Dot(x - at, out);
                        float n = 9.0f;
                        for (const int i : close.face)
                            if (Dot(Of(world.now[static_cast<size_t>(i)].n), out) > 0.99f && BoxOff(world, i, onto) < 9e-6f) {
                                float q[3];
                                n = std::fmin(n, nearfaces::Closest(world.now[static_cast<size_t>(i)], onto.f(), q));
                            }
                        // (Nothing standing on it there.)
                        under = n < 0.002f && !Blocked(world, close.face, x + out * 0.02f, onto + out * 0.004f);
                    }
                    if (!under)
                        continue;
                    float off = FLT_MAX;
                    for (int i = 0; i < drawn.n; ++i)
                        if (skin->points[i].finger == f && skin->points[i].part > 0)
                            off = std::fmin(off, Dot(drawn.skin[i] - at, out));
                    worst = std::fmax(worst, off);
                }
                if (worst > kFingerGap)
                    Bad(kFingers, worst * 1000.0f, kFingerGap * 1000.0f, t);
            }
        }
        openFor = realIn <= 0.0f && !Blocked(world, wide.face, now.shoulder, real.flesh[0]) ? openFor + dt : 0.0f;
        const bool comes = freeNow || openFor > 0.10f;
        // Its step and its turn.
        if (begun) {
            const float step = Length(drawn.centre - last.centre - carried), own = Length(real.centre - before.centre);
            result.stepMost = std::fmax(result.stepMost, step / rate);
            const float limit = kStepTimes * own + kStepMore * rate, most = comes ? std::fmax(limit, kStepFree * rate) : limit;
            if (step > most)
                Bad(kStep, step * 1000.0f, most * 1000.0f, t);
            const float turn = Turned(d.glove, gloveWas), turnOwn = Turned(in.glove, realGloveWas);
            result.turnMost = std::fmax(result.turnMost, turn / rate);
            const float fast = std::fmax(solid::Within((own / dt - 0.5f) / 1.5f, 0.0f, 1.0f), solid::Within((speed - 0.5f) / 1.5f, 0.0f, 1.0f));
            const float turnLimit = (comes ? kTurnFast : kTurnMost + (kTurnFast - kTurnMost) * fast) * rate + turnOwn + (moves ? 1.0f * rate : 0.0f);
            if (turn > turnLimit)
                Bad(kTurn, turn, turnLimit, t);
        }
        // Late at the real hand: the way free, that hand in nothing and well off everything, for so long.
        {
            float off = FLT_MAX, palmOff = FLT_MAX;
            for (int k = 1; k <= things && clear; ++k) {
                if (!about[static_cast<size_t>(k)])
                    continue;
                for (int i = 0; i < real.n && off > 0.035f; i += 5)
                    off = std::fmin(off, world.things[static_cast<size_t>(k - 1)].skin ? std::fabs(Off(world, sides, wide, k, real.skin[i])) : Off(world, sides, wide, k, real.skin[i]));
                palmOff = std::fmin(palmOff, std::fabs(Off(world, sides, wide, k, real.centre)));
            }
            const bool open = clear && realIn <= 0.0f && off > 0.035f;
            freeFor = open ? freeFor + dt : 0.0f;
            if (freeFor > kLateFor + dt) {
                if (apart > kThere)
                    Bad(kLate, apart * 1000.0f, kThere * 1000.0f, t);
                if (const float turn = Turned(d.glove, in.glove); palmOff > 0.20f && turn > kThereTurn)
                    Bad(kLateTurn, turn, kThereTurn, t);
            }
        }
        // ... and near to something, or on it: the real palm in nothing and nothing between, it floats over what he rubs, or is still held by what he has let go of.
        {
            float needs = 0.0f;  // (how deep the real hand's skin is in anything, its fingers hanging into what is under the palm: what the drawn one has to be off it)
            bool his = realIn <= 0.0f && !blocked;
            for (int i = 0; i < real.n && his && apart > kOffHimMore; ++i) {
                bool in_ = false;
                for (int k = 1; k <= things; ++k) {
                    if (!about[static_cast<size_t>(k)])
                        continue;
                    const bool thin = world.things[static_cast<size_t>(k - 1)].skin;
                    if (thin && Crossed(world, wide, k, real.flesh[0], real.skin[i]) <= 0)
                        continue;
                    if (const float off = Off(world, sides, wide, k, real.skin[i]); thin || off < 0.0f)
                        in_ = true, needs = std::fmax(needs, std::fabs(off));
                }
                // (What stands in the way of a part that has a free place there: the whole hand can't go. Nor where a finger is further in than one hangs.)
                his = needs < kHangs && (in_ || i % 5 || !Blocked(world, wide.face, drawn.skin[i], real.skin[i]));
            }
            hisFor = his ? hisFor + dt : 0.0f;
            if (hisFor > kLateFor + dt)
                if (const float limit = kOffHimMore + (gap < kGap ? kOffHimTimes * needs : 0.0f); apart - needs > limit)
                    Bad(kOffHim, (apart - needs) * 1000.0f, limit * 1000.0f, t);
        }
        freeNow = clear;
        // A finger that stands off from the next one: its knuckle bent another way than that one's, his own two aside.
        {
            const palmflat::Rig& rig = palmflat::TheRig();
            const auto bend = [&](const float (*bones)[12], int f) {
                const float* b = bones[rig.bone[f][1]];
                const P a = Of(rig.along[f]), v{b[0] * a.x + b[1] * a.y + b[2] * a.z, b[4] * a.x + b[5] * a.y + b[6] * a.z, b[8] * a.x + b[9] * a.y + b[10] * a.z};
                return std::atan2(Dot(v, Of(rig.down[f])), Dot(v, a)) / kDeg;
            };
            float most = 0.0f, before2 = 0.0f;
            for (int f = 1; f < 5; ++f) {
                const float more = bend(d.bones, f) - bend(in.bones, f);
                if (f > 1)
                    most = std::fmax(most, std::fabs(more - before2));
                before2 = more;
            }
            if (most > kStandsOff)
                Bad(kStands, most, kStandsOff, t);
        }
        // Its fingers shut and open again (or open and shut), more than his own do: by the hand itself, wherever that goes.
        for (size_t f = 0; f < 5; ++f) {
            const int j = 8 + static_cast<int>(f) * 3;
            P now2, own2;
            solid::Place(d.bones[flesh.bone[j]], flesh.bind[j], now2.f()), solid::Place(in.bones[flesh.bone[j]], flesh.bind[j], own2.f());
            tips[f].push_back(now2), realTips[f].push_back(own2);
            const int n = static_cast<int>(tips[f].size()) - 1, from = (std::max)(0, n - static_cast<int>(kFroFor / dt));
            // Each of its joints by itself: how far it turned since the picture before; and the finger out to a side, which no finger's joint does.
            for (int k = 0; k < 3; ++k) {
                float is[9], own[9];
                Joint(d.bones, flesh, static_cast<int>(f), k, is), Joint(in.bones, flesh, static_cast<int>(f), k, own);
                std::array<float, 9>&was = joints[f][static_cast<size_t>(k)], &ownWas = realJoints[f][static_cast<size_t>(k)];
                if (begun) {
                    const float jerk = Between(is, was.data()), limit = (freeNow ? 2.0f : 1.0f) * kJerkMost * rate + Between(own, ownWas.data());
                    if (jerk > limit)
                        Bad(kJerks, jerk, limit, t);
                }
                std::memcpy(was.data(), is, 36), std::memcpy(ownWas.data(), own, 36);
                if (k == 0) {
                    // (The turn from his own finger's to the drawn one's: how much of it is about the palm's way out.)
                    float by[9];
                    for (int i = 0; i < 3; ++i)
                        for (int j2 = 0; j2 < 3; ++j2)
                            by[i * 3 + j2] = is[i * 3] * own[j2 * 3] + is[i * 3 + 1] * own[j2 * 3 + 1] + is[i * 3 + 2] * own[j2 * 3 + 2];
                    const float w4 = std::sqrt(std::fmax(0.0f, 1.0f + by[0] + by[4] + by[8])) * 0.5f;
                    const P axis{by[7] - by[5], by[2] - by[6], by[3] - by[1]};
                    const float about = w4 > 1e-3f ? Dot(axis, Of(skin->down)) / (4.0f * w4) : 0.0f, side = 2.0f * std::fabs(std::atan2(about, w4)) / kDeg;
                    if (f > 0 && side > kSidewaysMost)
                        Bad(kSideways, side, kSidewaysMost, t);
                }
            }
            const auto folded = [&](const std::vector<P>& p) {
                float most = 0.0f;
                for (int a = from; a < n - 1; ++a) {
                    const P &pa = p[static_cast<size_t>(a)], &pc = p[static_cast<size_t>(n)];
                    const float back = Length(pc - pa);
                    for (int b = a + 1; b < n; ++b)
                        if (const float out = Length(p[static_cast<size_t>(b)] - pa); out - back > most && back < 0.5f * out)
                            most = out - back;
                }
                return most;
            };
            if (const float most = folded(tips[f]); most > kFoldMost)
                if (const float limit = kFoldMost + folded(realTips[f]); most > limit)
                    Bad(kFolds, most * 1000.0f, limit * 1000.0f, t);
        }
        // Its own way to and fro.
        // (By what it lies on, where that moves: its own way and the real hand's, less how far that has gone.)
        ridden = ridden + carried;
        path.push_back(drawn.centre - ridden), realPath.push_back(real.centre - ridden), times.push_back(t);
        {
            const int n = static_cast<int>(path.size()) - 1, from = (std::max)(0, n - static_cast<int>(kFroFor / dt));
            const auto fro = [](const std::vector<P>& p, int a, int b, int c) { return Length(p[static_cast<size_t>(b)] - p[static_cast<size_t>(a)]) - Length(p[static_cast<size_t>(c)] - p[static_cast<size_t>(a)]); };
            // (It goes out by so much and is back again: how much of it is taken back, and no more than what it had gone.)
            float most = 0.0f;
            for (int a = from; a < n - 1; ++a) {
                const P &pa = path[static_cast<size_t>(a)], &pc = path[static_cast<size_t>(n)];
                for (int b = a + 1; b < n; ++b)
                    if (const float e = fro(path, a, b, n); e > most && Length(pc - pa) < 0.5f * Length(path[static_cast<size_t>(b)] - pa))
                        most = e;
            }
            if (most > kFroMost) {
                float own = 0.0f;
                const int early = (std::max)(0, from - static_cast<int>(0.40f / dt));  // (held back at an edge it comes later than he does, and turns round later too)
                for (int a = early; a < n - 1; ++a)
                    for (int c = a + 2; c <= n; c += 2)
                        for (int b = a + 1; b < c; b += 2)
                            own = std::fmax(own, fro(realPath, a, b, c));
                result.froMost = std::fmax(result.froMost, most);
                if (const float limit = kFroMost + kStepTimes * own; most > limit)
                    Bad(kFro, most * 1000.0f, limit * 1000.0f, t);
            }
        }
        // Where it lies against the nearest place on its own side of it.
        {
            if (!begun || (clear && apart < 0.004f && !blocked && !(realIn > 0.0f)))
                nearest.ball = plain.ball = drawn.flesh[0], nearest.on = plain.on = false;  // (at the real hand: they begin together)
            else
                nearest.Step(world, real.centre, carried), plain.Step(world, real.centre, carried, false);
            const float held_ = plain.on ? Length(plain.ball - real.centre) : 0.0f, best = std::fmax(nearest.on ? Length(nearest.ball - real.centre) : 0.0f, held_ > kDeepIn ? held_ : 0.0f);
            float limit = best * kAwayTimes + kAwayMore;
            if (nearest.on && apart > limit) {
                // (A hand as long as this one, turned as it's drawn, doesn't go so far into a corner: how deep would it be there?)
                const P by = nearest.ball - drawn.centre;
                Close there;
                P a = drawn.skin[0] + by, b = a;
                for (int i = 1; i < drawn.n; ++i)
                    for (int x = 0; x < 3; ++x)
                        a[x] = std::fmin(a[x], drawn.skin[i][x] + by[x]), b[x] = std::fmax(b[x], drawn.skin[i][x] + by[x]);
                there.Take(world, a, b, 0.10f);
                float deep = 0.0f;
                for (int i = 0; i < drawn.n; i += 3)
                    for (int k = 1; k <= things; ++k) {
                        const P x = drawn.skin[i] + by;
                        if (!world.things[static_cast<size_t>(k - 1)].skin)
                            deep = std::fmax(deep, -Off(world, sides, there, k, x));
                        else if (Blocked(world, there.face, nearest.ball, x))
                            deep = std::fmax(deep, std::fmin(0.10f, std::fabs(Off(world, sides, there, k, x))));
                    }
                limit += 1.3f * deep;
            }
            const bool away = nearest.on && apart > limit && !freeNow;
            awayFor = away ? awayFor + dt : 0.0f;
            result.awayMost = std::fmax(result.awayMost, nearest.on ? apart - best : 0.0f);
            if (awayFor > kAwayFor)
                Bad(kAway, apart * 1000.0f, limit * 1000.0f, t);
            // On another side of it than either.
            float other = 0.0f;
            if (nearest.on && plain.on && best > kOtherIn && held && !on.empty()) {
                other = 180.0f;
                for (const P& q : on)
                    other = std::fmin(other, std::acos(solid::Within(std::fmax(Dot(q, nearest.out), Dot(q, plain.out)), -1.0f, 1.0f)) / kDeg);
            }
            otherFor = other > kOther ? otherFor + dt : 0.0f;
            if (otherFor > kAwayFor)
                Bad(kSide, other, kOther, t);
        }
        if (const float arm = Length(drawn.centre - now.shoulder), most = std::fmax(kArm, Length(real.centre - now.shoulder)) + 0.01f; arm > most)
            Bad(kArmed, arm * 1000.0f, most * 1000.0f, t);
        // Still.
        while (stillAt < still.size() && t > still[stillAt].to) {
            EndStill(), stillPlace.clear(), stillRealPlace.clear(), stillDrawn.clear(), stillReal.clear(), ++stillAt;
            for (std::vector<P>& tip : stillTips)
                tip.clear();
        }
        if (stillAt < still.size() && t >= still[stillAt].from) {
            stillPlace.push_back(drawn.centre), stillRealPlace.push_back(real.centre);
            for (size_t f = 0; f < 5; ++f)
                stillTips[f].push_back(tips[f].back());
            std::array<float, 12> a, b;
            std::memcpy(a.data(), d.glove, 48), std::memcpy(b.data(), in.glove, 48);
            stillDrawn.push_back(a), stillReal.push_back(b);
        }
        last = drawn, before = real, begun = true;
        std::memcpy(gloveWas, d.glove, sizeof(gloveWas)), std::memcpy(realGloveWas, in.glove, sizeof(realGloveWas));
        ++result.pictures;
    }
};

}  // namespace glidemeasure
