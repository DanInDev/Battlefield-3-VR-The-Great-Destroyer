// The hands' skin points for the tests and the tools, and the game's own vertices they're made of: from local files tools/palmskin.cpp writes (build\survey\
// palmskin.bin and palmskin_hands.bin; build\ is never tracked), as src/palmskin.h holds only which vertices they are. Looked for beside the program, in its
// survey folder, in build\survey and ..\build\survey, from a worktree in the main checkout's (as tools/buildfolder.h), and in the folder the environment's
// BF3VR_SURVEY names. palmflat::kSkins is what the running mod has
// once it has read them. A file that isn't there, or isn't what was measured: Missing, and every check that needs a skin is skipped.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../src/palmskin.h"
#include "buildfolder.h"

namespace palmskinfile {

constexpr char kPointsMark[4] = {'P', 'S', 'K', '1'}, kHandsMark[4] = {'P', 'S', 'H', '1'};

inline std::vector<std::string> Folders() {
    std::vector<std::string> all;
    char* at = nullptr;
    if (_get_pgmptr(&at) == 0 && at) {
        const std::string whole = at, here = whole.substr(0, whole.find_last_of("\\/") + 1);
        all.push_back(here), all.push_back(here + "survey\\");
    }
    for (const char* place : buildfolder::kPlaces)
        all.push_back(std::string(place) + "\\survey\\");
    char named[1024];
    size_t size = 0;
    if (getenv_s(&size, named, sizeof(named), "BF3VR_SURVEY") == 0 && size > 1)
        all.push_back(std::string(named) + "\\");
    return all;
}
inline std::vector<uint8_t> Read(const char* name, std::string* where = nullptr) {
    std::vector<uint8_t> out;
    for (const std::string& folder : Folders()) {
        FILE* f = nullptr;
        if (fopen_s(&f, (folder + name).c_str(), "rb") || !f)
            continue;
        std::fseek(f, 0, SEEK_END);
        const long size = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        out.resize(size > 0 ? static_cast<size_t>(size) : 0);
        out.resize(std::fread(out.data(), 1, out.size(), f));
        std::fclose(f);
        if (where)
            *where = folder + name;
        if (!out.empty())
            break;
    }
    return out;
}

// So many pieces after the file's mark, each its length and its bytes. False: another file.
inline bool Pieces(const std::vector<uint8_t>& file, const char* mark, int count, std::vector<std::vector<uint8_t>>& out) {
    out.clear();
    size_t at = 4;
    if (file.size() < 4 || std::memcmp(file.data(), mark, 4) != 0)
        return false;
    for (int i = 0; i < count; ++i) {
        uint32_t size = 0;
        if (at + 4 > file.size())
            return false;
        std::memcpy(&size, &file[at], 4), at += 4;
        if (size > file.size() - at)
            return false;
        out.emplace_back(file.begin() + static_cast<ptrdiff_t>(at), file.begin() + static_cast<ptrdiff_t>(at + size)), at += size;
    }
    return at == file.size();
}
inline bool Write(const std::string& path, const char* mark, const std::vector<std::vector<uint8_t>>& pieces) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") || !f)
        return false;
    bool ok = std::fwrite(mark, 1, 4, f) == 4;
    for (const auto& p : pieces) {
        const uint32_t size = static_cast<uint32_t>(p.size());
        ok = ok && std::fwrite(&size, 4, 1, f) == 1 && std::fwrite(p.data(), 1, size, f) == size;
    }
    return std::fclose(f) == 0 && ok;
}

struct Loaded {
    palmflat::Skin skin[palmskinread::kSkins];
    std::vector<palmflat::SkinPoint> points[palmskinread::kSkins];
    std::string where, why;  // why: empty when all six are there as measured
};
// (A skin that isn't there keeps its face and its middle, with no point.)
inline const Loaded& Get() {
    static Loaded l;
    static const bool s_done = [] {
        std::vector<std::vector<uint8_t>> of;
        const std::vector<uint8_t> file = Read("palmskin.bin", &l.where);
        const bool have = Pieces(file, kPointsMark, palmskinread::kSkins, of);
        if (!have)
            l.why = file.empty() ? "no build\\survey\\palmskin.bin here (tools\\palmskin.cpp writes it from the hands' own meshes)" : l.where + " isn't what tools\\palmskin.cpp writes";
        for (int i = 0; i < palmskinread::kSkins; ++i) {
            const palmflat::SkinTable& t = palmflat::kSkinTables[i];
            palmflat::Skin& s = l.skin[i];
            std::memcpy(s.down, t.down, sizeof(s.down)), std::memcpy(s.centre, t.centre, sizeof(s.centre));
            if (!have)
                continue;
            l.points[i].resize(of[static_cast<size_t>(i)].size() / sizeof(palmflat::SkinPoint));
            if (!l.points[i].empty())
                std::memcpy(l.points[i].data(), of[static_cast<size_t>(i)].data(), l.points[i].size() * sizeof(palmflat::SkinPoint));
            if (static_cast<int>(l.points[i].size()) == t.count && palmskinread::Sum(l.points[i].data(), t.count) == t.sum)
                s.points = l.points[i].data(), s.count = t.count;
            else if (l.why.empty())
                l.why = l.where + " isn't of this src\\palmskin.h: write it anew with tools\\palmskin.cpp";
        }
        return true;
    }();
    (void)s_done;
    return l;
}
// True, with one line saying so: the checks that need a hand's skin are to be skipped.
inline bool Missing(const char* test) {
    const Loaded& l = Get();
    static bool s_said = false;
    if (!l.why.empty() && !s_said)
        s_said = true, std::printf("%s: SKIPPED every check that needs a hand's skin: %s\n", test, l.why.c_str());
    return !l.why.empty();
}
// ... and the last line of a test that did without: so a run of all of them shows what wasn't looked at.
inline void Count(const char* test, int checks, int failed) {
    if (!Get().why.empty())
        std::printf("%s: %d checks, %d failed, 1 skipped (all that needs a hand's skin)\n", test, checks, failed);
}

}  // namespace palmskinfile

namespace palmflat {
inline const Skin* const kSkins = palmskinfile::Get().skin;  // (the six as the running mod has them)
}
