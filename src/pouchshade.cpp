// The M249's pouch off the gun, the shadow painted into its texture taken out (pouchshade.h). The shader is compiled once on a thread of its own when
// the word is first on (and again for another grey); the drawing threads only ask for it, and draw as before till it's there.
#include "pouchshade.h"

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>

#include "log.h"
#include "shaders.h"

namespace pouchshade {
namespace {

std::atomic<float> g_grey{0.0f};             // wanted (0 off)
std::atomic<ID3D11PixelShader*> g_made{nullptr};  // the shader for the grey wanted, once made (never let go of: a draw may hold it)
std::atomic<bool> g_pending{false}, g_saidDrawn{false}, g_saidOther{false};
std::mutex g_mutex;
ID3DBlob* g_code = nullptr;                  // under g_mutex: compiled, not made yet
float g_codeGrey = 0.0f;                     // ... for this grey

void Compile(float grey) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
    char cloth[32], most[32];
    std::snprintf(cloth, sizeof(cloth), "%.6f", Linear(grey));
    std::snprintf(most, sizeof(most), "%.1f", kMostGain);
    const D3D_SHADER_MACRO macros[] = {{"SHADE_CLOTH", cloth}, {"SHADE_MOST", most}, {nullptr, nullptr}};
    ID3DBlob *code = nullptr, *errors = nullptr;
    if (FAILED(D3DCompile(kHlsl, sizeof(kHlsl) - 1, "pouchshade", macros, nullptr, "PS", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors))) {
        Log("Pouch shade: its shader doesn't compile, the pouch stays as ever: %s", errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no reason given");
        code = nullptr;
    }
    if (errors)
        errors->Release();
    if (!code)
        return;
    std::lock_guard lock(g_mutex);
    if (g_code)
        g_code->Release();
    g_code = code;
    g_codeGrey = grey;
    g_pending.store(true, std::memory_order_release);
}

// The shader made from its code, on the thread that first draws with it.
void Make(ID3D11DeviceContext* ctx) {
    std::lock_guard lock(g_mutex);
    if (!g_code)
        return;
    g_pending.store(false, std::memory_order_relaxed);
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    ID3D11PixelShader* ps = nullptr;
    if (device && g_codeGrey == g_grey.load(std::memory_order_relaxed)) {
        const HRESULT hr = device->CreatePixelShader(g_code->GetBufferPointer(), g_code->GetBufferSize(), nullptr, &ps);
        if (SUCCEEDED(hr))
            g_made.store(ps, std::memory_order_release);
        else
            Log("Pouch shade: the card wouldn't make its shader (%08lx): the pouch stays as ever", static_cast<unsigned long>(hr));
    }
    if (device)
        device->Release();
    g_code->Release();
    g_code = nullptr;
}

}  // namespace

bool On() { return g_grey.load(std::memory_order_relaxed) > 0.0f; }

void SetWord(float word) {
    const float grey = GreyOf(word), was = g_grey.exchange(grey, std::memory_order_relaxed);
    if (grey == was)
        return;
    g_made.store(nullptr, std::memory_order_release);
    g_saidDrawn.store(false, std::memory_order_relaxed);
    if (grey > 0.0f) {
        Log("Pouch shade: on (weapon.txt pouchshade): the M249's cloth pouch in a hand, falling or lying without the gun's shadow painted into its top: "
            "brought up to %.0f of 255, %.0f times at most", grey, kMostGain);
        std::thread(Compile, grey).detach();
    } else {
        Log("Pouch shade: off (weapon.txt pouchshade 0, or no line): the M249's pouch as the game's texture has it");
    }
}

void Copies::Begin(ID3D11DeviceContext* ctx) {
    if (g_pending.load(std::memory_order_acquire))
        Make(ctx);
    ID3D11PixelShader* const mine = g_made.load(std::memory_order_acquire);
    if (!mine)
        return;
    ID3D11PixelShader* game = nullptr;
    ctx->PSGetShader(&game, nullptr, nullptr);
    if (!game)
        return;  // (the depth pass: no pixel shader)
    if (const uint64_t sum = shaders::ChecksumOf(game); sum != kGameShader) {
        if (!g_saidOther.exchange(true))
            Log("Pouch shade: the pouch's pixel shader is %016llx, not the one read (%016llx): left as it is in that pass", static_cast<unsigned long long>(sum),
                static_cast<unsigned long long>(kGameShader));
        game->Release();
        return;
    }
    if (!g_saidDrawn.exchange(true))
        Log("Pouch shade: the pouch off the gun drawn with it");
    ctx->PSSetShader(mine, nullptr, 0);
    ctx_ = ctx;
    game_ = game;
}

void Copies::End() {
    ctx_->PSSetShader(game_, nullptr, 0);
    game_->Release();
}

}  // namespace pouchshade
