#pragma once
// The hands, the arms and the gun in their right place in BOTH eyes from the first picture of play (weapon.txt "handeyes 1", the default; "handeyes 0", as
// before it). Header only and pure: tools/handviewtest.cpp runs it on the kept logs' numbers; src/handviewrun.h is what skin.cpp calls.
//
// What was seen (the owner's Comrades, 2026-12-17: "when Dima leaves the car, his hands weren't processing that much"): for about 1.5 s after the ride's
// camera both eyes' hands were drawn for the right eye ("Hands: draws placed for the left eye 0, the right eye 1808"), 6.3 to 6.8 cm off in the left. The
// same after the load into Thunder Run (112 and 1892), at its start (280 and 724) and after most loads and scenes in the logs since November.
//
// Why. The game puts every view's constants into ONE buffer, the left eye's views first, its picture, then the right eye's. A hand's draw is told its eye
// and its view by what was last NOTED for that buffer (skin.cpp ViewByBuffer), and a view was noted only where the FOV fix (RescaleProjections) found it at
// the game's own field of view. Whenever it finds none, the last one noted stays: the last picture's last view, always the right eye's, for both eyes, and
// where the soldier stood back then. It finds none
//   1. when it doesn't look: a size of upload without a match for 10 s is looked at only every 2 s again (skin.cpp Probe), so after any scene, load, seat or
//      menu of 10 s the first 0 to 2 s of play have no view noted, nor widened (the arms and the gun then 2.3 times too big);
//   2. when the game's camera isn't at the arms' own field of view: the game's own zoom, and a scene's end that ramps it (the ride's: 52.8, 54.3, 55.0 degrees
//      over 0.9 s), that one worked out, not seen: in the logged ramps nothing was looked at (1), nor is the arms' own angle in one known;
//   3. in a scripted scene, whose views come at the picture's field of view already: a scene's first pictures, the mod's hands still in them.
//
// So, with the word at 1:
//   - the views' size is always looked at (skin.cpp RescaleProjections): 1 is gone;
//   - a draw whose view wasn't noted is told by what it is really drawn with: the view in its own constants (ReadView, from the mod's own copy of them) and
//     the eye by the pictures gone onto the window so far, none the left's, one the right's (Tell). Where the pictures aren't counted (Counting: none of
//     the kept logs has it): by which of the picture's views of the arms it is, the last picture's first half the left eye's (Halves), as the noted views'
//     then are; with nothing to halve no eye's, the middle, the same for both eyes, never one eye's place for both;
//   - from a scene's, a seat's or a load's end till the first view at the game's own field of view, 5 s at the most (State::unsettled), a view of the arms at
//     another one, not the picture's, is noted and widened to the picture's all the same (OursInPlay): 2 is gone too. Settled, the game's own zoom is left
//     as it always was, but its draws are told right.
//
// Watch is the log's test line: for the first 3 s after each hand-over how many draws each eye had, what they were told, and how far apart the two eyes'
// hands stood in what was really drawn. It says the old fault too, with "handeyes 0".

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "eyeorder.h"
#include "offcentre.h"
#include "scenestart.h"

