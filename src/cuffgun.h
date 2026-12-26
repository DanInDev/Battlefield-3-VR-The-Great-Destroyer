#pragma once
// What's in the hands, as the open handcuff meets it (cuffswing.h's planes): the gun's own shape (gunshape.h) asked once a picture at the points the cuff and its
// chain touch with, where they were a picture ago, and a flat piece of it put there. Pure: cuffrun.cpp gives it the game's gun, tools/cufftest.cpp one of its own.

#include <cmath>

#include "cuffpart.h"
#include "cuffswing.h"

namespace cuffgun {

constexpr float kClose = 0.012f, kFar = 0.05f;  // m: further off it's no matter, deeper in it isn't believed (the hand's own bones in a shape's hollow)

// forearm: the right arm's bind space -> the room; gun: its own space -> the room; far(p, d): the distance alone, near(p, d, n): with the way out.
template <class Far, class Near>
int Planes(const cuffswing::Swing& swing, const float* forearm, const float* gun, Far&& far_, Near&& near_, cuffswing::Plane* planes) {
    if (!gun || !swing.Have() || !cuffpart::Rigid(gun))
        return 0;
    float eye[3], back[12];
    cuffpart::Apply(forearm, cuffpart::kEye, eye);
    cuffpart::Inverse(gun, back);
    cuffswing::V points[cuffswing::kPlanes];
    int count = 0, made = 0;
    swing.Points(points, count);
    for (int i = 0; i < count; ++i) {
        const float room[3] = {eye[0] + points[i].x, eye[1] + points[i].y, eye[2] + points[i].z};
        float p[3], d = 0.0f, n[3] = {};
        cuffpart::Apply(back, room, p);
        if (!far_(p, d) || !(d < kClose) || !(d > -kFar) || !near_(p, d, n))
            continue;
        const cuffswing::V out{gun[0] * n[0] + gun[1] * n[1] + gun[2] * n[2], gun[4] * n[0] + gun[5] * n[1] + gun[6] * n[2], gun[8] * n[0] + gun[9] * n[1] + gun[10] * n[2]};
        if (!(Dot(out, out) > 0.25f) || !std::isfinite(d))
            continue;
        const cuffswing::V way = Unit(out);
        planes[made++] = {points[i] - way * d, way, true};
    }
    return made;
}

// The train pistol, whose shape the mod has no file of: three boxes in its frame bone's own space (hands.cpp's pistolPose), by its mesh with its pieces home
// (build\mesh_11970_0): the slide with the frame under it, the grip with its magazine, the trigger's guard. As gunshape::Distance answers: true within 5 cm of it.
struct Box {
    float low[3], high[3];
};
inline constexpr Box kPistol[3] = {{{-0.0175f, 0.020f, -0.012f}, {0.0175f, 0.068f, 0.242f}}, {{-0.0190f, -0.084f, -0.012f}, {0.0190f, 0.022f, 0.058f}}, {{-0.0100f, -0.020f, 0.058f}, {0.0100f, 0.022f, 0.135f}}};
inline bool Pistol(const float* p, float& d, float* n = nullptr) {
    d = 1e9f;
    for (const Box& b : kPistol) {
        float o[3], in = -1e9f, out = 0.0f;
        int face = 0;
        for (int i = 0; i < 3; ++i) {
            const float under = b.low[i] - p[i], over = p[i] - b.high[i];
            const float past = under > over ? under : over;
            if (past > in)
                in = past, face = i;
            o[i] = past > 0.0f ? (under > over ? -past : past) : 0.0f;
            out += o[i] * o[i];
        }
        const float off = in > 0.0f ? std::sqrt(out) : in;
        if (!(off < d))
            continue;
        d = off;
        for (int i = 0; n && i < 3; ++i)
            n[i] = in > 0.0f ? o[i] / off : i != face ? 0.0f : b.low[i] - p[i] > p[i] - b.high[i] ? -1.0f : 1.0f;
    }
    return d < 0.05f;
}

}  // namespace cuffgun
