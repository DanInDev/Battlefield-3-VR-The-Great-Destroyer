// Aiming through the sights while lying down (src/proneaim.h): the ground turns the gun about the eye instead of lifting it away from it. In solidtest's made-up
// world (tools/solidtest.cpp taken in whole, its main left out), the guns with their own hulls (src/gunbodies.h) and gloves on them, the frame stepped as
// src/solidrun.cpp steps it: the answers, proneaim.h, solid.h's gun, solid.h's floor; the rays' answers a picture or more late. In every picture:
//   in      how deep the drawn gun's or a glove's deepest place is in the ground (2 mm at the most)
//   off     how far the sights' line passes the eye further than the hands have it there (3 mm at the most wherever nothing close under the eye lifts it)
//   aim     how far the drawn aim is from the hands' own where the ground isn't touched (0.05 degrees at the most), and to the sides and in its tilt always
//   step    what the drawn gun turns and goes in a picture of its own, past the hands' own step
// Usage: proneaimtest [row] (that row picture by picture). The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include <array>
#include <memory>

#include "../src/gunbodies.h"
#include "../src/gunknock.h"
#include "../src/proneaim.h"
#include "../src/recoil.h"

namespace {

const char* g_only = nullptr;

// ---- The guns ----
struct Gun {
    const char* name;
    std::vector<std::array<float, 3>> hull;
    float right[3], left[3];                 // the palms on it
    float line[3], slope, rearZ, eyeZ;       // its sights' line, its rear, the eye along z
    bool magnified;
};
template <int N>
Gun Of(const char* name, const float (&hull)[N][3], std::array<float, 3> right, std::array<float, 3> left, std::array<float, 3> line, float up, float rearZ, float eyeZ, bool magnified) {
    Gun g;
    g.name = name;
    for (const auto& p : hull)
        g.hull.push_back({p[0], p[1], p[2]});
    std::copy(right.begin(), right.end(), g.right), std::copy(left.begin(), left.end(), g.left), std::copy(line.begin(), line.end(), g.line);
    g.slope = std::tan(up * kDeg), g.rearZ = rearZ, g.eyeZ = eyeZ, g.magnified = magnified;
    return g;
}
Gun M416() { return Of("M416, ACOG, M320", gunbody::kM416Hull, {-0.05f, -0.06f, 0.21f}, {0.03f, -0.12f, 0.49f}, {0.0f, 0.109f, 0.78f}, 1.2f, 0.10f, -0.10f, true); }
Gun Bare() { return Of("M416 without it", gunbodies::kM416BareHull, {-0.05f, -0.06f, 0.21f}, {0.03f, -0.01f, 0.56f}, {0.0f, 0.109f, 0.78f}, 1.2f, 0.10f, -0.10f, true); }
Gun M40() { return Of("M40A5", gunbodies::kM40a5Hull, {-0.0568f, -0.0793f, 0.2593f}, {0.0009f, -0.0433f, 0.6398f}, {0.0f, 0.1035f, 1.4237f}, 0.0f, 0.40f, 0.226f, true); }
Gun AsVal() { return Of("AS Val", gunbodies::kAsValHull, {-0.05f, -0.06f, 0.26f}, {0.02f, -0.02f, 0.60f}, {0.0f, 0.104f, 0.905f}, 0.0f, 0.25f, 0.10f, true); }
Gun Pkp() { return Of("PKP, its bipod and box", gunbodies::kPkpHull, {-0.05f, -0.06f, 0.26f}, {0.03f, -0.03f, 0.75f}, {0.0f, 0.1124f, 1.125f}, 0.14f, 0.35f, 0.13f, false); }
Gun Aks() { return Of("AKS-74u, irons", gunbodies::kAks74uHull, {-0.05f, -0.06f, 0.25f}, {0.02f, -0.01f, 0.52f}, {0.0f, 0.10f, 0.60f}, 0.0f, 0.35f, 0.13f, false); }
Gun M9() { return Of("M9", gunbodies::kM9Hull, {-0.02f, -0.03f, 0.02f}, {0.02f, -0.05f, 0.02f}, {0.0f, 0.075f, 0.18f}, 0.0f, 0.0f, -0.60f, false); }

// ---- The ground: a height for every place across, and boxes on it ----
struct Earth {
    std::function<float(float, float)> height = [](float, float) { return 0.0f; };  // from where he lies
    std::vector<Box> boxes;
    double at[3] = {1261.0, 66.0, -836.0};
    float Of(double x, double z) const { return height(static_cast<float>(x - at[0]), static_cast<float>(z - at[2])); }
    // How deep a place of the world is in it.
    float Deep(const double* p, float round) const {
        float deep = static_cast<float>(at[1] + Of(p[0], p[2]) - p[1]) + round;
        for (const Box& b : boxes) {
            float axis[3][3], least = 1e9f;
            Axes(b, axis);
            const float d[3] = {static_cast<float>(p[0] - at[0]) - b.at[0], static_cast<float>(p[1] - at[1]) - b.at[1], static_cast<float>(p[2] - at[2]) - b.at[2]};
            for (int k = 0; k < 3; ++k)
                least = std::fmin(least, b.half[k] - std::fabs(Dot(d, axis[k])));
            if (least > 0.0f)
                deep = std::fmax(deep, std::fmin(least, b.half[1] - Dot(d, axis[1])) + round);
        }
        return deep;
    }
    void Cast_(const float* from, const float* to, ground::SweepHit& hit) const {
        std::vector<Box> others;
        float a[3], b[3];
        for (int i = 0; i < 3; ++i)
            a[i] = static_cast<float>(from[i] - at[i]), b[i] = static_cast<float>(to[i] - at[i]);
        for (const Box& x : boxes) {  // (the game's own rays never meet what they begin in)
            float axis[3][3];
            Axes(x, axis);
            const float d[3] = {a[0] - x.at[0], a[1] - x.at[1], a[2] - x.at[2]};
            if (!(std::fabs(Dot(d, axis[0])) < x.half[0] && std::fabs(Dot(d, axis[1])) < x.half[1] && std::fabs(Dot(d, axis[2])) < x.half[2]))
                others.push_back(x);
        }
        Cast(others, a, b, hit);
        const float way[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, length = solid::Length(way);
        const int steps = std::max(2, static_cast<int>(length / 0.02f));
        float was = 0.0f;
        for (int k = 0; k <= steps; ++k) {
            const float t = static_cast<float>(k) / static_cast<float>(steps), over = a[1] + way[1] * t - height(a[0] + way[0] * t, a[2] + way[2] * t);
            if (k && was > 0.0f && over <= 0.0f) {
                float lo = static_cast<float>(k - 1) / static_cast<float>(steps), hi = t;
                for (int n = 0; n < 20; ++n) {
                    const float m = 0.5f * (lo + hi);
                    (a[1] + way[1] * m - height(a[0] + way[0] * m, a[2] + way[2] * m) > 0.0f ? lo : hi) = m;
                }
                if (hit.hit && hit.along < hi)
                    break;
                hit = ground::SweepHit{};
                hit.hit = true, hit.along = hi, hit.what = ground::kTerrain, hit.entity = 7, hit.material = 16658;
                for (int i = 0; i < 3; ++i)
                    hit.point[i] = a[i] + way[i] * hi;
                const float x = hit.point[0], z = hit.point[2], e = 0.004f;
                float n[3] = {-(height(x + e, z) - height(x - e, z)) / (2 * e), 1.0f, -(height(x, z + e) - height(x, z - e)) / (2 * e)};
                const float l = solid::Length(n);
                for (int i = 0; i < 3; ++i)
                    hit.normal[i] = n[i] / l;
                break;
            }
            was = over;
        }
        if (hit.hit)
            for (int i = 0; i < 3; ++i)
                hit.point[i] = static_cast<float>(hit.point[i] + at[i]);
    }
};

// What he does in a picture: his head and the gun as the hands have it, both by the eye.
struct Want {
    float yaw = 0.0f, pitch = 0.0f, roll = 0.0f;          // the gun's and the head's, degrees: to the left, up, tilted
    float eye[3] = {0.0f, 0.29f, 0.0f};                   // over the ground where he lies
    float shift[3] = {};                                  // the gun from that eye besides (m, the gun's own axes): off the sights
    bool lies = true, two = true, one = false;
    float works = FLT_MAX;                                // a hand at work so far off
    float crawl[2] = {}, turn = 0.0f;                     // m/s and degrees a second, the stick's
};

struct Rig {
    Gun gun;
    Earth earth;
    bool on = true, leftHanded = false, props = true;
    proneaim::Prop prop;
    float view = 0.0f, viewWas = 0.0f, upFastest = 0.0f, upJolt = 0.0f, upMost = 0.0f;  // the view's, this picture's (the last one's wish) and the one before's
    float hz = 72.0f, tremble = 0.0f, trembleTurn = 0.0f;
    int late = 1, loseEvery = 0;
    bool ahead = false;  // (how far up the view is said to be is a picture newer than where the room is)
    std::unique_ptr<solid::World> kept = std::make_unique<solid::World>();  // (some twenty rigs stand in main at once: too much for its stack)
    solid::World& world = *kept;
    solid::Switches words;
    proneaim::State state;
    proneaim::Out out;
    std::mt19937 dice{5};
    double body[3] = {1261.0, 66.0, -836.0};
    float bodyYaw = 0.0f;
    float mapWas[12] = {}, headWas[12] = {}, originWas[3] = {};
    bool pictured = false;
    double time = 0.0;
    int rays = 0, frames = 0, lost = 0;
    std::deque<std::pair<int, ground::FanAnswer>> fans;
    // This picture's.
    float raw[12] = {}, drawn[12] = {};  // the gun in the world less body, as the hands have it and as it's drawn
    float eyeAt[3] = {}, lift = 0.0f;
    double cost = 0.0, costMost = 0.0;
    std::function<void(const solid::World&, const solid::FrameIn&)> stepped;  // (what comes after the frame, as gunknockrun.cpp does)
    float shotOff = 0.0f, shotTurned = 0.0f;  // the shot's start and its way from the drawn sights' line
    std::vector<double> each;
    std::vector<std::array<float, 4>> gloves, *costs = nullptr;  // (costs: more of them, for S1)

