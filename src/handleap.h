#pragma once
// A free hand's glove never leaps out of the gun or back onto its hand (the owner: his own hands look right in every single picture). collide.cpp holds
// a free glove outside the gun while the real hand is in it; what it is held off by, its shift, began and ended in one picture in four places:
//   - the hand gone 20 cm from its glove (through the gun and out of its other side): the glove was put on the hand at once ("Hands: the left glove
//     jumped 21 cm and 0 degrees in a frame, the real hand 2.9 cm", 2026-12-21, the AS Val). Now it goes there in about 0.09 s (0.11 the long way,
//     more round a launcher's tube: kWalkFastest), eased at both ends, and round the gun, never through it: Walk. Where it goes to changing at once on the way
//     (the hand in the gun, then out on the other side): eased afresh from there. It stands for the pictures its way takes to be found (Seek), none as a rule.
//   - a hand that starts in the gun (a magazine let go of inside the receiver, a hand found there, a gun drawn onto it): the glove was put out of the gun
//     at once and by the least way, which may be the far side. Now it goes out by the side the hand came in from (the last place it was clear of the
//     gun), or with none known the way it is leaving, no more than 2 cm a picture beyond the hand's own way: Out, Drawn.
//   - the gun put away or let go of, or the hand taking hold of something, with the glove held off the hand by it: the shift was gone in a picture. Now it
//     runs out the same way: Drawn.
//   - the hand itself 20 cm on in one picture (a tracking jump): the glove goes with it as before, its shift running out the same way.
// weapon.txt "gloveease 0": all of it as before. "letgoease 0": the gun's turn back to the right hand's aim as the front hand lets go of it as before
// (steer.h, Input::eased: where the gun shoots in the 0.12 s after that, not only how it looks, so a word of its own). Pure, header only: collide.cpp and hands.cpp run it in the game, tools/handleaptest.cpp without it.
// Metres, seconds. Gap below is a call, gap(p, give): the glove with its middle at p, how far a sphere of it is in the gun (negative) if one is deeper than
// give (the first found: at least so far on till it's out), else how far its nearest is off it (so far it may go without a look). gap.looked: how many places of the
// gun's shape it has looked at so far (what the search costs: Run).

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>
#include <vector>

#include "weaponwords.h"

namespace handleap {

inline constexpr bool kOnByDefault = true;
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }
inline std::atomic<bool> g_letGo{true};  // "letgoease"
inline bool LetGoOn() { return g_letGo.load(std::memory_order_relaxed); }

inline constexpr float kPerPicture = 0.018f;  // the most a shift that begins or ends moves the glove in a picture, beyond the hand's own way (his jump is 2 cm)
inline constexpr float kEase = 0.09f;         // seconds: how long such a shift takes, or longer to stay under that
inline constexpr float kWalk = 0.09f;         // seconds: the glove back to a hand 20 cm off, 6 to 7 pictures at 72 Hz ...
inline constexpr float kWalkMost = 0.11f;     // ... and 8 where the way round the gun is longer
inline constexpr float kWalkOver = 0.2f;      // metres done in kWalk
inline constexpr float kWalkFastest = 7.5f;   // m/s in its middle at the most (10 cm a picture at 72 Hz): a way longer than half a metre, round a launcher's tube, takes longer
inline constexpr float kLongest = 1.0f / 30.0f;  // a picture's time at the most: a hitch isn't a step

// 0 to 1, eased at both ends; its steepest is 1.5.
inline float Smooth(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}
inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length(const float* a) { return std::sqrt(Dot(a, a)); }
inline float Apart(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return Length(d);
}

// How far two places' turns are apart, as the sine of half the angle (rows: rotation | translation; pure turns).
inline float TurnedApart(const float* a, const float* b) {
    float square = 0.0f;
    for (int i = 0; i < 12; ++i)
        if (i % 4 != 3)
            square += (a[i] - b[i]) * (a[i] - b[i]);
    return std::sqrt(square / 8.0f);
}

