// The arms of hands that hold a mounted gun with its muzzle well down (src/heldarms.h, docs/research/mounted_gun.md 20.9), without the game: a made-up gunner of the
// game's on each mounted gun's own numbers, who tips with the gun, and the player, who doesn't; every draw of the arms in both eyes from 15 degrees up to the
// gun's lower stop, his head looking about.
//   a7 a gun that goes 34 degrees down: once his own, his own to its stop
//   a  the arms before his eyes: both eyes the same, whole and rigid, joint on joint, never near an eye, no jump; every draw of a picture the one arm; the old rule shown failing
//   b  what is left alone: the gun level or up, the hands and fingers, a free hand's side, an arm not known yet
//   w  the word, and where it is hooked in
// Usage: heldarmstest (from the project's folder). The exit code is the number of failed checks.

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../src/gunhang.h"
#include "../src/heldarms.h"
#include "../src/turretwords.h"

namespace {

using mountgun::kDeg;
using mountgun::V3;

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

float Apart(const float* a, const float* b) {
    float d = 0.0f;
    for (int i = 0; i < 3; ++i)
        d += (a[i] - b[i]) * (a[i] - b[i]);
    return std::sqrt(d);
}
void Put(const V3& v, float* o) { o[0] = v.x, o[1] = v.y, o[2] = v.z; }

// The gun's frame: x to the left, y up, z ahead, its pivot the origin. The player's head stands behind it.
struct Scene {
    mountgun::Geometry g;
    V3 eye;                      // the middle between his eyes with his head level
    float pitch = 0.0f;          // the muzzle, up positive
    float yaw = 0.0f, nod = 0.0f;  // his head's look, to the left and up
    float trail = 0.0f;          // how far his body has stayed behind his head, to the left (pouch.cpp: up to 35 degrees in a swing)
    V3 shoulder{0.17f, -0.45f, -0.06f};  // the game's gunner's, from his eyes with the gun level
    armik::State games[2];

