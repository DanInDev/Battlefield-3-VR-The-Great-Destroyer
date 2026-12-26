// The sprint kept on by one click (src/sprintlatch.h) without the game: scripted thumbs at 72 frames a second against the button as it was; everything let
// go of; the run it plays by itself with nobody in the headset ("sprintlatchtest"); the words; the hooks in src\input.cpp read from the source.
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <string>

#include "../src/sprintlatch.h"

namespace {
int g_checks = 0, g_failed = 0;
void Report(const char* id, const char* what, bool ok, const char* format = "", double a = 0, double b = 0, double c = 0) {
    ++g_checks;
    g_failed += !ok;
    printf("%-3s %s  %s | ", id, ok ? "PASS" : "FAIL", what);
    printf(format, a, b, c);
    printf("\n");
}

constexpr double kFrame = 1000.0 / 72.0;
// One thumb: the button in from clickFrom to clickTo, the stick at `forward` from `from` to `to`, a wobble down to `low` between lowFrom and lowTo; a
// trigger and a bar from a moment on. The seconds the key is down, and when it goes up for good.
struct Thumb {
    double clickFrom = 300, clickTo = 400, from = 0, to = 8300, lowFrom = -1, lowTo = -1, trigger = -1, barred = -1, again = -1;
    float low = 0.2f;
};
struct Ran {
    double down = 0, lastUp = 0;
    int changes = 0;
    sprintlatch::End ended = sprintlatch::End::kNone;
};
Ran Run(bool on, const Thumb& t) {
    sprintlatch::State s;
    Ran r;
    bool was = false;
    for (int i = 0; i * kFrame < 10000; ++i) {
        const double ms = i * kFrame;
        sprintlatch::In in;
        in.on = on;
        in.click = (ms >= t.clickFrom && ms < t.clickTo) || (t.again >= 0 && ms >= t.again && ms < t.again + 120);
        in.forward = ms >= t.from && ms < t.to ? (ms >= t.lowFrom && ms < t.lowTo ? t.low : 1.0f) : 0.0f;
        in.triggers[1] = t.trigger >= 0 && ms >= t.trigger && ms < t.trigger + 200 ? 1.0f : 0.0f;
        in.barred = t.barred >= 0 && ms >= t.barred;
        in.now = 5000 + static_cast<unsigned long long>(ms);
        const bool down = sprintlatch::Step(s, in);
        r.down += down ? kFrame : 0;
        r.changes += down != was;
        if (was && !down)
            r.lastUp = ms;
        was = down;
    }
    r.ended = s.ended;
    return r;
}
bool Near(double a, double b, double within) { return a > b - within && a < b + within; }
}  // namespace

