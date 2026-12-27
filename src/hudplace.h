#pragma once
// The HUD where it can be read (weapon.txt "hudplace"; on without a line, kOnByDefault; "hudplace 0" the HUD as the game lays it out): the subtitles, the
// prompts and the hints as small panels a couple of metres ahead inside the middle of the view, the markers of the world (FOLLOW, MOVE, DEFEND, a door's
// prompt) each at its own thing's place in each eye.
//
// The view stays empty (the owner, 2026-12-22): the two corner panels (the rounds, the grenades, the stance; the compass), the squad's names, the hit
// indicator and the arcs that show where a hit came from are left out. "gamehud 1" brings them all back, at the places worked out here, the count the rounds
// really in the gun; each by itself: "hudcorners 1", "hudnames 1", "hitmarkers 1" (hudmarks.h), "huddamage 1".
//
// The game draws its whole HUD once, after both eyes' pictures, by some 80 blended draws laid out over the window, twice as wide as it is high; overlay.cpp
// draws each into both eyes. Laid out for a monitor, its corners sit 45 degrees and more from the middle in the headset, and everything of it is at one
// distance. Here each draw is told by its own transform (the 20 floats its vertex shader's first constant buffer starts with: a matrix by rows at floats 4
// to 19, its origin where the piece stands in the layout), and gets a viewport of its own in each eye:
//   - the two corner panels are drawn turned: 15 degrees about the layout's level, the ammo's one way about its upright (m[2] +0.564), the compass's the other;
//   - the game's words in the other corners are turned too, but 5 degrees about the level (its own Flash movies' numbers: WordingOf): a mission's name card and
//     its other messages (LogMessage), the tips (TooltipMessage), the objectives (ObjectiveMessage), each on a panel of its own. The first two are always shown, the objectives only by "hudgoals 1" or "gamehud 1";
//   - a marker of the world (an objective) is three flat draws at one origin: its glow, its icon, its distance;
//   - the names and markers are placed by the game's own tag code, read by two hooks (hudgame.cpp): which world point a flat draw's origin stands for.
// A piece keeps its shape: the layout's pixels are square on the window (2:1), so a viewport twice as wide as high keeps them so in an eye's square.
//
// This header is the rules alone, no call of the game's or of Direct3D's: tools/hudplacetest.cpp runs it on recorded frames. hudplacerun.cpp is its Direct3D
// side, hudgame.cpp its hooks. docs/research/hud-place.md has the game's own numbers.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "eyefx.h"
#include "gamebuild.h"
#include "weaponwords.h"

