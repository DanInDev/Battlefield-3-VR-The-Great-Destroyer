// The M67's kit: the game's own draw of it remembered on this PC (m67kit.h says what and why; the file's layout and its checks are m67kitfile.h's).
#include "m67kit.h"

#include <windows.h>
#include <d3dcompiler.h>
#include <dxgi.h>

#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "grenade.h"
#include "log.h"
#include "m67kitfile.h"
#include "shaderdef.h"
#include "shaders.h"
#include "soundsdir.h"

static_assert(m67kit::kKind == (0x80000000u | grenade::draws::kM67Count), "the M67's kind is its index count marked");

namespace {

using hostrules::Cb;
using m67kit::Stage;
namespace kf = m67kitfile;

constexpr unsigned long long kLookMs = 250;         // between two looks at what's to do ...
constexpr unsigned long long kLaterMs = 1000;       // ... once the kit's adopted, or the run's one save over
constexpr unsigned long long kReadBackMs = 10000;   // the card's copies not ready this long after they were asked for: given up
constexpr uint32_t kCopyBytes = 1u << 20;           // copied on the card in one frame at most (one mip at least)
constexpr int kMapAfter = 3;                        // frames after the copies before the first is asked for
constexpr int kMapsAFrame = 16;                     // maps, or unmaps, in one frame at most
constexpr uint32_t kMostTexture = 48u << 20;        // bytes of one texture kept
constexpr uint32_t kMostMesh = 16u << 20;           // ... of one of the mesh's buffers
constexpr uint32_t kNotDrawnSaid = 400;             // passes with a grenade in the hand and nothing drawn from the kit before it's said

// What the creation hooks keep on the game's objects: a shader's code; an input layout's elements (their count, then a kf::Element each) and the
// signature it was made with.
constexpr GUID kCodeGuid = {0x6d2f3b61, 0x8e14, 0x4c0a, {0x9a, 0x57, 0x1c, 0xe3, 0x40, 0x7b, 0x2d, 0x95}};
constexpr GUID kLayoutGuid = {0xb1c94e07, 0x35da, 0x4f86, {0x81, 0x6e, 0xd2, 0x0f, 0x66, 0xa8, 0x13, 0x4c}};

template <typename T>
void SafeRelease(T*& p) {
    if (p) {
        p->Release();
        p = nullptr;
    }
}
template <typename T>
T* Ref(T* p) {
    if (p)
        p->AddRef();
    return p;
}

LARGE_INTEGER Clock() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t;
}
double Ms(const LARGE_INTEGER& from) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return static_cast<double>(Clock().QuadPart - from.QuadPart) * 1000.0 / static_cast<double>(f.QuadPart);
}
double Mb(unsigned long long bytes) {
    return static_cast<double>(bytes) / 1048576.0;
}

// ---------------------------------------------------------------- kept by the creation hooks (any thread)
std::atomic<uint32_t> g_keptBytes{0}, g_keptShaders{0}, g_keptLayouts{0};
std::atomic<bool> g_fullSaid{false}, g_noLayouts{false};
// The game's pixel shaders that read a $Globals block: that block's number (shaderdef::Reads::block) by their checksum (shaders.cpp's).
std::mutex g_blocksMutex;
std::unordered_map<uint64_t, uint32_t>& Blocks() {
    static auto* blocks = new std::unordered_map<uint64_t, uint32_t>();  // (never destroyed: a game's thread may be in a hook as the game ends)
    return *blocks;
}
void DropBlocks() {
    std::lock_guard lock(g_blocksMutex);
    std::unordered_map<uint64_t, uint32_t>().swap(Blocks());
}

// ---------------------------------------------------------------- drawn from the kit (any thread)
std::atomic<bool> g_adopted{false};  // its draws adopted this run
std::atomic<uint32_t> g_adoptions{0};  // ... how many times (Adoptions)
std::mutex g_readersMutex;
std::vector<uint64_t>& Readers() {  // the pixel shaders that read the same block as its kPass slot, sorted
    static auto* readers = new std::vector<uint64_t>();
    return *readers;
}
std::atomic<bool> g_drawnSaid{false}, g_notDrawnSaid{false};
std::atomic<uint32_t> g_notDrawn{0};
thread_local bool t_making = false;

std::atomic<int> g_stage{static_cast<int>(Stage::kOff)};
void Set(Stage s) {
    g_stage.store(static_cast<int>(s), std::memory_order_relaxed);
}

// ---------------------------------------------------------------- the frame's and the thread's, one at a time (g_busy says whose turn it is)
enum class Job : int { kNone, kRead, kMake, kPlan, kWrite };
enum class Step : int { kRest, kCopy, kMap, kUnmap };

// One buffer or texture read back from the card: where it's from, its staging copy, and each part's place in the file (a buffer's one, a texture's mips).
struct Piece {
    ID3D11Resource* from = nullptr;  // referenced
    ID3D11Resource* staging = nullptr;
    bool texture = false;
    uint32_t firstMip = 0;  // of from's
    uint32_t parts = 1;
    struct Part {
        uint32_t at = 0, row = 0, rows = 1;  // in the file: rows of row bytes, tight
        const uint8_t* data = nullptr;       // mapped
        uint32_t pitch = 0;
        bool mapped = false;
    } part[kf::kMostMips];
};

struct Shared {
    bool begun = false;
    uint32_t stamp = 0;
    std::wstring file, other;
    bool anything = false;           // something of it is there (wanted, or not let go of yet)
    unsigned long long nextLook = 0;
    // The kit on the disk.
    bool looked = false;             // looked for this run
    bool have = false;               // ... there and whole
    std::wstring at;                 // ... in this file
    std::vector<uint8_t> bytes;      // its bytes, till its objects are made of them
    std::unique_ptr<kf::File> was;   // its tables
    // Its objects.
    ID3D11Device* device = nullptr;  // referenced: theirs
    gunhost::MadeDraw made[kf::kDraws];
    bool haveMade = false;
    int makes = 0;                   // tries on this device
    bool adoptedSaid = false;
    // The game's own draws, taken once a run when its throw is over, and the file made of them.
    bool settled = false;
    bool halfSaid = false;
    gunhost::MadeDraw own[kf::kDraws];
    uint8_t lod[kf::kDraws][kf::kPsSrvs] = {};  // each pixel shader texture's largest mip in the card's memory (GetResourceMinLOD)
    std::vector<uint8_t> image;
    std::vector<Piece> pieces;
    std::string slots;               // what of it isn't saved as it was, for the log
    Step step = Step::kRest;
    size_t piece = 0;
    uint32_t part = 0;
    int frames = 0;                  // since the copies were asked for
    unsigned long long since = 0;
    bool failed = false;             // read back no further, or not written: what's mapped is let go of and no more
    double planMs = 0.0, worstMs = 0.0;  // the thread's planning; the longest of the frames with work of it
    uint32_t workFrames = 0;
};
Shared& S() {
    static auto* s = new Shared();  // (never destroyed: its thread may be at work as the game ends)
    return *s;
}

std::atomic<bool> g_busy{false};  // the thread has the turn: the frame touches nothing of Shared
std::mutex g_jobMutex;            // g_job, g_thread
std::condition_variable& Wake() {
    static auto* wake = new std::condition_variable();
    return *wake;
}
Job g_job = Job::kNone;
bool g_thread = false;  // started

std::atomic<uint32_t> g_reads{0}, g_makes{0}, g_saves{0}, g_refusals{0};
std::atomic<uint32_t> g_worstFrameUs{0};

// Where a kit is, in words without the player's own folders' names.
const char* Where(const Shared& s, const std::wstring& file) {
    return file == s.file ? "build\\m67\\kit.bin" : "%LOCALAPPDATA%\\BF3 VR\\m67\\kit.bin";
}
const char* FormatName(uint32_t format, char (&room)[24]) {
    const char* name = format >= 70 && format <= 72   ? "BC1"
                       : format >= 73 && format <= 75 ? "BC2"
                       : format >= 76 && format <= 78 ? "BC3"
                       : format >= 79 && format <= 81 ? "BC4"
                       : format >= 82 && format <= 84 ? "BC5"
                       : format >= 94 && format <= 96 ? "BC6"
                       : format >= 97 && format <= 99 ? "BC7"
                       : format >= 27 && format <= 32 ? "RGBA8"
                                                      : nullptr;
    if (name)
        return name;
    std::snprintf(room, sizeof(room), "format %u", format);
    return room;
}

// ---------------------------------------------------------------- the file
// A file's bytes whole: 0, or Windows' error.
DWORD ReadWhole(const std::wstring& file, std::vector<uint8_t>& out) {
    out.clear();
    if (file.empty())
        return ERROR_FILE_NOT_FOUND;
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return GetLastError();
    struct Close {
        HANDLE h;
        ~Close() { CloseHandle(h); }
    } close{h};
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(h, &size))
        return GetLastError();
    if (size.QuadPart > static_cast<LONGLONG>(kf::kMostFile))
        return ERROR_FILE_TOO_LARGE;
    out.resize(static_cast<size_t>(size.QuadPart));
    DWORD got = 0;
    if (!out.empty() && !ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr))
        return GetLastError();
    out.resize(got);
    return 0;
}

