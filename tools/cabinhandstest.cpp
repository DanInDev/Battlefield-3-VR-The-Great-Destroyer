// The gloves and arms of the tank's cabin (src/cabinhands.h, src/cabinholds.h), offline: no game, no headset.
//   R   the rig: the bones found in a file, what is no whole pair of arms refused
//   F   the free hand: where today's tracked hands sit on their controllers (src/hands.cpp's own numbers), its fingers by its rule, by grip and trigger
//   H   the holds: the open hand till they close, their own fingers then, nothing leaping between; another line-up moves the palm, never the hand on the thing
//   A   the arms, over hands all through the cabin: every bone rigid and as long as it is, the wrist never torn nor bent further than a wrist goes, no leap anywhere a
//       hand can be, elbows down, a hand out of reach, a stick leaning all round, both sides each other's mirror image
//   M   on the player's own meshes: how deep the skin is in what it holds and in itself, what must touch it touching it; the arms clear of the steel; no skin torn wide
// Usage: cabinhandstest [the cabin's file]                     without one: the file named by CABIN_FILE, else the one in build\cabin; none there: M is skipped
//        cabinhandstest pictures <folder> [the cabin's file]   ... and pictures: every hold from eight sides, the arms from his own eyes and from beside him
#include <windows.h>

#include <cstdarg>
#include <random>

#include "../src/armik.h"
#include "../src/cabinhands.h"
#include "../src/cabinspace.h"
#include "../src/toyrows.h"
#include "cabinhandfit.h"