namespace handview {

// What weapon.txt without a "handeyes" line gives.
constexpr bool kOnByDefault = true;

// Where a per-view upload has what (viewturn.h's places, in floats).
constexpr int kView = 12, kProjection = 28, kViewProjection = 44;
constexpr unsigned kPerViewSize = 352;

// ---- The view a draw is really drawn with ----

// Its place out of its per-view constants: right, up and back as columns, the eye beside them (skin.cpp's viewToArms, worked out as NoteFirstPersonView
// does, right = up x back). False: no view with a perspective, or its eye nowhere near the arms' space's origin (the main view, another camera's).
inline bool ReadView(const float* f, float* viewToArms) {
    const float* v = f + kView;
    const float* p = f + kProjection;
    for (int r = 0; r < 3; ++r) {
        const float* a = v + 4 * r;
        if (!(std::fabs(a[0] * a[0] + a[1] * a[1] + a[2] * a[2] - 1.0f) < 4e-3f) || !std::isfinite(a[3]))
            return false;  // (not a number either)
    }
    if (!(std::fabs(v[4] * v[8] + v[5] * v[9] + v[6] * v[10]) < 4e-3f) || !(std::fabs(std::fabs(p[14]) - 1.0f) < 1e-3f) || !(std::fabs(p[15]) < 1e-3f))
        return false;
    const float s = p[14] < 0.0f ? 1.0f : -1.0f;  // (the third row is the back row, or the forward)
    const float up[3] = {v[4], v[5], v[6]}, back[3] = {s * v[8], s * v[9], s * v[10]};
    const float right[3] = {up[1] * back[2] - up[2] * back[1], up[2] * back[0] - up[0] * back[2], up[0] * back[1] - up[1] * back[0]};
    float eye[3];
    for (int i = 0; i < 3; ++i)
        eye[i] = -(v[i] * v[3] + v[4 + i] * v[7] + v[8 + i] * v[11]);
    if (scenestart::WhereIs(eye) == scenestart::Where::kNone)
        return false;
    for (int i = 0; i < 3; ++i)
        viewToArms[i * 4] = right[i], viewToArms[i * 4 + 1] = up[i], viewToArms[i * 4 + 2] = back[i], viewToArms[i * 4 + 3] = eye[i];
    return true;
}

// The eye a draw is for by the eyes' pictures gone onto the window so far (eyeorder.h's rule); -1 past both, or not counted (pictures < 0).
inline int EyeNow(int pictures) {
    return pictures >= 0 && pictures < 2 ? pictures : -1;
}

// Which eye a draw is told. on: the word; own: the buffer it's drawn with holds this thread's last per-view upload; noted: that upload was noted, so the
// slot is it; slot: the eye the slot has; half: that upload's eye by the halves (Halves), for where the pictures aren't counted.
inline int Tell(bool on, bool own, bool noted, int slot, int pictures, int half = -1) {
    return on && own && !noted ? (pictures < 0 ? half : EyeNow(pictures)) : slot;
}

// Whether the eyes' pictures are counted at all where the hands are drawn, stepped as each picture ends: drawn, the hands in it; pictures, how many eyes'
// pictures went out in it. A picture with the hands and none counted: the count's 0 is no eye's word then ("the left's" for both eyes, all through), till a
// picture with the hands has one again. So one picture at the most is told by a count that isn't there.
struct Counting {
    bool none = false;
};
inline void Step(Counting& c, bool drawn, int pictures) {
    if (drawn)
        c.none = pictures == 0;
}
// The count as the eyes are told by it: -1 where it tells nothing.
inline int Telling(int pictures, bool none) { return pictures == 0 && none ? -1 : pictures; }

// ... and the eye there: a view of the arms' by its place among the picture's, the first half as many as the picture before had the left eye's (eyeorder.h).
struct Halves {
    uint32_t k = 0, last = 0;
    int Next() { return eyeorder::ByHalves(k++, last); }
    void End() { last = k, k = 0; }
};

// Whether a per-view upload's picture is narrower than the eyes' (wide: the picture's scale, 0 with the FOV fix off): the arms drawn with it too big.
inline bool Narrow(const float* f, float wide) {
    return wide > 0.0f && offcentre::SplitRow(f + kProjection + 4, f + kProjection + 12, 1).scale > wide * 1.05f;
}

// ---- The arms' views at a field of view not the game's ----

// A view of the arms' space in play: its eye in play's place there, and not the world's main view near the world's own origin: each main camera lately built
// stands whole metres from it, one at least (the arms' space is the world less whole metres), or so far from the origin that nothing drawn round him in the
// world is in that place.
constexpr float kWholeOff = 0.12f, kFarOff = 8.0f;
inline bool OursInPlay(const float* eye, const float (*cameras)[3], int count) {
    if (scenestart::WhereIs(eye) != scenestart::Where::kPlay)
        return false;
    for (int c = 0; c < count; ++c) {
        bool whole = true, moved = false, distant = false;
        for (int i = 0; i < 3; ++i) {
            const float d = cameras[c][i] - eye[i];
            whole = whole && std::fabs(d - std::round(d)) <= kWholeOff;
            moved = moved || std::fabs(std::round(d)) >= 1.0f;
            distant = distant || std::fabs(cameras[c][i]) >= kFarOff;
        }
        if ((whole && moved) || distant)
            return true;
    }
    return false;
}

// A scale (1 / tan of half the field of view) an arms' view may be widened from: narrower than the picture's, as wide as 14 degrees at the least.
inline bool Widens(float scale, float wide) {
    return wide > 0.0f && scale > wide * 1.05f && scale < 8.2f;
}

// Whether the arms' views have been seen at the game's own field of view since play came back. Stepped once a picture, as it ends.
constexpr int kQuiet = 30;         // pictures without a view of the arms: a load, a menu, a death, not a gun switch
constexpr int kUnsettledMost = 360;  // pictures of play (5 s) with none at the game's own: as it always was from then on (a gunner's seat the mod doesn't know)
struct State {
    bool unsettled = true;
    int quiet = kQuiet;
    int play = 0;  // pictures of play since it became so
};
// matched: a view at the game's own field of view found in the picture; seen: a view of the arms at any.
inline void Step(State& s, bool scripted, bool seated, bool matched, bool seen) {
    s.quiet = matched || seen ? 0 : std::min(s.quiet + 1, kQuiet);
    if (scripted || seated || s.quiet >= kQuiet)
        s.unsettled = true, s.play = 0;
    else if (matched || ++s.play >= kUnsettledMost)
        s.unsettled = false;
}

// Which of the views found at the game's own field of view "handeyes 0" would NOT have noted (for the test line: so each run shows by itself what the word does):
// all from the first found with their size let go of till the next picture every size is looked at in (skin.cpp Probe, each 2 s). Asked at each found; kept:
// their size was looked at all the same; every: such a picture.
struct OldLook {
    bool none = false;
    bool Missed(bool kept, bool every) { return none = !every && (none || !kept); }
};

// ---- The first 3 s after each hand-over ----

constexpr double kWatchMs = 3000.0;

enum class Why { kNone, kScene, kSeat, kAway };

// One picture's draws of the hands, the arms and the gun in hand.
struct Picture {
    uint32_t draws[2][3] = {};  // [the eye by the pictures gone out][what they were told: none, left, right]
    bool have[2] = {};          // the first draw's hand in what each eye was really drawn with ...
    float hand[2][3] = {};      // ... right, up and back of that eye (m)
    float place = 0.0f;         // how far the place they were put by is from the view's they were really drawn with, at the most (m)
    uint32_t ownRead = 0;       // draws placed by the view in their own constants
    uint32_t noEye = 0;         // draws not in an eye's scene as far as can be told: after both pictures, or none counted (not in draws)
    uint32_t unread = 0;        // draws whose view couldn't be read: nothing known of their place
    uint32_t narrow = 0, zoom = 0;  // draws with the arms not as wide as the picture (too big); of settled play, the game's own zoom
    uint32_t matched = 0, widened = 0, wide = 0;  // views of the arms: at the game's field of view, at another (widened here), at the picture's already
    uint32_t missed = 0;        // of those matched, the ones "handeyes 0" wouldn't have found (OldLook)
    float from[2] = {};         // ... widened from these scales, the least and the most
    uint32_t Drawn(int eye) const { return draws[eye][0] + draws[eye][1] + draws[eye][2]; }
};
// A hand where a draw put it (the arms' space), as the eye it's drawn for sees it.
inline void SeenBy(const float* viewToArms, const float* at, float* out) {
    for (int k = 0; k < 3; ++k) {
        out[k] = 0.0f;
        for (int i = 0; i < 3; ++i)
            out[k] += viewToArms[i * 4 + k] * (at[i] - viewToArms[i * 4 + 3]);
    }
}

struct Sum {
    Why why = Why::kNone;
    double awayMs = 0.0, startMs = 0.0, endMs = 0.0;
    uint32_t pictures = 0, scene = 0;  // pictures with draws; those of them still the scene's
    Picture total, first;
    uint32_t oneEye = 0;               // pictures with draws in one eye alone
    uint32_t uneven = 0;               // pictures with more draws in one eye than in the other: something of them standing in one eye only
    uint32_t measured = 0, apartWrong = 0;
    double apart = 0.0, off = 0.0, offMost = 0.0;  // summed: the hands' distance to the side, and how far that is from the eyes' own; the worst
    float firstApart = -1.0f, eyes = 0.0f;
    uint32_t placeWrong = 0;           // pictures with a draw put by a view over 5 mm off (Picture::place), another picture's
    bool gone = false;  // the hands were gone again before the 3 s were over
};

struct Watch {
    bool running = false;
    int quiet = kQuiet;       // pictures since the last with a draw
    double goneMs = 0.0;      // when that was
    bool wasScripted = false, seat = false, scene = false;  // since the hands went: a seat, a scene
    Sum sum;
    // Whether the next picture's draws are looked at one by one (else only that there were some).
    bool Armed() const { return running || quiet >= kQuiet || wasScripted; }
};

inline void Add(Sum& s, const Picture& p, bool scripted, float eyes) {
    const uint32_t left = p.Drawn(0), right = p.Drawn(1);
    s.total.noEye += p.noEye;
    if (!left && !right)
        return;
    if (!s.pictures)
        s.first = p;
    ++s.pictures;
    s.scene += scripted;
    s.oneEye += !left != !right;
    s.uneven += left && right && left != right;
    s.total.unread += p.unread, s.total.narrow += p.narrow, s.total.zoom += p.zoom;
    for (int e = 0; e < 2; ++e)
        for (int t = 0; t < 3; ++t)
            s.total.draws[e][t] += p.draws[e][t];
    s.total.ownRead += p.ownRead;
    s.total.place = std::max(s.total.place, p.place);
    s.placeWrong += p.place > 0.005f;
    s.total.matched += p.matched, s.total.wide += p.wide, s.total.missed += p.missed;
    if (p.widened) {
        s.total.from[0] = s.total.widened ? std::min(s.total.from[0], p.from[0]) : p.from[0];
        s.total.from[1] = s.total.widened ? std::max(s.total.from[1], p.from[1]) : p.from[1];
        s.total.widened += p.widened;
    }
    s.eyes = eyes;
    if (!p.have[0] || !p.have[1])
        return;
    // The left eye stands left of the right one by the eyes' distance: a hand in its right place is that much further right in what it sees.
    const float d[3] = {p.hand[0][0] - p.hand[1][0], p.hand[0][1] - p.hand[1][1], p.hand[0][2] - p.hand[1][2]};
    const double off = std::sqrt(static_cast<double>(d[0] - eyes) * (d[0] - eyes) + static_cast<double>(d[1]) * d[1] + static_cast<double>(d[2]) * d[2]);
    if (!s.measured)
        s.firstApart = d[0];
    ++s.measured;
    s.apart += d[0];
    s.off += off;
    s.offMost = std::max(s.offMost, off);
    s.apartWrong += off > 0.005;
}

// A picture's end. drawn: hands, arms or a gun in it (while not armed that's all that's known); eyes: the eyes' distance (0: not one view an eye, nothing
// said). True: out has a hand-over's sum, to be said.
inline bool Step(Watch& w, const Picture& p, bool drawn, bool scripted, bool seated, float eyes, double nowMs, Sum& out) {
    const bool counted = p.Drawn(0) + p.Drawn(1) + p.noEye > 0;
    const bool back = drawn && w.quiet >= kQuiet, sceneOver = w.wasScripted && !scripted;
    bool said = false;
    if (eyes > 0.0f && !w.running && counted && (back || (sceneOver && drawn))) {
        w.running = true;
        w.sum = Sum{};
        w.sum.why = !back || w.scene || scripted ? Why::kScene : w.seat ? Why::kSeat : Why::kAway;
        w.sum.awayMs = back && w.goneMs > 0.0 ? nowMs - w.goneMs : 0.0;
        w.sum.startMs = nowMs;
    }
    if (drawn)
        w.quiet = 0, w.goneMs = nowMs, w.scene = w.seat = false;
    else
        w.quiet = std::min(w.quiet + 1, kQuiet);
    w.scene = w.scene || scripted, w.seat = w.seat || seated;
    if (w.running) {
        if (counted && eyes > 0.0f)
            Add(w.sum, p, scripted, eyes);
        if (nowMs - w.sum.startMs >= kWatchMs || w.quiet >= kQuiet) {
            w.sum.endMs = nowMs;
            w.sum.gone = w.quiet >= kQuiet;
            out = w.sum;
            said = true;
            w.running = false;
        }
    }
    w.wasScripted = scripted;
    return said;
}

// What it came to. Right in both eyes: every draw told the eye it was for and put by the view it was drawn with, as wide as the picture, the hands as far
// apart as the eyes within 5 mm, in every picture there were any in, and as many draws in one eye as in the other. A hand may miss from one eye, or a part of
// it, for one picture (kOnePicture, said); more, and it's wrong. Never "right" of what wasn't measured.
enum class Verdict { kRight, kOnePicture, kNotMeasured, kWrong };
inline Verdict Judge(const Sum& s) {
    const auto& d = s.total.draws;
    if (d[0][0] || d[0][2] || d[1][0] || d[1][1] || s.apartWrong || s.placeWrong || s.total.narrow || s.oneEye + s.uneven > 1)
        return Verdict::kWrong;
    if (!s.measured || s.measured + s.oneEye < s.pictures || s.total.unread)
        return Verdict::kNotMeasured;
    return s.oneEye + s.uneven ? Verdict::kOnePicture : Verdict::kRight;
}
inline bool Right(const Sum& s) { return Judge(s) == Verdict::kRight; }

// Its line in the log, on being the word.
inline double Degrees(float scale) {
    return scale > 1e-6f ? 2.0 * std::atan(1.0 / static_cast<double>(scale)) * 57.29578 : 0.0;
}
inline int Say(const Sum& s, bool on, char* text, size_t size) {
    char after[96], view[160] = "", missed[96] = "", hands[260] = "none measured in both";
    if (s.why == Why::kScene)
        std::snprintf(after, sizeof(after), "a scripted camera (%u pictures of it the scene's still)", s.scene);
    else if (s.why == Why::kSeat)
        std::snprintf(after, sizeof(after), "%.1f s without them in a vehicle's seat", s.awayMs / 1000.0);
    else if (s.awayMs > 0.0)
        std::snprintf(after, sizeof(after), "%.1f s without them (a load, a menu or a death)", s.awayMs / 1000.0);
    else
        std::snprintf(after, sizeof(after), "the run's start");
    if (s.total.widened)
        std::snprintf(view, sizeof(view), " (from %.1f to %.1f degrees)", Degrees(s.total.from[1]), Degrees(s.total.from[0]));
    if (on)
        std::snprintf(missed, sizeof(missed), " (%u of them not found with handeyes 0: their size let go of)", s.total.missed);
    if (s.measured)
        std::snprintf(hands, sizeof(hands), "%.1f mm apart where the eyes are %.1f, %.1f in the first picture, %.1f off at the worst, %u of %u pictures over 5 off",
                      s.apart / s.measured * 1000.0, static_cast<double>(s.eyes) * 1000.0, static_cast<double>(s.firstApart) * 1000.0, s.offMost * 1000.0,
                      s.apartWrong, s.measured);
    const auto& d = s.total.draws;
    const Verdict verdict = Judge(s);
    const char* const came = verdict == Verdict::kRight         ? "right in both eyes"
                             : verdict == Verdict::kOnePicture  ? "right in both eyes but for ONE picture with something in one eye alone"
                             : verdict == Verdict::kNotMeasured ? "NOT MEASURED in both eyes all through"
                                                                : "NOT right in both eyes";
    return std::snprintf(text, size,
                         "Hand-over: the hands back after %s, handeyes %d: %s. The first %.1f s%s, %u pictures: the left eye had %u draws (told left %u, right %u, "
                         "neither %u), the right eye %u (told right %u, left %u, neither %u); the first picture %u and %u, %u pictures with one eye's alone, %u with more in "
                         "one eye than in the other; the two eyes' hands %s; put by a view up to %.1f cm from the one drawn with (over 5 mm in %u pictures); %u draws "
                         "too big, not as wide as the picture (%u more in the game's own zoom); the arms' views: %u at the game's field of view%s, %u widened from another%s, "
                         "%u at the picture's; %u draws placed by the view in their own constants; %u whose view couldn't be read, %u in no eye's scene",
                         after, on ? 1 : 0, came, (s.endMs - s.startMs) / 1000.0, s.gone ? " (gone again)" : "", s.pictures, s.total.Drawn(0), d[0][1], d[0][2],
                         d[0][0], s.total.Drawn(1), d[1][2], d[1][1], d[1][0], s.first.Drawn(0), s.first.Drawn(1), s.oneEye, s.uneven, hands,
                         s.total.place * 100.0, s.placeWrong, s.total.narrow, s.total.zoom, s.total.matched, missed, s.total.widened, view, s.total.wide,
                         s.total.ownRead, s.total.unread, s.total.noEye);
}

}  // namespace handview
