// A claymore whacked down stands where the hand put it (src/whackdown.h, src/minefind.h), without the game: the game's own rule for a mine made again here
// (docs/research/charges.md, section 8: a ray from its start 3 m along its way, fixed where that meets something no steeper than 45 degrees; else its fall
// in the game's steps, fixed where it touches) over a floor, a table, a flight of stairs, a slope and a wall.
//   A  weapon.txt's words
//   B  the shot: ten by trigger from crouched, standing and lying, on every surface, at any aim: on the spot, turned as held; and with the ray missing
//   C  the first way beside it: where the owner's two whacked ones went
//   D  ten whacked down at 0 to 3 m/s from each stance, the casts answering two frames late: put down once, in time, on the surface
//   E  what doesn't put it down: a wall, a slope over 45 degrees, the player crouching, brushing along, a second time without lifting
//   F  let go of higher up: it falls and stands, never through
//   G  the copy goes only once the game's own is found and seen in both eyes
//   H  the game's own found in a made-up world's lists
#include <cstdarg>
#include <map>
#include <string>
#include <vector>

#include "../src/minefind.h"
#include "../src/whackdown.h"

namespace {

int g_ran = 0, g_failed = 0;
void Check(const char* id, const char* what, bool ok, const char* f = "", ...) {
    char t[240] = "";
    va_list a;
    va_start(a, f);
    std::vsnprintf(t, sizeof(t), f, a);
    va_end(a);
    ++g_ran, g_failed += !ok;
    std::printf("%s %-3s %s%s%s\n", ok ? "PASS" : "FAIL", id, what, *t ? ": " : "", t);
}
namespace gd = grenade::detail;
constexpr float kDegree = 0.0174533f;

// ---- The place: flat faces, each a point, its normal and how far it reaches (x and z) ----
struct Face {
    float p[3], n[3], x0, x1, z0, z1, y0 = -100.0f, y1 = 100.0f;
};
using Place = std::vector<Face>;
struct Met {
    bool hit = false;
    float along = 1.0f, point[3] = {}, normal[3] = {};
};
Met Ray(const Place& place, const float from[3], const float to[3]) {
    Met m;
    for (const Face& f : place) {
        float d[3], o[3];
        for (int i = 0; i < 3; ++i)
            d[i] = to[i] - from[i], o[i] = from[i] - f.p[i];
        const float into = gd::Dot(d, f.n), off = gd::Dot(o, f.n);
        if (into >= 0.0f || off < 0.0f || off > -into)
            continue;
        const float s = off / -into, at[3] = {from[0] + d[0] * s, from[1] + d[1] * s, from[2] + d[2] * s};
        if (s >= m.along || at[0] < f.x0 || at[0] > f.x1 || at[2] < f.z0 || at[2] > f.z1 || at[1] < f.y0 || at[1] > f.y1)
            continue;
        m.hit = true, m.along = s;
        std::memcpy(m.point, at, 12), std::memcpy(m.normal, f.n, 12);
    }
    return m;
}
Place Floor() { return {{{0, 0, 0}, {0, 1, 0}, -9, 9, -9, 9}}; }
Place Table() {
    Place p = Floor();
    p.push_back({{0, 0.75f, 0}, {0, 1, 0}, -0.6f, 0.6f, 0.1f, 0.9f});
    p.push_back({{0, 0, 0.1f}, {0, 0, -1}, -0.6f, 0.6f, -9, 9, 0.0f, 0.75f});
    return p;
}
Place Stairs() {  // each 17 cm up and 28 cm on
    Place p = Floor();
    for (int i = 1; i <= 6; ++i) {
        const float z = 0.1f + 0.28f * static_cast<float>(i), y = 0.17f * static_cast<float>(i);
        p.push_back({{0, y, 0}, {0, 1, 0}, -1, 1, z, z + 0.28f});
        p.push_back({{0, 0, z}, {0, 0, -1}, -1, 1, -9, 9, y - 0.17f, y});
    }
    return p;
}
Place Slope(float degrees) { return {{{0, 0, 0}, {0, std::cos(degrees * kDegree), -std::sin(degrees * kDegree)}, -9, 9, -9, 9}}; }
Place Wall() {
    Place p = Floor();
    p.push_back({{0, 0, 0.8f}, {0, 0, -1}, -9, 9, -9, 9});
    return p;
}

// ---- The game's own rule for the mine (charges.md, section 8) ----
struct Mine {
    bool fixed = false, atOnce = false;
    float at[3] = {}, up[3] = {0, 1, 0}, front[3] = {0, 0, 1};
};
Mine Game(const Place& place, const float start[3], const float way[3], const float speed[3], float hz, bool ray = true) {
    Mine m;
    const auto fix = [&](const Met& h) {
        m.fixed = true;
        std::memcpy(m.at, h.point, 12), std::memcpy(m.up, h.normal, 12);
        float f[3] = {way[0], 0.0f, way[2]};
        const float along = gd::Dot(f, m.up);
        for (int i = 0; i < 3; ++i)
            f[i] -= along * m.up[i];
        const float l = gd::Length(f);
        for (int i = 0; i < 3; ++i)
            m.front[i] = f[i] / l;
    };
    float to[3];
    for (int i = 0; i < 3; ++i)
        to[i] = start[i] + way[i] * 3.0f;
    if (const Met h = Ray(place, start, to); ray && h.hit && h.normal[1] >= 0.7071f) {
        m.atOnce = true;
        fix(h);
        return m;
    }
    float p[3], v[3];
    std::memcpy(p, start, 12), std::memcpy(v, speed, 12);
    for (int step = 0; step < static_cast<int>(3.0f * hz); ++step) {
        v[1] -= 9.81f / hz;
        for (int i = 0; i < 3; ++i)
            to[i] = p[i] + v[i] / hz;
        if (const Met h = Ray(place, p, to); h.hit && h.normal[1] >= 0.7071f) {
            fix(h);
            return m;
        }
        std::memcpy(p, to, 12);
    }
    std::memcpy(m.at, p, 12);
    return m;
}
// The shot as the game makes it: its start and way in the shot frame of its aim, from the eye.
Mine Fire(const Place& place, const charge::Launch& l, const float eye[3], float yaw, float pitch, float hz, bool ray = true, bool startUsed = true) {
    grenade::Basis b;
    grenade::ShotBasis(yaw, pitch, b);
    float start[3], way[3], speed[3];
    grenade::FromShot(b, l.start, start), grenade::FromShot(b, l.direction, way), grenade::FromShot(b, l.speed, speed);
    for (int i = 0; i < 3; ++i)
        start[i] = eye[i] + (startUsed ? start[i] : 0.0f);
    return Game(place, start, way, speed, hz, ray);
}
float Off(const float a[3], const float b[3]) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return gd::Length(d);
}
float Turned(const float a[3], const float b[3]) { return std::acos(std::fmax(-1.0f, std::fmin(1.0f, gd::Dot(a, b)))) / kDegree; }

