// The solid world (src/solid.h, header only, as src/solidrun.cpp runs it in the game: the gun and the hands stopping at walls, the gun on cover, a shot's
// start on this side of a wall) in a made-up world of boxes, without the game: an exact segment cast, its answers one to three frames late, 60, 72 and 90
// frames a second, half a millimetre of noise on the hands, the soldier moved by ticks 30 times a second, the picture a frame behind.
// In every run, every frame: the push within its limits, every number finite, and the drawn place the real one to the bit the frame the real one is free.
//   H   the hard rule: walking along a wall, past a car, through a doorway, backing off, strafing off, a turn on the stick, a crouch: drawn is real from the
//       ticks that tell the soldier moves, all the way; after he stops, a contact comes back a quarter second on, eased in
//   M   not moving: the gun swung at 100 and 300 degrees a second and the head shaken at 2.5 Hz with the soldier standing: never taken for moving, the push
//       steady; and the same told by the game's own eye frame to frame (its arm, its ticks) would have been wrong, so the row proves something
//   G   the gun at a wall: head on, at a slant, along it; the way out over every angle without a step; deep and slanted still pushed; too deep, let go, once
//   N   no wall where there's none: beside a door's jamb, past a wall's end, over a low wall, through a window
//   V   cars, part by part: parked, burnt out, creeping, driving past, the one he sits in
//   T   a parked car from its second answer; one driving at the gun never; pulling away, glass broken: free within 0.1 s; soldiers, bodies, water, triggers
//       and what a ray began inside: never
//   B   bad input: numbers that aren't, lost rays, answers too old, none at all, another level, a jump of 5 m, a gap: drawn is real, nothing kept
//   E   a reload and the eye: a gate shut, the push gone that frame; the rear sight never nearer an eye than 3 cm by a push
//   S   the shot's start, by the six rays; a hundred thousand made-up walls: never beyond one that bars every way there
//   P   the hands: resting on a wall with the fingers out of it, sliding, let go past 10 cm, a floor never lifts one, no arm pulled long
//   R   the gun resting on cover
//   D   the shot's way: back onto the gun's line past the aim's limit; the places read as the game's own; put back only over the mod's own
//   W   the words of weapon.txt (src/solidwords.h)
//   F   the time a frame takes; with everything off nothing's asked and nothing's moved
//   X   the wiring, read from src beside the build folder (else the working folder's): each hook in its place
// Usage: solidtest. The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <random>
#include <string>
#include <vector>

#include "../src/at4shot.h"
#include "../src/bulletspeed.h"
#include "../src/fanrules.h"
#include "../src/shotplace.h"
#include "../src/solid.h"
#include "../src/solidhold.h"
#include "../src/solidwords.h"

namespace {

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s  %-4s %s: %s\n", pass ? "pass" : "FAIL", id, what, numbers);
}

using solid::Dot;
constexpr float kDeg = 0.01745329f;

// ---- The world: boxes ----
struct Box {
    float at[3], half[3];
    float yaw = 0.0f, pitch = 0.0f;  // turned about y, then its own x
    ground::What what = ground::kStatic;
    uint32_t entity = 1;
    int material = 100;
    float velocity[3] = {};
    int shapes = 3;  // 1 met by the rays for the detail shapes (bullets'; a thing with a coarse one alone is too), 2 by those for the coarse ones (people's)
};
bool g_speeds = true;  // a soldier's own speed looked up for the ray that met him, as solidrun.cpp does (false: not to be read)

void Axes(const Box& b, float (*axis)[3]) {
    const float c = std::cos(b.yaw), s = std::sin(b.yaw), cp = std::cos(b.pitch), sp = std::sin(b.pitch);
    const float x[3] = {c, 0, -s}, y[3] = {s * sp, cp, c * sp}, z[3] = {s * cp, -sp, c * cp};
    std::memcpy(axis[0], x, sizeof(x)), std::memcpy(axis[1], y, sizeof(y)), std::memcpy(axis[2], z, sizeof(z));
}

// The nearest face a -> b goes in by; from inside, the face it goes out by (its normal along the ray, as the game's own cast has it).
// flags as the game's (ground.cpp): 0x20 not characters, 0x10 not bodies.
bool Cast(const std::vector<Box>& world, const float* a, const float* b, ground::SweepHit& hit, uint32_t flags = solid::kWorldFlags) {
    float best = 2.0f;
    hit = ground::SweepHit{};
    for (const Box& box : world) {
        if ((box.what == ground::kCharacter && (flags & 0x20)) || (box.what == ground::kBody && (flags & 0x10)) || box.what == ground::kWater || box.what == ground::kTrigger ||
            !(box.shapes & (flags & 1u ? 1 : 2)))
            continue;
        float axis[3][3];
        Axes(box, axis);
        const float from[3] = {a[0] - box.at[0], a[1] - box.at[1], a[2] - box.at[2]}, way[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        float in = -1e9f, out = 1e9f;
        int inAxis = 0, outAxis = 0;
        float inSign = 1.0f, outSign = 1.0f;
        bool miss = false;
        for (int k = 0; k < 3; ++k) {
            const float o = Dot(from, axis[k]), d = Dot(way, axis[k]);
            if (std::fabs(d) < 1e-9f) {
                miss = miss || std::fabs(o) > box.half[k];
                continue;
            }
            float t0 = (-box.half[k] - o) / d, t1 = (box.half[k] - o) / d, s0 = -1.0f, s1 = 1.0f;
            if (t0 > t1)
                std::swap(t0, t1), std::swap(s0, s1);
            if (t0 > in)
                in = t0, inAxis = k, inSign = s0;
            if (t1 < out)
                out = t1, outAxis = k, outSign = s1;
        }
        if (miss || in > out || out < 0.0f)
            continue;
        const bool inside = in < 0.0f;
        const float t = inside ? out : in;
        if (t > 1.0f || t >= best)
            continue;
        best = t;
        hit.hit = true;
        hit.along = t;
        const int k = inside ? outAxis : inAxis;
        const float s = inside ? outSign : inSign;
        for (int i = 0; i < 3; ++i)
            hit.point[i] = a[i] + way[i] * t, hit.normal[i] = axis[k][i] * s;
        hit.what = box.what;
        hit.entity = box.entity;
        hit.material = box.material;
        hit.speed = box.what == ground::kCharacter && g_speeds ? std::sqrt(Dot(box.velocity, box.velocity)) : -1.0f;
    }
    return hit.hit;
}

// Triangles (a car's own detail shape), the world's; met from either side, the normal towards where the ray comes from.
struct Tri {
    float a[3], e1[3], e2[3], n[3];
};
bool CastTris(const std::vector<Tri>& tris, const float* a, const float* b, ground::SweepHit& hit, ground::What what = ground::kGroup, uint32_t entity = 900) {
    const float d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    float best = hit.hit ? hit.along : 1.0f;
    const Tri* met = nullptr;
    for (const Tri& t : tris) {
        const float p[3] = {d[1] * t.e2[2] - d[2] * t.e2[1], d[2] * t.e2[0] - d[0] * t.e2[2], d[0] * t.e2[1] - d[1] * t.e2[0]};
        const float det = Dot(t.e1, p);
        if (std::fabs(det) < 1e-12f)
            continue;
        const float s[3] = {a[0] - t.a[0], a[1] - t.a[1], a[2] - t.a[2]};
        const float u = Dot(s, p) / det;
        if (u < 0.0f || u > 1.0f)
            continue;
        const float q[3] = {s[1] * t.e1[2] - s[2] * t.e1[1], s[2] * t.e1[0] - s[0] * t.e1[2], s[0] * t.e1[1] - s[1] * t.e1[0]};
        const float v = Dot(d, q) / det, along = Dot(t.e2, q) / det;
        if (v < 0.0f || u + v > 1.0f || along < 0.0f || along >= best)
            continue;
        best = along, met = &t;
    }
    if (!met)
        return hit.hit;
    const float side = Dot(met->n, d) > 0.0f ? -1.0f : 1.0f;
    hit.hit = true, hit.along = best, hit.what = what, hit.entity = entity, hit.material = 100;
    for (int i = 0; i < 3; ++i)
        hit.point[i] = a[i] + d[i] * best, hit.normal[i] = met->n[i] * side;
    return true;
}

// ---- A pose: rows, a turn about y (yaw, to the left), then x (pitch, up), and a place. The head looks down its -z; a gun's z is its barrel's way ----
void PoseOf(float yaw, float pitch, const float* at, float* out, float roll = 0.0f) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
    const float y[9] = {cy, 0, sy, 0, 1, 0, -sy, 0, cy}, x[9] = {1, 0, 0, 0, cp, -sp, 0, sp, cp}, z[9] = {cr, -sr, 0, sr, cr, 0, 0, 0, 1};
    float yx[9], m[9];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            yx[i * 3 + j] = y[i * 3] * x[j] + y[i * 3 + 1] * x[3 + j] + y[i * 3 + 2] * x[6 + j];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i * 3 + j] = yx[i * 3] * z[j] + yx[i * 3 + 1] * z[3 + j] + yx[i * 3 + 2] * z[6 + j];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            out[i * 4 + j] = m[i * 3 + j];
        out[i * 4 + 3] = at[i];
    }
}
void InverseOf(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
        r[i * 4 + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
    std::memcpy(out, r, sizeof(r));
}
// A gun's pose with its barrel along way (the room's), its up up.
void GunAlong(const float* grip, const float* way, float* out) {
    float z[3] = {way[0], way[1], way[2]};
    const float n = solid::Length(z);
    for (float& c : z)
        c /= n;
    float x[3] = {z[2], 0.0f, -z[0]};
    const float m = solid::Length(x);
    for (float& c : x)
        c /= m;
    const float y[3] = {z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]};
    for (int i = 0; i < 3; ++i)
        out[i * 4] = x[i], out[i * 4 + 1] = y[i], out[i * 4 + 2] = z[i], out[i * 4 + 3] = grip[i];
}

// The words with everything off, whatever the defaults are.
solid::Switches Off() {
    solid::Switches s;
    s.gun = s.hands = s.corners = false;
    return s;
}

// ---- The game, made up ----
struct Sim {
    std::vector<Box> boxes;
    std::vector<Tri> tris;  // ... and a car's own shape
    float shoulderHigh = 1.4f;
    float hz = 72.0f;
    int late = 2;              // frames till an answer is back
    float noise = 0.0005f;
    solid::World world;
    solid::Switches words = Off();  // (each row switches on what it is about)
    std::mt19937 dice{7};
    // The soldier: his place and turn in the world, by ticks; what the player does to him.
    double body[3] = {612.0, 40.0, -1044.0};
    double bodyDrawn[3] = {612.0, 40.0, -1044.0};  // (at the last tick)
    float bodyYaw = 0.0f, bodyYawDrawn = 0.0f;
    float walk[3] = {};         // m/s, the world's
    float stickTurn = 0.0f;     // degrees a second
    // The room: the head and the gun and the hands in it, the barrel's way.
    float head[3] = {0, 1.6f, 0}, headYaw = 0, headPitch = 0;
    float grip[3] = {0.12f, 1.42f, -0.25f}, way[3] = {0, 0, -1};
    bool gun = true;
    float muzzle = 0.78f;       // how far on it is (a pistol's: 0.20)
    solid::Why gunShut = solid::Why::kHolds, shut = solid::Why::kHolds;
    float roomToEyes = FLT_MAX;
    bool haveUnder = false;
    float under[3] = {0, 0.02f, 0.55f};
    bool parts = false;         // its muzzle's end, its magazine, its stock may lie on something too
    const float (*low)[3] = nullptr;     // ... and how low it is along all of it (tools/guntopstest.cpp)
    int lows = 0;
    float native[3] = {};                // where the hand is in that gun's own space, its bore 45 mm over it: all of the gun is given in that, as the game has it
    std::vector<std::array<float, 3>> nativeLow;
    std::vector<solid::Probe> ownParts;  // ... another gun's (a pistol's), instead of Part's
    float shoulderX = 0.18f;    // the shoulder of the arm that holds it (a left-hander's: -0.18)
    uint32_t self = 500;        // the player's own character
    bool prone = false;         // the game's own pose
    float aligned = 0.0f;       // an eye at its sights
    float away[2] = {1.0f, 1.0f};  // each hand's way off the gun (below 0: on it)
    int flyingTo = -1;
    bool together = false;
    solid::HandIn hand[2];
    // ... or by who holds what, the way hands.cpp and solidrun.cpp say it (solidhold.h): away and all of hand out of these and where the palms are.
    bool grasped = false, busy = false;
    solidhold::Held held;
    solidhold::Glove glove[2];
    bool idle[2] = {true, true};
    solidhold::Beside beside;
    float palm[2][3] = {}, palmVelocity[2][3] = {};
    bool hands = false;
    // The clock.
    double time = 0.0, tickAt = 0.0;
    float headWas[12] = {};     // the head the last picture was built with
    float mapWas[12] = {};      // that picture's room -> world less its origin
    float originWas[3] = {};
    bool pictured = false;
    struct Queued {
        int left;
        ground::FanAnswer answer;
    };
    std::deque<Queued> fans;
    uint32_t serial = 0;
    bool answers = true, smooth = false;
    float ageBy = 0.0f;         // answers older by this (seconds)
    int loseEvery = 0;          // every so many-th ray lost
    int spendEvery = 0;         // every so many-th fan has time for spendAt of its rays alone (ground.cpp: from the first one lost the last time)
    int spendAt = 8, spentFrom = 0;
    int rayCount = 0;
    // The last frame's results.
    float move[3] = {}, handMove[2][3] = {};
    bool moved = false, handMoved[2] = {};
    float handOwn[2] = {};      // ... its own push alone, metres
    float handCarried[2][3] = {};  // ... and how far it's drawn with the gun at a reload (the head's space)
    float realTip[3] = {}, drawnTip[3] = {};  // the world (less nothing: near its middle the floats are 0.06 mm)
    float realGrip[3] = {}, forward[3] = {};
    float worstPush = 0.0f, worstHand = 0.0f;
    bool finite = true;
    uint64_t asked = 0;
    std::function<void(const solid::World&, const solid::FrameIn&, const solid::HandIn*)> stepped;  // what else goes by the frame once it's stepped (tools/gunknocktest.cpp)
    std::function<void(ground::FanAnswer&, unsigned long long)> after;  // what else is done with a fan's answers as they're cast (tools/allsolidtest.cpp)

    // The gun's parts: its muzzle's end, its magazine, its stock, each a few of its hull's points (its own space).
    static solid::Probe Part(int k) {
        static constexpr float kPoints[3][4][3] = {{{-0.01f, 0.03f, 0.78f}, {0.01f, 0.03f, 0.78f}, {-0.01f, 0.06f, 0.78f}, {0.01f, 0.06f, 0.78f}},
                                                   {{-0.012f, -0.17f, 0.12f}, {0.012f, -0.17f, 0.12f}, {-0.012f, -0.16f, 0.20f}, {0.012f, -0.16f, 0.20f}},
                                                   {{-0.02f, -0.08f, -0.25f}, {0.02f, -0.08f, -0.25f}, {-0.02f, 0.06f, -0.25f}, {0.02f, 0.06f, -0.25f}}};
        solid::Probe p;
        for (; p.n < 4; ++p.n)
            for (int i = 0; i < 3; ++i)
                p.points[p.n][i] = kPoints[k][p.n][i], p.at[i] += kPoints[k][p.n][i] / 4.0f;
        return p;
    }
    // How far the deepest of them is under a level top at height (the world), as the gun's drawn; within half of its middle's x and z.
    float Deepest(const Box& top) const {
        float worst = -1.0f, axis[3][3];
        Axes(top, axis);
        for (int k = 0; k < 3; ++k) {
            const solid::Probe p = Part(k);
            for (int i = 0; i < p.n; ++i) {
                float at[3];
                solid::Place(drawnGun, p.points[i], at);
                for (int j = 0; j < 3; ++j)
                    at[j] += drawnOrigin[j] - top.at[j];
                if (std::fabs(Dot(at, axis[0])) < top.half[0] && std::fabs(Dot(at, axis[2])) < top.half[2])
                    worst = std::fmax(worst, top.half[1] - Dot(at, axis[1]));
            }
        }
        return worst;
    }
    float drawnGun[12] = {}, drawnOrigin[3] = {};
    // ... of a hand's glove as it's drawn (its places without the noise).
    float HandDeepest(int side, const Box& top) const {
        float worst = -1.0f, axis[3][3], headPose[12], moved[3];
        Axes(top, axis);
        PoseOf(headYaw, headPitch, head, headPose);
        solid::Turn(headPose, handMove[side], moved);
        for (int k = 0; k < 6; ++k) {
            const float room[3] = {palm[side][0] + 0.02f * (k % 3 - 1) + moved[0], palm[side][1] + moved[1], palm[side][2] - (k < 3 ? 0.0f : 0.10f) + moved[2]};
            float at[3];
            ToWorld(room, at);
            at[1] += world.lift[1 + side];
            for (int j = 0; j < 3; ++j)
                at[j] -= top.at[j];
            worst = std::fmax(worst, top.half[1] - Dot(at, axis[1]) + (k < 3 ? 0.015f : 0.008f));
        }
        return worst;
    }

    float Shake() {
        std::normal_distribution<float> d(0.0f, noise * 0.5f);
        return noise > 0.0f ? d(dice) : 0.0f;
    }
    void MapNow(float* map, float* origin) const {
        float at[3];
        for (int i = 0; i < 3; ++i) {
            origin[i] = static_cast<float>(std::lround(bodyDrawn[i]));
            at[i] = static_cast<float>(bodyDrawn[i] - origin[i]);
        }
        PoseOf(bodyYawDrawn, 0.0f, at, map);
    }
    void ToWorld(const float* room, float* out) const {
        float map[12], origin[3];
        MapNow(map, origin);
        solid::Place(map, room, out);
        for (int i = 0; i < 3; ++i)
            out[i] += origin[i];
    }
    // The room's place for a place of the world.
    void ToRoom(const float* at, float* room) const {
        float map[12], origin[3], inverse[12];
        MapNow(map, origin);
        InverseOf(map, inverse);
        const float p[3] = {at[0] - origin[0], at[1] - origin[1], at[2] - origin[2]};
        solid::Place(inverse, p, room);
    }

    void Frame(bool gap = false) {
        const float dt = 1.0f / hz;
        time += dt;
        for (int i = 0; i < 3; ++i)
            body[i] += walk[i] * dt;
        bodyYaw += stickTurn * kDeg * dt;
        for (Box& b : boxes)
            for (int i = 0; i < 3; ++i)
                b.at[i] += b.velocity[i] * dt;
        if (time >= tickAt || smooth) {  // (smooth: as the game's own camera has him, between its ticks)
            tickAt += smooth ? 0.0 : 1.0 / 30.0;
            std::memcpy(bodyDrawn, body, sizeof(body));
        }
        bodyYawDrawn = bodyYaw;  // (the turn is the mod's own, a frame's)
        // This frame's head and hands.
        float headPose[12], fromHead[12];
        const float headAt[3] = {head[0], head[1], head[2]};
        PoseOf(headYaw, headPitch, headAt, headPose);
        InverseOf(headPose, fromHead);
        solid::FrameIn in;
        in.dt = dt;
        in.now = static_cast<unsigned long long>(100000.0 + time * 1000.0);
        in.gap = gap;
        std::memcpy(in.fromHead, fromHead, sizeof(fromHead));
        std::memcpy(in.headPose, headPose, sizeof(headPose));
        // The last picture: its head -> the world less its origin.
        float seenFrom[12];
        if (pictured) {
            solid::Then(mapWas, headWas, seenFrom);
            in.seenFrom = seenFrom;
            in.seenOrigin = originWas;
        }
        in.shut = shut;
        in.gun = gun;
        in.gunId = 12768;
        in.gunShut = gunShut;
        float gunRoom[12];
        const float gripNow[3] = {grip[0] + Shake(), grip[1] + Shake(), grip[2] + Shake()};
        GunAlong(gripNow, way, gunRoom);
        solid::Then(fromHead, gunRoom, in.gunPose);
        const float tip[3] = {0, 0.045f, muzzle}, onBore[3] = {0, 0.045f, 0.0f}, sights[3] = {0, 0.109f, muzzle};
        std::memcpy(in.tip, tip, sizeof(tip));
        std::memcpy(in.grip, onBore, sizeof(onBore));
        std::memcpy(in.shotAt, sights, sizeof(sights));
        in.roomToEyes = roomToEyes;
        if (haveUnder) {
            solid::Probe& p = in.probe[in.probes++];
            std::memcpy(p.at, under, sizeof(under));
            std::memcpy(p.points[p.n++], under, sizeof(under));
        }
        for (int k = 0; parts && ownParts.empty() && k < 3; ++k)
            in.probe[in.probes++] = Part(k);
        for (const solid::Probe& p : ownParts)
            if (parts && in.probes < solid::kProbes)
                in.probe[in.probes++] = p;
        in.low = low, in.lows = lows;
        if (native[0] != 0.0f || native[1] != 0.0f || native[2] != 0.0f)
            Native(in);
        in.self = self;
        in.prone = prone, in.aligned = aligned, in.flyingTo = flyingTo, in.together = together;
        in.haveShotEye = true;
        const float eyeRoom[3] = {0, 1.6f, -0.0773f};
        ToWorld(eyeRoom, in.shotEye);
        in.haveShoulder = true;
        const float shoulderRoom[3] = {shoulderX, 1.4f, 0.05f};
        solid::Place(fromHead, shoulderRoom, in.shoulder);
        if (grasped) {
            const float boxMin[3] = {-0.03f, -0.17f, -0.25f}, boxMax[3] = {0.03f, 0.12f, 0.78f};
            const solidhold::Who who = solidhold::AtGun(held);
            float at[2][3];
            const float* palms[2];
            for (int side = 0; side < 2; ++side)
                solid::Place(fromHead, palm[side], at[side]), palms[side] = who.on[side] ? nullptr : at[side];
            beside = solidhold::Near(gun, in.gunPose, boxMin, boxMax, palms, who.on, idle, busy);
            in.beside = beside.most;
            if (beside.shut)
                in.gunShut = solid::Why::kReload;
        }
        // The answers due.
        ground::FanAnswer due;
        bool have = false;
        for (Queued& q : fans)
            --q.left;
        while (!fans.empty() && fans.front().left <= 0) {
            due = fans.front().answer;
            have = true;
            fans.pop_front();
        }
        moved = solid::StepGun(world, words, in, have && answers ? &due : nullptr, move);
        worstPush = std::fmax(worstPush, solid::Length(move));
        finite = finite && solid::Fine(move, 3);
        solid::HandIn both[2];
        for (int side = 0; side < 2 && hands; ++side) {
            solid::HandIn& h = both[side];
            h = hand[side];
            h.drawn = true, h.on = away[side] < 0.0f, h.away = away[side];
            if (grasped)
                solidhold::Give(glove[side], glove[1 - side], gun, flyingTo, beside, side, solid::Apart(palm[0], palm[1]), h);
            const float at[3] = {palm[side][0] + Shake(), palm[side][1] + Shake(), palm[side][2] + Shake()};
            const float shoulderAt[3] = {side ? 0.18f : -0.18f, shoulderHigh, 0.05f};
            solid::Place(fromHead, shoulderAt, h.shoulder);
            solid::Place(fromHead, at, h.palm);
            const float wristAt[3] = {at[0], at[1], at[2] + 0.08f};
            solid::Place(fromHead, wristAt, h.wrist);
            h.haveShoulder = true;
            std::memcpy(h.velocity, palmVelocity[side], sizeof(h.velocity));
            // A glove: a palm, and fingers 10 cm on.
            h.spheres = 0;
            for (int k = 0; k < 6; ++k) {
                const float centre[3] = {at[0] + 0.02f * (k % 3 - 1), at[1], at[2] - (k < 3 ? 0.0f : 0.10f)};
                solid::Place(fromHead, centre, h.centre[h.spheres]);
                h.radius[h.spheres++] = k < 3 ? 0.015f : 0.008f;
            }
        }
        solid::StepFloor(world, words, in, both);
        solid::StepCarried(world, in, both);
        for (int side = 0; side < 2 && hands; ++side) {
            solid::CarriedBy(world, 1 + side, handCarried[side]);
            handMoved[side] = solid::StepHand(world, words, in, side, both[side], handMove[side]);
            handOwn[side] = solid::Length(handMove[side]);
            if (grasped)
                handMoved[side] = solid::GoWithGun(world, both[side], handMove[side]) || handMoved[side];
            worstHand = std::fmax(worstHand, solid::Length(handMove[side]));
            finite = finite && solid::Fine(handMove[side], 3);
        }
        if (stepped)
            stepped(world, in, both);
        // The rays asked, cast now, back in a while. (Each replaces one not cast yet: every frame's is cast here.)
        if (world.asks > 0) {
            Queued q;
            q.left = late;
            q.answer.serial = ++serial;
            q.answer.n = world.asks;
            const bool spends = spendEvery && serial % spendEvery == 0 && world.asks > spendAt;
            const int begins = spentFrom < world.asks ? spentFrom : 0;
            if (spends)
                q.answer.spent = true, spentFrom = (begins + spendAt) % world.asks;
            for (int i = 0; i < world.asks; ++i) {
                q.answer.asked[i] = world.ask[i];
                if (spends && (i - begins + world.asks) % world.asks >= spendAt)
                    q.answer.lost[i] = true;
                else if (loseEvery && ++rayCount % loseEvery == 0)
                    q.answer.lost[i] = true;
                else
                    Cast(boxes, world.ask[i].from, world.ask[i].to, q.answer.hit[i], world.ask[i].flags);
                if (!tris.empty() && !q.answer.lost[i] && (world.ask[i].flags & 0x20))
                    CastTris(tris, world.ask[i].from, world.ask[i].to, q.answer.hit[i]);
                q.answer.hit[i].micros = 5.0f;
            }
            asked += world.asks;
            if (after)
                after(q.answer, in.now);
            q.answer.at = in.now - static_cast<unsigned long long>(ageBy * 1000.0f);
            fans.push_back(q);
        }
        // Where the gun is and where it's drawn, in the world.
        float gunWorld[12], map[12], origin[3];
        MapNow(map, origin);
        solid::Then(map, gunRoom, gunWorld);
        solid::Place(gunWorld, tip, realTip);
        solid::Place(gunWorld, onBore, realGrip);
        float turned[3], out[3];
        solid::Turn(headPose, move, turned);
        solid::Turn(map, turned, out);
        for (int i = 0; i < 3; ++i) {
            realTip[i] += origin[i], realGrip[i] += origin[i];
            out[i] += (i == 1 && words.gun ? world.lift[0] : 0.0f) + world.carried[i];
            drawnTip[i] = realTip[i] + out[i];
            forward[i] = gunWorld[i * 4 + 2];
        }
        std::memcpy(drawnGun, gunWorld, sizeof(drawnGun));
        for (int i = 0; i < 3; ++i)
            drawnGun[i * 4 + 3] += out[i], drawnOrigin[i] = origin[i];
        // The picture of this frame, for the next.
        std::memcpy(headWas, fromHead, sizeof(headWas));
        std::memcpy(mapWas, map, sizeof(mapWas));
        std::memcpy(originWas, origin, sizeof(originWas));
        // (seenFrom is the head -> the world: the map after the head's own pose.)
        float pose[12];
        std::memcpy(pose, headPose, sizeof(pose));
        std::memcpy(headWas, pose, sizeof(headWas));
        pictured = true;
    }
    void Native(solid::FrameIn& in) {
        nativeLow.resize(static_cast<size_t>(in.lows));
        for (int i = 0; i < in.lows; ++i)
            for (int k = 0; k < 3; ++k)
                nativeLow[static_cast<size_t>(i)][k] = in.low[i][k] + native[k];
        in.low = in.lows ? reinterpret_cast<const float(*)[3]>(nativeLow.data()) : in.low;
        for (int k = 0; k < 3; ++k) {
            in.tip[k] += native[k], in.grip[k] += native[k], in.shotAt[k] += native[k];
            for (int p = 0; p < in.probes; ++p) {
                in.probe[p].at[k] += native[k];
                for (int i = 0; i < in.probe[p].n; ++i)
                    in.probe[p].points[i][k] += native[k];
            }
            in.gunPose[k * 4 + 3] -= in.gunPose[k * 4] * native[0] + in.gunPose[k * 4 + 1] * native[1] + in.gunPose[k * 4 + 2] * native[2];
        }
    }
    void Run(float seconds) {
        for (int n = static_cast<int>(seconds * hz + 0.5f); n > 0; --n)
            Frame();
    }
    // A wall across the barrel: its face's middle so far ahead of the muzzle, its normal turned from the barrel by degrees about y.
    Box WallAhead(float ahead, float degrees, float width = 2.0f, float height = 2.0f) const {
        Box b;
        float yaw = std::atan2(-forward[0], -forward[2]);  // (its z out toward the gun)
        b.yaw = yaw + degrees * kDeg;
        b.half[0] = width, b.half[1] = height, b.half[2] = 0.1f;
        float axis[3][3];
        Axes(b, axis);
        for (int i = 0; i < 3; ++i)
            b.at[i] = realTip[i] + forward[i] * ahead - axis[2][i] * b.half[2];
        return b;
    }
};

// How far a point is past a box's face z (its own way out), from outside negative.
float Past(const Box& b, const float* p) {
    float axis[3][3];
    Axes(b, axis);
    const float d[3] = {p[0] - b.at[0], p[1] - b.at[1], p[2] - b.at[2]};
    return b.half[2] - Dot(d, axis[2]);
}

Sim Standing(float hz, int late) {
    Sim s;
    s.hz = hz;
    s.late = late;
    s.words.gun = true;
    s.Run(1.0f);
    return s;
}

// Whether a place is in a box.
bool Inside(const Box& b, const float* p) {
    float axis[3][3];
    Axes(b, axis);
    const float d[3] = {p[0] - b.at[0], p[1] - b.at[1], p[2] - b.at[2]};
    return std::fabs(solid::Dot(d, axis[0])) < b.half[0] - 0.003f && std::fabs(solid::Dot(d, axis[1])) < b.half[1] - 0.003f && std::fabs(solid::Dot(d, axis[2])) < b.half[2] - 0.003f;
}

