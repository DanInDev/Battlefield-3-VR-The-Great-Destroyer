// Lying down, the game's own limit on a turn told from a scripted one (src/pronelimit.h, as aim.cpp, input.cpp and xr_runtime.cpp run it, with src/aimrules.h's JudgeJump and
// src/walkturn.h), without the game.
//
// The game's side here is what the owner's logs of 2026-12-22 show: 30 ticks a second; a lying soldier's view free some 35 degrees each way of his body, his body after it at
// 120 degrees a second (the camera's 118 to 127 while the stick turned 248), the look yaw put back to that at each tick.
//   p1  the word
//   p2  lying, the stick held full right 1.5 s, full left 2.5 s, short flicks, up and walking, the left stick forward all the while, at 30 to 144 pictures and at every turn speed
//       VR SETTINGS has: no scripted moment; as before one, its jumps the log's; the walk where the head looks but for the tick a limit begins in; the look never far ahead;
//       caught up at the end
//   p3  something beside him that never lets go, at 30, 72 and 144, his head still and swaying, then up and walking: the stick let go of, gun and rounds the same way again within a
//       third of a second; held on, 2 degrees off and still; pushed again, no further than a tick's turn; the way back at full speed at once, said once
//   p3s snaps of 45, free and beside the wall
//   p3h the hand turned past the wall with no stick: nothing given back, the world stays
//   p4  every "turned the look yaw itself" of the two logs: the three lying ones no moment, the 19 others in the same picture as before, whatever the weapon's word says; the
//       12 lone jumps put back to the hand, all standing, as before
//   p5  lying as a scene begins (the game has the look by the weapon's word): in the same picture as before; as it gives it back too
//   p6  the weapon's word not read: put back the way he came from is the limit, turned any other way a scene's
//   p7  a scripted moment's quiet: his own turns by the game's mouse don't begin it anew, the game's do; the game holding the look and letting go of it as he turns; a fist fight
//   p8  walkturn: by the facing told; a scripted moment's only where it's further off than a build's lag; without it bit for bit as before
//   p9  the walk measured for the log
//   p10 the wiring in src
//   p11 the look walked to still doubted while his body is behind it: one the game doesn't read let go of, the right one never
// Usage: pronelimittest   (the exit code is the number of failed checks)

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "../src/aimback.h"
#include "../src/aimrules.h"
#include "../src/pronelimit.h"
#include "../src/walkturn.h"

