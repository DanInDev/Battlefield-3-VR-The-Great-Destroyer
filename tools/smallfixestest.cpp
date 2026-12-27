// The small fixes of 2026-12-21 (docs/research/small-fixes.md), without the game:
//   w   their words (src/smallwords.h): each as its row says with no line, the other way by its line, back again, the word alone on, never inside another word; said as they change
//   s   a weapon switch's first picture (src/switchframe.h): the new gun waits one picture for its hands and never two, whichever two guns; who was
//       drawn last by the pictures' numbers where the clock's milliseconds tie; the word off, nothing waits
//   l   a magazine whose hand isn't seen (src/lostfall.h, and src/loose.cpp's own fall): the free one falls, the seated one stays; it lands on the ground
//       under it with neither hand nor gun seen, straight down
//   h   smoke inside a scope (src/scopesmoke.h): the scope's own setting off once, put back as the game had it, each level's afresh
// Usage: smallfixestest. The exit code is the number of failed checks.

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/loose.h"
#include "../src/lostfall.h"
#include "../src/scopesmoke.h"
#include "../src/smallwords.h"
#include "../src/switchframe.h"

namespace {

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format = "-", ...) {
    char numbers[512];
    va_list args;
    va_start(args, format);
    vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    ++g_counted;
    g_failed += pass ? 0 : 1;
    printf("%s %-5s %s (%s)\n", pass ? "pass" : "FAIL", id, what, numbers);
}

int g_said = 0;
void Say(const char*) { ++g_said; }

void Words() {
    using namespace smallwords;
    bool off = true, on = true, back = true, alone = true, inside = true, said = true;
    for (int i = 0; i < kWords; ++i) {
        char line[128];
        const bool own = kRows[i].byDefault;
        BeginWords(), EndWords(nullptr);
        off &= On(static_cast<Word>(i)) == own && own == (i == kTossCatch);  // (the toss alone is on for everyone: 2026-12-23)
        g_said = 0;
        snprintf(line, sizeof(line), "  %s %d\r", kRows[i].word, own ? 0 : 1);
        BeginWords(), on &= ReadWord(line), EndWords(Say), on &= On(static_cast<Word>(i)) != own;
        for (int k = 0; k < kWords; ++k)
            on &= k == i || On(static_cast<Word>(k)) == kRows[k].byDefault;
        BeginWords(), ReadWord(line), EndWords(Say);  // (read again: not said again)
        snprintf(line, sizeof(line), "%s %d", kRows[i].word, own ? 1 : 0);
        BeginWords(), back &= ReadWord(line), EndWords(Say), back &= On(static_cast<Word>(i)) == own;
        said &= g_said == 2;
        BeginWords(), ReadWord(kRows[i].word), EndWords(nullptr), alone &= On(static_cast<Word>(i));
        BeginWords(), EndWords(nullptr), back &= On(static_cast<Word>(i)) == own;  // (its line gone)
        snprintf(line, sizeof(line), "my%s 1", kRows[i].word);
        inside &= !ReadWord(line);
    }
    Report("w1", "with no line each as its row says: the toss on, the others off", off, "%d words", kWords);
    Report("w2", "each the other way by its own line alone", on);
    Report("w3", "back by its line, and with its line gone", back);
    Report("w4", "the word alone is on; never found inside another", alone && inside);
    Report("w5", "said once as it changes", said);
}