namespace hudplace {

constexpr bool kOnByDefault = true;  // no "hudplace" line in weapon.txt (what the game leaves where it was is whole in each eye by "hudeye", on too)
constexpr float kDegree = 0.01745329252f;

// ---- The panels ----
enum Panel : int { kAmmo, kCompass, kSubtitles, kPrompt, kHints, kHit, kRest, kCard, kTips, kPanels };
constexpr const char* kPanelName[kPanels] = {"ammo", "compass", "subtitles", "prompt", "hints", "hit", "rest", "card", "tips"};

// Where a panel goes: the point (x0, y0) of the layout (-1 to 1, up) at the angle (across, up) in degrees from the middle of the view, drawn size times the
// game's own pixels (on the 2400 px eye it was measured with), depth metres away.
struct Spot {
    float x0, y0;
    float across, up;
    float size;
    float depth;
};
// The first table: the corners' panels kept in their corners, brought in to 20 degrees. The second ("hudpanels 2"): the ammo beside the gun, the compass
// above. The subtitles are 0.55 in both since 2026-12-23, tried and liked in the headset (1.2 before: "hudpanel subtitles 0 -21 1.2 2" is that again).
// The hit indicator's angle is from the gun's aim; "rest" is any other flat piece of a corner or an edge: its angle is the corner's, a piece nearer the
// middle goes that much less far (RestSpot). "hints" has the objectives, "card" the name card (over the subtitles, at the left), "tips" the tips (their right
// end there, as the game has them: a long row of theirs reaches the middle; in the second table over the ammo).
inline constexpr Spot kTable[2][kPanels] = {
    {{0.9595f, -0.969f, 20.5f, -17.0f, 0.8f, 2.0f},
     {-0.958f, -0.970f, -20.5f, -17.0f, 0.8f, 2.0f},
     {0.0f, -0.9125f, 0.0f, -21.0f, 0.55f, 2.0f},
     {0.0f, -0.785f, 0.0f, -12.0f, 0.7f, 2.0f},
     {-0.96f, 0.94f, -20.0f, 16.0f, 0.8f, 2.0f},
     {0.0f, 0.0f, 0.0f, 0.0f, 0.7f, 10.0f},
     {0.96f, 0.94f, 20.0f, 16.0f, 0.8f, 2.0f},
     {-0.96f, -0.92f, -20.0f, -9.0f, 0.8f, 2.0f},
     {0.96f, -0.92f, 24.0f, -9.0f, 0.7f, 2.0f}},
    {{0.9595f, -0.969f, 24.0f, -6.0f, 0.8f, 2.0f},
     {-0.958f, -0.970f, 0.0f, 17.0f, 0.8f, 2.0f},
     {0.0f, -0.9125f, 0.0f, -17.0f, 0.55f, 2.0f},
     {0.0f, -0.785f, 0.0f, -12.0f, 0.7f, 2.0f},
     {-0.96f, 0.94f, -20.0f, 16.0f, 0.8f, 2.0f},
     {0.0f, 0.0f, 0.0f, 0.0f, 0.7f, 10.0f},
     {0.96f, 0.94f, 20.0f, 16.0f, 0.8f, 2.0f},
     {-0.96f, -0.92f, -20.0f, -9.0f, 0.8f, 2.0f},
     {0.96f, -0.92f, 24.0f, -2.0f, 0.7f, 2.0f}},
};
constexpr float kMostAcross = 40.0f, kMostUp = 35.0f, kLeastSize = 0.3f, kMostSize = 2.0f, kLeastDepth = 0.5f, kMostDepth = 100.0f;
constexpr float kMeasuredEye = 2400.0f;  // the eye's pixels the sizes are for: a flat piece is drawn by the pixel whatever the window's size (measured at 4320 and 4800)
constexpr float kMeasuredTan = 1.324171f;  // ... over 105.89 degrees: the tangent of half of it. A picture made wider for its lens (lensfitrun.h) has more pixels at the same size
constexpr float kFarMarker = 30.0f;      // a marker no tag was read for: far, where the game's layout puts it
constexpr float kEdgeUp = 7.0f / 9.0f;   // how far up and down a marker off the view is held, of how far across (Words::edgeDeg)
constexpr float kNearestTag = 0.5f;      // a tag nearer than this is seen as this far

// ---- The words ----
struct Words {
    int place = kOnByDefault ? 1 : 0;  // hudplace
    int panels = 1;                    // hudpanels: 0 as before, 1 and 2 the two tables
    int markers = 1;                   // hudmarkers: 0 as before, 1 each at its own place
    int count = 1;                     // hudcount: the rounds really in the gun
    int log = 0;                       // hudlog
    int game = 0;                      // gamehud: 1 the game's own HUD whole; 0 the view kept empty of the four below
    int corners = -1, names = -1, arcs = -1;  // hudcorners, hudnames, huddamage: 1 shown, 0 left out, -1 (no line) as gamehud has it; the names shown (nametags.h)
    float nameSize = 1.0f;                    // hudnames' second number: the names' and the triangles' size, times the game's own pixels in an eye
    int goals = -1;                           // hudgoals, the objectives' own words: the same (the pause menu has them all along)
    float markerSize = 0.6f, edgeDeg = 50.0f, edgeDepth = 0.0f;  // (a marker stays on its own thing nearly to the lens' edge: EdgeOf; 0 m: held there at its thing's own distance)
    unsigned own = 0;       // a bit a panel with its own "hudpanel" line
    unsigned ownPart[kPanels] = {};  // which of its four numbers the line has
    Spot spot[kPanels] = {};
    float fit[4] = {1.0f, 1.0f, 0.0f, 0.0f};  // hudtagfit: the tags' pixels to the layout, corrected: x = x SX + OX, y = y SY + OY
    char bad[128] = "";     // the first line or number that couldn't be taken, for the log
};
// VR SETTINGS' GAME HUD as picked beside the pause menu (vrmenu.cpp): 1 on, 0 off, -1 not picked. Picked, it says what "gamehud" says otherwise.
inline std::atomic<int> g_picked{-1};
inline int Game(const Words& w) {
    const int picked = g_picked.load(std::memory_order_relaxed);
    return picked >= 0 ? picked : w.game;
}
// What of the game's own HUD is shown ("hudplace 0": all as the game has it).
inline bool Corners(const Words& w) { return w.place <= 0 || (w.corners < 0 ? Game(w) : w.corners) > 0; }
inline bool Names(const Words& w) { return w.place <= 0 || w.names != 0; }  // (over the men themselves they're no part of what the empty view is kept empty of)
inline bool Goals(const Words& w) { return w.place <= 0 || (w.goals < 0 ? Game(w) : w.goals) > 0; }
inline bool Arcs(const Words& w) { return (w.arcs < 0 ? Game(w) : w.arcs) > 0; }  // (without a word they go with the crosshair, as they always did)
inline bool Draws(const Words& w) { return w.place > 0 && (w.panels > 0 || w.markers > 0 || !Corners(w)); }
inline bool Tags(const Words& w) { return w.place > 0 && (w.markers > 0 || !Names(w)); }
inline bool Counts(const Words& w) { return w.place > 0 && w.count > 0 && Corners(w); }  // (nothing shows the count without the corner panels)
inline Spot SpotOf(const Words& w, int panel) {
    Spot s = kTable[w.panels == 2 ? 1 : 0][panel];
    if (w.own >> panel & 1u) {
        const Spot& o = w.spot[panel];
        const unsigned p = w.ownPart[panel];
        if (p & 1u)
            s.across = o.across;
        if (p & 2u)
            s.up = o.up;
        if (p & 4u)
            s.size = o.size;
        if (p & 8u)
            s.depth = o.depth;
    }
    return s;
}

namespace detail {
// The numbers after a word, most at most: how many; spoilt: something there that is no number, or none that ends.
inline int Numbers(const char* p, float* out, int most, bool& spoilt) {
    int n = 0;
    while (n < most) {
        while (*p == ' ' || *p == '\t')
            ++p;
        if (!*p || *p == '\r' || *p == '\n' || *p == '#' || *p == ';' || *p == '/')
            break;
        char* end = nullptr;
        const float v = std::strtof(p, &end);
        if (end == p || !std::isfinite(v)) {
            spoilt = true;
            break;
        }
        out[n++] = v;
        p = end;
    }
    return n;
}
inline void Complain(Words& w, const char* what, const char* line) {
    if (w.bad[0])
        return;
    std::snprintf(w.bad, sizeof(w.bad), "%s: \"%.60s\"", what, line);
    for (char* c = w.bad; *c; ++c)
        if (*c == '\r' || *c == '\n')
            *c = ' ';
}
// A number kept when it is one and within its reach.
inline bool Within(float v, float least, float most) { return std::isfinite(v) && v >= least && v <= most; }
}  // namespace detail

// A line of weapon.txt: true when it is one of these words' (then w has it). A word alone is 1. A number out of its reach leaves the one there was (bad says
// so).
inline bool ReadLine(const char* line, Words& w) {
    float v[4] = {};
    bool spoilt = false;
    const auto after = [line](const char* word) -> const char* {
        const char* at = weaponwords::WordAt(line, word);
        return at ? at + std::strlen(word) : nullptr;
    };
    const auto whole = [&](const char* rest, int most, int& out) {
        const int n = detail::Numbers(rest, v, 1, spoilt);
        if (!n && !spoilt)
            out = 1;
        else if (n && detail::Within(v[0], 0.0f, static_cast<float>(most)))
            out = static_cast<int>(v[0]);
        else
            detail::Complain(w, "not taken", line);
        return true;
    };
    if (const char* rest = after("hudplace"))
        return whole(rest, 1, w.place);
    if (const char* rest = after("hudpanels"))
        return whole(rest, 2, w.panels);
    if (const char* rest = after("hudcount"))
        return whole(rest, 1, w.count);
    if (const char* rest = after("hudlog"))
        return whole(rest, 1, w.log);
    if (const char* rest = after("gamehud"))
        return whole(rest, 1, w.game);
    if (const char* rest = after("hudcorners"))
        return whole(rest, 1, w.corners);
    if (const char* rest = after("hudnames")) {
        whole(rest, 1, w.names);
        if (!spoilt && detail::Numbers(rest, v, 2, spoilt) == 2) {
            if (detail::Within(v[1], 0.4f, 2.0f))
                w.nameSize = v[1];
            else
                detail::Complain(w, "not taken", line);
        }
        return true;
    }
    if (const char* rest = after("huddamage"))
        return whole(rest, 1, w.arcs);
    if (const char* rest = after("hudgoals"))
        return whole(rest, 1, w.goals);
    if (const char* rest = after("hudmarkers")) {
        const int n = detail::Numbers(rest, v, 4, spoilt);
        bool ok = !spoilt;
        if (!n && ok)
            w.markers = 1;
        if (n >= 1) {
            if (detail::Within(v[0], 0.0f, 1.0f))
                w.markers = static_cast<int>(v[0]);
            else
                ok = false;
        }
        const auto take = [&](int i, float least, float most, float& out) {
            if (n > i) {
                if (detail::Within(v[i], least, most))
                    out = v[i];
                else
                    ok = false;
            }
        };
        take(1, kLeastSize, kMostSize, w.markerSize);
        take(2, 5.0f, kMostAcross, w.edgeDeg);
        if (n > 3 && v[3] == 0.0f)
            w.edgeDepth = 0.0f;
        else
            take(3, kLeastDepth, kMostDepth, w.edgeDepth);
        if (!ok)
            detail::Complain(w, "not taken", line);
        return true;
    }
    if (const char* rest = after("hudtagfit")) {
        const int n = detail::Numbers(rest, v, 4, spoilt);
        if (n == 4 && detail::Within(v[0], 0.2f, 5.0f) && detail::Within(v[1], 0.2f, 5.0f) && detail::Within(v[2], -2.0f, 2.0f) && detail::Within(v[3], -2.0f, 2.0f))
            std::memcpy(w.fit, v, sizeof(v));
        else
            detail::Complain(w, "four numbers wanted", line);
        return true;
    }
    if (const char* rest = after("hudpanel")) {
        while (*rest == ' ' || *rest == '\t')
            ++rest;
        int panel = -1;
        for (int i = 0; i < kPanels; ++i) {
            const size_t n = std::strlen(kPanelName[i]);
            if (std::strncmp(rest, kPanelName[i], n) == 0 && !weaponwords::WordChar(rest[n]))
                panel = i, rest += n;
            if (panel >= 0)
                break;
        }
        if (panel < 0) {
            detail::Complain(w, "no panel of that name (ammo, compass, subtitles, prompt, hints, hit, rest, card, tips)", line);
            return true;
        }
        const int n = detail::Numbers(rest, v, 4, spoilt);
        bool ok = !spoilt && n > 0;
        const auto take = [&](int i, float least, float most, float& out) {
            if (n > i) {
                if (detail::Within(v[i], least, most)) {
                    out = v[i];
                    w.ownPart[panel] |= 1u << i;
                    w.own |= 1u << panel;
                } else {
                    ok = false;
                }
            }
        };
        take(0, -kMostAcross, kMostAcross, w.spot[panel].across);
        take(1, -kMostUp, kMostUp, w.spot[panel].up);
        take(2, kLeastSize, kMostSize, w.spot[panel].size);
        take(3, kLeastDepth, kMostDepth, w.spot[panel].depth);
        if (!ok)
            detail::Complain(w, "not taken", line);
        return true;
    }
    return false;
}

// ---- What a draw is ----
constexpr uint32_t kBlockBytes = 12800;  // the HUD's vertex constants, every draw's own block of them
constexpr int kHeadFloats = 20;          // what of them is looked at: 4 floats nothing is read from, then the matrix
constexpr uint64_t kIconPs = 0xd3ecc4db494e15b8ull, kMaskPs = 0x5bada304376d5246ull, kTextPs = 0x3e75fa4c5758a802ull, kBackdropPs = 0xded6289960c8ee81ull;
constexpr int kBc3 = 77;  // DXGI_FORMAT_BC3_UNORM

struct Clip {
    float m[16];
    float x, y;  // its origin in the layout
    bool tilted;
};
// The matrix of a draw's constants; false for one that can't be placed (no origin in front, a number that is none).
inline bool ReadClip(const float* cb, Clip& c) {
    std::memcpy(c.m, cb + 4, sizeof(c.m));
    for (float v : c.m)
        if (!std::isfinite(v))
            return false;
    if (std::fabs(c.m[15]) < 1e-6f)
        return false;
    c.x = c.m[3] / c.m[15];
    c.y = c.m[7] / c.m[15];
    c.tilted = std::fabs(c.m[12]) > 0.01f || std::fabs(c.m[13]) > 0.01f;
    return std::isfinite(c.x) && std::isfinite(c.y);
}

struct Seen {
    Clip clip{};
    uint64_t ps = 0;
    uint32_t count = 0;
    int width = 0, height = 0, format = 0;  // its first texture (asked for flat draws only)
};
enum class What : int { kAsBefore, kPanel, kHit, kMarker, kTag, kFlat, kOut, kWords };  // kOut: not drawn at all; kWords: the game's turned words

// ---- The world's tags, as the game placed them (hudgame.cpp) ----
struct Tag {
    float p[3] = {};    // the world point it stands for
    float n0[2] = {};   // where the layout has that point
    float n1[2] = {};   // where the layout has the tag's own origin
    bool edge = false;  // held at the layout's edge by the game
    uint32_t id = 0;    // the tag
    uint32_t at = 0;    // GetTickCount ms
};
constexpr float kTagNear = 0.0015f;                       // an origin this near a tag's is that tag's
// The orange triangle in an enemy vehicle's marker (Thunder Run's column): its glow stands at the tag's origin, the triangle itself, off the icons' sheet, is held by its own upper left corner: so
// many of the layout's pixels left of the origin and over it (62 draws of 2026-12-23, 280 to 470 m off, all within a pixel). Till then it was no tag's: left where the layout has it, squeezed, off
// its tank, while the glow alone stood on that.
constexpr float kTriangleLeft = 8.0f, kTriangleUp = 9.2f;
constexpr float kTagTextAcross = 0.10f, kTagTextUp = 0.14f;  // a text this near the last one's goes with it
constexpr int kTagTextDraws = 12;                         // ... this many draws after it at most
constexpr uint32_t kTagFreshMs = 100;
// Whether a moment is still within that many ms of now, by GetTickCount's round clock; one stamped after now was read (by the other thread) is.
inline bool Fresh(uint32_t now, uint32_t at, uint32_t ms) { return static_cast<int32_t>(now - at) <= static_cast<int32_t>(ms); }
constexpr float kFarOut = 3.0f;  // a flat draw's origin past this many half layouts from the middle: out of the picture

// The tag an origin belongs to: the nearest within reach; the draw before's own tag when it is within reach too; of two alike the first (the newest first
// in the list). -1 none.
inline int MatchTag(const Tag* tags, int count, float x, float y, uint32_t before) {
    int best = -1, same = -1;
    float bestD = 0.0f, sameD = 0.0f;
    for (int i = 0; i < count; ++i) {
        const float dx = std::fabs(tags[i].n1[0] - x), dy = std::fabs(tags[i].n1[1] - y);
        if (!(dx <= kTagNear && dy <= kTagNear))
            continue;
        const float d = dx + dy;
        if (best < 0 || d < bestD - 1e-6f)
            best = i, bestD = d;
        if (before && tags[i].id == before && (same < 0 || d < sameD - 1e-6f))
            same = i, sameD = d;
    }
    return same >= 0 ? same : best;
}

// ---- The eyes ----
struct Eyes {
    float pixels = 0.0f;   // an eye's picture, a square of the window's height
    float fov = 0.0f;      // the angle it is drawn across, radians
    float ipd = 0.0f;      // metres
    float right[2] = {}, up[2] = {};  // how far each eye's picture was moved off its middle (views.h OffCentre: shares of its size)
    bool Ok() const { return pixels >= 64.0f && pixels <= 16384.0f && fov > 0.2f && fov < 3.0f; }
};
// How far across a marker stays on its own thing (degrees), and is held from there on: Words::edgeDeg, in a headset with a narrower picture as much less as it takes to be seen there whole.
// (40 till 2026-12-23: a tank was seen out to 53, its mark 13 degrees beside it.)
constexpr float kEdgeRoom = 4.0f;
inline float EdgeOf(float edgeDeg, const Eyes& e) {
    return e.Ok() ? std::fmin(edgeDeg, std::fmax(0.5f * e.fov / kDegree - kEdgeRoom, 20.0f)) : edgeDeg;
}
struct Head {
    float rows[9] = {};  // right, up, back
    float eye[3] = {};
    bool ok = false;
};

// Where a world point is seen from the middle of the two eyes: right, up, forward (metres).
inline void From(const Head& h, const float* p, float* out) {
    const float d[3] = {p[0] - h.eye[0], p[1] - h.eye[1], p[2] - h.eye[2]};
    for (int k = 0; k < 3; ++k)
        out[k] = h.rows[3 * k] * d[0] + h.rows[3 * k + 1] * d[1] + h.rows[3 * k + 2] * d[2];
    out[2] = -out[2];
}

// Where each eye has a draw's anchor: the tangents across and up from its own middle, or one direction for both and a depth.
struct Aim {
    bool each = false;
    float across[2] = {}, up[2] = {};
    float depth = 0.0f;
    bool held = false;  // off the view: held at its edge
};
// A world point in each eye's own picture; one off the view (past the ellipse edgeDeg across and kEdgeUp of that up and down, or behind: the game itself still
// draws it, at its own picture's edge) held on that ellipse on its own side, as far away as it is (edgeDepth 0: no jump, in its depth either, as it gets
// there) or edgeDepth metres away.
inline Aim AimAt(const Head& h, float ipd, const float* p, float edgeDeg, float edgeDepth) {
    Aim a;
    float v[3];
    From(h, p, v);
    float d = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!(d > 1e-4f))
        v[0] = v[1] = 0.0f, v[2] = d = kNearestTag;
    if (d < kNearestTag) {
        for (float& c : v)
            c *= kNearestTag / d;
        d = kNearestTag;
    }
    const float side = std::hypot(v[0], v[1]);
    const float away = std::atan2(side, v[2]) / kDegree;  // 0 ahead, 180 behind
    const float cx = side > 1e-6f ? v[0] / side : 0.0f, cy = side > 1e-6f ? v[1] / side : -1.0f;  // (straight behind: below)
    const float edgeUp = kEdgeUp * edgeDeg, reach = 1.0f / std::sqrt(cx * cx / (edgeDeg * edgeDeg) + cy * cy / (edgeUp * edgeUp));
    a.held = away > reach;
    if (a.held && edgeDepth <= 0.0f) {
        const float out = d * std::sin(reach * kDegree);
        v[0] = out * cx, v[1] = out * cy, v[2] = d * std::cos(reach * kDegree);
    } else if (a.held) {
        const float t = std::tan(reach * kDegree);
        a.across[0] = a.across[1] = t * cx;
        a.up[0] = a.up[1] = t * cy;
        a.depth = edgeDepth;
        return a;
    }
    a.each = true;
    for (int e = 0; e < 2; ++e) {
        a.across[e] = (v[0] + (e == 0 ? 0.5f : -0.5f) * ipd) / v[2];
        a.up[e] = v[1] / v[2];
    }
    a.depth = d;
    return a;
}