namespace {

int g_failed = 0, g_counted = 0;
void Report(const char* id, bool pass, const char* what, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

constexpr float kDeg = 57.29578f;
using pronelimit::Gap;
using pronelimit::kTwoPi;

// The game: where he faces after each tick.
struct Game {
    float body = 0.0f, faces = 0.0f;
    bool lying = true;
    float wallRight = 1e9f;  // his body turns no further right than this (from 0)
    void Tick(float slot, float dt) {
        if (!lying) {
            body = faces = slot;
            return;
        }
        constexpr float kFreeView = 35.0f / kDeg;
        const float ahead = Gap(slot, body), over = std::fabs(ahead) - kFreeView;
        if (over > 0.0f)
            body += std::copysign(std::fmin(over, 120.0f / kDeg * dt), ahead);
        body = std::fmin(body, wallRight);
        faces = body + std::clamp(Gap(slot, body), -kFreeView, kFreeView);
    }
};

struct Played {
    int scenes = 0, sceneAt = -1;
    float jump = 0.0f, jumpAtScene = 0.0f;  // the first jump over 10 degrees, and the one the moment began at
    int walked = 0, late = 0, wide = 0;     // ticks walked; ... those a limit began in; the others more than 2 degrees off the head's line
    float worst = 0.0f, worstFirst = 0.0f, worstWas = 0.0f, ahead = 0.0f, endGap = 0.0f, ripple = 0.0f, back = 1.0f;
    int stuck = 0, begun = 0, caught = 0;
    float rest = 0.0f, held = 0.0f, again = 0.0f;  // the gun right of where the game faces (the wall's side) with the stick let go of 0.35 s and more, held 0.6 s and more; in a second push
    int rising = 0;         // ticks over 2 degrees in the 0.1 s after he's up (here he's up at once, his body all the way round with it)
    int walls = 0;          // caught up with the body held
    float handled = 0.0f;   // the most the view was turned with no stick
};
struct How {
    double fps = 72.0, seconds = 10.0, upAt = 7.0;
    float wallRight = 1e9f, speed = 248.0f, sway = 1.0f, snap = 0.0f, push = 0.0f;  // push: the hand turned right by this from 1 s to 2 s and back at 4 s
};

// One go: the mod's frames at fps, the stick (-1 left to 1 right) by the time.
template <class Stick>
Played Play(bool on, const How& how, Stick&& stick) {
    const double fps = how.fps, seconds = how.seconds, upAt = how.upAt;
    const float wallRight = how.wallRight;
    pronelimit::g_word.store(on ? 1 : 0);
    double pushedAt = -9.0, letGoAt = 0.0;
    float xWas = 0.0f;
    int pushes = 0;
    Played p;
    Game game;
    game.wallRight = wallRight;
    pronelimit::Limit limit;
    aimrules::JumpWatch jumps;
    float slot = 0.0f, target = 0.0f, turned = 0.0f, lastStep = 0.0f;
    float walkTurn = 0.0f, headLine = 0.0f;  // as the game last had them
    double nextTick = 0.0, lastTick = 0.0;
    bool wasOff = false;
    for (int frame = 0; frame < static_cast<int>(seconds * fps); ++frame) {
        const double t = frame / fps;
        const uint64_t now = 1000000 + static_cast<uint64_t>(t * 1000.0);
        game.lying = t < upAt;
        // The game's ticks since the last frame, on what the mod last wrote and sent.
        for (; nextTick <= t; nextTick += 1.0 / 30.0) {
            const float asked = slot;
            game.Tick(slot, static_cast<float>(nextTick - lastTick));
            lastTick = nextTick;
            slot = game.faces;
            if (frame) {
                // He walks along where he faces, the stick turned by walkTurn; the head's line is that picture's.
                const float off = std::fabs(Gap(walkturn::WalkLine(game.faces, walkTurn), headLine)) * kDeg;
                const bool isOff = std::fabs(Gap(asked, game.faces)) * kDeg > 0.5f;
                ++p.walked;
                p.worstWas = std::fmax(p.worstWas, std::fabs(Gap(asked, game.faces)) * kDeg);
                if (isOff && !wasOff)
                    ++p.late, p.worstFirst = std::fmax(p.worstFirst, off);
                else if (t >= upAt && t < upAt + 0.1)
                    p.rising += off > 2.0f;
                else
                    p.worst = std::fmax(p.worst, off), p.wide += off > 2.0f;
                wasOff = isOff;
            }
        }
        // aim.cpp's frame.
        const float headYaw = how.sway * 0.25f * static_cast<float>(std::sin(1.7 * t));  // (OpenXR's, left positive)
        const float hand = headYaw + how.sway * 0.1f * static_cast<float>(std::sin(2.9 * t)) - how.push * static_cast<float>(std::clamp(t < 3.0 ? t - 1.0 : 5.0 - t, 0.0, 1.0));
        if (frame) {
            float moved = Gap(slot, target);
            pronelimit::Frame f;
            f.now = now, f.read = slot, f.written = target, f.lying = game.lying, f.held = 0;
            if (limit.Step(f))
                moved = 0.0f;
            p.begun += limit.say == pronelimit::Say::kBehind, p.stuck += limit.say == pronelimit::Say::kStuck, p.caught += limit.say == pronelimit::Say::kCaughtUp;
            p.walls += limit.say == pronelimit::Say::kCaughtUp && limit.Still();
            if (std::fabs(moved) * kDeg > 10.0f && p.jump == 0.0f)
                p.jump = std::fabs(moved) * kDeg;
            if (aimrules::JudgeJump(jumps, moved, true, true, now) == aimrules::Jump::kScripted) {
                if (!p.scenes++)
                    p.sceneAt = frame, p.jumpAtScene = std::fabs(moved) * kDeg;
                if (!on)
                    return p;  // (as before: from here on the moment's)
            }
        }
        const float x = stick(t);
        const float turn = how.snap > 0.0f ? (x != 0.0f && xWas == 0.0f ? -x * how.snap / kDeg : 0.0f) : -x * how.speed / kDeg / static_cast<float>(fps);
        const float allowed = limit.Allow(turn, -1.0f, how.snap > 0.0f);
        if (x != 0.0f && xWas == 0.0f)
            pushedAt = t, ++pushes;
        if (x == 0.0f && xWas != 0.0f)
            letGoAt = t;
        xWas = x;
        if (x == 0.0f)
            p.handled = std::fmax(p.handled, std::fabs(allowed) * kDeg);
        const float off = Gap(target, game.faces) * kDeg;  // (as the last picture had the gun)
        if (frame > 0 && game.lying && x == 0.0f && t - letGoAt > 0.35)
            p.rest = std::fmax(p.rest, off);
        if (frame > 0 && game.lying && x > 0.0f && t - pushedAt > 0.6)
            p.held = std::fmax(p.held, off);
        if (frame > 0 && game.lying && x > 0.0f && pushes > 1)
            p.again = std::fmax(p.again, off);
        turned += allowed;
        if (frame > 0 && x != 0.0f && limit.on && std::fabs(limit.gap) * kDeg > 25.0f && lastStep * allowed > 0.0f)
            p.ripple = std::fmax(p.ripple, std::fabs(std::fabs(allowed) - std::fabs(lastStep)) * kDeg);
        if (wallRight < 1e8f && x < 0.0f && limit.gap > 0.0f && turn != 0.0f)
            p.back = std::fmin(p.back, std::fabs(allowed / turn));  // (1 too with nothing left between them)
        lastStep = allowed;
        target = -(hand + turned);
        target -= kTwoPi * std::floor(target / kTwoPi);
        slot = target;
        // xr_runtime.cpp's walk.
        walkturn::Frame w;
        w.head = headYaw, w.look = w.written = true, w.hand = hand, w.haveBody = true, w.body = std::remainder(target + hand, kTwoPi);
        if (limit.on)
            w.faced = true, w.faces = limit.Faces(target);
        walkTurn = walkturn::Turn(w), headLine = walkturn::HeadLine(w.body, w.head);
        p.ahead = std::fmax(p.ahead, std::fabs(limit.gap) * kDeg);
        p.endGap = std::fabs(limit.on ? limit.gap : 0.0f) * kDeg;
    }
    return p;
}

float Turns(double t) {
    return t < 0.5 ? 0.0f : t < 2.0 ? 1.0f : t < 2.6 ? 0.0f : t < 5.1 ? -1.0f : t < 5.6 ? 0.0f : t < 5.9 ? 1.0f : t < 6.2 ? 0.0f : t < 6.6 ? -1.0f : t < 7.4 ? 1.0f : 0.0f;
}

void Word() {
    using pronelimit::ReadWord;
    using pronelimit::g_word;
    char off[] = "fov 1\r\npronelimit 0\r\nrest 2\r\n", alone[] = "pronelimit", other[] = "xpronelimit 0\npronelimits 0\n";
    ReadWord(nullptr);
    const bool none = g_word.load() == 1;
    ReadWord(off);
    const bool zero = g_word.load() == 0 && !std::strstr(off, "pronelimit") && std::strstr(off, "fov 1\r") && std::strstr(off, "rest 2\r");
    ReadWord(alone);
    const bool one = g_word.load() == 1;
    ReadWord(other);
    const bool others = g_word.load() == 1 && std::strstr(other, "xpronelimit 0");
    Report("p1", none && zero && one && others, "the word: on with no line, 0 puts the old way back, its line taken out, no other word's", "%d %d %d %d", none, zero, one, others);
}

void Lying() {
    struct Row {
        double fps;
        float speed;
    };
    for (const Row& row : {Row{60.0, 248.0f}, Row{72.0, 248.0f}, Row{90.0, 248.0f}, Row{144.0, 248.0f}, Row{30.0, 266.0f}, Row{30.0, 360.0f}, Row{36.0, 266.0f}, Row{36.0, 360.0f}, Row{72.0, 360.0f}}) {
        const double fps = row.fps;
        How how;
        how.fps = fps, how.speed = row.speed;
        const Played was = Play(false, how, Turns), is = Play(true, how, Turns);
        Report("p2", was.scenes == 1 && was.jumpAtScene > 18.0f && is.scenes == 0 && is.wide == 0 && is.worst <= 2.0f && is.rising <= 3 && is.worstFirst <= (row.speed > 300.0f ? 12.0f : 8.0f) && is.ahead < 50.0f && is.endGap == 0.0f &&
                         is.ripple < 0.3f * row.speed / static_cast<float>(fps) && is.caught >= 2,
               "lying, full turns both ways, up, walking: no scripted moment, the walk where the head looks",
               "%.0f a second, %.0f degrees: before, a moment at %.1f degrees (the first jump %.1f); now %d. The walk's worst %.2f degrees over %d ticks (%d over 2), in the %d ticks a limit began in %.2f; "
               "by the yaw written it was up to %.1f off. The look at most %.1f ahead of him, %d of %d times said caught up with; the stick's turn even to %.2f degrees a picture; up in the middle of a turn, %d ticks off",
               fps, row.speed, was.jumpAtScene, was.jump, is.scenes, is.worst, is.walked, is.wide, is.late, is.worstFirst, is.worstWas, is.ahead, is.caught, is.begun, is.ripple, is.rising);
    }
}

// The stick right 1.5 s into the wall, let go of, pushed again 0.5 s, let go of, left, and from 7 s on up and walking.
float IntoWall(double t) {
    return t < 0.5 ? 0.0f : t < 2.0 ? 1.0f : t < 3.5 ? 0.0f : t < 4.0 ? 1.0f : t < 5.5 ? 0.0f : t < 5.9 ? -1.0f : 0.0f;
}

void Wall() {
    for (const double fps : {30.0, 72.0, 144.0})
        for (const float sway : {0.0f, 1.0f}) {
            How how;
            how.fps = fps, how.sway = sway, how.wallRight = 10.0f / kDeg;
            const Played p = Play(true, how, IntoWall);
            const bool still = sway == 0.0f;
            Report("p3", p.scenes == 0 && p.back == 1.0f && p.endGap == 0.0f && (!still || (p.rest < 1.0f && p.held < 3.0f && p.again < 0.034f * how.speed + how.speed / static_cast<float>(fps) + 2.1f && p.walls >= 1 && p.ahead < 40.0f && p.worst < 2.1f)) &&
                             (still || (p.ahead < 60.0f && p.worst < 4.1f)),
                   "something beside him that never lets go of his body, then up and walking",
                   "%.0f a second, head and hand %s: %d moments; the look %.1f degrees past at the most; the gun off the rounds with the stick let go of %.2f, held that way %.2f, pushed again %.1f; "
                   "said %d + %d; back the other way at %.0f%% at once; the walk's worst %.2f",
                   fps, still ? "still" : "swaying", p.scenes, p.ahead, p.rest, p.held, p.again, p.stuck, p.walls, p.back * 100.0f, p.worst);
        }
    // Held against it for 3.5 s, his head and hand still: said once.
    How how;
    how.sway = 0.0f, how.wallRight = 10.0f / kDeg, how.upAt = 1e9;
    const Played on = Play(true, how, [](double t) { return t > 0.5 && t < 4.0 ? 1.0f : 0.0f; });
    Report("p3", on.stuck == 1 && on.walls == 1 && on.rest < 1.0f && on.held < 3.0f, "the stick held against it 3.5 s", "said %d time; %.2f degrees off the rounds meanwhile, %.2f after",
           on.stuck, on.held, on.rest);
    // Snaps of 45 degrees.
    for (const double fps : {30.0, 72.0}) {
        How snap;
        snap.fps = fps, snap.sway = 0.0f, snap.snap = 45.0f;
        const auto two = [](double t) { return (t > 1.0 && t < 1.1) || (t > 2.0 && t < 2.1) ? 1.0f : t > 3.0 && t < 3.1 ? -1.0f : 0.0f; };
        const Played open = Play(true, snap, two);
        snap.wallRight = 10.0f / kDeg;
        const Played wall = Play(true, snap, two);
        Report("p3s", open.scenes == 0 && open.rest < 0.6f && open.walls == 0 && wall.scenes == 0 && wall.rest < 1.0f && wall.walls >= 1, "snaps of 45 degrees lying",
               "%.0f a second: free, %.1f degrees ahead at the most, %.2f left after 0.35 s; beside the wall %.1f, %.2f, %d times given back", fps, open.ahead, open.rest, wall.ahead, wall.rest, wall.walls);
    }
    How hand;
    hand.sway = 0.0f, hand.push = 75.0f / kDeg, hand.wallRight = 10.0f / kDeg, hand.upAt = 1e9;
    const Played turned = Play(true, hand, [](double) { return 0.0f; });
    Report("p3h", turned.scenes == 0 && turned.handled == 0.0f && turned.endGap == 0.0f, "the hand turned past the wall, no stick: the world stays", "the view turned by %.3f degrees; %.1f past at the most",
           turned.handled, turned.ahead);
}

// The two logs' moments: when, lying, a gun in hand (the lines tell it: with one, a lone jump is said first), the first jump and the one it began at (degrees).
struct Moment {
    const char* at;
    bool lying, armed;
    float first, last;
    const char* what;
};
constexpr Moment kMoments[] = {
    {"17:41:11.351", false, true, 62.7f, 63.2f, "a scripted camera 0.28 s after the first jump"},
    {"17:51:37.316", true, true, 15.1f, 28.6f, "lying, no scene: 3.6 s"},
    {"18:06:04.342", false, true, 10.3f, 24.9f, "a scripted camera 0.26 s after"},
    {"18:07:38.660", false, true, 14.5f, 28.6f, "a scripted camera 0.26 s after"},
    {"18:12:20.547", false, true, 103.4f, 104.2f, "a scripted camera 0.29 s after"},
    {"18:14:11.407", false, true, 10.9f, 24.3f, "a scripted camera 0.17 s after"},
    {"18:15:34.918", false, true, 12.4f, 20.4f, "a scripted camera 0.18 s after"},
    {"18:27:56.267", false, true, 10.9f, 20.4f, "a scripted camera 0.15 s after"},
    {"18:32:22.728", false, true, 12.2f, 34.1f, "a scripted camera 0.13 s after"},
    {"18:37:18.684", false, true, 128.1f, 127.8f, "a scripted camera 0.28 s after"},
    {"19:10:10.227", false, true, 14.0f, 13.6f, "crouched, a scripted camera 0.24 s after"},
    {"19:20:20.072", false, false, 36.5f, 36.5f, "no gun, a scripted camera 0.28 s after"},
    {"21:56:17.342", false, true, 17.8f, 39.1f, "a scripted camera 0.13 s after"},
    {"22:04:03.841", false, true, 27.9f, 28.4f, "a scripted camera 0.25 s after"},
    {"22:06:03.881", false, true, 138.9f, 138.3f, "a scripted camera 0.24 s after"},
    {"22:08:16.973", false, false, 10.7f, 10.7f, "no gun, a scripted camera 0.22 s after"},
    {"22:17:22.141", false, true, 19.1f, 31.6f, "a scripted camera 0.27 s after"},
    {"22:18:01.173", false, true, 11.1f, 14.3f, "a scripted camera 0.22 s after"},
    {"22:32:54.017", true, true, 10.8f, 25.3f, "lying, no scene: 4.8 s"},
    {"22:35:26.277", true, true, 20.7f, 34.8f, "lying, no scene: 8.8 s, the stick gone wrong"},
    {"22:35:44.917", false, true, 13.7f, 24.6f, "crouched, the car: the game had the look, by the weapon's word"},
    {"22:37:35.523", false, true, 10.7f, 11.0f, "a scripted camera 0.18 s after"},
};

// The frame the moment is told in, -1 never: the jumps as the log has them, one each tick (every other picture), the way his own turn came from.
int Told(const Moment& m, bool on, int held, bool lying) {
    pronelimit::g_word.store(on ? 1 : 0);
    pronelimit::Limit limit;
    aimrules::JumpWatch jumps;
    float written = 0.0f;
    for (int n = -40; n < 60; ++n) {
        const uint64_t now = 100000 + n * 14;
        const bool tick = n >= 0;  // (put back in every picture from the first jump: the log's 96 ms from it to the moment are 7 pictures, 4 of them ticks')
        const bool jumped = tick && (n % 2 == 0 || !m.armed);
        const float share = std::fmin(static_cast<float>(std::max(n, 0)) / 6.0f, 1.0f);
        const float size = (m.first + (m.last - m.first) * share) / kDeg;
        const float read = jumped ? written - size : written;
        float moved = Gap(read, written);
        pronelimit::Frame f;
        f.now = now, f.read = read, f.written = written, f.lying = lying, f.held = n >= 0 ? held : held < 0 ? -1 : 0;
        if (limit.Step(f))
            moved = 0.0f;
        if (aimrules::JudgeJump(jumps, moved, m.armed, true, now) == aimrules::Jump::kScripted)
            return n;
        written += 3.45f / kDeg;
    }
    return -1;
}

void Logs() {
    int same = 0, lyingNow = 0, lyingWas = 0, others = 0;
    for (const Moment& m : kMoments) {
        const int was = Told(m, false, 0, m.lying);
        int is[3];
        for (int h = -1; h <= 1; ++h)
            is[h + 1] = Told(m, true, h, m.lying);
        if (m.lying) {
            lyingNow += is[0] == -1 && is[1] == -1, lyingWas += was >= 0;
        } else {
            ++others;
            same += was >= 0 && is[0] == was && is[1] == was && is[2] == was;
        }
        std::printf("     %s  %-9s %5.1f to %5.1f degrees: before in picture %d, now %s (%s)\n", m.at, m.lying ? "lying" : "on foot", m.first, m.last, was,
                    m.lying ? "none, his body's limit" : is[1] == was ? "the same" : "ANOTHER", m.what);
    }
    Report("p4", same == 19 && others == 19 && lyingNow == 3 && lyingWas == 3, "every scripted moment of the owner's two logs of 2026-12-22",
           "on foot %d of %d told in the same picture as before; lying %d of 3 no moment any more (before: %d of 3)", same, others, lyingNow, lyingWas);
    // The lone jumps, put back to the hand with no moment after them, all standing (the line of the game's pose before each).
    constexpr float kLone[] = {11.2f, 10.7f, 10.7f, 10.8f, 10.5f, 12.8f, 11.1f, 12.1f, 10.0f, 11.7f, 11.1f, 12.9f};  // 17:59:32 18:04:46 18:05:07 18:06:21 18:09:41 18:20:45 18:29:13
    int lone = 0;                                                                                                   // 18:30:54 18:35:55 19:09:47 22:01:46 22:45:56
    for (const float size : kLone) {
        aimrules::Jump verdict[2] = {};
        for (int word = 0; word < 2; ++word) {
            pronelimit::g_word.store(word);
            pronelimit::Limit limit;
            aimrules::JumpWatch jumps;
            for (int n = 0; n < 40; ++n) {
                pronelimit::Frame f;
                f.now = 100000 + n * 14, f.written = 1.0f, f.read = n == 20 ? 1.0f - (size + 0.05f) / kDeg : 1.0f, f.held = 0;
                const aimrules::Jump jump = aimrules::JudgeJump(jumps, limit.Step(f) ? 0.0f : Gap(f.read, f.written), true, true, f.now);
                if (n == 20)
                    verdict[word] = jump;
            }
        }
        lone += verdict[0] == aimrules::Jump::kLone && verdict[1] == verdict[0];
    }
    Report("p4", lone == 12, "the logs' lone jumps", "%d of 12 put back to the hand as before", lone);
    int scene = 0;
    for (const Moment& m : kMoments)
        scene += Told(m, true, 1, true) == Told(m, false, 1, true);
    // The game gives the look back in the middle of its jumps: still a scene's for half a second.
    pronelimit::g_word.store(1);
    pronelimit::Limit limit;
    pronelimit::Frame f;
    f.lying = true;
    int limited = 0;
    for (int n = 0; n < 60; ++n) {
        f.now = 5000 + n * 14, f.held = n < 10 ? 1 : 0, f.written = 1.0f, f.read = n >= 10 ? 0.5f : 1.0f;
        limited += limit.Step(f) && f.now - (5000 + 9 * 14) < pronelimit::kHeldBefore;
    }
    Report("p5", scene == static_cast<int>(std::size(kMoments)) && limited == 0, "lying as a scene turns him (the game has the look by the weapon's word)",
           "%d of %d told in the same picture as before; %d pictures taken for the limit in the half second after it gave the look back", scene, static_cast<int>(std::size(kMoments)), limited);
}

void Unread() {
    pronelimit::g_word.store(1);
    const auto told = [](float turnEach, float jump) {
        pronelimit::Limit limit;
        aimrules::JumpWatch jumps;
        float written = 0.0f;
        for (int n = 0; n < 60; ++n) {
            pronelimit::Frame f;
            f.now = 9000 + n * 14, f.written = written, f.read = n >= 30 ? written + jump / kDeg : written, f.lying = true, f.held = -1;
            float moved = Gap(f.read, f.written);
            if (limit.Step(f))
                moved = 0.0f;
            if (aimrules::JudgeJump(jumps, moved, true, true, f.now) == aimrules::Jump::kScripted)
                return n - 30;
            written += turnEach / kDeg;
        }
        return -1;
    };
    const int back = told(3.45f, -20.0f), on = told(3.45f, 20.0f), still = told(0.0f, 40.0f), leap = told(3.45f, -120.0f);
    Report("p6", back == -1 && on == 3 && still == 3 && leap == 3, "the weapon's word not read: only a yaw put back the way he came from is the limit",
           "back %d; on ahead %d, with no turn of his %d, 120 degrees back %d (pictures till told)", back, on, still, leap);
}

void Quiet() {
    pronelimit::g_word.store(1);
    using pronelimit::OwnTurn;
    // The moment of 22:35:26 as it went: the look moved in 5 to 16 pictures of each second, always by his stick.
    const auto lasted = [](bool rule, bool gameHas, bool gameMoves) {
        uint64_t movedAt = 0;
        for (uint64_t t = 0; t < 12000; t += 14) {
            const uint64_t in = t % 1000;
            const bool stick = in < 300 && t < 7300;
            const uint64_t stickAt = t < 7300 ? (in < 300 ? t : t - in + 300) : 7300 - 1000 + 300;
            const float moved = stick ? 3.45f * 2.4f / kDeg * (t % 2000 < 1000 ? 1.0f : -1.0f) : 0.0f, game = gameMoves && t < 5000 ? -0.01f * (t % 2000 < 1000 ? 1.0f : -1.0f) : 0.0f;
            for (const float m : {moved, game})
                if (std::fabs(m) > 0.0005f && !(rule && OwnTurn(m, gameHas, t % 2000 < 1000 ? 1 : -1, stickAt + 1, t + 1)))
                    movedAt = t;
            if (t - movedAt >= 1500)
                return static_cast<int>(t);
        }
        return -1;
    };
    const int was = lasted(false, false, false), is = lasted(true, false, false), game = lasted(true, false, true);
    // A scene that holds the look 3 s and lets go of it, the stick held right from 2.5 s to 7 s (aimback.h's Quiet: 0.15 s then; in a fist fight 1.5): how long after the letting go it's over.
    const auto after = [](bool rule, bool fight) {
        pronelimit::g_word.store(rule ? 1 : 0);
        aimback::Follow back;
        back.taken = true;
        uint64_t movedAt = 100000;
        for (uint64_t now = 100000; now < 112000; now += 14) {
            const bool holds = now < 103000, stick = now >= 102500 && now < 107000;
            back.forced = holds ? 2 : 0;
            if (holds)
                back.forcedAt = now, back.turnHeld = true;
            const float moved = stick && !holds ? 7.0f / kDeg : holds ? 1.0f / kDeg : 0.0f;
            if (std::fabs(moved) > 0.0005f && !OwnTurn(moved, pronelimit::GameTurns(back.taken, back.forced != 0, back.forcedAt, fight, now), 1, stick ? now : now < 107000 ? 0 : 107000, now))
                movedAt = now;
            if (now - movedAt >= aimback::Quiet(back, 1500, fight))
                return static_cast<int>(now) - 103000;
        }
        return -1;
    };
    const int heldWas = after(false, false), held = after(true, false), fightWas = after(false, true), fight = after(true, true);
    pronelimit::g_word.store(1);
    Report("p7", heldWas > 4000 && held > 0 && held <= 300 && fight == fightWas, "the game lets go of the look as he turns by the stick",
           "the head aims %.2f s after it, before %.2f; in a fist fight %.2f as before %.2f", held / 1000.0, heldWas / 1000.0, fight / 1000.0, fightWas / 1000.0);
    const bool rows = OwnTurn(0.1f, false, 1, 100, 200) && !OwnTurn(-0.1f, false, 1, 100, 200) && !OwnTurn(0.1f, false, 0, 0, 200) && !OwnTurn(0.1f, false, 1, 100, 400) &&
                      !OwnTurn(0.5f, false, 1, 100, 200) && !OwnTurn(0.1f, true, 1, 100, 200) && !OwnTurn(NAN, false, 1, 100, 200);
    pronelimit::g_word.store(0);
    const bool off = !OwnTurn(0.1f, false, 1, 100, 200);
    Report("p7", was > 7500 && is <= 1514 && game > 6000 && rows && off, "a scripted moment's quiet isn't begun anew by his own stick",
           "his turns each second: over after %.1f s, before %.1f; with the game's own moves among his %.1f; rows %d, off %d", is / 1000.0, was / 1000.0,
           game / 1000.0, rows, off);
}

void Walk() {
    walkturn::Frame f;
    f.head = 0.4f, f.look = f.written = true, f.hand = -0.3f, f.held = 0.2f, f.haveBody = true, f.body = 2.0f, f.game = 1.0f;
    const bool before = walkturn::Turn(f) == walkturn::Before(f);
    f.faced = true, f.faces = 1.9f;
    const float told = walkturn::Apart(walkturn::WalkLine(f.faces, walkturn::Turn(f)), walkturn::HeadLine(f.body, f.head));
    f.look = f.written = false, f.leads = true, f.faces = 1.81f;  // (a scripted moment: the picture holds 0.2, so it takes the game to face 1.8)
    const bool lag = walkturn::Turn(f) == walkturn::Before(f);
    f.faces = 1.8f - 3.0f / kDeg;  // (3 degrees off: by the game's already)
    const float little = walkturn::Apart(walkturn::WalkLine(f.faces, walkturn::Turn(f)), walkturn::HeadLine(f.body, f.head));
    f.faces = 1.3f;
    const float led = walkturn::Apart(walkturn::WalkLine(f.faces, walkturn::Turn(f)), walkturn::HeadLine(f.body, f.head));
    f.haveBody = false;
    const bool blind = walkturn::Turn(f) == walkturn::Before(f);
    f.haveBody = true, f.faces = NAN;
    const bool nan = walkturn::Turn(f) == walkturn::Before(f);
    Report("p8", before && told < 1e-5f && lag && little < 1e-5f && led < 1e-5f && blind && nan, "the walk by the facing told, else as before bit for bit",
           "before %d; told %.6f; a scripted moment within a build's lag as before %d, 3 degrees off by the game's %.6f, 29 %.6f; no body %d, not finite %d", before, told, lag, little, led, blind, nan);
}

void Measured() {
    const auto walk = [](float off, float metresASecond, bool load) {
        pronelimit::Walked w;
        float eye[3] = {10.0f, 2.0f, -5.0f};
        for (int n = 0; n < 72 * 8; ++n) {
            const float head = 0.6f + 0.001f * n, way = head + 3.14159265f / 2 + off / kDeg;  // (the stick held right)
            eye[0] -= std::sin(way) * metresASecond / 72, eye[2] += std::cos(way) * metresASecond / 72;
            if (load && n == 100)
                eye[0] += 60.0f;
            if (w.Step(n < 72, head, 1.0f, 0.0f, true, eye, 1000 + n * 14))
                return w;
        }
        return pronelimit::Walked{};
    };
    const pronelimit::Walked straight = walk(0.0f, 3.0f, false), off = walk(20.0f, 3.0f, true), still = walk(0.0f, 0.05f, false);
    Report("p9", std::fabs(straight.Off()) * kDeg < 0.5f && straight.metres > 10.0f && std::fabs(off.Off() * kDeg - 20.0f) < 0.5f && still.metres == 0.0f, "the walk measured for the log",
           "%.1f m, %.2f degrees off; walking 20 off (a load in it) %.1f m, %.2f; hardly moving: not said (%.1f)", straight.metres, straight.Off() * kDeg, off.metres, off.Off() * kDeg,
           still.metres);
}

// aim.cpp's BackStep with the limit on: what the camera is held against is where the game faces, and the pitch written.
void Doubt() {
    const auto believed = [](bool reads, float handPitch) {
        pronelimit::g_word.store(1);
        pronelimit::Limit limit;
        aimback::Follow back;
        aimback::Place place;
        place.why = aimback::Why::kFound, place.weapon = 1, place.yaw = 16, place.atYaw = 1.0f;
        float faces = 1.0f, target = 1.0f;
        for (uint64_t now = 100000; now < 106000; now += 14) {
            pronelimit::Frame f;
            f.now = now, f.lying = true, f.held = 0, f.written = target;
            const bool tick = (now / 14) % 2 == 0;
            if (tick && reads)
                faces += std::clamp(Gap(target, faces), -4.0f / kDeg, 4.0f / kDeg);
            f.read = tick ? faces : target;
            limit.Step(f);
            aimback::Now n;
            n.now = now, n.soldier = 7, n.lookedLast = n.haveCamera = true;
            n.cameraYaw = faces, n.cameraPitch = reads ? handPitch : 0.0f;
            n.wrote = now > 101000, n.wroteYaw = limit.on ? limit.faces : target, n.wrotePitch = handPitch;
            if (back.Step(place, n) == aimback::Go::kSearch)
                return static_cast<int>(now - 100000);
            target += 248.0f * 0.014f / kDeg * (now < 104000 ? 1.0f : -1.0f) * (reads ? 0.8f : 0.05f);
        }
        return -1;
    };
    const int right = believed(true, 0.5f), wrong = believed(false, 0.5f);
    Report("p11", right == -1 && wrong > 0 && wrong < 3500, "the look walked to still doubted while his body is behind it", "the right one let go of %d (never), one the game doesn't read after %.1f s", right,
           wrong / 1000.0);
}

bool Slurp(const char* relative, std::string& out) {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string dir(self);
    dir.resize(dir.find_last_of("\\/"));
    dir.resize(dir.find_last_of("\\/") + 1);
    for (const std::string& path : {dir + relative, std::string(relative)}) {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") || !f)
            continue;
        out.clear();
        for (int c; (c = std::fgetc(f)) != EOF;)
            if (c != '\r')
                out += static_cast<char>(c);
        std::fclose(f);
        return true;
    }
    return false;
}

void Wiring() {
    std::string aim, runtime, input, skin;
    if (!Slurp("src\\aim.cpp", aim) || !Slurp("src\\xr_runtime.cpp", runtime) || !Slurp("src\\input.cpp", input) || !Slurp("src\\skin.cpp", skin)) {
        std::printf("p10  SKIP  the sources not found\n");
        return;
    }
    const auto at = [](const std::string& s, const char* what) { return s.find(what); };
    constexpr size_t no = std::string::npos;
    const bool judged = at(aim, "const bool lying = g_limit.Step(limit);") != no && at(aim, "const bool lying = g_limit.Step(limit);") < at(aim, "const aimrules::Jump jump = aimrules::JudgeJump(");
    const bool rest = at(aim, "g_turned += g_limit.Allow(turn, sign, vrmenu::SnapDegrees() > 0.0f);") != no && at(aim, "if (!pronelimit::OwnTurn(moved,") != no && at(aim, "yaw = g_limit.Faces(g_target) + g_yawOffset;") != no &&
                      at(aim, "n.wroteYaw = g_limit.on ? g_limit.faces : g_target,") != no &&
                      at(aim, "g_yawOffset != 0.0f && !g_limit.on)") != no && at(aim, "pronelimit::GameTurns(g_back.taken, g_back.forced != 0,") != no;
    const bool walk = at(runtime, "walk.faced = aim::GameFaces(walk.faces)") != no && at(runtime, "walk.faced = aim::GameFaces(walk.faces)") < at(runtime, "walkturn::Turn(walk)");
    const bool noted = at(input, "pronelimit::NoteMouseTurn(") != no && at(input, "pronelimit::g_prone.store(") != no && at(input, "pronelimit::g_stickX.store(") != no;
    const size_t read = at(skin, "aim::ReadProneWord(text);"), chain = at(skin, "for (char* line = text; line && *line;)");
    const bool word = read != no && read < chain && at(skin, "aim::ReadProneWord(nullptr);") != no;
    Report("p10", judged && rest && walk && noted && word, "the wiring", "judged before a jump is %d, aim.cpp's rest %d, the walk %d, the pose and the sticks noted %d, the word read %d", judged, rest,
           walk, noted, word);
}

}  // namespace

int main() {
    Word();
    Lying();
    Wall();
    Logs();
    Unread();
    Quiet();
    Walk();
    Measured();
    Wiring();
    Doubt();
    std::printf("%d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
