// A bf3vr.ini copied over from an older release into this one (src/config.cpp itself, compiled in here, its file in a folder of the test's own under the
// temp folder, never the one beside the DLL), without the game. Every release's file up to 0.1.24 said [world] corpse_seconds=600: the shipped number,
// nobody's choice, and with it Operation Guillotine can stand still after its canal for up to ten minutes (docs/research/missions/guillotine.md, 10).
// Each check prints PASS or FAIL, then the totals; the exit code is the number failed.
//   1  this release's own file (release\settings\bf3vr.ini): a dead soldier's body lies the game's own time, nothing said of it
//   2  an old file (the same with 600, the one value of it that has changed since the first release): the game's own time too; said once, with the
//      number, whose it is and what it does
//   3  the old file's other values count as they stand, the player's own among them, and the mod leaves the file as it is
//   4  600 written another way (600.0, blanks round it, words after it): as 2
//   5  any other number counts as written (599, 601, 900, 30, 0.5), nothing said; a number below 0, no number, no line: the game's own time
//   6  no file at all: the one the mod writes then has the game's own time, nothing said
//   7  RESOLUTION picked in VR SETTINGS (bf3vr.panel.ini beside it, or its copy in %LOCALAPPDATA%, here a folder of the test's own): both numbers of the
//      picture's size go up together, the view as wide; not picked, taken back or a broken file: bf3vr.ini's own
// Usage: oldinitest [an older release's bf3vr.ini]   (release\settings is looked for beside the build folder, then from the folder it's run in; 1 and its
// half of 2 SKIP without it. A file given is read as 2 has it, the file itself only copied.)

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>

// The DLL's own path as config.cpp asks for it: in the test's folder, so the bf3vr.ini it reads (and writes, where there is none) is never a player's.
static std::wstring g_dir;
static DWORD FakeModuleFileName(HMODULE, LPWSTR out, DWORD size) {
    const std::wstring path = g_dir + L"bf3vr.dll";
    if (!out || !size)
        return 0;
    wcsncpy_s(out, size, path.c_str(), _TRUNCATE);
    return static_cast<DWORD>(wcslen(out));
}
#define GetModuleFileNameW FakeModuleFileName
#include "../src/config.cpp"
#undef GetModuleFileNameW

static std::string g_said;  // the log's lines since the last start
namespace logx {
void Open(HMODULE) {}
void Write(const char* fmt, ...) {
    char line[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(line, sizeof(line), fmt, a);
    va_end(a);
    g_said += line;
    g_said += '\n';
}
}  // namespace logx

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;

void Check(bool ok, const char* what, const char* detail = "", ...) {
    char line[1024];
    va_list a;
    va_start(a, detail);
    vsnprintf(line, sizeof(line), detail, a);
    va_end(a);
    ++g_checks;
    g_failed += ok ? 0 : 1;
    std::printf("%s  %s%s%s\n", ok ? "PASS" : "FAIL", what, line[0] ? " | " : "", line);
}

bool ReadText(const std::wstring& path, std::string& text) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || !f)
        return false;
    text.clear();
    char b[4096];
    for (size_t n; (n = std::fread(b, 1, sizeof(b), f)) != 0;)
        text.append(b, n);
    std::fclose(f);
    return true;
}

// One start of the mod with this bf3vr.ini beside it (null: none), in a folder of its own.
std::wstring g_base;
int g_starts = 0;
float Start(const std::string* ini, const char* panel = nullptr, const char* copy = nullptr) {
    g_dir = g_base + std::to_wstring(++g_starts) + L"\\";
    CreateDirectoryW(g_dir.c_str(), nullptr);
    // (%LOCALAPPDATA% is this start's own folder: what the player of this PC picked is never read, nor written.)
    SetEnvironmentVariableW(L"LOCALAPPDATA", g_dir.substr(0, g_dir.size() - 1).c_str());
    CreateDirectoryW((g_dir + L"BF3 VR").c_str(), nullptr);
    const auto put = [](const std::wstring& path, const char* text) {
        FILE* f = nullptr;
        if (text && _wfopen_s(&f, path.c_str(), L"wb") == 0 && f)
            std::fputs(text, f), std::fclose(f);
    };
    put(g_dir + L"bf3vr.panel.ini", panel);
    put(g_dir + L"BF3 VR\\bf3vr.panel.ini", copy);
    const std::wstring file = g_dir + L"bf3vr.ini";
    DeleteFileW(file.c_str());
    if (ini) {
        FILE* f = nullptr;
        if (_wfopen_s(&f, file.c_str(), L"wb") == 0 && f) {
            std::fwrite(ini->data(), 1, ini->size(), f);
            std::fclose(f);
        }
    }
    config::Mutable() = config::Settings();
    g_said.clear();
    config::Load(nullptr);
    return config::Get().corpseSeconds;
}