// The kit read whole and checked, from the first of its two places that holds one. why: what's wrong with those that don't (empty: none there).
bool ReadKit(Shared& s, std::string& why) {
    why.clear();
    for (const std::wstring* file : {&s.file, &s.other}) {
        std::vector<uint8_t> bytes;
        const DWORD e = ReadWhole(*file, bytes);
        if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND)
            continue;
        const char* no = e ? nullptr : kf::Check(bytes.data(), bytes.size(), s.stamp);
        if (!e && !no) {
            s.bytes.swap(bytes);
            s.was = std::make_unique<kf::File>(*reinterpret_cast<const kf::File*>(s.bytes.data()));
            s.at = *file;
            s.have = true;
            return true;
        }
        why += (why.empty() ? "" : "; ") + std::string(Where(s, *file)) + ": " + (no ? no : soundsdir::ErrorWords(e));
    }
    s.have = false;
    return false;
}

// The kit forgotten: deleted in both its places (learnt anew in a run that has none).
void Forget(Shared& s) {
    for (const std::wstring* file : {&s.file, &s.other})
        if (!file->empty())
            DeleteFileW(file->c_str());
    s.have = false;
}

// What a kit holds, in words.
std::string Describe(const kf::File& f) {
    char line[320];
    const kf::Draw& c = f.draw[0];
    const kf::Draw& d = f.draw[1];
    std::snprintf(line, sizeof(line), "its colour draw %u from %u, its depth draw %u from %u, %u textures (", c.count, c.start, d.count, d.start, f.head.textures);
    std::string text = line;
    bool any = false;
    for (int i = 0; i < kf::kPsSrvs; ++i)
        if (c.psSrv[i].how == kf::kSrvSaved) {
            const kf::Texture& t = f.head.texture[c.psSrv[i].texture - 1];
            char name[24];
            std::snprintf(line, sizeof(line), "%st%d %ux%u %s %u mips", any ? ", " : "", i, t.width, t.height, FormatName(t.format, name), t.mips);
            text += line;
            any = true;
        }
    std::snprintf(line, sizeof(line), "), %u buffers, %.2f MB", f.head.buffers, Mb(f.head.length));
    return text + line;
}

// ---------------------------------------------------------------- the thread's: the kit read
void Read(Shared& s) {
    const LARGE_INTEGER began = Clock();
    std::string why;
    s.looked = true;
    g_reads.fetch_add(1);
    if (ReadKit(s, why)) {
        m67kit::g_learning.store(false, std::memory_order_relaxed);
        DropBlocks();
        Set(Stage::kReady);
        Log("Grenade kit: read from %s in %.1f ms: the M67 as the game drew it at %ux%u, %s; the run's first grenade shows in the hand before the game has drawn "
            "its own, and nothing is learnt",
            Where(s, s.at), Ms(began), s.was->head.width, s.was->head.height, Describe(*s.was).c_str());
        return;
    }
    if (!why.empty())
        g_refusals.fetch_add(1);
    const std::string no = why.empty() ? std::string("none on this PC yet (no build\\m67\\kit.bin)") : "refused (" + why + ")";
    if (g_noLayouts.load()) {
        m67kit::g_learning.store(false, std::memory_order_relaxed);
        Set(Stage::kGivenUp);
        Log("Grenade kit: %s, and none can be learnt: CreateInputLayout isn't hooked", no.c_str());
        return;
    }
    Set(Stage::kLearning);
    Log("Grenade kit: %s: learning on, the game's shaders' code kept on them this run (%.0f MB at most); the first grenade thrown is remembered: every later "
        "run shows its first one in the hand, this one's isn't seen till then",
        no.c_str(), Mb(m67kit::kMostKept));
}

// ---------------------------------------------------------------- the thread's: the kit's objects
struct MakingNow {
    MakingNow() { t_making = true; }
    ~MakingNow() { t_making = false; }
};

void LetGoMade(Shared& s) {
    for (gunhost::MadeDraw& m : s.made)
        gunhost::LetGo(m);
    SafeRelease(s.device);
    s.haveMade = false;
    g_adopted.store(false, std::memory_order_release);
}

// The draws made of the kit's bytes on s.device, into s.made: null, or what couldn't be (hr: Direct3D's answer).
const char* MakeObjects(Shared& s, HRESULT& hr) {
    const uint8_t* const bytes = s.bytes.data();
    const auto& f = *reinterpret_cast<const kf::File*>(bytes);
    ID3D11Device* const device = s.device;
    struct Held {
        std::vector<ID3D11Buffer*> buffers;
        std::vector<ID3D11ShaderResourceView*> views;
        ~Held() {
            for (ID3D11Buffer*& b : buffers)
                SafeRelease(b);
            for (ID3D11ShaderResourceView*& v : views)
                SafeRelease(v);
        }
    } held;
    held.buffers.resize(f.head.buffers);
    held.views.resize(f.head.textures);
    for (uint32_t i = 0; i < f.head.buffers; ++i) {
        const kf::Buffer& b = f.head.buffer[i];
        const D3D11_BUFFER_DESC desc{b.bytes, D3D11_USAGE_IMMUTABLE, b.bind, 0, 0, 0};
        const D3D11_SUBRESOURCE_DATA data{bytes + b.at, 0, 0};
        if (FAILED(hr = device->CreateBuffer(&desc, &data, &held.buffers[i])) || !held.buffers[i])
            return "a buffer";
    }
    for (uint32_t i = 0; i < f.head.textures; ++i) {
        const kf::Texture& t = f.head.texture[i];
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = t.width, desc.Height = t.height, desc.MipLevels = t.mips, desc.ArraySize = 1;
        desc.Format = static_cast<DXGI_FORMAT>(t.format);
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data[kf::kMostMips] = {};
        const uint8_t* at = bytes + t.at;
        for (uint32_t m = 0; m < t.mips; ++m) {
            kf::Mip mip{};
            kf::MipOf(t.format, t.width, t.height, m, mip);
            data[m] = {at, mip.row, mip.row * mip.rows};
            at += static_cast<size_t>(mip.row) * mip.rows;
        }
        ID3D11Texture2D* texture = nullptr;
        if (FAILED(hr = device->CreateTexture2D(&desc, data, &texture)) || !texture)
            return "a texture";
        D3D11_SHADER_RESOURCE_VIEW_DESC view{};
        view.Format = static_cast<DXGI_FORMAT>(t.viewFormat);
        view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MipLevels = t.mips;
        hr = device->CreateShaderResourceView(texture, &view, &held.views[i]);
        texture->Release();
        if (FAILED(hr) || !held.views[i])
            return "a texture's view";
    }
    const auto code = [&](uint32_t which) { return bytes + f.head.code[which - 1].at; };
    const auto size = [&](uint32_t which) { return static_cast<SIZE_T>(f.head.code[which - 1].bytes); };
    for (int k = 0; k < kf::kDraws; ++k) {
        const kf::Draw& d = f.draw[k];
        gunhost::MadeDraw& m = s.made[k];
        m = gunhost::MadeDraw{};
        m.count = d.count, m.start = d.start, m.base = d.base;
        m.pass.colour = d.colour != 0;
        m.pass.depth = true;
        m.pass.targets = d.targets;
        for (uint32_t i = 0; i < d.targets; ++i)
            m.pass.format[i] = d.format[i];
        m.pass.depthFormat = d.depthFormat, m.pass.samples = d.samples;
        m.pass.width = f.head.width, m.pass.height = f.head.height;
        D3D11_INPUT_ELEMENT_DESC elements[kf::kMostElements] = {};
        for (uint32_t i = 0; i < d.elements; ++i) {
            const kf::Element& e = d.element[i];
            elements[i] = {e.name, e.index, static_cast<DXGI_FORMAT>(e.format), e.slot, e.offset,
                           e.perInstance ? D3D11_INPUT_PER_INSTANCE_DATA : D3D11_INPUT_PER_VERTEX_DATA, e.step};
        }
        if (FAILED(hr = device->CreateInputLayout(elements, d.elements, code(d.signature), size(d.signature), &m.layout)) || !m.layout)
            return "an input layout";
        m.topology = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(d.topology);
        m.ib = Ref(held.buffers[d.ib - 1]);
        m.ibFormat = static_cast<DXGI_FORMAT>(d.ibFormat);
        m.ibOffset = d.ibOffset;
        for (int i = 0; i < kf::kVbs; ++i)
            if (d.vb[i].buffer)
                m.vb[i] = Ref(held.buffers[d.vb[i].buffer - 1]), m.stride[i] = d.vb[i].stride, m.offset[i] = d.vb[i].offset;
        if (FAILED(hr = device->CreateVertexShader(code(d.vs), size(d.vs), nullptr, &m.vs)) || !m.vs)
            return "a vertex shader";
        if (d.ps && (FAILED(hr = device->CreatePixelShader(code(d.ps), size(d.ps), nullptr, &m.ps)) || !m.ps))
            return "a pixel shader";
        const auto cbs = [&](const kf::Cb (&from)[kf::kCbs], gunhost::MadeCb (&to)[gunhost::MadeDraw::kCbs]) {
            for (int i = 0; i < kf::kCbs; ++i) {
                to[i].rule = static_cast<Cb>(from[i].rule);
                to[i].size = from[i].bytes;
                to[i].buffer = from[i].buffer ? Ref(held.buffers[from[i].buffer - 1]) : nullptr;
            }
        };
        cbs(d.vsCb, m.vsCb);
        cbs(d.psCb, m.psCb);
        for (int i = 0; i < kf::kVsSrvs; ++i)
            if (d.vsSrv[i].how == kf::kSrvSaved)
                m.vsSrv[i] = Ref(held.views[d.vsSrv[i].texture - 1]);
        for (int i = 0; i < kf::kPsSrvs; ++i) {
            if (d.psSrv[i].how == kf::kSrvSaved)
                m.psSrv[i] = Ref(held.views[d.psSrv[i].texture - 1]);
            else if (d.psSrv[i].how == kf::kSrvPass)
                m.psFromPass[i] = static_cast<uint8_t>(d.psSrv[i].dimension);
        }
        const auto samplers = [&](const kf::Sampler (&from)[kf::kSamplers], ID3D11SamplerState* (&to)[gunhost::MadeDraw::kSamplers]) {
            for (int i = 0; i < kf::kSamplers; ++i)
                if (from[i].have) {
                    D3D11_SAMPLER_DESC desc{};
                    static_assert(sizeof(desc) == sizeof(from[i].desc));
                    std::memcpy(&desc, from[i].desc, sizeof(desc));
                    if (FAILED(hr = device->CreateSamplerState(&desc, &to[i])) || !to[i])
                        return false;
                }
            return true;
        };
        if (!samplers(d.vsSampler, m.vsSampler) || !samplers(d.psSampler, m.psSampler))
            return "a sampler";
        if (d.haveBlend) {
            D3D11_BLEND_DESC desc{};
            static_assert(sizeof(desc) == sizeof(d.blend));
            std::memcpy(&desc, d.blend, sizeof(desc));
            if (FAILED(hr = device->CreateBlendState(&desc, &m.blend)) || !m.blend)
                return "a blend state";
        }
        std::memcpy(m.blendFactor, d.blendFactor, sizeof(m.blendFactor));
        m.sampleMask = d.sampleMask;
        if (d.haveDepth) {
            D3D11_DEPTH_STENCIL_DESC desc{};
            static_assert(sizeof(desc) == sizeof(d.depth));
            std::memcpy(&desc, d.depth, sizeof(desc));
            if (FAILED(hr = device->CreateDepthStencilState(&desc, &m.depth)) || !m.depth)
                return "a depth state";
        }
        m.stencilRef = d.stencilRef;
        if (d.haveRaster) {
            D3D11_RASTERIZER_DESC desc{};
            static_assert(sizeof(desc) == sizeof(d.raster));
            std::memcpy(&desc, d.raster, sizeof(desc));
            if (FAILED(hr = device->CreateRasterizerState(&desc, &m.rs)) || !m.rs)
                return "a rasterizer state";
        }
        static_assert(sizeof(m.tail) == sizeof(d.tail));
        std::memcpy(m.tail, d.tail, sizeof(m.tail));
    }
    return nullptr;
}

