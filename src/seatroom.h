#pragma once
// The head never through the glass: the room a seat leaves the eyes, measured from the vehicle's own mesh, and the one rule that keeps them in it.
//
// In the jet's back seat the canopy's glass is 15 cm over the seat's eye (1.62 m up in the jet, the eye at 1.47), and the head's place in the room moved the eye
// 20 cm one to one and up to 30 in every direction, whatever was there: looking up at the canopy the glass was cut open, and raised in the chair the eye was
// out of the jet (2026-12-22).
//
// A room (Room) is a few flat walls about the seat's eye, in the vehicle's own frame (the mesh's: x, y up, z the nose), each at least kLeast from all of the
// mesh behind it: whatever lies inside all of them is that far from every triangle there is. They are laid by tools/seatroommake.cpp from the game's own
// mesh (seatroomtables.h; docs/research/seat-rooms.md), and there is no gap between them: each triangle near the seat is behind one of them whole.
//
// The rule (Hold): the head's place, and if that isn't inside, the nearest place that is. So the eye goes with the head one to one till near the walls, only
// the part of the move that goes into a wall is taken (pressed up against the glass he leans and turns as ever), and rising further the vehicle goes along
// with him. Under a canopy lower counts as nearer than aside (kDown): it is round, and by the plain nearest place a head pressed up under its top stood still there
// sideways as well (2 cm let through of a lean of 8); now it leans, and goes under the glass as it comes down (7 of the 8). It is a plain function of where
// the head is, nothing kept from the frame before: the head back, the picture is back, no drift. And as the walls have no hollow between them the nearest
// place never leaps: a millimetre of the head is a millimetre and a half of the picture at the most, wherever he is.
//   Softly: the walls are asked at kLevels depths over kSoft and the answers' middle taken, so the head slows over that way in place of a knock.
//   Both eyes are asked, each at its own place, and the near plane with them: the picture is cut open where something is nearer than that flat piece 6 cm
//   ahead of the eye (it stays there), and its corners are 12.7 cm from the eye in a picture 106 degrees wide each way: with a corner of the view on the glass
//   10 cm isn't enough. So the four corners of each eye's piece stay in front of the glass too, as the head is turned (kCorner past the walls at the most).
//
// Header only, free of the game: tools/seatroomtest.cpp.

#include <algorithm>
#include <cmath>

