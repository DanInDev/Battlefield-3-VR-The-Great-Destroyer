#pragma once
// Arms that hold or do something are never left out of a scene (weapon.txt "scenehold 1", on without a line; 0: as before it). docs/research/scene-hands.md.
//
// "scenearms" (hangarms.h) leaves his arms out of a scripted moment while they're off the flat game's 55 degree picture: the headset shows 106, and a hand that only
// hangs there was never meant to be seen. But the flat game's makers let hands at work go out of that picture as well, and those were taken with it: both hands round
// the toy dinosaur at Thunder Run's start (the toy floated, 5616 of 6828 pictures, 2026-12-22), the hand on the rope down the building at Night Shift (858 of 983).
// Told apart by what every one of the campaign's scenes has his arms do (the game's own 140 clips of them, read 2026-12-23): the hands that only hang are open and
// still in his own chest's frame (the owner's own after the gas mask: 15.4 cm from its fingertips to its palm; the prisoner's at Fear No Evil's end: 16 and 18 cm and
// 9 cm a second at the most in 92 s); the ones at work are closed round something (the rope 7.7 to 9.3 cm) or on their way (over 25 cm a second).
// So, off that picture, arms stay:
//   closed   either hand's fingers within kClosed of its palm
//   moving   either palm against its own collar bone, by kMoved in kSpan pictures, and kAfter pictures more, once a hand has closed or held a thing in this camera's run: open
//            hands that only swing or push (the walk on the carrier, the van's push) are left out off the picture as they were
//   a thing  held in the hands and known by its own mesh (kThings: too big for closed fingers), from the first picture it's at his palm to the camera's end (kHeldWithin: the
//            execution's Solomon holds the very same toy, 2.5 m from the player's tied hands, and there nothing may keep the arms): a thing of the world's, which
//            the stencil "scenearms" asks doesn't mark; while it's drawn nothing at all leaves the arms out
// "scenehold 2", for a look: anything else that rides with a palm too (Riders: a rigid mesh of the world's whose middle keeps its place in a palm that moves). With 1 such a
// thing is only named in the log at the scene's end, by its mesh's numbers.
//
// The other two reasons ("at rest", "a gun's hold with no gun") are as they were: they ask what a hand's shape is, and closed fingers are a gun's hold.
//
// Pure, header only: hangarmsrun.h runs it, tools/sceneholdtest.cpp tests it.

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "hangarms.h"

namespace scenehold {

constexpr bool kOnByDefault = true;

// ---- Things held in a scene, by their own mesh (tools/gamesounds --mesh; the base vertex is whatever the game gives it) ----
struct Thing {
    uint32_t count, start;
    const char* what;
    bool byPlace;  // others hold one like it: his only at his palm
};
inline constexpr Thing kThings[] = {
    {16626, 0, "the toy dinosaur", true}, {864, 16626, "the toy dinosaur", true}, {17490, 17490, "the toy dinosaur", true},  // (its two materials, its depth pass)
    {1359, 0, "the adrenaline injector", false}, {1359, 1359, "the adrenaline injector", false},                            // (... and its depth pass)
};
inline const Thing* ThingOf(uint32_t count, uint32_t start) {
    for (const Thing& t : kThings)
        if (t.count == count && t.start == start)
            return &t;
    return nullptr;
}

// ---- At his palm ----
// Both palms' middles and a thing's from the scene's camera (metres, the world's axes, which the arms' space has too).
struct Palms {
    bool have[2] = {};  // right, left
    float at[2][3] = {};
    float turn[2][9] = {};  // ... each palm's own axes, by rows
};
constexpr float kHeldWithin = 0.25f;  // (the toy's own middle: 5 cm to its sides, 7 to its ends)
constexpr float kFar = 99.0f;
inline Palms PalmsOf(const hangarms::Hands& h, const double* eye) {
    Palms p;
    for (int k = 0; k < 2; ++k) {
        const int palm = k ? hangarms::kLeftPalm : hangarms::kRightPalm;
        if (!h.have[palm])
            continue;
        float at[3];
        hangarms::Moved(h.m[palm], hangarms::kBind[palm], at);
        for (int i = 0; i < 3; ++i) {
            p.at[k][i] = static_cast<float>(at[i] - eye[i]);
            for (int c = 0; c < 3; ++c)
                p.turn[k][i * 3 + c] = h.m[palm][i * 4 + c];
        }
        p.have[k] = std::isfinite(p.at[k][0] + p.at[k][1] + p.at[k][2]);
    }
    return p;
}
// Whether a placement's three rows are one: turned, and scaled alike all ways.
inline bool Placement(const float* m) {
    float s[3];
    for (int c = 0; c < 3; ++c)
        s[c] = m[c] * m[c] + m[4 + c] * m[4 + c] + m[8 + c] * m[8 + c];
    return s[0] > 0.04f && s[0] < 25.0f && std::fabs(s[1] - s[0]) < 0.04f * s[0] && std::fabs(s[2] - s[0]) < 0.04f * s[0] && std::isfinite(m[3] + m[7] + m[11]);
}
// How far the nearer palm is, kFar with none known; hand: which.
inline float FromPalm(const Palms& p, const float* at, int* hand = nullptr) {
    float least = kFar;
    for (int k = 0; k < 2; ++k) {
        if (!p.have[k])
            continue;
        const float d[3] = {at[0] - p.at[k][0], at[1] - p.at[k][1], at[2] - p.at[k][2]};
        if (const float off = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); off < least) {
            least = off;
            if (hand)
                *hand = k;
        }
    }
    return least;
}

