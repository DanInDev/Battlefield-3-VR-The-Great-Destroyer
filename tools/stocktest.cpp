// The stock to the shoulder (src/stockhold.h, header only, as src/stockrun.cpp runs it in the game after src/steer.h's two-handed line), without the game: a
// made-up M4A1 in made-up hands at 72 frames a second, the hands' line worked out as hands.cpp does it, the controllers' noise on every place and turn.
// "As before" is the gun as the steer alone has it, "shouldered" the same frames with the stock's turn after it.
//   A   the muzzle's scatter at 50 m, as before and shouldered: the noise alone (0.3 mm, 0.1 degree), and with a hand's tremor and sway on it
//   B   swings: how far the shouldered line is behind the hands' own, and what that is in time; what's left after a swing stops; leaning; the rear hand steering
//   C   the way in and out: never a step of its own, no flicker at the edge; one hand
//   D   a controller lost for a moment and for good, a hand let go of, a recentre, a glitch, switched off while shouldered, another gun
//   E   the left shoulder: the right's mirror
//   F   which guns: every row's butt against its mesh's hull (src/gunbodies.h), its length behind the grip; every gun the mod knows has a row
//   G   the gun in the hand: never off the trigger hand; the front hand's hold and the sights at the eye, how far they go
//   W   the words of weapon.txt
//   X   bad input, other frame rates, the time a frame takes, the wiring read from src
// Usage: stocktest. The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
#include <string>

#include "../src/gunbodies.h"
#include "../src/gunprofile.h"
#include "../src/stockhold.h"

namespace {

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s  %-4s %s: %s\n", pass ? "pass" : "FAIL", id, what, numbers);
}

using steer::Quat;
constexpr float kDeg = steer::kDegree, kDt = 1.0f / 72.0f;

struct V {
    float x = 0, y = 0, z = 0;
};
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float Len(V a) { return std::sqrt(Dot(a, a)); }
V Cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V Turn(const Quat& q, V v) {
    const V u{q.x, q.y, q.z};
    const V t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}
Quat Around(V axis, float degrees) {
    const float h = degrees * kDeg * 0.5f;
    const float s = std::sin(h) / Len(axis);
    return {axis.x * s, axis.y * s, axis.z * s, std::cos(h)};
}
// The turn in the room taking one line onto another.
Quat Onto(V a, V b) {
    const float la = Len(a), lb = Len(b);
    const float fa[3] = {a.x / la, a.y / la, a.z / la}, fb[3] = {b.x / lb, b.y / lb, b.z / lb};
    return steer::Arc(fa, fb);
}
// Degrees between two lines, and of a turn between two turns (good for the smallest).
float Between(V a, V b) { return std::atan2(Len(Cross(a, b)), Dot(a, b)) / kDeg; }
float Change(const Quat& a, const Quat& b) {
    const Quat d = steer::Mul(steer::Conjugate(a), b);
    return 2.0f * std::asin(std::fmin(1.0f, std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z))) / kDeg;
}

// The room: x right, y up, the player facing -z. The gun's own space: x left, y up, z to the muzzle: turned half round about y it points ahead.
const Quat kAhead{0.0f, 1.0f, 0.0f, 0.0f};

// The M4A1: where the trigger hand holds it, the front hand (skin.cpp's palms, the left's the right's mirrored), its butt (stockhold.h's row).
V Mirrored(V p, int side) { return side == 0 ? V{-p.x, p.y, p.z} : p; }
V Grip(int side) { return Mirrored({-0.054f, -0.114f, 0.255f}, side); }
V Hold(int side) { return Mirrored({0.012f, -0.041f, 0.612f}, side) - Grip(side); }
V Butt(int side) {
    const stockhold::Row* row = stockhold::RowOf("m4a1");
    return V{row->butt[0], row->butt[1], row->butt[2]} - Grip(side);
}

// The hands as they really are (no noise): the trigger hand, the gun's turn, how far apart the hands are, whose shoulder.
struct Rig {
    V rear{0.15f, -0.17f, -0.24f};  // from the neck: the sights near the right eye, the butt 1 cm ahead of the neck
    V neck{};
    Quat aim = kAhead;
    float apart = 0.26f;
    int side = 1;
    V Front() const { return rear + Turn(aim, Hold(side) * (1.0f / Len(Hold(side)))) * apart; }
    // The trigger hand there and the front hand there: the gun turned onto the line between them.
    Rig With(V newRear, V newFront) const {
        Rig r = *this;
        r.aim = steer::Normalized(steer::Mul(Onto(Front() - rear, newFront - newRear), aim));
        r.apart = Len(newFront - newRear);
        r.rear = newRear;
        return r;
    }
};

struct Sim {
    std::mt19937 rng{12345};
    std::normal_distribution<float> normal{0.0f, 1.0f};
    float noiseM = 0.0f, noiseDeg = 0.0f, yaw = 0.0f, dt = kDt;
    float controllerOff = 25.0f;  // the trigger hand's controller off the hands' line (degrees)
    stockhold::Words words;
    steer::State steerState;
    stockhold::State state;
    stockhold::Out out;
    uint32_t gun = 1;
    // This frame's: the gun's turn in the room as before and with the stock, and the way each points (its z).
    Quat before, after;
    V lineBefore, lineAfter;

