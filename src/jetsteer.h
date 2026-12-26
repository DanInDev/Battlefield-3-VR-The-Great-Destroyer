#pragma once
// Going Hunting's back seat, the third build of its look (weapon.txt "jetsteer 2", the default): the game's aim follows the head in turns too. The second
// build's rule (jetseat.h's LookStep) stays behind "jetsteer 1".
//
// What the flight of 2026-12-21 showed (20:29-20:36, 25,225 builds of the game's camera read beside the jet's frame, the head's target and the counts sent):
//   the second build's aim stood 31 degrees off the head in the middle case: it read the gimbal only with the jet calm (hardly ever in a dogfight), and
//   took it to be fixed in the jet.
//   the base: the gimbal hangs from the jet by three stabilised joints (the game's own data of the seat: roll, then pitch, then yaw, each locked to the
//     world and sprung back to the jet). Each joint's angle takes up the jet's turn about its axis and dies away with a time of 0.36 s (0.32-0.40); so in
//     a steady pull of 36 degrees a second the camera trails by 12 degrees. With nothing sent the camera stands still in that base within 0.9 degrees.
//     (One exponential of the whole frame, 0.33 s, fits nearly as well: 1.2 degrees.)
//   the gimbal: yaw, then pitch, on the mouse's counts summed: 0.43 and -0.415 degrees a count at this PC's mouse setting, a count shown between about 30
//     and 80 ms after it is sent.
//   the game's limits, the camera's lag taken out: yaw 160 each way; the pitch up to 75 above the nose whatever the yaw, and to 35 below it within 130
//     degrees of the nose, less behind that (to about nothing at the far end). The game's own data has the pitch the other way up (-75 to 35, down
//     positive), and the first two builds held the head to 35 up and 75 down. The pitch isn't pushed back as the yaw goes behind: it stays where it was.
//   a scripted camera moment in flight leaves the base moving for a second or two after it; the head's aim can't wait for it to be still.
//   after a flare the jet's own frame jumps now and then for one tick of the game (up to 90 degrees and back within 0.1 s), the camera kicked with it.
//
// The rule (Step, once a build of the game's camera): the base is modelled from the jet's frames at every build, whatever camera draws; the camera's view is
// read in that base at every build that is the player's own, and what the gimbal should show by now (the counts sent, through their delay) is moved toward
// the reading, a little each build (kFollow), or put on it whole at the first reading (the seat taken, a scripted moment over, a pause). Where the head
// looks is taken into the base as both will stand when the next counts show (kAhead). The counts are what is missing between the two. No state waits for the
// jet to be calm; a wrong base, a count lost, a limit of the game's all come out in the reading.
// The degrees a count and the way (the player's mouse setting, the game's invert) are learned from how the camera answered the counts (Gain): each of a row
// of settings from a fifth to five times the one started from, either way round, weighed by how well it told each fifth of a second's turn. Only the counts
// sent for the head's own turning teach (kLeastHead): the first flight of this rule (21:46 the same day, 9760 builds, the aim 0.6 degrees off the head in the
// middle case) had the pitch's led from -0.415 to -0.27 by the jet's turning alone, before the head had once moved up or down.
//
// Header only, no game and no Windows: tools/jetseattest.cpp flies it through a simulated gimbal and through the recorded flight; src/mountseat.cpp runs it.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "jetseat.h"
#include "seatmouse.h"
#include "weaponwords.h"

