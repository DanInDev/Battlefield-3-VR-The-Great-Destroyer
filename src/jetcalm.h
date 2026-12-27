#pragma once
// The jet's back seat, the aiming circle calm (weapon.txt "jetcalm", on without a line; "jetcalm 0": as before).
//
// What the flight of 2026-12-22 showed (19:29 to 19:36, 279 seconds in the seat): with the head all but still (1 to 4 degrees a second, its own noise 0.02
// degrees a picture) the aim stood 0.3 to 0.6 degrees off the head in the middle case and 0.6 to 1.7 at worst, and counts went to the game all the time: one
// count of the mouse is 0.43 degrees, so the game's camera, and the circle with it, hopped about the head by whole counts. In fast turns it was 1.3 to 4 degrees
// behind, 7.7 at worst: a count shows 30 to 80 ms after it is sent.
//
// Three things, none of the game's own changed:
//   HeadStep   the head's direction in the jet with its tremble taken out: a low-pass whose cutoff rises with the head's own speed (a still head's is under
//              1 a second; at 100 degrees a second it is 40, 0.4 degrees behind).
//   Led        where the head will look when the counts sent now have shown (kLead), by its speed: what the counts are sent for (jetsteer.h's Step).
//   Shown      the circle drawn where the calm head looks as long as the game's own aim is within a band of it, else that much nearer to it than the game's: so
//              the hops of a count aren't seen, and the circle is never more than the band from where the game aims: kBand with the missiles chosen, kBandGun
//              with the cannon, which must hit where the circle is (a slow turn's hops show in it then, half as large at a still head: the count is what it is).
// Header only, no game and no Windows: tools/jetseattest.cpp flies it through the simulated back seat; src/mountseat.cpp steers by it, src/jethuddraw.cpp
// draws by it, src/fullcamrun.cpp reads the word.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>

#include "weaponwords.h"