    explicit Scene(int mount) {
        roofgun::GeometryOf(mount, roofgun::Words{}, g);
        eye = g.eye - g.pivot;
    }
    // The head's space into the world: x right, y up, z back.
    void Head(float* m) const {
        const V3 forward = mountgun::Turn(yaw, mountgun::Tilt(nod, V3{0.0f, 0.0f, 1.0f})), up = mountgun::Turn(yaw, mountgun::Tilt(nod, V3{0.0f, 1.0f, 0.0f}));
        const V3 back = forward * -1.0f, right = roofgun::Cross(up, back);
        const V3 at = eye;
        const float r[12] = {right.x, up.x, back.x, at.x, right.y, up.y, back.y, at.y, right.z, up.z, back.z, at.z};
        std::memcpy(m, r, sizeof(r));
    }
    // The game's hand on its handle, and its arm to a shoulder that tips with the gun (its own arms' solver stands in for its animation: rigid, jointed).
    struct GamesArm {
        float hand[12], fore[3][12], upper[12], collar[12];
    };
    GamesArm Games(int s) {
        GamesArm a;
        const float sx = s == 0 ? 1.0f : -1.0f;
        // (the fingers ahead and a little up, the palm inwards; its palm on the handle)
        const V3 f = mountgun::Tilt(pitch, V3{-0.25f * sx, 0.35f, 0.90f}), in = mountgun::Tilt(pitch, V3{-1.0f * sx, 0.0f, 0.0f});
        float f1[3], n1[3], b1[3], f0[3], n0[3], b0[3];
        Put(f, f1), Put(in, n1);
        for (int i = 0; i < 3; ++i)
            f0[i] = (armik::kWrist[i] - armik::kElbow[i]) * (i == 0 ? sx : 1.0f), n0[i] = armik::kPalm[i] * (i == 0 ? sx : 1.0f);
        armik::detail::Normalize(f1), armik::detail::Normalize(f0);
        armik::detail::Across(n1, f1), armik::detail::Normalize(n1);
        armik::detail::Across(n0, f0), armik::detail::Normalize(n0);
        armik::detail::Cross(f1, n1, b1), armik::detail::Cross(f0, n0, b0);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                a.hand[4 * i + j] = f1[i] * f0[j] + n1[i] * n0[j] + b1[i] * b0[j];
        float handle[3];
        Put(mountgun::Tilt(pitch, g.handle[s]), handle);
        heldarms::PutAt(a.hand, seathands::kPalm[s], handle);
        // (its shoulders 45 cm under his eyes with the gun level, 6 cm behind them)
        float shoulder[3], out[3], up[3], back[3], left[3];
        Put(mountgun::Tilt(pitch, eye + V3{this->shoulder.x * sx, this->shoulder.y, this->shoulder.z}), shoulder);
        Put(mountgun::Tilt(pitch, V3{sx, 0.0f, 0.0f}), out), Put(mountgun::Tilt(pitch, V3{1.0f, 0.0f, 0.0f}), left);
        Put(mountgun::Tilt(pitch, V3{0.0f, 1.0f, 0.0f}), up), Put(mountgun::Tilt(pitch, V3{0.0f, 0.0f, -1.0f}), back);
        armik::Params p;
        armik::Result r;
        armik::Solve(a.hand, shoulder, out, up, back, s == 1, p, games[s], r);
        std::memcpy(a.fore, r.frame, sizeof(a.fore)), std::memcpy(a.upper, r.upper, sizeof(a.upper));
        armik::Collar(left, up, back, r.shoulder, s == 1, 1.0f, a.collar);
        return a;
    }
    static void Palette(const GamesArm (&a)[2], const dimaarms::Row& row, float (*out)[12]) {
        const float body[12] = {1, 0, 0, 0, 0, 1, 0, -0.6f, 0, 0, 1, -0.9f};
        for (int k = 0; k < row.count; ++k) {
            const seathands::Part p = seathands::PartOf(row.bones[k]);
            const float* m = p.side < 0 ? body : p.part < 0 ? a[p.side].hand : p.part <= 2 ? a[p.side].fore[p.part] : p.part == 3 ? a[p.side].upper : a[p.side].collar;
            std::memcpy(out[k], m, 12 * sizeof(float));
        }
    }
    // His own body, in the head's space: his shoulders 17 cm to a side, 26 cm under his eyes and 9 behind them, whatever way he looks.
    heldarms::Body Own() const {
        heldarms::Body b;
        float head[12], toHead[12];
        Head(head);
        heldarms::Inverse(head, toHead);
        float axes[3][3];
        Put(mountgun::Turn(trail, V3{1.0f, 0.0f, 0.0f}), axes[0]), Put(V3{0.0f, 1.0f, 0.0f}, axes[1]), Put(mountgun::Turn(trail, V3{0.0f, 0.0f, -1.0f}), axes[2]);
        float* const to[3] = {b.left, b.up, b.back};
        for (int k = 0; k < 3; ++k)
            armik::detail::Rotate(toHead, axes[k], to[k]);
        for (int s = 0; s < 2; ++s) {
            float at[3];
            Put(eye + mountgun::Turn(trail, V3{s == 0 ? 0.17f : -0.17f, -0.26f, -0.09f}), at);
            seathands::At(toHead, at, b.shoulder[s]);
            b.params[s].flex = 100.0f, b.params[s].ext = 95.0f, b.params[s].radial = 45.0f, b.params[s].ulnar = 60.0f;
            b.params[s].share[0] = 0.5f, b.params[s].share[1] = 0.8f, b.params[s].share[2] = 1.0f;
            b.params[s].poleOut = s == 0 ? 0.4f : 0.9f;
        }
        b.have = true;
        return b;
    }
};

const int kRows[5] = {dimaarms::kGlovesRow, 1, dimaarms::kForearmsRow, dimaarms::kSleevesRow, 4};

struct Seen {
    float elbow[2][3], shoulder[2][3], wrist[2][3];
};
// One draw of a picture, for one eye; the bones left in palette. own: as Over says.
void Draw(Scene& s, heldarms::Arms& arms, uint32_t frame, const Scene::GamesArm (&games)[2], int rowIndex, int eye, const float closed[2], bool old, float (*palette)[12], bool own[2],
          double* eyeAt, bool* drewIn = nullptr) {
    const dimaarms::Row& row = dimaarms::kMarineRows[rowIndex];
    float head[12];
    s.Head(head);
    const float along = eye == 0 ? -0.032f : 0.032f;
    float middle[3], toDraw[12];
    double at[3];
    float rows[9];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            rows[3 * j + i] = head[4 * i + j];
        at[i] = head[4 * i + 3] + head[4 * i] * along;
        eyeAt[i] = at[i];
    }
    seathands::ToDraw(rows, at, along, nullptr, toDraw);
    for (int i = 0; i < 3; ++i)
        middle[i] = static_cast<float>(at[i]) - rows[i] * along;
    Scene::Palette(games, row, palette);
    own[0] = own[1] = false;
    if (!old)
        heldarms::Over(arms, s.Own(), closed, toDraw, middle, frame, row.bones, row.count, palette[0], own);
    const double told[3] = {middle[0], middle[1], middle[2]};
    float fold[3];
    const float nape[3] = {0.0f, -0.26f, 0.09f};
    seathands::At(toDraw, nape, fold);
    const bool any = gunhang::Retract(old ? at : told, fold, row.bones, row.count, palette[0], old ? nullptr : own);
    if (drewIn)
        *drewIn = any;
}
int EntryOf(const dimaarms::Row& r, int a, int b = -1) {
    const int e = dimaarms::IndexIn(r.bones, r.count, a);
    return e >= 0 || b < 0 ? e : dimaarms::IndexIn(r.bones, r.count, b);
}

