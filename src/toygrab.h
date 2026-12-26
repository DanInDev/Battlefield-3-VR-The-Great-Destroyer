#pragma once
// The toy dinosaur of Night Shift's mannequin room in the player's hands (weapon.txt "loosegrab 1", or 2: this toy alone; docs/research/loosegrab.md): taken with
// the grip by either hand once Campo has put it back, held and turned, thrown; it lies where it lands and can be taken again. The game has no body for it (its
// PhysicsData is null) and no way to be given one, so the mod draws it: the game's own toy, known by its mesh and its place, isn't drawn meanwhile.
//
// Pure, header only: no call of the game's, no D3D. src/toygrabrun.cpp runs it, tools/toygrabtest.cpp tests it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace toygrab {

// The toy alone: taken from its place, handed over, let fall, taken up again and thrown in the game on 2026-12-24, both eyes; the other things haven't been looked at. (0 off, 1 all of loosegrab, 2 the toy alone, 3 all but the pushing and carrying of the game's own things.)
// (All but the toy needs the hand that's laid on things as well, palmflat.h's kOnByDefault: for players without "palmflat 1" in weapon.txt flip that one too.)
inline constexpr int kDefault = 2;

// The word's value in a line that begins after it ("1", "2 log"): 0 to 3, anything else the default.
inline int Value(const char* rest) {
    while (*rest == ' ' || *rest == '\t')
        ++rest;
    return *rest >= '0' && *rest <= '3' && (rest[1] < '0' || rest[1] > '9') ? *rest - '0' : kDefault;
}

// ---- Which draws are its ----
// objects/toydino/toydino_sp_sniper_mesh as the game's files have it: how many indices from where, its index and vertex buffers' sizes in bytes. All four
// together are this mesh's alone among the 4125 of the game (the first two aren't: 66 others have a draw of as many from 0), and the level has one of it.
struct Draw {
    uint32_t count, start, index, vertex;
    int lod;       // 0 near, 1 far
    bool colour;   // else its depth alone (the shadows', a depth pass's)
};
inline constexpr Draw kDraws[] = {
    {7530, 0, 30120, 76480, 0, true}, {7530, 7530, 30120, 76480, 0, false}, {3222, 0, 12888, 30832, 1, true}, {3222, 3222, 12888, 30832, 1, false}};
inline constexpr bool MayBe(uint32_t count, uint32_t start) { return (count == 7530 || count == 3222) && (start == 0 || start == count); }
inline const Draw* Which(uint32_t count, uint32_t start, uint32_t index, uint32_t vertex) {
    for (const Draw& d : kDraws)
        if (d.count == count && d.start == start && d.index == index && d.vertex == vertex)
            return &d;
    return nullptr;
}
inline constexpr float kPlace[3] = {41.474f, 72.0678f, -129.442f};  // where the level puts it, the world (its middle: 5.3 cm over the floor)
inline constexpr float kAbout = 4.0f;                              // m: so far from there is still its room
inline constexpr float kLo[3] = {-0.0462f, -0.0533f, -0.0710f}, kHi[3] = {0.0471f, 0.0533f, 0.0706f};  // its box, y up, z its head's way

inline float Distance(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}
// Whether three rows of a draw's are its place: a turn at its own size, about its room.
inline bool Placed(const float* m) {
    for (int c = 0; c < 3; ++c) {
        const float s = m[c] * m[c] + m[4 + c] * m[4 + c] + m[8 + c] * m[8 + c];
        if (!(std::fabs(s - 1.0f) < 0.02f))
            return false;
    }
    const float at[3] = {m[3], m[7], m[11]};
    return Distance(at, kPlace) < kAbout;
}