namespace {

using namespace cabinhandfit;
using cabin::Hold;
using cabin::Pose;
using cabin::V3;

int g_checks = 0, g_failed = 0;
bool Check(bool good, const char* name, const char* format = "", ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks, g_failed += good ? 0 : 1;
    printf(good ? "ok   %s%s%s\n" : "FAIL %s%s%s\n", name, *text ? ": " : "", text);
    fflush(stdout);
    return good;
}

// ---- numbers of its own (double, nothing of cabinhands.cpp's)

constexpr double kDeg = 3.14159265358979 / 180.0;
struct D {
    double x = 0, y = 0, z = 0;
};
D operator+(D a, D b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
D operator-(D a, D b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
D operator*(D a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double Dot(D a, D b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
double Len(D a) { return std::sqrt(Dot(a, a)); }
D Norm(D a) { return a * (1.0 / std::max(1e-12, Len(a))); }
double Angle(D a, D b) { return std::acos(std::clamp(Dot(Norm(a), Norm(b)), -1.0, 1.0)) / kDeg; }
struct Mat {  // rows: rotation | translation
    double m[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    D Turn(D v) const { return {m[0] * v.x + m[1] * v.y + m[2] * v.z, m[4] * v.x + m[5] * v.y + m[6] * v.z, m[8] * v.x + m[9] * v.y + m[10] * v.z}; }
    D At(D v) const { return Turn(v) + D{m[3], m[7], m[11]}; }
};
Mat operator*(const Mat& a, const Mat& b) {
    Mat o;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            o.m[i * 4 + j] = a.m[i * 4] * b.m[j] + a.m[i * 4 + 1] * b.m[4 + j] + a.m[i * 4 + 2] * b.m[8 + j] + (j == 3 ? a.m[i * 4 + 3] : 0);
    return o;
}
Mat Inv(const Mat& a) {  // (any that can be undone)
    const double* m = a.m;
    const double c00 = m[5] * m[10] - m[6] * m[9], c01 = m[6] * m[8] - m[4] * m[10], c02 = m[4] * m[9] - m[5] * m[8], det = m[0] * c00 + m[1] * c01 + m[2] * c02;
    Mat o;
    const double r[9] = {c00, m[2] * m[9] - m[1] * m[10], m[1] * m[6] - m[2] * m[5], c01, m[0] * m[10] - m[2] * m[8], m[2] * m[4] - m[0] * m[6], c02, m[1] * m[8] - m[0] * m[9], m[0] * m[5] - m[1] * m[4]};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            o.m[i * 4 + j] = r[i * 3 + j] / det;
    const D p = o.Turn({m[3], m[7], m[11]});
    o.m[3] = -p.x, o.m[7] = -p.y, o.m[11] = -p.z;
    return o;
}
Mat Of(const float* f) {
    Mat o;
    for (int i = 0; i < 12; ++i)
        o.m[i] = f[i];
    return o;
}
Mat Of(const Pose& p) {
    const double x = p.q.x, y = p.q.y, z = p.q.z, w = p.q.w;
    Mat o;
    const double r[12] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), p.p.x, 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), p.p.y,
                          2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y), p.p.z};
    std::memcpy(o.m, r, sizeof(r));
    return o;
}
Mat Flip(const Mat& a) {  // the other hand's: mirrored across x = 0
    Mat o = a;
    for (int i : {1, 2, 3, 4, 8})
        o.m[i] = -o.m[i];
    return o;
}
Mat Sided(const Mat& a, int side) { return side ? Flip(a) : a; }
Pose Turning(double yaw, double pitch, double roll) {  // degrees: left, up, towards his left; about y, then x, then z of its own
    const auto mul = [](cabin::Q4 a, cabin::Q4 b) {
        return cabin::Q4{a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                         a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    };
    const auto half = [](double d) { return static_cast<float>(std::sin(d * kDeg / 2)); };
    const auto co = [](double d) { return static_cast<float>(std::cos(d * kDeg / 2)); };
    Pose p;
    p.q = mul(mul({0, half(yaw), 0, co(yaw)}, {half(pitch), 0, 0, co(pitch)}), {0, 0, half(roll), co(roll)});
    return p;
}
Pose Then(const Pose& a, const Pose& b) {  // b's place in a's axes
    const auto& p = a.q;
    const auto& q = b.q;
    Pose o;
    o.q = {p.w * q.x + p.x * q.w + p.y * q.z - p.z * q.y, p.w * q.y - p.x * q.z + p.y * q.w + p.z * q.x, p.w * q.z + p.x * q.y - p.y * q.x + p.z * q.w, p.w * q.w - p.x * q.x - p.y * q.y - p.z * q.z};
    const D at = Of(a).At({b.p.x, b.p.y, b.p.z});
    o.p = {static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z)};
    return o;
}
// The largest a rigid move differs from another: metres at a point 5 cm off, and degrees.
double Between(const Mat& a, const Mat& b, D at) { return Len(a.At(at) - b.At(at)); }
double TurnBetween(const Mat& a, const Mat& b) {
    double t = 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            t += a.m[i * 4 + j] * b.m[i * 4 + j];
    return std::acos(std::clamp((t - 1) / 2, -1.0, 1.0)) / kDeg;
}

Mat FromFile() {  // the file's mesh into the gloves' bind space: turned half round about y
    Mat o;
    o.m[0] = o.m[10] = -1;
    return o;
}
D Bind(const float* p, int side) { return {side ? -p[0] : p[0], p[1], p[2]}; }

// ---- a file of its own: the arms' bones and nothing else (their numbers in the game's skeleton, their rest at the arm's joints)

constexpr int kBonesOf[] = {0,   1,   6,   42,  43,  44,  45,  46,  47,  48,  49,  50,  52,  53,  54,  55,  57,  58,  59,  60,  62,  63,  64,  65,  67,  68,  69,  70,  72,  73,
                            74,  77,  116, 117, 118, 119, 120, 121, 122, 123, 125, 126, 127, 128, 130, 131, 132, 133, 135, 136, 137, 138, 140, 141, 142, 143, 145, 146, 147, 150};
std::vector<uint8_t> MadeUp(int without = -1, bool arms = true) {
    const uint32_t bones = static_cast<uint32_t>(std::size(kBonesOf));
    std::vector<uint8_t> f(sizeof(cabinfile::Head) + sizeof(cabinfile::Mesh) + bones * sizeof(cabinfile::Bone), 0);
    auto& h = *reinterpret_cast<cabinfile::Head*>(f.data());
    std::memcpy(h.magic, cabinfile::kMagic, sizeof(h.magic));
    h.version = cabinfile::kVersion, h.bytes = static_cast<uint32_t>(f.size());
    h.meshes = 1, h.meshAt = sizeof(cabinfile::Head), h.materialAt = h.textureAt = h.meshAt;
    h.bones = bones, h.boneAt = h.meshAt + sizeof(cabinfile::Mesh);
    std::memcpy(reinterpret_cast<cabinfile::Mesh*>(f.data() + h.meshAt)->name, arms ? "arms" : "legs", 5);
    for (uint32_t i = 0; i < bones; ++i) {
        auto& b = reinterpret_cast<cabinfile::Bone*>(f.data() + h.boneAt)[i];
        std::snprintf(b.name, sizeof(b.name), "bone %d", kBonesOf[i]);
        b.parent = static_cast<int32_t>(i) - 1, b.spare[0] = static_cast<int>(i) == without ? 0 : static_cast<uint32_t>(kBonesOf[i] + 1);
        b.rest[0] = b.rest[5] = b.rest[10] = b.inverse[0] = b.inverse[5] = b.inverse[10] = 1.0f;
    }
    return f;
}
int IndexOf(const cabinhands::Rig& rig, int skeleton) {
    for (int i = 0; i < rig.count; ++i)
        if (rig.skeleton[i] == skeleton)
            return i;
    return -1;
}

// ---- one posed arm, read off its bones alone

struct Read {
    Mat glove, part[4];           // the glove; the elbow end, twist A, twist B, the upper arm (moves from the gloves' bind space)
    D wrist, elbow, shoulder;     // where the joints are
    D fore, straight;             // the forearm's way, and the hand's own with its wrist straight
    double bend = 0, flex = 0, ulnar = 0, twist = 0;  // degrees
};
Read ReadArm(const cabinhands::Rig& rig, const cabinhands::Bones& b, int side) {
    const int first = side ? 73 : 0;
    const Mat back = FromFile();  // (its own inverse)
    const auto of = [&](int n) { return Of(b.m[IndexOf(rig, n + first)]) * back; };
    Read r;
    r.glove = of(50), r.part[0] = of(47), r.part[1] = of(48), r.part[2] = of(49), r.part[3] = of(45);
    const D W = Bind(armik::kWrist, side), E = Bind(armik::kElbow, side), S = Bind(armik::kShoulder, side);
    r.wrist = r.glove.At(W), r.elbow = r.part[0].At(E), r.shoulder = r.part[3].At(S);
    r.fore = Norm(r.wrist - r.elbow), r.straight = r.glove.Turn(Norm(W - E));
    r.bend = Angle(r.fore, r.straight);
    // Which way it's bent: the forearm in the hand's own axes, towards the back of the hand is flexion, towards the thumb ulnar deviation (armik.h).
    const D f0 = Norm(W - E);
    D ax = Bind(armik::kAcross, side), pa = Bind(armik::kPalm, side);
    ax = Norm(ax - f0 * Dot(ax, f0)), pa = pa - f0 * Dot(pa, f0), pa = Norm(pa - ax * Dot(pa, ax));
    const Mat undo = Inv(r.glove);
    const D u = undo.Turn(r.fore);
    const double fl = -Dot(u, pa), ul = -Dot(u, ax), off = std::max(1e-12, std::sqrt(fl * fl + ul * ul));
    r.flex = r.bend * fl / off, r.ulnar = r.bend * ul / off;
    // The twist from the elbow's end to the last bone before the wrist, two thirds of the whole.
    const D n = Norm(D{f0.y, -f0.x, 0}), a = r.part[0].Turn(n), c = r.part[2].Turn(n);
    const D x = {a.y * c.z - a.z * c.y, a.z * c.x - a.x * c.z, a.x * c.y - a.y * c.x};
    r.twist = 1.5 * std::atan2(Dot(x, r.fore), Dot(a, c)) / kDeg;
    return r;
}
// Inside the wrist's range (armik.h's: towards the palm 70, the back 65, the thumb 25, the little finger 40 degrees), an ellipse: 1 is its rim.
double OfRange(const Read& r) {
    const double a = r.flex / (r.flex >= 0 ? 70 : 65), b = r.ulnar / (r.ulnar >= 0 ? 40 : 25);
    return std::sqrt(a * a + b * b);
}

cabinhands::Rig g_rig;
const Pose kSeat = {{}, cabinplaces::kSeatEye};

cabin::Hand HandAt(const Pose& palm, Hold hold = Hold::kOpen, float closed = 0, float trigger = 0) {
    cabin::Hand h;
    h.shown = true, h.palm = palm, h.hold = hold, h.closed = closed, h.trigger = trigger;
    return h;
}
Pose StickPalm(int side, double right = 0, double away = 0) {  // on its stick as it leans (cabinrules.h: one turn about the level axis across the lean)
    const double a = std::sqrt(right * right + away * away);
    Pose foot = {{}, cabinplaces::kStickFoot[side]};
    if (a > 1e-9) {
        const float s = static_cast<float>(std::sin(a / 2) / a);
        foot.q = {static_cast<float>(-away) * s, 0, static_cast<float>(-right) * s, static_cast<float>(std::cos(a / 2))};
    }
    return Then(foot, cabinhands::OnStick(static_cast<cabin::Side>(side)));
}
Pose HandlePalm(int side) { return Then({{}, cabinplaces::kUpper.middle}, cabinhands::OnMonitor(static_cast<cabin::Side>(side))); }
// A free hand somewhere: turned from the hand as it lies on the stick (level ahead, thumb up).
Pose Free(int side, V3 at, double yaw, double pitch, double roll) {
    Pose on = StickPalm(side), turn = Turning(yaw, pitch, roll);
    on.p = {};
    Pose p = Then(turn, on);
    p.p = at;
    return p;
}
const cabinhands::Bones& Bones(const cabin::Hand& left, const cabin::Hand& right, const Pose& head = kSeat) {
    static cabinhands::Bones b;
    const cabin::Hand both[2] = {left, right};
    cabinhands::Posed(g_rig, both, head, b);
    return b;
}
const cabinhands::Bones& Bones(int side, const cabin::Hand& hand, const Pose& head = kSeat) { return Bones(side ? cabin::Hand{} : hand, side ? hand : cabin::Hand{}, head); }

// ---------------------------------------------------------------- R

const char* g_said = nullptr;
void RigFound() {
    const std::vector<uint8_t> f = MadeUp(), no = MadeUp(-1, false);
    const auto view = [](const std::vector<uint8_t>& v) { return cabinfile::View{reinterpret_cast<const char*>(v.data())}; };
    const bool good = cabinfile::Good(f.data(), static_cast<uint32_t>(f.size())) && cabinhands::Make(view(f), g_rig, nullptr) && g_rig.ready && g_rig.count == 60;
    Check(good, "R1 the rig", "%d bones", g_rig.count);
    bool all = good;
    for (int side = 0; side < 2; ++side) {
        const int first = side ? 73 : 0;
        const int names[5][3] = {{72, 73, 74}, {68, 69, 70}, {53, 54, 55}, {58, 59, 60}, {63, 64, 65}};  // the skeleton's: Thumb1.., Index1.., Middle, Ring, Pinky
        for (int g = 0; g < 5; ++g)
            for (int k = 0; k < 3; ++k)
                all = all && g_rig.finger[side][g][k] == IndexOf(g_rig, names[g][k] + first);
        all = all && g_rig.palm[side] == IndexOf(g_rig, 50 + first) && g_rig.elbow[side] == IndexOf(g_rig, 47 + first) && g_rig.shoulder[side] == IndexOf(g_rig, 45 + first);
    }
    Check(all, "R2 every finger's bones by their numbers");
    cabinhands::Rig other;
    const auto say = [](const char* line) { g_said = line; };
    const bool refused = !cabinhands::Make(view(no), other, say) && g_said && !other.ready;
    int missing = 0;
    for (int n : {50, 47, 45, 74, 123, 141}) {
        const int at = IndexOf(g_rig, n);
        const std::vector<uint8_t> torn = MadeUp(at);
        g_said = nullptr;
        missing += !cabinhands::Make(view(torn), other, say) && g_said && !other.ready ? 1 : 0;
    }
    Check(refused && missing == 6, "R3 no arms, or a bone missing: refused, and said");
    cabinhands::Bones b;
    const cabin::Hand both[2] = {HandAt(StickPalm(0)), HandAt(StickPalm(1))};
    cabinhands::Posed(other, both, kSeat, b);
    Check(b.count == 0 && !b.shown[0] && !b.shown[1], "R4 no rig: nothing shown");
}

// ---------------------------------------------------------------- F

void FreeHand() {
    // hands.cpp's own line-up, read out of the source where it lies here.
    double built[12] = {};
    int got = 0;
    if (FILE* f = nullptr; fopen_s(&f, "src\\hands.cpp", "rb") == 0 && f) {
        std::string text(4u << 20, 0);
        text.resize(fread(text.data(), 1, text.size(), f));
        fclose(f);
        if (const size_t at = text.find("float g_leftOffset[12] = {"); at != std::string::npos) {
            const char* c = text.c_str() + at + 26;
            for (; got < 12; ++got) {
                char* end = nullptr;
                built[got] = std::strtod(c, &end);
                if (end == c)
                    break;
                c = end;
                while (*c == 'f' || *c == ',' || *c == ' ' || *c == '\r' || *c == '\n')
                    ++c;
            }
        }
    }
    if (got == 12) {
        double off = 0;
        for (int i = 0; i < 12; ++i)
            off = std::max(off, std::fabs(built[i] - cabinholds::kLineUp[i]));
        Check(off < 1e-6, "F1 the line-up is hands.cpp's", "%.6f off", off);
    } else {
        std::printf("SKIP F1: src\\hands.cpp isn't here\n");
        for (int i = 0; i < 12; ++i)
            built[i] = cabinholds::kLineUp[i];
    }
    std::mt19937 random(5);
    std::uniform_real_distribution<double> one(-1, 1);
    double off = 0;
    int wrong = 0;
    for (int i = 0; i < 300; ++i) {
        Pose p = Turning(180 * one(random), 80 * one(random), 180 * one(random));
        p.p = {static_cast<float>(0.8 + 0.4 * one(random)), static_cast<float>(1.9 + 0.4 * one(random)), static_cast<float>(0.4 + 0.3 * one(random))};
        cabin::Hand h = HandAt(p);
        h.grip = static_cast<float>(std::fabs(one(random))), h.trigger = static_cast<float>(std::fabs(one(random))), h.thumb = i % 3 == 0;
        const int side = i & 1;
        Mat line;
        std::copy(built, built + 12, line.m);
        const Mat want = Of(p) * Sided(line, side);
        const cabinhands::Bones& b = Bones(side, h);
        const Mat is = Of(b.m[g_rig.palm[side]]) * FromFile();
        for (const D at : {D{side ? -0.5 : 0.5, 1.15, 0.14}, D{side ? -0.55 : 0.55, 1.05, 0.25}})
            off = std::max(off, Between(is, want, at));
        // SeatHandsStep's rule: the index finger by the trigger, the others by the grip, the thumb down the further the tighter, 0.7 of the spread.
        handpose::Fingers f;
        f.curl[0] = h.trigger, f.curl[1] = f.curl[2] = f.curl[3] = h.grip, f.thumb = h.thumb ? 0.6f + 0.4f * h.grip : 0.0f, f.spread = 0.7f, f.slim = 1.0f;
        float left[handpose::kBones][12], right[handpose::kRightBones][12];
        handpose::Pose(f, 1.0f, left), handpose::PoseRight(f, 1.0f, right);
        for (int k = 0; k < g_rig.count; ++k) {
            const seathands::Part part = seathands::PartOf(g_rig.skeleton[k]);
            if (part.kind != seathands::Kind::kHand || part.side != side || part.part >= 0)
                continue;
            const Mat bone = Of(side ? right[part.glove - handpose::kRightFirst] : left[part.glove]);
            wrong += Between(Of(b.m[k]) * FromFile(), want * bone, {side ? -0.56 : 0.56, 1.05, 0.25}) < 5e-5 ? 0 : 1;
        }
    }
    Check(off < 5e-5, "F2 the free hand where every tracked hand of the mod's is on its controller", "%.4f mm off at the most", off * 1000);
    Check(wrong == 0, "F3 its fingers by grip, trigger and thumb as the seats' free hands have them", "%d bones wrong", wrong);
    cabin::Hand hidden = HandAt(StickPalm(0)), broken = HandAt(StickPalm(1));
    hidden.shown = false, broken.palm.p.y = std::nanf("");
    const cabinhands::Bones& b = Bones(hidden, broken);
    bool zero = !b.shown[0] && !b.shown[1] && b.count == g_rig.count;
    for (int i = 0; i < b.count; ++i)
        for (float v : b.m[i])
            zero = zero && v == 0.0f;
    Check(zero, "F4 a hand not shown, or nowhere: every bone nothing");
    const cabinhands::Bones& c = Bones(HandAt(StickPalm(0)), hidden);
    bool only = c.shown[0] && !c.shown[1];
    for (int i = 0; i < c.count; ++i) {
        const seathands::Part part = seathands::PartOf(g_rig.skeleton[i]);
        double sum = 0;
        for (float v : c.m[i])
            sum += std::fabs(v);
        only = only && (part.side < 0 || (part.side == 0 ? sum > 0.5 : sum == 0));
    }
    Check(only, "F5 one hand shown: the other arm's bones nothing");

    // Eased: the first picture as it is, then after the buttons, at the same pace whatever the headset's rate, and never a leap of the thumb.
    float joint[5][4][3];
    handpose::Joints(joint);
    double leap = 0, late[2] = {}, start = 0;
    for (int rate = 0; rate < 2; ++rate) {
        const float step = rate ? 1.0f / 144.0f : 1.0f / 72.0f;
        cabinhands::Eased eased;
        cabin::Hand h[2] = {HandAt(StickPalm(0)), {}};
        cabinhands::Bones is;
        const auto tip = [&] { return (Of(is.m[g_rig.finger[0][0][2]]) * FromFile()).At(Bind(joint[0][3], 0)); };
        const auto rest = [&](bool down) {
            h[0].thumb = down;
            cabinhands::Posed(g_rig, h, kSeat, is);
            return tip();
        };
        const D there = rest(true), here = rest(false);
        cabinhands::Posed(g_rig, h, kSeat, is, &eased, step);
        start = std::max(start, Len(tip() - here));
        h[0].thumb = true;
        D last = tip();
        for (int i = 1; i <= (rate ? 48 : 24); ++i) {
            cabinhands::Posed(g_rig, h, kSeat, is, &eased, step);
            if (!rate)
                leap = std::max(leap, Len(tip() - last) / Len(there - here));
            last = tip();
            if (i == (rate ? 12 : 6))
                late[rate] = Len(tip() - there) / Len(there - here);
        }
        start = std::max(start, Len(last - there));
    }
    Check(start < 1e-4 && leap < 0.4 && std::fabs(late[0] - late[1]) < 0.01 && late[0] < 0.12, "F6 the thumb goes down as a finger does, at 72 pictures a second and at 144", "%.0f%% of its way in one picture, %.0f%% and %.0f%% to go after a twelfth of a second", leap * 100,
          late[0] * 100, late[1] * 100);
}

// ---------------------------------------------------------------- H

void Holds() {
    constexpr Hold kHolds[3] = {Hold::kStick, Hold::kMonitor, Hold::kToy};
    int open = 0;
    double farthest = 0;  // (a hold's bones from where its own joints put them)
    double leap = 0, leapT = 0, pulled = 0, still = 0;
    for (int side = 0; side < 2; ++side)
        for (const Hold hold : kHolds) {
            const Pose palm = StickPalm(side);
            for (float grip : {0.0f, 0.4f, 1.0f})
                for (float trigger : {0.0f, 1.0f}) {
                    cabin::Hand a = HandAt(palm), b = HandAt(palm, hold, 0.0f);
                    a.grip = b.grip = grip, a.trigger = b.trigger = trigger, a.thumb = b.thumb = grip > 0.2f;
                    const cabinhands::Bones was = Bones(side, a);
                    open += std::memcmp(was.m, Bones(side, b).m, sizeof(was.m)) == 0 ? 0 : 1;
                    // Closed: the fitted fingers, whatever the grip; on the stick the index finger alone goes by the trigger.
                    b.closed = 1.0f;
                    const handpose::JointPose want = hold == Hold::kStick ? (trigger > 0.5f ? cabinholds::kStickFingers : cabinholds::kStickReady) : hold == Hold::kMonitor ? cabinholds::kHandleFingers : cabinholds::kToyFingers[side];
                    float left[handpose::kBones][12], right[handpose::kRightBones][12];
                    handpose::PoseJoints(want, 1.0f, left, 1.0f), handpose::LeftToRight(left, right);
                    const cabinhands::Bones& c = Bones(side, b);
                    const Mat undo = Inv(Of(c.m[g_rig.palm[side]]) * FromFile());
                    for (int k = 0; k < g_rig.count; ++k) {
                        const seathands::Part part = seathands::PartOf(g_rig.skeleton[k]);
                        if (part.kind == seathands::Kind::kHand && part.side == side && part.part < 0)
                            farthest = std::max(farthest, Between(undo * Of(c.m[k]) * FromFile(), Of(side ? right[part.glove - handpose::kRightFirst] : left[part.glove]), {side ? -0.56 : 0.56, 1.05, 0.25}));
                    }
                }
            // Closing and opening, and the trigger drawn: each fingertip from one hundredth to the next.
            float joint[5][4][3];
            handpose::Joints(joint);
            const auto tips = [&](const cabin::Hand& h, D* out) {
                const cabinhands::Bones& b = Bones(side, h);
                for (int g = 0; g < 5; ++g)
                    out[g] = (Of(b.m[g_rig.finger[side][g][2]]) * FromFile()).At(Bind(joint[g][3], side));
            };
            D first[5], last[5], at[5];
            tips(HandAt(palm, hold, 0), last);
            for (int i = 1; i <= 100; ++i) {
                tips(HandAt(palm, hold, i * 0.01f), at);
                for (int g = 0; g < 5; ++g)
                    leap = std::max(leap, Len(at[g] - last[g])), last[g] = at[g];
            }
            if (hold != Hold::kStick)
                continue;
            tips(HandAt(palm, hold, 1, 0), first), std::copy(first, first + 5, last);
            for (int i = 1; i <= 100; ++i) {
                tips(HandAt(palm, hold, 1, i * 0.01f), at);
                for (int g = 0; g < 5; ++g)
                    leapT = std::max(leapT, Len(at[g] - last[g])), last[g] = at[g];
            }
            pulled = Len(last[1] - first[1]);
            for (int g : {0, 2, 3, 4})
                still = std::max(still, Len(last[g] - first[g]));
        }
    Check(open == 0, "H1 closed 0: the open hand itself, bit for bit, in every hold");
    Check(farthest < 1.5e-4, "H2 closed 1: the hold's own fingers, whatever grip and thumb do", "%.3f mm off at the most", farthest * 1000);
    Check(leap < 0.0022 && leapT < 0.0005, "H3 closing, and the trigger drawn: no leap", "a fingertip %.1f mm for a hundredth, %.2f of the trigger's", leap * 1000, leapT * 1000);
    Check(pulled >= 0.010 && pulled <= 0.018 && still < 1e-5, "H4 the trigger pulled by the index finger alone", "%.1f mm at its tip", pulled * 1000);

    // The two sides, and another line-up.
    const auto on = [](int side, int what) {
        const auto s = static_cast<cabin::Side>(side);
        return what == 0 ? Of(StickPalm(side)) : what == 1 ? Of(HandlePalm(side)) : Of(cabinhands::ToyInHand(s));
    };
    Mat across;  // the cabin's own middle plane
    across.m[3] = 2 * cabinplaces::kUpper.middle.x;
    double sides = 0;
    for (int what = 0; what < 2; ++what)
        sides = std::max(sides, Between(on(1, what), across * Flip(on(0, what)), {0.02, 0.02, 0.02}));
    Check(sides < 1e-4, "H5 the right hand's place on its stick and its handle: the left's mirrored", "%.3f mm off", sides * 1000);
    Mat was[2][3];
    const auto gloves = [&](Mat (*out)[3]) {
        for (int side = 0; side < 2; ++side) {
            out[side][0] = Of(Bones(side, HandAt(StickPalm(side), Hold::kStick, 1)).m[g_rig.palm[side]]);
            out[side][1] = Of(Bones(side, HandAt(HandlePalm(side), Hold::kMonitor, 1)).m[g_rig.palm[side]]);
            const Pose palm = Free(side, {0.7f, 1.9f, 0.3f}, 0, 0, 0);
            out[side][2] = Inv(Of(Then(palm, cabinhands::ToyInHand(static_cast<cabin::Side>(side))))) * Of(Bones(side, HandAt(palm, Hold::kToy, 1)).m[g_rig.palm[side]]);
        }
    };
    gloves(was);
    const float other[12] = {-0.49005f, -0.83220f, -0.25941f, 1.23704f, -0.69263f, 0.55246f, -0.46376f, -0.14398f, 0.52923f, -0.04759f, -0.84714f, -0.03144f};
    float none[12];
    std::copy(other, other + 12, none), none[4] = std::nanf("");
    const bool refused = !cabinhands::SetLineUp(none), taken = cabinhands::SetLineUp(other);
    Mat is[2][3];
    gloves(is);
    double moved = 0;
    for (int side = 0; side < 2; ++side)
        for (int what = 0; what < 3; ++what)
            moved = std::max(moved, Between(is[side][what], was[side][what], {side ? 0.5 : -0.5, 1.12, -0.16}));
    Pose freeAt = Free(0, {0.6f, 1.8f, 0.3f}, 10, 20, 30);
    const double freeOff = Between(Of(Bones(0, HandAt(freeAt)).m[g_rig.palm[0]]) * FromFile(), Of(freeAt) * Of(other), {0.5, 1.15, 0.14});
    cabinhands::SetLineUp(cabinholds::kLineUp);
    Check(refused && taken && moved < 1e-4 && freeOff < 1e-4, "H6 a line-up of his own: the free hand by it, the hands on the things where they were", "%.3f and %.3f mm off", moved * 1000, freeOff * 1000);
}

// ---------------------------------------------------------------- A

// A man's own arm, from his shoulder to his hand by its joints, inside what each of them does: the hands it has are the ones a player can have, and its elbow is
// where his is. (Degrees; for the left arm in his body's axes, x to his right, y up, z behind him, from between his shoulders; the right's is its mirror image.)
struct Joints {
    double raise, out, in, elbow, twist, bend, way;  // the upper arm raised ahead from hanging, then out to its side; turned about itself, the forearm inwards; the elbow's
};                                                   // bend; the forearm's twist, 0 the thumb up, + the palm down; the wrist's bend, a share of its range, and which way
struct RealArm {
    Mat glove;
    D shoulder, elbow, wrist;
};
D Around(D v, D axis, double degrees) {
    const double c = std::cos(degrees * kDeg), s = std::sin(degrees * kDeg);
    const D x = {axis.y * v.z - axis.z * v.y, axis.z * v.x - axis.x * v.z, axis.x * v.y - axis.y * v.x};
    return v * c + x * s + axis * (Dot(axis, v) * (1 - c));
}
D Cross(D a, D b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Mat Frame(D a, D n, D b, D m) {  // {a, n, a x n} onto {b, m, b x m}
    const D s = Cross(a, n), t = Cross(b, m);
    Mat o;
    const double A[3][3] = {{a.x, a.y, a.z}, {n.x, n.y, n.z}, {s.x, s.y, s.z}}, B[3][3] = {{b.x, b.y, b.z}, {m.x, m.y, m.z}, {t.x, t.y, t.z}};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            o.m[i * 4 + j] = B[0][i] * A[0][j] + B[1][i] * A[1][j] + B[2][i] * A[2][j];
    return o;
}
RealArm Of(const Joints& r) {
    const D S0 = Bind(armik::kShoulder, 0), E0 = Bind(armik::kElbow, 0), W0 = Bind(armik::kWrist, 0);
    const D u0 = Norm(E0 - S0), f0 = Norm(W0 - E0), n0 = Norm(Cross(u0, f0));
    const auto placed = [&](D v) { return Around(Around(v, {1, 0, 0}, r.raise), {0, 0, 1}, -r.out); };
    const D u = placed({0, -1, 0}), n = placed(Around({1, 0, 0}, {0, -1, 0}, r.in));
    const D f = Norm(u * std::cos(r.elbow * kDeg) + Cross(n, u) * std::sin(r.elbow * kDeg));
    RealArm a;
    a.shoulder = {-0.164, 0, 0}, a.elbow = a.shoulder + u * armik::kUpper, a.wrist = a.elbow + f * armik::kFore;
    // The hand on it: the forearm's way in the glove's own axes, bent off f0, and the whole about the forearm.
    D ax = Bind(armik::kAcross, 0), pa = Bind(armik::kPalm, 0);
    ax = Norm(ax - f0 * Dot(ax, f0)), pa = pa - f0 * Dot(pa, f0), pa = Norm(pa - ax * Dot(pa, ax));
    const double c = std::cos(r.way * kDeg), s = std::sin(r.way * kDeg), cx = c / (c >= 0 ? 70 : 65), sy = s / (s >= 0 ? 40 : 25), bend = r.bend / std::sqrt(cx * cx + sy * sy);
    const D side = pa * -c + ax * -s, ub = f0 * std::cos(bend * kDeg) + side * std::sin(bend * kDeg);
    const D about = Norm(Cross(f0, side));
    const Mat bent = Frame(f0, about, ub, about), on = Frame(f0, n0, f, Norm(Around(n, f, r.twist)));
    a.glove = on * Inv(bent);
    const D at = a.wrist - a.glove.Turn(W0);
    a.glove.m[3] = at.x, a.glove.m[7] = at.y, a.glove.m[11] = at.z;
    return a;
}
Pose AsPose(const Mat& a) {
    const double* m = a.m;
    const double t[4] = {m[0] + m[5] + m[10], m[0] - m[5] - m[10], m[5] - m[0] - m[10], m[10] - m[0] - m[5]};
    const int k = static_cast<int>(std::max_element(t, t + 4) - t);
    const double s = 2 * std::sqrt(1 + t[k]);
    double q[4] = {(m[9] - m[6]) / s, (m[2] - m[8]) / s, (m[4] - m[1]) / s, s / 4};
    if (k == 1)
        q[0] = s / 4, q[1] = (m[1] + m[4]) / s, q[2] = (m[2] + m[8]) / s, q[3] = (m[9] - m[6]) / s;
    else if (k == 2)
        q[0] = (m[1] + m[4]) / s, q[1] = s / 4, q[2] = (m[6] + m[9]) / s, q[3] = (m[2] - m[8]) / s;
    else if (k == 3)
        q[0] = (m[2] + m[8]) / s, q[1] = (m[6] + m[9]) / s, q[2] = s / 4, q[3] = (m[4] - m[1]) / s;
    Pose p;
    p.q = {static_cast<float>(q[0]), static_cast<float>(q[1]), static_cast<float>(q[2]), static_cast<float>(q[3])};
    p.p = {static_cast<float>(m[3]), static_cast<float>(m[7]), static_cast<float>(m[11])};
    return p;
}
// The same arm on a man in the seat (his shoulders' middle at `mid`), of either side, and the grip pose his controller has.
struct Seated {
    RealArm arm;
    Pose palm;
};
Seated InSeat(const Joints& r, int side, D mid) {
    Seated s;
    s.arm = Of(r);
    Mat place, line;
    place.m[3] = mid.x, place.m[7] = mid.y, place.m[11] = mid.z;
    std::copy(cabinholds::kLineUp, cabinholds::kLineUp + 12, line.m);
    s.arm.glove = place * Sided(s.arm.glove, side);
    for (D* p : {&s.arm.shoulder, &s.arm.elbow, &s.arm.wrist})
        *p = D{side ? -p->x : p->x, p->y, p->z} + mid;
    s.palm = AsPose(s.arm.glove * Inv(Sided(line, side)));
    return s;
}
// Hand and elbow out of his own head and chest, and in the room there is.
bool Free(const Seated& s, int side, D mid) {
    const D palm = s.arm.glove.At(Bind(armik::kWrist, side) + D{side ? -0.05 : 0.05, -0.05, 0.07});
    const auto in = [&](D p, double more) {
        const D q = p - mid;
        const double ex = q.x / (0.17 + more), ez = (q.z - 0.05) / (0.12 + more);
        return (q.y < 0.05 && q.y > -0.60 && ex * ex + ez * ez < 1) || Len(q - D{0, 0.27, -0.02}) < 0.10 + more;
    };
    return !in(palm, 0.03) && !in(s.arm.wrist, 0.02) && !in(s.arm.elbow, 0.02) && palm.x > 0.15 && palm.x < 0.98 && palm.y > 1.45 && palm.y < 2.40 && palm.z > 0.05 && palm.z < 0.80 &&
           s.arm.elbow.x < (s.arm.elbow.z > 0.70 ? 0.90 : 0.95);
}
struct Sampler {
    std::mt19937 random{11};
    double Between(double a, double b) { return std::uniform_real_distribution<double>(a, b)(random); }
    Joints Any() {
        const double o = Between(0, 1);
        return {Between(-35, 95), -15 + 90 * o * o, Between(-45, 75), Between(10, 138), Between(-80, 80), std::sqrt(Between(0, 1)) * 0.9, Between(-180, 180)};
    }
};
const D kMid = {0.798, 2.150 - 0.075 - 0.16, 0.580 + 0.08 + 0.02};  // between his shoulders, the eyes at kSeatEye (hands.cpp's neck and shoulders)

bool g_tell = false;  // ("tell" as an argument: the numbers behind the arms' checks, for the one who sets them)
double Part(std::vector<double> v, double share) {
    std::sort(v.begin(), v.end());
    return v.empty() ? 0 : v[std::min(v.size() - 1, static_cast<size_t>(share * v.size()))];
}

void Arms() {
    std::mt19937 random(11);
    std::uniform_real_distribution<double> one(-1, 1), share(0, 1);
    double length = 0, torn = 0, rigid = 0, thirds = 0;
    int bad = 0;
    for (int i = 0; i < 20000; ++i) {
        const int side = i & 1;
        Pose head = Turning(60 * one(random), 50 * one(random), 15 * one(random));
        head.p = {static_cast<float>(0.80 + 0.12 * one(random)), static_cast<float>(2.13 + 0.10 * one(random)), static_cast<float>(0.17 + 0.45 * share(random))};
        const V3 at = {static_cast<float>(0.75 + 0.55 * one(random)), static_cast<float>(1.80 + 0.50 * one(random)), static_cast<float>(0.35 + 0.35 * one(random))};
        const Read r = ReadArm(g_rig, Bones(side, HandAt(Free(side, at, 180 * one(random), 85 * one(random), 180 * one(random))), head), side);
        length = std::max({length, std::fabs(Len(r.wrist - r.elbow) - armik::kFore), std::fabs(Len(r.elbow - r.shoulder) - armik::kUpper)});
        const D W = Bind(armik::kWrist, side), E = Bind(armik::kElbow, side);
        for (int k = 0; k < 3; ++k)
            torn = std::max(torn, Len(r.part[k].At(W) - r.wrist));
        torn = std::max(torn, Len(r.part[3].At(E) - r.elbow));
        for (const Mat& m : r.part)
            for (int a = 0; a < 3; ++a)
                for (int c = 0; c < 3; ++c) {
                    double s = 0;
                    for (int k = 0; k < 3; ++k)
                        s += m.m[k * 4 + a] * m.m[k * 4 + c];
                    rigid = std::max(rigid, std::fabs(s - (a == c ? 1 : 0)));
                }
        const double half = TurnBetween(r.part[0], r.part[1]), rest = TurnBetween(r.part[1], r.part[2]);
        thirds = std::max(thirds, std::fabs(half - rest));
        bad += std::isfinite(r.bend) && std::isfinite(r.twist) ? 0 : 1;
    }
    Check(bad == 0 && length < 1e-4 && rigid < 2e-5, "A1 every bone rigid, forearm and upper arm as long as they are, for 20000 hands anywhere", "%.4f mm off, %.6f", length * 1000, rigid);
    Check(torn < 1e-4, "A2 no joint torn: the wrist, the elbow", "%.4f mm apart", torn * 1000);
    Check(thirds < 0.05, "A3 the twist spread evenly along the forearm", "%.3f degrees between its steps", thirds);

}

void RealHands() {
    // The hands a man in the seat can have: where his elbow is, and where these arms have it.
    Sampler sampler;
    double over = 0;
    char worst[240] = "";
    std::vector<double> elbow, shoulder, twist, bend;
    for (int i = 0; elbow.size() < 20000; ++i) {
        const int side = i & 1;
        const D mid = kMid + D{sampler.Between(-0.03, 0.03), sampler.Between(-0.03, 0.03), sampler.Between(-0.03, 0.03)};
        const Joints j = sampler.Any();
        const Seated s = InSeat(j, side, mid);
        if (!Free(s, side, mid))
            continue;
        const Read r = ReadArm(g_rig, Bones(side, HandAt(s.palm)), side);
        elbow.push_back(Len(r.elbow - s.arm.elbow)), shoulder.push_back(Len(r.shoulder - s.arm.shoulder)), twist.push_back(std::fabs(r.twist)), bend.push_back(OfRange(r));
        if (const double o = OfRange(r); o > over) {
            over = o;
            std::snprintf(worst, sizeof(worst), "side %d raise %.0f out %.0f in %.0f elbow %.0f twist %.0f bend %.2f way %.0f: flexion %.0f, ulnar %.0f, the hand at %.2f %.2f %.2f", side, j.raise, j.out, j.in, j.elbow,
                          j.twist, j.bend, j.way, r.flex, r.ulnar, r.wrist.x, r.wrist.y, r.wrist.z);
        }
    }
    if (g_tell)
        for (const auto& [name, v] : {std::pair<const char*, const std::vector<double>*>{"elbow off", &elbow}, {"shoulder off", &shoulder}, {"twist", &twist}, {"wrist", &bend}})
            std::printf("     %-13s half %.3f  80%% %.3f  95%% %.3f  99%% %.3f  most %.3f\n", name, Part(*v, 0.5), Part(*v, 0.8), Part(*v, 0.95), Part(*v, 0.99), Part(*v, 1));
    Check(over < 1.02, "A4 the wrist inside its range for every hand a man can have there", "%zu of them; %.2f of it, %s", elbow.size(), over, worst);

    // From one such hand to another, joint by joint as an arm goes, in steps of 2 mm or half a degree of the hand's.
    double turn = 0, move = 0;
    char where[400] = "";
    int ways = 0, steps = 0, leaps = 0, leaping = 0;
    std::vector<double> turns;
    for (int i = 0; ways < 600 && i < 20000; ++i) {
        const int side = i & 1;
        const Joints a = sampler.Any(), b = sampler.Any();
        const auto at = [&](double t) {
            const double* x = &a.raise;
            const double* y = &b.raise;
            Joints j;
            for (int k = 0; k < 7; ++k)
                (&j.raise)[k] = x[k] + (y[k] - x[k]) * t;
            return InSeat(j, side, kMid);
        };
        bool inside = true;
        for (int k = 0; k <= 40 && inside; ++k)
            inside = Free(at(k / 40.0), side, kMid);
        if (!inside)
            continue;
        ++ways;
        double t = 0;
        Seated real = at(0);
        Read was = ReadArm(g_rig, Bones(side, HandAt(real.palm)), side);
        bool leapt = false;
        while (t < 1) {
            double next = std::min(1.0, t + 0.01);
            Seated to = at(next);
            for (int k = 0; k < 30; ++k) {
                const double m = Len(to.arm.wrist - real.arm.wrist), d = TurnBetween(to.arm.glove, real.arm.glove), much = std::max(m / 0.002, d / 0.5);
                if (much <= 1)
                    break;
                next = t + (next - t) / much * 0.98, to = at(next);
            }
            const Read is = ReadArm(g_rig, Bones(side, HandAt(to.palm)), side);
            double q = 0;
            int which = 0;
            for (int p = 0; p < 4; ++p)
                if (const double d = TurnBetween(is.part[p], was.part[p]); d > q)
                    q = d, which = p;
            const double m = Len(is.elbow - was.elbow);
            turns.push_back(q);
            if (q > turn || m > move) {
                std::snprintf(where, sizeof(where), "side %d, way %d at %.2f %.2f %.2f, part %d turns %.1f, the elbow %.1f mm; bend %.0f twist %.0f to bend %.0f twist %.0f", side, i, is.wrist.x, is.wrist.y, is.wrist.z, which, q, m * 1000,
                              was.bend, was.twist, is.bend, is.twist);
                if (g_tell && q > 6)
                    std::printf("     %s\n       upper %.4f %.4f %.4f then %.4f %.4f %.4f; fore %.4f %.4f %.4f\n", where, was.elbow.x - was.shoulder.x, was.elbow.y - was.shoulder.y, was.elbow.z - was.shoulder.z, is.elbow.x - is.shoulder.x,
                                is.elbow.y - is.shoulder.y, is.elbow.z - is.shoulder.z, is.fore.x, is.fore.y, is.fore.z);
            }
            turn = std::max(turn, q), move = std::max(move, m), leaps += q > 6 || m > 0.02 ? 1 : 0, leapt = leapt || q > 6 || m > 0.02;
            was = is, real = to, t = next, ++steps;
        }
        leaping += leapt ? 1 : 0;
    }
    if (g_tell)
        std::printf("     a step's turn half %.2f  95%% %.2f  99%% %.2f  99.9%% %.2f  most %.2f; %d of %d ways with a leap\n", Part(turns, 0.5), Part(turns, 0.95), Part(turns, 0.99), Part(turns, 0.999), turn, leaping, ways);
    Check(leaps == 0, "A5 no leap on any way of a hand through the cabin", "%d ways, %d steps of 2 mm or half a degree: a bone turns %.1f degrees, the elbow goes %.1f mm at the most; %d leaps, %s", ways, steps, turn, move * 1000, leaps, where);

}

void HeldArms() {
    std::mt19937 random(17);
    std::uniform_real_distribution<double> one(-1, 1);
    // The stick leaned all round, and the head about.
    double turn = 0, move = 0, over = 0, bend = 0;
    for (int side = 0; side < 2; ++side) {
        Read was = ReadArm(g_rig, Bones(side, HandAt(StickPalm(side), Hold::kStick, 1)), side);
        for (int k = 1; k <= 1440; ++k) {
            const double r = cabinplaces::kStickMost * std::min(1.0, k / 200.0), a = k * kDeg;
            const Read is = ReadArm(g_rig, Bones(side, HandAt(StickPalm(side, r * std::sin(a), r * std::cos(a)), Hold::kStick, 1)), side);
            for (int p = 0; p < 4; ++p)
                turn = std::max(turn, TurnBetween(is.part[p], was.part[p]));
            move = std::max(move, Len(is.elbow - was.elbow)), over = std::max(over, OfRange(is)), bend = std::max(bend, is.bend);
            was = is;
        }
    }
    Check(turn < 1.0 && move < 0.004 && over < 1.02 && bend < 45, "A6 a stick leaned all round: the arm goes along", "a bone %.2f degrees and the elbow %.1f mm for a degree round; the wrist bent %.0f at the most", turn, move * 1000, bend);
    turn = move = 0;
    for (int side = 0; side < 2; ++side)
        for (int what = 0; what < 2; ++what) {
            const cabin::Hand h = what ? HandAt(HandlePalm(side), Hold::kMonitor, 1) : HandAt(StickPalm(side), Hold::kStick, 1);
            for (int axis = 0; axis < 4; ++axis) {
                Read was;
                for (int k = 0; k <= 180; ++k) {
                    const double a = axis == 0 ? -80 + k * (160.0 / 180) : axis == 1 ? -75 + k * (130.0 / 180) : axis == 2 ? -40 + k * (80.0 / 180) : 0;
                    Pose head = Turning(axis == 0 ? a : 0, axis == 1 ? a : 0, axis == 2 ? a : 0);
                    head.p = cabinplaces::kSeatEye;
                    if (axis == 3)  // (in to the glass and out again: the slide)
                        head.p.z = 0.145f + 0.455f * static_cast<float>(k) / 180.0f;
                    const Read is = ReadArm(g_rig, Bones(side, h, head), side);
                    for (int p = 0; p < 4 && k; ++p)
                        turn = std::max(turn, TurnBetween(is.part[p], was.part[p]));
                    move = k ? std::max(move, Len(is.elbow - was.elbow)) : move;
                    was = is;
                }
            }
        }
    Check(turn < 4 && move < 0.010, "A7 the head turned, bent and slid in to the glass with the hands on stick and handle", "a bone %.1f degrees and the elbow %.1f mm for a 180th of it", turn, move * 1000);

    // A hand at rest anywhere before him, in line with a forearm that comes from beside his ribs: the elbow hangs lower than the middle between shoulder and hand, on its
    // own side of him.
    int count = 0;
    double highest = -1, inmost = 1;
    for (int side = 0; side < 2; ++side)
        for (double x = 0.06; x <= 0.40; x += 0.04)
            for (double y = 1.55; y <= 2.20; y += 0.05)
                for (double z = 0.10; z <= 0.40; z += 0.05) {
                    const D at = {0.798 + (side ? x : -x), y, z}, ribs = {0.798 + (side ? 0.20 : -0.20), 1.62, 0.62}, way = at - ribs;
                    if (side && at.x > 0.99)
                        continue;
                    const Read r = ReadArm(g_rig, Bones(side, HandAt(Free(side, {static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z)}, std::atan2(-way.x, -way.z) / kDeg, std::asin(way.y / Len(way)) / kDeg, 0))), side);
                    ++count, highest = std::max(highest, r.elbow.y - 0.5 * (r.shoulder.y + r.wrist.y)), inmost = std::min(inmost, (side ? 1 : -1) * (r.elbow.x - 0.798));
                }
    Check(highest < 0 && inmost > 0.05, "A8 elbows hang, each on its own side", "%d places before him: %.1f cm under the middle of shoulder and hand at the least, %.1f cm from the middle of him", count, -highest * 100, inmost * 100);

    // Too far: straight, no longer, the shoulder comes along.
    double bent = 0, stretched = 0, off = 0;
    for (int side = 0; side < 2; ++side)
        for (double more = 0.06; more <= 0.60; more += 0.02) {
            const float reach = static_cast<float>(armik::kUpper + armik::kFore + more);
            const Read r = ReadArm(g_rig, Bones(side, HandAt(Free(side, {side ? 0.90f : 0.70f, 1.90f, 0.68f - 0.10f - reach}, 0, 0, 0))), side);
            bent = std::max(bent, Angle(r.fore, r.elbow - r.shoulder));
            stretched = std::max({stretched, std::fabs(Len(r.wrist - r.elbow) - armik::kFore), std::fabs(Len(r.elbow - r.shoulder) - armik::kUpper)});
            off = std::max(off, Len(r.shoulder - D{0.798 + (side ? 0.142 : -0.164), kMid.y, kMid.z}) - more);
        }
    Check(bent < 15 && stretched < 5e-5 && off < 0.05, "A9 a hand further than the arm: straight, no longer than it is, the shoulder comes along", "%.0f degrees at the elbow, %.3f mm longer", bent, stretched * 1000);

    // Both sides alike (a man further left, where no wall holds the right elbow in).
    double sides = 0;
    Sampler sampler;
    for (int i = 0; i < 2000;) {
        const D mid = {-0.20, kMid.y, kMid.z};
        const Joints j = sampler.Any();
        const Seated l = InSeat(j, 0, mid), r = InSeat(j, 1, mid);
        const double look = 60 * one(random);
        if (!Free(InSeat(j, 0, kMid), 0, kMid))
            continue;
        ++i;
        Pose hl = Turning(look, 0, 0), hr = Turning(-look, 0, 0);
        hl.p = hr.p = {-0.20f, 2.15f, 0.58f};
        const Read a = ReadArm(g_rig, Bones(0, HandAt(l.palm), hl), 0), b = ReadArm(g_rig, Bones(1, HandAt(r.palm), hr), 1);
        const auto apart = [&](D p, D q) { return Len({p.x - mid.x + (q.x - mid.x), p.y - q.y, p.z - q.z}); };
        sides = std::max({sides, apart(a.elbow, b.elbow), apart(a.shoulder, b.shoulder), apart(a.part[1].At({0.44, 1.2, 0.1}), b.part[1].At({-0.44, 1.2, 0.1}))});
    }
    Check(sides < 2e-4, "A10 the right arm the left one's mirror image", "%.3f mm off", sides * 1000);
}

// ---------------------------------------------------------------- M

std::vector<uint8_t> ReadFile(const std::string& name) {
    std::ifstream f(name, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {});
}
std::string CabinFile(const char* given) {
    if (given)
        return given;
    char named[MAX_PATH] = {};
    if (GetEnvironmentVariableA("CABIN_FILE", named, MAX_PATH) && *named)
        return named;
    WIN32_FIND_DATAA found{};
    const HANDLE h = FindFirstFileA("build\\cabin\\*.bin", &found);
    if (h == INVALID_HANDLE_VALUE)
        return {};
    FindClose(h);
    return std::string("build\\cabin\\") + found.cFileName;
}

// A hand as it is drawn (its bones read back out of Posed, into the left's layout) and the thing it holds in its bind space.
struct Drawn {
    float bones[handpose::kBones][12] = {}, on[12] = {};
};
Drawn DrawnHand(int side, const cabin::Hand& hand, const Pose& thing) {
    const cabinhands::Bones& b = Bones(side, hand);
    const Mat glove = Of(b.m[g_rig.palm[side]]) * FromFile(), undo = Inv(glove);
    Drawn d;
    const auto put = [&](const Mat& m, float* out) {
        const Mat left = Sided(m, side);
        for (int i = 0; i < 12; ++i)
            out[i] = static_cast<float>(left.m[i]);
    };
    for (auto& bone : d.bones)
        put(Mat{}, bone);
    for (int k = 0; k < g_rig.count; ++k) {
        const seathands::Part part = seathands::PartOf(g_rig.skeleton[k]);
        if (part.kind != seathands::Kind::kHand || part.side != side)
            continue;
        put(undo * Of(b.m[k]) * FromFile(), d.bones[side ? handpose::kLeftOfRight[part.glove - handpose::kRightFirst] : part.glove]);
    }
    put(undo * Of(thing), d.on);
    return d;
}

// The bone a vertex hangs on most.
int MainBone(const cabinfile::Vertex& v) {
    int most = 0;
    for (int k = 1; k < 4; ++k)
        most = v.weight[k] > v.weight[most] ? k : most;
    return g_rig.skeleton[v.bone[most]];
}
// Every vertex of the arms as drawn.
std::vector<D> Skinned(const File& f, const cabinhands::Bones& b) {
    const cabinfile::Mesh& m = *f.view.mesh("arms");
    std::vector<D> out(m.vertexCount);
    for (uint32_t i = 0; i < m.vertexCount; ++i) {
        const cabinfile::Vertex& v = f.view.vertices(m)[i];
        D p;
        for (int k = 0; k < 4; ++k)
            if (v.weight[k])
                p = p + Of(b.m[v.bone[k]]).At({v.at[0], v.at[1], v.at[2]}) * (v.weight[k] / 255.0);
        out[i] = p;
    }
    return out;
}

void Meshes(const File& f, const std::string& folder);

void OnMeshes(const std::string& name, const std::string& folder) {
    static File f;
    if (name.empty() || ReadFile(name).empty()) {
        std::printf("SKIP M, the player's own meshes: no cabin file\n");
        return;
    }
    if (!Load(name, f)) {
        Check(false, "M1 the file", "not a good one, or no arms in it");
        return;
    }
    Meshes(f, folder);
}

struct Held {
    const char* name;
    Hold hold;
    float trigger;
};
constexpr Held kHeld[4] = {{"stick", Hold::kStick, 1}, {"ready", Hold::kStick, 0}, {"handle", Hold::kMonitor, 0}, {"toy", Hold::kToy, 0}};

void ArmScene(const File& f, const cabinhands::Bones& b, grenadelook::Scene& s) {
    const cabinfile::Mesh& m = *f.view.mesh("arms");
    const std::vector<D> at = Skinned(f, b);
    std::vector<D> normal(at.size());
    for (uint32_t i = 0; i < m.vertexCount; ++i) {
        const cabinfile::Vertex& v = f.view.vertices(m)[i];
        for (int k = 0; k < 4; ++k)
            normal[i] = normal[i] + Of(b.m[v.bone[k]]).Turn({v.normal[0], v.normal[1], v.normal[2]}) * (v.weight[k] / 255.0);
        normal[i] = Norm(normal[i]);
    }
    const uint32_t* index = f.view.indices(m);
    for (uint32_t k = 0; k < m.sectionCount; ++k) {
        const cabinfile::Section& part = f.view.sections(m)[k];
        const char what = part.material >= 0 ? f.view.materials()[part.material].name[0] : 0;  // (Gloves, Forearms, Sleeves)
        constexpr uint8_t kColour[3][3] = {{178, 156, 120}, {196, 150, 122}, {120, 128, 100}}, kEnd[3] = {4, 4, 4};
        for (uint32_t t = part.firstIndex; t + 2 < part.firstIndex + part.indexCount; t += 3) {
            const cabinfile::Vertex& v = f.view.vertices(m)[index[t]];
            const bool end = v.uv[0] == 0.75f && v.uv[1] == 0.66f;  // (cabindata.py's black, across a sleeve's open end)
            float p[3][3], n[3][3];
            for (int c = 0; c < 3; ++c) {
                const D q = at[index[t + c]], w = normal[index[t + c]];
                p[c][0] = static_cast<float>(q.x), p[c][1] = static_cast<float>(q.y), p[c][2] = static_cast<float>(q.z);
                n[c][0] = static_cast<float>(w.x), n[c][1] = static_cast<float>(w.y), n[c][2] = static_cast<float>(w.z);
            }
            if (Len(at[index[t]]) > 1e-6)
                s.Add(p[0], p[1], p[2], n[0], n[1], n[2], end ? kEnd : kColour[what == 'G' ? 0 : what == 'F' ? 1 : 2], end ? 0.0f : 0.05f);
        }
    }
}
void MeshScene(const File& f, const char* name, const Pose& at, const uint8_t* colour, grenadelook::Scene& s) {
    const cabinfile::Mesh* m = f.view.mesh(name);
    if (!m)
        return;
    const Mat place = Of(at);
    for (uint32_t t = 0; t + 2 < m->indexCount; t += 3) {
        float p[3][3], n[3][3];
        for (int c = 0; c < 3; ++c) {
            const cabinfile::Vertex& v = f.view.vertices(*m)[f.view.indices(*m)[t + c]];
            const D q = place.At({v.at[0], v.at[1], v.at[2]}), w = place.Turn({v.normal[0], v.normal[1], v.normal[2]});
            p[c][0] = static_cast<float>(q.x), p[c][1] = static_cast<float>(q.y), p[c][2] = static_cast<float>(q.z);
            n[c][0] = static_cast<float>(w.x), n[c][1] = static_cast<float>(w.y), n[c][2] = static_cast<float>(w.z);
        }
        s.Add(p[0], p[1], p[2], n[0], n[1], n[2], colour, 0.08f);
    }
}

void Pictures(const File& f, const std::string& folder) {
    constexpr uint8_t kWall[3] = {96, 104, 108}, kStickColour[3] = {112, 132, 156}, kToyColour[3] = {120, 150, 90};
    // The arms in the cabin, from his own eyes and from beside him.
    struct Scene3 {
        const char* name;
        cabin::Hand hand[2];
        Pose head;
    };
    std::vector<Scene3> scenes;
    const auto add = [&](const char* name, const cabin::Hand& l, const cabin::Hand& r, const Pose& head) {
        Scene3 s;
        s.name = name, s.hand[0] = l, s.hand[1] = r, s.head = head;
        scenes.push_back(s);
    };
    Pose looking = Turning(0, -35, 0), nearer = Turning(0, 0, 0), aside = Turning(-35, -45, 0);
    looking.p = aside.p = cabinplaces::kSeatEye, nearer.p = {0.798f, 2.15f, 0.32f};
    add("seat", HandAt(StickPalm(0), Hold::kStick, 1), HandAt(StickPalm(1), Hold::kStick, 1), looking);
    add("seat_right", HandAt(StickPalm(0), Hold::kStick, 1), HandAt(StickPalm(1, 0.2, 0.2), Hold::kStick, 1, 1), aside);
    Pose level = Turning(0, -8, 0);
    level.p = cabinplaces::kSeatEye;
    add("handles", HandAt(HandlePalm(0), Hold::kMonitor, 1), HandAt(HandlePalm(1), Hold::kMonitor, 1), level);
    add("handles_near", HandAt(HandlePalm(0), Hold::kMonitor, 1), HandAt(HandlePalm(1), Hold::kMonitor, 1), nearer);
    add("toy", HandAt(Free(0, {0.64f, 1.95f, 0.22f}, -20, 25, -25), Hold::kToy, 1), HandAt(StickPalm(1), Hold::kStick, 1), looking);
    add("toy_right", HandAt(StickPalm(0), Hold::kStick, 1), HandAt(Free(1, {0.90f, 1.95f, 0.22f}, 20, 25, 25), Hold::kToy, 1), looking);
    cabin::Hand fist = HandAt(Free(1, {0.92f, 1.90f, 0.20f}, 0, 10, 0));
    fist.grip = fist.trigger = 1, fist.thumb = true;
    add("free", HandAt(Free(0, {0.66f, 1.90f, 0.20f}, 0, 10, 0)), fist, looking);
    // Hands about: at his chin, at the hatch over him, in his lap, across.
    const auto real = [](double raise, double out, double in, double elbow, double twist, double bend, double way, int side) {
        return HandAt(InSeat({raise, out, in, elbow, twist, bend, way}, side, kMid).palm);
    };
    Pose up = Turning(0, 25, 0), lap = Turning(0, -60, 0);
    up.p = lap.p = cabinplaces::kSeatEye;
    add("chin", real(50, 5, 40, 128, 20, 0.3, 0, 0), real(45, 0, 35, 125, -30, 0.3, 180, 1), level);
    add("hatch", real(120, 25, 0, 45, 60, 0.4, 180, 0), real(110, 5, 0, 60, 50, 0.4, 180, 1), up);
    add("lap", real(5, 8, 45, 85, 60, 0.2, 90, 0), real(10, 0, 40, 75, 30, 0.2, 0, 1), lap);
    add("across", real(60, 0, 60, 60, 40, 0.3, 90, 0), real(55, 0, 55, 70, 70, 0.3, 90, 1), looking);
    Pose glass = Turning(0, 0, 0);
    glass.p = {0.798f, 2.15f, 0.20f};
    add("handles_glass", HandAt(HandlePalm(0), Hold::kMonitor, 1), HandAt(HandlePalm(1), Hold::kMonitor, 1), glass);
    constexpr int kSize = 900;
    for (const Scene3& s : scenes) {
        grenadelook::Scene scene;
        const cabinhands::Bones b = Bones(s.hand[0], s.hand[1], s.head);
        MeshScene(f, "tank", {}, kWall, scene);
        for (int side = 0; side < 2; ++side) {
            Pose stick = {{}, cabinplaces::kStickFoot[side]};
            if (s.hand[side].hold == Hold::kStick)
                stick = Then(s.hand[side].palm, [&] {
                    const Mat on = Inv(Of(cabinhands::OnStick(static_cast<cabin::Side>(side))));
                    // (the stick back out of the palm that lies on it)
                    Pose p;
                    const double w = std::sqrt(std::max(1e-12, 1 + on.m[0] + on.m[5] + on.m[10])) / 2;
                    p.q = {static_cast<float>((on.m[9] - on.m[6]) / (4 * w)), static_cast<float>((on.m[2] - on.m[8]) / (4 * w)), static_cast<float>((on.m[4] - on.m[1]) / (4 * w)), static_cast<float>(w)};
                    p.p = {static_cast<float>(on.m[3]), static_cast<float>(on.m[7]), static_cast<float>(on.m[11])};
                    return p;
                }());
            const V3 foot = cabinplaces::kStickFoot[side];
            MeshScene(f, side ? "stickR" : "stickL", Then(stick, {{}, {-foot.x, -foot.y, -foot.z}}), kStickColour, scene);
            if (s.hand[side].hold == Hold::kToy)
                MeshScene(f, "toy", Then(s.hand[side].palm, cabinhands::ToyInHand(static_cast<cabin::Side>(side))), kToyColour, scene);
        }
        grenadelook::Scene arms;
        ArmScene(f, b, arms);
        grenadelook::Scene all = scene;
        all.p.insert(all.p.end(), arms.p.begin(), arms.p.end()), all.n.insert(all.n.end(), arms.n.begin(), arms.n.end());
        all.colour.insert(all.colour.end(), arms.colour.begin(), arms.colour.end()), all.shine.insert(all.shine.end(), arms.shine.begin(), arms.shine.end());
        const D ahead = Of(s.head).Turn({0, 0, -1});
        const auto eye = [&](double right) {
            const D e = Of(s.head).At({right, 0, 0});
            const float at[3] = {static_cast<float>(e.x), static_cast<float>(e.y), static_cast<float>(e.z)};
            const float to[3] = {static_cast<float>(e.x + ahead.x), static_cast<float>(e.y + ahead.y), static_cast<float>(e.z + ahead.z)}, up[3] = {0, 1, 0};
            return grenadelook::Look(at, to, up, 2.0f);
        };
        grenadelook::Picture sheet(kSize * 3, kSize * 2);
        const float middle[3] = {0.79f, 1.85f, 0.42f}, up[3] = {0, 1, 0}, ahead3[3] = {0, 0, -1};
        const float left[3] = {-1, 0, 0}, right[3] = {1, 0, 0}, behind[3] = {0, 0, 1}, above[3] = {0, 1, 0.001f};
        grenadelook::Picture tile[6] = {grenadelook::Draw(all, eye(0), kSize, std::string(s.name) + ", from his eyes"), grenadelook::Draw(arms, eye(0), kSize, "... the arms alone"),
                                        grenadelook::Draw(arms, grenadelook::Flat(middle, left, up, 0.95f), kSize, "from his left"), grenadelook::Draw(arms, grenadelook::Flat(middle, right, up, 0.95f), kSize, "from his right"),
                                        grenadelook::Draw(arms, grenadelook::Flat(middle, behind, up, 0.95f), kSize, "from behind him"), grenadelook::Draw(arms, grenadelook::Flat(middle, above, ahead3, 0.95f), kSize, "from above")};
        for (int i = 0; i < 6; ++i)
            sheet.Blit(tile[i], i % 3 * kSize, i / 3 * kSize);
        sheet.Save(folder + "\\hands_" + s.name + ".bmp");
    }
}

void Meshes(const File& f, const std::string& folder) {
    // The arms' own joints, and whose bones each vertex hangs on.
    cabinhands::Rig real;
    const bool made = cabinhands::Make(f.view, real, nullptr);
    if (!Check(made, "M1 the rig from the file", "%d bones", real.count))
        return;
    g_rig = real;
    double off = 0;
    for (int side = 0; side < 2; ++side)
        for (const auto& [bone, at] : {std::pair<int, const float*>{real.elbow[side], armik::kElbow}, {real.palm[side], armik::kWrist}, {real.shoulder[side], armik::kShoulder}}) {
            const D want = FromFile().At(Bind(at, side));
            off = std::max(off, Len(D{real.rest[bone][3], real.rest[bone][7], real.rest[bone][11]} - want));
        }
    Check(off < 0.0005, "M2 its shoulders, elbows and wrists are the ones the arms are solved with", "%.2f mm off", off * 1000);

    // Every hold on both hands.
    static const struct {
        int set;
        double least, most;  // mm from the thing
    } kTouch[4][7] = {{{SetOf(0, 3), -1.5, 0.6}, {SetOf(1, 3), -1.5, 0.6}, {SetOf(2, 3), -1.5, 0.6}, {SetOf(3, 3), -1.5, 0.6}, {SetOf(4, 3), -1.5, 0.6}, {0, -1.5, 2.5}, {-1, 0, 0}},
                      {{SetOf(0, 3), -1.5, 0.6}, {SetOf(1, 3), 8.0, 14.0}, {SetOf(2, 3), -1.5, 0.6}, {SetOf(3, 3), -1.5, 0.6}, {SetOf(4, 3), -1.5, 0.6}, {0, -1.5, 2.5}, {-1, 0, 0}},
                      {{-1, 0, 0}, {SetOf(1, 3), -1.5, 0.6}, {SetOf(2, 3), -1.5, 0.6}, {SetOf(3, 3), -1.5, 0.6}, {SetOf(4, 3), -1.5, 0.6}, {0, -1.5, 1.5}, {-1, 0, 0}},
                      {{SetOf(0, 3), -1.5, 0.6}, {SetOf(1, 3), -1.5, 0.6}, {SetOf(2, 3), -1.5, 0.6}, {-1, 0, 0}, {-1, 0, 0}, {-1, 0, 0}, {-1, 0, 0}}};
    for (int what = 0; what < 4; ++what)
        for (int side = 0; side < 2; ++side) {
            const cabin::Side s = static_cast<cabin::Side>(side);
            M67 thing, bare;
            Pose at, palm;
            if (what < 2) {
                MakeStick(f, side, thing), palm = StickPalm(side), at.p = cabinplaces::kStickFoot[side];
            } else if (what == 2) {
                MakeHandle(thing, true), MakeHandle(bare, false), palm = HandlePalm(side), at.p = cabinplaces::kHandle[side].middle;
            } else {
                MakeToy(f, side == 1, thing), palm = Free(side, {0.7f, 1.9f, 0.3f}, 0, 20, 0), at = Then(palm, cabinhands::ToyInHand(s));
            }
            const Drawn d = DrawnHand(side, HandAt(palm, kHeld[what].hold, 1, kHeld[what].trigger), at);
            if (g_tell) {
                std::printf("     closing:");
                for (int k = 0; k <= 10; ++k) {
                    const Drawn o = DrawnHand(side, HandAt(palm, kHeld[what].hold, k * 0.1f, kHeld[what].trigger), at);
                    Judged q;
                    Judge(thing, f.hand[side], o.on, o.bones, 0.002f, q);
                    std::printf(" %.1f/%.1f", q.me.Most(), std::max(q.fingers, q.palm));
                }
                std::printf(" mm deep in the thing / in itself\n");
            }
            Judged j;
            Judge(thing, f.hand[side], d.on, d.bones, 0.001f, j);
            std::string apart;
            for (const auto& t : kTouch[what])
                if (t.set >= 0 && (j.me.gap[t.set] < t.least || j.me.gap[t.set] > t.most))
                    apart += std::string(" ") + kSetName[t.set] + " " + std::to_string(j.me.gap[t.set]).substr(0, 5);
            Check(j.Deepest() <= 1.5f && apart.empty(), (std::string("M3 ") + kHeld[what].name + (side ? ", the right hand" : ", the left hand")).c_str(),
                  "%.2f mm deep in it at the most, a finger %.2f in another, %.2f in the palm%s%s", j.me.Most(), j.fingers, j.palm, apart.empty() ? ", all on it that should be" : "; off:", apart.c_str());
            if (what == 2) {  // (a closed fist: no daylight beside the bar, the thumb lies over the fingers; and it is clear of what is round the handle)
                float place[12], from[3] = {};
                double mean = 0.0, wall = 1.0, panel = 1.0;
                M67 rod;
                AddRod(0.0f, 0.0f, g_bar.half, g_bar.faces, -0.16f, 0.16f, 0.002f, rod), Finished(rod);
                grenadedraw::Invert(d.on, place);
                for (const int v : f.hand[side].tris) {
                    float p[3], q[3];
                    PoseVertex(f.hand[side].v[static_cast<size_t>(v)], d.bones, p), grenadedraw::Transform(place, p, q);
                    wall = side ? std::min(wall, static_cast<double>(ToWall(q))) : wall, panel = std::min(panel, static_cast<double>(g_bar.z + q[2] - kPanelFront));
                }
                const double light = DaylightRound(f.hand[side], d.bones, d.on, rod, from, &mean);
                Check(light < 110.0 && wall > 0.001 && panel > 0.0, side ? "M3 the right fist closed on its bar" : "M3 the left fist closed on its bar",
                      "%.0f mm2 of daylight beside the bar at the most, %.1f mm from the wall, %.1f from the panel", light, wall * 1000, panel * 1000);
            }
            if (!folder.empty()) {
                const float middle[3] = {0.0f, what < 2 ? 0.075f : what == 2 ? -0.045f : 0.035f, 0.0f};
                grenadelook::Scene scene;
                HandScene(f.hand[side], d.bones, d.on, side == 1, scene);
                ThingScene(what == 2 ? bare : thing, side == 1, kSteel, scene);
                Shot shots[8];
                std::memcpy(shots, kRound, sizeof(shots));
                for (Shot& v : shots)
                    v.from[0] = side ? -v.from[0] : v.from[0];
                Shots(scene, middle, 0.24f, shots, 8, 4, 640, folder + "\\hands_" + kHeld[what].name + (side ? "_r" : "_l") + ".bmp", std::string(kHeld[what].name) + (side ? ", right" : ", left"));
            }
        }

    // The skin of the forearm and the glove's cuff, by the bones that turn about it: nowhere wrung thin, at the holds and however far a hand is turned about its forearm.
    // (Where the wrist is straight: a bent one's crease is no wringing.)
    const cabinfile::Mesh& m = *f.view.mesh("arms");
    struct Ring {
        uint32_t i;
        int side;
        double wide;
    };
    std::vector<Ring> skin;
    for (uint32_t i = 0; i < m.vertexCount; ++i) {
        const cabinfile::Vertex& v = f.view.vertices(m)[i];
        const seathands::Part p = seathands::PartOf(MainBone(v));
        if (p.side < 0)
            continue;
        const D at = FromFile().At({v.at[0], v.at[1], v.at[2]}), E = Bind(armik::kElbow, p.side), W = Bind(armik::kWrist, p.side), way = Norm(W - E), q = at - E;
        const double along = Dot(q, way), wide = Len(q - way * along);
        bool only = true;  // (no upper arm in it: the elbow's own crease is none either)
        for (int k = 0; k < 4; ++k)
            only = only && (!v.weight[k] || seathands::PartOf(g_rig.skeleton[v.bone[k]]).part < 3);
        if (only && along > 0.04 && along < armik::kFore - 0.005 && wide > 0.018)
            skin.push_back({i, p.side, wide});
    }
    const auto wrung = [&](const cabinhands::Bones& b, const Read& arm, int side) {
        const std::vector<D> at = Skinned(f, b);
        double least = 9;
        for (const Ring& r : skin)
            if (r.side == side) {
                const D q = at[r.i] - arm.elbow;
                least = std::min(least, Len(q - arm.fore * Dot(q, arm.fore)) / r.wide);
            }
        return least;
    };
    double atHolds = 9, least = 9, furthest = 0;
    for (int side = 0; side < 2; ++side)
        for (int what = 0; what < 2; ++what) {
            const cabinhands::Bones b = Bones(side, what ? HandAt(HandlePalm(side), Hold::kMonitor, 1) : HandAt(StickPalm(side), Hold::kStick, 1));
            atHolds = std::min(atHolds, wrung(b, ReadArm(g_rig, b, side), side));
        }
    Sampler sampler;
    int count = 0;
    for (int i = 0; i < 40000 && count < 400; ++i) {
        Joints j = sampler.Any();
        j.bend = 0;
        const int side = i & 1;
        const Seated s = InSeat(j, side, kMid);
        if (!Free(s, side, kMid))
            continue;
        const cabinhands::Bones b = Bones(side, HandAt(s.palm));
        const Read arm = ReadArm(g_rig, b, side);
        if (arm.bend > 10)
            continue;
        ++count, least = std::min(least, wrung(b, arm, side)), furthest = std::max(furthest, std::fabs(arm.twist));
    }
    Check(skin.size() > 500 && atHolds > 0.8 && least > 0.8, "M4 the forearm and the cuff nowhere wrung thin", "%zu points: %.2f of their distance from the bone at the holds, %.2f over %d hands turned up to %.0f degrees", skin.size(), atHolds, least, count, furthest);

    // The arms and the steel: does an edge of forearm, cuff or sleeve go through a face of the tank's?
    static cabinspace::Space space;
    if (Check(space.Make(f.view), "M5 the tank's steel")) {
        // How far each arm's skin is past a face of the steel, seen from the bone inside it.
        struct Sunk {
            double mm = 0;
            int points = 0;
            D at;
        };
        const auto sunk = [&](const cabinhands::Bones& b, Sunk& s) {
            const std::vector<D> at = Skinned(f, b);
            const Read arm[2] = {ReadArm(g_rig, b, 0), ReadArm(g_rig, b, 1)};
            for (uint32_t i = 0; i < m.vertexCount; ++i) {
                const cabinfile::Vertex& v = f.view.vertices(m)[i];
                const seathands::Part p = seathands::PartOf(MainBone(v));
                if (p.part < 0)
                    continue;
                const Read& a = arm[p.side];
                const D from = p.part >= 3 ? a.shoulder : a.elbow, way = (p.part >= 3 ? a.elbow : a.wrist) - from;
                const D axis = from + way * std::clamp(Dot(at[i] - from, way) / Dot(way, way), 0.0, 1.0), to = at[i] - axis;
                const double much = Len(to);
                if (much < 1e-4)
                    continue;
                const D u = to * (1 / much);
                cabinspace::Hit hit;
                if (!space.Ray({static_cast<float>(axis.x), static_cast<float>(axis.y), static_cast<float>(axis.z)}, {static_cast<float>(u.x), static_cast<float>(u.y), static_cast<float>(u.z)}, static_cast<float>(much), hit))
                    continue;
                ++s.points;
                if (const double deep = (much - hit.away) * 1000; deep > s.mm)
                    s.mm = deep, s.at = at[i];
            }
        };
        double deep = 0;
        std::string which;
        for (int what = 0; what < 2; ++what)
            for (float z : {0.58f, 0.50f, 0.42f, 0.34f, 0.26f, 0.20f}) {
                if (!what && z < 0.5f)
                    continue;
                for (float x : {0.77f, 0.798f, 0.83f}) {
                    Pose head = {{}, {x, 2.15f, z}};
                    Sunk s;
                    sunk(what ? Bones(HandAt(HandlePalm(0), Hold::kMonitor, 1), HandAt(HandlePalm(1), Hold::kMonitor, 1), head) : Bones(HandAt(StickPalm(0), Hold::kStick, 1), HandAt(StickPalm(1), Hold::kStick, 1), head), s);
                    if (g_tell && s.points)
                        std::printf("     %s eye %.3f %.2f: %d points, %.1f mm at %.3f %.3f %.3f\n", what ? "handles" : "sticks", x, z, s.points, s.mm, s.at.x, s.at.y, s.at.z);
                    if (s.mm > deep)
                        deep = s.mm, which = std::string(what ? "on the handles" : "on the sticks") + ", the eyes at " + std::to_string(x).substr(0, 5) + " " + std::to_string(z).substr(0, 4);
                }
            }
        Check(deep < 8.0, "M6 the arms clear of the steel, on the sticks and on the handles all the way in", "%.1f mm into it at the most%s%s", deep, which.empty() ? "" : ", ", which.c_str());
    }
    if (!folder.empty())
        Pictures(f, folder);
}

}  // namespace

int main(int argc, char** argv) {
    std::string folder;
    const char* file = nullptr;
    if (argc > 1 && std::strcmp(argv[1], "tell") == 0)
        g_tell = true, --argc, ++argv;
    if (argc > 2 && std::strcmp(argv[1], "pictures") == 0)
        folder = argv[2], file = argc > 3 ? argv[3] : nullptr;
    else if (argc > 1)
        file = argv[1];
    RigFound();
    FreeHand();
    Holds();
    Arms();
    RealHands();
    HeldArms();
    OnMeshes(CabinFile(file), folder);
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
