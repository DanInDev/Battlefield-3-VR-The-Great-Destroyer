#include "thermalview.h"

#include <windows.h>
#include <MinHook.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cmath>
#include <mutex>
#include <string>
#include <thread>

#include "camera.h"
#include "gamebuild.h"
#include "gunshaders.h"
#include "irnvsight.h"
#include "log.h"
#include "postpin.h"
#include "shadercache.h"
#include "thermallook.h"

namespace {

// ---- The words, as last read (weapon.txt's thread writes them, the drawing threads read them) ----
std::atomic<int> g_look{thermallook::kBuiltIn}, g_color{0};
std::atomic<float> g_gain{1.0f};
std::atomic<bool> g_force{false}, g_fog{false}, g_log{false}, g_eyes{thermallook::Words{}.eyes};

uint32_t Tick() {  // milliseconds, never 0 (0: never)
    const uint32_t t = GetTickCount();
    return t ? t : 1;
}
using thermallook::Within;

// ---- The lens shader with the look, both its forms (0 the eye's own picture magnified, 1 the second renderer's), compiled once on a thread of its own ----
constexpr D3D_SHADER_MACRO kThermal[] = {{"THERMAL", "1"}, {nullptr, nullptr}};
constexpr D3D_SHADER_MACRO kThermalOwn[] = {{"OWN_PICTURE", "1"}, {"THERMAL", "1"}, {nullptr, nullptr}};
std::atomic<bool> g_started{false}, g_ready[2];
std::mutex g_shaderMutex;
ID3DBlob* g_code[2] = {};          // under g_shaderMutex
ID3D11PixelShader* g_made[2] = {};  // under g_shaderMutex
bool g_refused[2] = {};             // (the card wouldn't make it: under g_shaderMutex)
std::atomic<bool> g_isMade[2];

void CompileThread() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
    const ULONGLONG from = GetTickCount64();
    static const std::string text = std::string(thermallook::kHlsl) + gunshaders::kScopeZoom;
    int good = 0;
    for (int own = 1; own >= 0; --own) {
        const shadercache::Shader shader{"thermal scope", text.c_str(), text.size(), "PS", "ps_5_0", own ? kThermalOwn : kThermal, D3DCOMPILE_OPTIMIZATION_LEVEL3};
        std::string error;
        ID3DBlob* code = shadercache::Get(shader, &error);
        if (!code) {
            Log("Thermal: its lens shader (%s) doesn't compile, that glass stays as ever: %s", own ? "the scope's own picture" : "the eye's picture", error.c_str());
            continue;
        }
        {
            std::lock_guard lock(g_shaderMutex);
            g_code[own] = code;
        }
        g_ready[own].store(true, std::memory_order_release);
        ++good;
    }
    if (good)
        Log("Thermal: its shaders ready after %llu ms", GetTickCount64() - from);
}

// ---- What the eyes' tone map does ----
std::atomic<int> g_method{-1};     // its method (-1: not known)
std::atomic<float> g_cap{0.0f};    // the level's most exposure (0: not known)

enum Source { kFromToneMap, kFromCap, kFromNothing };
const char* SourceWords(int source) { return source == kFromToneMap ? "the eye's tone map" : source == kFromCap ? "the level's cap: the glass may be too dark" : "not known, a guess"; }

float EyeExposure(int eye, int& source) {
    float e = 0.0f;
    if (postpin::EyeExposure(eye, e)) {
        source = kFromToneMap;
        return thermallook::SaneExposure(e);
    }
    const float cap = g_cap.load(std::memory_order_relaxed);
    if (std::isfinite(cap) && cap > 0.0f) {
        source = kFromCap;
        return thermallook::SaneExposure(cap);
    }
    source = kFromNothing;
    return thermallook::kNoExposure;
}

