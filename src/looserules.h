#pragma once
// Things lying in the world that the mod draws with the first person's own draws (magazines, cases, shells, a gun let go of, the grenade on the ground):
// each hidden by what stands before it, and each with its own gun's look. docs/research/loose-look.md has the frame's numbers.
//
// Seen through walls (weapon.txt "loosedepth"). The game draws the first person first in each eye's picture, with the world's own depth (z = 1.000003 w -
// 0.06, the same near plane and range as the world's), and marks its pixels in the stencil with 32. The world's own surfaces come after it with 2 and the
// test "2 >= what's there": where a pixel is marked 32 no surface of the world is ever drawn, however near it stands. That keeps the gun in the hands in
// front of a wall it's pushed into; a magazine lying behind the wall, drawn by the gun's own draw and so marked 32 too, was seen through it, from any
// distance, in both eyes. Marked 2, as every other thing of the world is, it's drawn over by whatever stands nearer, by the depth it always had.
//
// Turning into another gun's (weapon.txt "looseown"). A magazine lying was drawn by whichever gun of the kind the game drew at that moment, its magazine's
// mesh at the place where the old one lay: an MP7's became an AK's as the AK was picked up. Each has its own gun's number now (OwnKey): that gun's draws
// alone draw it, and while the game draws another gun, a pistol, a knife or none, the mod draws it from what it kept of that gun's draws (gunhost.h).
//
// Header only, no calls of the game's nor the graphics card's: looselook.cpp and skin.cpp run it, tools/looseseentest.cpp checks it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace looserules {

// ---------------------------------------------------------------- the stencil
constexpr unsigned kFirstPerson = 32;  // what the game marks the first person's pixels with
constexpr unsigned kWorld = 2;         // ... and the world's own surfaces theirs (GREATER_EQUAL: drawn over anything marked 2 or less)

// A depth and stencil state as far as the mark goes (D3D11's own numbers: func 8 ALWAYS, op 1 KEEP, op 3 REPLACE).
struct Stencil {
    bool on = false;
    unsigned readMask = 0xFF, writeMask = 0xFF;
    int func = 8, pass = 3, depthFail = 1;
};
// A draw that only marks: always drawn, its number put where it's seen. Another kind of state (one that tests against the 32s) isn't touched.
inline bool OnlyMarks(const Stencil& s) {
    return s.on && s.func == 8 && s.pass == 3 && s.depthFail == 1 && (s.writeMask & 0xFF) == 0xFF;
}
// The number a draw goes with: world: a thing lying in the world, else one in a hand. Any number but these two is another pass's own: kept.
inline unsigned RefFor(bool world, unsigned now, unsigned worldRef) {
    return now == kFirstPerson || now == worldRef ? (world ? worldRef : kFirstPerson) : now;
}
// Whether the world's surface (its number, its depth) is drawn over what's there (the mark there, its depth): the world's own test, GREATER_EQUAL on the
// stencil and LESS_EQUAL on the depth.
inline bool WorldCovers(unsigned world, float worldDepth, unsigned there, float thereDepth) {
    return world >= there && worldDepth <= thereDepth;
}

// ---------------------------------------------------------------- the depth (the game's own projection, the first person's and the world's alike)
constexpr double kNearPlane = 0.06, kSlope = 1.000003;
inline double DepthOf(double metres) {  // 0 at the near plane, 1 far away
    return metres > 0.0 ? kSlope - kNearPlane / metres : 0.0;
}
inline double MetresOf(double depth) {
    return depth < kSlope ? kNearPlane / (kSlope - depth) : 1e9;
}
// How far apart (metres) two surfaces at that distance must be for the 24-bit depth to tell them apart.
inline double Resolves(double metres) {
    return metres * metres / kNearPlane / 16777215.0;
}