// ---- A draw's viewports ----
struct Placed {
    float x0 = 0.0f, y0 = 0.0f;  // the layout's point that goes there
    float size = 1.0f;           // times the layout's own pixels
    Aim aim;
    bool whole = true;           // on whole pixels (text that stands still stays as sharp; a thing of the world glides)
};
constexpr float kFurthestPixel = 32000.0f;  // Direct3D 11's viewports end at 32767

// Both eyes' viewports for it on the window: the left eye's at its left. shift: each eye's share of the depth in pixels, for a direction that is one for both.
inline bool Viewports(const Eyes& e, const Placed& p, int shift, eyefx::Viewport out[2]) {
    if (!e.Ok() || !(p.size > 0.0f))
        return false;
    const float E = e.pixels, T = std::tan(0.5f * e.fov);
    const float w = p.whole ? std::round(2.0f * p.size * E) : 2.0f * p.size * E, h = p.whole ? std::round(p.size * E) : p.size * E;
    for (int i = 0; i < 2; ++i) {
        float cx = 0.5f * E * (1.0f + p.aim.across[i] / T) - e.right[i] * E, cy = 0.5f * E * (1.0f - p.aim.up[i] / T) + e.up[i] * E;
        if (!p.aim.each)
            cx += i == 0 ? static_cast<float>(shift) : -static_cast<float>(shift);
        float x = cx - 0.5f * w * (1.0f + p.x0), y = cy - 0.5f * h * (1.0f - p.y0);
        if (p.whole)
            x = std::round(x), y = std::round(y);
        x += i == 0 ? 0.0f : E;
        if (!std::isfinite(x) || !std::isfinite(y) || x < -kFurthestPixel || y < -kFurthestPixel || x + w > kFurthestPixel || y + h > kFurthestPixel || w < 1.0f ||
            h < 1.0f)
            return false;
        out[i] = {x, y, w, h};
    }
    return true;
}