void Arms() {
    const float closed[2] = {1.0f, 1.0f};
    float eyes = 0.0f, oldEyes = 0.0f, rowsApart = 0.0f, nearest = 1e9f, nearestUpper = 1e9f, gap = 0.0f, bent = 0.0f, step = 0.0f, levelMoved = 0.0f, handMoved = 0.0f, over = 0.0f, look = 0.0f;
    float from = 1e9f, whole = 1e9f, sweptStep = 0.0f;
    int draws = 0, drew = 0, unknown = 0;
    for (int mount = 0; mount < roofgun::kMountCount; ++mount)
        for (int way = 0; way < 3; ++way) {  // (looking ahead; down along the gun; to a side and about)
            Scene s(mount);
            heldarms::Arms arms;
            Seen last{};
            bool have = false;
            for (int k = 0; k <= 700; ++k) {
                s.pitch = std::fmax(15.0f - 0.05f * k, s.g.pitchMin / kDeg) * kDeg;
                s.nod = way == 0 ? 0.0f : way == 1 ? s.pitch - 0.35f : -0.4f + 0.5f * std::sin(k * 0.021f);
                s.yaw = way == 2 ? 1.0f * std::sin(k * 0.013f) : 0.0f;
                const Scene::GamesArm games[2] = {s.Games(0), s.Games(1)};
                Seen seen[2]{}, oldSeen[2]{};
                bool haveSeen[2] = {};
                for (int n = 0; n < 10; ++n) {
                    const int row = kRows[(n / 2 + k) % 5], eye = n % 2;
                    const dimaarms::Row& r = dimaarms::kMarineRows[row];
                    float palette[dimaarms::kPaletteBones][12], before[dimaarms::kPaletteBones][12], was[dimaarms::kPaletteBones][12];
                    double at[3];
                    bool own[2], in = false;
                    Scene::Palette(games, r, before);
                    Draw(s, arms, static_cast<uint32_t>(1000 + k), games, row, eye, closed, false, palette, own, at, &in);
                    ++draws, drew += in;
                    const float e[3] = {static_cast<float>(at[0]), static_cast<float>(at[1]), static_cast<float>(at[2])};
                    for (int side = 0; side < 2; ++side) {
                        if (row == 1 && side == 0)
                            continue;  // (the gloves' depth pass has the left hand's fingers alone)
                        if (!own[side] && k > 0)
                            ++unknown;
                        const int fore = EntryOf(r, side == 0 ? 47 : 121), upper = EntryOf(r, side == 0 ? 45 : 118), collar = EntryOf(r, side == 0 ? 44 : 117), root = EntryOf(r, side == 0 ? 50 : 123);
                        const float wristBind[3] = {side == 0 ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
                        float wrist[3], elbow[3], hand[3];
                        seathands::At(palette[fore], wristBind, wrist), seathands::At(palette[fore], gunhang::kElbow[side], elbow);
                        seathands::At(games[side].hand, wristBind, hand);
                        gap = std::fmax(gap, Apart(wrist, hand));
                        if (root >= 0)
                            for (int i = 0; i < 12; ++i)
                                handMoved = std::fmax(handMoved, std::fabs(palette[root][i] - before[root][i]));
                        nearest = std::fmin(nearest, gunhang::FromLine(elbow, wrist, e));
                        std::memcpy(seen[eye].wrist[side], wrist, sizeof(wrist));
                        if (upper >= 0) {
                            float top[3], bottom[3];
                            seathands::At(palette[upper], gunhang::kElbow[side], bottom), seathands::At(palette[upper], gunhang::kShoulder[side], top);
                            gap = std::fmax(gap, Apart(bottom, elbow));
                            nearestUpper = std::fmin(nearestUpper, gunhang::FromLine(bottom, top, e));
                            if (row == dimaarms::kSleevesRow) {
                                std::memcpy(seen[eye].shoulder[side], top, sizeof(top)), std::memcpy(seen[eye].elbow[side], elbow, sizeof(elbow));
                                haveSeen[eye] = true;
                                float joint[3];
                                seathands::At(palette[collar], gunhang::kShoulder[side], joint);
                                gap = std::fmax(gap, Apart(joint, top));
                                // (the same picture by the old rule: how much of the arm each eye has)
                                double oldAt[3];
                                bool none[2];
                                Draw(s, arms, static_cast<uint32_t>(1000 + k), games, row, eye, closed, true, was, none, oldAt);
                                oldSeen[eye].shoulder[side][0] = was[upper][0] * was[upper][0] + was[upper][1] * was[upper][1] + was[upper][2] * was[upper][2];
                            }
                        }
                        for (int b = 0; b < r.count; ++b) {
                            const seathands::Part p = seathands::PartOf(r.bones[b]);
                            if (p.side != side)
                                continue;
                            for (int i = 0; i < 3; ++i) {
                                const float* m = palette[b] + 4 * i;
                                if (p.part != 4)
                                    bent = std::fmax(bent, std::fabs(std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]) - 1.0f));
                            }
                            if (s.pitch >= -1.0f * kDeg || p.part < 0)
                                for (int i = 0; i < 12; ++i)
                                    (p.part < 0 ? handMoved : levelMoved) = std::fmax(p.part < 0 ? handMoved : levelMoved, std::fabs(palette[b][i] - before[b][i]));
                        }
                    }
                }
                for (int side = 0; side < 2; ++side) {
                    if (arms.arm[side].over > 0.0f)
                        from = std::fmin(from, -s.pitch / kDeg);
                    if (arms.arm[side].over >= 1.0f)
                        whole = std::fmin(whole, -s.pitch / kDeg);
                    over = std::fmax(over, arms.arm[side].over);
                    if (haveSeen[0] && haveSeen[1]) {
                        eyes = std::fmax(eyes, std::fmax(Apart(seen[0].elbow[side], seen[1].elbow[side]), Apart(seen[0].shoulder[side], seen[1].shoulder[side])));
                        oldEyes = std::fmax(oldEyes, std::fabs(std::sqrt(oldSeen[0].shoulder[side][0]) - std::sqrt(oldSeen[1].shoulder[side][0])));
                    }
                    if (have)
                        (way == 2 ? sweptStep : step) = std::fmax(way == 2 ? sweptStep : step, std::fmax(Apart(seen[0].elbow[side], last.elbow[side]), Apart(seen[0].shoulder[side], last.shoulder[side])));
                }
                last = seen[0], have = true;
            }
        }
    // His head turned about over a gun held still, its muzzle at the stop: the arm stays where it is in the world.
    for (int mount = 0; mount < roofgun::kMountCount; ++mount) {
        Scene s(mount);
        heldarms::Arms arms;
        s.pitch = -16.0f * kDeg;
        const Scene::GamesArm games[2] = {s.Games(0), s.Games(1)};
        float lo[2][3], hi[2][3];
        for (int k = 0; k < 400; ++k) {
            s.yaw = 1.2f * std::sin(k * 0.05f), s.nod = -0.3f + 0.6f * std::sin(k * 0.031f);
            float palette[dimaarms::kPaletteBones][12];
            double at[3];
            bool own[2];
            for (int row : {dimaarms::kGlovesRow, dimaarms::kSleevesRow}) {
                Draw(s, arms, static_cast<uint32_t>(k), games, row, k % 2, closed, false, palette, own, at);
                for (int side = 0; side < 2 && row == dimaarms::kSleevesRow && k > 20; ++side) {
                    float elbow[3];
                    seathands::At(palette[EntryOf(dimaarms::kMarineRows[row], side == 0 ? 47 : 121)], gunhang::kElbow[side], elbow);
                    for (int i = 0; i < 3; ++i)
                        lo[side][i] = k == 21 ? elbow[i] : std::fmin(lo[side][i], elbow[i]), hi[side][i] = k == 21 ? elbow[i] : std::fmax(hi[side][i], elbow[i]);
                }
            }
        }
        for (int side = 0; side < 2; ++side)
            look = std::fmax(look, Apart(lo[side], hi[side]));
    }
    Report("a1", "both eyes have the same arm at every angle of the muzzle, whatever way he looks; by the old rule one had it whole and the other an open sleeve", eyes < 2e-4f && oldEyes > 0.6f,
           "%d draws, %.3f mm apart at the most; the old rule: %.2f of an arm", draws, eyes * 1000.0f, oldEyes);
    Report("a2", "whole and rigid: wrist on the hand, forearm on upper arm on collar, nothing drawn in, nothing stretched", gap < 5e-4f && bent < 2e-3f && drew == 0, "%.2f mm at the widest joint, %.4f of a bone's length, %d drawn in",
           gap * 1000.0f, bent, drew);
    Report("a3", "nothing of an arm near an eye: the upper arm's middle line 17 cm off at least, the forearm's 15", nearestUpper > 0.17f && nearest > 0.15f && over >= 1.0f, "%.1f and %.1f cm; over from %.1f degrees down, his own from %.1f",
           nearestUpper * 100.0f, nearest * 100.0f, from, whole);
    Report("a4", "no jump: 0.05 degrees of the muzzle move an elbow or a shoulder a little", step < 0.012f && sweptStep < 0.02f, "%.1f mm at the most, %.1f with his head turning", step * 1000.0f, sweptStep * 1000.0f);
    Report("a5", "his head turning over a gun held still: the elbows stay where they are", look < 0.002f, "%.2f mm", look * 1000.0f);
    Report("b1", "the gun level or up: every bone as the game has it; the hands and fingers at any angle", levelMoved == 0.0f && handMoved == 0.0f, "%.6f, %.6f", levelMoved, handMoved);
    Report("b2", "every draw after the first picture knows its arms", unknown == 0, "%d didn't", unknown);
}