uint32_t g_seed = 7;
float Any(float lo, float hi) {
    g_seed = g_seed * 1664525u + 1013904223u;
    return lo + (hi - lo) * static_cast<float>(g_seed >> 8) / 16777216.0f;
}
// The held claymore: turned about up (yaw), its nose down (tip), its side down (roll), its middle there.
void Held(float yaw, float tip, float roll, const float middle[3], float out[12]) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), ct = std::cos(tip), st = std::sin(tip), cr = std::cos(roll), sr = std::sin(roll);
    const float turn[12] = {cy, 0, -sy, 0, 0, 1, 0, 0, sy, 0, cy, 0}, nose[12] = {1, 0, 0, 0, 0, ct, -st, 0, 0, st, ct, 0}, side[12] = {cr, -sr, 0, 0, sr, cr, 0, 0, 0, 0, 1, 0};
    grenadedraw::Compose(turn, nose, out), grenadedraw::Compose(out, side, out);
    float at[3];
    charge::Middle(charge::kKind[charge::kClaymore], out, at);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = middle[i] - at[i];
}

struct Where {
    const char* name;
    Place place;
    float x, z;  // where the hand goes
};
std::vector<Where> Places() {
    return {{"floor", Floor(), 0.2f, 0.5f}, {"table", Table(), 0.1f, 0.5f}, {"stair", Stairs(), 0.0f, 0.80f}, {"slope 30", Slope(30), 0.0f, 0.4f}, {"slope 44", Slope(44), 0.0f, 0.3f}};
}
struct Stance {
    const char* name;
    float eye;
};
constexpr Stance kStances[3] = {{"crouched", 1.0f}, {"standing", 1.65f}, {"lying", 0.35f}};
float HeightAt(const Place& p, float x, float z) {
    const float from[3] = {x, 5, z}, to[3] = {x, -5, z};
    return Ray(p, from, to).point[1];
}

void Words() {
    whackdown::Words w;
    const bool start = w.on && whackdown::ReadLine("whackdown 0\r\n", w) && !w.on && whackdown::ReadLine("  whackdown 1", w) && w.on;
    const bool tune = whackdown::ReadLine("whackstart 6 60 2", w) && w.back == 0.06f && w.steep == 60.0f && w.speed == 2.0f && whackdown::ReadLine("whackstart 90 10 2", w) && w.back == 0.06f;
    Check("A1", "whackdown on with no line, its words read, a line out of bounds left", start && tune && !whackdown::ReadLine("whackdowns 1", w) && !whackdown::ReadLine("heldclaymore 1", w));
}

