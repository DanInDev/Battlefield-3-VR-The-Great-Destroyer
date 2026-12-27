#pragma once
// The free hand on the things' own faces, weapon.txt "handglide 2": one rule for the whole hand, its place, its turn and each finger, on exact faces.
// Pure, header only. src/palmflatrun.cpp calls it once a picture for each free hand; tools/glidewholetest.cpp measures it.
//
// The hand is a body. Its palm is seven balls (kBalls) that go together, from where they were the picture before toward the real palm, and stop at every face
// they meet and go on along it (Slide): so it's never through anything, whatever the real hand does, and rolls round an edge as a ball does. Nothing is asked of
// rays and nothing is remembered but where it is:
//   g   where it should be: the nearest place to the real palm that can be reached along the surface. Over an edge from inside: where a place round it is clearly
//       nearer (kNearer, kNearerBy) and the way there along the surface is short (kRoundMost), it is that one. So near the middle of anything it stays.
//   x   where it is: after g along the surface, with the real hand's own movement (kWith, kOwn), and to a real hand that's free at kFree. What its skin held it off
//       by the picture before is in it.
//   turned   its turn against the real hand's: its palm onto the soft way out there (SoftWay), by how much of it lies and how squarely the real one faces it.
// Then the skin itself (palmskin.h) by the same faces: the palm down till it touches or up till it's out, each finger from bent back to where its skin touches, joint
// by joint (Closes), what none of them can lie on giving way (GivesWay), and the hand held out by what's left (DeepAll). No finger turns faster than kFingerStep.
// And the whole of it no further in one picture than kStepWith and kStepOwn let it: else so much of the way there as it can go and be out of everything.
// Held still for kRests, it rests. Further behind than an arm is long, it comes to him.
// Held behind something (a door's jamb, a post, a table's edge, a board's other side) it stays there, however long and far he pushes. Only when he has walked on without it (kWalked:
// his shoulder's way since the hand was last with him, less what that has come along; a lean is less) it's fetched (Fetch): to the real hand, or, where that's in something, to where he'd
// come upon that from his own side (ToHave); by the shortest way all of it can go, its fingers too (Hull), drawn back along them where they're caught, turned and bent as it was held till
// the rest is free; besides his own way no faster than kComes, softly. Only where there's no such way, tried kCaughtMost times, or it's further off than kTooFar, is it there in the next picture.
// Where its palm has a way on over an edge and a finger past it, its thumb or its heel holds it there (it hangs: kHungFor), all of it goes by as it's drawn (Hook::all): off what it lies on by
// as much as its own skin takes (SkinOff, OffBy), on, and down onto the other face, in touch on all the way and no faster than kRollsMost. Only where that brings it nearer to the real hand by
// clearly more than half of how far off it goes, and it begins only while he moves his hand and hasn't walked on (then it's fetched); begun, it goes on till it's there (lands), at least at kLands.
// What's in: a point of skin counts as in a face where the way to it from inside the hand (a ball's middle, the finger's bone: Body's anchors) goes in through that
// face. So nothing depends on a shape being closed, on inner faces or on how thick a thing is.

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdio>

#include "nearfaces.h"
#include "palmflat.h"

namespace glidewhole {

using palmflat::About;
using palmflat::Add;
using palmflat::Angle;
using palmflat::Back;
using palmflat::Degrees;
using palmflat::Joints;
using palmflat::Less;
using palmflat::Q;
using palmflat::Share;
using palmflat::Unit;
using solid::Dot;
using solid::Length;
using solid::Place;
using solid::Smooth;
using solid::Turn;
using solid::TurnBack;
using solid::Within;

inline constexpr int kBalls = 7;
// The palm's balls: along the hand (to the fingertips), across it (to the thumb), how high over the palm's own plane, how big. The first is its middle.
inline constexpr float kBall[kBalls][4] = {{0.000f, 0.003f, 0.0203f, 0.020f}, {-0.045f, -0.018f, 0.0153f, 0.015f}, {-0.045f, 0.018f, 0.0153f, 0.015f}, {0.028f, 0.032f, 0.0153f, 0.015f},
                                           {0.024f, -0.026f, 0.0153f, 0.015f}, {-0.008f, -0.028f, 0.0153f, 0.015f}, {0.030f, 0.004f, 0.0153f, 0.015f}};
inline constexpr float kWeighs[kBalls] = {2.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.7f, 1.0f};  // ... each one's say in the way out
inline constexpr float kStep = 0.012f, kStepFlat = 0.028f, kAhead = 0.030f;  // the most it goes at once: round an edge, along faces; how far ahead it looks for them
inline constexpr float kNearer = 0.020f, kNearerBy = 0.20f;  // over an edge: a place nearer by so much, and by such a share of the distance ...
inline constexpr float kRoundMost = 0.24f;                   // ... no further off along the surface (the palm's middle, over an edge)
inline constexpr float kAgain = 0.006f;                      // ... one that can't be reached isn't tried again before the real hand is so far on
inline constexpr float kStepWith = 2.45f, kStepOwn = 0.0028f;  // its skin and its turn in it, the palm goes no further in 1/72 s than so many times the real hand's way and so much
inline constexpr float kWith = 2.2f, kOwn = 0.17f, kFree = 3.0f, kFreeMost = 3.15f;  // on something: so many times as fast as the real hand, and so fast of itself (m/s); in the open, and with the real hand's own no faster than that (or than twice as fast as it)
inline constexpr float kPastIt = 2.2f;                       // ... but never faster than that by more (m/s): he walks fast, and it's let go by what held it
inline constexpr float kCatch = 0.03f;
inline constexpr float kGoes = 0.05f;                        // ... and come to that in so many seconds
inline constexpr float kStill = 0.0012f, kStillTurn = 0.7f;  // a hand on something: shaken less than this it lies still (metres, degrees)
inline constexpr float kTurnOn = 5.5f, kTurnFree = 11.5f, kTurnEase = 0.045f;  // the most it turns in 1/72 s against the real hand: on something, in the open; and how soon
inline constexpr float kLaidOn = 60.0f;                      // laid already it stays so with the real hand turned off by so much more (degrees)
inline constexpr float kWay = 0.110f, kWaySpread = 0.050f, kWaySoft = 0.020f;  // the soft way out: of places no further off; each ball's say by how much further it is than the nearest; of several, likewise
inline constexpr float kIn = 0.0004f, kInMost = 0.0011f;     // how deep the skin lies on what it's pressed on; the most
inline constexpr float kLowest = 0.008f;                     // the palm let down so far at the most till its skin touches
inline constexpr float kArm = 0.72f;                         // the palm no further from the shoulder
inline constexpr float kClearFor = 0.15f, kStuckFor = 0.12f, kFarFor = 0.10f, kFarBy = 0.06f, kAtOnce = 0.30f;
inline constexpr float kWalked = 0.22f, kWithHim = 0.03f;    // he has walked on by so much without the drawn hand, since that was so near the real one: only then it's fetched round what holds it
inline constexpr float kLeftBy = 0.08f, kLeftAt = 0.5f;      // ... where it has come no nearer for so long (s) to where he'd have it, and that's no further from the real one than such a share of how far it's off
inline constexpr float kComes = 1.5f, kComesWithin = 0.35f;  // ... so fast besides his own way (m/s), from far off as fast as brings it there in so long (s)
inline constexpr float kComesSoft = 0.10f, kComesEnds = 0.07f;  // ... come to that in so long, and out of it (s)
inline constexpr float kComesFor = 1.5f, kComesStuck = 0.05f;  // ... for no longer, stopped for no longer (s): then by another way, so often; then it's there in the next picture
inline constexpr int kCaughtMost = 3;
inline constexpr float kTooFar = 0.80f;                      // ... from so far off at once
inline constexpr float kWayBy = 0.03f, kDrawnBack = 0.06f;   // ... past a place on its way at so far from that; drawn back along its fingers by so much where it's caught
inline constexpr float kBare = 0.004f;                       // all of a hand as balls: its skin no further out of them
inline constexpr float kMoreRoom = 0.004f;                   // a way's looked for with so much to spare
inline constexpr float kPalmWide = 0.05f, kTight = 0.15f;    // ... first by what's open so far beside it too: each side that isn't counts as so much further
inline constexpr float kLiftOver = 2.5f;                     // so many times the floor's lift over what's under it a hand has all of that, down on it none (of a gun's beside it: solid.h's StepFloor)
inline constexpr float kKnownBy = 0.03f;                     // not all faces there are in it: it's given back to this rule once they are known so much further out than its hand reaches
inline constexpr float kHandReach = 0.160f;                  // all of the hand's skin is so near its palm's middle
inline constexpr float kSeam = 0.0003f, kEdge = 0.0014f;     // (a face past its side: where it joins the next; where only its edge is near)
inline constexpr int kHandFaces = 128;
inline constexpr float kReachBy = 0.006f;                    // which of them a part of it can be in holds for a shift of so much
inline constexpr float kFingerStep = 7.5f, kThumbStep = 3.5f;                   // a finger's joint turns no further in 1/72 s against the real one's (degrees)
inline constexpr float kStandsOff = 22.0f;                   // ... and lies bent back no further than those beside it by so much
inline constexpr float kHangStep = 0.8f;                     // ... and hanging free it sinks by no more
inline constexpr float kRests = 0.4f;                        // he holds still so long (s), and it does too, wherever it was going
inline constexpr float kHeldFor = 0.045f;                    // what its skin was held off by is remembered so long (s)
inline constexpr float kHookedFor = 0.035f, kHooked = 0.4f, kBackMost = 0.045f, kOnBeside = 0.12f;  // hooked on an edge with a finger past it, so long no further than that share of its way, it comes back off it, so far at the most, where both its faces go on so far ...
inline constexpr float kBack = 1.0f, kPast = 0.008f;         // ... so fast (m/s), till it can go on beside it by so much; and twice that before it lies against that again
inline constexpr float kKeeps = 0.05f;                       // going round something it's drawn to the nearest of it, so far off at the most
inline constexpr float kGains = 0.25f;                       // it goes back the way it came only as far as that brings it nearer to where it should be, by such a share of it: else it wavers where it can't go on
inline constexpr float kHungFor = 0.08f, kHungBy = 0.35f, kHungFrom = 0.03f, kHangsEnds = 0.012f;  // it hangs at an edge: for so long (s) no nearer to its palm's place by that share of its step, and so far from it; till it's so near
inline constexpr float kHangs = 0.035f, kHangsAlong = 0.02f, kOffMost = 0.14f;  // its palm's place is so far on, along what it lies on: all of it goes by the edge, off that by so much at the most ...
inline constexpr float kGainsBy = 0.04f, kOffBy = 0.5f;  // ... where it comes nearer to the real hand by so much and by such a share of how far off it goes for it
inline constexpr float kRolls = 0.15f, kRollsMost = 2.0f;    // ... in 1/72 s by such a share of how far behind it is, at least as fast as kBack, and no faster than so much (m/s)
inline constexpr int kRollBits = 8;                          // ... in so many bits, each in touch
inline constexpr float kLands = 1.0f, kLanded = 0.01f;      // ... and by it, it goes on to its place at least so fast (m/s), whatever he does, till it's so near that
inline constexpr float kRollsBy = 0.004f;                 // ... till nothing of its skin is nearer than so much to what was in its way
inline constexpr float kSkinRoom = 0.0006f;                  // ... which comes by with so much to spare
inline constexpr float kBeside = 0.6f;                       // a face that looks so far across a finger is beside it, not under it or ahead

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// A face ready to be asked: its plane, its three sides, where the face past each of them lies.
struct Tri {
    float n[3], d;            // before it: Dot(n, x) > d
    float o[3][3], e[3];      // past side k, in its plane: Dot(o[k], x) > e[k]
    float b[3][3];            // the way the next face lies from side k, across that
    bool next[3], sheet, ready;
    float p[3][3], mid[3], round, v[3];
    int thing;
};
struct Local {                // ... in the hand's own space (the gloves' bind space, or a finger's)
    float n[3], d, o[3][3], e[3];
    bool sheet;
    int thing;
};

struct Contact {
    float n[3], gap, push;
    int tri, ball;
    bool flat;
};
struct Contacts {
    static constexpr int kMost = 120;
    Contact of[kMost];
    int count = 0, most = 56;                  // (of all the hand's balls: kMost)
    void Put(const float* n, float gap, int tri, int ball, bool flat) {
        int at = count;
        if (count >= most) {  // (the furthest goes)
            at = 0;
            for (int i = 1; i < most; ++i)
                if (of[i].gap > of[at].gap)
                    at = i;
            if (of[at].gap <= gap)
                return;
        } else {
            ++count;
        }
        of[at] = {{n[0], n[1], n[2]}, gap, 0.0f, tri, ball, flat};
    }
};

// All of a hand as balls that fill its skin: where, how big, and the bone each goes with.
struct Cover {
    static constexpr int kMost = 40;
    int count = 0;
    float at[kMost][3], round[kMost];
    uint8_t bone[kMost];
};
// All of the hand as it's drawn, as balls: the palm's own and those that fill its skin (Cover), from the palm's first. As this it goes round what holds it: no finger stays behind the edge.
struct Hull {
    static constexpr int kMost = kBalls + Cover::kMost;
    int count = 0;
    float at[kMost][3], round[kMost], reach = 0.0f;
};
// He has walked on without it: a way for all of it, round what holds it, to where he'd have it now; looked for a little in every picture, then gone.
struct Fetch {
    static constexpr int kTries = 8, kPlaces = 8;
    struct Try {
        float by[3], on, way;                  // first so far (toward where his shoulder was as he last saw it, or aside); then by a place so far from its end toward his shoulder; how long that is
    } of[kTries];
    struct Place {
        float at[3];
        bool his;                              // so far from its end; else where it is
    } by[kPlaces];                             // the way as it's found, place by place
    int tries = 0, at = 0, leg = 0, again = 0, places = 0, next = 0;  // which of them, which part of it, how often drawn back on it; the places, and which it goes to
    int caught = 0;                            // so often stopped on such a way
    bool have = false, looks = false, open = false, haveSeen = false;  // he'd have it somewhere; it's being looked for; gone round: the rest is free, and its turn and its fingers go to the real one's
    float seen[3] = {}, asked[3] = {FLT_MAX, 0.0f, 0.0f};  // his shoulder as he last saw the drawn one, and as that was last asked
    float to[3] = {}, x[3] = {}, gone = 0.0f;  // where he'd have it now; where that way is looked at, and how far it has gone
};

// What a hand's skin is for this: each point's place inside the hand it's looked at from, and the fingers ready to be bent.
struct Line {                 // one finger's part: along, down and across the line it bends about, from its own joint; the same of its anchors
    static constexpr int kMost = 84;
    int count = 0;
    alignas(16) float x[kMost], y[kMost], z[kMost], ax[kMost], ay[kMost], az[kMost];
};
struct Body {
    const palmflat::SkinPoint* of = nullptr;
    int count = 0;
    palmflat::Fold fold;
    float ball[kBalls][3], middle[3];          // in the bind space; the palm's middle, on its skin
    float anchor[palmflat::kPointsMost][3];
    uint8_t moves[palmflat::kPointsMost];      // the bone each anchor goes with
    Line line[5][3];
    float slice[5][2];                         // ... and from where to where they are across it
    Cover all;
};

struct Held {                 // a face the skin was held off by, not the one it lies on: its way out, its plane, its corners and middle, and how long ago
    float n[3] = {}, p[3][3] = {}, mid[3] = {}, d = 0.0f, ago = FLT_MAX;
};
struct Hook {                 // off an edge that has a finger on each of its faces: back from the one it wants to go along, then along that
    int step = 0;             // 0 none, 1 back, 2 along
    bool all = false;         // it hung there: all of it goes by, as it is
    float most = 0.0f;        // ... and no further than this in all
    float n[3] = {}, way[3] = {}, gone = 0.0f, hooked = 0.0f, could = 0.0f, at[3] = {}, was[3] = {}, wasN[3] = {};
};

struct Core {
    bool have = false, anew = false;           // (anew: as if the hand came into view, the next picture)
    float went[3] = {};                        // ... by which its middle ball went, the picture before
    Held by_skin[4];
    Hook hook;
    int origin[3] = {};
    float x[3] = {}, g[3] = {};                // where the palm's middle ball is, and where it should be (the world less origin)
    float real[3] = {}, used[3] = {};          // the real one's last place, and as taken (kStill)
    float rows[12] = {};                       // the real hand's turn as taken
    bool haveRows = false;
    Q turned, target;                          // the drawn hand's turn against that; what it should have been
    float way[3] = {}, share = 0.0f, laid = 0.0f;  // the soft way out, how much of the turn; how much it lies
    bool touches = false;                      // the palm is on something
    float push[3] = {};                        // the way that pushes it back
    int thing = -1, material = -1;
    uint8_t what = 0;
    bool moves = false;
    float low = 0.0f, held_ = 0.0f;            // let down onto something uneven; its balls held so far off what they'd lie on by its skin
    float left = 0.0f, apart = 0.0f;           // how far it had to go, and how far it was off the real one
    float farFor = 0.0f;                       // ... further from his shoulder than an arm is long
    float clear = 0.0f, stuck = 0.0f;          // seconds: nothing between his shoulder and the real hand; no further on
    int comes = 0;                             // it comes to him: 1 round what held it, by the way found for all of it (Fetch), 3 straight through what's between
    float nearest = 0.0f, nearer = 0.0f;       // so near it has come to a real hand he sees, and how long ago
    float comesFor = 0.0f, comesWas[3] = {};
    Fetch fetch;
    float body[3] = {}, hand[3] = {};          // his shoulder and the drawn hand as that was last at the real one, or came to be held: so far as what holds it, along with that
    float left_ = 0.0f;                        // so far he has gone since without it
    float lifted = 0.0f;                       // how much of the floor's lift is in the real hand as taken
    bool whole = true;
    struct Tried {
        float n[3] = {}, d = 0.0f, at[3] = {};
        bool set = false;
    } tried[6];
    int nextTried = 0;
    bool goes = false;                         // g is somewhere else than what x slides to by itself
    palmflat::Laid laidAs, closed;
    bool haveLaid = false;
    Joints joints, parts;                      // each joint's own part, before the real one's: as it lies, and as last drawn with what it gave
    bool nowhere[5][3] = {};                   // no bend of this joint takes the finger out of what it's in
    palmflat::Give give[5];
    uint8_t giveWay[5] = {};
    float giveShare[5] = {};
    unsigned picture = 0;
    bool held = false, haveAs = false;         // it isn't yet where its skin would have it; as last drawn, by the first ball's middle:
    float as[3] = {}, gloveWas[12] = {};
    Joints poseWas;
    float usedWas[3] = {}, rowsWas[12] = {}, bonesWas[handpose::kBones][12] = {}, tableWas[handpose::kBones][12] = {}, shoulderWas[3] = {}, stillFor = 0.0f;  // held still so long
    unsigned serial = 0;