// ---- The scope's own picture's environment (BeforeSetup, on the game's threads: atomics only) ----
std::atomic<bool> g_lit{false};                       // the last one written
std::atomic<uint32_t> g_litAt{0};                     // when one last was
std::atomic<const char*> g_why{nullptr};              // why the last one asked for wasn't
std::atomic<int> g_entry{-1}, g_params{0};            // FLIRData's place, of how many
std::atomic<uint32_t> g_writes{0};                    // for "thermallog"
std::atomic<uint32_t> g_thermalAt{0}, g_plainAt{0};   // when a thermal lens, and a plain magnified one, were last looked into
std::atomic<uint32_t> g_dueAt[2];                     // ... an eye's thermal one with a picture of its own coming (0: not)
std::atomic<bool> g_sightSeen{false};                 // ... the night sight's own ever (not a test's)

bool ReadName(const char* from, char* out, size_t size) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (reinterpret_cast<uintptr_t>(from) < 0x10000 || !VirtualQuery(from, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
        return false;
    __try {
        for (size_t i = 0; i + 1 < size; ++i) {
            out[i] = from[i];
            if (!from[i])
                return true;
        }
        out[size - 1] = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// The thermal environment wanted in the scope's own picture now: the look asked for, its shader there to turn the heat key into a picture (a plain lens
// would show magenta men), a thermal lens looked into this moment and no plain one since.
bool Active() {
    if (g_look.load(std::memory_order_relaxed) != 2 || !g_isMade[1].load(std::memory_order_acquire))
        return false;
    const uint32_t thermal = g_thermalAt.load(std::memory_order_relaxed), plain = g_plainAt.load(std::memory_order_relaxed);
    return Within(Tick(), thermal, 120) && (!plain || static_cast<int32_t>(thermal - plain) > 0);
}

// ---- The eyes kept out of the game's own thermal zoom (weapon.txt "thermaleyes"): the game's blend of its environments, hooked at the first look at a night
// sight with the look on: a game without one never has it ----
// Its one caller (00FB97D5 in the first build) takes nothing back from it.
constexpr gamebuild::Va kBlendAt = 0x01797FD0;
constexpr uint8_t kBlendStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0x64, 0x08, 0x00, 0x00};
using BlendFn = void(__fastcall*)(uint8_t* self, void*, void* a);
BlendFn g_blend = nullptr;
std::atomic<int> g_heldNow{0};       // how many environments the last blend passed over
std::atomic<uint32_t> g_heldAt{0};  // when one last did

bool ReadBytes(const void* from, void* out, size_t size) { return camera::SafeRead(reinterpret_cast<uintptr_t>(from), out, size); }

void __fastcall BlendHook(uint8_t* self, void*, void* a) {
    if (!g_eyes.load(std::memory_order_relaxed) || g_look.load(std::memory_order_relaxed) <= 0 ||
        !thermallook::KeepOut(Tick(), g_thermalAt.load(std::memory_order_relaxed), g_heldAt.load(std::memory_order_relaxed))) {
        g_heldNow.store(0, std::memory_order_relaxed);
        g_blend(self, nullptr, a);
        return;
    }
    thermallook::Held held;
    thermallook::Hold(self, &ReadBytes, &ReadName, held);
    g_blend(self, nullptr, a);
    thermallook::Release(held);
    if (held.count)
        g_heldAt.store(Tick(), std::memory_order_relaxed);
    g_heldNow.store(held.count, std::memory_order_relaxed);
}

void HookBlend() {
    static bool s_tried = false;
    if (s_tried || !g_eyes.load(std::memory_order_relaxed) || g_look.load(std::memory_order_relaxed) <= 0 || !g_sightSeen.load(std::memory_order_relaxed))
        return;
    s_tried = true;
    uint8_t now[sizeof(kBlendStart)];
    if (!gamebuild::Known() || !camera::SafeRead(kBlendAt, now, sizeof(now)) || !gamebuild::Same(gamebuild::Key(kBlendAt), kBlendStart, now, sizeof(now))) {
        Log("Thermal: the game's blend of its environments isn't as measured: the eyes' picture stays the game's under its zoom");
        return;
    }
    void* const at = gamebuild::Ptr(kBlendAt);
    if (MH_CreateHook(at, reinterpret_cast<void*>(&BlendHook), reinterpret_cast<void**>(&g_blend)) != MH_OK || MH_EnableHook(at) != MH_OK) {
        Log("Thermal: could not hook the game's blend of its environments: the eyes' picture stays the game's under its zoom");
        return;
    }
    Log("Thermal: the game's own thermal environment is kept out of the eyes' picture from a look through the night sight till its zoom has ended (thermaleyes)");
}

// ---- What the log says ----
struct Used {
    uint32_t when = 0;
    int look = 0, source = kFromNothing, method = 0, eye = -1;
    float exposure = 0.0f, power = 0.0f;
    bool own = false, lit = false;
};
std::mutex g_usedMutex;
Used g_used;                   // the last thermal lens drawn (under g_usedMutex)
thermallook::Wait g_wait[2];  // each eye's (likewise)

bool ThermalLens(const scopezoom::Lens& lens) { return lens.thermal || (lens.power > 1.5f && g_force.load(std::memory_order_relaxed)); }

}  // namespace

namespace thermalview {

void ReadWords(const char* text) {
    static std::mutex s_mutex;
    static thermallook::Words s_was;
    static bool s_on = false;  // (its first time on is said, and the shaders made, with no line too: kBuiltIn over 0)
    const thermallook::Words w = thermallook::WordsIn(text);
    std::lock_guard lock(s_mutex);
    if (w == s_was && s_on == (w.look > 0))
        return;
    s_was = w;
    s_on = w.look > 0;
    g_color.store(w.color, std::memory_order_relaxed);
    g_gain.store(w.gain, std::memory_order_relaxed);
    g_force.store(w.force, std::memory_order_relaxed);
    g_fog.store(w.fog, std::memory_order_relaxed);
    g_log.store(w.log, std::memory_order_relaxed);
    g_eyes.store(w.eyes, std::memory_order_relaxed);
    g_lit.store(false, std::memory_order_relaxed);
    g_look.store(w.look, std::memory_order_relaxed);
    thermallook::g_on.store(w.look > 0, std::memory_order_relaxed);
    if (w.look <= 0)
        postpin::TakeTone(false);
    Log("Thermal: weapon.txt: look %d (%s), gain %.2f, %s, fog %s, %s; the eyes' picture under the game's zoom of it %s", w.look,
        w.look == 0 ? "off: every glass as ever" : w.look == 1 ? "the glass brightened" : "the thermal look", w.gain, w.color ? "white on grey" : "the game's colours",
        w.fog ? "the game's" : "none", w.force ? "in every magnified scope (thermalforce)" : "in the night sight only", w.eyes ? "kept plain" : "the game's");
    if (w.look > 0 && !g_started.exchange(true)) {
        try {
            std::thread(CompileThread).detach();
        } catch (...) {
            Log("Thermal: no thread for its shaders: every glass stays as ever");
        }
    }
}

bool Fill(const scopezoom::Lens& lens, bool own, float* sharpen, float* marksAt) {
    const int word = g_look.load(std::memory_order_relaxed);
    if (word <= 0 || !ThermalLens(lens) || !g_ready[own ? 1 : 0].load(std::memory_order_acquire))
        return false;
    Used u;
    thermallook::Given given;
    const uint32_t now = Tick();
    const bool eyeKnown = lens.eyeIndex == 0 || lens.eyeIndex == 1;
    given.lit = own && g_lit.load(std::memory_order_relaxed);
    given.heat = own && (given.lit || Within(now, g_litAt.load(std::memory_order_relaxed), 200));  // (the last lit picture, a frame after its writing stopped)
    if (word == 2) {
        const bool due = eyeKnown && Within(now, g_dueAt[lens.eyeIndex].load(std::memory_order_relaxed), 100);
        std::lock_guard lock(g_usedMutex);
        given.look = thermallook::LookNow(g_wait[eyeKnown ? lens.eyeIndex : 0], given.lit, g_why.load(std::memory_order_relaxed) != nullptr, due, now);
    }
    given.eyeExposure = EyeExposure(lens.eyeIndex, u.source);
    if (const int method = g_method.load(std::memory_order_relaxed); method >= 0)
        given.method = method;
    given.color = g_color.load(std::memory_order_relaxed);
    given.gain = g_gain.load(std::memory_order_relaxed);
    thermallook::Fill(given, sharpen, marksAt);
    u.when = now;
    u.look = given.look;
    u.lit = given.lit;
    u.method = given.method;
    u.eye = lens.eyeIndex;
    u.exposure = given.eyeExposure;
    u.power = lens.power;
    u.own = own;
    std::lock_guard lock(g_usedMutex);
    g_used = u;
    return true;
}

ID3D11PixelShader* Shader(ID3D11Device* device, bool own) {
    const int k = own ? 1 : 0;
    std::lock_guard lock(g_shaderMutex);
    if (!g_made[k] && g_code[k] && !g_refused[k]) {
        if (FAILED(device->CreatePixelShader(g_code[k]->GetBufferPointer(), g_code[k]->GetBufferSize(), nullptr, &g_made[k])) || !g_made[k]) {
            g_refused[k] = true;
            g_made[k] = nullptr;
            Log("Thermal: the graphics card wouldn't make its lens shader: that glass stays as ever");
        } else {
            g_isMade[k].store(true, std::memory_order_release);
        }
        g_code[k]->Release();
        g_code[k] = nullptr;
    }
    return g_made[k];
}

void Mark(scopezoom::Lens& lens, unsigned bodyCount, unsigned bodyStart) {
    if (g_look.load(std::memory_order_relaxed) <= 0 || !irnvsight::IsThermal(bodyCount, bodyStart))
        return;
    lens.thermal = true;
    if (lens.power <= 1.5f)
        lens.magnified = true;
}

const scopemarks::Marks* Cross(unsigned bodyCount, unsigned bodyStart, unsigned gunBody) {
    return g_look.load(std::memory_order_relaxed) > 0 ? irnvsight::CrossOn(bodyCount, bodyStart, gunBody) : nullptr;
}

ID3D11ShaderResourceView* MarksMap(ID3D11Device* device) {
    const irnvsight::Map map = irnvsight::Make(irnvsight::kCross);
    D3D11_TEXTURE2D_DESC td{};
    td.Width = td.Height = irnvsight::kSize;
    td.MipLevels = static_cast<UINT>(map.levels);
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init[16] = {};
    for (int l = 0; l < map.levels; ++l)
        init[l] = {map.texels.data() + map.offset[l], static_cast<UINT>(map.side[l]) * 4u, 0};
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    if (SUCCEEDED(device->CreateTexture2D(&td, init, &texture)) && texture) {
        device->CreateShaderResourceView(texture, nullptr, &view);
        texture->Release();  // (the view keeps it)
    }
    Log("Thermal: the night sight's cross %s, reaching %.4f", view ? "made" : "could not be made", irnvsight::kCross.reach);
    return view;
}

void Note(const scopezoom::Lens& lens, float radius, float off, float focal) {
    if (g_look.load(std::memory_order_relaxed) <= 0)
        return;
    if (ThermalLens(lens)) {
        const uint32_t now = Tick();
        g_thermalAt.store(now, std::memory_order_relaxed);
        if (lens.thermal)
            g_sightSeen.store(true, std::memory_order_relaxed);
        if (lens.eyeIndex == 0 || lens.eyeIndex == 1)
            g_dueAt[lens.eyeIndex].store(thermallook::Due(lens.power > 1.5f || lens.magnified, radius, off, focal) ? now : 0, std::memory_order_relaxed);
    } else if (lens.power > 1.5f || lens.magnified)
        g_plainAt.store(Tick(), std::memory_order_relaxed);
}

void BeforeSetup(uint8_t* state, bool second) {
    if (g_look.load(std::memory_order_relaxed) <= 0)
        return;
    if (!second) {
        const int method = thermallook::ToneMethod(state);
        g_method.store(method >= 0 && method <= 3 ? method : -1, std::memory_order_relaxed);
        g_cap.store(thermallook::MaxExposure(state), std::memory_order_relaxed);
        return;
    }
    if (!Active()) {
        g_lit.store(false, std::memory_order_relaxed);
        return;
    }
    const char* why = nullptr;
    thermallook::Written w;
    const bool written = thermallook::Apply(state, g_fog.load(std::memory_order_relaxed), &ReadName, why, w);
    if (written) {
        g_entry.store(w.entry, std::memory_order_relaxed);
        g_params.store(static_cast<int>(w.count), std::memory_order_relaxed);
        g_writes.fetch_add(1, std::memory_order_relaxed);
        g_litAt.store(Tick(), std::memory_order_relaxed);
    }
    g_why.store(why, std::memory_order_relaxed);
    g_lit.store(written, std::memory_order_relaxed);
}

void Frame() {
    static int s_said = 0;           // the look last said (0: off)
    static int s_next = 0;           // the look seen now, and since when
    static uint32_t s_since = 0, s_line = 0;
    if (g_look.load(std::memory_order_relaxed) <= 0 && s_said == 0)
        return;
    HookBlend();
    const uint32_t now = Tick();
    // (The eyes' exposure read while the sight is about, at any picture width; not in a whole campaign without one.)
    postpin::TakeTone(g_look.load(std::memory_order_relaxed) > 0 && Within(now, g_thermalAt.load(std::memory_order_relaxed), 10000));
    static int s_heldSaid = 0;
    if (const int held = g_heldNow.load(std::memory_order_relaxed); held != s_heldSaid) {
        s_heldSaid = held;
        if (held)
            Log("Thermal: %d of the game's thermal environments kept out of the eyes' picture", held);
        else
            Log("Thermal: none of the game's thermal environments to keep out any more");
    }
    Used u;
    {
        std::lock_guard lock(g_usedMutex);
        u = g_used;
    }
    const int look = Within(now, u.when, 200) && (u.look != 2 || u.lit) ? u.look : 0;  // (look 2 waiting for its own picture: not looked through yet)
    if (look != s_next) {
        s_next = look;
        s_since = now;
    }
    // Said once it has stayed so a moment (a scope lowered and raised again isn't two starts).
    if (look != s_said && now - s_since >= (look ? 150u : 1500u)) {
        s_said = look;
        if (look == 2)
            Log("Thermal: on, look 2, %.2fx: sun 0.10, sky 0.04, FLIRData entry %d of %d, %s; the eye's exposure %.2f (%s), tone method %d", u.power,
                g_entry.load(std::memory_order_relaxed) + 1, g_params.load(std::memory_order_relaxed), g_fog.load(std::memory_order_relaxed) ? "the game's fog" : "fog off",
                u.exposure, SourceWords(u.source), u.method);
        else if (look == 1)
            Log("Thermal: on, look 1 (the glass brightened), %.2fx, %s: the eye's exposure %.2f (%s), tone method %d", u.power,
                u.own ? "the scope's own picture" : "the eye's picture magnified", u.exposure, SourceWords(u.source), u.method);
        else
            Log("Thermal: off (no thermal glass looked through)");
    }
    static const char* s_why = nullptr;  // (a refusal said once, again only for another reason)
    if (const char* why = g_why.load(std::memory_order_relaxed); why && why != s_why) {
        s_why = why;
        Log("Thermal: the state isn't as measured (%s): the glass brightened only", why);
    }
    if (g_log.load(std::memory_order_relaxed) && now - s_line >= 1000) {
        s_line = now;
        Log("Thermal: look %d asked, %d used%s%s; eye %d, exposure %.3f (%s), the level's cap %.2f, tone method %d (the eyes' %d), %.2fx, %s; the environment written %u times (FLIRData "
            "entry %d of %d)", g_look.load(std::memory_order_relaxed),
            u.look, Within(now, u.when, 200) ? "" : " last", u.look == 2 && !u.lit ? " till its own picture is there" : "", u.eye, u.exposure, SourceWords(u.source), g_cap.load(std::memory_order_relaxed), u.method, g_method.load(std::memory_order_relaxed), u.power,
            u.own ? "own picture" : "the eye's picture", g_writes.exchange(0, std::memory_order_relaxed), g_entry.load(std::memory_order_relaxed) + 1, g_params.load(std::memory_order_relaxed));
    }
}

}  // namespace thermalview