// ---- The shift as drawn: what the solver has, plus what is still to go of a shift that began or ended at once ----
struct Drawn {
    bool on = false;      // the glove was kept out of a gun last picture
    bool easing = false;
    bool quick = false;
    float last[3] = {};   // the shift last drawn
    float from[3] = {};   // what there was to go as it began, and what still is
    float rest[3] = {};
    float t = 0.0f, whole = 0.0f;
};
struct Shift {
    bool on = false;       // kept out of the gun this picture (solved is its shift; off: none)
    bool fresh = false;    // ... from this picture on, or the solver put it elsewhere at once (collide::State::leap)
    bool quick = false;    // it ended for a hold (a magazine, a lever): as fast as a picture's most allows, no eased ends
    float seconds = 0.0f;
};
// out: the shift to draw the glove with. solved and out in the same space (hands.cpp's: the view's, so a gun that's gone makes no difference).
inline void Step(Drawn& d, const Shift& f, const float* solved, float* out) {
    static constexpr float kNone[3] = {};
    const float* now = f.on ? solved : kNone;
    if (!On() || f.seconds >= 0.1f) {  // (as before; or after a gap, a load or a scene: afresh)
        d = Drawn{};
        d.on = f.on;
        std::memcpy(d.last, now, sizeof(d.last));
        std::memcpy(out, now, sizeof(d.last));
        return;
    }
    const float dt = std::clamp(f.seconds, 0.0f, kLongest);
    if (f.on ? f.fresh || !d.on : d.on) {
        for (int i = 0; i < 3; ++i)
            d.from[i] = d.rest[i] = d.last[i] - now[i];
        const float length = Length(d.from);
        d.easing = length > 1e-5f && std::isfinite(length);
        d.quick = f.quick && !f.on;
        d.t = 0.0f;
        // (Smooth's steepest is 1.5 times its average: as long as that keeps a picture's step under the most.)
        d.whole = std::max(kEase, 1.5f * length * dt / kPerPicture);
    }
    d.on = f.on;
    if (d.easing) {
        d.t += dt;
        const float left = Length(d.rest);
        const float most = d.quick ? kPerPicture * std::min(dt * 72.0f, 1.0f) : kPerPicture;
        float to[3] = {};
        if (d.quick) {
            const float share = left > most ? 1.0f - most / left : 0.0f;
            for (int i = 0; i < 3; ++i)
                to[i] = d.rest[i] * share;
        } else {
            const float share = 1.0f - Smooth(d.whole > 0.0f ? d.t / d.whole : 1.0f);
            for (int i = 0; i < 3; ++i)
                to[i] = d.from[i] * share;
        }
        const float step = Apart(to, d.rest);
        const float share = step > most ? most / step : 1.0f;
        for (int i = 0; i < 3; ++i)
            d.rest[i] += (to[i] - d.rest[i]) * share;
        d.easing = Length(d.rest) > 1e-5f;
    }
    for (int i = 0; i < 3; ++i) {
        out[i] = now[i] + (d.easing ? d.rest[i] : 0.0f);
        d.last[i] = std::isfinite(out[i]) ? out[i] : 0.0f;
    }
}

