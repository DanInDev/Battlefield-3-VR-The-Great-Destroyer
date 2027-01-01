// The mod's reads at addresses that may be anything (src/guardread.h, as camera::SafeRead and aimmemory::GuardedRead run it) against the stacks of this
// program's own threads, without the game. A thread makes its stack 88 KB deep and waits; its guard pages are read as the look's search read the game's;
// then it asks for 115 KB more, as the game's thread did as the mission after Comrades began (2026-12-16 13:39:27, bf3.exe+F274F7: 92 KB deep so far,
// the fault 26 pages under its top and 12288 bytes under its limit).
//   g1  both guard pages read by guardread::Read, each by itself, twice over: every read false, both armed after each, the 115 KB taken, no fault; with
//       what it keeps of the pages touched forgotten before each, all touched; with it kept, the first alone: the others asked after, not touched
//   g2  the same by the read as it was (a fault caught, nothing armed again): the game's crash, its fault's place under the limit the same (SKIP on a
//       Windows where a stack's guard pages come back by themselves)
//   g3  one read across the limit from below, from memory never committed, and from the last guard page up: false, both armed after
//   g4  other memory: plain, every byte; freed; no access (and none after); a read-only guard page (read-only and a guard page after); a read that runs
//       out of a plain page into a guard page (armed after, what it read before that of no matter: false)
//   g5  stacks that grow in steps of 4 to 60 KB while another thread reads their guard pages as fast as it can, 1.5 s: no fault (both touched one after
//       the other as the thread passed them: 1 thread in 1,400 gone, till the read asked first where it had touched one); and the read as it was,
//       at it the same way, in a process of its own (this program's, "oldrace"): faults caught, or that process gone with the game's C0000005 where the
//       stack grew outside what catches them (in this one it took the rest of the test with it, 2 runs of 10); SKIP when it meets none
//   g6  the counts the log says: each touch counted once, none left
//   w1  the wiring, read from the sources (run from the project's folder or a worktree; SKIP elsewhere): camera::SafeRead and aimmemory::GuardedRead are
//       guardread::Read, and no other read of src\ at a computed address catches a fault without it but gamebuild.cpp's (bf3.exe's own image alone)
// Usage: guardreadtest   (the exit code is the number of failed checks)

#include <windows.h>

#include <malloc.h>

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "../src/guardread.h"

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1200];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-3s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
void Skip(const char* id, const char* what, const char* why) {
    std::printf("%-3s SKIP  %s | %s\n", id, what, why);
    ++g_skipped;
}

// The read as it was: a fault caught, a guard page left switched off.
bool OldRead(uintptr_t address, void* out, size_t size) {
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(address), size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
using ReadFn = bool (*)(uintptr_t, void*, size_t);

const NT_TIB* Tib() { return reinterpret_cast<const NT_TIB*>(NtCurrentTeb()); }
uintptr_t Limit(const volatile NT_TIB* tib) { return reinterpret_cast<uintptr_t>(tib->StackLimit); }

__declspec(noinline) int Deep(size_t bytes) {
    volatile char* p = static_cast<volatile char*>(_alloca(bytes));
    p[0] = 1;
    return p[0];
}
struct Fault {
    DWORD code = 0;
    uintptr_t at = 0, limit = 0;
};
int Caught(const EXCEPTION_POINTERS* info, Fault& f) {
    f.code = info->ExceptionRecord->ExceptionCode;
    f.at = info->ExceptionRecord->NumberParameters >= 2 ? static_cast<uintptr_t>(info->ExceptionRecord->ExceptionInformation[1]) : 0;
    f.limit = Limit(Tib());
    return EXCEPTION_EXECUTE_HANDLER;
}
void DeepGuarded(size_t bytes, Fault& f) {
    __try {
        Deep(bytes);
    } __except (Caught(GetExceptionInformation(), f)) {
        if (f.code == static_cast<DWORD>(EXCEPTION_STACK_OVERFLOW))
            _resetstkoflw();
    }
}

// A thread 88 KB deep that waits, then asks for 115 KB more.
struct Grown {
    HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr), go = CreateEventW(nullptr, FALSE, FALSE, nullptr), thread = nullptr;
    uintptr_t top = 0, limit = 0, bottom = 0;
    Fault fault;
    static DWORD WINAPI Run(void* self) {
        auto& g = *static_cast<Grown*>(self);
        Deep(88 * 1024);
        g.top = reinterpret_cast<uintptr_t>(Tib()->StackBase), g.limit = Limit(Tib());
        MEMORY_BASIC_INFORMATION m{};
        VirtualQuery(reinterpret_cast<LPCVOID>(g.limit), &m, sizeof(m));
        g.bottom = reinterpret_cast<uintptr_t>(m.AllocationBase);
        SetEvent(g.ready);
        WaitForSingleObject(g.go, INFINITE);
        DeepGuarded(0x1C488, g.fault);
        return 0;
    }
    Grown() {
        thread = CreateThread(nullptr, 1 << 20, Run, this, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        WaitForSingleObject(ready, INFINITE);
    }
    void Finish() {
        SetEvent(go);
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread), CloseHandle(ready), CloseHandle(go);
    }
    // How many guard pages lie under the limit now, one after the other.
    int Guards() const {
        int n = 0;
        MEMORY_BASIC_INFORMATION m{};
        for (uintptr_t at = limit - 0x1000; at > bottom && VirtualQuery(reinterpret_cast<LPCVOID>(at), &m, sizeof(m)) == sizeof(m) && m.State == MEM_COMMIT &&
                                            (m.Protect & PAGE_GUARD);
             at -= 0x1000)
            ++n;
        return n;
    }
};