void Switches() {
    using namespace switchframe;
    // Every ordered pair of guns, the pictures as skin.cpp has them: at each picture's start the hands are made for the gun last drawn, then the gun is
    // drawn. The old one drawn 20 pictures, none for 0 to 40 (put away), then the new one 20.
    const uint32_t guns[4] = {12768, 3414, 18822, 25749};
    int waits = 0, late = 0, twice = 0, cases = 0;
    for (const uint32_t a : guns)
        for (const uint32_t b : guns)
            for (int gap = 0; gap <= 40; gap += 8) {
                if (a == b)
                    continue;
                ++cases;
                Tracker t;
                uint32_t last = 0, lastFrame = 0, frame = 100;
                int w = 0;
                for (int k = 0; k < 40 + gap; ++k, ++frame) {
                    const uint32_t handsGun = last && frame - lastFrame <= 31 ? last : 0;
                    const uint32_t gun = k < 20 ? a : k < 20 + gap ? 0 : b;
                    if (!gun)
                        continue;
                    bool wait = false;
                    for (int pass = 0; pass < 4; ++pass) {  // (two eyes, colour and depth: each the same answer)
                        t.Drawn(gun, frame);
                        In in;
                        in.on = in.handsOn = true, in.first = t.First(gun, frame), in.gun = gun, in.handsGun = handsGun;
                        wait = Waits(in);
                    }
                    w += k >= 20 && wait;
                    late += k >= 20 && !wait && handsGun != b;  // drawn in hands made for another gun
                    last = gun, lastFrame = frame;
                }
                waits += w == 1, twice += w > 1;
            }
    Report("s1", "the new gun waits one picture, never two, never drawn in another gun's hands", waits == cases && !twice && !late, "%d switches: %d waited once, %d twice, %d late",
           cases, waits, twice, late);
    In in;
    in.on = in.first = in.handsOn = true, in.gun = 1, in.handsGun = 2;
    const bool base = Waits(in);
    In off = in, hands = in, thrown = in, coming = in, same = in;
    off.on = false, hands.handsOn = false, thrown.throwing = true, coming.arriving = 1, same.handsGun = 1;
    Report("s2", "never with the word off, the hands off, through a throw, for the gun due in the hand or the one the hands have",
           base && !Waits(off) && !Waits(hands) && !Waits(thrown) && !Waits(coming) && !Waits(same));
    Tracker t;
    t.Drawn(5, 10), t.Drawn(5, 11);
    const bool run = !t.First(5, 11) && !t.First(6, 11);
    t.Drawn(5, 13);
    Report("s3", "a run begun again after a picture without it", run && t.First(5, 13));
    Tracker many;
    for (uint32_t g = 1; g <= 20; ++g)
        many.Drawn(g, g);
    Report("s4", "more guns than places: the newest kept", many.First(20, 20) && many.First(13, 13) && !many.First(12, 12));
    // The launcher last drawn in picture 50, the rifle first in 51, both in one step of the clock: the launcher is no longer last.
    Report("s5", "drawn last told by the pictures", !Last(52, 50, true, 51, false, 0) && Last(52, 51, true, 50, false, 0) && Last(52, 51, false, 0, true, 51) &&
                                                       Last(2, 0xffffffffu, true, 0xfffffff0u, false, 0));
}

int GroundAt(void*, const float*, loose::Plane* planes, int most) {  // flat, at 0
    if (most < 1)
        return 0;
    planes[0] = loose::Plane{};
    planes[0].point[0] = planes[0].point[1] = planes[0].point[2] = 0.0f;
    planes[0].normal[0] = planes[0].normal[2] = 0.0f, planes[0].normal[1] = 1.0f, planes[0].firm = true;
    return 1;
}