// ---- Riding with a palm ----
constexpr float kRideWithin = 0.15f;  // its middle from the palm's
constexpr float kRideSlip = 0.02f;    // ... and its place in the palm keeps to this
constexpr float kRideFar = 0.06f;     // while the palm goes so far, all its ways added
constexpr int kRideFor = 12;          // pictures
struct Rider {
    uint32_t count = 0, start = 0;
    int hand = 0, pictures = 0, missed = 0;
    float at[3] = {};    // its place in the palm, the first picture's
    float palm[3] = {};  // the palm, the last picture's
    float way = 0.0f;
    float from = 0.0f;   // its middle from the palm's
    bool rides = false, seen = false;
};
struct Riders {
    static constexpr int kMost = 6;
    Rider r[kMost];
    // A draw of something with its middle at (from the camera), the palms the last picture's.
    void Note(uint32_t count, uint32_t start, const Palms& p, const float* at) {
        int hand = 0;
        const float from = FromPalm(p, at, &hand);
        if (!(from < kRideWithin))
            return;
        Rider* free = nullptr;
        for (Rider& t : r) {
            if (t.pictures && t.count == count && t.start == start) {
                if (!t.seen)
                    Go(t, p, at, from);
                return;
            }
            if (!t.pictures && !free)
                free = &t;
        }
        if (!free)
            return;
        *free = Rider{};
        free->count = count, free->start = start, free->hand = hand, free->pictures = 1, free->seen = true, free->from = from;
        In(p, hand, at, free->at);
        std::copy(p.at[hand], p.at[hand] + 3, free->palm);
    }
    // Once a picture: those not drawn in it a while let go of. True: something rides.
    bool Step() {
        bool any = false;
        for (Rider& t : r) {
            if (!t.pictures)
                continue;
            t.missed = t.seen ? 0 : t.missed + 1;
            t.seen = false;
            if (t.missed > 3)
                t = Rider{};
            any = any || t.rides;
        }
        return any;
    }

private:
    static void In(const Palms& p, int hand, const float* at, float* out) {
        for (int c = 0; c < 3; ++c)
            out[c] = p.turn[hand][c] * (at[0] - p.at[hand][0]) + p.turn[hand][3 + c] * (at[1] - p.at[hand][1]) + p.turn[hand][6 + c] * (at[2] - p.at[hand][2]);
    }
    static void Go(Rider& t, const Palms& p, const float* at, float from) {
        float now[3];
        t.seen = true;
        const bool have = p.have[t.hand];
        if (have)
            In(p, t.hand, at, now);
        if (!have || std::sqrt((now[0] - t.at[0]) * (now[0] - t.at[0]) + (now[1] - t.at[1]) * (now[1] - t.at[1]) + (now[2] - t.at[2]) * (now[2] - t.at[2])) > kRideSlip) {
            const Rider was = t;
            t = Rider{};
            t.count = was.count, t.start = was.start, t.hand = was.hand, t.pictures = 1, t.seen = true, t.from = from;
            if (have)
                std::copy(now, now + 3, t.at), std::copy(p.at[t.hand], p.at[t.hand] + 3, t.palm);
            return;
        }
        const float* q = p.at[t.hand];
        t.way += std::sqrt((q[0] - t.palm[0]) * (q[0] - t.palm[0]) + (q[1] - t.palm[1]) * (q[1] - t.palm[1]) + (q[2] - t.palm[2]) * (q[2] - t.palm[2]));
        std::copy(q, q + 3, t.palm);
        t.from = from;
        ++t.pictures;
        t.rides = t.rides || (t.pictures >= kRideFor && t.way > kRideFar);
    }
};

