#pragma once
// Going Hunting's targeting pod on a screen in the room (weapon.txt "podscreen 1", the default; the design: stage 1 of the pod's chapter in the main
// checkout's build\handover\jet_1218\designs_tank_pod.md). The bombing run moves the player to the jet's entry 2 (jetseat.h Kind::kPod), whose camera
// hangs under the nose: 24 degrees across its height, 5 zoomed, turned by the right stick with the jet's own turns under it. As the whole view it would
// swing the world round a head that has not moved, magnified 2 to 20 times. So while he sits there the game draws ONE view with its own camera, and the
// headset has that picture on a flat screen that stands still in the room: 1.0 m wide, 1.1 m away, 10 degrees below eye level, facing the eyes, about 49
// by 26 degrees, the flat game's picture on a desk's monitor. The zoom, the infrared, the crosshair and the level's hints are the game's own on it.
//
// The rules alone, without a call of the game's or of the headset's: tools/podscreentest.cpp runs them; src/podrun.cpp keeps their state in the game,
// src/xr_runtime.cpp hands the picture over.
//
// The switch of the game's view count (two eyes, one view, two eyes) isn't at once: the frame under way when it is asked for was still built the old way.
// Neither the last frame of the old kind nor the first of the new one may reach the headset as the other, so for those few frames it keeps the last picture
// it had (the eyes with their own pose, or the screen: HoldEyes, HoldScreen), and the switch shows only once the frames are surely of the new kind. The
// level moves the player in its own black, so nothing of it is seen. Every wait has an end (kGiveUp): a game that doesn't take the switch gets its eyes
// back for that sitting, and never a black or frozen headset.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "filmwatch.h"

