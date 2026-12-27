// What happens in the tank's cabin (src/cabinrules.h), played through with made-up heads and hands: people of different heights and arms, controllers held
// differently, hands that tremble (1 to 3 mm, half a degree), dropouts, 60 to 144 pictures a second. Every frame of every play is judged by the same rules
// (Judge): nothing leaps, the head is one to one, no hand and no head in the steel, the outside never jerks. Then, each by the rule it was asked for:
//   A   the full view: nothing changes for the player
//   B   the way out: whoever does it, and nobody by accident
//   C   the slide: one to one, still when held still, sideways, let go anywhere, caught again, the picture and the camera's follow
//   D   in again: one to one, short arms, one hand alone, arms let down with the grips closed
//   E   the hands: on their sticks wherever the lap is, free when they reach for something, no flicker, short ways between holds, dropouts
//   F   the sticks: by the thumbs, by motion
//   G   fire and zoom
//   H   the toy: taken, handed over, set down, thrown; where it comes to lie; its way back
//   I   the head and the steel
//   J   gone and back: a scene, a pause, a recentring, In::glide
//   K   the same at every rate, a lost second, broken numbers
//   L   ten minutes of driving, and ten in the seat, with restless hands; and anything in any order
//   M   the real tank (skipped without the cabin's file)
// Usage: cabinrulestest [the cabin's file]. Without one: the file named by CABIN_FILE, else the one in build\cabin.
#include <windows.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <string>
#include <vector>

#include "../src/cabinhands.h"
#include "../src/cabinplaces.h"
#include "../src/cabinrules.h"
#include "../src/cabinspace.h"

