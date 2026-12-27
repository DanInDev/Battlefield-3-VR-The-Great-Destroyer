// A tube shotgun's shells by hand (src/shellload.cpp) without the game: scripted hands at 72 Hz on a gun held still in front of the head, with the M1014's
// places (shellload::kM1014) and the fitted hold (src/shellposes.h). Each check prints PASS or FAIL, then the totals; the exit code is the number failed.
//   T1  a fresh squeeze at the belly takes a shell (in the hand, in the pinch); a hand that arrives squeezed takes none; none with no shells left or a
//       full gun (why is said); a busy hand takes none; let go of at the belly it goes back; anywhere else it falls, at the hand's speed (3 m/s at most)
//   T2  its nose brought to the loading port's mouth goes onto the way in; held still there it stays where it is (no magnet); pushed by the hand it
//       moves with the hand; past the latch it goes home by itself: loaded once, the hand empty; the glove rides it
//   T3  pulled back out before the latch it's in the hand again, and goes in again only once it has been taken 6 cm away; the wrong way round it never
//       goes in; with the tube full it knocks once and stays in the hand; with the game's own reload asked for it stays in the hand; let go of on the
//       way it falls from the port
//   T4  the ejection port: only with the bolt held open on an empty chamber (the count's word), the shell nose forward: it lies there, the hand empty;
//       with the bolt home it stays in the hand
//   T5  the release: a hand arriving on the button with the bolt held open sends it home; hovering in slowly doesn't; not with the bolt home; not for
//       0.3 s after that hand laid a shell into the port; once a visit
//   T6  the handle: taken at the knob and drawn back the bolt follows the hand, its gun's own hand drawn on it; drawn most of its way and let go: racked;
//       a short pull isn't, and the bolt goes home in under 0.1 s; held back the gun is out of battery; held open, a tug and let go sends it home, let go
//       without one doesn't
//   T7  the bolt drawn back while the count says held open, home 0.07 s after it says home
//   T8  either hand: the hand holding the gun takes nothing; with the gun in the left hand the right takes a shell, loads it and racks the handle
//   T9  out of use under 0.2 s everything is kept; longer the shell falls; a hand unseen keeps its shell a second where it was, then it falls
//   T10 numbers not finite (a glove, the gun's pose, the frame's length) give nothing not finite and take nothing
//   T11 as in the game 2026-11-18 (5 of 5 shells on the way and out again 12 ms later): the test hand's own path (hands.cpp "shelltest 1": from the
//       belly up to the mouth, pushed home) loads its shell, never pulled out; a hand rising along the port's line from 6 cm short of the mouth with
//       some wobble, then on up the way, loads it; short of the mouth the shell is where the hand has it down the port's line (no magnet), held still
//       there it stays on; drawn back 3 cm short of the mouth from on the way it's still on, 5 cm it's out
//   T12 the 870's own catch (r870rows.h kShells, after the owner's first try 2026-12-03): a shell held straight up with its nose 4 cm under the mouth goes
//       in, one 70 degrees off the way at the mouth too (the first build's catch takes neither); nowhere near it never does (6 cm under, lying at the
//       ejection port over the receiver, across the gun, the wrong way round); held still at the mouth it stays, pushed straight up it's caught and
//       home by itself within 0.26 s; from the mouth along the way home in 0.19 s at most (the first build's 0.06 s longer; the game's own 0.12 to 0.13);
//       pulled down out of it into the hand, in again only once taken away; never home without a push (the review of 2026-12-03): held still a second
//       beside either wall of the receiver or under the front of the port it's never caught, held still with its nose in the port it goes on 1 cm short
//       of the catch and stays, pushed 1 cm on it's home; with the action open on an empty chamber, a shell at the ejection port's side is that port's
//   (T1 to T12 run first with Frame::forgiving false: the catches of weapon.txt "shellcatch 0", as before 2026-12-09, bit for bit. T1 to T11 then run
//   again with it true, their rows marked "+f": the forgiving catch, every player's default. The rows it changes on purpose say so: a shell let go of on
//   the way or at the port slides in (T2, T3), it goes in again after a pull-out once away or at the opening 0.3 s later (T3), it's drawn onto the way at
//   the mouth from short of it (T11c, T11d), still on 4 cm back down the port's line and out by 7.5 (T11e: 6 cm back from its furthest push).)
//   T13 the 870's forgiving catch (weapon.txt shellcatch, the default; the owner, 2026-12-09: "easier to reload, I miss the mark"), T14 the M1014's:
//     a  taken at once from 12 places a hand brings a shell to (4.5 cm under the opening, under the walls 2.5 cm past its sides, before and behind it,
//        70 degrees off the way, 45 to the side, nose down, up in the port)
//     b  never from 13 absurd ones held a second, each with its reason (beside the walls, 6 cm under, under the trigger guard or the tube, 40 nose down,
//        20 past upright, through the wall, the wrong way round, over the receiver, inside the opening's rear, the ejection port's side with the action
//        open, across the gun)
//     c  drawn onto the way from where the hand has it, the glove on it from the first frame, never home without a push; d pushed 2.5 cm: home
//     e  2 s of wobble (45 degrees about the hand's middle, 30 about the wrist, 1 to 2 cm across) never pulls it out
//     f  out only after 6 cm back down the port's line or 10 cm away, 3 frames; f2 a tracking jump moves nothing; g never home from 6 cm beside the port
//     h  let go of on the way (to 5 cm back) or where it would go on: it slides in, counted at once, its click as it passes the catch; elsewhere it falls
//        with the reason; in again after a pull-out once its glove is back on the hand
//     i  in again after a pull-out only once taken away or at the opening 0.3 s later; j a full tube's one knock
//     k  the right hand (the gun in the left), with the action open from under the gun's right side too
//     l  the rule (Catches) and Update agree on 400 random places; m hands.cpp's shelltest 1 path; n numbers not finite
//     o  hands.cpp's shelltest 5 rounds; xo the same with shellcatch 0 (the catch as before)
//     p  a grid of 7938 places and turns: from every one the catch takes, on at once and a 3 cm push home, never out, the glove at most 25 cm off
//     q  held still 10 s with 1 mm of tracking noise: never out (the critic's item 3)
//     r  the action open: a shell carried past the right wall to the ejection port goes there, never the tube (item 5)
//     s  the click as the sliding shell passes the catch, not at the let-go (item 8)
//     t  over every row: the glove as drawn never more than 1 cm and 13 degrees a frame beyond the hand's own (item 7)
//     u  turned 90 degrees from how it went on: out; 60 held: on; its roll about its line kept (item 7)
//     v  the fore-end squeezed right after a shell was let go of (the hand busy while its glove still eases back): from where the glove is drawn onto
//        that hold, never at the hand till the ease's end and then on the fore-end in one frame
//     w  the hand unseen a second: it falls from where it's drawn (item 10); x a slide and the next shell drawn together (item 12)
//     y  a grid of 36450 places and turns about the mouth: every one the catch before took that this one refuses, with its reason (INFO lines)
//   T15 the 870's with its own hand on its shell (r870rows.h kShellHold: weapon.txt "shell870 1"; SetOwnHold): every row of T13's with it (u's shell rolls
//   only as far as that hand may), then
//     A  its roll about the shell's line however the hand is rolled (every 30 degrees, either hand): within 5 degrees of the game's own there
//     B  pushed on up the way: the glove never further up it than the hand was measured clear of the receiver, the shell on out of it, the pinch closed on
//        it (its loose fingers once it slides by itself) till it's out of them
//     C  off it: pushed on up the way past it the hand stays where it left the shell, its pinch closed; C2 taken away, closed till it's 3 cm from there;
//        C3 pushed on up through the gun itself, the same, till it's 25 cm from there; gone up beside the gun as far, it's followed
//     D  told with a shell in the hand: that one kept in the hand it was taken in, the next in the one told
//     E  the right hand the left's mirror: the shell's base and nose at the mirrored places of the glove
//     F  shellcatch 0: its hand on the way the same, no further up than that, the shell where the push has it
//     G  the M1014 with the 870's hold told: every frame as with none, bit for bit
//     H  the next shell taken while the hand is still on the last one: that hand gone from it at once, both shells drawn
//     I  pulled back down the port's line: its glove never further back than the hand was measured clear of the gun, then out of it as ever, no jump
//     J  brought up rolled 30 and 60 degrees from its own, either way: turned first, its shell's middle where it went on, and only then up
//     K  rolled near half a turn from its own and rolling on past it as it's pulled in: turned on the way round it began, never over to the other in a frame
//     L  let go of straight from the hand at the port: the hand goes with the shell by J's law; L2 in a frame of 0.12 and 0.24 s, an earlier shell's hand
//        eased off far away: never at that one's last place
//     M  let go of up the way where nothing loaded a moment before: from where it is
//   T16 the M1014's own hands on its bolt handle (Gun::handleHand, m1014rows.h; how deep they're in the gun is sidelevertest's):
//     A  over the top and from below, either hand, the wrist a real one's (heldtest.h): taken 2 cm off the knob it's drawn on the handle as fitted, its
//        fingers closed within 0.1 s, no fist; the palm says which as it takes it, and turned over later changes nothing
//     B  drawn back all its way with the hand wandering and turning: the glove where it was on the handle, to a hundredth of a millimetre
//     C  let go of: its fingers open and the glove is the hand's again within 0.25 s, its thumb kept as it lies there till it is and open 0.25 s after that
//     D  taken by a hand standing where the fitted one is drawn (up to 9 cm from the knob), bolt home or held open; not 5.5 cm off it and out of the
//        knob's reach
//     E  the right's hands the left's kind: each stands on the handle (its hook's middle within 2 cm of the knob), the two sides' mirrored gloves turns
//     F  a gun with a handle and no hand of its own there: a fist where the hand took the knob, as before; one with no handle: never taken
//   T17 the M1014's shells in its own hand on them (m1014rows.h kShellHold: weapon.txt "shell1014 1"): every row of T14's with it, then T15's A to M on its
//   own numbers (A within 20 degrees of the game's own roll; B its fingers as they hold it, nothing loosened; G the 870 with its hold told)
//   T18 the 870's hand on the M1014's shell (shellmix.h kR870HandOnM1014: weapon.txt "shellmix", every other shell), T19 the M1014's hand on the 870's
//   (kM1014HandOn870): every row of T17's and of T15's with that hand on every shell (A within its own 5 and 20 degrees; E the right its mirror on this
//   gun's shell; G the other gun with it told)
//   T20 both shotguns' hands by turns (SetOwnHold's other: "shellmix", on by default), each gun, the left hand, the right, the two in turn:
//     A  each shell taken in the gun's own hand or the other's by turns, the first in its own; kept in it carried, on the way and home, let go of
//        meanwhile; the shell in either glove as that hand has it on this gun's shell (lined up, the right the left's mirror), the drawn glove on the
//        drawn shell, its fingers that hand's
//     B  a shell dropped, or put back at the belly: the next taken in the other hand all the same
//     C  the first shell's frames bit for bit as with "shellmix 0", and with "shellmix 0" every shell in its own hand, every frame as before
//     D  "shell1014 0" and the 870 with "unfitted 1" (the pinch, no own hand told): the other told changes nothing, bit for bit; another gun's hand, or
//        the own one again, told as the other: nothing either
//     E  counted for each gun from its first: another gun drawn (its count forgotten, or not) starts with its own; told "shellmix 0" with a shell in
//        the hand, that one kept in the hand it was taken in
//     F  the next shell taken while the last still slides in: that one in the other hand at once, both drawn
// Usage: shellloadtest

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../src/ammozone.h"
#include "../src/heldtest.h"
#include "../src/m1014rows.h"
#include "../src/r870rows.h"
#include "../src/shellmix.h"
#include "../src/shellload.h"
#include "../src/shellposes.h"

namespace {

using namespace shellload;

int g_failed = 0, g_counted = 0;
bool g_forgiving = false;  // the scene's Frame::forgiving
const char* g_pass = "";   // the rows' mark: "" the catches as before (shellcatch 0), "+f" T1 to T11 again with the forgiving catch (the default)
// T13, T14: every Update's glove step beyond the hand's own (Result::gloveStep), its most over the rows whose hand moves without turning, and the row.
bool g_measure = false;
float g_stepMost = 0.0f, g_stepTurnMost = 0.0f;
char g_stepRow[32] = "", g_turnRow[32] = "", g_rowNow[32] = "";
const OwnHold* g_ownHold = nullptr;  // the gun's own hand on its shell told at every Start (T15: the 870's, T17: the M1014's), or none
const OwnHold* g_otherHold = nullptr;  // ... and the other its shells take by turns with it (T20: "shellmix"), or none

void Check(bool ok, const char* row, const char* format, ...) {
    char what[640];
    va_list args;
    va_start(args, format);
    std::vsnprintf(what, sizeof(what), format, args);
    va_end(args);
    ++g_counted;
    if (!ok)
        ++g_failed;
    std::printf("%s %s%s %s\n", ok ? "PASS" : "FAIL", row, g_pass, what);
}

constexpr float kDt = 1.0f / 72.0f;
const Gun& kGun = kM1014;

void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] = a[i * 4] * b[3] + a[i * 4 + 1] * b[7] + a[i * 4 + 2] * b[11] + a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}
void Transform(const float* m, const float* p, float* out) {
    const float r[3] = {m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3], m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7], m[8] * p[0] + m[9] * p[1] + m[10] * p[2] + m[11]};
    std::memcpy(out, r, sizeof(r));
}
float Distance(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}
bool Finite(const float* v, int n) {
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(v[i]))
            return false;
    return true;
}

// The gun held still: its muzzle away from the eye (the view's -z), its left the view's left, its receiver half a metre out and a little down. The head
// at the room's origin looking along -z (the view is the room); the neck where pouch.cpp has it, the body heading the same way.
const float kGunPose[12] = {-1, 0, 0, 0.15f, 0, 1, 0, -0.30f, 0, 0, -1, -0.05f};
const float kIdentity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
const float kNeck[3] = {0.0f, -0.075f, 0.08f};
// A point of the room at the belly's middle, and one well away from the belly and the gun.
const float kBellyRoom[3] = {kNeck[0] + ammozone::kBelly[0], kNeck[1] + ammozone::kBelly[1], kNeck[2] - ammozone::kBelly[2]};
const float kAway[3] = {-0.30f, -0.20f, -0.25f};

// The scene: what the count says, and each hand.
struct Scene {
    Frame f;
    Scene() {
        f.dt = kDt;
        f.active = true;
        f.gun = &kGun;
        std::memcpy(f.gunPose, kGunPose, sizeof(kGunPose));
        std::memcpy(f.headPose, kIdentity, sizeof(kIdentity));
        std::memcpy(f.neck, kNeck, sizeof(kNeck));
        f.haveBody = true;
        f.gunHand = 1;
        f.take = Take::kYes;
        f.canLoad = true;
        f.forgiving = g_forgiving;  // (T1 to T12: the catches as before the forgiving one, weapon.txt "shellcatch 0", bit for bit)
        for (int s = 0; s < 2; ++s)
            HandAtPoint(s, kAway, 0.0f);
    }
    // A hand with its middle at a point of the view, its glove unturned.
    void HandAtPoint(int s, const float* at, float squeeze) {
        HandIn& h = f.hand[s];
        h.tracked = true;
        const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
        const float glove[12] = {1, 0, 0, at[0] - bind[0], 0, 1, 0, at[1] - bind[1], 0, 0, 1, at[2] - bind[2]};
        std::memcpy(h.glove, glove, sizeof(glove));
        std::memcpy(h.gripRoom, at, 3 * sizeof(float));
        h.squeeze = squeeze;
        h.touches = 0;
    }
    // A hand holding a shell whose bone is at shellOnGun on the gun's frame.
    void HandWithShell(int s, const float* shellOnGun, float squeeze) {
        HandIn& h = f.hand[s];
        float view[12];
        Compose(kGunPose, shellOnGun, view);
        GloveFor(s, view, h.glove);
        h.tracked = true;
        h.squeeze = squeeze;
        const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
        Transform(h.glove, bind, h.gripRoom);
        h.touches = 0;
    }
    // A hand with its middle at a point of the gun's frame.
    void HandOnGun(int s, const float* onGun, float squeeze) {
        float view[3];
        Transform(kGunPose, onGun, view);
        HandAtPoint(s, view, squeeze);
    }
    bool measure = true;  // (T13, T14: off where the hand turns, or jumps on purpose)
    Result Step() {
        const Result r = Update(f);
        if (g_measure && measure) {
            if (r.gloveStep > g_stepMost)
                g_stepMost = r.gloveStep, std::snprintf(g_stepRow, sizeof(g_stepRow), "%s", g_rowNow);
            if (r.gloveStepTurn > g_stepTurnMost)
                g_stepTurnMost = r.gloveStepTurn, std::snprintf(g_turnRow, sizeof(g_turnRow), "%s", g_rowNow);
        }
        return r;
    }
    Result Steps(int n) {
        Result r;
        for (int i = 0; i < n; ++i)
            r = Step();
        return r;
    }
};

void Start() {
    Clear();
    SetHold(shellposes::kShellInGlove, shellposes::kFingers);
    SetOwnHold(g_ownHold, g_otherHold);
}

// The hand at work takes a shell at the belly: let go, then squeezed there.
Result TakeShell(Scene& sc, int s) {
    sc.HandAtPoint(s, kBellyRoom, 0.0f);
    sc.Step();
    sc.HandAtPoint(s, kBellyRoom, 1.0f);
    return sc.Step();
}

// A shell's bone on the gun moved by a shift (its turn kept).
void Shifted(const float* on, float x, float y, float z, float* out) {
    std::memcpy(out, on, 12 * sizeof(float));
    out[3] += x, out[7] += y, out[11] += z;
}

void T1() {
    Start();
    {
        Scene sc;
        const Result r = TakeShell(sc, 0);
        Check(r.took && r.handShell && r.holding && r.spentSqueeze && r.side == 0 && r.fingers == shellposes::kFingers && r.fingersShare > 0.99f, "T1a",
              "a fresh squeeze of the left hand at the belly takes a shell: took %d, in the hand %d, the pinch in by %.2f", r.took, r.handShell, r.fingersShare);
        float base[3], want[3], view[12];
        Compose(sc.f.hand[0].glove, shellposes::kShellInGlove, view);
        Transform(view, kGun.baseOnBone, want);
        Transform(r.shellView, kGun.baseOnBone, base);
        Check(Distance(base, want) < 1e-4f, "T1b", "it's drawn in the glove as the hold has it (its base %.1f mm off)", Distance(base, want) * 1000);
        // Let go of at the belly: back.
        sc.HandAtPoint(0, kBellyRoom, 0.0f);
        const Result back = sc.Step();
        Check(back.putBack && !back.letGo && !back.handShell && !Holding(), "T1c", "let go of at the belly it goes back (put back %d, falls %d)", back.putBack, back.letGo);
    }
    Start();
    {
        Scene sc;
        sc.HandAtPoint(0, kBellyRoom, 1.0f);  // arrives squeezed
        const Result r = sc.Steps(5);
        Check(!r.took && !Holding(), "T1d", "a hand that arrives at the belly already squeezed takes none");
    }
    Start();
    {
        Scene sc;
        sc.f.take = Take::kNoShells;
        const Result none = TakeShell(sc, 0);
        const bool said = none.squeezed && std::strcmp(none.note, "no shells left") == 0;
        sc.HandAtPoint(0, kBellyRoom, 0.0f);
        sc.Step();
        sc.f.take = Take::kFull;
        sc.HandAtPoint(0, kBellyRoom, 1.0f);
        const Result full = sc.Step();
        Check(!none.took && said && !full.took && full.squeezed && std::strcmp(full.note, "the tube is full") == 0 && !Holding(), "T1e",
              "none with no shells left (\"%s\") or a full gun (\"%s\")", none.note, full.note);
        sc.f.take = Take::kYes;
        sc.HandAtPoint(0, kBellyRoom, 0.0f);
        sc.Step();
        sc.f.hand[0].busy = true;
        sc.HandAtPoint(0, kBellyRoom, 1.0f);
        const Result busy = sc.Step();
        Check(!busy.took && !Holding(), "T1f", "a hand busy with something else takes none");
    }
    Start();
    {
        Scene sc;
        TakeShell(sc, 0);
        // Carried away from the belly at 5 m/s to the left, then let go of.
        float at[3] = {kBellyRoom[0], kBellyRoom[1] + 0.25f, kBellyRoom[2] - 0.2f};
        for (int i = 0; i < 6; ++i) {
            at[0] -= 5.0f * kDt;
            sc.HandAtPoint(0, at, 1.0f);
            sc.Step();
        }
        at[0] -= 5.0f * kDt;
        sc.HandAtPoint(0, at, 0.0f);
        const Result r = sc.Step();
        const float speed = std::sqrt(r.dropVelocityRoom[0] * r.dropVelocityRoom[0] + r.dropVelocityRoom[1] * r.dropVelocityRoom[1] + r.dropVelocityRoom[2] * r.dropVelocityRoom[2]);
        Check(r.letGo && r.dropFromHand && !r.putBack && !Holding() && r.dropVelocityRoom[0] < -2.5f && speed <= 3.001f && Finite(r.dropView, 12), "T1g",
              "let go of away from the belly it falls, at the hand's speed capped at 3 m/s (%.2f m/s, %.2f to the right)", speed, r.dropVelocityRoom[0]);
    }
}

// A shell taken and brought to the loading port's mouth (the way's start); the result of the frame it arrives.
Result ToMouth(Scene& sc, int s) {
    TakeShell(sc, s);
    float on[12], off[12];
    ShellOnPath(kGun, 0.0f, on);
    Shifted(on, 0.0f, -0.12f, -0.05f, off);  // from below and behind it
    sc.HandWithShell(s, off, 1.0f);
    sc.Step();
    sc.HandWithShell(s, on, 1.0f);
    return sc.Step();
}

void T2() {
    Start();
    Scene sc;
    const Result in = ToMouth(sc, 0);
    Check(in.entered && in.lineShell && !in.handShell && in.holding, "T2a", "its nose at the loading port's mouth: onto the way in (entered %d, drawn on the gun %d)", in.entered,
          in.lineShell);
    // Held still: no magnet.
    const Result still = sc.Steps(36);
    float base0[3], baseNow[3], on[12];
    ShellOnPath(kGun, 0.0f, on);
    Transform(on, kGun.baseOnBone, base0);
    Transform(still.shellOnGun, kGun.baseOnBone, baseNow);
    Check(still.lineShell && !still.loaded && !still.caught && Distance(base0, baseNow) < 0.001f, "T2b",
          "held still at the mouth for half a second it stays where it is (%.1f mm on)", Distance(base0, baseNow) * 1000);
    Check(still.gloveBlend > 0.99f && still.side == 0, "T2c", "the glove rides it (on the gun by %.2f)", still.gloveBlend);
    // Pushed by the hand, 0.25 m/s along the way (the forgiving catch: to 2 mm short of its catch, 2 cm in, rather than the latch).
    const float length = PathLength(kGun);
    const float shortOf = g_forgiving ? kGun.port.catchAt - 0.002f : length - kGun.latch - 0.002f;
    bool followed = true, loadedEarly = false;
    float u = 0.0f, worst = 0.0f;
    Result r;
    int caughtAt = -1, loadedAt = -1, loadedTimes = 0, slideFrames = 0;
    for (int i = 0; i < 80; ++i) {
        u = std::fmin(u + 0.25f * kDt, shortOf);
        ShellOnPath(kGun, u, on);
        sc.HandWithShell(0, on, 1.0f);
        r = sc.Step();
        float want[3], got[3];
        Transform(on, kGun.baseOnBone, want);
        Transform(r.shellOnGun, kGun.baseOnBone, got);
        worst = std::fmax(worst, Distance(want, got));
        followed = followed && r.lineShell && Distance(want, got) < 0.0015f;
        loadedEarly = loadedEarly || r.loaded || r.caught;
    }
    Check(followed && !loadedEarly, "T2d", "pushed by the hand to 2 mm short of the %s it moves with the hand (within 1.5 mm: %.2f) and isn't counted",
          g_forgiving ? "catch" : "latch", worst * 1000.0f);
    for (int i = 0; i < 30; ++i) {
        u = std::fmin(u + 0.25f * kDt, length);
        ShellOnPath(kGun, u, on);
        sc.HandWithShell(0, on, 1.0f);
        r = sc.Step();
        if (r.caught && caughtAt < 0)
            caughtAt = i;
        if (r.loaded) {
            ++loadedTimes;
            if (loadedAt < 0)
                loadedAt = i;
        }
        slideFrames += r.slideShell ? 1 : 0;
    }
    if (g_forgiving)  // (on purpose: the forgiving catch counts it at its catch, the hand free at once, the shell going home by itself in its own place)
        Check(caughtAt >= 0 && loadedAt == caughtAt && loadedTimes == 1 && !Holding() && !r.lineShell && !r.handShell && slideFrames > 0, "T2e",
              "past its catch it goes home by itself: caught and counted at frame %d (%d), once (%d), the hand empty at once, drawn going home %d frames",
              caughtAt, loadedAt, loadedTimes, slideFrames);
    else
        Check(caughtAt >= 0 && loadedAt > caughtAt && loadedTimes == 1 && !Holding() && !r.lineShell && !r.handShell, "T2e",
              "past the latch it goes home by itself: caught at frame %d, loaded at %d, once (%d), the hand empty", caughtAt, loadedAt, loadedTimes);
    const Result after = sc.Steps(20);
    Check(after.gloveBlend < 0.01f && after.fingersShare < 0.05f, "T2f", "the glove and its fingers ease back to the hand (%.2f, %.2f)", after.gloveBlend, after.fingersShare);
}

