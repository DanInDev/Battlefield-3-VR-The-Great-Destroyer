#pragma once
// The gunner's arms' space where the level's zero is near (docs/research/mounted_gun.md 20.17; weapon.txt "turretzero", on without its line).
//
// The game draws a gunner's arms in the world less an origin of whole metres near him (seatbody.h): his eye is a metre or two from it, and a view whose eye is
// within 5 m of it was taken for one of his. But on an axis where he is within 20 m of the level's zero the game leaves that origin AT zero (0 where |p| < 20,
// else the whole metre under p: the origins of 7,764 seconds of 25 logs, 0 or 20 and more, never 1 to 19). His eye and his arms are up to 20 m from it there. On
// Thunder Run's highway the tank drives over z = 0, 62 to 70 seconds after he sits down, and for 2.6 s before it and 2.6 s after it no view was known for his, none
// was moved to its eye and no arm known for his own: both gloves stood where the game's one camera has them, 10 to 15 cm beside the handles, in every ride of
// 2026-12-23.
//
// So on such an axis a view of his may have its eye anywhere between the origin and its picture's own camera (over the band's border the space goes its 20 m in
// one step of the simulation, blended, as it goes a metre anywhere else: seatdrive.h), and his arms are known by that eye. The other axes tell him from the
// world's own cameras as ever; with all three so near (the middle of the level) his space IS the world, and a main view is told by standing at an eye of its build.
//
// Pure (tools/turrettest.cpp z).

#include <cmath>

namespace armszero {

constexpr double kBand = 20.0;     // m from the level's zero: the origin stays at it
constexpr double kBeside = 2.0;    // m: his own place, which the game goes by, against his camera's (a metre behind the gun's pivot) and a picture's drive
constexpr double kAtBorder = 3.0;  // m: the camera this near the band's border while the space goes over it

inline bool Near(double place) { return std::fabs(place) < kBand + kBeside; }
// A view's eye on one axis, its picture's own camera at place (the world): within reach of the space's origin, or that at the level's zero.
inline bool OnAxis(double eye, double place, double reach) {
    return std::fabs(eye) < reach || (Near(place) && eye > std::fmin(0.0, place) - kBeside && eye < std::fmax(0.0, place) + kBeside);
}
inline bool InArms(const double eye[3], const double place[3], double reach) {
    return OnAxis(eye[0], place[0], reach) && OnAxis(eye[1], place[1], reach) && OnAxis(eye[2], place[2], reach);
}
// The middle of the level: the space's origin is the world's own on every axis.
inline bool Middle(const double place[3]) { return Near(place[0]) && Near(place[1]) && Near(place[2]); }
// The space's origin going from was to now on an axis, his camera at place: over the band's border, the whole of it in one step.
inline bool OverBorder(double was, double now, double place) {
    if (!(std::fabs(std::fabs(place) - kBand) < kAtBorder))
        return false;
    const double side = place < 0.0 ? -1.0 : 1.0, a = was * side, b = now * side, most = kBand + kAtBorder + 1.0;
    return a > -kBeside && b > -kBeside && a < most && b < most && std::fmin(a, b) < kBand + 1.0;  // (the metre it leaves or comes to: 20, or -21)
}

}  // namespace armszero
