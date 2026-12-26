#pragma once
// A made-up world for a hand laid on things (tools/palmflattest.cpp, tools/palmflatview.cpp): walls, floors, desks, pipes, a bonnet, a wall of small uneven
// triangles, each with its exact distance and an exact cast; the game's fan of rays with its answers one to three frames late; and a player's hand moved
// along a path, given to src/palmflat.h frame by frame as src/palmflatrun.cpp does. Header only.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <random>
#include <string>
#include <vector>

#include "../src/loosefollow.h"
#include "../src/palmflat.h"
#include "palmskinfile.h"

namespace palmworld {

using palmflat::Add;
using palmflat::Cross;
using palmflat::Less;
using palmflat::Unit;
using solid::Dot;
using solid::Length;

struct Shape {
    enum Kind { kHalf, kBox, kPipe, kBall, kRough, kPillar } kind = kHalf;
    float at[3] = {}, n[3] = {0, 0, -1};  // the half space's face and the way out of it; a box's middle; a pipe's axis point and way; a ball's middle
    float half[3] = {}, yaw = 0.0f, tilt = 0.0f, radius = 0.0f;
    float velocity[3] = {};
    ground::What what = ground::kStatic;
    uint32_t entity = 1;
    int material = 7;
    int sides = 0;                 // a pillar's, upright and without end: each one's way out (x, z) and how far it stands from at
    float side[12][3] = {};
    // The rough one: a wall facing -z at at[2], of squares a tenth of a metre wide, each corner up to half[2] off it, cut in two triangles.
};
inline float Hash(int a, int b) {
    uint32_t h = static_cast<uint32_t>(a) * 374761393u + static_cast<uint32_t>(b) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>((h ^ (h >> 16)) & 0xFFFF) / 32767.5f - 1.0f;
}
struct World {
    std::vector<Shape> of;
    float seconds = 0.0f;  // (what moves has gone so long)
};
inline void BoxAxes(const Shape& s, float (*a)[3]) {
    const float c = std::cos(s.yaw), n = std::sin(s.yaw), ct = std::cos(s.tilt), st = std::sin(s.tilt);
    const float x[3] = {c, 0, -n}, y[3] = {n * st, ct, c * st}, z[3] = {n * ct, -st, c * ct};
    std::memcpy(a[0], x, 12), std::memcpy(a[1], y, 12), std::memcpy(a[2], z, 12);
}
// The rough wall's place and way out at x, y.
inline void Rough(const Shape& s, float x, float y, float& z, float* n) {
    constexpr float kCell = 0.1f;
    const int i = static_cast<int>(std::floor(x / kCell)), j = static_cast<int>(std::floor(y / kCell));
    const float u = x / kCell - static_cast<float>(i), v = y / kCell - static_cast<float>(j);
    const auto h = [&](int a, int b) { return s.at[2] + s.half[2] * Hash(i + a, j + b); };
    const float z00 = h(0, 0), z10 = h(1, 0), z01 = h(0, 1), z11 = h(1, 1);
    float dx, dy;
    if (u + v <= 1.0f)
        dx = z10 - z00, dy = z01 - z00, z = z00 + dx * u + dy * v;
    else
        dx = z11 - z01, dy = z11 - z10, z = z11 - dx * (1.0f - u) - dy * (1.0f - v);
    n[0] = dx / kCell, n[1] = dy / kCell, n[2] = -1.0f;
    Unit(n);
}
// How far a point is off a shape (negative in it).
inline float Off(const Shape& s, const float* q, float seconds) {
    float p[3];
    for (int i = 0; i < 3; ++i)
        p[i] = q[i] - s.velocity[i] * seconds;
    float d[3];
    Less(p, s.at, d);
    if (s.kind == Shape::kHalf)
        return Dot(d, s.n);
    if (s.kind == Shape::kBall)
        return Length(d) - s.radius;
    if (s.kind == Shape::kPipe) {
        Add(d, s.n, -Dot(d, s.n), d);
        return Length(d) - s.radius;
    }
    if (s.kind == Shape::kRough) {
        float z, n[3];
        Rough(s, p[0], p[1], z, n);
        return (z - p[2]) * -n[2];
    }
    if (s.kind == Shape::kPillar) {
        float in = -FLT_MAX;
        for (int i = 0; i < s.sides; ++i)
            in = std::fmax(in, d[0] * s.side[i][0] + d[2] * s.side[i][1] - s.side[i][2]);
        if (in <= 0.0f)
            return in;
        // (Out of it: the nearest of its corners and sides.)
        float least = FLT_MAX;
        for (int i = 0; i < s.sides; ++i) {
            const float *a = s.side[(i + s.sides - 1) % s.sides], *b = s.side[i], *c = s.side[(i + 1) % s.sides];
            const auto corner = [](const float* u, const float* v, float* o) {
                const float k = u[0] * v[1] - u[1] * v[0];
                o[0] = (u[2] * v[1] - v[2] * u[1]) / k, o[1] = (u[0] * v[2] - v[0] * u[2]) / k;
            };
            float p0[2], p1[2];
            corner(a, b, p0), corner(b, c, p1);
            const float w[2] = {p1[0] - p0[0], p1[1] - p0[1]}, l = w[0] * w[0] + w[1] * w[1];
            const float t = solid::Within(((d[0] - p0[0]) * w[0] + (d[2] - p0[1]) * w[1]) / l, 0.0f, 1.0f);
            least = std::fmin(least, std::hypot(d[0] - p0[0] - w[0] * t, d[2] - p0[1] - w[1] * t));
        }
        return least;
    }
    float a[3][3], out = 0.0f, in = -FLT_MAX;
    BoxAxes(s, a);
    for (int i = 0; i < 3; ++i) {
        const float e = std::fabs(Dot(d, a[i])) - s.half[i];
        out += e > 0.0f ? e * e : 0.0f;
        in = std::fmax(in, e);
    }
    return in > 0.0f ? std::sqrt(out) : in;
}
inline float Off(const World& w, const float* p) {
    float least = FLT_MAX;
    for (const Shape& s : w.of)
        least = std::fmin(least, Off(s, p, w.seconds));
    return least;
}
// The first face a segment goes into (from outside it).
inline bool Cast(const World& w, const float* from, const float* to, ground::SweepHit& hit) {
    float best = 2.0f;
    hit = ground::SweepHit{};
    float way[3];
    Less(to, from, way);
    for (const Shape& s : w.of) {
        float a[3];
        for (int i = 0; i < 3; ++i)
            a[i] = from[i] - s.velocity[i] * w.seconds;
        float t = 2.0f, n[3] = {};
        float d[3];
        Less(a, s.at, d);
        if (s.kind == Shape::kHalf) {
            const float v = Dot(way, s.n), h = Dot(d, s.n);
            if (h > 0.0f && v < 0.0f)
                t = -h / v, std::memcpy(n, s.n, 12);
        } else if (s.kind == Shape::kBall || s.kind == Shape::kPipe) {
            float p[3], v[3];
            std::memcpy(p, d, 12), std::memcpy(v, way, 12);
            if (s.kind == Shape::kPipe)
                Add(p, s.n, -Dot(p, s.n), p), Add(v, s.n, -Dot(v, s.n), v);
            const float A = Dot(v, v), B = Dot(p, v), C = Dot(p, p) - s.radius * s.radius, D = B * B - A * C;
            if (C > 0.0f && A > 1e-12f && D > 0.0f && B < 0.0f) {
                t = (-B - std::sqrt(D)) / A;
                Add(p, v, t, n);
                Unit(n);
            }
        } else if (s.kind == Shape::kRough) {
            float z, m[3];
            Rough(s, a[0], a[1], z, m);
            if (a[2] < z)
                for (int k = 1; k <= 400; ++k) {  // (small steps, then halved: enough for a test)
                    const float u = static_cast<float>(k) / 400.0f;
                    float q[3];
                    Add(a, way, u, q);
                    Rough(s, q[0], q[1], z, m);
                    if (q[2] >= z) {
                        float low = u - 1.0f / 400.0f, high = u;
                        for (int i = 0; i < 20; ++i) {
                            const float mid = 0.5f * (low + high);
                            Add(a, way, mid, q);
                            Rough(s, q[0], q[1], z, m);
                            (q[2] >= z ? high : low) = mid;
                        }
                        t = high;
                        std::memcpy(n, m, 12);
                        break;
                    }
                }
        } else if (s.kind == Shape::kPillar) {
            float enter = -FLT_MAX, leave = FLT_MAX;
            int side = 0;
            for (int i = 0; i < s.sides; ++i) {
                const float h = d[0] * s.side[i][0] + d[2] * s.side[i][1] - s.side[i][2], v = way[0] * s.side[i][0] + way[2] * s.side[i][1];
                if (std::fabs(v) < 1e-9f) {
                    if (h > 0.0f)
                        enter = 9.0f, leave = -9.0f;
                } else if (v < 0.0f) {
                    if (-h / v > enter)
                        enter = -h / v, side = i;
                } else {
                    leave = std::fmin(leave, -h / v);
                }
            }
            if (enter >= 0.0f && enter < leave)
                t = enter, n[0] = s.side[side][0], n[1] = 0.0f, n[2] = s.side[side][1];
        } else {
            float ax[3][3], enter = -FLT_MAX, leave = FLT_MAX;
            int side = 0;
            float sign = 1.0f;
            BoxAxes(s, ax);
            for (int i = 0; i < 3; ++i) {
                const float p = Dot(d, ax[i]), v = Dot(way, ax[i]);
                if (std::fabs(v) < 1e-9f) {
                    if (std::fabs(p) > s.half[i])
                        enter = 9.0f, leave = -9.0f;
                    continue;
                }
                const float t0 = (-(v > 0 ? 1.0f : -1.0f) * s.half[i] - p) / v, t1 = ((v > 0 ? 1.0f : -1.0f) * s.half[i] - p) / v;
                if (t0 > enter)
                    enter = t0, side = i, sign = v > 0 ? -1.0f : 1.0f;
                leave = std::fmin(leave, t1);
            }
            if (enter >= 0.0f && enter < leave) {
                t = enter;
                for (int i = 0; i < 3; ++i)
                    n[i] = ax[side][i] * sign;
            }
        }
        if (t >= 0.0f && t <= 1.0f && t < best) {
            best = t;
            hit.hit = true;
            hit.what = s.what, hit.entity = s.entity, hit.material = s.material;
            for (int i = 0; i < 3; ++i)
                hit.point[i] = from[i] + way[i] * t;
            std::memcpy(hit.normal, n, 12);
        }
    }
    return hit.hit;
}

inline Shape Half(float x, float y, float z, float nx, float ny, float nz) {
    Shape s;
    s.at[0] = x, s.at[1] = y, s.at[2] = z, s.n[0] = nx, s.n[1] = ny, s.n[2] = nz;
    Unit(s.n);
    return s;
}
inline Shape BoxAt(float x, float y, float z, float hx, float hy, float hz, float yaw = 0.0f, float tilt = 0.0f) {
    Shape s;
    s.kind = Shape::kBox;
    s.at[0] = x, s.at[1] = y, s.at[2] = z, s.half[0] = hx, s.half[1] = hy, s.half[2] = hz, s.yaw = yaw, s.tilt = tilt;
    return s;
}
// An upright pillar, round x, z: its sides' ways out (degrees from -z round towards +x, in turn) and how far each stands from there.
inline Shape Pillar(float x, float z, const std::vector<std::pair<float, float>>& sides) {
    Shape s;
    s.kind = Shape::kPillar;
    s.at[0] = x, s.at[1] = 0.0f, s.at[2] = z;
    for (const auto& a : sides) {
        const float r = a.first * palmflat::kDeg;
        s.side[s.sides][0] = std::sin(r), s.side[s.sides][1] = -std::cos(r), s.side[s.sides][2] = a.second;
        ++s.sides;
    }
    return s;
}
inline Shape Pipe(float x, float y, float z, float ax, float ay, float az, float radius) {
    Shape s = Half(x, y, z, ax, ay, az);
    s.kind = Shape::kPipe, s.radius = radius;
    return s;
}
inline Shape Ball(float x, float y, float z, float radius) {
    Shape s;
    s.kind = Shape::kBall, s.at[0] = x, s.at[1] = y, s.at[2] = z, s.radius = radius;
    return s;
}
inline Shape RoughWall(float z, float off) {
    Shape s;
    s.kind = Shape::kRough, s.at[2] = z, s.half[2] = off;
    return s;
}

// ---- The player's hand ----
struct RealHand {
    float palm[3] = {};         // the middle of the palm's skin (the world)
    float facing[3] = {0, 0, 1};  // out of the palm
    float fingers[3] = {0, 1, 0};  // the way the fingers point
    float velocity[3] = {};
    float bones[handpose::kBones][12] = {};
};
// The glove's place for it (a right hand's with the mirror in it).
inline void GloveOf(const RealHand& r, const palmflat::Skin& skin, bool right, float* glove) {
    const palmflat::Rig& rig = palmflat::TheRig();
    float b0[3], b1[3], b2[3], w0[3], w1[3], w2[3];
    std::memcpy(b0, skin.down, 12);
    Less(rig.joint[2][3], rig.joint[2][0], b1);
    Add(b1, b0, -Dot(b1, b0), b1);
    Unit(b1);
    Cross(b0, b1, b2);
    std::memcpy(w0, r.facing, 12);
    Unit(w0);
    Add(r.fingers, w0, -Dot(r.fingers, w0), w1);
    Unit(w1);
    Cross(w0, w1, w2);
    if (right)
        for (float& v : w2)
            v = -v;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            glove[i * 4 + j] = w0[i] * b0[j] + w1[i] * b1[j] + w2[i] * b2[j];
    float c[3];
    solid::Turn(glove, skin.centre, c);
    for (int i = 0; i < 3; ++i)
        glove[i * 4 + 3] = r.palm[i] - c[i];
}
inline void Relaxed(RealHand& r, float curl = 0.0f, float open = 0.0f, int straight = -1) {
    handpose::Fingers f;
    for (int i = 0; i < 4; ++i)
        f.curl[i] = i + 1 == straight ? 0.0f : curl, f.open[i] = open;
    f.thumb = curl;
    f.spread = 0.7f;
    handpose::Pose(f, 1.0f, r.bones);
}

// ---- The run: the game's frames ----
struct Frame {
    palmflat::HandIn in;
    palmflat::HandOut out;
    float glove[12];  // as drawn
    float bones[handpose::kBones][12];
};
// Whether the hands of the runs from here on slide (palmslide.h), or are as before that ("handslide 0").
inline bool& SlidesNow() {
    static bool on = palmslide::kOnByDefault;
    return on;
}
struct Player {
    World world;
    palmflat::Hand hand;
    const palmflat::Skin* skin = &palmflat::kSkins[0];
    bool right = false;
    bool open = true;
    float plain[3] = {};     // what the solid world alone would move it by
    bool slides = SlidesNow();  // weapon.txt "handslide"
    bool beside = false;     // ... beside the gun
    bool ownRays = true;     // the solid world's rays with it (the shoulder through the palm; where it's going)
    float dt = 1.0f / 72.0f;
    int late = 2;            // an answer's frames
    int rays = 4;            // the most of its own a frame
    double ms = 100000.0;
    int origin[3] = {0, 0, 0};
    float shoulder[3] = {0.0f, 0.15f, -0.45f};  // against the palm, unless it's set
    bool fixedShoulder = false;
    bool hisFloor = false;   // the floor he's on, as the solid world has it (its height here, its way up): the hand lifted onto it by its lowest skin
    float floorAt[3] = {}, floorUp[3] = {0, 1, 0};
    bool moving = false;
    float deepMost = palmflat::kDeepMost;
    bool thumbLies = false;
    const loosethings::Known* loose = nullptr;  // small things the game moves (weapon.txt "loosegrab 1")
    struct Cast_ {
        ground::Segment asked;
        ground::SweepHit hit;
        unsigned long long at;
        int left;
        int solidRay;
    };
    std::deque<Cast_> flying;
    solid::Ray seen[2];
    double spent = 0.0, worst = 0.0;
    long long frames = 0;
    std::function<double()> clock;
    std::function<void()> on;  // the world goes on: after a frame's answers, before its hand

