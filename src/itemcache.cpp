// The kit's items saved and made again from run to run (itemcache.h).
#include "itemcache.h"

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <cwchar>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "config.h"
#include "gunhost.h"
#include "gunhostdisk.h"
#include "log.h"
#include "shadercode.h"
#include "shaders.h"

namespace {

constexpr uint64_t kMostBytes = 1ull << 30;       // all the saves together: past it the ones written longest ago go
constexpr int kMostSaves = 4;                      // of one item in a run (a gun whose draws come and go: never written at every put-away)
constexpr unsigned long long kAgainMs = 10000;    // a save let go of since (idle, lyinghost 0) read again no sooner than this after the last time

struct Job {
    std::string name;
    bool save = false;
    uint32_t kind = 0;
    gunhost::Tag tag;
};
struct Entry {
    enum { kAsked, kNone, kHave } state = kAsked;
    gunhost::Tag tag;
    uint32_t kind = 0;
    gunhost::Mark mark;
    bool haveMark = false;
    unsigned long long keptAt = 0;  // the kind's newest note when it was last looked at for a save: nothing new since, nothing to look at
    unsigned long long readAt = 0;
    int saves = 0;  // this run
    bool asked = false;  // Take asked for it: a read queued or under way while kAsked
};

std::wstring g_folder;  // empty: off
std::mutex g_mutex;     // everything below but the atomics; never held through a read, a write or a call of gunhost's
std::condition_variable g_wake;
std::deque<Job> g_jobs;
std::unordered_map<std::string, Entry> g_entries;
std::shared_ptr<gunhost::Save> g_save;  // the one under way, for the present's thread
ID3D11Device* g_device = nullptr;       // the game's (referenced)
std::atomic<bool> g_started{false};
const std::atomic<bool> g_stop{false};
std::atomic<bool> g_on{true};  // weapon.txt "saveditems"

std::wstring PathOf(const std::string& name) {
    std::wstring path = g_folder;
    for (const char c : name)
        path += (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ? static_cast<wchar_t>(c) : L'_';
    return path + L".item";
}

bool CodeOf(ID3D11VertexShader* s, std::vector<uint8_t>& out) {
    return shadercode::Get(shaders::ChecksumOfVs(s), out);
}
bool CodeOf(ID3D11PixelShader* s, std::vector<uint8_t>& out) {
    return shadercode::Get(shaders::ChecksumOf(s), out);
}

// The saves written longest ago deleted till what's left is under kMostBytes. Only this folder's own .item files.
void Trim() {
    struct Found {
        std::wstring path;
        ULARGE_INTEGER at;
        uint64_t size;
    };
    std::vector<Found> found;
    uint64_t total = 0;
    WIN32_FIND_DATAW d{};
    const HANDLE find = FindFirstFileW((g_folder + L"*.item").c_str(), &d);
    if (find == INVALID_HANDLE_VALUE)
        return;
    do {
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;
        const uint64_t size = static_cast<uint64_t>(d.nFileSizeHigh) << 32 | d.nFileSizeLow;
        found.push_back({g_folder + d.cFileName, {{d.ftLastWriteTime.dwLowDateTime, d.ftLastWriteTime.dwHighDateTime}}, size});
        total += size;
    } while (FindNextFileW(find, &d));
    FindClose(find);
    std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.at.QuadPart < b.at.QuadPart; });
    for (const Found& f : found) {
        if (total <= kMostBytes)
            break;
        if (DeleteFileW(f.path.c_str()))
            total -= f.size;
    }
}

