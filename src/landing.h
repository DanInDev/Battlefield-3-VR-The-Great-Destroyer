#pragma once
// Whatever is let go of lands on what is there (the owner, 2026-12-22: "even sometimes like dropping a magazine on top of a box or certain area it would
// still sink through.. does the collision now work for every single level especially when I'm prone?").
//
// Why it sank. A loose thing (loose.h) asked for the ground straight down from its own middle. The player sits in his room: his real hand goes into a
// crate, a desk or, prone (his eye 0.3 m over the game's ground), 10 to 40 cm under the floor, and what it lets go of there starts below the surface: the
// ray down finds the next one, or nothing. And some floors have no detail shape at all (ground.cpp, CastBoth).
//
// What's done, for each thing in the world:
//   THE START (Check). The way from the eye, which is always in the open, to where it was let go of. Something met on it: it begins on the near side, on a
//     top or a floor lying on it by its own shape, before a wall falling from there. What must not catch it: a rail, a branch, a wire (Check says how it
//     tells), and what the hand has reached over or round. Each hand's own way is looked at all the time (the scouts), so mostly it's known the very frame
//     the hand opens; else two to four frames on.
//   THE WAY (the chain). Each thing keeps one point known to be in the open (clear); each ray goes from there to a tenth of a second ahead of it, so
//     however late, or lost, an answer is, nothing on its way is ever passed: what is met is a plane before it's there, and one passed all the same is
//     put back where it went in. The ground under it is asked from the height of that point, never from its middle.
//   ITS ENDS. Near the ground its two far ends are felt for from its middle, so an end meets the side of a crate, a step, a kerb.
//   AT REST its ground is asked again every quarter second (loose.cpp), of a ray hardly older than that, and what its ends lie on is felt for in that time
//     too: broken or driven away, it falls on, half a second later at most (a casing: two).
//
// Pure and header only: no game calls. landingrun.cpp gives it the game's rays (ground::Way), tools/landingtest.cpp a made-up world's, late and lost.
// Places are the world's (metres, y up).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace landing {

// ---------------------------------------------------------------- numbers
constexpr uint32_t kFlags = 0xB5;       // the rays': the detail shapes; not water, bodies, characters, triggers (ground.cpp)
constexpr float kUp = 0.55f;            // a normal's up from here: a top or a floor it can lie on; under it a wall
constexpr float kTouch = 0.005f;        // m: met this near the place, it's at the surface, not behind it
constexpr float kThin = 0.06f;          // m along the line: a steep thing thinner than this (a wire fence, a sheet, a door) doesn't catch
constexpr float kNarrow = 0.07f;        // m to both sides of where it was met, nothing of it there: a rail, a post, a branch
constexpr int kThinMost = 4;            // so many of those passed on one line at most
constexpr float kHollow = 0.25f;        // m behind a thin one, another face: both are one hollow thing's (a wall of two sheets, a car's door)
constexpr float kLid = 0.60f, kFarSide = 1.6f;  // m: something over the place and something behind it: inside a box of thin boards
constexpr float kHeadApart = 0.08f;     // m: the drawn head this far from the soldier's own eye, the way between them is looked at too
constexpr float kLostAfter = 0.4f;      // s without an answer: asked again
constexpr float kAhead = 0.10f;         // s of flight asked ahead
constexpr float kSilent = 0.35f;        // s without any answer: the caller's guess of the ground counts again
constexpr float kScoutEvery = 0.028f;   // s from one look along a hand's way to the next
constexpr float kScoutPast = 0.30f;     // m: a hand's look goes on past it: what it's about to go through is known before it does
constexpr float kScoutGood = 0.15f;     // s a look counts
constexpr float kScoutNear = 0.10f, kScoutNearAhead = 0.25f, kScoutNearFloor = 0.45f;  // m from where the hand was looked at (the ground goes further)
constexpr float kWallStands = 1.0f;     // s what was met counts without being met again (while the thing moves)
constexpr float kRecheck = 0.2f;        // s: at rest, what it lies on is looked at again, all of it in this time (the ground's own ray hardly older: loose
                                        // asks for it every 0.25 s, so each time)
constexpr float kRecheckSmall = 2.0f;   // s: ... a casing's
constexpr float kMetLate = 0.5f;        // s in the world before it was first seen here ("landing" turned on meanwhile): it stays where it is
constexpr float kHandOpen = 0.25f;      // m round where a hand was last known to be by a way in the open
constexpr float kSmallEvery = 0.05f;    // s from one ray of a casing's way to the next
constexpr int kWalls = 5;               // faces kept about each: one on its way, two at each end

