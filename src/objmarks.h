#pragma once

// The scout's look's in-world markers (the owner, 2026-12-06: "the in-world markers"): while a hand is flat at the brow (browglance.h), each of
// the round's objectives gets a marker where it is in the world, as the game's own HUD icons are on a flat screen: a diamond in the side's
// colour with the objective's letter, its distance in metres under it. The game's icons can't be put in the head's place in together mode
// (VU hooks their update itself: markers.cpp), so the objectives come from the client Lua (server/mods/bfvr-sync/ext/Client/objectives.lua,
// GET /objectives/...) and the mod draws its own. Header only, no game calls, so tools/objmarkstest.cpp runs it without the game.
//
//   - Parse: the Lua's line into the objectives (at most kMost);
//   - ToHead: a world point into the head camera's axes (views.h BuiltCameras headRows, headEye: right, up, back rows; x right, y up, -z ahead);
//   - Spots: where each one's marker goes in the view: where it is, while that is within an ellipse of kEdgeX by kEdgeY round the look's middle;
//     else pinned at its edge on the side to turn to, an arrow outside it, as BF3 pins its own icons to the screen's edge (2026-12-16: without it a
//     salute showed nothing unless you happened to face an objective already, the owner's "the markers are mostly gone", #91). Those pinned on one side
//     stand under each other in their letters' order; of those in view that would cover each other the nearest stays where it is and the farther ones
//     stand above it. Nothing for one under kNear metres away;
//   - MarkerQuad, ArrowQuad: the marker's panel kAt metres that way from the eyes, kMarkerWidth wide (a constant size in the view, about 4.8
//     degrees), turned to the eyes, and its arrow's;
//   - Ink, Composite: its picture (kPicWidth x kPicHeight RGBA8, premultiplied): orange an objective of the other side, blue our own, white nobody's,
//     yellow changing hands (a team's, but its flag on the way up or down). The game's own small icons of them, left floating in the view, are
//     taken off the HUD while the scout's look is on: kWithout, which the client Lua asks for (GET /hud/without, hudelements.lua).

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "worldmarks.h"
#include "wristpanel.h"

