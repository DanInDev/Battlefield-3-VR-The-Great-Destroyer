#pragma once
// Each eye's picture as its own lens needs it (the owner, 2026-12-26: "Yeah can we FIX those black edges", "no shortcuts, like an ACTUAL fix", "make sure you're
// not STRETCHING out the picture or painting borders").
//
// Every eye used to get the same picture, 105.9 degrees across and high with straight ahead in its middle. No lens is like that: it shows more to its outer
// side and downward than inward and up (a Quest 3's left eye 54 degrees left, 40 right, 44 up, 55 down; a Steam Frame's 59, 50, 49, 60), so a black strip was left at
// the outer side and the bottom while the picture reached past the lens on the others. Now the game's own camera is given the window that eye looks through: moved
// outward and down as the headset says (views.cpp's off-centre windows, in use for the Pimax since 2026-12-17), and as wide as the lens needs, at the same
// pixels for each degree. Nothing is stretched and nothing is filled in: the game draws more of the world.
//
// The numbers alone, no call of the game's, of Direct3D's or of OpenXR's: tools/lensfittest.cpp. lensfitrun.cpp is what uses them.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "offcentre.h"

namespace lensfit {

constexpr bool kOnByDefault = true;     // no "lensfit" line in weapon.txt; "lensfit 0" the picture as it was
constexpr float kSpare = 1.04f;         // this much more than the lens shows, a degree or so at each side: a head that turns while a picture is on its way still finds picture there
constexpr float kMostTangent = 3.6f;    // the widest a picture gets (122 degrees): a flat picture's far sides cost ever more pixels for ever less to see
constexpr float kMostMore = 1.15f;      // at most this many times the pixels across that RESOLUTION asks for (a third more to draw), and never more than kMostPixels:
constexpr int kMostPixels = 3584;       // past either the picture is as wide all the same, a little less sharp (a Pimax 8KX would have had 85 % more to draw)
constexpr int kWhole = 32;              // sizes in whole steps of this: the game halves its pictures five times and lights them in squares of 16
constexpr float kApart = 0.0044f;       // eyes turned apart by less (a quarter of a degree): one direction, as they come
constexpr float kChanged = 0.004f;      // a need that differs by less than this share is the same one: no new picture for a headset's last digits

// weapon.txt's line "lensfit 0|1 [0|1]": whether the pictures are fitted, and the dark rim with them (the second number, 1 with none).
struct Words {
    bool on = kOnByDefault, rim = true, whole = true;  // whole: what lies over an eye's whole picture (blood, drops, dirt, the sun's flares) about straight ahead, in any off-centre picture
};
// Whether a line (up to its end) is that one; its numbers into out. A line that says neither 0 nor 1 leaves out as it is.
inline bool WordOf(const char* line, Words* out) {
    while (line && (*line == ' ' || *line == '\t'))
        ++line;
    constexpr char kWord[] = "lensfit";
    constexpr size_t kLong = sizeof(kWord) - 1;
    if (!line || std::strncmp(line, kWord, kLong) != 0 || !(line[kLong] == ' ' || line[kLong] == '\t' || line[kLong] == '\r' || line[kLong] == '\n' || !line[kLong]))
        return false;
    bool* const into[3] = {out ? &out->on : nullptr, out ? &out->rim : nullptr, out ? &out->whole : nullptr};
    const char* at = line + kLong;
    for (bool* b : into) {
        while (*at == ' ' || *at == '\t')
            ++at;
        if (*at != '0' && *at != '1')
            break;
        if (b)
            *b = *at == '1';
        ++at;
    }
    return true;
}
inline Words Read(const char* text) {
    Words w;
    for (const char* line = text; line && *line;) {
        WordOf(line, &w);
        const char* next = std::strchr(line, '\n');
        line = next ? next + 1 : nullptr;
    }
    return w;
}

// One eye as OpenXR gives it: the angles of its field (radians; left and down negative) and its turn (x y z w).
struct Eye {
    float left = 0.0f, right = 0.0f, up = 0.0f, down = 0.0f;
    float turn[4] = {0.0f, 0.0f, 0.0f, 1.0f};
};
// How far an eye sees from straight ahead of the head: tangents, all of them positive.
struct Sides {
    float left = 0.0f, right = 0.0f, up = 0.0f, down = 0.0f;
};

namespace detail {
inline bool Sane(const Eye& e) {
    const float a[8] = {e.left, e.right, e.up, e.down, e.turn[0], e.turn[1], e.turn[2], e.turn[3]};
    for (float v : a)
        if (!std::isfinite(v))
            return false;
    const float n = e.turn[0] * e.turn[0] + e.turn[1] * e.turn[1] + e.turn[2] * e.turn[2] + e.turn[3] * e.turn[3];
    const float least = 0.17f, most = 1.5f;  // about 10 to 86 degrees each way
    return n > 0.5f && n < 2.0f && -e.left > least && -e.left < most && e.right > least && e.right < most && e.up > least && e.up < most && -e.down > least && -e.down < most;
}
// a's turn taken off b's: conj(a) b.
inline void Between(const float a[4], const float b[4], float out[4]) {
    const float x = -a[0], y = -a[1], z = -a[2], w = a[3];
    out[0] = w * b[0] + x * b[3] + y * b[2] - z * b[1];
    out[1] = w * b[1] - x * b[2] + y * b[3] + z * b[0];
    out[2] = w * b[2] + x * b[1] - y * b[0] + z * b[3];
    out[3] = w * b[3] - x * b[0] - y * b[1] - z * b[2];
}
inline void Turned(const float q[4], const float v[3], float out[3]) {
    const float tx = 2.0f * (q[1] * v[2] - q[2] * v[1]), ty = 2.0f * (q[2] * v[0] - q[0] * v[2]), tz = 2.0f * (q[0] * v[1] - q[1] * v[0]);
    out[0] = v[0] + q[3] * tx + q[1] * tz - q[2] * ty;
    out[1] = v[1] + q[3] * ty + q[2] * tx - q[0] * tz;
    out[2] = v[2] + q[3] * tz + q[0] * ty - q[1] * tx;
}
}  // namespace detail

// How far two turns are apart, in radians.
inline float Apart(const float a[4], const float b[4]) {
    float d[4];
    detail::Between(a, b, d);
    return 2.0f * std::atan2(std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), std::fabs(d[3]));
}

