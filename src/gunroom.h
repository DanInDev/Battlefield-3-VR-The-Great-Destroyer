#pragma once
// The room at a mounted gun (the Humvee's M2, the Abrams' roof .50, the pick-up truck's; 2026-12-23): the walls of src/seatroom.h's rule there, made anew each picture, since the gun
// turns and tilts before the gunner. The hull under him is one wall, and each of the gun's two boxes (its receiver with the grips, its ammunition) one more: flat,
// through the box's nearest place to the head and square to the way there, so all of the box is behind it. Lean at the gun or crouch down behind it and
// the eyes stop 10 cm short of the metal, as at the jet's canopy; past it, where there is room, they go.
//
// The gun is told by the game's own camera: that is fixed on it (docs/research/mounted_gun.md R4: the same height and distance all round the circle), at the
// boxes' places below whatever way it turns; its shake and its lean aside (11 cm at the most) are in the boxes' breadth and in the walls' slowness.
// Everything is in the world's own axes from the gunner's eye, metres. Pure: tools/seatroomtest.cpp.

#include <algorithm>
#include <cmath>
#include <cstring>

#include "seatroom.h"

namespace gunroom {

struct Box {
    float lo[3], hi[3];  // from the game's camera: the gun's left, its up, ahead along it (metres)
};
constexpr int kBoxes = 2;
struct Gun {
    const char* name;    // for the log
    Box box[kBoxes];     // the receiver from its grips on with the barrel, and the ammunition's box with its belt
    float under;         // how far under the gunner's eye the hull is (metres), 5 cm taken off for a tipped vehicle
    // The hatch's open lid behind him (the tank's part 7: from 2.5 cm under his eye, 57 cm behind it, down to 71 under, 15 behind): all of it past the slanted
    // plane up, ahead (of the gun, level) at least `lid` metres from the eye, 3 cm taken off for a tipped vehicle. lid 0: none.
    float lidUp = 0.0f, lidAhead = 0.0f, lid = 0.0f;
};
// From the vehicles' own meshes with the camera's place in their files: the Humvee's part 31, the Abrams' part 26 and the rail tank's 15 (the same M2 on each:
// one set of boxes), the truck's parts 9 and 14.
inline constexpr Gun kHumvee{"the Humvee's gun", {{{-0.15f, -0.39f, 0.35f}, {0.17f, -0.11f, 1.90f}}, {{0.08f, -0.61f, 0.54f}, {0.59f, -0.19f, 1.20f}}}, 0.68f};
inline constexpr Gun kRoof{"the tank's roof gun", {{{-0.15f, -0.39f, 0.35f}, {0.17f, -0.11f, 1.90f}}, {{0.08f, -0.61f, 0.54f}, {0.59f, -0.19f, 1.20f}}}, 0.52f, -0.4384f, -0.8988f, 0.387f};
inline constexpr Gun kTruck{"the truck's gun", {{{-0.15f, -0.42f, 0.21f}, {0.15f, 0.01f, 1.85f}}, {{-0.55f, -0.36f, 0.48f}, {-0.10f, -0.02f, 0.82f}}}, 1.55f};
// Whose gun it is by its vehicle's mesh (roofgun::kMounts' names), null for one not measured: no room there, rather than another gun's.
inline const Gun* OfVehicle(const char* mesh) {
    if (!mesh)
        return nullptr;
    return std::strstr(mesh, "/m1abrams_") ? &kRoof : std::strstr(mesh, "/humveearmored_") ? &kHumvee : std::strstr(mesh, "/technicaltruck_") ? &kTruck : nullptr;
}
constexpr float kFarthest = 1.0f;  // the game's camera further than this from the gunner's eye isn't at his gun
constexpr float kSlow = 0.08f;     // seconds: the gun is followed over (a shot's shake)
constexpr float kNear = 0.16f;     // a wall is laid from this far before the box, where the head would have it (more than kLeast: laid a way aside, it turns gently)
constexpr float kCrawl = 1.0f;     // a hull no further than this under him: no head goes between it and the gun
constexpr float kEase = 0.12f;     // seconds: a room come or gone
constexpr float kBehind = 2.0f;    // from this far back along the gun the way in is looked along

struct State {
    bool have = false;
    float left[3] = {}, up[3] = {}, ahead[3] = {}, from[3] = {};  // the gun's own axes, and the game's camera from the eye
    bool ruled = false;     // the picture before had a room
    float ease[3] = {}, moved[3] = {};
};
struct Walls {
    seatroom::Wall wall[kBoxes + 7];
    seatroom::Room room;
};

// How far a place (the gun's own axes, from its camera) is from a box; at: the box's nearest place to it.
inline float Away(const Box& b, const float* p, float* at) {
    float sum = 0.0f;
    for (int i = 0; i < 3; ++i) {
        at[i] = std::clamp(p[i], b.lo[i], b.hi[i]);
        sum += (at[i] - p[i]) * (at[i] - p[i]);
    }
    return std::sqrt(sum);
}

// rows: the game's camera (right, up, back), three each; null: not the game's own this picture (the gun where it was last). from: the game's camera's place
// from the gunner's eye. want: the head's move from there.
//
// The wall before a box: from the head's own place, or, coming from behind along the gun, from the last place kNear short of the box; through the box's nearest
// place to it, square to the way there. All of the box is behind such a wall wherever it is laid from; laid from where the head is, it leaves the way past the
// gun open. The gun swung into the gunner's face pushes the picture's eyes back before it.
// False (no room: the move as it is) with a number that isn't one, or the camera elsewhere.
inline bool Make(State& s, const Gun& gun, const float* rows, const float* from, const float* want, float seconds, Walls& out) {
    using seatroom::Dot;
    float sum = 0.0f;
    if (!rows && !s.have)
        return false;
    for (int i = 0; rows && i < 9; ++i)
        sum += rows[i];
    for (int i = 0; i < 3; ++i)
        sum += from[i] + want[i];
    if (!std::isfinite(sum) || Dot(from, from) > kFarthest * kFarthest) {
        s.have = false;
        return false;
    }
    if (rows) {
        const float keep = s.have ? std::exp(-std::max(seconds, 0.0f) / kSlow) : 0.0f;
        for (int i = 0; i < 3; ++i) {
            s.up[i] = rows[3 + i] + (s.up[i] - rows[3 + i]) * keep;
            s.ahead[i] = -rows[6 + i] + (s.ahead[i] + rows[6 + i]) * keep;
            s.from[i] = from[i] + (s.from[i] - from[i]) * keep;
        }
        const float a = std::sqrt(Dot(s.ahead, s.ahead));
        const float lean = a > 0.1f ? Dot(s.up, s.ahead) / (a * a) : 0.0f;
        for (int i = 0; i < 3; ++i)
            s.up[i] -= s.ahead[i] * lean;
        const float u = std::sqrt(Dot(s.up, s.up));
        if (!(a > 0.1f) || !(u > 0.1f)) {  // (half round within a picture or two: afresh)
            s.have = false;
            return false;
        }
        for (int i = 0; i < 3; ++i)
            s.up[i] /= u, s.ahead[i] /= a;
        // (left: up x ahead, as the camera's rows have it)
        for (int i = 0; i < 3; ++i)
            s.left[i] = s.up[(i + 1) % 3] * s.ahead[(i + 2) % 3] - s.up[(i + 2) % 3] * s.ahead[(i + 1) % 3];
    }
    s.have = true;
    int n = 0;
    constexpr float kLeast = seatroom::kLeast, kSide = 1.0f;  // (further than any head's move)
    for (int k = 0; k < 3; ++k)
        for (const float sign : {1.0f, -1.0f}) {
            seatroom::Wall& w = out.wall[n++];
            w = {{0, 0, 0}, k == 1 && sign < 0.0f ? gun.under - kLeast : kSide};
            w.n[k] = sign;
        }
    const float eye[3] = {-Dot(s.from, s.left), -Dot(s.from, s.up), -Dot(s.from, s.ahead)};
    const float head[3] = {eye[0] + Dot(want, s.left), eye[1] + Dot(want, s.up), eye[2] + Dot(want, s.ahead)};
    float back[3] = {};
    for (int b = 0; b < kBoxes; ++b) {
        // (Over a near hull a head low down is met as one level with the box's foot: kept behind it, not under it.)
        float at[3], p[3] = {head[0], gun.under < kCrawl ? std::max(head[1], gun.box[b].lo[1]) : head[1], head[2] - kBehind};
        for (int i = 0; i < 32; ++i) {
            const float l = Away(gun.box[b], p, at), left = head[2] - p[2];
            if (l <= kNear + 0.0005f || left <= 0.0f)
                break;
            p[2] += std::min(l - kNear, left);
        }
        const float l = Away(gun.box[b], p, at);
        float in[3], to[3];
        for (int i = 0; i < 3; ++i)
            in[i] = (at[i] - p[i]) / l, to[i] = at[i] - eye[i];  // (l: kNear at the least, but for a gun two metres long before him)
        if (!(l > 0.01f))
            in[0] = in[1] = 0.0f, in[2] = 1.0f;
        seatroom::Wall& w = out.wall[n++];
        w.d = Dot(in, to) - kLeast;
        for (int i = 0; i < 3; ++i) {
            w.n[i] = s.left[i] * in[0] + s.up[i] * in[1] + s.ahead[i] * in[2];
            back[i] -= w.n[i];
        }
    }
    if (const float along = std::sqrt(s.ahead[0] * s.ahead[0] + s.ahead[2] * s.ahead[2]); gun.lid > 0.0f && along > 0.1f) {
        seatroom::Wall& w = out.wall[n++];
        w = {{s.ahead[0] / along * gun.lidAhead, gun.lidUp, s.ahead[2] / along * gun.lidAhead}, gun.lid - kLeast};
    }
    // A place well inside all of them: back from the gun as far as it takes.
    constexpr float kWell = 0.09f;  // (an eye's and its picture's corners' reach, and the soft way in)
    const float l = std::sqrt(Dot(back, back));
    float far_ = 0.05f;
    for (int i = 0; i < 3; ++i)
        back[i] = l > 0.1f ? back[i] / l : -s.ahead[i];
    for (int b = 6; b < 6 + kBoxes; ++b)
        if (const float rate = -Dot(out.wall[b].n, back); rate > 0.1f)
            far_ = std::max(far_, (kWell - out.wall[b].d) / rate);
    far_ = std::min(far_, kSide - kWell);
    out.room = {"the gunner's seat", {0, 0, 0}, {back[0] * far_, back[1] * far_, back[2] * far_}, out.wall, n};
    return true;
}

// The head's move at the gun as it goes into the picture (h.moved, from the gunner's eye). False: no room this picture (h.moved is the move as it is, eased
// there from the last one that had a room, never a leap).
inline bool Hold(State& s, const Gun& gun, const float* rows, const float* from, const seatroom::Eyes& eyes, const float* want, float seconds, Walls& walls, seatroom::Held& h) {
    const bool first = !s.have && !s.ruled;
    bool ruled = Make(s, gun, rows, from, want, seconds, walls);
    if (ruled) {
        // (Told from the room's middle, which is inside whatever the gun does; the gunner's own eye isn't with the gun in his face.)
        float move[3];
        for (int i = 0; i < 3; ++i)
            move[i] = want[i] - walls.room.middle[i];
        ruled = seatroom::Hold(walls.room, eyes, walls.room.middle, move, h);
        for (int i = 0; ruled && i < 3; ++i)
            h.moved[i] += walls.room.middle[i];
    }
    if (!ruled) {
        h = seatroom::Held{};
        for (int i = 0; i < 3; ++i)
            h.moved[i] = want[i];
    }
    const float keep = std::exp(-std::max(seconds, 0.0f) / kEase);
    for (int i = 0; i < 3; ++i) {
        if (first || !std::isfinite(h.moved[i]))
            s.ease[i] = 0.0f;
        else if (ruled != s.ruled)
            s.ease[i] = s.moved[i] - h.moved[i];
        s.ease[i] *= keep;
        h.moved[i] += s.ease[i];
        s.moved[i] = h.moved[i];
    }
    s.ruled = ruled;
    return ruled;
}

}  // namespace gunroom
