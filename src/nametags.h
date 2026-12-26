#pragma once
// The game's own names and triangles on the men and vehicles themselves (weapon.txt "hudnames", on without a line).
//
// What the original draws: over a squad man his name with a small triangle, over an enemy's vehicle an orange triangle, over what lies about its picture. All of it by one component of its
// interface (UINametagSPCompData's: 00927A30, once a step), which has every tag's place worked out by one function (00952470: a world point to the pixels of the game's own picture, the
// share of its size for its distance) and draws it at once with its flat drawer. In VR that picture is squeezed into each eye's square: a name stood at half its width somewhere on the ceiling,
// and an orange triangle was taken off for being at the wrong depth.
//
// Here each keeps its game's draws and gets a place of its own in each eye (hudplacerun.cpp Place): over the man's head, over the vehicle, as far away as that is.
//   Which draw is whose: the flat drawer's quads come with a matrix that is one (1 0 0 0, 0 1 0 0, 0 0 1 0, 0 0 0 1), like the menus' and any other quad of its. Its third row makes the
//   depth of a flat thing (its quads have none: 0), so a tag's draws come with a number of their own in that row's third place, 1 - n / 4096 (MarkValue): the drawing thread reads it off the very draw,
//   however many frames later that is, and the tag's own world point with it (Board). A name's text comes right after its triangle (GoesWith).
//   In the game's own picture the tag stands on whole pixels and inside it (Inside): a name rounded to whole pixels there no longer trembles against its anchor, and one off the edge of the
//   game's picture, but in an eye's, isn't cut away.
//   When it's seen: exactly when the game draws it. Whether it fades, shows its name or is drawn through a wall is the game's own doing: nothing is kept from one frame to the next, so nothing is
//   left hanging. Behind the head it isn't drawn (Hidden).
//   Its size: the game's own pixels in the eye (kSize), the share for its distance the game's, but never under kLeastShare: a name stays readable.
//   The head: the man's own capsules as he's drawn (knifebones.h), the highest of them and kOver over it (HeadOf, Steady); the game's own place for the tag when they can't be read.
//   Whose a tag is (kCalls): a soldier nobody of the players has, a player's man or the vehicle he sits in, a vehicle with nobody in it. The game's place for a vehicle is over its top.
//   (The level's own markers, the orange triangles of Thunder Run's column among them, come another way: hudplace.h.)
//
// Header only and pure: src/nametagsrun.cpp has the hooks, tools/nametagstest.cpp runs it.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>

#include "gamebuild.h"
#include "knifebones.h"

