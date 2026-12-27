#pragma once

// Where the pieces of the game's own meshes the mod draws itself are kept (ownmag.h: the MP7's magazine, for a kit that brings none): "parts" beside
// either "sounds" folder, by soundsdir.h's rules: the mod's own build\parts first, else %LOCALAPPDATA%\BF3 VR\parts. One file a piece, cut from the
// player's own copy of the game by the mod itself on the player's own PC (src/soundmake.cpp), written whole or not at all; one cut short, or changed since,
// counts as not there and is made again. Read by the mod (skin.cpp) and by the maker.

#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

#include "ownmag.h"
#include "soundsdir.h"

namespace partsdir {

// The bytes the pieces may take, with room to spare (27 KB now).
constexpr unsigned long long kNeed = 1ull << 20;

// The pieces' folder beside a clips' folder ("...\sounds"), and a piece's file in one.
inline std::wstring Beside(const std::wstring& sounds) {
    const std::wstring full = soundsdir::Full(sounds);
    const size_t at = full.find_last_of(L'\\');
    return at == std::wstring::npos ? std::wstring() : full.substr(0, at) + L"\\parts";
}
inline std::wstring File(const std::wstring& folder, const ownmag::Part& part) {
    std::wstring w = folder + L"\\";
    for (const char* c = part.name; *c; ++c)
        w += static_cast<wchar_t>(static_cast<unsigned char>(*c));
    return w + L".bin";
}

// A piece's file read whole into its two buffers. False, and why: not there (missing true), or not that piece whole.
inline bool Read(const std::wstring& file, const ownmag::Part& part, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices, std::string& why,
                 bool& missing) {
    missing = false;
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        const DWORD e = GetLastError();
        missing = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
        why = missing ? "not there" : soundsdir::ErrorWords(e);
        return false;
    }
    std::vector<uint8_t> bytes(ownmag::FileBytes(part) + 1);  // (one more: a longer file isn't it)
    DWORD got = 0;
    const bool read = ReadFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &got, nullptr) != 0;
    const DWORD e = read ? 0 : GetLastError();
    CloseHandle(h);
    if (!read) {
        why = soundsdir::ErrorWords(e);
        return false;
    }
    bytes.resize(got);
    return ownmag::Unpack(part, bytes, vertices, indices, why);
}

// The piece from whichever folder holds it whole, build\parts first (modSounds: build\sounds). Said: where it is, or why it isn't to be had, both
// without the player's own folders' names.
inline bool Load(const std::wstring& modSounds, const ownmag::Part& part, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices, std::string& said) {
    const std::string name = std::string("\\") + part.name + ".bin";
    std::string why;
    bool missing = false;
    if (Read(File(Beside(modSounds), part), part, vertices, indices, why, missing)) {
        said = "build\\parts" + name;
        return true;
    }
    std::string broken = missing ? std::string() : "build\\parts" + name + ": " + why;
    const std::wstring user = soundsdir::UserFolder();
    if (!user.empty() && soundsdir::Lower(soundsdir::Full(user)) != soundsdir::Lower(soundsdir::Full(modSounds))) {
        if (Read(File(Beside(user), part), part, vertices, indices, why, missing)) {
            said = "%LOCALAPPDATA%\\BF3 VR\\parts" + name;
            return true;
        }
        if (!missing)
            broken += (broken.empty() ? "" : "; ") + ("%LOCALAPPDATA%\\BF3 VR\\parts" + name + ": " + why);
    }
    said = broken.empty() ? "neither build\\parts nor %LOCALAPPDATA%\\BF3 VR\\parts has " + std::string(part.name) + ".bin" : broken;
    return false;
}
inline bool There(const std::wstring& modSounds, const ownmag::Part& part) {
    std::vector<uint8_t> vertices, indices;
    std::string said;
    return Load(modSounds, part, vertices, indices, said);
}

}  // namespace partsdir