// ---------------------------------------------------------------- small maths
struct V {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V Cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Len(V a) { return std::sqrt(Dot(a, a)); }
inline V Unit(V a) {
    const float l = Len(a);
    return l > 1e-9f ? a * (1.0f / l) : V{};
}
inline V Load(const float* p) { return {p[0], p[1], p[2]}; }
inline void Store(V a, float* p) { p[0] = a.x, p[1] = a.y, p[2] = a.z; }
inline bool Fine(V a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }

// ---------------------------------------------------------------- the world's rays
struct Met {
    bool hit = false;
    V point, normal;       // where, and out of it
    float along = 0.0f;    // 0 at from, 1 at to
    bool terrain = false;  // the ground itself: never thin, never narrow
    int kind = 0;          // the caller's own (ground::What)
    int material = -1;
    bool coarse = false;   // the coarse shapes alone have it
};
struct Rays {
    void* user = nullptr;
    uint32_t (*ask)(void* user, V from, V to) = nullptr;             // its serial; 0: not now (ask again)
    int (*back)(void* user, uint32_t serial, Met& out) = nullptr;    // 1 back, 0 not yet, -1 lost
    // The floor the soldier stands on where no ray sees one (stood.h), between top and the place straight under it: its height. Null: none.
    bool (*unseen)(void* user, V top, V under, float& height) = nullptr;
    // No rays to be had now (turned off, resting after a fault, a bf3.exe not known): the caller's guess of the ground counts at once. Null: never so.
    bool (*none)(void* user) = nullptr;
};
// One ray asked for till it's answered.
struct Ask {
    V from, to;
    uint32_t serial = 0;
    float waited = 0.0f;
    bool wanted = false, back = false;
    Met met;
    void Set(V a, V b) { *this = Ask{}, from = a, to = b, wanted = true; }
    // Asked, waited for, asked again when lost. True once it's back.
    bool Step(const Rays& rays, float dt) {
        if (!wanted || back)
            return true;
        if (serial) {
            const int r = rays.back(rays.user, serial, met);
            if (r == 1)
                return back = true;
            waited += dt;
            if (r < 0 || waited > kLostAfter)
                serial = 0;
        }
        if (!serial)
            serial = rays.ask(rays.user, from, to), waited = 0.0f;
        return false;
    }
};

// ---------------------------------------------------------------- the start
enum class Verdict : uint8_t { kWaiting, kOpen, kOn, kBefore };
// A face a line met: a top or a floor (kOn), or a wall (kBefore); none: kOpen.
struct Face {
    Verdict verdict = Verdict::kOpen;
    V point, normal;       // where a thing behind it is put: straight over where it was let go of where that's the same or another top, else where the line met it
    Met met;
    bool ahead = false;    // met behind the place looked at: known before anything's through it
    float age = 0.0f;
    bool Have() const { return verdict == Verdict::kOn || verdict == Verdict::kBefore; }
    bool Wide() const { return met.terrain; }  // goes on round it: the ground itself
};

// The line from the eye to a place, and what lies on it. Met something, one more look round it (all its rays at once) tells what it is:
//   - reached over or round: from the eye along the face met, then straight through it, both clear: the hand went over the crate, round the corner, and is
//     in the open there (a hand pushed INTO it comes out the wrong way: the second leg goes through the face);
//   - narrow: 7 cm to both sides of the place met nothing of it: a rail, a post, a branch;
//   - thin: a ray back from 6 cm behind the face finds its far side: a wire fence, a sheet. Only a steep one is let pass so: a thin top (a desk, a
//     plank, a car's roof) is still a top, unless it's narrow too (a rail's own top); and not one that is a side of something hollow: another face 25 cm
//     behind it (a wall of two sheets, a car's door), or a lid over the place and a far side behind it (a crate of boards);
//   - else it's there: a top or a floor (kOn), a wall (kBefore). The terrain is both without a second look.
// Passed, the line goes on behind it to the next thing. Soldiers never stop these rays (kFlags). Asked to look on past the place (beyond: the hands' own
// looks), what it meets there is told as well (face, ahead): the ground the hand is about to go through.
struct Check {
    enum class Stage : uint8_t { kIdle, kLine, kAround, kHollow, kDone };
    Stage stage = Stage::kIdle;
    Verdict verdict = Verdict::kWaiting;  // the place's own: in the open, or behind a top or a wall (face)
    Face face;
    V from, at;            // the line's start (in the open) and the place
    int passed = 0;        // thin things passed
    float took = 0.0f, since = 0.0f;  // s to the verdict; s since
    const char* why = "";