// Where the head faces: the middle of its two eyes' turns. Most headsets' eyes look the same way, and it is the left one's to the bit; a Valve Index's are turned
// 5 degrees outward each (some Pimax's 10), and the left one's own turn, which both pictures were drawn with, is that far to the left of the head's: the right
// eye's picture ended 11 degrees short of its lens, and straight ahead was 5 degrees off. True: they are apart, and out is neither's.
inline bool Head(const float left[4], const float right[4], float out[4]) {
    std::memcpy(out, left, 4 * sizeof(float));
    const float apart = Apart(left, right);
    if (!(apart > kApart) || !(apart < 1.0f))
        return false;
    const float dot = left[0] * right[0] + left[1] * right[1] + left[2] * right[2] + left[3] * right[3], s = dot < 0.0f ? -1.0f : 1.0f;
    float m[4], n = 0.0f;
    for (int i = 0; i < 4; ++i)
        m[i] = left[i] + s * right[i], n += m[i] * m[i];
    if (!(n > 0.1f))
        return false;
    for (int i = 0; i < 4; ++i)
        out[i] = m[i] / std::sqrt(n);
    return true;
}

// How far this eye sees from the head's straight ahead. An eye turned with the head sees its own field's sides. One turned outward sees its field's outline from there:
// that outline taken with its corners rounded (a lens shows none of them: the squared-off field of an Index would ask for 117 degrees up and down for corners nobody
// sees), walked round in small steps.
inline bool SidesOf(const Eye& eye, const float head[4], Sides& out) {
    out = {};
    if (!detail::Sane(eye))
        return false;
    const float l = std::tan(-eye.left), r = std::tan(eye.right), u = std::tan(eye.up), d = std::tan(-eye.down);
    float turn[4];
    detail::Between(head, eye.turn, turn);
    if (!(Apart(head, eye.turn) > 0.5f * kApart)) {
        out = {l, r, u, d};
        return true;
    }
    constexpr int kSteps = 96;
    for (int i = 0; i < kSteps; ++i) {
        const float a = 6.28318531f * static_cast<float>(i) / kSteps, c = std::cos(a), s = std::sin(a);
        // On |x|^3 + |y|^3 = 1: past the middle of each side by nothing, short of each corner by a fifth.
        const float k = 1.0f / std::cbrt(std::fabs(c * c * c) + std::fabs(s * s * s));
        const float at[3] = {k * c * (c < 0.0f ? l : r), k * s * (s < 0.0f ? d : u), -1.0f};
        float v[3];
        detail::Turned(turn, at, v);
        const float ahead = std::max(-v[2], 0.07f);  // (past 86 degrees: as far as that)
        out.left = std::max(out.left, -v[0] / ahead), out.right = std::max(out.right, v[0] / ahead);
        out.up = std::max(out.up, v[1] / ahead), out.down = std::max(out.down, -v[1] / ahead);
    }
    return out.left > 0.1f && out.right > 0.1f && out.up > 0.1f && out.down > 0.1f;
}

// What the picture has to be: each eye's window moved outward and down by these shares of its width and height (views.cpp), this many tangents across and high, drawn with
// this angle at this many pixels.
struct Fit {
    float outward = 0.0f, down = 0.0f;
    float tangent = 0.0f, fov = 0.0f;  // (the whole width; radians)
    int size = 0;
    bool wider = false;   // more than the picture it starts from
    bool short_ = false;  // a headset wider than kMostTangent: a little black stays at its far sides
};

