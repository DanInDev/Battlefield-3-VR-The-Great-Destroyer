#include "shapemake.h"

#include <windows.h>

#include <d3d11.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>

#include "gunshape.h"
#include "log.h"
#include "shapecut.h"

namespace shapemake {

std::atomic<uint64_t> g_wantDraw{0};
std::atomic<bool> g_frameWork{false};

namespace {

using shaperecipes::Draw;
using shaperecipes::Recipe;

using MapFn = HRESULT(STDMETHODCALLTYPE*)(ID3D11DeviceContext*, ID3D11Resource*, UINT, D3D11_MAP, UINT, D3D11_MAPPED_SUBRESOURCE*);
using UnmapFn = void(STDMETHODCALLTYPE*)(ID3D11DeviceContext*, ID3D11Resource*, UINT);

ULONGLONG g_settle = 1500;      // ms after the gun's first asked for before its mesh is taken: its raise is over
ULONGLONG g_drawWait = 20000;   // ms of the gun held for its draw to come, as known and at rest
ULONGLONG g_retry = 60000;      // ms before a gun whose draw didn't come so is waited for again
constexpr ULONGLONG kAskEvery = 3000;  // ms between two asks for the gun in hand while it has no shape
std::wstring g_toolGuns;  // tools: set before anything runs
std::mutex g_lineMutex;
std::string g_lastLine;
int g_lines = 0;
constexpr ULONGLONG kMapWait = 2000;    // ms for the graphics card to hand a copy back
constexpr size_t kPaletteMost = 16384;  // bytes of a palette kept (the game's uploads are 4096)

// kLater: its draw didn't come as known while it was held, or it was put away first; nothing was read back, and it may be wanted again.
enum class State { kQueued, kLater, kTried, kMade, kTaken };
enum class Step { kDraw, kCopy, kMap, kWorking };
enum class End { kAway, kWaited, kFailed };  // how a job ends without a shape: the gun put away; its draw waited for in vain; something failed

struct Known {
    State state = State::kQueued;
    ULONGLONG again = 0;  // kLater: not before this
    bool said = false;    // its line about the wait has been logged: once a launch
};

struct Job {
    const Recipe* recipe = nullptr;
    Step step = Step::kDraw;
    int draw = 0;             // which of the recipe's draws is next
    ULONGLONG asked = 0;      // when it was wanted
    ULONGLONG since = 0;      // when this step began
    ULONGLONG started = 0;    // when its first draw was taken
    int wrong = 0;            // draws of its counts that weren't its mesh
    int unrest = 0;           // draws of its mesh with a kept bone not where it is at rest
    float unrestBy = 0.0f;    // the last one's: how far (m), which bone
    int unrestBone = -1;
    int unbound = 0, based = 0;  // draws of its counts without the player's own whole palette bound, and with a base vertex
    uint32_t wrongIb = 0, wrongVb = 0, wrongStride = 0, wrongFormat = 0, wrongOffset = 0;
    ID3D11Buffer* ib = nullptr;  // the game's, held from the draw to the copy
    ID3D11Buffer* vb = nullptr;
    ID3D11Buffer* ibCopy = nullptr;  // staging
    ID3D11Buffer* vbCopy = nullptr;
    Capture capture;
};

std::mutex g_mutex;
std::map<std::string, Known> g_states;  // by name: nothing that failed is tried twice in a launch
std::deque<const Recipe*> g_queue;      // wanted while another was being made
Job g_job;                              // the one being made (recipe null: none)
std::atomic<int> g_news{0};             // shapes made that Ready hasn't told of yet
std::atomic<const char*> g_holding{nullptr};  // the shape's name of the gun in hand (hands.cpp)
std::atomic<const char*> g_askedFor{nullptr};  // the last gun asked for by Holding, and when
std::atomic<ULONGLONG> g_askedAt{0};

std::wstring ModFolder() {
    wchar_t path[MAX_PATH];
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&ModFolder), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    if (wchar_t* slash = wcsrchr(path, L'\\'))
        slash[1] = 0;
    return path;
}

std::wstring Wide(const std::string& s) {
    return std::wstring(s.begin(), s.end());  // names and arguments: plain ASCII
}

uint64_t Key(const Draw& d) {
    return (static_cast<uint64_t>(d.count) << 32) | d.start;
}

void Release(ID3D11Buffer*& b) {
    if (b)
        b->Release();
    b = nullptr;
}

std::wstring GunsFolder() {
    return g_toolGuns.empty() ? ModFolder() + L"guns\\" : g_toolGuns;
}

void Say(const std::string& line) {
    Log("%s", line.c_str());
    std::lock_guard lock(g_lineMutex);
    g_lastLine = line;
    ++g_lines;
}

std::string Line(const Recipe& r, const char* why) {
    return std::string("Gun shape: ") + r.name + "'s shape couldn't be made (" + why + "): the hand goes through this gun, as before";
}

// Why a gun has no shape, from a thread of the game's: no memory for the line itself is not let out.
void SayWhy(const Recipe& r, const char* why) noexcept {
    try {
        Say(Line(r, why));
    } catch (...) {
    }
}

// The next of the queue becomes the job. Under g_mutex.
void Begin() {
    g_job = Job{};
    if (g_queue.empty()) {
        g_wantDraw.store(0, std::memory_order_relaxed);
        g_frameWork.store(false, std::memory_order_relaxed);
        return;
    }
    g_job.recipe = g_queue.front();
    g_queue.pop_front();
    g_job.asked = g_job.since = GetTickCount64();
    g_wantDraw.store(Key(g_job.recipe->draws[0]), std::memory_order_relaxed);
    g_frameWork.store(true, std::memory_order_relaxed);
}

// The job's over without a shape. Under g_mutex.
//   kAway: the gun was put away before its draw was taken: nothing is said, and it's wanted again the next time it's held.
//   kWaited: its draw didn't come as known in all the time it was held: why is said once a launch, and it's waited for again after g_retry
//     (nothing was read back or made: waiting again costs a comparison a draw).
//   kFailed: something was tried and failed: why is said, and it isn't tried again this launch.
void GiveUp(End end, const char* why) {
    const Recipe* r = g_job.recipe;
    Release(g_job.ib), Release(g_job.vb), Release(g_job.ibCopy), Release(g_job.vbCopy);
    if (r) {
        Known& k = g_states[r->name];
        if (end == End::kFailed) {
            k.state = State::kTried;
            SayWhy(*r, why);
        } else {
            k.state = State::kLater;
            k.again = GetTickCount64() + (end == End::kWaited ? g_retry : 0);
            if (end == End::kWaited && !k.said) {
                k.said = true;
                SayWhy(*r, why);
            }
        }
    }
    Begin();
}

// The mod's own thread. Nothing thrown leaves it (the game is a 32-bit process near its limit: no memory is the likely one): the gun then
// has no shape this launch, as when anything else fails.
void Work(const Recipe* recipe, Capture capture, ULONGLONG started) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);  // (the making itself lower still: Make)
    bool ok = false, later = false;
    try {
        static std::once_flag swept;
        const std::wstring guns = GunsFolder();
        std::call_once(swept, [&] { Sweep(guns); });
        Result made = Make(*recipe, capture, guns);
        if (made.ok && !gunshape::Reload(recipe->name)) {
            made.ok = false;
            made.line = Line(*recipe, "the new file didn't load");
        }
        if (made.ok) {
            char text[200];
            std::snprintf(text, sizeof(text), "Gun shape: %s's shape made on this PC from the game's own mesh in %.1f s (%.1f s of work in the background, %u MB held for it)",
                          recipe->name, static_cast<double>(GetTickCount64() - started) / 1000.0, made.seconds, made.mostMb);
            made.line = text;
        }
        later = made.later;
        bool say = true;
        if (later) {  // (once a launch, as a draw waited for in vain)
            std::lock_guard lock(g_mutex);
            say = !std::exchange(g_states[recipe->name].said, true);
        }
        if (say)
            Say(made.line);
        ok = made.ok;
    } catch (...) {
        ok = false;
        try {
            Say(Line(*recipe, "no memory left for the making"));
        } catch (...) {
        }
    }
    std::lock_guard lock(g_mutex);
    try {
        Known& k = g_states[recipe->name];
        k.state = ok ? State::kMade : later ? State::kLater : State::kTried;
        k.again = GetTickCount64() + g_retry;
        if (ok)
            g_news.fetch_add(1, std::memory_order_relaxed);
    } catch (...) {
    }
    Begin();  // (the next of the queue: never left waiting behind this one)
}