// What the read keeps of the pages it touched, forgotten.
void Forget() {
    for (auto& block : guardread::g_touched)
        block = 0;
}

void Stacks() {
    uint8_t to[0x2000];
    const uint32_t armedBefore = guardread::g_armed.load(), leftBefore = guardread::g_left.load();
    uint32_t touches = 0;
    int pages = 0;
    for (const bool kept : {false, true}) {
        Grown g;
        pages = g.Guards();
        bool none = true, on = pages > 0;
        const uint32_t before = guardread::g_armed.load();
        Forget();
        for (int round = 0; round < 2; ++round)
            for (int k = 1; k <= pages; ++k) {
                if (!kept)
                    Forget();
                none = none && !guardread::Read(g.limit - static_cast<uintptr_t>(k) * 0x1000 + 0x40, to, 0x20C);
                on = on && g.Guards() == pages;
            }
        const uint32_t touched = guardread::g_armed.load() - before, due = kept ? 1u : static_cast<uint32_t>(pages) * 2;
        touches += due;
        const bool live = guardread::Read(g.limit + 0x40, to, 0x20C);  // (the stack's own last page, beside them: read)
        g.Finish();
        Report(kept ? "g1k" : "g1", "guard pages read by guardread::Read, then 115 KB more", none && on && live && touched == due && !g.fault.code,
               "%d guard pages under a stack %u KB deep, each read twice: %s, %s, %u of %d reads a touch; the live page beside them %s; then %s", pages,
               static_cast<unsigned>((g.top - g.limit) / 1024), none ? "nothing read" : "SOMETHING READ", on ? "every one armed after each read" : "SOME LEFT OFF", touched, pages * 2,
               live ? "read" : "NOT READ", g.fault.code ? "IT FAULTED" : "the 115 KB taken, no fault");
    }
    {
        Grown g;
        for (int k = 1; k <= pages; ++k)
            OldRead(g.limit - static_cast<uintptr_t>(k) * 0x1000 + 0x40, to, 0x20C);
        const int after = g.Guards();
        g.Finish();
        if (!g.fault.code)
            Skip("g2", "the read as it was, then 115 KB more", "no fault: this Windows arms a stack's guard pages again by itself");
        else
            Report("g2", "the read as it was, then 115 KB more: the game's crash",
                   g.fault.code == EXCEPTION_ACCESS_VIOLATION && g.fault.limit == g.limit && g.limit - g.fault.at == static_cast<uintptr_t>(pages + 1) * 0x1000,
                   "%d of %d guard pages left; %08X at %u pages under the top, %u bytes under the limit, the limit where it was (the game's: C0000005, 26, 12288)", after,
                   pages, static_cast<unsigned>(g.fault.code), static_cast<unsigned>((g.top - g.fault.at) / 0x1000), static_cast<unsigned>(g.limit - g.fault.at));
    }
    {
        Grown g;
        const uintptr_t lowest = g.limit - static_cast<uintptr_t>(pages) * 0x1000;
        bool none = true;
        for (const auto& r : {std::pair<uintptr_t, size_t>{lowest - 0x800, 0x1000}, {lowest, sizeof(to)}, {g.limit - 0x10, 0x100}})
            for (const bool kept : {false, true}) {  // (the second time round it asks)
                if (!kept)
                    Forget();
                none = !guardread::Read(r.first, to, r.second) && none;
            }
        touches += 2;  // (the first ends on the page under them, never committed)
        const int after = g.Guards();
        g.Finish();
        Report("g3", "reads across them", none && after == pages && !g.fault.code, "from under them, from the last up, across the limit: %s, %d of %d armed after; then %s",
               none ? "nothing read" : "SOMETHING READ", after, pages, g.fault.code ? "IT FAULTED" : "no fault");
    }
    {
        auto* at = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x4000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        for (int i = 0; i < 0x4000; ++i)
            at[i] = static_cast<uint8_t>(i * 7 + (i >> 8));
        const auto a = reinterpret_cast<uintptr_t>(at);
        const bool plain = guardread::Read(a + 3, to, 0x1FF0) && !std::memcmp(to, at + 3, 0x1FF0);
        DWORD was = 0;
        VirtualProtect(at + 0x1000, 0x1000, PAGE_NOACCESS, &was);
        VirtualProtect(at + 0x2000, 0x1000, PAGE_READONLY | PAGE_GUARD, &was);
        const auto protect = [&](size_t offset) {
            MEMORY_BASIC_INFORMATION m{};
            VirtualQuery(at + offset, &m, sizeof(m));
            return m.Protect;
        };
        const bool closed = !guardread::Read(a + 0x1800, to, 16) && protect(0x1000) == PAGE_NOACCESS;
        const bool readOnly = !guardread::Read(a + 0x2800, to, 16) && protect(0x2000) == (PAGE_READONLY | PAGE_GUARD);
        VirtualProtect(at + 0x1000, 0x1000, PAGE_READWRITE, &was);
        Forget();
        const bool into = !guardread::Read(a + 0x1FF0, to, 0x40) && protect(0x2000) == (PAGE_READONLY | PAGE_GUARD) && protect(0x1000) == PAGE_READWRITE &&
                          !guardread::Read(a + 0x1FF0, to, 0x40) && guardread::Read(a + 0x1FC0, to, 0x40) && !std::memcmp(to, at + 0x1FC0, 0x40);  // (asked: up to it, read)
        touches += 2;
        VirtualFree(at, 0, MEM_RELEASE);
        const bool freed = !guardread::Read(a, to, 16) && !guardread::Read(0, to, 4) && !guardread::Read(0xFFFFFFF0u, to, 64);
        Report("g4", "other memory", plain && closed && readOnly && into && freed, "plain %s, no access %s, a read-only guard page %s, out of a page into it %s, freed and nothing there %s",
               plain ? "every byte" : "WRONG", closed ? "refused, as it was" : "WRONG", readOnly ? "refused, armed again read-only" : "WRONG", into ? "refused, armed again" : "WRONG",
               freed ? "refused" : "WRONG");
    }
    const uint32_t armed = guardread::g_armed.load() - armedBefore, left = guardread::g_left.load() - leftBefore;
    Report("g6", "the log's counts", armed == touches && left == 0, "%u touches made here, %u counted as armed again, %u left", touches, armed, left);
}