// A scissor rectangle the game set with its own viewport, where the same draw's other viewport puts it: outward to whole pixels.
inline eyefx::Rect PlaceRect(const eyefx::Rect& r, const eyefx::Viewport& from, const eyefx::Viewport& to) {
    if (!(from.w > 0.0f) || !(from.h > 0.0f))
        return {0, 0, 0, 0};
    const double kx = static_cast<double>(to.w) / from.w, ky = static_cast<double>(to.h) / from.h;
    const auto X = [&](long v) { return std::clamp(to.x + (static_cast<double>(v) - from.x) * kx, -1e6, 1e6); };
    const auto Y = [&](long v) { return std::clamp(to.y + (static_cast<double>(v) - from.y) * ky, -1e6, 1e6); };
    // (A hair off a whole pixel by the sums is that pixel.)
    return {static_cast<long>(std::floor(X(r.left) + 1e-3)), static_cast<long>(std::floor(Y(r.top) + 1e-3)), static_cast<long>(std::ceil(X(r.right) - 1e-3)),
            static_cast<long>(std::ceil(Y(r.bottom) - 1e-3))};
}

// ---- The corner panels' own place in the layout ----
// Each corner panel starts with its backdrop, always at the same place of it. At 4800 x 2400 the ammo's stood at (0.911, -0.917) and the compass's at (-1.000,
// -0.928) in every frame recorded from 2026-11-16 on; at 4320 x 2160 (2026-11-05) both stood 0.076 further in. So the panel's anchor goes with its backdrop:
// taken as it is first seen, and again only once it has stood elsewhere for a while (its small swaying isn't followed).
inline constexpr float kBackdrop[2][2] = {{0.9109f, -0.9168f}, {-1.0f, -0.928f}};
constexpr float kBackdropMoved = 0.012f;
constexpr int kBackdropFrames = 20;
struct Corner {
    float dx = 0.0f, dy = 0.0f;
    bool known = false;
    int elsewhere = 0;
};
// True when the place taken changed.
inline bool NoteBackdrop(Corner& c, int panel, float x, float y) {
    if (panel != kAmmo && panel != kCompass)
        return false;
    const float dx = x - kBackdrop[panel][0], dy = y - kBackdrop[panel][1];
    if (!(std::fabs(dx) < 0.35f && std::fabs(dy) < 0.35f))
        return false;
    if (c.known && std::fabs(dx - c.dx) <= kBackdropMoved && std::fabs(dy - c.dy) <= kBackdropMoved) {
        c.elsewhere = 0;
        return false;
    }
    if (c.known && ++c.elsewhere < kBackdropFrames)
        return false;
    c = {dx, dy, true, 0};
    return true;
}

// ---- A frame's draws, one after the other ----
// What is remembered from one to the next; Start at the frame's first.
struct Run {
    bool identity = false;             // the draw before was one of the game's whole-layout quads
    bool marker = false;               // the draw before was a marker's
    float markerX = 0.0f, markerY = 0.0f;
    int tagDraws = 0;                  // draws since the last one a tag was found for (0 none yet)
    Tag tag{};
    int panel = -1;                    // the flat panel the draw before went to
    float panelX = 0.0f, panelY = 0.0f;
    int wording = -1;                  // the panel of the draw before when it was the game's words
    float wordX = 0.0f, wordY = 0.0f;
    bool box = false;                  // this frame has drawn the middle's words' box, so high
    float boxY = 0.0f;
    void Start() { *this = Run{}; }
};
struct Env {
    Words words{};
    Eyes eyes{};
    Head head{};
    const Tag* tags = nullptr;  // this frame's, the newest first
    int tagCount = 0;
    bool tagsRead = false;  // the game's tag code is hooked: a flat draw with no tag is a panel's
    bool onFoot = false;
    bool flat = true;       // flat draws are placed too (not under a blur that may be the pause menu's)
    bool subtitles = false; // of all the flat draws the subtitles' alone (a scripted scene)
    bool qte = false;       // a quick-time event waits for its button: its prompt too, there and in a seat
    int maskPanel = -1;     // the words' own mask in the last frame: whose, and where
    float maskX = 0.0f, maskY = 0.0f;
    bool box = false;       // the middle's words' own box in the last frame (BoxAt), and how high
    float boxY = 0.0f;
    bool aimKnown = false;  // the gun's aim, seen from the head: right, up, forward
    float aim[3] = {};
    Corner corner[2] = {};  // the ammo's and the compass's
};
struct Decision {
    What what = What::kAsBefore;
    int panel = -1;
    int tag = -1;       // Env::tags' (a text that goes with the last one: that one's, or -1 when it is gone)
    Placed at{};
    bool backdrop = false;
    bool mask = false;  // the words' own mask (Env::maskPanel's next)
    bool box = false;   // the middle's words' own box (Env::box's next)
};

inline float FlatSize(float size, float eyePixels) { return size * eyePixels / kMeasuredEye; }
// In a picture made wider for its lens (more pixels, as many to a degree) a piece is to be as big as before: this share of what the eye's pixels alone make it. A view narrower
// than the measured one is another thing (a zoom, seen on the same screen): 1.
inline float WiderBy(const Eyes& e) { return e.Ok() ? std::fmin(kMeasuredTan / std::tan(0.5f * e.fov), 1.0f) : 1.0f; }
inline float FlatSize(float size, const Eyes& e) { return FlatSize(size, e.pixels) * WiderBy(e); }
// A piece that goes with the layout (the corner panels, drawn turned: their share of the window) likewise.
inline float LayoutSize(float size, const Eyes& e) { return size * WiderBy(e); }

inline Placed OnPanel(const Spot& s, float size, float dx = 0.0f, float dy = 0.0f) {
    Placed p;
    p.x0 = s.x0 + dx, p.y0 = s.y0 + dy;
    p.size = size;
    p.aim.across[0] = p.aim.across[1] = std::tan(s.across * kDegree);
    p.aim.up[0] = p.aim.up[1] = std::tan(s.up * kDegree);
    p.aim.depth = s.depth;
    return p;
}