// ---------------------------------------------------------------- whose it is
// The kinds of thing (skin.cpp's LooseKind; a gun is drawn whole by its own way).
enum Family { kRifleMag = 1, kHeldMag = 2, kM320Case = 3, kSmawCase = 4, kGun = 5, kShell = 6 };
inline bool Drawable(int family) {
    return family == kRifleMag || family == kHeldMag || family == kM320Case || family == kSmawCase || family == kShell;
}
// hostrules::kLooseBit: a number of these is no gun's (a gun's is its body's count of indices).
constexpr uint32_t kBit = 0x40000000u;
constexpr uint32_t kGunMask = 0x3FFFFu;  // 18 bits: no gun's body has that many indices
// family, the gun's own number (0: the M416's things, the launchers' cases), its other magazine (the MP7's extended one), and which of the magazine's four
// parts it had as it left (its rounds at its top, or none): one that left empty never shows another's rounds.
inline uint32_t OwnKey(int family, uint32_t gun, bool extended, unsigned parts) {
    return kBit | (static_cast<uint32_t>(family & 7) << 23) | (extended ? 1u << 22 : 0u) | ((parts & 0xFu) << 18) | (gun & kGunMask);
}
inline int FamilyOf(uint32_t key) { return static_cast<int>((key >> 23) & 7u); }
inline uint32_t GunOf(uint32_t key) { return key & kGunMask; }
inline bool ExtendedOf(uint32_t key) { return (key >> 22 & 1u) != 0; }
// Whether the gun the game draws now (its number, its other magazine on it) is the one a thing came from.
inline bool SameGun(uint32_t key, int family, uint32_t gun, bool extended) {
    return FamilyOf(key) == family && GunOf(key) == (gun & kGunMask) && ExtendedOf(key) == extended;
}
// The old straight fall's one magazine (skin.cpp's Drop: where loose takes none), its number of: drawn with this gun's own draws? Its own gun's alone, and
// with any other out it isn't drawn at all; with "looseown 0", or a number it never got, by whichever gun's, as before.
inline bool FallDrawnBy(bool own, uint32_t of, int family, uint32_t gun, bool extended) {
    return !own || !of || SameGun(of, family, gun, extended);
}

// The things lying now, each with its number. One thread writes (the one that steps them), those that draw read: the caller's lock.
struct Owners {
    static constexpr int kMost = 16;
    struct One {
        int id = 0;
        uint32_t key = 0;
    };
    One one[kMost];
    // Gone from the ground, a number is kept this long before what's kept of its gun is let go of: a gun's next magazine is dropped in a moment.
    static constexpr unsigned long long kKeepMs = 10000;
    struct Kept {
        uint32_t key = 0;
        unsigned long long lastAt = 0;  // a thing of it lying then
        uint32_t live = 0;              // the frame its own gun's draw last drew one (0: never)
        uint32_t since = 0;             // ... and the first of the frames running it has
        int said = 0;                   // what the log has said of it: 0 nothing, 1 it can't be drawn by the mod, 2 it is
    };
    Kept kept[kMost];

    uint32_t KeyOf(int id) const {
        for (const One& o : one)
            if (id && o.id == id)
                return o.key;
        return 0;
    }
    Kept* Of(uint32_t key) {
        for (Kept& k : kept)
            if (key && k.key == key)
                return &k;
        return nullptr;
    }
    // One started (or met without a number): its number from now on. The first one said stays.
    bool Start(int id, uint32_t key, unsigned long long now) {
        if (!id || !key || KeyOf(id))
            return false;
        for (One& o : one)
            if (!o.id) {
                o.id = id, o.key = key;
                Touch(key, now);
                return true;
            }
        return false;
    }
    void Touch(uint32_t key, unsigned long long now) {
        if (Kept* k = Of(key)) {
            k->lastAt = now;
            return;
        }
        Kept* slot = nullptr;
        for (Kept& k : kept)
            if (!k.key || !slot || (slot->key && k.lastAt < slot->lastAt))
                slot = &k;
        *slot = Kept{key, now};
    }
    // Once a frame: the things lying now (their ids). The numbers of those gone are forgotten; gone (room for kMost): the numbers nothing lies of any more
    // for kKeepMs. How many.
    int Prune(const int* ids, int n, unsigned long long now, uint32_t* gone) {
        for (One& o : one) {
            if (!o.id)
                continue;
            const bool here = std::find(ids, ids + n, o.id) != ids + n;
            if (here)
                Touch(o.key, now);
            else
                o = One{};
        }
        int out = 0;
        for (Kept& k : kept)
            if (k.key && now - k.lastAt > kKeepMs) {
                gone[out++] = k.key;
                k = Kept{};
            }
        return out;
    }
    int ClearAll(uint32_t* gone) {  // (another level: everything at once)
        int out = 0;
        for (Kept& k : kept)
            if (k.key)
                gone[out++] = k.key;
        *this = Owners{};
        return out;
    }
};

