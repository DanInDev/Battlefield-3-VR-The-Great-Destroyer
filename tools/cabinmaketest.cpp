// The tank's cabin's file (src/cabinmake.cpp, src/cabinaddr.h; docs/research/tank-cabin.md, "The file"), made from this PC's own copy of the game:
//   T   the table the maker goes by: keys, sizes by the textures' own mips, triangles that are there, materials
//   M   made: the very bytes tools/cabindata.py makes (the table has their SHA-1), in how long and with how much memory; kept, and read again without the game
//   K   a kept file damaged, cut short, empty, another version's: made again; a folder that can't be written: made all the same
//   S   stopped anywhere: nothing comes out, nothing half made is left lying
//   G   made-up copies of the game: a piece missing, damaged, cut off, no catalogue: refused with the reason, nothing kept; the patch's piece damaged and the
//       game's own whole: made
//   P   what's in it, held against src/cabinplaces.h and against what it has to be: the lettering reads right, the monitors, handles, plate, sticks and toy where
//       they are said to be, nobody in the seat looks into nothing, the arms' bones and sleeves
// Usage: cabinmaketest [--game <Battlefield 3's folder>]. Without the game: T alone, and P on the file named by CABIN_FILE if there is one; the rest is skipped.
#include <windows.h>

#include <psapi.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "../src/cabinaddr.h"
#include "../src/cabinfile.h"
#include "../src/cabinmake.h"
#include "../src/cabinplaces.h"
#include "../src/cabinspace.h"
#include "../src/gamefiles.h"

namespace {

namespace fs = std::filesystem;
namespace addr = cabinaddr;
namespace place = cabinplaces;
using Bytes = std::vector<uint8_t>;
using cabin::V3;

int g_checks = 0, g_failed = 0;
bool Check(bool good, const char* name, const char* format = "", ...) {
    char text[600];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks;
    g_failed += !good;
    printf("%s %s%s%s\n", good ? "ok  " : "FAIL", name, *text ? ": " : "", text);
    fflush(stdout);
    return good;
}
void Skip(const char* what) { printf("SKIP %s\n", what); }

std::string g_said;  // the maker's log of the last call
void Log(const char* line) { g_said += g_said.empty() ? line : std::string(" | ") + line; }
int g_asked = 0, g_stopAt = 0;  // the question from which on it's answered with a stop; 0: never
bool Stop() { return ++g_asked >= g_stopAt && g_stopAt; }
Bytes Get(const fs::path& game, const fs::path& keep, int stopAt = 0) {
    g_said.clear(), g_asked = 0, g_stopAt = stopAt;
    cabinmake::Setup setup;
    setup.game = game.wstring(), setup.keep = keep.wstring(), setup.log = Log, setup.stop = Stop;
    return cabinmake::Get(setup);
}
bool Said(const char* words) { return g_said.find(words) != std::string::npos; }
// A check of what the last call gave, with what it said beside it (asked for in here: as an argument it could be taken before the call is made).
bool Told(bool good, const char* name) { return Check(good, name, "%s", g_said.c_str()); }

Bytes ReadAll(const fs::path& path) {
    gamefiles::File f;
    Bytes b;
    if (f.Open(path.wstring()) == 0) {
        b.resize(static_cast<size_t>(f.Size()));
        b.resize(f.Read(0, b.data(), b.size(), {}));
    }
    return b;
}
void WriteAll(const fs::path& path, const void* data, size_t size) {
    std::error_code e;
    fs::create_directories(path.parent_path(), e);
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"wb") == 0 && f) {
        fwrite(data, 1, size, f);
        fclose(f);
    }
}
std::string Hex(const gamefiles::Key& k) {
    std::string s;
    char two[3];
    for (uint8_t b : k.b)
        snprintf(two, sizeof(two), "%02x", b), s += two;
    return s;
}
constexpr size_t kHead = sizeof(cabinfile::Head);
std::string Sum(const Bytes& b) { return b.size() <= kHead ? "" : Hex(gamefiles::Sha1(b.data() + kHead, b.size() - kHead)); }
bool Right(const Bytes& b) { return b.size() == addr::kBytes && Sum(b) == addr::kMade; }
bool Good(const Bytes& b) { return cabinfile::Good(b.data(), static_cast<uint32_t>(b.size())); }

