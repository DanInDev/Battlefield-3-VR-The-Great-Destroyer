#pragma once

// The scout's look's in-world markers (the owner, 2026-12-06: "the in-world markers"): while a hand is flat at the brow (browglance.h), each of
// the round's objectives gets a marker where it is in the world, as the game's own HUD icons are on a flat screen: a diamond in the side's
// colour with the objective's letter, its distance in metres under it. The game's icons can't be put in the head's place in together mode
// (VU hooks their update itself: markers.cpp), so the objectives come from the client Lua (server/mods/bfvr-sync/ext/Client/objectives.lua,
// GET /objectives/...) and the mod draws its own. Header only, no game calls, so tools/objmarkstest.cpp runs it without the game.
//
//   - Parse: the Lua's line into the objectives (at most kMost);
//   - ToHead: a world point into the head camera's axes (views.h BuiltCameras headRows, headEye: right, up, back rows; x right, y up, -z ahead);
//   - MarkerQuad: the marker's panel kAt metres along that direction from the eyes, kMarkerWidth wide (a constant size in the view, about 3.4
//     degrees), turned to the eyes; nothing for an objective behind the head or under kNear metres away;
//   - Ink, Composite: its picture (kPicWidth x kPicHeight RGBA8, premultiplied): orange an objective of the other side, blue our own, white nobody's,
//     yellow contested.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "wristpanel.h"

namespace objmarks {

using wristglance::Pose;
using wristglance::V3;

inline constexpr int kMost = 16;

struct Objective {
    char kind = 'F';   // F a capture point, M an M-COM
    char label = '?';  // its letter A-G, '?' unknown
    int team = 0;      // its owner (0 nobody)
    char state = 'n';  // c held, x contested, n neither
    float pos[3] = {};  // the world's metres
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
            if (std::sscanf(entry, "%c,%c,%d,%c,%f,%f,%f", &kind, &label, &o.team, &state, &o.pos[0], &o.pos[1], &o.pos[2]) == 7 &&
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
inline constexpr float kMarkerWidth = 0.36f;  // ... this wide: about 3.4 degrees of the view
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

// The marker's panel for an objective at local (the head's axes, from ToHead of its lifted point); false behind the head or too near.
inline bool MarkerQuad(const Pose& head, const V3& local, float heightOverWidth, wristpanel::Quad& out) {
    const float l = std::sqrt(local.x * local.x + local.y * local.y + local.z * local.z);
    if (!(l >= kNear) || local.z > -0.05f * l)  // (ahead: -z; a point beside or behind the head has no place in the view)
        return false;
    const V3 at{local.x / l * kAt, local.y / l * kAt, local.z / l * kAt};
    out = wristpanel::AheadOfHead(head, at, heightOverWidth, kMarkerWidth);
    return true;
}

// ---- The picture ----

inline constexpr int kPicWidth = 96, kPicHeight = 128;
inline constexpr int kDiamondX = 48, kDiamondY = 44, kDiamondHalf = 38, kDiamondEdge = 5;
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