int main() {
    using sprintlatch::End;
    // S1 the word off: the key is the button's, frame for frame.
    {
        Thumb slip;
        const Ran r = Run(false, slip);
        Thumb held;
        held.clickTo = 8300;
        const Ran h = Run(false, held);
        Report("S1", "the word off: the key down only while the button is in, as before", Near(r.down, 100, 15) && Near(h.down, 8000, 15) && r.changes == 2,
               "a click of 0.1 s: %.2f s of sprint; held in 8 s: %.2f s", r.down / 1000, h.down / 1000);
    }
    // S2 one click with the stick forward keeps it for the whole run of 8 s, and the stick let go ends it.
    {
        const Ran r = Run(true, {});
        Report("S2", "one click of 0.1 s keeps the sprint for the run's 8 s, over once the stick is let go", Near(r.down, 8000 + sprintlatch::kOverMs, 30) && r.changes == 2 && r.ended == End::kStick,
               "%.2f s of sprint, over at %.2f s", r.down / 1000, r.lastUp / 1000);
    }
    // S3 a wobble under half for 0.1 s is none; for 0.3 s it ends it.
    {
        Thumb t;
        t.lowFrom = 3000, t.lowTo = 3100;
        const Ran shortOne = Run(true, t);
        t.lowTo = 3300;
        const Ran longOne = Run(true, t);
        Report("S3", "the stick under half for 0.1 s doesn't end it, for 0.3 s it does", shortOne.changes == 2 && shortOne.lastUp > 8200 && longOne.lastUp < 3200 && longOne.ended == End::kStick,
               "over at %.2f s and at %.2f s", shortOne.lastUp / 1000, longOne.lastUp / 1000);
    }
    // S4 the button pressed again while it's kept changes nothing (never a toggle).
    {
        Thumb t;
        t.again = 4000;
        const Ran r = Run(true, t);
        Report("S4", "the button pressed again in the run changes nothing", r.changes == 2 && r.lastUp > 8200, "%.0f changes of the key, over at %.2f s", r.changes, r.lastUp / 1000);
    }
    // S5 a trigger ends it, and it stays over till the next click; held in past the pull, the button is the button's again.
    {
        Thumb t;
        t.trigger = 3000;
        const Ran r = Run(true, t);
        t.again = 5000;
        const Ran again = Run(true, t);
        Report("S5", "a trigger pulled ends it at once; another click starts it again", Near(r.lastUp, 3000, 15) && r.ended == End::kTrigger && again.changes == 4 && again.lastUp > 8200,
               "over at %.2f s; clicked again at 5 s: over at %.2f s", r.lastUp / 1000, again.lastUp / 1000);
    }
    // S6 a seat, a scene, a crouch.
    {
        Thumb t;
        t.barred = 3000;
        const Ran r = Run(true, t);
        Report("S6", "a seat, a scene or a crouch ends it at once", Near(r.lastUp, 3000, 15) && r.ended == End::kBarred, "over at %.2f s", r.lastUp / 1000);
    }
    // S7 a click with the stick still: the button's own; the stick pushed forward with the button still in: kept from there.
    {
        Thumb still;
        still.from = 9000, still.to = 9001;
        const Ran r = Run(true, still);
        Thumb first;
        first.from = 350, first.clickFrom = 100, first.clickTo = 500;
        const Ran f = Run(true, first);
        Report("S7", "a click with the stick still is the button's alone; the stick pushed forward with it still in keeps it", Near(r.down, 100, 15) && f.changes == 2 && f.lastUp > 8200,
               "%.2f s down; over at %.2f s", r.down / 1000, f.lastUp / 1000);
    }
    // S8 everything let go of (another window in front, the headset off) with the sprint kept: over, and still over as the controls come back with the
    // forward the game had before (input.cpp puts that to none too: H1).
    {
        sprintlatch::State s;
        sprintlatch::In in;
        in.on = in.click = true, in.forward = 1.0f, in.now = 5000;
        const bool kept = sprintlatch::Step(s, in);
        const bool was = sprintlatch::LetGo(s), again = sprintlatch::LetGo(s);
        in.click = false, in.now = 5014;
        const bool after = sprintlatch::Step(s, in);
        Report("S8", "everything let go of ends it, said once, and it stays over", kept && was && !again && !s.kept && !after, "kept %.0f, let go %.0f, after %.0f", kept, was, after);
    }
    // S9 the run it plays by itself: 10 s of the stick, one click of 0.1 s: with the latch the key down from the click to the end, without it 0.1 s.
    {
        double down[2] = {}, stick = 0, clicks = 0;
        int began = 0, over = 0, cut = 0;
        for (int latch = 0; latch < 2; ++latch) {
            sprintlatch::Test t;
            sprintlatch::State s;
            int owed = 10;
            stick = clicks = 0;
            for (int i = 0; i * kFrame < 12000; ++i) {
                sprintlatch::In in;
                in.now = 5000 + static_cast<unsigned long long>(i * kFrame);
                const sprintlatch::Thumb thumb = sprintlatch::StepTest(t, owed, i >= 36, in.now);  // (bf3 in front half a second on)
                in.on = latch == 1, in.click = thumb.click, in.forward = thumb.forward;
                down[latch] += sprintlatch::Step(s, in) ? kFrame : 0;
                stick += thumb.forward > 0 ? kFrame : 0, clicks += thumb.click ? kFrame : 0;
                began += thumb.began, over += thumb.over, cut += thumb.cut;
            }
        }
        sprintlatch::Test t;
        int owed = 99;
        const sprintlatch::Thumb first = sprintlatch::StepTest(t, owed, true, 100);
        const int most = t.seconds;
        const bool running = sprintlatch::Testing(t, 400), stale = sprintlatch::Testing(t, 700);
        const sprintlatch::Thumb gone = sprintlatch::StepTest(t, owed, false, 1000);
        Report("S9", "the run by itself: the stick 10 s, one click; the sprint to its end with the latch, a tenth of a second without",
               began == 2 && over == 2 && !cut && Near(stick, 10000, 30) && Near(clicks, 100, 20) && Near(down[0], 100, 20) && Near(down[1], 9700 + sprintlatch::kOverMs, 40),
               "%.2f s without, %.2f s with; the stick %.2f s", down[0] / 1000, down[1] / 1000, stick / 1000);
        Report("S10", "it waits till it may, never longer than 30 s, and stops at once when it may not go on",
               first.began && most == sprintlatch::kTestMost && !owed && running && !stale && gone.over && gone.cut && !gone.on && !t.seconds, "%.0f s at most", most);
    }
    // W1 the word.
    {
        bool on = false;
        const bool one = sprintlatch::ReadWord("sprintlatch 1", on) && on, zero = sprintlatch::ReadWord("sprintlatch 0", on) && !on,
                   bare = sprintlatch::ReadWord("  sprintlatch", on) && on, other = !sprintlatch::ReadWord("sprintlatched 1", on) && !sprintlatch::ReadWord("standin 1", on);
        Report("W1", "weapon.txt's word, on by default (2026-12-23)", one && zero && bare && other && sprintlatch::kOnByDefault, "%.0f %.0f %.0f", one, zero, bare);
        int seconds = 0;
        const bool given = sprintlatch::ReadTest("sprintlatchtest 12", seconds) && seconds == 12, plain = sprintlatch::ReadTest("sprintlatchtest", seconds) && seconds == 10,
                   apart = !sprintlatch::ReadTest("sprintlatch 1", seconds) && !sprintlatch::ReadWord("sprintlatchtest 12", on);
        Report("W2", "the test's word, apart from the latch's", given && plain && apart, "%.0f %.0f %.0f", given, plain, apart);
    }
    // H1 the hook.
    {
        std::string text;
        FILE* f = nullptr;
        if (fopen_s(&f, "src\\input.cpp", "rb") == 0 && f) {
            char buf[65536];
            size_t n;
            while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
                text.append(buf, n);
            fclose(f);
        }
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        if (text.empty()) {
            printf("H1  SKIP  src\\input.cpp not found (run from the project's folder)\n");
        } else {
            const size_t at = text.find("            down = SprintKept(down, seated || jet != jetseat::Kind::kNone);"), used = text.find("            g_sprintDownNow = down;");
            Report("H1", "input.cpp asks it in its buttons' loop, before the stance and the reloads hear of the sprint", at != std::string::npos && used != std::string::npos && at < used, "at %.0f, %.0f",
                   static_cast<double>(at), static_cast<double>(used));
            const auto body = [&](const char* head) {
                const size_t from = text.find(head), to = from == std::string::npos ? from : text.find("\n}\n", from);
                return to == std::string::npos ? std::string() : text.substr(from, to - from);
            };
            const std::string all = body("void ReleaseAll(bool keepCrouch"), over = body("void SprintOver() {"), walk = body("Walk WalkStick(XrSession session) {"),
                              head = body("void HeadMoveAlone() {"), sync = body("void Sync(XrSession session, XrSpace space, XrTime time) {");
            const size_t step = sync.find("    SprintTestStep();\n"), read = sync.find("xrSyncActions(session, &sync)"), let = sync.find("ReleaseAll((g_standIn"),
                         alone = sync.find("        SprintAlone();");
            Report("H2", "ReleaseAll ends the latch and the forward it goes by (but a test's run under way)",
                   all.find("        SprintOver();") != std::string::npos && over.find("sprintlatch::LetGo(g_sprintLatch)") != std::string::npos &&
                       over.find("g_forwardNow = 0.0f") != std::string::npos);
            Report("H3", "the test's thumb: stepped before the controls are read, walking and clicking with the session in focus and out of it",
                   step != std::string::npos && read != std::string::npos && step < read && let != std::string::npos && alone != std::string::npos && let < alone &&
                       walk.find("g_sprintThumb.on ? XrVector2f{0.0f, g_sprintThumb.forward}") != std::string::npos && head.find("if (!g_sprintThumb.on)") != std::string::npos);
        }
    }
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
