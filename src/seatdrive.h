#pragma once
// The gunner's first-person views while his vehicle drives (docs/research/mounted_gun.md 20.1; weapon.txt "turretsteady", on without its line).
//
// The game draws his arms in a space of their own, the world less an origin of whole metres near him (seatbody.h). When the drive has carried him a metre on,
// that origin doesn't leap: over one step of the simulation (a thirtieth of a second, two to three pictures at 72 a second) it goes from the old whole
// metre to the new one, the view's eye and the arms' bones alike. The game's own picture is right all the while; but a whole metre taken for it put
// the eye off by the part still missing, up to half a metre along that one axis, and both arms stood that far beside the gun they hold: one picture in five
// of a ride (measured in the film of 2026-12-23: 0.25, 0.67; 0.09, 0.53, 0.97; ... of a metre, always one axis of the world's at a time).
//
// So: the distance from the view's eye to its picture's own camera of the game's is the origin, metre whole or not (Space), on each axis it isn't whole on; the
// axes that are say the view is his.
//
// Pure (tools/turrettest.cpp d).

#include <cmath>
#include <cstdint>
#include <cstring>

#include "armszero.h"

namespace seatdrive {

constexpr double kWindow = 0.2;      // s: the speed's
constexpr double kMostSpeed = 45.0;  // m/s: faster is a jump (a load, a scene), not a drive
constexpr int kHistory = 40;
constexpr double kPause = 0.25;      // s without a build: begun afresh
constexpr double kDrives = 0.3;      // m/s
constexpr double kSurely = 2.5;      // m/s: no gun swung round on a standing vehicle carries its camera so fast
constexpr double kStill = 0.02;       // m off a whole metre: standing on it (15 to 19 mm at the most in 500 seconds of rides with no metre going over)
constexpr double kPart = 0.03;       // m off a whole metre: on its way to the next (the game's camera and the picture's are millimetres apart)
constexpr double kPartSlow = 0.09;   // ... two axes at once, slower than kSurely
constexpr double kStep = 1.0 / 30.0; // s: the simulation's
constexpr double kGive = 0.25;       // m: a picture's own time against the simulation's
constexpr double kOneWay = 0.5;      // m/s along an axis: the space goes his way there, never back

struct Drive {
    bool on = false;  // told each upload by skin.cpp (weapon.txt's word): without it seatbody.h as before
    // The builds' own places through the last moment, and the speed they make.
    struct At {
        uint32_t serial = 0;
        double at = 0.0, place[3] = {};
    } history[kHistory];
    int next = 0, kept = 0;
    double speed[3] = {};  // m/s, the world's
    // The arms' space's origin as his views told it last, for the picture built at at (0: none yet): the last of all, and the last whole on every axis.
    struct Last {
        double origin[3] = {}, at = 0.0;
    } told[2];
};

// A build as it comes (each once, by its serial): the vehicle's speed from the builds of the last kWindow.
inline void NoteBuild(Drive& d, uint32_t serial, double at, const double place[3]) {
    if (!serial || !(at > 0.0))
        return;
    const auto of = [&d](int back) -> Drive::At& { return d.history[(d.next - 1 - back + kHistory) % kHistory]; };
    if (d.kept && static_cast<int32_t>(serial - of(0).serial) <= 0)
        return;
    if (d.kept) {
        const Drive::At& was = of(0);
        double far2 = 0.0;
        for (int i = 0; i < 3; ++i)
            far2 += (place[i] - was.place[i]) * (place[i] - was.place[i]);
        const double most = 1.0 + kMostSpeed * (at - was.at);
        if (!(at > was.at) || at - was.at > kPause || !(far2 < most * most))
            d.kept = 0;  // (a load, a pause, another seat: begun afresh)
    }
    Drive::At& a = d.history[d.next];
    a.serial = serial, a.at = at;
    std::memcpy(a.place, place, sizeof(a.place));
    d.next = (d.next + 1) % kHistory;
    d.kept = d.kept < kHistory ? d.kept + 1 : kHistory;
    // Least squares through the window: the camera moves by the simulation's steps, two builds alone say nothing or twice as much.
    double n = 0.0, st = 0.0, stt = 0.0, sx[3] = {}, stx[3] = {};
    for (int k = 0; k < d.kept && at - of(k).at <= kWindow; ++k) {
        const double t = of(k).at - at;
        n += 1.0, st += t, stt += t * t;
        for (int i = 0; i < 3; ++i)
            sx[i] += of(k).place[i] - place[i], stx[i] += t * (of(k).place[i] - place[i]);
    }
    const double det = n * stt - st * st;
    for (int i = 0; i < 3; ++i) {
        d.speed[i] = n >= 3.0 && det > 1e-9 ? (n * stx[i] - st * sx[i]) / det : 0.0;
        if (!(std::fabs(d.speed[i]) <= kMostSpeed))
            d.speed[i] = 0.0;
    }
}
inline double Speed(const Drive& d) { return std::sqrt(d.speed[0] * d.speed[0] + d.speed[1] * d.speed[1] + d.speed[2] * d.speed[2]); }

// The arms' space in a view at eye, its picture's game camera at game (the world). origin: the space's own (whole on an axis where it stands); off: the most
// an axis that stands is off (m); going: how many axes are on their way. False: not to be told by it. One axis alone on its way with the two others whole is the
// space itself, at any speed: the gunner's camera hangs a metre behind the gun's pivot, and a gun turned on a standing tank carries it over a border as well
// (a swung gun's own lag, where there is any, leaves two axes at once). Two on their way: by the drive only.
inline bool Space(double speed, const double eye[3], const double game[3], double origin[3], double& off, int& going) {
    double d[3], r[3];
    int still = 0;
    for (int i = 0; i < 3; ++i) {
        d[i] = game[i] - eye[i];
        if (!std::isfinite(d[i]))
            return false;
        origin[i] = std::round(d[i]);
        r[i] = std::fabs(d[i] - origin[i]);
        still += r[i] < kStill;
    }
    const double part = still == 2 || speed > kSurely ? kPart : kPartSlow;
    off = 0.0;
    going = 0;
    for (int i = 0; i < 3; ++i)
        if (r[i] >= part)
            origin[i] = d[i], ++going;
        else
            off = std::fmax(off, r[i]);
    return going < 3 && (speed > kDrives || (still == 2 && going == 1));
}

// Whether an origin is his own: the space goes one whole metre along an axis in a step of the simulation (two past 30 m/s), the way he is carried, so since his last
// view told it it can't have gone further than that, nor back. Another man's view beside him gives one that is off by what lies between the two. One whole on every
// axis (whole) is asked against the last such alone, so another's taken for his once is over with his own next whole one.
// place: his picture's own camera (null: not asked): over the border of the band round the level's zero the space goes 20 m in such a step (armszero.h).
inline bool Follows(const Drive& d, const double origin[3], double at, bool whole, const double* place = nullptr) {
    const Drive::Last& last = d.told[whole];
    if (!(last.at > 0.0) || !(at > 0.0))
        return true;
    // (A whole one a metre on is his however soon it comes: the builds' times go to and fro by some milliseconds, the space's steps don't. Less than 25 ms after his last whole one it was
    // another man's by the time alone: 12 single pictures in 150 s of a ride left as the game made them, 2026-12-23.)
    const double steps = std::fmax(1.0, std::ceil(Speed(d) * kStep)), most = std::fmax(whole ? steps : 0.0, std::fabs(at - last.at) / kStep * steps) + kGive;
    for (int i = 0; i < 3; ++i) {
        if (place && armszero::OverBorder(last.origin[i], origin[i], place[i]))
            continue;
        const double gone = origin[i] - last.origin[i];
        if (!(gone <= (d.speed[i] < -kOneWay ? kGive : most)) || !(gone >= (d.speed[i] > kOneWay ? -kGive : -most)))
            return false;
    }
    return true;
}
// (The first is a whole one: nobody else's view but one whole metres off on every axis at once gives it.)
// place: as Follows': gone over the band's border between two whole ones, the last of those is taken along, or the next would be 20 m from it.
inline void Told(Drive& d, const double origin[3], double at, bool whole, const double* place = nullptr) {
    if (!whole && !(d.told[0].at > 0.0))
        return;
    for (int i = 0; place && !whole && i < 3; ++i)
        if (armszero::OverBorder(d.told[1].origin[i], origin[i], place[i]))
            d.told[1].origin[i] = std::round(origin[i]);
    for (int k = 0; k <= (whole ? 1 : 0); ++k)
        std::memcpy(d.told[k].origin, origin, sizeof(d.told[k].origin)), d.told[k].at = at;
}

}  // namespace seatdrive