namespace objmarks {

using wristglance::Pose;

// The HUD's widgets the game draws the objectives with, by the stem of their names in its own screens (docs/research/hud-layout.md, "The HUD's
// parts by name"): what the client Lua takes off the HUD when the scout's look has them instead. "-" for none: nobody who leaves the settings as they
// come loses anything.
inline constexpr char kWithout[] = "CapturepointManager";
// With them the parts worldmarks.h draws elsewhere or the owner wants gone (its kGone), and, with the brow's marks for them, the names over people.
inline std::string Without(bool wristPanels, bool scoutLook) {
    if (!wristPanels)
        return "-";
    const std::string s = worldmarks::kGone;
    return scoutLook ? s + " " + kWithout + " " + worldmarks::kNames : s;
}
using wristglance::V3;

inline constexpr int kMost = 16;

struct Objective {
    char kind = 'F';   // F a capture point, M an M-COM
    char label = '?';  // its letter A-G, '?' unknown
    int team = 0;      // its owner (0 nobody)
    char state = 'n';  // c held, x changing hands, n neither
    float pos[3] = {};  // the world's metres
    char tag[40] = {};  // an M-COM's data's instance id, when the Lua sends it (an 8th field, for the log: which interactions are stations)
};

struct Round {
    int myTeam = 0;
    int flagsSeen = 0, mcomsSeen = 0;  // what the Lua iterated (-1 its iterator failed)
    int count = 0;
    Objective item[kMost];
};

// "<my team>/<flags seen>/<M-COMs seen>/<entry>_<entry>..." or ".../-"; an entry "K,L,T,S,x,y,z". False for a line that doesn't read; entries
// that don't read are skipped. Stops at a space (the request's " HTTP/1.1").
inline bool Parse(const char* line, Round& out) {
    out = Round{};
    if (!line)
        return false;
    // The line as sent: an HTTP call (VU's Net:GetHTTPAsync) percent-encodes what it likes (a path's commas, a '~', a '?' after the first), so
    // every "%XX" is read back first; then a '~' (the first Lua's separator) reads as '_' and a '?' as '-' (unknown, as now sent).
    char buf[1024];
    size_t n = 0;
    auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    for (const char* r = line; *r && *r != ' ' && *r != '\r' && *r != '\n' && n < sizeof(buf) - 1;) {
        char c = *r++;
        if (c == '%' && hex(r[0]) >= 0 && hex(r[1]) >= 0) {
            c = static_cast<char>(hex(r[0]) * 16 + hex(r[1]));
            r += 2;
        }
        buf[n++] = c == '~' ? '_' : c == '?' ? '-' : c;
    }
    buf[n] = 0;
    int used = 0;
    if (std::sscanf(buf, "%d/%d/%d/%n", &out.myTeam, &out.flagsSeen, &out.mcomsSeen, &used) != 3 || used <= 0)
        return false;
    const char* p = buf + used;
    if (std::strcmp(p, "-") == 0 || *p == 0)
        return true;
    while (*p && out.count < kMost) {
        const char* end = std::strchr(p, '_');
        char entry[128];
        const size_t len = end ? static_cast<size_t>(end - p) : std::strlen(p);
        if (len < sizeof(entry)) {
            std::memcpy(entry, p, len);
            entry[len] = 0;
            Objective o;
            char kind = 0, label = 0, state = 0;
            if (std::sscanf(entry, "%c,%c,%d,%c,%f,%f,%f,%39[A-Za-z0-9-]", &kind, &label, &o.team, &state, &o.pos[0], &o.pos[1], &o.pos[2], o.tag) >= 7 &&
                (kind == 'F' || kind == 'M') && std::isfinite(o.pos[0]) && std::isfinite(o.pos[1]) && std::isfinite(o.pos[2])) {
                o.kind = kind;
                o.label = (label >= 'A' && label <= 'G') ? label : '?';
                o.state = (state == 'c' || state == 'x') ? state : 'n';
                out.item[out.count++] = o;
            }
        }
        if (!end)
            break;
        p = end + 1;
    }
    // Rush's M-COMs come without letters: A and B by their order across the map (x, then z), as near as the game's own when two are up.
    for (int i = 0; i < out.count; ++i) {
        if (out.item[i].kind != 'M')
            continue;
        int before = 0;
        for (int j = 0; j < out.count; ++j)
            if (j != i && out.item[j].kind == 'M' &&
                (out.item[j].pos[0] < out.item[i].pos[0] || (out.item[j].pos[0] == out.item[i].pos[0] && out.item[j].pos[2] < out.item[i].pos[2])))
                ++before;
        out.item[i].label = before < 7 ? static_cast<char>('A' + before) : '?';
    }
    return true;
}

// ---- Where ----

inline constexpr float kAt = 6.0f;      // the marker's panel this far along its direction, metres
inline constexpr float kMarkerWidth = 0.50f;  // ... this wide: about 4.8 degrees of the view (3.4 till 2026-12-16: its distance was 10 pixels high in the headset's picture)
inline constexpr float kEdgeX = 0.65f;  // the view's part the markers stay in, tangents from its middle: 33 degrees to each side,
inline constexpr float kEdgeY = 0.445f;  // 24 up and down (both eyes see all of it)
inline constexpr float kArrowWidth = 0.15f;  // a pinned marker's arrow, metres
inline constexpr float kApartX = 0.075f;  // two in view closer than this across (a diamond's width, 0.066, and a little) would cover each other
inline constexpr float kGapY = 0.125f;  // pinned ones under each other at least this far apart (a marker's height, 0.111, and a little)
inline constexpr float kNear = 4.0f;    // an objective nearer than this gets none (the player is at it)
inline constexpr float kLift = 2.5f;    // the marker this far above the objective's point (over a flag's pole, a station's top)

// A world point into the head camera's axes: rows the head's right, up and back (9 floats), eye its place.
inline V3 ToHead(const float (&world)[3], const float* rows, const float* eye) {
    const float d[3] = {world[0] - eye[0], world[1] - eye[1], world[2] - eye[2]};
    return {d[0] * rows[0] + d[1] * rows[1] + d[2] * rows[2], d[0] * rows[3] + d[1] * rows[4] + d[2] * rows[5],
            d[0] * rows[6] + d[1] * rows[7] + d[2] * rows[8]};
}

inline float Distance(const float (&world)[3], const float* eye) {
    const float d[3] = {world[0] - eye[0], world[1] - eye[1], world[2] - eye[2]};
    return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

// Where an objective's marker goes in the view: tangents right and up of the look's middle (shown false: none).
struct Spot {
    bool shown = false;
    bool pinned = false;        // out of the view: at its edge, with an arrow
    float x = 0.0f, y = 0.0f;   // tangents
    float ax = 0.0f, ay = 0.0f;  // pinned: the arrow's way (a unit vector, right and up)
};

// One objective's, at local in the head's axes (ToHead of its lifted point).
inline Spot SpotFor(const V3& local) {
    Spot s;
    const float l = std::sqrt(local.x * local.x + local.y * local.y + local.z * local.z);
    if (!(l >= kNear) || !std::isfinite(l))
        return s;
    s.shown = true;
    const float ahead = -local.z / l;  // 1 straight ahead, 0 beside, -1 behind
    if (ahead > 0.05f) {
        s.x = local.x / -local.z, s.y = local.y / -local.z;
        if ((s.x / kEdgeX) * (s.x / kEdgeX) + (s.y / kEdgeY) * (s.y / kEdgeY) <= 1.0f)
            return s;
    }
    // Out of the view: to the edge the way it lies. From 60 degrees off its height counts less and beside and behind not at all: there it's the turn that
    // finds it, and one behind a head looking down would be pinned at the bottom. Straight behind: to the right.
    s.pinned = true;
    const float w = ahead >= 0.5f ? 1.0f : ahead <= 0.0f ? 0.0f : 2.0f * ahead;
    float dx = local.x / l, dy = local.y / l * w;
    if (dx * dx + dy * dy < 1e-6f)
        dx = 1.0f, dy = 0.0f;
    const float k = 1.0f / std::sqrt((dx / kEdgeX) * (dx / kEdgeX) + (dy / kEdgeY) * (dy / kEdgeY));
    s.x = dx * k, s.y = dy * k;
    const float d = std::sqrt(dx * dx + dy * dy);
    s.ax = dx / d, s.ay = dy / d;
    return s;
}

// All of them (count at most kMost): those pinned at one side under each other in their letters' order, kGapY apart at least, round where they were;
// those in view the nearest first, each raised over what it would cover (flags down one street lay on top of each other, their distances one blot of
// digits: Grand Bazaar on the bench, 2026-12-16).
inline void Spots(const Round& round, const V3* local, Spot* out) {
    for (int i = 0; i < round.count; ++i)
        out[i] = SpotFor(local[i]);
    for (int side = -1; side <= 1; side += 2) {
        int at[kMost], n = 0;
        float middle = 0.0f;
        for (int i = 0; i < round.count; ++i) {
            if (!out[i].shown || !out[i].pinned || out[i].x * side < 0.5f * kEdgeX)
                continue;  // (one pinned at the top or the bottom stays there)
            int k = n++;
            for (; k > 0 && round.item[at[k - 1]].label > round.item[i].label; --k)
                at[k] = at[k - 1];
            at[k] = i;
            middle += out[i].y;
        }
        if (n < 2)
            continue;
        middle /= n;
        const float half = 0.5f * kGapY * (n - 1), most = half < kEdgeY ? kEdgeY - half : 0.0f;
        middle = middle > most ? most : middle < -most ? -most : middle;
        for (int k = 0; k < n; ++k) {
            Spot& s = out[at[k]];
            s.y = middle + half - kGapY * k;
            const float in = 1.0f - (s.y / kEdgeY) * (s.y / kEdgeY);
            s.x = side * kEdgeX * std::sqrt(in > 0.3f ? in : 0.3f);
            s.ax = static_cast<float>(side), s.ay = 0.0f;
        }
    }
    int near_[kMost], n = 0;
    const auto far2 = [&](int i) { return local[i].x * local[i].x + local[i].y * local[i].y + local[i].z * local[i].z; };
    for (int i = 0; i < round.count; ++i) {
        if (!out[i].shown || out[i].pinned)
            continue;
        int k = n++;
        for (; k > 0 && far2(near_[k - 1]) > far2(i); --k)
            near_[k] = near_[k - 1];
        near_[k] = i;
    }
    for (int k = 1; k < n; ++k) {
        Spot& s = out[near_[k]];
        for (int tries = 0; tries < n; ++tries) {
            bool raised = false;
            for (int b = 0; b < k; ++b) {
                const Spot& o = out[near_[b]];
                if (std::fabs(o.x - s.x) < kApartX && std::fabs(o.y - s.y) < kGapY - 1e-4f)
                    s.y = o.y + kGapY, raised = true;
            }
            if (!raised)
                break;
        }
    }
}

// A spot's panel in the room, for the head its tangents are of.
inline wristpanel::Quad MarkerQuad(const Pose& head, const Spot& s, float heightOverWidth) {
    const float l = std::sqrt(s.x * s.x + s.y * s.y + 1.0f);
    return wristpanel::AheadOfHead(head, {s.x / l * kAt, s.y / l * kAt, -kAt / l}, heightOverWidth, kMarkerWidth);
}

// ---- The picture ----

inline constexpr int kPicWidth = 96, kPicHeight = 128;
inline constexpr int kDiamondX = 48, kDiamondY = 44, kDiamondHalf = 38, kDiamondEdge = 5;
inline constexpr int kArrowSize = 32;  // the arrow's picture, square, pointing right
inline constexpr int kLetterLeft = 34, kLetterTop = 26, kLetterWidth = 28, kLetterHeight = 36;
inline constexpr int kDistanceTop = 96;

inline constexpr unsigned char kInkTheirs[3] = {255, 128, 32};
inline constexpr unsigned char kInkOurs[3] = {70, 170, 255};
inline constexpr unsigned char kInkNobody[3] = {235, 235, 235};
inline constexpr unsigned char kInkContested[3] = {255, 220, 40};
inline constexpr unsigned char kFill[4] = {22, 26, 31, 170};  // the diamond's inside, premultiplied (the counter's card, lighter)

inline const unsigned char* Ink(const Objective& o, int myTeam) {
    if (o.state == 'x')
        return kInkContested;
    if (o.team <= 0 || myTeam <= 0)
        return kInkNobody;
    return o.team == myTeam ? kInkOurs : kInkTheirs;
}

namespace detail {
struct Pt {
    float x, y;
};
struct Line {
    int count;
    Pt p[11];
};
struct Letter {
    char c;
    int lines;
    Line line[2];
};
// Strokes in a cell's fractions (x right, y down).
inline const Letter* LetterFor(char c) {
    static const Letter kLetters[] = {
        {'A', 2, {{3, {{0.0f, 1.0f}, {0.5f, 0.0f}, {1.0f, 1.0f}}}, {2, {{0.2f, 0.62f}, {0.8f, 0.62f}}}}},
        {'B', 2, {{7, {{0.0f, 1.0f}, {0.0f, 0.0f}, {0.7f, 0.0f}, {0.92f, 0.14f}, {0.92f, 0.34f}, {0.7f, 0.48f}, {0.0f, 0.48f}}},
                  {6, {{0.7f, 0.48f}, {1.0f, 0.64f}, {1.0f, 0.86f}, {0.78f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.48f}}}}},
        {'C', 1, {{8, {{1.0f, 0.12f}, {0.8f, 0.0f}, {0.2f, 0.0f}, {0.0f, 0.2f}, {0.0f, 0.8f}, {0.2f, 1.0f}, {0.8f, 1.0f}, {1.0f, 0.88f}}}}},
        {'D', 1, {{7, {{0.0f, 0.0f}, {0.0f, 1.0f}, {0.6f, 1.0f}, {1.0f, 0.72f}, {1.0f, 0.28f}, {0.6f, 0.0f}, {0.0f, 0.0f}}}}},
        {'E', 2, {{4, {{1.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}}}, {2, {{0.0f, 0.5f}, {0.75f, 0.5f}}}}},
        {'F', 2, {{3, {{1.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 1.0f}}}, {2, {{0.0f, 0.5f}, {0.75f, 0.5f}}}}},
        {'G', 1, {{10, {{1.0f, 0.12f}, {0.8f, 0.0f}, {0.2f, 0.0f}, {0.0f, 0.2f}, {0.0f, 0.8f}, {0.2f, 1.0f}, {0.8f, 1.0f}, {1.0f, 0.8f}, {1.0f, 0.56f}, {0.55f, 0.56f}}}}},
        {'?', 2, {{7, {{0.0f, 0.2f}, {0.2f, 0.0f}, {0.8f, 0.0f}, {1.0f, 0.2f}, {1.0f, 0.4f}, {0.5f, 0.6f}, {0.5f, 0.76f}}}, {2, {{0.5f, 0.94f}, {0.5f, 1.0f}}}}},
    };
    for (const Letter& l : kLetters)
        if (l.c == c)
            return &l;
    return &kLetters[7];
}
inline float SegmentDistance(float px, float py, float ax, float ay, float bx, float by) {
    const float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    const float len = vx * vx + vy * vy;
    float t = len > 0.0f ? (wx * vx + wy * vy) / len : 0.0f;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    const float dx = wx - t * vx, dy = wy - t * vy;
    return std::sqrt(dx * dx + dy * dy);
}
inline void Blend(unsigned char* p, const unsigned char* ink, float cover) {
    cover = cover < 0.0f ? 0.0f : (cover > 1.0f ? 1.0f : cover);
    for (int k = 0; k < 3; ++k)
        p[k] = static_cast<unsigned char>(std::lround(ink[k] * cover + p[k] * (1.0f - cover)));
    p[3] = static_cast<unsigned char>(std::lround(255.0f * cover + p[3] * (1.0f - cover)));
}
}  // namespace detail

// How much of a letter's stroke covers the cell's pixel (px, py) (pixels from the cell's top left), 0-1.
inline float LetterCover(char c, float px, float py, float cellW, float cellH, float radius) {
    const detail::Letter* l = detail::LetterFor(c);
    float best = 1e9f;
    for (int i = 0; i < l->lines; ++i)
        for (int k = 0; k + 1 < l->line[i].count; ++k) {
            const detail::Pt a = l->line[i].p[k], b = l->line[i].p[k + 1];
            const float d = detail::SegmentDistance(px, py, a.x * cellW, a.y * cellH, b.x * cellW, b.y * cellH);
            best = d < best ? d : best;
        }
    return radius + 0.5f - best;
}

// A pinned marker's arrow: outside its diamond the arrow's way, its picture's right turned to it (marker: MarkerQuad's of the same spot).
inline wristpanel::Quad ArrowQuad(const Pose& head, const Spot& s, const wristpanel::Quad& marker) {
    // The arrow's way in the room, and along the panel's own right and up (the panel is level, the head may be tipped).
    const V3 way = wristglance::Rotate(wristglance::detail::Normalized(head.orientation), {s.ax, s.ay, 0.0f});
    float r = wristglance::detail::Dot(way, marker.right), u = wristglance::detail::Dot(way, marker.up);
    const float l = std::sqrt(r * r + u * u);
    r = l > 1e-6f ? r / l : 1.0f, u = l > 1e-6f ? u / l : 0.0f;
    const auto mix = [](const V3& a, float ka, const V3& b, float kb) { return V3{a.x * ka + b.x * kb, a.y * ka + b.y * kb, a.z * ka + b.z * kb}; };
    const float pixel = marker.width / kPicWidth;
    const float out = kDiamondHalf * pixel + 0.5f * kArrowWidth, lift = (0.5f * kPicHeight - kDiamondY) * pixel;
    wristpanel::Quad q;
    q.right = mix(marker.right, r, marker.up, u);
    q.up = mix(marker.up, r, marker.right, -u);
    const V3 off = mix(q.right, out, marker.up, lift);
    q.centre = {marker.centre.x + off.x, marker.centre.y + off.y, marker.centre.z + off.z};
    q.width = q.height = kArrowWidth;
    const float h = 0.5f * kArrowWidth, sx[4] = {-h, h, h, -h}, sy[4] = {h, h, -h, -h};
    for (int i = 0; i < 4; ++i) {
        const V3 c = mix(q.right, sx[i], q.up, sy[i]);
        q.corners[i] = {q.centre.x + c.x, q.centre.y + c.y, q.centre.z + c.z};
    }
    return q;
}

// The arrow's picture (kArrowSize square RGBA8, premultiplied): a white ">" with a dark rim, so it reads against the sky and the ground.
inline void ArrowPicture(std::vector<unsigned char>& rgba) {
    rgba.assign(static_cast<size_t>(kArrowSize) * kArrowSize * 4, 0);
    const unsigned char dark[3] = {16, 18, 22};
    for (int y = 0; y < kArrowSize; ++y)
        for (int x = 0; x < kArrowSize; ++x) {
            const float a = detail::SegmentDistance(x + 0.5f, y + 0.5f, 10.0f, 6.0f, 22.0f, 16.0f), b = detail::SegmentDistance(x + 0.5f, y + 0.5f, 22.0f, 16.0f, 10.0f, 26.0f);
            const float d = a < b ? a : b;
            unsigned char* p = &rgba[(static_cast<size_t>(y) * kArrowSize + x) * 4];
            detail::Blend(p, dark, 5.5f - d);
            detail::Blend(p, kInkNobody, 3.3f - d);
        }
}

// The marker's picture: the diamond's inside, its edge and the letter in ink, the distance (whole metres, at most 9999) under it.
inline void Composite(const Objective& o, int myTeam, int metres, std::vector<unsigned char>& rgba) {
    rgba.assign(static_cast<size_t>(kPicWidth) * kPicHeight * 4, 0);
    const unsigned char* ink = Ink(o, myTeam);
    for (int y = 0; y < kDiamondY + kDiamondHalf + 2 && y < kPicHeight; ++y)
        for (int x = 0; x < kPicWidth; ++x) {
            // The diamond's distance from its edge: |dx| + |dy| = half, in pixels across the edge's slant.
            const float m = (std::fabs(x + 0.5f - kDiamondX) + std::fabs(y + 0.5f - kDiamondY) - kDiamondHalf) * 0.70710678f;
            unsigned char* p = &rgba[(static_cast<size_t>(y) * kPicWidth + x) * 4];
            if (m < 0.0f) {
                const float inside = -m >= 1.0f ? 1.0f : -m;
                for (int k = 0; k < 4; ++k)
                    p[k] = static_cast<unsigned char>(std::lround(kFill[k] * inside));
            }
            const float edge = 0.5f * kDiamondEdge + 0.5f - std::fabs(m + 0.5f * kDiamondEdge);
            if (edge > 0.0f)
                detail::Blend(p, ink, edge);
        }
    for (int y = 0; y < kLetterHeight; ++y)
        for (int x = 0; x < kLetterWidth; ++x) {
            const float cover = LetterCover(o.label, x + 0.5f, y + 0.5f, kLetterWidth - 1.0f, kLetterHeight - 1.0f, 2.6f);
            if (cover > 0.0f)
                detail::Blend(&rgba[(static_cast<size_t>(kLetterTop + y) * kPicWidth + kLetterLeft + x) * 4], ink, cover);
        }
    if (metres < 0)
        return;
    int digits[8];
    const int n = wristpanel::detail::Digits(metres > 9999 ? 9999 : metres, digits);
    std::vector<unsigned char> atlas;
    wristpanel::MakeAtlas(atlas);
    const int w = wristpanel::kSmallWidth, h = wristpanel::kSmallHeight, left = (kPicWidth - n * w) / 2;
    // (a dark backing behind the digits, so they read against the sky)
    for (int y = kDistanceTop - 2; y < kDistanceTop + h + 2; ++y)
        for (int x = left - 4; x < left + n * w + 4; ++x)
            if (x >= 0 && x < kPicWidth && y < kPicHeight) {
                unsigned char* p = &rgba[(static_cast<size_t>(y) * kPicWidth + x) * 4];
                for (int k = 0; k < 4; ++k)
                    p[k] = kFill[k];
            }
    for (int i = 0; i < n; ++i)
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const float cover = atlas[static_cast<size_t>(wristpanel::kBigHeight + y) * wristpanel::kAtlasWidth + digits[i] * w + x] / 255.0f;
                if (cover > 0.0f)
                    detail::Blend(&rgba[(static_cast<size_t>(kDistanceTop + y) * kPicWidth + left + i * w + x) * 4], wristpanel::kInkSmall, cover);
            }
}

}  // namespace objmarks
