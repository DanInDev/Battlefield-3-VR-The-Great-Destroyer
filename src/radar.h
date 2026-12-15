#pragma once

// The wrist minimap drawn by the mod itself (#89, the owner 2026-12-14: "the hud-map being drawn when looking down at your left wrist"). The
// game's own minimap no longer reaches the HUD grab on our server (docs/research/hud-layout.md, 2026-12-06 and 2026-12-14: the corner empty),
// so, as the issue's last lead says, the mod draws one of its own from what the client Lua knows: the round's objectives (objectives.lua,
// GET /objectives/..., objmarks.h) and the player's team (GET /mates/...: each living teammate's place, squad mates told apart). BF3's
// minimap is the model: round, turning with the player (what is ahead is up), the player an arrow in the middle, squad mates green, the rest of
// the team blue, the objectives as letters in their owner's colour (objmarks' inks), an objective past the edge pinned to the rim.
// Header only, no game calls, so tools/radartest.cpp runs it without the game.
//
//   - ParseMates: the Lua's line into the teammates (at most kMostMates);
//   - Frame: where the player is and which way is ahead (the head camera's eye and back row, views.h BuiltCameras), in the world's x/z;
//   - ToPicture: a world point into the picture's pixels (x right, y down), pinned to the rim when past kRange;
//   - Paint: the whole picture (kSize x kSize RGBA8, premultiplied alpha; see-through outside the disc).

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "objmarks.h"