    Sim() { words.on = true; }
    V Noise() {
        const float x = normal(rng), y = normal(rng), z = normal(rng);
        return V{x, y, z} * noiseM;
    }
    enum Support { kOn, kCoast, kOff };
    void Step(const Rig& r, Support support = kOn, bool held = true) {
        const V rear = r.rear + Noise(), front = r.Front() + Noise(), hold = Hold(r.side), butt = Butt(r.side);
        // The trigger hand's own turn of the gun, off the hands' line (the hands' angle on the controllers), with its noise.
        Quat hand = steer::Mul(r.aim, Around({1, r.side == 0 ? -0.4f : 0.4f, 0}, controllerOff));
        if (noiseDeg > 0.0f) {
            const V axis = Noise() + V{1e-9f, 0, 0};
            hand = steer::Normalized(steer::Mul(Around(axis, noiseDeg * std::fabs(normal(rng))), hand));
        }
        steer::Input in;
        const V apart = front - rear;
        if (support == kOn) {
            const V from = hold * (1.0f / Len(hold)), to = Turn(steer::Conjugate(hand), apart * (1.0f / Len(apart)));
            in.holding = in.lineOk = true;
            in.from[0] = from.x, in.from[1] = from.y, in.from[2] = from.z;
            in.to[0] = to.x, in.to[1] = to.y, in.to[2] = to.z;
            in.apart = Len(apart), in.together = 0.03f;
            in.limited = true, in.fullAngle = 120.0f * kDeg, in.noneAngle = 150.0f * kDeg;  // (judged by the body, as hands.cpp has it)
        } else if (support == kCoast) {
            in.holding = in.coast = true;
        }
        in.dt = dt;
        const steer::Output s = steer::Update(in, steerState);
        before = steer::Normalized(steer::Mul(hand, s.turn));
        const V x = Turn(before, {1, 0, 0}), y = Turn(before, {0, 1, 0}), z = Turn(before, {0, 0, 1});
        const float turn[9] = {x.x, y.x, z.x, x.y, y.y, z.y, x.z, y.z, z.z};
        stockhold::In f;
        f.dt = dt, f.gun = gun, f.side = r.side, f.held = held;
        f.two = support == kOn, f.coast = support == kCoast;
        std::memcpy(f.turn, turn, sizeof(turn));
        f.butt[0] = butt.x, f.butt[1] = butt.y, f.butt[2] = butt.z;
        for (int i = 0; i < 3; ++i)
            f.front[i] = in.from[i] * in.apart;
        f.at[0] = rear.x, f.at[1] = rear.y, f.at[2] = rear.z;
        f.neck[0] = r.neck.x, f.neck[1] = r.neck.y, f.neck[2] = r.neck.z;
        f.yaw = yaw;
        out = stockhold::Update(words, f, state);
        after = out.weight > 0.0f ? steer::Normalized(steer::Mul(before, out.turn)) : before;
        lineBefore = z;
        lineAfter = Turn(after, {0, 0, 1});
    }
    void Settle(const Rig& r, int frames = 72) {
        for (int i = 0; i < frames; ++i)
            Step(r);
    }
    float Off() const { return Between(lineBefore, lineAfter); }
    Quat Applied() const { return out.weight > 0.0f ? out.turn : Quat{}; }
};

// ---- A: the scatter ----
struct Scatter {
    double sx = 0, sy = 0, xx = 0, yy = 0;
    int n = 0;
    void Add(V line) {
        const double x = 50.0 * line.x / -line.z, y = 50.0 * line.y / -line.z;
        sx += x, sy += y, xx += x * x, yy += y * y, ++n;
    }
    // Centimetres: the root mean square distance from the middle.
    double Rms() const { return 100.0 * std::sqrt(std::max(0.0, xx / n - sx / n * (sx / n) + yy / n - sy / n * (sy / n))); }
};

void CheckScatter() {
    struct Case {
        const char* what;
        float apart, noiseM, noiseDeg, tremor, sway;  // tremor: each hand's, near 9 Hz (mm, peak); sway: the rear hand's, near 0.4 Hz (mm, peak)
        double least;                                 // the share of the scatter that's to go at the least
    };
    const Case cases[] = {
        {"the noise alone (0.3 mm, 0.1 deg), the hands 26 cm apart (the owner's middle)", 0.26f, 0.0003f, 0.1f, 0.0f, 0.0f, 0.50},
        {"the noise alone, 10 cm apart", 0.10f, 0.0003f, 0.1f, 0.0f, 0.0f, 0.65},
        {"the noise alone, 34 cm apart", 0.34f, 0.0003f, 0.1f, 0.0f, 0.0f, 0.45},
        {"a quarter of that noise (about the owner's log of 12-17)", 0.26f, 0.00007f, 0.02f, 0.0f, 0.0f, 0.45},
        {"... with 0.3 mm of tremor in each hand", 0.26f, 0.00007f, 0.02f, 0.3f, 0.0f, 0.40},
        {"... and 2 mm of the rear hand's slow sway", 0.26f, 0.00007f, 0.02f, 0.3f, 2.0f, 0.10},
    };
    int k = 0;
    for (const Case& c : cases) {
        Sim s;
        s.noiseM = c.noiseM, s.noiseDeg = c.noiseDeg;
        Rig r;
        r.apart = c.apart;
        Scatter before, after;
        float leastWeight = 1.0f;
        for (int i = 0; i < 72 * 60; ++i) {
            const float t = i * kDt, w = 2.0f * 3.14159265f;
            const V rear = V{std::sin(w * 9.1f * t), std::sin(w * 8.3f * t + 1.0f), 0} * (c.tremor * 0.001f) + V{std::sin(w * 0.4f * t), std::sin(w * 0.33f * t), 0} * (c.sway * 0.001f);
            const V front = V{std::sin(w * 8.7f * t + 2.0f), std::sin(w * 9.6f * t), 0} * (c.tremor * 0.001f);
            s.Step(r.With(r.rear + rear, r.Front() + front));
            if (i < 72 * 2)
                continue;
            before.Add(s.lineBefore), after.Add(s.lineAfter);
            leastWeight = std::fmin(leastWeight, s.out.weight);
        }
        char id[8];
        std::snprintf(id, sizeof(id), "A%d", ++k);
        const double gone = 1.0 - after.Rms() / before.Rms();
        Report(id, c.what, gone >= c.least && leastWeight > 0.999f, "at 50 m %.1f cm as before, %.1f shouldered (%.0f%% of it gone; at least %.0f%%)", before.Rms(), after.Rms(), gone * 100.0,
               c.least * 100.0);
    }
}

