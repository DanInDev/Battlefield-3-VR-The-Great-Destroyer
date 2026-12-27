// What glares in the player's eyes, in numbers: the draws made once more into a picture of the mod's own, and the lines (glowlog.h has the why).
#include "glowlog.h"

#include <windows.h>

#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <vector>

#include "handleap.h"
#include "log.h"
#include "overlay.h"
#include "postpin.h"
#include "scopeview.h"
#include "shaders.h"

namespace glowlog {
namespace {

std::atomic<bool> g_on{false}, g_taking{false};
bool g_mine = false;       // the draw on its way is this file's own
uint64_t g_last = 0;       // when a picture was last taken (0: none since the word came)
uint32_t g_told = 0;       // pictures told

// The mod's own picture for one size of the game's (the eye's, and its half), with its smaller ones; made when first wanted, let go of when the word is off.
struct Sheet {
    UINT width = 0, height = 0, mip = 0, cellsX = 0, cellsY = 0;
    ID3D11Texture2D* texture = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    ID3D11ShaderResourceView* read = nullptr;
};
Sheet g_sheets[3];
constexpr UINT kMostCells = 64;
ID3D11Texture2D* g_back[kMostDraws] = {};  // where the card leaves each draw's small picture for the processor

struct Drawn {
    char type = 'd';
    int eye = 0;
    unsigned count = 0, instances = 1;
    uint64_t ps = 0, vs = 0;
    D3D11_BLEND src = D3D11_BLEND_ONE, dst = D3D11_BLEND_ZERO;
    UINT width = 0, height = 0, cellsX = 0, cellsY = 0;
    UINT texture[6] = {};  // width << 16 | height of what its pixel shader reads
    float let = 1.0f;
};
std::vector<Drawn> g_drawn;
unsigned g_over = 0, g_lights = 0, g_other = 0;  // not taken: more than there's room for, the world's own lighting (it reads the world's surfaces), nothing to be told
int g_wait = 0;                                  // pictures since they were taken (0: none waiting)
float g_scale[2] = {};

template <typename T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
void DropAll() {
    for (Sheet& s : g_sheets) {
        Drop(s.read), Drop(s.target), Drop(s.texture);
        s = Sheet{};
    }
    for (auto& b : g_back)
        Drop(b);
    g_drawn.clear();
    g_wait = 0;
}

Sheet* SheetOf(ID3D11Device* device, UINT width, UINT height) {
    for (Sheet& s : g_sheets)
        if (s.target && s.width == width && s.height == height)
            return &s;
    for (Sheet& s : g_sheets) {
        if (s.target)
            continue;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = width, d.Height = height, d.MipLevels = 0, d.ArraySize = 1;
        d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        d.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
        if (FAILED(device->CreateTexture2D(&d, nullptr, &s.texture)))
            return nullptr;
        D3D11_RENDER_TARGET_VIEW_DESC r{};
        r.Format = d.Format, r.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        if (FAILED(device->CreateRenderTargetView(s.texture, &r, &s.target)) || FAILED(device->CreateShaderResourceView(s.texture, nullptr, &s.read))) {
            Drop(s.target), Drop(s.texture);
            return nullptr;
        }
        s.width = width, s.height = height, s.mip = 0;
        while (std::max(width, height) >> s.mip > 40)
            ++s.mip;
        s.cellsX = std::max(1u, width >> s.mip), s.cellsY = std::max(1u, height >> s.mip);
        return &s;
    }
    return nullptr;
}

ID3D11Texture2D* BackOf(ID3D11Device* device, size_t i) {
    if (!g_back[i]) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = kMostCells, d.MipLevels = d.ArraySize = 1;
        d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        d.SampleDesc.Count = 1;
        d.Usage = D3D11_USAGE_STAGING, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        device->CreateTexture2D(&d, nullptr, &g_back[i]);
    }
    return g_back[i];
}

// The picture behind a view: its size and form. False: not a plain picture.
bool SizeOf(ID3D11View* view, D3D11_TEXTURE2D_DESC& d) {
    if (!view)
        return false;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    if (!resource)
        return false;
    ID3D11Texture2D* texture = nullptr;
    const bool plain = SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture))) && texture;
    if (plain)
        texture->GetDesc(&d), texture->Release();
    resource->Release();
    return plain;
}