void Make(Shared& s) {
    const LARGE_INTEGER began = Clock();
    std::string why;
    if (s.bytes.empty() && !ReadKit(s, why)) {  // (its bytes were let go of once its objects were made: another device now, or a kit saved this run)
        SafeRelease(s.device);
        Set(Stage::kGivenUp);
        Log("Grenade kit: no longer there, or no longer whole%s%s: a grenade in the hand as without it till the game draws its own", why.empty() ? "" : ": ", why.c_str());
        return;
    }
    const kf::File& f = *s.was;
    HRESULT hr = S_OK;
    const char* what = nullptr;
    if (s.device->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED) {
        what = "nothing (the game's device is made for one thread)";
    } else {
        MakingNow making;
        what = MakeObjects(s, hr);
    }
    if (what) {
        LetGoMade(s);
        std::vector<uint8_t>().swap(s.bytes);
        Set(Stage::kGivenUp);
        // (A kit Direct3D won't have, though its file is whole: deleted, so the next run learns anew. Never for want of memory, or a device just lost.)
        const bool bad = hr == E_INVALIDARG;
        if (bad)
            Forget(s);
        Log("Grenade kit: Direct3D made %s of it (0x%08X): a grenade in the hand as without it till the game draws its own%s",
            what[0] == 'n' ? what : (std::string("not ") + what).c_str(), static_cast<unsigned>(hr), bad ? "; the file deleted: learnt anew in the next run" : "");
        return;
    }
    {
        const auto* list = reinterpret_cast<const uint64_t*>(s.bytes.data() + f.head.readersAt);
        std::lock_guard lock(g_readersMutex);
        Readers().clear();
        if (f.head.readers)
            Readers().assign(list, list + f.head.readers);
    }
    std::vector<uint8_t>().swap(s.bytes);  // (the game's 32-bit memory: nothing of the file is held once the card has it)
    s.haveMade = true;
    g_makes.fetch_add(1);
    bool light = false;
    for (const kf::Cb& c : f.draw[0].psCb)
        light = light || c.rule == static_cast<uint32_t>(Cb::kPass);
    char lit[160] = "";
    if (light)
        std::snprintf(lit, sizeof(lit), "; its light is the arms' own where it's drawn (%u of the game's pixel shaders read it the same way), else as it was saved",
                      f.head.readers);
    Log("Grenade kit: its %d draws made on the game's device in %.1f ms on the mod's own thread%s", kf::kDraws, Ms(began), lit);
}

// ---------------------------------------------------------------- the thread's: a kit planned from the game's own draws
// What the creation hooks kept on an object.
bool Kept(ID3D11DeviceChild* object, const GUID& guid, std::vector<uint8_t>& out) {
    out.clear();
    UINT size = 0;
    if (!object || FAILED(object->GetPrivateData(guid, &size, nullptr)) || !size)
        return false;
    out.resize(size);
    return SUCCEEDED(object->GetPrivateData(guid, &size, out.data())) && size == out.size();
}
struct DrawCode {
    std::vector<uint8_t> vs, ps, signature;
    uint32_t elements = 0;
    kf::Element element[kf::kMostElements] = {};
};

// The file's tables made of s.own (the game's own draws), slot by slot: only what each draw's own shaders read.
struct Planner {
    Shared& s;
    kf::File& f;
    DrawCode (&code)[kf::kDraws];
    uint64_t end = sizeof(kf::File);               // the file's end so far
    std::vector<ID3D11Buffer*> buffers;            // as f.head.buffer (s.own's references)
    std::vector<ID3D11ShaderResourceView*> views;  // as f.head.texture
    std::vector<uint32_t> firstMips;               // ... the largest mip of each taken
    std::string note;                              // why not, when it isn't a fixed text

    const char* Fail(const char* format, ...) {
        char line[256];
        va_list args;
        va_start(args, format);
        std::vsnprintf(line, sizeof(line), format, args);
        va_end(args);
        note = line;
        return note.c_str();
    }
    void Say(const char* draw, const char* slot, int i, const char* what, const char* then) {
        char line[288];
        std::snprintf(line, sizeof(line), "%s%s draw's %s slot %d (%s): %s", s.slots.empty() ? "" : "; ", draw, slot, i, what, then);
        s.slots += line;
    }

    // A buffer's number in the file (1 + which), taken once however often it's bound; 0: refused (note).
    uint32_t Buffer(ID3D11Buffer* b, uint32_t bind) {
        const bool constants = bind == kf::kBindConstants;
        for (size_t i = 0; i < buffers.size(); ++i)
            if (buffers[i] == b && constants == (f.head.buffer[i].bind == kf::kBindConstants)) {
                f.head.buffer[i].bind |= bind;
                return static_cast<uint32_t>(i) + 1;
            }
        D3D11_BUFFER_DESC d{};
        b->GetDesc(&d);
        if (!d.ByteWidth || d.ByteWidth > (constants ? 65536u : kMostMesh) || (constants && d.ByteWidth % 16) ||
            buffers.size() >= static_cast<size_t>(kf::kMostBuffers)) {
            Fail("a %s of %u bytes in its draw", constants ? "constant buffer" : "mesh's buffer", d.ByteWidth);
            return 0;
        }
        buffers.push_back(b);
        kf::Buffer& to = f.head.buffer[f.head.buffers++];
        to.bytes = d.ByteWidth;
        to.bind = bind;
        return f.head.buffers;
    }

