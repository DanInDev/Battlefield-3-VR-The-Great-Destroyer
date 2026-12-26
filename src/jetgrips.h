#pragma once
// The jet's stick and its two grab handles by hand, in Going Hunting's back seat (2026-12-23, docs/research/jet-grips.md): a hand's grip squeezed within reach of
// one closes on it with the hold the game's own pilot has there in her scenes, stays on it as the jet moves, and is let go of as it opens or is pulled well off.
// The stick is a real one: how far the hand tilts it about its foot is kept as two numbers. They steer nothing (the pilot in front flies).
//
// Places are in the jet's own frame, its mesh's: x to the viewer's LEFT, y up, z the nose, metres. The holds (jetgripposes.h) are moves from the gloves' bind space.
// Either hand takes the stick (the left's hold is the right's mirror image moved a centimetre, the stick's own trigger being on that side) and either handle: its
// own side's as the pilot does, the other's reached across to, turned with the tube there.
// Pure: tools/jetgripstest.cpp.

#include <cmath>
#include <cstring>

#include "jetgripposes.h"
#include "thumbsup.h"

namespace jetgrips {

inline constexpr bool kDefault = true;     // weapon.txt "jetgrips" without its line
inline constexpr float kReach = 0.10f;     // metres from the palm to where it would lie: taken
inline constexpr float kNearly = 0.25f;    // ... squeezed no further than this from one: the log says how far
inline constexpr float kPulled = 0.25f;    // a hand this far off what it holds lets go
inline constexpr float kClosed = 0.55f, kOpened = 0.35f;  // the grip
inline constexpr float kRaised = 0.06f;    // while the game waits for the takeoff: a hand with its thumb up this far off where it took a hold lets go of it ...
inline constexpr float kNoHold = 0.35f;    // ... and one whose thumb is up within this long of taking it, seconds, never meant to
inline constexpr float kEase = 0.12f;      // seconds onto it, and back to the controller
inline constexpr float kTilt = 20.0f;      // degrees: the stick's most, its numbers' 1
inline constexpr float kFoot[3] = {0.0f, 0.51f, 3.41f};  // where the stick stands (the lower end of its shaft)
// The palm in the gloves' bind space (the vertices' middle of each hand's root: seathands.h's kPalm).
inline constexpr float kPalmAt[2][3] = {{0.505f, 1.129f, 0.150f}, {-0.505f, 1.129f, 0.150f}};

enum Which : int { kNone = -1, kStick = 0, kHandle = 1, kAcross = 2, kPlaces = 3 };  // (the handle of the hand's own side, and the other one)
// The thing itself, by whichever hand: 0 the stick, 1 the left handle, 2 the right one.
inline int Thing(int which, int side) { return which == kHandle ? 1 + side : which == kAcross ? 2 - side : which; }
inline const char* Name(int which, int side) {
    const int t = Thing(which, side);
    return t == 0 ? "the stick" : t == 1 ? "the left grab handle" : t == 2 ? "the right grab handle" : "nothing";
}

// A move seen in a mirror across the jet's middle (x turned round on both sides).
inline void Mirror(const float* m, float* out) {
    for (int i = 0; i < 12; ++i)
        out[i] = (i == 1 || i == 2 || i == 3 || i == 4 || i == 8) ? -m[i] : m[i];
}
// Where the glove of that side lies on it (0 the left hand, 1 the right).
inline void HoldOf(int which, int side, float* out) {
    if (which != kStick && side == 1)
        Mirror(which == kAcross ? kHandleAcrossPalm : kHandlePalm, out);
    else
        std::memcpy(out, which == kAcross ? kHandleAcrossPalm : which == kHandle ? kHandlePalm : side == 1 ? kStickPalm : kStickLeftPalm, 12 * sizeof(float));
}
inline const float (*FingersOf(int which, int side))[3][12] { return which == kAcross ? kHandleAcrossFingers : which == kHandle ? kHandleFingers : side == 1 ? kStickFingers : kStickLeftFingers; }

inline float Apart(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }

enum class Why : int { kStill = 0, kTook, kOpen, kPulledOff, kGone, kStalled, kWord, kTooFar, kBusy, kThumb };
// What there is to hold on to now: the seat's own picture; none new for a while (a hitch); a scripted shot's instead; jetgrips 0.
enum class Seen : int { kHere = 0, kStalled, kGone, kOff };
inline const char* WhyWords(Why w) {
    switch (w) {
    case Why::kOpen: return "the hand opened";
    case Why::kPulledOff: return "the hand 25 cm off it";
    case Why::kGone: return "a scripted shot in place of the seat's own picture";
    case Why::kStalled: return "no new picture of the seat for 2 s";
    case Why::kWord: return "weapon.txt jetgrips 0";
    case Why::kThumb: return "a thumbs up, which the game waits for";
    default: return "";
    }
}

struct Hand {
    int on = kNone;        // what it holds
    int shown = kNone;     // ... or is still coming off of
    float share = 0.0f;    // of the way onto it, even
    bool closed = true;    // the grip as last seen (closed from the start: a hand that comes in squeezed takes nothing)
    float took[3] = {};    // the controller's palm as it took it
    float off = 0.0f;      // metres from the palm to what it's nearest to, or holds
    float held = 0.0f;     // seconds
};
// The stick as the hand on it tilts it, from where it was taken: to the right and ahead, -1 to 1 (20 degrees), no more in any direction.
struct Stick {
    float right = 0.0f, ahead = 0.0f;
};

inline Stick TiltOf(const float* palmHeld, const float* took, const float* now) {
    float v[3], h[3];
    for (int i = 0; i < 3; ++i)
        h[i] = palmHeld[i] - kFoot[i], v[i] = h[i] + (now[i] - took[i]);
    v[1] = std::fmax(v[1], 0.05f);
    constexpr float kDegrees = 57.29578f;
    Stick s;
    s.ahead = (std::atan2(v[2], v[1]) - std::atan2(h[2], h[1])) * kDegrees / kTilt;
    s.right = -(std::atan2(v[0], v[1]) - std::atan2(h[0], h[1])) * kDegrees / kTilt;
    const float l = std::sqrt(s.ahead * s.ahead + s.right * s.right);
    if (!std::isfinite(l))
        return {};
    if (l > 1.0f)
        s.ahead /= l, s.right /= l;
    return s;
}

// A move towards another by a share: turned about the palm, the palm straight across.
inline void Between(const float* a, const float* b, float share, const float* palm, float* out) { thumbsup::detail::Toward(a, b, share, palm, out); }

// One hand, one picture. glove: its place in the jet by the controller, written anew where the grip has it. seen: whether there's something to hold on to now.
// taken: what the other hand holds. stick: written while this hand holds it. Returns what happened.
// sign: the game waits for the takeoff and this hand makes its thumbs up (thumbsup::Signs): it takes nothing, and lets go of what it only just took or is raised from.
inline Why Step(Hand& h, int side, Seen seen, float squeeze, float seconds, int taken, float* glove, Stick& stick, bool sign = false) {
    const float dt = seconds > 0.0f ? std::fmin(seconds, 0.1f) : 0.0f;
    const bool closed = squeeze > (h.closed ? kOpened : kClosed);
    const bool now = closed && !h.closed;
    h.closed = closed && seen != Seen::kGone;  // (closed while a scripted shot had the picture: taken as the seat comes back)
    float palm[3];
    thumbsup::detail::At(glove, kPalmAt[side], palm);
    Why why = Why::kStill;
    const auto far_ = [&](int which) {
        float hold[12], at[3];
        HoldOf(which, side, hold);
        thumbsup::detail::At(hold, kPalmAt[side], at);
        return Apart(at, palm);
    };
    if (h.on != kNone) {
        h.held += dt;
        h.off = far_(h.on);
        why = seen == Seen::kGone ? Why::kGone : seen == Seen::kStalled ? Why::kStalled : seen == Seen::kOff ? Why::kWord : !closed ? Why::kOpen : !(h.off < kPulled) ? Why::kPulledOff : sign && (h.held < kNoHold || Apart(h.took, palm) > kRaised) ? Why::kThumb : Why::kStill;
        if (why != Why::kStill) {
            if (h.on == kStick)
                stick = {};
            h.on = kNone;
        }
    } else if (seen == Seen::kHere && now && !sign) {
        int best = kNone;
        for (int k = 0; k < kPlaces; ++k)
            if (const float d = far_(k); best == kNone || d < h.off)
                best = k, h.off = d;
        if (!(h.off <= kReach)) {
            why = h.off < kNearly ? Why::kTooFar : Why::kStill;
        } else if (taken != kNone && Thing(best, side) == Thing(taken, 1 - side)) {
            why = Why::kBusy;
        } else {
            if (h.shown != best)
                h.share = 0.0f;  // (still coming off the other one: from the controller)
            h.on = h.shown = best;
            h.held = 0.0f;
            std::memcpy(h.took, palm, sizeof(h.took));
            why = Why::kTook;
        }
    }
    if (seen == Seen::kGone)
        h.share = 0.0f;  // (nothing to come off of: the next picture is the game's own)
    h.share += (h.on != kNone ? 1.0f : -1.0f) * dt / kEase;
    h.share = h.share < 0.0f ? 0.0f : h.share > 1.0f ? 1.0f : h.share;
    if (h.share <= 0.0f && h.on == kNone)
        h.shown = kNone;
    if (h.shown == kNone)
        return why;
    float hold[12], at[3];
    HoldOf(h.shown, side, hold);
    thumbsup::detail::At(hold, kPalmAt[side], at);
    if (h.on == kStick)
        stick = TiltOf(at, h.took, palm);
    const float t = h.share * h.share * (3.0f - 2.0f * h.share);
    if (t >= 1.0f)
        std::memcpy(glove, hold, sizeof(hold));
    else
        Between(glove, hold, t, kPalmAt[side], glove);
    return why;
}
inline float Shown(const Hand& h) { return h.shown == kNone ? 0.0f : h.share * h.share * (3.0f - 2.0f * h.share); }

// The room (the head's tracking space: x right, y up, z back) into the jet's mesh frame, and back. shift: where the room's origin stands in the jet (right, up,
// back, metres): the picture is the jet's own frame turned by the head, so the two have the same axes.
inline void IntoMesh(const float* shift, const float* pose, float* out) {
    const float m[12] = {-1, 0, 0, -shift[0], 0, 1, 0, shift[1], 0, 0, -1, -shift[2]};
    float r[12];
    thumbsup::detail::Mul(m, pose, r);
    std::memcpy(out, r, sizeof(r));
}
inline void OutOfMesh(const float* shift, const float* pose, float* out) {
    const float m[12] = {-1, 0, 0, -shift[0], 0, 1, 0, -shift[1], 0, 0, -1, -shift[2]};
    float r[12];
    thumbsup::detail::Mul(m, pose, r);
    std::memcpy(out, r, sizeof(r));
}

}  // namespace jetgrips
