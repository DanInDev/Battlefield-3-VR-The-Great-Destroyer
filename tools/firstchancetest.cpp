// firstchancetest: which of the game's access violations the log tells as they happen (src/firstchance.h).
#include <cstdio>

#include "../src/firstchance.h"

static int g_failed = 0, g_checks = 0;
static void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", what);
}

int main() {
    using firstchance::Tell;
    constexpr uintptr_t kBase = 0x400000, kSize = 0x2000000;
    firstchance::Told told;
    Check(Tell(told, 0xC0000005, kBase + 0x11B778E, kBase, kSize), "1. the crash of 2026-12-24 is told");
    Check(!Tell(told, 0xC0000005, kBase + 0x11B778E, kBase, kSize), "2. the same place again isn't");
    Check(!Tell(told, 0x80000004, kBase + 0x1000, kBase, kSize), "3. a watched camera's single step isn't");
    Check(!Tell(told, 0xE06D7363, kBase + 0x1000, kBase, kSize), "4. nor a C++ exception");
    Check(!Tell(told, 0xC0000005, 0, kBase, kSize) && !Tell(told, 0xC0000005, kBase - 1, kBase, kSize) && !Tell(told, 0xC0000005, kBase + kSize, kBase, kSize),
          "5. nor a guarded read of the mod's own, or anything outside the game's image");
    int more = 0;
    for (int i = 0; i < 100; ++i)
        more += Tell(told, 0xC0000005, kBase + 0x2000 + 16 * i, kBase, kSize);
    Check(more == firstchance::kPlaces - 1, "6. eight places in all, however many come");
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
