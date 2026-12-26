#include "soundmake.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>

#include "gamefiles.h"
#include "handlevels.h"
#include "log.h"
#include "partsdir.h"
#include "soundaddr.h"
#include "soundkeep.h"
#include "soundsdir.h"
#include "soundtable.h"
#include "soundwords.h"
#include "xasclip.h"

namespace {

using gamefiles::Key;
using gamefiles::Place;

double Clock() {
    static const double s_perSecond = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / s_perSecond;
}

unsigned FreeAddressMb() {
    MEMORYSTATUSEX m{sizeof(m)};
    return GlobalMemoryStatusEx(&m) ? static_cast<unsigned>(m.ullAvailVirtual >> 20) : 0;
}

// work(it) run so that a fault inside it (a page that can't be read, a bad address) ends it and nothing else. False: it faulted.
bool Guarded(void (*work)(void*), void* it, DWORD& code) {
    __try {
        work(it);
        return true;
    } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

std::string Utf8(const std::wstring& w) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n > 0 ? n : 0), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

// "a, b, c and 4 more".
std::string Named(const std::vector<std::string>& names) {
    std::string out;
    const size_t shown = std::min<size_t>(names.size(), 8);
    for (size_t i = 0; i < shown; ++i)
        out += (i ? ", " : "") + names[i];
    if (names.size() > shown)
        out += " and " + std::to_string(names.size() - shown) + " more";
    return out;
}

const soundaddr::Wave* WaveAt(const std::string& name) {
    const auto* const end = std::end(soundaddr::kWaves);
    const auto* const at = std::lower_bound(std::begin(soundaddr::kWaves), end, name, [](const soundaddr::Wave& w, const std::string& n) { return n.compare(w.name) > 0; });
    return at != end && name == at->name ? at : nullptr;
}

constexpr uint8_t kComing = 0, kThere = 1, kNot = 2;

// What can go wrong, by the one thing the player can do about it.
enum class Why { kNone, kNoGame, kDamaged, kAnotherGame, kOurs };

const char* WhatToDo(Why why) {
    switch (why) {
    case Why::kNoGame:
    case Why::kDamaged:
        return "What to do: have the game's files checked (Steam: Battlefield 3, Properties, Installed Files, Verify integrity; the EA app: the game's Manage, Repair) "
               "and start the game again";
    default:
        return "What to do: send the report (Make a report.bat): it says what this copy of the game has instead";
    }
}

// The body's own small sounds, several takes each: the last of the shared ones.
bool IsCloth(const char* part) { return !std::strncmp(part, "rustle_", 7) || !std::strncmp(part, "sleeve_", 7) || !std::strncmp(part, "aim_", 4); }
// Whether a clip is one of the magazines', handles' and bolts' (made before the landings and the cloth).
bool IsReload(const char* part) {
    for (const char* w : {"mag_", "lever", "bolt", "notch", "pump", "shell_in", "port_in", "round_in", "lid_", "belt", "open", "close"})
        if (!std::strncmp(part, w, std::strlen(w)))
            return true;
    return false;
}

struct Root {
    std::wstring data;   // a folder with a cas.cat in it
    std::string label;   // ... as it's said
    std::map<uint32_t, std::shared_ptr<gamefiles::File>> cas;  // its open archives
};

// One take of one wave, and the clips cut from it.
struct Job {
    std::string wave;
    int take = 0;
    int chunk = -1;                  // its chunk in soundaddr::kChunks (-1: the wave isn't in the list)
    const soundaddr::Take* at = nullptr;
    std::vector<int> rows;
    bool done = false;
};

}  // namespace

namespace soundmake {

struct Maker::State {
    Setup setup;
    struct Clip {
        std::atomic<uint8_t> state{kComing};
        std::atomic<uint32_t> asked{0};      // when it was asked for (a count), 0 never
        std::shared_ptr<Bytes> pcm;          // written before state says kThere, never after
        double wave = handlevels::kSilenceDb;  // ... and its whole wave's loudest 50 ms, at the cuts' gain
        int from = -1;                       // which of `folders` it was read from (the maker's own; -1: made now)
        Why why = Why::kNone;                // the maker's own
        std::string reason;
    };
    std::unique_ptr<Clip[]> clips;
    int count = 0;
    std::atomic<uint32_t> asks{0};
    std::atomic<const char*> heldShape{nullptr};
    std::atomic<bool> stop{false}, partsOver{false};
    HANDLE thread = nullptr, wake = nullptr, through = nullptr;
    double began = 0.0, lastDone = 0.0;
    // The maker's thread's own.
    std::vector<Root> roots;
    bool expansions = false;                 // the expansions' catalogues looked through too
    std::vector<Key> keys;                   // wanted, sorted
    std::vector<std::vector<Place>> places;  // ... where each lies
    std::vector<Job> jobs;
    bool looked = false;                     // the catalogues looked through (LookAtTheGame), once a chunk is wanted
    std::wstring folders[2];                 // where an earlier start may have kept them: build\sounds, the Windows user's own
    soundkeep::List lists[2];
    std::string noGame;                      // why no catalogue can be read
    size_t temporary = 0;                    // bytes on the way
    bool firstSaid = false;
    int number = 0;                          // the wave it's at (a test's hook)
    // The pieces of the game's meshes.
    struct Piece {
        std::atomic<bool> there{false};
        std::vector<uint8_t> vertices, indices;
    } pieces[std::size(ownmag::kParts)];
    // What's said: under its own lock, never held while anything of the game's is read.
    mutable std::mutex sayMutex;
    Tally tally;
    std::string output, half;                // the device; the sentence's first half
    bool problem = false, saidHalf = false, saidWhole = false;