    void Go(const RealHand& real, Frame& f) {
        ms += static_cast<double>(dt) * 1000.0;
        const unsigned long long now = static_cast<unsigned long long>(ms);
        for (auto it = flying.begin(); it != flying.end();) {
            if (--it->left > 0) {
                ++it;
                continue;
            }
            if (it->solidRay >= 0) {
                solid::Ray& r = seen[it->solidRay];
                r = solid::Ray{};
                r.have = true, r.at = it->at;
                std::memcpy(r.from, it->asked.from, 12);
                float way[3];
                Less(it->asked.to, it->asked.from, way);
                if (it->hit.hit && solid::Stops(it->hit.what, it->hit.normal, way)) {
                    r.hit = true, r.what = it->hit.what, r.material = it->hit.material;
                    std::memcpy(r.point, it->hit.point, 12), std::memcpy(r.normal, it->hit.normal, 12);
                }
            } else {
                if (it->hit.hit)
                    loosethings::Later(loose, it->hit.entity, it->at, it->hit.point, it->hit.normal);
                palmflat::Answer(hand, right ? 1 : 0, it->asked, it->hit, false, it->at);
            }
            it = flying.erase(it);
        }
        if (on)
            on();
        palmflat::HandIn& in = f.in;
        in = palmflat::HandIn{};
        in.open = open;
        GloveOf(real, *skin, right, in.glove);
        in.bones = real.bones;
        in.thumbLies = thumbLies;
        in.loose = loose;
        std::memcpy(in.velocity, real.velocity, 12);
        in.haveShoulder = true;
        for (int i = 0; i < 3; ++i)
            in.shoulder[i] = fixedShoulder ? shoulder[i] : real.palm[i] + shoulder[i];
        in.skin = skin;
        in.dt = dt, in.now = now;
        std::memcpy(in.origin, origin, sizeof(in.origin));
        in.moving = moving;
        in.deepMost = deepMost;
        if (!slides || beside)  // (with it the hold is its own; but what holds it beside the gun it goes with)
            std::memcpy(in.plain, plain, 12);
        if (hisFloor) {
            in.haveFloor = true;
            std::memcpy(in.floorUp, floorUp, 12);
            float low = 0.0f, d[3];
            for (int i = 0; i < skin->count; ++i) {
                float q[3], x[3];
                palmflat::Skinned(skin->points[i], in.bones, q);
                solid::Place(in.glove, q, x);
                Less(x, floorAt, d);
                low = std::fmin(low, Dot(d, floorUp) / floorUp[1]);
            }
            in.lift = low < -0.002f ? 0.002f - low : 0.0f;
            Less(real.palm, floorAt, d);
            std::memcpy(in.floorAt, real.palm, 12);
            in.floorAt[1] -= Dot(d, floorUp) / floorUp[1];
        }
        for (int k = 0; k < 2; ++k)
            if (ownRays && seen[k].have && now <= seen[k].at + 100)
                in.seen[k] = seen[k];
        const double t0 = clock ? clock() : 0.0;
        in.slides = slides;
        for (solid::Ray* r : {&in.seen[0], &in.seen[1], &in.keep})
            loosefollow::Seen(loose, in.origin, *r);
        loosefollow::Take(loose, hand);
        palmflat::Frame(hand, in, f.out);
        ground::Segment ask[ground::kFanMost];
        const int n = palmflat::Ask(hand, in, right ? 1 : 0, ask, 0, ground::kFanMost, palmflat::Rays(hand, in, rays < 4));
        if (clock) {
            const double t = clock() - t0;
            spent += t, worst = std::fmax(worst, t), ++frames;
        }
        for (int i = 0; i < n; ++i) {
            Cast_ c;
            c.asked = ask[i], c.at = now, c.left = late, c.solidRay = -1;
            float from[3], to[3];  // (this world's own places are less the origin, as the hand's are; what's asked and answered isn't)
            for (int k = 0; k < 3; ++k)
                from[k] = ask[i].from[k] - static_cast<float>(origin[k]), to[k] = ask[i].to[k] - static_cast<float>(origin[k]);
            if (Cast(world, from, to, c.hit))
                for (int k = 0; k < 3; ++k)
                    c.hit.point[k] += static_cast<float>(origin[k]);
            flying.push_back(c);
        }
        if (ownRays) {
            // (solid.h's StepHand: from the shoulder through the palm to as far on as the glove reaches and a little; where it's going, as far.)
            float palm[3], way[3], onward = 0.0f;
            std::memcpy(palm, real.palm, 12);
            palm[1] += in.lift;
            Less(palm, in.shoulder, way);
            Unit(way);
            for (int i = 0; i < skin->count; i += 3) {
                float q[3], x[3], d[3];
                palmflat::Skinned(skin->points[i], in.bones, q);
                solid::Place(in.glove, q, x);
                Less(x, real.palm, d);
                onward = std::fmax(onward, Dot(d, way));
            }
            onward = std::fmin(onward + solid::kHandPast, 0.30f);
            const float speed = Length(real.velocity), reach = std::fmin(speed * dt * solid::kLeadFrames, 2.0f * solid::kLeadMost) + std::fmax(onward, solid::kHandPast);
            for (int k = 0; k < 2; ++k) {
                Cast_ c;
                if (k == 1 && !(speed > 0.1f))
                    continue;
                for (int i = 0; i < 3; ++i) {
                    c.asked.from[i] = k == 0 ? in.shoulder[i] : palm[i];
                    c.asked.to[i] = palm[i] + (k == 0 ? way[i] * onward : real.velocity[i] / speed * reach);
                }
                c.at = now, c.left = late, c.solidRay = k;
                Cast(world, c.asked.from, c.asked.to, c.hit);
                flying.push_back(c);
            }
        }
        std::memcpy(f.glove, f.out.set ? f.out.glove : in.glove, sizeof(f.glove));
        if (!f.out.set)
            f.glove[7] += in.lift;
        std::memcpy(f.bones, f.out.set ? f.out.bones : real.bones, sizeof(f.bones));
        world.seconds += dt;
    }
};

// Each part's own nearness to the world by the skin's points: the most in (positive: metres in), each finger's nearest, the palm's.
struct Close {
    float deepest = 0.0f, palm = FLT_MAX, finger[5], part[5][4];
    int worstFinger = -1, worstPart = 0;
};
inline Close CloseOf(const World& w, const palmflat::Skin& skin, const float* glove, const float (*bones)[12]) {
    Close c;
    for (int f = 0; f < 5; ++f) {
        c.finger[f] = FLT_MAX;
        for (float& p : c.part[f])
            p = FLT_MAX;
    }
    for (int i = 0; i < skin.count; ++i) {
        const palmflat::SkinPoint& p = skin.points[i];
        float q[3], x[3];
        palmflat::Skinned(p, bones, q);
        solid::Place(glove, q, x);
        const float d = Off(w, x);
        if (-d > c.deepest)
            c.deepest = -d, c.worstFinger = p.finger, c.worstPart = p.part;
        if (p.finger < 0 || p.part == 0)
            c.palm = std::fmin(c.palm, d);
        if (p.finger >= 0) {
            c.part[p.finger][p.part] = std::fmin(c.part[p.finger][p.part], d);
            if (p.part > 0)
                c.finger[p.finger] = std::fmin(c.finger[p.finger], d);
        }
    }
    return c;
}

}  // namespace palmworld
