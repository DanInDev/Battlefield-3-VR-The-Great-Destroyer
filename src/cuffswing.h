// How the open handcuff moves (cuffpart.h has the piece): three links and a cuff hung from the eye of the ring round the right wrist. Pure and header only:
// cuffrun.cpp steps it once a picture for both eyes, tools/cufftest.cpp runs it on made-up and recorded hands.
//
//  - Everything is kept from the ring's eye, along the room's own axes. The eye never moves there: the hand's movement comes in as the pull its own speeding up
//    and slowing down makes, the other way (never over kMostPull: a bad controller's jump is no throw).
//  - The three lengths are solved together at each small step (kStep), so the chain is as long as it is, whatever the hand does. What is drawn is built from the
//    links' directions and the cuff's turn alone (Shape), each link at its own length: no stretch at all.
//  - The cuff is a body with its own weight and turn; the links hang, bend 100 degrees at most one on the next, and wind up 130 at most.
//  - It lies on what it meets: the forearm, the hand (its own balls, carried by the hand as it bends at the wrist), the ring, up to kPlanes flat pieces of
//    whatever is in the hands (cuffrun.cpp), and the other hand where that comes near (SetOther). A touch stops it; being inside something eases it out, never
//    throws it.
//  - At rest it sleeps: nothing is worked out till the hand moves, it hangs on as it hung in the room while the arm turns slowly under it, and wakes as soon as
//    the arm comes to it or what it lay on leaves it.
//  - Last, the pose to be drawn: turned out of what it's still in, and never deeper than kDeepest: past that it goes only as far from the last pose that was
//    clear as stays clear.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "cuffpart.h"

