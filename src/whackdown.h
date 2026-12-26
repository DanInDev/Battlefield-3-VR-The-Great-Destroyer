#pragma once
// A claymore whacked down stands where the hand put it, at once: the rules (docs/research/charges.md, section 8). Pure, no game call: src/charges.cpp and
// src/whackrun.cpp drive it in the game, tools/whackdowntest.cpp runs it against the game's own rule made again.
//
// Why the first way lost them (read in the game's own code, bf3_mem.exe):
//   - The start written for the shot (InitialPosition) was never used: with ForceSpawnToCamera on, as the claymore's data has it, the game's shot place
//     (011EE6F0) leaves the start out and 00A5CB30 puts the camera's place there. The mine began at the player's EYE.
//   - A mine that attaches (ExplosionPackEntity, 00A14200) casts a ray from its start 3 m along its own FORWARD, which is the shot's InitialDirection, and
//     where that meets something no steeper than 45 degrees it's fixed at once. The direction written was the game's aim. So a mine whacked down while
//     crouched stuck to the floor 2 to 3 m ahead, where the aim from the eye met it (or fell from the eye where that ray met nothing), never at the hand.
// The cure: ForceSpawnToCamera and SpawnVisualAtWeaponBone off for the placing (as the thrown M67's, whose start is then the written one: filmed), the
// start kBack back from the spot along a steep way down that has the held claymore's own heading, and that way as its direction: the game's own ray meets
// the spot itself, within a step of the game's and turned as it was held. Should the ray miss, the mine falls the last centimetres along the same way.
//
// weapon.txt "whackdown 0": all of it off, the first way back. "whackstart <cm> <degrees> <m/s>": the start's way back, its steepness and speed.
// "chargesolid 0": the claymore in the hand goes into what it's pushed at in the picture, as before (KeepOut below).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "chargerules.h"
#include "grenade.h"
#include "grenadedraw.h"