    void Begin(V eye, V place, float past = 0.0f) {
        const Face before = face;
        const float age = face.age + since;
        *this = Check{};
        from = begin_ = eye, at = place, past_ = past;
        if (before.Have() && age < 1.0f)
            known_ = before, known_.age = age;
        Line();
    }
    bool Done() const { return stage == Stage::kDone; }
    bool Caught() const { return Done() && (verdict == Verdict::kOn || verdict == Verdict::kBefore); }
    void Step(const Rays& rays, float dt) {
        if (stage == Stage::kDone)
            since += dt;
        if (stage == Stage::kIdle || stage == Stage::kDone)
            return;
        took += dt;
        bool all = true;
        for (int i = 0; i < asks_; ++i)
            all &= ask_[i].Step(rays, dt);
        if (!all)
            return;
        if (stage == Stage::kLine)
            JudgeLine();
        else if (stage == Stage::kAround)
            JudgeAround();
        else
            JudgeHollow();
    }
    // What this look says of another place near it (what the hand held, its middle a little off; the hand since then gone on): behind the face it met,
    // then where on it a thing let go of there is put. False: nothing, or the face isn't between.
    bool For(V eye, V place, V& on) const {
        if (!Done() || !face.Have() || since > kScoutGood)
            return false;
        const float reach = face.Wide() ? kScoutNearFloor : face.ahead ? kScoutNearAhead : kScoutNear;
        if (Len(place - at) > reach)
            return false;
        const float e = Dot(eye - face.point, face.normal), p = Dot(place - face.point, face.normal);
        if (!(e > 0.01f) || p > -kTouch)
            return false;
        const V straight = place - face.normal * p, line = eye + (place - eye) * (e / (e - p));
        on = face.verdict == Verdict::kOn && (face.Wide() || Len(straight - face.point) < 0.10f) ? straight : line;
        return Len(on - face.point) <= std::max(reach, 0.25f);
    }

private:
    void Finish(Verdict v, const char* said) { verdict = v, why = said, stage = Stage::kDone, since = 0.0f; }
    void Found(Verdict v, V point, V normal, const char* said) {
        face.verdict = v, face.point = point, face.normal = normal, face.met = met_, face.ahead = ahead_;
        Finish(ahead_ ? Verdict::kOpen : v, said);
    }
    void Line() {
        asks_ = 0;
        const V way = at - begin_;
        if (!Fine(begin_) || !Fine(at) || Len(way) < 0.02f) {
            Finish(Verdict::kOpen, "at the eye");
            return;
        }
        ask_[asks_++].Set(begin_, at + Unit(way) * past_);
        stage = Stage::kLine;
    }
    void Pass(V on, const char* said) {
        if (ahead_ || ++passed > kThinMost || Dot(at - on, Unit(at - begin_)) < 0.02f) {
            Finish(Verdict::kOpen, said);
            return;
        }
        begin_ = on;
        why = said;
        Line();
    }
    void JudgeLine() {
        met_ = ask_[0].met;
        if (!met_.hit) {
            Finish(Verdict::kOpen, passed ? why : "nothing between");
            return;
        }
        way_ = Unit(at - begin_);
        normal_ = Unit(met_.normal), point_ = met_.point;
        const float beyond = Dot(at - point_, way_);  // how far behind it the place is
        ahead_ = beyond < kTouch;
        if (Dot(normal_, way_) > 0.05f) {  // (met from inside: it began in something, and comes out here)
            Pass(point_ + way_ * 0.01f, "out of what it began in");
            return;
        }
        if (ahead_ && past_ <= 0.0f) {
            Finish(Verdict::kOpen, "at a surface");
            return;
        }
        inside_ = ahead_ ? point_ + way_ * 0.10f : at;
        if (met_.terrain && normal_.y > 0.4f) {
            // (The ground: straight over the place, as the ground lies where it was met, not further off along it than half a metre.)
            const V straight = inside_ - normal_ * Dot(inside_ - point_, normal_), off = straight - point_;
            const float apart = Len(off);
            Found(normal_.y >= 0.4f ? Verdict::kOn : Verdict::kBefore, normal_.y >= 0.4f && apart > 0.001f ? point_ + off * std::min(1.0f, 0.5f / apart) : point_, normal_, "the ground");
            return;
        }
        if (ahead_ && known_.Have() && Dot(known_.normal, normal_) > 0.99f && std::fabs(Dot(point_ - known_.point, normal_)) < 0.01f && Len(point_ - known_.point) < 0.25f) {
            const float age = known_.age;  // (the face it met the last time, looked round a moment ago)
            Found(known_.verdict, point_, normal_, "as before");
            face.age = age + took;
            return;
        }
        asks_ = 0;
        const float deep = ahead_ ? 0.10f : beyond;
        // Behind the face, back towards it, stopping short of it (a face met from behind mustn't count as its far side).
        ask_[asks_].Set(point_ + way_ * std::min(deep, kThin + kTouch), point_ + way_ * kTouch);
        ask_[asks_++].wanted = deep > kTouch + 0.012f;
        // Over or round it.
        const V along = inside_ - normal_ * Dot(inside_ - begin_, normal_);
        ask_[asks_].Set(begin_, along);
        ask_[asks_++].wanted = Len(along - begin_) > 0.02f;
        ask_[asks_].Set(along, inside_);
        ask_[asks_++].wanted = Len(along - inside_) > 0.012f;
        // To its sides, along the line.
        const V side = Unit(Cross(normal_, std::fabs(normal_.y) < 0.9f ? V{0.0f, 1.0f, 0.0f} : V{1.0f, 0.0f, 0.0f})), other = Cross(normal_, side);
        for (const V& s : {side, side * -1.0f, other, other * -1.0f})
            ask_[asks_++].Set(point_ + s * kNarrow - way_ * 0.08f, point_ + s * kNarrow + way_ * 0.08f);
        stage = Stage::kAround;
    }
    void JudgeAround() {
        const bool thin = ask_[0].wanted && ask_[0].met.hit;
        const Met& over = ask_[2].met;
        if (!ask_[1].met.hit && !over.hit) {
            Finish(Verdict::kOpen, "reached over or round it");
            return;
        }
        const bool narrow = (!ask_[3].met.hit && !ask_[4].met.hit) || (!ask_[5].met.hit && !ask_[6].met.hit);
        const bool up = normal_.y >= kUp;
        const float deep = thin ? std::max(kThin - Len(ask_[0].to - ask_[0].from) * ask_[0].met.along, 0.0f) + 0.015f : 0.08f;
        if (narrow) {
            Pass(point_ + way_ * deep, "a narrow thing let pass");
        } else if (thin && !up) {
            behind_ = point_ + way_ * deep;
            asks_ = 0;
            ask_[asks_++].Set(behind_, behind_ + way_ * kFarSide);
            ask_[asks_++].Set(inside_, inside_ + V{0.0f, kLid, 0.0f});
            stage = Stage::kHollow;
        } else if (up && !ask_[1].met.hit && over.normal.y >= kUp && over.point.y < begin_.y) {
            // (Straight over the hand, the first top there as seen from over it.)
            met_ = over;
            Found(Verdict::kOn, over.point, Unit(over.normal), "a top");
        } else {
            Found(up ? Verdict::kOn : Verdict::kBefore, point_, normal_, up ? "a top" : "a wall");
        }
    }
    void JudgeHollow() {
        const Met& facing = ask_[0].met;
        if (facing.hit && (facing.along * kFarSide < kHollow || ask_[1].met.hit)) {
            Found(Verdict::kBefore, point_, normal_, "a hollow thing's side");
            return;
        }
        Pass(behind_, "a thin thing let pass");
    }

    V begin_;               // where the part of the line looked at now begins (behind a thin thing passed)
    V point_, normal_, way_, inside_, behind_;
    float past_ = 0.0f;
    bool ahead_ = false;
    Met met_;
    Face known_;
    Ask ask_[7];
    int asks_ = 0;
};

// ---------------------------------------------------------------- one thing in the world, as it is this frame
struct Thing {
    int slot = 0;                       // its place in the keeper (one of kMost), the same for its whole life
    int id = 0;
    bool casing = false;                 // a casing
    bool inGun = false, resting = false, trusted = false;
    V middle, velocity;
    float half = 0.0f;
    V ends[2], sides[2];
    float age = 0.0f, sinceTouch = 1e9f;
};
// To be put against a surface now (loose::PutOn).
struct Put {
    int id = 0;
    V point, normal;
    float keepSpeed = 1.0f;
    bool bounces = false, eased = false;
    enum Why : uint8_t { kStart, kStartKnown, kWay } why = kStart;
    Verdict verdict = Verdict::kOn;
    bool casing = false;                 // a casing
    float deep = 0.0f;                  // m from the surface to where it was
    float took = 0.0f;                  // s to know it
    Met met;
};
// The ground straight under a place: what the caller has (ground::Planes).
struct Floor {
    int n = 0;                          // 1 one, 0 none known now, -1 nothing there
    V point, normal;
    bool firm = false;                  // the game's own, asked there; not firm: one beside, or a guess
    bool feet = false;                  // the soldier's feet: a guess
    int surface = 0;
};
// fresh: what's known there for longer than this (s) is asked for again meanwhile.
using FloorFn = Floor (*)(void* user, V at, float fresh);
// A plane for loose: the ground, or what was met (reach: how far round point it goes).
struct Side {
    V point, normal;
    float reach = 0.0f;
    bool firm = false;
    int surface = 0;
    V toward;                           // a reach's: only from point on this way (0: all round)
};

struct Tally {
    uint32_t starts = 0, on = 0, before = 0, known = 0, put = 0, passed = 0, asked = 0, lost = 0;
};

class Keeper {
public:
    static constexpr int kMost = 256;   // more than loose's ten and 192 casings
    static constexpr int kPuts = 24;

