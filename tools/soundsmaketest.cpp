// Where the mod keeps its own sounds and the pieces of the game's meshes it draws (src/soundsdir.h, src/partsdir.h), without the game, without a sound
// played and without another program: nothing is copied or started here (until 2026-12-22 this test ran copies of gamesounds.exe in the temp folder,
// and Windows Security took them for a threat). Everything it writes goes into a folder of its own beside this program (build\), removed at the end; the
// Windows user's own folder (%LOCALAPPDATA%\BF3 VR) is one under it too: the real one is never touched. How the sounds are made is
// tools/soundsinsidetest.cpp's.
//   7  the mod's folder inside the game's folder (a made-up game's: Data\cas.cat): its own build\sounds there; 7b in the game's own top folder, or in a
//      folder of the game's without bf3vr.dll: the user's own folder
//   8  the mod beside the game in a folder whose name holds the game's ("Battlefield 3 VR" beside "Battlefield 3"): not inside it
//   9  build\sounds that can't be written (a file in its place; Windows refusing writes to it, as under Program Files): the user's own folder
//   10 OneDrive syncing build\sounds: the user's own folder
//   11 nowhere to write (neither can be): both reasons said
//   11b a folder whose name has letters outside this PC's own code page (an L with a stroke, a Greek and a Japanese one): written and read as any other
//   12 soundsdir.h itself: whole folder names, a clip written whole or not at all (no .part left), one cut short not whole, a full disk
//   13 a clip there in either folder found (Find, FindQuick, WholeIn); 13b cut short in the one and whole in the other
//   14 a piece of the game's meshes (src/ownmag.h: the MP7's magazine), a made-up one: read whole from either folder, one cut short is not there
//   15 no program named or started here: this test's own source
// Usage: soundsmaketest
// The exit code is the number of failed checks.
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/partsdir.h"
#include "../src/soundsdir.h"
#include "ownmagmade.h"

namespace {

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[6000];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    std::fflush(stdout);
    ++g_counted;
    g_failed += !pass;
}

std::string Narrow(const std::wstring& w) {
    std::string s;
    for (wchar_t c : w)
        s += c < 128 ? static_cast<char>(c) : '?';
    return s;
}

bool Has(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }

bool There(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

// A stand-in clip: a wave file's header whose size is the file's (soundsdir::Whole's), 200 bytes. cut: its header says 10,000 (cut short).
void WriteStandIn(const std::wstring& path, const std::string& name, bool cut = false) {
    std::string body(200, '\0');
    std::memcpy(body.data(), "RIFF", 4);
    const unsigned riff = cut ? 10000u : 192u;
    std::memcpy(body.data() + 4, &riff, 4);
    std::memcpy(body.data() + 8, "WAVEfmt ", 8);
    const std::string say = "a stand-in for " + name;
    std::memcpy(body.data() + 16, say.data(), std::min<size_t>(say.size(), 150));
    std::ofstream f(path, std::ios::binary);
    f.write(body.data(), static_cast<std::streamsize>(body.size()));
}

// Windows' access to a file or folder for everyone set by a security descriptor's words (SDDL).
bool SetAccess(const std::wstring& path, const wchar_t* sddl) {
    PSECURITY_DESCRIPTOR sd = nullptr;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl, SDDL_REVISION_1, &sd, nullptr))
        return false;
    BOOL present = FALSE, defaulted = FALSE;
    PACL dacl = nullptr;
    GetSecurityDescriptorDacl(sd, &present, &dacl, &defaulted);
    const DWORD e = SetNamedSecurityInfoW(const_cast<LPWSTR>(path.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
                                          nullptr, nullptr, dacl, nullptr);
    LocalFree(sd);
    return e == ERROR_SUCCESS;
}

void RemoveTree(const std::wstring& dir) {
    WIN32_FIND_DATAW d{};
    std::vector<std::wstring> stack{dir}, folders;
    while (!stack.empty()) {
        const std::wstring f = stack.back();
        stack.pop_back();
        folders.push_back(f);
        const HANDLE h = FindFirstFileW((f + L"\\*").c_str(), &d);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        do {
            if (!wcscmp(d.cFileName, L".") || !wcscmp(d.cFileName, L".."))
                continue;
            const std::wstring p = f + L"\\" + d.cFileName;
            if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                stack.push_back(p);
            else {
                SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(p.c_str());
            }
        } while (FindNextFileW(h, &d));
        FindClose(h);
    }
    for (size_t i = folders.size(); i-- > 0;)
        RemoveDirectoryW(folders[i].c_str());
}

std::string Said(const soundsdir::Choice& c) { return Narrow(c.folder) + " (" + c.why + ")"; }