void Triggers() {
    const whackdown::Words w;
    float worst = 0, turned = 0, worstFall = 0, turnedFall = 0;
    int shots = 0, bad = 0, badFall = 0;
    for (const Where& at : Places())
        for (const Stance& s : kStances)
            for (int k = 0; k < 10; ++k) {
                const float x = at.x + Any(-0.08f, 0.08f), z = at.z + Any(-0.08f, 0.08f), from[3] = {x, 5, z}, to[3] = {x, -5, z};
                const Met spot = Ray(at.place, from, to);
                const float eye[3] = {x + Any(-0.5f, 0.5f), HeightAt(at.place, 0, -0.3f) + s.eye, z - Any(0.2f, 0.7f)}, yaw = Any(-3.1f, 3.1f), pitch = Any(-1.4f, 1.2f);
                float body[12], front[3];
                const float middle[3] = {x, spot.point[1] + 0.3f, z};
                Held(Any(-3.1f, 3.1f), Any(-0.6f, 0.6f), Any(-0.6f, 0.6f), middle, body);
                whackdown::Heading(body, front);
                const charge::Launch l = whackdown::Shot(w, charge::kClaymore, spot.point, spot.normal, front, eye, yaw, pitch);
                float mine[12], copy[12];
                whackdown::Stand(spot.point, spot.normal, front, mine, copy);
                const float its[3] = {mine[2], mine[6], mine[10]};
                const Mine m = Fire(at.place, l, eye, yaw, pitch, 30.0f);
                const float off = Off(m.at, spot.point), turn = Turned(m.front, its);
                worst = std::fmax(worst, off), turned = std::fmax(turned, turn);
                bad += !l.ok || !m.atOnce || off > 0.01f || turn > 1.0f;
                for (const float hz : {15.0f, 30.0f, 60.0f, 72.0f}) {
                    const Mine f = Fire(at.place, l, eye, yaw, pitch, hz, false);
                    worstFall = std::fmax(worstFall, Off(f.at, spot.point)), turnedFall = std::fmax(turnedFall, Turned(f.front, its));
                    badFall += !f.fixed || std::fabs(f.at[1] - HeightAt(at.place, f.at[0], f.at[2])) > 0.01f;
                }
                ++shots;
            }
    Check("B1", "every trigger's mine fixed at once on the spot, turned as it was held", bad == 0, "%d shots on 5 surfaces, %.2f mm off at the most, %.2f degrees", shots, worst * 1000, turned);
    Check("B2", "its ray missing: it falls the last of it onto the surface, never through", badFall == 0 && worstFall < 0.03f, "%.0f mm off the spot at the most, on the surface; %.2f degrees", worstFall * 1000, turnedFall);
}

void FirstWay() {
    // The owner's two of 2026-12-22, crouched: put 1.04 and 1.00 m from the eye at an aim of -0.332 and -0.380 rad.
    const Place floor = Floor();
    const float aims[2] = {-0.3323f, -0.3799f}, metres[2] = {1.04f, 1.00f};
    float least = 99.0f, most = 0.0f;
    for (int k = 0; k < 2; ++k)
        for (float h = 0.80f; h <= 0.99f; h += 0.03f) {
            const float eye[3] = {0, h, 0}, point[3] = {0, 0, std::sqrt(std::fmax(metres[k] * metres[k] - h * h, 0.0f))}, up[3] = {0, 1, 0};
            const charge::Launch l = charge::MakeLaunch(point, up, eye, 0.0f, aims[k]);
            const Mine m = Fire(floor, l, eye, 0.0f, aims[k], 30.0f, true, false);  // (ForceSpawnToCamera: the start not used)
            const float off = Off(m.at, point);
            least = std::fmin(least, off), most = std::fmax(most, off);
        }
    Check("C1", "the first way: the owner's two whacked ones never at the hand", least > 0.25f, "%.1f to %.1f m from it, by the eye's height", least, most);
    const float eye[3] = {0, 0.95f, 0}, point[3] = {0, 0, 0.4f}, up[3] = {0, 1, 0}, front[3] = {0.6f, 0, 0.8f};
    const Mine same = Fire(floor, whackdown::Shot({}, charge::kClaymore, point, up, front, eye, 0.0f, -0.33f), eye, 0.0f, -0.33f, 30.0f, true, false);
    Check("C2", "ForceSpawnToCamera has to be off: with it on the start isn't used, and the new way misses the spot too", Off(same.at, point) > 0.1f, "%.2f m", Off(same.at, point));
}