    // ---- the thread's small things ----
    // A line logged at a normal priority: the log's lock held by a thread kept waiting would hold up a frame that logs (scanthread.h).
    void Say(void (*to)(const char*), const char* format, ...) {
        char text[1800];
        va_list args;
        va_start(args, format);
        std::vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        const int priority = GetThreadPriority(GetCurrentThread());
        if (priority < THREAD_PRIORITY_NORMAL)
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
        if (to)
            to(text);
        if (priority < THREAD_PRIORITY_NORMAL)
            SetThreadPriority(GetCurrentThread(), priority);
    }
    static bool Low(void* me) {
        // (The disk waits for the game's own readings only while nobody waits for a clip and the work goes on: something finished in the last 5 s.)
        const State& s = *static_cast<State*>(me);
        return s.firstSaid && Clock() - s.lastDone < 5.0 && !s.Waited();
    }
    bool Waited() const {
        for (int i = 0; i < count; ++i)
            if (clips[i].asked.load(std::memory_order_relaxed) && clips[i].state.load(std::memory_order_relaxed) == kComing)
                return true;
        return false;
    }
    static void Read(void* me, uint32_t bytes) {
        State& s = *static_cast<State*>(me);
        {
            std::lock_guard lock(s.sayMutex);
            s.tally.read += bytes;
        }
        if (s.setup.onRead)
            s.setup.onRead(bytes);
    }
    gamefiles::Pace Pace() { return {&Low, &Read, this}; }
    void Temporary(size_t bytes) {
        temporary = bytes;
        std::lock_guard lock(sayMutex);
        tally.peak = std::max<uint64_t>(tally.peak, tally.held + temporary);
    }
    void There(int row, std::shared_ptr<Bytes> pcm, double wave, int from = -1) {
        Clip& c = clips[row];
        const size_t bytes = pcm->size();
        c.pcm = std::move(pcm);
        c.wave = wave;
        c.from = from;
        c.state.store(kThere, std::memory_order_release);
        std::lock_guard lock(sayMutex);
        tally.held += bytes;
        tally.peak = std::max<uint64_t>(tally.peak, tally.held + temporary);
        ++tally.ready;
        ++(from < 0 ? tally.made : tally.kept);
    }
    void Not(int row, Why why, const std::string& reason) {
        Clip& c = clips[row];
        if (c.state.load(std::memory_order_relaxed) != kComing)
            return;
        c.why = why;
        c.reason = reason;
        c.state.store(kNot, std::memory_order_release);
        std::lock_guard lock(sayMutex);
        ++tally.failed;
    }

    // ---- the catalogues ----
    // One more folder with a catalogue looked through for the wanted keys. False: it has none.
    bool Look(const std::wstring& data, const std::string& label) {
        gamefiles::File file;
        const DWORD error = file.Open(data + L"\\cas.cat");
        if (error) {
            if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
                Say(setup.log, "Sounds made here: %s\\cas.cat can't be opened (%s)", label.c_str(), soundsdir::ErrorWords(error).c_str());
            return false;
        }
        Temporary(gamefiles::limits::kPiece);
        const long long lines = gamefiles::ScanCatalogue(file, keys, places, static_cast<int>(roots.size()), Pace());
        Temporary(0);
        lastDone = Clock();
        if (lines < 0) {
            Say(setup.log, "Sounds made here: %s\\cas.cat isn't a catalogue of the game's (%llu bytes)", label.c_str(), file.Size());
            return false;
        }
        Root r;
        r.data = data, r.label = label;
        roots.push_back(std::move(r));
        return true;
    }
    void LookAtTheGame() {
        looked = true;
        // The patch first: where both name a chunk, its bytes are the same (the key is their SHA-1), and the patch's archive is the smaller.
        Look(setup.game + L"\\Update\\Patch\\Data", "Update\\Patch\\Data");
        Look(setup.game + L"\\Data", "Data");
        if (roots.empty())
            noGame = "the game's own sound files aren't in its folder (no Data\\cas.cat that can be read)";
    }
    // The expansions' own archives, when a chunk isn't to be had from the game's: once.
    bool LookAtTheExpansions() {
        if (expansions)
            return false;
        expansions = true;
        const size_t before = roots.size();
        WIN32_FIND_DATAW d{};
        const HANDLE h = FindFirstFileW((setup.game + L"\\Update\\Xpack*").c_str(), &d);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        do {
            if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && roots.size() < 16)
                Look(setup.game + L"\\Update\\" + d.cFileName + L"\\Data", "Update\\" + Utf8(d.cFileName) + "\\Data");
        } while (FindNextFileW(h, &d));
        FindClose(h);
        return roots.size() > before;
    }

