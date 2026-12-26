// The jet's stick and grab handles by hand (src/jetgrips.h), the takeoff by a thumbs up (src/takeoff.h), without the game:
//   g1  taken by a squeeze within 10 cm of where the palm would lie, each hand; not by one further off (told how far), nor by a hand that came in squeezed
//   g2  one stick, one hand: the other isn't given it; each hand its own side's handle
//   g3  no leap: a hand that takes one 10 cm off, let go of 20 cm off, moves at most 4 cm in a picture; whole on it after 0.12 s, and back whole
//   g4  let go of as the hand opens, and by itself 25 cm off; then not again till it's squeezed afresh
//   g5  gone (a scripted shot): let go of at once, the glove the controller's
//   g6  the hold is the pilot's: the palm on the stick's shaft and on the handle's tube; the left hand's on the stick within 2 cm of the right's mirror image; every hold a turn
//   g8  each hand the other side's handle too, reached across; one hand at a time on each
//   g7  jetgrips 0, or no new picture for a while: let go of by its own reason and without a leap
//   s1  the stick's two numbers: nought where it's taken, ahead, back, right and left each their own way, one at 20 degrees and never over it
//   s2  worked out from where it was taken: the same tilt from two different places in reach
//   r1  the room into the jet and back: the same move, a turn and no mirror
//   f1  the fingers round it on the mod's own posed hand: with no hold the hand as it was, bit for bit; whole bones all the way
//   t1  which E is the takeoff's: the one after the gun's, the missile's and the flares' checks; not the look round's before them, once a sitting
//   t3  another seat, a checkpoint's load or the level begun again: the checks and the takeoff from the start
//   t4  a closed hand's trigger rests while the takeoff's E is awaited, and till it's let go of
//   t2  the thumbs up: 0.3 s in view presses once; not level, not out of view, not before the game waits, not again till it's been taken down
// Usage: jetgripstest. The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../src/handpose.h"
#include "../src/jetgrips.h"
#include "../src/takeoff.h"

namespace {
using namespace jetgrips;
int g_checks = 0, g_failed = 0;
void Report(const char* id, const char* what, bool ok, const char* format, ...) {
    ++g_checks, g_failed += !ok;
    std::printf("%s %s: %s\n     ", ok ? "ok  " : "FAIL", id, what);
    va_list a;
    va_start(a, format);
    std::vprintf(format, a);
    va_end(a);
    std::printf("\n");
}
constexpr float kPicture = 1.0f / 72.0f;
// A glove by the controller: the hold itself moved by d and turned a little.
void Off(int which, int side, const float* d, float* out) {
    float hold[12], turned[12];
    HoldOf(which, side, hold);
    const float c = std::cos(0.5f), s = std::sin(0.5f);
    const float turn[12] = {c, -s, 0, 0, s, c, 0, 0, 0, 0, 1, 0};
    float at[3], now[3];
    thumbsup::detail::At(hold, kPalmAt[side], at);
    thumbsup::detail::Mul(turn, hold, turned);
    thumbsup::detail::At(turned, kPalmAt[side], now);
    for (int i = 0; i < 3; ++i)
        turned[i * 4 + 3] += at[i] + d[i] - now[i];
    std::memcpy(out, turned, sizeof(turned));
}
void Palm(const float* glove, int side, float* out) { thumbsup::detail::At(glove, kPalmAt[side], out); }
float TurnOff(const float* m) {
    float worst = 0.0f;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            float d = i == j ? -1.0f : 0.0f;
            for (int k = 0; k < 3; ++k)
                d += m[i * 4 + k] * m[j * 4 + k];
            worst = std::max(worst, std::fabs(d));
        }
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    return std::max(worst, std::fabs(det - 1.0f));
}
Why Go(Hand& h, int side, int which, const float* d, float squeeze, Stick& s, int pictures = 1, int taken = kNone, Seen seen = Seen::kHere, float* out = nullptr) {
    Why last = Why::kStill;
    for (int i = 0; i < pictures; ++i) {
        float g[12];
        Off(which, side, d, g);
        const Why w = Step(h, side, seen, squeeze, kPicture, taken, g, s);
        last = w == Why::kStill ? last : w;
        if (out)
            std::memcpy(out, g, sizeof(g));
    }
    return last;
}