    // A texture's number in the file, taken once; 0: not the material's own (why: what it is; dimension: its view's).
    uint32_t Texture(ID3D11ShaderResourceView* v, uint32_t lod, char (&why)[96], uint32_t& dimension) {
        D3D11_SHADER_RESOURCE_VIEW_DESC vd{};
        v->GetDesc(&vd);
        dimension = static_cast<uint32_t>(vd.ViewDimension);
        for (size_t i = 0; i < views.size(); ++i)
            if (views[i] == v)
                return static_cast<uint32_t>(i) + 1;
        if (vd.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D) {
            std::snprintf(why, sizeof(why), "%s",
                          dimension == 5 || dimension == 7     ? "an array"
                          : dimension == 9 || dimension == 10  ? "a cube"
                          : dimension == 8                     ? "a volume"
                          : dimension == 6                     ? "a multisampled one"
                          : dimension == 1 || dimension == 11  ? "a buffer"
                                                               : "of another kind");
            return 0;
        }
        ID3D11Resource* resource = nullptr;
        ID3D11Texture2D* texture = nullptr;
        v->GetResource(&resource);
        if (resource) {
            resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture));
            resource->Release();
        }
        if (!texture) {
            std::snprintf(why, sizeof(why), "its texture not to be had");
            return 0;
        }
        D3D11_TEXTURE2D_DESC d{};
        texture->GetDesc(&d);
        texture->Release();  // (its view, one of s.own's references, keeps it)
        const auto format = static_cast<uint32_t>(d.Format), viewFormat = static_cast<uint32_t>(vd.Format);
        uint32_t side = 0, block = 0, viewSide = 0, viewBlock = 0;
        char name[24];
        const char* what = nullptr;
        if (d.BindFlags & (D3D11_BIND_RENDER_TARGET | D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_UNORDERED_ACCESS))
            what = "one the game draws into";
        else if (d.ArraySize != 1 || (d.MiscFlags & D3D11_RESOURCE_MISC_TEXTURECUBE))
            what = "an array or a cube";
        else if (d.SampleDesc.Count != 1)
            what = "a multisampled one";
        else if (!kf::FormatOf(format, side, block) || !kf::FormatOf(viewFormat, viewSide, viewBlock) || side != viewSide || block != viewBlock)
            what = "of a format that isn't kept";
        else if (d.Usage == D3D11_USAGE_DYNAMIC && side != 4)
            what = "one the processor rewrites";  // (a block-compressed one never is, frame by frame: a material's own)
        if (what) {
            std::snprintf(why, sizeof(why), "%s, %ux%u %s", what, d.Width, d.Height, FormatName(format, name));
            return 0;
        }
        // The mips its view shows, from the largest the card has in its memory now.
        const uint32_t shown = std::min<uint32_t>(vd.Texture2D.MostDetailedMip, d.MipLevels - 1);
        const uint32_t last = shown + std::max<uint32_t>(std::min<uint32_t>(vd.Texture2D.MipLevels, d.MipLevels - shown), 1u) - 1;
        uint32_t first = std::min(std::max(shown, lod), last);
        const auto whole = [&](uint32_t m) {
            return side != 4 || (std::max<uint32_t>(d.Width >> m, 1u) % 4 == 0 && std::max<uint32_t>(d.Height >> m, 1u) % 4 == 0);
        };
        while (first > 0 && !whole(first))  // (a block-compressed texture's largest mip is whole blocks)
            --first;
        const uint32_t width = std::max<uint32_t>(d.Width >> first, 1u), height = std::max<uint32_t>(d.Height >> first, 1u), mips = last - first + 1;
        uint64_t bytes = 0;
        if (f.head.textures >= static_cast<uint32_t>(kf::kMostTextures) || !kf::ChainBytes(format, width, height, mips, bytes) || bytes > kMostTexture) {
            std::snprintf(why, sizeof(why), "more than is kept, %ux%u %s", width, height, FormatName(format, name));
            return 0;
        }
        views.push_back(v);
        firstMips.push_back(first);
        kf::Texture& t = f.head.texture[f.head.textures++];
        t.width = width, t.height = height, t.mips = mips, t.format = format, t.viewFormat = viewFormat;
        t.bytes = static_cast<uint32_t>(bytes);
        return f.head.textures;
    }

    const char* Constants(const gunhost::MadeCb (&from)[gunhost::MadeDraw::kCbs], const shaderdef::Reads* reads, bool pixel, kf::Cb (&to)[kf::kCbs], const char* draw) {
        for (int i = 0; i < kf::kCbs; ++i) {
            const gunhost::MadeCb& c = from[i];
            if (c.rule == Cb::kNone || (reads && !(reads->cbs & (1u << i))))
                continue;  // (a slot its shader doesn't read: an earlier draw's, left bound)
            kf::Cb& o = to[i];
            if (c.rule == Cb::kView || c.rule == Cb::kPalette) {
                o.rule = static_cast<uint32_t>(c.rule), o.bytes = c.size;
                continue;
            }
            if (!c.buffer)
                continue;
            o.buffer = Buffer(c.buffer, kf::kBindConstants);
            if (!o.buffer)
                return note.c_str();
            o.bytes = f.head.buffer[o.buffer - 1].bytes;
            // The pixel shader's $Globals: the light where that draw stood, written anew for each draw. Drawn from the kit: the pass's own there.
            const bool light = pixel && reads && reads->globals == i && reads->block;
            o.rule = static_cast<uint32_t>(light ? Cb::kPass : Cb::kOriginal);
            if (light)
                Say(draw, "pixel shader's constants", i, "its light there, the game's anew for each draw", "the arms' own of the pass, else as it was");
        }
        return nullptr;
    }

    static void Samplers(ID3D11SamplerState* const (&from)[gunhost::MadeDraw::kSamplers], const shaderdef::Reads* reads, kf::Sampler (&to)[kf::kSamplers]) {
        for (int i = 0; i < kf::kSamplers; ++i)
            if (from[i] && (!reads || (reads->samplers & (1u << i)))) {
                D3D11_SAMPLER_DESC desc{};
                from[i]->GetDesc(&desc);
                std::memcpy(to[i].desc, &desc, sizeof(desc));
                to[i].have = 1;
            }
    }

    const char* Code(const std::vector<uint8_t>& bytes, uint32_t& which) {
        if (bytes.size() < 32 || std::memcmp(bytes.data(), "DXBC", 4) != 0)
            return "a shader of its isn't compiled code as known";
        kf::Code& c = f.head.code[f.head.codes++];
        c.bytes = static_cast<uint32_t>(bytes.size());
        const uint64_t sum = shaderdef::SumOf(bytes.data(), bytes.size());
        c.sum[0] = static_cast<uint32_t>(sum), c.sum[1] = static_cast<uint32_t>(sum >> 32);
        which = f.head.codes;
        return kf::Place(end, c.bytes, c.at) ? nullptr : "more than a kit holds";
    }

    const char* Draw(int k, const char* name) {
        const gunhost::MadeDraw& m = s.own[k];
        kf::Draw& d = f.draw[k];
        const DrawCode& c = code[k];
        shaderdef::Reads vsReads, psReads;
        const shaderdef::Reads* const vsKnown = shaderdef::Read(c.vs.data(), c.vs.size(), vsReads) ? &vsReads : nullptr;
        const shaderdef::Reads* const psKnown = m.ps && shaderdef::Read(c.ps.data(), c.ps.size(), psReads) ? &psReads : nullptr;
        d.colour = m.pass.colour ? 1 : 0;
        d.count = m.count, d.start = m.start, d.base = m.base;
        d.topology = static_cast<uint32_t>(m.topology);
        d.elements = c.elements;
        std::memcpy(d.element, c.element, sizeof(d.element));
        if (const char* why = Code(c.vs, d.vs))
            return why;
        if (m.ps)
            if (const char* why = Code(c.ps, d.ps))
                return why;
        if (const char* why = Code(c.signature, d.signature))
            return why;
        d.ib = Buffer(m.ib, kf::kBindIndex);
        if (!d.ib)
            return note.c_str();
        d.ibFormat = static_cast<uint32_t>(m.ibFormat), d.ibOffset = m.ibOffset;
        for (uint32_t i = 0; i < d.elements; ++i) {  // (only the buffers its input layout reads: any other is an earlier draw's, left bound)
            const uint32_t slot = d.element[i].slot;
            if (slot >= static_cast<uint32_t>(kf::kVbs) || !m.vb[slot])
                return "its input layout reads a vertex buffer that isn't bound";
            if (d.vb[slot].buffer)
                continue;
            d.vb[slot] = {Buffer(m.vb[slot], kf::kBindVertex), m.stride[slot], m.offset[slot]};
            if (!d.vb[slot].buffer)
                return note.c_str();
        }
        if (const char* why = Constants(m.vsCb, vsKnown, false, d.vsCb, name))
            return why;
        if (m.ps)
            if (const char* why = Constants(m.psCb, psKnown, true, d.psCb, name))
                return why;
        for (int i = 0; i < kf::kVsSrvs; ++i) {
            if (!m.vsSrv[i] || (vsKnown && !((vsReads.textures | vsReads.buffers) & (1u << i))))
                continue;
            char why[96] = "";
            uint32_t dimension = 0;
            const uint32_t t = Texture(m.vsSrv[i], 0, why, dimension);
            if (!t)
                return Fail("its vertex shader reads slot %d, %s", i, why);
            d.vsSrv[i] = {kf::kSrvSaved, t, dimension};
        }
        for (int i = 0; m.ps && i < kf::kPsSrvs; ++i) {
            if (!m.psSrv[i] || (psKnown && !((psReads.textures | psReads.buffers) & (1u << i))))
                continue;
            char why[96] = "";
            uint32_t dimension = 0;
            const uint32_t t = Texture(m.psSrv[i], s.lod[k][i], why, dimension);
            if (t) {
                d.psSrv[i] = {kf::kSrvSaved, t, dimension};
                continue;
            }
            // (The pass's own there only where the shader reads one of that kind.)
            const bool reads = !psKnown || (psReads.buffers & (1u << i)) || psReads.dimension[i] == dimension;
            if (reads && dimension >= 1 && dimension <= 11)
                d.psSrv[i] = {kf::kSrvPass, 0, dimension};
            Say(name, "texture", i, why, d.psSrv[i].how ? "the arms' own of the pass there if it's of that kind, else nothing" : "not what its shader reads: nothing");
        }
        Samplers(m.vsSampler, vsKnown, d.vsSampler);
        if (m.ps)
            Samplers(m.psSampler, psKnown, d.psSampler);
        if (m.blend) {
            D3D11_BLEND_DESC desc{};
            m.blend->GetDesc(&desc);
            std::memcpy(d.blend, &desc, sizeof(desc));
            for (int i = 0; i < 8; ++i)
                d.blend[2 + i * 8 + 7] &= 0xFFu;  // (a byte's mask: the three after it are nobody's)
            d.haveBlend = 1;
        }
        std::memcpy(d.blendFactor, m.blendFactor, sizeof(d.blendFactor));
        d.sampleMask = m.sampleMask;
        if (m.depth) {
            D3D11_DEPTH_STENCIL_DESC desc{};
            m.depth->GetDesc(&desc);
            std::memcpy(d.depth, &desc, sizeof(desc));
            d.depth[4] &= 0xFFFFu;  // (two bytes' masks)
            d.haveDepth = 1;
        }
        d.stencilRef = m.stencilRef;
        if (m.rs) {
            D3D11_RASTERIZER_DESC desc{};
            m.rs->GetDesc(&desc);
            std::memcpy(d.raster, &desc, sizeof(desc));
            d.haveRaster = 1;
        }
        d.targets = std::min<uint32_t>(m.pass.targets, static_cast<uint32_t>(hostrules::kTargets));
        for (uint32_t i = 0; i < d.targets; ++i)
            d.format[i] = m.pass.format[i];
        d.depthFormat = m.pass.depthFormat, d.samples = m.pass.samples;
        std::memcpy(d.tail, m.tail, sizeof(d.tail));
        return nullptr;
    }
};

