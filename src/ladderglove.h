#pragma once
// A hand round a ladder's bar, put exactly there as each picture is drawn (laddergrab.h; weapon.txt "ladderhands").
//
// The hands' step solves the arm for where the glove will about be: the room's way into the world it knows is the last picture's, and he climbs at up to
// 1.3 m/s (18 mm a picture at 72). The picture's own way from the world into this draw is known only here, so the glove is moved the rest of the way onto
// its place in the world, and its arm with it whole: a few millimetres, never a bend. More than kMost apart (a cut, another camera): left as it was.
//
// Pure, header only (tools/laddertest.cpp); src/skin.cpp's ToArms runs it.

#include <cmath>
#include <cstring>

namespace ladderglove {

constexpr float kMost = 0.30f;  // m

inline void Compose(const float a[12], const float b[12], float out[12]) {
    float m[12];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            m[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + (c == 3 ? a[r * 4 + 3] : 0.0f);
    std::memcpy(out, m, sizeof(m));
}
// A turn and a shift turned back (no scale).
inline void InvertRigid(const float m[12], float out[12]) {
    float n[12];
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            n[r * 4 + c] = m[c * 4 + r];
        n[r * 4 + 3] = -(m[r] * m[3] + m[4 + r] * m[7] + m[8 + r] * m[11]);
    }
    std::memcpy(out, n, sizeof(n));
}
// glove: as this draw has it. world: its place (about worldOrigin). drawnFromWorld: the world about seenOrigin into this draw. The move that puts it right.
inline bool Move(const float glove[12], const float world[12], const float worldOrigin[3], const float drawnFromWorld[12], const float seenOrigin[3], float move[12]) {
    float at[12], want[12], back[12];
    std::memcpy(at, world, sizeof(at));
    for (int i = 0; i < 3; ++i)
        at[i * 4 + 3] += worldOrigin[i] - seenOrigin[i];
    Compose(drawnFromWorld, at, want);
    const float d[3] = {want[3] - glove[3], want[7] - glove[7], want[11] - glove[11]};
    if (!(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] < kMost * kMost))
        return false;
    InvertRigid(glove, back);
    Compose(want, back, move);
    return true;
}
inline void Point(const float move[12], float p[3]) {
    const float q[3] = {p[0], p[1], p[2]};
    for (int i = 0; i < 3; ++i)
        p[i] = move[i * 4] * q[0] + move[i * 4 + 1] * q[1] + move[i * 4 + 2] * q[2] + move[i * 4 + 3];
}

// A draw's hands and arms (skin::HandTargets), all in this draw's space already.
template <class Targets>
void Put(Targets& t) {
    for (int side = 0; side < 2; ++side) {
        if (!t.onLadder[side] || !t.haveDrawnFromWorld)
            continue;
        float* glove = side == 0 ? t.leftPose : t.rightGlovePose;
        float move[12];
        if (!Move(glove, t.ladderGlove[side], t.ladderOrigin, t.drawnFromWorld, t.seenOrigin, move))
            continue;
        Compose(move, glove, glove);
        Point(move, side == 0 ? t.leftWrist : t.rightWrist);
        if (t.arm[side]) {
            for (float* bone : t.forearm[side])
                Compose(move, bone, bone);
            Point(move, t.fold[side]);
        }
        if (t.bareArm[side])
            for (float* bone : t.bareForearm[side])
                Compose(move, bone, bone);
    }
}

}  // namespace ladderglove
