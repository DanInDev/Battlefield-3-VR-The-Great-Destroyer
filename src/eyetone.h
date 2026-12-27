#pragma once
// Both eyes' tone map alike: the exposure and the film grain (docs/research/eye-effects.md). The game works both out for each of its two views by itself:
// each view's eye adapts to its own picture (the logs since 2026-11-25: one half-minute in ten the eyes more than 1 % apart, one in thirty more than 5 %,
// for twenty minutes 17 to 20 %), and where the grain's place is drawn by lot (Thunder Run's sight, the jet's pod) each view gets a place and a mirroring of
// its own, which two eyes see as a shimmer in no plane. Both are numbers of the tone map's constants, which the mod draws from a copy of its own (postpin.h).
// Pure, header only: src/eyetonerun.cpp and tools/eyetonetest.cpp.
//
// weapon.txt, each where it starts its line, the last of its kind counting; a line taken away is the built-in again at the next read:
//   eyefx 0/1         both of these at once (alone: 1); the sky's rays go by their own word ("skyrays", skyrays.cpp)
//   eyeexposure 0/1   both eyes as bright as each other: the middle of what the two adapted to, no eye moved by more than kMostMoved
//   eyegrain 0/1      the right eye's grain laid and mirrored as the left eye's of the same frame
// One with a line of its own goes by it, whatever "eyefx" says.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace eyetone {

// With no line in weapon.txt, or no weapon.txt: both on since 2026-12-23 (the films of 2026-12-22, 02:55 and 14:48, passed).
inline constexpr bool kOnByDefault = true;

struct Words {
    bool exposure = kOnByDefault, grain = kOnByDefault;
};

inline constexpr const char* kWords[] = {"eyefx", "eyeexposure", "eyegrain"};

// Which of them this line is (its end a newline, a CR or the text's), -1 none; rest: what follows the word.
inline int WordOf(const char* line, const char** rest) {
    if (!line)
        return -1;
    while (*line == ' ' || *line == '\t')
        ++line;
    for (int i = 0; i < 3; ++i) {
        const size_t n = std::strlen(kWords[i]);
        if (std::strncmp(line, kWords[i], n) == 0 && (line[n] == 0 || line[n] == ' ' || line[n] == '\t' || line[n] == '\r' || line[n] == '\n')) {
            if (rest)
                *rest = line + n;
            return i;
        }
    }
    return -1;
}

inline Words Read(const char* text) {
    int said[3] = {-1, -1, -1};
    for (const char* line = text; line && *line;) {
        const char* rest = nullptr;
        const int which = WordOf(line, &rest);
        if (which >= 0) {
            while (*rest == ' ' || *rest == '\t')
                ++rest;  // (never past the line's end: a number is never read from the next)
            int on = 1;
            if ((*rest >= '0' && *rest <= '9') || *rest == '-')
                sscanf_s(rest, "%d", &on);
            said[which] = on != 0;
        }
        const char* end = std::strchr(line, '\n');
        line = end ? end + 1 : nullptr;
    }
    Words w;
    if (said[0] >= 0)
        w.exposure = w.grain = said[0] != 0;
    if (said[1] >= 0)
        w.exposure = said[1] != 0;
    if (said[2] >= 0)
        w.grain = said[2] != 0;
    return w;
}

// What of the tone map's constants this is about, in bytes (every one of the game's tone maps has them there; fxc's listing of the 24).
inline constexpr unsigned kScaleAt = 160, kGrainAt = 288, kBytes = kGrainAt + 16;

struct Tone {
    float scale[4] = {}, grain[4] = {};  // colorScale (the exposure); filmGrainTextureScaleAndOffset
};

// The left eye's jump from one frame to the next that's a cut (another place, another light): the right eye's of the frame before says nothing about it.
inline constexpr float kCut = 1.5f;

// The most an eye's exposure is moved from the game's own, up or down: a quarter, so eyes up to 1.56 times apart are made alike. Of 10276 logged
// half-minutes 160 ended further apart: 155 of one film with the Javelin's CLU up (1.47 against 5.0, where the middle would show the one eye's world 1.8 times
// too bright and the other's 1.8 times too dark), 5 elsewhere. Past it each eye keeps a quarter's move and nothing jumps.
inline constexpr float kMostMoved = 1.25f;
inline float Held(float to, float raw) { return std::fmin(std::fmax(to, raw / kMostMoved), raw * kMostMoved); }