// The staging copies (unmapped already), the game's own draws and the file's bytes let go of.
void LetGoWork(Shared& s) {
    for (Piece& p : s.pieces) {
        SafeRelease(p.from);
        SafeRelease(p.staging);
    }
    s.pieces.clear();
    std::vector<uint8_t>().swap(s.image);
    for (gunhost::MadeDraw& m : s.own)
        gunhost::LetGo(m);
    s.step = Step::kRest;
    s.piece = 0, s.part = 0;
}

// The pass a draw is in, in words.
std::string PassText(uint32_t targets, const uint32_t* format, uint32_t depth, uint32_t samples) {
    std::string text = std::to_string(targets) + " targets";
    for (uint32_t i = 0; i < targets && i < static_cast<uint32_t>(hostrules::kTargets); ++i)
        text += (i ? "/" : " ") + std::to_string(format[i]);
    return text + ", depth " + std::to_string(depth) + ", samples " + std::to_string(samples);
}

// This PC's kit against the game as it draws its M67 now, and its code and layouts into code (the game's objects carry none in a run that had a kit).
// False: nothing to plan (said, or why).
bool AgainstKit(Shared& s, DrawCode (&code)[kf::kDraws], std::vector<uint64_t>& readers, const char*& why, bool& said) {
    const kf::File& was = *s.was;
    for (int k = 0; k < kf::kDraws; ++k) {
        const hostrules::Pass& now = s.own[k].pass;
        if (kf::SamePass(was.draw[k], now))
            continue;
        said = true;
        Forget(s);
        Log("Grenade kit: the game draws its M67 in another kind of pass now (its %s draw: %s; the kit's: %s): a graphics setting changed? The kit can't be drawn "
            "there: forgotten, learnt anew in the next run",
            k ? "depth" : "colour", PassText(now.targets, now.format, now.depthFormat, now.samples).c_str(),
            PassText(was.draw[k].targets, was.draw[k].format, was.draw[k].depthFormat, was.draw[k].samples).c_str());
        return false;
    }
    const auto sum = [&](uint32_t which) -> unsigned long long {
        return which ? static_cast<unsigned long long>(was.head.code[which - 1].sum[1]) << 32 | was.head.code[which - 1].sum[0] : 0ull;
    };
    for (int k = 0; k < kf::kDraws; ++k) {
        const unsigned long long vs = shaders::ChecksumOfVs(s.own[k].vs), ps = shaders::ChecksumOf(s.own[k].ps);
        if (sum(was.draw[k].vs) == vs && sum(was.draw[k].ps) == ps)
            continue;
        said = true;
        Log("Grenade kit: the game draws its M67's %s with other shaders here (%016llx and %016llx; the kit's %016llx and %016llx): the kit kept as it is",
            k ? "depth" : "colour", vs, ps, sum(was.draw[k].vs), sum(was.draw[k].ps));
        return false;
    }
    std::string no;
    if (s.bytes.empty() && !ReadKit(s, no)) {
        why = "the kit's file is gone, or no longer whole";
        return false;
    }
    const auto& f = *reinterpret_cast<const kf::File*>(s.bytes.data());
    const auto take = [&](uint32_t which, std::vector<uint8_t>& to) {
        if (which)
            to.assign(s.bytes.data() + f.head.code[which - 1].at, s.bytes.data() + f.head.code[which - 1].at + f.head.code[which - 1].bytes);
    };
    for (int k = 0; k < kf::kDraws; ++k) {
        take(f.draw[k].vs, code[k].vs), take(f.draw[k].ps, code[k].ps), take(f.draw[k].signature, code[k].signature);
        code[k].elements = f.draw[k].elements;
        std::memcpy(code[k].element, f.draw[k].element, sizeof(code[k].element));
    }
    if (f.head.readers) {
        const auto* list = reinterpret_cast<const uint64_t*>(s.bytes.data() + f.head.readersAt);
        readers.assign(list, list + f.head.readers);
    }
    std::vector<uint8_t>().swap(s.bytes);
    return true;
}

// The code and the layouts of the game's own draws as the creation hooks kept them, and the game's pixel shaders that read the same light block. False: some
// not there (said), or why.
bool FromHooks(Shared& s, DrawCode (&code)[kf::kDraws], std::vector<uint64_t>& readers, const char*& why, bool& said) {
    for (int k = 0; k < kf::kDraws; ++k) {
        const gunhost::MadeDraw& m = s.own[k];
        std::vector<uint8_t> layout;
        const char* missing = !Kept(m.vs, kCodeGuid, code[k].vs)           ? "vertex shader"
                              : m.ps && !Kept(m.ps, kCodeGuid, code[k].ps) ? "pixel shader"
                              : !Kept(m.layout, kLayoutGuid, layout)       ? "input layout"
                                                                           : nullptr;
        if (missing) {
            said = true;
            Log("Grenade kit: none this run: no code kept on the M67's %s (its %s draw's): the game made it before the mod watched, or past the most that's kept (%u "
                "shaders' and %u layouts' kept, %.1f MB); the next run learns it",
                missing, k ? "depth" : "colour", g_keptShaders.load(), g_keptLayouts.load(), Mb(g_keptBytes.load()));
            return false;
        }
        uint32_t n = 0;
        if (layout.size() > 4)
            std::memcpy(&n, layout.data(), 4);
        const size_t head = 4 + static_cast<size_t>(n) * sizeof(kf::Element);
        if (!n || n > static_cast<uint32_t>(kf::kMostElements) || layout.size() <= head) {
            why = "its input layout's elements weren't kept whole";
            return false;
        }
        code[k].elements = n;
        std::memcpy(code[k].element, layout.data() + 4, n * sizeof(kf::Element));
        code[k].signature.assign(layout.begin() + static_cast<std::ptrdiff_t>(head), layout.end());
    }
    shaderdef::Reads reads;
    if (shaderdef::Read(code[0].ps.data(), code[0].ps.size(), reads) && reads.block) {
        std::lock_guard lock(g_blocksMutex);
        for (const auto& [sum, block] : Blocks())
            if (block == reads.block)
                readers.push_back(sum);
    }
    std::sort(readers.begin(), readers.end());
    return true;
}

// The run's look at the game's own draws of its M67, their throw over: a kit planned of them where this PC has none (or one with smaller textures), its
// staging copies made. Null: the frame copies next. Else why not ("" with said set: said here already).
const char* PlanKit(Shared& s, bool& said) {
    const LARGE_INTEGER began = Clock();
    DrawCode code[kf::kDraws];
    std::vector<uint64_t> readers;
    const char* why = "";
    const bool again = s.have;
    s.slots.clear();
    if (!(again ? AgainstKit(s, code, readers, why, said) : FromHooks(s, code, readers, why, said)))
        return why;
    auto plan = std::make_unique<kf::File>();
    std::memset(plan.get(), 0, sizeof(kf::File));
    kf::Header& h = plan->head;
    Planner p{s, *plan, code};
    for (int k = 0; k < kf::kDraws; ++k)
        if (const char* no = p.Draw(k, k ? "its depth" : "its colour")) {
            s.slots = no;  // (kept past the planner's own text)
            return s.slots.c_str();
        }
    h.width = s.own[0].pass.width, h.height = s.own[0].pass.height;
    if (again && !kf::Better(*plan, *s.was)) {
        said = true;
        Log("Grenade kit: the game draws its M67 as the kit has it (its passes, its shaders, its textures no larger): kept as it is");
        return "";
    }
    for (uint32_t i = 0; i < h.buffers; ++i)
        if (!kf::Place(p.end, h.buffer[i].bytes, h.buffer[i].at))
            return "more than a kit holds";
    for (uint32_t i = 0; i < h.textures; ++i)
        if (!kf::Place(p.end, h.texture[i].bytes, h.texture[i].at))
            return "more than a kit holds";
    if (readers.size() > 65536)
        readers.resize(65536);
    h.readers = static_cast<uint32_t>(readers.size());
    if (h.readers && !kf::Place(p.end, static_cast<uint64_t>(h.readers) * 8, h.readersAt))
        return "more than a kit holds";
    s.image.assign(static_cast<size_t>((p.end + 15) / 16 * 16), 0);
    std::memcpy(s.image.data(), plan.get(), sizeof(kf::File));
    for (int k = 0; k < kf::kDraws; ++k) {
        const auto put = [&](uint32_t which, const std::vector<uint8_t>& from) {
            if (which)
                std::memcpy(s.image.data() + h.code[which - 1].at, from.data(), from.size());
        };
        put(plan->draw[k].vs, code[k].vs), put(plan->draw[k].ps, code[k].ps), put(plan->draw[k].signature, code[k].signature);
    }
    if (h.readers)
        std::memcpy(s.image.data() + h.readersAt, readers.data(), readers.size() * 8);
    // The staging copies the card fills.
    ID3D11Device* device = nullptr;
    s.own[0].vs->GetDevice(&device);
    struct Let {
        ID3D11Device*& d;
        ~Let() { SafeRelease(d); }
    } let{device};
    if (!device || (device->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED))
        return "the game's device is made for one thread";
    MakingNow making;
    s.pieces.reserve(h.buffers + h.textures);
    for (uint32_t i = 0; i < h.buffers; ++i) {
        Piece& q = s.pieces.emplace_back();
        q.from = Ref(static_cast<ID3D11Resource*>(p.buffers[i]));
        q.part[0].at = h.buffer[i].at, q.part[0].row = h.buffer[i].bytes, q.part[0].rows = 1;
        const D3D11_BUFFER_DESC desc{h.buffer[i].bytes, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0};
        ID3D11Buffer* staging = nullptr;
        if (FAILED(device->CreateBuffer(&desc, nullptr, &staging)) || !staging)
            return "a staging buffer couldn't be made";
        q.staging = staging;
    }
    for (uint32_t i = 0; i < h.textures; ++i) {
        const kf::Texture& t = h.texture[i];
        Piece& q = s.pieces.emplace_back();
        p.views[i]->GetResource(&q.from);
        q.texture = true;
        q.firstMip = p.firstMips[i];
        q.parts = t.mips;
        uint32_t at = t.at;
        for (uint32_t m = 0; m < t.mips; ++m) {
            kf::Mip mip{};
            kf::MipOf(t.format, t.width, t.height, m, mip);
            q.part[m].at = at, q.part[m].row = mip.row, q.part[m].rows = mip.rows;
            at += mip.row * mip.rows;
        }
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = t.width, desc.Height = t.height, desc.MipLevels = t.mips, desc.ArraySize = 1;
        desc.Format = static_cast<DXGI_FORMAT>(t.format);
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ID3D11Texture2D* staging = nullptr;
        if (!q.from || FAILED(device->CreateTexture2D(&desc, nullptr, &staging)) || !staging)
            return "a staging texture couldn't be made";
        q.staging = staging;
    }
    s.planMs = Ms(began);
    return nullptr;
}

