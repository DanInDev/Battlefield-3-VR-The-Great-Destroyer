// The mod's sounds made inside the mod (src/soundmake.cpp with src/gamefiles.h, src/xasclip.h, src/soundtable.cpp, src/soundaddr.h; the wait for one not
// made yet: src/soundwait.h), without the game running. The game's own files are read, never written, and nothing is started or copied; everything it
// writes goes into build\soundsinsidetest_work_<pid>, deleted at the end.
//   soundsinsidetest [--game <Battlefield 3's folder>] [--sounds <a folder of gamesounds' clips>] [--keep] [--part <one of kParts>]
// The rows that time something run first, alone; then I4 and I10 in parts side by side, each this same program with --part, its own work folder and its
// own environment (half the minute it took one after another). A part that ends without its count of checks is a failed check.
// Without the game's files the rows that need them are skipped, and named.
//   I1  every clip bit for bit the tool's own (tools/gamesounds.cpp's arithmetic compiled in here), and those of the folder of its clips
//   I2  every cut's wave has its place in src/soundaddr.h, and the waves of the guns still to come
//   I3  made-up game folders: scrambled, patched, damaged, expansions, empty, short, missing, locked, foreign
//   I4  ten thousand damaged inputs from one seed: no crash, nothing over its limit
//   I5  a reading that faults: that wave alone, no lock held; three, and it stops
//   I6  which first, and the 80 ms a play waits
//   I7  what it costs
//   I8  the MP7's magazine
//   I9  weapon.txt's words
//   I10 the clips kept for the next start: checked, damaged ones made again, nowhere to write, whose folder, two starts at once, one stopped half-way
#include <windows.h>
#define wmain gamesounds_main
#include "gamesounds.cpp"
#undef wmain

#include <atomic>
#include <cstdarg>
#include <functional>
#include <memory>
#include <mutex>
#include <random>

#include "../src/soundaddr.h"
#include "../src/soundkeep.h"
#include "../src/soundmake.h"
#include "../src/soundtable.h"
#include "../src/soundwait.h"
#include "../src/xasclip.h"

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool good, const char* format, ...) {
    char text[1200];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks;
    if (!good)
        ++g_failed;
    printf("%s %s\n", good ? "ok  " : "FAIL", text);
    fflush(stdout);
}
void Skip(const char* what) {
    ++g_skipped;
    printf("SKIP %s\n", what);
}

using gamefiles::Key;
using Bytes = std::vector<uint8_t>;

std::wstring g_work, g_game, g_sounds, g_build;
std::vector<std::string> g_said;  // lines and warnings of the maker last run
std::mutex g_sayMutex;
void Line(const char* text) {
    std::lock_guard lock(g_sayMutex);
    g_said.push_back(std::string("line: ") + text);
}
void Warn(const char* text) {
    std::lock_guard lock(g_sayMutex);
    g_said.push_back(std::string("warn: ") + text);
}
void Logged(const char* text) {
    std::lock_guard lock(g_sayMutex);
    g_said.push_back(std::string("log: ") + text);
}
std::string Said(const char* holds) {
    std::lock_guard lock(g_sayMutex);
    for (const std::string& s : g_said)
        if (s.find(holds) != std::string::npos)
            return s;
    return "";
}