    // A chunk's bytes, from the first place that has them whole. False, and why.
    bool Chunk(const Key& key, Bytes& out, Why& why, std::string& reason) {
        if (!looked)
            LookAtTheGame();
        const auto it = std::lower_bound(keys.begin(), keys.end(), key);
        if (it == keys.end() || !(*it == key)) {
            why = Why::kOurs, reason = "its place wasn't looked for";
            return false;
        }
        const size_t at = static_cast<size_t>(it - keys.begin());
        size_t tried = 0;
        std::string last;
        for (;;) {
            for (; tried < places[at].size(); ++tried) {
                const Place& p = places[at][tried];
                Root& root = roots[static_cast<size_t>(p.root)];
                char name[96];
                std::snprintf(name, sizeof(name), "%s\\cas_%02u.cas", root.label.c_str(), p.cas);
                if (p.cas < 1 || p.cas > gamefiles::limits::kCasNumber) {
                    last = std::string(root.label) + "\\cas.cat names archive " + std::to_string(p.cas);
                    continue;
                }
                std::shared_ptr<gamefiles::File>& cas = root.cas[p.cas];
                if (!cas)
                    cas = std::make_shared<gamefiles::File>();
                if (!cas->IsOpen())
                    if (const DWORD error = cas->Open(root.data + L"\\" + gamefiles::CasName(p.cas))) {
                        last = std::string(name) + " can't be opened (" + soundsdir::ErrorWords(error) + ")";
                        continue;
                    }
                const std::string no = gamefiles::ReadStored(*cas, p, key, out, Pace(), setup.checkSha);
                if (no.empty())
                    return true;
                last = std::string(name) + ": " + no;
            }
            if (!LookAtTheExpansions())
                break;
        }
        if (roots.empty())
            why = Why::kNoGame, reason = noGame;
        else if (tried)
            why = Why::kDamaged, reason = "the game's file is damaged or missing (" + last + ")";
        else
            why = Why::kAnotherGame, reason = "this copy of the game doesn't have it under the key the mod knows";
        return false;
    }

    // ---- kept from an earlier start, and for the next ----
    static uint64_t RecipeOf(int row, const Job& job) {
        const soundtable::Row& r = soundtable::At(row);
        soundkeep::Recipe recipe;
        recipe.Add(soundaddr::kChunks[job.chunk].key);
        for (int s = 0; s < job.at->segments; ++s)
            recipe.Add(soundaddr::kSegments[job.at->segment + s]);
        recipe.Add(r.from), recipe.Add(r.to), recipe.Add(r.pitch), recipe.Add(r.gainDb);
        return recipe.Sum();
    }
    void Kept(const Job& job) {
        for (int row : job.rows) {
            const std::string& name = soundtable::At(row).name;
            for (int f = 0; f < 2 && clips[row].state.load(std::memory_order_relaxed) == kComing; ++f) {
                const auto it = lists[f].find(name);
                if (it == lists[f].end() || it->second.recipe != RecipeOf(row, job))
                    continue;
                auto bytes = std::make_shared<Bytes>();
                if (soundkeep::ReadClip(folders[f], name, it->second, *bytes, Pace()))
                    There(row, std::move(bytes), it->second.wave / 100.0, f);
            }
        }
    }
    // All there: what the folder soundsdir.h picks hasn't got as it should be is written, one file at a time, the list last.
    void Save() {
        const soundsdir::Choice choice = soundsdir::Choose(setup.mod, setup.game);
        if (choice.folder.empty()) {
            Say(setup.line, "the mod's sounds can't be kept for the next start (%s): they're made anew at each one, which is all right", choice.why.c_str());
            return;
        }
        const int f = choice.user ? 1 : 0;
        const int swept = soundkeep::Sweep(choice.folder);
        const std::wstring mark = soundkeep::Suffix();
        soundkeep::List list;
        int written = 0, aside = 0, failed = 0;
        DWORD error = 0;
        const double began = Clock();
        for (const Job& job : jobs)
            for (int row : job.rows) {
                const Clip& c = clips[row];
                if (stop || failed >= 3)
                    break;
                if (c.state.load(std::memory_order_relaxed) != kThere)
                    continue;
                const std::string& name = soundtable::At(row).name;
                if (c.from != f) {
                    Bytes file(xasclip::kWavHead);
                    xasclip::WavHead(static_cast<uint32_t>(c.pcm->size()), file.data());
                    file.insert(file.end(), c.pcm->begin(), c.pcm->end());
                    const std::wstring to = soundsdir::ClipFile(choice.folder, name);
                    if (!soundkeep::Same(to, file)) {
                        // (One the last list knows is the mod's own of another version: nobody's to be kept.)
                        const auto was = lists[f].find(name);
                        if (Bytes old; was == lists[f].end() || !soundkeep::ReadClip(choice.folder, name, was->second, old, Pace())) {
                            const DWORD e = soundkeep::Aside(choice.folder, name, aside);
                            if (e) {  // (it stays where it is; the clip plays from memory all the same)
                                error = e, ++failed;
                                continue;
                            }
                        }
                        if (const DWORD e = soundsdir::WriteWhole(to, file.data(), file.size(), mark, false)) {
                            error = e, ++failed;
                            continue;
                        }
                        ++written;
                        Sleep(5);  // (the game loads its level meanwhile)
                    }
                }
                list[name] = {RecipeOf(row, job), static_cast<uint32_t>(c.pcm->size()), soundkeep::Crc32(c.pcm->data(), c.pcm->size()), static_cast<int>(std::lround(c.wave * 100.0))};
            }
        if (stop)
            return;
        if (soundkeep::Write(list) != soundkeep::Write(lists[f])) {
            const std::string text = soundkeep::Write(list);
            if (const DWORD e = soundsdir::WriteWhole(choice.folder + L"\\" + soundkeep::kList, text.data(), text.size(), mark, false))
                error = e, ++failed;
        }
        const std::wstring parts = partsdir::Beside(choice.folder);
        for (size_t i : missing) {
            std::string no;
            if (!pieces[i].there)
                continue;
            const Bytes file = ownmag::Pack(*ownmag::kParts[i], pieces[i].vertices, pieces[i].indices, no);
            const DWORD e = file.empty() ? ERROR_INVALID_DATA : soundsdir::MakeFolder(parts);
            if (e || soundsdir::WriteWhole(partsdir::File(parts, *ownmag::kParts[i]), file.data(), file.size(), mark, false))
                ++failed;
            else
                ++written;
        }
        {
            std::lock_guard lock(sayMutex);
            tally.written = written, tally.aside = aside;
        }
        if (written || aside || failed || swept)
            Say(setup.log, "Sounds made here: kept for the next start in %s: %d files written in %.1f s, %d of another version or your own moved to \"replaced\" there, %d half-written ones "
                           "of an earlier start removed%s%s", choice.why.c_str(), written, Clock() - began, aside, swept, failed ? "; some couldn't be written: " : "",
                failed ? soundsdir::ErrorWords(error).c_str() : "");
    }

