// The look angles' search rules and a held gun's bullets' line (src/aimrules.h, header only, as aim.cpp and skin.cpp run them), without the game.
// The rules that stood before this round are written out here as they were at 40be42d (aim.cpp's Pairs test, VehicleTurn and the pitch-alone pass's
// turn, MouseAim's step, Update's pull, skin::Sight's line), and every rule "without find" is checked against them bit for bit.
//   1  StrictPair: the walk's own test (0.0099 passes, 0.0101 fails, the yaw and the pitch, across the wrap, any yaw from 0.02 to 7), and equal to
//      40be42d's expression on two million random pairs (NaN, infinities, huge and tiny floats among them)
//   2  NearPair: 0.049 passes, 0.051 fails; a zero yaw or pitch never; any yaw: the pitch alone and a yaw from 0.02 to 7; a camera yaw of -0.01 and a
//      slot yaw of 6.27 (the same look) pass
//   3  a walk against a turning look (the slot updated at the game's ticks, 30 a second, its camera a tick behind, the slot read 203 ms into the walk):
//      40be42d's test (the camera read once, at the walk's start) keeps it at 2 degrees a second and loses it at 5; the near test with the camera read at
//      the window keeps it at 20 and 80 and loses it at 90; the strict test after the hold (the look held, the camera settled) at every speed
//   4  PitchPassWanted: with find, not with two of the look's copies at the camera's yaw, whatever crowded says never; without, as before
//   5  ProofTurn: none on foot (equal, 0.003, 1.4 degrees, across the wrap), the train's 14 degrees kept; 40be42d's turn from a camera read 1.5 s before
//      while the look turned 10 degrees a second: 15 degrees, the proof's: none
//   6  MouseStep, single steps: the cut step as before (and bit for bit 40be42d's on two million random gaps), the last step after 4 quiet frames, the
//      150 cap, nothing for a gap not finite, nothing straight back after a last step
//   7  mouse aim's loop (the game taking each count 1 or 2 frames late, fixed or at random, a count really 0.20 to 0.29 degrees, starts from -3 to +3
//      degrees, 150 frames): with the last step all end within 0.15 degrees, nothing sent in the last 10 frames; without, within 0.5 as before; plain
//      rounding of half the gap no nearer (within a count, still sending late); a count of 0.35 degrees (the review's case) swings with a last step that
//      may go straight back, and comes to rest within a count with it held; a count of 0.5 degrees 2 frames late makes the half-gap step itself swing,
//      as it did before, the last step adding nothing to it; a hand turning 20 degrees a second trails no more than a count beyond the cut step's
//   8  Proven: one address all life through finds and losses gives what 40be42d's one pair gave; another address comes first, the first second; a fifth
//      drops the oldest; the same again moves to the front; a new soldier forgets them; nothing for 0
//   9  waiting (KnownLikely, RouteLikely, StrikesAfter): the newest as before whatever its pitch, an older one by its pitch; none proved before a take
//      (the user's try: 40be42d waited 15 s after the take); 5 strikes in a row end it, a busy camera or a proof start them again; the route's for a
//      soldier it wasn't proven on, by its pitch
//  10  PullTeaches: a film's pull with the yaw moved teaches nothing with find (-11.6 without, as before); a real clamp with the yaw left alone does;
//      nothing under 52 degrees, nothing read beyond the write; without find equal to 40be42d's on two million random pulls
//  11  LimitProbe on a simulated game (its ticks 30 a second, frames 72): a real clamp pulls the try back and it stands; a false limit held 100 ms is
//      dropped; the game writing the slot over from another (the yaw moved) drops nothing; one try in 2 s; never without find or with nothing learned
//  12  HeldShotLine: no glass, every held gun's sights bit for bit; the AN-94 with the PSO-1's glass on its line; a raised gun's line as Sight's; equal to
//      40be42d's Sight line bit for bit on two million random glasses; a glass not finite: the sights
//  13  broken inputs (NaN, infinities in every argument): nothing not finite out of ProofTurn and HeldShotLine, no pass from a test; PitchPassGoesOn; each
//      rule in well under a microsecond
//  14  HoldOffZeros: the logged aims that were "too many to nudge" or "straight ahead" (2026-11-18/19) held out of both; a million random aims never level
//      or in the box after, untouched where nothing applies, the pitch's band alone bit for bit the old rule; each pitch to its own side; mouse aim's loop
//      on both axes from a load's level view, the game taking counts late: the view out of level and the box after 150 frames
//  15  the gun kept with what proved itself: the user's switch to the AT4 of 2026-11-19 (the Mk11's address held the search 15 s as it was: now tried,
//      not waited for); the same gun or none read as before; Order: the gun in hand's first; proved again with another gun; a new soldier forgets
//  16  SearchAgainMs: 2 s for 20 s after a loss, 3 s after; the train's checkpoint's look found a second sooner
//  17  ProvedWith, the gun a proof counts for: the user's play of 2026-11-19 (the search begun with the M4A1 in hand at 01:09:11.87, the switch to the
//      Mk11 at 01:09:12.123, its look proved at 01:09:12.679) on the render thread's reads frame by frame: kept as the Mk11's (as it was, the M4A1's: a
//      switch back to the M4A1 waited 15 s on it; now not); a switch inside the proof: no gun's for sure (never waited for with a gun read, tried after
//      the gun's own); no switch: the gun; none read: 0, as before
//  18  mouse aim's hold (HoldOffZeros with its side, Firing, HoldOffNow, HoldApplies: the review of d32a39b, its finding 4), a search asking for it all
//      through: the rules at their edges; the owner's bridge M249 of 2026-11-19 (a 9 s burst with the look unknown, the gun in the box, a hand's tremor):
//      every round within a degree of the gun now, 6 to 7 off as it was, the hold back after; a snap of the trigger: from the second round within a
//      degree; a marksman's presses: each within a degree and a half; a tremor at level: the box's side flipped 30 times and more as it was, never now;
//      across level and back: one flip each way, kSideBack past level; held off the gun kSmallBox + kSideBack at most, the first choice as before
//  19  the hold only while a search asks for it (HoldApplies; the review of the aim lane's branch, its F1), searches every 2 s: a press from rest between
//      searches, pulls of 1 to 15 frames at every phase: the first round within a degree now, in the box and the level band (as it was, 81cbc63, over 3
//      degrees in most quick phases); through a search's whole cycle under half as many first rounds over 3 degrees (those left begun inside a search's
//      hold); no search, no hold; each search from rest walks with the view out of the zeros after its wait (OffTheZeros, kHoldSettlesMost)
//  20  a search's pass lets mouse aim go once firing begins (ProofGoesOn; its F2): the pass over within a frame of firing, the burst's rounds from the
//      second within a degree, the first within 2 (as it was, the pass going on 120-1000 ms: up to 80 rounds over a degree); ProofGoesOn at its edges
//  21  the trigger's pull counted only on its way to the click (PullWay; its F3): a press from rest, a pull resting at 0.3 no more after kPullWay, a press
//      from that rest, a pull going down, not finite; a finger resting at 0.3 through 11 s of searches: they walk now, as it was every one found level
//  22  the hold's rest after firing (kHoldAfterFire; its F5) and the box's side through a walk's bob (kSideBack; its F4): quick taps 250 to 1000 ms apart,
//      from the second on within a degree now (as it was, over 3 degrees in most taps 400 ms apart and more); a bob of 1.4 degrees at 1.8 Hz across level
//      inside a search's hold: the side never flipped (as it was, 0.02: 36 times)
//  23 to 29: weapon.txt "aimslots", the look's other slots wherever they lie and a look written that the game doesn't read (the plays: tools/slotplay.h)
//  23  LookApart, LookRing and LooksSeen at their edges: across the wrap, a pause, a look not finite, the same look counted once
//  24  Sisters: a slot 0x50EE80 from the one found, its first word another gun's (2026-12-16 12:07:52), taken in at the third look it's seen following at
//      and not before; never a slot of an earlier life, a float that matches once, a pointer before nulls; let go of with its page, its nulls or its first
//      word; another soldier, another slot found, the set full, one known beside the slot found. With one look enough the dead slot would be written, with
//      the found slot's first word asked for the true one never
//  25  HuntPlan and HuntNow: nothing ever found for ten minutes: four looks through memory, one more after each change of gun, 3 s apart at the least; none
//      with enough known, in a scene, level, turning
//  26  four guns, the other three's slots far off and three dead ones at the same look, 30 to 144 frames a second at five phases of the game's ticks: all
//      three taken in, no write elsewhere, the play as with every slot known from the start; with the word at 0 the game stays where it was
//  27  the freezes of the logs (12:08:53 and 12:11:03 of 2026-12-16, the knife of 2026-12-02, the Javelin of 2026-12-09, the owner's swing of 2026-11-19, a
//      shot and then the look held, a stick's turn): each noticed once, 0.3 to 0.5 s after the hand is a degree off, and looked for again; with 0 never
//  28  none noticed where there's none, and every write as with the word at 0: (a) recoil, fast turns, scenes that turn or hold the look, the train, the
//      AT4's raise, the pitch's limits, a still hand, a grenade's 0.46 s, a hand-over, a launcher's sway; the rule broken three ways sees one in each; (b)
//      24 fights of two minutes; (c) a grenade held 1.5 s with no slot known costs a search
//  29  broken inputs; a frame's time with 16 places waiting
// Usage: aimrulestest
// The exit code is the number of failed checks.

#include <fstream>
#include <iterator>
#include <string>
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <limits>
#include <random>
#include <vector>

#include "loadscale.h"
#include "../src/aimrules.h"
#include "slotplay.h"