// ---- Is it still Campo's? ----
// The game's own track for it (animations/characters/sp/sp_sniper/millers_dino, 63.7 s): it stands still for 48.6 s, is lifted 0.6 m in Campo's hand, and from
// 53.8 s on stands still again, 7.5 cm from where it stood and turned by 144 degrees. So it's free once it has been seen lifted and has then stood still at the floor
// for kStill; or, the lift not seen, once it's seen standing just so far from where it stood before and turned by just so much. Any other move of it (the level's own
// place for it, and the scene's first picture taking it to the track's) says nothing: it stays his. Seen only where it stood it stays his too: loaded after his scene
// it stands at the very place it has before it (2026-12-24, 41.701 72.055 -129.069 in both), so its place says nothing then. Where the player's life begins does
// (Behind): the checkpoint before the scene is 74 m away in the sewers, the one the game writes as the scene ends has him in this room.
inline constexpr float kStill = 2.0f;                       // s
inline constexpr float kLift = 0.15f, kFloor = 0.03f;       // m over the lowest it was seen: in his hand; put down again
inline constexpr float kSame = 0.004f;                      // m: the same place (his track trembles by less)
inline constexpr float kPutBy = 0.0745f, kPutTurn = 143.8f; // m, degrees: from where it stood to where he puts it, by the track
inline constexpr float kPutByMost = 0.010f, kPutTurnMost = 8.0f;  // ... so nearly
inline constexpr float kStood = 1.0f;                       // s: it stood at a place, never only passed it
inline constexpr float kBehind = 30.0f;                     // m from it: a life that begins so near begins behind his scene
inline constexpr float kBegins = 1.0f, kBegun = 20.0f;      // s after a life's start his place is read; past this it says nothing any more
struct Watch {
    bool have = false, free = false;
    float first[3] = {}, last[12] = {};  // its place as first seen; its three rows where it stands now
    float stood[12] = {};           // ... where it stood before that (haveStood)
    bool haveStood = false, put = false;  // put: it stands where he puts it, from there
    float low = 0.0f, high = 0.0f;  // the heights it was seen between
    float end[3] = {};              // where he put it down in an earlier life of this run (haveEnd): seen there again, his scene is over
    bool haveEnd = false;
    bool behind = false;            // this life began behind his scene (Behind)
    double since = 0.0, seenAt = 0.0;  // still there since; last seen
};
// Whether a life whose first place is at (the world), so long after its start, began behind his scene. (Its checkpoint is written in his room: "PreMannequinRoom",
// the player at 37.57 72.00 -130.07 in the owner's of 2026-12-22. "SewerEnd", the one before it: 65.15 60.04 -64.71.)
inline bool Behind(const float* at, double after) { return after >= kBegins && after <= kBegun && Distance(at, kPlace) < kBehind; }
inline void Again(Watch& w) {  // a new life, a level loaded again
    Watch n;
    std::memcpy(n.end, w.end, sizeof(n.end));
    n.haveEnd = w.haveEnd;
    w = n;
}
inline bool Lifted(const Watch& w) { return w.high - w.low > kLift; }
// Whether it was put from one place to the other as he puts it.
inline bool AsPut(const float* from, const float* to) {
    const float a[3] = {from[3], from[7], from[11]}, b[3] = {to[3], to[7], to[11]};
    float trace = 0.0f;
    for (int i = 0; i < 3; ++i)
        for (int c = 0; c < 3; ++c)
            trace += from[i * 4 + c] * to[i * 4 + c];
    const float turned = std::acos(std::clamp(0.5f * (trace - 1.0f), -1.0f, 1.0f)) * 57.29578f;
    return std::fabs(Distance(a, b) - kPutBy) < kPutByMost && std::fabs(a[1] - b[1]) < kFloor && std::fabs(turned - kPutTurn) < kPutTurnMost;
}
// It was drawn at (its three rows, the world) at now, seconds. True: free from now on.
inline bool See(Watch& w, const float* rows, double now) {
    if (w.free)
        return false;
    const float at[3] = {rows[3], rows[7], rows[11]}, was[3] = {w.last[3], w.last[7], w.last[11]};
    if (!w.have) {
        w.have = true, w.since = w.seenAt = now, w.low = w.high = at[1];
        std::memcpy(w.first, at, sizeof(w.first)), std::memcpy(w.last, rows, sizeof(w.last));
        return false;
    }
    const double seen = w.seenAt;
    w.seenAt = now;
    w.low = std::min(w.low, at[1]), w.high = std::max(w.high, at[1]);
    if (Distance(at, was) > kSame) {
        if (seen - w.since >= kStood)
            std::memcpy(w.stood, w.last, sizeof(w.stood)), w.haveStood = true;
        std::memcpy(w.last, rows, sizeof(w.last));
        w.since = now;
        return false;
    }
    w.put = w.haveStood && AsPut(w.stood, rows);
    if (now - w.since < kStill || at[1] - w.low > kFloor || !(Lifted(w) || w.put || w.behind || (w.haveEnd && Distance(at, w.end) < kSame)))
        return false;
    w.free = true;
    if (Lifted(w) || w.put)  // (seen to be put there; behind his scene it stands where it does before it too)
        w.haveEnd = true, std::memcpy(w.end, at, sizeof(w.end));
    return true;
}

