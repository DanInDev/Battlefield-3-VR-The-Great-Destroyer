// The sky's own sun no wider than a man beside it can be seen by: the word, the upload, the draw, the lines (skysun.h has the why and the sum).
#include "skysun.h"

#include <windows.h>
#include <d3d11.h>

#include <atomic>
#include <cstdlib>
#include <mutex>

#include "log.h"
#include "scopeview.h"
#include "shaders.h"
#include "weaponwords.h"

namespace skysun {
namespace {

std::atomic<float> g_word{kBeside};
std::mutex g_mutex;       // all below
float g_white = 0, g_was = 0;
uint64_t g_saidAt = 0;
int g_said = 0;
bool g_saidWhy = false;
ID3D11Device* g_device = nullptr;
ID3D11Buffer* g_own = nullptr;
constexpr int kMostSaid = 24;

// This thread's last upload that can be a sky's, till its buffer is written again.
struct Kept {
    ID3D11Resource* resource = nullptr;  // (only compared)
    alignas(16) float c[kBytes / 4];
};
thread_local Kept t_kept;

void SayWhyNot(const char* why) {
    {
        std::lock_guard lock(g_mutex);
        if (g_saidWhy)
            return;
        g_saidWhy = true;
    }
    Log("Sky: the sun it draws itself left as wide as the level has it: %s (skysun)", why);
}

// Under g_mutex.
ID3D11Buffer* Own(ID3D11Device* device) {
    if (g_device != device) {
        if (g_own)
            g_own->Release(), g_own = nullptr;
        if (g_device)
            g_device->Release();
        device->AddRef();
        g_device = device;
    }
    if (!g_own) {
        const D3D11_BUFFER_DESC d{kBytes, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        if (FAILED(device->CreateBuffer(&d, nullptr, &g_own)))
            g_own = nullptr;
    }
    return g_own;
}

// Each sun once: another level's, or the same when its numbers have gone on by a fifth (one level's look goes over into the next in some seconds).
void Say(const Seen& s, float word) {
    const uint64_t now = GetTickCount64();
    std::unique_lock lock(g_mutex, std::try_to_lock);
    if (!lock || g_said >= kMostSaid || (g_said && now - g_saidAt < 5000))
        return;
    if (g_said && std::fabs(s.white - g_white) <= 0.2f * g_white && std::fabs(s.was - g_was) <= 0.2f * g_was)
        return;
    ++g_said, g_saidAt = now, g_white = s.white, g_was = s.was;
    lock.unlock();
    Log("Sky: the sun it draws itself (size %.4f, %.0f times white) added %.2f of white 10 degrees beside it; its size %.4f now, so %.2f, its middle as bright as before (skysun %.2f)", s.was, s.white,
        s.white * Share(s.was, kCos), s.now, s.white * Share(s.now, kCos), word);
}

}  // namespace

void ReadWord(char* text) {
    float word = kBeside;
    for (char* line = text; line && *line;) {
        char* end = line + std::strcspn(line, "\r\n");
        const char kept = *end;
        *end = 0;
        if (const char* at = weaponwords::WordAt(line, "skysun")) {
            const char* number = at + std::strlen("skysun");
            char* after = nullptr;
            const float n = std::strtof(number, &after);
            word = after == number || !(n >= 0.0f) || n > 1.0f ? 1.0f : n;
            std::memset(line, ' ', static_cast<size_t>(end - line));
        }
        *end = kept;
        line = end + std::strspn(end, "\r\n");
    }
    if (g_word.exchange(word, std::memory_order_relaxed) != word) {
        if (word < 0.999f)
            Log("Sky: the sun it draws itself held to %.2f of white 10 degrees beside it (weapon.txt skysun)", word);
        else
            Log("Sky: the sun it draws itself as wide as the level has it (weapon.txt skysun 1)");
        std::lock_guard lock(g_mutex);
        g_white = g_was = 0, g_said = 0;
    }
}

void NoteUpload(ID3D11Resource* resource, const void* data, unsigned size) {
    if (g_word.load(std::memory_order_relaxed) >= 0.999f)
        return;
    Kept& k = t_kept;
    if (CanBe(data, size)) {
        std::memcpy(k.c, data, sizeof(k.c));
        k.resource = resource;
    } else if (k.resource == resource) {
        k.resource = nullptr;  // (written again with something else)
    }
}

Guard::Guard(ID3D11DeviceContext* ctx, unsigned count) {
    const float word = g_word.load(std::memory_order_relaxed);
    if (count != 6 || word >= 0.999f || scopeview::Drawing())
        return;
    ID3D11PixelShader* ps = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    if (!ps)
        return;
    ps->Release();  // (only compared)
    if (!shaders::IsSky(ps))
        return;
    ID3D11Buffer* bound = nullptr;
    ctx->PSGetConstantBuffers(0, 1, &bound);
    if (!bound)
        return;
    if (t_kept.resource != bound) {
        bound->Release();
        SayWhyNot("its constants weren't seen as they were written");
        return;
    }
    alignas(16) float c[kBytes / 4];
    std::memcpy(c, t_kept.c, sizeof(c));
    Seen seen;
    if (!Change(c, word, seen)) {
        bound->Release();
        return;
    }
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    {
        std::lock_guard lock(g_mutex);
        if (ID3D11Buffer* own = Own(device)) {
            ctx->UpdateSubresource(own, 0, nullptr, c, 0, 0);
            ctx->PSSetConstantBuffers(0, 1, &own);
            ctx_ = ctx, game_ = bound, bound = nullptr;
        }
    }
    device->Release();
    if (bound) {
        bound->Release();
        SayWhyNot("the card gave no buffer");
        return;
    }
    Say(seen, word);
}

Guard::~Guard() {
    if (!ctx_)
        return;
    ctx_->PSSetConstantBuffers(0, 1, &game_);
    game_->Release();
}

}  // namespace skysun