namespace {

int g_failed = 0, g_counted = 0;

std::string ReadSource(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::string text(std::istreambuf_iterator<char>(in), {});
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1536];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

constexpr float kPi = 3.14159265f;
constexpr float kDeg = kPi / 180.0f;
constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();
constexpr float kInf = std::numeric_limits<float>::infinity();

// ---- As they were at 40be42d (src/aim.cpp, src/skin.cpp), copied ----
bool OldLooksLikeAngle(float v, bool pitch) {
    if (!std::isfinite(v))
        return false;
    const float size = std::fabs(v);
    return (size == 0.0f || size >= 1e-6f) && size <= (pitch ? 1.6f : 1000.0f);
}
float OldYawApart(float a, float b) {
    float d = std::fmod(a - b, 2.0f * kPi);
    if (d > kPi)
        d -= 2.0f * kPi;
    if (d < -kPi)
        d += 2.0f * kPi;
    return std::fabs(d);
}
bool OldPairTest(float yaw, float pitch, float cameraYaw, float cameraPitch, bool anyYaw) {
    return OldLooksLikeAngle(yaw, false) &&
           (anyYaw ? std::fabs(yaw) >= 0.02f && std::fabs(yaw) < 7.0f : OldYawApart(yaw, cameraYaw) < 0.01f) &&
           std::fabs(pitch - cameraPitch) < 0.01f;
}
constexpr float kOldNoVehicle = 1.5f / 57.2957795f;
float OldVehicleTurn(float off) {
    return std::fabs(off) < kOldNoVehicle ? 0.0f : off;
}
long OldMouseStep(float gap) {  // MouseAim's dx (and dy with the gap negated): kMousePixelsPerRadian 230
    return static_cast<long>(std::clamp(gap * 230.0f * 0.5f, -150.0f, 150.0f));
}
int OldPull(float written, float read, float pitchMax, float pitchMin) {  // Update, kSteep 0.9
    if (std::fabs(read - written) > 0.002f) {
        if (written > 0.9f && read < written && read < pitchMax)
            return 1;
        if (written < -0.9f && read > written && read > pitchMin)
            return -1;
    }
    return 0;
}
void OldSightLine(const float* sights, float up, const float* glass, float* line) {  // skin::Sight
    std::memcpy(line, sights, 3 * sizeof(float));
    line[0] = glass[0];
    line[1] = glass[1] - (line[2] - glass[2]) * std::tan(up * 3.14159265f / 180.0f);
}

bool SameBits(float a, float b) {
    uint32_t x = 0, y = 0;
    std::memcpy(&x, &a, 4);
    std::memcpy(&y, &b, 4);
    return x == y;
}

// A float of any kind: angles, near zeros, pointers' bits, NaN, infinities.
float AnyFloat(std::mt19937& rng) {
    std::uniform_int_distribution<int> kind(0, 9);
    std::uniform_real_distribution<float> angle(-7.0f, 7.0f), small(-0.03f, 0.03f);
    switch (kind(rng)) {
    case 0: {
        const uint32_t bits = rng();
        float f = 0.0f;
        std::memcpy(&f, &bits, 4);
        return f;
    }
    case 1:
        return small(rng);
    case 2:
        return kNaN;
    case 3:
        return (rng() & 1) ? kInf : -kInf;
    case 4:
        return 0.0f;
    default:
        return angle(rng);
    }
}

// ---- 3: a walk against a turning look ----
// The look turns at w rad/s from 0.3; the game updates the slot at its ticks (every 1/30 s) with the look then, and builds the camera from the slot of
// the tick before (a tick behind). Returns the slot's value and the camera's at time t (s).
struct Turning {
    double w;
    double stop = 1e9;  // the look held from then (mouse aim holding its corrections)
    double LookAt(double t) const { return 0.3 + w * std::min(t, stop); }
    double SlotAt(double t) const { return LookAt(std::floor(t * 30.0) / 30.0); }
    double CameraAt(double t) const { return LookAt((std::floor(t * 30.0) - 1.0) / 30.0); }
};

// ---- 7: mouse aim's loop ----
struct LoopEnd {
    double endDeg;       // the gap at the end
    int lastSent;        // counts sent in the last 10 frames
    double meanLateDeg;  // the mean of the gap's size over frames 50 to 150
};
enum class Stepper { kCut, kLast, kRound, kLastNoGuard };
// Frames at 72 Hz: each frame the gap (the hand's aim less the game's camera) gives counts; the game takes each frame's counts `delay` frames later (1
// or 2; 0: 1 or 2 at random), each a real count of countDeg. The hand turns handDegPerSec.
LoopEnd RunLoop(double startDeg, double countDeg, int delay, Stepper stepper, double handDegPerSec, unsigned seed) {
    std::mt19937 rng(seed);
    aimrules::MouseAxis axis;
    std::deque<std::pair<int, long>> due;  // (frame, counts)
    double camera = -startDeg * kDeg, aim = 0.0;
    int lastStep = 0;  // (kLastNoGuard's own)
    int quiet = 0;
    LoopEnd out{0.0, 0, 0.0};
    int lateFrames = 0;
    for (int f = 0; f < 150; ++f) {
        aim = handDegPerSec * kDeg * f / 72.0;
        while (!due.empty() && due.front().first <= f) {
            camera += due.front().second * countDeg * kDeg;
            due.pop_front();
        }
        const float gap = static_cast<float>(aim - camera);
        long n = 0;
        switch (stepper) {
        case Stepper::kCut:
            n = aimrules::MouseStep(gap, 230.0f, axis, false);
            break;
        case Stepper::kLast:
            n = aimrules::MouseStep(gap, 230.0f, axis, true);
            break;
        case Stepper::kRound:
            n = std::lround(std::clamp(gap * 230.0f * 0.5f, -150.0f, 150.0f));
            break;
        case Stepper::kLastNoGuard: {
            // The last step without its guard against going straight back (the review's worry): one count whenever past 0.6 after 4 quiet frames.
            const long cut = static_cast<long>(std::clamp(gap * 230.0f * 0.5f, -150.0f, 150.0f));
            if (cut) {
                n = cut, quiet = 0;
            } else if (quiet >= 4 && std::fabs(gap * 230.0f) > 0.6f) {
                n = gap > 0.0f ? 1 : -1, quiet = 0;
            } else {
                ++quiet;
            }
            (void)lastStep;
            break;
        }
        }
        if (n) {
            const int d = delay ? delay : 1 + static_cast<int>(rng() % 2);
            due.push_back({f + d, n});
            std::sort(due.begin(), due.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            if (f >= 140)
                out.lastSent += static_cast<int>(std::labs(n));
        }
        if (f >= 50) {
            out.meanLateDeg += std::fabs(gap) / kDeg;
            ++lateFrames;
        }
    }
    while (!due.empty()) {
        camera += due.front().second * countDeg * kDeg;
        due.pop_front();
    }
    out.endDeg = (aim - camera) / kDeg;
    out.meanLateDeg /= std::max(lateFrames, 1);
    return out;
}

// ---- 18: mouse aim's hold and the rounds fired meanwhile ----
// The angle between two looks (yaw, pitch; the game's forward (-sin yaw cos pitch, sin pitch, cos yaw cos pitch)), in degrees.
double LooksApart(double y1, double p1, double y2, double p2) {
    const double a[3] = {-std::sin(y1) * std::cos(p1), std::sin(p1), std::cos(y1) * std::cos(p1)};
    const double b[3] = {-std::sin(y2) * std::cos(p2), std::sin(p2), std::cos(y2) * std::cos(p2)};
    return std::acos(std::clamp(a[0] * b[0] + a[1] * b[1] + a[2] * b[2], -1.0, 1.0)) * 180.0 / 3.14159265358979;
}
struct HoldRun {
    std::vector<double> rounds;   // each round's angle off the gun's line at its tick (degrees)
    std::vector<float> flipAt;    // the gun's pitch at each change of the box's side (the steered pitch from +kSmallBox to -kSmallBox or back)
    int crossings = 0;            // the game's camera crossing level from frame 120 on
    double cameraPitchEnd = 0.0;  // the game's camera at the end (radians)
};
enum class HoldRule { kAsItWas, kNow };
// Frames at 72 Hz: the gun's aim gun(f, yaw, pitch) and the pull of the trigger that fires pull(f) (0-1); the fire button from it as input.cpp's
// FireButton makes it (down past 0.6, up under 0.4); MouseAim's steering as aim.cpp runs it with a search asking for the hold all through (as it was,
// d32a39b: HoldOffZeros every frame; now: with its side kept, only as HoldApplies says, Firing from the button and the pull on its way (PullWay), the
// last shot counted); MouseStep with its last step on both axes, the game taking each frame's counts 1 or 2 frames late (a count 0.246 degrees). The
// game's ticks (30 a second) fire a round at a tick its button is down, 75 ms past the last at least (the M249's 800 a minute: every third tick), along
// its camera then. The camera starts on the gun's aim.
template <class Gun, class Pull>
HoldRun RunHold(Gun&& gun, Pull&& pull, int frames, HoldRule rule, unsigned seed) {
    std::mt19937 lag(seed);
    aimrules::MouseAxis axes[2];
    std::deque<std::pair<int, long>> due[2];
    float y0 = 0.0f, p0 = 0.0f;
    gun(0, y0, p0);
    double camera[2] = {y0, p0};
    int side = 0, lastTick = -1, cameraSide = 0;
    uint64_t firingAt = 0, lastShot = 0, nextRound = 0;
    bool button = false;
    float lastHeld = 0.0f;
    aimrules::PullWay way;
    HoldRun out;
    for (int f = 0; f < frames; ++f) {
        const uint64_t ms = 100000 + static_cast<uint64_t>(f * 1000.0 / 72.0);
        for (int a = 0; a < 2; ++a)
            while (!due[a].empty() && due[a].front().first <= f) {
                camera[a] += due[a].front().second * 0.246 * kDeg;
                due[a].pop_front();
            }
        float gy = 0.0f, gp = 0.0f;
        gun(f, gy, gp);
        const float p = pull(f);
        button = button ? p > 0.4f : p > 0.6f;
        float sy = gy, sp = gp;
        if (rule == HoldRule::kAsItWas) {
            aimrules::HoldOffZeros(sy, sp);
        } else {
            const bool firing = aimrules::Firing(button, way.Counted(p, ms), false);
            if (firing)
                firingAt = ms;
            if (aimrules::HoldApplies(true, firing, firingAt, lastShot, ms))
                aimrules::HoldOffZeros(sy, sp, &side);
        }
        if (std::fabs(sp) == aimrules::kSmallBox) {
            if (lastHeld != 0.0f && sp != lastHeld)
                out.flipAt.push_back(gp);
            lastHeld = sp;
        }
        const float gaps[2] = {static_cast<float>(std::remainder(sy - camera[0], 2.0 * kPi)), static_cast<float>(sp - camera[1])};
        for (int a = 0; a < 2; ++a)
            if (const long n = aimrules::MouseStep(gaps[a], 230.0f, axes[a], true)) {
                due[a].push_back({f + 1 + static_cast<int>(lag() % 2), n});
                std::sort(due[a].begin(), due[a].end(), [](const auto& x, const auto& z) { return x.first < z.first; });
            }
        const int tick = static_cast<int>((ms - 100000) * 30 / 1000);
        if (tick != lastTick) {
            lastTick = tick;
            if (button && ms >= nextRound) {
                out.rounds.push_back(LooksApart(gy, gp, camera[0], camera[1]));
                lastShot = ms;
                nextRound = ms + 75;
            }
        }
        if (f >= 120) {
            const int s = camera[1] > 0.0 ? 1 : -1;
            out.crossings += cameraSide && s != cameraSide;
            cameraSide = s;
        }
    }
    out.cameraPitchEnd = camera[1];
    return out;
}
double Most(const std::vector<double>& v, size_t from = 0) {
    double m = 0.0;
    for (size_t k = from; k < v.size(); ++k)
        m = std::max(m, v[k]);
    return m;
}
double Least(const std::vector<double>& v, size_t from = 0) {
    double m = 1e9;
    for (size_t k = from; k < v.size(); ++k)
        m = std::min(m, v[k]);
    return m;
}
int Over(const std::vector<double>& v, double degrees, size_t from = 0) {
    int n = 0;
    for (size_t k = from; k < v.size(); ++k)
        n += v[k] > degrees;
    return n;
}

// ---- 19-22: mouse aim's hold only while a search asks for it ----
// As they were at 81cbc63 (src/aimrules.h, the aim lane's first fix), copied: the hold whenever HoldOffNow said (300 ms after firing), the box's side
// kept until 0.02 past level the other way.
bool HoldOffNow81(bool firing, uint64_t lastFiring, uint64_t lastShot, uint64_t now) {
    if (firing)
        return false;
    const uint64_t last = std::max(lastFiring, lastShot);
    return !last || (now >= last && now - last >= 300);
}
void HoldOffZeros81(float& yaw, float& pitch, int* side) {
    if (!std::isfinite(yaw) || !std::isfinite(pitch))
        return;
    if (aimrules::YawApart(yaw, 0.0f) < 0.035f)
        yaw = 0.035f;
    if (aimrules::YawApart(yaw, 0.0f) < 0.12f && std::fabs(pitch) < 0.12f) {
        int s = pitch > 0.0f ? 1 : -1;
        if (side && *side > 0 && !(pitch < -0.02f))
            s = 1;
        else if (side && *side < 0 && !(pitch > 0.02f))
            s = -1;
        if (side)
            *side = s;
        pitch = s > 0 ? 0.12f : -0.12f;
    } else if (std::fabs(pitch) < 0.035f) {
        pitch = -0.035f;
    }
}
// The searches as aim.cpp's Search runs them with find while mouse aim steers (MouseAim's frames, the game and its rounds as RunHold's). Now: each asks
// for the hold from its start (HoldWanted) and waits for the game's view off the zeros (aimrules::OffTheZeros, kHoldSettlesMost at most, none while the
// hold can't apply: HoldOffNow); a view level after (the yaw or the pitch within 0.02 of zero) ends it, the next 500 ms after its start ("looked at again
// in 0.5 s"); else it walks walkMs (mouse aim steering), a view in the crowd then (both within 0.07 of zero: "too many to nudge") ends it, the next 1 s
// after its start; else its pass holds mouse aim's corrections (no count sent) passMs, each proof's wait looking every 10 ms (a frame here) whether a
// proof may go on (aimrules::ProofGoesOn), the pass over at once when not; the next everyMs after its start, or as it ends if later. Between searches
// no hold; the box's side chosen afresh at each (MouseAim's g_holdSide); the pull counted on its way (PullWay). As it was (81cbc63): the hold every frame
// HoldOffNow81 said, its side kept by HoldOffZeros81 from frame to frame, the pull counted as it came, no wait, a pass held to its end whatever fired.
// passAt >= 0: no schedule, the hold asked for all through and one pass from that frame, passMs long.
struct Searches {
    bool on = true;
    int firstMs = 300, everyMs = 2000, walkMs = 380, passMs = 700;
    int passAt = -1;
};
enum class SearchRule { kAsItWas, kNow };
struct SearchRun {
    std::vector<double> rounds, firsts;  // each round's angle off the gun's line at its tick, and each press's first (degrees)
    int flips = 0;                       // the box's side changed inside a search's hold (as it was: at all)
    int walked = 0, usable = 0, level = 0;  // searches that walked; of those, the walk begun with the view out of the crowd; searches ended on a level view
    int mostWaitMs = 0, waits = 0;       // the longest wait for the view off the zeros; searches that waited at all
    int heldFrames = 0;                  // frames the hold moved mouse aim's steering
    int firingFrame = -1, passEndFrame = -1;  // the first frame firing counted; the end of the pass (passAt)
};
template <class Gun, class Pull>
SearchRun RunSearches(Gun&& gun, Pull&& pull, int frames, const Searches& plan, SearchRule rule, unsigned seed, bool semi = false) {
    std::mt19937 lag(seed);
    aimrules::MouseAxis axes[2];
    std::deque<std::pair<int, long>> due[2];
    float y0 = 0.0f, p0 = 0.0f;
    gun(0, y0, p0);
    double camera[2] = {y0, p0};
    int side = 0, lastTick = -1;
    uint64_t firingAt = 0, lastShot = 0, nextRound = 0;
    bool button = false, pressFired = false;
    float lastHeld = 0.0f;
    aimrules::PullWay way;
    const bool now = rule == SearchRule::kNow;
    enum class Phase { kIdle, kWait, kWalk, kPass } phase = plan.passAt >= 0 ? Phase::kWalk : Phase::kIdle;
    uint64_t nextStart = 100000 + static_cast<uint64_t>(plan.firstMs), start = 0, phaseAt = 0;
    SearchRun out;
    for (int f = 0; f < frames; ++f) {
        const uint64_t ms = 100000 + static_cast<uint64_t>(f * 1000.0 / 72.0);
        for (int a = 0; a < 2; ++a)
            while (!due[a].empty() && due[a].front().first <= f) {
                camera[a] += due[a].front().second * 0.246 * kDeg;
                due[a].pop_front();
            }
        float gy = 0.0f, gp = 0.0f;
        gun(f, gy, gp);
        const float p = pull(f);
        const bool down = button ? p > 0.4f : p > 0.6f;
        if (down && !button)
            pressFired = false;
        button = down;
        const bool firing = aimrules::Firing(button, now ? way.Counted(p, ms) : p, false);
        if (firing) {
            firingAt = ms;
            if (out.firingFrame < 0)
                out.firingFrame = f;
        }
        const bool proofOn = !now || aimrules::ProofGoesOn(firingAt, lastShot, ms);
        // The search's thread.
        const float cy = static_cast<float>(camera[0]), cp = static_cast<float>(camera[1]);
        const bool levelView = std::fabs(cp) <= 0.02f || aimrules::YawApart(cy, 0.0f) <= 0.02f;
        const bool crowd = aimrules::YawApart(cy, 0.0f) < 0.07f && std::fabs(cp) < 0.07f;
        if (plan.passAt >= 0) {
            if (f == plan.passAt)
                phase = Phase::kPass, phaseAt = ms;
            else if (phase == Phase::kPass && (ms - phaseAt >= static_cast<uint64_t>(plan.passMs) || !proofOn))
                phase = Phase::kWalk, out.passEndFrame = f;  // (the search goes on, the hold still asked for)
        } else if (plan.on) {
            if (phase == Phase::kIdle && ms >= nextStart)
                phase = Phase::kWait, start = phaseAt = ms;
            if (phase == Phase::kWait) {
                if (!now || aimrules::OffTheZeros(cy, cp) || ms - phaseAt >= aimrules::kHoldSettlesMost || !aimrules::HoldOffNow(false, firingAt, lastShot, ms)) {
                    out.mostWaitMs = std::max(out.mostWaitMs, static_cast<int>(ms - phaseAt));
                    out.waits += ms > phaseAt;
                    if (levelView) {
                        ++out.level;
                        phase = Phase::kIdle, nextStart = start + 500;
                    } else {
                        ++out.walked;
                        out.usable += !crowd;
                        phase = Phase::kWalk, phaseAt = ms;
                    }
                }
            } else if (phase == Phase::kWalk) {
                if (ms - phaseAt >= static_cast<uint64_t>(plan.walkMs)) {
                    if (crowd)
                        phase = Phase::kIdle, nextStart = start + 1000;
                    else
                        phase = Phase::kPass, phaseAt = ms;
                }
            } else if (phase == Phase::kPass && (ms - phaseAt >= static_cast<uint64_t>(plan.passMs) || !proofOn)) {
                phase = Phase::kIdle, nextStart = std::max(start + static_cast<uint64_t>(plan.everyMs), ms);
            }
        }
        // MouseAim.
        if (phase != Phase::kPass) {
            const bool wanted = plan.passAt >= 0 || (plan.on && phase != Phase::kIdle);
            float sy = gy, sp = gp;
            if (!now) {
                if (HoldOffNow81(firing, firingAt, lastShot, ms))
                    HoldOffZeros81(sy, sp, &side);
            } else {
                if (!wanted)
                    side = 0, lastHeld = 0.0f;
                if (aimrules::HoldApplies(wanted, firing, firingAt, lastShot, ms))
                    aimrules::HoldOffZeros(sy, sp, &side);
            }
            out.heldFrames += sy != gy || sp != gp;
            if (std::fabs(sp) == aimrules::kSmallBox) {
                out.flips += lastHeld != 0.0f && sp != lastHeld;
                lastHeld = sp;
            }
            const float gaps[2] = {static_cast<float>(std::remainder(sy - camera[0], 2.0 * kPi)), static_cast<float>(sp - camera[1])};
            for (int a = 0; a < 2; ++a)
                if (const long n = aimrules::MouseStep(gaps[a], 230.0f, axes[a], true)) {
                    due[a].push_back({f + 1 + static_cast<int>(lag() % 2), n});
                    std::sort(due[a].begin(), due[a].end(), [](const auto& x, const auto& z) { return x.first < z.first; });
                }
        }
        const int tick = static_cast<int>((ms - 100000) * 30 / 1000);
        if (tick != lastTick) {
            lastTick = tick;
            if (button && ms >= nextRound && !(semi && pressFired)) {
                const double off = LooksApart(gy, gp, camera[0], camera[1]);
                out.rounds.push_back(off);
                if (!pressFired)
                    out.firsts.push_back(off);
                pressFired = true;
                lastShot = ms;
                nextRound = ms + 75;
            }
        }
    }
    return out;
}

// ---- 11: a simulated game for the probe ----
// The slot's pitch as the game keeps it: the mod writes it each frame (72 a second); at each of its ticks (30 a second) the game clamps it at `clamp`
// (none: -10), or writes it over from another slot holding `other` (moving the yaw too). The probe runs as Update runs it.
struct ProbeRun {
    int drops = 0, tries = 0, framesPast = 0;
    int dropSide = 0;
};
ProbeRun RunProbe(float learnedMin, float wanted, float clamp, bool copyOver, float other, bool may, int frames) {
    aimrules::LimitProbe probe;
    float slot = -0.3f, written = -0.3f, pitchMin = learnedMin;
    ProbeRun out;
    uint64_t now = 100000;
    double nextTick = 100000.0 + 7.0;
    bool havePitch = false;
    bool yawLeftAlone = true;
    for (int f = 0; f < frames; ++f) {
        now = 100000 + static_cast<uint64_t>(f * 1000.0 / 72.0);
        // The game's ticks since the last frame.
        yawLeftAlone = true;
        while (nextTick <= static_cast<double>(now)) {
            if (copyOver)
                slot = other, yawLeftAlone = false;
            else if (slot < clamp)
                slot = clamp;
            nextTick += 1000.0 / 30.0;
        }
        const float read = slot;
        if (probe.side && havePitch) {
            if (const int drop = probe.Read(written, read, yawLeftAlone, now)) {
                ++out.drops, out.dropSide = drop;
                if (drop < 0)
                    pitchMin = -aimrules::kPitchDefault;
            }
        }
        float pitch = std::clamp(wanted, pitchMin, aimrules::kPitchDefault);
        const int sideBefore = probe.side;
        if (probe.Past(wanted, aimrules::kPitchDefault, pitchMin, may && havePitch, now)) {
            pitch = std::clamp(wanted, -aimrules::kPitchDefault, aimrules::kPitchDefault);
            ++out.framesPast;
            if (!sideBefore)
                ++out.tries;
        }
        slot = written = pitch;
        havePitch = true;
    }
    return out;
}

// ---- 23 to 29: the look's other slots, and a look the game doesn't read (weapon.txt "aimslots"; tools/slotplay.h: the game and the mod about them) ----
using slotplay::Dice;
using slotplay::Look;
using slotplay::Turned;

// Made-up memory in blocks of 0x40 (a word never set isn't there to read).
struct Words {
    struct Block {
        uintptr_t at = 0;
        uint32_t word[16] = {};
        uint32_t set = 0;
    };
    std::vector<Block> blocks;
    Block* Of(uintptr_t at) {
        for (Block& b : blocks)
            if (b.at == (at & ~uintptr_t{0x3F}))
                return &b;
        return nullptr;
    }
    bool Read(uintptr_t at, void* out, size_t size) {
        for (size_t k = 0; k < size / 4; ++k) {
            const uintptr_t a = at + k * 4;
            const Block* b = Of(a);
            if (!b || !(b->set >> ((a >> 2) & 15) & 1))
                return false;
            std::memcpy(static_cast<uint8_t*>(out) + k * 4, &b->word[(a >> 2) & 15], 4);
        }
        return true;
    }
    float Float(uintptr_t at) {
        float v = 0.0f;
        Read(at, &v, 4);
        return v;
    }
    void SetWord(uintptr_t at, uint32_t v) {
        Block* b = Of(at);
        if (!b)
            blocks.push_back({at & ~uintptr_t{0x3F}}), b = &blocks.back();
        b->word[(at >> 2) & 15] = v, b->set |= 1u << ((at >> 2) & 15);
    }
    void Set(uintptr_t at, float v) {
        uint32_t bits = 0;
        std::memcpy(&bits, &v, 4);
        SetWord(at, bits);
    }
    void MakeSlot(uintptr_t at, float yaw, float pitch, uint32_t pointer) {
        SetWord(at - 0xC, pointer);
        SetWord(at - 8, 0), SetWord(at - 4, 0), SetWord(at + 4, 0), SetWord(at + 8, 0);
        Set(at, yaw), Set(at + 0xC, pitch);
    }
    void Gone(uintptr_t at) {  // (its page given back)
        if (Block* b = Of(at))
            b->set = 0;
    }
};
// The slots of 2026-12-16 12:07:52: the one found, then the one read after the switch and the two beside that one; each with its own weapon's first word.
constexpr uintptr_t kFoundSlot = 0xE75FCE8C, kOtherSlots[3] = {0xE70EE00C, 0xE70EDFCC, 0xE70EDF8C};
constexpr uint32_t kFirstWords[4] = {0xE85AFEA0, 0xE843F6F0, 0xE84135C0, 0xE8BDC110};
constexpr Look kSwitchLook = {1.5354f, -0.1745f};  // where the hand stood at both switches of that day

// The watch fed by hand, 72 frames a second: the found slot's look each frame (read, written and the weapon camera's alike), whatever the test keeps about it.
struct Fed {
    Words m;
    aimrules::SlotsWatch w;
    aimrules::SlotsFrame f;
    std::vector<uintptr_t> known, taken, lost;
    Fed() {
        f.found = kFoundSlot, f.soldier = 0x4000, f.serial = 1, f.find = 1;
        f.gun = f.provedWith = 0x7000000;
        f.haveCamera = f.build = true;
        f.now = 5000000;
    }
    bool Step(Look look) {
        f.now += 14;
        f.yaw = f.cameraYaw = look.yaw, f.pitch = f.cameraPitch = look.pitch;
        const bool unread = aimrules::SlotsStep(
            w, f, [this](uintptr_t at, uint32_t* words) { return m.Read(at - 0xC, words, 28); },
            [this](uintptr_t at) { return std::find(known.begin(), known.end(), at) != known.end(); },
            [this](const aimrules::Sisters::Place& p) { taken.push_back(p.at); }, [this](const aimrules::Sisters::Place& p) { lost.push_back(p.at); });
        f.wrote = true, f.wroteYaw = look.yaw, f.wrotePitch = look.pitch;
        return unread;
    }
    // So many frames at one look, the places in `with` the game's: at it too.
    void Rest(Look look, int frames, const std::vector<uintptr_t>& with) {
        for (int k = 0; k < frames; ++k) {
            for (const uintptr_t at : with)
                m.Set(at, look.yaw), m.Set(at + 0xC, look.pitch);
            Step(look);
        }
    }
    bool Taken(uintptr_t at) const { return std::find(taken.begin(), taken.end(), at) != taken.end(); }
    bool Waits(uintptr_t at) const {
        for (int k = 0; k < w.sisters.count; ++k)
            if (w.sisters.place[k].at == at)
                return true;
        return false;
    }
};

// A play with so many weapons carried, a slot each; the others known to the mod (written as those beside the one found are) or not.
slotplay::Play<Words> MakePlay(Words& memory, int carried, bool known) {
    slotplay::Play<Words> play(memory);
    play.slots = {kFoundSlot};
    memory.MakeSlot(kFoundSlot, 0.0f, 0.0f, kFirstWords[0]);
    for (int k = 1; k < carried; ++k) {
        play.slots.push_back(kOtherSlots[k - 1]);
        memory.MakeSlot(kOtherSlots[k - 1], 0.0f, 0.0f, kFirstWords[k]);
        if (known)
            play.beside.push_back(kOtherSlots[k - 1]);
    }
    play.found = kFoundSlot;
    play.row = known;
    play.carried = carried;
    return play;
}

// A hand going from one look to the next: each step's time (ms) and the look from then on (degrees from the first one), got to over `over` ms.
struct Step {
    double ms, yaw, pitch;
};
std::function<Look(double)> Steps(Look from, std::vector<Step> steps, double over = 40.0) {
    return [from, steps, over](double ms) {
        double yaw = 0.0, pitch = 0.0;
        for (const Step& s : steps) {
            const double part = std::clamp((ms - s.ms) / over, 0.0, 1.0);
            yaw += (s.yaw - yaw) * part, pitch += (s.pitch - pitch) * part;
        }
        return Turned(from, yaw, pitch);
    };
}
// The gun in hand: the first till `ms`, then slot `to` (the first again from `backAt` on, 0: never).
std::function<int(double)> Switch(double ms, int to = 1, double backAt = 0.0) {
    return [=](double t) { return t >= ms && !(backAt > 0.0 && t >= backAt) ? to : 0; };
}
// When the hand is first a degree and more from where it stood at `ms`.
double FirstOff(const std::function<Look(double)>& hand, double ms, double most) {
    const Look at = hand(ms);
    for (double t = ms; t < most; t += 1.0)
        if (const Look h = hand(t); aimrules::LookApart(h.yaw, h.pitch, at.yaw, at.pitch) >= aimrules::kOneDegree)
            return t;
    return most;
}

// The freezes of the logs, each the gun changed at 2000 ms and the slot then read known to nobody: what the hand asked for, what the game did.
struct Freeze {
    const char* name;
    double ms;  // how long it lasted in the game (2000 ms before it too)
    std::function<Look(double)> hand;
    std::function<void(double, Look&)> camera, game;
    std::vector<double> shots;
    bool armed;         // a gun in hand (the knife: none)
    double between[2];  // noticed between these (0, 0: 0.3 to 0.5 s after the hand is first a degree off)
    int scripted = 0;   // scripted moments before it
};
std::vector<Freeze> Freezes() {
    std::vector<Freeze> all;
    // 2026-12-16, the switch of 12:08:53.826, over at 12:09:11.137: the hand still 3.05 s, then the pitch 14 degrees up and 2 degrees of yaw a second to 8.
    all.push_back({"12:08:53", 17300.0, Steps(kSwitchLook, {{5050, -2, 14}, {6150, -4, 14}, {7150, -6, 14}, {8150, -8, 14}}), {}, {}, {}, true, {}});
    // 2026-12-16, the switch of 12:11:03.694, over at 12:11:52.930: the same steps from 3.25 s on, the hand thrown about by a burst (12:11:17 to 21), back where
    // it was by 12:11:28, the pitch alone off at 12:11:42, 90 degrees at 12:11:50.654.
    all.push_back({"12:11:03", 49200.0,
                   Steps(kSwitchLook, {{5250, -2, 14}, {6250, -4, 14}, {7250, -6, 14}, {8250, -8, 14}, {15300, -5, 27}, {16300, -6, 20}, {17300, -2, 24}, {19300, -8, 14},
                                       {22300, -6, 14}, {24300, -4, 14}, {25500, -2, 14}, {26300, 0, 0}, {40300, 0, 14}, {41300, 0, 0}, {48900, 90, 0}}),
                   {}, {}, {}, true, {}});
    // That pitch alone (12:11:42.398: the yaw 1.5354 as held, the pitch 0.0698 for -0.1745), with nothing before it.
    all.push_back({"the pitch alone", 9000.0, Steps(kSwitchLook, {{3000, 0, 14}}), {}, {}, {}, true, {}});
    // 2026-12-02 19:35:47.790 (bf3vr_1202og_final.log): the knife drawn, the look held at 4.7872, -0.2618 to the bit; still 4.4 s, then swept 8 degrees to
    // either side at that pitch, over 10 from 19:36:20.992 on. No gun in hand: the first jump over 10 degrees was taken for a scripted moment.
    all.push_back({"the knife", 46000.0,
                   [](double ms) {
                       const double t = (ms - 6400.0) / 1000.0;
                       return Turned({4.7872f, -0.2618f}, t < 0.0 ? 0.0 : (t < 28.0 ? 8.0 : 25.0) * std::sin(2.0 * 3.14159265 * 0.25 * t), 0.0);
                   },
                   {}, {}, {}, false, {}});
    // 2026-12-09 06:38:57.331: the Javelin taken, the look held at pitch -0.5796 to the bit, its weapon camera swaying up to 0.6 degrees about it; the hand 13
    // and 14.4 degrees off, taken for a scripted moment for 13 s.
    all.push_back({"the Javelin", 15000.0, Steps({2.0f, -0.5796f}, {{2600, 3, 1}, {3000, 13, 2}, {3600, 14.4, 2}}),
                   [](double ms, Look& c) {
                       c.yaw += 0.6f * aimrules::kOneDegree * static_cast<float>(std::sin(ms / 400.0));
                       c.pitch += 0.4f * aimrules::kOneDegree * static_cast<float>(std::sin(ms / 630.0));
                   },
                   {}, {}, true, {}});
    // 2026-11-19 01:01:08.949 (the owner's play): the hand 11.1 degrees off 0.37 s after the switch and 24.4 after 0.47 s, taken for a scripted moment.
    all.push_back({"the owner's swing", 4600.0, Steps({6.0907f, -0.0602f}, {{2290, 24.4, 0}}, 180.0), {}, {}, {}, true, {2500.0, 2800.0}});
    // 2026-12-09 06:36:35.278, the 870 to the M4A1: a shot 0.9 s after the switch kicks the held look up a degree, which settles half a degree a second.
    all.push_back({"a shot, then held", 8300.0, Steps({3.2f, -0.21f}, {{2500, 0.6, 0}, {3600, 4, -1}, {4200, 9, -2}, {5200, 6, 1}, {6200, -5, 2}}, 300.0), {},
                   [](double ms, Look& look) {
                       if (ms >= 2900.0 && ms < 2900.0 + slotplay::kTick)
                           look.pitch += 1.0f * aimrules::kOneDegree;
                       else if (ms >= 2900.0 && ms < 5000.0)
                           look.pitch -= 0.5f * aimrules::kOneDegree / 30.0f;
                   },
                   {2895.0}, true, {3700.0, 4500.0}});
    // A hand at rest since the switch, then 45 degrees in one frame by the stick: a gun in hand; and nothing (the knife), where one such jump is enough for a
    // scripted moment: noticed as soon as the look's written again, 1.5 s later.
    all.push_back({"a stick's turn", 9000.0, Steps(kSwitchLook, {{3000, 45, 0}}, 0.001), {}, {}, {}, true, {}});
    all.push_back({"... the knife in hand", 9000.0, Steps(kSwitchLook, {{3000, 45, 0}}, 0.001), {}, {}, {}, false, {4700.0, 5200.0}, 1});
    return all;
}
slotplay::Out RunFreeze(const Freeze& freeze, double fps, double phase, bool on) {
    Words memory;
    slotplay::Play<Words> play = MakePlay(memory, 2, false);
    play.on = on;
    play.script.fps = fps, play.script.phase = phase;
    play.script.ms = freeze.ms;
    play.script.hand = freeze.hand;
    play.script.gun = Switch(2000.0);
    play.script.camera = freeze.camera;
    play.script.game = freeze.game;
    play.script.shots = freeze.shots;
    if (!freeze.armed)
        play.script.armed = [](double) { return false; };
    return play.Run();
}

// Play that is no freeze, or one nobody may act on (28): the slots known or not, the gun's switches, what the game does to the look itself.
enum class Broken { kNone, kNoChange, kNotFollowed, kAnyLook };  // FreezeWatch without: its change of gun; "seen followed ends it"; the look of the change
struct Calm {
    const char* name;
    bool known;  // every slot written
    slotplay::Script script;
    std::function<void(double, slotplay::Play<Words>&)> before = {};
    Broken breaks = Broken::kNone;  // the rule without this notices a freeze here
};
// Recoil as the game makes it: at the tick after each round the look kicked 0.1 to 0.4 degrees up and up to 0.15 aside, the weapon camera up to 3 degrees
// more off it, gone within a quarter of a second.
std::function<void(double, Look&)> Kicks(std::vector<double> shots) {
    return [shots](double ms, Look& look) {
        for (size_t k = 0; k < shots.size(); ++k)
            if (shots[k] <= ms && shots[k] > ms - slotplay::kTick) {
                look.pitch += static_cast<float>(0.1 + 0.3 * Dice(static_cast<uint32_t>(k))) * aimrules::kOneDegree;
                look.yaw += static_cast<float>(0.3 * Dice(static_cast<uint32_t>(k) + 7777u) - 0.15) * aimrules::kOneDegree;
            }
    };
}
std::function<void(double, Look&)> CameraKicks(std::vector<double> shots) {
    return [shots](double ms, Look& camera) {
        double up = 0.0, aside = 0.0;
        for (size_t k = 0; k < shots.size(); ++k)
            if (shots[k] <= ms && shots[k] > ms - 250.0) {
                const double left = 1.0 - (ms - shots[k]) / 250.0;
                up += 1.4 * left, aside += (1.2 * Dice(static_cast<uint32_t>(k) + 99u) - 0.6) * left;
            }
        camera.pitch += static_cast<float>(std::min(up, 3.0)) * aimrules::kOneDegree;
        camera.yaw += static_cast<float>(std::clamp(aside, -2.0, 2.0)) * aimrules::kOneDegree;
    };
}
std::vector<double> Burst(double from, double to, double aSecond) {
    std::vector<double> shots;
    for (double t = from; t < to; t += 1000.0 / aSecond)
        shots.push_back(t);
    return shots;
}
std::vector<Calm> CalmPlays() {
    std::vector<Calm> all;
    const std::vector<double> burst = Burst(2300.0, 6000.0, 13.0);
    slotplay::Script s;
    // Recoil: 13 rounds a second from 0.3 s after a switch on, the hand about still; then one tracking meanwhile.
    s.ms = 8000.0, s.gun = Switch(2000.0), s.shots = burst, s.game = Kicks(burst), s.camera = CameraKicks(burst);
    s.hand = [](double ms) { return Turned(kSwitchLook, 0.15 * std::sin(ms / 60.0), 0.1 * std::sin(ms / 47.0)); };
    all.push_back({"recoil, the hand still", true, s});
    s.hand = [](double ms) { return Turned(kSwitchLook, 12.0 * std::sin(ms / 500.0), 3.0 * std::sin(ms / 700.0)); };
    all.push_back({"recoil, tracking", true, s});
    // The hand let down 1.3 degrees after the switch, each round kicking the look back up onto that of the switch, the same each time, the weapon camera there.
    s.camera = {}, s.hand = Steps(kSwitchLook, {{2060, 0, -1.3}});
    s.game = [burst](double ms, Look& look) {
        for (const double shot : burst)
            if (shot <= ms && shot > ms - slotplay::kTick)
                look.pitch += 1.3f * aimrules::kOneDegree;
    };
    all.push_back({"recoil, each kick back to the switch's look", true, s});
    // Fast turns from the switch on: 120 degrees to and fro, up to 1000 degrees a second, the game's copies 8 ms after its read; quick small shakes.
    s = {};
    s.ms = 8000.0, s.gun = Switch(2000.0), s.tickWork = 8.0;
    s.hand = [](double ms) { return Turned(kSwitchLook, ms < 2000.0 ? 0.0 : 60.0 * std::sin((ms - 2000.0) / 60.0), 0.0); };
    all.push_back({"fast turns", true, s});
    s.hand = [](double ms) { return Turned(kSwitchLook, ms < 2000.0 ? 0.0 : 3.0 * std::sin((ms - 2000.0) / 70.0), 0.0); };
    all.push_back({"quick shakes about the switch's look", true, s});
    // Comrades' fight of 2026-12-16 05:40:25: the scene takes the gun (the hands' slot, no gun in hand) and 0.6 s later turns the look itself, 2, 5, 9.6 and
    // then 29.3 degrees off and level, for 5 s; the gun back, the look left to the hand. Every slot known, as that day (3 beside it), the hand moving; and none
    // known, the hand still as it was.
    for (const bool known : {true, false}) {
        s = {};
        s.ms = 12000.0, s.gun = Switch(2000.0, 1, 7800.0), s.armed = [](double ms) { return ms < 2000.0 || ms >= 7800.0; };
        s.hand = [known](double ms) { return Turned({0.7926f, -0.2618f}, !known || ms < 2000.0 ? 0.0 : 4.0 * std::sin((ms - 2000.0) / 900.0), 0.0); };
        s.game = [](double ms, Look& look) {
            if (ms < 2600.0 || ms >= 7700.0)
                return;
            const double part = std::min(1.0, (ms - 2600.0) / 170.0);
            look = Turned({0.7926f, -0.2618f}, 29.3 * part * part, 15.0 * part);
        };
        all.push_back({known ? "a fight's scene, the slots known" : "a fight's scene, none known", known, s, {}, Broken::kAnyLook});
    }
    // A scene's turn with the gun in hand 1 s after a switch, the hand moving: 120 degrees over 0.5 s, held 3 s.
    s = {};
    s.ms = 9000.0, s.gun = Switch(2000.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, 6.0 * std::sin(ms / 800.0), 2.0 * std::sin(ms / 600.0)); };
    s.game = [](double ms, Look& look) {
        if (ms >= 3000.0 && ms < 6500.0)
            look = Turned(kSwitchLook, 120.0 * std::min(1.0, (ms - 3000.0) / 500.0), 0.0);
    };
    all.push_back({"a scripted turn", true, s});
    // The moving train, the AT4's raise, a seat (frames aim.cpp's WatchSlots excuses): the freeze's own pattern in them.
    s = {};
    s.ms = 8000.0, s.gun = Switch(2000.0), s.excused = [](double) { return true; };
    s.hand = Steps(kSwitchLook, {{2500, 6, 0}, {4000, -7, 3}});
    all.push_back({"the train, the AT4's raise, a seat", false, s});
    // The AT4's raise on its own: the weapon camera up to 17 degrees off the look for 2 s, the look the one the game reads.
    s = {};
    s.ms = 8000.0, s.gun = Switch(2000.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, 1.5 * std::sin(ms / 400.0), 1.0 * std::sin(ms / 500.0)); };
    s.camera = [](double ms, Look& camera) {
        if (ms >= 2400.0 && ms < 4400.0)
            camera.pitch += static_cast<float>(17.0 * std::sin((ms - 2400.0) / 2000.0 * 3.14159265)) * aimrules::kOneDegree;
    };
    all.push_back({"the weapon camera raised by a scene", true, s});
    // A still hand (its tremor 0.2 degrees) for a minute after a switch to a slot nobody writes: nothing far enough off to say so, and nothing lost by it.
    s = {};
    s.ms = 62000.0, s.gun = Switch(2000.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, 0.1 * std::sin(ms / 60.0), 0.1 * std::sin(ms / 47.0)); };
    all.push_back({"a still hand, the slot not known", false, s});
    // A scene that holds the look 10 s with no switch before it: the hand 3 to 9 degrees off.
    s = {};
    s.ms = 14000.0;
    s.hand = Steps(kSwitchLook, {{3000, 3, 0}, {5000, 9, 4}});
    s.game = [](double ms, Look& look) {
        if (ms >= 2500.0 && ms < 12500.0)
            look = kSwitchLook;
    };
    all.push_back({"a scene holding the look, no switch", true, s, {}, Broken::kNoChange});
    // ... with a switch before it at that very look, the look seen followed since.
    s.gun = Switch(500.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, ms < 500.0 ? 0.0 : ms < 2400.0 ? 5.0 * std::sin((ms - 500.0) / 250.0) : ms < 5000.0 ? 4.0 : 9.0, 0.0); };
    all.push_back({"a scene holding the look, the switch followed", true, s, {}, Broken::kNotFollowed});
    // A scene that takes the look 6 degrees from where it stood at the switch and holds it there 5 s (under what's taken for a scene's turn, so nothing else tells
    // of it), the hand still and then a little about.
    s = {};
    s.ms = 9000.0, s.gun = Switch(2000.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, ms < 4000.0 ? 0.0 : 1.5 * std::sin((ms - 4000.0) / 500.0), 0.0); };
    s.game = [](double ms, Look& look) {
        if (ms >= 2200.0 && ms < 7200.0)
            look = Turned(kSwitchLook, 6.0 * std::min(1.0, (ms - 2200.0) / 150.0), 0.0);
    };
    all.push_back({"a scene holding another look after the switch", true, s, {}, Broken::kAnyLook});
    // A scene with nothing in the hands that turns the look 40 degrees away for a second, back to where it stood at the switch, and holds it there 5 s: the mod
    // writes again once it has been quiet 1.5 s, the hand 4 degrees off.
    s = {};
    s.ms = 10000.0, s.gun = Switch(2000.0), s.armed = [](double) { return false; };
    s.hand = Steps(kSwitchLook, {{2700, 4, 0}});
    s.game = [](double ms, Look& look) {
        if (ms >= 2600.0 && ms < 8600.0)
            look = Turned(kSwitchLook, ms < 3600.0 ? 40.0 : 0.0, 0.0);
    };
    all.push_back({"a scene back at the switch's look", true, s, {}, Broken::kNoChange});
    // A scene that holds the look where it stood at the switch and leads the weapon camera itself, 6 degrees over it (a gun raised for him), the hand 3 off.
    s = {};
    s.ms = 9000.0, s.gun = Switch(2000.0);
    s.hand = Steps(kSwitchLook, {{2300, 3, 0}});
    s.game = [](double ms, Look& look) {
        if (ms >= 2050.0 && ms < 8000.0)
            look = kSwitchLook;
    };
    s.camera = [](double ms, Look& camera) {
        if (ms >= 2050.0 && ms < 8000.0)
            camera.pitch += 6.0f * aimrules::kOneDegree;
    };
    all.push_back({"a scene leading the weapon camera", true, s});
    // The game's own limits of the pitch, the hand past them from before the switch on, its yaw still and then turning.
    for (const double limit : {-70.0, -45.0, 45.0, 85.0}) {
        s = {};
        s.ms = 9000.0, s.gun = Switch(2000.0);
        s.hand = [limit](double ms) { return Turned({2.0f, 0.0f}, ms < 5000.0 ? 0.0 : 25.0 * std::sin((ms - 5000.0) / 600.0), limit + (limit < 0.0 ? -6.0 : 4.0)); };
        s.game = [limit](double, Look& look) {
            const float most = static_cast<float>(limit) * aimrules::kOneDegree;
            look.pitch = limit < 0.0 ? std::max(look.pitch, most) : std::min(look.pitch, most);
        };
        all.push_back({limit == -70.0 ? "the pitch's limit at -70" : limit == -45.0 ? "... at -45" : limit == 45.0 ? "... at 45" : "... at 85", true, s});
    }
    // A grenade thrown by its key (its own slot read for 0.46 s: bf3vr_1202s2_p5_before_relaunch.log 11:13:36.560), nobody writing it, the hand turning.
    s = {};
    s.ms = 8000.0, s.gun = Switch(2000.0, 1, 2460.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, 8.0 * std::sin(ms / 400.0), 0.0); };
    all.push_back({"a grenade's 0.46 s", false, s});
    // The runtime's menu closed just after a switch (a hand-over): the desktop's pointer turns the game's look 60 degrees and holds it there 0.4 s.
    s = {};
    s.ms = 8000.0, s.gun = Switch(2000.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, 4.0 * std::sin(ms / 700.0), 0.0); };
    s.game = [](double ms, Look& look) {
        if (ms >= 2600.0 && ms < 3000.0)
            look = Turned(kSwitchLook, 60.0, 0.0);
    };
    all.push_back({"a hand-over's jump", true, s, [](double ms, slotplay::Play<Words>& p) { aimrules::NoteFocus(p.jumps, ms < 1000.0 || ms >= 2550.0, p.Clock(ms)); }});
    // A launcher's sway: the weapon camera up to 0.6 degrees about a look that's followed.
    s = {};
    s.ms = 10000.0, s.gun = Switch(2000.0);
    s.hand = [](double ms) { return Turned(kSwitchLook, 5.0 * std::sin(ms / 900.0), 2.0 * std::sin(ms / 1100.0)); };
    s.camera = [](double ms, Look& camera) {
        camera.yaw += 0.6f * aimrules::kOneDegree * static_cast<float>(std::sin(ms / 400.0));
        camera.pitch += 0.4f * aimrules::kOneDegree * static_cast<float>(std::sin(ms / 630.0));
    };
    all.push_back({"a launcher's sway", true, s});
    return all;
}
slotplay::Out RunCalm(const Calm& calm, double fps, double phase, bool on, Broken broken = Broken::kNone) {
    Words memory;
    slotplay::Play<Words> play = MakePlay(memory, 2, calm.known);
    play.on = on;
    play.script = calm.script;
    play.script.fps = fps, play.script.phase = phase;
    play.keepWrites = true;
    play.before = [&calm, broken](double ms, slotplay::Play<Words>& p) {
        if (calm.before)
            calm.before(ms, p);
        aimrules::FreezeWatch& w = p.watch.freeze;
        if (broken == Broken::kNotFollowed)
            w.followed = aimrules::LooksSeen{};
        if (broken != Broken::kNoChange && broken != Broken::kAnyLook)
            return;
        const uintptr_t gun = w.gun;
        if (gun && !w.armed)  // (as if the gun had changed long ago, every time)
            w.gun = 1, w.Gun(gun, p.watch.ring, 1);
        if (broken == Broken::kAnyLook)
            w.atChange.Add(p.m.Float(p.found), p.m.Float(p.found + 0xC), p.Clock(ms));
    };
    return play.Run();
}

