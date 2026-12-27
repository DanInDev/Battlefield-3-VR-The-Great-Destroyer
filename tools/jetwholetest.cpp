// The pilot's whole body in the player's own pictures in the jet's back seat (src/jetwhole.h), without the game.
// Usage: jetwholetest                                          the checks
//        jetwholetest --near <her mesh>                        her mesh's own nearest point ahead of an eye, over every head place the seat allows
//        jetwholetest --look <her mesh> <the jet's .tri> <folder>   her mesh posed by that code in the cockpit's mesh, from both eyes, as .bmp: to look at

#include "../src/armik.h"
#include "../src/handpose.h"
#include "../src/jetgrips.h"
#include "../src/jetgripsrun.h"
#include "../src/jetwhole.h"
#include "../src/jetwholerun.h"
#include "../src/pilotarms.h"
#include "../src/pilotbody.h"
#include "../src/seathands.h"
#include "../src/thumbsup.h"
#include "pilotlidsfile.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

bool g_known = false;              // (what src/jetwholerun.cpp asks of the mod: where the room stands in the jet)
float g_shift[3] = {};
std::vector<std::string> g_log;    // ... and its lines

namespace {

using seathands::At;
using seathands::Compose;
using seathands::Hands;

constexpr float kRad = 3.14159265f / 180.0f;

void Rigid(float yaw, float pitch, float roll, const float at[3], float* m) {  // degrees: left, up, tilted to the left
    const float cy = std::cos(yaw * kRad), sy = std::sin(yaw * kRad), cp = std::cos(pitch * kRad), sp = std::sin(pitch * kRad), cr = std::cos(roll * kRad), sr = std::sin(roll * kRad);
    const float y[12] = {cy, 0, sy, 0, 0, 1, 0, 0, -sy, 0, cy, 0}, x[12] = {1, 0, 0, 0, 0, cp, -sp, 0, 0, sp, cp, 0}, z[12] = {cr, -sr, 0, 0, sr, cr, 0, 0, 0, 0, 1, 0};
    float t[12];
    Compose(x, z, t);
    Compose(y, t, m);
    m[3] = at[0], m[7] = at[1], m[11] = at[2];
}
using jetwhole::Inverse;
// A head: how far from the seat's own eye (right, up, back, metres), where it looks (degrees left, up, tilted left); into the jet's frame.
struct Head {
    float off[3] = {};
    float yaw = 0, pitch = 0, roll = 0;
};
void SeatFromHead(const Head& h, float* m) {
    float room[12];
    const float at[3] = {h.off[0], h.off[1], h.off[2]};
    Rigid(h.yaw, h.pitch, h.roll, at, room);
    const float shift[3] = {-jetwhole::kHerEye[0], jetwhole::kHerEye[1], -jetwhole::kHerEye[2]};
    jetgrips::IntoMesh(shift, room, m);
}

// ---- hands as hands.cpp's SeatHandsStep makes them ----
enum What { kOff, kFree, kOnStick, kOnHandle, kOnAcross, kThumbUp };
struct Hand {
    What what = kFree;
    float palm[3] = {};              // kFree, kThumbUp: from the seat's own eye (right, up, back)
    float turn[3] = {};              // degrees: left, up, rolled
    float curl = 0.2f;
};
armik::Params ArmDefaults(bool right) {  // hands.cpp's
    armik::Params p;
    if (right)
        p.poleOut = 0.9f;
    p.flex = 100.0f, p.ext = 95.0f, p.radial = 45.0f, p.ulnar = 60.0f;
    p.share[0] = 0.5f, p.share[1] = 0.8f, p.share[2] = 1.0f;
    return p;
}
void Level(int side, float* m) {  // the bind pose's hand held out level: its fingers ahead, its palm down
    const float sx = side == 0 ? 1.0f : -1.0f;
    const float along[3] = {0.437f * sx, -0.544f, 0.716f}, palm[3] = {-0.639f * sx, -0.748f, -0.179f};
    float across[3] = {along[1] * palm[2] - along[2] * palm[1], along[2] * palm[0] - along[0] * palm[2], along[0] * palm[1] - along[1] * palm[0]};
    const float l = std::sqrt(across[0] * across[0] + across[1] * across[1] + across[2] * across[2]);
    const float ahead[3] = {0, 0, -1}, down[3] = {0, -1, 0}, over[3] = {-1, 0, 0};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i * 4 + j] = ahead[i] * along[j] + down[i] * palm[j] + over[i] * across[j] / l;
    m[3] = m[7] = m[11] = 0.0f;
}
void WristOf(const Hands& h, int side, float* hand) {  // (hands.cpp's ArmHand)
    float bone[12], at[3];
    seathands::GloveBone(h, side, side == 0 ? 1 : 32, bone);
    const float wrist[3] = {side == 0 ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
    At(bone, wrist, at);
    float x[3] = {bone[0], bone[4], bone[8]}, y[3] = {bone[1], bone[5], bone[9]};
    armik::detail::Normalize(x);
    armik::detail::Across(y, x);
    armik::detail::Normalize(y);
    const float z[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
    for (int i = 0; i < 3; ++i) {
        hand[i * 4] = x[i], hand[i * 4 + 1] = y[i], hand[i * 4 + 2] = z[i];
        hand[i * 4 + 3] = at[i] - (x[i] * wrist[0] + y[i] * wrist[1] + z[i] * wrist[2]);
    }
}
// body: the mod's own guess of where his body faces (pouch.cpp: it goes with a head turned past 35 degrees, and all the way in some seconds), degrees left of the jet's nose; her body doesn't.
Hands Make(const float* seatFromHead, const Hand hand[2], float body = 0.0f) {
    Hands h;
    float headFromSeat[12];
    Inverse(seatFromHead, headFromSeat);
    // The room's axes in the head's space, the mod's neck point, the body as it faces.
    float right[3], up[3], back[3], neck[3] = {jetwhole::kNeckAt[0], jetwhole::kNeckAt[1], jetwhole::kNeckAt[2]};
    for (int i = 0; i < 3; ++i)
        right[i] = -headFromSeat[4 * i], up[i] = headFromSeat[4 * i + 1], back[i] = -headFromSeat[4 * i + 2];
    for (int i = 0; i < 3; ++i) {
        const float r = right[i], b = back[i], c = std::cos(body * kRad), n = std::sin(body * kRad);
        right[i] = r * c - b * n, back[i] = r * n + b * c;
    }
    float in[2][12], wrist[2][3];
    for (int s = 0; s < 2; ++s) {
        const Hand& w = hand[s];
        if (w.what == kOff)
            continue;
        h.seen[s] = true;
        handpose::Fingers f;
        for (float& c : f.curl)
            c = w.what == kThumbUp ? 1.0f : w.curl;
        f.spread = 0.7f, f.slim = 1.0f;
        float glove[12];
        if (w.what >= kOnStick && w.what <= kOnAcross) {
            const int which = w.what == kOnStick ? jetgrips::kStick : w.what == kOnHandle ? jetgrips::kHandle : jetgrips::kAcross;
            jetgrips::HoldOf(which, s, glove);
            f.held = jetgrips::FingersOf(which, s), f.heldBy = 1.0f;
        } else {
            float turn[12], level[12], room[12], at[3];
            const float none[3] = {};
            Rigid(w.turn[0], w.turn[1], w.turn[2], none, turn);
            Level(s, level);
            Compose(turn, level, room);
            At(room, seathands::kPalm[s], at);
            for (int i = 0; i < 3; ++i)
                room[4 * i + 3] = w.palm[i] - at[i];
            const float shift[3] = {-jetwhole::kHerEye[0], jetwhole::kHerEye[1], -jetwhole::kHerEye[2]};
            jetgrips::IntoMesh(shift, room, glove);
            if (w.what == kThumbUp)
                f.held = thumbsup::kPose[thumbsup::kPilot], f.heldBy = 1.0f;
        }
        Compose(headFromSeat, glove, h.glove[s]);
        if (s == 0)
            handpose::Pose(f, 1.0f, h.left);
        else
            handpose::PoseRight(f, 1.0f, h.right);
        WristOf(h, s, in[s]);
        const float joint[3] = {s == 0 ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
        At(in[s], joint, wrist[s]);
    }
    // (the chest turned by how far apart the two hands are along the body, as PlaceForearms has it)
    float blade = 0.0f;
    if (h.seen[0] && h.seen[1])
        for (int i = 0; i < 3; ++i)
            blade += (wrist[1][i] - wrist[0][i]) * back[i] * 100.0f * kRad;
    blade = std::clamp(blade, -45.0f * kRad, 45.0f * kRad);
    float left[3], behind[3];
    for (int i = 0; i < 3; ++i)
        left[i] = -right[i] * std::cos(blade) - back[i] * std::sin(blade), behind[i] = -right[i] * std::sin(blade) + back[i] * std::cos(blade);
    for (int s = 0; s < 2; ++s) {
        float shoulder[3], out[3];
        for (int i = 0; i < 3; ++i) {
            out[i] = s == 0 ? -right[i] : right[i];
            shoulder[i] = neck[i] + (s == 0 ? left[i] : -left[i]) * 0.164f - up[i] * 0.16f + behind[i] * 0.02f;
            h.chest[i] += 0.5f * shoulder[i];
        }
        if (!h.seen[s])
            continue;
        armik::State state;
        armik::Result r;
        armik::Solve(in[s], shoulder, out, up, back, s == 1, ArmDefaults(s == 1), state, r);
        std::memcpy(h.forearm[s], r.frame, sizeof(r.frame));
        std::memcpy(h.forearm[s][3], r.upper, sizeof(r.upper));
        armik::Collar(left, up, behind, r.shoulder, s == 1, 1.0f, h.forearm[s][4]);
        std::memcpy(h.fold[s], r.fold, sizeof(r.fold));
        h.arm[s] = true;
    }
    h.haveChest = true;
    return h;
}
// The body for those hands and that head, and each arm to it.
struct Whole : jetwhole::Worn {
    jetwhole::Pose pose;
};
Whole Wear(const float* seatFromHead, const Hands& h) {
    Whole w;
    float headFromSeat[12];
    Inverse(seatFromHead, headFromSeat);
    w.pose = jetwhole::Sit(seatFromHead);
    jetwhole::Place(w.pose, headFromSeat, w.body);
    jetwhole::Join(h, w);
    return w;
}

#include "jetwholelook.inc"

// ---- the checks ----
int g_counted = 0, g_failed = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-3s %s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted, g_failed += !pass;
}
// Every head place the seat's room lets the eyes have (metres right, up, back of the seat's own eye), looking about: to each side as far as a neck goes, down and up, tilted.
template <class F>
void Heads(int coarse, F&& f) {
    for (float x = -0.16f; x < 0.17f; x += 0.08f * coarse)
        for (float y = -0.40f; y < 0.06f; y += 0.075f * coarse)
            for (float z = -0.28f; z < 0.23f; z += 0.085f * coarse)
                for (float yaw = -90; yaw < 91; yaw += 30.0f * coarse)
                    for (float pitch = -85; pitch < 41; pitch += 21.0f * coarse)
                        for (float roll = -20; roll < 21; roll += 20.0f * coarse)
                            f(Head{{x, y, z}, yaw, pitch, roll});
}
float Far(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
void Checks() {
    // Her own place for the seat's own eye.
    float seat[12];
    SeatFromHead(Head{}, seat);
    jetwhole::Pose p = jetwhole::Sit(seat);
    float moved = 0.0f;
    for (int i = 0; i < 12; ++i)
        moved = std::max(moved, std::fabs(p.trunk[i] - (i % 5 == 0 ? 1.0f : 0.0f)));
    Report("b1", "a head at the seat's own eye looking ahead: her body as her clip has it", p.fits && moved < 1e-4f && Far(p.neck, jetwhole::kHerNeck) < 1e-4f, "%.2g off, an eye %.1f cm from her", moved, p.clear * 100);

    // Clear of the eyes at every place.
    int heads = 0, out = 0;
    float least = 1e9f, most = 0.0f, lean = 0.0f, deepest = 0.0f;
    Heads(1, [&](const Head& h) {
        SeatFromHead(h, seat);
        const jetwhole::Pose q = jetwhole::Sit(seat);
        ++heads, out += !q.fits;
        least = std::min(least, q.clear), most = std::max(most, q.sunk), lean = std::max(lean, std::fabs(q.ahead));
        deepest = std::max(deepest, q.longer < 0.99f ? q.sunk : 0.0f);
    });
    Report("b2", "every head place the seat allows, looking everywhere: nothing of her nearer to an eye than the near cut, her body never left out", out == 0 && least > jetwhole::kTooNear, "%d heads, %d without her; %.1f cm the nearest, sunk %.0f cm at the most, leant %.0f degrees",
           heads, out, least * 100, most * 100, lean / kRad);

    // Under and behind the head: her neck by the player's own where a trunk can be.
    float apart = 0.0f;
    int leant = 0;
    for (float x = -0.15f; x < 0.16f; x += 0.05f)
        for (float z = -0.20f; z < 0.11f; z += 0.05f) {
            Head h{{x, -0.5f * (x * x + z * z) / 0.6f, z}, 0, 0, 0};
            SeatFromHead(h, seat);
            const jetwhole::Pose q = jetwhole::Sit(seat);
            float neck[3], on[3];
            At(seat, jetwhole::kNeckAt, neck);
            for (int i = 0; i < 3; ++i)
                on[i] = neck[i] - (i == 0 ? 0.0f : i == 1 ? jetwhole::kHerEye[1] + jetwhole::kNeckAt[1] - jetwhole::kHerNeck[1] : jetwhole::kHerEye[2] - jetwhole::kNeckAt[2] - jetwhole::kHerNeck[2]);
            apart = std::max(apart, Far(on, q.neck)), ++leant;
        }
    Report("b3", "a head leaning up to 20 cm ahead, 10 back and 15 to a side: her neck stays under it", apart < 0.045f, "%d leans, %.1f cm apart at the most", leant, apart * 100);

    // Smooth: a head going its ways in small steps moves her by no more than a few times as much; the legs are not the head's at all.
    float fastest = 0.0f;
    float before[2][3];
    bool have = false;
    Head was;
    for (int n = 0; n < 7200; ++n) {
        const float t = n / 72.0f;
        Head h{{0.15f * std::sin(1.3f * t), -0.12f + 0.16f * std::sin(0.7f * t), -0.03f + 0.22f * std::sin(0.9f * t)}, 80 * std::sin(1.1f * t), -30 + 55 * std::sin(1.7f * t), 15 * std::sin(0.8f * t)};
        SeatFromHead(h, seat);
        const jetwhole::Pose q = jetwhole::Sit(seat);
        if (have)
            for (int s = 0; s < 2; ++s)
                fastest = std::max(fastest, Far(q.shoulder[s], before[s]));
        std::memcpy(before, q.shoulder, sizeof(before));
        have = true;
    }
    Report("b4", "100 seconds of a head going about the whole seat at up to 95 degrees a second: her shoulders never jump from one picture to the next", fastest < 0.025f, "%.1f mm the most in a picture", fastest * 1000);

    // The arms.
    const What holds[][2] = {{kOnHandle, kOnStick}, {kOnHandle, kOnHandle}, {kOnAcross, kOnStick}, {kOnStick, kOnHandle}};
    // (each: how the head is turned and how the mod's own guess of his body is by then: as the head arrives, 35 degrees behind it, and once it has settled)
    const float turned[][2] = {{0, 0}, {60, 25}, {60, 60}, {90, 55}, {90, 90}, {-60, -25}, {-60, -60}, {-90, -55}, {-90, -90}};
    float gives = 0.0f, over = 0.0f, longest = 0.0f, shortest = 9.0f, elbow = 0.0f;
    int arms = 0, unsolved = 0, beyond = 0;
    for (const auto& w : holds)
        for (const auto& yaw : turned)
            for (const float ahead : {0.0f, 0.08f, 0.15f})
                for (const float side : {-0.10f, 0.0f, 0.10f})
                    for (const float pitch : {0.0f, -30.0f, -60.0f}) {
                        SeatFromHead(Head{{side, 0, -ahead}, yaw[0], pitch, 0}, seat);
                        const Hand hand[2] = {{w[0]}, {w[1]}};
                        const Hands h = Make(seat, hand, yaw[1]);
                        const Whole x = Wear(seat, h);
                        for (int s = 0; s < 2; ++s) {
                            ++arms, unsolved += !x.arm[s].have;
                            longest = std::max(longest, x.arm[s].longer), shortest = std::min(shortest, x.arm[s].longer);
                            const float b[3] = {s == 0 ? armik::kElbow[0] : -armik::kElbow[0], armik::kElbow[1], armik::kElbow[2]};
                            float e[3], f[3];
                            At(x.arm[s].upper, b, e), At(h.forearm[s][3], b, f);
                            elbow = std::max(elbow, Far(e, f));
                            // (an elbow farther from her than an arm is long: that much more, it can't be helped without stretching it)
                            const float more = std::max(Far(e, x.body.shoulder[s]) + jetwhole::kGive - armik::kUpper, 0.0f);
                            beyond += more > jetwhole::kGive;
                            gives = std::max(gives, more > 0.0f ? 0.0f : x.arm[s].gives), over = std::max(over, x.arm[s].gives - jetwhole::kGive - more);
                        }
                    }
    Report("b5", "hands on the stick and the handles, a head upright, leaning, nodding and turned 60 and 90 degrees aside with his body behind it and come along: each upper arm on its elbow, never longer than an arm, its end in her armhole", unsolved == 0 && longest <= 1.0f && elbow < 1e-4f && gives < jetwhole::kGive + 1e-4f && over < 1e-4f,
           "%d arms; the shoulder gives %.1f cm at the most, but for the %d with the elbow farther off than an arm; the arm %.2f to %.2f of its length, the elbow %.3f mm off", arms, gives * 100, beyond, shortest, longest, elbow * 1000);

    // ... and no jump of it: a head going from side to side with the hands held, his body after it by pouch.cpp's rule.
    float quickest = 0.0f, ends[2][3], body = 0.0f;
    have = false;
    for (int n = 0; n < 2880; ++n) {
        const float t = n / 72.0f, yaw = 95.0f * std::sin(0.9f * t);
        SeatFromHead(Head{{-0.08f * std::sin(0.9f * t), -0.03f, -0.05f + 0.08f * std::sin(0.5f * t)}, yaw, -40 + 25 * std::sin(1.3f * t), 0}, seat);
        body = std::clamp(body, yaw - 35.0f, yaw + 35.0f);
        const Hand hand[2] = {{n < 1440 ? kOnHandle : kOnStick}, {n < 1440 ? kOnStick : kOnHandle}};
        have = have && n != 1440;
        const Hands h = Make(seat, hand, body);
        const Whole x = Wear(seat, h);
        for (int s = 0; s < 2; ++s) {
            const float b[3] = {s == 0 ? armik::kShoulder[0] : -armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
            float e[3];
            At(x.arm[s].upper, b, e), At(seat, e, e);
            if (have)
                quickest = std::max(quickest, Far(e, ends[s]));
            std::memcpy(ends[s], e, sizeof(e));
        }
        have = true;
    }
    Report("b9", "40 seconds of a head going from side to side at up to 86 degrees a second, the hands held: her sleeves' tops never jump from one picture to the next", quickest < 0.025f, "%.1f mm the most in a picture", quickest * 1000);

    // A hand not seen: its arm gone from her shoulder on, all of it on one point; the body there.
    int whole = 0, left = 0;
    SeatFromHead(Head{}, seat);
    const Hand one[2] = {{kOff}, {kOnStick}};
    const Hands h = Make(seat, one);
    const Whole x = Wear(seat, h);
    const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    for (const pilotarms::Draw& d : pilotarms::kDraws) {
        float palette[dimaarms::kPaletteBones * 12] = {};
        seathands::Palette(h, id, d.bones, d.boneCount, palette);
        jetwhole::Dress(x.body, x.arm, h.seen, id, d.bones, d.boneCount, palette);
        for (int k = 0; k < d.boneCount; ++k) {
            const seathands::Part part = seathands::PartOf(d.bones[k]);
            const float* m = palette + 12 * k;
            const bool point = std::fabs(m[0]) + std::fabs(m[1]) + std::fabs(m[2]) + std::fabs(m[4]) + std::fabs(m[5]) + std::fabs(m[6]) < 1e-5f;
            if (part.kind != seathands::Kind::kBody && part.side == 0 && d.bones[k] != jetwhole::kLeftCollar)
                left += !point;
            else
                whole += point;
        }
    }
    Report("b6", "the left controller not seen: that arm gone from her shoulder on, nothing else", whole == 0 && left == 0, "%d of its bones still there, %d others gone", left, whole);

    int bad = 0;
    const bool points = !pilotlidsfile::Missing("jetwholetest b7");  // (her mesh's own: a local file; without it their numbers alone)
    for (int s = 0; s < 5; ++s) {
        const jetwhole::Lid lid = jetwhole::LidOf(s);
        for (int i = 0; i < lid.count; ++i)
            bad += lid.own && (lid.index[i] >= jetwhole::kLidPoints || jetwhole::RingOf(lid.index[i]).section != s);
        for (int t = 0; points && lid.own && t < lid.count; ++t)
            for (int j = 0; j < 4; ++j)
                bad += ((pilotlidsfile::Get().point[lid.index[t]][3] >> (8 * j)) & 255) && static_cast<int>((pilotlidsfile::Get().point[lid.index[t]][2] >> (8 * j)) & 255) >= pilotarms::kDraws[s].boneCount;
    }
    Report("b7", "the lids of her open rings: the colour's triangles and the depth's, as many, of points and bones their draws have", bad == 0 && jetwhole::LidOf(0).count + jetwhole::LidOf(1).count == jetwhole::LidOf(3).count && !jetwhole::LidOf(2).count && !jetwhole::LidOf(4).count,
           "%d triangles, %d bad", jetwhole::LidOf(3).count / 3, bad);

    // A hand seen with no arm solved from it: her body not with it (its sleeve would be a sheet from her shoulder to the forearm).
    Hands bare = h;
    bare.arm[1] = false;
    Whole torn = Wear(seat, bare);
    float out_[dimaarms::kPaletteBones * 12] = {};
    const bool whole_ = jetwhole::Dress(torn.body, torn.arm, bare.seen, id, pilotarms::kDraws[3].bones, pilotarms::kDraws[3].boneCount, out_);
    Report("b10", "a hand seen without its arm (arms.txt \"off\"): her arms alone, as before", !torn.body.have && !whole_ && x.body.have, "her body %s", whole_ ? "drawn" : "left out");

    // In a shot of the game's with the player's own hands in it: her body as in his own pictures, whatever the head does; decided once a picture, for both eyes.
    const pilotarms::Draw& deep = pilotarms::kDraws[pilotbody::kBodyDepth];
    const float origin[3] = {3.1f, -2.4f, 1.7f};
    float jet[12];  // the jet in the draws' space
    Rigid(37.0f, -12.0f, 55.0f, origin, jet);
    float game[dimaarms::kPaletteBones * 12] = {};
    for (int k = 0; k < deep.boneCount; ++k)
        if (const int at = jetwhole::SeatOf(deep.bones[k]); at >= 0)
            Compose(jet, jetwhole::kSeated[at].at, game + 12 * k);
    float shotOff = 0.0f;
    int shots = 0, without = 0, twice = 0;
    jetwhole::Shot shot;
    uint32_t frame = 0;
    const Hand both[2] = {{kOnHandle}, {kOnStick}};
    Heads(2, [&](const Head& at) {
        float toView[12];
        SeatFromHead(at, seat);
        Compose(jet, seat, toView);
        const Hands on = Make(seat, both);
        const Whole own = Wear(seat, on);
        shot.Step(pilotbody::kBodyDepth, ++frame, game, deep.bones, deep.boneCount, toView, toView, on);
        const jetwhole::Worn* w = shot.Of(frame);
        ++shots, without += !w;
        if (!w)
            return;
        for (int b = 0; b < jetwhole::kSeats; ++b)
            for (int n = 0; n < 12; ++n)
                shotOff = std::max(shotOff, std::fabs(w->body.bone[b][n] - own.body.bone[b][n]));
        const float kept = w->body.bone[0][3];
        toView[3] += 0.064f;  // (the other eye's draw of the same picture)
        shot.Step(pilotbody::kBodyDepth, frame, game, deep.bones, deep.boneCount, toView, toView, on);
        twice += !shot.Of(frame) || shot.Of(frame)->body.bone[0][3] != kept;
    });
    Report("b11", "her body in a shot of the game's with his own hands: where it is in his own pictures, one and the same for both eyes", without == 0 && twice == 0 && shotOff < 2e-4f && !shot.Of(frame + 1), "%d heads, %d without her, %d not the same twice; %.3f mm off",
           shots, without, twice, shotOff * 1000);

    // ... with her own arms as the game moves them: palettes as the game sends them (her hands on the handle and the stick, her head at her own eye).
    SeatFromHead(Head{}, seat);
    float toHers[12];
    Compose(jet, seat, toHers);
    const Hands hers = Make(seat, both);
    const Whole herself = Wear(seat, hers);
    static float sent[pilotarms::kDrawCount][dimaarms::kPaletteBones * 12], got[dimaarms::kPaletteBones * 12];
    for (int s = 0; s < pilotarms::kDrawCount; ++s) {
        const pilotarms::Draw& d = pilotarms::kDraws[s];
        seathands::Palette(hers, toHers, d.bones, d.boneCount, sent[s]);
        jetwhole::Dress(herself.body, herself.arm, hers.seen, toHers, d.bones, d.boneCount, sent[s]);
        for (int k = 0; k < d.boneCount; ++k) {  // (a clip's arm is as long as it is and its end is on her collar)
            const seathands::Part part = seathands::PartOf(d.bones[k]);
            if (part.kind != seathands::Kind::kSleeve)
                continue;
            float* m = sent[s] + 12 * k;
            if (part.part == 3) {
                Compose(toHers, hers.forearm[part.side][3], m);
                continue;
            }
            const float joint[3] = {part.side == 0 ? armik::kShoulder[0] : -armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
            float is[3], on[3];
            At(hers.forearm[part.side][3], joint, is), At(toHers, is, is);
            Compose(toHers, herself.body.bone[jetwhole::SeatOf(d.bones[k])], m);
            At(m, joint, on);
            for (int r = 0; r < 3; ++r)
                m[4 * r + 3] += is[r] - on[r];
        }
    }
    jetwhole::Scene scene;
    float trunkOff = 0.0f, elbowOff = 0.0f, ownGives = 0.0f, near2 = 1e9f;
    int touched = 0, scenes = 0, none = 0, unlike = 0;
    const auto each = [&](const Head& at, bool whole2) {
        float toView[12];
        SeatFromHead(at, seat);
        Compose(jet, seat, toView);
        const jetwhole::Pose q = jetwhole::Sit(seat);
        scene.Step(pilotbody::kBodyDepth, ++frame, sent[pilotbody::kBodyDepth], deep.bones, deep.boneCount, toView);
        ++scenes, none += !scene.Of(frame);
        if (!scene.Of(frame))
            return;
        near2 = std::min(near2, scene.pose.clear);
        float upperIn[2][12] = {};
        for (int s = 0; s < pilotarms::kDrawCount; ++s) {
            const pilotarms::Draw& d = pilotarms::kDraws[s];
            std::memcpy(got, sent[s], sizeof(got));
            scene.Dress(d.bones, d.boneCount, got);
            for (int k = 0; k < d.boneCount; ++k) {
                const int bone = d.bones[k];
                const seathands::Part part = seathands::PartOf(bone);
                if (jetwhole::Trunk(bone) && bone != jetwhole::kLeftCollar && bone != jetwhole::kRightCollar) {
                    float in[12], want[12];
                    Compose(q.trunk, jetwhole::kSeated[jetwhole::SeatOf(bone)].at, in);
                    Compose(jet, in, want);
                    for (int n = 0; n < 12; ++n)
                        trunkOff = std::max(trunkOff, std::fabs(want[n] - got[12 * k + n]));
                } else if (part.kind != seathands::Kind::kSleeve) {
                    touched += std::memcmp(got + 12 * k, sent[s] + 12 * k, 48) != 0;  // (her hands, her forearms, her legs)
                } else if (part.part == 3) {
                    const float b[3] = {part.side == 0 ? armik::kElbow[0] : -armik::kElbow[0], armik::kElbow[1], armik::kElbow[2]};
                    float e[3], f[3];
                    At(got + 12 * k, b, e), At(sent[s] + 12 * k, b, f);
                    elbowOff = std::max(elbowOff, Far(e, f));
                    if (s == pilotbody::kBodyDepth && (bone == 46 || bone == 119))
                        std::memcpy(upperIn[part.side], got + 12 * k, 48);
                    else if ((bone == 46 || bone == 119) && s < pilotbody::kBodyDepth && whole2)
                        unlike += std::memcmp(upperIn[part.side], got + 12 * k, 48) != 0 && upperIn[part.side][0] != 0.0f;
                }
            }
        }
        for (int s = 0; s < 2; ++s) {
            const float b[3] = {s == 0 ? armik::kElbow[0] : -armik::kElbow[0], armik::kElbow[1], armik::kElbow[2]};
            const float end[3] = {s == 0 ? armik::kShoulder[0] : -armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
            const float* upper = sent[pilotbody::kBodyDepth] + 12 * pilotbody::EntryOf(deep.bones, deep.boneCount, s == 0 ? 46 : 119);
            float e[3], joint[3], was[3];
            At(upper, b, e), At(upper, end, was), At(scene.trunk, was, joint);
            ownGives = std::max(ownGives, scene.gives[s] - std::max(Far(e, joint) - armik::kUpper, 0.0f));
        }
    };
    Heads(2, [&](const Head& at) { each(at, true); });
    Report("b12", "... with her own arms: her trunk where it is in his own pictures, her hands, forearms and legs exactly the game's, her elbows too, her sleeves' tops in her armholes, never left out",
           none == 0 && touched == 0 && unlike == 0 && trunkOff < 3e-4f && elbowOff < 2e-4f && ownGives < jetwhole::kGive + 0.012f && near2 > jetwhole::kTooNear,
           "%d heads, %d without her; her trunk %.2f mm off, %d of the game's own bones touched, the elbows %.2f mm off, a shoulder gives %.1f cm; %.1f cm from an eye at the least; %d entries not alike in the depth and the colour",
           scenes, none, trunkOff * 1000, touched, elbowOff * 1000, ownGives * 100, near2 * 100, unlike);
    // (her own head, looking ahead: all of her as the game has it)
    float asSent = 0.0f;
    scene.Step(pilotbody::kBodyDepth, ++frame, sent[pilotbody::kBodyDepth], deep.bones, deep.boneCount, toHers);
    std::memcpy(got, sent[pilotbody::kBodyDepth], sizeof(got));
    scene.Dress(deep.bones, deep.boneCount, got);
    for (int n = 0; n < 12 * deep.boneCount; ++n)
        asSent = std::max(asSent, std::fabs(got[n] - sent[pilotbody::kBodyDepth][n]));
    // (a camera of the game's 1.5 m off her eye: nothing of her moved)
    float away[12], awayOff = 0.0f;
    std::memcpy(away, toHers, sizeof(away));
    away[7] += 1.5f;
    scene.Step(pilotbody::kBodyDepth, ++frame, sent[pilotbody::kBodyDepth], deep.bones, deep.boneCount, away);
    for (int n = 0; n < 12; ++n)
        awayOff = std::max(awayOff, std::fabs(scene.trunk[n] - (n % 5 == 0 ? 1.0f : 0.0f)));
    Report("b13", "... her own head looking ahead, or a camera that isn't at her eyes at all: she's as the game has her", asSent < 2e-4f && scene.Of(frame) && awayOff < 2e-4f, "%.3f mm off, %.3f mm", asSent * 1000, awayOff * 1000);
    // (smooth, in the seat and leaning 23 degrees to the pod's camera and back, the hips turning and the legs staying: the clip BombEntryCam1p)
    float quick2 = 0.0f, last[2][3] = {};
    int gone = 0;
    have = false;
    static float moving[dimaarms::kPaletteBones * 12];
    for (int n = 0; n < 7200; ++n) {
        const float t2 = n / 72.0f, turned2 = 23.3f * std::max(std::sin(0.8f * t2), 0.0f);
        Head at{{0.15f * std::sin(1.3f * t2), -0.12f + 0.16f * std::sin(0.7f * t2), -0.03f + 0.22f * std::sin(0.9f * t2)}, 80 * std::sin(1.1f * t2), -30 + 55 * std::sin(1.7f * t2), 15 * std::sin(0.8f * t2)};
        float about[12], turn2[12], leaned[12], toView[12];
        const float zero[3] = {};
        Rigid(0.0f, -turned2, 0.0f, zero, turn2);
        for (int r = 0; r < 3; ++r)
            turn2[4 * r + 3] = jetwhole::kHerHips[r] - (turn2[4 * r] * jetwhole::kHerHips[0] + turn2[4 * r + 1] * jetwhole::kHerHips[1] + turn2[4 * r + 2] * jetwhole::kHerHips[2]);
        Compose(jet, turn2, leaned);
        jetwhole::Inverse(jet, about);
        SeatFromHead(at, seat);
        Compose(leaned, seat, toView);  // (the camera goes with her)
        std::memcpy(moving, sent[pilotbody::kBodyDepth], sizeof(moving));
        for (int k = 0; k < deep.boneCount; ++k)
            if (const int b = deep.bones[k]; seathands::PartOf(b).kind != seathands::Kind::kBody || jetwhole::Trunk(b)) {
                float in[12];
                Compose(about, moving + 12 * k, in);
                Compose(leaned, in, moving + 12 * k);
            }
        scene.Step(pilotbody::kBodyDepth, ++frame, moving, deep.bones, deep.boneCount, toView);
        gone += !scene.Of(frame);
        std::memcpy(got, moving, sizeof(got));
        scene.Dress(deep.bones, deep.boneCount, got);
        for (int s = 0; s < 2; ++s) {
            const float b[3] = {s == 0 ? armik::kShoulder[0] : -armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
            float e[3], in[3];
            At(got + 12 * pilotbody::EntryOf(deep.bones, deep.boneCount, s == 0 ? 46 : 119), b, e), At(about, e, in);
            if (have)
                quick2 = std::max(quick2, Far(in, last[s]));
            std::memcpy(last[s], in, sizeof(in));
        }
        have = true;
    }
    Report("b14", "... 100 seconds of a head going about in such a shot, she leaning to the pod's camera and back: never gone, her sleeves' tops never jump", gone == 0 && quick2 < 0.035f, "%d pictures without her, %.1f mm the most in a picture", gone, quick2 * 1000);

    // The game's side: no place of the room known, then her, then the word off.
    const float turn[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, place[3] = {0.02f, 1.15f, 0.01f};
    bool steps = jetwholerun::Step(&h, turn, place) == nullptr && g_log.empty();
    Sleep(550);
    steps = steps && jetwholerun::Step(&h, turn, place) == nullptr && g_log.size() == 1 && g_log[0].find("isn't known yet") != std::string::npos;
    g_known = true;
    g_shift[0] = -place[0] - jetwhole::kHerEye[0], g_shift[1] = jetwhole::kHerEye[1] - place[1], g_shift[2] = -jetwhole::kHerEye[2] - place[2];
    const jetwhole::Worn* worn = jetwholerun::Step(&h, turn, place);
    steps = steps && worn && worn->body.have && worn->arm[1].have && !worn->arm[0].have && g_log.size() == 1;
    jetwholerun::g_drawn += 10;
    for (int i = 0; i < 3; ++i)
        jetwholerun::Step(&h, turn, place);
    steps = steps && g_log.size() == 2 && g_log[1].find("her hips 73 cm under your eyes and 1 cm behind them") != std::string::npos;
    steps = steps && jetwholerun::Step(&bare, turn, place) == nullptr;
    Sleep(550);
    steps = steps && jetwholerun::Step(&bare, turn, place) == nullptr && g_log.size() == 3 && g_log[2].find("no arm was solved") != std::string::npos;
    char off[] = "jetwhole 0\n";
    jetwholerun::ReadWords(off);
    steps = steps && jetwholerun::Step(&h, turn, place) == nullptr && g_log.size() == 4;
    jetwholerun::ReadWords(nullptr);
    Report("b8", "the game's side: her arms alone with no place of the room known, said after half a second; her body then, said once as it's first drawn; none with \"jetwhole 0\"", steps && jetwholerun::On(), "%zu lines: %s", g_log.size(),
           g_log.size() > 1 ? g_log[1].c_str() : "none");
}
// --near: her mesh itself (the suit and the harness; the arms are the player's), the nearest of it ahead of an eye within 110 degrees, over the seat.
int Near(const char* herMesh) {
    Mesh mesh;
    if (!mesh.Read(herMesh))
        return 1;
    float least = 1e9f;
    Head at;
    int heads = 0, under = 0;
    Heads(2, [&](const Head& h) {
        float seat[12];
        SeatFromHead(h, seat);
        const Hand none[2] = {{kOff}, {kOff}};
        const Hands hands = Make(seat, none);
        const Whole w = Wear(seat, hands);
        const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        std::vector<Tri> tris;
        Put(mesh, hands, w, id, tris, true);
        float here = 1e9f;
        for (const Tri& t : tris)
            for (const auto& p : t.p)
                for (const float eye : {-pilotbody::kEyes, pilotbody::kEyes})
                    if (p[2] < 0.0f && std::fabs(p[0] - eye) < -1.43f * p[2] && std::fabs(p[1]) < -1.43f * p[2])
                        here = std::min(here, -p[2]);
        ++heads, under += here < 0.06f;
        if (here < least)
            least = here, at = h;
    });
    std::printf("%d heads: the nearest of her mesh ahead of an eye %.1f cm (at %.2f %.2f %.2f, %.0f left, %.0f up, %.0f tilted); %d heads with some nearer than 6 cm\n", heads, least * 100, at.off[0], at.off[1], at.off[2],
                at.yaw, at.pitch, at.roll, under);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 5 && std::string(argv[1]) == "--look")
        return Look(argv[2], argv[3], argv[4]);
    if (argc == 3 && std::string(argv[1]) == "--near")
        return Near(argv[2]);
    Checks();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}

// ---- what src/jetwholerun.cpp asks of the mod ----
namespace jetgripsrun {
bool RoomShift(float* shift) {
    std::memcpy(shift, g_shift, sizeof(g_shift));
    return g_known;
}
}  // namespace jetgripsrun
namespace logx {
void Write(const char* fmt, ...) {
    char line[2048];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx
