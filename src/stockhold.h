#pragma once
// The stock to the shoulder (the owner's item 29, an experiment: it must be felt as help, never as a pull). A real rifle is held at three points, both
// hands and the shoulder. In VR the shoulder is missing: the gun points along the line between two hands some 26 cm apart, so what the rear hand
// shakes, the muzzle shakes. With the butt at the shoulder the line runs from a slowly moving shoulder point through the front hand instead, some
// 50 cm: the rear hand's jitter no longer turns the gun, the front hand steers it as before.
// Pure, header only: src/stockrun.cpp runs it in the game, tools/stocktest.cpp without it.
//
// What keeps it a help:
//   - The shoulder point starts where the butt is, so nothing moves as it takes hold, and it goes after the butt all the time (kFollow). It's never a
//     place on the body the gun is drawn to: the body only says whether the butt is near enough to a shoulder.
//   - It's never more than kLeash (4 mm) off the butt, across the gun's line: half a degree of gun at the very most.
//   - The butt moving on its own (a swing, the gun brought up or down, the rear hand steering) lets the point go: from kSlow on less and less, from kFast
//     on it is the butt itself and the gun is as the hands hold it; the gun's line turning (kTurnSlow, kTurnFast) likewise. So a swing trails by up to that half degree over the butt's first centimetre and by nothing
//     after it (tools/stocktest.cpp B). A swing about the shoulder doesn't move the butt: the front hand steers with no lag.
//   - It goes with the neck, so leaning takes it along.
//   - Only a turn of the gun about the trigger hand's own place on it: the gun never leaves that hand at all. The turn is put into the steer's (steer.h),
//     which the drawn gun, its sights, the game's aim and the bullets all go by: they can't come apart.
//   - Weighted in and out over kEaseTime; with a hand let go of or lost, the last turn stays as it was and only its weight goes.

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "steer.h"

namespace stockhold {

inline constexpr bool kOnByDefault = false;  // (an experiment, till the owner has tried it: weapon.txt "stockhold 1")
inline constexpr float kStrength = 1.0f;     // how much of it, 0-1
inline constexpr float kClimb = 1.0f;        // the recoil's climb with the gun shouldered in both hands, a share of the gun's own: 1 no change
inline constexpr float kReach = 0.08f;       // the butt this near the shoulder's line is at it (metres) ...
inline constexpr float kLeaveMore = 0.05f;   // ... and off it so much further out
inline constexpr float kEaseTime = 0.15f;    // seconds, in and out
inline constexpr float kFollow = 0.25f;      // seconds: the shoulder point after the butt
inline constexpr float kLeash = 0.004f;      // metres: never further off it, across the gun's line
inline constexpr float kSlow = 0.035f, kFast = 0.100f;  // the butt's own speed across the gun's line (m/s): held still under the first, let go of from the second
inline constexpr float kTurnSlow = 0.52f, kTurnFast = 1.05f;  // the gun's line turning, likewise (radians a second: 30 and 60 degrees)
inline constexpr float kSpeedOver = 0.10f;   // seconds both are taken over
inline constexpr float kLetGo = 22.0f, kTakeUp = 5.0f;  // how fast that goes down and comes back (a second)
inline constexpr float kJump = 0.06f;        // the butt this far on in one frame: a recentre or a lost frame, not a hand: taken up where it is now
inline constexpr float kPointing = 0.2f;     // the gun's line at least this much ahead of the body (78 degrees off it): a gun on the back isn't shouldered

// ---- Which guns ----
// The butt's middle on each gun, in its model's space (x left, y up, z to the muzzle; metres): gunbodies.h's hull, its mesh's own outermost vertices (the
// M416's from its own dump, gun_vb0.bin: its last 2 cm, x +-2.2 cm). tools/stocktest.cpp holds every row to those. The folding stocks (AKS-74u, AS Val,
// SG 553, MP7, G36C) are unfolded in the game's meshes. The P90's and the bullpups' (KH2002, F2000) are the gun's own back end.
enum class Kind : uint8_t { kStock, kBullpup, kMachineGun, kLauncher, kPistol };
struct Row {
    const char* shape;  // gunprofile::kNames' shapes, "m416", "smaw"
    Kind kind;
    float butt[3];
};
inline constexpr Row kRows[] = {
    {"m416", Kind::kStock, {0.0f, -0.017f, -0.018f}},     {"an94", Kind::kStock, {0.0f, -0.003f, 0.002f}},
    {"aek971", Kind::kStock, {0.0f, -0.032f, -0.061f}},   {"ak74", Kind::kStock, {0.0f, -0.013f, 0.000f}},
    {"aks74u", Kind::kStock, {0.0f, -0.025f, 0.006f}},    {"g3a3", Kind::kStock, {0.0f, 0.001f, -0.025f}},
    {"m16a4", Kind::kStock, {0.0f, -0.029f, -0.018f}},    {"m4a1", Kind::kStock, {0.0f, -0.021f, 0.029f}},
    {"scarh", Kind::kStock, {0.0f, -0.018f, 0.015f}},     {"asval", Kind::kStock, {0.0f, -0.049f, -0.065f}},
    {"sg553", Kind::kStock, {0.0f, -0.023f, 0.055f}},     {"g36c", Kind::kStock, {0.0f, -0.018f, 0.002f}},
    {"ump45", Kind::kStock, {0.0f, 0.001f, 0.012f}},      {"mp7", Kind::kStock, {0.0f, -0.027f, 0.005f}},
    {"mk11", Kind::kStock, {0.0f, -0.023f, -0.011f}},     {"m98b", Kind::kStock, {0.0f, 0.014f, 0.030f}},
    {"m40a5", Kind::kStock, {0.0f, -0.044f, 0.070f}},
    {"m1014", Kind::kStock, {0.0f, 0.008f, -0.037f}},     {"r870", Kind::kStock, {0.0f, 0.012f, 0.025f}},
    {"saiga12k", Kind::kStock, {0.0f, -0.025f, -0.012f}}, {"kh2002", Kind::kBullpup, {0.0f, -0.022f, -0.013f}},
    {"f2000", Kind::kBullpup, {0.0f, -0.022f, 0.006f}},   {"p90", Kind::kBullpup, {0.0f, -0.007f, 0.064f}},
    {"rpk", Kind::kMachineGun, {0.0f, -0.068f, -0.031f}}, {"m240", Kind::kMachineGun, {0.0f, 0.012f, -0.028f}},
    {"m249", Kind::kMachineGun, {0.0f, -0.017f, -0.091f}}, {"pkp", Kind::kMachineGun, {0.0f, -0.005f, 0.007f}},
    // On the shoulder, not against it (and the standalone M320's little stock with its own two-handed hold): never.
    {"smaw", Kind::kLauncher, {}}, {"at4", Kind::kLauncher, {}}, {"fim92", Kind::kLauncher, {}}, {"javelin", Kind::kLauncher, {}}, {"m320alone", Kind::kLauncher, {}},
    // No stock at all (the train's M9 as a held gun, trainpistol.h): never.
    {"m9", Kind::kPistol, {}},
};
// The butt this far behind the trigger hand's place on the gun: a stock. Every gun of the table that counts has 19 to 31 cm.
inline constexpr float kLeastBehind = 0.15f, kMostBehind = 0.36f;

inline const Row* RowOf(const char* shape) {
    if (shape)
        for (const Row& r : kRows)
            if (r.shape[0] == shape[0] && std::strcmp(r.shape, shape) == 0)
                return &r;
    return nullptr;
}

// Whether a gun can be shouldered, and its butt. A gun with no row (one the mod learned by itself, gunlearn.h): by its body's box alone, its back end
// taken 6 cm over its trigger hand (every row's lies 1 to 9 cm over it).
inline bool Butt(const char* shape, const float* grip, const float* boxMin, float* butt) {
    if (!shape || !grip)
        return false;
    if (const Row* r = RowOf(shape)) {
        if (r->kind == Kind::kLauncher || r->kind == Kind::kPistol)
            return false;
        std::memcpy(butt, r->butt, sizeof(r->butt));
    } else {
        if (!boxMin)
            return false;
        butt[0] = 0.0f, butt[1] = grip[1] + 0.06f, butt[2] = boxMin[2];
    }
    const float behind = grip[2] - butt[2];
    return behind >= kLeastBehind && behind <= kMostBehind;  // (a NaN: no)
}

// ---- The shoulder ----
// Where a butt can sit, from the neck point in the body's axes (right, up, forward; pouch::BodyFrame, as the holsters have it; the left its mirror): a line
// from the collar bone by the neck, where it sits with the sights at the eye and the head upright (the butt 10 cm behind that eye and 12 below it), out
// to the hollow in front of the shoulder joint (armik's: 16 out, 16 down).
inline constexpr float kInner[3] = {0.03f, -0.05f, 0.03f}, kOuter[3] = {0.165f, -0.12f, 0.03f};

inline float FromShoulder(const float* at, int side) {
    const float p[3] = {side == 0 ? -at[0] : at[0], at[1], at[2]};
    float d[3], e[3], dd = 0.0f, de = 0.0f;
    for (int i = 0; i < 3; ++i) {
        d[i] = kOuter[i] - kInner[i], e[i] = p[i] - kInner[i];
        dd += d[i] * d[i], de += d[i] * e[i];
    }
    float s = de / dd, n = 0.0f;
    s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
    for (int i = 0; i < 3; ++i)
        n += (e[i] - d[i] * s) * (e[i] - d[i] * s);
    return std::sqrt(n);
}

// ---- Each frame ----
struct Words {
    bool on = kOnByDefault, log = false;
    float strength = kStrength, climb = kClimb, reach = kReach;
};

struct In {
    float dt = 0.0f;       // seconds
    uint32_t gun = 0;      // which gun: another starts afresh
    bool held = false;     // by its pistol grip, a stock on it, the body known
    int side = 1;          // the hand on that grip: 0 the left, 1 the right (its own shoulder)
    bool two = false;      // the other hand on its front, seen, the line between them good
    bool coast = false;    // ... lost for a moment: everything as it was
    float butt[3] = {};    // from the trigger hand's place on it (the gun's own space)
    float front[3] = {};   // ... to where the front hand really is along the hold (two alone)
    float turn[9] = {};    // the gun as the hands hold it: its space -> the room
    float at[3] = {};      // the trigger hand (the room)
    float neck[3] = {}, yaw = 0.0f;  // pouch::BodyFrame
};

struct State {
    uint32_t gun = 0;
    bool shouldered = false;
    float weight = 0.0f;       // 0-1, straight in time (eased by Smooth as it's used)
    bool have = false;         // the point below is kept up
    float point[3] = {};       // the shoulder point from the neck, in the room's axes
    float last[3] = {}, mean[3] = {};  // the butt likewise: last frame's, and its mean over kSpeedOver
    float line[3] = {};        // the gun's line's mean (the room)
    float hold = 1.0f;         // 1 held still, 0 let go of (the butt moving)
    float off[3] = {};         // the point off the butt, in the gun's own space: what it's taken up again by
    steer::Quat turn;          // the whole of the last turn
};

struct Out {
    steer::Quat turn;          // onto the gun as the hands hold it, in its own space, after it
    float weight = 0.0f;       // as used, the strength in it
    bool shouldered = false, entered = false, left = false;
    float from = -1.0f;        // the butt from the shoulder's line (metres; -1 not known)
    float at[3] = {};          // the butt from the neck, in the body's axes
    float degrees = 0.0f;      // the turn as used
};

inline bool Finite3(const float* v) {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}
inline float Dot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
inline bool Unit(float* v) {
    const float n = std::sqrt(Dot(v, v));
    if (!(n > 1e-4f))
        return false;
    for (int i = 0; i < 3; ++i)
        v[i] /= n;
    return true;
}
inline void Times(const float* m, const float* v, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 3] * v[0] + m[i * 3 + 1] * v[1] + m[i * 3 + 2] * v[2];
}
inline void BackTimes(const float* m, const float* v, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i] * v[0] + m[3 + i] * v[1] + m[6 + i] * v[2];
}