// Subtitles: text in the layout's middle under this. Filmed 2026-12-22: one line at y -0.904, 50 degrees under the middle of an eye's square, past what a headset
// shows; a line is some 0.03 high, so four of them start at -0.8. The one in the recorded draws: twelve letters at (-0.019, -0.829).
constexpr float kSubtitlesUnder = -0.78f;
inline bool SubtitleAt(const Seen& s) { return s.ps == kTextPs && !s.clip.tilted && std::fabs(s.clip.x) < 0.35f && s.clip.y < kSubtitlesUnder && s.clip.y > -1.0f; }

// A quick-time event's prompt: the flat pieces low in the layout's middle (the game's QuickTimeEvent stands centred at its bottom edge), none as wide as half the
// layout (a shape's points are 16-bit numbers about its middle, so its matrix has its width; text's isn't one).
constexpr float kPromptsWidest = 0.5f / 32767.0f;
inline bool PromptAt(const Seen& s) {
    const Clip& c = s.clip;
    return !c.tilted && std::fabs(c.x) < 0.35f && c.y < -0.5f && c.y > -1.0f && (s.ps == kTextPs || std::fabs(c.m[0]) < kPromptsWidest);
}

// The game's own words in the middle of the view, under its cross: a blue box of two draws, its text, its key's picture. Seen 2026-12-23: "TAKE CONTROL OF THE TANK" (the box at (-0.088,
// -0.118), the text from (-0.157, -0.125)) and, in the gunship's camera, "PRESS [E] CALL IN CLOSE AIR SUPPORT" ((-0.102, -0.267); (-0.072, -0.285), (-0.038, -0.285), the key (-0.056, -0.291)).
// Laid with the whole layout over an eye's square they stood half as wide as they are. They stay where they are, in their own shape: about the height kMiddleY, which stays where the
// layout has it. In a seat every such piece (nothing else flat stands there in a tank's; the jet's own display never gets here), on foot only what stands in such a box: a launcher's
// sight may lie there too.
constexpr uint64_t kBoxGlowPs = 0x2372326c044f75dbull;
constexpr float kMiddleY = -0.2f, kMiddleSize = 0.8f, kMiddleTop = -0.05f, kInBox = 0.1f;
inline bool InMiddle(const Clip& c) { return !c.tilted && std::fabs(c.x) < 0.35f && c.y >= -0.5f && c.y < kMiddleTop; }
// Above the cross stands the game's one message, "MISSION FAILED": its box at (0, 0.124), 0.20 wide, its words at 0.13 and 0.10 (seen 2026-12-23 in the jet's camera). By its box
// alone, wherever he is: a display's own flat words lie in that column too.
constexpr float kHighLow = 0.04f, kHighTop = 0.30f, kHighY = 0.12f;
inline bool AboveMiddle(const Clip& c) { return !c.tilted && std::fabs(c.x) < 0.35f && c.y > kHighLow && c.y < kHighTop; }
inline bool BoxLike(const Seen& s) { return (s.ps == kBackdropPs || s.ps == kBoxGlowPs) && s.count == 6 && (InMiddle(s.clip) || AboveMiddle(s.clip)); }
inline bool BoxAt(const Seen& s) { return BoxLike(s) && s.width == 128 && s.height == 64 && s.format == 28; }
inline bool MiddleWords(const Seen& s, const Env& env, const Run& run) {
    const bool high = AboveMiddle(s.clip);
    if (!high && !InMiddle(s.clip))
        return false;
    if (BoxAt(s))
        return true;
    if (s.ps != kTextPs && !(s.ps == kIconPs && s.count == 6 && s.format == 28))  // (a key's picture isn't packed; a mark of the world's is)
        return false;
    return (!env.onFoot && !high) || (run.box && std::fabs(s.clip.y - run.boxY) < kInBox) || (env.box && std::fabs(s.clip.y - env.boxY) < kInBox);
}
inline Placed InTheMiddle(const Words& w, const Eyes& eyes, bool high = false) {
    Placed p;
    p.y0 = high ? kHighY : kMiddleY;
    p.size = FlatSize(kMiddleSize, eyes);
    p.aim.up[0] = p.aim.up[1] = p.y0 * std::fmin(std::tan(0.5f * eyes.fov), kMeasuredTan);  // (no further off the middle in a picture made wider for its lens)
    p.aim.depth = SpotOf(w, kPrompt).depth;
    return p;
}

// The flat panel a piece at (x, y) of the layout belongs to; -1: the middle, as before.
inline int FlatPanel(float x, float y) {
    if (std::fabs(x) < 0.35f) {
        if (y < kSubtitlesUnder)
            return kSubtitles;
        if (y < -0.5f)
            return kPrompt;
        return y <= 0.5f ? -1 : kRest;
    }
    if (y < -0.8f && std::fabs(x) > 0.85f)
        return x > 0.0f ? kAmmo : kCompass;  // (beside the corner panels: with them)
    return x < 0.0f && y > 0.3f ? kHints : kRest;
}
// "rest" and "hints" for a piece at (x, y): held by its own place, at as much of the corner's angle as it is out towards that corner, so it stays on its own side
// and nothing between the middle and an edge is thrown past the other. Text in the middle column is centred: that stays centred.
inline Spot RestSpot(Spot s, float x, float y) {
    const float sx = std::fabs(x) < 0.35f ? 0.0f : std::clamp(x / s.x0, -1.0f, 1.0f), sy = std::clamp(y / s.y0, -1.0f, 1.0f);
    s.across *= sx, s.up *= sy;
    s.x0 = sx == 0.0f ? 0.0f : x, s.y0 = y;
    return s;
}

// How far a turned draw is turned about the layout's level: its matrix's third column, which no scale of the piece's own is in (m[6] is -4.51 times the sine: the
// HUD's own 25 degree lens). The corner panels (Ammo, Compass, HudBackgroundWidget) -15 degrees, -1.17; the game's words 5 either way, 0.39.
constexpr float kCornerTurn = -0.78f, kWordsTurnLeast = 0.2f, kWordsTurnMost = 0.6f;
inline bool Turned(const Clip& c) { return c.tilted && std::fabs(c.m[15]) > 1000.0f && std::fabs(c.m[2]) > 0.3f; }
// A piece of the two corner panels (all of them turned but the compass's own mask): which, -1 for any other draw.
inline int CornerOf(const Seen& s) {
    const Clip& c = s.clip;
    if (c.tilted)
        return Turned(c) && c.y < -0.6f && c.m[6] < kCornerTurn ? (c.m[2] > 0.0f ? kAmmo : kCompass) : -1;
    return s.ps == kMaskPs && c.x < -0.7f && c.y < -0.7f ? kCompass : -1;
}
// The game's own words by how their movie turns them (degrees about the level and about the upright): LogMessage -5 -15 in the lower left, TooltipMessage -5 15 in
// the lower right, ObjectiveMessage 5 -15 in the upper left. Their panel; -1 for any other draw.
inline int WordingOf(const Clip& c) {
    const float turn = std::fabs(c.m[6]);
    if (!Turned(c) || turn < kWordsTurnLeast || turn > kWordsTurnMost)
        return -1;
    if (c.m[6] > 0.0f)
        return c.m[2] < 0.0f && c.y > 0.0f ? kHints : -1;
    return c.y < 0.0f ? (c.m[2] < 0.0f ? kCard : kTips) : -1;
}
// The tips' text is cut by a mask (of the three movies theirs alone has one), drawn flat as the compass's is, by the same shader: right after their first piece,
// or where the last frame's was. Whose words' it is; -1: none's. It must go where they go: without it, or with it elsewhere, none of their text shows.
inline int WordsMask(const Seen& s, const Env& env, const Run& run) {
    const Clip& c = s.clip;
    if (c.tilted || s.ps != kMaskPs)
        return -1;
    if (run.wording == kTips)
        return std::fabs(c.x - run.wordX) < 0.7f && std::fabs(c.y - run.wordY) < 0.35f ? kTips : -1;
    return env.maskPanel >= 0 && std::fabs(c.x - env.maskX) < 0.01f && std::fabs(c.y - env.maskY) < 0.01f ? env.maskPanel : -1;
}
// Where a tag's thing is by the newest there is of it: the draws may be of the game's update before, and the thing walks on.
inline const Tag& Newest(const Env& env, const Tag& t) {
    for (int i = 0; i < env.tagCount; ++i)
        if (env.tags[i].id == t.id)
            return env.tags[i];
    return t;
}

