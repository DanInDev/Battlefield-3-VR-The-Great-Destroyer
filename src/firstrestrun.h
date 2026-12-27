// The holds known of every gun (firstrest.h) in the game: weapon.txt "firstrest", the file (build\firstrest.bin beside the DLL, else
// %LOCALAPPDATA%\BF3 VR\firstrest.bin) read and written on a thread of its own, and what skin.cpp asks: Give at a gun's first draw, Keep at its rest.
// A draw never waits for the disk: the lock here is only ever held for a copy.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include <windows.h>

#include "firstrest.h"
#include "log.h"
#include "soundsdir.h"

namespace firstrestrun {

inline std::atomic<bool> g_on{firstrest::kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }

inline std::mutex g_mutex;                    // the four below
inline std::vector<firstrest::Entry> g_kept;  // the last kept first
inline std::wstring g_file;                   // where it was read from or is written to
inline bool g_read = false;                   // the file read, or none there: nothing is written before (one kept before goes over it: ReadWork)
inline bool g_leave = false;                  // there, but it couldn't be opened: not written over in this start
inline std::atomic<bool> g_dirty{false};

inline std::wstring Beside() {  // the DLL's own folder
    wchar_t path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&g_on), &self);
    const DWORD n = GetModuleFileNameW(self, path, MAX_PATH);
    const std::wstring whole(path, n < MAX_PATH ? n : 0);
    const size_t slash = whole.rfind(L'\\');
    return slash == std::wstring::npos ? std::wstring() : whole.substr(0, slash);
}
// The two places, the mod's own folder first (g_testPlaces: the test's own instead).
inline std::vector<std::wstring> g_testPlaces;
inline std::vector<std::wstring> Places() {
    if (!g_testPlaces.empty())
        return g_testPlaces;
    std::vector<std::wstring> all;
    if (const std::wstring own = Beside(); !own.empty())
        all.push_back(own + L"\\firstrest.bin");
    if (const std::wstring user = soundsdir::UserRoot(); !user.empty())
        all.push_back(user + L"\\firstrest.bin");
    return all;
}
inline const char* Where(const std::wstring& file) {
    const std::wstring user = soundsdir::UserRoot();
    return !user.empty() && soundsdir::Inside(file, user) ? "%LOCALAPPDATA%\\BF3 VR\\firstrest.bin" : "build\\firstrest.bin";
}
// The file whole into bytes, none longer than a full one. 0, or Windows' error.
inline DWORD Load(const std::wstring& file, std::vector<uint8_t>& bytes) {
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return GetLastError();
    bytes.assign(firstrest::kMostBytes + 1, 0);
    DWORD got = 0, part = 0, error = 0;
    while (got < bytes.size()) {
        if (!ReadFile(h, bytes.data() + got, static_cast<DWORD>(bytes.size()) - got, &part, nullptr)) {
            error = GetLastError();
            break;
        }
        if (!part)
            break;
        got += part;
    }
    CloseHandle(h);
    bytes.resize(got);
    return error;
}
constexpr bool NotThere(DWORD error) { return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND || error == ERROR_INVALID_NAME || error == ERROR_BAD_NETPATH; }
constexpr int kTries = 10;            // of a file another program has open (a virus scanner, a sync), kTryMs apart
inline DWORD g_tryMs = 200;           // (the test's shorter)

inline DWORD WINAPI WriteWork(void*);

inline DWORD WINAPI ReadWork(void*) {
    const ULONGLONG began = GetTickCount64();
    std::vector<firstrest::Entry> read;
    std::wstring from;
    bool said = false, leave = false;
    for (const std::wstring& file : Places()) {
        std::vector<uint8_t> bytes;
        DWORD error = Load(file, bytes);
        for (int i = 1; i < kTries && error && !NotThere(error); ++i)
            Sleep(g_tryMs), error = Load(file, bytes);
        if (error) {
            if (!NotThere(error)) {
                Log("First hold: %s is there but can't be read (%s): left as it is, what's learnt is kept for this start of the game alone", Where(file), soundsdir::ErrorWords(error).c_str());
                said = leave = true;
            }
            continue;
        }
        int bad = 0;
        if (const char* no = firstrest::Read(bytes.data(), bytes.size(), read, &bad)) {
            Log("First hold: %s isn't used (%s, %u bytes): written anew as guns are held", Where(file), no, static_cast<unsigned>(bytes.size()));
            said = true;
            continue;
        }
        if (bad)
            Log("First hold: %s: %d holds in it that no hand can have, left out", Where(file), bad);
        from = file;
        break;
    }
    size_t count = 0;
    {
        std::lock_guard lock(g_mutex);
        for (size_t i = g_kept.size(); i-- > 0;)  // (learnt while it was read: over the file's)
            firstrest::Put(read, g_kept[i]);
        g_kept.swap(read);
        g_file = from;
        g_read = true;
        g_leave = leave;
        count = g_kept.size();
    }
    if (g_dirty.load())  // (learnt meanwhile: its writer found it unread and left it)
        QueueUserWorkItem(WriteWork, nullptr, WT_EXECUTELONGFUNCTION);
    if (!from.empty())
        Log("First hold: %u holds read from %s in %llu ms (its own thread): each gun's hands on it from its first picture (weapon.txt \"firstrest 0\" takes it off)",
            static_cast<unsigned>(count), Where(from), static_cast<unsigned long long>(GetTickCount64() - began));
    else if (!said)
        Log("First hold: none learnt on this PC yet: the %d that come with the mod till each gun's own is (weapon.txt \"firstrest 0\" takes it off)",
            firstrest::kShippedCount);
    return 0;
}