void T3() {
    Start();
    if (g_forgiving) {
        // (On purpose: the forgiving catch takes no jump of the hand for a pull, and only a clear one takes it out: drawn back down the port's line at
        // 0.5 m/s from the mouth, out past 6 cm; held there, 7 cm under, never in again; brought back to the mouth (its nose had left the catch), in
        // again at once.)
        Scene sc;
        ToMouth(sc, 0);
        float on[12], back[12], way[3];
        ShellOnPath(kGun, 0.0f, on);
        const float l = Distance(kGun.keyBase[0], kGun.keyBase[1]);
        for (int i = 0; i < 3; ++i)
            way[i] = (kGun.keyBase[1][i] - kGun.keyBase[0][i]) / l;
        Result out;
        float outAt = -1.0f;
        for (int i = 1; i <= 20 && outAt < 0.0f; ++i) {
            const float d = std::fmin(0.5f * kDt * static_cast<float>(i), 0.08f);
            Shifted(on, -way[0] * d, -way[1] * d, -way[2] * d, back);
            sc.HandWithShell(0, back, 1.0f);
            out = sc.Step();
            if (out.pulledOut)
                outAt = d;
        }
        Check(out.pulledOut && out.handShell && !out.lineShell && Holding() && outAt > 0.06f, "T3a",
              "drawn back down the port's line it comes out into the hand past 6 cm (at %.1f cm)", outAt * 100.0f);
        bool again = false;
        for (int i = 0; i < 22; ++i)
            again = sc.Step().entered || again;
        Check(!again, "T3b", "held there (its nose 7 cm down the port's line) it doesn't go in again");
        sc.HandWithShell(0, on, 1.0f);
        const Result in = sc.Step();
        Check(in.entered && in.lineShell, "T3c", "brought back to the mouth (its nose had left the catch) it goes in at once");
    } else {
        Scene sc;
        ToMouth(sc, 0);
        float on[12], back[12];
        ShellOnPath(kGun, 0.02f, on);
        sc.HandWithShell(0, on, 1.0f);
        sc.Steps(3);
        // Pulled back out: 5 cm back past the start, along the way's own line there.
        ShellOnPath(kGun, 0.0f, on);
        Shifted(on, 0.0f, -0.05f * 0.93f, -0.05f * 0.36f, back);
        sc.HandWithShell(0, back, 1.0f);
        const Result out = sc.Step();
        Check(out.pulledOut && out.handShell && !out.lineShell && Holding(), "T3a", "pulled back out before the latch it's in the hand again (pulled out %d)", out.pulledOut);
        // Straight back to the mouth: not in again.
        sc.HandWithShell(0, on, 1.0f);
        const Result again = sc.Steps(4);
        Check(!again.lineShell && again.handShell, "T3b", "brought straight back to the mouth it doesn't go in again");
        // Taken 8 cm away, then back: in.
        Shifted(on, 0.0f, -0.08f, 0.0f, back);
        sc.HandWithShell(0, back, 1.0f);
        sc.Step();
        sc.HandWithShell(0, on, 1.0f);
        const Result in = sc.Step();
        Check(in.entered && in.lineShell, "T3c", "taken 8 cm away and brought back it goes in");
    }
    Start();
    {
        Scene sc;
        TakeShell(sc, 0);
        // The wrong way round: its base where its nose would be, its nose pointing back down out of the port.
        float on[12], flipped[12];
        ShellOnPath(kGun, 0.0f, on);
        const float turn[12] = {1, 0, 0, 0, 0, -1, 0, 0, 0, 0, -1, 0};  // half a turn about x
        Compose(on, turn, flipped);
        float nose[3], wantNose[3];
        Transform(on, kGun.noseOnBone, wantNose);
        Transform(flipped, kGun.noseOnBone, nose);
        flipped[3] += wantNose[0] - nose[0], flipped[7] += wantNose[1] - nose[1], flipped[11] += wantNose[2] - nose[2];
        sc.HandWithShell(0, flipped, 1.0f);
        bool entered = false;
        Result r;
        for (int i = 0; i < 5; ++i) {
            r = sc.Step();
            entered = entered || r.entered || r.lineShell;
        }
        Check(!entered && r.handShell, "T3d", "the wrong way round (its nose at the mouth, pointing back out) it never goes in");
    }
    Start();
    {
        Scene sc;
        sc.f.canLoad = false, sc.f.tubeFull = true;
        const Result knock = ToMouth(sc, 0);
        const Result held = sc.Steps(10);
        Check(knock.fullKnock && !knock.entered && !held.fullKnock && held.handShell && !held.lineShell, "T3e",
              "the tube full: it stops at the lifter with one knock and stays in the hand");
    }
    Start();
    {
        Scene sc;
        sc.f.gameReload = true;
        const Result r = ToMouth(sc, 0);
        Check(!r.entered && !r.fullKnock && r.handShell, "T3f", "the game's own reload asked for: it stays in the hand");
    }
    Start();
    {
        Scene sc;
        ToMouth(sc, 0);
        float on[12];
        ShellOnPath(kGun, 0.04f, on);
        sc.HandWithShell(0, on, 1.0f);
        sc.Steps(4);
        sc.HandWithShell(0, on, 0.0f);
        const Result r = sc.Step();
        float want[12];
        Compose(kGunPose, on, want);
        if (g_forgiving)  // (on purpose: let go of on the way it slides in, counted at once)
            Check(r.slidIn && r.loaded && !r.letGo && !Holding() && r.slideShell, "T3g", "let go of part way up it slides in, counted (slid in %d, falls %d)",
                  r.slidIn, r.letGo);
        else
            Check(r.letGo && !r.dropFromHand && !r.loaded && !Holding() && Distance(&r.dropView[3], &want[3]) < 0.02f, "T3g",
                  "let go of part way up it falls from the port, not counted (falls %d, from the hand %d)", r.letGo, r.dropFromHand);
    }
}

void T4() {
    Start();
    Scene sc;
    TakeShell(sc, 0);
    float port[12], above[12];
    ShellInPort(kGun, port);
    Shifted(port, -0.02f, 0.02f, 0.0f, above);  // just outside the port's opening, on the gun's right, a little up
    sc.HandWithShell(0, above, 1.0f);
    const Result home = sc.Steps(5);
    Check(!home.portDrop && home.handShell, "T4a", "with the bolt home a shell at the ejection port stays in the hand");
    sc.f.portOpen = true, sc.f.locked = true;
    const Result drop = sc.Step();
    Check(drop.portDrop && !drop.handShell && !Holding() && !drop.letGo, "T4b", "with the bolt held open on an empty chamber it's laid into the port: the hand empty");
    // Nose backwards: not laid in.
    Start();
    Scene sc2;
    sc2.f.portOpen = true, sc2.f.locked = true;
    TakeShell(sc2, 0);
    const float turn[12] = {-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0};  // half a turn about y
    float flipped[12], m0[3], m1[3];
    Compose(above, turn, flipped);
    const float mid[3] = {(kGun.baseOnBone[0] + kGun.noseOnBone[0]) / 2, (kGun.baseOnBone[1] + kGun.noseOnBone[1]) / 2, (kGun.baseOnBone[2] + kGun.noseOnBone[2]) / 2};
    Transform(above, mid, m0);
    Transform(flipped, mid, m1);
    flipped[3] += m0[0] - m1[0], flipped[7] += m0[1] - m1[1], flipped[11] += m0[2] - m1[2];
    sc2.HandWithShell(0, flipped, 1.0f);
    const Result back = sc2.Steps(5);
    Check(!back.portDrop && back.handShell, "T4c", "its nose towards the shooter it isn't laid in");
}

void T5() {
    const float off[3] = {kGun.release[0] - 0.10f, kGun.release[1], kGun.release[2]};  // 10 cm out to the gun's right of the button
    // Arriving on the button at 0.5 m/s with the bolt held open.
    Start();
    {
        Scene sc;
        sc.f.locked = true;
        float at[3] = {off[0], off[1], off[2]};
        int pressed = 0;
        for (int i = 0; i < 20; ++i) {
            at[0] = std::fmin(at[0] + 0.5f * kDt, kGun.release[0] - 0.005f);
            sc.HandOnGun(0, at, 0.0f);
            pressed += sc.Step().released ? 1 : 0;
        }
        const Result rest = sc.Steps(30);
        Check(pressed == 1 && !rest.released, "T5a", "a hand arriving on the release at 0.5 m/s with the bolt held open presses it, once (%d)", pressed);
        // Off it and on again: again.
        sc.HandOnGun(0, off, 0.0f);
        sc.Steps(3);
        int again = 0;
        for (int i = 0; i < 20; ++i) {
            at[0] = i == 0 ? off[0] : std::fmin(at[0] + 0.5f * kDt, kGun.release[0] - 0.005f);
            sc.HandOnGun(0, at, 0.0f);
            again += sc.Step().released ? 1 : 0;
        }
        Check(again == 1, "T5b", "off it and on again presses it again (%d)", again);
    }
    // Hovering in slowly: no.
    Start();
    {
        Scene sc;
        sc.f.locked = true;
        float at[3] = {kGun.release[0] - 0.05f, off[1], off[2]};
        int pressed = 0;
        for (int i = 0; i < 200; ++i) {
            at[0] = std::fmin(at[0] + 0.02f * kDt, kGun.release[0] - 0.005f);
            sc.HandOnGun(0, at, 0.0f);
            pressed += sc.Step().released ? 1 : 0;
        }
        Check(pressed == 0, "T5c", "a hand drifting onto it at 2 cm/s doesn't press it (%d)", pressed);
        // A poke while on it: 2 cm out and back in at 0.5 m/s.
        for (int i = 0; i < 3; ++i) {
            at[0] -= 0.5f * kDt;
            sc.HandOnGun(0, at, 0.0f);
            pressed += sc.Step().released ? 1 : 0;
        }
        for (int i = 0; i < 3; ++i) {
            at[0] += 0.5f * kDt;
            sc.HandOnGun(0, at, 0.0f);
            pressed += sc.Step().released ? 1 : 0;
        }
        Check(pressed == 1, "T5d", "a poke of the hand on it presses it (%d)", pressed);
    }
    // The bolt home: nothing.
    Start();
    {
        Scene sc;
        float at[3] = {off[0], off[1], off[2]};
        int pressed = 0;
        for (int i = 0; i < 20; ++i) {
            at[0] = std::fmin(at[0] + 0.5f * kDt, kGun.release[0] - 0.005f);
            sc.HandOnGun(0, at, 0.0f);
            pressed += sc.Step().released ? 1 : 0;
        }
        Check(pressed == 0, "T5e", "with the bolt home the release does nothing");
    }
    // Right after a port drop by the same hand: not for 0.3 s.
    Start();
    {
        Scene sc;
        sc.f.portOpen = true, sc.f.locked = true;
        TakeShell(sc, 0);
        float port[12], above[12];
        ShellInPort(kGun, port);
        Shifted(port, -0.02f, 0.02f, 0.0f, above);
        sc.HandWithShell(0, above, 1.0f);
        const Result drop = sc.Step();
        sc.f.portOpen = false;  // (the count: a shell lies there now)
        // The hand's own points at the button at once, moving.
        int early = 0, late = 0;
        float at[3] = {kGun.release[0] - 0.04f, kGun.release[1], kGun.release[2]};
        for (int i = 0; i < 18; ++i) {  // 0.25 s
            at[0] = std::fmin(at[0] + 0.5f * kDt, kGun.release[0] - 0.005f);
            sc.HandOnGun(0, at, 0.0f);
            early += sc.Step().released ? 1 : 0;
        }
        sc.Steps(8);
        for (int i = 0; i < 6; ++i) {  // off and on again
            at[0] = i < 3 ? at[0] - 0.5f * kDt * 4 : at[0] + 0.5f * kDt * 4;
            sc.HandOnGun(0, at, 0.0f);
            late += sc.Step().released ? 1 : 0;
        }
        Check(drop.portDrop && early == 0 && late == 1, "T5f", "not for 0.3 s after that hand laid a shell into the port (%d then), then it does (%d)", early, late);
    }
}

// The hand at work brought to the handle's knob (the bolt back by `back`) and squeezed there.
Result TakeHandle(Scene& sc, int s, float back) {
    const float knob[3] = {kGun.handle[0] - 0.02f, kGun.handle[1], kGun.handle[2] - back};
    sc.HandOnGun(s, knob, 0.0f);
    sc.Step();
    sc.HandOnGun(s, knob, 1.0f);
    return sc.Step();
}

void T6() {
    Start();
    {
        Scene sc;
        const Result take = TakeHandle(sc, 0, 0.0f);
        Check(take.handleTaken && take.spentSqueeze && Holding() && !take.took, "T6a", "a fresh squeeze at the knob takes the handle");
        bool follows = true, held = false;
        float at[3] = {kGun.handle[0] - 0.02f, kGun.handle[1], kGun.handle[2]};
        Result r;
        for (int i = 0; i < 24; ++i) {  // drawn back at 0.25 m/s: 6 cm in 0.24 s, then on against its stop
            at[2] -= 0.25f * kDt;
            sc.HandOnGun(0, at, 1.0f);
            r = sc.Step();
            const float want = std::fmin(kGun.handle[2] - at[2], kGun.travel + 0.004f);
            follows = follows && std::fabs(r.boltBack - want) < 0.001f;
            held = held || r.handleHeld;
        }
        Check(follows && held && !r.fist && r.handleFingers && r.handleShare > 0.99f && r.gloveBlend > 0.99f, "T6b",
              "drawn back, the bolt follows the hand to its stop (%.1f mm), the gun out of battery, its gun's own hand on the handle", r.boltBack * 1000);
        sc.HandOnGun(0, at, 0.0f);
        const Result let = sc.Step();
        Check(let.handleLet && let.racked && !let.tugged && let.handlePulled >= kGun.travel - 0.001f && !Holding(), "T6c", "drawn all its way and let go: racked (drawn %.0f mm)",
              let.handlePulled * 1000);
        // The count's answer: a shell fed, the bolt home.
        const Result home = sc.Steps(10);
        Check(home.boltBack == 0.0f && !home.handleHeld, "T6d", "the bolt home again within 10 frames");
    }
    Start();
    {
        Scene sc;
        TakeHandle(sc, 0, 0.0f);
        float at[3] = {kGun.handle[0] - 0.02f, kGun.handle[1], kGun.handle[2] - 0.03f};
        sc.HandOnGun(0, at, 1.0f);
        const Result part = sc.Steps(3);
        sc.HandOnGun(0, at, 0.0f);
        const Result let = sc.Step();
        const Result soon = sc.Steps(7);  // 0.1 s
        Check(std::fabs(part.boltBack - 0.03f) < 0.001f && let.handleLet && !let.racked && soon.boltBack == 0.0f, "T6e",
              "drawn 3 cm and let go: not racked, the bolt home in under 0.1 s (%.1f mm then)", soon.boltBack * 1000);
    }
    Start();
    {
        Scene sc;
        sc.f.locked = true;
        sc.Steps(2);
        const Result take = TakeHandle(sc, 0, kGun.travel);
        float at[3] = {kGun.handle[0] - 0.02f, kGun.handle[1], kGun.handle[2] - kGun.travel - 0.01f};
        sc.HandOnGun(0, at, 1.0f);
        const Result tug = sc.Steps(2);
        sc.HandOnGun(0, at, 0.0f);
        const Result let = sc.Step();
        Check(take.handleTaken && tug.handleHeld && let.handleLet && let.tugged && !let.racked, "T6f", "held open: the handle tugged 1 cm further and let go sends the bolt home");
        // Let go without a tug: nothing.
        sc.Steps(3);
        TakeHandle(sc, 0, kGun.travel);
        at[2] = kGun.handle[2] - kGun.travel;
        sc.HandOnGun(0, at, 0.0f);
        const Result plain = sc.Step();
        const Result stays = sc.Steps(10);
        Check(plain.handleLet && !plain.tugged && !plain.racked && std::fabs(stays.boltBack - kGun.travel) < 1e-5f, "T6g", "let go without a tug it stays held open");
    }
}

void T7() {
    Start();
    Scene sc;
    sc.f.locked = true;
    const Result open = sc.Steps(2);
    sc.f.locked = false;
    const Result one = sc.Step();
    const Result five = sc.Steps(5);
    Check(std::fabs(open.boltBack - kGun.travel) < 1e-6f && one.boltBack < kGun.travel && one.boltBack > 0.0f && five.boltBack == 0.0f && open.active, "T7",
          "the bolt drawn back while held open (%.0f mm), on its way a frame after the count says home (%.0f mm), home within 6 frames", open.boltBack * 1000, one.boltBack * 1000);
}

void T8() {
    Start();
    {
        Scene sc;
        const Result r = TakeShell(sc, 1);  // the right holds the gun
        Check(!r.took && !Holding(), "T8a", "the hand holding the gun takes nothing at the belly");
    }
    Start();
    {
        Scene sc;
        sc.f.gunHand = 0;
        const Result in = ToMouth(sc, 1);
        const float length = PathLength(kGun);
        float u = 0.0f, on[12];
        int loaded = 0;
        Result r;
        bool rides = true;
        for (int i = 0; i < 60; ++i) {
            u = std::fmin(u + 0.25f * kDt, length);
            ShellOnPath(kGun, u, on);
            sc.HandWithShell(1, on, 1.0f);
            r = sc.Step();
            loaded += r.loaded ? 1 : 0;
            if (r.lineShell) {
                // The glove on the gun holds the shell where it's drawn (the right's hold: the left's flipped).
                float gloveView[12], shellView[12], want[12], a[3], b[3];
                Compose(kGunPose, r.gloveOnGun, gloveView);
                float mirrored[12];
                std::memcpy(mirrored, shellposes::kShellInGlove, sizeof(mirrored));
                mirrored[1] = -mirrored[1], mirrored[2] = -mirrored[2], mirrored[3] = -mirrored[3], mirrored[4] = -mirrored[4], mirrored[8] = -mirrored[8];
                Compose(gloveView, mirrored, shellView);
                Compose(kGunPose, r.shellOnGun, want);
                Transform(shellView, kGun.noseOnBone, a);
                Transform(want, kGun.noseOnBone, b);
                rides = rides && Distance(a, b) < 1e-3f && r.side == 1;
            }
        }
        Check(in.entered && in.side == 1 && loaded == 1 && rides && !Holding(), "T8b",
              "the gun in the left hand: the right takes a shell and pushes it home (entered %d, loaded %d), its glove's hold the left's flipped", in.entered, loaded);
        const Result take = TakeHandle(sc, 1, 0.0f);
        float at[3] = {kGun.handle[0] - 0.02f, kGun.handle[1], kGun.handle[2] - kGun.travel};
        sc.HandOnGun(1, at, 1.0f);
        sc.Steps(3);
        sc.HandOnGun(1, at, 0.0f);
        const Result let = sc.Step();
        Check(take.handleTaken && take.side == 1 && let.racked, "T8c", "... and racks the handle");
    }
}

void T9() {
    Start();
    {
        Scene sc;
        TakeShell(sc, 0);
        sc.HandAtPoint(0, kAway, 1.0f);
        sc.Step();
        sc.f.active = false;
        const Result brief = sc.Steps(10);  // 0.14 s
        sc.f.active = true;
        const Result back = sc.Step();
        Check(!brief.letGo && back.handShell && Holding(), "T9a", "out of use for 0.14 s the shell is kept");
        sc.f.active = false;
        bool fell = false;
        Result r;
        for (int i = 0; i < 20; ++i) {
            r = sc.Step();
            fell = fell || (r.letGo && Finite(r.dropView, 12));
        }
        Check(fell && !Holding(), "T9b", "out of use for longer it falls");
    }
    Start();
    {
        Scene sc;
        TakeShell(sc, 0);
        sc.HandAtPoint(0, kAway, 1.0f);
        const Result seen = sc.Step();
        sc.f.hand[0].tracked = false;
        const Result unseen = sc.Steps(60);  // 0.83 s
        float a[3], b[3];
        Transform(seen.shellView, kGun.baseOnBone, a);
        Transform(unseen.shellView, kGun.baseOnBone, b);
        bool fell = false;
        for (int i = 0; i < 20; ++i)
            fell = fell || sc.Step().letGo;
        Check(unseen.handShell && Distance(a, b) < 1e-4f && fell && !Holding(), "T9c", "a hand unseen keeps its shell where it was for a second, then it falls");
    }
}

void T10() {
    Start();
    Scene sc;
    TakeShell(sc, 0);
    sc.f.hand[0].glove[3] = std::nanf("");
    Result r = sc.Steps(3);
    bool finite = Finite(r.shellView, 12) && Finite(r.gloveOnGun, 12) && Finite(&r.boltBack, 1) && Finite(r.shellOnGun, 12) && Finite(r.dropView, 12);
    sc.HandAtPoint(0, kAway, 1.0f);
    sc.f.gunPose[5] = std::nanf("");
    r = sc.Steps(3);
    finite = finite && Finite(r.shellView, 12) && Finite(r.gloveOnGun, 12) && Finite(&r.boltBack, 1) && !r.entered && !r.portDrop && !r.released && !r.handleTaken;
    std::memcpy(sc.f.gunPose, kGunPose, sizeof(kGunPose));
    sc.f.dt = std::nanf("");
    r = sc.Steps(3);
    finite = finite && Finite(r.shellView, 12) && Finite(&r.boltBack, 1) && Finite(&r.gloveBlend, 1) && Finite(&r.fingersShare, 1);
    Check(finite && Holding(), "T10", "a glove, the gun's pose or the frame's length not finite: nothing not finite comes out, the shell stays in the hand");
}

// The shell's bone on the gun u along the way in; under 0: that far short of the mouth, back down the port's line (the way's first stretch).
void OnWay(float u, float* out) {
    ShellOnPath(kGun, u, out);
    if (u < 0.0f) {
        const float l = Distance(kGun.keyBase[0], kGun.keyBase[1]);
        for (int i = 0; i < 3; ++i)
            out[i * 4 + 3] += (kGun.keyBase[1][i] - kGun.keyBase[0][i]) / l * u;
    }
}

// hands.cpp's scripted left hand "shelltest 1" at c seconds of its 7 s round: the shell it holds on the gun, its squeeze, the belly forced.
void TestHand(float c, float* shellOn, float& squeeze, bool& belly) {
    auto ease = [](float from, float to, float now) {
        const float s = std::fmin(std::fmax((now - from) / (to - from), 0.0f), 1.0f);
        return s * s * (3.0f - 2.0f * s);
    };
    float start[12], at[12];
    ShellOnPath(kGun, 0.0f, start);
    const float length = PathLength(kGun);
    belly = false;
    squeeze = 0.0f;
    if (c < 1.0f) {
        Shifted(start, 0.10f, -0.25f, -0.25f, shellOn);
        belly = true;
        squeeze = c > 0.5f ? 1.0f : 0.0f;
    } else if (c < 2.5f) {
        const float s = ease(1.0f, 2.5f, c);
        Shifted(start, 0.10f * (1.0f - s), -0.25f + 0.25f * s, -0.25f * (1.0f - s), shellOn);
        squeeze = 1.0f;
    } else if (c < 3.0f) {
        Shifted(start, 0.0f, 0.0f, 0.0f, shellOn);
        squeeze = 1.0f;
    } else if (c < 4.5f) {
        ShellOnPath(kGun, length * ease(3.0f, 4.3f, c), at);
        Shifted(at, 0.0f, 0.0f, 0.0f, shellOn);
        squeeze = 1.0f;
    } else {
        Shifted(start, 0.12f, -0.20f, -0.10f, shellOn);
    }
}