// ---------------------------------------------------------------------------------------------------------------- T
void Table() {
    int bad = 0;
    gamefiles::Key key;
    std::set<std::string> keys;
    for (const addr::Piece& p : addr::kPieces)
        bad += !gamefiles::KeyFrom(p.key, key) || !keys.insert(p.key).second || !p.stored || p.stored > p.bytes;
    size_t all = 0;
    for (const addr::Texture& t : addr::kTextures) {
        const uint32_t block = t.format == 71 ? 8 : t.format == 77 || t.format == 83 ? 16 : 0;
        uint32_t bytes = 0, mips = 0;
        for (uint32_t w = t.width, h = t.height;; w = std::max(w / 2, 1u), h = std::max(h / 2, 1u)) {
            bytes += ((w + 3) / 4) * ((h + 3) / 4) * block, ++mips;
            if (w == 1 && h == 1)
                break;
        }
        bad += !block || !gamefiles::KeyFrom(t.piece.key, key) || !keys.insert(t.piece.key).second || bytes != t.piece.bytes || mips != t.mips;
        all += t.piece.bytes;
    }
    Check(!bad && all < addr::kBytes && addr::kBytes < 60000000, "T1 every key and every size, all the mips down to one pixel",
          "%d wrong, %zu textures of %.1f MB, the file %.1f MB", bad, std::size(addr::kTextures), all / 1e6, addr::kBytes / 1e6);
    const auto inOrder = [](const addr::Run* r, size_t n, uint32_t most) {
        uint32_t at = 0;
        for (size_t i = 0; i < n; ++i) {
            if (r[i].first < at || !r[i].count || uint32_t(r[i].first) + r[i].count > most)
                return false;
            at = r[i].first + r[i].count;
        }
        return true;
    };
    const uint32_t steel = addr::kTank[addr::kSteel].triangles;
    bool runs = inOrder(addr::kStick, std::size(addr::kStick), steel) && inOrder(addr::kCarrier, std::size(addr::kCarrier), steel) &&
                inOrder(addr::kSleeves, std::size(addr::kSleeves), addr::kArms[2].triangles);
    for (const addr::Roof& r : addr::kRoof)
        runs = runs && r.run + r.runs <= static_cast<int>(std::size(addr::kRoofRuns)) &&
               inOrder(addr::kRoofRuns + r.run, static_cast<size_t>(r.runs), addr::kOutside[r.section].triangles);
    Check(runs, "T2 the triangles by their numbers: in order, none twice, all there");
    bad = 0;
    std::set<std::string> names;
    for (const addr::Material& m : addr::kMaterials) {
        for (int t : {m.colour, m.normal, m.gloss, m.light})
            bad += t < -1 || t >= static_cast<int>(std::size(addr::kTextures));
        bad += !names.insert(m.name).second || std::strlen(m.name) > 31 || std::strlen(m.channels) > 15;
        if (const std::string n = m.name; n.back() == '+')
            bad += !names.count(n.substr(0, n.size() - 1));
    }
    const auto known = [&](const addr::Section& s) { bad += !names.count(s.material); };
    std::for_each(std::begin(addr::kTank), std::end(addr::kTank), known), std::for_each(std::begin(addr::kOutside), std::end(addr::kOutside), known);
    std::for_each(std::begin(addr::kToy), std::end(addr::kToy), known), std::for_each(std::begin(addr::kArms), std::end(addr::kArms), known);
    Check(!bad, "T3 the materials: names, textures, an X+ only behind its X, one for every section", "%d wrong, %zu materials", bad, std::size(addr::kMaterials));
}

// ---------------------------------------------------------------------------------------------------------------- the game's folder
std::wstring Registry(HKEY root, const wchar_t* key, const wchar_t* name) {
    wchar_t value[1024] = {};
    DWORD size = sizeof(value) - sizeof(wchar_t);
    return RegGetValueW(root, key, name, RRF_RT_REG_SZ | RRF_SUBKEY_WOW6432KEY, nullptr, value, &size) == ERROR_SUCCESS ? value : L"";
}
bool IsGame(const fs::path& p) {
    std::error_code e;
    return !p.empty() && fs::exists(p / L"Data" / L"cas.cat", e);
}

// ---------------------------------------------------------------------------------------------------------------- made-up copies of the game
struct Entry {
    std::string key;
    uint32_t offset = 0, size = 0, cas = 1;
};
struct MadeUp {
    fs::path root;
    std::vector<Entry> entries;  // every piece, in cas_01.cas

