#pragma once

// A gun's magazine the game doesn't draw, drawn by the mod (2026-12-16, docs/research/street-guns.md 4.12). A socket's mesh comes with the gun's own
// unlocks: on a kit whose unlocks bring the MP7 none of its magazines (the test swaps', seen in the game; Comrades' gunmen's, by the game's data) the game
// draws its body alone, with an empty grip, and the hands had no magazine to take. The mod draws the regular one itself, exactly where the game draws it
// on a kit that brings it, never touching the kit.
// What's here needs neither Windows nor the game (tools/mp7test.cpp runs it): the mesh's file, its draws' bones, when the game draws none, and where
// the magazine is while the game's own reload plays. skin.cpp draws it, right after the gun's body, through the very code the game's own magazine's
// draws go through (the same counts and starts), so in the gun, in a hand, on the floor and put away it is as the game's own.
//
// The mesh is the game's, cut from the player's own files on the player's own PC by the mod itself as the game starts (src/soundmake.cpp), kept in "parts"
// beside the clips' "sounds" (src/partsdir.h). Never shipped. Without it the gun is as before: its magazine by hand refused, X held reloads it.
// A NEW ONE IN kParts NEEDS ITS TWO KEYS IN src/soundaddr.h (kPieces), or no player's PC makes it: build gamesounds, then from the project's folder
//   build\gamesounds.exe --addresses src\soundaddr.h
// (soundsinsidetest I2 fails until then).

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace ownmag {

// ---------------------------------------------------------------- the mesh and its file

// One draw of it: its indices (count from start in the index buffer, counted from its own first vertex: the vertex buffer is bound at vertexOffset).
struct Section {
    uint32_t count, start, vertexOffset, vertices, stride;
};
inline constexpr int kSections = 3;                        // ... in this order:
enum : int { kRounds = 0, kMagazine = 1, kDepth = 2 };     // the rounds' and the magazine's colour draws, the two's depth draw
struct Part {
    const char* name;  // its file: parts\<name>.bin
    const char* mesh;  // the game's mesh
    uint32_t indexBytes, vertexBytes;
    Section section[kSections];
    int magBone[kSections], roundsBone[kSections];  // each draw's palette: which entry is the magazine's, which its rounds'
    float boxMin[3], boxMax[3];                     // its vertices on their own bones, 1.5 mm more each way: one outside, and it's no such mesh
    int bones[kSections] = {};                      // each draw's list of bones, for a mesh whose vertices hang on several (0: a magazine, each vertex on one of its two)
};

// The MP7's regular magazine (20 rounds), its two top rounds with it. mp7rows.h holds its numbers to these.
inline constexpr Part kMp7Mag{"mp7_mag",
                              "weapons/mp7/mp7_regularmag_1p_mesh",
                              4176,
                              22944,
                              {{468, 0, 0, 152, 48}, {576, 468, 7296, 266, 48}, {1044, 1044, 20064, 180, 16}},
                              {1, 0, 1},
                              {0, 1, 0},
                              {-0.0132f, -0.1800f, 0.0739f},
                              {0.0132f, -0.0921f, 0.1328f}};
// The pilot's helmet on Going Hunting (walkhelmet.h): its visor, its shell with the mask, the straps and the hose, the two's depth draw.
inline constexpr Part kPilotHelmet{"pilot_helmet",
                                   "animations/characters/sp/sp_jet/pilothelmet_1p_mesh",
                                   48936,
                                   165552,
                                   {{612, 0, 0, 152, 48}, {11622, 612, 7296, 2606, 48}, {12234, 12234, 132384, 2073, 16}},
                                   {},
                                   {},
                                   {-0.1350f, -0.6583f, -0.1309f},
                                   {0.1350f, 0.1650f, 0.1728f},
                                   {1, 13, 13}};
inline constexpr const Part* kParts[] = {&kMp7Mag, &kPilotHelmet};

// The file: this head, then the vertex buffer's bytes, then the index buffer's, both as the game has them.
struct Head {
    char magic[8];
    uint32_t headBytes, vertexBytes, indexBytes, sections;
    Section section[kSections];
    uint32_t sum;  // of both buffers' bytes
};
inline constexpr char kMagic[8] = {'B', 'F', '3', 'V', 'R', 'P', 'T', '1'};
static_assert(sizeof(Head) == 8 + 4 * 4 + kSections * 20 + 4, "the parts' file's head as its readers have it");

inline uint32_t Sum(const uint8_t* bytes, size_t size, uint32_t sum = 2166136261u) {
    for (size_t i = 0; i < size; ++i)
        sum = (sum ^ bytes[i]) * 16777619u;
    return sum;
}

inline float Half(const uint8_t* at) {
    uint16_t h;
    std::memcpy(&h, at, sizeof(h));
    const float sign = (h & 0x8000u) ? -1.0f : 1.0f;
    const int exponent = (h >> 10) & 31, fraction = h & 1023;
    if (exponent == 31)
        return fraction ? NAN : sign * INFINITY;
    return exponent ? sign * std::ldexp(1.0f + static_cast<float>(fraction) / 1024.0f, exponent - 15) : sign * std::ldexp(static_cast<float>(fraction), -24);
}
// The nearest half (no infinity, nothing below 2^-14: a texture's coordinate).
inline void PutHalf(float value, uint8_t* at) {
    uint16_t h = value < 0.0f ? 0x8000u : 0u;
    const float size = std::fabs(value);
    if (size >= 6.1035156e-5f && size < 65504.0f) {
        int exponent = 0;
        const float fraction = std::frexp(size, &exponent);  // size = fraction * 2^exponent, fraction 0.5 to 1
        const long bits = std::lround((fraction * 2.0f - 1.0f) * 1024.0f);
        h = static_cast<uint16_t>(h + static_cast<uint16_t>(((exponent + 14) << 10) + bits));  // (bits 1024: the next exponent's first)
    }
    std::memcpy(at, &h, sizeof(h));
}

// The buffers are that mesh's: their sizes, every index inside its draw's vertices, every vertex on one of its two bones and inside its box. why: what isn't.
inline bool Check(const Part& part, const std::vector<uint8_t>& vertices, const std::vector<uint8_t>& indices, std::string& why) {
    if (vertices.size() != part.vertexBytes || indices.size() != part.indexBytes) {
        why = std::to_string(vertices.size()) + " vertex bytes and " + std::to_string(indices.size()) + " index bytes, not its " +
              std::to_string(part.vertexBytes) + " and " + std::to_string(part.indexBytes);
        return false;
    }
    for (int s = 0; s < kSections; ++s) {
        const Section& section = part.section[s];
        if ((static_cast<size_t>(section.start) + section.count) * 2 > indices.size() ||
            section.vertexOffset + static_cast<size_t>(section.vertices) * section.stride > vertices.size()) {
            why = "its draw " + std::to_string(section.count) + "/" + std::to_string(section.start) + " doesn't fit its buffers";
            return false;
        }
        for (uint32_t i = 0; i < section.count; ++i) {
            uint16_t index;
            std::memcpy(&index, indices.data() + (static_cast<size_t>(section.start) + i) * 2, sizeof(index));
            if (index >= section.vertices) {
                why = "its draw " + std::to_string(section.count) + "/" + std::to_string(section.start) + " names vertex " + std::to_string(index) + " of " +
                      std::to_string(section.vertices);
                return false;
            }
        }
        for (uint32_t v = 0; v < section.vertices; ++v) {
            const uint8_t* vertex = vertices.data() + section.vertexOffset + static_cast<size_t>(v) * section.stride;
            bool fits = vertex[8] < 2 && vertex[9] == vertex[8] && vertex[10] == vertex[8] && vertex[11] == vertex[8];
            if (const int most = part.bones[s])
                fits = vertex[8] < most && vertex[9] < most && vertex[10] < most && vertex[11] < most;
            for (int i = 0; i < 3; ++i) {
                const float at = Half(vertex + i * 2);
                fits = fits && at >= part.boxMin[i] && at <= part.boxMax[i];
            }
            if (!fits) {
                why = "a vertex of its draw " + std::to_string(section.count) + "/" + std::to_string(section.start) + " off its bones or outside its box";
                return false;
            }
        }
    }
    return true;
}

// Its file's bytes; empty (and why) when the buffers aren't that mesh's.
inline std::vector<uint8_t> Pack(const Part& part, const std::vector<uint8_t>& vertices, const std::vector<uint8_t>& indices, std::string& why) {
    if (!Check(part, vertices, indices, why))
        return {};
    Head head{};
    std::memcpy(head.magic, kMagic, sizeof(head.magic));
    head.headBytes = sizeof(Head), head.vertexBytes = part.vertexBytes, head.indexBytes = part.indexBytes, head.sections = kSections;
    std::memcpy(head.section, part.section, sizeof(head.section));
    head.sum = Sum(indices.data(), indices.size(), Sum(vertices.data(), vertices.size()));
    std::vector<uint8_t> file(sizeof(head));
    std::memcpy(file.data(), &head, sizeof(head));
    file.insert(file.end(), vertices.begin(), vertices.end());
    file.insert(file.end(), indices.begin(), indices.end());
    return file;
}
inline size_t FileBytes(const Part& part) { return sizeof(Head) + part.vertexBytes + part.indexBytes; }
// ... and back. False (and why): not that part's, cut short, or changed since.
inline bool Unpack(const Part& part, const std::vector<uint8_t>& file, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices, std::string& why) {
    Head head{};
    if (file.size() != FileBytes(part)) {
        why = "the file holds " + std::to_string(file.size()) + " bytes, not its " + std::to_string(FileBytes(part));
        return false;
    }
    std::memcpy(&head, file.data(), sizeof(head));
    if (std::memcmp(head.magic, kMagic, sizeof(kMagic)) != 0 || head.headBytes != sizeof(Head) || head.vertexBytes != part.vertexBytes ||
        head.indexBytes != part.indexBytes || head.sections != kSections || std::memcmp(head.section, part.section, sizeof(head.section)) != 0) {
        why = "the file is another part's, or an older version's";
        return false;
    }
    if (head.sum != Sum(file.data() + sizeof(Head), file.size() - sizeof(Head))) {
        why = "the file was changed since it was made";
        return false;
    }
    vertices.assign(file.begin() + sizeof(Head), file.begin() + sizeof(Head) + part.vertexBytes);
    indices.assign(file.begin() + sizeof(Head) + part.vertexBytes, file.end());
    return Check(part, vertices, indices, why);
}

// Its rounds' look. The game draws them with a brass material of their own, which no draw of the gun's body has bound; the mod draws them with the body's,
// so their texture coordinates are laid onto the cartridge the gun's own texture has painted on it (mp7_d, 2048 by 2048, where its port shows the one in
// the chamber): the case and the bullet along its side picture, the head on its head's circle, 4 pixels or more inside the outline. Measured on the
// game's texture: the case x 1156 to 1231, y 1210 to 1271; the bullet from there to x 1111; the head about (897.5 1194), 32 across. The same picture one
// whole turn on each way, u + 1 and v - 1: the sampler wraps, and the camouflaged look leaves out what lies there (its brass uncamouflaged).
inline constexpr float kPaint = 2048.0f;
inline void PaintRounds(const Part& part, std::vector<uint8_t>& vertices) {
    const Section& rounds = part.section[kRounds];
    // Along the round as the game's mesh has it (u), on the picture: the pixel along it, and its lowest and highest across it.
    static constexpr struct { float u, x, low, high; } kAlong[] = {{0.423f, 1129, 1225, 1258}, {0.434f, 1138, 1220, 1263}, {0.454f, 1156, 1215, 1267}, {0.995f, 1227, 1215, 1267}};
    for (uint32_t v = 0; v < rounds.vertices; ++v) {
        uint8_t* uv = vertices.data() + rounds.vertexOffset + static_cast<size_t>(v) * rounds.stride + 32;
        const float u = Half(uv), w = Half(uv + 2);
        float x, y;
        if (w >= 0.7f) {  // the case's head
            x = 897.5f + 28.0f * (u - 0.8515f) / 0.1055f;
            y = 1194.0f + 28.0f * (w - 0.858f) / 0.1f;
        } else {  // its side, once round from v 0.319 to 0.450: across the picture and back, so the seam's two sides meet
            size_t k = 1;
            while (k + 1 < std::size(kAlong) && u > kAlong[k].u)
                ++k;
            const auto& a = kAlong[k - 1];
            const auto& b = kAlong[k];
            const float along = std::fmin(std::fmax((u - a.u) / (b.u - a.u), 0.0f), 1.0f);
            const float round = std::fmin(std::fmax((w - 0.319f) / 0.131f, 0.0f), 1.0f), across = 1.0f - std::fabs(2.0f * round - 1.0f);
            const float low = a.low + along * (b.low - a.low), high = a.high + along * (b.high - a.high);
            x = a.x + along * (b.x - a.x);
            y = low + across * (high - low);
        }
        PutHalf((x + 0.5f) / kPaint + 1.0f, uv);
        PutHalf((y + 0.5f) / kPaint - 1.0f, uv + 2);
    }
}

// ---------------------------------------------------------------- where it is: 3x4s by rows (turn | place), metres, as the game's bones

inline void Compose(const float* a, const float* b, float* out) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            out[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        out[i * 4 + 3] += a[i * 4 + 3];
    }
}
inline void Apply(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}
// The turn about v by its length (radians), into a 3x4's turn.
inline void Turn(const float* v, float* out) {
    const float angle = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    const float a[3] = {angle > 1e-6f ? v[0] / angle : 1.0f, angle > 1e-6f ? v[1] / angle : 0.0f, angle > 1e-6f ? v[2] / angle : 0.0f};
    const float c = std::cos(angle), s = std::sin(angle), t = 1.0f - c;
    const float m[9] = {t * a[0] * a[0] + c,        t * a[0] * a[1] - s * a[2], t * a[0] * a[2] + s * a[1],
                        t * a[0] * a[1] + s * a[2], t * a[1] * a[1] + c,        t * a[1] * a[2] - s * a[0],
                        t * a[0] * a[2] - s * a[1], t * a[1] * a[2] + s * a[0], t * a[2] * a[2] + c};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            out[i * 4 + j] = m[i * 3 + j];
}
// The turn from a to b, as Turn takes it (for less than half a turn).
inline void TurnFrom(const float* a, const float* b, float* out) {
    float m[9];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i * 3 + j] = b[i * 4] * a[j * 4] + b[i * 4 + 1] * a[j * 4 + 1] + b[i * 4 + 2] * a[j * 4 + 2];
    const float skew[3] = {m[7] - m[5], m[2] - m[6], m[3] - m[1]};
    const float sine = 0.5f * std::sqrt(skew[0] * skew[0] + skew[1] * skew[1] + skew[2] * skew[2]), cosine = 0.5f * (m[0] + m[4] + m[8] - 1.0f);
    const float scale = sine > 1e-6f ? 0.5f * std::atan2(sine, cosine) / sine : 0.5f;
    for (int i = 0; i < 3; ++i)
        out[i] = skew[i] * scale;
}
// A 3x4 moved by move and turned by turn (radians) about the point middle of its own space.
inline void Moved(const float* from, const float* middle, const float* move, const float* turn, float* out) {
    float by[12] = {}, place[12], at[3], put[3];
    Turn(turn, by);
    Compose(by, from, place);
    Apply(from, middle, at);
    place[3] = place[7] = place[11] = 0.0f;
    Apply(place, middle, put);
    std::memcpy(out, place, sizeof(place));
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = at[i] + move[i] - put[i];
}