// A hand's way down to a surface with the casts as charges.cpp asks and takes them: what comes of it.
struct Run {
    int puts = 0, buzzes = 0;
    float point[3] = {}, normal[3] = {}, body[12] = {};
    float gap = 0, deepest = 0, late = 0;  // at the put; the deepest it went before; s between the first touch and the put
};
struct Hand {
    float yaw, tip, roll;
    float at[3], speed[3];
};
// world(t): how much the ground comes up (the player crouching); stop: the hand goes no lower than this under the surface, then up again.
template <class Rise>
Run Swing(const Place& place, const Hand& h, float hz, const Rise& rise, float seconds, float stopUnder, float lift = 0.0f) {
    const charge::Kind& kind = charge::kKind[charge::kClaymore];
    const float dt = 1.0f / hz, least = lift;
    whackdown::Detector d;
    struct Asked {
        Met met;
        int at = 0;
    };
    std::vector<Asked> asked[2];
    whackdown::Plane planes[2];
    Run r;
    float at[3], was[12], shift = 0.0f;
    std::memcpy(at, h.at, 12);
    Held(h.yaw, h.tip, h.roll, at, was);
    bool stopped = false;
    float touched = -1.0f;
    for (int k = 0; k < static_cast<int>(seconds * hz); ++k) {
        const float t = static_cast<float>(k) * dt, down = rise(t);
        const float v = k < 8 ? 0.0f : Any(0.98f, 1.02f);  // (held a moment first)
        float speed[3] = {h.speed[0] * v, h.speed[1] * v, h.speed[2] * v};
        if (stopped)
            speed[0] = speed[2] = 0.0f, speed[1] = least > 0.0f ? 0.8f : 0.0f;
        for (int i = 0; i < 3; ++i)
            at[i] += speed[i] * dt;
        // The room in the world: the player's own height on top of the hand's.
        const auto world = [&](const float body[12], float out[12]) { std::memcpy(out, body, 48), out[7] -= down; };
        float body[12], now[12], before[12];
        Held(h.yaw, h.tip, h.roll, at, body);
        world(body, now), world(was, before);
        std::memcpy(was, body, 48);
        for (int c = 0; c < 2; ++c)
            for (; !asked[c].empty() && asked[c].front().at <= k; asked[c].erase(asked[c].begin())) {
                const Met& m = asked[c].front().met;
                planes[c].have = m.hit, planes[c].known = true;
                std::memcpy(planes[c].point, m.point, 12), std::memcpy(planes[c].normal, m.normal, 12);
            }
        // How deep it truly is: its lowest corner against what's under its middle.
        float middle[3], lead[3];
        charge::Middle(kind, now, middle);
        const float up5[3] = {middle[0], middle[1], middle[2]}, low[3] = {middle[0], middle[1] - 5, middle[2]};
        if (const Met m = Ray(place, up5, low); m.hit) {
            whackdown::Plane p{true};
            std::memcpy(p.point, m.point, 12), std::memcpy(p.normal, m.normal, 12);
            const float gap = whackdown::GapTo(kind, now, p);
            if (!r.puts)
                r.deepest = std::fmin(r.deepest, gap);
            if (gap <= 0.0f && touched < 0.0f)
                touched = t;
            if (gap < -stopUnder)
                stopped = true;
        }
        const whackdown::Touch touch = whackdown::Step(d, kind, now, before, dt, planes);
        if (touch.met && touch.steep)
            ++r.buzzes;
        if (touch.met && !touch.steep && !r.puts++) {
            std::memcpy(r.point, planes[touch.plane].point, 12), std::memcpy(r.normal, planes[touch.plane].normal, 12), std::memcpy(r.body, now, 48);
            r.gap = touch.gap, r.late = touched < 0.0f ? 0.0f : t - touched;
        }
        whackdown::Lead(speed, dt, lead);
        // The two casts: straight down from ahead of the middle, and along the hand's way.
        const float length = gd::Length(speed);
        for (int c = 0; c < 2; ++c) {
            if (!asked[c].empty() || (c == 1 && length < 0.3f))
                continue;
            float from[3], to[3];
            for (int i = 0; i < 3; ++i) {
                from[i] = middle[i] + (c == 0 && i != 1 ? lead[i] : 0.0f);
                to[i] = from[i] + (c == 0 ? (i == 1 ? -2.0f : 0.0f) : speed[i] / length * 0.7f);
            }
            asked[c].push_back({Ray(place, from, to), k + 2});
        }
    }
    (void)shift;
    return r;
}