// Drawn from what's kept in this pass, or left to its own gun's draw, which comes later in it: that gun drawn already in this frame, or, in the depth pass
// (the picture's first), in the frame before. In the one frame a gun goes, the colour pass sees it gone and draws the thing itself: never a frame without
// it. Drawn twice for once (a pass the game made out of order) it's the same picture.
inline bool HostedNow(uint32_t live, uint32_t frame, bool colourPass) {
    if (!live)
        return true;
    return live != frame && !(live + 1 == frame && !colourPass);
}

// ---------------------------------------------------------------- weapon.txt
struct Words {
    bool own = true;       // "looseown 0/1": each keeps its own gun's look
    bool depth = true;     // "loosedepth 0/1": hidden by what stands before it
    unsigned ref = kWorld; // ... "loosedepth 1 N": with this number in the stencil (a test)
    bool walls = true;     // "loosewalls 0/1": a thing thrown runs into walls
    bool test = false;     // "loosetest AHEAD RIGHT DOWN": a magazine laid there once, each time the line changes
    float at[3] = {};
    int survey = 0;        // "loosesurvey N": the stencil and depth states of N pictures' draws, counted and logged once
    bool operator==(const Words& o) const {
        return own == o.own && depth == o.depth && ref == o.ref && walls == o.walls && test == o.test && std::equal(at, at + 3, o.at) && survey == o.survey;
    }
    bool operator!=(const Words& o) const { return !(*this == o); }
};
constexpr const char* kWordNames[] = {"looseown", "loosedepth", "loosewalls", "loosetest", "loosesurvey"};

namespace detail {
inline bool Letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
// After the word where it stands alone in the line (up to its end), or null.
inline const char* After(const char* line, const char* end, const char* word) {
    const size_t n = std::strlen(word);
    for (const char* at = line; at + n <= end; ++at)
        if (std::memcmp(at, word, n) == 0 && (at == line || !Letter(at[-1])) && (at + n == end || !Letter(at[n])))
            return at + n;
    return nullptr;
}
inline int Numbers(const char* from, const char* end, float* out, int most) {
    char text[96];
    const size_t n = std::min<size_t>(static_cast<size_t>(end - from), sizeof(text) - 1);
    std::memcpy(text, from, n);
    text[n] = 0;
    int got = 0;
    for (char* at = text; got < most;) {
        char* next = nullptr;
        const float v = std::strtof(at, &next);
        if (next == at || !std::isfinite(v))
            break;
        out[got++] = v;
        at = next;
    }
    return got;
}
}  // namespace detail