void T11() {
    // The test hand's round, twice over (14 s at 72 Hz).
    Start();
    {
        Scene sc;
        int took = 0, entered = 0, pulledOut = 0, loaded = 0, fell = 0;
        float enteredAt = -1.0f, outAt = -1.0f, loadedAt = -1.0f, clock = 0.0f;
        for (int i = 0; i < 14 * 72; ++i) {
            clock = std::fmod(clock + kDt, 7.0f);
            float on[12], squeeze = 0.0f;
            bool belly = false;
            TestHand(clock, on, squeeze, belly);
            sc.HandWithShell(0, on, squeeze);
            sc.f.hand[0].forceBelly = belly;
            const Result r = sc.Step();
            took += r.took, entered += r.entered, pulledOut += r.pulledOut, loaded += r.loaded, fell += r.letGo;
            if (r.entered && enteredAt < 0.0f)
                enteredAt = clock;
            if (r.pulledOut && outAt < 0.0f)
                outAt = clock;
            if (r.loaded && loadedAt < 0.0f)
                loadedAt = clock;
        }
        Check(took == 2 && entered == 2 && pulledOut == 0 && loaded == 2 && fell == 0, "T11a",
              "the test hand's path (\"shelltest 1\"), two rounds: %d shells taken, %d onto the way (the first at %.2f s), %d pulled out (at %.3f s), %d loaded (the first at %.2f s), "
              "%d fell",
              took, entered, enteredAt, pulledOut, outAt, loaded, loadedAt, fell);
    }
    // A hand rising along the port's line from 6 cm short of the mouth at 0.2 m/s, wobbling (4 mm across, 3 mm up and down the line, 3 mm fore and aft),
    // then on up the way.
    Start();
    {
        Scene sc;
        TakeShell(sc, 0);
        const float length = PathLength(kGun);
        int entered = 0, pulledOut = 0, loaded = 0;
        float enteredShort = 0.0f, worstOff = 0.0f, t = 0.0f, worstStep = 0.0f, worstTurn = 0.0f;
        for (int i = 0; i < 4 * 72 && !loaded; ++i) {
            t += kDt;
            const float u = std::fmin(-0.06f + 0.2f * t + 0.003f * std::sin(t * 31.0f), length);
            float at[12], hand[12];
            OnWay(u, at);
            Shifted(at, 0.004f * std::sin(t * 23.0f), 0.0f, 0.003f * std::sin(t * 17.0f + 1.0f), hand);
            sc.HandWithShell(0, hand, 1.0f);
            const Result r = sc.Step();
            if (r.entered && !entered)
                enteredShort = -u;
            entered += r.entered, pulledOut += r.pulledOut, loaded += r.loaded;
            worstStep = std::fmax(worstStep, r.gloveStep), worstTurn = std::fmax(worstTurn, r.gloveStepTurn);
            if (r.lineShell && !r.caught && u < 0.0f) {  // short of the mouth: where the hand has it
                float want[3], got[3];
                Transform(hand, kGun.baseOnBone, want);
                Transform(r.shellOnGun, kGun.baseOnBone, got);
                worstOff = std::fmax(worstOff, Distance(want, got));
            }
        }
        Check(entered == 1 && pulledOut == 0 && loaded == 1 && !Holding(), "T11b",
              "a hand rising along the port's line from 6 cm short, wobbling, then up the way: onto it %d time(s) (%.1f cm short of the mouth), pulled out %d, loaded %d", entered,
              enteredShort * 100, pulledOut, loaded);
        if (g_forgiving)  // (on purpose: the forgiving catch takes it up to 5 cm under the opening and draws it onto the way at the mouth, gently)
            Check(enteredShort > 0.04f && pulledOut == 0 && worstStep <= 0.0101f && worstTurn <= 13.1f, "T11c",
                  "short of the mouth the shell is drawn onto the way at the mouth from %.1f cm short (%.1f mm from where the hand has it at the most), gently: its glove's "
                  "step beyond the hand's at most %.1f mm and %.1f degrees a frame",
                  enteredShort * 100, worstOff * 1000, worstStep * 1000, worstTurn);
        else
            Check(enteredShort > 0.015f && pulledOut == 0 && worstOff < 0.006f, "T11c",
                  "short of the mouth the shell is where the hand has it down the port's line (%.1f mm off at the worst; no magnet)", worstOff * 1000);
    }
    // Onto the way 2.5 cm short of the mouth and held still there; from on the way drawn back 3 cm short of the mouth, then 5 cm.
    Start();
    {
        Scene sc;
        TakeShell(sc, 0);
        float at[12];
        OnWay(-0.10f, at);
        sc.HandWithShell(0, at, 1.0f);
        sc.Step();
        OnWay(-0.025f, at);
        sc.HandWithShell(0, at, 1.0f);
        const Result in = sc.Step();
        bool out = false;
        Result still;
        for (int i = 0; i < 36; ++i) {
            still = sc.Step();
            out = out || still.pulledOut;
        }
        float want[3], got[3];
        Transform(at, kGun.baseOnBone, want);
        Transform(still.shellOnGun, kGun.baseOnBone, got);
        if (g_forgiving) {
            // (On purpose: drawn onto the way at the mouth, 2.5 cm on from the hand, and pushed on from there; drawn back down the port's line smoothly
            // from 1.5 cm up it (no jump of the hand: the forgiving catch leaves those out), still on 4 cm back, out past 6 cm.)
            float mouth[12], mouthBase[3];
            ShellOnPath(kGun, 0.0f, mouth);
            Transform(mouth, kGun.baseOnBone, mouthBase);
            Check(in.entered && !out && still.lineShell && !still.handShell && Distance(mouthBase, got) < 0.001f && std::fabs(Distance(want, got) - 0.025f) < 0.001f,
                  "T11d", "its nose 2.5 cm short of the mouth: onto the way (%d), held still there half a second it stays on (pulled out %d), drawn at the mouth (%.1f mm off it, "
                  "%.1f mm from the hand)", in.entered, out, Distance(mouthBase, got) * 1000, Distance(want, got) * 1000);
            bool early = false;
            float u = -0.025f;
            for (; u < -0.0101f; u += 0.0025f) {
                OnWay(u, at);
                sc.HandWithShell(0, at, 1.0f);
                early = sc.Step().pulledOut || early;
            }
            float outAt = -1.0f;
            Result last;
            for (; u > -0.12f && outAt < 0.0f; u -= 0.005f) {
                OnWay(u, at);
                sc.HandWithShell(0, at, 1.0f);
                last = sc.Step();
                if (last.pulledOut)
                    outAt = -0.01f - u;
                else if (-0.01f - u <= 0.04f + 1e-4f)
                    early = early || !last.lineShell;
            }
            Check(!early && outAt >= 0.06f && outAt <= 0.08f && last.handShell && !last.lineShell && last.outWhy == 1 && Holding(), "T11e",
                  "drawn back down the port's line from 1.5 cm up the way: 4 cm back it's still on (%d), out into the hand %.1f cm back (pulled back, %d)", !early,
                  outAt * 100, last.outWhy);
            return;
        }
        Check(in.entered && !out && still.lineShell && !still.handShell && Distance(want, got) < 0.001f, "T11d",
              "its nose 2.5 cm short of the mouth: onto the way (%d), held still there half a second it stays on (pulled out %d), drawn where the hand has it (%.1f mm off)",
              in.entered, out, Distance(want, got) * 1000);
        OnWay(0.02f, at);
        sc.HandWithShell(0, at, 1.0f);
        sc.Steps(3);
        bool early = false;
        for (float u = 0.02f; u > -0.03f; u -= 0.005f) {
            OnWay(u, at);
            sc.HandWithShell(0, at, 1.0f);
            early = early || sc.Step().pulledOut;
        }
        OnWay(-0.03f, at);
        sc.HandWithShell(0, at, 1.0f);
        const Result back3 = sc.Steps(5);
        early = early || back3.pulledOut || !back3.lineShell;
        Result back5;
        bool pulled = false;
        for (float u = -0.03f; u > -0.0501f; u -= 0.005f) {
            OnWay(u, at);
            sc.HandWithShell(0, at, 1.0f);
            back5 = sc.Step();
            pulled = pulled || back5.pulledOut;
        }
        Check(!early && pulled && back5.handShell && !back5.lineShell && Holding(), "T11e",
              "drawn back down the port's line from 2 cm up the way: 3 cm short of the mouth it's still on (%d), 5 cm short it's out, in the hand (%d)", !early, pulled);
    }
}

// ---- T12: the 870's own catch (r870rows.h kShells, after the owner's first try, 2026-12-03: "a little hard getting [the shells] in") ----
// A shell's bone on the gun with its nose at `nose`, tilted `tilt` degrees up from the gun's z (about x, as the way tilts it), then turned `yaw` about y.
void ShellWithNose(const Gun& gun, const float* nose, float tilt, float yaw, float* out) {
    const float t = tilt * 3.14159265f / 180.0f, y = yaw * 3.14159265f / 180.0f;
    const float rx[12] = {1, 0, 0, 0, 0, std::cos(t), std::sin(t), 0, 0, -std::sin(t), std::cos(t), 0};
    const float ry[12] = {std::cos(y), 0, std::sin(y), 0, 0, 1, 0, 0, -std::sin(y), 0, std::cos(y), 0};
    Compose(ry, rx, out);
    float at[3];
    Transform(out, gun.noseOnBone, at);
    out[3] = nose[0] - at[0], out[7] = nose[1] - at[1], out[11] = nose[2] - at[2];
}
// A shell taken, carried from 10 cm under and 3 cm behind to its place `on`, held there `frames` frames: whether it went onto the way.
bool Enters(Scene& sc, const float* on, int frames) {
    TakeShell(sc, 0);
    float below[12];
    Shifted(on, 0.0f, -0.10f, -0.03f, below);
    sc.HandWithShell(0, below, 1.0f);
    bool entered = sc.Step().entered;
    for (int i = 0; i < frames; ++i) {
        sc.HandWithShell(0, on, 1.0f);
        entered = sc.Step().entered || entered;
    }
    return entered;
}
void T12() {
    const Gun& gun = r870rows::kShells;
    Gun plain = gun;  // the 870 with the first build's catch (the M1014's numbers: none of its own)
    plain.enterReach = plain.enterCos = plain.catchAt = plain.finish = 0.0f;
    float mouth[12], mouthNose[3], port[12], portNose[3];
    ShellOnPath(gun, 0.0f, mouth);
    Transform(mouth, gun.noseOnBone, mouthNose);
    ShellInPort(gun, port);
    Transform(port, gun.noseOnBone, portNose);
    const float wayTilt = 28.1f;  // the way at the mouth (r870rows.h keyTilt[0])
    // (a) Forgiving: a shell held straight up (62 degrees off the way), its nose 4 cm under the mouth; one 70 degrees off with its nose at the mouth.
    const float under[3] = {mouthNose[0], mouthNose[1] - 0.04f, mouthNose[2]};
    float upright[12], steep[12];
    ShellWithNose(gun, under, 90.0f, 0.0f, upright);
    ShellWithNose(gun, mouthNose, wayTilt + 70.0f, 0.0f, steep);
    bool own[2], first[2];
    {
        Start();
        Scene sc;
        sc.f.gun = &gun;
        own[0] = Enters(sc, upright, 3);
        Start();
        Scene sc2;
        sc2.f.gun = &gun;
        own[1] = Enters(sc2, steep, 3);
        Start();
        Scene sc3;
        sc3.f.gun = &plain;
        first[0] = Enters(sc3, upright, 3);
        Start();
        Scene sc4;
        sc4.f.gun = &plain;
        first[1] = Enters(sc4, steep, 3);
    }
    Check(own[0] && own[1] && !first[0] && !first[1], "T12a",
          "the 870's catch: a shell held straight up (62 degrees off the way) with its nose 4 cm under the mouth goes in (%d), one 70 degrees off at the mouth (%d); "
          "the first build's catch takes neither (%d, %d)",
          own[0], own[1], first[0], first[1]);
    // (b) Nowhere near: its nose 6 cm under the mouth; a shell lying at the ejection port (the action closed: its nose 4.4 cm from the mouth, over the
    // receiver); at the mouth across the gun, or turned 85 degrees about the gun's up from the way (73 from it, 62 to the side); the wrong way round.
    const float far[3] = {mouthNose[0], mouthNose[1] - 0.06f, mouthNose[2]};
    float farShell[12], across[12], aside[12], backward[12];
    ShellWithNose(gun, far, 90.0f, 0.0f, farShell);
    ShellWithNose(gun, mouthNose, 0.0f, 90.0f, across);
    ShellWithNose(gun, mouthNose, wayTilt, 85.0f, aside);
    ShellWithNose(gun, mouthNose, wayTilt + 180.0f, 0.0f, backward);
    const float* none[5] = {farShell, port, across, aside, backward};
    bool took[5];
    for (int k = 0; k < 5; ++k) {
        Start();
        Scene sc;
        sc.f.gun = &gun;
        took[k] = Enters(sc, none[k], 5);
    }
    Check(!took[0] && !took[1] && !took[2] && !took[3] && !took[4], "T12b",
          "nowhere near the port it never goes in: its nose 6 cm under the mouth (%d), lying at the ejection port with the action closed (its nose %.1f cm from the "
          "mouth, over the receiver: %d), across the gun at the mouth (%d), turned 85 degrees aside there (%d), the wrong way round there (%d)",
          took[0], Distance(portNose, mouthNose) * 100, took[1], took[2], took[3], took[4]);
    // (c) Quick: the upright shell caught 4 cm under the mouth, held still half a second (no magnet: it stays at the mouth), then pushed straight up at
    // 0.3 m/s: caught and home by itself, counted once.
    Start();
    {
        Scene sc;
        sc.f.gun = &gun;
        Enters(sc, upright, 1);
        Result still;
        bool early = false;
        for (int i = 0; i < 36; ++i) {
            sc.HandWithShell(0, upright, 1.0f);
            still = sc.Step();
            early = early || still.caught || still.loaded || still.pulledOut;
        }
        float atMouth[3], got[3];
        Transform(mouth, gun.baseOnBone, atMouth);
        Transform(still.shellOnGun, gun.baseOnBone, got);
        int caughtAt = -1, loadedAt = -1, loads = 0;
        float risen = 0.0f;
        for (int i = 0; i < 72 && loads == 0; ++i) {
            float on[12];
            if (caughtAt < 0)
                risen += 0.3f * kDt;
            Shifted(upright, 0.0f, risen, 0.0f, on);
            sc.HandWithShell(0, on, 1.0f);
            const Result r = sc.Step();
            if (r.caught && caughtAt < 0)
                caughtAt = i;
            if (r.loaded)
                ++loads, loadedAt = i;
        }
        Check(still.lineShell && !early && Distance(atMouth, got) < 0.001f && caughtAt >= 0 && loads == 1 && (loadedAt + 1) * kDt <= 0.26f && !Holding(), "T12c",
              "caught 4 cm under the mouth it's drawn at the mouth and held still there half a second it stays (%.1f mm off; nothing more: %d); pushed straight "
              "up at 0.3 m/s it's caught after the hand rose %.1f cm (%.2f s) and home by itself %.2f s after the push began, counted once (%d)",
              Distance(atMouth, got) * 1000, !early, risen * 100, (caughtAt + 1) * kDt, (loadedAt + 1) * kDt, loads);
    }
    // (d) The game's pace: a shell held as the way lies, from the mouth pushed along the way at 0.3 m/s: home 0.12 to 0.13 s in the game's own reload;
    // the 870's catch against the first build's.
    float home[2] = {};
    for (int k = 0; k < 2; ++k) {
        Start();
        Scene sc;
        sc.f.gun = k == 0 ? &gun : &plain;
        Enters(sc, mouth, 1);
        const float length = PathLength(gun);
        float u = 0.0f;
        for (int i = 0; i < 72 && home[k] == 0.0f; ++i) {
            u = std::fmin(u + 0.3f * kDt, length);
            float on[12];
            ShellOnPath(gun, u, on);
            sc.HandWithShell(0, on, 1.0f);
            if (sc.Step().loaded)
                home[k] = (i + 1) * kDt;
        }
    }
    Check(home[0] > 0.0f && home[1] > 0.0f && home[0] <= 0.19f && home[0] < home[1] - 0.06f, "T12d",
          "from the mouth pushed along the way at 0.3 m/s: home in %.2f s with the 870's catch, %.2f with the first build's (the game's own: 0.12 to 0.13)", home[0],
          home[1]);
    // (e) Pulled straight down from the mouth (the port's line 35 degrees up from the bore: 0.58 of it back along the line, 0.82 across): still on 6 cm
    // down, out by 8 cm (7.3: 6 cm across), into the hand; straight back to the mouth not in again; taken 9 cm away and back, in.
    Start();
    {
        Scene sc;
        sc.f.gun = &gun;
        Enters(sc, mouth, 1);
        bool early = false, out = false;
        Result r;
        for (int i = 1; i <= 16 && !out; ++i) {
            float on[12];
            Shifted(mouth, 0.0f, -0.005f * static_cast<float>(i), 0.0f, on);
            sc.HandWithShell(0, on, 1.0f);
            r = sc.Step();
            if (i <= 12)
                early = early || r.pulledOut || !r.lineShell;
            out = out || r.pulledOut;
        }
        const bool inHand = r.handShell && !r.lineShell && Holding();
        sc.HandWithShell(0, mouth, 1.0f);
        const Result again = sc.Steps(4);
        float away[12];
        Shifted(mouth, 0.0f, -0.09f, 0.0f, away);
        sc.HandWithShell(0, away, 1.0f);
        sc.Step();
        sc.HandWithShell(0, mouth, 1.0f);
        const Result back = sc.Step();
        Check(!early && out && inHand && !again.lineShell && back.entered, "T12e",
              "pulled straight down from the mouth: still on 6 cm down (%d), out by 8 cm into the hand (%d, %d); straight back not in again (%d); taken 9 cm away "
              "and back, in (%d)",
              !early, out, inHand, !again.lineShell, back.entered);
    }
    // (f) Never home without a push (the review of 2026-12-03: places up the way are inside the receiver, and were caught from 4.4 cm off them, past
    // the catch: home by themselves). Held still a second beside the receiver's left and right walls (2.7 cm out, level, nose forward), and under the
    // front of the port (2 and 3 cm under the receiver, 2 and 3 cm ahead of the port, 20 degrees up): never caught, never home. Held still with its
    // nose in the port 2 cm up the way: on the way 1 cm up (1 cm short of the catch), still there a second later; pushed on along the way, caught after
    // the hand's 1 cm, home.
    const float stillAt[4][3] = {{0.045f, 0.070f, 0.500f}, {-0.045f, 0.070f, 0.500f}, {0.001f, 0.040f, 0.507f}, {0.001f, 0.030f, 0.516f}};
    const float stillTilt[4] = {0.0f, 0.0f, 20.0f, 20.0f};
    bool homeless[4] = {};
    for (int k = 0; k < 4; ++k) {
        Start();
        Scene sc;
        sc.f.gun = &gun;
        float on[12];
        ShellWithNose(gun, stillAt[k], stillTilt[k], 0.0f, on);
        Enters(sc, on, 1);
        bool moved = false;
        for (int i = 0; i < 72; ++i) {
            sc.HandWithShell(0, on, 1.0f);
            const Result r = sc.Step();
            moved = moved || r.caught || r.loaded;
        }
        homeless[k] = !moved && Holding();
    }
    bool inPort = false, stays = false;
    float drawnU = -1.0f, pushed = 0.0f;
    int loads = 0;
    {
        Start();
        Scene sc;
        sc.f.gun = &gun;
        float in2[12];
        ShellOnPath(gun, 0.02f, in2);
        inPort = Enters(sc, in2, 1);
        Result r;
        bool moved = false;
        for (int i = 0; i < 72; ++i) {
            sc.HandWithShell(0, in2, 1.0f);
            r = sc.Step();
            moved = moved || r.caught || r.loaded;
        }
        stays = r.lineShell && !moved;
        // (Where it's drawn on the way: the way's place nearest its base.)
        float base[3], best = 1e9f;
        Transform(r.shellOnGun, gun.baseOnBone, base);
        for (int n = 0; n <= 300; ++n) {
            float at[12], b[3];
            ShellOnPath(gun, 0.0001f * static_cast<float>(n), at);
            Transform(at, gun.baseOnBone, b);
            if (const float d = Distance(b, base); d < best)
                best = d, drawnU = 0.0001f * static_cast<float>(n);
        }
        bool caught = false;
        for (int i = 0; i < 72 && loads == 0; ++i) {
            if (!caught)
                pushed += 0.3f * kDt;
            float on[12];
            ShellOnPath(gun, 0.02f + pushed, on);
            sc.HandWithShell(0, on, 1.0f);
            const Result p = sc.Step();
            caught = caught || p.caught;
            loads += p.loaded;
        }
    }
    Check(homeless[0] && homeless[1] && homeless[2] && homeless[3] && inPort && stays && std::fabs(drawnU - 0.01f) < 0.0015f && loads == 1 &&
              pushed > 0.008f && pushed < 0.0135f,
          "T12f",
          "never home without a push: held still a second beside the receiver's left wall (%d) and right wall (%d), under the front of the port 2 cm (%d) "
          "and 3 cm (%d) under the receiver: never caught; held still with its nose in the port 2 cm up the way: on (%d) and drawn %.1f cm up, still there "
          "a second later (%d); pushed on, caught after %.1f cm and home (%d)",
          homeless[0], homeless[1], homeless[2], homeless[3], inPort, drawnU * 100, stays, pushed * 100, loads);
    // (g) The action open on an empty chamber (the ejection port takes a shell): a shell held level at the receiver's right side under the ejection port
    // is never the loading port's (it was, at its mouth 4 cm off, the tube's instead of the chamber's); with the action closed it still is; one held
    // from the gun's left as the game's own hand brings it is the loading port's with the action open too.
    const float portSide[3] = {-0.035f, 0.060f, 0.492f};
    const float leftSide[3] = {mouthNose[0] + 0.03f, mouthNose[1] - 0.01f, mouthNose[2] - 0.01f};
    float portShell[12], leftShell[12];
    ShellWithNose(gun, portSide, 0.0f, 0.0f, portShell);
    ShellWithNose(gun, leftSide, wayTilt, 0.0f, leftShell);
    bool openTook = true, closedTook = false, leftTook = false;
    {
        Start();
        Scene sc;
        sc.f.gun = &gun;
        sc.f.portOpen = true;
        openTook = Enters(sc, portShell, 5);
        Start();
        Scene sc2;
        sc2.f.gun = &gun;
        closedTook = Enters(sc2, portShell, 5);
        Start();
        Scene sc3;
        sc3.f.gun = &gun;
        sc3.f.portOpen = true;
        leftTook = Enters(sc3, leftShell, 5);
    }
    Check(!openTook && closedTook && leftTook, "T12g",
          "the action open on an empty chamber: a shell held level at the receiver's right side under the ejection port is not the loading port's (%d); "
          "with the action closed it is (%d); one held from the gun's left is, the action open (%d)",
          openTook, closedTook, leftTook);
}