// Where the magazine is now: on the gun's frame bone, its rounds on it. Not shown: on no place at all (its bones all on one point).
struct Place {
    bool shown = true;
    float mag[12] = {}, rounds[12] = {};
};
// One draw's palette (its two entries of bones, 12 floats each, the rest as it was): the gun's frame bone as its own draw's palette has it, the magazine
// on it.
inline void Palette(const float* frame, const Place& place, int magBone, int roundsBone, float* bones) {
    if (!place.shown) {
        std::memset(bones + magBone * 12, 0, 48);
        std::memset(bones + roundsBone * 12, 0, 48);
        return;
    }
    Compose(frame, place.mag, bones + magBone * 12);
    Compose(bones + magBone * 12, place.rounds, bones + roundsBone * 12);
}

// ---------------------------------------------------------------- when the game draws none

// Counted on the gun's own body's colour draws (one for each eye of each frame) since the game last drew any of its magazines: the mod's from the eighth
// on, four frames with none. The game's, drawn after the body in each view, takes the count back to none at once, so the mod's is never drawn beside it but
// in the first pass a kit that brings one is drawn in after one that brings none (both at the same seat). Any thread.
// And whose it is gets said, for the log to settle what a kit brings: once each time the gun has come into the hands (none of its body's draws, of either
// pass, for kAway frames before), and once each time that changes.
class Watch {
public:
    static constexpr int kNone = 8;
    static constexpr int32_t kAway = 30;
    enum Whose : int { kNotSaid, kMods, kGames };
    // Each of the body's draws in this frame: its depth one, which comes first in each view, and its colour one, which counts. (One of the frame before that
    // another thread brings late is no gun come back.)
    void Body(uint32_t frame, bool colour) {
        if (static_cast<int32_t>(frame - frame_.exchange(frame, std::memory_order_relaxed)) > kAway)
            since_.store(0, std::memory_order_relaxed), said_.store(kNotSaid, std::memory_order_relaxed);
        for (std::atomic<int>* count : {&without_, &since_})
            if (colour && count->load(std::memory_order_relaxed) < kNone)
                count->fetch_add(1, std::memory_order_relaxed);
    }
    void Games() {
        for (std::atomic<int>* count : {&without_, &since_})
            if (count->load(std::memory_order_relaxed))
                count->store(0, std::memory_order_relaxed);
    }
    bool Ours() const { return without_.load(std::memory_order_relaxed) >= kNone; }
    // Asked at each draw of one, the mod's or the game's: true when that's to be said now. (The mod's only after as many of the body's draws with none of the
    // game's as Ours takes, counted from when the gun came: the one drawn in the first pass before the game's own isn't the kit's.)
    bool Says(Whose whose) {
        if (said_.load(std::memory_order_relaxed) == whose || (whose == kMods && since_.load(std::memory_order_relaxed) < kNone))
            return false;
        return said_.exchange(whose, std::memory_order_relaxed) != whose;
    }

private:
    std::atomic<int> without_{0}, since_{0}, said_{kNotSaid};  // the body's draws with none of the game's: ever, and since the gun came; what was last said
    std::atomic<uint32_t> frame_{0};                           // the body's last draw's
};

