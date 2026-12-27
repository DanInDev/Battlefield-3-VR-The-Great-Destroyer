#pragma once

// The tank's own zoom in the headset (weapon.txt "tankzoom", on by default). Pure: no game calls, no reads (tools/tankzoomtest.cpp).
//
// The game's: the driver's camera (the blueprint M1Abrams_SP007, camera b140d889) has an alternate view, 20 degrees for the 50 of its sight, on the game's
// zoom action (EIAZoom, the right mouse button), changed once a press (ToggleViewChange), a blink of black between; the turret answers the stick a third as
// much while it's in, and the sight's glass hangs 2.65 times as far off, so its signs stay the size they were. Nothing of it reached the headset: the mod
// draws the eyes at an angle of its own.
//
// Here the left trigger held is the zoom, the presses the mod's (KeyStep), and the eyes' picture is magnified as the game's own is (MagnifyOf):
//   - drawn that much narrower and shown over the whole view (Narrowed), both eyes;
//   - about the gun, never about the head: what's under the cross stays where it is and the world grows round it. The head's turn away from the gun is drawn a
//     share as large (TurnToward), so in the magnified picture it comes out as large as the head's own: the picture stands still round him and he looks about
//     in it, as he does in the plain one. Turned by all of the head the world would swing past 2.65 times as fast as he turns;
//   - the eyes that much nearer each other and the head's move that much smaller: near things keep the depth they have.

#include <cmath>

namespace tankzoom {

constexpr bool kOnByDefault = true;
constexpr float kPlainFov = 50.0f * 3.14159265f / 180.0f;   // the sight's own, top to bottom
constexpr float kZoomedUnder = 40.0f * 3.14159265f / 180.0f;  // less than this is the zoomed view (20)
constexpr float kLeastFov = 0.17f, kMostFov = 2.8f;         // radians: anything else isn't a camera's
constexpr float kMostTimes = 4.0f;

inline bool Sound(float fov) { return std::isfinite(fov) && fov > kLeastFov && fov < kMostFov; }

// How many times the game's picture is magnified, by its camera's angle as this build has it. left: the angle the mod itself left in that camera the build
// before (it comes back now and then): then the game camera's source says, and when that can't be read either, it's as it was.
inline float MagnifyOf(float fov, float left, float source, float was) {
    if (!Sound(fov) || std::fabs(fov - left) < 1e-4f)
        fov = source;
    if (!Sound(fov))
        return was;
    if (!(fov < kZoomedUnder))
        return 1.0f;
    const float times = std::tan(0.5f * kPlainFov) / std::tan(0.5f * fov);
    return times < 1.0f ? 1.0f : times > kMostTimes ? kMostTimes : times;
}

// An angle drawn that many times larger over the same view.
inline float Narrowed(float fov, float times) {
    return times > 1.0f && std::isfinite(fov) && fov > 0.0f && fov < 3.1f ? 2.0f * std::atan(std::tan(0.5f * fov) / times) : fov;
}

// A camera's rows (right, up, back; 4 floats a row, or any step) turned so that its way off aim (a unit direction, where the gun points) is 1 / times what it
// was, along the shortest way: its roll goes with it. False: left as they are (not zoomed, or nothing to turn).
inline bool TurnToward(const float* aim, float times, float* rows, int step = 4) {
    if (!(times > 1.0f) || !std::isfinite(times))
        return false;
    const float d[3] = {-rows[2 * step], -rows[2 * step + 1], -rows[2 * step + 2]};
    float axis[3] = {d[1] * aim[2] - d[2] * aim[1], d[2] * aim[0] - d[0] * aim[2], d[0] * aim[1] - d[1] * aim[0]};
    const float s = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]), c = d[0] * aim[0] + d[1] * aim[1] + d[2] * aim[2];
    if (!(s > 1e-6f) || !std::isfinite(c))
        return false;  // (on it already, or straight away from it)
    for (float& v : axis)
        v /= s;
    const float by = std::atan2(s, c) * (1.0f - 1.0f / times), sn = std::sin(by), cs = std::cos(by);
    for (int r = 0; r < 3; ++r) {
        float* v = rows + r * step;
        const float dot = v[0] * axis[0] + v[1] * axis[1] + v[2] * axis[2];
        const float cross[3] = {axis[1] * v[2] - axis[2] * v[1], axis[2] * v[0] - axis[0] * v[2], axis[0] * v[1] - axis[1] * v[0]};
        float out[3];
        for (int i = 0; i < 3; ++i)
            out[i] = v[i] * cs + cross[i] * sn + axis[i] * dot * (1.0f - cs);
        for (int i = 0; i < 3; ++i)
            v[i] = out[i];
    }
    return true;
}

// Whether the zoom's key is the mod's: the word on, in the driver's seat; the word switched off with the view in, till it's out again (was: it was the mod's
// the step before; in: the game's view; since: seconds since the last press), or there'd be no control to leave it by.
inline bool Works(bool word, bool driver, bool was, bool in, double since) { return driver && (word || (was && (in || since < 0.5))); }

// ---- The key ----
// The game changes its view once a press, so the key is pressed whenever the view isn't what's wanted, and not again till the view has changed or kNoAnswer is
// over; kTries unanswered, it rests a while (a scripted moment lets no key through). Should the view ever go back by itself as the key comes up (a game
// where the zoom is held), the key is held instead from then on.
constexpr double kPress = 0.1, kNoAnswer = 0.5, kRest = 2.0;  // seconds
constexpr int kTries = 3;
enum class Said : int { kNothing = 0, kIn, kOut, kNoAnswerYet, kHolds };
struct Key {
    bool want = false, was = false, known = false, down = false, holds = false;
    double at = -1000.0, changed = -1000.0;  // the last press; the view's last change
    double asked = -1000.0;                  // the trigger's last change
    int tries = 0;
    double restTill = -1000.0;
    Said said = Said::kNothing;
};
// want: the player's trigger; known, in: the game's view as last built. True: the key is down.
inline bool KeyStep(Key& k, bool want, bool known, bool in, double now) {
    k.said = Said::kNothing;
    if (want != k.want) {
        k.want = want;
        k.asked = now;
        k.tries = 0;
        k.restTill = -1000.0;
    }
    if (known && (!k.known || in != k.was)) {
        if (k.known) {
            k.said = in ? Said::kIn : Said::kOut;
            if (!in && want && !k.holds && now - k.at >= kPress && now - k.at < kPress + 0.25 && k.changed > k.at) {
                k.holds = true;
                k.said = Said::kHolds;
            }
            k.changed = now;
        }
        k.known = true;
        k.was = in;
    }
    if (k.holds && !want && known && in && now - k.asked > kNoAnswer)
        k.holds = false;  // (let go and still in: a press a change after all)
    if (k.holds)
        return k.down = want;
    if (now - k.at < kPress)
        return k.down = true;
    k.down = false;
    if (!known || in == want) {
        k.tries = in == want && known ? 0 : k.tries;
        return false;
    }
    if (now < k.restTill || (k.changed <= k.at && now - k.at < kNoAnswer))
        return false;
    if (k.tries >= kTries) {
        k.tries = 0;
        k.restTill = now + kRest;
        k.said = Said::kNoAnswerYet;
        return false;
    }
    ++k.tries;
    k.at = now;
    return k.down = true;
}

}  // namespace tankzoom