    bool haveSkin = false;                     // Work's cloud is of the hand as last drawn
    bool drawn = false, on = false, clearOf = true;
    float at[3] = {};                          // the palm's middle as drawn (its skin)
    float offFor = 1.0f, openFor = 1.0f, downWas = 0.0f;
    float hung = 0.0f;                         // for so long it has come no nearer to where its palm should be ...
    bool hangs = false, lands = false;         // ... a finger past an edge or its heel holds it there; it's by, and on its way to that place
    // For the log and the tests.
    float deep = 0.0f, deepest = 0.0f;
    int rounds = 0, cameRound = 0, faces = 0, tries = 0, leaps = 0;
    const char* why = "nothing near";
};
struct Work {
    Tri tri[nearfaces::kFacesMost];
    int count = 0;
    unsigned serial = 0;
    float base[3] = {};
    bool known = false;
    int16_t pick[nearfaces::kFacesMost];
    int picks = 0;
    float pickAt[3] = {}, pickRound = -1.0f;
    float ball[kBalls][3];                     // the balls' places from the first, as the hand is turned
    Hull all;
    float off[palmflat::kPointsMost][3], offsReach = 0.0f;  // all of its skin, from its palm's first ball
    int offs = 0;
    Local local[kHandFaces];
    int16_t of[kHandFaces];                    // ... which face each of them is
    int locals = 0;
    struct Reached {                           // of those, the ones a part of the skin can be in while it's shifted by no more than kReachBy from `at`: the palm's, each finger's
        uint8_t list[kHandFaces];
        int count = 0;
        float at[3] = {};
        bool good = false;
    } reached[6];
    palmflat::Moves bones;
    palmflat::Cloud skin, anchor;
    Body body;
};
struct State {
    Core c;
    Work w;
    bool few = false;                          // it was given up for faces that aren't known
};

inline void Forget(State& s) {
    if (s.c.have || s.c.drawn)
        s.c = Core{};
}
// Where the palm's middle was drawn the picture before (the world less this origin); false: as tracked, not known, or at the real one next.
inline bool Drawn(const State& s, const int origin[3], float* at) {
    if (!s.c.have || !s.c.drawn || s.c.anew)
        return false;
    for (int i = 0; i < 3; ++i)
        at[i] = s.c.at[i] + static_cast<float>(s.c.origin[i] - origin[i]);
    return true;
}

namespace detail {

inline void Copy(const float* a, float* o) {
    o[0] = a[0], o[1] = a[1], o[2] = a[2];
}

// The balls that fill its skin best: one after the other the one that has most of what's still bare within kBare of it, less for skin deeper in it than that.
inline void MakeCover(Body& b) {
    static constexpr int kFrom = 150, kSizes = 6, kWords = (palmflat::kPointsMost + 31) / 32;
    static constexpr float kSize[kSizes] = {0.008f, 0.0105f, 0.013f, 0.016f, 0.020f, 0.025f};
    const palmflat::Rig& r = palmflat::TheRig();
    struct One {
        float at[3];
        uint8_t bone;
        struct Size {
            uint32_t has[kWords];
            int in;
        } of[kSizes];
    };
    static thread_local One from[kFrom];
    int count = 0;
    const auto put = [&](const float* at, int bone) {
        if (count == kFrom)
            return;
        One& o = from[count++];
        std::memset(&o, 0, sizeof(o));
        Copy(at, o.at), o.bone = static_cast<uint8_t>(bone);
        for (int i = 0; i < b.count; ++i) {
            const float away = solid::Apart(b.of[i].at, at);
            for (int k = kSizes - 1; k >= 0 && away < kSize[k] + kBare; --k)
                o.of[k].has[i / 32] |= 1u << (i % 32), o.of[k].in += away < kSize[k] - kBare;
        }
    };
    float at[3];
    for (int f = 0; f < 5; ++f)
        for (int d = f == 0 ? 1 : 0; d < 3; ++d)
            for (const float share : {0.15f, 0.5f, 0.85f}) {
                for (int i = 0; i < 3; ++i)
                    at[i] = r.joint[f][d][i] + (r.joint[f][d + 1][i] - r.joint[f][d][i]) * share;
                put(at, r.bone[f][d + 1]);
            }
    int palms = 0;
    for (int i = 0; i < b.count; ++i)
        palms += b.moves[i] == 1;
    const int every = std::max(1, (3 * palms + kFrom - count - 1) / (kFrom - count));
    for (int i = 0, k = 0; i < b.count; ++i)
        if (b.moves[i] == 1 && k++ % every == 0)
            for (const float deep : {0.007f, 0.013f, 0.021f}) {
                float in[3];
                Less(b.anchor[i], b.of[i].at, in);
                const float l = Unit(in);
                Add(b.of[i].at, in, std::fmin(deep, l), at);
                put(at, 1);
            }
    uint32_t bare[kWords];
    std::memset(bare, 0xFF, sizeof(bare));
    b.all.count = 0;
    const int words = (b.count + 31) / 32;
    static thread_local float last[kFrom][kSizes];  // (what each had when it was last counted: it can only have less by now)
    for (auto& k : last)
        for (float& s : k)
            s = FLT_MAX;
    while (b.all.count < Cover::kMost) {
        int best = -1, size = 0;
        float most = 1.5f;
        for (int k = 0; k < count; ++k)
            for (int s = 0; s < kSizes; ++s) {
                if (last[k][s] <= most)
                    continue;
                int n = 0;
                for (int i = 0; i < words; ++i)
                    n += std::popcount(from[k].of[s].has[i] & bare[i]);
                if (const float is = last[k][s] = static_cast<float>(n) - 0.35f * static_cast<float>(from[k].of[s].in); is > most)
                    best = k, size = s, most = is;
            }
        if (best < 0)
            break;
        for (int i = 0; i < kWords; ++i)
            bare[i] &= ~from[best].of[size].has[i];
        Copy(from[best].at, b.all.at[b.all.count]);
        b.all.round[b.all.count] = kSize[size], b.all.bone[b.all.count++] = from[best].bone;
    }
}
inline void MakeBody(const palmflat::Skin& s, Body& b) {
    const palmflat::Rig& r = palmflat::TheRig();
    b.of = s.points;
    b.count = s.count < palmflat::kPointsMost ? s.count : palmflat::kPointsMost;
    palmflat::MakeFold(s, b.fold);
    float down[3], along[3], side[3];
    Copy(s.down, down);
    Unit(down);
    Less(r.joint[2][3], r.joint[2][0], along);
    Add(along, down, -Dot(along, down), along);
    Unit(along);
    palmflat::Cross(down, along, side);
    Copy(s.centre, b.middle);
    for (int k = 0; k < kBalls; ++k)
        for (int i = 0; i < 3; ++i)
            b.ball[k][i] = s.centre[i] + along[i] * kBall[k][0] + side[i] * kBall[k][1] - down[i] * kBall[k][2];
    // Where each point's flesh has its middle: of the palm six places, of a finger each bone's.
    float inner[6][3];
    Add(s.centre, down, -0.012f, inner[0]);
    Add(s.centre, down, -0.014f, inner[1]), Add(inner[1], along, -0.035f, inner[1]);
    for (int f = 1; f < 5; ++f)
        for (int i = 0; i < 3; ++i)
            inner[1 + f][i] = 0.65f * r.joint[f][0][i] + 0.35f * inner[0][i];
    for (int i = 0; i < b.count; ++i) {
        const palmflat::SkinPoint& p = s.points[i];
        if (p.finger < 0 || p.part == 0) {
            int best = 0;
            for (int k = 1; k < 6; ++k)
                if (solid::Apart(inner[k], p.at) < solid::Apart(inner[best], p.at))
                    best = k;
            Copy(inner[best], b.anchor[i]);
            b.moves[i] = 1;
            continue;
        }
        const float *a = r.joint[p.finger][p.part - 1], *e = r.joint[p.finger][p.part], at = p.part == 3 ? 0.62f : 0.5f;
        for (int k = 0; k < 3; ++k)
            b.anchor[i][k] = a[k] + (e[k] - a[k]) * at;
        b.moves[i] = static_cast<uint8_t>(r.bone[p.finger][p.part]);
    }
    MakeCover(b);
    for (auto& slice : b.slice)
        slice[0] = FLT_MAX, slice[1] = -FLT_MAX;
    for (int f = 0; f < 5; ++f)
        for (int k = 0; k < 3; ++k) {
            Line& l = b.line[f][k];
            l.count = 0;
            const auto put = [&](const float* x, const float* a) {
                float v[3], w[3];
                Less(x, r.joint[f][k], v), Less(a, r.joint[f][k], w);
                const int n = l.count++;
                const float z = b.fold.across[f][k];
                l.x[n] = Dot(v, r.along[f]), l.y[n] = Dot(v, r.down[f]), l.z[n] = Dot(v, r.bend[f]) + z;
                l.ax[n] = Dot(w, r.along[f]), l.ay[n] = Dot(w, r.down[f]), l.az[n] = Dot(w, r.bend[f]) + z;
                b.slice[f][0] = std::fmin(b.slice[f][0], std::fmin(l.z[n], l.az[n])), b.slice[f][1] = std::fmax(b.slice[f][1], std::fmax(l.z[n], l.az[n]));
            };
            // (Its bone first: a finger all of whose skin is past a face is through it.)
            float end[3];
            for (int i = 0; i < 3; ++i)
                end[i] = r.joint[f][k][i] + (r.joint[f][k + 1][i] - r.joint[f][k][i]) * (k == 2 ? 0.85f : 1.0f);
            put(end, r.joint[f][k]);
            for (int i = b.fold.first[f]; i < b.fold.last[f] && l.count < Line::kMost - 4; ++i)
                if (const palmflat::SkinPoint& p = s.points[i]; p.part == k + 1 && p.share[0] >= 200)
                    put(p.at, b.anchor[i]);
            for (const int n = l.count - 1; l.count % 4;) {
                const int m = l.count++;
                l.x[m] = l.x[n], l.y[m] = l.y[n], l.z[m] = l.z[n], l.ax[m] = l.ax[n], l.ay[m] = l.ay[n], l.az[m] = l.az[n];
            }
        }
}

// ---- The faces ----
inline void Ready(Tri& t) {
    t.ready = true;
    for (int k = 0; k < 3; ++k) {
        const float *a = t.p[k], *b = t.p[(k + 1) % 3];
        float way[3];
        Less(b, a, way);
        Unit(way);
        palmflat::Cross(way, t.n, t.o[k]);
        Unit(t.o[k]);
        t.e[k] = Dot(t.o[k], a);
    }
}
inline void Know(Work& w, const nearfaces::Near& near_, const int origin[3]) {
    float base[3];
    for (int i = 0; i < 3; ++i)
        base[i] = static_cast<float>(near_.origin[i] - origin[i]);
    if (w.known && w.serial == near_.serial && w.count == near_.count && base[0] == w.base[0] && base[1] == w.base[1] && base[2] == w.base[2])
        return;
    w.known = true, w.serial = near_.serial, w.count = near_.count;
    Copy(base, w.base);
    w.pickRound = -1.0f;
    for (int k = 0; k < near_.count; ++k) {
        const nearfaces::Face& f = near_.face[k];
        Tri& t = w.tri[k];
        t.ready = false, t.sheet = f.sheet, t.thing = f.thing;
        Copy(f.n, t.n), Copy(f.v, t.v);
        for (int i = 0; i < 3; ++i) {
            for (int c = 0; c < 3; ++c)
                t.p[c][i] = f.p[c][i] + base[i];
            t.mid[i] = (t.p[0][i] + t.p[1][i] + t.p[2][i]) / 3.0f;
        }
        t.d = Dot(t.n, t.p[0]);
        t.round = std::fmax(solid::Apart(t.mid, t.p[0]), std::fmax(solid::Apart(t.mid, t.p[1]), solid::Apart(t.mid, t.p[2])));
        for (int c = 0; c < 3; ++c) {
            t.next[c] = f.next[c] >= 0 && f.next[c] < near_.count;
            if (!t.next[c])
                continue;
            // (Across the side, to where the face past it has its middle.)
            const nearfaces::Face& g = near_.face[f.next[c]];
            float side[3], to[3];
            Less(f.p[(c + 1) % 3], f.p[c], side);
            Unit(side);
            for (int i = 0; i < 3; ++i)
                to[i] = (g.p[0][i] + g.p[1][i] + g.p[2][i]) / 3.0f - f.p[c][i];
            Add(to, side, -Dot(to, side), t.b[c]);
            Unit(t.b[c]);
        }
    }
}
inline void Pick(Work& w, const float* at, float round) {
    w.picks = 0;
    Copy(at, w.pickAt);
    w.pickRound = round;
    for (int k = 0; k < w.count; ++k) {
        Tri& t = w.tri[k];
        const float v[3] = {at[0] - t.mid[0], at[1] - t.mid[1], at[2] - t.mid[2]}, r = t.round + round;
        if (Dot(v, v) > r * r || std::fabs(Dot(t.n, at) - t.d) > round)
            continue;
        if (!t.ready)
            Ready(t);
        bool past = false;
        for (int e = 0; e < 3; ++e)
            past = past || Dot(t.o[e], at) - t.e[e] > round;
        if (!past)
            w.pick[w.picks++] = static_cast<int16_t>(k);
    }
}
inline void PickNear(Work& w, const float* at, float round) {  // (as picked already where that will do)
    if (w.pickRound < 0.0f || solid::Apart(at, w.pickAt) + round > w.pickRound)
        Pick(w, at, round + 0.04f);
}
// The nearest place of a face to x, where the surface has a nearest place there at all (past a side where the next face goes on toward x it hasn't: that one has).
inline bool Meets(const Tri& t, const float* x, float within, float* dir, float& dist, bool& flat) {
    float high = Dot(t.n, x) - t.d;
    if (high < 0.0f && !t.sheet)
        return false;
    if (std::fabs(high) > within)
        return false;
    float past = -1.0f;
    for (int e = 0; e < 3; ++e)
        past = std::fmax(past, Dot(t.o[e], x) - t.e[e]);
    if (past > within)
        return false;
    if (past <= 0.0f) {
        const float s = high < 0.0f ? -1.0f : 1.0f;
        for (int i = 0; i < 3; ++i)
            dir[i] = t.n[i] * s;
        dist = std::fabs(high), flat = true;
        return true;
    }
    nearfaces::Face f;
    std::memcpy(f.p, t.p, sizeof(f.p));
    float at[3], off[3];
    int on = 0;
    dist = nearfaces::Closest(f, x, at, &on);
    if (dist > within)
        return false;
    Less(x, at, off);
    if (on > 0) {
        const int a = on < 4 ? on - 1 : on - 4, b = on < 4 ? a : (on - 4 + 2) % 3;
        if ((t.next[a] && Dot(t.b[a], off) > 1e-6f) || (t.next[b] && Dot(t.b[b], off) > 1e-6f))
            return false;
    }
    flat = false;
    if (dist < 1e-6f) {
        Copy(t.n, dir);
        return true;
    }
    for (int i = 0; i < 3; ++i)
        dir[i] = off[i] / dist;
    return true;
}
inline void Gather(const Work& w, const float* x, float within, Contacts& o) {
    o.count = 0;
    for (int j = 0; j < w.picks; ++j) {
        const Tri& t = w.tri[w.pick[j]];
        for (int k = 0; k < kBalls; ++k) {
            const float at[3] = {x[0] + w.ball[k][0], x[1] + w.ball[k][1], x[2] + w.ball[k][2]};
            float n[3], dist;
            bool flat;
            if (Meets(t, at, kBall[k][3] + within, n, dist, flat))
                o.Put(n, dist - kBall[k][3], w.pick[j], k, flat);
        }
    }
}
inline void Gather(const Work& w, const Hull& b, const float* x, float within, Contacts& o) {
    o.count = 0, o.most = Contacts::kMost;
    for (int j = 0; j < w.picks; ++j) {
        const Tri& t = w.tri[w.pick[j]];
        if (std::fabs(Dot(t.n, x) - t.d) > b.reach + within)
            continue;
        for (int k = 0; k < b.count; ++k) {
            const float at[3] = {x[0] + b.at[k][0], x[1] + b.at[k][1], x[2] + b.at[k][2]};
            float n[3], dist;
            bool flat;
            if (Meets(t, at, b.round[k] + within, n, dist, flat))
                o.Put(n, dist - b.round[k], w.pick[j], k, flat);
        }
    }
}
// The way nearest to `want` that goes into none of them (each in turn, over and over, till none asks for more).
inline void Allowed(Contacts& c, const float* want, float* o) {
    Copy(want, o);
    for (int turn = 0; turn < 40; ++turn) {
        float most = 0.0f;
        for (int i = 0; i < c.count; ++i) {
            Contact& k = c.of[i];
            const float push = std::fmax(k.push - (Dot(k.n, o) + k.gap), 0.0f), by = push - k.push;
            if (by == 0.0f)
                continue;
            k.push = push;
            Add(o, k.n, by, o);
            most = std::fmax(most, std::fabs(by));
        }
        if (most < 1e-5f)
            break;
    }
}
struct Went {
    bool touches = false, arrived = false;
    float push[3] = {}, way = 0.0f;   // what pushes it back at the end; how far it went
    int tri = -1;
};
// The palm's balls from x toward `to`, stopped by every face and on along it. most: how far it may go along something, mostFree: in the open.
// along: the ways out of the faces its skin is on as it lies at x, so many: it goes on along those too. all: as all of the hand, not its palm alone.
inline Went Slide(Work& w, float* x, const float* to, float most, float mostFree, int steps, const float* along = nullptr, const Hull* all = nullptr, int alongs = 1) {
    Went r;
    Contacts c;
    const float from[3] = {x[0], x[1], x[2]};
    for (int s = 0; s < steps; ++s) {
        float v[3], d[3];
        Less(to, x, v);
        const float l = Length(v);
        PickNear(w, x, (all ? all->reach : 0.075f) + kAhead);
        if (all)
            Gather(w, *all, x, kAhead, c);
        else
            Gather(w, x, kAhead, c);
        for (int i = 0; along && i < alongs; ++i)
            c.Put(along + 3 * i, std::fmax(Dot(along + 3 * i, x) - Dot(along + 3 * i, from), 0.0f), -1, 0, true);
        bool in = false;
        for (int i = 0; i < c.count; ++i)
            in = in || c.of[i].gap < -2e-5f;
        if (l < 2e-5f && !in) {
            r.arrived = true;
            r.touches = r.touches && s == 0;
            break;
        }
        Allowed(c, v, d);
        r.touches = false, r.tri = -1;
        bool round = false;
        float hardest = 0.0f, push[3] = {};
        for (int i = 0; i < c.count; ++i) {
            const Contact& k = c.of[i];
            if (k.push <= 1e-6f)
                continue;
            r.touches = true;
            round = round || !k.flat;
            Add(push, k.n, k.push, push);
            if (k.push > hardest)
                hardest = k.push, r.tri = k.tri;
        }
        if (r.touches)
            Copy(push, r.push), Unit(r.push);
        const float go = Length(d), left = (r.touches ? most : mostFree) - r.way, step = std::fmin(round ? kStep : kStepFlat, std::fmax(left, 0.0f));
        if (go < 3e-5f)
            break;
        const float k = in ? std::fmin(1.0f, std::fmax(step, 0.006f) / go) : std::fmin(1.0f, step / go);
        Add(x, d, k, x);
        r.way += go * k;
        if (k >= 1.0f && !r.touches && !in) {
            r.arrived = true;
            break;
        }
        if (left <= step + 1e-6f)
            break;
    }
    return r;
}
// The hand as drawn, its palm's first ball at x: those balls, each bigger by `more`, none bigger than it has room there.
inline void Whole(Work& w, const float* glove, const float (*table)[12], const float* x, float more) {
    Hull& o = w.all;
    o.count = 0, o.reach = 0.0f;
    const auto put = [&](const float* p, float round) {
        float v[3];
        Less(p, w.body.ball[0], v);
        Turn(glove, v, o.at[o.count]);
        o.reach = std::fmax(o.reach, Length(o.at[o.count]) + round + more);
        o.round[o.count++] = round + more;
    };
    for (int k = 0; k < kBalls; ++k)
        put(w.body.ball[k], kBall[k][3]);
    for (int k = 0; k < w.body.all.count; ++k) {
        float p[3];
        Place(table[w.body.all.bone[k]], w.body.all.at[k], p);
        put(p, w.body.all.round[k]);
    }
    Contacts c;
    PickNear(w, x, o.reach + kAhead);
    Gather(w, o, x, 0.0f, c);
    float room[Hull::kMost] = {};
    for (int i = 0; i < c.count; ++i)
        room[c.of[i].ball] = std::fmin(room[c.of[i].ball], c.of[i].gap - 0.0001f);
    for (int k = 0; k < o.count; ++k)
        o.round[k] = std::fmax(o.round[k] + room[k], 0.002f);
}
// The hand's skin as it was last drawn, from its palm's first ball.
inline void SkinOff(Work& w, const float* glove) {
    w.offs = w.body.count, w.offsReach = 0.0f;
    for (int i = 0; i < w.offs; ++i) {
        const float v[3] = {w.skin.x[i] - w.body.ball[0][0], w.skin.y[i] - w.body.ball[0][1], w.skin.z[i] - w.body.ball[0][2]};
        Turn(glove, v, w.off[i]);
        w.offsReach = std::fmax(w.offsReach, Dot(w.off[i], w.off[i]));
    }
    w.offsReach = std::sqrt(w.offsReach);
}
// That (w.off, its palm's first ball at x) is to go `far_` that way along what looks along n. How far off that must it be to come by what's in its way (0: nothing is)? And how far off
// once it's there, or how much nearer to it it can come?
struct Offs {
    float by = 0.0f, there = 0.0f, near_ = FLT_MAX;
};
inline Offs OffBy(Work& w, const float* x, const float* n, const float* way, float far_, float room = kSkinRoom) {
    Offs o;
    for (int j = 0; j < w.count; ++j) {
        Tri& t = w.tri[j];
        if (solid::Apart(t.mid, x) > t.round + w.offsReach + far_ + 0.01f)
            continue;
        if (!t.ready)
            Ready(t);
        float s = 1.0f;
        if (t.sheet && Dot(t.n, x) < t.d)
            s = -1.0f;
        const float against = -s * Dot(t.n, way), along = s * Dot(t.n, n);
        if (against < 0.2f && along < 0.2f)
            continue;
        const float top = std::fmax(Dot(t.p[0], n), std::fmax(Dot(t.p[1], n), Dot(t.p[2], n)));
        const auto over = [&](const float* q) { return Dot(t.o[0], q) - t.e[0] < room && Dot(t.o[1], q) - t.e[1] < room && Dot(t.o[2], q) - t.e[2] < room; };
        for (int k = 0; k < w.offs; ++k) {
            float p[3], q[3];
            Add(x, w.off[k], 1.0f, p);
            const float high = s * (Dot(t.n, p) - t.d);
            if (against >= 0.2f && high > -kInMost - room && high - room < against * far_) {
                Add(p, way, std::fmax(high, 0.0f) / against, q);
                float by = top - Dot(p, n) + room;  // (over its top, or up along it where it slopes)
                if (along > 0.05f)
                    by = std::fmin(by, (against * far_ - high) / along + room);
                if (by > o.by && over(q))
                    o.by = by;
            }
            if (along >= 0.2f) {
                const float high_ = (high - against * far_) / along;
                if (high_ > -0.15f && high_ < o.near_ && (Add(p, way, far_, q), Add(q, n, -high_, q), over(q)))
                    o.near_ = high_, o.there = std::fmax(o.there, -high_);
            }
        }
    }
    return o;
}
// How far the balls stand out from the first one's middle that way.
inline float Stands(const Work& w, const float* way) {
    float most = 0.0f;
    for (int k = 0; k < kBalls; ++k)
        most = std::fmax(most, Dot(w.ball[k], way) + kBall[k][3]);
    return most;
}
// The faces a way goes through: how many in less how many out again (0: its end is in the open, or as at its start), and the first it goes in by.
// ends: the one it goes into and isn't out of again at its end (behind something in one skin counts so), -1: it ends in the open; into: how far on its way that is.
struct Through_ {
    int in = 0, met = 0, first = -1, ends = -1;
    float share = 1.0f, into = 1.0f;
    bool starts = false;          // it starts in something
};
inline Through_ Goes(Work& w, const float* a, const float* b) {
    Through_ r;
    float d[3];
    Less(b, a, d);
    const float mid[3] = {0.5f * (a[0] + b[0]), 0.5f * (a[1] + b[1]), 0.5f * (a[2] + b[2])}, half = 0.5f * Length(d);
    struct {
        int thing, in, tri;
        float share;
    } each[12];
    int things = 0;
    for (int k = 0; k < w.count; ++k) {
        Tri& t = w.tri[k];
        const float da = Dot(t.n, a) - t.d, db = Dot(t.n, b) - t.d;
        if ((da > 0.0f) == (db > 0.0f))
            continue;
        const float v[3] = {mid[0] - t.mid[0], mid[1] - t.mid[1], mid[2] - t.mid[2]}, rr = t.round + half;
        if (Dot(v, v) > rr * rr)
            continue;
        if (!t.ready)
            Ready(t);
        const float s = da / (da - db), at[3] = {a[0] + d[0] * s, a[1] + d[1] * s, a[2] + d[2] * s};
        if (Dot(t.o[0], at) > t.e[0] || Dot(t.o[1], at) > t.e[1] || Dot(t.o[2], at) > t.e[2])
            continue;
        const bool in = da > 0.0f;
        if (in || t.sheet) {
            ++r.met;
            if (s < r.share)
                r.share = s, r.first = k;
        }
        if (!t.sheet)
            r.in += in ? 1 : -1;
        int i = 0;
        while (i < things && each[i].thing != t.thing)
            ++i;
        if (i == things) {
            if (things == 12)
                continue;
            each[things++] = {t.thing, 0, -1, 1.0f};
        }
        each[i].in += in ? 1 : -1;
        if ((in || t.sheet) && s < each[i].share)
            each[i].share = s, each[i].tri = k;
    }
    for (int i = 0; i < things; ++i)
        r.starts = r.starts || each[i].in < 0;
    for (int i = 0; i < things; ++i)
        if (each[i].tri >= 0 && (each[i].in > 0 || (each[i].in < 0 && w.tri[each[i].tri].sheet)) && each[i].share < r.into)
            r.into = each[i].share, r.ends = each[i].tri;
    return r;
}

// All of the hand from his side to `to`, on along what's there as near as it comes.
inline bool Comes(Work& w, const float* shoulder, float* to) {
    float d[3], x[3];
    Less(shoulder, to, d);
    const float l = Unit(d);
    for (const float back : {0.0f, 0.03f, 0.06f, 0.10f, 0.15f, 0.21f}) {
        Contacts c;
        if (back > l)
            break;
        Add(to, d, back, x);
        PickNear(w, x, w.all.reach);
        Gather(w, w.all, x, 0.0f, c);
        if (c.count > 0)
            continue;
        if (back > 0.0f)
            Slide(w, x, to, 1.5f * back, 1.5f * back, 12, nullptr, &w.all);
        Copy(x, to);
        return true;
    }
    return false;
}
// Where he'd have it: at the real one, where that's in nothing and he sees it; else before the first thing on his way there, and on along that as near as it comes.
inline bool ToHave(Work& w, const float* shoulder, const float* used, bool clear, float* to) {
    if (clear) {
        Copy(used, to);
        return true;
    }
    float d[3];
    Less(used, shoulder, d);
    const float l = Unit(d);
    const Through_ t = Goes(w, shoulder, used);
    if (t.starts)
        return false;
    for (const float back : {0.07f, 0.12f, 0.18f, 0.26f, 0.36f}) {
        Contacts c;
        Add(shoulder, d, std::fmax(l * t.share - back, 0.0f), to);
        PickNear(w, to, 0.075f);
        Gather(w, to, 0.0f, c);
        if (c.count > 0)
            continue;
        Slide(w, to, used, 0.6f, 0.6f, 40);
        return true;
    }
    return false;
}
// How much of the room a palm's width beside the way from one place to the other isn't open.
inline int Narrow(Work& w, const float* from, const float* to) {
    float ahead[3], side[3], over[3];
    Less(to, from, ahead);
    if (!(Unit(ahead) > 0.0f))
        return 0;
    const float up[3] = {std::fabs(ahead[1]) < 0.8f ? 0.0f : 1.0f, std::fabs(ahead[1]) < 0.8f ? 1.0f : 0.0f, 0.0f};
    palmflat::Cross(ahead, up, side), Unit(side);
    palmflat::Cross(side, ahead, over);
    int narrow = 0;
    for (int k = 0; k < 4; ++k) {
        float p[3], q[3];
        Add(from, k < 2 ? side : over, k % 2 ? kPalmWide : -kPalmWide, p), Add(to, k < 2 ? side : over, k % 2 ? kPalmWide : -kPalmWide, q);
        narrow += Goes(w, p, q).met > 0;
    }
    return narrow;
}
// The ways it's looked for by: toward where he last saw it from, or aside, then straight or by a place on his side of where it's to be; the shortest first.
inline void Tries(Work& w, Fetch& o, const float* x, const float* shoulder) {
    o.tries = o.at = o.leg = o.again = o.places = 0, o.gone = 0.0f;
    Copy(x, o.x);
    float back[3], d[3], ahead[3], side[3], over[3];
    Less(o.haveSeen ? o.seen : x, x, back), Less(shoulder, o.to, d), Less(o.to, x, ahead);
    const float lb = Unit(back), ld = Unit(d);
    Unit(ahead);
    const float up[3] = {std::fabs(ahead[1]) < 0.8f ? 0.0f : 1.0f, std::fabs(ahead[1]) < 0.8f ? 1.0f : 0.0f, 0.0f};
    palmflat::Cross(ahead, up, side), Unit(side);
    palmflat::Cross(side, ahead, over);
    const auto by_ = [&](const float* way_, float a, bool aside) {
        Fetch::Try best = {{way_[0] * a, way_[1] * a, way_[2] * a}, 0.0f, FLT_MAX};
        float from[3], to[3];
        Add(x, way_, a, from);
        if (aside && Goes(w, x, from).met > 0)
            return;
        for (const float b : {0.0f, 0.12f, 0.25f, 0.40f}) {
            Add(o.to, d, b, to);
            float way = std::fabs(a) + solid::Apart(from, to) + b;
            if ((b > 0.0f && (aside || b > ld)) || way >= best.way || Goes(w, from, to).met > 0)
                continue;
            way += kTight * static_cast<float>(Narrow(w, from, to));  // (and how much room there is beside it)
            if (way < best.way)
                best.on = b, best.way = way;
        }
        if (best.way == FLT_MAX || (o.tries == Fetch::kTries && best.way >= o.of[o.tries - 1].way))
            return;
        int k = o.tries < Fetch::kTries ? o.tries++ : o.tries - 1;
        for (; k > 0 && o.of[k - 1].way > best.way; --k)
            o.of[k] = o.of[k - 1];
        o.of[k] = best;
    };
    for (const float a : {0.0f, 0.06f, 0.12f, 0.18f, 0.25f, 0.33f, 0.42f})
        if (a < lb || a == 0.0f)
            by_(back, a, false);
    if (lb > 0.0f)
        by_(back, lb, false);
    for (const float a : {0.07f, 0.14f})
        for (const float s : {-1.0f, 1.0f})
            by_(side, s * a, true), by_(over, s * a, true);
}
// On with them by a little, as all of the hand; where it's caught it's drawn back along its fingers. 1: there's a way; -1: there's none.
inline int Looks(Work& w, Fetch& o, const float* x, const float* shoulder, const float* wrist, int turns) {
    const auto place = [&](bool his) {
        Fetch::Place& p = o.by[o.places++];
        p.his = his;
        Copy(o.x, p.at);
        if (p.his)
            Less(o.x, o.to, p.at);
    };
    for (; turns > 0 && o.at < o.tries; --turns) {
        const Fetch::Try& one = o.of[o.at];
        float to[3], d[3];
        Less(shoulder, o.to, d), Unit(d);
        if (o.leg == 0)
            Add(x, one.by, 1.0f, to);
        else
            Add(o.to, d, o.leg == 1 ? one.on : 0.0f, to);
        const float left = solid::Apart(o.x, to);
        const Went a = Slide(w, o.x, to, 0.20f, 0.20f, 10, nullptr, &w.all);
        const float now = solid::Apart(o.x, to);
        o.gone += a.way;
        bool not_ = o.gone > 1.6f || o.places >= Fetch::kPlaces;
        if (a.arrived || now < (o.leg == 2 ? 0.03f : 0.015f)) {
            if (o.leg == 2)
                return 1;
            if (!not_)
                place(o.leg == 1);
            o.leg += o.leg == 0 && one.on == 0.0f ? 2 : 1;
        } else if (!not_ && (a.way < 0.01f || now > left - 0.15f * a.way)) {  // (caught)
            not_ = o.leg > 0 || ++o.again > 3;
            if (!not_) {
                float was[3];
                Copy(o.x, was);
                Add(o.x, wrist, kDrawnBack, to);
                Slide(w, o.x, to, kDrawnBack, kDrawnBack, 6, nullptr, &w.all);
                not_ = solid::Apart(o.x, was) < 0.3f * kDrawnBack;
                if (!not_)
                    place(false);
            }
        }
        if (not_) {
            ++o.at, o.leg = o.again = o.places = 0, o.gone = 0.0f;
            Copy(x, o.x);
        }
    }
    return o.at < o.tries ? 0 : -1;
}

// ---- Skin in faces, four points at a time ----
// How deep a point is that went in through face j on its way from a: out again by the nearest face it could have come in by (one before which its anchor is too). by: that one.
inline float Out_(const Local* faces, const uint8_t* list, int count, int j, const float* x, const float* a, float deep, int& by) {
    by = j;
    if (faces[j].sheet)
        return deep;
    for (int i = 0; i < count; ++i) {
        const int k = list ? list[i] : i;
        const Local& t = faces[k];
        if (k == j || t.thing != faces[j].thing || t.sheet)
            continue;
        const float d = t.d - Dot(t.n, x);
        if (d >= deep || d <= 0.0f || !(Dot(t.n, a) > t.d))
            continue;
        const float p[3] = {x[0] + t.n[0] * d, x[1] + t.n[1] * d, x[2] + t.n[2] * d};
        if (Dot(t.o[0], p) > t.e[0] + kSeam || Dot(t.o[1], p) > t.e[1] + kSeam || Dot(t.o[2], p) > t.e[2] + kSeam)
            continue;
        deep = d, by = k;
    }
    return deep;
}
// The deepest of them past any face the way from its anchor goes in through (0: none deeper than `least`); by: that face.
inline float Deepest(const float* x, const float* y, const float* z, const float* ax, const float* ay, const float* az, int n, const Local* faces, const uint8_t* list, int count, const float* shift,
                     float least, int& by) {
    float worst = least;
    by = -1;
    const __m128 zero = _mm_setzero_ps(), one = _mm_set1_ps(1.0f);
    for (int j = 0; j < count; ++j) {
        const Local& t = faces[list ? list[j] : j];
        const __m128 nx = _mm_set1_ps(t.n[0]), ny = _mm_set1_ps(t.n[1]), nz = _mm_set1_ps(t.n[2]), nd = _mm_set1_ps(t.d - Dot(t.n, shift));
        __m128 limit = _mm_set1_ps(-worst);
        for (int i = 0; i < n; i += 4) {
            const int k = i + 4 <= n ? i : n - 4;
            const __m128 X = _mm_loadu_ps(x + k), Y = _mm_loadu_ps(y + k), Z = _mm_loadu_ps(z + k);
            __m128 d = _mm_sub_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(X, nx), _mm_mul_ps(Y, ny)), _mm_mul_ps(Z, nz)), nd);
            if (!t.sheet && !_mm_movemask_ps(_mm_cmplt_ps(d, limit)))
                continue;
            const __m128 AX = _mm_loadu_ps(ax + k), AY = _mm_loadu_ps(ay + k), AZ = _mm_loadu_ps(az + k);
            __m128 a = _mm_sub_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(AX, nx), _mm_mul_ps(AY, ny)), _mm_mul_ps(AZ, nz)), nd);
            if (t.sheet) {
                const __m128 sign = _mm_and_ps(a, _mm_set1_ps(-0.0f));
                a = _mm_xor_ps(a, sign), d = _mm_xor_ps(d, sign);
            }
            __m128 mask = _mm_and_ps(_mm_cmplt_ps(d, limit), _mm_cmpgt_ps(a, zero));
            if (!_mm_movemask_ps(mask))
                continue;
            const __m128 s = _mm_min_ps(_mm_div_ps(a, _mm_max_ps(_mm_sub_ps(a, d), _mm_set1_ps(1e-9f))), one);
            const __m128 px = _mm_add_ps(AX, _mm_mul_ps(s, _mm_sub_ps(X, AX))), py = _mm_add_ps(AY, _mm_mul_ps(s, _mm_sub_ps(Y, AY))), pz = _mm_add_ps(AZ, _mm_mul_ps(s, _mm_sub_ps(Z, AZ)));
            for (int e = 0; e < 3; ++e) {
                const __m128 past = _mm_add_ps(_mm_add_ps(_mm_mul_ps(px, _mm_set1_ps(t.o[e][0])), _mm_mul_ps(py, _mm_set1_ps(t.o[e][1]))), _mm_mul_ps(pz, _mm_set1_ps(t.o[e][2])));
                mask = _mm_and_ps(mask, _mm_cmple_ps(past, _mm_set1_ps(t.e[e] - Dot(t.o[e], shift) + kEdge)));
            }
            if (const int bits = _mm_movemask_ps(mask)) {
                alignas(16) float deep[4];
                _mm_store_ps(deep, d);
                for (int b = 0; b < 4; ++b)
                    if ((bits >> b & 1) && -deep[b] > worst) {
                        const float p[3] = {x[k + b] + shift[0], y[k + b] + shift[1], z[k + b] + shift[2]}, q[3] = {ax[k + b] + shift[0], ay[k + b] + shift[1], az[k + b] + shift[2]};
                        // (By so little past the face's side it's the edge that comes near its flesh: in it by that much less.)
                        const float high = Dot(t.n, q) - t.d, k_ = high / std::fmax(high - Dot(t.n, p) + t.d, 1e-9f);
                        float past = -1.0f;
                        for (int e = 0; e < 3; ++e)
                            past = std::fmax(past, Dot(t.o[e], q) + k_ * (Dot(t.o[e], p) - Dot(t.o[e], q)) - t.e[e]);
                        const float most = past > 0.0f && !t.sheet ? std::fmin(-deep[b], kEdge - past) : -deep[b];
                        int face;
                        if (const float in = most > worst ? Out_(faces, list, count, list ? list[j] : j, p, q, most, face) : 0.0f; in > worst)
                            worst = in, by = face;
                    }
                limit = _mm_set1_ps(-worst);
            }
        }
    }
    return by < 0 ? 0.0f : worst;
}
inline void Into(const Local& t, const float* place, Local& o) {  // (a face as seen from a placement)
    const float at[3] = {place[3], place[7], place[11]};
    TurnBack(place, t.n, o.n);
    o.d = t.d - Dot(t.n, at);
    for (int e = 0; e < 3; ++e)
        TurnBack(place, t.o[e], o.o[e]), o.e[e] = t.e[e] - Dot(t.o[e], at);
    o.sheet = t.sheet, o.thing = t.thing;
}
// The faces round the drawn hand, in its own space.
inline void ToHand(Work& w, const float* glove, const float* at) {
    w.locals = 0;
    for (Work::Reached& r : w.reached)
        r.good = false;
    PickNear(w, at, kHandReach);
    for (int j = 0; j < w.picks && w.locals < kHandFaces; ++j) {
        const Tri& t = w.tri[w.pick[j]];
        const float high = Dot(t.n, at) - t.d;
        if (std::fabs(high) > kHandReach || (high < -0.12f && !t.sheet))
            continue;
        Local a;
        std::memcpy(a.n, t.n, sizeof(a.n)), std::memcpy(a.o, t.o, sizeof(a.o)), std::memcpy(a.e, t.e, sizeof(a.e));
        a.d = t.d, a.sheet = t.sheet, a.thing = t.thing;
        w.of[w.locals] = w.pick[j];
        Into(a, glove, w.local[w.locals++]);
    }
}
// Of those, the ones that come into a ball (the hand's own space).
inline int Within_(const Work& w, const float* at, float round, uint8_t* list) {
    int n = 0;
    for (int j = 0; j < w.locals; ++j) {
        const Local& t = w.local[j];
        if (std::fabs(Dot(t.n, at) - t.d) > round)
            continue;
        if (Dot(t.o[0], at) - t.e[0] > round || Dot(t.o[1], at) - t.e[1] > round || Dot(t.o[2], at) - t.e[2] > round)
            continue;
        list[n++] = static_cast<uint8_t>(j);
    }
    return n;
}
// The skin and its anchors as the bones have them.
inline void Skin_(Work& w, const palmflat::Skin& s, int from, int to) {
    palmflat::PoseSkin(s, w.bones, from, to, w.skin);
    const Body& b = w.body;
    for (int p = 0; p < 6; ++p)
        if (from < (p ? b.fold.last[p - 1] : b.fold.palms) && to > (p ? b.fold.base[p - 1] : 0))
            w.reached[p].good = false;
    for (int i = from; i < to; ++i) {
        const auto& c = w.bones.c[b.moves[i]];
        const float* p = b.anchor[i];
        const __m128 q = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_load_ps(c[0]), _mm_set1_ps(p[0])), _mm_mul_ps(_mm_load_ps(c[1]), _mm_set1_ps(p[1]))),
                                    _mm_add_ps(_mm_mul_ps(_mm_load_ps(c[2]), _mm_set1_ps(p[2])), _mm_load_ps(c[3])));
        alignas(16) float a[4];
        _mm_store_ps(a, q);
        w.anchor.x[i] = a[0], w.anchor.y[i] = a[1], w.anchor.z[i] = a[2];
    }
}
inline void PutFinger(Work& w, int f, const Q* q) {
    float bones[3][12];
    palmflat::FingerBones(f, q, bones);
    for (int d = 0; d < 3; ++d)
        w.bones.Put(palmflat::TheRig().bone[f][d + 1], bones[d]);
}
inline float DeepSkin(const Work& w, int from, int to, const uint8_t* list, int count, const float* shift, float least, int& by) {
    return Deepest(w.skin.x + from, w.skin.y + from, w.skin.z + from, w.anchor.x + from, w.anchor.y + from, w.anchor.z + from, to - from, w.local, list, count, shift, least, by);
}
// The faces a part of the skin can be in: part 0 the palm's, then each finger's with its root.
inline const Work::Reached& Reaches(Work& w, int part, const float* shift) {
    Work::Reached& r = w.reached[part];
    if (r.good && solid::Apart(r.at, shift) <= kReachBy)
        return r;
    const palmflat::Fold& fold = w.body.fold;
    const int from = part ? fold.base[part - 1] : 0, to = part ? fold.last[part - 1] : fold.palms;
    float mid[3], half[3];
    const float* const of[3][2] = {{w.skin.x, w.anchor.x}, {w.skin.y, w.anchor.y}, {w.skin.z, w.anchor.z}};
    for (int i = 0; i < 3; ++i) {
        __m128 low = _mm_set1_ps(FLT_MAX), high = _mm_set1_ps(-FLT_MAX);
        for (const float* a : of[i])
            for (int k = from; k < to; k += 4) {
                const __m128 v = _mm_loadu_ps(a + (k + 4 <= to ? k : std::max(to - 4, from)));
                low = _mm_min_ps(low, v), high = _mm_max_ps(high, v);
            }
        alignas(16) float l[4], h[4];
        _mm_store_ps(l, low), _mm_store_ps(h, high);
        const float a = std::fmin(std::fmin(l[0], l[1]), std::fmin(l[2], l[3])), b = std::fmax(std::fmax(h[0], h[1]), std::fmax(h[2], h[3]));
        mid[i] = 0.5f * (a + b) + shift[i], half[i] = 0.5f * (b - a) + kReachBy;
    }
    const auto side = [&](const float* n) { return std::fabs(n[0]) * half[0] + std::fabs(n[1]) * half[1] + std::fabs(n[2]) * half[2]; };
    r.count = 0;
    for (int j = 0; j < w.locals; ++j) {
        const Local& t = w.local[j];
        bool reaches = std::fabs(Dot(t.n, mid) - t.d) <= side(t.n);  // (some of it on each side of its plane)
        for (int e = 0; e < 3 && reaches; ++e)
            reaches = Dot(t.o[e], mid) - t.e[e] <= side(t.o[e]) + 0.01f;
        if (reaches)
            r.list[r.count++] = static_cast<uint8_t>(j);
    }
    std::memcpy(r.at, shift, sizeof(r.at));
    r.good = true;
    return r;
}
inline float DeepPart(Work& w, int part, int from, int to, const float* shift, float least, int& by) {
    const Work::Reached& r = Reaches(w, part, shift);
    by = -1;
    return r.count ? DeepSkin(w, from, to, r.list, r.count, shift, least, by) : 0.0f;
}
inline float DeepBone(const Work& w, int f, const uint8_t* list, int count, const float* shift, float least, int& by);
// All of it, its fingers' bones too: the deepest over `most`. Any: it's enough that there's one.
inline float DeepAll(Work& w, const float* shift, float most, int& by, bool any) {
    float d = 0.0f;
    by = -1;
    for (int p = 0; p < 6 && !(any && by >= 0); ++p) {
        int b;
        if (const float e = DeepPart(w, p, p ? w.body.fold.base[p - 1] : 0, p ? w.body.fold.last[p - 1] : w.body.fold.palms, shift, std::fmax(most, d), b); b >= 0)
            d = e, by = b;
        const Work::Reached& r = w.reached[p];
        if (p > 0 && r.count)
            if (const float e = DeepBone(w, p - 1, r.list, r.count, shift, 0.0f, b); b >= 0 && e > d)
                d = e, by = b;
    }
    return d;
}
// A finger's joints as places (its bones already put), as four more points: one all of whose skin is past a face is in it by those.
inline float DeepBone(const Work& w, int f, const uint8_t* list, int count, const float* shift, float least, int& by) {
    const palmflat::Rig& r = palmflat::TheRig();
    float p[4][3];
    Copy(w.body.ball[f == 0 ? 2 : f == 1 ? 3 : f == 2 ? 6 : 4], p[0]);
    float at[4][3];
    for (int d = 0; d < 4; ++d) {
        float q[3];
        Copy(r.joint[f][d], q);
        if (d == 3)
            for (int i = 0; i < 3; ++i)
                q[i] = r.joint[f][2][i] + 0.85f * (r.joint[f][3][i] - r.joint[f][2][i]);
        const auto& c = w.bones.c[r.bone[f][d > 0 ? d : 1]];
        for (int i = 0; i < 3; ++i)
            at[d][i] = c[0][i] * q[0] + c[1][i] * q[1] + c[2][i] * q[2] + c[3][i];
    }
    float x[3][4], a[3][4];
    for (int d = 0; d < 4; ++d)
        for (int i = 0; i < 3; ++i)
            x[i][d] = at[d][i], a[i][d] = d > 0 ? at[d - 1][i] : p[0][i];
    float deep = Deepest(x[0], x[1], x[2], a[0], a[1], a[2], 4, w.local, list, count, shift, least, by);
    if (by < 0)
        return 0.0f;
    // (All of it past where its bone goes in is in it: as deep as the deepest of its joints and the skin round that.)
    const Local& t = w.local[by];
    const float s = t.sheet && Dot(t.n, p[0]) + Dot(t.n, shift) < t.d ? -1.0f : 1.0f;
    for (int d = 0; d < 4; ++d)
        deep = std::fmax(deep, s * (t.d - Dot(t.n, at[d]) - Dot(t.n, shift)));
    return deep + 0.008f;
}