    // Once a frame before the things are stepped. eye: the head as drawn; body: the soldier's own eye (always in the open); hand: each real hand, when
    // tracked. The answers taken, what must be put somewhere else told in puts.
    int Before(const Rays& rays, const Thing* things, int n, V eye, V body, const V* const hand[2], float dt, Put* puts, int most) {
        eye_ = eye, body_ = body;
        puts_ = puts, most_ = most, put_ = 0;
        Head(rays, dt);
        const V from = From();
        blind_ = rays.none && rays.none(rays.user);
        for (int s = 0; s < 2; ++s) {
            Look& c = scout_[s];
            if (!hand || !hand[s]) {
                c = Look{};
                continue;
            }
            c.Step(rays, dt);
        }
        for (Check& c : recent_)
            c.since += dt;
        for (int i = 0; i < n; ++i) {
            const Thing& t = things[i];
            if (t.slot < 0 || t.slot >= kMost)
                continue;
            Track& k = track_[t.slot];
            if (k.id != t.id)
                New(k, t, from, things, n);
            k.seen = true;
            k.silent += dt;
            k.sinceAsk += dt;
            k.nothing = k.have || t.inGun ? 0.0f : k.nothing + dt;
            if (t.inGun) {
                k.well.Step(rays, dt);
                k.clear = t.middle;
                continue;
            }
            if (k.inGun) {  // just out of its well: from here on as let go of here
                k.inGun = false;
                Start(k, t, from, things, n);
            }
            if (blind_) {  // (no rays: the ground as the caller guesses it, and where it is now is where it goes on from once there are some)
                k.started = true, k.settle = 0, k.clear = t.middle;
                k.check = Check{}, k.way = k.again = Ask{}, k.confirm = false;
            }
            if (!k.started)
                Started(rays, k, t, things, n, dt);
            Way(rays, k, t, dt);
            Ends(rays, k, t, dt);
            for (Wall& w : k.wall)
                if (w.on && !t.resting && (w.left -= dt) <= 0.0f)
                    w.on = false;
        }
        for (int i = 0; i < kMost; ++i) {
            if (!ids_[i])
                continue;
            Track& k = track_[i];
            if (!k.seen) {
                fallen_ += !k.casing && k.nothing > 4.0f;
                k = Track{}, ids_[i] = 0;
                continue;
            }
            k.seen = false;
        }
        return put_;
    }

    // Once a frame after they're stepped: the rays for the next. In the order they matter: the starts and the ways of the big ones, their ends, the
    // casings', the hands' own ways.
    void After(const Rays& rays, const Thing* things, int n, const V* const hand[2]) {
        const V from = From();
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i < n; ++i) {
                const Thing& t = things[i];
                if (t.slot < 0 || t.slot >= kMost || t.casing != (pass == 1))
                    continue;
                Track& k = track_[t.slot];
                if (k.id != t.id)
                    continue;  // (met next frame)
                if (t.inGun) {
                    if (!t.casing)
                        k.well.Again(rays, from, t.middle);
                } else if (!t.resting) {
                    AskWay(rays, k, t);
                    if (!t.casing)
                        AskEnds(rays, k, t);
                } else {
                    AskAgain(rays, k, t);
                }
            }
        for (int s = 0; s < 2; ++s)
            if (hand && hand[s])
                scout_[s].Again(rays, from, *hand[s]);
    }

    // What lies about a thing, its middle at at: for loose's step. How many; 0 none known (it keeps what it has); -1 nothing there. walls: "loosewalls".
    int About(int id, V at, FloorFn floor, void* user, bool walls, Side* out, int most) {
        Track* k = Find(id);
        if (!k || most < 1)
            return 0;
        // Asked from the height it's known to be in the open at, straight over (or at) where it is.
        V from = at;
        const V off = k->clear - at;
        if (off.y > 0.0f && off.y < 3.0f && off.x * off.x + off.z * off.z < 0.36f)
            from.y = k->clear.y;
        const Floor f = floor(user, from, k->casing ? kRecheckSmall : kRecheck);
        if (f.n > 0 && (f.firm || blind_ || k->silent > kSilent || (!f.feet && k->casing))) {
            k->have = true, k->ground = Side{f.point, f.normal, 0.0f, f.firm, f.surface};
        } else if (f.n < 0) {
            k->have = false;
        }
        int n = 0;
        if (k->have)
            out[n++] = k->ground;
        for (Wall& w : k->wall) {
            if (!w.on || n >= most)
                continue;
            const float before = Dot(at - w.side.point, w.side.normal);
            if (before < 0.0f && Dot(k->clear - w.side.point, w.side.normal) < 0.0f) {
                w.on = false;  // (it's on the other side by an open way: over it, round it)
                continue;
            }
            if (!walls && w.side.normal.y < kUp)
                continue;
            const bool same = k->have && Dot(k->ground.normal, w.side.normal) > 0.97f && std::fabs(Dot(k->ground.point - w.side.point, w.side.normal)) < 0.015f;
            if (same)
                continue;
            out[n] = w.side;
            // A top met on its way, and the ground straight under its middle now known lower: it's out past that top's edge. Held only where it was met.
            if (w.end < 0 && w.side.normal.y >= kUp && k->have && k->ground.firm && Dot(at - k->ground.point, k->ground.normal) > before + 0.04f)
                out[n].reach = std::min(out[n].reach, 0.05f);
            ++n;
        }
        if (n)
            return n;
        return f.n < 0 ? -1 : 0;
    }