// An eye's first draw of him is the body's depth, whose bones lack the right hand's own; the gloves and the sleeves that bring it come after. With the hand moving against its forearm
// from picture to picture (the game's own animation of a firing gunner) every draw of a picture still has the one arm.
void OneArmForAll() {
    const float closed[2] = {1.0f, 1.0f};
    const int order[4] = {4, dimaarms::kGlovesRow, dimaarms::kForearmsRow, dimaarms::kSleevesRow};
    const bool lacks = dimaarms::IndexIn(dimaarms::kMarineRows[4].bones, dimaarms::kMarineRows[4].count, 123) < 0 && dimaarms::IndexIn(dimaarms::kMarineRows[4].bones, dimaarms::kMarineRows[4].count, 121) >= 0;
    Scene s(1);
    heldarms::Arms arms;
    s.pitch = -20.0f * kDeg;
    float apart = 0.0f, moves = 0.0f, was[2][12] = {};
    for (int k = 0; k < 200; ++k) {
        Scene::GamesArm games[2] = {s.Games(0), s.Games(1)};
        for (int side = 0; side < 2; ++side) {
            // (the hand turned about its wrist: up to three degrees, a twentieth of a second from one to the other)
            const float wrist[3] = {side == 0 ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]}, axis[3] = {0.6f, 0.0f, 0.8f};
            float at[3];
            seathands::At(games[side].hand, wrist, at);
            const float about[3] = {at[0], at[1], at[2]};
            armik::detail::TurnPlacement(games[side].hand, axis, 0.05f * std::sin(k * 1.9f), about);
            float byFore[12], in[12];
            heldarms::Inverse(games[side].fore[0], byFore);
            seathands::Compose(byFore, games[side].hand, in);
            if (k)
                for (int i = 0; i < 12; ++i)
                    moves = std::fmax(moves, std::fabs(in[i] - was[side][i]));
            std::memcpy(was[side], in, sizeof(in));
        }
        float first[151][3][3] = {};  // (by the skeleton's bone: three points 5 cm beside the elbow, as this picture's first draw with it has them)
        bool have[151] = {};
        for (int n = 0; n < 8; ++n) {
            const int row = order[n % 4], eye = n / 4;
            const dimaarms::Row& r = dimaarms::kMarineRows[row];
            float palette[dimaarms::kPaletteBones][12];
            double at[3];
            bool own[2];
            Draw(s, arms, static_cast<uint32_t>(50 + k), games, row, eye, closed, false, palette, own, at);
            for (int e = 0; e < r.count && k; ++e) {
                const int bone = r.bones[e];
                const seathands::Part p = seathands::PartOf(bone);
                if (bone > 150 || p.side < 0 || p.part < 0 || !own[p.side])
                    continue;
                for (int i = 0; i < 3; ++i) {
                    float beside[3] = {gunhang::kElbow[p.side][0], gunhang::kElbow[p.side][1], gunhang::kElbow[p.side][2]}, there[3];
                    beside[i] += 0.05f;
                    seathands::At(palette[e], beside, there);
                    if (!have[bone])
                        std::memcpy(first[bone][i], there, sizeof(there));
                    apart = std::fmax(apart, Apart(there, first[bone][i]));
                }
                have[bone] = true;
            }
        }
    }
    Report("a6", "a hand that moves against its forearm: the arm's depth and its colours the same in both eyes, though the depth's draw comes first and lacks the right hand", lacks && moves > 0.05f && apart < 2e-4f, "%.3f mm apart; the hand by %.3f a picture",
           apart * 1000.0f, moves);
}