// ---- B: swings ----
enum class Pivot { kButt, kRear, kBody };  // the gun swung about its butt (the shoulder), the rear hand, or the body's middle (both hands with it)
struct Lag {
    float worst = 0.0f, middle = 0.0f, after = 0.0f, step = 0.0f;  // degrees off the hands' own line: at the most, half way, half a second after it stops
    int starting = 0;  // frames more than 0.05 degrees off in its first half: the first centimetre of the butt's way
};
Lag Swing(float speed, float degrees, Pivot about) {
    Sim s;
    Rig r;
    s.Settle(r);
    const V centre = about == Pivot::kButt ? r.rear + Turn(r.aim, Butt(1)) : about == Pivot::kRear ? r.rear : V{0, -0.1f, 0};
    const float time = degrees / speed;
    Lag lag;
    V was = s.lineAfter, wasBefore = s.lineBefore;
    const int swing = static_cast<int>(time / kDt), all = swing + 72;
    for (int i = 1; i <= all; ++i) {
        // Up to speed and down again over the first and the last fifth (a hand has no steps).
        const float u = std::fmin(i * kDt / time, 1.0f);
        const float ramp = 0.2f, peak = 1.0f / (1.0f - ramp);
        const float at = u < ramp ? 0.5f * peak * u * u / ramp : u < 1.0f - ramp ? peak * (u - 0.5f * ramp) : 1.0f - 0.5f * peak * (1.0f - u) * (1.0f - u) / ramp;
        const Quat q = Around({0, 1, 0}, degrees * at);
        Rig now = r;
        now.rear = centre + Turn(q, r.rear - centre);
        now.aim = steer::Mul(q, r.aim);
        s.yaw = degrees * at * kDeg;
        s.Step(now);
        lag.worst = std::fmax(lag.worst, s.Off());
        lag.starting += i < swing / 2 && s.Off() > 0.05f;
        if (i == swing / 2)
            lag.middle = s.Off();
        if (i == swing + 36)
            lag.after = s.Off();
        lag.step = std::fmax(lag.step, Between(s.lineAfter, was) - Between(s.lineBefore, wasBefore));
        was = s.lineAfter, wasBefore = s.lineBefore;
    }
    return lag;
}

void CheckSwings() {
    struct Case {
        const char* id;
        const char* what;
        float speed, degrees;
        Pivot about;
        float middleMs;    // behind in the middle of it: a sixteenth of a frame, or for the slow one what a slow aim may trail
        int startMs;       // ... and the time it takes to be there
    };
    const Case cases[] = {
        {"B1", "200 deg/s about the rear hand", 200, 90, Pivot::kRear, 0.01f, 90}, {"B2", "200 deg/s with the body", 200, 90, Pivot::kBody, 0.01f, 120},
        {"B3", "60 deg/s about the rear hand", 60, 60, Pivot::kRear, 0.01f, 180},   {"B4", "60 deg/s about the shoulder", 60, 60, Pivot::kButt, 0.01f, 50},
        {"B5", "30 deg/s about the rear hand", 30, 30, Pivot::kRear, 0.01f, 250},   {"B6", "10 deg/s about the rear hand", 10, 15, Pivot::kRear, 60.0f, 1000},
    };
    for (const Case& c : cases) {
        const Lag l = Swing(c.speed, c.degrees, c.about);
        const float ms = l.middle / c.speed * 1000.0f;
        Report(c.id, c.what, ms <= c.middleMs && l.starting * kDt * 1000.0f <= c.startMs && l.worst <= 0.55f && l.after <= 0.12f && l.step <= 0.3f,
               "in the middle of it %.3f degrees behind the hands (%.2f ms; at most %.2f); %.2f at the most, in its first %.0f ms; half a second after %.3f; its own step %.3f a frame at the most (0.3)",
               l.middle, ms, c.middleMs, l.worst, l.starting * kDt * 1000.0f, l.after, l.step);
    }
    {
        // Leaning: the head, the shoulder and both hands 10 cm to the side in a second: the line must stay.
        Sim s;
        Rig r;
        s.Settle(r);
        const V line = s.lineBefore;
        float most = 0.0f;
        for (int i = 1; i <= 144; ++i) {
            const V by = V{0.10f, -0.03f, 0} * steer::Smooth(i / 72.0f);
            Rig now = r;
            now.neck = by, now.rear = r.rear + by;
            s.Step(now);
            most = std::fmax(most, Between(line, s.lineAfter));
        }
        Report("B7", "leaning 10 cm in a second, the gun with the body", most < 0.02f, "the line turned %.4f degrees at the most (0.02)", most);
    }
    {
        // The arms alone 5 cm aside in half a second (the head still): the most it may trail, and home after.
        Sim s;
        Rig r;
        s.Settle(r);
        float most = 0.0f, after = 0.0f;
        for (int i = 1; i <= 36 + 72; ++i) {
            Rig now = r;
            now.rear = r.rear + V{0.05f * steer::Smooth(i / 36.0f), 0, 0};
            s.Step(now);
            most = std::fmax(most, s.Off());
            if (i == 72)
                after = s.Off();
        }
        Report("B8", "both arms 5 cm aside in half a second, the head still", most <= 0.55f && after < 0.12f, "%.2f degrees off the hands' line at the most (0.55), %.3f half a second after", most, after);
    }
    {
        // The rear hand steering: 5 mm to the side in a fifth of a second, the front hand still.
        Sim s;
        Rig r;
        s.Settle(r);
        float most = 0.0f, half = 0.0f, second = 0.0f;
        for (int i = 1; i <= 90; ++i) {
            s.Step(r.With(r.rear + V{0.005f * steer::Smooth(i / 14.4f), 0, 0}, r.Front()));
            most = std::fmax(most, s.Off());
            if (i == 14 + 36)
                half = s.Off();
            if (i == 14 + 72)
                second = s.Off();
        }
        Report("B9", "the rear hand steering 5 mm in 0.2 s (1.1 degrees of gun)", most <= 0.55f && half <= 0.12f && second <= 0.03f,
               "it trails by %.2f degrees at the most (0.55), %.3f half a second after, %.3f a second after", most, half, second);
    }
}