// ---- In a hand ----
inline constexpr float kReach = 0.10f;          // m from the grip's point to its box: taken
inline constexpr float kDownBeside = 0.22f, kDownOver = 0.75f;  // ... an arm stretched down to it (a seated player's never gets to the floor): so far beside it, so far over it
inline constexpr float kTakes = 0.6f, kOpens = 0.35f, kArms = 0.4f;  // the grip's squeeze: takes, lets go; armed again under this
inline constexpr float kUnseenMost = 2.0f;      // s a hand not seen keeps it

inline float BoxAway(const float* body, const float* at) {  // from a point to its box (m), body: its place
    float s = 0.0f;
    const float d[3] = {at[0] - body[3], at[1] - body[7], at[2] - body[11]};
    for (int c = 0; c < 3; ++c) {
        const float v = d[0] * body[c] + d[1] * body[4 + c] + d[2] * body[8 + c], out = std::max({kLo[c] - v, v - kHi[c], 0.0f});
        s += out * out;
    }
    return std::sqrt(s);
}
inline bool InReach(const float* body, const float* at, bool armDown) {
    if (BoxAway(body, at) < kReach)
        return true;
    const float x = at[0] - body[3], y = at[1] - body[7], z = at[2] - body[11];
    return armDown && y > 0.0f && y < kDownOver && x * x + z * z < kDownBeside * kDownBeside;
}

enum class Where : uint8_t { kGame, kHand, kLoose };  // where it stands as the game has it; in a hand; let go of
struct Hand {
    bool tracked = false, read = false;  // seen now; its grip read
    bool empty = false;                  // nothing in it, its squeeze no one else's
    bool near_ = false;                  // the toy within its reach (InReach)
    float squeeze = 0.0f;
};
struct State {
    Where where = Where::kGame;
    int side = -1;
    bool armed[2] = {};
    float unseen = 0.0f;
};
enum class Event : uint8_t { kNone, kTaken, kPassed, kThrown, kDropped };  // taken; taken over by the other hand; let go of; let fall (why)
struct Out {
    Event event = Event::kNone;
    int side = -1;
    const char* why = "";
};
// One frame. free: it isn't Campo's any more and can be drawn; scene: a scripted moment has the player.
inline Out Step(State& s, const Hand (&h)[2], float dt, bool free, bool scene) {
    Out out;
    const bool was[2] = {s.armed[0], s.armed[1]};
    for (int k = 0; k < 2; ++k) {
        if (!h[k].tracked || !h[k].read)
            s.armed[k] = false;
        else if (h[k].squeeze < kArms)
            s.armed[k] = true;
        else if (h[k].squeeze > kTakes)
            s.armed[k] = false;  // (used up, whatever came of it: a fist closed beside it takes nothing on its way past)
    }
    const auto let = [&](Event e, const char* why) {
        out.event = e, out.side = s.side, out.why = why;
        s.where = Where::kLoose, s.side = -1, s.unseen = 0.0f;
    };
    if (s.where == Where::kHand) {
        const Hand& mine = h[s.side];
        if (scene) {
            let(Event::kDropped, "a scene took the hands");
            return out;
        }
        s.unseen = mine.tracked && mine.read ? 0.0f : s.unseen + dt;
        if (s.unseen > kUnseenMost) {
            let(Event::kDropped, "its hand not seen for 2 s");
            return out;
        }
        if (mine.tracked && mine.read && mine.squeeze < kOpens) {
            let(Event::kThrown, "the grip opened");
            return out;
        }
    }
    if (scene || !free)
        return out;
    for (int k = 0; k < 2; ++k)
        if (k != s.side && h[k].tracked && h[k].read && h[k].empty && h[k].near_ && was[k] && h[k].squeeze > kTakes) {
            out.event = s.where == Where::kHand ? Event::kPassed : Event::kTaken;
            out.side = k;
            s.where = Where::kHand, s.side = k, s.unseen = 0.0f;
            return out;
        }
    return out;
}