// Where the run stands once a save came to nothing, or is over.
Stage After(const Shared& s, bool saved) {
    return saved ? Stage::kSaved : s.have ? (g_adopted.load() ? Stage::kAdopted : Stage::kReady) : Stage::kGivenUp;
}

void Plan(Shared& s) {
    // (The run's one try: the code kept on the game's objects isn't asked for again, and no more of it is kept.)
    m67kit::g_learning.store(false, std::memory_order_relaxed);
    bool said = false;
    std::string why;
    bool planned = false;
    try {
        const char* no = PlanKit(s, said);
        planned = !no;
        why = no ? no : "";
    } catch (const std::bad_alloc&) {
        why = "not enough memory for it";
    }
    DropBlocks();
    if (!planned) {
        LetGoWork(s);
        Set(After(s, false));
        if (!said)
            Log("Grenade kit: none saved this run: %s", why.c_str());
        return;
    }
    Log("Grenade kit: the game's own M67 drawn and its throw over (%u of its shaders' code kept this run, %u layouts', %.1f MB): read back from the card now; as it "
        "was drawn but for %s",
        g_keptShaders.load(), g_keptLayouts.load(), Mb(g_keptBytes.load()), s.slots.empty() ? "nothing" : s.slots.c_str());
    Set(Stage::kSaving);
    s.worstMs = 0.0;
    s.workFrames = 0;
    s.failed = false;
    s.piece = 0, s.part = 0;
    s.step = Step::kCopy;
}

// ---------------------------------------------------------------- the thread's: the file written
void Write(Shared& s) {
    const LARGE_INTEGER began = Clock();
    for (const Piece& p : s.pieces)
        for (uint32_t i = 0; i < p.parts; ++i) {
            const Piece::Part& part = p.part[i];
            uint8_t* to = s.image.data() + part.at;
            for (uint32_t r = 0; r < part.rows; ++r)
                std::memcpy(to + static_cast<size_t>(r) * part.row, part.data + static_cast<size_t>(r) * part.pitch, part.row);
        }
    s.step = Step::kUnmap;  // (the frame lets the card's copies go next, whatever comes of the file)
    s.piece = 0, s.part = 0;
    s.failed = true;  // ... till it's written
    kf::Seal(s.image.data(), s.image.size(), s.stamp);
    if (const char* why = kf::Check(s.image.data(), s.image.size(), s.stamp)) {
        Log("Grenade kit: none saved this run: what was made of it doesn't hold together (%s)", why);
        return;
    }
    std::string no;
    const std::wstring* in = nullptr;
    for (const std::wstring* file : {&s.file, &s.other}) {
        if (file->empty() || in)
            continue;
        const size_t slash = file->find_last_of(L'\\');
        DWORD e = slash == std::wstring::npos ? 0 : soundsdir::MakeFolder(file->substr(0, slash));
        if (!e)
            e = soundsdir::WriteWhole(*file, s.image.data(), s.image.size());
        if (!e)
            in = file;
        else
            no += (no.empty() ? "" : "; ") + std::string(Where(s, *file)) + ": " + soundsdir::ErrorWords(e);
    }
    if (!in) {
        Log("Grenade kit: none saved this run: nowhere to write it (%s)", no.c_str());
        return;
    }
    s.at = *in;
    // (One kit on this PC: an older one left in the other place would be read before this one, or outlive this one's being forgotten.)
    if (const std::wstring& older = in == &s.file ? s.other : s.file; !older.empty())
        DeleteFileW(older.c_str());
    const bool again = s.have;
    s.have = true;
    s.failed = false;
    s.was = std::make_unique<kf::File>(*reinterpret_cast<const kf::File*>(s.image.data()));
    g_saves.fetch_add(1);
    Log("Grenade kit: %s %s%s%s%s: the game's own M67, %s; planned in %.1f ms and written in %.1f ms on the mod's own thread, copied and read back over %u frames, "
        "at most %.0f us of one; every later run shows its first grenade in the hand (the file deleted: forgotten)",
        again ? "saved again, its textures larger now, to" : "saved to", Where(s, s.at), no.empty() ? "" : " (not ", no.c_str(), no.empty() ? "" : ")",
        Describe(*s.was).c_str(), s.planMs, Ms(began), s.workFrames, s.worstMs * 1000.0);
}

// ---------------------------------------------------------------- the thread
void Run(Shared& s, Job job) {
    const char* why = "something unexpected";
    try {
        switch (job) {
        case Job::kRead: Read(s); break;
        case Job::kMake: Make(s); break;
        case Job::kPlan: Plan(s); break;
        case Job::kWrite: Write(s); break;
        default: break;
        }
        return;
    } catch (const std::bad_alloc&) {
        why = "not enough memory";
    } catch (...) {
    }
    // (Whatever it was at is let go of: a grenade in the hand as before the kit, and the game goes on.)
    m67kit::g_learning.store(false, std::memory_order_relaxed);
    std::vector<uint8_t>().swap(s.bytes);
    if (job == Job::kWrite) {
        s.failed = true;
        s.step = Step::kUnmap, s.piece = 0, s.part = 0;
    } else if (job == Job::kPlan) {
        LetGoWork(s);
    } else if (job == Job::kMake) {
        LetGoMade(s);
    }
    s.settled = true;
    s.makes = 99;
    Set(Stage::kGivenUp);
    Log("Grenade kit: given up this run: %s", why);
}

void Thread() {
    for (;;) {
        Job job;
        {
            std::unique_lock lock(g_jobMutex);
            Wake().wait(lock, [] { return g_job != Job::kNone; });
            job = g_job;
            g_job = Job::kNone;
        }
        Run(S(), job);
        S().nextLook = 0;  // (the frame looks at what came of it at once)
        g_busy.store(false, std::memory_order_release);
    }
}

// The turn given to the thread, with a job. False: no thread to be had.
bool Post(Job job) {
    {
        std::lock_guard lock(g_jobMutex);
        if (!g_thread) {
            try {
                std::thread(&Thread).detach();
                g_thread = true;
            } catch (...) {
                return false;
            }
        }
        g_busy.store(true, std::memory_order_release);
        g_job = job;
    }
    Wake().notify_one();
    return true;
}
void NoThread(Shared& s) {
    m67kit::g_learning.store(false, std::memory_order_relaxed);
    s.settled = true;
    s.looked = true;
    s.makes = 99;
    Set(Stage::kGivenUp);
    Log("Grenade kit: no thread to be had for it: a grenade in the hand as without it till the game draws its own");
}

// ---------------------------------------------------------------- the frame's: the card's copies
void Unmapping(Shared& s, bool failed) {
    s.failed = failed;
    s.step = Step::kUnmap;
    s.piece = 0, s.part = 0;
}

void CopySome(Shared& s, ID3D11DeviceContext* ctx, unsigned long long now) {
    ID3D11Predicate* predicate = nullptr;
    BOOL value = FALSE;
    ctx->GetPredication(&predicate, &value);  // (a copy is left undone under a predicate that says so)
    if (predicate)
        ctx->SetPredication(nullptr, FALSE);
    uint32_t spent = 0;
    while (s.piece < s.pieces.size() && spent < kCopyBytes) {
        Piece& p = s.pieces[s.piece];
        const Piece::Part& part = p.part[s.part];
        if (p.texture)
            ctx->CopySubresourceRegion(p.staging, s.part, 0, 0, 0, p.from, p.firstMip + s.part, nullptr);
        else
            ctx->CopyResource(p.staging, p.from);
        spent += part.row * part.rows;
        if (++s.part >= p.parts)
            s.part = 0, ++s.piece;
    }
    if (predicate) {
        ctx->SetPredication(predicate, value);
        predicate->Release();
    }
    if (s.piece >= s.pieces.size()) {
        s.step = Step::kMap;
        s.piece = 0, s.part = 0;
        s.frames = 0;
        s.since = now;
    }
}

