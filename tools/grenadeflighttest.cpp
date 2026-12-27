// A grenade from the swing to the bang (src/grenadeflight.h, src/grenadereal.h as src/grenades.cpp runs them) and a thrown magazine's own swing
// (src/throwpeak.h in src/loose.cpp), without the game. PASS or FAIL with the numbers; the exit code is the number failed. SKIP: a file not there.
//   s1-s9    the let-go at the swing's peak: fingers opening early and late, both hands, 30, 72 and 144 pictures a second, a drop, a slipped wind-up,
//            no sensors, a hand lost, the word off
//   c1-c4    the power's curve, and the evening of 2026-12-22's throws by it (the M67's)
//   t1-t9    the one body led onto the game's own grenade: its step and way never a tenth off, where it ends, a bounce, one missed, a bad reading
//   r1-r7    the game's own found: a made-up client world, and both images' own code
//   l1-l5    a thrown magazine and gun: the swing's own speed, a hand that stopped, a hand on its way back, the word off
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../src/grenade.h"
#include "../src/grenadedraw.h"
#include "../src/grenadereal.h"
#include "../src/gunbodies.h"
#include "../src/loose.h"
#include "../src/throwpeak.h"

namespace {
namespace gf = grenadeflight;
int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[900];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
constexpr float kPi = 3.14159265f;
float Len(const float* v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
float Degrees(const float* a, const float* b) {
    const float l = Len(a) * Len(b);
    return l > 1e-9f ? std::acos(std::clamp((a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / l, -1.0f, 1.0f)) * 180.0f / kPi : 0.0f;
}

// ---- A swing: the hand's speed a half sine over `long`, its way turning from up to ahead and down as an arm's does; before it, a wind-up back. ----
struct Swing {
    float peak = 4.0f, seconds = 0.30f;  // m/s, s
    float back = 0.0f;                   // m/s: a wind-up back before it (0 none), over 0.25 s
    float turn = 70.0f;                  // degrees the way turns through over the swing
    void At(float t, float v[3]) const {  // t from its peak
        v[0] = v[1] = v[2] = 0.0f;
        const float half = seconds * 0.5f;
        if (t >= -half && t <= half) {
            const float s = peak * std::cos(kPi * t / seconds), a = (20.0f - turn * t / seconds) * kPi / 180.0f;
            v[1] = s * std::sin(a), v[2] = -s * std::cos(a);
        } else if (t < -half && t > -half - 0.25f && back > 0.0f) {
            v[2] = back * std::sin(kPi * (-half - t) / 0.25f);
        } else if (t > half && t < half + 0.2f) {
            v[2] = 0.5f * std::sin(kPi * (t - half) / 0.2f);  // (the arm coming back a little)
        }
    }
};
struct Thrown {
    grenade::Result r;
    float at = 0.0f;  // s from the peak it left the hand
};
// That swing by a hand holding an M67 with its pin out, its fingers open from `opens` s after the peak on.
Thrown Throw(const grenade::Settings& s, const Swing& w, float opens, float fps, int hand, bool sensed = true, float lostFrom = 1e9f, float phase = 0.0f) {
    grenade::State st;
    grenade::Frame f;
    f.dt = 1.0f / fps;
    f.awake = f.body = f.head = true;
    f.count = 2;
    f.neck[1] = 1.4f;
    f.headPose[0] = f.headPose[5] = f.headPose[10] = 1.0f;
    f.headPose[7] = 1.6f;
    for (int k = 0; k < 2; ++k) {
        grenade::Hand& h = f.hand[k];
        h.tracked = h.read = h.own = h.empty = true;
        h.pose[0] = h.pose[5] = h.pose[10] = 1.0f;
        h.pose[3] = k ? 0.3f : -0.3f, h.pose[7] = 1.5f;
        h.sensed = sensed;
    }
    st.holding = st.armed = true;
    st.side = hand;
    st.gripArmed[0] = st.gripArmed[1] = false;
    Thrown out;
    for (float t = -0.7f + phase / fps; t < 0.6f; t += f.dt) {
        grenade::Hand& h = f.hand[hand];
        // (The way since the last frame, in small steps.)
        for (int k = 0; k < 16; ++k) {
            float v[3];
            w.At(t - f.dt + f.dt * (static_cast<float>(k) + 0.5f) / 16.0f, v);
            for (int i = 0; i < 3; ++i)
                h.pose[i * 4 + 3] += v[i] * f.dt / 16.0f;
        }
        w.At(t, h.velocity);
        h.squeeze = t >= opens - 1e-5f ? 0.1f : 1.0f;
        h.tracked = t < lostFrom;
        h.sensed = sensed && h.tracked;
        const grenade::Result r = grenade::Update(s, f, st);
        if (r.event != grenade::Event::kNone) {
            out.r = r, out.at = t;
            return out;
        }
    }
    return out;
}
// The fastest 80 ms of the swing (what the peak's window can read at the most), and its way at the peak.
float Fastest(const Swing& w, float window = 0.08f) {
    float v[3] = {};
    for (int k = 0; k < 64; ++k) {
        float one[3];
        w.At(-window * 0.5f + window * (static_cast<float>(k) + 0.5f) / 64.0f, one);
        for (int i = 0; i < 3; ++i)
            v[i] += one[i] / 64.0f;
    }
    return Len(v);
}
grenade::Settings New() {
    grenade::Settings s = grenade::Parse(nullptr, 0);
    s.on = s.steer = true;
    return s;
}
grenade::Settings Old() {
    grenade::Settings s = New();
    s.peak = s.curve = s.one = false;
    return s;
}

void LetGo() {
    using grenade::Event;
    const float rates[3] = {30.0f, 72.0f, 144.0f};
    const char on[] = "grenades 1\npeak 0\ncurve 0\noneflight 0\n";
    const grenade::Settings none = grenade::Parse(nullptr, 0), off = grenade::Parse(on, sizeof(on) - 1);
    Report("s0", "on with no line; each word puts its old way back", none.peak && none.curve && none.one && !off.peak && !off.curve && !off.one, "%d%d%d %d%d%d", none.peak,
           none.curve, none.one, off.peak, off.curve, off.one);
    // Fingers opening 40 ms early to 90 ms late.
    float worst = 1e9f, oldWorst = 1e9f, longest = 0.0f, way = 0.0f, oldWay = 0.0f;
    int n = 0, threw = 0;
    for (float fps : rates)
        for (int hand = 0; hand < 2; ++hand)
            for (float opens = -0.04f; opens <= 0.0901f; opens += 0.01f)
                for (float phase = 0.0f; phase < 1.0f; phase += 0.25f) {
                    const Swing w;
                    const Thrown a = Throw(New(), w, opens, fps, hand, true, 1e9f, phase), b = Throw(Old(), w, opens, fps, hand, true, 1e9f, phase);
                    float peakWay[3];
                    w.At(0.0f, peakWay);
                    ++n;
                    threw += a.r.event == Event::kThrown && a.r.side == hand;
                    worst = std::min(worst, a.r.peakSpeed / Fastest(w));
                    oldWorst = std::min(oldWorst, b.r.speed / Fastest(w));
                    longest = std::max(longest, a.r.waited);
                    way = std::max(way, Degrees(a.r.velocity, peakWay));
                    oldWay = std::max(oldWay, Degrees(b.r.velocity, peakWay));
                }
    Report("s1", "fingers opening 40 ms early to 90 ms late, 30/72/144 a second, both hands: every one at 90 % of the swing's fastest or more, within 16 degrees of its peak's way",
           threw == n && worst >= 0.90f && way <= 16.0f, "%d of %d thrown, the least %.0f %% (as before %.0f %%), %.0f degrees off at most (as before %.0f), %.0f ms in the hand past the opening at most",
           threw, n, worst * 100.0f, oldWorst * 100.0f, way, oldWay, longest * 1000.0f);
    // The same arm, the same throw: how fast the grenade leaves whenever the fingers open round the peak, a full throw's swing and a lob's.
    for (int lob = 0; lob < 2; ++lob) {
        Swing w;
        w.peak = lob ? 2.85f : 4.3f, w.seconds = lob ? 0.42f : 0.30f;
        float slowest = 1e9f, fastest = 0.0f, oldSlowest = 1e9f, oldFastest = 0.0f;
        for (float fps : rates)
            for (int hand = 0; hand < 2; ++hand)
                for (float opens = -0.05f; opens <= 0.0801f; opens += 0.01f)
                    for (float phase = 0.0f; phase < 1.0f; phase += 0.25f)
                        for (int old = 0; old < 2; ++old) {
                            grenade::Settings s = old ? Old() : New();
                            s.strength = 4.0f, s.ratio = 0.6f, s.most = 25.0f;
                            const Thrown a = Throw(s, w, opens, fps, hand, true, 1e9f, phase);
                            grenade::LaunchIn in;
                            std::memcpy(in.velocity, a.r.velocity, sizeof(in.velocity));
                            in.thrown = a.r.event == Event::kThrown;
                            in.gameStart = 0.0f;
                            const float went = grenade::MakeLaunch(s, in).written;
                            (old ? oldSlowest : slowest) = std::min(old ? oldSlowest : slowest, went);
                            (old ? oldFastest : fastest) = std::max(old ? oldFastest : fastest, went);
                        }
        Report(lob ? "s1c" : "s1b", lob ? "one lob's swing, the fingers opening 50 ms early to 80 ms late: 10 or 11 m/s, within a tenth" : "one full swing, the fingers opening 50 ms early to 80 ms late: the same throw within a tenth",
               slowest >= 0.9f * fastest && slowest >= (lob ? 9.7f : 22.0f) && fastest <= (lob ? 11.5f : 25.01f), "%.1f to %.1f m/s (as before %.1f to %.1f)", slowest, fastest, oldSlowest, oldFastest);
    }
    // Fingers open far too early: never longer than 120 ms and a frame, still more than before.
    bool held = true;
    float most = 0.0f, least = 1e9f;
    for (float fps : rates)
        for (float opens = -0.12f; opens < -0.04f; opens += 0.02f) {
            const Thrown a = Throw(New(), Swing{}, opens, fps, 1), b = Throw(Old(), Swing{}, opens, fps, 1);
            most = std::max(most, a.r.waited - 1.0f / fps);
            least = std::min(least, a.r.speed / std::max(b.r.speed, 0.1f));
            held = held && a.r.event != Event::kNone;
        }
    Report("s2", "opening 50 to 120 ms before the peak: kept in the hand 120 ms and a frame at the most, and never slower than before", held && most <= 0.1205f && least >= 0.999f,
           "%.0f ms, %.2f of the old at least", most * 1000.0f, least);
    // A drop: the very same as before, the same frame.
    int same = 0, drops = 0;
    for (float fps : rates)
        for (int hand = 0; hand < 2; ++hand)
            for (float peak : {0.0f, 0.3f, 0.6f, 0.9f}) {
                Swing w;
                w.peak = peak, w.seconds = 0.6f;
                for (float opens : {-0.1f, 0.05f, 0.15f}) {
                    const Thrown a = Throw(New(), w, opens, fps, hand), b = Throw(Old(), w, opens, fps, hand);
                    ++drops;
                    same += a.r.event == Event::kDropped && a.r.speed == b.r.speed && a.at == b.at && std::memcmp(a.r.velocity, b.r.velocity, 12) == 0;
                }
            }
    Report("s3", "a hand at rest or slow (under 1 m/s) lets go in the same frame, as slow as it is: a drop as before", same == drops, "%d of %d", same, drops);
    // "throwspeed" says what's a throw for a hand still speeding up too: its soft tosses are a share of it.
    int soft = 0, fell = 0, tries = 0;
    for (float fps : {72.0f, 144.0f})
        for (float peak : {1.4f, 1.5f, 1.6f}) {
            Swing w;
            w.peak = peak, w.seconds = 0.5f;
            grenade::Settings high = New();
            high.throwSpeed = 3.0f;
            ++tries;
            soft += Throw(New(), w, -0.06f, fps, 1).r.event == Event::kThrown;
            fell += Throw(high, w, -0.06f, fps, 1).r.event == Event::kDropped;
        }
    Report("s3b", "1.4 to 1.6 m/s still speeding up: a soft toss, and with \"throwspeed 3\" the drop that word asks for", soft == tries && fell == tries, "%d and %d of %d", soft, fell, tries);
    // A slipped wind-up: the fingers open while the hand is still going back.
    int forward = 0, slips = 0;
    float slow = 1e9f;
    for (float fps : rates)
        for (float opens = -0.20f; opens <= -0.151f; opens += 0.01f) {
            Swing w;
            w.back = 2.2f, w.seconds = 0.26f;
            const Thrown a = Throw(New(), w, opens, fps, 0);
            ++slips;
            forward += a.r.event != Event::kNone && a.r.velocity[2] < 0.0f;
            slow = std::min(slow, -a.r.velocity[2]);
            if (a.r.velocity[2] >= 0.0f)
                std::printf("     (%.0f a second, open at %.0f ms: it left at %.0f ms, %.2f m/s back, %.0f ms after)\n", fps, opens * 1000.0f, a.at * 1000.0f, a.r.velocity[2], a.r.waited * 1000.0f);
        }
    Report("s4", "fingers slipping open while the hand still winds up: never backwards", forward == slips, "%d of %d forward, %.2f m/s at the least", forward, slips, slow);
    {
        Swing w;
        w.peak = 0.0f, w.back = 3.0f, w.seconds = 0.0f;  // (nothing but a throw back over the shoulder)
        const Thrown a = Throw(New(), w, -0.14f, 72.0f, 1);
        Report("s5", "a throw meant back over the shoulder goes back", a.r.event == Event::kThrown && a.r.velocity[2] > 1.8f, "%.2f m/s back", a.r.velocity[2]);
    }
    {
        const Thrown a = Throw(New(), Swing{}, 0.0f, 72.0f, 1, false);
        Report("s6", "no sensors: by the steps between the places, alike", a.r.event == Event::kThrown && a.r.peakSpeed > 0.9f * Fastest(Swing{}) && !a.r.sensedVelocity,
               "%.2f of %.2f m/s", a.r.peakSpeed, Fastest(Swing{}));
    }
    {
        const Thrown a = Throw(New(), Swing{}, -0.03f, 72.0f, 1, true, 0.0f);
        Report("s7", "the hand lost from sight while it's waited for: thrown at once with what was seen", a.r.event == Event::kThrown && a.at < 0.02f, "%.0f ms after the peak, %.2f m/s",
               a.at * 1000.0f, a.r.speed);
    }
    {
        int alike = 0, all = 0;
        for (float fps : rates)
            for (float opens = -0.1f; opens <= 0.1f; opens += 0.02f) {
                grenade::Settings plain;
                plain.on = plain.steer = true;
                const Thrown a = Throw(Old(), Swing{}, opens, fps, 0), b = Throw(plain, Swing{}, opens, fps, 0);
                ++all;
                alike += a.at == b.at && a.r.speed == b.r.speed && a.r.waited == 0.0f && a.r.event == b.r.event;
            }
        Report("s8", "\"peak 0\": as it was, frame for frame", alike == all, "%d of %d", alike, all);
    }
    {
        gf::Trace t;
        char line[900] = "";
        bool said = false;
        int after = 0;
        for (int k = 0; k < 120; ++k) {
            const float v[3] = {0.0f, 0.0f, -static_cast<float>(k) * 0.02f};
            t.Tick(1.0f / 144.0f);
            t.Add(1, v);
            if (k == 60)
                t.LetGo(1, 0.02f, v);
            if (!said && t.Line(line, sizeof(line)))
                said = true, after = k - 60;
        }
        const std::string s = line;
        const bool ok = said && after >= 28 && after <= 30 && s.find("-1") == 0 && std::count(s.begin(), s.end(), ' ') >= 40 && s.size() < 700 && !t.Line(line, sizeof(line));
        Report("s9", "the hand's speed every frame round the let-go: one line, 0.2 s after it", ok, "%d frames after: %.80s ...", after, s.c_str());
    }
}

// The hand's speeds in the logs of 2026-12-22 (the old measure), what they went at, and what they're to go at now.
void Curve() {
    bool up = true, smooth = true, most = true;
    float knock = 0.0f;
    for (float x = 0.0f; x < 6.0f; x += 0.005f) {
        const float a = gf::Power(x), b = gf::Power(x + 0.005f), c = gf::Power(x + 0.01f);
        up = up && b >= a - 1e-5f;
        most = most && b <= gf::kMost + 1e-4f;
        smooth = smooth && b - a < 0.15f;
        if (b < gf::kMost - 0.3f)
            knock = std::max(knock, std::fabs(c - 2.0f * b + a) / (0.005f * 0.005f));
    }
    Report("c1", "the curve rises all the way, with no step and no corner, to 25 m/s at the most", up && most && smooth, "its sharpest bend %.0f m/s per (m/s)^2", knock);
    // The same swings replayed: scaled so that the old measure reads what the log said, the fingers opening 20 ms before the peak (what the logs' "ended
    // 0.000 s before" says at the least), a full throw's swing 0.30 s, a lob's 0.42 s.
    struct Row {
        float hand, low, high;
        float seconds;
    };
    const Row full[] = {{3.38f, 22.0f, 25.0f, 0.30f}, {3.61f, 24.0f, 25.0f, 0.30f}, {3.80f, 24.0f, 25.0f, 0.30f}, {3.86f, 24.0f, 25.0f, 0.30f}, {4.01f, 24.0f, 25.0f, 0.30f}, {5.37f, 25.0f, 25.0f, 0.30f}};
    const Row lobs[] = {{2.32f, 9.0f, 11.3f, 0.42f}, {2.34f, 9.0f, 11.3f, 0.42f}, {2.40f, 9.9f, 11.5f, 0.42f}, {2.61f, 9.9f, 12.0f, 0.42f}, {2.65f, 9.9f, 12.0f, 0.42f}};
    // (Slower than a throw: at 30 a second the opening may be seen after the peak itself, and it's a drop as before.)
    const Row soft[] = {{1.35f, 4.5f, 7.5f, 0.45f}, {1.57f, 5.5f, 8.0f, 0.45f}, {1.74f, 6.0f, 9.0f, 0.45f}, {1.94f, 7.0f, 9.5f, 0.45f}, {2.05f, 8.0f, 10.0f, 0.45f}};
    const auto run = [](const Row* rows, int count, std::string& said) {
        int right = 0;
        for (int k = 0; k < count; ++k)
            for (float fps : {30.0f, 72.0f, 144.0f})
                for (int hand = 0; hand < 2; ++hand) {
                    Swing w;
                    w.seconds = rows[k].seconds;
                    float peak = rows[k].hand;
                    for (int it = 0; it < 6; ++it) {  // (the swing that measures so by the old way)
                        w.peak = peak;
                        const float got = Throw(Old(), w, -0.02f, 144.0f, hand).r.speed;
                        peak *= rows[k].hand / std::max(got, 0.1f);
                    }
                    w.peak = peak;
                    const Thrown t = Throw(New(), w, -0.02f, fps, hand);
                    grenade::LaunchIn in;
                    std::memcpy(in.velocity, t.r.velocity, sizeof(in.velocity));
                    in.thrown = t.r.event == grenade::Event::kThrown;
                    in.gameStart = 0.0f;
                    const grenade::Launch l = grenade::MakeLaunch(New(), in);
                    // (30 a second: the opening is seen up to a frame late, so more of the swing is before it.)
                    const bool ok = (fps < 60.0f && rows[k].hand < 1.8f && !in.thrown) || l.ok && l.written >= rows[k].low - 0.01f && l.written <= std::min(rows[k].high * (fps < 60.0f ? 1.15f : 1.0f), 25.0f) + 0.01f;
                    right += ok;
                    if (!ok || (fps == 72.0f && hand == 0)) {
                        char one[64];
                        std::snprintf(one, sizeof(one), "%s%.2f: %.1f%s", said.empty() ? "" : ", ", rows[k].hand, l.written, ok ? "" : fps < 60.0f ? " (! at 30)" : fps > 100.0f ? " (! at 144)" : " (!)");
                        said += one;
                    }
                }
        return right == count * 6;
    };
    std::string a, b, c;
    const bool fa = run(full, 6, a), fb = run(lobs, 5, b), fc = run(soft, 5, c);
    Report("c2", "his full throws of 2026-12-22 replayed keep what he liked: 22 to 25 m/s", fa, "%s", a.c_str());
    Report("c3", "his lobs come to 10 or 11 m/s (they went at 15.6 to 17.7)", fb, "%s", b.c_str());
    Report("c4", "the slow ones still speeding up as the fingers open: a soft toss, no drop at his feet", fc, "%s", c.c_str());
    grenade::Settings file = New();
    file.strength = 4.0f, file.ratio = 0.6f, file.most = 25.0f;
    grenade::LaunchIn in;
    in.velocity[2] = 2.5f, in.gameStart = 0.0f;
    const float with = grenade::MakeLaunch(file, in).written, without = grenade::MakeLaunch(New(), in).written;
    file.curve = false;
    const float old = grenade::MakeLaunch(file, in).written;
    in.thrown = false;
    const float drop = grenade::MakeLaunch(New(), in).written;
    Report("c5", "strength, ratio and most in the file say nothing with the curve (never both); \"curve 0\": as before; a drop as slow as the hand",
           with == without && std::fabs(old - 2.5f * 4.0f / 0.6f) < 0.01f && std::fabs(drop - 2.5f) < 1e-3f, "%.2f = %.2f, the old %.2f, a drop %.2f m/s", with, without, old, drop);
}

// ---- The one body ----
// The game's own grenade: its flight by the game's step (30 a second between its ticks, drawn between them), `late` s behind ours and `aside` off it; ours
// a grenadedraw copy as grenades.cpp flies it, bounced on the floor by its own sweep's answer, led by StepTether.
struct Ride {
    float step = 0.0f, way = 0.0f;       // the most its step and its way changed from its own flight's in a frame (a share; degrees), away from bounces
    float settled = -1.0f;               // s after the game's own was first seen till within 6 cm (a grenade's own size) + a frame's reading
    float end = 0.0f, over = 0.0f;       // m apart at the end; m under the floor at the most
    int turns = 0;
    bool lost = false;
};
struct Kind {
    float gravity = -9.81f, bounce = 0.3f, rest = 0.5f, radius = 0.032f;
};
Ride Fly(float speed, float up, float late, float aside, float fps, bool rough, bool floor, bool ourBounceMissed = false, float seconds = 3.2f, Kind kind = Kind{}) {
    using grenadedraw::Copy;
    Ride out;
    const float gravity = kind.gravity, k = kind.bounce;
    const auto start = [&](Copy& c, float x) {
        float body[12] = {1, 0, 0, x, 0, 1, 0, 1.6f, 0, 0, 1, 0};
        const float centre[3] = {}, spin[3] = {5.0f, 0.0f, 0.0f}, v[3] = {0.0f, speed * std::sin(up), speed * std::cos(up)};
        grenadedraw::StartCopy(c, body, centre, kind.radius, v, spin, gravity, 0.0f);
    };
    Copy ours, game;
    start(ours, 0.0f), start(game, aside);
    // Bounces the copy on the floor at y 0 where its path to t meets it.
    const auto bounce = [&](Copy& c, float t) {
        for (int guard = 0; guard < 4 && !c.flight.resting; ++guard) {
            float p[3], v[3];
            grenadedraw::CopyAt(c, t, nullptr, p, v);
            if (p[1] > c.radius - 1e-4f || v[1] >= 0.0f)
                return;
            float a = c.flight.since, b = t;
            for (int i = 0; i < 40; ++i) {
                const float m = 0.5f * (a + b);
                grenadedraw::CopyAt(c, m, nullptr, p, v);
                (p[1] > c.radius && !(m - c.flight.since < 1e-4f) ? a : p[1] > c.radius ? a : b) = m;
            }
            grenadedraw::CopyAt(c, b, nullptr, p, nullptr);
            const float at[3] = {p[0], 0.0f, p[2]}, n[3] = {0, 1, 0};
            if (!grenadedraw::Bounce(c, b, at, n, k, kind.rest))
                return;
        }
    };
    gf::Tether e;
    const float dt = 1.0f / fps, found = 0.33f;
    float last[3] = {}, lastV[3] = {};
    bool haveLast = false;
    unsigned seed = 7u;
    int quiet = 0, before = 0;
    for (float t = dt; t < seconds; t += dt) {
        if (floor && !ourBounceMissed)
            bounce(ours, t);
        const float gt = std::max(t - late, 0.0f);
        if (floor)
            bounce(game, gt);
        const int bounces = ours.flight.bounces + game.flight.bounces;
        float p[3], v[3];
        grenadedraw::CopyAt(ours, t, nullptr, p, v);
        if (t >= found) {
            seed = seed * 1103515245u + 12345u;
            // (rough: the reading may be of the frame before, as the game's own thread is ahead or not.)
            const float back = rough && (seed >> 16) % 3u == 0u ? dt : 0.0f;
            float real[3];
            grenadedraw::CopyAt(game, std::max(gt - back, game.flight.since), nullptr, real, nullptr);
            const gf::Led l = gf::StepTether(e, dt, p, v, real);
            out.lost = out.lost || l.lost;
            for (int i = 0; i < 3; ++i)
                ours.flight.point[i] += l.move[i];
            if (l.turn) {
                ++out.turns;
                grenadedraw::CopyAt(ours, t, nullptr, p, nullptr);
                std::memcpy(ours.flight.point, p, sizeof(p));
                std::memcpy(ours.flight.velocity, l.speed, sizeof(l.speed));
                ours.flight.since = t;
                ours.flight.resting = l.rests;
            }
            grenadedraw::CopyAt(ours, t, nullptr, p, v);
            float g[3];
            grenadedraw::CopyAt(game, gt, nullptr, g, nullptr);
            const float d[3] = {g[0] - p[0], g[1] - p[1], g[2] - p[2]};
            out.end = Len(d);
            if (out.end < 0.06f + (rough ? Len(v) * dt * 0.5f : 0.0f)) {
                if (out.settled < 0.0f)
                    out.settled = t - found;
            } else if (Len(v) > 1.0f) {
                out.settled = -1.0f;
            }
        }
        if (haveLast) {
            // (Its step against its own flight's: the mean of its speed then and now, over the frame.)
            float step[3], own[3];
            for (int i = 0; i < 3; ++i)
                step[i] = (p[i] - last[i]) / dt, own[i] = 0.5f * (lastV[i] + v[i]);
            quiet = bounces == before && !out.turns ? quiet + 1 : 0;
            before = bounces;
            if (quiet > 2 && Len(own) > 2.0f) {
                const float d[3] = {step[0] - own[0], step[1] - own[1], step[2] - own[2]};
                out.step = std::max(out.step, Len(d) / Len(own));
                out.way = std::max(out.way, Degrees(step, own));
            }
        }
        out.over = std::max(out.over, floor ? kind.radius - p[1] : 0.0f);
        std::memcpy(last, p, sizeof(p)), std::memcpy(lastV, v, sizeof(v));
        haveLast = true;
    }
    return out;
}
void Body() {
    Ride worst;
    float slowest = 0.0f;
    int n = 0, settled = 0, lost = 0;
    for (float fps : {30.0f, 72.0f, 144.0f})
        for (float speed : {3.0f, 6.0f, 10.0f, 16.0f, 22.0f, 25.0f})
            for (float late : {-0.014f, 0.0f, 0.014f, 0.03f})
                for (float aside : {0.0f, 0.06f})
                    for (int rough = 0; rough < 2; ++rough) {
                        const Ride r = Fly(speed, 0.5f, late, aside, fps, rough != 0, false, false, 1.6f);
                        ++n;
                        lost += r.lost;
                        settled += r.settled >= 0.0f;
                        if (r.settled < 0.0f || r.step >= 0.1f)
                            std::printf("     (%.0f a second, %.0f m/s, %.0f ms, %.0f cm, rough %d: %.1f %%, %.1f cm at its end)\n", fps, speed, late * 1000.0f, aside * 100.0f, rough, r.step * 100.0f, r.end * 100.0f);
                        slowest = std::max(slowest, r.settled);
                        worst.step = std::max(worst.step, r.step), worst.way = std::max(worst.way, r.way), worst.end = std::max(worst.end, r.end);
                    }
    Report("t1", "led onto the game's own, 3 to 25 m/s, 30/72/144 a second, up to 30 ms and 6 cm off, its reading a frame old now and then: step and way under a tenth off",
           worst.step < 0.10f && worst.way < 5.8f && !lost, "%d rides: %.1f %% of its step, %.1f degrees at the most", n, worst.step * 100.0f, worst.way);
    Report("t2", "... and within a grenade's own size of it before it lands", settled == n, "%d of %d, the slowest %.2f s after the game's own was first seen", settled, n, slowest);
    {
        const Ride r = Fly(12.0f, 0.5f, 0.0f, 0.0f, 72.0f, false, false, false, 1.2f);
        Report("t3", "the game's own right on ours: nothing moved", r.step < 0.004f && r.end < 0.002f, "%.2f %%, %.1f mm", r.step * 100.0f, r.end * 1000.0f);
    }
    float end = 0.0f, over = 0.0f;
    int turned = 0, rides = 0;
    for (float fps : {30.0f, 72.0f, 144.0f})
        for (float speed : {3.0f, 8.0f, 14.0f, 22.0f})
            for (float late : {-0.014f, 0.02f}) {
                const Ride r = Fly(speed, 0.35f, late, 0.03f, fps, true, true, false, 3.6f);
                end = std::max(end, r.end), over = std::max(over, r.over), turned += r.turns, ++rides;
            }
    Report("t4", "it lands, bounces and lies where the game's own does, never in the floor", end < 0.05f && over < 0.012f, "%d rides: %.1f cm apart at the end at most, %.1f mm under the floor at most, %d turned",
           rides, end * 100.0f, over * 1000.0f, turned);
    {
        // The game's own bounces where ours met nothing (a sweep lost, a thing the sweeps pass by): ours takes the game's way.
        const Ride r = Fly(10.0f, 0.2f, 0.0f, 0.0f, 72.0f, false, true, true, 3.6f);
        Report("t5", "the game's own bounced where ours flew on: ours takes its way, and lies with it", r.turns >= 1 && r.end < 0.05f && !r.lost, "%d turns, %.1f cm apart at the end", r.turns, r.end * 100.0f);
    }
    {
        // Another grenade's data (made up, as the RGO's might be: heavier fall, livelier bounce, a bigger body): the same.
        const Kind other{-14.0f, 0.45f, 0.8f, 0.036f};
        Ride most;
        int lostToo = 0, all = 0;
        for (float fps : {30.0f, 72.0f, 144.0f})
            for (float speed : {3.0f, 10.0f, 25.0f}) {
                const Ride a = Fly(speed, 0.5f, 0.02f, 0.05f, fps, true, false, false, 1.6f, other), b = Fly(speed, 0.35f, 0.02f, 0.03f, fps, true, true, false, 3.6f, other);
                most.step = std::max(most.step, a.step), most.way = std::max(most.way, a.way), most.end = std::max(most.end, b.end), most.over = std::max(most.over, b.over);
                lostToo += a.lost || b.lost, ++all;
            }
        Report("t7", "a grenade of other numbers (14 m/s/s, a bounce of 0.45, 3.6 cm): led and laid down as well", most.step < 0.10f && most.way < 5.8f && most.end < 0.05f && most.over < 0.012f && !lostToo,
               "%d rides: %.1f %% of its step, %.1f degrees, %.1f cm apart at the end, %.1f mm under the floor at the most", all, most.step * 100.0f, most.way, most.end * 100.0f, most.over * 1000.0f);
    }
    {
        // How long a wider gap takes (nothing but its limit, a tenth of its step, holds it back): said, for the game's own measured gap to be set beside it.
        std::string said;
        bool kept = true;
        for (float gap : {0.1f, 0.3f, 0.6f, 1.0f}) {
            const Ride r = Fly(10.0f, 0.5f, 0.0f, gap, 72.0f, false, false, false, 2.4f);
            kept = kept && r.step < 0.10f && r.settled >= 0.0f;
            char one[48];
            std::snprintf(one, sizeof(one), "%s%.1f m: %.2f s", said.empty() ? "" : ", ", gap, r.settled);
            said += one;
        }
        Report("t8", "a wider gap at 10 m/s: longer, never faster than a tenth", kept, "%s", said.c_str());
    }
    {
        // Looked through a magnified sight, whose picture has nothing of ours: given back once ours is on it, or after a second.
        gf::Tether e;
        const bool none = gf::GivesToSight(e, true);
        e.on = true, e.gapNow = 0.2f, e.t = 0.3f;
        const bool off = gf::GivesToSight(e, true);
        e.gapNow = 0.02f;
        const bool on = gf::GivesToSight(e, true), unlooked = gf::GivesToSight(e, false);
        e.gapNow = 0.2f, e.t = 1.1f;
        Report("t9", "a magnified sight looked through: the game's own given back once ours is on it, or a second after it was found; else never", !none && !off && on && !unlooked && gf::GivesToSight(e, true), "%d%d%d%d", none, off, on, unlooked);
    }
    {
        gf::Tether e;
        const float p[3] = {0, 0, 0}, v[3] = {0, 0, 10}, away[3] = {0, 0, 9}, bad[3] = {NAN, 0, 0};
        const bool lostNow = gf::StepTether(e, 0.014f, p, v, away).lost;
        const gf::Led none = gf::StepTether(e, 0.014f, p, v, bad);
        Report("t6", "9 m apart: not this flight, the game's own shown again; a number not finite moves nothing", lostNow && !none.lost && !none.turn && none.move[2] == 0.0f, "%d", lostNow);
    }
}

// ---- The game's own, found ----
struct Fake {
    std::map<uint32_t, uint8_t> at;
    void Put(uint32_t a, const void* p, size_t n) {
        for (size_t i = 0; i < n; ++i)
            at[a + static_cast<uint32_t>(i)] = static_cast<const uint8_t*>(p)[i];
    }
    void U(uint32_t a, uint32_t v) { Put(a, &v, 4); }
    void F(uint32_t a, float v) { Put(a, &v, 4); }
    bool operator()(uint32_t a, void* out, size_t n) const {
        for (size_t i = 0; i < n; ++i) {
            const auto it = at.find(a + static_cast<uint32_t>(i));
            if (it == at.end())
                return false;
            static_cast<uint8_t*>(out)[i] = it->second;
        }
        return true;
    }
};
constexpr uint32_t kWorldAt = 0x1000, kWorldVt = 0x2000, kWorld = 0x10000, kListsAt = 0x20000, kData = 0x30000;
void Class(Fake& m, uint32_t vt, uint32_t meshAt, uint32_t placeAt) {
    uint8_t mesh[27] = {0xF3, 0x0F, 0x10, 0x41, 0x64, 0x0F, 0x2E, 0x05, 0x10, 0xA5, 0x06, 0x02, 0x9F, 0xF6, 0xC4, 0x44, 0x7B, 0x03, 0x33, 0xC0, 0xC3, 0x8B, 0x81};
    uint8_t place[7] = {0x8D, 0x81, 0, 0, 0, 0, 0xC3};
    std::memcpy(mesh + 23, &meshAt, 4), std::memcpy(place + 2, &placeAt, 4);
    m.U(vt + 0xBC, vt + 0x400), m.U(vt + 0x110, vt + 0x440);
    m.Put(vt + 0x400, mesh, sizeof(mesh)), m.Put(vt + 0x440, place, sizeof(place));
}
void Entity(Fake& m, uint32_t e, uint32_t vt, uint32_t data, uint32_t meshAt, uint32_t mesh, uint32_t placeAt, float x, float y, float z, float hide) {
    for (uint32_t i = 0; i < 24; i += 4)
        m.U(e + i, 0);
    m.U(e, vt), m.U(e + 0x14, data), m.F(e + 0x64, hide), m.U(e + meshAt, mesh);
    m.F(e + placeAt + 0x30, x), m.F(e + placeAt + 0x34, y), m.F(e + placeAt + 0x38, z);
}
void List(Fake& m, uint32_t first, uint32_t cls, uint32_t segment, std::initializer_list<uint32_t> entities) {
    m.U(kListsAt + 8 * (cls - first), segment);
    const uint32_t begin = segment + 0x100;
    for (uint32_t i = 0; i < 0x20; i += 4)
        m.U(segment + i, 0);
    m.U(segment, begin), m.U(segment + 4, begin + 64), m.U(segment + 0x1C, static_cast<uint32_t>(entities.size()));
    uint32_t k = 0;
    for (uint32_t e : entities)
        m.U(begin + 4 * k++, e);
}
void Real() {
    for (int build = 0; build < 2; ++build) {
        const uint32_t first = 0x100, grenade = build ? 0x2D4u : 0x285u, proxy = build ? 0x2D0u : 0x281u;
        Fake m;
        m.U(kWorldAt, kWorld), m.U(kWorld, kWorldVt);
        const uint16_t f16 = static_cast<uint16_t>(first);
        m.Put(kWorld + 0x834, &f16, 2);
        m.U(kWorld + 0x820, kListsAt), m.U(kWorld + 0x824, kListsAt + 8 * 0x300);
        for (uint32_t i = 0; i < 8 * 0x300; i += 4)
            m.U(kListsAt + i, 0);
        Class(m, 0x40000, 0x154, 0x170), Class(m, 0x41000, 0xF4, 0x120);
        // An older one lying about, one of other data (an enemy's), one of a class that reads otherwise, then this throw's: the proxy and the grenade.
        Entity(m, 0x50000, 0x40000, kData, 0x154, 0x99, 0x170, 3, 0, 3, 0.0f);
        Entity(m, 0x51000, 0x40000, kData + 0x100, 0x154, 0x99, 0x170, 1, 1, 1, 0.0f);
        Entity(m, 0x52000, 0x43000, kData, 0x154, 0x99, 0x170, 1, 1, 1, 0.0f);
        Entity(m, 0x53000, 0x41000, kData, 0xF4, 0, 0x120, 1.0f, 1.0f, 1.1f, 0.5f);
        Entity(m, 0x54000, 0x40000, kData, 0x154, 0x99, 0x170, 1.0f, 1.0f, 1.2f, 0.55f);
        List(m, first, grenade, 0x60000, {0x50000, 0x51000});
        grenadereal::Known known;
        grenadereal::One all[grenadereal::kMost];
        const int before = grenadereal::Find(m, kWorldAt, kWorldVt, kData, known, all);
        const uint32_t old[1] = {before == 1 ? all[0].entity : 0};
        List(m, first, grenade, 0x60000, {0x50000, 0x51000, 0x52000, 0x54000}), List(m, first, proxy, 0x61000, {0x53000});
        const int now = grenadereal::Find(m, kWorldAt, kWorldVt, kData, known, all);
        const float ours[3] = {1.0f, 1.0f, 1.0f};
        grenadereal::Chosen chosen;
        const grenadereal::Mine mine = grenadereal::Ours(all, now, old, 1, ours, gf::kNearAtFirst, chosen, 0.0f);
        const bool ok = before == 1 && now == 3 && mine.n == 2 && mine.seen >= 0 && mine.one[mine.seen].entity == 0x54000 && std::fabs(mine.one[mine.seen].hideLeft - 0.55f) < 1e-6f &&
                        mine.one[mine.seen].place[2] == 1.2f;
        Report(build ? "r2" : "r1", build ? "the same with the update's class ids" : "a made-up client world: this throw's own grenade found, the one lying there, an enemy's and another class's left alone", ok,
               "%d there before, %d after, %d this throw's; the ids looked through %X-%X", before, now, mine.n, known.from, known.to);
        if (!build) {
            // An enemy's of the very same data thrown while ours flies, landing 12 m off, then 3 m, then on ours: none of ours, ever; ours gone, it went off.
            const auto at = [](uint32_t e, float z, bool mesh) {
                grenadereal::One o;
                o.entity = e, o.place[2] = z, o.mesh = mesh;
                return o;
            };
            const float here[3] = {};
            grenadereal::Chosen c;
            const grenadereal::One first1[] = {at(1, 0.1f, false)}, pair[] = {at(1, 0.4f, false), at(2, 0.5f, true)}, one2[] = {at(2, 1.0f, true)};
            const grenadereal::One landed[] = {at(3, 12.0f, true), at(2, 1.0f, true), at(4, 3.0f, true), at(5, 1.1f, true)}, others[] = {at(3, 12.0f, true), at(4, 3.0f, true), at(5, 1.1f, true)};
            const grenadereal::Mine a = grenadereal::Ours(first1, 1, nullptr, 0, here, 5.0f, c, 0.0f), b = grenadereal::Ours(pair, 2, nullptr, 0, here, 5.0f, c, 0.05f),
                                    d = grenadereal::Ours(one2, 1, nullptr, 0, here, 5.0f, c, 0.2f), e = grenadereal::Ours(landed, 4, nullptr, 0, here, 5.0f, c, 1.0f),
                                    g = grenadereal::Ours(others, 3, nullptr, 0, here, 5.0f, c, 3.5f);
            Report("r6", "another grenade of the same data 12 m, 3 m and 10 cm from ours as it flies: never hidden, never followed, and ours gone it went off",
                   a.n == 1 && a.seen == 0 && b.n == 2 && b.one[b.seen].entity == 2 && d.n == 1 && d.one[0].entity == 2 && e.n == 1 && e.one[0].entity == 2 && g.n == 0 && g.seen < 0 &&
                       !grenadereal::WentOff(c, 3.5f, 1, 0.014f) && grenadereal::WentOff(c, 3.5f, 2, 0.028f),
                   "%d %d %d %d %d", a.n, b.n, d.n, e.n, g.n);
            // Alone from the start: one new near it a second later is another's; its own only in its place, before any fuse is out.
            grenadereal::Chosen alone;
            grenadereal::Ours(one2, 1, nullptr, 0, here, 5.0f, alone, 0.0f);
            const grenadereal::One near1[] = {at(2, 1.0f, true), at(6, 1.2f, true)}, next[] = {at(7, 1.3f, true)};
            const int beside = grenadereal::Ours(near1, 2, nullptr, 0, here, 5.0f, alone, 0.8f).n;
            const bool waits = !grenadereal::WentOff(alone, 0.85f, 3, 0.05f) && grenadereal::WentOff(alone, 0.95f, 9, 0.16f);
            const grenadereal::Mine took = grenadereal::Ours(next, 1, nullptr, 0, here, 5.0f, alone, 0.9f);
            Report("r7", "the one that takes over from the proxy a moment after it's gone is ours; one beside it isn't", beside == 1 && waits && took.n == 1 && took.one[0].entity == 7, "%d %d %d", beside, waits, took.n);
            Fake broken = m;
            broken.U(kWorld, 0x1234);
            grenadereal::Known fresh;
            const int other = grenadereal::Find(broken, kWorldAt, kWorldVt, kData, fresh, all), nothing = grenadereal::Find(Fake{}, kWorldAt, kWorldVt, kData, fresh, all);
            Report("r3", "another world, or none: nothing found, nothing read past it", other == -1 && nothing == -1, "%d %d", other, nothing);
        }
    }
    // Both images' own code: the grenade's class and the proxy's, by their names' type info.
    struct Image {
        const char* file;
        uint32_t vtable[2];
    };
    const Image images[] = {{"build\\bf3_mem.exe", {0x02142158, 0x0214C158}}, {"build\\bf3_mem_20261210_update.exe", {0x02176878, 0x02180E00}}};
    for (int k = 0; k < 2; ++k) {
        FILE* f = nullptr;
        const char* id = k ? "r5" : "r4";
        if (fopen_s(&f, images[k].file, "rb") != 0 || !f) {
            std::printf("%-4s SKIP  no %s from the project folder: the classes' own code not checked\n", id, images[k].file);
            ++g_skipped;
            continue;
        }
        const auto read = [&](uint32_t va, void* out, size_t n) {
            return std::fseek(f, static_cast<long>(va - 0x400000), SEEK_SET) == 0 && std::fread(out, 1, n, f) == n;
        };
        uint32_t mesh[2] = {}, place[2] = {};
        bool ok = true;
        for (int c = 0; c < 2; ++c) {
            uint32_t meshFn = 0, placeFn = 0;
            uint8_t code[27];
            ok = ok && read(images[k].vtable[c] + grenadereal::kSlotMesh, &meshFn, 4) && read(images[k].vtable[c] + grenadereal::kSlotPlace, &placeFn, 4) && read(meshFn, code, 27) &&
                 grenadereal::MeshCode(code, 27, mesh[c]) && read(placeFn, code, 7) && grenadereal::PlaceCode(code, 7, place[c]);
        }
        std::fclose(f);
        Report(id, k ? "the 2026-12-10 update's: the same" : "bf3_mem.exe's own code of the grenade's class and the proxy's: the mesh kept out while the time at +0x64 isn't 0, where each is drawn",
               ok && mesh[0] == 0x154 && mesh[1] == 0xF4 && place[0] == 0x170 && place[1] == 0x120, "mesh +0x%X +0x%X, place +0x%X +0x%X", mesh[0], mesh[1], place[0], place[1]);
    }
}

// ---- A thrown magazine and gun ----
// A hand swinging, letting go `opens` s after its peak: how fast the thing leaves.
float Leaves(const char* spec, int side, const Swing& w, float opens, float fps, float way[3], bool byLeft = false, const loose::Spec* whole = nullptr) {
    loose::Clear();
    loose::Frame f;
    f.dt = 1.0f / fps;
    f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
    f.look[2] = -1.0f;
    float at[3] = {0.0f, 1.2f, 0.0f};
    for (float t = -0.6f; t < 0.5f; t += f.dt) {
        loose::HandAt& h = f.hands[side];
        h.tracked = h.sensed = true;
        w.At(t, h.velocity);
        for (int i = 0; i < 3; ++i)
            at[i] += h.velocity[i] * f.dt, h.room[i * 5] = 1.0f, h.room[i * 4 + 3] = at[i];
        if (byLeft) {
            f.hand = f.handSensed = true;
            std::memcpy(f.handRoom, h.room, sizeof(h.room)), std::memcpy(f.handVelocity, h.velocity, sizeof(h.velocity));
        }
        if (t >= opens) {
            float bone[12] = {1, 0, 0, at[0], 0, 1, 0, at[1], 0, 0, 1, at[2]};
            const loose::Spec* s = whole ? whole : loose::SpecFor(spec);
            const int id = !s ? 0 : byLeft ? loose::Release(*s, 1, bone, 5, f) : loose::ReleaseBy(*s, whole ? 5 : 1, bone, 5, f, side);
            float middle[3], reach = 0.0f;
            way[0] = way[1] = way[2] = 0.0f;
            if (id)
                loose::Middle(id, f, middle, way, reach);
            return Len(way);
        }
        loose::Step(f);
    }
    return -1.0f;
}
void Loose() {
    Swing w;
    w.peak = 5.0f;
    float least = 1e9f, before = 1e9f, v[3], ahead = 1.0f;
    for (float fps : {30.0f, 72.0f, 144.0f})
        for (int side = 0; side < 2; ++side)
            for (float opens = 0.02f; opens <= 0.0801f; opens += 0.01f) {
                throwpeak::g_on = true;
                least = std::min(least, Leaves("m416", side, w, opens, fps, v, side == 0) / w.peak);
                ahead = std::min(ahead, -v[2]);
                throwpeak::g_on = false;
                before = std::min(before, Leaves("m416", side, w, opens, fps, v, side == 0) / w.peak);
                throwpeak::g_on = true;
            }
    Report("l1", "a magazine thrown, the fingers opening 20 to 80 ms after the swing's peak, both hands: at 80 % of the swing's speed or more", least >= 0.80f && ahead > 0.0f, "%.0f %% at the least (as before %.0f %%)",
           least * 100.0f, before * 100.0f);
    {
        // A whole gun, as hands.cpp lets one go: its own body's numbers, either hand.
        const gunbodies::Body* body = nullptr;
        float gun = 1e9f, gunBefore = 1e9f;
        for (const char* name : {"m9", "m16a4"})
            for (float fps : {30.0f, 72.0f, 144.0f})
                for (int side = 0; side < 2; ++side)
                    for (float opens = 0.02f; opens <= 0.0801f && (body = gunbodies::For(name)) != nullptr; opens += 0.02f) {
                        throwpeak::g_on = true;
                        gun = std::min(gun, Leaves(nullptr, side, w, opens, fps, v, false, body->spec) / w.peak);
                        throwpeak::g_on = false;
                        gunBefore = std::min(gunBefore, Leaves(nullptr, side, w, opens, fps, v, false, body->spec) / w.peak);
                        throwpeak::g_on = true;
                    }
        const float laid = body ? Leaves(nullptr, 1, w, 0.16f, 72.0f, v, false, body->spec) : 1e9f;
        Report("l5", "a gun thrown the same way: at its swing's speed too, and let fall by a hand that stopped", gun >= 0.80f && gun < 2.0f && laid < 0.6f, "%.0f %% at the least (as before %.0f %%), %.2f m/s", gun * 100.0f,
               gunBefore * 100.0f, laid);
    }
    {
        const float stop = Leaves("m416", 1, w, 0.16f, 72.0f, v);  // (the hand has stopped)
        Report("l2", "a hand that swung and stopped lets go as before: it falls where it's let go of", stop < 0.6f, "%.2f m/s", stop);
    }
    {
        Swing slow;
        slow.peak = 1.2f;
        int same = 0, n = 0;
        for (float opens = -0.1f; opens < 0.14f; opens += 0.02f) {
            float a[3], b[3];
            throwpeak::g_on = true;
            Leaves("m416", 1, slow, opens, 72.0f, a);
            throwpeak::g_on = false;
            Leaves("m416", 1, slow, opens, 72.0f, b);
            throwpeak::g_on = true;
            ++n, same += std::memcmp(a, b, sizeof(a)) == 0;
        }
        Report("l3", "a slow hand's (a magazine laid down, a reload's): the very same as before", same == n, "%d of %d", same, n);
    }
    {
        const bool taken = throwpeak::ReadWord("throwpeak 0\n");
        const char* said = "";
        throwpeak::EndWords([&](const char* s) { said = s; });
        const bool off = !throwpeak::On();
        throwpeak::BeginWords(), throwpeak::EndWords([](const char*) {});
        Report("l4", "weapon.txt \"throwpeak 0\": off, said once; without its line on again", taken && off && *said && throwpeak::On() && !throwpeak::ReadWord("throw 1") && !throwpeak::ReadWord("mythrowpeak 0"), "%s", said);
    }
}
}  // namespace

int main() {
    LetGo();
    Curve();
    Body();
    Real();
    Loose();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