void Whacks() {
    const auto still = [](float) { return 0.0f; };
    int runs = 0, bad = 0;
    float worst = 0, deepest = 0, latest = 0;
    for (const Where& at : Places())
        for (const Stance& s : kStances)
            for (int k = 0; k < 10; ++k) {
                const float speed = k == 0 ? 0.15f : 0.3f * static_cast<float>(k) + 0.3f, hz = k % 3 == 0 ? 72.0f : k % 3 == 1 ? 90.0f : 60.0f;
                const float aside = Any(-0.4f, 0.4f) * speed, on = Any(-0.4f, 0.4f) * speed, fall = std::sqrt(std::fmax(speed * speed - aside * aside - on * on, 0.01f));
                const float high = std::fmin(0.35f, s.eye - 0.02f) + (at.place.size() == 1 && at.place[0].n[2] != 0.0f ? 0.1f : 0.0f), time = (high - 0.11f) / fall;
                Hand h{Any(-3.1f, 3.1f), Any(-0.5f, 0.5f), Any(-0.5f, 0.5f), {at.x - aside * time, 0, at.z - on * time}, {aside, -fall, on}};
                h.at[1] = HeightAt(at.place, at.x, at.z) + high;
                const Run r = Swing(at.place, h, hz, still, time + 1.0f, 0.02f);
                const float y = HeightAt(at.place, r.point[0], r.point[2]);
                // ... and the game's own from there.
                const float eye[3] = {at.x, HeightAt(at.place, 0, -0.3f) + s.eye, at.z - 0.4f}, yaw = Any(-3, 3), pitch = Any(-1.2f, 0.8f);
                float front[3];
                whackdown::Heading(r.body, front);
                const Mine m = Fire(at.place, whackdown::Shot({}, charge::kClaymore, r.point, r.normal, front, eye, yaw, pitch), eye, yaw, pitch, 30.0f);
                worst = std::fmax(worst, std::fmax(std::fabs(y - r.point[1]), Off(m.at, r.point))), deepest = std::fmin(deepest, r.deepest), latest = std::fmax(latest, r.late);
                const bool ok = r.puts == 1 && std::fabs(y - r.point[1]) < 0.01f && m.atOnce && Off(m.at, r.point) < 0.01f;
                if (!ok)
                    std::printf("     %s, %s, %.1f m/s: %d put, gap %.3f, spot (%.3f %.3f %.3f) over %.3f, the game's %.3f off\n", at.name, s.name, speed, r.puts, r.gap, r.point[0], r.point[1], r.point[2], y, Off(m.at, r.point));
                bad += !ok, ++runs;
            }
    Check("D1", "every whack puts one down, on the surface, the game's own on the spot", bad == 0, "%d whacks, 0.15 to 3 m/s; %.2f mm off the surface at the most", runs, worst * 1000);
    Check("D2", "in the picture before it would go in, or as it touches", deepest > -0.045f && latest < 0.05f, "%.0f mm in at the most before it's put, %.0f ms", -deepest * 1000, latest * 1000);
}

void Not() {
    const auto still = [](float) { return 0.0f; };
    Hand h{0.3f, 0, 0, {0, 0.6f, 0.2f}, {0, 0, 1.2f}};
    Run r = Swing(Wall(), h, 72, still, 0.7f, 0.1f);
    Check("E1", "against a wall: not put down, one light buzz", r.puts == 0 && r.buzzes == 1, "%d, %d", r.puts, r.buzzes);
    h = {0.3f, 0, 0, {0, 0.6f, 0.2f}, {0, -1.0f, 0}};
    r = Swing(Slope(50), h, 72, still, 0.8f, 0.05f);
    Check("E2", "on a slope of 50 degrees: not, one light buzz", r.puts == 0 && r.buzzes == 1, "%d, %d", r.puts, r.buzzes);
    h = {0.3f, 0, 0, {0, 0.5f, 0.2f}, {0, 0, 0}};
    r = Swing(Floor(), h, 72, [](float t) { return 0.6f * std::fmin(std::fmax(t - 0.3f, 0.0f) / 0.25f, 1.0f); }, 1.5f, 1.0f);
    Check("E3", "the floor coming up to a still hand (he crouches): not put down", r.puts == 0 && r.buzzes == 0, "%d", r.puts);
    h = {0.3f, 0, 0, {-0.4f, 0.21f, 0.2f}, {0.8f, 0, 0}};
    r = Swing(Floor(), h, 72, still, 1.0f, 1.0f);
    Check("E4", "carried along 10 cm over the floor: not", r.puts == 0, "%d", r.puts);
    h = {0.3f, 0, 0, {0, 0.135f, 0.2f}, {0, -0.5f, 0}};
    r = Swing(Floor(), h, 72, still, 1.0f, 0.03f);
    Check("E5", "the next one, given to a hand still at the floor: not before it's lifted", r.puts == 0, "%d", r.puts);
    // Set down slowly, then rested, then pushed: never into it with nothing coming of it.
    int slow = 0, pushed = 0;
    float deep = 0;
    for (const float v : {0.01f, 0.02f, 0.03f, 0.04f, 0.06f, 0.1f}) {
        h = {0.3f, 0.2f, 0, {0, 0.24f, 0.2f}, {0, -v, 0}};
        r = Swing(Floor(), h, 72, still, 0.2f / v, 1.0f);
        slow += r.puts == 1, deep = std::fmin(deep, r.deepest);
    }
    Check("E7", "set down at 1 to 10 cm/s: put down as it touches", slow == 6 && deep > -0.006f, "%d of 6, %.1f mm in at the most", slow, -deep * 1000);
    whackdown::Detector d;
    float body[12];
    for (const bool crouches : {false, true}) {
        // At rest 3 mm off the floor (lowered onto it, or the floor come up), a while still with the hand's own shake, then a push of 0.2 m/s.
        whackdown::Plane floor[2];
        floor[0].have = floor[0].known = true, floor[0].normal[1] = 1.0f;
        whackdown::Detector s;
        float was[12], y = 0.3f, at = -1.0f, first = 0.0f;
        bool early = false;
        const auto one = [&](float dy, float rises) {
            const float before[3] = {0, y - rises, 0}, now[3] = {0, y + dy - rises, 0};
            Held(0, 0, 0, before, was), Held(0, 0, 0, now, body);
            y += dy - rises;
            const auto t = whackdown::Step(s, charge::kKind[0], body, was, 1.0f / 72, floor);
            return t.met;
        };
        for (int k = 0; k < 10; ++k)
            one(0, 0);
        const float to = whackdown::GapTo(charge::kKind[0], body, floor[0]) - 0.004f;
        for (int k = 0; k < 400; ++k)
            early = early || one(crouches ? 0.0f : -to / 400, crouches ? to / 400 : 0.0f);
        for (int k = 0; k < 200; ++k)
            early = early || one(k % 2 ? 0.0008f : -0.0008f, 0);
        first = y;
        for (int k = 0; k < 60 && at < 0.0f; ++k)
            if (one(-0.2f / 72, 0))
                at = first - y;
        pushed += !early && at > 0.0f && at < (crouches ? 0.035f : 0.009f);
        if (early || at < 0.0f)
            std::printf("     crouches %d: early %d, put after %.4f m\n", crouches, early, at);
    }
    Check("E8", "resting on it (lowered, or he crouched over it) with the hand's shake: not; then pushed: put down", pushed == 2, "%d of 2", pushed);
    const float up[3] = {0, 0.5f, 0};
    Held(0, 0, 0, up, body);
    whackdown::Plane none[2];
    Check("E6", "nothing under it: nothing", !whackdown::Step(d, charge::kKind[0], body, body, 0.014f, none).met);
}

