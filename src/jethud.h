#pragma once
// A display's glass hung just ahead of the GAME's camera (Going Hunting's helmet display, a gun sight's glass), drawn for each eye where the game aims.
// Header only, no game calls and no log lines: src/jethuddraw.cpp runs it in the game, tools/jethudtest.cpp without it.
//
// The game hangs such a glass a few centimetres ahead of its own camera (the jet's helmet display: the mesh vehicles/common/cockpits/jethud_spjet_mesh,
// 0.15 m ahead; its vertices all lie 0.133 to 0.134 m from the camera, a piece of a sphere round it, 27 degrees to each side and 25 up and down). Drawn
// from the headset's eyes, which stand elsewhere, it is seen double (the eyes 6 cm apart, the glass 13 cm off), it swings as the game's camera sways
// against the head (8 cm to the side is about 28 degrees), and the 6 cm near plane cuts it. Drawn from the game camera's own place, with each eye's own turn and angle, it
// is seen by both eyes in the same direction: where the game has it, as far off as its target, like a real helmet sight. Only the eye's place changes, by
// Delta; the glass, its shader and its picture stay the game's.
//
//   Ring       the last builds of the two eye views (views.cpp): each eye's place, the game camera's, the eyes' middle.
//   Match      a draw's own build and eye, by the eye's place in the view constants it is drawn with: never "the last build" (the jet flies 3.5 m a frame).
//   Placement  where the drawn mesh is, from the constants of its own draw (its world matrix): what it hangs from, whatever build it came with.
//   Delta      how far the eye is to be moved for the glass: at infinity (the default), or at a depth.
//   Sane       whether that is a move to be made at all.
//   Upright    the turn about the aim's own line that stands the glass up for the head (the game's camera rolls with the jet, and trails it).
//   LayerFor   the HUD's flat layer as it stands in the world: which of its points an eye sees at a point of its picture.
// Nothing here knows the jet: distances, counts and limits come from the caller (the helmet display's own are named kVisor...).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace jethud {

inline float Dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length3(const float* a) { return std::sqrt(Dot3(a, a)); }
inline bool Finite3(const float* a) { return std::isfinite(a[0]) && std::isfinite(a[1]) && std::isfinite(a[2]); }

// ---- The builds ----
struct Build {
    float eye[2][3] = {};   // the two eye cameras' places in the world, as built
    float game[3] = {};     // the game camera's own, before the mod moved it
    float middle[3] = {};   // the eyes' middle
    float ahead[3] = {};    // where the game's camera looks (a unit vector), when known
    float fov = 0.0f;       // its angle top to bottom, radians (0: not known)
    bool haveAhead = false;
    float shown[3] = {};    // where the circle is drawn instead (jetcalm.h), when haveShown
    bool haveShown = false;
    bool scripted = false;  // the game's camera a scripted one (a cutscene's or a cockpit shot's): the glass may hang from another
    uint32_t serial = 0;    // counts the builds, from 1; 0: none
    uint64_t at = 0;        // milliseconds
};
struct Found {
    Build build;
    int eye = -1;        // 0 the first view's (the left), 1 the second's
    float off = 0.0f;    // metres between the draw's eye and the build's
};
// How near a draw's eye has to be to a build's: a millimetre, and what a float leaves of a place kilometres from the world's middle.
constexpr float kMatch = 0.001f;
inline float MatchWithin(const float eye[3], float tolerance) {
    const float most = std::max(std::fabs(eye[0]), std::max(std::fabs(eye[1]), std::fabs(eye[2])));
    return tolerance + 4.0f * most * 1.1920929e-7f;
}
class Ring {
public:
    static constexpr int kBuilds = 8;
    void Note(const Build& b) {
        builds_[next_] = b;
        builds_[next_].serial = ++serial_;
        next_ = (next_ + 1) % kBuilds;
    }
    void Clear() {
        for (Build& b : builds_)
            b.serial = 0;
    }
    uint32_t Serial() const { return serial_; }
    // The build and eye nearest the draw's eye, within the tolerance; of two alike (nothing moved between them) the newer. False: none (off: the nearest's
    // distance, -1 with no build at all).
    bool Match(const float eye[3], Found& out, float tolerance = kMatch) const {
        out = Found{};
        out.off = -1.0f;
        if (!Finite3(eye))
            return false;
        for (int k = 1; k <= kBuilds; ++k) {  // newest first
            const Build& b = builds_[(next_ - k + kBuilds) % kBuilds];
            if (!b.serial)
                continue;
            for (int e = 0; e < 2; ++e) {
                const float d[3] = {eye[0] - b.eye[e][0], eye[1] - b.eye[e][1], eye[2] - b.eye[e][2]};
                const float off = Length3(d);
                if (!std::isfinite(off) || (out.off >= 0.0f && off >= out.off))
                    continue;
                out.off = off;
                out.build = b;
                out.eye = e;
            }
        }
        if (out.eye >= 0 && out.off <= MatchWithin(eye, tolerance))
            return true;
        out.eye = -1;
        return false;
    }

private:
    Build builds_[kBuilds];
    int next_ = 0;
    uint32_t serial_ = 0;
};

