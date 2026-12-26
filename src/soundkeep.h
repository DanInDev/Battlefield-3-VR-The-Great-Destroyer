#pragma once

// The made clips kept for the next start (src/soundmake.cpp), in the folder soundsdir.h picks: each clip its own wave file, written whole or not at all, and
// last a list of them, sounds.idx: each clip's name, its recipe (which bytes of the game's, which stretch, how cut), its length, its CRC-32 and how loud its
// whole wave is (handlevels.h). At every start each clip is read and held against the list: there, whole, of this version's recipe, or it's made again from
// the game's files. No list, or a damaged one: all are made, and only files that differ are written.
//
// A wave that has to give way to the mod's own (another version's, a recording, a player's own put there by hand) is moved to "replaced" beside the clips,
// not lost, "bolt (2).wav" when a "bolt.wav" is there already. Files the mod's table doesn't have are never touched.
//
// Text and numbers alone but for the two folders' functions at the end. tools/soundsinsidetest.cpp.

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "gamefiles.h"
#include "soundsdir.h"
#include "xasclip.h"

namespace soundkeep {

constexpr int kMaker = 1;  // raised when the cutting itself changes: every kept clip made again
constexpr const wchar_t* kList = L"sounds.idx";

inline uint32_t Crc32(const uint8_t* data, size_t size, uint32_t crc = 0) {
    struct Table {
        uint32_t t[256];
        Table() {
            for (uint32_t i = 0; i < 256; ++i) {
                uint32_t c = i;
                for (int k = 0; k < 8; ++k)
                    c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                t[i] = c;
            }
        }
    };
    static const Table table;
    crc = ~crc;
    for (size_t i = 0; i < size; ++i)
        crc = table.t[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// What a clip is made of, as one number (FNV-1a, 64 bits).
class Recipe {
public:
    Recipe() { Add(&kMaker, sizeof(kMaker)), Add(xasclip::kFadeInMs), Add(xasclip::kFadeOutMs); }
    void Add(const void* bytes, size_t size) {
        for (size_t i = 0; i < size; ++i)
            sum_ = (sum_ ^ static_cast<const uint8_t*>(bytes)[i]) * 1099511628211ull;
    }
    void Add(const char* text) { Add(text, std::strlen(text) + 1); }
    void Add(double v) { Add(&v, sizeof(v)); }
    void Add(uint32_t v) { Add(&v, sizeof(v)); }
    uint64_t Sum() const { return sum_; }

private:
    uint64_t sum_ = 14695981039346656037ull;
};

struct Kept {
    uint64_t recipe = 0;
    uint32_t bytes = 0, crc = 0;  // of its samples
    int wave = 0;                 // its whole wave's loudest 50 ms, in hundredths of a dB
};
using List = std::map<std::string, Kept>;

inline std::string Write(const List& list) {
    std::string text = "BF3 VR sounds 1\n";
    char line[160];
    for (const auto& [name, k] : list) {
        std::snprintf(line, sizeof(line), "%s %016llx %u %08x %d\n", name.c_str(), static_cast<unsigned long long>(k.recipe), k.bytes, k.crc, k.wave);
        text += line;
    }
    std::snprintf(line, sizeof(line), "end %zu %08x\n", list.size(), Crc32(reinterpret_cast<const uint8_t*>(text.data()), text.size()));
    return text + line;
}
// Empty: not a list, cut short or damaged anywhere (its last line's own sum).
inline List Read(const std::string& text) {
    List list;
    const size_t end = text.rfind("end ");
    if (text.rfind("BF3 VR sounds 1\n", 0) != 0 || end == std::string::npos || text[end - 1] != '\n' || text.back() != '\n')
        return list;
    size_t count = 0;
    unsigned crc = 0;
    if (sscanf_s(text.c_str() + end, "end %zu %x", &count, &crc) != 2 || crc != Crc32(reinterpret_cast<const uint8_t*>(text.data()), end))
        return list;
    for (size_t at = text.find('\n') + 1; at < end; at = text.find('\n', at) + 1) {
        char name[80];
        Kept k;
        unsigned long long recipe = 0;
        if (sscanf_s(text.c_str() + at, "%79s %llx %u %x %d", name, static_cast<unsigned>(sizeof(name)), &recipe, &k.bytes, &k.crc, &k.wave) != 5)
            return {};
        k.recipe = recipe;
        list[name] = k;
    }
    return list.size() == count ? list : List();
}

// ---- in a folder ----
inline List ReadList(const std::wstring& folder) {
    gamefiles::File f;
    if (folder.empty() || f.Open(folder + L"\\" + kList) || f.Size() > (1u << 20))
        return {};
    std::string text(static_cast<size_t>(f.Size()), '\0');
    if (text.empty() || f.Read(0, reinterpret_cast<uint8_t*>(text.data()), text.size(), {}) != text.size())
        return {};
    return Read(text);
}
// A clip's samples from its file when it's exactly the one the list says. False: not there, another size, another sum, or not such a wave.
inline bool ReadClip(const std::wstring& folder, const std::string& name, const Kept& k, std::vector<uint8_t>& pcm, const gamefiles::Pace& pace) {
    gamefiles::File f;
    if (!k.bytes || k.bytes > gamefiles::limits::kUnpacked || f.Open(soundsdir::ClipFile(folder, name)) || f.Size() != xasclip::kWavHead + k.bytes)
        return false;
    uint8_t head[xasclip::kWavHead], want[xasclip::kWavHead];
    xasclip::WavHead(k.bytes, want);
    pcm.resize(k.bytes);
    return f.Read(0, head, sizeof(head), pace) == sizeof(head) && !std::memcmp(head, want, sizeof(head)) && f.Read(sizeof(head), pcm.data(), pcm.size(), pace) == pcm.size() &&
           Crc32(pcm.data(), pcm.size()) == k.crc;
}
// Whether a file holds exactly these bytes.
inline bool Same(const std::wstring& file, const std::vector<uint8_t>& bytes) {
    gamefiles::File f;
    if (f.Open(file) || f.Size() != bytes.size())
        return false;
    std::vector<uint8_t> there(bytes.size());
    return f.Read(0, there.data(), there.size(), {}) == there.size() && there == bytes;
}
// This maker's own mark on the files it's writing ("bolt.wav.1234-1.part": the program's number first): two starts at once never write into each other's.
inline std::wstring Suffix() {
    static std::atomic<int> s_makers{0};
    return L"." + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(++s_makers) + L".part";
}
// Half-written files of a start that ended in the middle, removed: one whose program runs no more, or without a program's number and older than ten
// minutes (an older version's). How many.
inline int Sweep(const std::wstring& folder) {
    int gone = 0;
    WIN32_FIND_DATAW d{};
    const HANDLE h = FindFirstFileW((folder + L"\\*.part").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    do {
        std::wstring name = d.cFileName;
        if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || name.size() < 6)
            continue;
        name.resize(name.size() - 5);
        const size_t dot = name.find_last_of(L'.');
        const DWORD pid = dot == std::wstring::npos ? 0 : wcstoul(name.c_str() + dot + 1, nullptr, 10);
        bool dead = false;
        if (pid == GetCurrentProcessId()) {
            continue;
        } else if (pid) {
            const HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid);
            dead = p ? WaitForSingleObject(p, 0) == WAIT_OBJECT_0 : GetLastError() == ERROR_INVALID_PARAMETER;
            if (p)
                CloseHandle(p);
        } else {
            FILETIME now;
            GetSystemTimeAsFileTime(&now);
            const auto wide = [](const FILETIME& t) { return static_cast<uint64_t>(t.dwHighDateTime) << 32 | t.dwLowDateTime; };
            dead = wide(now) > wide(d.ftLastWriteTime) + 10ull * 60 * 10000000;
        }
        if (dead && DeleteFileW((folder + L"\\" + d.cFileName).c_str()))
            ++gone;
    } while (FindNextFileW(h, &d));
    FindClose(h);
    return gone;
}
// A whole wave about to be written over moved to "replaced", beside those of its name that are there already. 0: moved (moved counts it), or nothing there
// worth keeping; else why Windows couldn't: it must not be written over then.
inline DWORD Aside(const std::wstring& folder, const std::string& name, int& moved) {
    const std::wstring file = soundsdir::ClipFile(folder, name), to = folder + L"\\replaced";
    if (!soundsdir::Whole(file))
        return 0;
    if (const DWORD error = soundsdir::MakeFolder(to))
        return error;
    for (int n = 1;; ++n) {
        if (MoveFileExW(file.c_str(), soundsdir::ClipFile(to, n == 1 ? name : name + " (" + std::to_string(n) + ")").c_str(), 0)) {
            ++moved;
            return 0;
        }
        const DWORD error = GetLastError();
        if ((error != ERROR_ALREADY_EXISTS && error != ERROR_FILE_EXISTS) || n >= 99)
            return error ? error : ERROR_WRITE_FAULT;
    }
}

}  // namespace soundkeep