// ---- C: the way in and out ----
void CheckInAndOut() {
    {
        Sim s;
        s.noiseM = 0.0003f, s.noiseDeg = 0.1f;
        Rig r;
        const V low{0.18f, -0.45f, -0.40f};  // at the hip
        int entered = 0, left = 0, enteredFrame = -1;
        float worst = 0.0f, inAt = 0.0f, outAt = 0.0f, inTime = 0.0f;
        V was{}, wasBefore{};
        for (int i = 0; i < 72 * 6; ++i) {
            const float t = i * kDt;
            Rig now = r;
            now.rear = low + (r.rear - low) * (steer::Smooth((t - 0.5f) / 0.6f) - steer::Smooth((t - 4.0f) / 0.6f));
            s.Step(now);
            if (s.out.entered)
                ++entered, inAt = s.out.from, enteredFrame = i;
            if (s.out.left)
                ++left, outAt = s.out.from;
            if (enteredFrame >= 0 && inTime == 0.0f && s.out.weight > 0.99f)
                inTime = (i - enteredFrame + 1) * kDt;
            if (i > 0)
                worst = std::fmax(worst, Between(s.lineAfter, was) - Between(s.lineBefore, wasBefore));
            was = s.lineAfter, wasBefore = s.lineBefore;
        }
        Report("C1", "up from the hip to the eye, held, down again", entered == 1 && left == 1 && worst <= 0.3f && inTime >= 0.12f && inTime <= 0.18f && outAt > inAt + 0.03f,
               "taken once at %.1f cm, whole in %.2f s, let go once at %.1f cm; its own step beyond the hands' %.3f degrees a frame at the most (0.3)", inAt * 100, inTime, outAt * 100, worst);
    }
    {
        // With no noise, the weight's own way in while the rear hand steers.
        Sim q;
        Rig rig;
        q.words.on = false;
        q.Settle(rig, 30);
        float most = 0.0f, last = 0.0f;
        for (int i = 0; i < 72; ++i) {
            q.words.on = i >= 20;
            q.Step(rig.With(rig.rear + V{0.0002f * i, 0, 0}, rig.Front()));
            most = std::fmax(most, std::fabs(q.Off() - last)), last = q.Off();
        }
        Report("C2", "switched on with the rear hand moving", most <= 0.1f && last > 0.1f, "its turn changed by %.3f degrees a frame at the most (0.1), %.2f at the end", most, last);
    }
    {
        // The butt wavering at the edge.
        Sim q;
        q.noiseM = 0.0003f, q.noiseDeg = 0.1f;
        int turns = 0;
        float least = 1.0f, most = 0.0f;
        for (int i = 0; i < 72 * 10; ++i) {
            Rig now;
            now.rear = now.rear + V{0, 0, -0.096f - 0.015f * std::sin(i * kDt * 9.0f)};
            q.Step(now);
            turns += q.out.entered || q.out.left;
            least = std::fmin(least, q.out.from), most = std::fmax(most, q.out.from);
        }
        Report("C3", "the butt wavering about the edge for 10 s", turns == 1 && least < stockhold::kReach && most > stockhold::kReach, "%.1f to %.1f cm from the shoulder's line: taken or let go of %d time (1)",
               least * 100, most * 100, turns);
    }
    {
        // One hand: told, and nothing else.
        Sim q;
        q.controllerOff = 0.0f;  // (the one hand pointing it ahead)
        Rig now;
        float most = 0.0f;
        for (int i = 0; i < 100; ++i) {
            q.Step(now, Sim::kOff);
            most = std::fmax(most, q.out.weight);
        }
        Report("C4", "in one hand at the shoulder", q.out.shouldered && most == 0.0f && stockhold::ClimbOf(q.words, q.out) == 1.0f && std::memcmp(&q.before, &q.after, sizeof(Quat)) == 0,
               "shouldered %d, its weight %.2f: the gun as that hand has it, to the bit", q.out.shouldered, most);
        // ... the other hand coming on: eased in from there.
        float step = 0.0f, last = 0.0f;
        int frames = 0;
        for (int i = 0; i < 40; ++i) {
            q.Step(now);
            step = std::fmax(step, q.out.weight - last), last = q.out.weight;
            frames += q.out.weight < 0.99f;
        }
        Report("C5", "... and the other hand taking hold", last > 0.999f && step < 0.2f && frames >= 8, "whole after %d frames, %.2f of it a frame at the most", frames, step);
    }
}

