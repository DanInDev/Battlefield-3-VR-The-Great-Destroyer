#pragma once
// Each eye its own answer to whether a lamp is seen (weapon.txt "ownglow 1", off without its line till it's filmed).
//
// What was seen (2026-12-22, Comrades' garage and the corridor before the lift; the owner: lights "through a tree or whatever", snipers' glints too): a lamp behind the player's hand
// shines through it in the eye that can't see it, and flickers in the eye that can; the glare a lamp lays over the whole picture is missing in one eye for single pictures.
//
// Why. The game asks the graphics card for each lamp how much of it is seen (0178B990, once a view: a square at the lamp's place drawn against the depth, its samples counted) and reads the
// answers when they are there, a picture or two later (0178BFD0): a ring of four questions a lamp, and one number for the part of it that's seen. With two views, as with two players at one
// screen, both put their questions into the one ring, and whichever answer came last is the number both draw by.
//
// So each eye has two of the four questions for its own (PlaceOf; with a scope's picture made besides, one each and two for that), and each asked is marked with the eye that asked it, in
// the three bytes the game leaves free beside it. As an eye reads, the other's questions still under way are put out of its sight (they look answered) and back again after it; and the number
// is this eye's own last one before it reads, and kept as its own after. The game's own functions do all the rest as ever: nothing is drawn, asked or counted by the mod. (Two for each, not
// whichever is free: else one eye's skips when the card is late, and the lamp comes and goes two pictures apart in the two.) A question of an eye that no longer reads (the scope's put
// away) is dropped after kOld pictures, or it would block its place.
//
// The two functions are the same whole code in both builds of the game (kCode, by their hashes); in any other build nothing is hooked.
//
// Header only and pure but for the memory it's given: src/ownglowrun.cpp has the hooks, tools/ownglowtest.cpp runs both against a game played by the test.

#include <cstdint>
#include <cstring>
#include <iterator>
#include <unordered_map>

#include "gamebuild.h"

namespace ownglow {

inline constexpr bool kOnByDefault = true;

// ---- The game's lamps (the original build's code at 0178B990 and 0178BFD0) ----
struct Code {
    uint32_t ask, askSize;
    uint64_t askHash;
    uint32_t read, readSize;
    uint64_t readHash;
};
inline constexpr Code kCode[] = {
    {0x0178B990, 1599, 0xC96614FE72020A0Bull, 0x0178BFD0, 4193, 0x35E00DBAB0F922B4ull},  // the build the mod was made for
    {0x018368F0, 1599, 0x4D09FA5E773C395Cull, 0x01836F30, 4193, 0x9BF6386AA30B1991ull},  // the 2026-12-10 update
};
inline uint64_t Fnv1a(const uint8_t* bytes, size_t size) {
    uint64_t h = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < size; ++i)
        h = (h ^ bytes[i]) * 0x100000001B3ull;
    return h;
}
inline const Code* CodeOf(gamebuild::Build b) { return b == gamebuild::kOriginal ? &kCode[0] : b == gamebuild::kUpdate1210 ? &kCode[1] : nullptr; }

constexpr size_t kBucketsAt = 0xFE4, kBucketCountAt = 0xFE8;  // the drawer's: its lamps by a number each
constexpr size_t kKeyAt = 0, kNextAt = 0x620;                 // a lamp's: that number, the next in its bucket
constexpr size_t kRingAt = 0x10, kQuestion = 12;              // ... four of: the query, the samples it would count if all were seen, whether it's under way (one byte)
constexpr size_t kUnderWayAt = 8, kWhoAt = 9, kWhenAt = 10;   // ... and the mod's: who asked (1 + the eye), the picture (its low 16 bits)
constexpr size_t kTurnAt = 0x40;                              // ... which of the four is asked next, and read first
constexpr size_t kOutAt = 0x44, kDrawAt = 0x45;               // ... whether it's out of the picture of the view that asked last, whether it's to be drawn there (bytes)
constexpr size_t kPartAt = 0x74;                              // the part of it that's seen, 0 to 1: what both views draw by
constexpr int kRing = 4;
constexpr int kEyes = 3;                                      // the left, the right, the scope's picture
constexpr uint32_t kMostBuckets = 1u << 16, kMostLamps = 4096;