void DoLoad(const Job& job, ID3D11Device* device) {
    gunhost::Loaded loaded;
    const char* why = "";
    const unsigned long long began = GetTickCount64();
    const std::wstring path = PathOf(job.name);
    const bool there = GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
    bool ok = there && gunhost::Load(device, path.c_str(), GetTickCount64(), loaded, why);
    if (ok && job.name != loaded.tag.name)  // (two names one file name: the other's)
        ok = false, why = "another item's";
    gunhost::KindInfo info;
    if (ok)
        gunhost::Info(loaded.kind, info);
    if (ok)
        Log("Items: %s made again from its save: %d draws, %.1f MB, its body %u indices, in %llu ms", job.name.c_str(), loaded.draws, loaded.bytes / 1048576.0,
            loaded.kind, GetTickCount64() - began);
    else
        Log("Items: %s has no save to show (%s): it shows from the first time it's put away", job.name.c_str(), there ? why : "never put away yet");
    std::lock_guard lock(g_mutex);
    Entry& e = g_entries[job.name];
    e.state = ok ? Entry::kHave : Entry::kNone;
    e.readAt = GetTickCount64();
    if (ok) {
        e.tag = loaded.tag, e.kind = loaded.kind, e.mark = loaded.mark;
        e.haveMark = true;
        e.keptAt = info.keptAt;
    }
}

void DoSave(const Job& job) {
    gunhost::KindInfo info;
    if (!gunhost::Info(job.kind, info))
        return;
    {
        std::lock_guard lock(g_mutex);
        Entry& e = g_entries[job.name];
        if (e.kind == job.kind && e.keptAt == info.keptAt)
            return;  // (not drawn by the game since)
        e.keptAt = info.keptAt;
    }
    gunhost::Codes codes;
    codes.vs = [](ID3D11VertexShader* s, std::vector<uint8_t>& out) { return CodeOf(s, out); };
    codes.ps = [](ID3D11PixelShader* s, std::vector<uint8_t>& out) { return CodeOf(s, out); };
    const char* why = "";
    LARGE_INTEGER frequency, from, to;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&from);
    std::shared_ptr<gunhost::Save> save = gunhost::BeginSave(job.kind, codes, job.tag, why);
    QueryPerformanceCounter(&to);
    const double heldMs = static_cast<double>(to.QuadPart - from.QuadPart) * 1000.0 / static_cast<double>(frequency.QuadPart);
    if (!save) {
        Log("Items: %s not saved: %s", job.name.c_str(), why);
        return;
    }
    const gunhost::Mark mark = gunhost::MarkOf(*save);
    {
        std::lock_guard lock(g_mutex);
        const Entry& e = g_entries[job.name];
        // (Once a run whatever it is, unless its textures have got smaller: one put away half through a reload is put right the next time played.)
        const bool first = e.saves == 0 && mark.textures >= e.mark.textures;
        if (e.saves >= kMostSaves || (e.haveMark && e.kind == job.kind && !first && !gunhost::Better(e.mark, mark)))
            return;
        g_save = save;
    }
    const unsigned long long began = GetTickCount64();
    const bool ok = gunhost::WriteSave(*save, PathOf(job.name).c_str(), g_stop, why);
    if (!ok) {
        Log("Items: %s not saved: %s", job.name.c_str(), why);
        return;
    }
    Log("Items: %s saved for the next run: %d colour and %d depth draws, %.1f MB of textures, %d live draws left out, in %llu ms (its draws held %.1f ms)", job.name.c_str(), info.colour,
        info.depth, mark.textures / 1048576.0, gunhost::LeftOut(*save), GetTickCount64() - began, heldMs);
    {
        std::lock_guard lock(g_mutex);
        Entry& e = g_entries[job.name];
        e.state = Entry::kHave;
        e.tag = job.tag, e.kind = job.kind, e.mark = mark;
        e.haveMark = true;
        ++e.saves;
    }
    Trim();
}

void Work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    for (;;) {
        Job job;
        ID3D11Device* device = nullptr;
        {
            std::unique_lock lock(g_mutex);
            g_wake.wait(lock, [] { return g_device && !g_jobs.empty(); });
            // (What's to be shown before what's to be saved.)
            auto it = std::find_if(g_jobs.begin(), g_jobs.end(), [](const Job& j) { return !j.save; });
            if (it == g_jobs.end())
                it = g_jobs.begin();
            job = *it;
            g_jobs.erase(it);
            device = g_device;
            device->AddRef();
        }
        if (job.save)
            DoSave(job);
        else
            DoLoad(job, device);
        device->Release();
    }
}