// ---- Its body once let go of (loose.h) ----
// What it rests on: its base's rim below and above, its head, tail, claws and back (tools/toyfit.cpp --hull).
inline constexpr float kHull[][3] = {
    {0.0471f, -0.0533f, 0.0005f}, {0.0408f, -0.0533f, 0.0238f}, {0.0068f, 0.0391f, 0.0660f}, {0.0238f, -0.0533f, 0.0408f},
    {0.0033f, 0.0383f, 0.0700f}, {0.0005f, -0.0533f, 0.0471f}, {0.0005f, 0.0410f, 0.0703f}, {-0.0229f, -0.0533f, 0.0408f},
    {-0.0024f, 0.0383f, 0.0700f}, {-0.0399f, -0.0533f, 0.0238f}, {-0.0059f, 0.0391f, 0.0660f}, {-0.0462f, -0.0533f, 0.0005f},
    {-0.0399f, -0.0533f, -0.0229f}, {-0.0009f, 0.0234f, -0.0705f}, {-0.0229f, -0.0533f, -0.0399f}, {0.0005f, -0.0533f, -0.0462f},
    {0.0005f, 0.0233f, -0.0709f}, {0.0238f, -0.0533f, -0.0399f}, {0.0018f, 0.0234f, -0.0705f}, {0.0408f, -0.0533f, -0.0229f},
    {0.0005f, 0.0481f, 0.0631f}, {0.0045f, 0.0459f, 0.0660f}, {-0.0036f, 0.0459f, 0.0660f}, {0.0106f, 0.0520f, 0.0406f},
    {-0.0097f, 0.0520f, 0.0406f}, {0.0005f, 0.0247f, -0.0702f},
};
inline constexpr int kHullPoints = static_cast<int>(sizeof(kHull) / sizeof(kHull[0]));
inline constexpr float kWeight = 0.18f;  // kg: a hollow vinyl figure on its base

// ---- Its draw ----
// The game's per-draw block of a kept draw as the mod draws it: every one of its first matrices that is the toy's own place (the first; whatever else of them says
// the same) made the new one, the rest as the game sent them. False: the block's numbers can't be drawn with.
inline constexpr int kMatrices = 60;
inline bool Moved(const float* block, const float* to, float* out) {
    for (int i = 0; i < kMatrices; ++i) {
        const float* m = block + i * 12;
        bool own = true;
        for (int k = 0; k < 12; ++k)
            own = own && std::fabs(m[k] - block[k]) < 1e-5f;
        for (int k = 0; k < 12; ++k) {
            const float v = own ? to[k] : m[k];
            out[i * 12 + k] = std::isfinite(v) ? v : 0.0f;
        }
    }
    for (int k = 0; k < 12; ++k)
        if (!std::isfinite(to[k]))
            return false;
    return true;
}
// Whether the game's own is left out of a picture: the mod has it, and drew it in the last pictures (or has only just got it: kFresh). Never both gone.
inline constexpr uint32_t kFresh = 3;
inline bool LeftOut(Where where, bool kept, uint32_t frame, uint32_t since, uint32_t drawn) {
    return where != Where::kGame && kept && (frame - since <= kFresh || frame - drawn <= kFresh);
}

}  // namespace toygrab