    // ---- a wave ----
    void Wave(Job& job) {
        if (setup.onWave)
            setup.onWave(number);
        if (job.chunk >= 0)
            Kept(job);
        if (std::none_of(job.rows.begin(), job.rows.end(), [&](int row) { return clips[row].state.load(std::memory_order_relaxed) == kComing; }))
            return;
        Why why = Why::kOurs;
        std::string reason = "its wave isn't in the mod's list (src/soundaddr.h)";
        Bytes raw;
        xasclip::Sound sound;
        bool good = job.chunk >= 0 && Chunk(ChunkKey(job.chunk), raw, why, reason);
        if (good) {
            Temporary(raw.size());
            for (int s = 0; good && s < job.at->segments && s < xasclip::kMostSegments; ++s) {
                const std::string no = xasclip::Segment(raw, soundaddr::kSegments[job.at->segment + s], sound);
                if (!no.empty())
                    good = false, why = Why::kOurs, reason = "it can't be decoded (" + no + ")";
            }
            if (good && (sound.channels != 1 || sound.rate != 48000 || sound.pcm.empty()))
                good = false, why = Why::kOurs,
                reason = "it's a sound of " + std::to_string(sound.channels) + " channels at " + std::to_string(sound.rate) + " Hz, not one at 48000";
        }
        if (good) {
            Temporary(raw.size() + sound.pcm.size() * 2);
            raw = Bytes();
            const std::vector<double> wave = xasclip::ToMono(sound);
            const double loudest = handlevels::Measure(sound.pcm.data(), sound.pcm.size()).loudest - 11.8;  // (tools/gamesounds.cpp kFinalGainDb: the game's own loudness)
            Temporary(sound.pcm.size() * 2 + wave.size() * 8);
            sound.pcm = std::vector<int16_t>();
            for (int row : job.rows) {
                if (clips[row].state.load(std::memory_order_relaxed) != kComing)
                    continue;
                const soundtable::Row& r = soundtable::At(row);
                const std::vector<int16_t> cut = xasclip::Cut(wave, r.from, r.to, r.pitch, r.gainDb);
                if (cut.empty()) {
                    Not(row, Why::kOurs, "its cut lies past the wave's end");
                    continue;
                }
                auto bytes = std::make_shared<Bytes>(cut.size() * 2);
                std::memcpy(bytes->data(), cut.data(), bytes->size());
                There(row, std::move(bytes), loudest);
            }
        }
        if (!good)
            for (int row : job.rows)
                Not(row, why, reason);
        Temporary(0);
    }
    static Key ChunkKey(int chunk) {
        Key k;
        gamefiles::KeyFrom(soundaddr::kChunks[chunk].key, k);
        return k;
    }
    struct Work {
        State* s;
        Job* job;
        bool noMemory;
    };
    static void RunWave(void* it) {
        Work& w = *static_cast<Work*>(it);
        try {
            w.s->Wave(*w.job);
        } catch (const std::exception&) {  // (the game's address space used up)
            w.noMemory = true;
        }
    }