    // (Piece by piece: a whole new one is 0.9 MB, and would be made on the caller's stack: the game's own thread has 1 MB.)
    void Clear() {
        for (int i = 0; i < kMost; ++i)
            if (ids_[i])
                track_[i] = Track{}, ids_[i] = 0;
        for (int i = 0; i < 2; ++i)
            scout_[i] = Look{}, recent_[i] = Check{};
        head_ = Ask{}, headBlocked_ = blind_ = false, sinceHead_ = 1.0f;
        eye_ = body_ = {};
        puts_ = nullptr, most_ = put_ = 0;
        tally_ = Tally{}, fallen_ = 0;
    }
    const Tally& tally() const { return tally_; }
    void ResetTally() { tally_ = Tally{}; }
    // The big ones gone with no ground under them for 4 s, since asked last: out of the world.
    int TakeFallen() {
        const int n = fallen_;
        fallen_ = 0;
        return n;
    }
    // A hand's own look on a place it lets go of (the grenade's): on the face between, if one is.
    bool HandMet(int side, V place, V& point, V& normal, Verdict& verdict) const {
        if (side != 0 && side != 1)
            return false;
        const Check& c = scout_[side].last;
        V on;
        if (!c.For(From(), place, on) || scout_[side].Reaches(place))
            return false;
        point = on, normal = c.face.normal, verdict = c.face.verdict;
        return true;
    }

private:
    // A place looked at again and again (a hand's): the look under way, and the last one told. And the way it went by itself: from the last place it was in
    // the open (clear), asked only while something lies between it and the eye. All of it clear, the hand is under that thing or behind it by an open way
    // (under a table from the front, on a lower shelf), not through it.
    struct Look {
        Check now, last;
        V clear;
        bool haveClear = false, around = false;
        Ask way;
        void Step(const Rays& rays, float dt) {
            const bool was = now.Done();
            now.Step(rays, dt);
            last.since += dt;
            if (way.wanted && way.Step(rays, dt)) {
                around = !way.met.hit;
                if (around)
                    clear = Before(way.from, way.to);
                way = Ask{};
            }
            if (was || !now.Done())
                return;
            const bool first = !last.Caught();
            last = now;
            if (last.verdict == Verdict::kOpen)
                clear = Before(last.from, last.at), haveClear = true, around = false, way = Ask{};
            else if (first)
                Follow(rays, last.at);
        }
        void Again(const Rays& rays, V from, V place) {
            if (now.stage != Check::Stage::kIdle && !(now.Done() && now.since >= kScoutEvery))
                return;
            now.Begin(from, place, kScoutPast);
            if (last.Caught())
                Follow(rays, place);
        }
        // Whether a place is the hand's own, and the hand there by an open way.
        bool Reaches(V place) const { return around && Len(place - clear) < kHandOpen; }

    private:
        // (2 cm back on the way there: a place open to the eye may be some millimetres into a surface, and a ray begun there would never meet it.)
        static V Before(V from, V to) { return to - Unit(to - from) * std::min(0.02f, Len(to - from)); }
        void Follow(const Rays& rays, V place) {
            if (!haveClear || way.wanted || Len(place - clear) < 0.03f)
                return;
            way.Set(clear, place);
            way.Step(rays, 0.0f);
        }
    };
    struct Wall {
        bool on = false;
        Side side;
        float left = 0.0f;
        int end = -1;                   // felt for by this end (-1: met on its way)
    };
    struct Track {
        int id = 0;
        bool casing = false, inGun = false, seen = false;
        bool started = false;           // its start looked at
        int settle = 0;                 // put by another's look: frames till its own
        Check check;
        Look well;                      // in its well: its own looks, as the hands'
        V clear;                        // a place in the open, by an unbroken line of clear rays from the start
        Ask way;
        float wayAge = 0.0f;            // the thing's age as it was asked
        bool confirm = false;           // ... only as far as the thing itself, to see whether it went through
        float sinceAsk = 1e9f;
        Ask end[2], again;
        int againWall = -1, againEnd = -1;
        float sinceAgain = 0.0f;
        int restLooks = 0, wakes = 0;   // looks since it came to rest; times a wall's look has moved it again
        Wall wall[kWalls];
        bool have = false;
        Side ground;
        float silent = 0.0f, nothing = 0.0f;  // s with no answer; with no ground known
    };

    V From() const { return headBlocked_ ? body_ : eye_; }
    // Whether the drawn head is in the open: the way from the soldier's own eye to it (leaned through a wall, or prone under the floor, it isn't).
    void Head(const Rays& rays, float dt) {
        const float apart = Len(eye_ - body_);
        if (!(apart > kHeadApart) || !(apart < 1.5f)) {
            headBlocked_ = false, head_ = Ask{};
            return;
        }
        if (head_.wanted && head_.Step(rays, dt)) {
            headBlocked_ = head_.met.hit;
            head_.wanted = false;
            sinceHead_ = 0.0f;
        }
        sinceHead_ += dt;
        if (!head_.wanted && sinceHead_ >= 0.04f) {
            head_.Set(body_, eye_);
            head_.Step(rays, 0.0f);
        }
    }

