#pragma once
// A knife that waits for its cue isn't seen (weapon.txt "sceneknife 1", on without a line; 0: as the game draws it). docs/research/scene-hands.md 6.
//
// Fear No Evil's end: the killer's knife is keyed at the prisoner's right hip from the scene's first picture on and hangs there in the air, 20 to 38 cm beside him, till the man's
// hand comes for it some 62 seconds later and draws it. The flat game's narrow picture never shows the place; a head turned to the right does (2026-12-23, two runs). So it's
// left out, its shadow with it, till the hand is at it, and drawn from there on, to the scene's end.
//
// When that is: by the scene's own time (kTaken). Until 2026-12-23 it was by the knife's own way alone, and the run of 15:23 to 15:37 that day showed both of that rule's faults: the hand is at it 62 s after
// the scene's first picture and closed round it at 63, but holds it where it hangs till 81.5 s, so for 18 s his fist held nothing; and after a halt of a second the scene had it 13 and 29 cm off for a few
// pictures, taken for the hand, so it hung there again. The scene goes by the clock through a halt (the hand was at it 63.17 and 63.16 s on in two runs, one of them with a halt of 1.1 s before).
//
// It's known by its own mesh alone, animations/characters/sp/sp_tankb/killingmiller/knife_weapon_mesh: the index count and start of its two draws AND the sizes of its two
// buffers. (The player's own knife has the very same 4380 indices: weapons/knife's meshes, in buffers of other sizes.) No other of the game's 4125 meshes has these four.
//
// Pure: scenekniferun.h runs it, tools/sceneknifetest.cpp tests it.

#include <cmath>
#include <cstdint>

namespace sceneknife {

constexpr bool kOnByDefault = true;
constexpr uint32_t kIndexBytes = 17520, kVertexBytes = 82576;
constexpr bool MayBe(uint32_t count, uint32_t start) { return count == 4380 && (start == 0 || start == 4380); }  // (its colour, its depth: what's asked first, for nothing)
constexpr bool Is(uint32_t count, uint32_t start, uint32_t indexBytes, uint32_t vertexBytes) {
    return MayBe(count, start) && indexBytes == kIndexBytes && vertexBytes == kVertexBytes;
}
constexpr float kMiddle[3] = {0.0f, -0.030f, 0.373f};  // the mesh's own middle (metres, its rest pose)
// Seconds from the scene's first picture: his open hand comes to it from its right and has the ring of its handle between the fingers at 62.05 s, in the hollow of the palm at 62.2, in the closed fist at 62.4
// (film_k103 of 2026-12-23, f1126 to f1134; the scene of 15:35 beside it: every moment of both within 0.05 s, sixteen halts for full pictures in the one). It was 60.3, by the older film, in which the knife
// wasn't drawn and nobody saw how far his hand still was from it: 10 cm, and it hung there beside it for 1.7 s.
constexpr double kTaken = 62.15;
// A scene whose beginning wasn't seen: by the knife's own way, as before.
constexpr float kMoved = 0.03f;   // so far from where it first was, or ...
constexpr float kTurned = 0.105f; // ... turned by so much (radians, 6 degrees): the hand has it
constexpr int kSure = 36;         // pictures in a row (never the few after a halt)
// Where it waits is where it has come to rest: in the scene's first picture it isn't there yet (2026-12-23 in the game: 11 cm off, taken for the waiting place, so it was drawn from the
// third picture on and hung there all the same).
constexpr float kStill = 0.004f;  // metres from one picture to the next ...
constexpr int kSettle = 30;       // ... for so many in a row: it rests
constexpr int kRestless = 216;    // seen in so many and never at rest: a hand has it already (a scene come into late): drawn
constexpr int kOver = 72;         // pictures without the scene's camera: the scene is over
constexpr double kGone = 0.9;     // ... or so many seconds of them (a load draws few)
constexpr int kUnread = 36;       // pictures in a row with it drawn and its place not to be read: seen from then on, whatever it does (nothing's left out that isn't known to hang)

struct State {
    bool begun = false;  // the scene's first picture has been
    double time = 0.0, gone = 0.0;  // seconds since then; ... without the scene's camera
    bool known = false, waits = true;
    float at[3] = {}, along[3] = {};
    float last[3] = {};  // where the last picture had it, till it's known where it waits; so many of them it hasn't moved
    int still = 0;
    float most = 0.0f;  // metres it has been from its waiting place
    int moved = 0, without = 0, pictures = 0, unread = 0;
};
// Whether its draws are left out of the picture to come: from the scene's first on, before it's known where it waits.
inline bool Waits(const State& s) { return s.waits; }

// Between two pictures. drawn: the last one had it (out of its sight: not); rows: its bone's three rows there (null: not to be read); scene: that picture was a scripted camera's;
// seconds: since the call before, none while the game is paused. True: from now on it's drawn, and it's this scene's: its time has come (or it was moved, or never came to rest).
inline bool Step(State& s, bool drawn, const float* rows, bool scene, double seconds) {
    s.time += s.begun ? seconds : 0.0;
    if (!scene) {
        s.gone += seconds;
        if (++s.without >= kOver || s.gone >= kGone)
            s = State{};
        return false;
    }
    s.begun = true;
    s.without = 0, s.gone = 0.0;
    if (s.waits && s.time >= kTaken) {
        s.waits = false;
        return s.pictures > 0;
    }
    if (!drawn)
        return false;
    if (!rows) {
        if (++s.unread >= kUnread)
            s.waits = false;
        return false;
    }
    float at[3], along[3];
    for (int r = 0; r < 3; ++r) {
        const float* m = rows + r * 4;
        at[r] = m[0] * kMiddle[0] + m[1] * kMiddle[1] + m[2] * kMiddle[2] + m[3];
        along[r] = m[1];  // (the blade's own way: its longest side is its y)
    }
    if (!std::isfinite(at[0] + at[1] + at[2] + along[0] + along[1] + along[2])) {
        if (++s.unread >= kUnread)
            s.waits = false;
        return false;
    }
    s.unread = 0;
    ++s.pictures;
    if (!s.waits)
        return false;
    // (The space things are placed in has its origin on whole metres and may go on by one: that's no way of the knife's.)
    const auto Off = [&at](const float* from) {
        float sum = 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float d = at[i] - from[i], off = d - std::round(d);
            sum += off * off;
        }
        return std::sqrt(sum);
    };
    if (!s.known) {
        s.still = s.pictures > 1 && Off(s.last) < kStill ? s.still + 1 : 0;
        for (int i = 0; i < 3; ++i)
            s.last[i] = at[i];
        if (s.still >= kSettle) {
            s.known = true;
            for (int i = 0; i < 3; ++i)
                s.at[i] = at[i], s.along[i] = along[i];
        } else if (s.pictures >= kRestless) {
            s.waits = false;
            return true;
        }
        return false;
    }
    float dot = 0.0f, a = 0.0f, b = 0.0f;
    for (int i = 0; i < 3; ++i)
        dot += along[i] * s.along[i], a += along[i] * along[i], b += s.along[i] * s.along[i];
    const float way = Off(s.at);
    const float turned = a > 0.0f && b > 0.0f ? std::acos(std::fmin(1.0f, std::fmax(-1.0f, dot / std::sqrt(a * b)))) : 0.0f;
    s.most = std::fmax(s.most, way);
    s.moved = way > kMoved || turned > kTurned ? s.moved + 1 : 0;
    if (s.moved < kSure)
        return false;
    s.waits = false;
    return true;
}

}  // namespace sceneknife