constexpr uint16_t kOld = 8;         // pictures
constexpr uint32_t kScopeGone = 4;   // ... without the scope's asking: its two places are the eyes' again
constexpr uint32_t kForget = 600;    // pictures a lamp not met is remembered for

struct Lamp {
    uint32_t key = 0;
    float part[kEyes] = {};
    uint32_t met = 0;      // the picture it was met in last
    uint8_t hidden = 0;    // questions put out of sight for the reading now
    uint8_t turn[kEyes] = {};  // which of an eye's own two is next
    uint8_t flags[kEyes][2] = {};  // kOutAt and kDrawAt as each eye's asking left them
    bool passed = false;   // the asking now passes it over (its place still under way), those two bytes too: they'd be the other eye's
};
struct Sums {
    uint32_t asked[kEyes] = {}, read[kEyes] = {};  // questions asked, answers read
    uint32_t kept = 0;                              // ... another eye's question kept from being read
    uint32_t apart = 0, both = 0;                   // readings with the two eyes' own numbers half or more apart (seen by one alone), and all with both known
};
struct Book {
    std::unordered_map<uint8_t*, Lamp> lamps;
    uint32_t picture = 0;
    uint32_t scopeAsked = 0;  // the picture (1 more) the scope's view asked in last
    Sums sums;
    bool Three() const { return scopeAsked && picture + 1 - scopeAsked <= kScopeGone; }
};
// The place in the ring of an eye's own question.
inline int PlaceOf(int eye, int turn, bool three) { return three ? (eye < 2 ? eye : 2 + turn) : eye < 2 ? eye + 2 * turn : 2 + turn; }

inline uint8_t* Question(uint8_t* lamp, int i) { return lamp + kRingAt + kQuestion * static_cast<size_t>(i); }
inline uint16_t WhenOf(const uint8_t* q) {
    uint16_t v;
    std::memcpy(&v, q + kWhenAt, 2);
    return v;
}
inline uint32_t& Turn(uint8_t* lamp) { return *reinterpret_cast<uint32_t*>(lamp + kTurnAt); }
inline float& Part(uint8_t* lamp) { return *reinterpret_cast<float*>(lamp + kPartAt); }

// Every lamp of the drawer's, by its buckets. False: more than there can be (not a table as read): stopped.
template <typename F>
inline bool Each(uint8_t* drawer, F&& f) {
    uint8_t** buckets = *reinterpret_cast<uint8_t***>(drawer + kBucketsAt);
    const uint32_t count = *reinterpret_cast<uint32_t*>(drawer + kBucketCountAt);
    if (!buckets || count > kMostBuckets)
        return false;
    uint32_t seen = 0;
    for (uint32_t b = 0; b < count; ++b)
        for (uint8_t* lamp = buckets[b]; lamp; lamp = *reinterpret_cast<uint8_t**>(lamp + kNextAt)) {
            if (++seen > kMostLamps)
                return false;
            f(lamp);
        }
    return true;
}

// The mod's own notes of a lamp; one not known (or another at the same place) begins with the game's number for every eye, and its questions as nobody's.
inline Lamp& NotesOf(Book& book, uint8_t* lamp) {
    uint32_t key;
    std::memcpy(&key, lamp + kKeyAt, 4);
    auto [it, fresh] = book.lamps.try_emplace(lamp);
    Lamp& l = it->second;
    if (fresh || l.key != key || book.picture - l.met > kForget) {
        l = Lamp{};
        l.key = key;
        for (float& p : l.part)
            p = Part(lamp);
        for (auto& f : l.flags)
            f[0] = lamp[kOutAt], f[1] = lamp[kDrawAt];
        for (int i = 0; i < kRing; ++i)
            Question(lamp, i)[kWhoAt] = 0;
    }
    l.met = book.picture;
    return l;
}