void MapSome(Shared& s, ID3D11DeviceContext* ctx, gunhost::MapFn map, unsigned long long now) {
    if (++s.frames < kMapAfter)
        return;
    for (int n = 0; n < kMapsAFrame && s.piece < s.pieces.size(); ++n) {
        Piece& p = s.pieces[s.piece];
        Piece::Part& part = p.part[s.part];
        D3D11_MAPPED_SUBRESOURCE mapped{};
        const HRESULT hr = map(ctx, p.staging, s.part, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
        if (hr == DXGI_ERROR_WAS_STILL_DRAWING && now - s.since < kReadBackMs)
            return;  // (the card isn't there yet: the next frame)
        if (FAILED(hr) || !mapped.pData) {
            Log("Grenade kit: none saved this run: the card's copies couldn't be read back (0x%08X)", static_cast<unsigned>(hr));
            Unmapping(s, true);
            return;
        }
        part.data = static_cast<const uint8_t*>(mapped.pData);
        part.pitch = p.texture ? mapped.RowPitch : part.row;
        part.mapped = true;
        if (++s.part >= p.parts)
            s.part = 0, ++s.piece;
    }
    if (s.piece >= s.pieces.size() && !Post(Job::kWrite))
        Unmapping(s, true);
}

void UnmapSome(Shared& s, ID3D11DeviceContext* ctx, gunhost::UnmapFn unmap) {
    for (int n = 0; n < kMapsAFrame && s.piece < s.pieces.size(); ++n) {
        Piece& p = s.pieces[s.piece];
        Piece::Part& part = p.part[s.part];
        if (part.mapped)
            unmap(ctx, p.staging, s.part);
        part.mapped = false;
        part.data = nullptr;
        if (++s.part >= p.parts)
            s.part = 0, ++s.piece;
    }
    if (s.piece < s.pieces.size())
        return;
    const bool saved = !s.failed;
    s.failed = false;
    LetGoWork(s);
    Set(After(s, saved));
}

// The run's own draws of the game's M67 taken out of gunhost (references, nothing more), each pixel shader texture's largest mip in the card's memory read.
bool TakeGames(Shared& s, ID3D11DeviceContext* ctx) {
    gunhost::MadeDraw all[4];
    const int n = gunhost::TakeOwn(m67kit::kKind, all, 4);
    bool have[kf::kDraws] = {};
    for (int i = 0; i < n; ++i) {
        const int k = all[i].pass.colour ? 0 : 1;
        if (have[k]) {
            gunhost::LetGo(all[i]);
        } else {
            s.own[k] = all[i];  // (its references with it)
            have[k] = true;
        }
    }
    std::memset(s.lod, 0, sizeof(s.lod));
    for (int k = 0; k < kf::kDraws; ++k)
        for (int i = 0; i < kf::kPsSrvs; ++i) {
            ID3D11Resource* resource = nullptr;
            if (s.own[k].psSrv[i])
                s.own[k].psSrv[i]->GetResource(&resource);
            if (!resource)
                continue;
            D3D11_RESOURCE_DIMENSION kind = D3D11_RESOURCE_DIMENSION_UNKNOWN;
            resource->GetType(&kind);
            if (kind == D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
                D3D11_TEXTURE2D_DESC d{};
                static_cast<ID3D11Texture2D*>(resource)->GetDesc(&d);
                if (d.MiscFlags & D3D11_RESOURCE_MISC_RESOURCE_CLAMP) {
                    const float lod = ctx->GetResourceMinLOD(resource);
                    s.lod[k][i] = static_cast<uint8_t>(lod > 0.0f && lod < 32.0f ? std::ceil(lod) : 0.0f);
                }
            }
            resource->Release();
        }
    return have[0] && have[1];
}

void Look(Shared& s, ID3D11Device* device, ID3D11DeviceContext* ctx, bool wanted, unsigned long long now) {
    if (!wanted) {
        // grenades.txt "grenades 0", "show 0" or "first 0": nothing of it made, kept or drawn.
        m67kit::g_learning.store(false, std::memory_order_relaxed);
        if (s.haveMade) {
            gunhost::DropMade(m67kit::kKind);
            LetGoMade(s);
            Log("Grenade kit: let go of (grenades.txt doesn't ask for the run's first take)");
        }
        s.makes = 0;
        s.anything = false;
        Set(Stage::kOff);
        return;
    }
    if (!s.anything && s.looked) {  // (asked for again)
        const bool learn = !s.have && !s.settled && !g_noLayouts.load();
        m67kit::g_learning.store(learn, std::memory_order_relaxed);
        Set(learn ? Stage::kLearning : After(s, false));
    }
    s.anything = true;
    if (!s.looked) {
        m67kit::g_learning.store(!g_noLayouts.load(), std::memory_order_relaxed);
        Set(Stage::kReading);
        Log("Grenade kit: asked for after the game's start (grenades.txt): no code is kept of a shader made before now, so without a kit on this PC the next run may "
            "be the one that learns");
        if (!Post(Job::kRead))
            NoThread(s);
        return;
    }
    if (s.device && s.device != device) {
        // The game's graphics device is another one: what was made is the old one's.
        gunhost::DropMade(m67kit::kKind);
        LetGoMade(s);
        s.makes = 0;
        s.adoptedSaid = false;
        Log("Grenade kit: the game has another graphics device now: its draws made again on that one");
    }
    const gunhost::OwnKept own = gunhost::Own(m67kit::kKind);
    if (own.colour && own.depth && g_adopted.load(std::memory_order_relaxed)) {
        g_adopted.store(false, std::memory_order_release);  // (both of the kit's replaced by the game's own: gunhost let them go)
        Log("Grenade kit: the game's own M67 drawn this run, kept in its place: the kit's draws let go of");
    }
    if (s.have && !own.colour && !own.depth) {
        if (s.haveMade) {
            if (!gunhost::KeptAsDrawn(m67kit::kKind) && gunhost::Adopt(m67kit::kKind, s.device, s.made, kf::kDraws, now)) {
                g_adopted.store(true, std::memory_order_release);
                g_adoptions.fetch_add(1, std::memory_order_release);
                Set(Stage::kAdopted);
                Log("Grenade kit: adopted%s: a grenade taken now shows in the hand before the game has drawn its own",
                    s.adoptedSaid ? " again (what was kept had been let go of: weapon.txt \"lyinghost 0\")" : "");
                s.adoptedSaid = true;
            }
        } else if (s.makes < 2) {
            ++s.makes;
            s.device = Ref(device);
            if (!Post(Job::kMake)) {
                SafeRelease(s.device);
                NoThread(s);
            }
            return;
        }
    }
    s.nextLook = now + (s.settled || s.haveMade ? kLaterMs : kLookMs);
    if (s.settled)
        return;
    if (!s.have && g_noLayouts.load()) {
        s.settled = true;  // (CreateInputLayout not hooked after the file was read, shaders.cpp said so: nothing to learn from, the throw's draws left alone)
        Set(Stage::kGivenUp);
        return;
    }
    const unsigned long long quiet = now > own.notedAt ? now - own.notedAt : 0;
    if (!own.colour || !own.depth) {
        if ((own.colour || own.depth) && quiet >= 5 * m67kit::kQuietMs && !s.halfSaid) {
            s.halfSaid = true;
            Log("Grenade kit: only the M67's %s draw of the game's could be kept so far: nothing saved till both are", own.colour ? "colour" : "depth");
        }
        return;
    }
    if (quiet < m67kit::kQuietMs)
        return;  // (the throw still on, or only just over)
    s.settled = true;
    if (!TakeGames(s, ctx)) {
        LetGoWork(s);
        s.settled = false;  // (let go of in between: looked at again)
        return;
    }
    if (!Post(Job::kPlan)) {
        LetGoWork(s);
        NoThread(s);
    }
}

// Whether a frame has anything to do for it now.
bool Due(const Shared& s, bool wanted, unsigned long long now) {
    return s.begun && (s.step != Step::kRest || ((wanted || s.anything) && now >= s.nextLook));
}

}  // namespace