    explicit Rig(const Gun& g) : gun(g) {
        words.gun = words.hands = true, words.corners = false;
        for (const float* palm : {gun.right, gun.left})
            for (int k = 0; k < 6; ++k)
                gloves.push_back({palm[0] * 0.4f + 0.02f * static_cast<float>(k % 3 - 1), palm[1] - (k < 3 ? 0.0f : 0.03f), palm[2] + (k < 3 ? -0.015f : 0.02f), 0.012f});
    }
    float Shake(float by) {
        std::normal_distribution<float> d(0.0f, by);
        return by > 0.0f ? d(dice) : 0.0f;
    }

    static constexpr float zAhead[3] = {0.0f, 0.0f, 1.0f};
    void Frame(const Want& w) {
        const float dt = 1.0f / hz;
        time += dt;
        body[0] += w.crawl[0] * dt, body[2] += w.crawl[1] * dt;
        body[1] = earth.at[1] + earth.Of(body[0], body[2]);
        bodyYaw += w.turn * kDeg * dt;
        solid::FrameIn in;
        in.dt = dt;
        in.now = static_cast<unsigned long long>(100000.0 + time * 1000.0);
        in.gap = !pictured;
        float headPose[12], fromHead[12], gunRoom[12], eyePose[12];
        PoseOf(w.yaw * kDeg, w.pitch * kDeg, w.eye, headPose, w.roll * kDeg);
        // (The left eye 3.2 cm to the left of the head's middle: the right one at the sights, or the left with the gun in the left hand.)
        const float half = leftHanded ? -0.032f : 0.032f;
        const float middle[3] = {-half, 0.0f, 0.0f};
        float at[3];
        solid::Turn(headPose, middle, at);
        for (int i = 0; i < 3; ++i)
            headPose[i * 4 + 3] = w.eye[i] + at[i];
        InverseOf(headPose, fromHead);
        std::memcpy(in.headPose, headPose, sizeof(headPose)), std::memcpy(in.fromHead, fromHead, sizeof(fromHead));
        float seenFrom[12], map[12], origin[3];
        if (pictured) {
            solid::Then(mapWas, headWas, seenFrom);
            in.seenFrom = seenFrom, in.seenOrigin = originWas;
        }
        // The gun: its line through that eye (its z the head's look turned round: the gun's x left, its z ahead).
        const float up = std::atan(gun.slope);
        PoseOf(w.yaw * kDeg + Shake(trembleTurn * kDeg), w.pitch * kDeg + Shake(trembleTurn * kDeg), w.eye, eyePose, w.roll * kDeg);
        const float flip[12] = {-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0};
        float raise[12];
        const float none[3] = {};
        PoseOf(0.0f, up, none, raise);
        solid::Then(eyePose, raise, gunRoom), solid::Then(gunRoom, flip, gunRoom);
        const float eyeOn[3] = {gun.line[0] + w.shift[0], gun.line[1] - gun.slope * (gun.eyeZ - gun.line[2]) + w.shift[1], gun.eyeZ + w.shift[2]};
        float off[3];
        solid::Turn(gunRoom, eyeOn, off);
        for (int i = 0; i < 3; ++i)
            gunRoom[i * 4 + 3] = w.eye[i] - off[i] + Shake(tremble);
        solid::Then(fromHead, gunRoom, in.gunPose);
        // The game's own: where the body is this picture (the room's floor at his ground).
        for (int i = 0; i < 3; ++i)
            origin[i] = static_cast<float>(std::lround(body[i]));
        const float place[3] = {static_cast<float>(body[0] - origin[0]), static_cast<float>(body[1] - origin[1]) + prop.now, static_cast<float>(body[2] - origin[2])};
        viewWas = view, view = prop.now;
        PoseOf(bodyYaw, 0.0f, place, map);
        in.gun = true, in.gunId = 77;
        float tip[3] = {0.0f, 0.0f, -1.0f};
        for (const auto& p : gun.hull)
            tip[2] = std::fmax(tip[2], p[2]);
        int n = 0;
        for (const auto& p : gun.hull)
            if (p[2] > tip[2] - 0.02f)
                tip[0] += p[0], tip[1] += p[1], ++n;
        tip[0] /= static_cast<float>(n), tip[1] /= static_cast<float>(n);
        std::memcpy(in.tip, tip, sizeof(tip)), std::memcpy(in.grip, tip, sizeof(tip));
        in.grip[2] = gun.right[2];
        std::memcpy(in.shotAt, gun.line, sizeof(in.shotAt));
        solid::Probe& guard = in.probe[in.probes++];
        guard.at[0] = tip[0], guard.at[1] = tip[1] - 0.036f, guard.at[2] = tip[2] * 0.6f;
        std::memcpy(guard.points[guard.n++], guard.at, sizeof(guard.at));
        for (int part = 0; part < 3; ++part) {
            const float from = part == 0 ? 0.5f * tip[2] : part == 1 ? -0.08f : -FLT_MAX, to = part == 0 ? FLT_MAX : part == 1 ? 0.5f * tip[2] : -0.08f;
            solid::Probe q;
            for (const auto& p : gun.hull)
                if (p[2] >= from && p[2] < to && q.n < solid::Probe::kMost) {
                    std::copy(p.begin(), p.end(), q.points[q.n++]);
                    for (int i = 0; i < 3; ++i)
                        q.at[i] += p[i];
                }
            if (!q.n)
                continue;
            for (float& a : q.at)
                a /= static_cast<float>(q.n);
            in.probe[in.probes++] = q;
        }
        in.prone = w.lies;
        in.haveShotEye = true;
        in.shotEye[0] = static_cast<float>(body[0]), in.shotEye[1] = static_cast<float>(body[1] + 0.29), in.shotEye[2] = static_cast<float>(body[2]);
        in.haveShoulder = true;
        const float shoulder[3] = {w.eye[0] + (leftHanded ? -0.12f : 0.12f), w.eye[1] - 0.12f, w.eye[2] + 0.05f};
        solid::Place(fromHead, shoulder, in.shoulder);
        // The answers due.
        ground::FanAnswer due;
        bool have = false;
        for (auto& q : fans)
            --q.first;
        while (!fans.empty() && fans.front().first <= 0)
            due = fans.front().second, have = true, fans.pop_front();
        // ---- As solidrun.cpp has it ----
        LARGE_INTEGER t0, t1, every;
        QueryPerformanceCounter(&t0);
        proneaim::In q;
        q.dt = in.dt, q.now = in.now, q.gap = in.gap;
        std::memcpy(q.pose, in.gunPose, sizeof(q.pose));
        float inverse[12];
        InverseOf(in.gunPose, inverse);
        for (int e = 0; e < 2; ++e) {
            const float x[3] = {e ? 0.032f : -0.032f, 0.0f, 0.0f};
            solid::Place(inverse, x, q.eyes[e]);
        }
        std::memcpy(q.line, gun.line, sizeof(q.line));
        q.slope = gun.slope, q.rearZ = gun.rearZ, q.both = w.two, q.magnified = gun.magnified, q.works = w.works;
        for (const auto& p : gun.hull)
            std::copy(p.begin(), p.end(), q.at[q.n]), q.round[q.n++] = proneaim::kClear;
        for (size_t k = 0; k < gloves.size(); ++k)
            if (w.two || k < 6)
                std::copy(gloves[k].begin(), gloves[k].begin() + 3, q.at[q.n]), q.round[q.n++] = gloves[k][3] + proneaim::kGloveClear;
        for (size_t k = 0; costs && k < costs->size(); ++k)
            std::copy((*costs)[k].begin(), (*costs)[k].begin() + 3, q.at[q.n]), q.round[q.n++] = (*costs)[k][3] + proneaim::kGloveClear;
        proneaim::Under(state, world.feet.have, world.feet.guessed, world.feet.at, world.feet.slope);
        for (int i = 0; have && i < due.n; ++i)
            proneaim::Answer(state, due.asked[i], due.hit[i], due.lost[i], due.at), proneaim::AnswerUp(prop, due.asked[i], due.hit[i], due.lost[i], due.at);
        q.aligned = solid::Aligned(q.eyes, gun.line, gun.slope, gun.rearZ);
        q.live = proneaim::Map(state, world, in, q.toWorld, q.origin) && on, q.lies = w.lies;
        q.falls = props ? proneaim::Falls(prop, dt) : 0.0f;
        out = proneaim::Step(state, q);
        if (props) {
            const float was = prop.speed;
            const double eyeNow[3] = {q.origin[0] + static_cast<double>(q.toWorld[3]), 0.0, q.origin[2] + static_cast<double>(q.toWorld[11])};
            proneaim::Going(prop, eyeNow, q.live, dt);
            proneaim::StepProp(prop, out.need, ahead ? view : viewWas, out.at, dt, in.now);
            upFastest = std::fmax(upFastest, std::fabs(prop.speed)), upJolt = std::fmax(upJolt, std::fabs(prop.speed - was) / dt), upMost = std::fmax(upMost, prop.now);
        }
        QueryPerformanceCounter(&t1), QueryPerformanceFrequency(&every);
        const double micros = static_cast<double>(t1.QuadPart - t0.QuadPart) * 1e6 / static_cast<double>(every.QuadPart);
        each.push_back(micros);
        cost += micros, costMost = std::fmax(costMost, micros), ++frames;
        float ownUp[3] = {};
        in.aligned = q.aligned, in.eyeSinks = out.eyeSinks;
        if (out.share > 0.0f) {
            in.turned = out.angle > 0.0f || out.lift > 0.0f, std::memcpy(in.unturned, in.gunPose, sizeof(in.unturned));
            solid::Then(out.turn, in.gunPose, in.gunPose);
            for (int i = 0; i < 3; ++i)
                in.gunPose[i * 4 + 3] += out.up[i], ownUp[i] = out.up[i];
            in.propped = out.leaves;
        }
        float move[3];
        solid::StepGun(world, words, in, have ? &due : nullptr, move);
        solid::HandIn both[2];
        for (int side = 0; side < 2; ++side) {
            solid::HandIn& h = both[side];
            const bool onIt = side == (leftHanded ? 0 : 1) || w.two;
            h.drawn = onIt, h.on = onIt, h.away = onIt ? -1.0f : FLT_MAX;
            const float* palm = side == (leftHanded ? 0 : 1) ? gun.right : gun.left;
            solid::Place(in.gunPose, palm, h.palm), solid::Place(in.gunPose, palm, h.wrist);
            std::memcpy(h.shoulder, in.shoulder, sizeof(h.shoulder)), h.haveShoulder = true;
            const size_t from = side == (leftHanded ? 0 : 1) ? 0 : 6;
            for (size_t k = 0; k < 6; ++k)
                solid::Place(in.gunPose, gloves[from + k].data(), h.centre[h.spheres]), h.radius[h.spheres++] = gloves[from + k][3];
        }
        solid::StepFloor(world, words, in, both);
        if (stepped)
            stepped(world, in);
        ground::Segment ask[ground::kFanMost];
        int asks = world.asks;
        std::copy(world.ask, world.ask + asks, ask);
        QueryPerformanceCounter(&t0);
        if (on)
            asks += proneaim::Ask(state, ask + asks, ground::kFanMost - asks);
        QueryPerformanceCounter(&t1);
        each.back() += static_cast<double>(t1.QuadPart - t0.QuadPart) * 1e6 / static_cast<double>(every.QuadPart);
        if (on && props && state.close) {
            const double eye[3] = {q.origin[0] + static_cast<double>(q.toWorld[3]), q.origin[1] + static_cast<double>(q.toWorld[7]), q.origin[2] + static_cast<double>(q.toWorld[11])};
            asks += proneaim::AskUp(prop, eye, viewWas, ask[asks]);
        }
        rays += asks - world.asks;
        ground::FanAnswer a;
        a.n = asks, a.at = in.now;
        for (int i = 0; i < asks; ++i) {
            a.asked[i] = ask[i];
            a.lost[i] = loseEvery && ++lost % loseEvery == 0;
            earth.Cast_(ask[i].from, ask[i].to, a.hit[i]);
        }
        fans.push_back({late, a});
        std::memcpy(mapWas, map, sizeof(map)), std::memcpy(headWas, headPose, sizeof(headPose)), std::memcpy(originWas, origin, sizeof(origin));
        pictured = true;
        // What's drawn.
        solid::Then(map, gunRoom, raw);
        for (int i = 0; i < 3; ++i)
            in.gunPose[i * 4 + 3] += move[i];
        float room[12];
        solid::Then(headPose, in.gunPose, room), solid::Then(map, room, drawn);
        drawn[7] += world.lift[0];
        lift = drawn[7];
        for (float* m : {raw, drawn})
            for (int i = 0; i < 3; ++i)
                m[i * 4 + 3] = static_cast<float>(static_cast<double>(m[i * 4 + 3]) + origin[i] - earth.at[i]);
        solid::Place(map, w.eye, eyeAt);
        if (world.shotHave && on && out.share >= 1.0f && world.lift[0] < 1e-4f && prop.speed == 0.0f) {  // (where the shot starts, and where it goes: solid.h's, less the ease of its own floor)
            float start[3], way[3];
            solid::Place(drawn, gun.line, start), solid::Turn(drawn, zAhead, way);
            for (int i = 0; i < 3; ++i)
                start[i] -= static_cast<float>(world.shot.muzzle[i] + world.room.origin[i] - earth.at[i]);
            shotOff = std::fmax(shotOff, solid::Length(start)), shotTurned = std::fmax(shotTurned, solid::Apart(way, world.shot.forward));
        }
        for (int i = 0; i < 3; ++i)
            eyeAt[i] = static_cast<float>(static_cast<double>(eyeAt[i]) + origin[i] - earth.at[i]);
    }
    float Deepest(const float* pose, bool two = true, int* which = nullptr, bool seenAlone = false) const {
        float worst = -1e9f;
        int k = 0;
        const auto add = [&](const float* own, float round) {
            float p[3];
            solid::Place(pose, own, p);
            float look[3];
            Aim(pose, look);
            const float level = std::hypot(look[0], look[2]);
            if (seenAlone && level > 0.1f && ((p[0] - eyeAt[0]) * look[0] + (p[2] - eyeAt[2]) * look[2]) / level < -proneaim::kUnseen) {
                ++k;
                return;  // (behind his eye)
            }
            const double at[3] = {earth.at[0] + p[0], earth.at[1] + p[1], earth.at[2] + p[2]};
            if (const float d = earth.Deep(at, round); d > worst) {
                worst = d;
                if (which)
                    *which = k;
            }
            ++k;
        };
        for (const auto& p : gun.hull)
            add(p.data(), 0.0f);
        for (size_t i = 0; i < gloves.size(); ++i)
            if (two || i < 6)
                add(gloves[i].data(), gloves[i][3]);
        return worst;
    }
    void Aim(const float* pose, float* f) const {
        const float along[3] = {0.0f, -gun.slope, 1.0f};
        solid::Turn(pose, along, f);
        const float n = solid::Length(f);
        for (int i = 0; i < 3; ++i)
            f[i] /= n;
    }
    // How far the sights' line passes the eye.
    float Off(const float* pose) const {
        float a[3], f[3];
        solid::Place(pose, gun.line, a), Aim(pose, f);
        const float d[3] = {eyeAt[0] - a[0], eyeAt[1] - a[1], eyeAt[2] - a[2]}, t = Dot(d, f);
        const float o[3] = {d[0] - t * f[0], d[1] - t * f[1], d[2] - t * f[2]};
        return solid::Length(o);
    }
};
float Between(const float* a, const float* b) {
    const float c[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    return std::atan2(solid::Length(c), Dot(a, b)) / kDeg;
}

struct Told {
    float in = -1.0f, off = 0.0f, aim = 0.0f, side = 0.0f, stepTurn = 0.0f, stepUp = 0.0f, over = 0.0f, lowest = 90.0f, lift = 0.0f;
    int counted = 0, good = 0;  // (pictures judged, those with both right)
    int by = -1, deep = 0, longest = 0;  // (pictures on end with more than 2 mm of it in)
};
// So many seconds of it: go(seconds) -> what he does; from: what's judged begins there.
float g_free = 0.012f;  // (over the ground by so much it isn't touched; more where it's bumpy: what's known of it is between the places met)
Told Run(Rig& r, float seconds, float from, const std::function<Want(float)>& go) {
    Told t;
    float aimWas[3] = {}, rawWas[3] = {}, atWas[3] = {}, rawAtWas[3] = {};
    bool have = false;
    for (int n = 0; n < static_cast<int>(seconds * r.hz); ++n) {
        const float s = static_cast<float>(n) / r.hz;
        const Want w = go(s);
        r.Frame(w);
        float aim[3], raw[3];
        r.Aim(r.drawn, aim), r.Aim(r.raw, raw);
        int by = -1;
        const float in = r.Deepest(r.drawn, w.two, &by, r.out.share >= 1.0f), rawIn = r.Deepest(r.raw, w.two), off = r.Off(r.drawn), offRaw = r.Off(r.raw);
        const float grip[3] = {r.gun.right[0], r.gun.right[1], r.gun.right[2]};
        float at[3], rawAt[3];
        solid::Place(r.drawn, grip, at), solid::Place(r.raw, grip, rawAt);
        const float stepTurn = have ? std::fmax(Between(aim, aimWas) - Between(raw, rawWas), 0.0f) : 0.0f;
        const float stepUp = have ? std::fmax(solid::Apart(at, atWas) - solid::Apart(rawAt, rawAtWas), 0.0f) : 0.0f;
        std::memcpy(aimWas, aim, sizeof(aim)), std::memcpy(rawWas, raw, sizeof(raw)), std::memcpy(atWas, at, sizeof(at)), std::memcpy(rawAtWas, rawAt, sizeof(rawAt));
        have = true;
        const float pitch = std::asin(solid::Within(aim[1], -1.0f, 1.0f)) / kDeg;
        if (g_only)
            std::printf("  %6.3f s: raw %5.1f deep %6.1f mm; drawn at %6.2f, in %6.1f mm (place %d), off %5.1f mm, turned %5.2f, lifted %4.1f (its own %4.1f), share %.2f, touch %d, step %.2f deg %.1f mm; rays %d; up %.1f\n",
                        static_cast<double>(s), static_cast<double>(std::asin(raw[1]) / kDeg), static_cast<double>(rawIn * 1000), static_cast<double>(pitch), static_cast<double>(in * 1000), by, static_cast<double>(off * 1000),
                        static_cast<double>(r.out.angle / kDeg), static_cast<double>(r.world.lift[0] * 1000), static_cast<double>(r.out.lift * 1000), static_cast<double>(r.out.share), r.out.touch, static_cast<double>(stepTurn),
                        static_cast<double>(stepUp * 1000), r.rays, static_cast<double>(r.view * 100));
        if (s < from)
            continue;
        if (in > t.in)
            t.in = in, t.by = by;
        t.deep = in > 0.002f ? t.deep + 1 : 0, t.longest = std::max(t.longest, t.deep);
        ++t.counted, t.good += in < 0.002f && off - offRaw - r.out.lift - r.world.lift[0] < 0.003f;
        t.off = std::fmax(t.off, off - offRaw - r.out.lift - r.world.lift[0]);
        t.lift = std::fmax(t.lift, r.out.lift + r.world.lift[0]);
        if (rawIn < -g_free)
            t.aim = std::fmax(t.aim, Between(aim, raw));
        const float a[3] = {aim[0], 0.0f, aim[2]}, b[3] = {raw[0], 0.0f, raw[2]};
        t.side = std::fmax(t.side, Between(a, b));
        t.stepTurn = std::fmax(t.stepTurn, stepTurn), t.stepUp = std::fmax(t.stepUp, stepUp);
        t.lowest = std::fmin(t.lowest, pitch);
        if (r.out.angle > 0.002f)
            t.over = std::fmax(t.over, -in);
    }
    return t;
}
bool Good(const Told& t, float lift = 0.003f, int deep = 0, float in = 0.002f, float off = 0.003f) {
    return (t.in < in || t.longest <= deep) && t.off < off && t.lift < lift + 0.0005f && t.aim < 0.05f && t.side < 0.05f && t.stepTurn < 3.0f && t.stepUp < 0.02f;
}
void Say(const char* id, const char* what, bool pass, const Told& t, const Rig& r) {
    Report(id, what, pass, "%s: %.1f mm in the ground at the most (place %d; %d pictures on end), the line %.1f mm further off the eye than lifted, the aim %.3f deg off where it's free and %.3f to the side, a step of its own %.2f deg and %.1f mm; aimed down to %.1f, the view up %.1f cm (%.2f m/s, %.1f m/s2 at the most), lifted %.1f mm at the most; at the most %.1f mm over it turned; %.1f rays and %.0f us a picture (%.0f)",
           r.gun.name, static_cast<double>(t.in * 1000), t.by, t.longest, static_cast<double>(t.off * 1000), static_cast<double>(t.aim), static_cast<double>(t.side), static_cast<double>(t.stepTurn), static_cast<double>(t.stepUp * 1000),
           static_cast<double>(t.lowest), static_cast<double>(r.upMost * 100), static_cast<double>(r.upFastest), static_cast<double>(r.upJolt), static_cast<double>(t.lift * 1000), static_cast<double>(t.over * 1000), static_cast<double>(r.rays) / std::max(1, r.frames), r.cost / std::max(1, r.frames), r.costMost);
}
bool Row(const char* id) { return !g_only || std::strcmp(g_only, id) == 0; }

float Level(float, float) { return 0.0f; }
float Bumps(float x, float z) { return 0.012f * std::sin(x * 9.0f) * std::cos(z * 7.0f + 1.0f) + 0.006f * std::sin(x * 21.0f + z * 17.0f); }

// Head and hands turned about the eye: down to 30, up to 20, to both sides 40, tilted 25 either way.
Want Sweep(float s, float eye) {
    Want w;
    w.eye[1] = eye;
    const float t = std::fmax(s - 1.0f, 0.0f);
    w.pitch = -5.0f + 25.0f * std::sin(t * 1.3f);
    w.yaw = 40.0f * std::sin(t * 0.7f);
    w.roll = 25.0f * std::sin(t * 0.9f + 0.4f) * std::fmin(t, 1.0f);
    return w;
}

}  // namespace

int main(int argc, char** argv) {
    g_only = argc > 1 ? argv[1] : nullptr;
    const std::vector<Gun> guns = {M416(), Bare(), M40(), AsVal(), Pkp(), Aks(), M9()};
    char id[16];
    for (int bumpy = 0; bumpy < 2; ++bumpy)
        for (size_t k = 0; k < guns.size(); ++k) {
            std::snprintf(id, sizeof(id), "%c%zu", bumpy ? 'B' : 'A', k + 1);
            if (!Row(id))
                continue;
            Rig r(guns[k]);
            if (bumpy)
                r.earth.height = Bumps;
            g_free = bumpy ? 0.040f : 0.012f;
            const Told t = Run(r, 21.0f, 0.5f, [](float s) { return Sweep(s, 0.29f); });
            Say(id, bumpy ? "head and hands turned about the eye, bumpy ground" : "head and hands turned about the eye, level ground", Good(t, guns[k].magnified ? proneaim::kLiftScope : proneaim::kLiftIrons), t, r);
        }
    g_free = 0.040f;
    const auto swing = [](float s, float down) {
        Want w;
        w.pitch = -down + 6.0f * std::sin(s * 1.7f), w.yaw = 30.0f * std::sin(s * 0.9f);
        return w;
    };
    const auto one = [&](const char* row, const char* what, Rig& r, float seconds, const std::function<Want(float)>& go, int deep = 0, float lift = -1.0f) {
        const Told t = Run(r, seconds, 0.5f, go);
        Say(row, what, Good(t, lift >= 0.0f ? lift : r.gun.magnified ? proneaim::kLiftScope : proneaim::kLiftIrons, deep), t, r);
    };
    // ---- What isn't level ----
    if (Row("C1")) {
        Rig r(M416());
        r.earth.boxes.push_back({{0.0f, 0.0f, -1.95f}, {3.0f, 0.10f, 1.0f}});
        one("C1", "crawling up to a kerb 10 cm high", r, 4.0f, [&](float s) {
            Want w = swing(s, 4.0f);
            w.crawl[1] = s > 1.0f && s < 2.5f ? -0.35f : 0.0f;
            return w;
        }, 6);
    }
    if (Row("C2")) {
        Rig r(M40());
        r.earth.boxes.push_back({{0.1f, 0.05f, -0.85f}, {0.5f, 0.10f, 0.12f}});
        const Told t = Run(r, 14.0f, 0.5f, [&](float s) {
            Want w = swing(s, 6.0f);
            w.yaw = 40.0f * std::sin(s * 0.9f);
            return w;
        });
        const float right = static_cast<float>(t.good) / static_cast<float>(t.counted);
        // (0.95 in the original: its own sources, built and run on this PC, come to the same 0.91.)
        Report("C2", "a sandbag 15 cm high before him, over it and past its ends (swung against its side solid.h holds the gun off it, as it does at any wall, till it's over)", right > 0.90f && t.stepTurn < 3.0f && t.side < 0.05f && t.in < 0.010f && t.longest < 8,
               "%s: %.0f of a hundred pictures with the line within 3 mm of the eye and nothing in it; else %.0f mm off and %.0f mm in at the most, %d pictures on end; a turn of its own %.2f deg a picture", r.gun.name, static_cast<double>(right * 100),
               static_cast<double>(t.off * 1000), static_cast<double>(t.in * 1000), t.longest, static_cast<double>(t.stepTurn));
    }
    if (Row("C3")) {
        Rig r(M416());
        r.earth.height = [](float, float z) { return z < -0.4f ? 0.16f * (-0.4f - z) : 0.0f; };
        one("C3", "ground that rises 9 degrees before him", r, 14.0f, [&](float s) { return swing(s, 4.0f); });
    }
    if (Row("C4")) {
        Rig r(M416());
        r.earth.height = [](float, float z) { return 0.30f * z; };
        one("C4", "ground that falls away 17 degrees", r, 14.0f, [&](float s) { return swing(s, 20.0f); });
    }
    if (Row("C5")) {
        Rig r(M40());
        r.earth.height = [](float, float z) { return z < -0.45f ? -6.0f : 0.0f; };
        one("C5", "a roof's edge 45 cm before him", r, 14.0f, [&](float s) { return swing(s, 14.0f); });
    }
    // ---- On his way ----
    for (int k = 0; k < 3; ++k) {
        std::snprintf(id, sizeof(id), "D%d", k + 1);
        if (!Row(id))
            continue;
        Rig r(k == 1 ? M40() : k == 2 ? Aks() : M416());
        r.earth.height = Bumps;
        one(id, "crawling a metre a second and turning 60 degrees a second, bumpy ground", r, 12.0f, [&](float s) {
            Want w = swing(s, 6.0f);
            w.crawl[0] = 0.7f * std::sin(s * 0.6f), w.crawl[1] = -0.8f * std::cos(s * 0.6f), w.turn = 60.0f * std::sin(s * 0.8f);
            return w;
        });
    }
    // ---- One hand, the left hand, answers late and lost, slow and quick headsets ----
    if (Row("E1")) {
        Rig r(M416());
        one("E1", "one hand alone", r, 14.0f, [&](float s) {
            Want w = swing(s, 10.0f);
            w.two = false;
            return w;
        });
    }
    if (Row("E2")) {
        Rig r(M416());
        r.leftHanded = true;
        r.earth.height = Bumps;
        one("E2", "the gun in the left hand, the left eye", r, 14.0f, [&](float s) { return swing(s, 10.0f); });
    }
    for (int k = 0; k < 4; ++k) {
        std::snprintf(id, sizeof(id), "K%d", k + 1);
        if (!Row(id))
            continue;
        const float hz[4] = {45.0f, 72.0f, 90.0f, 120.0f};
        Rig r(k % 2 ? M40() : M416());
        r.earth.height = Bumps, r.hz = hz[k], r.late = k == 0 ? 2 : 3, r.loseEvery = 5, r.ahead = true;
        char what[96];
        std::snprintf(what, sizeof(what), "%.0f pictures a second, the answers %d late, every fifth lost", static_cast<double>(r.hz), r.late);
        one(id, what, r, 14.0f, [&](float s) { return swing(s, 8.0f); });
    }
    // ---- To the sights and away, a hand at work, up from the ground: nothing jumps, and away from the sights it's the ground's lift as before ----
    for (int k = 0; k < 4; ++k) {
        std::snprintf(id, sizeof(id), "F%d", k + 1);
        if (!Row(id))
            continue;
        Rig r(k == 3 ? M40() : M416()), old(r.gun);
        old.on = false, r.props = false;  // (the view left where it is: against the old way)
        float turn = 0.0f, up = 0.0f, upWas = 0.0f, oldWas[3] = {}, apart = 0.0f, in = -1.0f, off = 0.0f, wasTurn[3], was[3], rawWas[3], wasRaw[3];
        for (int n = 0; n < 72 * 8; ++n) {
            const float s = static_cast<float>(n) / 72.0f, away = solid::Smooth(1.5f, 1.8f, s) - solid::Smooth(4.0f, 4.3f, s) + solid::Smooth(6.0f, 6.2f, s);
            Want w;
            w.pitch = -15.0f;
            if (k == 0 || k == 3)
                w.shift[1] = 0.22f * away, w.shift[0] = 0.12f * away, w.eye[1] = 0.32f;
            else if (k == 1)
                w.works = 0.6f - 0.6f * away;
            else
                w.lies = away < 0.05f, w.eye[1] = 0.29f + 0.9f * away;
            r.Frame(w), old.Frame(w);
            float aim[3], raw[3], at[3], rawAt[3];
            r.Aim(r.drawn, aim), r.Aim(r.raw, raw), solid::Place(r.drawn, r.gun.right, at), solid::Place(r.raw, r.gun.right, rawAt);
            if (g_only)
                std::printf("  %6.3f s: away %.2f share %.2f turned %5.2f lifted %.1f and %.1f; old %.1f; in %.1f, off %.1f; %.1f mm from the old way; step %.1f\n", static_cast<double>(s), static_cast<double>(away), static_cast<double>(r.out.share),
                            static_cast<double>(r.out.angle / kDeg), static_cast<double>(r.out.lift * 1000), static_cast<double>(r.world.lift[0] * 1000), static_cast<double>(old.world.lift[0] * 1000),
                            static_cast<double>(r.Deepest(r.drawn) * 1000), static_cast<double>(r.Off(r.drawn) * 1000), 0.0, [&] { float d[3]; for (int i = 0; i < 3; ++i) d[i] = n ? (at[i] - was[i]) - (rawAt[i] - wasRaw[i]) : 0.0f; return static_cast<double>(std::fmin(solid::Length(d), solid::Apart(at, was)) * 1000); }());
            if (n > 36) {
                turn = std::fmax(turn, Between(aim, wasTurn) - Between(raw, rawWas));
                float d[3];
                for (int i = 0; i < 3; ++i)
                    d[i] = (at[i] - was[i]) - (rawAt[i] - wasRaw[i]);
                up = std::fmax(up, std::fmin(solid::Length(d), solid::Apart(at, was)));  // (held where it is by the ground while the hands go on down is no step of its own)
                float o[3], e[3];
                solid::Place(old.drawn, r.gun.right, o);
                for (int i = 0; i < 3; ++i)
                    e[i] = (o[i] - oldWas[i]) - (rawAt[i] - wasRaw[i]);
                upWas = std::fmax(upWas, solid::Length(e));
                if (r.out.share >= 1.0f && away < 0.001f && w.lies)
                    in = std::fmax(in, r.Deepest(r.drawn, true, nullptr, true)), off = std::fmax(off, r.Off(r.drawn));
            }
            if ((s > 3.0f && s < 4.0f) || s > 7.5f)
                for (int i = 0; i < 12; ++i)
                    apart = std::fmax(apart, std::fabs(r.drawn[i] - old.drawn[i]));
            solid::Place(old.drawn, r.gun.right, oldWas);
            std::memcpy(wasTurn, aim, sizeof(aim)), std::memcpy(was, at, sizeof(at)), std::memcpy(rawWas, raw, sizeof(raw)), std::memcpy(wasRaw, rawAt, sizeof(rawAt));
        }
        const char* const what[4] = {"away from the sights and back, down 15 degrees", "a hand at a reload and back", "up from the ground and down", "away from the sights and back"};
        Report(id, what[k], turn < 3.0f && up < 0.0205f && (k == 1 || apart < 0.0005f) && in < 0.002f && off < 0.003f,
               "%s: a step of its own %.2f deg and %.1f mm at the most (%.1f before); away, %.2f mm from the way it was before; at the sights %.1f mm in the ground, the line %.1f mm off the eye", r.gun.name, static_cast<double>(turn), static_cast<double>(up * 1000), static_cast<double>(upWas * 1000),
               static_cast<double>(apart * 1000), static_cast<double>(in * 1000), static_cast<double>(off * 1000));
    }
    if (Row("F5")) {
        Rig r(M416());
        float turn = 0.0f, up = 0.0f, least = 1.0f, wasTurn[3] = {}, was[3] = {};
        for (int n = 0; n < 72 * 7; ++n) {
            const float s = static_cast<float>(n) / 72.0f, away = solid::Smooth(2.5f, 2.8f, s) - solid::Smooth(5.0f, 5.3f, s);
            Want w;
            w.pitch = -10.0f, w.works = 0.6f - 0.6f * away, w.two = away < 0.1f;
            r.Frame(w);
            float aim[3], at[3];
            r.Aim(r.drawn, aim), solid::Place(r.drawn, r.gun.right, at);
            if (g_only)
                std::printf("  %6.3f s: away %.2f share %.2f turned %.2f lifted %.1f and %.1f, view %.1f\n", static_cast<double>(s), static_cast<double>(away), static_cast<double>(r.out.share), static_cast<double>(r.out.angle / kDeg), static_cast<double>(r.out.lift * 1000), static_cast<double>(r.world.lift[0] * 1000), static_cast<double>(r.view * 100));
            if (n > 144)
                turn = std::fmax(turn, Between(aim, wasTurn)), up = std::fmax(up, solid::Apart(at, was)), least = std::fmin(least, r.view);
            std::memcpy(wasTurn, aim, sizeof(aim)), std::memcpy(was, at, sizeof(at));
        }
        Report("F5", "a reload at the sights: the view stays up through it", turn < 3.0f && up < 0.02f && least > 0.05f, "%s: %.2f deg and %.1f mm a picture at the most, the view never under %.1f cm up", r.gun.name, static_cast<double>(turn),
               static_cast<double>(up * 1000), static_cast<double>(least * 100));
    }
    // ---- Nothing of it in the ground at any moment: to the sights and away, all of it judged; and while a hand's at a reload, the eye still at the sights ----
    {
        struct Case {
            Gun gun;
            float down;
        };
        const std::vector<Case> cases = {{M416(), 15.0f}, {M416(), 25.0f}, {Pkp(), 15.0f}, {M9(), 15.0f}, {M40(), 8.0f}, {M40(), 20.0f}, {AsVal(), 15.0f}, {Aks(), 25.0f}};
        for (size_t k = 0; k < cases.size(); ++k) {
            std::snprintf(id, sizeof(id), "H%zu", k + 1);
            if (!Row(id))
                continue;
            const auto world = std::make_unique<Rig>(cases[k].gun);
            Rig& r = *world;
            float in = -1.0f, up = 0.0f, turn = 0.0f, was[3] = {}, rawWas[3] = {}, aimWas[3] = {}, wasAim[3] = {};
            int deep = 0, most = 0;
            for (int n = 0; n < 72 * 7; ++n) {
                const float s = static_cast<float>(n) / 72.0f, away = solid::Smooth(2.0f, 2.3f, s) - solid::Smooth(4.0f, 4.3f, s);
                Want w;
                w.pitch = -cases[k].down, w.shift[1] = 0.22f * away, w.shift[0] = 0.12f * away;
                r.Frame(w);
                int which = -1;
                const float d = r.Deepest(r.drawn, true, &which, r.out.share > 0.0f);
                float at[3], raw[3], aim[3], hands[3];
                solid::Place(r.drawn, r.gun.right, at), solid::Place(r.raw, r.gun.right, raw), r.Aim(r.drawn, aim), r.Aim(r.raw, hands);
                float o[3];
                for (int i = 0; i < 3; ++i)
                    o[i] = (at[i] - was[i]) - (raw[i] - rawWas[i]);
                if (g_only)
                    std::printf("  %6.3f s: away %.2f share %.2f sinks %.2f turned %5.2f lifted %.1f and %.1f, touch %d; in %.1f (%d); step %.1f; view %.1f\n", static_cast<double>(s), static_cast<double>(away), static_cast<double>(r.out.share), static_cast<double>(r.out.eyeSinks),
                                static_cast<double>(r.out.angle / kDeg), static_cast<double>(r.out.lift * 1000), static_cast<double>(r.world.lift[0] * 1000), r.out.touch, static_cast<double>(d * 1000), which, static_cast<double>(std::fmin(solid::Length(o), solid::Apart(at, was)) * 1000), static_cast<double>(r.view * 100));
                if (n > 72) {
                    in = std::fmax(in, d), up = std::fmax(up, std::fmin(solid::Length(o), solid::Apart(at, was))), turn = std::fmax(turn, Between(aim, aimWas) - Between(hands, wasAim));
                    deep = d > 0.002f ? deep + 1 : 0, most = std::max(most, deep);
                }
                std::memcpy(was, at, sizeof(at)), std::memcpy(rawWas, raw, sizeof(raw)), std::memcpy(aimWas, aim, sizeof(aim)), std::memcpy(wasAim, hands, sizeof(hands));
            }
            Report(id, "off the sights and back to them: never in the ground on the way", in < 0.005f && most < 8 && up < 0.0205f && turn < 3.0f, "%s, %.0f degrees down: %.1f mm in it at the most, %d pictures on end past 2 mm; a step of its own %.1f mm and %.2f deg", r.gun.name,
                   static_cast<double>(cases[k].down), static_cast<double>(in * 1000), most, static_cast<double>(up * 1000), static_cast<double>(turn));
        }
        for (int k = 0; k < 6; ++k) {
            std::snprintf(id, sizeof(id), "R%d", k + 1);
            if (!Row(id))
                continue;
            const float down[3] = {10.0f, 15.0f, 20.0f};
            const auto world = std::make_unique<Rig>(k < 3 ? M416() : Pkp());
            Rig& r = *world;
            float in = -1.0f, held = -1.0f, up = 0.0f, was[3] = {}, least = 1.0f;
            int by = -1;
            for (int n = 0; n < 72 * 8; ++n) {
                const float s = static_cast<float>(n) / 72.0f, away = solid::Smooth(2.0f, 2.1f, s) - solid::Smooth(6.0f, 6.1f, s);
                Want w;
                w.pitch = -down[k % 3], w.works = away > 0.5f ? 0.0f : FLT_MAX, w.two = away < 0.5f;
                r.Frame(w);
                int which = -1;
                const float d = r.Deepest(r.drawn, w.two, &which, r.out.share > 0.0f);
                float at[3];
                solid::Place(r.drawn, r.gun.right, at);
                if (g_only)
                    std::printf("  %6.3f s: works %d share %.2f sinks %.2f turned %5.2f lifted %.1f and %.1f; in %.1f (%d); step %.1f; view %.1f\n", static_cast<double>(s), away > 0.5f, static_cast<double>(r.out.share), static_cast<double>(r.out.eyeSinks), static_cast<double>(r.out.angle / kDeg),
                                static_cast<double>(r.out.lift * 1000), static_cast<double>(r.world.lift[0] * 1000), static_cast<double>(d * 1000), which, static_cast<double>(solid::Apart(at, was) * 1000), static_cast<double>(r.view * 100));
                if (n > 72) {
                    if (d > in)
                        in = d, by = which;
                    up = std::fmax(up, solid::Apart(at, was)), least = std::fmin(least, r.view);
                }
                if (s > 4.0f && s < 6.0f)
                    held = std::fmax(held, d);
                std::memcpy(was, at, sizeof(at));
            }
            Report(id, "a hand at a reload, the eye still at the sights: nothing in the ground, all through it", held < 0.002f && in < 0.005f && up < 0.0205f && least > 0.02f, "%s, %.0f degrees down: %.1f mm in it while the hand works, %.1f at the most on the way there and back (place %d); %.1f mm a picture; the view never under %.1f cm up",
                   r.gun.name, static_cast<double>(down[k % 3]), static_cast<double>(held * 1000), static_cast<double>(in * 1000), by, static_cast<double>(up * 1000), static_cast<double>(least * 100));
        }
    }
    // ---- Looking over the sights, the gun held low before him: the view doesn't go up for it ----
    if (Row("V1")) {
        float up[3];
        for (int k = 0; k < 3; ++k) {
            const float under[3] = {0.0f, 0.12f, 0.16f};
            Rig r(M416());
            for (int n = 0; n < 144; ++n) {
                Want w;
                w.pitch = -5.0f, w.shift[1] = under[k];
                r.Frame(w);
            }
            up[k] = r.view;
        }
        Report("V1", "looked over: the view stays down, both hands on the gun or not", up[0] > 0.05f && up[1] < 0.06f && up[2] == 0.0f, "the view %.1f cm up with the eye at the sights, %.1f with it 12 cm over them, %.1f with it 16", static_cast<double>(up[0] * 100), static_cast<double>(up[1] * 100), static_cast<double>(up[2] * 100));
    }
    // ---- The gun's knock on the ground (gunknock.h): by the hands' own speed, turned at the eye or not ----
    if (Row("N1")) {
        std::string said;
        bool good = true;
        for (int k = 0; k < 4; ++k) {
            int knocks[2] = {};
            float speed[2] = {};
            for (int on = 0; on < 2; ++on) {
                const auto world = std::make_unique<Rig>(k < 2 ? M9() : k == 2 ? M40() : AsVal());
                Rig& r = *world;
                r.on = on != 0;
                gunknock::Way way;
                gunknock::Track track;
                r.stepped = [&](const solid::World& w, const solid::FrameIn& f) {
                    gunknock::Knock out;
                    if (track.Step(static_cast<double>(f.now) * 0.001, gunknock::GunSeen(w, f, static_cast<double>(f.now) * 0.001, way), out))
                        ++knocks[on], speed[on] = std::fmax(speed[on], out.speed);
                    if (g_only && out.speed > 0.0f)
                        std::printf("  %s, word %d, %.3f s: a knock at %.2f m/s, gap %.1f mm, at (%.2f %.2f %.2f); view %.1f\n", r.gun.name, on, r.time, static_cast<double>(out.speed), static_cast<double>(out.touch.gap * 1000), static_cast<double>(out.touch.at[0] - r.earth.at[0]),
                                    static_cast<double>(out.touch.at[1] - r.earth.at[1]), static_cast<double>(out.touch.at[2] - r.earth.at[2]), static_cast<double>(r.view * 100));
                };
                const float fast = k == 0 ? 40.0f : 120.0f, span = 40.0f;
                float pitch = 10.0f;
                for (int n = 0; n < 72 * 12; ++n) {
                    const float s = static_cast<float>(n) / 72.0f, in = std::fmod(s, 2.4f);
                    pitch += solid::Within((in < 1.2f || s < 2.4f ? 10.0f : 10.0f - span) - pitch, -fast / 72.0f, fast / 72.0f);
                    Want w;
                    w.pitch = pitch;
                    r.Frame(w);
                }
            }
            char part[96];
            std::snprintf(part, sizeof(part), "%s%s %d knocks at %.2f m/s (%d at %.2f with the word at 0)", k ? "; " : "", k == 0 ? "M9 slowly" : k == 1 ? "M9" : k == 2 ? "M40A5" : "AS Val", knocks[1], static_cast<double>(speed[1]), knocks[0], static_cast<double>(speed[0]));
            said += part;
            good = good && knocks[1] >= knocks[0] && speed[1] > 0.7f * speed[0];
        }
        Report("N1", "brought down onto the ground at the sights it knocks as before", good, "%s", said.c_str());
    }
    // ---- What it costs with all the places the game gives it (its hull and underside, two whole gloves) ----
    if (Row("S1")) {
        Rig r(M416());
        r.earth.height = Bumps;
        while (r.gun.hull.size() < 54)
            r.gun.hull.push_back({r.gun.hull[r.gun.hull.size() % 22][0], r.gun.hull[r.gun.hull.size() % 22][1] + 0.01f, r.gun.hull[r.gun.hull.size() % 22][2] - 0.013f});
        std::vector<std::array<float, 4>> all;
        for (int k = 0; k < 60; ++k)
            all.push_back({r.gloves[k < 30 ? k % 6 : 6 + k % 6][0] + 0.002f * static_cast<float>(k % 7), r.gloves[k < 30 ? k % 6 : 6 + k % 6][1] + 0.002f * static_cast<float>(k % 9), r.gloves[k < 30 ? k % 6 : 6 + k % 6][2], 0.012f});
        r.costs = &all;
        Run(r, 10.0f, 0.5f, [&](float s) { return swing(s, 8.0f); });
        std::sort(r.each.begin(), r.each.end());
        const double a = r.each[r.each.size() / 2];  // (the middle one: other programs run meanwhile)
        Report("S1", "what it costs", a < 1000.0, "%d places: %.0f us a picture, its rays' choosing with it", static_cast<int>(r.gun.hull.size() + all.size()), a);
    }
    // ---- The scope's picture stands still ----
    for (int k = 0; k < 2; ++k) {
        std::snprintf(id, sizeof(id), "G%d", k + 1);
        if (!Row(id))
            continue;
        Rig r(M416());
        r.earth.height = Bumps;
        r.tremble = k ? 0.0004f : 0.0f, r.trembleTurn = k ? 0.03f : 0.0f;
        float worst = 0.0f, hands = 0.0f, was[3], rawWas[3];
        double sum = 0.0, sumRaw = 0.0;
        for (int n = 0; n < 72 * 8; ++n) {
            Want w;
            w.pitch = -14.0f;
            r.Frame(w);
            float aim[3], raw[3];
            r.Aim(r.drawn, aim), r.Aim(r.raw, raw);
            if (n > 144) {
                const float a = Between(aim, was), h = Between(raw, rawWas);
                worst = std::fmax(worst, a), hands = std::fmax(hands, h), sum += a * a, sumRaw += h * h;
            }
            std::memcpy(was, aim, sizeof(aim)), std::memcpy(rawWas, raw, sizeof(raw));
        }
        const double n = 72 * 8 - 145;
        Report(id, k ? "the hands tremble, turned out of the ground" : "held still, turned out of the ground", k ? sum <= sumRaw * 1.05 : worst < 0.01f,
               "the drawn aim goes %.4f deg a picture at the most, %.4f on the whole; the hands' own %.4f and %.4f", static_cast<double>(worst), std::sqrt(sum / n), static_cast<double>(hands), std::sqrt(sumRaw / n));
    }
    // ---- What it was before (the word at 0): the gun taken from the eye ----
    if (Row("O1")) {
        Rig r(M416());
        r.on = false;
        float off[6];
        for (int k = 0; k < 6; ++k) {
            for (int n = 0; n < 144; ++n) {
                Want w;
                w.pitch = -5.0f * static_cast<float>(k);
                r.Frame(w);
            }
            off[k] = 100.0f * r.Off(r.drawn);
        }
        Report("O1", "with the word at 0, as it was seen on 2026-12-23", off[1] < 2.0f && off[3] > 4.0f && off[5] > 12.0f, "the sights' line %.1f, %.1f, %.1f, %.1f, %.1f, %.1f cm off the eye aimed down 0, 5, 10, 15, 20, 25 degrees",
               static_cast<double>(off[0]), static_cast<double>(off[1]), static_cast<double>(off[2]), static_cast<double>(off[3]), static_cast<double>(off[4]), static_cast<double>(off[5]));
    }
    // ---- The view up with it ----
    for (int k = 0; k < 2; ++k) {
        std::snprintf(id, sizeof(id), "P%d", k + 1);
        if (!Row(id))
            continue;
        Rig r(k ? M40() : M416());
        r.earth.height = Bumps, r.tremble = 0.0004f, r.trembleTurn = 0.03f;
        float least = 1.0f, most = 0.0f, fastest = 0.0f;
        for (int n = 0; n < 72 * 8; ++n) {
            Want w;
            w.pitch = k ? -14.0f : -5.0f;
            r.Frame(w);
            if (n > 144)
                least = std::fmin(least, r.view), most = std::fmax(most, r.view), fastest = std::fmax(fastest, std::fabs(r.prop.speed));
        }
        Report(id, "the hands tremble: the view up stands still", most > 0.02f && most < proneaim::kPropMost - 0.01f && most - least < 0.002f && fastest < 0.012f, "%s: %.2f to %.2f cm up, %.1f mm/s at the most", r.gun.name, static_cast<double>(least * 100),
               static_cast<double>(most * 100), static_cast<double>(fastest * 1000));
    }
    if (Row("P3")) {
        Rig r(M416());
        r.earth.boxes.push_back({{0.0f, 0.99f, 0.0f}, {1.0f, 0.50f, 1.0f}});  // (its underside 49 cm up)
        const Told t = Run(r, 8.0f, 0.5f, [&](float s) { return swing(s, 10.0f); });
        Say("P3", "something 49 cm over the ground above him: up only as far as it leaves room", Good(t, proneaim::kLiftScope) && r.upMost > 0.02f && r.upMost < 0.041f, t, r);
    }
    for (int k = 0; k < 4; ++k) {
        std::snprintf(id, sizeof(id), "P%d", k + 5);
        if (!Row(id))
            continue;
        const float fast = k & 1 ? 0.8f : 0.4f;
        const bool beam = k >= 2;
        Rig r(M416());
        r.earth.boxes.push_back({{0.0f, 0.86f, beam ? -1.6f : -2.5f}, {1.5f, 0.50f, beam ? 0.10f : 1.5f}});  // (its underside 36 cm up, from a metre before him on; or a beam 20 cm across)
        float least = 1.0f, most = 0.0f, after = 0.0f;
        for (int n = 0; n < 72 * 11; ++n) {
            const float s = static_cast<float>(n) / 72.0f;
            Want w;
            w.pitch = -12.0f, w.crawl[1] = s > 2.0f && s < 2.0f + 2.4f / fast ? -fast : 0.0f;
            r.Frame(w);
            const Box& b = r.earth.boxes[0];
            if (std::fabs(r.eyeAt[2] - b.at[2]) < b.half[2])
                least = std::fmin(least, b.at[1] - b.half[1] - r.eyeAt[1]);
            if (s < 2.0f)
                most = std::fmax(most, r.view);
            else if (s > 2.0f + 2.4f / fast + 1.0f)
                after = r.view;
        }
        Report(id, beam ? "crawling under a beam 36 cm over the ground, the view up" : "crawling in under something 36 cm over the ground, the view up", least > 0.03f && most > 0.09f && (!beam || after > 0.09f), "%.1f m/s: the eye never nearer than %.1f cm under it (the view %.1f cm up before it, %.1f in the end)",
               static_cast<double>(fast), static_cast<double>(least * 100), static_cast<double>(most * 100), static_cast<double>(after * 100));
    }
    for (int k = 0; k < 2; ++k) {
        const char* const row = k ? "P9" : "P4";
        if (!Row(row))
            continue;
        Rig r(k ? M9() : M416());
        r.props = false;
        const Told t = Run(r, 21.0f, 0.5f, [](float s) { return Sweep(s, 0.29f); });
        Say(row, "the view left where it is (proneaim 2)", Good(t, k ? proneaim::kLiftIrons : proneaim::kLiftScope) && r.upMost == 0.0f, t, r);
    }
    // ---- The aim turned with it (hands.cpp folds this turn into the right hand's own aim as it does the kick's: recoil.h's Fold, recoiltest's 14) ----
    if (Row("T1")) {
        std::mt19937 dice(9);
        std::uniform_real_distribution<float> any(-1.0f, 1.0f);
        float worst = 0.0f;
        for (int n = 0; n < 500; ++n) {
            const float at[3] = {any(dice), any(dice), any(dice)};
            float drawn[12], turn[12], after[12], q[4], m[9], own[12] = {}, by[12];
            PoseOf(3.0f * any(dice), 1.2f * any(dice), at, drawn, any(dice));
            float axis[3] = {any(dice), any(dice), any(dice) + 0.01f};
            const float l = solid::Length(axis), angle = 0.7f * std::fabs(any(dice)), about[3] = {any(dice), any(dice), any(dice)};
            for (float& a : axis)
                a /= l;
            proneaim::Turned(axis, angle, about, turn);
            solid::Then(turn, drawn, after);
            proneaim::OwnTurn(drawn, axis, angle, q);
            recoil::QMatrix(q, m);
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    own[i * 4 + j] = m[i * 3 + j];
            solid::Then(drawn, own, by);
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    worst = std::fmax(worst, std::fabs(by[i * 4 + j] - after[i * 4 + j]));
        }
        Report("T1", "the turn in the gun's own space, as the aim takes it, is the drawn gun's", worst < 2e-6f, "500 turns: %.1e off at the most", static_cast<double>(worst));
    }
    // ---- The view shown: a scene's camera takes it off at once and it begins again from none ----
    if (Row("Q1")) {
        const float fresh = proneaim::Shown(0.10f, 0.095f, true, false, false, 0.014f), scene = proneaim::Shown(0.10f, 0.10f, true, true, false, 0.014f), cut = proneaim::Shown(0.0f, 0.10f, true, false, true, 0.014f), stale = proneaim::Shown(0.10f, 0.10f, false, false, false, 0.014f), none = proneaim::Shown(NAN, NAN, true, false, false, 0.014f);
        Report("Q1", "the view shown", fresh == 0.095f && scene == 0.0f && cut == 0.0f && stale < 0.10f && stale > 0.09f && none == 0.0f, "as asked %.3f, in a scene %.3f, till it's begun anew %.3f, no word from the hands %.3f", static_cast<double>(fresh), static_cast<double>(scene), static_cast<double>(cut), static_cast<double>(stale));
    }
    if (Row("T2")) {
        Rig r(M416());
        Run(r, 21.0f, 0.5f, [](float s) { return Sweep(s, 0.29f); });
        Report("T2", "the shot starts on the drawn sights' line and goes along the drawn barrel, turned out of the ground and the view up", r.shotOff < 0.0005f && r.shotTurned < 0.0005f && r.shotOff > 0.0f, "%.3f mm and %.4f deg off at the most", static_cast<double>(r.shotOff * 1000),
               static_cast<double>(r.shotTurned / kDeg));
    }
    // ---- The wiring ----
    if (Row("X1")) {
        std::string hands, run, skin, ease, seen, own;
        const bool read = Slurp("src\\proneaimrun.cpp", own) && Slurp("src\\hands.cpp", hands) && Slurp("src\\solidrun.cpp", run) && Slurp("src\\skin.cpp", skin) && Slurp("src\\scopeeaserun.cpp", ease) && Slurp("src\\views.cpp", seen);
        const size_t turns = run.find("proneaimrun::Gun(g_world, f, in"), steps = run.find("= solid::StepGun("), gloves = run.find("proneaimrun::Gloves(both)"), floor_ = run.find("solid::StepFloor(");
        Report("X1", "the wiring", read && turns < steps && steps != std::string::npos && gloves < floor_ && floor_ != std::string::npos && run.find("proneaimrun::Ask(g_world.ask") != std::string::npos && seen.find("headMoved = proneaimrun::View(headMove, headMoved);") != std::string::npos &&
                                       hands.find("proneaimrun::Put(drawn, moved, move, turn)") != std::string::npos && hands.find("recoil::Fold(from, outOfGround") != std::string::npos && hands.find("in.held = kin.heldPose") != std::string::npos &&
                                       skin.find("proneaimrun::ReadWords(text)") != std::string::npos && skin.find("proneaimrun::ReadWords(nullptr)") != std::string::npos && ease.find("proneaimrun::Rests()") != std::string::npos && own.find("camera::NoteBodyMove(move);") != std::string::npos && own.find("f.propped = g_out.leaves, f.eyeSinks = g_out.eyeSinks;") != std::string::npos,
               "turned before solid.h's step of the gun, by the pose from before the kick; the gloves told before its floor; its rays sent; drawn and aimed by it; its word read, with a file and without; the scope told it rests; the game's own body told how far up the view is");
    }
    // ---- The word ----
    if (Row("W1")) {
        char a[] = "m416 1\r\nproneaim 0\r\nproneaims 1\n", c[] = "gun 1\n  proneaim 1\n", d[] = "gun 1\n";
        const int off = proneaim::WordIn(a), on = proneaim::WordIn(c), none = proneaim::WordIn(d), file = proneaim::WordIn(nullptr);
        Report("W1", "the word", off == 0 && on == 1 && none == 1 && file == 1 && std::strstr(a, "m416 1\r\n          \r\nproneaims 1\n") == a && std::strcmp(d, "gun 1\n") == 0, "0: %d, 1: %d, no line: %d, no file: %d", off, on, none, file);
    }
    std::printf("\n%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