// Round the game's asking for one eye.
inline bool BeforeAsking(Book& book, uint8_t* drawer, int eye) {
    if (eye == 2)
        book.scopeAsked = book.picture + 1;
    const bool three = book.Three();
    return Each(drawer, [&](uint8_t* lamp) {
        Lamp& l = NotesOf(book, lamp);
        for (int i = 0; i < kRing; ++i)
            if (uint8_t* q = Question(lamp, i); !q[kUnderWayAt])
                q[kWhoAt] = 0;
        // (Its place still taken by one of another's, from before the scope came or went: its other one.)
        const uint8_t* q = Question(lamp, PlaceOf(eye, l.turn[eye], three));
        if (q[kUnderWayAt] && q[kWhoAt] != 1 + eye)
            l.turn[eye] ^= 1;
        Turn(lamp) = static_cast<uint32_t>(PlaceOf(eye, l.turn[eye], three));
        l.passed = Question(lamp, PlaceOf(eye, l.turn[eye], three))[kUnderWayAt] != 0;
    });
}
inline bool AfterAsking(Book& book, uint8_t* drawer, int eye) {
    return Each(drawer, [&](uint8_t* lamp) {
        Lamp& l = NotesOf(book, lamp);
        if (l.passed)
            lamp[kOutAt] = l.flags[eye][0], lamp[kDrawAt] = l.flags[eye][1];
        else
            l.flags[eye][0] = lamp[kOutAt], l.flags[eye][1] = lamp[kDrawAt];
        for (int i = 0; i < kRing; ++i)
            if (uint8_t* q = Question(lamp, i); q[kUnderWayAt] && !q[kWhoAt]) {
                l.turn[eye] ^= 1;
                q[kWhoAt] = static_cast<uint8_t>(1 + eye);
                const uint16_t when = static_cast<uint16_t>(book.picture);
                std::memcpy(q + kWhenAt, &when, 2);
                ++book.sums.asked[eye];
            }
    });
}

// Round the game's reading and drawing for one eye.
inline bool BeforeReading(Book& book, uint8_t* drawer, int eye) {
    return Each(drawer, [&](uint8_t* lamp) {
        Lamp& l = NotesOf(book, lamp);
        l.hidden = 0;
        for (int i = 0; i < kRing; ++i) {
            uint8_t* q = Question(lamp, i);
            if (!q[kUnderWayAt] || !q[kWhoAt] || q[kWhoAt] == 1 + eye)
                continue;
            q[kUnderWayAt] = 0;
            if (static_cast<uint16_t>(static_cast<uint16_t>(book.picture) - WhenOf(q)) <= kOld)
                l.hidden |= static_cast<uint8_t>(1u << i), ++book.sums.kept;
            else
                q[kWhoAt] = 0;  // (dropped unread: free again)
        }
        Turn(lamp) = static_cast<uint32_t>(PlaceOf(eye, l.turn[eye], book.Three()));  // (its older one first: the last answer read is the newest)
        Part(lamp) = l.part[eye];
    });
}
inline bool AfterReading(Book& book, uint8_t* drawer, int eye) {
    return Each(drawer, [&](uint8_t* lamp) {
        Lamp& l = NotesOf(book, lamp);
        for (int i = 0; i < kRing; ++i) {
            uint8_t* q = Question(lamp, i);
            if (l.hidden & (1u << i))
                q[kUnderWayAt] = 1;
            else if (!q[kUnderWayAt] && q[kWhoAt])
                q[kWhoAt] = 0, ++book.sums.read[eye];
        }
        l.hidden = 0;
        l.part[eye] = Part(lamp);
        if (eye < 2) {
            const float off = l.part[0] - l.part[1];
            ++book.sums.both, book.sums.apart += off >= 0.5f || off <= -0.5f;
        }
    });
}

// The lamps no longer met, dropped (called once in a while).
inline void Tidy(Book& book) {
    for (auto it = book.lamps.begin(); it != book.lamps.end();)
        it = book.picture - it->second.met > kForget ? book.lamps.erase(it) : std::next(it);
}

// weapon.txt's text, "ownglow"'s line taken out of it (null: no file).
void ReadWord(char* text);
// Once a frame on the render thread (xr_runtime.cpp): the two hooks put in, once, when the game's build is known and the word is on.
void OnFrame();

}  // namespace ownglow