// The Humvee's gun goes 34 degrees down (the Abrams' 19): its gunner's shoulders, 25 cm under the player's eyes with the gun level, rise past them and 35 cm over them, and are far from them again
// there. Once gone over the arms stay his own, from below, down to the stop; by the distance alone they went back to the game's from 26 degrees on, level from the sides at 28 to 30, from above at
// 32, their sleeves torn from there to the chest below (the film of 2026-12-23 13:48; HELD_ALL=1 prints it degree by degree).
void PastHisEyes() {
    const float closed[2] = {1.0f, 1.0f};
    float least = 1.0f, highest = -1e9f, elbows = -1e9f, games = -1e9f, oldBest = 0.0f, oldLast = 1.0f, level = 0.0f, step = 0.0f;
    int guns = 0;
    for (int mount = 0; mount < roofgun::kMountCount; ++mount) {
        Scene s(mount);
        s.shoulder = {0.20f, -0.25f, -0.12f};
        const float stop = s.g.pitchMin / kDeg;
        if (stop > -30.0f)
            continue;
        ++guns;
        heldarms::Arms arms;
        float was[2] = {-1.0f, -1.0f};
        for (int k = 0; k <= 400; ++k) {
            const float down = std::fmin(0.1f * k, -stop);
            s.pitch = -down * kDeg;
            const Scene::GamesArm now[2] = {s.Games(0), s.Games(1)};
            float palette[dimaarms::kPaletteBones][12];
            double at[3];
            bool own[2];
            const dimaarms::Row& sleeves = dimaarms::kMarineRows[dimaarms::kSleevesRow];
            Draw(s, arms, static_cast<uint32_t>(k), now, dimaarms::kGlovesRow, 0, closed, false, palette, own, at);
            Draw(s, arms, static_cast<uint32_t>(k), now, dimaarms::kSleevesRow, 0, closed, false, palette, own, at);
            if (k < 2)
                continue;
            for (int side = 0; side < 2; ++side) {
                float top[3], bend[3], elbow[3], shoulder[3], eyes[3];
                seathands::At(palette[EntryOf(sleeves, side == 0 ? 45 : 118)], gunhang::kShoulder[side], top);
                seathands::At(palette[EntryOf(sleeves, side == 0 ? 47 : 121)], gunhang::kElbow[side], bend);
                seathands::At(now[side].fore[0], gunhang::kElbow[side], elbow), seathands::At(now[side].upper, gunhang::kShoulder[side], shoulder);
                Put(s.eye, eyes);
                const float byDistance = 1.0f - gunhang::ArmShare(gunhang::FromLine(elbow, shoulder, eyes), heldarms::kOwn, heldarms::kGames), over = arms.arm[side].over;
                if (std::getenv("HELD_ALL") && k % 10 == 0)
                    std::printf("     %.0f down, %s: his own %.2f, by the distance alone %.2f; the game's shoulder %+.0f cm from his eyes' height, its elbow %+.0f; drawn %+.0f and %+.0f\n", down, side ? "right" : "left", over,
                                byDistance, (shoulder[1] - eyes[1]) * 100.0f, (elbow[1] - eyes[1]) * 100.0f, (top[1] - eyes[1]) * 100.0f, (bend[1] - eyes[1]) * 100.0f);
                if (down >= 12.0f) {
                    least = std::fmin(least, over);
                    highest = std::fmax(highest, top[1] - eyes[1]), elbows = std::fmax(elbows, bend[1] - eyes[1]), games = std::fmax(games, shoulder[1] - eyes[1]);
                    oldBest = std::fmax(oldBest, byDistance);
                }
                if (down >= -stop)
                    oldLast = std::fmin(oldLast, byDistance);
                if (down <= 1.0f)
                    level = std::fmax(level, std::fabs(over - byDistance));
                if (was[side] >= 0.0f)
                    step = std::fmax(step, std::fabs(over - was[side]));
                was[side] = over;
            }
        }
    }
    Report("a7", "a gun that goes further down than the Abrams': his own arms, from below, all the way to its stop; by the distance alone the game's came back there, from above", guns >= 1 && least >= 1.0f && highest < -0.15f &&
           elbows < 0.0f && oldBest > 0.9f && oldLast < 0.1f && games > 0.25f && level < 0.05f && step < 0.05f,
           "%d such guns; at least %.2f his own from 12 degrees down on, his shoulder and elbow %+.0f and %+.0f cm from the height of his eyes at the most, the game's shoulder up to %+.0f; by the distance alone %.2f at its best and %.2f at "
           "the stop; with the gun level %.2f apart; %.3f the most in 0.1 degrees", guns, least, highest * 100.0f, elbows * 100.0f, games * 100.0f, oldBest, oldLast, level, step);
}