void Falls() {
    float under = 0, jump = 0, end = 0;
    int bad = 0;
    for (int k = 0; k < 40; ++k) {
        const Place place = k % 2 ? Floor() : Slope(static_cast<float>(k));
        const float gap = Any(0.05f, 1.6f);
        const float from[3] = {0, 5, 0}, to[3] = {0, -5, 0};
        const Met spot = Ray(place, from, to);
        whackdown::Plane p{true};
        std::memcpy(p.point, spot.point, 12), std::memcpy(p.normal, spot.normal, 12);
        float held[12], front[3], mine[12], copy[12], out[12];
        const float middle[3] = {0, spot.point[1] + gap + 0.2f, 0};
        Held(Any(-3, 3), Any(-3, 3), Any(-3, 3), middle, held);
        if (!whackdown::Heading(held, front) || !whackdown::Stand(spot.point, spot.normal, front, mine, copy)) {
            ++bad;
            continue;
        }
        const float g = whackdown::GapTo(charge::kKind[0], held, p), all = whackdown::FallTime(g);
        float last[12];
        whackdown::FallPose(held, mine, copy, g, 0.0f, last);
        for (int i = 0; i < 3; ++i)
            jump = std::fmax(jump, std::fabs(last[i * 4 + 3] - held[i * 4 + 3]));
        for (float t = 0.0f; t < all + 0.05f; t += 1.0f / 72.0f) {
            whackdown::FallPose(held, mine, copy, g, t, out);
            under = std::fmin(under, whackdown::GapTo(charge::kKind[0], out, p));
        }
        for (int i = 0; i < 12; ++i)
            end = std::fmax(end, std::fabs(out[i] - copy[i]));
    }
    Check("F1", "let go of 5 cm to 1.6 m up, any way round: from the hand down to how it stands, never through", bad == 0 && under > -0.0125f && jump < 1e-4f && end < 1e-6f,
          "%.1f mm under at the most (the standing one's own feet: 11.7), a fall from 1 m %.2f s", -under * 1000, whackdown::FallTime(1.0f));
    float mine[12], copy[12];
    const float at[3] = {1, 2, 3}, up[3] = {0, 1, 0}, front[3] = {0, 0, 1};
    whackdown::Stand(at, up, front, mine, copy);
    const float foot[3] = {0, charge::kKind[0].lo[1], 0};
    float f[3];
    grenadedraw::Transform(copy, foot, f);
    Check("F2", "the copy at the game's standing one's size, its feet where that has them", std::fabs(f[1] - 2.0f + whackdown::kFeetUnder) < 1e-3f && std::fabs(copy[0] - whackdown::kGrow) < 1e-4f, "%.4f", f[1]);
    float down[3], held[12];
    const float mid[3] = {0, 1, 0};
    Held(0.7f, 1.5708f, 0, mid, held);  // (its nose straight down: its top points the way it faced)
    const bool any = whackdown::Heading(held, down);
    const float was[3] = {-std::sin(0.7f), 0, std::cos(0.7f)};
    Check("F3", "held face down it stands the way its top points", any && Turned(down, was) < 0.1f, "%.1f degrees", Turned(down, was));
}

