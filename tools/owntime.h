#pragma once

// How long a test's own work takes, in microseconds, whatever else the PC does: the thread's own cycles, none of them counted while another program has its
// processor, by the processor's steady counter. By the clock the others' turns were in it: with many builds running one frame of sixty casings "took" 11 ms and
// an AK-74's 3 on average (2026-12-22), and both tests failed with nothing wrong in what they test.
// (Without windows.h, whose words near, far and small a test may use as names.)

#include <intrin.h>

#include <chrono>

extern "C" {
__declspec(dllimport) void* __stdcall GetCurrentThread(void);
__declspec(dllimport) int __stdcall QueryThreadCycleTime(void* thread, unsigned long long* cycles);
}

namespace owntime {

// The clock and the processor's counter at one moment: the closest pair of 64.
struct Moment {
    double micros = 0.0, ticks = 0.0;
};
inline Moment Now() {
    Moment m;
    unsigned long long least = ~0ull;
    for (int i = 0; i < 64; ++i) {
        const unsigned long long before = __rdtsc();
        const auto clock = std::chrono::steady_clock::now().time_since_epoch();
        const unsigned long long after = __rdtsc();
        if (after - before < least) {
            least = after - before;
            m.micros = std::chrono::duration<double, std::micro>(clock).count();
            m.ticks = static_cast<double>(before) + 0.5 * static_cast<double>(least);
        }
    }
    return m;
}
// The counter's ticks in a microsecond, once, over 20 ms.
inline double TicksPerMicro() {
    static const double s_rate = [] {
        const Moment from = Now();
        Moment to = from;
        while (to.micros - from.micros < 20000.0)
            to = Now();
        return (to.ticks - from.ticks) / (to.micros - from.micros);
    }();
    return s_rate;
}
// This thread's own time so far: two of them, the work between them.
inline double Micros() {
    const double rate = TicksPerMicro();  // (first: its 20 ms, the first time, are this thread's own too)
    unsigned long long cycles = 0;
    QueryThreadCycleTime(GetCurrentThread(), &cycles);
    return static_cast<double>(cycles) / rate;
}
// What one of many short jobs takes: work(i) for every i from 0, each a set of them timed, the quickest set's average. (A processor shared with another
// program's thread, or a slow one, takes up to three times as long for the same work: not all of the sets have such a one.)
// With under, the limit it's held to: up to 100 times the sets while none was under it. A set is never quicker than the work itself is, so one under the limit is
// the proof, and a PC full for as long as the first sets ran is no failure. taken: how many sets it was.
template <typename Work>
double Quickest(int sets, int each, Work&& work, double under = 0.0, int* taken = nullptr) {
    double least = 1e9;
    int set = 0;
    for (int i = 0; set < sets || (least >= under && under > 0.0 && set < 100 * sets); ++set) {
        const double before = Micros();
        for (int k = 0; k < each; ++k)
            work(i++);
        const double took = (Micros() - before) / static_cast<double>(each);
        least = took < least ? took : least;
    }
    if (taken)
        *taken = set;
    return least;
}

}  // namespace owntime