// ---- G: "It's got to collide with the wall all the way. No matter what" (the owner, 2026-12-22): a wall has the gun however far it's pushed in, the hand on it in the
// wall too; an edge the barrel only crosses doesn't ----
void RowsGunDeep() {
    for (const float go : {0.65f, 0.95f, 1.15f})
    for (const float degrees : {0.0f, 30.0f, 55.0f, 75.0f})
        for (const bool walks : {false, true}) {
            Sim s = Standing(72.0f, 2);
            s.noise = 0.0005f;
            const Box wall = s.WallAhead(0.20f, degrees);
            s.boxes.push_back(wall);
            s.Run(0.5f);
            const float home = s.grip[2];
            float worst = 0.0f, real = 0.0f;
            int letGo = 0, frames = 0;
            bool was = false;
            if (walks) {  // (up to it with the gun out, and he stands there)
                const double from = s.body[2];
                s.walk[2] = -1.5f;
                while (std::fabs(s.body[2] - from) < go)
                    s.Frame();
                s.walk[2] = 0.0f;
                s.Run(0.5f);
                was = s.moved;
            }
            for (int n = 0; n < 288; ++n) {
                if (!walks)
                    s.grip[2] = home - std::fmin(0.6f * n / 72.0f, go);
                s.Frame();
                const float in_ = Past(wall, s.realTip);
                if (in_ > 0.01f) {
                    ++frames, real = std::fmax(real, in_);
                    worst = std::fmax(worst, Past(wall, s.drawnTip));
                    letGo += was && !s.moved;
                    was = s.moved;
                }
            }
            char id[8];
            std::snprintf(id, sizeof(id), "G8");
            Report(id, walks ? "walked up to a wall with the gun out: it's on it as he stands there" : "pushed on into a wall: it stays on it", worst < 0.004f && letGo == 0 && s.moved && s.finite,
                   "%.0f degrees: %d frames, the real one %.1f cm in at the most, the drawn %.1f mm; let go %d times; moved %.1f cm", degrees, frames, real * 100, worst * 1000, letGo, solid::Length(s.move) * 100);
        }
    // Let alone for as long as he likes, the hand in the wall: held on. A reload: what judges it has the gun where his hands hold it, and it's drawn out of the wall with the hands at it
    // (World::carried); with "solidwalk 0" the gun's drawn in his hands for as long as the reload lasts, in the wall. Then the wall has it again.
    for (const bool walk : {false, true}) {
        Sim s = Standing(72.0f, 2);
        s.words.walk = walk;
        const Box wall = s.WallAhead(0.20f, 0.0f);
        s.boxes.push_back(wall);
        s.Run(0.5f);
        const float home = s.grip[2];
        for (int n = 0; n < 144; ++n)
            s.grip[2] = home - std::fmin(0.8f * n / 72.0f, 1.10f), s.Frame();
        s.Run(5.0f);
        const bool stays = s.moved && Past(wall, s.drawnTip) < 0.004f;
        s.gunShut = solid::Why::kReload;
        float worst = -1.0f, leap = 0.0f, was[3];
        bool judged = true;
        std::memcpy(was, s.drawnTip, sizeof(was));
        const auto on = [&](float seconds) {
            for (int n = static_cast<int>(seconds * s.hz); n > 0; --n) {
                s.Frame();
                worst = std::fmax(worst, Past(wall, s.drawnTip)), leap = std::fmax(leap, solid::Apart(was, s.drawnTip));
                std::memcpy(was, s.drawnTip, sizeof(was));
            }
        };
        on(1.5f);
        judged = !s.moved;
        // (The gun itself, a hand on it, one 20 cm from it, one half way, one at the pouch: each there for as long as it takes.)
        const float away[4] = {-1.0f, 0.20f, 0.5f * (solid::kNearHand + solid::kCarryOff), 0.60f};
        float by[3], share[4] = {}, whole = solid::CarriedBy(s.world, 0, by) ? solid::Length(by) : 0.0f;
        for (int k = 0; k < 4; ++k) {
            solid::World w = s.world;
            solid::HandIn h[2];
            solid::FrameIn in;
            in.dt = 1.0f / 72.0f;
            h[1].drawn = true, h[1].on = k == 0, h[1].away = away[k];
            for (int n = 0; n < 72; ++n)
                solid::StepCarried(w, in, h);
            share[k] = solid::CarriedBy(w, 2, by) ? solid::Length(by) / whole : 0.0f;
        }
        on(1.5f);
        judged = judged && !s.moved;
        s.gunShut = solid::Why::kHolds;
        on(0.5f);
        const bool drawn = walk ? worst < 0.004f && leap < 0.01f && whole > 0.5f && share[0] == 1.0f && share[1] == 1.0f && std::fabs(share[2] - 0.5f) < 0.02f && share[3] == 0.0f : whole == 0.0f && worst > 0.5f;
        Report("G8b", walk ? "the hand in the wall for 5 s, then a reload of 3 s there" : "the same, \"solidwalk 0\"", stays && judged && drawn && s.moved && Past(wall, s.drawnTip) < 0.004f,
               "held %s; what judges the reload has it in the hands %s, drawn %.1f mm past the face at the most, %.1f cm out of it, %.1f mm in a picture; a hand on it, 20, 40 and 60 cm off goes with it by %.2f, %.2f, %.2f and %.2f; after it "
               "%.1f mm past",
               stays ? "yes" : "NO", judged ? "yes" : "NO", worst * 1000, whole * 100, leap * 1000, share[0], share[1], share[2], share[3], Past(wall, s.drawnTip) * 1000);
    }
    // Aimed at it, the eye at the sights with 5 cm of room: the gun goes down past the eye and comes back out of the wall all the same, in no leap.
    for (const float room : {0.0f, 0.05f}) {
        Sim s = Standing(72.0f, 2);
        s.noise = 0.0005f;
        const Box wall = s.WallAhead(0.20f, 0.0f);
        s.boxes.push_back(wall);
        s.roomToEyes = room, s.aligned = 1.0f;
        s.Run(0.5f);
        const float home = s.grip[2];
        float worst = 0.0f, most = 0.0f, leap = 0.0f, was[3] = {};
        for (int n = 0; n < 216; ++n) {
            s.grip[2] = home - std::fmin(0.6f * n / 72.0f, 0.65f);
            s.Frame();
            if (Past(wall, s.realTip) > 0.01f)
                worst = std::fmax(worst, Past(wall, s.drawnTip)), most = std::fmax(most, std::fabs(s.move[1]));
            leap = std::fmax(leap, solid::Apart(was, s.move));
            std::memcpy(was, s.move, sizeof(was));
        }
        Report("G11", "aimed at a wall and pushed on", worst < 0.004f && most > 0.14f && most < 0.17f && leap < 0.030f, "%.0f cm of room to the eye: %.1f mm past the face at the most, %.1f cm down past the eye, the most in a picture %.1f cm",
               room * 100, worst * 1000, most * 100, leap * 100);
    }
    // A desk's front, a partition, a crate, its top 15 cm over the barrel: the muzzle may be in sight past it, it's in the thing all the same. And a corner of a room.
    for (const float thick : {0.02f, 0.30f}) {
        Sim s = Standing(72.0f, 2);
        s.noise = 0.0005f;
        Box low = s.WallAhead(0.20f, 0.0f, 1.0f, 0.5f);
        float axis[3][3];
        Axes(low, axis);
        low.half[2] = thick * 0.5f;
        for (int i = 0; i < 3; ++i)
            low.at[i] = s.realTip[i] + s.forward[i] * 0.20f - axis[2][i] * low.half[2];
        low.at[1] = s.realTip[1] + 0.15f - low.half[1];
        s.boxes.push_back(low);
        s.Run(0.5f);
        const float home = s.grip[2];
        float worst = 0.0f;
        for (int n = 0; n < 216; ++n) {
            s.grip[2] = home - std::fmin(0.6f * n / 72.0f, 0.75f);
            s.Frame();
            if (Past(low, s.realTip) > 0.01f)
                worst = std::fmax(worst, Past(low, s.drawnTip));
        }
        Report("G12", "a desk's front or a partition 15 cm over the barrel", worst < 0.004f && s.moved, "%.0f cm thick: %.1f mm past its front at the most", thick * 100, worst * 1000);
    }
    for (const float side : {-0.04f, 0.04f}) {
        Sim s = Standing(72.0f, 2);
        s.noise = 0.0005f;
        const Box wall = s.WallAhead(0.20f, 0.0f);
        Box other = wall;
        float axis[3][3];
        Axes(wall, axis);
        other.half[0] = 0.1f, other.half[2] = 2.0f;
        for (int i = 0; i < 3; ++i)
            other.at[i] = wall.at[i] + axis[0][i] * (side + (side > 0 ? 0.1f : -0.1f)) + axis[2][i] * 1.8f;
        s.boxes = {wall, other};
        s.Run(0.5f);
        const float home = s.grip[2];
        float worst = 0.0f;
        for (int n = 0; n < 216; ++n) {
            s.grip[2] = home - std::fmin(0.6f * n / 72.0f, 0.75f);
            s.Frame();
            if (Past(wall, s.realTip) > 0.01f)
                worst = std::fmax(worst, Past(wall, s.drawnTip));
        }
        Report("G13", "into a room's corner, the other wall 4 cm beside the barrel", worst < 0.004f && s.moved, "%s: %.1f mm past the face at the most", side > 0 ? "right" : "left", worst * 1000);
    }
    // Held deep, and he walks back from the wall: as he comes out of it, and once the muzzle's out in his hands within a tenth of a second, never in one leap, and nothing of it left.
    for (const float hz : {60.0f, 72.0f, 90.0f}) {
        Sim s = Standing(hz, 2);
        s.boxes.push_back(s.WallAhead(0.20f, 0.0f));
        s.Run(0.5f);
        s.grip[2] -= 0.65f;
        s.Run(0.8f);
        const float held = solid::Length(s.move);
        s.walk[2] = 1.5f;
        float was = held, leap = 0.0f;
        int gone = -1;
        for (int n = 0; n < static_cast<int>(hz * 0.6f); ++n) {
            s.Frame();
            const float now = solid::Length(s.move);
            leap = std::fmax(leap, std::fabs(now - was) * hz / 72.0f);
            was = now;
            if (gone < 0 && !s.moved)
                gone = n;
            else if (gone >= 0 && s.moved)
                gone = 1000;
        }
        Report("G10", "held deep in a wall, he steps back from it: back in his hands smoothly and soon", held > 0.4f && leap < 0.13f && gone >= 0 && gone / hz < held / 1.5f + 0.13f && s.finite, "%.0f a second: held %.0f cm back, the most in a picture %.1f cm, his again after %.0f ms", hz,
               held * 100, leap * 100, gone * 1000.0f / hz);
    }
    // An edge: a low wall before him, the barrel through its top's front edge by 2 cm, the muzzle well past it and in sight: never drawn back, but moved aside past that edge, over it
    // ("solidwalk 0": left alone in it).
    for (const bool walk : {false, true})
    for (const float past : {0.30f, 0.45f, 0.60f}) {
        Sim s = Standing(72.0f, 2);
        s.words.walk = walk;
        s.noise = 0.0005f;
        Box low = s.WallAhead(-past, 0.0f, 1.0f, 0.5f);
        float axis[3][3];
        Axes(low, axis);
        low.half[2] = 0.05f;
        for (int i = 0; i < 3; ++i)
            low.at[i] = s.realTip[i] - s.forward[i] * past - axis[2][i] * low.half[2];
        low.at[1] = s.realTip[1] + 0.02f - low.half[1];
        s.boxes.push_back(low);
        int moved = 0;
        float leap = 0.0f, was[3] = {};
        for (int n = 0; n < 144; ++n) {
            s.Frame(), moved += s.moved;
            leap = std::fmax(leap, solid::Apart(was, s.move));
            std::memcpy(was, s.move, sizeof(was));
        }
        if (!walk) {
            Report("G9", "the barrel through a low wall's edge, the muzzle in sight past it, solidwalk 0: left alone", moved == 0 && s.finite, "%.0f cm past it: moved in %d of 144 frames", past * 100, moved);
            continue;
        }
        const float up = s.drawnTip[1] - s.realTip[1], off = solid::Length(s.move);
        Report("G9", "the barrel through a low wall's edge, the muzzle in sight past it: moved aside past it", moved > 130 && up > 0.022f && off < 0.055f && leap < 0.055f && s.finite,
               "%.0f cm past it: %.1f cm over, %.1f cm in all; moved in %d of 144 frames, the most in one %.1f cm", past * 100, up * 100, off * 100, moved, leap * 100);
    }
}

// ---- G: the gun at a wall ----
void RowsGun() {
    RowsGunDeep();
    for (const float hz : {60.0f, 72.0f, 90.0f})
        for (const int late : {1, 2, 3}) {
            // Head on, the gun brought at the wall at 0.5 and 2 m/s till the muzzle is 10 cm in, held, and taken out.
            for (const float speed : {0.5f, 2.0f}) {
                Sim s = Standing(hz, late);
                Box wall = s.WallAhead(0.30f, 0.0f);
                s.boxes.push_back(wall);
                s.Run(0.5f);
                float worst = -1.0f, line = 0.0f, home = s.grip[2];
                bool bits = true;
                for (int n = 0; n < 400; ++n) {
                    const float t = n / hz;
                    const float in = std::fmin(speed * t, 0.40f), out = t > 1.5f ? std::fmin((t - 1.5f) * speed, 0.40f) : 0.0f;
                    s.grip[2] = home - in + out;
                    s.Frame();
                    if (t > 0.05f)
                        worst = std::fmax(worst, Past(wall, s.drawnTip));
                    // (Its barrel's line the real one: moved only along it.)
                    const float off[3] = {s.drawnTip[0] - s.realTip[0], s.drawnTip[1] - s.realTip[1], s.drawnTip[2] - s.realTip[2]};
                    const float along = Dot(off, s.forward);
                    const float side[3] = {off[0] - along * s.forward[0], off[1] - along * s.forward[1], off[2] - along * s.forward[2]};
                    line = std::fmax(line, solid::Length(side));
                    if (Past(wall, s.realTip) < -solid::kSkin - 0.004f)
                        bits = bits && !s.moved;
                }
                char id[16];
                std::snprintf(id, sizeof(id), "G1");
                Report(id, "head on, the muzzle never past the face", worst < 0.003f && line < 0.0002f && bits && s.finite && s.worstPush <= solid::kGunMost + 1e-4f,
                       "%.0f Hz, %d late, %.1f m/s: %.1f mm past at the most (3), off the barrel's line %.2f mm, free of it drawn as real %s", hz, late, speed, worst * 1000.0f,
                       line * 1000.0f, bits ? "to the bit" : "NOT");
            }
        }
    // At a slant.
    for (const float degrees : {45.0f, 70.0f}) {
        Sim s = Standing(72.0f, 2);
        Box wall = s.WallAhead(0.20f, degrees, 3.0f);
        s.boxes.push_back(wall);
        s.Run(0.5f);
        float worst = -1.0f, home = s.grip[2], reach = degrees > 60.0f ? 0.30f : 0.28f;
        for (int n = 0; n < 200; ++n) {
            s.grip[2] = home - std::fmin(0.5f * n / 72.0f, reach);
            s.Frame();
            worst = std::fmax(worst, Past(wall, s.drawnTip));
        }
        const float real = Past(wall, s.realTip);
        Report("G2", "at a slant, the muzzle never past the face", worst < 0.003f && s.moved, "%.0f degrees: the real one %.1f cm in, the drawn %.1f mm past at the most, moved %.1f cm", degrees,
               real * 100.0f, worst * 1000.0f, solid::Length(s.move) * 100.0f);
    }
    {
        // 60 degrees and 10 cm deep: still held.
        Sim s = Standing(72.0f, 2);
        Box wall = s.WallAhead(0.10f, 60.0f, 3.0f);
        s.boxes.push_back(wall);
        s.Run(0.5f);
        const float home = s.grip[2];
        for (int n = 0; n < 200; ++n) {
            s.grip[2] = home - std::fmin(0.5f * n / 72.0f, 0.30f);  // (0.20 past the face along the barrel: 10 cm deep)
            s.Frame();
        }
        Report("G3", "at 60 degrees and 10 cm deep, still pushed", s.moved && std::fabs(Past(wall, s.realTip) - 0.10f) < 0.005f && Past(wall, s.drawnTip) < 0.002f,
               "the real muzzle %.1f cm in, the drawn %.1f mm out of it, moved %.1f cm", Past(wall, s.realTip) * 100.0f, -Past(wall, s.drawnTip) * 1000.0f,
               solid::Length(s.move) * 100.0f);
    }
    {
        // The way out over every angle: no step, and out by the whole depth.
        float worstStep = 0.0f, worstOut = 0.0f, was[3] = {};
        bool have = false;
        const float depth = 0.03f, forward[3] = {0, 0, 1};
        for (float a = 0.0f; a <= 89.0f; a += 0.1f) {
            const float n[3] = {std::sin(a * kDeg), 0.0f, -std::cos(a * kDeg)}, against = std::cos(a * kDeg);
            float push[3];
            solid::WayOut(forward, n, depth, against, push);
            worstOut = std::fmax(worstOut, std::fabs(Dot(push, n) - depth));
            if (have)
                worstStep = std::fmax(worstStep, solid::Apart(push, was));
            std::memcpy(was, push, sizeof(was));
            have = true;
        }
        Report("G4", "the way out over every angle", worstStep < 0.0006f && worstOut < 1e-5f,
               "3 cm deep: a tenth of a degree moves it %.2f mm at the most (0.6), and it's always out by the depth to %.3f mm", worstStep * 1000.0f, worstOut * 1000.0f);
    }
    {
        // Too deep: let go the same frame, and held at the limit with noise it doesn't flicker; out, and it holds again at once. (With a number of its own, "solidgun 1
        // 0.22": without one a wall that hides the muzzle has it further, G8.)
        Sim s = Standing(72.0f, 2);
        s.words.gunHeld = solid::kGunMost;
        s.noise = 0.0005f;
        Box wall = s.WallAhead(0.20f, 0.0f);
        s.boxes.push_back(wall);
        s.Run(0.5f);
        const float home = s.grip[2];
        for (int n = 0; n < 144; ++n) {
            s.grip[2] = home - std::fmin(0.5f * n / 72.0f, 0.20f + solid::kGunMost - solid::kSkin);
            s.Frame();
        }
        int letGo = 0;
        bool was = s.moved;
        for (int n = 0; n < 720; ++n) {
            s.Frame();
            letGo += was && !s.moved;
            was = s.moved;
        }
        s.grip[2] = home - 0.55f;
        s.Frame();
        const bool free = !s.moved;
        s.Run(0.5f);
        for (int n = 0; n < 72; ++n) {
            s.grip[2] = home - 0.55f + std::fmin(0.5f * n / 72.0f, 0.25f);  // back to 10 cm in: still let go
            s.Frame();
        }
        const bool stays = !s.moved;
        s.grip[2] = home - 0.10f;
        s.Run(0.3f);
        s.grip[2] = home - 0.25f;
        s.Run(0.1f);
        Report("G5", "too deep, let go; no flicker at the limit", letGo <= 1 && free && stays && s.moved,
               "held at 22 cm for 10 s it let go %d times (1 at most); 35 cm in, free the same frame %s; 10 cm in on the way out, still free %s; out and in again, held %s", letGo,
               free ? "yes" : "NO", stays ? "yes" : "NO", s.moved ? "yes" : "NO");
    }
}

// ---- N: no wall where there's none ----
void RowsNone() {
    struct Case {
        const char* what;
        int which;
    };
    for (const Case c : {Case{"beside a door's jamb", 0}, Case{"past a wall's end", 1}, Case{"over a low wall", 2}, Case{"through a window", 3}}) {
        Sim s = Standing(72.0f, 3);
        // The gun through the hole, 6 cm or more from what's round it, held 30 cm past the face; then swept 20 cm out from over the solid part and back.
        Box a = s.WallAhead(-0.30f, 0.0f), b = a, lintel = a, sill = a;
        float axis[3][3];
        Axes(a, axis);
        const auto shift = [&](Box& box, float x, float y) {
            for (int i = 0; i < 3; ++i)
                box.at[i] += axis[0][i] * x + axis[1][i] * y;
        };
        if (c.which == 0 || c.which == 3) {
            a.half[0] = b.half[0] = 1.0f;
            shift(a, 1.0f + 0.07f, 0.0f);
            shift(b, -1.0f - 0.60f, 0.0f);
            s.boxes = {a, b};
        }
        if (c.which == 1) {
            a.half[0] = 1.0f;
            shift(a, 1.0f + 0.07f, 0.0f);
            s.boxes = {a};
        }
        if (c.which == 2) {
            a.half[1] = 0.5f;
            shift(a, 0.0f, -0.5f - 0.07f);
            s.boxes = {a};
        }
        if (c.which == 3) {
            lintel.half[1] = sill.half[1] = 0.5f;
            shift(lintel, 0.0f, 0.5f + 0.30f);
            shift(sill, 0.0f, -0.5f - 0.07f);
            s.boxes.push_back(lintel), s.boxes.push_back(sill);
        }
        int pushed = 0;
        for (int n = 0; n < 216; ++n) {
            s.Frame();
            pushed += s.moved;
        }
        // Swept along with the muzzle past the wall's plane, still in the opening: 5 cm to and fro at 1 Hz.
        const float homeX = s.grip[0], homeY = s.grip[1];
        for (int n = 0; n < 216; ++n) {
            const float swing = 0.04f * std::sin(n / 72.0f * 6.2832f);
            s.grip[0] = homeX + (c.which == 2 ? 0.0f : swing);
            s.grip[1] = homeY + (c.which == 2 ? std::fabs(swing) : 0.0f);
            s.Frame();
            pushed += s.moved;
        }
        Report("N1", c.what, pushed == 0, "the muzzle 30 cm past the face and 7 cm from the edge, still and swung 4 cm: %d frames of 432 pushed", pushed);
    }
    {
        // Out from in front of a wall past its end: free within the answers' lag.
        Sim s = Standing(72.0f, 3);
        Box a = s.WallAhead(0.10f, 0.0f, 0.5f);
        s.boxes = {a};
        s.Run(0.5f);
        const float homeZ = s.grip[2], homeX = s.grip[0];
        s.grip[2] = homeZ - 0.20f;
        s.Run(0.5f);
        const bool held = s.moved;
        int after = -1;
        for (int n = 0; n < 144; ++n) {
            s.grip[0] = homeX + 0.8f * n / 72.0f;
            s.Frame();
            float axis[3][3];
            Axes(a, axis);
            const float d[3] = {s.realTip[0] - a.at[0], s.realTip[1] - a.at[1], s.realTip[2] - a.at[2]};
            if (std::fabs(Dot(d, axis[0])) > a.half[0])
                after = s.moved ? (after < 0 ? 1 : after + 1) : after < 0 ? 0 : after;
        }
        Report("N2", "swept off a wall's end at 0.8 m/s", held && after >= 0 && after <= 4, "held on it %s; %d frames of a ghost past the end (4 at most, the answers 3 late)", held ? "yes" : "NO", after);
    }
}

// ---- H: the hard rule ----
void RowsHard() {
    struct Case {
        const char* what;
        float walk[3];  // along the wall (x), up, away from it (the soldier's: right, up, back; m/s)
        float turn;     // the stick, degrees a second
        int within;     // ticks till it's told
    };
    const Case cases[] = {{"walking along it at 0.4 m/s", {0.4f, 0, 0}, 0, 2}, {"at 1.5 m/s", {1.5f, 0, 0}, 0, 1}, {"at 4 m/s", {4, 0, 0}, 0, 1}, {"backing off at 1.5 m/s", {0, 0, 1.5f}, 0, 1},
                          {"walking into it at 1.5 m/s", {0, 0, -1.5f}, 0, 1}, {"a turn on the stick at 60 degrees a second", {0, 0, 0}, 60, 1}, {"a crouch", {0, -2.0f, 0}, 0, 1}};
    // (The gun with "solidwalk 0"; the hand either way. The gun as he moves: never past the face, tools/slideguntest.cpp walks it further.)
    for (const bool walk : {false, true})
    for (const float hz : {60.0f, 72.0f, 90.0f})
        for (const Case& c : cases) {
            Sim s = Standing(hz, 2);
            s.words.walk = walk;
            s.hands = true;
            s.words.hands = true;
            s.hand[0].free = true;
            Box wall = s.WallAhead(0.02f, 0.0f, 40.0f, 5.0f);
            s.boxes = {wall};
            // The left palm on it too: 3 cm in.
            const float at[3] = {-0.15f, 1.4f, 0};
            std::memcpy(s.palm[0], at, sizeof(at));
            float axis[3][3], palmWorld[3], room[3];
            Axes(wall, axis);
            s.ToWorld(at, palmWorld);
            const float past = Past(wall, palmWorld);
            for (int i = 0; i < 3; ++i)
                palmWorld[i] += axis[2][i] * (past + 0.06f);  // (6 cm before it)
            s.ToRoom(palmWorld, room);
            std::memcpy(s.palm[0], room, sizeof(room));
            s.grip[2] -= 0.10f;
            s.palm[0][2] += 0.0f;
            s.Run(1.0f);
            const bool heldGun = s.moved, heldHand = s.handMoved[0];
            // Off he goes.
            for (int i = 0; i < 3; ++i)
                s.walk[i] = c.walk[i];
            s.stickTurn = c.turn;
            int lateFrames = 0, ticks = 0, frames = 0, heldOn = 0;
            float past_ = -1.0f;
            double seen[3];
            std::memcpy(seen, s.bodyDrawn, sizeof(seen));
            const float yaw = s.bodyYaw;
            for (int n = static_cast<int>((c.walk[1] != 0.0f ? 0.3f : 1.0f) * hz); n > 0; --n) {
                const double before[3] = {s.bodyDrawn[0], s.bodyDrawn[1], s.bodyDrawn[2]};
                s.Frame();
                ticks += std::memcmp(before, s.bodyDrawn, sizeof(before)) != 0;
                ++frames;
                // (Told a frame on: the last picture's room is what's known.)
                const bool told = c.turn != 0.0f ? (s.bodyYaw - yaw) / kDeg > solid::kTurned + 2.0f * c.turn / hz : ticks > c.within || frames > 5 * c.within;
                if (told && ((s.moved && !walk) || s.handMoved[0]))
                    ++lateFrames;
                float here[3];
                s.ToWorld(s.head, here);
                const bool before_ = Past(wall, here) < -0.2f && !(c.turn > 0.0f && Past(wall, s.realTip) < -0.02f);  // (he himself before it, the wall no thing to him here)
                heldOn += s.moved || !before_;
                past_ = before_ ? std::fmax(past_, Past(wall, s.drawnTip)) : past_;
            }
            // He stops: nothing for a quarter second, then eased in.
            for (float& w : s.walk)
                w = 0.0f;
            s.stickTurn = 0.0f;
            // (Back to where the gun was in the wall by 8.5 cm, him standing wherever he is now.)
            Box again = s.WallAhead(-0.085f, 0.0f, 40.0f, 5.0f);
            s.boxes = {again};
            float first = -1.0f, step = 0.0f, was = solid::Length(s.move);  // (what's left of the way back from the wall he walked through)
            for (int n = 0; n < static_cast<int>(hz); ++n) {
                s.Frame();
                const float push = solid::Length(s.move);
                if (push > 0.0f && first < 0.0f)
                    first = (n + 1) / hz;
                step = std::fmax(step, push - was);
                was = push;
            }
            if (walk) {
                // (The room's known a picture on, by its 30 ticks: as far in as he went in one.)
                const float speed = std::fmax(std::sqrt(c.walk[0] * c.walk[0] + c.walk[1] * c.walk[1] + c.walk[2] * c.walk[2]), c.turn * kDeg * 1.2f);
                Report("H1", c.what, heldGun && heldHand && lateFrames == 0 && past_ < speed / 30.0f + 0.004f && (c.walk[2] > 0.0f || heldOn >= frames - 2) && first >= 0.0f && first < 0.1f && step < 0.105f && s.moved,
                       "%.0f Hz, the gun held on: in %d of %d frames, %.1f mm past the face at the most; the hand let go of; the wall again %.2f s after it stood there, %.1f mm a frame at the most", hz, heldOn, frames,
                       past_ * 1000.0f, first, step * 1000.0f);
                continue;
            }
            Report("H1", c.what, heldGun && heldHand && lateFrames == 0 && first >= 0.2f && first <= 0.40f && step < 0.10f * (1.0f / hz / solid::kEaseIn) + 0.004f && s.moved,
                   "%.0f Hz: held before %s/%s; %d frames of a push once he's known to move; back %.2f s after he stopped, %.1f mm a frame at the most", hz, heldGun ? "gun" : "NOT",
                   heldHand ? "hand" : "NOT", lateFrames, first, step * 1000.0f);
        }
    {
        // Through a doorway at 1.5 m/s with the gun across it: never in its frame, and in his hands before and after ("solidwalk 0": nothing's pushed all the way through).
        for (const bool walk : {false, true}) {
        Sim s = Standing(72.0f, 2);
        s.words.walk = walk;
        Box a = s.WallAhead(0.60f, 0.0f, 1.0f), b = a;
        float axis[3][3];
        Axes(a, axis);
        for (int i = 0; i < 3; ++i)
            a.at[i] += axis[0][i] * 1.35f, b.at[i] -= axis[0][i] * 1.35f;
        s.boxes = {a, b};
        s.way[0] = 0.8f, s.way[2] = -0.6f;
        s.Run(0.5f);
        s.walk[2] = -1.5f;
        s.Run(0.1f);
        int pushed = 0, in_ = 0;
        float deep = 0.0f;
        for (int n = 0; n < 144; ++n) {
            s.Frame();
            pushed += s.moved;
            for (int k = 0; k <= 40; ++k) {
                float at[3];
                for (int i = 0; i < 3; ++i)
                    at[i] = s.drawnTip[i] - s.forward[i] * 0.78f * k / 40.0f;
                deep = std::fmax(deep, std::fmin(std::fmin(-Past(a, at) + 2.0f * a.half[2], Past(a, at)), Inside(a, at) || Inside(b, at) ? 1.0f : 0.0f));
                if (Inside(a, at) || Inside(b, at)) {
                    ++in_;
                    break;
                }
            }
        }
        if (walk)
            Report("H2", "through a doorway, the gun across it", deep < 0.09f && in_ < 9 && pushed > 0 && pushed < 72 && !s.moved, "in the frame in %d pictures, %.1f cm at the most (by its ticks he goes 5 at once); held off it in %d of 144, his again after", in_, deep * 100.0f, pushed);
        else
            Report("H2", "through a doorway, the gun across it, solidwalk 0", pushed == 0, "%d frames of 144 pushed", pushed);
        }
    }
    {
        // ... and wherever he stops in it (P11's own, the gun; the owner, 2026-12-22): never on the wall's far side from him, never further off his hands than it may be, and in his hands
        // again with his next step.
        for (const bool walk : {false, true}) {
        int walked = 0, late = 0, stops = 0, held = 0, far_ = 0, again = 0, sunk = 0;
        float most = 0.0f;
        for (const float across : {0.8f, 0.35f, -0.35f, -0.8f})
            for (int stop = 0; stop < 20; ++stop) {
                Sim s = Standing(72.0f, 2);
                s.words.walk = walk;
                Box a = s.WallAhead(0.60f, 0.0f, 1.0f), b = a;
                float axis[3][3];
                Axes(a, axis);
                for (int i = 0; i < 3; ++i)
                    a.at[i] += axis[0][i] * 1.35f, b.at[i] -= axis[0][i] * 1.35f;
                a.half[2] = b.half[2] = 0.07f, a.entity = 80, b.entity = 81;
                s.boxes = {a, b};
                s.way[0] = across, s.way[2] = -std::sqrt(1.0f - across * across);
                s.Run(0.5f);
                const double from = s.body[2];
                s.walk[2] = -1.5f;
                for (int n = 0; std::fabs(s.body[2] - from) < 0.4f + 0.1f * stop; ++n) {
                    s.Frame();
                    walked += n >= 7, late += n >= 7 && s.moved;
                }
                s.walk[2] = 0.0f;
                s.Run(0.8f);
                ++stops, held += s.moved;
                sunk += Past(a, s.realTip) > 0.0f && Past(a, s.realTip) < solid::kGunHeld - 0.05f && Inside(a, s.drawnTip);
                most = std::fmax(most, solid::Length(s.move));
                const float grip[3] = {s.drawnGun[3] + s.drawnOrigin[0], s.drawnGun[7] + s.drawnOrigin[1], s.drawnGun[11] + s.drawnOrigin[2]};
                float eyes[3];
                s.ToWorld(s.head, eyes);
                ground::SweepHit hit;
                far_ += Cast(s.boxes, eyes, grip, hit) && !Cast(s.boxes, eyes, s.realGrip, hit);
                s.walk[2] = -1.5f;
                s.Run(walk ? 1.6f : 11.0f / 72.0f);  // (held deep: back in his hands over a moment, G10; held on as he goes: once he's through)
                again += s.moved;
            }
        if (walk)
            Report("H3", "stopped in a doorway, the gun in its frame, held on as he walks", walked > 1500 && far_ == 0 && again == 0 && sunk == 0 && held > 0 && held < stops && most <= solid::kGunHeld + 1e-4f,
                   "held off it in %d of %d pictures of walking; %d stops: the frame has the gun at %d, %.1f cm at the most, in it at %d (0), on the wall's far side from him at %d (0); through it, held still at %d (0)",
                   late, walked, stops, held, most * 100.0f, sunk, far_, again);
        else
        Report("H3", "stopped in a doorway, the gun in its frame, solidwalk 0", walked > 1500 && late == 0 && far_ == 0 && again == 0 && sunk == 0 && held > 0 && held < stops && most <= solid::kGunHeld + 1e-4f,
               "held back in %d of %d pictures of walking (0); %d stops: the frame has the gun at %d, %.1f cm at the most, on the wall's far side from him at %d (0); walking on, held still at %d (0)", late, walked,
               stops, held, most * 100.0f, far_, again);
        }
    }
}