// A stack that grows in steps while another thread reads its guard pages as fast as it can.
struct Race {
    std::atomic<const NT_TIB*> tib{nullptr};
    std::atomic<bool> done{false};
    HANDLE over = CreateEventW(nullptr, TRUE, FALSE, nullptr);  // (the reader done with it: its block is gone with the thread)
    unsigned seed = 1;
    Fault fault;
    int steps = 0;
    static DWORD WINAPI Run(void* self) {
        auto& r = *static_cast<Race*>(self);
        r.tib = Tib();
        size_t deep = 0;
        unsigned x = r.seed;
        while (deep < 900 * 1024 && !r.fault.code) {
            x = x * 1664525u + 1013904223u;
            deep += 4096 + (x >> 16) % (56 * 1024);
            DeepGuarded(deep, r.fault);
            ++r.steps;
            SwitchToThread();
        }
        r.done = true;
        WaitForSingleObject(r.over, INFINITE);
        return 0;
    }
};
int Races(ReadFn read, DWORD most, int& threads, int& steps, uint64_t& reads) {
    int faults = 0;
    threads = steps = 0, reads = 0;
    uint8_t to[64];
    const ULONGLONG began = GetTickCount64();
    while (GetTickCount64() - began < most) {
        Race r;
        r.seed = static_cast<unsigned>(threads) * 7919u + 17u;
        const HANDLE t = CreateThread(nullptr, 1 << 20, Race::Run, &r, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        while (!r.tib)
            YieldProcessor();
        while (!r.done) {
            const uintptr_t limit = Limit(r.tib.load());
            read(limit - 0x1000 + 0x80, to, sizeof(to));
            read(limit - 0x2000 + 0x80, to, sizeof(to));
            reads += 2;
        }
        SetEvent(r.over);
        WaitForSingleObject(t, INFINITE);
        CloseHandle(t), CloseHandle(r.over);
        faults += r.fault.code != 0;
        steps += r.steps;
        ++threads;
    }
    return faults;
}
// This program once more with that word: its exit code. (No error box of Windows' for one that faults.)
bool Apart(const char* word, DWORD most, DWORD& code) {
    char self[MAX_PATH];
    const DWORD n = GetModuleFileNameA(nullptr, self, sizeof(self));
    if (!n || n >= sizeof(self))
        return false;
    std::string line = "\"" + std::string(self) + "\" " + word;
    STARTUPINFOA start{};
    start.cb = sizeof(start);
    PROCESS_INFORMATION run{};
    if (!CreateProcessA(self, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &start, &run))
        return false;
    const bool over = WaitForSingleObject(run.hProcess, most) == WAIT_OBJECT_0;
    if (!over)
        TerminateProcess(run.hProcess, 0);
    const bool said = GetExitCodeProcess(run.hProcess, &code) != 0;
    CloseHandle(run.hThread), CloseHandle(run.hProcess);
    return over && said;
}
void Racing() {
    int threads = 0, steps = 0;
    uint64_t reads = 0;
    const int faults = Races(guardread::Read, 1500, threads, steps, reads);
    Report("g5", "stacks growing under the reads", faults == 0 && threads > 0, "%d threads, %d steps deeper, %llu reads at their guard pages meanwhile: %d faulted", threads, steps,
           static_cast<unsigned long long>(reads), faults);
    DWORD code = 0;
    if (!Apart("oldrace", 30000, code))
        Skip("g5b", "the read as it was, at it the same way", "this program couldn't be run a second time");
    else if (!code)
        Skip("g5b", "the read as it was, at it the same way", "met no fault this time");
    // (C0000028, STATUS_BAD_STACK: the same fault, met where Windows could no longer walk the stack to hand it on; about 1 run in 6, 2027-01-01)
    else if (code == EXCEPTION_ACCESS_VIOLATION || code == static_cast<DWORD>(EXCEPTION_STACK_OVERFLOW) || code == 0xC0000028)
        Report("g5b", "the read as it was, at it the same way", true, "its process gone with %08X, as the game was", static_cast<unsigned>(code));
    else  // (a count, or some other end than a fault's: 1 million threads in a second there aren't)
        Report("g5b", "the read as it was, at it the same way", code < 1000000, "%u threads faulted", static_cast<unsigned>(code));
}

bool Slurp(const std::filesystem::path& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    out.assign(std::istreambuf_iterator<char>(f), {});
    std::erase(out, '\r');
    return true;
}
void Wiring() {
    std::string camera, reach;
    if (!Slurp("src\\camera.cpp", camera) || !Slurp("src\\aimmemory.h", reach)) {
        Skip("w1", "the wiring", "no src\\camera.cpp here");
        return;
    }
    const bool both = camera.find("bool SafeRead(uintptr_t address, void* out, size_t size) {\n    return guardread::Read(address, out, size);\n}") != std::string::npos &&
                      reach.find("inline bool GuardedRead(uintptr_t address, void* out, size_t size) {\n    return guardread::Read(address, out, size);\n}") != std::string::npos;
    // Every other read of a computed address under a plain catch: a __try whose first line copies out of memory.
    std::string others;
    int files = 0;
    for (const auto& e : std::filesystem::directory_iterator("src")) {
        std::string text;
        const std::string name = e.path().filename().string();
        if (!e.is_regular_file() || name == "guardread.h" || !Slurp(e.path(), text))
            continue;
        ++files;
        for (size_t at = text.find("__try {\n"); at != std::string::npos; at = text.find("__try {\n", at + 1)) {
            const size_t line = at + 8, end = text.find('\n', line);
            if (text.substr(line, end - line).find("std::memcpy(out, reinterpret_cast<const void*>") != std::string::npos && name != "gamebuild.cpp")
                others += (others.empty() ? "" : ", ") + name;
        }
    }
    Report("w1", "the wiring", both && others.empty() && files > 100, "camera::SafeRead and aimmemory::GuardedRead %s guardread::Read; of %d files with another read of their own: %s",
           both ? "are" : "AREN'T", files, others.empty() ? "none" : others.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc > 1 && !std::strcmp(argv[1], "oldrace")) {
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        int threads = 0, steps = 0;
        uint64_t reads = 0;
        return Races(OldRead, 1000, threads, steps, reads);
    }
    Stacks();
    Racing();
    Wiring();
    std::printf("guardreadtest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
