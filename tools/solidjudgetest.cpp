// The solid world's judge (src/solidjudge.h) at scenes whose answer is known: a rifle with a launcher under it and a glove, so many millimetres deep in a crate's lid, a corner, the boards of a
// slit, a post, a board gone right through, a sheet, or all of it inside; hovering; leaping, hanging back, trembling; and in none of it, where it must say nothing. Its rays are like the game's:
// one that begins in a thing doesn't meet it. Then by the rules of the day in slideguntest's own made-up world (tools/solidtest.cpp taken in whole, its main left out): the M416 with its M320
// pressed down on a crate's lid, and into the slit between two boards. The M416's own shape is read where the game's build is (its mesh isn't in the repository): without it those rows say so.
// Usage: solidjudgetest [m416.bin]. The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include <array>
#include <cstdarg>
#include <memory>
#include <string>

#include "../src/gunbody.h"
#include "../src/gunprofile.h"
#include "../src/gunshape.h"
#include "../src/handpose.h"
#include "../src/log.h"
#include "palmskinfile.h"
#include "../src/palmskinrun.h"
#include "../src/skin.h"
#include "../src/solidfuzz.h"
#include "../src/solidjudge.h"
#include "../src/solidjudgerun.h"

namespace {

using solidjudge::Hit;
using solidjudge::Shape;

// Boxes met from outside only, and sheets met from both sides.
struct World : solidjudge::Caster {
    std::vector<Box> boxes, men;  // (men: what its rays go through and the rules stop at)
    std::vector<Tri> tris;
    int rays = 0, most = 1 << 30;
    bool Cast(const float* from, const float* to, Hit& out) override {
        out = Hit{};
        if (rays >= most)
            return false;
        ++rays;
        float best = FLT_MAX;
        for (const Box& b : boxes) {
            float axis[3][3];
            Axes(b, axis);
            const float d[3] = {from[0] - b.at[0], from[1] - b.at[1], from[2] - b.at[2]}, w[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
            float in = -1.0f, end = 1.0f;
            int face = -1;
            bool miss = false;
            for (int k = 0; k < 3 && !miss; ++k) {
                const float o = Dot(d, axis[k]), v = Dot(w, axis[k]);
                if (std::fabs(v) < 1e-9f) {
                    miss = std::fabs(o) >= b.half[k];
                    continue;
                }
                const float a = ((v > 0.0f ? -b.half[k] : b.half[k]) - o) / v, z = ((v > 0.0f ? b.half[k] : -b.half[k]) - o) / v;
                if (a > in)
                    in = a, face = k;
                end = std::fmin(end, z);
            }
            if (miss || face < 0 || in < 0.0f || in > end || in >= best)
                continue;
            best = in;
            out.hit = true, out.entity = b.entity, out.material = b.material;
            const float sign = Dot(w, axis[face]) > 0.0f ? -1.0f : 1.0f;
            for (int i = 0; i < 3; ++i)
                out.normal[i] = axis[face][i] * sign, out.point[i] = from[i] + w[i] * in;
            out.along = in * solidjudge::Length(w);
        }
        if (!tris.empty()) {
            ground::SweepHit h;
            if (CastTris(tris, from, to, h) && h.hit)
                if (const float t = solidjudge::Apart(h.point, from) / std::fmax(solidjudge::Apart(from, to), 1e-6f); t < best) {
                    out.hit = true, out.entity = h.entity;
                    std::memcpy(out.point, h.point, 12), std::memcpy(out.normal, h.normal, 12);
                }
        }
        return true;
    }
};

// A made-up rifle, the hand at (0 0 0): barrel, receiver, a launcher under the barrel, the pistol grip, the stock, a sight.
struct Block {
    float lo[3], hi[3];
};
constexpr Block kGunBlocks[] = {{{-0.014f, 0.030f, 0.20f}, {0.014f, 0.060f, 0.780f}}, {{-0.022f, -0.010f, -0.05f}, {0.022f, 0.080f, 0.300f}},
                                {{-0.024f, -0.062f, 0.21f}, {0.024f, 0.020f, 0.480f}}, {{-0.015f, -0.120f, -0.03f}, {0.015f, 0.000f, 0.020f}},
                                {{-0.020f, -0.080f, -0.25f}, {0.020f, 0.060f, -0.045f}}, {{-0.018f, 0.075f, 0.05f}, {0.018f, 0.145f, 0.170f}}};
bool Field(const float* p, float& d) {
    d = FLT_MAX;
    for (const Block& b : kGunBlocks) {
        float out = 0.0f, in = -FLT_MAX;
        for (int i = 0; i < 3; ++i) {
            const float x = std::fmax(b.lo[i] - p[i], p[i] - b.hi[i]);
            out += x > 0.0f ? x * x : 0.0f, in = std::fmax(in, x);
        }
        d = std::fmin(d, out > 0.0f ? std::sqrt(out) : in);
    }
    return d < 0.05f;
}
Shape MadeUp() {
    solidjudge::GunFrom g{{-0.08f, -0.17f, -0.30f}, {0.08f, 0.20f, 0.84f}, {0.0f, 0.0f, 0.0f}, 0.045f, 0.78f};
    Shape s;
    solidjudge::MakeGun(g, Field, s);
    return s;
}
// The left glove as the mesh rests (every bone where it is): an open hand.
Shape Glove() {
    static float s_bones[handpose::kBones][12], s_skin[palmflat::kPointsMost][3];
    static int8_t s_finger[palmflat::kPointsMost];
    for (auto& b : s_bones)
        for (int i = 0; i < 12; ++i)
            b[i] = i % 5 == 0 ? 1.0f : 0.0f;
    const palmflat::Skin& skin = palmflat::kSkins[0];
    solidjudge::GloveFrom g;
    g.haveFingers = true;
    handpose::Joints(g.joint);
    for (int k = 0; k < skin.count; k += 2, ++g.skins)
        palmflat::Skinned(skin.points[k], s_bones, s_skin[g.skins]), s_finger[g.skins] = skin.points[k].finger;
    g.skin = s_skin, g.finger = s_finger;
    std::memcpy(g.down, skin.down, 12), std::memcpy(g.palm, skin.centre, 12);
    const float wrist[3] = {0.5089f, 1.1207f, 0.1609f}, elbow[3] = {0.3728f, 1.2601f, -0.0125f};
    std::memcpy(g.wrist, wrist, 12);
    const float n = solidjudge::Apart(wrist, elbow);
    for (int i = 0; i < 3; ++i)
        g.elbowWay[i] = (elbow[i] - wrist[i]) / n;
    Shape s;
    solidjudge::MakeGlove(g, s);
    return s;
}
Box Block3(float x0, float x1, float y0, float y1, float z0, float z1, uint32_t entity = 7) {
    Box b;
    b.at[0] = (x0 + x1) / 2, b.at[1] = (y0 + y1) / 2, b.at[2] = (z0 + z1) / 2;
    b.half[0] = (x1 - x0) / 2, b.half[1] = (y1 - y0) / 2, b.half[2] = (z1 - z0) / 2;
    b.entity = entity;
    return b;
}
constexpr float kAsIs[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};

// ---- The game round src/solidjudgerun.cpp: the picture's place in the world, the rays, the log ----
std::vector<std::string> g_said;
bool g_haveSeen = false;
float g_seen[12] = {}, g_seenOrigin[3] = {};
void (*g_look)(ground::JudgeRays&) = nullptr;
int g_levelThere = 1;
float g_mostStep = 0.0f;  // us: the most one step's rays took
struct Rays : ground::JudgeRays {
    ~Rays() { g_mostStep = std::fmax(g_mostStep, micros); }
    bool Other(const float* from, const float* to, uint32_t, ground::SweepHit& out) override {
        World men;
        men.boxes = world->men;
        World* const was = world;
        int prop;
        world = &men, Cast(from, to, out, prop), world = was;
        return true;
    }
    World* world;
    explicit Rays(World& w) : world(&w) {}
    void Round(const float*, const float*) override {}
    bool Cast(const float* from, const float* to, ground::SweepHit& out, int& prop) override {
        Hit h;
        world->Cast(from, to, h);
        out = ground::SweepHit{}, prop = -1;
        out.hit = h.hit, out.along = h.along, out.entity = h.entity, out.material = h.material, out.what = ground::kGroup;
        std::memcpy(out.point, h.point, 12), std::memcpy(out.normal, h.normal, 12);
        micros += 8.0f, ++rays;  // (made up: in the game they took 5.6 to 8.9)
        return true;
    }
    void Name(const ground::SweepHit& hit, int, char (&name)[96]) override { std::snprintf(name, sizeof(name), "props/made/up/thing_%u", hit.entity); }
};

// A gun as solidrun.cpp's ReadGun has it for the rules, its hand at (0 0 0), its bore 45 mm over that; off: that place in its own space.
struct Rifle {
    const char* name;
    std::vector<std::array<float, 3>> hull;
    loose::Spec body;
    gunprofile::Profile profile;
    float off[3] = {}, muzzle = 0.78f;
    std::vector<solid::Probe> parts;
};
void Rules(Rifle& g, float gripAt) {
    float tip[3] = {0.0f, 0.0f, -1.0f};
    for (const auto& p : g.hull)
        tip[2] = std::fmax(tip[2], p[2]);
    int n = 0;
    for (const auto& p : g.hull)
        if (p[2] > tip[2] - 0.02f)
            tip[0] += p[0], tip[1] += p[1], ++n;
    tip[0] /= static_cast<float>(n), tip[1] /= static_cast<float>(n);
    g.off[0] = tip[0], g.off[1] = tip[1] - 0.045f, g.off[2] = gripAt;
    g.muzzle = tip[2] - gripAt;
    solid::Probe guard;
    guard.at[0] = guard.points[0][0] = 0.0f, guard.at[1] = guard.points[0][1] = 0.045f - 0.036f, guard.at[2] = guard.points[0][2] = tip[2] * 0.6f - gripAt;
    guard.n = 1;
    g.parts.push_back(guard);
    for (int part = 0; part < 3; ++part) {
        const float from = part == 0 ? 0.5f * tip[2] : part == 1 ? -0.08f : -FLT_MAX, to = part == 0 ? FLT_MAX : part == 1 ? 0.5f * tip[2] : -0.08f;
        solid::Probe q;
        for (const auto& p : g.hull)
            if (p[2] >= from && p[2] < to && q.n < solid::Probe::kMost) {
                for (int i = 0; i < 3; ++i)
                    q.points[q.n][i] = p[i] - g.off[i], q.at[i] += q.points[q.n][i];
                ++q.n;
            }
        for (float& a : q.at)
            a /= static_cast<float>(std::max(q.n, 1));
        if (q.n)
            g.parts.push_back(q);
    }
    g.body = gunbody::kM416;
    g.body.hull = reinterpret_cast<const float (*)[3]>(g.hull.data()), g.body.hullPoints = static_cast<int>(g.hull.size());
    g.profile.body = &g.body, g.profile.name = g.name;
    for (int i = 0; i < 3; ++i) {
        g.profile.boxMin[i] = FLT_MAX, g.profile.boxMax[i] = -FLT_MAX, g.profile.anchor[1][i] = g.off[i];
        for (const auto& p : g.hull)
            g.profile.boxMin[i] = std::fmin(g.profile.boxMin[i], p[i]), g.profile.boxMax[i] = std::fmax(g.profile.boxMax[i], p[i]);
    }
}
// The made-up gun's field as a file of gunshape.h's.
bool WriteField(const std::string& path) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") || !f)
        return false;
    const int32_t version = 2, n[3] = {40, 100, 290};
    const float origin[3] = {-0.08f, -0.18f, -0.32f}, cell = 0.004f;
    std::fwrite("GSDF", 1, 4, f), std::fwrite(&version, 4, 1, f), std::fwrite(n, 4, 3, f), std::fwrite(origin, 4, 3, f), std::fwrite(&cell, 4, 1, f);
    std::vector<int16_t> row(n[0]);
    for (int z = 0; z < n[2]; ++z)
        for (int y = 0; y < n[1]; ++y) {
            for (int x = 0; x < n[0]; ++x) {
                const float p[3] = {origin[0] + cell * x, origin[1] + cell * y, origin[2] + cell * z};
                float d;
                Field(p, d);
                row[x] = static_cast<int16_t>(std::clamp(d * 10000.0f, -30000.0f, 30000.0f));
            }
            std::fwrite(row.data(), 2, row.size(), f);
        }
    std::fclose(f);
    return true;
}

// Solidtest's own rules and the judge, side by side: each picture as hands.cpp gives it.
// The truth beside it: how deep the drawn gun's own blocks are in the boxes, looked at every 6 mm.
float Deepest(const Sim& sim) {
    float deep = 0.0f;
    for (const Block& k : kGunBlocks) {
        int steps[3];
        for (int i = 0; i < 3; ++i)
            steps[i] = static_cast<int>(std::ceil((k.hi[i] - k.lo[i]) / 0.006f));
        for (int x = 0; x <= steps[0]; ++x)
            for (int y = 0; y <= steps[1]; ++y)
                for (int z = 0; z <= steps[2]; ++z) {
                    if (x && y && z && x < steps[0] && y < steps[1] && z < steps[2])
                        continue;
                    const float p[3] = {k.lo[0] + (k.hi[0] - k.lo[0]) * x / steps[0], k.lo[1] + (k.hi[1] - k.lo[1]) * y / steps[1], k.lo[2] + (k.hi[2] - k.lo[2]) * z / steps[2]};
                    float q[3];
                    solidjudge::Place(sim.drawnGun, p, q);
                    for (const Box& w : sim.boxes) {
                        float in = FLT_MAX;
                        for (int i = 0; i < 3; ++i)
                            in = std::fmin(in, w.half[i] - std::fabs(q[i] + sim.drawnOrigin[i] - w.at[i]));
                        deep = std::fmax(deep, in);
                    }
                }
    }
    return deep;
}
struct Both {
    Sim s;
    World world;
    Rifle* gun;
    uint32_t serial = 0;
    float push[3] = {};      // (the judge's own tests: the gun drawn so much elsewhere, the world's)
    explicit Both(Rifle& g) : gun(&g) {
        s.words.gun = true, s.words.walk = true, s.smooth = true;
        s.parts = true, s.ownParts = g.parts, s.muzzle = g.muzzle;
        s.after = [this](ground::FanAnswer& f, unsigned long long) {  // (rays like the game's: solidtest's stop where they come out of what they began in)
            World w;
            w.boxes = s.boxes;
            for (int i = 0; i < f.n; ++i) {
                Hit h;
                if (f.lost[i])
                    continue;
                w.Cast(f.asked[i].from, f.asked[i].to, h);
                ground::SweepHit& o = f.hit[i];
                o = ground::SweepHit{};
                o.hit = h.hit, o.entity = h.entity, o.material = h.material, o.what = ground::kGroup, o.micros = 3.0f;
                o.along = h.along / std::fmax(solidjudge::Apart(f.asked[i].from, f.asked[i].to), 1e-6f);
                std::memcpy(o.point, h.point, 12), std::memcpy(o.normal, h.normal, 12);
            }
        };
    }
    void Picture() {
        s.Frame();
        solidjudgerun::g_testClock += 1.0 / s.hz;
        // The room, the head and the gun of this picture.
        float headPose[12], fromHead[12], view[12], backMap[12], wanted[12];
        std::memcpy(headPose, s.headWas, sizeof(headPose));
        InverseOf(headPose, fromHead);
        InverseOf(s.mapWas, backMap);
        const auto inHead = [&](const float* world, const float* add, float* out) {
            float at[12], shift[12] = {1, 0, 0, -gun->off[0], 0, 1, 0, -gun->off[1], 0, 0, 1, -gun->off[2]};
            std::memcpy(at, world, sizeof(at));
            for (int i = 0; i < 3; ++i)
                at[i * 4 + 3] += add[i];
            solid::Then(at, shift, at), solid::Then(backMap, at, at), solid::Then(fromHead, at, out);
        };
        const float back[3] = {s.realTip[0] - s.drawnTip[0], s.realTip[1] - s.drawnTip[1], s.realTip[2] - s.drawnTip[2]};
        inHead(s.drawnGun, push, view), inHead(s.drawnGun, back, wanted);
        skin::HandTargets t;
        t.gun = true;
        std::memcpy(t.gunPose, view, sizeof(view));
        ++serial;
        solidjudgerun::Wanted(0, serial, wanted);
        solidjudgerun::Step({serial, 1.0f / s.hz, headPose, fromHead, false, &t, t.gunPose, gun->name, &gun->profile, false});
        // The picture's made: its place is known from now on. Then the game's own step.
        solid::Then(s.mapWas, headPose, g_seen), std::memcpy(g_seenOrigin, s.originWas, sizeof(g_seenOrigin)), g_haveSeen = true;
        world.boxes = s.boxes;
        if (g_look) {
            Rays r(world);
            g_look(r);
        }
    }
};
bool g_dropShape = false;
void Quiet(Rifle& g) {  // (its shape is made on a thread of its own: till that's there, however busy the machine is)
    static bool s_there;
    s_there = false;
    void (*const was)(const void*) = solidjudgerun::g_testRecord;
    solidjudgerun::g_testRecord = [](const void* record) { s_there |= static_cast<const solidjudge::Record*>(record)->of[solidjudge::kGun].judged != 0; };
    Both b(g);
    for (int n = 0; n < 6000 && !s_there; ++n) {
        b.Picture();
        if (bool pending = false; g_dropShape && g_look)
            gunshape::UseSoon(nullptr, pending);
        Sleep(5);
    }
    solidjudgerun::g_testRecord = was;
}
std::string Last(const char* begins) {
    for (size_t i = g_said.size(); i > 0; --i)
        if (!g_said[i - 1].rfind(begins, 0))
            return g_said[i - 1];
    return {};
}

struct Scene {
    const char* what;
    int thing;       // 0 the gun, 1 the glove
    float within;    // mm: how near the truth it must be
    std::function<void(World&, float deep)> make;  // so deep (m)
    float most;      // deeper than this it isn't asked
};
}  // namespace

