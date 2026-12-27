#include "cabinhands.h"

// The gloves and arms of the tank's cabin (docs/research/tank-cabin.md, "The hands"). A hand is where its grip pose puts it, by the same line-up as every tracked
// hand of the mod's (cabinholds.h), its fingers bent by handpose.h: the free hand's by grip and trigger (hands.cpp's SeatHandsStep has the same rule), a hold's
// own by how far it is closed. The arm is solved from the hand and the head alone, nothing kept from picture to picture: the same hand is the same arm, however it
// came there, and near hands have near arms (cabinhandstest leads them through the cabin). Lengths, joints and the wrist's range are armik.h's.

#include <algorithm>
#include <cmath>
#include <cstring>

#include "armik.h"
#include "cabinholds.h"
#include "cabinplaces.h"
#include "handpose.h"
#include "seathands.h"

namespace cabinhands {
namespace {

using cabin::Pose;
using cabin::V3;

constexpr float kDeg = 3.14159265f / 180.0f;

V3 operator+(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(const V3& a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Length(const V3& a) { return std::sqrt(Dot(a, a)); }
V3 Unit(const V3& a, const V3& otherwise) {
    const float n = Length(a);
    return n > 1e-6f ? a * (1.0f / n) : otherwise;
}
float Smooth(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
bool Finite(const Pose& p) {
    return std::isfinite(p.q.x) && std::isfinite(p.q.y) && std::isfinite(p.q.z) && std::isfinite(p.q.w) && std::isfinite(p.p.x) && std::isfinite(p.p.y) && std::isfinite(p.p.z);
}

// 3x4, rows: rotation | translation.
struct Place {
    float m[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    V3 Turn(const V3& v) const { return {m[0] * v.x + m[1] * v.y + m[2] * v.z, m[4] * v.x + m[5] * v.y + m[6] * v.z, m[8] * v.x + m[9] * v.y + m[10] * v.z}; }
    V3 At(const V3& v) const { return Turn(v) + V3{m[3], m[7], m[11]}; }
    V3 TurnBack(const V3& v) const { return {m[0] * v.x + m[4] * v.y + m[8] * v.z, m[1] * v.x + m[5] * v.y + m[9] * v.z, m[2] * v.x + m[6] * v.y + m[10] * v.z}; }
};
Place operator*(const Place& a, const Place& b) {  // first b, then a
    Place o;
    seathands::Compose(a.m, b.m, o.m);
    return o;
}
Place Back(const Place& a) {
    Place o;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            o.m[i * 4 + j] = a.m[j * 4 + i];
    const V3 p = o.Turn({a.m[3], a.m[7], a.m[11]});
    o.m[3] = -p.x, o.m[7] = -p.y, o.m[11] = -p.z;
    return o;
}
Place Of(const Pose& p) {
    float x = p.q.x, y = p.q.y, z = p.q.z, w = p.q.w;
    const float n = std::sqrt(x * x + y * y + z * z + w * w);
    if (n > 1e-6f)
        x /= n, y /= n, z /= n, w /= n;
    else
        x = y = z = 0.0f, w = 1.0f;
    Place o;
    const float r[12] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), p.p.x,
                         2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), p.p.y,
                         2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y), p.p.z};
    std::memcpy(o.m, r, sizeof(r));
    return o;
}
Pose AsPose(const Place& a) {
    const float* m = a.m;
    const float t[4] = {m[0] + m[5] + m[10], m[0] - m[5] - m[10], m[5] - m[0] - m[10], m[10] - m[0] - m[5]};
    const int k = static_cast<int>(std::max_element(t, t + 4) - t);
    const float s = 2.0f * std::sqrt(std::max(1.0f + t[k], 1e-9f));
    Pose o;
    if (k == 0)
        o.q = {(m[9] - m[6]) / s, (m[2] - m[8]) / s, (m[4] - m[1]) / s, 0.25f * s};
    else if (k == 1)
        o.q = {0.25f * s, (m[1] + m[4]) / s, (m[2] + m[8]) / s, (m[9] - m[6]) / s};
    else if (k == 2)
        o.q = {(m[1] + m[4]) / s, 0.25f * s, (m[6] + m[9]) / s, (m[2] - m[8]) / s};
    else
        o.q = {(m[2] + m[8]) / s, (m[6] + m[9]) / s, 0.25f * s, (m[4] - m[1]) / s};
    const float n = std::sqrt(o.q.x * o.q.x + o.q.y * o.q.y + o.q.z * o.q.z + o.q.w * o.q.w);
    o.q = {o.q.x / n, o.q.y / n, o.q.z / n, o.q.w / n};
    o.p = {m[3], m[7], m[11]};
    return o;
}
// The rows as they are written down (a few digits, or his own of grip.txt), made a true turn and place.
Place Rigid(const float* rows) {
    Place o;
    V3 x = Unit({rows[0], rows[4], rows[8]}, {1, 0, 0}), y = {rows[1], rows[5], rows[9]};
    y = Unit(y - x * Dot(x, y), {0, 1, 0});
    const V3 z = Cross(x, y);
    const float r[12] = {x.x, y.x, z.x, rows[3], x.y, y.y, z.y, rows[7], x.z, y.z, z.z, rows[11]};
    std::memcpy(o.m, r, sizeof(r));
    return o;
}
Place Mirrored(const Place& a) {  // the other hand's
    Place o;
    handpose::Mirror(a.m, o.m);
    return o;
}
Place Sided(const Place& a, int side) { return side == cabin::kRight ? Mirrored(a) : a; }

Place& LineUp() {
    static Place s_left = Rigid(cabinholds::kLineUp);
    return s_left;
}

// v turned as the shortest turn from the unit a to the unit b turns it.
V3 Carried(const V3& v, const V3& a, const V3& b) {
    const V3 h = a + b;
    const float c = 1.0f + Dot(a, b);
    if (c < 1e-4f)  // (right round: any way is as short)
        return v;
    return v - h * (Dot(v, h) / c) + b * (2.0f * Dot(v, a));
}
V3 Turned(const V3& v, const V3& axis, float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    return v * c + Cross(axis, v) * s + axis * (Dot(axis, v) * (1.0f - c));
}
// The turn that takes the frame {a, n, a x n} (units, square to each other) onto {b, about, b x about}, with the point `from` landing on `to`.
Place Onto(const V3& a, const V3& n, const V3& b, const V3& about, const V3& from, const V3& to) {
    const V3 m = Unit(about - b * Dot(about, b), about), s = Cross(a, n), t = Cross(b, m);
    const float *af = &a.x, *nf = &n.x, *sf = &s.x, *bt = &b.x, *mt = &m.x, *tt = &t.x;
    Place o;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            o.m[i * 4 + j] = bt[i] * af[j] + mt[i] * nf[j] + tt[i] * sf[j];
    const V3 at = to - o.Turn(from);
    o.m[3] = at.x, o.m[7] = at.y, o.m[11] = at.z;
    return o;
}

// ---------------------------------------------------------------- the body under the head

struct Body {
    V3 neck, right, back;
};
Body BodyOf(const Pose& head) {
    // pouch.cpp's neck under the eyes; the body turns with the head only past kFree of its turn, all of it by the time he looks straight behind him.
    constexpr V3 kNeck = {0.0f, -0.075f, 0.08f};
    constexpr float kFree = 35.0f * kDeg, kHalf = 180.0f * kDeg;
    const Place h = Of(Finite(head) ? head : Pose{{}, cabinplaces::kSeatEye});
    const V3 ahead = h.Turn({0, 0, -1}), up = h.Turn({0, 1, 0});
    // (Looking down the way ahead is the crown's, looking up the chin's: the two together never vanish.)
    const float yaw = std::atan2(-(ahead.x - up.x * ahead.y), -(ahead.z - up.z * ahead.y));
    const float turned = std::copysign(std::max(0.0f, std::fabs(yaw) - kFree) * (kHalf / (kHalf - kFree)), yaw);
    Body b;
    b.neck = h.At(kNeck);
    b.right = {std::cos(turned), 0.0f, -std::sin(turned)}, b.back = {std::sin(turned), 0.0f, std::cos(turned)};
    return b;
}

// ---------------------------------------------------------------- one arm

// The wrist's range as armik.h has it (degrees: towards the palm, the back, the thumb, the little finger).
constexpr float kFlex = 70.0f, kExt = 65.0f, kRadial = 25.0f, kUlnar = 40.0f;
constexpr float kTwistMost = 100.0f * kDeg;  // the hand's twist about the forearm, from its thumb up (the palm down is 80 one way, up 80 the other)

// Where the elbow is at ease, in degrees about the line from the shoulder to the hand (0 straight under it, + outwards), how readily it goes inwards and outwards from
// there, and the ways that are weighed. What a wrist at the end of its range and a twisted forearm count against that.
constexpr float kEase = 15.0f, kInner = 25.0f, kOuter = 45.0f, kFrom = -60.0f, kTo = 165.0f;
constexpr float kWrist = 1.5f, kWristSoft = 0.2f, kTwist = 2.0f;

struct Arm {
    Place part[5];   // seathands.h's forearm parts: the elbow end, twist A, twist B, the upper arm, the collar
};

// The steel at the gunner's right: how far right the middle of an arm in its sleeve may be there (measured in the tank's mesh, 8.5 cm before it: the wall beside him
// leans out downwards, behind his seat it comes in, and above the stick there's a box on it).
float RightMost(const V3& at) {
    const float beside = 1.009f + 0.2135f * (2.12f - at.y), behind = 0.990f + 0.13f * (1.90f - at.y) - 0.60f * (at.z - 0.70f);
    const float box = Smooth((0.23f - std::fabs(at.y - 1.875f)) / 0.07f) * Smooth((0.20f - std::fabs(at.z - 0.42f)) / 0.07f);
    const float wall = std::min(beside, behind);
    return wall + std::min(0.0f, 0.985f - wall) * box - 0.085f;
}

float SoftPlus(float x) { return x > 20.0f ? x : std::log1p(std::exp(x)); }

// The arm's fixed things, in the bind pose.
struct Bind {
    V3 S, E, W, u, f, n, across, palm;  // the joints; the upper arm's way, the forearm's, the elbow's hinge; the hand's axes square to the forearm
};
Bind BindOf(int side) {
    const float sx = side == cabin::kRight ? -1.0f : 1.0f;  // (the left glove is at x > 0 of its bind space)
    const auto at = [sx](const float* p) { return V3{p[0] * sx, p[1], p[2]}; };
    Bind b;
    b.S = at(armik::kShoulder), b.E = at(armik::kElbow), b.W = at(armik::kWrist);
    b.u = Unit(b.E - b.S, {0, -1, 0}), b.f = Unit(b.W - b.E, {0, 0, 1}), b.n = Unit(Cross(b.u, b.f), {1, 0, 0});
    b.across = at(armik::kAcross), b.palm = at(armik::kPalm);
    b.across = Unit(b.across - b.f * Dot(b.across, b.f), {1, 0, 0});
    b.palm = b.palm - b.f * Dot(b.palm, b.f), b.palm = Unit(b.palm - b.across * Dot(b.palm, b.across), {0, 1, 0});
    return b;
}
// How far the wrist is bent when the forearm comes from `fore`: the bend (radians), and what of it is the most it can that way.
void Wrist(const Bind& b, const Place& glove, const V3& fore, float& bend, float& most) {
    const V3 u = glove.TurnBack(fore);
    const float fl = -Dot(u, b.palm), ul = -Dot(u, b.across), beside = std::sqrt(fl * fl + ul * ul);
    bend = std::atan2(beside, Dot(u, b.f)), most = kFlex * kDeg;
    if (beside > 1e-5f) {
        const float cx = fl / beside / ((fl >= 0 ? kFlex : kExt) * kDeg), cy = ul / beside / ((ul >= 0 ? kUlnar : kRadial) * kDeg);
        most = 1.0f / std::sqrt(cx * cx + cy * cy);
    }
}
// The hand's twist about the forearm from the elbow's hinge.
float Twist(const V3& hinge, const V3& handHinge, const V3& fore) { return std::atan2(Dot(Cross(hinge, handHinge), fore), Dot(hinge, handHinge)); }

Arm ArmOf(const Place& glove, int side, const Body& body) {
    const Bind b = BindOf(side);
    constexpr float kUpper = armik::kUpper, kFore = armik::kFore;
    const V3 up = {0, 1, 0}, out = body.right * (side == cabin::kRight ? 1.0f : -1.0f);
    V3 shoulder = body.neck + out * 0.164f - up * 0.16f + body.back * 0.02f;  // hands.cpp's g_shoulder
    if (side == cabin::kRight)
        shoulder.x = std::min(shoulder.x, RightMost(shoulder));
    const V3 wrist = glove.At(b.W), straight = glove.Turn(b.f), handHinge = glove.Turn(b.n);  // (straight: the forearm's way with the wrist straight)

    // A hand close to its shoulder: the shoulder gives way backwards, the more the higher the hand is (on the monitor's handles with the monitor near, the elbow
    // of an arm folded up would be far ahead, in the panel).
    V3 line = wrist - shoulder;
    {
        const float d = Length(line), least = 0.20f + 0.14f * Smooth((line.y + 0.10f) / 0.18f), soft = 0.03f;
        const float want = least + soft * SoftPlus((d - least) / soft), e = std::max(0.0f, want * want - d * d), behind = std::fabs(Dot(line, body.back));
        shoulder = shoulder + body.back * (e / (std::sqrt(behind * behind + e) + behind + 1e-6f));
        line = wrist - shoulder;
    }
    // The triangle of the two bones; out of reach it is straight, and from kSoft before that the shoulder begins to come along (a straight arm's elbow would leap
    // aside with the first millimetre the hand comes back).
    constexpr float kSoft = 0.03f, kLong = kUpper + kFore - kSoft;
    const float d = Length(line);
    const V3 way = Unit(line, straight);
    const float dc = d > kLong ? kLong + kSoft * (1.0f - std::exp(-(d - kLong) / kSoft)) : std::max(d, kUpper - kFore + 0.02f);
    const float along = (kUpper * kUpper - kFore * kFore + dc * dc) / (2.0f * dc), off = std::sqrt(std::max(0.0f, kUpper * kUpper - along * along));
    shoulder = wrist - way * dc;

    // Which way the elbow is off that line. At ease: for a hand ahead and a little down it is down and a little out; for any other hand that way carried along by
    // the shortest turn between the two lines (behind for a hand hanging down, ahead for one held up, down and back for one held out to the side).
    const V3 rest = Unit(up * -0.45f - body.back * 0.89f, {0, 0, -1}), down = Unit(up * -0.89f + body.back * 0.45f, {0, -1, 0});
    V3 ease = Carried(down, rest, way);
    ease = Unit(ease - way * Dot(ease, way), Unit(Cross(way, {1, 0, 0}), {0, 0, 1}));
    const V3 aside = Cross(way, ease) * (side == cabin::kRight ? -1.0f : 1.0f);  // outwards
    // The hand says more: how the wrist is bent and the forearm twisted with the elbow there. Every way from a little inwards to well up outside is weighed by how
    // much at ease the arm is with it, and the elbow goes to their middle: near hands have near arms, whatever the hand does, and nothing ever leaps from one good
    // way to another.
    float sum = 0.0f, mean = 0.0f, wall = 0.0f;
    for (int i = 0; i <= 30; ++i) {
        const float a = (kFrom + (kTo - kFrom) * static_cast<float>(i) / 30.0f) * kDeg;
        const V3 pole = ease * std::cos(a) + aside * std::sin(a), fore = Unit(way * (dc - along) - pole * off, way);
        float bend, most;
        Wrist(b, glove, fore, bend, most);
        const float part = bend / most, turn = a / kDeg - kEase, wide = turn < 0.0f ? kInner : kOuter;
        const float twist = Twist(Cross(pole, way), Carried(handHinge, straight, fore), fore);
        float cost = 0.5f * turn * turn / (wide * wide) + kWrist * part * part / (1.0f + kWristSoft * part) + kTwist * (1.0f - std::cos(twist)) * 0.5f * (1.0f + std::cos(bend));
        if (side == cabin::kRight) {  // (nor beyond the wall: it would have to come through it)
            const V3 elbow = shoulder + way * along + pole * off;
            wall = std::max(wall, (elbow.x - RightMost(elbow)) / 0.03f);
            cost += 0.5f * wall * wall;
        }
        const float weight = std::exp(-cost);
        sum += weight, mean += weight * a;
    }
    const float swivel = sum > 1e-20f ? mean / sum : kEase * kDeg;
    V3 pole = ease * std::cos(swivel) + aside * std::sin(swivel);
    if (side == cabin::kRight) {  // the wall: the elbow swung back in till it is clear of it
        const V3 foot = shoulder + way * along, across = Cross(way, pole);
        const float reach = off * std::sqrt(pole.x * pole.x + across.x * across.x), most = RightMost(foot + pole * off) - foot.x;
        if (off * pole.x > most && reach > 1e-4f)  // (its x with the pole turned by a about the line: reach times the cosine of a less where it is the most)
            pole = Turned(pole, way, std::atan2(across.x, pole.x) + std::acos(std::clamp(most / reach, -1.0f, 1.0f)));
    }
    const V3 hinge = Cross(pole, way), lower = Unit(way * (dc - along) - pole * off, way);

    // The wrist held inside its range: what's still too much the forearm goes along, off the triangle. (A hand turned right round, further than any arm can: less
    // and less of it, or the forearm would leap from one side to the other.)
    V3 fore = lower;
    {
        float bend, most;
        Wrist(b, glove, fore, bend, most);
        const float over = std::max(0.0f, bend - most) * (1.0f - Smooth((bend - 140.0f * kDeg) / (40.0f * kDeg)));
        if (over > 0.0f)
            fore = Turned(fore, Unit(Cross(fore, straight), hinge), over);
    }
    const V3 elbow = wrist - fore * kFore;

    // The upper arm from there to the shoulder, always as long as it is: the shoulder comes along when the elbow is further off, and gives way when it is nearer.
    V3 from = shoulder - elbow;
    const float r = Length(from);
    from = Unit(from + body.back * (1.5f * std::max(0.0f, kUpper * kUpper - r * r) / kUpper), body.back);

    // The elbow's hinge as the two bones have it now (all but straight: the one they were solved with), and the hand's twist about the forearm from it: a third of it
    // at each of the two twist bones, the last at the wrist.
    const V3 u1 = from * -1.0f, bentAt = Cross(u1, fore) + Carried(hinge, lower, fore) * 0.2f;
    const V3 n1 = Unit(bentAt - fore * Dot(bentAt, fore), hinge);
    float twist = Twist(n1, Carried(handHinge, straight, fore), fore);
    twist = std::fabs(twist) <= kTwistMost ? twist : std::copysign(kTwistMost * (1.0f - Smooth((std::fabs(twist) - kTwistMost) / (180.0f * kDeg - kTwistMost))), twist);
    const float bent = std::acos(std::clamp(Dot(fore, straight), -1.0f, 1.0f));
    twist *= 1.0f - Smooth((bent - 125.0f * kDeg) / (45.0f * kDeg));

    Arm a;
    for (int s = 0; s < 3; ++s)
        a.part[s] = Onto(b.f, b.n, fore, Turned(n1, fore, twist * static_cast<float>(s) / 3.0f), b.W, wrist);
    a.part[3] = Onto(b.u, b.n, u1, Unit(n1 - u1 * Dot(n1, u1), n1), b.E, elbow);
    a.part[4] = a.part[3];  // (no chest is drawn: the sleeve ends at the shoulder, whole)
    return a;
}

// ---------------------------------------------------------------- the fingers

float Clamp01(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }  // (0 for a number that is none)

handpose::JointPose Between(const handpose::JointPose& a, const handpose::JointPose& b, float t) {
    static_assert(sizeof(handpose::JointPose) == 22 * sizeof(float), "nothing but angles");
    float x[22], y[22];
    std::memcpy(x, &a, sizeof(x)), std::memcpy(y, &b, sizeof(y));
    for (int i = 0; i < 22; ++i)
        x[i] += (y[i] - x[i]) * t;
    handpose::JointPose o;
    std::memcpy(&o, x, sizeof(x));
    return o;
}
struct Pressed {
    float grip, trigger, thumb;
};
// The left glove's bones of this hand (the right's in its layout).
void Fingers(const cabin::Hand& hand, const Pressed& by, int side, float (*out)[12]) {
    handpose::Fingers f;
    f.curl[0] = by.trigger;
    f.curl[1] = f.curl[2] = f.curl[3] = by.grip;
    f.thumb = by.thumb * (0.6f + 0.4f * by.grip);
    f.spread = 0.7f;
    f.slim = 1.0f;
    float held[5][3][12];
    const float closed = Clamp01(hand.closed);
    if (hand.hold != cabin::Hold::kOpen && closed > 0.0f) {
        const handpose::JointPose pose = hand.hold == cabin::Hold::kStick     ? Between(cabinholds::kStickReady, cabinholds::kStickFingers, by.trigger)
                                         : hand.hold == cabin::Hold::kMonitor ? cabinholds::kHandleFingers
                                                                              : cabinholds::kToyFingers[side];
        float bones[handpose::kBones][12];
        handpose::PoseJoints(pose, 1.0f, bones, 1.0f);
        for (int b = 0; b < handpose::kBones; ++b)
            if (const int g = handpose::FingerOf(b), k = handpose::DepthOf(b); g >= 0 && k > 0)
                std::memcpy(held[g][k - 1], bones[b], sizeof(bones[b]));
        f.held = held, f.heldBy = closed;
    }
    handpose::Pose(f, 1.0f, out);
}

}  // namespace

bool Make(const cabinfile::View& file, Rig& rig, void (*log)(const char*)) {
    rig = Rig{};
    const auto say = [log](const char* line) {
        if (log)
            log(line);
        return false;
    };
    if (!file.base || !file.mesh("arms"))
        return say("Cabin: no arms in the file");
    const int count = static_cast<int>(file.head().bones);
    if (count <= 0 || count > kMostBones)
        return say("Cabin: the arms' bones don't fit");
    rig.count = count;
    for (int i = 0; i < count; ++i) {
        const cabinfile::Bone& b = file.bones()[i];
        std::memcpy(rig.rest[i], b.rest, sizeof(b.rest)), std::memcpy(rig.inverse[i], b.inverse, sizeof(b.inverse));
        rig.parent[i] = b.parent;
        const int number = static_cast<int>(b.spare[0]) - 1;  // the game's skeleton's
        rig.skeleton[i] = number;
        for (int side = 0; side < 2; ++side) {
            const int first = side == cabin::kRight ? 73 : 0;  // (the right arm's bones: the left's numbers and 73)
            const int n = number - first;
            if (n == 50)
                rig.palm[side] = i;
            else if (n == 49)
                rig.wrist[side] = i;
            else if (n == 47)
                rig.elbow[side] = i;
            else if (n == 45)
                rig.shoulder[side] = i;
            const seathands::Part p = seathands::PartOf(number);
            if (p.kind != seathands::Kind::kHand || p.side != side || p.part >= 0)
                continue;
            const int glove = side == cabin::kRight ? handpose::kLeftOfRight[p.glove - handpose::kRightFirst] : p.glove;
            if (const int f = handpose::FingerOf(glove), k = handpose::DepthOf(glove); f >= 0 && k > 0)
                rig.finger[side][f][k - 1] = i;
        }
    }
    for (int side = 0; side < 2; ++side) {
        bool whole = rig.palm[side] >= 0 && rig.wrist[side] >= 0 && rig.elbow[side] >= 0 && rig.shoulder[side] >= 0;
        for (const auto& f : rig.finger[side])
            for (const int bone : f)
                whole = whole && bone > 0;
        if (!whole)
            return say("Cabin: a bone of the arms is missing");
    }
    rig.ready = true;
    return true;
}

void Posed(const Rig& rig, const cabin::Hand (&hand)[2], const cabin::Pose& head, Bones& out, Eased* eased, float seconds) {
    std::memset(out.m, 0, sizeof(out.m));
    out.count = rig.ready ? rig.count : 0;
    out.shown[0] = out.shown[1] = false;
    if (!rig.ready)
        return;
    const Body body = BodyOf(head);
    const V3 up = {0, 1, 0};
    // The file's mesh is the gloves' bind space turned half round about y.
    Place fromFile;
    fromFile.m[0] = -1.0f, fromFile.m[10] = -1.0f;
    float fingers[2][handpose::kBones][12];
    Place glove[2];
    Arm arm[2];
    for (int side = 0; side < 2; ++side) {
        out.shown[side] = hand[side].shown && Finite(hand[side].palm);
        if (eased && !out.shown[side])
            eased->known[side] = false;
        if (!out.shown[side])
            continue;
        glove[side] = Of(hand[side].palm) * Sided(LineUp(), side);
        Pressed by = {Clamp01(hand[side].grip), Clamp01(hand[side].trigger), hand[side].thumb ? 1.0f : 0.0f};
        if (eased) {  // (hands.cpp's 0.35 of the way a picture, at 72 a second)
            const float share = eased->known[side] ? 1.0f - std::pow(0.65f, 72.0f * std::clamp(std::isfinite(seconds) ? seconds : 0.0f, 0.0f, 0.25f)) : 1.0f;
            float* const were[3] = {&eased->grip[side], &eased->trigger[side], &eased->thumb[side]};
            float* const now[3] = {&by.grip, &by.trigger, &by.thumb};
            for (int i = 0; i < 3; ++i)
                *now[i] = *were[i] += (*now[i] - *were[i]) * share;
            eased->known[side] = true;
        }
        Fingers(hand[side], by, side, fingers[side]);
        arm[side] = ArmOf(glove[side], side, body);
    }
    for (int i = 0; i < rig.count; ++i) {
        const seathands::Part p = seathands::PartOf(rig.skeleton[i]);
        const int side = p.side < 0 ? (out.shown[0] ? 0 : 1) : p.side;
        if (!out.shown[side])
            continue;
        Place bone;
        if (p.kind == seathands::Kind::kBody) {  // (the chest, for a sleeve's rim that still hangs on it)
            const V3 at = body.neck - up * 1.6345f - body.back * 0.0196f;  // (the bind pose's neck, armik.h's shoulders from it as hands.cpp's g_shoulder)
            const float r[12] = {-body.right.x, 0, -body.back.x, at.x, 0, 1, 0, at.y, -body.right.z, 0, -body.back.z, at.z};
            std::memcpy(bone.m, r, sizeof(r));
        } else if (p.part >= 0) {
            bone = arm[side].part[p.part];
        } else if (side == cabin::kRight) {
            Place left;
            std::memcpy(left.m, fingers[side][handpose::kLeftOfRight[p.glove - handpose::kRightFirst]], sizeof(left.m));
            bone = glove[side] * Mirrored(left);
        } else {
            Place left;
            std::memcpy(left.m, fingers[side][p.glove], sizeof(left.m));
            bone = glove[side] * left;
        }
        const Place whole = bone * fromFile;
        std::memcpy(out.m[i], whole.m, sizeof(whole.m));
    }
}

bool SetLineUp(const float left[12]) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(left[i]))
            return false;
    LineUp() = Rigid(left);
    return true;
}

cabin::Pose OnStick(cabin::Side side) { return AsPose(Sided(Back(Rigid(cabinholds::kStickOn)) * Back(LineUp()), side)); }
cabin::Pose OnMonitor(cabin::Side side) {
    cabin::Pose p = AsPose(Sided(Back(Rigid(cabinholds::kHandleOn)) * Back(LineUp()), side));
    p.p = p.p + cabinplaces::kHandle[side].middle - cabinplaces::kUpper.middle;
    return p;
}
cabin::Pose ToyInHand(cabin::Side side) { return AsPose(Sided(LineUp(), side) * Rigid(cabinholds::kToyOn[side])); }

}  // namespace cabinhands