namespace cuffswing {

struct V {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V Cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Length(V a) { return std::sqrt(Dot(a, a)); }
inline V Unit(V a) {
    const float l = Length(a);
    return l > 1e-9f ? a * (1.0f / l) : V{0.0f, -1.0f, 0.0f};
}
struct Q {
    float w = 1.0f, x = 0.0f, y = 0.0f, z = 0.0f;
};
inline Q operator*(Q a, Q b) {
    return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}
inline Q Back(Q a) { return {a.w, -a.x, -a.y, -a.z}; }
inline Q Unit(Q a) {
    const float l = 1.0f / std::sqrt(a.w * a.w + a.x * a.x + a.y * a.y + a.z * a.z);
    return {a.w * l, a.x * l, a.y * l, a.z * l};
}
inline V Turn(Q q, V v) {
    const V u{q.x, q.y, q.z}, t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}
inline Q About(V axis, float angle) {
    axis = Unit(axis);
    const float s = std::sin(angle * 0.5f);
    return {std::cos(angle * 0.5f), axis.x * s, axis.y * s, axis.z * s};
}
inline float Close(Q a, Q b) { return std::fabs(a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z); }
inline Q Between(Q a, Q b, float t) {
    const float s = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z < 0.0f ? -1.0f : 1.0f;
    return Unit(Q{a.w + (b.w * s - a.w) * t, a.x + (b.x * s - a.x) * t, a.y + (b.y * s - a.y) * t, a.z + (b.z * s - a.z) * t});
}
// The turn whose axes are these (each one long, across each other, right-handed).
inline Q FromAxes(V X, V Y, V Z) {
    const float t = X.x + Y.y + Z.z;
    if (t > 0.0f) {
        const float s = std::sqrt(t + 1.0f) * 2.0f;
        return Unit(Q{0.25f * s, (Y.z - Z.y) / s, (Z.x - X.z) / s, (X.y - Y.x) / s});
    }
    if (X.x > Y.y && X.x > Z.z) {
        const float s = std::sqrt(1.0f + X.x - Y.y - Z.z) * 2.0f;
        return Unit(Q{(Y.z - Z.y) / s, 0.25f * s, (Y.x + X.y) / s, (Z.x + X.z) / s});
    }
    if (Y.y > Z.z) {
        const float s = std::sqrt(1.0f + Y.y - X.x - Z.z) * 2.0f;
        return Unit(Q{(Z.x - X.z) / s, (Y.x + X.y) / s, 0.25f * s, (Z.y + Y.z) / s});
    }
    const float s = std::sqrt(1.0f + Z.z - X.x - Y.y) * 2.0f;
    return Unit(Q{(X.y - Y.x) / s, (Z.x + X.z) / s, (Z.y + Y.z) / s, 0.25f * s});
}

// ---- The arm's own frame (the right arm's bind space): its zero the wrist's middle; x the palm's way, y the thumb's side, z along the forearm to the hand ----
struct ArmFrame {
    V at{-0.5089f, 1.1207f, 0.1609f};
    V x, y, z;
    ArmFrame() {
        z = Unit(V{-0.52183f, -0.53448f, 0.66485f});
        const V palm{0.61241f, -0.77728f, -0.14420f};
        x = Unit(palm - z * Dot(palm, z));
        y = Cross(z, x);
    }
    V In(V bind) const { return {Dot(bind - at, x), Dot(bind - at, y), Dot(bind - at, z)}; }
    V Way(V v) const { return x * v.x + y * v.y + z * v.z; }  // (a direction of it in the bind space)
};
inline const ArmFrame& Arm() {
    static const ArmFrame a;
    return a;
}

// ---- The cuff: its own axes from its hole (x the mesh's z, y the mesh's x: up the chain; z the mesh's y, across the cuff) ----
constexpr float kFar = 1e9f;
inline constexpr V kMiddle{0.0038f, -0.0720f, 0.0f};                      // its weight's middle
inline constexpr float kSpin[3] = {1.51e-3f, 1.23e-3f, 2.72e-3f};         // its turn's weight, for each kg
inline constexpr V kDisc[2] = {{-0.0121f, -0.0640f, 0.0f}, {0.0333f, -0.0972f, 0.0f}};  // two flat rounds it touches with: the fixed half, the swung-out arm
constexpr float kDiscRound[2] = {0.041f, 0.0405f}, kEdge = 0.0045f, kLinkRound = 0.006f;
constexpr float kReach = 0.0845f;                                         // nothing of it is further from its weight's middle

constexpr float kStep = 1.0f / 720.0f;
constexpr int kMostSteps = 50, kRounds = 2;
constexpr float kLinkKg = 0.012f, kCuffKg = 0.105f, kGravity = 9.81f, kMostPull = 60.0f;
constexpr float kAir = 1.8f, kAirSpin = 3.0f, kDry = 1.1f, kDrySpin = 9.0f, kTouchDrag = 14.0f;
// s: the hand still that long, what's left of the swing is brought to its end. Lying on something, by the steel's rubbing, this much more of it (kCalm); free in the
// air by more air (kCalmAir, 1/s: a pendulum of this length stops at the first go by it) and less rubbing (kEased of it gone), which would hold it leaning there.
constexpr float kCalmFrom = 0.3f, kCalmOver = 0.35f, kCalmAir = 13.0f, kCalm = 6.0f, kEased = 0.8f;
constexpr float kEase = 3.0f;         // m/s: how fast something it's inside of eases it out
constexpr float kMostWind = 2.3f;     // the chain wound up, at most
constexpr float kDeepest = 0.002f;    // never drawn deeper in anything
constexpr float kBackOver = 0.08f;    // s: back to where it is after that
constexpr float kJump = 0.35f, kJumpSpeed = 14.0f, kLongGap = 0.1f;  // a hand further on than these, or a half turn: not a movement, carried along whole
constexpr int kRim = 8, kPlanes = 2 + 2 * kRim, kHandBalls = 28, kMostBalls = 100;
constexpr float kOtherNear = 0.26f;  // the other hand's middle further off than this from the cuff's: nothing of it is asked

struct Ball {
    V at;        // in the arm's frame
    float r = 0.0f;
    bool steel = false;  // the ring's
};
// A flat piece of what's in the hands, close by: through at, its outside along out (both from the ring's eye, the room's axes).
struct Plane {
    V at, out;
    bool steel = true;
};

// The arm: the hand's balls (moved with it, Swing::SetHand), then the forearm's (two every 16 mm), then the ring's middle line; after those (own) the other hand's
// while it's near (Swing::SetOther: this hand's balls across the body's middle).
struct Shapes {
    Ball ball[kMostBalls];
    V handBind[kHandBalls];  // the hand's in the bind space
    int count = 0, own = 0;
    Shapes() {
        static constexpr float kHand[kHandBalls][4] = {
            {.4796f, 1.0925f, .2857f, .0129f}, {.4846f, 1.1074f, .2477f, .0151f}, {.4810f, 1.0975f, .2051f, .0120f}, {.5293f, 1.1138f, .2400f, .0162f},
            {.5485f, 1.0843f, .2631f, .0160f}, {.5801f, 1.0441f, .3061f, .0098f}, {.5641f, 1.0664f, .2833f, .0136f}, {.5594f, 1.1058f, .2176f, .0075f},
            {.5616f, 1.0711f, .2509f, .0157f}, {.5792f, 1.0552f, .2750f, .0125f}, {.5944f, 1.0301f, .2984f, .0111f}, {.6002f, 1.0224f, .2762f, .0109f},
            {.5717f, 1.0643f, .2288f, .0135f}, {.5618f, 1.0978f, .1915f, .0087f}, {.5847f, 1.0447f, .2514f, .0132f}, {.5960f, 1.0322f, .2407f, .0087f},
            {.5747f, 1.0642f, .2069f, .0131f}, {.5589f, 1.0779f, .1713f, .0088f}, {.5868f, 1.0504f, .2225f, .0117f}, {.4686f, 1.1414f, .1480f, .015f},
            {.4826f, 1.1329f, .1330f, .015f},  {.4967f, 1.1245f, .1181f, .015f},  {.4773f, 1.1306f, .1623f, .015f},  {.4913f, 1.1221f, .1473f, .015f},
            {.5054f, 1.1137f, .1323f, .015f},  {.4860f, 1.1197f, .1765f, .015f},  {.5f, 1.1113f, .1615f, .015f},     {.5141f, 1.1029f, .1465f, .015f}};
        const ArmFrame& arm = Arm();
        for (int i = 0; i < kHandBalls; ++i) {
            handBind[i] = {-kHand[i][0], kHand[i][1], kHand[i][2]};
            ball[count++] = {arm.In(handBind[i]), kHand[i][3], false};
        }
        // The forearm by its measured half widths at each place up it: the palm's way and the back's, the thumb's side and the little finger's.
        static constexpr float kUp[8] = {0.f, .02f, .04f, .06f, .08f, .10f, .16f, .24f};
        static constexpr float kPalm[8] = {.0252f, .0255f, .0251f, .026f, .0278f, .0331f, .040f, .042f}, kBackOf[8] = {.0257f, .0285f, .0306f, .0332f, .036f, .0403f, .045f, .046f},
                               kThumb[8] = {.036f, .0366f, .0312f, .0297f, .029f, .0308f, .038f, .040f}, kLittle[8] = {.0275f, .0293f, .0312f, .0333f, .0363f, .0415f, .046f, .047f};
        for (int i = 0; i < 14; ++i) {
            const float up = 0.016f * static_cast<float>(i);
            int k = 0;
            while (k < 6 && up > kUp[k + 1])
                ++k;
            const float t = (up - kUp[k]) / (kUp[k + 1] - kUp[k]);
            const auto at = [&](const float* w) { return w[k] + (w[k + 1] - w[k]) * t; };
            const float a = at(kPalm), b = at(kBackOf), r = (a + b) * 0.5f, middle = (a - b) * 0.5f;
            float high = at(kThumb) - r, low = r - at(kLittle);
            if (high < low)
                high = low = (high + low) * 0.5f;
            ball[count++] = {{middle, high, -up}, r, false};
            ball[count++] = {{middle, low, -up}, r, false};
        }
        static constexpr float kRing[12] = {.0445f, .0342f, .043f, .0436f, .0392f, .0381f, .0342f, .036f, .044f, .050f, .047f, .0463f};
        for (int i = 1; i < 11; ++i) {  // (not where its own eye stands out)
            const float angle = static_cast<float>(i) * 0.52359878f;
            ball[count++] = {{-.0035f + kRing[i] * std::cos(angle), .0021f + kRing[i] * std::sin(angle), -.0505f}, .006f, true};
        }
        own = count;
    }
};

// What is drawn, from the arm's own frame: which way each link goes from the one before it, and the cuff's turn.
struct Shape {
    V way[3];
    Q cuff;
};
// Its links' ends and its cuff's hole, from the ring's eye.
struct Ends {
    V link[2], hole;
};
inline Ends EndsOf(const Shape& s) {
    Ends e;
    e.link[0] = s.way[0] * cuffpart::kLength[0];
    e.link[1] = e.link[0] + s.way[1] * cuffpart::kLength[1];
    e.hole = e.link[1] + s.way[2] * cuffpart::kLength[2];
    return e;
}
inline Shape Blend(const Shape& a, const Shape& b, float t) {
    Shape s;
    for (int i = 0; i < 3; ++i) {
        const V v = a.way[i] + (b.way[i] - a.way[i]) * t;
        s.way[i] = Dot(v, v) > 1e-4f ? Unit(v) : b.way[i];
    }
    s.cuff = Between(a.cuff, b.cuff, t);
    return s;
}

inline constexpr V kOutward{0.97f, -0.24f, 0.0f};  // the ring's eye stands out this way (the arm's frame)

// A direction carried along with one bent onto another.
inline V Bent(V from, V to, V v) {
    const V c = Cross(from, to);
    const float k = 1.0f + Dot(from, to);
    if (k < 0.02f)
        return v;
    const V cv = Cross(c, v);
    return v + cv + Cross(c, cv) * (1.0f / k);
}

struct Drawn {
    float piece[cuffpart::kPieces][12] = {};  // each bone's: the prop's bind space -> the right arm's
    bool shown = false;
};

// The pose's five matrices. Hung straight they are the prop's own bind pose, one matrix.
inline void Pieces(const Shape& s, Drawn& out) {
    const ArmFrame& arm = Arm();
    const V eye{cuffpart::kEye[0], cuffpart::kEye[1], cuffpart::kEye[2]};
    // The cuff wound against the ring: a third axis carried down the chain, and how far the cuff's own is turned from it.
    V across[3], n{0.0f, 0.0f, 1.0f}, from = kOutward * (1.0f / Length(kOutward));
    for (int i = 0; i < 3; ++i) {
        n = Bent(from, s.way[i], n);
        across[i] = n, from = s.way[i];
    }
    const V down = Turn(s.cuff, V{0.0f, -1.0f, 0.0f}), mine = Turn(s.cuff, V{0.0f, 0.0f, 1.0f});
    n = Bent(from, down, n);
    n = n - down * Dot(n, down);
    const float wound = std::atan2(Dot(Cross(n, mine), down), Dot(n, mine));
    const Ends e = EndsOf(s);
    const auto put = [&](int bone, V x, V y, V z, float along, V at) {
        const V ax = arm.Way(x), ay = arm.Way(y), az = arm.Way(z), where = eye + arm.Way(at) - ax * along;
        float* m = out.piece[bone];
        m[0] = ax.x, m[1] = ay.x, m[2] = az.x, m[3] = where.x;
        m[4] = ax.y, m[5] = ay.y, m[6] = az.y, m[7] = where.y;
        m[8] = ax.z, m[9] = ay.z, m[10] = az.z, m[11] = where.z;
    };
    for (int i = 0; i < 3; ++i) {
        const V x = s.way[i] * -1.0f;
        V y = across[i] - x * Dot(across[i], x);
        y = Dot(y, y) > 1e-6f ? Unit(y) : Unit(Cross(x, V{x.y, x.z, x.x}));
        y = Turn(About(s.way[i], wound * static_cast<float>(i + 1) * 0.25f), y);
        put(cuffpart::kLinkRing - i, x, y, Cross(x, y), cuffpart::kAt[i], i == 0 ? V{} : e.link[i - 1]);
    }
    const V x = Turn(s.cuff, V{0.0f, 1.0f, 0.0f});
    for (int bone : {static_cast<int>(cuffpart::kArm), static_cast<int>(cuffpart::kCheek)})
        put(bone, x, mine, Cross(x, mine), cuffpart::kAt[3], e.hole);
    out.shown = true;
}

// One picture's numbers, for the log and the tests.
struct Told {
    int steps = 0, near_ = 0;
    float stretch = 0.0f;    // the worked-out chain's, as a share of a link
    float deep = 0.0f;       // the drawn pose in anything
    bool held = false;       // kept nearer the last clear pose
    float clink = 0.0f;      // m/s: steel on steel
    float spin = 0.0f;       // the fastest turn (rad/s)
    bool asleep = false, carried = false, afresh = false;
    bool lies = false;       // on something (asleep: as it was then)
};

class Swing {
public:
    float step = kStep;  // (tools/cufftest.cpp runs others beside it)
    float dry = kDry;