// ---- Out of the gun on the side wanted ----
// From hand, its glove in the gun, the nearest place out of it going one way, with the ways near `want` (a unit vector; null: none) preferred: kSide metres
// of going for one straight along it, twice that for one along it over one the other way. False: none within kOutMost.
inline constexpr float kSide = 0.15f, kOutMost = 0.30f, kOutStep = 0.01f;
template <class Gap>
bool Out(const Gap& gap, const float* hand, const float* want, float* out) {
    float best = 1e9f, bestWay[3] = {}, bestAt = 0.0f;
    const auto look = [&](const float* way) {
        const float toward = want ? kSide * Dot(way, want) : 0.0f;
        for (float s = kOutStep; s <= kOutMost && s - toward < best; s += kOutStep) {
            const float p[3] = {hand[0] + way[0] * s, hand[1] + way[1] * s, hand[2] + way[2] * s};
            if (const float off = gap(p, 0.0f); off < 0.0f) {
                s += std::max(-off - kOutStep, 0.0f);
                continue;
            }
            best = s - toward, bestAt = s;
            std::memcpy(bestWay, way, sizeof(bestWay));
            break;
        }
    };
    if (want)
        look(want);
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            for (int z = -1; z <= 1; ++z) {
                const float n = std::sqrt(static_cast<float>(x * x + y * y + z * z));
                if (n == 0.0f)
                    continue;
                const float way[3] = {x / n, y / n, z / n};
                look(way);
            }
    if (best > 1e8f)
        return false;
    float in = bestAt - kOutStep, clear = bestAt;  // (halved down to the surface)
    for (int k = 0; k < 5; ++k) {
        const float mid = (in + clear) * 0.5f;
        const float p[3] = {hand[0] + bestWay[0] * mid, hand[1] + bestWay[1] * mid, hand[2] + bestWay[2] * mid};
        (gap(p, 0.0f) < 0.0f ? in : clear) = mid;
    }
    for (int i = 0; i < 3; ++i)
        out[i] = hand[i] + bestWay[i] * clear;
    return true;
}

// ---- The glove's way back to its hand, round the gun ----
inline constexpr int kCorners = 24;
struct Path {
    float at[kCorners][3];
    int n = 0;
    float length = 0.0f;
};
inline constexpr float kGraze = 0.003f;     // a place on the way this far in the gun is out of it (pushed out as it's drawn)
inline constexpr float kGrazeWay = 0.009f;  // ... between two of them (the gun's sides are thicker by far)
inline constexpr float kGrazeKept = 0.012f; // ... and on a way it's on already, the gun or the hand turned a little since it was found

// Straight from a to b, never deeper than give in the gun.
template <class Gap>
bool Straight(const Gap& gap, const float* a, const float* b, float give) {
    const float length = Apart(a, b);
    if (!(length < 100.0f))
        return false;  // (no number, or out of this world: no way, and no end to the steps below)
    for (float s = std::min(0.01f, length);;) {
        const float f = length > 0.0f ? s / length : 1.0f;
        const float p[3] = {a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f};
        const float off = gap(p, give);
        if (off < -give)
            return false;
        if (s >= length)
            return true;
        s = std::min(s + std::max(0.01f, off), length);
    }
}

inline void Measure(Path& path) {
    path.length = 0.0f;
    for (int k = 1; k < path.n; ++k)
        path.length += Apart(path.at[k], path.at[k - 1]);
}
inline void Ends(Path& path, const float* m, const float* to) {
    path.n = std::max(path.n, 2);
    std::memcpy(path.at[0], m, 3 * sizeof(float));
    std::memcpy(path.at[path.n - 1], to, 3 * sizeof(float));
}
template <class Gap>
bool Clear(const Gap& gap, const Path& path, float give) {
    for (int k = 1; k < path.n; ++k)
        if (!Straight(gap, path.at[k - 1], path.at[k], give))
            return false;
    return true;
}
inline void Drop(Path& path, int k) {
    std::memmove(path.at[k], path.at[k + 1], sizeof(path.at[0]) * static_cast<size_t>(path.n - k - 1));
    --path.n;
}
// Its corners that aren't needed (any more: the hand has gone on, the glove come round) left out.
template <class Gap>
void Tighten(const Gap& gap, Path& path) {
    for (int k = 1; k + 1 < path.n;)
        if (Straight(gap, path.at[k - 1], path.at[k + 1], kGraze))
            Drop(path, k);
        else
            ++k;
}

