#pragma once
// Guns taken off the floor for real (weapon.txt "floorgrab 0/1/2 [down]"; 2 without a line since 2026-12-22, the owner's word: kDefault).
//
// The owner's words of 2026-12-17: "there's like a little delay, and you don't really see it really being picked up from the floor ... I have to really
// physically grab it from the floor and it touches my hand ... it connects to my hand". So the gun lies where it is till the glove is at it, and the
// squeeze takes it that instant: no magnet's flight, no half second of nothing.
//
//   The reach: the hand's grip within kTouch of the gun (it was 25 cm, and 35 by the magnet). A player in a chair can't put his hand on the floor: a hand
//     let down at the arm's length (kArmOut: it can't go further down by itself) still takes the gun lying right under it (grasp.h's column, as narrow as
//     a cone: kTouch at the hand, kWiden wider each metre down), "down" metres of it (1.2 without the number; 0: by touch alone). A hand that could still
//     go down to it takes nothing before it touches. It comes into the hand at once, never flying up.
//   The hold: the game's own switch to a gun it has just been given takes 0.5 to 0.8 s before its first picture. Till then the mod shows the gun in
//     the hand itself (Carry), eased from where it lay to that hand's hold in kLift:
//       a gun whose draws the mod has kept (gunhost.h: one it had in the hands or lying in the last 20 minutes, the last ten kinds; never the M416 or
//       the SMAW, drawn another way) by those draws;
//       with "floorgrab 2", one never held before by the pickup's own body on the floor, moved with the hand (floorcarry.h): where the taken gun goes into an
//       empty slot, or into that of a gun he let go of, lying on the floor (floorswap.h). Else it's shown when the game first draws it, as before.
//
// Pure and header only: tools/twoholsterstest.cpp runs it.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "togetherpolicy.h"
#include "weaponwords.h"