    // The pieces' own bytes out of the real game, one after another in one archive.
    bool Take(const fs::path& game) {
        std::vector<gamefiles::Key> keys;
        const auto want = [&](const addr::Piece& p) {
            gamefiles::Key k;
            gamefiles::KeyFrom(p.key, k);
            keys.push_back(k);
        };
        for (const addr::Piece& p : addr::kPieces)
            want(p);
        for (const addr::Texture& t : addr::kTextures)
            want(t.piece);
        std::sort(keys.begin(), keys.end());
        std::vector<std::vector<gamefiles::Place>> places(keys.size());
        const fs::path roots[2] = {game / L"Update" / L"Patch" / L"Data", game / L"Data"};
        for (int r = 0; r < 2; ++r) {
            gamefiles::File cat;
            if (cat.Open((roots[r] / L"cas.cat").wstring()) == 0)
                gamefiles::ScanCatalogue(cat, keys, places, r, {});
        }
        Bytes archive;
        for (size_t i = 0; i < keys.size(); ++i) {
            if (places[i].empty())
                return false;
            const gamefiles::Place& p = places[i][0];
            gamefiles::File cas;
            const size_t at = archive.size();
            archive.resize(at + p.size);
            if (cas.Open((roots[p.root] / gamefiles::CasName(p.cas)).wstring()) != 0 || cas.Read(p.offset, archive.data() + at, p.size, {}) != p.size)
                return false;
            entries.push_back({Hex(keys[i]), static_cast<uint32_t>(at), p.size, 1});
        }
        WriteAll(root / L"Data" / L"cas_01.cas", archive.data(), archive.size());
        return true;
    }
    static void Catalogue(const fs::path& data, const std::vector<Entry>& entries) {
        Bytes b(16);
        std::memcpy(b.data(), "NyanNyanNyanNyan", 16);
        for (const Entry& e : entries) {
            gamefiles::Key k;
            gamefiles::KeyFrom(e.key.c_str(), k);
            b.insert(b.end(), k.b, k.b + 20);
            for (uint32_t v : {e.offset, e.size, e.cas})
                for (int i = 0; i < 4; ++i)
                    b.push_back(static_cast<uint8_t>(v >> (8 * i)));
        }
        WriteAll(data / L"cas.cat", b.data(), b.size());
    }
};
Entry& Of(std::vector<Entry>& entries, const char* key) {
    return *std::find_if(entries.begin(), entries.end(), [key](const Entry& e) { return e.key == key; });
}

int Lying(const fs::path& folder) {  // files in it
    int n = 0;
    std::error_code e;
    for (auto it = fs::recursive_directory_iterator(folder, e); !e && it != fs::recursive_directory_iterator(); it.increment(e))
        n += it->is_regular_file(e);
    return n;
}
void Remove(const fs::path& what) {
    std::error_code e;
    fs::remove_all(what, e);
}
PROCESS_MEMORY_COUNTERS_EX Memory() {
    PROCESS_MEMORY_COUNTERS_EX m{};
    m.cb = sizeof(m);
    K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof(m));
    return m;
}

