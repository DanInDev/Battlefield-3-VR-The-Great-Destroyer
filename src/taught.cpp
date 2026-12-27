#include "taught.h"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "log.h"
#include "soundsdir.h"
#include "weaponwords.h"

namespace {

using taught::Sign;
using taught::kSigns;

constexpr const char* kNames[] = {
    "recenter", "walk", "turn", "hold_gun", "fire", "second_hand", "magazine_out", "fresh_magazine", "slide", "crouch", "stand", "prone", "jump", "sprint",
    "shoulders", "knife", "floor_gun", "menu", "gun_sign", "grenade", "launcher", "underbarrel", "scope_zoom", "light", "c4", "claymore", "designator", "mortar",
    "gas_mask", "mounted_gun", "jet_fire", "jet_flares", "jet_turn", "pod_zoom", "pod_fire", "tank_drive", "tank_turret", "tank_fire",
    "lift_lid", "ladder",
    "card_tank_drive", "card_tank_turret", "card_tank_fire", "card_tank_zoom", "card_tank_thermal", "card_tank_gun", "card_gun_hold", "card_gun_fire", "card_tank_boost", "bolt",
    "card_tank_sit_back", "card_tank_sit_in"};
static_assert(sizeof(kNames) / sizeof(kNames[0]) == kSigns);

enum : uint8_t { kNew, kOnce, kTaught };  // (kOnce: up its whole time once, not done)
constexpr int kMostTips = 96;             // the game's own (docs/research/prompt-words.md: 60 odd of the campaign's)

// One set: the file's, or "tips 2"'s own, which nothing keeps.
struct Set {
    std::atomic<uint8_t> sign[kSigns] = {};
    std::atomic<uint32_t> tip[kMostTips] = {};  // the ids' hashes, 0 the end
    void Clear() {
        for (auto& s : sign)
            s.store(kNew, std::memory_order_relaxed);
        for (auto& t : tip)
            t.store(0, std::memory_order_relaxed);
    }
};
Set g_kept, g_trial;
std::atomic<int> g_mode{1};
std::atomic<bool> g_read{false};

std::mutex g_mutex;               // the file's, from here
std::wstring g_folder;            // empty: none to write
bool g_opened = false;            // g_folder is chosen (a test's, or the user's)
bool g_asked = false;             // "tips again" has been done for the line that stands in weapon.txt
std::vector<std::string> g_tips;  // the game's tips' ids, as the file has them
std::vector<std::string> g_other; // lines this version doesn't know
std::atomic<bool> g_dirty{false};
std::atomic<int> g_writes{0};

uint32_t Hash(const char* id) {
    uint32_t h = 2166136261u;
    for (; *id; ++id)
        h = (h ^ static_cast<uint8_t>(*id)) * 16777619u;
    return h ? h : 1;
}
bool Has(const Set& set, uint32_t hash) {
    for (const auto& t : set.tip) {
        const uint32_t is = t.load(std::memory_order_acquire);
        if (is == hash)
            return true;
        if (!is)
            return false;
    }
    return false;
}
// Under g_mutex. False: there already, or no room.
bool Add(Set& set, uint32_t hash) {
    for (auto& t : set.tip) {
        const uint32_t is = t.load(std::memory_order_relaxed);
        if (is == hash)
            return false;
        if (!is) {
            t.store(hash, std::memory_order_release);
            return true;
        }
    }
    return false;
}

std::wstring File() { return g_folder.empty() ? std::wstring() : g_folder + L"\\taught.txt"; }

// Under g_mutex: the file into g_kept.
void ReadFileNow() {
    g_kept.Clear();
    g_tips.clear(), g_other.clear();
    g_asked = false;
    if (!g_opened) {
        g_folder = soundsdir::UserRoot();
        g_opened = true;
    }
    int signs = 0;
    std::string text;
    const HANDLE h = g_folder.empty() ? INVALID_HANDLE_VALUE
                                      : CreateFileW(File().c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        char part[4096];
        DWORD got = 0;
        while (text.size() < 65536 && ReadFile(h, part, sizeof(part), &got, nullptr) && got)
            text.append(part, got);
        CloseHandle(h);
    }
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        end = end == std::string::npos ? text.size() : end;
        std::string line = text.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.pop_back();
        if (line.empty() || line[0] == '#')
            continue;
        const size_t space = line.find(' ');
        const std::string word = line.substr(0, space), rest = space == std::string::npos ? std::string() : line.substr(space + 1);
        bool known = false;
        if (word == "taught" || word == "once") {
            for (int i = 0; i < kSigns && !known; ++i)
                if (rest == kNames[i])
                    g_kept.sign[i].store(word == "once" ? kOnce : kTaught, std::memory_order_relaxed), known = true, signs += word == "taught";
        } else if (word == "game" && !rest.empty()) {
            if (Add(g_kept, Hash(rest.c_str())))
                g_tips.push_back(rest);
            known = true;
        } else if (word == "again_done") {
            g_asked = known = true;
        }
        if (!known && g_other.size() < 256)
            g_other.push_back(line);
    }
    Log("Tips: %d of %d signs taught on this PC already, %u of the game's own tips (%s)", signs, kSigns, static_cast<unsigned>(g_tips.size()),
        h != INVALID_HANDLE_VALUE ? "%LOCALAPPDATA%\\BF3 VR\\taught.txt" : "no taught.txt yet");
    g_read.store(true, std::memory_order_release);
}
void ReadOnce() {
    if (g_read.load(std::memory_order_acquire))
        return;
    std::lock_guard lock(g_mutex);
    if (!g_read.load(std::memory_order_relaxed))
        ReadFileNow();
}

