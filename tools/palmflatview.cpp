// Pictures of a hand laid on things by src/palmflat.h, by the software renderer the hold fits' pictures use: the game's own hands (tools/holdsweep/hand.h)
// brought to made-up walls, floors, desks and pipes (tools/palmworld.h) frame by frame as in the game, then drawn from four sides and the player's eye.
//   palmflatview <build folder> <out.bmp> <hand 0-5> [pose ...]     every pose named (all without), each a row: from behind the hand, its thumb's side, its
//                                                                   little finger's, past its fingertips, the player's eye; each finger its own colour
//   palmflatview <build folder> <out.bmp> sheet                     the owner's sheet: as it looks, the Marines' and Dima's, left and right
// (hand: 0 and 1 the Marines' gloves, left and right; 2 and 3 Dima's; 4 and 5 bare hands.) It says each pose's numbers by the hand's whole mesh.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "dimaview.h"
#include "handinmesh.h"
#include "holdsweep/hand.h"
#include "holdsweep/image.h"
#include "palmworld.h"

namespace {

using namespace palmworld;

struct Case {
    const char* name;
    const char* words;
    World world;
    RealHand from, to;       // the way there
    float shoulder[3];       // the world's
    float eye[3];            // the player's
    float normal[3];         // out of what it lies on (for the views)
    float curl = 0.0f, open = 0.0f;
    int straight = -1;       // a finger straight while the others are curled
    bool his = false;        // the floor he's on
    float away = 0.0f;       // ... and drawn back so far again, at half a metre a second: as it is on its way off
};

RealHand HandAt(float x, float y, float z, float fx, float fy, float fz, float ux, float uy, float uz) {
    RealHand r;
    r.palm[0] = x, r.palm[1] = y, r.palm[2] = z;
    r.facing[0] = fx, r.facing[1] = fy, r.facing[2] = fz;
    r.fingers[0] = ux, r.fingers[1] = uy, r.fingers[2] = uz;
    return r;
}

// (A left hand's; a right one's is the mirror image, the world's too.)
std::vector<Case> Cases() {
    std::vector<Case> all;
    const auto add = [&](const char* name, const char* words, RealHand from, RealHand to, std::vector<Shape> of, float nx, float ny, float nz) -> Case& {
        Case c;
        c.name = name, c.words = words, c.from = from, c.to = to;
        c.world.of = of;
        c.normal[0] = nx, c.normal[1] = ny, c.normal[2] = nz;
        const float s[3] = {0.02f, -0.02f, -0.42f}, e[3] = {-0.18f, 0.22f, -0.42f};
        std::memcpy(c.shoulder, s, 12), std::memcpy(c.eye, e, 12);
        all.push_back(c);
        return all.back();
    };
    const Shape wall = Half(0, 0, 0, 0, 0, -1);
    add("wall", "palm on a wall", HandAt(0, 0, -0.16f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f), HandAt(0, 0, 0.002f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f), {wall}, 0, 0, -1);
    add("pressed", "pressed hard", HandAt(0, 0, -0.16f, 0.1f, -0.2f, 0.95f, 0.15f, 1, 0.2f), HandAt(0, 0, 0.07f, 0.1f, -0.2f, 0.95f, 0.15f, 1, 0.2f), {wall}, 0, 0, -1);
    {
        Case& c = add("floor", "on the floor, prone", HandAt(0, 0.12f, 0.05f, 0.05f, -0.9f, 0.3f, 0.2f, 0.3f, 1), HandAt(0, -0.22f, 0.0f, 0.05f, -0.9f, 0.3f, 0.2f, 0.3f, 1),
                      {Half(0, 0, 0, 0, 1, 0)}, 0, 1, 0);
        const float s[3] = {0.05f, 0.20f, -0.38f}, e[3] = {-0.18f, 0.30f, -0.30f};
        std::memcpy(c.shoulder, s, 12), std::memcpy(c.eye, e, 12);
        c.his = true;
    }
    {
        Case& c = add("kneel", "on the floor, kneeling", HandAt(0, 0.12f, 0.0f, 0.05f, -0.9f, 0.4f, 0.1f, 0.3f, 1), HandAt(0, -0.10f, 0.0f, 0.05f, -0.9f, 0.4f, 0.1f, 0.3f, 1), {Half(0, 0, 0, 0, 1, 0)}, 0, 1, 0);
        const float s[3] = {0.08f, 0.46f, -0.30f}, e[3] = {-0.18f, 0.62f, -0.26f};
        std::memcpy(c.shoulder, s, 12), std::memcpy(c.eye, e, 12);
        c.his = true;
    }
    {
        Case& c = add("door", "a car door, its window edge", HandAt(0, -0.045f, -0.16f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f), HandAt(0, -0.045f, 0.002f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f),
                      {BoxAt(0, -0.40f, 0.03f, 0.6f, 0.42f, 0.03f)}, 0, 0, -1);
        const float e[3] = {-0.18f, 0.30f, -0.40f};
        std::memcpy(c.eye, e, 12);
        c.world.of[0].what = ground::kMoving;
    }
    {
        Case& c = add("sandbag", "on a sandbag", HandAt(0, 0.12f, 0.0f, 0.05f, -0.97f, 0.15f, 0.1f, 0.1f, 1), HandAt(0, -0.004f, 0.0f, 0.05f, -0.97f, 0.15f, 0.1f, 0.1f, 1), {Pipe(0, -0.11f, 0, 1, 0, 0, 0.11f)}, 0, 1, 0);
        const float s[3] = {0.06f, 0.36f, -0.38f}, e[3] = {-0.18f, 0.55f, -0.30f};
        std::memcpy(c.shoulder, s, 12), std::memcpy(c.eye, e, 12);
    }
    add("away", "coming away from the wall", HandAt(0, 0, -0.16f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f), HandAt(0, 0, 0.002f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f), {wall}, 0, 0, -1).away = 0.05f;
    {
        Case& c = add("desk", "over the edge of a desk", HandAt(0, 0.12f, -0.045f, 0.0f, -1.0f, 0.15f, 0.1f, 0.1f, 1), HandAt(0, -0.004f, -0.045f, 0.0f, -1.0f, 0.15f, 0.1f, 0.1f, 1),
                      {BoxAt(0, -0.03f, -0.5f, 0.6f, 0.03f, 0.5f)}, 0, 1, 0);
        const float s[3] = {0.06f, 0.36f, -0.38f}, e[3] = {-0.18f, 0.55f, -0.30f};
        std::memcpy(c.shoulder, s, 12), std::memcpy(c.eye, e, 12);
    }
    {
        Case& c = add("bonnet", "on a car bonnet", HandAt(0, 0.12f, 0.0f, 0.05f, -0.95f, 0.25f, 0.2f, 0.25f, 1), HandAt(0, -0.01f, 0.0f, 0.05f, -0.95f, 0.25f, 0.2f, 0.25f, 1),
                      {Ball(0.05f, -0.8f, 0.1f, 0.8f)}, 0, 1, 0);
        const float s[3] = {0.06f, 0.36f, -0.38f}, e[3] = {-0.18f, 0.55f, -0.30f};
        std::memcpy(c.shoulder, s, 12), std::memcpy(c.eye, e, 12);
        c.world.of[0].what = ground::kMoving;
    }
    // (Not at it yet: the tracked hand as it is.)
    add("before", "before the touch", HandAt(0, 0, -0.16f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f), HandAt(0, 0, -0.10f, 0.12f, -0.28f, 0.95f, -0.1f, 1, 0.3f), {wall}, 0, 0, -1);
    for (const char* name : {"bonnet", "desk"}) {
        Case c;
        for (const Case& x : all)
            if (std::strcmp(x.name, name) == 0)
                c = x;
        c.name = name[0] == 'b' ? "beforebonnet" : "beforedesk", c.words = "before the touch";
        c.to.palm[1] = 0.10f;
        all.push_back(c);
    }
    add("tips", "fingertips first", HandAt(0, 0, -0.24f, 0.1f, -0.97f, 0.1f, 0.05f, 0.12f, 1), HandAt(0, 0, -0.090f, 0.1f, -0.97f, 0.1f, 0.05f, 0.12f, 1), {wall}, 0, 0, -1);
    {
        Case& c = add("fist", "a fist on its knuckles", HandAt(0, 0, -0.24f, 0.3f, -0.95f, 0.0f, 0.05f, 0.05f, 1), HandAt(0, 0, -0.045f, 0.3f, -0.95f, 0.0f, 0.05f, 0.05f, 1), {wall}, 0, 0, -1);
        c.curl = 1.0f;
    }
    {
        Case& c = add("point", "a finger pointed at it", HandAt(0, 0, -0.26f, 0.3f, -0.95f, 0.1f, 0.05f, 0.1f, 1), HandAt(0, 0, -0.115f, 0.3f, -0.95f, 0.1f, 0.05f, 0.1f, 1), {wall}, 0, 0, -1);
        c.curl = 1.0f, c.straight = 1;
    }
    add("pipe", "on a thick pipe", HandAt(0, 0, -0.17f, 0.1f, -0.1f, 0.98f, 1.0f, 0.1f, 0.0f), HandAt(0, 0, 0.004f, 0.1f, -0.1f, 0.98f, 1.0f, 0.1f, 0.0f), {Pipe(0, 0, 0.09f, 0, 1, 0, 0.09f)}, 0, 0, -1);
    add("corner", "into a corner", HandAt(0, 0, -0.14f, 0.1f, -0.2f, 0.95f, 0.1f, 1, 0.2f), HandAt(0, 0, 0.004f, 0.1f, -0.2f, 0.95f, 0.1f, 1, 0.2f), {wall, Half(0, 0.13f, 0, 0, -1, 0)}, 0, 0, -1);
    add("back", "the back of the hand", HandAt(0, 0, -0.2f, 0.1f, 0.1f, -1, 0.1f, 1, 0.1f), HandAt(0, 0, 0.0f, 0.1f, 0.1f, -1, 0.1f, 1, 0.1f), {wall}, 0, 0, -1);
    add("frame", "fingertips brushing a door frame", HandAt(0.0f, 0, -0.02f, -0.1f, -0.95f, 0.0f, -1, 0.05f, 0.0f), HandAt(0.0f, 0, 0.10f, -0.1f, -0.95f, 0.0f, -1, 0.05f, 0.0f),
        {BoxAt(-0.27f, 0, 0.36f, 0.12f, 1.0f, 0.24f)}, 0, 0, -1);
    return all;
}

struct Drawn {
    Case c;
    Frame frame;
    palmflat::Hand hand;
    std::vector<float> at, normal;
    armik::Result arm;                       // solved from the hand as drawn, a right one's in the mirror
    float hand12[12] = {}, shoulder[3] = {};  // ... from these
    float apart = 0.0f;                      // the hand's wrist and the forearm's end
};

// The case run: a second there and half a one held; a right hand's mirrored.
Drawn Run(const Case& given, const HandMesh& mesh, int which) {
    Drawn d;
    d.c = given;
    const bool right = which % 2 == 1;
    Player p;
    p.right = right;
    p.skin = &palmflat::kSkins[which];
    p.fixedShoulder = true;
    p.hisFloor = given.his;
    p.world = given.world;
    if (right) {
        for (Shape& s : p.world.of)
            s.at[0] = -s.at[0], s.n[0] = -s.n[0], s.yaw = -s.yaw;
        for (RealHand* r : {&d.c.from, &d.c.to})
            r->palm[0] = -r->palm[0], r->facing[0] = -r->facing[0], r->fingers[0] = -r->fingers[0];
        d.c.shoulder[0] = -d.c.shoulder[0], d.c.eye[0] = -d.c.eye[0], d.c.normal[0] = -d.c.normal[0];
    }
    d.c.world = p.world;
    std::memcpy(p.shoulder, d.c.shoulder, 12);
    RealHand r = d.c.from;
    Relaxed(r, given.curl, given.open, given.straight);
    const int steps = 60;
    float was[3];
    std::memcpy(was, r.palm, 12);
    for (int i = 0; i <= steps + 40; ++i) {
        const float t = std::fmin(static_cast<float>(i) / steps, 1.0f), k = t * t * (3 - 2 * t);
        for (int a = 0; a < 3; ++a)
            r.palm[a] = d.c.from.palm[a] + (d.c.to.palm[a] - d.c.from.palm[a]) * k, r.velocity[a] = (r.palm[a] - was[a]) / p.dt;
        std::memcpy(was, r.palm, 12);
        p.Go(r, d.frame);
    }
    for (float gone = 0.0f; gone < given.away;) {
        const float step = 0.5f * p.dt;
        for (int a = 0; a < 3; ++a)
            r.velocity[a] = d.c.normal[a] * 0.5f, r.palm[a] += d.c.normal[a] * step;
        gone += step;
        p.Go(r, d.frame);
    }
    d.hand = p.hand;
    // The arm as hands.cpp has it solved; the glove's cuff goes with it (the bones 49, 48 and 47: the gloves' own 0, 4 and 5).
    std::memcpy(d.hand12, d.frame.glove, 48), std::memcpy(d.shoulder, d.c.shoulder, 12);
    if (right) {
        d.shoulder[0] = -d.shoulder[0];
        for (int k = 0; k < 4; ++k)
            d.hand12[k] = -d.hand12[k];
    }
    armik::Params params;
    params.flex = 100.0f, params.ext = 95.0f, params.radial = 45.0f, params.ulnar = 60.0f;
    params.share[0] = 0.5f, params.share[1] = 0.8f, params.share[2] = 1.0f;
    armik::State state;
    const float side[3] = {-1, 0, 0}, up[3] = {0, 1, 0}, back[3] = {0, 0, -1};
    for (int i = 0; i < 40; ++i)
        armik::Solve(d.hand12, d.shoulder, side, up, back, false, params, state, d.arm);
    for (int k = 0; k < 3; ++k) {
        const float* m = d.arm.frame[k];
        float a[3], b[3];
        solid::Place(m, armik::kWrist, a), solid::Place(d.hand12, armik::kWrist, b);
        d.apart = std::fmax(d.apart, solid::Apart(a, b));
        float* o = d.frame.bones[k == 0 ? 5 : k == 1 ? 4 : 0];
        for (int j = 0; j < 4; ++j) {
            const float v[3] = {m[j] - (j == 3 ? d.hand12[3] : 0.0f), m[4 + j] - (j == 3 ? d.hand12[7] : 0.0f), m[8 + j] - (j == 3 ? d.hand12[11] : 0.0f)};
            float q[3];
            solid::TurnBack(d.hand12, v, q);
            o[j] = q[0], o[4 + j] = q[1], o[8 + j] = q[2];
        }
    }
    PoseAll(mesh, d.frame.bones, d.frame.glove, d.at);
    d.normal.assign(d.at.size(), 0.0f);
    std::vector<float> sum(d.at.size(), 0.0f);
    for (size_t t = 0; t + 2 < mesh.tris.size(); t += 3) {
        const size_t v[3] = {static_cast<size_t>(mesh.tris[t]), static_cast<size_t>(mesh.tris[t + 1]), static_cast<size_t>(mesh.tris[t + 2])};
        float e1[3], e2[3], n[3];
        Sub(&d.at[v[1] * 3], &d.at[v[0] * 3], e1), Sub(&d.at[v[2] * 3], &d.at[v[0] * 3], e2), Cross3(e1, e2, n);
        for (size_t c : v)
            for (int k = 0; k < 3; ++k)
                sum[static_cast<size_t>(mesh.weld[c]) * 3 + static_cast<size_t>(k)] += n[k];
    }
    for (size_t i = 0; i < mesh.v.size(); ++i) {
        float n[3];
        std::memcpy(n, &sum[static_cast<size_t>(mesh.weld[i]) * 3], 12);
        meshdump::Normalize(n);
        std::memcpy(&d.normal[i * 3], n, 12);
    }
    return d;
}

// Its numbers by the whole mesh, without the cuff.
void Say(const Drawn& d, const HandMesh& mesh) {
    float palm = 1.0f, deepest = 0.0f, tip[5], along[5];
    std::fill(tip, tip + 5, 1.0f), std::fill(along, along + 5, 0.0f);
    int by = -1;
    for (size_t i = 0; i < mesh.v.size(); ++i) {
        const int set = mesh.setOf[i];
        if (set == 21)
            continue;
        const float off = Off(d.c.world, &d.at[i * 3]);
        if (-off > deepest)
            deepest = -off, by = set;
        const int f = set == 0 ? -1 : (set - 1) / 4, part = set == 0 ? 0 : (set - 1) % 4;
        if (part == 0)
            palm = std::fmin(palm, off);
        else if (part == 3)
            tip[f] = std::fmin(tip[f], off);
    }
    for (int f = 0; f < 5; ++f)
        for (int part = 1; part < 4; ++part) {
            float least = 1.0f;
            for (size_t i = 0; i < mesh.v.size(); ++i)
                if (mesh.setOf[i] == 1 + f * 4 + part)
                    least = std::fmin(least, Off(d.c.world, &d.at[i * 3]));
            along[f] = std::fmax(along[f], least);
        }
    const palmflat::Hand& h = d.hand;
    std::printf("%-8s %-8s palm %5.1f mm off; tips %5.1f %5.1f %5.1f %5.1f %5.1f; each finger's furthest part %4.1f %4.1f %4.1f %4.1f %4.1f; deepest %4.2f mm (%s); real %5.1f cm off, tilt %3.0f, "
                "laid %.2f wrist %.2f press %.2f held out %.1f cm%s\n",
                mesh.name.c_str(), d.c.name, palm * 1000, tip[0] * 1000, tip[1] * 1000, tip[2] * 1000, tip[3] * 1000, tip[4] * 1000, along[0] * 1000, along[1] * 1000, along[2] * 1000,
                along[3] * 1000, along[4] * 1000, deepest * 1000, by < 0 ? "-" : kSetName[by], h.height * 100, h.tilt, h.flat, h.wrist, h.press, h.pushedBy * 100, h.gives ? ", gives" : "");
    for (int f = 0; f < 5; ++f)
        if (h.gives && (h.give[f].bend[0] != 0 || h.give[f].bend[1] != 0 || h.give[f].bend[2] != 0 || h.give[f].side != 0))
            std::printf("            %s gives %.0f %.0f %.0f, sideways %.0f\n", kFingerName[f], h.give[f].bend[0], h.give[f].bend[1], h.give[f].bend[2], h.give[f].side);
    if (h.haveLaid)
        std::printf("            laid: index %.0f %.0f %.0f, middle %.0f %.0f %.0f, ring %.0f %.0f %.0f, little %.0f %.0f %.0f, thumb out %.0f\n", h.laid.finger[0][0], h.laid.finger[0][1],
                    h.laid.finger[0][2], h.laid.finger[1][0], h.laid.finger[1][1], h.laid.finger[1][2], h.laid.finger[2][0], h.laid.finger[2][1], h.laid.finger[2][2], h.laid.finger[3][0],
                    h.laid.finger[3][1], h.laid.finger[3][2], h.laid.thumbOut);
}

// ---- The renderer ----
struct Tri {
    float at[9], normal[9];
    float colour[3];
    bool smooth;
    bool grid;  // (a line every 5 cm of it, to see where it is)
};
void AddQuad(std::vector<Tri>& out, const float* a, const float* b, const float* c, const float* d, const float* colour) {
    for (int k = 0; k < 2; ++k) {
        Tri t{};
        std::memcpy(t.at, a, 12), std::memcpy(t.at + 3, k == 0 ? b : c, 12), std::memcpy(t.at + 6, k == 0 ? c : d, 12);
        std::memcpy(t.colour, colour, 12);
        t.grid = true;
        out.push_back(t);
    }
}
void WorldTris(const World& w, const float* about, std::vector<Tri>& out) {
    const float grey[3] = {150, 148, 140};
    constexpr float kWide = 0.19f;
    constexpr int kCells = 24;
    for (const Shape& s : w.of) {
        const auto patch = [&](const std::function<void(float, float, float*)>& at, float u0, float u1, float v0, float v1) {
            for (int i = 0; i < kCells; ++i)
                for (int j = 0; j < kCells; ++j) {
                    float q[4][3];
                    for (int k = 0; k < 4; ++k)
                        at(u0 + (u1 - u0) * static_cast<float>(i + (k == 1 || k == 2)) / kCells, v0 + (v1 - v0) * static_cast<float>(j + (k >= 2)) / kCells, q[k]);
                    AddQuad(out, q[0], q[1], q[2], q[3], grey);
                }
        };
        if (s.kind == Shape::kHalf) {
            float a[3] = {std::fabs(s.n[1]) < 0.9f ? 0.0f : 1.0f, std::fabs(s.n[1]) < 0.9f ? 1.0f : 0.0f, 0}, x[3], y[3], m[3], d[3];
            Cross(s.n, a, x), Unit(x), Cross(s.n, x, y);
            Less(about, s.at, d);
            Add(about, s.n, -Dot(d, s.n), m);
            patch([&](float u, float v, float* o) { Add(m, x, u, o), Add(o, y, v, o); }, -kWide, kWide, -kWide, kWide);
        } else if (s.kind == Shape::kBox) {
            float a[3][3], m[3], d[3];
            BoxAxes(s, a);
            Less(about, s.at, d);
            std::memcpy(m, s.at, 12);
            float mid[3], half[3];
            for (int i = 0; i < 3; ++i) {  // (as much of it as is near)
                const float c = Dot(d, a[i]), low = std::fmax(c - kWide, -s.half[i]), high = std::fmin(c + kWide, s.half[i]);
                mid[i] = 0.5f * (low + high), half[i] = std::fmax(0.5f * (high - low), 0.0f);
                Add(m, a[i], mid[i], m);
            }
            for (int side = 0; side < 6; ++side) {
                const int i = side / 2, j = (i + 1) % 3, k = (i + 2) % 3;
                const float sign = side % 2 ? 1.0f : -1.0f;
                patch([&](float u, float v, float* o) { Add(m, a[i], sign * half[i], o), Add(o, a[j], u, o), Add(o, a[k], v, o); }, -half[j], half[j], -half[k], half[k]);
            }
        } else if (s.kind == Shape::kPipe) {
            float a[3] = {std::fabs(s.n[0]) < 0.8f ? 1.0f : 0.0f, std::fabs(s.n[0]) < 0.8f ? 0.0f : 1.0f, 0}, x[3], y[3];
            Cross(s.n, a, x), Unit(x), Cross(s.n, x, y);
            patch([&](float u, float v, float* o) { Add(s.at, x, s.radius * std::cos(u), o), Add(o, y, s.radius * std::sin(u), o), Add(o, s.n, v, o); }, 0, 6.2832f, -kWide, kWide);
        } else if (s.kind == Shape::kBall) {
            float n[3], a[3] = {1, 0, 0}, x[3], y[3];
            Less(about, s.at, n), Unit(n);
            Cross(n, a, x), Unit(x), Cross(n, x, y);
            patch([&](float u, float v, float* o) {
                float d[3];
                Add(n, x, u / s.radius, d), Add(d, y, v / s.radius, d), Unit(d);
                Add(s.at, d, s.radius, o);
            }, -kWide, kWide, -kWide, kWide);
        } else {
            patch([&](float u, float v, float* o) {
                float n[3];
                o[0] = about[0] + u, o[1] = about[1] + v;
                Rough(s, o[0], o[1], o[2], n);
            }, -kWide, kWide, -kWide, kWide);
        }
    }
}
// The forearm and the sleeve on it as the mod draws them: Dima's own (dimaview.h), each vertex by the frames the arm's solver gives. The Marines' sleeve was never
// dumped (its 8529 indices): under his glove goes Blackburn's bare forearm, on the same skeleton (barehold.h's bones for it).
dimaview::Section g_sleeve, g_skin;
bool g_haveSleeve = false, g_haveSkin = false;
bool LoadSkin(const std::string& build) {
    std::vector<uint8_t> vb, ib;
    constexpr size_t kFrom = 180096, kStart = 16053, kCount = 18108;
    if (!dimaview::ReadFile(build + "\\mesh_18108_16053_vb0.bin", vb) || !dimaview::ReadFile(build + "\\mesh_18108_16053_ib.bin", ib) || (kStart + kCount) * 2 > ib.size())
        return false;
    g_skin.index.resize(kCount);
    std::memcpy(g_skin.index.data(), ib.data() + kStart * 2, kCount * 2);
    const size_t n = static_cast<size_t>(*std::max_element(g_skin.index.begin(), g_skin.index.end())) + 1;
    if (kFrom + n * 48 > vb.size())
        return false;
    g_skin.v.assign(n, dimaview::Vertex{}), g_skin.used.assign(n, 1);
    for (size_t i = 0; i < n; ++i) {
        const uint8_t* at = vb.data() + kFrom + i * 48;
        uint16_t h[3], m[3];
        std::memcpy(h, at, 6), std::memcpy(m, at + 20, 6);
        for (int k = 0; k < 3; ++k)
            g_skin.v[i].p[k] = dimaview::Half(h[k]), g_skin.v[i].n[k] = dimaview::Half(m[k]);
        std::memcpy(g_skin.v[i].bone, at + 8, 4), std::memcpy(g_skin.v[i].weight, at + 12, 4);
    }
    for (int b = 0; b < barehold::kBareBones; ++b)
        g_skin.skeleton.push_back(static_cast<uint8_t>(b));
    return true;
}
void ArmTris(const Drawn& d, bool right, bool sleeve, std::vector<Tri>& out) {
    const dimaview::Section& mesh = sleeve ? g_sleeve : g_skin;
    const armik::Result& r = d.arm;
    float moved[3];
    Less(r.shoulder, d.shoulder, moved);
    std::printf("            arm: wrist bent %.0f, flexed %.0f, sideways %.0f%s, shoulder brought %.1f cm, hand and forearm %.2f mm apart at the wrist\n", r.bend * 57.3f, r.flexion * 57.3f, r.deviation * 57.3f,
                r.clamped ? " (at its range's end)" : "", Length(moved) * 100, d.apart * 1000);
    if (!(sleeve ? g_haveSleeve : g_haveSkin))
        return;
    std::vector<float> palette(mesh.skeleton.size() * 12, 0.0f), at, normal;
    std::vector<uint8_t> his(mesh.skeleton.size(), 0);
    for (size_t k = 0; k < mesh.skeleton.size(); ++k) {
        const int bone = mesh.skeleton[k];
        const float* m = !sleeve ? (bone == 46 ? r.frame[2] : bone == 49 ? r.frame[1] : bone == 50 || bone == 51 ? r.frame[0] : bone == 47 || bone == 48 ? r.upper : bone == barehold::kBarePalm[0] ? d.hand12 : nullptr)
                         : bone == 47 || bone == 77 ? r.frame[0] : bone == 48 ? r.frame[1] : bone == 49 ? r.frame[2] : bone == 45 || bone == 46 ? r.upper : bone >= 50 && bone <= 74 ? d.hand12 : nullptr;
        if (m)
            std::memcpy(&palette[k * 12], m, 48), his[k] = 1;
    }
    dimaview::Skin(mesh, palette.data(), at), dimaview::SkinNormals(mesh, palette.data(), normal);
    const float colour[3] = {sleeve ? 112.0f : 190.0f, sleeve ? 122.0f : 150.0f, sleeve ? 92.0f : 124.0f};
    for (size_t t = 0; t + 2 < mesh.index.size(); t += 3) {
        Tri x{};
        bool all = true;
        for (int v = 0; v < 3 && all; ++v) {
            const size_t i = mesh.index[t + static_cast<size_t>(v)];
            for (int k = 0; k < 4; ++k)
                all = all && (!mesh.v[i].weight[k] || his[mesh.v[i].bone[k]]);
            for (int k = 0; k < 3; ++k) {
                const float mirror = right && k == 0 ? -1.0f : 1.0f;
                x.at[v * 3 + k] = at[i * 3 + static_cast<size_t>(k)] * mirror, x.normal[v * 3 + k] = normal[i * 3 + static_cast<size_t>(k)] * mirror;
            }
        }
        if (!all)
            continue;  // (the chest's and the other arm's)
        std::memcpy(x.colour, colour, 12);
        x.smooth = true;
        out.push_back(x);
    }
}

struct View {
    float right[3], up[3], fwd[3];  // fwd: towards who looks
    float eye[3];
    bool from = false;  // from an eye (else from far away)
};
Image Draw(const std::vector<Tri>& tris, const View& v, const float* c, float span, int size, const std::string& caption) {
    const int n = size * 2;
    std::vector<float> depth(static_cast<size_t>(n) * n, -1e9f), colour(static_cast<size_t>(n) * n * 3, 0.0f);
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x)
            for (int k = 0; k < 3; ++k)
                colour[(static_cast<size_t>(y) * n + x) * 3 + k] = 40.0f - 14.0f * static_cast<float>(y) / static_cast<float>(n);
    float key[3];
    for (int k = 0; k < 3; ++k)
        key[k] = 0.55f * v.up[k] - 0.45f * v.right[k] + 0.70f * v.fwd[k];
    Unit(key);
    float away = 1.0f;
    if (v.from) {
        float d[3];
        Less(v.eye, c, d);
        away = Dot(d, v.fwd);
    }
    const float scale = static_cast<float>(n) / span;
    for (const Tri& t : tris) {
        float p[3][3], flat[3], e1[3], e2[3];
        Sub(t.at + 3, t.at, e1), Sub(t.at + 6, t.at, e2), Cross3(e1, e2, flat);
        if (Length(flat) < 1e-14f)
            continue;
        Unit(flat);
        bool behind = false;
        for (int k = 0; k < 3; ++k) {
            float d[3];
            Sub(t.at + k * 3, c, d);
            const float z = Dot(d, v.fwd), s = v.from ? away / std::fmax(away - z, 0.02f) : 1.0f;
            behind = behind || (v.from && away - z < 0.03f);
            p[k][0] = static_cast<float>(n) * 0.5f + Dot(d, v.right) * scale * s, p[k][1] = static_cast<float>(n) * 0.5f - Dot(d, v.up) * scale * s, p[k][2] = z;
        }
        if (behind)
            continue;
        const int x0 = std::max(0, static_cast<int>(std::min({p[0][0], p[1][0], p[2][0]}))), x1 = std::min(n - 1, static_cast<int>(std::max({p[0][0], p[1][0], p[2][0]})) + 1);
        const int y0 = std::max(0, static_cast<int>(std::min({p[0][1], p[1][1], p[2][1]}))), y1 = std::min(n - 1, static_cast<int>(std::max({p[0][1], p[1][1], p[2][1]})) + 1);
        const float area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
        if (std::fabs(area) < 1e-9f)
            continue;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float qx = static_cast<float>(x) + 0.5f, qy = static_cast<float>(y) + 0.5f;
                const float w0 = ((p[1][0] - qx) * (p[2][1] - qy) - (p[2][0] - qx) * (p[1][1] - qy)) / area, w1 = ((p[2][0] - qx) * (p[0][1] - qy) - (p[0][0] - qx) * (p[2][1] - qy)) / area,
                            w2 = 1.0f - w0 - w1;
                if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f)
                    continue;
                const float z = w0 * p[0][2] + w1 * p[1][2] + w2 * p[2][2];
                float& d = depth[static_cast<size_t>(y) * n + static_cast<size_t>(x)];
                if (z <= d)
                    continue;
                d = z;
                float nn[3];
                std::memcpy(nn, flat, 12);
                if (t.smooth) {
                    for (int k = 0; k < 3; ++k)
                        nn[k] = w0 * t.normal[k] + w1 * t.normal[3 + k] + w2 * t.normal[6 + k];
                    Unit(nn);
                }
                if (Dot(nn, v.fwd) < 0.0f)
                    for (float& a : nn)
                        a = -a;
                float light = 0.30f + 0.62f * std::max(0.0f, Dot(nn, key)) + 0.16f * std::max(0.0f, Dot(nn, v.fwd));
                if (t.grid) {
                    float w[3];
                    for (int k = 0; k < 3; ++k)
                        w[k] = w0 * t.at[k] + w1 * t.at[3 + k] + w2 * t.at[6 + k];
                    for (int k = 0; k < 3; ++k)
                        if (std::fabs(flat[k]) < 0.7f) {
                            const float m = std::fabs(std::remainder(w[k], 0.05f));
                            if (m < 0.0006f)
                                light *= 0.72f;
                        }
                }
                for (int k = 0; k < 3; ++k)
                    colour[(static_cast<size_t>(y) * n + x) * 3 + k] = std::min(255.0f, t.colour[k] * light);
            }
    }
    Image out(size, size);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            uint8_t col[3];
            float lo = 1e9f, hi = -1e9f;
            for (int j = 0; j < 2; ++j)
                for (int i = 0; i < 2; ++i) {
                    const float d = depth[static_cast<size_t>(std::min(y * 2 + j * 2, n - 1)) * n + static_cast<size_t>(std::min(x * 2 + i * 2, n - 1))];
                    lo = std::min(lo, d), hi = std::max(hi, d);
                }
            const float dim = hi - lo > 0.004f ? 0.45f : 1.0f;
            for (int k = 0; k < 3; ++k) {
                float sum = 0.0f;
                for (int j = 0; j < 2; ++j)
                    for (int i = 0; i < 2; ++i)
                        sum += colour[(static_cast<size_t>(y * 2 + j) * n + static_cast<size_t>(x * 2 + i)) * 3 + k];
                col[k] = static_cast<uint8_t>(std::clamp(sum * 0.25f * dim, 0.0f, 255.0f));
            }
            out.Put(x, y, col);
        }
    if (!caption.empty())
        out.Text(8, size - 20, caption, 2);
    return out;
}