float Half(uint16_t h) {
    const int e = (h >> 10) & 31, m = h & 1023;
    const float v = e == 31 ? 65504.0f : e ? std::ldexp(1024.0f + m, e - 25) : std::ldexp(static_cast<float>(m), -24);
    return h & 0x8000 ? -v : v;
}

const char* Name(D3D11_BLEND b) {
    switch (b) {
        case D3D11_BLEND_ZERO: return "0";
        case D3D11_BLEND_ONE: return "1";
        case D3D11_BLEND_SRC_COLOR: return "src";
        case D3D11_BLEND_INV_SRC_COLOR: return "1-src";
        case D3D11_BLEND_SRC_ALPHA: return "srcA";
        case D3D11_BLEND_INV_SRC_ALPHA: return "1-srcA";
        case D3D11_BLEND_DEST_COLOR: return "dst";
        case D3D11_BLEND_INV_DEST_COLOR: return "1-dst";
        default: return "?";
    }
}
const char* Name(char type) { return type == 'd' ? "Draw" : type == 'i' ? "DrawIndexed" : type == 'D' ? "DrawInstanced" : "DrawIndexedInstanced"; }

// The lines, once the card has left every small picture. False: not there yet.
bool Tell(ID3D11DeviceContext* ctx) {
    std::vector<Seen> seen(g_drawn.size());
    std::vector<float> cells;
    for (size_t i = 0; i < g_drawn.size(); ++i) {
        const Drawn& d = g_drawn[i];
        D3D11_MAPPED_SUBRESOURCE m{};
        if (!g_back[i] || FAILED(ctx->Map(g_back[i], 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m)))
            return false;  // (asked again next picture, from the first on)
        cells.assign(size_t{d.cellsX} * d.cellsY * 4, 0.0f);
        for (UINT y = 0; y < d.cellsY; ++y) {
            const auto* row = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(m.pData) + size_t{y} * m.RowPitch);
            for (UINT x = 0; x < d.cellsX * 4; ++x)
                cells[size_t{y} * d.cellsX * 4 + x] = Half(row[x]);
        }
        ctx->Unmap(g_back[i], 0);
        const float scale = g_scale[d.eye] > 0.0f ? g_scale[d.eye] : 1.0f;
        seen[i] = Sum(cells.data(), static_cast<int>(d.cellsX), static_cast<int>(d.cellsY), scale);
    }
    ++g_told;
    for (int eye = 0; eye < 2; ++eye) {
        unsigned all = 0, lines = 0, slight = 0;
        for (size_t i = 0; i < g_drawn.size(); ++i) {
            const Drawn& d = g_drawn[i];
            const Seen& s = seen[i];
            if (d.eye != eye)
                continue;
            ++all;
            if (!Big(s) || lines >= kMostLines) {
                ++slight;
                continue;
            }
            ++lines;
            char textures[96] = "";
            int n = 0;
            for (UINT t : d.texture)
                if (t && n < 80)
                    n += std::snprintf(textures + n, sizeof(textures) - n, " %ux%u", t >> 16, t & 0xffff);
            char again[16] = "";
            if (d.instances > 1)
                std::snprintf(again, sizeof(again), " x%u", d.instances);
            Log("Glow %u %s %2u: PS %016llx VS %016llx %s %u%s, blend (%s, %s)%s; covers %.1f%% of the picture, %.0f to %.0f%% across and %.0f to %.0f%% down, its light's middle at %.0f %.0f; "
                "adds %.3f at the brightest, %.4f all over, white in %.1f%%; takes up to %.0f%% of what's behind it; the mod lets %.0f%% through; reads%s",
                g_told, eye ? "right" : "left", all, static_cast<unsigned long long>(d.ps), static_cast<unsigned long long>(d.vs), Name(d.type), d.count, again, Name(d.src), Name(d.dst),
                d.width < g_drawn[0].width ? " half size" : "", s.cover * 100.0f, s.left * 100.0f, s.right * 100.0f, s.top * 100.0f, s.bottom * 100.0f, s.x * 100.0f, s.y * 100.0f, s.peak,
                s.mean, s.white * 100.0f, s.taken * 100.0f, d.let * 100.0f, n ? textures : " nothing");
        }
        Log("Glow %u %s: %u see-through draws, %u with a line, %u small; exposure %.3f%s", g_told, eye ? "right" : "left", all, lines, slight, g_scale[eye],
            g_scale[eye] > 0.0f ? "" : " (not known: the light as the game counts it)");
    }
    if (g_over || g_other)
        Log("Glow %u: %u more draws had no room, %u couldn't be drawn once more; %u of the world's own lighting passed over", g_told, g_over, g_other, g_lights);
    return true;
}

}  // namespace

