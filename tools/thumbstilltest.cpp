// The thumbs, still (weapon.txt "thumbstill"; src/thumbstill.h), without the game, at 60 to 120 readings a second:
//   f1 touches going on and off 5 to 20 times a second (a thumb rolling from the stick onto the D-pad and back) move the thumb once, and it's up again once
//   f2 a brush of 40 ms does nothing; a thumb laid down is down in a tenth of a second
//   w1 the stick pushed in every direction for 10 s, its touch dropping out and the buttons beside it touched meanwhile: the drawn hand's thumb moves by 0
//   w2 ... let go and pushed again every 0.4 s for 10 s: 0; 0.5 s after the last push it's the player's own again
//   w3 a thumb put onto the stick and pushed at once: up as it was all the way
//   w4 ... pushed any time after, the thumb half way down by then: where it was, 0; a walk begun with it on its way up too
//   w5 a stick that rests a little off its middle, short of where it walks or turns him, holds no thumb: down, up and a thumbs up as ever
//   w6 a hand on a gun aims (grip and trigger closed) while it walks: 0
//   u1 a thumb lifted: most of the way up within 0.3 s; a thumbs up (grip and trigger closed) too, even right after a walk
//   u2 a thumbs up is only that: not with the thumb on anything, not with the grip or the trigger open, not where the controller feels no thumb
//   u3 a fist made while walking closes its thumb
//   c1 every controller family: which of them feels a thumb, on what
//   c2 ... the buttons' touches left out or refused: no thumbs up where the thumb may lie on one of them
//   b1 numbers that aren't, long frames, a controller gone: never down for nothing, never stuck
//   d1 the hands' thumbs all go by it (the wiring, read from src), on without its line
// Run from the project's folder. The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

#include "../src/fingertouches.h"
#include "../src/handpose.h"
#include "../src/inputrules.h"
#include "../src/mountgun.h"
#include "../src/thumbstill.h"
#include "../src/xrprofiles.h"

namespace {

using namespace thumbstill;
int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-3s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

unsigned g_seed = 4711;
float Random() { return static_cast<float>((g_seed = g_seed * 1103515245u + 12345u) >> 8 & 0xFFFF) / 65535.0f; }

std::string ReadText(const char* path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return text;
    char buffer[65536];
    for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
        text.append(buffer, n);
    std::fclose(f);
    return text;
}

// A thumb as hands.cpp draws it: the reading eased by 0.35 a frame, folded by the grip, the left hand posed with it.
struct Drawn {
    Hand hand;
    float by = 0.0f, bones[handpose::kBones][12];
    int moves = 0;       // times it went down or up
    float moved = 0.0f;  // the most any number of the posed hand's changed in a frame
    bool have = false;
    void Step(const Sense& s, float dt, float grip = 0.0f, bool pose = false) {
        const bool was = hand.down;
        thumbstill::Step(hand, s, dt);
        moves += hand.down != was;
        by += ((hand.down ? 1.0f : 0.0f) - by) * (hand.held ? 0.0f : 0.35f);
        if (std::fabs((hand.down ? 1.0f : 0.0f) - by) < 1e-6f)
            by = hand.down ? 1.0f : 0.0f;
        if (!pose)
            return;
        handpose::Fingers f;
        f.curl[1] = f.curl[2] = f.curl[3] = grip;
        f.thumb = by * (0.6f + 0.4f * grip);
        float now[handpose::kBones][12];
        handpose::Pose(f, 1.0f, now);
        if (have)
            for (int b = 0; b < handpose::kBones; ++b)
                for (int i = 0; i < 12; ++i)
                    moved = std::max(moved, std::fabs(now[b][i] - bones[b][i]));
        std::memcpy(bones, now, sizeof(now));
        have = true;
    }
    void Run(const Sense& s, float seconds, float dt, float grip = 0.0f) {
        for (float t = 0.0f; t < seconds; t += dt)
            Step(s, dt, grip);
    }
};

Sense Feels(bool touched = false, float push = 0.0f) {
    Sense s;
    s.feels = true, s.touched = touched, s.push = push;
    return s;
}

}  // namespace