inline bool Good(float f) { return std::isfinite(f) && f > 0.0f; }

// What was drawn so far. One frame is the left eye's tone map, then the right's.
struct Eyes {
    Tone raw[2];                 // each eye's last, as the game had it
    float given[4] = {};         // the exposure the left eye was drawn with
    bool given4[4] = {};         // ... those of its numbers that are good ones
    bool left = false;           // the left's of this frame there, the right's not yet
    bool pair = false;           // the last frame had both
    bool haveLeft = false;
    float drawn[2] = {};         // each eye's first number as it was last drawn with (0: not drawn yet)
};

enum Changed { kNothing = 0, kExposure = 1, kGrain = 2 };

// The next tone map drawn, eye 0 or 1, its numbers as the game has them in t: made what they're to be drawn with. Which were changed (Changed's bits).
// The left is drawn first, before the right's of this frame is known: it's moved to the middle by how far apart the two were the frame before (14 ms old: an
// eye adapts over seconds); the right is given to the bit what the left was (neither moved further than kMostMoved). Equal eyes, both adapting too, or a number
// that isn't above zero, stay as they are to the bit.
inline int Next(Eyes& e, int eye, const Words& w, Tone& t) {
    if (eye != 0 && eye != 1)
        return kNothing;
    const Tone raw = t;
    int changed = kNothing;
    if (eye == 0) {
        bool both = e.pair && e.haveLeft;
        for (int i = 0; i < 3 && both; ++i)
            if (Good(raw.scale[i]) && Good(e.raw[0].scale[i]))
                both = raw.scale[i] < e.raw[0].scale[i] * kCut && e.raw[0].scale[i] < raw.scale[i] * kCut;
        for (int i = 0; i < 4; ++i) {
            const float l = raw.scale[i], lWas = e.raw[0].scale[i], rWas = e.raw[1].scale[i];
            e.given4[i] = Good(l);
            e.given[i] = l;
            if (both && Good(l) && Good(lWas) && Good(rWas) && lWas != rWas)
                e.given[i] = Held(l * std::sqrt(rWas / lWas), l);  // (the middle of two brightnesses as an eye sees them)
            if (w.exposure && e.given[i] != l)
                t.scale[i] = e.given[i], changed |= kExposure;
        }
        e.left = e.haveLeft = true;
        e.pair = false;
    } else {
        if (e.left) {
            for (int i = 0; i < 4; ++i)
                if (w.exposure && e.given4[i] && Good(raw.scale[i]) && raw.scale[i] != e.given[i])
                    t.scale[i] = Held(e.given[i], raw.scale[i]), changed |= kExposure;
            if (w.grain && std::memcmp(raw.grain, e.raw[0].grain, sizeof(raw.grain)) != 0) {
                std::memcpy(t.grain, e.raw[0].grain, sizeof(t.grain));
                changed |= kGrain;
            }
        }
        e.pair = e.left;
        e.left = false;
    }
    e.raw[eye] = raw;
    e.drawn[eye] = t.scale[0];
    return changed;
}

// How far apart two eyes' exposures are: 0.2 for a fifth (the most of the three colours).
inline float Apart(const Tone& a, const Tone& b) {
    float most = 0.0f;
    for (int i = 0; i < 3; ++i)
        if (Good(a.scale[i]) && Good(b.scale[i]))
            most = std::fmax(most, std::fmax(a.scale[i] / b.scale[i], b.scale[i] / a.scale[i]) - 1.0f);
    return most;
}

// The game's tone maps that read the grain at all (fxc's listing of its 24: twelve have the grain's texture), by their checksums.
inline bool ReadsGrain(uint64_t ps) {
    constexpr uint64_t with[] = {0x4a68a7d8c656f62full, 0x4bde44cebb47744full, 0x4c8a6e7a3f3cf5cfull, 0x50bbbb8d7dae7395ull,
                                 0x5529d7a113e84521ull, 0x63ccb61c2b49de48ull, 0x793c41549bf65acaull, 0x9707a48fa7242414ull,
                                 0xa7863ecf9fc01d34ull, 0xad6a9b37e7ec90edull, 0xdfba3d10934ec088ull, 0xe82f10ef9242e282ull};
    for (const uint64_t w : with)
        if (w == ps)
            return true;
    return false;
}

}  // namespace eyetone