void Handover() {
    whackdown::Put p;
    p.stage = whackdown::Stage::kOut;
    const float dt = 1.0f / 72.0f;
    const int both[2] = {1, 1}, left[2] = {1, 0}, two[2] = {2, 2};
    bool early = false;
    for (int i = 0; i < 200; ++i)
        early = early || whackdown::HandsOver(p, both, 0, dt);
    const bool unfound = !early;
    p.server = 0x1000;
    for (int i = 0; i < 200; ++i)
        early = early || whackdown::HandsOver(p, left, 0, dt);
    Check("G1", "seen but not found, found but in one eye alone: the copy stays", unfound && !early);
    const bool one = whackdown::HandsOver(p, both, 0, dt), then = whackdown::HandsOver(p, both, 0, dt);
    Check("G2", "found and seen in both eyes two pictures running: it goes", !one && then);
    whackdown::Put q;
    q.stage = whackdown::Stage::kOut, q.server = 0x2000;
    bool other = false;
    for (int i = 0; i < 20; ++i)
        other = other || whackdown::HandsOver(q, both, 1, dt);
    whackdown::HandsOver(q, two, 1, dt);
    Check("G3", "another stands already: one draw may be that one's, two are both", !other && whackdown::HandsOver(q, two, 1, dt));
    whackdown::Put o;
    o.stage = whackdown::Stage::kOut, o.server = 0x3000;
    whackdown::HandsOver(o, both, 0, dt);
    const float eye[3] = {0, 1.6f, 0}, look[3] = {0, -0.5f, 0.866f}, ahead[3] = {0.3f, 0, 1.2f}, behind[3] = {0, 0, -2}, side[3] = {-1.5f, 0, 0.1f};
    Check("G5", "the one before it out of the picture (behind him) isn't waited for: two pictures; one that can be in it is", whackdown::HandsOver(o, both, 0, dt) &&
          whackdown::InPicture(eye, look, ahead) && !whackdown::InPicture(eye, look, behind) && whackdown::InPicture(eye, look, side));
    Check("G4", "its draws known by their numbers", whackdown::MineDrawOf(1086, 0) == 0 && whackdown::MineDrawOf(48, 0) == 2 && whackdown::MineDrawOf(1086, 1086) < 0 && whackdown::MineDrawOf(8124, 0) < 0);
}

// The one in the hand kept out of things in the picture, and the next one's place clear of the last.
void Kept() {
    const charge::Kind& kind = charge::kKind[charge::kClaymore];
    whackdown::Plane two[2];
    two[0].have = two[1].have = true, two[0].normal[1] = 1.0f, two[1].normal[2] = -1.0f, two[1].point[2] = 0.5f;
    float in = 0, off = 0;
    int moved = 0;
    for (int k = 0; k < 400; ++k) {
        // (There from the open in 40 pictures, what's under it and before it met from where it's drawn.)
        const float to[3] = {Any(-0.1f, 0.1f), Any(-0.4f, 0.4f), Any(0.2f, 1.2f)}, yaw = Any(-3, 3), tip = Any(-1, 1), roll = Any(-1, 1);
        float body[12], out[3] = {};
        for (int s = 0; s <= 40; ++s) {
            const float u = static_cast<float>(s) / 40, middle[3] = {to[0] * u, 0.4f + (to[1] - 0.4f) * u, 0.1f + (to[2] - 0.1f) * u}, last[3] = {out[0], out[1], out[2]};
            Held(yaw, tip, roll, middle, body);
            two[0].point[0] = two[1].point[0] = middle[0] + last[0], two[0].point[2] = middle[2] + last[2], two[1].point[1] = middle[1] + last[1];
            whackdown::KeepOut(kind, body, two, 2, last, out);
        }
        const float raw[2] = {whackdown::GapTo(kind, body, two[0]), whackdown::GapTo(kind, body, two[1])};
        for (int i = 0; i < 3; ++i)
            body[i * 4 + 3] += out[i];
        const float now[2] = {whackdown::GapTo(kind, body, two[0]), whackdown::GapTo(kind, body, two[1])};
        for (int i = 0; i < 2; ++i) {
            in = std::fmin(in, now[i]);
            if (raw[i] < 0.0f)
                off = std::fmax(off, now[i]), ++moved;
        }
        if (raw[0] >= 0.0f && raw[1] >= 0.0f)
            off = std::fmax(off, gd::Length(out));
    }
    Check("K1", "pushed up to 80 cm into a floor and a wall: in the picture on them, never in, never off", in > -1e-4f && off < 1e-4f && moved > 200, "%d pushes, %.2f mm in, %.2f off", moved, -in * 1000, off * 1000);
    float mine[12], copy[12], body[12];
    const float spot[3] = {0, 0, 0}, up[3] = {0, 1, 0}, front[3] = {0, 0, 1};
    whackdown::Stand(spot, up, front, mine, copy);
    const auto clear = [&](float x, float y, float z) {
        const float middle[3] = {x, y, z};
        Held(0.4f, 0.1f, 0, middle, body);
        return whackdown::ClearOf(body, mine, copy, true);
    };
    Check("K2", "the next one: not in the one just put down, not at its floor beside it; over it, beside it higher up, or a step away", !clear(0, 0.1f, 0) && !clear(0, 0.3f, 0) && !clear(0.3f, 0.1f, 0) &&
          clear(0, 0.45f, 0) && clear(0.33f, 0.3f, 0) && clear(0.5f, 0.1f, 0));
}