// The mod's own draws have the counts and starts of the game's: where a gun's draws are written down (weapon.txt "allrec"'s recording, "drawscan"'s lines) they're
// marked as the mod's, never to be taken for the game's. In a recording by this added to the draw's start, where no draw of the game's starts.
inline constexpr uint32_t kOwnDraw = 1u << 30;
inline int RecordedStart(uint32_t start, bool own) { return static_cast<int>(own ? start | kOwnDraw : start); }

// ---------------------------------------------------------------- in the game's own reload

// The game's own reload (X held) plays on the gun as ever: with no magazine of the kit's its hands work an unseen one. The mod's is where the game's own is
// in that reload on a kit that brings it, by that reload's recordings: in the gun; let go of down the grip and falling (its middle moved and turned about it,
// on the frame, by the time since it left); none for a moment, while the game swings its one magazine from the floor over to the hand; in the left hand, on its
// palm's bone as the game carries it; pushed home. The hand it goes by is the game's own as it is drawn, so it stays in it whatever the animation does.
struct Fall {
    float ms, at[3], turn[3];  // since it left its seat; mm; degrees (the turn's axis by its angle)
};
struct Animation {
    const Fall* fall;
    int falls;
    float inPalm[12];  // the fresh one on the left palm's bone
    float fallAfter;   // ms from the hand gone for the fresh one (below) till the old one leaves its seat
    float reach[3];    // where that palm is on the frame then
    bool empty;        // the old one empty: its rounds sunk in it (roundsDown) till the fresh one has its own
};
struct Gun {
    float seat[12], rounds[12];  // the magazine on the gun's frame, its rounds on it, as the game draws them seated
    float middle[3];             // the magazine's middle, on its own bone
    float palmPoint[3];          // the palm's point on its bone
    float rest[3];               // where that palm rests on the gun
    float downRight, downBelow;  // the hand has gone for the fresh one: its palm past this x and under this y on the frame
    float handAfter, roundsAfter, pushMs;  // ms: from the old one leaving its seat till the fresh one is in the hand, and till its rounds stand in it; and
                                           // how long the push home takes
    float nearSeat;              // m: the hand's magazine this near its seat, and it's being pushed home
    float roundsDown;            // m: how far an empty one's rounds are sunk in it
    Animation part, empty;       // the reload with rounds left, and from none
};

