// Pose recordings (src/poserec.h; issue #66, #25): the ring the pose bridge keeps, the file it saves, read back, and the replay's timing.
//   r1 the ring keeps kKeepMs and no more; a line with a break refused
//   r2 the file: the head, times from the first line; read back the same
//   r3 broken files refused with why: no head, a time going back, a line without its pose, no poses
//   r4 the replay: each pose at its own time, the loop one median gap after the last, a single line held
// The exit code is the failures.

#include <cstdio>
#include <string>
#include <vector>

#include "../src/poserec.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}
}  // namespace

int main() {
    using namespace poserec;

    Ring ring;
    for (unsigned long long ms = 1000; ms <= 1000 + 70000; ms += 100)
        ring.Push(ms, "7 " + std::to_string(ms) + " 0 0 0 0.1 0 0 -0.05 -0.25 0.55 -0.12 -0.2 0.45 0");
    ring.Push(80000, "two\nlines");
    Check(ring.SpanMs() == kKeepMs && ring.Size() == kKeepMs / 100 + 1, "r1",
          "kept " + std::to_string(ring.Size()) + " lines over " + std::to_string(ring.SpanMs()) + " ms; a line with a break left out");

    Ring small;
    small.Push(5000, "1 5000 a");
    small.Push(5033, "2 5033 b");
    small.Push(5070, "3 5070 c");
    const std::string file = small.Dump();
    std::vector<Line> back;
    std::string why;
    const bool read = Read(file, back, &why);
    Check(file == "bf3vr-poses 1\n0\t1 5000 a\n33\t2 5033 b\n70\t3 5070 c\n" && read && back.size() == 3 && back[1].ms == 33 &&
              back[2].text == "3 5070 c",
          "r2", read ? "saved and read back: " + std::to_string(back.size()) + " lines" : "not read: " + why);

    std::vector<Line> junk = {{1, "x"}};
    std::string w1, w2, w3, w4, w5;
    const bool b1 = Read("0\tpose\n", junk, &w1), b2 = Read("bf3vr-poses 1\n50\ta\n40\tb\n", junk, &w2), b3 = Read("bf3vr-poses 1\n50\t\n", junk, &w3),
               b4 = Read("bf3vr-poses 1\n", junk, &w4), b5 = Read("bf3vr-poses 1\r\n0\ta\r\n", junk, &w5);
    Check(!b1 && !b2 && !b3 && !b4 && b5 && junk.size() == 1 && junk[0].text == "a" && !w1.empty() && !w2.empty() && !w3.empty() && !w4.empty(), "r3",
          "refused: " + w1 + "; " + w2 + "; " + w3 + "; " + w4 + "; CRLF read");

    // Poses at 0, 33, 70 (gaps 33 and 37: the median 37): the loop 107 ms.
    const unsigned long long loop = LoopMs(back);
    const std::vector<Line> one = {{0, "only"}};
    Check(loop == 107 && At(back, 0, loop) == 0 && At(back, 32, loop) == 0 && At(back, 33, loop) == 1 && At(back, 69, loop) == 1 &&
              At(back, 70, loop) == 2 && At(back, 106, loop) == 2 && At(back, 107, loop) == 0 && At(back, 107 + 40, loop) == 1 &&
              LoopMs(one) == 1 && At(one, 12345, LoopMs(one)) == 0 && At({}, 5, 1) == 0,
          "r4", "loop " + std::to_string(loop) + " ms; each pose at its time, round again after the last's gap");

    std::printf("%s: %d failed\n", g_failures ? "FAIL" : "PASS", g_failures);
    return g_failures;
}