inline Out Update(const Words& w, const In& in, State& s) {
    Out out;
    if (in.gun != s.gun) {
        s = State{};
        s.gun = in.gun;
    }
    const float dt = in.dt > 0.0f && in.dt < 0.25f ? in.dt : 0.0f;
    const bool good = in.held && Finite3(in.at) && Finite3(in.neck) && std::isfinite(in.yaw) && Finite3(in.butt) && Finite3(in.turn) &&
                      Finite3(in.turn + 3) && Finite3(in.turn + 6);
    const bool was = s.shouldered;
    float back[3] = {}, butt[3] = {};
    if (good) {
        Times(in.turn, in.butt, back);
        for (int i = 0; i < 3; ++i)
            butt[i] = in.at[i] + back[i] - in.neck[i];
        const float sine = std::sin(in.yaw), cosine = std::cos(in.yaw);
        out.at[0] = cosine * butt[0] - sine * butt[2], out.at[1] = butt[1], out.at[2] = -sine * butt[0] - cosine * butt[2];
        out.from = FromShoulder(out.at, in.side);
        const float ahead = -sine * in.turn[2] - cosine * in.turn[8];  // the gun's z, ahead of the body
        s.shouldered = w.on && ahead > kPointing && out.from <= w.reach + (was ? kLeaveMore : 0.0f);
    } else {
        s.shouldered = false;
    }
    const bool two = good && in.two && !in.coast && Finite3(in.front);
    if (two) {
        // The gun's line, butt to front hand, in its own space and the room's.
        float line[3], room[3];
        for (int i = 0; i < 3; ++i)
            line[i] = in.front[i] - in.butt[i];
        const float length = std::sqrt(Dot(line, line));
        if (Unit(line)) {
            Times(in.turn, line, room);
            float moved = 0.0f;
            for (int i = 0; i < 3; ++i)
                moved += (butt[i] - s.last[i]) * (butt[i] - s.last[i]);
            float off[3] = {};
            if (!s.have || moved > kJump * kJump) {
                // A start: at the butt. A jump, or back after a lost hand: as far off it as it was, so the gun's turn goes on from what it was.
                if (s.weight > 0.0f)
                    Times(in.turn, s.off, off);
                std::memcpy(s.mean, butt, sizeof(s.mean));
                std::memcpy(s.line, room, sizeof(s.line));
                s.have = true;
            } else {
                const float part = 1.0f - std::exp(-dt / kSpeedOver);
                float speed[3], turning[3];
                for (int i = 0; i < 3; ++i) {
                    speed[i] = (butt[i] - s.mean[i]) / kSpeedOver, s.mean[i] += (butt[i] - s.mean[i]) * part;
                    turning[i] = (room[i] - s.line[i]) / kSpeedOver, s.line[i] += (room[i] - s.line[i]) * part;
                }
                const float along = Dot(speed, room);
                const float across = std::sqrt(std::fmax(Dot(speed, speed) - along * along, 0.0f));
                const float wanted = 1.0f - std::fmax(steer::Smooth((across - kSlow) / (kFast - kSlow)),
                                                      steer::Smooth((std::sqrt(Dot(turning, turning)) - kTurnSlow) / (kTurnFast - kTurnSlow)));
                s.hold = wanted < s.hold ? std::fmax(wanted, s.hold - kLetGo * dt) : std::fmin(wanted, s.hold + kTakeUp * dt);
                const float follow = s.hold > 0.001f ? 1.0f - std::exp(-dt / (kFollow * s.hold)) : 1.0f;
                for (int i = 0; i < 3; ++i)
                    off[i] = (s.point[i] - butt[i]) * (1.0f - follow);
            }
            const float along = Dot(off, room);
            for (int i = 0; i < 3; ++i)
                off[i] -= room[i] * along;
            const float away = std::sqrt(Dot(off, off)), most = kLeash * s.hold;
            const float keep = away > most ? most / away : 1.0f;
            for (int i = 0; i < 3; ++i) {
                off[i] *= keep;
                s.point[i] = butt[i] + off[i];
                s.last[i] = butt[i];
            }
            BackTimes(in.turn, off, s.off);
            // From the point through the front hand: in the gun's own space, the turn that takes its line there.
            float to[3];
            for (int i = 0; i < 3; ++i)
                to[i] = line[i] * length - s.off[i];
            s.turn = Unit(to) ? steer::Arc(line, to) : steer::Quat{};
        }
    } else {
        s.have = false;  // (its turn and its place off the butt stay as they were)
    }
    // The weight: towards the whole of it at the shoulder in both hands, out otherwise; as it is through a moment's loss.
    if (!(in.coast && good && s.shouldered)) {
        const float step = dt / kEaseTime;
        s.weight = s.shouldered && two ? std::fmin(s.weight + step, 1.0f) : std::fmax(s.weight - step, 0.0f);
    }
    if (s.weight <= 0.0f && !two) {
        std::memset(s.off, 0, sizeof(s.off));
        s.turn = steer::Quat{};
        s.hold = 1.0f;
    }
    out.weight = steer::Smooth(s.weight) * (w.strength > 0.0f ? std::fmin(w.strength, 1.0f) : 0.0f);
    out.shouldered = s.shouldered;
    out.entered = s.shouldered && !was;
    out.left = was && !s.shouldered;
    if (out.weight > 0.0f) {
        out.turn = steer::Slerp(steer::Quat{}, s.turn, out.weight);
        out.degrees = steer::AngleOf(out.turn) / steer::kDegree;
        if (!std::isfinite(out.turn.x + out.turn.y + out.turn.z + out.turn.w)) {
            out.turn = steer::Quat{}, out.degrees = 0.0f;
            s = State{};
        }
    }
    return out;
}