// ---- M: not moving ----
void RowsStill() {
    struct Case {
        const char* what;
        float swing, shake;
    };
    for (const Case c : {Case{"the gun swung at 100 degrees a second", 100, 0}, Case{"at 300", 300, 0}, Case{"the head shaken at 2.5 Hz", 0, 1}, Case{"both", 100, 1}}) {
        Sim s = Standing(72.0f, 2);
        // (The gun's look is where the game's eye goes: 7.73 cm ahead of him along it, at the ticks.)
        s.noise = 0.0f;
        float gameEyeMost = 0.0f, eyeWas[2] = {}, eye[2] = {};
        double tick = 0.0;
        int moving = 0;
        const int frames = 216;
        for (int n = 0; n < frames; ++n) {
            const float t = n / 72.0f;
            const float amplitude = c.swing > 0.0f ? 20.0f : 0.0f, rate = c.swing > 0.0f ? c.swing / (amplitude * 6.2832f * 0.63662f) : 0.0f;
            const float yaw = amplitude * std::sin(t * rate * 6.2832f) * kDeg;
            s.way[0] = -std::sin(yaw), s.way[2] = -std::cos(yaw);
            if (c.shake > 0.0f) {
                s.headYaw = 25.0f * kDeg * std::sin(t * 2.5f * 6.2832f);
                s.headPitch = 6.0f * kDeg * std::sin(t * 5.0f * 6.2832f);
                s.head[0] = 0.03f * std::sin(t * 2.5f * 6.2832f);
            }
            s.Frame();
            moving += s.world.room.moving;
            if (t >= tick) {
                tick += 1.0 / 30.0;
                eye[0] = -0.0773f * std::sin(yaw), eye[1] = -0.0773f * std::cos(yaw);
            }
            if (n)
                gameEyeMost = std::fmax(gameEyeMost, std::hypot(eye[0] - eyeWas[0], eye[1] - eyeWas[1]) * 72.0f);
            eyeWas[0] = eye[0], eyeWas[1] = eye[1];
        }
        Report("M1", c.what, moving == 0 && s.world.room.moved < 0.001f, "taken for moving in %d of %d frames; by the game's eye frame to frame he'd have gone %.2f m/s (over 0.3: moving%s)", moving, frames,
               gameEyeMost, c.swing > 0.0f ? (gameEyeMost > 0.3f ? ", wrongly" : "") : ", not asked of it");
        if (c.swing > 0.0f)
            Report("M1b", "... which is why it isn't asked", gameEyeMost > 0.3f, "%.2f m/s", gameEyeMost);
    }
    {
        // The push steady with the head shaking, the gun held still in the wall.
        Sim s = Standing(72.0f, 2);
        s.noise = 0.0f;
        Box wall = s.WallAhead(0.05f, 20.0f);
        s.boxes = {wall};
        s.grip[2] -= 0.12f;
        s.Run(0.5f);
        float low = 1.0f, high = 0.0f;
        for (int n = 0; n < 216; ++n) {
            const float t = n / 72.0f;
            s.headYaw = 25.0f * kDeg * std::sin(t * 2.5f * 6.2832f);
            s.headPitch = 6.0f * kDeg * std::sin(t * 5.0f * 6.2832f);
            s.head[0] = 0.03f * std::sin(t * 2.5f * 6.2832f);
            s.Frame();
            const float push = solid::Length(s.move);
            low = std::fmin(low, push), high = std::fmax(high, push);
        }
        Report("M2", "the push steady while the head shakes", low > 0.0f && high - low < 0.002f, "%.2f to %.2f cm", low * 100.0f, high * 100.0f);
    }
    {
        // The picture two frames behind now and then: the right head found by the tilt.
        Sim s = Standing(72.0f, 2);
        s.noise = 0.0f;
        int moving = 0, other = 0;
        float heads[3][12] = {};
        for (int n = 0; n < 216; ++n) {
            const float t = n / 72.0f;
            s.headYaw = 25.0f * kDeg * std::sin(t * 2.5f * 6.2832f);
            s.headPitch = 10.0f * kDeg * std::sin(t * 3.0f * 6.2832f + 0.7f);
            std::memcpy(heads[2], heads[1], sizeof(heads[2]));
            std::memcpy(heads[1], s.headWas, sizeof(heads[1]));
            if (n > 3 && n % 7 == 0)  // (this frame still sees the picture before the last)
                std::memcpy(s.headWas, heads[2], sizeof(heads[2]));
            s.Frame();
            moving += s.world.room.moving;
            other += s.world.room.which == 2;
        }
        Report("M3", "a picture built with the head before last", moving == 0 && other > 10, "taken for moving in %d frames, the older head found %d times of 30", moving, other);
    }
}

// ---- T: things ----
void RowsThings() {
    {
        Sim s = Standing(72.0f, 2);
        Box car = s.WallAhead(0.05f, 0.0f);
        car.what = ground::kMoving;
        car.entity = 77;
        s.boxes = {car};
        s.grip[2] -= 0.10f;
        int first = -1;
        for (int n = 0; n < 30 && first < 0; ++n) {
            s.Frame();
            first = s.moved ? n + 1 : -1;
        }
        s.Run(0.5f);
        const bool held = s.moved && Past(car, s.drawnTip) < 0.002f;
        // Pulling away.
        for (int i = 0; i < 3; ++i)
            s.boxes[0].velocity[i] = s.forward[i] * 1.5f;
        int frames = 0;
        for (; frames < 72; ++frames) {
            s.Frame();
            if (!s.moved)
                break;
        }
        Report("T1", "a parked car", held && first >= 3 && first <= 7 && frames <= 13, "held from frame %d (its second answer, and its edges'); pulling away at 1.5 m/s, free after %d frames (13: it's 5 cm in, and 0.1 s)", first, frames);
    }
    for (const float speed : {1.0f, 5.0f, 10.0f}) {
        // One driving at the gun, its front to it, and off beside it.
        Sim s = Standing(72.0f, 2);
        s.hands = s.words.hands = true;
        s.hand[0].free = true;
        const float at[3] = {-0.1f, 1.45f, -0.9f};
        std::memcpy(s.palm[0], at, sizeof(at));
        Box car = s.WallAhead(3.0f, 0.0f, 0.9f, 0.7f);
        car.half[2] = 2.0f;
        for (int i = 0; i < 3; ++i)
            car.at[i] += s.forward[i] * 1.9f, car.velocity[i] = -s.forward[i] * speed;
        car.what = ground::kMoving;
        car.entity = 78;
        s.boxes = {car};
        int pushed = 0;
        for (int n = 0; n < static_cast<int>(72.0f * 7.0f / speed); ++n) {
            s.Frame();
            pushed += s.moved + s.handMoved[0];
        }
        Report("T2", "a car driving at the gun and the hand", pushed == 0, "%.0f m/s: %d frames pushed", speed, pushed);
    }
    {
        Sim s = Standing(72.0f, 3);
        Box glass = s.WallAhead(0.05f, 0.0f);
        glass.what = ground::kBreakable;
        s.boxes = {glass};
        s.grip[2] -= 0.10f;
        s.Run(0.5f);
        const bool held = s.moved;
        s.boxes.clear();
        int frames = 0;
        for (; frames < 72; ++frames) {
            s.Frame();
            if (!s.moved)
                break;
        }
        Report("T3", "glass broken in contact", held && frames <= 11, "held %s, free after %d frames (11: its answers 3 late, and 0.1 s)", held ? "yes" : "NO", frames);
    }
    {
        bool none = true;
        const float n[3] = {0, 0, 1}, way[3] = {0, 0, -1}, same[3] = {0, 0, 1};
        for (const ground::What w : {ground::kUnknown, ground::kWater, ground::kTrigger, ground::kCharacter, ground::kBody})
            none = none && !solid::Stops(w, n, way);
        bool all = true;
        for (const ground::What w : {ground::kTerrain, ground::kStatic, ground::kGroup, ground::kBreakable, ground::kMoving})
            all = all && solid::Stops(w, n, way) && !solid::Stops(w, n, same);
        const bool his = solid::StopsAsSoldier(ground::kCharacter, 7, 500, n, way) && !solid::StopsAsSoldier(ground::kCharacter, 500, 500, n, way) && !solid::StopsAsSoldier(ground::kCharacter, 7, 0, n, way) &&
                         solid::StopsAsSoldier(ground::kBody, 9, 0, n, way) && !solid::StopsAsSoldier(ground::kStatic, 1, 500, n, way) && !solid::StopsAsSoldier(ground::kCharacter, 7, 500, n, same);
        // A soldier counts from the first ray that meets him where it's known he stands; one who walks not at all; one nothing is known of from the second.
        const auto rays = [&](float speed, float nearer) {
            solid::World w;
            w.self = 500;
            int from = 0;
            for (int k = 1; k <= 3; ++k) {
                ground::FanAnswer a;
                a.n = 1, a.at = 1000 + 25 * k, a.asked[0].tag = solid::kBarrelBody;
                a.asked[0].to[2] = -1.0f;
                ground::SweepHit& h = a.hit[0];
                h.hit = true, h.what = ground::kCharacter, h.entity = 7, h.along = 0.5f, h.speed = speed;
                h.point[2] = -0.5f + nearer * k, h.normal[2] = 1.0f;
                solid::Answered(w, a);
                from = from ? from : w.rays[solid::kBarrelBody].hit ? k : 0;
            }
            return from;
        };
        const int kneels = rays(0.0f, 0.0f), slides = rays(0.1f, 0.06f), goes = rays(1.4f, 0.035f), unknown = rays(-1.0f, 0.0f), slid = rays(-1.0f, 0.06f);
        Report("T4b", "a soldier who stands stops the gun from the first ray that meets him", kneels == 1 && slides == 1 && goes == 0 && unknown == 2 && slid == 0,
               "from ray %d, %d with the ray sliding over him; who walks %d (never); nothing known of him: from ray %d, %d with it sliding", kneels, slides, goes, unknown, slid);
        Report("T4", "what stops things", none && all && his, "the walls' rays: never soldiers, bodies, water, triggers nor what isn't known, nor anything from behind (a ray begun inside); the soldiers' own: soldiers but the player's, "
               "nobody while his isn't known");
    }
    {
        // The whole gun in a box: every ray begins inside.
        Sim s = Standing(72.0f, 2);
        Box around = s.WallAhead(0.0f, 0.0f, 3.0f, 3.0f);
        around.half[2] = 3.0f;
        s.boxes = {around};
        int pushed = 0;
        for (int n = 0; n < 72; ++n) {
            s.Frame();
            pushed += s.moved;
        }
        Report("T5", "a ray begun inside something", pushed == 0, "%d frames pushed", pushed);
    }
}

// ---- B: bad input ----
void RowsBad() {
    const auto held = [](int late = 2) {
        Sim s = Standing(72.0f, late);
        Box wall = s.WallAhead(0.05f, 0.0f);
        s.boxes = {wall};
        s.grip[2] -= 0.12f;
        s.Run(0.6f);
        return s;
    };
    {
        int bad = 0, runs = 0;
        for (const float v : {NAN, INFINITY, -INFINITY})
            for (int which = 0; which < 9; ++which) {
                Sim s = held();
                if (!s.moved)
                    ++bad;
                float* const what[] = {&s.grip[0], &s.way[1], &s.head[1], &s.headYaw, &s.mapWas[3], &s.mapWas[5], &s.originWas[2], &s.headWas[7], &s.roomToEyes};
                const float was = *what[which];
                *what[which] = v;
                s.Frame();
                const bool free = !s.moved || (which == 8 && s.finite);
                *what[which] = was;
                if (!free || !s.finite)
                    ++bad;
                for (int n = 0; n < 72; ++n)
                    s.Frame();
                bad += !s.finite || !s.moved;  // (and it's well again after)
                ++runs;
            }
        Report("B1", "numbers that aren't", bad == 0, "%d runs, a NaN or an infinity in each input for a frame: drawn as real in it and right again after, %d wrong", runs, bad);
    }
    {
        Sim s = held();
        s.loseEvery = 5;
        int let = 0;
        for (int n = 0; n < 360; ++n) {
            s.Frame();
            let += !s.moved;
        }
        Report("B2", "one ray in five lost", let == 0, "%d frames of 360 without the push (the answer before is good for 0.1 s)", let);
        s.answers = false;
        int frames = 0;
        for (; frames < 72 && s.moved; ++frames)
            s.Frame();
        Report("B3", "no more answers", frames <= 8 && !s.moved, "free after %d frames", frames);
        s.answers = true;
        s.loseEvery = 0;
        s.Run(0.5f);
        const bool back = s.moved;
        s.ageBy = 0.12f;
        s.Run(0.2f);
        Report("B4", "answers 120 ms old", back && !s.moved, "back with fresh ones %s, let go with old ones %s", back ? "yes" : "NO", !s.moved ? "yes" : "NO");
    }
    {
        Sim s = held();
        s.body[0] += 5.0;
        s.bodyDrawn[0] += 5.0;
        s.Frame();
        s.Frame();
        const bool free = !s.moved && s.world.room.moving;
        Report("B5", "a jump of 5 m", free, "%s", free ? "free, and taken for moving" : "NOT FREE");
        Sim g = held();
        g.Frame(true);
        const bool fresh = !g.moved && !g.world.rays[solid::kBarrel].have && g.world.room.moving;
        Report("B6", "a gap in the frames", fresh, "%s", fresh ? "everything afresh" : "NOT AFRESH");
        Sim q = held();
        q.shut = solid::Why::kScene;
        q.Frame();
        const bool scene = !q.moved && q.world.asks == 0;
        q.shut = solid::Why::kHolds;
        Report("B7", "a scene", scene, "free the same frame, nothing asked");
    }
}

// ---- E: a reload, the eye ----
void RowsEye() {
    for (const bool walk : {false, true}) {
        Sim s = Standing(72.0f, 2);
        s.words.walk = walk;
        Box wall = s.WallAhead(0.05f, 0.0f);
        s.boxes = {wall};
        s.grip[2] -= 0.12f;
        s.Run(0.5f);
        const bool held = s.moved;
        float was[3], steps[2];
        std::memcpy(was, s.drawnTip, sizeof(was));
        s.gunShut = solid::Why::kReload;
        s.Frame();
        steps[0] = solid::Apart(was, s.drawnTip);
        const bool free = !s.moved && (walk ? solid::Length(s.world.carried) > 0.05f : s.world.gun.why == solid::Why::kReload);
        s.Run(1.0f);
        std::memcpy(was, s.drawnTip, sizeof(was));
        s.gunShut = solid::Why::kHolds;
        s.Frame();
        steps[1] = solid::Apart(was, s.drawnTip);
        const float first = solid::Length(s.move);
        s.Run(0.2f);
        Report("E1", walk ? "a hand at its reload" : "the same, \"solidwalk 0\"", held && free && (walk ? steps[0] < 0.003f && steps[1] < 0.003f : first < 0.02f) && s.moved,
               "the push gone for what judges it the same frame %s; the gun drawn goes %.1f mm as it begins and %.1f as it ends", free ? "yes" : "NO", steps[0] * 1000.0f, steps[1] * 1000.0f);
    }
    {
        // The eyes over every place behind the sights: a push of the room given never brings the rear sight nearer than 3 cm; with little room, none.
        const float line[3] = {0, 0.109f, 0.78f}, slope = std::tan(0.29f * kDeg), rearZ = 0.294f;
        float nearest = 1.0f, worstStep = 0.0f;
        bool none = true;
        for (float off = 0.0f; off < 0.14f; off += 0.002f) {
            float was = -1.0f;
            for (float z = -0.2f; z < 0.29f; z += 0.001f) {
                const float eyes[2][3] = {{off, 0.1115f, z}, {off + 0.064f, 0.1115f, z}};
                const float room = solid::RoomToEyes(eyes, line, slope, rearZ, solid::kGunMost);
                if (off < 0.079f && room > 0.0f)
                    nearest = std::fmin(nearest, rearZ - room - z);
                if (off < 0.079f && rearZ - z - 0.03f < 0.02f)
                    none = none && room == 0.0f;
                if (was >= 0.0f)
                    worstStep = std::fmax(worstStep, std::fabs(room - was));
                was = room;
            }
        }
        Report("E2", "the sights and the eye", nearest >= 0.0299f && none && worstStep < 0.0025f,
               "the rear sight %.1f cm from the eye at the nearest by a push (3), none with under 2 cm of room %s, a millimetre of the head changes it %.1f mm at the most", nearest * 100.0f,
               none ? "yes" : "NO", worstStep * 1000.0f);
        Sim s = Standing(72.0f, 2);
        s.words.gunHeld = solid::kGunMost;
        Box wall = s.WallAhead(0.05f, 0.0f);
        s.boxes = {wall};
        s.grip[2] -= 0.17f;
        s.roomToEyes = 0.05f;
        s.Run(0.5f);
        const float capped = solid::Length(s.move);
        s.roomToEyes = 0.0f;
        s.Frame();
        Report("E3", "only as far back as there's room", std::fabs(capped - 0.05f) < 0.001f && !s.moved, "(with a limit of its own; without one G11) 5 cm of room: %.1f cm; none: %s", capped * 100.0f, s.moved ? "STILL MOVED" : "not moved");
    }
}

