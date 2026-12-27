// src/streamview.cpp for tools/streamviewtest.cpp: the stream view as the mod has it, but for the clock its frames are timed by (Paint) and its line is said by
// once a second: here every frame drawn comes 14 ms after the last, whatever else the PC does. By the PC's own clock a busy one drew them 50 to 120 ms apart,
// and a filter with that long to catch up is never outrun by a head jumping 12 degrees a frame: s7's jumps held nothing to the picture's edge.
#include <windows.h>

namespace streamviewclock {
constexpr LONGLONG kFrameMs = 14;
LONGLONG g_ms = 1000;  // (never 0: "no frame yet" to the stream view)
// QueryPerformanceCounter, asked once for each frame drawn; GetTickCount64, between them.
BOOL Counter(LARGE_INTEGER* now) {
    LARGE_INTEGER frequency;
    if (!QueryPerformanceFrequency(&frequency))
        return FALSE;
    g_ms += kFrameMs;
    now->QuadPart = frequency.QuadPart / 1000 * g_ms;
    return TRUE;
}
ULONGLONG Ticks() { return static_cast<ULONGLONG>(g_ms); }
}  // namespace streamviewclock

#define QueryPerformanceCounter streamviewclock::Counter
#define GetTickCount64 streamviewclock::Ticks
#include "../src/streamview.cpp"