// The recoil's climb this frame, a share of the gun's own.
inline float ClimbOf(const Words& w, const Out& o) {
    return w.strength > 0.0f ? 1.0f + (w.climb - 1.0f) * std::fmin(o.weight / std::fmin(w.strength, 1.0f), 1.0f) : 1.0f;
}

// ---- The words (weapon.txt): "stockhold 0/1 [strength 0-1] [climb 0-1.5] [reach, cm]", "stocklog 0/1" ----
// Taken out of the text (blanks in their place), so no other word is found inside them. A line that's gone is its default again. text: null is no file.
inline Words TakeLines(char* text) {
    Words w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char* at = line;
        while (*at == ' ' || *at == '\t')
            ++at;
        const bool hold = std::strncmp(at, "stockhold", 9) == 0, log = std::strncmp(at, "stocklog", 8) == 0;
        const char* rest = at + (hold ? 9 : 8);
        if ((hold || log) && (*rest == 0 || *rest == ' ' || *rest == '\t' || *rest == '\r' || *rest == '\n')) {
            char own[96] = {};  // (this line's alone)
            const size_t m = static_cast<size_t>(line + n - rest);
            std::memcpy(own, rest, m < sizeof(own) - 1 ? m : sizeof(own) - 1);
            // (Each number read by itself, a comma or anything else ending them.)
            float v[4] = {1.0f, kStrength, kClimb, kReach * 100.0f};
            char* p = own;
            for (float& x : v) {
                char* after = p;
                const float read = std::strtof(p, &after);
                if (after == p || !std::isfinite(read))
                    break;
                x = read, p = after;
            }
            if (hold) {
                w.on = v[0] != 0.0f;
                w.strength = std::fmin(std::fmax(v[1], 0.0f), 1.0f);
                w.climb = std::fmin(std::fmax(v[2], 0.0f), 1.5f);
                w.reach = std::fmin(std::fmax(v[3], 1.0f), 30.0f) * 0.01f;
            } else {
                w.log = v[0] != 0.0f;
            }
            std::memset(line, ' ', n);
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace stockhold