inline DWORD WINAPI WriteWork(void*) {
    static std::mutex s_one;  // (one writer at a time)
    std::lock_guard one(s_one);
    Sleep(300);  // (what's learnt in the same moment goes with it)
    std::vector<firstrest::Entry> kept;
    std::wstring first;
    {
        std::lock_guard lock(g_mutex);
        if (!g_read)
            return 0;  // (never over a file not read yet: ReadWork asks again)
        if (!g_dirty.exchange(false) || g_leave)
            return 0;
        kept = g_kept;
        first = g_file;
    }
    const std::vector<uint8_t> bytes = firstrest::Write(kept);  // (summed off the lock: a draw may be waiting for it)
    const size_t count = kept.size();
    std::vector<std::wstring> places = Places();
    if (!first.empty())
        places.insert(places.begin(), first);  // (where it was found, or last written)
    std::string why;
    for (const std::wstring& file : places) {
        DWORD e = file.rfind(L'\\') == std::wstring::npos ? ERROR_PATH_NOT_FOUND : soundsdir::MakeFolder(file.substr(0, file.rfind(L'\\')));
        if (!e)
            e = soundsdir::WriteWhole(file, bytes.data(), bytes.size());
        if (!e) {
            std::lock_guard lock(g_mutex);
            if (g_file != file)
                Log("First hold: %u holds written to %s (%u bytes)", static_cast<unsigned>(count), Where(file), static_cast<unsigned>(bytes.size()));
            g_file = file;
            return 0;
        }
        why += std::string(why.empty() ? "" : "; ") + Where(file) + ": " + soundsdir::ErrorWords(e);
    }
    static std::atomic<bool> s_said{false};
    if (!s_said.exchange(true))
        Log("First hold: what's learnt can't be written (%s): kept for this start of the game alone", why.c_str());
    return 0;
}
inline void Write() {
    if (!g_dirty.exchange(true))
        QueueUserWorkItem(WriteWork, nullptr, WT_EXECUTELONGFUNCTION);
}

// The word, from the whole of weapon.txt before its lines are split (null: no file); the file asked for the first time it's on.
inline void ReadWords(char* text) {
    const bool on = firstrest::ReadWord(text);
    static bool s_asked = false;
    if (g_on.exchange(on) != on)
        Log(on ? "First hold: each gun's hands on it from its first picture (weapon.txt firstrest 1, the default)"
               : "First hold: as before, learnt anew in every start (weapon.txt firstrest 0)");
    if (on && !s_asked) {
        s_asked = true;
        QueueUserWorkItem(ReadWork, nullptr, WT_EXECUTELONGFUNCTION);
    }
}

// ---- What skin.cpp asks ----
enum From : int { kNone = 0, kLearnt = 1, kShipped = 2, kGuess = 3 };
inline const char* FromName(int from) {
    return from == kLearnt ? "learnt here before" : from == kShipped ? "with the mod" : from == kGuess ? "a known gun's hands moved to its grips" : "none";
}
// A gun's hold on these arms, for its first draw (right, left: where its row has the palms; standIn: only about there). foregrip -1: not seen yet, the one
// learnt last. Seen (or none), one learnt with it goes before the mod's own, the mod's own with it before one learnt with the other: the left hand is 4 to 8 cm off then.
// (A guess only where the row's palms are given; the SMAW, gun 0, has none but its own.)
inline From Give(uint32_t gun, int arms, int foregrip, const float* right, const float* left, bool standIn, bool guess, firstrest::Entry& out) {
    if (!On())
        return kNone;
    firstrest::Entry learnt, own;
    bool haveLearnt = false, haveOwn = false;
    {
        std::lock_guard lock(g_mutex);
        if (const firstrest::Entry* e = firstrest::Find(g_kept, gun, arms, foregrip); e && firstrest::Fits(e->hold, right, left, standIn))
            learnt = *e, haveLearnt = true;
    }
    own.gun = gun, own.arms = static_cast<uint8_t>(arms);
    if (const firstrest::Shipped* s = gun ? firstrest::ShippedFor(gun, foregrip > 0 ? 1 : 0) : nullptr) {
        firstrest::Unpack(*s, own.hold);
        own.foregrip = static_cast<uint8_t>(s->foregrip);
        haveOwn = firstrest::Fits(own.hold, right, left, standIn);
    }
    if (haveLearnt && (foregrip < 0 || learnt.foregrip == foregrip || !haveOwn || own.foregrip != foregrip)) {
        out = learnt;
        return kLearnt;
    }
    out = own;
    if (haveOwn)
        return kShipped;
    out.foregrip = 0;
    return gun && guess && firstrest::Guess(right, left, out.hold) ? kGuess : kNone;
}
// The game's own hands at rest on a gun: kept (kNew: new or changed, the file written).
enum Kept : int { kRefused = 0, kSame = 1, kNew = 2 };
inline Kept Keep(const firstrest::Entry& e, const float* right, const float* left, bool standIn) {
    if (!On() || !firstrest::Good(e) || !firstrest::Fits(e.hold, right, left, standIn))
        return kRefused;
    bool changed = false;
    {
        std::lock_guard lock(g_mutex);
        changed = firstrest::Put(g_kept, e);
    }
    if (changed)
        Write();
    return changed ? kNew : kSame;
}

}  // namespace firstrestrun