namespace {

using cabin::Hold;
using cabin::Pose;
using cabin::Q4;
using cabin::V3;
using cabinrules::In;
using cabinrules::Out;
using cabinrules::Show;
using cabinrules::State;
using cabinspace::Space;
namespace place = cabinplaces;

int g_checks = 0, g_failed = 0;
bool Check(bool good, const char* name, const char* format = "", ...) {
    char text[768];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks;
    if (!good)
        ++g_failed;
    printf(good ? "ok   %s%s%s\n" : "FAIL %s%s%s\n", name, *text ? ": " : "", text);
    fflush(stdout);
    return good;
}

// ---- sums of its own

constexpr float kDeg = 3.14159265f / 180.0f;
V3 operator+(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(const V3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Len(const V3& a) { return std::sqrt(Dot(a, a)); }
Q4 Mul(const Q4& a, const Q4& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Q4 Inv(const Q4& q) { return {-q.x, -q.y, -q.z, q.w}; }
V3 Rot(const Q4& q, const V3& v) {
    const V3 u{q.x, q.y, q.z}, t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}
Q4 Axis(const V3& axis, float angle) {
    const float l = Len(axis), k = std::sin(angle / 2) / l;
    return {axis.x * k, axis.y * k, axis.z * k, std::cos(angle / 2)};
}
// Turned to the left, up, and tipped to the left, in degrees, in that order from the outside in.
Q4 Looks(float left, float up, float tip = 0.0f) {
    return Mul(Mul(Axis({0, 1, 0}, left * kDeg), Axis({1, 0, 0}, up * kDeg)), Axis({0, 0, 1}, tip * kDeg));
}
float AngleOf(const Q4& a, const Q4& b) {
    const Q4 d = Mul(a, Inv(b));
    return 2.0f * std::atan2(std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z), std::fabs(d.w));
}
Q4 Slerp(const Q4& a, const Q4& b, float t) {
    Q4 d = Mul(b, Inv(a));
    if (d.w < 0)
        d = {-d.x, -d.y, -d.z, -d.w};
    const float l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    return l < 1e-6f ? b : Mul(Axis({d.x, d.y, d.z}, 2.0f * std::atan2(l, d.w) * t), a);
}
Pose operator*(const Pose& a, const Pose& b) { return {Mul(a.q, b.q), a.p + Rot(a.q, b.p)}; }
bool Finite(const V3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
bool Sound(const Pose& p) {
    const float n = p.q.x * p.q.x + p.q.y * p.q.y + p.q.z * p.q.z + p.q.w * p.q.w;
    return Finite(p.p) && std::isfinite(n) && std::fabs(n - 1.0f) < 1e-3f;
}
float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

struct Chance {
    uint32_t x = 2463534242u;
    uint32_t Next() { return x ^= x << 13, x ^= x >> 17, x ^= x << 5; }
    float One() { return (Next() >> 8) * (1.0f / 16777216.0f); }
    float In(float a, float b) { return a + (b - a) * One(); }
    float Bell() {  // about a normal one, never past 3
        float s = 0;
        for (int i = 0; i < 6; ++i)
            s += One() - 0.5f;
        return s * 1.414f;
    }
};

// ---- rooms of steel

struct Steel {
    std::vector<float> corner;
    std::vector<uint32_t> index;
    Space space;
    void Quad(V3 a, V3 b, V3 c, V3 d) {
        const uint32_t n = uint32_t(corner.size() / 3);
        for (const V3& v : {a, b, c, d})
            corner.insert(corner.end(), {v.x, v.y, v.z});
        index.insert(index.end(), {n, n + 1, n + 2, n, n + 2, n + 3});
    }
    void Box(V3 l, V3 m) {
        Quad({l.x, l.y, m.z}, {m.x, l.y, m.z}, {m.x, m.y, m.z}, {l.x, m.y, m.z}), Quad({m.x, l.y, l.z}, {l.x, l.y, l.z}, {l.x, m.y, l.z}, {m.x, m.y, l.z});
        Quad({l.x, l.y, l.z}, {l.x, l.y, m.z}, {l.x, m.y, m.z}, {l.x, m.y, l.z}), Quad({m.x, l.y, m.z}, {m.x, l.y, l.z}, {m.x, m.y, l.z}, {m.x, m.y, m.z});
        Quad({l.x, m.y, m.z}, {m.x, m.y, m.z}, {m.x, m.y, l.z}, {l.x, m.y, l.z}), Quad({l.x, l.y, l.z}, {m.x, l.y, l.z}, {m.x, l.y, m.z}, {l.x, l.y, m.z});
    }
    bool Done() { return space.Make(corner.data(), uint32_t(corner.size() / 3), index.data(), uint32_t(index.size())); }
};
// A cabin of plain boxes round the same places: the panel with the glass and the handles, the console under the sticks, the toy's plate on a post, a shelf.
Steel g_room;
void MakeRoom() {
    Steel& r = g_room;
    r.Box({-0.10f, 1.04f, -0.30f}, {1.60f, 1.14f, 1.30f});        // the floor
    r.Box({-0.10f, 1.10f, -0.30f}, {0.10f, 2.60f, 1.30f}), r.Box({1.40f, 1.10f, -0.30f}, {1.60f, 2.60f, 1.30f});  // the walls
    r.Box({-0.10f, 1.10f, 1.10f}, {1.60f, 2.60f, 1.30f}), r.Box({-0.10f, 1.10f, -0.30f}, {1.60f, 2.60f, -0.15f});
    const place::Glass& g = place::kUpper;
    r.Box({0.590f, 1.70f, -0.15f}, {1.006f, 2.40f, g.middle.z});  // the panel, its front round the glass a little before it
    r.Box({0.590f, 1.70f, 0.0f}, {g.middle.x - g.right, 2.40f, 0.094f}), r.Box({g.middle.x + g.right, 1.70f, 0.0f}, {1.006f, 2.40f, 0.094f});
    r.Box({0.590f, g.middle.y + g.up, 0.0f}, {1.006f, 2.40f, 0.094f});
    for (const place::Handle& h : place::kHandle) {
        r.Box({h.middle.x - h.half, h.middle.y - h.up, h.middle.z - h.half}, {h.middle.x + h.half, h.middle.y + h.up, h.middle.z + h.half});
        for (float s : {-1.0f, 1.0f})
            r.Box({h.middle.x - h.half, h.middle.y + s * h.up - 0.007f, 0.094f}, {h.middle.x + h.half, h.middle.y + s * h.up + 0.007f, h.middle.z});
    }
    r.Box({0.45f, 1.14f, 0.08f}, {1.15f, 1.59f, 0.34f});          // the console
    r.Box(place::kPlateLeast, place::kPlateMost);
    r.Box({0.47f, 1.14f, 0.03f}, {0.53f, place::kPlateLeast.y, 0.09f});
    r.Box({1.10f, 1.80f, 0.25f}, {1.40f, 1.82f, 0.55f});          // a shelf at his right
}

// ---- the player

struct Body {
    const char* name = "";
    V3 head;                       // where his head is in the recentred room
    float arms = 0.50f;            // how far before his eyes the palms get, stretched out
    V3 face = {0.14f, -0.06f, 0.0f};    // the right palm beside his face, in the head's axes (the left one mirrored)
    V3 lap = {0.15f, -0.50f, -0.28f};   // ... and in his lap, from the head
    Q4 held;                       // how he holds the controllers
};
struct Way {  // something on its way from one place to another, slow at both ends
    Pose from, to;
    float t = 1.0f, lasts = 1.0f;
    Pose At() const {
        const float u = Clamp(t / lasts, 0.0f, 1.0f), s = u * u * u * (u * (6.0f * u - 15.0f) + 10.0f);
        return {Slerp(from.q, to.q, s), from.p + (to.p - from.p) * s};
    }
    void Go(const Pose& where, float seconds) { from = At(), to = where, t = 0.0f, lasts = std::max(seconds, 1e-3f); }
};

struct Play {
    State s;
    In in;
    Out out, before;
    Body body;
    float fps = 72.0f, tremble = 0.0f, tilt = 0.0f;   // metres, radians
    Chance chance;
    Way head, hand[2];
    float grip[2] = {}, gripTo[2] = {}, trigger[2] = {}, stick[2][2] = {};
    bool tracked[2] = {true, true};
    bool blind[2] = {};             // out of sight: tracked false, its grip read all the same
    double time = 0.0;
    int frames = 0;
    std::vector<std::string> lines;
    int buzzes[2] = {};
    double cost = 0.0;              // microseconds the last step took
    std::string broken;             // the first rule broken in any frame
    int brokenAt = -1;
    bool leaps = false;             // this frame may leap (a recentring, back from a pause)
    float since[2] = {9, 9};        // seconds since the hand's hold changed
    int changes[2] = {};
    float fastest = 0.0f;           // of the hands, over the last moments, m/s
    std::function<void(In&)> spoil; // on the numbers right before they go in

    explicit Play(const Body& b = {}, float rate = 72.0f, const Space* space = &g_room.space, float trembles = 0.0f) : body(b), fps(rate), tremble(trembles) {
        tilt = tremble > 0.0f ? 0.5f * kDeg : 0.0f;
        cabinrules::Fresh(s);
        in.space = space;
        in.driving = in.ready = true;
        head.from = head.to = {{}, body.head};
        for (int side = 0; side < 2; ++side)
            hand[side].from = hand[side].to = Lap(side);
        head.t = hand[0].t = hand[1].t = 1.0f;
    }
    float Sign(int side) const { return side ? 1.0f : -1.0f; }
    Pose Lap(int side) const { return {body.held, body.head + V3{Sign(side) * body.lap.x, body.lap.y, body.lap.z}}; }
    Pose Face(int side) const { return head.At() * Pose{body.held, {Sign(side) * body.face.x, body.face.y, body.face.z}}; }
    V3 InRoom(const V3& cabinPlace) const { return cabinPlace - out.cabinFromRoom.p; }
    V3 InCabin(const V3& roomPlace) const { return roomPlace + out.cabinFromRoom.p; }
    Pose AtHandle(int side) const { return {body.held, InRoom(place::kHandle[side].middle)}; }
    void Hand(int side, const Pose& to, float seconds) { hand[side].Go(to, seconds); }
    void Hand(int side, const V3& by, float seconds) { hand[side].Go({hand[side].to.q, hand[side].to.p + by}, seconds); }
    void Both(const V3& by, float seconds) { Hand(0, by, seconds), Hand(1, by, seconds); }
    void Grips(float to) { gripTo[0] = gripTo[1] = to; }
    void Head(const V3& to, const Q4& looks, float seconds) { head.Go({looks, to}, seconds); }
    float Eye() const { return out.frame.head.p.z - place::kUpper.middle.z; }  // before the glass
    bool Said(const char* part) const {
        for (const std::string& l : lines)
            if (l.find(part) != std::string::npos)
                return true;
        return false;
    }
    void Break(const char* format, ...) {
        if (!broken.empty())
            return;
        char text[400];
        va_list args;
        va_start(args, format);
        vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        broken = text, brokenAt = frames;
    }
    Pose Trembled(const Pose& p, float metres, float radians) {
        if (metres <= 0.0f && radians <= 0.0f)
            return p;
        const V3 by{chance.Bell() * metres, chance.Bell() * metres, chance.Bell() * metres};
        const V3 turn{chance.Bell() * radians, chance.Bell() * radians, chance.Bell() * radians};
        return {Len(turn) > 1e-7f ? Mul(Axis(turn, Len(turn)), p.q) : p.q, p.p + by};
    }

    void Frame(float step = 0.0f) {
        const float dt = step > 0.0f ? step : 1.0f / fps;
        before = out;
        const In was = in;
        time += dt, ++frames;
        head.t += dt, hand[0].t += dt, hand[1].t += dt;
        in.seconds = time, in.step = dt;
        in.head = Trembled(head.At(), 0.1f * tremble, 0.1f * tilt);
        for (int side = 0; side < 2; ++side) {
            grip[side] += Clamp(gripTo[side] - grip[side], -15.0f * dt, 15.0f * dt);
            cabinrules::Controller& c = in.hand[side];
            c.tracked = tracked[side] && !blind[side];
            if (c.tracked)
                c.grip = Trembled(hand[side].At(), tremble, tilt);
            c.squeeze = tracked[side] ? grip[side] : 0.0f;
            c.trigger = trigger[side], c.stickX = stick[side][0], c.stickY = stick[side][1];
            c.thumb = true;
        }
        if (spoil)
            spoil(in);
        const auto begin = std::chrono::steady_clock::now();
        cabinrules::Step(s, in, out);
        cost = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin).count();
        if (out.say)
            lines.push_back(out.say);
        for (int side = 0; side < 2; ++side)
            buzzes[side] += out.buzz[side].strength > 0.0f;
        Judge(was, dt);
        in.recentred = false;
    }
    void Go(float seconds, const std::function<void()>& each = {}) {
        const int n = std::max(int(std::lround(seconds * fps)), 1);
        for (int i = 0; i < n; ++i) {
            Frame();
            if (each)
                each();
        }
    }

    // What holds in every frame, whatever is played.
    void Judge(const In& was, float dt) {
        const cabin::Frame &f = out.frame, &b = before.frame;
        const bool first = frames < 2, leap = leaps || first;
        leaps = false;
        if (!Sound(out.cabinFromRoom) || out.cabinFromRoom.q.x != 0.0f || out.cabinFromRoom.q.y != 0.0f || out.cabinFromRoom.q.z != 0.0f)
            Break("the cabin turned against the room, or no numbers");
        if (!Sound(f.head) || !Sound(f.toy) || (f.hand[0].shown && !Sound(f.hand[0].palm)) || (f.hand[1].shown && !Sound(f.hand[1].palm)))
            Break("a pose that is none");
        for (float v : {f.flat, f.over, out.follow, f.dim, out.fire, out.zoom, f.pulled[0], f.pulled[1], f.hand[0].closed, f.hand[1].closed, f.hand[0].grip,
                        f.hand[1].grip, f.hand[0].trigger, f.hand[1].trigger})
            if (!(v >= 0.0f && v <= 1.0f))
                Break("a share of %g", v);
        for (int side = 0; side < 2; ++side)
            for (int k = 0; k < 2; ++k)
                if (!(std::fabs(out.drive[k]) <= 1.0f && std::fabs(out.turn[k]) <= 1.0f && std::fabs(f.stick[side][k]) <= place::kStickMost + 1e-4f))
                    Break("a stick past its end");
        const bool headGood = Sound(in.head);
        for (int side = 0; side < 2; ++side)
            fastest = std::max(fastest, first ? 0.0f : Len(hand[side].At().p - lastHand[side]) / dt);
        const float fast = fastest;
        fastest = std::max(fastest - 12.0f * dt, 0.0f);
        // The head is one to one: its place in the cabin is the room's plus the cabin's own.
        if (headGood && Len(in.head.p + out.cabinFromRoom.p - f.head.p) > 1e-4f)
            Break("the head isn't where the room says, %.1f mm off", 1000 * Len(in.head.p + out.cabinFromRoom.p - f.head.p));
        const float away = f.head.p.z - place::kUpper.middle.z;
        const auto shows = [](Show s) { return s == Show::kFull ? "full" : s == Show::kSeat ? "seat" : "sliding"; };
        if (!leap && out.show != before.show) {
            if (out.show == Show::kFull && before.show == Show::kSeat && in.driving && in.ready)
                Break("from the seat into the full view at once");
            if (before.show == Show::kFull && out.show == Show::kSeat)
                Break("from the full view into the seat at once");
            if (before.show == Show::kFull && !(f.flat < 0.02f && f.over > 0.98f && out.follow > 0.98f && std::fabs(away - 0.055f) < 0.004f))
                Break("the first picture isn't the full view's: flat %.3f over %.3f follow %.3f, %.1f cm from the glass", f.flat, f.over, out.follow, 100 * away);
            if (out.show == Show::kFull && in.driving && in.ready && !(b.flat < 0.002f && b.over > 0.98f && before.follow > 0.998f))
                Break("the last picture isn't the full view's: flat %.3f over %.3f follow %.3f", b.flat, b.over, before.follow);
        }
        if (out.show == Show::kFull) {
            if (f.hand[0].shown || f.hand[1].shown || f.toyShown || out.follow != 1.0f || f.dim != 0.0f)
                Break("something of the cabin in the full view");
            since[0] = since[1] = 0.0f;
            for (int side = 0; side < 2; ++side)
                lastHand[side] = hand[side].At().p, lastTurn[side] = hand[side].At().q;
            return;
        }
        if (!out.ownsGrips)
            Break("the grips not owned in the cabin");
        const bool both = !leap && before.show != Show::kFull;
        const V3 moved = out.cabinFromRoom.p - before.cabinFromRoom.p, headMoved = in.head.p - was.head.p;
        if (both) {
            // As fast as his hands, or a glide: half the way in a third of a second, with the speed they gave it. (The steel may move it by the head's own way.)
            // Sideways no more than a quarter more than that.
            const float most = std::max(3.6f, 1.15f * fast) * dt, aside = std::sqrt(moved.x * moved.x + moved.y * moved.y);
            if (std::fabs(moved.z) > most + 0.002f + Len(headMoved) || aside > 1.25f * most + 0.002f + Len(headMoved))
                Break("the cabin leapt %.1f mm ahead and %.1f aside in one picture (%s)", 1000 * std::fabs(moved.z), 1000 * aside, shows(out.show));
            const float eye = Len(f.head.p - b.head.p);
            // (Only with his eyes' way, never by the clock: the whole change of the picture over 15 cm of it at the least, of what lies over it over 4.)
            if (std::fabs(f.flat - b.flat) > 10.0f * eye + 1e-3f || std::fabs(f.over - b.over) > 37.5f * eye + 1e-3f)
                Break("the picture changed by itself: flat %.3f to %.3f, over %.3f to %.3f", b.flat, f.flat, b.over, f.over);
            const float turned = AngleOf(in.head.q, {});
            if (headGood && std::fabs(out.follow - before.follow) * turned > 120.5f * kDeg * dt + 1e-4f)
                Break("the outside jerked: follow %.3f to %.3f with the head turned %.0f degrees", before.follow, out.follow, turned / kDeg);
        }
        for (int side = 0; side < 2; ++side) {
            const cabin::Hand &h = f.hand[side], &g = b.hand[side];
            if (!h.shown)
                Break("a hand missing in the cabin");
            if (h.hold != g.hold || !both)
                since[side] = 0.0f, changes[side] += both;
            else
                since[side] += std::min(dt, 0.1f);
            if (!both || !g.shown)
                continue;
            const float own = Len(hand[side].At().p - lastHand[side]) + Len(moved), step = Len(h.palm.p - g.palm.p);
            // Between two holds: 0.18 s with rest at both ends, over a metre 6 m/s in the mean, so 9 in the middle of the way. Else as fast as his own; and what the
            // steel has held back hurries after it.
            const bool between = s.palm[side].way < 1.0f || wayWas[side] < 1.0f, behind = Len(g.palm.p - (lastHand[side] + before.cabinFromRoom.p)) > 0.004f;
            if (step > (between ? 9.5f : behind ? 6.0f : 1.0f) * dt + (behind ? 3.0f : 2.0f) * own + 8.0f * tremble + 0.002f)
                Break("the %s hand leapt %.0f mm in one picture%s", side ? "right" : "left", 1000 * step, between ? " between two holds" : behind ? " behind his own" : "");
            if (const float turn = AngleOf(h.palm.q, g.palm.q); turn > 30.0f * dt + 8.0f * tilt + 0.02f + AngleOf(hand[side].At().q, lastTurn[side]) * 2.0f)
                Break("the %s hand spun %.0f degrees in one picture", side ? "right" : "left", turn / kDeg);
            if (std::fabs(h.closed - g.closed) > 25.0f * dt + 1e-3f)
                Break("the %s hand's fingers snapped", side ? "right" : "left");
            for (int k = 0; k < 2; ++k)
                if (std::fabs(f.stick[side][k] - b.stick[side][k]) > 2.0f * place::kStickMost * dt / 0.03f + 1e-4f)
                    Break("a stick leapt");
        }
        for (int side = 0; side < 2; ++side)
            lastHand[side] = hand[side].At().p, lastTurn[side] = hand[side].At().q, wayWas[side] = s.palm[side].way;
        if (in.space && in.space->Ready()) {
            cabinspace::Hit hit;
            // The head's own room: 10 cm, less only right before the upper glass.
            if (in.space->Near(f.head.p, 0.12f, hit)) {
                const V3 off = f.head.p - place::kUpper.middle;
                const float gx = std::max(std::fabs(off.x) - place::kUpper.right, 0.0f), gy = std::max(std::fabs(off.y) - place::kUpper.up, 0.0f);
                const float glass = std::sqrt(gx * gx + gy * gy + off.z * off.z), need = Clamp(glass - 0.012f, 0.03f, 0.10f);
                if (hit.away < need - (glass < 0.12f ? 0.010f : 0.003f))  // (right beside the glass it changes from place to place)
                    Break("the head %.1f cm from the steel (%.1f asked), glass %.1f cm", 100 * hit.away, 100 * need, 100 * glass);
            }
            for (int side = 0; side < 2; ++side)
                // (Not while it is on its way: into a hold, or over to where his own hand is once the steel has held the drawn one back too long.)
                if (f.hand[side].hold == Hold::kOpen && since[side] > 0.25f && s.palm[side].way >= 1.0f && in.space->Near(f.hand[side].palm.p, 0.05f, hit) && hit.away < 0.0385f)
                    Break("a free hand %.1f mm from the steel", 1000 * hit.away);
        }
    }
    V3 lastHand[2];
    Q4 lastTurn[2];
    float wayWas[2] = {1, 1};

    // ---- what a player does

    void ToFace(float seconds = 0.5f) { Hand(0, Face(0), seconds), Hand(1, Face(1), seconds); }
    // Both hands beside the face, the grips closed.
    void TakeAtFace() {
        ToFace();
        Go(0.6f);
        Grips(1.0f);
        Go(0.15f);
    }
    // Out into the seat, the whole way his arms go; let go; the hands down into the lap.
    bool SitBack(float seconds = 0.6f) {
        TakeAtFace();
        Both({0.0f, 0.0f, -(body.arms + body.face.z)}, seconds);
        Go(seconds + 0.2f);
        Grips(0.0f);
        Go(0.5f);
        Hand(0, Lap(0), 0.5f), Hand(1, Lap(1), 0.5f);
        Go(1.0f);
        return out.show == Show::kSeat;
    }
    // Both hands to the handles, as near as his arms reach.
    void ReachHandles(float seconds = 0.5f) {
        for (int side = 0; side < 2; ++side) {
            Pose to = AtHandle(side);
            to.p.z = std::max(to.p.z, head.At().p.z - body.arms);
            Hand(side, to, seconds);
        }
        Go(seconds + 0.05f);
    }
};

Body Someone(const char* name, V3 head, float arms, V3 face, V3 lap, Q4 held) {
    Body b;
    b.name = name, b.head = head, b.arms = arms, b.face = face, b.lap = lap, b.held = held;
    return b;
}
std::vector<Body> People() {
    return {Someone("the usual", {}, 0.50f, {0.14f, -0.06f, 0.0f}, {0.15f, -0.50f, -0.28f}, {}),
            Someone("tall, long arms", {0.03f, 0.12f, 0.05f}, 0.60f, {0.17f, -0.10f, -0.05f}, {0.20f, -0.62f, -0.35f}, Looks(0, -35)),
            Someone("small, short arms", {-0.05f, -0.15f, -0.04f}, 0.38f, {0.11f, 0.02f, 0.04f}, {0.10f, -0.42f, -0.20f}, Looks(0, 30, 10)),
            Someone("controllers high, turned in", {0.10f, 0.02f, 0.10f}, 0.47f, {0.21f, 0.06f, -0.10f}, {0.25f, -0.55f, -0.10f}, Looks(25, -60, 20)),
            Someone("sunk in the chair", {-0.12f, -0.30f, 0.20f}, 0.45f, {0.10f, -0.13f, 0.12f}, {0.08f, -0.45f, -0.40f}, Looks(-20, 10, -30))};
}

void Kept(const Play& p, const char* name) { Check(p.broken.empty(), name, "%s", p.broken.empty() ? "" : (p.broken + " (frame " + std::to_string(p.brokenAt) + ")").c_str()); }

const float kRates[] = {60.0f, 72.0f, 90.0f, 120.0f, 144.0f};

// ------------------------------------------------------------------ A, the full view ------------------------------------------------------------------

void FullView() {
    Play p({}, 72.0f, &g_room.space, 0.002f);
    Chance c;
    int wrong = 0, owned = 0, shown = 0;
    float next = 0.0f;
    p.Go(120.0f, [&] {
        if (p.time > next) {  // the thumbs, the triggers and single grips all the time, the head and the hands about
            next = float(p.time) + c.In(0.05f, 0.6f);
            const int side = c.Next() & 1;
            p.stick[side][0] = c.In(-1, 1), p.stick[side][1] = c.In(-1, 1), p.trigger[c.Next() & 1] = c.One() < 0.5f ? 0.0f : c.One();
            p.gripTo[side] = c.One() < 0.5f ? 1.0f : 0.0f;
            p.Hand(side, {{}, p.Lap(side).p + V3{c.In(-0.1f, 0.1f), c.In(-0.05f, 0.35f), c.In(-0.3f, 0.1f)}}, c.In(0.2f, 0.8f));
            p.Head({c.In(-0.1f, 0.1f), c.In(-0.1f, 0.05f), c.In(-0.1f, 0.1f)}, Looks(c.In(-70, 70), c.In(-40, 40)), c.In(0.2f, 1.0f));
        }
        const cabinrules::Controller *h = p.in.hand;
        wrong += p.out.drive[0] != h[0].stickX || p.out.drive[1] != h[0].stickY || p.out.turn[0] != h[1].stickX || p.out.turn[1] != h[1].stickY ||
                 p.out.fire != h[1].trigger || p.out.zoom != h[0].trigger;
        owned += p.out.ownsGrips, shown += p.out.show != Show::kFull;
    });
    Check(!wrong && !owned && !shown, "A1 the sticks and triggers go through untouched, the grips are nobody's, he stays in it",
          "%d frames: %d wrong, %d owned, %d not the full view", p.frames, wrong, owned, shown);
    Check(p.lines.empty() && !p.buzzes[0] && !p.buzzes[1], "A2 no buzz and no line of the log", "%zu lines, %d buzzes", p.lines.size(), p.buzzes[0] + p.buzzes[1]);
    Kept(p, "A3 every frame of it");
}

// ------------------------------------------------------------------ B, the way out ------------------------------------------------------------------

void WayOut() {
    int plays = 0, bad = 0, hands = 0;
    std::string what;
    float worst = 0.0f, longest = 0.0f;
    for (const Body& body : People())
        for (float rate : kRates)
            for (float trembles : {0.0f, 0.001f, 0.003f}) {
                Play p(body, rate, &g_room.space, trembles);
                p.chance.x += uint32_t(plays * 7919);
                p.Go(0.7f);
                const bool out = p.SitBack(plays % 2 ? 0.5f : 0.9f);
                ++plays;
                const bool sticks = p.out.frame.hand[0].hold == Hold::kStick && p.out.frame.hand[1].hold == Hold::kStick;
                const V3 off = p.out.frame.head.p - place::kSeatEye;
                worst = std::max(worst, std::max(std::fabs(off.x), std::fabs(off.y))), longest = std::max(longest, std::fabs(off.z));
                hands += !sticks;
                if (!out || !p.broken.empty()) {
                    ++bad;
                    if (what.empty())
                        what = std::string(body.name) + ", " + std::to_string(int(rate)) + " a second: " + (out ? p.broken : "never got into the seat");
                }
            }
    Check(!bad, "B1 out into the seat, five people, five rates, steady and trembling", "%d of %d plays failed%s%s", bad, plays, what.empty() ? "" : ": ", what.c_str());
    Check(worst < 0.006f && longest < 0.006f, "B2 ... and there the eyes are at the seat's own place", "%.1f mm sideways or up, %.1f mm ahead at the worst", 1000 * worst, 1000 * longest);
    Check(!hands, "B3 ... and the hands on their sticks", "%d plays without", hands);

    Play p;
    p.Go(0.5f);
    p.ToFace();
    p.Go(0.6f);
    p.Grips(1.0f);
    int first = -1;
    p.Go(0.2f, [&] {
        if (first < 0 && p.out.show != Show::kFull)
            first = p.frames;
    });
    const cabin::Frame& f = p.out.frame;
    Check(first > 0 && f.hand[0].hold == Hold::kMonitor && f.hand[1].hold == Hold::kMonitor && f.flat == 0.0f && f.over > 0.99f && p.out.follow == 1.0f && p.out.ownsGrips,
          "B4 both grips there: both hands on the monitor, the picture still the full view's", "flat %.3f over %.3f follow %.3f", f.flat, f.over, p.out.follow);
    Check(p.buzzes[0] == 1 && p.buzzes[1] == 1 && p.lines.size() == 1, "B5 a tap in each hand, one line", "%d and %d, %zu lines", p.buzzes[0], p.buzzes[1], p.lines.size());
    p.Grips(0.0f);
    p.Go(0.3f);
    Check(p.out.show == Show::kFull && !p.out.ownsGrips && p.buzzes[0] == 1, "B6 let go without a pull: the full view, as if nothing had been");
    Kept(p, "B7 every frame of it");
}

// What must never get him out: each played with every person.
void ByAccident() {
    struct Try {
        const char* name;
        std::function<void(Play&)> play;
        bool ends = true;   // the full view at the end (else: never anything but the full view)
    };
    const auto grip = [](Play& p, int side, float to) { p.gripTo[side] = to; };
    const Try tries[] = {
        {"one hand scratching the head, its grip closed", [&](Play& p) {
             p.Hand(1, p.Face(1), 0.4f), p.Go(0.5f);
             for (int i = 0; i < 6; ++i)
                 grip(p, 1, i & 1 ? 0.0f : 1.0f), p.Hand(1, V3{0.02f, i & 1 ? 0.05f : -0.05f, 0.02f}, 0.2f), p.Go(0.3f);
         }, false},
        {"both there, closed 0.8 s after each other", [&](Play& p) { p.ToFace(), p.Go(0.6f), grip(p, 0, 1), p.Go(0.8f), grip(p, 1, 1), p.Go(0.5f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
        {"closed in the lap and carried there", [&](Play& p) { p.Grips(1.0f), p.Go(0.3f), p.ToFace(), p.Go(1.0f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
        {"one carried there closed, the other closed there", [&](Play& p) { grip(p, 0, 1), p.Go(0.3f), p.ToFace(), p.Go(0.7f), grip(p, 1, 1), p.Go(0.5f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
        {"the hands crossed", [&](Play& p) { p.Hand(0, p.Face(1), 0.4f), p.Hand(1, p.Face(0), 0.4f), p.Go(0.6f), p.Grips(1), p.Go(0.5f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
        {"a third of a metre before the face", [&](Play& p) { p.ToFace(), p.Go(0.6f), p.Both({0, 0, -0.34f}, 0.4f), p.Go(0.6f), p.Grips(1), p.Go(0.4f), p.Both({0, 0, 0.3f}, 0.4f), p.Go(0.8f); }, false},
        {"on top of the head", [&](Play& p) { p.ToFace(), p.Go(0.6f), p.Both({0, 0.27f, 0}, 0.4f), p.Go(0.6f), p.Grips(1), p.Go(0.4f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
        {"at the chest", [&](Play& p) { p.ToFace(), p.Go(0.6f), p.Both({0, -0.30f, 0}, 0.4f), p.Go(0.6f), p.Grips(1), p.Go(0.4f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
        {"both grips in the lap", [&](Play& p) { p.Grips(1), p.Go(0.4f), p.Both({0, 0.1f, -0.3f}, 0.5f), p.Go(0.8f), p.Grips(0), p.Go(0.4f); }, false},
        {"both hands at the headset to set it right, the grips closed", [&](Play& p) {
             p.ToFace(), p.Go(0.6f), p.Grips(1), p.Go(0.3f);
             for (int i = 0; i < 6; ++i)
                 p.Both({0, i & 1 ? 0.03f : -0.03f, i & 1 ? 0.02f : -0.02f}, 0.2f), p.Go(0.25f);
             p.Grips(0), p.Go(0.05f), p.Hand(0, p.Lap(0), 0.4f), p.Hand(1, p.Lap(1), 0.4f), p.Go(1.5f);
         }},
        {"... and the grips open late, on the way down", [&](Play& p) {
             p.ToFace(), p.Go(0.6f), p.Grips(1), p.Go(0.5f);
             p.Hand(0, p.Lap(0), 0.6f), p.Hand(1, p.Lap(1), 0.6f), p.Go(0.12f), p.Grips(0), p.Go(1.5f);
         }},
        {"the cabin not ready", [&](Play& p) { p.in.ready = false, p.ToFace(), p.Go(0.6f), p.Grips(1), p.Go(0.4f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
        {"not driving", [&](Play& p) { p.in.driving = false, p.ToFace(), p.Go(0.6f), p.Grips(1), p.Go(0.4f), p.Both({0, 0, -0.4f}, 0.6f), p.Go(0.8f); }, false},
    };
    int n = 0;
    for (const Try& t : tries) {
        int out = 0;
        std::string broken;
        for (const Body& body : People())
            for (float rate : {60.0f, 90.0f, 144.0f}) {
                Play p(body, rate, &g_room.space, 0.001f);
                p.Go(0.5f);
                bool ever = false;
                t.play(p);
                for (const std::string& l : p.lines)
                    ever |= l.find("both hands on the monitor") != std::string::npos;
                p.Go(0.5f, [&] { ever |= p.out.show != Show::kFull && !t.ends; });
                out += p.out.show != Show::kFull || (ever && !t.ends);
                if (!p.broken.empty() && broken.empty())
                    broken = p.broken;
            }
        const std::string name = "B8." + std::to_string(++n) + " never by accident: " + t.name;
        Check(!out && broken.empty(), name.c_str(), "%d times out of 15%s%s", out, broken.empty() ? "" : "; ", broken.c_str());
    }
}

// The controllers out of the headset's own cameras' sight beside the face, found again as they come before it.
void OutOfSight() {
    int bad = 0, plays = 0;
    std::string why;
    for (const Body& body : People())
        for (float rate : kRates) {
            Play p(body, rate, &g_room.space, 0.001f);
            p.Go(0.5f);
            p.ToFace();
            p.Go(0.40f);
            p.blind[0] = p.blind[1] = true;  // (their last places: still on the way, a hand's width short)
            p.Go(0.3f);
            p.Grips(1.0f);
            p.Go(0.2f);
            p.Both({0.0f, 0.0f, -(body.arms + body.face.z)}, 0.7f);
            p.Go(0.18f);
            p.blind[1] = false;
            p.Go(0.05f);
            p.blind[0] = false;
            p.Go(0.6f);
            p.Grips(0.0f);
            p.Go(0.6f);
            ++plays;
            if (p.out.show != Show::kSeat || !p.broken.empty()) {
                ++bad;
                if (why.empty())
                    why = std::string(body.name) + " at " + std::to_string(int(rate)) + ": " + (p.broken.empty() ? "not in the seat" : p.broken);
            }
        }
    Check(!bad, "B9 controllers the headset doesn't see beside itself: out all the same", "%d of %d failed%s%s", bad, plays, why.empty() ? "" : ": ", why.c_str());
}

// ------------------------------------------------------------------ C, the slide ------------------------------------------------------------------

void OneToOne() {
    float worst = 0.0f, still = 0.0f, picture = 0.0f, late = 0.0f, trembled = 0.0f, aside = 0.0f;
    std::string broken;
    for (const Body& body : People())
        for (float rate : kRates) {
            Play p(body, rate);
            p.Go(0.3f);
            p.TakeAtFace();
            const float from = p.Eye(), head = p.head.At().p.z;
            float sum = 0.0f;
            for (float by : {0.06f, 0.12f, 0.09f, -0.10f, 0.12f, -0.07f}) {  // (short of the last third, which goes by itself; back never into the first)
                sum += by;
                p.Both({0.0f, 0.0f, -by}, 0.35f);
                // How far the cabin is behind the hands on the way.
                p.Go(0.35f, [&] {
                    const float hands = -(p.hand[1].At().p.z - p.hand[1].from.p.z) + sum - by;
                    late = std::max(late, std::fabs(p.Eye() - from - hands));
                });
                p.Go(0.3f);
                worst = std::max(worst, std::fabs(p.Eye() - from - sum - (p.head.At().p.z - head)));
            }
            // Held still: nothing moves by itself; the head moves in it one to one.
            const V3 cabin = p.out.cabinFromRoom.p;
            const float flat = p.out.frame.flat, follow = p.out.follow;
            p.Go(1.0f, [&] { still = std::max(still, Len(p.out.cabinFromRoom.p - cabin)), picture = std::max(picture, std::fabs(p.out.frame.flat - flat) + std::fabs(p.out.follow - follow)); });
            const V3 eye = p.out.frame.head.p, was = p.head.At().p;
            p.Head(was + V3{0.08f, 0.05f, 0.03f}, {}, 0.4f);
            p.Go(0.5f, [&] { aside = std::max(aside, Len(p.out.frame.head.p - eye - (p.in.head.p - was))); });
            if (broken.empty())
                broken = p.broken;
            Play q(body, rate, &g_room.space, 0.002f);
            q.Go(0.3f);
            q.TakeAtFace();
            q.Both({0.0f, 0.0f, -0.2f}, 0.4f);
            q.Go(0.7f);
            const V3 there = q.out.cabinFromRoom.p;
            q.Go(1.0f, [&] { trembled = std::max(trembled, Len(q.out.cabinFromRoom.p - there)); });
            if (broken.empty())
                broken = q.broken;
        }
    Check(worst < 0.001f, "C1 one to one with the hands, ahead and back", "%.2f mm off at the worst", 1000 * worst);
    Check(late < 0.035f, "C2 ... and close behind them on the way", "%.0f mm at the most", 1000 * late);
    Check(still < 1e-4f && picture < 1e-3f, "C3 held still, the cabin and the picture are still", "%.3f mm, picture %.4f", 1000 * still, picture);
    Check(aside < 1e-4f, "C4 ... and the head goes one to one in it", "%.3f mm off", 1000 * aside);
    Check(trembled < 0.0035f, "C5 hands trembling by 2 mm hardly move it", "%.1f mm at the most", 1000 * trembled);
    Check(broken.empty(), "C6 every frame of it", "%s", broken.c_str());
}

void LetGoAnywhere() {
    int wrong = 0, plays = 0;
    float over = 0.0f, longest = 0.0f, jerk = 0.0f;
    std::string broken, what;
    const float whole = place::kSeatEye.z - place::kUpper.middle.z - 0.055f;
    for (float rate : kRates)
        for (float at : {0.04f, 0.10f, 0.15f, 0.20f, 0.25f, 0.29f})
            for (float speed : {0.0f, 0.4f, -0.4f}) {
                Play p({}, rate);
                p.Go(0.3f);
                p.TakeAtFace();
                const float from = p.Eye();
                // There slowly (so nothing goes home by itself), a wait, then with that speed on and the grips open.
                const float run = speed != 0.0f ? 0.06f : 0.0f;
                p.Both({0.0f, 0.0f, -(at - (speed > 0 ? run : speed < 0 ? -run : 0.0f))}, 0.8f);
                p.Go(1.0f);
                if (speed != 0.0f) {
                    p.Both({0.0f, 0.0f, speed > 0 ? -2 * run : 2 * run}, 2 * run / std::fabs(speed) * 1.6f);
                    p.Go(run / std::fabs(speed) * 1.6f - 0.03f);
                }
                p.gripTo[plays % 2] = 0.0f;
                p.Go(0.05f);
                const float gone = p.Eye() - from;
                const int to = gone < 0.075f ? -1 : gone > whole - 0.075f ? 1 : speed > 0 ? 1 : speed < 0 ? -1 : gone > whole / 2 ? 1 : -1;
                float took = 0.0f, last = p.Eye(), back = 0.0f;
                bool there = false;
                p.Go(1.0f, [&] {
                    if (!there)
                        took += 1.0f / rate;
                    there |= p.out.show != Show::kSliding;
                    if (p.out.show != Show::kFull) {
                        back = std::max(back, (last - p.Eye()) * to);
                        last = p.Eye();
                        over = std::max(over, to > 0 ? p.Eye() - (0.055f + whole) : 0.055f - p.Eye());
                    }
                });
                ++plays;
                const bool good = p.out.show == (to > 0 ? Show::kSeat : Show::kFull);
                wrong += !good;
                if (!good && what.empty())
                    what = "at " + std::to_string(at) + " with " + std::to_string(speed) + " m/s";
                longest = std::max(longest, took), jerk = std::max(jerk, back);
                if (broken.empty())
                    broken = p.broken;
            }
    Check(!wrong, "C7 let go anywhere: on to the end he was going to, or the nearer one", "%d of %d wrong%s%s", wrong, plays, what.empty() ? "" : ": ", what.c_str());
    Check(longest < 0.75f, "C8 ... within about a third of a second and never long", "%.2f s at the longest", longest);
    Check(over < 0.0005f && jerk < 0.012f, "C9 ... without swinging over or back", "%.2f mm over, %.1f mm back", 1000 * over, 1000 * jerk);
    Check(broken.empty(), "C10 every frame of it", "%s", broken.c_str());
}

void CaughtAgain() {
    float worst = 0.0f;
    int bad = 0;
    std::string broken;
    for (float rate : kRates)
        for (float after : {0.06f, 0.12f, 0.20f}) {
            Play p({}, rate);
            p.Go(0.3f);
            p.TakeAtFace();
            p.Both({0.0f, 0.0f, -0.24f}, 0.6f);
            p.Go(0.45f);
            p.gripTo[0] = 0.0f;
            p.Go(0.06f + after);
            p.gripTo[0] = 1.0f;
            p.Go(0.25f);
            const float eye = p.Eye();
            const bool sliding = p.out.show == Show::kSliding;
            p.Go(0.6f, [&] { worst = std::max(worst, std::fabs(p.Eye() - eye)); });
            bad += sliding && !p.Said("caught again");
            if (broken.empty())
                broken = p.broken;
        }
    Check(!bad && worst < 0.20f, "C11 caught again on the way: the hands have it", "%d not, moved %.1f mm after", bad, 1000 * worst);
    Check(broken.empty(), "C12 every frame of it", "%s", broken.c_str());
}

void SoftEnd() {
    Play p;
    p.Go(0.3f);
    p.TakeAtFace();
    p.Both({0.0f, 0.0f, -0.70f}, 1.0f);
    p.Go(1.3f);
    const float beyond = p.Eye() - (place::kSeatEye.z - place::kUpper.middle.z);
    Check(p.out.show == Show::kSeat && beyond > 0.01f && beyond < 0.04f, "C13 pushed on past the seat: a soft end", "%.1f cm beyond", 100 * beyond);
    p.Both({0.0f, 0.0f, 0.10f}, 0.4f);
    p.Go(0.7f);
    const float back = p.Eye() - (place::kSeatEye.z - place::kUpper.middle.z);
    Check(back < -0.03f, "C14 ... and turning back takes hold at once", "%.1f cm from the seat after 10 cm back", 100 * back);
    p.Both({0.0f, 0.0f, -0.10f}, 0.4f);
    p.Go(0.6f);
    p.Grips(0.0f);
    p.Go(0.8f);
    Check(std::fabs(p.Eye() - (place::kSeatEye.z - place::kUpper.middle.z)) < 1e-4f && p.out.show == Show::kSeat, "C15 ... let go there: the seat's own place", "%.2f mm off",
          1000 * (p.Eye() - (place::kSeatEye.z - place::kUpper.middle.z)));
    Kept(p, "C16 every frame of it");
}

// The picture on the way: by the eyes' distance alone; the camera's follow no faster than 120 degrees a second of the head's turn (Judge).
void PictureOnTheWay() {
    std::string broken;
    bool falls = true, whole = true, seat = true;
    float slowest = 0.0f;
    for (float left : {0.0f, 25.0f, -50.0f, 80.0f})
        for (float seconds : {0.25f, 0.6f, 2.0f}) {
            Play p({}, 90.0f);
            p.Go(0.3f);
            p.Head({}, Looks(left, 10), 0.3f);
            p.Go(0.4f);
            for (int side = 0; side < 2; ++side)  // (his hands beside the turned head: ahead is still the room's ahead)
                p.Hand(side, p.Face(side), 0.4f);
            p.Go(0.5f);
            p.Grips(1.0f);
            p.Go(0.15f);
            p.Both({0, 0, -0.5f}, seconds);
            float flat = 0.0f, follow = 1.0f;
            p.Go(seconds + 0.3f, [&] {
                falls &= p.out.frame.flat >= flat - 1e-3f && p.out.follow <= follow + 1e-3f;
                flat = p.out.frame.flat, follow = p.out.follow;
                if (p.Eye() > 0.30f)
                    whole &= p.out.frame.flat > 0.999f;
            });
            p.Grips(0.0f);
            float took = 0.0f;
            p.Go(1.2f, [&] { took += p.out.follow > 0.0f ? 1.0f / 90.0f : 0.0f; });
            slowest = std::max(slowest, took);
            seat &= p.out.show == Show::kSeat && p.out.follow == 0.0f && p.out.frame.flat == 1.0f && p.out.frame.over == 0.0f;
            // ... and in again.
            p.ReachHandles();
            p.Grips(1.0f);
            p.Go(0.15f);
            p.Both({0, 0, 0.48f}, seconds);
            p.Go(seconds + 1.0f);
            seat &= p.out.show == Show::kFull;
            if (broken.empty())
                broken = p.broken;
        }
    Check(falls && whole, "C17 out: from the window to the picture on the glass and never back, whole well before the seat");
    Check(seat, "C18 ... in the seat the picture on the glass and the camera straight ahead; in again the full view", "the camera there %.2f s after the grips at the latest", slowest);
    Check(broken.empty(), "C19 every frame of it, the head turned up to 80 degrees", "%s", broken.c_str());
}

// ------------------------------------------------------------------ D, in again ------------------------------------------------------------------

void WayIn() {
    int bad = 0, plays = 0;
    float off = 0.0f;
    std::string what;
    for (const Body& body : People())
        for (float rate : kRates)
            for (float trembles : {0.0f, 0.003f}) {
                Play p(body, rate, &g_room.space, trembles);
                p.Go(0.4f);
                bool good = p.SitBack();
                p.Head(body.head + V3{0.04f, -0.02f, body.arms < 0.45f ? -0.09f : -0.03f}, Looks(5, -5), 0.4f);  // (short arms lean to it)
                p.ReachHandles();
                p.Grips(1.0f);
                p.Go(0.15f);
                good &= p.out.frame.hand[0].hold == Hold::kMonitor && p.out.frame.hand[1].hold == Hold::kMonitor && p.out.show == Show::kSeat;
                // Pulled till the hands are at the cheekbones.
                for (int side = 0; side < 2; ++side) {
                    Pose to = p.Face(side);
                    p.Hand(side, to, 0.8f);
                }
                V3 last;
                p.Go(1.3f, [&] {
                    if (p.out.show == Show::kSliding)
                        last = p.out.frame.head.p;
                });
                off = std::max(off, std::max(std::fabs(last.x - place::kUpper.middle.x), std::fabs(last.y - place::kUpper.middle.y)));
                good &= p.out.show == Show::kFull && p.out.ownsGrips;   // (the grips that pulled him in are the cabin's till they open)
                p.Grips(0.0f);
                p.Go(0.3f);
                p.trigger[1] = 0.7f, p.stick[0][1] = 0.5f;
                p.Go(0.1f);
                good &= p.out.show == Show::kFull && !p.out.ownsGrips && p.out.fire == 0.7f && p.out.drive[1] == 0.5f;
                p.trigger[1] = 0.0f;
                p.Hand(0, p.Lap(0), 0.4f), p.Hand(1, p.Lap(1), 0.4f);
                p.Go(0.6f);
                good &= p.SitBack();  // ... and out again
                ++plays;
                if (!good || !p.broken.empty()) {
                    ++bad;
                    if (what.empty())
                        what = std::string(body.name) + " at " + std::to_string(int(rate)) + ": " + (p.broken.empty() ? "not where he should be" : p.broken);
                }
            }
    Check(!bad, "D1 in by both hands on the handles and out again, five people, five rates", "%d of %d failed%s%s", bad, plays, what.empty() ? "" : ": ", what.c_str());
    Check(off < 0.012f, "D2 ... the eyes before the glass' middle at the end, wherever the head was", "%.1f mm off", 1000 * off);
}

void WayInByRule() {
    // One to one, and stopping half way stays there.
    float worst = 0.0f, still = 0.0f;
    std::string broken;
    bool alone = true, arms = true, down = true, early = true, joined = true;
    for (float rate : kRates) {
        Play p({}, rate);
        p.SitBack();
        p.ReachHandles();
        p.Grips(1.0f);
        p.Go(0.15f);
        const float from = p.Eye();
        p.Both({0, 0, 0.12f}, 0.4f);
        p.Go(0.8f);
        worst = std::max(worst, std::fabs(from - p.Eye() - 0.12f));
        p.Both({0, 0, 0.10f}, 0.4f);
        p.Go(0.8f);
        worst = std::max(worst, std::fabs(from - p.Eye() - 0.22f));
        const float eye = p.Eye();
        p.Go(2.0f, [&] { still = std::max(still, std::fabs(p.Eye() - eye)); });
        if (broken.empty())
            broken = p.broken;

        // Short arms, or hands that took hold a little before the monitor: past two thirds and still pulling, the rest goes by itself.
        Play q({}, rate);
        q.SitBack();
        q.ReachHandles();
        q.Grips(1.0f);
        q.Go(0.15f);
        q.Both({0, 0, 0.335f}, 0.7f);
        q.Go(1.4f);
        arms &= q.out.show == Show::kFull;

        // One hand alone holds the handle and moves nothing; the other joins, and both pull.
        Play a({}, rate);
        a.SitBack();
        const V3 cabin = a.out.cabinFromRoom.p;
        Pose to = a.AtHandle(1);
        a.Hand(1, to, 0.5f);
        a.Go(0.6f);
        a.gripTo[1] = 1.0f;
        a.Go(0.3f);
        alone &= a.out.frame.hand[1].hold == Hold::kMonitor && a.out.frame.hand[0].hold == Hold::kStick;
        a.Hand(1, V3{0, 0, 0.25f}, 0.5f);
        a.Go(0.7f);
        alone &= Len(a.out.cabinFromRoom.p - cabin) == 0.0f && a.out.show == Show::kSeat && a.out.frame.hand[1].hold == Hold::kMonitor;
        a.Hand(1, V3{0, 0, -0.25f}, 0.5f);
        a.Hand(0, a.AtHandle(0), 0.5f);
        a.Go(0.7f);
        a.gripTo[0] = 1.0f;
        a.Go(0.2f);
        joined &= a.out.frame.hand[0].hold == Hold::kMonitor && a.out.show == Show::kSeat;
        a.Both({0, 0, 0.47f}, 0.8f);
        a.Go(1.3f);
        joined &= a.out.show == Show::kFull;

        // Arms let down into the lap with the grips still closed: they come nearer to him, but he isn't pulled in.
        Play d({}, rate);
        d.Go(0.3f);
        d.TakeAtFace();
        d.Both({0, 0, -0.5f}, 0.6f);
        d.Go(1.0f);
        d.Hand(0, d.Lap(0), 0.7f), d.Hand(1, d.Lap(1), 0.7f);
        d.Go(1.5f);
        down &= d.out.show == Show::kSeat;
        d.Grips(0.0f);
        d.Go(1.0f);
        down &= d.out.show == Show::kSeat && std::fabs(d.Eye() - (place::kSeatEye.z - place::kUpper.middle.z)) < 1e-3f && d.out.frame.hand[0].hold == Hold::kStick;

        // The fists made on the way there.
        Play e({}, rate);
        e.SitBack();
        for (int side = 0; side < 2; ++side)
            e.Hand(side, e.AtHandle(side), 0.6f);
        e.Go(0.25f);
        e.Grips(1.0f);
        e.Go(0.55f);
        early &= e.out.frame.hand[0].hold == Hold::kMonitor && e.out.frame.hand[1].hold == Hold::kMonitor;
        for (const Play* x : {&q, &a, &d, &e})
            if (broken.empty())
                broken = x->broken;
    }
    Check(worst < 0.001f && still < 2e-4f, "D3 one to one, and half way he stays as long as he likes", "%.2f mm off, %.2f mm by itself", 1000 * worst, 1000 * still);
    Check(arms, "D4 past two thirds and still pulling: the rest by itself");
    Check(alone, "D5 one hand alone holds the handle and moves nothing");
    Check(joined, "D6 ... the other joins it, and both pull him in");
    Check(down, "D7 arms let down with the grips closed: he stays in the seat");
    Check(early, "D8 grips closed on the way there take hold");
    Check(broken.empty(), "D9 every frame of it", "%s", broken.c_str());
}

// How near a hand has to be to its handle, and that the left one's isn't the right one's.
void Reach() {
    int missed = 0, wrong = 0;
    std::string broken;
    Chance c;
    for (int k = 0; k < 120; ++k) {
        // Somewhere about its handle: within 9 cm it always holds, from 25 cm on it never does. The left hand stays in the lap in every other one.
        Play p({}, kRates[k % 5], &g_room.space, 0.001f);
        p.SitBack();
        const bool in = k % 4 < 2, both = k & 1;
        for (int side = both ? 0 : 1; side < 2; ++side) {
            V3 way{c.In(-1, 1), c.In(-1, 1), c.In(0.0f, 1)};
            way = way * ((in ? c.In(0.0f, 0.09f) : c.In(0.25f, 0.35f)) / Len(way));
            if (!in && way.z < 0.15f)
                way = {way.x, way.y, 0.25f};  // (not into the panel or to the toy)
            if (side == 0 && in)
                way.x = std::fabs(way.x);
            Pose to = p.AtHandle(side);
            to.p = to.p + way;
            p.Hand(side, to, 0.5f);
        }
        p.Go(0.6f);
        if (both)
            p.Grips(1.0f);
        else
            p.gripTo[1] = 1.0f;
        p.Go(0.8f);
        for (int side = both ? 0 : 1; side < 2; ++side) {
            const bool holds = p.out.frame.hand[side].hold == Hold::kMonitor;
            missed += in && !holds, wrong += !in && holds;
        }
        if (broken.empty())
            broken = p.broken;
    }
    Check(!missed && !wrong, "D10 within 9 cm of its handle a hand always holds it, from 25 cm on never", "%d missed, %d from afar", missed, wrong);
    Play p;
    p.SitBack();
    p.Hand(0, p.AtHandle(1), 0.5f), p.Hand(1, p.AtHandle(0), 0.5f), p.Go(0.6f);
    p.Grips(1.0f), p.Go(0.5f);
    Check(p.out.frame.hand[0].hold != Hold::kMonitor && p.out.frame.hand[1].hold != Hold::kMonitor && p.out.show == Show::kSeat, "D11 the hands crossed hold nothing");
    if (broken.empty())
        broken = p.broken;
    Check(broken.empty(), "D12 every frame of it", "%s", broken.c_str());
}

// ------------------------------------------------------------------ E, the hands ------------------------------------------------------------------

Pose Stick(int side, const float lean[2]) {
    // The stick's own frame, by its words (cabintypes.h): lean[0] to the right, lean[1] away from him, one turn about its foot.
    const V3 axis{-lean[1], 0.0f, -lean[0]};
    const Pose on = cabinhands::OnStick(static_cast<cabin::Side>(side));
    const Pose foot{Len(axis) > 1e-6f ? Axis(axis, Len(axis)) : Q4{}, place::kStickFoot[side]};
    return foot * (Len(on.p) > 0.0f ? on : Pose{{}, place::kStickGrip[side] - place::kStickFoot[side]});
}

void HandsAtRest() {
    int bad = 0, changes = 0;
    float off = 0.0f;
    std::string broken;
    Chance c;
    for (int k = 0; k < 24; ++k) {
        Body b;
        b.name = "somebody", b.arms = 0.5f;
        b.lap = {c.In(0.02f, 0.35f), c.In(-0.75f, -0.42f), c.In(-0.50f, 0.10f)};
        b.held = Looks(c.In(-60, 60), c.In(-80, 40), c.In(-60, 60));
        Play p(b, kRates[k % 5], &g_room.space, 0.003f);
        p.chance.x += k * 977;
        p.SitBack();
        p.changes[0] = p.changes[1] = 0;
        p.Go(8.0f, [&] {
            for (int side = 0; side < 2; ++side) {
                const cabin::Hand& h = p.out.frame.hand[side];
                bad += h.hold != Hold::kStick;
                const Pose at = Stick(side, p.out.frame.stick[side]);
                off = std::max(off, Len(h.palm.p - at.p) + 0.05f * AngleOf(h.palm.q, at.q));
            }
        });
        changes += p.changes[0] + p.changes[1];
        if (broken.empty())
            broken = p.broken;
    }
    Check(!bad && !changes, "E1 hands anywhere in the lap hold their sticks, trembling or not", "%d frames without, %d changes, 24 laps", bad, changes);
    Check(off < 1e-4f, "E2 ... and the palm goes with the stick", "%.3f mm off", 1000 * off);
    Check(broken.empty(), "E3 every frame of it", "%s", broken.c_str());
}

void Reaching() {
    int bad = 0;
    float longest = 0.0f, shortest = 9.0f, apart = 0.0f;
    std::string broken, what;
    for (float rate : kRates)
        for (int kind = 0; kind < 4; ++kind) {
            // To the toy, to the handle, up before his eyes, out to the side: free on the way, his own hand one to one, and back on the stick.
            Play p({}, rate);
            p.SitBack();
            const int side = kind == 0 ? 0 : 1;
            const V3 there[] = {place::kToyHome.p + V3{0.02f, 0.06f, 0.10f}, place::kHandle[1].middle + V3{0.03f, 0.0f, 0.04f}, place::kSeatEye + V3{0.10f, -0.05f, -0.30f},
                                place::kSeatEye + V3{0.35f, -0.18f, -0.10f}};
            p.changes[0] = p.changes[1] = 0;
            float turning = -1.0f;
            const auto watch = [&] {
                const cabin::Hand& h = p.out.frame.hand[side];
                if (p.since[side] == 0.0f)
                    turning = 0.0f;
                else if (turning >= 0.0f)
                    turning += 1.0f / rate;
                const V3 real = p.InCabin(p.in.hand[side].grip.p);
                const Pose to = h.hold == Hold::kOpen ? Pose{p.in.hand[side].grip.q, real} : Stick(side, p.out.frame.stick[side]);
                if (turning >= 0.0f && Len(h.palm.p - to.p) < 5e-4f)
                    longest = std::max(longest, turning), shortest = std::min(shortest, turning), turning = -1.0f;
                cabinspace::Hit hit;  // (as long as nothing is in its way)
                if (h.hold == Hold::kOpen && turning < 0.0f && !p.in.space->Near(real, 0.045f, hit))
                    apart = std::max(apart, Len(h.palm.p - real));
            };
            p.Hand(side, {{}, p.InRoom(there[kind])}, 0.6f);
            p.Go(1.0f, watch);
            const bool freed = p.out.frame.hand[side].hold == Hold::kOpen && p.out.frame.hand[1 - side].hold == Hold::kStick;
            p.Go(1.5f, watch);   // (he keeps it there a while)
            const bool stayed = p.out.frame.hand[side].hold == Hold::kOpen;
            p.Hand(side, p.Lap(side), 0.6f);
            p.Go(1.0f, watch);
            const bool back = p.out.frame.hand[side].hold == Hold::kStick && p.changes[side] == 2 && p.changes[1 - side] == 0;
            if (!freed || !stayed || !back) {
                ++bad;
                if (what.empty())
                    what = "kind " + std::to_string(kind) + " at " + std::to_string(int(rate)) + (!freed ? ": not free" : !stayed ? ": didn't stay free" : ": not back") + ", " +
                           std::to_string(p.changes[side]) + " changes";
            }
            if (broken.empty())
                broken = p.broken;
        }
    Check(!bad, "E4 a hand that reaches for something is free, and back on its stick after it", "%d of 20 failed%s%s", bad, what.empty() ? "" : ": ", what.c_str());
    Check(longest < 0.20f && shortest > 0.05f, "E5 ... each change one short way", "%.2f to %.2f s till there is nothing to be seen of it", shortest, longest);
    Check(apart < 5e-4f, "E6 ... the free hand is his own, one to one", "%.2f mm off", 1000 * apart);
    Check(broken.empty(), "E7 every frame of it", "%s", broken.c_str());
}

void AtTheEdge() {
    // Hovering about where the hand is let off its stick: hardly any change, however it trembles.
    int most = 0;
    std::string broken;
    for (float rate : kRates)
        for (int kind = 0; kind < 3; ++kind) {
            Play p({}, rate, &g_room.space, 0.003f);
            p.SitBack();
            const V3 lap = p.Lap(1).p, handle = p.AtHandle(1).p;
            if (kind == 2)
                p.Head({}, Looks(-25, 0), 0.4f);  // (at the handle; a hand forgotten beside it goes to its stick after a while)
            p.changes[1] = 0;
            for (int i = 0; i < 40; ++i) {
                const float away = i & 1 ? 0.235f : 0.262f, near_ = i & 1 ? 0.146f : 0.156f;
                const V3 to = kind == 0 ? lap + V3{0, away, 0} : kind == 1 ? lap + V3{away * 0.7f, away * 0.7f, 0} : handle + V3{0.03f, 0.0f, near_};
                p.Hand(1, {{}, to}, i ? 0.25f : 0.5f);
                p.Go(0.3f);
            }
            most = std::max(most, p.changes[1]);
            if (broken.empty())
                broken = p.broken;
        }
    Check(most <= 1, "E8 at the edge of it no flicker", "%d changes in 12 s at the most", most);
    Check(broken.empty(), "E9 every frame of it", "%s", broken.c_str());
}

void Dropouts() {
    int bad = 0;
    std::string broken, what;
    const auto fail = [&](const char* w) { ++bad; if (what.empty()) what = w; };
    for (float rate : kRates) {
        Play p({}, rate, &g_room.space, 0.001f);
        p.SitBack();
        p.changes[0] = p.changes[1] = 0;
        for (int i = 0; i < 12; ++i) {  // short ones, in the lap
            p.tracked[i & 1] = false;
            p.Go(0.05f + 0.04f * i);
            p.tracked[i & 1] = true;
            p.Go(0.3f);
        }
        if (p.changes[0] + p.changes[1])
            fail("a hand left its stick for a dropout in the lap");
        // A free hand gone for good: on its stick.
        p.Hand(1, {{}, p.InRoom(place::kSeatEye + V3{0.1f, -0.1f, -0.3f})}, 0.5f);
        p.Go(0.8f);
        if (p.out.frame.hand[1].hold != Hold::kOpen)
            fail("not free");
        p.tracked[1] = false;
        p.Go(0.1f);
        if (p.out.frame.hand[1].hold != Hold::kOpen)
            fail("a short dropout took the free hand away");
        p.Go(0.6f);
        if (p.out.frame.hand[1].hold != Hold::kStick || !p.out.frame.hand[1].shown)
            fail("a hand that isn't tracked isn't on its stick");
        p.tracked[1] = true;
        p.Go(0.5f);
        if (p.out.frame.hand[1].hold != Hold::kOpen)
            fail("not free again");
        p.Hand(1, p.Lap(1), 0.5f);
        p.Go(0.8f);
        // On the handles, pulling: one of them gone for a moment, then found again ten centimetres on.
        p.ReachHandles();
        p.Grips(1.0f);
        p.Go(0.2f);
        p.Both({0, 0, 0.20f}, 0.8f);
        p.Go(0.3f);
        p.tracked[0] = false;
        p.Go(0.25f);
        p.tracked[0] = true;
        p.Go(0.6f);
        if (p.out.frame.hand[0].hold != Hold::kMonitor || p.out.show != Show::kSliding || std::fabs(p.Eye() - 0.303f) > 0.03f)
            fail("a dropout while pulling lost the monitor or the way");
        if (broken.empty())
            broken = p.broken;
    }
    Check(!bad, "E10 dropouts: the stick, the free hand, the handles", "%d wrong%s%s", bad, what.empty() ? "" : ": ", what.c_str());
    Check(broken.empty(), "E11 every frame of it", "%s", broken.c_str());
}

void HandAndSteel() {
    // The free hand pushed deep into the panel, along it, and out again: 4 cm off it, his own again as soon as it is out.
    std::string broken;
    float after = 0.0f, least = 1.0f;
    for (float rate : kRates) {
        Play p({}, rate);
        p.SitBack();
        const V3 before{0.98f, 2.30f, 0.25f};
        p.Hand(1, {{}, p.InRoom(before)}, 0.5f);
        p.Go(0.7f);
        for (const V3& to : {V3{0.98f, 2.30f, -0.05f}, V3{0.70f, 2.33f, -0.05f}, V3{0.70f, 2.33f, 0.20f}, V3{0.98f, 2.30f, 0.25f}}) {
            p.Hand(1, {{}, p.InRoom(to)}, 0.4f);
            p.Go(0.5f, [&] {
                cabinspace::Hit hit;
                if (p.in.space->Near(p.out.frame.hand[1].palm.p, 0.3f, hit))
                    least = std::min(least, hit.away);
            });
        }
        p.Go(0.3f);
        after = std::max(after, Len(p.out.frame.hand[1].palm.p - before));
        if (broken.empty())
            broken = p.broken;
    }
    Check(least > 0.039f, "E12 a free hand never goes into the steel", "%.1f mm at the least", 1000 * least);
    Check(after < 1e-3f, "E13 ... and is his own again once it is out", "%.2f mm off", 1000 * after);
    Check(broken.empty(), "E14 every frame of it", "%s", broken.c_str());
}

// What the drawing is told of each hand.
void WhatTheHandsTell() {
    Play p;
    p.SitBack();
    p.trigger[0] = 0.3f, p.gripTo[1] = 0.5f;
    p.Go(0.3f);
    const cabin::Hand* h = p.out.frame.hand;
    const bool sits = h[0].closed == 1.0f && h[1].closed == 1.0f && h[0].trigger == 0.3f && std::fabs(h[1].grip - 0.5f) < 1e-3f && h[0].grip == 0.0f && h[0].thumb && h[1].thumb;
    p.Hand(1, {{}, p.InRoom(place::kSeatEye + V3{0.1f, -0.05f, -0.3f})}, 0.5f);
    float least = 1.0f;
    bool after = true;
    p.Go(1.0f, [&] {
        // The fingers open under the old hold; only then is it another.
        if (p.before.frame.hand[1].hold != h[1].hold)
            after &= p.before.frame.hand[1].closed < 0.35f && h[1].closed < 0.35f;
        least = std::min(least, h[1].closed);
    });
    Check(sits && least == 0.0f && h[1].hold == Hold::kOpen && after, "E17 closed on the stick, open when free, grip, trigger and thumb as they are");
    Kept(p, "E18 every frame of it");
}

void OnADesk() {
    Body b;
    b.lap = {0.17f, -0.22f, -0.36f};  // (the elbows on a desk, the hands up before him)
    Play p(b, 72.0f, &g_room.space, 0.002f);
    p.SitBack();
    p.Go(2.5f);
    Check(p.out.frame.hand[0].hold == Hold::kStick && p.out.frame.hand[1].hold == Hold::kStick, "E15 the elbows on a desk: the hands still find their sticks");
    Kept(p, "E16 every frame of it");
}

// ------------------------------------------------------------------ F, the sticks ------------------------------------------------------------------

void Sticks() {
    float worst = 0.0f, apart = 0.0f, through = 0.0f;
    std::string broken;
    for (float rate : kRates) {
        Play p({}, rate);
        p.SitBack();
        for (int side = 0; side < 2; ++side)
            for (const auto& to : {std::pair<float, float>{1.0f, 0.0f}, {0.0f, 1.0f}, {-1.0f, 0.0f}, {0.0f, -1.0f}, {0.7f, 0.7f}, {0.3f, -0.4f}, {0.0f, 0.0f}}) {
                const float* lean = p.out.frame.stick[side];
                const float from[2] = {lean[0], lean[1]};
                p.stick[side][0] = to.first, p.stick[side][1] = to.second;
                float t = 0.0f;
                p.Go(0.4f, [&] {
                    // Eased with 50 ms: after t what is left of the way is e^(-t / 0.05), the same at every rate.
                    t += 1.0f / rate;
                    for (int k = 0; k < 2; ++k) {
                        const float want = (k ? to.second : to.first) * place::kStickMost;
                        apart = std::max(apart, std::fabs(lean[k] - (want + (from[k] - want) * std::exp(-t / 0.05f))));
                    }
                    const float* tank = side ? p.out.turn : p.out.drive;
                    through = std::max(through, std::fabs(tank[0] - to.first) + std::fabs(tank[1] - to.second));
                });
                worst = std::max(worst, std::fabs(lean[0] - to.first * place::kStickMost) + std::fabs(lean[1] - to.second * place::kStickMost));
            }
        if (broken.empty())
            broken = p.broken;
    }
    Check(worst < 0.002f && apart < 0.003f, "F1 the sticks lean with the thumbsticks, eased by 50 ms", "%.4f rad off at the end, %.4f on the way", worst, apart);
    Check(through == 0.0f, "F2 ... and the tank gets the thumbsticks as they are", "%.4f off", through);
    Check(broken.empty(), "F3 every frame of it", "%s", broken.c_str());
}

void ByMotion() {
    int bad = 0;
    std::string broken, what;
    const auto want = [&](bool good, const char* w, float a, float b) {
        if (good)
            return;
        ++bad;
        if (what.empty())
            what = std::string(w) + " (" + std::to_string(a) + ", " + std::to_string(b) + ")";
    };
    float back = 0.0f, trembles = 0.0f;
    const Q4 holds[] = {{}, Looks(0, -50, 0), Looks(20, 30, -40)};
    for (float rate : kRates)
        for (int side = 0; side < 2; ++side)
            for (const Q4& hold : holds) {
                Body b;
                b.held = hold;
                Play p(b, rate);
                p.SitBack();
                const float* tank = side ? p.out.turn : p.out.drive;
                const Pose lap = p.Lap(side);
                // Off: the hand's motion does nothing.
                p.gripTo[side] = 1.0f;
                p.Go(0.2f);
                p.Hand(side, {Mul(Looks(0, -25), lap.q), lap.p}, 0.3f);
                p.Go(0.5f);
                want(tank[0] == 0.0f && tank[1] == 0.0f, "off, and it drives", tank[0], tank[1]);
                p.gripTo[side] = 0.0f;
                p.Hand(side, lap, 0.3f);
                p.Go(0.5f);
                p.in.motion = true;
                p.Go(0.3f);
                want(tank[0] == 0.0f && tank[1] == 0.0f, "open, and it drives", tank[0], tank[1]);
                p.gripTo[side] = 1.0f;
                p.Go(0.2f);
                const auto tilt = [&](float right, float ahead, V3 by) {  // degrees: the hand's top to the right, ahead
                    p.Hand(side, {Mul(Mul(Axis({1, 0, 0}, -ahead * kDeg), Axis({0, 0, 1}, -right * kDeg)), lap.q), lap.p + by}, 0.3f);
                    p.Go(0.6f);
                };
                tilt(0, 21, {}), want(tank[1] > 0.99f && std::fabs(tank[0]) < 0.01f, "ahead", tank[0], tank[1]);
                want(p.out.frame.stick[side][1] > 0.98f * place::kStickMost && std::fabs(p.out.frame.stick[side][0]) < 0.01f, "ahead, the stick", p.out.frame.stick[side][0], p.out.frame.stick[side][1]);
                tilt(0, -21, {}), want(tank[1] < -0.99f && std::fabs(tank[0]) < 0.01f, "back", tank[0], tank[1]);
                tilt(21, 0, {}), want(tank[0] > 0.99f && std::fabs(tank[1]) < 0.01f, "right", tank[0], tank[1]);
                tilt(-21, 0, {}), want(tank[0] < -0.99f && std::fabs(tank[1]) < 0.01f, "left", tank[0], tank[1]);
                tilt(0, 2.5f, {}), want(tank[0] == 0.0f && tank[1] == 0.0f, "within its rest", tank[0], tank[1]);
                tilt(0, 11.5f, {}), want(tank[1] > 0.25f && tank[1] < 0.60f, "half way", tank[0], tank[1]);
                tilt(0, 0, {0, 0, -0.05f}), want(tank[1] > 0.95f, "moved ahead", tank[0], tank[1]);
                tilt(0, 0, {0.05f, 0, 0}), want(tank[0] > 0.95f, "moved to the right", tank[0], tank[1]);
                tilt(0, 0, {0, 0.06f, 0}), want(tank[0] == 0.0f && tank[1] == 0.0f, "lifted", tank[0], tank[1]);
                // As a stick is really moved: about a foot 12 cm under the hand, tilt and way together.
                tilt(0, 15, {0, 0.12f * (std::cos(15 * kDeg) - 1), -0.12f * std::sin(15 * kDeg)});
                want(std::fabs(p.out.frame.stick[side][1] - 15 * kDeg) < 0.01f, "as a real stick, 15 degrees", p.out.frame.stick[side][0], p.out.frame.stick[side][1]);
                p.Hand(side, {Mul(Axis({0, 1, 0}, 40 * kDeg), lap.q), lap.p}, 0.3f), p.Go(0.6f);
                want(tank[0] == 0.0f && tank[1] == 0.0f, "twisted about itself", tank[0], tank[1]);
                tilt(0, 0, {}), want(tank[0] == 0.0f && tank[1] == 0.0f && std::fabs(p.out.frame.stick[side][1]) < 1e-3f, "back where it was: no drift", tank[0], tank[1]);
                // The thumbstick still counts: the larger of the two, each way.
                p.stick[side][0] = -0.8f;
                tilt(0, 21, {}), want(tank[0] == -0.8f && tank[1] > 0.99f, "with the thumb", tank[0], tank[1]);
                p.stick[side][0] = 0.0f;
                // Let go: nothing at once, and the stick back in about 0.15 s.
                p.gripTo[side] = 0.0f;
                while (p.s.palm[side].closed)
                    p.Go(1.0f / rate);
                want(tank[1] == 0.0f, "let go, and it still drives", tank[0], tank[1]);
                p.Go(0.15f);
                back = std::max(back, std::fabs(p.out.frame.stick[side][1]));
                // Trembling alone doesn't drive.
                p.Hand(side, lap, 0.2f);
                p.Go(0.4f);
                p.tremble = 0.0015f, p.tilt = 0.5f * kDeg;
                p.gripTo[side] = 1.0f;
                p.Go(3.0f, [&] { trembles = std::max(trembles, std::fabs(tank[0]) + std::fabs(tank[1])); });
                if (broken.empty())
                    broken = p.broken;
            }
    Check(!bad, "F4 by motion: tilt and way, ahead and aside, both hands, however they are held", "%d wrong%s%s", bad, what.empty() ? "" : ": ", what.c_str());
    Check(back < 0.06f * place::kStickMost, "F5 ... let go, the stick is back within 0.15 s", "%.1f %% of it left", 100 * back / place::kStickMost);
    Check(trembles < 0.15f, "F6 ... trembling hardly drives", "%.2f at the most", trembles);
    Check(broken.empty(), "F7 every frame of it", "%s", broken.c_str());
}

// ------------------------------------------------------------------ G, fire and zoom ------------------------------------------------------------------

void Triggers() {
    Play p;
    p.Go(0.3f);
    p.trigger[0] = 0.6f, p.trigger[1] = 0.9f;
    p.Go(0.2f);
    const bool full = p.out.zoom == 0.6f && p.out.fire == 0.9f;
    p.TakeAtFace();
    bool none = p.out.fire == 0.0f && p.out.zoom == 0.0f;
    p.Both({0, 0, -0.5f}, 0.6f);
    p.Go(0.8f, [&] { none &= p.out.fire == 0.0f && p.out.zoom == 0.0f; });
    p.Grips(0.0f);
    bool still = true;
    p.Go(0.5f, [&] { still &= p.out.fire == 0.0f && p.out.zoom == 0.0f; });
    p.trigger[1] = 0.0f;
    p.Go(0.05f);
    p.trigger[1] = 1.0f;
    p.Go(0.05f);
    const bool again = p.out.fire == 1.0f && p.out.zoom == 0.0f && p.out.frame.pulled[1] == 1.0f;
    p.trigger[0] = p.trigger[1] = 0.0f;
    p.Hand(0, p.Lap(0), 0.4f), p.Hand(1, p.Lap(1), 0.4f);
    p.Go(0.8f);
    p.trigger[0] = 0.4f, p.trigger[1] = 0.05f;
    p.Go(0.1f);
    const bool seat = p.out.zoom == 0.4f && p.out.fire == 0.05f;
    p.trigger[0] = 0.0f;
    Check(full && seat, "G1 the triggers go through as they are, in the full view and in the seat");
    Check(none && still, "G2 nothing while the hands hold the monitor, nor after it while still pulled");
    Check(again, "G3 ... let go once, they count again");
    // The toy in the left hand: its trigger is no zoom.
    p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.5f);
    p.Go(0.7f);
    p.gripTo[0] = 1.0f;
    p.Go(0.2f);
    p.trigger[0] = p.trigger[1] = 1.0f;
    p.Go(0.2f);
    Check(p.out.frame.hand[0].hold == Hold::kToy && p.out.zoom == 0.0f && p.out.fire == 1.0f, "G4 the toy in the left hand: no zoom, the right hand still fires");
    Kept(p, "G5 every frame of it");
}

// ------------------------------------------------------------------ H, the toy ------------------------------------------------------------------

// The toy's own places, where there is no file with its mesh: of its foot, tail, crown and nose.
std::vector<V3> g_toy;
constexpr V3 kToyInside = {0.0f, 0.032f, 0.0f};
void MakeToy() {
    for (int i = 0; i < 24; ++i)
        g_toy.push_back({0.0466f * std::cos(i * 15 * kDeg), 0.0f, 0.0466f * std::sin(i * 15 * kDeg)});
    for (const V3& v : {V3{0, 0.077f, 0.071f}, V3{0.0113f, 0.106f, -0.0385f}, V3{-0.0113f, 0.106f, -0.0385f}, V3{0, 0.0908f, -0.0706f}})
        g_toy.push_back(v);
}
// The toy's own body as a field of distances (metres to its surface, less than 0 inside), from its mesh.
struct ToyBody {
    static constexpr float kStep = 0.003f;
    V3 least;
    int nx = 0, ny = 0, nz = 0;
    std::vector<float> away;
    std::vector<V3> face;   // three corners each
    V3 Place(int x, int y, int z) const { return least + V3{x * kStep, y * kStep, z * kStep}; }
    float Node(int x, int y, int z) const { return away[size_t(z) * nx * ny + y * nx + x]; }
    float At(const V3& own) const {
        const float x = (own.x - least.x) / kStep, y = (own.y - least.y) / kStep, z = (own.z - least.z) / kStep;
        if (!(x >= 0 && y >= 0 && z >= 0 && x < nx - 1 && y < ny - 1 && z < nz - 1))
            return 1.0f;
        const int i = int(x), j = int(y), k = int(z);
        const float u = x - i, v = y - j, w = z - k;
        const auto row = [&](int b, int c) { return Node(i, j + b, k + c) * (1 - u) + Node(i + 1, j + b, k + c) * u; };
        return (row(0, 0) * (1 - v) + row(1, 0) * v) * (1 - w) + (row(0, 1) * (1 - v) + row(1, 1) * v) * w;
    }
    void Make(const std::vector<V3>& faces) {
        face = faces;
        std::vector<float> corner;
        std::vector<uint32_t> index;
        V3 most{-9, -9, -9};
        least = {9, 9, 9};
        for (const V3& a : face) {
            index.push_back(uint32_t(index.size())), corner.insert(corner.end(), {a.x, a.y, a.z});
            least = {std::min(least.x, a.x), std::min(least.y, a.y), std::min(least.z, a.z)}, most = {std::max(most.x, a.x), std::max(most.y, a.y), std::max(most.z, a.z)};
        }
        Space own;
        own.Make(corner.data(), uint32_t(face.size()), index.data(), uint32_t(index.size()));
        least = least - V3{0.007f, 0.007f, 0.007f};
        nx = int((most.x - least.x + 0.007f) / kStep) + 2, ny = int((most.y - least.y + 0.007f) / kStep) + 2, nz = int((most.z - least.z + 0.007f) / kStep) + 2;
        away.resize(size_t(nx) * ny * nz);
        cabinspace::Hit hit;
        for (int z = 0; z < nz; ++z)
            for (int y = 0; y < ny; ++y)
                for (int x = 0; x < nx; ++x)
                    away[size_t(z) * nx * ny + y * nx + x] = own.Near(Place(x, y, z), 0.2f, hit) ? hit.away : 0.2f;
        // Inside or out: places with nothing of its surface between them are on the same side, so one of each lot is asked how often the faces go round it.
        std::vector<char> seen(away.size(), 0);
        std::vector<int> lot;
        for (size_t first = 0; first < away.size(); ++first) {
            if (seen[first])
                continue;
            lot.assign(1, int(first)), seen[first] = 1;
            for (size_t i = 0; i < lot.size(); ++i) {
                const int at = lot[i], x = at % nx, y = at / nx % ny, z = at / (nx * ny);
                for (const auto& d : {std::array<int, 3>{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}) {
                    const int u = x + d[0], v = y + d[1], w = z + d[2];
                    if (u < 0 || v < 0 || w < 0 || u >= nx || v >= ny || w >= nz)
                        continue;
                    const size_t to = size_t(w) * nx * ny + v * nx + u;
                    if (seen[to] || (away[at] < kStep && away[to] < kStep && own.Ray(Place(x, y, z), {float(d[0]), float(d[1]), float(d[2])}, kStep, hit)))
                        continue;
                    seen[to] = 1, lot.push_back(int(to));
                }
            }
            int deepest = lot[0];
            for (int at : lot)
                if (away[at] > away[deepest])
                    deepest = at;
            const V3 p = Place(deepest % nx, deepest / nx % ny, deepest / (nx * ny));
            float round = 0.0f;
            for (size_t t = 0; t + 2 < face.size(); t += 3) {
                const V3 a = face[t] - p, b = face[t + 1] - p, c = face[t + 2] - p;
                const float la = Len(a), lb = Len(b), lc = Len(c);
                round += 2.0f * std::atan2(Dot(a, Cross(b, c)), la * lb * lc + Dot(a, b) * lc + Dot(b, c) * la + Dot(c, a) * lb);
            }
            if (std::fabs(round) > 2.0f * 3.14159265f)
                for (int at : lot)
                    away[at] = -away[at];
        }
    }
};
// The steel's own faces about the toy, looked at every 2 mm (their edges every one): how deep they stand in its body, how near the next one is, and what holds
// it: something that pushes up, or pushes from two sides (stuck in a gap).
struct Stands {
    float in = 0.0f, gap = 1.0f;
    bool held = false;
};
Stands HowItStands(const ToyBody& toy, const Pose& at, const std::vector<V3>& steel) {
    Stands l;
    const V3 middle = at.p + Rot(at.q, {0.0f, 0.045f, 0.0f});
    const float reach = 0.100f, grid = 0.002f;
    const Q4 back = Inv(at.q);
    std::vector<V3> pushes;
    const auto look = [&](const V3& p) {
        const V3 own = Rot(back, p - at.p);
        const float d = toy.At(own);
        l.in = std::max(l.in, -d), l.gap = std::min(l.gap, std::max(d, 0.0f));
        if (d > 0.0007f || l.held)
            return;
        const float e = 0.003f;
        const V3 in{toy.At(own - V3{e, 0, 0}) - toy.At(own + V3{e, 0, 0}), toy.At(own - V3{0, e, 0}) - toy.At(own + V3{0, e, 0}), toy.At(own - V3{0, 0, e}) - toy.At(own + V3{0, 0, e})};
        if (Len(in) < 1e-4f)
            return;
        const V3 push = Rot(at.q, in * (1.0f / Len(in)));
        l.held = push.y > 0.25f;
        for (const V3& other : pushes)
            l.held |= Dot(other, push) < -0.3f;
        if (pushes.size() < 200)
            pushes.push_back(push);
    };
    for (size_t t = 0; t + 2 < steel.size(); t += 3) {
        const V3 &a = steel[t], &b = steel[t + 1], &c = steel[t + 2];
        if (std::min({a.x, b.x, c.x}) > middle.x + reach || std::max({a.x, b.x, c.x}) < middle.x - reach || std::min({a.y, b.y, c.y}) > middle.y + reach ||
            std::max({a.y, b.y, c.y}) < middle.y - reach || std::min({a.z, b.z, c.z}) > middle.z + reach || std::max({a.z, b.z, c.z}) < middle.z - reach)
            continue;
        const V3 e = b - a, f = c - a, n = Cross(e, f);
        const float nn = Dot(n, n);
        if (nn < 1e-16f)
            continue;
        const float off = Dot(middle - a, n) / nn, d2 = off * off * nn;
        if (d2 > reach * reach)
            continue;
        const V3 foot = middle - n * off, u = e * (1.0f / Len(e)), v = Cross(n * (1.0f / std::sqrt(nn)), u);
        const int most = int(std::sqrt(reach * reach - d2) / grid);
        const float ee = Dot(e, e), ef = Dot(e, f), ff = Dot(f, f), whole = 1.0f / (ee * ff - ef * ef);
        for (int i = -most; i <= most; ++i)
            for (int k = -most; k <= most; ++k) {
                const V3 p = foot + u * (i * grid) + v * (k * grid), o = p - a;
                const float oe = Dot(o, e), of = Dot(o, f), s = (ff * oe - ef * of) * whole, r = (ee * of - ef * oe) * whole;
                if (s >= 0 && r >= 0 && s + r <= 1)
                    look(p);
            }
        for (const auto& edge : {std::pair<V3, V3>{a, b}, {b, c}, {c, a}}) {
            const V3 way = edge.second - edge.first;
            const float len = Len(way);
            for (float s = 0.0f; s <= len; s += 0.001f)
                if (const V3 p = edge.first + way * (s / len); Len(p - middle) < reach)
                    look(p);
        }
    }
    return l;
}
std::vector<V3> Faces(const cabinfile::View& view, const cabinfile::Mesh& m) {
    std::vector<V3> out;
    for (uint32_t i = 0; i < m.indexCount; ++i) {
        const float* a = view.vertices(m)[view.indices(m)[i]].at;
        out.push_back({a[0], a[1], a[2]});
    }
    return out;
}

// Without its mesh: how deep it is in the steel at the most, and how near the steel under it is: every place of it looked for from its middle.
struct Lies {
    float in = 0.0f, over = 1.0f;
};
Lies HowItLies(const Pose& toy, const Space& space) {
    Lies l;
    const V3 middle = toy.p + Rot(toy.q, kToyInside);
    cabinspace::Hit hit;
    for (const V3& own : g_toy) {
        const V3 at = toy.p + Rot(toy.q, own), way = at - middle;
        const float far_ = Len(way);
        if (far_ > 1e-4f && space.Ray(middle, way * (1.0f / far_), far_, hit))
            l.in = std::max(l.in, -Dot(at - hit.at, hit.normal));
        // (from a little above the place, straight down)
        if (space.Ray(at + V3{0, 0.002f, 0}, {0, -1, 0}, 0.30f, hit))
            l.over = std::min(l.over, std::max(hit.away - 0.002f, 0.0f));
    }
    return l;
}

void ToyInHand() {
    int bad = 0;
    std::string broken, what;
    float slip = 0.0f, leap = 0.0f;
    const auto want = [&](bool good, const char* w) { if (!good) { ++bad; if (what.empty()) what = w; } };
    for (float rate : kRates) {
        Play p({}, rate, &g_room.space, 0.0f);
        p.SitBack();
        want(p.out.frame.toyShown && Len(p.out.frame.toy.p - place::kToyHome.p) == 0.0f, "not on its plate at first");
        // A grip closed out of reach takes nothing.
        p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.0f, 0.10f, 0.20f})}, 0.6f);
        p.Go(0.8f);
        p.gripTo[0] = 1.0f, p.Go(0.7f), p.gripTo[0] = 0.0f, p.Go(0.2f);
        want(p.out.frame.hand[0].hold == Hold::kOpen, "taken from too far");
        const int buzzes = p.buzzes[0];
        p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f);
        p.Go(0.6f);
        V3 toy = p.out.frame.toy.p;
        const auto watch = [&] {
            leap = std::max(leap, Len(p.out.frame.toy.p - toy) - 1.6f / rate * 1.6f);  // (into the hand: 9 cm in 0.12 s at the most, 1.2 m/s in the middle, and the hand's own way)
            toy = p.out.frame.toy.p;
        };
        p.gripTo[0] = 1.0f;
        p.Go(0.3f, watch);
        want(p.out.frame.hand[0].hold == Hold::kToy && p.buzzes[0] == buzzes + 1 && p.Said("the toy in the left hand"), "not taken");
        const Pose in = Pose{Inv(p.out.frame.hand[0].palm.q), Rot(Inv(p.out.frame.hand[0].palm.q), p.out.frame.hand[0].palm.p * -1.0f)} * p.out.frame.toy;
        p.Hand(0, {Looks(40, 20, 30), p.InRoom(V3{0.75f, 2.0f, 0.35f})}, 0.6f);
        p.Go(0.8f, [&] {
            watch();
            const Pose now = Pose{Inv(p.out.frame.hand[0].palm.q), Rot(Inv(p.out.frame.hand[0].palm.q), p.out.frame.hand[0].palm.p * -1.0f)} * p.out.frame.toy;
            slip = std::max(slip, Len(now.p - in.p));
        });
        // Over into the right hand, the left one still closed.
        p.Hand(1, {{}, p.out.frame.toy.p + V3{0.04f, 0.05f, 0.0f} - p.out.cabinFromRoom.p}, 0.6f);
        p.Go(0.8f, watch);
        want(p.out.frame.hand[1].hold == Hold::kOpen, "the other hand not free beside it");
        p.gripTo[1] = 1.0f;
        p.Go(0.3f, watch);
        want(p.out.frame.hand[1].hold == Hold::kToy && p.out.frame.hand[0].hold == Hold::kOpen && p.Said("over into the right hand"), "not handed over");
        p.gripTo[0] = 0.0f;
        p.Go(0.2f, watch);
        want(p.out.frame.hand[1].hold == Hold::kToy, "lost as the first hand opened");
        // Set down gently on the shelf at his right: it stands there.
        const V3 shelf{1.25f, 1.82f, 0.42f};
        p.Hand(1, {{}, p.InRoom(shelf + V3{0, 0.10f, 0})}, 0.7f), p.Go(0.8f, watch);
        for (int i = 0; i < 3; ++i) {
            const V3 off = shelf - p.out.frame.toy.p;
            p.Hand(1, p.hand[1].to.p * 0.0f + off, 0.3f), p.Go(0.4f, watch);
        }
        p.gripTo[1] = 0.0f;
        p.Go(0.6f, watch);
        const Pose stands = p.out.frame.toy;
        const Lies l = HowItLies(stands, *p.in.space);
        want(Len(stands.p - shelf) < 0.02f && l.in < 0.002f && l.over < 0.002f, "not standing where it was put");
        p.Hand(1, p.Lap(1), 0.5f);
        p.Go(4.0f);
        want(Len(p.out.frame.toy.p - stands.p) == 0.0f && p.out.frame.toyShown && p.Said("the toy lies still"), "it didn't stay there");
        if (broken.empty())
            broken = p.broken;
    }
    Check(!bad, "H1 the toy: on its plate, taken, handed over, set down on the shelf, and it stays", "%d wrong%s%s", bad, what.empty() ? "" : ": ", what.c_str());
    Check(slip < 0.0005f && leap < 0.003f, "H2 ... it goes with the hand and never leaps", "%.2f mm in the hand", 1000 * slip);
    Check(broken.empty(), "H3 every frame of it", "%s", broken.c_str());

    Play p({}, 72.0f, nullptr);
    p.SitBack();
    p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.5f), p.Go(0.7f);
    p.gripTo[0] = 1.0f, p.Go(0.3f);
    const bool taken = p.out.frame.hand[0].hold == Hold::kToy;
    p.Hand(0, V3{0.1f, 0.1f, 0.1f}, 0.3f), p.Go(0.4f);
    p.gripTo[0] = 0.0f, p.Go(0.2f);
    Check(taken && Len(p.out.frame.toy.p - place::kToyHome.p) == 0.0f && p.out.frame.toyShown, "H4 no steel known: let go, it is on its plate");
}

// Thrown about and dropped: each time it comes to lie on something, out of the steel. In his reach it stays there; else it is back on its plate, and nobody
// sees it fly there. body, steel: its own mesh and the tank's, for a closer look at how it stands.
void ToyThrown(const Space& space, const char* where, int throws, const ToyBody* body = nullptr, const std::vector<V3>* steel = nullptr) {
    int lay = 0, in = 0, air = 0, odd = 0, stayed = 0, back = 0, wrong = 0, flew = 0, stuck = 0;
    float deepest = 0.0f, highest = 0.0f, longest = 0.0f;
    std::string broken;
    Chance c;
    for (int k = 0; k < throws; ++k) {
        Play p({}, kRates[k % 5], &space);
        p.SitBack();
        p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f), p.Go(0.5f);
        p.gripTo[0] = 1.0f, p.Go(0.3f);
        if (p.out.frame.hand[0].hold != Hold::kToy) {
            ++stuck;
            continue;
        }
        // Every other one only dropped, low over the console or the monitors.
        const bool drop = k & 1;
        const V3 from = !drop ? V3{c.In(0.45f, 1.05f), c.In(1.75f, 2.35f), c.In(0.18f, 0.55f)}
                        : k & 2 ? V3{c.In(0.50f, 1.10f), c.In(1.64f, 1.78f), c.In(0.12f, 0.30f)} : V3{c.In(0.62f, 1.00f), c.In(2.40f, 2.50f), c.In(-0.02f, 0.10f)};
        p.Hand(0, {Looks(c.In(-90, 90), c.In(-90, 90), c.In(-180, 180)), p.InRoom(from)}, 0.4f), p.Go(0.5f);
        const float hard = drop ? 0.0f : c.In(0.0f, 0.45f);
        p.Hand(0, {Looks(c.In(-90, 90), c.In(-90, 90), c.In(-90, 90)), p.InRoom(from + V3{c.In(-1, 1), c.In(-0.5f, 1), c.In(-1, 1)} * hard)}, 0.25f);
        p.Go(0.10f);
        p.gripTo[0] = 0.0f;
        p.Go(0.10f);
        p.Hand(0, p.Lap(0), 0.4f);
        if (k & 4)
            p.Head({}, Looks(c.In(-60, 60), c.In(-60, 20)), 0.5f);
        Pose was = p.out.frame.toy, at;
        bool shown = true, lies = false, home = false, moved = false, hidden = false;
        float t = 0.0f, homeAt = 0.0f, layAt = 0.0f;
        p.Go(14.0f, [&] {
            const Pose now = p.out.frame.toy;
            t += 1.0f / p.fps;
            if (p.out.frame.toyShown && shown && Len(now.p - was.p) + 0.1f * std::min(AngleOf(now.q, was.q), 0.5f) > 9.0f / p.fps + 0.03f)
                ++flew;
            if (!home && Len(now.p - place::kToyHome.p) == 0.0f && AngleOf(now.q, place::kToyHome.q) < 1e-3f)
                home = true, homeAt = t;
            if (!lies && p.s.toy.is == cabinrules::Toy::Is::kLying)
                lies = true, layAt = t, at = now, hidden = p.s.toy.hidden;
            moved |= lies && !home && p.out.frame.toyShown && Len(now.p - at.p) + AngleOf(now.q, at.q) > 1e-4f;
            shown = p.out.frame.toyShown, was = now;
        });
        if (broken.empty() && !p.broken.empty())
            broken = p.broken;
        if (!lies) {  // (fallen where he can't reach it, and fetched before it was still)
            back += home, wrong += !home;
            continue;
        }
        ++lay, longest = std::max(longest, layAt);
        float deep, gap;
        bool held = true;
        if (body) {
            const Stands s = HowItStands(*body, at, *steel);
            deep = s.in, gap = s.gap, held = s.held;
        } else {
            const Lies l = HowItLies(at, space);
            deep = l.in, gap = l.over;
        }
        in += deep > 0.0055f, air += gap > 0.003f, odd += !held;  // (odd: hooked over an edge between its foot and its belly, or stuck by its rubbing alone)
        if (deep > 0.0055f || gap > 0.003f)
            printf("     throw %d: %.1f mm in, %.1f mm from the next steel, at %.3f %.3f %.3f\n", k, 1000 * deep, 1000 * gap, at.p.x, at.p.y, at.p.z);
        deepest = std::max(deepest, deep), highest = std::max(highest, gap);
        // In reach: 75 cm from the seat's eyes, not on the floor, and to be seen from there.
        const V3 middle = at.p + Rot(at.q, kToyInside);
        const bool reach = middle.y > 1.35f && Len(middle - place::kSeatEye) < 0.75f && !hidden;
        stayed += reach && !home, back += home;
        wrong += moved || (reach ? home && layAt + 2.4f < homeAt : !home || homeAt < 2.4f);
    }
    const std::string name = std::string("H5 thrown about ") + where;
    Check(!in && !air && odd * 30 <= throws && !wrong && !flew && !stuck && stayed > throws / 12 && back > throws / 12, name.c_str(),
          "%d throws: %d lay still (%d in the steel, %d in the air, %d hooked or stuck), %d stayed, %d back on the plate, %d not as they should, %d flew, %d not taken; %.1f mm in, %.1f mm off, "
          "still after %.1f s at the latest",
          throws, lay, in, air, odd, stayed, back, wrong, flew, stuck, 1000 * deepest, 1000 * highest, longest);
    Check(broken.empty(), (name + ", every frame of it").c_str(), "%s", broken.c_str());
}

void ToyLost() {
    // Dropped to the floor: gone from there after 2.5 s while he looks elsewhere, on its plate again without having flown there. He stares at the plate: a little later.
    std::string what;
    float early = 99.0f, late = 0.0f;
    bool good = true;
    for (int stare = 0; stare < 2; ++stare) {
        Play p;
        p.SitBack();
        p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.5f), p.Go(0.7f);
        p.gripTo[0] = 1.0f, p.Go(0.3f);
        p.Hand(0, {{}, p.InRoom(V3{0.55f, 2.0f, 0.50f})}, 0.5f), p.Go(0.6f);
        if (stare)
            p.Head({}, Looks(30, -5), 0.4f);
        p.gripTo[0] = 0.0f;
        float t = 0.0f, home = -1.0f;
        bool gone = false;
        p.Go(14.0f, [&] {
            t += 1.0f / p.fps;
            gone |= !p.out.frame.toyShown;
            if (home < 0.0f && t > 0.5f && Len(p.out.frame.toy.p - place::kToyHome.p) == 0.0f)
                home = t;
        });
        good &= home > 0.0f && gone && p.out.frame.toyShown && p.Said("back on its plate") && p.broken.empty();
        (stare ? late : early) = home;
    }
    Check(good && early > 2.5f && early < 4.0f && late > early && late < 12.0f, "H6 out of reach: back on its plate", "%.1f s, staring at the plate %.1f s", early, late);
}

void ToyOrHandle() {
    // The toy stands beside the left handle. Both hands to the handles: the monitor, whichever grip closes first; the left alone at the toy: the toy.
    int bad = 0;
    std::string broken;
    Chance c;
    for (int k = 0; k < 60; ++k) {
        Play p({}, kRates[k % 5], &g_room.space, 0.001f);
        p.chance.x += k * 101;
        p.SitBack();
        for (int side = 0; side < 2; ++side) {
            Pose to = p.AtHandle(side);
            to.p = to.p + V3{c.In(-0.05f, 0.05f), c.In(-0.10f, 0.08f), c.In(-0.02f, 0.05f)};
            p.Hand(side, to, 0.5f);
        }
        p.Go(0.55f);
        const int first = k & 1;
        p.gripTo[first] = 1.0f, p.Go(c.In(0.0f, 0.3f)), p.gripTo[1 - first] = 1.0f, p.Go(0.3f);
        bad += p.out.frame.hand[0].hold != Hold::kMonitor || p.out.frame.hand[1].hold != Hold::kMonitor;
        bad += Len(p.out.frame.toy.p - place::kToyHome.p) > 0.0f;
        if (broken.empty())
            broken = p.broken;
        Play q({}, kRates[k % 5], &g_room.space, 0.001f);
        q.SitBack();
        if (k % 3 == 0)  // (the other hand open somewhere about its handle)
            q.Hand(1, {{}, q.InRoom(place::kHandle[1].middle + V3{c.In(-0.05f, 0.15f), c.In(-0.20f, 0.05f), c.In(0.02f, 0.10f)})}, 0.5f);
        q.Hand(0, {{}, q.InRoom(place::kToyHome.p + V3{c.In(-0.04f, 0.04f), c.In(0.03f, 0.10f), c.In(0.03f, 0.07f)})}, 0.5f);
        q.Go(0.6f), q.gripTo[0] = 1.0f, q.Go(0.3f);
        bad += q.out.frame.hand[0].hold != Hold::kToy;
    }
    Check(!bad && broken.empty(), "H7 the toy or the handle beside it: what he means", "%d of 120 wrong%s%s", bad, broken.empty() ? "" : "; ", broken.c_str());
}

// ------------------------------------------------------------------ I, the head and the steel ------------------------------------------------------------------

void HeadAndSteel() {
    std::string broken;
    float back = 0.0f, rate_ = 0.0f, glass = 1.0f;
    for (float rate : kRates) {
        Play p({}, rate, &g_room.space, 0.001f);
        p.SitBack();
        const V3 cabin = p.out.cabinFromRoom.p;
        // Into the shelf's side, the panel beside the monitor, the walls (Judge: never nearer than 10 cm), and back into the seat.
        for (const V3& to : {V3{0.45f, -0.30f, -0.15f}, V3{-0.20f, 0.10f, -0.62f}, V3{0.10f, -0.25f, -0.60f}, V3{-0.80f, 0.0f, 0.1f}, V3{0.75f, 0.1f, 0.1f}, V3{0.0f, 0.0f, 0.60f}}) {
            p.Head(to, Looks(to.x * -60, 0), 0.7f);
            p.Go(1.0f);
            p.Head({}, {}, 0.7f);
            p.Go(0.75f);
            V3 last = p.out.cabinFromRoom.p;
            p.tremble = p.tilt = 0.0f;
            p.Go(4.0f, [&] { rate_ = std::max(rate_, Len(p.out.cabinFromRoom.p - last) * rate), last = p.out.cabinFromRoom.p; });
            p.tremble = 0.001f, p.tilt = 0.5f * kDeg;
            back = std::max(back, Len(last - cabin));
        }
        // Leant to the glass until his eyes are right at it: no obstacle, the window.
        p.Head({0.0f, -0.017f, -0.45f}, {}, 0.8f);
        p.Go(1.2f);
        glass = std::min(glass, p.Eye());
        if (p.out.frame.flat > 0.02f || p.out.follow < 0.99f)
            glass = 9.0f;
        if (broken.empty())
            broken = p.broken;
    }
    Check(broken.empty(), "I1 the head never nearer than 10 cm to the steel, the cabin gives way", "%s", broken.c_str());
    Check(back < 1e-3f && rate_ < 0.35f, "I2 ... and comes back softly", "%.2f mm left after 4 s, %.0f mm a second at the most", 1000 * back, 1000 * rate_);
    Check(glass > 0.045f && glass < 0.060f, "I3 leant to the glass by himself: it is no obstacle, and the picture opens", "%.1f cm before it", 100 * glass);
}

// Leant 60 cm every way, whatever is there: the eyes stay in the room, off the steel, as still as he is while he stays there; and nothing jumps as he comes back.
void LeansFar(const Space& space, const char* where) {
    struct Lean {
        const char* name;
        V3 by;
    };
    const Lean leans[] = {{"right", {0.6f, 0, 0}}, {"up", {0, 0.6f, 0}}, {"ahead", {0, 0, -0.6f}}, {"back", {0, 0, 0.6f}}, {"left", {-0.6f, 0, 0}}, {"down", {0, -0.6f, 0}},
                          {"right and up", {0.42f, 0.42f, 0}}, {"right and ahead", {0.42f, 0, -0.42f}}, {"right, up and back", {0.35f, 0.35f, 0.35f}}};
    float shakes = 0.0f, steps = 0.0f, left = 0.0f, given = 0.0f, nearest = 1.0f;
    int through = 0;
    std::string broken, what;
    for (float rate : kRates)
        for (const Lean& lean : leans)
            for (float seconds : {0.35f, 1.2f}) {
                Play p({}, rate, &space);
                p.SitBack();
                V3 eye = p.out.frame.head.p, head = p.in.head.p;
                const auto watch = [&](bool holds) {
                    const V3 now = p.out.frame.head.p;
                    cabinspace::Hit hit;
                    if (const float l = Len(now - eye); l > 1e-6f && space.Ray(eye, (now - eye) * (1.0f / l), l, hit))
                        ++through;
                    if (space.Near(now, 0.2f, hit))
                        nearest = std::min(nearest, hit.away);
                    // What the eyes do more than the head did.
                    const float more = Len(now - eye) - Len(p.in.head.p - head);
                    (holds ? shakes : steps) = std::max(holds ? shakes : steps, more * (holds ? 1.0f : rate));
                    eye = now, head = p.in.head.p;
                };
                p.Head(lean.by, Looks(lean.by.x * -40, 0), seconds);
                p.Go(seconds + 0.3f, [&] { watch(false); });
                given = std::max(given, Len(p.s.give));
                p.tremble = 0.010f, p.tilt = 0.0f;   // (the head's own share of it is a tenth: 1 mm)
                p.hand[0].t = p.hand[1].t = 9.0f;
                p.Go(1.5f, [&] { watch(true); });
                p.tremble = 0.0f;
                p.Head({}, {}, seconds);
                p.Go(seconds, [&] { watch(false); });
                p.Go(4.0f, [&] { watch(false); });
                left = std::max(left, Len(p.out.frame.head.p - place::kSeatEye));
                if (broken.empty() && !p.broken.empty())
                    broken = p.broken, what = lean.name;
            }
    // ... and from there both hands to the handles, and pulled in, the head coming back with them or staying where it is: into the full view without a jump
    // (Judge), and out again into the seat.
    int lost = 0, pulls = 0;
    float slowest = 0.0f;
    std::string jumped;
    for (float rate : kRates)
        for (const Lean& lean : leans)
            for (bool comes : {true, false})
                for (float seconds : {0.3f, 0.8f}) {
                    Play p({}, rate, &space, 0.001f);
                    p.SitBack();
                    p.Head(lean.by, Looks(lean.by.x * -40, 0), 0.6f);
                    p.Go(0.8f);
                    for (int side = 0; side < 2; ++side)
                        p.Hand(side, p.AtHandle(side), 0.3f);
                    p.Go(0.35f);
                    p.Grips(1.0f);
                    p.Go(0.12f);
                    const V3 from = p.head.At().p;
                    if (comes)
                        p.Head({}, {}, seconds);
                    // (Beside the face; with his face at the glass already they are there, and it is a tug.)
                    const V3 by{0.0f, 0.0f, std::max(p.body.face.z + (comes ? 0.0f : from.z) - p.hand[0].At().p.z, 0.06f)};
                    p.Both(by, std::max(seconds, 1.875f * by.z / 4.0f));  // (no hand is faster than 4 m/s)
                    float took = 0.0f;
                    p.Go(seconds + 2.0f, [&] { took += p.out.show != Show::kFull ? 1.0f / rate : 0.0f; });
                    slowest = std::max(slowest, took - p.hand[0].lasts);
                    const bool in = p.out.show == Show::kFull;
                    p.Grips(0.0f);
                    p.Head({}, {}, 0.3f), p.Go(0.5f);
                    ++pulls;
                    if (!in || !p.SitBack() || Len(p.out.frame.head.p - place::kSeatEye) > 0.002f || !p.broken.empty()) {
                        ++lost;
                        if (jumped.empty())
                            jumped = std::string(lean.name) + (comes ? ", the head coming along" : ", the head staying") + " at " + std::to_string(int(rate)) + ": " +
                                     (p.broken.empty() ? in ? "not in the seat again" : "not in the full view" : p.broken);
                    }
                }
    Check(!lost, (std::string("I5 leant 60 cm every way ") + where + ", then pulled in at once: the full view without a jump, and out again").c_str(),
          "%d of %d failed%s%s; in %.2f s after the hands at the latest", lost, pulls, jumped.empty() ? "" : ": ", jumped.c_str(), slowest);
    const std::string name = std::string("I4 leant 60 cm every way ") + where;
    Check(!through && broken.empty(), (name + ": the eyes stay in the room and off the steel").c_str(), "%d times through a face, %.1f cm from the next at the least, the cabin gave way up to %.0f cm%s%s%s",
          through, 100 * nearest, 100 * given, broken.empty() ? "" : "; ", what.c_str(), broken.empty() ? "" : (": " + broken).c_str());
    Check(shakes < 0.0015f && steps < 0.50f && left < 0.001f, (name + ": held there they are as still as he is, and nothing jumps on the way back").c_str(),
          "%.2f mm a picture more than his head, %.0f mm a second on the way, %.2f mm from the seat's place 4 s after", 1000 * shakes, 1000 * steps, 1000 * left);
}

// ------------------------------------------------------------------ J, gone and back ------------------------------------------------------------------

void GoneAndBack() {
    int bad = 0;
    std::string broken, what;
    const auto want = [&](bool good, const char* w) { if (!good) { ++bad; if (what.empty()) what = w; } };
    for (float rate : kRates)
        for (int kind = 0; kind < 2; ++kind) {
            Play p({}, rate, &g_room.space, 0.0f);
            p.SitBack();
            const V3 cabin = p.out.cabinFromRoom.p;
            // Something in each hand, a trigger pulled; then a pause (or nothing to draw).
            p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f), p.Hand(1, p.AtHandle(1), 0.4f), p.Go(0.5f);
            p.Grips(1.0f), p.trigger[1] = 1.0f, p.Go(0.3f);
            bool& gone = kind ? p.in.ready : p.in.driving;
            gone = false;
            p.Frame();
            want(p.out.show == Show::kFull && !p.out.ownsGrips == !p.out.ownsGrips && !p.out.frame.hand[0].shown && !p.out.frame.toyShown && p.out.follow == 1.0f, "not the full view at once");
            p.Go(2.0f);
            want(p.out.show == Show::kFull && p.out.frame.stick[0][0] == 0.0f, "not the full view all the while");
            gone = true;
            p.leaps = true;
            p.Frame();
            want(p.out.show == Show::kSeat && p.out.frame.dim > 0.9f && Len(p.out.cabinFromRoom.p - cabin) < 1e-5f, "not back where he was");
            const auto holds = [&] {
                bool any = Len(p.out.frame.toy.p - place::kToyHome.p) > 0.0f;
                for (const cabin::Hand& h : p.out.frame.hand)
                    any |= h.hold == Hold::kToy || h.hold == Hold::kMonitor;
                return any;
            };
            want(!holds(), "something still held after it");
            p.Go(0.5f);
            want(p.out.frame.dim == 0.0f && p.out.fire == 0.0f && !holds(), "a trigger or a grip held through it counts");
            p.Grips(0.0f), p.trigger[1] = 0.0f, p.Go(0.2f), p.trigger[1] = 1.0f, p.Go(0.1f);
            want(p.out.fire == 1.0f, "let go and pulled again, it doesn't fire");
            p.trigger[1] = 0.0f;
            // Fresh: the full view, whatever was.
            cabinrules::Fresh(p.s);
            p.leaps = true;
            p.Frame();
            p.leaps = true;
            p.Go(0.3f);
            want(p.out.show == Show::kFull && !p.out.ownsGrips, "after Fresh not the full view");
            p.Hand(0, p.Lap(0), 0.3f), p.Hand(1, p.Lap(1), 0.3f), p.Go(0.5f);
            want(p.SitBack(), "not out again after Fresh");
            // A pause in the full view, one on the way.
            Play q({}, rate);
            q.Go(0.3f), q.in.driving = false, q.Go(0.5f), q.in.driving = true, q.Go(0.3f);
            want(q.out.show == Show::kFull, "a pause in the full view put him into the seat");
            for (float way : {-0.05f, -0.30f}) {
                Play r({}, rate);
                r.Go(0.3f), r.TakeAtFace(), r.Both({0, 0, way}, 0.8f), r.Go(0.9f);
                r.in.driving = false, r.Frame(), r.Go(0.5f);
                want(r.out.show == Show::kFull, "a pause on the way isn't the full view");
                r.in.driving = true, r.leaps = true, r.Frame(), r.Go(0.5f);
                want(r.out.show == (way < -0.2f ? Show::kSeat : Show::kFull), "after a pause on the way not at the end he was near");
                want(r.broken.empty(), r.broken.c_str());
            }
            if (broken.empty())
                broken = p.broken;
        }
    Check(!bad, "J1 a pause, a scene, no cabin: the full view at once; back where he was, or fresh", "%d wrong%s%s", bad, what.empty() ? "" : ": ", what.c_str());
    Check(broken.empty(), "J2 every frame of it", "%s", broken.c_str());
}

// The room turned and moved so that the head is at its origin looking ahead: every place in it goes over.
void recentre(Play& p) {
    const Pose h = p.head.At();
    const float yaw = std::atan2(2.0f * (h.q.w * h.q.y + h.q.x * h.q.z), 1.0f - 2.0f * (h.q.x * h.q.x + h.q.y * h.q.y));
    const Q4 turn = Axis({0, 1, 0}, -yaw);
    const auto over = [&](const Pose& a) { return Pose{Mul(turn, a.q), Rot(turn, a.p - h.p)}; };
    for (Way* w : {&p.head, &p.hand[0], &p.hand[1]})
        w->from = over(w->from), w->to = over(w->to);
    p.in.recentred = true, p.leaps = true;
}

void Recentred() {
    int bad = 0;
    std::string broken, what;
    const auto want = [&](bool good, const char* w) { if (!good) { ++bad; if (what.empty()) what = w; } };
    for (float rate : kRates) {
        Play p({}, rate);
        p.SitBack();
        p.Head({0.15f, 0.04f, -0.10f}, Looks(35, -10), 0.5f), p.Go(0.7f);
        recentre(p);
        p.Frame();
        want(Len(p.out.frame.head.p - place::kSeatEye) < 1e-4f, "not at the seat's own place");
        p.changes[0] = p.changes[1] = 0;
        p.Go(1.0f);
        want(p.changes[0] + p.changes[1] == 0 && p.out.frame.hand[0].hold == Hold::kStick, "the hands left their sticks for it");
        // On the way, held: where he is in the cabin he stays.
        Play q({}, rate);
        q.Go(0.3f), q.TakeAtFace(), q.Both({0, 0, -0.2f}, 0.5f), q.Go(0.8f);
        q.Head({0.03f, 0.02f, 0.02f}, Looks(12, 0), 0.3f), q.Go(0.5f);
        const V3 eye = q.out.frame.head.p;
        recentre(q);
        q.Frame();
        want(Len(q.out.frame.head.p - eye) < 1e-3f && q.out.show == Show::kSliding, "leapt on the way");
        q.Both({0, 0, -0.25f}, 0.5f), q.Go(0.9f), q.Grips(0), q.Go(0.5f);
        want(q.out.show == Show::kSeat && std::fabs(q.out.frame.head.p.x - place::kSeatEye.x) < 0.01f, "not into the seat after it");
        // Missed for a while: said with a frame whose head is no number.
        Play r({}, rate);
        r.SitBack();
        r.Head({0.1f, 0, 0}, {}, 0.3f), r.Go(0.5f);
        recentre(r);
        r.spoil = [](In& in) { in.head.p.x = std::numeric_limits<float>::quiet_NaN(); };
        r.Frame();
        r.spoil = nullptr, r.leaps = true;
        r.Frame();
        want(Len(r.out.frame.head.p - place::kSeatEye) < 1e-4f, "a recentring with a broken head was lost");
        // In a pause.
        Play u({}, rate);
        u.SitBack();
        u.in.driving = false, u.Go(0.3f);
        u.Head({0.4f, -0.2f, 0.3f}, Looks(90, 0), 0.3f), u.Go(0.5f);
        recentre(u);
        u.Frame();
        u.Go(0.2f);
        u.in.driving = true, u.leaps = true;
        u.Frame();
        want(u.out.show == Show::kSeat && Len(u.out.frame.head.p - place::kSeatEye) < 1e-3f, "recentred in a pause, not in the seat after it");
        for (const Play* x : {&p, &q, &r, &u})
            if (broken.empty())
                broken = x->broken;
    }
    Check(!bad, "J3 recentred: in the seat at the seat's own place, on the way where he was", "%d wrong%s%s", bad, what.empty() ? "" : ": ", what.c_str());
    Check(broken.empty(), "J4 every frame of it", "%s", broken.c_str());
}

void Glide() {
    int bad = 0;
    std::string broken;
    float out = 0.0f, in = 0.0f;
    for (float rate : kRates) {
        Play p({}, rate);
        p.Go(0.5f);
        p.in.glide = 1;
        float t = 0.0f;
        p.Go(2.5f, [&] { t += 1.0f / rate; if (p.out.show == Show::kSeat && out < t && p.Eye() < 0.5033f - 1e-4f) out = t; });
        bad += p.out.show != Show::kSeat || p.out.frame.hand[0].hold != Hold::kStick;
        p.in.glide = 0, p.Go(0.5f);
        bad += p.out.show != Show::kSeat;
        p.in.glide = 2, p.Frame(), p.in.glide = 0;
        t = 0.0f;
        p.Go(2.5f, [&] { if (p.out.show != Show::kFull) t += 1.0f / rate; });
        in = std::max(in, t);
        bad += p.out.show != Show::kFull;
        bad += !p.SitBack();
        // The toy in his hand as it leads him in: nothing in the hand in the full view, and the toy on its plate the next time.
        p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f), p.Go(0.5f), p.gripTo[0] = 1.0f, p.Go(0.3f);
        bad += p.s.toy.is != cabinrules::Toy::Is::kHeld;
        p.in.glide = 2, p.Frame(), p.in.glide = 0;
        p.Go(2.0f);
        bad += p.out.show != Show::kFull || p.out.frame.toyShown || p.out.frame.hand[0].shown || !p.out.ownsGrips;  // (the grip is still the cabin's own till it opens)
        p.gripTo[0] = 0.0f, p.Hand(0, p.Lap(0), 0.4f), p.Go(0.6f);
        bad += p.out.ownsGrips;
        bad += !p.SitBack() || p.s.toy.is != cabinrules::Toy::Is::kHome || !p.out.frame.toyShown || Len(p.out.frame.toy.p - place::kToyHome.p) > 1e-4f;
        if (broken.empty())
            broken = p.broken;
    }
    Check(!bad && in > 1.2f && in < 1.7f, "J5 In::glide: out and in by itself, the toy left behind on its plate", "%d wrong, in within %.2f s", bad, in);
    Check(broken.empty(), "J6 every frame of it", "%s", broken.c_str());
}

// Anything in any order, one thing begun before the last is over: leant about, the hands to the handles or the face and pulled or pushed any way, let go with
// one or both or not at all, the toy, a pause, a recentring, a dropout, a glide. Every frame is judged; and whatever came before, one plain pull brings him in
// and one plain push out into the seat's own place.
void Anything(const Space& space, const char* where, int plays) {
    int bad = 0, shown[3] = {}, ins = 0, outs = 0, caught = 0, toys = 0;
    const std::vector<Body> people = People();
    for (int k = 0; k < plays; ++k) {
        Chance c;
        for (int i = 0; i <= k % 97; ++i)
            c.x = c.x * 1664525u + 1013904223u + k;
        Play p(people[k % people.size()], kRates[k / 5 % 5], &space, 0.001f);
        p.chance.x += 31 * k;
        const V3 home = p.body.head;
        std::string did;
        const auto watch = [&] {
            ++shown[static_cast<int>(p.out.show)];
            ins += p.before.show != Show::kFull && p.out.show == Show::kFull, outs += p.before.show == Show::kFull && p.out.show != Show::kFull;
            const auto held = [](const Out& o) { return o.frame.hand[0].hold == Hold::kMonitor && o.frame.hand[1].hold == Hold::kMonitor; };
            caught += held(p.out) && !held(p.before), toys += p.out.frame.hand[0].hold == Hold::kToy || p.out.frame.hand[1].hold == Hold::kToy;
        };
        for (int i = 0; i < 30; ++i) {
            const float seconds = c.In(0.25f, 0.9f), kind = c.One();
            const V3 lean = p.in.recentred ? home : V3{c.In(-0.6f, 0.6f), c.In(-0.5f, 0.4f), c.In(-0.6f, 0.5f)} * (c.One() < 0.5f ? 0.3f : 1.0f);
            const auto leans = [&] { p.Head(lean, Looks(c.In(-60, 60), c.In(-30, 30)), seconds + 0.2f); };
            const auto pull = [&](float by) {
                p.Both({c.In(-0.1f, 0.1f), c.In(-0.1f, 0.1f), by}, std::max(seconds, 1.875f * std::fabs(by) / 4.0f));
                if (c.One() < 0.5f)
                    leans();
                p.Go(seconds * c.In(0.3f, 1.3f), watch);
                if (const float lets = c.One(); lets < 0.5f)
                    p.Grips(0.0f);
                else if (lets < 0.7f)
                    p.gripTo[c.Next() & 1] = 0.0f;
            };
            const int side = c.Next() & 1;
            if (kind < 0.15f) {
                did += 'l', leans();
            } else if (kind < 0.40f) {
                did += 'm', p.Grips(0.0f);
                for (int s = 0; s < 2; ++s)
                    p.Hand(s, p.AtHandle(s), 0.35f);
                p.Go(0.4f, watch), p.Grips(1.0f), p.Go(0.12f, watch);
                pull(c.In(-0.35f, 0.55f));
            } else if (kind < 0.55f) {
                did += 'f', p.Grips(0.0f), p.ToFace(0.4f), p.Go(0.45f, watch), p.Grips(1.0f), p.Go(0.12f, watch);
                pull(c.In(-0.60f, 0.05f));
            } else if (kind < 0.65f) {
                did += 'r', p.Grips(0.0f), p.Hand(0, p.Lap(0), seconds), p.Hand(1, p.Lap(1), seconds);
            } else if (kind < 0.80f) {
                did += 't', p.gripTo[side] = 0.0f, p.Hand(side, {Looks(c.In(-60, 60), c.In(-60, 60)), p.InRoom(p.out.frame.toy.p + V3{0.03f, 0.06f, 0.04f})}, 0.4f);
                p.Go(0.45f, watch), p.gripTo[side] = 1.0f, p.Go(0.12f, watch);
                p.Hand(side, V3{c.In(-0.3f, 0.5f), c.In(-0.4f, 0.3f), c.In(-0.1f, 0.4f)}, seconds), p.Go(seconds * c.In(0.3f, 1.2f), watch);
                if (c.One() < 0.6f)
                    p.gripTo[side] = 0.0f;
            } else if (kind < 0.85f) {
                did += 'p', p.in.driving = false, p.leaps = true, p.Go(c.In(0.05f, 0.6f), watch), p.in.driving = true, p.leaps = true;
            } else if (kind < 0.88f) {
                did += 'c', recentre(p);
            } else if (kind < 0.92f) {
                did += 'g', p.in.glide = 1 + side, p.Frame(), p.in.glide = 0;
            } else if (kind < 0.96f) {
                did += 'd', (side ? p.tracked : p.blind)[c.Next() & 1] ^= true;
            } else {
                did += 's', p.stick[side][0] = c.In(-1, 1), p.stick[side][1] = c.In(-1, 1), p.trigger[side] = c.One();
            }
            p.Go(seconds * c.In(0.2f, 1.4f), watch);
        }
        // At rest again: whatever that was, he sits somewhere, in the full view or in the seat.
        for (int s = 0; s < 2; ++s)
            p.tracked[s] = true, p.blind[s] = false, p.trigger[s] = p.stick[s][0] = p.stick[s][1] = 0.0f;
        p.Grips(0.0f), p.Go(2.0f, watch);
        p.Head(p.out.show == Show::kFull ? p.head.At().p : place::kSeatEye - p.s.shift, {}, 0.6f), p.Hand(0, p.Lap(0), 0.6f), p.Hand(1, p.Lap(1), 0.6f);
        p.Go(3.0f, watch);
        const char* fails = p.out.show == Show::kSliding ? "between the two ends" : nullptr;
        if (!fails && p.out.show == Show::kSeat) {
            p.body.head = p.head.At().p;
            p.ReachHandles(), p.Grips(1.0f), p.Go(0.15f, watch);
            p.Hand(0, p.Face(0), 0.7f), p.Hand(1, p.Face(1), 0.7f), p.Go(1.3f, watch);
            fails = p.out.show != Show::kFull ? "not in by a plain pull" : nullptr;
            p.Grips(0.0f), p.Go(0.2f, watch);
        }
        p.body.head = p.head.At().p;
        if (!fails && !(p.SitBack() && Len(p.out.frame.head.p - place::kSeatEye) < 0.002f && p.out.follow == 0.0f && p.out.frame.flat == 1.0f))
            fails = "not in the seat by a plain push";
        if (fails || !p.broken.empty()) {
            ++bad;
            printf("     play %d, %s at %.0f, %s: %s (frame %d)\n", k, p.body.name, p.fps, did.c_str(), p.broken.empty() ? fails : p.broken.c_str(), p.broken.empty() ? p.frames : p.brokenAt);
        }
    }
    const double all = std::max(shown[0] + shown[1] + shown[2], 1) / 100.0;
    Check(!bad && ins > plays && caught > 2 * plays && toys > 20 * plays, (std::string("L3 anything in any order ") + where + ", then one plain pull in and one plain push out").c_str(),
          "%d of %d plays failed; %d ways in, %d out, %d times both hands on the monitor; %.0f %% of the time in the full view, %.0f on the way, %.0f in the seat", bad, plays, ins, outs,
          caught, shown[0] / all, shown[1] / all, shown[2] / all);
}

// Everything that is said and felt in one round: out, the toy, in.
void SaidAndFelt() {
    Play p;
    p.Go(0.3f);
    p.SitBack();
    const int seat[2] = {p.buzzes[0], p.buzzes[1]};
    p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f), p.Go(0.5f), p.gripTo[0] = 1, p.Go(0.3f);
    const int toy[2] = {p.buzzes[0], p.buzzes[1]};
    p.Hand(0, {{}, p.InRoom({1.25f, 1.95f, 0.42f})}, 0.5f), p.Go(0.6f), p.gripTo[0] = 0, p.Go(1.5f);
    const int before[2] = {p.buzzes[0], p.buzzes[1]};
    p.ReachHandles(), p.Grips(1), p.Go(0.2f);
    const int held[2] = {p.buzzes[0], p.buzzes[1]};
    p.Both({0, 0, 0.46f}, 0.8f), p.Go(1.3f);
    const char* want[] = {"both hands on the monitor in the full view", "in the seat", "the toy in the left hand", "the toy let go", "the toy lies still", "both hands on the monitor",
                          "the full view"};
    bool said = p.lines.size() == std::size(want);
    std::string all;
    for (size_t i = 0; i < p.lines.size(); ++i) {
        all += (i ? " / " : "") + p.lines[i];
        said = said && p.lines[i].find(want[i]) != std::string::npos;
    }
    Check(said, "J7 one line for the log for each change, and no more", "%s", all.c_str());
    Check(seat[0] == 2 && seat[1] == 2 && toy[0] == 3 && toy[1] == 2 && before[0] == 3 && held[0] == 4 && held[1] == 3 && p.buzzes[0] == 5 && p.buzzes[1] == 4,
          "J8 a tap for the hands on the monitor, for each end of the way, for the toy", "%d and %d in all", p.buzzes[0], p.buzzes[1]);
    Kept(p, "J9 every frame of it");
}

// ------------------------------------------------------------------ K, rates and trouble ------------------------------------------------------------------

void SameAtEveryRate() {
    // One and the same play at five rates, and at 1080: at every moment the eyes, the picture, the camera, the right hand and a stick are where they are there,
    // give or take one picture's time. (Everything happens at sixths of a second, which are whole pictures at every rate.)
    struct Moment {
        double when;
        float v[6];
    };
    const auto play = [](float rate) {
        std::vector<Moment> all;
        Play p({}, rate);
        const auto note = [&] {
            const cabin::Frame& f = p.out.frame;
            const bool full = p.out.show == Show::kFull;
            all.push_back({p.time, {f.head.p.z, f.flat, f.over, p.out.follow, full ? 0.0f : f.hand[1].palm.p.y, f.stick[0][1]}});
        };
        const auto go = [&](int sixths) { p.Go(sixths / 6.0f, note); };
        go(2);
        p.Head({0.02f, 0, 0}, Looks(20, 0), 0.3f), p.ToFace(0.4f), go(3);
        p.Grips(1), go(1);
        p.Both({0, 0, -0.45f}, 0.6f), go(5);
        p.Grips(0), go(3);
        p.Hand(0, p.Lap(0), 0.4f), p.Hand(1, p.Lap(1), 0.4f), go(5);
        p.stick[0][1] = 1.0f, go(2), p.stick[0][1] = 0.0f, go(2);
        p.Hand(0, p.AtHandle(0), 0.5f), p.Hand(1, p.AtHandle(1), 0.5f), go(5);
        p.Grips(1), go(2);
        p.Both({0, 0, 0.25f}, 0.5f), go(4), p.Both({0, 0, 0.22f}, 0.4f), go(6);
        return all;
    };
    const std::vector<Moment> fine = play(1080.0f);
    float worst[6] = {};
    for (float rate : kRates) {
        size_t first = 0;
        for (const Moment& m : play(rate)) {
            const double window = 1.1 / rate + 0.002;
            while (first < fine.size() && fine[first].when < m.when - window)
                ++first;
            for (int k = 0; k < 6; ++k) {
                float least = 9.0f, most = -9.0f;
                for (size_t i = first; i < fine.size() && fine[i].when <= m.when + window; ++i)
                    least = std::min(least, fine[i].v[k]), most = std::max(most, fine[i].v[k]);
                worst[k] = std::max({worst[k], m.v[k] - most, least - m.v[k]});
            }
        }
    }
    Check(worst[0] < 0.004f && worst[1] < 0.02f && worst[2] < 0.03f && worst[3] < 0.02f && worst[4] < 0.012f && worst[5] < 0.01f, "K1 the same at 60, 72, 90, 120 and 144 pictures a second",
          "but for one picture's time: eyes %.1f mm, flat %.3f, over %.3f, follow %.3f, hand %.1f mm, stick %.4f rad", 1000 * worst[0], worst[1], worst[2], worst[3], 1000 * worst[4], worst[5]);
}

void Trouble() {
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    int bad = 0, plays = 0;
    std::string broken;
    const auto numbers = [](const Out& o) {
        const auto good = [](const Pose& p) { return Sound(p); };
        const cabin::Frame& f = o.frame;
        bool all = good(o.cabinFromRoom) && good(f.head) && good(f.toy) && std::isfinite(o.follow) && std::isfinite(f.flat) && std::isfinite(f.over) && std::isfinite(o.fire) && std::isfinite(o.zoom);
        for (int s = 0; s < 2; ++s)
            all = all && good(f.hand[s].palm) && std::isfinite(f.hand[s].closed) && std::isfinite(f.hand[s].grip) && std::isfinite(f.hand[s].trigger) && std::isfinite(f.stick[s][0]) &&
                  std::isfinite(f.stick[s][1]) && std::isfinite(o.drive[s]) && std::isfinite(o.turn[s]) && std::isfinite(f.pulled[s]);
        return all;
    };
    Chance c;
    // Broken numbers of every kind in the middle of everything he does.
    for (int k = 0; k < 40; ++k) {
        Play p({}, kRates[k % 5], &g_room.space, 0.001f);
        p.chance.x += k;
        p.in.motion = k & 1;
        p.spoil = [&](In& in) {
            if (c.One() > 0.12f)
                return;
            const float rubbish[] = {nan, inf, -inf, 1e30f, -1e30f};
            const float x = rubbish[c.Next() % 5];
            float* at[] = {&in.head.p.x, &in.head.p.z, &in.head.q.w, &in.hand[0].grip.p.y, &in.hand[1].grip.q.x, &in.hand[0].grip.q.w, &in.hand[1].grip.p.z,
                           &in.hand[0].squeeze, &in.hand[1].squeeze, &in.hand[1].trigger, &in.hand[0].stickX, &in.hand[1].stickY, &in.step};
            *at[c.Next() % std::size(at)] = x;
        };
        int broke = 0;
        const auto look = [&] { broke += !numbers(p.out); };
        p.Go(0.4f, look), p.ToFace(), p.Go(0.6f, look), p.Grips(1), p.Go(0.3f, look), p.Both({0, 0, -0.5f}, 0.7f), p.Go(1.0f, look), p.Grips(0), p.Go(0.6f, look);
        p.stick[0][1] = 0.7f;
        p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.5f), p.Go(0.7f, look), p.gripTo[0] = 1, p.Go(0.4f, look), p.Hand(0, V3{0.2f, 0.1f, 0.2f}, 0.2f), p.Go(0.1f, look);
        p.gripTo[0] = 0, p.Go(2.0f, look);
        p.spoil = nullptr;
        p.Go(0.6f, look);
        bad += broke > 0 || p.out.drive[1] != 0.7f;
        ++plays;
    }
    Check(!bad, "K2 numbers that are none never get through, and leave nothing behind", "%d of %d plays", bad, plays);

    // Broken head alone for a while: the last good one.
    Play h;
    h.SitBack();
    const V3 eye = h.out.frame.head.p;
    h.spoil = [&](In& in) { in.head.p.y = nan; };
    float off = 0.0f;
    h.Go(1.0f, [&] { off = std::max(off, Len(h.out.frame.head.p - eye)); });
    Check(off < 1e-4f && h.out.show == Show::kSeat, "K3 no head for a second: where it was");

    // A lost second in the middle of the slide, of a pull, of a change of hold, of the toy's fall.
    int lost = 0;
    for (float rate : kRates)
        for (int kind = 0; kind < 4; ++kind) {
            Play p({}, rate);
            p.Go(0.3f);
            p.TakeAtFace();
            p.Both({0, 0, -0.5f}, 0.6f);
            p.Go(kind == 0 ? 0.25f : 0.9f);
            if (kind) {
                p.Grips(0);
                p.Go(0.5f);
                p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f), p.Go(kind == 1 ? 0.1f : 0.6f);
                if (kind == 3)
                    p.gripTo[0] = 1, p.Go(0.3f), p.Hand(0, V3{0.1f, 0.1f, 0.2f}, 0.4f), p.Go(0.5f), p.gripTo[0] = 0, p.Go(0.15f);
            }
            const std::string before = p.broken;
            p.leaps = true;
            p.Frame(1.0f);
            const bool still = numbers(p.out);
            p.leaps = true;
            p.Frame();
            p.Grips(0);
            p.Go(3.0f);
            lost += !still || p.out.show != Show::kSeat || !p.broken.empty() || !before.empty();
            if (broken.empty())
                broken = p.broken;
        }
    Check(!lost, "K4 a lost second in the middle of anything", "%d of 20 wrong%s%s", lost, broken.empty() ? "" : ": ", broken.c_str());

    // Two frames in no time change nothing.
    Play z;
    z.Go(0.3f), z.TakeAtFace(), z.Both({0, 0, -0.3f}, 0.5f), z.Go(0.2f);
    const Out one = z.out;
    In same = z.in;
    same.step = 0.0f;
    Out two;
    cabinrules::Step(z.s, same, two);
    Check(Len(one.cabinFromRoom.p - two.cabinFromRoom.p) < 1e-6f && one.frame.flat == two.frame.flat && one.show == two.show, "K5 a frame of no length changes nothing");

    // State from rubbish.
    State s;
    std::memset(static_cast<void*>(&s), 0xAB, sizeof(s));
    cabinrules::Fresh(s);
    Play f;
    f.s = s;
    Check(f.SitBack() && f.broken.empty(), "K6 Fresh sets it whole, from rubbish too", "%s", f.broken.c_str());
}

// ------------------------------------------------------------------ L, long ------------------------------------------------------------------

void Long() {
    // Ten minutes at the sight with restless hands: in the lap, about before him, to the head, the grips closed and opened anywhere. One thing never happens:
    // both hands beside the face and both grips closed there about at once, for that is the way out.
    int out = 0;
    float most = 0.0f;
    Chance c;
    {
        Play p({}, 72.0f, &g_room.space, 0.002f);
        double next = 0.0;
        bool atFace[2] = {};
        int scratched = 0;
        p.Go(600.0f, [&] {
            out += p.out.show != Show::kFull;
            if (p.time < next)
                return;
            next = p.time + c.In(0.2f, 1.6f);
            const float what = c.One();
            const int side = c.Next() & 1;
            p.stick[side][0] = c.In(-1, 1), p.stick[side][1] = c.In(-1, 1), p.trigger[side] = c.One();
            const float seconds = c.In(0.25f, 0.7f);
            const auto grip = [&](int s, float to) { p.gripTo[s] = atFace[0] && atFace[1] ? 0.0f : to; };
            if (what < 0.40f) {
                atFace[side] = false;
                p.Hand(side, {Looks(c.In(-30, 30), c.In(-30, 30)), p.Lap(side).p + V3{c.In(-0.1f, 0.1f), c.In(-0.05f, 0.1f), c.In(-0.1f, 0.1f)}}, seconds);
                grip(side, c.One() < 0.5f ? 1.0f : 0.0f);
            } else if (what < 0.60f) {   // scratching his head, this grip closed there; the other one wherever that hand is
                if (atFace[1 - side])
                    atFace[1 - side] = false, p.Hand(1 - side, p.Lap(1 - side), 0.25f);
                atFace[side] = true, ++scratched;
                p.gripTo[side] = 0.0f;
                p.Hand(side, p.Face(side), seconds);
            } else if (what < 0.80f) {
                grip(side, 1.0f - p.gripTo[side]);
            } else if (what < 0.90f) {   // both hands at the headset, open
                p.Grips(0.0f);
                atFace[0] = atFace[1] = true;
                p.ToFace(seconds);
                next = p.time + 1.0;
            } else {
                atFace[0] = atFace[1] = false;
                p.Hand(0, p.Lap(0), seconds), p.Hand(1, p.Lap(1), seconds);
                p.Head({c.In(-0.1f, 0.1f), c.In(-0.1f, 0.1f), c.In(-0.1f, 0.1f)}, Looks(c.In(-80, 80), c.In(-40, 40)), seconds);
            }
        });
        out += scratched < 60 ? 1000000 : 0;
        Check(!out && p.lines.empty() && p.broken.empty(), "L1 ten minutes of driving with restless hands: never out of the full view", "%d frames out of %d; %s", out, p.frames, p.broken.c_str());
    }
    {
        Play p({}, 90.0f, &g_room.space, 0.002f);
        p.SitBack();
        double next = 0.0;
        int away = 0, changes = 0;
        p.changes[0] = p.changes[1] = 0;
        const V3 cabin = p.out.cabinFromRoom.p;
        p.Go(600.0f, [&] {
            away += p.out.show != Show::kSeat;
            most = std::max(most, Len(p.out.cabinFromRoom.p - cabin));
            if (p.time < next)
                return;
            next = p.time + c.In(0.2f, 1.6f);
            const int side = c.Next() & 1;
            p.stick[side][0] = c.In(-1, 1), p.stick[side][1] = c.In(-1, 1), p.trigger[side] = c.One();
            p.gripTo[side] = c.One() < 0.5f ? 1.0f : 0.0f;
            p.Hand(side, {Looks(c.In(-30, 30), c.In(-30, 30)), p.Lap(side).p + V3{c.In(-0.09f, 0.09f), c.In(-0.09f, 0.09f), c.In(-0.09f, 0.09f)}}, c.In(0.3f, 0.7f));
            p.Head({c.In(-0.05f, 0.05f), c.In(-0.05f, 0.05f), c.In(-0.05f, 0.05f)}, Looks(c.In(-60, 60), c.In(-40, 30)), c.In(0.3f, 0.7f));
        });
        changes = p.changes[0] + p.changes[1];
        Check(!away && p.broken.empty() && changes <= 6, "L2 ten minutes in the seat with restless hands in the lap: they stay on their sticks", "%d frames away, %d changes, the cabin moved %.2f mm; %s", away,
              changes, 1000 * most, p.broken.c_str());
    }
}

// ------------------------------------------------------------------ M, the real tank ------------------------------------------------------------------

std::vector<uint8_t> ReadFile(const char* path) {
    std::vector<uint8_t> out;
    if (FILE* f = nullptr; fopen_s(&f, path, "rb") == 0 && f) {
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        out.resize(size > 0 ? size : 0);
        if (fread(out.data(), 1, out.size(), f) != out.size())
            out.clear();
        fclose(f);
    }
    return out;
}
std::vector<uint8_t> CabinFile(const char* given) {
    if (given)
        return ReadFile(given);
    char named[MAX_PATH] = {};
    if (GetEnvironmentVariableA("CABIN_FILE", named, MAX_PATH) && *named)
        return ReadFile(named);
    WIN32_FIND_DATAA found{};
    const HANDLE h = FindFirstFileA("build\\cabin\\*.bin", &found);
    if (h == INVALID_HANDLE_VALUE)
        return {};
    FindClose(h);
    return ReadFile((std::string("build\\cabin\\") + found.cFileName).c_str());
}

void Tank(const char* given) {
    const std::vector<uint8_t> file = CabinFile(given);
    if (file.empty()) {
        printf("SKIP M, the real tank: no cabin file\n");
        return;
    }
    if (!cabinfile::Good(file.data(), uint32_t(file.size()))) {
        Check(false, "M1 the file", "not a good one");
        return;
    }
    cabinfile::View view;
    view.base = reinterpret_cast<const char*>(file.data());
    static Space tank;
    const cabinfile::Mesh* toy = view.mesh("toy");
    if (!tank.Make(view) || !toy) {
        Check(false, "M1 the file", "no tank or no toy in it");
        return;
    }
    // The toy's own mesh judges how it stands from here on.
    ToyBody body;
    body.Make(Faces(view, *toy));
    const std::vector<V3> steel = Faces(view, *view.mesh("tank"));
    V3 least{9, 9, 9}, most{-9, -9, -9};
    for (const V3& v : body.face)
        least = {std::min(least.x, v.x), std::min(least.y, v.y), std::min(least.z, v.z)}, most = {std::max(most.x, v.x), std::max(most.y, v.y), std::max(most.z, v.z)};
    Check(least.y > -0.0005f && most.y < 0.115f && std::max(most.x, -least.x) < 0.050f && std::max(most.z, -least.z) < 0.075f, "M1 the tank, and the toy as big as the rules take it",
          "%.1f x %.1f x %.1f cm", 100 * (most.x - least.x), 100 * (most.y - least.y), 100 * (most.z - least.z));
    const Stands home = HowItStands(body, place::kToyHome, steel);
    Check(home.in < 0.001f && home.gap < 0.001f, "M2 the toy stands on its plate", "%.2f mm in, %.2f mm over it", 1000 * home.in, 1000 * home.gap);

    int bad = 0, plays = 0;
    float moved = 0.0f, off = 0.0f;
    std::string what;
    for (const Body& who : People())
        for (float rate : {72.0f, 120.0f}) {
            Play p(who, rate, &tank, 0.001f);
            p.Go(0.4f);
            bool good = p.SitBack();
            off = std::max(off, Len(p.out.frame.head.p - place::kSeatEye));
            moved = std::max(moved, Len(p.s.give));
            // About with the head and the free hands, everywhere.
            Chance c;
            c.x += plays;
            for (int i = 0; i < 12; ++i) {
                p.Head(who.head + V3{c.In(-0.45f, 0.45f), c.In(-0.35f, 0.30f), c.In(-0.50f, 0.50f)}, Looks(c.In(-90, 90), c.In(-60, 60)), 0.7f);
                for (int side = 0; side < 2; ++side)
                    p.Hand(side, {Looks(c.In(-90, 90), c.In(-90, 90)), who.head + V3{(side ? 0.25f : -0.25f) + c.In(-0.35f, 0.35f), c.In(-0.6f, 0.3f), c.In(-0.65f, 0.1f)}}, 0.6f);
                p.Go(0.8f);
            }
            p.Head(who.head, {}, 0.6f), p.Hand(0, p.Lap(0), 0.6f), p.Hand(1, p.Lap(1), 0.6f), p.Go(9.0f);
            good &= p.out.frame.hand[0].hold == Hold::kStick && p.out.frame.hand[1].hold == Hold::kStick && Len(p.out.frame.head.p - place::kSeatEye) < 0.02f;
            p.Head(who.head + V3{0, 0, who.arms < 0.46f ? -0.08f : -0.02f}, {}, 0.4f);
            p.ReachHandles(), p.Grips(1), p.Go(0.2f);
            for (int side = 0; side < 2; ++side)
                p.Hand(side, p.Face(side), 0.7f);
            p.Go(1.3f);
            good &= p.out.show == Show::kFull;
            ++plays;
            if (!good || !p.broken.empty()) {
                ++bad;
                if (what.empty())
                    what = std::string(who.name) + ": " + (p.broken.empty() ? "not where he should be" : p.broken + " (frame " + std::to_string(p.brokenAt) + ")");
            }
        }
    Check(!bad, "M3 in the real tank: out, about with head and hands into everything, in again", "%d of %d failed%s%s", bad, plays, what.empty() ? "" : ": ", what.c_str());
    Check(moved < 1e-4f && off < 0.006f, "M4 ... nothing in the way of the head from the glass to the seat", "pushed %.1f mm, %.1f mm from the seat's place", 1000 * moved, 1000 * off);
    // Wherever his hand stands with free air between it and his eyes, the drawn one is there, whatever it came round; and with the toy in it the same.
    for (bool holds : {false, true}) {
        Chance c;
        int looked = 0, apart = 0;
        float furthest = 0.0f;
        std::string broken;
        for (int k = 0; k < 15; ++k) {
            Play p({}, kRates[k % 5], &tank, 0.001f);
            p.SitBack();
            p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f), p.Go(0.5f);
            p.gripTo[0] = holds ? 1.0f : 0.0f, p.Go(0.3f);
            for (int i = 0; i < 12; ++i) {
                p.Hand(0, {Looks(c.In(-90, 90), c.In(-90, 90), c.In(-90, 90)), p.InRoom({c.In(0.35f, 1.15f), c.In(1.55f, 2.40f), c.In(0.02f, 0.60f)})}, c.In(0.2f, 0.6f));
                p.Go(1.5f);
                const V3 eye = p.out.frame.head.p, real = p.InCabin(p.in.hand[0].grip.p);
                const auto straight = [&](const V3& from, const V3& to, float ball) { return Len(tank.Slide(from, to, ball) - to) < 0.004f; };
                if (p.out.frame.hand[0].hold != (holds ? Hold::kToy : Hold::kOpen) || !straight(eye, real, 0.04f))
                    continue;
                const Pose held = Pose{p.in.hand[0].grip.q, real} * cabinhands::ToyInHand(cabin::kLeft);
                if (holds && !straight(real, held.p + Rot(held.q, {0.0f, 0.032f, 0.0f}), 0.032f))
                    continue;
                const float away = Len(p.out.frame.hand[0].palm.p - real);
                ++looked, apart += away > 0.005f, furthest = std::max(furthest, away);
            }
            if (broken.empty())
                broken = p.broken;
        }
        Check(looked > 25 && !apart && broken.empty(), holds ? "M7 ... and with the toy in it" : "M6 a hand he could see from his seat is drawn where it is",
              "%d of %d places not, %.1f mm off; %s", apart, looked, 1000 * furthest, broken.c_str());
    }
    LeansFar(tank, "in the real tank");
    Anything(tank, "in the real tank", 50);
    ToyThrown(tank, "in the real tank", 160, &body, &steel);

    // What it costs: frames with both hands free, moving along the panel and the console, and those of the toy's fall. (Nine in ten: now and then other work on
    // the machine comes in between.)
    std::vector<double> hands, falls;
    for (int round = 0; round < 3; ++round) {
        Play p({}, 72.0f, &tank, 0.001f);
        p.SitBack();
        for (int i = 0; i < 6; ++i) {
            p.Hand(0, {{}, p.InRoom({i & 1 ? 0.50f : 0.70f, 1.95f, 0.10f})}, 0.4f), p.Hand(1, {{}, p.InRoom({i & 1 ? 1.10f : 0.90f, 1.95f, 0.10f})}, 0.4f);
            p.Go(0.5f, [&] {
                if (p.out.frame.hand[0].hold == Hold::kOpen && p.out.frame.hand[1].hold == Hold::kOpen)
                    hands.push_back(p.cost);
            });
        }
        p.Hand(1, p.Lap(1), 0.4f), p.Hand(0, {{}, p.InRoom(place::kToyHome.p + V3{0.03f, 0.06f, 0.05f})}, 0.4f), p.Go(0.5f), p.gripTo[0] = 1, p.Go(0.3f);
        p.Hand(0, {{}, p.InRoom({0.66f, 1.80f, 0.22f})}, 0.4f), p.Go(0.5f), p.gripTo[0] = 0;
        p.Go(1.5f, [&] {
            if (p.s.toy.is == cabinrules::Toy::Is::kLoose)
                falls.push_back(p.cost);
        });
    }
    const auto most_ = [](std::vector<double>& v) { return std::sort(v.begin(), v.end()), v.size() < 50 ? 1e9 : v[v.size() * 9 / 10]; };
    const double free_ = most_(hands), falling = most_(falls);
    Check(free_ < 400.0 && falling < 1000.0, "M5 ... and what it costs", "%.0f us a picture with both hands free at the steel, %.0f us while the toy falls", free_, falling);
}

int Plays(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 1024);
    MakeRoom();
    if (!Check(g_room.Done(), "0 a room of steel"))
        return printf("%d checks, %d failed\n", g_checks, g_failed), 1;
    MakeToy();
    FullView();
    WayOut();
    ByAccident();
    OutOfSight();
    OneToOne();
    LetGoAnywhere();
    CaughtAgain();
    SoftEnd();
    PictureOnTheWay();
    WayIn();
    WayInByRule();
    Reach();
    HandsAtRest();
    Reaching();
    AtTheEdge();
    Dropouts();
    HandAndSteel();
    WhatTheHandsTell();
    OnADesk();
    Sticks();
    ByMotion();
    Triggers();
    ToyInHand();
    ToyThrown(g_room.space, "in the room of boxes", 60);
    ToyLost();
    ToyOrHandle();
    HeadAndSteel();
    LeansFar(g_room.space, "in the room of boxes");
    GoneAndBack();
    Recentred();
    Glide();
    SaidAndFelt();
    SameAtEveryRate();
    Trouble();
    Long();
    Anything(g_room.space, "in the room of boxes", 50);
    Tank(argc > 1 ? argv[1] : nullptr);
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}

}  // namespace

int main(int argc, char** argv) { return Plays(argc, argv); }