void WriteNow() {
    std::wstring folder;
    std::string text = "# BF3 VR: what this player has been shown, so that no tip comes twice. Delete this file (or put \"tips again\" into weapon.txt) to be shown all of it anew.\r\n";
    {
        std::lock_guard lock(g_mutex);
        if (!g_dirty.exchange(false))
            return;
        folder = g_folder;
        if (g_asked)
            text += "again_done\r\n";
        for (int i = 0; i < kSigns; ++i)
            if (const uint8_t s = g_kept.sign[i].load(std::memory_order_relaxed))
                text += std::string(s == kOnce ? "once " : "taught ") + kNames[i] + "\r\n";
        for (const std::string& t : g_tips)
            text += "game " + t + "\r\n";
        for (const std::string& t : g_other)
            text += t + "\r\n";
    }
    DWORD e = folder.empty() ? ERROR_PATH_NOT_FOUND : soundsdir::MakeFolder(folder);
    if (!e) {  // (whole or not at all: a part file moved into place)
        const std::wstring file = folder + L"\\taught.txt", part = file + L".part";
        const HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD wrote = 0;
        const bool ok = h != INVALID_HANDLE_VALUE && WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &wrote, nullptr) && wrote == text.size();
        e = ok ? 0 : GetLastError();
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
        if (!e && !MoveFileExW(part.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING))
            e = GetLastError();
        if (e)
            DeleteFileW(part.c_str());
    }
    static std::atomic<bool> s_said{false};
    if (e && !s_said.exchange(true))
        Log("Tips: what's been taught can't be kept (%%LOCALAPPDATA%%\\BF3 VR\\taught.txt: %s): for this run alone", soundsdir::ErrorWords(e).c_str());
}
DWORD WINAPI WriteWork(void*) {
    static std::mutex s_one;  // (one writer at a time: the last to run writes what's newest)
    {
        std::lock_guard one(s_one);
        WriteNow();
    }
    g_writes.fetch_sub(1);
    return 0;
}
void Write() {
    g_dirty.store(true);
    g_writes.fetch_add(1);
    if (!QueueUserWorkItem(WriteWork, nullptr, WT_EXECUTELONGFUNCTION))
        WriteWork(nullptr);
}

bool Real(Sign s) { return s < Sign::kCount; }

}  // namespace