void LeftAlone() {
    // One hand on the gun: the other side as the game has it (its own hand is drawn there: turrethands.h), and Retract looks after it.
    Scene s(1);
    heldarms::Arms arms;
    s.pitch = -18.0f * kDeg;
    const Scene::GamesArm games[2] = {s.Games(0), s.Games(1)};
    float palette[dimaarms::kPaletteBones][12], before[dimaarms::kPaletteBones][12];
    double at[3];
    bool own[2], first[2];
    const float right[2] = {0.0f, 1.0f}, both[2] = {1.0f, 1.0f};
    const dimaarms::Row& sleeves = dimaarms::kMarineRows[dimaarms::kSleevesRow];
    // (the seat's first draw is the sleeves': its hand isn't known: left to Retract, told from between his eyes)
    s.pitch = -22.0f * kDeg;
    const Scene::GamesArm lower[2] = {s.Games(0), s.Games(1)};
    Draw(s, arms, 1, lower, dimaarms::kSleevesRow, 0, both, false, palette, first, at);
    s.pitch = -18.0f * kDeg;
    const float* drawnIn = palette[EntryOf(sleeves, 118)];
    const float share = std::sqrt(drawnIn[0] * drawnIn[0] + drawnIn[1] * drawnIn[1] + drawnIn[2] * drawnIn[2]);
    Draw(s, arms, 1, games, dimaarms::kGlovesRow, 0, right, false, palette, own, at);
    Scene::Palette(games, sleeves, before);
    float head[12], toDraw[12], rows[9], middle[3];
    s.Head(head);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            rows[3 * j + i] = head[4 * i + j];
        at[i] = middle[i] = head[4 * i + 3];
    }
    seathands::ToDraw(rows, at, 0.0f, nullptr, toDraw);
    std::memcpy(palette, before, sizeof(palette));
    heldarms::Over(arms, s.Own(), right, toDraw, middle, 2, sleeves.bones, sleeves.count, palette[0], own);
    float moved[2] = {};
    for (int k = 0; k < sleeves.count; ++k)
        if (const seathands::Part p = seathands::PartOf(sleeves.bones[k]); p.side >= 0)
            for (int i = 0; i < 12; ++i)
                moved[p.side] = std::fmax(moved[p.side], std::fabs(palette[k][i] - before[k][i]));
    Report("b3", "one hand on the gun: that arm alone", !own[0] && own[1] && moved[0] == 0.0f && moved[1] > 0.05f, "left %.3f, right %.3f", moved[0], moved[1]);
    Report("b4", "an arm whose hand isn't known yet is drawn in as before", !first[0] && !first[1] && share < 0.5f, "%.2f of it left", share);
    // No body known, a draw's space not known: nothing.
    std::memcpy(palette, before, sizeof(palette));
    heldarms::Body none;
    heldarms::Over(arms, none, both, toDraw, middle, 3, sleeves.bones, sleeves.count, palette[0], own);
    const float broken[12] = {};
    bool own2[2];
    heldarms::Over(arms, s.Own(), both, broken, middle, 4, sleeves.bones, sleeves.count, palette[0], own2);
    Report("b5", "without his body or the draw's own space nothing is touched", !own[0] && !own[1] && !own2[0] && !own2[1] && std::memcmp(palette, before, sizeof(before[0]) * sleeves.count) == 0, "-");
    // The solver's memory after a long gap: the arm of a hand that takes the gun again is there at once, not swung in from the old one.
    Scene t(1);
    heldarms::Arms kept;
    float swing = 0.0f, place[2][3] = {};
    for (int k = 0; k < 2; ++k) {
        t.pitch = -18.0f * kDeg;
        t.games[0] = t.games[1] = armik::State{};
        const Scene::GamesArm now[2] = {t.Games(0), t.Games(1)};
        if (k == 1)
            kept.arm[0].now.pole[0] = -1.0f, kept.arm[0].now.pole[1] = 0.5f, kept.arm[0].now.have = true;
        const uint32_t frame = k == 0 ? 5u : 5u + heldarms::kGap + 20u;
        Draw(t, kept, frame, now, dimaarms::kGlovesRow, 0, both, false, palette, own, at);
        Draw(t, kept, frame, now, dimaarms::kSleevesRow, 0, both, false, palette, own, at);
        Draw(t, kept, frame + 1, now, dimaarms::kSleevesRow, 0, both, false, palette, own, at);
        seathands::At(palette[EntryOf(sleeves, 47)], gunhang::kElbow[0], place[k]);
    }
    swing = Apart(place[0], place[1]);
    Report("b6", "after a gap of frames an arm begins afresh", swing < 1e-4f, "%.2f mm", swing * 1000.0f);
}