const uint8_t kSetColour[6][3] = {{188, 160, 132}, {232, 84, 70}, {245, 152, 56}, {232, 216, 70}, {96, 208, 96}, {98, 146, 245}};
// (skinFrom: Dima's own fingertips, bare out of his cut-off gloves, are the triangles from here on.)
void HandTris(const Drawn& d, const HandMesh& mesh, bool plain, std::vector<Tri>& out, size_t skinFrom = SIZE_MAX) {
    for (size_t t = 0; t + 2 < mesh.tris.size(); t += 3) {
        Tri x{};
        for (int v = 0; v < 3; ++v) {
            const size_t i = static_cast<size_t>(mesh.tris[t + static_cast<size_t>(v)]) * 3;
            std::memcpy(x.at + v * 3, &d.at[i], 12), std::memcpy(x.normal + v * 3, &d.normal[i], 12);
        }
        const int set = mesh.triSet[t / 3];
        const uint8_t* c = set == 21 ? nullptr : kSetColour[set == 0 ? 0 : (set - 1) / 4 + 1];
        const bool skin = plain && t >= skinFrom;
        const float whole[3] = {skin ? 190.0f : plain ? 138.0f : c ? c[0] : 128.0f, skin ? 150.0f : plain ? 122.0f : c ? c[1] : 112.0f, skin ? 124.0f : plain ? 92.0f : c ? c[2] : 132.0f};
        std::memcpy(x.colour, whole, 12);
        x.smooth = true;
        out.push_back(x);
    }
}