void Ask(Job&& job) {  // under g_mutex
    g_jobs.push_back(std::move(job));
    if (!g_started.exchange(true))
        std::thread(Work).detach();
    g_wake.notify_one();
}

}  // namespace

namespace itemcache {

void Install() {
    if (!config::Get().togetherSavedItems || !config::Get().togetherHolsters)
        return;
    wchar_t path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&Install), &self);
    if (!GetModuleFileNameW(self, path, MAX_PATH))
        return;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash)
        return;
    slash[1] = 0;
    const std::wstring folder = std::wstring(path) + L"items\\";
    if (!CreateDirectoryW(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
        Log("Items: no folder for the saves could be made (%lu): the kit's items show from the first time each is put away", GetLastError());
        return;
    }
    g_folder = folder;
    shadercode::Open(folder.c_str());
}

void OnPresent(IDXGISwapChain* swap) {
    if (g_folder.empty() || !swap)
        return;
    std::shared_ptr<gunhost::Save> save;
    {
        std::lock_guard lock(g_mutex);
        if (!g_device) {
            if (FAILED(swap->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&g_device))))
                g_device = nullptr;
            g_wake.notify_one();
        }
        save = g_save;
    }
    if (!save)
        return;
    ID3D11DeviceContext* immediate = nullptr;
    g_device->GetImmediateContext(&immediate);
    if (!immediate)
        return;
    if (!gunhost::StepSave(immediate, *save)) {
        std::lock_guard lock(g_mutex);
        if (g_save == save)
            g_save.reset();
    }
    immediate->Release();
}

void SetOn(bool on) {
    if (g_on.exchange(on) != on)
        Log("Items: the saves %s", on ? "read and written again" : "neither read nor written (saveditems 0)");
}

void PutAway(uint32_t kind, const char* name, int place, const float* palm) {
    if (g_folder.empty() || !g_on.load(std::memory_order_relaxed) || !kind || !name || !name[0] || std::strlen(name) >= sizeof(gunhost::Tag::name))
        return;
    Job job;
    job.name = name;
    job.save = true;
    job.kind = kind;
    std::memcpy(job.tag.name, name, std::strlen(name));
    job.tag.place = place;
    std::memcpy(job.tag.palm, palm, sizeof(job.tag.palm));
    std::lock_guard lock(g_mutex);
    for (const Job& j : g_jobs)
        if (j.save && j.name == job.name)
            return;
    Ask(std::move(job));
}

bool Reading() {
    if (g_folder.empty())
        return false;
    std::lock_guard lock(g_mutex);
    return std::any_of(g_entries.begin(), g_entries.end(), [](const auto& e) { return e.second.state == Entry::kAsked && e.second.asked; });
}

bool Take(const char* name, Item& out) {
    if (g_folder.empty() || !g_on.load(std::memory_order_relaxed) || !name || !name[0] || std::strlen(name) >= sizeof(gunhost::Tag::name))
        return false;
    const unsigned long long now = GetTickCount64();
    uint32_t kind = 0;
    {
        std::lock_guard lock(g_mutex);
        const auto it = g_entries.find(name);
        if (it == g_entries.end()) {
            g_entries[name].asked = true;
            Job job;
            job.name = name;
            Ask(std::move(job));
            return false;
        }
        const Entry& e = it->second;
        if (e.state != Entry::kHave)
            return false;
        kind = e.kind;
        out.kind = e.kind;
        out.place = e.tag.place;
        std::memcpy(out.palm, e.tag.palm, sizeof(out.palm));
    }
    if (gunhost::Ready(kind, now))
        return true;
    std::lock_guard lock(g_mutex);
    Entry& e = g_entries[name];
    if (e.state == Entry::kHave && now - e.readAt > kAgainMs) {
        e.state = Entry::kAsked;
        e.asked = true;
        Job job;
        job.name = name;
        Ask(std::move(job));
    }
    return false;
}

}  // namespace itemcache