// base pixels at sharp pixels for each unit of the tangent: the picture as RESOLUTION has it (2400 at 906.2: 105.9 degrees). It is never made narrower or smaller than
// that: a lens that needs less has that much more round it to turn the head in. asked: a size the player made smaller by hand, for speed: never made bigger or wider either,
// only moved to where the lens looks (which costs nothing).
inline bool For(const Sides& left, const Sides& right, int base, float sharp, Fit& out, bool asked = false) {
    out = {};
    if (base < 256 || base > 8192 || !(sharp >= 100.0f) || !(sharp < 10000.0f))
        return false;
    const Sides* eyes[2] = {&left, &right};
    float need = 0.0f;
    for (const Sides* s : eyes) {
        const float all[4] = {s->left, s->right, s->up, s->down};
        for (float v : all)
            if (!(v > 0.1f && v < 15.0f))
                return false;
        need = std::max({need, s->left + s->right, s->up + s->down});
    }
    const float had = static_cast<float>(base) / sharp;
    need *= kSpare;
    out.outward = 0.5f * (-offcentre::MiddleShare(left.left, left.right) + offcentre::MiddleShare(right.left, right.right));
    out.down = -0.5f * (offcentre::MiddleShare(left.down, left.up) + offcentre::MiddleShare(right.down, right.up));
    out.tangent = had;
    out.size = base;
    if (asked) {
        out.short_ = need > had * kSpare;  // (the lens shows more than that: black there, as the player chose)
    } else if (need > had * (1.0f + kChanged)) {
        const float most = std::max(kMostTangent, had);
        out.short_ = need > most;
        const float wide = std::min(need, most);
        const int cap = std::min(static_cast<int>(kMostMore * static_cast<float>(base)) / kWhole * kWhole, kMostPixels);
        out.size = std::max(base, std::min(kWhole * static_cast<int>(std::ceil(wide * sharp / kWhole)), cap));
        out.tangent = std::max(wide, static_cast<float>(out.size) / sharp);  // (whole steps at the same sharpness; at the most pixels, the width asked)
        out.wider = true;
    }
    out.fov = 2.0f * std::atan(0.5f * out.tangent);
    return true;
}

// Whether a fit is another one than the last (a headset's angles move in their last digits from one frame to the next; its eyes' distance turned by hand moves them more).
inline bool Differs(const Fit& a, const Fit& b) {
    return a.size != b.size || std::fabs(a.tangent - b.tangent) > kChanged * std::max(a.tangent, 0.1f) || std::fabs(a.outward - b.outward) > kChanged || std::fabs(a.down - b.down) > kChanged;
}

// ---- The headset as last seen, kept beside the settings, so the next start draws the right size from its first picture on ----
// One line: "field <8 numbers> <name>": the left eye's sides, then the right's (tangents).
inline int Write(char* out, size_t room, const Sides& l, const Sides& r, const char* name) {
    return std::snprintf(out, room, "field %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.4f %.60s\r\n", l.left, l.right, l.up, l.down, r.left, r.right, r.up, r.down, name && *name ? name : "?");
}
inline bool Parse(const char* text, Sides& l, Sides& r) {
    const char* at = text ? std::strstr(text, "field ") : nullptr;
    Sides a, b;
    if (!at || std::sscanf(at, "field %f %f %f %f %f %f %f %f", &a.left, &a.right, &a.up, &a.down, &b.left, &b.right, &b.up, &b.down) != 8)
        return false;
    const float all[8] = {a.left, a.right, a.up, a.down, b.left, b.right, b.up, b.down};
    for (float v : all)
        if (!(v > 0.1f && v < 15.0f))
            return false;
    l = a, r = b;
    return true;
}

// ---- The game's dark rim ----
// The tone map darkens a picture by 0.4 at the middle of each side and 0.8 in its corners, about its own middle, the way a monitor shows it. In a picture whose middle is not straight
// ahead that rim lay to one side in each eye (a third less light in one eye than in the other, at the nose's side), and held at the angles it had in the first, narrow
// picture (postpin.cpp) it goes on to black where a lens shows more: a black edge again. So it is laid about straight ahead, in both eyes alike, and as far out
// as the picture reaches: 0.8 in the farthest corner, as the game has it, no darker anywhere.
struct Rim {
    float x = 0.5f, y = 0.5f;  // straight ahead in the picture (0 to 1, from the left and from the top)
    float reach = 1.0f;        // times the game's own numbers
};
// right, up: the eye's window's move (views::OffCentre: shares of its width to the right and of its height up).
inline Rim RimOf(float right, float up) {
    Rim r;
    if (!std::isfinite(right) || !std::isfinite(up) || std::fabs(right) > 0.45f || std::fabs(up) > 0.45f)
        return r;
    r.x = 0.5f - right, r.y = 0.5f + up;
    const float a = 0.5f + std::fabs(right), b = 0.5f + std::fabs(up);
    r.reach = std::sqrt(0.5f / (a * a + b * b));
    return r;
}

}  // namespace lensfit
