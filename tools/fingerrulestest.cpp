// The fingers that follow the player's own (weapon.txt "fingerfollow", "triggerfinger"), without the game:
//   r1 with the words off nothing moves, whatever the controller senses, and a hand posed with nothing open is bit for bit the hand as it was
//   r2 a finger off its control opens after two frames of it, in the same time at 60, 72, 90 and 120 Hz, never more than a fifth of the way in a 72 Hz frame
//   r3 the trigger or the grip pulled closes it at once (within four frames at 72 Hz), a touch felt or not
//   r4 a control that senses nothing leaves its fingers as they were; one frame off it does nothing
//   r7 a grip whose squeeze is the fingers' own closeness (the Index): off it at nothing; no other grip taken so
//   r5 the runtime's joints: straight fingers open, relaxed ones as before, closed ones close; a hand's joints made into how closed each finger is
//   r6 every way in and out driven at random: every finger within its bounds and no jump between two frames
//   p1 the right glove's finger swung sideways is the left's (handpose::SwingFinger) mirrored
//   p2 the trigger finger bent alike in the gloves' colour, their depth pass and the body's
//   p3 with the finger on the trigger the pull is as skin.cpp has always bent it; the way off it has no jump
//   p4 the left hand's trigger finger is the right's mirrored, and nothing else of the hand moves
//   p5 src/fingeroff.h: each gun once, every number one a finger can do
//   o1 the free hand's fingers opened: straighter than relaxed, never bent back, and a curling finger lets go of it with no jump
//   t1 the touches' turns on a pretend runtime: taken whole; a path it doesn't know: fewer; a profile it doesn't know: asked twice, no more
//   t2 the touches are asked for only by a weapon.txt that names one of the words, and "fingersense 0" pretends nothing
//   s1 the finger's sources: nothing sensed kept once the controllers aren't read, a finger's fit only on its own gun's shape and off no hold's end
//   h1 the words are off without their lines, and skin.cpp's reader hands them their lines and both ends of the file
// Usage: fingerrulestest   (from the project folder: h1 reads src\fingerfollow.h and src\skin.cpp)
// The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>

#include "../src/fingerfit.h"
#include "../src/fingeroff.h"
#include "../src/fingerpose.h"
#include "../src/fingerrules.h"
#include "../src/fingertouches.h"

namespace {

using namespace fingerrules;
using fingerpose::Off;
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

unsigned g_seed = 12345;
float Random() { return static_cast<float>((g_seed = g_seed * 1103515245u + 12345u) >> 8 & 0xFFFF) / 65535.0f; }

float Most(const float* a, const float* b, int n) {
    float most = 0.0f;
    for (int i = 0; i < n; ++i)
        most = std::max(most, std::fabs(a[i] - b[i]));
    return most;
}

// A hand to bend: the left posed by some fingers, placed somewhere.
void SomeHand(float left[handpose::kBones][12], int which) {
    handpose::Fingers f;
    for (int i = 0; i < 4; ++i)
        f.curl[i] = 0.15f * static_cast<float>((which + i) % 5);
    f.thumb = 0.3f;
    handpose::Pose(f, 1.0f, left);
}

float Open(const Hand& h) { return std::max({h.index, h.finger[0], h.finger[1], h.finger[2], h.thumb, h.curled[0], h.curled[1], h.curled[2], h.curled[3]}); }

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

int Count(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}

Sense OffAll() {
    Sense s;
    s.haveTrigger = s.haveGrip = s.haveThumb = true;
    return s;
}

}  // namespace