// ---- T13 (the 870 MCS) and T14 (the M1014): the forgiving catch (Gun::port, Frame::forgiving: weapon.txt shellcatch, on by default; the owner,
// 2026-12-09: "The shotgun needs to be easier to reload. I kind of miss the mark sometimes": 51 shells taken, 39 home, 16 pulled back out, 10 fell) ----
const float kWristBind[3] = {0.568f, 1.155f, 0.186f};  // the left glove's wrist (bind space): 7 cm behind the hand's middle
void MouthOf(const Gun& gun, float* m) {
    float on[12];
    ShellOnPath(gun, 0.0f, on);
    Transform(on, gun.noseOnBone, m);
}
void WayOf(const Gun& gun, float* w) {
    const float l = Distance(gun.keyBase[0], gun.keyBase[1]);
    for (int i = 0; i < 3; ++i)
        w[i] = (gun.keyBase[1][i] - gun.keyBase[0][i]) / l;
}
void ToGunOf(float* toGun) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            toGun[i * 4 + j] = kGunPose[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        toGun[i * 4 + 3] = -(toGun[i * 4] * kGunPose[3] + toGun[i * 4 + 1] * kGunPose[7] + toGun[i * 4 + 2] * kGunPose[11]);
}
// The hand with the shell at `on` (the gun's frame), the whole hand turned `deg` about the gun's axis `ax` through a point of the glove (bind space),
// then moved by `shift` (the gun's frame).
void HandTurned(Scene& sc, int s, const float* on, int ax, float deg, const float* pivotBind, const float* shift, float squeeze) {
    float view[12], glove[12], pivot[3];
    Compose(kGunPose, on, view);
    GloveFor(s, view, glove);
    const float bind[3] = {s == 1 ? -pivotBind[0] : pivotBind[0], pivotBind[1], pivotBind[2]};
    Transform(glove, bind, pivot);
    const float a = deg * 3.14159265f / 180.0f, c = std::cos(a), sn = std::sin(a);
    float r[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};  // about the gun's axis, on the gun's frame
    const int i1 = (ax + 1) % 3, i2 = (ax + 2) % 3;
    r[i1 * 4 + i1] = c, r[i1 * 4 + i2] = -sn, r[i2 * 4 + i1] = sn, r[i2 * 4 + i2] = c;
    float gunInv[12], rv[12], tmp[12];
    ToGunOf(gunInv);
    Compose(kGunPose, r, tmp);
    Compose(tmp, gunInv, rv);  // the turn in the view
    rv[3] = rv[7] = rv[11] = 0.0f;
    const float shiftView[3] = {kGunPose[0] * shift[0] + kGunPose[1] * shift[1] + kGunPose[2] * shift[2],
                                kGunPose[4] * shift[0] + kGunPose[5] * shift[1] + kGunPose[6] * shift[2],
                                kGunPose[8] * shift[0] + kGunPose[9] * shift[1] + kGunPose[10] * shift[2]};
    float moved[12], at[3];
    Compose(rv, glove, moved);
    Transform(rv, pivot, at);
    for (int i = 0; i < 3; ++i)
        moved[i * 4 + 3] += pivot[i] - at[i] + shiftView[i];
    HandIn& h = sc.f.hand[s];
    std::memcpy(h.glove, moved, sizeof(moved));
    h.tracked = true;
    h.squeeze = squeeze;
    const float mid[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
    Transform(moved, mid, h.gripRoom);
    h.touches = 0;
}
// A fresh scene on the gun with the forgiving catch, a shell taken by hand s (the other holds the gun).
struct FScene {
    Scene sc;
    explicit FScene(const Gun& gun, int s = 0) {
        Start();
        sc.f.gun = &gun;
        sc.f.forgiving = true;
        sc.f.gunHand = s == 0 ? 1 : 0;
        TakeShell(sc, s);
    }
};
// A shell carried in one frame from 12 cm under and 3 cm behind to `on` and held there `frames` frames.
struct Try {
    bool entered = false, caught = false, loaded = false, pulled = false, knocked = false;
    int at = -1;
    Result first, last;
};
Try HoldAt(Scene& sc, int s, const float* on, int frames) {
    Try t;
    float far[12];
    Shifted(on, 0.0f, -0.12f, -0.03f, far);
    sc.HandWithShell(s, far, 1.0f);
    sc.Step();
    for (int i = 0; i < frames; ++i) {
        sc.HandWithShell(s, on, 1.0f);
        const Result r = sc.Step();
        if (r.entered && !t.entered)
            t.entered = true, t.at = i, t.first = r;
        t.caught = t.caught || r.caught, t.loaded = t.loaded || r.loaded, t.pulled = t.pulled || r.pulledOut, t.knocked = t.knocked || r.fullKnock;
        t.last = r;
    }
    return t;
}
// The drawn shell's middle and turn, frame to frame: the most it moved in a frame (m, degrees).
struct Steps {
    bool have = false;
    float last[12] = {};
    float most = 0.0f, mostTurn = 0.0f;
    void See(const Gun& gun, const Result& r) {
        float on[12];
        if (r.lineShell) {
            std::memcpy(on, r.shellOnGun, sizeof(on));
        } else if (r.handShell) {
            float toGun[12];
            ToGunOf(toGun);
            Compose(toGun, r.shellView, on);
        } else {
            have = false;
            return;
        }
        SeePose(gun, on);
    }
    void SeePose(const Gun& gun, const float* on) {
        const float mid[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f,
                              (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
        if (have) {
            float a[3], b[3];
            Transform(last, mid, a);
            Transform(on, mid, b);
            most = std::fmax(most, Distance(a, b));
            float tr = 0.0f;
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    tr += last[i * 4 + j] * on[i * 4 + j];
            mostTurn = std::fmax(mostTurn, std::acos(std::fmin(std::fmax((tr - 1.0f) * 0.5f, -1.0f), 1.0f)) * 180.0f / 3.14159265f);
        }
        std::memcpy(last, on, sizeof(last));
        have = true;
    }
};

// The shell's bone on the gun u along the way (under 0: back down the port's line from the mouth), any gun.
void OnWayOf(const Gun& gun, float u, float* out) {
    ShellOnPath(gun, u, out);
    if (u < 0.0f) {
        float w[3];
        WayOf(gun, w);
        out[3] += w[0] * u, out[7] += w[1] * u, out[11] += w[2] * u;
    }
}
// Where a drawn shell is along the way (its base's nearest, 0.25 mm steps from 6 cm short of the mouth), and how far off it.
float UOf(const Gun& gun, const float* on, float& off) {
    float base[3];
    Transform(on, gun.baseOnBone, base);
    const float length = PathLength(gun);
    float best = 0.0f;
    off = 1e9f;
    for (float u = -0.06f; u <= length + 1e-4f; u += 0.00025f) {
        float at[12], b[3];
        OnWayOf(gun, u, at);
        Transform(at, gun.baseOnBone, b);
        if (const float d = Distance(b, base); d < off)
            off = d, best = u;
    }
    return best;
}
// The glove as drawn against the hand's own (tracked) glove: their middles apart on the gun (m), the drawn glove on the hand's shell (blend 1) or none.
float GlueOf(const Scene& sc, const Result& r, int s) {
    if (r.gloveBlend < 0.999f || r.side != s)
        return 0.0f;
    float toGun[12], tracked[12], a[3], b[3];
    ToGunOf(toGun);
    Compose(toGun, sc.f.hand[s].glove, tracked);
    const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
    Transform(r.gloveOnGun, bind, a);
    Transform(tracked, bind, b);
    return Distance(a, b);
}
void RowNow(const char* name, const char* letter) {
    std::snprintf(g_rowNow, sizeof(g_rowNow), "%s%s", name, letter);
}

// A shell rolled about its own line, through its base.
void Rolled(const Gun& gun, const float* on, float deg, float* out) {
    const float a = deg * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
    const float* b = gun.baseOnBone;
    const float turn[12] = {c, -s, 0, b[0] - c * b[0] + s * b[1], s, c, 0, b[1] - s * b[0] - c * b[1], 0, 0, 1, 0};
    Compose(on, turn, out);
}
// (With the gun's own hand on its shell told, g_ownHold: a shell HandWithShell puts `on` the gun is in that hand rolled about its line as the game's hand
// has it there, so it's drawn so.)
void TForgiving(const Gun& gun, const char* name, bool pump) {
    const OwnHold* const own = g_ownHold && g_ownHold->gun == &gun ? g_ownHold : nullptr;
    const Gun::Port& p = gun.port;
    float mouth[3], way[3];
    MouthOf(gun, mouth);
    WayOf(gun, way);
    const float tilt0 = gun.keyTilt[0], midX = (p.x0 + p.x1) * 0.5f, midZ = (p.z0 + p.z1) * 0.5f;
    char row[16];
    auto nose = [&](float x, float y, float z, float tilt, float yaw, float* on) {
        const float n[3] = {x, y, z};
        ShellWithNose(gun, n, tilt, yaw, on);
    };
    g_measure = true;
    // (a) In: places and turns a hand may bring a shell to.
    RowNow(name, "a");
    {
        struct Case { const char* what; float x, y, z, tilt, yaw; bool way = false; };
        float upIn[12], upNose[3];  // the way's own shell 1 cm up it: its nose up in the port
        ShellOnPath(gun, 0.01f, upIn);
        Transform(upIn, gun.noseOnBone, upNose);
        const Case cases[] = {
            {"at the mouth, as the way lies", mouth[0], mouth[1], mouth[2], tilt0, 0.0f},
            {"4.5 cm under the mouth, held straight up", mouth[0], p.y - 0.045f, mouth[2], 90.0f, 0.0f},
            {"4.5 cm under the opening's middle, level", midX, p.y - 0.045f, midZ, 0.0f, 0.0f},
            {"2 cm under, 2.5 cm past its left side (under the wall), turned in 20", p.x1 + 0.025f, p.y - 0.02f, midZ, 30.0f, -20.0f},
            {"2 cm under, 2.5 cm past its right side, turned in 20", p.x0 - 0.025f, p.y - 0.02f, midZ, 30.0f, 20.0f},
            {"1 cm under, 1.4 cm behind its back edge, level", midX, p.y - 0.01f, p.z0 - 0.014f, 0.0f, 0.0f},
            {"1 cm under, 1.4 cm in front of its front edge, 45 up", midX, p.y - 0.01f, p.z1 + 0.014f, 45.0f, 0.0f},
            {"3 cm under, 70 off the way (or 5 past upright)", midX, p.y - 0.03f, midZ, std::fmin(tilt0 + 70.0f, 95.0f), 0.0f},
            {"2 cm under, 45 to the side", midX, p.y - 0.02f, midZ, 20.0f, 45.0f},
            {"at the underside 3 cm behind the mouth, 30 up", mouth[0], p.y + 0.002f, mouth[2] - 0.03f, 30.0f, 0.0f},
            // (The 870's way is 35 degrees up at the mouth, the M1014's 69: 20 nose down is 89 off the M1014's, past the catch's 75, as its first catch's
            // 60.)
            {pump ? "3 cm under the opening's middle, 20 nose down" : "3 cm under the opening's middle, 5 nose down (74 off its way)", midX, p.y - 0.03f, midZ,
             pump ? -20.0f : -5.0f, 0.0f},
            {"up in the port, 1 cm up the way, as it lies there", upNose[0], upNose[1], upNose[2], 0.0f, 0.0f, true},
        };
        int n = 0, in = 0;
        char failed[256] = "";
        for (const Case& k : cases) {
            FScene fs(gun);
            float on[12];
            if (k.way)
                std::memcpy(on, upIn, sizeof(on));
            else
                nose(k.x, k.y, k.z, k.tilt, k.yaw, on);
            const Try t = HoldAt(fs.sc, 0, on, 3);
            ++n;
            if (t.entered && t.at == 0)
                ++in;
            else if (!*failed)
                std::snprintf(failed, sizeof(failed), "; first refused: %s (%s)", k.what, t.last.at.why);
        }
        std::snprintf(row, sizeof(row), "%sa", name);
        Check(in == n, row, "taken onto the way at once from %d of %d places a hand brings a shell to (4.5 cm under, under the walls 2.5 cm past the "
              "opening's sides, before and behind it, 70 off the way, 45 to the side, 20 nose down, up in the port)%s", in, n, failed);
    }
    // (b) Never: absurd places, held a second.
    RowNow(name, "b");
    {
        struct Case { const char* what; float x, y, z, tilt, yaw; bool open; const char* why; };
        const Case cases[] = {
            {"beside the left wall, 1 cm over the underside", p.wall + 0.005f, p.y + 0.01f, midZ, 0.0f, 0.0f, false, "beside the receiver's wall"},
            {"beside the right wall at the underside", -p.wall - 0.006f, p.y + 0.002f, midZ, 20.0f, 0.0f, false, "beside the receiver's wall"},
            {"6 cm under, straight up", midX, p.y - 0.06f, midZ, 90.0f, 0.0f, false, "too far under the port"},
            {"under the trigger guard, 3 cm behind the port", midX, p.y - 0.02f, p.z0 - 0.03f, 20.0f, 0.0f, false, "too far behind the port"},
            {"under the tube, 3 cm in front of the port", midX, p.y - 0.01f, p.z1 + 0.03f, 20.0f, 0.0f, false, "too far in front of the port"},
            {"2 cm under, 40 nose down", midX, p.y - 0.02f, midZ, -40.0f, 0.0f, false, "nose down"},
            {"2 cm under, 20 past upright (its nose back toward the stock)", midX, p.y - 0.02f, midZ, 110.0f, 0.0f, false, "nose back toward the stock"},
            {"in the receiver, its line through the left wall", midX, p.y + 0.012f, midZ, 30.0f, -60.0f, false, ""},
            {"the wrong way round at the mouth", mouth[0], mouth[1], mouth[2], 180.0f, 0.0f, false, "nose back toward the stock"},
            {"5 cm over the underside (over the receiver)", midX, p.y + 0.05f, midZ, 0.0f, 0.0f, false, ""},
            {"1.1 cm up inside the opening's rear, 60 up (not up the port)", midX, p.y + 0.011f, p.z0 + 0.014f, 60.0f, 0.0f, false,
             "in the receiver, not up the port"},
            {"0.7 cm under its right side, the action open", mouth[0] - 0.025f, p.y - 0.007f, mouth[2] + 0.01f, 10.0f, 0.0f, true,
             "on the ejection port's side (the action open)"},
            {"across the gun under the port", midX, p.y - 0.01f, midZ, 0.0f, 90.0f, false, "turned too far to the side"},
        };
        int n = 0, never = 0;
        char failed[256] = "";
        for (const Case& k : cases) {
            FScene fs(gun);
            fs.sc.f.portOpen = k.open;
            float on[12];
            nose(k.x, k.y, k.z, k.tilt, k.yaw, on);
            const Try t = HoldAt(fs.sc, 0, on, 72);
            Near nr;
            const bool rule = Catches(gun, on, k.open, &nr);
            ++n;
            const bool ok = !t.entered && !t.loaded && !rule && (!*k.why || std::strcmp(nr.why, k.why) == 0) && !t.last.portDrop;
            if (ok)
                ++never;
            else if (!*failed)
                std::snprintf(failed, sizeof(failed), "; first wrong: %s (entered %d, why \"%s\")", k.what, t.entered ? 1 : 0, nr.why);
        }
        std::snprintf(row, sizeof(row), "%sb", name);
        Check(never == n, row, "never taken from %d of %d absurd places held a second, each with its reason (beside the walls, 6 cm under, under the trigger "
              "guard, under the tube, nose down, nose back, through the wall, the wrong way round, over the receiver, inside the opening's rear, the "
              "ejection port's side with the action open, across the gun)%s", never, n, failed);
    }
    // (c) The pull onto the way: 4 cm under the opening, held still a second.
    RowNow(name, "c");
    {
        FScene fs(gun);
        float on[12], far[12];
        nose(midX, p.y - 0.04f, midZ, 10.0f, 0.0f, on);
        Shifted(on, 0.0f, -0.12f, -0.03f, far);
        fs.sc.HandWithShell(0, far, 1.0f);
        fs.sc.Step();
        Steps st;
        bool entered = false, caught = false, glove1 = true, sameAtFirst = false, onWayAfter = false;
        for (int i = 0; i < 72; ++i) {
            fs.sc.HandWithShell(0, on, 1.0f);
            const Result r = fs.sc.Step();
            if (r.entered) {
                entered = true;
                float d = 0.0f, inHand[12];
                Rolled(gun, on, own ? own->roll[0] : 0.0f, inHand);
                for (int k = 0; k < 12; ++k)
                    d = std::fmax(d, std::fabs(r.shellOnGun[k] - inHand[k]));
                sameAtFirst = r.lineShell && d < 1e-4f;
            }
            if (entered) {
                st.See(gun, r);
                glove1 = glove1 && r.gloveBlend >= 0.999f;
            }
            caught = caught || r.caught;
            if (i == 71) {
                float w[12], level[12];
                ShellOnPath(gun, 0.0f, level);
                Rolled(gun, level, own ? own->roll[0] : 0.0f, w);
                float d = 0.0f;
                for (int k = 0; k < 12; ++k)
                    d = std::fmax(d, std::fabs(r.shellOnGun[k] - w[k]));
                onWayAfter = r.lineShell && d < 1e-3f;
            }
        }
        std::snprintf(row, sizeof(row), "%sc", name);
        Check(entered && sameAtFirst && glove1 && onWayAfter && !caught && st.most <= 0.0101f && st.mostTurn <= 13.1f, row,
              "4 cm under the opening, held still: on the way (%d), drawn where the hand has it at first (%d), the glove on it from the first frame (%d), "
              "pulled to the mouth (%d), never home without a push (%d): at most %.2f cm and %.1f degrees a frame",
              entered ? 1 : 0, sameAtFirst ? 1 : 0, glove1 ? 1 : 0, onWayAfter ? 1 : 0, caught ? 0 : 1, st.most * 100.0f, st.mostTurn);
    }
    // (d) Pushed 2.5 cm up the port's line from there: caught and home.
    RowNow(name, "d");
    {
        FScene fs(gun);
        float on[12];
        nose(midX, p.y - 0.04f, midZ, 10.0f, 0.0f, on);
        HoldAt(fs.sc, 0, on, 30);
        bool caught = false, loaded = false;
        int at = -1;
        for (int i = 1; i <= 60; ++i) {
            const float d = std::fmin(0.025f, 0.025f * static_cast<float>(i) / 15.0f);
            float moved[12];
            Shifted(on, way[0] * d, way[1] * d, way[2] * d, moved);
            fs.sc.HandWithShell(0, moved, 1.0f);
            const Result r = fs.sc.Step();
            caught = caught || r.caught;
            if (r.loaded && !loaded)
                loaded = true, at = i;
        }
        std::snprintf(row, sizeof(row), "%sd", name);
        Check(caught && loaded, row, "pushed 2.5 cm up the port's line over 0.2 s: caught (%d) and home (%d) %.2f s after the push began", caught ? 1 : 0,
              loaded ? 1 : 0, at * kDt);
    }
    // (e) Wobbles on the way (from the mouth): never pulled out.
    RowNow(name, "e");
    {
        struct W { const char* what; int ax; float deg; bool wrist; float cm; float hz; };
        const W ws[] = {
            {"45 about the hand's middle (about x)", 0, 45.0f, false, 0.0f, 2.0f},
            {"45 about the hand's middle (about y)", 1, 45.0f, false, 0.0f, 2.0f},
            {"45 about the hand's middle (about z)", 2, 45.0f, false, 0.0f, 2.0f},
            {"30 about the wrist (about x)", 0, 30.0f, true, 0.0f, 2.0f},
            {"30 about the wrist (about y)", 1, 30.0f, true, 0.0f, 2.0f},
            {"2 cm across and 20 about the wrist, 4 Hz", 1, 20.0f, true, 0.02f, 4.0f},
            {"2 cm across and 20 about the hand's middle, 4 Hz", 0, 20.0f, false, 0.02f, 4.0f},
            {"1 cm across and 20 about the wrist, 2 Hz", 0, 20.0f, true, 0.01f, 2.0f},
        };
        int n = 0, stayed = 0;
        char failed[256] = "";
        for (const W& w : ws) {
            FScene fs(gun);
            float on[12];
            ShellOnPath(gun, 0.0f, on);
            const Try t0 = HoldAt(fs.sc, 0, on, 2);
            bool out = !t0.entered;
            for (int i = 0; i < 144 && !out; ++i) {
                const float ph = std::sin(2.0f * 3.14159265f * w.hz * static_cast<float>(i) * kDt);
                const float shift[3] = {w.cm * ph, 0.0f, 0.0f};
                HandTurned(fs.sc, 0, on, w.ax, w.deg * ph, w.wrist ? kWristBind : kHandInGlove, shift, 1.0f);
                const Result r = fs.sc.Step();
                out = r.pulledOut;
                if (r.loaded)
                    break;  // (pushed home by the wobble's way up the port: fine)
            }
            ++n;
            if (!out)
                ++stayed;
            else if (!*failed)
                std::snprintf(failed, sizeof(failed), "; first out: %s", w.what);
        }
        std::snprintf(row, sizeof(row), "%se", name);
        Check(stayed == n, row, "wobbled 2 s on the way from the mouth: on (or home) through %d of %d (45 degrees about the hand's middle each way, 30 about "
              "the wrist, 1 to 2 cm across with 20 more)%s", stayed, n, failed);
    }
    // (f) Clear pulls take it out; short ones and a tracking jump don't.
    RowNow(name, "f");
    {
        auto pull = [&](const float* dir, float stillAt, float& outAt, bool& stillOn) {
            FScene fs(gun);
            float on[12];
            ShellOnPath(gun, 0.0f, on);
            HoldAt(fs.sc, 0, on, 2);
            outAt = -1.0f;
            stillOn = false;
            for (int i = 1; i <= 72; ++i) {
                const float d = 0.3f * static_cast<float>(i) * kDt;
                float moved[12];
                Shifted(on, dir[0] * d, dir[1] * d, dir[2] * d, moved);
                fs.sc.HandWithShell(0, moved, 1.0f);
                const Result r = fs.sc.Step();
                if (r.pulledOut) {
                    outAt = d;
                    break;
                }
                if (d <= stillAt && d > stillAt - 0.005f && r.lineShell)
                    stillOn = true;
            }
        };
        const float back[3] = {-way[0], -way[1], -way[2]}, left[3] = {1.0f, 0.0f, 0.0f}, down[3] = {0.0f, -1.0f, 0.0f};
        float outBack, outLeft, outDown;
        bool onBack, onLeft, onDown;
        const float downOn = pump ? 0.09f : 0.055f, downMost = pump ? 0.12f : 0.08f;
        pull(back, 0.055f, outBack, onBack);
        pull(left, 0.09f, outLeft, onLeft);
        pull(down, downOn, outDown, onDown);
        std::snprintf(row, sizeof(row), "%sf", name);
        Check(onBack && outBack > 0.06f && outBack <= 0.075f && onLeft && outLeft > 0.09f && outLeft <= 0.13f && onDown && outDown > downOn && outDown <= downMost,
              row, "pulled at 0.3 m/s from the mouth: back down the port's line on at 5.5 cm (%d), out at %.1f cm (6 to 7.5); to the side on at 9 (%d), out "
              "at %.1f (9 to 13); straight down on at %.1f (%d), out at %.1f (to %.0f)",
              onBack ? 1 : 0, outBack * 100.0f, onLeft ? 1 : 0, outLeft * 100.0f, downOn * 100.0f, onDown ? 1 : 0, outDown * 100.0f, downMost * 100.0f);
        // A tracking jump: 5 cm back down the port's line for two frames, and back. (The hand's jump is the tracking's: the glove step's measure leaves it out.)
        FScene fs(gun);
        fs.sc.measure = false;
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        HoldAt(fs.sc, 0, on, 30);
        Steps st;
        bool out = false;
        for (int i = 0; i < 20; ++i) {
            float moved[12];
            const float d = (i == 5 || i == 6) ? -0.05f : 0.0f;
            Shifted(on, way[0] * d, way[1] * d, way[2] * d, moved);
            fs.sc.HandWithShell(0, moved, 1.0f);
            const Result r = fs.sc.Step();
            out = out || r.pulledOut;
            st.See(gun, r);
        }
        std::snprintf(row, sizeof(row), "%sf2", name);
        Check(!out && st.most < 0.002f, row, "a tracking jump (5 cm back for two frames): still on (%d), the drawn shell still (%.2f cm a frame at most)",
              out ? 0 : 1, st.most * 100.0f);
    }
    // (g) Never home from an absurd place: on the way at the mouth, the hand taken 6 cm to the side and pushed 4 cm up the port's line there.
    RowNow(name, "g");
    {
        FScene fs(gun);
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        HoldAt(fs.sc, 0, on, 2);
        bool caught = false, out = false;
        for (int i = 1; i <= 60; ++i) {
            const float side = 0.06f * std::fmin(1.0f, static_cast<float>(i) / 15.0f);
            const float up = i > 20 ? std::fmin(0.04f, 0.04f * static_cast<float>(i - 20) / 20.0f) : 0.0f;
            float moved[12];
            Shifted(on, side + way[0] * up, way[1] * up, way[2] * up, moved);
            fs.sc.HandWithShell(0, moved, 1.0f);
            const Result r = fs.sc.Step();
            caught = caught || r.caught;
            out = out || r.pulledOut;
        }
        std::snprintf(row, sizeof(row), "%sg", name);
        Check(!caught, row, "on the way, the hand taken 6 cm to the side and pushed 4 cm up the port's line there: never caught (%d; out %d)", caught ? 0 : 1,
              out ? 1 : 0);
    }
    // (h) Let go of.
    RowNow(name, "h");
    {
        FScene fs(gun);
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        HoldAt(fs.sc, 0, on, 2);
        fs.sc.HandWithShell(0, on, 0.0f);
        const Result r = fs.sc.Step();
        int drawn = 0, clickAt = -1;
        Steps st;
        if (r.slideShell)
            st.SeePose(gun, r.slideOnGun);
        for (int i = 0; i < 60; ++i) {
            const Result q = fs.sc.Step();
            drawn += q.slideShell ? 1 : 0;
            if (q.slideShell)
                st.SeePose(gun, q.slideOnGun);
            if (q.caught && clickAt < 0)
                clickAt = i;
        }
        // (Counted at the let-go, its click later: as it passes the catch, row s.)
        const bool slid = r.slidIn && !r.caught && r.loaded && !r.letGo && !Holding() && clickAt > 0;
        // Drawn back 4 cm down the port's line and let go of: slides in (on purpose: the critic's sag of 0 to 5 cm); 5.5 cm back: slides in only with the
        // shell in the hand where the catch would take it (the 870's: 3.1 cm under the opening), else falls (the M1014's: 5.1 cm under).
        auto backAndLetGo = [&](float back, bool& inCatch) {
            FScene fb(gun);
            HoldAt(fb.sc, 0, on, 2);
            for (int i = 1; i <= 12; ++i) {
                float moved[12];
                const float d = -back * static_cast<float>(i) / 12.0f;
                Shifted(on, way[0] * d, way[1] * d, way[2] * d, moved);
                fb.sc.HandWithShell(0, moved, 1.0f);
                fb.sc.Step();
            }
            float there[12];
            Shifted(on, -way[0] * back, -way[1] * back, -way[2] * back, there);
            inCatch = Catches(gun, there, false, nullptr);
            fb.sc.HandWithShell(0, there, 0.0f);
            return fb.sc.Step();
        };
        bool in4 = false, in55 = false;
        const Result rb = backAndLetGo(0.04f, in4);
        const Result rb55 = backAndLetGo(0.055f, in55);
        const bool back4Slid = rb.slidIn && rb.loaded && !rb.letGo;
        const bool back55Right = in55 ? (rb55.slidIn && rb55.loaded) : (rb55.letGo && !rb55.loaded && !rb55.dropFromHand);
        // Off the way after a pull-out (taken sideways till out, then to 3 cm under): in again at once (it left the catch); let go there: slides in.
        FScene fo(gun);
        HoldAt(fo.sc, 0, on, 2);
        bool out = false;
        for (int i = 1; i <= 60 && !out; ++i) {
            float moved[12];
            Shifted(on, 0.003f * static_cast<float>(i), 0.0f, 0.0f, moved);
            fo.sc.HandWithShell(0, moved, 1.0f);
            out = fo.sc.Step().pulledOut;
        }
        // (In again once its glove has eased back onto the hand: never while it eases, or it would jump from there onto the way.)
        float under3[12];
        nose(midX, p.y - 0.03f, midZ, 10.0f, 0.0f, under3);
        Result again;
        int againAt = -1;
        for (int i = 0; i < 40 && againAt < 0; ++i) {
            fo.sc.HandWithShell(0, under3, 1.0f);
            again = fo.sc.Step();
            if (again.entered)
                againAt = i;
        }
        fo.sc.HandWithShell(0, under3, 0.0f);
        const Result ro = fo.sc.Step();
        auto letGoAt = [&](float x, float y, float z, float tl, float yw) {
            FScene fl(gun);
            float at[12];
            nose(x, y, z, tl, yw, at);
            HoldAt(fl.sc, 0, at, 3);
            fl.sc.HandWithShell(0, at, 0.0f);
            return fl.sc.Step();
        };
        const Result r55 = letGoAt(midX, p.y - 0.055f, midZ, 10.0f, 0.0f);
        const Result r7 = letGoAt(midX, p.y - 0.07f, midZ, 10.0f, 0.0f);
        const Result rw = letGoAt(p.wall + 0.005f, p.y + 0.01f, midZ, 0.0f, 0.0f);
        std::snprintf(row, sizeof(row), "%sh", name);
        Check(slid && drawn >= 3 && st.most <= 0.0101f && st.mostTurn <= 13.1f && back4Slid && back55Right && (pump || !in55) && out && again.entered &&
                  ro.slidIn && ro.loaded && r55.letGo && r55.letGoNear && !r55.loaded && r7.letGo && !r7.letGoNear && rw.letGo &&
                  std::strcmp(rw.at.why, "beside the receiver's wall") == 0 && rw.haveNearest,
              row, "let go of on the way at the mouth: slides in, counted at once, the hand empty, its click %d frames later (%d), drawn sliding %d frames "
              "(%.2f cm and %.1f degrees a frame at most); drawn back 4 cm: slides in (%d); 5.5 cm: %s (%d); after a pull-out, in again from 3 cm under once "
              "its glove is back on the hand (%d, %.2f s), let go: slides in (%d); 5.5 cm under: falls, said near (%d); 7 cm: falls, not near (%d); beside the "
              "wall: falls (%d), why \"%s\"",
              clickAt, slid ? 1 : 0, drawn, st.most * 100.0f, st.mostTurn, back4Slid ? 1 : 0, in55 ? "in the catch still, slides in" : "out of the catch, falls",
              back55Right ? 1 : 0, again.entered ? 1 : 0, (againAt + 1) * kDt, ro.slidIn ? 1 : 0, r55.letGo && r55.letGoNear ? 1 : 0,
              r7.letGo && !r7.letGoNear ? 1 : 0, rw.letGo ? 1 : 0, rw.at.why);
    }
    // (i) In again after a pull-out.
    RowNow(name, "i");
    {
        FScene fs(gun);
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        HoldAt(fs.sc, 0, on, 2);
        bool out = false;
        int i = 1;
        for (; i <= 30 && !out; ++i) {
            float moved[12];
            const float d = -0.0042f * static_cast<float>(i);
            Shifted(on, way[0] * d, way[1] * d, way[2] * d, moved);
            fs.sc.HandWithShell(0, moved, 1.0f);
            out = fs.sc.Step().pulledOut;
        }
        const float d = -0.0042f * static_cast<float>(i - 1);
        float there[12];
        Shifted(on, way[0] * d, way[1] * d, way[2] * d, there);
        bool again = false;
        for (int k = 0; k < 72; ++k) {
            fs.sc.HandWithShell(0, there, 1.0f);
            again = again || fs.sc.Step().entered;
        }
        bool back = false;
        int backAt = -1;
        for (int k = 0; k < 30 && !back; ++k) {
            fs.sc.HandWithShell(0, on, 1.0f);
            if (fs.sc.Step().entered)
                back = true, backAt = k;
        }
        std::snprintf(row, sizeof(row), "%si", name);
        Check(out && !again && back && backAt == 0, row, "pulled back out at %.1f cm, held there a second: never in again (%d); brought back to the mouth: "
              "in again at once, the 0.3 s past (%d, frame %d)", -d * 100.0f, again ? 0 : 1, back ? 1 : 0, backAt);
    }
    // (j) A full tube: one knock at the mouth held a second, none on; again after 9 cm away and back.
    RowNow(name, "j");
    {
        FScene fs(gun);
        fs.sc.f.canLoad = false;
        fs.sc.f.tubeFull = true;
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        int knocks = 0;
        bool entered = false;
        for (int k = 0; k < 72; ++k) {
            fs.sc.HandWithShell(0, on, 1.0f);
            const Result r = fs.sc.Step();
            knocks += r.fullKnock ? 1 : 0;
            entered = entered || r.entered;
        }
        float away[12];
        Shifted(on, 0.0f, -0.09f, 0.0f, away);
        fs.sc.HandWithShell(0, away, 1.0f);
        fs.sc.Step();
        fs.sc.HandWithShell(0, on, 1.0f);
        const bool again = fs.sc.Step().fullKnock;
        std::snprintf(row, sizeof(row), "%sj", name);
        Check(knocks == 1 && !entered && again, row, "the tube full: one knock at the mouth over a second (%d), never on (%d), again after 9 cm away (%d)",
              knocks, entered ? 0 : 1, again ? 1 : 0);
    }
    // (k) The other hand (the gun in the left): the right on from 3 cm under, let go: slides in. The action open on an empty chamber (the critic's
    // lefty, 2026-12-09): the right hand's own way, from under the gun's right side, is the loading port's still: 3 cm under, 2.5 cm past the opening's
    // right side, 30 up: on, and pushed 3 cm up the port's line, home. From 2 cm under: on, and its push stops as the hand's nose comes within 1 cm of
    // the underside there (that side is the ejection port's, the critic's item 5: a shell carried up it goes to that port), never home by the push nor
    // out; let go of: it slides in. At 0.7 cm under it is the ejection port's side from the first (row b).
    RowNow(name, "k");
    {
        FScene fs(gun, 1);
        float on[12];
        nose(midX, p.y - 0.03f, midZ, 10.0f, 0.0f, on);
        const Try t = HoldAt(fs.sc, 1, on, 5);
        fs.sc.HandWithShell(1, on, 0.0f);
        const Result r = fs.sc.Step();
        auto openRight = [&](float under, bool letGo, bool& entered, bool& home, bool& port, bool& out, bool& slid) {
            FScene fo(gun, 1);
            fo.sc.f.portOpen = true;
            float side[12], moved[12];
            nose(p.x0 - 0.025f, p.y - under, midZ, 30.0f, 20.0f, side);
            const Try to = HoldAt(fo.sc, 1, side, 20);
            entered = to.entered, home = port = slid = false, out = to.pulled;
            for (int i = 1; i <= 40 && !home && !out; ++i) {
                const float d = std::fmin(0.03f, 0.03f * static_cast<float>(i) / 15.0f);
                Shifted(side, way[0] * d, way[1] * d, way[2] * d, moved);
                fo.sc.HandWithShell(1, moved, 1.0f);
                const Result q = fo.sc.Step();
                home = home || q.loaded, port = port || q.portDrop, out = out || q.pulledOut;
            }
            if (letGo && !home) {
                fo.sc.HandWithShell(1, moved, 0.0f);
                const Result q = fo.sc.Step();
                slid = q.slidIn && q.loaded;
            }
        };
        bool e3, h3, p3, o3, s3, e2, h2, p2, o2, s2;
        openRight(0.03f, false, e3, h3, p3, o3, s3);
        openRight(0.02f, true, e2, h2, p2, o2, s2);
        std::snprintf(row, sizeof(row), "%sk", name);
        Check(t.entered && r.slidIn && r.loaded && e3 && h3 && !p3 && !o3 && e2 && !h2 && !p2 && !o2 && s2, row,
              "the right hand (the gun in the left): on from 3 cm under (%d), let go: slides in (%d); the action open, from 3 cm under the opening's right side "
              "(the right hand's way): on (%d), pushed 3 cm: home (%d); from 2 cm under: on (%d), its push stopped at the ejection port's side (home %d, out %d), "
              "let go: slides in (%d)", t.entered ? 1 : 0, r.slidIn ? 1 : 0, e3 ? 1 : 0, h3 ? 1 : 0, e2 ? 1 : 0, h2 ? 1 : 0, o2 ? 1 : 0, s2 ? 1 : 0);
    }
    // (l) The rule and Update agree: 400 random places and turns about the port, each held 3 frames from a fresh take.
    RowNow(name, "l");
    {
        unsigned seed = 12345u;
        auto rnd = [&]() {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>(seed >> 8) / 16777216.0f;
        };
        int agree = 0, n = 0, ins = 0;
        for (int k = 0; k < 400; ++k) {
            const float x = midX + (rnd() - 0.5f) * 0.12f, y = p.y + (rnd() - 0.75f) * 0.12f, z = midZ + (rnd() - 0.5f) * 0.14f;
            const float tl = (rnd() - 0.3f) * 200.0f, yw = (rnd() - 0.5f) * 140.0f;
            const bool open = rnd() < 0.3f;
            float on[12];
            nose(x, y, z, tl, yw, on);
            FScene fs(gun);
            fs.sc.f.portOpen = open;
            const Try t = HoldAt(fs.sc, 0, on, 3);
            const bool rule = Catches(gun, on, open, nullptr);
            ++n;
            ins += rule ? 1 : 0;
            if (rule == t.entered || t.last.portDrop || t.first.portDrop)
                ++agree;
        }
        std::snprintf(row, sizeof(row), "%sl", name);
        Check(agree == n, row, "Catches() and Update agree on %d of %d random places and turns (%d of them in)", agree, n, ins);
    }
    // (m) hands.cpp's "shelltest 1" path on this gun: three rounds, a shell home each, never pulled out.
    RowNow(name, "m");
    {
        Start();
        Scene sc;
        sc.f.gun = &gun;
        sc.f.forgiving = true;
        int loaded = 0, pulled = 0, took = 0;
        auto ease = [](float from, float to, float now) {
            const float s = std::fmin(std::fmax((now - from) / (to - from), 0.0f), 1.0f);
            return s * s * (3.0f - 2.0f * s);
        };
        const float length = PathLength(gun);
        for (int i = 0; i < 3 * 504; ++i) {
            const float c = std::fmod(static_cast<float>(i) * kDt, 7.0f);
            float start[12], at[12], shellOn[12];
            ShellOnPath(gun, 0.0f, start);
            float squeeze = 0.0f;
            bool belly = false;
            if (c < 1.0f) {
                Shifted(start, 0.10f, -0.25f, -0.25f, shellOn), belly = true, squeeze = c > 0.5f ? 1.0f : 0.0f;
            } else if (c < 2.5f) {
                const float s = ease(1.0f, 2.5f, c);
                Shifted(start, 0.10f * (1.0f - s), -0.25f + 0.25f * s, -0.25f * (1.0f - s), shellOn), squeeze = 1.0f;
            } else if (c < 3.0f) {
                Shifted(start, 0.0f, 0.0f, 0.0f, shellOn), squeeze = 1.0f;
            } else if (c < 4.5f) {
                ShellOnPath(gun, length * ease(3.0f, 4.3f, c), at);
                Shifted(at, 0.0f, 0.0f, 0.0f, shellOn), squeeze = 1.0f;
            } else {
                Shifted(start, 0.12f, -0.20f, -0.10f, shellOn);
            }
            sc.HandWithShell(0, shellOn, squeeze);
            sc.f.hand[0].forceBelly = belly;
            const Result r = sc.Step();
            loaded += r.loaded ? 1 : 0, pulled += r.pulledOut ? 1 : 0, took += r.took ? 1 : 0;
        }
        std::snprintf(row, sizeof(row), "%sm", name);
        Check(took == 3 && loaded == 3 && pulled == 0, row, "hands.cpp's shelltest 1 path, three rounds: %d taken, %d home, %d pulled out", took, loaded, pulled);
    }
    // (n) Numbers not finite: nothing not finite, nothing loaded.
    RowNow(name, "n");
    {
        FScene fs(gun);
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        HoldAt(fs.sc, 0, on, 2);
        fs.sc.f.hand[0].glove[3] = NAN;
        const Result r = fs.sc.Step();
        const bool ok = Finite(r.shellOnGun, 12) && Finite(r.gloveOnGun, 12) && !r.loaded;
        std::snprintf(row, sizeof(row), "%sn", name);
        Check(ok, row, "a glove not finite on the way: nothing drawn not finite, nothing loaded (%d)", ok ? 1 : 0);
    }
    // ---- The critic's amendments (2026-12-09) ----
    // (p) A grid of places and turns the rule takes (the action closed): each on at once, then pushed at most 3 cm up the port's line: home, never pulled
    // out (the push counts by the hand's way along the port's line while it keeps near its line up the way, wherever the walls are); the glove drawn on the
    // shell at most this far from the hand (kGlueMost, 20 cm, its release).
    RowNow(name, "p");
    {
        int places = 0, taken = 0, home = 0, out = 0, notOn = 0, notHome = 0, outBy[5] = {};
        float glueMost = 0.0f, pullMost = 0.0f;
        char first[220] = "";
        const float tilts[] = {-25.0f, -10.0f, 0.0f, 15.0f, 30.0f, 45.0f, 60.0f, 75.0f, 90.0f};
        const float yaws[] = {-40.0f, 0.0f, 40.0f};
        // (Half a millimetre inside the catch's edges: a place on an edge itself goes either way by the float's last bit.)
        for (int ix = 0; ix <= 6; ++ix)
            for (int iy = 0; iy <= 6; ++iy)
                for (int iz = 0; iz <= 5; ++iz)
                    for (const float tl : tilts)
                        for (const float yw : yaws) {
                            const float x = p.x0 - 0.0295f + (p.x1 - p.x0 + 0.059f) * static_cast<float>(ix) / 6.0f;
                            const float y = iy < 6 ? p.y - 0.0495f + 0.0099f * static_cast<float>(iy) : p.y + 0.0015f;  // (its base at that height too, held level: kBaseOver's edge is 2 mm)
                            const float z = p.z0 - 0.0145f + (p.z1 - p.z0 + 0.029f) * static_cast<float>(iz) / 5.0f;
                            float on[12];
                            nose(x, y, z, tl, yw, on);
                            ++places;
                            if (!Catches(gun, on, false, nullptr))
                                continue;
                            ++taken;
                            FScene fs(gun);
                            const Try t = HoldAt(fs.sc, 0, on, 20);
                            if (t.entered)
                                pullMost = std::fmax(pullMost, t.first.pullIn);
                            bool caught = false, loaded = false, pulled = t.pulled;
                            int why = t.pulled ? t.last.outWhy : 0;
                            for (int i = 1; i <= 60 && !loaded && !pulled; ++i) {
                                const float d = std::fmin(0.03f, 0.03f * static_cast<float>(i) / 18.0f);
                                float moved[12];
                                Shifted(on, way[0] * d, way[1] * d, way[2] * d, moved);
                                fs.sc.HandWithShell(0, moved, 1.0f);
                                const Result r = fs.sc.Step();
                                caught = caught || r.caught, loaded = loaded || r.loaded, pulled = pulled || r.pulledOut;
                                if (r.pulledOut)
                                    why = r.outWhy;
                                glueMost = std::fmax(glueMost, GlueOf(fs.sc, r, 0));
                            }
                            glueMost = std::fmax(glueMost, GlueOf(fs.sc, t.last, 0));
                            notOn += !(t.entered && t.at == 0) ? 1 : 0;
                            notHome += t.entered && t.at == 0 && !loaded && !pulled ? 1 : 0;
                            if (pulled)
                                ++out, ++outBy[why >= 0 && why <= 4 ? why : 0];
                            if (t.entered && t.at == 0 && loaded && !pulled)
                                ++home;
                            else if (!*first)
                                std::snprintf(first, sizeof(first), "; first not home: nose (%.1f, %.1f, %.1f) cm from the mouth, %.0f up, %.0f to the side (on %d at "
                                              "frame %d, home %d, out %d why %d)", (x - mouth[0]) * 100, (y - mouth[1]) * 100, (z - mouth[2]) * 100, tl, yw,
                                              t.entered ? 1 : 0, t.at, loaded ? 1 : 0, pulled ? 1 : 0, why);
                        }
        std::snprintf(row, sizeof(row), "%sp", name);
        Check(taken > 100 && home == taken && out == 0 && glueMost < 0.25f, row,
              "a grid of %d places and turns, %d of them the catch's: on at once and pushed 3 cm up the port's line, home %d (not on at once %d, not home %d, "
              "pulled out %d: back %d, away %d, turned %d, glue %d); the pull onto the way at most %.2f s; the glove drawn at most %.1f cm from the hand (its "
              "release at 25)%s", places, taken, home, notOn, notHome, out, outBy[1], outBy[2], outBy[3], outBy[4], pullMost, glueMost * 100.0f, first);
    }
    // (q) Tracking noise: on the way and held still (or sagged 1.5 cm lower first) with 1 mm of noise every frame for 10 s: never out, never home.
    RowNow(name, "q");
    {
        struct Case { const char* what; float x, y, z, tilt, sag; bool way; };
        float upIn[12];
        ShellOnPath(gun, 0.01f, upIn);
        const Case cases[] = {
            {"at the mouth", mouth[0], mouth[1], mouth[2], tilt0, 0.0f, false},
            {"4.9 cm under, sagged 1.5 cm", midX, p.y - 0.049f, midZ, 60.0f, 0.015f, false},
            {"0.6 cm under, 2.5 cm past its left side", p.x1 + 0.025f, p.y - 0.006f, midZ, 30.0f, 0.0f, false},
            {"0.6 cm under, 2.5 cm past its right side", p.x0 - 0.025f, p.y - 0.006f, midZ, 30.0f, 0.0f, false},
            {"up in the port, 1 cm up the way", 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true},
        };
        unsigned seed = 777u;
        auto rnd = [&]() {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>(seed >> 8) / 16777216.0f - 0.5f;
        };
        int n = 0, stayed = 0;
        char failed[200] = "";
        for (const Case& k : cases) {
            FScene fs(gun);
            float on[12];
            if (k.way)
                std::memcpy(on, upIn, sizeof(on));
            else
                nose(k.x, k.y, k.z, k.tilt, 0.0f, on);
            const Try t = HoldAt(fs.sc, 0, on, 3);
            float held[12];
            Shifted(on, 0.0f, -k.sag, 0.0f, held);
            for (int i = 1; i <= 18; ++i) {
                float sagging[12];
                Shifted(on, 0.0f, -k.sag * static_cast<float>(i) / 18.0f, 0.0f, sagging);
                fs.sc.HandWithShell(0, sagging, 1.0f);
                fs.sc.Step();
            }
            bool pulled = false, loaded = false;
            for (int i = 0; i < 720 && !pulled && !loaded; ++i) {
                float noisy[12];
                Shifted(held, 0.002f * rnd(), 0.002f * rnd(), 0.002f * rnd(), noisy);
                fs.sc.HandWithShell(0, noisy, 1.0f);
                const Result r = fs.sc.Step();
                pulled = r.pulledOut, loaded = r.loaded;
            }
            ++n;
            if (t.entered && !pulled && !loaded && Holding())
                ++stayed;
            else if (!*failed)
                std::snprintf(failed, sizeof(failed), "; first wrong: %s (on %d, out %d, home %d)", k.what, t.entered ? 1 : 0, pulled ? 1 : 0, loaded ? 1 : 0);
        }
        std::snprintf(row, sizeof(row), "%sq", name);
        Check(stayed == n, row, "held still on the way 10 s with 1 mm of noise every frame (at the mouth, 4.9 cm under sagged 1.5 cm, beside either side "
              "0.6 cm under, up in the port): on, never out, never home, %d of %d%s", stayed, n, failed);
    }
    // (r) The ejection port's top-up kept (the action open on an empty chamber): the critic's probe 10, a level shell carried under the receiver 3 cm
    // deep from the gun's left, out past its right wall and up to the ejection port (its nose within the catch's reach the while: on the way first), and
    // hands.cpp's "shelltest 2" round (shellload::PortRound) by either hand: laid in the ejection port each, never into the tube.
    RowNow(name, "r");
    {
        auto run = [&](bool probe, int hand, bool& entered, bool& port, bool& fromWay, bool& loaded, float& at) {
            FScene fs(gun, hand);
            fs.sc.f.portOpen = true;
            entered = port = fromWay = loaded = false;
            const float half = (gun.noseOnBone[2] - gun.baseOnBone[2]) * 0.5f;
            if (probe) {
                const float zm = gun.portAt[2] - 0.015f;
                const float m0[3] = {0.06f, p.y - 0.12f, zm}, m1[3] = {0.03f, p.y - 0.03f, zm}, m2[3] = {-0.045f, p.y - 0.03f, zm},
                            m3[3] = {-0.045f, gun.portAt[1], zm}, m4[3] = {gun.portAt[0], gun.portAt[1], gun.portAt[2]};
                const float* legs[5] = {m0, m1, m2, m3, m4};
                for (int leg = 0; leg < 4 && !port && !loaded; ++leg)
                    for (int i = 1; i <= 36 && !port && !loaded; ++i) {
                        const float s = static_cast<float>(i) / 36.0f;
                        float mid[3];
                        for (int k = 0; k < 3; ++k)
                            mid[k] = legs[leg][k] + (legs[leg + 1][k] - legs[leg][k]) * s;
                        float on[12];
                        nose(mid[0], mid[1], mid[2] + half, 0.0f, 0.0f, on);
                        fs.sc.HandWithShell(0, on, 1.0f);
                        const Result r = fs.sc.Step();
                        entered = entered || r.entered, port = port || r.portDrop, fromWay = fromWay || r.fromWay, loaded = loaded || r.loaded;
                    }
            } else {
                for (float c = 0.5f + kDt; c < 3.6f && !loaded; c += kDt) {  // (the shell in the hand already: squeezed at the belly)
                    float on[12], squeeze = 0.0f;
                    bool belly = false;
                    PortRound(gun, hand, c, on, squeeze, belly);
                    fs.sc.HandWithShell(hand, on, port ? 0.0f : squeeze);
                    const Result r = fs.sc.Step();
                    if (r.portDrop && !port)
                        at = c;
                    entered = entered || r.entered, port = port || r.portDrop, fromWay = fromWay || r.fromWay, loaded = loaded || r.loaded;
                }
            }
        };
        bool e1, p1, w1, l1, e2[2], p2[2], w2[2], l2[2];
        float at1 = 0.0f, at2[2] = {};
        run(true, 0, e1, p1, w1, l1, at1);
        for (int h = 0; h < 2; ++h)
            run(false, h, e2[h], p2[h], w2[h], l2[h], at2[h]);
        bool round = true;
        for (int h = 0; h < 2; ++h)
            round = round && p2[h] && !l2[h] && !e2[h] && at2[h] > 2.4f && at2[h] < 2.8f;
        std::snprintf(row, sizeof(row), "%sr", name);
        Check(p1 && !l1 && (!e1 || w1) && round, row,
              "the action open: a level shell carried under the receiver from the gun's left, past its right wall and up to the ejection port: on the way %d, "
              "then laid in the ejection port %d (from the way %d), into the tube %d; hands.cpp's shelltest 2 round by the left and the right hand: on the way "
              "%d %d, laid in the ejection port %d %d (at %.2f and %.2f s), into the tube %d %d",
              e1 ? 1 : 0, p1 ? 1 : 0, w1 ? 1 : 0, l1 ? 1 : 0, e2[0] ? 1 : 0, e2[1] ? 1 : 0, p2[0] ? 1 : 0, p2[1] ? 1 : 0, at2[0], at2[1], l2[0] ? 1 : 0, l2[1] ? 1 : 0);
    }
    // (s) The click as the shell arrives: let go of 3.5 cm under the opening, on the way (held there first: drawn at the mouth) or as it arrives (never on
    // the way: from the hand), it's counted at once and slides in, its click (Result::caught: the sound, the buzz) on the very frame its drawn base passes
    // the catch, 2 cm in, never before.
    RowNow(name, "s");
    {
        auto run = [&](bool hold, int& countAt, int& clickAt, int& passAt) {
            FScene fs(gun);
            float on[12], far[12];
            nose(midX, p.y - 0.035f, midZ, 30.0f, 0.0f, on);
            countAt = clickAt = passAt = -1;
            if (hold) {
                HoldAt(fs.sc, 0, on, 30);
            } else {
                Shifted(on, 0.0f, -0.12f, -0.03f, far);
                fs.sc.HandWithShell(0, far, 1.0f);
                fs.sc.Step();
            }
            for (int i = 0; i < 90; ++i) {
                fs.sc.HandWithShell(0, on, 0.0f);
                const Result r = fs.sc.Step();
                if (r.loaded && countAt < 0)
                    countAt = i;
                if (r.caught && clickAt < 0)
                    clickAt = i;
                if (r.slideShell && passAt < 0) {
                    float off = 0.0f;
                    const float u = UOf(gun, r.slideOnGun, off);
                    if (off < 0.001f && u >= p.catchAt - 0.0005f)
                        passAt = i;
                }
            }
        };
        int c1, k1, p1, c2, k2, p2;
        run(true, c1, k1, p1);
        run(false, c2, k2, p2);
        std::snprintf(row, sizeof(row), "%ss", name);
        Check(c1 == 0 && k1 > 0 && k1 == p1 && c2 == 0 && k2 > 0 && k2 == p2, row,
              "let go of 3.5 cm under, on the way: counted at frame %d, its click at %d, its drawn base past the catch at %d; let go of as it arrives (from the "
              "hand): counted at %d, the click at %d, past the catch at %d (%.0f and %.0f ms after the let-go)", c1, k1, p1, c2, k2, p2, k1 * kDt * 1000.0f,
              k2 * kDt * 1000.0f);
    }
    // (u) Turned on the way: about the hand's middle 120 degrees a second about each of the gun's axes: out past 90 degrees from how it went on (3 frames),
    // why "turned", its glove eased back; turned 60 and held a second: on; rolled 30 degrees about its own line: the drawn shell rolls with it.
    RowNow(name, "u");
    {
        int outs = 0, why3 = 0;
        float outMost = 0.0f, outLeast = 1e9f;
        for (int ax = 0; ax < 3; ++ax) {
            FScene fs(gun);
            float on[12];
            ShellOnPath(gun, 0.0f, on);
            HoldAt(fs.sc, 0, on, 20);
            const float zero[3] = {0.0f, 0.0f, 0.0f};
            for (int i = 1; i <= 108; ++i) {
                const float deg = std::fmin(120.0f * static_cast<float>(i) * kDt, 150.0f);
                HandTurned(fs.sc, 0, on, ax, deg, kHandInGlove, zero, 1.0f);
                const Result r = fs.sc.Step();
                if (r.pulledOut) {
                    ++outs;
                    why3 += r.outWhy == 3 ? 1 : 0;
                    outMost = std::fmax(outMost, deg), outLeast = std::fmin(outLeast, deg);
                    break;
                }
            }
        }
        FScene fh(gun);
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        HoldAt(fh.sc, 0, on, 20);
        const float zero[3] = {0.0f, 0.0f, 0.0f};
        bool out60 = false;
        for (int i = 1; i <= 108; ++i) {
            HandTurned(fh.sc, 0, on, 0, std::fmin(120.0f * static_cast<float>(i) * kDt, 60.0f), kHandInGlove, zero, 1.0f);
            out60 = fh.sc.Step().pulledOut || out60;
        }
        // Rolled about its own line (the shell's bone's z) 30 degrees, through the shell's middle.
        FScene fr(gun);
        HoldAt(fr.sc, 0, on, 20);
        const float a = 30.0f * 3.14159265f / 180.0f;
        const float rollZ[12] = {std::cos(a), -std::sin(a), 0, 0, std::sin(a), std::cos(a), 0, 0, 0, 0, 1, 0};
        float rolled[12], ra[3], rb[3];
        Compose(on, rollZ, rolled);
        const float midB[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f,
                               (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
        Transform(on, midB, ra);
        Transform(rolled, midB, rb);
        rolled[3] += ra[0] - rb[0], rolled[7] += ra[1] - rb[1], rolled[11] += ra[2] - rb[2];
        Result rr;
        for (int i = 0; i < 20; ++i) {
            fr.sc.HandWithShell(0, rolled, 1.0f);
            rr = fr.sc.Step();
        }
        const float cx = rr.shellOnGun[0] * on[0] + rr.shellOnGun[4] * on[4] + rr.shellOnGun[8] * on[8];  // its x against the unrolled one's
        const float rollSeen = std::acos(std::fmin(std::fmax(cx, -1.0f), 1.0f)) * 180.0f / 3.14159265f;
        // (A gun's own hand on its shell: the roll it may have there nearest that, against the way's own turn.)
        const float rollWant = own ? std::fabs(own->roll[0] + own->rollBy) : 30.0f;
        std::snprintf(row, sizeof(row), "%su", name);
        Check(outs == 3 && why3 == 3 && outLeast > 90.0f && outMost <= 100.0f && !out60 && rr.lineShell && std::fabs(rollSeen - rollWant) < 1.0f, row,
              "turned on the way at 120 degrees a second about each of the gun's axes: out %d of 3 (turned: %d), between %.0f and %.0f degrees; turned 60 and "
              "held a second: on (%d); rolled 30 about its own line: the drawn shell rolled %.1f", outs, why3, outLeast, outMost, out60 ? 0 : 1, rollSeen);
    }
    // (v) The fore-end squeezed right after a shell was let go of, its glove still easing back onto the hand (the hand busy from the next frame on): the
    // glove goes from where it's drawn onto that hold. The caller's drawing beside it, as hands.cpp has it: the fore-end's hold 20 cm ahead of the hand, a
    // fifth nearer a frame, the shell's glove over it by its blend: never a step longer than a fifth of the way there, the hold's own.
    RowNow(name, "v");
    {
        int good = 0, frames[2] = {};
        float most[2] = {}, full[2] = {}, endOff = 0.0f;
        for (int s = 0; s < 2; ++s) {
            FScene fs(gun, s);
            float on[12], toGun[12], tracked[12], hand[3], hold[3], drawn[3], was[3] = {};
            nose(midX, p.y - 0.045f, midZ, 90.0f, 0.0f, on);
            HoldAt(fs.sc, s, on, 40);
            fs.sc.HandWithShell(s, on, 0.0f);
            Result r = fs.sc.Step();
            const bool slid = r.slidIn && r.loaded;
            ToGunOf(toGun);
            const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
            Compose(toGun, fs.sc.f.hand[s].glove, tracked);
            Transform(tracked, bind, hand);
            hold[0] = hand[0], hold[1] = hand[1], hold[2] = hand[2] + 0.20f;
            bool easing = r.gloveBlend >= 1.0f && r.side == s, falls = true;
            float blendWas = 1.0f;
            for (int i = 0; i < 40; ++i) {
                // (Four frames into the ease the fore-end is squeezed, its hold a fifth on that frame; the shells hear of it the frame after.)
                fs.sc.f.hand[s].busy = i > 4;
                fs.sc.f.hand[s].squeeze = i >= 4 ? 1.0f : 0.0f;
                r = fs.sc.Step();
                if (i <= 4)
                    easing = easing && r.gloveBlend >= 1.0f && r.side == s;
                else
                    falls = falls && r.side == s && r.gloveBlend < (blendWas > 0.0f ? blendWas : 1e-6f) && r.gloveBlend >= blendWas - kDt / 0.12f - 1e-4f;
                if (r.gloveBlend > 0.0f)
                    frames[s] = i - 3;
                blendWas = r.gloveBlend;
                const float onto = std::fmin(1.0f, 0.2f * static_cast<float>(std::max(i - 3, 0)));
                float glove[3];
                Transform(r.gloveOnGun, bind, glove);
                for (int k = 0; k < 3; ++k) {
                    const float front = hand[k] + (hold[k] - hand[k]) * onto;
                    drawn[k] = front + (glove[k] - front) * r.gloveBlend;
                }
                if (i == 4)
                    full[s] = Distance(drawn, hold);  // (where it's drawn as the fore-end is squeezed, to the hold)
                else if (i > 4)
                    most[s] = std::fmax(most[s], Distance(drawn, was));
                std::memcpy(was, drawn, sizeof(was));
            }
            endOff = std::fmax(endOff, Distance(drawn, hold));
            good += slid && easing && falls && frames[s] <= 9 && most[s] <= 0.2f * full[s] + 1e-4f && !Holding() ? 1 : 0;
        }
        std::snprintf(row, sizeof(row), "%sv", name);
        Check(good == 2 && endOff < 1e-4f, row,
              "let go of at the port and the fore-end squeezed 4 frames later, the glove still easing (either hand: %d of 2): from where it's drawn onto that "
              "hold, %.1f cm away (%.1f the right's), in %d and %d frames, at most %.1f and %.1f cm a frame (a fifth of the way: %.1f)",
              good, full[0] * 100.0f, full[1] * 100.0f, frames[0], frames[1], most[0] * 100.0f, most[1] * 100.0f, full[0] * 20.0f);
    }
    // (w) The hand unseen a second with a shell on the way: it falls from where it's drawn (on the way, not where the hand had it before it went on).
    RowNow(name, "w");
    {
        FScene fs(gun);
        float on[12];
        nose(midX, p.y - 0.04f, midZ, 30.0f, 0.0f, on);
        const Try t = HoldAt(fs.sc, 0, on, 30);
        const Result before = t.last;
        fs.sc.f.hand[0].tracked = false;
        Result r;
        int at = -1;
        for (int i = 0; i < 90 && at < 0; ++i) {
            r = fs.sc.Step();
            if (r.letGo)
                at = i;
        }
        float want[12];
        Compose(kGunPose, before.shellOnGun, want);
        const float off = Distance(&want[3], &r.dropView[3]);
        std::snprintf(row, sizeof(row), "%sw", name);
        Check(t.entered && before.lineShell && at > 60 && r.letGo && off < 0.001f, row,
              "the hand unseen a second with a shell on the way: it falls after %.2f s from where it's drawn on the way (%.1f mm off)", (at + 1) * kDt, off * 1000.0f);
    }
    // (x) A shell going home by itself keeps its own place: let go of at the mouth, the next taken at once and brought to the port while the first still
    // slides in: both drawn, each in its place.
    RowNow(name, "x");
    {
        FScene fs(gun);
        float on[12];
        ShellOnPath(gun, 0.0f, on);
        HoldAt(fs.sc, 0, on, 20);
        fs.sc.measure = !own;  // (the hand jumps from the port to the belly: its own hand, on the first shell still, is drawn back over that jump)
        fs.sc.HandWithShell(0, on, 0.0f);
        const Result first = fs.sc.Step();
        TakeShell(fs.sc, 0);
        float under[12];
        nose(midX, p.y - 0.03f, midZ, 20.0f, 0.0f, under);
        int both = 0, slideFrames = 0;
        bool secondOn = false;
        for (int i = 0; i < 60; ++i) {
            fs.sc.HandWithShell(0, under, 1.0f);
            const Result r = fs.sc.Step();
            secondOn = secondOn || r.entered;
            slideFrames += r.slideShell ? 1 : 0;
            both += r.slideShell && (r.lineShell || (own && r.handShell)) ? 1 : 0;  // (its own hand on the way once its glove is back on the hand)
        }
        std::snprintf(row, sizeof(row), "%sx", name);
        Check(first.slidIn && secondOn && both >= 3, row,
              "let go of at the mouth (slides in %d), the next shell on the way while the first still slides: drawn together %d frames (the first %d in all)",
              first.slidIn ? 1 : 0, both, slideFrames);
    }
    // (y) The old catch against the new (the critic, 2026-12-09: every place and turn "shellcatch 0" takes that the forgiving catch refuses): a grid about
    // the mouth, 6 cm each way, 10 turns up, 5 to the side, the action closed; each refusal with its reason, by the reason.
    RowNow(name, "y");
    {
        struct Why { const char* why; int count; char example[120]; };
        Why whys[24] = {};
        int nWhys = 0, places = 0, oldIn = 0, newIn = 0, lost = 0, gained = 0, noReason = 0;
        const float tilts[] = {-40.0f, -20.0f, 0.0f, 20.0f, 40.0f, 60.0f, 80.0f, 100.0f, 120.0f, 140.0f};
        const float yaws[] = {-50.0f, -25.0f, 0.0f, 25.0f, 50.0f};
        for (int ix = -4; ix <= 4; ++ix)
            for (int iy = -4; iy <= 4; ++iy)
                for (int iz = -4; iz <= 4; ++iz)
                    for (const float tl : tilts)
                        for (const float yw : yaws) {
                            const float x = mouth[0] + 0.015f * static_cast<float>(ix), y = mouth[1] + 0.0125f * static_cast<float>(iy) - 0.01f,
                                        z = mouth[2] + 0.015f * static_cast<float>(iz);
                            float on[12];
                            nose(x, y, z, tl, yw, on);
                            ++places;
                            Near nr;
                            const bool now = Catches(gun, on, false, &nr);
                            Start();
                            Scene sc;
                            sc.f.gun = &gun;
                            sc.f.forgiving = false;
                            sc.measure = false;
                            TakeShell(sc, 0);
                            float far[12];
                            Shifted(on, 0.0f, -0.12f, -0.03f, far);
                            sc.HandWithShell(0, far, 1.0f);
                            bool was = sc.Step().entered;
                            for (int i = 0; i < 3 && !was; ++i) {
                                sc.HandWithShell(0, on, 1.0f);
                                was = sc.Step().entered;
                            }
                            oldIn += was ? 1 : 0, newIn += now ? 1 : 0;
                            gained += now && !was ? 1 : 0;
                            if (!was || now)
                                continue;
                            ++lost;
                            if (!*nr.why) {
                                ++noReason;
                                continue;
                            }
                            int k = 0;
                            while (k < nWhys && std::strcmp(whys[k].why, nr.why) != 0)
                                ++k;
                            if (k == nWhys && nWhys < 24) {
                                whys[k].why = nr.why;
                                std::snprintf(whys[k].example, sizeof(whys[k].example), "nose (%.1f, %.1f, %.1f) cm from the mouth, %.0f up, %.0f to the side",
                                              (x - mouth[0]) * 100, (y - mouth[1]) * 100, (z - mouth[2]) * 100, tl, yw);
                                ++nWhys;
                            }
                            if (k < nWhys)
                                ++whys[k].count;
                        }
        for (int k = 0; k < nWhys; ++k)
            std::printf("INFO %sy the old catch took, the forgiving one refuses: %d places \"%s\" (e.g. %s)\n", name, whys[k].count, whys[k].why, whys[k].example);
        std::snprintf(row, sizeof(row), "%sy", name);
        Check(oldIn > 0 && noReason == 0, row,
              "a grid of %d places and turns about the mouth: the old catch took %d, the forgiving one takes %d; %d the old took are refused now, each with its "
              "reason (INFO lines; %d without one), %d taken now the old didn't", places, oldIn, newIn, lost, noReason, gained);
    }
    g_measure = false;
}

void TestRound5(const Gun& gun, const char* name, bool forgiving) {
    Start();
    Scene sc;
    sc.f.gun = &gun;
    sc.f.forgiving = forgiving;
    int took = 0, entered = 0, pulled = 0, slid = 0, loaded = 0, fell = 0;
    bool wallWhy = false;
    char said[4][300] = {};  // (the first round's: what hands.cpp's lines say, for the runbook)
    for (int i = 0; i < 2 * 720; ++i) {
        const float c = std::fmod(static_cast<float>(i) * kDt, 10.0f);
        float on[12], squeeze = 0.0f;
        bool belly = false;
        CatchRound(gun, c, on, squeeze, belly);  // (the very round hands.cpp's "shelltest 5" runs)
        sc.HandWithShell(0, on, squeeze);
        sc.f.hand[0].forceBelly = belly;
        const Result r = sc.Step();
        took += r.took, entered += r.entered, pulled += r.pulledOut, slid += r.slidIn, loaded += r.loaded, fell += r.letGo;
        if (r.letGo && c > 8.0f)
            wallWhy = std::strcmp(r.at.why, "beside the receiver's wall") == 0;
        if (forgiving && i < 720) {
            const Near& n = r.at;
            if (r.entered && !*said[0])
                std::snprintf(said[0], sizeof(said[0]), "onto the way (try %d, %.2f s after the take; the nose %.1f cm from the mouth, %.1f cm under the "
                              "opening's plate; %.0f degrees off the way in, %.0f nose %s; drawn onto the way in %.2f s)", r.tries, r.sinceTake,
                              n.fromMouth * 100.0f, n.under * 100.0f, n.offWay, std::fabs(n.down), n.down >= 0.0f ? "down" : "up", r.pullIn);
            if (r.slidIn && !*said[1])
                std::snprintf(said[1], sizeof(said[1]), "it slides in (on the way %.2f s, %.1f cm up it; %.2f s after the take)", r.onWayFor,
                              r.pushed * 100.0f, r.sinceTake);
            if (r.searching && !*said[2])
                std::snprintf(said[2], sizeof(said[2]), "a shell at the loading port 0.5 s without going on (%.2f s after the take): ...: %s", r.sinceTake,
                              n.why);
            if (r.letGo && !*said[3])
                std::snprintf(said[3], sizeof(said[3]), "the shell let go of: it falls (%.2f s after the take; %sthe nose %.1f cm from the mouth ...: %s)",
                              r.sinceTake, r.letGoNear ? "near the port: " : "", n.fromMouth * 100.0f, n.why);
        }
    }
    for (const char* s : said)
        if (*s)
            std::printf("INFO %so the first round's lines: \"%s\"\n", name, s);
    char row[16];
    std::snprintf(row, sizeof(row), "%so", name);
    if (forgiving)
        Check(took == 4 && entered == 2 && pulled == 0 && slid == 2 && loaded == 2 && fell == 2 && wallWhy, row,
              "hands.cpp's shelltest 5, two rounds: %d taken, %d onto the way from 3.5 cm under the opening (no push), %d pulled out by the wobble, %d let "
              "go of there and slid in (%d home); %d let go of beside the left wall fell, said why (%d)", took, entered, pulled, slid, loaded, fell,
              wallWhy ? 1 : 0);
    else
        Check(took == 4 && loaded == 0 && fell == 4, row,
              "hands.cpp's shelltest 5 with shellcatch 0 (the catch as before): %d taken, %d on, %d home, %d fell", took, entered, loaded, fell);
}
// (t) The glove as drawn, over every row of the gun's but the tracking jump's: never a step of more than 1 cm or 13 degrees a frame beyond the hand's own
// (the pull onto the way, the push, a release eased back, the slide; the critic's 7e).
void StepsRow(const char* name) {
    char row[16];
    std::snprintf(row, sizeof(row), "%st", name);
    Check(g_stepMost <= 0.0101f && g_stepTurnMost <= 13.1f, row,
          "the glove as drawn, over every row: at most %.2f cm (row %s) and %.1f degrees (row %s) a frame beyond the hand's own", g_stepMost * 100.0f, g_stepRow,
          g_stepTurnMost, g_turnRow);
    g_stepMost = g_stepTurnMost = 0.0f;
    g_stepRow[0] = g_turnRow[0] = '\0';
}
void T13() {
    TForgiving(r870rows::kShells, "T13", true);
    g_measure = true;
    RowNow("T13", "o");
    TestRound5(r870rows::kShells, "T13", true);
    g_measure = false;
    StepsRow("T13");
    TestRound5(r870rows::kShells, "T13x", false);
}
// The shell a glove drawn on the gun holds in a gun's own hold, the gun's frame: where the glove has it, whatever is drawn there.
void HeldBy(const OwnHold& own, const float* gloveOnGun, float* on) {
    if (own.lineUp[0] == 0.0f && own.lineUp[1] == 0.0f && own.lineUp[2] == 0.0f) {
        Compose(gloveOnGun, own.shellInGlove, on);
        return;
    }
    // (Another gun's hand, OwnHold::lineUp: on the shell it was fitted on, lined up on this one's.)
    const float move[12] = {1, 0, 0, own.lineUp[0], 0, 1, 0, own.lineUp[1], 0, 0, 1, own.lineUp[2]};
    float hold[12];
    Compose(own.shellInGlove, move, hold);
    Compose(gloveOnGun, hold, on);
}
// Degrees a shell is rolled about its line from the way's own turn at u.
float RollOn(const Gun& gun, float u, const float* on) {
    float way[12];
    ShellOnPath(gun, u, way);
    const float c = way[0] * on[0] + way[4] * on[4] + way[8] * on[8], s = way[1] * on[0] + way[5] * on[4] + way[9] * on[8];
    return std::atan2(s, c) * 180.0f / 3.14159265f;
}
bool SameResult(const Result& a, const Result& b) {
    for (const auto pose : {&Result::gloveOnGun, &Result::shellOnGun, &Result::slideOnGun, &Result::shellView, &Result::shellInGlove, &Result::dropView})
        if (std::memcmp(a.*pose, b.*pose, 12 * sizeof(float)))
            return false;
    return a.side == b.side && a.gloveBlend == b.gloveBlend && a.fingersShare == b.fingersShare && a.fingers == b.fingers && a.handShell == b.handShell &&
           a.lineShell == b.lineShell && a.slideShell == b.slideShell && a.entered == b.entered && a.caught == b.caught && a.loaded == b.loaded &&
           a.slidIn == b.slidIn && a.letGo == b.letGo && a.took == b.took && a.pulledOut == b.pulledOut && a.boltBack == b.boltBack && a.holding == b.holding &&
           a.gloveStep == b.gloveStep && a.gloveStepTurn == b.gloveStepTurn;
}
// A row's name: its test's, then the row's own letter.
struct RowName {
    char s[16];
    RowName(const char* name, const char* row) { std::snprintf(s, sizeof(s), "%s%s", name, row); }
};
// T15, T17: a gun's shells in its own hand (the other's frames with that hold told: row G). T18, T19: the other gun's hand on them, on every shell.
// stepK: K's most a frame beyond the hand's own (the pull's law: 1 cm), but for a hand far from the shell's middle on a gun whose way turns it more:
// T19's (below).
void InOwnHand(const Gun& gun, const OwnHold& own, const char* name, bool pump, const Gun& other, const char* whose, float stepK = 0.01f) {
    g_ownHold = &own;
    TForgiving(gun, name, pump);
    g_measure = true;
    RowNow(name, "o");
    TestRound5(gun, name, true);
    g_measure = false;
    StepsRow(name);
    TestRound5(gun, RowName(name, "x").s, false);
    const float length = PathLength(gun);
    float mouth[12];
    ShellOnPath(gun, 0.0f, mouth);
    // (A) Rolled every 30 degrees.
    {
        float most = 0.0f, glued = 0.0f;
        int n = 0, on = 0;
        for (int s = 0; s < 2; ++s)
            for (int deg = 0; deg < 360; deg += 30) {
                FScene fs(gun, s);
                float rolled[12], held[12];
                Rolled(gun, mouth, static_cast<float>(deg), rolled);
                const Try t = HoldAt(fs.sc, s, rolled, 45);
                ++n;
                if (!t.last.lineShell || t.last.gloveBlend < 0.999f)
                    continue;
                ++on;
                float off = RollOn(gun, 0.0f, t.last.shellOnGun) - own.roll[s];
                off -= 360.0f * std::round(off / 360.0f);
                most = std::fmax(most, std::fabs(off));
                if (s == 0) {  // (the glove holds the very shell drawn; the right's hold is E's)
                    HeldBy(own, t.last.gloveOnGun, held);
                    for (int i = 0; i < 12; ++i)
                        glued = std::fmax(glued, std::fabs(held[i] - t.last.shellOnGun[i]));
                }
            }
        Check(on == n && most <= own.rollBy + 0.1f && glued < 1e-4f, RowName(name, "A").s,
              "its own hand, rolled every 30 degrees, either hand, at the mouth: on the way %d of %d, drawn at most %.1f degrees (its %.0f) from the game's own "
              "roll there, the glove on the shell it's drawn on", on, n, most, own.rollBy);
    }
    // (B) Pushed on up the way at 0.3 m/s, either hand. (C) Off it: held there 5 cm up, past where the glove is drawn, then taken back down at 0.3 m/s; and
    // taken away at 1 m/s.
    constexpr int kBackAt = 60;
    for (int c = 0; c < 2; ++c) {
        int good = 0, shut = 0, waited = 0;
        float upMost[2] = {}, shellMost[2] = {}, openAt[2] = {}, openGap[2] = {}, strayed = 0.0f, stepMost = 0.0f;
        for (int s = 0; s < 2; ++s) {
            FScene fs(gun, s);
            HoldAt(fs.sc, s, mouth, 30);
            bool caught = false, closed = true, left = false, gone = false;
            float leftFor = 0.0f, leftAt[3] = {};
            const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
            for (int i = 1; i <= 120 && !gone; ++i) {
                float on[12];
                if (c == 0 && i > kBackAt)
                    OnWayOf(gun, 0.05f - 0.3f * static_cast<float>(i - kBackAt) * kDt, on);
                else
                    ShellOnPath(gun, std::fmin(0.3f * static_cast<float>(i) * kDt, 0.05f), on);
                if (c == 1 && left)
                    Shifted(on, 0.0f, -std::fmin(1.0f * leftFor, 0.25f), 0.0f, on);
                fs.sc.HandWithShell(s, on, 1.0f);
                const Result r = fs.sc.Step();
                caught = caught || r.caught;
                const float* drawn = r.lineShell ? r.shellOnGun : r.slideShell ? r.slideOnGun : nullptr;
                float u = length, off = 0.0f, middle[3];
                if (drawn)
                    u = UOf(gun, drawn, off), shellMost[s] = std::fmax(shellMost[s], u);
                const bool wasLeft = left;
                left = left || (caught && (!drawn || u >= own.upTo + own.clear - 1e-4f));
                // The shell its glove would hold, along the way (the left's hold; the right's glove is told by its shell till that's caught).
                if (s == 0 && r.gloveBlend >= 0.999f && !left) {
                    float held[12], heldOff = 0.0f;
                    HeldBy(own, r.gloveOnGun, held);
                    const float heldU = UOf(gun, held, heldOff);
                    if (heldOff < 0.0005f)
                        upMost[0] = std::fmax(upMost[0], heldU);
                }
                Transform(r.gloveOnGun, bind, middle);
                if (left && !wasLeft)
                    std::memcpy(leftAt, middle, sizeof(leftAt));
                if (!left)
                    closed = closed && r.fingersShare >= 0.999f && r.fingers == (caught ? own.loose : own.fingers);
                else if (c == 0 && i <= kBackAt)  // (pushed on past it: where it left the shell, its fingers as they were)
                    waited += r.gloveBlend >= 0.999f && r.fingersShare >= 0.999f && r.side == s ? 1 : 0, strayed = std::fmax(strayed, Distance(middle, leftAt));
                else
                    leftFor += kDt, stepMost = std::fmax(stepMost, r.gloveStep);
                if (left && r.fingersShare < 0.999f && openAt[s] == 0.0f)
                    openAt[s] = leftFor, openGap[s] = r.gloveBlend >= 0.999f ? Distance(middle, leftAt) : 1.0f;
                gone = left && r.fingersShare < 0.05f;
            }
            shut += closed ? 1 : 0;
            good += caught && gone && upMost[0] <= own.upTo + 0.0006f ? 1 : 0;
        }
        if (c == 0)
            Check(good == 2 && shut == 2 && upMost[0] > own.upTo - 0.002f && shellMost[0] > own.upTo + own.clear, RowName(name, "B").s,
                  "pushed on up the way at 0.3 m/s: caught, the glove never further up it than %.1f cm (its %.0f), the shell on out of it, the pinch closed on it "
                  "(loose as it slides out) till it was %.1f cm past that (%d of 2 hands)", upMost[0] * 100.0f, own.upTo * 100.0f, own.clear * 100.0f, shut);
        // (Its fingers open once it's 3 cm from where it left the shell.)
        bool openRight = true;
        for (int s = 0; s < 2; ++s)
            openRight = openRight && openAt[s] > 0.0f && openAt[s] < (c == 0 ? 0.35f : 0.25f) && openGap[s] >= 0.03f;
        if (c == 0)
            Check(good == 2 && openRight && waited >= 2 * 30 && strayed < 0.0005f && stepMost < 0.01f, RowName(name, "C").s,
                  "off the shell, the hand held on 5 cm up the way: it waits where it left the shell, its fingers closed (%d frames, %.2f mm off it at the most); the "
                  "hand taken back down at 0.3 m/s: it goes with it, %.2f cm a frame beyond it at the most, its fingers open %.2f and %.2f s later (the left's, the "
                  "right's), 3 cm off at the least", waited, strayed * 1000.0f, stepMost * 100.0f, openAt[0], openAt[1]);
        else
            Check(good == 2 && openRight, RowName(name, "C2").s,
                  "off the shell, the hand taken away at 1 m/s: its fingers open %.2f and %.2f s later, 3 cm off at the least", openAt[0], openAt[1]);
    }
    // (C3) Pushed straight on up through the gun, 20 cm, kept there 0.3 s and taken back down. One gone 15 cm up and 5 cm out beside the gun meanwhile, or
    // 30 cm up, isn't waited for.
    {
        constexpr float kUp[3] = {0.20f, 0.15f, 0.30f}, kOut[3] = {0.0f, 0.05f, 0.0f};
        int n = 0, waited = 0, back = 0, followed = 0;
        float strayed = 0.0f, stepMost = 0.0f, way[3];
        WayOf(gun, way);
        for (int s = 0; s < 2; ++s)
            for (int c = 0; c < 3; ++c) {
                FScene fs(gun, s);
                HoldAt(fs.sc, s, mouth, 30);
                const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
                const int there = static_cast<int>(kUp[c] / (0.7f * kDt)) + 1 + 22;  // (up at 0.7 m/s, then 0.3 s)
                float leftAt[3] = {};
                bool caught = false, left = false;
                Result r;
                for (int i = 1; i <= there + 60; ++i) {
                    float up = std::fmin(0.7f * static_cast<float>(i) * kDt, kUp[c]), middle[3], on[12];
                    if (c == 0 && i > there)
                        up = std::fmax(kUp[c] - 0.7f * static_cast<float>(i - there) * kDt, -0.10f);
                    const float out = kOut[c] * std::fmin(up / 0.10f, 1.0f) * (s == 1 ? -1.0f : 1.0f);
                    Shifted(mouth, way[0] * up + out, way[1] * up, way[2] * up, on);
                    fs.sc.HandWithShell(s, on, 1.0f);
                    r = fs.sc.Step();
                    caught = caught || r.caught;
                    Transform(r.gloveOnGun, bind, middle);
                    float off = 0.0f;
                    const bool gone = caught && !(r.slideShell && UOf(gun, r.slideOnGun, off) < own.upTo + own.clear - 1e-4f);
                    if (gone && !left)
                        left = true, std::memcpy(leftAt, middle, sizeof(leftAt));
                    if (c != 0 || !left)
                        continue;
                    if (up > own.upTo + 0.005f)
                        ++n, waited += r.side == s && r.gloveBlend >= 0.999f && r.fingersShare >= 0.999f ? 1 : 0, strayed = std::fmax(strayed, Distance(middle, leftAt));
                    else
                        stepMost = std::fmax(stepMost, r.gloveStep);
                }
                back += c == 0 && left && r.gloveBlend <= 0.0f && r.fingersShare < 0.05f ? 1 : 0;
                followed += c != 0 && left && r.gloveBlend <= 0.0f ? 1 : 0;
            }
        Check(n >= 2 * 40 && waited == n && strayed < 0.0005f && back == 2 && stepMost < 0.01f && followed == 4, RowName(name, "C3").s,
              "the hand pushed on 20 cm up through the gun, kept there 0.3 s and taken back down, either hand: the glove waits where it left the shell, closed, %d of %d "
              "frames, %.2f mm off it at the most, then back on the hand (%d of 2), %.2f cm a frame beyond it at the most; one gone 15 cm up and 5 cm out beside the "
              "gun, or 30 cm up: followed %d of 4", waited, n, strayed * 1000.0f, back, stepMost * 100.0f, followed);
    }
    // (D) Told, and taken back, with a shell in the hand.
    {
        g_ownHold = nullptr;
        FScene fs(gun);
        float under[12];
        Shifted(mouth, 0.0f, -0.15f, 0.0f, under);
        const auto held = [&](float squeeze) {
            fs.sc.HandWithShell(0, under, squeeze);
            return fs.sc.Step();
        };
        const bool pinch0 = held(1.0f).fingers == shellposes::kFingers;
        SetOwnHold(&own);
        Result r;
        for (int i = 0; i < 20; ++i)
            r = held(1.0f);
        const bool kept = r.handShell && r.fingers == shellposes::kFingers;
        held(0.0f);
        held(0.0f);
        const bool next = TakeShell(fs.sc, 0).fingers == own.fingers;
        SetOwnHold(nullptr);
        for (int i = 0; i < 20; ++i)
            r = held(1.0f);
        const bool keptOwn = r.handShell && r.fingers == own.fingers;
        held(0.0f);
        held(0.0f);
        const bool back = TakeShell(fs.sc, 0).fingers == shellposes::kFingers;
        g_ownHold = &own;
        Check(pinch0 && kept && next && keptOwn && back, RowName(name, "D").s,
              "told with a shell in the pinch: that one stays in it (%d), the next in its own hand (%d); taken back with one in that: it stays (%d), the next in "
              "the pinch (%d)", kept ? 1 : 0, next ? 1 : 0, keptOwn ? 1 : 0, back ? 1 : 0);
    }
    // (E) The right hand is the left's mirror.
    {
        FScene fs(gun);
        float view[12], apart = 0.0f;
        Compose(kGunPose, mouth, view);
        float at[2][2][3];
        for (int s = 0; s < 2; ++s) {
            float glove[12], inverse[12], inGlove[12];
            GloveFor(s, view, glove);
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j)
                    inverse[i * 4 + j] = glove[j * 4 + i];
                inverse[i * 4 + 3] = -(glove[i] * glove[3] + glove[4 + i] * glove[7] + glove[8 + i] * glove[11]);
            }
            Compose(inverse, view, inGlove);
            Transform(inGlove, gun.baseOnBone, at[s][0]);
            Transform(inGlove, gun.noseOnBone, at[s][1]);
        }
        for (int e = 0; e < 2; ++e) {
            const float mirrored[3] = {-at[0][e][0], at[0][e][1], at[0][e][2]};
            apart = std::fmax(apart, Distance(mirrored, at[1][e]));
        }
        Check(apart < 1e-4f, RowName(name, "E").s, "the right hand the left's mirror: the shell's base and nose %.3f mm from the mirrored places", apart * 1000.0f);
    }
    // (F) shellcatch 0.
    {
        Start();
        Scene sc;
        sc.f.gun = &gun;
        sc.f.forgiving = false;
        sc.measure = false;
        TakeShell(sc, 0);
        float on[12], glove = 0.0f, shell = 0.0f, rollMost = 0.0f;
        Shifted(mouth, 0.0f, -0.10f, -0.02f, on);
        sc.HandWithShell(0, on, 1.0f);
        sc.Step();
        int frames = 0;
        bool loaded = false;
        for (int i = 0; i < 90 && !loaded; ++i) {
            OnWayOf(gun, -0.005f + 0.3f * static_cast<float>(i) * kDt, on);
            sc.HandWithShell(0, on, 1.0f);
            const Result r = sc.Step();
            loaded = r.loaded;
            if (!r.lineShell || r.gloveBlend < 0.999f)
                continue;
            ++frames;
            float held[12], off = 0.0f;
            HeldBy(own, r.gloveOnGun, held);
            glove = std::fmax(glove, UOf(gun, held, off));
            const float u = UOf(gun, r.shellOnGun, off);
            shell = std::fmax(shell, u);
            rollMost = std::fmax(rollMost, std::fabs(RollOn(gun, u, r.shellOnGun) - own.roll[0]));
        }
        Check(loaded && frames > 3 && glove <= own.upTo + 0.0006f && shell > glove + 0.01f && rollMost < 0.5f, RowName(name, "F").s,
              "shellcatch 0: home (%d), its glove no further up the way than %.1f cm over %d frames, the shell on to %.1f, rolled as the game's lies there "
              "(%.1f degrees off)", loaded ? 1 : 0, glove * 100.0f, frames, shell * 100.0f, rollMost);
    }
    // (G) The other gun's own frames with this one's hold told.
    {
        int frames = 0, same = 0, taken = 0, home = 0;
        for (int forg = 0; forg < 2; ++forg) {
            static Result was[1440];
            for (int told = 0; told < 2; ++told) {
                g_ownHold = told ? &own : nullptr;
                Start();
                Scene sc;
                sc.f.gun = &other;
                sc.f.forgiving = forg == 1;
                for (int i = 0; i < 1440; ++i) {
                    float on[12], squeeze = 0.0f;
                    bool belly = false;
                    CatchRound(other, std::fmod(static_cast<float>(i) * kDt, 10.0f), on, squeeze, belly);
                    sc.HandWithShell(i < 720 ? 0 : 1, on, squeeze);
                    sc.f.gunHand = i < 720 ? 1 : 0;
                    sc.f.hand[i < 720 ? 0 : 1].forceBelly = belly;
                    sc.f.hand[i < 720 ? 1 : 0].forceBelly = false;
                    const Result r = sc.Step();
                    if (!told) {
                        was[i] = r;
                        continue;
                    }
                    ++frames, same += SameResult(was[i], r) ? 1 : 0;
                    taken += r.took ? 1 : 0, home += r.loaded ? 1 : 0;
                }
            }
        }
        g_ownHold = &own;
        Check(same == frames && frames == 2880 && taken >= 4 && home >= 2, RowName(name, "G").s,
              "%s hold told: %d of %d frames bit for bit as with none (%d taken, %d home, both catches, both hands)", whose, same, frames, taken, home);
    }
    // (H) The next shell taken while the hand is still on the last.
    {
        FScene fs(gun);
        float under[12], way[3];
        WayOf(gun, way);
        Shifted(mouth, -0.03f * way[0], -0.03f * way[1], -0.03f * way[2], under);
        HoldAt(fs.sc, 0, under, 2);
        fs.sc.HandWithShell(0, under, 0.0f);
        const Result let = fs.sc.Step();
        fs.sc.Step();
        const Result took = TakeShell(fs.sc, 0);
        int both = 0, shut = 0, n = 0, easedAt = -1;
        for (int i = 0; i < 60 && easedAt < 0; ++i) {
            const Result r = fs.sc.Step();
            ++n;
            both += r.slideShell && r.handShell ? 1 : 0;
            shut += r.fingersShare >= 0.999f ? 1 : 0;
            if (r.gloveBlend <= 0.0f)
                easedAt = i;
        }
        Check(let.slidIn && took.took && both >= 1 && shut == n && easedAt >= 0 && easedAt <= 37, RowName(name, "H").s,
              "the next shell taken while the hand is still on the last: both drawn %d frames, the pinch closed throughout, the glove back on the hand %.2f s later",
              both, (easedAt + 1) * kDt);
    }
    // (I) Pulled back down the port's line at 0.3 m/s, either hand.
    {
        float backMost[2] = {}, handBack[2] = {}, stepMost = 0.0f, way[3], base0[3];
        int out = 0, early = 0;
        WayOf(gun, way);
        Transform(mouth, gun.baseOnBone, base0);
        for (int s = 0; s < 2; ++s) {
            FScene fs(gun, s);
            HoldAt(fs.sc, s, mouth, 30);
            for (int i = 1; i <= 40; ++i) {
                float on[12];
                OnWayOf(gun, -0.3f * static_cast<float>(i) * kDt, on);
                fs.sc.HandWithShell(s, on, 1.0f);
                const Result r = fs.sc.Step();
                stepMost = std::fmax(stepMost, r.gloveStep);
                if (r.pulledOut) {
                    ++out, handBack[s] = 0.3f * static_cast<float>(i) * kDt;
                    break;
                }
                float base[3];
                Transform(r.shellOnGun, gun.baseOnBone, base);
                const float back = -((base[0] - base0[0]) * way[0] + (base[1] - base0[1]) * way[1] + (base[2] - base0[2]) * way[2]);
                early += r.lineShell ? 0 : 1;
                backMost[s] = std::fmax(backMost[s], back);
            }
        }
        const float least = std::fmin(backMost[0], backMost[1]), most = std::fmax(backMost[0], backMost[1]);
        Check(out == 2 && early == 0 && most <= own.downTo + 0.0005f && least >= own.downTo - 0.0005f && stepMost < 0.01f, RowName(name, "I").s,
              "pulled back down the port's line at 0.3 m/s, either hand: drawn %.1f and %.1f cm back at the most (its %.0f), out %d of 2 once the hand was %.1f and "
              "%.1f cm back, the glove never more than %.2f cm a frame beyond the hand's own", backMost[0] * 100.0f, backMost[1] * 100.0f, own.downTo * 100.0f, out,
              handBack[0] * 100.0f, handBack[1] * 100.0f, stepMost * 100.0f);
    }
    // (J) Brought up to the mouth from 25 cm under it in 0.21 s, rolled 30 and 60 degrees either way from the game's own, either hand: turned first, where it
    // went on, then up.
    {
        float movedMost = 0.0f, leftMost = 0.0f, stepMost = 0.0f, turnMost = 0.0f;
        int on = 0, n = 0, turning = 0, rising = 0;
        const float mid[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f, (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
        for (int s = 0; s < 2; ++s)
            for (const float off : {-60.0f, -30.0f, 30.0f, 60.0f}) {
                FScene fs(gun, s);
                float rolled[12], from[3] = {};
                Rolled(gun, mouth, off, rolled);  // (GloveFor has the game's own roll there in it already)
                ++n;
                bool went = false;
                for (int i = 0; i < 75; ++i) {
                    float now[12];
                    std::memcpy(now, rolled, sizeof(now));
                    const float k = std::fmin(static_cast<float>(i) / 15.0f, 1.0f), down = 1.0f - k * k * (3.0f - 2.0f * k);
                    now[7] -= 0.25f * down, now[11] -= 0.20f * down;
                    fs.sc.HandWithShell(s, now, 1.0f);
                    const Result r = fs.sc.Step();
                    if (!r.lineShell)
                        continue;
                    float at[3], way[12];
                    Transform(r.shellOnGun, mid, at);
                    if (!went) {  // (the frame it goes on in: the hand's own place and turn)
                        went = true, ++on;
                        std::memcpy(from, at, sizeof(from));
                        continue;
                    }
                    stepMost = std::fmax(stepMost, r.gloveStep), turnMost = std::fmax(turnMost, r.gloveStepTurn);
                    ShellOnPath(gun, 0.0f, way);
                    const float moved = std::sqrt((at[0] - from[0]) * (at[0] - from[0]) + (at[1] - from[1]) * (at[1] - from[1]) + (at[2] - from[2]) * (at[2] - from[2]));
                    float roll = RollOn(gun, 0.0f, r.shellOnGun) - own.roll[s];
                    roll -= 360.0f * std::round(roll / 360.0f);
                    const float left = std::fmax(0.0f, std::fabs(roll) - own.rollBy);
                    if (left > 0.5f)
                        ++turning, movedMost = std::fmax(movedMost, moved);
                    if (moved > 0.0005f)
                        ++rising, leftMost = std::fmax(leftMost, left);
                }
            }
        Check(on == n && turning >= n * 2 && rising >= n * 2 && movedMost < 0.0005f && leftMost < 0.5f && stepMost < 0.01f && turnMost < 13.0f, RowName(name, "J").s,
              "brought up rolled 30 and 60 degrees either way from its own, either hand: on the way %d of %d; while it still turned (%d frames) its shell's middle "
              "had moved %.2f mm at the most from where it went on, and once it moved (%d frames) %.2f degrees of the turn were left; at most %.2f cm and %.1f "
              "degrees a frame beyond the hand's own", on, n, turning, movedMost * 1000.0f, rising, leftMost, stepMost * 100.0f, turnMost);
    }
    // (K) Rolled 170 to 178 degrees from the game's own, either way, and rolling on 72 more, past half a turn, in 0.2 s as it's pulled in, either hand:
    // turned on the way round it began, however far (by the shorter way chosen again each frame the glove went over to the other way's place in one).
    {
        float stepMost = 0.0f, turnMost = 0.0f, leftMost = 0.0f;
        int on = 0, n = 0;
        for (int s = 0; s < 2; ++s)
            for (const float off : {-178.0f, -177.0f, -170.0f, 170.0f, 177.0f, 178.0f}) {
                FScene fs(gun, s);
                float now[12];
                Rolled(gun, mouth, off, now);
                HoldAt(fs.sc, s, now, 1);
                ++n;
                Result r;
                for (int i = 1; i <= 60; ++i) {
                    Rolled(gun, mouth, off + (off > 0.0f ? 360.0f : -360.0f) * std::fmin(static_cast<float>(i) * kDt, 0.2f), now);
                    fs.sc.HandWithShell(s, now, 1.0f);
                    r = fs.sc.Step();
                    stepMost = std::fmax(stepMost, r.gloveStep), turnMost = std::fmax(turnMost, r.gloveStepTurn);
                }
                if (!r.lineShell || r.gloveBlend < 0.999f)
                    continue;
                ++on;
                float left = RollOn(gun, 0.0f, r.shellOnGun) - own.roll[s];
                left -= 360.0f * std::round(left / 360.0f);
                leftMost = std::fmax(leftMost, std::fabs(left));
            }
        Check(on == n && leftMost <= own.rollBy + 0.1f && stepMost < stepK && turnMost < 13.0f, RowName(name, "K").s,
              "rolled 170 to 178 degrees from its own and rolling on 72 more as it's pulled in, either way, either hand: on the way %d of %d, %.1f "
              "degrees from the game's own roll at the end (its %.0f), at most %.2f cm and %.1f degrees a frame beyond the hand's own", on, n, leftMost, own.rollBy,
              stepMost * 100.0f, turnMost);
    }
    // (L) Let go of straight from the hand as it comes to the port, rolled 0, 30 and 60 degrees either way, either hand: the hand goes with the shell, turned first,
    // then up, by the law for the hand on it. (L2) The same with an earlier shell's hand eased off far from the port, in a frame of 0.12 and 0.24 s: the shell is
    // on the way and out of the fingers at once, and the hand goes back from where it held that very shell, never from the earlier one's last place.
    for (int c = 0; c < 2; ++c) {
        float stepMost = 0.0f, turnMost = 0.0f, offMost = 0.0f;
        int slid = 0, home = 0, n = 0;
        for (int s = 0; s < 2; ++s)
            for (const float off : {-60.0f, -30.0f, 0.0f, 30.0f, 60.0f}) {
                FScene fs(gun, s);
                float at[12], far[12];
                Rolled(gun, mouth, off, at);
                Shifted(at, 0.0f, -0.12f, -0.03f, far);
                ++n;
                if (c == 1) {  // (an earlier one let go of there, its hand at the belly for the next while its glove still eases back onto it)
                    HoldAt(fs.sc, s, at, 2);
                    fs.sc.HandWithShell(s, at, 0.0f);
                    fs.sc.Steps(6);
                    TakeShell(fs.sc, s);
                    fs.sc.Steps(40);
                }
                fs.sc.HandWithShell(s, far, 1.0f);
                fs.sc.Step();
                fs.sc.HandWithShell(s, at, 0.0f);
                fs.sc.f.dt = c == 0 ? kDt : std::fabs(off) > 45.0f ? 0.24f : 0.12f;
                const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
                for (int i = 0; i < 80; ++i) {
                    const Result r = fs.sc.Step();
                    fs.sc.f.dt = kDt;
                    slid += r.slidIn ? 1 : 0, home += r.loaded ? 1 : 0;
                    if (i > 0 || c == 0)  // (the long frame's own step is as long as it is)
                        stepMost = std::fmax(stepMost, r.gloveStep), turnMost = std::fmax(turnMost, r.gloveStepTurn);
                    if (r.gloveBlend <= 0.0f)
                        continue;
                    float drawn[12], from[3], hand[3];
                    Compose(kGunPose, r.gloveOnGun, drawn);
                    Transform(drawn, bind, from);
                    Transform(fs.sc.f.hand[s].glove, bind, hand);
                    offMost = std::fmax(offMost, Distance(from, hand));
                }
            }
        Check(slid == n && home == n && stepMost < 0.0101f && turnMost < 13.1f && offMost < 0.10f, c == 0 ? RowName(name, "L").s : RowName(name, "L2").s,
              c == 0 ? "let go of straight from the hand at the port, rolled 0, 30 and 60 degrees either way, either hand: %d of %d slid, %d home, the glove at most "
                       "%.2f cm and %.1f degrees a frame beyond the hand's own, never more than %.1f cm off it"
                     : "the same with an earlier shell's hand eased off far away, in a frame of 0.12 and 0.24 s: %d of %d slid, %d home, then at most %.2f cm and %.1f "
                       "degrees a frame, the glove never more than %.1f cm off the hand (at the earlier one's last place: 45)",
              slid, n, home, stepMost * 100.0f, turnMost, offMost * 100.0f);
    }
    // (M) Brought 3 to 4.5 cm up the way while nothing loads (the game's reload on), let go of as it does again: from where it is, never back to the fingers' 2 cm
    // in one frame.
    {
        float stepMost = 0.0f, turnMost = 0.0f;
        int slid = 0, n = 0;
        for (int s = 0; s < 2; ++s)
            for (const float u : {0.030f, 0.045f}) {
                FScene fs(gun, s);
                float at[12];
                OnWayOf(gun, u, at);
                fs.sc.f.canLoad = false;
                HoldAt(fs.sc, s, at, 5);
                ++n;
                fs.sc.f.canLoad = true;
                fs.sc.HandWithShell(s, at, 0.0f);
                for (int i = 0; i < 80; ++i) {
                    const Result r = fs.sc.Step();
                    slid += r.slidIn ? 1 : 0;
                    stepMost = std::fmax(stepMost, r.gloveStep), turnMost = std::fmax(turnMost, r.gloveStepTurn);
                }
            }
        Check(slid == n && stepMost < 0.0101f && turnMost < 13.1f, RowName(name, "M").s,
              "brought 3 and 4.5 cm up the way while nothing loads and let go of as it does again, either hand: %d of %d slid, the glove at most %.2f cm and %.1f "
              "degrees a frame beyond the hand's own", slid, n, stepMost * 100.0f, turnMost);
    }
    g_ownHold = nullptr;
}
void T15() { InOwnHand(r870rows::kShells, r870rows::kShellHold, "T15", true, kM1014, "the M1014 with the 870's"); }
void T17() { InOwnHand(kM1014, m1014rows::kShellHold, "T17", false, r870rows::kShells, "the 870 with the M1014's"); }
void T18() { InOwnHand(kM1014, shellmix::kR870HandOnM1014, "T18", false, r870rows::kShells, "the 870 with the 870's hand on the M1014's shell"); }
// (K: the M1014's hand lies 11 cm from the shell's middle, the 870's own 9.4; rolled half a turn from its own as it's pulled in, the pull's 0.5 s at the
// most, kPullMost, has its glove 1.02 cm a frame beyond the hand at the peak, where the 870's own is 0.99: its bound 1.05 cm. What K is there for, a
// glove flipped round the other way in one frame, 10 to 14 cm (shellload's TurnInPlace), it still catches.)
void T19() { InOwnHand(r870rows::kShells, shellmix::kM1014HandOn870, "T19", true, kM1014, "the M1014 with the M1014's hand on the 870's shell", 0.0105f); }

// T20: both shotguns' hands on their shells by turns.
// The shell's bone in a glove as shellload has it in a hand (its MakeHold): the hand lined up on this gun's shell, the right the left's mirror about the
// shell's line.
void InGloveOf(const Gun& gun, const OwnHold& own, int s, float* out) {
    const float move[12] = {1, 0, 0, own.lineUp[0], 0, 1, 0, own.lineUp[1], 0, 0, 1, own.lineUp[2]};
    float left[12];
    Compose(own.shellInGlove, move, left);
    if (s == 0) {
        std::memcpy(out, left, sizeof(left));
        return;
    }
    left[1] = -left[1], left[2] = -left[2], left[3] = -left[3], left[4] = -left[4], left[8] = -left[8];
    const float line[12] = {1, 0, 0, -2.0f * gun.baseOnBone[0], 0, 1, 0, 0, 0, 0, 1, 0};
    Compose(left, line, out);
}
float MostApart(const float* a, const float* b) {
    float most = 0.0f;
    for (int i = 0; i < 12; ++i)
        most = std::fmax(most, std::fabs(a[i] - b[i]));
    return most;
}
// What a run of shells saw.
struct MixSeen {
    int taken = 0, frames = 0, wrongHold = 0, wrongFingers = 0, home[2] = {}, dropped[2] = {}, putBack[2] = {}, inOther = 0;  // ([0] its own's, [1] the other's)
    float inGlove = 0.0f, glued = 0.0f;
    std::vector<Result> all;
};
// One shell by the hand s, which should be in `want`: taken at the belly, carried up under the loading port, then onto the way at its mouth and pushed
// up it home and the hand taken away (end 0), or let go of under the gun, falling (1), or put back at the belly (2). Every frame from its take on seen
// (the hand's frame at the belly before it is the last shell's).
void Journey(Scene& sc, const Gun& gun, int s, const OwnHold& want, const OwnHold* other, int end, MixSeen& m) {
    const int which = other && &want == other ? 1 : 0;
    const auto see = [&](const Result& r) {
        ++m.frames;
        m.all.push_back(r);
        if (r.hold != &want)
            ++m.wrongHold;
        if (r.handShell && r.side == s) {
            float in[12];
            InGloveOf(gun, want, s, in);
            m.inGlove = std::fmax(m.inGlove, MostApart(in, r.shellInGlove));
        }
        if (r.lineShell && r.side == s && s == 0 && r.gloveBlend >= 0.999f) {
            float held[12];
            HeldBy(want, r.gloveOnGun, held);
            m.glued = std::fmax(m.glued, MostApart(held, r.shellOnGun));
        }
        if (r.fingersShare > 0.0f && r.fingers != want.fingers && r.fingers != want.loose)
            ++m.wrongFingers;
    };
    sc.f.gunHand = 1 - s;
    sc.HandAtPoint(s, kBellyRoom, 0.0f);
    sc.Step();
    sc.HandAtPoint(s, kBellyRoom, 1.0f);
    const Result took = sc.Step();
    see(took);
    m.taken += took.took ? 1 : 0;
    m.inOther += took.took && other && took.hold == other ? 1 : 0;
    float mouth[12], on[12];
    ShellOnPath(gun, 0.0f, mouth);
    for (int i = 0; i <= 20; ++i) {  // (carried up to 12 cm under the mouth)
        Shifted(mouth, 0.0f, -0.30f + 0.18f * static_cast<float>(i) / 20.0f, -0.05f, on);
        sc.HandWithShell(s, on, 1.0f);
        see(sc.Step());
    }
    if (end == 1) {
        sc.HandWithShell(s, on, 0.0f);
        const Result r = sc.Step();
        see(r);
        m.dropped[which] += r.letGo && r.dropFromHand ? 1 : 0;
        for (int i = 0; i < 10; ++i)
            see(sc.Step());
        return;
    }
    if (end == 2) {
        sc.HandAtPoint(s, kBellyRoom, 1.0f);
        see(sc.Step());
        sc.HandAtPoint(s, kBellyRoom, 0.0f);
        const Result r = sc.Step();
        see(r);
        m.putBack[which] += r.putBack ? 1 : 0;
        return;
    }
    for (int i = 0; i < 30; ++i) {
        sc.HandWithShell(s, mouth, 1.0f);
        see(sc.Step());
    }
    bool loaded = false;
    for (int i = 1; i <= 120 && !loaded; ++i) {
        OnWayOf(gun, std::fmin(0.3f * static_cast<float>(i) * kDt, 0.05f), on);
        sc.HandWithShell(s, on, 1.0f);
        const Result r = sc.Step();
        see(r);
        loaded = r.loaded;
    }
    for (int i = 0; i < 45; ++i) {  // (let go of, the hand taken away: the glove eases off it)
        sc.HandAtPoint(s, kAway, 0.0f);
        see(sc.Step());
    }
    m.home[which] += loaded ? 1 : 0;
}
// A gun's shells, its own hand told and the other (or none), from a Clear: eight of them by the hands in `hands` (0 left, 1 right; 2: the left, the
// right by turns): home, home, dropped, dropped, put back, put back, home, home (by turns, each end in each hand).
MixSeen MixRun(const Gun& gun, const OwnHold& own, const OwnHold* other, int hands) {
    g_ownHold = &own, g_otherHold = other;
    Start();
    Scene sc;
    sc.f.gun = &gun;
    sc.f.forgiving = true;
    sc.measure = false;
    MixSeen m;
    constexpr int kEnds[8] = {0, 0, 1, 1, 2, 2, 0, 0};
    for (int k = 0; k < 8; ++k) {
        const int s = hands == 2 ? k % 2 : hands;
        const OwnHold& want = other && k % 2 ? *other : own;
        Journey(sc, gun, s, want, other, kEnds[k], m);
    }
    g_ownHold = g_otherHold = nullptr;
    return m;
}
// The scripted round of row G (CatchRound, both hands, both catches): every frame of it with these told, from a Clear.
void RoundWith(const Gun& gun, const OwnHold* own, const OwnHold* other, std::vector<Result>& out) {
    out.clear();
    for (int forg = 0; forg < 2; ++forg) {
        Clear();
        SetHold(shellposes::kShellInGlove, shellposes::kFingers);
        SetOwnHold(own, other);
        Scene sc;
        sc.f.gun = &gun;
        sc.f.forgiving = forg == 1;
        sc.measure = false;
        for (int i = 0; i < 1440; ++i) {
            float on[12], squeeze = 0.0f;
            bool belly = false;
            CatchRound(gun, std::fmod(static_cast<float>(i) * kDt, 10.0f), on, squeeze, belly);
            sc.HandWithShell(i < 720 ? 0 : 1, on, squeeze);
            sc.f.gunHand = i < 720 ? 1 : 0;
            sc.f.hand[i < 720 ? 0 : 1].forceBelly = belly;
            sc.f.hand[i < 720 ? 1 : 0].forceBelly = false;
            out.push_back(sc.Step());
        }
    }
}
int SameFrames(const std::vector<Result>& a, const std::vector<Result>& b) {
    int same = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); ++i)
        same += SameResult(a[i], b[i]) ? 1 : 0;
    return a.size() == b.size() ? same : -1;
}
void T20() {
    struct Pair {
        const Gun* gun;
        const OwnHold *own, *other;
        const char *name, *row;
    };
    const Pair pairs[2] = {{&kM1014, &m1014rows::kShellHold, &shellmix::kR870HandOnM1014, "the M1014", "M"},
                           {&r870rows::kShells, &r870rows::kShellHold, &shellmix::kM1014HandOn870, "the 870", "R"}};
    for (const Pair& p : pairs) {
        const Gun& gun = *p.gun;
        // (A, B) Each hand alone, then the two by turns.
        MixSeen all;
        int runs = 0;
        for (int hands = 0; hands < 3; ++hands) {
            const MixSeen m = MixRun(gun, *p.own, p.other, hands);
            ++runs;
            all.taken += m.taken, all.frames += m.frames, all.wrongHold += m.wrongHold, all.wrongFingers += m.wrongFingers, all.inOther += m.inOther;
            for (int w = 0; w < 2; ++w)
                all.home[w] += m.home[w], all.dropped[w] += m.dropped[w], all.putBack[w] += m.putBack[w];
            all.inGlove = std::fmax(all.inGlove, m.inGlove), all.glued = std::fmax(all.glued, m.glued);
        }
        Check(all.taken == 24 && all.inOther == 12 && all.wrongHold == 0 && all.wrongFingers == 0 && all.home[0] == 6 && all.home[1] == 6 &&
                  all.inGlove < 1e-6f && all.glued < 1e-4f,
              RowName("T20A", p.row).s,
              "%s, the left hand, the right, the two by turns: %d shells taken, %d in the other's hand, every other one; %d frames, %d in another hand than "
              "the shell was taken in, %d with other fingers; home in its own %d, in the other's %d; the shell in the glove %.1e off that hand's on this "
              "shell, the drawn glove on the drawn shell %.1e", p.name, all.taken, all.inOther, all.frames, all.wrongHold, all.wrongFingers, all.home[0],
              all.home[1], all.inGlove, all.glued);
        Check(all.dropped[0] == 3 && all.dropped[1] == 3 && all.putBack[0] == 3 && all.putBack[1] == 3 && all.wrongHold == 0, RowName("T20B", p.row).s,
              "%s: shells dropped in its own hand %d, in the other's %d; put back at the belly %d, %d: the next taken each time in the other one", p.name,
              all.dropped[0], all.dropped[1], all.putBack[0], all.putBack[1]);
        // (C) The first shell as with "shellmix 0"; "shellmix 0" every shell its own, every frame as with the one hand told alone.
        {
            const MixSeen mix = MixRun(gun, *p.own, p.other, 2), off = MixRun(gun, *p.own, nullptr, 2);
            size_t first = 0, same = 0;
            int took = 0;
            for (size_t i = 0; i < mix.all.size() && i < off.all.size(); ++i) {
                took += mix.all[i].took ? 1 : 0;
                if (took >= 2)
                    break;
                ++first, same += SameResult(mix.all[i], off.all[i]) ? 1 : 0;
            }
            g_ownHold = p.own;
            std::vector<Result> one, none;
            RoundWith(gun, p.own, nullptr, none);
            RoundWith(gun, p.own, p.own, one);  // (the own hand told again as the other: refused, as with none)
            const int asOne = SameFrames(none, one);
            Check(first > 100 && same == first && off.wrongHold == 0 && off.inOther == 0 && off.home[0] == 4 && asOne == static_cast<int>(none.size()),
                  RowName("T20C", p.row).s,
                  "%s: the first shell's %zu frames with \"shellmix\" on %zu bit for bit as with it off; with it off every shell in its own hand (%d in "
                  "another, %d home); the own hand told again as the other, the scripted round's %d of %zu frames as with none",
                  p.name, first, same, off.wrongHold, off.home[0], asOne, none.size());
            g_ownHold = nullptr;
        }
        // (D) The pinch (no own hand told: "shell1014 0", the 870's "unfitted 1"), the other told: as with none. Another gun's hand as the other: as with
        // none.
        {
            std::vector<Result> pinch, pinchOther, own, foreign;
            RoundWith(gun, nullptr, nullptr, pinch);
            RoundWith(gun, nullptr, p.other, pinchOther);
            RoundWith(gun, p.own, nullptr, own);
            const OwnHold* const elsewhere = p.other == &shellmix::kR870HandOnM1014 ? &shellmix::kM1014HandOn870 : &shellmix::kR870HandOnM1014;
            RoundWith(gun, p.own, elsewhere, foreign);
            int taken = 0;
            for (const Result& r : pinchOther)
                taken += r.took ? 1 : 0;
            const int a = SameFrames(pinch, pinchOther), b = SameFrames(own, foreign);
            Check(a == static_cast<int>(pinch.size()) && b == static_cast<int>(own.size()) && taken >= 4, RowName("T20D", p.row).s,
                  "%s: in the pinch with the other told, %d of %zu frames bit for bit as with none (%d taken); its own hand with another gun's told as the "
                  "other, %d of %zu as with none", p.name, a, pinch.size(), taken, b, own.size());
        }
    }
    // (E) Counted for each gun from its first; "shellmix 0" told with a shell in the hand.
    {
        g_ownHold = &m1014rows::kShellHold, g_otherHold = &shellmix::kR870HandOnM1014;
        Start();
        Scene sc;
        sc.f.forgiving = true;
        sc.measure = false;
        MixSeen m14;
        Journey(sc, kM1014, 0, m1014rows::kShellHold, g_otherHold, 0, m14);  // (its own)
        // (Another gun drawn without its count forgotten: the 870 with its two; its first in its own.)
        SetOwnHold(&r870rows::kShellHold, &shellmix::kM1014HandOn870);
        sc.f.gun = &r870rows::kShells;
        MixSeen r870;
        Journey(sc, r870rows::kShells, 0, r870rows::kShellHold, &shellmix::kM1014HandOn870, 0, r870);
        Journey(sc, r870rows::kShells, 1, shellmix::kM1014HandOn870, &shellmix::kM1014HandOn870, 0, r870);
        // (The M1014 again, its count forgotten as ammo.cpp's does at a swap: its first in its own again.)
        Clear();
        SetOwnHold(&m1014rows::kShellHold, &shellmix::kR870HandOnM1014);
        sc.f.gun = &kM1014;
        MixSeen again;
        Journey(sc, kM1014, 1, m1014rows::kShellHold, &shellmix::kR870HandOnM1014, 0, again);
        // (Its second in the other's; "shellmix 0" told while it's in the hand: kept in that till home, the next in its own, and the next.)
        sc.f.gunHand = 1;
        const Result took = TakeShell(sc, 0);
        SetOwnHold(&m1014rows::kShellHold, nullptr);
        float mouth[12];
        ShellOnPath(kM1014, 0.0f, mouth);
        int kept = 0, n = 0;
        bool loaded = false;
        for (int i = 0; i < 30; ++i) {
            sc.HandWithShell(0, mouth, 1.0f);
            const Result r = sc.Step();
            ++n, kept += r.hold == &shellmix::kR870HandOnM1014 ? 1 : 0;
        }
        for (int i = 1; i <= 120 && !loaded; ++i) {
            float on[12];
            OnWayOf(kM1014, std::fmin(0.3f * static_cast<float>(i) * kDt, 0.05f), on);
            sc.HandWithShell(0, on, 1.0f);
            const Result r = sc.Step();
            ++n, kept += r.hold == &shellmix::kR870HandOnM1014 ? 1 : 0;
            loaded = r.loaded;
        }
        MixSeen after;
        Journey(sc, kM1014, 0, m1014rows::kShellHold, nullptr, 0, after);
        Journey(sc, kM1014, 1, m1014rows::kShellHold, nullptr, 0, after);
        g_ownHold = g_otherHold = nullptr;
        Check(m14.wrongHold == 0 && m14.home[0] == 1 && r870.wrongHold == 0 && r870.home[0] + r870.home[1] == 2 && again.wrongHold == 0 && again.home[0] == 1 &&
                  took.took && took.hold == &shellmix::kR870HandOnM1014 && kept == n && loaded && after.wrongHold == 0 && after.home[0] == 2,
              "T20E",
              "the M1014's first in its own (%d), then the 870 drawn: its first in its own, its second in the M1014's (%d, %d home); the M1014 again after "
              "its count was forgotten: its own first (%d); its next in the other's, \"shellmix 0\" told meanwhile: kept in it %d of %d frames, home %d, "
              "the next two in its own (%d)", m14.wrongHold == 0 ? 1 : 0, r870.wrongHold == 0 ? 1 : 0, r870.home[0] + r870.home[1],
              again.wrongHold == 0 ? 1 : 0, kept, n, loaded ? 1 : 0, after.wrongHold == 0 && after.home[0] == 2 ? 1 : 0);
    }
    // (F) The next shell taken while the last still slides in, each gun.
    for (const Pair& p : pairs) {
        g_ownHold = p.own, g_otherHold = p.other;
        FScene fs(*p.gun);
        float mouth[12], under[12], way[3];
        ShellOnPath(*p.gun, 0.0f, mouth);
        WayOf(*p.gun, way);
        Shifted(mouth, -0.03f * way[0], -0.03f * way[1], -0.03f * way[2], under);
        HoldAt(fs.sc, 0, under, 2);
        fs.sc.HandWithShell(0, under, 0.0f);
        const Result let = fs.sc.Step();
        fs.sc.Step();
        const Result took = TakeShell(fs.sc, 0);
        int both = 0, held = 0, n = 0;
        for (int i = 0; i < 30; ++i) {
            const Result r = fs.sc.Step();
            ++n;
            both += r.slideShell && r.handShell ? 1 : 0;
            held += r.hold == p.other && r.fingers == p.other->fingers && r.fingersShare >= 0.999f ? 1 : 0;
        }
        g_ownHold = g_otherHold = nullptr;
        Check(let.slidIn && let.hold == p.own && took.took && took.hold == p.other && both >= 1 && held == n, RowName("T20F", p.row).s,
              "%s: the next shell taken while the last (in its own hand) still slides in: in the other's at once (%d), both drawn %d frames, that hand's "
              "fingers closed on it %d of %d", p.name, took.hold == p.other ? 1 : 0, both, held, n);
    }
}
// T16: the M1014's own hands on its bolt handle.
// A hand of side's with a real one's wrist (heldtest.h: over the gun to a handle on its right, or from under it; the right's the mirror image), its middle
// at a point of the gun; turned further about the gun's length by roll (degrees).
void WristOnGun(Scene& sc, int s, bool below, const float* middle, float squeeze, float roll = 0.0f) {
    float turn[9], onGun[12], at[3];
    heldtest::LeverWrist(false, below, turn);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            onGun[i * 4 + j] = turn[i * 3 + j] * (s == 1 ? (i == 0 ? -1.0f : 1.0f) * (j == 0 ? -1.0f : 1.0f) : 1.0f);
    onGun[3] = onGun[7] = onGun[11] = 0.0f;
    const float c = std::cos(roll * 0.0174533f), n = std::sin(roll * 0.0174533f);
    const float about[12] = {c, -n, 0, 0, n, c, 0, 0, 0, 0, 1, 0};
    Compose(about, onGun, onGun);
    const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
    Transform(onGun, bind, at);
    for (int i = 0; i < 3; ++i)
        onGun[i * 4 + 3] = middle[i] - at[i];
    HandIn& h = sc.f.hand[s];
    Compose(kGunPose, onGun, h.glove);
    Transform(h.glove, bind, h.gripRoom);
    h.tracked = true;
    h.squeeze = squeeze;
    h.touches = 0;
}
// The most two placings are apart (their turns' numbers and their places alike).
float Apart(const float* a, const float* b) {
    float most = 0.0f;
    for (int i = 0; i < 12; ++i)
        most = std::fmax(most, std::fabs(a[i] - b[i]));
    return most;
}
void T16() {
    const char* const kName[2][2] = {{"the left's over the top", "the left's from below"}, {"the right's over the top", "the right's from below"}};
    int drawn = 0, closed = 0, stayed = 0, back = 0, thumbs = 0, there = 0, off = 0, turned = 0;
    float strayMost = 0.0f, shutAt = 0.0f, openAt = 0.0f, backAt = 0.0f, thumbAt = 0.0f, knobMost = 0.0f, middleMost = 0.0f;
    const char* wrong = "";
    for (int s = 0; s < 2; ++s)
        for (int below = 0; below < 2; ++below) {
            const Gun::HandleHand& hand = kGun.handleHand[s][below];
            float want[12];
            const float (*fingers)[12] = nullptr;
            const bool has = HandleGlove(kGun, s, below == 1, want, &fingers) && fingers == hand.fingers;
            // (E) The fitted glove a turn, its hold's own inverse, its hand at the handle.
            const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
            float middle[3];
            Transform(want, bind, middle);
            middleMost = std::fmax(middleMost, Distance(middle, kGun.handle));
            const float det = want[0] * (want[5] * want[10] - want[6] * want[9]) - want[1] * (want[4] * want[10] - want[6] * want[8]) + want[2] * (want[4] * want[9] - want[5] * want[8]);
            turned += has && std::fabs(det - 1.0f) < 1e-3f ? 1 : 0;
            // (A) Taken 2 cm off the knob.
            Start();
            Scene sc;
            sc.f.gunHand = s == 0 ? 1 : 0;
            const float from[3] = {kGun.handle[0] - 0.012f, kGun.handle[1] + (below ? -0.016f : 0.016f), kGun.handle[2]};
            knobMost = std::fmax(knobMost, Distance(from, kGun.handle));
            WristOnGun(sc, s, below == 1, from, 0.0f);
            sc.Step();
            WristOnGun(sc, s, below == 1, from, 1.0f);
            Result r = sc.Step();
            const bool took = r.handleTaken && r.side == s && r.handleBelow == (below == 1) && !r.fist;
            float at = 0.0f;
            bool shutFirst = r.handleShare > 0.6f;  // (its fingers ahead of the glove)
            for (int i = 1; i <= 12; ++i) {
                r = sc.Step();
                shutFirst = shutFirst && (r.handleShare > 0.95f || r.gloveBlend <= 0.5f) && r.handleThumb == r.handleShare;
                if (r.handleShare > 0.95f && r.gloveBlend > 0.999f && at == 0.0f)
                    at = (i + 1) * kDt;
            }
            shutAt = std::fmax(shutAt, at);
            if (took && r.handleFingers == hand.fingers && Apart(r.gloveOnGun, want) < 1e-5f && !r.fist)
                ++drawn;
            else
                wrong = kName[s][below];
            closed += at > 0.0f && shutFirst ? 1 : 0;
            // (B) Drawn back, the hand wandering and turning over.
            bool kept = true;
            for (int i = 1; i <= 24; ++i) {
                const float k = static_cast<float>(i) / 24.0f;
                const float now[3] = {from[0] + 0.02f * std::sin(6.0f * k), from[1] - 0.015f * std::sin(9.0f * k), from[2] - (kGun.travel + 0.01f) * k};
                WristOnGun(sc, s, below == 1, now, 1.0f, (s == 1 ? -170.0f : 170.0f) * k);
                r = sc.Step();
                float expected[12];
                std::memcpy(expected, want, sizeof(expected));
                expected[11] -= r.boltBack;
                strayMost = std::fmax(strayMost, Apart(r.gloveOnGun, expected));
                kept = kept && r.handleFingers == hand.fingers && r.handleShare > 0.95f && r.gloveBlend > 0.999f && !r.fist;
            }
            stayed += kept && r.boltBack > kGun.travel ? 1 : 0;
            // (C) Let go of, the hand taken away.
            const float gone[3] = {from[0] - 0.12f, from[1] + (below ? -0.12f : 0.12f), from[2] - kGun.travel};
            WristOnGun(sc, s, below == 1, gone, 0.0f);
            r = sc.Step();
            const bool let = r.handleLet && r.racked;
            float open = 0.0f, home = 0.0f, thumb = 0.0f;
            bool tucked = r.handleThumb > 0.99f;
            for (int i = 1; i <= 30; ++i) {
                r = sc.Step();
                if (r.handleShare < 0.05f && open == 0.0f)
                    open = (i + 1) * kDt;
                if (r.gloveBlend <= 0.001f && home == 0.0f)
                    home = (i + 1) * kDt;
                tucked = tucked && (home > 0.0f || (r.handleThumb > 0.99f && r.handleFingers == hand.fingers));
                if (r.handleThumb < 0.05f && thumb == 0.0f)
                    thumb = (i + 1) * kDt;
            }
            back += let && open > 0.0f && home > 0.0f && !r.handleFingers && !r.holding ? 1 : 0;
            thumbs += tucked && thumb > home ? 1 : 0;
            openAt = std::fmax(openAt, open), backAt = std::fmax(backAt, home), thumbAt = std::fmax(thumbAt, thumb);
            // (D) A hand standing where the fitted one is drawn, the bolt home and held open; and one 5.5 cm off it, away from the knob.
            for (int held = 0; held < 2; ++held) {
                float stand[3] = {middle[0], middle[1], middle[2] - (held ? kGun.travel : 0.0f)};
                for (int away = 0; away < 2; ++away) {
                    Start();
                    Scene on;
                    on.f.gunHand = s == 0 ? 1 : 0;
                    on.f.locked = held == 1;
                    on.Steps(2);
                    const float knob[3] = {kGun.handle[0], kGun.handle[1], kGun.handle[2] - (held ? kGun.travel : 0.0f)}, far = Distance(middle, kGun.handle);
                    float place[3];
                    for (int i = 0; i < 3; ++i)
                        place[i] = stand[i] + (away ? (stand[i] - knob[i]) * 0.055f / far : 0.0f);
                    WristOnGun(on, s, below == 1, place, 0.0f);
                    on.Step();
                    WristOnGun(on, s, below == 1, place, 1.0f);
                    const bool taken = on.Step().handleTaken;
                    there += !away && taken ? 1 : 0, off += away && !taken ? 1 : 0;
                }
            }
        }
    Check(drawn == 4 && closed == 4 && shutAt <= 0.13f, "T16A",
          "the bolt handle taken over the top and from below, either hand, %.0f mm off the knob: %d of 4 drawn on it as fitted, no fist, closed %.2f s later%s%s",
          knobMost * 1000.0f, drawn, shutAt, *wrong ? "; not " : "", wrong);
    Check(stayed == 4 && strayMost < 1e-5f, "T16B",
          "drawn back all its way, the hand wandering 2 cm and turning over: %d of 4 gone back with the handle, at most %.4f mm from their place on it", stayed, strayMost * 1000.0f);
    Check(back == 4 && openAt <= 0.25f && backAt <= 0.25f && thumbs == 4 && thumbAt <= backAt + 0.25f, "T16C",
          "let go of, the hand taken away: racked, the fingers open %.2f s later, the glove the hand's again %.2f (%d of 4), its thumb kept as it lay on the handle till "
          "then (%d of 4) and open %.2f s after the let-go",
          openAt, backAt, back, thumbs, thumbAt);
    Check(there == 8 && off == 8, "T16D",
          "a hand where the fitted one is drawn takes the handle, the bolt home or held open (%d of 8; its middle up to %.1f cm from the knob), one 5.5 cm further from it doesn't (%d of 8)",
          there, middleMost * 100.0f, off);
    Check(turned == 4 && middleMost < 0.095f, "T16E", "each of the four a turn (%d of 4), its middle within 9.5 cm of the knob (%.1f)", turned, middleMost * 100.0f);
    // (F) No hand of its own on the handle; and no handle.
    {
        Gun plain = kGun;
        for (auto& side : plain.handleHand)
            for (Gun::HandleHand& hand : side)
                hand = {};
        Start();
        Scene sc;
        sc.f.gun = &plain;
        const float from[3] = {kGun.handle[0] - 0.02f, kGun.handle[1] + 0.02f, kGun.handle[2]};
        WristOnGun(sc, 0, false, from, 0.0f);
        sc.Step();
        WristOnGun(sc, 0, false, from, 1.0f);
        const bool took = sc.Step().handleTaken;
        const Result r = sc.Steps(8);
        float view[12], none[12];
        Compose(kGunPose, r.gloveOnGun, view);
        const bool fist = took && r.fist && !r.handleFingers && r.handleShare == 0.0f && r.gloveBlend > 0.999f && Apart(view, sc.f.hand[0].glove) < 1e-5f;
        const bool no870 = !HandleGlove(r870rows::kShells, 0, false, none) && r870rows::kShells.handleReach == 0.0f;
        Check(fist && no870, "T16F", "a gun with a handle and no hand of its own there: a fist where the hand took the knob, as before (%d); the 870 has none (%d)", fist ? 1 : 0,
              no870 ? 1 : 0);
    }
}

void T14() {
    TForgiving(kM1014, "T14", false);
    g_measure = true;
    RowNow("T14", "o");
    TestRound5(kM1014, "T14", true);
    g_measure = false;
    StepsRow("T14");
    TestRound5(kM1014, "T14x", false);
}
}  // namespace

int main() {
    T1();
    T2();
    T3();
    T4();
    T5();
    T6();
    T7();
    T8();
    T9();
    T10();
    T11();
    T12();
    // T1 to T11 again with the forgiving catch (the default every M1014 player gets): rows marked "+f"; those that change on purpose say so.
    g_forgiving = true;
    g_pass = "+f";
    T1();
    T2();
    T3();
    T4();
    T5();
    T6();
    T7();
    T8();
    T9();
    T10();
    T11();
    g_forgiving = false;
    g_pass = "";
    T13();
    T14();
    T15();
    T16();
    T17();
    T18();
    T19();
    T20();
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