// The thumbs up beside a hold while the game waits for the takeoff (Step's sign: that hand's whole fist, its thumb up): it takes nothing then; a hold taken as the fist closed is let go of at
// once; one held since longer only by raising the hand; and with nothing awaited a hold is a hold, thumb up or not.
void ThumbBeside() {
    const float none[3] = {}, raised[3] = {0.0f, 0.07f, -0.02f}, little[3] = {0.0f, 0.03f, -0.02f};
    Stick s;
    const auto go = [&](Hand& h, int which, const float* d, float squeeze, bool sign, int pictures) {
        Why last = Why::kStill;
        for (int i = 0; i < pictures; ++i) {
            float g[12];
            Off(which, 1, d, g);
            if (const Why w = Step(h, 1, Seen::kHere, squeeze, kPicture, kNone, g, s, sign); w != Why::kStill)
                last = w;
        }
        return last;
    };
    bool never = true, atOnce = true, stays = true, lets = true, usual = true;
    for (int which = 0; which < kPlaces; ++which) {
        Hand h;
        go(h, which, none, 0.0f, false, 3);
        never = never && go(h, which, none, 1.0f, true, 60) == Why::kStill && h.on == kNone && go(h, which, none, 1.0f, false, 60) == Why::kStill && h.on == kNone;
        h = {};
        go(h, which, none, 0.0f, false, 3);
        atOnce = atOnce && go(h, which, none, 1.0f, false, 8) == Why::kTook && go(h, which, none, 1.0f, true, 2) == Why::kThumb && h.on == kNone;  // (the trigger came a tenth of a second later)
        h = {};
        go(h, which, none, 0.0f, false, 3), go(h, which, none, 1.0f, false, 100);
        stays = stays && h.on == which && go(h, which, none, 1.0f, true, 100) == Why::kStill && go(h, which, little, 1.0f, true, 100) == Why::kStill && h.on == which;
        lets = lets && go(h, which, raised, 1.0f, true, 1) == Why::kThumb && h.on == kNone && go(h, which, none, 1.0f, false, 100) == Why::kStill && h.on == kNone;
        h = {};
        go(h, which, none, 0.0f, false, 3), go(h, which, none, 1.0f, false, 100);
        usual = usual && go(h, which, raised, 1.0f, false, 100) == Why::kStill && h.on == which;
    }
    Report("t5", "a thumbs up beside a hold while the takeoff waits for it", never && atOnce && stays && lets && usual,
           "takes nothing %d, lets go of what it closed on %d, a hold stays with the thumb up %d till the hand is raised %d, nothing awaited as ever %d", never, atOnce, stays, lets, usual);
    // Closed at a hold while a scripted shot has the picture: taken as the seat's own comes back. Closed far from any and brought there: nothing, as ever.
    bool back = true, brought = true;
    const float away[3] = {0.0f, 0.1f, -0.5f};
    for (int which = 0; which < kPlaces; ++which) {
        Hand h, far_;
        Go(h, 1, which, none, 0.0f, s, 5, kNone, Seen::kGone), Go(h, 1, which, none, 1.0f, s, 50, kNone, Seen::kGone);
        back = back && h.on == kNone && Go(h, 1, which, none, 1.0f, s, 2) == Why::kTook && h.on == which;
        Go(far_, 1, which, away, 1.0f, s, 5, kNone, Seen::kGone), Go(far_, 1, which, away, 1.0f, s, 5);
        brought = brought && far_.on == kNone && Go(far_, 1, which, none, 1.0f, s, 20) == Why::kStill && far_.on == kNone;
    }
    Report("t6", "a fist closed during a scripted shot holds what it's at as the seat comes back", back && brought, "taken %d; one brought there closed takes nothing %d", back, brought);
}