namespace seatroom {

constexpr float kLeast = 0.10f;   // metres from the eye to the nearest glass, metal or cloth, at the least
constexpr float kSoft = 0.024f;   // the last of the way in, slower and slower
constexpr int kLevels = 8;
constexpr float kDown = 0.4f;     // under a canopy a way down counts this much of one sideways or ahead (Room::down)
constexpr float kCorner = 0.095f; // how far past the walls the near plane's corners may be: 5 mm from the nearest thing behind them
constexpr int kMostWalls = 40;

struct Wall {
    float n[3], d;  // a place p is inside: n . p <= d (n unit, outward; metres)
};
struct Room {
    const char* name;  // for the log
    float seat[3];     // the seat's own eye in the vehicle's frame (metres)
    float middle[3];   // the place furthest from the walls near it: always inside, however the head is turned
    const Wall* walls;
    int count;
    float down = 1.0f;  // kDown under a canopy; elsewhere the plain nearest (by kDown leaning back at the tank's sight lifted him 1.3 cm for each)
};

inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// How far inside the walls a place is (metres; less than 0: past one).
inline float Inside(const Room& r, const float* at) {
    float least = 1e9f;
    for (int i = 0; i < r.count; ++i)
        least = std::min(least, r.walls[i].d - Dot(r.walls[i].n, at));
    return least;
}

// The nearest place to x inside all of the walls w (count of them; there is one: Hold keeps the middle inside). Wall after wall: where the answer so far is
// past the next one, the answer lies on it (Seidel), on it the same with lines, on a line with points.
inline void Nearest(const Wall* w, int count, const float* x, float* p) {
    constexpr float kOn = 1e-6f;
    const auto past = [&](int i, const float* at) { return Dot(w[i].n, at) > w[i].d + kOn; };
    for (int i = 0; i < 3; ++i)
        p[i] = x[i];
    for (int a = 0; a < count; ++a) {
        if (!past(a, p))
            continue;
        const float off = Dot(w[a].n, x) - w[a].d;
        for (int i = 0; i < 3; ++i)
            p[i] = x[i] - w[a].n[i] * off;
        for (int b = 0; b < a; ++b) {
            if (!past(b, p))
                continue;
            // The line both are met in: a place on it nearest to x, and its way.
            const float c = Dot(w[a].n, w[b].n), s2 = 1.0f - c * c;
            if (s2 < 1e-6f)
                continue;
            const float oa = Dot(w[a].n, x) - w[a].d, ob = Dot(w[b].n, x) - w[b].d;
            const float ta = (oa - c * ob) / s2, tb = (ob - c * oa) / s2;
            float q[3], way[3];
            for (int i = 0; i < 3; ++i)
                q[i] = x[i] - w[a].n[i] * ta - w[b].n[i] * tb;
            way[0] = w[a].n[1] * w[b].n[2] - w[a].n[2] * w[b].n[1];
            way[1] = w[a].n[2] * w[b].n[0] - w[a].n[0] * w[b].n[2];
            way[2] = w[a].n[0] * w[b].n[1] - w[a].n[1] * w[b].n[0];
            float lo = -1e9f, hi = 1e9f;
            for (int k = 0; k < b; ++k) {
                const float g = Dot(w[k].n, way), room = w[k].d - Dot(w[k].n, q);
                if (g > 1e-7f)
                    hi = std::min(hi, room / g);
                else if (g < -1e-7f)
                    lo = std::max(lo, room / g);
            }
            const float t = lo > hi ? 0.5f * (lo + hi) : std::clamp(0.0f, lo, hi);
            for (int i = 0; i < 3; ++i)
                p[i] = q[i] + way[i] * t;
        }
    }
}

// The eyes: where each is from the head's middle along the head's right, the head's axes in the vehicle's frame, and the picture's window.
struct Eyes {
    float along[2] = {-0.032f, 0.032f};
    float right[3] = {1, 0, 0}, up[3] = {0, 1, 0}, ahead[3] = {0, 0, 1};
    float tanAcross = 1.33f, tanUp = 1.33f;  // of half the picture's angle each way
    float nearPlane = 0.06f;
};
// How far the eyes and their near planes' corners stand out from the head's middle towards a wall (n), the corners let kCorner past it.
inline float Reach(const Eyes& e, const float* n) {
    const float r = Dot(e.right, n), eye = std::max(e.along[0] * r, e.along[1] * r);
    const float corner = e.nearPlane * (Dot(e.ahead, n) + std::fabs(r) * e.tanAcross + std::fabs(Dot(e.up, n)) * e.tanUp);
    return eye + std::max(0.0f, corner - kCorner);
}

struct Held {
    float moved[3] = {};  // the head's middle as it goes into the picture, from `seat` (metres, the vehicle's frame)
    float taken = 0.0f;   // how much of the move wasn't let through
    float inside = 0.0f;  // how far the eyes are inside the walls then
};
// The head's middle at seat + move (the vehicle's frame, metres): let through as far as the room goes. seat: the picture's eye with the head at rest. A seat
// outside the room (no such seat), or a number that isn't one: the move as it is, false.
inline bool Hold(const Room& r, const Eyes& e, const float* seat, const float* move, Held& out) {
    out = Held{};
    for (int i = 0; i < 3; ++i)
        out.moved[i] = move[i];
    const float want[3] = {seat[0] + move[0], seat[1] + move[1], seat[2] + move[2]};
    float sum = e.along[0] + e.along[1] + e.nearPlane * (e.tanAcross + e.tanUp);
    for (int i = 0; i < 3; ++i)
        sum += want[i] + e.right[i] + e.up[i] + e.ahead[i];
    if (!std::isfinite(sum) || r.count > kMostWalls || !(Inside(r, seat) > 0.0f))
        return false;
    // The walls as this head meets them. (Never past the room's middle: turned any way, there is always a place.)
    Wall w[kMostWalls];
    float least[kMostWalls], room = 1e9f;
    for (int i = 0; i < r.count; ++i) {
        w[i] = r.walls[i];
        w[i].d -= Reach(e, w[i].n);
        least[i] = Dot(w[i].n, r.middle) + 0.002f;
        room = std::min(room, w[i].d - Dot(w[i].n, want));
    }
    out.inside = room;
    if (room >= kSoft)
        return true;
    float at[3] = {};
    for (int l = 0; l < kLevels; ++l) {
        Wall in[kMostWalls];
        for (int i = 0; i < r.count; ++i) {
            // (In a space r.down as high: the nearest place there.)
            const float n[3] = {w[i].n[0], w[i].n[1] / r.down, w[i].n[2]}, one = 1.0f / std::sqrt(Dot(n, n));
            in[i] = {{n[0] * one, n[1] * one, n[2] * one}, std::max(w[i].d - kSoft * (static_cast<float>(l) + 0.5f) / kLevels, least[i]) * one};
        }
        const float flat[3] = {want[0], want[1] * r.down, want[2]};
        float p[3];
        Nearest(in, r.count, flat, p);
        at[0] += p[0] / kLevels, at[1] += p[1] / r.down / kLevels, at[2] += p[2] / kLevels;
    }
    float off = 0.0f;
    out.inside = 1e9f;
    for (int i = 0; i < 3; ++i) {
        out.moved[i] = at[i] - seat[i];
        off += (at[i] - want[i]) * (at[i] - want[i]);
    }
    for (int i = 0; i < r.count; ++i)
        out.inside = std::min(out.inside, w[i].d - Dot(w[i].n, at));
    out.taken = std::sqrt(off);
    return true;
}

}  // namespace seatroom