std::string Source(const char* path) {
    std::string out;
    if (FILE* f = std::fopen(path, "rb")) {
        char part[65536];
        for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
            out.append(part, n);
        std::fclose(f);
    }
    return out;
}

void Words() {
    char off[] = "turretarms 0\n", none[] = "turrethang 1\n";
    const turretwords::Words a = turretwords::Take(off), b = turretwords::Take(none);
    Report("w1", "\"turretarms\": on without its line, 0 the old way", !a.on[turretwords::kArms] && b.on[turretwords::kArms] && a.on[turretwords::kHang], "%d %d", a.on[turretwords::kArms], b.on[turretwords::kArms]);
    const std::string run = Source("src/roofrun.cpp"), hands = Source("src/roofhands.inc");
    if (run.empty()) {
        std::printf("w2   SKIP  no src here\n");
        return;
    }
    const bool over = run.find("heldarms::Over(g_heldArms, body, closed, toDraw, middle, frame, d.bones, d.count, onGun[0], own);") != std::string::npos;
    const bool retract = run.find("gunhang::Retract(ownArms ? told : seen.eye, fold, d.bones, d.count, onGun[0], ownArms ? own : nullptr);") != std::string::npos;
    const bool body = hands.find("roofrun::SetHands(&out, &body);") != std::string::npos;
    Report("w2", "hooked in: his body handed on, the arms gone over before what's left is drawn in", over && retract && body, "%d %d %d", over, retract, body);
}

}  // namespace