namespace nametags {

// ---- The game's code ----
struct Code {
    const char* what;
    uint32_t old, now;  // bf3.exe 1.6.0.0's, the 2026-12-10 update's
    const char* bytes;
};
enum : int { kStepAt, kPlayersAt, kMiddleAt, kWorldAt, kFlushAt, kQuadsAt, kTilesAt, kScreenAt, kCodes };
inline constexpr Code kCode[kCodes] = {
    {"the tags' step", 0x00927A30, 0x00A05A10,
     "55 8B EC 83 E4 F0 81 EC 44 07 00 00 53 56 57 8B F9 89 7C 24 14 E8 ?? ?? ?? ?? 8B 98 F8 A7 00 00 8A 43 36 8A 4B 35 0A C8 0F 94 C2 0A D0 89 5C 24 0C 74 32"},
    {"a player's tag", 0x00925140, 0x00A03120,
     "55 8B EC 83 E4 F0 81 EC 14 04 00 00 53 56 57 89 4C 24 10 E8 ?? ?? ?? ?? 8B 4D 08 89 44 24 20 85 C9 0F 84 F0 0E 00 00 8B 7D 10 85 FF 0F 84 E5 0E 00 00 8B 80 1C 03 00 00"},
    {"a man's middle", 0x0091A7C0, 0x009F87A0,
     "55 8B EC 83 E4 F0 83 EC 68 56 8B 75 08 57 85 F6 0F 84 EC 00 00 00 8B 06 8B 50 5C 8D 4C 24 10 51 8B CE FF D2 8B 46 08 8B 76 1C C1 E8 12 A8 01 74 0E 0F B6 46 06"},
    {"a tag's place on the screen", 0x00952470, 0x00A30430,
     "55 8B EC 83 E4 F0 81 EC 84 00 00 00 F2 0F 10 15 ?? ?? ?? ?? 53 56 8B 75 0C 57 8B F9 F3 0F 10 87 80 03 00 00 8B 5F 04 F3 0F 10 8F 84 03 00 00 0F 5A C0 F2 0F 59 C2"},
    {"the flat drawer's flush", 0x00778250, 0x00857B70,
     "55 8B EC 83 E4 F0 81 EC A4 02 00 00 8B 45 08 53 56 8D 04 C0 83 BC 81 80 00 00 00 00 8D 74 81 70 57 89 4C 24 14 89 74 24 18 0F 84 19 01 00 00 8B 0D ?? ?? ?? ?? 8B 79 3C 6A 00"},
    {"the flat drawer's first state", 0x007755A0, 0x00854F40,
     "55 8B EC 83 E4 F0 83 EC 64 53 8B 5D 08 56 57 53 E8 ?? ?? ?? ?? 8B 45 10 89 03 B8 02 00 00 00 C7 83 B0 00 00 00 08 00 00 00 C7 83 AC 00 00 00 C0 00 00 00"},
    {"the flat drawer's second state", 0x007754B0, 0x00854E50,
     "55 8B EC 83 E4 F0 83 EC 64 53 8B 5D 08 56 57 53 E8 ?? ?? ?? ?? 8B 45 10 89 03 B8 02 00 00 00 89 43 04 89 43 08 89 43 0C B8 01 00 00 00 C7 83 B0 00 00 00"},
    {"where the flat drawer is", 0x00FF6120, 0x00D16870, "A1 ?? ?? ?? ?? C3"},
};
constexpr uint32_t kDrawerIn = 0xA7F8;  // ... of what the last answers: the flat drawer
constexpr int kLayers = 2;              // its two heaps of quads, each flushed by its number

enum class Kind : int { kMan, kPlayers, kVehicle, kGadget, kPickup, kNone };
inline constexpr const char* kKindName[] = {"a man", "a player's", "a vehicle", "a gadget", "a thing to pick up", "none"};
// Who asks for a tag's place: the calls of 00952470. 00927D02 goes through the soldiers no player has (the list it takes, 00927BCB, is ClientSoldierEntity's own type), 00925B61 is a player's
// (00925140: his man the third argument, the vehicle he sits in the fourth, 0 on foot), 00925053 a vehicle nobody sits in (00924AA0). A man's middle is asked for just before (0091A7C0, for
// nothing else): that says which man.
struct Call {
    uint32_t old, now;
    int to;
    Kind kind;
};
inline constexpr Call kCalls[] = {
    {0x00927D02, 0x00A05CE2, kWorldAt, Kind::kMan},     {0x00925B61, 0x00A03B41, kWorldAt, Kind::kPlayers}, {0x00925053, 0x00A03033, kWorldAt, Kind::kVehicle},
    {0x009280F1, 0x00A060D1, kWorldAt, Kind::kGadget},  {0x009236D2, 0x00A016B2, kWorldAt, Kind::kPickup},  {0x009274D0, 0x00A054B0, kPlayersAt, Kind::kNone},
    {0x009275DF, 0x00A055BF, kPlayersAt, Kind::kNone},  {0x0092732A, 0x00A0530A, kPlayersAt, Kind::kNone},  {0x009253EC, 0x00A033CC, kMiddleAt, Kind::kNone},
    {0x00927C69, 0x00A05C49, kMiddleAt, Kind::kNone},   {0x00927A45, 0x00A05A25, kScreenAt, Kind::kNone},
};
constexpr uint32_t kCallBytes = 5;
inline uint32_t At(gamebuild::Build b, uint32_t old, uint32_t now) { return b == gamebuild::kOriginal ? old : b == gamebuild::kUpdate1210 ? now : 0; }
inline uint32_t At(gamebuild::Build b, int code) { return At(b, kCode[code].old, kCode[code].now); }
inline Kind KindOf(gamebuild::Build b, uint32_t returnsTo) {
    for (const Call& c : kCalls)
        if (c.to == kWorldAt && At(b, c.old, c.now) + kCallBytes == returnsTo)
            return c.kind;
    return Kind::kNone;
}
// Whether a tag stands over a vehicle (vehicle: the one its player sits in, 0 none) or over a man.
inline bool OverVehicle(Kind k, uint32_t vehicle) { return k == Kind::kVehicle || (k == Kind::kPlayers && vehicle); }
inline bool OverMan(Kind k, uint32_t vehicle) { return k == Kind::kMan || (k == Kind::kPlayers && !vehicle); }
// Null, or what in the build isn't as read (at: where). read(va, out, size) -> bool.
template <class Read>
const char* NotAsRead(gamebuild::Build b, Read&& read, uint32_t* at = nullptr) {
    uint8_t want[gamebuild::kMostBytes], mask[gamebuild::kMostBytes], is[gamebuild::kMostBytes];
    for (int i = 0; i < kCodes; ++i) {
        const uint32_t va = At(b, i);
        const size_t n = gamebuild::ParseHex(kCode[i].bytes, want, mask, sizeof(want));
        if (at)
            *at = va;
        if (!va || !n || !read(va, is, n))
            return kCode[i].what;
        for (size_t k = 0; k < n; ++k)
            if ((is[k] & mask[k]) != want[k])
                return kCode[i].what;
    }
    for (const Call& c : kCalls) {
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

// ---- What of the tag is read ----
constexpr uint32_t kLayerData = 0x04, kLayerWide = 0x380, kLayerHigh = 0x384;                  // the component's: its data, its picture's pixels
constexpr uint32_t kDataPoint = 0x84;                                                          // the data's: the point to its right
constexpr uint32_t kTagMatrix = 0x60, kTagEdge = 0x2A1, kTagTarget = 0x2B4, kTagUp = 0x2D4;    // the tag's: rows, the place last; held at the picture's edge; a target's box; the point up
constexpr uint32_t kFlagsAt = 0x08, kPlacesAt = 0x1C, kPlaceHeadAt = 0x06, kPlaceFrom = 0x10, kPlaceStep = 0x50;  // a man's own transform (00924B4C)

// Where a man stands. False when it can't be read.
template <class Read>
bool ManAt(Read&& read, uint32_t man, float out[3]) {
    uint32_t flags = 0, places = 0;
    if (!man || !read(man + kFlagsAt, reinterpret_cast<uint8_t*>(&flags), 4) || !read(man + kPlacesAt, reinterpret_cast<uint8_t*>(&places), 4) || !places)
        return false;
    uint32_t t = places;
    if (flags >> 18 & 1u) {
        uint8_t first = 0;
        if (!read(places + kPlaceHeadAt, &first, 1))
            return false;
        t = places + kPlaceFrom + first * kPlaceStep;
    }
    return read(t + 0x30, reinterpret_cast<uint8_t*>(out), 12) && std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]) && std::fabs(out[0]) < 1e5f &&
           std::fabs(out[1]) < 1e5f && std::fabs(out[2]) < 1e5f;
}

// ---- Over the head ----
constexpr float kOver = 0.25f;       // m over the top of it
constexpr float kOtherHigher = 0.35f;  // m: another part that much over the one taken is it from then on (an arm held up for a moment isn't)
constexpr float kSettle = 0.2f;      // s: the head's own bobbing about the man's place followed so softly
constexpr float kAnew = 0.8f, kGone = 0.5f;  // m, s: so far off or so long not seen: at once
struct Top {
    int part = -1;
    float at[3] = {};
};
inline float TopOf(const knifehit::Body& b) { return std::max(b.a[1], b.b[1]) + b.radius; }
// The highest of his parts; the one taken before while none is much higher.
inline Top HeadOf(const knifebones::Parts& p, int before) {
    Top t;
    for (int i = 0; i < p.count; ++i)
        if (t.part < 0 || TopOf(p.part[i]) > TopOf(p.part[t.part]))
            t.part = i;
    if (t.part < 0)
        return t;
    if (before >= 0 && before < p.count && TopOf(p.part[t.part]) - TopOf(p.part[before]) < kOtherHigher)
        t.part = before;
    const knifehit::Body& b = p.part[t.part];
    t.at[0] = 0.5f * (b.a[0] + b.b[0]), t.at[1] = TopOf(b), t.at[2] = 0.5f * (b.a[2] + b.b[2]);
    return t;
}
// Each man's head about his own place, from one step to the next.
class Steady {
public:
    // man: where he stands; head: the top of his head now. out: where his tag's point is. dt from the last step he was asked for.
    void Over(uint32_t id, const float man[3], const Top& head, double now, float out[3]) {
        One* one = nullptr;
        for (One& o : ones_)
            if (o.id == id)
                one = &o;
        if (!one) {
            one = &ones_[0];
            for (One& o : ones_)
                if (o.seen < one->seen)
                    one = &o;
            *one = One{};
        }
        float to[3];
        for (int k = 0; k < 3; ++k)
            to[k] = head.at[k] - man[k];
        const double dt = now - one->seen;
        const float far_ = std::fabs(to[0] - one->off[0]) + std::fabs(to[1] - one->off[1]) + std::fabs(to[2] - one->off[2]);
        const float share = one->id != id || !(dt >= 0.0 && dt < kGone) || far_ > kAnew ? 1.0f : 1.0f - static_cast<float>(std::exp(-dt / kSettle));
        for (int k = 0; k < 3; ++k) {
            one->off[k] += share * (to[k] - one->off[k]);
            out[k] = man[k] + one->off[k];
        }
        out[1] += kOver;
        one->id = id, one->seen = now, one->part = head.part;
    }
    int Part(uint32_t id, double now) const {
        for (const One& o : ones_)
            if (o.id == id && now - o.seen < kGone)
                return o.part;
        return -1;
    }

private:
    struct One {
        uint32_t id = 0;
        double seen = -1e9;
        int part = -1;
        float off[3] = {};
    };
    One ones_[32];
};

// ---- A tag's draws ----
constexpr int kMarks = 1023;
constexpr float kMarkStep = 1.0f / 4096.0f;
// The number a tag's draws come with: exact in a float, between 0.75 and 1 (a depth in the picture whatever the shader's quads have for one).
inline float MarkValue(int n) { return 1.0f - static_cast<float>(n) * kMarkStep; }
inline bool One(const float* m, bool marked) {
    static constexpr float kIs[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    for (int i = 0; i < 16; ++i)
        if ((i != 10 || !marked) && m[i] != kIs[i])
            return false;
    return true;
}
// A draw's mark by its matrix: 0 for any other draw.
inline int MarkOf(const float* m) {
    if (!(m[10] < 1.0f && m[10] >= 0.75f) || !One(m, true))
        return 0;
    const float n = (1.0f - m[10]) / kMarkStep;
    const int i = static_cast<int>(n + 0.5f);
    return i >= 1 && i <= kMarks && MarkValue(i) == m[10] ? i : 0;
}

struct Tag {
    float p[3] = {};   // the world point
    float n0[2] = {};  // where the layout has it (-1 to 1, right and up)
    Kind kind = Kind::kNone;
    uint32_t at = 0;   // GetTickCount ms
    bool edge = false; // one the game holds at its picture's edge while it's out of it (a squad mate's)
};
constexpr uint32_t kFreshMs = 400;  // a tag's draws come within a few frames of it; later (a load, a hitch) they aren't drawn
// The tags of the last moments by their marks: the game's thread puts, the drawing thread takes.
class Board {
public:
    int Put(const Tag& t) {
        std::lock_guard lock(mutex_);
        last_ = last_ % kMarks + 1;
        tags_[last_] = t;
        return last_;
    }
    bool Take(int mark, uint32_t now, Tag& out) {
        if (mark < 1 || mark > kMarks)
            return false;
        std::lock_guard lock(mutex_);
        out = tags_[mark];
        return out.kind != Kind::kNone && static_cast<int32_t>(now - out.at) <= static_cast<int32_t>(kFreshMs);
    }

private:
    std::mutex mutex_;
    Tag tags_[kMarks + 1];
    int last_ = 0;
};
inline Board g_board;

// Where a tag stands in the game's own picture (pixels, whole ones, never at its edges: its triangle and its name about that point aren't cut), and in the layout. False for a picture of no size.
constexpr float kMarginAcross = 0.08f, kMarginUp = 0.08f;
inline bool Inside(float wide, float high, float xy[2], float n0[2]) {
    if (!(wide >= 320.0f && wide <= 65535.0f && high >= 200.0f && high <= 65535.0f))
        return false;
    const float size[2] = {wide, high}, margin[2] = {kMarginAcross, kMarginUp};
    for (int k = 0; k < 2; ++k) {
        if (!std::isfinite(xy[k]))
            xy[k] = 0.5f * size[k];
        xy[k] = std::round(std::clamp(xy[k], margin[k] * size[k], (1.0f - margin[k]) * size[k]));
    }
    n0[0] = 2.0f * xy[0] / wide - 1.0f, n0[1] = 1.0f - 2.0f * xy[1] / high;
    return true;
}

constexpr float kSize = 1.0f;         // of the game's own pixels, in an eye of 2400 (weapon.txt "hudnames 1 1.2"): the names' capitals, 11 of them, are 0.7 degrees there
constexpr float kLeastSize = 0.4f, kMostSize = 2.0f;
constexpr float kLeastShare = 0.7f;   // of that, however far
constexpr float kVehicleIcon = 7.0f;  // pixels of the layout: a vehicle's triangle's lower tip on its point (the game's own, over its top), not its middle (0.35 degrees at most)

struct Read {
    float matrix[16] = {};  // the tag's
    float point = 0.0f, up = 0.0f;
    float wide = 0.0f, high = 0.0f;
    bool target = false;    // a target's box: the game's own way, not this
    bool edge = false;      // held at the picture's edge by the game
    bool vehicle = false;   // over a vehicle (OverVehicle)
};
// The tag from what was read; over: the point over a man's head (null: the game's own point). xy: its pixels as the game has them, and out as it is to draw it; share: its size's for the
// distance, alike. False (nothing changed): as the game has it.
inline bool MakeTag(const Read& r, Kind kind, const float* over, uint32_t now, float xy[2], float& share, Tag& out) {
    if (r.target || kind == Kind::kNone)
        return false;
    Tag t;
    for (int k = 0; k < 3; ++k) {
        t.p[k] = over ? over[k] : r.matrix[12 + k] + r.point * r.matrix[k] + r.up * r.matrix[4 + k];
        if (!std::isfinite(t.p[k]) || std::fabs(t.p[k]) > 1e6f)
            return false;
    }
    float at[2] = {xy[0], xy[1]};
    if (!Inside(r.wide, r.high, at, t.n0))
        return false;
    if (r.vehicle)
        t.n0[1] -= 2.0f * kVehicleIcon / r.high;
    t.kind = kind, t.at = now, t.edge = r.edge;
    xy[0] = at[0], xy[1] = at[1];
    share = std::isfinite(share) ? std::clamp(share, kLeastShare, 1.0f) : 1.0f;
    out = t;
    return true;
}

// A name's text belongs to the triangle drawn just before it.
constexpr float kTextAcross = 0.05f, kTextUp = 0.10f, kTextDown = 0.02f;  // (as recorded: its origin over the tag's point, 0.03 of the layout up)
constexpr int kTextDraws = 4;
inline bool GoesWith(const Tag& t, float x, float y) { return std::fabs(x - t.n0[0]) <= kTextAcross && y - t.n0[1] <= kTextUp && t.n0[1] - y <= kTextDown; }

// Whether a point (right, up, forward of the head, metres) is out of both eyes' pictures: behind, or past their edge by more than a tag is wide.
inline bool Hidden(const float v[3], float halfTan) {
    constexpr float kPast = 0.35f;
    return !(v[2] > 0.05f) || std::fabs(v[0]) > (halfTan + kPast) * v[2] + 0.05f || std::fabs(v[1]) > (halfTan + kPast) * v[2] + 0.05f;
}

// ---- What it does now ----
enum Mode : int { kAsBefore, kShown, kLeftOut };
inline std::atomic<bool> g_shown{false};   // the hooks are in and the tags on their men (hudplacerun.cpp)
inline std::atomic<bool> g_orange{false};  // ... and the level's markers on their things: the orange is theirs, not to be taken off (overlay.cpp). Not in a scripted scene: no marker is placed there

}  // namespace nametags