// The shortest way from one place to another round the gun, over a lattice of places kLattice apart with the first of them one (A*: the nearest to there first),
// then its corners pulled in as far as the gun lets them. A part of it in each picture: Run looks at `most` places of the gun's shape and leaves the rest for the
// next (all of it at once took up to 12 ms, most of a picture, in the very one the glove sets out in).
// A glove in a nook (between the M249's box and its grip) finds no way out over the wide lattice: once more over a finer one, then with the gun brushed deeper.
inline constexpr float kLattice[3] = {0.035f, 0.022f, 0.035f}, kDeepest[3] = {kGrazeWay, kGrazeWay, 0.016f};
inline constexpr float kAsFlies = 1.5f;  // what's left as the crow flies counts for more: far fewer places looked at, a way hardly longer once its corners are in
inline constexpr int kAcross = 32, kMostPlaces = 1500, kMostLost = 3;
inline constexpr int kLooksAPicture = 12000;  // ... at 72 Hz, about 1 ms; as many a second at any rate (LooksIn)
inline int LooksIn(float dt) { return static_cast<int>(static_cast<float>(kLooksAPicture) * std::clamp(dt * 72.0f, 0.5f, 2.0f)); }
enum class Found { kMore, kYes, kNone };
struct Seek {
    struct Place {
        float whole;   // the way so far and what's left as the crow flies (kAsFlies)
        int at, from;  // its number, and the place before it
        bool operator<(const Place& o) const { return whole > o.whole; }  // (the shortest on top)
    };
    bool on = false;
    int stage = 0;  // the lattice; the corners it doesn't need left out; the others pulled in
    float from[3] = {}, to[3] = {}, step = kLattice[0], give = kDeepest[0];
    int first[3] = {}, start = 0, places = 0;
    std::vector<int> before;         // the place before each, -1 not gone through
    std::vector<float> least;        // the shortest way to each so far
    std::vector<signed char> free;   // 1 clear of the gun, 0 not, -1 not looked at
    std::vector<Place> next;
    std::vector<int> way;            // the places of the way found
    size_t at = 0, on2 = 0, furthest = 0;
    int again = 0, corner = 1, half = 0;
    float in[3] = {}, out[3] = {};
    Path path;
    void PlaceOf(int n, float* p) const {
        const int k[3] = {n % kAcross, n / kAcross % kAcross, n / kAcross / kAcross};
        for (int i = 0; i < 3; ++i)
            p[i] = from[i] + static_cast<float>(k[i] - first[i]) * step;
    }
};
// lost: how many have found none. False: no memory for it (the game is a 32-bit one).
inline bool Start(Seek& s, const float* m, const float* to, int lost = 0) {
    constexpr int kAll = kAcross * kAcross * kAcross;
    s = Seek{};
    try {
        s.before.assign(kAll, -1), s.least.assign(kAll, 1e9f), s.free.assign(kAll, -1), s.next.reserve(4096);
    } catch (const std::bad_alloc&) {
        s = Seek{};
        return false;
    }
    std::memcpy(s.from, m, sizeof(s.from)), std::memcpy(s.to, to, sizeof(s.to));
    s.step = kLattice[std::clamp(lost, 0, 2)], s.give = kDeepest[std::clamp(lost, 0, 2)];
    for (int i = 0; i < 3; ++i)  // (the box's middle between the two)
        s.first[i] = std::clamp(kAcross / 2 - static_cast<int>(std::lround((to[i] - m[i]) * 0.5f / s.step)), 1, kAcross - 2);
    s.start = s.first[0] + kAcross * (s.first[1] + kAcross * s.first[2]);
    s.least[s.start] = 0.0f;
    s.next.push_back({Apart(m, to), s.start, s.start});
    return s.on = true;
}
// The place now gone through is the last before there: the way found, its corners next.
inline void Got(Seek& s, int last) {
    for (int n = last; n != s.start; n = s.before[n])
        s.way.push_back(n);
    std::reverse(s.way.begin(), s.way.end());
    s.path.n = 1;
    std::memcpy(s.path.at[0], s.from, sizeof(s.from));
    s.stage = 1, s.on2 = 1;
}
// to: where it goes now. The hand goes on as its way is looked for: held to where it was at the start, still in a nook or half in the gun, the search went over
// the whole room for a place that can't be come at, the hand long clear of it.
template <class Gap>
Found Run(Seek& s, const Gap& gap, const float* to, int most) {
    const int end = gap.looked + most;
    if (s.stage < 2 && Apart(s.to, to) > 0.005f) {
        std::memcpy(s.to, to, sizeof(s.to));
        for (int n = 0; s.stage == 0 && n < static_cast<int>(s.before.size()); ++n)
            if (s.before[n] >= 0) {  // (gone through already: from there now?)
                float p[3];
                s.PlaceOf(n, p);
                if (Apart(p, s.to) < 2.0f * s.step && Straight(gap, p, s.to, s.give))
                    Got(s, n);
            }
    }
    while (s.stage == 0) {
        if (gap.looked >= end)
            return Found::kMore;
        if (s.next.empty())
            return Found::kNone;
        std::pop_heap(s.next.begin(), s.next.end());
        const Seek::Place now = s.next.back();
        s.next.pop_back();
        if (s.before[now.at] >= 0 || !s.free[now.at])
            continue;
        float p[3], q[3];
        s.PlaceOf(now.at, p), s.PlaceOf(now.from, q);
        if (now.at != s.start) {  // (looked at only once it's the next to go through: most never are)
            if (s.free[now.at] < 0 && !(s.free[now.at] = gap(p, kGraze) >= -kGraze))
                continue;
            if (++s.places > kMostPlaces)
                return Found::kNone;
            if (!Straight(gap, q, p, s.give))
                continue;  // (from another place it may do)
        }
        s.before[now.at] = now.from;
        const float so = s.least[now.from] + Apart(p, q);
        s.least[now.at] = so;
        if (Apart(p, s.to) < 2.0f * s.step && Straight(gap, p, s.to, s.give)) {
            Got(s, now.at);
            break;
        }
        const int k[3] = {now.at % kAcross, now.at / kAcross % kAcross, now.at / kAcross / kAcross};
        for (int z = std::max(k[2] - 1, 0); z <= std::min(k[2] + 1, kAcross - 1); ++z)
            for (int y = std::max(k[1] - 1, 0); y <= std::min(k[1] + 1, kAcross - 1); ++y)
                for (int x = std::max(k[0] - 1, 0); x <= std::min(k[0] + 1, kAcross - 1); ++x) {
                    const int n = x + kAcross * (y + kAcross * z);
                    if (s.before[n] >= 0 || !s.free[n])
                        continue;
                    s.PlaceOf(n, q);
                    s.next.push_back({so + Apart(p, q) + kAsFlies * Apart(q, s.to), n, now.at});
                    std::push_heap(s.next.begin(), s.next.end());
                }
    }
    // From each place straight on to the furthest it can.
    while (s.stage == 1) {
        if (gap.looked >= end)
            return Found::kMore;
        float p[3];
        if (s.at < s.way.size() && s.on2 < s.way.size()) {
            s.PlaceOf(s.way[s.on2], p);
            if (Straight(gap, s.path.at[s.path.n - 1], p, kGraze)) {
                s.furthest = s.on2++;
                continue;
            }
        }
        if (s.at < s.way.size()) {
            if (s.path.n == kCorners - 1)
                return Found::kNone;
            s.PlaceOf(s.way[s.furthest], s.path.at[s.path.n++]);
            s.at = s.furthest + 1, s.furthest = s.at, s.on2 = s.at + 1;
        }
        if (s.at >= s.way.size()) {
            std::memcpy(s.path.at[s.path.n++], s.to, sizeof(s.to));
            s.stage = 2;
        }
    }
    // Each corner in towards the line past it, half of what's left at a time.
    for (; s.again < 3; ++s.again, s.corner = 1)
        for (; s.corner + 1 < s.path.n; ++s.corner, s.half = 0) {
            const float *a = s.path.at[s.corner - 1], *b = s.path.at[s.corner + 1];
            if (s.half == 0) {
                const float ab[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, square = Dot(ab, ab);
                const float ac[3] = {s.path.at[s.corner][0] - a[0], s.path.at[s.corner][1] - a[1], s.path.at[s.corner][2] - a[2]};
                const float f = square > 1e-9f ? std::clamp(Dot(ac, ab) / square, 0.0f, 1.0f) : 0.0f;
                for (int i = 0; i < 3; ++i)
                    s.in[i] = a[i] + ab[i] * f, s.out[i] = s.path.at[s.corner][i];
            }
            for (; s.half < 5; ++s.half) {
                if (gap.looked >= end)
                    return Found::kMore;
                const float mid[3] = {(s.in[0] + s.out[0]) * 0.5f, (s.in[1] + s.out[1]) * 0.5f, (s.in[2] + s.out[2]) * 0.5f};
                const bool clear = Straight(gap, a, mid, kGraze) && Straight(gap, mid, b, kGraze);
                std::memcpy(clear ? s.out : s.in, mid, sizeof(mid));
            }
            std::memcpy(s.path.at[s.corner], s.out, sizeof(s.out));
        }
    return Found::kYes;
}

// The way is chosen as it sets out and kept: only its end goes on with the hand (found afresh in every picture, there was now and then none from half way, and
// the glove went straight through the gun). The glove stands where it is while it's looked for, a picture or two as a rule; so too where the gun comes into the
// way it has.
struct Walk {
    bool on = false;
    bool waiting = false;  // its way still looked for
    bool round = false;    // round the gun (else nothing of it between them)
    bool none = false;     // no way round the gun found: straight
    float waited = 0.0f;
    float t = 0.0f, whole = 0.0f, length = 0.0f;  // since it set out, or since where it goes to or its way changed at once; how long it takes, how long the way was
    float lead = 0.0f;     // Eased's: the speed it had then
    float speed = 0.0f;    // m/s along its way last picture, and what was left of it
    float left = 0.0f;
    float give = kGrazeKept;  // how deep the way it has may brush the gun
    int lost = 0;          // searches of this walk's that found none (kMostLost: never one after the other for good)
    int again = 0;         // times it was eased afresh
    Path path;             // what's left of it: from the glove to where it goes (the gun's space)
    Seek seek;
};
inline constexpr float kWaitMost = 0.16f;  // seconds the glove waits for its way at the most: then straight, said in the log
inline constexpr float kFurther = 0.02f;  // metres longer from one picture to the next beyond the hand's own way: it goes somewhere else, eased afresh

// Smooth, begun at a speed: lead 0 to 3, in what's left over the time it has.
inline float Eased(float u, float lead) {
    u = std::clamp(u, 0.0f, 1.0f);
    return Smooth(u) + lead * u * (1.0f - u) * (1.0f - u);
}

// Its way looked for before it sets out (not on it yet): the glove then needn't wait for it.
template <class Gap>
void Ahead(Walk& w, const Gap& gap, const float* m, const float* to, float seconds) {
    if (w.seek.on && Apart(w.seek.from, m) > 0.03f)
        w.seek = Seek{};
    if (w.seek.on || (!Straight(gap, m, to, kGraze) && Start(w.seek, m, to)))
        Run(w.seek, gap, to, LooksIn(seconds));
}

// The glove from m towards `to`, this picture's part of its way there: m moved. True: it's there (the walk is over). own: the hand's own way in this picture
// (metres). meant: the most of its way it goes in a picture as things are (0 waiting).
template <class Gap>
bool StepWalk(Walk& w, const Gap& gap, float* m, const float* to, float own, float seconds, float* meant = nullptr) {
    Path& path = w.path;
    const float dt = std::clamp(seconds, 0.0f, kLongest);
    if (meant)
        *meant = 0.0f;
    if (!w.on) {
        Seek ahead = std::move(w.seek);
        w = Walk{};
        w.seek = std::move(ahead);
        w.on = w.waiting = true;
    }
    if (w.waiting)
        path.n = 2;
    Ends(path, m, to);
    bool afresh = false;
    if (w.waiting && Straight(gap, m, to, kGraze))
        w.waiting = false, afresh = true, w.seek = Seek{};
    else if (!w.waiting && !w.none && !Clear(gap, path, w.give))
        w.waiting = true, w.waited = w.speed = 0.0f;
    // Its way, a part of the search for it in each picture.
    if (w.seek.on && Apart(w.seek.from, m) > 0.03f)
        w.seek = Seek{};  // (the glove is elsewhere by now)
    if (w.waiting && !w.seek.on && w.lost < kMostLost && !Start(w.seek, m, to, w.lost))
        w.lost = kMostLost;
    if (w.waiting && w.seek.on) {
        const Found found = Run(w.seek, gap, to, LooksIn(dt));
        if (found != Found::kMore) {
            Path way = w.seek.path;
            w.give = std::max(kGrazeKept, w.seek.give + 0.003f);
            w.seek = Seek{};
            if (found == Found::kYes)
                Ends(way, m, to);  // (the hand has gone on since)
            if (found == Found::kYes && Clear(gap, way, w.give)) {
                path = way;
                afresh = w.round = true, w.waiting = false;
            } else {
                w.lost += found == Found::kNone;
            }
        }
    }
    if (w.waiting) {
        w.waited += dt;
        if (w.lost < kMostLost && w.waited < kWaitMost)
            return false;
        w.waiting = false, w.seek = Seek{};
        w.round = false, path.n = 2;
        Ends(path, m, to);
        afresh = w.none = true;
    }
    Tighten(gap, path);
    Measure(path);
    // Eased; afresh, from the speed it has, where what's left is suddenly longer (the hand out on the other side as the glove came to the near one: it did all of
    // that in the picture it had left, 17 cm at once on the SMAW's tube).
    if (afresh || path.length > w.left + own + kFurther) {
        w.again += w.whole > 0.0f;
        w.t = 0.0f;
        w.length = path.length;
        w.whole = std::max(std::clamp(kWalk * path.length / kWalkOver, kWalk, kWalkMost), 1.5f * path.length / kWalkFastest);
        w.lead = path.length > 1e-4f ? std::clamp(w.speed * w.whole / path.length, 0.0f, 3.0f) : 0.0f;
    }
    if (meant)
        *meant = std::max(1.5f, w.lead) * w.length / w.whole * dt;
    const float before = Eased(w.t / w.whole, w.lead);
    w.t += dt;
    if (w.t >= w.whole - 1e-4f) {
        w = Walk{};
        std::memcpy(m, to, 3 * sizeof(float));
        return true;
    }
    float go = path.length * (Eased(w.t / w.whole, w.lead) - before) / std::max(1.0f - before, 1e-4f);
    w.speed = dt > 0.0f ? go / dt : 0.0f;
    w.left = path.length - go;
    while (path.n > 2 && go > Apart(path.at[1], path.at[0])) {
        go -= Apart(path.at[1], path.at[0]);
        Drop(path, 0);
    }
    // (Between two corners the way may brush the gun a little deeper than a picture is to show: there on along it till it doesn't, 2 cm at the most.)
    const float piece = Apart(path.at[1], path.at[0]);
    float p[3];
    for (float on = 0.0f; on < 0.021f; on += 0.004f) {
        const float f = piece > 1e-9f ? std::min((go + on) / piece, 1.0f) : 1.0f;
        for (int i = 0; i < 3; ++i)
            p[i] = path.at[0][i] + (path.at[1][i] - path.at[0][i]) * f;
        if (on == 0.0f)
            std::memcpy(m, p, sizeof(p));
        if (gap(p, kGraze) >= -kGraze) {
            std::memcpy(m, p, sizeof(p));
            break;
        }
    }
    std::memcpy(path.at[0], m, 3 * sizeof(float));
    return false;
}

// ---- What collide.cpp keeps of it from picture to picture (collide::State::leap; the gun's model space) ----
struct Keep {
    Walk walk;
    bool toSide = false;       // the walk is to the side the hand is leaving to, the hand still in the gun (want)
    bool known = false;        // where the hand's own glove was last clear of the gun
    float clear[3] = {};
    bool guessed = false;      // it started in the gun with no side known: out the least way till the hand's own way says
    float since = 0.0f;        // ... this long ago
    float going[3] = {};       // ... and the hand's way over the last kGoingOver
    float want[3] = {};
    bool fresh = false;        // this picture's shift isn't the last one's gone on (Shift::fresh)
    bool wasOut = false;       // the hand has been clear of the gun since it set out: in it again, it goes to the side the hand went in by
    bool soon = false;         // the glove may be on another side than the hand: round to it as soon as the hand is clear, not only 20 cm off
    float round = 0.0f;        // seconds, 0 never: a hand clear of the gun for so long and its glove still kept off it by the gun between them, round to it too. (A mounted gun swings onto a hand and
    float clearFor = 0.0f;     // past it, and stays: the glove was on its other side for 1.3 s, 2026-12-23. The caller's, every picture: roofhands.inc. The gun in the other hand moves on by itself.)
    float meant = 0.0f;        // the most of its way round a picture is meant to take it as things are (this picture's; 0 not on its way): JumpedOver
    float off = 0.0f;          // the glove's distance off its hand last picture
    int walks = 0, noWays = 0; // counted (kept through a Reset), and those with no way round the gun found: straight
    int looked = 0;            // places of the gun's shape looked at for all this in this picture, and the time it took (ms), the most of this walk's
    float ms = 0.0f;
    int pictures = 0;          // ... and how many its way was looked for in
};
inline constexpr float kGoingOver = 0.1f;      // seconds
inline constexpr float kLeaves = 0.012f;       // metres of that (0.12 m/s kept up): the hand is leaving that way
inline constexpr float kAlongGun = 0.8f;       // ... not along the gun
inline constexpr float kFarIn = 0.32f;         // metres off a hand still in the gun: only then on its way (else once the hand is out of it: which side is known then)
// Metres off the hand, m/s going further: 20 cm off soon, the way round looked for by then. (Not from less: a hard slap ends 14 to 16 cm off, and a share of the
// search is over 1 ms where the solver has 0.3 for a picture: tools/collidetest.cpp.)
inline constexpr float kAheadOff = 0.165f, kGoingOff = 0.4f;
inline constexpr float kSoonOff = 0.02f;       // metres off the hand at least for that
inline constexpr float kStillStarting = 0.12f; // seconds after its start the glove is still on its way out: the other side at once, eased; later round the gun

// A glove that moved more than this in a picture (metres) with its hand still under 3 cm has jumped (hands.cpp's two lines): 8 cm, or on its way round the gun
// what that is meant to take it, a fifth more, and what the hand and the gun's surface add.
inline float JumpedOver(const Keep& k, float own) {
    return k.meant > 0.0f ? std::max(0.08f, k.meant * 1.2f + own + kFurther) : 0.08f;
}

// The right hand on the pistol grip: drawn as the game's own hand there once it's eased onto it (hands.cpp, RightGlove: its blend at 1), but while what held its
// glove off the gun still runs out as the glove of its own, on the same grip, moved by what's left (at the blend's end up to 15 cm of it went in a picture).
inline bool OnGripYet(bool onGrip, float blend, bool ownKnown, const float* shift) {
    return onGrip && blend >= 1.0f && !(ownKnown && Length(shift) > 1e-4f);
}

// ---- The words ----
// "gloveease 0/1", "letgoease 0/1", taken out of weapon.txt's text (blanks in its place). A line that's gone is its default again. text: null is no file.
inline bool TakeWord(char* text, const char* word, bool byDefault) {
    bool on = byDefault;
    for (char* line = text; line && *line;) {
        char* end = line + std::strcspn(line, "\r\n");
        const char kept = *end;
        *end = 0;
        if (const char* at = weaponwords::WordAt(line, word)) {
            const char* number = at + std::strlen(word);
            char* after = nullptr;
            const long v = std::strtol(number, &after, 10);
            on = after == number || v != 0;
            std::memset(line, ' ', static_cast<size_t>(end - line));
        }
        *end = kept;
        line = end + std::strspn(end, "\r\n");
    }
    return on;
}
// True: it changed.
inline bool ReadWords(char* text) {
    const bool on = TakeWord(text, "gloveease", kOnByDefault), letGo = TakeWord(text, "letgoease", kOnByDefault);
    const bool was = g_on.exchange(on, std::memory_order_relaxed), letGoWas = g_letGo.exchange(letGo, std::memory_order_relaxed);
    return was != on || letGoWas != letGo;
}

}  // namespace handleap