namespace radar {

inline constexpr int kMostMates = 32;
inline constexpr int kSize = 256;                // the picture, square
inline constexpr float kRadius = 120.0f;         // the disc's radius in pixels (the rim's outer edge 124)
inline constexpr float kRange = 80.0f;           // metres from the middle to the rim (BF3's small minimap shows about this much on foot)
inline constexpr float kRimWidth = 3.0f;
inline constexpr float kDotRadius = 6.0f;        // a teammate's dot
inline constexpr float kLetterW = 22.0f, kLetterH = 28.0f;  // an objective's letter's cell

inline constexpr unsigned char kDisc[4] = {10, 16, 20, 190};      // the disc: BF3's HUD backing, a little denser than the readout's card
inline constexpr unsigned char kRim[3] = {150, 190, 200};         // the rim and the half-range ring: the HUD's dimmer cyan
inline constexpr unsigned char kSelf[3] = {230, 245, 250};        // the player's arrow
inline constexpr unsigned char kSquad[3] = {110, 220, 70};        // squad mates: BF3's green
inline constexpr unsigned char kTeam[3] = {70, 170, 255};         // the rest of the team: BF3's blue (objmarks' "ours")

struct Mate {
    char kind = 'T';  // S a squad mate, T a teammate in another squad
    float x = 0.0f, z = 0.0f;  // the world's metres (y left out: the map is flat)
};

struct Mates {
    int count = 0;
    Mate item[kMostMates];
};

// "<entry>_<entry>_..." or "-" (none), an entry "<S|T>,<x>,<z>", percent-encoded or not; a request's tail (a space, '?' or the line's end closes it). False when it can't
// be read; entries past kMostMates are left out.
inline bool ParseMates(const char* raw, Mates& out) {
    out = Mates{};
    if (!raw)
        return false;
    // VU's Net:GetHTTPAsync percent-encodes a path's commas ("S%2C-170%2C-481", the bench 2026-12-15): every "%XX" read back first, as
    // objmarks::Parse does.
    char buf[2048];
    size_t n = 0;
    auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    for (const char* r = raw; *r && *r != ' ' && *r != '?' && *r != '\r' && *r != '\n' && n < sizeof(buf) - 1;) {
        char c = *r++;
        if (c == '%' && hex(r[0]) >= 0 && hex(r[1]) >= 0) {
            c = static_cast<char>(hex(r[0]) * 16 + hex(r[1]));
            r += 2;
        }
        buf[n++] = c;
    }
    buf[n] = 0;
    const char* line = buf;
    if (line[0] == '-' && line[1] == 0)
        return true;
    const char* p = line;
    while (*p && *p != ' ' && *p != '?' && *p != '\r' && *p != '\n') {
        if ((p[0] != 'S' && p[0] != 'T') || p[1] != ',')
            return false;
        Mate m;
        m.kind = p[0];
        char* end = nullptr;
        m.x = std::strtof(p + 2, &end);
        if (end == p + 2 || *end != ',')
            return false;
        const char* zAt = end + 1;
        m.z = std::strtof(zAt, &end);
        if (end == zAt || !std::isfinite(m.x) || !std::isfinite(m.z))
            return false;
        if (out.count < kMostMates)
            out.item[out.count++] = m;
        p = end;
        if (*p == '_')
            ++p;
        else if (*p && *p != ' ' && *p != '?' && *p != '\r' && *p != '\n')
            return false;
    }
    return true;
}

// Where the player is and which way is ahead, on the ground: the eye's x/z, the head's look (minus its back row) and its right row, each
// flattened (the right taken from the head itself, so the world's handedness is never assumed). A head looking straight up or down keeps the
// last heading (ok false: the caller keeps its previous frame).
struct Frame {
    float x = 0.0f, z = 0.0f;
    float aheadX = 0.0f, aheadZ = -1.0f;  // unit, the world's x/z
    float rightX = 1.0f, rightZ = 0.0f;   // unit, the world's x/z
    bool ok = false;
};

inline Frame FrameFrom(const float* eye, const float* rightRow, const float* backRow) {
    Frame f;
    f.x = eye[0], f.z = eye[2];
    const float ax = -backRow[0], az = -backRow[2];
    const float len = std::sqrt(ax * ax + az * az);
    if (len < 0.1f)
        return f;
    f.aheadX = ax / len, f.aheadZ = az / len;
    // The right: the head's right row flattened, made square to the heading (a rolled head's right tips; its flat part still points right).
    float rx = rightRow[0], rz = rightRow[2];
    const float along = rx * f.aheadX + rz * f.aheadZ;
    rx -= along * f.aheadX, rz -= along * f.aheadZ;
    const float rlen = std::sqrt(rx * rx + rz * rz);
    if (rlen < 0.1f)
        return Frame{};
    f.rightX = rx / rlen, f.rightZ = rz / rlen;
    f.ok = true;
    return f;
}

// A world point (x, z) in the picture: what is ahead up, what is to the right to the right. Past kRange it's pinned just inside the rim (pinned true).
struct Spot {
    float px = 0.0f, py = 0.0f;
    bool pinned = false;
};

inline constexpr float kPinned = kRadius - kRimWidth - kLetterH * 0.5f;  // a pinned spot's distance from the middle, pixels

inline Spot ToPicture(const Frame& f, float x, float z) {
    const float dx = x - f.x, dz = z - f.z;
    float ahead = (dx * f.aheadX + dz * f.aheadZ) * (kRadius / kRange);
    float right = (dx * f.rightX + dz * f.rightZ) * (kRadius / kRange);
    Spot s;
    const float r = std::sqrt(ahead * ahead + right * right);
    if (r > kPinned) {
        ahead *= kPinned / r, right *= kPinned / r;
        s.pinned = true;
    }
    s.px = kSize * 0.5f + right;
    s.py = kSize * 0.5f - ahead;
    return s;
}

namespace detail {
inline void Over(unsigned char* p, const unsigned char* ink, float cover, int alpha = 255) {
    objmarks::detail::Blend(p, ink, cover * alpha / 255.0f);
}
inline float Clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
}  // namespace detail

// The whole picture for the player's frame, the round's objectives (our team myTeam) and the teammates.
inline void Paint(const Frame& f, const objmarks::Round* round, const Mates* mates, std::vector<unsigned char>& rgba) {
    rgba.assign(static_cast<size_t>(kSize) * kSize * 4, 0);
    const float c = kSize * 0.5f;
    // The disc, its rim and the half-range ring (one pixel of soft edge each).
    for (int y = 0; y < kSize; ++y)
        for (int x = 0; x < kSize; ++x) {
            const float dx = x + 0.5f - c, dy = y + 0.5f - c, r = std::sqrt(dx * dx + dy * dy);
            unsigned char* p = &rgba[(static_cast<size_t>(y) * kSize + x) * 4];
            const float inside = detail::Clamp01(kRadius + kRimWidth + 0.5f - r);
            if (inside <= 0.0f)
                continue;
            for (int k = 0; k < 4; ++k)
                p[k] = static_cast<unsigned char>(kDisc[k] * inside + 0.5f);
            const float rim = detail::Clamp01(kRimWidth * 0.5f + 0.5f - std::fabs(r - (kRadius + kRimWidth * 0.5f)));
            if (rim > 0.0f)
                detail::Over(p, kRim, rim * inside);
            const float half = detail::Clamp01(1.0f - std::fabs(r - kRadius * 0.5f));
            if (half > 0.0f)
                detail::Over(p, kRim, half, 110);
        }
    // The teammates: dots, squad mates over the rest; pinned ones too (BF3 keeps them at the rim).
    for (int pass = 0; pass < 2 && mates; ++pass)
        for (int i = 0; i < mates->count; ++i) {
            const Mate& m = mates->item[i];
            if ((m.kind == 'S') != (pass == 1))
                continue;
            const Spot s = ToPicture(f, m.x, m.z);
            const unsigned char* ink = m.kind == 'S' ? kSquad : kTeam;
            for (int y = static_cast<int>(s.py - kDotRadius - 1); y <= static_cast<int>(s.py + kDotRadius + 1); ++y)
                for (int x = static_cast<int>(s.px - kDotRadius - 1); x <= static_cast<int>(s.px + kDotRadius + 1); ++x) {
                    if (x < 0 || y < 0 || x >= kSize || y >= kSize)
                        continue;
                    const float d = std::sqrt((x + 0.5f - s.px) * (x + 0.5f - s.px) + (y + 0.5f - s.py) * (y + 0.5f - s.py));
                    const float cover = detail::Clamp01(kDotRadius + 0.5f - d);
                    if (cover > 0.0f)
                        detail::Over(&rgba[(static_cast<size_t>(y) * kSize + x) * 4], ink, cover);
                }
        }
    // The objectives: their letter in the owner's colour on a dark backing square.
    if (round)
        for (int i = 0; i < round->count; ++i) {
            const objmarks::Objective& o = round->item[i];
            const Spot s = ToPicture(f, o.pos[0], o.pos[2]);
            const unsigned char* ink = objmarks::Ink(o, round->myTeam);
            const int left = static_cast<int>(s.px - kLetterW * 0.5f), top = static_cast<int>(s.py - kLetterH * 0.5f);
            const char letter = o.label >= 'A' && o.label <= 'G' ? o.label : '?';
            const bool diamond = o.kind == 'M';  // (an M-COM has no letter from the Lua: BF3's minimap marks it so too)
            for (int y = -2; y < static_cast<int>(kLetterH) + 2; ++y)
                for (int x = -2; x < static_cast<int>(kLetterW) + 2; ++x) {
                    const int px = left + x, py = top + y;
                    if (px < 0 || py < 0 || px >= kSize || py >= kSize)
                        continue;
                    unsigned char* p = &rgba[(static_cast<size_t>(py) * kSize + px) * 4];
                    detail::Over(p, kDisc, 1.0f, 200);
                    if (x >= 0 && y >= 0 && x < kLetterW && y < kLetterH) {
                        const float cover =
                            diamond ? detail::Clamp01(kLetterW * 0.45f + 0.5f - (std::fabs(x + 0.5f - kLetterW * 0.5f) + std::fabs(y + 0.5f - kLetterH * 0.5f)))
                                    : objmarks::LetterCover(letter, x + 0.5f, y + 0.5f, kLetterW, kLetterH, 2.2f);
                        if (cover > 0.0f)
                            detail::Over(p, ink, cover);
                    }
                }
        }
    // The player: an arrow in the middle pointing up (ahead), drawn last.
    const float tipY = c - 11.0f, baseY = c + 8.0f, halfW = 8.0f, notchY = c + 3.0f;
    for (int y = static_cast<int>(tipY) - 1; y <= static_cast<int>(baseY) + 1; ++y)
        for (int x = static_cast<int>(c - halfW) - 1; x <= static_cast<int>(c + halfW) + 1; ++x) {
            const float px = x + 0.5f, py = y + 0.5f;
            // Inside the triangle tip-(left base)-(right base), and outside the notch triangle (left base)-notch-(right base).
            const float u = (py - tipY) / (baseY - tipY);
            if (u < 0.0f || u > 1.0f)
                continue;
            const float edge = halfW * u - std::fabs(px - c);
            const float notch = notchY + (baseY - notchY) * (std::fabs(px - c) / halfW);
            const float cover = detail::Clamp01(edge + 0.5f) * detail::Clamp01(notch - py + 0.5f);
            if (cover > 0.0f)
                detail::Over(&rgba[(static_cast<size_t>(y) * kSize + x) * 4], kSelf, cover);
        }
}

}  // namespace radar