// Every gun to its lower stop, his body behind his head or up to 35 degrees to a side of it: his own elbows stay bent. Straightened, their sleeves hung wrung from the elbow up to the wrist
// (2026-12-23 13:44:03 and 14:38: the wrists up to 66 cm from his shoulders, the arm's two bones are 56).
void NeverStraight() {
    const float closed[2] = {1.0f, 1.0f};
    float least = 180.0f, step = 0.0f, farthest = 0.0f, brought = 0.0f, hand = 0.0f, nearest = 1e9f, under = 1e9f;
    int looked = 0;
    for (int mount = 0; mount < roofgun::kMountCount; ++mount)
        for (int way = 0; way < 7; ++way) {
            Scene s(mount);
            heldarms::Arms arms;
            float was[2] = {-1.0f, -1.0f};
            const float stop = s.g.pitchMin / kDeg;
            for (int k = 0; k <= 700; ++k) {
                s.trail = (way < 5 ? 17.5f * (way - 2) : 35.0f * std::sin(0.012f * k) * (way == 5 ? 1.0f : -1.0f)) * kDeg;
                s.pitch = std::fmax(5.0f - 0.1f * k, stop) * kDeg;
                const Scene::GamesArm now[2] = {s.Games(0), s.Games(1)};
                float palette[dimaarms::kPaletteBones][12], head[12];
                double at[3];
                bool own[2];
                const dimaarms::Row& sleeves = dimaarms::kMarineRows[dimaarms::kSleevesRow];
                Draw(s, arms, static_cast<uint32_t>(k), now, dimaarms::kGlovesRow, 0, closed, false, palette, own, at);
                Draw(s, arms, static_cast<uint32_t>(k), now, dimaarms::kSleevesRow, 0, closed, false, palette, own, at);
                s.Head(head);
                const heldarms::Body body = s.Own();
                for (int side = 0; side < 2; ++side) {
                    if (k < 2 || arms.arm[side].over < 1.0f) {
                        was[side] = -1.0f;
                        continue;
                    }
                    const float bind[3] = {side == 0 ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
                    float top[3], bend[3], wrist[3], held[3], own0[3], a[3], b[3];
                    seathands::At(palette[EntryOf(sleeves, side == 0 ? 45 : 118)], gunhang::kShoulder[side], top);
                    seathands::At(palette[EntryOf(sleeves, side == 0 ? 47 : 121)], gunhang::kElbow[side], bend);
                    seathands::At(palette[EntryOf(sleeves, side == 0 ? 47 : 121)], bind, wrist);
                    seathands::At(now[side].hand, bind, held), seathands::At(head, body.shoulder[side], own0);
                    for (int i = 0; i < 3; ++i)
                        a[i] = bend[i] - top[i], b[i] = wrist[i] - bend[i];
                    const float cosine = armik::detail::Dot(a, b) / std::sqrt(armik::detail::Dot(a, a) * armik::detail::Dot(b, b));
                    const float is = std::acos(std::fmax(-1.0f, std::fmin(1.0f, cosine))) / kDeg;
                    float eyes[3];
                    Put(s.eye, eyes);
                    nearest = std::fmin(nearest, std::fmin(gunhang::FromLine(bend, top, eyes), gunhang::FromLine(wrist, bend, eyes))), under = std::fmin(under, eyes[1] - top[1]);
                    ++looked, least = std::fmin(least, is), farthest = std::fmax(farthest, Apart(held, own0)), brought = std::fmax(brought, Apart(top, own0)), hand = std::fmax(hand, Apart(wrist, held));
                    if (was[side] >= 0.0f)
                        step = std::fmax(step, std::fabs(is - was[side]));
                    was[side] = is;
                }
            }
        }
    Report("a8", "every gun to its lower stop, his body up to 35 degrees behind his head: his elbows stay bent, his wrists on his hands", looked > 5000 && least > 38.0f && step < 3.0f && brought < 0.27f && hand < 0.002f && nearest > 0.17f && under > 0.15f,
           "%d arms; bent by %.1f degrees at the least, %.1f the most in 0.1 degrees of the muzzle; the wrist up to %.0f cm from his shoulder, that brought along by %.1f cm at the most, still %.1f cm under his eyes, no "
           "arm nearer to them than %.1f; the wrist %.1f mm off its hand",
           looked, least, step, farthest * 100.0f, brought * 100.0f, under * 100.0f, nearest * 100.0f, hand * 1000.0f);
}

int main() {
    Arms();
    NeverStraight();
    OneArmForAll();
    PastHisEyes();
    LeftAlone();
    Words();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