// ---- A finger closed onto what's under it, joint by joint from the palm out, each till its skin touches ----
struct Finger {
    Local face[64];
    int count = 0;
};
inline bool Free(const Body& b, int f, const Finger& s, const float* degrees, int from, float give) {
    float x = 0.0f, y = 0.0f, turn = 0.0f;
    alignas(16) float o[4][Line::kMost];
    const float none[3] = {};
    for (int k = 0; k < 3; ++k) {
        turn += degrees[k] * palmflat::kDeg;
        const float c = std::cos(turn), n = std::sin(turn);
        if (k >= from) {
            const Line& l = b.line[f][k];
            const __m128 C = _mm_set1_ps(c), S = _mm_set1_ps(n), OX = _mm_set1_ps(x), OY = _mm_set1_ps(y);
            for (int i = 0; i < l.count; i += 4) {
                const __m128 X = _mm_load_ps(l.x + i), Y = _mm_load_ps(l.y + i), A = _mm_load_ps(l.ax + i), B = _mm_load_ps(l.ay + i);
                _mm_store_ps(o[0] + i, _mm_add_ps(_mm_sub_ps(_mm_mul_ps(X, C), _mm_mul_ps(Y, S)), OX));
                _mm_store_ps(o[1] + i, _mm_add_ps(_mm_add_ps(_mm_mul_ps(X, S), _mm_mul_ps(Y, C)), OY));
                _mm_store_ps(o[2] + i, _mm_add_ps(_mm_sub_ps(_mm_mul_ps(A, C), _mm_mul_ps(B, S)), OX));
                _mm_store_ps(o[3] + i, _mm_add_ps(_mm_add_ps(_mm_mul_ps(A, S), _mm_mul_ps(B, C)), OY));
            }
            int by;
            if (Deepest(o[0], o[1], l.z, o[2], o[3], l.az, l.count, s.face, nullptr, s.count, none, give, by) > 0.0f)
                return false;
        }
        if (k < 2) {
            const float* e = b.fold.bone[f][k];
            x += e[0] * c - e[1] * n, y += e[0] * n + e[1] * c;
        }
    }
    return true;
}
// From where it was the last time: a little on where it's free, back where it isn't, and then the very place. low is always free (or it's `least` and isn't).
template <typename F>
inline float Finds(float least, float most, const float* was, float step, const F& free_, bool* touches, bool& nowhere, bool look) {
    const bool before = nowhere;  // (nowhere free the last time: that isn't looked for in every picture)
    nowhere = false;
    float low = least, high = most;
    const float none = was ? Within(*was, least, most) : Within(0.0f, least, most);  // (nowhere free: it's not its bend that takes it out, and it keeps that)
    *touches = true;
    bool known = false;
    if (was && *was > least && *was <= most) {
        if (free_(*was)) {
            low = *was, known = true;
            if (low >= most - 1e-4f) {
                *touches = false;
                return most;
            }
            if (!free_(std::fmin(low + palmflat::kHair, most)))
                return low;
            for (float s = step; low + s < most; s *= 2.5f) {
                if (!free_(low + s)) {
                    high = low + s;
                    break;
                }
                low += s;
            }
        } else {
            if (before && !look) {
                nowhere = true;
                return none;
            }
            high = *was;
            for (float s = step; high - s > least; s *= 2.5f) {
                if (free_(high - s)) {
                    low = high - s, known = true;
                    break;
                }
                high -= s;
            }
        }
    } else {
        // (Anew: on from bent back, no further at once than anything a finger lies on is thick.)
        if (!free_(least)) {
            nowhere = true;
            return none;
        }
        known = true;
        for (float s = least + 9.0f; s < most; s += 9.0f) {
            if (!free_(s)) {
                high = s;
                break;
            }
            low = s;
        }
    }
    if (high >= most) {
        if (free_(most)) {
            *touches = false;
            return most;
        }
        high = most;
    }
    if (!known && !free_(least)) {
        nowhere = true;
        return none;
    }
    while (high - low > palmflat::kHair) {
        const float mid = 0.5f * (low + high);
        (free_(mid) ? low : high) = mid;
    }
    return low;
}
// Returns whether it hangs, nothing under it.
inline bool Closes(const Work& w, int f, const float* shift, float press, float* degrees, const float* was, bool* nowhere, bool look) {
    const palmflat::Rig& r = palmflat::TheRig();
    const auto mix = [&](const float* a, const float* b) { return a[f - 1] + (b[f - 1] - a[f - 1]) * press; };
    const Q apart = About(r.palm, mix(palmflat::kApart, palmflat::kApartPressed));
    float along[3], down[3], across[3], at[3], own[12], mid[3];
    palmflat::Turn(apart, r.along[f], along), palmflat::Turn(apart, r.down[f], down), palmflat::Turn(apart, r.bend[f], across);
    Add(r.joint[f][0], shift, 1.0f, at);
    palmflat::Columns(along, down, across, at, own);
    Add(at, along, 0.045f, mid);
    static thread_local Finger s;
    uint8_t list[kHandFaces];
    s.count = Within_(w, mid, 0.072f, list);
    // (What only comes against its side it can't bend away from: the hand is held off that, palm and all. And only what's in the slice it goes through as it bends.)
    int faces = 0;
    const float* const slice = w.body.slice[f];
    const float in[3] = {0.045f, -0.005f, 0.5f * (slice[0] + slice[1])}, half[3] = {0.075f, 0.100f, 0.5f * (slice[1] - slice[0]) + 0.001f};
    const auto side = [&](const float* n) { return std::fabs(n[0]) * half[0] + std::fabs(n[1]) * half[1] + std::fabs(n[2]) * half[2]; };
    for (int i = 0; i < s.count && faces < 64; ++i) {
        Local& t = s.face[faces];
        Into(w.local[list[i]], own, t);
        bool there = std::fabs(t.n[2]) < kBeside && std::fabs(Dot(t.n, in) - t.d) <= side(t.n);
        for (int e = 0; e < 3 && there; ++e)
            there = Dot(t.o[e], in) - t.e[e] <= side(t.o[e]) + 0.005f;
        faces += there;
    }
    s.count = faces;
    const float give = palmflat::kSquash * press;
    const float least[3] = {palmflat::kKnuckleLeast, palmflat::kMiddleLeast, palmflat::kLastLeast + (palmflat::kLastLeastPressed - palmflat::kLastLeast) * press};
    degrees[0] = least[0], degrees[1] = mix(palmflat::kArchMiddle, palmflat::kArchMiddlePressed), degrees[2] = mix(palmflat::kArchLast, palmflat::kArchLastPressed);
    bool hangs = true;
    for (int k = 0; k < 3; ++k) {
        bool touches = false;
        degrees[k] = Finds(least[k], palmflat::kLoose[f - 1][k], was ? was + k : nullptr, 1.6f,
                           [&](float d) {
                               degrees[k] = d;
                               return Free(w.body, f, s, degrees, k, give);
                           },
                           &touches, nowhere[k], look);
        hangs = hangs && !touches;
    }
    return hangs;
}
// The thumb, swung from the palm till it touches, and its end brought down the same way.
inline void ClosesThumb(Work& w, const palmflat::Skin& skin, const float* shift, float press, palmflat::Laid& laid, const palmflat::Laid* was, bool* nowhere, bool look) {
    const palmflat::Fold& fold = w.body.fold;
    const float give = palmflat::kSquash * press;
    uint8_t list[kHandFaces];
    float mid[3];
    for (int i = 0; i < 3; ++i)
        mid[i] = 0.4f * palmflat::TheRig().joint[0][0][i] + 0.6f * palmflat::TheRig().joint[0][3][i] + shift[i];
    const int count = Within_(w, mid, 0.075f, list), from = fold.first[0], to = fold.last[0];
    int ball = from;
    while (ball < to && skin.points[ball].part < 2)
        ++ball;
    const auto free_ = [&](bool whole) {
        Joints j;
        palmflat::LaidJoints(laid, press, j);
        PutFinger(w, 0, j.of[0]);
        Skin_(w, skin, whole ? from : ball, to);
        int by;
        return !(whole && DeepSkin(w, from, ball, list, count, shift, std::fmax(palmflat::kBall, give), by) > 0.0f) && !(DeepSkin(w, ball, to, list, count, shift, give, by) > 0.0f);
    };
    bool touches;
    laid.thumbDown = 0.0f;
    laid.thumbOut = Finds(palmflat::kThumbOutLeast, palmflat::kThumbOutMost, was ? &was->thumbOut : nullptr, 2.0f,
                          [&](float d) {
                              laid.thumbOut = d;
                              return free_(true);
                          },
                          &touches, nowhere[0], look);
    laid.thumbDown = Finds(0.0f, palmflat::kThumbDownMost, was ? &was->thumbDown : nullptr, 2.0f,
                           [&](float d) {
                               laid.thumbDown = d;
                               return free_(false);
                           },
                           &touches, nowhere[1], look);
}
// What a finger must give to be out of what it's pushed at (palmflat.h's ways: back, curled, to a side): as it gave before unless another is far less.
inline palmflat::Give GivesWay(Work& w, const palmflat::Skin& skin, int f, const Q* pose, float open, const uint8_t* list, int count, const float* shift, float give, uint8_t& way, float& share, bool look) {
    using namespace palmflat;
    const Fold& fold = w.body.fold;
    const float most = give + kGiveEnds;
    const auto free_ = [&](const Q* q) {
        PutFinger(w, f, q);
        Skin_(w, skin, fold.first[f], fold.last[f]);
        int by;
        return !(DeepSkin(w, fold.first[f], fold.last[f], list, count, shift, most, by) > 0.0f) && !(DeepBone(w, f, list, count, shift, 0.0f, by) > 0.0f);
    };
    Give best;
    float least = FLT_MAX, bestShare = 1.0f;
    uint8_t bestWay = kStays;
    const uint8_t before = way;
    for (int n = 0; n < kWays; ++n) {
        const int k = n == 0 ? before : n;
        if (k == kStays || (n > 0 && k == before))
            continue;
        if (n > 0 && bestWay == before && before != kStays && !look)
            break;
        const Give all = AllTheWay(pose, f, k, open);
        if (all.None())
            continue;
        const auto at = [&](float s) {
            Give g = all;
            for (float& b : g.bend)
                b *= s;
            g.side *= s;
            return g;
        };
        const auto ok = [&](float s) {
            Q q[3];
            Given(pose, f, at(s), q);
            return free_(q);
        };
        float low = 0.0f, high = -1.0f;
        if (k == before && share > kShareHair && share < 1.0f && ok(share)) {
            high = share;
            low = std::fmax(share - kShareHair, 0.0f);
            if (ok(low)) {
                high = low, low = std::fmax(high - 0.10f, 0.0f);
                if (low > 0.0f && ok(low))
                    high = low, low = 0.0f;
            } else {
                low = high;
            }
        } else {
            for (const float s : {0.1f, 0.3f, 0.6f, 1.0f}) {
                if (ok(s)) {
                    high = s;
                    break;
                }
                low = s;
            }
        }
        if (high < 0.0f)
            continue;
        while (high - low > 0.012f) {
            const float mid = 0.5f * (low + high);
            (ok(mid) ? high : low) = mid;
        }
        const Give g = at(high);
        const float cost = (std::fabs(g.bend[0]) * 0.09f + std::fabs(g.bend[1]) * 0.05f + std::fabs(g.bend[2]) * 0.03f + std::fabs(g.side) * 0.12f) * (k == before ? 0.5f : 1.0f);
        if (cost < least)
            least = cost, best = g, bestWay = static_cast<uint8_t>(k), bestShare = high;
    }

    way = bestWay, share = bestShare;
    return best;
}