// The words' own lines in the whole file; a word with no line: its default. A line starting with # or ; or // is a note.
inline Words ReadWords(const char* text) {
    Words w;
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        const char* stop = end ? end : line + std::strlen(line);
        const char* first = line;
        while (first < stop && (*first == ' ' || *first == '\t'))
            ++first;
        const bool note = first < stop && (*first == '#' || *first == ';' || (*first == '/' && first + 1 < stop && first[1] == '/'));
        if (!note) {
            float v[3] = {};
            if (const char* a = detail::After(line, stop, "looseown")) {
                w.own = detail::Numbers(a, stop, v, 1) < 1 || v[0] != 0.0f;
            } else if (const char* b = detail::After(line, stop, "loosedepth")) {
                const int n = detail::Numbers(b, stop, v, 2);
                w.depth = n < 1 || v[0] != 0.0f;
                if (n == 2 && v[1] >= 0.0f && v[1] <= 255.0f)
                    w.ref = static_cast<unsigned>(v[1]);
            } else if (const char* c = detail::After(line, stop, "loosewalls")) {
                w.walls = detail::Numbers(c, stop, v, 1) < 1 || v[0] != 0.0f;
            } else if (const char* d = detail::After(line, stop, "loosetest")) {
                if (detail::Numbers(d, stop, v, 3) == 3 && std::fabs(v[0]) <= 50.0f && std::fabs(v[1]) <= 50.0f && std::fabs(v[2]) <= 50.0f) {
                    w.test = true;
                    std::copy(v, v + 3, w.at);
                }
            } else if (const char* e = detail::After(line, stop, "loosesurvey")) {
                w.survey = detail::Numbers(e, stop, v, 1) == 1 ? std::clamp(static_cast<int>(v[0]), 0, 600) : 1;
            }
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}
// A line of one of these words, for the reader's chain to pass over ("loose" and "looselie" are found inside others).
inline bool Taken(const char* line) {
    if (!line)
        return false;
    const char* end = std::strchr(line, '\n');
    const char* stop = end ? end : line + std::strlen(line);
    for (const char* word : kWordNames)
        if (detail::After(line, stop, word))
            return true;
    return false;
}

// ---------------------------------------------------------------- the test's place
// So many metres ahead of the eye along the ground's level, to the right, and below the eye: a magazine upright there, its front the way the eye looks
// (3x4, its own space into the eye's). False: looking straight up or down, or a number not finite.
inline bool TestPlace(const float* eye, const float* look, const float* at, float* bone) {
    const float l = std::sqrt(look[0] * look[0] + look[2] * look[2]);
    if (!(l > 0.1f))
        return false;
    const float f[3] = {look[0] / l, 0.0f, look[2] / l};
    const float r[3] = {-f[2], 0.0f, f[0]};  // (y up, the look down -z has +x on its right)
    const float rows[12] = {f[2], 0.0f, f[0], eye[0] + f[0] * at[0] + r[0] * at[1],
                            0.0f, 1.0f, 0.0f, eye[1] - at[2],
                            -f[0], 0.0f, f[2], eye[2] + f[2] * at[0] + r[2] * at[1]};
    for (float v : rows)
        if (!std::isfinite(v))
            return false;
    std::memcpy(bone, rows, sizeof(rows));
    return true;
}

// ---------------------------------------------------------------- walls
// What a thing thrown runs into besides the ground (loose.h knows planes alone: "the ground under it, or anything it runs into"; till now it was given only
// the ground, and a magazine thrown at a wall lay behind it). A short way ahead of each thing in the air is asked of the game's own ray (ground::Sweep);
// what it meets, wall-like, is a plane for that thing alone round that point. The answer is two or three frames late: so asked far enough ahead, and at a
// low frame rate, where it's through all the same by the time it's told, the wall counts once from as far behind it as it has got.
struct Wall {
    int id = 0;
    float point[3] = {}, normal[3] = {};  // the world
    float left = 0.0f;                    // s it stands on without being met again
    float at[3] = {};                     // where the thing that met it is now (its middle, the world): the one it counts for
    float behind = 0.0f, across = 0.0f;   // m behind it and round the met point it counts (kBehind, kAcross; the frame it's told, as far as the thing is)
};
struct Walls {
    static constexpr int kMost = 12;
    static constexpr int kAsksAFrame = 1;    // (the game's thread casts two a frame: the ground's own rays keep theirs)
    static constexpr float kAhead = 0.10f;   // s of flight asked ahead, and at least kLeast
    static constexpr float kLeast = 0.25f;
    static constexpr float kSlow = 0.5f;     // m/s: slower, it's settling on the ground
    static constexpr float kStands = 1.5f;
    static constexpr float kAcross = 0.35f;  // m round the met point where the plane counts: a crate's side ends
    static constexpr float kBehind = 0.20f;  // m behind it: a thing further in is on the wall's other side
    static constexpr float kPast = 1.2f;     // m behind it the thing that met it may have got by the time it's told: put back out of it then
    static constexpr float kSame = 0.02f;    // m: a place asked for this near where a thing was last is that thing's
    static constexpr float kSteep = 0.6f;    // a normal's up at most this: a floor or a slope is the ground's own
    static constexpr float kGiveUp = 0.4f;   // s without an answer
    struct Track {
        int id = 0;
        uint32_t serial = 0;
        float waited = 0.0f;
        float since = 0.0f;  // since its last ask
    };
    Track track[kMost];
    Wall wall[kMost];

    // Each frame: time passes; the tracks of things gone are dropped.
    void Pass(float dt, const int* ids, int n) {
        for (Track& t : track) {
            if (!t.id)
                continue;
            t.since += dt;
            if (t.serial && (t.waited += dt) > kGiveUp)
                t.serial = 0;
            if (std::find(ids, ids + n, t.id) == ids + n)
                t = Track{};
        }
        for (Wall& w : wall) {
            if (w.id && ((w.left -= dt) <= 0.0f || std::find(ids, ids + n, w.id) == ids + n))
                w = Wall{};
            w.behind = kBehind, w.across = kAcross;
        }
    }
    // ... and each thing's middle now (the world).
    void Now(int id, const float* at) {
        for (Wall& w : wall)
            if (id && w.id == id)
                std::copy(at, at + 3, w.at);
    }
    // The segment to ask for a thing at at (the world), at speed velocity, reach its own half length: false when there's none to ask (too slow, one under
    // way). Asked(id, serial) says it was.
    bool Ask(int id, const float* at, const float* velocity, float reach, float* to) {
        const float speed = std::sqrt(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
        if (!id || !(speed > kSlow) || !std::isfinite(speed))
            return false;
        const Track* t = Find(id);
        if (t && t->serial)
            return false;
        const float ahead = std::max(kLeast, speed * kAhead) + reach;
        for (int i = 0; i < 3; ++i)
            to[i] = at[i] + velocity[i] / speed * ahead;
        return true;
    }
    float Since(int id) {
        const Track* t = Find(id);
        return t ? t->since : 1e9f;
    }
    void Asked(int id, uint32_t serial) {
        Track* t = Find(id);
        for (Track& k : track)
            if (!t && !k.id)
                t = &k;
        if (t)
            *t = Track{id, serial, 0.0f, 0.0f};
    }
    // Its answer: met something (point, its normal out of it), or nothing; now: where the thing is by now. It started from the wall's open side: found
    // behind it, it went through since.
    void Back(int id, bool hit, const float* point, const float* normal, const float* now) {
        if (Track* t = Find(id))
            t->serial = 0;
        if (!hit || !(std::fabs(normal[1]) <= kSteep))
            return;
        const float l = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
        if (!(l > 0.5f) || !std::isfinite(point[0] + point[1] + point[2]))
            return;
        Wall* slot = nullptr;
        for (Wall& w : wall)  // the same wall met again: brought up to date; else a free place; else the one with the least time left
            if (w.id == id && (w.normal[0] * normal[0] + w.normal[1] * normal[1] + w.normal[2] * normal[2]) / l > 0.95f) {
                slot = &w;
                break;
            }
        for (Wall& w : wall)
            if (!slot && !w.id)
                slot = &w;
        for (Wall& w : wall)
            if (!slot || (slot->id && slot->id != id && w.left < slot->left))
                slot = &w;
        slot->id = id;
        slot->left = kStands;
        slot->behind = kBehind, slot->across = kAcross;
        for (int i = 0; i < 3; ++i)
            slot->point[i] = point[i], slot->normal[i] = normal[i] / l, slot->at[i] = now[i];
        float off = 0.0f, round = 0.0f;
        From(*slot, now, off, round);
        if (off < 0.0f && off > -kPast)
            slot->behind = std::max(kBehind, 0.02f - off), slot->across = std::max(kAcross, round + 0.02f);
    }
    // How far a place is out of a wall (below 0: behind it), and round the point it was met at.
    static void From(const Wall& w, const float* at, float& off, float& round) {
        const float d[3] = {at[0] - w.point[0], at[1] - w.point[1], at[2] - w.point[2]};
        off = d[0] * w.normal[0] + d[1] * w.normal[1] + d[2] * w.normal[2];
        round = std::sqrt(std::max(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] - off * off, 0.0f));
    }
    // The walls for the thing at this place (the world): those it met itself (never another's: one falling past a wall's other side isn't pulled through it),
    // near where it met them, from their open side or not far behind it. How many.
    int Near(const float* at, const Wall** out, int most) const {
        int n = 0;
        for (const Wall& w : wall) {
            if (!w.id || n >= most || std::fabs(at[0] - w.at[0]) > kSame || std::fabs(at[1] - w.at[1]) > kSame || std::fabs(at[2] - w.at[2]) > kSame)
                continue;
            float off = 0.0f, round = 0.0f;
            From(w, at, off, round);
            if (off > -w.behind && off < 1.0f && round < w.across)
                out[n++] = &w;
        }
        return n;
    }
    Track* Find(int id) {
        for (Track& t : track)
            if (id && t.id == id)
                return &t;
        return nullptr;
    }
};

}  // namespace looserules