// This thread's own processor time (not the clock's: other programs may keep the PC busy).
double WorkedMs() {
    FILETIME made, gone, kernel, user;
    GetThreadTimes(GetCurrentThread(), &made, &gone, &kernel, &user);
    const auto ms = [](const FILETIME& t) { return static_cast<double>(static_cast<unsigned long long>(t.dwHighDateTime) << 32 | t.dwLowDateTime) / 10000.0; };
    return ms(kernel) + ms(user);
}
void Folder(const std::wstring& path) {  // (never thrown out of the test: a folder that isn't there is said by the rows that write in it)
    std::error_code e;
    fs::create_directories(path, e);
}
bool WriteAll(const std::wstring& path, const void* data, size_t size) {
    std::ofstream o(fs::path(path), std::ios::binary);
    o.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    return o.good();
}
Bytes ReadAll(const std::wstring& path) {
    std::ifstream i(fs::path(path), std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(i)), std::istreambuf_iterator<char>());
}
std::string Text(const std::wstring& path) {
    const Bytes b = ReadAll(path);
    std::string s(b.begin(), b.end());
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

// ---- made-up game folders ----
struct Entry {
    Key key;
    const Bytes* data;
};
enum class Cat { kPlain, kScrambled };
struct Line32 {
    Key key;
    uint32_t offset, size, cas;
};
Bytes Catalogue(const std::vector<Line32>& lines, Cat kind) {
    Bytes body;
    for (const char* c = "NyanNyanNyanNyan"; *c; ++c)
        body.push_back(static_cast<uint8_t>(*c));
    for (const Line32& l : lines) {
        body.insert(body.end(), l.key.b, l.key.b + 20);
        for (uint32_t v : {l.offset, l.size, l.cas})
            for (int i = 0; i < 4; ++i)
                body.push_back(static_cast<uint8_t>(v >> (8 * i)));
    }
    if (kind == Cat::kPlain)
        return body;
    Bytes out(0x22C, 0x11);
    out[0] = 0, out[1] = 0xD1, out[2] = 0xCE, out[3] = 0;
    for (size_t i = 0; i < 257; ++i)
        out[0x128 + i] = static_cast<uint8_t>(i * 37 + 5);
    for (size_t i = 0; i < body.size(); ++i)
        out.push_back(static_cast<uint8_t>(body[i] ^ out[0x128 + i % 257] ^ 0x7B));
    return out;
}
// The entries into cas_01.cas, cas_02.cas (so many bytes each) and a catalogue; touch may change a file's bytes or a line before it's written.
struct Game {
    Cat kind = Cat::kPlain;
    std::function<void(int cas, Bytes&)> file;
    std::function<void(size_t, Line32&)> line;
    std::function<bool(size_t)> has;
};
void WriteGame(const std::wstring& data, const std::vector<Entry>& entries, const Game& g = {}) {
    Folder(data);
    std::vector<Line32> lines;
    int cas = 1;
    Bytes now;
    const auto flush = [&] {
        if (g.file)
            g.file(cas, now);
        if (!now.empty() || !g.file)
            WriteAll(data + L"\\" + gamefiles::CasName(static_cast<uint32_t>(cas)), now.data(), now.size());
        now.clear();
        ++cas;
    };
    for (size_t i = 0; i < entries.size(); ++i) {
        if (g.has && !g.has(i))
            continue;
        if (now.size() > (3u << 20))
            flush();
        Line32 l{entries[i].key, static_cast<uint32_t>(now.size()), static_cast<uint32_t>(entries[i].data->size()), static_cast<uint32_t>(cas)};
        now.insert(now.end(), entries[i].data->begin(), entries[i].data->end());
        if (g.line)
            g.line(i, l);
        lines.push_back(l);
    }
    flush();
    const Bytes cat = Catalogue(lines, g.kind);
    WriteAll(data + L"\\cas.cat", cat.data(), cat.size());
}

int g_folder = 0;
std::wstring NewFolder(const wchar_t* name) {
    const std::wstring f = g_work + L"\\" + std::to_wstring(++g_folder) + L"_" + name;
    Folder(f);
    return f;
}
// A maker run on that game's folder with a mod's folder of its own, to its end.
std::unique_ptr<soundmake::Maker> RunMaker(const std::wstring& game, const std::function<void(soundmake::Setup&)>& change = {}, const char* output = "Headphones (a made-up device)",
                                      const char* held = nullptr) {
    {
        std::lock_guard lock(g_sayMutex);
        g_said.clear();
    }
    soundmake::Setup s;
    s.game = game;
    s.mod = NewFolder(L"mod");
    s.line = Line, s.warn = Warn, s.log = Logged;
    s.outputWaitMs = 200;
    s.keep = false;  // (I10 alone keeps them)
    if (change)
        change(s);
    auto m = std::make_unique<soundmake::Maker>();
    if (held)
        m->HeldGun(held);
    m->Begin(s);
    if (output)
        m->OnOutput(output);
    if (!m->Wait(120000))
        Check(false, "a maker isn't through after 2 minutes");
    return m;
}

// Work done so that a fault in it is counted and nothing more.
template <class F>
bool Safe(F&& f) {
    struct Hold {
        static bool Run(F* f) {
            __try {
                (*f)();
                return true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return false;
            }
        }
    };
    return Hold::Run(&f);
}

std::vector<Entry> g_entries;        // the table's chunks and the piece's two, as the game has them
std::vector<std::unique_ptr<Bytes>> g_bytes;

Bytes OldClip(const soundtable::Row& r, const Bytes& chunk, const soundaddr::Take& take) {
    Decoded d;
    for (int s = 0; s < take.segments; ++s)
        decodeSegment(chunk, soundaddr::kSegments[take.segment + s], d, false);
    if (!d.error.empty())
        return {};
    Cut c{r.part, r.shape, r.wave.c_str(), r.from, r.to, "", ""};
    c.pitch = r.pitch;
    const std::vector<double> cut = cutClip(toMono(d), c, r.gainDb);
    Decoded out;
    out.channels = 1, out.rate = 48000;
    for (double v : cut)
        out.pcm.push_back(static_cast<int16_t>(std::clamp(std::lround(v), -32768L, 32767L)));
    return wavBytes(out);
}
const soundaddr::Wave* WaveOf(const std::string& name) {
    for (const soundaddr::Wave& w : soundaddr::kWaves)
        if (name == w.name)
            return &w;
    return nullptr;
}
Bytes Wav(const Bytes& pcm) {
    Bytes out(xasclip::kWavHead);
    xasclip::WavHead(static_cast<uint32_t>(pcm.size()), out.data());
    out.insert(out.end(), pcm.begin(), pcm.end());
    return out;
}
int Ready(const soundmake::Maker& m) { return m.Now().ready; }

// ---------------------------------------------------------------------------------------------------------------------- I2
void Addresses() {
    std::string missing;
    std::set<std::string> waves;
    for (int i = 0; i < soundtable::Count(); ++i) {
        const soundtable::Row& r = soundtable::At(i);
        waves.insert(r.wave);
        const soundaddr::Wave* w = WaveOf(r.wave);
        if (!w || r.take < 0 || r.take >= w->takes)
            missing += " " + r.name + " (" + r.wave + ")";
    }
    Check(missing.empty(), "I2 every one of the table's %d clips' %zu waves has its place in src/soundaddr.h%s%s", soundtable::Count(), waves.size(), missing.empty() ? "" : ": MISSING", missing.c_str());
    if (!missing.empty())
        printf("     from the project's folder: build\\gamesounds.exe --addresses src\\soundaddr.h\n");
    int lacking = 0;
    for (const char* w : {"pp2000/pp2000_reload_long_wave", "mp443grach/mp443grach_reload_long_wave", "mp443grach/mp443grach_reload_short_wave", "m27iar/m27iar_reload_short_wave",
                          "m39ebr/m39_reload_long_wave", "svd/svd_reload_long_wave", "sks/sks_reload_long_wave", "magpulpdr/magpul_pdr_reload_long_wave", "usas12/usas_12_reload_long_wave",
                          "dao12/dao_12_reload_wave", "m60/m60_reload_long_wave", "type88/type88_reload_wave", "m82a3/m82_reload_long_wave", "m40a5/m40a5_reload_bolt_wave",
                          "m40a5/m40a5_reload_short_wave", "sv98/sv98_boltaction_wave", "sv98/sv98_reload_tactical_wave"})
        if (!WaveOf(std::string("sound/weapons/handheld/") + w))
            ++lacking, printf("     no place for %s\n", w);
    Check(!lacking, "I2 the 17 waves of the guns still being made have theirs too");
    std::string noPiece;
    for (const ownmag::Part* part : ownmag::kParts)
        if (Key set, chunk; std::none_of(std::begin(soundaddr::kPieces), std::end(soundaddr::kPieces), [&](const soundaddr::Piece& p) {
                return !strcmp(p.name, part->name) && gamefiles::KeyFrom(p.set, set) && gamefiles::KeyFrom(p.chunk, chunk);
            }))
            noPiece += std::string(" ") + part->name;
    Check(noPiece.empty(), "I2 each of the mod's own magazines (src/ownmag.h kParts, %zu) has its two keys in src/soundaddr.h: without them no player's PC makes it%s%s", std::size(ownmag::kParts),
          noPiece.empty() ? "" : ": MISSING", noPiece.c_str());
    if (!noPiece.empty())
        printf("     from the project's folder: build\\gamesounds.exe --addresses src\\soundaddr.h\n");
    bool sorted = true, inside = true;
    for (size_t i = 0; i < std::size(soundaddr::kWaves); ++i) {
        sorted = sorted && (!i || strcmp(soundaddr::kWaves[i - 1].name, soundaddr::kWaves[i].name) < 0);
        for (int t = 0; t < soundaddr::kWaves[i].takes; ++t) {
            const size_t at = static_cast<size_t>(soundaddr::kWaves[i].take) + static_cast<size_t>(t);
            inside = inside && at < std::size(soundaddr::kTakes) && soundaddr::kTakes[at].chunk < std::size(soundaddr::kChunks) &&
                     size_t(soundaddr::kTakes[at].segment) + soundaddr::kTakes[at].segments <= std::size(soundaddr::kSegments) && soundaddr::kTakes[at].segments <= xasclip::kMostSegments;
        }
    }
    Key k;
    for (const soundaddr::Chunk& c : soundaddr::kChunks)
        inside = inside && gamefiles::KeyFrom(c.key, k) && c.size <= gamefiles::limits::kStored;
    Check(sorted && inside, "I2 the list is sorted, and every number in it points inside it");
    std::set<std::string> names;
    bool found = true;
    for (int i = 0; i < soundtable::Count(); ++i)
        names.insert(soundtable::At(i).name), found = found && soundtable::Find(soundtable::At(i).name.c_str()) == i;
    Check(found && static_cast<int>(names.size()) == soundtable::Count() && soundtable::Find("no_such_clip") < 0 && soundtable::Find("") < 0, "I2 each name is in the table once, and found");
}

// ---------------------------------------------------------------------------------------------------------------------- I1, I7, I8
bool RealGame() {
    if (g_game.empty())
        return false;
    // The chunks the made-up folders are filled with: read here by the tool's own catalogue (not the code under test).
    if (fs::exists(fs::path(g_game) / "Update" / "Patch" / "Data"))
        g_roots.push_back({fs::path(g_game) / "Update" / "Patch" / "Data", "patch", {}});
    g_roots.push_back({fs::path(g_game) / "Data", "base", {}});
    for (u32 r = 0; r < g_roots.size(); ++r)
        loadCatalogue(r);
    std::set<std::string> keys;
    for (int i = 0; i < soundtable::Count(); ++i)
        if (const soundaddr::Wave* w = WaveOf(soundtable::At(i).wave))
            keys.insert(soundaddr::kChunks[soundaddr::kTakes[w->take + soundtable::At(i).take].chunk].key);
    for (const soundaddr::Piece& p : soundaddr::kPieces)
        keys.insert(p.set), keys.insert(p.chunk);
    for (const std::string& hex : keys) {
        Entry e;
        gamefiles::KeyFrom(hex.c_str(), e.key);
        Sha sha;
        memcpy(sha.b, e.key.b, 20);
        const auto cat = g_cat.find(sha);
        auto b = std::make_unique<Bytes>();
        if (cat == g_cat.end() || !readRaw(cat->second, cat->second.size, *b)) {
            printf("     this game has no %s\n", hex.c_str());
            continue;
        }
        e.data = b.get();
        g_bytes.push_back(std::move(b));
        g_entries.push_back(e);
    }
    return !g_entries.empty();
}

// Twelve files of the owner's folder are older than their rows of the table (2026-11-01 and 11-04): recorded from the game's own sound, the rows then found
// by them (their notes: correlation 0.9997 and up). gamesounds.exe never made a clip that was there, so they stayed. Such a file may differ from the cut
// only as a recording does: its length to 2 samples, a correlation of 0.999 at least, its loudness to half a decibel.
constexpr const char* kRecordings[] = {"mag_out", "mag_in", "bolt", "pistol_slide", "pistol_mag_out", "pistol_mag_in", "rocket_unlock", "rocket_out", "rocket_take", "rocket_catch", "rocket_in", "rocket_lock"};
bool SameSound(const std::string& name, const Bytes& wav, const Bytes& pcm) {
    if (wav.size() <= xasclip::kWavHead)
        return false;
    const size_t a = (wav.size() - xasclip::kWavHead) / 2, b = pcm.size() / 2;
    std::vector<int16_t> x(a), y(b);
    memcpy(x.data(), wav.data() + xasclip::kWavHead, a * 2), memcpy(y.data(), pcm.data(), b * 2);
    double best = 0, level = 0;
    int bestLag = 0;
    for (int lag = -4; lag <= 4; ++lag) {
        double xx = 0, yy = 0, xy = 0;
        for (size_t i = 8; i + 8 < std::min(a, b); ++i) {
            const double u = x[i], v = y[static_cast<size_t>(static_cast<std::ptrdiff_t>(i) + lag)];
            xx += u * u, yy += v * v, xy += u * v;
        }
        if (const double r = xx > 0 && yy > 0 ? xy / std::sqrt(xx * yy) : 0; r > best)
            best = r, bestLag = lag, level = 10.0 * std::log10(yy / xx);
    }
    printf("     %s: a recording: correlation %.5f at %d samples, ours %+.2f dB, %zu samples against %zu\n", name.c_str(), best, bestLag, level, b, a);
    return best >= 0.999 && std::fabs(level) <= 0.5 && (a > b ? a - b : b - a) <= 2;
}

void Real() {
    const auto maker = RunMaker(g_game, {}, "Headphones (a made-up device)", "ak74");
    const soundmake::Tally t = maker->Now();
    const int n = soundtable::Count();
    Check(t.ready == n && !t.failed && !t.faults, "I1 all %d clips made from the game's own files in memory (%d ready, %d failed)", n, t.ready, t.failed);
    int same = 0, others = 0;
    std::string wrong;
    for (int i = 0; i < n; ++i) {
        const soundtable::Row& r = soundtable::At(i);
        const auto pcm = maker->Get(r.name.c_str());
        const soundaddr::Wave* w = WaveOf(r.wave);
        if (!pcm || !w)
            continue;
        const soundaddr::Take& take = soundaddr::kTakes[w->take + r.take];
        Key k;
        gamefiles::KeyFrom(soundaddr::kChunks[take.chunk].key, k);
        for (const Entry& e : g_entries)
            if (e.key == k) {
                if (OldClip(r, *e.data, take) == Wav(*pcm))
                    ++same;
                else
                    wrong += " " + r.name;
                break;
            }
    }
    Check(same == n, "I1 %d of %d bit for bit the tool's own%s", same, n, wrong.c_str());
    if (g_sounds.empty()) {
        Skip("I1 against a folder of gamesounds' clips: none here (--sounds <folder>)");
    } else {
        int recorded = 0;
        same = 0, wrong.clear();
        for (int i = 0; i < n; ++i) {
            const std::string& name = soundtable::At(i).name;
            const Bytes file = ReadAll(soundsdir::ClipFile(g_sounds, name));
            if (file.empty()) {
                ++others;
                continue;
            }
            const auto pcm = maker->Get(name.c_str());
            if (pcm && file == Wav(*pcm))
                ++same;
            else if (pcm && std::find(std::begin(kRecordings), std::end(kRecordings), name) != std::end(kRecordings) && SameSound(name, file, *pcm))
                ++recorded;
            else
                wrong += " " + name;
        }
        Check(same > 0 && wrong.empty() && same + recorded + others == n,
              "I1 the clips in the folder of gamesounds.exe's: %d bit for bit the same, %d the older recordings of the same cuts (above), %d not in it; different:%s", same, recorded, others,
              wrong.empty() ? " none" : wrong.c_str());
    }
    const double mb = 1048576.0;
    printf("     cost: %.1f s from Begin (the first clips %.1f s), %.1f MB read, %.1f MB held, %.1f MB at the most\n", t.seconds, t.firstSeconds, static_cast<double>(t.read) / mb,
           static_cast<double>(t.held) / mb, static_cast<double>(t.peak) / mb);
    Check(t.peak < 16u << 20 && t.held < 10u << 20, "I7 under 16 MB at the most (%.1f), under 10 kept (%.1f)", static_cast<double>(t.peak) / mb, static_cast<double>(t.held) / mb);
    Check(t.read < 40u << 20, "I7 %.1f MB read of the game's files (the whole catalogue among them)", static_cast<double>(t.read) / mb);
    const std::string sentence = Said(("the mod's sounds: " + std::to_string(n) + " of " + std::to_string(n) + " ready").c_str());
    Check(sentence.rfind("line: ", 0) == 0 && sentence.find("made on this PC in ") != std::string::npos && sentence.find("they play on Headphones (a made-up device)") != std::string::npos,
          "I7 the sentence: \"%s\"", sentence.c_str());
    for (const ownmag::Part* each : ownmag::kParts) {
        const ownmag::Part& part = *each;
        Bytes vertices, indices;
        std::string said, no;
        const bool there = maker->Part(part, vertices, indices, said);
        Check(there && ownmag::Check(part, vertices, indices, no) && !maker->PartsMaking(), "I8 %s cut from the game's files: %zu vertex and %zu index bytes%s", part.name, vertices.size(), indices.size(),
              no.c_str());
        const std::wstring mag = g_sounds.empty() ? std::wstring() : partsdir::File(partsdir::Beside(g_sounds), part);
        const Bytes file = mag.empty() ? Bytes() : ReadAll(mag);
        if (file.empty()) {
            Skip((std::string("I8 against gamesounds' own ") + part.name + ".bin: none beside that folder").c_str());
        } else {
            const Bytes mine = there ? ownmag::Pack(part, vertices, indices, no) : Bytes();
            Check(mine == file, "I8 %s bit for bit the tool's own file (%zu bytes)", part.name, file.size());
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------- I3
void MadeUp() {
    const int n = soundtable::Count();
    const auto whole = [&](const char* what, const soundmake::Maker& m) { Check(Ready(m) == n && !m.Now().failed, "I3 %s: all %d made (%d)", what, n, Ready(m)); };
    const auto damaged = [&](const char* what, const soundmake::Maker& m, int atLeast, int atMost) {
        const soundmake::Tally t = m.Now();
        const std::string warn = Said("warn: ");
        Check(t.ready >= atLeast && t.ready <= atMost && t.ready + t.failed == n && !t.faults && warn.find("can't be made") != std::string::npos && warn.find("What to do") != std::string::npos,
              "I3 %s: %d made, %d not: \"%s\"", what, t.ready, t.failed, warn.c_str());
    };
    {
        const std::wstring g = NewFolder(L"plain");
        WriteGame(g + L"\\Data", g_entries);
        whole("a plain catalogue", *RunMaker(g));
        // Its catalogue cut off at each of its last 40 bytes: the lines before the cut read, never a half one.
        const Bytes cat = ReadAll(g + L"\\Data\\cas.cat");
        std::vector<Key> keys;
        for (const Entry& e : g_entries)
            keys.push_back(e.key);
        std::sort(keys.begin(), keys.end());
        bool good = true;
        for (size_t cut = 0; cut <= 40; ++cut) {
            const std::wstring f = g + L"\\cut.cat";
            WriteAll(f, cat.data(), cat.size() - cut);
            gamefiles::File file;
            std::vector<std::vector<gamefiles::Place>> places(keys.size());
            const bool open = file.Open(f) == 0;
            const long long lines = gamefiles::ScanCatalogue(file, keys, places, 0, {});
            size_t found = 0;
            for (const auto& p : places)
                found += p.size();
            good = good && open && lines == static_cast<long long>((cat.size() - 16 - cut) / 32) && found == static_cast<size_t>(lines);
        }
        Check(good, "I3 a catalogue cut off at each of its last 40 bytes: its whole lines read, no more");
        // An archive that another program holds locked, and one gone.
        const HANDLE lock = CreateFileW((g + L"\\Data\\cas_01.cas").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        damaged("an archive locked by another program", *RunMaker(g), 1, n - 1);
        CloseHandle(lock);
        DeleteFileW((g + L"\\Data\\cas_01.cas").c_str());
        damaged("an archive missing", *RunMaker(g), 1, n - 1);
    }
    {
        const std::wstring g = NewFolder(L"scrambled");
        Game s;
        s.kind = Cat::kScrambled;
        WriteGame(g + L"\\Data", g_entries, s);
        whole("a scrambled catalogue", *RunMaker(g));
    }
    const auto spoil = [](int, Bytes& b) {
        for (size_t i = 100; i < b.size(); i += 5000)
            b[i] ^= 0x40;
    };
    {
        const std::wstring g = NewFolder(L"patch_good");
        Game bad;
        bad.file = spoil;
        WriteGame(g + L"\\Data", g_entries, bad);
        damaged("damaged archives and no patch", *RunMaker(g), 0, n / 2);
        WriteGame(g + L"\\Update\\Patch\\Data", g_entries);
        whole("the patch's good, the base game's damaged", *RunMaker(g));
    }
    {
        const std::wstring g = NewFolder(L"patch_bad");
        Game bad;
        bad.file = spoil;
        WriteGame(g + L"\\Update\\Patch\\Data", g_entries, bad);
        WriteGame(g + L"\\Data", g_entries);
        whole("the patch's damaged, the base game's good", *RunMaker(g));
    }
    {
        const std::wstring g = NewFolder(L"expansion");
        Game half, other;
        half.has = [](size_t i) { return i % 2 == 0; };
        other.has = [](size_t i) { return i % 2 == 1; };
        WriteGame(g + L"\\Data", g_entries, half);
        damaged("half of the chunks in no catalogue (another version of the game)", *RunMaker(g), 1, n - 1);
        WriteGame(g + L"\\Update\\Xpack2\\Data", g_entries, other);
        Folder(g + L"\\Update\\Xpack1");
        whole("those in an expansion's own archives", *RunMaker(g));
    }
    {
        const std::wstring g = NewFolder(L"nothing");
        damaged("no Data at all", *RunMaker(g), 0, 0);
        Check(Said("warn: ").find("Verify integrity") != std::string::npos, "I3 ... and it says to have the game's files checked");
        Folder(g + L"\\Data");
        WriteAll(g + L"\\Data\\cas.cat", "", 0);
        damaged("an empty catalogue", *RunMaker(g), 0, 0);
        WriteAll(g + L"\\Data\\cas.cat", "PK\x03\x04 this is some other program's file, not a catalogue of anything", 60);
        damaged("a foreign file by the catalogue's name", *RunMaker(g), 0, 0);
        damaged("a folder that isn't there", *RunMaker(g + L"\\no\\such"), 0, 0);
    }
    {
        const std::wstring g = NewFolder(L"empty_cas");
        WriteGame(g + L"\\Data", g_entries);
        for (int i = 1; i < 9; ++i)
            if (GetFileAttributesW((g + L"\\Data\\" + gamefiles::CasName(static_cast<uint32_t>(i))).c_str()) != INVALID_FILE_ATTRIBUTES)
                WriteAll(g + L"\\Data\\" + gamefiles::CasName(static_cast<uint32_t>(i)), "", 0);
        damaged("archives of no bytes", *RunMaker(g), 0, 0);
    }
    {
        const std::wstring g = NewFolder(L"short_cas");
        Game s;
        s.file = [](int, Bytes& b) { b.resize(b.size() / 2 + 7); };
        WriteGame(g + L"\\Data", g_entries, s);
        damaged("archives cut off half-way", *RunMaker(g), 1, n - 1);
    }
    {
        const std::wstring g = NewFolder(L"wild");
        Game s;
        s.line = [](size_t i, Line32& l) {
            switch (i % 6) {
            case 0: l.cas = 0; break;
            case 1: l.cas = 255; break;
            case 2: l.offset = 0xFFFFFFFF; break;
            case 3: l.size = 0xFFFFFFFF; break;
            case 4: l.offset = 0xFFFFFFFF, l.size = 0xFFFFFFFF, l.cas = 0xFFFFFFFF; break;
            default: break;
            }
        };
        WriteGame(g + L"\\Data", g_entries, s);
        damaged("wild numbers in the catalogue (archive 0 and 255, places and sizes of 0xFFFFFFFF)", *RunMaker(g), 1, n - 1);
    }
}

// ---------------------------------------------------------------------------------------------------------------------- I4
void Damaged() {
    std::mt19937 random(20261222);
    const auto pick = [&](size_t n) { return n ? static_cast<size_t>(random() % n) : 0; };
    int faults = 0, over = 0, slow = 0, left = 0;
    std::vector<Key> keys;
    std::vector<Line32> lines;
    for (int i = 0; i < 64; ++i) {
        Key k;
        for (uint8_t& b : k.b)
            b = static_cast<uint8_t>(random());
        keys.push_back(k);
        lines.push_back({k, static_cast<uint32_t>(random()), static_cast<uint32_t>(random() % 300000), static_cast<uint32_t>(random() % 12)});
    }
    std::sort(keys.begin(), keys.end());
    // A sound of the game's own shape made here, for a PC without the game: a head, two blocks of frames of noise, the end.
    Bytes sound = {0x48, 0, 0, 12, 0x14, 0x00, 0xBB, 0x80, 0x40, 0x00, 0x10, 0x00};
    for (int b = 0; b < 2; ++b) {
        const uint32_t size = 8 + 76 * 16;
        for (uint32_t v : {0x44000000u | size, 2048u})
            for (int i = 3; i >= 0; --i)
                sound.push_back(static_cast<uint8_t>(v >> (8 * i)));
        for (int i = 0; i < 76 * 16; ++i)
            sound.push_back(static_cast<uint8_t>(random()));
    }
    sound.insert(sound.end(), {0x45, 0, 0, 4});
    {
        xasclip::Sound s;
        const bool good = xasclip::Segment(sound, 0, s).empty();
        Check(good && s.pcm.size() == 4096 && s.rate == 48000, "I4 the made-up sound is one before it's damaged (%zu samples)", s.pcm.size());
    }
    // Packed blocks: one stored, one deflated by hand (a fixed-code stream: "aaaa..." by its own copies).
    const Bytes blocks = {0, 0, 0, 4, 0, 0x70, 0, 4, 1, 2, 3, 4, 0, 0, 0, 16, 0x02, 0x70, 0, 7, 0x78, 0x9C, 0x4B, 0x84, 0x01, 0x00, 0x00};
    std::vector<const Bytes*> sounds = {&sound}, packed = {&blocks};
    for (const Entry& e : g_entries) {
        Bytes out;
        if (e.data->size() > 4 && (*e.data)[0] == 0x48 && sounds.size() < 24)
            sounds.push_back(e.data);
        else if (e.data->size() > 8 && (*e.data)[0] == 0 && gamefiles::Unblock(*e.data, out).empty() && !out.empty())
            packed.push_back(e.data);
    }
    const std::wstring folder = NewFolder(L"damaged");
    const auto spoil = [&](Bytes b) {
        const size_t times = 1 + pick(8);
        for (size_t i = 0; i < times && !b.empty(); ++i)
            switch (pick(5)) {
            case 0: b[pick(b.size())] = static_cast<uint8_t>(random()); break;
            case 1: b[pick(b.size())] ^= static_cast<uint8_t>(1u << pick(8)); break;
            case 2: b.resize(pick(b.size() + 1)); break;
            case 3:
                for (size_t k = pick(b.size()), end = std::min(b.size(), k + pick(9)); k < end; ++k)
                    b[k] = pick(2) ? 0xFF : 0;
                break;
            default: b[pick(std::min<size_t>(b.size(), 64))] = static_cast<uint8_t>(random()); break;
            }
        return b;
    };
    std::string firstFault;
    for (int round = 0; round < 10000; ++round) {
        const double began = WorkedMs();
        const int kind = round % 5;
        bool tooMuch = false;
        bool good = true;
        if (kind == 0) {
            const Bytes cat = spoil(Catalogue(lines, pick(2) ? Cat::kScrambled : Cat::kPlain));
            const std::wstring f = folder + L"\\cas.cat";
            WriteAll(f, cat.data(), cat.size());
            good = Safe([&] {
                gamefiles::File file;
                std::vector<std::vector<gamefiles::Place>> places(keys.size());
                if (file.Open(f))
                    return;
                gamefiles::ScanCatalogue(file, keys, places, 0, {});
                for (size_t k = 0; k < places.size(); ++k)
                    for (const gamefiles::Place& p : places[k]) {
                        Bytes out;
                        gamefiles::ReadStored(file, p, keys[k], out, {}, false);
                        tooMuch = tooMuch || out.size() > gamefiles::limits::kStored || places[k].size() > gamefiles::limits::kPlaces;
                    }
            });
        } else if (kind == 1 || kind == 2) {
            const Bytes b = spoil(*packed[pick(packed.size())]);
            good = Safe([&] {
                Bytes out;
                gamefiles::Unblock(b, out);
                tooMuch = out.size() > gamefiles::limits::kUnpacked + 258;
                if (b.size() > 2) {
                    Bytes raw;
                    gamefiles::Inflater(b.data(), b.size(), raw, 1u << 20).Run();
                    tooMuch = tooMuch || raw.size() > (1u << 20) + 258;
                }
            });
        } else {
            const Bytes b = spoil(*sounds[pick(sounds.size())]);
            const size_t at = pick(4) ? 0 : pick(b.size() + 20);
            const double from = static_cast<double>(static_cast<int>(random() % 2000) - 500) / 100.0, to = from + static_cast<double>(random() % 900) / 100.0;
            good = Safe([&] {
                xasclip::Sound s;
                for (int segment = 0; segment < 3; ++segment)
                    if (!xasclip::Segment(b, at, s).empty())
                        break;
                tooMuch = s.pcm.size() > xasclip::kMostSamples * 2;
                const std::vector<int16_t> clip = xasclip::Cut(xasclip::ToMono(s), from, to, pick(2) ? 1.0 : 0.5 + static_cast<double>(pick(200)) / 100.0, -11.8);
                tooMuch = tooMuch || clip.size() > xasclip::kMostSamples * 3;
            });
        }
        if (!good) {
            ++faults;
            if (firstFault.empty())
                firstFault = "round " + std::to_string(round);
        }
        over += tooMuch;
        slow += WorkedMs() - began > 2000.0;
        ++left;
    }
    Check(left == 10000 && !faults && !over && !slow, "I4 10 000 damaged inputs (catalogues, blocks, packed streams, sounds): %d faults%s%s, %d over a limit, %d longer than 2 s of work", faults,
          faults ? ", the first in " : "", firstFault.c_str(), over, slow);
    if (g_entries.empty())
        return;
    // Whole game folders with damaged archives, the SHA-1 not asked: what comes after it must stand them alone.
    int through = 0, caught = 0;
    for (int i = 0; i < 12; ++i) {
        const std::wstring g = NewFolder(L"damaged_game");
        Game s;
        s.file = [&](int, Bytes& b) {
            for (int k = 0; k < 4000; ++k)
                b[pick(b.size())] = static_cast<uint8_t>(random());
        };
        WriteGame(g + L"\\Data", g_entries, s);
        const auto m = RunMaker(g, [](soundmake::Setup& setup) { setup.checkSha = false; });
        const soundmake::Tally t = m->Now();
        through += t.ready + t.failed == soundtable::Count();
        caught += t.faults;
        std::error_code held;  // (a scanner may hold one of its files for a moment: thrown, that ended the whole test; what stays goes with g_work at the end)
        fs::remove_all(g, held);
    }
    Check(through == 12 && !caught, "I4 12 whole games with damaged archives let through: each run ended with every clip made or refused (%d), the guard caught nothing (%d)", through, caught);
}

// ---------------------------------------------------------------------------------------------------------------------- I5, I6
std::atomic<int> g_fault{-1}, g_every{0};
soundmake::Maker* g_asked = nullptr;
std::atomic<int> g_askAt{-1}, g_order{0};
std::atomic<bool> g_next{false}, g_early{false};
void Faulting(int number) {
    if (g_every || number == g_fault)
        *reinterpret_cast<volatile int*>(static_cast<uintptr_t>(16)) = 1;
}
void Faults(const std::wstring& game) {
    const int n = soundtable::Count();
    g_fault = 7;
    {
        const auto m = RunMaker(game, [](soundmake::Setup& s) { s.onWave = Faulting; });
        const soundmake::Tally t = m->Now();
        Check(t.faults == 1 && t.failed > 0 && t.failed < 24 && t.ready == n - t.failed, "I5 a reading that faults takes its own wave's clips (%d) and no more (%d made)", t.failed, t.ready);
        Check(Said("faulted (0xC0000005)") != "" && Said("warn: ").find("send the report") != std::string::npos, "I5 ... and it's said: \"%s\"", Said("warn: ").c_str());
    }
    g_every = 1;
    {
        const auto m = RunMaker(game, [](soundmake::Setup& s) { s.onWave = Faulting; });
        const soundmake::Tally t = m->Now();
        Check(t.faults == 3 && t.failed == n && !t.ready, "I5 three of them stop it: %d faults, %d of %d refused", t.faults, t.failed, n);
    }
    g_every = 0, g_fault = -1;
}
void Order(const std::wstring& game) {
    g_askAt = 12, g_next = false, g_early = false;
    {
        // The gun in the hands first; one asked for in the middle next.
        std::lock_guard lock(g_sayMutex);
        g_said.clear();
    }
    soundmake::Setup s;
    s.game = game, s.mod = NewFolder(L"mod");
    s.line = Line, s.warn = Warn, s.log = Logged;
    s.outputWaitMs = 100;
    s.keep = false;
    soundmake::Maker m;
    g_asked = &m;
    s.onWave = [](int number) {
        // (Called as a wave begins: what's there now came from those before.)
        if (number == 3)
            g_early = g_asked->Ready("bolt_g36c") && g_asked->Ready("mag_in_g36c") && !g_asked->Ready("hit_plastic_v0_loose");
        if (number == g_askAt)
            g_asked->Ask("bag_v6_loose");
        if (number == g_askAt + 2)
            g_next = g_asked->Ready("bag_v6_loose") && !g_asked->Ready("bag_v3_loose");
    };
    m.HeldGun("g36c");
    Check(m.Known("bolt_an94") && !m.Ready("bolt_an94") && !m.Get("bolt_an94") && !m.Known("no_such_clip"), "I6 before it began: known, not there, nothing to play; an unknown name isn't known");
    m.Begin(s);
    m.OnOutput(nullptr);
    m.Wait(120000);
    Check(g_early, "I6 the clips of the gun in the hands came first");
    Check(g_next, "I6 a clip asked for in the middle was made next");
    Check(m.Ready("bolt_an94") && m.Get("bolt_an94") && Ready(m) == soundtable::Count(), "I6 all there at the end");
    for (int i = 0; i < 50 && Said("where they play isn't known yet").empty(); ++i)
        Sleep(50);
    Check(!Said("where they play isn't known yet").empty() && Said("they play on Made-up").empty(), "I6 no output known: the first half of the sentence alone, after its wait");
    m.OnOutput("Made-up speakers");
    Check(!Said("they play on Made-up speakers").empty(), "I6 ... and the whole as the output is known");
    // Stopped in the middle: it ends after the wave it's at.
    soundmake::Maker half;
    s.onWave = nullptr;
    s.onWave = [](int number) { Sleep(number ? 10 : 0); };
    half.Begin(s);
    for (int i = 0; i < 3000 && half.Now().ready < 20; ++i)
        Sleep(5);
    const ULONGLONG at = GetTickCount64();
    half.Stop();
    const ULONGLONG took = GetTickCount64() - at;
    const int made = half.Now().ready;
    Check(took < 1000 && made >= 20 && made < soundtable::Count(), "I6 stopped in the middle: it ended in %llu ms with %d made", took, made);
}
void Waits() {
    struct Asked {
        std::string name;
    };
    soundwait::Waiting<Asked> w;
    std::set<std::string> there;
    std::string played, late;
    int first = 0;
    const auto look = [&](double now) {
        w.Look(now, [&](const Asked& a) { return there.count(a.name) != 0; }, [&](const Asked& a) { played += a.name + ";"; }, [&](const Asked& a, bool f) { late += a.name + ";", first += f; });
    };
    w.Put({"slow"}, 1000.0), w.Put({"late"}, 1000.0);
    look(1010.0);
    Check(played.empty() && late.empty() && !w.Empty() && std::fabs(w.Left(1010.0, 2000.0) - 70.0) < 0.01, "I6 neither ready after 10 ms: both wait, looked at again in 70");
    there.insert("slow");
    look(1060.0);
    Check(played == "slow;" && late.empty(), "I6 ready after 60 ms: played");
    look(1081.0);
    Check(played == "slow;" && late == "late;" && first == 1 && w.Empty(), "I6 not ready after 80 ms: let go, said");
    there.insert("late");
    look(1120.0);
    Check(played == "slow;", "I6 ... and not played when it comes at 120 ms");
    w.Put({"late"}, 2000.0), there.erase("late");
    look(2081.0);
    Check(first == 1 && late == "late;late;", "I6 let go again: not said again");
    for (int i = 0; i < 40; ++i)
        w.Put({"many"}, 3000.0);
    late.clear();
    look(3100.0);
    Check(std::count(late.begin(), late.end(), ';') == static_cast<std::ptrdiff_t>(soundwait::kMost), "I6 no more than %zu wait at once", soundwait::kMost);
}

// ---------------------------------------------------------------------------------------------------------------------- I10
bool WaitSaved(const soundmake::Maker& m) {
    for (int i = 0; i < 6000 && !m.Now().saved; ++i)
        Sleep(10);
    return m.Now().saved;
}
int Files(const std::wstring& folder, const wchar_t* pattern) {
    int n = 0;
    WIN32_FIND_DATAW d{};
    const HANDLE h = FindFirstFileW((folder + L"\\" + pattern).c_str(), &d);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    do
        n += !(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
    while (FindNextFileW(h, &d));
    FindClose(h);
    return n;
}
// Every clip of the table there as made, and its list with it.
bool AllKept(const std::wstring& folder, const soundmake::Maker& m) {
    const soundkeep::List list = soundkeep::ReadList(folder);
    for (int i = 0; i < soundtable::Count(); ++i) {
        const std::string& name = soundtable::At(i).name;
        const auto pcm = m.Get(name.c_str());
        const auto it = list.find(name);
        if (!pcm || it == list.end() || ReadAll(soundsdir::ClipFile(folder, name)) != Wav(*pcm) || it->second.crc != soundkeep::Crc32(pcm->data(), pcm->size()))
            return false;
    }
    return static_cast<int>(list.size()) == soundtable::Count();
}
void Keeping(const std::wstring& game, const std::wstring& part) {
    const int n = soundtable::Count();
    const std::wstring mod = NewFolder(L"keep"), sounds = mod + L"\\sounds";
    const std::string whole = "line: the mod's sounds: " + std::to_string(n) + " of " + std::to_string(n) + " ready";
    const auto run = [&](const std::wstring& to, const std::wstring& from) {
        return RunMaker(from, [&](soundmake::Setup& s) { s.mod = to, s.keep = true; });
    };
    if (part == L"kept") {
        // The folder as an older version left it: a clip as it is now, a recording by a clip's name, others' files, a half-written one.
        Folder(sounds);
        const auto plain = RunMaker(game);
        const Bytes same = Wav(*plain->Get("bolt_an94"));
        WriteAll(soundsdir::ClipFile(sounds, "bolt_an94"), same.data(), same.size());
        Bytes own = Wav(*plain->Get("bolt"));
        own[600] ^= 1;
        WriteAll(soundsdir::ClipFile(sounds, "bolt"), own.data(), own.size());
        WriteAll(soundsdir::ClipFile(sounds, "bolt_recorded"), own.data(), own.size());
        WriteAll(sounds + L"\\notes.txt", "mine", 4);
        WriteAll(sounds + L"\\lever.wav.4294967292.part", "half", 4);
        const auto m = run(mod, game);
        const bool saved = WaitSaved(*m);
        const soundmake::Tally t = m->Now();
        Check(saved && t.made == n && !t.kept && t.written == n - 1 + static_cast<int>(std::size(ownmag::kParts)) && t.aside == 1 && AllKept(sounds, *m) && !Files(sounds, L"*.part"),
              "I10 a first start: %d made, %d files written (the clips but one that was right already, and the pieces of the game's meshes), %d moved aside, no .part left", t.made, t.written, t.aside);
        Check(ReadAll(soundsdir::ClipFile(sounds + L"\\replaced", "bolt")) == own && ReadAll(soundsdir::ClipFile(sounds, "bolt_recorded")) == own && Text(sounds + L"\\notes.txt") == "mine",
              "I10 the recording that gave way is in \"replaced\"; files that are none of the table's aren't touched");
    }
    if (part == L"kept") {
        const auto m = run(mod, L"Z:\\no such game");
        WaitSaved(*m);
        const soundmake::Tally t = m->Now();
        const std::string s = Said(whole.c_str());
        Check(t.kept == n && !t.made && !t.written && t.ready == n && s.find("kept from an earlier start, checked in") != std::string::npos,
              "I10 the second start: %d kept, none made, none written, the game's files not needed (%.2f s): \"%s\"", t.kept, t.seconds, s.c_str());
        Check(m->Loudest("lever_ump45") < -20.0 && m->Loudest("lever_ump45") > -30.0, "I10 ... each gun's loudest kept with them (the UMP45's %.1f dB)", m->Loudest("lever_ump45"));
    }
    if (part == L"kept") {
        Bytes b = ReadAll(soundsdir::ClipFile(sounds, "lever_ak74"));
        b.resize(b.size() / 2);
        WriteAll(soundsdir::ClipFile(sounds, "lever_ak74"), b.data(), b.size());
        b = ReadAll(soundsdir::ClipFile(sounds, "mag_in_mp7"));
        b[b.size() / 2] ^= 0x10;
        WriteAll(soundsdir::ClipFile(sounds, "mag_in_mp7"), b.data(), b.size());
        DeleteFileW(soundsdir::ClipFile(sounds, "dry").c_str());
        CopyFileW(soundsdir::ClipFile(sounds, "bolt_mk11").c_str(), soundsdir::ClipFile(sounds, "bolt_m16a4").c_str(), FALSE);
        // ... and one of another version's recipe.
        soundkeep::List list = soundkeep::ReadList(sounds);
        list["take"].recipe ^= 1;
        const std::string text = soundkeep::Write(list);
        WriteAll(sounds + L"\\sounds.idx", text.data(), text.size());
        const auto m = run(mod, game);
        WaitSaved(*m);
        const soundmake::Tally t = m->Now();
        Check(t.made == 5 && t.kept == n - 5 && t.ready == n && AllKept(sounds, *m) && Said(whole.c_str()).find(std::to_string(n - 5) + " kept from an earlier start, 5 made on this PC") != std::string::npos,
              "I10 one cut short, one damaged, one gone, one another clip's, one of another version: those 5 made again (%d), the rest kept (%d)", t.made, t.kept);
    }
    if (part == L"kept") {
        Bytes list = ReadAll(sounds + L"\\sounds.idx");
        bool good = true;
        std::string text(list.begin(), list.end());
        for (size_t cut : {size_t(0), size_t(1), size_t(20), text.size() / 2, text.size() - 1, text.size() - 12})
            good = good && soundkeep::Read(text.substr(0, cut)).empty();
        for (size_t at = 0; at < text.size(); at += 97) {
            std::string bad = text;
            bad[at] ^= 1;
            good = good && soundkeep::Read(bad).empty();
        }
        Check(good && static_cast<int>(soundkeep::Read(text).size()) == n, "I10 the list cut short or with one bit changed anywhere: not read");
        list[list.size() / 3] ^= 4;
        WriteAll(sounds + L"\\sounds.idx", list.data(), list.size());
        const auto m = run(mod, game);
        WaitSaved(*m);
        const soundmake::Tally t = m->Now();
        Check(t.made == n && t.written == 0 && AllKept(sounds, *m), "I10 a damaged list: all made, no clip written again (%d), the list anew", t.written);
    }
    if (part == L"kept") {
        // A player's own waves by the mod's names, put there again and again; and one the last list knows (the mod's own of another version).
        const Bytes first = ReadAll(soundsdir::ClipFile(sounds + L"\\replaced", "bolt"));
        Bytes mine = ReadAll(soundsdir::ClipFile(sounds, "bolt")), own = mine;
        mine[700] ^= 1, own[800] ^= 1;
        WriteAll(soundsdir::ClipFile(sounds, "bolt"), mine.data(), mine.size());
        WriteAll(soundsdir::ClipFile(sounds, "take"), own.data(), own.size());
        soundkeep::List list = soundkeep::ReadList(sounds);
        list["take"] = {1, static_cast<uint32_t>(own.size() - xasclip::kWavHead), soundkeep::Crc32(own.data() + xasclip::kWavHead, own.size() - xasclip::kWavHead), -2000};
        const std::string text = soundkeep::Write(list);
        WriteAll(sounds + L"\\sounds.idx", text.data(), text.size());
        const auto m = run(mod, game);
        WaitSaved(*m);
        const soundmake::Tally t = m->Now();
        Check(t.made == 2 && t.aside == 1 && AllKept(sounds, *m) && ReadAll(soundsdir::ClipFile(sounds + L"\\replaced", "bolt")) == first &&
                  ReadAll(soundsdir::ClipFile(sounds + L"\\replaced", "bolt (2)")) == mine && Files(sounds + L"\\replaced", L"take*") == 0,
              "I10 a second wave of a player's own by one name: kept as \"bolt (2).wav\", the first untouched; the mod's own of another version just made anew (%d moved)", t.aside);
        // No place for it: it stays, and the made clip plays all the same.
        const std::wstring none = NewFolder(L"noaside"), noneSounds = none + L"\\sounds";
        Folder(noneSounds);
        WriteAll(noneSounds + L"\\replaced", "a file by the folder's name", 27);
        WriteAll(soundsdir::ClipFile(noneSounds, "bolt"), mine.data(), mine.size());
        const auto c = run(none, game);
        WaitSaved(*c);
        const auto pcm = c->Get("bolt");
        Check(Ready(*c) == n && pcm && Wav(*pcm) != mine && ReadAll(soundsdir::ClipFile(noneSounds, "bolt")) == mine, "I10 ... and where it can't be moved: left as it is, the mod's own played from memory");
    }
    // Where: beside the game, inside it, in its top folder, synced by OneDrive, a name with letters of another code page, nowhere.
    const std::wstring user = g_work + L"\\user\\BF3 VR\\sounds";
    const auto place = [&](const char* what, const std::wstring& to, const std::wstring& from, const std::wstring& expect) {
        std::error_code e;
        fs::remove_all(g_work + L"\\user", e);
        const auto m = run(to, from);
        WaitSaved(*m);
        const soundmake::Tally t = m->Now();
        const bool there = !expect.empty() && AllKept(expect, *m);
        Check(t.ready == n && (expect.empty() ? !Files(to + L"\\sounds", L"*.wav") && !Said("line: the mod's sounds can't be kept for the next start").empty() && Said("warn: ").empty() : there),
              "I10 %s: %d ready, %s", what, t.ready, expect.empty() ? Said("can't be kept").c_str() : "kept where they should be");
        return t;
    };
    if (part == L"inside") {
        const std::wstring made = NewFolder(L"game");
        WriteGame(made + L"\\Data", g_entries);
        Folder(made + L"\\BF3 VR\\build");
        WriteAll(made + L"\\BF3 VR\\build\\bf3vr.dll", "no program", 10);
        place("the mod unzipped inside the game's folder", made + L"\\BF3 VR\\build", made, made + L"\\BF3 VR\\build\\sounds");
        place("the mod's files in the game's top folder: the Windows user's own", made, made, user);
        Check(!Files(made + L"\\sounds", L"*"), "I10 ... nothing written in the game's own folder");
    }
    if (part == L"places") {
        const std::wstring far_ = NewFolder(L"\u0141\u00F3d\u017A \u0394\u0436");
        place("a folder named with letters outside the PC's code page", far_, game, far_ + L"\\sounds");
    }
    if (part == L"places") {
        const std::wstring cloud = NewFolder(L"OneDrive");
        wchar_t before[MAX_PATH] = L"";
        const DWORD had = GetEnvironmentVariableW(L"OneDrive", before, MAX_PATH);
        SetEnvironmentVariableW(L"OneDrive", cloud.c_str());
        Folder(cloud + L"\\mod");
        place("a folder OneDrive syncs: the Windows user's own", cloud + L"\\mod", game, user);
        SetEnvironmentVariableW(L"OneDrive", had ? before : nullptr);
    }
    if (part == L"places") {
        const std::wstring none = NewFolder(L"nowhere");
        WriteAll(none + L"\\sounds", "a file by the folder's name", 27);
        WriteAll(g_work + L"\\nobody", "and one here", 12);
        SetEnvironmentVariableW(L"LOCALAPPDATA", (g_work + L"\\nobody").c_str());
        place("nowhere to write", none, game, L"");
        SetEnvironmentVariableW(L"LOCALAPPDATA", (g_work + L"\\user").c_str());
    }
    if (part == L"starts") {
        // Two starts at once on one folder.
        const std::wstring two = NewFolder(L"two");
        soundmake::Setup s;
        s.game = game, s.mod = two;
        s.line = Line, s.warn = Warn, s.log = Logged;
        s.outputWaitMs = 0;
        soundmake::Maker a, b;
        a.Begin(s), b.Begin(s);
        const bool saved = WaitSaved(a) && WaitSaved(b);
        const bool whole = AllKept(two + L"\\sounds", a);
        const int parts = Files(two + L"\\sounds", L"*.part");
        Check(saved && Ready(a) == n && Ready(b) == n && whole && !parts, "I10 two starts at once on one folder: both have all %d, the folder whole (%s, %s, %d .part files)", n,
              saved ? "both through" : "not through in a minute", whole ? "every clip and the list" : "not all as it should be", parts);
        // One stopped as it's writing, and the next start.
        const std::wstring half = NewFolder(L"half");
        s.mod = half;
        int there = 0;
        {
            soundmake::Maker c;
            c.Begin(s);
            for (int i = 0; i < 20000 && Files(half + L"\\sounds", L"*.wav") < 20; ++i)
                Sleep(1);
            c.Stop();
            there = Files(half + L"\\sounds", L"*.wav");
        }
        Check(there >= 20 && there < n && !Files(half + L"\\sounds", L"sounds.idx"), "I10 a start stopped as it was writing: %d files, no list", there);
        const auto next = run(half, game);
        WaitSaved(*next);
        Check(Ready(*next) == n && AllKept(half + L"\\sounds", *next) && !Files(half + L"\\sounds", L"*.part"), "I10 ... the next start: all %d, the folder whole", Ready(*next));
    }
}

// ---------------------------------------------------------------------------------------------------------------------- I9 and the sources
void Words(const std::wstring& game) {
    char text[] = "sound bolt_an94\r\nsoundsinside 0\r\n  leversound 1\nsoundsinside 1";
    soundmake::ReadWords(text);
    Check(!strcmp(text, "sound bolt_an94\r\n  leversound 1\n"), "I9 \"soundsinside\" is taken out of weapon.txt's text, the other lines left as they are (\"%s\")", text);
    char none[] = "";
    soundmake::ReadWords(none);
    soundmake::ReadWords(nullptr);
    const auto begin = [&](const char* weapon) {
        soundmake::Setup s;
        s.game = game, s.mod = NewFolder(L"words");
        s.keep = false;
        s.line = Line, s.warn = Warn, s.log = Logged;
        if (weapon)
            WriteAll(s.mod + L"\\weapon.txt", weapon, strlen(weapon));
        WriteAll(s.mod + L"\\gamesounds.exe", "", 0);  // (a copy left over: a name with nothing in it)
        soundmake::Begin(s);
    };
    begin("m416 1\r\nsoundsinside 0\r\n");
    Check(soundmake::Inside(), "I9 a line \"soundsinside 0\" and a gamesounds.exe left over: made inside all the same");
    Check(soundmake::Known("bolt_an94") && !soundmake::Known("jav_tone"), "I9 the mod's own maker answers");
    const std::string maker = Text(g_build + L"\\..\\src\\soundmake.cpp"), player = Text(g_build + L"\\..\\src\\sounds.cpp"), skin = Text(g_build + L"\\..\\src\\skin.cpp");
    if (maker.empty() || player.empty() || skin.empty()) {
        Skip("I9 the sources: not beside this program's folder");
        return;
    }
    bool starts = false;
    for (const std::string* source : {&maker, &player})
        for (const char* call : {"CreateProcess", "ShellExecute", "WinExec", "_wsystem", "_wspawn", "LoadLibrary"})
            starts = starts || source->find(call) != std::string::npos;
    Check(!starts && player.find("    soundmake::Begin(setup);\n") != std::string::npos, "I9 the sounds' own sources start no program (a gamesounds.exe left over stays unused)");
    const size_t words = skin.find("    sounds::ReadWords(text);"), chain = skin.find("    for (char* line = text; line && *line;) {");
    Check(words != std::string::npos && chain != std::string::npos && words < chain && skin.find("sounds::ReadWords(nullptr);") != std::string::npos,
          "I9 the reader hands the text over before its chain sees a line, and nothing when there's no file");
    const size_t now = player.find("void PlayNow("), end = player.find("\n}\n", now);
    Check(now != std::string::npos && player.substr(now, end - now).find("Sleep(") == std::string::npos, "I6 no play holds up the next (PlayNow never sleeps)");
    Check(player.substr(now, end - now).find("handlevels::Gain(lift) * volume * game") != std::string::npos && player.find("g_gameGain.store(handlevels::GameGain(v)") != std::string::npos,
          "I9 the game's own sound volume goes on every sound of the mod's");
    const size_t made = player.find("    setup.made = [] {");
    Check(made != std::string::npos && player.substr(made, player.find("};", made) - made).find("lock") == std::string::npos,
          "I9 the maker's thread, below normal priority, never holds the lock a frame takes to play a sound");
    std::string named;
    for (size_t at = skin.find("gamesounds"); at != std::string::npos; at = skin.find("gamesounds", at + 1)) {
        const size_t line = skin.rfind('\n', at) + 1;
        const std::string before = skin.substr(line, at - line);
        if (before.find("//") == std::string::npos)
            named += " line " + std::to_string(std::count(skin.begin(), skin.begin() + static_cast<std::ptrdiff_t>(at), '\n') + 1);
    }
    Check(named.empty(), "I9 no line of the log sends a player after gamesounds.exe or its log (src/skin.cpp)%s", named.c_str());
    const size_t have = player.find("bool Have(const char* name) { return soundmake::Known(name) ||");
    Check(have != std::string::npos, "I7 Have asks the maker's memory first: no file looked for for a clip of the table's");
}

// ---- the long parts, side by side ----
constexpr const wchar_t* kParts[] = {L"kept", L"inside", L"places", L"starts", L"damaged"};  // (the longest first; all but the last need the game's files)
constexpr size_t kAtOnce = 4;                                                                // (as many as tools\gate.ps1 runs at most)

// Each part's rows printed whole as it ends, its counts added to this program's. They end with this one, however it ends (the job).
void Parts(const std::vector<std::wstring>& parts, const std::wstring& self, bool keep) {
    const HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit{};
    limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit, sizeof(limit));
    struct Running {
        std::wstring part, file;
        HANDLE process;
        DWORD id;
    };
    std::vector<Running> running;
    size_t next = 0;
    while (next < parts.size() || !running.empty()) {
        while (next < parts.size() && running.size() < kAtOnce) {
            const std::wstring& part = parts[next++];
            const std::wstring file = g_work + L"\\part_" + part + L".txt";
            SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
            const HANDLE out = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, 0, nullptr);
            std::wstring command = L"\"" + self + L"\" --part " + part + (keep ? L" --keep" : L"");
            for (const auto& [word, folder] : {std::pair(L" --game \"", g_game), std::pair(L" --sounds \"", g_sounds)})
                if (!folder.empty())
                    command += word + folder + (folder.back() == L'\\' ? L"\\\"" : L"\"");  // (a last backslash doubled: alone it would take the quote with it)
            STARTUPINFOW si{};
            si.cb = sizeof(si), si.dwFlags = STARTF_USESTDHANDLES, si.hStdOutput = si.hStdError = out;
            PROCESS_INFORMATION pi{};
            const bool began = out != INVALID_HANDLE_VALUE && CreateProcessW(self.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED | CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
            if (out != INVALID_HANDLE_VALUE)
                CloseHandle(out);
            if (!began) {
                Check(false, "the part \"%ls\" didn't begin (error %lu)", part.c_str(), GetLastError());
                continue;
            }
            if (!AssignProcessToJobObject(job, pi.hProcess))
                printf("     the part \"%ls\" isn't tied to this program: stopped early, it would run on (error %lu)\n", part.c_str(), GetLastError());
            ResumeThread(pi.hThread);
            CloseHandle(pi.hThread);
            running.push_back({part, file, pi.hProcess, pi.dwProcessId});
        }
        if (running.empty())
            continue;
        std::vector<HANDLE> all;
        for (const Running& r : running)
            all.push_back(r.process);
        const size_t at = WaitForMultipleObjects(static_cast<DWORD>(all.size()), all.data(), FALSE, INFINITE) - WAIT_OBJECT_0;
        if (at >= running.size()) {
            Check(false, "waiting for the parts failed (error %lu)", GetLastError());
            break;
        }
        const Running r = running[at];
        running.erase(running.begin() + static_cast<std::ptrdiff_t>(at));
        DWORD code = 0;
        GetExitCodeProcess(r.process, &code);
        CloseHandle(r.process);
        const std::string text = Text(r.file);
        const size_t last = text.rfind("\nPART ");
        int checks = 0, failed = 0, skipped = 0;
        const bool counted = last != std::string::npos && sscanf_s(text.c_str() + last, "\nPART %d checks, %d failed, %d skipped", &checks, &failed, &skipped) == 3;
        fputs(counted ? text.substr(0, last + 1).c_str() : text.c_str(), stdout);
        g_checks += checks, g_failed += failed, g_skipped += skipped;
        if (!counted || !checks || code != (failed ? 1u : 0u))
            Check(false, "the part \"%ls\" ended without its count (exit %08lX)", r.part.c_str(), code);
        std::error_code e;
        if (!keep)
            fs::remove_all(g_build + L"\\soundsinsidetest_work_" + std::to_wstring(r.id), e);  // (a part that died left its own)
    }
    CloseHandle(job);
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IOFBF, 1 << 16);
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    g_build = self;
    g_build.resize(g_build.find_last_of(L'\\'));
    bool keep = false;
    std::wstring part;  // this process is one of Parts'
    fs::path game;
    for (int i = 1; i < argc; ++i) {
        const std::wstring a = argv[i];
        if (a == L"--game" && i + 1 < argc)
            game = argv[++i];
        else if (a == L"--sounds" && i + 1 < argc)
            g_sounds = argv[++i];
        else if (a == L"--keep")
            keep = true;
        else if (a == L"--part" && i + 1 < argc)
            part = argv[++i];
    }
    std::string how;
    if (game.empty())
        game = findGame(how);
    g_game = game.wstring();
    if (g_sounds.empty())  // (the project's own build folder, from a worktree's; else this one's)
        for (const wchar_t* f : {L"\\..\\..\\..\\..\\build\\sounds", L"\\sounds"})
            if (g_sounds.empty() && GetFileAttributesW((g_build + f + L"\\bolt.wav").c_str()) != INVALID_FILE_ATTRIBUTES)
                g_sounds = soundsdir::Full(g_build + f);
    g_work = g_build + L"\\soundsinsidetest_work_" + std::to_wstring(GetCurrentProcessId());
    Folder(g_work);
    SetEnvironmentVariableW(L"LOCALAPPDATA", (g_work + L"\\user").c_str());  // (this process's alone: a piece kept in the PC's own isn't seen)
    if (part.empty()) {
        Addresses();
        Waits();
    }
    const bool real = RealGame();
    if (!part.empty()) {
        if (part == L"damaged")
            Damaged();
        else if (real)
            Keeping(g_game, part);
    } else if (real) {
        Real();
        MadeUp();
        Faults(g_game);
        Order(g_game);
    } else {
        Skip("I1 I3 I5 I6 I7 I8: Battlefield 3's own files weren't found (--game <folder>)");
    }
    if (part.empty()) {
        Words(g_game);
        std::vector<std::wstring> parts;
        for (const wchar_t* p : kParts)
            if (real || !wcscmp(p, L"damaged"))
                parts.push_back(p);
        Parts(parts, self, keep);
    }
    if (!keep) {
        for (int i = 0; i < 100 && soundmake::Inside() && soundmake::PartsMaking(); ++i)
            Sleep(100);
        std::error_code e;
        fs::remove_all(g_work, e);
    }
    printf("%s%d checks, %d failed, %d skipped\n", part.empty() ? "" : "PART ", g_checks, g_failed, g_skipped);
    fflush(stdout);
    return g_failed ? 1 : 0;
}