namespace whackdown {

namespace gd = grenade::detail;

constexpr bool kOnByDefault = true;

struct Words {
    bool on = kOnByDefault;
    bool solid = true;       // the one in the hand kept out of what it's pushed at
    float back = 0.10f;      // m: the start this far back from the spot
    float steep = 75.0f;     // degrees under level: the way it goes from there
    float speed = 1.0f;      // m/s along it (only a mine whose ray missed ever needs it)
};
// One line of weapon.txt: whether it was one of these.
inline bool ReadLine(const char* line, Words& w) {
    if (const char* rest = charge::RestOf(line, "whackdown")) {
        if (rest[0] == '0' || rest[0] == '1')
            w.on = rest[0] == '1';
        return true;
    }
    if (const char* rest = charge::RestOf(line, "chargesolid")) {
        if (rest[0] == '0' || rest[0] == '1')
            w.solid = rest[0] == '1';
        return true;
    }
    if (const char* rest = charge::RestOf(line, "whackstart")) {
        float cm = 0.0f, degrees = 0.0f, speed = 0.0f;
        if (sscanf_s(rest, "%f %f %f", &cm, &degrees, &speed) == 3 && cm >= 2.0f && cm <= 40.0f && degrees >= 50.0f && degrees <= 88.0f && speed >= 0.3f && speed <= 5.0f)
            w.back = cm * 0.01f, w.steep = degrees, w.speed = speed;
        return true;
    }
    return false;
}

// ---- Where it stands, and how it's turned ----

// The way the held claymore faces, level (unit): its front's, and with that turned up or down its top's, so that one held flat stands up the way its top
// points when it's face down. False: neither has any way of its own (never of a rigid place).
inline bool Heading(const float body[12], float out[3]) {
    const float x = body[2] - body[6] * body[1], z = body[10] - body[6] * body[9], l = std::sqrt(x * x + z * z);
    if (!(l > 1e-3f) || !std::isfinite(l))
        return false;
    out[0] = x / l, out[1] = 0.0f, out[2] = z / l;
    return true;
}
inline float YawOf(const float front[3]) { return std::atan2(-front[0], front[2]); }  // (as camera::GameWeaponAngles': ahead is (-sin, 0, cos))

// The game's standing claymore is a mesh of its own, 1.4745 times the one in the hand and the same way round, its own origin on the surface (its feet's
// tips 1.2 cm under it): both meshes read vertex for vertex. The copy is drawn at that size, so that nothing changes as the game's own takes its place.
constexpr float kGrow = 1.4745f, kGrowUp = 0.1585f, kGrowAhead = 0.001f, kFeetUnder = 0.0117f;

// The game's own way of standing it (00A0B520): up the surface's normal, its front the mine's own made square to it, at the point; in that, the copy.
inline bool Stand(const float point[3], const float normal[3], const float front[3], float mine[12], float copy[12]) {
    if (!charge::Standing(charge::kClaymore, point, normal, YawOf(front), mine))
        return false;
    for (int i = 0; i < 3; ++i) {
        mine[i * 4 + 3] = point[i];
        for (int c = 0; c < 3; ++c)
            copy[i * 4 + c] = mine[i * 4 + c] * kGrow;
        copy[i * 4 + 3] = point[i] + mine[i * 4 + 1] * kGrowUp + mine[i * 4 + 2] * kGrowAhead;
    }
    return true;
}

// (No limit by reach: the start is written as it is, with the camera's byte off, and he may have walked on from one that waited its turn. This is only for
// numbers that can't be.)
constexpr float kShotFarthest = 60.0f;  // m from the game's eye

// The game's shot for it: in its shot frame, the start back up the way, the way itself as the direction. The C4 (which sticks to anything) goes straight in.
inline charge::Launch Shot(const Words& w, charge::Item item, const float point[3], const float normal[3], const float front[3], const float eye[3], float yaw, float pitch) {
    charge::Launch l;
    grenade::Basis b;
    if (!gd::Finite3(point) || !gd::Finite3(normal) || !gd::Finite3(front) || !gd::Finite3(eye) || !grenade::ShotBasis(yaw, pitch, b)) {
        l.why = "the game's eye or aim not known";
        return l;
    }
    const float a = w.steep * 0.0174533f;
    float way[3] = {front[0] * std::cos(a), -std::sin(a), front[2] * std::cos(a)}, off[3], v[3];
    if (item != charge::kClaymore)
        way[0] = -normal[0], way[1] = -normal[1], way[2] = -normal[2];
    for (int i = 0; i < 3; ++i) {
        l.world[i] = point[i] - way[i] * w.back;
        off[i] = l.world[i] - eye[i];
        v[i] = way[i] * w.speed;
    }
    l.metres = gd::Length(off);
    if (l.metres > kShotFarthest) {
        l.why = "too far from the game's eye";
        return l;
    }
    grenade::ToShot(b, off, l.start), grenade::ToShot(b, v, l.speed), grenade::ToShot(b, way, l.direction);
    l.ok = true;
    return l;
}

// ---- The whack: the charge in the hand meeting a surface ----

constexpr float kArmClear = 0.05f;    // m clear of every surface before it can be whacked down (again)
constexpr float kWhackSpeed = 0.3f;   // m/s into the surface: a whack, put down in the picture before it would touch
constexpr float kPressSpeed = 0.05f;  // m/s: slower, it's put down as it touches ...
constexpr float kPressIn = 0.005f;    // m: ... slower still, once the hand has gone this far on from the first touch (kNear off it: as it would go in)
constexpr float kOwnMove = 0.005f;    // m/s: a hand slower than this at the first touch: the surface came up to it (he crouched down over it) ...
constexpr float kPushIn = 0.03f;      // m: ... and then it takes a push of the hand's own: this far, or at a whack's speed
constexpr float kNear = 0.005f;       // m: touching
constexpr float kBeside = 0.20f;      // m: a surface met this far beside the charge says nothing of it
constexpr float kLeadMost = 0.10f;    // m: the casts asked this far ahead of the hand at most
constexpr float kLeadFrames = 2.0f;   // frames till a cast's answer is used

struct Plane {
    bool have = false;     // a surface met
    float point[3] = {}, normal[3] = {};
    bool known = false;    // the cast has answered lately, whatever it met
};
struct Touch {
    bool met = false;      // put down now (flat enough), or a light buzz (steep)
    bool steep = false;
    int plane = -1;
    float gap = 0.0f, speed = 0.0f;  // m, m/s into it
};
struct Detector {
    bool armed = false;
    float speed[2] = {};   // the hand's own into each plane, smoothed
    bool on[2] = {};       // touching it
    bool cameUp[2] = {};   // ... the surface having come up to the hand, not the hand down to it
    float in[2] = {};      // m the hand has gone into it since
};
// How far the charge (its mesh's box) is from a plane: its lowest corner.
inline float GapTo(const charge::Kind& k, const float body[12], const Plane& p) {
    float least = INFINITY;
    for (int c = 0; c < 8; ++c) {
        const float at[3] = {c & 1 ? k.hi[0] : k.lo[0], c & 2 ? k.hi[1] : k.lo[1], c & 4 ? k.hi[2] : k.lo[2]};
        float w[3];
        grenadedraw::Transform(body, at, w);
        least = std::fmin(least, (w[0] - p.point[0]) * p.normal[0] + (w[1] - p.point[1]) * p.normal[1] + (w[2] - p.point[2]) * p.normal[2]);
    }
    return least;
}
// One frame. was: the charge as the hand had it the frame before, in the world as it is now: what's between the two is the hand's own way, never the
// player's crouching or walking.
inline Touch Step(Detector& d, const charge::Kind& k, const float body[12], const float was[12], float dt, const Plane planes[2]) {
    Touch best;
    if (!(dt > 0.0f) || !grenadedraw::Finite(body, 12) || !grenadedraw::Finite(was, 12))
        return best;
    float middle[3], nearest = INFINITY;
    charge::Middle(k, body, middle);
    for (int i = 0; i < 2; ++i) {
        const Plane& p = planes[i];
        float across[3], off = 0.0f;
        if (p.have) {
            for (int c = 0; c < 3; ++c)
                across[c] = middle[c] - p.point[c];
            off = gd::Dot(across, p.normal);
            for (int c = 0; c < 3; ++c)
                across[c] -= off * p.normal[c];
        }
        if (!p.have || gd::Length(across) > kBeside) {
            d.speed[i] = d.in[i] = 0.0f, d.on[i] = false;
            continue;
        }
        const float gap = GapTo(k, body, p), v = std::fmax(-8.0f, std::fmin(8.0f, (GapTo(k, was, p) - gap) / dt));
        d.speed[i] += 0.5f * (v - d.speed[i]);
        nearest = std::fmin(nearest, gap);
        if (gap > kNear)
            d.on[i] = d.cameUp[i] = false, d.in[i] = 0.0f;
        else if (!d.on[i])
            d.on[i] = true, d.cameUp[i] = std::fmax(v, d.speed[i]) < kOwnMove;
        if (d.on[i])
            d.in[i] = std::fmax(d.in[i] + v * dt, 0.0f);
        const bool whacked = v >= kWhackSpeed && gap - v * dt <= kNear && !d.cameUp[i];
        const bool pressed = d.on[i] && (d.cameUp[i] ? d.speed[i] >= kWhackSpeed || d.in[i] >= kPushIn : d.speed[i] >= kPressSpeed || d.in[i] >= kPressIn);
        if (!d.armed || !(whacked || pressed))
            continue;
        const bool steep = p.normal[1] < k.steepest;
        if (best.met && !(best.steep && !steep))
            continue;  // (one it can stand on before a wall)
        best.met = true, best.steep = steep, best.plane = i, best.gap = gap, best.speed = std::fmax(v, d.speed[i]);
    }
    if (best.met)
        d.armed = false;  // (once a touch)
    else if (nearest >= kArmClear && planes[0].known)  // (never before the first answer from under it)
        d.armed = true;
    return best;
}
// How far ahead of the hand to ask (its own speed, m/s).
inline void Lead(const float velocity[3], float dt, float out[3]) {
    const float l = gd::Length(velocity), far1 = l * dt * kLeadFrames, s = l > 1e-3f && std::isfinite(l) ? std::fmin(far1, kLeadMost) / l : 0.0f;
    for (int i = 0; i < 3; ++i)
        out[i] = velocity[i] * s;
}

// ---- The one in the hand never in what it's pushed at (the picture's alone: the hand's own place stays what whacks it) ----

constexpr float kWallNear = 0.15f;     // m off a wall it's forgotten
constexpr float kWallAhead = 0.12f;    // m past the charge's own reach a wall is looked for the way the hand goes
constexpr float kWallAgain = 0.35f;    // m: the wall it's held off looked for again square on, from where it's drawn
constexpr float kKeepBeside = 0.15f;   // m: a surface met this far beside the charge as it's drawn doesn't hold it

// How far to move the charge so that its box is in none of those planes (each only where it's met: beside the charge as it was drawn last, moved by last,
// or as moved so far now).
inline void KeepOut(const charge::Kind& k, const float body[12], const Plane* planes, int n, const float last[3], float out[3]) {
    out[0] = out[1] = out[2] = 0.0f;
    float middle[3];
    charge::Middle(k, body, middle);
    for (int round = 0; round < 3; ++round) {
        bool any = false;
        for (int i = 0; i < n; ++i) {
            const Plane& p = planes[i];
            if (!p.have)
                continue;
            const auto beside = [&](const float move[3]) {
                float across[3];
                for (int c = 0; c < 3; ++c)
                    across[c] = middle[c] + move[c] - p.point[c];
                const float off = gd::Dot(across, p.normal);
                for (int c = 0; c < 3; ++c)
                    across[c] -= off * p.normal[c];
                return gd::Length(across);
            };
            const float gap = GapTo(k, body, p) + gd::Dot(out, p.normal);
            if (!(gap < -1e-5f) || std::fmin(beside(out), beside(last)) > kKeepBeside)
                continue;
            any = true;
            for (int c = 0; c < 3; ++c)
                out[c] -= gap * p.normal[c];
        }
        if (!any)
            break;
    }
}

// ---- The next one: into the hand once that's clear of the one just put down ----

constexpr float kClearApart = 0.01f;   // m between the two at least
constexpr float kClearBeside = 0.35f;  // m: further across from the spot than this, its surface says nothing

// Whether two charges' boxes (each as placed, whatever its size) are this far apart: the separating axes.
inline bool BoxesApart(const charge::Kind& k, const float a[12], const float b[12], float more) {
    float ma[3], mb[3], half[2][3][3], d[3];
    charge::Middle(k, a, ma), charge::Middle(k, b, mb);
    for (int i = 0; i < 3; ++i) {
        d[i] = mb[i] - ma[i];
        for (int c = 0; c < 3; ++c)
            half[0][c][i] = a[i * 4 + c] * 0.5f * (k.hi[c] - k.lo[c]), half[1][c][i] = b[i * 4 + c] * 0.5f * (k.hi[c] - k.lo[c]);
    }
    const auto apart = [&](const float* n) {
        const float l = gd::Length(n);
        if (!(l > 1e-7f))
            return false;
        float reach = 0.0f;
        for (const auto& box : half)
            for (const auto& h : box)
                reach += std::fabs(gd::Dot(h, n));
        return (std::fabs(gd::Dot(d, n)) - reach) / l >= more;
    };
    for (const auto& box : half)
        for (const auto& h : box)
            if (apart(h))
                return true;
    for (const auto& x : half[0])
        for (const auto& y : half[1]) {
            const float n[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
            if (apart(n))
                return true;
        }
    return false;
}
// Whether the next one, in the hand there, would be clear of one put down (stands: its copy as it is now) and of the surface that's on.
inline bool ClearOf(const float body[12], const float mine[12], const float stands[12], bool surfaceToo) {
    const charge::Kind& k = charge::kKind[charge::kClaymore];
    if (!BoxesApart(k, body, stands, kClearApart))
        return false;
    if (!surfaceToo)
        return true;
    const Plane on{true, {mine[3], mine[7], mine[11]}, {mine[1], mine[5], mine[9]}};
    float middle[3], across[3];
    charge::Middle(k, body, middle);
    for (int i = 0; i < 3; ++i)
        across[i] = middle[i] - on.point[i];
    const float off = gd::Dot(across, on.normal);
    for (int i = 0; i < 3; ++i)
        across[i] -= off * on.normal[i];
    return gd::Length(across) > kClearBeside || GapTo(k, body, on) >= kArmClear;  // (as far as it may be whacked down from: never one that can only go in)
}

// ---- Let go of higher up: it falls and stands ----

constexpr float kFallsFrom = 0.03f;  // m: nearer than this it stands at once
constexpr float kGravity = 9.81f;
constexpr float kAskEarly = 0.09f;   // s before it lands the game's own is asked for (the game takes about 0.1 s)
inline float FallTime(float gap) { return gap > kFallsFrom ? std::sqrt(2.0f * gap / kGravity) : 0.0f; }
// The copy t seconds after the let-go: from where the hand had it, straight down by gravity, turning to how it stands and grown to its size on the way,
// never through the surface.
inline void FallPose(const float held[12], const float mine[12], const float copy[12], float gap, float t, float out[12]) {
    const float all = FallTime(gap);
    if (!(t < all)) {
        std::memcpy(out, copy, 48);
        return;
    }
    const float u = std::fmax(t, 0.0f) / all, down = u * u;  // (its way down goes with the square of the time)
    float turned[12];
    grenadedraw::Blend(held, mine, std::fmin(u * 1.3f, 1.0f), turned);
    const float grow = 1.0f + (kGrow - 1.0f) * u;
    for (int i = 0; i < 3; ++i) {
        for (int c = 0; c < 3; ++c)
            out[i * 4 + c] = turned[i * 4 + c] * grow;
        const float s = i == 1 ? down : u;
        out[i * 4 + 3] = held[i * 4 + 3] + (copy[i * 4 + 3] - held[i * 4 + 3]) * s;
    }
    const Plane floor{true, {mine[3], mine[7], mine[11]}, {mine[1], mine[5], mine[9]}};
    const float under = GapTo(charge::kKind[charge::kClaymore], out, floor) + kFeetUnder;
    if (under < 0.0f)
        for (int i = 0; i < 3; ++i)
            out[i * 4 + 3] -= under * floor.normal[i];
}

// ---- The ones put down, till the game's own stand there ----

constexpr int kMost = 4;
constexpr float kAskMost = 4.0f;       // s a placing may wait for the one before it, or for the game's hands to be free
constexpr float kSeenAlone = 0.4f;     // s after it was found: its draw seen at all is then enough (another of the game's may be behind something)
constexpr float kPictureCos = 0.26f;   // 75 degrees off the look: further round, one is in neither eye's picture for certain
constexpr int kSeenFrames = 2;         // pictures running the game's own is seen in, both eyes, before the copy goes

enum class Stage : uint8_t { kFree, kWaits, kAsked, kOut, kStands };  // to be asked for; asked; the count down: the game's own is out; the copy gone, the game's own stands there
struct Put {
    Stage stage = Stage::kFree;
    int id = 0, side = 1;
    float point[3] = {}, normal[3] = {0, 1, 0}, front[3] = {0, 0, 1};
    float held[12] = {}, mine[12] = {}, copy[12] = {};
    float gap = 0.0f, falls = 0.0f;  // m, s
    float t = 0.0f, outFor = 0.0f;   // s since it was put; since its count went down
    bool landed = false;
    uint32_t server = 0, client = 0; // the game's own (minefind.h), 0 not found
    float foundFor = 0.0f;
    int seen = 0, lost = 0;
    bool said = false;
};
// Whether one standing there can be in the picture (eye, look: the head's, the world; look a unit).
inline bool InPicture(const float eye[3], const float look[3], const float at[3]) {
    const float d[3] = {at[0] - eye[0], at[1] - eye[1], at[2] - eye[2]}, l = gd::Length(d);
    return !(l > 0.5f) || gd::Dot(d, look) >= kPictureCos * l;
}
// The copy may go: the game's own mine found and its draw seen in both eyes this many times a picture (left, right), stands others handed over before it
// that can be in the picture too.
inline bool HandsOver(Put& p, const int drawn[2], int stands, float dt) {
    if (p.stage != Stage::kOut)
        return false;
    p.outFor += dt;
    if (p.server || p.client)
        p.foundFor += dt;
    const int least = std::min(drawn[0], drawn[1]);
    const bool its = least > stands || (least > 0 && p.foundFor >= kSeenAlone);
    p.seen = its && (p.server || p.client) ? p.seen + 1 : 0;
    return p.seen >= kSeenFrames && p.t >= p.falls;
}

// ---- The game's standing claymore, by its draw ----
// Its mesh (claymore_projectile_mesh) as the level's own draws have it: the colour draw of each of its three sizes, by its indices and its buffers' bytes.
struct MineDraw {
    unsigned count, start, ib, vb;
};
inline constexpr MineDraw kMineDraws[3] = {{1086, 0, 4344, 20080}, {432, 0, 1728, 10336}, {48, 0, 192, 1712}};
constexpr int MineDrawOf(unsigned count, unsigned start) {
    for (int i = 0; i < 3; ++i)
        if (count == kMineDraws[i].count && start == kMineDraws[i].start)
            return i;
    return -1;
}

}  // namespace whackdown