// The log's lines that name the setting, and the last of them.
int Said(std::string* last = nullptr) {
    int lines = 0;
    for (size_t at = 0; at < g_said.size();) {
        const size_t end = g_said.find('\n', at);
        const std::string line = g_said.substr(at, end - at);
        if (line.find("corpse_seconds") != std::string::npos) {
            ++lines;
            if (last)
                *last = line;
        }
        at = end + 1;
    }
    return lines;
}

// The file with its corpse_seconds line saying something else ("" when it has no such line).
std::string With(const std::string& ini, const char* value) {
    const char* key = "\ncorpse_seconds=";
    const size_t at = ini.find(key);
    if (at == std::string::npos)
        return "";
    const size_t from = at + std::strlen(key);
    return ini.substr(0, from) + value + ini.substr(ini.find_first_of("\r\n", from));
}

// 2: the old number not obeyed, and the player told in one line: the number, whose it was, what it does.
void OldNumber(const std::string& ini, const char* what) {
    const float seconds = Start(&ini);
    std::string line;
    const int lines = Said(&line);
    Check(seconds == 0.0f, what, "%g s", seconds);
    Check(lines == 1 && line.find("600") != std::string::npos && line.find("0.1.24") != std::string::npos && line.find("Guillotine") != std::string::npos,
          "2   ... and said once, with the number, whose it is and what it does", "%d lines: %s", lines, line.c_str());
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    wchar_t temp[MAX_PATH] = {}, own[MAX_PATH] = {};
    if (!GetTempPathW(MAX_PATH, temp))
        return 1;
    g_base = std::wstring(temp) + L"bf3vr_oldinitest_" + std::to_wstring(GetCurrentProcessId()) + L"_";

    // 1, 2: this release's file, and the same as every release up to 0.1.24 shipped it.
    GetModuleFileNameW(nullptr, own, MAX_PATH);
    std::wstring beside = own;
    beside = beside.substr(0, beside.find_last_of(L"\\/") + 1) + L"..\\release\\settings\\bf3vr.ini";
    std::string shipped;
    if (ReadText(beside, shipped) || ReadText(L"release\\settings\\bf3vr.ini", shipped)) {
        const float seconds = Start(&shipped);
        Check(seconds == 0.0f && Said() == 0, "1   this release's own file: a body lies the game's own time, nothing said of it", "%g s, %d lines", seconds, Said());
        const std::string old = With(shipped, "600");
        Check(!old.empty(), "1   ... and it has the line at all");
        OldNumber(old, "2   the file as every release up to 0.1.24 had it (600): the game's own time too");
    } else {
        ++g_skipped;
        std::printf("SKIP  1   release\\settings\\bf3vr.ini isn't there (run it from the project's folder or a worktree's build)\n");
    }
    if (argc > 1) {
        std::string given;
        ReadText(argv[1], given);
        Check(given.find("\ncorpse_seconds=600") != std::string::npos, "2   the file given says 600", "%u bytes", static_cast<unsigned>(given.size()));
        OldNumber(given, "2   the file given: the game's own time");
    }
    const std::string mine =
        "[stereo]\r\nrender_fov=95\r\n\r\n[window]\r\nsize=2000\r\n\r\n[god]\r\nenabled=0\r\nvalue=500\r\n\r\n"
        "[world]\r\ncorpse_seconds=600\r\nshadowmap_resolution=2304\r\nmotion_blur_passes=0\r\npickup_seconds=300\r\n";
    OldNumber(mine, "2   an old file with a player's own numbers in it: the game's own time too");

    // 3: everything else of it as it stands (Load just read it), and the file itself untouched.
    const config::Settings& s = config::Get();
    Check(s.renderFovDeg == 95.0f && s.windowSize == 2000 && !config::GetGod().enabled && config::GetGod().value == 500.0f && s.shadowMapSize == 2304 &&
              s.motionBlurPasses == 0 && s.pickupSeconds == 300.0f,
          "3   its other values count as they stand", "render_fov %g, size %d, god %d at %g, shadow maps %d, motion blur %d, pickup_seconds %g", s.renderFovDeg, s.windowSize,
          config::GetGod().enabled ? 1 : 0, config::GetGod().value, s.shadowMapSize, s.motionBlurPasses, s.pickupSeconds);
    std::string after;
    Check(ReadText(g_dir + L"bf3vr.ini", after) && after == mine, "3   the mod leaves the player's file as it is");

    // 4: the same number written another way.
    for (const char* value : {"600.0", " 600", "600 ", "\t600\t", "0600", "600 ; ten minutes"}) {
        const std::string ini = With(mine, value);
        const float seconds = Start(&ini);
        Check(seconds == 0.0f && Said() == 1, "4   600 written another way: the same", "\"%s\": %g s, %d lines", value, seconds, Said());
    }

    // 5: every other number is the player's.
    const struct { const char* value; float seconds; } numbers[] = {{"599", 599.0f}, {"601", 601.0f}, {"900", 900.0f}, {"30", 30.0f}, {"0.5", 0.5f},
                                                                   {"0", 0.0f}, {"-1", 0.0f}, {"-600", 0.0f}, {"", 0.0f}, {"long", 0.0f}};
    for (const auto& n : numbers) {
        const std::string ini = With(mine, n.value);
        const float seconds = Start(&ini);
        Check(seconds == n.seconds && Said() == 0, "5   any other number as written, nothing said", "\"%s\": %g s, %d lines", n.value, seconds, Said());
    }
    const std::string bare = "[world]\r\nshadowmap_resolution=2304\r\n";
    float seconds = Start(&bare);
    Check(seconds == 0.0f && Said() == 0, "5   no such line: the game's own time, nothing said", "%g s, %d lines", seconds, Said());

    // 6: no file: the mod writes its own.
    seconds = Start(nullptr);
    std::string written;
    ReadText(g_dir + L"bf3vr.ini", written);
    Check(written.find("\ncorpse_seconds=") != std::string::npos && seconds == 0.0f && Said() == 0,
          "6   no file: the one the mod writes has the game's own time, nothing said", "%u bytes written, %g s, %d lines", static_cast<unsigned>(written.size()), seconds, Said());

    // 7: RESOLUTION.
    {
        const std::string ini = "[stereo]\r\nrender_fov=106\r\npixels_per_tangent=906.2271\r\n\r\n[window]\r\nsize=2400\r\n", odd = "[window]\r\nsize=2000\r\n";
        const char *full = "[panel]\r\nsaved=5\r\nresolution=2\r\nend=1\r\n", *first = "[panel]\r\nsaved=6\r\nresolution=0\r\nend=1\r\n", *none = "[panel]\r\nsaved=7\r\nend=1\r\n";
        const struct { const char* what; const std::string* ini; const char *panel, *copy; int size, file; bool said; } picks[] = {
            {"not picked: as the file says", &ini, nullptr, nullptr, 2400, 2400, false},
            {"100%", &ini, full, nullptr, 3200, 2400, true},
            {"100% from the copy alone (a new download's folder)", &ini, nullptr, full, 3200, 2400, true},
            {"75% again, the newer file counts", &ini, full, first, 2400, 2400, true},
            {"RETURN TO DEFAULT, the newer file counts", &ini, none, full, 2400, 2400, false},
            {"a file cut short: as with none", &ini, "[panel]\r\nsaved=5\r\nresolution=2\r\n", nullptr, 2400, 2400, false},
            {"a number that is none of them: as with none", &ini, "[panel]\r\nsaved=5\r\nresolution=9\r\nend=1\r\n", nullptr, 2400, 2400, false},
            {"100% over a size of the player's own", &odd, full, nullptr, 3200, 2000, true},
            {"a size of the player's own, not picked", &odd, none, nullptr, 2000, 2000, false}};
        for (const auto& p : picks) {
            Start(p.ini, p.panel, p.copy);
            const config::Settings& now = config::Get();
            const bool wide = p.ini == &odd || std::fabs(now.renderFovDeg - 105.89f) < 0.02f;  // (the view as wide at every step)
            Check(now.windowSize == p.size && now.windowSizeFile == p.file && wide && (g_said.find("Resolution: ") != std::string::npos) == p.said,
                  "7   RESOLUTION", "%s: %d pixels (the file's %d), %.2f degrees, %s", p.what, now.windowSize, now.windowSizeFile, now.renderFovDeg, p.said ? "said" : "nothing said");
        }
    }

    for (int i = 1; i <= g_starts; ++i) {
        const std::wstring folder = g_base + std::to_wstring(i);
        DeleteFileW((folder + L"\\bf3vr.panel.ini").c_str());
        DeleteFileW((folder + L"\\BF3 VR\\bf3vr.panel.ini").c_str());
        RemoveDirectoryW((folder + L"\\BF3 VR").c_str());
        DeleteFileW((folder + L"\\bf3vr.ini").c_str());
        RemoveDirectoryW(folder.c_str());
    }
    std::printf("oldinitest: %d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