void ReadWord(char* text) {
    const bool on = handleap::TakeWord(text, "glowlog", false);
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Glow: %s (weapon.txt glowlog)", on ? "every see-through draw of one picture told, one now and one every 2 s" : "off");
}

bool Taking() { return g_taking.load(std::memory_order_relaxed) && !g_mine; }

void Take(ID3D11DeviceContext* ctx, char type, unsigned count, unsigned instances, float let, void (*again)(void* with), void* with) {
    const int eye = overlay::EyePicturesSoFar();
    if ((eye != 0 && eye != 1) || scopeview::Drawing() || ctx->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        return;
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0;
    ctx->OMGetBlendState(&blend, factor, &mask);
    if (!blend)
        return;
    D3D11_BLEND_DESC b{};
    blend->GetDesc(&b);
    if (!b.RenderTarget[0].BlendEnable) {
        blend->Release();
        return;
    }
    ID3D11RenderTargetView* targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* depth = nullptr;
    ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, targets, &depth);
    D3D11_TEXTURE2D_DESC d{};
    // (An eye's picture before it's toned, or its half: the light in numbers past 1, and the world's depth beside it. The bloom's have none.)
    bool take = targets[0] && depth && SizeOf(targets[0], d) && d.SampleDesc.Count == 1 && d.Width >= 480 && d.Height >= 480 &&
                (d.Format == DXGI_FORMAT_R16G16B16A16_FLOAT || d.Format == DXGI_FORMAT_R16G16B16A16_TYPELESS || d.Format == DXGI_FORMAT_R11G11B10_FLOAT);
    Drawn one;
    if (take) {
        ID3D11ShaderResourceView* read[6] = {};
        ctx->PSGetShaderResources(0, 6, read);
        for (int i = 0; i < 6; ++i) {
            D3D11_TEXTURE2D_DESC t{};
            if (!SizeOf(read[i], t)) {
                Drop(read[i]);
                continue;
            }
            Drop(read[i]);
            one.texture[i] = t.Width << 16 | (t.Height & 0xffff);
            // (It reads the world's surfaces, a picture of the eye's size in bytes: the lighting of the world, not a thing in front of it.)
            if (t.Width == d.Width && t.Height == d.Height && (t.Format == DXGI_FORMAT_R8G8B8A8_UNORM || t.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS || t.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)) {
                ++g_lights;
                take = false;
                break;
            }
        }
    }
    ID3D11Device* device = nullptr;
    if (take) {
        ctx->GetDevice(&device);
        if (g_drawn.size() >= static_cast<size_t>(kMostDraws))
            ++g_over, take = false;
    }
    if (take) {
        Sheet* sheet = SheetOf(device, d.Width, d.Height);
        ID3D11Texture2D* back = BackOf(device, g_drawn.size());
        ID3D11DepthStencilState *game = nullptr, *dry = nullptr;
        UINT ref = 0;
        ctx->OMGetDepthStencilState(&game, &ref);
        // Nothing of it is written into the world's depth; and its light alone, on black, by its own blend; in the fourth number what it takes away of what's behind.
        D3D11_DEPTH_STENCIL_DESC z = CD3D11_DEPTH_STENCIL_DESC(CD3D11_DEFAULT());
        if (game)
            game->GetDesc(&z);
        z.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO, z.StencilWriteMask = 0;
        D3D11_BLEND_DESC own{};
        own.RenderTarget[0] = b.RenderTarget[0];
        D3D11_RENDER_TARGET_BLEND_DESC& t = own.RenderTarget[0];
        const bool takes = t.DestBlend == D3D11_BLEND_INV_SRC_ALPHA;
        t.SrcBlendAlpha = D3D11_BLEND_ONE, t.DestBlendAlpha = takes ? D3D11_BLEND_INV_SRC_ALPHA : D3D11_BLEND_ONE, t.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        t.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL & ~(takes ? 0 : D3D11_COLOR_WRITE_ENABLE_ALPHA);
        ID3D11BlendState* mine = nullptr;
        if (sheet && back && SUCCEEDED(device->CreateDepthStencilState(&z, &dry)) && SUCCEEDED(device->CreateBlendState(&own, &mine))) {
            ID3D11PixelShader* ps = nullptr;
            ID3D11VertexShader* vs = nullptr;
            ctx->PSGetShader(&ps, nullptr, nullptr);
            ctx->VSGetShader(&vs, nullptr, nullptr);
            one.type = type, one.eye = eye, one.count = count, one.instances = instances, one.let = let;
            one.ps = shaders::ChecksumOf(ps), one.vs = shaders::ChecksumOfVs(vs);
            Drop(ps), Drop(vs);
            one.src = t.SrcBlend, one.dst = t.DestBlend;
            one.width = d.Width, one.height = d.Height, one.cellsX = std::min(sheet->cellsX, kMostCells), one.cellsY = std::min(sheet->cellsY, kMostCells);
            const FLOAT black[4] = {};
            g_mine = true;
            ctx->OMSetRenderTargets(1, &sheet->target, depth);
            ctx->ClearRenderTargetView(sheet->target, black);
            ctx->OMSetBlendState(mine, factor, mask);
            ctx->OMSetDepthStencilState(dry, ref);
            again(with);
            ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, targets, depth);
            ctx->OMSetBlendState(blend, factor, mask);
            ctx->OMSetDepthStencilState(game, ref);
            ctx->GenerateMips(sheet->read);
            const D3D11_BOX box{0, 0, 0, one.cellsX, one.cellsY, 1};
            ctx->CopySubresourceRegion(back, 0, 0, 0, 0, sheet->texture, sheet->mip, &box);
            g_mine = false;
            g_drawn.push_back(one);
        } else {
            ++g_other;
        }
        Drop(mine), Drop(dry), Drop(game);
    }
    Drop(device);
    Drop(depth), Drop(blend);
    for (auto& r : targets)
        Drop(r);
}