    // The hand on the forearm: its palm's bone from the wrist's, both as drawn, as a move of the bind space (null: as it lies in the bind pose).
    void SetHand(const float* m) {
        const ArmFrame& arm = Arm();
        float most = 0.0f;
        for (int i = 0; i < kHandBalls; ++i) {
            const V b = shapes_.handBind[i];
            const float p[3] = {b.x, b.y, b.z};
            float q[3] = {b.x, b.y, b.z};
            if (m)
                cuffpart::Apply(m, p, q);
            const V at = arm.In({q[0], q[1], q[2]}), d = at - handSlept_[i];
            most = std::max(most, Dot(d, d));
            shapes_.ball[i].at = at;
        }
        if (most > 1e-6f) {  // (a millimetre since it was last let sleep: awake, whatever the forearm does)
            asleep_ = false, still_ = 0.0f;
            for (int i = 0; i < kHandBalls; ++i)
                handSlept_[i] = shapes_.ball[i].at;
        }
    }
    // The other hand by this arm: its palm's bone from this one's wrist's, both as drawn (null: none drawn). The cuff is pushed by it as by the arm, its links too;
    // what's drawn is only kept clear of this arm (between two hands there may be no place clear of both).
    void SetOther(const float* m) {
        const bool was = shapes_.count > shapes_.own;
        shapes_.count = shapes_.own;
        const ArmFrame& arm = Arm();
        const auto at = [&](int i) {
            const V b = shapes_.handBind[i];
            const float p[3] = {-b.x, b.y, b.z};
            float q[3];
            cuffpart::Apply(m, p, q);
            return arm.In({q[0], q[1], q[2]});
        };
        if (m && have_ && cuffpart::Rigid(m)) {
            const V off = at(8) - eyeIn_ - (EndsOf(shown_).hole + Turn(shown_.cuff, kMiddle));
            if (Dot(off, off) < kOtherNear * kOtherNear) {
                float most = was ? 0.0f : 1.0f;
                for (int i = 0; i < kHandBalls; ++i) {
                    const V now = at(i), d = now - otherSlept_[i];
                    most = std::max(most, Dot(d, d));
                    shapes_.ball[shapes_.count++] = {now, shapes_.ball[i].r, false};
                }
                if (most > 1e-6f) {
                    asleep_ = false, still_ = 0.0f;
                    for (int i = 0; i < kHandBalls; ++i)
                        otherSlept_[i] = shapes_.ball[shapes_.own + i].at;
                }
                return;
            }
        }
        if (was)
            asleep_ = false, still_ = 0.0f;
    }
    void Forget() { have_ = haveShown_ = false; }
    bool Have() const { return have_; }