bool WriteAll(const std::wstring& path, const void* data, size_t bytes) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"wb") || !f)
        return false;
    const bool ok = fwrite(data, 1, bytes, f) == bytes;
    return fclose(f) == 0 && ok;
}

// A folder's files and, one level down, its folders' files; then the folders.
void RemoveFolder(const std::wstring& dir, int depth = 0) {
    WIN32_FIND_DATAW found;
    const HANDLE h = FindFirstFileW((dir + L"*").c_str(), &found);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(found.cFileName, L".") || !wcscmp(found.cFileName, L".."))
                continue;
            if (found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
                continue;  // (a link is never followed)
            if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (depth < 1)
                    RemoveFolder(dir + found.cFileName + L"\\", depth + 1);
            } else {
                DeleteFileW((dir + found.cFileName).c_str());
            }
        } while (FindNextFileW(h, &found));
        FindClose(h);
    }
    RemoveDirectoryW(dir.substr(0, dir.size() - 1).c_str());
}

// ---- The mod's own Host: whole pages of the system's, given back when they're done with; a rest after every kWork of work ----

double ThreadSeconds() {
    FILETIME made, ended, kernel, user;
    if (!GetThreadTimes(GetCurrentThread(), &made, &ended, &kernel, &user))
        return 0.0;
    const auto of = [](const FILETIME& t) { return static_cast<double>(static_cast<uint64_t>(t.dwHighDateTime) << 32 | t.dwLowDateTime) * 1e-7; };
    return of(kernel) + of(user);
}
double Seconds() {
    LARGE_INTEGER perSecond, now;
    QueryPerformanceFrequency(&perSecond), QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart) / static_cast<double>(perSecond.QuadPart);
}