void Grips() {
    const float none[3] = {}, near_[3] = {0.05f, 0.04f, -0.06f}, out_[3] = {0.0f, 0.02f, -0.15f}, away[3] = {0.0f, 0.1f, -0.5f};
    Stick s;
    bool took = true, not_ = true, in = true;
    for (int side = 0; side < 2; ++side)
        for (int which = 0; which < kPlaces; ++which) {
            Hand h;
            Go(h, side, which, near_, 0.0f, s);
            took = took && Go(h, side, which, near_, 1.0f, s) == Why::kTook && h.on == which;
            h = {};
            Go(h, side, which, out_, 0.0f, s);
            not_ = not_ && Go(h, side, which, out_, 1.0f, s) == Why::kTooFar && h.on == kNone && std::fabs(h.off - 0.1513f) < 0.001f;
            not_ = not_ && Go(h, side, which, away, 0.0f, s) == Why::kStill && Go(h, side, which, away, 1.0f, s) == Why::kStill;
            in = in && Go(h, side, which, near_, 1.0f, s, 5) == Why::kStill && h.on == kNone;
        }
    Report("g1", "taken by a squeeze within reach, and only so", took && not_ && in, "within %d, further off never %d, squeezed on the way in never %d", took, not_, in);

    Hand a, b;
    Go(a, 1, kStick, none, 0.0f, s), Go(a, 1, kStick, none, 1.0f, s);
    Go(b, 0, kStick, none, 0.0f, s);
    const Why busy = Go(b, 0, kStick, none, 1.0f, s, 1, a.on);
    float left[12], right[12], l[3], r[3];
    HoldOf(kHandle, 0, left), HoldOf(kHandle, 1, right);
    Palm(left, 0, l), Palm(right, 1, r);
    Report("g2", "one stick, one hand; each hand its own side's handle", busy == Why::kBusy && b.on == kNone && l[0] > 0.08f && std::fabs(l[0] + r[0]) < 1e-5f && std::fabs(l[1] - r[1]) < 1e-5f,
           "the other hand refused %d; the palms at the handles %.3f and %.3f across, %.3f up, %.3f ahead", busy == Why::kBusy, l[0], r[0], l[1], l[2]);

    // Reached across: the left hand on the right handle (the palm on that side, on the tube), not while the right hand has it, and the other way about.
    bool reached = true;
    float place[3];
    for (int side = 0; side < 2; ++side) {
        Hand own, over;
        float hold[12];
        HoldOf(kAcross, side, hold);
        Palm(hold, side, place);
        reached = reached && (side ? place[0] > 0.05f && place[0] < 0.25f : place[0] < -0.05f && place[0] > -0.25f) && place[1] > 1.15f && place[1] < 1.35f && TurnOff(hold) < 1e-4f;
        Go(own, 1 - side, kHandle, none, 0.0f, s), Go(own, 1 - side, kHandle, none, 1.0f, s);
        Go(over, side, kAcross, none, 0.0f, s);
        reached = reached && Go(over, side, kAcross, none, 1.0f, s, 1, own.on) == Why::kBusy && over.on == kNone;
        Go(over, side, kAcross, none, 0.0f, s);
        reached = reached && Go(over, side, kAcross, none, 1.0f, s, 1, kStick) == Why::kTook && over.on == kAcross;
        reached = reached && !std::strcmp(Name(over.on, side), side ? "the left grab handle" : "the right grab handle") && !std::strcmp(Name(own.on, 1 - side), Name(over.on, side));
    }
    Report("g8", "each hand the other side's handle too, one hand at a time", reached, "%d; the right palm on the left handle at %.3f %.3f %.3f", reached, place[0], place[1], place[2]);

    float worst = 0.0f, whole = 1.0f, back = 1.0f, square = 0.0f;
    for (int side = 0; side < 2; ++side)
        for (int which = 0; which < kPlaces; ++which) {
            Hand h;
            const float ten[3] = {0.06f, 0.05f, -0.06f};
            float g[12], was[3], now[3], hold[12], d[3];
            Go(h, side, which, ten, 0.0f, s, 1, kNone, Seen::kHere, g);
            Palm(g, side, was);
            HoldOf(which, side, hold);
            for (int i = 0; i < 40; ++i) {
                for (int k = 0; k < 3; ++k)
                    d[k] = ten[k] * (1.0f + static_cast<float>(std::min(i, 20)) / 20.0f);  // (the hand goes on to 20 cm off while it holds)
                Go(h, side, which, d, i < 28 ? 1.0f : 0.0f, s, 1, kNone, Seen::kHere, g);
                Palm(g, side, now);
                worst = std::max(worst, Apart(now, was));
                square = std::max(square, TurnOff(g));
                std::memcpy(was, now, sizeof(was));
                if (i == 9)
                    whole = std::memcmp(g, hold, sizeof(g)) ? 1.0f : 0.0f;
            }
            float plain[12];
            Off(which, side, d, plain);
            back = 0.0f;
            for (int i = 0; i < 12; ++i)
                back = std::max(back, std::fabs(plain[i] - g[i]));
        }
    Report("g3", "no leap on or off it, whole on it after 0.12 s and back whole", worst < 0.04f && whole == 0.0f && back == 0.0f && square < 1e-3f,
           "at most %.1f cm in a picture; on it bit for bit %d; back on the controller within %.5f; at most %.5f off a turn", worst * 100.0f, whole == 0.0f, back, square);

    Hand h;
    Go(h, 1, kStick, near_, 0.0f, s), Go(h, 1, kStick, near_, 1.0f, s, 20);
    const Why open = Go(h, 1, kStick, near_, 0.2f, s);
    const bool freed = h.on == kNone;
    Go(h, 1, kStick, near_, 0.0f, s, 20), Go(h, 1, kStick, near_, 1.0f, s, 20);
    const float d24[3] = {0, 0, -0.24f}, d26[3] = {0, 0, -0.26f};
    const Why still = Go(h, 1, kStick, d24, 1.0f, s), off = Go(h, 1, kStick, d26, 1.0f, s);
    const Why again = Go(h, 1, kStick, none, 1.0f, s, 30);
    Report("g4", "let go of as it opens, and by itself 25 cm off", open == Why::kOpen && freed && still == Why::kStill && off == Why::kPulledOff && again == Why::kStill && h.on == kNone && s.right == 0.0f && s.ahead == 0.0f,
           "opened %d; 24 cm held %d, 26 let go %d; still squeezed back at it: not taken %d; the stick upright %d", freed, still == Why::kStill, off == Why::kPulledOff, h.on == kNone, s.ahead == 0.0f);

    h = {};
    Go(h, 0, kHandle, near_, 0.0f, s), Go(h, 0, kHandle, near_, 1.0f, s, 20);
    float g[12], plain[12];
    const Why gone = Go(h, 0, kHandle, near_, 1.0f, s, 1, kNone, Seen::kGone, g);
    Off(kHandle, 0, near_, plain);
    Report("g5", "a scripted shot: let go of at once", gone == Why::kGone && !std::memcmp(g, plain, sizeof(g)), "%d", gone == Why::kGone);

    // Switched off, or no picture for a while, with the hand 24 cm off what it holds: its own reason, and back to the controller without a leap.
    float leap = 0.0f;
    bool told = true;
    for (const Seen now : {Seen::kOff, Seen::kStalled}) {
        h = {};
        Go(h, 1, kStick, near_, 0.0f, s), Go(h, 1, kStick, near_, 1.0f, s, 20), Go(h, 1, kStick, d24, 1.0f, s, 5, kNone, Seen::kHere, g);
        float was[3], at[3];
        Palm(g, 1, was);
        for (int i = 0; i < 15; ++i) {
            const Why w = Go(h, 1, kStick, d24, 1.0f, s, 1, kNone, now, g);
            told = told && w == (i ? Why::kStill : now == Seen::kOff ? Why::kWord : Why::kStalled);
            Palm(g, 1, at);
            leap = std::max(leap, Apart(at, was));
            std::memcpy(was, at, sizeof(was));
        }
        Off(kStick, 1, d24, plain);
        told = told && h.shown == kNone && !std::memcmp(g, plain, sizeof(g)) && Go(h, 1, kStick, none, 0.0f, s, 1, kNone, now) == Why::kStill && Go(h, 1, kStick, none, 1.0f, s, 1, kNone, now) == Why::kStill && h.on == kNone;
    }
    Report("g7", "jetgrips 0 while it holds, or no picture for a while: let go of by its own name, softly, and nothing taken then", told && leap < 0.045f, "%d; at most %.1f cm in a picture", told, leap * 100.0f);

    float st[12], sl[12], back2[12], p[3], q[3];
    HoldOf(kStick, 1, st), HoldOf(kStick, 0, sl);
    Mirror(sl, back2);
    Palm(st, 1, p), Palm(left, 0, q);
    float across[3];
    Palm(back2, 1, across);
    const float mirrored = Apart(across, p);
    const float turnOff = std::max(std::max(TurnOff(st), TurnOff(sl)), std::max(TurnOff(left), TurnOff(right)));
    // (the root of the hand from what its fingers are closed round: a hand's own breadth; the fit to the mesh is docs/research/jet-grips.md's table)
    const float shaft = std::sqrt(p[0] * p[0] + (p[2] - 3.42f) * (p[2] - 3.42f)), tube = std::sqrt((q[1] - 1.205f) * (q[1] - 1.205f) + (q[2] - 3.54f) * (q[2] - 3.54f));
    // (the stick's shaft under its head: x -0.03 to 0.03, y 0.75 to 0.93, z about 3.42; the left handle's tube x 0.08 to 0.25, y 1.17 to 1.24, z 3.49 to 3.59)
    Report("g6", "the pilot's own holds", turnOff < 1e-4f && mirrored < 0.02f && shaft > 0.05f && shaft < 0.13f && p[1] > 0.78f && p[1] < 0.95f && tube > 0.05f && tube < 0.13f && q[0] > 0.08f && q[0] < 0.25f,
           "the right palm at the stick (%.3f %.3f %.3f), the left at its handle (%.3f %.3f %.3f); %.3f and %.3f from them; at most %.6f off a turn", p[0], p[1], p[2], q[0], q[1], q[2], shaft, tube, turnOff);

    const auto tilt = [&](float right_, float up, float ahead, const float* from) {
        float took3[3], now3[3];
        const float d[3] = {-right_, up, ahead};  // (the mesh's x goes to the viewer's left)
        for (int i = 0; i < 3; ++i)
            took3[i] = p[i] + from[i], now3[i] = took3[i] + d[i];
        return TiltOf(p, took3, now3);
    };
    const Stick zero = tilt(0, 0, 0, near_), fwd = tilt(0, 0, 0.06f, none), bck = tilt(0, 0, -0.06f, none), rgt = tilt(0.06f, 0, 0, none), lft = tilt(-0.06f, 0, 0, none), far1 = tilt(0.2f, 0, 0.2f, none);
    const float lever = std::sqrt((p[1] - kFoot[1]) * (p[1] - kFoot[1]) + (p[2] - kFoot[2]) * (p[2] - kFoot[2]));
    const float before = std::atan2(p[2] - kFoot[2], p[1] - kFoot[1]) * 57.29578f, full = 20.0f;
    const Stick one = tilt(0, lever * std::cos((before + full) / 57.29578f) - (p[1] - kFoot[1]), lever * std::sin((before + full) / 57.29578f) - (p[2] - kFoot[2]), none);
    Report("s1", "the stick's two numbers", zero.right == 0.0f && zero.ahead == 0.0f && fwd.ahead > 0.3f && std::fabs(fwd.right) < 0.05f && bck.ahead < -0.3f && rgt.right > 0.3f && lft.right < -0.3f && std::fabs(one.ahead - 1.0f) < 1e-3f && std::fabs(std::sqrt(far1.right * far1.right + far1.ahead * far1.ahead) - 1.0f) < 1e-5f,
           "6 cm ahead %.2f, back %.2f, right %.2f, left %.2f; 20 degrees ahead %.3f; far ahead and right (%.2f %.2f)", fwd.ahead, bck.ahead, rgt.right, lft.right, one.ahead, far1.right, far1.ahead);
    const Stick n1 = tilt(0.03f, 0, 0.05f, none), n2 = tilt(0.03f, 0, 0.05f, near_);
    Report("s2", "from where it was taken", std::fabs(n1.right - n2.right) < 1e-4f && std::fabs(n1.ahead - n2.ahead) < 1e-4f, "(%.4f %.4f) and (%.4f %.4f)", n1.right, n1.ahead, n2.right, n2.ahead);

    const float shift[3] = {0.02f, 1.31f, -3.05f};
    float mesh[12], room[12], most = 0.0f;
    OutOfMesh(shift, st, room), IntoMesh(shift, room, mesh);
    for (int i = 0; i < 12; ++i)
        most = std::max(most, std::fabs(mesh[i] - st[i]));
    const float eye[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    float in2[12];
    IntoMesh(shift, eye, in2);
    Report("r1", "the room into the jet and back", most < 1e-5f && TurnOff(in2) < 1e-6f && std::fabs(in2[3] + 0.02f) < 1e-6f && std::fabs(in2[7] - 1.31f) < 1e-6f && std::fabs(in2[11] - 3.05f) < 1e-6f, "%.7f off; the room's origin at (%.2f %.2f %.2f) in the mesh", most, in2[3], in2[7], in2[11]);

    bool same = true;
    float whole2 = 0.0f;
    for (int k3 = 0; k3 < 4; ++k3) {
        const int which = k3 == 3 ? kAcross : k3 == 2 ? kHandle : kStick, side = k3 == 1 ? 1 : 0;
        handpose::Fingers f;
        f.curl[0] = f.curl[1] = f.curl[2] = f.curl[3] = 0.7f;
        float plain2[handpose::kBones][12], x[handpose::kBones][12];
        handpose::Pose(f, 1.0f, plain2);
        f.held = FingersOf(which, side), f.heldBy = 0.0f;
        handpose::Pose(f, 1.0f, x);
        same = same && !std::memcmp(plain2, x, sizeof(x));
        for (float by : {0.25f, 0.5f, 1.0f}) {
            f.heldBy = by;
            handpose::Pose(f, 1.0f, x);
            for (const auto& bone : x)
                whole2 = std::max(whole2, TurnOff(bone));
        }
        // (whole on it: the last bones are the table's own)
        const int last[5] = {2, 15, 22, 10, 3};
        for (int k = 0; k < 5; ++k)
            for (int i = 0; i < 12; ++i)
                same = same && std::fabs(x[last[k]][i] - FingersOf(which, side)[k][2][i]) < 2e-3f;
    }
    Report("f1", "the fingers round it", same && whole2 < 2e-3f, "as they were without, the table's own on it %d; at most %.5f off a turn", same, whole2);
}

void Takeoff() {
    takeoff::Wait w;
    const auto look = [&](std::vector<uint32_t> live, bool seated = true, bool read = true) {
        return takeoff::StepWait(w, seated, read, static_cast<int>(live.size()), [&](int i) { return live[i]; });
    };
    const bool walk = look({4, 5, 0x23}), none = look({4, 5}), gun = look({4, 5, 0x10}), fire = look({4, 5, 7}), sight = look({0x11, 4}), flares = look({0x0A, 4}), empty = look({4, 5});
    const bool e = look({4, 5, 0x23}), missed = look({}, true, false), kept = look({4, 0x23}), after = look({4, 5}), again = look({4, 0x23});
    const bool stood = look({}, false), anew = look({0x23});
    Report("t1", "the takeoff's own E", !walk && !none && !gun && !fire && !sight && !flares && !empty && e && missed && kept && !after && !again && !stood && !anew,
           "the look round's %d; after the checks %d, a read missed %d; gone %d, another later %d; a new sitting's first %d", walk, e, missed, after, again, anew);

    // The level played again in one run of the game, the step asked nowhere between: told by the seat's number alone.
    uint32_t was = 7;
    w.over = true;
    const bool same1 = !takeoff::SitAgain(w, was, 7) && w.over;
    const bool new1 = takeoff::SitAgain(w, was, 8) && !w.over && !w.checks;
    const bool canopy = look({4, 0x23}), gun2 = look({0x10}), first = look({0x23});
    const bool left = takeoff::SitAgain(w, was, 9);  // (the checks done, begun again before the takeoff)
    const bool canopy2 = look({4, 0x23}), gun3 = look({0x10}), second2 = look({0x23});
    Report("t3", "taken off once, the level begun again: its takeoff is told again, its canopy's E is not it", same1 && new1 && !canopy && !gun2 && first && left && !canopy2 && !gun3 && second2,
           "%d %d; the canopy's %d, the takeoff's %d; begun again after the checks: the canopy's %d, the takeoff's %d", same1, new1, canopy, first, canopy2, second2);
    takeoff::Rest r;
    const float before = takeoff::Trigger(r, false, 0.9f), fist = takeoff::Trigger(r, true, 0.9f), after2 = takeoff::Trigger(r, false, 0.9f), low = takeoff::Trigger(r, false, 0.3f), again2 = takeoff::Trigger(r, false, 0.9f);
    Report("t4", "the fist's trigger", before == 0.9f && fist == 0.0f && after2 == 0.0f && low == 0.3f && again2 == 0.9f, "as pulled %.1f, in the fist %.1f, the E pressed %.1f, let go of %.1f, pulled again %.1f", before, fist, after2, low, again2);

    // Her own thumbs up in the game's shot after it: in view from 0.35 to 1.65 s, her salute from 2.45 s (the film of 2026-12-23).
    const uint64_t e0 = 1000000;
    bool hers = false, salute = true;
    for (uint64_t ms = 0; ms < 6000; ms += 7) {
        const bool stay = takeoff::HandsStay(e0 + ms, e0);
        hers = hers || (ms <= 1650 + 200 && !stay);
        salute = salute && (ms < 2450 - 100 || !stay);
    }
    Report("t7", "after it the hands stay the player's till her own thumbs up is over, the salute is hers", !hers && salute && !takeoff::HandsStay(e0, 0) && takeoff::HandsStay(e0 - 5, e0),
           "her thumbs up seen %d, her salute whole %d; before any takeoff %d", hers, salute, takeoff::HandsStay(e0, 0));

    const auto run = [](bool awaited, float shown, float up, float ahead, int pictures, takeoff::Hand* keep = nullptr) {
        takeoff::Hand own;
        takeoff::Hand& h = keep ? *keep : own;
        int n = 0;
        for (int i = 0; i < pictures; ++i)
            n += takeoff::Step(h, awaited, shown, up, ahead, kPicture);
        return n;
    };
    takeoff::Hand h;
    const int early = run(false, 1, 1, 1, 100, &h), soon = run(true, 1, 1, 1, 20, &h), press = run(true, 1, 1, 1, 200, &h), down = run(true, 0, 1, 1, 5, &h), second = run(true, 1, 1, 1, 30, &h);
    const int level = run(true, 1, 0.5f, 1, 100), side = run(true, 1, 1, 0.3f, 100), half = run(true, 0.8f, 1, 1, 100), bad = run(true, 1, NAN, 1, 100);
    Report("t2", "0.3 s in view presses once", !early && !soon && press == 1 && !down && second == 1 && !level && !side && !half && !bad,
           "before the wait %d, in 0.28 s %d, in 3 s %d; taken down and up again %d; level %d, out of view %d, half shown %d", early, soon, press, second, level, side, half);
}
}  // namespace

int main() {
    Grips();
    ThumbBeside();
    Takeoff();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