    // One picture: the right arm's bind space -> the room (up along y), the seconds since the last one, what's close by.
    void Run(const float* forearm, float dt, const Plane* planes, int planeCount, Drawn& out) {
        told = Told{};
        for (int i = 0; i < 12; ++i)
            if (!std::isfinite(forearm[i])) {
                have_ = false;
                out.shown = false;
                return;
            }
        const ArmFrame& arm = Arm();
        const auto way = [&](V v) { return V{forearm[0] * v.x + forearm[1] * v.y + forearm[2] * v.z, forearm[4] * v.x + forearm[5] * v.y + forearm[6] * v.z,
                                             forearm[8] * v.x + forearm[9] * v.y + forearm[10] * v.z}; };
        const V x = Unit(way(arm.x)), z0 = way(arm.z), z = Unit(z0 - x * Dot(z0, x));
        const Q turn = FromAxes(x, Cross(z, x), z);
        float e[3];
        cuffpart::Apply(forearm, cuffpart::kEye, e);
        Frame({e[0], e[1], e[2]}, turn, dt, planes, planeCount);
        if (!Sound()) {  // (never seen in the tests: hung again rather than drawn wrong)
            Hang(turn);
            told.afresh = true;
            Take(shape_);
            shown_ = shape_, holding_ = 0.0f;
        }
        Pieces(shown_, out);
    }

    // How deep a pose is in the arm, its hand, the ring and the planes (never the other hand); everything looked at (all) or only what was close this picture.
    float Deep(const Shape& s, bool all) const {
        const Ends e = EndsOf(s);
        const V middle = e.hole + Turn(s.cuff, kMiddle);
        float most = 0.0f;
        V at, n;
        float d;
        const int count = all ? shapes_.own : nearCount_;
        for (int k = 0; k < count; ++k) {
            if (!all && near_[k] >= shapes_.own)
                break;  // (they come last)
            const Ball& b = shapes_.ball[all ? k : near_[k]];
            const V c = b.at - eyeIn_;
            for (const V& p : e.link)
                most = std::max(most, b.r + kLinkRound - Length(p - c));
            for (int i = 0; i < 2; ++i)
                if (OnDisc(i, middle, s.cuff, c, b.r, at, n, d))
                    most = std::max(most, d);
        }
        for (int k = 0; k < planeCount_; ++k) {
            const V pa = Turn(Back(turn_), planes_[k].at), pn = Turn(Back(turn_), planes_[k].out);
            for (const V& p : e.link)
                most = std::max(most, kLinkRound - Dot(p - pa, pn));
            for (int i = 0; i < 2; ++i)
                if (InPlane(i, middle, s.cuff, pa, pn, at, d))
                    most = std::max(most, d);
        }
        return most;
    }
    const Shape& Shown() const { return shown_; }
    const Shape& Worked() const { return shape_; }
    Q TurnNow() const { return turn_; }
    // The cuff's weight's middle and the chain's ends as drawn, from the eye, the room's axes (what cuffrun.cpp looks for the gun by).
    void Points(V* out, int& count) const {
        const Ends e = EndsOf(shown_);
        const V middle = e.hole + Turn(shown_.cuff, kMiddle);
        count = 0;
        out[count++] = Turn(turn_, e.link[0]), out[count++] = Turn(turn_, e.link[1]);
        for (int i = 0; i < 2; ++i)
            for (int k = 0; k < kRim; ++k) {  // (eight round each: a gun's edge between two of them is 3 mm in at most)
                const float a = 6.2831853f / static_cast<float>(kRim) * static_cast<float>(k) + 0.7853982f;
                const V p{kDisc[i].x + kDiscRound[i] * std::cos(a), kDisc[i].y + kDiscRound[i] * std::sin(a), 0.0f};
                out[count++] = Turn(turn_, middle + Turn(shown_.cuff, p - kMiddle));
            }
    }
    Told told;

private:
    // Everything from here: from the ring's eye, the room's axes.
    Shapes shapes_;
    V eyeIn_ = Arm().In({cuffpart::kEye[0], cuffpart::kEye[1], cuffpart::kEye[2]});
    V p1_, p2_, x_, v1_, v2_, v_, w_;
    Q q_, turn_, sleptAt_;
    V eye_, eyeSpeed_, stirred_;
    V o1_, o2_, ox_;
    Q oq_;
    V down_;
    float wind_ = 0.0f, still_ = 0.0f, soft_ = 0.0f, holding_ = 0.0f, heldFor_ = 0.0f, calm_ = 0.0f;
    V ballAt_[kMostBalls];
    int near_[kMostBalls] = {}, nearCount_ = 0, planeCount_ = 0, planesWas_ = 0, hits_ = 0;
    Plane planes_[kPlanes];
    bool have_ = false, haveSpeed_ = false, asleep_ = false, touching_ = false;
    float sleptDeep_ = 0.0f;
    Shape shape_, shown_;

    bool Sound() const {
        for (float f : {p1_.x, p1_.y, p1_.z, p2_.x, p2_.y, p2_.z, x_.x, x_.y, x_.z, v_.x, v_.y, v_.z, w_.x, w_.y, w_.z, q_.w, q_.x, q_.y, q_.z, wind_})
            if (!std::isfinite(f))
                return false;
        return Dot(x_, x_) < 0.1f;
    }
    V Hole() const { return x_ - Turn(q_, kMiddle); }