Bytes Real(const fs::path& game, const fs::path& work) {
    const fs::path keep = work / L"keep", file = keep / L"cabin" / L"cabin.bin", none = work / L"no game here";
    std::error_code e;
    fs::create_directories(work, e);
    const size_t before = Memory().PrivateUsage;
    ULONGLONG t = GetTickCount64();
    const Bytes made = Get(game, keep);
    const double seconds = (GetTickCount64() - t) / 1000.0, peak = (Memory().PeakPagefileUsage - before) / 1e6;
    if (made.empty() && g_said.find("this copy of the game doesn't have") != std::string::npos) {
        Skip(("M K S G: " + std::string(g_said)).c_str());  // (another edition's files: nothing to make it from, and the mod says so)
        return made;
    }
    if (!Check(Right(made), "M1 made here: the very bytes tools/cabindata.py makes", "%zu bytes, SHA-1 %s, wanted %u, %s; %s", made.size(), Sum(made).c_str(),
               addr::kBytes, addr::kMade, g_said.c_str()))
        return made;
    const int asked = g_asked;
    Check(Good(made), "M2 good by cabinfile.h's own look");
    Check(peak < 120.0, "M3 memory", "%.0f MB more at the most, %.2f s, asked %d times whether to stop", peak, seconds, asked);
    t = GetTickCount64();
    const bool same = Get(none, keep) == made;
    Check(same && Said("read from") && Lying(keep) == 1, "M4 kept, and read again without the game", "%.2f s; %s", (GetTickCount64() - t) / 1000.0, g_said.c_str());

    // ---- K
    Bytes other = made;
    other[other.size() / 2] ^= 1;
    WriteAll(file, other.data(), other.size());
    Told(Get(none, keep).empty(), "K1 one bit of the kept file wrong, no game: refused");
    Told(Right(Get(game, keep)) && Said("made from") && ReadAll(file) == made, "K2 ... with the game: made again, and whole on the disk");
    WriteAll(file, made.data(), made.size() / 3);
    const bool cut = Get(none, keep).empty();
    WriteAll(file, made.data(), 0);
    Told(cut && Get(none, keep).empty(), "K3 cut short, or empty: refused");
    // Another version's: whole by itself, its SHA-1 its own.
    other = made;
    other[other.size() - 40] ^= 1;
    const gamefiles::Key own = gamefiles::Sha1(other.data() + kHead, other.size() - kHead);
    std::memcpy(other.data() + offsetof(cabinfile::Head, made), own.b, 20);
    WriteAll(file, other.data(), other.size());
    Told(Good(other) && Right(Get(game, keep)) && ReadAll(file) == made, "K4 another version's, good by itself: made again");
    other = {};
    WriteAll(work / L"blocked" / L"cabin", "x", 1);  // (a file where the folder should be)
    Told(Right(Get(game, work / L"blocked")) && Said("not kept"), "K5 a folder that can't be written: made all the same");

    // ---- S
    int whole = 0, half = 0, lying = 0, tried = 0;
    for (const int n : {1, 2, 3, 5, 9, 20, 60, asked / 2, asked - 40, asked - 20, asked}) {
        const fs::path at = work / (L"stop" + std::to_wstring(++tried));
        const Bytes b = Get(game, at, n);
        whole += Right(b), half += !b.empty() && !Right(b), lying += Lying(at);
    }
    // (Stopped as it is being written: it is made by then and handed over; the half file on the disk is gone.)
    Check(!half && !lying && whole <= 2, "S1 stopped at eleven moments: nothing half made, nothing left lying", "%d made already, %d half made, %d files left",
          whole, half, lying);

    // ---- G
    MadeUp up{work / L"game"};
    if (!Check(up.Take(game), "G0 a made-up copy of the game with nothing but the pieces"))
        return made;
    const fs::path data = up.root / L"Data", patch = up.root / L"Update" / L"Patch" / L"Data", kept = work / L"keep2";
    MadeUp::Catalogue(data, up.entries);
    Told(Right(Get(up.root, kept)), "G1 made from it");
    Remove(kept);
    const char* const lamp = addr::kTextures[2].piece.key;
    std::vector<Entry> list = up.entries;
    list.erase(list.begin() + (&Of(list, lamp) - list.data()));
    MadeUp::Catalogue(data, list);
    Told(Get(up.root, kept).empty() && Said("m1a2_interior_screen") && !Lying(kept), "G2 one texture missing");
    // Its bytes with one bit wrong, in an archive of the patch's; the game's own whole.
    const Entry good = Of(up.entries, lamp);
    const Bytes archive = ReadAll(data / L"cas_01.cas");
    Bytes one(archive.begin() + good.offset, archive.begin() + good.offset + good.size);
    one[one.size() / 2] ^= 4;
    WriteAll(patch / L"cas_02.cas", one.data(), one.size());
    MadeUp::Catalogue(patch, {{lamp, 0, good.size, 2}});
    Told(Get(up.root, kept).empty() && Said("damaged") && !Lying(kept), "G3 its only copy damaged by a bit");
    MadeUp::Catalogue(data, up.entries);
    Told(Right(Get(up.root, kept)), "G4 the patch's copy damaged, the game's own whole: made");
    Remove(kept), Remove(up.root / L"Update");
    list = up.entries;
    Of(list, lamp).offset = static_cast<uint32_t>(archive.size()) - 100;
    MadeUp::Catalogue(data, list);
    const bool ends = Get(up.root, kept).empty() && Said("ends before");
    Of(list, lamp).cas = 7;
    MadeUp::Catalogue(data, list);
    Told(ends && Get(up.root, kept).empty() && Said("can't be opened"), "G5 cut off at the archive's end; an archive that isn't there");
    WriteAll(data / L"cas.cat", "not a catalogue at all", 22);
    const bool garbage = Get(up.root, kept).empty();
    Remove(data / L"cas.cat");
    Told(garbage && Get(up.root, kept).empty() && Said("aren't in its folder") && !Lying(kept), "G6 a catalogue that is none; none at all");
    return made;
}