// ---- D: hands lost and let go ----
// Held a second, then the rear hand moved slowly: a good part of what it may be off used.
void Warm(Sim& s, Rig& r) {
    s.noiseM = 0.0003f, s.noiseDeg = 0.1f;
    s.Settle(r);
    const Rig was = r;
    for (int i = 1; i <= 36; ++i) {
        r = was.With(was.rear + V{0.0002f * i, 0, 0}, was.Front());
        s.Step(r);
    }
}
void CheckLost() {
    {
        Sim s;
        Rig r;
        Warm(s, r);
        s.noiseM = s.noiseDeg = 0.0f;
        float most = 0.0f, weight = 1.0f, back = 0.0f;
        Quat last = s.Applied();
        for (int i = 0; i < 12; ++i) {  // 170 ms unseen
            s.Step(r, Sim::kCoast);
            most = std::fmax(most, Change(last, s.Applied())), last = s.Applied();
            weight = std::fmin(weight, s.out.weight);
        }
        const float off = s.out.degrees;
        r.rear.y += 0.004f;
        for (int i = 0; i < 30; ++i) {
            s.Step(r);
            back = std::fmax(back, Change(last, s.Applied())), last = s.Applied();
        }
        Report("D1", "the front controller lost for 170 ms, then back", most < 0.001f && weight > 0.999f && back <= 0.3f && off > 0.05f,
               "through it the turn (%.2f degrees) changed %.4f a frame and its weight stayed %.2f; back, %.3f a frame at the most (0.3)", off, most, weight, back);
    }
    {
        Sim s;
        Rig r;
        Warm(s, r);
        float most = 0.0f;
        Quat last = s.Applied();
        int frames = 0;
        for (int i = 0; i < 40; ++i) {
            s.Step(r, Sim::kOff);
            most = std::fmax(most, Change(last, s.Applied())), last = s.Applied();
            frames += s.out.weight > 0.0f;
        }
        Report("D2", "the front hand let go of (or lost for good)", most <= 0.3f && frames >= 8 && frames <= 13 && std::memcmp(&s.before, &s.after, sizeof(Quat)) == 0 && s.out.shouldered,
               "gone over %d frames, %.3f degrees a frame at the most (0.3), then the gun as the one hand has it to the bit; still told as shouldered", frames, most);
    }
    {
        Sim s;
        Rig r;
        Warm(s, r);
        Quat last = s.Applied();
        s.Step(r, Sim::kOff, false);  // the trigger hand let go of, or its controller lost
        const bool off = !s.out.shouldered && s.out.left;
        float most = Change(last, s.Applied());
        last = s.Applied();
        for (int i = 0; i < 20; ++i) {
            s.Step(r, Sim::kOff, false);
            most = std::fmax(most, Change(last, s.Applied())), last = s.Applied();
        }
        Report("D3", "the trigger hand let go of", off && s.out.weight == 0.0f && most <= 0.3f, "off the shoulder that frame, its turn out %.3f degrees a frame at the most (0.3)", most);
    }
    {
        // A recentre: the room turned 70 degrees and moved 1.2 m in one frame, the hands and the head with it.
        Sim s;
        Rig r;
        Warm(s, r);
        s.noiseM = s.noiseDeg = 0.0f;
        s.Step(r);
        const Quat last = s.Applied(), q = Around({0, 1, 0}, 70.0f);
        const float off = s.out.degrees;
        const V by{1.2f, 0.1f, -0.4f};
        r.rear = Turn(q, r.rear) + by, r.neck = Turn(q, r.neck) + by, r.aim = steer::Mul(q, r.aim), s.yaw = 70.0f * kDeg;
        s.Step(r);
        Report("D4", "a recentre", Change(last, s.Applied()) < 0.02f && s.out.shouldered && off > 0.05f, "the gun's turn in the hands (%.2f degrees) changed by %.4f (0.02), still shouldered", off,
               Change(last, s.Applied()));
    }
    {
        // The rear controller 5 cm off for one frame (a tracking glitch): never further off than the hands' own line then.
        Sim s;
        Rig r;
        s.Settle(r);
        const V line = s.lineAfter;
        s.Step(r.With(r.rear + V{0.05f, 0.02f, 0}, r.Front()));
        const float before = Between(line, s.lineBefore), after = Between(line, s.lineAfter);
        float next = 0.0f;
        for (int i = 0; i < 30; ++i) {
            s.Step(r);
            next = std::fmax(next, s.Off());
        }
        Report("D5", "the rear controller 5 cm off for one frame", after <= before + 0.3f && next <= 0.6f, "that frame %.2f degrees off (the hands' own line %.2f); after it %.2f off theirs at the most (0.6)", after,
               before, next);
    }
    {
        Sim s;
        Rig r;
        Warm(s, r);
        s.words.on = false;
        s.Step(r);
        const float first = s.out.weight;
        s.Settle(r, 30);
        Report("D6", "switched off while shouldered", first > 0.8f && s.out.weight == 0.0f && std::memcmp(&s.before, &s.after, sizeof(Quat)) == 0 && !s.out.shouldered,
               "its weight %.2f the first frame (it goes, it isn't dropped), then none: the gun as before to the bit", first);
    }
    {
        Sim s;
        Rig r;
        Warm(s, r);
        s.gun = 2;
        s.Step(r);
        Report("D7", "another gun in the hands", s.out.weight < 0.05f && s.out.entered, "afresh: its weight %.3f, taken up anew", s.out.weight);
    }
}

// ---- E: the left ----
void CheckLeft() {
    float most = 0.0f;
    int places = 0;
    for (float x = -0.4f; x <= 0.4f; x += 0.013f)
        for (float y = -0.4f; y <= 0.2f; y += 0.017f) {
            const float right[3] = {x, y, 0.05f}, left[3] = {-x, y, 0.05f};
            most = std::fmax(most, std::fabs(stockhold::FromShoulder(right, 1) - stockhold::FromShoulder(left, 0)));
            ++places;
        }
    Report("E1", "the left shoulder the right's mirror", most < 1e-5f, "%d places: %.7f m apart at the most", places, most);
    // The gun in mirrored hands, no noise: the same distance, the same weight, the same turn mirrored.
    Sim a, b;
    Rig r, l;
    l.side = 0, l.rear.x = -l.rear.x;
    float worst = 0.0f, from = 0.0f, used = 0.0f;
    bool both = true;
    for (int i = 0; i < 200; ++i) {
        const float shake = 0.0015f * std::sin(i * 0.5f);
        a.Step(r.With(r.rear + V{shake, 0.5f * shake, 0}, r.Front())), b.Step(l.With(l.rear + V{-shake, 0.5f * shake, 0}, l.Front()));
        if (i > 30) {
            both = both && a.out.shouldered && b.out.shouldered && a.out.weight == b.out.weight;
            worst = std::fmax(worst, std::fmax(std::fabs(a.lineAfter.x + b.lineAfter.x), std::fabs(a.lineAfter.y - b.lineAfter.y)) / kDeg);
            from = std::fmax(from, std::fabs(a.out.from - b.out.from));
            used = std::fmax(used, b.out.degrees);
        }
    }
    Report("E2", "held left-handed at the left shoulder", both && worst < 0.01f && from < 1e-4f && used > 0.1f,
           "shouldered and steadied as the right (turned %.2f degrees at the most): its line the right's mirrored within %.4f degrees (0.01)", used, worst);
    const float across[3] = {-0.165f, -0.12f, 0.03f};
    Report("E3", "the butt at the other shoulder isn't at its own", stockhold::FromShoulder(across, 1) > stockhold::kReach + stockhold::kLeaveMore, "%.0f cm from the right's line",
           stockhold::FromShoulder(across, 1) * 100.0f);
}