// ---- The way out where it lies: of the nearest places round its balls, each by how near it is and by how squarely the real palm faces it ----
struct Way {
    float n[3] = {};
    float facing = 0.0f, near_ = FLT_MAX;  // how much of what's there it faces; how far off the nearest is
};
inline Way SoftWay(Work& w, const float* x, const float* down, float more) {
    Way r;
    Contacts c;
    PickNear(w, x, 0.075f + kWay);
    Gather(w, x, kWay, c);
    float least[kBalls], all = 0.0f, faced = 0.0f, sum[3] = {};
    for (float& l : least)
        l = FLT_MAX;
    for (int i = 0; i < c.count; ++i)
        least[c.of[i].ball] = std::fmin(least[c.of[i].ball], c.of[i].gap), r.near_ = std::fmin(r.near_, c.of[i].gap);
    for (int k = 0; k < kBalls; ++k) {
        if (least[k] == FLT_MAX)
            continue;
        float s = 0.0f, f = 0.0f, n[3] = {};
        for (int i = 0; i < c.count; ++i) {
            const Contact& a = c.of[i];
            if (a.ball != k)
                continue;
            const float in = 1.0f - (a.gap - least[k]) / kWaySoft;
            if (in <= 0.0f)
                continue;
            const float into[3] = {-a.n[0], -a.n[1], -a.n[2]}, u = in * in, v = u * (1.0f - Smooth(palmflat::kTurnAll + more, palmflat::kTurnNone + more, Angle(down, into)));
            s += u, f += v;
            Add(n, a.n, v, n);
        }
        const float weight = kWeighs[k] * (1.0f - Smooth(0.0f, kWaySpread, least[k] - r.near_)) * (1.0f - Smooth(0.7f * kWay, kWay, least[k]));
        all += weight, faced += weight * f / s;
        Add(sum, n, weight / s, sum);
    }
    if (all > 1e-6f && Length(sum) > 1e-5f) {
        Copy(sum, r.n);
        Unit(r.n);
        r.facing = faced / all;
    }
    return r;
}

}  // namespace detail