    // Hung for the first time: straight down from the eye; where that goes through the arm (the palm up, say), the nearest way to it that's clear of everything, and
    // from there let hang a second and a half before anyone sees it (some 2 ms, once).
    void Hang(Q turn) {
        turn_ = turn, wind_ = 0.0f;
        have_ = true, haveSpeed_ = false, asleep_ = false, still_ = 0.0f, holding_ = heldFor_ = 0.0f;
        const V along = Turn(turn, V{0.0f, 0.0f, 1.0f}), out = Turn(turn, kOutward);
        Straight({0.0f, -1.0f, 0.0f}, Length(V{along.x, 0.0f, along.z}) > 0.35f ? along : out);
        Take(shape_);
        if (Deep(shape_, true) <= 0.0005f)
            return;
        bool clear = false;
        for (int tilt = 1; tilt < 12 && !clear; ++tilt)
            for (int k = 0; k < 48 && !clear; ++k) {
                const float a = 0.2618f * static_cast<float>(tilt), b = 0.5236f * static_cast<float>(k % 12), roll = 0.7854f * static_cast<float>(k / 12);
                const V d{std::sin(a) * std::cos(b), -std::cos(a), std::sin(a) * std::sin(b)};
                Straight(d, Turn(About(d, roll), Cross(d, V{std::cos(b), 0.3f, -std::sin(b)})));
                Take(shape_);
                clear = Deep(shape_, true) <= 0.0005f;
            }
        const Shape from = shape_;
        const Told was = told;
        for (int i = 0; i < 135; ++i)
            Steps(turn, turn, 1.0f / 90.0f, V{});
        Take(shape_);
        if (!Sound() || Deep(shape_, true) > kDeepest)
            Adopt(from);
        Still();
        told = was;
    }
    // The chain straight along d, the cuff's flat side along z as near as goes.
    void Straight(V d, V z) {
        p1_ = d * cuffpart::kLength[0], p2_ = p1_ + d * cuffpart::kLength[1];
        z = Unit(z - d * Dot(z, d));
        const V y = d * -1.0f;
        q_ = FromAxes(Cross(y, z), y, z);
        x_ = p2_ + d * cuffpart::kLength[2] + Turn(q_, kMiddle);
        Still();
        wind_ = Wound(turn_);
    }
    // Worked out from a pose as drawn, standing still.
    void Adopt(const Shape& s) {
        const Ends e = EndsOf(s);
        p1_ = Turn(turn_, e.link[0]), p2_ = Turn(turn_, e.link[1]);
        q_ = Unit(turn_ * s.cuff);
        x_ = Turn(turn_, e.hole) + Turn(q_, kMiddle);
        Still();
        const float w = Wound(turn_);
        wind_ = w + 6.2831853f * std::round((wind_ - w) / 6.2831853f);
        shape_ = s;
        asleep_ = false, still_ = 0.0f;
    }
    void Still() { v1_ = v2_ = v_ = w_ = V{}; }

    void Frame(V eye, Q turn, float dt, const Plane* planes, int planeCount) {
        const bool first = !have_ || !std::isfinite(dt) || dt <= 0.0f;
        const V moved = eye - eye_;
        const float same = Close(turn, turn_);
        const Q before = turn_;
        eye_ = eye;
        planeCount_ = planes ? std::min(planeCount, kPlanes) : 0;
        for (int i = 0; i < planeCount_; ++i)
            planes_[i] = planes[i];
        nearCount_ = 0;
        if (!have_) {
            Hang(turn);
            Settle(dt, true);
            return;
        }
        if (first) {  // (the same moment asked again: as it was, with the arm)
            Carry(turn, same);
            Settle(0.0f, true);
            return;
        }
        turn_ = turn;
        if (Length(moved) > kJump || Length(moved) > kJumpSpeed * dt || same < 0.5f || dt > kLongGap) {
            turn_ = before;
            Carry(turn, same);
            told.carried = true;
            Settle(dt, true);
            return;
        }
        const V speed = moved * (1.0f / dt);
        V pull = haveSpeed_ ? (speed - eyeSpeed_) * (1.0f / dt) : V{};
        eyeSpeed_ = speed, haveSpeed_ = true;
        if (const float p = Length(pull); p > kMostPull)
            pull = pull * (kMostPull / p);
        if ((planeCount_ > 0) != (planesWas_ > 0)) {  // (a gun there at once, or gone: eased, never thrown)
            soft_ = 0.15f;
            asleep_ = false, still_ = 0.0f;
        }
        planesWas_ = planeCount_;
        soft_ = std::max(0.0f, soft_ - dt);
        if (asleep_) {
            stirred_ = stirred_ * 0.9f + pull * dt;
            // The arm turned under it: it hangs on as it hung in the room (its links and its cuff were worked out there), so what's drawn is turned back by as much.
            const Q back = Unit(Back(turn) * before);
            for (V& w : shown_.way)
                w = Unit(Turn(back, w));
            shown_.cuff = Unit(back * shown_.cuff);
            if (Length(stirred_) < 0.05f && !Roused(turn)) {
                told.asleep = true, told.lies = touching_;
                Settle(dt, false);
                return;
            }
            asleep_ = false, still_ = 0.0f;
        }
        Steps(before, turn, dt, pull);
        // The hand itself still (its pull and its turn), since when: what's left of the swing dies out sooner (at rest within a second and a half of the hand).
        calm_ = Length(pull) < 1.5f && Close(before, turn) > 0.99999f ? calm_ + dt : 0.0f;
        const float quiet = std::max({Length(v1_), Length(v2_), Length(v_), Length(w_) * 0.05f});
        if (quiet < 0.03f) {
            still_ += dt;
            if (still_ > 0.3f) {
                asleep_ = true, sleptAt_ = turn, stirred_ = V{}, sleptDeep_ = -1.0f;
                Still();
            }
        } else {
            still_ = 0.0f;
        }
        Settle(dt, false);
    }
    // Asleep, the arm turned since: far enough to be worked out again. What it lies on moves away or into it: a sixth of a degree, half a millimetre at the cuff's
    // far end. Hanging free it's only looked at whether the arm has come to it, and past two degrees again.
    bool Roused(Q turn) {
        const Q r = turn * Back(sleptAt_);
        const float off = 2.0f * std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z);
        if (off < 0.0005f && !planeCount_)  // (the gun may move and the arm not)
            return false;
        if (off > (touching_ ? 0.003f : 0.04f))
            return true;
        const V c = Turn(Back(turn), x_);
        Near(c, c, 0.0f, 0.0f);
        const float deep = Deep(shown_, false);
        if (sleptDeep_ < 0.0f)
            sleptDeep_ = deep;
        return deep > sleptDeep_ + 0.0005f;
    }
    // Along with the arm whole, standing still on it.
    void Carry(Q turn, float same) {
        if (same < 0.92f) {
            const Q r = turn * Back(turn_);
            p1_ = Turn(r, p1_), p2_ = Turn(r, p2_), x_ = Turn(r, x_), q_ = Unit(r * q_);
        }
        const Q before = turn_;
        turn_ = turn;
        Still();
        haveSpeed_ = false, asleep_ = false, still_ = 0.0f;
        if (same >= 0.92f && haveShown_) {  // (kept as it hung in the room; but not into the arm, turned meanwhile: along with it then)
            Shape s;
            Take(s);
            if (Deep(s, true) > kDeepest) {
                turn_ = before;
                Take(s);
                turn_ = turn;
                Adopt(s);
            }
        }
    }