namespace m67kit {

// ---------------------------------------------------------------- the creation hooks' part

void NoteShader(ID3D11DeviceChild* shader, const void* code, size_t size, uint64_t sum, bool pixel) {
    if (!shader || !code || !size || size > kMostKept)
        return;
    const auto bytes = static_cast<uint32_t>(size);
    if (g_keptBytes.fetch_add(bytes, std::memory_order_relaxed) + bytes > kMostKept) {
        g_keptBytes.fetch_sub(bytes, std::memory_order_relaxed);
        if (!g_fullSaid.exchange(true))
            Log("Grenade kit: %u shaders' code kept, %.1f MB, the most it keeps: none of a shader made from now on", g_keptShaders.load(), Mb(g_keptBytes.load()));
        return;
    }
    if (FAILED(shader->SetPrivateData(kCodeGuid, bytes, code))) {
        g_keptBytes.fetch_sub(bytes, std::memory_order_relaxed);
        return;
    }
    g_keptShaders.fetch_add(1, std::memory_order_relaxed);
    shaderdef::Reads reads;
    if (pixel && sum && shaderdef::Read(code, size, reads) && reads.block) {
        try {
            std::lock_guard lock(g_blocksMutex);
            Blocks()[sum] = reads.block;
        } catch (...) {  // (no room: that shader isn't known to read it)
        }
    }
}

void NoteLayout(ID3D11InputLayout* layout, const D3D11_INPUT_ELEMENT_DESC* elements, UINT count, const void* code, size_t size) {
    if (!layout || !elements || !count || count > static_cast<UINT>(kf::kMostElements) || !code || !size)
        return;
    ID3DBlob* signature = nullptr;
    try {
        // (The signature alone, out of the vertex shader the game names: what making the layout again asks for.)
        const void* bytes = code;
        size_t length = size;
        if (SUCCEEDED(D3DGetInputSignatureBlob(code, size, &signature)) && signature)
            bytes = signature->GetBufferPointer(), length = signature->GetBufferSize();
        std::vector<uint8_t> kept(4 + count * sizeof(kf::Element) + length, 0);
        const uint32_t n = count;
        std::memcpy(kept.data(), &n, 4);
        bool whole = true;
        for (UINT i = 0; i < count && whole; ++i) {
            const D3D11_INPUT_ELEMENT_DESC& e = elements[i];
            kf::Element o{};
            const size_t name = e.SemanticName ? std::strlen(e.SemanticName) : sizeof(o.name);
            whole = name < sizeof(o.name);
            if (!whole)
                break;
            std::memcpy(o.name, e.SemanticName, name);
            o.index = e.SemanticIndex, o.format = static_cast<uint32_t>(e.Format), o.slot = e.InputSlot, o.offset = e.AlignedByteOffset;
            o.perInstance = e.InputSlotClass == D3D11_INPUT_PER_INSTANCE_DATA ? 1 : 0, o.step = e.InstanceDataStepRate;
            std::memcpy(kept.data() + 4 + i * sizeof(o), &o, sizeof(o));
        }
        std::memcpy(kept.data() + 4 + count * sizeof(kf::Element), bytes, length);
        const auto total = static_cast<uint32_t>(kept.size());
        if (whole && total <= kMostKept && g_keptBytes.load(std::memory_order_relaxed) <= kMostKept - total &&
            SUCCEEDED(layout->SetPrivateData(kLayoutGuid, total, kept.data()))) {
            g_keptBytes.fetch_add(total, std::memory_order_relaxed);
            g_keptLayouts.fetch_add(1, std::memory_order_relaxed);
        }
    } catch (...) {  // (no room for it: that layout isn't known)
    }
    SafeRelease(signature);
}

void NoLayoutHook() {
    g_noLayouts = true;
    g_learning.store(false, std::memory_order_relaxed);
}

bool Making() {
    return t_making;
}

// ---------------------------------------------------------------- the start

void Begin(uint32_t stamp, bool wanted) {
    std::wstring file, other;
    try {
        std::vector<wchar_t> path(32768);
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&Thread), &self);
        const DWORD n = GetModuleFileNameW(self, path.data(), static_cast<DWORD>(path.size()));
        const std::wstring whole(path.data(), n < path.size() ? n : 0);
        if (const size_t slash = whole.find_last_of(L'\\'); slash != std::wstring::npos)
            file = whole.substr(0, slash) + L"\\m67\\kit.bin";
        if (const std::wstring root = soundsdir::UserRoot(); !root.empty())
            other = root + L"\\m67\\kit.bin";
    } catch (...) {
        return;
    }
    BeginAt(stamp, wanted, file, other);
}

void BeginAt(uint32_t stamp, bool wanted, const std::wstring& file, const std::wstring& other) {
    try {
        Shared& s = S();
        s.stamp = stamp;
        s.file = file, s.other = other;
        s.begun = stamp != 0 && !file.empty();
        if (!s.begun) {
            if (wanted)
                Log("Grenade kit: none: %s", stamp ? "the mod's own folder isn't known" : "the game's build isn't known");
            return;
        }
        if (!wanted)
            return;  // (nothing read, kept or made till grenades.txt asks for it)
        s.anything = true;
        Set(Stage::kReading);
        g_learning.store(true, std::memory_order_relaxed);  // (till the file is read: the game may make its first shaders before)
        if (!Post(Job::kRead))
            NoThread(s);
    } catch (...) {
        g_learning.store(false, std::memory_order_relaxed);
    }
}

// ---------------------------------------------------------------- the frame's end

void OnPresent(IDXGISwapChain* swap, gunhost::MapFn map, gunhost::UnmapFn unmap, bool wanted) {
    if (!swap || g_busy.load(std::memory_order_acquire))
        return;
    const unsigned long long now = GetTickCount64();
    if (!Due(S(), wanted, now))
        return;
    ID3D11Device* device = nullptr;
    if (FAILED(swap->GetDevice(IID_PPV_ARGS(&device))) || !device)
        return;
    OnFrame(device, map, unmap, wanted, now);
    device->Release();
}

void OnFrame(ID3D11Device* device, gunhost::MapFn map, gunhost::UnmapFn unmap, bool wanted, unsigned long long now) {
    if (!device || !map || !unmap || g_busy.load(std::memory_order_acquire))
        return;
    Shared& s = S();
    if (!Due(s, wanted, now))
        return;
    const LARGE_INTEGER began = Clock();
    ID3D11DeviceContext* ctx = nullptr;
    device->GetImmediateContext(&ctx);
    if (!ctx)
        return;
    const bool work = s.step != Step::kRest;
    try {
        switch (s.step) {
        case Step::kCopy: CopySome(s, ctx, now); break;
        case Step::kMap: MapSome(s, ctx, map, now); break;
        case Step::kUnmap: UnmapSome(s, ctx, unmap); break;
        default:
            s.nextLook = now + kLookMs;
            Look(s, device, ctx, wanted, now);
            break;
        }
    } catch (...) {
        // (A lock, or a kept draw's memory: nothing more of the kit this run, and the game's frame goes on.)
        g_learning.store(false, std::memory_order_relaxed);
        if (!g_busy.load(std::memory_order_acquire))
            s.settled = true, s.makes = 99;
    }
    ctx->Release();
    const double ms = Ms(began);
    if (work && !g_busy.load(std::memory_order_acquire)) {
        s.worstMs = std::max(s.worstMs, ms);
        ++s.workFrames;
    }
    const auto us = static_cast<uint32_t>(ms * 1000.0);
    uint32_t was = g_worstFrameUs.load(std::memory_order_relaxed);
    while (us > was && !g_worstFrameUs.compare_exchange_weak(was, us, std::memory_order_relaxed)) {
    }
}

// ---------------------------------------------------------------- drawn from it

bool Adopted() {
    return g_adopted.load(std::memory_order_acquire);
}

uint32_t Adoptions() {
    return g_adoptions.load(std::memory_order_acquire);
}

bool SameBlock(ID3D11PixelShader* ps) {
    if (!g_adopted.load(std::memory_order_acquire))
        return false;
    const uint64_t sum = shaders::ChecksumOf(ps);
    if (!sum)
        return false;
    std::lock_guard lock(g_readersMutex);
    return std::binary_search(Readers().begin(), Readers().end(), sum);
}

void Drawn(bool passBlock) {
    if (g_drawnSaid.load(std::memory_order_relaxed) || g_drawnSaid.exchange(true, std::memory_order_relaxed))
        return;
    Log("Grenade kit: the run's first grenade in the hand drawn from it: the game hasn't drawn its own M67 yet this run (its light: %s)",
        passBlock ? "the arms' own there" : "as it was when the kit was made: the arms' draw of this pass doesn't read it the same way");
}

void NotDrawn(const char* why) {
    if (!g_adopted.load(std::memory_order_relaxed) || g_drawnSaid.load(std::memory_order_relaxed) || g_notDrawnSaid.load(std::memory_order_relaxed))
        return;
    if (g_notDrawn.fetch_add(1, std::memory_order_relaxed) < kNotDrawnSaid || g_notDrawnSaid.exchange(true, std::memory_order_relaxed))
        return;
    Log("Grenade kit: a grenade in the hand for %u passes and not one of them drawn from the kit: %s", kNotDrawnSaid, why ? why : "");
}

// ---------------------------------------------------------------- the test's

Stage Now() {
    return static_cast<Stage>(g_stage.load(std::memory_order_relaxed));
}

Counts TakeCounts() {
    Counts c;
    c.shaders = g_keptShaders.load(), c.layouts = g_keptLayouts.load(), c.bytes = g_keptBytes.load();
    c.reads = g_reads.load(), c.makes = g_makes.load(), c.saves = g_saves.load(), c.refusals = g_refusals.load();
    c.worstFrameMs = g_worstFrameUs.exchange(0) / 1000.0;
    return c;
}

bool Busy() {
    return g_busy.load(std::memory_order_acquire);
}

void StartOver() {
    while (Busy())
        Sleep(1);
    Shared& s = S();
    g_learning = false;
    g_adopted = false;
    g_noLayouts = g_fullSaid = g_drawnSaid = g_notDrawnSaid = false;
    g_keptBytes = g_keptShaders = g_keptLayouts = g_notDrawn = 0;
    g_reads = g_makes = g_saves = g_refusals = g_adoptions = 0;
    DropBlocks();
    {
        std::lock_guard lock(g_readersMutex);
        Readers().clear();
    }
    LetGoWork(s);
    LetGoMade(s);
    s = Shared{};
    Set(Stage::kOff);
}

}  // namespace m67kit