namespace taught {

const char* Name(Sign s) { return Real(s) ? kNames[static_cast<int>(s)] : "?"; }
int Mode() { return g_mode.load(std::memory_order_relaxed); }

bool Show(Sign s) {
    const int mode = Mode();
    if (!Real(s) || !mode)
        return false;
    if (mode == 2)
        return g_trial.sign[static_cast<int>(s)].load(std::memory_order_relaxed) != kTaught;
    ReadOnce();
    return g_kept.sign[static_cast<int>(s)].load(std::memory_order_relaxed) != kTaught;
}

void Done(Sign s) {
    const int mode = Mode();
    if (!Real(s) || !mode)
        return;
    if (mode == 2) {
        g_trial.sign[static_cast<int>(s)].store(kTaught, std::memory_order_relaxed);
        return;
    }
    ReadOnce();
    if (g_kept.sign[static_cast<int>(s)].exchange(kTaught, std::memory_order_relaxed) != kTaught)
        Write();
}

void Missed(Sign s) {
    const int mode = Mode();
    if (!Real(s) || !mode)
        return;
    if (mode != 2)
        ReadOnce();
    std::atomic<uint8_t>& at = (mode == 2 ? g_trial : g_kept).sign[static_cast<int>(s)];
    const uint8_t was = at.load(std::memory_order_relaxed);
    if (was == kTaught)
        return;
    at.store(was == kNew ? kOnce : kTaught, std::memory_order_relaxed);
    if (mode != 2)
        Write();
}

bool Show(const char* id) {
    const int mode = Mode();
    if (!mode)
        return false;
    if (!id || !*id)
        return true;
    if (mode != 2)
        ReadOnce();
    return !Has(mode == 2 ? g_trial : g_kept, Hash(id));
}

void Done(const char* id) {
    const int mode = Mode();
    if (!mode || !id || !*id)
        return;
    if (mode != 2)
        ReadOnce();
    if (Has(mode == 2 ? g_trial : g_kept, Hash(id)))
        return;
    std::string name(id, strnlen(id, 96));
    for (char& c : name)
        if (static_cast<unsigned char>(c) <= ' ')
            c = '_';
    {
        std::lock_guard lock(g_mutex);
        if (!Add(mode == 2 ? g_trial : g_kept, Hash(id)) || mode == 2)
            return;
        g_tips.push_back(name);
    }
    Write();
}

void Forget() {
    if (Mode() == 2) {
        std::lock_guard lock(g_mutex);
        g_trial.Clear();
        return;
    }
    ReadOnce();
    {
        std::lock_guard lock(g_mutex);
        g_kept.Clear();
        g_tips.clear();
    }
    Log("Tips: all of them new again");
    Write();
}

void ReadWords(char* text) {
    int mode = 1;
    bool again = false;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        const char* at = line + std::strspn(line, " \t\r");
        if (std::strncmp(at, "tips", 4) == 0 && !weaponwords::WordChar(at[4])) {
            at += 4;
            while (*at == ' ' || *at == '\t')
                ++at;
            if (std::strncmp(at, "again", 5) == 0)
                again = true;
            else
                mode = *at == '0' ? 0 : *at == '2' ? 2 : 1;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    const int was = g_mode.load(std::memory_order_relaxed);
    if (mode == 2 && was != 2) {
        std::lock_guard lock(g_mutex);
        g_trial.Clear();
    }
    g_mode.store(mode, std::memory_order_relaxed);
    if (mode != was)
        Log("Tips: %s", mode == 0 ? "none at all (weapon.txt tips 0)" : mode == 2 ? "as if nothing had been taught, nothing kept (weapon.txt tips 2)" : "each till it's done once, then never again");
    if (mode != 1)
        return;
    ReadOnce();
    bool forget = false, change = false;
    {
        std::lock_guard lock(g_mutex);
        forget = again && !g_asked, change = again != g_asked;
        g_asked = again;
    }
    if (forget)
        Forget();
    else if (change)
        Write();
}

void Open(const wchar_t* folder) {
    Settle();
    std::lock_guard lock(g_mutex);
    g_opened = folder != nullptr;
    g_folder = folder ? folder : L"";
    g_dirty.store(false);
    ReadFileNow();
}

void Settle() {
    while (g_writes.load() > 0)
        Sleep(1);
}

}  // namespace taught