    Track* Find(int id) {
        for (int i = 0; id && i < kMost; ++i)
            if (ids_[i] == id)
                return &track_[i];
        return nullptr;
    }
    void New(Track& k, const Thing& t, V from, const Thing* things, int n) {
        k = Track{};
        k.id = t.id, k.casing = t.casing, k.inGun = t.inGun;
        ids_[t.slot] = t.id;
        k.clear = t.middle;
        if (t.age > kMetLate && !t.inGun)
            k.started = true;           // (it has lain or flown here a while: no start of its to be looked at)
        else if (!t.inGun)
            Start(k, t, from, things, n);
    }
    void Tell(const Put& p) {
        if (put_ < most_)
            puts_[put_++] = p;
        ++tally_.put;
    }
    // Let go of here: by the hands' own looks (or its own in the well, or the last casing's from the same port) at once, and then its own.
    void Start(Track& k, const Thing& t, V from, const Thing* things, int n) {
        ++tally_.starts;
        k.have = false;
        k.clear = t.middle;
        k.started = t.trusted;
        if (t.trusted)
            return;
        const Check* known = nullptr;
        V on;
        for (const Check* c : {&k.well.last, &scout_[0].last, &scout_[1].last, &recent_[0], &recent_[1]})
            if (!known && c->For(from, t.middle, on))
                known = c;
        if (known && FromHand(k, t, t.middle))
            return;
        if (known) {
            Put p;
            p.why = Put::kStartKnown;
            At(p, known->face, on, t);
            p.point = on + Spread(known->face, t, things, n);
            k.clear = on + known->face.normal * 0.02f;
            Stands(k, known->face, on, t);
            ++tally_.known;
            Tell(p);
            k.check = Check{};
            k.settle = 2;               // (where it's put isn't looked at yet: next frame, from its place there)
            return;
        }
        if (t.casing)
            for (const Check& c : recent_)
                if (c.Done() && c.verdict == Verdict::kOpen && c.since < kScoutGood && Len(c.at - t.middle) < 0.12f) {
                    k.started = true;   // (the same port, a moment ago: open)
                    return;
                }
        k.check.Begin(from, t.middle);
    }
    // Out of a hand that's under or behind something by an open way: it goes on from where that hand was in the open, whatever's between it and the eye (its
    // own way from there is asked as any other's: a table top between the hand and the thing still stops it).
    bool FromHand(Track& k, const Thing& t, V letGo) {
        if (t.casing)
            return false;
        for (const Look* l : {&k.well, &scout_[0], &scout_[1]})
            if (l->Reaches(letGo)) {
                k.started = true, k.clear = l->clear;
                k.way = Ask{}, k.confirm = false;
                return true;
            }
        return false;
    }
    // The wall it's put before stands beside it from the first (the thing's own sides are felt for only once it lies).
    static void Stands(Track& k, const Face& c, V on, const Thing& t) {
        if (c.verdict == Verdict::kBefore)
            AddWall(k, on, c.normal, 0.25f + 0.5f * t.half, -1);
    }
    static void At(Put& p, const Face& c, V on, const Thing& t) {
        p.id = t.id, p.casing = t.casing, p.point = on, p.normal = c.normal, p.verdict = c.verdict, p.met = c.met;
        p.deep = Len(t.middle - on);
        const bool away = Dot(t.velocity, c.normal) > 0.5f;  // (thrown up out of the floor it was under: it flies)
        p.keepSpeed = away ? 1.0f : c.verdict == Verdict::kOn ? 0.5f : 0.3f;
    }
    void Started(const Rays& rays, Track& k, const Thing& t, const Thing* things, int n, float dt) {
        if (k.settle) {  // (put by another's look: its own from here on)
            if (--k.settle)
                return;
            k.check.Begin(From(), t.middle);
        }
        // A floor no ray sees, over it (stood.h).
        if (float height = 0.0f; rays.unseen && k.check.took <= 0.0f && rays.unseen(rays.user, V{t.middle.x, k.check.from.y, t.middle.z}, t.middle, height) &&
                                 k.check.from.y > height + 0.01f && t.middle.y < height - kTouch) {
            Face c;
            c.normal = {0.0f, 1.0f, 0.0f}, c.verdict = Verdict::kOn;
            const V on{t.middle.x, height, t.middle.z};
            Put p;
            At(p, c, on, t);
            k.clear = on + c.normal * 0.02f, k.way = Ask{}, k.check = Check{}, k.settle = 2;
            ++tally_.on;
            Tell(p);
            return;
        }
        k.check.Step(rays, dt);
        if (!k.check.Done())
            return;
        k.started = true;
        k.silent = 0.0f;
        tally_.passed += k.check.passed > 0;
        recent_[k.casing ? 1 : 0] = k.check;
        if (!k.check.Caught() || FromHand(k, t, k.check.at))
            return;
        Put p;
        const Face& face = k.check.face;
        At(p, face, face.point, t);
        p.point = face.point + Spread(face, t, things, n);
        p.took = k.check.took;
        p.eased = t.age > 2.5f * dt;
        if (t.sinceTouch < t.age)
            p.keepSpeed = 0.0f;         // (it has lain somewhere it wasn't let go of meanwhile: that place's speed)
        k.clear = face.point + face.normal * 0.02f;
        k.way = Ask{}, k.confirm = false;
        k.end[0] = k.end[1] = Ask{};
        for (Wall& w : k.wall)
            w.on = false;
        Stands(k, face, face.point, t);
        ++(face.verdict == Verdict::kOn ? tally_.on : tally_.before);
        Tell(p);
    }
    // Several let go of at one place don't lie in one another: a few centimetres along the face, each its own way.
    static V Spread(const Face& c, const Thing& t, const Thing* things, int n) {
        int beside = 0;
        for (int i = 0; i < n; ++i)
            beside += things[i].id != t.id && !things[i].casing && !things[i].inGun && Len(things[i].middle - c.point) < 0.12f;
        if (!beside || t.casing)
            return {};
        const V side = Unit(Cross(c.normal, std::fabs(c.normal.y) < 0.9f ? V{0.0f, 1.0f, 0.0f} : V{1.0f, 0.0f, 0.0f})), other = Cross(c.normal, side);
        const float angle = 2.39996f * static_cast<float>(t.id), off = 0.03f + 0.02f * static_cast<float>(std::min(beside, 4));
        return side * (std::cos(angle) * off) + other * (std::sin(angle) * off);
    }

    static V Nearest(V a, V b, V p) {  // on the segment
        const V d = b - a;
        const float l = Dot(d, d);
        return l > 1e-12f ? a + d * std::clamp(Dot(p - a, d) / l, 0.0f, 1.0f) : a;
    }
    static void AddWall(Track& k, V point, V normal, float reach, int end, V toward = {}) {
        Wall* slot = nullptr;
        for (Wall& w : k.wall)
            if (w.on && w.end == end && Dot(w.side.normal, normal) > 0.95f && std::fabs(Dot(w.side.point - point, normal)) < 0.02f)
                slot = &w;  // (the same face)
        for (Wall& w : k.wall)
            if (!slot && !w.on)
                slot = &w;
        for (Wall& w : k.wall)
            if (!slot || (slot->on && w.left < slot->left && !(Dot(slot->side.normal, normal) > 0.95f)))
                slot = &w;
        slot->on = true, slot->left = kWallStands, slot->end = end;
        slot->side = Side{point, normal, reach, true, 0, toward};
    }
    // A clear ray through a face kept: it's not there (any more).
    static void Through(Track& k, V a, V b) {
        for (Wall& w : k.wall) {
            if (!w.on)
                continue;
            const float da = Dot(a - w.side.point, w.side.normal), db = Dot(b - w.side.point, w.side.normal);
            if (!(da > 0.005f) || !(db < -0.005f))
                continue;
            if (Len(a + (b - a) * (da / (da - db)) - w.side.point) < 0.5f * w.side.reach)
                w.on = false;
        }
    }