    // ---- which next ----
    // The lowest first: asked for (the longest ago), the gun's in the hands, the shared ones, magazines and handles, the rest.
    uint64_t Turn(const Job& job) const {
        uint64_t best = ~0ull;
        const char* const held = heldShape.load(std::memory_order_relaxed);
        for (int row : job.rows) {
            if (clips[row].state.load(std::memory_order_relaxed) != kComing)
                continue;
            const soundtable::Row& r = soundtable::At(row);
            const uint32_t asked = clips[row].asked.load(std::memory_order_relaxed);
            uint64_t turn = 5ull << 32;
            if (asked)
                turn = asked;
            else if (held && !std::strcmp(r.shape, held))
                turn = 1ull << 32;
            else if (!std::strcmp(r.shape, "generic") && !IsCloth(r.part))
                turn = 2ull << 32;
            else if (IsReload(r.part))
                turn = 3ull << 32;
            else if (!std::strcmp(r.shape, "loose"))
                turn = 4ull << 32;
            best = std::min(best, turn);
        }
        return best;
    }
    void MakeJobs() {
        std::map<std::pair<std::string, int>, size_t> at;
        for (int i = 0; i < count; ++i) {
            if (clips[i].state.load(std::memory_order_relaxed) != kComing)
                continue;
            const soundtable::Row& r = soundtable::At(i);
            const auto [it, isNew] = at.emplace(std::make_pair(r.wave, r.take), jobs.size());
            if (isNew) {
                Job job;
                job.wave = r.wave, job.take = r.take;
                const soundaddr::Wave* const w = WaveAt(r.wave);
                if (w && r.take >= 0 && r.take < w->takes) {
                    job.at = &soundaddr::kTakes[w->take + r.take];
                    job.chunk = job.at->chunk;
                    keys.push_back(ChunkKey(job.chunk));
                }
                jobs.push_back(std::move(job));
            }
            jobs[it->second].rows.push_back(i);
        }
    }
    // The first clips there: the shared ones' and the held gun's jobs are through.
    void FirstMaybe(uint64_t next) {
        if (firstSaid || next < 3ull << 32)
            return;
        firstSaid = true;
        double seconds = Clock() - began;
        int ready = 0;
        {
            std::lock_guard lock(sayMutex);
            tally.firstSeconds = seconds;
            ready = tally.ready;
        }
        Say(setup.line, "the mod's sounds: the first clips ready %.1f s after the start (%d: the shared ones and the gun's in hand); the rest follow, from your own copy of the game",
            seconds, ready);
    }

    // ---- the pieces of the game's meshes ----
    std::string Cut(const ownmag::Part& part, const soundaddr::Piece& piece, Piece& to) {
        const auto le32 = [](const Bytes& b, size_t at) { return b.size() >= 4 && at <= b.size() - 4 ? gamefiles::Le32(&b[at]) : 0u; };
        Why why = Why::kNone;
        std::string reason;
        Key set, chunk;
        Bytes raw, head, all;
        if (!gamefiles::KeyFrom(piece.set, set) || !gamefiles::KeyFrom(piece.chunk, chunk))
            return "its keys can't be read";
        if (!Chunk(set, raw, why, reason))
            return reason;
        if (const std::string no = gamefiles::Unblock(raw, head); !no.empty())
            return "its description: " + no;
        // (tools/gamesounds.cpp readMesh: the first LOD's place at 0x30; its sections' count +4 and place +8, its index and vertex bytes +0x48, +0x4C.)
        const size_t lod = le32(head, 0x30);
        if (!lod || head.size() < 0x68 || lod > head.size() - 0x68)
            return "no first LOD in its " + std::to_string(head.size()) + " bytes";
        const uint32_t sections = le32(head, lod + 4), sectionsAt = le32(head, lod + 8), indexBytes = le32(head, lod + 0x48), vertexBytes = le32(head, lod + 0x4C);
        if (sections != static_cast<uint32_t>(ownmag::kSections) || indexBytes != part.indexBytes || vertexBytes != part.vertexBytes)
            return std::to_string(sections) + " sections, " + std::to_string(vertexBytes) + " vertex and " + std::to_string(indexBytes) + " index bytes: another version of the game's";
        for (int s = 0; s < ownmag::kSections; ++s) {
            const size_t at = size_t(sectionsAt) + size_t(s) * 0x94;
            const ownmag::Section& want = part.section[s];
            if (at > head.size() || head.size() - at < 0x94 || le32(head, at + 0x14) * 3 != want.count || le32(head, at + 0x18) != want.start || le32(head, at + 0x1C) != want.vertexOffset ||
                le32(head, at + 0x20) != want.vertices || head[at + 0x24] != want.stride)
                return "its section " + std::to_string(s) + " isn't the one the mod knows: another version of the game's";
        }
        if (!Chunk(chunk, raw, why, reason))
            return reason;
        if (const std::string no = gamefiles::Unblock(raw, all); !no.empty())
            return "its vertices: " + no;
        if (all.size() < size_t(vertexBytes) + indexBytes)
            return "its " + std::to_string(all.size()) + " bytes are fewer than its vertices and indices take";
        Bytes vertices(all.begin(), all.begin() + static_cast<std::ptrdiff_t>(vertexBytes));
        Bytes indices(all.begin() + static_cast<std::ptrdiff_t>(vertexBytes), all.begin() + static_cast<std::ptrdiff_t>(size_t(vertexBytes) + indexBytes));
        if (std::string no; !ownmag::Check(part, vertices, indices, no))
            return no;
        to.vertices = std::move(vertices), to.indices = std::move(indices);
        to.there.store(true, std::memory_order_release);
        return "";
    }
    struct PieceWork {
        State* s;
        size_t which;
        const char* no;  // (a literal, or null: said through `said`)
        std::string* said;
    };
    static void RunPiece(void* it) {
        PieceWork& w = *static_cast<PieceWork*>(it);
        try {
            const ownmag::Part& part = *ownmag::kParts[w.which];
            for (const soundaddr::Piece& p : soundaddr::kPieces)
                if (!std::strcmp(p.name, part.name)) {
                    *w.said = w.s->Cut(part, p, w.s->pieces[w.which]);
                    w.no = w.said->empty() ? nullptr : "";
                    return;
                }
            w.no = "its mesh isn't in the mod's list (src/soundaddr.h)";
        } catch (const std::exception&) {
            w.no = "the game's memory is used up";
        }
    }
    std::vector<size_t> missing;  // the pieces to be cut
    void Pieces() {
        for (size_t i : missing) {
            if (stop)
                return;
            std::string said;
            PieceWork w{this, i, nullptr, &said};
            DWORD code = 0;
            const double at = Clock();
            if (!Guarded(&RunPiece, &w, code)) {
                said = "reading it faulted (" + Hex(code) + ")";
                w.no = "";
                std::lock_guard lock(sayMutex);
                ++tally.faults;
            }
            if (!w.no)
                Say(setup.log, "Parts: %s, a piece of the game's own meshes the mod draws, made here from your game's own files in %.0f ms", ownmag::kParts[i]->name, (Clock() - at) * 1000.0);
            else
                Say(setup.log, "Parts: %s, a piece of the game's own meshes the mod draws, couldn't be made: %s; its gun is as it was without it, tried again at the next start",
                    ownmag::kParts[i]->name, *w.no ? w.no : said.c_str());
        }
    }
    static std::string Hex(DWORD code) {
        char hex[16];
        std::snprintf(hex, sizeof(hex), "0x%08lX", static_cast<unsigned long>(code));
        return hex;
    }