inline Decision Decide(const Seen& s, const Env& env, Run& run) {
    Decision d;
    const Clip& c = s.clip;
    const Words& w = env.words;
    const bool wasIdentity = run.identity, wasMarker = run.marker;
    run.identity = run.marker = false;
    if (run.tagDraws)
        ++run.tagDraws;
    const auto corner = [&](int panel) {
        if (w.panels <= 0)
            return;
        d.what = What::kPanel;
        d.panel = panel;
        const Corner& k = env.corner[panel];
        const Spot spot = SpotOf(w, panel);
        d.at = OnPanel(spot, spot.size, k.dx, k.dy);
    };
    // The game's words, turned: on their panels wherever the soldier is, a seat and a scripted scene among it, and never left out.
    if (const int word = c.tilted ? WordingOf(c) : WordsMask(s, env, run); word >= 0) {
        run.panel = -1;
        run.wording = word, run.wordX = c.x, run.wordY = c.y;
        d.mask = !c.tilted;
        if (w.panels <= 0)
            return d;
        d.what = What::kWords;
        d.panel = word;
        const Spot spot = SpotOf(w, word);
        d.at = OnPanel(spot, spot.size);
        return d;
    }
    // The two corner panels, turned, and the compass's own mask, the one flat draw of it.
    if (const int panel = CornerOf(s); c.tilted || panel >= 0) {
        run.wording = -1;
        if (c.tilted)
            run.panel = -1;
        if (panel < 0)
            return d;
        if (!Corners(w)) {
            d.what = What::kOut;
            d.panel = panel;
            return d;
        }
        if (env.subtitles)
            return d;
        corner(panel);
        d.backdrop = c.tilted && s.ps == kBackdropPs;
        return d;
    }
    run.wording = -1;
    // (A subtitle is on its panel wherever the soldier is, a seat and a scripted scene among it.)
    const bool subtitle = SubtitleAt(s) && (run.panel < 0 || run.panel == kSubtitles || std::fabs(c.y - run.panelY) >= 0.35f || std::fabs(c.x - run.panelX) >= 0.35f);
    const bool prompt = env.qte && PromptAt(s);  // (a quick-time event's: there too, while one waits)
    if (!env.flat || (env.subtitles && !subtitle && !prompt))
        return d;
    // The hit indicator (only when it is kept: "hitmarkers 1").
    if (s.width == 16 && s.height == 16 && s.format == kBc3 && s.count % 6 == 0 && s.count <= 48 && std::fabs(c.x) < 0.25f && std::fabs(c.y) < 0.25f) {
        if (w.panels > 0) {
            Spot spot = SpotOf(w, kHit);
            d.what = What::kHit;
            d.panel = kHit;
            d.at = OnPanel(spot, FlatSize(spot.size, env.eyes));
            if (env.aimKnown && env.aim[2] > 0.1f)
                for (int e = 0; e < 2; ++e)
                    d.at.aim.across[e] += env.aim[0] / env.aim[2], d.at.aim.up[e] += env.aim[1] / env.aim[2];
        }
        return d;
    }
    if (std::fabs(c.m[0]) > 0.5f && std::fabs(c.m[5]) > 0.5f) {
        run.identity = true;  // (a quad over the whole layout)
        run.panel = -1;
        return d;
    }
    // (A name put out of the picture by hudgame.cpp, or anything else that far out: nothing of it shows, and no panel is to fetch it in.)
    if (std::fabs(c.x) > kFarOut || std::fabs(c.y) > kFarOut) {
        run.panel = -1;
        return d;
    }
    const auto onTag = [&](const Tag& t) {
        d.what = What::kTag;
        d.at.x0 = t.n0[0], d.at.y0 = t.n0[1];
        d.at.size = FlatSize(w.markerSize, env.eyes);
        d.at.aim = AimAt(env.head, env.eyes.ipd, Newest(env, t).p, EdgeOf(w.edgeDeg, env.eyes), w.edgeDepth);
        d.at.whole = !d.at.aim.each;
        run.panel = -1;
    };
    if (w.markers > 0 && env.head.ok && !env.subtitles) {
        const uint32_t before = run.tagDraws ? run.tag.id : 0;
        int i = MatchTag(env.tags, env.tagCount, c.x, c.y, before);
        if (s.ps == kIconPs && s.count == 6 && s.format == kBc3 && s.width == 4096 && s.height == 128 && env.eyes.pixels > 0.0f) {
            const float x = c.x + kTriangleLeft / env.eyes.pixels, y = c.y - 2.0f * kTriangleUp / env.eyes.pixels;  // (the layout: twice as wide as high)
            if (before && std::fabs(run.tag.n1[0] - x) <= kTagNear && std::fabs(run.tag.n1[1] - y) <= kTagNear) {
                onTag(run.tag);  // (right after its glow: the very tag, whatever the last moments' others say)
                return d;
            }
            // (Its corner may lie where its own tag's origin was a moment ago, as the view turns: the newer of the two is it.)
            if (const int k = MatchTag(env.tags, env.tagCount, x, y, before); k >= 0 && (i < 0 || k < i))
                i = k;
        }
        if (i >= 0) {
            d.tag = i;
            run.tag = env.tags[i];
            run.tagDraws = 1;
            onTag(env.tags[i]);
            return d;
        }
        if (run.tagDraws && run.tagDraws <= kTagTextDraws + 1 && s.ps == kTextPs && std::fabs(c.x - run.tag.n1[0]) <= kTagTextAcross &&
            std::fabs(c.y - run.tag.n1[1]) <= kTagTextUp) {
            onTag(run.tag);
            return d;
        }
    }
    // A marker of the world with no tag read: far away where the layout has it, its shape and size right.
    if (s.ps == kIconPs && s.count == 6 && s.format == kBc3 &&
        ((s.width == 128 && s.height == 32) ||
         (s.width == 4096 && s.height == 128 && wasMarker && std::fabs(c.x - run.markerX) < 1e-3f && std::fabs(c.y - run.markerY) < 1e-3f))) {
        run.marker = true;
        run.markerX = c.x, run.markerY = c.y;
        run.panel = -1;
        if (w.markers > 0) {
            d.what = What::kMarker;
            d.at.x0 = c.x, d.at.y0 = c.y;
            d.at.size = FlatSize(w.markerSize, env.eyes);
            const float t = std::tan(0.5f * env.eyes.fov);
            for (int e = 0; e < 2; ++e)
                d.at.aim.across[e] = c.x * t, d.at.aim.up[e] = c.y * t;
            d.at.aim.depth = kFarMarker;
        }
        return d;
    }
    if (wasIdentity && s.ps == kTextPs && !subtitle && !prompt && !env.tagsRead)
        return d;  // (it may be a name of the world's: as before while no tag can say whose. The recorded subtitle comes after such a quad too)
    d.what = What::kFlat;
    if (w.panels > 0 && !prompt && !subtitle && (env.tagsRead || !env.onFoot || BoxAt(s)) && MiddleWords(s, env, run)) {
        run.panel = -1;
        d.box = BoxAt(s);
        if (d.box)
            run.box = true, run.boxY = c.y;
        d.panel = kPrompt;
        d.at = InTheMiddle(w, env.eyes, AboveMiddle(c));
        return d;
    }
    // (With no tag read it may be a name. In a seat it may be the vehicle's own display, laid out as one picture: the hints, the objectives and the prompts of a
    // seat are the words above, the world's tags and the quick-time event's. As before, both.)
    if (((!env.tagsRead || !env.onFoot) && !subtitle && !prompt) || w.panels <= 0)
        return d;
    const bool button = prompt && s.ps != kTextPs;  // (its button's own shapes are never a subtitle's)
    const bool with = run.panel >= 0 && std::fabs(c.x - run.panelX) < 0.35f && std::fabs(c.y - run.panelY) < 0.35f && !(button && run.panel == kSubtitles);
    const int panel = with ? run.panel : button ? kPrompt : FlatPanel(c.x, c.y);
    if (panel < 0) {
        run.panel = -1;
        return d;
    }
    if (!with)
        run.panelX = c.x, run.panelY = c.y;
    run.panel = panel;
    d.panel = panel;
    Spot spot = SpotOf(w, panel);
    if (panel == kRest || panel == kHints)
        spot = RestSpot(spot, run.panelX, run.panelY);
    const bool beside = panel == kAmmo || panel == kCompass;
    d.at = OnPanel(spot, beside ? LayoutSize(spot.size, env.eyes) : FlatSize(spot.size, env.eyes), beside ? env.corner[panel].dx : 0.0f, beside ? env.corner[panel].dy : 0.0f);
    return d;
}
// In the jet, whose display is its own: of the game's words the objective's, left out as everywhere (Goals), and its message above the cross in its own shape. All else as it is.
inline Decision DecideInJet(const Seen& s, const Env& env, Run& run) {
    Decision d;
    if (env.words.panels <= 0)
        return d;
    if (s.clip.tilted) {
        if (WordingOf(s.clip) == kHints && !Goals(env.words))
            d.what = What::kWords, d.panel = kHints;
        return d;
    }
    if (!AboveMiddle(s.clip) || !MiddleWords(s, env, run))
        return d;
    d.what = What::kFlat;
    d.panel = kPrompt;
    d.box = BoxAt(s);
    if (d.box)
        run.box = true, run.boxY = s.clip.y;
    d.at = InTheMiddle(env.words, env.eyes, true);
    return d;
}
inline bool Moves(const Decision& d) { return d.what != What::kAsBefore && d.what != What::kOut && (d.what != What::kFlat || d.panel >= 0); }