// ---- F: the guns ----
bool Slurp(const char* relative, std::string& out) {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (wchar_t* slash = wcsrchr(path, L'\\'))
        *slash = 0;
    const std::wstring beside = std::wstring(path) + L"\\..\\" + std::wstring(relative, relative + std::strlen(relative));
    FILE* f = nullptr;
    if (_wfopen_s(&f, beside.c_str(), L"rb") != 0 || !f)
        if (fopen_s(&f, relative, "rb") != 0 || !f)
            return false;
    static char part[65536];
    for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
        out.append(part, n);
    std::fclose(f);
    out.erase(std::remove(out.begin(), out.end(), '\r'), out.end());
    return true;
}

// Where the trigger hand sits on each (skin.cpp's kHeldKinds' right palms, the rows' headers; the M416's as a log has it learned): its y and z.
struct Palm {
    const char* shape;
    float y, z;
};
constexpr Palm kPalms[] = {{"m416", -0.091f, 0.224f},     {"rpk", -0.080f, 0.192f},     {"an94", -0.059f, 0.192f},    {"aek971", -0.079f, 0.208f},  {"ak74", -0.080f, 0.193f},
                           {"g3a3", -0.082f, 0.241f},     {"kh2002", -0.099f, 0.234f},  {"m16a4", -0.123f, 0.256f},   {"m4a1", -0.114f, 0.255f},    {"m240", -0.115f, 0.196f},
                           {"aks74u", -0.080f, 0.193f},   {"ump45", -0.066f, 0.223f},   {"m1014", -0.030f, 0.217f},   {"mk11", -0.114f, 0.254f},    {"m249", -0.107f, 0.218f},
                           {"pkp", -0.112f, 0.251f},      {"saiga12k", -0.080f, 0.193f}, {"r870", -0.0236f, 0.2422f}, {"scarh", -0.105f, 0.260f},   {"m98b", -0.114f, 0.255f},
                           {"asval", -0.0795f, 0.1909f},  {"f2000", -0.0693f, 0.2944f}, {"sg553", -0.1062f, 0.2591f}, {"mp7", -0.0852f, 0.2509f},   {"g36c", -0.0791f, 0.2139f},
                           {"p90", -0.0925f, 0.2905f},    {"at4", 0.023f, 0.409f},      {"fim92", -0.132f, 0.593f},   {"smaw", -0.141f, 0.061f},
                           {"m9", -0.0560f, -0.0322f},     {"m40a5", -0.0793f, 0.2593f}};

void CheckGuns() {
    static const char* const kKinds[] = {"stock", "bullpup", "machine gun", "launcher", "pistol"};
    int off = 0, known = 0, missing = 0, wrong = 0;
    float least = 1.0f, most = 0.0f;
    std::printf("      gun        what           the butt behind the grip   counts\n");
    for (const auto& name : gunprofile::kNames)
        // (Multiplayer's guns, this fork's, have none: they go by their body's box, stockhold::Butt; the 93R and the others with no box never count.)
        if (!stockhold::RowOf(name[0]) && !gunbodies::For(name[0])) {
            ++missing;
            std::printf("      %s has no row\n", name[0]);
        }
    for (const stockhold::Row& r : stockhold::kRows) {
        const Palm* palm = nullptr;
        for (const Palm& p : kPalms)
            if (std::strcmp(p.shape, r.shape) == 0)
                palm = &p;
        const gunbodies::Body* body = std::strcmp(r.shape, "m416") == 0 ? nullptr : gunbodies::For(r.shape);
        float butt[3] = {};
        const float grip[3] = {0.0f, palm ? palm->y : -0.1f, palm ? palm->z : 0.2f};
        const bool counts = stockhold::Butt(r.shape, grip, body ? body->hullMin : nullptr, butt);
        const bool launcher = r.kind == stockhold::Kind::kLauncher || r.kind == stockhold::Kind::kPistol;  // (never against the shoulder)
        const float behind = grip[2] - (launcher && body ? body->hullMin[2] : butt[2]);
        if (palm)
            std::printf("      %-10s %-14s %5.1f cm                   %s\n", r.shape, kKinds[static_cast<int>(r.kind)], behind * 100.0f, counts ? "yes" : "no");
        else
            std::printf("      %-10s %-14s (its grip not measured)    %s\n", r.shape, kKinds[static_cast<int>(r.kind)], counts ? "yes" : "no");
        wrong += counts == launcher || (!launcher && !palm);
        if (launcher)
            continue;
        least = std::fmin(least, behind), most = std::fmax(most, behind);
        if (body) {
            ++known;
            // Its hull's own back end: the points within 3.5 cm of the last.
            float low = 1.0f, high = -1.0f, first = 1.0f, last = -1.0f;
            for (int i = 0; i < body->spec->hullPoints; ++i) {
                const float* p = body->spec->hull[i];
                if (p[2] < body->hullMin[2] + 0.035f)
                    low = std::fmin(low, p[1]), high = std::fmax(high, p[1]), first = std::fmin(first, p[2]), last = std::fmax(last, p[2]);
            }
            const bool in = r.butt[2] >= first - 0.004f && r.butt[2] <= last + 0.004f && std::fabs(r.butt[1] - 0.5f * (low + high)) <= 0.012f;
            if (!in) {
                ++off;
                std::printf("      %s's row (y %.3f z %.3f) isn't its hull's back end: y %.3f to %.3f, z %.3f to %.3f\n", r.shape, r.butt[1], r.butt[2], low, high, first, last);
            }
        }
    }
    Report("F1", "every gun the mod knows has a row", missing == 0, "%d without one", missing);
    Report("F2", "each row's butt is its mesh's own back end", off == 0 && known >= 25, "%d of %d off (y within 12 mm of its middle, z within 4 mm of it)", off, known);
    Report("F3", "the guns with a stock count, the launchers and the pistol don't", wrong == 0 && least > stockhold::kLeastBehind + 0.02f && most < stockhold::kMostBehind - 0.02f,
           "%d wrong; the butts %.1f to %.1f cm behind the grip (%.0f to %.0f count)", wrong, least * 100, most * 100, stockhold::kLeastBehind * 100, stockhold::kMostBehind * 100);
    // A gun with no row: by its box; a pistol's back end is at the hand; no shape at all, none.
    float butt[3];
    const float grip[3] = {0, -0.1f, 0.22f}, rifle[3] = {-0.03f, -0.2f, -0.01f}, pistol[3] = {-0.02f, -0.12f, 0.16f}, tube[3] = {-0.1f, -0.2f, -0.4f};
    const bool a = stockhold::Butt("somegun", grip, rifle, butt), b = stockhold::Butt("somegun", grip, pistol, butt), c = stockhold::Butt("somegun", grip, tube, butt),
               d = stockhold::Butt(nullptr, grip, rifle, butt), e = stockhold::Butt("somegun", grip, nullptr, butt);
    Report("F4", "a gun with no row", a && !b && !c && !d && !e, "a rifle's box counts (%d); a pistol's (%d), a tube's (%d), none at all (%d %d) don't", a, b, c, d, e);
}