namespace podscreen {

// ---- weapon.txt "podscreen <0|1> [distance] [width] [tilt]" ----
constexpr float kDistance = 1.1f;  // metres from the eyes to the screen's middle
constexpr float kWidth = 1.0f;     // metres across
constexpr float kTilt = 10.0f;     // degrees its middle lies below eye level
constexpr float kLeastTilt = -30.0f, kMostTilt = 45.0f;

struct Words {
    int screen = 1;         // "podscreen": 0 the pod's picture as before it, 1 on the screen (2, the cockpit's display, isn't built: as 1)
    float distance = kDistance, width = kWidth, tilt = kTilt;
    int scale = 1;          // "podscale": 2 the pod's one view drawn at half the window's sides (podhalf.h), 1 at the whole of them
    bool ownStick = true;   // "podstick": 1 the pod's own map of the right stick (Stick, below), 0 the back seat's (jetseat::LookStick)
    bool zoomHold = false;  // "podzoom hold": zoomed only while the left trigger is held; "podzoom toggle", the default: a pull in, the next one out
};

inline float Kept(float v, float least, float most, float otherwise) { return std::isfinite(v) ? std::clamp(v, least, most) : otherwise; }

// The numbers after "podscreen" (n of them given): a number left out, or 0 for the distance or the width, its default.
inline void SetScreen(Words& w, int n, float on, float distance, float width, float tilt) {
    w.screen = n >= 1 && std::isfinite(on) ? (on >= 2.0f ? 2 : on >= 1.0f ? 1 : 0) : 1;
    w.distance = n >= 2 && distance > 0.0f ? Kept(distance, filmwatch::kLeast, filmwatch::kMostDistance, kDistance) : kDistance;
    w.width = n >= 3 && std::isfinite(width) && width > 0.0f ? Kept(width, filmwatch::kLeast, filmwatch::kMostWidth, kWidth) : kWidth;
    w.tilt = n >= 4 ? Kept(tilt, kLeastTilt, kMostTilt, kTilt) : kTilt;
}

// ---- The screen's place ----
struct Pose {
    float orientation[4] = {0.0f, 0.0f, 0.0f, 1.0f};  // x, y, z, w
    float position[3] = {};
};

// Straight ahead in the room (its -z: where a recenter faced, and where the jet's nose is for the back seat's eyes), `tilt` degrees below the eyes and
// `distance` from them, its face towards them. eyes: the middle between them as the screen is placed (at the room's own place after a recenter: 0 0 0).
inline Pose ScreenPose(const float* eyes, float distance, float tilt) {
    const float t = tilt * 0.01745329252f;
    Pose p;
    p.orientation[0] = -std::sin(t * 0.5f);
    p.orientation[3] = std::cos(t * 0.5f);
    p.position[0] = eyes[0];
    p.position[1] = eyes[1] - distance * std::sin(t);
    p.position[2] = eyes[2] - distance * std::cos(t);
    return p;
}

// The screen's height for a picture of these pixels, all of it shown (0: no picture).
inline float HeightOf(float width, int pixelsWide, int pixelsHigh) {
    return pixelsWide > 0 && pixelsHigh > 0 ? width * static_cast<float>(pixelsHigh) / static_cast<float>(pixelsWide) : 0.0f;
}

inline float Degrees(float size, float distance) { return filmwatch::WidthDegrees(distance, size); }

// ---- When it is on, and what the headset gets meanwhile ----
constexpr double kApart = 0.3;    // seconds: the view count is never asked to change back sooner than this
constexpr int kSettleFrames = 3;  // frames in a row built the new way before they are shown (the game draws a frame within one of building it)
constexpr double kGiveUp = 0.5;   // seconds: a switch not answered by then is no longer waited for
constexpr int kNotTakenBuilds = 10;  // builds of two views since one was asked for, at kGiveUp: the game doesn't take it (fewer: it hardly builds, a load)
constexpr int kWrongFrames = 30;  // builds in a row of two views while one is asked for, the screen up: the game has gone back by itself
constexpr int kBadHandovers = 10;  // pictures in a row the headset's runtime wouldn't take

enum class Show { kEyes, kHoldEyes, kScreen, kHoldScreen };
enum class Event { kNone, kAskedOne, kScreenUp, kAskedTwo, kEyesBack, kRefused, kDropped };
// Why it ends or is refused.
enum class Why { kNone, kLeftSeat, kNoSoldier, kSwitchedOff, kNoSession, kNotTaken, kWentBack, kNotHanded };
inline const char* WhyName(Why w) {
    switch (w) {
        case Why::kLeftSeat: return "the player left the pod seat";
        case Why::kNoSoldier: return "the player's soldier is gone (a death, a load, the level's end)";
        case Why::kSwitchedOff: return "switched off (weapon.txt podscreen 0)";
        case Why::kNoSession: return "no VR session running";
        case Why::kNotTaken: return "the game kept drawing two views";
        case Why::kWentBack: return "the game went back to two views by itself";
        case Why::kNotHanded: return "the VR runtime took none of its pictures";
        default: return "nothing";
    }
}

struct In {
    bool wordOn = true;     // weapon.txt "podscreen" 1 or 2
    bool podSeat = false;   // the jet's pod seat (mountseat::Jet: none with "jetseat 0")
    bool perEye = false;    // the per-eye stereo view (never F8's theater, never the menus before a level)
    bool session = false;   // a VR session running, the screen's own swapchain there
    bool soldier = false;   // in a level, the player there
    int builtViews = 0;     // how many views the game's last build had
    uint32_t builds = 0;    // counts its builds
    int eyePictures = 0;    // the frame just finished: the eyes' pictures on the window (overlay.h: means something only with two views built)
    int badHandovers = 0;   // pictures in a row the runtime didn't take
    double now = 0.0;       // seconds
};
struct State {
    bool one = false;        // one view asked of the game
    bool screen = false;     // what the headset has: the screen, else the eyes
    bool settling = false;   // ... kept till the frames are the other kind
    bool refused = false;    // not again till this seat is left
    int good = 0, wrong = 0;
    uint32_t askedBuilds = 0, lastBuilds = 0;
    double switchedAt = -1000.0;
    double upAt = 0.0;       // the screen up since
    Why why = Why::kNone;    // why the last end or refusal
};
struct Out {
    bool one = false;
    Show show = Show::kEyes;
    Event event = Event::kNone;
    Why end = Why::kNone;  // what keeps the screen off now (kNone: nothing, or a refusal)
};

inline Show ShowOf(const State& s) {
    if (s.settling)
        return s.screen ? Show::kHoldScreen : Show::kHoldEyes;
    return s.screen ? Show::kScreen : Show::kEyes;
}

// One frame, at Present, before the view count is set for the frames to come. The frame that has just finished is the one the answer's `show` is for.
inline Out Step(State& s, const In& in) {
    Out out;
    const auto answer = [&](Event e) {
        out.one = s.one;
        out.show = ShowOf(s);
        out.event = e;
        return out;
    };
    if (!in.podSeat)
        s.refused = false;
    // Not the per-eye view (F8, the menus' flat picture): none of this is ours, at once.
    if (!in.perEye) {
        const bool was = s.one || s.settling || s.screen;
        const bool refused = s.refused;
        s = State{};
        s.refused = refused;
        return answer(was ? Event::kDropped : Event::kNone);
    }
    Why end = Why::kNone;
    if (!in.wordOn)
        end = Why::kSwitchedOff;
    else if (!in.session)
        end = Why::kNoSession;
    else if (!in.soldier)
        end = Why::kNoSoldier;
    else if (!in.podSeat)
        end = Why::kLeftSeat;
    out.end = end;
    const auto ask = [&](bool one) {
        s.one = one;
        s.settling = true;
        s.good = s.wrong = 0;
        s.askedBuilds = in.builds;
        s.switchedAt = in.now;
    };
    const bool wanted = end == Why::kNone && !s.refused;
    if (wanted != s.one && in.now - s.switchedAt >= kApart) {
        if (!wanted && !s.refused)
            s.why = end;
        ask(wanted);
        return answer(wanted ? Event::kAskedOne : Event::kAskedTwo);
    }
    const bool built = in.builds != s.askedBuilds;  // (any build since the switch was asked for)
    const bool fresh = in.builds != s.lastBuilds;   // (a build since the last frame: a load's black has none, and its old count says nothing)
    s.lastBuilds = in.builds;
    if (s.one && fresh)
        s.wrong = in.builtViews == 1 ? 0 : s.wrong + 1;
    if (s.settling) {
        const bool good = built && (s.one ? in.builtViews == 1 : in.builtViews == 2 && in.eyePictures >= 2);
        s.good = good ? s.good + 1 : 0;
        const bool late = in.now - s.switchedAt >= kGiveUp;
        if (s.one && late && s.wrong >= kNotTakenBuilds) {
            // Builds came and stayed two views: the eyes again (two views are what the game still draws).
            s.refused = true;
            s.why = Why::kNotTaken;
            ask(false);
            s.settling = s.screen;
            return answer(Event::kRefused);
        }
        if (s.good >= kSettleFrames || late) {
            // (Late with hardly a build, or none with both pictures: a load or a black. Nothing more is waited for.)
            s.settling = false;
            const bool was = s.screen;
            s.screen = s.one;
            if (s.screen && !was)
                s.upAt = in.now;
            if (s.screen != was)
                return answer(s.screen ? Event::kScreenUp : Event::kEyesBack);
        }
        return answer(Event::kNone);
    }
    if (s.one) {
        const bool back = s.wrong >= kWrongFrames, bad = in.badHandovers >= kBadHandovers;
        if (back || bad) {
            s.refused = true;
            s.why = back ? Why::kWentBack : Why::kNotHanded;
            ask(false);
            return answer(Event::kRefused);
        }
    }
    return answer(Event::kNone);
}

// ---- The zoom ----
// The pod's own field of view (radians, up and down) as the game builds it: 24 degrees (0.419), 5 zoomed (0.087).
constexpr float kZoomedUnder = 0.2f;
enum class Zoom { kUnknown, kOut, kIn };
inline Zoom ZoomOf(float fov) {
    if (!std::isfinite(fov) || !(fov > 0.01f) || !(fov < 3.0f))
        return Zoom::kUnknown;
    return fov < kZoomedUnder ? Zoom::kIn : Zoom::kOut;
}

// "podzoom hold": the game's zoom key changes the view once a press, so the key is pressed as the trigger is pulled and again as it is let go, each only
// while the view isn't yet what the trigger asks, a press again when one wasn't answered, three at most. The view not known: one press a change.
constexpr double kPress = 0.1, kAnswer = 0.35;  // seconds: a press's length; from a press to the next
constexpr int kMostPresses = 3;
struct ZoomKey {
    bool pulled = false, asking = false;
    int presses = 0;
    double pressedAt = -1000.0;
};
inline bool ZoomStep(ZoomKey& z, bool hold, bool pull, Zoom view, double now) {
    if (!hold) {
        z = ZoomKey{};
        return pull;  // the key down while the trigger is: one change a pull, the game's own
    }
    if (pull != z.pulled) {
        z.pulled = pull;
        z.asking = true;
        z.presses = 0;
    }
    if (now - z.pressedAt < kPress)
        return true;
    if (!z.asking || now - z.pressedAt < kAnswer)
        return false;
    const bool there = view != Zoom::kUnknown && (view == Zoom::kIn) == pull;
    if (there || z.presses >= (view == Zoom::kUnknown ? 1 : kMostPresses)) {
        z.asking = false;
        return false;
    }
    ++z.presses;
    z.pressedAt = now;
    return true;
}

// ---- The right stick ----
// Measured in the game (2026-12-21), degrees a second by the pad's value: zoomed out nothing to about 0.41, 8.5 at 0.48, 11.5 at 1; zoomed in nothing to 0.41
// too, then evenly to 8 at 1. With the back seat's map the pod's stick was a switch: nothing to 0.38 of its throw, nearly all of it at 0.45. So the pad's
// value here is the one that turns the pod evenly with the push: zoomed out the first two thirds of the throw past the rest go over 0.41 to 0.48 (0 to 8.5
// degrees a second), the last third to 1; zoomed in the whole throw over 0.41 to 1. Each axis by its own share of the push, as the pod turns each by its own.
constexpr float kPadMoves = 0.41f, kPadBend = 0.48f, kBendAt = 2.0f / 3.0f;
inline float PadOf(float push, bool zoomedIn) {
    const float t = std::clamp(push, 0.0f, 1.0f);
    if (zoomedIn)
        return kPadMoves + (1.0f - kPadMoves) * t;
    return t <= kBendAt ? kPadMoves + (kPadBend - kPadMoves) * t / kBendAt : kPadBend + (1.0f - kPadBend) * (t - kBendAt) / (1.0f - kBendAt);
}
// rest: the stick's own (jetseat::kLookRest). sx, sy as XInput's thumb.
inline void Stick(float x, float y, float rest, bool zoomedIn, short& sx, short& sy) {
    sx = sy = 0;
    if (!std::isfinite(x) || !std::isfinite(y))
        return;
    const float length = std::sqrt(x * x + y * y);
    if (!(length > rest))
        return;
    const float push = std::min(1.0f, (length - rest) / (1.0f - rest));
    const auto axis = [&](float v) {
        const float share = push * std::fabs(v) / length;
        // (An axis with next to no share of the push stays at rest: a push straight to the side doesn't creep up or down.)
        if (std::fabs(v) < 0.05f * length || share <= 0.0f)
            return static_cast<short>(0);
        return static_cast<short>(std::copysign(PadOf(share, zoomedIn) * 32767.0f, v));
    };
    sx = axis(x), sy = axis(y);
}

// ---- The log's words ----
inline int StartLine(char* out, size_t size, const Words& w, int pixelsWide, int pixelsHigh) {
    const float height = HeightOf(w.width, pixelsWide, pixelsHigh);
    return std::snprintf(out, size,
                         "Pod: the screen is up: the game's one view (%dx%d) on it, %.2f m wide and %.2f m high, %.2f m from the eyes, its middle %.0f degrees "
                         "below eye level: %.1f by %.1f degrees",
                         pixelsWide, pixelsHigh, w.width, height, w.distance, w.tilt, Degrees(w.width, w.distance), Degrees(height, w.distance));
}

}  // namespace podscreen