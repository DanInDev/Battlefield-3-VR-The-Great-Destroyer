// What the mod's code asks for and what the table of clips has, offline: tools/soundneeds.h against src/soundtable.h's rows and against the sources.
// Nothing of the game's read, nothing played.
//   build\soundneedstest.exe [the repository's folder]

#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <string>

#include "../src/soundtable.h"
#include "soundneeds.h"

namespace fs = std::filesystem;

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* format, ...) {
    char text[2000];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks;
    g_failed += !ok;
    printf("%s %s\n", ok ? "ok  " : "FAIL", text);
}
std::string Or(const std::string& s) { return s.empty() ? " none" : s; }

fs::path Root(int argc, wchar_t** argv) {
    if (argc > 1)
        return argv[1];
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    return fs::path(self).parent_path().parent_path();
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    using namespace soundneeds;
    // The table and the needs.
    std::string noRow, noReason, stale, strange, silent, quiet;
    int own = 0, borrowed = 0, shared = 0, absent = 0;
    for (const Gun& g : kGuns) {
        for (int c = 0; c < kCols; ++c) {
            const Need& n = g.need[c];
            const std::string at = std::string(" ") + g.name + "'s " + kColumns[c];
            if (!n.clip) {
                ++absent;
                if (!n.why)
                    noReason += at;
                else if (!std::strcmp(n.why, kSilent))
                    quiet += at;
                continue;
            }
            const int row = soundtable::Find(n.clip);
            const bool its = row >= 0 && !soundtable::At(row).borrowed;
            own += its, borrowed += row >= 0 && !its, shared += row < 0;
            if (its && n.why)
                stale += at;
            if (!its && !n.why)
                (row < 0 ? noRow : noReason) += at + " (" + n.clip + ")";
            if (row < 0 && (!n.instead || soundtable::Find(n.instead) < 0))
                silent += at + " (" + n.clip + ")";
        }
        for (const std::string& name : Split(g.more))
            if (soundtable::Find(name.c_str()) < 0)
                noRow += " " + name;
    }
    Check(noRow.empty(), "N1 every sound the code asks for by a gun's name has a row in the table, or a reason here, but:%s", Or(noRow).c_str());
    Check(noReason.empty(), "N1 every square without a sound of the gun's own says why, but:%s", Or(noReason).c_str());
    Check(stale.empty(), "N1 no reason stands where the gun has its own, but:%s", Or(stale).c_str());
    Check(silent.empty(), "N1 no square is silent: its own, a borrowed one or the shared one is played, but:%s", Or(silent).c_str());
    Check(quiet.empty(), "N1 no part is worked in silence, for want of any such sound in the game, but:%s", Or(quiet).c_str());
    for (int i = 0; i < soundtable::Count(); ++i)
        if (!Known(soundtable::At(i).name))
            strange += " " + soundtable::At(i).name;
    Check(strange.empty(), "N1 every row of the table is asked for by someone (tools/soundneeds.h: its gun's line), but:%s", Or(strange).c_str());
    std::string missing;
    for (const char* p : kShared) {
        bool there = false;
        for (int i = 0; i < soundtable::Count() && !there; ++i)
            there = Fits(p, soundtable::At(i).name);
        if (!there)
            missing += std::string(" ") + p;
    }
    Check(missing.empty(), "N1 every shared sound has its row, but:%s", Or(missing).c_str());
    printf("     %d squares: %d the gun's own, %d borrowed from another gun, %d the shared one, %d no such part\n", own + borrowed + shared + absent, own, borrowed, shared, absent);

    // The sources: every name written out in a call that plays or looks for a clip.
    const fs::path root = Root(argc, argv);
    const std::regex call(R"re((sounds::(?:Play|PlayAt|PlayHandle|Preload|Have|Ready)|PlayTube|PlayGunsOwnOnly|PlayGunsOwn)\s*\(([^;]*))re"), word(R"re("([a-z][a-z0-9_]*)")re");
    std::set<std::string> kinds;  // of a gun's own: "mag_out_<gun>"
    for (const Gun& g : kGuns)
        for (const std::string& name : Asked(g))
            if (const std::string end = std::string("_") + g.shape; name.size() > end.size() && !name.compare(name.size() - end.size(), end.size(), end))
                kinds.insert(name.substr(0, name.size() - end.size()));
    int files = 0, names = 0;
    std::string unknown;
    std::error_code e;
    for (const auto& f : fs::directory_iterator(root / "src", e)) {
        if (f.path().extension() != ".cpp")
            continue;
        ++files;
        std::ifstream in(f.path(), std::ios::binary);
        for (std::string line; std::getline(in, line);) {
            if (const size_t comment = line.find("//"); comment != std::string::npos)
                line.resize(comment);
            for (std::sregex_iterator m(line.begin(), line.end(), call), end; m != end; ++m) {
                const bool ofGun = (*m)[1].str().rfind("sounds::", 0) != 0;
                const std::string rest = (*m)[2].str();
                for (std::sregex_iterator w(rest.begin(), rest.end(), word); w != std::sregex_iterator(); ++w) {
                    const std::string name = (*w)[1].str();
                    ++names;
                    if (soundtable::Find(name.c_str()) < 0 && !(ofGun && kinds.count(name)))
                        unknown += " " + f.path().filename().string() + ": " + name;
                }
            }
        }
    }
    Check(files > 30 && names > 40 && unknown.empty(), "N1 the sources (%d files, %d names written out): each one's a clip of the table's, or a part some gun has, but:%s", files, names, Or(unknown).c_str());
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