// ---- G: in the hand, at the eye ----
void CheckHand() {
    Sim s;
    s.noiseM = 0.0003f, s.noiseDeg = 0.1f;
    Rig r;
    s.Settle(r);
    float front = 0.0f, sight = 0.0f, most = 0.0f;
    const V eye = V{0, 0.096f, 0.20f} - Grip(1);  // (the rear sight)
    for (int i = 0; i < 72 * 30; ++i) {
        s.Step(r.With(r.rear + V{0.004f * std::sin(i * 0.05f), 0.003f * std::sin(i * 0.037f), 0}, r.Front()));
        // The trigger hand's place is what the gun is turned about (hands.cpp's PlaceAt): nothing to measure there. The front hand's hold, the rear sight:
        front = std::fmax(front, Len(Turn(s.after, Hold(1)) - Turn(s.before, Hold(1))));
        sight = std::fmax(sight, Len(Turn(s.after, eye) - Turn(s.before, eye)));
        most = std::fmax(most, s.out.degrees);
    }
    const float bound = std::atan2(stockhold::kLeash, 0.23f + 0.10f) / kDeg;
    Report("G1", "off the hands", front < 0.015f && sight < 0.004f && most <= bound,
           "the trigger hand 0 (the gun is turned about it); the front hold %.1f mm and the rear sight %.1f mm at the most from where the hands alone have them; turned %.2f degrees at the most (%.2f with "
           "the hands 10 cm apart is the most there can be)",
           front * 1000, sight * 1000, most, bound);
}

// ---- W: the words ----
void CheckWords() {
    std::string left;
    const auto read = [&left](const char* text) {
        left = text;
        return stockhold::TakeLines(left.data());
    };
    const char* const three = "a 1\nstockhold 1\r\nsteer 35 65\n";
    const stockhold::Words on = read(three);
    const bool taken = left.find("stockhold") == std::string::npos && left.find("a 1\n") == 0 && left.find("steer 35 65\n") != std::string::npos && left.size() == std::strlen(three);
    const stockhold::Words none = read("knifehand 1\n"), four = read("  stockhold 1 0.6 0.8 12"), off = read("stockhold 0 0.5"),
                           comment = read("# stockhold 1\n// stockhold 1\nstockholder 1\n"), wild = read("stockhold 1 9 -3 900\nstocklog 1\n"), bad = read("stockhold 1 , 0.2");
    const bool nullOff = !stockhold::TakeLines(nullptr).on;
    Report("W1", "off without its line", !none.on && !none.log && !comment.on && nullOff && !stockhold::kOnByDefault, "none %d, commented out %d, no file %d", none.on, comment.on, !nullOff);
    Report("W2", "on, its numbers",
           on.on && on.strength == 1.0f && on.climb == 1.0f && std::fabs(on.reach - 0.08f) < 1e-6f && four.on && std::fabs(four.strength - 0.6f) < 1e-6f && std::fabs(four.climb - 0.8f) < 1e-6f &&
               std::fabs(four.reach - 0.12f) < 1e-6f && !off.on,
           "alone: strength %.2f, climb %.2f, %.0f cm; 1 0.6 0.8 12: %.2f, %.2f, %.0f cm", on.strength, on.climb, on.reach * 100, four.strength, four.climb, four.reach * 100);
    Report("W3", "kept within what makes sense", wild.on && wild.log && wild.strength == 1.0f && wild.climb == 0.0f && std::fabs(wild.reach - 0.30f) < 1e-6f && bad.on && bad.strength == 1.0f,
           "9 -3 900: %.1f %.1f %.0f cm", wild.strength, wild.climb, wild.reach * 100);
    Report("W4", "its line taken out for the readers after it", taken, "%s", taken ? "blanks in its place, the others kept" : "WRONG");
    // The strength: none gives nothing, half gives half.
    Sim z, h, w;
    z.words.strength = 0.0f, h.words.strength = 0.5f;
    z.words.climb = h.words.climb = w.words.climb = 0.8f;
    Rig r;
    z.Settle(r), h.Settle(r), w.Settle(r);
    for (int i = 1; i <= 40; ++i) {
        const Rig now = r.With(r.rear + V{0.0002f * i, 0, 0}, r.Front());
        z.Step(now), h.Step(now), w.Step(now);
    }
    Report("W5", "the strength and the climb",
           z.out.weight == 0.0f && std::memcmp(&z.before, &z.after, sizeof(Quat)) == 0 && std::fabs(h.Off() * 2.0f - w.Off()) < 0.01f && w.Off() > 0.1f &&
               std::fabs(stockhold::ClimbOf(w.words, w.out) - 0.8f) < 1e-4f && std::fabs(stockhold::ClimbOf(h.words, h.out) - 0.8f) < 1e-4f && stockhold::ClimbOf(z.words, z.out) == 1.0f,
           "0: nothing, to the bit; 0.5: %.3f degrees of the whole's %.3f; the climb x%.2f with 0.8", h.Off(), w.Off(), stockhold::ClimbOf(w.words, w.out));
}