// ---- When ----
struct Play {
    bool jet = false;       // Going Hunting's jet seats: their own HUD's words (jethud.h, podrun.cpp)
    bool scene = false;     // a scripted scene: the game's own camera
    bool onFoot = false;    // the player's soldier on foot
    bool seatPlay = false;  // in a seat (a vehicle's, a gun's) and no menu up, by the game's own word (menustate.h): both pictures blurred there are a fight's
    bool tagsRead = false;  // the tag hooks are in
    bool qte = false;       // a quick-time event waits for its button
};
enum class Gate : int { kNo, kSubtitles, kTilted, kAll };
// Which draws may be placed now. The pictures both blurred with the soldier there is the pause menu, or a heavy suppression. The menu's frames have none of the
// corner panels (CornerOf; left out or not, they come with the HUD), a fight's have: after a frame that had one all of it stays placed, after one that hadn't the
// turned draws alone. (The menu's own first frame, after the HUD's last, has all its pieces in the layout's middle, which is left alone anyway.) With no soldier
// (5 s after a death the whole HUD is still drawn) only on from a frame that had a corner panel: the main menu after a mission has none. In a scripted scene the
// words, the subtitles and a quick-time event's prompt alone, not under the menu's blur.
inline Gate MayPlace(const Play& p, int blurredPictures, bool soldier, bool lastHadCorner) {
    if (p.jet)
        return Gate::kNo;
    if (p.scene)
        return blurredPictures >= 2 ? Gate::kNo : Gate::kSubtitles;
    if (lastHadCorner)
        return Gate::kAll;
    return !soldier ? Gate::kNo : blurredPictures >= 2 && !p.seatPlay ? Gate::kTilted : Gate::kAll;  // (a tank's seat has no corner panel to tell a fight by)
}

// The corner panels left out: always, a scripted scene and a death's last seconds among it, and in the jet too: after a lost try there the level's load leaves the compass's corner
// standing (2026-12-23). Its own display has nothing that CornerOf takes.
inline bool LeavesCorners(const Words& w, const Play&) { return !Corners(w); }

// ---- The ammo count ----
// What the HUD is to show for a slot in place of the game's own number: the game's when the asker isn't for the soldier on foot (a vehicle's gun: its own
// numbers), when it has none (none answered, or below 0), or when the mod knows none.
inline int CountShown(bool answered, bool onFoot, bool on, int game, bool known, int mods) {
    return on && answered && onFoot && game >= 0 && known && mods >= 0 ? mods : game;
}

// A slot's rounds in one word, from the drawing thread to the game's: when | known | loaded | spare. Older than kRoundsFreshMs: not known any more.
constexpr uint32_t kRoundsFreshMs = 500;
inline uint64_t PackRounds(int loaded, int spare, uint32_t tick) {
    if (loaded < 0 || loaded >= 1 << 14 || spare < 0 || spare >= 1 << 17)
        return 0;
    return static_cast<uint64_t>(tick) << 32 | 1u << 31 | static_cast<uint32_t>(loaded) << 17 | static_cast<uint32_t>(spare);
}
inline bool UnpackRounds(uint64_t v, uint32_t tick, int& loaded, int& spare) {
    if (!(v >> 31 & 1u) || !Fresh(tick, static_cast<uint32_t>(v >> 32), kRoundsFreshMs))
        return false;
    loaded = static_cast<int>(v >> 17 & 0x3FFF);
    spare = static_cast<int>(v & 0x1FFFF);
    return true;
}

// ---- The game's code (addresses of the original build, bf3_mem.exe; the 2026-12-10 update's beside them) ----
//   0091EAB0  the rounds loaded for a slot, as the HUD shows them (thiscall: the slot, where to, whether for the soldier on foot; al: answered). One caller.
//   00923020  the spare ones, alike. Two callers.
//   00950FC0  a world tag's place in the layout (thiscall: the tag, its place, a second one, its distance; al: ahead). One caller, the tags' updater.
//   0094FAF0  that place on its way from where the tag was (thiscall on the tag: the seconds, the place, whether scaled to a small window). Two callers.
// And, only read: 00955C41, where the updater takes the interface's own rectangle (its global in the instruction, 006A8BA0 its +1A0: left, top, width and
// height, a word each) and its left off the place: the pixels a tag is drawn at are that rectangle's.
struct Place {
    const char* what;
    uint32_t old, now;
    const char* code;
};
enum : int { kLoadedAt, kSpareAt, kTagPlaceAt, kTagFlyAt, kHookCount, kRectAt = kHookCount, kRectOfAt, kPlaceCount };
inline constexpr Place kPlaces[kPlaceCount] = {
    {"the rounds loaded", 0x0091EAB0, 0x009FCA90,
     "81 EC 14 02 00 00 56 E8 ?? ?? ?? ?? 8B F0 85 F6 75 0C 32 C0 5E 81 C4 14 02 00 00 C2 0C 00 57 8B CE E8 ?? ?? ?? ?? 8B F8 85 FF 75 0D 5F 32 C0 5E 81 C4 14 02 "
     "00 00 C2 0C 00 80 BC 24"},
    {"the spare rounds", 0x00923020, 0x00A01000,
     "56 E8 ?? ?? ?? ?? 8B F0 85 F6 75 06 32 C0 5E C2 0C 00 8B CE E8 ?? ?? ?? ?? 85 C0 74 EF 80 7C 24 10 00 74 53 8B 88 5C 03 00 00 85 C9 74 6A F6 41 0D 04 74 16 "
     "8B 44 24 08 50 E8"},
    {"a tag's place", 0x00950FC0, 0x00A2EF80,
     "55 8B EC 83 E4 F0 83 EC 34 8B 41 04 53 56 57 8B 7D 08 80 BF A1 02 00 00 00 89 4C 24 10 89 44 24 14 74 2F 8B 8F F8 00 00 00 8B 45 10 89 08 8B 97 FC 00 00 00 "
     "89 50 04 8B 45 0C"},
    {"a tag's way", 0x0094FAF0, 0x00A2DAB0,
     "0F 57 E4 83 EC 10 56 8B 74 24 1C 57 8B F9 F3 0F 10 87 E4 00 00 00 0F 2F C4 0F 86 0A 01 00 00 8A 87 D0 02 00 00 8B CE 84 C0 0F 85 EF 00 00 00 8D 8F F0 00 00 "
     "00"},
    {"the interface's rectangle", 0x00955C41, 0x00A33C01, "8B 0D ?? ?? ?? ?? B8 00 80 00 00 66 89 84 24 50 01 00 00 F3 0F 11 84 24 A4 00 00 00 E8 ?? ?? ?? ?? 0F B7 08 F3 0F 10 44 24 18"},
    {"where the rectangle is", 0x006A8BA0, 0x006A90F0, "8D 81 A0 01 00 00 C3 CC CC CC CC CC CC CC CC CC 83 EC 18"},
};
constexpr uint32_t kRectGlobal = 2, kRectIn = 0x1A0;  // the global's address in kRectAt's first instruction; the rectangle in what it points to
struct Call {
    uint32_t old, now;
    int to;
};
inline constexpr Call kCalls[] = {
    {0x00926D25, 0x00A04D05, kLoadedAt}, {0x0092402A, 0x00A0200A, kSpareAt}, {0x00926D7D, 0x00A04D5D, kSpareAt},
    {0x00955BD6, 0x00A33B96, kTagPlaceAt}, {0x00955BED, 0x00A33BAD, kTagFlyAt}, {0x009525B2, 0x00A30572, kTagFlyAt},
    {0x00955C5D, 0x00A33C1D, kRectOfAt},
};
inline uint32_t At(gamebuild::Build b, uint32_t old, uint32_t now) { return b == gamebuild::kOriginal ? old : b == gamebuild::kUpdate1210 ? now : 0; }
inline uint32_t At(gamebuild::Build b, int place) { return At(b, kPlaces[place].old, kPlaces[place].now); }
constexpr unsigned kCountPlaces = 1u << kLoadedAt | 1u << kSpareAt, kTagPlaces = 1u << kTagPlaceAt | 1u << kTagFlyAt | 1u << kRectAt | 1u << kRectOfAt;