namespace jetsteer {

using jetseat::Frame;

constexpr int kSecondBuild = 1, kObserver = 2, kDefaultRule = kObserver;
// weapon.txt "jetsteer N": 1 the second build's rule, 2 (the default) this one; the word alone, or another number, the default. The last word of the file
// stands. False when the line hasn't it (rule left as it is).
inline bool Word(const char* line, int& rule) {
    const char* at = weaponwords::WordAt(line, "jetsteer");
    if (!at)
        return false;
    int n = kDefaultRule;
    if (sscanf_s(at + 8, "%d", &n) != 1 || n != kSecondBuild)
        n = kDefaultRule;
    rule = n;
    return true;
}

// ------------------------------------------------------------------ the numbers ------------------------------------------------------------------

constexpr double kBaseLag = 0.37;        // seconds: a stabilised joint's turn dies away with this
constexpr double kShowDelay = 0.028;     // seconds: a count's first effect on the camera after the build it was sent at ...
constexpr double kShowSpread = 0.050;    // ... and it is whole this much later
constexpr double kAhead = 0.065;         // seconds: where the jet, the base and so the head's place in it are taken for the counts sent now
constexpr double kFollow = 0.12;         // seconds: the gimbal kept moves toward its reading with this ...
constexpr double kFollowFirst = 0.18;    // ... and with this till the degrees a count are borne out (slower: a wrong number of degrees can't hunt)
constexpr double kGap = 0.25;            // seconds without a reading: the next one is taken whole
constexpr double kDriftFor = 3.0;        // seconds after a reading taken whole: the camera's own drift in the base is followed too (a scripted moment over,
constexpr double kDriftTime = 0.2;       // ... the camera comes back over two or three seconds, 40 degrees at first 40 a second), found in about this time ...
constexpr double kDriftFades = 1.0;      // ... and dying away with this
constexpr double kDriftMost = 90.0;      // degrees a second
constexpr double kMostStep = 0.25;       // seconds: a build after a longer gap moves the base by this much
constexpr double kYawStart = 0.43, kPitchStart = -0.415;  // degrees a count at the start (2026-12-21; mouse right turns right, mouse down looks down)
constexpr double kYawMost = 160.0;       // the game's limits (above)
constexpr double kPitchUp = 75.0, kPitchDown = -35.0;
constexpr double kDownSector = 130.0, kDownFalloff = 45.0;
constexpr int kMostCounts = 80;          // counts a build at most on an axis
constexpr double kRangesASecond = 3.0;   // ... and this many times the axis's range a second (a run-away of any kind bounded)
constexpr double kStart = 0.65;          // counts: nothing sent for less than this
constexpr double kProbe = 8.0;           // degrees asked and not yet shown at most, till the degrees a count are borne out
constexpr double kJumpDegrees = 8.0, kJumpRate = 500.0;  // the jet's frame jumped: a turn between two builds past both (degrees, degrees a second) ...
constexpr double kJumpHold = 0.12;       // ... the frame before it kept for the head's target this long, unless it comes back sooner
constexpr double kJumpQuiet = 1.2;       // ... and nothing learned for this long (the camera swings back)
constexpr double kKicked = 10.0;         // degrees: the camera this far from where the counts have it, the degrees a count borne out: something else moved it,
constexpr double kKickedWeight = 0.2;    // ... and what it teaches counts this much
constexpr double kStopAsked = 4.0;       // degrees asked within kWindow and not answered (under kStopShare of it) where a limit may stand: a stop ...
constexpr double kDeafAsked = 12.0;      // ... or this much anywhere (the game not taking the mouse)
constexpr double kStopShare = 0.15;
constexpr double kStopHold = 0.6;        // seconds: nothing asked past a stop, then up to kStopProbe degrees past it
constexpr double kStopProbe = 6.0;
constexpr double kStopYaw = 6.0;         // degrees of yaw: a stop of the pitch's is forgotten that far from where it was found
constexpr double kWindow = 0.2;          // seconds: the turn asked and the turn made are compared over this

// The lowest pitch at a yaw (both in the base).
inline double PitchLowAt(double yaw) {
    const double past = std::fabs(yaw) - kDownSector;
    if (past <= 0.0)
        return kPitchDown;
    return past >= kDownFalloff ? 0.0 : kPitchDown * (1.0 - past / kDownFalloff);
}

inline double Clamp(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }
inline double Wrap(double degrees) {
    const double d = std::fmod(degrees + 180.0, 360.0);
    return d < 0.0 ? d + 180.0 : d - 180.0;
}

// ------------------------------------------------------------------ the base ------------------------------------------------------------------

// Frames here are nine numbers: right, up and back, three each, in the world (Frame's own rows, in doubles).
struct Rows {
    double m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
};
inline Rows RowsOf(const Frame& f) {
    Rows r;
    for (int i = 0; i < 3; ++i)
        r.m[i] = f.right[i], r.m[3 + i] = f.up[i], r.m[6 + i] = f.back[i];
    return r;
}
inline void Into(const Rows& r, const double* v, double* out) {
    double o[3];
    for (int a = 0; a < 3; ++a)
        o[a] = v[0] * r.m[3 * a] + v[1] * r.m[3 * a + 1] + v[2] * r.m[3 * a + 2];
    out[0] = o[0], out[1] = o[1], out[2] = o[2];
}
inline void OutOf(const Rows& r, const double* v, double* out) {
    double o[3];
    for (int i = 0; i < 3; ++i)
        o[i] = v[0] * r.m[i] + v[1] * r.m[3 + i] + v[2] * r.m[6 + i];
    out[0] = o[0], out[1] = o[1], out[2] = o[2];
}
constexpr double kPi = 3.14159265358979323846;
inline void Direction(double yaw, double pitch, double* out) {
    const double y = yaw * kPi / 180.0, p = pitch * kPi / 180.0;
    out[0] = std::sin(y) * std::cos(p), out[1] = std::sin(p), out[2] = -std::cos(y) * std::cos(p);
}
inline void Angles(const double* v, double& yaw, double& pitch) {
    const double l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    yaw = std::atan2(v[0], -v[2]) * 180.0 / kPi;
    pitch = l > 0.0 ? std::asin(Clamp(v[1] / l, -1.0, 1.0)) * 180.0 / kPi : 0.0;
}
inline double Between(const double* a, const double* b) {  // degrees between two directions
    const double c[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    return std::atan2(std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]), a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) * 180.0 / kPi;
}
inline double Length(const double* v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
// The turn from one frame to another about the frame's own axes (radians: about the right, the up, the back).
inline void TurnOf(const Rows& a, const Rows& b, double* w) {
    double q[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            q[i][j] = a.m[3 * i] * b.m[3 * j] + a.m[3 * i + 1] * b.m[3 * j + 1] + a.m[3 * i + 2] * b.m[3 * j + 2];
    const double x = (q[2][1] - q[1][2]) / 2, y = (q[0][2] - q[2][0]) / 2, z = (q[1][0] - q[0][1]) / 2;
    const double s = std::sqrt(x * x + y * y + z * z), c = (q[0][0] + q[1][1] + q[2][2] - 1.0) / 2;
    const double f = s > 1e-9 ? std::atan2(s, c) / s : 1.0;
    w[0] = x * f, w[1] = y * f, w[2] = z * f;
}
// A frame turned about its own axes by w (radians, TurnOf's).
inline Rows Turned(const Rows& r, const double* w) {
    const double angle = Length(w);
    if (!(angle > 1e-9))
        return r;
    const double n[3] = {w[0] / angle, w[1] / angle, w[2] / angle}, c = std::cos(angle), s = std::sin(angle);
    Rows o;
    for (int a = 0; a < 3; ++a) {
        double e[3] = {a == 0 ? 1.0 : 0.0, a == 1 ? 1.0 : 0.0, a == 2 ? 1.0 : 0.0};
        const double along = n[a] * (1.0 - c);
        const double cross[3] = {n[1] * e[2] - n[2] * e[1], n[2] * e[0] - n[0] * e[2], n[0] * e[1] - n[1] * e[0]};
        for (int i = 0; i < 3; ++i)
            e[i] = e[i] * c + cross[i] * s + n[i] * along;
        OutOf(r, e, o.m + 3 * a);
    }
    return o;
}

// The base as the stabilised joints leave it: the jet's frame turned about its back (roll), then about the right (pitch), then about the up (yaw) by
// three angles, each taking up what its parent turned about its axis since the build before and dying away with kBaseLag.
struct Base {
    bool have = false;
    double joint[3] = {};  // radians
    Rows parent[3];
};
inline Rows BaseStep(Base& b, const Rows& jet, double dt, double lag = kBaseLag) {
    constexpr int kAxis[3] = {2, 0, 1};
    const double keep = std::exp(-Clamp(dt, 0.0, kMostStep) / lag);
    Rows p = jet;
    for (int k = 0; k < 3; ++k) {
        if (b.have) {
            double w[3];
            TurnOf(b.parent[k], p, w);
            b.joint[k] = (b.joint[k] - w[kAxis[k]]) * keep;
        } else {
            b.joint[k] = 0.0;
        }
        b.parent[k] = p;
        double turn[3] = {};
        turn[kAxis[k]] = b.joint[k];
        p = Turned(p, turn);
    }
    b.have = true;
    return p;
}

// ------------------------------------------------------------------ the counts sent ------------------------------------------------------------------

// The counts sent, summed, each at the time of the build it was sent at; and how many of them the camera shows at a time (each spread evenly from
// kShowDelay to kShowDelay + kShowSpread after it).
constexpr int kSends = 64;
struct Sent {
    double at[kSends] = {};
    double sum[kSends] = {};  // the sum once that one was sent
    double before = 0.0;      // the sum before the oldest kept
    double total = 0.0;
    int next = 0, count = 0;
};
inline void Send(Sent& s, double at, double counts) {
    if (s.count == kSends)
        s.before = s.sum[s.next];
    else
        ++s.count;
    s.total += counts;
    s.at[s.next] = at;
    s.sum[s.next] = s.total;
    s.next = (s.next + 1) % kSends;
}
inline double Shown(const Sent& s, double now) {
    double end = now - kShowDelay;
    const double begin = end - kShowSpread;
    double sum = 0.0;
    for (int k = 0; k < s.count && end > begin; ++k) {
        const int i = ((s.next - 1 - k) % kSends + kSends) % kSends;
        if (s.at[i] < end) {
            const double from = s.at[i] > begin ? s.at[i] : begin;
            sum += s.sum[i] * (end - from);
            end = from;
        }
    }
    if (end > begin)
        sum += s.before * (end - begin);
    return sum / kShowSpread;
}
// Everything sent taken as over (shown, or lost at a limit).
inline void Settle(Sent& s) {
    s.count = 0;
    s.before = s.total;
}

// ------------------------------------------------------------------ the degrees a count ------------------------------------------------------------------

// The degrees a count and its way, learned: kSteps settings each way round from a fifth to five times the start, each with how well it has told the turns
// made (the logarithm of its likelihood against the best). A turn made over kWindow (degrees) against the counts shown in it: the error a setting leaves,
// against what the base alone does in that time (kDrift), a part of the turn (kTiming) and the counts on their way at either end of it, whose time is known
// to about kLate; long tails (one kick of the camera says little).
constexpr int kSteps = 41;
constexpr double kMostRatio = 5.0;
constexpr double kDrift = 1.5, kTiming = 0.08;  // degrees; of the turn
constexpr double kLate = 0.03;        // seconds
constexpr double kLeastTurn = 2.5;    // degrees (at the setting held): less teaches nothing
constexpr double kLeastHead = 4.0;    // ... nor one with fewer of its counts than this sent for the head's own turning (degrees): those that only take up what
                                      // the base's model misses go against it, and taught too few degrees a count (the flight of 21:46: -0.415 led to -0.27)
constexpr double kGross = 5.0;        // ... but till the way is borne out, a turn this far from what the counts should have made (degrees) speaks for or against
                                      // the way, whoever asked for it (held the wrong way round, every count makes the next one worse)
constexpr double kOverlap = 0.5;      // the windows overlap: this part of kWindow counts as one of its own
constexpr double kLeastShare = 0.1;   // ... nor a turn under this share of the start's (the game deaf to the mouse: the least setting is a fifth)
constexpr double kUsual = 0.5;        // the start's own weight: another setting's logarithm (natural) spreads by this round it ...
constexpr double kInverted = 4.0;     // ... and the other way round begins this much behind
constexpr double kMemory = 30.0;      // no setting falls further behind the best than this (so it can come back) ...
constexpr double kMemoryWay = 60.0;   // ... the other way round than this (a way borne out is turned round only by seconds of the camera going against it)
constexpr double kSure = 0.12;        // borne out: the spread of the setting's logarithm under this ...
constexpr double kSureWay = 5.0;      // ... and the other way round this much behind
struct Gain {
    double start = kYawStart;
    bool begun = false;
    double way[2][kSteps] = {};       // [0] the start's way round, [1] the other
    double perCount = kYawStart;      // degrees a count, signed
    double spread = kUsual;
    bool sure = false;
    int taught = 0;
};
inline double RatioLog(int i) { return 1.6094379124341003 * (2.0 * i / (kSteps - 1) - 1.0); }  // (the logarithm of kMostRatio, each way)
inline void GainBegin(Gain& g, double start) {
    g = Gain{};
    g.start = g.perCount = start;
    g.begun = true;
    for (int i = 0; i < kSteps; ++i) {
        const double l = RatioLog(i) / kUsual;
        g.way[0][i] = -0.5 * l * l;
        g.way[1][i] = g.way[0][i] - kInverted;
    }
}
// The likelier way, and the settings' mean and spread on it.
inline void GainRead(Gain& g) {
    double sum[2] = {}, mean[2] = {}, square[2] = {};
    for (int w = 0; w < 2; ++w)
        for (int i = 0; i < kSteps; ++i) {
            const double p = std::exp(g.way[w][i]), l = RatioLog(i);
            sum[w] += p, mean[w] += p * l, square[w] += p * l * l;
        }
    const int now = g.perCount * g.start < 0.0 ? 1 : 0;
    const int w = sum[1 - now] > sum[now] * 2.7 ? 1 - now : now;  // (turned round only once the other way is plainly the likelier)
    if (!(sum[w] > 0.0))
        return;
    const double m = mean[w] / sum[w];
    g.perCount = g.start * std::exp(m) * (w ? -1.0 : 1.0);
    g.spread = std::sqrt(std::fmax(0.0, square[w] / sum[w] - m * m));
    g.sure = g.spread < kSure && std::log(sum[w]) - std::log(std::fmax(sum[1 - w], 1e-300)) > kSureWay;
}
// counts shown over the window, the turn made in it (degrees); weight: how much of a window of its own this one is (the windows overlap); rate: the counts
// a second shown at the window's two ends, summed; wayOnly: the way weighed by it, the settings left as they are (kGross).
inline bool GainLearn(Gain& g, double counts, double turn, double weight, double rate, bool wayOnly) {
    if (std::fabs(counts) < 3.0 || (std::fabs(counts * g.perCount) < kLeastTurn && std::fabs(turn) < 4.0 * kLeastTurn) ||
        std::fabs(turn) < kLeastShare * std::fabs(counts * g.start))
        return false;
    const bool other = g.perCount * g.start > 0.0;  // (the other way round than the one held: way[1])
    const double size = std::fmax(std::fabs(turn), std::fabs(counts * g.perCount)), timing = size * (kTiming + kLate * rate / std::fabs(counts)),
                 s2 = kDrift * kDrift + timing * timing;
    double best = -1e300;
    for (int w = 0; w < 2; ++w)
        for (int i = 0; i < kSteps; ++i) {
            const double told = counts * g.start * (wayOnly ? std::fabs(g.perCount / g.start) : std::exp(RatioLog(i))) * (w ? -1.0 : 1.0);
            const double error = turn - told;
            g.way[w][i] -= weight * 2.5 * std::log(1.0 + error * error / (4.0 * s2));
            best = std::fmax(best, g.way[w][i]);
        }
    for (int w = 0; w < 2; ++w)
        for (int i = 0; i < kSteps; ++i)
            g.way[w][i] = std::fmax(g.way[w][i] - best, (w == 1) == other ? -kMemoryWay : -kMemory);
    ++g.taught;
    GainRead(g);
    return true;
}

// The other way round taken for the likelier, both ways' settings as they stood (not borne out yet, and shown wrong without a turn to weigh: AnswerStep).
inline void GainTurn(Gain& g) {
    for (int i = 0; i < kSteps; ++i) {
        const double was = g.way[0][i];
        g.way[0][i] = g.way[1][i], g.way[1][i] = was;
    }
    g.perCount = -g.perCount;
    GainRead(g);
}

// ------------------------------------------------------------------ the look ------------------------------------------------------------------

constexpr int kKept = 64;  // builds kept (the comparison over kWindow, at 200 builds a second too)
struct Kept {
    double at = 0.0;
    double shown[2] = {};  // the counts shown, summed
    double angle[2] = {};  // the gimbal as read (its yaw going on round past 180), less what the camera's own drift has made of it
    double rate[2] = {};   // the counts a second shown then
    double asked[2] = {};  // the part of them that was sent for the head's own turning, in degrees
};
struct Stop {
    bool have = false;
    int way = 0;           // +1: nothing past it upward (rightward), -1 downward (leftward)
    double at = 0.0;       // degrees
    double until = 0.0;    // held as it is till then, then probed
    double yaw = 0.0;      // the yaw as it was found
};
// Why no counts went at a build.
enum class Why : int { kSent = 0, kThere, kNoFrame, kCamera, kAway, kScripted, kRows, kNotAllowed, kStop, kCount };
inline const char* WhyName(Why w) {
    switch (w) {
    case Why::kSent: return "counts sent";
    case Why::kThere: return "the aim there already";
    case Why::kNoFrame: return "the jet's frame not read";
    case Why::kCamera: return "not the player's camera";
    case Why::kAway: return "the camera away from the seat";
    case Why::kScripted: return "a scripted picture";
    case Why::kRows: return "the camera's rows not the game's";
    case Why::kNotAllowed: return "the game's window behind another";
    case Why::kStop: return "a limit of the game's";
    case Why::kCount: break;
    }
    return "?";
}
constexpr int kSteadies = 8;
struct Look {
    bool begun = false;
    Base base;
    double lastBuild = -1.0;       // the last build with the jet's frame read (s)
    double lastRead = -1e30;       // the last reading
    bool have = false;             // the gimbal known
    double gimbal[2] = {};         // where the camera's gimbal stands now, as kept (degrees in the base; the yaw going on round)
    double shownBefore[2] = {};
    double wholeAt = -1e30;        // the last reading taken whole
    double drift[2] = {};          // the camera's own drift in the base since then (degrees a second) ...
    double drifted[2] = {};        // ... and what it has made (degrees)
    Sent sent[2];
    Gain gain[2];
    double owed[2] = {};           // what the head's own turning has asked of the gimbal and no counts have been sent for yet (degrees)
    Sent asked[2];                 // the counts sent for it, in degrees: the turns that teach
    bool headKnown = false;
    double head[3] = {};           // the head's direction in the jet at the build before
    double learnFrom[2] = {-1e30, -1e30};  // nothing before this is learned from
    Stop stop[2];
    double budget[2] = {}, budgetAt = -1.0;
    Kept kept[kKept];
    int keptNext = 0, keptCount = 0;
    // The jet's frame as the head's target goes by: the last few (for its turn), a jump held off (kJumpHold).
    Rows steady[kSteadies];
    double steadyAt[kSteadies] = {};
    int steadyNext = 0, steadyCount = 0;
    bool jumping = false;
    double jumpAt = 0.0;
    double lastHeld = -1e30;       // the time counts last went while the game's rows stood still (a still deck)
    jetseat::Target target;
};
struct Out {
    bool noted = false;            // the base moved on with this build
    double lag[3] = {};            // the base off the jet: yaw, pitch, roll (degrees, the base's in the jet's frame)
    bool read = false;             // a reading at this build ...
    bool whole = false;            // ... taken whole
    double angle[2] = {};          // ... yaw and pitch in the base
    double error[2] = {};          // the reading less what the counts should show
    double command[2] = {};        // where the gimbal will stand with all that is sent, this build's too
    double want[2] = {};           // where the head wants it
    int counts[2] = {};
    bool learned[2] = {};
    bool stopped[2] = {};          // a limit (or the game deaf) found at this build
    bool jump = false;             // the jet's frame jumped: the one before kept for the target
    bool aim = false;              // the aim's own angle off the head known: ...
    double off = 0.0;              // ... degrees between the game's view and the head's, this build
    Why why = Why::kNoFrame;
};
// Everything afresh (a new seat, jet or life); the degrees a count kept as the start when they were borne out (the player's mouse setting is the same).
inline void Reset(Look& l) {
    const Gain was[2] = {l.gain[0], l.gain[1]};
    l = Look{};
    const double begun = seatmouse::Start(), start[2] = {kYawStart * begun, kPitchStart * begun};  // (a player's very slow mouse for vehicles: seatmouse.h)
    for (int a = 0; a < 2; ++a)
        GainBegin(l.gain[a], was[a].begun && was[a].sure ? was[a].perCount : start[a]);
    l.begun = true;
}

inline const Kept& Before(const Look& l, int back) { return l.kept[((l.keptNext - 1 - back) % kKept + kKept) % kKept]; }
inline int SteadyBack(const Look& l, int back) { return ((l.steadyNext - 1 - back) % kSteadies + kSteadies) % kSteadies; }

// The jet's frame for the head's target: this build's, or while it has jumped the one before (true: held off).
inline bool SteadyStep(Look& l, const Rows& jet, double at) {
    bool take = true;
    const int newest = SteadyBack(l, 0);
    if (l.steadyCount > 0 && at > l.steadyAt[newest] && at - l.steadyAt[newest] < kGap) {
        double w[3];
        TurnOf(l.steady[newest], jet, w);
        const double turn = Length(w) * 180.0 / kPi;
        const bool leapt = turn > kJumpDegrees && turn > kJumpRate * (at - l.steadyAt[newest]);
        if (leapt && !l.jumping)
            l.jumping = true, l.jumpAt = at;
        if (leapt && at - l.jumpAt < kJumpHold)
            take = false;
        else if (leapt)
            l.steadyCount = 0;  // (it stays there: the jet is there, its turn not known yet)
        if (l.jumping) {
            l.learnFrom[0] = l.learnFrom[1] = at + kJumpQuiet;
            l.jumping = !take;
        }
    } else {
        l.jumping = false;
        l.steadyCount = 0;
    }
    if (take) {
        l.steady[l.steadyNext] = jet;
        l.steadyAt[l.steadyNext] = at;
        l.steadyNext = (l.steadyNext + 1) % kSteadies;
        if (l.steadyCount < kSteadies)
            ++l.steadyCount;
    }
    return !take;
}

// Where the head looks (its yaw and pitch in the jet), in the base, when the counts of this build show: within the game's limits.
inline void WantStep(Look& l, double headYaw, double headPitch, double at, double* want) {
    const int newest = SteadyBack(l, 0);
    Rows ahead = l.steady[newest];
    int back = 0;
    while (back + 1 < l.steadyCount && l.steadyAt[newest] - l.steadyAt[SteadyBack(l, back)] < 0.04)
        ++back;
    const double over = l.steadyAt[newest] - l.steadyAt[SteadyBack(l, back)];
    if (back > 0 && over > 0.0) {
        // (the jet's turn over the last few builds, carried on: 30 degrees at most)
        double w[3];
        TurnOf(l.steady[SteadyBack(l, back)], l.steady[newest], w);
        const double size = Length(w), f = (kAhead + (at - l.steadyAt[newest])) / over, most = 30.0 * kPi / 180.0;
        for (double& x : w)
            x *= size * f > most ? most / size : f;
        ahead = Turned(ahead, w);
    }
    double head[3], world[3], inBase[3];
    Direction(headYaw, headPitch, head);
    OutOf(ahead, head, world);
    Base then = l.base;
    double yaw = 0.0, pitch = 0.0;
    const Rows baseThen = BaseStep(then, ahead, kAhead);
    Into(baseThen, world, inBase);
    Angles(inBase, yaw, pitch);
    if (l.headKnown && std::fabs(pitch) < jetseat::kOverhead) {
        // (What the head's own turn since the build before asks of each axis, the jet and the base the same.)
        double yawBefore = 0.0, pitchBefore = 0.0;
        OutOf(ahead, l.head, world);
        Into(baseThen, world, inBase);
        Angles(inBase, yawBefore, pitchBefore);
        l.owed[0] += Wrap(yaw - yawBefore);
        l.owed[1] += pitch - pitchBefore;
    }
    l.headKnown = true;
    for (int i = 0; i < 3; ++i)
        l.head[i] = head[i];
    // (The yaw goes on round behind, never swung across the back at 180; straight up or down it is anything: jetseat::TargetStep's own rules.)
    double y = yaw;
    if (l.target.have && std::fabs(pitch) > jetseat::kOverhead) {
        y = l.target.yaw;
    } else if (l.target.have) {
        y = l.target.yaw + Wrap(yaw - l.target.yaw);
        if (std::fabs(Wrap(y)) < jetseat::kBehind)
            y = Wrap(y);
    }
    l.target.have = true;
    l.target.yaw = static_cast<float>(y);
    want[0] = Clamp(y, -kYawMost, kYawMost);
    want[1] = Clamp(pitch, PitchLowAt(want[0]), kPitchUp);
}

// What a reading teaches on an axis: the turn made (now less was) against the counts shown between them. True when the game answered with nothing: a limit,
// or the game deaf to the mouse.
inline bool AnswerStep(Look& l, int a, const Kept& now, const Kept& was, double at, double dt, double error, bool& learned) {
    Gain& g = l.gain[a];
    const double low = a ? PitchLowAt(l.gimbal[0]) : -kYawMost, high = a ? kPitchUp : kYawMost;
    // Near a limit of the game's nothing is learned (behind, the pitch's lower one isn't well known).
    const double stands = now.angle[a] + l.drifted[a], will = l.gimbal[a] + g.perCount * (l.sent[a].total - now.shown[a]);
    const bool atLimit = stands > high - 6.0 || stands < low + 6.0 || will > high - 3.0 || will < low + 3.0 ||
                         (a && std::fabs(l.gimbal[0]) > 110.0 && stands < 3.0);
    if (atLimit)
        l.learnFrom[a] = std::fmax(l.learnFrom[a], at);
    if (at - was.at < kWindow || at - was.at > 2.0 * kWindow)
        return false;
    const double counts = now.shown[a] - was.shown[a], turn = now.angle[a] - was.angle[a], asked = std::fabs(counts * g.perCount);
    const bool none = std::fabs(turn) < kStopShare * asked;
    const bool heads = std::fabs(now.asked[a] - was.asked[a]) >= kLeastHead, gross = !g.sure && std::fabs(turn - counts * g.perCount) >= kGross;
    if (was.at >= l.learnFrom[a] && (heads || gross))
        learned = GainLearn(g, counts, turn, Clamp(dt / (kOverlap * kWindow), 0.0, 1.0) * (g.sure && std::fabs(error) > kKicked ? kKickedWeight : 1.0),
                            now.rate[a] + was.rate[a], !heads);
    if (!none || asked < (atLimit ? kStopAsked : kDeafAsked))
        return false;
    // The gimbal is where it reads, what was sent is lost, nothing goes past it for kStopHold.
    Stop& s = l.stop[a];
    s.have = true;
    s.way = counts * g.perCount > 0.0 ? 1 : -1;
    s.at = stands;
    s.until = at + kStopHold;
    s.yaw = l.gimbal[0];
    l.gimbal[a] = stands;
    Settle(l.sent[a]);
    l.learnFrom[a] = std::fmax(l.learnFrom[a], at);
    if (!g.sure && std::fabs(stands) < kYawMost + 8.0 && ((stands > high - 6.0 && s.way < 0) || (stands < low + 6.0 && s.way > 0))) {
        // (At the game's limit, pushed back inside it as the way held has it and nothing came: it is held the wrong way round, the way out was it pushing
        // into the limit. The other way round tried; the turns to come say.)
        GainTurn(g);
        s.have = false;
    } else if (!a && stands * s.way < -90.0) {
        // (Pushed on round the back from the far side and nothing came: it stands at the near side's limit, read a little past 180.)
        l.gimbal[0] += 360.0 * s.way;
        s.have = false;
    }
    return true;
}

// A build of the game's camera (in: LookStep's own input; only a fresh build does anything), the head's yaw and pitch in the jet (degrees, free).
inline Out Step(Look& l, const jetseat::LookIn& in, float headYaw, float headPitch) {
    Out o;
    if (!l.begun)
        Reset(l);
    if (!in.fresh || !in.frameRead || !std::isfinite(in.builtAt))
        return o;
    const double at = in.builtAt, dt = l.lastBuild < 0.0 || at <= l.lastBuild ? 0.0 : at - l.lastBuild;
    l.lastBuild = at;
    const Rows jet = RowsOf(in.jet), base = BaseStep(l.base, jet, dt);
    o.noted = true;
    {
        const double nose[3] = {-base.m[6], -base.m[7], -base.m[8]};
        double v[3], right[3], up[3];
        Into(jet, nose, v);
        Angles(v, o.lag[0], o.lag[1]);
        Into(jet, base.m, right);
        Into(jet, base.m + 3, up);
        o.lag[2] = std::atan2(-right[1], up[1]) * 180.0 / kPi;
    }
    o.jump = SteadyStep(l, jet, at);
    // The reading: the player's own camera at the seat, no scripted picture, the game's own rows of this build. A still deck's rows, not rebuilt because
    // nothing changed (jetseat::ReadRows), read as the last ones did once anything sent has had its time to show.
    const double shown[2] = {Shown(l.sent[0], at), Shown(l.sent[1], at)};
    const bool own = in.cameraKind == 1 && in.seated && !in.scripted;
    const bool rebuilt = in.rows == jetseat::Rows::kFresh, still = in.rows == jetseat::Rows::kHeld;
    const bool readable = own && (rebuilt || still) && std::isfinite(in.cameraYaw) && std::isfinite(in.cameraPitch);
    double view[3] = {};
    if (readable) {
        double inJet[3], head[3];
        Direction(in.cameraYaw, in.cameraPitch, inJet);
        OutOf(jet, inJet, view);
        Direction(headYaw, headPitch, head);
        o.off = Between(inJet, head);
        o.aim = std::isfinite(o.off);
        o.read = rebuilt || at - l.lastHeld > kShowDelay + kShowSpread + 0.05;
        if (!o.read)
            l.lastRead = at;  // (counts on their way on a still deck: no gap)
    }
    if (!own || at - l.lastRead > kGap)
        l.have = false;
    const bool sure = l.gain[0].sure && l.gain[1].sure;
    if (l.have)
        for (int a = 0; a < 2; ++a) {
            l.gimbal[a] += l.gain[a].perCount * (shown[a] - l.shownBefore[a]) + l.drift[a] * dt;
            l.drifted[a] += l.drift[a] * dt;
        }
    if (o.read) {
        double inBase[3];
        Into(base, view, inBase);
        Angles(inBase, o.angle[0], o.angle[1]);
        l.lastRead = at;
        if (!l.have) {
            l.have = true;
            o.whole = true;
            for (int a = 0; a < 2; ++a) {
                l.gimbal[a] = o.angle[a];
                Settle(l.sent[a]);
                l.learnFrom[a] = std::fmax(l.learnFrom[a], at + (sure ? 0.5 : 0.1));
                l.stop[a].have = false;
                l.drift[a] = l.drifted[a] = 0.0;
            }
            l.wholeAt = at;
            l.keptCount = 0;
            l.target = jetseat::Target{};
        } else {
            o.error[0] = Wrap(o.angle[0] - l.gimbal[0]);
            o.error[1] = o.angle[1] - l.gimbal[1];
            Kept k;
            k.at = at;
            const bool drifting = sure && at - l.wholeAt < kDriftFor;
            const double part = 1.0 - std::exp(-dt / (drifting ? 0.5 * kDriftTime : sure ? kFollow : kFollowFirst));
            for (int a = 0; a < 2; ++a) {
                k.rate[a] = dt > 0.0 ? std::fabs(shown[a] - l.shownBefore[a]) / dt : 0.0;
                k.asked[a] = Shown(l.asked[a], at);
                k.shown[a] = shown[a], k.angle[a] = l.gimbal[a] + o.error[a] - l.drifted[a];
                l.gimbal[a] += part * o.error[a];
                l.drift[a] *= std::exp(-dt / (drifting ? kDriftFades : kFollow));
                if (drifting)
                    l.drift[a] = Clamp(l.drift[a] + o.error[a] * std::fmin(dt, 0.05) / (kDriftTime * kDriftTime), -kDriftMost, kDriftMost);
            }
            l.kept[l.keptNext] = k;
            l.keptNext = (l.keptNext + 1) % kKept;
            if (l.keptCount < kKept)
                ++l.keptCount;
            int back = 0;
            while (back + 1 < l.keptCount && at - Before(l, back).at < kWindow)
                ++back;
            const Kept was = Before(l, back);
            for (int a = 0; a < 2; ++a)
                o.stopped[a] = AnswerStep(l, a, k, was, at, dt, o.error[a], o.learned[a]);
            if (o.stopped[0] || o.stopped[1])
                l.keptCount = 0;
        }
    }
    for (int a = 0; a < 2; ++a) {
        l.shownBefore[a] = Shown(l.sent[a], at);
        o.command[a] = l.gimbal[a] + l.gain[a].perCount * (l.sent[a].total - l.shownBefore[a]) + l.drift[a] * kAhead;
        o.want[a] = o.command[a];
    }
    if (std::isfinite(headYaw) && std::isfinite(headPitch) && l.steadyCount > 0)
        WantStep(l, headYaw, headPitch, at, o.want);
    // Which builds may send: the player's own camera at the seat, its rows the game's, no scripted picture, the game in front.
    o.why = in.cameraKind != 1 ? Why::kCamera : !in.seated ? Why::kAway : in.scripted ? Why::kScripted : !readable || !l.have ? Why::kRows
            : !in.allowed      ? Why::kNotAllowed
                               : Why::kThere;
    const bool may = o.why == Why::kThere && in.steer;
    const double since = l.budgetAt < 0.0 || at < l.budgetAt ? 1.0 : at - l.budgetAt;
    l.budgetAt = at;
    for (int a = 0; a < 2; ++a) {
        const Gain& g = l.gain[a];
        const double range = a ? kPitchUp - kPitchDown : 2.0 * kYawMost, most = kRangesASecond * range / std::fabs(g.perCount);
        l.budget[a] = Clamp(l.budget[a] + since * most, 0.0, 0.5 * most);
        Stop& s = l.stop[a];
        if (s.have) {
            // A stop: forgotten once the gimbal is past it, the head back inside it, or (the pitch's) the yaw elsewhere; else nothing past it, then a
            // probe's worth past it.
            const double edge = s.at + s.way * (at < s.until ? 0.0 : kStopProbe);
            if ((l.gimbal[a] - s.at) * s.way > 2.0 || (o.want[a] - s.at) * s.way < -1.0 || (a && std::fabs(l.gimbal[0] - s.yaw) > kStopYaw))
                s.have = false;
            else if ((o.want[a] - edge) * s.way > 0.0)
                o.want[a] = edge;
        }
        if (!may)
            continue;
        const double missing = o.want[a] - o.command[a];
        l.owed[a] = missing > 0.0 ? Clamp(l.owed[a], 0.0, missing) : Clamp(l.owed[a], missing, 0.0);
        double n = missing / g.perCount;
        if (!g.sure) {
            const double waiting = l.sent[a].total - l.shownBefore[a], probe = kProbe / std::fabs(g.perCount);
            n = Clamp(waiting + n, -probe, probe) - waiting;
        }
        const double cap = std::fmin(static_cast<double>(kMostCounts), std::floor(l.budget[a]));
        const int c = std::fabs(n) < kStart ? 0 : static_cast<int>(std::lround(Clamp(n, -cap, cap)));
        if (!c) {
            if (s.have && o.why == Why::kThere)
                o.why = Why::kStop;
            continue;
        }
        Send(l.sent[a], at, c);
        const double paid = l.owed[a] * c * g.perCount > 0.0 ? std::fmin(1.0, std::fabs(c * g.perCount / l.owed[a])) * l.owed[a] : 0.0;
        l.owed[a] -= paid;
        Send(l.asked[a], at, paid);
        l.budget[a] -= std::abs(c);
        o.counts[a] = c;
        o.command[a] += c * g.perCount;
        o.why = Why::kSent;
        if (still)
            l.lastHeld = at;
    }
    return o;
}

// ------------------------------------------------------------------ the second's sum ------------------------------------------------------------------

// The aim's angle off the head over a second (the log's line): its middle and its worst; and why no counts went, by builds.
struct Second {
    float off[256] = {};
    int count = 0;
    int why[static_cast<int>(Why::kCount)] = {};
};
inline void SecondAdd(Second& s, const Out& o) {
    if (o.aim && s.count < 256)
        s.off[s.count++] = static_cast<float>(o.off);
    ++s.why[static_cast<int>(o.why)];
}
inline bool SecondRead(Second& s, float& middle, float& worst) {
    middle = worst = 0.0f;
    if (!s.count)
        return false;
    for (int i = 1; i < s.count; ++i)  // (a hundred at most a second: put in order as they stand)
        for (int k = i; k > 0 && s.off[k - 1] > s.off[k]; --k) {
            const float t = s.off[k];
            s.off[k] = s.off[k - 1], s.off[k - 1] = t;
        }
    middle = s.off[s.count / 2], worst = s.off[s.count - 1];
    return true;
}
// What stood most in the way of the counts in a second with none sent; Why::kSent when some were.
inline Why SecondWhy(const Second& s) {
    if (s.why[static_cast<int>(Why::kSent)] > 0)
        return Why::kSent;
    int most = static_cast<int>(Why::kThere);
    for (int i = 0; i < static_cast<int>(Why::kCount); ++i)
        if (s.why[i] > s.why[most])
            most = i;
    return static_cast<Why>(most);
}

}  // namespace jetsteer