namespace jetcalm {

inline std::atomic<int> g_on{1};  // weapon.txt "jetcalm"

inline bool Word(const char* line, int& on) {
    const char* at = weaponwords::WordAt(line, "jetcalm");
    if (!at)
        return false;
    int n = 1;
    on = sscanf_s(at + 7, "%d", &n) == 1 && n == 0 ? 0 : 1;
    return true;
}

constexpr double kSlowest = 0.7;     // a second: the cutoff of a still head's
constexpr double kFaster = 0.4;      // ... and so much more for each degree a second over kStill
constexpr double kStill = 2.0;       // degrees a second
constexpr double kSpeedCut = 1.5;    // a second: the cutoff the speed for that is read through (a tremble's own speed goes to and fro: it cancels)
constexpr double kLeadCut = 6.0;     // ... and the speed the lead is made by: quicker, a turn's stop must show at once
constexpr double kLeadFrom = 8.0;    // degrees a second: nothing led below
constexpr double kLead = 0.055;      // seconds: a count shows 28 to 78 ms after the build it was sent at
constexpr double kLeadMost = 9.0;    // degrees
constexpr double kPause = 0.25;      // seconds without a step: afresh
constexpr double kBand = 0.8;        // degrees, with the missiles chosen: they take a target within 2
constexpr double kBandGun = 0.22;    // ... with the cannon, or not known which: half a count of the mouse. A round forgives nothing (3 m at 800)
constexpr double kBandGoes = 1.5;    // degrees a second: from one to the other

// The weapon the player last chose in this seat (1 the cannon, 2 the missiles; 0 not known: the seat just taken, a checkpoint's load).
inline std::atomic<int> g_weapon{0};
inline double BandFor(int weapon) { return weapon == 2 ? kBand : kBandGun; }
inline void BandStep(double& band, double wanted, double dt) {
    const double most = kBandGoes * std::clamp(dt, 0.0, 0.1);
    band += std::clamp(wanted - band, -most, most);
}

struct Head {
    bool have = false;
    double at = 0.0;
    double last[2] = {}, calm[2] = {};    // yaw, pitch (degrees; the yaw going on round)
    double speed[2] = {}, quick[2] = {};  // degrees a second
};
inline double Part(double cutoff, double dt) { return 1.0 - std::exp(-6.283185307179586 * cutoff * dt); }
inline double Wrap(double d) { return d - 360.0 * std::floor((d + 180.0) / 360.0); }

inline void HeadStep(Head& h, double yaw, double pitch, double now) {
    if (!std::isfinite(yaw) || !std::isfinite(pitch))
        return;
    const double dt = now - h.at;
    if (!h.have || dt > kPause || dt < 0.0) {
        h = Head{};
        h.have = true;
        h.at = now;
        h.last[0] = h.calm[0] = yaw, h.last[1] = h.calm[1] = pitch;
        return;
    }
    if (!(dt > 1e-5))
        return;
    h.at = now;
    const double given[2] = {h.last[0] + Wrap(yaw - h.last[0]), pitch};
    double rate[2];
    for (int a = 0; a < 2; ++a) {
        rate[a] = (given[a] - h.last[a]) / dt;
        h.speed[a] += Part(kSpeedCut, dt) * (rate[a] - h.speed[a]);
        h.quick[a] += Part(kLeadCut, dt) * (rate[a] - h.quick[a]);
        h.last[a] = given[a];
    }
    // (Both axes by the one speed: the circle goes along the head's own way. The quicker of the two reads, so a turn's start isn't slept through.)
    const double slow = std::hypot(h.speed[0], h.speed[1]), quick = std::hypot(h.quick[0], h.quick[1]) - kLeadFrom;
    const double part = Part(kSlowest + kFaster * std::fmax(0.0, std::fmax(slow - kStill, quick)), dt);
    for (int a = 0; a < 2; ++a)
        h.calm[a] += part * (given[a] - h.calm[a]);
    const double round = 360.0 * std::floor((h.calm[0] + 180.0) / 360.0);
    h.calm[0] -= round, h.last[0] -= round;
}
// The head's direction in kLead's time: what the counts sent now are for.
inline void Led(const Head& h, double& yaw, double& pitch) {
    yaw = h.calm[0], pitch = h.calm[1];
    const double speed = std::hypot(h.quick[0], h.quick[1]);
    if (!(speed > kLeadFrom))
        return;
    const double by = std::fmin(kLeadMost, kLead * (speed - kLeadFrom)) / speed;
    yaw = Wrap(yaw + h.quick[0] * by);
    pitch = std::clamp(pitch + h.quick[1] * by, -89.0, 89.0);
}
// aim, head: unit directions in the jet's frame (or any one frame). out: where the circle is drawn.
inline void Shown(const float* aim, const float* head, float* out, double band = kBand) {
    const float c[3] = {aim[1] * head[2] - aim[2] * head[1], aim[2] * head[0] - aim[0] * head[2], aim[0] * head[1] - aim[1] * head[0]};
    const double s = std::sqrt(double(c[0]) * c[0] + double(c[1]) * c[1] + double(c[2]) * c[2]), k = double(aim[0]) * head[0] + double(aim[1]) * head[1] + double(aim[2]) * head[2];
    const double angle = std::atan2(s, k), most = band * 0.017453292519943295;
    const double t = angle > most ? most / angle : 1.0;  // (the way from the aim to the head)
    double l = 0.0, v[3];
    const double f = std::sin(angle);
    for (int i = 0; i < 3; ++i) {
        v[i] = f > 1e-5 ? (std::sin((1.0 - t) * angle) * aim[i] + std::sin(t * angle) * head[i]) / f : t >= 1.0 ? head[i] : aim[i];
        l += v[i] * v[i];
    }
    l = std::sqrt(l);
    for (int i = 0; i < 3; ++i)
        out[i] = static_cast<float>(v[i] / l);
}
// The turn that brings the direction from to the direction to (unit), put before turn9's (rows, column vectors).
inline void Swing(const float* from, const float* to, float* turn9) {
    const double c = double(from[0]) * to[0] + double(from[1]) * to[1] + double(from[2]) * to[2];
    if (!(c > 0.5))
        return;  // (never so far: another build's)
    const double v[3] = {double(from[1]) * to[2] - double(from[2]) * to[1], double(from[2]) * to[0] - double(from[0]) * to[2], double(from[0]) * to[1] - double(from[1]) * to[0]};
    const double skew[9] = {0, -v[2], v[1], v[2], 0, -v[0], -v[1], v[0], 0}, n = 1.0 / (1.0 + c);
    double r[9];
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 3; ++k)
            r[3 * i + k] = (i == k ? 1.0 - n * (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) : 0.0) + skew[3 * i + k] + n * v[i] * v[k];
    float was[9];
    for (int i = 0; i < 9; ++i)
        was[i] = turn9[i];
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 3; ++k)
            turn9[3 * i + k] = static_cast<float>(r[3 * i] * was[k] + r[3 * i + 1] * was[3 + k] + r[3 * i + 2] * was[6 + k]);
}

}  // namespace jetcalm