    void Near(V from, V to, float dt, float turned) {
        const V c = (from + to) * 0.5f + eyeIn_;
        const float reach = kReach + 0.0135f + (Length(v_) + Length(w_) * 0.05f) * dt + turned * 0.15f;
        nearCount_ = 0;
        for (int i = 0; i < shapes_.count; ++i) {
            const V e = shapes_.ball[i].at - c;
            const float r = reach + shapes_.ball[i].r;
            if (Dot(e, e) < r * r)
                near_[nearCount_++] = i;
        }
        told.near_ = nearCount_;
    }

    void Steps(Q from, Q to, float dt, V pull) {
        const int n = std::clamp(static_cast<int>(std::ceil(dt / step - 1e-3f)), 1, kMostSteps);
        const float h = dt / static_cast<float>(n);
        Near(Turn(Back(from), x_), Turn(Back(to), x_), dt, std::acos(std::min(1.0f, Close(from, to))));
        const V a = (V{0.0f, -kGravity, 0.0f} - pull) * h;
        const float calm = std::clamp((calm_ - kCalmFrom) / kCalmOver, 0.0f, 1.0f), more = 1.0f + kCalm * calm, less = 1.0f - kEased * calm, drySpin = kDrySpin * more;
        const float keepFree = std::exp(-(kAir + kCalmAir * calm) * h), keepLies = std::exp(-kAir * h), keepSpin = std::exp(-kAirSpin * h), touched = std::exp(-kTouchDrag * h);
        for (int s = 1; s <= n; ++s) {
            const Q turn = Between(from, to, static_cast<float>(s) / static_cast<float>(n));
            v1_ = v1_ + a, v2_ = v2_ + a, v_ = v_ + a;
            o1_ = p1_, o2_ = p2_, ox_ = x_, oq_ = q_;
            p1_ = p1_ + v1_ * h, p2_ = p2_ + v2_ * h, x_ = x_ + v_ * h, q_ = Turned(q_, w_ * h);
            Chain();
            Chain();
            Bends();
            Winding(turn, h);
            bool any = false;
            for (int k = 0; k < nearCount_; ++k)
                ballAt_[k] = Turn(turn, shapes_.ball[near_[k]].at - eyeIn_);
            for (int r = 0; r < kRounds; ++r) {
                hits_ = 0;
                Touches(h);
                any = any || hits_ > 0;
                Chain();
                if (hits_ == 0)
                    break;
            }
            touching_ = told.lies = any;
            const float ih = 1.0f / h;
            v1_ = (p1_ - o1_) * ih, v2_ = (p2_ - o2_) * ih, v_ = (x_ - ox_) * ih;
            const Q dq = q_ * Back(oq_);
            w_ = V{dq.x, dq.y, dq.z} * ((dq.w < 0.0f ? -2.0f : 2.0f) * ih);
            const float keep = any ? keepLies : keepFree, dry = this->dry * (any ? more : less), drySwing = kDrySpin * (any ? more : less);
            Slow(v1_, keep, dry * h), Slow(v2_, keep, dry * h), Slow(v_, keep, dry * h);
            // (Turning about the chain, its own; swinging, the air's.)
            const V up = Unit(p2_);
            float about = Dot(w_, up);
            V swing = w_ - up * about;
            swing = swing * (keep * std::max(0.0f, 1.0f - drySwing * h / std::max(Length(swing), 1e-5f)));
            about *= keepSpin;
            about = about > 0.0f ? std::max(0.0f, about - drySpin * h) : std::min(0.0f, about + drySpin * h);
            w_ = swing + up * about;
            if (soft_ > 0.0f)
                Still();
            if (any)
                v1_ = v1_ * touched, v2_ = v2_ * touched, v_ = v_ * touched, w_ = w_ * touched;
            const float spin = Length(w_);
            told.spin = std::max(told.spin, spin);
            if (spin > 40.0f)
                w_ = w_ * (40.0f / spin);
            Most(v1_), Most(v2_), Most(v_);
            ++told.steps;
        }
        const V hole = Hole();
        told.stretch = std::max({std::fabs(Length(p1_) / cuffpart::kLength[0] - 1.0f), std::fabs(Length(p2_ - p1_) / cuffpart::kLength[1] - 1.0f),
                                 std::fabs(Length(hole - p2_) / cuffpart::kLength[2] - 1.0f)});
    }
    static void Slow(V& v, float keep, float dry) {
        v = v * keep;
        v = v * std::max(0.0f, 1.0f - dry / std::max(Length(v), 1e-6f));
    }
    static void Most(V& v) {
        if (const float l = Length(v); l > 12.0f)
            v = v * (12.0f / l);
    }
    static Q Turned(Q a, V d) {
        const Q s = Q{0.0f, d.x * 0.5f, d.y * 0.5f, d.z * 0.5f} * a;
        return Unit(Q{a.w + s.w, a.x + s.x, a.y + s.y, a.z + s.z});
    }
    V Spun(V t) const {
        const V b = Turn(Back(q_), t);
        return Turn(q_, V{b.x / (kSpin[0] * kCuffKg), b.y / (kSpin[1] * kCuffKg), b.z / (kSpin[2] * kCuffKg)});
    }
    // The three lengths at once: the eye to the first link's end, to the second's, to the cuff's hole.
    void Chain() {
        constexpr float wl = 1.0f / kLinkKg;
        const V hole = Hole();
        V n0 = p1_, n1 = p2_ - p1_, n2 = hole - p2_;
        const float l0 = Length(n0), l1 = Length(n1), l2 = Length(n2);
        if (l0 < 1e-6f || l1 < 1e-6f || l2 < 1e-6f)
            return;
        n0 = n0 * (1.0f / l0), n1 = n1 * (1.0f / l1), n2 = n2 * (1.0f / l2);
        const V rn = Cross(hole - x_, n2), spun = Spun(rn);
        const float wb = 1.0f / kCuffKg + Dot(rn, spun);
        const float a0 = wl, b0 = -wl * Dot(n0, n1), b1 = -wl * Dot(n1, n2);
        float a1 = 2.0f * wl, a2 = wl + wb;
        const float c0 = l0 - cuffpart::kLength[0];
        float c1 = l1 - cuffpart::kLength[1], c2 = l2 - cuffpart::kLength[2];
        float m = b0 / a0;
        a1 -= m * b0, c1 -= m * c0;
        m = b1 / a1;
        a2 -= m * b1, c2 -= m * c1;
        const float t2 = c2 / a2, t1 = (c1 - b1 * t2) / a1, t0 = (c0 - b0 * t1) / a0;
        p1_ = p1_ - n0 * (wl * t0) + n1 * (wl * t1);
        p2_ = p2_ - n1 * (wl * t1) + n2 * (wl * t2);
        x_ = x_ - n2 * (t2 / kCuffKg);
        q_ = Turned(q_, spun * -t2);
    }
    // No piece folds back on the one before it (past 100 degrees): eased open, its place alone, no speed from it.
    void Bends() {
        constexpr float kShare = 0.2f, kCos = -0.17365f;  // (100 degrees)
        static const float most[3] = {
            std::sqrt(cuffpart::kLength[0] * cuffpart::kLength[0] + cuffpart::kLength[1] * cuffpart::kLength[1] + 2.0f * kCos * cuffpart::kLength[0] * cuffpart::kLength[1]),
            std::sqrt(cuffpart::kLength[1] * cuffpart::kLength[1] + cuffpart::kLength[2] * cuffpart::kLength[2] + 2.0f * kCos * cuffpart::kLength[1] * cuffpart::kLength[2]),
            std::sqrt(cuffpart::kLength[2] * cuffpart::kLength[2] + Dot(kDisc[0], kDisc[0]) + 2.0f * kCos * cuffpart::kLength[2] * Length(kDisc[0]))};
        float l = Length(p2_);
        if (l < most[0] && l > 1e-6f) {
            const V d = p2_ * ((most[0] - l) / l * kShare);
            p2_ = p2_ + d, o2_ = o2_ + d;
        }
        V e = Hole() - p1_;
        l = Length(e);
        if (l < most[1] && l > 1e-6f) {
            const V d = e * ((most[1] - l) / l * -kShare);
            p1_ = p1_ + d, o1_ = o1_ + d;
        }
        const V c = x_ + Turn(q_, kDisc[0] - kMiddle);
        e = c - p2_;
        l = Length(e);
        if (l < most[2] && l > 1e-6f)
            Push(c, e * (1.0f / l), (most[2] - l) * kShare, 0.0f);
    }
    // How far the cuff is wound against the ring, about the chain (the third axis carried down it: Pieces has the same).
    float Wound(Q turn) {
        V n = Turn(turn, V{0.0f, 0.0f, 1.0f}), a = Unit(Turn(turn, kOutward)), b = Unit(p1_);
        n = Bent(a, b, n), a = b, b = Unit(p2_ - p1_);
        n = Bent(a, b, n), a = b, b = Unit(Hole() - p2_);
        n = Bent(a, b, n);
        down_ = Turn(q_, V{0.0f, -1.0f, 0.0f});
        n = Bent(b, down_, n);
        n = n - down_ * Dot(n, down_);
        const V mine = Turn(q_, V{0.0f, 0.0f, 1.0f});
        return std::atan2(Dot(Cross(n, mine), down_), Dot(n, mine));
    }
    void Winding(Q turn, float h) {
        float d = Wound(turn) - wind_;
        d -= 6.2831853f * std::round(d / 6.2831853f);
        wind_ += d;
        const float over = std::fabs(wind_) - kMostWind;
        if (over <= 0.0f)
            return;
        const float m = std::min(over, 15.0f * h) * (wind_ < 0.0f ? -1.0f : 1.0f);
        const Q r = About(down_, -m);
        const V hole = Hole();
        x_ = hole + Turn(r, x_ - hole);
        q_ = Unit(r * q_);
        wind_ -= m;
    }