void OnFrame() {
    if (!g_on.load(std::memory_order_relaxed)) {
        if (g_last) {
            g_taking.store(false, std::memory_order_relaxed);
            DropAll();
            g_last = 0;
        }
        return;
    }
    const uint64_t now = GetTickCount64();
    if (g_taking.load(std::memory_order_relaxed)) {
        g_taking.store(false, std::memory_order_relaxed);
        g_wait = 1;
        for (int eye = 0; eye < 2; ++eye)
            if (!postpin::EyeExposure(eye, g_scale[eye]))
                g_scale[eye] = 0.0f;
        return;
    }
    if (g_wait) {
        if (++g_wait < 4)
            return;
        bool done = g_drawn.empty();
        if (done)
            Log("Glow: no see-through draw into an eye's picture in that one");
        else {
            ID3D11Device* device = nullptr;
            ID3D11DeviceContext* ctx = nullptr;
            g_back[0]->GetDevice(&device);
            device->GetImmediateContext(&ctx);
            g_mine = true;
            done = Tell(ctx);
            g_mine = false;
            Drop(ctx), Drop(device);
            if (!done && g_wait > 120) {
                Log("Glow: the card never gave that picture's small ones back: dropped");
                done = true;
            }
        }
        if (done)
            g_wait = 0, g_drawn.clear();
        return;
    }
    if (g_last && now - g_last < kEvery)
        return;
    g_last = now ? now : 1;
    g_over = g_lights = g_other = 0;
    g_taking.store(true, std::memory_order_relaxed);
}

}  // namespace glowlog