// A made-up world: its memory by address.
struct Memory {
    std::map<uint32_t, uint32_t> at;
    int reads = 0;
};
Memory g_memory;
bool ReadMade(uint32_t at, void* out, size_t n) {
    ++g_memory.reads;
    for (size_t i = 0; i < n; ++i) {
        const auto it = g_memory.at.find((at + static_cast<uint32_t>(i)) & ~3u);
        if (it == g_memory.at.end())
            return false;
        static_cast<uint8_t*>(out)[i] = static_cast<uint8_t>(it->second >> (8 * ((at + i) & 3)));
    }
    return true;
}
void PutEntity(uint32_t e, uint32_t data, float x, bool indexed) {
    for (uint32_t k = 0; k < 0x110; k += 4)
        g_memory.at[e + k] = 0;
    g_memory.at[e + 0x14] = data;
    uint32_t t = e + 0x1000;
    g_memory.at[e + 0x1C] = t;
    g_memory.at[e + 8] = indexed ? 0x40000u : 0u;
    if (indexed) {
        g_memory.at[t] = 0, g_memory.at[t + 4] = 2u << 16;
        t += 0x10 + 0x50 * 2;
    }
    const float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, 2, 3, 0};
    for (uint32_t k = 0; k < 16; ++k)
        std::memcpy(&g_memory.at[t + 4 * k], &m[k], 4);
}
void Finder() {
    constexpr uint32_t kWorldAt = 0x20000, kWorld = 0x30000, kVt = 0x777, kList = 0x40000, kData = 0x5555000;
    g_memory = {};
    g_memory.at[kWorldAt] = kWorld, g_memory.at[kWorld] = kVt, g_memory.at[kWorld + 0x820] = kList, g_memory.at[kWorld + 0x824] = kList + 8 * 40;
    uint32_t next = 0x100000;
    int total = 0;
    for (uint32_t c = 0; c < 40; ++c) {
        g_memory.at[kList + 8 * c] = 0, g_memory.at[kList + 8 * c + 4] = 0;
        uint32_t* link = &g_memory.at[kList + 8 * c];
        for (int s = 0; s < 2; ++s) {
            const uint32_t seg = next, array = next + 0x40;
            next += 0x1000;
            *link = seg;
            const uint32_t n = c == 23 ? 3 : 90;
            for (uint32_t k = 0; k < 0x20; k += 4)
                g_memory.at[seg + k] = 0;
            g_memory.at[seg] = array, g_memory.at[seg + 4] = array + 4 * (n + 5), g_memory.at[seg + 0x1C] = n;
            link = &g_memory.at[seg + 0x18];
            for (uint32_t i = 0; i < n + 5; ++i) {
                const uint32_t e = next;
                next += 0x2000;
                g_memory.at[array + 4 * i] = e;
                const bool mine = c == 23 && s == 1 && (i == 1 || i == 2 || i == 4);  // (the fifth: past the live ones, a dead one)
                PutEntity(e, mine ? kData : 0x1234, static_cast<float>(i), i == 2);
                total += i < n;
            }
        }
    }
    minefind::Look l;
    minefind::Found found[8];
    int n = 0, frames = 1;
    while (!minefind::Step(ReadMade, l, kWorldAt, kVt, minefind::kServerData, kData, 400, found, 8, n) && frames < 1000)
        ++frames;
    const bool both = n >= 2 && found[0].at[12] == 1.0f && found[1].at[12] == 2.0f;
    Check("H1", "found among every list, those live alone, either kind of place", both && l.learned == 23, "%d entities, %d frames, %d found", total, frames, n);
    n = 0, g_memory.reads = 0;
    const bool once = minefind::Step(ReadMade, l, kWorldAt, kVt, minefind::kServerData, kData, 400, found, 8, n);
    Check("H2", "its list learned: that one alone after, whole in a frame", once && n == 2, "%d reads", g_memory.reads);
    g_memory.at[kWorld] = 0x888;
    n = 0;
    const bool other = minefind::Step(ReadMade, l, kWorldAt, kVt, minefind::kServerData, kData, 400, found, 8, n);
    Check("H3", "not a world as known: nothing read of it, nothing kept", !other && n == 0 && l.learned == -1 && l.world == 0);
}

}  // namespace

int main() {
    Words(), Triggers(), FirstWay(), Whacks(), Not(), Falls(), Handover(), Kept(), Finder();
    std::printf("%d checks, %d failed\n", g_ran, g_failed);
    return g_failed ? 1 : 0;
}