// Where the game's camera looks, held through builds whose rows can't be read (the mod's own left in them): kept in the vehicle's own frame, so it turns with
// it. frame9: the vehicle's rows (right, up, back).
struct HeldAhead {
    float local[3] = {};
    bool have = false;
    void Fresh(const float* frame9, const float ahead[3]) {
        for (int r = 0; r < 3; ++r)
            local[r] = Dot3(frame9 + 3 * r, ahead);
        have = Finite3(local);
    }
    bool Get(const float* frame9, float out[3]) const {
        if (!have)
            return false;
        for (int i = 0; i < 3; ++i)
            out[i] = frame9[i] * local[0] + frame9[3 + i] * local[1] + frame9[6 + i] * local[2];
        return Finite3(out);
    }
};

// ---- The drawn mesh's own place ----
// A mesh of the game's drawn alone takes its world matrix from its draw's constants (every such vertex shader of the 4251 dumped 2026-11-05: $Globals
// worldMatrix at 0, three rows dotted with the vertex, then less the view constants' cameraPos at 320 and times crViewProjMatrix at 240): rows of rotation
// and place, the mesh's own axes its columns (x to the left, y up, z ahead, as the game models everything it hangs from a camera).
struct Placement {
    float at[3] = {};     // the mesh's origin in the world
    float ahead[3] = {};  // its z axis
    float up[3] = {};
    int offset = -1;      // where in the constants it was, in floats
};
inline bool ReadPlacement(const float* m, Placement& out) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(m[i]))
            return false;
    const float x[3] = {m[0], m[4], m[8]}, y[3] = {m[1], m[5], m[9]}, z[3] = {m[2], m[6], m[10]};
    if (std::fabs(Length3(x) - 1.0f) > 0.01f || std::fabs(Length3(y) - 1.0f) > 0.01f || std::fabs(Length3(z) - 1.0f) > 0.01f || std::fabs(Dot3(x, y)) > 0.01f ||
        std::fabs(Dot3(x, z)) > 0.01f || std::fabs(Dot3(y, z)) > 0.01f)
        return false;
    for (int i = 0; i < 3; ++i) {
        out.at[i] = m[4 * i + 3];
        out.ahead[i] = z[i];
        out.up[i] = y[i];
    }
    return true;
}
// The first such matrix among the constants (count floats, every 16 bytes) standing within most metres of near. nearest: how far off the nearest one of all
// was (-1: none read as a placement). False: none within.
inline bool FindPlacement(const float* f, int count, const float near3[3], float most, Placement& out, float& nearest) {
    nearest = -1.0f;
    for (int at = 0; at + 12 <= count; at += 4) {
        Placement p;
        if (!ReadPlacement(f + at, p))
            continue;
        const float d[3] = {p.at[0] - near3[0], p.at[1] - near3[1], p.at[2] - near3[2]};
        const float off = Length3(d);
        if (nearest < 0.0f || off < nearest)
            nearest = off;
        if (off <= most) {
            out = p;
            out.offset = at;
            nearest = off;
            return true;
        }
    }
    return false;
}
// The camera a glass hangs from: its origin less how far ahead of it the game hangs it.
inline void CameraOf(const Placement& p, float hung, float out[3]) {
    for (int i = 0; i < 3; ++i)
        out[i] = p.at[i] - p.ahead[i] * hung;
}