void Lost() {
    using namespace lostfall;
    Free m;
    m.Note(false, false);
    const bool seated = !m.Is();  // (the hand on the one in the gun: nothing free)
    m.Note(true, false);
    const bool taken = m.Is();
    m.Note(false, false);
    const bool held = m.Is();
    Report("l1", "free once it's taken fresh or pulled out, no more once it's gone", seated && taken && held && (m.Note(false, true), !m.Is()));
    Report("l2", "falls only gone while its hand or the gun isn't seen, free, the word on",
           Falls(true, true, true, false, true) && Falls(true, true, true, true, false) && Falls(true, true, true, false, false) && !Falls(true, true, true, true, true) &&
               !Falls(false, true, true, false, false) && !Falls(true, false, true, false, false) && !Falls(true, true, false, false, false));
    const loose::Spec* spec = loose::SpecFor("m416");
    loose::Frame f;
    f.dt = 1.0f / 72.0f;
    f.floor = &GroundAt;
    f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
    f.eye[1] = 1.6f, f.look[2] = 1.0f;
    const float bone[12] = {1, 0, 0, 0.3f, 0, 1, 0, 1.2f, 0, 0, 1, -0.4f};
    const int id = spec ? loose::Place(*spec, 1, bone, 0, f) : 0;
    float y = 0.0f, x = 0.0f, z = 0.0f;
    bool rest = false, there = id != 0;
    float at02 = 0.0f;
    for (int k = 0; k < 72 * 6; ++k) {
        const loose::Result& r = loose::Step(f);
        there = false;
        for (int p = 0; p < r.poses; ++p)
            if (r.pose[p].id == id)
                there = true, x = r.pose[p].bone[3], y = r.pose[p].bone[7], z = r.pose[p].bone[11], rest = r.pose[p].resting;
        if (k == 14)
            at02 = y;
    }
    Report("l3", "with no hand and no gun seen it falls and lies on the ground under it", there && rest && y < 0.25f && y > -0.25f && std::fabs(x - 0.3f) < 0.4f &&
           std::fabs(z + 0.4f) < 0.4f && at02 < 1.05f && at02 > 0.9f, "(%.2f %.2f %.2f), %.2f high after 0.2 s, at rest %d", x, y, z, at02, rest);
}

void Smoke() {
    using namespace scopesmoke;
    State s;
    uint8_t byte = 1;
    int writes = 0;
    const auto frame = [&](bool on, uint32_t own) {
        const Step step = StepHalf(s, on, own, byte);
        if (step.write) {
            const uint8_t was = byte;
            byte = step.value, ++writes;
            Wrote(s, step, own, was, true);
        }
    };
    frame(false, 0x1000);
    const bool none = writes == 0 && byte == 1;
    frame(true, 0x1000), frame(true, 0x1000);
    const bool off = writes == 1 && byte == 0;
    frame(false, 0x1000), frame(false, 0x1000);
    const bool back = writes == 2 && byte == 1;
    frame(true, 0x1000);
    byte = 1;  // (a new level's own settings)
    frame(true, 0x2000);
    const bool again = byte == 0 && writes == 4;
    byte = 1;
    frame(false, 0x3000);  // (off with another object there: that one's never touched)
    Report("h1", "written once, put back, each level's afresh", none && off && back && again && byte == 1 && writes == 4, "%d writes", writes);
    State t;
    byte = 0;
    const Step full = StepHalf(t, true, 0x1000, 0), gone = StepHalf(t, false, 0x1000, 0);
    Report("h2", "already whole, or no settings: nothing written", !full.write && !gone.write && !StepHalf(t, true, 0, 1).write);
    // A write refused for good: one try and one line for that settings object, nothing taken as written; the next level's object tried afresh.
    State bad;
    int tries = 0, lines = 0;
    for (int k = 0; k < 500; ++k)
        if (const Step step = StepHalf(bad, true, 0x1000, 1); step.write)
            ++tries, lines += Wrote(bad, step, 0x1000, 1, false);
    const bool none2 = tries == 1 && lines == 1 && !bad.settings && !StepHalf(bad, false, 0x1000, 1).write;
    const Step next = StepHalf(bad, true, 0x2000, 1);
    const bool fresh = next.write && Wrote(bad, next, 0x2000, 1, true) && bad.settings == 0x2000 && bad.was == 1;
    Report("h3", "refused: tried and said once, nothing kept as written; a new level's tried", none2 && fresh, "%d tries, %d lines", tries, lines);
    // Something that sets the byte back every frame: written each frame, said once.
    State set;
    tries = lines = 0;
    for (int k = 0; k < 500; ++k)
        if (const Step step = StepHalf(set, true, 0x1000, 1); step.write)
            ++tries, lines += Wrote(set, step, 0x1000, 1, true);
    Report("h4", "set back each frame: written each time, said once", tries == 500 && lines == 1, "%d writes, %d lines", tries, lines);
}

}  // namespace

int main() {
    Words();
    Switches();
    Lost();
    Smoke();
    printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