// No other move of the game's is to take it out. R alone doesn't tell: it's held through the raise of a gun taken with X held, a full gun's does nothing, and
// a sprint, a throw or a change of gun may come right after it. So the hand has to come off the gun and go for the fresh one at once, and to be where that
// reload has it as the old one would leave its seat: a raise's comes from elsewhere, never having been on the gun, and a put-away's is on its way out of
// sight by then. Till that moment nothing is seen to move. A sprint begun breaks the game's reload off.
class Follower {
public:
    // kReaching: the hand's gone for the fresh one, the old one still in its seat.
    enum class Step { kSeated, kReaching, kOut, kPushed };
    // How it ended: pushed home; broken off (the hand back on the gun or not known, a sprint, too long); no reload, the hand somewhere else.
    enum class End { kHome, kBroken, kElsewhere };
    struct In {
        double ms = 0.0;              // now
        double keyMs = -1.0;          // since the game's reload was last asked for (0: it is; below 0: never)
        const float* palm = nullptr;  // the game's left palm's bone on the gun's frame; null: not known
        int rounds = -1;              // in the gun by the game's own count, which picks its animation (0: from none); below 0: not known
        bool sprint = false;          // the player sprints: its key held, the stick forward (input::SprintHeld)
    };
    static constexpr double kKeyMs = 2500.0, kMostMs = 3000.0, kGapMs = 250.0;
    // The palm this near where the game's animation has it is there (m): on the gun at its rest, or at the fresh one. Wide, the game's poses (prone, crouched,
    // walking) shift it by centimetres, and still far from the other: in the recorded reloads it never comes nearer its rest than 20.7 cm before the push.
    static constexpr float kNear = 0.15f;
    // From the gun to the fresh one at once (ms of the game played): 117 to 140 in the six recorded reloads.
    static constexpr double kLeavesMs = 300.0;