// The five views of it: from behind (its back), its thumb's side, its little finger's, past its fingertips, the player's eye.
View ViewOf(const Drawn& d, int k, const float* middle) {
    View v{};
    float n[3], f[3], s[3];
    std::memcpy(n, d.c.normal, 12);
    solid::Turn(d.frame.glove, palmflat::TheRig().along[2], f);
    Add(f, n, -Dot(f, n), f);
    if (Unit(f) < 0.3f) {  // (its fingers at the face: up the wall)
        const float up[3] = {0, 1, 0};
        Add(up, n, -Dot(up, n), f), Unit(f);
    }
    float a[3], b[3];
    solid::Turn(d.frame.glove, palmflat::TheRig().bend[2], a);  // (across the hand)
    Add(a, f, -Dot(a, f), a), Add(a, n, -Dot(a, n), a);
    Cross(f, n, s);
    std::memcpy(b, s, 12);
    const float thumbward = [&] {
        float t[3], q[3];
        Less(palmflat::TheRig().joint[1][0], palmflat::TheRig().joint[4][0], t);
        solid::Turn(d.frame.glove, t, q);
        return Dot(q, s);
    }() > 0.0f ? 1.0f : -1.0f;
    const auto set = [&](const float* fwd, const float* up) {
        std::memcpy(v.fwd, fwd, 12), Unit(v.fwd);
        Add(up, v.fwd, -Dot(up, v.fwd), v.up), Unit(v.up);
        Cross(v.up, v.fwd, v.right);
    };
    float w[3];
    if (k == 0)
        set(n, f);
    else if (k == 1 || k == 2) {
        for (int i = 0; i < 3; ++i)
            w[i] = s[i] * thumbward * (k == 1 ? 1.0f : -1.0f) + n[i] * 0.12f;
        set(w, f);
    } else if (k == 5) {  // (its thumb's side, the world's up)
        const float up[3] = {0, 1, 0};
        for (int i = 0; i < 3; ++i)
            w[i] = s[i] * thumbward + n[i] * 0.12f;
        set(w, up);
    } else if (k == 3) {
        for (int i = 0; i < 3; ++i)
            w[i] = f[i] + n[i] * 0.25f;
        set(w, n);
    } else {
        const float up[3] = {0, 1, 0};
        Less(d.c.eye, middle, w);
        set(w, up);
        v.from = true;
        std::memcpy(v.eye, d.c.eye, 12);
    }
    return v;
}