// ---------------------------------------------------------------------------------------------------------------- P
V3 Of(const float* f) { return {f[0], f[1], f[2]}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float Long(V3 a) { return std::sqrt(Dot(a, a)); }
V3 Turn(const cabin::Q4& q, V3 v) {
    const V3 u{q.x, q.y, q.z}, t = Cross(u, v), s{t.x + q.w * v.x, t.y + q.w * v.y, t.z + q.w * v.z}, r = Cross(u, s);
    return {v.x + 2 * r.x, v.y + 2 * r.y, v.z + 2 * r.z};
}
struct Box {
    float least[3] = {1e9f, 1e9f, 1e9f}, most[3] = {-1e9f, -1e9f, -1e9f};
    int count = 0;
    void Add(const float* p) {
        for (int k = 0; k < 3; ++k)
            least[k] = std::min(least[k], p[k]), most[k] = std::max(most[k], p[k]);
        ++count;
    }
    float Off(V3 a, V3 b) const {  // the farthest of its six sides from those of a box
        const float x[3] = {a.x, a.y, a.z}, y[3] = {b.x, b.y, b.z};
        float off = 0.0f;
        for (int k = 0; k < 3; ++k)
            off = std::max({off, std::fabs(least[k] - x[k]), std::fabs(most[k] - y[k])});
        return count ? off : 1e9f;
    }
};

void Places(const Bytes& bytes) {
    using Vertex = cabinfile::Vertex;
    const cabinfile::View f{reinterpret_cast<const char*>(bytes.data())};
    for (const char* name : {"tank", "stickL", "stickR", "toy", "arms"})
        if (!f.mesh(name)) {
            Check(false, "P0 every mesh there", "no %s", name);
            return;
        }
    const cabinfile::Mesh &tank = *f.mesh("tank"), &toy = *f.mesh("toy"), &arms = *f.mesh("arms");
    const auto material = [&](const cabinfile::Section& s) { return std::string(f.materials()[s.material].name); };
    const auto each = [&](const cabinfile::Mesh& m, const std::vector<std::string>& of, auto&& what) {  // every triangle of these materials ({}: of all)
        for (uint32_t s = 0; s < m.sectionCount; ++s) {
            const cabinfile::Section& now = f.sections(m)[s];
            if (!of.empty() && std::find(of.begin(), of.end(), material(now)) == of.end())
                continue;
            for (uint32_t i = 0; i < now.indexCount; i += 3) {
                const uint32_t* x = f.indices(m) + now.firstIndex + i;
                what(f.vertices(m)[x[0]], f.vertices(m)[x[1]], f.vertices(m)[x[2]]);
            }
        }
    };
    // Seen from its front (its corners go round against the clock) with u to the right and v down: mirrored lettering would go the other way round. (The four
    // glasses' own places in their textures do, in the game's file: the cabin draws on them by where they are.)
    int right = 0, mirrored = 0;
    const auto reads = [&](const Vertex& a, const Vertex& b, const Vertex& c) {
        const float way = (b.uv[0] - a.uv[0]) * (c.uv[1] - a.uv[1]) - (b.uv[1] - a.uv[1]) * (c.uv[0] - a.uv[0]);
        if (Long(Cross(Of(b.at) - Of(a.at), Of(c.at) - Of(a.at))) > 1e-6f && std::fabs(way) > 1e-6f)
            ++(way < 0.0f ? right : mirrored);
    };
    each(tank, {"SreenButtons_Main"}, reads), each(toy, {"ToyDino_Base_Mat"}, reads);
    Check(right > 380 && !mirrored, "P1 the lettering reads right: the keys' names, what is written on the toy's foot", "%d faces right, %d mirrored", right,
          mirrored);
    int faces = 0, wrong = 0, corners = 0;
    for (const cabinfile::Mesh* m : {&tank, f.mesh("stickL"), f.mesh("stickR"), &toy, &arms}) {
        each(*m, {}, [&](const Vertex& a, const Vertex& b, const Vertex& c) {
            const V3 n = Cross(Of(b.at) - Of(a.at), Of(c.at) - Of(a.at));
            if (Long(n) < 1e-7f)
                return;
            ++faces;
            wrong += Dot(n, Of(a.normal)) + Dot(n, Of(b.normal)) + Dot(n, Of(c.normal)) < 0.0f;
        });
        for (uint32_t i = 0; i < m->vertexCount; ++i) {
            const Vertex& v = f.vertices(*m)[i];
            corners += std::fabs(Long(Of(v.normal)) - 1.0f) > 1e-3f || std::fabs(Long(Of(v.tangent)) - 1.0f) > 1e-3f || std::fabs(v.tangent[3]) != 1.0f ||
                       v.weight[0] + v.weight[1] + v.weight[2] + v.weight[3] != 255 || v.open != 1.0f;
        }
    }
    // (The game's own file has some that don't: the bunker's door frame behind its door, ledges at the loader's side.)
    Check(!corners && wrong * 50 < faces, "P2 normals and tangents are units, weights whole, faces turned as their normals say",
          "%d corners wrong; %d of %d faces against their normals", corners, wrong, faces);

    // ---- the monitors, the plate, the handles
    const auto glass = [&](const char* name, const place::Glass& g, const char* what) {
        Box b;
        each(tank, {name}, [&](const Vertex& x, const Vertex& y, const Vertex& z) { b.Add(x.at), b.Add(y.at), b.Add(z.at); });
        const float off = b.Off({g.middle.x - g.right, g.middle.y - g.up, g.middle.z}, {g.middle.x + g.right, g.middle.y + g.up, g.middle.z});
        Check(off < 0.0015f, what, "%.2f mm off at the most; x %.4f..%.4f, y %.4f..%.4f, z %.4f..%.4f", off * 1000, b.least[0], b.most[0], b.least[1], b.most[1],
              b.least[2], b.most[2]);
    };
    glass("TopScreen1_Main", place::kUpper, "P3 the upper monitor's glass is where kUpper says");
    glass("BottomScreen1_Main", place::kLower, "P4 the lower one's is where kLower says");
    Box plate, bar[2];
    each(tank, {"Plate"}, [&](const Vertex& a, const Vertex& b, const Vertex& c) {
        const bool front = a.at[2] > 0.1235f && b.at[2] > 0.1235f && c.at[2] > 0.1235f;  // (the posts behind the bars are left out)
        for (const Vertex* v : {&a, &b, &c})
            if (v->at[0] < 0.6f)
                plate.Add(v->at);
            else if (front)
                bar[v->at[0] > place::kUpper.middle.x].Add(v->at);
    });
    float off = plate.Off(place::kPlateLeast, place::kPlateMost);
    for (int s = 0; s < 2; ++s) {
        const place::Handle& h = place::kHandle[s];
        off = std::max(off, bar[s].Off({h.middle.x - h.half, h.middle.y - h.up, h.middle.z - h.half}, {h.middle.x + h.half, h.middle.y + h.up, h.middle.z + h.half}));
    }
    Check(off < 0.0002f, "P5 the toy's plate and both handles are where kPlate and kHandle say", "%.3f mm off at the most", off * 1000);

    // ---- the sticks
    float feet = 0.0f, thin = 1.0f;
    int bones[2] = {}, odd = 0;
    for (int s = 0; s < 2; ++s) {
        const cabinfile::Mesh& m = *f.mesh(s ? "stickR" : "stickL");
        Box ring;  // the boot's, about which it leans
        for (uint32_t i = 0; i < m.vertexCount; ++i) {
            const Vertex& v = f.vertices(m)[i];
            if (std::fabs(v.at[1] - place::kStickFoot[s].y) < 0.0005f)
                ring.Add(v.at);
            odd += v.bone[0] > 1 || (v.bone[0] == 1) != (v.at[1] < 1.605f);
            ++bones[v.bone[0] & 1];
        }
        feet = std::max({feet, std::fabs((ring.least[0] + ring.most[0]) / 2 - place::kStickFoot[s].x),
                         std::fabs((ring.least[2] + ring.most[2]) / 2 - place::kStickFoot[s].z)});
        cabinspace::Space space;
        cabinspace::Hit hit;
        space.Make(f, s ? "stickR" : "stickL");
        for (const V3 way : {V3{1, 0, 0}, V3{-1, 0, 0}, V3{0, 0, 1}, V3{0, 0, -1}})
            thin = std::min(thin, space.Ray(place::kStickGrip[s], way, 0.05f, hit) ? hit.away : 0.0f);
    }
    Check(feet < 0.0015f && thin > 0.008f && !odd && bones[0] && bones[1], "P6 the sticks: feet and grips where kStickFoot and kStickGrip say, two bones each",
          "the feet %.2f mm off, %.1f mm of grip round its middle, %d corners lean, %d stand, %d wrong", feet * 1000, thin * 1000, bones[0], bones[1], odd);
    const cabinfile::Mesh &l = *f.mesh("stickL"), &r = *f.mesh("stickR");
    int lost = 0;
    for (uint32_t i = 0; i < l.vertexCount; ++i) {
        const float* p = f.vertices(l)[i].at;
        const V3 twin{2 * place::kUpper.middle.x - p[0], p[1], p[2]};
        bool there = false;
        for (uint32_t k = 0; k < r.vertexCount && !there; ++k)
            there = Long(Of(f.vertices(r)[k].at) - twin) < 1e-5f;
        lost += !there;
    }
    Check(!lost && l.vertexCount == r.vertexCount, "P7 the left stick is the right one's mirror image about the monitors' middle",
          "%d of %u corners without their twin", lost, l.vertexCount);

    // ---- nobody looks into nothing
    cabinspace::Space space;
    space.Make(f);
    int nothing = 0, dark = 0, seatDark = 0, rays = 0, seatRays = 0, eyes = 0;
    float farthest = 0.0f;
    for (int x = -2; x <= 1; ++x)  // (25 cm round the seat's eye; to the right the turret's wall is nearer than that)
        for (int y = -2; y <= 2; ++y)
            for (int z = -2; z <= 2; ++z) {
                if (x * x + y * y + z * z > 4)
                    continue;
                ++eyes;
                const bool seat = !x && !y && !z;
                const V3 eye{place::kSeatEye.x + x * 0.125f, place::kSeatEye.y + y * 0.125f, place::kSeatEye.z + z * 0.125f};
                constexpr int kWays = 4000;
                for (int i = 0; i < kWays; ++i) {  // evenly round a ball
                    const double h = 1.0 - (i + 0.5) * 2.0 / kWays, a = i * 2.399963229728653, w = std::sqrt(1.0 - h * h);
                    cabinspace::Hit hit;
                    ++rays, seatRays += seat;
                    if (!space.Ray(eye, {static_cast<float>(w * std::cos(a)), static_cast<float>(h), static_cast<float>(w * std::sin(a))}, 20.0f, hit)) {
                        ++nothing;
                        continue;
                    }
                    farthest = std::max(farthest, hit.away);
                    if (hit.section >= 0 && material(f.sections(tank)[hit.section]) == "Shell")
                        ++dark, seatDark += seat;
                }
            }
    Check(!nothing && dark * 200 < rays && seatDark * 200 < seatRays, "P8 nobody in the seat looks into nothing",
          "%d eyes, %d ways: %d into nothing, %.2f %% through a slot at the dark round it all (%.2f %% from the seat's own eye), nothing farther than %.1f m",
          eyes, rays, nothing, 100.0 * dark / rays, 100.0 * seatDark / seatRays, farthest);

    // ---- the toy
    Box foot, all;
    float nose = 1e9f, noseHigh = 0.0f, over = -1.0f;
    for (uint32_t i = 0; i < toy.vertexCount; ++i) {
        const float* p = f.vertices(toy)[i].at;
        all.Add(p);
        if (p[2] < nose)
            nose = p[2], noseHigh = p[1];
        if (p[1] < 0.004f) {
            foot.Add(p);
            const V3 t = Turn(place::kToyHome.q, Of(p)), w{t.x + place::kToyHome.p.x, t.y + place::kToyHome.p.y, t.z + place::kToyHome.p.z};
            over = std::max({over, place::kPlateLeast.x - w.x, w.x - place::kPlateMost.x, place::kPlateLeast.z - w.z, w.z - place::kPlateMost.z});
        }
    }
    const V3 ahead = Turn(place::kToyHome.q, {0, 0, -1}), toHim = place::kSeatEye - place::kToyHome.p;
    const float off2 = std::acos(Dot(ahead, toHim) / Long(toHim)) * 57.29578f;
    Check(std::fabs(foot.least[0] + foot.most[0]) < 0.0002f && std::fabs(foot.least[2] + foot.most[2]) < 0.0002f && std::fabs(all.least[1]) < 0.0001f &&
              all.most[1] > 0.10f && all.most[1] < 0.12f && noseHigh > all.most[1] / 2,
          "P9 the toy stands on its foot's middle, its nose to -z", "%.1f mm tall, its nose %.1f mm ahead at %.1f mm", all.most[1] * 1000, -nose * 1000, noseHigh * 1000);
    Check(over < 0.0f && std::fabs(place::kToyHome.p.y - place::kPlateMost.y) < 0.0001f && off2 < 45.0f,
          "P10 kToyHome: all its foot on the plate, looking at the player", "%.1f mm to the plate's edge, %.0f degrees past his eyes", -over * 1000, off2);

    // ---- the arms
    const cabinfile::Bone* b = f.bones();
    const int count = static_cast<int>(f.head().bones);
    float inverse = 0.0f;
    std::map<std::string, int> named;
    for (int i = 0; i < count; ++i) {
        named[b[i].name] = i;
        for (int row = 0; row < 3; ++row)
            for (int c = 0; c < 4; ++c) {
                float s = c == 3 ? b[i].rest[row * 4 + 3] : 0.0f;
                for (int k = 0; k < 3; ++k)
                    s += b[i].rest[row * 4 + k] * b[i].inverse[k * 4 + c];
                inverse = std::max(inverse, std::fabs(s - (row == c ? 1.0f : 0.0f)));
            }
    }
    int missing = 0;
    for (const char* side : {"Left", "Right"})
        for (const char* n : {"Shoulder", "Arm", "ForeArm", "Hand", "HandThumb1", "HandThumb3", "HandIndex1", "HandIndex3", "HandMiddle1", "HandRing1", "HandPinky3"})
            missing += !named.count(std::string(side) + n);
    // Every corner near the bones it hangs on (a wrong list of bones would tear it off), and on its own side's alone: an arm may be left out by itself.
    float away = 0.0f;
    int strangers = 0;
    for (uint32_t i = 0; i < arms.vertexCount; ++i) {
        const Vertex& v = f.vertices(arms)[i];
        for (int k = 0; k < 4; ++k) {
            if (!v.weight[k])
                continue;
            const cabinfile::Bone& on = b[v.bone[k]];
            strangers += std::strncmp(on.name, v.at[0] < 0.0f ? "Left" : "Right", v.at[0] < 0.0f ? 4 : 5) != 0;
            if (v.weight[k] > 100)
                away = std::max(away, Long(Of(v.at) - V3{on.rest[3], on.rest[7], on.rest[11]}));
        }
    }
    const auto side = [&](const char* n) { return named.count(n) ? b[named[n]].rest[3] : 0.0f; };
    Check(count == 60 && !missing && inverse < 1e-4f && away < 0.36f && !strangers && side("LeftHand") < -0.3f && side("RightHand") > 0.3f,
          "P11 the arms' bones: named, each with its inverse, its corners about it and of its own side",
          "%d bones, %d missing, inverse %.6f off, the farthest corner %.0f mm from its bone, %d on a stranger's", count, missing, inverse, away * 1000, strangers);
    // The sleeves: open only at the cuffs, closed at the shoulders.
    using Spot = std::tuple<int, int, int>;
    const auto spot = [](const float* p) {
        return Spot{static_cast<int>(std::lround(p[0] * 20000)), static_cast<int>(std::lround(p[1] * 20000)), static_cast<int>(std::lround(p[2] * 20000))};
    };
    std::set<std::pair<Spot, Spot>> edges;
    float inner = 1e9f;
    each(arms, {"Sleeves"}, [&](const Vertex& x, const Vertex& y, const Vertex& z) {
        edges.insert({spot(x.at), spot(y.at)}), edges.insert({spot(y.at), spot(z.at)}), edges.insert({spot(z.at), spot(x.at)});
        inner = std::min({inner, std::fabs(x.at[0]), std::fabs(y.at[0]), std::fabs(z.at[0])});
    });
    int open = 0, shoulder = 0;
    for (const auto& e : edges)
        if (!edges.count({e.second, e.first}))
            ++open, shoulder += std::abs(std::get<0>(e.first)) < 0.34f * 20000;
    Check(open == 20 && !shoulder && inner > 0.15f, "P12 the sleeves end at the shoulders, closed there, open at the cuffs alone",
          "%d open edges, %d of them not at a cuff, nothing nearer to the middle than %.0f mm", open, shoulder, inner * 1000);
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    fs::path game;
    for (int i = 1; i + 1 < argc; ++i)
        if (std::wstring(argv[i]) == L"--game")
            game = argv[++i];
    if (game.empty())
        game = Registry(HKEY_LOCAL_MACHINE, L"SOFTWARE\\EA Games\\Battlefield 3", L"Install Dir");
    Table();
    Bytes made;
    if (IsGame(game)) {
        wchar_t self[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, self, MAX_PATH);
        const fs::path work = fs::path(self).parent_path() / (L"cabinmaketest_work_" + std::to_wstring(GetCurrentProcessId()));
        made = Real(game, work);
        Remove(work);
    } else {
        Skip("M K S G: Battlefield 3's own files weren't found (--game <folder>)");
        wchar_t named[MAX_PATH] = {};
        if (GetEnvironmentVariableW(L"CABIN_FILE", named, MAX_PATH))
            made = ReadAll(named);
    }
    if (Good(made))
        Places(made);
    else
        Skip("P: no file made here, none named by CABIN_FILE");
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