// ---- S: the shot's start ----
solid::Ray RayAt(const std::vector<Box>& world, const float* a, const float* b) {
    solid::Ray r;
    ground::SweepHit h;
    r.have = true;
    const float way[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const float on[3] = {b[0] + way[0] * 0.02f, b[1] + way[1] * 0.02f, b[2] + way[2] * 0.02f};
    if (Cast(world, a, on, h) && solid::Stops(h.what, h.normal, way)) {
        r.hit = r.shot = true;
        std::memcpy(r.point, h.point, sizeof(r.point));
        std::memcpy(r.normal, h.normal, sizeof(r.normal));
        r.what = h.what;
    }
    return r;
}
solid::ShotIn ShotOf(const std::vector<Box>& world, const float* eye, const float* grip, const float* muzzle, const float* forward, const float* head, const float* shoulder) {
    solid::ShotIn q;
    std::memcpy(q.eye, eye, 12), std::memcpy(q.grip, grip, 12), std::memcpy(q.muzzle, muzzle, 12), std::memcpy(q.forward, forward, 12), std::memcpy(q.head, head, 12);
    std::memcpy(q.shoulder, shoulder, 12);
    q.rays[solid::kEye] = RayAt(world, eye, muzzle);
    q.rays[solid::kEyeGrip] = RayAt(world, eye, grip);
    q.rays[solid::kBarrel] = RayAt(world, grip, muzzle);
    q.rays[solid::kEyeHead] = RayAt(world, eye, head);
    q.rays[solid::kHeadMuzzle] = RayAt(world, head, muzzle);
    q.rays[solid::kShoulderGrip] = RayAt(world, shoulder, grip);
    return q;
}
Box BoxAt(float x, float y, float z, float hx, float hy, float hz) {
    Box b{};
    b.at[0] = x, b.at[1] = y, b.at[2] = z, b.half[0] = hx, b.half[1] = hy, b.half[2] = hz;
    b.what = ground::kStatic;
    b.entity = 1;
    return b;
}

void RowsShot() {
    const float eye[3] = {0, 1.6f, 0}, grip[3] = {0.12f, 1.45f, -0.3f}, forward[3] = {0, 0, -1}, muzzle[3] = {0.12f, 1.5f, -1.08f}, shoulder[3] = {0.18f, 1.4f, 0.05f};
    const float nowhere[3] = {NAN, NAN, NAN};
    const auto run = [&](const std::vector<Box>& w, const float* g, const float* m, const float* h, const float* s) { return solid::ShotStart(ShotOf(w, eye, g, m, forward, h, s)); };
    {
        const solid::ShotOut o = run({}, grip, muzzle, eye, shoulder);
        Report("S1", "clear", o.how == solid::Start::kClear && std::memcmp(o.start, muzzle, 12) == 0, "%s, the muzzle to the bit", solid::StartText(o.how));
    }
    {
        // A wall across the barrel, its face at z -0.8.
        const std::vector<Box> w = {BoxAt(0, 1.5f, -0.9f, 3, 3, 0.1f)};
        const solid::ShotOut o = run(w, grip, muzzle, eye, shoulder);
        Report("S2", "the barrel through a wall", o.how == solid::Start::kShort && std::fabs(o.start[2] + 0.77f) < 2e-4f && o.start[0] == muzzle[0] && o.start[1] == muzzle[1],
               "%s: at z %.3f (the face at -0.800), on the sights' line", solid::StartText(o.how), o.start[2]);
    }
    {
        // The arm through it: the face at z -0.2.
        const std::vector<Box> w = {BoxAt(0, 1.5f, -0.3f, 3, 3, 0.1f)};
        const solid::ShotOut o = run(w, grip, muzzle, eye, nowhere);
        Report("S3", "the arm through a wall", o.how == solid::Start::kBefore && o.start[2] > -0.2f && o.start[2] < -0.15f, "%s: at z %.3f (the face at -0.200)", solid::StartText(o.how), o.start[2]);
        const std::vector<Box> close = {BoxAt(0, 1.5f, -0.2f, 3, 3, 0.1f)};
        const solid::ShotOut c = run(close, grip, muzzle, eye, nowhere);
        Report("S4", "a wall 10 cm from the eye", c.how == solid::Start::kCamera && std::memcmp(c.start, eye, 12) == 0, "%s", solid::StartText(c.how));
    }
    {
        // A door's jamb between the soldier's eye and the muzzle; the player's head 30 cm out sees it.
        const std::vector<Box> w = {BoxAt(-0.45f, 1.5f, -0.5f, 0.5f, 3, 0.05f)};  // (its end at x 0.05)
        const float g[3] = {0.35f, 1.45f, -0.3f}, m[3] = {0.35f, 1.5f, -1.08f};
        const float m2[3] = {0.08f, 1.5f, -1.08f}, g2[3] = {0.12f, 1.45f, -0.3f};
        const float out[3] = {0.30f, 1.6f, 0.0f};
        const solid::ShotOut o = run(w, g2, m2, out, shoulder);
        Report("S5", "leaned out, he sees it", o.how == solid::Start::kSeen && std::memcmp(o.start, m2, 12) == 0, "%s", solid::StartText(o.how));
        const solid::ShotOut in = run(w, g2, m2, eye, shoulder);
        Report("S6", "not leaned out, the hand clear", in.how == solid::Start::kBlind && std::memcmp(in.start, m2, 12) == 0, "%s", solid::StartText(in.how));
        (void)g, (void)m;
    }
    {
        // Round a corner: the soldier behind a wall's end, his arm out past it.
        const std::vector<Box> w = {BoxAt(-1.0f, 1.5f, -0.25f, 1.1f, 3, 0.05f)};  // (its end at x 0.1, 20 to 30 cm ahead)
        const float g[3] = {0.40f, 1.45f, -0.35f}, m[3] = {-0.38f, 1.5f, -0.45f};
        const float way[3] = {-1, 0, -0.128f};
        float unit[3] = {way[0], way[1], way[2]};
        const float l = solid::Length(unit);
        for (float& c : unit)
            c /= l;
        const solid::ShotOut blocked = solid::ShotStart(ShotOf(w, eye, g, m, unit, eye, shoulder));
        Report("S7", "reached round a corner", blocked.how == solid::Start::kBlind && std::memcmp(blocked.start, m, 12) == 0, "%s", solid::StartText(blocked.how));
    }
    {
        solid::ShotIn q = ShotOf({BoxAt(0, 1.5f, -0.9f, 3, 3, 0.1f)}, eye, grip, muzzle, forward, eye, shoulder);
        for (solid::Ray& r : q.rays)
            r = solid::Ray{};
        const solid::ShotOut o = solid::ShotStart(q);
        const bool none = o.how == solid::Start::kAsToday && std::memcmp(o.start, muzzle, 12) == 0;
        solid::ShotIn p = ShotOf({BoxAt(0, 1.5f, -0.9f, 3, 3, 0.1f)}, eye, grip, muzzle, forward, eye, shoulder);
        p.rays[solid::kEyeGrip] = p.rays[solid::kEyeHead] = p.rays[solid::kHeadMuzzle] = solid::Ray{};
        Report("S8", "no answer, and the arm's own not back yet", none && solid::ShotStart(p).how == solid::Start::kShort, "none: as before; the barrel's in: back along it");
    }
    {
        // A hundred thousand made-up walls and poses: the start never beyond a face that bars every way there (from the eye, by the arm, by the player's head).
        std::mt19937 dice(11);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        int beyond = 0, counts[static_cast<int>(solid::Start::kStarts)] = {}, bad = 0;
        for (int n = 0; n < 100000; ++n) {
            std::vector<Box> w;
            for (int k = 0; k < 2; ++k) {
                Box b = BoxAt(u(dice) * 0.8f, 1.5f + u(dice) * 0.5f, -0.6f + u(dice) * 0.6f, 0.1f + std::fabs(u(dice)), 0.1f + std::fabs(u(dice)), 0.03f + 0.1f * std::fabs(u(dice)));
                b.yaw = u(dice) * 3.14f, b.pitch = u(dice) * 0.5f;
                w.push_back(b);
            }
            const float g[3] = {u(dice) * 0.4f, 1.45f + u(dice) * 0.2f, -0.3f + u(dice) * 0.2f};
            float f[3] = {u(dice) * 1.5f, u(dice) * 0.6f, -1.0f};
            const float l = solid::Length(f);
            for (float& c : f)
                c /= l;
            const float m[3] = {g[0] + f[0] * 0.78f, g[1] + f[1] * 0.78f, g[2] + f[2] * 0.78f};
            const float h[3] = {u(dice) * 0.3f, 1.6f + u(dice) * 0.1f, u(dice) * 0.2f};
            const solid::ShotIn q = ShotOf(w, eye, g, m, f, h, shoulder);
            const solid::ShotOut o = solid::ShotStart(q);
            ++counts[static_cast<int>(o.how)];
            bad += !solid::Fine(o.start, 3);
            // A way there: straight from the eye; or by the player's head seen by it; or by the arm (from the eye or the shoulder), along the barrel.
            const auto open = [&](const float* a, const float* b) {
                ground::SweepHit hit;
                const float d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
                return solid::Length(d) < 1e-4f || !(Cast(w, a, b, hit) && Dot(hit.normal, d) < 0.0f);
            };
            const bool way = open(eye, o.start) || (open(eye, h) && open(h, o.start)) || ((open(eye, g) || open(shoulder, g)) && open(g, o.start));
            beyond += !way;
        }
        Report("S9", "100,000 made-up walls", beyond == 0 && bad == 0, "%d beyond a face that bars every way; clear %d, seen %d, round a corner %d, back along the barrel %d, before the wall %d, at the eye %d", beyond,
               counts[1], counts[2], counts[3], counts[4], counts[5], counts[6]);
    }
    {
        // In the run of it: the muzzle in a wall and the gun held back: the start is on this side, drawn or let go of.
        Sim s = Standing(72.0f, 3);
        Box wall = s.WallAhead(0.05f, 0.0f, 3.0f, 3.0f);
        s.boxes = {wall};
        s.words.corners = true;
        s.grip[2] -= 0.12f;
        s.Run(0.6f);
        const auto startPast = [&]() {
            const solid::ShotOut o = solid::ShotStart(s.world.shot);
            float at[3];
            for (int i = 0; i < 3; ++i)
                at[i] = o.start[i] + static_cast<float>(s.world.room.origin[i]);
            return std::pair<float, solid::Start>(Past(wall, at), o.how);
        };
        const auto drawn = startPast();
        s.grip[2] -= 0.35f;
        s.Run(0.6f);
        const auto stays = startPast();  // (the wall hides the muzzle: held to 60 cm)
        const bool on = s.moved;
        s.words.gunHeld = solid::kGunMost;
        s.Run(0.6f);
        const auto deep = startPast();
        Report("S10", "in the run of it", s.world.shotHave && drawn.first < 0.0f && on && stays.first < 0.0f && deep.first < 0.0f && !s.moved,
               "the gun held back: %.1f cm before the face (%s); the gun let go 42 cm in: %.1f cm before it (%s)", -drawn.first * 100.0f, solid::StartText(drawn.second), -deep.first * 100.0f,
               solid::StartText(deep.second));
    }
    {
        solid::Settled b;
        float on = -1.0f, off = -1.0f;
        for (int n = 0; n < 72; ++n)
            if (solid::Settle(b, true, 1.0f / 72.0f) && on < 0.0f)
                on = (n + 1) / 72.0f;
        for (int n = 0; n < 72; ++n)
            if (!solid::Settle(b, false, 1.0f / 72.0f) && off < 0.0f)
                off = (n + 1) / 72.0f;
        Report("S11", "blind fire's scatter settles", on > 0.09f && on < 0.13f && off > 0.29f && off < 0.33f, "on after %.2f s, off after %.2f s", on, off);
    }
}

// ---- P: the hands ----
void RowsHands() {
    const auto ready = [](int side, float hz = 72.0f, int late = 2) {
        Sim s;
        s.hz = hz, s.late = late;
        s.gun = false;
        s.hands = s.words.hands = true;
        s.hand[side].free = true;
        s.words.handMost = s.words.handHeld = 0.10f;  // (these rows' own limit; P9 has the one with no line)
        s.palm[side][0] = side ? 0.2f : -0.2f, s.palm[side][1] = 1.3f, s.palm[side][2] = -0.25f;
        s.Run(1.0f);
        return s;
    };
    // The face across the way ahead, 45 cm on.
    const auto wallFor = [](Sim& s, float ahead) {
        Box b{};
        float at[3];
        const float room[3] = {0.0f, 1.3f, -ahead};
        s.ToWorld(room, at);
        b.yaw = s.bodyYawDrawn;
        b.half[0] = b.half[1] = 3.0f, b.half[2] = 0.1f;
        float axis[3][3];
        Axes(b, axis);
        for (int i = 0; i < 3; ++i)
            b.at[i] = at[i] - axis[2][i] * b.half[2];
        b.what = ground::kStatic, b.entity = 5;
        return b;
    };
    float mirror[2] = {};
    for (int side = 0; side < 2; ++side) {
        Sim s = ready(side);
        s.boxes = {wallFor(s, 0.45f)};
        // The fingertips' front reaches 0.108 ahead of the palm: 5 cm in.
        float worst = -1.0f;
        for (int n = 0; n < 144; ++n) {
            const float z = std::fmin(0.25f + 0.4f * n / 72.0f, 0.45f - 0.108f + 0.05f);
            s.palmVelocity[side][2] = z < 0.391f ? -0.4f : 0.0f;
            s.palm[side][2] = -z;
            s.Frame();
            float drawn[3], room[3] = {s.palm[side][0], s.palm[side][1], s.palm[side][2] + s.handMove[side][2]};
            s.ToWorld(room, drawn);
            worst = std::fmax(worst, Past(s.boxes[0], drawn) + 0.108f);
        }
        mirror[side] = s.handMove[side][2];
        const bool held = s.handMoved[side];
        // Slid along it with the hand: 0.5 m/s to the side.
        float slip = 0.0f;
        const float home = s.palm[side][0];
        for (int n = 0; n < 72; ++n) {
            s.palmVelocity[side][0] = 0.3f;
            s.palm[side][0] = home + 0.3f * n / 72.0f;
            s.Frame();
            slip = std::fmax(slip, std::fmax(std::fabs(s.handMove[side][0]), std::fabs(s.handMove[side][1])));
        }
        const bool sliding = s.handMoved[side];
        // 11 cm in: let go, and not again till it's been out.
        s.palmVelocity[side][0] = 0.0f;
        s.palm[side][2] = -(0.45f - 0.108f + 0.12f);
        s.Frame();
        const bool free = !s.handMoved[side];
        s.Run(0.3f);
        s.palm[side][2] = -(0.45f - 0.108f + 0.05f);
        s.Run(0.3f);
        const bool still = !s.handMoved[side];
        s.palm[side][2] = -0.25f;
        s.Frame();
        const bool bit = !s.handMoved[side] && s.handMove[side][2] == 0.0f;
        s.Run(0.2f);
        s.palm[side][2] = -(0.45f - 0.108f + 0.03f);
        s.Run(0.2f);
        Report("P1", side ? "the right hand on a wall" : "the left hand on a wall", held && worst < 0.003f && sliding && slip < 0.001f && free && still && bit && s.handMoved[side] && s.finite,
               "its fingers %.1f mm past the face at the most (3); slid along it, held back sideways %.2f mm; 12 cm in, free that frame %s, still at 5 cm %s; out, as real %s; in again, held %s",
               worst * 1000.0f, slip * 1000.0f, free ? "yes" : "NO", still ? "yes" : "NO", bit ? "to the bit" : "NO", s.handMoved[side] ? "yes" : "NO");
    }
    Report("P2", "the right as the left", std::fabs(mirror[0] - mirror[1]) < 0.002f, "%.1f and %.1f mm", mirror[0] * 1000.0f, mirror[1] * 1000.0f);
    {
        Sim s = ready(0);
        s.boxes = {wallFor(s, 0.40f)};
        s.palm[0][2] = -0.33f;
        s.Run(0.4f);
        const bool held = s.handMoved[0];
        s.hand[0].free = false;
        s.Frame();
        Report("P3", "a hand that takes hold of something", held && !s.handMoved[0], "free of it the same frame %s", s.handMoved[0] ? "NO" : "yes");
    }
    {
        // A top under a hand pressed 5 cm into it, moved along it, pressed 12 cm in, and taken out (not the floor he's on: RowsFloor).
        Sim s = ready(0);
        s.words.floor = false;
        Box floor{};
        const float room[3] = {0, 1.0f, -0.3f};
        s.ToWorld(room, floor.at);
        floor.at[1] -= 0.5f;
        floor.half[0] = floor.half[2] = 3.0f, floor.half[1] = 0.5f;
        floor.what = ground::kTerrain, floor.entity = 6;
        s.boxes = {floor};
        s.palm[0][1] = 1.10f;
        s.Run(0.3f);
        const bool before = s.handMoved[0];
        float worst = 0.0f, slip = 0.0f;
        for (int n = 0; n < 144; ++n) {
            s.palm[0][1] = 1.10f - std::fmin(0.3f * n / 72.0f, 0.15f);  // its underside to 6.5 cm in
            s.palm[0][0] = -0.18f + (n > 72 ? 0.2f * (n - 72) / 72.0f : 0.0f);
            s.palmVelocity[0][1] = n < 36 ? -0.3f : 0.0f;
            s.Frame();
            worst = std::fmax(worst, 1.0f - (s.palm[0][1] - 0.015f + s.handMove[0][1]));  // (the head is level: its up the room's)
            slip = std::fmax(slip, std::fabs(s.handMove[0][0]) + std::fabs(s.handMove[0][2]));
        }
        const bool lies = s.handMoved[0];
        s.palmVelocity[0][1] = 0.0f;
        s.palm[0][1] = 0.85f;
        s.Run(0.1f);
        const bool deeper = s.handMoved[0];  // (16 cm in: twice the 10 it begins with, once on it)
        s.palm[0][1] = 0.78f;
        s.Run(0.06f);
        const bool free = !s.handMoved[0];
        s.palm[0][1] = 0.95f;
        s.Run(0.3f);
        const bool still = !s.handMoved[0];
        s.palm[0][1] = 1.10f;
        s.Run(0.2f);
        s.palm[0][1] = 0.97f;
        s.Run(0.3f);
        Report("P4", "a hand laid on a top", !before && lies && worst < 0.003f && slip < 0.001f && deeper && free && still && s.handMoved[0],
               "its underside %.1f mm in at the most (3), held back sideways %.2f mm; 16 cm in, still on it %s; 23, free %s, still at 6 cm %s; out and in again, lies %s", worst * 1000.0f, slip * 1000.0f, deeper ? "yes" : "NO", free ? "yes" : "NO",
               still ? "yes" : "NO", s.handMoved[0] ? "yes" : "NO");
    }
    {
        // A desk 5 cm thick: a hand beside it lower than its top; one under it, and brought up from there into it.
        Sim s = ready(0);
        Box desk{};
        const float room[3] = {0, 1.0f, -0.45f};
        s.ToWorld(room, desk.at);
        desk.at[1] -= 0.025f;
        desk.half[0] = 0.6f, desk.half[1] = 0.025f, desk.half[2] = 0.25f;  // (its near edge at z -0.20)
        desk.entity = 21;
        s.boxes = {desk};
        int beside = 0, under = 0;
        s.palm[0][1] = 0.90f, s.palm[0][2] = 0.05f;
        for (int n = 0; n < 72; ++n)
            s.Frame(), beside += s.handMoved[0];
        s.palm[0][1] = 0.70f, s.palm[0][2] = -0.35f;
        s.Run(0.3f);
        float jump = 0.0f;
        for (int n = 0; n < 144; ++n) {
            s.palm[0][1] = 0.70f + std::fmin(0.25f * n / 72.0f, 0.24f);
            s.Frame();
            under += s.handMoved[0] && s.handMove[0][1] > 0.0f;
            jump = std::fmax(jump, s.handMove[0][1]);
        }
        Report("P6", "a hand beside a desk and under it", beside == 0 && under == 0, "beside it, lower than its top: %d frames moved; under it and up to it: %d frames thrown up onto it (%.1f cm)", beside, under, jump * 100.0f);
    }
    {
        // A soldier (a box as wide as he is): a hand and the gun at his chest; as he walks; the word off; the player's own; a body.
        bool byWhom = true;
        const auto at = [&](ground::What what, uint32_t entity, int word, float speed, uint32_t self, float& deep) {
            Sim s = ready(0);
            s.words.gun = true;
            s.words.soldiers = word;
            s.self = self;
            Box he = wallFor(s, 0.40f);
            he.what = what, he.entity = entity;
            he.half[0] = 0.25f, he.half[1] = 0.9f;
            he.velocity[2] = speed;
            he.at[2] -= speed;
            s.boxes = {he};
            s.palm[0][2] = -0.33f;
            s.grip[2] = 0.40f;
            int held = 0;
            deep = -1.0f;
            for (int n = 0; n < 144; ++n) {
                s.Frame();
                held += s.handMoved[0];
                byWhom = byWhom && (!s.handMoved[0] || solid::AtSoldiers(s.world.handBy[0]) == (what != ground::kStatic));  // (solidrun.cpp keeps this push of a hand that slides, and no other)
                if (n > 36 && s.handMoved[0])
                    deep = std::fmax(deep, 0.108f + 0.33f - 0.40f - s.handMove[0][2]);
            }
            return held;
        };
        float deep = 0.0f, none = 0.0f;
        const int stands = at(ground::kCharacter, 7, 1, 0.0f, 500, deep), walks = at(ground::kCharacter, 7, 1, 1.4f, 500, none), off = at(ground::kCharacter, 7, 0, 0.0f, 500, none);
        const int own = at(ground::kCharacter, 500, 1, 0.0f, 500, none), unknown = at(ground::kCharacter, 7, 1, 0.0f, 0, none);
        const int body = at(ground::kBody, 9, 1, 0.0f, 500, none), bodies = at(ground::kBody, 9, 2, 0.0f, 500, none), wall = at(ground::kStatic, 9, 1, 0.0f, 500, none);
        Report("P7", "a hand at a soldier", stands > 130 && deep < 0.003f && walks == 0 && off == 0 && own == 0 && unknown == 0 && body == 0 && bodies > 130 && wall > 130 && byWhom,
               "one who stands: held %d frames of 144, its fingers %.1f mm in at the most; who walks at it %d; the word off %d; the player's own %d; his own not known %d; a body %d, with \"solidsoldiers 2\" %d", stands,
               deep * 1000.0f, walks, off, own, unknown, body, bodies);
    }
    {
        // A hand with something in it at a wall: as a free one, but its share by how near the gun and the other hand are; a soldier never stops the knife.
        const auto at = [&](float share, bool soldiers, ground::What what, float& back) {
            Sim s = ready(0);
            s.self = 500;
            Box wall = wallFor(s, 0.40f);
            wall.what = what, wall.entity = 7;
            if (what == ground::kCharacter)
                wall.half[0] = 0.25f, wall.half[1] = 0.9f;
            s.boxes = {wall};
            s.palm[0][2] = -0.33f;
            s.hand[0].share = share;
            s.hand[0].soldiers = soldiers;
            s.Run(0.6f);
            back = s.handMove[0][2];
            return s.handMoved[0];
        };
        float whole = 0.0f, half = 0.0f, none = 0.0f, man = 0.0f, stab = 0.0f, step = 0.0f, was = 0.0f;
        const bool all = at(1.0f, true, ground::kStatic, whole), some = at(0.5f, true, ground::kStatic, half), no = at(0.0f, true, ground::kStatic, none);
        const bool him = at(1.0f, true, ground::kCharacter, man), knife = at(1.0f, false, ground::kCharacter, stab);
        for (int k = 0; k <= 60; ++k) {  // (brought to the gun a centimetre at a time)
            const float now = solid::HoldShare(0.60f - 0.01f * static_cast<float>(k), 1.0f);
            step = std::fmax(step, k ? std::fabs(now - was) : 0.0f);
            was = now;
        }
        const bool shares = solid::HoldShare(FLT_MAX, FLT_MAX) == 1.0f && solid::HoldShare(solid::kNearHand, FLT_MAX) == 0.0f && solid::HoldShare(1.0f, solid::kNearHand) == 0.0f && was == 0.0f &&
                            !(solid::HoldShare(NAN, 1.0f) > 0.0f);
        Report("P8", "a hand with something in it", all && some && !no && whole > 0.02f && std::fabs(half - whole * 0.5f) < 0.002f && him && !knife && shares && step * solid::kHandMost < 0.040f,
               "%.1f cm back at a wall, %.1f with half its share, none at the gun or the other hand (at most %.1f mm for a centimetre nearer); a soldier stops it, not the knife (%.1f and %.1f cm)", whole * 100.0f,
               half * 100.0f, step * solid::kHandMost * 1000.0f, man * 100.0f, stab * 100.0f);
    }
    {
        // With no line: a hand pushed at a wall stays on it to 50 cm (it popped into a van's side at 10: the game, 2026-12-22), and never comes up through a desk.
        Sim s = ready(0);
        s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
        s.boxes = {wallFor(s, 0.40f)};
        int off = 0, freeAt = -1;
        float worst = -1.0f;
        for (int n = 0; n < 144; ++n) {
            const float z = 0.25f + 0.4f * n / 72.0f, in = z + 0.108f - 0.40f;
            s.palmVelocity[0][2] = -0.4f;
            s.palm[0][2] = -z;
            s.Frame();
            if (in > 0.02f) {
                off += !s.handMoved[0];
                worst = std::fmax(worst, in - s.handMove[0][2]);
            } else if (freeAt < 0 && in > 0.49f && !s.handMoved[0]) {
                freeAt = static_cast<int>(in * 1000.0f);
            }
        }
        const auto desk = [&](float under) {
            Sim d = ready(0);
            d.words.handMost = solid::kHandMost, d.words.handHeld = solid::kHandHeld, d.words.floor = false;
            Box top{};
            const float room[3] = {-0.2f, 1.0f, -0.60f};
            d.ToWorld(room, top.at);
            top.yaw = d.bodyYawDrawn;
            top.half[0] = 0.8f, top.half[1] = 0.015f, top.half[2] = 0.35f;
            top.what = ground::kStatic, top.entity = 8;
            d.boxes = {top};
            d.palm[0][1] = 1.0f - under;
            float most = 0.0f;
            for (int n = 0; n < 108; ++n) {
                d.palm[0][2] = -0.10f - 0.4f * std::fmin(n / 72.0f, 1.0f);
                d.palmVelocity[0][2] = n < 72 ? -0.4f : 0.0f;
                d.Frame();
                most = std::fmax(most, d.handMove[0][1]);
            }
            return most;
        };
        const float low = desk(0.15f), lower = desk(0.22f);
        Report("P9", "a hand pushed on at a wall, one under a desk", off == 0 && worst < 0.004f && freeAt < 0 && low < 0.02f && lower < 0.02f && s.finite,
               "2 to 76 cm in: free in %d frames (0), %.1f mm past the face at the most; let go at %d mm (never: -1); 15 and 22 cm under a desk's top, lifted %.1f and %.1f cm (0)", off, worst * 1000.0f, freeAt,
               low * 100.0f, lower * 100.0f);
    }
    {
        // Down through a desk's top from above, half a metre: on it the whole way, and for as long as it's left there; up again, free.
        Sim s = ready(0);
        s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld, s.words.floor = false;
        Box top{};
        const float room[3] = {-0.2f, 1.0f - 0.015f, -0.50f};
        s.ToWorld(room, top.at);
        top.yaw = s.bodyYawDrawn;
        top.half[0] = 0.8f, top.half[1] = 0.015f, top.half[2] = 0.38f;
        top.what = ground::kStatic, top.entity = 8;
        s.boxes = {top};
        s.palm[0][2] = -0.45f;
        s.Run(0.5f);
        float worst = -1.0f;
        for (int n = 0; n < 360; ++n) {
            const float down = std::fmin(0.6f * n / 72.0f, 0.80f);
            s.palm[0][1] = 1.3f - down, s.palmVelocity[0][1] = down < 0.80f ? -0.6f : 0.0f;
            s.Frame();
            if (down > 0.32f)
                worst = std::fmax(worst, s.HandDeepest(0, top));
        }
        const bool stays = s.handMoved[0];
        s.palm[0][1] = 1.3f, s.palmVelocity[0][1] = 0.0f;
        s.Run(0.2f);
        Report("P14", "a hand pushed down through a desk's top", worst < 0.004f && stays && !s.handMoved[0] && s.finite, "to 50 cm under it and 3 s there: %.1f mm in at the most; taken up again, free %s", worst * 1000.0f, s.handMoved[0] ? "NO" : "yes");
    }
    {
        // In a wall while he walks along it for 3 s (nothing holds then), and stands: held again, whenever it went in.
        Sim s = ready(0);
        s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
        Box wall = wallFor(s, 0.40f);
        wall.half[0] = 8.0f;
        s.boxes = {wall};
        s.palm[0][2] = -0.75f;
        s.palm[0][2] = -0.25f;
        s.Run(0.3f);
        for (int n = 0; n < 36; ++n)
            s.palm[0][2] = -0.25f - 0.5f * n / 36.0f, s.Frame();
        s.Run(0.3f);
        const bool first = s.handMoved[0];
        s.walk[0] = 1.2f;
        s.Run(3.0f);
        const bool walking = s.handMoved[0];
        s.walk[0] = 0.0f;
        s.Run(0.6f);
        const float in_ = -s.palm[0][2] + 0.108f - 0.40f - s.handMove[0][2];
        Report("P15", "in a wall he walks along, then stands", first && !walking && s.handMoved[0] && in_ < 0.004f, "held %s, walking free %s, standing held again %s, %.1f mm past the face", first ? "yes" : "NO", walking ? "NO" : "yes",
               s.handMoved[0] ? "yes" : "NO", in_ * 1000.0f);
    }
    {
        // Faster than the rays' answers, and by feet: a punch 0.35 m into a wall at 3, 5 and 7 m/s is on its face again within a few pictures; a wall walked up to with the hand
        // out holds it once he stands. A hand put round a pillar's side to 20 cm behind its front isn't thrown before it.
        const auto open = [&](int late) {
            Sim s = ready(0, 72.0f, late);
            s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
            return s;
        };
        int punches = 0, slowest = 0;
        float in = 0.0f;
        for (float speed : {3.0f, 5.0f, 7.0f})
            for (int late : {1, 2, 4}) {
                Sim s = open(late);
                s.boxes = {wallFor(s, 0.50f)};
                int out = 0;
                bool finite = true;
                for (int n = 0; n < 108; ++n) {
                    const float z = std::fmin(0.25f + speed * n / 72.0f, 0.50f - 0.108f + 0.35f), deep = z + 0.108f - 0.50f;
                    s.palmVelocity[0][2] = z < 0.741f ? -speed : 0.0f;
                    s.palm[0][2] = -z;
                    s.Frame();
                    finite = finite && s.finite;
                    out = deep > 0.02f && deep - s.handMove[0][2] > 0.01f ? n + 1 : out;  // (the last picture with the glove in it)
                    in = n == 107 ? std::fmax(in, deep - s.handMove[0][2]) : in;
                }
                const int first = static_cast<int>((0.50f - 0.108f - 0.25f) / speed * 72.0f);
                slowest = out - first > slowest ? out - first : slowest;
                punches += s.handMoved[0] && finite;
            }
        const auto pillar = [&](bool round_) {
            Sim s = open(2);
            Box b = wallFor(s, 0.45f);
            b.half[0] = 0.12f, b.half[1] = 1.5f, b.half[2] = 0.05f;
            float at[3];
            const float room[3] = {-0.2f, 1.3f, -0.50f};
            s.ToWorld(room, at);
            for (int i = 0; i < 3; ++i)
                b.at[i] = at[i];
            s.boxes = {b};
            float most = 0.0f;
            for (int n = 0; n < 144; ++n) {
                // (Beside it, on past its front, then in behind it; or straight at it.)
                const float t = n / 72.0f;
                s.palm[0][0] = !round_ ? -0.2f : t < 0.4f ? -0.2f - 0.30f * t / 0.4f : t < 0.8f ? -0.50f : std::fmin(-0.50f + 0.30f * (t - 0.8f) / 0.4f, -0.2f);
                s.palm[0][2] = !round_ ? -std::fmin(0.25f + 0.5f * t, 0.55f) : t < 0.4f ? -0.25f : t < 0.8f ? -0.25f - 0.45f * (t - 0.4f) / 0.4f : -0.70f;
                s.Frame();
                most = std::fmax(most, n > 86 ? std::fabs(s.handMove[0][2]) : 0.0f);
            }
            return most;
        };
        const float behind = pillar(true), before = pillar(false);
        Report("P10", "a punch, and a hand behind a pillar", punches == 9 && in < 0.004f && slowest <= 14 && behind < 0.02f && before > 0.10f,
               "0.35 m into a wall at 3 to 7 m/s, answers 1 to 4 pictures late: on its face in %d of 9, %d pictures after it met it at the latest, %.1f mm in then; brought round a pillar's side: moved %.1f cm (0); straight at it %.1f",
               punches, slowest, in * 1000.0f, behind * 100.0f, before * 100.0f);
    }
    {
        // Through a door, a hand held out to the side so it goes through its frame (the owner, 2026-12-22: "my hand kind of like being stuck behind a wall while I'm moving forward
        // ... let's not make that happen for this game either"): while he walks it's drawn where it is, every picture; wherever he stops, never on the wall's far side from him.
        int walked = 0, stuck = 0, stops = 0, held = 0, far_ = 0, again = 0;
        for (int side = 0; side < 2; ++side)
            for (float reach : {0.35f, 0.50f})
                for (int stop = 0; stop < 14; ++stop) {
                    Sim s = ready(side);
                    s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
                    const float out = side ? 1.0f : -1.0f;
                    s.palm[side][0] = out * 0.62f, s.palm[side][2] = -reach + 0.1f;
                    for (float x : {-1.45f, 1.45f}) {  // (the opening 0.9 m, the wall 14 cm thick, 1.2 m on)
                        Box b = wallFor(s, 1.2f);
                        const float room[3] = {x, 1.3f, -1.27f};
                        float at[3];
                        s.ToWorld(room, at);
                        b.half[0] = 1.0f, b.half[1] = 1.5f, b.half[2] = 0.07f, b.entity = x > 0.0f ? 71 : 70;
                        for (int i = 0; i < 3; ++i)
                            b.at[i] = at[i];
                        s.boxes.push_back(b);
                    }
                    s.Run(0.3f);
                    const double from[3] = {s.body[0], s.body[1], s.body[2]};
                    const auto gone = [&] { return static_cast<float>(std::hypot(s.body[0] - from[0], s.body[2] - from[2])); };
                    for (int i = 0; i < 3; ++i)
                        s.walk[i] = s.forward[i] * 1.4f;
                    for (int n = 0; gone() < 0.5f + 0.1f * stop; ++n) {
                        s.Frame();
                        walked += n >= 6, stuck += n >= 6 && s.handMoved[side];
                    }
                    s.walk[0] = s.walk[1] = s.walk[2] = 0.0f;
                    s.Run(0.8f);
                    ++stops, held += s.handMoved[side];
                    // Which side of the wall's middle: his shoulder's, or beyond it with his real hand on his own side.
                    const float wall = 1.27f - gone(), real = -s.palm[side][2] - wall, drawn = -s.palm[side][2] - s.handMove[side][2] - wall, me = -wall;
                    far_ += s.handMoved[side] && (drawn > 0.0f) != (me > 0.0f) && (real > 0.0f) == (me > 0.0f);
                    for (int i = 0; i < 3; ++i)
                        s.walk[i] = s.forward[i] * 1.4f;
                    s.Run(7.0f / 72.0f);
                    again += s.handMoved[side];
                }
        Report("P11", "through a door with a hand in its frame", walked > 2000 && stuck == 0 && far_ == 0 && again == 0 && held > 0 && held < stops,
               "held back in %d of %d pictures of walking (0); %d stops before, in and past it: the wall has the hand at %d, on its far side from him at %d (0); walking on, held still at %d (0)", stuck, walked, stops, held, far_,
               again);
    }
    {
        // A wall beside the arm at full stretch: pushed away from the shoulder, never past its length.
        solid::World w;
        solid::Switches on;
        on.hands = true;
        solid::FrameIn in;
        const float home[3] = {0, 0, 0};
        PoseOf(0, 0, home, in.headPose);
        PoseOf(0, 0, home, in.fromHead);
        const float origin[3] = {};
        in.seenFrom = in.headPose, in.seenOrigin = origin, in.dt = 1.0f / 72.0f;
        solid::HandIn h;
        h.free = h.haveShoulder = true;
        h.spheres = 1, h.radius[0] = 0.015f;
        const float shoulder[3] = {0, 0, 0}, palm[3] = {-0.05f, 0, -0.55f}, wrist[3] = {-0.05f, 0, -0.545f};
        std::memcpy(h.shoulder, shoulder, 12), std::memcpy(h.palm, palm, 12), std::memcpy(h.wrist, wrist, 12), std::memcpy(h.centre[0], palm, 12);
        const std::vector<Box> side = {BoxAt(-1.04f, 0, -0.5f, 1.0f, 1, 0.1f)};  // its end at x -0.04, across the reach at z -0.4
        ground::FanAnswer answer;
        bool have = false;
        float most = 0.0f, move[3], gun[3];
        for (int n = 0; n < 60; ++n) {
            in.now = 1000 + n * 14;
            answer.at = in.now;
            solid::StepGun(w, on, in, have ? &answer : nullptr, gun);
            if (solid::StepHand(w, on, in, 0, h, move)) {
                const float at[3] = {wrist[0] + move[0], wrist[1] + move[1], wrist[2] + move[2]};
                most = std::fmax(most, solid::Length(at));
            }
            answer = ground::FanAnswer{};
            answer.n = w.asks;
            for (int i = 0; i < w.asks; ++i)
                answer.asked[i] = w.ask[i], Cast(side, w.ask[i].from, w.ask[i].to, answer.hit[i]);
            have = w.asks > 0;
        }
        Report("P5", "no arm pulled long", most <= solid::kArmMost + 1e-4f, "the wrist 0.547 m out: %.3f m at the most by a push (0.55)", most);
    }
}

// ---- R: resting on cover ----
void RowsRest() {
    Sim s = Standing(72.0f, 2);
    s.haveUnder = true;
    s.words.gunHeld = solid::kGunMost;  // (the tops alone here: off one, the low wall's own front would have the gun, G8)
    // A low wall under the handguard, its top 3 cm over where the underside will be.
    Box wall{};
    float under[3];
    const float at[3] = {s.grip[0], s.grip[1] + s.under[1], s.grip[2] - s.under[2]};
    s.ToWorld(at, under);
    wall.half[0] = 2.0f, wall.half[1] = 0.5f, wall.half[2] = 0.12f;
    wall.at[0] = under[0], wall.at[1] = under[1] - 0.05f - 0.5f, wall.at[2] = under[2];
    wall.what = ground::kStatic, wall.entity = 9;
    s.boxes = {wall};
    s.Run(0.5f);
    const bool before = s.moved;
    const float home = s.grip[1];
    float worst = -1.0f;
    for (int n = 0; n < 144; ++n) {
        s.grip[1] = home - std::fmin(0.2f * n / 72.0f, 0.08f);  // 3 cm in
        s.Frame();
        worst = std::fmax(worst, (0.05f - (home - s.grip[1])) * -1.0f - s.move[1]);
    }
    const bool rests = s.moved && std::fabs(s.move[1] - 0.03f) < 0.002f && std::fabs(s.move[0]) < 1e-4f && std::fabs(s.move[2]) < 1e-4f;
    const float lifted = s.move[1];
    s.grip[1] = home - 0.22f;  // 17: once on it, twice the 10 it begins with
    s.Run(0.1f);
    const bool deeper = s.moved;
    s.grip[1] = home - 0.27f;
    s.Frame();
    s.Frame();
    s.Frame();
    s.Frame();
    const bool free = !s.moved;
    s.grip[1] = home;
    s.Run(0.3f);
    s.grip[1] = home - 0.08f;
    s.Run(0.5f);
    const bool again = s.moved;
    s.words.restMost = 0.0f;
    s.Run(0.2f);
    Report("R1", "the gun on cover", !before && rests && worst < 0.004f && deeper && free && again && !s.moved,
           "5 cm over it nothing %s; 3 cm in, lifted %.1f cm straight up, %.1f mm late on the way; 17 cm in, still on it %s; 22 cm in, let go %s; out and in, resting %s; the rest off, not %s", !before ? "yes" : "NO", lifted * 100.0f,
           worst * 1000.0f, deeper ? "yes" : "NO", free ? "yes" : "NO", again ? "yes" : "NO", !s.moved ? "yes" : "NO");
    {
        Sim g = Standing(72.0f, 2);
        g.haveUnder = g.parts = true;
        g.words.floor = false;  // (as any other top: RowsFloor has it as his floor)
        Box ground_{};
        ground_.half[0] = ground_.half[2] = 5.0f, ground_.half[1] = 0.5f;
        ground_.at[0] = static_cast<float>(g.bodyDrawn[0]), ground_.at[1] = static_cast<float>(g.bodyDrawn[1]) - 0.5f + 0.05f, ground_.at[2] = static_cast<float>(g.bodyDrawn[2]);
        ground_.what = ground::kTerrain, ground_.entity = 10;
        g.boxes = {ground_};
        g.grip[1] = 0.40f;
        g.Run(0.3f);
        const bool over = g.moved;
        float in = -1.0f, most = 0.0f;
        for (int n = 0; n < 216; ++n) {
            g.grip[1] = 0.40f - std::fmin(0.25f * n / 72.0f, 0.24f);  // (its magazine's bottom 17 cm under the grip, the ground at 5 cm: to 6 cm in)
            g.Frame();
            in = std::fmax(in, g.Deepest(ground_));
            most = std::fmax(most, g.move[1]);
        }
        Report("R2", "the ground as any other top, the gun let down onto it", !over && g.moved && in < 0.003f && std::fabs(g.move[1] - 0.06f) < 0.003f, "its magazine lies on it: %.1f mm in at the most (3), lifted %.1f cm", in * 1000.0f,
               most * 100.0f);
    }
    {
        // The gun held any way over a desk, its deepest part 1 to 9 cm in: nothing of it in the top, and lifted no more than that takes.
        std::mt19937 dice(5);
        std::uniform_real_distribution<float> roll(-1.0f, 1.0f);
        float worst = -1.0f, tooMuch = 0.0f;
        int held = 0, tries = 0;
        for (int n = 0; n < 300; ++n) {
            Sim g = Standing(72.0f, 1 + n % 3);
            g.haveUnder = g.parts = true;
            g.words.floor = false;  // (it reaches under his eye)
            g.noise = 0.0f;
            Box desk{};
            const float room[3] = {0, 1.0f, -0.5f};
            g.ToWorld(room, desk.at);
            desk.half[0] = desk.half[2] = 1.5f, desk.half[1] = 0.05f;
            desk.at[1] -= 0.05f;
            desk.entity = 22;
            g.boxes = {desk};
            g.way[0] = 0.5f * roll(dice), g.way[1] = 0.25f * roll(dice), g.way[2] = -1.0f;
            g.grip[1] = 1.6f;
            g.Run(0.2f);
            const float deep = g.Deepest(desk), wanted = 0.01f + 0.04f * (1.0f + roll(dice));  // (deep: from over it, negative)
            const float from = g.grip[1], to = from + deep - wanted;
            for (int k = 0; k <= 60; ++k)
                g.grip[1] = from + (to - from) * k / 60.0f, g.Frame();
            g.Run(0.3f);
            ++tries;
            held += g.moved;
            if (!g.moved)
                continue;
            worst = std::fmax(worst, g.Deepest(desk));
            tooMuch = std::fmax(tooMuch, -g.Deepest(desk));
        }
        Report("R3", "the gun held any way on a desk", held >= tries * 9 / 10 && worst < 0.002f && tooMuch < 0.02f, "%d of %d held; its deepest part %.1f mm in at the most (2), %.1f mm over it at the most", held, tries,
               worst * 1000.0f, tooMuch * 1000.0f);
    }
    {
        // An eye along its sights: no more than 6 cm.
        Sim g = Standing(72.0f, 2);
        g.words.gunHeld = solid::kGunMost;  // (the tops alone)
        g.haveUnder = true;
        g.boxes = {wall};
        g.roomToEyes = 0.05f;
        g.Run(0.3f);
        g.grip[1] = home - 0.10f;  // 5 cm in
        g.Run(0.4f);
        const bool five = g.moved;
        g.grip[1] = home - 0.13f;  // 8
        g.Run(0.1f);
        Report("R4", "aimed, on cover", five && !g.moved, "5 cm in, resting %s; 8 cm in, let go %s (the sights would leave the eye)", five ? "yes" : "NO", !g.moved ? "yes" : "NO");
    }
    {
        // The muzzle down at the floor, steep and flat: out of it, and the two pushes never both for the same few centimetres.
        float in = -1.0f, most = 0.0f;
        bool held = true;
        for (const float down : {0.3f, 1.0f, 3.0f}) {
            Sim g = Standing(72.0f, 2);
            g.haveUnder = g.parts = true;
            g.noise = 0.0f;
            Box floor{};
            floor.half[0] = floor.half[2] = 5.0f, floor.half[1] = 0.5f;
            for (int i = 0; i < 3; ++i)
                floor.at[i] = static_cast<float>(g.bodyDrawn[i]);
            floor.at[1] -= 0.5f;
            floor.what = ground::kTerrain, floor.entity = 23;
            g.boxes = {floor};
            g.way[1] = -down;
            g.grip[1] = 1.0f;
            g.Run(0.3f);
            const float to = g.grip[1] + g.Deepest(floor) - 0.05f, from = g.grip[1];
            for (int k = 0; k <= 100; ++k) {
                g.grip[1] = from + (to - from) * k / 100.0f;
                g.Frame();
                in = std::fmax(in, g.Deepest(floor));
            }
            g.Run(0.3f);
            held = held && g.world.lift[0] > 0.0f;
            in = std::fmax(in, g.Deepest(floor));
            most = std::fmax(most, -g.Deepest(floor));
        }
        Report("R5", "the muzzle let down into the floor", held && in < 0.003f && most < 0.010f, "%.1f mm in at the most (3), %.1f mm over it at the most when 5 cm in", in * 1000.0f, most * 1000.0f);
    }
    {
        // Beside a desk, lower than its top; and up from under it.
        Sim g = Standing(72.0f, 2);
        g.haveUnder = g.parts = true;
        Box desk{};
        const float room[3] = {0.12f + 0.55f, 1.0f, -0.6f};
        g.ToWorld(room, desk.at);
        desk.at[1] -= 0.02f;
        desk.half[0] = 0.5f, desk.half[1] = 0.02f, desk.half[2] = 1.0f;  // (its edge 5 cm beside the gun)
        desk.entity = 24;
        g.boxes = {desk};
        g.grip[1] = 1.05f;
        int beside = 0, up = 0;
        for (int n = 0; n < 72; ++n)
            g.Frame(), beside += g.moved;
        g.boxes[0].at[0] -= 0.5f;  // (now over it)
        g.grip[1] = 0.6f;
        g.Run(0.4f);
        for (int n = 0; n < 216; ++n) {
            g.grip[1] = 0.6f + std::fmin(0.2f * n / 72.0f, 0.5f);
            g.Frame();
            up += g.moved && g.move[1] > 0.0f;
        }
        Report("R6", "beside a desk, and up from under it", beside == 0 && up == 0, "beside it: %d frames moved; from under it: %d frames thrown up onto it", beside, up);
    }
}

// ---- D: the shot's way ----
void RowsWay() {
    float worst = 0.0f;
    for (const float off : {31.0f, 60.0f, 90.0f, 150.0f})
        for (const float yaw : {0.0f, 1.0f, -2.5f})
            for (const float pitch : {0.0f, 0.4f, -0.7f})
                for (const float up : {0.0f, 20.0f, -30.0f}) {
                    // The gun's line: off to the left of the aim and up.
                    const float gy = yaw + off * kDeg, gp = up * kDeg;
                    const float line[3] = {-std::sin(gy) * std::cos(gp), std::sin(gp), std::cos(gy) * std::cos(gp)};
                    float way[3];
                    if (!solid::WayOf(line, yaw, pitch, nullptr, way)) {
                        worst = 999.0f;
                        continue;
                    }
                    // Flown by the game: the way in the eye's axes back into the world.
                    const float cp = std::cos(pitch), f[3] = {-std::sin(yaw) * cp, std::sin(pitch), std::cos(yaw) * cp};
                    float left[3] = {f[2], 0, -f[0]};
                    const float n = solid::Length(left);
                    for (float& l : left)
                        l /= n;
                    const float u[3] = {f[1] * left[2] - f[2] * left[1], f[2] * left[0] - f[0] * left[2], f[0] * left[1] - f[1] * left[0]};
                    float flown[3];
                    for (int i = 0; i < 3; ++i)
                        flown[i] = left[i] * way[0] + u[i] * way[1] + f[i] * way[2];
                    float cross[3] = {flown[1] * line[2] - flown[2] * line[1], flown[2] * line[0] - flown[0] * line[2], flown[0] * line[1] - flown[1] * line[0]};
                    worst = std::fmax(worst, std::atan2(solid::Length(cross), Dot(flown, line)) / kDeg);
                    // And as the AT4's own sums have it, less its lift.
                    float rocket[3];
                    if (at4shot::DirectionAlong(line, yaw, pitch, nullptr, rocket)) {
                        for (int i = 0; i < 3; ++i)
                            worst = std::fmax(worst, std::fabs(rocket[i] - way[i]) > 0.0101f ? 999.0f : 0.0f);
                    }
                }
    const float along[3] = {-std::sin(0.3f) * std::cos(0.1f), std::sin(0.1f), std::cos(0.3f) * std::cos(0.1f)};
    float exact[3];
    const bool ok = solid::WayOf(along, 0.3f, 0.1f, nullptr, exact);
    Report("D1", "back onto the gun's line", worst < 0.01f && ok && solid::Straight(exact), "31 to 150 degrees off: %.4f degrees at the most (0.01); along the aim exactly (0 0 1): %s", worst,
           ok && solid::Straight(exact) ? "yes" : "NO");
    {
        solid::Ways w;
        const float way[3] = {0.5f, 0.1f, 0.86f};
        float there[13] = {1, 2, 3, 0, way[0], way[1], way[2], 0, 0, 0, 670.0f, 0, 0};
        float other[13];
        std::memcpy(other, there, sizeof(other));
        const bool unknown = !solid::Straighten(w, 0x1000, other) && std::memcmp(other, there, sizeof(other)) == 0;
        const bool noted = solid::NoteWay(w, 0x1000, way, 5);
        const bool ours = solid::Straighten(w, 0x1000, there) && there[4] == 0.0f && there[5] == 0.0f && there[6] == 1.0f && there[0] == 1.0f && there[10] == 670.0f;
        float changed[13] = {1, 2, 3, 0, way[0], way[1], way[2] + 1e-6f, 0, 0, 0, 670.0f, 0, 0};
        const bool notOurs = !solid::Straighten(w, 0x1000, changed) && !solid::Straighten(w, 0x2000, other);
        int room = 1;
        for (uintptr_t p = 0x3000; solid::NoteWay(w, p, way, 5); p += 0x100)
            ++room;
        Report("D2", "the places read as the game's own", unknown && noted && ours && notOurs && room == solid::Ways::kMost,
               "the mod's own last way read as (0 0 1), anything else left as it is; %d places at the most", room);
        // The readers of it: as they said before.
        const recoilguns::Row* row = nullptr;
        for (const recoilguns::Row& r : recoilguns::kRows)
            if (!row && std::strcmp(r.name, "M416") == 0)
                row = &r;
        float shot[bulletspeed::kShotFloats] = {};
        const float tilted[3] = {way[0], way[1], way[2]};
        shot[6] = 1.0f;
        shot[bulletspeed::kSpeedFloat] = 600.0f;
        const auto plain = bulletspeed::Decide(row, shot, 1.0f).what;
        std::memcpy(shot + 4, tilted, sizeof(tilted));
        const auto turned = bulletspeed::Decide(row, shot, 1.0f).what;
        const bool put = solid::Straighten(w, 0x1000, shot);
        const auto again = bulletspeed::Decide(row, shot, 1.0f).what;
        // The speed's two sideways numbers instead: the same way as the turned one, the third (what a gun is known by) as it was; read as the game's own.
        {
            solid::Ways v;
            float across[2], most = 0.0f, none[2] = {1.0f, 1.0f};
            for (const float yaw : {-50.0f, -20.0f, 12.0f, 40.0f})
                for (const float pitch : {-20.0f, 0.0f, 10.0f}) {
                    const float to[3] = {-std::sin(yaw * kDeg) * std::cos(pitch * kDeg), std::sin(pitch * kDeg), std::cos(yaw * kDeg) * std::cos(pitch * kDeg)};
                    const bool made = solid::AcrossOf(to, 600.0f, across);
                    const float flown[3] = {across[0], across[1], 600.0f};
                    const float c[3] = {flown[1] * to[2] - flown[2] * to[1], flown[2] * to[0] - flown[0] * to[2], flown[0] * to[1] - flown[1] * to[0]};
                    most = std::fmax(most, made ? std::atan2(solid::Length(c), Dot(flown, to)) / kDeg : 999.0f);
                }
            const float wide[3] = {-std::sin(75.0f * kDeg), 0.0f, std::cos(75.0f * kDeg)}, straight[3] = {0.0f, 0.0f, 1.0f}, off[3] = {-std::sin(20.0f * kDeg), 0.0f, std::cos(20.0f * kDeg)};
            const bool refused = !solid::AcrossOf(wide, 600.0f, none) && solid::NoAcross(none) && !solid::AcrossOf(off, NAN, none) && solid::NoAcross(none);
            solid::AcrossOf(off, 600.0f, across);
            float data[bulletspeed::kShotFloats] = {};
            data[6] = 1.0f, data[8] = across[0], data[9] = across[1], data[bulletspeed::kSpeedFloat] = 600.0f;
            const auto speeding = bulletspeed::Decide(row, data, 1.0f).what;
            const bool room1 = solid::NoteWay(v, 0x1000, straight, 5, across), read1 = solid::Straighten(v, 0x1000, data);
            const bool own = solid::NoAcross(data + 8) && solid::Straight(data + 4) && data[10] == 600.0f && bulletspeed::Decide(row, data, 1.0f).what == plain;
            data[8] = across[0] + 0.5f, data[9] = across[1];
            const bool others = !solid::Straighten(v, 0x1000, data) && data[8] == across[0] + 0.5f;
            solid::NoteWay(v, 0x1000, off, 6);  // (the way again, no speed: that one forgotten)
            data[8] = across[0];
            const bool forgotten = !solid::Straighten(v, 0x1000, data);
            Report("D4", "the shot's speed turned instead", most < 0.01f && refused && speeding == bulletspeed::What::kNotShot && room1 && read1 && own && others && forgotten,
                   "%.4f degrees off the way asked for at the most (0.01), past 60 none; what's written reads as the game's own, the gun known by its speed as before", most);
        }
        Report("D3", "the bullets' speed over a way written", put && plain == again && plain != bulletspeed::What::kNotShot && turned == bulletspeed::What::kNotShot,
               "%d as the game has it, %d with a way written, %d again with it read as the game's", static_cast<int>(plain), static_cast<int>(turned), static_cast<int>(again));
    }
}

// ---- L: the floor he's on ----
// The ground at his feet (its top there), level or rising ahead of him by so many degrees.
Box GroundOf(double x, double y, double z, float rise = 0.0f, uint32_t entity = 31) {
    Box g{};
    g.half[0] = g.half[2] = 30.0f, g.half[1] = 1.0f;
    g.pitch = rise * kDeg;
    float axis[3][3];
    Axes(g, axis);
    g.at[0] = static_cast<float>(x) - axis[1][0], g.at[1] = static_cast<float>(y) - axis[1][1], g.at[2] = static_cast<float>(z) - axis[1][2];
    g.what = ground::kTerrain, g.entity = entity;
    return g;
}
// He lies: the game's eye 0.3 m over the ground, the room with it (its floor 1.3 m under the ground).
Sim Lying(float hz, int late, float rise = 0.0f) {
    Sim s;
    s.hz = hz, s.late = late;
    s.words.gun = s.words.hands = true;
    s.hands = true;
    s.parts = true;
    s.prone = true;
    s.boxes = {GroundOf(s.body[0], s.body[1], s.body[2], rise)};
    s.body[1] -= 1.3;
    std::memcpy(s.bodyDrawn, s.body, sizeof(s.body));
    s.away[1] = -1.0f;            // (the right on the pistol grip)
    s.palm[1][0] = 0.12f, s.palm[1][1] = 1.55f, s.palm[1][2] = -0.25f;
    s.palm[0][0] = -0.25f, s.palm[0][1] = 1.55f, s.palm[0][2] = -0.35f;
    return s;
}
void RowsFloor() {
    // The gun as he holds it in his chair, lying in the game, for a while: any height under his eyes, any way, his hands shaking, his head turning.
    {
        std::mt19937 dice(11);
        std::uniform_real_distribution<float> roll(-1.0f, 1.0f);
        float in = -1.0f, over = 0.0f, jump = 0.0f, deepest = 0.0f, aim = 0.0f;
        int off = 0, frames = 0;
        for (int n = 0; n < 60; ++n) {
            Sim s = Lying(n % 2 ? 72.0f : 90.0f, 1 + n % 3);
            s.way[0] = 0.4f * roll(dice), s.way[1] = 0.35f * roll(dice);
            s.grip[1] = 1.6f - 0.40f - 0.25f * roll(dice);
            s.palm[1][1] = s.grip[1];
            s.Run(0.6f);
            const float gone = s.Deepest(s.boxes[0]);
            float was = s.world.lift[0];
            for (int k = 0; k < static_cast<int>(3.0f * s.hz); ++k) {
                s.headYaw = 0.6f * std::sin(k * 0.05f), s.headPitch = -0.3f + 0.2f * std::sin(k * 0.03f);
                s.grip[1] += 0.0004f * std::sin(k * 0.1f);
                s.Frame();
                ++frames;
                const float deep = s.Deepest(s.boxes[0]);
                in = std::fmax(in, deep);
                if (s.world.lift[0] > 0.0f)
                    over = std::fmax(over, -deep);
                else
                    off += gone > -0.02f;
                jump = std::fmax(jump, std::fabs(s.world.lift[0] - was));
                was = s.world.lift[0];
                deepest = std::fmax(deepest, was);
                aim = std::fmax(aim, std::fabs(s.move[0]) + std::fabs(s.move[1]) + std::fabs(s.move[2]));
            }
        }
        Report("L1", "lying, the gun in his hands", in < 0.001f && over < 0.008f && jump < 0.004f && deepest > 0.45f && off == 0 && aim == 0.0f,
               "60 holds, %d frames: %.1f mm in at the most (1), %.1f mm over at the most (8), up to %.0f cm up, no more than %.1f mm of it from one frame to the next, let go of in %d", frames, in * 1000.0f,
               over * 1000.0f, deepest * 100.0f, jump * 1000.0f, off);
    }
    // A free hand anywhere under the ground, both sides alike; moved along it; brought up out of it.
    {
        float in = -1.0f, over = 0.0f, deepest = 0.0f, sides[2] = {};
        bool out = true;
        for (int side = 0; side < 2; ++side)
            for (const float under : {0.10f, 0.30f, 0.50f, 0.75f}) {
                Sim s = Lying(72.0f, 2);
                s.gun = false;
                s.hand[side].free = true;
                s.noise = 0.0f;
                s.palm[side][1] = 1.3f - under;
                s.Run(0.5f);
                for (int k = 0; k < 144; ++k) {
                    s.palm[side][0] += 0.3f / 72.0f * (side ? 1 : -1), s.palm[side][2] -= 0.2f / 72.0f;
                    s.palmVelocity[side][0] = 0.3f * (side ? 1 : -1), s.palmVelocity[side][2] = -0.2f;
                    s.Frame();
                    const float deep = s.HandDeepest(side, s.boxes[0]);
                    in = std::fmax(in, deep), over = std::fmax(over, -deep);
                    deepest = std::fmax(deepest, s.world.lift[1 + side]);
                }
                sides[side] += s.world.lift[1 + side];
                for (int k = 0; k <= 36; ++k) {
                    s.palm[side][1] = 1.3f - under + (under + 0.10f) * k / 36.0f;
                    s.Frame();
                    in = std::fmax(in, s.HandDeepest(side, s.boxes[0]));
                }
                out = out && s.world.lift[1 + side] == 0.0f && !s.handMoved[side];
            }
        Report("L2", "lying, a free hand under the ground", in < 0.001f && over < 0.004f && deepest > 0.70f && std::fabs(sides[0] - sides[1]) < 0.001f && out,
               "%.1f mm in at the most (1), %.1f mm over it (4), up to %.0f cm up, the left as the right within %.1f mm; brought up, its own again to the bit: %s", in * 1000.0f, over * 1000.0f, deepest * 100.0f,
               std::fabs(sides[0] - sides[1]) * 1000.0f, out ? "yes" : "NO");
    }
    // Crawling, the ground level, rising, falling; over a kerb and off it.
    for (const float rise : {0.0f, 15.0f, -20.0f}) {
        float in = -1.0f, step = 0.0f;
        int off = 0;
        for (const int late : {1, 3}) {
            Sim s = Lying(72.0f, late, rise);
            s.hand[0].free = true;
            s.grip[1] = 1.15f, s.palm[1][1] = 1.15f, s.palm[0][1] = 1.1f;
            s.way[1] = std::tan(rise * kDeg);
            s.Run(0.6f);
            s.walk[2] = -1.0f, s.walk[1] = std::tan(rise * kDeg);
            float was = s.world.lift[0];
            for (int k = 0; k < 216; ++k) {
                s.Frame();
                in = std::fmax(in, std::fmax(s.Deepest(s.boxes[0]), s.HandDeepest(0, s.boxes[0])));
                step = std::fmax(step, std::fabs(s.world.lift[0] - was));
                was = s.world.lift[0];
                off += !(s.world.lift[0] > 0.05f) || !(s.world.lift[1] > 0.05f);
            }
        }
        char what[80];
        std::snprintf(what, sizeof(what), "crawling, the ground %s", rise == 0.0f ? "level" : rise > 0.0f ? "rising 15 degrees" : "falling 20");
        const float most = rise == 0.0f ? 0.001f : 0.025f;
        Report("L3", what, off == 0 && in < most, "let go of in %d of 432 frames; %.1f mm in at the most (%.0f: the soldier's steps are 30 a second), %.1f mm from one frame to the next", off, in * 1000.0f, most * 1000.0f,
               step * 1000.0f);
    }
    // ... both hands on the gun, and the left off it, all of them moved up and down through the ground and to the sides, him crawling, turning, stopping: the ground has them in every picture.
    for (const bool smooth : {true, false}) {
        float in = -1.0f, step = 0.0f, deep = 0.0f;
        int off = 0, frames = 0;
        for (const bool both : {true, false})
            for (const float hz : {72.0f, 144.0f}) {
                Sim s = Lying(hz, 2);
                s.smooth = smooth;
                s.away[0] = both ? -1.0f : 0.30f, s.hand[0].free = !both;
                s.grip[1] = 1.15f, s.palm[1][1] = 1.15f, s.palm[0][1] = 1.12f;
                s.Run(0.6f);
                float was[3];
                std::memcpy(was, s.world.lift, sizeof(was));
                for (int k = 0; k < static_cast<int>(6.0f * hz); ++k) {
                    const float t = k / hz, by = 0.25f * std::sin(2.2f * t) / hz * 2.2f, across = 0.10f * std::cos(3.1f * t) / hz * 3.1f;
                    s.walk[2] = t < 4.0f ? -1.0f : 0.0f, s.stickTurn = t > 1.5f && t < 3.0f ? 60.0f : 0.0f;
                    s.grip[1] += by, s.grip[0] += across;
                    for (int side = 0; side < 2; ++side)
                        s.palm[side][1] += by, s.palm[side][0] += across, s.palmVelocity[side][1] = by * hz, s.palmVelocity[side][0] = across * hz;
                    s.Frame(), ++frames;
                    in = std::fmax(in, std::fmax(s.Deepest(s.boxes[0]), std::fmax(s.HandDeepest(0, s.boxes[0]), s.HandDeepest(1, s.boxes[0]))));
                    for (int i = 0; i < 3; ++i)
                        step = std::fmax(step, std::fabs(s.world.lift[i] - was[i]) - std::fabs(by)), deep = std::fmax(deep, s.world.lift[i]);
                    std::memcpy(was, s.world.lift, sizeof(was));
                    off += s.world.gun.why != solid::Why::kHolds && s.world.gun.why != solid::Why::kNoAnswer && !(s.world.lift[0] > 0.0f);
                }
            }
        Report("L3b", smooth ? "crawling, the gun in both hands and in one, moved through the ground" : "... by the game's 30 ticks", in < 0.001f && step < 0.02f && deep > 0.3f && off == 0,
               "%d frames: the gun and both hands %.1f mm in at the most, lifted up to %.0f cm, %.1f mm from one picture to the next past their own way; let go of in %d", frames, in * 1000.0f, deep * 100.0f, step * 1000.0f, off);
    }
    {
        Sim s = Lying(72.0f, 2);
        Box kerb{};
        for (int i = 0; i < 3; ++i)
            kerb.at[i] = static_cast<float>(s.body[i]);
        kerb.at[1] += 1.3f, kerb.at[2] -= 2.0f;
        kerb.half[0] = 3.0f, kerb.half[1] = 0.15f, kerb.half[2] = 0.5f;
        kerb.entity = 32;
        s.boxes.push_back(kerb);
        s.grip[1] = 1.15f, s.palm[1][1] = 1.15f;
        s.Run(0.6f);
        s.walk[2] = -0.8f;
        float was = s.world.lift[0], step = 0.0f, high = 0.0f, last = 0.0f;
        for (int k = 0; k < 400; ++k) {
            s.Frame();
            step = std::fmax(step, std::fabs(s.world.lift[0] - was));
            was = s.world.lift[0], high = std::fmax(high, was);
        }
        last = s.world.lift[0];
        s.walk[2] = 0.0f;
        Report("L4", "crawling over a kerb 15 cm high", step < 2.5f / 72.0f + 0.001f && high > last + 0.13f && high < last + 0.17f, "up %.1f cm more on it and down again, %.1f cm a frame at the most", (high - last) * 100.0f,
               step * 100.0f);
    }
    // No answer for half a second, a tenth of them lost, the room's way in the world not known for a tenth of a second.
    {
        Sim s = Lying(72.0f, 2);
        s.grip[1] = 1.1f, s.palm[1][1] = 1.1f;
        s.noise = 0.0f;
        s.Run(0.6f);
        const float up = s.world.lift[0];
        float least = up;
        s.answers = false;
        for (int k = 0; k < 36; ++k)
            s.Frame(), least = std::fmin(least, s.world.lift[0]);
        s.answers = true;
        s.loseEvery = 10;
        for (int k = 0; k < 144; ++k)
            s.Frame(), least = std::fmin(least, s.world.lift[0]);
        for (int k = 0; k < 7; ++k) {
            const float keep[12] = {1, 0, 0, 0, 0, 0.9f, -0.43f, 0, 0, 0.43f, 0.9f, 0};  // (a picture whose head isn't any of the last: tilted)
            float wrong[12];
            solid::Then(s.mapWas, keep, wrong);
            std::memcpy(s.mapWas, wrong, sizeof(wrong));
            s.Frame(), least = std::fmin(least, s.world.lift[0]);
        }
        Report("L5", "lying, the answers late, lost, or the room's way not known", up > 0.2f && std::fabs(least - up) < 0.002f, "%.1f cm up, %.1f at the least through it all", up * 100.0f, least * 100.0f);
    }
    // A reload lying down: the left hand comes to the gun, works under it, goes off again.
    {
        Sim s = Lying(72.0f, 2);
        s.noise = 0.0f;
        s.grip[1] = 1.2f, s.palm[1][1] = 1.2f;
        s.palm[0][1] = 1.25f;
        s.Run(0.6f);
        const float home = s.world.lift[0];
        float apart = 0.0f, step = 0.0f, was[2] = {s.world.lift[0], s.world.lift[1]}, in = -1.0f, up = 0.0f;
        for (int k = 0; k < 288; ++k) {
            const float t = k / 72.0f;
            s.away[0] = t < 1.0f ? 0.6f - 0.55f * t : t < 3.0f ? 0.05f : 0.05f + 0.55f * (t - 3.0f);
            s.palm[0][1] = t < 1.0f ? 1.25f - 0.33f * t : t < 3.0f ? 0.92f : 0.92f + 0.33f * (t - 3.0f);  // (6 cm lower than the magazine's bottom)
            s.gunShut = s.away[0] < solid::kNearHand ? solid::Why::kReload : solid::Why::kHolds;
            s.Frame();
            if (s.away[0] <= solid::kWithGun)
                apart = std::fmax(apart, t > 1.0f ? std::fabs(s.world.lift[0] - s.world.lift[1]) : 0.0f);
            for (int j = 0; j < 2; ++j)
                step = std::fmax(step, std::fabs(s.world.lift[j] - was[j])), was[j] = s.world.lift[j];
            in = std::fmax(in, std::fmax(s.Deepest(s.boxes[0]), s.HandDeepest(0, s.boxes[0])));
            up = std::fmax(up, s.world.lift[0]);
        }
        Report("L6", "a reload lying down", apart < 0.0001f && in < 0.001f && step < 0.03f && up > home + 0.02f && std::fabs(s.world.lift[0] - home) < 0.002f,
               "the hand at it goes up as the gun does within %.2f mm, neither in the ground (%.1f mm); the gun %.1f cm up, %.1f while the hand is under it; %.1f cm a frame at the most", apart * 1000.0f, in * 1000.0f,
               home * 100.0f, up * 100.0f, step * 100.0f);
    }
    // The left hand down for a magazine, 40 cm under the ground beside the gun's back end, and a glove's width from it: the rifle in the still right hand stays.
    {
        Sim s = Lying(72.0f, 2);
        s.noise = 0.0f;
        s.grip[1] = 1.2f, s.palm[1][1] = 1.2f, s.palm[0][1] = 1.25f, s.away[0] = 0.45f;
        s.Run(0.6f);
        const float home = s.world.lift[0];
        float off = 0.0f, up = 0.0f;
        for (int k = 0; k < 216; ++k) {
            const float t = k / 72.0f;
            s.palm[0][1] = t < 0.5f ? 1.25f - 1.3f * t : t < 2.0f ? 0.6f : 0.6f + 0.65f * (t - 2.0f), s.away[0] = 0.36f;
            s.Frame();
            off = std::fmax(off, std::fabs(s.world.lift[0] - home)), up = std::fmax(up, s.world.lift[1]);
        }
        Report("L6", "lying, a hand gone down for a magazine beside it", off < 0.002f && up > 0.35f, "the hand drawn %.0f cm up onto the ground, the rifle in the other hand moved %.1f mm", up * 100.0f, off * 1000.0f);
    }
    // Let go of and caught again: the hand's own way over to the gun's, never in a jump.
    {
        Sim s = Lying(72.0f, 2);
        s.noise = 0.0f;
        s.grip[1] = 1.2f, s.palm[1][1] = 1.2f, s.palm[0][1] = 1.2f;
        s.Run(0.6f);
        float step = 0.0f, was = s.world.lift[2];
        for (int k = 0; k < 144; ++k) {
            s.gun = k < 36 || k >= 90;
            s.away[1] = s.gun ? -1.0f : 1.0f;
            s.Frame();
            step = std::fmax(step, std::fabs(s.world.lift[2] - was)), was = s.world.lift[2];
        }
        Report("L7", "the gun let go of lying, and caught", step < 0.025f && std::fabs(s.world.lift[2] - s.world.lift[0]) < 0.001f, "over to the hand's own and back, %.1f cm a frame at the most (no jump)", step * 100.0f);
    }
    // Up onto his feet and down again: 1.3 m in 0.7 s, the pose not known on the way.
    {
        Sim s = Lying(72.0f, 2);
        s.noise = 0.0f;
        s.hand[0].free = true;
        s.grip[1] = 1.2f, s.palm[1][1] = 1.2f, s.palm[0][1] = 1.1f;
        s.Run(0.6f);
        const float home = s.world.lift[0];
        float in = -1.0f;
        bool free = true;
        for (int k = 0; k < 216; ++k) {
            const bool up = k < 50, down = k >= 120 && k < 170;
            s.walk[1] = up ? 1.3f / 50.0f * 72.0f : down ? -1.3f / 50.0f * 72.0f : 0.0f;
            s.prone = k >= 170;
            s.Frame();
            in = std::fmax(in, std::fmax(s.Deepest(s.boxes[0]), s.HandDeepest(0, s.boxes[0])));
            if (k == 119)
                free = s.world.lift[0] == 0.0f && s.world.lift[1] == 0.0f && !s.moved;
        }
        Report("L8", "up onto his feet and down again", free && in < 0.09f && std::fabs(s.world.lift[0] - home) < 0.002f, "standing, nothing lifted: %s; on the way down %.1f cm in at the most (its picture two steps of the soldier's behind); lying again as before",
               free ? "yes" : "NO", in * 100.0f);
    }
    // A floor no ray sees (stood.h), the word off, a scene, his eye at the sights, a wall ahead, the gun alone, the hands alone.
    {
        Sim unseen = Lying(72.0f, 2), off = Lying(72.0f, 2), scene = Lying(72.0f, 2), eye = Lying(72.0f, 2), alone = Lying(72.0f, 2), hands = Lying(72.0f, 2);
        const Box ground_ = unseen.boxes[0];
        unseen.boxes.clear();
        off.words.floor = false;
        scene.shut = solid::Why::kScene;
        eye.aligned = 1.0f;
        alone.words.hands = false;
        hands.words.gun = false;
        for (Sim* s : {&unseen, &off, &scene, &eye, &alone, &hands}) {
            s->noise = 0.0f;
            s->hand[0].free = true;
            s->grip[1] = 1.2f, s->palm[1][1] = 1.2f, s->palm[0][1] = 1.1f;
            s->Run(1.0f);
        }
        Report("L9", "a floor no ray sees, lying", unseen.world.feet.guessed && std::fabs(unseen.Deepest(ground_)) < 0.01f && std::fabs(unseen.HandDeepest(0, ground_)) < 0.01f, "by his eye: the gun %.1f mm in it, the hand %.1f",
               unseen.Deepest(ground_) * 1000.0f, unseen.HandDeepest(0, ground_) * 1000.0f);
        // (An eye at the sights: the gun's own height is the eye's, its magazine a few centimetres in the ground. Held far lower it's lifted all the same.)
        const float lowGun = eye.world.lift[0];
        eye.grip[1] = 1.40f, eye.palm[1][1] = 1.40f;
        eye.Run(0.4f);
        const auto none = [](const Sim& s) { return s.world.lift[0] == 0.0f && s.world.lift[1] == 0.0f && s.world.lift[2] == 0.0f; };
        Report("L10", "solidfloor 0, a scene, an eye at the sights", none(off) && none(scene) && eye.Deepest(ground_) > 0.05f && eye.world.lift[0] == 0.0f && eye.world.lift[2] == 0.0f && eye.world.lift[1] > 0.1f && lowGun > 0.15f,
               "nothing lifted by it; the sights stay with the eye, the magazine %.0f cm in the ground, the free hand on it; the gun far lower lifted all the same, %.0f cm", eye.Deepest(ground_) * 100.0f, lowGun * 100.0f);
        Report("L11", "one word alone", alone.world.lift[0] > 0.1f && alone.world.lift[2] == alone.world.lift[0] && alone.world.lift[1] == 0.0f && hands.world.lift[0] == 0.0f && hands.world.lift[2] == 0.0f && hands.world.lift[1] > 0.1f,
               "solidgun: the gun and the hand on it, not the free one; solidhands: the free one, not the gun nor the hand on it");
    }
    {
        Sim s = Lying(72.0f, 2);
        s.noise = 0.0f;
        s.grip[1] = 1.1f, s.palm[1][1] = 1.1f;
        s.Run(0.6f);
        const bool level = !s.moved;  // (its barrel along the ground: the ground no wall)
        Box wall = s.WallAhead(-0.05f, 0.0f);
        s.boxes.push_back(wall);
        s.Run(0.5f);
        const float tip = Past(wall, s.drawnTip);
        s.walk[0] = 0.5f;
        s.Run(0.3f);
        Report("L12", "lying, a wall ahead", level && tip < 0.0f && s.moved && Past(wall, s.drawnTip) < 0.0f && s.world.lift[0] > 0.1f, "the gun on the ground no wall; the muzzle %.1f cm before the wall; crawling along it, neither lets go", -tip * 100.0f);
    }
    // Standing and crouched: a hand far through the floor stays on it, a desk's top is still a desk's (a few centimetres, only while he's still).
    {
        Sim s = Lying(72.0f, 2);
        s.prone = false;
        s.body[1] += 0.7;  // (crouched: his eye 1.0 m over it)
        std::memcpy(s.bodyDrawn, s.body, sizeof(s.body));
        s.noise = 0.0f;
        s.gun = false;
        s.hand[0].free = true;
        s.palm[0][1] = 0.6f - 0.20f;
        s.Run(0.6f);
        const float in = s.HandDeepest(0, s.boxes[0]);
        Box desk{};
        const float room[3] = {-0.3f, 1.1f, -0.5f};
        s.ToWorld(room, desk.at);
        desk.at[1] -= 0.02f;
        desk.half[0] = 0.5f, desk.half[1] = 0.02f, desk.half[2] = 0.4f;
        desk.entity = 33;
        s.boxes.push_back(desk);
        s.palm[0][1] = 1.3f;
        s.Run(0.3f);
        s.palm[0][1] = 1.05f;
        s.Run(0.3f);
        const bool on = s.handMoved[0] && s.world.lift[1] == 0.0f;
        s.walk[0] = 0.5f;
        s.Run(0.2f);
        Report("L13", "crouched, a hand 20 cm through the floor, and on a desk", in < 0.001f && in > -0.004f && on && !s.handMoved[0], "%.1f mm in the floor; the desk holds it %s, walking it lets go %s", in * 1000.0f, on ? "yes" : "NO",
               !s.handMoved[0] ? "yes" : "NO");
    }
    // Earth that bends right under the gun and the hand (two slopes meeting), his hands shaking over the bend: never to and fro between the two.
    {
        float in = -1.0f, jump = 0.0f, handIn = -1.0f, handJump = 0.0f;
        for (int late = 1; late <= 3; ++late)
            for (const float bend : {4.0f, 10.0f}) {
                Sim s = Lying(72.0f, late);
                s.boxes = {GroundOf(s.body[0], s.body[1] + 1.3, s.body[2] - 0.40, bend, 41), GroundOf(s.body[0], s.body[1] + 1.3, s.body[2] - 0.40, -bend, 42)};
                s.hand[0].free = true;
                s.noise = 0.002f;
                s.grip[1] = 1.15f, s.palm[1][1] = 1.15f, s.palm[0][1] = 1.1f, s.palm[0][2] = -0.37f;
                s.Run(0.6f);
                float was = s.world.lift[0], handWas = s.world.lift[1];
                const float home = s.grip[2], palm = s.palm[0][2];
                for (int k = 0; k < 360; ++k) {
                    s.grip[2] = home + 0.015f * std::sin(k * 0.09f), s.palm[0][2] = palm + 0.015f * std::sin(k * 0.11f);
                    s.Frame();
                    for (const Box& side : s.boxes)
                        in = std::fmax(in, s.Deepest(side)), handIn = std::fmax(handIn, s.HandDeepest(0, side));
                    jump = std::fmax(jump, std::fabs(s.world.lift[0] - was)), was = s.world.lift[0];
                    handJump = std::fmax(handJump, std::fabs(s.world.lift[1] - handWas)), handWas = s.world.lift[1];
                }
            }
        Report("L15", "earth that bends right under them", jump < 0.012f && handJump < 0.012f && in < 0.020f && handIn < 0.020f,
               "from one frame to the next the gun %.1f mm at the most, the hand %.1f (12; their own shaking is 4); in the ground %.1f and %.1f mm at the most (20)", jump * 1000.0f, handJump * 1000.0f, in * 1000.0f,
               handIn * 1000.0f);
    }
    // Two hands on one thing, with no gun: up alike.
    {
        Sim s = Lying(72.0f, 2);
        s.gun = false, s.together = true, s.noise = 0.0f;
        s.palm[0][1] = 1.2f, s.palm[1][1] = 1.0f;
        s.away[1] = 1.0f;
        s.Run(0.6f);
        // A second and a half without a frame (a part of the level loaded): what's known holds over it, on the floor and at a wall; moved on meanwhile, not.
        {
            Sim lies = Lying(72.0f, 2);
            lies.grip[1] = 1.1f, lies.palm[1][1] = 1.1f;
            lies.Run(1.5f);
            Sim wall = Standing(72.0f, 2);
            wall.boxes = {wall.WallAhead(-0.05f, 0.0f)};
            wall.Run(1.0f);
            const float up = lies.world.lift[0], hand = lies.world.lift[1], back = solid::Length(wall.move);
            float step = 0.0f, in_ = -1.0f, off = 0.0f;
            for (int k = 0; k < 3; ++k) {
                lies.time += 1.5, wall.time += 1.5;
                for (int n = 0; n < 20; ++n) {
                    lies.Frame(), wall.Frame();
                    step = std::fmax(step, std::fmax(std::fabs(lies.world.lift[0] - up), std::fabs(lies.world.lift[1] - hand)));
                    in_ = std::fmax(in_, Past(wall.boxes[0], wall.drawnTip));
                    off = std::fmax(off, std::fabs(solid::Length(wall.move) - back));
                }
            }
            wall.time += 1.5, wall.body[0] += 0.10;
            bool real = true;
            for (int n = 0; n < 6; ++n)
                wall.Frame(), real = real && wall.moved && Past(wall.boxes[0], wall.drawnTip) < 0.0f;
            // (Put down three metres lower in it, the ground there with him: never held up at the old one's height.)
            lies.time += 1.5, lies.body[1] -= 3.0, lies.boxes = {GroundOf(lies.body[0], lies.body[1] + 1.3, lies.body[2])};
            float high = 0.0f;
            for (int n = 0; n < 40; ++n)
                lies.Frame(), high = std::fmax(high, lies.world.lift[0]);
            Report("L16", "a second and a half without a frame", up > 0.1f && step < 0.004f && back > 0.04f && in_ < 0.0f && off < 0.004f && real && high < up + 0.02f,
                   "lying, %.1f cm up, %.1f mm off it after; at a wall %.1f cm back, %.1f mm off that; moved on along it meanwhile, still before it: %s; put 3 m lower, %.1f cm up at the most", up * 100.0f, step * 1000.0f, back * 100.0f,
                   off * 1000.0f, real ? "yes" : "NO", high * 100.0f);
        }
        // One long frame, over and over (every tenth): shorter than that stall, but as long as an answer may be old, or longer.
        for (const float ms : {60.0f, 90.0f, 110.0f, 130.0f, 160.0f, 400.0f}) {
            Sim lies = Lying(72.0f, 2);
            lies.grip[1] = 1.1f, lies.palm[1][1] = 1.1f;
            lies.Run(1.5f);
            Sim wall = Standing(72.0f, 2);
            wall.boxes = {wall.WallAhead(-0.05f, 0.0f)};
            wall.Run(1.0f);
            const float up = lies.world.lift[0], hand = lies.world.lift[1];
            float step = 0.0f, in_ = -1.0f;
            for (int n = 0; n < 200; ++n) {
                if (n % 10 == 0)
                    lies.time += ms / 1000.0f - 1.0f / 72.0f, wall.time += ms / 1000.0f - 1.0f / 72.0f;
                lies.Frame(), wall.Frame();
                step = std::fmax(step, std::fmax(std::fabs(lies.world.lift[0] - up), std::fabs(lies.world.lift[1] - hand)));
                in_ = std::fmax(in_, Past(wall.boxes[0], wall.drawnTip));
            }
            // (Kept, not for ever: no answer at all from here on, and it's let go of though every frame is a long one.)
            wall.answers = false;
            int kept = 0;
            for (int n = 0; n < 30; ++n) {
                wall.time += ms / 1000.0f - 1.0f / 72.0f;
                wall.Frame(), kept += wall.moved;
            }
            Report("L17", "one long frame in ten", up > 0.1f && step < 0.004f && in_ < 0.0f && kept <= 3, "of %.0f ms: lying, %.1f mm off its %.1f cm at the most; at a wall the muzzle %.1f mm in it at the most; with no answers more, kept %d frames",
                   ms, step * 1000.0f, up * 100.0f, in_ * 1000.0f, kept);
        }
        Report("L14", "a thing in both hands", s.world.lift[1] == s.world.lift[2] && s.world.lift[1] > 0.29f, "both %.1f cm up", s.world.lift[1] * 100.0f);
    }
}

// ---- U: who holds what (solidhold.h), and what each hand is to the gun then ----
// Where a hand's glove is to the gun, both as drawn, less where the hand is to it really (metres, the head's space).
float OffTheGun(const Sim& s, int side) {
    const float d[3] = {s.handMove[side][0] - s.move[0], s.handMove[side][1] - s.move[1], s.handMove[side][2] - s.move[2]};
    return solid::Length(d);
}
void RowsHold() {
    {
        const auto is = [](const solidhold::Held& h, int trigger, int holder, bool left, bool right) {
            const solidhold::Who w = solidhold::AtGun(h);
            return w.trigger == trigger && w.holder == holder && w.on[0] == left && w.on[1] == right;
        };
        const bool none = is({}, -1, -1, false, false) && is({false, true, 1, 0, {true, true}}, -1, -1, false, false) && is({false, false}, -1, -1, false, false);
        const bool asleep = is({true, false}, 1, 1, false, true) && is({true, false, 0, 0, {true, false}}, 1, 1, true, true);
        const bool right = is({true, true, 1, -1, {}}, 1, 1, false, true) && is({true, true, 1, -1, {true, false}}, 1, 1, true, true);
        const bool left = is({true, true, 0, -1, {}}, 0, 0, true, false) && is({true, true, 0, -1, {false, true}}, 0, 0, true, true);
        const bool front = is({true, true, -1, 0, {}}, -1, 0, true, false) && is({true, true, -1, 1, {false, true}}, -1, 1, false, true) && is({true, true, -1, 0, {true, true}}, -1, 0, true, true);
        Report("U1", "which hands are on the gun", none && asleep && right && left && front,
               "no gun in hand, neither %s; free hands asleep, the right has the grip %s; the right's %s, the left's %s; by the handguard alone, that hand and no trigger's %s", none ? "yes" : "NO", asleep ? "yes" : "NO",
               right ? "yes" : "NO", left ? "yes" : "NO", front ? "yes" : "NO");
    }
    // A knife, a grenade, a magazine in either hand at a wall: no gun about; the other hand holding one by its handguard, far off and by it.
    const auto atWall = [](int side, bool knife, bool gun, float away, ground::What what, float& back) {
        Sim s;
        s.gun = gun, s.grasped = s.hands = s.words.hands = s.words.gun = true;
        s.self = 500;
        const int other = 1 - side;
        s.held = {gun, true, -1, gun ? other : -1, {}};
        s.idle[side] = false;
        s.glove[side].holds = s.glove[side].drawn = s.glove[other].drawn = true;
        s.glove[side].knife = knife, s.glove[other].onGun = gun, s.glove[other].onto = gun ? 1.0f : 0.0f, s.glove[other].free = !gun;
        s.palm[side][0] = side ? 0.2f : -0.2f, s.palm[side][1] = 1.3f, s.palm[side][2] = -0.25f;
        // (The gun out to the other side, along the wall to come, so far from the hand.)
        s.grip[0] = (side ? 0.17f : -0.17f) + (side ? -away : away), s.grip[1] = 1.3f, s.grip[2] = 0.45f, s.way[2] = -1.0f;
        s.palm[other][0] = s.grip[0], s.palm[other][1] = 1.3f, s.palm[other][2] = -0.05f;
        s.Run(1.0f);
        Box b{};
        const float room[3] = {0.0f, 1.3f, -0.45f};
        s.ToWorld(room, b.at);
        b.yaw = s.bodyYawDrawn, b.half[0] = b.half[1] = 3.0f, b.half[2] = 0.1f, b.what = what, b.entity = 7;
        float axis[3][3];
        Axes(b, axis);
        for (int i = 0; i < 3; ++i)
            b.at[i] -= axis[2][i] * b.half[2];
        s.boxes = {b};
        s.palm[side][2] = -(0.45f - 0.108f + 0.05f);
        s.Run(0.6f);
        back = s.handMove[side][2];
        return s.handMoved[side];
    };
    {
        float back[2][4] = {}, man[2] = {}, stab[2] = {};
        bool stops = true, shares = true;
        for (int side = 0; side < 2; ++side) {
            stops = atWall(side, false, false, 1.0f, ground::kStatic, back[side][0]) && atWall(side, true, false, 1.0f, ground::kStatic, back[side][1]) && atWall(side, false, true, 0.70f, ground::kStatic, back[side][2]) && stops;
            shares = !atWall(side, false, true, 0.20f, ground::kStatic, back[side][3]) && shares;
            shares = atWall(side, false, false, 1.0f, ground::kCharacter, man[side]) && !atWall(side, true, false, 1.0f, ground::kCharacter, stab[side]) && shares;
        }
        const auto cm = [&](int k) { return back[1][k] * 100.0f; };
        Report("U2", "something in the right hand at a wall, as in the left", stops && shares && std::fabs(back[0][0] - back[1][0]) < 0.002f && std::fabs(back[0][1] - back[1][1]) < 0.002f && std::fabs(back[0][2] - back[1][2]) < 0.002f && back[1][0] > 0.04f,
               "the right with no gun about %.1f cm back, the knife %.1f, the left holding the gun by its handguard 70 cm off %.1f, 20 cm off %.1f (at the gun: where it really is); the left the same within 2 mm; a soldier never stops the knife",
               cm(0), cm(1), cm(2), cm(3));
    }
    // Lying, the gun hanging from one hand by its handguard; the other hand free, over the ground and deep under it, far from the gun and by it.
    {
        bool well = true;
        float worst = 0.0f, by = 0.0f;
        for (int side = 0; side < 2; ++side) {
            const auto lie = [side](float away, float height) {
                Sim s = Lying(72.0f, 2);
                s.noise = 0.0f, s.grasped = true;
                const int holds = 1 - side;
                s.held = {true, true, -1, holds, {}};
                s.glove[holds].onGun = s.glove[holds].drawn = s.glove[side].drawn = s.glove[side].free = true, s.glove[holds].onto = 1.0f;
                s.grip[1] = 1.20f, s.palm[holds][1] = 1.20f, s.palm[holds][0] = s.grip[0], s.palm[holds][2] = s.grip[2] - 0.4f;
                s.palm[side][0] = s.grip[0] + (side ? 0.03f + away : -0.03f - away), s.palm[side][1] = height, s.palm[side][2] = s.grip[2] - 0.4f;
                s.Run(1.0f);
                return s;
            };
            const Sim over = lie(0.70f, 1.50f), under = lie(0.70f, 0.90f), near_ = lie(0.10f, 1.10f);
            const float home = over.world.lift[0];
            well = well && home > 0.05f && over.world.lift[1 + side] == 0.0f && std::fabs(under.world.lift[0] - home) < 0.002f && under.world.lift[1 + side] > home + 0.10f;
            well = well && std::fabs(near_.world.lift[1 + side] - near_.world.lift[0]) < 0.001f;
            worst = std::fmax(worst, over.world.lift[1 + side]), by = std::fmax(by, std::fabs(under.world.lift[0] - home));
        }
        Report("U3", "lying, the gun held by its handguard alone, the other hand free", well,
               "70 cm off and over the ground, that hand lifted %.1f cm (0); deep under it, the gun %.1f mm higher for it (0); 10 cm from the gun, up as the gun is; either hand", worst * 100.0f, by * 1000.0f);
    }
    // The gun in one hand at a wall, the other resting by it: it stops there, the resting glove with it.
    const auto aim = [](float away, float in) {
        Sim s = Standing(72.0f, 2);
        s.grasped = s.hands = s.words.hands = true;
        s.held = {true, true, 1, -1, {}};
        s.glove[1].onGun = s.glove[1].drawn = s.glove[0].drawn = s.glove[0].free = true, s.glove[1].onto = 1.0f;
        s.words.handMost = 0.10f;  // (nearer than the gun's own limit)
        s.words.gunHeld = solid::kGunMost;  // (its own limit; without one the wall has both, however deep: U4b)
        s.palm[0][0] = s.grip[0] - 0.03f - away, s.palm[0][1] = s.grip[1] - 0.02f, s.palm[0][2] = s.grip[2] - 0.15f;
        s.palm[1][0] = s.grip[0], s.palm[1][1] = s.grip[1], s.palm[1][2] = s.grip[2];
        s.boxes = {s.WallAhead(-in, 0.0f)};
        return s;
    };
    {
        Sim s = aim(0.15f, 0.07f);
        float worst = -1.0f, off = 0.0f;
        for (int n = 0; n < 144; ++n) {
            s.Frame();
            if (n > 24)
                worst = std::fmax(worst, Past(s.boxes[0], s.drawnTip)), off = std::fmax(off, OffTheGun(s, 0));
        }
        const float push = solid::Length(s.move);
        // Further in than a hand may be moved: where the hands hold it, both; back a little, no flicker at the limit; then held again.
        s.grip[2] -= 0.04f, s.palm[0][2] -= 0.04f, s.palm[1][2] -= 0.04f;
        s.Run(0.3f);
        const bool lets = !s.moved && !s.handMoved[0] && s.world.gun.why == solid::Why::kBeside && !s.world.gun.latched;
        s.grip[2] += 0.025f, s.palm[0][2] += 0.025f, s.palm[1][2] += 0.025f;
        s.Run(0.3f);
        const bool still = !s.moved;
        int flips = 0;
        bool was = s.moved;
        for (int n = 0; n < 144; ++n) {
            s.grip[2] = s.grip[2] + 0.004f * ((n & 8) ? 1 : -1) / 8.0f;
            s.Frame(), flips += s.moved != was, was = s.moved;
        }
        s.grip[2] += 0.02f, s.palm[0][2] += 0.02f;
        s.Run(0.3f);
        const bool again = s.moved && s.handMoved[0];
        // The hand gone from it: the gun by itself, up to its own limit; at work by it: where the hands hold it.
        s = aim(0.60f, 0.15f);
        s.Run(0.5f);
        const bool alone = s.moved && !s.handMoved[0] && Past(s.boxes[0], s.drawnTip) < 0.0f;
        s = aim(0.15f, 0.07f);
        s.idle[0] = false, s.glove[0].free = false, s.glove[0].holds = true;
        s.Run(0.5f);
        const bool works = !s.moved && !s.handMoved[0] && s.world.gun.why == solid::Why::kReload;
        s = aim(0.60f, 0.07f), s.busy = true;
        s.Run(0.5f);
        Report("U4", "the gun at a wall, the other hand resting by it", worst < 0.0f && push > 0.07f && off < 0.0002f && lets && still && flips <= 2 && again && alone && works && !s.moved,
               "7 cm in: the muzzle %.1f mm past the wall at the most, the gun %.1f cm back and that glove with it (%.2f mm off its place by it); 11 cm in, both where they really are %s, till it's 2 cm less %s (%d changes there), then held "
               "again %s; that hand away, 15 cm held %s; at work by it, not %s",
               worst * 1000.0f, push * 100.0f, off * 1000.0f, lets ? "yes" : "NO", still ? "yes" : "NO", flips, again ? "yes" : "NO", alone ? "yes" : "NO", works ? "yes" : "NO");
    }
    {
        Sim s = aim(0.04f, 0.07f);
        s.words.gunHeld = solid::kGunHeld;
        s.Run(0.5f);
        float worst = -1.0f, off = 0.0f;
        for (int n = 0; n < 288; ++n) {
            const float by = n < 100 ? 0.005f : 0.0f;
            s.grip[2] -= by, s.palm[0][2] -= by, s.palm[1][2] -= by;
            s.Frame();
            worst = std::fmax(worst, Past(s.boxes[0], s.drawnTip)), off = std::fmax(off, OffTheGun(s, 0));
        }
        Report("U4b", "... and pushed on to 57 cm", worst < 0.004f && off < 0.0002f && s.moved && s.handMoved[0], "the muzzle %.1f mm past the wall at the most, the other hand, 4 cm from it, %.2f mm off its place by the gun", worst * 1000.0f, off * 1000.0f);
    }
    // The gun alone pushed on, 72 cm; the other hand 30 cm beside it, free in the air 28 cm before his shoulder, then on into the wall to 80 cm and back (in the game,
    // 2026-12-22: it stood behind his eyes, as far back as the gun was).
    {
        float back = 0.0f, least = 1.0f, leap = 0.0f, in_ = -1.0f, before = 0.0f;
        bool held = true;
        for (const float away : {0.30f, 0.20f}) {
            Sim s = aim(away, 0.61f);  // (the wall 42 cm before his eyes, the gun's muzzle in it from the start)
            s.words.gunHeld = solid::kGunHeld, s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
            s.palm[0][2] = 0.05f - 0.33f;  // (his shoulder at 0.05)
            s.Run(0.5f);
            float last[3] = {s.handMove[0][0], s.handMove[0][1], s.handMove[0][2]};
            const auto step = [&] {
                s.Frame();
                const float d[3] = {s.handMove[0][0] - last[0], s.handMove[0][1] - last[1], s.handMove[0][2] - last[2]};
                leap = std::fmax(leap, solid::Length(d));
                std::memcpy(last, s.handMove[0], sizeof(last));
            };
            for (int n = 0; n < 120; ++n) {
                const float by = n < 30 ? 0.005f : 0.0f;
                s.grip[2] -= by, s.palm[1][2] -= by;
                step();
                back = std::fmax(back, solid::Length(s.handMove[0]));
                least = std::fmin(least, 0.05f - (s.palm[0][2] + s.handMove[0][2]));
            }
            // Into the wall beside it: on its near side wherever it is, and no further back than the gun ever took it.
            for (int n = 0; n < 480; ++n) {
                const float by = n < 160 ? 0.005f : n < 240 ? 0.0f : n < 400 ? -0.005f : 0.0f;
                s.palmVelocity[0][2] = -by * 72.0f;
                s.palm[0][2] -= by;
                step();
                float drawn[3];
                const float room[3] = {s.palm[0][0] + s.handMove[0][0], s.palm[0][1] + s.handMove[0][1], s.palm[0][2] + s.handMove[0][2]};
                s.ToWorld(room, drawn);
                const float past = Past(s.boxes[0], drawn) + 0.108f;
                in_ = std::fmax(in_, past);
                if (n >= 150 && n < 240)
                    before = std::fmax(before, -past), held = held && s.handMoved[0];
            }
            held = held && s.finite && s.moved;
        }
        Report("U4c", "the gun 72 cm back, the other hand 30 and 20 cm beside it", held && back <= solid::kGunMost + 0.001f && least > 0.29f && in_ < 0.004f && before < 0.02f && leap < 0.06f,
               "in the air %.1f cm back with it at the most, never nearer his shoulder than %.0f cm; pushed on into the wall: %.1f mm in at the most, there within %.1f mm of its face; %.1f cm a frame at the most", back * 100.0f, least * 100.0f,
               in_ * 1000.0f, before * 1000.0f, leap * 100.0f);
    }
    // A reload with the gun far back out of the wall: a hand from the pouch to it with a magazine and back. At the pouch it's where it is, at the gun it's to the drawn gun as the real two are, and on
    // its way there it's never faster than its own way and kCarryFast.
    for (const float in_ : {0.30f, 0.60f, 0.90f}) {
        Sim s = aim(0.04f, in_);
        s.words.gunHeld = solid::kGunHeld, s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
        s.idle[0] = false, s.glove[0].free = false, s.glove[0].holds = true;
        const float to[3] = {s.palm[0][0], s.palm[0][1], s.palm[0][2]}, pouch[3] = {-0.15f, 0.95f, -0.10f}, way[3] = {to[0] - pouch[0], to[1] - pouch[1], to[2] - pouch[2]};
        const float length = solid::Length(way), dt = 1.0f / s.hz;
        std::memcpy(s.palm[0], pouch, sizeof(pouch));
        s.Run(0.5f);
        float at = 0.0f, was[3] = {}, leap = 0.0f, rest = 0.0f, off = 0.0f, late = 0.0f;
        bool reload = false;
        for (int n = 0; n < 288; ++n) {
            at = solid::Within(at + (n > 20 && n < 160 ? 1.5f : -1.5f) * dt, 0.0f, length);
            const bool moves = at > 0.0f && at < length;
            for (int i = 0; i < 3; ++i)
                s.palm[0][i] = pouch[i] + way[i] * at / length, s.palmVelocity[0][i] = moves ? way[i] / length * (n < 160 ? 1.5f : -1.5f) : 0.0f;
            s.Frame();
            float moved[3], gun[3], d[3], drawn[3];
            solid::CarriedBy(s.world, 0, gun);
            for (int i = 0; i < 3; ++i)
                moved[i] = s.handMove[0][i] + s.handCarried[0][i], drawn[i] = s.palm[0][i] + moved[i], d[i] = moved[i] - gun[i] - (reload ? 0.0f : s.move[i]);
            if (n > 0)
                leap = std::fmax(leap, solid::Apart(drawn, was));
            std::memcpy(was, drawn, sizeof(was));
            reload = reload || s.world.gun.why == solid::Why::kReload || solid::Length(gun) > 0.0f;
            if (at == 0.0f && (n < 20 || n > 260))  // (out of the wall by itself, its fingers 8 cm in at the deepest)
                rest = std::fmax(rest, solid::Length(s.handCarried[0]));
            if (at == length && solid::Length(d) > 0.002f)
                late += dt;
            if (at == length && n > 100 && n < 160)
                off = std::fmax(off, solid::Length(d));
        }
        Report("U4d", "a reload far back out of a wall: a hand from the pouch to the gun and back", leap < (1.5f + solid::kCarryFast) * dt + 0.005f && rest < 0.01f && off < 0.002f && late < 0.25f && reload && s.finite,
               "%.0f cm in: %.1f cm in a picture at the most (its own 2.1); at the pouch %.1f cm with it, at the gun %.1f mm off its place by it, there %.2f s after the real one", in_ * 100.0f, leap * 100.0f, rest * 100.0f, off * 1000.0f, late);
    }
    // ... and the other hand free beside it, in the wall too: moved out of it once, not once with the gun and once more by itself.
    {
        Sim s = aim(0.15f, 0.40f);
        s.words.gunHeld = solid::kGunHeld, s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
        s.palm[0][2] -= 0.40f;  // (its fingers well in too)
        s.grip[2] += 0.60f, s.palm[0][2] += 0.60f, s.palm[1][2] += 0.60f;
        s.busy = true;
        float worst = -1.0f, most = 0.0f, gun = 0.0f;
        for (int n = 0; n < 288; ++n) {
            const float by = n > 30 && n < 150 ? 0.005f : 0.0f;
            s.grip[2] -= by, s.palm[0][2] -= by, s.palm[1][2] -= by;
            s.palmVelocity[0][2] = -by * 72.0f;
            s.Frame();
            if (n < 200)
                continue;
            float drawn[3], push[3];
            const float room[3] = {s.palm[0][0] + s.handMove[0][0] + s.handCarried[0][0], s.palm[0][1], s.palm[0][2] + s.handMove[0][2] + s.handCarried[0][2]};
            s.ToWorld(room, drawn);
            worst = std::fmax(worst, Past(s.boxes[0], drawn) + 0.108f);
            solid::CarriedBy(s.world, 0, push);
            gun = std::fmax(gun, solid::Length(push)), most = std::fmax(most, std::fabs(s.handMove[0][2] + s.handCarried[0][2]));
        }
        Report("U4e", "a reload in a wall, a free hand beside the gun in it too", worst < 0.004f && gun > 0.35f && most <= gun + 0.01f && s.finite,
               "the gun drawn %.1f cm back, that hand %.1f cm, %.1f mm past the face at the most", gun * 100.0f, most * 100.0f, worst * 1000.0f);
    }
    // Walked and sprinted up to a wall, the rifle in one hand and in both: each hand on it stays on it, and none of it, hands and all, is in the wall as he stands there.
    for (const bool both : {false, true})
        for (const float speed : {1.5f, 5.5f}) {
            Sim s = aim(0.04f, 0.0f);
            s.words.gunHeld = solid::kGunHeld, s.words.handMost = solid::kHandMost, s.words.handHeld = solid::kHandHeld;
            s.smooth = true;
            if (both)
                s.held.front[0] = true, s.glove[0].free = false, s.glove[0].onGun = true, s.glove[0].onto = 1.0f;
            else
                s.palm[0][0] = -0.25f, s.palm[0][1] = 0.9f, s.palm[0][2] = 0.0f;  // (hanging by his side)
            const float ahead = 1.5f;
            s.boxes = {s.WallAhead(ahead, 0.0f)};
            float worst = -1.0f, going = -1.0f, off = 0.0f, hands = -1.0f, gone = 0.0f;
            for (int n = 0; n < 216; ++n) {
                s.walk[2] = gone < ahead + 0.60f ? -speed : 0.0f, gone -= s.walk[2] / s.hz;
                s.Frame();
                (s.walk[2] == 0.0f ? worst : going) = std::fmax(s.walk[2] == 0.0f ? worst : going, Past(s.boxes[0], s.drawnTip));
                for (int side = both ? 0 : 1; side < 2; ++side) {
                    // (A glove eased onto the gun is on the drawn gun already; what it's moved by besides is off its place.)
                    off = std::fmax(off, solid::Length(s.handMove[side]));
                    const float room[3] = {s.palm[side][0] + s.move[0] + s.handMove[side][0], s.palm[side][1] + s.move[1] + s.handMove[side][1], s.palm[side][2] + s.move[2] + s.handMove[side][2]};
                    float at[3];
                    s.ToWorld(room, at);
                    hands = std::fmax(hands, Past(s.boxes[0], at) + 0.108f);
                }
            }
            char what[100];
            std::snprintf(what, sizeof(what), "%s up to a wall, the rifle in %s", speed > 5 ? "sprinting" : "walking", both ? "both hands" : "one hand");
            Report("U8", what, worst < 0.004f && going < 0.085f && hands < 0.004f && off < 0.0002f && s.moved && s.finite,
                   "standing at it the muzzle %.1f mm past its face, on the way %.1f; the hands on it %.1f mm at the most, %.2f mm off their places on it; moved %.1f cm", worst * 1000.0f, going * 1000.0f, hands * 1000.0f, off * 1000.0f, solid::Length(s.move) * 100.0f);
        }
    // Down the sights beside a wall, on his way along it: the barrel 6 cm off it, not moved at all; turned into it, back as far as the eye lets it and down past that, steady.
    for (const float degrees : {0.0f, 30.0f})
        for (const float speed : {1.5f, 5.5f}) {
            Sim s = Standing(72.0f, 2);
            s.smooth = true, s.noise = 0.0005f, s.aligned = 1.0f, s.roomToEyes = 0.05f, s.parts = s.haveUnder = true;
            s.way[0] = std::sin(degrees * kDeg), s.way[2] = -std::cos(degrees * kDeg);
            Box wall;
            wall.half[0] = 0.1f, wall.half[1] = 2.0f, wall.half[2] = 30.0f, wall.entity = 7;
            wall.at[0] = static_cast<float>(s.body[0]) + s.grip[0] + (degrees > 0.0f ? 0.28f : 0.06f) + 0.1f, wall.at[1] = static_cast<float>(s.body[1]) + 1.3f, wall.at[2] = static_cast<float>(s.body[2]);
            s.boxes = {wall};
            s.walk[2] = -speed;
            s.Run(0.7f);
            float step = 0.0f, least = 1.0f, most = 0.0f, in_ = -1.0f, was[3];
            std::memcpy(was, s.move, sizeof(was));
            for (int n = 0; n < 216; ++n) {
                s.Frame();
                step = std::fmax(step, solid::Apart(was, s.move)), least = std::fmin(least, solid::Length(s.move)), most = std::fmax(most, solid::Length(s.move));
                in_ = std::fmax(in_, s.drawnTip[0] - (wall.at[0] - 0.1f));
                std::memcpy(was, s.move, sizeof(was));
            }
            char what[100];
            std::snprintf(what, sizeof(what), "down the sights beside a wall, %s, the barrel %s", speed > 5 ? "sprinting" : "walking", degrees > 0.0f ? "30 degrees into it" : "along it");
            Report("U9", what, in_ < 0.004f && step < 0.005f && (degrees > 0.0f ? least > 0.05f : most == 0.0f) && s.finite, "%.1f mm past its face at the most; moved %.1f to %.1f cm, no more than %.1f mm of it from one picture to the next", in_ * 1000.0f, least * 100.0f, most * 100.0f,
                   step * 1000.0f);
        }
    // The support hand taken off at a wall, held by it a while, put back; brought up from the side: no jump of the gun, nor of the glove.
    {
        Sim s = aim(0.03f, 0.07f);
        s.noise = 0.0f;
        s.held.front[0] = true, s.glove[0].free = false, s.glove[0].onGun = true;
        float onto = 1.0f, was[3] = {}, gun = 0.0f, step = 0.0f, gunStep = 0.0f, least = 1.0f;
        s.glove[0].onto = onto;
        s.Run(0.6f);
        for (int n = 0; n < 160; ++n) {
            const bool holds = n < 20 || n >= 90;
            s.held.front[0] = s.glove[0].onGun = holds;
            onto = solid::Within(onto + (holds ? 0.2f : -0.2f), 0.0f, 1.0f);
            s.glove[0].onto = onto, s.glove[0].free = !holds && onto == 0.0f;
            s.Frame();
            // (The glove as it's drawn: hands.cpp's blend onto the drawn gun, and what it's moved by.)
            float drawn[3];
            for (int i = 0; i < 3; ++i)
                drawn[i] = onto * s.move[i] + s.handMove[0][i];
            const float now = solid::Length(s.move);
            if (n)
                step = std::fmax(step, solid::Apart(drawn, was)), gunStep = std::fmax(gunStep, std::fabs(now - gun));
            std::memcpy(was, drawn, sizeof(was));
            gun = now, least = std::fmin(least, now);
        }
        // From 50 cm off to 5, 1 cm a frame.
        s = aim(0.50f, 0.07f);
        s.noise = 0.0f;
        s.Run(0.6f);
        float side = 0.0f, last = s.handMove[0][2];
        for (int n = 0; n < 45; ++n) {
            s.palm[0][0] += 0.01f, s.palmVelocity[0][0] = 0.72f;
            s.Frame();
            side = std::fmax(side, std::fabs(s.handMove[0][2] - last)), last = s.handMove[0][2];
            least = std::fmin(least, solid::Length(s.move));
        }
        Report("U5", "the support hand off the gun at a wall and on again", step < 0.001f && gunStep < 0.001f && least > 0.07f && side < 0.016f && last > 0.07f,
               "its glove moved %.2f mm by it in one frame at the most, the gun %.2f mm, never back in the wall (%.1f cm at the least); brought up to the gun from the side 1 cm a frame, eased in, %.1f mm a frame at the most", step * 1000.0f,
               gunStep * 1000.0f, least * 100.0f, side * 1000.0f);
    }
    // The gun resting on a desk by that hand; both at one wall, the hand's own push never on top of the gun's past what a hand may be moved.
    {
        float most = 0.0f, deep = -1.0f;
        for (int k = 0; k < 24; ++k) {
            Sim s = aim(0.05f + 0.01f * (k % 6), 0.02f + 0.02f * (k / 6));
            s.palm[0][2] -= 0.05f * (k % 5);
            for (int n = 0; n < 100; ++n) {
                s.Frame();
                most = std::fmax(most, solid::Length(s.handMove[0]));
                if (n > 24 && s.moved)
                    deep = std::fmax(deep, Past(s.boxes[0], s.drawnTip));
            }
        }
        Sim s = aim(0.12f, 0.0f);
        s.parts = true;
        s.boxes.clear();
        Box desk{};
        const float ahead[3] = {s.grip[0], s.grip[1], s.grip[2] - 0.55f};  // (before him, not under him: that would be his floor)
        s.ToWorld(ahead, desk.at);
        desk.half[0] = 1.5f, desk.half[1] = 0.3f, desk.half[2] = 0.6f, desk.entity = 5;
        desk.at[1] += -0.17f + 0.05f - 0.3f;  // (its magazine 5 cm in)
        s.palm[0][1] = s.grip[1] + 0.05f;
        s.boxes = {desk};
        s.Run(0.6f);
        const bool rests = s.world.rest.pushed > 0.04f && s.Deepest(desk) < 0.004f && OffTheGun(s, 0) < 0.0002f;
        Report("U6", "that hand at the wall too, and by a gun at rest on a desk", most <= solid::kHandMost + 1e-4f && deep < 0.0f && rests, "moved %.1f cm at the most in all (10); on the desk %.1f cm up, the hand with it %s", most * 100.0f,
               s.world.rest.pushed * 100.0f, rests ? "yes" : "NO");
    }
    // A fan with time for only some of its rays: which are lost goes round.
    {
        ground::FanAnswer back;
        ground::Segment next[ground::kFanMost] = {};
        const int n = 18, fit = 7;
        int since[ground::kFanMost] = {}, most = 0;
        for (int i = 0; i < n; ++i)
            next[i].tag = static_cast<uint8_t>(40 + i);
        const bool first = fanrules::First(back, next, n) == 0;
        for (int fan = 0; fan < 60; ++fan) {
            const int from = fanrules::First(back, next, n);
            back.n = n;
            for (int i = 0; i < n; ++i) {
                back.asked[i] = next[(from + i) % n];
                back.lost[i] = i >= fit;
                int& s = since[back.asked[i].tag - 40];
                s = back.lost[i] ? s + 1 : 0;
                most = std::max(most, s);
            }
        }
        for (bool& l : back.lost)
            l = false;
        const bool whole = fanrules::First(back, next, n) == 0;
        back.lost[2] = true, back.asked[2].tag = 200;  // (one not asked again)
        const bool gone = fanrules::First(back, next, n) == 0;
        Report("U7", "a fan with no time for all its rays", first && whole && gone && most <= 2, "7 of 18 fit: none left without an answer for more than %d fans running (2; the last eleven had none at all); all fit, the asker's order", most);
    }
}

// ---- W: the words ----
void RowsWords() {
    using namespace solidwords;
    const auto read = [](const char* text) { return Read(text); };
    const Words none = read("");
    const auto alone = [](const char* text) { return Read((std::string("solidgun 0\nsolidhands 0\n") + text).c_str()); };
    const bool off = none.on.gun && none.on.hands && !none.on.corners && !none.on.log && !none.test && solid::kGunByDefault && solid::kHandsByDefault;
    Report("W1", "no line, no file", off && none.on.gunMost == solid::kGunMost && none.on.restMost == solid::kRestMost && none.on.handMost == solid::kHandMost, "the gun and the hands on, the rest off, the numbers their own");
    const Words all = read("recoil 1\r\nsolidgun 1\r\n  solidhands 1\nsolidlog 1\r\n\tcornershots 1");
    Report("W2", "each on", all.on.gun && all.on.hands && all.on.corners && all.on.log && all.on.gunMost == solid::kGunMost, "with a CR, blanks before it, at the text's end");
    const Words numbers = read("solidgun 1 0.12 0\nsolidhands 1 0.05\n");
    Report("W3", "with their numbers", numbers.on.gunMost == 0.12f && numbers.on.restMost == 0.0f && numbers.on.handMost == 0.05f, "%.2f m, the rest %.2f, a hand %.2f", numbers.on.gunMost, numbers.on.restMost,
           numbers.on.handMost);
    const Words bad = read("solidgun 1 9 9\nsolidhands 1 -3\n");
    Report("W4", "numbers out of all bounds", bad.on.gunMost <= 0.40f && bad.on.restMost <= 0.15f && bad.on.handMost == solid::kHandMost, "%.2f, %.2f, %.2f", bad.on.gunMost, bad.on.restMost, bad.on.handMost);
    const Words zero = read("solidgun 1\nsolidgun 0\nsolidhands 0\ncornershots 0\nsolidlog 0\n");
    const Words commented = read("# solidgun 1\n// solidhands 1\nxsolidlog 1\nnocornershots 1\nsolidgunx 1\nsolid 1\n");
    Report("W5", "off, commented, inside another word", !zero.on.Any() && commented.on.gun && commented.on.hands && !commented.on.corners && !commented.on.log, "0 off (the last line of a word counts); a comment or another word leaves them as with no line");
    Report("W10", "the gun held as he walks", none.on.walk && solid::kWalkByDefault && !read("solidwalk 0\n").on.walk && read("solidwalk 1\n").on.walk && !alone("solidwalk 1").on.Any() && Taken("solidwalk 0"), "on with no line; 0 as before");
    const Words test = alone("cornertest 20 -5\n"), every = read("cornertest 20 0 all\n");
    const Words fast = read("cornertest 20 0 speed\n"), both = read("cornertest 20 0 all both\n");
    Report("W6", "the test of the shot's way", test.test && test.yaw == 20.0f && test.pitch == -5.0f && !test.everyPlace && every.everyPlace && !test.on.Any() && test.turnWay && !test.turnSpeed && every.turnWay &&
           !every.turnSpeed && fast.test && !fast.turnWay && fast.turnSpeed && !fast.everyPlace && both.turnWay && both.turnSpeed && both.everyPlace,
           "20 right, 5 down; and at every place; by the speed's own numbers, by both");
    Report("W9", "the floor he's on", none.on.floor && !alone("solidfloor 1").on.Any() && !read("solidgun 1\nsolidfloor 0\n").on.floor && Taken("solidfloor 0"), "on with no line, nothing by itself; 0 off");
    Report("W8", "soldiers", none.on.soldiers == 1 && !alone("solidsoldiers 2").on.Any() && read("solidsoldiers 2").on.soldiers == 2 && read("solidsoldiers 0\n").on.soldiers == 0 && read("solidsoldiers 7").on.soldiers == 2,
           "solid with no line, nothing by themselves; 0 never, 2 the bodies too");
    const bool taken = Taken("solidgun 1") && Taken("  solidhands 0 0.1") && Taken("cornershots 1\r") && Taken("solidlog") && Taken("cornertest 1 2") && !Taken("# solidgun 1") && !Taken("solidguns 1") && Taken("solidsoldiers 2") &&
                       !Taken("recoil 1") && !Taken("") && !Taken(nullptr);
    Report("W7", "the lines the reader passes over", taken, "its own words alone");
}

// ---- F: the time; everything off ----
void RowsTime() {
    {
        Sim s = Standing(72.0f, 2);
        s.words.gun = false;
        s.Run(0.2f);
        const uint64_t before = s.asked;
        Box wall = s.WallAhead(-0.05f, 0.0f);
        s.boxes = {wall};
        s.Run(1.0f);
        Report("F1", "everything off", s.asked == before && !s.moved && s.worstPush == 0.0f, "%llu rays asked, nothing moved", static_cast<unsigned long long>(s.asked - before));
        s.words.log = true;
        s.Run(1.0f);
        Report("F2", "solidlog alone", s.asked > before && !s.moved && s.world.gunDepth > 0.03f, "%llu rays asked in a second, nothing moved, the muzzle known to be %.1f cm in",
               static_cast<unsigned long long>(s.asked - before), s.world.gunDepth * 100.0f);
    }
    {
        Sim s = Standing(72.0f, 2);
        s.hands = s.words.hands = s.words.corners = true;
        s.hand[0].free = true;
        s.palm[0][0] = -0.2f, s.palm[0][1] = 1.3f, s.palm[0][2] = -0.3f;
        s.boxes = {s.WallAhead(-0.40f, 0.0f)};  // (too deep: the gun let go of, the wall between him and its muzzle)
        s.palmVelocity[0][2] = -0.5f;
        s.haveUnder = s.parts = true;
        s.Run(0.5f);
        const int asks = s.world.asks;
        solid::World w = s.world;
        solid::FrameIn in;
        const float home[3] = {};
        PoseOf(0, 0, home, in.headPose), PoseOf(0, 0, home, in.fromHead), PoseOf(0, 0, home, in.gunPose);
        in.seenFrom = in.headPose, in.seenOrigin = home, in.dt = 0.0139f, in.gun = true, in.gunId = 1, in.tip[2] = 0.78f, in.haveShotEye = true;
        float move[3], sum = 0.0f;
        constexpr int kRuns = 400, kTimes = 500;
        double each = 1e9;  // (the best of many short runs: another program's turn in the middle of one doesn't count)
        for (int run = 0; run < kRuns; ++run) {
            const auto from = std::chrono::steady_clock::now();
            for (int n = 0; n < kTimes; ++n) {
                in.now = 1000 + run * kTimes + n;
                solid::StepGun(w, s.words, in, nullptr, move);
                sum += move[0];
            }
            each = std::min(each, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count() / kTimes);
        }
        Report("F3", "a frame's step", each < 20.0 && asks >= 14 && asks <= ground::kFanMost && std::isfinite(sum), "%.2f us; %d rays asked with a wall between, a free hand and round corners on (%d at the most)", each, asks,
               ground::kFanMost);
    }
}

// ---- X: the wiring ----
bool Slurp(const char* relative, std::string& out) {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string base(path);
    for (int up = 0; up < 2; ++up)
        if (const size_t cut = base.find_last_of("\\/"); cut != std::string::npos)
            base.resize(cut);
    for (const std::string& at : {base + "\\" + relative, std::string(relative)}) {
        FILE* f = nullptr;
        if (fopen_s(&f, at.c_str(), "rb") != 0 || !f)
            continue;
        out.clear();
        char part[65536];
        for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
            out.append(part, n);
        std::fclose(f);
        out.erase(std::remove(out.begin(), out.end(), '\r'), out.end());
        return true;
    }
    return false;
}
bool Has(const std::string& s, const char* what) {
    return s.find(what) != std::string::npos;
}
bool InOrder(const std::string& s, std::initializer_list<const char*> parts) {
    size_t at = 0;
    for (const char* p : parts) {
        at = s.find(p, at);
        if (at == std::string::npos)
            return false;
        at += std::strlen(p);
    }
    return true;
}
std::string Body(const std::string& s, const char* start) {
    const size_t at = s.find(start);
    if (at == std::string::npos)
        return {};
    const size_t end = s.find("\n}\n", at);
    return s.substr(at, end == std::string::npos ? std::string::npos : end - at);
}

// ---- K: the things he named: sandbags, shelves, counters, containers, boxes, cars ----
struct Part {
    float x, wide, low, high, front, deep;  // its middle across, its width, from and to over his floor, how far ahead its front is, how deep it is
    int shapes;
};
struct Prop {
    const char* name;
    std::vector<Part> parts;
    float side, top;      // where a hand goes at its side (over his floor), its top there to be laid on (0: out of reach)
    float in = 0.25f;     // ... that far in from its front
};
// Ahead of him, its front this far on.
void Put(Sim& s, const std::vector<Part>& parts, float ahead, uint32_t entity = 40) {
    for (const Part& p : parts) {
        Box b{};
        const float middle[3] = {p.x, (p.low + p.high) * 0.5f, -(ahead + p.front + p.deep * 0.5f)};
        s.ToWorld(middle, b.at);
        b.half[0] = p.wide * 0.5f, b.half[1] = (p.high - p.low) * 0.5f, b.half[2] = p.deep * 0.5f;
        b.what = ground::kGroup, b.entity = entity, b.shapes = p.shapes;  // (a level's own props are one group: one entity for all of them)
        s.boxes.push_back(b);
    }
}
// The sizes are rounded ones of such things, not read from the game's files.
std::vector<Prop> Named() {
    const std::vector<Part> car = {{0, 4.4f, 0.0f, 1.55f, -0.06f, 1.92f, 2}, {0, 4.3f, 0.25f, 0.95f, 0.0f, 1.80f, 1}, {0.2f, 2.2f, 0.95f, 1.45f, 0.18f, 1.44f, 1}};
    return {{"sandbags", {{0, 1.6f, 0.0f, 1.05f, 0, 0.40f, 3}}, 0.8f, 1.05f, 0.2f},
            {"a shelf at a wall", {{0, 1.2f, 0.0f, 2.0f, 0, 0.28f, 3}, {0, 6.0f, 0.0f, 3.0f, 0.28f, 0.2f, 3}}, 1.35f, 0.0f},
            {"a counter", {{0, 2.4f, 0.0f, 1.0f, 0, 0.60f, 3}}, 0.8f, 1.0f},
            {"sandbags sunk 10 cm into a floor's slab", {{0, 1.6f, -0.10f, 0.85f, 0, 0.40f, 3}, {0, 9.0f, -0.3f, 0.0f, -2.0f, 6.0f, 3}}, 0.7f, 0.85f, 0.2f},
            {"a container", {{0, 6.0f, 0.0f, 2.6f, 0, 2.4f, 3}}, 1.3f, 0.0f},
            {"a box on a table", {{0, 1.8f, 0.0f, 0.75f, -0.06f, 0.8f, 3}, {0, 0.6f, 0.75f, 1.15f, 0.0f, 0.5f, 3}}, 0.95f, 1.15f},
            {"a car's side, its bonnet", car, 0.7f, 0.0f}};
}
void RowsKinds() {
    const auto ready = [](float high, float hz, int late) {
        Sim s;
        s.hz = hz, s.late = late;
        s.gun = false;
        s.hands = s.words.hands = true;
        s.hand[0].free = true;
        s.palm[0][0] = -0.2f, s.palm[0][1] = high, s.palm[0][2] = -0.20f;
        return s;
    };
    const float face = 0.45f;
    int row = 0;
    for (const Prop& prop : Named()) {
        // From the side: into it at 1 m/s and 5 cm in, two seconds there, the hand along it, then 12 cm in: as at any wall. Three clocks.
        float worst = -1.0f, after = -1.0f, flicker = 0.0f, top = -1.0f, wentAlong = 0.0f, gun = -1.0f;
        bool held = true, lies = true, stopped = true, none = true, back = true;
        for (const auto& [hz, late] : {std::pair{72.0f, 2}, {90.0f, 3}, {60.0f, 1}}) {
            Sim s = ready(prop.side, hz, late);
            Put(s, prop.parts, face);
            s.Run(1.0f);
            none = none && !s.handMoved[0];
            const float end = face - 0.108f + 0.05f;
            float was = 0.0f;
            const int frames = static_cast<int>(2.0f * hz);
            for (int n = 0; n < frames; ++n) {
                const float z = std::fmin(0.20f + 1.0f * n / hz, end);
                s.palmVelocity[0][2] = z < end ? -1.0f : 0.0f;
                s.palm[0][2] = -z;
                s.Frame();
                const float in = z + 0.108f - s.handMove[0][2] - face;
                worst = std::fmax(worst, in);
                if (n > frames / 2) {
                    after = std::fmax(after, in);
                    flicker = std::fmax(flicker, std::fabs(s.handMove[0][2] - was));
                }
                was = s.handMove[0][2];
            }
            held = held && s.handMoved[0];
            for (int n = 0; n < frames / 2; ++n) {  // (20 cm along it)
                s.palmVelocity[0][0] = 0.4f;
                s.palm[0][0] = -0.2f + 0.4f * n / hz;
                s.Frame();
                wentAlong = std::fmax(wentAlong, s.palm[0][2] * -1.0f + 0.108f - s.handMove[0][2] - face);
            }
            // Out again: free.
            s.palmVelocity[0][0] = 0.0f, s.palm[0][2] = -0.20f;
            s.Frame();
            back = back && !s.handMoved[0] && s.finite;
            if (prop.top > 0.0f) {  // laid on its top, 5 cm in
                Sim t = ready(prop.top + 0.12f, hz, late);
                t.words.floor = false;
                Put(t, prop.parts, face - prop.in - 0.05f);
                t.palm[0][2] = -face;
                t.Run(1.0f);
                const float lowest = prop.top + 0.015f - 0.05f;
                for (int n = 0; n < frames; ++n) {
                    const float y = std::fmax(prop.top + 0.12f - 0.4f * n / hz, lowest);
                    t.palmVelocity[0][1] = y > lowest ? -0.4f : 0.0f;
                    t.palm[0][1] = y;
                    t.Frame();
                    top = std::fmax(top, prop.top - (y - 0.015f + t.handMove[0][1]));
                }
                lies = lies && t.handMoved[0];
            }
            // The gun's muzzle 5 cm in.
            Sim g;
            g.hz = hz, g.late = late;
            g.words.gun = true;
            g.grip[1] = prop.side;
            g.Run(1.0f);
            float muzzle[3];
            g.ToRoom(g.realTip, muzzle);
            Put(g, prop.parts, -muzzle[2] - 0.05f);
            g.Run(1.0f);
            float tip[3];
            g.ToRoom(g.drawnTip, tip);
            gun = std::fmax(gun, -tip[2] - (-muzzle[2] - 0.05f));
            stopped = stopped && g.moved;
        }
        char name[8];
        std::snprintf(name, sizeof(name), "K%d", ++row);
        Report(name, prop.name, none && held && worst < 0.004f && after < 0.003f && flicker < 0.004f && wentAlong < 0.004f && back && lies && top < 0.004f && stopped && gun < 0.0f,
               "a hand at its side at 1 m/s: %.1f mm in at the most, %.1f once there, along it %.1f, %.1f mm a frame at the most; %s; the gun %s, %.1f cm before it", worst * 1000.0f, after * 1000.0f, wentAlong * 1000.0f,
               flicker * 1000.0f, prop.top > 0.0f ? (lies ? "laid on its top it lies there" : "laid on its top: NOT held") : "its top out of reach", stopped ? "stops" : "goes IN", gun * -100.0f);
    }
    // The car by its own detail shape: the bonnet where it is, not the coarse box over it; in at the window's opening unhindered; its roof.
    {
        const std::vector<Part> car = {{0, 4.4f, 0.0f, 1.55f, -0.06f, 1.92f, 2}, {-1.2f, 1.6f, 0.25f, 0.95f, 0.0f, 1.80f, 1}, {0.6f, 2.0f, 0.25f, 0.90f, 0.0f, 1.80f, 1}, {0.6f, 2.0f, 1.38f, 1.45f, 0.18f, 1.44f, 1}};
        const auto onto = [&](float x, float high, float& in) {
            Sim s = ready(high + 0.15f, 72.0f, 2);
            s.words.floor = false;
            s.palm[0][0] = 0.0f;
            std::vector<Part> parts = car;
            for (Part& p : parts)
                p.x -= x;
            Put(s, parts, 0.05f);
            s.palm[0][2] = -0.45f;  // (its wrist within the arm's length)
            s.Run(1.0f);
            for (int n = 0; n < 144; ++n) {
                s.palmVelocity[0][1] = n < 27 ? -0.4f : 0.0f;
                s.palm[0][1] = std::fmax(high + 0.15f - 0.4f * n / 72.0f, high);
                s.Frame();
            }
            in = high - (s.palm[0][1] - 0.015f + s.handMove[0][1]);
            return s.handMoved[0];
        };
        float bonnet = 1.0f, roof = 1.0f;
        const bool onBonnet = onto(-1.2f, 0.95f, bonnet), onRoof = onto(0.6f, 1.45f, roof);
        Sim s = ready(1.15f, 72.0f, 2);
        std::vector<Part> parts = car;
        for (Part& p : parts)
            p.x -= 0.6f;
        s.palm[0][0] = 0.0f;
        Put(s, parts, 0.30f);
        int moved = 0;
        for (int n = 0; n < 200; ++n) {
            s.palmVelocity[0][2] = n < 100 ? -0.5f : 0.0f;
            s.palm[0][2] = -std::fmin(0.10f + 0.5f * n / 72.0f, 0.60f);
            s.Frame();
            moved += s.handMoved[0];
        }
        Report("K12", "a car by its own shape", onBonnet && onRoof && std::fabs(bonnet) < 0.004f && std::fabs(roof) < 0.004f && moved == 0,
               "the bonnet %.1f mm in, the roof %.1f; in at the open window: moved in %d of 200 frames (the coarse box is over all of it)", bonnet * 1000.0f, roof * 1000.0f, moved);
    }
    // Stairs under a ramp of the coarse shapes: a hand lies on the step.
    {
        // Stairs of 17 cm: the coarse ramp over their noses, the hand let down onto a step's middle.
        Sim s = ready(1.10f, 72.0f, 2);
        s.words.floor = false;
        s.palm[0][2] = -0.5f;
        std::vector<Part> steps;
        for (int k = 0; k < 6; ++k)
            steps.push_back({0, 1.6f, 0.0f, 0.60f + 0.17f * k, 0.29f * k, 0.29f, 1});
        Put(s, steps, 0.0f);
        Box ramp{};
        ramp.pitch = std::atan2(0.17f, 0.29f);
        float axis[3][3];
        Axes(ramp, axis);
        const float nose[3] = {0.0f, 0.60f + 0.17f, -0.29f};
        s.ToWorld(nose, ramp.at);
        ramp.half[0] = 0.8f, ramp.half[1] = 0.5f, ramp.half[2] = 2.0f;
        for (int i = 0; i < 3; ++i)
            ramp.at[i] -= axis[1][i] * 0.5f;
        ramp.what = ground::kGroup, ramp.entity = 40, ramp.shapes = 2;
        s.boxes.push_back(ramp);
        s.palm[0][0] = 0.0f;
        s.palm[0][2] = -0.29f * 1.5f;
        s.Run(1.0f);
        const float step = 0.77f;
        for (int n = 0; n < 144; ++n) {
            s.palmVelocity[0][1] = n < 57 ? -0.4f : 0.0f;
            s.palm[0][1] = std::fmax(1.10f - 0.4f * n / 72.0f, step - 0.02f);
            s.Frame();
        }
        const float on = s.palm[0][1] - 0.015f + s.handMove[0][1] - step;
        Report("K8", "stairs under a ramp", s.handMoved[0] && std::fabs(on) < 0.004f, "on a step, %.1f mm off it", on * 1000.0f);
    }
}

// ---- V: cars, part by part, by their own shapes: parked, burnt out, creeping, driving past, and the one he sits in ----
// How far a glove's in a box (its spheres'), as it's drawn.
float InBox(const Sim& s, int side, const Box& b) {
    float worst = -1.0f, axis[3][3], headPose[12], moved[3];
    Axes(b, axis);
    PoseOf(s.headYaw, s.headPitch, s.head, headPose);
    solid::Turn(headPose, s.handMove[side], moved);
    for (int k = 0; k < 6; ++k) {
        const float room[3] = {s.palm[side][0] + 0.02f * (k % 3 - 1) + moved[0], s.palm[side][1] + moved[1], s.palm[side][2] - (k < 3 ? 0.0f : 0.10f) + moved[2]};
        float at[3], out = 0.0f, in = -9.0f;
        s.ToWorld(room, at);
        for (int j = 0; j < 3; ++j)
            at[j] -= b.at[j];
        for (int a = 0; a < 3; ++a) {
            const float d = std::fabs(Dot(at, axis[a])) - b.half[a];
            out += d > 0.0f ? d * d : 0.0f, in = std::fmax(in, d);
        }
        worst = std::fmax(worst, (k < 3 ? 0.015f : 0.008f) - (in > 0.0f ? std::sqrt(out) : in));
    }
    return worst;
}
float InCar(const Sim& s, int side) {
    float worst = -1.0f;
    for (const Box& b : s.boxes)
        if (b.shapes & 1)
            worst = std::fmax(worst, InBox(s, side, b));
    return worst;
}
// A car beside him, its side this far on, along x; its place there: its middle this far to the right. Its doors under the sill, the bonnet and the boot, two
// pillars, the roof, a wheel standing 2 cm out, a door open towards him; over it all the hull people run into. Rounded sizes, none read from the game's files.
void PutCar(Sim& s, float x, float ahead, ground::What what, bool door, uint32_t entity = 900) {
    const std::vector<Part> parts = {{0, 4.4f, 0.0f, 1.50f, -0.06f, 1.92f, 2},      {0, 4.3f, 0.22f, 0.92f, 0.0f, 1.80f, 1},      {-0.55f, 0.08f, 0.92f, 1.38f, 0.10f, 0.08f, 1},
                                     {0.55f, 0.08f, 0.92f, 1.38f, 0.10f, 0.08f, 1}, {0.1f, 2.0f, 1.38f, 1.45f, 0.10f, 1.60f, 1}, {-1.35f, 0.62f, 0.0f, 0.62f, -0.02f, 0.22f, 1}};
    const size_t first = s.boxes.size();
    std::vector<Part> at = parts;
    for (Part& p : at)
        p.x += x;
    Put(s, at, ahead, entity);
    if (door) {  // hung at the front pillar, 90 degrees open: a sheet standing out at him
        Put(s, {{x + 0.62f, 0.07f, 0.35f, 0.92f, -0.85f, 0.85f, 1}}, ahead, entity);
    }
    for (size_t i = first; i < s.boxes.size(); ++i)
        s.boxes[i].what = what;
}
void RowsCars() {
    struct Try {
        const char* name;
        float car, ahead;   // the car's middle to the right, its side ahead
        float from[3], to[3];
        bool door, free;    // (free: nothing there to stop a hand)
    };
    // Each ends 5 cm in (the fingers' ends 10.8 cm before the palm, its underside 1.5 cm under it).
    const Try tries[] = {
        {"its side", 0.2f, 0.45f, {-0.2f, 0.75f, -0.15f}, {-0.2f, 0.75f, -0.392f}, false, false},
        {"a wheel", 1.15f, 0.40f, {-0.2f, 0.50f, -0.05f}, {-0.2f, 0.50f, -0.322f}, false, false},
        {"its bonnet", 1.35f, 0.15f, {-0.2f, 1.10f, -0.35f}, {-0.2f, 0.885f, -0.35f}, false, false},
        {"its roof", -0.1f, 0.10f, {-0.1f, 1.62f, -0.42f}, {-0.1f, 1.415f, -0.42f}, false, false},
        {"a pillar", 0.35f, 0.35f, {-0.2f, 1.15f, -0.15f}, {-0.2f, 1.15f, -0.392f}, false, false},
        {"an open door", -0.62f, 0.95f, {-0.25f, 0.75f, -0.30f}, {-0.02f, 0.75f, -0.30f}, true, false},
        {"in at the open window", -0.2f, 0.25f, {-0.2f, 1.15f, -0.10f}, {-0.2f, 1.15f, -0.48f}, false, true},
        {"the seat behind an open door", -0.35f, 0.70f, {-0.2f, 1.15f, -0.10f}, {-0.2f, 1.15f, -0.48f}, true, true},
    };
    struct Sort {
        const char* name;
        ground::What what;
    };
    const Sort sorts[] = {{"one that can be driven", ground::kMoving}, {"a burnt-out one", ground::kStatic}, {"one of the level's own", ground::kGroup}, {"one that breaks", ground::kBreakable}};
    for (int k = 0; k < 4; ++k) {
        char said[512] = {};
        int m = 0;
        bool pass = true;
        for (const Try& c : tries) {
            float worst = -1.0f, jump = 0.0f, was[3] = {};
            int moved = 0, frames = 0;
            bool held = true, back = true;
            for (const auto& [hz, late] : {std::pair{72.0f, 2}, {90.0f, 3}}) {
                Sim s;
                s.hz = hz, s.late = late;
                s.gun = false;
                s.hands = s.words.hands = true;
                s.words.floor = false;
                s.hand[0].free = true;
                std::memcpy(s.palm[0], c.from, sizeof(c.from));
                PutCar(s, c.car, c.ahead, sorts[k].what, c.door);
                s.Run(1.0f);
                const float way[3] = {c.to[0] - c.from[0], c.to[1] - c.from[1], c.to[2] - c.from[2]}, whole = solid::Length(way);
                std::memset(was, 0, sizeof(was));
                for (int n = 0; n < static_cast<int>(2.0f * hz); ++n) {
                    const float gone = std::fmin(0.6f * n / hz, whole);
                    for (int i = 0; i < 3; ++i)
                        s.palm[0][i] = c.from[i] + way[i] * gone / whole, s.palmVelocity[0][i] = gone < whole ? way[i] / whole * 0.6f : 0.0f;
                    s.Frame();
                    worst = std::fmax(worst, InCar(s, 0));
                    moved += s.handMoved[0];
                    ++frames;
                    if (n)
                        jump = std::fmax(jump, solid::Apart(was, s.handMove[0]));
                    std::memcpy(was, s.handMove[0], sizeof(was));
                }
                held = held && s.handMoved[0];
                std::memcpy(s.palm[0], c.from, sizeof(c.from));
                s.Run(0.15f);
                back = back && !s.handMoved[0] && s.finite;
            }
            const bool good = back && (c.free ? moved == 0 : held && worst < 0.004f && jump < 0.012f);
            pass = pass && good;
            m += std::snprintf(said + m, sizeof(said) - m, "%s%s%s %.1f", m ? ", " : "", good ? "" : "NOT ", c.name, c.free ? static_cast<float>(moved) : worst * 1000.0f);
        }
        char id[8];
        std::snprintf(id, sizeof(id), "V%d", k + 1);
        Report(id, sorts[k].name, pass, "mm in at the most (the two free ways: frames moved): %s", said);
    }
    // Creeping (0.3 m/s): with a hand on its side, along it and away from him; at him, the hand before it all the way.
    {
        const auto creep = [&](float vx, float vz, float seconds, float& worst, float& most, float& jump) {
            Sim s;
            s.gun = false;
            s.hands = s.words.hands = true;
            s.words.floor = false;
            s.hand[0].free = true;
            const float in[3] = {-0.2f, 0.75f, -0.372f};
            std::memcpy(s.palm[0], in, sizeof(in));
            s.palm[0][2] = -0.15f;
            PutCar(s, 0.2f, 0.45f, ground::kMoving, false);
            s.Run(1.0f);
            for (int n = 0; n < 72; ++n) {
                s.palm[0][2] = -std::fmin(0.15f + 0.5f * n / 72.0f, 0.372f);
                s.Frame();
            }
            float a[3], b[3], velocity[3];
            const float none[3] = {0, 0, 0}, go[3] = {vx, 0, vz};
            s.ToWorld(none, a), s.ToWorld(go, b);
            for (int i = 0; i < 3; ++i)
                velocity[i] = b[i] - a[i];
            for (Box& box : s.boxes)
                std::memcpy(box.velocity, velocity, sizeof(velocity));
            worst = -1.0f, most = jump = 0.0f;
            float was[3];
            std::memcpy(was, s.handMove[0], sizeof(was));
            int last = -1;
            for (int n = 0; n < static_cast<int>(seconds * 72.0f); ++n) {
                s.Frame();
                if (s.handMoved[0]) {
                    last = n;
                    worst = std::fmax(worst, InCar(s, 0));
                    jump = std::fmax(jump, solid::Apart(was, s.handMove[0]));
                }
                most = std::fmax(most, solid::Length(s.handMove[0]));
                std::memcpy(was, s.handMove[0], sizeof(was));
            }
            return last;
        };
        float w1, m1, j1, w2, m2, j2, w3, m3, j3;
        const int along = creep(0.3f, 0.0f, 2.0f, w1, m1, j1), off = creep(0.0f, -0.3f, 2.0f, w2, m2, j2), at = creep(0.0f, 0.3f, 0.62f, w3, m3, j3);  // (then it's over him)
        Report("V5", "one creeping, a hand on its side", along == 143 && w1 < 0.004f && j1 < 0.006f && off < 14 && at == 43 && w3 < 0.012f && m3 > 0.17f && j3 < 0.020f,
               "0.3 m/s along: held all the while, %.1f mm in, %.1f mm a frame; away: free after %d frames; at him: pushed %.1f cm, %.1f mm in, then free (frame %d)", w1 * 1000.0f, j1 * 1000.0f, off + 1, m3 * 100.0f,
               w3 * 1000.0f, at + 1);
    }
    // Driving past, its side 3 cm nearer than the hand's fingers' ends: 2, 6, 15 m/s. Nothing that shakes: how often it's taken and let go.
    {
        char said[256] = {};
        int m = 0;
        bool pass = true;
        for (const float speed : {2.0f, 6.0f, 15.0f}) {
            Sim s;
            s.gun = false;
            s.hands = s.words.hands = true;
            s.words.floor = false;
            s.hand[0].free = true;
            s.palm[0][0] = -0.2f, s.palm[0][1] = 0.75f, s.palm[0][2] = -0.372f;
            PutCar(s, -2.2f - speed, 0.45f, ground::kMoving, false);
            float a[3], b[3];
            const float none[3] = {0, 0, 0}, go[3] = {speed, 0, 0};
            s.ToWorld(none, a), s.ToWorld(go, b);
            for (Box& box : s.boxes)
                for (int i = 0; i < 3; ++i)
                    box.velocity[i] = b[i] - a[i];
            int changes = 0;
            bool was = false;
            float most = 0.0f;
            for (int n = 0; n < static_cast<int>((2.0f + 6.0f / speed) * 72.0f); ++n) {
                s.Frame();
                changes += s.handMoved[0] != was;
                was = s.handMoved[0];
                most = std::fmax(most, solid::Length(s.handMove[0]));
            }
            pass = pass && changes <= 2 && !was && s.finite && most < 0.05f;
            m += std::snprintf(said + m, sizeof(said) - m, "%s%.0f m/s: taken and let go %d times, %.1f cm at the most", m ? "; " : "", speed, changes, most * 100.0f);
        }
        Report("V6", "one driving past", pass, "%s", said);
    }
    // The one he sits in: its doors and roof all round him, nothing moved; out of it, as any other.
    {
        Sim s;
        s.words.gun = s.words.hands = s.hands = true;
        s.hand[0].free = true;
        s.palm[0][0] = -0.2f, s.palm[0][1] = 0.75f, s.palm[0][2] = -0.392f;
        PutCar(s, 0.2f, 0.45f, ground::kMoving, false);
        s.shut = solid::Why::kSeat;
        int moved = 0;
        for (int n = 0; n < 144; ++n) {
            s.Frame();
            moved += s.handMoved[0] || s.moved;
        }
        const uint64_t asked = s.asked;
        s.shut = solid::Why::kHolds;
        s.palm[0][2] = -0.20f;
        s.Run(1.0f);
        s.palm[0][2] = -0.392f;
        s.Run(0.5f);
        Report("V7", "the one he sits in", moved == 0 && s.handMoved[0], "in the seat: moved in %d of 144 frames, %llu rays; out of it and beside it: %s", moved, static_cast<unsigned long long>(asked), s.handMoved[0] ? "held" : "NOT held");
    }
}

// The game's own cars: their detail shapes as triangles, read out of its files (docs/research/solid-world.md, "Cars"; not in the repository: build\survey\cars).
// He stands beside each, 0.45 m off whatever is there (and crouches for what's low: his arm is no longer than 0.55 m), and lays a hand and the gun's muzzle 5 cm into it at every 35 cm of its side at six heights, and a
// hand on it from above. Left there a second: how far in what's drawn is, by straight rays of the same shape. "solidtest cars": each place not held is said.
bool g_sayCars = false;
bool ReadCar(const char* name, std::vector<float>& corners) {
    std::string text;
    if (!Slurp((std::string("build/survey/cars/") + name + ".txt").c_str(), text))
        return false;
    const char* at = text.c_str();
    char* end = nullptr;
    const long n = std::strtol(at, &end, 10);
    for (long i = 0; i < n * 9; ++i) {
        at = end;
        corners.push_back(std::strtof(at, &end));
        if (end == at)
            return false;
    }
    return n > 0;
}
void RowsRealCars() {
    const std::pair<const char*, const char*> cars[] = {{"parked_01", "a small car, parked"},          {"doors_open_01", "the same with a door open"}, {"burnt_out_01", "the same burnt out"},
                                                        {"parked_02", "an old saloon"},                {"parked_03", "a saloon"},                       {"van", "a van"}};
    int row = 7;
    for (const auto& [file, name] : cars) {
        char id[8];
        std::snprintf(id, sizeof(id), "V%d", ++row);
        std::vector<float> corners;
        if (!ReadCar(file, corners)) {
            std::printf("skip  %-4s %s: its shape isn't in build\\survey\\cars\n", id, name);
            continue;
        }
        float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9};
        for (size_t i = 0; i < corners.size(); ++i)
            lo[i % 3] = std::fmin(lo[i % 3], corners[i]), hi[i % 3] = std::fmax(hi[i % 3], corners[i]);
        // The car's place -> the room's: its right side at him (its x his -z, its length across him), what's near (x, y, z of the room) alone.
        const auto put = [&](Sim& s, float across, float ahead) {
            s.tris.clear();
            for (size_t i = 0; i < corners.size(); i += 9) {
                float room[3][3];
                bool near_ = false;
                float low[3] = {9, 9, 9}, high[3] = {-9, -9, -9};
                for (int k = 0; k < 3; ++k) {
                    room[k][0] = across - corners[i + 3 * k + 2], room[k][1] = corners[i + 3 * k + 1], room[k][2] = corners[i + 3 * k] - ahead;
                    for (int j = 0; j < 3; ++j)
                        low[j] = std::fmin(low[j], room[k][j]), high[j] = std::fmax(high[j], room[k][j]);
                }
                near_ = low[0] < 0.5f && high[0] > -0.9f && low[2] < 0.6f && high[2] > -2.0f;
                if (!near_)
                    continue;
                float w[3][3];
                for (int k = 0; k < 3; ++k)
                    s.ToWorld(room[k], w[k]);
                Tri t;
                for (int j = 0; j < 3; ++j)
                    t.a[j] = w[0][j], t.e1[j] = w[1][j] - w[0][j], t.e2[j] = w[2][j] - w[0][j];
                t.n[0] = t.e1[1] * t.e2[2] - t.e1[2] * t.e2[1], t.n[1] = t.e1[2] * t.e2[0] - t.e1[0] * t.e2[2], t.n[2] = t.e1[0] * t.e2[1] - t.e1[1] * t.e2[0];
                const float n = solid::Length(t.n);
                if (n < 1e-9f)
                    continue;
                for (float& c : t.n)
                    c /= n;
                s.tris.push_back(t);
            }
        };
        // Straight from (room) a towards b: how far to the car, -1 nothing.
        const auto straight = [](const Sim& s, const float* a, const float* b) {
            float from[3], to[3];
            s.ToWorld(a, from), s.ToWorld(b, to);
            ground::SweepHit h;
            const float way[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
            return CastTris(s.tris, from, to, h) ? h.along * solid::Length(way) : -1.0f;
        };
        // How far the drawn hand is in, along the way it went.
        const auto deep = [&](const Sim& s, const float* way) {
            float worst = -1.0f, headPose[12], moved[3];
            PoseOf(s.headYaw, s.headPitch, s.head, headPose);
            solid::Turn(headPose, s.handMove[0], moved);
            for (int k = 0; k < 6; ++k) {
                const float r = k < 3 ? 0.015f : 0.008f, c[3] = {s.palm[0][0] + 0.02f * (k % 3 - 1) + moved[0], s.palm[0][1] + moved[1], s.palm[0][2] - (k < 3 ? 0.0f : 0.10f) + moved[2]};
                float a[3], b[3];
                for (int i = 0; i < 3; ++i)
                    a[i] = c[i] - way[i] * 0.12f, b[i] = c[i] + way[i] * r;
                const float whole = straight(s, a, b);
                worst = std::fmax(worst, whole < 0.0f ? -1.0f : 0.12f + r - whole);
            }
            return worst;
        };
        int tried = 0, held = 0, well = 0, gunTried = 0, gunHeld = 0, topTried = 0, topHeld = 0, topWell = 0;
        float worst = -1.0f, worstAt[2] = {}, gunWorst = -1.0f, gunAt[2] = {}, topWorst = -1.0f, topAt[2] = {};
        const auto fresh = [] {
            Sim s;
            s.gun = false;
            s.hands = s.words.hands = true;
            s.words.floor = false;
            s.hand[0].free = true;
            return s;
        };
        for (float z = lo[2] + 0.25f; z < hi[2] - 0.2f; z += 0.35f)
            for (const float y : {0.35f, 0.55f, 0.75f, 0.95f, 1.10f, 1.25f}) {
                Sim s = fresh();
                const float x = -0.2f;
                put(s, x + z, hi[0] + 0.2f);
                float a[3] = {x, y, 0.3f}, b[3] = {x, y, -1.6f};
                const float to = straight(s, a, b);
                if (to < 0.0f || to > 0.3f + 0.2f + 0.6f)
                    continue;
                const float shift = 0.45f - (to - 0.3f);  // (the car set so that what's there is 0.45 m ahead)
                if (0.2f + shift < 0.12f)
                    continue;  // (too far in for one who stands beside it: through a wheel's arch)
                put(s, x + z, hi[0] + 0.2f + shift);
                const float end = 0.45f - 0.108f + 0.05f;
                s.palm[0][0] = x, s.palm[0][1] = y, s.palm[0][2] = -0.12f;
                s.shoulderHigh = std::fmin(1.4f, y + 0.35f);
                s.Run(0.4f);
                for (int n = 0; n < 72; ++n) {
                    const float at = std::fmin(0.12f + 0.8f * n / 72.0f, end);
                    s.palm[0][2] = -at, s.palmVelocity[0][2] = at < end ? -0.8f : 0.0f;
                    s.Frame();
                }
                const float way[3] = {0, 0, -1};
                const float in = deep(s, way);
                ++tried, held += s.handMoved[0], well += s.handMoved[0] && in < 0.008f;
                const auto say = [&](const Sim& w, const char* what, float how) {
                    const solid::Contact& c = w.world.hands[0];
                    std::printf("      %s %.2f along, %.2f high: %s, %.1f mm in, pushed %.1f cm, latched %d;", what, z, y, solid::WhyText(c.why), how * 1000.0f, c.pushed * 100.0f, c.latched);
                    for (const int t : {solid::kPalm0, solid::kAhead0, solid::kKeep0})
                        if (const solid::Ray& r = w.world.rays[t]; r.hit) {
                            float at[3], n[3];
                            const float to_[3] = {r.point[0] + r.normal[0], r.point[1] + r.normal[1], r.point[2] + r.normal[2]};
                            w.ToRoom(r.point, at), w.ToRoom(to_, n);
                            std::printf(" ray %d at %.2f %.2f %.2f facing %.2f %.2f %.2f", t, at[0], at[1], at[2], n[0] - at[0], n[1] - at[1], n[2] - at[2]);
                        }
                    std::printf("\n");
                };
                if (g_sayCars && !(s.handMoved[0] && in < 0.008f))
                    say(s, "side", in);
                if (in > worst)
                    worst = in, worstAt[0] = z, worstAt[1] = y;
                // The gun's muzzle there.
                Sim g;
                g.words.gun = true, g.words.floor = false;
                g.grip[1] = y;
                g.Run(0.4f);
                float muzzle[3];
                g.ToRoom(g.realTip, muzzle);
                put(g, muzzle[0] + z, hi[0] + 0.2f);
                float ga[3] = {muzzle[0], muzzle[1], 0.3f}, gb[3] = {muzzle[0], muzzle[1], -1.6f};
                const float gunTo = straight(g, ga, gb);
                if (gunTo < 0.0f || gunTo > 0.80f)
                    continue;  // (35 cm of the barrel past the car's side at the most)
                put(g, muzzle[0] + z, hi[0] + 0.2f + (0.3f - gunTo - muzzle[2] - 0.05f));
                g.Run(0.6f);
                float tip[3];
                g.ToRoom(g.drawnTip, tip);
                float ta[3] = {tip[0], tip[1], tip[2] + 0.12f};
                const float past = straight(g, ta, tip);
                ++gunTried, gunHeld += g.moved && past < 0.0f;
                const float gunIn = past < 0.0f ? -1.0f : 0.12f - past;
                if (g_sayCars && !(g.moved && past < 0.0f))
                    std::printf("      gun %.2f along, %.2f high: %s, %.1f mm in, pushed %.1f cm\n", z, y, solid::WhyText(g.world.gun.why), gunIn * 1000.0f, g.world.gun.pushed * 100.0f);
                if (gunIn > gunWorst)
                    gunWorst = gunIn, gunAt[0] = z, gunAt[1] = y;
            }
        // From above, in reach of his arm from its side: bonnet, roof, boot.
        for (float z = lo[2] + 0.25f; z < hi[2] - 0.2f; z += 0.35f)
            for (const float in_ : {0.20f, 0.38f}) {
                Sim s = fresh();
                const float x = -0.2f, zAt = -0.50f;
                put(s, x + z, hi[0] - in_ - zAt);
                float a[3] = {x, 2.6f, zAt}, b[3] = {x, 0.1f, zAt};
                const float to = straight(s, a, b);
                const float top = 2.6f - to;
                float wa[3], wb[3];
                ground::SweepHit down;
                s.ToWorld(a, wa), s.ToWorld(b, wb);
                CastTris(s.tris, wa, wb, down);
                float fa[3] = {x, 2.6f, zAt - 0.10f}, fb[3] = {x, 0.1f, zAt - 0.10f};
                const float tips = 2.6f - straight(s, fa, fb);
                if (to < 0.0f || top < 0.75f || top > 1.55f || down.normal[1] < 0.8f || std::fabs(tips - top) > 0.05f)
                    continue;  // (out of reach, or no place to lay a hand flat: a window's slope, a sill)
                s.palm[0][0] = x, s.palm[0][1] = top + 0.12f, s.palm[0][2] = zAt;
                s.shoulderHigh = std::fmin(1.4f, top + 0.35f);
                s.Run(0.4f);
                const float lowest = top + 0.015f - 0.04f;
                for (int n = 0; n < 72; ++n) {
                    const float at = std::fmax(top + 0.12f - 0.4f * n / 72.0f, lowest);
                    s.palm[0][1] = at, s.palmVelocity[0][1] = at > lowest ? -0.4f : 0.0f;
                    s.Frame();
                }
                const float way[3] = {0, -1, 0};
                const float in = deep(s, way);
                ++topTried, topHeld += s.handMoved[0], topWell += s.handMoved[0] && in < 0.008f;
                if (g_sayCars && !(s.handMoved[0] && in < 0.008f))
                    std::printf("      top %.2f along, %.2f in, %.2f high: %s, %.1f mm in, pushed %.1f cm, latched %d, facing %.2f\n", z, in_, top, solid::WhyText(s.world.hands[0].why), in * 1000.0f, s.world.hands[0].pushed * 100.0f,
                                s.world.hands[0].latched, down.normal[1]);
                if (in > topWorst)
                    topWorst = in, topAt[0] = z, topAt[1] = in_;
            }
        Report(id, name, tried > 3 && well >= tried * 9 / 10 && gunTried > 2 && gunHeld >= gunTried * 9 / 10 && topWell + 2 >= topTried,
               "%zu triangles, %.2f m long: a hand at its side held at %d of %d places, under 8 mm in at %d (the worst %.0f mm, %.2f m along, %.2f high); from above %d of %d, %d (%.0f mm, %.2f along, %.2f in); the gun's muzzle kept out at %d of "
               "%d (%.0f mm, %.2f along, %.2f high)",
               corners.size() / 9, hi[2] - lo[2], held, tried, well, worst * 1000.0f, worstAt[0], worstAt[1], topHeld, topTried, topWell, topWorst * 1000.0f, topAt[0], topAt[1], gunHeld, gunTried, gunWorst * 1000.0f, gunAt[0], gunAt[1]);
    }
}

void RowsWiring() {
    std::string hands, skin, ground, recoil, ammo, run, hold;
    if (!Slurp("src\\hands.cpp", hands) || !Slurp("src\\skin.cpp", skin) || !Slurp("src\\ground.cpp", ground) || !Slurp("src\\recoilrun.cpp", recoil) || !Slurp("src\\ammo.cpp", ammo) ||
        !Slurp("src\\solidrun.cpp", run) || !Slurp("src\\solidhold.h", hold)) {
        Report("X1", "the sources read", false, "src\\hands.cpp, skin.cpp, ground.cpp, recoilrun.cpp, ammo.cpp, solidrun.cpp or solidhold.h NOT FOUND");
        return;
    }
    Report("X1", "hands.cpp: the gun after its kick, before the gloves ride it",
           InOrder(hands, {"const recoil::Output& k = recoilrun::Step(kin);", "if (k.active && inHand) {", "solidrun::Any() && SolidGun(t, kin, inHand, drawn,", "g_kicked = kin.pose;",
                           "// Onto the handguard and off it over a few frames"}) &&
               Has(Body(hands, "bool SolidGun(const skin::HandTargets& t"), "const bool moved = solidrun::Gun(in, move);"),
           "the push after the kick, asked with Any alone while it's off; what judges the hands reads the unpushed gun (g_kicked)");
    Report("X2", "hands.cpp: the hands before the arms are solved from them",
           InOrder(hands, {"bool solidLifts = solidrun::Any() &&", "SolidHands(t, fromHead, toView,", "PlaceForearms(t, fromHead, toView, standInLeft, haveRigLeft ? rigLeft : nullptr);"}) &&
               InOrder(Body(hands, "bool SolidHands(skin::HandTargets& t"), {"!g_busyWasBy[s]", "!grenades::Holding(s)", "h.holds = !h.free && !h.onGun && !t.gearCarry", "solidrun::Hands(in, moved, move, lift);", "t.leftPose[i * 4 + 3] += move[0][i]"}) &&
               InOrder(run, {"solidhold::Give(own,", "solid::StepHand(", "if (moved[side] && !in[side].free) {", "lift[1 + side][i] += move[side][i], move[side][i] = 0.0f;", "solid::GoWithGun(g_world, both[side], move[side])"}) &&
               Has(hold, "q.free = (h.free || (h.holds && q.share > 0.0f)) && q.drawn;"),
           "each free glove moved, then its arm; one with something in it by the lift alone, so what it holds goes with it and what judges it reads where it is");
    Report("X9", "hands.cpp: the lift onto the floor in what goes to the draws alone",
           InOrder(hands, {"SolidLift(t, solidLift, 1.0f, false);", "PlaceForearms(t, fromHead, toView, standInLeft,", "PlaceBareForearms(t, fromHead, toView,", "SolidLift(t, solidLift, -1.0f, false);",
                           "StepLoose(t, t.gun,", "PublishAim(t, head, aim,", "KnifeStrikeStep(t, headPose);", "SolidLift(t, solidLift, 1.0f, true,", "skin::SetHands(handed ? &t : nullptr);"}),
           "on round the arms' solving, off again for everything that judges the hands, on once more last of all");
    const std::string gun = Body(hands, "bool SolidGun(const skin::HandTargets& t"), both = Body(hands, "bool SolidHands(skin::HandTargets& t");
    Report("X10", "hands.cpp: which hand is on the gun, and which has nothing to do",
           InOrder(gun, {"const bool gun = inHand && !BareHands();", "in.inHand = gun && kin.pose != 3;", "solidhold::AtGun({gun, g_freeOn && kin.pose != 3,", "g_rightSeen && !who.on[1] ? g_rightPalm : nullptr;", "in.idle[s] = !g_busyWasBy[s] && reload::HandleSide() != s &&"}) &&
               !Has(gun, "g_freeOn && g_rightSeen") && InOrder(both, {"const bool bare = BareHands();", "bare ? !g_holdsNow[s]", "h.onto = "}) &&
               InOrder(hands, {"(!t.gun || free || standInLeft || BareHands()),", "BareHands() || (g_rightBlend == 0.0f && (!t.gun || rightFree)), solidLift);"}) &&
               InOrder(run, {"solidhold::Near(false,", "solidhold::Near(true, in.pose, in.profile->boxMin, in.profile->boxMax, in.away, in.on, in.idle, in.busy);", "f.beside = g_beside.most;", "f.gunShut = solid::Why::kReload;"}),
           "the right as the left, a gun in hand or none; with the knife or nothing up, both hands their own");
    const std::string shot = Body(skin, "bool ShotStart(const skin::HandTargets& t");
    Report("X3", "skin.cpp: the shot's start", InOrder(shot, {"TransformPoint(seen, point, d);", "solidrun::ShotFrom(seen, point, t.seenEye, d);", "const float cp = std::cos(pitch);"}),
           "in ShotStart itself, so for every gun's");
    const std::string reader = Body(skin, "void ReadWeaponSelection() {");
    Report("X4", "skin.cpp: the words", InOrder(reader, {"solidrun::ReadWords(\"\");", "solidrun::ReadWords(text);", "for (char* line = text; line && *line;) {", "if (solidrun::Taken(line)) {"}),
           "read whole before the loop cuts the text; their lines passed over first; off with no file");
    Report("X5", "skin.cpp: the frame's tick and the scatter", Has(Body(skin, "void Update() {"), "solidrun::Tick();") && Has(Body(skin, "void HoldSpread(bool oneHand) {"), "solidrun::Blind()"),
           "Tick in Update, Blind in HoldSpread");
    Report("X6", "recoilrun.cpp untouched by it", !Has(recoil, "solidrun"), "no call there (its own test links without it)");
    const std::string thread = Body(ground, "void OnGameThread(uintptr_t lists, uintptr_t level) {");
    Report("X7", "ground.cpp: the fan beside the queue",
           InOrder(thread, {"g_fanWaiting.load", "n = TakeLocked(todo, GetTickCount64());", "TakeFanLocked(fan", "if (!n && !fan.n)", "done[cast] = CastBoth(world, todo[cast]);", "g_inFan = true;", "CastFan(world, fan, fanned);", "g_inFan = false;"}) &&
               InOrder(Body(ground, "void Faulted(const Cast& c) {"), {"if (g_inFan && !c.stackLost) {", "g_fanFaults.fetch_add(1", "return;", "g_dead.store(true"}) &&
               InOrder(Body(ground, "uint32_t AskFan(const Segment* segments, int n) {"), {"g_fanFaults.load(std::memory_order_relaxed) >= fanrules::kMostFaults", "std::lock_guard lock(g_mutex);", "fanrules::First(g_fanBack, segments, n)"}) &&
               Has(Body(ground, "void ForgetLocked() {"), "g_fanAsked = FanAsked{};"),
           "the queue's rays first, then the fan's; both forgotten with the level; its faults its own; what it had no time for first the next time");
    const char* const straightened = "if (read)\n                            solidrun::Straighten(place, there);\n                        const bool startNone";
    const bool readers = InOrder(skin, {straightened, "solidrun::WriteWay(place, there, t.gunSeen,", straightened, "solidrun::WriteWay(place, there, t.launcherSeen,"}) &&
                         InOrder(ammo, {"float StepBullets(", "solidrun::Straighten(fire + bulletspeed::kShotAt, shot);", "bulletspeed::Decide(row, shot, factor)"});
    Report("X8", "every reader of a shot's way through Straighten", readers, "both bullets' writers in skin.cpp, ammo.cpp's speed; each way written after its start");
}

}  // namespace

int main(int argc, char** argv) {
    g_sayCars = argc > 1 && std::strcmp(argv[1], "cars") == 0;
    std::printf("solidtest: the solid world (src/solid.h) in a made-up one\n");
    RowsGun();
    RowsNone();
    RowsHard();
    RowsStill();
    RowsThings();
    RowsBad();
    RowsEye();
    RowsShot();
    RowsHands();
    RowsRest();
    RowsKinds();
    RowsCars();
    RowsRealCars();
    RowsFloor();
    RowsHold();
    RowsWay();
    RowsWords();
    RowsTime();
    RowsWiring();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
