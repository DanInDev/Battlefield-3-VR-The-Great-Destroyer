#pragma once

// The sums of the tank's cabin in the running game (cabinrun.cpp; docs/research/tank-cabin.md, "In the running game"): the head the game's two cameras get
// while he sits back, how each picture was drawn, the tank's rock as its cannon fires, weapon.txt's words. Pure: no game, no headset, no Direct3D. Offline test:
// cabinruntest.

#include <cmath>
#include <cstdint>
#include <cstring>

#include "cabintypes.h"
#include "tankseat.h"

namespace cabinways {

using cabin::Pose;
using cabin::Q4;
using cabin::V3;

// ---- Turns, as the headset's: x y z w, a thing's own axes into the room's. Mul(a, b): b first, then a. ----
inline Q4 Mul(const Q4& a, const Q4& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Q4 Back(const Q4& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Q4 Unit(const Q4& q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f && std::isfinite(n) ? Q4{q.x / n, q.y / n, q.z / n, q.w / n} : Q4{};
}
inline V3 Turn(const Q4& q, const V3& v) {
    const float tx = 2.0f * (q.y * v.z - q.z * v.y), ty = 2.0f * (q.z * v.x - q.x * v.z), tz = 2.0f * (q.x * v.y - q.y * v.x);
    return {v.x + q.w * tx + q.y * tz - q.z * ty, v.y + q.w * ty + q.z * tx - q.x * tz, v.z + q.w * tz + q.x * ty - q.y * tx};
}
// About his own right: up positive.
inline Q4 Rise(float radians) { return {std::sin(0.5f * radians), 0.0f, 0.0f, std::cos(0.5f * radians)}; }
inline Q4 Roll(float radians) { return {0.0f, 0.0f, std::sin(0.5f * radians), std::cos(0.5f * radians)}; }  // (his left side down)
// That share of a turn, the short way round: 0 none of it, 1 the turn itself (to the bit).
inline Q4 Share(const Q4& q, float share) {
    if (share >= 1.0f)
        return q;
    if (!(share > 0.0f))
        return {};
    Q4 u = Unit(q);
    if (u.w < 0.0f)
        u = {-u.x, -u.y, -u.z, -u.w};
    const float s = std::sqrt(u.x * u.x + u.y * u.y + u.z * u.z);
    if (s < 1e-6f)
        return {};
    const float half = std::atan2(s, u.w) * share, k = std::sin(half) / s;
    return {u.x * k, u.y * k, u.z * k, std::cos(half)};
}
inline Pose At(const Pose& space, const Pose& thing) {  // a thing's place, itself given in the axes of `space`
    const V3 p = Turn(space.q, thing.p);
    return {Mul(space.q, thing.q), {space.p.x + p.x, space.p.y + p.y, space.p.z + p.z}};
}

// ---- The head the game's cameras get: `share` (cabinrules::Out::follow) of the way from rest, straight ahead along the sight in the middle of the room, to
// where it is. The two eyes keep their distance and lie about the head as they do. ----
inline void Follow(float share, Q4& turn, V3& place, Pose (&eye)[2]) {
    if (share >= 1.0f)
        return;  // (the full view: nothing is touched)
    share = share > 0.0f ? share : 0.0f;
    const Q4 to = Share(turn, share), by = Mul(to, Back(Unit(turn)));
    const V3 middle = {0.5f * (eye[0].p.x + eye[1].p.x), 0.5f * (eye[0].p.y + eye[1].p.y), 0.5f * (eye[0].p.z + eye[1].p.z)};
    for (Pose& e : eye) {
        const V3 off = Turn(by, {e.p.x - middle.x, e.p.y - middle.y, e.p.z - middle.z});
        e.q = Unit(Mul(by, e.q));
        e.p = {middle.x * share + off.x, middle.y * share + off.y, middle.z * share + off.z};
    }
    turn = to;
    place = {place.x * share, place.y * share, place.z * share};
}
// The level frame the tank's picture is built on (tankseat::LevelFrame: up and back in the world) turned up by `rise`, about its own right: what a head
// tilted so sees.
// The tank's own movement at a picture: what his cabin leans and rocks with.
struct Rock {
    bool known = false;
    float up[3] = {0.0f, 1.0f, 0.0f};                       // the hull's up in the level frame that looks where the sight does: right, up, back
    float hull[3] = {}, eye[3] = {};                        // the hull's place and the sight's in the world, metres
    float level[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};  // that frame's right, up and back there
    float game[9] = {}, weapon[3] = {};                     // for the record alone: the game's own camera there, its gun's way
};
// The cabin's lean from the hull's up: the short way from upright, with no turn to the side. None from a tank on its side.
inline Q4 TiltOf(const float* up) {
    const float n = std::sqrt(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
    if (!(n > 0.5f) || !(up[1] > 0.5f * n))
        return {};
    return Unit({up[2] / n, 0.0f, -up[0] / n, 1.0f + up[1] / n});
}
// How far that is shown: one to one up to 10 degrees; steeper ground leans it less and less, 20 at the most, so that the monitor stays before him.
inline float LeanShown(float radians) {
    constexpr float kFree = 0.1745f, kMore = 0.1745f;
    return radians > kFree ? kFree + kMore * std::tanh((radians - kFree) / kMore) : radians;
}
inline Q4 LeanOf(const float* up) {
    const Q4 whole = TiltOf(up);
    const float sine = std::sqrt(whole.x * whole.x + whole.y * whole.y + whole.z * whole.z), angle = 2.0f * std::atan2(sine, whole.w);
    return angle > 0.17f ? Share(whole, LeanShown(angle) / angle) : whole;
}
// His body against the tank's: the seat gives like a spring, so a bump or a shot's jolt moves the cabin about his head for a moment. What is followed is the
// place of his head over the hull, by the hull's own place and lean, as they come with every picture, with nothing smoothed. Only along the way he drives
// nothing is felt: the pictures come unevenly, at 50 km/h a millisecond is 1.4 cm, and out of that the spring made a sliding to and fro.
struct Sway {
    static constexpr float kStiff = 88.0f, kDamped = 6.6f;  // (a swing and a half a second, and it swings on)
    static constexpr float kMost = 0.070f;                  // metres
    static constexpr float kHigh = 1.9f;                    // metres: his head over the hull's place
    static constexpr float kUp = 0.012f, kAhead = 0.060f, kWay = 0.25f, kStraight = 0.15f;  // seconds: the lean, how fast he drives, which way, back in the middle along it
    float off[3] = {}, held[3] = {}, way[3] = {}, was[3] = {}, up[3] = {0.0f, 1.0f, 0.0f}, ahead = 0.0f;
    int known = 0;                                          // 0 nothing yet, 1 a place, 2 a speed too
    void Step(const Rock& r, float dt) {
        float place[3], far2 = 0.0f;
        for (int k = 0; k < 3; ++k) {
            place[k] = r.hull[k] + kHigh * (r.up[0] * r.level[0][k] + r.up[1] * r.level[1][k] + r.up[2] * r.level[2][k]);
            far2 += (place[k] - was[k]) * (place[k] - was[k]);
        }
        if (!known || !(dt > 0.0f && dt < 0.25f) || !(far2 < 16.0f)) {  // (a load, a scene, another tank: from rest)
            Sway fresh;
            for (int i = 0; i < 3; ++i)
                fresh.was[i] = place[i], fresh.up[i] = r.up[i];
            fresh.known = 1;
            *this = fresh;
            return;
        }
        const auto soon = [dt](float seconds) { return 1.0f - std::exp(-dt / seconds); };
        float speed[3], fast = 0.0f, along = 0.0f, felt = 0.0f, lies = 0.0f;
        for (int i = 0; i < 3; ++i) {
            speed[i] = (place[i] - was[i]) / dt;
            was[i] = place[i];
            up[i] += (r.up[i] - up[i]) * soon(kUp);
            way[i] += (speed[i] - way[i]) * (known == 1 ? 1.0f : soon(kWay));
            if (known == 1)
                held[i] = -speed[i];
            fast += way[i] * way[i];
        }
        fast = std::sqrt(fast);
        const float drives = fast > 1.5f ? 1.0f : fast > 0.5f ? fast - 0.5f : 0.0f;  // how much of the way he drives counts as one
        float ahead1[3] = {};
        for (int i = 0; i < 3 && drives > 0.0f; ++i)
            ahead1[i] = way[i] / fast, along += speed[i] * ahead1[i];
        for (int i = 0; i < 3; ++i)
            felt += (held[i] + speed[i]) * ahead1[i], lies += off[i] * ahead1[i];
        ahead += (along - ahead) * (known == 1 ? 1.0f : soon(kAhead));
        for (int i = 0; i < 3; ++i)
            speed[i] -= ahead1[i] * felt * drives, off[i] -= ahead1[i] * lies * drives * soon(kStraight);
        known = 2;
        const int steps = 1 + static_cast<int>(dt / 0.004f);
        const float h = dt / steps;
        for (int n = 0; n < steps; ++n)
            for (int i = 0; i < 3; ++i) {
                held[i] -= (kStiff * off[i] + kDamped * (held[i] + speed[i])) * h;
                off[i] += (held[i] + speed[i]) * h;
            }
        felt = 0.0f;                                        // (his head keeps the tank's pace along the way)
        for (int i = 0; i < 3; ++i)
            felt += held[i] * ahead1[i];
        for (int i = 0; i < 3; ++i)
            held[i] -= ahead1[i] * (felt + ahead) * drives;
    }
    // How far the cabin lies from its rest about his head: to the right, up, back.
    V3 Now(const Rock& r) const {
        const float k = 1.0f / std::sqrt(1.0f + (off[0] * off[0] + off[1] * off[1] + off[2] * off[2]) / (kMost * kMost));
        const auto along = [&](const float* a) { return (off[0] * a[0] + off[1] * a[1] + off[2] * a[2]) * k; };
        const V3 v{along(r.level[0]), along(r.level[1]), along(r.level[2])};
        return std::isfinite(v.x + v.y + v.z) ? v : V3{0.0f, 0.0f, 0.0f};
    }
};
inline void RiseFrame(float rise, float* up, float* back) {
    const float s = std::sin(rise), c = std::cos(rise);
    for (int i = 0; i < 3; ++i) {
        const float u = up[i], b = back[i];
        up[i] = u * c + b * s, back[i] = b * c - u * s;
    }
}

// ---- How each picture was drawn, by the number of the head's pose it was built with (camera::ViewTurn::poseId). ----
struct Picture {
    uint32_t id = 0;
    float share = 1.0f;       // the head's share it was asked with
    bool built = false;       // the game has built its cameras with it
    float rise = 0.0f;        // radians: how far its camera was turned up after the gun, before the head's share
    float gun = 0.0f;         // ... and the gun's own rise then
    float hull = 0.0f;        // radians to the right: the hull's straight ahead from the picture's
    float place[3] = {};      // the game's camera in the world, and the picture's straight ahead there, level
    float ahead[3] = {0.0f, 0.0f, -1.0f};
    Rock rock;
};
struct Pictures {
    static constexpr int kMost = 32;
    Picture at[kMost];
    // Asked for: the next cameras built with pose `id` have this share of the head.
    void Ask(uint32_t id, float share) {
        Picture& p = at[id % kMost];
        p = {};
        p.id = id, p.share = share;
    }
    Picture* Find(uint32_t id) { return const_cast<Picture*>(static_cast<const Pictures*>(this)->Find(id)); }
    const Picture* Find(uint32_t id) const {
        const Picture& p = at[id % kMost];
        return id && p.id == id ? &p : nullptr;
    }
    // The picture drawn with pose `id`: null where that pose was never asked for (a picture of the full view, nothing changed in it); itself where its
    // cameras were noted; else the last one before it that was (what the gun did a frame ago is nearer than nothing), else itself as asked.
    const Picture* Drawn(uint32_t id) const {
        const Picture* const own = Find(id);
        if (!own || own->built)
            return own;
        for (uint32_t back = 1; back < kMost && back < id; ++back)
            if (const Picture* const p = Find(id - back); p && p->built)
                return p;
        return own;
    }
};
// How far a picture's camera was turned up after the gun. In the full view the picture is level and the gun's cross goes up and down in it; on the monitor it
// is the sight's own picture, the gun in its middle and the game's signs round it where they always are.
inline float RiseOf(float gun, float share) {
    constexpr float kMost = 0.70f;  // radians: twice what the gun does
    if (!std::isfinite(gun))
        return 0.0f;
    const float g = gun < -kMost ? -kMost : gun > kMost ? kMost : gun;
    return g * (1.0f - (share > 1.0f ? 1.0f : share > 0.0f ? share : 0.0f));
}

// ---- The cannon fires: 70 tonnes rock back on their tracks, over in 0.7 s. since: s since the shot. ----
struct Kick {
    float back = 0.0f;    // metres the cabin comes towards him
    float nose = 0.0f;    // radians its front goes up
    float light = 0.0f;   // 0..1: the flash through the sight
};
constexpr double kKickFor = 0.7;
constexpr float kKickBack = 0.045f, kKickNose = 0.020f;  // 3.8 cm and 1 degree at the most of the rock (the wave itself reaches 0.85), on top of the hull's own
inline Kick KickAt(double since) {
    Kick k;
    if (!(since >= 0.0 && since < kKickFor))
        return k;
    const float t = static_cast<float>(since), in = t < 0.012f ? t / 0.012f : 1.0f, left = 1.0f - t / static_cast<float>(kKickFor);
    const float wave = in * in * (3.0f - 2.0f * in) * std::exp(-t / 0.15f) * left * left * std::cos(2.0f * tankseat::kPi * 4.0f * t);
    k.back = kKickBack * wave, k.nose = kKickNose * wave;
    k.light = std::exp(-t / 0.05f) * left;
    return k;
}

// ---- The tank is hit: a blow from the side, over in 0.6 s. since: s since then; hard: how much of its life it took; hits: how many there were, for each
// comes from the other side. ----
struct Blow {
    V3 off;               // metres the cabin is thrown: to the right, up, back
    float roll = 0.0f;    // radians its left side goes down
};
constexpr double kBlowFor = 0.6;
inline Blow BlowAt(double since, float hard, int hits) {
    Blow b;
    if (!(since >= 0.0 && since < kBlowFor) || !(hard > 0.0f))
        return b;
    const float t = static_cast<float>(since), in = t < 0.015f ? t / 0.015f : 1.0f, left = 1.0f - t / static_cast<float>(kBlowFor);
    const float wave = in * in * (3.0f - 2.0f * in) * std::exp(-t / 0.13f) * left * left * std::cos(2.0f * tankseat::kPi * 4.5f * t) * (hard < 0.15f ? 0.5f + hard / 0.30f : 1.0f);
    const float side = hits % 2 ? 1.0f : -1.0f;
    b.off = {side * 0.036f * wave, -0.016f * wave, 0.012f * wave}, b.roll = side * 0.026f * wave;
    return b;
}
// The tank is hit: the lamps go out and the light beats red, "danger". It stays red, calmer, as long as the game's own WARN is on the screen, which is as
// long as the tank isn't whole; while the tank is nearly lost it goes on beating.
struct Alarm {
    static constexpr float kFrom = 0.40f, kWhole = 0.25f;  // what is left of the tank: nearly lost from there, wholly red from there
    static constexpr float kLeast = 0.02f;                 // a hit: this much of its life gone since the last one
    static constexpr float kWarned = 0.995f;               // WARN: under this
    static constexpr double kHolds = 2.5, kOver = 3.3;     // seconds after a hit: beating till there, calm by there
    static constexpr double kBeat = 0.625;                 // seconds from beat to beat (three flashes a second and more can harm people)
    bool told = false;                                     // the number has been a whole tank's or has moved: it is the tank's life
    float first = -1.0f, calm = 0.0f;                      // the first number seen; 0..1: the red that stays
    float top = -1.0f, hard = 0.0f;                        // the most life seen since the last hit, below 0 none; what the last hit took
    double was = -1000.0, hitAt = -1000.0, beatAt = -1000.0;
    int hits = 0;
    float level = 0.0f, beat = 0.0f;                       // 0..1: how much of the alarm there is, and how bright the red at this moment
    // life: 0 to 1, below 0 not known. True: it is hit at this moment.
    bool Step(float life, double now) {
        if (!(life >= 0.0f) || !(now - was < 0.5))         // (a load, another tank, a while in the full view: nothing to hold it against)
            top = -1.0f;
        const float step = now - was > 0.0 && now - was < 0.5 ? static_cast<float>(now - was) : 0.5f;
        was = now;
        bool hit = false;
        if (life >= 0.0f) {
            hit = top >= 0.0f && life < top - kLeast;
            first = first < 0.0f ? life : first;
            told |= hit || life > 0.9f || std::fabs(life - first) > 0.01f;
            if (hit)
                hard = top - life, top = life, hitAt = now, ++hits;
            else
                top = top > life ? top : life;
        }
        if (hit && now - beatAt >= kBeat)                  // (brightest as it is hit, but never faster than it beats)
            beatAt = now;
        const double since = now - hitAt;
        const float fresh = !(since >= 0.0) || since >= kOver ? 0.0f : since <= kHolds ? 1.0f : static_cast<float>((kOver - since) / (kOver - kHolds));
        const float low = !told || !(life >= 0.0f) || life >= kFrom ? 0.0f : life <= kWhole ? 1.0f : (kFrom - life) / (kFrom - kWhole);
        calm = told && life >= 0.0f && life < kWarned ? 1.0f : calm > 2.0f * step ? calm - 2.0f * step : 0.0f;
        const float beats = fresh > low ? fresh : low, slow = 0.30f + 0.08f * static_cast<float>(std::sin(2.0 * tankseat::kPi * std::fmod(now, 2.5) / 2.5));
        level = calm > beats ? calm : beats;
        beat = slow + (0.5f + 0.5f * static_cast<float>(std::cos(2.0 * tankseat::kPi * std::fmod(now - beatAt, kBeat) / kBeat)) - slow) * beats;
        return hit;
    }
};

// ---- weapon.txt's words ----
constexpr float kLight = 0.08f;   // (at 1, as the lamps were made, the steel outshone the monitor)
struct Words {
    bool on = true;      // "tankcabin": 0 the tank as without its inside
    bool log = false;    // "tankcabinlog": a line a second while he sits back
    bool record = false; // ... 2: and the tank's movement, picture by picture, into cabin\\motion.csv
    int test = 0;        // "tankcabintest": 1 to the seat by itself, 2 back to the full view; 0 nothing
    int motion = -1;     // "tankmotion": 0 the thumbsticks, 1 by motion; -1, no line: as the panel has it
    float light = kLight;   // "tankcabinlight": how brightly the inside is lit
    float shake = 1.0f;     // "tankcabinshake": how hard bumps, shots and hits rock him, of how they do by themselves
};
inline bool ReadWord(const char* line, Words& w) {
    if (!line)
        return false;
    if (tankseat::ReadOn(line, "tankcabin", 9, w.on))
        return true;
    float n = 0.0f;
    if (tankseat::ReadNumber(line, "tankcabinlog", 12, 0.0f, 2.0f, 1.0f, n)) {
        w.log = n >= 1.0f, w.record = n >= 2.0f;
        return true;
    }
    if (tankseat::ReadNumber(line, "tankcabinshake", 14, 0.0f, 3.0f, 1.0f, n)) {
        w.shake = n;
        return true;
    }
    if (tankseat::ReadNumber(line, "tankcabintest", 13, 0.0f, 2.0f, 0.0f, n)) {
        w.test = static_cast<int>(n);
        return true;
    }
    if (tankseat::ReadNumber(line, "tankcabinlight", 14, 0.05f, 2.0f, kLight, n)) {
        w.light = n;
        return true;
    }
    if (bool by = false; tankseat::ReadOn(line, "tankmotion", 10, by)) {
        w.motion = by ? 1 : 0;
        return true;
    }
    return false;
}
inline bool Same(const Words& a, const Words& b) { return a.on == b.on && a.log == b.log && a.test == b.test && a.motion == b.motion && a.light == b.light && a.shake == b.shake && a.record == b.record; }

// The two missions with the tank, by a sub-level's name ("Levels/SP_Tank/...", "Levels/SP_Tank_b/..."): its level's part, up to the next stroke.
inline bool TankLevel(const char* name) {
    return name && (_stricmp(name, "SP_Tank") == 0 || _stricmp(name, "SP_Tank_b") == 0);
}
// The level's own name out of a sub-level's: false with none in it.
inline bool LevelOf(const char* path, char (&name)[48]) {
    name[0] = 0;
    if (!path)
        return false;
    const char* n = path;
    while (*n && _strnicmp(n, "SP_", 3) != 0)
        ++n;
    size_t k = 0;
    for (; n[k] && n[k] != '/' && n[k] != '\\' && k + 1 < sizeof(name); ++k)
        name[k] = n[k];
    name[k] = 0;
    return k > 0;
}

}  // namespace cabinways