    void Way(const Rays& rays, Track& k, const Thing& t, float dt) {
        if (!k.way.wanted)
            return;
        const uint32_t was = k.way.serial;
        if (!k.way.Step(rays, dt)) {
            tally_.lost += was != 0 && k.way.serial != was;
            return;
        }
        const Ask a = k.way;
        const bool confirm = k.confirm;
        k.way = Ask{};
        k.confirm = false;
        k.silent = 0.0f;
        if (!a.met.hit) {
            Through(k, a.from, a.to);
            k.clear = Nearest(a.from, a.to, t.middle);
            return;
        }
        const V way = Unit(a.to - a.from);
        const V normal = Unit(a.met.normal), point = a.met.point;
        if (Dot(normal, way) > 0.05f) {  // (from inside of something that has moved over it: it goes on from where it is)
            k.clear = t.middle;
            return;
        }
        const V open = a.from + way * std::max(Len(point - a.from) - 0.02f, 0.0f);
        const float reach = 0.25f + 0.5f * t.half;
        if (Dot(t.middle - point, normal) > 0.0f) {
            AddWall(k, point, normal, reach, -1);
            k.clear = Nearest(a.from, open, t.middle);
            return;
        }
        // Behind the face: through it, if it flew on as it was asked for; after a bounce it may have gone another way: looked at again, only as far as it is.
        if (!confirm && t.sinceTouch < t.age - k.wayAge) {
            k.clear = a.from;
            k.confirm = true;
            return;
        }
        AddWall(k, point, normal, reach, -1);
        k.clear = open;
        Put p;
        p.id = t.id, p.casing = t.casing, p.point = point, p.normal = normal, p.why = Put::kWay, p.bounces = true, p.eased = true, p.met = a.met;
        p.verdict = normal.y >= kUp ? Verdict::kOn : Verdict::kBefore;
        p.deep = Dot(point - t.middle, normal);
        Tell(p);
    }
    void AskWay(const Rays& rays, Track& k, const Thing& t) {
        if (k.way.wanted || (t.casing && k.sinceAsk < kSmallEvery))
            return;
        V to = t.middle;
        if (!k.confirm) {
            const bool flying = t.sinceTouch > 0.05f;
            V move = t.velocity * kAhead;
            if (flying)
                move.y -= 0.5f * 9.81f * kAhead * kAhead;
            to = to + move + Unit(move) * std::min(t.half, 0.3f);
        }
        if (!Fine(to) || Len(to - k.clear) < 0.02f) {
            k.confirm = false;
            return;
        }
        k.way.Set(k.clear, to);
        k.wayAge = t.age;
        k.sinceAsk = 0.0f;
        ++tally_.asked;
        k.way.Step(rays, 0.0f);
    }