    // Moved out by c along n at the cuff's point: as much of it as stop counts in its speed, the rest is its place alone.
    void Push(V at, V n, float c, float stop) {
        const V r = at - x_, rn = Cross(r, n), spun = Spun(rn);
        const float l = c / (1.0f / kCuffKg + Dot(rn, spun));
        const V d = n * (l / kCuffKg);
        x_ = x_ + d;
        q_ = Turned(q_, spun * l);
        const float rest = 1.0f - std::min(1.0f, stop / c);
        if (rest > 0.0f) {
            ox_ = ox_ + d * rest;
            oq_ = Turned(oq_, spun * (l * rest));
        }
    }
    void Touches(float h) {
        for (int k = 0; k < planeCount_; ++k) {
            const Plane& p = planes_[k];
            Flat(p1_, o1_, p, h), Flat(p2_, o2_, p, h);
            V at;
            float d;
            for (int i = 0; i < 2; ++i)
                if (InPlane(i, x_, q_, p.at, p.out, at, d))
                    Touch(at, p.out, d, h, p.steel);
        }
        V middle[2] = {Middle(0), Middle(1)};
        for (int k = 0; k < nearCount_; ++k) {
            const Ball& b = shapes_.ball[near_[k]];
            const V c = ballAt_[k];
            if (Dot(c, c) <= (b.r + 0.06f) * (b.r + 0.06f))
                Round(p1_, o1_, c, b.r + kLinkRound, h), Round(p2_, o2_, c, b.r + kLinkRound, h);
            for (int i = 0; i < 2; ++i) {
                const V e = c - middle[i];
                const float reach = b.r + kDiscRound[i] + kEdge;
                V at, n;
                float d;
                if (Dot(e, e) < reach * reach && OnDisc(i, x_, q_, c, b.r, at, n, d)) {
                    Touch(at, n, d, h, b.steel);
                    middle[0] = Middle(0), middle[1] = Middle(1);
                }
            }
        }
    }
    V Middle(int i) const { return x_ + Turn(q_, kDisc[i] - kMiddle); }
    void Round(V& p, V& o, V c, float r, float h) {
        const V e = p - c;
        const float dd = Dot(e, e);
        if (dd >= r * r || dd < 1e-10f)
            return;
        const float l = std::sqrt(dd);
        Out(p, o, e * (1.0f / l), r - l, h);
    }
    void Flat(V& p, V& o, const Plane& plane, float h) {
        const float d = kLinkRound - Dot(p - plane.at, plane.out);
        if (d > 0.0f && d < 0.03f)
            Out(p, o, plane.out, d, h);
    }
    void Out(V& p, V& o, V n, float d, float h) {
        ++hits_;
        const float came = std::max(0.0f, -Dot(p - o, n)), stop = std::min(d, came);
        d = std::min(d, came + kEase * h);
        p = p + n * d;
        o = o + n * (d - stop);
    }
    // Where a ball (c, r) is deepest in one of the cuff's rounds, the cuff's middle at x, turned q.
    static bool OnDisc(int i, V x, Q q, V c, float r, V& at, V& n, float& d) {
        const V l = Turn(Back(q), c - x) + kMiddle - kDisc[i];
        const float rho2 = l.x * l.x + l.y * l.y;
        V o{l.x, l.y, 0.0f};
        if (rho2 > kDiscRound[i] * kDiscRound[i])
            o = o * (kDiscRound[i] / std::sqrt(rho2));
        const V e = l - o;
        const float rr = r + kEdge, dd = Dot(e, e);
        if (dd >= rr * rr)
            return false;
        const float len = std::sqrt(dd);
        d = rr - len;
        at = x + Turn(q, o + kDisc[i] - kMiddle);
        n = Turn(q, len > 1e-5f ? e * (-1.0f / len) : V{0.0f, 0.0f, l.z >= 0.0f ? -1.0f : 1.0f});
        return true;
    }
    // ... and where one of the rounds is deepest under a plane (not past 3 cm: a plane speaks for what's close to it).
    static bool InPlane(int i, V x, Q q, V pa, V pn, V& at, float& d) {
        const V n = Turn(Back(q), pn);
        const float across = std::sqrt(n.x * n.x + n.y * n.y);
        V o{};
        if (across > 1e-4f)
            o = V{-n.x, -n.y, 0.0f} * (kDiscRound[i] / across);
        at = x + Turn(q, o + kDisc[i] - kMiddle);
        d = kEdge - Dot(at - pa, pn);
        return d > 0.0f && d < 0.03f;
    }
    void Touch(V at, V n, float d, float h, bool steel) {
        ++hits_;
        const V r = at - x_;
        const float hit = -Dot(v_ + Cross(w_, r), n);
        if (steel)
            told.clink = std::max(told.clink, hit);
        const V moved = at - (ox_ + Turn(oq_ * Back(q_), r));
        const float came = std::max(0.0f, -Dot(moved, n)), all = std::min(d, came + kEase * h);
        if (all <= 0.0f)
            return;
        Push(at, n, all, came);
        const V along = moved - n * Dot(moved, n);
        if (const float l = Length(along); l > 1e-7f) {
            const float m = std::min(l, 0.35f * std::min(all, came) + 0.05f * std::min(all, 0.001f));
            if (m > 1e-8f)
                Push(at, along * (-1.0f / l), m, m);
        }
    }