std::string ReadText(const char* path) {
    for (const char* up : {"", "../"}) {
        std::ifstream f(std::string(up) + path, std::ios::binary);
        if (f) {
            std::stringstream ss;
            ss << f.rdbuf();
            return ss.str();
        }
    }
    return {};
}

}  // namespace

int wmain() {
    wchar_t me[MAX_PATH];
    GetModuleFileNameW(nullptr, me, MAX_PATH);
    const std::wstring self = me, folder = self.substr(0, self.find_last_of(L'\\') + 1) + L"soundsmaketest_work_" + std::to_wstring(GetCurrentProcessId());
    const std::wstring local = folder + L"\\local", user = local + L"\\BF3 VR\\sounds";
    SetEnvironmentVariableW(L"LOCALAPPDATA", local.c_str());
    for (const wchar_t* name : {L"OneDrive", L"OneDriveConsumer", L"OneDriveCommercial"})
        SetEnvironmentVariableW(name, nullptr);
    soundsdir::MakeFolder(folder);

    // 7-11: where the clips are written (soundsdir::Choose; a made-up game's folder with Data\cas.cat).
    {
        auto makeMod = [&](const std::wstring& build, bool dll) {
            soundsdir::MakeFolder(build);
            if (dll)
                std::ofstream(build + L"\\bf3vr.dll", std::ios::binary) << "a stand-in";
        };
        const std::wstring games = folder + L"\\games", game = games + L"\\Battlefield 3", inner = game + L"\\mod\\build";
        soundsdir::MakeFolder(game + L"\\Data");
        std::ofstream(game + L"\\Data\\cas.cat", std::ios::binary) << "made up";
        std::ofstream(game + L"\\bf3.exe", std::ios::binary) << "made up";
        makeMod(inner, true);
        const soundsdir::Choice in = soundsdir::Choose(inner, game);
        Report("7", "the mod's folder inside the game's folder: its own build\\sounds there, nothing else of the game's folder written",
               in.folder == inner + L"\\sounds" && !in.user && Has(in.why, "build\\sounds, the mod's own folder inside the game's folder") && !There(game + L"\\sounds"), "%s",
               Said(in).c_str());
        const soundsdir::Choice top = soundsdir::Choose(game, game);
        const std::wstring data = game + L"\\Data\\tools";
        makeMod(data, false);
        const soundsdir::Choice noDll = soundsdir::Choose(data, game);
        Report("7b", "the mod's files in the game's own top folder, or in a folder of the game's without bf3vr.dll: the user's own folder, never the game's",
               top.folder == user && top.user && Has(top.why, "the mod's files lie in the game's own top folder") && noDll.folder == user &&
                   Has(noDll.why, "isn't the mod's build folder (no bf3vr.dll in it)") && !There(game + L"\\sounds") && !There(data + L"\\sounds"),
               "%s || %s", Said(top).c_str(), Said(noDll).c_str());

        const std::wstring beside = games + L"\\Battlefield 3 VR\\build";
        makeMod(beside, true);
        const soundsdir::Choice next = soundsdir::Choose(beside, game);
        Report("8", "the mod beside the game in \"Battlefield 3 VR\": not inside \"Battlefield 3\", its own build\\sounds",
               next.folder == beside + L"\\sounds" && Has(next.why, "build\\sounds, the mod's own") && !Has(next.why, "inside") && !soundsdir::Inside(beside, game) &&
                   soundsdir::Inside(inner, game),
               "%s", Said(next).c_str());

        const std::wstring fileMod = folder + L"\\filemod";
        makeMod(fileMod, true);
        std::ofstream(fileMod + L"\\sounds", std::ios::binary) << "a file where the folder should be";
        const soundsdir::Choice fileWay = soundsdir::Choose(fileMod, L"");
        const std::wstring lockedMod = folder + L"\\lockedmod";
        makeMod(lockedMod, true);
        soundsdir::MakeFolder(lockedMod + L"\\sounds");
        const bool locked = SetAccess(lockedMod + L"\\sounds", L"D:P(D;OICI;0x6;;;WD)(A;OICI;FA;;;WD)");  // (no file or folder made in it)
        const soundsdir::Choice lockedWay = soundsdir::Choose(lockedMod, L"");
        SetAccess(lockedMod + L"\\sounds", L"D:P(A;OICI;FA;;;WD)");
        Report("9", "build\\sounds that can't be written (a file in its place; Windows refusing writes, as under Program Files): the user's own folder, Windows' error said",
               fileWay.folder == user && Has(fileWay.why, "Windows won't let it be written") && locked && lockedWay.folder == user && Has(lockedWay.why, "error 5"),
               "%s || locked %d: %s", Said(fileWay).c_str(), locked, Said(lockedWay).c_str());

        SetEnvironmentVariableW(L"OneDrive", games.c_str());
        const soundsdir::Choice oneDrive = soundsdir::Choose(beside, L"");
        SetEnvironmentVariableW(L"OneDrive", nullptr);
        Report("10", "OneDrive syncing build\\sounds: the user's own folder", oneDrive.folder == user && Has(oneDrive.why, "OneDrive syncs it"), "%s", Said(oneDrive).c_str());

        const std::wstring blocked = folder + L"\\local2";
        soundsdir::MakeFolder(blocked);
        std::ofstream(blocked + L"\\BF3 VR", std::ios::binary) << "a file where the folder should be";
        SetEnvironmentVariableW(L"LOCALAPPDATA", blocked.c_str());
        const soundsdir::Choice nowhere = soundsdir::Choose(fileMod, L"");
        SetEnvironmentVariableW(L"LOCALAPPDATA", local.c_str());
        Report("11", "nowhere to write (build\\sounds a file, the user's folder a file): none, both reasons said",
               nowhere.folder.empty() && Has(nowhere.why, "nowhere to write: build\\sounds can't be used (Windows won't let it be written") &&
                   Has(nowhere.why, "nor %LOCALAPPDATA%\\BF3 VR\\sounds (Windows won't let it be written"),
               "%s", nowhere.why.c_str());

        const std::wstring odd = folder + L"\\Pawe\x0142 \x03A9 \x65E5\\build";
        makeMod(odd, true);
        const soundsdir::Choice named = soundsdir::Choose(odd, game);
        std::string body(200, '\0');
        const unsigned riff = 192;
        std::memcpy(body.data(), "RIFF", 4), std::memcpy(body.data() + 4, &riff, 4), std::memcpy(body.data() + 8, "WAVE", 4);
        const DWORD made = named.folder.empty() ? ERROR_PATH_NOT_FOUND : soundsdir::WriteWhole(soundsdir::ClipFile(named.folder, "bolt"), body.data(), body.size());
        Report("11b", "a folder named with letters outside this PC's code page: its own build\\sounds, a clip written there and found again",
               named.folder == odd + L"\\sounds" && !made && soundsdir::Find(odd + L"\\sounds", "bolt") == odd + L"\\sounds\\bolt.wav" &&
                   soundsdir::FindQuick(odd + L"\\sounds", "bolt") == odd + L"\\sounds\\bolt.wav",
               "written %lu: %s", made, Said(named).c_str());
    }

    // 12: soundsdir.h itself.
    {
        const bool names = soundsdir::Inside(L"C:\\Games\\Battlefield 3\\build", L"C:\\Games\\Battlefield 3") &&
                           soundsdir::Inside(L"c:\\games\\BATTLEFIELD 3", L"C:\\Games\\Battlefield 3\\") &&
                           !soundsdir::Inside(L"C:\\Games\\Battlefield 3 VR\\build", L"C:\\Games\\Battlefield 3") &&
                           !soundsdir::Inside(L"D:\\Games\\Battlefield 3", L"C:\\Games\\Battlefield 3") && !soundsdir::Inside(L"C:\\Games", L"C:\\Games\\Battlefield 3");
        const std::wstring w = folder + L"\\whole";
        soundsdir::MakeFolder(w);
        std::string body(300, 'x');
        std::memcpy(body.data(), "RIFF", 4);
        const unsigned riff = 292;
        std::memcpy(body.data() + 4, &riff, 4);
        std::memcpy(body.data() + 8, "WAVE", 4);
        const DWORD ok = soundsdir::WriteWhole(w + L"\\a.wav", body.data(), body.size());
        const DWORD again = soundsdir::WriteWhole(w + L"\\a.wav", body.data(), body.size());
        CreateDirectoryW((w + L"\\b.wav").c_str(), nullptr);
        const DWORD blocked = soundsdir::WriteWhole(w + L"\\b.wav", body.data(), body.size());
        int parts = 0;
        WIN32_FIND_DATAW d{};
        if (const HANDLE h = FindFirstFileW((w + L"\\*.part").c_str(), &d); h != INVALID_HANDLE_VALUE) {
            do
                ++parts;
            while (FindNextFileW(h, &d));
            FindClose(h);
        }
        WriteStandIn(w + L"\\c.wav", "c", true);
        const soundsdir::Choice full = soundsdir::Choose(w, L"", ~0ull);
        Report("12", "soundsdir.h: whole folder names; a clip written whole (and again over itself), or not at all with no .part left; one cut short not whole; a full disk",
               names && !ok && !again && soundsdir::Whole(w + L"\\a.wav") && blocked && !parts && !soundsdir::Whole(w + L"\\c.wav") && full.folder.empty() &&
                   Has(full.why, "its disk is full"),
               "names %d, written %lu, again %lu, blocked %lu (%d .part left), cut short whole %d, full: %s", names, ok, again, blocked, parts,
               soundsdir::Whole(w + L"\\c.wav"), full.why.c_str());
    }

    // 13: a clip in either folder.
    const std::wstring sounds = folder + L"\\mod\\sounds";
    soundsdir::MakeFolder(sounds);
    soundsdir::MakeFolder(user);
    {
        auto path = [&](const char* name) { return soundsdir::ClipFile(sounds, name); };
        auto userPath = [&](const char* name) { return soundsdir::ClipFile(user, name); };
        WriteStandIn(path("one"), "one");
        WriteStandIn(userPath("two"), "two");
        const std::vector<std::string> a = soundsdir::WholeIn(sounds), b = soundsdir::WholeIn(user);
        Report("13", "a clip there in build\\sounds or in the user's own folder: found in whichever holds it, none where there's none",
               soundsdir::Find(sounds, "one") == path("one") && soundsdir::Find(sounds, "two") == userPath("two") && soundsdir::Find(sounds, "three").empty() &&
                   soundsdir::FindQuick(sounds, "one") == path("one") && soundsdir::FindQuick(sounds, "two") == userPath("two") && soundsdir::FindQuick(sounds, "three").empty() &&
                   a.size() == 1 && b.size() == 1,
               "%zu in build\\sounds, %zu in the user's own", a.size(), b.size());

        WriteStandIn(path("cut"), "cut", true);
        WriteStandIn(userPath("cut"), "cut");
        WriteStandIn(userPath("one"), "one");
        const std::wstring cutPlays = soundsdir::FindQuick(sounds, "cut"), wholePlays = soundsdir::FindQuick(sounds, "one");
        WriteStandIn(userPath("cut"), "cut", true);
        const std::wstring bothCut = soundsdir::FindQuick(sounds, "cut");
        DeleteFileW(path("one").c_str());
        const std::wstring userAlone = soundsdir::FindQuick(sounds, "one");
        Report("13b", "a clip cut short in build\\sounds and whole in the user's own folder: the whole one plays; whole in both, build\\sounds's",
               cutPlays == userPath("cut") && wholePlays == path("one") && bothCut == path("cut") && userAlone == userPath("one"),
               "cut short: %s; whole in both: %s; cut in both: %s; user's alone: %s", Narrow(cutPlays).c_str(), Narrow(wholePlays).c_str(), Narrow(bothCut).c_str(),
               Narrow(userAlone).c_str());
    }

    // 14: a piece of the game's own meshes, in "parts" beside the sounds. A made-up one with the real one's draws stands in.
    {
        const ownmag::Part& part = *ownmag::kParts[0];
        const std::wstring piece = partsdir::File(partsdir::Beside(sounds), part), own = partsdir::File(partsdir::Beside(user), part);
        std::vector<uint8_t> vertices, indices, v, i;
        std::string why, none, mod, users, cut;
        ownmagmade::Make(part, vertices, indices);
        const std::vector<uint8_t> file = ownmag::Pack(part, vertices, indices, why);
        const auto put = [&](const std::wstring& path, size_t bytes) {
            soundsdir::MakeFolder(path.substr(0, path.find_last_of(L'\\')));
            std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(file.data()), static_cast<std::streamsize>(bytes));
        };
        const bool noneThere = partsdir::Load(sounds, part, v, i, none);
        put(own, file.size());
        const bool inUsers = partsdir::Load(sounds, part, v, i, users) && v == vertices && i == indices;
        put(piece, file.size());
        const bool inMod = partsdir::Load(sounds, part, v, i, mod) && v == vertices && i == indices;
        DeleteFileW(own.c_str());
        put(piece, file.size() - 100);
        const bool short_ = partsdir::Load(sounds, part, v, i, cut);
        Report("14", "a piece of the game's meshes: read whole from build\\parts or the user's own; one cut short isn't there, said",
               file.size() == ownmag::FileBytes(part) && !noneThere && inUsers && Has(users, "%LOCALAPPDATA%") && inMod && Has(mod, "build\\parts") && !short_ && Has(cut, "build\\parts"),
               "%zu bytes | none: %s | %s | %s | cut short: %s", file.size(), none.c_str(), users.c_str(), mod.c_str(), cut.c_str());
    }

    // 15: this test starts nothing (the owner's Windows Security took the copies of the maker it once ran in the temp folder for a threat, 18 times in a night).
    {
        std::string text = ReadText("tools/soundsmaketest.cpp");
        const std::string starts = std::string("Create") + "Process", copies = std::string("Copy") + "File", temp = std::string("GetTemp") + "Path";
        const bool read = !text.empty();
        Report("15", "nothing copied, started or put in the temp folder by this test", !read || (!Has(text, starts) && !Has(text, copies) && !Has(text, temp)), "%s",
               read ? "its source read" : "its source not at hand (run it from the project's folder)");
    }

    RemoveTree(folder);
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