    // ---- the sentence ----
    void MakeHalf() {
        const double seconds = Clock() - began;
        std::vector<std::string> names;
        std::map<std::string, int> reasons;
        Why why = Why::kNone;
        for (int i = 0; i < count; ++i)
            if (clips[i].state.load(std::memory_order_relaxed) == kNot) {
                names.push_back(soundtable::At(i).name);
                ++reasons[clips[i].reason];
                if (why == Why::kNone || static_cast<int>(clips[i].why) < static_cast<int>(why))
                    why = clips[i].why;
            }
        std::string most;
        int mostOf = 0;
        for (const auto& [reason, n] : reasons)
            if (n > mostOf)
                most = reason, mostOf = n;
        char text[1500];
        std::lock_guard lock(sayMutex);
        tally.seconds = seconds;
        problem = !names.empty();
        char how[160];
        if (!tally.kept)
            std::snprintf(how, sizeof(how), "made on this PC in %.1f s", seconds);
        else if (!tally.made)
            std::snprintf(how, sizeof(how), "kept from an earlier start, checked in %.1f s", seconds);
        else
            std::snprintf(how, sizeof(how), "%d kept from an earlier start, %d made on this PC, in %.1f s", tally.kept, tally.made, seconds);
        if (names.empty())
            std::snprintf(text, sizeof(text), "the mod's sounds: %d of %d ready (%s)", tally.ready, count, how);
        else
            std::snprintf(text, sizeof(text), "the mod's sounds: %d of %d ready (%s); %zu can't be made (%s): %s%s. %s; those are silent, this is tried again at every start",
                          tally.ready, count, how, names.size(), Named(names).c_str(), most.c_str(), reasons.size() > 1 ? ", and other reasons (the log has each)" : "", WhatToDo(why));
        half = text;
        tally.words = half;
    }
    // The sentence as soon as both halves are known; late: the first alone (the output still not known).
    void Sentence(bool late) {
        std::string text;
        bool warn = false;
        {
            std::lock_guard lock(sayMutex);
            if (half.empty() || saidWhole || (output.empty() && (!late || saidHalf)))
                return;
            if (output.empty())
                text = half + "; where they play isn't known yet (no sound of the game's own so far)", saidHalf = true;
            else if (problem)
                text = half + "; they play on " + output, saidWhole = true;
            else
                text = half + ", they play on " + output, saidWhole = true;
            warn = problem;
        }
        Say(warn ? setup.warn : setup.line, "%s", text.c_str());
    }