    void Take(Shape& s) const {
        const Q back = Back(turn_);
        s.way[0] = Unit(Turn(back, p1_)), s.way[1] = Unit(Turn(back, p2_ - p1_)), s.way[2] = Unit(Turn(back, Hole() - p2_));
        s.cuff = Unit(back * q_);
    }
    // The pose to be drawn from the worked-out one.
    void Settle(float dt, bool carried) {
        Take(shape_);
        if (nearCount_ == 0 && (carried || told.asleep)) {  // (nothing looked for this picture: what's close, for the last look)
            const V c = Turn(Back(turn_), x_);
            Near(c, c, 0.0f, 0.0f);
        }
        if (told.asleep && holding_ <= 0.0f)
            return;  // (asleep: as it was drawn)
        // Turned about its hole out of what it's still in.
        for (int round = 0; round < 2 && (nearCount_ > 0 || planeCount_ > 0); ++round) {
            const Ends e = EndsOf(shape_);
            const V middle = e.hole + Turn(shape_.cuff, kMiddle);
            float deepest = 0.001f, d;
            V at, n, atDeepest, out;
            for (int k = 0; k < nearCount_ && near_[k] < shapes_.own; ++k) {
                const Ball& b = shapes_.ball[near_[k]];
                for (int i = 0; i < 2; ++i)
                    if (OnDisc(i, middle, shape_.cuff, b.at - eyeIn_, b.r, at, n, d) && d > deepest)
                        deepest = d, out = n, atDeepest = at;
            }
            for (int k = 0; k < planeCount_; ++k) {
                const V pa = Turn(Back(turn_), planes_[k].at), pn = Turn(Back(turn_), planes_[k].out);
                for (int i = 0; i < 2; ++i)
                    if (InPlane(i, middle, shape_.cuff, pa, pn, at, d) && d > deepest)
                        deepest = d, out = pn, atDeepest = at;
            }
            if (deepest <= 0.001f)
                break;
            const V axis = Cross(atDeepest - e.hole, out);
            const float l = Length(axis);
            if (l < 1e-4f)
                break;
            shape_.cuff = Unit(About(axis, std::min(0.25f, (deepest - 0.0005f) / l)) * shape_.cuff);
        }
        const float deep = Deep(shape_, false);
        if (!haveShown_ || told.afresh) {
            shown_ = shape_, haveShown_ = true, holding_ = 0.0f, told.deep = deep;
            return;
        }
        float share = 1.0f;
        if (holding_ > 0.0f) {
            share = dt >= holding_ ? 1.0f : std::max(0.0f, dt / holding_);
            holding_ -= dt;
        }
        Shape next = share >= 1.0f ? shape_ : Blend(shown_, shape_, share);
        float now = share >= 1.0f ? deep : Deep(next, true);  // (every shape looked at: what's close was looked for where it was worked out)
        if (now > kDeepest) {
            // As far from the last pose drawn as stays clear, by halves; that one no longer clear itself (the hand closed on it): the less deep of the two.
            told.held = true;
            holding_ = kBackOver;
            const Shape last = shown_;
            const float was = Deep(last, true);
            if (was <= kDeepest) {
                float low = 0.0f, high = share;
                next = last, now = was;
                for (int i = 0; i < 5; ++i) {
                    const float t = (low + high) * 0.5f;
                    const Shape s = Blend(last, shape_, t);
                    const float at = Deep(s, true);
                    if (at <= kDeepest)
                        low = t, next = s, now = at;
                    else
                        high = t;
                }
            } else if (was < now) {
                next = last, now = was;
            }
        }
        shown_ = next;
        told.deep = now;
        // Worked out far inside something, or stuck in it: on from where it's drawn.
        heldFor_ = told.held ? heldFor_ + dt : 0.0f;
        if (told.held && now <= kDeepest && (deep > 0.006f || heldFor_ > 0.1f)) {
            Adopt(shown_);
            holding_ = heldFor_ = 0.0f;
        }
    }
    bool haveShown_ = false;
    V handSlept_[kHandBalls], otherSlept_[kHandBalls];
};

}  // namespace cuffswing