// Checks the places of the set and their callers in the build through read(va, out, size) -> bool: null, or what isn't as read (at: where).
template <class Read>
const char* NotAsRead(gamebuild::Build b, unsigned places, Read&& read, uint32_t* at = nullptr) {
    uint8_t want[gamebuild::kMostBytes], mask[gamebuild::kMostBytes], is[gamebuild::kMostBytes];
    for (int i = 0; i < kPlaceCount; ++i) {
        if (!(places >> i & 1u))
            continue;
        const uint32_t va = At(b, i);
        const size_t n = gamebuild::ParseHex(kPlaces[i].code, want, mask, sizeof(want));
        if (at)
            *at = va;
        if (!va || !n || !read(va, is, n))
            return kPlaces[i].what;
        for (size_t k = 0; k < n; ++k)
            if ((is[k] & mask[k]) != want[k])
                return kPlaces[i].what;
    }
    for (const Call& c : kCalls) {
        if (!(places >> c.to & 1u))
            continue;
        const uint32_t va = At(b, c.old, c.now);
        if (at)
            *at = va;
        int32_t distance = 0;
        if (!va || !read(va, is, 5) || is[0] != 0xE8)
            return "a call of one of them";
        std::memcpy(&distance, is + 1, 4);
        if (va + 5 + static_cast<uint32_t>(distance) != At(b, c.to))
            return "a call of one of them";
    }
    return nullptr;
}

// ---- Which of the game's tags are the squad's names ----
// The thing 00950FC0 is called on is one of the game's interface components, each made for its own data's type ([it + 4]); the campaign's names' is
// UINametagSPCompData (its component's vtable 020AB058, the common updater 00957AE0 in it), a FOLLOW's, a MOVE's and the like UIMapmarkertagCompData, a
// door's prompt UIInteractionCompData, a lock's boxes UITrackingtagCompData, a grenade's warning UIAlerttagCompData.
// The type's name of such a data object, by the chain every one has: its vtable, the first function there ("mov eax, <type>; ret"), the type's data, its
// name. read(va, out, size) -> bool. False when anything of it isn't as it should be.
template <class Read>
bool TypeName(Read&& read, uint32_t object, char* out, size_t size) {
    uint32_t vtable = 0, get = 0, type = 0, data = 0, text = 0;
    uint8_t code[6] = {};
    if (size < 2 || !object || !read(object, reinterpret_cast<uint8_t*>(&vtable), 4) || !read(vtable, reinterpret_cast<uint8_t*>(&get), 4) || !read(get, code, 6) || code[0] != 0xB8 ||
        code[5] != 0xC3)
        return false;
    std::memcpy(&type, code + 1, 4);
    if (!read(type, reinterpret_cast<uint8_t*>(&data), 4) || !read(data, reinterpret_cast<uint8_t*>(&text), 4))
        return false;
    size_t n = 0;
    for (; n + 1 < size; ++n) {
        uint8_t c = 0;
        if (!read(text + static_cast<uint32_t>(n), &c, 1))
            return false;
        if (!c)
            break;
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || (n && c >= '0' && c <= '9')))
            return false;
        out[n] = static_cast<char>(c);
    }
    out[n] = 0;
    return n > 0 && n + 1 < size;
}
inline bool IsNames(const char* type) { return std::strncmp(type, "UINametag", 9) == 0; }
// Where a name left out is put, in place of its own place across (pixels of the layout, wide: its width): so far to the left that neither eye has any of it.
inline float OutAcross(float wide) { return -8.0f * (wide >= 320.0f && wide <= 65535.0f ? wide : 8192.0f); }

// ---- A tag as the game has it ----
// The fields read of the tag, of the updater (the thing the place's code is called on) and of its data ([updater + 4]).
constexpr uint32_t kTagMatrix = 0x60, kTagEdge = 0x2A1, kTagTarget = 0x2B4, kTagStill = 0x2D0, kTagUp = 0x2D4;
constexpr uint32_t kLayerWide = 0x380, kLayerHigh = 0x384;
constexpr uint32_t kDataAcross = 0x1C, kDataUp = 0x20, kDataHigh = 0x24, kDataPoint = 0x84;
struct TagRead {
    float matrix[16] = {};  // tag + 60: rows, the place last
    float up = 0.0f;        // tag + 2D4
    bool edge = false;
    float wide = 0.0f, high = 0.0f;                                // the picture's pixels, as the layer has them
    float left = 0.0f, rectWide = 0.0f, rectHigh = 0.0f;           // the interface's own rectangle; none (0): the picture's
    float across = 0.0f, down = 0.0f, half = 0.0f, point = 0.0f;  // the data's 1C, 20, 24, 84
};
// The world point and the two places in the layout from what was read and the final place in pixels; false for numbers that are none.
inline bool MakeTag(const TagRead& r, const float* pixels, const float* fit, Tag& out) {
    const bool own = r.rectWide > 0.0f && r.rectHigh > 0.0f;
    const float wide = own ? r.rectWide : r.wide, high = own ? r.rectHigh : r.high, left = own ? r.left : 0.0f;
    if (!(wide >= 320.0f && wide <= 65535.0f && high >= 200.0f && high <= 65535.0f))
        return false;
    for (int k = 0; k < 3; ++k) {
        out.p[k] = r.matrix[12 + k] + r.point * r.matrix[k] + r.up * r.matrix[4 + k];
        if (!std::isfinite(out.p[k]) || std::fabs(out.p[k]) > 1e6f)
            return false;
    }
    const auto across = [&](float x) { return (2.0f * (x - left) / wide - 1.0f) * fit[0] + fit[2]; };
    const auto up = [&](float y) { return (1.0f - 2.0f * y / high) * fit[1] + fit[3]; };
    out.n1[0] = across(pixels[0]), out.n1[1] = up(pixels[1]);
    out.edge = r.edge;
    out.n0[0] = r.edge ? out.n1[0] : across(pixels[0] - r.across);
    out.n0[1] = r.edge ? out.n1[1] : up(pixels[1] - (r.down + 0.5f * r.half));
    for (float v : {out.n0[0], out.n0[1], out.n1[0], out.n1[1]})
        if (!(std::fabs(v) < 8.0f))
            return false;
    return true;
}

}  // namespace hudplace