int main() {
    constexpr float k72 = 1.0f / 72.0f;
    {
        Hand h;
        Sense s = OffAll();
        s.thumbDown = true, s.haveCurl = true;
        float most = 0.0f;
        for (int i = 0; i < 200; ++i)
            Step(h, s, false, k72), most = std::max(most, Open(h));
        handpose::Fingers f;
        f.curl[0] = 0.4f, f.curl[1] = f.curl[2] = f.curl[3] = 0.7f, f.thumb = 0.5f, f.spread = 0.3f;
        const handpose::Fingers was = f;
        Free(h, 0.7f, 1.0f, f);
        Report("r1", "off: nothing moves", most == 0.0f && std::memcmp(&f, &was, sizeof(f)) == 0, "most %.3f", most);
    }
    {
        const float hz[4] = {60, 72, 90, 120};
        float seconds[4], step = 0.0f;
        for (int k = 0; k < 4; ++k) {
            Hand h;
            const Sense s = OffAll();
            int n = 0;
            for (float was = 0.0f; h.index < 1.0f && n < 1000; ++n) {
                Step(h, s, true, 1.0f / hz[k]);
                if (k == 1)
                    step = std::max(step, h.index - was);
                was = h.index;
            }
            seconds[k] = n / hz[k];
        }
        const auto [lo, hi] = std::minmax_element(seconds, seconds + 4);
        Report("r2", "off the trigger it opens in the same time at every rate", *hi - *lo < 0.03f && *hi < 0.18f && step < 0.2f, "%.0f %.0f %.0f %.0f ms, %.2f of the way in a frame at most",
               1000 * seconds[0], 1000 * seconds[1], 1000 * seconds[2], 1000 * seconds[3], step);
    }
    {
        Hand h;
        Sense s = OffAll();
        for (int i = 0; i < 60; ++i)
            Step(h, s, true, k72);
        const float open = std::min(h.index, h.finger[2]);
        s.pull = s.squeeze = 0.2f;
        int n = 0;
        for (; Open(h) > 0.0f && n < 100; ++n)
            Step(h, s, true, k72);
        Report("r3", "pulled it closes at once, sensed or not", open == 1.0f && n <= 4, "open %.2f, shut in %d frames", open, n);
    }
    {
        Hand h, once;
        Sense none, s = OffAll();
        for (int i = 0; i < 100; ++i)
            Step(h, none, true, k72);
        float most = 0.0f;
        for (int i = 0; i < 100; ++i) {
            s.onTrigger = s.onGrip = i % 4 != 0;
            Step(once, s, true, k72);
            most = std::max(most, Open(once));
        }
        Report("r4", "a control that senses nothing, and a flicker of one frame, do nothing", Open(h) == 0.0f && most == 0.0f, "%.3f and %.3f", Open(h), most);
    }
    {
        // A grip whose pull is the fingers' own closeness (the Index's), and one whose pull isn't: nothing pulled either way.
        Hand index, quest, held;
        Sense s, q, r;
        s.pullIsTouch = r.pullIsTouch = true, r.squeeze = 0.03f;
        for (int i = 0; i < 60; ++i)
            Step(index, s, true, k72), Step(quest, q, true, k72), Step(held, r, true, k72);
        Report("r7", "the grip's own pull as its touch", index.finger[0] == 1.0f && index.finger[2] == 1.0f && index.index == 0.0f && Open(quest) == 0.0f && Open(held) == 0.0f, "%.2f off it, %.2f on a grip that senses nothing, %.2f felt",
               index.finger[1], Open(quest), Open(held));
    }
    {
        Sense s;
        s.haveCurl = true;
        Hand open, relaxed, closed;
        for (int i = 0; i < 60; ++i) {
            for (float& c : s.curl) c = 0.02f;
            Step(open, s, true, k72);
            for (float& c : s.curl) c = kRelaxed;
            Step(relaxed, s, true, k72);
            for (float& c : s.curl) c = 0.9f;
            Step(closed, s, true, k72);
        }
        handpose::Fingers f;
        Free(closed, 0.0f, 1.0f, f);
        const bool ways = open.index == 1.0f && open.finger[1] == 1.0f && Open(relaxed) == 0.0f && f.curl[2] == 1.0f && f.open[2] == 0.0f;
        // A made-up hand: its joints in a plane, each finger's three joints bent 5 degrees, then 75.
        float curls[2][5];
        for (int k = 0; k < 2; ++k) {
            float p[26][3] = {};
            constexpr int first[5] = {2, 6, 11, 16, 21};
            for (int fi = 0; fi < 5; ++fi) {
                float at[3] = {0.02f * fi, 0, 0}, turn = 0.0f;
                for (int j = 0; j < (fi ? 5 : 4); ++j) {
                    std::memcpy(p[first[fi] + j], at, sizeof(at));
                    at[1] += 0.03f * std::cos(turn), at[2] += 0.03f * std::sin(turn);
                    turn += (k ? 75.0f : 5.0f) / 57.29578f;
                }
            }
            Curls(p, curls[k]);
        }
        Report("r5", "the runtime's joints", ways && curls[0][1] < kIndexOff && std::fabs(curls[1][2] - 225.0f / 230.0f) < 0.01f, "straight %.2f, curled %.2f (an index and a middle finger)", curls[0][1],
               curls[1][2]);
    }
    {
        Hand h;
        Sense s;
        float jump = 0.0f, lo = 0.0f, hi = 0.0f;
        for (int i = 0; i < 200000; ++i) {
            if (Random() < 0.1f) s.haveTrigger = Random() < 0.7f, s.onTrigger = Random() < 0.5f;
            if (Random() < 0.1f) s.haveGrip = Random() < 0.7f, s.onGrip = Random() < 0.5f;
            if (Random() < 0.1f) s.haveThumb = Random() < 0.7f, s.thumbDown = Random() < 0.5f;
            if (Random() < 0.1f) s.haveCurl = Random() < 0.5f;
            if (Random() < 0.1f) s.pull = Random() < 0.5f ? 0.0f : Random();
            if (Random() < 0.1f) s.squeeze = Random() < 0.5f ? 0.0f : Random();
            for (float& c : s.curl) c = Random();
            const Hand was = h;
            Step(h, s, Random() < 0.99f, k72);
            const float a[5] = {h.index, h.finger[0], h.finger[1], h.finger[2], h.thumb}, b[5] = {was.index, was.finger[0], was.finger[1], was.finger[2], was.thumb};
            jump = std::max(jump, Most(a, b, 5));
            for (float v : a) lo = std::min(lo, v), hi = std::max(hi, v);
        }
        Report("r6", "driven at random: within bounds, no jump", jump <= k72 / kPulledSeconds + 1e-4f && lo >= 0.0f && hi <= 1.0f, "%.3f in a frame at most, %.2f to %.2f", jump, lo, hi);
    }
    {
        float turn = 0.0f, place = 0.0f;
        for (int which = 0; which < 5; ++which)
            for (int finger = 0; finger < 5; ++finger)
                for (float degrees = -30.0f; degrees <= 30.0f; degrees += 15.0f) {
                    float left[handpose::kBones][12], right[handpose::kRightBones][12], want[handpose::kRightBones][12];
                    static constexpr int8_t kOwn[handpose::kRightBones] = {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44};
                    SomeHand(left, which);
                    handpose::LeftToRight(left, right);
                    fingerpose::SwingRight(right, finger, degrees, kOwn, handpose::kRightBones);
                    handpose::SwingFinger(left, finger, degrees);
                    handpose::LeftToRight(left, want);
                    for (int b = 0; b < handpose::kRightBones; ++b)
                        for (int i = 0; i < 12; ++i)
                            (i % 4 == 3 ? place : turn) = std::max(i % 4 == 3 ? place : turn, std::fabs(right[b][i] - want[b][i]));
                }
        // (The two gloves' knuckles aren't quite each other's mirror: their places a few millimetres apart.)
        Report("p1", "the right's swing is the left's mirrored", turn < 1e-4f && place < 0.004f, "its turn %.6f apart, its place %.1f mm at most", turn, 1000 * place);
    }
    {
        float left[handpose::kBones][12], right[handpose::kRightBones][12], colour[handpose::kRightFirst + handpose::kRightBones][12] = {};
        SomeHand(left, 2);
        handpose::LeftToRight(left, right);
        std::memcpy(colour[handpose::kRightFirst], right, sizeof(right));
        const Off by{{-20.0f, -35.0f, -12.0f}, 9.0f};
        fingerpose::RightIndex(colour, by);
        float most = 0.0f;
        int bones = 0;
        const auto pass = [&](const int8_t* map, size_t count) {
            float palette[64][12] = {};
            for (size_t k = 0; k < count; ++k)
                if (map[k] >= handpose::kRightFirst)
                    std::memcpy(palette[k], right[map[k] - handpose::kRightFirst], 48);
            fingerpose::RightIndex(palette, by, map, count);
            for (size_t k = 0; k < count; ++k)
                if (map[k] >= handpose::kRightFirst)
                    most = std::max(most, Most(palette[k], colour[map[k]], 12)), ++bones;
        };
        pass(handpose::kGloveDepthRight, std::size(handpose::kGloveDepthRight));
        pass(handpose::kBodyDepthRight, std::size(handpose::kBodyDepthRight));
        Report("p2", "the finger alike in every pass", most < 1e-5f && bones > 20, "%.6f at most over %d bones", most, bones);
    }
    {
        float left[handpose::kBones][12], right[handpose::kRightBones][12];
        SomeHand(left, 1);
        handpose::LeftToRight(left, right);
        const fingerpose::Way off{{{-25.0f, -40.0f, -15.0f}, 10.0f}};
        float most = 0.0f, jump = 0.0f, before[4][3];
        for (float pull = 0.0f; pull <= 1.0f; pull += 0.25f) {
            float colour[2][handpose::kRightFirst + handpose::kRightBones][12] = {};
            std::memcpy(colour[0][handpose::kRightFirst], right, sizeof(right));
            std::memcpy(colour[1][handpose::kRightFirst], right, sizeof(right));
            handpose::BendRightIndex(colour[0], 22.0f * pull);
            fingerpose::RightIndex(colour[1], fingerpose::At(off, 0.0f, pull));
            most = std::max(most, Most(&colour[0][0][0], &colour[1][0][0], (handpose::kRightFirst + handpose::kRightBones) * 12));
        }
        for (int i = 0; i <= 72; ++i) {
            float bones[handpose::kRightBones][12], line[4][3];
            std::memcpy(bones, right, sizeof(bones));
            fingerpose::RightIndexTable(bones, fingerpose::At(off, i * k72 / kOffSeconds, 0.0f));
            fingerfit::Line(bones, line);
            if (i)
                jump = std::max(jump, Most(line[3], before[3], 3));
            std::memcpy(before, line, sizeof(line));
        }
        Report("p3", "on the trigger as it always was, no jump on the way off it", most < 1e-3f && jump < 0.02f, "%.5f apart, the tip %.1f mm in a frame at most", most, 1000 * jump);
    }
    {
        float left[handpose::kBones][12], was[handpose::kBones][12], right[handpose::kRightBones][12], back[handpose::kBones][12];
        SomeHand(left, 3);
        std::memcpy(was, left, sizeof(was));
        handpose::LeftToRight(left, right);
        const Off by{{-20.0f, -30.0f, -10.0f}, 8.0f};
        fingerpose::LeftIndexTable(left, by);
        fingerpose::RightIndexTable(right, by);
        handpose::RightToLeft(right, back);
        float most = 0.0f, others = 0.0f;
        for (int b = 0; b < handpose::kBones; ++b) {
            const bool index = handpose::FingerOf(b) == 1 && handpose::DepthOf(b) >= 1;
            (index ? most : others) = std::max(index ? most : others, Most(left[b], index ? back[b] : was[b], 12));
        }
        Report("p4", "the left's trigger finger the right's mirrored", most < 1e-5f && others == 0.0f, "%.6f, the rest of the hand %.6f", most, others);
    }
    {
        int bad = 0, n = 0;
        for (const fingeroff::Row& r : fingeroff::kRows) {
            ++n;
            for (const Off* o : {&r.right.off, &r.left.off}) {
                // (From the game's own curl on the trigger, 9 to 90 degrees a joint: undone by no more than that. Where the joints end the tool prints and
                // fits, 4 degrees bent at the least.)
                bad += !(o->bend[0] > -75.0f && o->bend[0] < 25.0f && o->bend[1] > -90.0f && o->bend[1] < 25.0f && o->bend[2] > -90.0f && o->bend[2] < 25.0f && std::fabs(o->swing) < 35.0f);
                bad += o->bend[1] == 0.0f && o->bend[0] == 0.0f;
                bad += o->bend[0] < fingerfit::kBack;  // (never thrown back out of the fist)
            }
            bad += fingeroff::Find(r.count) != &r;
        }
        Report("p5", "fingeroff.h's rows", bad == 0 && n >= 26, "%d guns, %d wrong", n, bad);
    }
    {
        // How far each finger's tip is bent from its knuckle on, relaxed and open; then a curl coming on with it open.
        const auto tips = [](const handpose::Fingers& f, float out[5][3]) {
            float bones[handpose::kBones][12], joints[5][4][3];
            handpose::Pose(f, 1.0f, bones);
            handpose::Joints(joints);
            for (int b = 0; b < handpose::kBones; ++b)
                if (handpose::DepthOf(b) == 3)
                    for (int i = 0; i < 3; ++i)
                        out[handpose::FingerOf(b)][i] = bones[b][i * 4] * joints[handpose::FingerOf(b)][3][0] + bones[b][i * 4 + 1] * joints[handpose::FingerOf(b)][3][1] +
                                                        bones[b][i * 4 + 2] * joints[handpose::FingerOf(b)][3][2] + bones[b][i * 4 + 3];
        };
        float palm[3], joints[5][4][3];
        handpose::PalmNormal(palm);
        handpose::Joints(joints);
        const auto depth = [&](const float p[3], int f) {
            return (p[0] - joints[f][0][0]) * palm[0] + (p[1] - joints[f][0][1]) * palm[1] + (p[2] - joints[f][0][2]) * palm[2];
        };
        handpose::Fingers f;
        float relaxed[5][3], open[5][3], before[5][3], jump = 0.0f, straight[5][3];
        tips(f, relaxed);
        for (float& o : f.open) o = 1.0f;
        tips(f, open);
        bool between = true;
        std::memcpy(straight, open, sizeof(open));
        for (int i = 1; i < 5; ++i)
            between = between && depth(open[i], i) < depth(relaxed[i], i) - 0.005f && depth(open[i], i) > -0.03f;
        for (int i = 0; i <= 100; ++i) {
            for (float& c : f.curl) c = i / 100.0f;
            float now[5][3];
            tips(f, now);
            for (int k = 1; k < 5 && i; ++k)
                jump = std::max(jump, Most(now[k], before[k], 3));
            std::memcpy(before, now, sizeof(now));
        }
        Report("o1", "the free hand's fingers opened", between && jump < 0.006f, "the index %.0f mm further open, the little %.0f; %.1f mm at most for a hundredth of a curl",
               1000 * (depth(relaxed[1], 1) - depth(straight[1], 1)), 1000 * (depth(relaxed[4], 4) - depth(straight[4], 4)), 1000 * jump);
    }
    {
        // known: which finger's touch the runtime refuses (-1 none, -2 the profile itself).
        const auto run = [](std::initializer_list<bool> with, int refuses, int& asked, bool& taken) {
            bool have[3];
            std::copy(with.begin(), with.end(), have);
            asked = 0;
            return fingertouches::InTurn(have, [&](int n) { return ++asked, refuses != -2 && (refuses < 0 || n <= refuses); }, taken);
        };
        int a[6], n[6];
        bool ok[6];
        n[0] = run({true, true, true}, -1, a[0], ok[0]);
        n[1] = run({true, true, true}, 2, a[1], ok[1]);   // the thumb's refused
        n[2] = run({true, false, true}, 2, a[2], ok[2]);  // ... with no grip's touch
        n[3] = run({true, true, true}, 0, a[3], ok[3]);   // every touch refused: as given
        n[4] = run({true, true, true}, -2, a[4], ok[4]);
        n[5] = run({false, false, false}, -2, a[5], ok[5]);
        Report("t1", "the touches' turns", ok[0] && n[0] == 3 && a[0] == 1 && ok[1] && n[1] == 2 && a[1] == 3 && ok[2] && n[2] == 1 && a[2] == 3 && ok[3] && n[3] == 0 && !ok[4] && a[4] == 2 && !ok[5] && a[5] == 1,
               "in %d %d %d %d, asked %d %d %d %d; a profile it doesn't know asked %d times", n[0], n[1], n[2], n[3], a[0], a[1], a[2], a[3], a[4]);
    }
    {
        const bool named = fingertouches::Named("standin 0\r\ntriggerfinger 0\r\n") && fingertouches::Named("fingerfollow 1") && !fingertouches::Named("") && !fingertouches::Named("fingersense 1\r\nmagbase 1");
        const std::string keep = ReadText("tools\\weaponkeep.ps1");
        const size_t hands = keep.find("$wkHands = @(");
        const bool kept = hands != std::string::npos && keep.substr(hands, keep.find(')', hands) - hands).find("'fingersense'") != std::string::npos;
        Report("t2", "the touches asked for by a word's line alone; fingersense 0 nothing, 8 all resting, a film's own word", named && kept && Pretended(0) == -1 && Pretended(-1) == -1 && (Pretended(8) & 7) == 0 && Pretended(8) >= 0 && Pretended(3) == 3,
               "named %d, a film's %d, 0 is %d, 8 is %d", named, kept, Pretended(0), Pretended(8));
    }
    {
        const std::string follow = ReadText("src\\fingerfollow.cpp"), hands = ReadText("src\\hands.cpp");
        const bool stale = follow.find("g_sense[0] = g_sense[1] = {}") != std::string::npos, whose = hands.find("easingOff ? g_leftGripProfile : g_profile") != std::string::npos,
                   shape = hands.find("shapeIsIts = !g_bridging && !easingOff && g_shapeNow") != std::string::npos;
        Report("s1", "nothing stale sensed, the finger's own gun's grip and shape", stale && whose && shape, "%d %d %d", stale, whose, shape);
    }
    {
        const std::string header = ReadText("src\\fingerfollow.h"), skin = ReadText("src\\skin.cpp");
        const bool off = header.find("kFollowDefault = true, kTriggerDefault = false") != std::string::npos;
        const size_t line = skin.find("if (fingerfollow::Word(line))"), trace = skin.find("std::strstr(line, \"trace\")");
        const int ends = Count(skin, "fingerfollow::Word(nullptr)");
        if (header.empty() || skin.empty())
            Report("h1", "the words (run it from the project folder)", false, "no sources here");
        else
            Report("h1", "fingerfollow on and triggerfinger off by default, their lines handed over early, the file's end and its absence told", off && line != std::string::npos && (trace == std::string::npos || line < trace) && ends == 2,
                   "so %d, line %d, ends %d", off, line != std::string::npos, ends);
    }
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