namespace skin {
bool LatestSeenFrom(float* seenFrom, float* origin) {
    std::memcpy(seenFrom, g_seen, 48), std::memcpy(origin, g_seenOrigin, 12);
    return g_haveSeen;
}
bool BareArmsLately() { return false; }
bool DimaArmsLately() { return false; }
}  // namespace skin
namespace ground {
void Judge(void (*look)(JudgeRays&)) { g_look = look; }
int JudgeFaults() { return 0; }
int LevelThere() { return g_levelThere; }
}  // namespace ground
void logx::Write(const char* fmt, ...) {
    char line[4096];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_said.push_back(line);
}

int main(int argc, char** argv) {
    using namespace solidjudge;
    if (palmskinfile::Missing("solidjudgetest"))
        return palmskinfile::Count("solidjudgetest", 0, 0), 0;
    for (int i = 0; i < palmskinread::kSkins; ++i)  // (as palmskinrun.cpp hands them over)
        palmskinrun::g_skin[i].store(&palmflat::kSkins[i]);
    const Shape gun = MadeUp(), glove = Glove();
    std::printf("The gun's shape: %d lines, %d places; the glove's: %d and %d\n", gun.lines, gun.spots, glove.lines, glove.spots);
    Report("S1", "a rifle's shape has lines and places enough", gun.lines >= 24 && gun.lines <= Shape::kLines && gun.spots > 80 && glove.lines >= 24 && glove.spots > 80,
           "%d %d %d %d", gun.lines, gun.spots, glove.lines, glove.spots);
    float low = 0.0f;
    for (int k = 0; k < gun.spots; ++k)
        low = std::fmin(low, gun.spot[k].at[1]);
    // The glove's lowest place along the palm's way out, and its extent there.
    float gloveLow = -FLT_MAX;
    const palmflat::Skin& skin = palmflat::kSkins[0];
    for (int k = 0; k < skin.count; ++k)
        gloveLow = std::fmax(gloveLow, solidjudge::Dot(skin.points[k].at, skin.down));
    const auto faced = [&](float deep) {  // a wide block whose face the palm comes down on
        Box b;
        const float* n = skin.down;
        // (Its own y against the palm's way out.)
        b.yaw = std::atan2(-n[0], -n[2]), b.pitch = std::acos(std::clamp(-n[1], -1.0f, 1.0f));
        b.half[0] = b.half[2] = 0.5f, b.half[1] = 0.10f;
        for (int i = 0; i < 3; ++i)
            b.at[i] = n[i] * (gloveLow - deep + 0.10f) + (skin.centre[i] - n[i] * solidjudge::Dot(skin.centre, n));
        b.entity = 9;
        return b;
    };
    const Scene scenes[] = {
        {"a crate's lid under the launcher", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(-0.4f, 0.4f, -0.8f, -0.062f + d, 0.10f, 0.9f)); }, 0.06f},
        {"a floor under all of it", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(-3.0f, 3.0f, -0.8f, -0.120f + d, -3.0f, 3.0f)); }, 0.06f},
        {"a wall before the muzzle", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(-1.0f, 1.0f, -1.0f, 1.0f, 0.78f - d, 1.2f)); }, 0.06f},
        {"a wall beside it", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(0.024f - d, 0.5f, -1.0f, 1.0f, -1.0f, 1.0f)); }, 0.024f},
        {"a wall's corner by the launcher's side", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(0.024f - d, 0.5f, -1.0f, 1.0f, 0.34f, 1.0f)); }, 0.024f},
        {"a table's edge under the launcher's front half", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(-0.5f, 0.5f, -0.10f - 0.05f, -0.062f + d, 0.36f, 1.4f)); }, 0.05f},
        {"a post 6 cm thick at its side", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(0.024f - d, 0.084f - d, -1.0f, 1.0f, 0.38f, 0.44f)); }, 0.024f},
        {"a rail 3 cm thick under the barrel", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(-1.0f, 1.0f, -0.02f + d, 0.030f + d, 0.60f, 0.63f)); }, 0.012f},
        {"a ceiling over the sight", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(-1.0f, 1.0f, 0.145f - d, 0.5f, -1.0f, 1.0f)); }, 0.06f},
        {"a wall behind the stock", 0, 1.0f, [](World& w, float d) { w.boxes.push_back(Block3(-1.0f, 1.0f, -1.0f, 1.0f, -0.5f, -0.25f + d)); }, 0.06f},
        {"the slit between two boards", 0, 1.0f,
         [](World& w, float d) {
             w.boxes.push_back(Block3(0.024f - d, 0.30f, -0.3f, 0.00f, 0.0f, 0.9f)), w.boxes.push_back(Block3(-0.30f, -0.024f - 0.004f, -0.3f, 0.00f, 0.0f, 0.9f, 8));
         }, 0.024f},
        {"a block under the open hand", 1, 1.5f, [&](World& w, float d) { w.boxes.push_back(faced(d)); }, 0.02f},
    };
    // ---- The cuts, each scene by its depths ----
    int id = 0;
    for (const Scene& s : scenes) {
        const Shape& shape = s.thing ? glove : gun;
        std::string told;
        bool right = true;
        int worstRays = 0;
        for (const float mm : {-3.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f, 5.0f, 10.0f, 20.0f, 50.0f}) {
            if (mm * 0.001f > s.most)
                continue;
            World w;
            s.make(w, mm * 0.001f);
            Cut c;
            float eye[3] = {-0.05f, 0.24f, -0.30f};
            if (s.thing)
                for (int i = 0; i < 3; ++i)
                    eye[i] = shape.middle[i] - skin.down[i] * 0.4f;
            const bool whole = CutOf(shape, kAsIs, eye, w, c);
            worstRays = std::max(worstRays, w.rays);
            const float truth = std::fmax(mm, 0.0f), said = c.depth * 1000.0f;
            const bool ok = whole && (mm <= 0.0f ? !c.Counts() && said < 1.0f : std::fabs(said - truth) <= s.within && (mm < 3.0f || c.Counts()) && c.face.entity == (s.thing ? 9u : 7u));
            right = right && ok;
            char text[96];
            std::snprintf(text, sizeof(text), " %.0f:%.1f%s", static_cast<double>(mm), static_cast<double>(said), ok ? "" : "(!)");
            told += text;
        }
        char name[8];
        std::snprintf(name, sizeof(name), "C%d", ++id);
        Report(name, s.what, right, "mm deep:said%s; %d rays at the most", told.c_str(), worstRays);
    }
    // Right through a board, into a sheet, all of it inside, a thing between two, turned any way.
    {
        World w;
        w.boxes.push_back(Block3(-1.0f, 1.0f, -1.0f, 1.0f, 0.60f, 0.62f));
        const float eye[3] = {-0.05f, 0.24f, -0.30f};
        Cut c;
        CutOf(gun, kAsIs, eye, w, c);
        Report("T1", "through a board 2 cm thick: in it by its thickness, past it by the rest", c.Counts() && c.through && std::fabs(c.depth - 0.020f) < 0.001f && std::fabs(c.past - 0.18f) < 0.002f,
               "%.1f mm, %.1f mm past, %d rays", static_cast<double>(c.depth * 1000.0f), static_cast<double>(c.past * 1000.0f), w.rays);
        World sheet;
        const float z = 0.75f;
        Tri t{};
        const float corner[3][3] = {{-3.0f, -3.0f, z}, {3.0f, -3.0f, z}, {0.0f, 4.0f, z}};
        for (int i = 0; i < 3; ++i)
            t.a[i] = corner[0][i], t.e1[i] = corner[1][i] - corner[0][i], t.e2[i] = corner[2][i] - corner[0][i];
        t.n[2] = 1.0f;
        sheet.tris.push_back(t);
        CutOf(gun, kAsIs, eye, sheet, c);
        Report("T2", "a sheet (the ground's kind: a face and nothing behind), 3 cm of the barrel past it", c.Counts() && std::fabs(c.depth - 0.030f) < 0.001f, "%.1f mm", static_cast<double>(c.depth * 1000.0f));
        World all;
        all.boxes.push_back(Block3(-0.5f, 0.5f, -0.5f, 0.20f, -0.28f, 1.5f));
        CutOf(gun, kAsIs, eye, all, c);
        Report("T3", "the whole gun in a block: from the eye it's seen to be", c.Counts() && c.depth > 0.1f, "%.0f mm, %d rays", static_cast<double>(c.depth * 1000.0f), all.rays);
        // Turned and set down anywhere: the same.
        std::mt19937 dice(11);
        std::uniform_real_distribution<float> any(-1.0f, 1.0f);
        float worst = 0.0f;
        int false_ = 0, missed = 0;
        for (int n = 0; n < 400; ++n) {
            float pose[12];
            const float yaw = any(dice) * 3.1f, pitch = any(dice) * 1.2f, at[3] = {any(dice) * 20.0f, any(dice) * 5.0f, any(dice) * 20.0f};
            PoseOf(yaw, pitch, at, pose);
            float lowest = FLT_MAX;  // the truth: its blocks' corners
            for (const Block& b : kGunBlocks)
                for (int k = 0; k < 8; ++k) {
                    const float p[3] = {k & 1 ? b.lo[0] : b.hi[0], k & 2 ? b.lo[1] : b.hi[1], k & 4 ? b.lo[2] : b.hi[2]};
                    float q[3];
                    Place(pose, p, q);
                    lowest = std::fmin(lowest, q[1]);
                }
            const float deep = n % 4 ? 0.002f + 0.03f * std::fabs(any(dice)) : -0.0015f;
            World g;
            g.boxes.push_back(Block3(at[0] - 5.0f, at[0] + 5.0f, lowest - 1.0f, lowest + deep, at[2] - 5.0f, at[2] + 5.0f));
            float up[3] = {0.0f, 0.3f, -0.1f}, see[3];
            Place(pose, up, see), see[1] = at[1] + 0.8f;
            CutOf(gun, pose, see, g, c);
            if (deep < 0.0f)
                false_ += c.Counts();
            else
                missed += !c.Counts() && deep > 0.0045f, worst = std::fmax(worst, std::fabs(c.depth - deep));
        }
        Report("T4", "400 ways turned over a floor: none missed, none made up", false_ == 0 && missed == 0 && worst < 0.007f, "%d made up, %d missed, at the most %.1f mm off (its sharp corners lie between two places)",
               false_, missed, static_cast<double>(worst * 1000.0f));
        World none;
        none.most = 3;
        none.boxes.push_back(Block3(-1.0f, 1.0f, -1.0f, 1.0f, 0.60f, 0.62f));
        Report("T5", "no time for its rays: it says so", !CutOf(gun, kAsIs, eye, none, c), "%d rays", none.rays);
        // A step's time up, the next goes on: the same answer as in one go, no ray asked twice.
        static Job job;
        job.serial = 1, job.of[kGun].have = true, job.of[kGun].shape = gun, job.of[kGun].off = 0.05f;
        std::memcpy(job.eye, eye, sizeof(eye)), std::memcpy(job.of[kGun].drawn, kAsIs, 48), std::memcpy(job.of[kGun].wanted, kAsIs, 48);
        job.of[kGun].wanted[7] = -0.05f;
        World lid;
        lid.boxes.push_back(Block3(-0.4f, 0.4f, -0.8f, -0.062f - 0.012f, 0.10f, 0.9f));
        std::vector<Hit> had;
        Found once, parts;
        Again whole(lid, had);
        Look(job, whole, once);
        const int all_ = lid.rays;
        had.clear(), lid.rays = 0;
        int steps = 0;
        do {
            lid.most = lid.rays + 60;
            Again some(lid, had);
            Look(job, some, parts), ++steps;
        } while (!parts.done && steps < 100);
        const Found::One &a = once.of[kGun], &b = parts.of[kGun];
        Report("T6", "60 rays a step: the picture's looked at to its end all the same, and as if in one go", once.done && parts.done && steps > 2 && steps <= kStepsMost && lid.rays == all_ && a.judged && b.judged && a.asked &&
                   b.asked && a.cut.depth == b.cut.depth && a.cut.depth < 0.0005f && a.gap == b.gap && a.deep.depth == b.deep.depth && a.deep.depth > 0.03f && std::fabs(a.gap - 0.012f) < 0.001f,
               "%d rays in %d steps; %.1f mm in, wanted %.1f, air %.1f", lid.rays, steps, static_cast<double>(b.cut.depth * 1000.0f), static_cast<double>(b.deep.depth * 1000.0f), static_cast<double>(b.gap * 1000.0f));
        Again never(lid, had);
        lid.boxes.push_back(Block3(-1.0f, 1.0f, -1.0f, 1.0f, 0.78f - 0.004f, 1.2f));
        had.clear(), lid.most = lid.rays + 110;
        Look(job, never, parts);
        Report("T7", "found, and the time up before it's known how deep: said, and neither judged nor clean", !parts.done && !parts.of[kGun].judged && !parts.of[kGun].asked && parts.of[kGun].cut.Counts(), "%.1f mm or so",
               static_cast<double>(parts.of[kGun].cut.depth * 1000.0f));
    }
    // ---- The word, the line, the summary ----
    {
        char text[] = "solid 1\r\nsolidjudge 2 \r\nsolidjudgement 1\nsolidprops 1";
        const Word two = Take(text);
        char one[] = "solidjudge", bad[] = "solidjudge 7", none[] = "solid 1";
        const Word a = Take(one), b = Take(bad), c = Take(none), n = Take(nullptr);
        Report("W1", "the word: its line taken out, off without it", two.level == 2 && !std::strstr(text, "judge 2") && std::strstr(text, "solidjudgement 1") && std::strstr(text, "solid 1") && a.level == 1 &&
                   b.level == 1 && c.level == 0 && n.level == 0, "%d %d %d %d %d", two.level, a.level, b.level, c.level, n.level);
        Talk talk;
        Fault f;
        f.kind = kSank, f.thing = kGun, f.part = kUnderBarrel, f.much = 0.034f, f.name = 1, f.when = 20.0 * 3600.0 + 61.25;
        f.at[0] = 1.0f;
        for (int k = 0; k < 12; ++k)
            talk.Take(f);
        Fault g;
        g.kind = kLeapt, g.much = 0.23f, g.when = 5.5;
        talk.Take(g);
        char line[1200] = {};
        const auto name = [](uint16_t k) { return k == 1 ? "supplyairdrop_02_cluster" : "?"; };
        const bool said = talk.Say(100.0, name, line, sizeof(line));
        std::printf("  %s\n", line);
        talk.Take(g);
        char again[1200] = {};
        const bool early = talk.Say(100.4, name, again, sizeof(again)), later = talk.Say(101.1, name, again, sizeof(again)), quiet = talk.Say(110.0, name, again, sizeof(again));
        Report("W2", "one line a second at the most, only when something was found", said && !early && later && !quiet && std::strstr(line, "34 mm in 'supplyairdrop_02_cluster'") && std::strstr(line, "12 pictures") &&
                   std::strstr(line, "leaps 23.0 cm at 00:00:05.500") && std::strstr(line, "20:01:01.250"), "%d %d %d %d", said, early, later, quiet);
        Sum sum;
        const Seen looked[kThings] = {{true, true, true, false}, {true, true, false, false}, {}}, not_[kThings] = {{true, false, false, false}, {true, false, false, false}, {}};
        for (int k = 0; k < 60; ++k)
            sum.Picture(nullptr, 0, 0.011, looked);
        for (int k = 0; k < 30; ++k)
            sum.Picture(nullptr, 0, 0.011, not_);
        for (int k = 0; k < 40; ++k)
            sum.Picture(&f, 1, 0.011, looked);
        sum.Picture(&g, 1, 0.011, looked), sum.Sort();
        char shares[600];
        sum.Shares(shares, sizeof(shares));
        std::printf("  %s\n", shares);
        Report("W3", "the summary: each thing's own clean ones of those looked at (nobody looked: not clean), the worst place first", sum.pictures == 131 && sum.of[kGun].judged == 101 && sum.of[kGun].clean == 60 &&
                   sum.of[kLeft].clean == 101 && sum.of[kLeft].have == 131 && sum.places == 2 && sum.place[0].kind == kSank && sum.place[0].pictures == 40 && std::strstr(shares, "the gun looked at in 101 of 131"),
               "%d of %d, %d places", sum.of[kGun].clean, sum.of[kGun].judged, sum.places);
        // A hand on the gun or just off it.
        Found nothing;
        Moved moved[kThings];
        const float since[kThings] = {}, places[kThings][3] = {};
        const bool have[kThings] = {true, true, true}, on[kThings] = {false, true, true};
        moved[kGun].leap = 0.04f, moved[kLeft].leap = 0.04f, moved[kRight].leap = 0.04f, moved[kLeft].turns = 5;
        Fault out[kThings * kKinds];
        const int with = FaultsOf(nothing, moved, since, have, on, places, out), first = out[0].thing;
        moved[kGun].leap = 0.0f, moved[kRight].leap = 0.0f, moved[kLeft].leap = 0.094f;
        const int off = FaultsOf(nothing, moved, since, have, on, places, out), kind = out[0].kind, thing = out[0].thing;
        Talk still;
        still.Take(out[0]);
        const bool told = still.Say(200.0, name, line, sizeof(line));
        Report("W6", "a hand on the gun: the gun's leap is the gun's alone; its own, going on or off, a kind of its own, not in the line and no fault", with == 1 && first == kGun && off == 1 && kind == kOnOff && thing == kLeft && !told,
               "%d %d, %d %d", with, first, off, kind);
    }
    // ---- In the game's own round (src/solidjudgerun.cpp): the word, the picture's place, the rays, the line, the file; the rules of the day in solidtest's world ----
    std::vector<Rifle> rifles(2);
    rifles[0].name = "madeup", rifles[1].name = "m416";
    for (const Block& b : kGunBlocks)
        for (int k = 0; k < 8; ++k)
            if (&b == kGunBlocks || k & 4 || &b != kGunBlocks + 1)
                rifles[0].hull.push_back({k & 1 ? b.hi[0] : b.lo[0], k & 2 ? b.hi[1] : b.lo[1], k & 4 ? b.hi[2] : b.lo[2]});
    for (const auto& p : gunbody::kM416Hull)
        rifles[1].hull.push_back({p[0], p[1], p[2]});
    Rules(rifles[0], 0.0f), Rules(rifles[1], 0.235f);
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    char own[MAX_PATH];
    std::snprintf(own, sizeof(own), "%lsjudgetest_%lu.bin", temp, GetCurrentProcessId());
    WriteField(own);
    const std::string games = argc > 1 ? argv[1] : "..\\..\\..\\build\\guns\\m416.bin";
    char on[] = "solidjudge 1";
    solidjudgerun::g_testClock = 1000.0;
    solidjudgerun::ReadWord(on);
    for (Rifle& g : rifles) {
        const bool real = &g == &rifles[1];
        const std::string path = real ? games : own;
        if (!gunshape::Load(std::wstring(path.begin(), path.end()).c_str())) {
            std::printf("skipped: the M416's own rows (its shape isn't at %s)\n", path.c_str());
            continue;
        }
        const char tag = real ? 'M' : 'G';
        char id[8];
        const auto name = [&](int k) { return std::snprintf(id, sizeof(id), "%c%d", tag, k), id; };
        // (Its field another's by the time its shape is made on the other thread: it's of the one asked for.)
        g_dropShape = true, Quiet(g), g_dropShape = false;
        gunshape::Load(std::wstring(path.begin(), path.end()).c_str());
        // Its launcher so deep in a lid, drawn there on purpose, the soldier walking by at 1.5 m/s: the same number as in the made-up scenes.
        float lowest = 0.0f;
        {
            Both b(g);
            b.s.words.gun = false;
            b.s.walk[0] = 1.5f;
            for (int n = 0; n < 10; ++n)
                b.Picture();
            float under[3] = {0.0f, 0.05f, 0.35f}, d = 1.0f;  // (the lowest of it over that lid: from under it up to where it begins)
            for (float z = 0.30f; z <= 0.401f; z += 0.004f)
                for (float x = -0.04f; x <= 0.04f; x += 0.004f)
                    for (float y = -0.25f; y < under[1]; y += 0.0004f)
                        if (const float p[3] = {x + g.off[0], y + g.off[1], z + g.off[2]}; gunshape::Distance(p, d) && d <= 0.0f)
                            under[1] = y;
            if (real)
                under[1] = -0.060f - g.off[1];  // (its launcher's tube isn't in the field: by its hull, gunbody.h)
            float at[3];
            Place(b.s.drawnGun, under, at);
            const float top = at[1] + b.s.drawnOrigin[1] + 0.010f;
            const float x = at[0] + b.s.drawnOrigin[0], z = at[2] + b.s.drawnOrigin[2];
            b.s.boxes.push_back(Block3(x - 4.0f, x + 4.0f, top - 0.3f, top, z - 0.05f, z + 0.05f, 77));
            g_said.clear();
            for (int n = 0; n < 80; ++n)
                b.Picture();
            const std::string line = Last("Judge: the gun");
            std::printf("  %s\n", line.c_str());
            float mm = 0.0f;
            std::sscanf(line.c_str(), "Judge: the gun %f mm", &mm);
            lowest = mm;
            Report(name(1), "walking by with the launcher 10 mm in a lid: that, its name, by the picture's own place", std::fabs(mm - 10.0f) <= 1.6f && line.find("thing_77") != std::string::npos,
                   "%.1f mm", static_cast<double>(mm));
        }
        {
            Both b(g);
            b.s.words.gun = false;
            b.s.walk[0] = 1.5f, b.s.stickTurn = 90.0f;
            for (int n = 0; n < 300; ++n) {
                b.Picture();
                if (n == 80)  // (what was still to be said of the lid)
                    g_said.clear();
            }
            Report(name(2), "walking and turning in the open: not a word", Last("Judge:").empty(), "%s", Last("Judge:").c_str());
        }
        (void)lowest;
        // The rules of the day, pressed down on this and that and from the side, and the truth beside it: how deep the drawn gun's own blocks are in the boxes, looked at every 6 mm.
        // (Each of those by itself, the judge's lines by what's behind the nearest face: in a rail thinner than the lines lie apart it may say a centimetre less.)
        struct Course {
            const char* what;
            std::vector<Box> boxes;      // from his feet, x right, y up, z back
            float from[3], to[3], way[3];
        };
        const float level[3] = {0.0f, -0.05f, -1.0f};
        std::vector<Course> courses = {
            {"let down on a crate's lid and pressed on", {Block3(-0.35f, 0.60f, 0.0f, 1.10f, -1.10f, -0.35f, 77)}, {0.12f, 1.42f, -0.25f}, {0.12f, 1.02f, -0.25f}, {0.0f, -0.15f, -1.0f}},
            {"into the slit between two boards", {Block3(0.15f, 0.50f, 0.8f, 1.35f, -1.3f, -0.45f, 77), Block3(-0.30f, 0.09f, 0.8f, 1.35f, -1.3f, -0.45f, 78)}, {0.12f, 1.55f, -0.25f},
             {0.12f, 1.15f, -0.25f}, {0.0f, -0.1f, -1.0f}},
            {"on a rail 5 cm wide under the launcher", {Block3(-0.6f, 0.6f, 1.06f, 1.10f, -0.62f, -0.57f, 77)}, {0.12f, 1.42f, -0.25f}, {0.12f, 1.02f, -0.25f}, {level[0], level[1], level[2]}},
            {"on a crate whose edge is under the launcher's middle", {Block3(-0.35f, 0.60f, 0.0f, 1.10f, -1.60f, -0.60f, 77)}, {0.12f, 1.42f, -0.25f}, {0.12f, 1.02f, -0.25f}, {level[0], level[1], level[2]}},
            {"on a crate that ends under the launcher's middle", {Block3(-0.35f, 0.60f, 0.0f, 1.10f, -0.60f, -0.35f, 77)}, {0.12f, 1.42f, -0.25f}, {0.12f, 1.02f, -0.25f}, {level[0], level[1], level[2]}},
            {"against a post at the launcher's side", {Block3(0.30f, 0.36f, 0.0f, 2.2f, -0.62f, -0.56f, 77)}, {0.12f, 1.35f, -0.25f}, {0.40f, 1.35f, -0.25f}, {level[0], level[1], level[2]}},
            {"up under a shelf", {Block3(-0.6f, 0.6f, 1.60f, 1.64f, -0.9f, -0.35f, 77)}, {0.12f, 1.35f, -0.25f}, {0.12f, 1.62f, -0.25f}, {level[0], level[1], level[2]}},
        };
        static float s_judged[4000], s_gap[4000], s_leap[4000], s_free[4000];
        static bool s_known[4000];
        solidjudgerun::g_testRecord = [](const void* record) {
            const solidjudge::Record& r = *static_cast<const solidjudge::Record*>(record);
            if (r.serial < 4000)
                s_known[r.serial] = r.of[kGun].judged != 0, s_judged[r.serial] = r.of[kGun].depth, s_gap[r.serial] = r.of[kGun].gap, s_leap[r.serial] = r.of[kGun].leap, s_free[r.serial] = r.of[kGun].freeFor;
        };
        int row = 3;
        for (const Course& c : courses) {
            Both b(g);
            for (Box x : c.boxes) {
                for (int i = 0; i < 3; ++i)
                    x.at[i] += static_cast<float>(b.s.body[i]);
                b.s.boxes.push_back(x);
            }
            std::memcpy(b.s.way, c.way, 12);
            g_said.clear();
            std::fill(std::begin(s_known), std::end(s_known), false);
            std::vector<float> truth{0.0f};
            for (int n = 0; n < 72 * 3; ++n) {
                const float t = std::clamp((n - 36) / 72.0f, 0.0f, 1.0f);
                for (int i = 0; i < 3; ++i)
                    b.s.grip[i] = c.from[i] + (c.to[i] - c.from[i]) * t;
                b.Picture();
                truth.push_back(Deepest(b.s));
            }
            float most = 0.0f, mostTruth = 0.0f, gapMost = 0.0f, leapMost = 0.0f, under = 0.0f;
            int madeUp = 0, missed = 0, known = 0;
            for (size_t n = 1; n < truth.size(); ++n) {
                if (!s_known[n])
                    continue;
                ++known;
                most = std::fmax(most, s_judged[n]), mostTruth = std::fmax(mostTruth, truth[n]), gapMost = std::fmax(gapMost, s_gap[n]), leapMost = std::fmax(leapMost, s_leap[n]);
                madeUp += s_judged[n] > kIn && truth[n] < 0.0003f, missed += truth[n] > 0.004f && s_judged[n] < kIn && n > 1 && truth[n - 1] > 0.004f && s_judged[n - 1] < kIn;  // (every other line is asked from both ends in each picture: in two it has them all)
                if (s_judged[n] > kIn)
                    under = std::fmax(under, truth[n] - s_judged[n]);
            }
            char text[400];
            std::snprintf(text, sizeof(text), "%d pictures: the judge has it in by %.1f mm at the most%s; gap %.1f mm, leap %.1f cm", known, static_cast<double>(most * 1000.0f),
                          real ? "" : (", in truth " + std::to_string(mostTruth * 1000.0f).substr(0, 4) + "; " + std::to_string(madeUp) + " made up, " + std::to_string(missed) + " missed, " +
                                       std::to_string(under * 1000.0f).substr(0, 4) + " short of it at the most").c_str(), static_cast<double>(gapMost * 1000.0f), static_cast<double>(leapMost * 100.0f));
            Report(name(row++), c.what, known > 180 && (real || (!madeUp && !missed && under < 0.012f)), "%s", text);
        }
        if (real) {
            solidjudgerun::g_testRecord = nullptr;
            continue;
        }
        // ---- The hands wandering by themselves (solidfuzz.h) in a corner full of things, by the rules of the day: the same seed the same way, and what the judge says of it beside the truth ----
        for (const uint32_t seed : {0u, 1u, 2u, 3u, 4u, 5u, 6u}) {  // (0: with nothing there)
            uint64_t sums[2] = {};
            char text[400] = {};
            bool good = false;
            for (int round = 0; round < 2; ++round) {
                Both b(g);
                for (Box x : {Block3(-0.50f, 0.60f, 0.0f, 1.10f, -1.30f, -0.55f, 77), Block3(0.42f, 0.50f, 0.0f, 2.2f, -0.55f, -0.47f, 78), Block3(-0.9f, -0.35f, 0.9f, 1.4f, -0.9f, -0.4f, 79),
                              Block3(-0.6f, 0.6f, 1.75f, 1.80f, -1.2f, -0.45f, 80)}) {
                    for (int i = 0; i < 3; ++i)
                        x.at[i] += static_cast<float>(b.s.body[i]);
                    if (seed)
                        b.s.boxes.push_back(x);
                }
                solidfuzz::Word word;
                word.on = true, word.seed = seed, word.seconds = 40.0f;
                solidfuzz::Wander wander;
                wander.Start(word);
                std::fill(std::begin(s_known), std::end(s_known), false);
                std::vector<float> truth{0.0f};
                struct At {
                    float pose[12] = {}, to[3] = {}, origin[3] = {};
                };
                std::vector<At> places(1);
                int lags = 0, lagsLooked = 0, lagsWrong = 0, gapsLooked = 0, gapsWrong = 0;
                int in = 0, leaps = 0, gaps = 0, known = 0, missed = 0, madeUp = 0, run = 0, longest = 0;
                float most = 0.0f, leap = 0.0f, gap = 0.0f;
                for (int n = 0; n < 72 * 40; ++n) {
                    float held[2][3] = {};
                    solidjudgerun::Held(kGun, held[1]);
                    solidfuzz::Hand hands[2];
                    wander.Step(1.0f / 72.0f, held, hands);
                    const solidfuzz::Hand& h = hands[1];
                    b.s.grip[0] = h.at[0], b.s.grip[1] = 1.6f + h.at[1], b.s.grip[2] = h.at[2];
                    b.s.way[0] = -std::sin(h.yaw) * std::cos(h.up), b.s.way[1] = std::sin(h.up), b.s.way[2] = -std::cos(h.yaw) * std::cos(h.up);
                    b.Picture();
                    truth.push_back(round ? 0.0f : Deepest(b.s));
                    At at;
                    std::memcpy(at.pose, b.s.drawnGun, sizeof(at.pose)), std::memcpy(at.origin, b.s.drawnOrigin, sizeof(at.origin));
                    for (int i = 0; i < 3; ++i)
                        at.to[i] = b.s.realTip[i] - b.s.drawnTip[i];
                    places.push_back(at);
                    for (int i = 0; i < 12; ++i) {
                        uint32_t bits;
                        std::memcpy(&bits, &b.s.drawnGun[i], 4);
                        sums[round] = sums[round] * 1099511628211ull + bits;
                    }
                }
                if (round)
                    continue;
                for (size_t n = 1; n < truth.size() && n < 4000; ++n) {
                    if (!s_known[n])
                        continue;
                    ++known, in += s_judged[n] > kIn, leaps += s_leap[n] > kLeap, gaps += s_gap[n] > kGapGun;
                    most = std::fmax(most, s_judged[n]), leap = std::fmax(leap, s_leap[n]), gap = std::fmax(gap, s_gap[n]);
                    madeUp += s_judged[n] > 0.004f && truth[n] < 0.0003f;
                    const bool miss = n > 1 && truth[n] > 0.006f && truth[n - 1] > 0.006f && s_judged[n] < kIn && s_judged[n - 1] < kIn;
                    missed += miss, run = miss ? run + 1 : 0, longest = std::max(longest, run);
                    // (Is there really air? The gun's blocks 5 mm on toward the hand, for some of them.)
                    if (s_gap[n] > kGapGun && gaps % 8 == 0) {
                        Sim along = b.s;
                        std::memcpy(along.drawnOrigin, places[n].origin, sizeof(places[n].origin)), std::memcpy(along.drawnGun, places[n].pose, sizeof(places[n].pose));
                        for (int i = 0; i < 3; ++i)
                            along.drawnGun[i * 4 + 3] += places[n].to[i] * kGapGun / std::fmax(solidjudge::Length(places[n].to), kGapGun);
                        ++gapsLooked, gapsWrong += Deepest(along) > 0.0005f;
                    }
                    // (Is the way really free? The gun's blocks taken along it, for some of them.)
                    if (s_free[n] > kLagFor && lags++ % 8 == 0) {
                        Sim along = b.s;
                        float worst = 0.0f;
                        std::memcpy(along.drawnOrigin, places[n].origin, sizeof(places[n].origin));
                        for (int k = 1; k <= 6; ++k) {
                            std::memcpy(along.drawnGun, places[n].pose, sizeof(places[n].pose));
                            for (int i = 0; i < 3; ++i)
                                along.drawnGun[i * 4 + 3] += places[n].to[i] * static_cast<float>(k) / 6.0f;
                            worst = std::fmax(worst, Deepest(along));
                        }
                        ++lagsLooked, lagsWrong += worst > 0.004f;
                        if (argc > 2 && worst > 0.004f)
                            std::printf("   seed %u, %d: held back for %.2f s by %.0f mm, the way %.1f mm in\n", seed, static_cast<int>(n), static_cast<double>(s_free[n]),
                                        static_cast<double>(solidjudge::Length(places[n].to) * 1000.0f), static_cast<double>(worst * 1000.0f));
                    }
                }
                good = !seed ? known > 72 * 35 && !in && !leaps && !gaps && !wander.Pressed() : known > 72 * 35 && wander.Pressed() > 10 && madeUp * 200 <= known && longest <= 24 && lagsWrong * 4 <= lagsLooked + 4 && gapsWrong * 10 <= gapsLooked + 5;  // (a corner between its lines is found when those across it come by there: within a third of a second)
                std::snprintf(text, sizeof(text), "%d pictures, pressed %d ways: in for %d (%.0f mm at the most), leaps %d (%.0f cm), gaps %d (%.0f mm; %d looked at, %d with no air); made up %d, missed %d (%d on end); hanging back %d (%d looked at, %d with something in the way)", known, wander.Pressed(), in,
                              static_cast<double>(most * 1000.0f), leaps, static_cast<double>(leap * 100.0f), gaps, static_cast<double>(gap * 1000.0f), gapsLooked, gapsWrong, madeUp, missed, longest, lags, lagsLooked, lagsWrong);
            }
            char l[8];
            std::snprintf(l, sizeof(l), "F%u", seed);
            Report(l, seed ? "the hand with the gun wandering 40 s among a crate, a post, a box and a shelf: the same seed the same way, the judge as the truth has it" : "the same with nothing there: not a fault", good && sums[0] == sums[1], "%s%s", text,
                   sums[0] == sums[1] ? "" : "; NOT the same twice");
        }
        solidjudgerun::g_testRecord = nullptr;
        // ---- Leaps, hanging back, trembling: the gun drawn elsewhere than the hands have it, the soldier walking and turning, nothing near ----
        struct Way {
            const char* what;
            std::function<void(Both&, int)> go;
            int leaps, leapsMost;  // so many pictures of each: the least, the most
            int lags, lagsMost;
            int turns, turnsMost;
        };
        const Way ways[] = {
            {"nothing: he walks at 3 m/s and turns, the hand swung at 2 m/s", [](Both& b, int n) { b.s.grip[0] = 0.12f + 0.2f * std::sin(n * 0.14f); }, 0, 0, 0, 0, 0, 0},
            {"drawn 5 cm aside at once, and back at once", [](Both& b, int n) { b.push[0] = n >= 100 && n < 105 ? 0.05f : 0.0f; }, 1, 2, 0, 0, 0, 0},  // (back again it may be the way he walks: his own step then counts for it)
            {"2 cm behind for half a second, the way free", [](Both& b, int n) { b.push[1] = n >= 100 && n < 136 ? std::fmin(0.02f, (n - 100) * 0.002f) : 0.0f; }, 0, 0, 10, 36, 0, 0},
            {"trembling by 8 mm, 12 times a second", [](Both& b, int n) { b.push[0] = n >= 100 && n < 172 && n / 3 % 2 ? 0.008f : 0.0f; }, 0, 0, 0, 0, 30, 90},
            {"5 cm aside at once as weapon.txt is read again: another word's doing", [](Both& b, int n) {
                 if (char same[] = "solidjudge 1"; n == 100)
                     solidjudgerun::ReadWord(same);
                 b.push[0] = n >= 100 && n < 104 ? 0.05f : 0.0f;
             }, 0, 0, 0, 0, 0, 0},
            {"the hand itself trembling so", [](Both& b, int n) { b.s.grip[0] = 0.12f + (n >= 100 && n < 172 && n / 3 % 2 ? 0.008f : 0.0f); }, 0, 0, 0, 0, 0, 0},
        };
        static int s_kinds[kKinds];
        static float s_most[kKinds];
        solidjudgerun::g_testRecord = [](const void* record) {
            Fault f[kThings * kKinds];
            const int n = FaultsOf(*static_cast<const Record*>(record), f);
            for (int i = 0; i < n; ++i)
                ++s_kinds[f[i].kind], s_most[f[i].kind] = std::fmax(s_most[f[i].kind], f[i].much);
        };
        int which = 1;
        for (const Way& w : ways) {
            Both b(g);
            b.s.words.gun = false, b.s.walk[0] = 2.0f, b.s.walk[2] = -2.2f, b.s.stickTurn = 120.0f;
            std::fill(std::begin(s_kinds), std::end(s_kinds), 0), std::fill(std::begin(s_most), std::end(s_most), 0.0f);
            for (int n = 0; n < 240; ++n)
                w.go(b, n), b.Picture();
            for (int n = 0; n < 40 && w.lags; ++n)  // (what came late)
                b.Picture();
            char l[8];
            std::snprintf(l, sizeof(l), "L%d", which++);
            Report(l, w.what, s_kinds[kLeapt] >= w.leaps && s_kinds[kLeapt] <= w.leapsMost && s_kinds[kLagged] >= w.lags && s_kinds[kLagged] <= w.lagsMost && s_kinds[kShook] >= w.turns &&
                   s_kinds[kShook] <= w.turnsMost && !s_kinds[kSank] && !s_kinds[kGapped], "%d leaps (%.1f cm), %d pictures hanging back (%.1f mm), %d trembling", s_kinds[kLeapt],
                   static_cast<double>(s_most[kLeapt] * 100.0f), s_kinds[kLagged], static_cast<double>(s_most[kLagged] * 1000.0f), s_kinds[kShook]);
        }
        // ---- Held 12 cm out by a man its rays go through: the rules', no hanging back; the same with nobody there: that ----
        {
            int lags[2] = {}, by = 0;
            static int s_by;
            for (int man = 0; man < 2; ++man) {
                Both b(g);
                b.s.words.gun = false;
                std::fill(std::begin(s_kinds), std::end(s_kinds), 0), s_by = 0;
                solidjudgerun::g_testRecord = [](const void* record) {
                    const Record& r = *static_cast<const Record*>(record);
                    Fault f[kThings * kKinds];
                    const int n = FaultsOf(r, f);
                    for (int i = 0; i < n; ++i)
                        ++s_kinds[f[i].kind];
                    s_by += (r.of[kGun].judged & kByOther) != 0;
                };
                for (int n = 0; n < 160; ++n) {
                    b.push[2] = n < 60 ? 0.0f : std::fmin(0.12f, (n - 60) * 0.005f);  // (the hands 12 cm further on, the way he looks: -z)
                    if (n == 50 && man) {
                        const float tip[3] = {0.0f, 0.045f, g.muzzle};
                        float at[3];
                        Place(b.s.drawnGun, tip, at);
                        for (int i = 0; i < 3; ++i)
                            at[i] += b.s.drawnOrigin[i];
                        b.world.men.push_back(Block3(at[0] - 0.5f, at[0] + 0.5f, at[1] - 1.5f, at[1] + 0.5f, at[2] - 0.45f, at[2] + 0.11f, 99));
                    }
                    b.Picture();
                }
                lags[man] = s_kinds[kLagged], by = s_by;
            }
            Report("L7", "held out by a man, whom its rays go through: no hanging back; with nobody there: that", lags[0] > 40 && !lags[1] && by > 40, "%d pictures with nobody, %d with him (%d held by him)", lags[0], lags[1], by);
        }
        // ---- "solidjudge 2", a ray 8 us, half a millisecond a step: the gun is looked at to its end all the same ----
        {
            char two[] = "solidjudge 2", one[] = "solidjudge 1";
            solidjudgerun::ReadWord(two);
            static int s_cuts, s_right, s_asked;
            for (const bool pressed : {false, true}) {
                s_cuts = s_right = s_asked = 0, g_mostStep = 0.0f;
                solidjudgerun::g_testRecord = [](const void* record) {
                    const RecordOf& q = static_cast<const Record*>(record)->of[kGun];
                    s_cuts += (q.judged & kCuts) != 0, s_asked += (q.judged & kAsked) != 0, s_right += (q.judged & kCuts) && std::fabs(q.depth - 0.010f) < 0.0016f;
                };
                Both b(g);
                b.s.words.gun = false;
                for (int n = 0; n < 10; ++n)
                    b.Picture();
                const float under[3] = {0.0f, -0.062f, 0.35f};
                float at[3];
                Place(b.s.drawnGun, under, at);
                const float x = at[0] + b.s.drawnOrigin[0], top = at[1] + b.s.drawnOrigin[1] + 0.010f, z = at[2] + b.s.drawnOrigin[2];
                b.s.boxes.push_back(Block3(x - 1.0f, x + 1.0f, top - 0.3f, top, z - 0.05f, z + 0.05f, 77));
                for (int n = 0; n < 720; ++n) {
                    b.s.grip[1] -= pressed && n < 12 ? 0.004f : 0.0f;  // (the hands on down, what's drawn kept where it is)
                    b.push[1] += pressed && n < 12 ? 0.004f : 0.0f;
                    b.Picture();
                }
                Report(pressed ? "P2" : "P1", pressed ? "\"solidjudge 2\": the same pressed 5 cm on" : "\"solidjudge 2\": the launcher 10 mm in a lid is found, time and again, half a millisecond a step",
                       s_cuts > 720 / 24 && s_right > s_cuts * 9 / 10 && s_asked == s_cuts && g_mostStep < kMicrosPlay + 20.0f, "looked at in %d of 730 pictures, right in %d, whether it hovers in %d; %.0f us a step at the most", s_cuts,
                       s_right, s_asked, static_cast<double>(g_mostStep));
            }
            solidjudgerun::ReadWord(one);
        }
        // ---- The level over ----
        {
            Both b(g);
            for (int n = 0; n < 60; ++n)
                b.Picture();
            g_said.clear(), g_levelThere = 0;
            solidjudgerun::Step({++b.serial, 1.0f / 72.0f, kAsIs, kAsIs, false, nullptr, nullptr, nullptr, nullptr, false});
            const bool said = !Last("Judge: the level's over").empty();
            g_said.clear();
            solidjudgerun::Step({++b.serial, 1.0f / 72.0f, kAsIs, kAsIs, false, nullptr, nullptr, nullptr, nullptr, false});
            g_levelThere = 1;
            Report("Z0", "the level gone: the summary, once", said && g_said.empty(), "%d", said);
        }
        solidjudgerun::g_testRecord = nullptr;
    }
    // ---- The gloves in the game's own round: each laid 6 mm into a block, then held 8 mm over it by it, then clear of it ----
    {
        static RecordOf s_hand[2];
        solidjudgerun::g_testRecord = [](const void* record) {
            for (int s = 0; s < 2; ++s)
                if (const RecordOf& q = static_cast<const Record*>(record)->of[kLeft + s]; q.judged)
                    s_hand[s] = q;
        };
        World w;
        w.boxes.push_back(faced(0.0f));
        Box other = w.boxes[0];  // (its mirror image, for the right)
        other.at[0] = -other.at[0], other.yaw = -other.yaw;
        w.boxes.push_back(other);
        const float none[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        std::memcpy(g_seen, none, 48), g_seenOrigin[0] = g_seenOrigin[1] = g_seenOrigin[2] = 0.0f, g_haveSeen = true;
        uint32_t serial = 0;
        const auto lay = [&](float drawnIn, float wantedIn, bool arms) {
            s_hand[0] = s_hand[1] = RecordOf{};
            for (int n = 0; n < 12; ++n) {
                skin::HandTargets t;
                t.left = true, t.rightGlove = skin::kRightOwn;
                std::memcpy(t.leftPose, none, 48), std::memcpy(t.rightGlovePose, none, 48);
                for (auto& b : t.leftFingers)
                    std::memcpy(b, none, 48);
                for (auto& b : t.rightFingers)
                    std::memcpy(b, none, 48);
                for (int s = 0; s < 2; ++s) {
                    t.arm[s] = arms;
                    std::memcpy(t.forearm[s][0], none, 48);
                }
                float left[12], right[12];
                std::memcpy(left, none, 48), std::memcpy(right, none, 48);
                for (int i = 0; i < 3; ++i) {
                    const float n_ = skin.down[i], m = i ? n_ : -n_;
                    t.leftPose[i * 4 + 3] = n_ * drawnIn, t.rightGlovePose[i * 4 + 3] = m * drawnIn;
                    left[i * 4 + 3] = n_ * wantedIn, right[i * 4 + 3] = m * wantedIn;
                }
                ++serial;
                solidjudgerun::g_testClock += 1.0 / 72.0;
                solidjudgerun::Wanted(1, serial, left), solidjudgerun::Wanted(2, serial, right);
                solidjudgerun::Step({serial, 1.0f / 72.0f, none, none, false, &t, nullptr, nullptr, nullptr, false});
                Rays r(w);
                g_look(r);
            }
        };
        lay(0.006f, 0.006f, true);
        Report("H1", "both gloves 6 mm in: each by as much, by a finger or the palm", std::fabs(s_hand[0].depth - 0.006f) < 0.0012f && std::fabs(s_hand[1].depth - 0.006f) < 0.0025f, "%.1f mm (%s), %.1f mm (%s)",
               static_cast<double>(s_hand[0].depth * 1000.0f), PartText(s_hand[0].part), static_cast<double>(s_hand[1].depth * 1000.0f), PartText(s_hand[1].part));
        lay(-0.008f, 0.030f, true);
        Report("H2", "held 8 mm over what they press on: that gap", std::fabs(s_hand[0].gap - 0.008f) < 0.0012f && std::fabs(s_hand[1].gap - 0.008f) < 0.0025f && s_hand[0].depth < 0.0005f && s_hand[1].depth < 0.0005f,
               "%.1f and %.1f mm", static_cast<double>(s_hand[0].gap * 1000.0f), static_cast<double>(s_hand[1].gap * 1000.0f));
        lay(-0.0005f, 0.030f, false);
        Report("H3", "resting on it: neither", s_hand[0].gap < 0.0025f && s_hand[1].gap < 0.0025f && s_hand[0].depth < 0.001f && s_hand[1].depth < 0.002f, "gaps %.1f and %.1f mm, in %.1f and %.1f",
               static_cast<double>(s_hand[0].gap * 1000.0f), static_cast<double>(s_hand[1].gap * 1000.0f), static_cast<double>(s_hand[0].depth * 1000.0f), static_cast<double>(s_hand[1].depth * 1000.0f));
        solidjudgerun::g_testRecord = nullptr;
    }
    // ---- The wandering hands by themselves (solidfuzz.h) ----
    {
        char a[] = "solid 1\nsolidfuzz 7 30 1.5\nsolidfuzzy 3\n", off[] = "solidfuzz 0 0\n", bare[] = "solidfuzz 9\n";
        const solidfuzz::Word w = solidfuzz::Take(a), x = solidfuzz::Take(off), y = solidfuzz::Take(bare), z = solidfuzz::Take(nullptr);
        Report("W4", "\"solidfuzz <seed> <seconds> [m/s]\": its line taken out, off without it and with 0 seconds", w.on && w.seed == 7 && w.seconds == 30.0f && w.speed == 1.5f && !std::strstr(a, "fuzz 7") &&
               std::strstr(a, "solidfuzzy") && std::strstr(a, "solid 1") && !x.on && y.on && y.seconds == 60.0f && !z.on, "%d %d %d %d", w.on, x.on, y.on, z.on);
        float fast = 0.0f, far_ = 0.0f, lowest = 9.0f, most = 0.0f;
        int both = 0, pictures = 0;
        for (uint32_t seed = 1; seed <= 40; ++seed) {
            solidfuzz::Wander r;
            solidfuzz::Word word;
            word.on = true, word.seed = seed, word.seconds = 60.0f, word.speed = 2.0f;
            r.Start(word);
            solidfuzz::Hand was[2], now[2];
            const float shoulder[2][3] = {{-0.18f, -0.22f, 0.02f}, {0.18f, -0.22f, 0.02f}};
            for (int n = 0; r.Going(); ++n) {
                float held[2][3] = {};
                held[1][1] = (n / 100) % 2 ? -0.05f : 0.0f, held[0][2] = (n / 90) % 3 ? 0.0f : -0.08f;
                r.Step(1.0f / 72.0f, held, now);
                ++pictures, both += now[0].onGun;
                for (int s = 0; s < 2; ++s) {
                    if (n)
                        fast = std::fmax(fast, solidjudge::Apart(now[s].at, was[s].at) * 72.0f);
                    far_ = std::fmax(far_, solidjudge::Apart(now[s].at, shoulder[s]));
                    lowest = std::fmin(lowest, now[s].at[1]), most = std::fmax(most, now[s].at[1]);
                    was[s] = now[s];
                }
            }
        }
        // (0.54 m/s more while it's shaken by 12 mm.)
        Report("W5", "40 minutes of it: never faster than it's told, never out of the arm's reach, both hands on the gun now and then", fast < 2.6f && far_ < 0.66f && both > pictures / 10 && both < pictures / 2,
               "%.2f m/s, %.2f m from the shoulder, %.2f to %.2f m high, both on it %d%%", static_cast<double>(fast), static_cast<double>(far_), static_cast<double>(lowest), static_cast<double>(most), both * 100 / pictures);
    }
    // The open hand's speed as a runtime would tell it, and its way onto the gun.
    {
        float was[12], now[12], half[12], v[3], w[3];
        const float at0[3] = {0.1f, 1.2f, -0.3f}, at1[3] = {0.1f + 1.5f / 72.0f, 1.2f - 0.5f / 72.0f, -0.3f};
        PoseOf(0.4f, 0.0f, at0, was), PoseOf(0.4f + 2.0f / 72.0f, 0.0f, at1, now);
        solidfuzz::SpeedOf(was, now, 1.0f / 72.0f, v, w);
        const bool right = std::fabs(v[0] - 1.5f) < 0.01f && std::fabs(v[1] + 0.5f) < 0.01f && std::fabs(v[2]) < 0.01f && std::fabs(std::fabs(w[1]) - 2.0f) < 0.02f && std::fabs(w[0]) + std::fabs(w[2]) < 0.02f;
        float jump[3], spin[3];
        now[3] += 0.4f;
        solidfuzz::SpeedOf(was, now, 1.0f / 72.0f, jump, spin);
        solidfuzz::Between(was, now, 1.0f, half);
        float off = 0.0f;
        for (int i = 0; i < 12; ++i)
            off = std::fmax(off, std::fabs(half[i] - now[i]));
        solidfuzz::Between(was, now, 0.5f, half);
        const float x[3] = {half[0], half[4], half[8]}, y[3] = {half[1], half[5], half[9]};
        Report("W7", "the wandering hand's speed told, and its way from one place to another", right && !solidjudge::Length(jump) && off < 1e-4f && std::fabs(solidjudge::Length(x) - 1.0f) < 1e-4f && std::fabs(solidjudge::Dot(x, y)) < 1e-4f,
               "%.2f %.2f %.2f m/s, %.2f radians a second", static_cast<double>(v[0]), static_cast<double>(v[1]), static_cast<double>(v[2]), static_cast<double>(solidjudge::Length(w)));
    }
    g_said.clear();
    solidjudgerun::ReadWord(nullptr);
    for (const std::string& l : g_said)
        std::printf("  %s\n", l.c_str());
    Report("Z1", "off: the summary, and nobody asks for rays any more", !solidjudgerun::On() && !g_look && !Last("Judge: switched off").empty(), "%d lines", static_cast<int>(g_said.size()));
    Sleep(500);
    DeleteFileA(own);
    std::printf("%s: %d of %d checks failed\n", g_failed ? "FAILED" : "all right", g_failed, g_counted);
    return g_failed;
}