void Middle(const Drawn& d, float* m) {
    const palmflat::Rig& rig = palmflat::TheRig();
    solid::Place(d.frame.glove, rig.joint[2][0], m);
}

}  // namespace

// How many of Dima's hand's triangle corners are his glove's (its draw comes first).
size_t GloveCorners(const std::string& dimas, bool right) {
    std::array<int, 256> his;
    his.fill(-1);
    for (int b = right ? 118 : 47; b <= (right ? 148 : 74); ++b)
        his[static_cast<size_t>(b)] = 1;
    handinmesh::Glove g;
    return handinmesh::LoadHand(dimas + "\\mesh_9684_6759_", 9684, 6759, his, right, g) ? g.tris.size() : SIZE_MAX;
}
int main(int argc, char** argv) {
    if (argc < 4) {
        std::printf("palmflatview <build folder> <out.bmp> <hand 0-5 | sheet> [pose ...]\n");
        return 2;
    }
    if (palmskinfile::Missing("palmflatview"))
        return 2;
    const std::string build = argv[1], out = argv[2];
    const std::vector<Case> cases = Cases();
    g_haveSleeve = dimaview::Load(build + "\\gamemesh\\arms1p_rus_mesh", 3882, 27372, g_sleeve);
    g_haveSkin = LoadSkin(build);
    const auto load = [&](int which, HandMesh& h) { return LoadHandOf(build, build + "\\gamemesh\\arms1p_rus_mesh", which, h); };
    const std::string hisMesh = build + "\\gamemesh\\arms1p_rus_mesh";
    if (std::strcmp(argv[3], "owner") == 0) {
        // The owner's: a few poses, large, from his own eye and from beside; small in the corner the hand as it is 9 cm off it, before the touch.
        const char* const kOwner[][3] = {{"wall", "before", "a wall"}, {"bonnet", "beforebonnet", "a car bonnet"}, {"desk", "beforedesk", "a desk edge"}};
        HandMesh hands[2];
        if (!load(0, hands[0]) || !load(3, hands[1]))
            return 1;
        const size_t bare[2] = {SIZE_MAX, GloveCorners(hisMesh, true)};
        std::printf("dima-R: %zu of %zu corners the glove's\n", bare[1], hands[1].tris.size());
        constexpr int kSize = 560, kHead = 40, kSmall = 190, kRowsHere = 3;
        Image sheet(kSize * 4, kHead + (kSize + 8) * kRowsHere);
        const char* const kHeads[4] = {"marine, as you see it", "from beside", "dima, as you see it", "from beside"};
        for (int k = 0; k < 4; ++k)
            sheet.Text(12 + kSize * k, 12, kHeads[k], 2);
        for (int row = 0; row < kRowsHere; ++row)
            for (int k = 0; k < 4; ++k)
                for (int small = 0; small < 2; ++small)
                    for (const Case& c : cases) {
                        if (std::strcmp(c.name, kOwner[row][small]) != 0)
                            continue;
                        const int which = k < 2 ? 0 : 3;
                        const Drawn d = Run(c, hands[which == 3], which);
                        std::vector<Tri> tris;
                        HandTris(d, hands[which == 3], true, tris, bare[which == 3]);
                        WorldTris(d.c.world, d.c.to.palm, tris);
                        ArmTris(d, which % 2 == 1, which / 2 == 1, tris);
                        float m[3];
                        Middle(d, m);
                        const int view = k % 2 ? 5 : 4, size = small ? kSmall : kSize - 8, room = kSize - 8 - kSmall;
                        const int across = k == 0 || k == 3 ? room : 0, down = k % 2 ? 0 : room;
                        sheet.Blit(Draw(tris, ViewOf(d, view, m), m, view == 4 ? 0.32f : 0.27f, size, small ? "before" : k == 0 ? kOwner[row][2] : ""), kSize * k + (small ? across : 0), kHead + (kSize + 8) * row + (small ? down : 0));
                    }
        return sheet.Save(out) ? 0 : 1;
    }
    if (std::strcmp(argv[3], "sheet") != 0) {
        const int which = std::clamp(std::atoi(argv[3]), 0, 5);
        HandMesh mesh;
        if (!load(which, mesh)) {
            std::printf("no mesh of %s under %s\n", kHandName[which], build.c_str());
            return 1;
        }
        std::vector<const Case*> asked;
        for (const Case& c : cases) {
            bool wanted = argc < 5;
            for (int i = 4; i < argc; ++i)
                wanted = wanted || std::strcmp(argv[i], c.name) == 0;
            if (wanted)
                asked.push_back(&c);
        }
        constexpr int kSize = 330;
        Image sheet(kSize * 5, kSize * static_cast<int>(asked.size()));
        for (size_t i = 0; i < asked.size(); ++i) {
            const Drawn d = Run(*asked[i], mesh, which);
            Say(d, mesh);
            std::vector<Tri> tris;
            HandTris(d, mesh, false, tris);
            WorldTris(d.c.world, d.frame.glove[0] == 0 ? d.c.to.palm : d.c.to.palm, tris);
            ArmTris(d, which % 2 == 1, which / 2 == 1, tris);
            float m[3];
            Middle(d, m);
            for (int k = 0; k < 5; ++k)
                sheet.Blit(Draw(tris, ViewOf(d, k, m), m, k == 4 ? 0.34f : 0.27f, kSize, k == 0 ? std::string(kHandName[which]) + " " + asked[i]->name : ""), kSize * k, kSize * static_cast<int>(i));
        }
        return sheet.Save(out) ? 0 : 1;
    }
    // The owner's: each pose twice, the Marines' left and Dima's right, from his own eye and from beside it.
    const char* const kPoses[] = {"wall", "pressed", "away", "floor", "kneel", "desk", "bonnet", "door", "sandbag", "tips", "fist"};
    constexpr int kRows = 11;
    HandMesh marines[2], dimas[2];
    if (!load(0, marines[0]) || !load(1, marines[1]) || !load(2, dimas[0]) || !load(3, dimas[1]))
        return 1;
    const size_t bare[4] = {SIZE_MAX, SIZE_MAX, GloveCorners(hisMesh, false), GloveCorners(hisMesh, true)};
    constexpr int kSize = 380, kHead = 34;
    Image sheet(kSize * 6, kHead + (kSize + 6) * kRows);
    const char* const kHeads[6] = {"marine left, bare arm", "from beside the thumb", "marine right", "dima left", "dima right", "from beside the thumb"};
    for (int k = 0; k < 6; ++k)
        sheet.Text(10 + kSize * k, 10, kHeads[k], 2);
    for (int row = 0; row < kRows; ++row)
        for (int k = 0; k < 6; ++k) {
            const Case* c = nullptr;
            for (const Case& x : cases)
                if (std::strcmp(x.name, kPoses[row]) == 0)
                    c = &x;
            const int which = k < 2 ? 0 : k == 2 ? 1 : k == 3 ? 2 : 3;
            const HandMesh& mesh = which < 2 ? marines[which] : dimas[which - 2];
            const Drawn d = Run(*c, mesh, which);
            std::vector<Tri> tris;
            HandTris(d, mesh, true, tris, bare[which]);
            WorldTris(d.c.world, d.c.to.palm, tris);
            ArmTris(d, which % 2 == 1, which / 2 == 1, tris);
            float m[3];
            Middle(d, m);
            const int view = k == 1 || k == 5 ? 5 : 4;
            sheet.Blit(Draw(tris, ViewOf(d, view, m), m, view == 4 ? 0.36f : 0.28f, kSize - 6, k == 0 ? c->words : ""), kSize * k, kHead + (kSize + 6) * row);
        }
    return sheet.Save(out) ? 0 : 1;
}
