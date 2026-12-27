#pragma once
// What the VR SETTINGS panel keeps, for good: bf3vr.panel.ini beside bf3vr.ini, and the same file in %LOCALAPPDATA%\BF3 VR, so that a new release unzipped into a
// new folder starts with it. Each write carries a number one higher than the last; of the two files the higher counts, and the other is written from it. A
// file cut short or not this one's counts as not there; a line it can't read is left out alone. "RETURN TO DEFAULT" writes the file with no choice in it, so an
// older copy never brings one back. No game calls: tools/vrmenutest.cpp.

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "vrpanel.h"

namespace vrkeep {

constexpr const wchar_t* kFile = L"bf3vr.panel.ini";
constexpr const char* kKeys[vrpanel::kSettings] = {"turn", "turn_degrees", "vignette", "seated_height_cm", "vibration", "game_hud", "target_cam_screen", "tank_motion",
                                                   "resolution"};

struct Kept {
    bool read = false;
    uint32_t number = 0;
    vrpanel::Choices choices;
};

inline std::string Text(const Kept& k) {
    std::string t =
        "; What was chosen on the VR SETTINGS panel beside the game's pause menu. It wins over bf3vr.ini and weapon.txt.\r\n"
        "; \"RETURN TO DEFAULT\" on the panel takes it all out again; so does deleting this file and its copy in %LOCALAPPDATA%\\BF3 VR.\r\n"
        "[panel]\r\n";
    char line[80];
    std::snprintf(line, sizeof(line), "saved=%u\r\n", k.number);
    t += line;
    for (int i = 0; i < vrpanel::kSettings; ++i)
        if (k.choices.set[i]) {
            std::snprintf(line, sizeof(line), "%s=%g\r\n", kKeys[i], vrpanel::Of(k.choices.value, i));
            t += line;
        }
    return t + "end=1\r\n";
}

inline Kept Parse(const std::string& text) {
    Kept k;
    bool number = false, end = false;
    for (size_t at = 0; at < text.size();) {
        size_t stop = text.find('\n', at);
        if (stop == std::string::npos)
            stop = text.size();
        std::string line = text.substr(at, stop - at);
        at = stop + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
            line.pop_back();
        const size_t equals = line.find('=');
        if (line.empty() || line[0] == ';' || line[0] == '[' || equals == std::string::npos)
            continue;
        const std::string key = line.substr(0, equals), value = line.substr(equals + 1);
        char* after = nullptr;
        const double v = std::strtod(value.c_str(), &after);
        if (value.empty() || !after || *after)
            continue;
        if (key == "saved" && v >= 1.0 && v < 4.0e9)
            k.number = static_cast<uint32_t>(v), number = true;
        else if (key == "end")
            end = true;
        else
            for (int i = 0; i < vrpanel::kSettings; ++i)
                if (key == kKeys[i] && vrpanel::Good(i, static_cast<float>(v)))
                    k.choices.set[i] = true, vrpanel::Of(k.choices.value, i) = static_cast<float>(v);
    }
    k.read = number && end;
    return k.read ? k : Kept{};
}

inline Kept Read(const std::wstring& path) {
    HANDLE f = path.empty() ? INVALID_HANDLE_VALUE
                            : CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return {};
    std::string text(8192, '\0');
    DWORD got = 0;
    const bool ok = ReadFile(f, text.data(), static_cast<DWORD>(text.size()), &got, nullptr) && got < text.size();
    CloseHandle(f);
    text.resize(ok ? got : 0);
    return Parse(text);
}

// Whole or not at all: written beside it, then moved into its place.
inline bool Write(const std::wstring& path, const Kept& k) {
    if (path.empty())
        return false;
    const std::wstring part = path + L".part";
    HANDLE f = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    const std::string text = Text(k);
    DWORD put = 0;
    const bool ok = WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &put, nullptr) && put == text.size();
    CloseHandle(f);
    if (ok && MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
        return true;
    DeleteFileW(part.c_str());
    return false;
}

struct Places {
    std::wstring beside, copy;  // the two files ("" none)
};
// folder: the mod's own, with a \ at its end; local: %LOCALAPPDATA% ("" not known).
inline Places PlacesFor(const std::wstring& folder, const std::wstring& local) {
    Places p;
    if (!folder.empty())
        p.beside = folder + kFile;
    if (!local.empty()) {
        const std::wstring own = local + L"\\BF3 VR";
        CreateDirectoryW(own.c_str(), nullptr);
        p.copy = own + L"\\" + kFile;
    }
    return p;
}
inline std::wstring Local() {  // %LOCALAPPDATA% ("" not known)
    wchar_t local[MAX_PATH] = L"";
    const DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    return n && n < MAX_PATH ? local : L"";
}
// The newer of the two as they stand, nothing written: config.cpp's, for RESOLUTION, which counts before there is a panel.
inline Kept Newest(const Places& p) {
    const Kept beside = Read(p.beside), copy = Read(p.copy);
    return !copy.read || (beside.read && beside.number >= copy.number) ? beside : copy;
}
enum class From : uint8_t { kNone, kBeside, kCopy };
// At the start: the newer of the two, the other made alike. A file the player deleted alone comes back from its copy, as a new folder's does.
inline Kept Start(const Places& p, From& from) {
    const Kept beside = Read(p.beside), copy = Read(p.copy);
    from = !beside.read && !copy.read ? From::kNone : !copy.read || (beside.read && beside.number >= copy.number) ? From::kBeside : From::kCopy;
    const Kept k = from == From::kBeside ? beside : from == From::kCopy ? copy : Kept{};
    if (from == From::kBeside && (!copy.read || copy.number != k.number))
        Write(p.copy, k);
    else if (from == From::kCopy)
        Write(p.beside, k);
    return k;
}
// After a change. The number of files written (2 both).
inline int Save(const Places& p, Kept& k) {
    ++k.number;
    k.read = true;
    return (Write(p.beside, k) ? 1 : 0) + (Write(p.copy, k) ? 1 : 0);
}

}  // namespace vrkeep