// A hand in a fight, two minutes of it: it sways and tracks, and about once a second flicks up to `most` degrees within 0.15 to 0.35 s; the pitch within 35
// degrees of level.
std::function<Look(double)> Fighting(uint32_t seed, double most) {
    struct Flick {
        double ms, over, yaw, pitch;  // from when on, how long it takes, how far it turns; where it's gone to before it
        double yawBefore, pitchBefore;
    };
    std::vector<Flick> flicks;
    double yawAt = 0.0, pitchAt = -6.0;
    for (uint32_t k = 0; k < 140; ++k) {
        const uint32_t n = seed * 1000003u + k * 17u;
        const double yaw = most * (2.0 * Dice(n + 2) - 1.0), pitch = std::clamp(0.2 * most * (2.0 * Dice(n + 3) - 1.0), -33.0 - pitchAt, 33.0 - pitchAt);
        flicks.push_back({k * 900.0 + 500.0 * Dice(n), 150.0 + 200.0 * Dice(n + 1), yaw, pitch, yawAt, pitchAt});
        yawAt += yaw, pitchAt += pitch;
    }
    return [flicks](double ms) {
        double yaw = 0.0, pitch = -6.0;
        const size_t now = std::min(flicks.size() - 1, static_cast<size_t>(ms / 900.0));
        for (size_t k = now > 0 ? now - 1 : 0; k <= now; ++k) {  // (each is over by the next)
            const double part = std::clamp((ms - flicks[k].ms) / flicks[k].over, 0.0, 1.0), smooth = part * part * (3.0 - 2.0 * part);
            if (k + 1 == now || now == 0 || part > 0.0)
                yaw = flicks[k].yawBefore + flicks[k].yaw * smooth, pitch = flicks[k].pitchBefore + flicks[k].pitch * smooth;
        }
        return Turned({1.1f, 0.0f}, yaw + 3.0 * std::sin(ms / 1130.0) + 0.1 * std::sin(ms / 19.0), pitch + 2.0 * std::sin(ms / 870.0) + 0.08 * std::sin(ms / 23.0));
    };
}
// The gun in hand, changed at random every 2 to 14 s among `guns` slots.
std::function<int(double)> Switches(uint32_t seed, int guns, double ms) {
    std::vector<std::pair<double, int>> at{{0.0, 0}};
    for (uint32_t n = 0; at.back().first < ms; ++n) {
        const int other = (at.back().second + 1 + static_cast<int>(Dice(seed * 31u + n * 3u + 1u) * (guns - 1))) % guns;
        at.push_back({at.back().first + 2000.0 + 12000.0 * Dice(seed * 31u + n * 3u), other});
    }
    return [at](double t) {
        int gun = 0;
        for (const auto& [from, g] : at)
            if (t >= from)
                gun = g;
        return gun;
    };
}
constexpr double kRates[] = {30.0, 36.0, 48.0, 60.0, 66.0, 72.0, 90.0, 120.0, 144.0};  // frames a second (the two freezes of 2026-12-16: 48 to 72)
constexpr int kPhases = 5;

}  // namespace

