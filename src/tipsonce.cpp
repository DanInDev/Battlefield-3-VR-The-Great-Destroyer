#include "tipsonce_run.h"

#include <windows.h>

#include <atomic>
#include <mutex>
#include <string>

#include "log.h"
#include "soundsdir.h"
#if __has_include("taught.h")
#include "taught.h"  // bool Show(const char* id): the game's own tip still to be shown; void Done(const char* id)
#define TIPSONCE_BY_TAUGHT 1
#else
#define TIPSONCE_BY_TAUGHT 0
#endif

namespace tipsonce {
namespace {

std::atomic<int> g_mode{kDefault};
std::atomic<uint64_t> g_seen{0};
std::atomic<bool> g_loaded{false};
std::mutex g_file;

std::wstring Folder() { return soundsdir::UserRoot(); }

// What's been shown, written whole (a file cut short only shows a tip or two again).
void SaveNow() {
    std::lock_guard lock(g_file);
    const std::wstring folder = Folder();
    DWORD error = folder.empty() ? ERROR_PATH_NOT_FOUND : 0;
    if (!error) {
        CreateDirectoryW(folder.c_str(), nullptr);
        char text[kMostText];
        const size_t n = Write(g_seen.load(std::memory_order_acquire), text);
        const HANDLE h = CreateFileW((folder + L"\\tips_shown.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD wrote = 0;
        if (h == INVALID_HANDLE_VALUE || !WriteFile(h, text, static_cast<DWORD>(n), &wrote, nullptr) || wrote != n)
            error = GetLastError() ? GetLastError() : ERROR_WRITE_FAULT;
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
    }
    static bool s_said = false;
    if (error && !s_said) {
        s_said = true;
        Log("Tips once: what's been shown couldn't be kept in %%LOCALAPPDATA%%\\BF3 VR\\tips_shown.txt (Windows' error %lu): once each in this run of the game only",
            error);
    }
}
void CALLBACK SaveWork(PTP_CALLBACK_INSTANCE, void*) { SaveNow(); }
void Save() {
    if (!TrySubmitThreadpoolCallback(&SaveWork, nullptr, nullptr))
        SaveNow();
}

int Count(uint64_t v) {
    int n = 0;
    for (; v; v &= v - 1)
        ++n;
    return n;
}

}  // namespace

void ReadText(char* text) {
    const int mode = TakeLines(text), was = g_mode.exchange(mode, std::memory_order_relaxed);
    if (!TIPSONCE_BY_TAUGHT && mode == 2 && was != 2 && g_loaded.load(std::memory_order_acquire)) {
        Log("Tips once: the %d kinds of tip shown so far forgotten (weapon.txt tipsonce 2)", Count(g_seen.exchange(0, std::memory_order_acq_rel)));
        Save();
    }
}

void Load() {
    if (g_loaded.load(std::memory_order_acquire))
        return;
#if TIPSONCE_BY_TAUGHT
    g_loaded.store(true, std::memory_order_release);
    Log("Tips once: %s (weapon.txt tipsonce %d)", g_mode.load(std::memory_order_relaxed) ? "each of the game's own tips is shown once on this PC, kept with what the mod taught"
                                                                                        : "off: the game's own tips every time",
        g_mode.load(std::memory_order_relaxed));
#else
    uint64_t seen = 0;
    if (const std::wstring folder = Folder(); !folder.empty()) {
        std::lock_guard lock(g_file);
        const HANDLE h =
            CreateFileW((folder + L"\\tips_shown.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            char text[kMostText + 1024];  // (a later build's may have more lines)
            DWORD read = 0;
            if (ReadFile(h, text, sizeof(text), &read, nullptr))
                seen = Parse(text, read);
            CloseHandle(h);
        }
    }
    const int mode = g_mode.load(std::memory_order_relaxed);
    g_seen.store(mode == 2 ? 0 : seen, std::memory_order_release);
    g_loaded.store(true, std::memory_order_release);
    if (mode == 2 && seen)
        Save();
    if (mode)
        Log("Tips once: each of the game's own tips is shown once on this PC, then never again (weapon.txt tipsonce %d); %d kinds shown before now%s", mode,
            Count(seen), mode == 2 ? ", forgotten" : "");
    else
        Log("Tips once: off (weapon.txt tipsonce 0): the game's own tips every time");
#endif
}

Verdict Ask(const Row* rows, int count) {
    if (!g_mode.load(std::memory_order_relaxed) || !g_loaded.load(std::memory_order_acquire))
        return {true, Why::kNotListed, 0};
#if TIPSONCE_BY_TAUGHT
    return Decide(rows, count, SeenBy(LessonsOf(rows, count), [](const char* id) { return !taught::Show(id); }), true);
#else
    return Decide(rows, count, g_seen.load(std::memory_order_acquire), false);
#endif
}

void Shown(uint64_t teaches) {
#if TIPSONCE_BY_TAUGHT
    SeenBy(teaches, [](const char* id) { return taught::Done(id), false; });
#endif
    if (!TIPSONCE_BY_TAUGHT && teaches && (g_seen.fetch_or(teaches, std::memory_order_acq_rel) & teaches) != teaches)
        Save();
}

}  // namespace tipsonce