int main() {
    constexpr float kHz[4] = {60, 72, 90, 120};
    {
        int worst = 0, down = 0, runs = 0, before = 0, ups = 0;
        float longest = 0.0f;
        for (const float hz : kHz)
            for (float rate = 5.0f; rate <= 20.0f; rate += 1.0f)
                for (float share = 0.3f; share < 0.75f; share += 0.1f)
                    for (int phase = 0; phase < 5; ++phase) {
                        Drawn d;
                        bool was = false, on = false;
                        int raw = 0;
                        float next = phase * 0.2f / rate;
                        for (float t = 0.0f; t < 4.0f; t += 1.0f / hz) {
                            // (Each touch and each gap a fifth longer or shorter by chance.)
                            for (; t >= next; next += (on ? share : 1.0f - share) / rate * (0.8f + 0.4f * Random()))
                                on = !on;
                            const bool touched = on;
                            raw += touched != was, was = touched;
                            d.Step(Feels(touched), 1.0f / hz);
                        }
                        ++runs, worst = std::max(worst, d.moves), down += d.hand.down, before = std::max(before, raw);
                        float up = 0.0f;
                        for (; d.hand.down && up < 2.0f; up += 1.0f / hz)
                            d.Step(Feels(), 1.0f / hz);
                        d.Run(Feels(), 1.0f, 1.0f / hz);
                        ups += d.moves == 2, longest = std::max(longest, up);
                    }
        Report("f1", "touches on and off 5 to 20 times a second: the thumb goes down once, and up once", worst == 1 && down == runs && ups == runs && longest <= 0.28f,
               "%d runs, at most %d moves for %d of the touches', up %.0f ms after the last at most", runs, worst, before, 1000 * longest);
    }
    {
        int brushed = 0;
        float lo = 1.0f, hi = 0.0f;
        for (const float hz : kHz) {
            Drawn d;
            for (int k = 0; k < 20; ++k)
                d.Run(Feels(true), 0.04f - 0.5f / hz, 1.0f / hz), d.Run(Feels(), 0.4f, 1.0f / hz);
            brushed += d.moves;
            float t = 0.0f;
            for (; !d.hand.down && t < 1.0f; t += 1.0f / hz)
                d.Step(Feels(true), 1.0f / hz);
            lo = std::min(lo, t), hi = std::max(hi, t);
        }
        Report("f2", "a brush does nothing, a thumb laid down goes down", brushed == 0 && lo >= kDownAfter - 1e-4f && hi < 0.1f, "%d moves for 80 brushes; down after %.0f to %.0f ms", brushed, 1000 * lo, 1000 * hi);
    }
    {
        // From a thumb down, and from one up; either grip.
        float moved = 0.0f;
        int moves = 0, runs = 0, after = 0;
        for (const float hz : kHz)
            for (const bool from : {false, true})
                for (const float grip : {0.0f, 0.3f, 1.0f}) {
                    Drawn d;
                    if (from)
                        d.Run(Feels(true), 1.0f, 1.0f / hz, grip);
                    else
                        d.Run(Feels(), 1.0f, 1.0f / hz, grip);
                    d.moves = 0;
                    for (float t = 0.0f; t < 10.0f; t += 1.0f / hz) {
                        // (Round every direction, from a little over to all the way, its touch lost now and then, a button or the D-pad beside it felt.)
                        const float reach = 0.2f + 0.8f * std::fabs(std::sin(t * 1.7f)), x = reach * std::cos(t * 2.0f), y = reach * std::sin(t * 2.0f);
                        Sense s = Feels(Random() < 0.6f, std::hypot(x, y));
                        s.squeeze = grip;
                        d.Step(s, 1.0f / hz, grip, true);
                    }
                    moves += d.moves, moved = std::max(moved, d.moved), after += d.hand.down != from, ++runs;
                }
        Report("w1", "the stick pushed every way for 10 s: the thumb's bend changes by 0", moves == 0 && moved == 0.0f && after == 0, "%d runs, %d moves, %.6f the most any bone's number changed in a frame", runs, moves, moved);
    }
    {
        int moves = 0;
        float moved = 0.0f, lo = 9.0f, hi = 0.0f;
        for (const float hz : kHz)
            for (const bool from : {false, true}) {
                Drawn d;
                d.Run(Feels(from), 1.0f, 1.0f / hz);
                d.moves = 0;
                for (float t = 0.0f; t < 10.0f; t += 1.0f / hz) {
                    const bool pushed = std::fmod(t, 0.9f) < 0.5f;
                    // (Let go of, the thumb leaves it, or lies on it: the other way than it's drawn.)
                    d.Step(Feels(pushed || !from, pushed ? 0.8f : 0.0f), 1.0f / hz, 0.0f, true);
                }
                moves += d.moves, moved = std::max(moved, d.moved);
                d.Step(Feels(true, 0.8f), 1.0f / hz);
                float t = 0.0f;
                for (; d.hand.down == from && t < 2.0f; t += 1.0f / hz)
                    d.Step(Feels(!from), 1.0f / hz);
                lo = std::min(lo, t), hi = std::max(hi, t);
            }
        Report("w2", "let go of and pushed again: 0; half a second after the last push the player's own again", moves == 0 && moved == 0.0f && lo > 0.48f && hi < 0.55f, "%d moves, %.6f; then after %.2f to %.2f s", moves, moved, lo, hi);
    }
    {
        int moves = 0;
        for (const float hz : kHz) {
            Drawn d;
            d.Run(Feels(), 1.0f, 1.0f / hz);
            d.Run(Feels(true), 0.03f, 1.0f / hz);
            d.Run(Feels(true, 0.6f), 5.0f, 1.0f / hz);
            moves += d.moves;
        }
        Report("w3", "onto the stick and off at once: as it was", moves == 0, "%d moves", moves);
    }
    {
        float moved = 0.0f;
        int runs = 0, halfway = 0, after = 0;
        for (const float hz : kHz)
            for (const bool down : {true, false})
                for (int frames = 0; frames < 60; ++frames) {
                    const float dt = 1.0f / hz;
                    Drawn d;
                    d.Run(Feels(!down), 1.0f, dt);
                    for (int i = 0; i < frames; ++i)
                        d.Step(Feels(down), dt, 0.0f, true);
                    halfway += d.by > 0.05f && d.by < 0.95f;
                    // (Pushed: nothing of it moves from the first frame on, for as long as he walks and just after.)
                    d.Step(Feels(true, 0.9f), dt, 0.0f, true);
                    d.moved = 0.0f;
                    const float at = d.by;
                    for (float t = 0.0f; t < 3.0f; t += dt)
                        d.Step(Feels(true, 0.9f), dt, 0.0f, true);
                    for (float t = 0.0f; t < 0.45f; t += dt)
                        d.Step(Feels(down), dt, 0.0f, true);
                    moved = std::max(moved, std::max(d.moved, std::fabs(d.by - at)));
                    d.Run(Feels(down), 1.0f, dt);
                    after += d.by == (down ? 1.0f : 0.0f), ++runs;
                }
        Report("w4", "pushed with the thumb half way: it stays there, and goes on once he stands", moved == 0.0f && halfway > 20 && after == runs, "%d runs, %d of them half way, %.6f moved, %d right after", runs, halfway, moved, after);
    }
    {
        int wrong = 0, runs = 0;
        for (const float hz : kHz)
            for (int side = 0; side < 2; ++side)
                for (const float rest : {0.05f, 0.13f, side ? 0.19f : 0.145f}) {
                    const float dt = 1.0f / hz;
                    Drawn d;
                    Sense s = Feels(false, rest);
                    s.least = kPushed[side];
                    d.Run(s, 1.0f, dt);
                    s.touched = true;
                    d.Run(s, 0.1f, dt);
                    const bool down = d.hand.down;
                    s.touched = false;
                    d.Run(s, 0.28f, dt);
                    const bool up = !d.hand.down;
                    s.pull = s.squeeze = 1.0f;
                    d.Run(s, 0.28f, dt);
                    wrong += !(down && up && Up(d.hand) && !d.hand.held), ++runs;
                    s.push = kPushed[side] + 0.02f;
                    d.Step(s, dt);
                    wrong += Up(d.hand);  // (really pushed: the thumb's on it)
                }
        const bool same = kPushed[0] == inputrules::kMoveDeadZone && mountgun::StickAmount(kPushed[1]) == 0.0f && mountgun::StickAmount(kPushed[1] + 0.001f) > 0.0f;
        Report("w5", "a stick resting short of walking or turning holds no thumb", wrong == 0 && same, "%d runs, %d wrong; pushed from %.2f and %.2f, the walk's and the turn's own: %d", runs, wrong, kPushed[0], kPushed[1], same);
    }
    {
        int moves = 0, fists = 0, stood = 0;
        float moved = 0.0f;
        for (const float hz : kHz) {
            const float dt = 1.0f / hz;
            for (const bool empty : {false, true}) {
                Drawn d;
                d.Run(Feels(), 1.0f, dt);
                Sense s = Feels(true, 1.0f);
                s.empty = empty, s.squeeze = 1.0f;
                d.Run(s, 1.0f, dt);
                d.moves = 0;
                for (int i = 0; i < 600; ++i) {
                    s.pull = i / 60 % 2 ? 1.0f : 0.0f;  // (aims and lets go of it)
                    d.Step(s, dt, 0.0f, true);
                }
                if (empty)
                    fists += d.moves;
                else
                    moves += d.moves, moved = std::max(moved, d.moved);
                s.push = 0.0f, s.pull = 1.0f;
                d.Run(s, 0.6f, dt);
                stood += d.hand.down;
            }
        }
        Report("w6", "a hand on a gun aims while it walks: 0; an empty one makes its fist", moves == 0 && moved == 0.0f && fists == 4 && stood == 8, "on a gun %d moves, %.6f; empty %d for 4 walks; standing down %d of 8", moves, moved, fists, stood);
    }
    {
        float left = 0.0f, fist = 0.0f, walked = 0.0f;
        for (const float hz : kHz) {
            const float dt = 1.0f / hz;
            Drawn d;
            d.Run(Feels(true), 1.0f, dt);
            d.Run(Feels(), 0.3f - 0.5f * dt, dt);
            left = std::max(left, d.by);
            // A thumbs up from a fist, standing; and right after walking.
            for (const bool walk : {false, true}) {
                Drawn e;
                Sense s = Feels(true, walk ? 1.0f : 0.0f);
                s.pull = s.squeeze = walk ? 0.0f : 1.0f;
                e.Run(s, 1.0f, dt, s.squeeze);
                s.touched = false, s.push = 0.0f, s.pull = 0.9f, s.squeeze = 0.8f;
                float up = 0.0f;
                for (; !(Up(e.hand) && !e.hand.down) && up < 2.0f; up += dt)
                    e.Step(s, dt, 1.0f);
                (walk ? walked : fist) = std::max(walk ? walked : fist, up);
            }
        }
        Report("u1", "a thumb lifted goes up within 0.3 s; a thumbs up is told, even right after a walk", left < 0.5f && fist <= 0.3f && walked <= 0.3f, "%.2f of its fold left after 0.3 s; a thumbs up after %.0f ms, after a walk %.0f", left,
               1000 * fist, 1000 * walked);
    }
    {
        const auto up = [](bool feels, bool touched, float push, float pull, float squeeze) {
            Hand h;
            Sense s;
            s.feels = feels, s.touched = touched, s.push = push, s.pull = pull, s.squeeze = squeeze;
            bool any = false;
            for (int i = 0; i < 144; ++i)
                Step(h, s, 1.0f / 72), any = any || Up(h);
            return any;
        };
        // (Loosened a little it's still one; opened it isn't.)
        Hand held;
        Sense s = Feels();
        s.pull = s.squeeze = 1.0f;
        for (int i = 0; i < 72; ++i)
            Step(held, s, 1.0f / 72);
        s.pull = 0.42f;
        Step(held, s, 1.0f / 72);
        const bool loose = Up(held);
        s.pull = 0.2f;
        Step(held, s, 1.0f / 72);
        const bool good = up(true, false, 0, 1, 1), on = up(true, true, 0, 1, 1), pushed = up(true, false, 0.5f, 1, 1), grip = up(true, false, 0, 1, 0), trigger = up(true, false, 0, 0, 1), blind = up(false, false, 0, 1, 1);
        Report("u2", "a thumbs up is only that", good && !on && !pushed && !grip && !trigger && !blind && loose && !Up(held), "made %d; thumb on something %d, on a pushed stick %d, grip open %d, trigger open %d, no thumb felt %d; loosened %d, opened %d",
               good, on, pushed, grip, trigger, blind, loose, Up(held));
    }
    {
        Drawn d;
        d.Run(Feels(), 1.0f, 1.0f / 72);
        d.Run(Feels(true, 1.0f), 1.0f, 1.0f / 72);  // (walking at once: up)
        const bool walking = d.hand.down;
        Sense s = Feels(true, 1.0f);
        s.pull = s.squeeze = 1.0f;
        d.Run(s, 0.1f, 1.0f / 72, 1.0f);
        const bool closed = d.hand.down;
        s.pull = 0.0f;
        d.moves = 0;
        d.Run(s, 5.0f, 1.0f / 72, 1.0f);
        Report("u3", "a fist made while walking closes its thumb, and it stays", !walking && closed && d.hand.down && d.moves == 0, "walking %d, a fist %d, on %d", walking, closed, d.hand.down);
    }
    {
        // Every profile's thumb surfaces as fingertouches.h adds them, and its stick's touch as the controls bind it (input.cpp's own three have one).
        std::string said;
        int blind = 0, felt = 0, uneven = 0;
        const auto others = [](const char* profile, int side) {
            for (const fingertouches::Paths& p : fingertouches::Profiles())
                if (std::strcmp(p.profile, profile) == 0)
                    return static_cast<int>(p.on[side][2].size());
            return 0;
        };
        const auto one = [&](const char* name, const char* profile, bool left, bool right) {
            const int l = others(profile, 0) + left, r = others(profile, 1) + right;
            char text[96];
            std::snprintf(text, sizeof(text), "%s%s %d/%d", said.empty() ? "" : ", ", name, l, r);
            said += text;
            (l && r ? felt : blind) += 1, uneven += !l != !r;
        };
        one("Quest", "/interaction_profiles/oculus/touch_controller", true, true);
        one("Index", "/interaction_profiles/valve/index_controller", true, true);
        one("Frame", "/interaction_profiles/valve/frame_controller", true, true);
        for (const xrprofiles::Profile& p : xrprofiles::kProfiles)
            one(p.name, p.path, p.grips[0].leftTouch != nullptr, p.grips[0].rightTouch != nullptr);
        int passes = 0, asks = 0;
        for (const fingertouches::Paths& p : fingertouches::Profiles())
            for (int side = 0; side < 2; ++side)
                asks += !FeelsAll(true, false, !p.on[side][2].empty()), passes += FeelsAll(true, true, !p.on[side][2].empty());
        const int all = 2 * static_cast<int>(fingertouches::Profiles().size());
        // (The stick alone is all there is: the Vive's wands and the Cosmos.)
        const bool alone = others("/interaction_profiles/htc/vive_controller", 0) == 0 && others("/interaction_profiles/htc/vive_cosmos_controller", 1) == 0 && FeelsAll(true, false, false) && !FeelsAll(false, false, false);
        Report("c2", "its buttons' touches not bound: it doesn't feel all of the thumb", asks == all && passes == all && alone, "%d of %d hands with buttons beside the stick; bound %d; the stick all it has %d", asks, all, passes, alone);
        Report("c1", "every controller: what of it feels a thumb (left/right); two of Windows Mixed Reality's feel none", felt == 7 && blind == 2 && uneven == 0, "%s", said.c_str());
    }
    {
        constexpr float kNot = std::numeric_limits<float>::quiet_NaN();
        Hand h;
        Sense s;
        bool wrong = false;
        for (int i = 0; i < 100000; ++i) {
            s.feels = Random() < 0.7f, s.touched = Random() < 0.5f, s.push = Random() < 0.1f ? kNot : Random(), s.pull = Random() < 0.1f ? kNot : Random(), s.squeeze = Random(), s.empty = Random() < 0.5f;
            Step(h, s, Random() < 0.05f ? kNot : Random() < 0.05f ? 1000.0f : Random() * 0.03f);
            wrong = wrong || !std::isfinite(h.felt) || !std::isfinite(h.off) || !std::isfinite(h.still);
        }
        s = Sense{};
        Drawn gone;
        gone.Run(Feels(true), 1.0f, 1.0f / 72);
        const bool was = gone.hand.down;
        gone.Run(s, 0.3f, 1.0f / 72);
        for (int i = 0; i < 100; ++i)
            Step(h, s, 1.0f / 72);
        Drawn blind;
        s.touched = true, s.push = 1.0f, s.pull = s.squeeze = 1.0f;
        blind.Run(s, 5.0f, 1.0f / 72);
        Report("b1", "numbers that aren't, a controller gone, one that feels no thumb", !wrong && !h.down && was && !gone.hand.down && blind.moves == 0, "%s, down %d after, %d", wrong ? "NOT finite" : "finite", h.down, blind.moves);
    }
    {
        const std::string input = ReadText("src\\input.cpp"), hands = ReadText("src\\hands.cpp"), follow = ReadText("src\\fingerfollow.cpp"), roof = ReadText("src\\roofhands.inc");
        const size_t read = input.find("fingerfollow::Read(session, space, time);"), thumbs = input.find("fingerfollow::Thumbs(session, onStick, push, pull, squeeze, empty, time, thumbs);"),
                     put = input.find("g_leftThumb = thumbs[0], g_rightThumb = thumbs[1];");
        const bool wired = read != std::string::npos && read < thumbs && thumbs < put && put != std::string::npos;
        const bool goes = hands.find("return side == 0 ? input::LeftThumbOnStick() : input::ThumbOnStick(1);") != std::string::npos && input.find("return g_leftThumb;") != std::string::npos &&
                          input.find("return hand == 0 ? g_leftThumb : hand == 1 && g_rightThumb;") != std::string::npos;
        const bool once = follow.find("s.haveThumb = s.thumbDown = false;") != std::string::npos, word = follow.find("WordAt(line, \"thumbstill\")") != std::string::npos;
        // Every easing of a drawn thumb waits with it (the script's and the line-up's own aside), and the log counts what's drawn.
        const auto count = [](const std::string& in, const char* of) {
            int n = 0;
            for (size_t at = in.find(of); at != std::string::npos; at = in.find(of, at + 1))
                ++n;
            return n;
        };
        const int eased = count(hands, "* ThumbEase(1);") + count(hands, "* ThumbEase(side);") + count(hands, ": ThumbEase(0));") + count(roof, "* ThumbEase(side);");
        const bool waits = eased == 6 && count(hands, "fingerfollow::ThumbHeld(side) ? 0.0f : 0.35f;") == 1 && count(hands, "if (f > 0 || !thumbStays)") == 1 && count(roof, "g_thumbBy[side]) * 0.35f") == 0;
        const bool bare = input.find("empty[2] = {hands::HandBare(0), hands::HandBare(1)};") != std::string::npos && follow.find("s.empty = empty[side];") != std::string::npos,
                   says = follow.find("SayThumbs(touched, thumb, push, seconds);") != std::string::npos, least = follow.find("s.least = thumbstill::kPushed[side]") != std::string::npos;
        Report("d2", "the easing waits, the hand's emptiness and its own dead zone given, the log by what's drawn", waits && bare && says && least, "%d easings, waits %d, bare %d, says %d, least %d", eased, waits, bare, says, least);
        if (input.empty() || hands.empty())
            Report("d1", "the wiring (run it from the project's folder)", false, "no sources here");
        else
            Report("d1", "every drawn thumb goes by it, once; on without its line", wired && goes && once && word && kDefault, "read %d, drawn %d, once %d, word %d, on %d", wired, goes, once, word, kDefault);
    }
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