// The lowest priority runs only where nothing else on the PC would: with its processor full (2026-12-22, a PC busy building: 2 s of work in 8 minutes) the
// shape would never come. So one that has had under a fifth of the first kPatience goes on a step higher, still under every thread of the game's, with
// longer rests: a fifth of one core at the most.
constexpr double kWork = 0.003, kPatience = 5.0;  // s
struct Pace {
    double began = Seconds(), worked = ThreadSeconds(), from = began;
    bool pressed = false;
};
void* TakePages(void*, size_t bytes) { return VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
void GivePages(void*, void* at, size_t) { VirtualFree(at, 0, MEM_RELEASE); }
bool Rest(void* self) {
    Pace& pace = *static_cast<Pace*>(self);
    const double now = Seconds();
    if (now - pace.from < kWork)
        return true;
    if (!pace.pressed && now - pace.began > kPatience && ThreadSeconds() - pace.worked < 0.2 * (now - pace.began)) {
        pace.pressed = true;
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
    }
    Sleep(pace.pressed ? 12 : 1);
    pace.from = Seconds();
    return true;
}

// The shape's bytes into file, on this thread at the lowest priority; a fault in it (a mesh stranger than any known) ends it and not the game.
DWORD g_fault = 0;
bool Cut(shapecut::Cutter& cutter, uint8_t* file, shapecut::End& end) {
    __try {
        end = cutter.Cut(file);
        return true;
    } __except (g_fault = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

const char* WhyNot(shapecut::End end) {
    switch (end) {
    case shapecut::End::kNoMesh:
        return "its mesh isn't whole, or nothing of it is left";
    case shapecut::End::kPalette:
        return "its bones are short of one its mesh names";
    case shapecut::End::kSize:
        return "its mesh is out of all size for a gun";
    case shapecut::End::kNoRoom:
        return "no memory left for the making";
    default:
        return "the making was stopped";
    }
}

}

void Sweep(const std::wstring& gunsFolder) {
    RemoveFolder(gunsFolder + L"make\\");
    WIN32_FIND_DATAW found;
    const HANDLE h = FindFirstFileW((gunsFolder + L"*.bin.tmp").c_str(), &found);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do {
        if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            DeleteFileW((gunsFolder + found.cFileName).c_str());
    } while (FindNextFileW(h, &found));
    FindClose(h);
}

std::string Refused(const std::wstring& file, const Recipe& recipe) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f)
        return "its file can't be read back";
    char magic[4] = {};
    int32_t version = 0, n[3] = {};
    float origin[3] = {}, cell = 0.0f;
    const bool head = fread(magic, 1, 4, f) == 4 && fread(&version, 4, 1, f) == 1 && fread(n, 4, 3, f) == 3 && fread(origin, 4, 3, f) == 3 &&
                      fread(&cell, 4, 1, f) == 1;
    _fseeki64(f, 0, SEEK_END);
    const long long size = _ftelli64(f);
    fclose(f);
    if (!head || std::memcmp(magic, "GSDF", 4) || version != 2)
        return "what was made isn't a version-2 shape";
    char text[160];
    for (int k = 0; k < 3; ++k)
        if (std::abs(n[k] - recipe.cells[k]) > shaperecipes::kCellsApart) {
            std::snprintf(text, sizeof(text), "it came out %d x %d x %d cells, not this gun's %d x %d x %d: another pose or mesh", n[0], n[1], n[2],
                          recipe.cells[0], recipe.cells[1], recipe.cells[2]);
            return text;
        }
    if (!(std::fabs(cell - recipe.cell) < 1e-6f) || size != 36 + 2ll * n[0] * n[1] * n[2])
        return "what was made isn't whole";
    for (float o : origin)
        if (!(std::fabs(o) < 5.0f))
            return "what was made is out of place";
    return {};
}