// ---- The move ----
// Where the eye goes for the glass: to the game camera's place, and from it
//   - towards its own side by the glass's distance over the depth wanted: both eyes then see it as far off as that (0, or not a number: at infinity, both
//     from the one place, the same pixels in both pictures);
//   - back from the glass, for it to be seen scale times its size (a readability test alone: what stands off its middle is then no longer on its target).
// eye, middle: this eye's place and the eyes' middle; camera: the place the glass hangs from; ahead: where the glass faces from it (used with a scale
// alone); near: the glass's distance from its camera (metres). out: what every point drawn is to be moved by for this eye (the eye's place less the place
// it is to see from): the eye stays, the glass comes to it.
inline void Delta(const float camera[3], const float eye[3], const float middle[3], const float ahead[3], float near_, float depth, float scale,
                  float out[3]) {
    const float s = std::isfinite(scale) && scale > 0.0f ? scale : 1.0f;
    const float side = std::isfinite(depth) && depth > 0.0f ? near_ / s / depth : 0.0f;
    const float back = near_ * (1.0f / s - 1.0f);
    for (int i = 0; i < 3; ++i)
        out[i] = eye[i] - (camera[i] - ahead[i] * back + (eye[i] - middle[i]) * side);
}
// A move to be made: finite, and no longer than most metres (the head's room in the cockpit, the camera's sway and half the eye distance together).
constexpr float kMostMove = 1.0f;
inline bool Sane(const float delta[3], float most = kMostMove) { return Finite3(delta) && Length3(delta) <= most; }
// The move as the 4x4 effects.h DrawMovedBy takes (rows, column vectors): a move alone, no turn.
inline void Translation(const float delta[3], float out[16]) {
    for (int i = 0; i < 16; ++i)
        out[i] = i % 5 == 0 ? 1.0f : 0.0f;
    out[3] = delta[0], out[7] = delta[1], out[11] = delta[2];
}
// The glass stood up for the head: the turn about the aim's own line (a line through the game camera's place, so the glass, a piece of a sphere round it,
// stays where it is and only its picture turns) that brings its up to the head's, both seen along that line. ahead, up: the glass's; wanted: the head's up.
// turn9: rows, for column vectors; degrees: how far, positive clockwise as seen from the camera. False (nothing to turn): the head looks along its own up.
inline bool Upright(const float ahead[3], const float up[3], const float wanted[3], float turn9[9], float& degrees) {
    degrees = 0.0f;
    for (int i = 0; i < 9; ++i)
        turn9[i] = i % 4 == 0 ? 1.0f : 0.0f;
    const float along = Dot3(wanted, ahead), own = Dot3(up, ahead);
    float w[3], u[3];
    for (int i = 0; i < 3; ++i)
        w[i] = wanted[i] - ahead[i] * along, u[i] = up[i] - ahead[i] * own;
    const float lw = Length3(w), lu = Length3(u);
    if (!(lw > 0.1f) || !(lu > 0.1f))
        return false;
    const float a[3] = {ahead[0], ahead[1], ahead[2]};
    const float cross[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
    const float angle = std::atan2(Dot3(a, cross), Dot3(u, w));
    if (!std::isfinite(angle))
        return false;
    const float c = std::cos(angle), s = std::sin(angle);
    const float skew[9] = {0, -a[2], a[1], a[2], 0, -a[0], -a[1], a[0], 0};
    for (int r = 0; r < 3; ++r)
        for (int k = 0; k < 3; ++k)
            turn9[3 * r + k] = (r == k ? c : 0.0f) + s * skew[3 * r + k] + (1.0f - c) * a[r] * a[k];
    degrees = angle * 57.2957795f;
    return true;
}
// The turn about the camera's place and then the move, as 4x4s: world for a point as it stands, relative for a point less the eye (crViewProjMatrix's: made
// from differences alone, a place kilometres out would leave a float a millimetre and the glass is 13 cm off).
inline void TurnAndMove(const float turn9[9], const float camera[3], const float eye[3], const float delta[3], float world[16], float relative[16]) {
    const float toEye[3] = {eye[0] - camera[0], eye[1] - camera[1], eye[2] - camera[2]};
    for (int r = 0; r < 3; ++r) {
        double at = double(camera[r]) + delta[r];
        for (int k = 0; k < 3; ++k) {
            world[4 * r + k] = relative[4 * r + k] = turn9[3 * r + k];
            at -= double(turn9[3 * r + k]) * camera[k];
        }
        world[4 * r + 3] = static_cast<float>(at);
        relative[4 * r + 3] = Dot3(turn9 + 3 * r, toEye) - toEye[r] + delta[r];
        world[12 + r] = relative[12 + r] = 0.0f;
    }
    world[15] = relative[15] = 1.0f;
}

// ---- The HUD's flat layer, stood in the world ----
// What the game marks on its flat screen (the target boxes) it places by its own camera: a mark at (x, y) of the layer (-1 to 1, up positive) is a target in
// the direction ahead + right x tanUp wide + up y tanUp of that camera. to9: takes a point of an eye's picture (x, y, 1; -1 to 1, up positive) to the layer's
// (x z, y z, z): in front of the game's camera where z > 0. view, proj: the eye's own (rows, column vectors); wide: the layer's width over its height.
inline bool LayerFor(const float view[16], const float proj[16], const float right[3], const float up[3], const float ahead[3], float tanUp, float wide,
                     float to9[9]) {
    const float w = proj[14];  // (-1: ahead is -z in the view; 1: z)
    if (!(std::fabs(w) > 0.5f) || !(std::fabs(proj[0]) > 1e-4f) || !(std::fabs(proj[5]) > 1e-4f) || !(tanUp > 1e-3f) || !(wide > 1e-3f))
        return false;
    // The view's direction for the picture's x, y at clip w 1: ((x - p2 z) / p0, (y - p6 z) / p5, z), z = 1 / w.
    const float z = 1.0f / w;
    const float m[9] = {1.0f / proj[0], 0, -proj[2] * z / proj[0], 0, 1.0f / proj[5], -proj[6] * z / proj[5], 0, 0, z};
    const float* const axes[3] = {right, up, ahead};
    const float per[3] = {1.0f / (tanUp * wide), 1.0f / tanUp, 1.0f};
    for (int r = 0; r < 3; ++r) {
        float inView[3];  // the axis in the view's own frame
        for (int i = 0; i < 3; ++i)
            inView[i] = Dot3(view + 4 * i, axes[r]);
        for (int k = 0; k < 3; ++k) {
            to9[3 * r + k] = per[r] * (inView[0] * m[k] + inView[1] * m[3 + k] + inView[2] * m[6 + k]);
            if (!std::isfinite(to9[3 * r + k]))
                return false;
        }
    }
    return true;
}
struct Layer {
    float to[2][9] = {};  // each eye's
};
constexpr float kLayerWide = 2.0f;      // the layer is laid out for the window, twice as wide as high (its square icons come 17 by 36 pixels in an eye's square)
constexpr float kGameFov = 65.0f / 57.2957795f;  // the game's camera in the seat, till a build says its own

// Where a direction stands in an eye's picture, for the log: degrees to the right and up of the picture's middle (rows9: the head's right, up, back).
inline bool InPicture(const float* rows9, const float direction[3], float& right, float& up) {
    const float x = Dot3(rows9, direction), y = Dot3(rows9 + 3, direction), z = -Dot3(rows9 + 6, direction);
    if (!(z > 1e-4f))
        return false;
    right = std::atan(x / z) * 57.2957795f, up = std::atan(y / z) * 57.2957795f;
    return true;
}

// ---- The helmet display of Going Hunting's jet ----
constexpr unsigned kVisorCount = 1536, kVisorStart = 0;  // its one draw
constexpr unsigned kVisorStride = 48, kVisorVertices = 1024;
constexpr float kVisorHung = 0.15f;    // metres ahead of its camera (the camera's MeshOffset)
constexpr float kVisorNear = 0.134f;   // metres from the camera to the glass itself (its vertices: 0.1327 to 0.1345)
constexpr float kVisorFarthest = 1.5f;   // metres between the mesh and the build's game camera: more, and it is another mesh
constexpr float kScriptedFarthest = 1.0f;  // ... in a scripted shot, whose camera isn't the seat's: only a glass hung at that very camera

// ---- What to look at of a draw: its vertices ----
struct Shape {
    unsigned stride = 0, bytes = 0;  // the first vertex stream's stride and its buffer's size
    bool dynamic = false;            // a buffer the game refills (particles, the HUD's own: their quads come 256 at a time, 1536 indices as well)
    bool triangles = false;          // a triangle list
};
inline bool VisorShape(const Shape& s) { return s.stride == kVisorStride && !s.dynamic && s.triangles && s.bytes >= kVisorStride * kVisorVertices; }

// ---- weapon.txt's words ----
struct Words {
    int on = 1;          // "jethud": 0 as the game draws it, 1 from the game camera's place for each eye; 2 the same by the view build's camera alone, the
                         // mesh's own place not read (a test)
    float depth = 0.0f;  // "jethuddepth": metres, 0 at infinity
    float scale = 1.0f;  // "jethudscale": its size (0.5 to 1.5): a readability test
    int log = 0;         // "jethudlog": 1 a line a second
    int boxes = 1;       // "jethudboxes": the target boxes on their targets; 2 as the game draws them, on the head's picture; 0 taken off, as before
    int roll = 1;        // "jethudroll": the glass upright for the head; 0 as the game's camera rolls it
    float boxScale = 1.0f, boxWide = kLayerWide;  // "jethudboxscale K [W]": the boxes' angles off the aim times K; the layer W times as wide as high
    int boxLag = 0;      // "jethudboxlag": the boxes by the game's camera of so many pictures ago
};
constexpr float kNearestDepth = 0.5f, kFarthestDepth = 100.0f;  // (eyefx.h's kNearestHud and kFarthestHud: the HUD's)
constexpr float kSmallest = 0.5f, kBiggest = 1.5f;
constexpr int kMostLag = 7;
inline Words Kept(Words w) {
    w.on = w.on < 0 ? 0 : std::min(w.on, 2);
    w.depth = std::isfinite(w.depth) && w.depth > 0.0f ? std::clamp(w.depth, kNearestDepth, kFarthestDepth) : 0.0f;
    w.scale = std::isfinite(w.scale) && w.scale > 0.0f ? std::clamp(w.scale, kSmallest, kBiggest) : 1.0f;
    w.log = w.log > 0 ? 1 : 0;
    w.boxes = w.boxes < 0 ? 0 : std::min(w.boxes, 2);
    w.roll = w.roll > 0 ? 1 : 0;
    w.boxScale = std::isfinite(w.boxScale) && w.boxScale > 0.0f ? std::clamp(w.boxScale, 0.3f, 3.0f) : 1.0f;
    w.boxWide = std::isfinite(w.boxWide) && w.boxWide > 0.0f ? std::clamp(w.boxWide, 0.5f, 4.0f) : kLayerWide;
    w.boxLag = std::clamp(w.boxLag, 0, kMostLag);
    return w;
}
// A line of weapon.txt: true when it is one of these words' (then w has it). A word alone: jethud, jethudlog, jethudroll and jethudboxes on,
// jethuddepth 2 m.
inline bool ReadLine(const char* line, Words& w) {
    const auto number = [line](const char* word, float alone, float& out) {
        const char* at = weaponwords::WordAt(line, word);
        if (!at)
            return false;
        out = alone;
        float v = 0.0f;
        const char* rest = at + std::strlen(word);
        while (*rest == ' ' || *rest == '\t')
            ++rest;
#ifdef _MSC_VER
        if (sscanf_s(rest, "%f", &v) == 1)
#else
        if (std::sscanf(rest, "%f", &v) == 1)
#endif
            out = v;
        return true;
    };
    float v = 0.0f;
    if (number("jethuddepth", 2.0f, v))
        w.depth = v;
    else if (number("jethudscale", 1.0f, v))
        w.scale = v;
    else if (number("jethudlog", 1.0f, v))
        w.log = v >= 1.0f ? 1 : 0;
    else if (number("jethudboxes", 1.0f, v))
        w.boxes = std::isfinite(v) ? static_cast<int>(std::clamp(v, 0.0f, 9.0f)) : 1;
    else if (number("jethudroll", 1.0f, v))
        w.roll = v >= 1.0f ? 1 : 0;
    else if (number("jethudboxlag", 1.0f, v))
        w.boxLag = std::isfinite(v) ? static_cast<int>(std::clamp(v, 0.0f, 9.0f)) : 0;
    else if (number("jethudboxscale", 1.0f, v)) {
        w.boxScale = v;
        float wide = kLayerWide;  // (the second number, when there)
        const char* rest = weaponwords::WordAt(line, "jethudboxscale") + std::strlen("jethudboxscale");
#ifdef _MSC_VER
        if (sscanf_s(rest, "%*f %f", &wide) != 1)
#else
        if (std::sscanf(rest, "%*f %f", &wide) != 1)
#endif
            wide = kLayerWide;
        w.boxWide = wide;
    }
    else if (number("jethud", 1.0f, v))
        w.on = std::isfinite(v) ? static_cast<int>(std::clamp(v, 0.0f, 9.0f)) : 1;
    else
        return false;
    return true;
}

}  // namespace jethud
