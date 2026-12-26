#pragma once

// Where the open handcuff's piece (cuffpart.h) is kept: parts\cuff.bin, beside the mod's other pieces and by their rules (partsdir.h, soundsdir.h): the mod's own
// build\parts first, else %LOCALAPPDATA%\BF3 VR\parts. Cut from the player's own copy of the game on the player's own PC by the mod
// itself (cuffcut.h) the first time it's wanted; written whole or not at all, and cut again at the next start where neither folder can be written.

#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

#include "cuffpart.h"
#include "partsdir.h"
#include "soundsdir.h"

namespace cuffdir {

inline std::wstring File(const std::wstring& folder) { return folder + L"\\cuff.bin"; }

inline bool Read(const std::wstring& file, cuffpart::Piece& piece, std::string& why, bool& missing) {
    missing = false;
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        const DWORD e = GetLastError();
        missing = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
        why = missing ? "not there" : soundsdir::ErrorWords(e);
        return false;
    }
    std::vector<uint8_t> bytes(cuffpart::FileBytes() + 1);  // (one more: a longer file isn't it)
    DWORD got = 0;
    const bool read = ReadFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &got, nullptr) != 0;
    const DWORD e = read ? 0 : GetLastError();
    CloseHandle(h);
    if (!read) {
        why = soundsdir::ErrorWords(e);
        return false;
    }
    bytes.resize(got);
    return cuffpart::Unpack(bytes, piece, why);
}

// The piece from whichever folder holds it whole, build\parts first (modSounds: build\sounds). said: where it is, or why it isn't to be had, without the
// player's own folders' names.
inline bool Load(const std::wstring& modSounds, cuffpart::Piece& piece, std::string& said) {
    std::string why, broken;
    bool missing = false;
    if (Read(File(partsdir::Beside(modSounds)), piece, why, missing)) {
        said = "build\\parts\\cuff.bin";
        return true;
    }
    if (!missing)
        broken = "build\\parts\\cuff.bin: " + why;
    const std::wstring user = soundsdir::UserFolder();
    if (!user.empty() && soundsdir::Lower(soundsdir::Full(user)) != soundsdir::Lower(soundsdir::Full(modSounds))) {
        if (Read(File(partsdir::Beside(user)), piece, why, missing)) {
            said = "%LOCALAPPDATA%\\BF3 VR\\parts\\cuff.bin";
            return true;
        }
        if (!missing)
            broken += (broken.empty() ? "" : "; ") + ("%LOCALAPPDATA%\\BF3 VR\\parts\\cuff.bin: " + why);
    }
    said = broken.empty() ? "neither build\\parts nor %LOCALAPPDATA%\\BF3 VR\\parts has cuff.bin" : broken;
    return false;
}
// Kept for the next start: build\parts, else the Windows user's own. 0, or Windows' error.
inline DWORD Keep(const std::wstring& modSounds, const cuffpart::Piece& piece) {
    std::string why;
    const std::vector<uint8_t> file = cuffpart::Pack(piece, why);
    if (file.empty())
        return ERROR_INVALID_DATA;
    const auto write = [&](const std::wstring& folder) {
        const DWORD e = soundsdir::MakeFolder(folder);
        return e ? e : soundsdir::WriteWhole(File(folder), file.data(), file.size());
    };
    const DWORD e = write(partsdir::Beside(modSounds));
    const std::wstring user = e ? soundsdir::UserFolder() : std::wstring();
    return user.empty() ? e : write(partsdir::Beside(user));
}

}  // namespace cuffdir
