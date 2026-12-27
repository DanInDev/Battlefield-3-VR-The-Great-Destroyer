#include "cabinrules.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "cabinhands.h"

// The slide in one picture (metres of the eyes' way, cabin z; the glass at 0.077, its handles at 0.153, the seat at 0.580):
//
//   0.132  the full view: the eyes 5.5 cm before the glass, which fills the whole field; the hands on its handles are beside the cheekbones
//   ...    over 1 to 0, follow 1 to 0, flat 0 to 1: each by the eyes' distance from the glass, so a slide held still is a picture held still
//   0.580  the seat: the arms stretched out to the handles
//
// Room and cabin are never turned against each other. A place in the cabin is the room's plus `shift` (the slide, a recentring) plus `give` (the steel at his
// head): the head's own move is always one to one, whatever else goes on.

namespace cabinrules {
namespace {

using cabin::Hold;
using cabin::Pose;
using cabin::Q4;
using cabin::V3;
namespace place = cabinplaces;
using cabinspace::Space;

constexpr float kDeg = 3.14159265f / 180.0f;
constexpr float kNever = 1.0e6f;

// ------------------------------------------------------------------ the numbers ------------------------------------------------------------------

constexpr float kLongestStep = 0.1f;   // seconds: a hitch counts no longer
constexpr float kBroken = 0.3f;        // seconds broken numbers go on as they last were; then 0

// The grips, as everywhere in the mod (grasp.h), but by the clock, not by frames.
constexpr float kClose = 0.6f, kOpen = 0.35f, kOpenFor = 0.025f;
constexpr float kFreshFor = 0.5f;      // a grip closed this long before the hand is there still takes hold (a fist made on the way)
constexpr float kTogether = 0.55f;     // both closed within this of each other: about at once
constexpr float kTriggerOpen = 0.15f;
// A controller out of the headset's sight (its own cameras don't see one right beside it): its grip and its hold stay as they were this long.
constexpr float kGripUnseen = 0.4f, kHoldUnseen = 1.0f, kHandUnseen = 0.25f;
// More than this in one frame is the tracking's leap (found again somewhere else), not the hand's: it moves nobody.
constexpr float kLeapSpeed = 5.0f, kLeap = 0.02f;

// Beside the face, in the head's own axes: to the side, above and below the eyes, behind and before them. People hold controllers differently.
constexpr float kFaceIn = 0.08f, kFaceOut = 0.24f, kFaceUp = 0.10f, kFaceDown = 0.16f, kFaceBehind = 0.16f, kFaceBefore = 0.14f;
constexpr float kFaceStay = 0.06f;     // so much further off it is still there while the other hand comes

// The slide.
constexpr float kAtGlass = 0.055f;     // the eyes from the glass in the full view
constexpr float kFullEye = place::kUpper.middle.z + kAtGlass;
constexpr float kHandRate = 40.0f, kHandRateMore = 160.0f, kHandRateMost = 200.0f;  // 1/s: how fast the cabin is after the hands: held still their trembling
                                       // stays out of it, and for each metre a second they go it is that much closer behind them
constexpr float kGlideRate = 17.0f, kGlideWay = 0.45f;  // 1/s: a glide is over in about a third of a second; from further off (leant far back) no faster
constexpr float kBeyond = 0.04f, kBeyondHands = 0.06f;  // the seat's soft end: so far beyond at the most, and so far the hands count beyond it
constexpr float kGoing = 0.15f;        // m/s: let go at more, it goes on that way
constexpr float kCommit = 0.08f;       // m from an end: let go there, it goes back to it (the arms already drawn back as the grips open)
constexpr float kPulling = 0.10f;      // m/s: "still pulling", for the last third by itself
constexpr float kPaceOver = 0.10f;     // seconds that pace is taken over (hands that tremble don't pull)
constexpr float kTurnBack = 0.025f;    // m the hands go back: they have turned, and that stops it
constexpr float kPlay = 0.006f;        // m of the slide's trembling that moves nothing sideways
constexpr float kSideways = 1.2f;      // sideways at the most this much of the slide's own way
constexpr float kLedFor = 1.5f;        // seconds of In::glide's way
constexpr float kEndRate = 14.0f, kWaitsMost = 0.8f;  // 1/s: at the end of the way in over to the glass; seconds that may take

// The picture by the eyes' distance from the glass. (So much of the sight that all of its signs are on the glass: from its cross they reach 0.39 up and down,
// the compass and the rounds, and 0.61 to both sides, the angle and the speed.)
constexpr float kShownUp = 0.46f, kShownRight = kShownUp * place::kUpper.right / place::kUpper.up;  // (a circle stays a circle)
constexpr float kFlatFrom = 0.060f, kFlatTo = place::kUpper.up / kShownUp;     // (there the window shows as much by itself: the least to be seen of the change)
constexpr float kOverFrom = 0.057f, kOverTo = 0.102f;
constexpr float kFollowFrom = 0.102f, kFollowTo = 0.300f;
constexpr float kFollowTurn = 120.0f * kDeg;  // radians a second of his head's turn that may be taken away or given back

// The head against the steel.
constexpr float kHeadBall = 0.10f, kHeadLeast = 0.030f, kGlassFree = 0.012f;
constexpr float kGiveBack = 2.5f;      // 1/s: the cabin coming back, starting and ending softly: after a lean of 60 cm into the wall about two seconds

// Taking hold.
constexpr float kReach = 0.12f, kReachPair = 0.20f, kReachGliding = 0.30f;  // from a handle's bar: one hand; both about at once; both in a glide
constexpr float kTorn = 0.35f, kTornAside = 0.30f;                          // so far from it a closed hand has let go all the same
constexpr float kToyReach = 0.09f, kToySurely = 0.045f, kToyRather = 0.04f;  // from the toy's middle line
constexpr float kMindFor = 1.0f, kMindMoved = 0.08f, kMindReach = 0.16f;    // the toy taken for the handle: put back

// Hands: on their sticks unless they have clearly gone to do something.
constexpr float kBusy = 0.15f, kBusyOff = 0.19f;                            // beside the toy or the handle
constexpr float kGoneFrom = 0.25f, kGoneBack = 0.18f;                       // from where it rests in his lap
constexpr float kLeftRest = 0.07f, kLeftRestBack = 0.04f;                   // (one that rests beside the toy or the handle isn't busy with it till it moves)
constexpr float kLapDeep = 0.38f;                                           // so far under the eyes a hand lies in his lap or on the chair's arm
constexpr float kLap = 0.28f, kLapAhead = 0.32f, kLapAside = 0.30f;         // ... and higher up only close to him, while he doesn't look there
constexpr float kQuietPace = 0.15f, kQuietFor = 0.12f, kQuietHigh = 0.5f;
constexpr float kStillPace = 0.07f, kStillFor = 2.0f;
constexpr float kAtStick = 0.10f, kAtStickPace = 0.6f;
constexpr float kLooking = 25.0f * kDeg;
constexpr float kHandBall = 0.040f, kStuckFor = 0.5f;
// Seconds for a change of hold: the longest from 0.4 m on, or from a turn of so many radians; and over a metre (from far out of reach) by a speed, m/s.
constexpr float kChangeLeast = 0.12f, kChangeMost = 0.18f, kChangeWay = 0.40f, kChangeTurn = 2.0f, kChangeFast = 6.0f;
constexpr float kFingers = 0.07f;      // seconds the fingers open, and again to close

// The sticks.
constexpr float kLeanTime = 0.050f, kLeanHand = 0.030f;
constexpr float kLever = 0.12f;        // m under the hand it turns about, by motion (the tank's own stick is 7 cm: too lively for a hand in the air)
constexpr float kDead = 3.0f * kDeg, kWhole = 20.0f * kDeg;
constexpr float kTankRest = 0.12f;     // tankseat.h's kRest: under it the tank takes a stick for let go

// The toy: a dinosaur on a round foot, measured in the player's own game files' mesh (metres, its own axes: the foot's middle at the origin, the nose at -z).
constexpr float kFoot = 0.0466f, kFootEdge = 0.0445f, kFootEdgeUp = 0.0107f;
constexpr V3 kToyMiddle = {0.0f, 0.032f, 0.0f};                      // about its weight's middle
constexpr V3 kToyLow = {0.0f, 0.020f, 0.0f}, kToyHigh = {0.0f, 0.090f, -0.020f};  // its middle line, foot to head
constexpr V3 kToyEnds[] = {{0.0f, 0.0770f, 0.0710f},   {0.0113f, 0.1060f, -0.0385f}, {-0.0113f, 0.1060f, -0.0385f}, {0.0f, 0.0908f, -0.0706f},
                           {0.0f, 0.1007f, -0.0647f},  {0.0193f, 0.0435f, -0.0515f}, {-0.0193f, 0.0435f, -0.0515f}};  // tail, crown, nose, brow, claws
struct ToyBall {
    V3 at;
    float radius;
};
// What fills it, for the edges and bolts that come in between those ends: its middle (always in free air), chest, back, head, tail and legs; the foot's own
// are laid out in rings (ToyShape).
constexpr ToyBall kToyBalls[] = {{kToyMiddle, 0.028f},              {{0.0f, 0.071f, -0.003f}, 0.014f}, {{0.0f, 0.066f, -0.022f}, 0.012f}, {{0.0f, 0.085f, -0.030f}, 0.010f},
                                 {{0.0f, 0.095f, -0.043f}, 0.008f}, {{0.0f, 0.090f, -0.058f}, 0.007f}, {{0.0f, 0.068f, 0.012f}, 0.010f},  {{0.0f, 0.070f, 0.030f}, 0.007f},
                                 {{0.0f, 0.073f, 0.048f}, 0.005f},  {{0.012f, 0.058f, 0.0f}, 0.008f},  {{-0.012f, 0.058f, 0.0f}, 0.008f}, {{0.012f, 0.067f, 0.002f}, 0.008f},
                                 {{-0.012f, 0.067f, 0.002f}, 0.008f}};
constexpr float kFootBall = 0.008f, kFootRings[] = {0.0f, 0.019f, 0.037f};
constexpr V3 kToyTurns = {1.0f / 1.5e-3f, 1.0f / 1.0e-3f, 1.0f / 1.1e-3f};  // how easily it turns about its axes: 1 / (metres squared)
constexpr float kToyAll = 0.092f;      // nothing of it is further from its middle
constexpr float kToyStep = 1.0f / 240.0f;
constexpr float kFall = 9.8f, kBounce = 0.30f, kBounceFrom = 0.35f, kRub = 0.45f;
constexpr float kToySkin = 0.003f, kToyPlay = 0.0003f;
constexpr float kToyFast = 7.0f, kToySpin = 25.0f;   // no faster than this out of a hand
constexpr float kToySleeps = 0.025f, kToySleepsSpin = 0.30f, kToySleepsFor = 0.20f, kToyWedgedFor = 0.6f, kToyNowhere = 0.5f, kToyLongest = 8.0f;
constexpr float kToyHeld = 0.032f;     // in the hand a ball of that size about its middle stays out of the steel (it can stand on it)
constexpr float kToyFurthest = 0.75f, kToyLowest = 1.35f, kToyBackAfter = 2.5f, kToyBackAnyway = 6.0f, kToyLooking = 24.0f * kDeg;

// ------------------------------------------------------------------ sums ------------------------------------------------------------------

V3 operator+(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(const V3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
V3& operator+=(V3& a, const V3& b) { return a = a + b; }
float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Long(const V3& a) { return std::sqrt(Dot(a, a)); }
float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
// 0 to 1 with rest at both ends.
float Smooth(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
float Between(float v, float from, float to) { return Smooth((v - from) / (to - from)); }

Q4 Mul(const Q4& a, const Q4& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Q4 Back(const Q4& q) { return {-q.x, -q.y, -q.z, q.w}; }
Q4 Unit(const Q4& q) {
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l > 1e-6f ? Q4{q.x / l, q.y / l, q.z / l, q.w / l} : Q4{};
}
V3 Turn(const Q4& q, const V3& v) {
    const V3 u{q.x, q.y, q.z}, t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}
// A turn about an axis, its length the angle; and back, the short way round.
Q4 Turned(const V3& by) {
    const float angle = Long(by);
    if (angle < 1e-7f)
        return Unit(Q4{0.5f * by.x, 0.5f * by.y, 0.5f * by.z, 1.0f});
    const float k = std::sin(0.5f * angle) / angle;
    return {by.x * k, by.y * k, by.z * k, std::cos(0.5f * angle)};
}
V3 TurnOf(Q4 q) {
    if (q.w < 0.0f)
        q = {-q.x, -q.y, -q.z, -q.w};
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z);
    const float k = l < 1e-6f ? 2.0f : 2.0f * std::atan2(l, q.w) / l;
    return {q.x * k, q.y * k, q.z * k};
}
Pose Then(const Pose& outer, const Pose& inner) { return {Unit(Mul(outer.q, inner.q)), outer.p + Turn(outer.q, inner.p)}; }
Pose Back(const Pose& a) { return {Back(a.q), Turn(Back(a.q), a.p) * -1.0f}; }
Pose Mix(const Pose& a, const Pose& b, float t) {
    return {Unit(Mul(Turned(TurnOf(Mul(b.q, Back(a.q))) * t), a.q)), a.p + (b.p - a.p) * t};
}
bool Finite(const V3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
// A pose that can be one: numbers, a turn, and a place in a room.
bool Whole(const Pose& a) {
    const float n = a.q.x * a.q.x + a.q.y * a.q.y + a.q.z * a.q.z + a.q.w * a.q.w;
    return Finite(a.p) && std::isfinite(n) && n > 0.25f && n < 4.0f && Long(a.p) < 100.0f;
}
float YawOf(const Q4& q) { return std::atan2(2.0f * (q.w * q.y + q.x * q.z), 1.0f - 2.0f * (q.x * q.x + q.y * q.y)); }

// A weight on a spring that never swings over, moved by exactly dt however long that is.
void Spring(float& x, float& v, float to, float rate, float dt) {
    const float off = x - to, lead = (v + rate * off) * dt, fall = std::exp(-rate * dt);
    x = to + (off + lead) * fall;
    v = (v - rate * lead) * fall;
}

void Add(Trail& t, double when, const Pose& at) {
    if (t.count && !(when > t.when[t.last])) {
        t.at[t.last] = at;
        return;
    }
    t.last = (t.last + 1) % Trail::kMost;
    t.when[t.last] = when, t.at[t.last] = at;
    t.count = std::min(t.count + 1, Trail::kMost);
}
// How fast it went over its last `over` seconds: a straight line laid through the places, which evens their trembling out. None with too little to go by.
V3 Speed(const Trail& t, float over, V3* spin = nullptr) {
    if (spin)
        *spin = {};
    if (t.count < 2)
        return {};
    const double now = t.when[t.last];
    int n = 0, first = t.last;
    float mean = 0.0f;
    V3 middle;
    for (int i = 0; i < t.count; ++i) {
        const int k = (t.last - i + Trail::kMost) % Trail::kMost;
        const float ago = static_cast<float>(now - t.when[k]);
        if (ago > over && n >= 2)
            break;
        mean -= ago, middle += t.at[k].p, first = k, ++n;
    }
    mean /= n, middle = middle * (1.0f / n);
    float below = 0.0f;
    V3 above;
    for (int i = 0; i < n; ++i) {
        const int k = (t.last - i + Trail::kMost) % Trail::kMost;
        const float at = static_cast<float>(t.when[k] - now) - mean;
        below += at * at, above += (t.at[k].p - middle) * at;
    }
    const float long_ = static_cast<float>(now - t.when[first]);
    if (spin && long_ > 1e-4f)
        *spin = TurnOf(Mul(t.at[t.last].q, Back(t.at[first].q))) * (1.0f / long_);
    return below > 1e-9f ? above * (1.0f / below) : V3{};
}

void Say(State& s, const char* line) {
    for (const char*& at : s.say)
        if (!at) {
            at = line;
            return;
        }
}
void Tap(Out& out, int side, float strength, float seconds) {
    if (strength > out.buzz[side].strength)
        out.buzz[side] = {strength, seconds};
}

// ------------------------------------------------------------------ places ------------------------------------------------------------------

// Where a palm goes on what it holds. (The fitted numbers, or as long as there are none the thing's own middle, the hand upright.)
bool Empty(const Pose& a) { return a.p.x == 0.0f && a.p.y == 0.0f && a.p.z == 0.0f; }
Pose OnStick(int side) {
    const Pose fit = cabinhands::OnStick(static_cast<cabin::Side>(side));
    return Empty(fit) ? Pose{{}, place::kStickGrip[side] - place::kStickFoot[side]} : fit;
}
Pose OnMonitor(int side) {
    const Pose fit = cabinhands::OnMonitor(static_cast<cabin::Side>(side));
    return {fit.q, place::kUpper.middle + (Empty(fit) ? place::kHandle[side].middle - place::kUpper.middle : fit.p)};
}
Pose ToyInHand(int side) {
    const Pose fit = cabinhands::ToyInHand(static_cast<cabin::Side>(side));
    return Empty(fit) ? Pose{{}, {0.0f, -0.050f, 0.0f}} : fit;
}

float ToLine(const V3& at, const V3& a, const V3& b) {
    const V3 way = b - a;
    return Long(at - (a + way * Clamp(Dot(at - a, way) / Dot(way, way), 0.0f, 1.0f)));
}
float ToHandle(const V3& at, int side) {
    const place::Handle& h = place::kHandle[side];
    return ToLine(at, h.middle - V3{0.0f, h.up, 0.0f}, h.middle + V3{0.0f, h.up, 0.0f});
}
float ToToy(const State& s, const V3& at) {
    return s.toy.is == Toy::Is::kAway ? kNever : ToLine(at, s.toy.at.p + Turn(s.toy.at.q, kToyLow), s.toy.at.p + Turn(s.toy.at.q, kToyHigh));
}
float ToGlass(const V3& at) {
    const V3 off = at - place::kUpper.middle;
    const float x = std::max(std::fabs(off.x) - place::kUpper.right, 0.0f), y = std::max(std::fabs(off.y) - place::kUpper.up, 0.0f);
    return std::sqrt(x * x + y * y + off.z * off.z);
}
// The eyes right at the glass, for a head there in the room.
V3 AtGlass(const V3& head) { return V3{place::kUpper.middle.x, place::kUpper.middle.y, kFullEye} - head; }
V3 ToRoom(const State& s) { return s.shift + s.give; }

bool Beside(const State& s, int side, float more) {
    const Palm& p = s.palm[side];
    if (!p.known || p.unseen > 2.0f)
        return false;
    if (!p.seen)
        more += 0.15f;  // (beside the headset its cameras lose it: the last place known of it is a little way off)
    const V3 at = Turn(Back(s.head.q), p.room.p - s.head.p);
    const float aside = side == cabin::kLeft ? -at.x : at.x;
    return aside > std::max(kFaceIn - more, 0.03f) && aside < kFaceOut + more && at.y < kFaceUp + more && at.y > -kFaceDown - more && at.z < kFaceBehind + more &&
           at.z > -kFaceBefore - more;
}
// way: from the eyes, in the room or in the cabin (they are never turned against each other).
bool LooksAlong(const State& s, const V3& way, float within) {
    const float l = Long(way);
    return l < 1e-3f || Dot(Turn(s.head.q, {0.0f, 0.0f, -1.0f}), way) > std::cos(within) * l;
}
bool LooksAt(const State& s, const V3& at, float within) { return LooksAlong(s, at - s.eye, within); }
// In his lap: how long it has to be quiet there to have been laid down. Less than 0: it isn't there.
float InLap(const State& s, const Palm& p) {
    const V3 at = p.room.p - s.head.p;
    if (at.y < -kLapDeep)
        return kQuietFor;
    return at.y < -kLap && -at.z < kLapAhead && std::fabs(at.x) < kLapAside && !LooksAlong(s, at, kLooking) ? kQuietHigh : -1.0f;
}

// ------------------------------------------------------------------ what comes in ------------------------------------------------------------------

// The room was recentred: what is kept in it goes over with the head, which hasn't really moved. In the seat the head is at the seat's own place again.
void TakeInRecentring(State& s, const Pose& head) {
    const float yaw = YawOf(head.q) - YawOf(s.head.q);
    const Q4 turn = Turned({0.0f, yaw, 0.0f});
    const auto over = [&](const Pose& a) { return Pose{Unit(Mul(turn, a.q)), head.p + Turn(turn, a.p - s.head.p)}; };
    for (Palm& p : s.palm) {
        p.room = over(p.room), p.steersFrom = over(p.steersFrom), p.rest = over({{}, p.rest}).p;
        p.trail = Trail{};
        p.ball.known = false;
    }
    const V3 was = s.shift;
    if (s.show == Show::kSeat || s.resting) {
        s.shift = place::kSeatEye - head.p;
        s.give = s.giving = s.lent = {};
        s.eye = place::kSeatEye;
        s.seat = s.shift.z;
        s.speed = 0.0f;
    } else {
        s.shift = s.head.p + s.shift - head.p;
        s.seat += s.shift.z - was.z;
    }
    s.pulled += s.shift.z - was.z;
    s.steered += s.shift.z - was.z;
    s.ledFrom += s.shift.z - was.z;
}

void ReadHand(State& s, Palm& p, const Controller& c, float dt) {
    p.seenBefore = p.seen;
    p.seen = c.tracked && Whole(c.grip);
    const bool whole = std::isfinite(c.squeeze) && std::isfinite(c.trigger) && std::isfinite(c.stickX) && std::isfinite(c.stickY);
    p.broken = whole ? 0.0f : p.broken + dt;
    const auto number = [&](float v, float least, float was) { return std::isfinite(v) ? Clamp(v, least, 1.0f) : p.broken > kBroken ? 0.0f : was; };
    p.trigger = number(c.trigger, 0.0f, p.trigger);
    p.stickX = number(c.stickX, -1.0f, p.stickX), p.stickY = number(c.stickY, -1.0f, p.stickY);
    p.thumb = c.thumb;
    // (Out of sight its grip may read 0 though it is closed: as it was for a while. One that closes there closes.)
    const float squeeze = number(c.squeeze, 0.0f, p.squeeze);
    if (p.seen || squeeze > p.squeeze || p.unseen > kGripUnseen)
        p.squeeze = squeeze;

    p.moved = {};
    if (p.seen) {
        const Pose now{Unit(c.grip.q), c.grip.p};
        if (p.known && p.seenBefore)
            if (const V3 by = now.p - p.room.p; Long(by) <= kLeapSpeed * dt + kLeap)
                p.moved = by;
        p.room = now;
        p.known = true;
        p.unseen = 0.0f;
        if (dt >= kLongestStep)
            p.trail = Trail{};  // (a hitch: how long it really took isn't known)
        Add(p.trail, s.clock, now);
    } else {
        p.unseen = std::min(p.unseen + dt, kNever);
        if (p.unseen > 0.1f)
            p.trail = Trail{};
    }
    p.pace = Long(Speed(p.trail, 0.2f));
    p.still = p.seen && p.pace < kStillPace ? p.still + dt : 0.0f;
    p.quiet = p.seen && p.pace < kQuietPace ? p.quiet + dt : 0.0f;

    if (!p.closed) {
        if (p.squeeze >= kClose) {
            p.closed = true;
            p.held = p.slack = 0.0f;
            p.fresh = p.read;
            p.beside = p.used = false;
        }
    } else {
        p.held += dt;
        p.slack = p.squeeze < kOpen ? p.slack + dt : 0.0f;
        if (p.slack >= kOpenFor)
            p.closed = p.fresh = p.beside = p.used = false;
        else if (p.held > kFreshFor)
            p.fresh = false;
    }
    p.read = true;
}

void Read(State& s, const In& in, float dt) {
    s.roomMoved |= in.recentred;
    if (Whole(in.head)) {
        const Pose head{Unit(in.head.q), in.head.p};
        if (s.roomMoved && s.headKnown)
            TakeInRecentring(s, head);
        s.roomMoved = false;
        s.head = head;
        s.headKnown = true;
    }
    for (int side = 0; side < 2; ++side)
        ReadHand(s, s.palm[side], in.hand[side], dt);
}

// ------------------------------------------------------------------ holds ------------------------------------------------------------------

float ChangeTakes(float way, float turn) {
    return std::max(kChangeLeast + (kChangeMost - kChangeLeast) * Clamp(std::max(way / kChangeWay, turn / kChangeTurn), 0.0f, 1.0f), way / kChangeFast);
}
void Change(Palm& p, Hold hold) {
    if (p.hold == hold)
        return;
    p.hold = hold;
    p.from = p.shown;
    p.way = 0.0f;
    p.steers = false;
    if (hold == Hold::kOpen)
        p.ball.known = false, p.stuck = 0.0f;
}

void ToyHome(State& s) {
    s.toy = Toy{};
}

// What the steel at his head has moved the cabin (he leans into the wall) becomes the slide's own as it begins, and is taken out along its way: else he would
// come in beside the glass, or not at all. What is left of it in the seat comes back there as it always does.
void Lend(State& s) {
    s.shift += s.give;
    s.lent.x += s.give.x, s.lent.y += s.give.y;  // (ahead and back the slide goes by itself)
    s.give = s.giving = {};
    s.steered = s.shift.z;
}
void GiveBack(State& s) {
    s.shift = s.shift - s.lent;
    s.give += s.lent;
    s.lent = {};
}
// Both hands have the monitor: from here on the slide goes with them.
void Catch(State& s) {
    Lend(s);
    s.held = true;
    s.led = 0;
    s.home = 0;
    const float full = AtGlass(s.head.p).z, back = s.shift.z - full;
    s.rim = std::max(std::max(s.seat, s.shift.z), full);
    s.pulled = s.turned = s.furthest = s.shift.z;
    s.going = back < s.rim - s.shift.z ? 1 : -1;
    s.pace = s.tug = 0.0f;
    s.been = back > 0.03f;
    s.fromFace = false;
}
void LetSlide(State& s) {
    if (!s.held)
        return;
    const float full = AtGlass(s.head.p).z, ahead = s.seat - s.shift.z, back = s.shift.z - full;
    s.held = false;
    s.to = s.home ? s.home : s.ends ? -1 : ahead < kCommit ? 1 : back < kCommit ? -1 : std::fabs(s.speed) > kGoing ? (s.speed > 0.0f ? 1 : -1) : ahead < back ? 1 : -1;
    s.home = 0;
    if (s.to > 0)
        GiveBack(s);
    if (ahead >= kCommit && back >= kCommit)
        Say(s, s.to > 0 ? "Cabin: the monitor let go on the way: on to the seat" : "Cabin: the monitor let go on the way: on to the full view");
}

void TakeHandle(State& s, int side, const V3& real, Out& out) {
    Palm& p = s.palm[side];
    Change(p, Hold::kMonitor);
    p.offset = real - place::kHandle[side].middle;
    p.fresh = false;
    p.used = p.triggerWaits = true;
    Tap(out, side, 0.5f, 0.035f);
}
void LetHandle(State& s, int side) {
    LetSlide(s);
    Change(s.palm[side], Hold::kOpen);
    s.palm[side].fresh = false;
}

void TakeToy(State& s, int side, Out& out) {
    Palm& p = s.palm[side];
    Toy& t = s.toy;
    const bool over = t.is == Toy::Is::kHeld;
    if (over)
        Change(s.palm[t.by], Hold::kOpen);
    else
        t.before = t.at, t.was = t.is;
    Change(p, Hold::kToy);
    p.ball.known = false;
    p.fresh = false;
    p.used = p.triggerWaits = true;
    t.is = Toy::Is::kHeld;
    t.by = side;
    t.taken = Then(Back(p.shown), t.at);
    t.lasts = ChangeTakes(0.0f, Long(TurnOf(Mul(ToyInHand(side).q, Back(t.taken.q)))));
    t.held = 0.0f;
    t.trail = Trail{};
    t.ball.known = false;
    t.lost = 0.0f;
    Tap(out, side, 0.5f, 0.035f);
    Say(s, over ? (side == cabin::kLeft ? "Cabin: the toy over into the left hand" : "Cabin: the toy over into the right hand")
                : (side == cabin::kLeft ? "Cabin: the toy in the left hand" : "Cabin: the toy in the right hand"));
}
// Let go: it falls and flies with the hand's own speed. No steel known: back on its plate.
void LetToy(State& s, const Space* space) {
    Toy& t = s.toy;
    const int side = t.by;
    if (space) {
        t.is = Toy::Is::kLoose;
        t.speed = Speed(t.trail, 0.07f, &t.spin);
        if (const float l = Long(t.speed); l > kToyFast)
            t.speed = t.speed * (kToyFast / l);
        if (const float l = Long(t.spin); l > kToySpin)
            t.spin = t.spin * (kToySpin / l);
        t.still = t.loose = t.lost = t.marked = 0.0f;
        t.mark = t.at;
        t.hidden = false;
        Say(s, "Cabin: the toy let go");
    } else {
        ToyHome(s);
        Say(s, "Cabin: the toy let go: on its plate");
    }
    Change(s.palm[side], Hold::kOpen);
}

// The hands' grips on the monitor and the toy, taken and let go. real: where the palms really are, cabin space.
void Holds(State& s, const In& in, const Space* space, const V3 (&real)[2], Out& out) {
    for (int side = 0; side < 2; ++side) {
        Palm& p = s.palm[side];
        const bool gone = !p.closed || p.unseen > kHoldUnseen;
        if (p.hold == Hold::kMonitor) {
            const V3 off = real[side] - place::kHandle[side].middle - p.offset;
            // (Both hands have it: only what it has gone aside counts, the way ahead and back is the slide's own.)
            const bool torn = p.seen && (s.held ? std::sqrt(off.x * off.x + off.y * off.y) > kTornAside : ToHandle(real[side], side) > kTorn);
            if (gone || torn)
                LetHandle(s, side);
        } else if (p.hold == Hold::kToy && gone) {
            LetToy(s, space);
        }
    }

    float handle[2], toy[2];
    bool can[2];
    for (int side = 0; side < 2; ++side) {
        const Palm& p = s.palm[side];
        handle[side] = p.known ? ToHandle(real[side], side) : kNever;
        toy[side] = p.known ? ToToy(s, real[side]) : kNever;
        can[side] = p.closed && p.fresh && p.unseen < kHandUnseen && (p.hold == Hold::kStick || p.hold == Hold::kOpen);
    }
    const bool gliding = s.show == Show::kSliding;
    const bool pair = can[0] && can[1] && std::fabs(s.palm[0].held - s.palm[1].held) <= kTogether && handle[0] <= kReachPair && handle[1] <= kReachPair;
    for (int side = 0; side < 2; ++side) {
        Palm& p = s.palm[side];
        Palm& other = s.palm[1 - side];
        if (!can[side])
            continue;
        const bool canHandle = handle[side] <= (gliding ? kReachGliding : pair ? kReachPair : kReach), canToy = toy[side] <= kToyReach;
        // The nearer of the two. With the other hand on its handle it's the monitor he wants, unless he is surely at the toy; with it open beside its handle, rather.
        const bool rather = pair || other.hold == Hold::kMonitor ? toy[side] > kToySurely : handle[side] < toy[side] + (handle[1 - side] <= kReach ? kToyRather : 0.0f);
        if (canHandle && (!canToy || rather)) {
            // (The toy stands beside the left handle. Taken instead of it a moment ago, and now the other hand has the monitor: it goes back, the hand to the handle.)
            Toy& t = s.toy;
            if (t.is == Toy::Is::kHeld && t.by == 1 - side && t.held < kMindFor && (t.was == Toy::Is::kHome || t.was == Toy::Is::kLying) &&
                Long(t.at.p - t.before.p) < kMindMoved && handle[1 - side] <= kMindReach) {
                const Toy::Is was = t.was;
                const Pose before = t.before;
                t = Toy{};
                t.is = was, t.at = before;
                TakeHandle(s, 1 - side, real[1 - side], out);
            }
            TakeHandle(s, side, real[side], out);
            if (other.hold == Hold::kMonitor) {
                Say(s, s.show == Show::kSeat ? "Cabin: both hands on the monitor" : "Cabin: the monitor caught again on the way");
                Catch(s);
            }
        } else if (canToy) {
            TakeToy(s, side, out);
        } else if (in.motion && s.show == Show::kSeat && p.hold == Hold::kStick) {
            p.steers = true;
            p.steersFrom = p.room;
            p.fresh = false;
            p.used = true;
        }
    }
}

// A hand that holds nothing: on its stick, unless its real place has clearly gone to do something. Never a hand in the air by default.
void Idle(State& s, int side, const V3& real, float dt) {
    Palm& p = s.palm[side];
    if (p.hold != Hold::kStick && p.hold != Hold::kOpen) {
        p.busy = true;
        return;
    }
    if (!p.known || p.unseen > kHandUnseen) {
        Change(p, Hold::kStick);
        p.busy = false;
        return;
    }
    if (!p.seen || p.steers)
        return;
    // How far it is from where it lies in his lap. Down and back to the body count half: an arm dropped beside the chair reaches for nothing.
    V3 off = p.room.p - p.rest;
    off.y *= off.y < 0.0f ? 0.5f : 1.0f, off.z *= off.z > 0.0f ? 0.5f : 1.0f;
    const float away = p.rests ? Long(off) : kNever;
    const float within = p.busy ? kBusyOff : kBusy;
    p.busy = away > (p.busy ? kLeftRestBack : kLeftRest) && (ToHandle(real, side) < within || ToToy(s, real) < within);
    const float lies = InLap(s, p);
    const bool lap = lies >= 0.0f;
    // (Still for long, somewhere else than in the lap, he isn't looking at it and it touches nothing: elbows on a desk.)
    const bool forgotten = p.still > kStillFor && !LooksAt(s, real, kLooking) && Long(p.ball.at - real) < 0.004f;
    const auto rests = [&] { p.rest = p.room.p, p.rests = true; };
    if (p.hold == Hold::kStick) {
        if (!p.rests && lap)
            rests();
        else if (p.busy || away > kGoneFrom)
            Change(p, Hold::kOpen);
        else if (lap && p.pace < kStillPace)
            p.rest += (p.room.p - p.rest) * (1.0f - std::exp(-dt / 0.8f));  // (laps shift: slowly after it)
    } else {
        const V3 stick = Then(StickFrame(side, p.lean), OnStick(side)).p;
        if (!p.busy && away < kGoneBack) {
            Change(p, Hold::kStick);
        } else if (forgotten || (!p.busy && ((lap && p.quiet >= lies) || (Long(real - stick) < kAtStick && p.pace < kAtStickPace)))) {
            rests();
            p.busy = false;
            Change(p, Hold::kStick);
        }
    }
}

// ------------------------------------------------------------------ the slide ------------------------------------------------------------------

void Arrive(State& s, Out& out) {
    if (!s.seated) {
        s.seated = true;
        Tap(out, 0, 0.35f, 0.03f), Tap(out, 1, 0.35f, 0.03f);
        Say(s, "Cabin: in the seat");
    }
    GiveBack(s);
    s.show = Show::kSeat;
}

// The full view, exactly as without the cabin. What the hands had is let go; their grips do nothing more till they open.
void GoFull(State& s, bool say, Out& out) {
    s.show = Show::kFull;
    s.held = s.been = s.seated = false;
    s.home = s.to = s.led = 0;
    s.speed = 0.0f;
    s.follow = 1.0f;
    s.give = s.giving = s.lent = s.aside = {};
    s.waits = 0.0f, s.ends = false;
    if (s.toy.is != Toy::Is::kLying)
        ToyHome(s);
    for (Palm& p : s.palm) {
        p.hold = p.fingers = Hold::kStick;
        p.closing = p.way = 1.0f;
        p.drawn = p.steers = p.busy = p.fresh = p.beside = false;
        p.lean[0] = p.lean[1] = 0.0f;
        p.ball.known = false;
    }
    if (say) {
        Tap(out, 0, 0.35f, 0.03f), Tap(out, 1, 0.35f, 0.03f);
        Say(s, "Cabin: the full view");
    }
}

// Out of the full view: the eyes are right at the glass, that is where they were all along.
void GoOut(State& s) {
    s.show = Show::kSliding;
    s.shift = AtGlass(s.head.p);
    s.give = s.giving = s.lent = {};
    s.eye = s.head.p + s.shift;
    s.seat = place::kSeatEye.z - s.head.p.z;
    s.pulled = s.steered = s.shift.z;
    s.speed = 0.0f;
    s.follow = 1.0f;
    s.been = s.seated = false;
    s.home = 0;
    s.to = -1;
}

// The hands' way since the last frame, ahead less than 0: the mean of those that are seen.
float HandsWay(const State& s) {
    float way = 0.0f;
    int n = 0;
    for (const Palm& p : s.palm) {
        if (!p.seen || !p.seenBefore)
            continue;
        // Arms let down into the lap with the grips still closed come nearer to him too, but mostly go down: they move nobody. (Weighed alike both ways, and only
        // in a hand that clearly goes somewhere: else its trembling would make the cabin creep.)
        const V3 speed = Speed(p.trail, 0.12f);
        const float fast = Long(speed);
        const float along = Between(std::fabs(speed.z), 0.50f * fast, 0.70f * fast + 1e-4f);
        way += p.moved.z * (1.0f + (along - 1.0f) * Between(fast, 0.12f, 0.25f)), ++n;
    }
    return n ? way / n : 0.0f;
}

void Slide(State& s, float dt, Out& out) {
    const V3 from = s.shift;
    const float full = AtGlass(s.head.p).z, whole = s.rim - full;
    if (s.show == Show::kSeat && !s.held && !s.led && s.to >= 0 && s.shift.z == s.seat)
        return;
    if (s.led) {
        const float before = s.shift.z;
        s.ledFor += dt;
        s.shift.z = s.ledFrom + ((s.led == 1 ? s.seat : full) - s.ledFrom) * Smooth(s.ledFor / kLedFor);
        s.speed = dt > 0.0f ? (s.shift.z - before) / dt : s.speed;
        if (s.ledFor >= kLedFor)
            s.to = s.led == 1 ? 1 : -1, s.led = 0, s.speed = 0.0f;
    } else {
        float to = s.to > 0 ? s.seat : full, rate = kGlideRate;
        if (s.held) {
            const float was = s.pulled, nearer = HandsWay(s);
            s.pulled = std::min(std::max(s.pulled - nearer, full), s.rim + kBeyondHands);
            s.tug = std::max(s.tug + nearer, 0.0f);
            s.been |= !s.fromFace && s.tug > kTurnBack;  // (he had leant to the glass by himself: a tug at the handles, and he is in)
            if (dt > 0.0f)
                s.pace += ((s.pulled - was) / dt - s.pace) * (1.0f - std::exp(-dt / kPaceOver));
            // Which way the hands go, and since where.
            if ((s.pulled - s.furthest) * s.going >= 0.0f)
                s.furthest = s.pulled;
            else if ((s.furthest - s.pulled) * s.going > kTurnBack)
                s.turned = s.furthest, s.furthest = s.pulled, s.going = -s.going;
            const float ahead = s.seat - s.shift.z, back = s.shift.z - full, pace = s.pace * s.going;
            if (!s.home) {
                // The last third by itself, if he is still pulling, and the last bit however slowly he does; and once the hands are at his face he is home, however
                // short the arms or the hold made the way (one that began at the face knows its way back).
                if ((s.furthest - s.turned) * s.going < kTurnBack) {
                } else if (s.going < 0) {
                    const bool face = !s.fromFace && back < 0.6f * whole && pace > 0.5f * kPulling && Beside(s, 0, 0.03f) && Beside(s, 1, 0.03f);
                    if (s.been && ((back < whole / 3.0f && pace > kPulling) || back < kTurnBack || face))
                        s.home = -1;
                } else if (ahead < whole / 3.0f && ahead > 0.01f && pace > kPulling) {
                    s.home = 1;
                }
            } else if (s.home != s.going || (s.home > 0 && std::fabs(ahead) < 0.002f)) {
                s.home = 0;  // (he has turned back, or is in the seat: one to one again from here. The way in ends with the full view)
                s.pulled = s.turned = s.furthest = s.shift.z;
            }
            if (s.home) {
                to = s.home > 0 ? s.seat : full;
            } else {
                const float beyond = s.pulled - s.rim;
                to = beyond > 0.0f ? s.rim + kBeyond * (1.0f - std::exp(-beyond / kBeyond)) : s.pulled;
                // (He took hold with his eyes past the glass, leant in beside it: softly back before it, not at the hands' pace.)
                rate = s.shift.z < full - 0.005f ? kGlideRate : std::min(kHandRate + kHandRateMore * std::fabs(s.speed), kHandRateMost);
            }
        }
        if (!s.held || s.home) {  // (never over the end)
            const float off = s.shift.z - to;
            s.speed = off > 0.0f ? std::max(s.speed, -rate * off) : off < 0.0f ? std::min(s.speed, -rate * off) : 0.0f;
        }
        if (rate == kGlideRate)
            rate *= std::min(kGlideWay / std::max(std::fabs(s.shift.z - to), 1e-3f), 1.0f);
        Spring(s.shift.z, s.speed, to, rate, dt);
        if (!s.held && std::fabs(s.shift.z - to) < 2.0e-5f)
            s.shift.z = to, s.speed = 0.0f;
    }

    // Sideways and up: to the seat's own place on the way out, to the glass' middle on the way in, by the share of the way that is done.
    if (const float to = Clamp(s.steered, s.shift.z - kPlay, s.shift.z + kPlay); to != s.steered) {
        const float way = std::fabs(to - s.steered), sign = to > s.steered ? 1.0f : -1.0f;
        const float left = ((sign > 0.0f ? s.seat - kPlay : full + kPlay) - s.steered) * sign, share = left > way ? way / left : 1.0f;
        const V3& eye = sign > 0.0f ? place::kSeatEye : place::kUpper.middle;
        const float x = (eye.x - s.head.p.x - s.shift.x) * share, y = (eye.y - s.head.p.y - s.shift.y) * share;
        const float most = kSideways * way, l = std::sqrt(x * x + y * y), part = l > most ? most / l : 1.0f;
        s.shift.x += x * part, s.shift.y += y * part;
        s.lent = s.lent * (1.0f - share * part);
        s.steered = to;
    }

    s.been |= s.shift.z - full > 0.03f;
    // At the end of the way in his eyes may still be beside the glass (he had leant away, and his head came back meanwhile): over to it, softly.
    s.ends = s.shift.z < full + 0.02f && !s.led && (s.held ? s.been : s.to < 0);
    if (s.ends) {
        Spring(s.shift.x, s.aside.x, place::kUpper.middle.x - s.head.p.x, kEndRate, dt);
        Spring(s.shift.y, s.aside.y, place::kUpper.middle.y - s.head.p.y, kEndRate, dt);
        s.lent = {};
    } else {
        s.aside = {};
    }
    for (Palm& p : s.palm)  // (the handles go aside under his hands with the cabin: that isn't the hands' letting go)
        if (p.hold == Hold::kMonitor)
            p.offset.x += s.shift.x - from.x, p.offset.y += s.shift.y - from.y;
    if (s.show == Show::kSliding && s.shift.z > s.seat - 0.005f && (!s.held || s.shift.z > full + 0.04f)) {
        Arrive(s, out);
    } else if (s.show == Show::kSeat && (s.shift.z < s.seat - 0.02f || (s.held && s.shift.z < full + 0.005f))) {
        s.show = Show::kSliding, s.seated &= s.shift.z >= s.seat - 0.02f;
    } else if (s.show == Show::kSliding && s.shift.z < full + 0.004f && s.follow >= 1.0f && !s.led && (s.held ? s.been : s.to < 0)) {
        // (Once his eyes are there too: what the steel has moved the cabin on the way comes back first. Held up for good, he gets in all the same.)
        s.waits += dt;
        if (ToGlass(s.eye) < kFlatFrom || s.waits > kWaitsMost)
            GoFull(s, s.been, out);
        return;
    }
    s.waits = 0.0f;
}

// The head never goes through steel: where he pushes into it the whole cabin gives way with him, and comes back slowly when there's room again.
float EyeBall(const V3& at) { return Clamp(ToGlass(at) - kGlassFree, kHeadLeast, kHeadBall); }  // (right before the glass it is only as big as fits there)
void Head(State& s, const Space* space, float dt) {
    const V3 at = s.head.p + s.shift;
    if (!space) {
        s.give = s.giving = {};
        s.eye = at;
        return;
    }
    V3 give = s.give;
    if (Long(give) < 1.0e-5f && Long(s.giving) < 1.0e-4f)
        give = s.giving = {};
    const float rate = s.ends ? kEndRate : kGiveBack;
    Spring(give.x, s.giving.x, 0.0f, rate, dt), Spring(give.y, s.giving.y, 0.0f, rate, dt), Spring(give.z, s.giving.z, 0.0f, rate, dt);
    const V3 to = at + give;
    float ball = std::min(EyeBall(s.eye), EyeBall(to));
    V3 eye = space->Slide(s.eye, to, ball);
    for (int i = 0; i < 6 && EyeBall(eye) > ball + 0.001f; ++i)  // (held up further from the glass than he pushes: there its whole size counts again)
        ball = EyeBall(eye), eye = space->Slide(eye, eye, ball);
    if (!Finite(eye))
        eye = to;
    if (const V3 off = eye - to; Long(off) > 1.0e-6f) {  // (held up: what still goes against that comes to a stop)
        const V3 out = off * (1.0f / Long(off));
        s.giving = s.giving - out * std::min(Dot(s.giving, out), 0.0f);
    }
    s.give = eye.x == at.x && eye.y == at.y && eye.z == at.z ? V3{} : eye - at;
    s.eye = eye;
}

void Follow(State& s, float dt) {
    const float to = 1.0f - Between(ToGlass(s.eye), kFollowFrom, kFollowTo);
    const float most = kFollowTurn * dt / std::max(Long(TurnOf(s.head.q)), 5.0f * kDeg);
    s.follow = Clamp(to, s.follow - most, s.follow + most);
    if (to >= 1.0f && s.follow > 0.9995f)
        s.follow = 1.0f;
}

// ------------------------------------------------------------------ the sticks ------------------------------------------------------------------

// How far a hand has leant a stick it holds since its grip closed: its own tilt (a turn about the stick falls out by itself) and its way about a foot under
// it. Each says a lean; where both say the same that is it, where only one moves it counts whole, against each other they cancel out.
void Leant(const Pose& from, const Pose& now, float (&lean)[2]) {
    const V3 up = Turn(Mul(now.q, Back(from.q)), {0.0f, 1.0f, 0.0f}), by = now.p - from.p;
    const float level = std::sqrt(up.x * up.x + up.z * up.z), way = std::sqrt(by.x * by.x + by.z * by.z);
    const float tilt = level > 1e-6f ? std::atan2(level, up.y) / level : 0.0f, move = way > 1e-6f ? std::atan2(way, kLever) / way : 0.0f;
    const float a[2] = {up.x * tilt, -up.z * tilt}, b[2] = {by.x * move, -by.z * move};
    const float aa = a[0] * a[0] + a[1] * a[1], bb = b[0] * b[0] + b[1] * b[1];
    for (int i = 0; i < 2; ++i)
        lean[i] = aa + bb > 1e-12f ? (a[i] * aa + b[i] * bb) / (aa + bb) : 0.0f;
}
// What the tank gets for it: nothing up to 3 degrees, all of it from 20, gently in between (from the tank's own rest on, or the first part of it would be lost).
float ForTank(float lean) {
    const float u = Clamp((std::fabs(lean) - kDead) / (kWhole - kDead), 0.0f, 1.0f);
    const float v = kTankRest * std::min(u / 0.04f, 1.0f) + (1.0f - kTankRest) * 0.5f * (u + u * u);
    return lean < 0.0f ? -v : v;
}
float Larger(float a, float b) { return std::fabs(a) > std::fabs(b) ? a : b; }

void Sticks(State& s, const In& in, float dt, Out& out) {
    for (int side = 0; side < 2; ++side) {
        Palm& p = s.palm[side];
        float* tank = side == cabin::kLeft ? out.drive : out.turn;
        tank[0] = p.stickX, tank[1] = p.stickY;
        if (s.show == Show::kFull) {
            p.lean[0] = p.lean[1] = 0.0f;
            continue;
        }
        float lean[2] = {p.stickX * place::kStickMost, p.stickY * place::kStickMost};
        if (p.steers && (!in.motion || !p.closed || p.hold != Hold::kStick || s.show != Show::kSeat || p.unseen > kHandUnseen))
            p.steers = false;
        if (p.steers) {
            float hand[2];
            Leant(p.steersFrom, p.room, hand);
            for (int i = 0; i < 2; ++i) {
                tank[i] = Larger(ForTank(hand[i]), tank[i]);
                lean[i] = Larger(hand[i], lean[i]);
            }
        }
        if (const float l = std::sqrt(lean[0] * lean[0] + lean[1] * lean[1]); l > place::kStickMost)
            lean[0] *= place::kStickMost / l, lean[1] *= place::kStickMost / l;
        const float share = 1.0f - std::exp(-dt / (p.steers ? kLeanHand : kLeanTime));
        for (int i = 0; i < 2; ++i)
            p.lean[i] += (lean[i] - p.lean[i]) * share;
    }
}

// The triggers: nothing while that hand holds the monitor or the toy, nor after it as long as it is still pulled.
void Triggers(State& s, Out& out) {
    for (int side = 0; side < 2; ++side) {
        Palm& p = s.palm[side];
        if (p.hold == Hold::kMonitor || p.hold == Hold::kToy)
            p.triggerWaits = true;
        else if (p.trigger < kTriggerOpen)
            p.triggerWaits = false;
        (side == cabin::kLeft ? out.zoom : out.fire) = p.triggerWaits ? 0.0f : p.trigger;
    }
}

// ------------------------------------------------------------------ the toy ------------------------------------------------------------------

struct Touch {
    V3 arm, out;          // from its middle to where it touches, and the way out of the steel
    float gap = 0.0f;     // metres still free; less than 0: in it
    float came = 0.0f;    // metres a second out of it as it came
    float press = 0.0f, rub[2] = {};
    V3 along[2];
};
constexpr int kMostTouches = 64;

struct ToyShape {
    static constexpr int kRound = 12, kEnds = 2 * kRound + static_cast<int>(std::size(kToyEnds)), kBalls = static_cast<int>(std::size(kToyBalls)) + 1 + 6 + 12;
    V3 at[kEnds];
    ToyBall ball[kBalls];
    ToyShape() {
        int n = 0;
        for (int i = 0; i < kRound; ++i) {
            const float a = 2.0f * 3.14159265f * i / kRound, c = std::cos(a), z = std::sin(a);
            at[n++] = {kFoot * c, 0.0f, kFoot * z};
            at[n++] = {kFootEdge * c, kFootEdgeUp, kFootEdge * z};
        }
        for (const V3& end : kToyEnds)
            at[n++] = end;
        n = 0;
        for (const ToyBall& own : kToyBalls)
            ball[n++] = own;
        for (int ring = 0; ring < 3; ++ring)
            for (int i = 0, all = ring ? 6 * ring : 1; i < all; ++i) {
                const float a = 2.0f * 3.14159265f * (i + 0.5f) / all;
                ball[n++] = {{kFootRings[ring] * std::cos(a), kFootBall, kFootRings[ring] * std::sin(a)}, kFootBall};
            }
    }
};

// Where it touches. Each of its places is looked for from its own middle, which is always in free air: a face on the way there is one it is in. Edges that come
// in between those places meet the balls inside it.
int Touches(const Space& space, const Pose& at, Touch (&touch)[kMostTouches]) {
    static const ToyShape shape;
    const V3 middle = at.p + Turn(at.q, kToyMiddle);
    int n = 0;
    cabinspace::Hit hit;
    const auto add = [&](const V3& where, const V3& out, float gap) {
        Touch& t = touch[n++];
        t = Touch{};
        t.arm = where - middle, t.out = out, t.gap = gap;
        const V3 other = std::fabs(out.y) < 0.9f ? V3{0.0f, 1.0f, 0.0f} : V3{1.0f, 0.0f, 0.0f};
        t.along[0] = Cross(out, other);
        t.along[0] = t.along[0] * (1.0f / Long(t.along[0]));
        t.along[1] = Cross(out, t.along[0]);
    };
    for (const V3& own : shape.at) {
        const V3 where = at.p + Turn(at.q, own), way = where - middle;
        const float l = Long(way);
        if (n < kMostTouches && space.Ray(middle, way * (1.0f / l), l + kToySkin, hit)) {
            const float gap = Dot(where - hit.at, hit.normal);
            if (gap < kToySkin)
                add(where, hit.normal, gap);
        }
    }
    for (const ToyBall& ball : shape.ball) {
        const V3 where = at.p + Turn(at.q, ball.at), way = where - middle;
        const float l = Long(way);
        cabinspace::Hit wall;
        if (n >= kMostTouches || !space.Near(where, ball.radius + kToySkin, hit) || (l > 1e-4f && space.Ray(middle, way * (1.0f / l), l, wall)))
            continue;
        const V3 off = where - hit.at;
        const float far_ = Long(off);
        const V3 out = far_ > 1e-4f ? off * (1.0f / far_) : hit.normal;
        add(where - out * ball.radius, out, far_ - ball.radius);
    }
    return n;
}

// A small step of it loose: it falls, meets the steel, bounces a little, rolls and comes to lie. True: it lies still.
bool ToyFalls(Toy& t, const Space& space, float h) {
    t.speed.y -= kFall * h;
    const V3 middle = t.at.p + Turn(t.at.q, kToyMiddle);
    const auto eased = [&](const V3& v) {  // a push's turn: its axes are the toy's own
        const V3 own = Turn(Back(t.at.q), v);
        return Turn(t.at.q, {own.x * kToyTurns.x, own.y * kToyTurns.y, own.z * kToyTurns.z});
    };
    Touch touch[kMostTouches];
    cabinspace::Hit hit;
    const int n = space.Near(middle, kToyAll + Long(t.speed) * h, hit) ? Touches(space, t.at, touch) : 0;
    const auto speedAt = [&](const V3& arm) { return t.speed + Cross(t.spin, arm); };
    const auto push = [&](const V3& arm, const V3& by) { t.speed += by, t.spin += eased(Cross(arm, by)); };
    const auto weight = [&](const V3& arm, const V3& way) { return 1.0f + Dot(way, Cross(eased(Cross(arm, way)), arm)); };
    for (int i = 0; i < n; ++i)
        touch[i].came = Dot(speedAt(touch[i].arm), touch[i].out);
    for (int round = 0; round < 10; ++round)
        for (int i = 0; i < n; ++i) {
            Touch& c = touch[i];
            float want = c.gap > 0.0f ? -c.gap / h : 0.0f;
            if (c.came < -kBounceFrom)
                want = std::max(want, -c.came * kBounce);
            const float was = c.press;
            c.press = std::max(was + (want - Dot(speedAt(c.arm), c.out)) / weight(c.arm, c.out), 0.0f);
            push(c.arm, c.out * (c.press - was));
            for (int k = 0; k < 2; ++k) {
                const float rubbed = c.rub[k], most = kRub * c.press;
                c.rub[k] = Clamp(rubbed - Dot(speedAt(c.arm), c.along[k]) / weight(c.arm, c.along[k]), -most, most);
                push(c.arm, c.along[k] * (c.rub[k] - rubbed));
            }
        }
    if (n) {  // (rolling on its foot's edge it slows down)
        t.spin = t.spin * std::exp(-3.0f * h);
        t.speed = t.speed * std::exp(-0.5f * h);
    }

    V3 way = t.speed * h;
    if (const float l = Long(way); l > 1e-7f && space.Ray(middle, way * (1.0f / l), l + 0.008f, hit))
        way = way * (std::max(hit.away - 0.008f, 0.0f) / l);  // (its middle never goes through a face, however fast)
    V3 out;                                                    // out of what it is in, no faster than 1.5 m/s
    for (int round = 0; round < 4; ++round)
        for (int i = 0; i < n; ++i)
            if (const float in = -(touch[i].gap + Dot(out, touch[i].out)) - kToyPlay; in > 0.0f)
                out += touch[i].out * (0.5f * in);
    if (const float l = Long(out), most = 1.5f * h; l > most)
        out = out * (most / l);
    if (const float l = Long(out); l > 1e-7f && space.Ray(middle + way, out * (1.0f / l), l + 0.008f, hit))
        out = out * (std::max(hit.away - 0.008f, 0.0f) / l);
    const V3 to = middle + way + out;
    t.at.q = Unit(Mul(Turned(t.spin * h), t.at.q));
    t.at.p = to - Turn(t.at.q, kToyMiddle);

    bool on = false;
    for (int i = 0; i < n; ++i)
        on |= touch[i].out.y > 0.3f && touch[i].gap < 0.0015f;
    const bool rests = n > 0 && Long(t.speed) < kToySleeps && Long(t.spin) < kToySleepsSpin && Long(out) < kToySleeps * h;
    t.still = rests ? t.still + h : 0.0f;
    return t.still >= (on ? kToySleepsFor : kToyWedgedFor);  // (wedged in between walls: what doesn't fall for that long is held by something)
}

bool ToyOutOfReach(const Toy& t) {
    const V3 middle = t.at.p + Turn(t.at.q, kToyMiddle);
    return t.hidden || middle.y < kToyLowest || Long(middle - place::kSeatEye) > kToyFurthest;
}
// He can see it from his seat: some of it.
bool ToySeen(const Toy& t, const Space& space) {
    for (const V3& own : {kToyMiddle, kToyHigh, kToyEnds[0], kToyEnds[3]}) {
        const V3 way = t.at.p + Turn(t.at.q, own) - place::kSeatEye;
        const float l = Long(way);
        cabinspace::Hit hit;
        if (l < 0.05f || !space.Ray(place::kSeatEye, way * (1.0f / l), l - 0.01f, hit))
            return true;
    }
    return false;
}

void ToyGoes(State& s, const Space* space, float dt) {
    Toy& t = s.toy;
    if (t.is == Toy::Is::kLoose && !space)
        ToyHome(s);
    if (t.is == Toy::Is::kLoose) {
        const int n = std::max(static_cast<int>(std::ceil(dt / kToyStep - 1e-3f)), dt > 0.0f ? 1 : 0);
        bool lies = false;
        for (int i = 0; i < n && !lies; ++i)
            lies = ToyFalls(t, *space, dt / n);
        t.loose += dt, t.marked += dt;
        if (t.marked >= kToyNowhere) {  // (it stirs, but gets nowhere: that is lying too)
            lies |= Long(t.at.p - t.mark.p) < 0.001f && Long(TurnOf(Mul(t.at.q, Back(t.mark.q)))) < 0.010f && Long(t.speed) < 0.1f;
            t.mark = t.at, t.marked = 0.0f;
        }
        if (lies) {
            t.is = Toy::Is::kLying;
            t.speed = t.spin = {};
            t.hidden = !ToySeen(t, *space);
            if (!ToyOutOfReach(t))
                t.lost = 0.0f, Say(s, "Cabin: the toy lies still");
        }
        if (!Finite(t.at.p) || !Finite(t.speed) || !Finite(t.spin))
            ToyHome(s);
    }
    if (t.is == Toy::Is::kLoose || t.is == Toy::Is::kLying) {
        t.lost = ToyOutOfReach(t) || (t.loose > kToyLongest && t.is == Toy::Is::kLoose) ? t.lost + dt : 0.0f;
        if (t.lost > kToyBackAfter && (!LooksAt(s, t.at.p, kToyLooking) || t.lost > kToyBackAnyway))
            t.is = Toy::Is::kAway, t.lost = 0.0f;
    } else if (t.is == Toy::Is::kAway) {
        t.lost += dt;
        if (!LooksAt(s, place::kToyHome.p + V3{0.0f, 0.05f, 0.0f}, kToyLooking) || t.lost > kToyBackAnyway) {
            ToyHome(s);
            Say(s, "Cabin: the toy was out of reach: back on its plate");
        }
    }
}

// ------------------------------------------------------------------ the hands as drawn ------------------------------------------------------------------

// Something the steel holds back, from the start: at the next Follow it goes there straight from his eyes, so it is never behind a wall.
cabinspace::Ball FromTheEyes(const State& s, float radius) {
    cabinspace::Ball ball;
    ball.at = ball.hand = s.eye;
    ball.radius = std::min(radius, EyeBall(s.eye));
    ball.known = true;
    return ball;
}
// The free hand's place: his own, held back by the steel.
V3 FreeAt(State& s, Palm& p, const V3& real, const Space* space, float dt) {
    if (!space)
        return p.ball.at = real;
    if (!p.ball.known)
        p.ball = FromTheEyes(s, kHandBall);
    space->Follow(p.ball, real, kHandBall, dt);
    if (!Finite(p.ball.at))
        p.ball.at = real;
    // (The real hand has gone round something the drawn one hangs on, and could be seen where it is: over to it.)
    p.stuck = Long(p.ball.at - real) > 0.05f ? p.stuck + dt : 0.0f;
    if (p.stuck > kStuckFor) {
        p.stuck = 0.0f;
        cabinspace::Ball straight = FromTheEyes(s, kHandBall);
        space->Follow(straight, real, kHandBall, dt);
        if (Long(straight.at - real) < 0.01f) {
            p.ball = straight;
            p.from = p.shown, p.way = 0.0f;
        }
    }
    return p.ball.at;
}

void Hands(State& s, const Space* space, const V3 (&real)[2], float dt) {
    Toy& t = s.toy;
    for (int side = 0; side < 2; ++side) {
        Palm& p = s.palm[side];
        Pose to;
        if (p.hold == Hold::kStick) {
            to = Then(StickFrame(side, p.lean), OnStick(side));
        } else if (p.hold == Hold::kMonitor) {
            to = OnMonitor(side);
        } else {
            to = {p.room.q, FreeAt(s, p, real[side], space, dt)};
            if (p.hold == Hold::kToy && space) {  // what is in the hand stays out of the steel too: set down on something it stands on it
                const Pose in = Mix(t.taken, ToyInHand(side), Smooth(t.held / t.lasts));
                const V3 middle = Then(to, in).p + Turn(Mul(to.q, in.q), kToyMiddle);
                if (!t.ball.known) {  // (from the hand, which is free)
                    t.ball = cabinspace::Ball{};
                    t.ball.at = t.ball.hand = to.p, t.ball.radius = kToyHeld, t.ball.known = true;
                }
                space->Follow(t.ball, middle, kToyHeld, dt);
                if (Finite(t.ball.at))
                    to.p += t.ball.at - middle;
            }
        }
        if (!p.drawn) {
            p.drawn = true;
            p.way = 1.0f;
            p.fingers = p.hold;
            p.closing = p.hold == Hold::kOpen ? 0.0f : 1.0f;
        }
        if (p.way < 1.0f) {
            V3 turn = TurnOf(Mul(to.q, Back(p.from.q)));
            if (p.way <= 0.0f)
                p.lasts = ChangeTakes(Long(to.p - p.from.p), Long(turn));
            else if (Dot(turn, p.turn) < 0.0f && Long(turn) > 1.6f)
                turn = turn * (1.0f - 2.0f * 3.14159265f / Long(turn));  // (half a turn apart both ways round are as short: the one it began with)
            p.turn = turn;
            p.way = std::min(p.way + dt / p.lasts, 1.0f);
            const float share = Smooth(p.way);
            to = {Unit(Mul(Turned(turn * share), p.from.q)), p.from.p + (to.p - p.from.p) * share};
        }
        p.shown = to;
        // The fingers open under the hold they are in, then close under the new one.
        if (p.fingers != p.hold) {
            p.closing -= dt / kFingers;
            if (p.closing <= 0.0f)
                p.closing = 0.0f, p.fingers = p.hold;
        } else {
            p.closing = p.hold == Hold::kOpen ? 0.0f : std::min(p.closing + dt / kFingers, 1.0f);
        }
    }
    if (t.is == Toy::Is::kHeld) {
        t.held += dt;
        t.at = Then(s.palm[t.by].shown, Mix(t.taken, ToyInHand(t.by), Smooth(t.held / t.lasts)));
        if (dt >= kLongestStep)
            t.trail = Trail{};
        Add(t.trail, s.clock, {t.at.q, t.at.p + Turn(t.at.q, kToyMiddle)});
    }
}

// ------------------------------------------------------------------ what goes out ------------------------------------------------------------------

void Fill(State& s, Out& out) {
    out.show = s.show;
    out.cabinFromRoom = {{}, ToRoom(s)};
    out.follow = s.follow;
    cabin::Frame& f = out.frame;
    const bool full = s.show == Show::kFull;
    const float away = ToGlass(s.eye);
    f.flat = full ? 0.0f : Between(away, kFlatFrom, kFlatTo);
    f.over = full ? 1.0f : 1.0f - Between(away, kOverFrom, kOverTo);
    f.shownRight = kShownRight, f.shownUp = kShownUp;
    f.head = {s.head.q, s.eye};
    f.dim = full ? 0.0f : s.dim;
    f.toy = s.toy.at;
    f.toyShown = !full && s.toy.is != Toy::Is::kAway;
    for (int side = 0; side < 2; ++side) {
        const Palm& p = s.palm[side];
        f.stick[side][0] = p.lean[0], f.stick[side][1] = p.lean[1];
        f.pulled[side] = full ? 0.0f : side == cabin::kLeft ? out.zoom : out.fire;
        cabin::Hand& h = f.hand[side];
        h.shown = !full && p.drawn;
        h.palm = p.shown;
        h.hold = p.fingers;
        h.closed = Smooth(p.closing);
        h.grip = p.squeeze, h.trigger = p.trigger, h.thumb = p.thumb;
        out.ownsGrips |= !full || (p.used && p.closed);
    }
    out.say = s.say[0];
    for (int i = 0; i < 3; ++i)
        s.say[i] = s.say[i + 1];
    s.say[3] = nullptr;
}

}  // namespace

Pose StickFrame(int side, const float lean[2]) { return {Turned({-lean[1], 0.0f, -lean[0]}), place::kStickFoot[side]}; }

State& Fresh(State& s) { return s = State{}; }

void Step(State& s, const In& in, Out& out) {
    out = Out{};
    const float dt = std::isfinite(in.step) && in.step > 0.0f ? std::min(in.step, kLongestStep) : 0.0f;
    const Space* space = in.space && in.space->Ready() ? in.space : nullptr;
    s.clock += dt;
    Read(s, in, dt);

    if (!in.driving || !in.ready || !s.headKnown) {
        if (!s.resting) {
            s.resting = true;
            const float full = AtGlass(s.head.p).z;
            const int way = s.led ? (s.led == 1 ? 1 : -1) : s.home ? s.home : s.held ? (s.shift.z - full > 0.5f * (s.seat - full) ? 1 : -1) : s.to;
            s.sat = s.show == Show::kSeat || (s.show == Show::kSliding && way > 0);
            const V3 shift = s.show == Show::kSeat ? V3{s.shift.x - s.lent.x, s.shift.y - s.lent.y, s.seat} : place::kSeatEye - s.head.p;
            if (s.show != Show::kFull)
                Say(s, "Cabin: not driving now: the full view");
            GoFull(s, false, out);
            s.shift = shift;
        }
        for (Palm& p : s.palm)  // (what's held through it does nothing till it is let go)
            p.triggerWaits = true, p.fresh = p.beside = false;
        Sticks(s, in, dt, out);
        Fill(s, out);
        out.cabinFromRoom = {{}, AtGlass(s.head.p)};
        out.frame.head.p = s.head.p + AtGlass(s.head.p);
        return;
    }
    if (s.resting) {
        s.resting = false;
        if (s.sat) {
            // Back in the seat, where he was; further off than one leans, the chair or the room has moved: the seat's own place.
            if (Long(s.head.p + s.shift - place::kSeatEye) > 0.35f)
                s.shift = place::kSeatEye - s.head.p;
            s.show = Show::kSeat;
            s.seated = true;
            s.seat = s.steered = s.pulled = s.shift.z;
            s.to = 1;
            s.speed = 0.0f;
            s.give = s.giving = {};
            s.eye = place::kSeatEye;
            s.follow = 0.0f;
            s.dim = 1.0f;
            Say(s, "Cabin: back in the seat");
        }
        s.sat = false;
    }
    s.dim = std::max(s.dim - dt / 0.25f, 0.0f);

    if (in.glide != s.glideWas) {
        s.glideWas = in.glide;
        if ((in.glide == 1 && s.show != Show::kSeat) || (in.glide == 2 && s.show != Show::kFull)) {
            if (s.show == Show::kFull)
                GoOut(s);
            for (int side = 0; side < 2; ++side)
                if (s.palm[side].hold == Hold::kMonitor)
                    LetHandle(s, side);
            Lend(s);
            s.led = in.glide;
            s.ledFrom = s.shift.z, s.ledFor = 0.0f;
        }
    }

    if (s.show == Show::kFull) {
        s.shift = AtGlass(s.head.p);
        s.eye = s.head.p + s.shift;
        s.give = s.giving = {};
        for (Palm& p : s.palm)  // (where his hands lie as he drives: there they are on their sticks once he sits back)
            if (p.seen && InLap(s, p) >= 0.0f && p.pace < kStillPace)
                p.rest = p.rests ? p.rest + (p.room.p - p.rest) * (1.0f - std::exp(-dt / 0.8f)) : p.room.p, p.rests = true;
        // Out: both grips closed beside the face, each on its own side, about at once, and neither carried there closed.
        for (int side = 0; side < 2; ++side) {
            Palm& p = s.palm[side];
            if (p.closed && p.fresh && p.held <= 0.0f)
                p.beside = Beside(s, side, 0.0f);
            else if (p.beside && !(p.closed && Beside(s, side, kFaceStay)))
                p.beside = false;
        }
        if (s.palm[0].beside && s.palm[1].beside && std::fabs(s.palm[0].held - s.palm[1].held) <= kTogether) {
            GoOut(s);
            for (int side = 0; side < 2; ++side)
                TakeHandle(s, side, s.palm[side].room.p + s.shift, out);
            Catch(s);
            s.fromFace = true;
            Say(s, "Cabin: both hands on the monitor in the full view");
        }
    }

    if (s.show != Show::kFull) {
        const V3 before = ToRoom(s);
        V3 real[2] = {s.palm[0].room.p + before, s.palm[1].room.p + before};
        Holds(s, in, space, real, out);
        Slide(s, dt, out);
        if (s.show == Show::kFull)  // (in again, just now)
            s.shift = AtGlass(s.head.p), s.eye = s.head.p + s.shift;
    }
    Sticks(s, in, dt, out);
    Triggers(s, out);
    if (s.show != Show::kFull) {
        Head(s, space, dt);
        Follow(s, dt);
        const V3 now = ToRoom(s);
        const V3 real[2] = {s.palm[0].room.p + now, s.palm[1].room.p + now};
        for (int side = 0; side < 2; ++side)
            Idle(s, side, real[side], dt);
        Hands(s, space, real, dt);
        ToyGoes(s, space, dt);
    }
    Fill(s, out);
}

}  // namespace cabinrules