    // Back in the gun at once: another gun in the hands, or the mod's not drawn.
    void Reset(double ms) {
        if (step_ != Step::kSeated)
            Over(ms, End::kBroken);
        palmKnown_ = atKnown_ = false;
        onGunAt_ = kNever;
    }

    // Once a frame, with that frame's hand. Out: where it's drawn till the next.
    void Run(const Gun& gun, const In& in, Place& out) {
        // (A paused game is drawn bit for bit the same: its clock stands with it. Nor does one long gap, a load's or a stall's, count as time played.)
        const double passed = in.ms - last_;
        const bool still = in.palm && palmKnown_ && std::memcmp(palmWas_, in.palm, sizeof(palmWas_)) == 0;
        const double step = still || passed <= 0.0 ? 0.0 : passed < kGapMs ? passed : kGapMs;
        clock_ += step;
        last_ = in.ms;
        palmKnown_ = in.palm != nullptr;
        if (palmKnown_)
            std::memcpy(palmWas_, in.palm, sizeof(palmWas_));
        float palm[3] = {};
        bool sound = palmKnown_;
        for (int i = 0; i < 12 && sound; ++i)
            sound = std::isfinite(in.palm[i]);
        if (sound)
            Apply(in.palm, gun.palmPoint, palm);
        const bool onGun = sound && Apart(palm, gun.rest) < kNear;
        if (onGun)
            onGunAt_ = clock_;
        if (in.sprint && !sprintWas_) {  // (what was asked for before it is asked for no more)
            if (step_ != Step::kSeated)
                Over(in.ms, End::kBroken);
            askedFrom_ = in.ms;
        }
        sprintWas_ = in.sprint;
        if (step_ == Step::kSeated) {
            // A reload asked for since the last one ended, and the hand off the gun and gone for the magazine at once.
            const bool asked = in.keyMs >= 0.0 && in.keyMs < kKeyMs && in.ms - in.keyMs > askedFrom_;
            if (sound && asked && clock_ - onGunAt_ <= kLeavesMs && palm[0] > gun.downRight && palm[1] < gun.downBelow) {
                // (Gone there between this frame and the one before, at the moment its way crosses into it: the fall is faster than a frame tells.)
                float part = atKnown_ ? 0.0f : 1.0f;
                if (atKnown_ && at_[0] <= gun.downRight)
                    part = std::fmax(part, (gun.downRight - at_[0]) / (palm[0] - at_[0]));
                if (atKnown_ && at_[1] >= gun.downBelow)
                    part = std::fmax(part, (at_[1] - gun.downBelow) / (at_[1] - palm[1]));
                step_ = Step::kReaching, since_ = clock_ - (1.0 - part) * step, beganAt_ = in.ms, left_ = false;
                animation_ = in.rounds == 0 ? &gun.empty : &gun.part;
            }
        } else if (!sound || clock_ - since_ > kMostMs || onGun) {
            Over(in.ms, End::kBroken);
        }
        atKnown_ = sound;
        std::memcpy(at_, palm, sizeof(at_));
        out.shown = true;
        std::memcpy(out.mag, gun.seat, sizeof(out.mag));
        std::memcpy(out.rounds, gun.rounds, sizeof(out.rounds));
        if (step_ == Step::kSeated)
            return;
        const double gone = clock_ - since_ - animation_->fallAfter;  // since the old one left its seat
        if (step_ == Step::kReaching && gone >= 0.0) {
            off_ = Apart(palm, animation_->reach);
            if (off_ >= kNear) {
                Over(in.ms, End::kElsewhere);
                return;
            }
            step_ = Step::kOut, left_ = true;
        }
        if (animation_->empty && gone < gun.roundsAfter)
            out.rounds[7] -= gun.roundsDown;
        if (step_ == Step::kReaching)
            return;
        if (step_ == Step::kOut) {
            if (gone < gun.handAfter) {
                out.shown = Falling(gun, *animation_, static_cast<float>(gone), out.mag);
                return;
            }
            float held[12], middle[3], seated[3];
            Compose(in.palm, animation_->inPalm, held);
            Apply(held, gun.middle, middle);
            Apply(gun.seat, gun.middle, seated);
            if (Apart(middle, seated) >= gun.nearSeat) {
                std::memcpy(out.mag, held, sizeof(out.mag));
                return;
            }
            step_ = Step::kPushed, pushedAt_ = clock_;
            std::memcpy(from_, held, sizeof(from_));
        }
        // Home from where the hand had it: the hand's own push goes on under it, its palm against its base.
        const float part = static_cast<float>((clock_ - pushedAt_) / gun.pushMs);
        if (part >= 1.0f) {
            Over(in.ms, End::kHome);
            return;
        }
        float a[3], b[3], move[3], turn[3];
        Apply(from_, gun.middle, a);
        Apply(gun.seat, gun.middle, b);
        TurnFrom(from_, gun.seat, turn);
        for (int i = 0; i < 3; ++i)
            move[i] = (b[i] - a[i]) * part, turn[i] *= part;
        Moved(from_, gun.middle, move, turn, out.mag);
    }
    Step Now() const { return step_; }
    bool Empty() const { return animation_ && animation_->empty; }  // the reload it last followed: the one from none
    bool Left() const { return left_; }                             // ... its old one left its seat (else nothing was seen to move)
    End Ended() const { return end_; }
    bool Home() const { return end_ == End::kHome; }
    double Took() const { return overAt_ - beganAt_; }              // ... ms, from the hand gone for the magazine
    float Off() const { return off_; }                              // ... m, the palm from where that reload has it as the old one leaves its seat

private:
    static float Apart(const float* a, const float* b) {
        return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
    }
    void Over(double ms, End end) { step_ = Step::kSeated, overAt_ = askedFrom_ = ms, end_ = end; }
    static bool Falling(const Gun& gun, const Animation& animation, float gone, float* out) {
        if (animation.falls < 2 || gone >= animation.fall[animation.falls - 1].ms)
            return false;
        int k = 1;
        while (gone > animation.fall[k].ms)
            ++k;
        const Fall &a = animation.fall[k - 1], &b = animation.fall[k];
        const float part = (gone - a.ms) / (b.ms - a.ms);
        float move[3], turn[3];
        for (int i = 0; i < 3; ++i) {
            move[i] = (a.at[i] + part * (b.at[i] - a.at[i])) * 0.001f;
            turn[i] = (a.turn[i] + part * (b.turn[i] - a.turn[i])) * (3.14159265f / 180.0f);
        }
        Moved(gun.seat, gun.middle, move, turn, out);
        return true;
    }

    static constexpr double kNever = -1.0e30;
    Step step_ = Step::kSeated;
    End end_ = End::kBroken;
    const Animation* animation_ = nullptr;
    double clock_ = 0.0, last_ = 0.0, since_ = 0.0, pushedAt_ = 0.0, onGunAt_ = kNever;  // by the game played; onGunAt_: the palm last on the gun
    double beganAt_ = 0.0, overAt_ = kNever, askedFrom_ = kNever;  // now's; askedFrom_: a reload asked for before it doesn't count
    float from_[12] = {}, palmWas_[12] = {}, at_[3] = {}, off_ = 0.0f;  // the push's start; the last frame's hand, and its palm's point
    bool palmKnown_ = false, atKnown_ = false, sprintWas_ = false, left_ = false;
};

}  // namespace ownmag