    // ---- the thread ----
    void Run() {
        const unsigned freeBefore = FreeAddressMb();
        for (size_t i = 0; i < std::size(ownmag::kParts); ++i)
            if (!partsdir::There(setup.mod + L"\\sounds", *ownmag::kParts[i]))
                missing.push_back(i);
        MakeJobs();
        for (size_t i : missing)
            for (const soundaddr::Piece& p : soundaddr::kPieces)
                if (Key set, chunk; !std::strcmp(p.name, ownmag::kParts[i]->name) && gamefiles::KeyFrom(p.set, set) && gamefiles::KeyFrom(p.chunk, chunk))
                    keys.push_back(set), keys.push_back(chunk);
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        places.resize(keys.size());
        noGame = "the game's own catalogue (Data\\cas.cat) can't be read";
        lastDone = Clock();
        if (setup.keep) {
            folders[0] = setup.mod + L"\\sounds", folders[1] = soundsdir::UserFolder();
            DWORD code = 0;
            Guarded([](void* me) {
                State& s = *static_cast<State*>(me);
                try {
                    for (int f = 0; f < 2; ++f)
                        s.lists[f] = soundkeep::ReadList(s.folders[f]);
                } catch (const std::exception&) {
                }
            }, this, code);
        }
        int faults = 0;
        while (!stop) {
            Job* next = nullptr;
            uint64_t turn = ~0ull;
            for (Job& job : jobs)
                if (!job.done)
                    if (const uint64_t t = Turn(job); t < turn)
                        turn = t, next = &job;
            FirstMaybe(turn);
            if (!next)
                break;
            next->done = true;
            if (faults >= 3) {  // (something is wrong that isn't one wave's)
                for (int row : next->rows)
                    Not(row, Why::kOurs, "the mod's reading of the game's files faulted three times and was stopped");
                continue;
            }
            Work work{this, next, false};
            DWORD code = 0;
            if (!Guarded(&RunWave, &work, code)) {
                ++faults;
                Say(setup.log, "Sounds made here: %s (take %d): reading it faulted (%s): its clips can't be made", next->wave.c_str(), next->take, Hex(code).c_str());
                for (int row : next->rows)
                    Not(row, Why::kOurs, "reading its wave faulted");
                std::lock_guard lock(sayMutex);
                ++tally.faults;
            } else if (work.noMemory) {
                for (int row : next->rows)
                    Not(row, Why::kOurs, "the game's memory was used up");
            }
            ++number;
            lastDone = Clock();
            if (setup.made)
                setup.made();
        }
        if (!stop)
            Pieces();
        roots.clear();  // (the archives closed)
        partsOver = true;
        if (stop) {
            SetEvent(through);
            return;
        }
        MakeHalf();
        Tally t;
        {
            std::lock_guard lock(sayMutex);
            t = tally;
        }
        Say(setup.log, "Sounds made here: %d made and %d kept from an earlier start, of %d, in %.1f s (the first after %.1f s), %.1f MB read; %.1f MB kept in memory, %.1f at the most; the "
                       "game's free address space %u MB before, %u after",
            t.made, t.kept, count, t.seconds, t.firstSeconds, static_cast<double>(t.read) / 1048576.0, static_cast<double>(t.held) / 1048576.0, static_cast<double>(t.peak) / 1048576.0, freeBefore,
            FreeAddressMb());
        for (int i = 0, said = 0; i < count && said < 24; ++i)
            if (clips[i].state.load(std::memory_order_relaxed) == kNot)
                ++said, Say(setup.log, "Sounds made here: %s can't be made: %s (%s, take %d)", soundtable::At(i).name.c_str(), clips[i].reason.c_str(), soundtable::At(i).wave.c_str(), soundtable::At(i).take);
        Sentence(false);
        SetEvent(through);
        if (setup.keep) {
            DWORD code = 0;
            if (!Guarded([](void* me) {
                    try {
                        static_cast<State*>(me)->Save();
                    } catch (const std::exception&) {
                    }
                }, this, code))
                Say(setup.log, "Sounds made here: keeping them for the next start faulted (%s): they play all the same", Hex(code).c_str());
        }
        {
            std::lock_guard lock(sayMutex);
            tally.saved = true;
        }
        // The output's name still to come (the game has played nothing yet): the first half alone after a while; the whole by OnOutput whenever it comes.
        const ULONGLONG until = GetTickCount64() + setup.outputWaitMs;
        for (;;) {
            {
                std::lock_guard lock(sayMutex);
                if (saidWhole)
                    return;
            }
            const ULONGLONG now = GetTickCount64();
            if (stop || now >= until)
                break;
            WaitForSingleObject(wake, static_cast<DWORD>(std::min<ULONGLONG>(until - now, 1000)));
        }
        if (!stop)
            Sentence(true);
    }
    static DWORD WINAPI Thread(LPVOID me) {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);  // (never the background mode: its disk readings can wait for seconds)
        static_cast<State*>(me)->Run();
        return 0;
    }
};