namespace floorgrab {

constexpr int kDefault = 2;
constexpr float kDownDefault = 1.2f;
inline std::atomic<int> g_level{kDefault};
inline std::atomic<float> g_down{kDownDefault};
inline int Level() { return !togetherpolicy::On(togetherpolicy::Feature::kFloorGuns) ? 0 : g_level.load(std::memory_order_relaxed); }
inline bool On() { return Level() > 0; }

struct Asked {
    int level = kDefault;
    float down = kDownDefault;
};
inline bool ParseWord(const char* line, Asked& a) {
    const char* at = weaponwords::WordAt(line, "floorgrab");
    if (!at)
        return false;
    int n = 1;
    float down = kDownDefault;
    const int got = sscanf_s(at + 9, "%d %f", &n, &down);
    a.level = got >= 1 && n >= 0 ? (n > 2 ? 2 : n) : 1;
    a.down = got == 2 && std::isfinite(down) && down >= 0.0f ? (down < 2.0f ? down : 2.0f) : kDownDefault;
    return true;
}

constexpr float kTouch = 0.09f;   // m from the hand's grip point to the gun's box: the glove's own half length
constexpr float kWiden = 0.12f;   // m the column widens each metre down: 21 cm to the gun's side a metre under the hand
constexpr float kArmOut = 0.55f;  // m from the neck point to the grip: the arm let down nearly all its length (a small player's hangs at 0.59)
constexpr float kLift = 0.03f;    // s: the gun shown from where it lay to the hand's own hold: as the player's own dropped gun (kArrive)
constexpr float kArrive = 0.03f;  // s: the game's own gun, from the shown one's place onto the hold (two frames)
constexpr unsigned long long kMostShownMs = 1500;  // as pickrules::kNetMs: a take whose gun never comes shows nothing longer

struct ReachOf {
    float pick, sphere, down, up, widen;
};
inline ReachOf Reach(float down) { return {kTouch, kTouch, down, 0.0f, kWiden}; }

// The column's hand: down at the arm's length. Off: every hand, as before.
inline bool ArmOut(const float hand[3], const float neck[3]) {
    if (!On())
        return true;
    const float d[3] = {hand[0] - neck[0], hand[1] - neck[1], hand[2] - neck[2]};
    return d[0] * d[0] + d[1] * d[1] + d[2] * d[2] >= kArmOut * kArmOut;
}

// A gun on the floor told by the hand: one light tick as a hand comes to where a squeeze takes it (no sign over it: the owner, 2026-12-22: "I don't want a
// grip to pick up gun icon to always appear"). holds: that hand has the gun, a magazine, a grenade: what it lets go of beside it isn't come to. Again
// only after kTickRest away from every gun, so an edge's tremble is one.
constexpr float kTickAmp = 0.25f, kTickSeconds = 0.02f;  // as a holster's (holster.h)
constexpr unsigned long long kTickRest = 300;            // ms
struct TickState {
    bool in = false;
    unsigned long long last = 0;  // ms: last at one, or holding
};
inline bool Tick(TickState& s, bool near1, bool holds, unsigned long long now) {
    if (!near1 && !holds) {
        if (s.in && now - s.last > kTickRest)
            s.in = false;
        return false;
    }
    const bool tick = On() && !holds && !s.in;
    s.in = true, s.last = now;
    return tick;
}

// The shown gun's frame (rows: rotation | translation), any space: from where it lay (from) to the hand's hold (to), t seconds on: the turn by the
// blend of the axes made square again, the place straight.
inline bool Lift(const float* from, const float* to, float t, float* out) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(from[i]) || !std::isfinite(to[i]))
            return false;
    float k = !(t > 0.0f) ? 0.0f : t >= kLift ? 1.0f : t / kLift;
    if (k >= 1.0f) {
        std::memcpy(out, to, sizeof(float) * 12);
        return true;
    }
    k = k * k * (3.0f - 2.0f * k);
    float m[3][3];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            m[r][c] = from[r * 4 + c] + (to[r * 4 + c] - from[r * 4 + c]) * k;
    // Columns: z kept, x against it, y from both. Turned half round between the two the blend can vanish: then the hold's own.
    const auto len = [&](int c) { return std::sqrt(m[0][c] * m[0][c] + m[1][c] * m[1][c] + m[2][c] * m[2][c]); };
    float z = len(2);
    bool ok = z > 0.05f;
    if (ok) {
        for (int r = 0; r < 3; ++r)
            m[r][2] /= z;
        const float d = m[0][0] * m[0][2] + m[1][0] * m[1][2] + m[2][0] * m[2][2];
        for (int r = 0; r < 3; ++r)
            m[r][0] -= d * m[r][2];
        const float x = len(0);
        ok = x > 0.05f;
        if (ok) {
            for (int r = 0; r < 3; ++r)
                m[r][0] /= x;
            m[0][1] = m[1][2] * m[2][0] - m[2][2] * m[1][0];
            m[1][1] = m[2][2] * m[0][0] - m[0][2] * m[2][0];
            m[2][1] = m[0][2] * m[1][0] - m[1][2] * m[0][0];
        }
    }
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = ok ? m[r][c] : to[r * 4 + c];
        out[r * 4 + 3] = from[r * 4 + 3] + (to[r * 4 + 3] - from[r * 4 + 3]) * k;
    }
    return true;
}

// That hand's place for the gun taken, from its place for the gun it had last (hold): turned alike, the taken gun's grip (takenGrip, on its own frame) where
// the other's (heldGrip) is.
inline bool HoldFor(const float* hold, const float* takenGrip, const float* heldGrip, float* out) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(hold[i]))
            return false;
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(takenGrip[i]) || !std::isfinite(heldGrip[i]))
            return false;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = hold[r * 4 + c];
        out[r * 4 + 3] = hold[r * 4 + 3];
        for (int c = 0; c < 3; ++c)
            out[r * 4 + 3] += hold[r * 4 + c] * (heldGrip[c] - takenGrip[c]);
    }
    return true;
}

// How a take is shown till its gun comes.
enum class Show : uint8_t { kNothing, kKept, kFloor };
// kept: the mod has that gun's draws; level: the word's; bodyKept: its pickup stays as it is till the gun is in the hand (pickups::Put::keep: nothing goes
// into the pickup for it, or a swap's gun after); carryReady: the floor body's hook is in.
inline Show ShowOf(int level, bool kept, bool bodyKept, bool carryReady) {
    if (level <= 0)
        return Show::kNothing;
    if (kept)
        return Show::kKept;
    return level >= 2 && bodyKept && carryReady ? Show::kFloor : Show::kNothing;
}

}  // namespace floorgrab