int main() {
    std::mt19937 rng(20261113);

    // ---- 1 ----
    {
        const float cy = 1.0f, cp = -0.3f;
        const bool a = aimrules::StrictPair(1.0099f, cp, cy, cp, false), b = !aimrules::StrictPair(1.0101f, cp, cy, cp, false);
        const bool c = aimrules::StrictPair(cy, -0.3099f, cy, cp, false), d = !aimrules::StrictPair(cy, -0.3101f, cy, cp, false);
        const bool e = aimrules::StrictPair(6.2800f, cp, -0.0031f, cp, false);
        const bool g = !aimrules::StrictPair(0.019f, cp, 5.0f, cp, true) && aimrules::StrictPair(6.9f, cp, 5.0f, cp, true) &&
                       !aimrules::StrictPair(7.01f, cp, 5.0f, cp, true) && aimrules::StrictPair(-6.9f, cp, 5.0f, cp, true);
        Report("1a", "StrictPair: the walk's own test", a && b && c && d && e && g, "0.0099 %d, 0.0101 refused %d; pitch %d %d; across the wrap %d; any yaw %d", a, b, c,
               d, e, g);
        int differ = 0;
        for (int k = 0; k < 2000000; ++k) {
            const float y = AnyFloat(rng), p = AnyFloat(rng), camY = AnyFloat(rng), camP = (k % 3) ? p + (static_cast<float>(rng() % 2001) - 1000.0f) * 2e-5f : AnyFloat(rng);
            const bool any = rng() & 1;
            differ += aimrules::StrictPair(y, p, camY, camP, any) != OldPairTest(y, p, camY, camP, any);
        }
        Report("1b", "StrictPair equal to 40be42d's test", differ == 0, "%d of 2000000 random pairs differ", differ);
    }

    // ---- 2 ----
    {
        const float cy = 1.0f, cp = -0.3f;
        const bool a = aimrules::NearPair(1.049f, cp, cy, cp, false) && !aimrules::NearPair(1.051f, cp, cy, cp, false);
        const bool b = aimrules::NearPair(cy, -0.349f, cy, cp, false) && !aimrules::NearPair(cy, -0.351f, cy, cp, false);
        const bool c = !aimrules::NearPair(0.0f, cp, 0.03f, cp, false) && !aimrules::NearPair(cy, 0.015f, cy, 0.03f, false) && !aimrules::NearPair(0.01f, cp, 0.03f, cp, true);
        const bool d = aimrules::NearPair(5.0f, cp, 1.0f, -0.29f, true) && !aimrules::NearPair(7.01f, cp, 1.0f, cp, true) && !aimrules::NearPair(5.0f, cp, 1.0f, -0.36f, true);
        const bool e = aimrules::NearPair(6.27f, -0.2f, -0.01f, -0.2f, false);
        // The pass by the pitch alone's walk: within kStrict of the camera's pitch at the window.
        const bool f = aimrules::NearPair(5.0f, -0.3099f, 1.0f, cp, true, aimrules::kStrict) && !aimrules::NearPair(5.0f, -0.3101f, 1.0f, cp, true, aimrules::kStrict) &&
                       !aimrules::NearPair(0.01f, -0.3f, 1.0f, cp, true, aimrules::kStrict);
        Report("2", "NearPair: within 0.05 at the window, no zeros", a && b && c && d && e && f,
               "yaw %d, pitch %d, zeros refused %d, any yaw %d, 6.27 against -0.01 %d, the pitch alone within 0.01 %d", a, b, c, d, e, f);
    }

    // ---- 3 ----
    {
        auto keeps = [](double degPerSec, int test) {
            const Turning look{degPerSec * kDeg};
            const double start = 0.0, read = 0.203;  // the walk's start, the slot's window 203 ms in
            const float slot = static_cast<float>(look.SlotAt(read)), pitch = -0.3f;
            if (test == 0)  // 40be42d: the camera read once, at the walk's start
                return aimrules::StrictPair(slot, pitch, static_cast<float>(look.CameraAt(start)), pitch, false);
            if (test == 1)  // the near test, the camera read just after the window
                return aimrules::NearPair(slot, pitch, static_cast<float>(look.CameraAt(read + 0.0005)), pitch, false);
            // After the hold: the look held from 0.6 s (the walk over), the camera settled 60 ms on, the pair and the camera read at one instant.
            Turning held = look;
            held.stop = 0.6;
            const double at = held.stop + 0.06 + 0.005;
            return aimrules::StrictPair(static_cast<float>(held.SlotAt(at)), pitch, static_cast<float>(held.CameraAt(at)), pitch, false);
        };
        const bool oldOk = keeps(2, 0) && !keeps(5, 0);
        const bool nearOk = keeps(20, 1) && keeps(80, 1) && !keeps(90, 1);
        bool heldOk = true;
        for (double v : {2.0, 20.0, 80.0, 90.0, 200.0, 500.0})
            heldOk = heldOk && keeps(v, 2);
        Report("3", "a walk against a turning look", oldOk && nearOk && heldOk,
               "40be42d's keeps 2 deg/s %d, loses 5 %d; the near test keeps 20 %d and 80 %d, loses 90 %d; strict after the hold at every speed %d", keeps(2, 0),
               !keeps(5, 0), keeps(20, 1), keeps(80, 1), !keeps(90, 1), heldOk);
    }

    // ---- 4 ----
    {
        const bool on = aimrules::PitchPassWanted(-1, false, true) && aimrules::PitchPassWanted(0, false, true) && aimrules::PitchPassWanted(1, false, true) &&
                        !aimrules::PitchPassWanted(2, false, true) && !aimrules::PitchPassWanted(5, false, true) && !aimrules::PitchPassWanted(0, true, true);
        const bool off = aimrules::PitchPassWanted(0, false, false) && aimrules::PitchPassWanted(5, false, false) && !aimrules::PitchPassWanted(5, true, false);
        Report("4", "PitchPassWanted", on && off, "with find %d, without (as before) %d", on, off);
    }

    // ---- 5 ----
    {
        const bool a = aimrules::ProofTurn(0.5f, 0.5f) == 0.0f && aimrules::ProofTurn(0.503f, 0.5f) == 0.0f && aimrules::ProofTurn(0.5f + 0.0244f, 0.5f) == 0.0f;
        const float train = aimrules::ProofTurn(0.5f + 0.2443f, 0.5f);
        const bool b = std::fabs(train - 0.2443f) < 1e-5f;
        const bool c = aimrules::ProofTurn(-3.13f, 3.13f) == 0.0f;
        // The pass by the pitch alone before: the camera's yaw at its start, the pair's 1.5 s later, the look turning 10 degrees a second.
        const float cameraAtStart = 1.0f, pairLater = cameraAtStart - 15.0f * kDeg;
        const float before = OldVehicleTurn(std::remainder(cameraAtStart - pairLater, 2.0f * kPi)), now = aimrules::ProofTurn(pairLater, pairLater);
        const bool d = std::fabs(before / kDeg - 15.0f) < 0.01f && now == 0.0f;
        bool same = true;
        for (int k = 0; k < 200000; ++k) {
            const float off = (static_cast<float>(rng() % 200001) - 100000.0f) * 1e-5f;
            same = same && SameBits(aimrules::VehicleTurn(off), OldVehicleTurn(off));
        }
        Report("5", "ProofTurn: the vehicle's turn at the proof", a && b && c && d && same,
               "on foot none %d; 14 degrees kept %d (%.4f); across the wrap %d; 40be42d's pass %.1f degrees, the proof's %.1f %d; VehicleTurn as before %d", a, b, train, c,
               before / kDeg, now / kDeg, d, same);
    }

    // ---- 6 ----
    {
        const float gaps[] = {0.1f, 0.2f, 0.3f, 0.45f, 0.6f, 1.0f, 2.0f, -0.3f};
        const long cutWanted[] = {0, 0, 0, 0, 1, 2, 4, 0}, lastWanted[] = {0, 1, 1, 1, 1, 2, 4, -1};
        bool cutOk = true, lastOk = true, busyOk = true;
        char got[160] = {};
        int used = 0;
        for (size_t k = 0; k < std::size(gaps); ++k) {
            aimrules::MouseAxis off, recent, quiet;
            quiet.quiet = 4;
            recent.quiet = 2;
            const long c = aimrules::MouseStep(gaps[k] * kDeg, 230.0f, off, false), r = aimrules::MouseStep(gaps[k] * kDeg, 230.0f, recent, true),
                       q = aimrules::MouseStep(gaps[k] * kDeg, 230.0f, quiet, true);
            cutOk = cutOk && c == cutWanted[k];
            busyOk = busyOk && r == cutWanted[k];
            lastOk = lastOk && q == lastWanted[k];
            used += std::snprintf(got + used, sizeof(got) - used, "%s%ld/%ld", k ? " " : "", c, q);
        }
        aimrules::MouseAxis a, b, n1, n2;
        const bool cap = aimrules::MouseStep(80.0f * kDeg, 230.0f, a, true) == 150 && aimrules::MouseStep(-80.0f * kDeg, 230.0f, b, false) == -150;
        n1.quiet = 10, n2.quiet = 10;
        const bool broken = aimrules::MouseStep(kNaN, 230.0f, n1, true) == 0 && aimrules::MouseStep(kInf, 230.0f, n2, true) == 0 &&
                            aimrules::MouseStep(-kInf, 230.0f, n2, false) == 0;
        // Straight back after a last step: not sent; the same way again: sent; after a cut step: free again.
        aimrules::MouseAxis g;
        g.quiet = 4;
        const long s1 = aimrules::MouseStep(0.2f * kDeg, 230.0f, g, true);
        g.quiet = 4;
        const long s2 = aimrules::MouseStep(-0.2f * kDeg, 230.0f, g, true);
        g.quiet = 4;
        const long s3 = aimrules::MouseStep(0.2f * kDeg, 230.0f, g, true);
        const long s4 = aimrules::MouseStep(1.0f * kDeg, 230.0f, g, true);
        g.quiet = 4;
        const long s5 = aimrules::MouseStep(-0.2f * kDeg, 230.0f, g, true);
        const bool guard = s1 == 1 && s2 == 0 && s3 == 1 && s4 == 2 && s5 == -1;
        int differ = 0;
        for (int k = 0; k < 2000000; ++k) {
            const float gap = (k % 4) ? (static_cast<float>(rng() % 2000001) - 1000000.0f) * 1e-6f : (static_cast<float>(rng() % 20001) - 10000.0f) * 1e-3f;
            aimrules::MouseAxis ax;
            ax.quiet = static_cast<int>(rng() % 8);
            differ += aimrules::MouseStep(gap, 230.0f, ax, false) != OldMouseStep(gap);
        }
        Report("6", "MouseStep: single steps", cutOk && lastOk && busyOk && cap && broken && guard && differ == 0,
               "cut/last %s; counts sent lately: the cut %d; the cap %d; not finite none %d; straight back held %d (%ld %ld %ld %ld %ld); %d of 2000000 differ from 40be42d's",
               got, busyOk, cap, broken, guard, s1, s2, s3, s4, s5, differ);
    }

    // ---- 7 ----
    {
        double worstOn = 0.0, worstOff = 0.0;
        int sentOn = 0;
        for (double count : {0.20, 0.246, 0.29})
            for (int delay : {1, 2, 0})
                for (double start = -3.0; start <= 3.001; start += 0.25)
                    for (unsigned seed : {1u, 2u}) {
                        const LoopEnd on = RunLoop(start, count, delay, Stepper::kLast, 0.0, seed), off = RunLoop(start, count, delay, Stepper::kCut, 0.0, seed);
                        worstOn = std::max(worstOn, std::fabs(on.endDeg));
                        worstOff = std::max(worstOff, std::fabs(off.endDeg));
                        sentOn += on.lastSent;
                    }
        Report("7a", "mouse aim's loop with the last step", worstOn <= 0.15 && sentOn == 0, "worst end %.3f degrees (0.15 at most), counts in the last 10 frames %d",
               worstOn, sentOn);
        Report("7b", "mouse aim's loop without it, as before", worstOff <= 0.50, "worst end %.3f degrees (0.50 at most)", worstOff);
        // Plain rounding of half the gap (the other way to close the last count): in this model it comes to rest too, but only within a count.
        double worstRound = 0.0;
        int roundSent = 0;
        for (double count : {0.20, 0.246, 0.29})
            for (int delay : {1, 2, 0})
                for (double start = -3.0; start <= 3.001; start += 0.25) {
                    const LoopEnd r = RunLoop(start, count, delay, Stepper::kRound, 0.0, 1);
                    worstRound = std::max(worstRound, std::fabs(r.endDeg));
                    roundSent += r.lastSent;
                }
        Report("7c", "plain rounding of half the gap: no nearer than the last step", worstRound >= worstOn,
               "its worst end %.3f degrees, the last step's %.3f; its counts in the last 10 frames %d", worstRound, worstOn, roundSent);
        // A count of 0.35 degrees (the review: a count more than 0.30 crosses the band, and a last step free to go straight back swings).
        int cycleFree = 0, cycleHeld = 0;
        double restHeld = 0.0;
        for (int delay : {1, 2})
            for (double start = -3.0; start <= 3.001; start += 0.25) {
                cycleFree += RunLoop(start, 0.35, delay, Stepper::kLastNoGuard, 0.0, 3).lastSent;
                const LoopEnd held = RunLoop(start, 0.35, delay, Stepper::kLast, 0.0, 3);
                cycleHeld += held.lastSent;
                restHeld = std::max(restHeld, std::fabs(held.endDeg));
            }
        Report("7d", "a count of 0.35 degrees: no swing with the last step held", cycleFree > 0 && cycleHeld == 0 && restHeld <= 0.35,
               "a last step free to go back: %d counts in the last 10 frames; held: %d, at rest within %.3f degrees (a count at most)", cycleFree, cycleHeld, restHeld);
        // A count of 0.5 degrees, twice what mouse aim takes it for, 2 frames late: the half-gap step itself swings (so it did at 40be42d); the last
        // step adds no swing of its own to it.
        int cutSwing = 0, lastSwing = 0;
        for (double start = -3.0; start <= 3.001; start += 0.25) {
            cutSwing += RunLoop(start, 0.5, 2, Stepper::kCut, 0.0, 3).lastSent;
            lastSwing += RunLoop(start, 0.5, 2, Stepper::kLast, 0.0, 3).lastSent;
        }
        Report("7e", "a count of 0.5 degrees 2 frames late: the half-gap step's own swing, as before", cutSwing > 0 && lastSwing <= cutSwing,
               "counts in the last 10 frames: the cut step alone %d, with the last step %d", cutSwing, lastSwing);
        double lagOn = 0.0, lagOff = 0.0;
        for (unsigned seed : {1u, 2u, 3u}) {
            lagOn = std::max(lagOn, RunLoop(0.0, 0.246, 0, Stepper::kLast, 20.0, seed).meanLateDeg);
            lagOff = std::max(lagOff, RunLoop(0.0, 0.246, 0, Stepper::kCut, 20.0, seed).meanLateDeg);
        }
        Report("7f", "a hand turning 20 degrees a second", lagOn <= lagOff + 0.246, "mean gap %.3f degrees with the last step, %.3f without", lagOn, lagOff);
    }

    // ---- 8 ----
    {
        aimrules::Proven table;
        uintptr_t oldFor = 0, oldAddress = 0;  // 40be42d's one pair
        const uintptr_t soldier = 0xD8B037B0, slot = 0xE76567CC;
        bool same = true;
        for (int k = 0; k < 6; ++k) {  // found, lost, found again: the same address all life
            table.Remember(soldier, slot, 0);
            oldFor = soldier, oldAddress = slot;
            table.For(soldier);
            same = same && table.entry[0].address == (oldFor == soldier ? oldAddress : 0) && table.Count() == 1;
        }
        table.Remember(soldier, 0xE7705DCC, 1);
        const bool second = table.entry[0].address == 0xE7705DCC && table.entry[1].address == slot && table.entry[0].swap == 1 && table.Count() == 2;
        table.Remember(soldier, slot, 1);
        const bool front = table.entry[0].address == slot && table.entry[1].address == 0xE7705DCC && table.Count() == 2;
        table.Remember(soldier, 0x1000, 2), table.Remember(soldier, 0x2000, 2), table.Remember(soldier, 0x3000, 2);
        const bool oldest = table.Count() == 4 && table.entry[0].address == 0x3000 && table.entry[3].address == slot;
        table.Remember(soldier, 0, 3);
        const bool none = table.Count() == 4 && table.entry[0].address == 0x3000;
        table.For(0x12345678);
        const bool fresh = table.Count() == 0 && table.soldier == 0x12345678;
        Report("8", "Proven: what proved itself, per soldier", same && second && front && oldest && none && fresh,
               "one address all life as 40be42d's pair %d; another first %d; the same again to the front %d; the fifth drops the oldest %d; 0 nothing %d; a new soldier %d",
               same, second, front, oldest, none, fresh);
    }
    {
        // The look written to is still the one that proved (#137): the block of the crash of 2026-12-23 16:24 as it proved; its level pitch; then a component of
        // the soldier in its place (its list's address where the zeros were); another look's first word; one that proved without the shape, never judged.
        auto bits = [](float f) { uint32_t u; std::memcpy(&u, &f, 4); return u; };
        const uint32_t proved = 0xEAE590B0;
        const uint32_t look[7] = {proved, 0, 0, bits(2.7792f), 0, 0, bits(-0.0268f)}, level[7] = {proved, 0, 0, bits(2.7792f), 0, 0, 0};
        const uint32_t component[7] = {0x02089EF0, 0, 0xD573BD90, bits(2.7792f), 0, 0, 0}, inPlace[7] = {proved, 0, 0xD573BD90, bits(2.7792f), 0, 0, 0};
        const uint32_t other[7] = {0xE1AD55E0, 0, 0, bits(2.7792f), 0, 0, bits(-0.0268f)};
        using aimrules::LookStillThere;
        const bool kept = LookStillThere(proved, look) && LookStillThere(proved, level) && LookStillThere(0, component);
        const bool gone = !LookStillThere(proved, component) && !LookStillThere(proved, inPlace) && !LookStillThere(proved, other);
        const std::string source = ReadSource("src/aim.cpp");
        const size_t targets = source.find("bool Targets(uintptr_t& yawAddress"), judged = source.find("!aimrules::LookStillThere(g_foundWord.load(), words)", targets),
                     taken = source.find("yawAddress = found;", targets);
        const bool first = targets != std::string::npos && judged != std::string::npos && taken != std::string::npos && judged < taken;
        // The other ways to it (the verifier, 2026-12-23): a scene's end takes its word up, the row's copies are judged by theirs, and an address that proved
        // before is asked before its nudge; its word is kept with it.
        aimrules::Proven kept137;
        kept137.Remember(1, 0x1000, 0, 0, proved);
        const size_t quick = source.find("const uint32_t provedWord = entryOf[n] >= 0"), asked = source.find("!aimrules::LookStillThere(provedWord, block)", quick),
                     nudged = source.find("switch (Proves(tries[n], true, true, &offset))", quick);
        const bool ways = kept137.entry[0].word == proved && source.find("g_foundWord = Together() && SlotShaped(r.address, y, p) ? r.word : 0;") != std::string::npos &&
                          source.find("                g_slotWord[n] = first;") != std::string::npos && quick != std::string::npos && asked < nudged && nudged != std::string::npos;
        Report("8h", "a scene's end, the row's copies and the quick tries ask the same (#137)", ways, "the word kept with the proof %d", kept137.entry[0].word == proved);
        // 8i: a nudge undone (aim.cpp's Undo): over the nudge itself and a small turn on it, never over a zero the game put there (2026-12-24's crash).
        const float pitchWas = -0.0285f, pitchNudged = pitchWas + 0.03f, none = 0.0f;
        const uint32_t whole = 3;
        float small3 = 0.0f;
        std::memcpy(&small3, &whole, sizeof(small3));
        const float made = none - 0.03f;
        uint32_t madeWord = 0;
        std::memcpy(&madeWord, &made, sizeof(madeWord));
        const bool undone = aimrules::NudgeStill(pitchNudged, pitchNudged, 0.03f) && aimrules::NudgeStill(pitchNudged + 0.004f, pitchNudged, 0.03f) && aimrules::NudgeStill(1.03f, 1.03f, 0.03f);
        const bool left = !aimrules::NudgeStill(0.0f, 0.0f, -0.03f) && !aimrules::NudgeStill(none, pitchNudged, 0.03f) && !aimrules::NudgeStill(-0.0f, pitchNudged, 0.03f) && !aimrules::NudgeStill(small3, pitchNudged, 0.03f) &&
                          !aimrules::NudgeStill(pitchNudged + 0.02f, pitchNudged, 0.03f);
        Report("8i", "a nudge isn't taken back off an empty pointer", undone && left && madeWord == 0xBCF5C28F && source.find("aimrules::NudgeStill(now, nudged, nudge)") != std::string::npos,
               "undone %d, a zero left alone %d; it would have become %08X, the crash's word", undone, left, madeWord);
        Report("8g", "the look's memory another's now: not written (#137)", kept && gone && first, "the look kept %d, another's refused %d, asked before the address is given %d", kept, gone,
               first);
    }
    {
        // Every look proved for this soldier (together, #98): the newest first, each once, its block's first word as it was then; another soldier's none.
        aimrules::KnownLooks t;
        t.Add(1, 0xECC69A4C, 0xE13326C0), t.Add(1, 0xECC6A3CC, 0xE13326C0), t.Add(1, 0xED17A08C, 0xE1215670);  // (the rifle's, the pistol's, the knife's)
        const bool three = t.address[0] == 0xED17A08C && t.address[1] == 0xECC6A3CC && t.address[2] == 0xECC69A4C && !t.address[3] && t.word[0] == 0xE1215670;
        t.Add(1, 0xECC69A4C, 0xE1111111);
        const bool again = t.address[0] == 0xECC69A4C && t.word[0] == 0xE1111111 && t.address[1] == 0xED17A08C && t.address[2] == 0xECC6A3CC && !t.address[3];
        t.Add(1, 0, 5), t.Add(1, 0x1000, 0);
        const bool nothing = t.address[0] == 0xECC69A4C && !t.address[3];
        for (uintptr_t k = 0; k < 20; ++k)
            t.Add(1, 0x20000 + k * 0x40, 7);
        const bool full = t.address[0] == 0x20000 + 19 * 0x40 && t.address[aimrules::kKnownLooks - 1] == 0x20000 + (20 - aimrules::kKnownLooks) * 0x40;
        t.Add(2, 0x30000, 9);
        const bool fresh = t.soldier == 2 && t.address[0] == 0x30000 && !t.address[1];
        Report("8b", "KnownLooks: every look proved for this soldier, the newest first, each once, the oldest dropped when full; another soldier's none",
               three && again && nothing && full && fresh, "three %d, one again %d, no address or word %d, full %d, another soldier %d", three, again, nothing, full,
               fresh);
    }
    {
        // What is written is always an angle when read back (#99): the smoothing's way down to exactly level, as the head comes to rest.
        int refused = 0, refusedBefore = 0;
        float most = 0.0f;
        for (const float from : {-0.12f, 0.12f})
            for (float v = from; std::fabs(v) > 1e-12f; v *= 0.8f) {
                const float w = aimrules::AngleToWrite(v);
                refused += !aimrules::LooksLikeAngle(w, true) || std::signbit(w) != std::signbit(v);
                refusedBefore += !aimrules::LooksLikeAngle(v, true);
                most = std::max(most, std::fabs(w - v));
            }
        const bool rest = aimrules::AngleToWrite(0.0f) == 0.0f && aimrules::AngleToWrite(-0.1054f) == -0.1054f && aimrules::AngleToWrite(6.28f) == 6.28f &&
                          aimrules::LooksLikeAngle(aimrules::AngleToWrite(-9.8774e-07f), true);
        Report("8c", "an angle written is one when it's read back, all the way down to level; every other as it was", refused == 0 && refusedBefore > 0 && rest && most <= 2e-6f,
               "refused %d, as it was before %d; moved by %g at most", refused, refusedBefore, static_cast<double>(most));
        // A proved look's neighbours kept (#99): after the proved ones, each once, and the first to go when a new one proves itself with the list full.
        aimrules::KnownLooks row;
        row.Add(1, 0x1000, 7);
        row.Keep(0x1040, 7);
        row.Keep(0x1040, 7);
        row.Keep(0x1000, 7);
        row.Keep(0x1080, 0);
        const bool kept = row.address[0] == 0x1000 && row.address[1] == 0x1040 && row.word[1] == 7 && !row.address[2];
        for (uintptr_t k = 2; k < 40; ++k)
            row.Keep(0x1000 + k * 0x40, 7);
        const bool room = row.address[0] == 0x1000 && row.address[aimrules::kKnownLooks - 1] == 0x1000 + (aimrules::kKnownLooks - 1) * 0x40;
        row.Add(1, 0x900000, 9);
        const bool front = row.address[0] == 0x900000 && row.address[1] == 0x1000 && row.address[2] == 0x1040;
        Report("8e", "KnownLooks::Keep: a proved look's neighbours kept after it, never in a proved one's place", kept && room && front, "kept %d, full %d, a new proof first %d",
               kept, room, front);
        // The slots' keys (SlotKey): the pistol (0x101) drawn for the first time, the rifle's look (0x100) proved: it isn't waited for; back to the rifle, it is.
        const bool first = !aimrules::KnownLikely(true, false, 0, 0.0f, aimrules::Proven::OtherWeapon(0x100, 0x101)),
                   back = aimrules::KnownLikely(true, false, 0, 0.0f, aimrules::Proven::OtherWeapon(0x100, 0x100)),
                   before = aimrules::KnownLikely(true, false, 0, 0.0f, aimrules::Proven::OtherWeapon(0, 0));
        Report("8d", "together: the slot told is the gun's key, so another gun's look doesn't hold the search back", first && back && before,
               "another gun %s, the same %s, none told (before) %s", first ? "not waited for" : "waited for", back ? "waited for" : "not", before ? "waited for" : "not");
    }

    // ---- 9 ----
    {
        const bool newest = aimrules::KnownLikely(true, false, 0, 1e9f) && aimrules::KnownLikely(true, false, 4, 0.5f);
        const bool older = aimrules::KnownLikely(false, false, 0, 0.04f) && !aimrules::KnownLikely(false, false, 0, 0.06f);
        const bool take = !aimrules::KnownLikely(true, true, 0, 0.0f) && !aimrules::KnownLikely(false, true, 0, 0.0f);
        // The user's try: the take at 10:39:40.629, the next search at 10:39:41.751: 40be42d waited (a known address), the take's rule doesn't.
        const bool oldWaited = true /* likely = known != 0 */, nowWaits = aimrules::KnownLikely(true, /*takenSince*/ true, 0, 1e9f);
        int strikes = 0;
        bool four = true;
        for (int k = 0; k < 4; ++k)
            strikes = aimrules::StrikesAfter(strikes, aimrules::Answer::kOverwritten, false), four = four && aimrules::KnownLikely(true, false, strikes, 0.0f);
        const int fifthStrikes = aimrules::StrikesAfter(strikes, aimrules::Answer::kNearNotMatching, false);
        const bool fifth = !aimrules::KnownLikely(true, false, fifthStrikes, 0.0f);
        const bool reset = aimrules::StrikesAfter(4, aimrules::Answer::kBusy, false) == 0 && aimrules::StrikesAfter(4, aimrules::Answer::kYes, true) == 0;
        const bool kept = aimrules::StrikesAfter(2, aimrules::Answer::kKept, true) == 3 && aimrules::StrikesAfter(2, aimrules::Answer::kKept, false) == 2;
        const bool nothing = aimrules::StrikesAfter(2, aimrules::Answer::kNo, true) == 2 && aimrules::StrikesAfter(2, aimrules::Answer::kNone, false) == 2;
        const bool route = aimrules::RouteLikely(false, 0, 0.04f) && !aimrules::RouteLikely(false, 0, 0.06f) && !aimrules::RouteLikely(true, 0, 0.0f) &&
                           !aimrules::RouteLikely(false, 5, 0.0f) && aimrules::RouteLikely(false, 4, 0.0f);
        Report("9", "waiting for what proved itself", newest && older && take && oldWaited && !nowWaits && four && fifth && reset && kept && nothing && route,
               "the newest as before %d; an older by its pitch %d; none after a take %d (40be42d waited %d, now %d); 4 strikes wait %d, the 5th ends it %d; busy or a "
               "proof start again %d; kept a strike for the route alone %d; a refusal none %d; the route %d",
               newest, older, take, oldWaited, nowWaits, four, fifth, reset, kept, nothing, route);
    }

    // ---- 10 ----
    {
        const bool yawMoved = aimrules::PullTeaches(-0.975f, -0.2033f, false, true, 1.5f, -1.5f) == 0 && aimrules::PullTeaches(-0.975f, -0.2033f, false, false, 1.5f, -1.5f) == -1;
        const bool real = aimrules::PullTeaches(1.55f, 1.4835f, true, true, 1.5f, -1.5f) == 1 && aimrules::PullTeaches(-1.2f, -0.7854f, true, true, 1.5f, -1.5f) == -1;
        const bool shallow = aimrules::PullTeaches(0.85f, 0.5f, true, true, 1.5f, -1.5f) == 0 && aimrules::PullTeaches(-0.85f, -0.5f, true, false, 1.5f, -1.5f) == 0;
        const bool beyond = aimrules::PullTeaches(-1.0f, -1.2f, true, true, 1.5f, -1.5f) == 0 && aimrules::PullTeaches(1.0f, 1.2f, true, false, 1.5f, -1.5f) == 0;
        const bool narrower = aimrules::PullTeaches(-1.2f, -0.9f, true, true, 1.5f, -0.8f) == 0;
        int differ = 0;
        for (int k = 0; k < 2000000; ++k) {
            const float w = (k % 5) ? (static_cast<float>(rng() % 3001) - 1500.0f) * 1e-3f : AnyFloat(rng);
            const float r = (k % 3) ? w + (static_cast<float>(rng() % 2001) - 1000.0f) * 1e-3f : AnyFloat(rng);
            const float mx = (k % 7) ? 1.5f : (static_cast<float>(rng() % 1001)) * 1.5e-3f, mn = (k % 11) ? -1.5f : -(static_cast<float>(rng() % 1001)) * 1.5e-3f;
            differ += aimrules::PullTeaches(w, r, (rng() & 1) != 0, false, mx, mn) != OldPull(w, r, mx, mn);
        }
        Report("10", "PullTeaches: a limit learned only where the yaw was left alone", yawMoved && real && shallow && beyond && narrower && differ == 0,
               "the pull with the yaw moved: none with find, -11.6 without %d; a real clamp %d; under 52 degrees none %d; read beyond the write none %d; not narrower none "
               "%d; %d of 2000000 differ from 40be42d's",
               yawMoved, real, shallow, beyond, narrower, differ);
    }

    // ---- 11 ----
    {
        // The game's clamp at -45 degrees, real: tried, pulled back, it stands; a try every 2 s over 10 s.
        const ProbeRun real = RunProbe(-0.7854f, -1.05f, -0.7854f, false, 0.0f, true, 720);
        // A false limit (a stand-in film's -45): held 100 ms, dropped once; then nothing more to try.
        const ProbeRun none = RunProbe(-0.7854f, -1.05f, -10.0f, false, 0.0f, true, 720);
        // As filmed on 2026-11-13: the game writes the slot over from another one at -11.6 (the yaw moving too): it stands.
        const ProbeRun copied = RunProbe(-0.2025f, -0.5f, -10.0f, true, -0.2025f, true, 720);
        const ProbeRun copiedLower = RunProbe(-0.2025f, -0.5f, -10.0f, true, -0.5f, true, 720);
        const ProbeRun off = RunProbe(-0.7854f, -1.05f, -10.0f, false, 0.0f, false, 720);
        const ProbeRun nothing = RunProbe(-aimrules::kPitchDefault, -1.4f, -10.0f, false, 0.0f, true, 720);
        const ProbeRun within = RunProbe(-0.7854f, -0.5f, -10.0f, false, 0.0f, true, 720);
        const bool a = real.drops == 0 && real.tries >= 4 && real.tries <= 6 && real.framesPast <= real.tries * 3;
        const bool b = none.drops == 1 && none.dropSide == -1 && none.tries == 1;
        const bool c = copied.drops == 0 && copiedLower.drops == 0;
        const bool d = off.tries == 0 && nothing.tries == 0 && within.tries == 0;
        Report("11", "LimitProbe on a simulated game", a && b && c && d,
               "a real clamp: %d tries, %d frames past it, %d dropped; a false one: %d tries, dropped %d (side %d); written over from another slot: dropped %d, %d; without "
               "find %d tries, nothing learned %d, within the limit %d",
               real.tries, real.framesPast, real.drops, none.tries, none.drops, none.dropSide, copied.drops, copiedLower.drops, off.tries, nothing.tries, within.tries);
        bool rules = aimrules::ProbeWanted(-1.0f, 1.5f, -0.7854f, 2000, true) == -1 && aimrules::ProbeWanted(-1.0f, 1.5f, -0.7854f, 1999, true) == 0 &&
                     aimrules::ProbeWanted(1.2f, 0.9f, -1.5f, 5000, true) == 1 && aimrules::ProbeWanted(-1.0f, 1.5f, -0.7854f, 5000, false) == 0 &&
                     aimrules::ProbeWanted(kNaN, 0.9f, -0.7854f, 5000, true) == 0 && aimrules::ProbeWanted(-1.4f, 1.5f, -1.5f, 5000, true) == 0;
        rules = rules && !aimrules::ProbePulled(-1.0f, -1.0019f) && aimrules::ProbePulled(-1.0f, -1.0021f) && aimrules::ProbePulled(-1.0f, kNaN);
        Report("11b", "ProbeWanted and ProbePulled", rules, "%d", rules);
    }

    // ---- 12 ----
    {
        struct Kind {
            const char* name;
            float up, sights[3];
        };
        const Kind kinds[] = {
            {"RPK-74M", 0.0f, {0.0f, 0.086f, 1.12f}},  {"AN-94", 0.0f, {0.0f, 0.092f, 0.95f}},   {"AEK-971", 0.21f, {0.0f, 0.092f, 0.99f}},
            {"AK-74M", 0.03f, {0.0f, 0.0695f, 0.936f}}, {"G3A3", 0.48f, {0.0f, 0.1015f, 1.03f}},  {"KH2002", -0.47f, {0.0f, 0.088f, 0.711f}},
            {"M16A4", 0.0f, {0.0f, 0.097f, 1.046f}},    {"M4A1", 0.0f, {0.0f, 0.096f, 0.909f}},   {"M240", 0.22f, {0.0f, 0.083f, 1.197f}},
            {"AKS-74u", -0.42f, {0.0f, 0.0783f, 0.710f}}, {"UMP-45", 0.05f, {0.0f, 0.0965f, 0.648f}}, {"Mk11", 0.0f, {0.0f, 0.0922f, 1.004f}},
            {"M249", 0.78f, {0.0f, 0.083f, 0.935f}},     {"PKP", 0.14f, {0.0f, 0.1122f, 1.2139f}},
        };
        bool bare = true;
        for (const Kind& k : kinds) {
            float out[3] = {9.0f, 9.0f, 9.0f};
            aimrules::HeldShotLine(k.sights, k.up, nullptr, out);
            bare = bare && SameBits(out[0], k.sights[0]) && SameBits(out[1], k.sights[1]) && SameBits(out[2], k.sights[2]);
        }
        const float an94[3] = {0.0f, 0.092f, 0.95f}, pso1[3] = {0.0f, 0.127f, 0.263f};
        float line[3] = {};
        aimrules::HeldShotLine(an94, 0.0f, pso1, line);
        const bool on = SameBits(line[0], 0.0f) && SameBits(line[1], 0.127f) && SameBits(line[2], 0.95f);
        const float raised[3] = {0.0f, 0.092f, 0.99f}, glass[3] = {0.0f, 0.12f, 0.30f};
        float r[3] = {};
        aimrules::HeldShotLine(raised, 0.21f, glass, r);
        const bool up = std::fabs(r[1] - (0.12f - 0.69f * std::tan(0.21f * kDeg))) < 1e-6f && SameBits(r[2], 0.99f);
        int differ = 0;
        for (int k = 0; k < 2000000; ++k) {
            const Kind& kind = kinds[k % std::size(kinds)];
            const float g[3] = {(static_cast<float>(rng() % 2001) - 1000.0f) * 1e-5f, (static_cast<float>(rng() % 2001)) * 1e-4f,
                                (static_cast<float>(rng() % 2001) - 500.0f) * 1e-3f};
            float mine[3] = {}, old[3] = {};
            aimrules::HeldShotLine(kind.sights, kind.up, g, mine);
            OldSightLine(kind.sights, kind.up, g, old);
            differ += !(SameBits(mine[0], old[0]) && SameBits(mine[1], old[1]) && SameBits(mine[2], old[2]));
        }
        const float bad[3] = {0.0f, kNaN, 0.2f};
        float b[3] = {};
        aimrules::HeldShotLine(an94, 0.0f, bad, b);
        const bool nan = SameBits(b[1], an94[1]) && SameBits(b[2], an94[2]);
        Report("12", "HeldShotLine: a held gun's bullets' line", bare && on && up && differ == 0 && nan,
               "no glass the sights bit for bit %d; the AN-94 with the PSO-1 (%.3f %.3f %.3f) %d; raised 0.21 %d; %d of 2000000 differ from 40be42d's Sight line; a glass "
               "not finite %d",
               bare, line[0], line[1], line[2], on, up, differ, nan);
    }

    // ---- 13 ----
    {
        const float odd[] = {kNaN, kInf, -kInf, 1e30f, -1e30f, 0.0f, 0.5f};
        bool none = true;
        int cases = 0;
        for (float a : odd)
            for (float b : odd)
                for (float c : odd)
                    for (float d : odd)
                        for (bool any : {false, true}) {
                            ++cases;
                            // A pair's tests: no pass with any angle they use not finite (with any yaw the camera's yaw isn't used).
                            const bool used = std::isfinite(a) && std::isfinite(b) && std::isfinite(d) && (any || std::isfinite(c));
                            none = none && (used || (!aimrules::StrictPair(a, b, c, d, any) && !aimrules::NearPair(a, b, c, d, any)));
                            // The turn: always finite.
                            none = none && std::isfinite(aimrules::ProofTurn(a, b));
                            // The held line: finite for any glass.
                            const float sights[3] = {0.0f, 0.092f, 0.95f}, glass[3] = {a, b, c};
                            float out[3] = {};
                            aimrules::HeldShotLine(sights, 0.21f, glass, out);
                            none = none && std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]);
                            // Waiting by a pitch not finite: never for an older address or the route.
                            if (!std::isfinite(a))
                                none = none && !aimrules::KnownLikely(false, false, 0, std::fabs(a)) && !aimrules::RouteLikely(false, 0, std::fabs(a));
                            // A pull with what was written or read not a number: nothing learned.
                            if (std::isnan(a) || std::isnan(b))
                                none = none && aimrules::PullTeaches(a, b, any, true, 1.5f, -1.5f) == 0 && aimrules::PullTeaches(a, b, any, false, 1.5f, -1.5f) == 0;
                        }
        const bool goesOn = aimrules::PitchPassGoesOn(0, 0) && aimrules::PitchPassGoesOn(10000, 0) && aimrules::PitchPassGoesOn(599, 3) &&
                            !aimrules::PitchPassGoesOn(600, 1);
        // The time: a million of each rule.
        LARGE_INTEGER f, t0, t1;
        QueryPerformanceFrequency(&f);
        volatile float sink = 0.0f;
        double worst = 0.0;
        const char* worstName = "";
        const double refBefore = loadscale::Reference();  // (13's limit against the PC's speed of the moment, #52)
        auto time = [&](const char* name, auto&& body) {
            double best = 1e30;
            for (int run = 0; run < 3; ++run) {
                QueryPerformanceCounter(&t0);
                for (int k = 0; k < 1000000; ++k)
                    body(k);
                QueryPerformanceCounter(&t1);
                best = std::min(best, static_cast<double>(t1.QuadPart - t0.QuadPart) / f.QuadPart * 1e6 / 1e6);
            }
            if (best > worst)
                worst = best, worstName = name;
        };
        time("StrictPair", [&](int k) { sink = sink + aimrules::StrictPair(0.001f * k, -0.3f, 1.0f, -0.3f, k & 1); });
        time("NearPair", [&](int k) { sink = sink + aimrules::NearPair(0.001f * k, -0.3f, 1.0f, -0.3f, k & 1); });
        time("ProofTurn", [&](int k) { sink = sink + aimrules::ProofTurn(0.001f * k, 1.0f); });
        time("MouseStep", [&](int k) {
            aimrules::MouseAxis axis;
            axis.quiet = k & 7;
            sink = sink + static_cast<float>(aimrules::MouseStep(1e-5f * k, 230.0f, axis, true));
        });
        time("PullTeaches", [&](int k) { sink = sink + static_cast<float>(aimrules::PullTeaches(-1.0f, -1.0f + 1e-6f * k, k & 1, true, 1.5f, -1.5f)); });
        time("HeldShotLine", [&](int k) {
            const float s[3] = {0.0f, 0.092f, 0.95f}, g[3] = {0.0f, 0.127f + 1e-9f * k, 0.263f};
            float o[3];
            aimrules::HeldShotLine(s, 0.21f, g, o);
            sink = sink + o[1];
        });
        const double slower = loadscale::Slower(refBefore, loadscale::Reference());
        Report("13", "broken inputs, the pass's hold, the time", none && goesOn && worst < 1.0 * slower,
               "nothing not finite or passing out of NaN and infinities in %d cases %d; PitchPassGoesOn %d; the slowest rule %s %.4f us a call (< 1 x %.2f)", cases, none,
               goesOn, worstName, worst, slower);
    }

    // ---- 14 ----
    {
        // HoldOffZeros. The search's own tests on the game's view: "level" (Search: the yaw or the pitch within 0.02 of zero: nothing walked), and the box
        // where memory is full of pairs like the look (both within 0.07: 593 of 708 searches of 2026-11-18/19 too many to nudge).
        const auto level = [](float y, float p) { return std::fabs(p) <= 0.02f || aimrules::YawApart(y, 0.0f) <= 0.02f; };
        const auto box = [](float y, float p) { return aimrules::YawApart(y, 0.0f) < 0.07f && std::fabs(p) < 0.07f; };
        // a: the angles of the logged searches that were too many (yaw 0.02 to 0.06, pitch -0.03 to -0.07) and straight ahead (the shell fix's run: yaw
        // -0.0136 to 0.0094 at pitch -0.88; the M1014's at -0.03), as mouse aim's aim: held out of both.
        int logged = 0, cleared = 0;
        for (float y = -0.06f; y <= 0.061f; y += 0.005f)
            for (const float p : {-0.07f, -0.05f, -0.035f, -0.03f, 0.0f, 0.02f, 0.05f, -0.88f}) {
                float hy = y, hp = p;
                aimrules::HoldOffZeros(hy, hp);
                ++logged;
                cleared += !level(hy, hp) && !box(hy, hp);
            }
        // b: a million random aims near zero and far: never level or in the box after; untouched bit for bit where none of the three applies; the pitch's
        // band alone (the yaw clear of the box) as before: -kLevelOff, bit for bit the old rule.
        int inside = 0, touched = 0, oldDiffer = 0, randoms = 0;
        for (int k = 0; k < 1000000; ++k) {
            const float y = (k & 1) ? (static_cast<float>(rng() % 20001) - 10000.0f) * 2e-5f : (static_cast<float>(rng() % 20001) - 10000.0f) * 7e-4f;
            const float p = (k & 2) ? (static_cast<float>(rng() % 20001) - 10000.0f) * 2e-5f : (static_cast<float>(rng() % 20001) - 10000.0f) * 1.4e-4f;
            float hy = y, hp = p;
            aimrules::HoldOffZeros(hy, hp);
            ++randoms;
            inside += level(hy, hp) || box(hy, hp) || aimrules::YawApart(hy, 0.0f) < aimrules::kLevelOff - 1e-6f || std::fabs(hp) < aimrules::kLevelOff;
            const bool clear = std::fabs(p) >= aimrules::kLevelOff && aimrules::YawApart(y, 0.0f) >= aimrules::kLevelOff &&
                               !(aimrules::YawApart(y, 0.0f) < aimrules::kSmallBox && std::fabs(p) < aimrules::kSmallBox);
            touched += clear && !(SameBits(hy, y) && SameBits(hp, p));
            if (aimrules::YawApart(y, 0.0f) >= aimrules::kSmallBox) {
                float oldPitch = p;
                if (std::fabs(oldPitch) < 0.035f)  // (aim.cpp's MouseAim before this round)
                    oldPitch = -0.035f;
                oldDiffer += !(SameBits(hp, oldPitch) && SameBits(hy, y));
            }
        }
        // c: in the box, each pitch to its own side (under level at level), never more than kSmallBox off the gun; the yaw's band to the right; not
        // finite left alone.
        float y1 = 0.05f, p1 = 0.05f, y2 = 0.05f, p2 = -0.05f, y3 = 0.05f, p3 = 0.01f, y4 = -0.01f, p4 = -0.5f, y5 = kNaN, p5 = 0.01f, y6 = 0.01f, p6 = kInf;
        float y7 = 0.0f, p7 = 0.0f, y8 = 0.03f, p8 = -0.01f;
        aimrules::HoldOffZeros(y1, p1), aimrules::HoldOffZeros(y2, p2), aimrules::HoldOffZeros(y3, p3), aimrules::HoldOffZeros(y4, p4);
        aimrules::HoldOffZeros(y5, p5), aimrules::HoldOffZeros(y6, p6), aimrules::HoldOffZeros(y7, p7), aimrules::HoldOffZeros(y8, p8);
        const bool sides = SameBits(p1, aimrules::kSmallBox) && SameBits(p2, -aimrules::kSmallBox) && SameBits(p3, aimrules::kSmallBox) &&
                           SameBits(y4, aimrules::kLevelOff) && SameBits(p4, -0.5f) && std::isnan(y5) && SameBits(p5, 0.01f) && SameBits(y6, 0.01f) && std::isinf(p6) &&
                           SameBits(y7, aimrules::kLevelOff) && SameBits(p7, -aimrules::kSmallBox) && SameBits(y8, aimrules::kLevelOff) && SameBits(p8, -aimrules::kSmallBox);
        // (The most any aim is held off its gun's line: the yaw's 4 degrees, the pitch's kSmallBox.)
        double heldMost[2] = {0.0, 0.0};
        for (int k = 0; k < 200000; ++k) {
            const float y = (static_cast<float>(rng() % 20001) - 10000.0f) * 3e-5f, p = (static_cast<float>(rng() % 20001) - 10000.0f) * 3e-5f;
            float hy = y, hp = p;
            aimrules::HoldOffZeros(hy, hp);
            heldMost[0] = std::max(heldMost[0], static_cast<double>(aimrules::YawApart(hy, y)));
            heldMost[1] = std::max(heldMost[1], std::fabs(static_cast<double>(hp - p)));
        }
        const bool bounded = heldMost[0] <= 2.0 * aimrules::kLevelOff + 1e-6 && heldMost[1] <= aimrules::kSmallBox + 1e-6;
        // d: mouse aim's loop on both axes (MouseStep with its last step; the game taking each count 1 or 2 frames late, a count 0.246 degrees) from a
        // load's level view straight ahead, the gun at each of the logged aims: after 150 frames the game's view out of "level" and out of the box.
        int loops = 0, loopsClear = 0;
        double worstYaw = 1.0, worstPitch = 1.0;
        for (float aimYaw = -0.06f; aimYaw <= 0.061f; aimYaw += 0.01f)
            for (const float aimPitch : {-0.07f, -0.035f, 0.0f, 0.03f}) {
                aimrules::MouseAxis axes[2];
                std::deque<std::pair<int, long>> due[2];
                double camera[2] = {0.0, 0.0};
                std::mt19937 lag(static_cast<unsigned>(loops + 7));
                for (int f = 0; f < 150; ++f) {
                    for (int a = 0; a < 2; ++a)
                        while (!due[a].empty() && due[a].front().first <= f) {
                            camera[a] += due[a].front().second * 0.246 * kDeg;
                            due[a].pop_front();
                        }
                    float steerYaw = aimYaw, steerPitch = aimPitch;
                    aimrules::HoldOffZeros(steerYaw, steerPitch);
                    const float gaps[2] = {static_cast<float>(std::remainder(steerYaw - camera[0], 2.0 * kPi)), static_cast<float>(steerPitch - camera[1])};
                    for (int a = 0; a < 2; ++a)
                        if (const long n = aimrules::MouseStep(gaps[a], 230.0f, axes[a], true)) {
                            due[a].push_back({f + 1 + static_cast<int>(lag() % 2), n});
                            std::sort(due[a].begin(), due[a].end(), [](const auto& x, const auto& z) { return x.first < z.first; });
                        }
                }
                ++loops;
                const float cy = static_cast<float>(camera[0]), cp = static_cast<float>(camera[1]);
                loopsClear += !level(cy, cp) && !box(cy, cp);
                worstYaw = std::min(worstYaw, static_cast<double>(aimrules::YawApart(cy, 0.0f)));
                worstPitch = std::min(worstPitch, std::fabs(static_cast<double>(cp)));
            }
        Report("14", "HoldOffZeros: mouse aim's view out of level, straight ahead and the box", cleared == logged && inside == 0 && touched == 0 && oldDiffer == 0 && sides &&
                                                                                                  bounded && loopsClear == loops,
               "the logged aims too many or straight ahead held out of both %d of %d; %d random aims: inside after %d, touched where nothing applies %d, the pitch's band "
               "alone not the old rule %d; each pitch to its side, the yaw to the right, not finite left alone %d; held off the gun at most %.1f degrees in yaw, %.1f in "
               "pitch %d; mouse aim's loop from a load's level view: out of level and the box %d of %d (the view's least yaw %.3f, least pitch %.3f)",
               cleared, logged, randoms, inside, touched, oldDiffer, sides, heldMost[0] / kDeg, heldMost[1] / kDeg, bounded, loopsClear, loops, worstYaw, worstPitch);
    }

    // ---- 15 ----
    {
        // The gun kept with what proved itself (Proven's weapon, KnownLikely's otherWeapon, Order). The user's play of 2026-11-19: the Mk11's look proved at
        // 01:09:12 (gun 0xE1110000), the switch to the AT4 picked up into slot 0 (gun 0xE2220000 here) at 01:10:40, "stopped matching" at 01:10:42: before
        // this round the Mk11's address held the whole search 15 s (its nudge kept, never followed: no strike for a known address); now it's tried, not
        // waited for. (How the gun a proof counts for is taken: 17.)
        constexpr uintptr_t kMk11 = 0xE1110000, kM4 = 0xE2220000, kAT4 = 0xE3330000;
        aimrules::Proven p;
        p.Remember(0x1000, 0xE6F81F4C, 7, kMk11);
        int strikes = 0;
        bool oldWaits = true, nowWaits = false;
        for (int t = 0; t < 37; ++t) {  // (15 s of tries every 400 ms, each kept and not followed)
            strikes = aimrules::StrikesAfter(strikes, aimrules::Answer::kKept, false);
            oldWaits = oldWaits && aimrules::KnownLikely(true, false, strikes, 0.0f);
            nowWaits = nowWaits || aimrules::KnownLikely(true, false, strikes, 0.0f, aimrules::Proven::OtherWeapon(p.entry[0].weapon, kAT4));
        }
        // The same gun as before, a gun not read (0, now or at the proof): waits as before.
        const bool same = aimrules::KnownLikely(true, false, 0, 1e9f, aimrules::Proven::OtherWeapon(kMk11, kMk11)) &&
                          aimrules::KnownLikely(true, false, 0, 1e9f, aimrules::Proven::OtherWeapon(0, kM4)) &&
                          aimrules::KnownLikely(true, false, 0, 1e9f, aimrules::Proven::OtherWeapon(kMk11, 0)) &&
                          !aimrules::KnownLikely(false, false, 0, 0.06f, aimrules::Proven::OtherWeapon(kMk11, kMk11));
        // Order: the M4A1's look (proved at 01:01:11) first with the M4A1 in hand, though older; the Mk11's first with the Mk11; none read: as they stand.
        p.Remember(0x1000, 0xE77BCD0C, 7, kM4);
        p.Remember(0x1000, 0xE771FE8C, 7, kMk11);
        int order[aimrules::kProvenMost] = {};
        const int n4 = p.Order(kM4, order);
        const bool m4First = n4 == 3 && p.entry[order[0]].address == 0xE77BCD0C && p.entry[order[1]].address == 0xE771FE8C && p.entry[order[2]].address == 0xE6F81F4C;
        const int n11 = p.Order(kMk11, order);
        const bool mk11First = n11 == 3 && p.entry[order[0]].address == 0xE771FE8C && p.entry[order[1]].address == 0xE6F81F4C && p.entry[order[2]].address == 0xE77BCD0C;
        const int nNone = p.Order(0, order);
        const bool asTheyStand = nNone == 3 && order[0] == 0 && order[1] == 1 && order[2] == 2;
        // Remember keeps the gun; the same address proved again with another gun takes the new one; a new soldier forgets; Order on none gives none.
        p.Remember(0x1000, 0xE6F81F4C, 8, kM4);
        const bool again = p.entry[0].address == 0xE6F81F4C && p.entry[0].weapon == kM4 && p.entry[0].swap == 8 && p.Count() == 3;
        p.For(0x2000);
        const bool fresh = p.Count() == 0 && p.Order(kM4, order) == 0;
        Report("15", "the gun kept with what proved itself: no wait for another gun's", oldWaits && !nowWaits && same && m4First && mk11First && asTheyStand && again && fresh,
               "after the switch to the AT4: 15 s of the Mk11's tries held the search as it was %d, now %d; the same gun or none read as before %d; with the M4A1 its "
               "own first %d, with the Mk11 its own %d, none read as they stand %d; proved again with another gun %d; a new soldier forgets %d",
               oldWaits, nowWaits, same, m4First, mk11First, asTheyStand, again, fresh);
    }

    // ---- 16 ----
    {
        // SearchAgainMs: 2 s within 20 s of the look's loss, 3 s after (as before). The train's checkpoint of 2026-11-18 (06:51:06.9 the new soldier, the
        // opening cutscene to 06:51:20.2, the first search failing at 06:51:20.9 with the view still swinging to the gun, the second finding it): found a
        // second sooner.
        const bool rule = aimrules::SearchAgainMs(0) == 2000 && aimrules::SearchAgainMs(19999) == 2000 && aimrules::SearchAgainMs(20000) == 3000 &&
                          aimrules::SearchAgainMs(600000) == 3000 && aimrules::kSearchLater == 3000;
        // (The searches' starts after the cutscene's end: the first at once, the next the rule's after it, the second finding; each 0.7 s long.)
        const double lostAt = 0.0, firstStart = 13.3;  // (s: the cutscene's end 13.3 s after the new soldier)
        const double oldFind = firstStart + 3.0 + 0.7, nowFind = firstStart + aimrules::SearchAgainMs(static_cast<uint64_t>((firstStart - lostAt) * 1000)) / 1000.0 + 0.7;
        Report("16", "SearchAgainMs: sooner for 20 s after a loss", rule && nowFind + 0.9 < oldFind, "the rule %d; the train's checkpoint: the look found %.1f s after the "
               "cutscene's end, as it was %.1f",
               rule, nowFind - firstStart, oldFind - firstStart);
    }

    // ---- 17 ----
    {
        // ProvedWith: the gun a proof counts for. The render thread reads the gun in hand at each frame (72 a second: aim.cpp's Targets); the search read it
        // as it began (as it was), each proof as it begins and as it ends (now). The user's play of 2026-11-19 (bf3vr_1119_acog.log): the search began at
        // 01:09:11.866 (it took 813 ms, mouse aim held 548 of them for its one candidate) with the M4A1 in hand, the game's switch to the Mk11 at
        // 01:09:12.123 (257 ms in: "the game's own current weapon: slot 1"), the proof from about 330 to 750 ms in (its waits 120, 50, 100 and 150 ms),
        // E6F81F4C proved at 01:09:12.679 (a copy written over while the M4A1 was in hand, the slot the game read with the Mk11).
        constexpr uintptr_t kM4 = 0xE2220000, kMk11 = 0xE1110000;
        const auto read = [](double ms, double switchAt, uintptr_t before, uintptr_t after) {
            const double frame = std::floor(ms * 72.0 / 1000.0) * 1000.0 / 72.0;  // (the render thread's last read at ms)
            return frame >= switchAt ? after : before;
        };
        constexpr double kProofFrom = 330.0, kProofTo = 750.0;
        struct Case {
            double switchAt;
            uintptr_t before, after;
        };
        // a: the user's (the switch 257 ms in: after the search began, before the proof); b: one inside the proof (500 ms in); c: no switch; d: no gun
        // read at all; e: the gun read only from inside the proof on.
        const Case cases[5] = {{257.0, kM4, kMk11}, {500.0, kM4, kMk11}, {1e9, kM4, kM4}, {1e9, 0, 0}, {500.0, 0, kM4}};
        uintptr_t was[5] = {}, now[5] = {};
        for (int c = 0; c < 5; ++c) {
            was[c] = read(0.0, cases[c].switchAt, cases[c].before, cases[c].after);
            now[c] = aimrules::ProvedWith(read(kProofFrom, cases[c].switchAt, cases[c].before, cases[c].after),
                                          read(kProofTo, cases[c].switchAt, cases[c].before, cases[c].after));
        }
        const bool tags = was[0] == kM4 && now[0] == kMk11 && was[1] == kM4 && now[1] == aimrules::kWeaponUnsure && now[2] == kM4 && now[3] == 0 &&
                          now[4] == aimrules::kWeaponUnsure && aimrules::kWeaponUnsure < 0x10000;
        // Then the switch back to the M4A1 and the look lost: the Mk11's address tried each 400 ms for 15 s, each try kept and not followed (a known
        // address's nudge kept gives no strike). As it was (kept as the M4A1's): the whole search held all 15 s; now (the Mk11's): not held at all.
        const auto heldFor = [](uintptr_t tag, uintptr_t inHand) {
            int strikes = 0, waits = 0;
            for (int t = 0; t < 37; ++t) {
                strikes = aimrules::StrikesAfter(strikes, aimrules::Answer::kKept, false);
                waits += aimrules::KnownLikely(true, false, strikes, 0.0f, aimrules::Proven::OtherWeapon(tag, inHand));
            }
            return waits * 0.4;
        };
        const double oldHeld = heldFor(was[0], kM4), nowHeld = heldFor(now[0], kM4);
        // A proof across a switch: never waited for with a gun read (either gun), waited for as before with none read; tried after the gun's own.
        const bool unsure = heldFor(aimrules::kWeaponUnsure, kM4) == 0.0 && heldFor(aimrules::kWeaponUnsure, kMk11) == 0.0 && heldFor(aimrules::kWeaponUnsure, 0) > 14.0;
        aimrules::Proven p;
        p.Remember(0x1000, 0xE77BCD0C, 7, kM4);
        p.Remember(0x1000, 0xE6F81F4C, 7, aimrules::kWeaponUnsure);
        int order[aimrules::kProvenMost] = {};
        const bool after = p.Order(kM4, order) == 2 && p.entry[order[0]].address == 0xE77BCD0C && p.entry[order[1]].address == 0xE6F81F4C &&
                           p.Order(0, order) == 2 && order[0] == 0;
        Report("17", "ProvedWith: the gun as the proof began and ended", tags && oldHeld > 14.0 && nowHeld == 0.0 && unsure && after,
               "the user's switch 257 ms into the search: kept as %s as it was, as %s now; a switch inside the proof: no gun's %d; no switch %d; none read 0 %d; "
               "read only from inside the proof on: no gun's %d; the switch back to the M4A1: the search held %.1f s as it was, %.1f s now; no gun's: never "
               "waited for with a gun read, as before with none %d; tried after the gun's own %d",
               was[0] == kM4 ? "the M4A1's" : "?", now[0] == kMk11 ? "the Mk11's" : "?", now[1] == aimrules::kWeaponUnsure, now[2] == kM4, now[3] == 0,
               now[4] == aimrules::kWeaponUnsure, oldHeld, nowHeld, unsure, after);
    }

    // ---- 18 ----
    {
        // Mouse aim's hold and the rounds fired meanwhile (the review of d32a39b, its finding 4: the rounds go along the game's view, so the hold sent each
        // one fired in the box 7 degrees off the gun, and a hand's tremor at level flipped the box's side), a search asking for the hold all through. a:
        // the rules (Firing, HoldOffNow, HoldApplies) at their edges. b: the owner's bridge M249 of 2026-11-19 (01:20:28-37, a 9 s burst with the look
        // unknown): the gun about level, 3 degrees right of straight ahead, a hand's tremor of 0.3 degrees at 4 Hz, a squeeze of 165 ms: every round within
        // a degree of the gun now, 6 off as it was; the hold back kHoldAfterFire after the trigger's let go. c: a snap of the trigger (0 to full in a
        // frame): the second round on and after within a degree. d: a marksman's presses (each squeeze 210 ms, 0.4 s let go between): each round within a
        // degree and a half. e: the tremor at level with no trigger: the box's side flipped as it was, never now, nor the game's view across level. f: a
        // gun brought slowly across level and back: one flip each way, kSideBack past level. g: held off the gun's pitch kSmallBox + kSideBack at most;
        // with its side unchosen the first choice as before, bit for bit.
        const uint64_t after = aimrules::kHoldAfterFire;
        const bool rules = !aimrules::Firing(false, 0.25f, false) && aimrules::Firing(false, 0.2501f, false) && aimrules::Firing(true, 0.0f, false) &&
                           aimrules::Firing(false, 0.0f, true) && !aimrules::Firing(false, kNaN, false) && !aimrules::HoldOffNow(true, 0, 0, 5000) &&
                           aimrules::HoldOffNow(false, 0, 0, 5000) && !aimrules::HoldOffNow(false, 1000, 0, 1000 + after - 1) &&
                           aimrules::HoldOffNow(false, 1000, 0, 1000 + after) && !aimrules::HoldOffNow(false, 0, 1000, 1000 + after - 1) &&
                           !aimrules::HoldOffNow(false, 0, 1300, 1299) && !aimrules::HoldOffNow(false, 1000, 1200, 1200 + after - 1) &&
                           aimrules::HoldOffNow(false, 1200, 1000, 1200 + after) && aimrules::HoldApplies(true, false, 0, 0, 5000) &&
                           !aimrules::HoldApplies(false, false, 0, 0, 5000) && !aimrules::HoldApplies(true, true, 0, 0, 5000) &&
                           !aimrules::HoldApplies(true, false, 1000, 0, 1000 + after - 1) && aimrules::kHoldAfterFire == 2000;
        // (The gun 3 degrees right of straight ahead with a hand's tremor of 0.3 degrees at 4 Hz: 0.7 degrees under level for the rounds, so as it was
        // each went the box's whole 6 degrees off; about level for the side.)
        const auto underLevel = [](int f, float& y, float& p) {
            y = 0.05f + 0.003f * std::sin(2.0f * kPi * 3.1f * f / 72.0f);
            p = -0.012f + 0.005f * std::sin(2.0f * kPi * 4.0f * f / 72.0f);
        };
        const auto tremor = [](int f, float& y, float& p) {
            y = 0.05f + 0.003f * std::sin(2.0f * kPi * 3.1f * f / 72.0f);
            p = 0.005f * std::sin(2.0f * kPi * 4.0f * f / 72.0f);
        };
        // b: the squeeze 0 to full over frames 150-161 (0.25 at 153, the click at 157), held to frame 800, let go (the run goes on 2.8 s after).
        const auto squeeze = [](int f) { return f < 150 ? 0.0f : f < 161 ? (f - 150) / 11.0f : f <= 800 ? 1.0f : 0.0f; };
        const HoldRun bNow = RunHold(underLevel, squeeze, 1000, HoldRule::kNow, 18), bOld = RunHold(underLevel, squeeze, 1000, HoldRule::kAsItWas, 18);
        const bool burst = bNow.rounds.size() > 80 && bNow.rounds.size() == bOld.rounds.size() && Most(bNow.rounds) < 1.0 && Least(bOld.rounds) > 5.0 &&
                           std::fabs(bNow.cameraPitchEnd) > 0.1;
        // c: a snap.
        const auto snap = [](int f) { return f >= 150 && f <= 400 ? 1.0f : 0.0f; };
        const HoldRun cNow = RunHold(underLevel, snap, 500, HoldRule::kNow, 19);
        const bool snapped = cNow.rounds.size() > 20 && Most(cNow.rounds, 1) < 1.0;
        // d: six presses, each a squeeze of 15 frames (0.25 to the click in 5), held 6 more, let go 30.
        const auto presses = [](int f) {
            if (f < 150 || f >= 150 + 6 * 51)
                return 0.0f;
            const int k = (f - 150) % 51;
            return k < 15 ? k / 15.0f : k < 21 ? 1.0f : 0.0f;
        };
        const HoldRun dNow = RunHold(underLevel, presses, 600, HoldRule::kNow, 20), dOld = RunHold(underLevel, presses, 600, HoldRule::kAsItWas, 20);
        const bool marksman = dNow.rounds.size() >= 6 && dNow.rounds.size() == dOld.rounds.size() && Most(dNow.rounds) < 1.5 && Least(dOld.rounds) > 5.0;
        // e: the tremor alone.
        const auto none = [](int) { return 0.0f; };
        const HoldRun eNow = RunHold(tremor, none, 600, HoldRule::kNow, 21), eOld = RunHold(tremor, none, 600, HoldRule::kAsItWas, 21);
        const bool steady = eOld.flipAt.size() >= 30 && eOld.crossings >= 10 && eNow.flipAt.empty() && eNow.crossings == 0;
        // f: from 3.4 degrees under level to 3.4 over in 300 frames, and back.
        const auto sweep = [](int f, float& y, float& p) {
            y = 0.05f;
            p = f < 300 ? -0.06f + 0.12f * f / 300.0f : 0.06f - 0.12f * (f - 300) / 300.0f;
        };
        const HoldRun fNow = RunHold(sweep, none, 600, HoldRule::kNow, 22), fOld = RunHold(sweep, none, 600, HoldRule::kAsItWas, 22);
        const float step = 0.12f / 300.0f;
        const bool once = fNow.flipAt.size() == 2 && fNow.flipAt[0] > aimrules::kSideBack && fNow.flipAt[0] <= aimrules::kSideBack + step + 1e-6f &&
                          fNow.flipAt[1] < -aimrules::kSideBack && fNow.flipAt[1] >= -aimrules::kSideBack - step - 1e-6f && fOld.flipAt.size() == 2 &&
                          std::fabs(fOld.flipAt[0]) <= step + 1e-6f && std::fabs(fOld.flipAt[1]) <= step + 1e-6f;
        // g: random aims, sides and histories.
        double heldMost = 0.0;
        int firstDiffer = 0, sideWrong = 0;
        for (int k = 0; k < 200000; ++k) {
            const float y = (static_cast<float>(rng() % 20001) - 10000.0f) * 2e-5f, p = (static_cast<float>(rng() % 20001) - 10000.0f) * 2e-5f;
            int side = static_cast<int>(rng() % 3) - 1;
            const int was = side;
            float hy = y, hp = p;
            aimrules::HoldOffZeros(hy, hp, &side);
            heldMost = std::max(heldMost, std::fabs(static_cast<double>(hp - p)));
            const bool inBox = aimrules::YawApart(hy, 0.0f) < aimrules::kSmallBox && std::fabs(p) < aimrules::kSmallBox;
            sideWrong += inBox ? !(side == (hp > 0.0f ? 1 : -1)) : side != was;
            if (was == 0) {
                float oy = y, op = p;
                aimrules::HoldOffZeros(oy, op);
                firstDiffer += !(SameBits(oy, hy) && SameBits(op, hp));
            }
        }
        const bool bounded = heldMost <= aimrules::kSmallBox + aimrules::kSideBack + 1e-6 && firstDiffer == 0 && sideWrong == 0;
        Report("18", "mouse aim's hold: let go while firing, the box's side kept", rules && burst && snapped && marksman && steady && once && bounded,
               "the rules at their edges %d; the bridge M249's 9 s burst: %zu rounds, now within %.2f degrees of the gun, as it was %.1f to %.1f off, the hold "
               "back after (the view's pitch %.3f) %d; a snap: the first round %.1f degrees off, from the second within %.2f %d; six presses: within %.2f now, "
               "%.1f to %.1f as it was %d; the tremor at level: the side flipped %zu times and the view across level %d as it was, now %zu and %d %d; across "
               "level and back: flipped at %.4f and %.4f (as it was %.4f and %.4f) %d; held off at most %.4f (kSmallBox + kSideBack %.2f), the first choice "
               "as before %d, the side as chosen %d",
               rules, bNow.rounds.size(), Most(bNow.rounds), Least(bOld.rounds), Most(bOld.rounds), bNow.cameraPitchEnd, burst,
               cNow.rounds.empty() ? 0.0 : cNow.rounds[0], Most(cNow.rounds, 1), snapped, Most(dNow.rounds), Least(dOld.rounds), Most(dOld.rounds), marksman,
               eOld.flipAt.size(), eOld.crossings, eNow.flipAt.size(), eNow.crossings, steady, fNow.flipAt.size() > 0 ? fNow.flipAt[0] : 0.0f,
               fNow.flipAt.size() > 1 ? fNow.flipAt[1] : 0.0f, fOld.flipAt.size() > 0 ? fOld.flipAt[0] : 0.0f, fOld.flipAt.size() > 1 ? fOld.flipAt[1] : 0.0f,
               once, heldMost, aimrules::kSmallBox + aimrules::kSideBack, firstDiffer == 0, sideWrong == 0);
    }

    // The aims of 19-22: the bridge M249's (in the box, as 18's), the level band away from straight ahead, the gun at rest level away from it.
    const auto inBox = [](int f, float& y, float& p) {
        y = 0.05f + 0.003f * std::sin(2.0f * kPi * 3.1f * f / 72.0f);
        p = -0.012f + 0.005f * std::sin(2.0f * kPi * 4.0f * f / 72.0f);
    };
    const auto inBand = [](int f, float& y, float& p) {
        y = 1.0f + 0.003f * std::sin(2.0f * kPi * 3.1f * f / 72.0f);
        p = 0.01f + 0.005f * std::sin(2.0f * kPi * 4.0f * f / 72.0f);
    };
    const auto noPull = [](int) { return 0.0f; };
    // One press from rest beginning at frame `from`: 0 to full in n frames, held 10 more, let go.
    const auto pressAt = [](int from, int n) {
        return [from, n](int f) { return f < from ? 0.0f : f < from + n ? static_cast<float>(f - from + 1) / n : f < from + n + 10 ? 1.0f : 0.0f; };
    };

    // ---- 19 ----
    {
        // Mouse aim's hold only while a search asks for it (the review of the aim lane's branch, its F1: a press from rest began with the view held off,
        // and a quick one reached its click before the view was back on the gun's line). Searches every 2 s from 0.3 s (each waits for the view off the
        // zeros, walks 380 ms and holds its pass 700 ms: over by 1.5 s). a: one press from rest between two searches (from 1.8 s), the pull 0 to full
        // in 1 to 15 frames, at 8 frames in a row (every phase of the game's ticks) with 8 lags each: the first round within a degree of the gun now, in
        // the box and the level band; as it was (the hold between searches) the quick pulls' first rounds over 3 degrees in most phases. b: presses from
        // rest at every 50 ms of a search's cycle: the share over 3 degrees now and as it was (what's left: a quick press begun inside a search's hold).
        // c: no search: the hold never moves the steering. d: each search from rest (the gun in the box, then in the band, 10 s) walks with the view
        // out of the zeros and the crowd, after a wait of kHoldSettlesMost at most; without the wait not one would walk (the view on a zero).
        const int pulls[] = {1, 2, 3, 4, 6, 8, 11, 15};
        double mostNow[2] = {}, quickOld[2] = {};
        int quickOldOver3[2] = {}, quickPhases = 0;
        for (int aim = 0; aim < 2; ++aim)
            for (int n : pulls)
                for (int start = 130; start < 138; ++start)
                    for (unsigned seed = 0; seed < 8; ++seed) {
                        const Searches plan;
                        const SearchRun r = aim ? RunSearches(inBand, pressAt(start, n), 200, plan, SearchRule::kNow, 900 + seed, true)
                                                : RunSearches(inBox, pressAt(start, n), 200, plan, SearchRule::kNow, 900 + seed, true);
                        const SearchRun o = aim ? RunSearches(inBand, pressAt(start, n), 200, plan, SearchRule::kAsItWas, 900 + seed, true)
                                                : RunSearches(inBox, pressAt(start, n), 200, plan, SearchRule::kAsItWas, 900 + seed, true);
                        mostNow[aim] = std::max(mostNow[aim], r.firsts.empty() ? 99.0 : r.firsts[0]);
                        if (n <= 4) {
                            quickOld[aim] = std::max(quickOld[aim], o.firsts.empty() ? 0.0 : o.firsts[0]);
                            quickOldOver3[aim] += !o.firsts.empty() && o.firsts[0] > 3.0;
                            quickPhases += aim == 0;
                        }
                    }
        const bool between = mostNow[0] < 1.0 && mostNow[1] < 1.0 && quickOldOver3[0] * 2 > quickPhases && quickOld[0] > 5.0 && quickOld[1] > 2.0;
        // b: across the cycle (the box), pulls of 2, 4 and 8 frames, 4 lags.
        int cycleNow = 0, cycleOld = 0, cycleCount = 0;
        for (int at = 0; at < 40; ++at)
            for (int n : {2, 4, 8})
                for (unsigned seed = 0; seed < 4; ++seed) {
                    const int from = 150 + at * 36 / 10;  // (every 50 ms from 2.08 s: one whole cycle, its search at 2.3 s)
                    const SearchRun r = RunSearches(inBox, pressAt(from, n), from + 60, Searches{}, SearchRule::kNow, 950 + seed, true);
                    const SearchRun o = RunSearches(inBox, pressAt(from, n), from + 60, Searches{}, SearchRule::kAsItWas, 950 + seed, true);
                    cycleNow += !r.firsts.empty() && r.firsts[0] > 3.0;
                    cycleOld += !o.firsts.empty() && o.firsts[0] > 3.0;
                    ++cycleCount;
                }
        const bool cycle = cycleNow * 2 < cycleOld;
        // c: no search.
        Searches none;
        none.on = false;
        const SearchRun cNone = RunSearches(inBox, noPull, 720, none, SearchRule::kNow, 31);
        const bool never = cNone.heldFrames == 0;
        // d: the searches from rest, 10 s each.
        const SearchRun dBox = RunSearches(inBox, noPull, 720, Searches{}, SearchRule::kNow, 32), dBand = RunSearches(inBand, noPull, 720, Searches{}, SearchRule::kNow, 33);
        const bool walk = dBox.walked >= 4 && dBox.usable == dBox.walked && dBox.level == 0 && dBand.walked >= 4 && dBand.usable == dBand.walked &&
                          dBand.level == 0 && dBox.mostWaitMs <= static_cast<int>(aimrules::kHoldSettlesMost) &&
                          dBand.mostWaitMs <= static_cast<int>(aimrules::kHoldSettlesMost) && dBox.waits == dBox.walked;
        Report("19", "mouse aim's hold only while a search asks for it: a press from rest leaves on the gun's line", between && cycle && never && walk,
               "a press from rest between searches (pulls of 1 to 15 frames, every phase, 8 lags): the first round now within %.2f degrees in the box, %.2f in "
               "the band; as it was the quick pulls' up to %.1f and %.1f, over 3 degrees in %d of %d phases in the box %d; presses from rest through a search's "
               "cycle: %d of %d first rounds over 3 degrees now (those begun inside a search's hold), %d as it was %d; no search: the hold moved the steering "
               "%d frames %d; searches from rest: %d and %d walked, all with the view out of the zeros and the crowd (%d, %d), none level (%d, %d), after a "
               "wait of %d and %d ms at most (kHoldSettlesMost %llu) %d",
               mostNow[0], mostNow[1], quickOld[0], quickOld[1], quickOldOver3[0], quickPhases, between, cycleNow, cycleCount, cycleOld, cycle, cNone.heldFrames,
               never, dBox.walked, dBand.walked, dBox.usable, dBand.usable, dBox.level, dBand.level, dBox.mostWaitMs, dBand.mostWaitMs,
               static_cast<unsigned long long>(aimrules::kHoldSettlesMost), walk);
    }

    // ---- 20 ----
    {
        // A search's pass lets mouse aim go once firing begins (its F2: firing begun while a pass held mouse aim left along the view the hold had moved
        // off the gun, the pass going on until each candidate left answered busy after its 120 ms still check). a: ProofGoesOn at its edges. b: the
        // review's case: the hold asked for all through, a pass holding mouse aim from frame 140, a burst from frame 150 (a squeeze of 165 ms, held 6 s):
        // now the pass over within a frame of firing counted, every round from the second within a degree of the gun, the first within 2 (the view held
        // off has 4 frames to come back between 0.25 and the click); as it was the pass ended 120, 360, 600 or 1000 ms after the squeeze's start, and its
        // rounds over a degree off the gun grew with it.
        const bool rules = aimrules::ProofGoesOn(0, 0, 5000) && !aimrules::ProofGoesOn(1000, 0, 1000 + aimrules::kProofAfterFire - 1) &&
                           aimrules::ProofGoesOn(1000, 0, 1000 + aimrules::kProofAfterFire) && !aimrules::ProofGoesOn(0, 1000, 1000 + aimrules::kProofAfterFire - 1) &&
                           !aimrules::ProofGoesOn(1300, 0, 1299) && aimrules::kProofAfterFire == 300;
        const auto burst = [](int f) { return f < 150 ? 0.0f : f < 161 ? (f - 150) / 11.0f : f <= 580 ? 1.0f : 0.0f; };
        const int passStartMs = 1944, squeezeMs = 2083;  // (frames 140 and 150)
        int overNow = 0, overOld[4] = {}, roundsNow = 0;
        double firstNow = 0.0, laterNow = 0.0, mostOld[4] = {};
        int lateEnd = 0;
        const int afterMs[4] = {120, 360, 600, 1000};
        for (unsigned seed = 0; seed < 8; ++seed) {
            Searches plan;
            plan.passAt = 140;
            plan.passMs = squeezeMs - passStartMs + 1000;
            const SearchRun r = RunSearches(inBox, burst, 700, plan, SearchRule::kNow, 960 + seed);
            overNow += Over(r.rounds, 1.0), roundsNow += static_cast<int>(r.rounds.size());
            firstNow = std::max(firstNow, r.rounds.empty() ? 99.0 : r.rounds[0]);
            laterNow = std::max(laterNow, Most(r.rounds, 1));
            lateEnd += r.passEndFrame < 0 || r.firingFrame < 0 || r.passEndFrame - r.firingFrame > 1;
            for (int k = 0; k < 4; ++k) {
                plan.passMs = squeezeMs - passStartMs + afterMs[k];
                const SearchRun o = RunSearches(inBox, burst, 700, plan, SearchRule::kAsItWas, 960 + seed);
                overOld[k] += Over(o.rounds, 1.0);
                mostOld[k] = std::max(mostOld[k], Most(o.rounds));
            }
        }
        const bool pass = rules && lateEnd == 0 && firstNow < 2.0 && laterNow < 1.0 && overOld[0] < overOld[3] && overOld[3] >= 8 * 8 && mostOld[3] > 5.0;
        Report("20", "a search's pass lets mouse aim go once firing begins", pass,
               "ProofGoesOn at its edges %d; a pass holding mouse aim as a burst begins (8 lags, %d rounds): the pass over within a frame of firing counted "
               "in every run %d, the first round within %.2f degrees of the gun, from the second within %.2f, %d over a degree; as it was, the pass over "
               "120/360/600/1000 ms after the squeeze: %d/%d/%d/%d rounds over a degree, up to %.1f/%.1f/%.1f/%.1f",
               rules, roundsNow, lateEnd == 0, firstNow, laterNow, overNow, overOld[0], overOld[1], overOld[2], overOld[3], mostOld[0], mostOld[1], mostOld[2],
               mostOld[3]);
    }

    // ---- 21 ----
    {
        // The trigger's pull counted only on its way to the click (its F3: a pull resting past kAboutToFire counted as firing for as long as it rested,
        // so the hold never came and with the gun about level every search found the view on a zero). a: PullWay frame by frame at 72 Hz: a press from
        // rest counts from kPullRise up, so firing from 0.25 as before; a pull resting at 0.3 stops counting kPullWay after it last rose; a press from
        // that rest counts again within kPullRise; a pull going down never; a pull not finite: none. b: a finger resting at 0.3 from frame 72 (no
        // click), the gun level away from straight ahead, 11 s of searches: now the hold comes back kPullWay + kHoldAfterFire after the rest began and the
        // searches walk; as it was (the pull counted as it came) every search found the view level.
        aimrules::PullWay way;
        int pressFrom = -1, restStops = -1, again = -1, downCounted = 0;
        bool nanNone = true;
        for (int f = 0; f < 400; ++f) {
            const uint64_t ms = 100000 + static_cast<uint64_t>(f * 1000.0 / 72.0);
            // At rest to frame 9, then 0.06 a frame to 0.3 (a press stopped short: 0.24 at frame 13, its last kPullRise under the rest), resting to frame
            // 199, then on to full over 10 frames, held, down to 0 over 20 from frame 300.
            const float p = f < 10 ? 0.0f : f < 14 ? 0.06f * (f - 9) : f < 200 ? 0.3f : f < 210 ? 0.3f + 0.07f * (f - 199) : f < 300 ? 1.0f
                          : f < 320 ? 1.0f - 0.05f * (f - 299) : 0.0f;
            const float c = way.Counted(p, ms);
            const bool counted = c > 0.0f;
            if (counted && pressFrom < 0)
                pressFrom = f;
            if (f > 14 && f < 200 && !counted && restStops < 0)
                restStops = f;
            if (f >= 200 && counted && again < 0)
                again = f;
            downCounted += f >= 300 && counted;
        }
        {
            aimrules::PullWay w2;
            nanNone = w2.Counted(0.0f, 1000) == 0.0f && w2.Counted(kNaN, 1010) == 0.0f && w2.Counted(kInf, 1020) == 0.0f && w2.Counted(0.5f, 1030) == 0.5f;
        }
        const int restMs = restStops < 0 ? -1 : static_cast<int>((restStops - 13) * 1000.0 / 72.0);
        const bool edges = pressFrom == 10 && restStops > 0 && restMs >= static_cast<int>(aimrules::kPullWay) &&
                           restMs <= static_cast<int>(aimrules::kPullWay) + 15 && again == 200 && downCounted == 0 && nanNone;
        const auto rest = [](int f, float& y, float& p) {
            y = 1.0f + 0.003f * std::sin(2.0f * kPi * 3.1f * f / 72.0f);
            p = 0.005f * std::sin(2.0f * kPi * 4.0f * f / 72.0f);
        };
        const auto finger = [](int f) { return f < 72 ? 0.0f : 0.3f; };
        Searches after;
        after.firstMs = 1500;  // (the searches from just after the finger came to rest)
        const SearchRun bNow = RunSearches(rest, finger, 792, after, SearchRule::kNow, 41), bOld = RunSearches(rest, finger, 792, after, SearchRule::kAsItWas, 41);
        const bool resting = bNow.walked >= 3 && bNow.usable == bNow.walked && bNow.rounds.empty() && bOld.walked == 0 && bOld.level >= 10 && bOld.rounds.empty();
        Report("21", "the trigger's pull counted only on its way to the click", edges && resting,
               "a press from rest counted from frame %d, a pull resting at 0.3 no more after %d ms (kPullWay %llu), a press from that rest counted again at "
               "frame %d, a pull going down %d frames, not finite none %d; a finger resting at 0.3, 11 s of searches: now %d walked (%d out of the zeros), "
               "as it was %d walked, %d found the view level %d",
               pressFrom, restMs, static_cast<unsigned long long>(aimrules::kPullWay), again, downCounted, nanNone, bNow.walked, bNow.usable, bOld.walked,
               bOld.level, resting);
    }

    // ---- 22 ----
    {
        // The hold's rest after firing and the box's side through a walk's bob (its F5: the rest's own effect never checked; its F4: a sway of 1.4
        // degrees at 1.8 Hz still flipped the side at 0.02). a: quick taps at the bridge M249's aim (each pull 0 to full in 4 frames, held 3), 12 of them
        // 250 to 1000 ms apart, searches every 2 s: from the second tap on every round within a degree of the gun now (the hold not back between them:
        // kHoldAfterFire), as it was (300 ms) most taps 400 ms apart and more over 3 degrees. b: a walk's bob across level (1.4 degrees at 1.8 Hz, 10 s)
        // inside one search's hold: the box's side never flipped now, as it was (0.02) more than 30 times.
        const int spacings[] = {250, 330, 400, 500, 700, 1000};
        double laterNow = 0.0;
        int oldOver3 = 0, oldTaps = 0;
        char line[256] = {};
        int used = 0;
        for (int spacing : spacings) {
            const auto taps = [spacing](int f) {
                const double t = f * 1000.0 / 72.0 - 400.0;
                if (t < 0.0 || t >= 12.0 * spacing)
                    return 0.0f;
                const int into = static_cast<int>(std::fmod(t, static_cast<double>(spacing)) * 72.0 / 1000.0);
                return into < 4 ? (into + 1) / 4.0f : into < 7 ? 1.0f : 0.0f;
            };
            const int frames = static_cast<int>((400.0 + 12.0 * spacing) * 72.0 / 1000.0) + 30;
            double most = 0.0;
            int over3 = 0;
            for (unsigned seed = 0; seed < 4; ++seed) {
                const SearchRun r = RunSearches(inBox, taps, frames, Searches{}, SearchRule::kNow, 980 + seed, true);
                const SearchRun o = RunSearches(inBox, taps, frames, Searches{}, SearchRule::kAsItWas, 980 + seed, true);
                most = std::max(most, Most(r.firsts, 1));
                if (spacing >= 400)
                    over3 += Over(o.firsts, 3.0, 1), oldTaps += static_cast<int>(o.firsts.size()) - 1;
            }
            laterNow = std::max(laterNow, most);
            oldOver3 += over3;
            if (used >= 0 && used < static_cast<int>(sizeof(line)))
                used += std::snprintf(line + used, sizeof(line) - used, "%s%d ms %.2f", spacing == spacings[0] ? "" : ", ", spacing, most);
        }
        const bool rest = laterNow < 1.0 && oldOver3 * 2 > oldTaps;
        const auto bob = [](int f, float& y, float& p) {
            y = 0.05f;
            p = 0.0244f * std::sin(2.0f * kPi * 1.8f * f / 72.0f);
        };
        Searches one;
        one.firstMs = 0, one.walkMs = 11000;
        const SearchRun bNow = RunSearches(bob, noPull, 720, one, SearchRule::kNow, 51), bOld = RunSearches(bob, noPull, 720, one, SearchRule::kAsItWas, 51);
        const bool steady = bNow.flips == 0 && bOld.flips > 30;
        Report("22", "the hold's rest after firing, the box's side through a walk's bob", rest && steady,
               "quick taps, from the second on within (by their spacing) %s degrees now (kHoldAfterFire %llu); as it was, 400 ms apart and more, %d of %d over 3 "
               "degrees %d; a walk's bob across level inside a search's hold: the side flipped %d times now (kSideBack %.3f), %d as it was %d",
               line, static_cast<unsigned long long>(aimrules::kHoldAfterFire), oldOver3, oldTaps, rest, bNow.flips, aimrules::kSideBack, bOld.flips, steady);
    }

    // ---- 23 ----
    {
        using aimrules::LookApart;
        constexpr float deg = aimrules::kOneDegree;
        const bool apart = std::fabs(LookApart(0.01f, 0.1f, 2.0f * kPi - 0.01f, 0.1f) - 0.02f) < 1e-5f && std::fabs(LookApart(1.0f, -0.2f, 1.01f, 0.1f) - 0.3f) < 1e-6f &&
                           LookApart(kNaN, 0.0f, 0.0f, 0.0f) > 1e8f && LookApart(0.0f, 0.0f, 0.0f, kInf) > 1e8f;
        aimrules::LookRing ring;
        bool keeps = !ring.Has(0.0f, 0.0f, 1.0f) && !ring.Still(1, 1.0f);
        for (int k = 0; k < 20; ++k)
            ring.Add(0.01f * k, -0.1f, 1000 + 14 * k);
        keeps = keeps && ring.count == aimrules::kLookRing && ring.Has(0.19f, -0.1f, 0.001f) && ring.Has(0.08f, -0.1f, 0.001f) && !ring.Has(0.07f, -0.1f, 0.001f) &&
                !ring.Has(0.19f, -0.098f, 0.001f) && !ring.Has(kNaN, -0.1f, 0.001f);
        aimrules::LookRing paused = ring;
        ring.Add(0.2f, -0.1f, ring.at + aimrules::kLookRingGap);
        paused.Add(0.2f, -0.1f, paused.at + aimrules::kLookRingGap + 1);
        const bool pause = ring.count == aimrules::kLookRing && paused.count == 1;
        aimrules::LookRing rest;
        for (int k = 0; k < 5; ++k)
            rest.Add(6.283f, 0.2f, 1000 + k);
        bool still = !rest.Still(6, 0.5f * deg);
        rest.Add(0.001f, 0.2f, 1006);  // (the same look across the wrap)
        still = still && rest.Still(6, 0.5f * deg);
        rest.Add(0.001f, 0.2f + 0.6f * deg, 1007);
        still = still && !rest.Still(6, 0.5f * deg);
        aimrules::LooksSeen seen;
        bool looks = !seen.Note(1.0f, -0.2f, deg) && !seen.Note(1.0f, -0.2f, deg) && !seen.Note(1.0f + 0.9f * deg, -0.2f, deg) && seen.count == 1 &&
                     !seen.Note(1.0f + 1.1f * deg, -0.2f, deg) && !seen.Note(1.0f, -0.2f, deg) && !seen.Note(kNaN, -0.2f, deg) && seen.count == 2;
        looks = looks && seen.Note(1.0f, -0.2f + 1.1f * deg, deg) && seen.Note(1.0f, -0.2f, deg) && seen.count == 3;
        Report("23", "how far looks lie apart, the last of them kept, three clearly apart", apart && keeps && pause && still && looks,
               "apart across the wrap, the larger of yaw and pitch, not finite far off %d; the last %d kept, matched within a milliradian %d; a pause of %llu ms and more "
               "forgets them %d; at rest only with all its frames %d; three looks a degree apart, the same one counted once, not finite never %d",
               apart, aimrules::kLookRing, keeps, static_cast<unsigned long long>(aimrules::kLookRingGap) + 1, pause, still, looks);
    }

    // ---- 24 ----
    {
        constexpr uintptr_t kTrue = kOtherSlots[0], kStale = kOtherSlots[1], kStray = kOtherSlots[2], kNulls = 0xE7A0004C, kHeading = 0xE7A0010C;
        const Look a = kSwitchLook, b = Turned(a, 2.0, 0.0), c = Turned(a, 2.0, 2.0), d = Turned(a, -3.0, 2.0), e = Turned(a, -3.0, 5.0);
        // The slot read after the switch of 2026-12-16 (another weapon's: another first word), one of an earlier life still at the look the search matched.
        Fed one;
        one.m.MakeSlot(kTrue, a.yaw, a.pitch, kFirstWords[1]);
        one.m.MakeSlot(kStale, a.yaw, a.pitch, kFirstWords[0]);
        one.Rest(a, 1, {kTrue});
        one.w.sisters.Offer(kTrue, true), one.w.sisters.Offer(kStale, true);
        one.Rest(a, 40, {kTrue});
        const bool atFirst = one.taken.empty();
        one.Rest(b, 50, {kTrue});
        const bool atSecond = one.taken.empty(), staleGone = !one.Waits(kStale) && one.Waits(kTrue);
        one.Rest(c, 1, {kTrue});
        const bool atThird = one.Taken(kTrue) && one.w.sisters.Written() == 1;
        one.Rest(d, 200, {kTrue}), one.Rest(e, 200, {kTrue});
        const bool once = one.taken.size() == 1 && one.lost.empty() && one.w.sisters.Written() == 1;
        // The rule broken two ways: a look enough (the dead slot written at once); the slot found's own first word asked for (the true one never).
        uint32_t words[7] = {};
        float yaw = 0.0f, pitch = 0.0f;
        Fed broken;
        broken.m.MakeSlot(kStale, a.yaw, a.pitch, kFirstWords[0]);
        const bool oneLook = broken.m.Read(kStale - 0xC, words, 28) && aimrules::SlotWords(words, yaw, pitch) && aimrules::StrictPair(yaw, pitch, a.yaw, a.pitch, false);
        const bool otherWord = kFirstWords[1] != kFirstWords[0];
        Report("24a", "another slot taken in once seen following at three looks, not before", atFirst && atSecond && atThird && once && staleGone && oneLook && otherWord,
               "0x50EE80 from the slot found, its first word another gun's: not at one look (41 frames) %d, nor at two (50 more) %d, at the third's first frame %d, once and for "
               "good %d; a slot of an earlier life at the look it was searched at: never, let go of once the look left it %d. With one look enough it would have been "
               "written %d; with the slot found's first word asked for the true one never %d",
               atFirst, atSecond, atThird, once, staleGone, oneLook, otherWord);

        // A stray float that matches once and never again; one that's on the look at two places, off it between, then again.
        Fed stray;
        stray.m.MakeSlot(kStray, a.yaw, a.pitch, kFirstWords[2]);
        stray.Rest(a, 1, {});
        stray.w.sisters.Offer(kStray, false);
        stray.Rest(a, 3, {});
        for (int k = 0; k < 300; ++k) {
            stray.m.Set(kStray, 6.28f * static_cast<float>(Dice(k))), stray.m.Set(kStray + 0xC, 1.5f * static_cast<float>(Dice(k + 5000)) - 0.7f);
            stray.Step(Turned(a, 5.0 * std::sin(k / 20.0), 4.0 * std::sin(k / 31.0)));
        }
        const bool strayNever = stray.taken.empty() && !stray.Waits(kStray);
        Fed trails;
        trails.m.MakeSlot(kStray, a.yaw, a.pitch, kFirstWords[2]);
        trails.Rest(a, 1, {});
        trails.w.sisters.Offer(kStray, false);
        trails.Rest(a, 10, {kStray}), trails.Rest(b, 10, {kStray});
        trails.Rest(c, aimrules::kLookRing + aimrules::kSisterBreak, {});  // (off the look: it stands at b)
        trails.Rest(c, 10, {kStray}), trails.Rest(d, 10, {kStray});
        const bool startsAgain = trails.taken.empty() && trails.Waits(kStray);
        trails.Rest(e, 1, {kStray});
        const bool thenTaken = trails.Taken(kStray);
        // A pointer before nulls, the soldier looking due north and level; a heading before a null pitch, on the look at four level ones.
        Fed nulls;
        nulls.m.MakeSlot(kNulls, 0.0f, 0.0f, 0xE8123450), nulls.m.MakeSlot(kHeading, 1.2f, 0.0f, 0xE8123450);
        nulls.Rest({0.0f, 0.0f}, 1, {});
        nulls.w.sisters.Offer(kNulls, true);
        nulls.Rest({0.0f, 0.0f}, 60, {});
        nulls.Rest({1.2f, 0.0f}, 1, {});
        nulls.w.sisters.Offer(kHeading, true);
        int headingLooks = 0;
        for (const float heading : {1.2f, 1.3f, 1.4f, 1.5f}) {
            nulls.m.Set(kHeading, heading);
            nulls.Rest({heading, 0.0f}, 20, {});
            headingLooks += nulls.Waits(kHeading);
        }
        const bool headingWaited = headingLooks == 4 && nulls.taken.empty();
        nulls.Rest(a, 60, {});
        const bool nullsNever = headingWaited && nulls.taken.empty() && !nulls.Waits(kNulls) && !nulls.Waits(kHeading);
        Report("24b", "a float that matches by chance, and a pointer before nulls, never taken in", strayNever && startsAgain && thenTaken && nullsNever,
               "matching once and never again: never, let go of %d; off the look between two matches: counted from nothing again %d, taken in at three after it %d; nulls at "
               "a look level and due north, and a heading before a null through four level looks: never, let go of once the look is off level %d",
               strayNever, startsAgain, thenTaken, nullsNever);

        // Its page given back, a null after its yaw filled, its first word another: let go of at once, waiting or written (then told).
        int gone = 0, told = 0;
        for (int how = 0; how < 3; ++how)
            for (const bool written : {false, true}) {
                Fed f;
                f.m.MakeSlot(kTrue, a.yaw, a.pitch, kFirstWords[1]);
                f.Rest(a, 1, {kTrue});
                f.w.sisters.Offer(kTrue, true);
                f.Rest(a, 5, {kTrue});
                if (written)
                    f.Rest(b, 5, {kTrue}), f.Rest(c, 5, {kTrue});
                const bool was = f.Waits(kTrue) && f.Taken(kTrue) == written;
                if (how == 0)
                    f.m.Gone(kTrue);
                else if (how == 1)
                    f.m.SetWord(kTrue + 4, 0x3F800000);
                else
                    f.m.SetWord(kTrue - 0xC, kFirstWords[2]);
                f.Step(written ? c : a);
                gone += was && !f.Waits(kTrue);
                told += (f.lost == std::vector<uintptr_t>{kTrue}) == written;
            }
        // The soldier changed while candidates wait, and while two are written: none left, and seen at the next looks none comes back; the same by his serial
        // alone (another life at the same address).
        int forgotten = 0;
        for (const bool byAddress : {true, false})
            for (const bool written : {false, true}) {
                Fed f;
                f.m.MakeSlot(kTrue, a.yaw, a.pitch, kFirstWords[1]), f.m.MakeSlot(kStale, a.yaw, a.pitch, kFirstWords[0]);
                f.Rest(a, 1, {kTrue, kStale});
                f.w.sisters.Offer(kTrue, true), f.w.sisters.Offer(kStale, true);
                f.Rest(a, 5, {kTrue, kStale}), f.Rest(b, 5, {kTrue, kStale});
                if (written)
                    f.Rest(c, 5, {kTrue, kStale});
                const int was = f.w.sisters.Written();
                if (byAddress)
                    f.f.soldier = 0x5000;
                else
                    f.f.serial = 2;
                f.Rest(d, 20, {kTrue, kStale}), f.Rest(e, 20, {kTrue, kStale});
                forgotten += was == (written ? 2 : 0) && f.w.sisters.count == 0 && static_cast<int>(f.taken.size()) == was;
            }
        Report("24c", "a slot that isn't one any more let go of, and none kept past its soldier", gone == 6 && told == 6 && forgotten == 4,
               "its page gone, a null filled, its first word another, waiting and written: gone at the next frame %d of 6, told only of one written %d of 6; the soldier "
               "changed (his address, his serial) while two wait and while two are written: none left, none taken after %d of 4",
               gone, told, forgotten);

        // Another slot found in the same life (after a switch): it's no sister any more, the one found before is a candidate; what was taken in and holds the look
        // stays so, one that doesn't waits again.
        Fed next;
        next.m.MakeSlot(kFoundSlot, a.yaw, a.pitch, kFirstWords[0]);
        next.m.MakeSlot(kTrue, a.yaw, a.pitch, kFirstWords[1]), next.m.MakeSlot(kStale, a.yaw, a.pitch, kFirstWords[2]), next.m.MakeSlot(kStray, a.yaw, a.pitch, kFirstWords[3]);
        const std::vector<uintptr_t> rest = {kFoundSlot, kTrue, kStale, kStray};
        next.Rest(a, 1, rest);
        for (const uintptr_t at : {kTrue, kStale, kStray})
            next.w.sisters.Offer(at, true);
        next.Rest(a, 5, rest), next.Rest(b, 5, rest), next.Rest(c, 5, rest);
        const bool all = next.w.sisters.Written() == 3;
        next.f.found = kTrue, ++next.f.find;
        next.m.Set(kStray, a.yaw + 0.2f);  // (one that isn't at the look as it's found)
        next.Step(c);
        const bool moved = !next.Waits(kTrue) && next.Waits(kFoundSlot) && next.Waits(kStale) && next.Waits(kStray) && next.w.sisters.Written() == 1;
        next.Rest(d, 20, rest), next.Rest(e, 20, rest);
        const int afterTwo = next.w.sisters.Written();  // (c, d and e: the one found before is in; the stray one was at d and e alone)
        next.Rest(a, 5, rest);
        const bool whole = next.w.sisters.Written() == 3 && next.lost.empty();
        // Full: 16 kept of 20, 8 written of those; none twice, none at 0; those the row beside the slot has meanwhile kept no more.
        Fed full;
        std::vector<uintptr_t> many;
        for (int k = 0; k < 20; ++k) {
            many.push_back(0xE7B0000C + k * 0x40);
            full.m.MakeSlot(many.back(), a.yaw, a.pitch, kFirstWords[k % 4]);
        }
        full.Rest(a, 1, many);
        int offered = 0;
        for (const uintptr_t at : many)
            offered += full.w.sisters.Offer(at, true);
        const int kept = full.w.sisters.count;
        full.Rest(a, 5, many), full.Rest(b, 5, many), full.Rest(c, 5, many), full.Rest(d, 5, many);
        const int writes = full.w.sisters.Written();
        full.known = {many[0], many[1]};
        full.Rest(e, 5, many);
        const bool known = full.w.sisters.count == kept - 2 && !full.Waits(many[0]) && !full.Waits(many[1]) && full.w.sisters.Written() == aimrules::kSistersWritten;
        const bool twice = full.w.sisters.Offer(many[3], true) || full.w.sisters.Offer(0, true);
        Report("24d", "another slot found, the set full, one the row beside has",
               all && moved && afterTwo == 2 && whole && offered == aimrules::kSistersMost && !twice && kept == aimrules::kSistersMost && writes == aimrules::kSistersWritten && known,
               "3 taken in %d; one of them found: no sister any more, the slot found before waits, one off the look waits again %d; taken in again at their third looks (%d, "
               "then all %d); 20 offered: %d kept, %d written, none twice nor at 0 %d; two known beside the slot: kept no more, two others written for them %d",
               all, moved, afterTwo, whole, kept, writes, !twice, known);
    }

    // ---- 25 ----
    {
        // When memory is looked through: the watch fed for so long, the gun changed every so many seconds (0: never), so many known of those carried.
        const auto hunts = [](double seconds, double every, const std::function<Look(double)>& look, int known, int carried, bool scripted) {
            Fed fed;
            fed.f.scripted = scripted;
            const uint64_t begin = fed.f.now + 14;
            std::vector<double> at;
            for (double ms = 0.0; ms < seconds * 1000.0; ms += 14.0) {
                fed.f.gun = 0x7000000 + (every > 0.0 ? static_cast<uintptr_t>(ms / (every * 1000.0)) % 2 * 0x100 : 0);
                fed.Step(look(ms));
                if (aimrules::HuntNow(fed.w, fed.f, known, carried)) {
                    fed.w.hunts.Begun(fed.f.now);
                    at.push_back(static_cast<double>(fed.f.now - begin));
                }
            }
            return at;
        };
        const auto atRest = [](double) { return kSwitchLook; };
        const std::vector<double> plain = hunts(600.0, 0.0, atRest, 0, 4, false);
        const bool four = plain.size() == 4 && plain[0] >= 300.0 && plain[0] < 330.0 && plain[1] >= 3300.0 && plain[1] < 3330.0 && plain[2] >= 12000.0 && plain[2] < 12030.0 &&
                          plain[3] >= 45000.0 && plain[3] < 45030.0;
        const std::vector<double> changing = hunts(600.0, 20.0, atRest, 0, 4, false), often = hunts(600.0, 0.7, atRest, 0, 4, false);
        double closest = 1e9;
        for (const auto& list : {plain, changing, often})
            for (size_t k = 1; k < list.size(); ++k)
                closest = std::min(closest, list[k] - list[k - 1]);
        bool afterEach = changing.size() == 4 + 29;
        for (int k = 1; k <= 29; ++k) {
            const double from = k * 20000.0;
            afterEach = afterEach && std::any_of(changing.begin(), changing.end(), [&](double t) { return t >= from + 1000.0 && t < from + 1050.0; });
        }
        const bool none = hunts(60.0, 5.0, atRest, 3, 4, false).empty() && hunts(60.0, 5.0, atRest, 0, 1, false).empty() && hunts(60.0, 5.0, atRest, 3, 0, false).empty() &&
                          hunts(60.0, 5.0, atRest, 0, 4, true).empty() && hunts(60.0, 5.0, [](double) { return Look{1.2f, 0.0f}; }, 0, 4, false).empty() &&
                          hunts(60.0, 5.0, [](double ms) { return Turned(kSwitchLook, ms * 0.05, 0.0); }, 0, 4, false).empty();
        const bool some = !hunts(60.0, 0.0, atRest, 2, 0, false).empty() && !hunts(60.0, 0.0, atRest, 2, 4, false).empty();
        aimrules::HuntPlan again;  // (found again a second after the last look: that find's first look 0.3 s after it)
        again.Found(1000), again.Begun(1300);
        const bool sooner = !again.Due(2300);
        again.Found(2300);
        const bool anew = sooner && !again.Due(2599) && again.Due(2600);
        Report("25", "memory looked through a few times after a find, once after a change of gun",
               four && afterEach && closest >= static_cast<double>(aimrules::kHuntApart) && often.size() <= 200 && none && some && anew,
               "nothing ever found, ten minutes: %d looks, at %.1f, %.1f, %.1f and %.1f s %d; the gun changed every 20 s: one more within 1.05 s of each %d (%d in all); every "
               "0.7 s: %d; never two within %.2f s; none with as many known as weapons carried less one, in a scene, level, turning %d; with one too few, yes %d; a new "
               "find begins again %d",
               static_cast<int>(plain.size()), plain.size() > 0 ? plain[0] / 1000.0 : 0.0, plain.size() > 1 ? plain[1] / 1000.0 : 0.0,
               plain.size() > 2 ? plain[2] / 1000.0 : 0.0, plain.size() > 3 ? plain[3] / 1000.0 : 0.0, four, afterEach, static_cast<int>(changing.size()),
               static_cast<int>(often.size()), closest / 1000.0, none, some, anew);
    }

    // ---- 26 ----
    {
        // Four weapons, the other three's slots 0x50EE80 and more away and known to nobody, three slots of an earlier life at the look of the find: the places a look
        // through memory gives are taken in before the first switch, and from then on the play goes as with every slot known from the start; with the word at 0
        // the game stays where it was.
        struct Hand {
            const char* name;
            std::function<Look(double)> look;
        };
        const Hand hands[] = {
            {"slow", [](double ms) { return Turned(kSwitchLook, ms < 800.0 ? 0.0 : 6.0 * std::sin((ms - 800.0) / 900.0), ms < 800.0 ? 0.0 : 2.0 * std::sin((ms - 800.0) / 1300.0)); }},
            {"fast", [](double ms) { return Turned(kSwitchLook, ms < 800.0 ? 0.0 : 30.0 * std::sin((ms - 800.0) / 120.0), ms < 800.0 ? 0.0 : 12.0 * std::sin((ms - 800.0) / 170.0)); }},
            {"a fight's", Fighting(11, 60.0)}};
        constexpr uintptr_t kDead[3] = {0xE6A1000C, 0xE6A1004C, 0xE6A1008C};
        double latest = 0.0, worst = 0.0, oldLeast = 1e9;
        long long writes = 0, strays = 0;
        int runs = 0, whole = 0, noticed = 0, asKnown = 0;
        for (const Hand& hand : hands)
            for (const double fps : kRates)
                for (int phase = 0; phase < kPhases; ++phase) {
                    slotplay::Out healthy;
                    for (const int way : {0, 1, 2}) {  // every slot known from the start, with the word at 0; none known, with 1; none known, with 0
                        const bool on = way == 1;
                        Words memory;
                        slotplay::Play<Words> play = MakePlay(memory, 4, way == 0);
                        const Look first = hand.look(0.0);
                        for (const uintptr_t at : kDead)
                            memory.MakeSlot(at, first.yaw, first.pitch, kFirstWords[0]);
                        play.on = on, play.keepWrites = true;
                        play.reach = [&](uintptr_t found, float yaw, float pitch, double& ms) {
                            ms = 12.1;  // (the middle of 551 in the logs)
                            std::vector<uintptr_t> places;
                            for (const auto& list : {play.slots, std::vector<uintptr_t>(std::begin(kDead), std::end(kDead))})
                                for (const uintptr_t at : list)
                                    if (at != found && aimrules::StrictPair(memory.Float(at), memory.Float(at + 0xC), yaw, pitch, false))
                                        places.push_back(at);
                            return places;
                        };
                        play.script.fps = fps, play.script.phase = phase / static_cast<double>(kPhases);
                        play.script.ms = 22000.0;
                        play.script.hand = hand.look;
                        play.script.gun = [](double ms) { return ms < 6000.0 ? 0 : ms < 10000.0 ? 1 : ms < 14000.0 ? 2 : ms < 18000.0 ? 3 : 0; };
                        const slotplay::Out out = play.Run();
                        if (way == 0)
                            healthy = out;
                        if (way == 2)
                            oldLeast = std::min(oldLeast, out.awayMs);
                        if (!on)
                            continue;
                        ++runs;
                        whole += out.taken.size() == 3 && out.lost.empty();
                        for (const slotplay::Taken& t : out.taken)
                            latest = std::max(latest, t.ms);
                        for (const slotplay::Write& w : out.writes)
                            ++writes, strays += std::none_of(play.slots.begin(), play.slots.end(), [&](uintptr_t at) { return w.at == at || w.at == at + 0xC; });
                        worst = std::max(worst, out.awayMs);
                        noticed += static_cast<int>(out.noticed.size());
                        asKnown += out.awayMs == healthy.awayMs && out.scripted == healthy.scripted && out.gaveUp == healthy.gaveUp;
                    }
                }
        Report("26", "the slots far off taken in, every switch after it followed",
               whole == runs && strays == 0 && latest < 6000.0 && asKnown == runs && noticed == 0 && oldLeast > 1.5 * worst && oldLeast > 2000.0,
               "a slow hand, a fast one, a fight's, %.0f to %.0f frames a second, %d tick phases: all three taken in in %d of %d plays, the latest %.1f s after the find; of %lld "
               "writes %lld elsewhere than the game's four slots (three dead ones at the same look); four switches, the weapon camera off the hand's line as long as "
               "with every slot known from the start, to the tick, in %d (%.2f s of 22 at most), %d noticed; with aimslots 0 off it at least %.1f s in every play",
               kRates[0], kRates[std::size(kRates) - 1], kPhases, whole, runs, latest / 1000.0, writes, strays, asKnown, worst / 1000.0, noticed, oldLeast / 1000.0);
    }

    // ---- 27 ----
    {
        char each[1100] = {};
        int used = 0, runs = 0, right = 0, oldNoticed = 0;
        bool oldLong = true;
        for (const Freeze& freeze : Freezes()) {
            const double off = FirstOff(freeze.hand, 2000.0, freeze.ms);
            const double from = freeze.between[0] > 0.0 ? freeze.between[0] : off + 300.0, to = freeze.between[1] > 0.0 ? freeze.between[1] : off + 500.0;
            double first = 1e9, last = 0.0, worst = 0.0, oldLeast = 1e9;
            int oldScripted = 0;
            for (const double fps : kRates)
                for (int phase = 0; phase < kPhases; ++phase) {
                    const slotplay::Out now = RunFreeze(freeze, fps, phase / static_cast<double>(kPhases), true);
                    const slotplay::Out was = RunFreeze(freeze, fps, phase / static_cast<double>(kPhases), false);
                    ++runs;
                    const double at = now.noticed.empty() ? -1.0 : now.noticed[0];
                    right += now.noticed.size() == 1 && at >= from && at <= to && static_cast<int>(now.scripted.size()) == freeze.scripted && now.finds.size() == 1;
                    first = std::min(first, at), last = std::max(last, at), worst = std::max(worst, now.awayMs);
                    oldNoticed += !was.noticed.empty();
                    oldScripted += !was.scripted.empty();
                    oldLeast = std::min(oldLeast, was.awayMs);
                }
            oldLong = oldLong && oldLeast > 1.5 * worst;
            if (used >= 0 && used < static_cast<int>(sizeof(each)))
                used += std::snprintf(each + used, sizeof(each) - used, "%s%s %.2f to %.2f s, %.2f s (%.1f%s)", used ? "; " : "", freeze.name, (first - off) / 1000.0,
                                      (last - off) / 1000.0, worst / 1000.0, oldLeast / 1000.0, oldScripted ? ", taken for a scripted moment" : "");
        }
        Report("27", "the freezes of the logs noticed, none by the code as it was", right == runs && oldNoticed == 0 && oldLong,
               "%d of %d plays (%.0f to %.0f frames a second) noticed once, in time, found again, no scripted moment before it but the last kind's; with aimslots 0 %d. "
               "How long after the hand's first degree, and how long the camera was off the hand's line in all at most (with 0 at least): %s",
               right, runs, kRates[0], kRates[std::size(kRates) - 1], oldNoticed, each);
    }

    // ---- 28 ----
    {
        int runs = 0, noticed = 0, differ = 0, taken = 0;
        char wrong[400] = {}, broken[600] = {};
        int usedWrong = 0, usedBroken = 0;
        bool breaks = true;
        const std::vector<Calm> plays = CalmPlays();
        for (const Calm& calm : plays) {
            int here = 0, byBroken = 0, of = 0;
            for (const double fps : kRates)
                for (int phase = 0; phase < kPhases; ++phase) {
                    const slotplay::Out now = RunCalm(calm, fps, phase / static_cast<double>(kPhases), true);
                    const slotplay::Out was = RunCalm(calm, fps, phase / static_cast<double>(kPhases), false);
                    ++runs;
                    const bool same = now.writes == was.writes && now.scripted == was.scripted && now.gaveUp == was.gaveUp;
                    here += !now.noticed.empty() || !same;
                    noticed += static_cast<int>(now.noticed.size()), differ += !same, taken += static_cast<int>(now.taken.size());
                    if (calm.breaks != Broken::kNone)
                        ++of, byBroken += !RunCalm(calm, fps, phase / static_cast<double>(kPhases), true, calm.breaks).noticed.empty();
                }
            if (here && usedWrong >= 0 && usedWrong < static_cast<int>(sizeof(wrong)))
                usedWrong += std::snprintf(wrong + usedWrong, sizeof(wrong) - usedWrong, " [%s: %d]", calm.name, here);
            if (of && usedBroken >= 0 && usedBroken < static_cast<int>(sizeof(broken)))
                usedBroken += std::snprintf(broken + usedBroken, sizeof(broken) - usedBroken, "%s%s, without %s: %d of %d", usedBroken ? "; " : "", calm.name,
                                            calm.breaks == Broken::kNoChange      ? "the change of gun asked for"
                                            : calm.breaks == Broken::kNotFollowed ? "a look seen followed ending it"
                                                                                  : "the look of the change asked for",
                                            byBroken, of);
            breaks = breaks && byBroken == of;
        }
        Report("28a", "no freeze seen where there's none, and every write as with the word at 0", noticed == 0 && differ == 0 && taken == 0 && breaks,
               "%d kinds of play (recoil, fast turns, scenes that turn or hold the look, the train, the pitch's limits, a still hand, a hand-over ...), %d plays: noticed %d, "
               "their writes other than with aimslots 0 %d%s. The rule broken: %s",
               static_cast<int>(plays.size()), runs, noticed, differ, wrong, broken);
    }
    {
        // Two minutes of fights, 24 of them, four weapons changed every 2 to 14 s, bursts on and off: every slot known beside the one found (nothing may change);
        // and none known, memory looked through for them.
        int noticed = 0, differ = 0, switches = 0;
        double frozenNow = 0.0, frozenWas = 0.0, longestNow = 0.0, longestWas = 0.0;
        int noticedFar = 0, wholeFar = 0;
        constexpr int kFights = 24;
        for (uint32_t seed = 1; seed <= kFights; ++seed) {
            std::vector<double> shots;
            for (uint32_t k = 0; k < 40; ++k)
                for (const double t : Burst(3000.0 * k + 2000.0 * Dice(seed * 77u + k), 3000.0 * k + 2000.0 * Dice(seed * 77u + k) + 900.0 * Dice(seed * 79u + k), 12.0))
                    shots.push_back(t);
            for (const bool known : {true, false}) {
                slotplay::Out outs[2];
                for (const bool on : {false, true}) {
                    Words memory;
                    slotplay::Play<Words> play = MakePlay(memory, 4, known);
                    play.on = on, play.keepWrites = known;
                    play.reach = [&](uintptr_t found, float yaw, float pitch, double& ms) {
                        ms = 12.1;
                        std::vector<uintptr_t> places;
                        for (const uintptr_t at : play.slots)
                            if (at != found && aimrules::StrictPair(memory.Float(at), memory.Float(at + 0xC), yaw, pitch, false))
                                places.push_back(at);
                        return places;
                    };
                    play.script.fps = kRates[seed % std::size(kRates)], play.script.phase = Dice(seed);
                    play.script.tickWork = 1.0 + 9.0 * Dice(seed + 400u);
                    play.script.ms = 120000.0;
                    play.script.hand = Fighting(seed, 90.0);
                    play.script.gun = Switches(seed, 4, 120000.0);
                    play.script.shots = shots, play.script.game = Kicks(shots), play.script.camera = CameraKicks(shots);
                    outs[on] = play.Run();
                }
                if (known) {
                    noticed += static_cast<int>(outs[1].noticed.size());
                    differ += !(outs[1].writes == outs[0].writes && outs[1].scripted == outs[0].scripted && outs[1].gaveUp == outs[0].gaveUp);
                } else {
                    noticedFar += static_cast<int>(outs[1].noticed.size());
                    wholeFar += outs[1].taken.size() >= 3;
                    frozenNow += outs[1].awayMs, frozenWas += outs[0].awayMs;
                    longestNow = std::max(longestNow, outs[1].awayLongest), longestWas = std::max(longestWas, outs[0].awayLongest);
                }
            }
            const auto gun = Switches(seed, 4, 120000.0);
            for (double t = 10.0; t < 120000.0; t += 10.0)
                switches += gun(t) != gun(t - 10.0);
        }
        Report("28b", "two minutes of fighting, over and over", noticed == 0 && differ == 0 && wholeFar == kFights && longestNow < 1500.0 && frozenWas > 10.0 * frozenNow,
               "%d fights, %d switches: every slot known, noticed %d, writes other than with aimslots 0 in %d; none known: all taken in in %d, %d freezes noticed before that, "
               "the weapon camera off the hand's line %.1f s of %d in all, %.2f s at most at a stretch; with aimslots 0 %.0f s, %.1f at a stretch",
               kFights, switches, noticed, differ, wholeFar, noticedFar, frozenNow / 1000.0, kFights * 120, longestNow / 1000.0, frozenWas / 1000.0, longestWas / 1000.0);
    }
    {
        // A grenade taken in the hand and put away after 1.5 s, the hand turning, no slot known but the gun's: its slot looked for, the gun's again after it. (9 of 33
        // such visits in the logs lasted 1 to 2 s, 23 under half a second.) It costs a search each way, as it costs the aim without the word.
        int most = 0, runs = 0, found = 0;
        double worst = 0.0, was = 1e9;
        for (const double fps : kRates)
            for (int phase = 0; phase < kPhases; ++phase)
                for (const bool on : {true, false}) {
                    Calm visit{"", false, {}};
                    visit.script.ms = 9000.0, visit.script.gun = Switch(2000.0, 1, 3500.0);
                    visit.script.hand = [](double ms) { return Turned(kSwitchLook, 20.0 * std::sin(ms / 400.0), 0.0); };
                    const slotplay::Out out = RunCalm(visit, fps, phase / static_cast<double>(kPhases), on);
                    if (!on) {
                        was = std::min(was, out.awayMs);
                        continue;
                    }
                    ++runs;
                    most = std::max(most, static_cast<int>(out.noticed.size())), worst = std::max(worst, out.awayMs);
                    found += out.finds.size() == out.noticed.size() && out.awayLast < 5500.0;
                }
        Report("28c", "a grenade held 1.5 s with no other slot known", most <= 2 && found == runs, "%d searches at most, the look found again and followed after %d of %d; the weapon "
               "camera off the hand's line %.2f s at most (with aimslots 0 at least %.2f)", most, found, runs, worst / 1000.0, was / 1000.0);
    }

    // ---- 29 ----
    {
        // Broken inputs, and the time: nothing not finite is ever taken for a look, a freeze or a sister; a frame with 16 places waiting in under 20 microseconds.
        Fed f;
        f.m.MakeSlot(kOtherSlots[0], kNaN, kInf, kFirstWords[1]);
        f.Rest(kSwitchLook, 1, {});
        f.w.sisters.Offer(kOtherSlots[0], true), f.w.sisters.Offer(kOtherSlots[1], true);  // (the second's page isn't there)
        bool fine = true;
        for (int k = 0; k < 400; ++k) {
            f.f.gun = 0x7000000 + (k / 100) * 0x100;
            f.f.wroteYaw = k % 3 ? kNaN : 1.0f, f.f.wrotePitch = k % 5 ? kInf : -0.2f;
            const float y = k % 2 ? kNaN : kSwitchLook.yaw, p = k % 7 ? -kInf : kSwitchLook.pitch;
            fine = fine && !f.Step({y, p});
        }
        fine = fine && f.taken.empty() && !f.Waits(kOtherSlots[0]) && !f.Waits(kOtherSlots[1]);
        Fed t;
        std::vector<uintptr_t> places;
        for (int k = 0; k < aimrules::kSistersMost; ++k) {
            places.push_back(0xE7B0000C + k * 0x40);
            t.m.MakeSlot(places.back(), kSwitchLook.yaw, kSwitchLook.pitch, kFirstWords[k % 4]);
        }
        t.Rest(kSwitchLook, 1, places);
        for (const uintptr_t at : places)
            t.w.sisters.Offer(at, true);
        LARGE_INTEGER begin, end, perSecond;
        QueryPerformanceFrequency(&perSecond);
        double best = 1e9;
        for (int go = 0; go < 20; ++go) {
            QueryPerformanceCounter(&begin);
            for (int k = 0; k < 1000; ++k)
                t.Step(kSwitchLook);
            QueryPerformanceCounter(&end);
            best = std::min(best, static_cast<double>(end.QuadPart - begin.QuadPart) / static_cast<double>(perSecond.QuadPart) * 1e6 / 1000.0);
        }
        Report("29", "broken inputs, the time", fine && best < 20.0 && t.w.sisters.count == aimrules::kSistersMost,
               "looks and writes not finite, a place not finite, one not there: no freeze, none taken in, both let go of %d; a frame with %d places waiting %.2f microseconds (the "
               "best of 20 thousands)",
               fine, aimrules::kSistersMost, best);
    }

    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