// One picture. True: `out` has this hand: out.set with its glove and its fingers' bones, or not set (as tracked). False: nothing known here, the rules before this one have it.
inline bool Step(State& state, const palmflat::HandIn& in, const nearfaces::Near& near_, palmflat::HandOut& out) {
    using namespace detail;
    Core& h = state.c;
    Work& w = state.w;
    out.set = out.landed = false;
    const palmflat::Rig& rig = palmflat::TheRig();
    bool fine = in.skin && in.bones && solid::Fine(in.glove, 12) && solid::Fine(in.plain, 3) && std::fabs(in.lift) < 10.0f && solid::Fine(&in.bones[0][0], handpose::kBones * 12);
    for (int i = 0; fine && i < 12; ++i)
        fine = std::fabs(in.bones[1][i] - (i % 5 == 0 && i < 11 ? 1.0f : 0.0f)) < 1e-3f;
    for (int f = 0; f < 5 && fine; ++f)
        fine = handpose::OffRigid(in.bones[rig.bone[f][3]]) < 1e-3f;
    if (!in.open || !fine || !near_.have) {
        Forget(state);
        h.why = !in.open ? "let go" : !fine ? "not a hand of its own" : "nothing known here";
        return false;
    }
    const palmflat::Skin& skin = *in.skin;
    if (w.body.of != skin.points)
        MakeBody(skin, w.body), h.haveSkin = false;
    const Body& body = w.body;
    const float dt = solid::Seconds(in.dt), rate = Within(dt * 72.0f, 0.0f, 4.0f);
    float raised[12], real[3];
    std::memcpy(raised, in.glove, sizeof(raised));
    Place(raised, body.ball[0], real);
    // ---- Too many faces for all of them to be in it: only while those round the hand itself are ----
    if (!near_.whole) {
        float at[3], off = 0.0f;
        for (int i = 0; i < 3; ++i) {
            at[i] = h.have ? h.x[i] + static_cast<float>(h.origin[i] - in.origin[i]) : real[i];
            const float d = at[i] - near_.middle[i] - static_cast<float>(near_.origin[i] - in.origin[i]);
            off += d * d;
        }
        if (std::sqrt(off) + kHandReach + (state.few ? kKnownBy : 0.0f) > near_.radius) {
            Forget(state);
            h.why = "too much round it for all of it to be known";
            state.few = true;
            return false;
        }
    }
    state.few = false, h.whole = near_.whole;
    Know(w, near_, in.origin);
    h.faces = near_.count;
    ++h.picture;
    // ---- The real hand: up on the floor he's on, and as it's taken: shaken a little on something, it lies still ----
    // (That floor's lift: where the floor is among the faces they hold it, each finger where it's in, and none of it is in it; high over it all is, as in the solid world, a gun's beside
    // it too; and as it comes down on it less and less.)
    float lifted = in.lift;
    if (in.lift > 0.0f) {
        const float room = std::fmax(kLiftOver * in.lift, 0.12f), from[3] = {real[0], real[1] + in.lift, real[2]}, under[3] = {real[0], real[1] - room - kBall[0][2], real[2]};
        if (const Through_ t = Goes(w, from, under); t.met > 0)
            lifted *= Smooth(0.0f, room, t.share * (in.lift + room + kBall[0][2]) - in.lift - kBall[0][2]);
        if (h.have) {  // (over an edge no jump)
            float was[3];
            for (int i = 0; i < 3; ++i)
                was[i] = h.real[i] + static_cast<float>(h.origin[i] - in.origin[i]) - (i == 1 ? h.lifted : 0.0f);
            const float most = 0.7f * solid::Apart(real, was) + 0.30f * dt;
            lifted = Within(lifted, h.lifted - most, h.lifted + most);
        }
    }
    raised[7] += lifted, real[1] += lifted;
    if (h.have && std::memcmp(h.origin, in.origin, sizeof(h.origin)) != 0)
        for (Held& a : h.by_skin)
            a.ago = FLT_MAX;
    if (h.have)
        for (int i = 0; i < 3; ++i) {
            const float by = static_cast<float>(h.origin[i] - in.origin[i]);
            h.body[i] += by, h.hand[i] += by, h.x[i] += by, h.hook.at[i] += by, h.hook.was[i] += by, h.g[i] += by, h.as[i] += by, h.real[i] += by, h.used[i] += by, h.at[i] += by, h.comesWas[i] += by, h.gloveWas[i * 4 + 3] += by;
            h.fetch.seen[i] += by, h.fetch.asked[i] += by, h.fetch.x[i] += by, h.fetch.to[i] += by;
            for (Fetch::Place& p : h.fetch.by)
                p.at[i] += p.his ? 0.0f : by;
            for (Core::Tried& t : h.tried)
                t.d += t.n[i] * by, t.at[i] += by;
        }
    std::memcpy(h.origin, in.origin, sizeof(h.origin));
    if (h.have && (h.anew || solid::Apart(real, h.real) > 0.5f)) {
        const int rounds = h.rounds, cameRound = h.cameRound + h.anew, tries = h.tries, leaps = h.leaps;
        h = Core{};
        h.rounds = rounds, h.cameRound = cameRound, h.tries = tries, h.leaps = leaps;
    }
    h.lifted = lifted;
    std::memcpy(h.origin, in.origin, sizeof(h.origin));
    const bool begins = !h.have;
    float went = 0.0f;
    {
        const float still = h.touches ? kStill : 0.0f, was[3] = {h.used[0], h.used[1], h.used[2]};
        float d[3];
        Less(h.used, real, d);
        const float l = Length(d), keep = begins ? 0.0f : std::fmin(l, h.touches ? still : std::fmax(l - 0.05f * dt, 0.0f) * (l < 2.0f * kStill ? 1.0f : 0.0f));
        for (int i = 0; i < 3 && (begins || !h.touches || l > still); ++i)
            h.used[i] = real[i] + (l > 1e-7f ? d[i] * (keep / l) : 0.0f);
        went = begins ? 0.0f : solid::Apart(h.used, was);
        Copy(real, h.real);
        // (Its turn likewise.)
        if (h.haveRows && !begins) {
            float by[12] = {};
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    by[i * 4 + j] = h.rows[i * 4] * raised[j * 4] + h.rows[i * 4 + 1] * raised[j * 4 + 1] + h.rows[i * 4 + 2] * raised[j * 4 + 2];
            const Q off = palmflat::FromRows(by);
            const float a = Degrees(off), most = h.touches ? kStillTurn : std::fmax(a - 6.0f * dt, 0.0f) * (a < 2.0f * kStillTurn ? 1.0f : 0.0f);
            float turn[12] = {};
            if (a > most || !h.touches) {
                palmflat::Rows(a > most ? Share(off, a > 1e-5f ? most / a : 0.0f) : off, turn);
                solid::Then(turn, raised, h.rows);
            }
        } else {
            std::memcpy(h.rows, raised, sizeof(raised));
        }
        h.haveRows = true;
    }
    // ---- He holds still, on something that does: so does what's drawn ----
    {
        const bool other = near_.serial != h.serial || std::memcmp(h.usedWas, h.used, sizeof(h.used)) != 0 || std::memcmp(h.rowsWas, h.rows, sizeof(h.rows)) != 0;
        float bones = 0.0f;
        for (int b = 0; b < handpose::kBones; ++b)
            for (int i = 0; i < 12; ++i)
                bones = std::fmax(bones, std::fabs(in.bones[b][i] - h.bonesWas[b][i]));
        bool moves = h.moves;
        for (int k = 0; k < w.count && !moves; ++k)
            moves = Dot(w.tri[k].v, w.tri[k].v) > 1e-8f;
        // (Where he's come round something himself, or sees the real hand far from the drawn one, it's looked at.)
        const bool sees = in.haveShoulder && (solid::Apart(in.shoulder, h.shoulderWas) > 0.03f || (h.nearer > 0.0f && solid::Apart(h.x, h.used) > kFarBy));
        h.stillFor = begins || other || sees || bones > 0.01f || moves || !h.touches || h.comes || h.deepest > kInMost + 0.0004f ? 0.0f : h.stillFor + dt;
        h.serial = near_.serial;
        std::memcpy(h.usedWas, h.used, sizeof(h.used)), std::memcpy(h.rowsWas, h.rows, sizeof(h.rows));
        if (h.stillFor == 0.0f)
            std::memcpy(h.bonesWas, in.bones, sizeof(h.bonesWas)), Copy(in.shoulder, h.shoulderWas);
        if (h.stillFor > kRests && h.drawn && !h.lands && !(h.hook.step && h.hook.all)) {
            std::memcpy(out.glove, h.gloveWas, sizeof(out.glove)), std::memcpy(out.bones, h.tableWas, sizeof(out.bones));
            out.set = true;
            h.why = "rests";
            return true;
        }
    }
    float down[3];
    Turn(h.rows, skin.down, down);
    Unit(down);

    // ---- Nothing near: the hand as it is ----
    {
        PickNear(w, h.used, kHandReach + 0.02f);
        const bool as = begins || (h.x[0] == h.g[0] && h.x[1] == h.g[1] && h.x[2] == h.g[2] && !h.goes && !h.comes && !h.touches && !h.drawn);
        if (w.picks == 0 && as && Goes(w, begins && in.haveShoulder ? in.shoulder : h.used, h.used).ends < 0) {
            const float offFor = h.offFor + dt;
            std::memcpy(h.real, real, sizeof(real));
            h.have = true, h.drawn = h.held = h.haveAs = h.touches = false, h.on = false, h.clearOf = true, h.offFor = offFor, h.haveLaid = false, h.haveSkin = false, h.laid = h.share = 0.0f;
            Copy(h.used, h.x), Copy(h.used, h.g);
            h.turned = h.target = Q{};
            h.deep = h.deepest = 0.0f;
            h.why = "nothing near";
            if (Length(in.plain) > 0.0f || in.lift != 0.0f) {
                std::memcpy(out.glove, raised, sizeof(raised)), std::memcpy(out.bones, in.bones, sizeof(out.bones));
                out.set = true;  // (by its rays the solid world would move it: its faces say there's nothing)
            }
            return true;
        }
    }
    // ---- Its turn: that of the picture before with the real hand's own in it, then on toward the way out where it is ----
    const auto turnTo = [&](const float* n, float share) {
        if (!(share > 0.0f))
            return Q{};
        const float into[3] = {-n[0], -n[1], -n[2]};
        return Share(palmflat::Onto(down, into), share);
    };
    const auto balls = [&]() {  // (as turned)
        float m[12] = {}, all[12];
        palmflat::Rows(h.turned, m);
        solid::Then(m, h.rows, all);
        for (int k = 0; k < kBalls; ++k) {
            float v[3];
            Less(body.ball[k], body.ball[0], v);
            Turn(all, v, w.ball[k]);
        }
    };
    if (begins) {
        h.have = true;
        balls();
        Copy(h.used, h.x);
        // (In something as it begins: on this side of it.)
        if (in.haveShoulder)
            if (const Through_ t = Goes(w, in.shoulder, h.used); t.ends >= 0) {
                float d[3];
                Less(h.used, in.shoulder, d);
                const float l = Length(d);
                Add(in.shoulder, d, std::fmax(t.into - 0.03f / std::fmax(l, 0.03f), 0.0f), h.x);
            }
        Slide(w, h.x, h.used, 1.0f, 2.0f, 40);
        Copy(h.x, h.g);
    } else {
        balls();
    }
    // What it's on goes along, and what it's measured against with it.
    float carried = 0.0f;
    if (h.touches && h.thing >= 0 && h.moves) {
        float least = FLT_MAX, v[3] = {};
        for (int k = 0; k < w.count; ++k)
            if (w.tri[k].thing == h.thing)
                if (const float a = solid::Apart(w.tri[k].mid, h.x) - w.tri[k].round; a < least)
                    least = a, Copy(w.tri[k].v, v);
        if (least < 0.3f) {
            Add(h.x, v, dt, h.x), Add(h.g, v, dt, h.g), Add(h.as, v, dt, h.as), Add(h.at, v, dt, h.at), Add(h.body, v, dt, h.body), Add(h.hand, v, dt, h.hand);
            Add(h.fetch.seen, v, dt, h.fetch.seen), Add(h.fetch.x, v, dt, h.fetch.x);
            for (Fetch::Place& p : h.fetch.by)
                if (!p.his)
                    Add(p.at, v, dt, p.at);
            for (int i = 0; i < 3; ++i)
                h.gloveWas[i * 4 + 3] += v[i] * dt;
            carried = Length(v) * dt;
        }
    }
    // What comes against it faster than a ball is thick: before that again.
    for (int k = 0; k < w.count; ++k) {
        Tri& t = w.tri[k];
        if (Dot(t.v, t.v) < 0.01f)
            continue;
        if (!t.ready)
            Ready(t);
        float a[3];
        Add(h.x, t.v, 1.5f * dt, a);
        const float da = Dot(t.n, a) - t.d, db = Dot(t.n, h.x) - t.d;
        if (da > 0.0f && db <= 0.005f && db > -0.1f && Dot(t.o[0], h.x) < t.e[0] && Dot(t.o[1], h.x) < t.e[1] && Dot(t.o[2], h.x) < t.e[2]) {
            Add(h.x, t.n, 0.012f - db, h.x);
            Copy(h.x, h.g);
        }
    }
    const float moreTurn = kLaidOn * Smooth(0.2f, 0.7f, h.laid);
    const Way way = SoftWay(w, h.x, down, moreTurn);
    Joints was;
    palmflat::ReadJoints(in.bones, was);
    float open[5], openRoot[5], openAll = 0.0f;  // each finger's real one: 1 open, 0 a fist's (palmflat.h's)
    for (int f = 1; f < 5; ++f) {
        const float c = (palmflat::BendOf(was, f) - 45.0f) / 210.0f;
        open[f] = 1.0f - Smooth(palmflat::kCurlFrom, palmflat::kCurlTo, c), openRoot[f] = 1.0f - Smooth(palmflat::kCurlTo, 0.95f, c);
        openAll += 0.25f * open[f];
    }
    open[0] = openRoot[0] = 1.0f - Smooth(35.0f, 70.0f, std::fabs(Degrees(Unit(was.of[0][0] * was.of[0][1] * was.of[0][2])) - 10.0f));
    if (in.thumbLies)
        open[0] = std::fmax(open[0], std::fmin(open[2], std::fmin(open[3], open[4]))), openRoot[0] = std::fmax(openRoot[0], open[0]);
    float reach = 0.0f;  // (how far its foremost finger stands ahead of the palm)
    if (way.facing > 0.0f)
        for (int f = 1; f < 5; ++f) {
            float v[3];
            Less(rig.joint[f][3], body.middle, v);
            Turn(h.rows, v, v);
            reach = std::fmax(reach, -Dot(v, way.n));
        }
    const float nearly = 1.0f - Smooth(0.0f, palmflat::kNear + palmflat::kNearReach * reach, std::fmax(way.near_ - h.held_, 0.0f));  // (held off by its fingers it's no less on it)
    const float facing = way.facing;
    float lay = Smooth(0.30f, 0.75f, openAll) * facing;
    {
        Q target;
        float share = lay * nearly;
        if (share > 0.0f) {
            // (No further than the arm goes with it: palmflat.h's.)
            if (in.haveShoulder) {
                const auto brought = [&](float s) {
                    float m[12] = {}, hand[12], c[3];
                    palmflat::Rows(turnTo(way.n, s), m);
                    solid::Then(m, h.rows, hand);
                    Turn(hand, body.ball[0], c);
                    for (int i = 0; i < 3; ++i)
                        hand[i * 4 + 3] = h.x[i] - c[i];
                    return palmflat::detail::Brought(hand, in.shoulder);
                };
                const float most = brought(0.0f) + palmflat::kBrought;
                if (brought(share) > most) {
                    float low = 0.0f, high = share;
                    for (int i = 0; i < 5; ++i) {
                        const float mid = 0.5f * (low + high);
                        (brought(mid) <= most ? low : high) = mid;
                    }
                    share = low;
                }
            }
            target = turnTo(way.n, share);
        }
        // What it was off its aim, taken along with the real hand's own turn; then less of it.
        const Q before = h.share > 0.0f ? turnTo(h.way, h.share) : Q{};
        const Q now = begins ? target : Unit(h.turned * Back(h.target) * before);
        const Q off = now * Back(target);
        const float a = Degrees(off), most = (h.touches ? kTurnOn : kTurnFree) * rate;
        const float step = std::fmin(std::fmax(a * (1.0f - std::exp(-dt / kTurnEase)), 0.25f * rate), most);
        h.turned = a <= step ? target : Unit(Share(off, 1.0f - step / a) * target);
        h.target = target, h.share = share;
        Copy(way.n, h.way);
        if ((h.comes == 1 && !h.fetch.open) || (h.hook.step && h.hook.all)) {  // (round something it goes as it is)
            float back[12] = {};
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    back[i * 4 + j] = h.gloveWas[i * 4] * h.rows[j * 4] + h.gloveWas[i * 4 + 1] * h.rows[j * 4 + 1] + h.gloveWas[i * 4 + 2] * h.rows[j * 4 + 2];
            h.turned = palmflat::FromRows(back), h.target = Q{}, h.share = 0.0f;
        }
        h.laid += (lay * nearly - h.laid) * (1.0f - std::exp(-dt / 0.05f));
    }
    balls();

    // ---- Where it should be: on from where that was, along what's there, to the nearest place; round an edge where that's clearly nearer ----
    float on = std::fmin(kWith * went, went + kPastIt * dt) + kOwn * dt + 1.2f * carried;
    float free_ = on + (std::fmin(kFree * dt + went, std::fmax(kFreeMost * dt, 2.4f * went)) - on) * Smooth(0.0f, kGoes, h.openFor);  // (off something it starts from the speed it had on it)
    const bool together = solid::Apart(h.x, h.g) < 1e-5f;
    Went goal = Slide(w, h.g, h.used, 1.0f, 2.0f, 24);
    const auto depthAt = [&](const float* g, const float* to) {  // (how far past the surface there the real palm is)
        float v[3];
        Less(to, g, v);
        const float l = Unit(v);
        return l > 1e-6f ? l - Stands(w, v) : -1.0f;
    };
    float deep = goal.touches ? depthAt(h.g, h.used) : 0.0f;
    if (goal.touches && deep > kNearer && !h.comes) {
        const float most = deep - std::fmax(kNearer, kNearerBy * deep);
        int best = -1;
        float least = most, place[3] = {}, out_[3] = {};
        for (int k = 0; k < w.count; ++k) {
            Tri& t = w.tri[k];
            const float high = Dot(t.n, h.used) - t.d;
            if (std::fabs(high) >= least || solid::Apart(t.mid, h.used) - t.round >= least)
                continue;
            if (!t.ready)
                Ready(t);
            float past = 0.0f;
            for (int e = 0; e < 3; ++e)
                past = std::fmax(past, Dot(t.o[e], h.used) - t.e[e]);
            if (past >= least)
                continue;
            nearfaces::Face f;
            std::memcpy(f.p, t.p, sizeof(f.p));
            float at[3];
            const float d = nearfaces::Closest(f, h.used, at);
            if (d >= least)
                continue;
            bool again = false;
            for (const Core::Tried& x : h.tried)
                again = again || (x.set && Dot(x.n, t.n) > 0.99f && std::fabs(x.d - t.d) < 0.004f && solid::Apart(x.at, h.used) < kAgain);
            if (again)
                continue;
            float n[3], g[3];
            Copy(t.n, n);
            const float back[3] = {-n[0], -n[1], -n[2]};
            Add(at, n, Stands(w, back) + 0.001f, g);
            if (solid::Apart(g, h.g) > kRoundMost)
                continue;
            least = d, best = k;
            Copy(g, place), Copy(n, out_);
        }
        if (best >= 0) {
            ++h.tries;
            float g[3];
            Copy(h.g, g);
            const Went a = Slide(w, g, place, kRoundMost, kRoundMost, 30);
            const Went b = Slide(w, g, h.used, 0.10f, 0.10f, 12);
            const float there = b.touches ? depthAt(g, h.used) : b.arrived ? 0.0f : FLT_MAX;
            if (a.way + b.way <= kRoundMost + 0.02f && there <= most) {
                Copy(g, h.g);
                goal = b, deep = std::fmax(there, 0.0f);
                h.goes = true;
                ++h.rounds;
            } else {
                Core::Tried& t = h.tried[h.nextTried];
                h.nextTried = (h.nextTried + 1) % 6;
                Copy(out_, t.n), Copy(h.used, t.at);
                t.d = w.tri[best].d, t.set = true;
            }
        }
    }
    h.deep = std::fmax(deep, 0.0f);

    // ---- Behind something: nothing between his shoulder and the real hand, and the drawn one held on another side of it ----
    const bool there = goal.arrived || !goal.touches;
    // (How far he has gone on without it since it was last with him: his shoulder's way, less how much of that the drawn hand has come along.)
    if (in.haveShoulder) {
        if (begins || solid::Apart(h.x, h.used) < kWithHim)
            Copy(in.shoulder, h.body), Copy(h.x, h.hand), h.fetch.caught = 0;
        float gone[3], came[3];
        Less(in.shoulder, h.body, gone), Less(h.x, h.hand, came);
        const float l = Unit(gone);
        h.left_ = l - std::fmax(Dot(came, gone), 0.0f);
    } else {
        h.left_ = 0.0f;
    }
    const bool walked = h.left_ > kWalked;
    bool straight = false;
    if (there)  // (at the real hand again without a turn back: what it's off that goes, whatever way the real one moves)
        free_ = std::fmin(free_, std::fmax(solid::Apart(h.x, h.g) - std::fmax(h.apart * std::exp(-dt / kCatch) - 0.0012f * rate, 0.0f), 0.0f));
    if (in.haveShoulder && (!there || h.comes == 1 || solid::Apart(h.x, h.used) > kFarBy)) {  // (or its palm's way is free, and its skin holds it far off)
        // (Where the real one itself is in nothing: else it's only pressed on what's there.)
        Contacts c;
        PickNear(w, h.used, 0.075f);
        Gather(w, h.used, 0.0f, c);
        bool open_ = true;
        for (int i = 0; i < c.count; ++i)
            open_ = open_ && c.of[i].gap > -0.002f;
        const Through_ t = open_ ? Goes(w, in.shoulder, h.used) : Through_{};
        const bool clear = open_ && t.met == 0 && t.in == 0 && !(in.seen[0].have && in.seen[0].hit && solid::Apart(in.seen[0].point, in.shoulder) < solid::Apart(real, in.shoulder) - 0.03f);
        h.clear = clear ? h.clear + dt : 0.0f;
        // (His shoulder as he last sees the drawn one: that way it's open.)
        Fetch& o = h.fetch;
        if (!h.comes && solid::Apart(in.shoulder, o.asked) > 0.01f) {
            Copy(in.shoulder, o.asked);
            if (const Through_ s = Goes(w, h.x, in.shoulder); s.met == 0 && s.in == 0)
                Copy(in.shoulder, o.seen), o.haveSeen = true;
        }
        // (And nothing between the drawn one and that either, that one only pressed on something: straight there.)
        straight = h.clear > kClearFor && !h.comes && solid::Apart(h.g, h.used) < 0.02f && Goes(w, h.x, h.g).met == 0;
        // He has walked on, and it's left behind: fetched by the shortest way all of it can go; there's none, looked for from so many places: there at once.
        o.have = (walked || h.comes == 1) && ToHave(w, in.shoulder, h.used, clear, o.to);
        const float off = o.have ? solid::Apart(h.x, o.to) : 0.0f;
        const bool left_ = o.have && !h.comes && off > kFarBy && solid::Apart(o.to, h.used) < kLeftAt * solid::Apart(h.x, h.used);
        h.nearer = !left_ || off < h.nearest - 0.004f ? 0.0f : h.nearer + dt;
        if (h.nearer == 0.0f)
            h.nearest = off;
        if (h.nearer < kLeftBy) {
            o.looks = false;
        } else {
            if (!o.looks)
                Tries(w, o, h.x, in.shoulder);
            o.looks = true;
            float wrist[3];
            Turn(h.gloveWas, rig.along[2], wrist);
            for (float& v : wrist)
                v = -v;
            Whole(w, h.gloveWas, h.tableWas, h.x, kMoreRoom);
            if (!clear)
                Comes(w, in.shoulder, o.to);
            if (const int found = Looks(w, o, h.x, in.shoulder, wrist, static_cast<int>(std::ceil(3.0f * rate))); found > 0) {
                h.comes = 1, o.looks = o.open = false, o.next = 0;
                h.stuck = h.comesFor = 0.0f;
                Copy(h.x, h.comesWas);
                ++h.cameRound;
            } else if (found < 0) {
                o.looks = false, h.nearer = 0.5f * kLeftBy;
                if (++o.caught > kCaughtMost || off > kTooFar) {
                    if (clear) {
                        h.anew = true;
                    } else {
                        Copy(o.to, h.x), Copy(o.to, h.g);
                        h.haveAs = h.goes = false;
                    }
                    o.caught = 0;
                }
            }
        }
    } else {
        h.clear = h.nearer = 0.0f;
    }

    // ---- A finger on each face of an edge holds it there whichever way it goes: back off it, then on along the face that's more its way ----
    {
        const Held *a = nullptr, *b = nullptr;
        for (const Held& x : h.by_skin) {
            if (x.ago > kHeldFor)
                continue;
            for (const Held* y = &x + 1; y < h.by_skin + 4 && !a; ++y)
                if (y->ago <= kHeldFor && Dot(x.n, y->n) < 0.9f && Dot(x.n, y->mid) < x.d && Dot(y->n, x.mid) < y->d)
                    a = &x, b = y;
        }
        for (Held& x : h.by_skin)
            x.ago += x.ago < 1.0f ? dt : 0.0f;
        Hook& o = h.hook;
        float v[3];
        Less(h.g, h.x, v);
        bool hooked = false;
        if (a && !o.step && !h.comes && Length(v) > 0.008f) {
            if (o.hooked == 0.0f)
                o.could = 0.0f, Copy(h.x, o.at);
            else if (o.hooked > kHookedFor) {
                float on_[3];
                Less(h.x, o.at, on_);
                hooked = Dot(on_, v) < kHooked * o.could * Length(v) && went > 0.0003f * rate;
                o.hooked = 0.0f, o.could = 0.0f, Copy(h.x, o.at);
            }
            o.hooked += dt, o.could += on;
        } else {
            o.hooked = 0.0f;
        }
        if (hooked) {
            const Held *to = Dot(a->n, v) > Dot(b->n, v) ? a : b, *other = to == a ? b : a;
            float way_[3];
            Add(v, to->n, -Dot(v, to->n), way_);
            const float along_ = Unit(way_);
            float goesOn = 0.0f, thick = 0.0f;  // (how far the face beside it goes on, and the one it's held against back from that)
            for (int i = 0; i < 3; ++i)
                goesOn = std::fmax(goesOn, Dot(to->p[i], way_) - Dot(h.x, way_)), thick = std::fmax(thick, to->d - Dot(other->p[i], to->n));
            // (Straight at it, it stands there; round something thin the balls have it; and where that hasn't brought it on, not again.)
            const bool again = Dot(to->n, o.wasN) > 0.985f && solid::Apart(h.x, o.was) < kBackMost;
            if (along_ > std::fmax(0.004f, -Dot(v, to->n)) && goesOn > kOnBeside && thick > kOnBeside && !again)
                o.step = 1, o.all = false, o.gone = 0.0f, Copy(to->n, o.n), Copy(way_, o.way), Copy(h.x, o.was), Copy(o.n, o.wasN);
        } else if (o.step && (h.comes || (o.all && walked) || Dot(v, o.way) < (o.all ? 0.004f : 0.0f) || (o.all ? !goal.touches || o.gone > o.most : o.gone > (o.step == 1 ? kBackMost : 2.0f * kPast)))) {
            o.step = 0;
        }
        // Or it hangs: its palm has a way on and the rest of it hasn't, a finger over the edge or its heel. All of it goes then, off what it lies on by so much as lets its skin by, and on.
        if (o.step && o.all) {  // (all of it by the edge: on as ever)
            SkinOff(w, h.gloveWas);
            const Offs a = OffBy(w, h.x, o.n, o.way, std::fmin(Dot(v, o.way), kOffMost), kRollsBy);
            if (!(a.by > 0.0002f) && a.near_ < 0.004f)
                o.step = 0, h.lands = true;
        }
        if (h.hangs && !walked && !h.comes && goal.touches && h.haveAs && !o.step && Length(v) > kHangs && went > 0.0003f * rate) {
            float way_[3];
            Add(v, goal.push, -Dot(v, goal.push), way_);
            if (const float along_ = Unit(way_); along_ > kHangsAlong) {
                SkinOff(w, h.gloveWas);
                const Offs a = OffBy(w, h.x, goal.push, way_, along_);
                float then[3];
                Add(h.x, way_, along_, then), Add(then, goal.push, a.there, then);
                const float gains = solid::Apart(h.x, h.used) - solid::Apart(then, h.used);
                if (a.by > 0.0005f && a.by < kOffMost && gains > kGainsBy + kOffBy * a.by && !(Dot(goal.push, o.wasN) > 0.985f && solid::Apart(h.x, o.was) < 0.02f))
                    o.step = 1, o.all = true, o.most = 2.0f * (a.by + along_) + 0.05f, o.gone = 0.0f, Copy(goal.push, o.n), Copy(way_, o.way), Copy(h.x, o.was), Copy(o.n, o.wasN);
            }
        }
    }

    // (By the edge it goes on to its place, whatever he does: it isn't left lying half on it.)
    h.lands = h.lands && !h.comes && !h.hook.step && goal.touches && solid::Apart(h.x, h.g) > kLanded;
    if (h.lands)
        on = std::fmax(on, kLands * dt);

    // ---- There, along the surface ----
    float before[3];
    Copy(h.x, before);
    Went x;
    if (h.comes) {
        float to[3];
        Copy(h.used, to);
        if (h.comes == 1) {
            Fetch& o = h.fetch;
            const auto place = [&](int k, float* at) {
                Copy(k < o.places ? o.by[k].at : o.to, at);
                if (k < o.places && o.by[k].his)
                    Add(at, o.to, 1.0f, at);
            };
            float at[3], last[3], left = 0.0f;
            Copy(h.x, last);
            for (int k = o.next; k <= o.places; ++k)
                place(k, at), left += solid::Apart(last, at), Copy(at, last);
            h.comesFor += dt;
            free_ = (went + std::fmin(std::fmax(kComes, left / kComesWithin), std::fmax(left / kComesEnds, 0.20f)) * dt) * Smooth(-0.02f, kComesSoft, h.comesFor);
            h.stuck = h.comesFor > kComesSoft && solid::Apart(h.x, h.comesWas) < 0.25f * free_ ? h.stuck + dt : 0.0f;  // (held by its skin as well)
            Copy(h.x, h.comesWas);
            if (!o.open || h.clear == 0.0f)
                Whole(w, h.gloveWas, h.tableWas, h.x, 0.0f);
            if (h.clear == 0.0f)
                Comes(w, in.shoulder, o.to);
            float on_[4][3];
            int count = 0;
            for (const Held& a : h.by_skin)
                if (a.ago <= 1.5f * dt)
                    Copy(a.n, on_[count++]);
            place(o.next, at);
            x = Slide(w, h.x, at, free_, free_, 24, on_[0], o.open ? nullptr : &w.all, count);
            while (o.next < o.places && solid::Apart(h.x, at) < kWayBy)
                place(++o.next, at);
            const bool there_ = solid::Apart(h.x, o.to) < 0.004f || (o.open && x.touches && solid::Apart(h.x, o.to) < kPalmWide);  // (on what's there it goes on as ever)
            o.open = !x.touches && (o.open || (o.next == o.places && Goes(w, h.x, o.to).met == 0 && Narrow(w, h.x, o.to) == 0));
            if (there_)
                Copy(in.shoulder, h.body), Copy(h.x, h.hand), o.caught = 0;
            if (there_ || !o.have)
                h.comes = 0, h.goes = false;
            else if (h.stuck > kComesStuck || h.comesFor > kComesFor) {  // (another way, from where it is; then there at once)
                h.comes = 0, h.goes = false;
                h.nearer = kLeftBy, h.nearest = solid::Apart(h.x, o.to);
                h.anew = ++o.caught > kCaughtMost && h.clear > 0.0f;
            }
        } else {
            // (The real one in something: to where he'd come upon that.)
            if (const Through_ t = Goes(w, in.shoulder, h.used); t.ends >= 0) {
                float d[3];
                Less(h.used, in.shoulder, d);
                const float l = Length(d);
                Add(in.shoulder, d, std::fmax(t.into - 0.03f / std::fmax(l, 0.03f), 0.0f), to);
            }
            float d[3];
            Less(to, h.x, d);
            const float l = Length(d);
            Add(h.x, d, l > free_ ? free_ / l : 1.0f, h.x);
            if (l <= free_)
                h.comes = 0, h.goes = false;
        }
        if (!h.comes) {
            Copy(h.x, h.g);
            goal = Slide(w, h.g, h.used, 1.0f, 2.0f, 24);
        }
        h.why = "comes round on his own side";
    } else if (together && !h.goes && goal.way <= (goal.touches ? on : free_)) {
        Copy(h.g, h.x);
        x = goal;
        h.stuck = 0.0f;
    } else {
        const float left = solid::Apart(h.x, h.g);
        if (h.hook.step && h.hook.all) {  // (as it is, its skin in touch: off by as much as the next bit of its way takes, that bit, and back onto what it goes along)
            Hook& o = h.hook;
            const float bit = std::fmin(std::fmax(on, kLands * dt), std::fmin(std::fmax(kBack * dt, kRolls * rate * solid::Apart(h.x, h.g)), kRollsMost * dt)) / kRollBits;
            SkinOff(w, h.gloveWas);
            for (int i = 0; i < kRollBits; ++i) {
                float v[3];
                Less(h.g, h.x, v);
                const float ahead = std::fmin(bit, Dot(v, o.way));
                if (ahead < 1e-4f)
                    break;
                const Offs a = OffBy(w, h.x, o.n, o.way, ahead);
                if (a.by > 0.0002f) {
                    Add(h.x, o.n, std::fmin(a.by, bit), h.x);
                    continue;
                }
                Add(h.x, o.way, ahead, h.x);
                Add(h.x, o.n, a.there > 0.0f ? std::fmin(a.there, bit) : -std::fmin(std::fmin(a.near_, bit), std::fmax(-Dot(v, o.n), 0.0f)), h.x);
            }
            x.touches = true, x.tri = -1, x.arrived = false;
            Copy(h.push, x.push);
            o.gone += solid::Apart(h.x, before);
        } else if (h.hook.step == 1) {
            float to[3];
            Add(h.x, h.hook.n, std::fmin(on, kBack * dt), to);
            x = Slide(w, h.x, to, on, on, 8);
            h.hook.gone += solid::Apart(h.x, before);
            x.touches = true, x.tri = -1, x.arrived = false;
            Copy(h.push, x.push);
        } else {
            x = Slide(w, h.x, h.g, on, there || straight ? free_ : std::fmax(on, 1.0f * dt), 24, h.hook.step ? h.hook.n : nullptr);
            float on_[3];
            Less(h.x, before, on_);
            h.hook.gone += std::fmax(Dot(on_, h.hook.way), 0.08f * dt);
        }
        if (solid::Apart(h.x, h.g) < 2e-4f) {
            Copy(h.g, h.x);
            h.goes = false, h.stuck = 0.0f;
            x.touches = x.touches || goal.touches;
            if (goal.touches)
                Copy(goal.push, x.push), x.tri = goal.tri;
        } else {
            if (goal.touches && !x.touches && solid::Apart(h.x, before) > 0.0f && !x.arrived)
                x.touches = h.touches;
            h.stuck = left > 0.004f && left > h.left - 0.1f * on ? h.stuck + dt : std::fmax(h.stuck - dt, 0.0f);
            if (h.stuck > kStuckFor) {  // (it can't get there, by its balls or by its fingers: where it is, then)
                for (Core::Tried& t : h.tried)
                    if (t.set)
                        Copy(h.used, t.at);
                Copy(h.x, h.g);
                goal = Slide(w, h.g, h.used, 1.0f, 2.0f, 24);
                h.goes = false, h.stuck = 0.0f;
            }
        }
    }
    // (Round something it keeps to it: pressed on it as it goes, where the straight way would leave it.)
    if (h.touches && !h.comes && !h.hook.step && (h.goes || (goal.touches && solid::Apart(h.x, h.g) > 2e-4f))) {
        Contacts c;
        PickNear(w, h.x, 0.075f + kKeeps);
        Gather(w, h.x, kKeeps, c);
        float to[3], n[3], most = 0.5f * on, least = kKeeps;
        Copy(h.push, n);
        for (int i = 0; i < c.count; ++i)
            if (c.of[i].gap < least)
                least = c.of[i].gap, most = on, Copy(c.of[i].n, n);
        // (Never back from where it goes.)
        float v[3];
        Less(h.g, h.x, v);
        if (Unit(v) > 1e-4f)
            Add(n, v, -std::fmax(Dot(n, v), 0.0f), n);
        Add(h.x, n, -std::fmin(least + 0.002f, 0.02f), to);
        const Went a = least > 0.001f ? Slide(w, h.x, to, most, most, 6) : x;
        if (a.touches)
            x.touches = true, x.tri = a.tri, Copy(a.push, x.push);
        else
            x.touches = h.touches, x.tri = -1, Copy(h.push, x.push);
    }
    if (!h.comes)
        h.why = !x.touches ? "in the open" : h.goes ? "goes round an edge" : "holds";
    // No further off than an arm is long.
    if (in.haveShoulder && !h.comes) {
        float d[3];
        Less(h.x, in.shoulder, d);
        const float l = Length(d), most = std::fmax(kArm, solid::Apart(h.used, in.shoulder));
        if (l > most) {
            float to[3];
            Add(in.shoulder, d, most / l, to);
            const float pull = std::fmin(l - most, went + kPastIt * dt) + 0.002f;
            const Went a = Slide(w, h.x, to, pull, pull, 6);
            h.farFor = solid::Apart(h.x, in.shoulder) > most + kFarBy ? h.farFor + dt : 0.0f;
            if (h.farFor > kFarFor) {  // (what it's behind has him go on without it: from far off it's there at once, not through all that's between)
                if (solid::Apart(h.x, h.used) > kAtOnce)
                    h.anew = true;
                else
                    h.comes = 3;
                h.farFor = 0.0f;
            }
            Copy(h.x, h.g);
        } else {
            h.farFor = 0.0f;
        }
    }
    h.touches = x.touches;
    h.openFor = x.touches ? 0.0f : h.openFor + dt;
    if (x.touches && x.tri >= 0) {
        const nearfaces::Face& f = near_.face[x.tri];
        h.thing = f.thing, h.material = f.material, h.what = f.what;
        h.moves = Dot(f.v, f.v) > 1e-6f;
        Copy(x.push, h.push);
    } else if (!x.touches) {
        h.thing = -1, h.moves = false;
    }

    // ---- The hand there: its palm's skin on it, its fingers ----
    float glove[12];
    {
        float m[12] = {}, c[3];
        palmflat::Rows(h.turned, m);
        solid::Then(m, h.rows, glove);
        Turn(glove, body.ball[0], c);
        for (int i = 0; i < 3; ++i)
            glove[i * 4 + 3] = h.x[i] - c[i];
    }
    float table[handpose::kBones][12];
    std::memcpy(table, in.bones, sizeof(table));
    Joints pose = was;
    float shift[3] = {}, move[3] = {};  // (what's drawn is off that place by this, the hand's own space and the world's)
    h.deepest = 0.0f;
    ToHand(w, glove, h.x);
    const bool as_ = ((h.comes == 1 && !h.fetch.open) || (h.hook.step && h.hook.all)) && h.haveAs;  // (round something it goes as it is)
    if ((w.locals > 0 || h.comes == 1) && h.comes != 3) {
        const float flat = as_ ? 0.0f : lay * nearly;
        h.haveLaid = h.haveLaid && !as_;
        float into = 0.0f;
        if (h.touches) {
            float v[3];
            Less(h.used, h.x, v);
            into = std::fmax(-Dot(v, way.facing > 0.0f ? way.n : h.push), 0.0f);
        }
        float press = Within(into / palmflat::kPress, 0.0f, 1.0f);
        press *= 2.0f - press;
        for (int b = 0; b < handpose::kBones; ++b)
            w.bones.Put(b, in.bones[b]);
        if (!h.haveSkin)
            Skin_(w, skin, 0, body.count);
        float nHand[3];
        TurnBack(glove, way.n, nHand);
        static constexpr float held[3] = {};

        // Out of what the skin of [from, to) and the fingers' bones are in, no deeper than `most`: before the soft way out where a face looks that way, else out of that face.
        bool solid_drawn = false;
        float leftIn = 0.0f;
        float moved[3];
        const auto move0 = [&](const float* a) { Turn(glove, a, moved); return static_cast<const float*>(moved); };
        const auto heldBy = [&](int by) {
            const Tri& t = w.tri[w.of[by]];
            const float s = t.sheet && Dot(t.n, h.x) < t.d ? -1.0f : 1.0f;
            Held* to = h.by_skin;
            for (Held& a : h.by_skin)
                if (s * Dot(a.n, t.n) > 0.985f) {
                    to = &a;
                    break;
                } else if (a.ago > to->ago) {
                    to = &a;
                }
            for (int i = 0; i < 3; ++i)
                to->n[i] = s * t.n[i];
            Copy(t.mid, to->mid), std::memcpy(to->p, t.p, sizeof(to->p));
            to->d = s * t.d, to->ago = 0.0f;
        };
        const auto outOf = [&](int part, float most, float leave, int turns) {
            float found = 0.0f;
            for (int turn = 0; turn < turns; ++turn) {
                int by = -1, by2 = -1;
                float d = 0.0f;
                if (part < 0) {
                    d = DeepPart(w, 0, 0, body.fold.palms, shift, most, by);
                    for (int f = 0; f < 5; ++f)
                        if (body.fold.first[f] > body.fold.base[f])
                            if (const float e = DeepPart(w, f + 1, body.fold.base[f], body.fold.first[f], shift, std::fmax(most, d), by2); by2 >= 0)
                                d = e, by = by2;
                } else {
                    d = DeepAll(w, shift, most, by, false);
                }
                if (turn == 0)
                    found = d;
                leftIn = by < 0 ? 0.0f : d;
                if (by < 0)
                    break;
                const float* n = w.local[by].n;
                const float s = w.local[by].sheet && Dot(n, body.ball[0]) + Dot(n, shift) < w.local[by].d ? -1.0f : 1.0f;
                const float c = flat > 0.0f ? s * Dot(n, nHand) : 0.0f, by_ = d - leave + 0.00005f;
                if (c > 0.6f)
                    Add(shift, nHand, by_ / c, shift);
                else
                    Add(shift, n, s * by_, shift);
                if (part >= 0 && c <= 0.6f)
                    heldBy(by);
            }
            return found;
        };
        // The palm: let down till its skin touches, or up till it's out.
        if (h.touches && flat > 0.0f && way.near_ < 0.004f) {
            Add(held, nHand, -kLowest * flat, shift);
            const bool met = outOf(-1, kIn, kIn, 10) > 0.0f;
            const float want = met ? std::fmax(Dot(held, nHand) - Dot(shift, nHand), 0.0f) : 0.0f;
            h.low += (want - h.low) * (1.0f - std::exp(-dt / 0.03f));
            if (want > h.low)
                Add(shift, nHand, want - h.low, shift);
            else
                h.low = want;
            if (!met)
                Add(held, nHand, -h.low, shift);
        } else {
            h.low = 0.0f;
            outOf(-1, kIn, kIn, 8);
        }
        const float let[3] = {-nHand[0] * h.low, -nHand[1] * h.low, -nHand[2] * h.low};
        // Its fingers as they lie there.
        if (flat > 0.0f || h.haveLaid) {
            palmflat::Laid now;
            bool hangs[5] = {};
            for (int f = 1; f < 5; ++f)
                hangs[f] = Closes(w, f, shift, press, now.finger[f - 1], h.haveLaid ? h.closed.finger[f - 1] : nullptr, h.nowhere[f], h.picture % 8 == static_cast<unsigned>(f));
            ClosesThumb(w, skin, shift, press, now, h.haveLaid ? &h.closed : nullptr, h.nowhere[0], h.picture % 8 == 0);
            h.closed = now;
            for (int d = 1; d >= -1; d -= 2)  // (a hanging one no further down than its neighbour by more than kEven)
                for (int f = d > 0 ? 2 : 3; f >= 1 && f < 5; f += d)
                    if (hangs[f])
                        now.finger[f - 1][0] = std::fmin(now.finger[f - 1][0], now.finger[f - 1 - d][0] + palmflat::kEven);
            // (And none bent back further than its neighbours by more than kStandsOff: no finger does.)
            const float bent[4] = {now.finger[0][0], now.finger[1][0], now.finger[2][0], now.finger[3][0]};
            for (int f = 0; f < 4; ++f)
                now.finger[f][0] = std::fmax(bent[f], std::fmin(f > 0 ? bent[f - 1] : FLT_MAX, f < 3 ? bent[f + 1] : FLT_MAX) - kStandsOff);
            if (!h.haveLaid) {
                for (int f = 1; f < 5; ++f)
                    for (int i = 0; i < 3; ++i)
                        if (hangs[f])
                            now.finger[f - 1][i] = Within(palmflat::BendAt(was.of[f][i], rig.bend[f]), 0.0f, now.finger[f - 1][i]);
                h.laidAs = now, h.haveLaid = true;
            } else {
                // (Off it at once, onto it eased; down with nothing under it slowly: round an edge there soon is.)
                const float k = 1.0f - std::exp(-dt / 0.035f);
                const auto go = [&](float& a, float to, bool hangs_) { a += to < a ? to - a : std::fmin(to - a < 0.3f ? to - a : (to - a) * k, (hangs_ ? kHangStep : palmflat::kJointStep) * rate); };
                for (int f = 0; f < 4; ++f)
                    for (int i = 0; i < 3; ++i)
                        go(h.laidAs.finger[f][i], now.finger[f][i], hangs[f + 1] || !h.touches);
                go(h.laidAs.thumbOut, now.thumbOut, now.thumbOut >= palmflat::kThumbOutMost - 0.1f);
                go(h.laidAs.thumbDown, now.thumbDown, now.thumbDown >= palmflat::kThumbDownMost - 0.1f);
            }
            if (!(flat > 0.0f) && h.share <= 0.0f && Degrees(h.turned) < 0.5f)
                h.haveLaid = false;
        }
        Joints target;
        if (h.haveLaid)
            palmflat::LaidJoints(h.laidAs, press, target);
        for (int f = 0; f < 5; ++f)
            for (int i = 0; i < 3; ++i) {
                const float share = !h.haveLaid ? 0.0f : i == 0 ? facing * nearly * openRoot[f] : flat * open[f];
                Q part = share > 0.0f ? Unit(palmflat::Between(was.of[f][i], target.of[f][i], share) * Back(was.of[f][i])) : Q{};
                part = palmflat::detail::Limited(h.drawn ? h.joints.of[f][i] : Q{}, part, 2.0f * palmflat::kJointStep * rate);
                h.joints.of[f][i] = part;
                pose.of[f][i] = Degrees(part) > 0.002f ? Unit(part * was.of[f][i]) : was.of[f][i];
            }
        if (as_) {
            pose = h.poseWas;
            for (int f = 0; f < 5; ++f) {
                for (int i = 0; i < 3; ++i)
                    h.joints.of[f][i] = Unit(pose.of[f][i] * Back(was.of[f][i]));
                h.give[f] = palmflat::Give{}, h.giveWay[f] = palmflat::kStays, h.giveShare[f] = 0.0f;
            }
        }
        for (int f = 0; f < 5; ++f)
            PutFinger(w, f, pose.of[f]);
        Skin_(w, skin, 0, body.count);
        // A finger that's only so far on its way there from the real one's bend, and in it so: as far on as it must.
        if (h.haveLaid && flat > 0.0f && flat < 1.0f)
            for (int f = 0; f < 5; ++f) {
                int by;
                const auto in_ = [&] {
                    if (DeepPart(w, f + 1, body.fold.first[f], body.fold.last[f], shift, kInMost, by) > 0.0f)
                        return true;
                    const Work::Reached& r = w.reached[f + 1];
                    return r.count && DeepBone(w, f, r.list, r.count, shift, 0.0f, by) > 0.0f;
                };
                if (!in_())
                    continue;
                float low = 0.0f, high = 1.0f;
                for (int turn = 0; turn < 4; ++turn) {
                    const float s = turn == 0 ? 1.0f : 0.5f * (low + high);
                    for (int i = 0; i < 3; ++i)
                        pose.of[f][i] = palmflat::Between(Unit(h.joints.of[f][i] * was.of[f][i]), target.of[f][i], s);
                    PutFinger(w, f, pose.of[f]);
                    Skin_(w, skin, body.fold.first[f], body.fold.last[f]);
                    const bool still = in_();
                    if (turn == 0 && still)
                        break;
                    (still ? low : high) = s;
                }
                if (high < 1.0f || low > 0.0f) {
                    for (int i = 0; i < 3; ++i)
                        pose.of[f][i] = palmflat::Between(Unit(h.joints.of[f][i] * was.of[f][i]), target.of[f][i], high);
                    PutFinger(w, f, pose.of[f]);
                    Skin_(w, skin, body.fold.first[f], body.fold.last[f]);
                }
                for (int i = 0; i < 3; ++i)
                    h.joints.of[f][i] = Unit(pose.of[f][i] * Back(was.of[f][i]));
            }
        // What they are in all the same: each gives way, and for a part of it the hand is held out.
        const float give = palmflat::kSquash * press * flat, room = (palmflat::kGiveOne + (palmflat::kGiveAll - palmflat::kGiveOne) * Smooth(0.25f, 1.0f, openAll)) * (1.0f - flat) + 0.0005f;
        uint8_t list[5][kHandFaces];
        int count[5];
        float deepest = 0.0f, away[3] = {};
        int awayBy = 0;
        bool pushed[5] = {}, any = false;
        for (int f = 0; f < 5; ++f) {
            float mid[3];
            for (int i = 0; i < 3; ++i)
                mid[i] = 0.5f * (rig.joint[f][0][i] + rig.joint[f][2][i]) + shift[i];
            count[f] = Within_(w, mid, 0.095f, list[f]);
            const float least = (f == 0 ? std::fmax(give, palmflat::kBall * flat) : give) + (h.giveWay[f] != palmflat::kStays ? palmflat::kGiveEnds : palmflat::kGiveStarts);
            int by = -1, by2 = -1;
            float d = DeepSkin(w, body.fold.first[f], body.fold.last[f], list[f], count[f], shift, least, by);
            if (const float e = DeepBone(w, f, list[f], count[f], shift, 0.0f, by2); by2 >= 0 && e > d)
                d = e, by = by2;
            pushed[f] = by >= 0;
            any = any || pushed[f] || !h.give[f].None();
            if (d > deepest) {
                deepest = d, awayBy = by;
                const Local& t = w.local[by];
                const float s = t.sheet && Dot(t.n, body.ball[0]) + Dot(t.n, shift) < t.d ? -1.0f : 1.0f;
                for (int i = 0; i < 3; ++i)
                    away[i] = t.n[i] * s;
            }
        }
        if (any && !as_) {
            if (deepest > 0.0f) {
                Add(shift, away, std::fmax(deepest - room * (1.0f - std::exp(-deepest / room)), 0.0f), shift);
                if (!(flat > 0.0f && Dot(away, nHand) > 0.6f))
                    heldBy(awayBy);
            }
            // (Laid on something a hand is stopped by its fingers as they are: they give only where it has no way out of all it's in.)
            if (flat > 0.5f) {
                outOf(0, kInMost, 0.0009f, 8);
                if (leftIn <= kInMost)
                    for (bool& p : pushed)
                        p = false;
            }
            for (int f = 0; f < 5; ++f) {
                palmflat::Give want;
                if (pushed[f])
                    want = GivesWay(w, skin, f, pose.of[f], open[f], list[f], count[f], shift, f == 0 ? std::fmax(give, palmflat::kBall * flat) : give, h.giveWay[f], h.giveShare[f],
                                    h.picture % 40 == static_cast<unsigned>(f) * 8u);
                else
                    h.giveWay[f] = palmflat::kStays, h.giveShare[f] = 0.0f;
                // (Out of the way at once, back over some tenth of a second.)
                palmflat::Give& g = h.give[f];
                const float k = 1.0f - std::exp(-dt / palmflat::kGiveBack), least = 1.2f * rate;
                const auto go = [&](float& a, float to) {
                    const float d = to - a;
                    a = (std::fabs(to) > std::fabs(a) && a * to >= 0.0f) || std::fabs(d) <= least ? to : a + (d > 0.0f ? std::fmax(d * k, least) : std::fmin(d * k, -least));
                };
                for (int i = 0; i < 3; ++i)
                    go(g.bend[i], want.bend[i]);
                go(g.side, want.side);
                if (!g.None())
                    palmflat::Given(pose.of[f], f, g, pose.of[f]);
                PutFinger(w, f, pose.of[f]);
            }
            Skin_(w, skin, 0, body.count);
        }
        // Whatever a finger has to do, it doesn't jump there: for what's left the hand is held out.
        if (h.haveAs && !as_) {
            bool late = false;
            for (int f = 0; f < 5; ++f) {
                bool off = false;
                for (int i = 0; i < 3; ++i) {
                    const Q part = Unit(pose.of[f][i] * Back(was.of[f][i]));
                    const float most = (f == 0 ? kThumbStep : kFingerStep) * rate;
                    if (Degrees(part * Back(h.parts.of[f][i])) <= most)
                        continue;
                    pose.of[f][i] = Unit(palmflat::detail::Limited(h.parts.of[f][i], part, most) * was.of[f][i]);
                    off = true;
                }
                if (off)
                    PutFinger(w, f, pose.of[f]), late = true;
            }
            if (late)
                Skin_(w, skin, 0, body.count);
        }
        h.haveSkin = true;
        // And all of it, out of what's left, and no further out than that asks for.
        outOf(0, kInMost, 0.0009f, 12), h.deepest = leftIn;
        if (const float l = solid::Apart(shift, let); l > 0.0015f && h.deepest <= kInMost) {
            float full[3];
            Less(shift, let, full);
            float low = 0.0f, high = 1.0f;
            while ((high - low) * l > 0.0006f) {
                const float mid = 0.5f * (low + high);
                Add(let, full, mid, shift);
                bool in = false;
                int by;
                in = DeepAll(w, shift, kInMost, by, true) > 0.0f;
                (in ? low : high) = mid;
            }
            Add(let, full, high, shift);
        }
        // Back the way it came and no nearer for it: pressed against an edge it would waver there.
        if (h.haveAs && h.touches && !h.comes && !h.goes && !h.hook.step) {
            float to[3], d[3];
            Less(shift, let, to);
            Add(h.x, move0(to), 1.0f, to);
            Less(to, before, d);
            const float l = Length(d), was_ = solid::Apart(h.g, before);
            if (const float gains = was_ - solid::Apart(h.g, to); l > 0.0003f && was_ > 0.008f && gains < kGains * l && Dot(d, h.went) < 0.0f) {
                float back[3];
                int by;
                TurnBack(glove, d, back);
                Add(shift, back, std::fmax(gains, 0.0f) / (kGains * l) - 1.0f, back);
                if (!(DeepAll(w, back, kInMost, by, true) > 0.0f))
                    Copy(back, shift), h.deepest = 0.0f;
            }
        }
        // No further in one picture than it goes along something, and never but by places all of it is out of things in: else so far on the way there as it can go, or it stays.
        h.held = false;
        if (h.haveAs && (h.touches || h.on)) {
            // (Measured where its palm is: what its turn adds is in it.)
            const float most = std::fmax(std::fmin(kStepWith * went, went + kPastIt * dt) + kStepOwn * rate + 1.2f * carried, (there && !h.touches) || h.comes ? free_ : (h.hook.step && h.hook.all) || h.lands ? kLands * dt : 0.0f);
            float to[3], middle[3];
            Add(h.x, move0(shift), 1.0f, to);
            const auto stepped = [&](const float* at) {
                float v[3];
                Less(body.middle, body.ball[0], v);
                Turn(glove, v, middle);
                Add(at, middle, 1.0f, middle);
                return solid::Apart(middle, h.at);
            };
            const float full = stepped(to);
            if (full > most + 1e-4f || h.deepest > kInMost + 0.0004f) {
                float whole[12], by[12] = {};
                std::memcpy(whole, glove, sizeof(whole));
                for (int i = 0; i < 3; ++i)
                    for (int j = 0; j < 3; ++j)
                        by[i * 4 + j] = whole[i * 4] * h.gloveWas[j * 4] + whole[i * 4 + 1] * h.gloveWas[j * 4 + 1] + whole[i * 4 + 2] * h.gloveWas[j * 4 + 2];
                const Q turn = palmflat::FromRows(by);
                const Joints all_ = pose;
                // (So far in its place, and so far in its turn and its fingers: these as they were, it still slides on.)
                static constexpr float kTry[6][2] = {{1.0f, 1.0f}, {1.0f, 0.4f}, {1.0f, 0.0f}, {0.0f, 0.4f}, {0.3f, 0.0f}, {0.0f, 0.0f}};
                for (const auto& [far_, s] : kTry) {
                    float m[12] = {}, c[3], at[3], d[3];
                    palmflat::Rows(Share(turn, s), m);
                    solid::Then(m, h.gloveWas, glove);
                    Less(to, h.as, d);
                    Add(h.as, d, far_ * std::fmin(1.0f, most / std::fmax(full, 1e-6f)), at);
                    Turn(glove, body.ball[0], c);
                    for (int i = 0; i < 3; ++i)
                        glove[i * 4 + 3] = at[i] - c[i];
                    ToHand(w, glove, at);

                    TurnBack(glove, way.n, nHand);
                    for (int f = 0; f < 5; ++f) {
                        for (int i = 0; i < 3; ++i)
                            pose.of[f][i] = s >= 1.0f ? all_.of[f][i] : palmflat::Between(h.poseWas.of[f][i], all_.of[f][i], s);
                        PutFinger(w, f, pose.of[f]);
                    }
                    Skin_(w, skin, 0, body.count);
                    shift[0] = shift[1] = shift[2] = 0.0f;
                    outOf(0, kInMost, 0.0009f, far_ + s > 0.0f ? 5 : 12), h.deepest = leftIn;
                    const float* v = move0(shift);
                    Add(at, v, 1.0f, at);

                    if (h.deepest <= kInMost + 0.0002f && stepped(at) <= most + 0.0003f) {
                        Less(at, h.x, move);
                        break;
                    }
                    Less(at, h.x, move);
                    if (far_ + s <= 0.0f)
                        ++h.leaps;
                }
                // (And it's from there that it goes on.)
                h.held = true;
                solid_drawn = true;
            }
        }
        // (Back far enough from the edge it was hooked on to go on beside it?)
        if (h.hook.step == 1 && !h.hook.all) {
            float on_[3];
            int by;
            TurnBack(glove, h.hook.way, on_);
            Add(shift, on_, kPast, on_);
            if (!(DeepAll(w, on_, kInMost + 0.0005f, by, true) > 0.0f))
                h.hook.step = 2, h.hook.gone = 0.0f;
        }
        if (!solid_drawn)
            Turn(glove, shift, move);
        if (solid_drawn) {
            float back[12] = {};
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    back[i * 4 + j] = glove[i * 4] * h.rows[j * 4] + glove[i * 4 + 1] * h.rows[j * 4 + 1] + glove[i * 4 + 2] * h.rows[j * 4 + 2];
            h.turned = palmflat::FromRows(back);
            float c[3];
            Turn(glove, body.ball[0], c);
            for (int i = 0; i < 3; ++i)
                glove[i * 4 + 3] = h.x[i] - c[i];
            for (int f = 0; f < 5; ++f)
                for (int i = 0; i < 3; ++i)
                    h.joints.of[f][i] = Unit(pose.of[f][i] * Back(was.of[f][i]));
        }
        for (int f = 0; f < 5; ++f) {
            bool other = false;
            for (int i = 0; i < 3; ++i)
                h.parts.of[f][i] = Unit(pose.of[f][i] * Back(was.of[f][i])), other = other || Degrees(h.parts.of[f][i]) > 0.002f;
            if (!other)
                continue;
            float made[3][12], own[3][12];
            palmflat::FingerBones(f, pose.of[f], made), palmflat::FingerBones(f, was.of[f], own);
            for (int d = 0; d < 3; ++d) {
                const int b = rig.bone[f][d + 1];
                for (int i = 0; i < 3; ++i)
                    made[d][i * 4 + 3] += in.bones[b][i * 4 + 3] - own[d][i * 4 + 3];
                std::memcpy(table[b], made[d], sizeof(table[b]));
            }
        }
    } else {
        h.haveLaid = h.haveSkin = false;
        h.joints = h.parts = Joints{};
        for (int f = 0; f < 5; ++f)
            h.give[f] = palmflat::Give{}, h.giveWay[f] = palmflat::kStays;
    }
    for (int i = 0; i < 3; ++i)
        glove[i * 4 + 3] += move[i], h.as[i] = h.x[i] + move[i];
    Less(h.as, before, h.went);
    // (What its skin holds it off by is where it is from now on: it goes on from there. What it's let down by isn't.)
    Add(h.as, way.n, h.low, move);
    h.held_ = std::fmax(solid::Apart(move, h.x) > 0.0003f && way.near_ < FLT_MAX ? std::fmax(way.near_, 0.0f) : 0.0f, h.held_ - 0.3f * dt);
    if (const float l = solid::Apart(move, h.x); l > 0.0003f) {
        float d[3];
        Less(move, h.x, d);
        Copy(move, h.x);
        if (!h.touches || h.thing < 0) {
            float least = FLT_MAX;
            for (int j = 0; j < w.picks; ++j) {
                const Tri& t = w.tri[w.pick[j]];
                if (const float c = Dot(t.n, d) / l; c > 0.7f && std::fabs(Dot(t.n, h.as) - t.d) < least)
                    least = std::fabs(Dot(t.n, h.as) - t.d), h.thing = t.thing, h.moves = Dot(t.v, t.v) > 1e-6f, h.material = near_.face[w.pick[j]].material, h.what = near_.face[w.pick[j]].what;
            }
            if (!h.touches)
                Copy(d, h.push), Unit(h.push);
        }
        h.touches = true, h.openFor = 0.0f;
    }
    h.haveAs = true;
    std::memcpy(h.gloveWas, glove, sizeof(glove)), std::memcpy(h.tableWas, table, sizeof(table)), h.poseWas = pose;
    if (!solid::Fine(glove, 12) || !solid::Fine(&table[0][0], handpose::kBones * 12)) {
        h = Core{};
        return false;
    }
    Place(glove, body.middle, h.at);
    h.left = solid::Apart(h.x, h.g), h.apart = solid::Apart(h.x, h.used);
    // (Its palm's place is further on and it comes no nearer to it: it hangs by its skin, till it's there.)
    if (!goal.touches || h.comes || h.left < kHangsEnds) {
        h.hung = 0.0f, h.hangs = false;
    } else {
        const bool nearer = solid::Apart(before, h.g) - h.left > kHungBy * on;
        h.hung = nearer ? std::fmax(h.hung - 2.0f * dt, 0.0f) : h.hung + dt;
        h.hangs = h.hangs || (h.hung > kHungFor && h.left > kHungFrom);
    }

    // ---- What came of it ----
    const float coming = h.way[0] || h.way[1] || h.way[2] ? -Dot(in.velocity, h.way) : 0.0f;
    const bool touching = h.touches || Length(move) > 0.0005f;
    if (!touching && way.near_ > 0.015f + 0.5f * reach)
        h.clearOf = true;
    if (touching && !h.on && h.clearOf && h.offFor > 0.15f && solid::Fine(in.velocity, 3)) {
        out.landed = true, h.clearOf = false;
        out.landSpeed = std::fmax(std::fmax(coming, h.downWas), 0.0f);
    }
    if (touching)
        h.on = true, h.offFor = 0.0f;
    else
        h.on = h.on && way.near_ < 0.015f, h.offFor += h.on ? 0.0f : dt;
    h.downWas = coming;
    float off = 0.0f;
    for (int i = 0; i < 12; ++i)
        off = std::fmax(off, std::fabs(glove[i] - raised[i]));
    for (int b = 0; b < handpose::kBones; ++b)
        for (int i = 0; i < 12; ++i)
            off = std::fmax(off, std::fabs(table[b][i] - in.bones[b][i]));
    h.drawn = off > 2e-5f;
    if (h.drawn || Length(in.plain) > 0.0f || in.lift != 0.0f) {  // (else it's lifted by all of that)
        std::memcpy(out.glove, h.drawn ? glove : raised, sizeof(glove));
        std::memcpy(out.bones, h.drawn ? table : in.bones, sizeof(table));
        out.set = true;
    }
    return true;
}
// Where it lies, as palmflat.h's Frame leaves that in `in` for those who ask what it touches (src/loosepushrun.h); nothing moved off its place there.
inline void LiesOn(const State& s, palmflat::HandIn& in) {
    const Core& h = s.c;
    in.ride = palmslide::Out{};
    in.slid[0] = in.slid[1] = in.slid[2] = 0.0f;
    float raised[12];
    std::memcpy(raised, in.glove, sizeof(raised));
    raised[7] += in.lift;
    Place(raised, in.skin->centre, in.palm);
    if (!h.have || !h.touches || h.thing < 0)
        return;
    float least = 0.12f;
    for (int k = 0; k < s.w.count; ++k) {
        const Tri& t = s.w.tri[k];
        if (t.thing != h.thing || solid::Apart(t.mid, h.at) - t.round >= least)
            continue;
        nearfaces::Face f;
        std::memcpy(f.p, t.p, sizeof(f.p));
        float at[3];
        const float d = nearfaces::Closest(f, h.at, at);
        if (d >= least)
            continue;
        least = d;
        detail::Copy(at, in.ride.p), detail::Copy(t.n, in.ride.n);
        in.ride.have = true;
    }
    if (!in.ride.have)
        return;
    in.ride.what = h.what, in.ride.material = h.material, in.ride.blocked = h.deep > 0.0f;
    detail::Copy(h.at, in.ride.centre);
}
// For the log, once a second: on what, how deep the real hand is, how far and how much turned it's drawn from that, why.
inline void Say(const State& s, char* text, size_t size) {
    const Core& h = s.c;
    if (!size)
        return;
    *text = 0;
    if (!h.have)
        return;
    std::snprintf(text, size, "%s: material %d, its way out (%.2f %.2f %.2f), the real palm %.1f cm in, drawn %.1f cm and %.0f degrees off it, laid %.2f; %d faces%s, %d times round an edge, %d times come round", h.why,
                  h.material, static_cast<double>(h.way[0]), static_cast<double>(h.way[1]), static_cast<double>(h.way[2]), static_cast<double>(h.deep * 100.0f), static_cast<double>(solid::Apart(h.x, h.real) * 100.0f),
                  static_cast<double>(Degrees(h.turned)), static_cast<double>(h.laid), h.faces, h.whole ? "" : " (not all there are)", h.rounds, h.cameRound);
}

}  // namespace glidewhole