Maker::Maker() : s_(new State) {
    s_->count = soundtable::Count();
    s_->clips.reset(new State::Clip[static_cast<size_t>(s_->count)]);
    s_->tally.clips = s_->count;
    s_->wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    s_->through = CreateEventW(nullptr, TRUE, FALSE, nullptr);
}
Maker::~Maker() {
    Stop();
    CloseHandle(s_->wake);
    CloseHandle(s_->through);
}
void Maker::Begin(const Setup& setup) {
    if (s_->thread)
        return;
    s_->setup = setup;
    s_->began = Clock();
    s_->thread = CreateThread(nullptr, 0, &State::Thread, s_.get(), 0, nullptr);
    if (!s_->thread) {
        for (int i = 0; i < s_->count; ++i)
            s_->Not(i, Why::kOurs, "Windows gave the mod no thread to make it on");
        s_->partsOver = true;
        s_->MakeHalf();
        SetEvent(s_->through);
    }
}
void Maker::Stop() {
    s_->stop = true;
    SetEvent(s_->wake);
    if (s_->thread) {
        WaitForSingleObject(s_->thread, INFINITE);
        CloseHandle(s_->thread);
        s_->thread = nullptr;
    }
}
bool Maker::Wait(unsigned ms) { return WaitForSingleObject(s_->through, ms) == WAIT_OBJECT_0; }
bool Maker::Known(const char* name) const {
    const int i = soundtable::Find(name);
    return i >= 0 && s_->clips[i].state.load(std::memory_order_acquire) != kNot;
}
bool Maker::Ready(const char* name) const {
    const int i = soundtable::Find(name);
    return i >= 0 && s_->clips[i].state.load(std::memory_order_acquire) == kThere;
}
void Maker::Ask(const char* name) {
    const int i = soundtable::Find(name);
    if (i < 0 || s_->clips[i].state.load(std::memory_order_acquire) != kComing)
        return;
    uint32_t none = 0;
    if (!s_->clips[i].asked.load(std::memory_order_relaxed))
        s_->clips[i].asked.compare_exchange_strong(none, s_->asks.fetch_add(1, std::memory_order_relaxed) + 1);
}
std::shared_ptr<Bytes> Maker::Get(const char* name) const {
    const int i = soundtable::Find(name);
    return i >= 0 && s_->clips[i].state.load(std::memory_order_acquire) == kThere ? s_->clips[i].pcm : nullptr;
}
double Maker::Loudest(const char* name) const {
    const int i = soundtable::Find(name);
    if (i < 0)
        return handlevels::kNoCeiling;
    // (A sound that is no gun's own, "take" or the M416's "bolt": its own wave alone. A borrowed one: the waves of the gun it's lent to, its own only while
    // that gun has none there.)
    const soundtable::Row& mine = soundtable::At(i);
    const bool generic = !std::strcmp(mine.shape, "generic");
    double most = handlevels::kSilenceDb, lent = handlevels::kSilenceDb;
    for (int k = 0; k < s_->count; ++k) {
        const soundtable::Row& r = soundtable::At(k);
        if (!std::strcmp(r.shape, mine.shape) && (!generic || r.wave == mine.wave) && s_->clips[k].state.load(std::memory_order_acquire) == kThere)
            (r.borrowed && !generic ? lent : most) = std::max(r.borrowed && !generic ? lent : most, s_->clips[k].wave);
    }
    if (most <= handlevels::kSilenceDb)
        most = lent;
    return most > handlevels::kSilenceDb ? most : handlevels::kNoCeiling;
}
void Maker::HeldGun(const char* shape) {
    if (s_->heldShape.load(std::memory_order_relaxed) != shape)
        s_->heldShape.store(shape, std::memory_order_relaxed);
}
bool Maker::Part(const ownmag::Part& part, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices, std::string& said) const {
    for (size_t i = 0; i < std::size(ownmag::kParts); ++i)
        if (ownmag::kParts[i] == &part || !std::strcmp(ownmag::kParts[i]->name, part.name)) {
            const State::Piece& p = s_->pieces[i];
            if (!p.there.load(std::memory_order_acquire))
                return false;
            vertices = p.vertices, indices = p.indices;
            said = std::string(part.name) + ", made in this start from the game's own files";
            return true;
        }
    return false;
}
bool Maker::PartsMaking() const { return !s_->partsOver.load(); }
void Maker::OnOutput(const char* device) {
    {
        std::lock_guard lock(s_->sayMutex);
        s_->output = device ? device : "";
    }
    s_->Sentence(false);
    SetEvent(s_->wake);
}
Tally Maker::Now() const {
    std::lock_guard lock(s_->sayMutex);
    return s_->tally;
}

// ---- The mod's one ----
namespace {

std::atomic<Maker*> g_maker{nullptr};

}  // namespace

void Begin(const Setup& setup) {
    if (g_maker.load())
        return;
    Maker* const maker = new Maker;  // (never destroyed: the game's end takes its thread)
    maker->Begin(setup);
    g_maker.store(maker);
}
bool Inside() { return g_maker.load(std::memory_order_acquire) != nullptr; }
bool Known(const char* name) {
    const Maker* const m = g_maker.load(std::memory_order_acquire);
    return m && m->Known(name);
}
bool Ready(const char* name) {
    const Maker* const m = g_maker.load(std::memory_order_acquire);
    return m && m->Ready(name);
}
void Ask(const char* name) {
    if (Maker* const m = g_maker.load(std::memory_order_acquire))
        m->Ask(name);
}
std::shared_ptr<Bytes> Get(const char* name) {
    const Maker* const m = g_maker.load(std::memory_order_acquire);
    return m ? m->Get(name) : nullptr;
}
double Loudest(const char* name) {
    const Maker* const m = g_maker.load(std::memory_order_acquire);
    return m ? m->Loudest(name) : handlevels::kNoCeiling;
}
void HeldGun(const char* shape) {
    if (Maker* const m = g_maker.load(std::memory_order_relaxed))
        m->HeldGun(shape);
}
bool Part(const ownmag::Part& part, std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices, std::string& said) {
    const Maker* const m = g_maker.load(std::memory_order_acquire);
    return m && m->Part(part, vertices, indices, said);
}
bool PartsMaking() {
    const Maker* const m = g_maker.load(std::memory_order_acquire);
    return m && m->PartsMaking();
}
void OnOutput(const char* device) {
    if (Maker* const m = g_maker.load(std::memory_order_acquire))
        m->OnOutput(device);
}
int Count() {
    const Maker* const m = g_maker.load(std::memory_order_acquire);
    return m ? m->Now().ready : 0;
}
void ReadWords(char* text) {
    static std::atomic<bool> s_said{false};
    bool there = false;
    soundwords::Lines(text, "soundsinside", true, [&](const char*) { there = true; });
    if (there && !s_said.exchange(true))
        Log("Sounds: weapon.txt soundsinside is a word no more: the sounds are made inside the mod, there's no other way");
}

}  // namespace soundmake