// ---- Closed ----
constexpr float kClosed = 0.125f;  // (metres; the owner's hanging hand 0.154, the widest of the ropes' 0.105)
// How near its palm's middle the second nearest of a hand's four fingertips is (its thumb not asked: it lies there on an open hand too); 9 where it can't be read.
inline float Grip(const hangarms::Hands& h, int tips, int palm) {
    if (!h.have[palm])
        return 9.0f;
    float p[3], q[3], least = 9.0f, second = 9.0f;
    hangarms::Moved(h.m[palm], hangarms::kBind[palm], p);
    for (int k = tips + 1; k < tips + 5; ++k) {
        if (!h.have[k])
            return 9.0f;
        hangarms::Moved(h.m[k], hangarms::kBind[k], q);
        const float d = std::sqrt((q[0] - p[0]) * (q[0] - p[0]) + (q[1] - p[1]) * (q[1] - p[1]) + (q[2] - p[2]) * (q[2] - p[2]));
        if (d < least)
            second = least, least = d;
        else
            second = std::min(second, d);
    }
    return std::isfinite(second) ? second : 9.0f;
}
inline float Grip(const hangarms::Hands& h) {
    return std::min(Grip(h, hangarms::kRightTips, hangarms::kRightPalm), Grip(h, hangarms::kLeftTips, hangarms::kLeftPalm));
}

// ---- Moving ----
struct Collars {
    bool have[2] = {};  // (right, left: as Forearms)
    float m[2][12] = {};
};
constexpr uint8_t kCollarBones[2] = {118, 45};  // (the upper arms' first bones, in truth: its limits stand by them, so they're kept)
inline void Take(Collars& c, const uint8_t* list, int count, const float* palette) {
    for (int i = 0; i < count; ++i)
        for (int k = 0; k < 2; ++k)
            if (list[i] == kCollarBones[k] && !c.have[k] && hangarms::Rigid(palette + i * 12)) {
                c.have[k] = true;
                std::copy(palette + i * 12, palette + i * 12 + 12, c.m[k]);
            }
}
constexpr float kSpan = 0.08f;       // seconds a way is measured over, at least (six pictures at 72 a second)
constexpr float kMoved = 0.252f;     // metres a second
constexpr float kCut = 0.10f;        // so far in one picture: put there by a cut, not moved ...
constexpr float kCutSpeed = 7.2f;    // ... nor at fewer than 72 pictures a second so fast
constexpr float kAfter = 0.25f;      // seconds more: the turning point of a hand that swings
constexpr int kKept = 24;            // places of a hand, pictures (the span at 250 a second)

struct State {
    float at[2][kKept][3] = {};
    float when[2][kKept] = {};  // seconds, the run's own
    int count[2] = {};       // places kept of each hand
    int next[2] = {};
    float clock = 0.0f;
    float moving = 0.0f;     // seconds left of its going on
    bool thing = false;      // held in this camera's run
    bool worked = false;     // a hand closed, or a thing held, in it
};
struct Busy {
    bool closed = false, moving = false, thing = false;
    float grip = 9.0f;
    bool Any() const { return closed || moving || thing; }
};
// Once a picture of a scene (run pictures old; 0: none, all forgotten): thing, one of kThings at his palm in it; dt, seconds since the last.
inline Busy Step(State& s, int run, const hangarms::Hands& h, const Collars& c, bool thing, float dt) {
    if (run <= 0) {
        s = State{};
        return {};
    }
    if (run == 1)
        s = State{};  // (another camera's: its first picture)
    dt = std::clamp(dt, 0.0f, 0.1f);
    s.clock += dt;
    bool moved = false;
    for (int k = 0; k < 2; ++k) {
        const int palm = k ? hangarms::kLeftPalm : hangarms::kRightPalm;
        if (!h.have[palm] || !c.have[k]) {
            s.count[k] = 0;
            continue;
        }
        float p[3], q[3];
        hangarms::Moved(h.m[palm], hangarms::kBind[palm], p);
        hangarms::Into(c.m[k], p, q);
        const auto off = [&q](const float* o) { return std::sqrt((q[0] - o[0]) * (q[0] - o[0]) + (q[1] - o[1]) * (q[1] - o[1]) + (q[2] - o[2]) * (q[2] - o[2])); };
        if (!std::isfinite(q[0] + q[1] + q[2]) || (s.count[k] && !(off(s.at[k][(s.next[k] + kKept - 1) % kKept]) < std::max(kCut, kCutSpeed * dt))))
            s.count[k] = 0;
        for (int b = 1; b <= s.count[k]; ++b) {  // (from the newest place back to the first old enough)
            const int i = (s.next[k] + kKept - b) % kKept;
            if (const float for_ = s.clock - s.when[k][i]; for_ >= kSpan) {
                moved = moved || off(s.at[k][i]) > kMoved * for_;
                break;
            }
        }
        std::copy(q, q + 3, s.at[k][s.next[k]]);
        s.when[k][s.next[k]] = s.clock;
        s.next[k] = (s.next[k] + 1) % kKept;
        s.count[k] = std::min(s.count[k] + 1, kKept);
    }
    s.moving = moved ? kAfter : std::max(s.moving - dt, 0.0f);
    s.thing = s.thing || thing;
    Busy b;
    b.grip = Grip(h);
    b.closed = b.grip < kClosed;
    s.worked = s.worked || b.closed || s.thing;
    b.moving = s.moving > 0.0f && s.worked;
    b.thing = s.thing;
    return b;
}

}  // namespace scenehold
