#include "gamebuild.h"

#include <windows.h>

#include <cstdio>
#include <mutex>

namespace gamebuild {

namespace {

// The running game's own memory, read so that nothing the mod does can fault on it.
bool ReadOwn(uint32_t va, void* out, size_t n) {
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(static_cast<uintptr_t>(va)), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

enum State : int { kNotBegun, kJudging, kDone };
std::atomic<int> g_state{kNotBegun};
std::atomic<uint32_t> g_stamp{0};  // the PE stamp read at Begin (Stamp)
std::mutex g_judging;  // one look at a time (the judging thread's, Settle's)
Say g_say = nullptr;
ULONGLONG g_begun = 0;
unsigned g_waitMs = 0;
bool g_stampComes = false;  // a stamp of neither build waited for, not final (gamebuild.h's Begin)

void Said(bool known, const char* line) {
    if (g_say)
        g_say(known, line);
}

// The verdict, once (under g_judging): the build set, its line said.
void Done(const Verdict& v) {
    Set(v.build);
    g_state.store(kDone, std::memory_order_release);
    char line[600];
    const double seconds = static_cast<double>(GetTickCount64() - g_begun) / 1000.0;
    if (v.build != kUnknown)
        std::snprintf(line, sizeof(line),
                      "bf3.exe build: %s (checksum %08X; its code as the mod's table has it at %d of %d places, %.1f s after the mod went in): the "
                      "mod's game reads go by its table",
                      Name(v.build), static_cast<unsigned>(v.checksum), v.same, v.sites, seconds);
    else
        std::snprintf(line, sizeof(line),
                      "bf3.exe build not known: the mod's game reads are off (its stamp %08X says %s, but its code isn't that build's at %d of %d "
                      "places, the first at %08X, %.0f s after the mod went in). VR starts, but nothing of the game's is read or written at a fixed "
                      "place, so the mod's features in a level stay off: a game update the mod hasn't been mapped to; wait for a mod update",
                      static_cast<unsigned>(v.stamp), Name(v.stamped), v.sites - v.same, v.sites, static_cast<unsigned>(v.odd), seconds);
    Said(v.build != kUnknown, line);
}

// One look at the code while it's being judged: true once there's a verdict.
bool LookOnce() {
    std::lock_guard lock(g_judging);
    if (g_state.load(std::memory_order_acquire) != kJudging)
        return true;
    const Verdict v = Judge([](uint32_t va, void* out, size_t n) { return ReadOwn(va, out, n); });
    if (Final(v, g_stampComes, GetTickCount64() - g_begun >= g_waitMs)) {
        Done(v);
        return true;
    }
    return false;
}

DWORD WINAPI Judging(LPVOID) {
    while (!LookOnce())
        Sleep(25);
    return 0;
}

}  // namespace

void Begin(unsigned waitMs, Say say, bool stampComes) {
    int expected = kNotBegun;
    if (!g_state.compare_exchange_strong(expected, kJudging))
        return;
    g_say = say;
    g_begun = GetTickCount64();
    g_waitMs = waitMs;
    g_stampComes = stampComes;
    char line[600];
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if (base != kImageBase) {
        // (bf3.exe is never relocated: an image elsewhere isn't the game the tables were read in.)
        std::lock_guard lock(g_judging);
        Set(kUnknown);
        g_state.store(kDone, std::memory_order_release);
        std::snprintf(line, sizeof(line),
                      "bf3.exe build not known: the mod's game reads are off (the game's image is at %08X, not at %08X as both known builds are). VR "
                      "starts, but nothing of the game's is read or written at a fixed place, so the mod's features in a level stay off",
                      static_cast<unsigned>(base), static_cast<unsigned>(kImageBase));
        Said(false, line);
        return;
    }
    // The stamp now: one of neither build is final at once (unless it's to come: VU's client).
    const Verdict v = Judge([](uint32_t va, void* out, size_t n) { return ReadOwn(va, out, n); });
    g_stamp.store(v.stamp, std::memory_order_release);
    if (v.stamped == kUnknown && !stampComes) {
        std::lock_guard lock(g_judging);
        Set(kUnknown);
        g_state.store(kDone, std::memory_order_release);
        std::snprintf(line, sizeof(line),
                      "bf3.exe build not known: the mod's game reads are off (PE stamp %08X, checksum %08X: neither %08X, the build the mod was made "
                      "for, nor %08X, the 2026-12-10 update). VR starts, but nothing of the game's is read or written at a fixed place, so the mod's "
                      "features in a level stay off: a game update the mod hasn't been mapped to; wait for a mod update",
                      static_cast<unsigned>(v.stamp), static_cast<unsigned>(v.checksum), static_cast<unsigned>(kInfo[kOriginal].stamp),
                      static_cast<unsigned>(kInfo[kUpdate1210].stamp));
        Said(false, line);
        return;
    }
    if (LookOnce())
        return;
    if (HANDLE t = CreateThread(nullptr, 0, Judging, nullptr, 0, nullptr)) {
        CloseHandle(t);
        return;
    }
    // (No thread: judged here, as long as it takes.)
    while (!LookOnce())
        Sleep(25);
}

uint32_t Stamp() {
    return g_stamp.load(std::memory_order_acquire);
}

bool Settle() {
    if (g_state.load(std::memory_order_acquire) == kJudging)
        LookOnce();
    return Known();
}

}  // namespace gamebuild