    void Ends(const Rays& rays, Track& k, const Thing& t, float dt) {
        for (int e = 0; e < 2; ++e) {
            if (!k.end[e].wanted || !k.end[e].Step(rays, dt))
                continue;
            const Ask a = k.end[e];
            k.end[e] = Ask{};
            if (!k.started)
                continue;
            if (!a.met.hit) {
                Through(k, a.from, a.to);
                continue;
            }
            const V normal = Unit(a.met.normal);
            if (Dot(normal, a.to - a.from) >= 0.0f || Dot(t.middle - a.met.point, normal) <= 0.0f)
                continue;
            // (A top met by an end: from there outwards. Nearer its middle nothing's known of it: past a crate's edge there's no more of the top.)
            V toward;
            if (normal.y >= kUp)
                toward = Unit(V{a.to.x - a.from.x, 0.0f, a.to.z - a.from.z});
            AddWall(k, a.met.point, normal, std::max(0.12f, Len(a.to - a.met.point) + 0.10f), e, toward);
        }
        if (!t.resting) {
            k.again = Ask{}, k.restLooks = 0;
            return;
        }
        k.sinceAgain += dt;
        if (!k.again.wanted || !k.again.Step(rays, dt))
            return;
        const Ask a = k.again;
        k.again = Ask{};
        const V normal = a.met.hit ? Unit(a.met.normal) : V{};
        // (The place its ends and sides are then looked at from: in the open before what its middle touches. Slid some millimetres into a step's side, rays
        // begun at its middle would never meet that side.)
        if (k.againEnd == kMiddle && !a.met.hit)
            k.clear = a.to;
        else if (k.againEnd == kMiddle && Dot(normal, a.to - a.from) < 0.0f)
            k.clear = a.from + Unit(a.to - a.from) * std::max(Len(a.met.point - a.from) - 0.02f, 0.0f);
        if (k.againEnd < 0) {
            if (k.againWall >= 0 && !a.met.hit)
                k.wall[k.againWall].on = false;  // (gone from under it)
        } else if (a.met.hit && k.wakes < 6 && Dot(normal, a.to - a.from) < 0.0f && Dot(a.to - a.met.point, normal) < -kTouch) {
            ++k.wakes;
            if (k.againEnd < kMiddle) {  // (an end or a side in something: out of it)
                AddWall(k, a.met.point, normal, std::max(0.12f, Len(a.to - a.met.point) + 0.10f), k.againEnd);
            } else {               // (its middle behind something: back out of it, as on its way)
                AddWall(k, a.met.point, normal, 0.25f + 0.5f * t.half, -1);
                Put p;
                p.id = t.id, p.casing = t.casing, p.point = a.met.point, p.normal = normal, p.why = Put::kWay, p.eased = true, p.keepSpeed = 0.0f, p.met = a.met;
                p.verdict = normal.y >= kUp ? Verdict::kOn : Verdict::kBefore;
                p.deep = Dot(a.met.point - t.middle, normal);
                Tell(p);
            }
        }
    }
    void AskEnds(const Rays& rays, Track& k, const Thing& t) {
        if (!k.started || Len(t.middle - k.clear) > 0.10f)
            return;
        bool close = t.age < 0.2f || t.sinceTouch < 0.5f;
        close |= k.have && Dot(t.middle - k.ground.point, k.ground.normal) < t.half + 0.30f;
        for (const Wall& w : k.wall)
            close |= w.on;
        if (!close)
            return;
        for (int e = 0; e < 2; ++e) {
            if (k.end[e].wanted)
                continue;
            const V out = t.ends[e] - t.middle;
            if (Len(out) < 0.04f)
                continue;
            // (A little under the end: one lying flat over an edge, or across two, finds the top under each.)
            k.end[e].Set(t.middle, t.ends[e] + Unit(out) * 0.03f + t.velocity * 0.03f - V{0.0f, 0.05f, 0.0f});
            ++tally_.asked;
            k.end[e].Step(rays, 0.0f);
        }
    }
    // Come to rest: its middle, its ends and its sides looked at once more, as it lies; then the tops its ends lie on, again and again.
    void AskAgain(const Rays& rays, Track& k, const Thing& t) {
        if (k.again.wanted)
            return;
        while (k.restLooks < 5) {
            const int look = k.restLooks++;
            const V from = look == 0 || Len(k.clear - t.middle) < 0.05f ? k.clear : t.middle, to = look == 0 ? t.middle : look < 3 ? t.ends[look - 1] : t.sides[look - 3];
            if ((look && t.casing) || !k.started || Len(to - from) < 0.02f)
                continue;
            k.againEnd = look == 0 ? kMiddle : look - 1, k.againWall = -1;
            k.again.Set(from, to);
            k.again.Step(rays, 0.0f);
            return;
        }
        int tops = 0;
        for (const Wall& w : k.wall)
            tops += w.on && w.side.normal.y >= kUp;
        if (!tops || k.sinceAgain < (t.casing ? kRecheckSmall : kRecheck) / static_cast<float>(tops))
            return;
        k.sinceAgain = 0.0f, k.againEnd = -1;
        for (int i = 1; i <= kWalls; ++i) {
            const int w = (std::max(k.againWall, 0) + i) % kWalls;
            if (!k.wall[w].on || k.wall[w].side.normal.y < kUp)
                continue;
            k.againWall = w;
            k.again.Set(k.wall[w].side.point + k.wall[w].side.normal * 0.04f, k.wall[w].side.point - k.wall[w].side.normal * 0.06f);
            k.again.Step(rays, 0.0f);
            return;
        }
    }

    static constexpr int kMiddle = 4;  // Track::againEnd: 0 1 its ends, 2 3 its sides, this its middle
    Track track_[kMost];
    int ids_[kMost] = {};               // each track's id, by itself (looked through for each thing asked about)
    Look scout_[2];
    Check recent_[2];
    Ask head_;
    bool headBlocked_ = false, blind_ = false;
    float sinceHead_ = 1.0f;
    V eye_, body_;
    Put* puts_ = nullptr;
    int most_ = 0, put_ = 0;
    Tally tally_;
    int fallen_ = 0;
};

// ---------------------------------------------------------------- weapon.txt
struct Words {
    bool on = true;      // "landing 0/1" ("landing 0" takes the coarse shapes' answers with it, unless "groundcoarse 1" stands there)
    bool log = false;    // "landinglog 0/1"
    bool coarse = true;  // "groundcoarse 0/1"; without a line as landing is
    int grid = 0;        // "dropgrid N": the test, again each time N changes
    bool operator==(const Words& o) const { return on == o.on && log == o.log && coarse == o.coarse && grid == o.grid; }
    bool operator!=(const Words& o) const { return !(*this == o); }
};
constexpr const char* kWordNames[] = {"landing", "landinglog", "groundcoarse", "dropgrid"};

namespace detail {
inline bool Letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }
// After the word where it begins the line's text, or null.
inline const char* After(const char* line, const char* end, const char* word) {
    while (line < end && (*line == ' ' || *line == '\t'))
        ++line;
    const size_t n = std::strlen(word);
    return static_cast<size_t>(end - line) >= n && std::memcmp(line, word, n) == 0 && (line + n == end || !Letter(line[n])) ? line + n : nullptr;
}
inline int Number(const char* from, const char* end, int none) {
    char text[32];
    const size_t n = std::min<size_t>(static_cast<size_t>(end - from), sizeof(text) - 1);
    std::memcpy(text, from, n);
    text[n] = 0;
    char* stop = nullptr;
    const long v = std::strtol(text, &stop, 10);
    return stop == text ? none : static_cast<int>(v);
}
}  // namespace detail

inline Words ReadWords(const char* text) {
    Words w;
    bool coarse = false;
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        const char* stop = end ? end : line + std::strlen(line);
        if (const char* a = detail::After(line, stop, "landing"))
            w.on = detail::Number(a, stop, 1) != 0;
        else if (const char* b = detail::After(line, stop, "landinglog"))
            w.log = detail::Number(b, stop, 1) != 0;
        else if (const char* c = detail::After(line, stop, "groundcoarse"))
            w.coarse = detail::Number(c, stop, 1) != 0, coarse = true;
        else if (const char* d = detail::After(line, stop, "dropgrid"))
            w.grid = detail::Number(d, stop, 0);
        line = end ? end + 1 : nullptr;
    }
    if (!coarse)
        w.coarse = w.on;
    return w;
}
// A line of one of these words, for the reader's chain to pass over ("ground" is found inside "groundcoarse").
inline bool Taken(const char* line) {
    if (!line)
        return false;
    const char* end = std::strchr(line, '\n');
    const char* stop = end ? end : line + std::strlen(line);
    for (const char* word : kWordNames)
        if (detail::After(line, stop, word))
            return true;
    return false;
}

}  // namespace landing