// ---- X: bad input, frame rates, time, wiring ----
void CheckRest() {
    stockhold::In plain;  // a gun straight ahead at the right shoulder
    plain.dt = kDt, plain.gun = 1, plain.held = plain.two = true;
    plain.turn[0] = -1, plain.turn[4] = 1, plain.turn[8] = -1;
    plain.butt[2] = -0.23f, plain.front[2] = 0.26f;
    plain.at[0] = 0.05f, plain.at[1] = -0.05f, plain.at[2] = -0.25f;
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        int bad = 0;
        for (int k = 0; k < 9; ++k) {
            Sim s;
            Rig r;
            s.Settle(r, 40);
            stockhold::In f = plain;
            if (k < 3)
                f.dt = k == 0 ? -1.0f : k == 1 ? nan : 9.0f;
            float* const spoil[] = {&f.front[2], &f.front[2], &f.at[0], &f.neck[1], &f.yaw, &f.turn[4]};
            if (k >= 3)
                *spoil[k - 3] = k == 4 ? -0.23f : nan;  // (4: the front hand on the butt: no line)
            for (int i = 0; i < 30; ++i) {
                const stockhold::Out o = stockhold::Update(s.words, f, s.state);
                bad += !(std::isfinite(o.weight) && std::isfinite(o.turn.x) && std::isfinite(o.turn.y) && std::isfinite(o.turn.z) && std::isfinite(o.turn.w) && std::isfinite(o.degrees));
            }
            s.Settle(r, 60);
            bad += !(std::isfinite(s.lineAfter.x) && s.out.weight > 0.999f);  // (and well again after)
        }
        Report("X1", "numbers that aren't", bad == 0, "%d frames with one passed on, or not well again after", bad);
    }
    {
        double least = 1.0, most = 0.0;
        for (const float rate : {36.0f, 60.0f, 90.0f, 120.0f}) {
            Sim s;
            s.dt = 1.0f / rate, s.noiseM = 0.0003f, s.noiseDeg = 0.1f;
            Rig r;
            s.Settle(r, static_cast<int>(rate));
            Scatter b, a;
            for (int i = 0; i < rate * 30; ++i)
                s.Step(r), b.Add(s.lineBefore), a.Add(s.lineAfter);
            least = std::min(least, a.Rms() / b.Rms()), most = std::max(most, a.Rms() / b.Rms());
        }
        Report("X2", "at 36, 60, 90 and 120 frames a second", most < 0.55, "%.0f to %.0f%% of the scatter left (55)", least * 100, most * 100);
    }
    {
        stockhold::State state;
        stockhold::Words words;
        words.on = true;
        stockhold::In f = plain;
        volatile float sink = 0.0f;
        double us = 1e9;  // (the best of a hundred goes: other programs run beside this one)
        for (int go = 0; go < 100; ++go) {
            const auto from = std::chrono::steady_clock::now();
            for (int i = 0; i < 5000; ++i) {
                f.at[0] = 0.05f + (i & 7) * 0.0001f;
                sink = sink + stockhold::Update(words, f, state).weight;
            }
            us = std::min(us, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count() / 5000);
        }
        Report("X3", "the time a frame takes", us < 3.0, "%.3f us (< 3)", us);
    }
    std::string hands, skin, recoil, run;
    if (!Slurp("src\\hands.cpp", hands) || !Slurp("src\\skin.cpp", skin) || !Slurp("src\\recoilrun.cpp", recoil) || !Slurp("src\\stockrun.cpp", run)) {
        Report("X4", "the sources read", false, "src\\hands.cpp, skin.cpp, recoilrun.cpp or stockrun.cpp NOT FOUND");
        return;
    }
    const auto count = [](const std::string& in, const char* what) {
        int n = 0;
        for (size_t at = in.find(what); at != std::string::npos; at = in.find(what, at + 1))
            ++n;
        return n;
    };
    const size_t steady = hands.find("stockrun::Steady(steer::Update(g_steerIn, g_steer), g_steerIn,"), cleared = hands.find("    g_steerIn = steer::Input{};\n", steady),
                 kick = hands.find("kin.climb = stockrun::Climb();"), step = hands.find("recoilrun::Step(kin)");
    const bool wired = steady != std::string::npos && cleared != std::string::npos && kick != std::string::npos && step != std::string::npos && steady < cleared && cleared < kick && kick < step &&
                       count(hands, "steer::Update(") == 1;
    const size_t read = skin.find("stockrun::ReadWords(text);");
    const bool words = count(skin, "stockrun::ReadWords(text);") == 1 && count(skin, "stockrun::ReadWords(nullptr);") == 1 &&
                       skin.find("for (char* line = text; line && *line;) {", read) != std::string::npos;
    const bool climb = count(recoil, "g_values.driftScale * in.climb") == 1;
    const bool cheap = run.find("if (!g_any.load(std::memory_order_relaxed))\n        return s;") != std::string::npos;
    Report("X4", "the wiring", wired && words && climb && cheap, "the steer's turn through it, before the kick (%d); the words, before the reader's chain (%d); the climb (%d); off, one load (%d)", wired, words,
           climb, cheap);
}

}  // namespace

int main() {
    std::printf("stocktest: src/stockhold.h, the butt at the shoulder steadying a gun held in both hands, at 72 frames a second\n");
    CheckScatter();
    CheckSwings();
    CheckInAndOut();
    CheckLost();
    CheckLeft();
    CheckGuns();
    CheckHand();
    CheckWords();
    CheckRest();
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