Result Make(const Recipe& recipe, const Capture& capture, const std::wstring& gunsFolder, const shapecut::Host* host, uint64_t room) {
    Result out;
    auto fail = [&](const std::string& why) {
        out.ok = false;
        out.line = Line(recipe, why.c_str());
        return out;
    };
    const std::wstring name = Wide(recipe.name), tmp = gunsFolder + name + L".bin.tmp", bin = gunsFolder + name + L".bin";
    struct Tidy {  // the .tmp never stays
        const std::wstring& tmp;
        ~Tidy() { DeleteFileW(tmp.c_str()); }
    } tidy{tmp};
    if (static_cast<int>(capture.draws.size()) != recipe.drawCount)
        return fail("its mesh wasn't all read");
    shapecut::Source sources[shaperecipes::kMostDraws];
    for (size_t d = 0; d < capture.draws.size(); ++d) {
        const CapturedDraw& c = capture.draws[d];
        sources[d] = {c.ib.data(), c.ib.size(), c.vb.data(), c.vb.size(), c.bones.data(), c.bones.size(), c.vbOffset};
    }
    shapecut::Mesh gun;
    if (const shapecut::End end = shapecut::Load(recipe, sources, gun); end != shapecut::End::kDone)
        return fail(WhyNot(end));
    shapecut::Plan plan;
    if (const shapecut::End end = shapecut::PlanOf(gun, recipe.cell, plan); end != shapecut::End::kDone)
        return fail(WhyNot(end));
    // The game is a 32-bit process: what this takes for a moment must leave it room of its own.
    MEMORYSTATUSEX memory{sizeof(memory)};
    if (!room)
        room = GlobalMemoryStatusEx(&memory) ? memory.ullAvailVirtual : ~0ull;
    const uint64_t need = plan.gridBytes + plan.fileBytes + (8u << 20);  // (and room for the list)
    if (room < need + kLeaveRoom) {
        char text[128];
        std::snprintf(text, sizeof(text), "it takes %u MB for a moment and the game has %u MB left: tried again later", static_cast<unsigned>(need >> 20),
                      static_cast<unsigned>(room >> 20));
        out.later = true;
        return fail(text);
    }
    Pace pace;
    const shapecut::Host own{TakePages, GivePages, Rest, &pace};
    const shapecut::Host& from = host ? *host : own;
    struct Pages {  // the file's bytes till they're written
        const shapecut::Host& host;
        size_t bytes;
        uint8_t* at;
        ~Pages() {
            if (at)
                host.give(host.self, at, bytes);
        }
    } file{from, plan.fileBytes, static_cast<uint8_t*>(from.take(from.self, plan.fileBytes))};
    shapecut::End end = shapecut::End::kNoRoom;
    {
        shapecut::Cutter cutter(gun, plan, from);
        const int before = GetThreadPriority(GetCurrentThread());
        const double since = ThreadSeconds();
        if (!host)
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE);
        const bool whole = !file.at || Cut(cutter, file.at, end);
        if (!host)
            SetThreadPriority(GetCurrentThread(), before);
        out.seconds = ThreadSeconds() - since;
        out.mostMb = static_cast<unsigned>((cutter.Most() + plan.fileBytes) >> 20);
        if (!whole) {
            char text[64];
            std::snprintf(text, sizeof(text), "a fault in the making, %08lX", g_fault);
            return fail(text);
        }
    }
    if (end != shapecut::End::kDone) {
        out.later = end == shapecut::End::kNoRoom;
        return fail(WhyNot(end));
    }
    CreateDirectoryW(gunsFolder.substr(0, gunsFolder.size() - 1).c_str(), nullptr);
    if (!WriteAll(tmp, file.at, plan.fileBytes))
        return fail("its file couldn't be written to guns\\ (the disk full?)");
    if (const std::string why = Refused(tmp, recipe); !why.empty())
        return fail(why);
    if (!MoveFileExW(tmp.c_str(), bin.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return fail("the new file couldn't be put in guns\\");
    out.ok = true;
    out.line = std::string("Gun shape: ") + recipe.name + "'s shape made on this PC from the game's own mesh";
    return out;
}

void ForTools(const wchar_t* gunsFolder, unsigned long settleMs, unsigned long drawWaitMs, unsigned long retryMs) {
    g_toolGuns = gunsFolder ? gunsFolder : L"";
    g_settle = settleMs;
    g_drawWait = drawWaitMs;
    g_retry = retryMs;
}

std::string LastLine() {
    std::lock_guard lock(g_lineMutex);
    return g_lastLine;
}

int Lines() {
    std::lock_guard lock(g_lineMutex);
    return g_lines;
}

void Want(const char* name) {
    if (!name)
        return;
    std::lock_guard lock(g_mutex);
    try {
        const auto known = g_states.find(name);
        if (known != g_states.end() && (known->second.state != State::kLater || GetTickCount64() < known->second.again))
            return;
        const Recipe* recipe = shaperecipes::Find(name);
        if (!recipe) {
            g_states[name].state = State::kTried;  // (gunshape.cpp has said its file isn't there)
            return;
        }
        g_queue.push_back(recipe);
        g_states[name].state = State::kQueued;
        if (!g_job.recipe)
            Begin();
    } catch (...) {  // (no memory for its name: asked again in a few seconds)
    }
}

void Holding(const char* name, bool hasShape) {
    const char* before = g_holding.exchange(name, std::memory_order_relaxed);
    if (!name || hasShape)
        return;
    const ULONGLONG now = GetTickCount64();
    if (before == name && g_askedFor.load(std::memory_order_relaxed) == name && now - g_askedAt.load(std::memory_order_relaxed) < kAskEvery)
        return;
    g_askedFor.store(name, std::memory_order_relaxed);
    g_askedAt.store(now, std::memory_order_relaxed);
    Want(name);
}

bool Ready(const char* name) {
    if (!name || g_news.load(std::memory_order_relaxed) <= 0)
        return false;
    std::lock_guard lock(g_mutex);
    const auto it = g_states.find(name);
    if (it == g_states.end() || it->second.state != State::kMade)
        return false;
    it->second.state = State::kTaken;
    g_news.fetch_sub(1, std::memory_order_relaxed);
    return true;
}

void NoteDraw(ID3D11DeviceContext* ctx, uint32_t count, uint32_t start, int base, const uint8_t* palette, size_t paletteBytes) {
    if (!ctx)
        return;
    std::unique_lock lock(g_mutex, std::try_to_lock);  // (a draw never waits: the next one will do)
    if (!lock.owns_lock())
        return;
    Job& j = g_job;
    if (!j.recipe || j.step != Step::kDraw)
        return;
    const Draw& d = j.recipe->draws[j.draw];
    const ULONGLONG now = GetTickCount64();
    if (d.count != count || d.start != start || now - j.asked < g_settle)
        return;
    // Not the player's own palette, whole and bound for this draw (skin.cpp), or short of a bone a vertex names (tools/meshdump.h would read past
    // it): not this draw, a later one.
    if (!palette || paletteBytes < 48u * static_cast<size_t>(d.bones)) {
        ++j.unbound;
        return;
    }
    if (base != 0) {
        ++j.based;
        return;
    }
    ID3D11Buffer* vb = nullptr;
    ID3D11Buffer* ib = nullptr;
    UINT stride = 0, offset = 0, ibOffset = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ctx->IAGetVertexBuffers(0, 1, &vb, &stride, &offset);
    ctx->IAGetIndexBuffer(&ib, &format, &ibOffset);
    ctx->IAGetPrimitiveTopology(&topology);
    D3D11_BUFFER_DESC id{}, vd{};
    if (ib)
        ib->GetDesc(&id);
    if (vb)
        vb->GetDesc(&vd);
    // Its mesh as known, or it's another model with the same counts (or a layout tools/meshdump.h doesn't read): left alone.
    if (!ib || !vb || id.ByteWidth != d.ibBytes || vd.ByteWidth != d.vbBytes || stride != shaperecipes::kStride || offset != d.vbOffset ||
        format != DXGI_FORMAT_R16_UINT || ibOffset != 0 || topology != D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST) {
        ++j.wrong;
        j.wrongIb = id.ByteWidth, j.wrongVb = vd.ByteWidth, j.wrongStride = stride, j.wrongFormat = static_cast<uint32_t>(format), j.wrongOffset = offset;
        Release(ib), Release(vb);
        return;
    }
    // Its mesh; but only as the shape is of it, every kept bone where it is with the gun at rest in the hands: mid-raise, a handle pulled, a
    // cover or a lid open, a bolt back, it would be kept in the shape for good. Not now: a later draw.
    int worst = -1;
    const float apart = shaperecipes::Apart(d, j.draw == 0 ? j.recipe->frameBone : d.ownBone, palette, static_cast<int>(paletteBytes / 48), &worst);
    if (!(apart <= shaperecipes::kRestApart)) {
        ++j.unrest;
        j.unrestBy = apart, j.unrestBone = worst;
        Release(ib), Release(vb);
        return;
    }
    CapturedDraw c;
    c.count = count, c.start = start, c.base = base, c.topology = static_cast<int>(topology);
    c.ibFormat = static_cast<uint32_t>(format), c.ibOffset = ibOffset, c.stride = stride, c.vbOffset = offset;
    try {
        c.bones.assign(palette, palette + (paletteBytes < kPaletteMost ? paletteBytes : kPaletteMost));
        j.capture.draws.push_back(std::move(c));
    } catch (const std::bad_alloc&) {
        Release(ib), Release(vb);
        return;
    }
    j.ib = ib, j.vb = vb;
    if (!j.started)
        j.started = now;
    j.step = Step::kCopy;
    j.since = now;
    g_wantDraw.store(0, std::memory_order_relaxed);
}

void OnFrameWork(void* map, void* unmap) {
    std::unique_lock lock(g_mutex, std::try_to_lock);  // (the frame never waits either)
    if (!lock.owns_lock())
        return;
    Job& j = g_job;
    if (!j.recipe || j.step == Step::kWorking)
        return;
    const ULONGLONG now = GetTickCount64();
    if (j.step == Step::kDraw) {
        // Put away before its draw was taken: let go at once (the next in the queue isn't kept waiting, and another model with its counts
        // isn't taken for a wrong mesh), and wanted again when it's held again.
        const char* held = g_holding.load(std::memory_order_relaxed);
        if (!held || std::strcmp(held, j.recipe->name)) {
            GiveUp(End::kAway, nullptr);
            return;
        }
        if (now - j.since < g_drawWait)
            return;
        // Held all that time and never drawn as known: said once, and waited for again later.
        const Draw& d = j.recipe->draws[j.draw];
        const double seconds = static_cast<double>(g_drawWait) / 1000.0;
        char text[320];
        if (j.unrest)
            std::snprintf(text, sizeof(text), "in %.0f s of holding it its parts weren't once where they are at rest: %d draws, the last with bone %d %.1f mm off; "
                          "waited for again", seconds, j.unrest, j.unrestBone, j.unrestBy < 10.0f ? static_cast<double>(j.unrestBy) * 1000.0 : 9999.0);
        else if (j.wrong)
            std::snprintf(text, sizeof(text), "its draw %u/%u wasn't the mesh known: %d seen, the last with an index buffer of %u bytes, a vertex buffer of %u from %u, "
                          "stride %u, index format %u; waited for again", d.count, d.start, j.wrong, j.wrongIb, j.wrongVb, j.wrongOffset, j.wrongStride, j.wrongFormat);
        else if (j.unbound || j.based)
            std::snprintf(text, sizeof(text), "in %.0f s of holding it its draw %u/%u never came as the player's own: %d without the player's bones bound, %d with a "
                          "base vertex; waited for again", seconds, d.count, d.start, j.unbound, j.based);
        else
            std::snprintf(text, sizeof(text), "in %.0f s of holding it its %s %u/%u wasn't drawn; waited for again", seconds, j.draw > 0 ? "second part" : "draw",
                          d.count, d.start);
        GiveUp(End::kWaited, text);
        return;
    }
    ID3D11Buffer* any = j.ib ? j.ib : j.ibCopy ? j.ibCopy : j.vbCopy;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* imm = nullptr;
    if (any)
        any->GetDevice(&device);
    if (device)
        device->GetImmediateContext(&imm);
    struct Let {
        ID3D11Device*& device;
        ID3D11DeviceContext*& imm;
        ~Let() {
            if (imm)
                imm->Release();
            if (device)
                device->Release();
        }
    } let{device, imm};
    if (!imm) {
        GiveUp(End::kFailed, "the graphics card's context couldn't be had");
        return;
    }
    if (j.step == Step::kCopy) {
        auto staging = [&](ID3D11Buffer* from) -> ID3D11Buffer* {
            D3D11_BUFFER_DESC d{};
            from->GetDesc(&d);
            const D3D11_BUFFER_DESC sd{d.ByteWidth, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0};
            ID3D11Buffer* b = nullptr;
            return SUCCEEDED(device->CreateBuffer(&sd, nullptr, &b)) ? b : nullptr;
        };
        j.ibCopy = staging(j.ib);
        j.vbCopy = staging(j.vb);
        if (!j.ibCopy || !j.vbCopy) {
            GiveUp(End::kFailed, "the graphics card had no room for a copy of its mesh");
            return;
        }
        imm->CopyResource(j.ibCopy, j.ib);
        imm->CopyResource(j.vbCopy, j.vb);
        Release(j.ib), Release(j.vb);
        j.step = Step::kMap;
        j.since = now;
        return;
    }
    // One buffer a frame, and only if the graphics card has it ready.
    ID3D11Buffer*& copy = j.ibCopy ? j.ibCopy : j.vbCopy;
    std::vector<uint8_t>& into = j.ibCopy ? j.capture.draws.back().ib : j.capture.draws.back().vb;
    D3D11_BUFFER_DESC d{};
    copy->GetDesc(&d);
    D3D11_MAPPED_SUBRESOURCE mapped{};
    const HRESULT hr = map ? reinterpret_cast<MapFn>(map)(imm, copy, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped)
                           : imm->Map(copy, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
    if (hr == DXGI_ERROR_WAS_STILL_DRAWING) {
        if (now - j.since > kMapWait)
            GiveUp(End::kFailed, "the graphics card didn't hand its mesh back in 2 s");
        return;
    }
    if (FAILED(hr) || !mapped.pData) {
        if (SUCCEEDED(hr))
            unmap ? reinterpret_cast<UnmapFn>(unmap)(imm, copy, 0) : imm->Unmap(copy, 0);
        GiveUp(End::kFailed, "the copy of its mesh couldn't be read");
        return;
    }
    bool room = true;
    try {
        into.assign(static_cast<const uint8_t*>(mapped.pData), static_cast<const uint8_t*>(mapped.pData) + d.ByteWidth);
    } catch (const std::bad_alloc&) {
        room = false;
    }
    unmap ? reinterpret_cast<UnmapFn>(unmap)(imm, copy, 0) : imm->Unmap(copy, 0);
    Release(copy);
    if (!room) {
        GiveUp(End::kFailed, "no memory left for its mesh");
        return;
    }
    if (j.ibCopy || j.vbCopy) {  // the other buffer: the next frame
        j.since = now;
        return;
    }
    if (++j.draw < j.recipe->drawCount) {
        j.step = Step::kDraw;
        j.since = now;
        g_wantDraw.store(Key(j.recipe->draws[j.draw]), std::memory_order_relaxed);
        return;
    }
    // All read: the rest is a thread's of the mod's own.
    j.step = Step::kWorking;
    g_frameWork.store(false, std::memory_order_relaxed);
    try {
        std::thread(Work, j.recipe, std::move(j.capture), j.started).detach();
    } catch (...) {
        GiveUp(End::kFailed, "no thread could be started");
    }
}

}
